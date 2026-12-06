#!/usr/bin/env python3
"""Parity Tooling v2 — Temporal Flicker & Z-Fighting Detector.

Analyzes a consecutive 60 Hz frame burst (`frame_000.png..frame_N.png` plus
`burst_meta.json`) to detect temporal instability invisible to single-frame
MS-SSIM:
  - `car_roi_flip_rate_pct`: 2-step sign-reversal pixel oscillation inside the
    projected car bounding box (classic Z-fighting / double-drawn mesh flicker).
  - `world_roi_flip_rate_pct`: 2-step sign-reversal rate outside the car box.
  - `hf_osc_ratio`: high-frequency (15-30 Hz) vs low-frequency (1-4 Hz) temporal
    FFT energy ratio inside the car ROI.
  - `lod_pop_spikes`: abrupt inter-frame L1 discontinuity spikes (> 3.5x median).

Usage:
  python tools/parity/detect-flicker.py --game fh2 --burst-dir <dir> [--out parity/fh2/flicker_parity.json]
  python tools/parity/detect-flicker.py --self-test
"""
from __future__ import annotations

import argparse
import json
import sys
import tempfile
from datetime import datetime, timezone
from pathlib import Path
from typing import Any

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[2]


def _load_luma(path: Path) -> np.ndarray:
    arr = np.asarray(Image.open(path).convert("RGB"), dtype=np.float32)
    return 0.2126 * arr[:, :, 0] + 0.7152 * arr[:, :, 1] + 0.0722 * arr[:, :, 2]


def analyze_burst(
    burst_dir: Path,
    flip_threshold: float = 10.0,
    max_car_flip_pct: float = 0.15,
    max_world_flip_pct: float = 0.30,
) -> dict[str, Any]:
    meta_path = burst_dir / "burst_meta.json"
    meta = json.loads(meta_path.read_text(encoding="utf-8")) if meta_path.is_file() else {}
    frame_entries = meta.get("frames", [])
    if frame_entries:
        files = [burst_dir / f["file"] for f in frame_entries]
        bboxes = [f.get("car_bbox_screen") for f in frame_entries]
    else:
        files = sorted(burst_dir.glob("frame_*.png"))
        bboxes = [None] * len(files)

    if len(files) < 5:
        raise ValueError(f"need at least 5 consecutive frames in {burst_dir}, found {len(files)}")

    lumas = [_load_luma(p) for p in files]
    h, w = lumas[0].shape
    stack = np.stack(lumas, axis=0)  # (T, H, W)
    t_count = stack.shape[0]

    # Build conservative union car ROI mask across frames (or center fallback).
    car_mask = np.zeros((h, w), dtype=bool)
    any_box = False
    for box in bboxes:
        if box and len(box) == 4:
            x0 = max(0, min(w - 1, int(round(box[0]))))
            y0 = max(0, min(h - 1, int(round(box[1]))))
            x1 = max(x0 + 1, min(w, int(round(box[2]))))
            y1 = max(y0 + 1, min(h, int(round(box[3]))))
            car_mask[y0:y1, x0:x1] = True
            any_box = True
    if not any_box:
        car_mask[int(h * 0.30) : int(h * 0.85), int(w * 0.25) : int(w * 0.75)] = True
    world_mask = ~car_mask

    # 1. Two-step temporal sign reversal: (I_t - I_{t-1}) * (I_{t+1} - I_t) < -tau^2
    #    and both steps exceed flip_threshold luma levels (ignores 1-bit dithering).
    d1 = stack[1:-1] - stack[:-2]
    d2 = stack[2:] - stack[1:-1]
    osc = (d1 * d2 < -(flip_threshold * flip_threshold)) & (np.abs(d1) >= flip_threshold) & (
        np.abs(d2) >= flip_threshold
    )
    car_pix = max(1, int(car_mask.sum()))
    world_pix = max(1, int(world_mask.sum()))
    car_flip_rates = osc[:, car_mask].mean(axis=1) * 100.0
    world_flip_rates = osc[:, world_mask].mean(axis=1) * 100.0 if world_mask.any() else np.zeros(t_count - 2)

    car_flip_mean = float(car_flip_rates.mean())
    car_flip_p95 = float(np.percentile(car_flip_rates, 95))
    world_flip_mean = float(world_flip_rates.mean())

    # 2. High-frequency (15-30 Hz) vs low-frequency (1-4 Hz) temporal FFT energy ratio in car ROI.
    #    Subsample spatially by 4x4 for fast spectral calculation.
    ys, xs = np.where(car_mask)
    y0, y1 = int(ys.min()), int(ys.max()) + 1
    x0, x1 = int(xs.min()), int(xs.max()) + 1
    roi_sub = stack[:, y0:y1:4, x0:x1:4]
    roi_zero = roi_sub - roi_sub.mean(axis=0, keepdims=True)
    fft_mag2 = np.abs(np.fft.rfft(roi_zero, axis=0)) ** 2
    freqs = np.fft.rfftfreq(t_count, d=1.0 / 60.0)
    hf_mask = freqs >= 15.0
    lf_mask = (freqs >= 1.0) & (freqs <= 5.0)
    hf_energy = float(fft_mag2[hf_mask].sum()) if hf_mask.any() else 0.0
    lf_energy = float(fft_mag2[lf_mask].sum()) if lf_mask.any() else 0.0
    hf_osc_ratio = hf_energy / max(1e-6, lf_energy + hf_energy)

    # 3. Abrupt inter-frame L1 discontinuity spikes (LOD pops / sudden flashes).
    step_l1 = np.abs(stack[1:] - stack[:-1]).mean(axis=(1, 2))
    med_l1 = float(np.median(step_l1))
    spike_thresh = max(6.0, med_l1 * 3.5)
    lod_pop_spikes = int(np.sum(step_l1 > spike_thresh))

    passed = (
        car_flip_mean <= max_car_flip_pct
        and world_flip_mean <= max_world_flip_pct
        and lod_pop_spikes == 0
    )

    return {
        "schema": "shift-engine.flicker-parity.v1",
        "generated_at": datetime.now(timezone.utc).isoformat(),
        "burst_dir": str(burst_dir),
        "car": meta.get("car", ""),
        "frame_count": t_count,
        "resolution": [w, h],
        "car_roi_pixels": car_pix,
        "car_roi_flip_rate_pct": round(car_flip_mean, 4),
        "car_roi_flip_p95_pct": round(car_flip_p95, 4),
        "world_roi_flip_rate_pct": round(world_flip_mean, 4),
        "hf_osc_ratio": round(hf_osc_ratio, 4),
        "median_step_l1": round(med_l1, 3),
        "max_step_l1": round(float(step_l1.max()), 3),
        "lod_pop_spikes": lod_pop_spikes,
        "thresholds": {
            "max_car_flip_pct": max_car_flip_pct,
            "max_world_flip_pct": max_world_flip_pct,
            "max_lod_pop_spikes": 0,
        },
        "passed": passed,
    }


