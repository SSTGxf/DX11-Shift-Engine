#!/usr/bin/env python3
"""SPVA Pillar 3 (Gameplay & Save-State Half) — Decrypted Save & SQLite Diff Driver.

Compares decrypted retail oracle save artifacts (`ForzaProfile.body` and
`PlayerDatabase.sqlite`, exported via `profile-export.py`) against Shift Engine
save exports, checking:
  - `ForzaProfile.body` self-describing value-tree fields (e.g. Main/Credits,
    Main/WristbandLevel, Main/UpgradeDiscount, Main/RallyXP, Main/CareerCar, ...)
  - `ForzaProfile.body` tail class-serialized blocks (Colorado signs & barn finds,
    CCarChallengeState 1000 Club completion counts)
  - `PlayerDatabase.sqlite` tables, schemas, row counts, and canonicalized rows
    (Career_Garage, Career_PurchasedParts, Career_EventResults, Career_RaceResults,
    CareerEventUnlocks, CareerHubUnlocks, LastUsedGarageId, etc.)
  - Writes `parity/<game>/gameplay_parity.json` and merges `0.60 * physics + 0.40 * gameplay`
    into `parity/<game>/physics_gameplay.json`

Usage:
  python tools/parity/diff-gameplay.py --game fh1 --oracle-dir <dirA> --shift-dir <dirB>
  python tools/parity/diff-gameplay.py --self-test
"""
from __future__ import annotations

import argparse
import importlib.util
import json
import math
import sqlite3
import struct
import sys
import tempfile
from dataclasses import dataclass, field
from datetime import datetime, timezone
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[2]

HEADER_TAG = 0x20
STRUCT_TYPE = 0x0F
SCALARS: dict[int, tuple[str, str]] = {
    0x00: ("bool", ">B"),
    0x01: ("uint8", ">B"),
    0x03: ("uint32", ">I"),
    0x04: ("uint64", ">Q"),
    0x07: ("int32", ">i"),
    0x09: ("float", ">f"),
}
MAX_DEPTH = 8


class GameplayValidationError(ValueError):
    """Raised when save artifacts are missing, corrupt, or empty."""


@dataclass
class ProfileField:
    name: str
    kind: int
    value: Any = None
    children: list["ProfileField"] = field(default_factory=list)


@dataclass
class DecodedProfile:
    fields: list[ProfileField]
    tail: bytes


def _u32(body: bytes, offset: int) -> int:
    if offset + 4 > len(body):
        raise GameplayValidationError(f"ForzaProfile.body truncated at offset {offset}")
    return struct.unpack_from(">I", body, offset)[0]


def _decode_fields(body: bytes, offset: int, count: int, depth: int) -> tuple[list[ProfileField], int]:
    if depth > MAX_DEPTH:
        raise GameplayValidationError("ForzaProfile.body struct nesting exceeds max depth")
    if count > 10000:
        raise GameplayValidationError(f"Implausible field count {count} at offset {offset}")
    out: list[ProfileField] = []
    for _ in range(count):
        nlen = _u32(body, offset)
        if not 0 < nlen <= 256 or offset + 4 + nlen > len(body):
            raise GameplayValidationError(f"Bad field name length {nlen} at offset {offset}")
        name = body[offset + 4 : offset + 4 + nlen].decode("ascii", errors="strict")
        offset += 4 + nlen
        if _u32(body, offset) != HEADER_TAG or _u32(body, offset + 4) != 0:
            raise GameplayValidationError(f"Bad field header for '{name}' at offset {offset}")
        if offset + 9 > len(body):
            raise GameplayValidationError(f"Truncated field type for '{name}' at offset {offset}")
        kind = body[offset + 8]
        offset += 9
        if kind == STRUCT_TYPE:
            sub_count = _u32(body, offset)
            children, offset = _decode_fields(body, offset + 4, sub_count, depth + 1)
            out.append(ProfileField(name=name, kind=kind, children=children))
        elif kind in SCALARS:
            _, fmt = SCALARS[kind]
            sz = struct.calcsize(fmt)
            if offset + sz > len(body):
                raise GameplayValidationError(f"Truncated scalar value for '{name}'")
            val = struct.unpack_from(fmt, body, offset)[0]
            offset += sz
            out.append(ProfileField(name=name, kind=kind, value=val))
        else:
            raise GameplayValidationError(f"Unknown scalar kind 0x{kind:02X} for '{name}'")
    return out, offset


