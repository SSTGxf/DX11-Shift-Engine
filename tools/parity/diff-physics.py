#!/usr/bin/env python3
"""SPVA Pillar 3 — 60 Hz Lockstep Physics & Telemetry Diff Driver.

Compares retail oracle telemetry (`oracle-lap.py` JSONL, raw `physics-oracle.bin`,
or maneuver JSONL) against Shift Engine headless telemetry (`--physics-jsonl` or
pretty-printed `--telemetry-json`), strictly aligned on simulated time `t_s >= 0.0`:
  - Filters out non-telemetry summary events (`dlc.rally.race_trace`, etc.)
  - Parses `oracle-lap.py` packed `cars` string (`idx:car:lap:speed:rpm:gear:gas:brake:steer`)
  - Fails hard (exit 2) on missing required fields (`pos`, `speed`) or overlap < 1.0 s
  - Computes full-run metrics AND short-horizon 2.0 s window drift metrics
  - Aggregates across maneuvers inside `parity/<game>/physics_parity.json`
  - Merges `0.60 * physics + 0.40 * gameplay` into `parity/<game>/physics_gameplay.json`

Usage:
  python tools/parity/diff-physics.py --game fh1 --oracle <lap.jsonl> --shift <shift.jsonl> --name accel_0_100
  python tools/parity/diff-physics.py --game fh1 --battery-dir <dir_with_oracle_and_shift>
  python tools/parity/diff-physics.py --self-test
"""
from __future__ import annotations

import argparse
import bisect
import json
import math
import struct
import sys
import tempfile
from datetime import datetime, timezone
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[2]

CANONICAL_MANEUVERS = (
    "accel_0_100",
    "braking_100_0",
    "skidpad",
    "slalom",
    "drift",
    "jump_landing",
    "surface_transition",
    "wall_graze",
    "reverse_trap",
    "rally_vs_stock",
)

# Events that are summary/lifecycle records, never per-tick physics samples.
NON_TELEMETRY_EVENTS = {
    "dlc.rally.race_trace",
    "fh1.render_test.configured",
    "fh1.render_test.logical_clock",
    "fh1.render_test.complete",
    "session_summary",
}

_PO_HEADER = struct.Struct("<IHHIIQddIIIIIIQ")
_PO_MAGIC = 0x544F5350
_PO_DYN = 0xAD0
_PO_CONTROLS = _PO_DYN + 3904
_PO_POSITION = 0x4EA0
_PO_VELOCITY = 0xC0
_PO_ROWS = (0x70, 0x80, 0x90)


class PhysicsValidationError(ValueError):
    """Raised when telemetry inputs fail schema or overlap requirements."""


def _parse_cars_field(raw: Any) -> dict[str, Any]:
    """Parse oracle-lap.py `cars` field: `0:R34:0:<speed>:<rpm>:<gear>:<gas>:<brake>:<steer>`."""
    if not isinstance(raw, str) or ":" not in raw:
        return {}
    # May contain pipe- or comma-separated cars; slot 0 is the player car.
    first = raw.split("|")[0].split(",")[0].strip()
    parts = first.split(":")
    if len(parts) < 9:
        return {}
    try:
        return {
            "speed_mps": float(parts[3]),
            "rpm": float(parts[4]),
            "gear": int(round(float(parts[5]))),
            "gas": float(parts[6]),
            "brake": float(parts[7]),
            "steer": float(parts[8]),
        }
    except (ValueError, IndexError):
        return {}


def _normalize_record(r: dict[str, Any], default_hz: float = 60.0) -> dict[str, Any] | None:
    """Normalize a single telemetry dict; returns None for non-telemetry events."""
    if not isinstance(r, dict):
        return None
    ev = r.get("event")
    if isinstance(ev, str):
        if ev in NON_TELEMETRY_EVENTS:
            return None
        # Only accept physics_trace events if an event key is present.
        if ev != "fh1.physics_trace" and "physics" not in ev.lower():
            return None

    cars_parsed = _parse_cars_field(r.get("cars"))

    # Timestamp (seconds)
    t_s: float | None = None
    if "t_s" in r and r["t_s"] is not None:
        t_s = float(r["t_s"])
    elif "t" in r and r["t"] is not None:
        t_s = float(r["t"])
    elif "time_s" in r and r["time_s"] is not None:
        t_s = float(r["time_s"])
    elif "frame" in r and r["frame"] is not None:
        t_s = float(r["frame"]) / default_hz

    # Position (x, y, z)
    pos: tuple[float, float, float] | None = None
    if isinstance(r.get("pos"), list) and len(r["pos"]) >= 3:
        pos = (float(r["pos"][0]), float(r["pos"][1]), float(r["pos"][2]))
    elif all(k in r and r[k] is not None for k in ("x", "y", "z")):
        pos = (float(r["x"]), float(r["y"]), float(r["z"]))

    # Velocity (vx, vy, vz)
    vel: tuple[float, float, float] | None = None
    if isinstance(r.get("vel"), list) and len(r["vel"]) >= 3:
        vel = (float(r["vel"][0]), float(r["vel"][1]), float(r["vel"][2]))
    elif all(k in r and r[k] is not None for k in ("vx", "vy", "vz")):
        vel = (float(r["vx"]), float(r["vy"]), float(r["vz"]))

    # Speed (m/s) & optional signed forward_speed_mps
    forward_speed_mps: float | None = None
    if "forward_speed_mps" in r and r["forward_speed_mps"] is not None:
        forward_speed_mps = float(r["forward_speed_mps"])

    speed_mps: float | None = None
    if "speed_mps" in r and r["speed_mps"] is not None:
        speed_mps = float(r["speed_mps"])
    elif forward_speed_mps is not None:
        speed_mps = forward_speed_mps
    elif "speed_kmh" in r and r["speed_kmh"] is not None:
        speed_mps = float(r["speed_kmh"]) / 3.6
    elif "speed_mph" in r and r["speed_mph"] is not None:
        speed_mps = float(r["speed_mph"]) * 0.44704
    elif "speed_mps" in cars_parsed:
        speed_mps = cars_parsed["speed_mps"]
    elif vel is not None:
        speed_mps = math.sqrt(vel[0] ** 2 + vel[1] ** 2 + vel[2] ** 2)

    # Yaw (degrees)
    yaw_deg: float | None = None
    if "yaw_deg" in r and r["yaw_deg"] is not None:
        yaw_deg = float(r["yaw_deg"])
    elif isinstance(r.get("forward"), list) and len(r["forward"]) >= 3:
        yaw_deg = math.degrees(math.atan2(float(r["forward"][0]), float(r["forward"][2])))

    # RPM & Gear
    rpm: float | None = None
    if "rpm" in r and r["rpm"] is not None:
        rpm = float(r["rpm"])
    elif "rpm" in cars_parsed:
        rpm = cars_parsed["rpm"]

    gear: int | None = None
    if "gear" in r and r["gear"] is not None:
        gear = int(round(float(r["gear"])))
    elif "gear" in cars_parsed:
        gear = cars_parsed["gear"]

    return {
        "t_s": t_s,
        "pos": pos,
        "vel": vel,
        "speed_mps": speed_mps,
        "forward_speed_mps": forward_speed_mps,
        "yaw_deg": yaw_deg,
        "rpm": rpm,
        "gear": gear,
        "gas": float(r["gas"]) if "gas" in r and r["gas"] is not None else cars_parsed.get("gas"),
        "brake": float(r["brake"]) if "brake" in r and r["brake"] is not None else cars_parsed.get("brake"),
        "steer": float(r["steer"]) if "steer" in r and r["steer"] is not None else cars_parsed.get("steer"),
    }


