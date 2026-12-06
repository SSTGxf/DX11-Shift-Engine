#!/usr/bin/env python3
"""Cross-Platform Live-Windowed SDL3 Smoke Runner (FTUE-202).

Launches `carview` using the exact visible-window CLI arguments used by
`shift-launcher` (no `--headless`), bounded by `--window-frames N`, capturing
both `--audio-tap <wav>` from the real SDL3 playback callback and
`--audit-out <json>` from the real GPU upload path.

Catches desktop/macOS-only regressions (MoltenVK, MetalFX, Retina scaling,
live SDL3 audio callbacks, boot splash/title presentation) that headless runs
cannot see.

Usage:
  python tools/parity/run-live-smoke.py --game fh2 \\
      --carview build/apps/carview/carview.exe \\
      --game-dir .local/truth/fh2/assets/disc --tu .local/truth/fh2/assets/update
  python tools/parity/run-live-smoke.py --self-test
"""
from __future__ import annotations

import argparse
import json
import platform
import subprocess
import sys
from datetime import datetime, timezone
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[2]


def build_launcher_smoke_cmd(
    carview: Path,
    game: str,
    game_dir: Path,
    tu_dir: Path | None,
    car: str,
    window_frames: int,
    audio_tap: Path,
    audit_out: Path,
) -> list[str]:
    cmd = [
        str(carview),
        "--game",
        game,
        "--game-dir",
        str(game_dir),
        "--car",
        car,
        "--window-frames",
        str(window_frames),
        "--audio-tap",
        str(audio_tap),
        "--audit-out",
        str(audit_out),
        "--no-save",
    ]
    if tu_dir is not None and tu_dir.exists():
        cmd.extend(["--tu", str(tu_dir)])
    return cmd


def run_self_test() -> int:
    cmd = build_launcher_smoke_cmd(
        Path("carview"),
        "fh2",
        Path("disc"),
        None,
        "TOY_SupraRZ_98",
        120,
        Path("tap.wav"),
        Path("audit.json"),
    )
    assert "--headless" not in cmd, cmd
    assert "--window-frames" in cmd and "120" in cmd, cmd
    assert "--audio-tap" in cmd and "--audit-out" in cmd, cmd
    print("run-live-smoke self-test PASSED: visible-window launcher CLI verified.")
    return 0


def main() -> None:
    parser = argparse.ArgumentParser(description="Run cross-platform live-windowed SDL3 smoke check.")
    parser.add_argument("--self-test", action="store_true")
    parser.add_argument("--game", default="fh2")
    parser.add_argument("--carview", default="build/apps/carview/carview.exe")
    parser.add_argument("--game-dir", default=".local/truth/fh2/assets/disc")
    parser.add_argument("--tu", default=".local/truth/fh2/assets/update")
    parser.add_argument("--car", default="TOY_SupraRZ_98")
    parser.add_argument("--window-frames", type=int, default=90)
    parser.add_argument("--out-dir", default=".local/live_smoke/fh2")
    args = parser.parse_args()

    if args.self_test:
        sys.exit(run_self_test())

    carview = Path(args.carview)
    if not carview.is_file():
        sys.exit(f"carview binary not found: {carview}")

    out_dir = Path(args.out_dir)
    out_dir.mkdir(parents=True, exist_ok=True)
    audio_tap = out_dir / "live_window_tap.wav"
    audit_out = out_dir / "live_window_audit.json"
    tu_path = Path(args.tu) if args.tu else None

    cmd = build_launcher_smoke_cmd(
        carview, args.game, Path(args.game_dir), tu_path, args.car, args.window_frames, audio_tap, audit_out
    )
    proc = subprocess.run(cmd, capture_output=True, text=True)

    audit: dict[str, Any] = {}
    if audit_out.is_file():
        audit = json.loads(audit_out.read_text(encoding="utf-8"))

    boot_flow_seen = "boot-flow: stage=BootSplash" in proc.stdout or "boot-flow:" in proc.stdout
    fh2_live_audio_seen = "fh2-live-audio:" in proc.stdout
    audit_ok = (
        bool(audit)
        and int(audit.get("car_upgrade_part_overlap_count", 1)) == 0
        and int(audit.get("car_fallback_texture_count", 1)) == 0
    )
    passed = proc.returncode == 0 and boot_flow_seen and fh2_live_audio_seen and audit_ok

    summary = {
        "game": args.game,
        "platform": platform.system(),
        "machine": platform.machine(),
        "generated_at": datetime.now(timezone.utc).isoformat(),
        "returncode": proc.returncode,
        "window_frames": args.window_frames,
        "boot_flow_seen": boot_flow_seen,
        "fh2_live_audio_seen": fh2_live_audio_seen,
        "audio_tap_exists": audio_tap.is_file(),
        "audio_tap_bytes": audio_tap.stat().st_size if audio_tap.is_file() else 0,
        "audit": audit,
        "passed": passed,
    }
    out_json = out_dir / "live_smoke_result.json"
    out_json.write_text(json.dumps(summary, indent=2) + "\n", encoding="utf-8")
    print(
        f"[live-smoke] {args.game} ({platform.system()}): passed={passed} rc={proc.returncode} "
        f"boot_flow={boot_flow_seen} live_audio={fh2_live_audio_seen} tap_bytes={summary['audio_tap_bytes']} "
        f"audit_ok={audit_ok}"
    )
    if not passed and proc.stderr:
        print(proc.stderr[-1000:], file=sys.stderr)
    sys.exit(0 if passed else 1)


if __name__ == "__main__":
    main()
