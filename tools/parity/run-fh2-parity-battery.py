#!/usr/bin/env python3
"""Run Shift Engine FH2 headless --parity-retail captures across all 6 SPVA pillars
and execute all calibrated SPVA differs + scorecard aggregation.

Usage:
  python tools/parity/run-fh2-parity-battery.py [--build-dir build] [--skip-capture]
"""
from __future__ import annotations

import argparse
import json
import math
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TRUTH = ROOT / ".local" / "truth" / "fh2"
ORACLES = TRUTH / "oracles"

CAR_ID_TO_MEDIA = {
    2010: "AUD_R8Plus_13",
    1187: "LOT_2Eleven_09",
}


def _run(cmd: list[str], cwd: Path = ROOT, check: bool = True) -> subprocess.CompletedProcess[str]:
    print("[fh2-battery] $", " ".join(cmd), flush=True)
    res = subprocess.run(cmd, cwd=str(cwd), text=True, capture_output=True)
    if res.stdout:
        print(res.stdout.rstrip(), flush=True)
    if res.stderr:
        print(res.stderr.rstrip(), file=sys.stderr, flush=True)
    if check and res.returncode != 0:
        raise RuntimeError(f"Command failed (rc={res.returncode}): {' '.join(cmd)}")
    return res


def _write_camera_lock(meta: dict, out_path: Path) -> Path:
    eye = meta["camera_eye"]
    tgt = meta["camera_target"]
    dx, dy, dz = tgt[0] - eye[0], tgt[1] - eye[1], tgt[2] - eye[2]
    n = math.sqrt(dx * dx + dy * dy + dz * dz) or 1.0
    lock = {
        "eye": eye,
        "forward": [dx / n, dy / n, dz / n],
        "up": [0.0, 1.0, 0.0],
        "vfov_deg": float(meta.get("camera_fov_deg", 52.0)),
    }
    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_text(json.dumps(lock, indent=2), encoding="utf-8")
    return out_path