def _load_physics_oracle_bin(path: Path) -> list[dict[str, Any]]:
    steps: list[dict[str, Any]] = []
    t: float | None = None
    with path.open("rb") as stream:
        while True:
            head = stream.read(_PO_HEADER.size)
            if len(head) < _PO_HEADER.size:
                break
            magic, _, kind, window, _tick, _frame, dt, _gdt, _body, size, *_ = _PO_HEADER.unpack(head)
            if magic != _PO_MAGIC:
                raise PhysicsValidationError(f"Bad physics-oracle.bin magic in {path}")
            blob = stream.read(size)
            if len(blob) < size:
                break
            if kind != 0 or window != 0:
                continue
            if t is None:
                t = float(_frame) / 60.0 if _frame > 0 else 0.0
            pos = struct.unpack_from(">fff", blob, _PO_POSITION)
            vel = struct.unpack_from(">fff", blob, _PO_VELOCITY)
            fwd = struct.unpack_from(">fff", blob, _PO_ROWS[2])
            raw_gear = blob[_PO_DYN + 2240]
            gear = -1 if raw_gear == 0 else (0 if raw_gear >= 9 else int(raw_gear))
            fwd_norm = math.sqrt(fwd[0] ** 2 + fwd[1] ** 2 + fwd[2] ** 2)
            fwd_spd = (
                (vel[0] * fwd[0] + vel[1] * fwd[1] + vel[2] * fwd[2]) / fwd_norm
                if fwd_norm > 1e-6
                else struct.unpack_from(">f", blob, _PO_DYN + 3128)[0]
            )
            steps.append(
                {
                    "t_s": t,
                    "pos": pos,
                    "vel": vel,
                    "speed_mps": struct.unpack_from(">f", blob, _PO_DYN + 3128)[0],
                    "forward_speed_mps": fwd_spd,
                    "yaw_deg": math.degrees(math.atan2(fwd[0], fwd[2])),
                    "rpm": struct.unpack_from(">f", blob, _PO_DYN + 324)[0] * 60.0 / (2.0 * math.pi),
                    "gear": gear,
                    "gas": struct.unpack_from(">f", blob, _PO_CONTROLS)[0],
                    "brake": struct.unpack_from(">f", blob, _PO_CONTROLS + 4)[0],
                    "steer": struct.unpack_from(">f", blob, _PO_CONTROLS + 8)[0],
                }
            )
            t += abs(dt)
    return steps


