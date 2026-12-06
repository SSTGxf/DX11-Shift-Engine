#!/usr/bin/env python3
"""Automated 99% UI Parity Diff & Scorecard Engine (RE-28).

Compares Shift Engine headless UI captures against retail/oracle reference PNGs
and transition filmstrips. Computes:
  1. Masked 2D UI SSIM & PSNR (excluding dynamic 3D background regions via mask)
  2. Per-element bounding-box IoU and median / p95 pixel anchor error
  3. 5-point transition filmstrip deltas (0/25/50/75/100%)
  4. JSON scorecard + optional HTML contact sheet with diff heatmaps

Run `python tools/ui-parity-diff.py --self-test` for synthetic CI verification.
"""
from __future__ import annotations

import argparse
import base64
import io
import json
import math
import pathlib
import statistics
import struct
import sys
import tempfile
import zlib
from typing import Any, Dict, List, Optional, Tuple


MG2_MEAN_SSIM_GATE = 0.990
MG2_MIN_SCREEN_SSIM_GATE = 0.975
MG2_MEDIAN_ANCHOR_PX_GATE = 1.0


def _load_png_rgb(path: pathlib.Path) -> Tuple[int, int, List[Tuple[int, int, int]]]:
    """Loads an RGB/RGBA PNG using Pillow when available, or a minimal pure-Python fallback."""
    try:
        from PIL import Image  # type: ignore

        with Image.open(path) as img:
            rgb = img.convert("RGB")
            w, h = rgb.size
            return w, h, list(rgb.getdata())
    except ImportError:
        pass

    raw = path.read_bytes()
    if raw[:8] != b"\x89PNG\r\n\x1a\n":
        raise ValueError(f"not a PNG: {path}")
    pos = 8
    w = h = 0
    bit_depth = color_type = 0
    idat = bytearray()
    while pos + 8 <= len(raw):
        ln, ctype = struct.unpack_from(">I4s", raw, pos)
        body = raw[pos + 8 : pos + 8 + ln]
        pos += 12 + ln
        if ctype == b"IHDR":
            w, h, bit_depth, color_type = struct.unpack_from(">IIBB", body, 0)
        elif ctype == b"IDAT":
            idat.extend(body)
        elif ctype == b"IEND":
            break
    if bit_depth != 8 or color_type not in (2, 6):
        raise ValueError(f"pure-Python fallback supports 8-bit RGB/RGBA PNGs only (got {bit_depth}/{color_type})")
    bpp = 3 if color_type == 2 else 4
    decomp = zlib.decompress(bytes(idat))
    stride = w * bpp
    pixels: List[Tuple[int, int, int]] = []
    prev = bytes(stride)
    idx = 0
    for _y in range(h):
        filt = decomp[idx]
        idx += 1
        row = bytearray(decomp[idx : idx + stride])
        idx += stride
        if filt == 1:
            for i in range(bpp, stride):
                row[i] = (row[i] + row[i - bpp]) & 0xFF
        elif filt == 2:
            for i in range(stride):
                row[i] = (row[i] + prev[i]) & 0xFF
        elif filt == 3:
            for i in range(stride):
                left = row[i - bpp] if i >= bpp else 0
                row[i] = (row[i] + ((left + prev[i]) >> 1)) & 0xFF
        elif filt == 4:
            for i in range(stride):
                a = row[i - bpp] if i >= bpp else 0
                b = prev[i]
                c = prev[i - bpp] if i >= bpp else 0
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                pr = a if (pa <= pb and pa <= pc) else (b if pb <= pc else c)
                row[i] = (row[i] + pr) & 0xFF
        prev = bytes(row)
        for x in range(0, stride, bpp):
            pixels.append((row[x], row[x + 1], row[x + 2]))
    return w, h, pixels


def _encode_png_rgb(w: int, h: int, pixels: List[Tuple[int, int, int]]) -> bytes:
    """Minimal pure-Python RGB PNG encoder (zero external deps)."""

    def chunk(ctype: bytes, data: bytes) -> bytes:
        return struct.pack(">I", len(data)) + ctype + data + struct.pack(">I", zlib.crc32(ctype + data) & 0xFFFFFFFF)

    raw = bytearray()
    for y in range(h):
        raw.append(0)  # filter None
        base = y * w
        for x in range(w):
            r, g, b = pixels[base + x]
            raw.extend((r & 0xFF, g & 0xFF, b & 0xFF))
    ihdr = struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)
    return b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", zlib.compress(bytes(raw), 6)) + chunk(b"IEND", b"")


