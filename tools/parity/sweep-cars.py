#!/usr/bin/env python3
"""Parity Tooling v2 — Stratified 24-Car Asset Integrity & Render Sanity Sweep.

Sweeps 24 diverse vehicles from the mounted retail disc (starters, cover cars,
multi-bodykit tuners, convertibles, supercars, classics) instead of overfitting
to 2 static cars. Collects C++ `asset_audit.json` counters + image sanity
checks (variance collapse, NaN/black/white/magenta frames) and aggregates into
`parity/<game>/asset_audit.json`.

Usage:
  python tools/parity/sweep-cars.py --game fh2 [--build-dir build] [--limit 24]
"""
from __future__ import annotations

import argparse
import json
import subprocess
import sys
from datetime import datetime, timezone
from pathlib import Path
from typing import Any

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[2]

PINNED_FH2_CARS = [
    "LAM_Huracan_14",
    "AUD_R8Plus_13",
    "LOT_2Eleven_09",
    "CHE_CamaroSS_69",
    "BMW_Z4_11",
    "TOY_SupraRZ_98",
    "FER_250GTO_64",
    "FER_458_09",
    "NIS_SkylineGTRVSpecII_02",
    "SUB_Impreza22B_98",
    "MIT_LancerEvoVIII_04",
    "FOR_MustangGT_15",
    "POR_911GT3_04",
    "MCL_P1_13",
    "BUG_VeyronSS_11",
    "MAZ_RX7_97",
    "HON_NSXR_92",
    "DOD_ViperGTS_13",
    "MER_SLSAMG_11",
    "JAG_FType_15",
    "AST_V12VantageS_13",
    "LAN_DeltaIntegrale_92",
    "VOL_GolfR_10",
    "JEE_Wrangler_12",
]