def load_telemetry(
    path: Path, label: str = "trace", default_hz: float = 60.0, allow_no_pos: bool = False
) -> list[dict[str, Any]]:
    """Load oracle-lap JSONL, carview --physics-jsonl, pretty-printed --telemetry-json, or physics-oracle.bin."""
    if not path.is_file():
        raise PhysicsValidationError(f"{label} file not found: {path}")

    raw_bytes = path.read_bytes()
    if len(raw_bytes) >= 4 and struct.unpack_from("<I", raw_bytes, 0)[0] == _PO_MAGIC:
        rows = _load_physics_oracle_bin(path)
    else:
        text = raw_bytes.decode("utf-8", errors="replace").strip()
        if not text:
            raise PhysicsValidationError(f"{label} is empty: {path}")

        raw_records: list[dict[str, Any]] = []
        parsed_full = False
        # First try full JSON document (handles pretty-printed carview --telemetry-json with frames[]).
        try:
            obj = json.loads(text)
            if isinstance(obj, dict) and isinstance(obj.get("frames"), list):
                raw_records = [item for item in obj["frames"] if isinstance(item, dict)]
                parsed_full = True
            elif isinstance(obj, list):
                raw_records = [item for item in obj if isinstance(item, dict)]
                parsed_full = True
            elif isinstance(obj, dict):
                raw_records = [obj]
                parsed_full = True
        except json.JSONDecodeError:
            parsed_full = False

        if not parsed_full:
            # Parse as JSONL line-by-line.
            for ln in text.splitlines():
                ln = ln.strip()
                if not ln:
                    continue
                try:
                    item = json.loads(ln)
                except json.JSONDecodeError:
                    continue
                if isinstance(item, dict):
                    raw_records.append(item)

        rows = []
        for r in raw_records:
            norm = _normalize_record(r, default_hz=default_hz)
            if norm is not None:
                rows.append(norm)

    if not rows:
        raise PhysicsValidationError(f"{label} yielded 0 telemetry records: {path}")

    # Strict schema validation: require timestamps, pos, and speed_mps.
    missing_t = sum(1 for r in rows if r["t_s"] is None)
    missing_pos = sum(1 for r in rows if r["pos"] is None)
    missing_spd = sum(1 for r in rows if r["speed_mps"] is None)
    if missing_t == len(rows):
        raise PhysicsValidationError(f"{label} missing required timestamp field (`t_s`/`t`/`frame`): {path}")
    if missing_pos == len(rows) and not allow_no_pos:
        raise PhysicsValidationError(f"{label} missing required position field (`pos` or `x,y,z`): {path}")
    if missing_spd == len(rows):
        raise PhysicsValidationError(f"{label} missing required speed field (`speed_mps`/`speed_kmh`/`cars`/`vel`): {path}")

    if allow_no_pos and missing_pos == len(rows):
        valid = [r for r in rows if r["t_s"] is not None and r["speed_mps"] is not None]
    else:
        valid = [r for r in rows if r["t_s"] is not None and r["pos"] is not None and r["speed_mps"] is not None]
    if not valid:
        raise PhysicsValidationError(f"{label} has no complete telemetry samples: {path}")

    # Keep simulated time t_s >= 0.0 (excludes oracle-lap.py pre-GO countdown samples at t_s = -2.0..0).
    post_go = [r for r in valid if r["t_s"] >= -1e-6]
    if not post_go:
        raise PhysicsValidationError(f"{label} has no samples with simulated time t_s >= 0.0: {path}")

    post_go.sort(key=lambda r: r["t_s"])
    # Deduplicate identical timestamps (keep last).
    dedup: list[dict[str, Any]] = []
    for r in post_go:
        if dedup and abs(r["t_s"] - dedup[-1]["t_s"]) < 1e-7:
            dedup[-1] = r
        else:
            dedup.append(r)
    return dedup


def _angle_diff_deg(a: float, b: float) -> float:
    return ((a - b + 180.0) % 360.0) - 180.0


def _lerp_angle_deg(a: float, b: float, u: float) -> float:
    return a + _angle_diff_deg(b, a) * u


def _interp_sample(rows: list[dict[str, Any]], times: list[float], t: float) -> dict[str, Any]:
    i = max(0, min(bisect.bisect_right(times, t) - 1, len(rows) - 2))
    a, b = rows[i], rows[i + 1]
    dt = b["t_s"] - a["t_s"]
    u = 0.0 if dt <= 1e-12 else min(1.0, max(0.0, (t - a["t_s"]) / dt))
    pa, pb = a["pos"], b["pos"]
    pos = (
        (pa[0] + (pb[0] - pa[0]) * u, pa[1] + (pb[1] - pa[1]) * u, pa[2] + (pb[2] - pa[2]) * u)
        if (pa is not None and pb is not None)
        else None
    )
    spd = a["speed_mps"] + (b["speed_mps"] - a["speed_mps"]) * u
    fwd_spd = None
    if a.get("forward_speed_mps") is not None and b.get("forward_speed_mps") is not None:
        fwd_spd = a["forward_speed_mps"] + (b["forward_speed_mps"] - a["forward_speed_mps"]) * u
    yaw = None
    if a["yaw_deg"] is not None and b["yaw_deg"] is not None:
        yaw = _lerp_angle_deg(a["yaw_deg"], b["yaw_deg"], u)
    rpm = None
    if a["rpm"] is not None and b["rpm"] is not None:
        rpm = a["rpm"] + (b["rpm"] - a["rpm"]) * u
    gas = None
    if a.get("gas") is not None and b.get("gas") is not None:
        gas = a["gas"] + (b["gas"] - a["gas"]) * u
    brake = None
    if a.get("brake") is not None and b.get("brake") is not None:
        brake = a["brake"] + (b["brake"] - a["brake"]) * u
    near = a if u < 0.5 else b
    return {
        "t_s": t,
        "pos": pos,
        "speed_mps": spd,
        "forward_speed_mps": fwd_spd,
        "yaw_deg": yaw,
        "rpm": rpm,
        "gear": near["gear"],
        "gas": gas,
        "brake": brake,
    }


def _is_active_sample(r: dict[str, Any]) -> bool:
    spd = r.get("speed_mps")
    if spd is not None and abs(float(spd)) > 0.2:
        return True
    gas = r.get("gas")
    if gas is not None and float(gas) > 0.05:
        return True
    brake = r.get("brake")
    if brake is not None and float(brake) > 0.05:
        return True
    return False


def _select_speed_compare_mode(
    grid_o: list[dict[str, Any]], grid_s: list[dict[str, Any]]
) -> tuple[str, bool]:
    """Choose 'signed' vs 'magnitude' speed comparison, returning (mode, use_forward_speed)."""
    o_has_fwd = all(r.get("forward_speed_mps") is not None for r in grid_o)
    s_has_fwd = all(r.get("forward_speed_mps") is not None for r in grid_s)
    if o_has_fwd and s_has_fwd:
        return "signed", True

    o_has_neg = any(r["speed_mps"] < -0.05 for r in grid_o)
    if o_has_neg:
        return "signed", False

    # Oracle has no negative speed values (e.g. unsigned scalar magnitude from fh1.physics_trace).
    o_reverse_pos = any(r.get("gear") is not None and r["gear"] < 0 and r["speed_mps"] > 0.1 for r in grid_o)
    s_has_neg = any(r["speed_mps"] < -0.05 for r in grid_s)
    if o_reverse_pos or s_has_neg:
        return "magnitude", False

    return "signed", False