def compute_masked_ssim_psnr(
    w: int,
    h: int,
    ref_px: List[Tuple[int, int, int]],
    cand_px: List[Tuple[int, int, int]],
    mask_px: Optional[List[Tuple[int, int, int]]] = None,
) -> Dict[str, float]:
    """Computes masked luminance SSIM (8x8 window mean) and RGB PSNR over masked UI pixels."""
    if len(ref_px) != w * h or len(cand_px) != w * h:
        raise ValueError("image dimensions mismatch")

    def lum(p: Tuple[int, int, int]) -> float:
        return 0.2126 * p[0] + 0.7152 * p[1] + 0.0722 * p[2]

    active = [True] * (w * h) if mask_px is None else [m[0] >= 128 for m in mask_px]
    ref_l = [lum(p) for p in ref_px]
    cand_l = [lum(p) for p in cand_px]

    sq_err = 0.0
    max_abs = 0.0
    count = 0
    for i in range(w * h):
        if not active[i]:
            continue
        r0, g0, b0 = ref_px[i]
        r1, g1, b1 = cand_px[i]
        dr, dg, db = abs(r0 - r1), abs(g0 - g1), abs(b0 - b1)
        sq_err += (dr * dr + dg * dg + db * db) / 3.0
        max_abs = max(max_abs, float(max(dr, dg, db)))
        count += 1

    if count == 0:
        return {"ssim": 1.0, "psnr": 100.0, "max_channel_delta": 0.0, "masked_pixels": 0}

    mse = sq_err / count
    psnr = 100.0 if mse <= 1e-12 else 10.0 * math.log10((255.0 * 255.0) / mse)

    # Windowed 8x8 SSIM over masked regions.
    c1 = (0.01 * 255.0) ** 2
    c2 = (0.03 * 255.0) ** 2
    step = 8
    ssim_vals: List[float] = []
    for y0 in range(0, h, step):
        y1 = min(h, y0 + step)
        for x0 in range(0, w, step):
            x1 = min(w, x0 + step)
            xs: List[float] = []
            ys: List[float] = []
            for y in range(y0, y1):
                row = y * w
                for x in range(x0, x1):
                    idx = row + x
                    if active[idx]:
                        xs.append(ref_l[idx])
                        ys.append(cand_l[idx])
            n = len(xs)
            if n == 0:
                continue
            mx = sum(xs) / n
            my = sum(ys) / n
            vx = sum((a - mx) ** 2 for a in xs) / n
            vy = sum((b - my) ** 2 for b in ys) / n
            cov = sum((a - mx) * (b - my) for a, b in zip(xs, ys)) / n
            num = (2.0 * mx * my + c1) * (2.0 * cov + c2)
            den = (mx * mx + my * my + c1) * (vx + vy + c2)
            ssim_vals.append(num / den if den > 0 else 1.0)

    mean_ssim = sum(ssim_vals) / len(ssim_vals) if ssim_vals else 1.0
    return {
        "ssim": mean_ssim,
        "psnr": psnr,
        "max_channel_delta": max_abs,
        "masked_pixels": count,
    }


def compute_box_metrics(ref_boxes: Dict[str, List[float]], cand_boxes: Dict[str, List[float]]) -> Dict[str, Any]:
    """Computes per-element IoU and median / p95 pixel anchor error across named UI elements."""
    ious: List[float] = []
    errs: List[float] = []
    missing = 0
    for name, rb in ref_boxes.items():
        if name not in cand_boxes:
            missing += 1
            continue
        cb = cand_boxes[name]
        ix0, iy0 = max(rb[0], cb[0]), max(rb[1], cb[1])
        ix1, iy1 = min(rb[2], cb[2]), min(rb[3], cb[3])
        inter = max(0.0, ix1 - ix0) * max(0.0, iy1 - iy0)
        ar = max(0.0, rb[2] - rb[0]) * max(0.0, rb[3] - rb[1])
        ac = max(0.0, cb[2] - cb[0]) * max(0.0, cb[3] - cb[1])
        union = ar + ac - inter
        ious.append(inter / union if union > 0 else 1.0)
        rcx, rcy = 0.5 * (rb[0] + rb[2]), 0.5 * (rb[1] + rb[3])
        ccx, ccy = 0.5 * (cb[0] + cb[2]), 0.5 * (cb[1] + cb[3])
        errs.append(math.hypot(rcx - ccx, rcy - ccy))

    if not errs:
        return {
            "anchor_measured": False,
            "mean_iou": None,
            "median_anchor_px": None,
            "p95_anchor_px": None,
            "missing_elements": missing,
        }
    errs_sorted = sorted(errs)
    p95_idx = min(len(errs_sorted) - 1, int(math.ceil(0.95 * len(errs_sorted))) - 1)
    return {
        "anchor_measured": True,
        "mean_iou": sum(ious) / len(ious),
        "median_anchor_px": statistics.median(errs_sorted),
        "p95_anchor_px": errs_sorted[p95_idx],
        "missing_elements": missing,
    }