def decode_profile_body(data: bytes) -> DecodedProfile:
    if len(data) < 4:
        raise GameplayValidationError("ForzaProfile.body too short (< 4 bytes)")
    count = _u32(data, 0)
    fields, end = _decode_fields(data, 4, count, 0)
    return DecodedProfile(fields=fields, tail=data[end:])


def encode_profile_body(fields: list[ProfileField], tail: bytes = b"") -> bytes:
    """Encoder used by self-tests to synthesize valid FH1 ForzaProfile.body payloads."""
    def enc_list(items: list[ProfileField]) -> bytes:
        buf = bytearray()
        for it in items:
            nb = it.name.encode("ascii")
            buf += struct.pack(">I", len(nb)) + nb + struct.pack(">II", HEADER_TAG, 0) + bytes([it.kind])
            if it.kind == STRUCT_TYPE:
                buf += struct.pack(">I", len(it.children)) + enc_list(it.children)
            else:
                _, fmt = SCALARS[it.kind]
                buf += struct.pack(fmt, it.value)
        return bytes(buf)

    return struct.pack(">I", len(fields)) + enc_list(fields) + tail


def flatten_profile_fields(fields: list[ProfileField], prefix: str = "") -> dict[str, Any]:
    flat: dict[str, Any] = {}
    for item in fields:
        path = f"{prefix}/{item.name}" if prefix else item.name
        if item.kind == STRUCT_TYPE:
            flat.update(flatten_profile_fields(item.children, path))
        else:
            flat[path] = item.value
    return flat


def parse_tail_summary(tail: bytes) -> dict[str, int]:
    """Extract Colorado signs/barns and CCarChallengeState totals from ForzaProfile.body tail."""
    summary: dict[str, int] = {}
    at = 0
    blocks: list[list[tuple[str, str, int, bytes]]] = []
    try:
        while at + 8 <= len(tail) and tail[at : at + 4] != b"\xBB\xBB\xBB\xBB":
            _ver, count = struct.unpack_from(">II", tail, at)
            if count > 5000:
                break
            at += 8
            recs = []
            for _ in range(count):
                (n,) = struct.unpack_from(">I", tail, at)
                name = tail[at + 4 : at + 4 + n].decode("ascii")
                at += 4 + n
                (m,) = struct.unpack_from(">I", tail, at)
                cls = tail[at + 4 : at + 4 + m].decode("ascii")
                at += 4 + m
                ver, size = struct.unpack_from(">II", tail, at)
                at += 8
                if at + size > len(tail):
                    return summary
                recs.append((name, cls, ver, tail[at : at + size]))
                at += size
            blocks.append(recs)
    except (struct.error, UnicodeDecodeError):
        return summary

    if not blocks:
        return summary
    for name, cls, _ver, payload in blocks[0]:
        if name == "Colorado" and len(payload) >= 4:
            sub = parse_tail_records(b"\x00\x00\x00\x00" + payload)
            signs = [k for k in sub if k[1] == "CFlyerState" and len(k[3]) >= 2]
            barns = [k for k in sub if k[1] == "CBarnFindState" and len(k[3]) >= 15]
            summary["tail/Colorado/signs"] = len(signs)
            summary["tail/Colorado/signs_found"] = sum(int(k[3][1]) for k in signs)
            summary["tail/Colorado/barns"] = len(barns)
            summary["tail/Colorado/barns_found"] = sum(
                1 for k in barns if struct.unpack_from(">I", k[3], 11)[0] == 2
            )
        elif cls == "CCarChallengeState" and len(payload) >= 4:
            try:
                (cars,) = struct.unpack_from(">I", payload, 0)
                cur, ch_total, ch_done = 4, 0, 0
                for _ in range(cars):
                    _car_id, n = struct.unpack_from(">II", payload, cur)
                    cur += 8
                    for _ in range(n):
                        _key, flag_a, _flag_b, blen = struct.unpack_from(">IBBI", payload, cur)
                        cur += 10 + blen
                        ch_total += 1
                        ch_done += int(flag_a != 0)
                summary["tail/CarChallenges/cars"] = cars
                summary["tail/CarChallenges/total"] = ch_total
                summary["tail/CarChallenges/completed"] = ch_done
            except struct.error:
                pass
    return summary


