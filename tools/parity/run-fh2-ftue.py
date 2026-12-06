#!/usr/bin/env python3
"""SPVA v2 — FH2 First-30-Minutes Automated FTUE Runner (FTUE-202).

Executes milestones M0..M5 (`config/ftue/fh2_first30_m*.shftue`) via `carview`,
evaluates every captured temporal burst with `detect-flicker.py`, checks live
audio taps for valid non-zero RMS/LUFS, audits geometry/texture integrity from
`asset_audit.json`, and writes `parity/fh2/ftue_smoke.json` for Tier-0 gating
in `tools/parity/scorecard.py`.

Usage:
  python tools/parity/run-fh2-ftue.py --carview build/apps/carview/carview.exe \\
      --game-dir .local/truth/fh2/assets/disc --tu .local/truth/fh2/assets/update
  python tools/parity/run-fh2-ftue.py --self-test
"""
from __future__ import annotations

import argparse
import importlib.util
import json
import subprocess
import sys
import tempfile
from datetime import datetime, timezone
from pathlib import Path
from typing import Any

import numpy as np  # type: ignore

ROOT = Path(__file__).resolve().parents[2]
MILESTONES = ("m0", "m1", "m2", "m3", "m4", "m5")


def _load_py_module(name: str, path: Path) -> Any:
    spec = importlib.util.spec_from_file_location(name, path)
    if spec is None or spec.loader is None:
        raise RuntimeError(f"cannot load {path}")
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def inspect_wav(path: Path, diff_audio: Any) -> dict[str, Any]:
    if not path.is_file():
        return {"path": str(path), "passed": False, "error": "missing wav"}
    sr, samples = diff_audio.read_wav_multichannel(path)
    rms = float(np.sqrt(np.mean(samples**2)))
    peak = float(np.max(np.abs(samples)))
    lufs = float(diff_audio.integrated_lufs(sr, samples))
    finite = bool(np.all(np.isfinite(samples)))
    ok = finite and sr == 48000 and len(samples) >= 24000 and rms > 0.005 and peak <= 1.0
    return {
        "path": str(path),
        "sample_rate": sr,
        "frames": int(len(samples)),
        "rms": round(rms, 5),
        "peak": round(peak, 5),
        "lufs": round(lufs, 2),
        "passed": ok,
    }


def aggregate_ftue_report(
    game: str,
    milestone_results: list[dict[str, Any]],
    flicker_limit_pct: float = 3.0,
) -> dict[str, Any]:
    boot_ok = any(m["milestone"] == "m0" and m["passed"] for m in milestone_results)
    all_milestones_ok = bool(milestone_results) and all(m["passed"] for m in milestone_results)

    max_flicker = 0.0
    all_bursts_ok = True
    for m in milestone_results:
        for b in m.get("burst_reports", []):
            car_flip = float(b.get("car_roi_flip_rate_pct", b.get("car_flip_rate_pct", 0.0)))
            max_flicker = max(max_flicker, car_flip)
            if car_flip > flicker_limit_pct:
                all_bursts_ok = False

    audio_checks = [a for m in milestone_results for a in m.get("audio_reports", [])]
    audio_taps_ok = all(a.get("passed", False) for a in audio_checks)

    upgrade_overlaps = sum(
        int(m.get("audit", {}).get("car_upgrade_part_overlap_count", m.get("audit", {}).get("upgrade_overlaps", 0)))
        for m in milestone_results
    )
    cockpit_dups = sum(
        int(m.get("audit", {}).get("cockpit_duplicate_part_count", m.get("audit", {}).get("cockpit_duplicates", 0)))
        for m in milestone_results
    )
    fallback_tex = sum(
        int(m.get("audit", {}).get("car_fallback_texture_count", m.get("audit", {}).get("fallback_textures", 0)))
        for m in milestone_results
    )
    unswizzled = sum(
        int(m.get("audit", {}).get("world_unswizzled_xds_uploads", m.get("audit", {}).get("unswizzled_xds_uploads", 0)))
        for m in milestone_results
    )
    dropped_world = sum(
        int(m.get("audit", {}).get("world_textures_dropped_by_cap", m.get("audit", {}).get("dropped_world_textures", 0)))
        for m in milestone_results
    )
    crashes = sum(1 for m in milestone_results if int(m.get("returncode", 0)) != 0)
    asset_audit_ok = (
        upgrade_overlaps == 0
        and cockpit_dups == 0
        and fallback_tex == 0
        and unswizzled == 0
        and dropped_world == 0
    )

    overall_pass = boot_ok and all_milestones_ok and all_bursts_ok and audio_taps_ok and asset_audit_ok
    return {
        "game": game,
        "status": "measured",
        "generated_at": datetime.now(timezone.utc).isoformat(),
        "boot_flow_passed": boot_ok,
        "boot_title_loading_pass": boot_ok,
        "crashes": crashes,
        "milestones_passed": sum(1 for m in milestone_results if m["passed"]),
        "milestones_total": len(milestone_results),
        "max_car_flicker_rate_pct": round(max_flicker, 3),
        "flicker_pass": all_bursts_ok,
        "audio_taps_checked": len(audio_checks),
        "audio_taps_pass": audio_taps_ok,
        "car_upgrade_part_overlap_count": upgrade_overlaps,
        "cockpit_duplicate_part_count": cockpit_dups,
        "car_fallback_texture_count": fallback_tex,
        "world_unswizzled_xds_uploads": unswizzled,
        "world_textures_dropped_by_cap": dropped_world,
        "asset_audit_pass": asset_audit_ok,
        "passed": overall_pass,
        "milestones": milestone_results,
    }