def run_shift_captures(carview: Path, out_root: Path) -> None:
    disc = TRUTH / "assets" / "disc"
    upd = TRUTH / "assets" / "update"
    base = [
        str(carview),
        "--headless",
        "--game",
        "fh2",
        "--parity-retail",
        "--game-dir",
        str(disc),
        "--tu",
        str(upd),
    ]

    phys_out = out_root / "physics"
    render_out = out_root / "render"
    ui_out = out_root / "ui"
    audio_out = out_root / "audio"
    prof_out = out_root / "gameplay"
    for d in (phys_out, render_out, ui_out, audio_out, prof_out):
        d.mkdir(parents=True, exist_ok=True)

    # 1a. P3 Physics Maneuver 1 (accel_brake) + P3 Gameplay live-mutated profile export
    meta1 = json.loads((ORACLES / "physics" / "accel_brake.meta.json").read_text(encoding="utf-8"))
    sx, sy, sz, sh = meta1["spawn"]
    _run(
        base
        + [
            "--no-sound",
            "--car",
            str(meta1["car"]),
            "--spawn",
            str(sx),
            str(sy),
            str(sz),
            str(sh),
            "--fh1test",
            str(ORACLES / "physics" / "accel_brake.fh1test"),
            "--fh1test-out",
            str(phys_out / "run_accel_brake"),
            "--physics-jsonl",
            str(phys_out / "accel_brake.jsonl"),
            "--import-profile",
            str(ORACLES / "gameplay" / "freeroam"),
            "--export-profile-out",
            str(prof_out),
        ]
    )

    # 1b. P3 Physics Maneuver 2 (steer_weave)
    meta2 = json.loads((ORACLES / "physics" / "steer_weave.meta.json").read_text(encoding="utf-8"))
    s2x, s2y, s2z, s2h = meta2["spawn"]
    _run(
        base
        + [
            "--no-sound",
            "--car",
            str(meta2["car"]),
            "--spawn",
            str(s2x),
            str(s2y),
            str(s2z),
            str(s2h),
            "--fh1test",
            str(ORACLES / "physics" / "steer_weave.fh1test"),
            "--fh1test-out",
            str(phys_out / "run_steer_weave"),
            "--physics-jsonl",
            str(phys_out / "steer_weave.jsonl"),
            "--import-profile",
            str(ORACLES / "gameplay" / "freeroam"),
        ]
    )

    # 2a. P6 Accel Audio (exact 3.000s pure WOT matching open_road_accel.wav, radio muted via --no-sound)
    accel_3s = phys_out / "open_road_accel_3s.fh1test"
    accel_3s.write_text(
        "pinyon-shift-fh1-render-test-v1\n# clock-hz 60\ninput 0 0000 0 255 0 0 0 0\nstop 180\n",
        encoding="utf-8",
    )
    _run(
        base
        + [
            "--no-sound",
            "--car",
            str(meta1["car"]),
            "--spawn",
            str(sx),
            str(sy),
            str(sz),
            str(sh),
            "--fh1test",
            str(accel_3s),
            "--fh1test-out",
            str(phys_out / "run_accel_audio"),
            "--audio-out",
            str(audio_out / "open_road_accel.wav"),
            "--import-profile",
            str(ORACLES / "gameplay" / "freeroam"),
        ]
    )

    # 2b. P6 Idle Ambience Audio (exact 4.000s idle matching freeroam_idle.wav, radio muted via --no-sound)
    idle_4s = phys_out / "idle_4s.fh1test"
    idle_4s.write_text(
        "pinyon-shift-fh1-render-test-v1\n# clock-hz 60\ninput 0 0000 0 0 0 0 0 0\nstop 240\n",
        encoding="utf-8",
    )
    _run(
        base
        + [
            "--no-sound",
            "--car",
            str(meta1["car"]),
            "--spawn",
            str(sx),
            str(sy),
            str(sz),
            str(sh),
            "--fh1test",
            str(idle_4s),
            "--fh1test-out",
            str(phys_out / "run_idle"),
            "--audio-out",
            str(audio_out / "freeroam_idle.wav"),
            "--import-profile",
            str(ORACLES / "gameplay" / "freeroam"),
        ]
    )

    # 3. P4 Render (camera-locked, car-matched, ToD-matched, HUD-free!)
    r_free = json.loads((ORACLES / "render" / "freeroam_day.meta.json").read_text(encoding="utf-8"))
    lock_free = _write_camera_lock(r_free, render_out / "freeroam_day.camlock.json")
    fx, fy, fz = r_free["pos"]
    _run(
        base
        + [
            "--no-sound",
            "--car",
            str(r_free.get("car", "AUD_R8Plus_13")),
            "--spawn",
            str(fx),
            str(fy),
            str(fz),
            str(r_free["yaw_rad"]),
            "--hour",
            str(r_free["hour"]),
            "--camera-lock",
            str(lock_free),
            "--seconds",
            "0.05",
            "--out",
            str(render_out / "freeroam_day.png"),
        ]
    )

    r_town = json.loads((ORACLES / "render" / "town_night.meta.json").read_text(encoding="utf-8"))
    lock_town = _write_camera_lock(r_town, render_out / "town_night.camlock.json")
    tx, ty, tz = r_town["pos"]
    town_car = CAR_ID_TO_MEDIA.get(int(r_town.get("car_id", 1187)), "LOT_2Eleven_09")
    _run(
        base
        + [
            "--no-sound",
            "--car",
            town_car,
            "--spawn",
            str(tx),
            str(ty),
            str(tz),
            str(r_town["yaw_rad"]),
            "--hour",
            str(r_town["hour"]),
            "--camera-lock",
            str(lock_town),
            "--seconds",
            "0.05",
            "--out",
            str(render_out / "town_night.png"),
        ]
    )

    # 4. P5 UI (matched car, spawn, ToD, camera, and imported retail profile!)
    for ui_name, ui_screen in (("hud_freeroam", "hud"), ("pause_menu", "pause"), ("world_map", "map")):
        _run(
            base
            + [
                "--no-sound",
                "--car",
                str(r_free.get("car", "AUD_R8Plus_13")),
                "--spawn",
                str(fx),
                str(fy),
                str(fz),
                str(r_free["yaw_rad"]),
                "--hour",
                str(r_free["hour"]),
                "--camera-lock",
                str(lock_free),
                "--import-profile",
                str(ORACLES / "gameplay" / "freeroam"),
                "--seconds",
                "0.05",
                "--hud",
                "--ui-screen",
                ui_screen,
                "--dump-ui-tree",
                str(ui_out),
                "--out",
                str(ui_out / f"{ui_name}.png"),
            ]
        )