def _discover_cars(disc_dir: Path, limit: int) -> list[str]:
    cars_dir = disc_dir / "media" / "cars"
    if not cars_dir.is_dir():
        cars_dir = disc_dir / "Media" / "Cars"
    available: dict[str, str] = {}
    if cars_dir.is_dir():
        for p in sorted(cars_dir.glob("*.zip")):
            stem = p.stem
            low = stem.lower()
            if "null" in low or low.endswith("_slod"):
                continue
            available[low] = stem

    chosen: list[str] = []
    seen: set[str] = set()
    for name in PINNED_FH2_CARS:
        low = name.lower()
        if low in available and low not in seen:
            chosen.append(available[low])
            seen.add(low)
    # Fill remaining slots evenly across sorted catalog so every class/era is sampled.
    remaining = [v for k, v in sorted(available.items()) if k not in seen]
    need = max(0, limit - len(chosen))
    if need > 0 and remaining:
        step = max(1, len(remaining) // need)
        for idx in range(0, len(remaining), step):
            if len(chosen) >= limit:
                break
            chosen.append(remaining[idx])
    return chosen[:limit]


def _check_image_sanity(png_path: Path) -> dict[str, Any]:
    if not png_path.is_file():
        return {"ok": False, "reason": "missing_png"}
    arr = np.asarray(Image.open(png_path).convert("RGB"), dtype=np.float32)
    luma = 0.2126 * arr[:, :, 0] + 0.7152 * arr[:, :, 1] + 0.0722 * arr[:, :, 2]
    std = float(luma.std())
    mean = float(luma.mean())
    magenta_mask = (arr[:, :, 0] > 220.0) & (arr[:, :, 1] < 35.0) & (arr[:, :, 2] > 220.0)
    magenta_pct = float(magenta_mask.mean() * 100.0)
    ok = (std >= 6.0) and (5.0 <= mean <= 250.0) and (magenta_pct < 0.5)
    return {
        "ok": ok,
        "luma_mean": round(mean, 2),
        "luma_std": round(std, 2),
        "magenta_pct": round(magenta_pct, 4),
    }


def main() -> int:
    ap = argparse.ArgumentParser(description="Stratified multi-car asset integrity & sanity sweep")
    ap.add_argument("--game", default="fh2")
    ap.add_argument("--build-dir", default="build")
    ap.add_argument("--limit", type=int, default=24)
    ap.add_argument("--disc-dir", type=Path)
    ap.add_argument("--tu-dir", type=Path)
    ap.add_argument("--out", type=Path)
    args = ap.parse_args()

    truth = ROOT / ".local" / "truth" / args.game
    disc = args.disc_dir or (truth / "assets" / "disc")
    upd = args.tu_dir or (truth / "assets" / "update")
    carview = ROOT / args.build_dir / "apps" / "carview" / ("carview.exe" if sys.platform == "win32" else "carview")
    if not carview.is_file():
        print(f"[sweep-cars] ERROR: binary not found: {carview}", file=sys.stderr)
        return 2

    cars = _discover_cars(disc, args.limit)
    if not cars:
        print(f"[sweep-cars] ERROR: no car zips found under {disc}", file=sys.stderr)
        return 2

    work_dir = truth / "reports" / "car_sweep"
    work_dir.mkdir(parents=True, exist_ok=True)

    agg: dict[str, Any] = {
        "schema": "shift-engine.asset-audit-sweep.v1",
        "generated_at": datetime.now(timezone.utc).isoformat(),
        "game_id": args.game,
        "cars_swept": 0,
        "cars_failed_launch": 0,
        "cars_failed_image_sanity": 0,
        "car_upgrade_part_overlap_count": 0,
        "car_lod0_coarse_standin_used": 0,
        "car_fallback_texture_count": 0,
        "car_unbound_slot_draws": 0,
        "car_cockpit_duplicate_parts": 0,
        "car_lod_pool_uv_mismatch_count": 0,
        "world_textures_dropped_by_cap": 0,
        "world_unswizzled_xds_uploads": 0,
        "reverse_z_enabled": False,
        "backface_cull_enabled": False,
        "cars": [],
    }

    for idx, media in enumerate(cars):
        audit_p = work_dir / f"{media}.audit.json"
        png_p = work_dir / f"{media}.png"
        cmd = [
            str(carview),
            "--headless",
            "--deterministic",
            "--no-sound",
            "--game",
            args.game,
            "--game-dir",
            str(disc),
            "--car",
            media,
            "--seconds",
            "0.05",
            "--audit-out",
            str(audit_p),
            "--out",
            str(png_p),
        ]
        if upd.exists():
            cmd += ["--tu", str(upd)]
        print(f"[sweep-cars] ({idx + 1}/{len(cars)}) {media}", flush=True)
        res = subprocess.run(cmd, cwd=str(ROOT), capture_output=True, text=True)
        if res.returncode != 0 or not audit_p.is_file():
            agg["cars_failed_launch"] += 1
            agg["cars"].append({"media_name": media, "launch_ok": False, "rc": res.returncode})
            continue
        aud = json.loads(audit_p.read_text(encoding="utf-8"))
        san = _check_image_sanity(png_p)
        if not san["ok"]:
            agg["cars_failed_image_sanity"] += 1
        agg["cars_swept"] += 1
        agg["reverse_z_enabled"] = bool(aud.get("reverse_z_enabled", False))
        agg["backface_cull_enabled"] = bool(aud.get("backface_cull_enabled", False))
        for k in (
            "car_upgrade_part_overlap_count",
            "car_lod0_coarse_standin_used",
            "car_fallback_texture_count",
            "car_unbound_slot_draws",
            "car_cockpit_duplicate_parts",
            "car_lod_pool_uv_mismatch_count",
        ):
            agg[k] += int(aud.get(k, 0))
        agg["world_textures_dropped_by_cap"] = max(
            agg["world_textures_dropped_by_cap"], int(aud.get("world_textures_dropped_by_cap", 0))
        )
        agg["world_unswizzled_xds_uploads"] = max(
            agg["world_unswizzled_xds_uploads"], int(aud.get("world_unswizzled_xds_uploads", 0))
        )
        agg["cars"].append({"media_name": media, "launch_ok": True, "image_sanity": san, "audit": aud})

    agg["passed"] = (
        agg["cars_swept"] >= min(args.limit, len(cars))
        and agg["cars_failed_launch"] == 0
        and agg["cars_failed_image_sanity"] == 0
        and agg["car_upgrade_part_overlap_count"] == 0
        and agg["car_lod0_coarse_standin_used"] == 0
        and agg["car_fallback_texture_count"] == 0
        and agg["car_cockpit_duplicate_parts"] == 0
        and agg["world_textures_dropped_by_cap"] == 0
        and agg["world_unswizzled_xds_uploads"] == 0
    )

    out_path = args.out or (ROOT / "parity" / args.game / "asset_audit.json")
    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_text(json.dumps(agg, indent=2) + "\n", encoding="utf-8")
    print(
        f"[sweep-cars] swept={agg['cars_swept']}/{len(cars)} overlaps={agg['car_upgrade_part_overlap_count']} "
        f"fallback_tex={agg['car_fallback_texture_count']} dropped_world={agg['world_textures_dropped_by_cap']} "
        f"unswizzled={agg['world_unswizzled_xds_uploads']} passed={agg['passed']} -> {out_path}"
    )
    return 0 if agg["passed"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