def parse_tail_records(buf: bytes) -> list[tuple[str, str, int, bytes]]:
    recs: list[tuple[str, str, int, bytes]] = []
    if len(buf) < 8:
        return recs
    _ver, count = struct.unpack_from(">II", buf, 0)
    at = 8
    for _ in range(count):
        (n,) = struct.unpack_from(">I", buf, at)
        name = buf[at + 4 : at + 4 + n].decode("ascii")
        at += 4 + n
        (m,) = struct.unpack_from(">I", buf, at)
        cls = buf[at + 4 : at + 4 + m].decode("ascii")
        at += 4 + m
        ver, size = struct.unpack_from(">II", buf, at)
        at += 8
        recs.append((name, cls, ver, buf[at : at + size]))
        at += size
    return recs


def _values_equal(a: Any, b: Any, float_tol: float = 1e-4) -> bool:
    if isinstance(a, float) or isinstance(b, float):
        if not isinstance(a, (int, float)) or not isinstance(b, (int, float)):
            return False
        if math.isnan(a) and math.isnan(b):
            return True
        return abs(float(a) - float(b)) <= float_tol * max(1.0, abs(float(a)), abs(float(b)))
    return a == b


def compare_profiles(oracle_body: Path, shift_body: Path) -> dict[str, Any]:
    od = decode_profile_body(oracle_body.read_bytes())
    sd = decode_profile_body(shift_body.read_bytes())

    o_flat = flatten_profile_fields(od.fields)
    s_flat = flatten_profile_fields(sd.fields)
    o_flat.update(parse_tail_summary(od.tail))
    s_flat.update(parse_tail_summary(sd.tail))

    if not o_flat:
        raise GameplayValidationError(f"Oracle ForzaProfile.body has 0 decoded fields: {oracle_body}")

    all_keys = sorted(set(o_flat) | set(s_flat))
    matched = 0
    diffs: list[dict[str, Any]] = []
    for k in all_keys:
        if k not in s_flat:
            diffs.append({"field": k, "kind": "missing_in_shift", "oracle": o_flat[k], "shift": None})
        elif k not in o_flat:
            diffs.append({"field": k, "kind": "extra_in_shift", "oracle": None, "shift": s_flat[k]})
        elif _values_equal(o_flat[k], s_flat[k]):
            matched += 1
        else:
            diffs.append({"field": k, "kind": "mismatch", "oracle": o_flat[k], "shift": s_flat[k]})

    score_pct = round(100.0 * matched / len(all_keys), 2)
    return {
        "fields_total": len(all_keys),
        "fields_matched": matched,
        "fields_diff": len(diffs),
        "score_pct": score_pct,
        "diffs": diffs[:100],
    }


def _canonical_cell(v: Any) -> Any:
    if isinstance(v, float):
        return round(v, 4)
    if isinstance(v, bytes):
        return v.hex()
    return v


def _load_sqlite_tables(db_path: Path) -> dict[str, dict[str, Any]]:
    try:
        conn = sqlite3.connect(f"file:{db_path}?mode=ro", uri=True)
    except sqlite3.Error as exc:
        raise GameplayValidationError(f"Failed to open SQLite {db_path}: {exc}") from exc
    out: dict[str, dict[str, Any]] = {}
    try:
        tables = [
            r[0]
            for r in conn.execute(
                "SELECT name FROM sqlite_master WHERE type='table' AND name NOT LIKE 'sqlite_%' ORDER BY name"
            ).fetchall()
        ]
        for t in tables:
            cols = [r[1] for r in conn.execute(f'PRAGMA table_info("{t}")').fetchall()]
            rows = [tuple(_canonical_cell(c) for c in row) for row in conn.execute(f'SELECT * FROM "{t}"').fetchall()]
            rows.sort(key=lambda r: tuple("" if x is None else str(x) for x in r))
            out[t] = {"columns": cols, "rows": rows}
    except sqlite3.Error as exc:
        raise GameplayValidationError(f"Corrupt SQLite {db_path}: {exc}") from exc
    finally:
        conn.close()
    return out