def run_self_test() -> int:
    sample = [
        {
            "milestone": "m0",
            "passed": True,
            "burst_reports": [],
            "audio_reports": [],
            "audit": {"upgrade_overlaps": 0, "cockpit_duplicates": 0, "fallback_textures": 0},
        },
        {
            "milestone": "m1",
            "passed": True,
            "burst_reports": [{"car_flip_rate_pct": 0.4}],
            "audio_reports": [{"passed": True, "lufs": -21.0}],
            "audit": {"upgrade_overlaps": 0, "cockpit_duplicates": 0, "fallback_textures": 0},
        },
    ]
    ok_rep = aggregate_ftue_report("fh2", sample)
    assert ok_rep["passed"] and ok_rep["boot_title_loading_pass"] and ok_rep["asset_audit_pass"], ok_rep

    bad_flicker = [dict(sample[0]), dict(sample[1], burst_reports=[{"car_flip_rate_pct": 8.2}])]
    bad_rep = aggregate_ftue_report("fh2", bad_flicker)
    assert not bad_rep["passed"] and not bad_rep["flicker_pass"], bad_rep

    bad_overlap = [dict(sample[0]), dict(sample[1], audit={"upgrade_overlaps": 2})]
    bad_rep2 = aggregate_ftue_report("fh2", bad_overlap)
    assert not bad_rep2["passed"] and not bad_rep2["asset_audit_pass"], bad_rep2

    print("run-fh2-ftue self-test PASSED: clean pass + flicker/overlap fail-closed gates verified.")
    return 0