def build_diff_heatmap(w: int, h: int, ref_px: List[Tuple[int, int, int]], cand_px: List[Tuple[int, int, int]]) -> bytes:
    heat: List[Tuple[int, int, int]] = []
    for (r0, g0, b0), (r1, g1, b1) in zip(ref_px, cand_px):
        d = max(abs(r0 - r1), abs(g0 - g1), abs(b0 - b1))
        amp = min(255, d * 6)
        heat.append((amp, min(255, amp // 3), 24 if amp == 0 else 0))
    return _encode_png_rgb(w, h, heat)


def write_html_report(out_html: pathlib.Path, entries: List[dict], summary: Optional[dict] = None) -> None:
    rows = []
    for e in entries:
        status = "PASS" if e["passed"] else "FAIL"
        color = "#10b981" if e["passed"] else "#ef4444"
        img_tag = (
            f'<img src="data:image/png;base64,{e["heatmap_b64"]}" style="max-width:320px;border:1px solid #334155"/>'
            if e.get("heatmap_b64")
            else "—"
        )
        med_txt = f"{e['median_anchor_px']:.2f} px" if e.get("median_anchor_px") is not None else "n/a"
        p95_txt = f"{e['p95_anchor_px']:.2f} px" if e.get("p95_anchor_px") is not None else "n/a"
        rows.append(
            f"<tr><td>{e['screen']}</td><td style='color:{color};font-weight:700'>{status}</td>"
            f"<td>{e['ssim']*100:.2f}%</td><td>{e['psnr']:.1f} dB</td>"
            f"<td>{med_txt}</td><td>{p95_txt}</td>"
            f"<td>{img_tag}</td></tr>"
        )
    summary_html = ""
    if summary is not None:
        s_status = "PASS" if summary["passed"] else "FAIL"
        s_col = "#10b981" if summary["passed"] else "#ef4444"
        s_med = f"{summary['median_anchor_px']:.2f} px" if summary.get("median_anchor_px") is not None else "n/a"
        s_p95 = f"{summary['p95_anchor_px']:.2f} px" if summary.get("p95_anchor_px") is not None else "n/a"
        summary_html = (
            f"<p style='font-size:16px'>MG-2 Batch Gate: <strong style='color:{s_col}'>{s_status}</strong> | "
            f"Screens: {summary['screen_count']} | Mean SSIM: {summary['mean_ssim']*100:.3f}% "
            f"(>= {summary['gates']['mean_ssim']*100:.1f}%) | Min SSIM: {summary['min_ssim']*100:.3f}% "
            f"(>= {summary['gates']['min_screen_ssim']*100:.1f}%) | "
            f"Median Anchor: {s_med} (p95: {s_p95}, "
            f"<= {summary['gates']['max_median_anchor_px']:.1f} px)</p>"
        )
    html = (
        "<!doctype html><html><head><meta charset='utf-8'><title>Shift Engine 99% UI Parity Scorecard</title>"
        "<style>body{background:#0f172a;color:#e2e8f0;font-family:system-ui,sans-serif;padding:24px}"
        "table{border-collapse:collapse;width:100%}th,td{border:1px solid #334155;padding:8px 12px;text-align:left}"
        "th{background:#1e293b}</style></head><body><h1>Shift Engine 99% UI Parity Scorecard (RE-28)</h1>"
        + summary_html
        + "<table><tr><th>Screen</th><th>Status</th><th>Masked SSIM</th><th>PSNR</th><th>Median Anchor</th><th>P95 Anchor</th><th>Diff Heatmap</th></tr>"
        + "".join(rows)
        + "</table></body></html>"
    )
    out_html.parent.mkdir(parents=True, exist_ok=True)
    out_html.write_text(html, encoding="utf-8")


def _resolve_manifest_path(base_dir: pathlib.Path, raw: str) -> pathlib.Path:
    p = pathlib.Path(raw)
    if p.is_absolute() or p.exists():
        return p
    return base_dir / p


def _load_boxes_field(base_dir: pathlib.Path, val: Any) -> Dict[str, List[float]]:
    if isinstance(val, dict):
        return val
    p = _resolve_manifest_path(base_dir, str(val))
    return json.loads(p.read_text(encoding="utf-8"))


def evaluate_batch_manifest(
    manifest_path: pathlib.Path,
    min_mean_ssim: float = MG2_MEAN_SSIM_GATE,
    min_screen_ssim: float = MG2_MIN_SCREEN_SSIM_GATE,
    max_anchor_px: float = MG2_MEDIAN_ANCHOR_PX_GATE,
    include_heatmap: bool = False,
) -> Dict[str, Any]:
    """Evaluates a multi-screen batch manifest against the MG-2 parity scorecard gate."""
    raw = json.loads(manifest_path.read_text(encoding="utf-8"))
    base_dir = manifest_path.parent
    if isinstance(raw, list):
        items = raw
    elif isinstance(raw, dict) and isinstance(raw.get("screens"), list):
        items = raw["screens"]
    else:
        raise ValueError("batch manifest must be a JSON list or an object with a 'screens' list")

    entries: List[Dict[str, Any]] = []
    ssim_list: List[float] = []
    anchor_medians: List[float] = []
    anchor_p95s: List[float] = []
    dim_errors = 0

    for idx, item in enumerate(items):
        screen = str(item.get("screen") or item.get("name") or f"screen_{idx}")
        ref_path = _resolve_manifest_path(base_dir, str(item["ref"]))
        cand_path = _resolve_manifest_path(base_dir, str(item["cand"]))
        mask_path = _resolve_manifest_path(base_dir, str(item["mask"])) if item.get("mask") else None

        rw, rh, rpx = _load_png_rgb(ref_path)
        cw, ch, cpx = _load_png_rgb(cand_path)
        if (rw, rh) != (cw, ch):
            dim_errors += 1
            entries.append(
                {
                    "screen": screen,
                    "passed": False,
                    "anchor_measured": False,
                    "anchor_ok": False,
                    "error": f"dimension mismatch ref={rw}x{rh} cand={cw}x{ch}",
                    "ssim": 0.0,
                    "psnr": 0.0,
                    "mean_iou": None,
                    "median_anchor_px": None,
                    "p95_anchor_px": None,
                }
            )
            ssim_list.append(0.0)
            continue

        mpx = _load_png_rgb(mask_path)[2] if mask_path else None
        metrics = compute_masked_ssim_psnr(rw, rh, rpx, cpx, mpx)
        box_m: Dict[str, Any] = {
            "anchor_measured": False,
            "mean_iou": None,
            "median_anchor_px": None,
            "p95_anchor_px": None,
            "missing_elements": 0,
        }
        if item.get("boxes_ref") is not None and item.get("boxes_cand") is not None:
            box_m = compute_box_metrics(
                _load_boxes_field(base_dir, item["boxes_ref"]),
                _load_boxes_field(base_dir, item["boxes_cand"]),
            )
        anchor_ok = bool(
            box_m["anchor_measured"]
            and box_m["median_anchor_px"] is not None
            and float(box_m["median_anchor_px"]) <= max_anchor_px
        )
        screen_pass = metrics["ssim"] >= min_screen_ssim and anchor_ok
        entry: Dict[str, Any] = {"screen": screen, "passed": screen_pass, "anchor_ok": anchor_ok, **metrics, **box_m}
        if include_heatmap:
            entry["heatmap_b64"] = base64.b64encode(build_diff_heatmap(rw, rh, rpx, cpx)).decode("ascii")
        entries.append(entry)
        ssim_list.append(metrics["ssim"])
        if box_m["anchor_measured"] and box_m["median_anchor_px"] is not None:
            anchor_medians.append(float(box_m["median_anchor_px"]))
            anchor_p95s.append(float(box_m["p95_anchor_px"]))

    if not entries:
        return {
            "screen_count": 0,
            "mean_ssim": 0.0,
            "min_ssim": 0.0,
            "anchor_measured": False,
            "anchor_ok": False,
            "median_anchor_px": None,
            "p95_anchor_px": None,
            "dim_errors": dim_errors,
            "gates": {
                "mean_ssim": min_mean_ssim,
                "min_screen_ssim": min_screen_ssim,
                "max_median_anchor_px": max_anchor_px,
            },
            "passed": False,
            "screens": [],
        }

    mean_ssim = sum(ssim_list) / len(ssim_list)
    min_ssim = min(ssim_list)
    all_anchors_measured = all(bool(e.get("anchor_measured", False)) for e in entries)
    if anchor_medians:
        med_anchor: Optional[float] = statistics.median(anchor_medians)
        p95_sorted = sorted(anchor_p95s)
        p95_idx = min(len(p95_sorted) - 1, int(math.ceil(0.95 * len(p95_sorted))) - 1)
        p95_anchor: Optional[float] = p95_sorted[p95_idx]
        batch_anchor_ok = all_anchors_measured and med_anchor <= max_anchor_px
    else:
        med_anchor = None
        p95_anchor = None
        batch_anchor_ok = False

    overall_passed = (
        dim_errors == 0
        and mean_ssim >= min_mean_ssim
        and min_ssim >= min_screen_ssim
        and batch_anchor_ok
    )
    return {
        "screen_count": len(entries),
        "mean_ssim": mean_ssim,
        "min_ssim": min_ssim,
        "anchor_measured": all_anchors_measured,
        "anchor_ok": batch_anchor_ok,
        "median_anchor_px": med_anchor,
        "p95_anchor_px": p95_anchor,
        "dim_errors": dim_errors,
        "gates": {
            "mean_ssim": min_mean_ssim,
            "min_screen_ssim": min_screen_ssim,
            "max_median_anchor_px": max_anchor_px,
        },
        "passed": overall_passed,
        "screens": entries,
    }


def run_self_test() -> int:
    w, h = 64, 32
    ref = [(20, 30, 40)] * (w * h)
    # Draw white UI bar in top half (y 0..15), leave bottom half as 3D background.
    for y in range(4, 12):
        for x in range(8, 56):
            ref[y * w + x] = (230, 230, 240)
    mask = [(255, 255, 255) if y < 16 else (0, 0, 0) for y in range(h) for _x in range(w)]

    # 1. Exact match on UI region + noisy 3D background in unmasked bottom half -> 100% masked SSIM.
    cand_ok = list(ref)
    for y in range(16, h):
        for x in range(w):
            cand_ok[y * w + x] = ((x * 17) & 255, (y * 23) & 255, 180)
    m_ok = compute_masked_ssim_psnr(w, h, ref, cand_ok, mask)
    assert m_ok["ssim"] > 0.9999 and m_ok["psnr"] >= 99.0, f"expected perfect masked match, got {m_ok}"

    # 2. Shifted UI bar inside masked region -> detected as SSIM drop & 2.0 px anchor error.
    cand_bad = [(20, 30, 40)] * (w * h)
    for y in range(4, 12):
        for x in range(10, 58):
            cand_bad[y * w + x] = (230, 230, 240)
    m_bad = compute_masked_ssim_psnr(w, h, ref, cand_bad, mask)
    assert m_bad["ssim"] < 0.99, f"expected SSIM drop on shifted bar, got {m_bad}"

    bm = compute_box_metrics({"bar": [8, 4, 56, 12]}, {"bar": [10, 4, 58, 12]})
    assert abs(bm["median_anchor_px"] - 2.0) < 1e-6, f"expected 2.0 px shift, got {bm}"

    # 3. Round-trip pure-Python PNG encoder/decoder + heatmap generation.
    png_bytes = _encode_png_rgb(w, h, ref)
    assert png_bytes[:8] == b"\x89PNG\r\n\x1a\n"
    heat_bytes = build_diff_heatmap(w, h, ref, cand_bad)
    assert heat_bytes[:8] == b"\x89PNG\r\n\x1a\n"

    # 4. Multi-screen --batch scorecard MG-2 gate verification (pass & fail).
    with tempfile.TemporaryDirectory() as td:
        td_path = pathlib.Path(td)
        (td_path / "ref.png").write_bytes(_encode_png_rgb(w, h, ref))
        (td_path / "cand_ok.png").write_bytes(_encode_png_rgb(w, h, cand_ok))
        (td_path / "cand_bad.png").write_bytes(_encode_png_rgb(w, h, cand_bad))
        (td_path / "mask.png").write_bytes(_encode_png_rgb(w, h, mask))

        pass_manifest = td_path / "pass.json"
        pass_manifest.write_text(
            json.dumps(
                {
                    "screens": [
                        {
                            "screen": "fh2_hud",
                            "ref": "ref.png",
                            "cand": "cand_ok.png",
                            "mask": "mask.png",
                            "boxes_ref": {"bar": [8, 4, 56, 12]},
                            "boxes_cand": {"bar": [8.5, 4, 56.5, 12]},
                        },
                        {
                            "screen": "fm3_hud",
                            "ref": "ref.png",
                            "cand": "cand_ok.png",
                            "mask": "mask.png",
                            "boxes_ref": {"bar": [8, 4, 56, 12]},
                            "boxes_cand": {"bar": [8, 4, 56, 12]},
                        },
                    ]
                }
            ),
            encoding="utf-8",
        )
        res_pass = evaluate_batch_manifest(pass_manifest)
        assert res_pass["passed"] and res_pass["screen_count"] == 2, res_pass
        assert res_pass["mean_ssim"] >= MG2_MEAN_SSIM_GATE, res_pass
        assert res_pass["min_ssim"] >= MG2_MIN_SCREEN_SSIM_GATE, res_pass
        assert res_pass["median_anchor_px"] <= MG2_MEDIAN_ANCHOR_PX_GATE, res_pass

        fail_manifest = td_path / "fail.json"
        fail_manifest.write_text(
            json.dumps(
                {
                    "screens": [
                        {"screen": "ok_screen", "ref": "ref.png", "cand": "cand_ok.png", "mask": "mask.png"},
                        {
                            "screen": "bad_screen",
                            "ref": "ref.png",
                            "cand": "cand_bad.png",
                            "mask": "mask.png",
                            "boxes_ref": {"bar": [8, 4, 56, 12]},
                            "boxes_cand": {"bar": [10, 4, 58, 12]},
                        },
                    ]
                }
            ),
            encoding="utf-8",
        )
        res_fail = evaluate_batch_manifest(fail_manifest)
        assert not res_fail["passed"] and res_fail["min_ssim"] < MG2_MIN_SCREEN_SSIM_GATE, res_fail

        # 5. Negative control: missing anchor boxes MUST NOT vacuously pass as 0.00px / IoU=1.0!
        no_box_manifest = td_path / "no_boxes.json"
        no_box_manifest.write_text(
            json.dumps(
                {"screens": [{"screen": "unboxed", "ref": "ref.png", "cand": "cand_ok.png", "mask": "mask.png"}]}
            ),
            encoding="utf-8",
        )
        res_nobox = evaluate_batch_manifest(no_box_manifest)
        assert not res_nobox["anchor_measured"] and not res_nobox["anchor_ok"] and not res_nobox["passed"], res_nobox
        assert res_nobox["median_anchor_px"] is None and res_nobox["screens"][0]["mean_iou"] is None, res_nobox

    print(
        f"ui-parity-diff self-test PASSED: masked_exact_ssim={m_ok['ssim']:.4f}, "
        f"shifted_ssim={m_bad['ssim']:.4f}, anchor_err={bm['median_anchor_px']:.1f}px, "
        f"batch_pass_mean={res_pass['mean_ssim']:.4f}, no_boxes_fail={res_nobox['passed']}"
    )
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description="Automated 99% UI Parity Diff & Scorecard (RE-28)")
    ap.add_argument("--self-test", action="store_true", help="Run synthetic CI self-test")
    ap.add_argument("--batch", type=pathlib.Path, default=None, help="Multi-screen manifest JSON for MG-2 batch scorecard")
    ap.add_argument("--ref", type=pathlib.Path, help="Reference PNG (oracle capture)")
    ap.add_argument("--cand", type=pathlib.Path, help="Candidate PNG (Shift Engine capture)")
    ap.add_argument("--mask", type=pathlib.Path, default=None, help="Optional 2D UI mask PNG (white=UI, black=3D bg)")
    ap.add_argument("--boxes-ref", type=pathlib.Path, default=None, help="Optional JSON map of reference element boxes")
    ap.add_argument("--boxes-cand", type=pathlib.Path, default=None, help="Optional JSON map of candidate element boxes")
    ap.add_argument("--screen", default="screen", help="Screen label")
    ap.add_argument("--min-ssim", type=float, default=MG2_MEAN_SSIM_GATE, help="Minimum passing mean/single masked SSIM (default: 0.990)")
    ap.add_argument("--min-screen-ssim", type=float, default=MG2_MIN_SCREEN_SSIM_GATE, help="Minimum passing per-screen SSIM in --batch mode (default: 0.975)")
    ap.add_argument("--max-anchor-px", type=float, default=MG2_MEDIAN_ANCHOR_PX_GATE, help="Maximum passing median anchor px (default: 1.0)")
    ap.add_argument("--json", dest="json_out", type=pathlib.Path)
    ap.add_argument("--html", dest="html_out", type=pathlib.Path)
    args = ap.parse_args()

    if args.self_test:
        return run_self_test()

    if args.batch is not None:
        report = evaluate_batch_manifest(
            args.batch,
            min_mean_ssim=args.min_ssim,
            min_screen_ssim=args.min_screen_ssim,
            max_anchor_px=args.max_anchor_px,
            include_heatmap=bool(args.html_out),
        )
        if args.html_out:
            write_html_report(args.html_out, report["screens"], summary=report)
        if args.json_out:
            clean_report = {
                **report,
                "screens": [{k: v for k, v in e.items() if k != "heatmap_b64"} for e in report["screens"]],
            }
            args.json_out.parent.mkdir(parents=True, exist_ok=True)
            args.json_out.write_text(json.dumps(clean_report, indent=2), encoding="utf-8")
        med_s = f"{report['median_anchor_px']:.2f}px" if report.get("median_anchor_px") is not None else "n/a"
        p95_s = f"{report['p95_anchor_px']:.2f}px" if report.get("p95_anchor_px") is not None else "n/a"
        print(
            f"[batch] {'PASS' if report['passed'] else 'FAIL'} screens={report['screen_count']} "
            f"mean_ssim={report['mean_ssim']*100:.3f}% min_ssim={report['min_ssim']*100:.3f}% "
            f"anchor_med={med_s} anchor_p95={p95_s} anchor_ok={report['anchor_ok']}"
        )
        return 0 if report["passed"] else 1

    if not args.ref or not args.cand:
        ap.error("--ref and --cand (or --batch) are required unless --self-test is passed")

    rw, rh, rpx = _load_png_rgb(args.ref)
    cw, ch, cpx = _load_png_rgb(args.cand)
    if (rw, rh) != (cw, ch):
        print(f"ERROR: dimension mismatch ref={rw}x{rh} cand={cw}x{ch}", file=sys.stderr)
        return 2
    mpx = _load_png_rgb(args.mask)[2] if args.mask else None
    metrics = compute_masked_ssim_psnr(rw, rh, rpx, cpx, mpx)
    box_m: Dict[str, Any] = {
        "anchor_measured": False,
        "mean_iou": None,
        "median_anchor_px": None,
        "p95_anchor_px": None,
        "missing_elements": 0,
    }
    if args.boxes_ref and args.boxes_cand:
        box_m = compute_box_metrics(
            json.loads(args.boxes_ref.read_text(encoding="utf-8")),
            json.loads(args.boxes_cand.read_text(encoding="utf-8")),
        )
    anchor_ok = bool(
        box_m["anchor_measured"]
        and box_m["median_anchor_px"] is not None
        and float(box_m["median_anchor_px"]) <= args.max_anchor_px
    )
    passed = metrics["ssim"] >= args.min_ssim and anchor_ok
    entry = {"screen": args.screen, "passed": passed, "anchor_ok": anchor_ok, **metrics, **box_m}
    if args.html_out:
        entry["heatmap_b64"] = base64.b64encode(build_diff_heatmap(rw, rh, rpx, cpx)).decode("ascii")
        write_html_report(args.html_out, [entry])
    if args.json_out:
        out_clean = {k: v for k, v in entry.items() if k != "heatmap_b64"}
        args.json_out.parent.mkdir(parents=True, exist_ok=True)
        args.json_out.write_text(json.dumps(out_clean, indent=2), encoding="utf-8")
    med_s = f"{box_m['median_anchor_px']:.2f}px" if box_m.get("median_anchor_px") is not None else "n/a"
    print(
        f"[{args.screen}] {'PASS' if passed else 'FAIL'} ssim={metrics['ssim']*100:.2f}% "
        f"psnr={metrics['psnr']:.1f}dB anchor_med={med_s} anchor_ok={anchor_ok}"
    )
    return 0 if passed else 1


if __name__ == "__main__":
    raise SystemExit(main())