def run_all_differs(out_root: Path) -> None:
    py = sys.executable
    _run([py, "tools/parity/audit-coverage.py", "--game", "fh2"], check=False)

    # Reset old physics_parity.json before running both live maneuvers cleanly
    pp_json = ROOT / "parity" / "fh2" / "physics_parity.json"
    if pp_json.exists():
        pp_json.unlink()
    for scen in ("accel_brake", "steer_weave"):
        _run(
            [
                py,
                "tools/parity/diff-physics.py",
                "--game",
                "fh2",
                "--oracle",
                str(ORACLES / "physics" / f"{scen}.jsonl"),
                "--shift",
                str(out_root / "physics" / f"{scen}.jsonl"),
                "--name",
                scen,
            ],
            check=False,
        )

    # Honest P3 Gameplay diff against matched-seed live post-drive autosave from lavender_shift.exe
    # (`freeroam_post_drive` started from `seeds/freeroam`, drove `accel_brake`, and triggered an in-game autosave).
    _run(
        [
            py,
            "tools/parity/diff-gameplay.py",
            "--game",
            "fh2",
            "--oracle-dir",
            str(ORACLES / "gameplay" / "freeroam_post_drive"),
            "--shift-dir",
            str(out_root / "gameplay"),
        ],
        check=False,
    )
    _run(
        [
            py,
            "tools/parity/diff-visual.py",
            "--game",
            "fh2",
            "--suite",
            "render",
            "--oracle-dir",
            str(ORACLES / "render"),
            "--shift-dir",
            str(out_root / "render"),
        ],
        check=False,
    )
    _run(
        [
            py,
            "tools/parity/diff-visual.py",
            "--game",
            "fh2",
            "--suite",
            "ui",
            "--oracle-dir",
            str(ORACLES / "ui"),
            "--shift-dir",
            str(out_root / "ui"),
        ],
        check=False,
    )
    _run(
        [
            py,
            "tools/parity/diff-audio.py",
            "--game",
            "fh2",
            "--oracle-dir",
            str(ORACLES / "audio"),
            "--shift-dir",
            str(out_root / "audio"),
        ],
        check=False,
    )
    _run([py, "tools/parity/scorecard.py", "--game", "fh2"], check=False)


def main() -> int:
    ap = argparse.ArgumentParser(description="Run Shift Engine FH2 SPVA 6-pillar battery")
    ap.add_argument("--build-dir", default="build", help="CMake Release build directory")
    ap.add_argument("--skip-capture", action="store_true", help="Skip carview runs and only re-run differs")
    args = ap.parse_args()

    out_root = TRUTH / "reports" / "shift_latest"
    carview = ROOT / args.build_dir / "apps" / "carview" / "carview.exe"
    if not args.skip_capture:
        if not carview.is_file():
            print(f"[fh2-battery] ERROR: Release binary not found: {carview}", file=sys.stderr)
            return 2
        run_shift_captures(carview, out_root)
    run_all_differs(out_root)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
