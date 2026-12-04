#!/usr/bin/env python3
"""Multi-title SQLite gamedb.slt schema differ (RE-08).

Compares SQLite schemas across Xbox 360 Forza titles (FH1, FH2, FM3, FM4)
directly from extracted folders, standalone .slt files, or Xbox 360 XISO ISOs.
Outputs added/removed tables, column deltas, and row-count summaries.
"""
from __future__ import annotations

import argparse
import importlib.util
import json
import pathlib
import sqlite3
import tempfile
from typing import Dict, List, Tuple


def _load_xiso_reader():
    mod_path = pathlib.Path(__file__).with_name("disc-census-multi.py")
    spec = importlib.util.spec_from_file_location("disc_census_multi", mod_path)
    assert spec and spec.loader
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod.XisoReader


def extract_db_bytes(source: pathlib.Path) -> bytes:
    if source.is_file() and source.suffix.lower() in (".slt", ".sqlite", ".db"):
        return source.read_bytes()
    if source.is_dir():
        for rel in ("media/db/gamedb.slt", "Media/DB/gamedb.slt", "gamedb.slt"):
            p = source / rel
            if p.is_file():
                return p.read_bytes()
        for p in source.rglob("*.slt"):
            if p.name.lower() == "gamedb.slt":
                return p.read_bytes()
        raise FileNotFoundError(f"gamedb.slt not found under {source}")
    XisoReader = _load_xiso_reader()
    with XisoReader(source) as iso:
        for rel, sector, sz in iso.walk():
            if rel.lower().endswith("gamedb.slt"):
                return iso.read_range(sector, sz)
    raise FileNotFoundError(f"gamedb.slt not found inside ISO {source}")


def inspect_schema(db_bytes: bytes) -> dict:
    with tempfile.NamedTemporaryFile(suffix=".slt", delete=False) as tf:
        tf.write(db_bytes)
        tmp_path = pathlib.Path(tf.name)
    try:
        conn = sqlite3.connect(f"file:{tmp_path}?mode=ro", uri=True)
        cur = conn.cursor()
        tables = [
            row[0]
            for row in cur.execute(
                "SELECT name FROM sqlite_master WHERE type='table' AND name NOT LIKE 'sqlite_%' ORDER BY name"
            ).fetchall()
        ]
        schema: Dict[str, dict] = {}
        for t in tables:
            cols = [
                {"name": r[1], "type": r[2], "notnull": bool(r[3]), "pk": bool(r[5])}
                for r in cur.execute(f'PRAGMA table_info("{t}")').fetchall()
            ]
            cnt = cur.execute(f'SELECT COUNT(*) FROM "{t}"').fetchone()[0]
            schema[t] = {"rows": cnt, "columns": cols}
        conn.close()
        return {"table_count": len(tables), "tables": schema}
    finally:
        tmp_path.unlink(missing_ok=True)


def diff_schemas(base_label: str, base: dict, target_label: str, target: dict) -> dict:
    bt = base["tables"]
    tt = target["tables"]
    bnames = set(bt.keys())
    tnames = set(tt.keys())
    added = sorted(tnames - bnames)
    removed = sorted(bnames - tnames)
    shared = sorted(bnames & tnames)

    col_diffs: List[dict] = []
    for t in shared:
        bc = {c["name"]: c["type"] for c in bt[t]["columns"]}
        tc = {c["name"]: c["type"] for c in tt[t]["columns"]}
        add_c = sorted(set(tc) - set(bc))
        rem_c = sorted(set(bc) - set(tc))
        retype = [
            {"column": k, "base": bc[k], "target": tc[k]}
            for k in sorted(set(bc) & set(tc))
            if bc[k].upper() != tc[k].upper()
        ]
        if add_c or rem_c or retype:
            col_diffs.append(
                {"table": t, "added_columns": add_c, "removed_columns": rem_c, "retyped": retype}
            )

    return {
        "base": base_label,
        "target": target_label,
        "base_tables": base["table_count"],
        "target_tables": target["table_count"],
        "shared_tables": len(shared),
        "added_tables": added,
        "removed_tables": removed,
        "column_diffs": col_diffs,
    }


def format_diff_md(diff: dict) -> str:
    lines = [
        f"## Schema Delta: {diff['base']} -> {diff['target']}",
        "",
        f"- **Tables:** {diff['base_tables']} -> {diff['target_tables']} "
        f"(shared: {diff['shared_tables']}, added: {len(diff['added_tables'])}, removed: {len(diff['removed_tables'])})",
        f"- **Shared tables with column diffs:** {len(diff['column_diffs'])}",
        "",
    ]
    if diff["added_tables"]:
        lines.append("### Added Tables")
        lines.append(", ".join(f"`{t}`" for t in diff["added_tables"]))
        lines.append("")
    if diff["removed_tables"]:
        lines.append("### Removed Tables")
        lines.append(", ".join(f"`{t}`" for t in diff["removed_tables"]))
        lines.append("")
    if diff["column_diffs"]:
        lines += [
            "### Column Deltas on Shared Tables",
            "",
            "| Table | Added Columns | Removed Columns | Retyped |",
            "| --- | --- | --- | --- |",
        ]
        for cd in diff["column_diffs"]:
            add_s = ", ".join(f"`{c}`" for c in cd["added_columns"]) or "—"
            rem_s = ", ".join(f"`{c}`" for c in cd["removed_columns"]) or "—"
            rt_s = ", ".join(f"`{r['column']}` ({r['base']}->{r['target']})" for r in cd["retyped"]) or "—"
            lines.append(f"| `{cd['table']}` | {add_s} | {rem_s} | {rt_s} |")
    return "\n".join(lines) + "\n"


def main() -> int:
    ap = argparse.ArgumentParser(description="Multi-title SQLite gamedb.slt schema differ (RE-08)")
    ap.add_argument("--base", type=pathlib.Path, required=True, help="Baseline gamedb.slt, folder, or XISO")
    ap.add_argument("--base-label", default="FH1")
    ap.add_argument("--target", type=pathlib.Path, required=True, help="Target gamedb.slt, folder, or XISO")
    ap.add_argument("--target-label", default="Target")
    ap.add_argument("--json", dest="json_out", type=pathlib.Path)
    ap.add_argument("--md", dest="md_out", type=pathlib.Path)
    args = ap.parse_args()

    base_s = inspect_schema(extract_db_bytes(args.base))
    targ_s = inspect_schema(extract_db_bytes(args.target))
    d = diff_schemas(args.base_label, base_s, args.target_label, targ_s)
    if args.json_out:
        args.json_out.parent.mkdir(parents=True, exist_ok=True)
        args.json_out.write_text(json.dumps(d, indent=2), encoding="utf-8")
    md = format_diff_md(d)
    if args.md_out:
        args.md_out.parent.mkdir(parents=True, exist_ok=True)
        args.md_out.write_text(md, encoding="utf-8")
    else:
        print(md)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