def compare_sqlite_dbs(oracle_db: Path, shift_db: Path) -> dict[str, Any]:
    otables = _load_sqlite_tables(oracle_db)
    stables = _load_sqlite_tables(shift_db)
    if not otables:
        raise GameplayValidationError(f"Oracle PlayerDatabase.sqlite has 0 tables: {oracle_db}")

    all_tables = sorted(set(otables) | set(stables))
    table_reports: dict[str, Any] = {}
    table_scores: list[float] = []
    diffs: list[dict[str, Any]] = []

    for tbl in all_tables:
        if tbl not in stables:
            table_reports[tbl] = {"status": "missing_in_shift", "oracle_rows": len(otables[tbl]["rows"]), "shift_rows": 0, "score_pct": 0.0}
            table_scores.append(0.0)
            diffs.append({"table": tbl, "kind": "missing_in_shift", "oracle_rows": len(otables[tbl]["rows"])})
            continue
        if tbl not in otables:
            table_reports[tbl] = {"status": "extra_in_shift", "oracle_rows": 0, "shift_rows": len(stables[tbl]["rows"]), "score_pct": 0.0}
            table_scores.append(0.0)
            diffs.append({"table": tbl, "kind": "extra_in_shift", "shift_rows": len(stables[tbl]["rows"])})
            continue

        ocols, scols = otables[tbl]["columns"], stables[tbl]["columns"]
        orows, srows = otables[tbl]["rows"], stables[tbl]["rows"]
        col_match = ocols == scols

        # Multiset overlap of canonicalized rows.
        from collections import Counter

        oc, sc = Counter(orows), Counter(srows)
        common = sum((oc & sc).values())
        union = sum((oc | sc).values())
        row_pct = 100.0 if union == 0 else (100.0 * common / union)
        tbl_pct = round(row_pct * (1.0 if col_match else 0.7), 2)
        table_scores.append(tbl_pct)
        table_reports[tbl] = {
            "status": "match" if (col_match and common == union) else "diff",
            "columns_match": col_match,
            "oracle_rows": len(orows),
            "shift_rows": len(srows),
            "matched_rows": common,
            "score_pct": tbl_pct,
        }
        if not col_match or common != union:
            diffs.append(
                {
                    "table": tbl,
                    "kind": "schema_diff" if not col_match else "row_diff",
                    "oracle_rows": len(orows),
                    "shift_rows": len(srows),
                    "matched_rows": common,
                    "missing_in_shift_sample": [list(r) for r in list((oc - sc).elements())[:5]],
                    "extra_in_shift_sample": [list(r) for r in list((sc - oc).elements())[:5]],
                }
            )

    score_pct = round(sum(table_scores) / len(table_scores), 2)
    return {
        "tables_total": len(all_tables),
        "tables_exact": sum(1 for v in table_reports.values() if v["status"] == "match"),
        "score_pct": score_pct,
        "tables": table_reports,
        "diffs": diffs[:60],
    }


def _merge_pillar3(game: str, parity_dir: Path | None = None) -> dict[str, Any]:
    """Delegate merge into physics_gameplay.json to diff-physics.py so weights stay single-sourced."""
    spec = importlib.util.spec_from_file_location("diff_physics_mod", Path(__file__).with_name("diff-physics.py"))
    assert spec and spec.loader
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)  # type: ignore[union-attr]
    return mod.merge_physics_gameplay(game, parity_dir=parity_dir)