def run_self_test() -> int:
    with tempfile.TemporaryDirectory() as td:
        tmp = Path(td)

        # Case 1: Smooth orbiting gradient (zero Z-fighting -> MUST PASS).
        ok_dir = tmp / "smooth"
        ok_dir.mkdir()
        w, h = 160, 90
        xx = np.linspace(0, 255, w, dtype=np.float32)[None, :]
        frames_meta = []
        for f in range(20):
            img = np.clip((xx + f * 3.0) % 255.0, 0, 255).astype(np.uint8)
            rgb = np.stack([img.repeat(h, axis=0)] * 3, axis=-1)
            fn = f"frame_{f:03d}.png"
            Image.fromarray(rgb).save(ok_dir / fn)
            frames_meta.append({"frame": f, "file": fn, "car_bbox_screen": [40, 25, 120, 75]})
        (ok_dir / "burst_meta.json").write_text(json.dumps({"car": "smooth_test", "frames": frames_meta}), encoding="utf-8")
        res_ok = analyze_burst(ok_dir)
        assert res_ok["passed"], f"smooth burst should pass: {res_ok}"
        assert res_ok["car_roi_flip_rate_pct"] <= 0.15, res_ok

        # Case 2: Checkerboard Z-fighting flicker inside car ROI (MUST FAIL).
        bad_dir = tmp / "zfight"
        bad_dir.mkdir()
        frames_meta = []
        for f in range(20):
            rgb = np.full((h, w, 3), 120, dtype=np.uint8)
            val = 230 if (f % 2 == 0) else 25
            rgb[30:70, 50:110, :] = val
            fn = f"frame_{f:03d}.png"
            Image.fromarray(rgb).save(bad_dir / fn)
            frames_meta.append({"frame": f, "file": fn, "car_bbox_screen": [40, 25, 120, 75]})
        (bad_dir / "burst_meta.json").write_text(json.dumps({"car": "zfight_test", "frames": frames_meta}), encoding="utf-8")
        res_bad = analyze_burst(bad_dir)
        assert not res_bad["passed"], f"zfight burst MUST fail: {res_bad}"
        assert res_bad["car_roi_flip_rate_pct"] > 50.0, res_bad

    print("detect-flicker self-test: PASSED")
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description="Parity v2 temporal flicker & Z-fighting detector")
    ap.add_argument("--self-test", action="store_true")
    ap.add_argument("--game", default="fh2")
    ap.add_argument("--burst-dir", type=Path)
    ap.add_argument("--out", type=Path)
    ap.add_argument("--max-car-flip-pct", type=float, default=0.15)
    ap.add_argument("--max-world-flip-pct", type=float, default=0.30)
    args = ap.parse_args()

    if args.self_test:
        return run_self_test()
    if not args.burst_dir:
        ap.error("--burst-dir is required unless --self-test is set")

    res = analyze_burst(args.burst_dir, max_car_flip_pct=args.max_car_flip_pct, max_world_flip_pct=args.max_world_flip_pct)
    out = args.out or (ROOT / "parity" / args.game / "flicker_parity.json")
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps(res, indent=2) + "\n", encoding="utf-8")
    print(
        f"[detect-flicker] {args.game}: car_flip={res['car_roi_flip_rate_pct']:.3f}% "
        f"world_flip={res['world_roi_flip_rate_pct']:.3f}% spikes={res['lod_pop_spikes']} "
        f"passed={res['passed']} -> {out}"
    )
    return 0 if res["passed"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