def compare_traces(
    oracle_path: Path,
    shift_path: Path,
    scenario: str = "oracle_lap",
    hz: float = 60.0,
    min_overlap_s: float = 1.0,
    window_s: float = 2.0,
    allow_no_pos: bool = False,
    trim_idle: bool = True,
) -> dict[str, Any]:
    """Align oracle & shift telemetry on simulated time `t_s >= 0.0` and compute full + 2s-window metrics."""
    orows = load_telemetry(oracle_path, label="oracle", default_hz=hz, allow_no_pos=allow_no_pos)
    srows = load_telemetry(shift_path, label="shift", default_hz=hz, allow_no_pos=allow_no_pos)

    if len(orows) < 2 or len(srows) < 2:
        raise PhysicsValidationError("Need at least 2 samples per trace for time interpolation.")

    otimes = [r["t_s"] for r in orows]
    stimes = [r["t_s"] for r in srows]
    t_start_raw = max(otimes[0], stimes[0])
    t_end = min(otimes[-1], stimes[-1])
    overlap_raw_s = t_end - t_start_raw
    if overlap_raw_s < min_overlap_s:
        raise PhysicsValidationError(
            f"Overlapping simulated duration {overlap_raw_s:.3f}s < required {min_overlap_s:.3f}s "
            f"(oracle=[{otimes[0]:.3f}, {otimes[-1]:.3f}], shift=[{stimes[0]:.3f}, {stimes[-1]:.3f}])"
        )

    # Idle pre-roll trim: slice overlap window to start 0.5 s before first active sample in either trace.
    t_start = t_start_raw
    trimmed_idle_s = 0.0
    if trim_idle:
        first_active: float | None = None
        for r in orows:
            if t_start_raw <= r["t_s"] <= t_end and _is_active_sample(r):
                first_active = r["t_s"] if first_active is None else min(first_active, r["t_s"])
                break
        for r in srows:
            if t_start_raw <= r["t_s"] <= t_end and _is_active_sample(r):
                first_active = r["t_s"] if first_active is None else min(first_active, r["t_s"])
                break
        if first_active is not None:
            cand_start = max(t_start_raw, first_active - 0.5)
            if cand_start > t_start_raw + 1e-6 and (t_end - cand_start) >= min_overlap_s:
                t_start = cand_start
                trimmed_idle_s = t_start - t_start_raw

    overlap_s = t_end - t_start
    n = int(math.floor(overlap_s * hz)) + 1
    grid_o = [_interp_sample(orows, otimes, t_start + k / hz) for k in range(n)]
    grid_s = [_interp_sample(srows, stimes, t_start + k / hz) for k in range(n)]

    speed_compare_mode, use_fwd_speed = _select_speed_compare_mode(grid_o, grid_s)

    def _eff_speed(sample: dict[str, Any]) -> float:
        val = float(sample["forward_speed_mps"]) if use_fwd_speed else float(sample["speed_mps"])
        return abs(val) if speed_compare_mode == "magnitude" else val

    pos_sq = 0.0
    pos_n = 0
    spd_sq = 0.0
    spd_ref_sq = 0.0
    yaw_sq = 0.0
    yaw_n = 0
    rpm_sq = 0.0
    rpm_ref_sq = 0.0
    rpm_n = 0
    gear_match = 0
    gear_n = 0

    for o, s in zip(grid_o, grid_s):
        po, ps = o["pos"], s["pos"]
        if po is not None and ps is not None:
            pos_sq += (po[0] - ps[0]) ** 2 + (po[1] - ps[1]) ** 2 + (po[2] - ps[2]) ** 2
            pos_n += 1
        so, ss = _eff_speed(o), _eff_speed(s)
        spd_sq += (so - ss) ** 2
        spd_ref_sq += max(1.0, so * so)
        if o["yaw_deg"] is not None and s["yaw_deg"] is not None:
            dy = _angle_diff_deg(o["yaw_deg"], s["yaw_deg"])
            yaw_sq += dy * dy
            yaw_n += 1
        if o["rpm"] is not None and s["rpm"] is not None:
            rpm_sq += (o["rpm"] - s["rpm"]) ** 2
            rpm_ref_sq += max(500.0 ** 2, o["rpm"] ** 2)
            rpm_n += 1
        if o["gear"] is not None and s["gear"] is not None:
            gear_n += 1
            if o["gear"] == s["gear"]:
                gear_match += 1

    has_pos = pos_n > 0
    pos_rms = math.sqrt(pos_sq / pos_n) if has_pos else None
    spd_rms = math.sqrt(spd_sq / n)
    spd_rel_pct = 100.0 * math.sqrt(spd_sq / max(1e-6, spd_ref_sq))
    yaw_rms = math.sqrt(yaw_sq / yaw_n) if yaw_n > 0 else None
    rpm_rel_pct = (100.0 * math.sqrt(rpm_sq / max(1e-6, rpm_ref_sq))) if rpm_n > 0 else None
    gear_pct = (100.0 * gear_match / gear_n) if gear_n > 0 else None

    # Short-horizon 2.0 s window drift (isolates per-step integration divergence from cumulative butterfly drift).
    win_steps = max(2, int(round(window_s * hz)))
    w_pos_sq_list: list[float] = []
    w_max_pos_err = 0.0
    w_spd_sq_list: list[float] = []
    w_yaw_sq_list: list[float] = []
    win_count = 0

    for start_i in range(0, n, win_steps):
        end_i = min(n, start_i + win_steps)
        if end_i - start_i < max(2, int(0.5 * hz)):
            continue
        win_count += 1
        o0, s0 = grid_o[start_i], grid_s[start_i]
        p_o0, p_s0 = o0["pos"], s0["pos"]
        for k in range(start_i, end_i):
            ok, sk = grid_o[k], grid_s[k]
            if has_pos and p_o0 is not None and p_s0 is not None and ok["pos"] is not None and sk["pos"] is not None:
                do = (ok["pos"][0] - p_o0[0], ok["pos"][1] - p_o0[1], ok["pos"][2] - p_o0[2])
                ds = (sk["pos"][0] - p_s0[0], sk["pos"][1] - p_s0[1], sk["pos"][2] - p_s0[2])
                err_sq = (do[0] - ds[0]) ** 2 + (do[1] - ds[1]) ** 2 + (do[2] - ds[2]) ** 2
                w_pos_sq_list.append(err_sq)
                w_max_pos_err = max(w_max_pos_err, math.sqrt(err_sq))
            w_spd_sq_list.append((_eff_speed(ok) - _eff_speed(sk)) ** 2)
            if ok["yaw_deg"] is not None and sk["yaw_deg"] is not None:
                dy = _angle_diff_deg(ok["yaw_deg"], sk["yaw_deg"])
                w_yaw_sq_list.append(dy * dy)

    win_pos_rms = (math.sqrt(sum(w_pos_sq_list) / len(w_pos_sq_list)) if w_pos_sq_list else pos_rms) if has_pos else None
    win_spd_rms = math.sqrt(sum(w_spd_sq_list) / len(w_spd_sq_list)) if w_spd_sq_list else spd_rms
    win_yaw_rms = math.sqrt(sum(w_yaw_sq_list) / len(w_yaw_sq_list)) if w_yaw_sq_list else yaw_rms

    # Composite physics parity score (weighted across available validated metrics; never fabricates missing channels).
    spd_score = max(0.0, min(100.0, 100.0 - max(0.0, spd_rel_pct - 0.5) * 3.0))

    terms: list[tuple[float, float]] = [(0.40, spd_score)]
    if has_pos and pos_rms is not None and win_pos_rms is not None:
        pos_score = max(0.0, min(100.0, 100.0 - max(0.0, win_pos_rms - 0.25) * 6.0 - max(0.0, pos_rms - 0.5) * 2.5))
        terms.insert(0, (0.45, pos_score))
    if yaw_rms is not None:
        yaw_score = max(0.0, min(100.0, 100.0 - max(0.0, yaw_rms - 1.0) * 4.0))
        terms.append((0.05, yaw_score))
    if rpm_rel_pct is not None:
        rpm_score = max(0.0, min(100.0, 100.0 - max(0.0, rpm_rel_pct - 1.0) * 2.5))
        terms.append((0.15 if not has_pos else 0.05, rpm_score))
    if gear_pct is not None:
        terms.append((0.15 if not has_pos else 0.05, gear_pct))

    w_sum = sum(w for w, _ in terms)
    score_pct = round(sum(w * v for w, v in terms) / w_sum, 2)

    return {
        "scenario": scenario,
        "measured_at": datetime.now(timezone.utc).isoformat(),
        "oracle_file": str(oracle_path),
        "shift_file": str(shift_path),
        "position_tracked": has_pos,
        "speed_compare_mode": speed_compare_mode,
        "trimmed_idle_s": round(trimmed_idle_s, 4),
        "samples_compared": n,
        "overlap_start_s": round(t_start, 4),
        "overlap_end_s": round(t_end, 4),
        "overlap_duration_s": round(overlap_s, 4),
        "pos_rms_m": round(pos_rms, 4) if pos_rms is not None else None,
        "speed_rms_mps": round(spd_rms, 4),
        "speed_rel_err_pct": round(spd_rel_pct, 3),
        "yaw_rms_deg": round(yaw_rms, 3) if yaw_rms is not None else None,
        "rpm_rel_err_pct": round(rpm_rel_pct, 3) if rpm_rel_pct is not None else None,
        "gear_match_pct": round(gear_pct, 2) if gear_pct is not None else None,
        "window_s": window_s,
        "window_count": win_count,
        "window_2s_pos_rms_m": round(win_pos_rms, 4) if win_pos_rms is not None else None,
        "window_2s_max_pos_err_m": round(w_max_pos_err, 4) if has_pos else None,
        "window_2s_speed_rms_mps": round(win_spd_rms, 4),
        "window_2s_yaw_rms_deg": round(win_yaw_rms, 3) if win_yaw_rms is not None else None,
        "score_pct": score_pct,
    }