def main() -> None:
    parser = argparse.ArgumentParser(description="Run FH2 First-30-Minutes FTUE milestones M0..M5.")
    parser.add_argument("--self-test", action="store_true")
    parser.add_argument("--carview", default="build/apps/carview/carview.exe")
    parser.add_argument("--game-dir", default=".local/truth/fh2/assets/disc")
    parser.add_argument("--tu", default=".local/truth/fh2/assets/update")
    parser.add_argument("--car", default="TOY_SupraRZ_98")
    parser.add_argument("--milestones", nargs="*", default=list(MILESTONES))
    parser.add_argument("--out-dir", default=".local/ftue_runs/fh2")
    parser.add_argument("--report", default="parity/fh2/ftue_smoke.json")
    parser.add_argument("--flicker-limit-pct", type=float, default=3.0)
    args = parser.parse_args()

    if args.self_test:
        sys.exit(run_self_test())

    carview = Path(args.carview)
    if not carview.is_file():
        sys.exit(f"carview binary not found: {carview}")

    detect_flicker = _load_py_module("detect_flicker", ROOT / "tools" / "parity" / "detect-flicker.py")
    diff_audio = _load_py_module("diff_audio", ROOT / "tools" / "parity" / "diff-audio.py")

    out_root = Path(args.out_dir)
    out_root.mkdir(parents=True, exist_ok=True)
    milestone_results: list[dict[str, Any]] = []

    for ms in args.milestones:
        script = ROOT / "config" / "ftue" / f"fh2_first30_{ms}.shftue"
        if not script.is_file():
            sys.exit(f"missing FTUE script: {script}")
        ms_dir = out_root / ms
        ms_dir.mkdir(parents=True, exist_ok=True)
        cmd = [
            str(carview),
            "--game",
            "fh2",
            "--game-dir",
            str(args.game_dir),
            "--car",
            args.car,
            "--headless",
            "--deterministic",
            "--no-save",
            "--ftue-script",
            str(script),
            "--ftue-out",
            str(ms_dir),
        ]
        if args.tu and Path(args.tu).exists():
            cmd.extend(["--tu", str(args.tu)])
        proc = subprocess.run(cmd, capture_output=True, text=True)

        result_json = ms_dir / "ftue_result.json"
        audit_json = ms_dir / "asset_audit.json"
        res = json.loads(result_json.read_text(encoding="utf-8")) if result_json.is_file() else {"passed": False}
        audit = json.loads(audit_json.read_text(encoding="utf-8")) if audit_json.is_file() else {}

        burst_reports: list[dict[str, Any]] = []
        for bdir_str in res.get("bursts", []):
            bdir = Path(bdir_str)
            if bdir.is_dir():
                brep = detect_flicker.analyze_burst(bdir, max_car_flip_pct=args.flicker_limit_pct)
                burst_reports.append(brep)

        audio_reports: list[dict[str, Any]] = []
        for wav_str in res.get("audio_taps", []):
            audio_reports.append(inspect_wav(Path(wav_str), diff_audio))

        ms_passed = proc.returncode == 0 and bool(res.get("passed", False))
        milestone_results.append(
            {
                "milestone": ms,
                "returncode": proc.returncode,
                "passed": ms_passed,
                "sim_time_s": res.get("sim_time_s", 0.0),
                "wall_time_s": res.get("wall_time_s", 0.0),
                "assertions_passed": res.get("assertions_passed", 0),
                "assertions_failed": res.get("assertions_failed", 0),
                "final_state": res.get("final_state", {}),
                "errors": res.get("errors", []),
                "burst_reports": burst_reports,
                "audio_reports": audio_reports,
                "audit": audit,
            }
        )
        print(
            f"[ftue:{ms}] passed={ms_passed} rc={proc.returncode} asserts="
            f"{res.get('assertions_passed', 0)}/{res.get('assertions_passed', 0) + res.get('assertions_failed', 0)} "
            f"stage={res.get('final_state', {}).get('stage', '?')} bursts={len(burst_reports)} wavs={len(audio_reports)}",
            flush=True,
        )

    report = aggregate_ftue_report("fh2", milestone_results, flicker_limit_pct=args.flicker_limit_pct)
    report_path = ROOT / args.report
    report_path.parent.mkdir(parents=True, exist_ok=True)
    report_path.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(
        f"[ftue] summary: passed={report['passed']} milestones={report['milestones_passed']}/{report['milestones_total']} "
        f"max_car_flicker={report['max_car_flicker_rate_pct']:.3f}% audio_taps={report['audio_taps_checked']} "
        f"asset_audit={report['asset_audit_pass']} -> {report_path}"
    )
    sys.exit(0 if report["passed"] else 1)


if __name__ == "__main__":
    main()