def compare_profile_vs_json_summary(
    oracle_body: Path, oracle_db: Path | None, shift_json: Path
) -> dict[str, Any]:
    """Compare decoded retail ForzaProfile.body + PlayerDatabase.sqlite against
    `carview --export-profile-out` summary JSON, scoring both scalar accuracy and
    binary field coverage honestly."""
    od = decode_profile_body(oracle_body.read_bytes())
    o_flat = flatten_profile_fields(od.fields)
    o_flat.update(parse_tail_summary(od.tail))
    if not o_flat:
        raise GameplayValidationError(f"Oracle ForzaProfile.body has 0 decoded fields: {oracle_body}")

    try:
        sdoc = json.loads(shift_json.read_text(encoding="utf-8"))
    except Exception as exc:
        raise GameplayValidationError(f"Invalid Shift profile summary JSON {shift_json}: {exc}") from exc

    oracle_garage_count: int | None = None
    if oracle_db and oracle_db.is_file():
        conn = sqlite3.connect(str(oracle_db))
        try:
            row = conn.execute("SELECT COUNT(*) FROM Career_Garage").fetchone()
            if row is not None:
                oracle_garage_count = int(row[0])
        except sqlite3.Error:
            pass
        finally:
            conn.close()

    checks: list[tuple[str, Any, Any]] = [
        ("Main/Credits", o_flat.get("Main/Credits"), sdoc.get("credits")),
        ("Main/NumRaces", o_flat.get("Main/NumRaces"), sdoc.get("num_races")),
        ("Main/NumVictories", o_flat.get("Main/NumVictories"), sdoc.get("num_victories")),
    ]
    if oracle_garage_count is not None and "garage_cars" in sdoc:
        checks.append(("Career_Garage/count", oracle_garage_count, sdoc.get("garage_cars")))

    matched = 0
    diffs: list[dict[str, Any]] = []
    for key, oval, sval in checks:
        if oval is not None and sval is not None and _values_equal(oval, sval):
            matched += 1
        else:
            diffs.append({"field": key, "kind": "mismatch", "oracle": oval, "shift": sval})

    scalar_match_pct = round(100.0 * matched / max(1, len(checks)), 2)
    coverage_pct = round(100.0 * len(checks) / max(1, len(o_flat)), 2)
    # Honest composite: 50% scalar match on exported fields + 50% binary field coverage.
    score_pct = round(0.50 * scalar_match_pct + 0.50 * coverage_pct, 2)
    return {
        "mode": "json_summary_vs_binary_oracle",
        "oracle_fields_total": len(o_flat),
        "exported_checks": len(checks),
        "exported_matched": matched,
        "scalar_match_pct": scalar_match_pct,
        "binary_coverage_pct": coverage_pct,
        "fields_total": len(o_flat),
        "fields_matched": matched,
        "fields_diff": len(o_flat) - matched,
        "score_pct": score_pct,
        "diffs": diffs,
    }