def merge_physics_gameplay(game: str, parity_dir: Path | None = None) -> dict[str, Any]:
    """Combine `physics_parity.json` (0.60) + `gameplay_parity.json` (0.40) into `physics_gameplay.json`."""
    pdir = parity_dir or (ROOT / "parity" / game)
    pdir.mkdir(parents=True, exist_ok=True)
    phys_path = pdir / "physics_parity.json"
    game_path = pdir / "gameplay_parity.json"

    phys = json.loads(phys_path.read_text(encoding="utf-8")) if phys_path.is_file() else None
    gplay = json.loads(game_path.read_text(encoding="utf-8")) if game_path.is_file() else None

    phys_ok = bool(phys and phys.get("status") == "measured" and phys.get("score_pct") is not None)
    game_ok = bool(gplay and gplay.get("status") == "measured" and gplay.get("score_pct") is not None)

    if phys_ok and game_ok:
        combined = round(0.60 * float(phys["score_pct"]) + 0.40 * float(gplay["score_pct"]), 2)
        status = "measured"
    elif phys_ok:
        combined = round(float(phys["score_pct"]), 2)
        status = "measured"
    elif game_ok:
        combined = round(float(gplay["score_pct"]), 2)
        status = "measured"
    else:
        combined = None
        status = "pending_oracle"

    merged = {
        "game": game,
        "pillar": "p3_physics_gameplay",
        "status": status,
        "generated_at": datetime.now(timezone.utc).isoformat(),
        "weights": {"physics": 0.60, "gameplay": 0.40},
        "physics_status": "measured" if phys_ok else "pending_oracle",
        "physics_score_pct": float(phys["score_pct"]) if phys_ok else None,
        "physics_scenarios": len(phys.get("scenarios", {})) if phys_ok else 0,
        "gameplay_status": "measured" if game_ok else "pending_oracle",
        "gameplay_score_pct": float(gplay["score_pct"]) if game_ok else None,
        "score_pct": combined,
    }
    out_path = pdir / "physics_gameplay.json"
    out_path.write_text(json.dumps(merged, indent=2) + "\n", encoding="utf-8")
    return merged


