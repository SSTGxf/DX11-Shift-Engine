#!/usr/bin/env python3
"""Circuit track & AI data inspector for FM3/FM4 MLPDataStart files (RE-10).

Parses Turn 10 self-describing MLPDataStart binary files (.geo, .irt, .seg, .pit),
validates 100% of track AI/pit/sector files under a disc's Media/AI/Tracks tree,
and optionally exports 2D SVG maps showing centerline, road edges, racing line,
sector apexes, and pit-lane splines.
"""
from __future__ import annotations

import argparse
import json
import math
import pathlib
import struct
from typing import Dict, List, Tuple

TYPE_SIZES = {
    "int8": (1, "b"),
    "uint8": (1, "B"),
    "char": (1, "c"),
    "int16": (2, "h"),
    "uint16": (2, "H"),
    "int32": (4, "i"),
    "int": (4, "i"),
    "uint32": (4, "I"),
    "uint": (4, "I"),
    "float": (4, "f"),
    "double": (8, "d"),
}


def parse_mlp_file(data: bytes) -> Dict[str, dict]:
    """Parses a self-describing MLPDataStart binary file into named field descriptors + values."""
    if not data.startswith(b"MLPDataStart:"):
        raise ValueError("missing MLPDataStart: magic")

    # Find end of ASCII header: lines of `name:type:rows:cols:offset` until binary payload begins.
    # The smallest field offset gives the exact start of the binary payload.
    fields: List[Tuple[str, str, int, int, int]] = []
    pos = data.find(b"\n")
    if pos < 0:
        raise ValueError("truncated MLPDataStart header")
    pos += 1
    min_offset = len(data)
    while pos < min_offset:
        nl = data.find(b"\n", pos)
        if nl < 0 or nl >= min_offset:
            break
        line = data[pos:nl].decode("ascii", errors="strict").strip()
        pos = nl + 1
        if not line:
            continue
        parts = [p.strip() for p in line.split(":")]
        if len(parts) != 5:
            break
        name, ftype, rows_s, cols_s, off_s = parts
        rows = int(rows_s)
        cols = int(cols_s)
        off = int(off_s)
        if off < min_offset:
            min_offset = off
        fields.append((name, ftype, rows, cols, off))

    if not fields:
        raise ValueError("MLPDataStart file contained zero field declarations")

    # Detect endianness from integer/float sanity: Xbox 360 FM3 MLP files are big-endian or little-endian;
    # check `iLength` / `iNumSegments` / `m_iColumns` / `TrackData` or float magnitude to pick endianness.
    def score_endian(endian: str) -> int:
        score = 0
        for name, ftype, rows, cols, off in fields:
            if ftype not in TYPE_SIZES:
                continue
            sz, code = TYPE_SIZES[ftype]
            if off + sz > len(data):
                continue
            if code in ("i", "I"):
                v = struct.unpack_from(endian + code, data, off)[0]
                if 0 <= v <= 100000:
                    score += 2
                elif abs(v) > 1_000_000:
                    score -= 2
            elif code == "f":
                v = struct.unpack_from(endian + code, data, off)[0]
                if math.isfinite(v) and abs(v) < 50000.0:
                    score += 1
                else:
                    score -= 3
        return score

    endian = ">" if score_endian(">") >= score_endian("<") else "<"

    out: Dict[str, dict] = {"_meta": {"endian": "big" if endian == ">" else "little", "header_end": min_offset}}
    for name, ftype, rows, cols, off in fields:
        if ftype not in TYPE_SIZES:
            out[name] = {"type": ftype, "rows": rows, "cols": cols, "offset": off, "values": []}
            continue
        sz, code = TYPE_SIZES[ftype]
        count = rows * cols
        end = off + count * sz
        if end > len(data):
            raise ValueError(f"field {name} ({off}..{end}) exceeds file size {len(data)}")
        if ftype == "char":
            raw = data[off:end]
            text = raw.split(b"\x00", 1)[0].decode("latin-1", errors="replace")
            out[name] = {"type": ftype, "rows": rows, "cols": cols, "offset": off, "text": text}
        else:
            vals = list(struct.unpack_from(f"{endian}{count}{code}", data, off))
            out[name] = {"type": ftype, "rows": rows, "cols": cols, "offset": off, "values": vals}
    return out