def compare_gameplay(
    oracle_profile: Path | None,
    shift_profile: Path | None,
    oracle_db: Path | None,
    shift_db: Path | None,
    game: str = "fh1",
    parity_dir: Path | None = None,
    write_outputs: bool = True,
    shift_json: Path | None = None,
) -> dict[str, Any]:
    prof_res = None
    db_res = None
    if shift_json and shift_json.is_file() and oracle_profile and oracle_profile.is_file() and not (
        shift_profile and shift_profile.is_file()
    ):
        prof_res = compare_profile_vs_json_summary(oracle_profile, oracle_db, shift_json)
    else:
        if oracle_profile or shift_profile:
            if not (oracle_profile and oracle_profile.is_file() and shift_profile and shift_profile.is_file()):
                raise GameplayValidationError(
                    f"Both oracle and shift ForzaProfile.body must exist: {oracle_profile} vs {shift_profile}"
                )
            prof_res = compare_profiles(oracle_profile, shift_profile)
        if oracle_db or shift_db:
            if not (oracle_db and oracle_db.is_file() and shift_db and shift_db.is_file()):
                raise GameplayValidationError(
                    f"Both oracle and shift PlayerDatabase.sqlite must exist: {oracle_db} vs {shift_db}"
                )
            db_res = compare_sqlite_dbs(oracle_db, shift_db)

    if prof_res is None and db_res is None:
        raise GameplayValidationError("No ForzaProfile.body or PlayerDatabase.sqlite found to compare.")

    if prof_res is not None and db_res is not None:
        score_pct = round(0.50 * prof_res["score_pct"] + 0.50 * db_res["score_pct"], 2)
    elif prof_res is not None:
        score_pct = prof_res["score_pct"]
    else:
        assert db_res is not None
        score_pct = db_res["score_pct"]

    report = {
        "game": game,
        "status": "measured",
        "generated_at": datetime.now(timezone.utc).isoformat(),
        "score_pct": score_pct,
        "profile": prof_res,
        "database": db_res,
    }
    if write_outputs:
        pdir = parity_dir or (ROOT / "parity" / game)
        pdir.mkdir(parents=True, exist_ok=True)
        (pdir / "gameplay_parity.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
        _merge_pillar3(game, parity_dir=pdir)
    return report


def run_self_test() -> int:
    with tempfile.TemporaryDirectory() as td:
        tmp = Path(td)
        odir, sdir = tmp / "oracle", tmp / "shift"
        odir.mkdir()
        sdir.mkdir()

        def make_profile(credits: int, wristband: int, rally_xp: int) -> bytes:
            main = ProfileField(
                name="Main",
                kind=STRUCT_TYPE,
                children=[
                    ProfileField("Credits", 0x03, credits),
                    ProfileField("WristbandLevel", 0x03, wristband),
                    ProfileField("RallyXP", 0x03, rally_xp),
                    ProfileField("UpgradeDiscount", 0x09, 0.25),
                ],
            )
            return encode_profile_body([main])

        def make_db(path: Path, cars: list[tuple[int, int]], events: list[tuple[int, int]]) -> None:
            conn = sqlite3.connect(str(path))
            conn.execute("CREATE TABLE Career_Garage (Id INTEGER PRIMARY KEY, CarId INTEGER)")
            conn.execute("CREATE TABLE Career_EventResults (EventId INTEGER PRIMARY KEY, Place INTEGER)")
            conn.executemany("INSERT INTO Career_Garage VALUES (?, ?)", cars)
            conn.executemany("INSERT INTO Career_EventResults VALUES (?, ?)", events)
            conn.commit()
            conn.close()

        # 1. Identical saves -> 100.0%
        (odir / "ForzaProfile.body").write_bytes(make_profile(125000, 4, 9000))
        (sdir / "ForzaProfile.body").write_bytes(make_profile(125000, 4, 9000))
        make_db(odir / "PlayerDatabase.sqlite", [(1, 1323), (2, 1009)], [(10, 1), (11, 2)])
        make_db(sdir / "PlayerDatabase.sqlite", [(1, 1323), (2, 1009)], [(10, 1), (11, 2)])

        pdir = tmp / "parity_fh1"
        r_ok = compare_gameplay(
            odir / "ForzaProfile.body",
            sdir / "ForzaProfile.body",
            odir / "PlayerDatabase.sqlite",
            sdir / "PlayerDatabase.sqlite",
            game="fh1",
            parity_dir=pdir,
        )
        assert r_ok["score_pct"] == 100.0, r_ok

        # 2. Mutated credits & missing garage row -> drops score cleanly and reports exact diffs.
        (sdir / "ForzaProfile.body").write_bytes(make_profile(99999, 4, 9000))
        (sdir / "PlayerDatabase.sqlite").unlink()
        make_db(sdir / "PlayerDatabase.sqlite", [(1, 1323)], [(10, 1), (11, 3)])
        r_bad = compare_gameplay(
            odir / "ForzaProfile.body",
            sdir / "ForzaProfile.body",
            odir / "PlayerDatabase.sqlite",
            sdir / "PlayerDatabase.sqlite",
            game="fh1",
            parity_dir=pdir,
        )
        assert r_bad["score_pct"] < 80.0, r_bad
        assert r_bad["profile"]["fields_diff"] == 1, r_bad["profile"]
        assert r_bad["database"]["tables_exact"] == 0, r_bad["database"]

        # 3. Verify 0.60 * physics + 0.40 * gameplay merge math!
        (pdir / "physics_parity.json").write_text(
            json.dumps({"game": "fh1", "status": "measured", "score_pct": 90.0, "scenarios": {"a": {}}}),
            encoding="utf-8",
        )
        (pdir / "gameplay_parity.json").write_text(
            json.dumps({"game": "fh1", "status": "measured", "score_pct": 50.0}),
            encoding="utf-8",
        )
        merged = _merge_pillar3("fh1", parity_dir=pdir)
        expected = round(0.60 * 90.0 + 0.40 * 50.0, 2)
        assert merged["score_pct"] == expected, f"expected {expected}, got {merged}"

        # 4. Negative control: corrupt ForzaProfile.body fails cleanly (no vacuum 100%).
        corrupt = tmp / "corrupt.body"
        corrupt.write_bytes(b"\x00\x00\x00\x01\xFF\xFF")
        try:
            compare_profiles(corrupt, sdir / "ForzaProfile.body")
            raise AssertionError("Expected GameplayValidationError on corrupt body")
        except GameplayValidationError:
            pass

    print(
        f"diff-gameplay self-test PASSED: exact={r_ok['score_pct']:.2f}%, "
        f"mutated={r_bad['score_pct']:.2f}%, merged_60_40={merged['score_pct']:.2f}%"
    )
    return 0


def main() -> None:
    parser = argparse.ArgumentParser(description="SPVA Pillar 3 Gameplay & Save-State Diff Driver.")
    parser.add_argument("--self-test", action="store_true", help="Run synthetic & negative-control self-tests")
    parser.add_argument("--game", default="fh1")
    parser.add_argument("--oracle-dir", default="", help="Directory containing oracle ForzaProfile.body & PlayerDatabase.sqlite")
    parser.add_argument("--shift-dir", default="", help="Directory containing shift ForzaProfile.body & PlayerDatabase.sqlite")
    parser.add_argument("--oracle-profile", default="")
    parser.add_argument("--shift-profile", default="")
    parser.add_argument("--oracle-db", default="")
    parser.add_argument("--shift-db", default="")
    args = parser.parse_args()

    if args.self_test:
        sys.exit(run_self_test())

    odir = Path(args.oracle_dir) if args.oracle_dir else None
    sdir = Path(args.shift_dir) if args.shift_dir else None

    op = Path(args.oracle_profile) if args.oracle_profile else (odir / "ForzaProfile.body" if odir and (odir / "ForzaProfile.body").is_file() else None)
    sp = Path(args.shift_profile) if args.shift_profile else (sdir / "ForzaProfile.body" if sdir and (sdir / "ForzaProfile.body").is_file() else None)
    odb = Path(args.oracle_db) if args.oracle_db else (odir / "PlayerDatabase.sqlite" if odir and (odir / "PlayerDatabase.sqlite").is_file() else None)
    sdb = Path(args.shift_db) if args.shift_db else (sdir / "PlayerDatabase.sqlite" if sdir and (sdir / "PlayerDatabase.sqlite").is_file() else None)
    sjson = sdir / "profile_export.json" if sdir and (sdir / "profile_export.json").is_file() else None

    try:
        report = compare_gameplay(op, sp, odb, sdb, game=args.game, shift_json=sjson)
    except GameplayValidationError as exc:
        print(f"[diff-gameplay] VALIDATION ERROR: {exc}", file=sys.stderr)
        sys.exit(2)

    p_txt = f"{report['profile']['score_pct']:.2f}%" if report["profile"] else "n/a"
    d_txt = f"{report['database']['score_pct']:.2f}%" if report["database"] else "n/a"
    print(
        f"[diff-gameplay] {args.game}: profile={p_txt}, sqlite={d_txt} -> {report['score_pct']:.2f}% "
        f"(merged into parity/{args.game}/physics_gameplay.json)"
    )


if __name__ == "__main__":
    main()