def update_physics_report(
    game: str,
    new_scenarios: dict[str, dict[str, Any]],
    parity_dir: Path | None = None,
) -> dict[str, Any]:
    """Merge scenario results into `parity/<game>/physics_parity.json` without clobbering prior maneuvers."""
    pdir = parity_dir or (ROOT / "parity" / game)
    pdir.mkdir(parents=True, exist_ok=True)
    phys_path = pdir / "physics_parity.json"

    existing_scenarios: dict[str, dict[str, Any]] = {}
    if phys_path.is_file():
        try:
            old = json.loads(phys_path.read_text(encoding="utf-8"))
            if isinstance(old.get("scenarios"), dict):
                existing_scenarios.update(old["scenarios"])
        except Exception:
            pass

    existing_scenarios.update(new_scenarios)
    scores = [float(s["score_pct"]) for s in existing_scenarios.values() if s.get("score_pct") is not None]
    agg_score = round(sum(scores) / len(scores), 2) if scores else 0.0

    report = {
        "game": game,
        "status": "measured" if scores else "pending_oracle",
        "generated_at": datetime.now(timezone.utc).isoformat(),
        "scenarios_measured": len(existing_scenarios),
        "canonical_maneuvers_total": len(CANONICAL_MANEUVERS),
        "score_pct": agg_score,
        "scenarios": existing_scenarios,
    }
    phys_path.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    merge_physics_gameplay(game, parity_dir=pdir)
    return report