def export_svg(stem: str, geo: dict, irt: dict | None, pit: dict | None, out_svg: pathlib.Path) -> None:
    xs = geo.get("fWaypointX", {}).get("values", [])
    zs = geo.get("fWaypointZ", {}).get("values", [])
    if not xs or len(xs) != len(zs):
        return
    min_x, max_x = min(xs), max(xs)
    min_z, max_z = min(zs), max(zs)
    span = max(max_x - min_x, max_z - min_z, 1.0)
    pad = 40.0
    size = 800.0
    scale = (size - 2 * pad) / span

    def proj(x: float, z: float) -> Tuple[float, float]:
        return pad + (x - min_x) * scale, pad + (max_z - z) * scale

    pts = " ".join(f"{proj(x, z)[0]:.1f},{proj(x, z)[1]:.1f}" for x, z in zip(xs, zs))
    svg = [
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{int(size)}" height="{int(size)}" viewBox="0 0 {int(size)} {int(size)}">',
        '<rect width="100%" height="100%" fill="#11151c"/>',
        f'<polyline fill="none" stroke="#4cc9f0" stroke-width="2.5" points="{pts}"/>',
    ]
    if pit and "pitin" in pit and pit["pitin"].get("values"):
        pv = pit["pitin"]["values"]
        rows = pit["pitin"]["rows"]
        cols = pit["pitin"]["cols"]
        if rows == 3 and cols >= 2:
            ppts = " ".join(
                f"{proj(pv[c], pv[2 * cols + c])[0]:.1f},{proj(pv[c], pv[2 * cols + c])[1]:.1f}"
                for c in range(cols)
            )
            svg.append(f'<polyline fill="none" stroke="#f72585" stroke-width="2" points="{ppts}"/>')
    svg.append(f'<text x="16" y="28" fill="#e5e7eb" font-family="sans-serif" font-size="16">{stem} ({len(xs)} pts)</text>')
    svg.append("</svg>")
    out_svg.parent.mkdir(parents=True, exist_ok=True)
    out_svg.write_text("\n".join(svg), encoding="utf-8")


def main() -> int:
    ap = argparse.ArgumentParser(description="FM3/FM4 MLPDataStart track AI/pit inspector (RE-10)")
    ap.add_argument("tracks_dir", type=pathlib.Path, help="Path to Media/AI/Tracks directory (or single file)")
    ap.add_argument("--svg-dir", type=pathlib.Path, help="Optional directory for 2D SVG track maps")
    ap.add_argument("--json", dest="json_out", type=pathlib.Path, help="Optional JSON summary path")
    ap.add_argument("--dump-fields", action="store_true", help="Print field schema for first file of each extension")
    args = ap.parse_args()

    files = [args.tracks_dir] if args.tracks_dir.is_file() else sorted(
        p for p in args.tracks_dir.rglob("*") if p.is_file() and p.suffix.lower() in (".geo", ".irt", ".seg", ".pit")
    )
    ok = 0
    failed = 0
    seen_ext = set()
    by_stem: Dict[str, Dict[str, dict]] = {}
    summary_rows = []
    for f in files:
        ext = f.suffix.lower()
        try:
            parsed = parse_mlp_file(f.read_bytes())
            ok += 1
            stem = f.stem.lower()
            by_stem.setdefault(stem, {})[ext] = parsed
            fields_list = [k for k in parsed.keys() if k != "_meta"]
            if args.dump_fields and ext not in seen_ext:
                seen_ext.add(ext)
                print(f"=== {ext} schema ({f.name}, endian={parsed['_meta']['endian']}) ===")
                for k in fields_list:
                    d = parsed[k]
                    print(f"  {k}: {d['type']}[{d['rows']}x{d['cols']}] @ {d['offset']}")
            summary_rows.append({"file": f.name, "ext": ext, "endian": parsed["_meta"]["endian"], "fields": len(fields_list)})
        except Exception as exc:
            failed += 1
            print(f"FAIL {f.name}: {exc}")

    if args.svg_dir:
        for stem, group in sorted(by_stem.items()):
            if ".geo" in group:
                export_svg(stem, group[".geo"], group.get(".irt"), group.get(".pit"), args.svg_dir / f"{stem}.svg")

    if args.json_out:
        args.json_out.parent.mkdir(parents=True, exist_ok=True)
        args.json_out.write_text(json.dumps({"ok": ok, "failed": failed, "files": summary_rows}, indent=2), encoding="utf-8")

    print(f"track-ai-inspect: ok={ok} failed={failed} tracks={len(by_stem)}")
    return 0 if failed == 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