def run_self_test() -> int:
    with tempfile.TemporaryDirectory() as td:
        tmp = Path(td)

        # 1. Negative control: mismatched schema (missing pos & speed) MUST fail!
        bad_o = tmp / "bad_oracle.jsonl"
        bad_s = tmp / "bad_shift.jsonl"
        bad_o.write_text('{"foo": 1, "bar": 2}\n{"foo": 3, "bar": 4}\n', encoding="utf-8")
        bad_s.write_text('{"foo": 1, "bar": 2}\n{"foo": 3, "bar": 4}\n', encoding="utf-8")
        try:
            compare_traces(bad_o, bad_s, scenario="bad")
            raise AssertionError("Expected PhysicsValidationError on mismatched schema")
        except PhysicsValidationError:
            pass

        # 2. Negative control: overlapping duration < 1.0s MUST fail!
        short_o = tmp / "short_o.jsonl"
        short_s = tmp / "short_s.jsonl"
        short_lines = [
            json.dumps({"t_s": k / 60.0, "x": k * 0.2, "y": 0.0, "z": 0.0, "speed_mps": 12.0})
            for k in range(25)  # 0.4 s
        ]
        short_o.write_text("\n".join(short_lines) + "\n", encoding="utf-8")
        short_s.write_text("\n".join(short_lines) + "\n", encoding="utf-8")
        try:
            compare_traces(short_o, short_s, scenario="short")
            raise AssertionError("Expected PhysicsValidationError on <1.0s overlap")
        except PhysicsValidationError:
            pass

        # 3. Pre-GO alignment (t_s = -2.0..3.0 with dlc.rally.race_trace tail) vs Shift starting at t_s = 0.0!
        oracle_lap = tmp / "oracle_lap.jsonl"
        shift_jsonl = tmp / "shift_physics.jsonl"
        o_lines = []
        s_lines = []
        for k in range(-120, 241):  # -2.0 s .. +4.0 s
            t = k / 60.0
            # Car sits still before t = 0, then accelerates at 5 m/s^2 along +Z.
            spd = 0.0 if t < 0.0 else 5.0 * t
            z = 0.0 if t < 0.0 else 2.5 * t * t
            rpm = 1000.0 + spd * 200.0
            gear = 1 if spd < 10.0 else 2
            o_lines.append(
                json.dumps(
                    {
                        "event": "fh1.physics_trace",
                        "frame": k,
                        "t_s": round(t, 6),
                        "cars": f"0:R34:0:{spd:.3f}:{rpm:.0f}:{gear}:1.000:0.000:0.000",
                        "x": 0.0,
                        "y": 0.0,
                        "z": round(z, 4),
                        "vx": 0.0,
                        "vy": 0.0,
                        "vz": round(spd, 4),
                        "yaw_deg": 0.0,
                    }
                )
            )
            if k >= 0:
                s_lines.append(
                    json.dumps(
                        {
                            "frame": k,
                            "t_s": round(t, 6),
                            "x": 0.0,
                            "y": 0.0,
                            "z": round(z, 4),
                            "vx": 0.0,
                            "vy": 0.0,
                            "vz": round(spd, 4),
                            "speed_mps": round(spd, 4),
                            "yaw_deg": 0.0,
                            "rpm": round(rpm, 1),
                            "gear": gear,
                        }
                    )
                )
        # Append trailing non-telemetry summary record from oracle-lap.py!
        o_lines.append(json.dumps({"event": "dlc.rally.race_trace", "started": "1", "ended": "1", "time_72": "4.000"}))
        oracle_lap.write_text("\n".join(o_lines) + "\n", encoding="utf-8")
        shift_jsonl.write_text("\n".join(s_lines) + "\n", encoding="utf-8")

        m_exact = compare_traces(oracle_lap, shift_jsonl, scenario="accel_0_100")
        assert m_exact["overlap_start_s"] == 0.0, f"expected align at t=0.0, got {m_exact}"
        assert m_exact["pos_rms_m"] < 0.01, f"expected near-zero pos rms, got {m_exact}"
        assert m_exact["speed_rel_err_pct"] < 0.1, f"expected near-zero speed err, got {m_exact}"
        assert m_exact["gear_match_pct"] == 100.0, m_exact
        assert m_exact["score_pct"] >= 99.9, m_exact

        # 4. Pretty-printed carview --telemetry-json (multi-line object with frames[] & trailing commas between items).
        pretty_shift = tmp / "carview_telemetry.json"
        frames_lines = []
        for k in range(181):  # 3.0 s
            t = k / 60.0
            spd = 5.0 * t
            z = 2.5 * t * t
            comma = "," if k < 180 else ""
            frames_lines.append(
                f'    {{"frame": {k}, "t": {t:.6f}, "x": 0.0, "y": 0.0, "z": {z:.4f}, '
                f'"speed_kmh": {spd * 3.6:.4f}, "captured_png": null}}{comma}'
            )
        pretty_shift.write_text(
            '{\n  "stage": "accel",\n  "car": "r34",\n  "frames": [\n' + "\n".join(frames_lines) + "\n  ]\n}\n",
            encoding="utf-8",
        )
        loaded_pretty = load_telemetry(pretty_shift, label="carview_pretty")
        assert len(loaded_pretty) == 181, f"expected all 181 frames parsed, got {len(loaded_pretty)}"
        m_pretty = compare_traces(oracle_lap, pretty_shift, scenario="accel_pretty")
        assert m_pretty["samples_compared"] == 181 and m_pretty["score_pct"] >= 99.5, m_pretty

        # 5. Divergent candidate (20% slower) -> drops score and detects 2.0s window drift.
        slow_shift = tmp / "slow_shift.jsonl"
        slow_lines = []
        for k in range(241):
            t = k / 60.0
            spd = 4.0 * t  # 20% slower than 5.0 * t
            z = 2.0 * t * t
            slow_lines.append(
                json.dumps(
                    {
                        "t_s": round(t, 6),
                        "x": 0.0,
                        "y": 0.0,
                        "z": round(z, 4),
                        "speed_mps": round(spd, 4),
                        "yaw_deg": 0.0,
                        "rpm": 1000.0 + spd * 200.0,
                        "gear": 1 if spd < 10.0 else 2,
                    }
                )
            )
        slow_shift.write_text("\n".join(slow_lines) + "\n", encoding="utf-8")
        m_slow = compare_traces(oracle_lap, slow_shift, scenario="braking_100_0")
        assert m_slow["score_pct"] < 80.0 and m_slow["window_2s_pos_rms_m"] > 0.5, m_slow

        # 6. Multi-maneuver aggregation preserves previous scenarios without overwriting.
        pdir = tmp / "parity_fh1"
        r1 = update_physics_report("fh1", {"accel_0_100": m_exact}, parity_dir=pdir)
        r2 = update_physics_report("fh1", {"braking_100_0": m_slow}, parity_dir=pdir)
        assert r1["scenarios_measured"] == 1 and r2["scenarios_measured"] == 2, (r1, r2)
        assert "accel_0_100" in r2["scenarios"] and "braking_100_0" in r2["scenarios"], r2

        # 7. Reverse-gear magnitude alignment: unsigned oracle (+13.0 m/s, gear=-1) vs signed shift (-12.9 m/s, gear=-1)
        #    MUST compare in 'magnitude' mode (~0.77% error), NOT 130%!
        rev_o = tmp / "rev_oracle.jsonl"
        rev_s = tmp / "rev_shift.jsonl"
        ro_lines, rs_lines = [], []
        for k in range(181):  # 3.0 s
            t = k / 60.0
            ro_lines.append(
                json.dumps(
                    {
                        "event": "fh1.physics_trace",
                        "t_s": round(t, 6),
                        "cars": f"0:R34:0:13.000:4000:-1:0.000:1.000:0.000",
                    }
                )
            )
            rs_lines.append(
                json.dumps(
                    {
                        "t_s": round(t, 6),
                        "speed_mps": -12.9,
                        "rpm": 4000.0,
                        "gear": -1,
                        "gas": 0.0,
                        "brake": 1.0,
                    }
                )
            )
        rev_o.write_text("\n".join(ro_lines) + "\n", encoding="utf-8")
        rev_s.write_text("\n".join(rs_lines) + "\n", encoding="utf-8")
        m_rev = compare_traces(rev_o, rev_s, scenario="reverse_trap", allow_no_pos=True)
        assert m_rev["speed_compare_mode"] == "magnitude", m_rev
        assert m_rev["speed_rel_err_pct"] < 1.5, f"expected ~0.77% reverse magnitude err, got {m_rev}"
        assert m_rev["score_pct"] >= 98.0, m_rev

        # 7b. When BOTH oracle and candidate provide signed `forward_speed_mps`, compare signed-to-signed!
        rev_o_signed = tmp / "rev_oracle_signed.jsonl"
        rev_s_signed = tmp / "rev_shift_signed.jsonl"
        rev_o_signed.write_text(
            "\n".join(
                json.dumps({"t_s": round(k / 60.0, 6), "forward_speed_mps": 13.0, "gear": 1}) for k in range(121)
            ) + "\n",
            encoding="utf-8",
        )
        rev_s_signed.write_text(
            "\n".join(
                json.dumps({"t_s": round(k / 60.0, 6), "forward_speed_mps": -13.0, "gear": -1}) for k in range(121)
            ) + "\n",
            encoding="utf-8",
        )
        m_signed = compare_traces(rev_o_signed, rev_s_signed, scenario="signed_mismatch", allow_no_pos=True)
        assert m_signed["speed_compare_mode"] == "signed", m_signed
        assert m_signed["speed_rel_err_pct"] > 150.0, m_signed

        # 8. Idle pre-roll trimming: 8.0s parked idle followed by 3.0s driving -> trims ~7.5s of idle pre-roll!
        idle_o = tmp / "idle_o.jsonl"
        idle_s = tmp / "idle_s.jsonl"
        io_lines, is_lines = [], []
        for k in range(661):  # 0.0 .. 11.0 s
            t = k / 60.0
            active = t >= 8.0
            spd = 0.0 if not active else 10.0 * (t - 8.0)
            gas = 0.0 if not active else 1.0
            o_gear = 1 if not active else 2
            s_gear = 1  # matches during 8s idle, mismatches during 3s driving!
            io_lines.append(json.dumps({"t_s": round(t, 6), "speed_mps": round(spd, 4), "gas": gas, "gear": o_gear}))
            is_lines.append(json.dumps({"t_s": round(t, 6), "speed_mps": round(spd, 4), "gas": gas, "gear": s_gear}))
        idle_o.write_text("\n".join(io_lines) + "\n", encoding="utf-8")
        idle_s.write_text("\n".join(is_lines) + "\n", encoding="utf-8")
        m_trimmed = compare_traces(idle_o, idle_s, scenario="idle_trim", allow_no_pos=True, trim_idle=True)
        m_untrimmed = compare_traces(idle_o, idle_s, scenario="idle_notrim", allow_no_pos=True, trim_idle=False)
        assert m_trimmed["trimmed_idle_s"] >= 7.4, m_trimmed
        assert m_untrimmed["trimmed_idle_s"] == 0.0, m_untrimmed
        assert m_trimmed["gear_match_pct"] < 25.0 and m_untrimmed["gear_match_pct"] > 70.0, (m_trimmed, m_untrimmed)

    print(
        f"diff-physics self-test PASSED: pre-GO aligned (pos_rms={m_exact['pos_rms_m']:.4f}m, "
        f"score={m_exact['score_pct']:.2f}%), pretty telemetry-json={len(loaded_pretty)}/181 frames, "
        f"divergent_score={m_slow['score_pct']:.2f}% (win2s={m_slow['window_2s_pos_rms_m']:.3f}m), "
        f"reverse_mag_err={m_rev['speed_rel_err_pct']:.2f}% ({m_rev['speed_compare_mode']}), "
        f"idle_trimmed={m_trimmed['trimmed_idle_s']:.2f}s (gear={m_trimmed['gear_match_pct']}% vs {m_untrimmed['gear_match_pct']}%)"
    )
    return 0


def main() -> None:
    parser = argparse.ArgumentParser(description="SPVA Pillar 3 60 Hz lockstep physics diff.")
    parser.add_argument("--self-test", action="store_true", help="Run synthetic & negative-control self-tests")
    parser.add_argument("--game", default="fh1")
    parser.add_argument("--oracle", default="", help="Oracle JSONL/JSON/physics-oracle.bin trace")
    parser.add_argument("--shift", default="", help="Shift Engine headless telemetry JSONL or --telemetry-json")
    parser.add_argument("--battery-dir", default="", help="Directory containing oracle/ and shift/ maneuver traces")
    parser.add_argument("--oracle-dir", default="", help="Directory of oracle maneuver traces (paired with --shift-dir)")
    parser.add_argument("--shift-dir", default="", help="Directory of shift maneuver traces (paired with --oracle-dir)")
    parser.add_argument("--name", default="oracle_lap", help="Scenario/maneuver name inside physics_parity.json")
    parser.add_argument("--hz", type=float, default=60.0, help="Resampling frequency in Hz (default 60)")
    parser.add_argument(
        "--allow-no-pos",
        action="store_true",
        help="Allow speed/RPM/gear-only traces (e.g. pinyon_shift fh1.physics_trace without 3D world pos)",
    )
    parser.add_argument(
        "--trim-idle",
        action=argparse.BooleanOptionalAction,
        default=True,
        help="Trim parked idle pre-roll to start 0.5s before first active sample (default: True; --no-trim-idle to disable)",
    )
    args = parser.parse_args()

    if args.self_test:
        sys.exit(run_self_test())

    new_scenarios: dict[str, dict[str, Any]] = {}
    try:
        if args.battery_dir or (args.oracle_dir and args.shift_dir):
            if args.battery_dir:
                bdir = Path(args.battery_dir)
                odir, sdir = bdir / "oracle", bdir / "shift"
            else:
                odir, sdir = Path(args.oracle_dir), Path(args.shift_dir)
            ofiles = {p.stem: p for p in sorted(odir.iterdir()) if p.is_file() and p.suffix.lower() in (".jsonl", ".json", ".bin")}
            sfiles = {p.stem: p for p in sorted(sdir.iterdir()) if p.is_file() and p.suffix.lower() in (".jsonl", ".json")}
            common = sorted(set(ofiles) & set(sfiles))
            if not common:
                raise PhysicsValidationError(f"No matching maneuver trace stems between {odir} and {sdir}")
            for stem in common:
                new_scenarios[stem] = compare_traces(
                    ofiles[stem],
                    sfiles[stem],
                    scenario=stem,
                    hz=args.hz,
                    allow_no_pos=args.allow_no_pos,
                    trim_idle=args.trim_idle,
                )
        else:
            if not args.oracle or not args.shift:
                parser.error("--oracle and --shift (or --battery-dir / --self-test) are required")
            new_scenarios[args.name] = compare_traces(
                Path(args.oracle),
                Path(args.shift),
                scenario=args.name,
                hz=args.hz,
                allow_no_pos=args.allow_no_pos,
                trim_idle=args.trim_idle,
            )
    except PhysicsValidationError as exc:
        print(f"[diff-physics] VALIDATION ERROR: {exc}", file=sys.stderr)
        sys.exit(2)

    report = update_physics_report(args.game, new_scenarios)
    for name, m in new_scenarios.items():
        pos_txt = f"{m['pos_rms_m']:.3f}m" if m["pos_rms_m"] is not None else "n/a(no-pos)"
        w2_txt = f"{m['window_2s_pos_rms_m']:.3f}m" if m["window_2s_pos_rms_m"] is not None else "n/a"
        print(
            f"[diff-physics] {args.game}/{name} ({m['samples_compared']} ticks, {m['overlap_duration_s']:.2f}s): "
            f"pos_rms={pos_txt}, win2s_pos={w2_txt}, "
            f"speed_err={m['speed_rel_err_pct']:.2f}%, rpm_err={m['rpm_rel_err_pct']}%, "
            f"gear={m['gear_match_pct']}% -> {m['score_pct']:.2f}%"
        )
    print(
        f"[diff-physics] aggregate ({report['scenarios_measured']} scenario(s)): {report['score_pct']:.2f}% "
        f"-> parity/{args.game}/physics_parity.json + physics_gameplay.json"
    )


if __name__ == "__main__":
    main()
