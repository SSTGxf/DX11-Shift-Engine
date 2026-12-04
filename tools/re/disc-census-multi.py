#!/usr/bin/env python3
"""Generalized multi-title disc & archive census (RE-05).

Inspects extracted folders, direct Xbox 360 XISO/GDFX ISOs (XGD2/XGD3),
and Disc 2 STFS trees without requiring full extraction. Emits extension
counts, byte totals, ZIP compression method distributions, and Markdown
or JSON reports.
"""
from __future__ import annotations

import argparse
import collections
import io
import json
import os
import pathlib
import struct
import sys
import zipfile
from typing import Iterator, Tuple

XISO_MAGIC = b"MICROSOFT*XBOX*MEDIA"
XISO_SECTOR = 2048
XISO_CANDIDATE_OFFSETS = (
    0x00000000,   # raw XISO
    0x00000000 + 32 * 2048,
    0x0FD90000,   # XGD2 game partition
    0x02080000,   # XGD3 game partition
    0x18300000,   # XGD1
)


class XisoReader:
    """Minimal read-only Xbox 360 GDFX/XISO reader."""

    def __init__(self, path: pathlib.Path):
        self.path = path
        self.fp = path.open("rb")
        self.base_offset = self._find_partition_offset()
        self.root_sector, self.root_size = self._read_root()

    def close(self) -> None:
        self.fp.close()

    def __enter__(self) -> "XisoReader":
        return self

    def __exit__(self, *_exc) -> None:
        self.close()

    def _find_partition_offset(self) -> int:
        for base in (0x0, 0x0FD90000, 0x02080000, 0x18300000):
            self.fp.seek(base + 32 * XISO_SECTOR)
            if self.fp.read(20) == XISO_MAGIC:
                return base
        raise ValueError(f"not a recognized XISO/GDFX image: {self.path}")

    def _read_root(self) -> Tuple[int, int]:
        self.fp.seek(self.base_offset + 32 * XISO_SECTOR + 20)
        root_sector, root_size = struct.unpack("<II", self.fp.read(8))
        return root_sector, root_size

    def read_range(self, sector: int, size: int) -> bytes:
        self.fp.seek(self.base_offset + sector * XISO_SECTOR)
        return self.fp.read(size)

    def walk(self) -> Iterator[Tuple[str, int, int]]:
        """Yields (normalized_path, sector, size) for every file in the ISO."""
        stack = [("", self.root_sector, self.root_size)]
        while stack:
            prefix, sector, size = stack.pop()
            if size == 0:
                continue
            buf = self.read_range(sector, size)
            node_stack = [0]
            visited = set()
            while node_stack:
                off = node_stack.pop()
                if off in visited or off * 4 + 14 > len(buf):
                    continue
                visited.add(off)
                b = off * 4
                left, right, f_sector, f_size, attrs, name_len = struct.unpack_from("<HHIIBB", buf, b)
                if left:
                    node_stack.append(left)
                if right:
                    node_stack.append(right)
                name = buf[b + 14 : b + 14 + name_len].decode("latin-1", errors="replace")
                rel = f"{prefix}/{name}" if prefix else name
                if attrs & 0x10:
                    stack.append((rel, f_sector, f_size))
                else:
                    yield rel, f_sector, f_size


def inspect_zip_central_dir(raw: bytes) -> Tuple[int, int, int, collections.Counter, collections.Counter]:
    """Reads ZIP central directory metadata without decompressing payloads."""
    methods: collections.Counter = collections.Counter()
    inner_exts: collections.Counter = collections.Counter()
    cbytes = 0
    ubytes = 0
    count = 0
    try:
        with zipfile.ZipFile(io.BytesIO(raw)) as zf:
            for info in zf.infolist():
                if info.is_dir():
                    continue
                count += 1
                methods[info.compress_type] += 1
                cbytes += info.compress_size
                ubytes += info.file_size
                ext = pathlib.PurePosixPath(info.filename).suffix.lower() or "(none)"
                inner_exts[ext] += 1
    except Exception:
        return 0, 0, 0, methods, inner_exts
    return count, cbytes, ubytes, methods, inner_exts


def census_source(src: pathlib.Path, scan_zips: bool = True, max_zip_mb: int = 256) -> dict:
    ext_counts: collections.Counter = collections.Counter()
    ext_bytes: collections.Counter = collections.Counter()
    zip_methods: collections.Counter = collections.Counter()
    zip_inner_exts: collections.Counter = collections.Counter()
    total_files = 0
    total_bytes = 0
    zip_count = 0
    zip_members = 0
    zip_cbytes = 0
    zip_ubytes = 0
    stfs_packages = 0
    max_zip_bytes = max_zip_mb * 1024 * 1024

    if src.is_dir():
        kind = "directory"
        for root, _dirs, files in os.walk(src):
            for fn in files:
                p = pathlib.Path(root) / fn
                sz = p.stat().st_size
                total_files += 1
                total_bytes += sz
                ext = p.suffix.lower() or "(none)"
                ext_counts[ext] += 1
                ext_bytes[ext] += sz
                if ext == "(none)" and sz >= 4:
                    with p.open("rb") as fp:
                        head = fp.read(4)
                    if head in (b"LIVE", b"PIRS", b"CON "):
                        stfs_packages += 1
                if scan_zips and ext == ".zip" and sz <= max_zip_bytes:
                    zip_count += 1
                    c, cb, ub, m, ie = inspect_zip_central_dir(p.read_bytes())
                    zip_members += c
                    zip_cbytes += cb
                    zip_ubytes += ub
                    zip_methods.update(m)
                    zip_inner_exts.update(ie)
    else:
        kind = "xiso"
        with XisoReader(src) as iso:
            for rel, sector, sz in iso.walk():
                total_files += 1
                total_bytes += sz
                ext = pathlib.PurePosixPath(rel).suffix.lower() or "(none)"
                ext_counts[ext] += 1
                ext_bytes[ext] += sz
                if ext == "(none)" and sz >= 4:
                    head = iso.read_range(sector, 4)
                    if head in (b"LIVE", b"PIRS", b"CON "):
                        stfs_packages += 1
                if scan_zips and ext == ".zip" and sz <= max_zip_bytes:
                    zip_count += 1
                    c, cb, ub, m, ie = inspect_zip_central_dir(iso.read_range(sector, sz))
                    zip_members += c
                    zip_cbytes += cb
                    zip_ubytes += ub
                    zip_methods.update(m)
                    zip_inner_exts.update(ie)

    return {
        "kind": kind,
        "total_files": total_files,
        "total_bytes": total_bytes,
        "stfs_packages": stfs_packages,
        "zip_archives_scanned": zip_count,
        "zip_members_total": zip_members,
        "zip_compressed_bytes": zip_cbytes,
        "zip_uncompressed_bytes": zip_ubytes,
        "zip_methods": {str(k): v for k, v in sorted(zip_methods.items())},
        "extensions": [
            {"ext": ext, "files": ext_counts[ext], "bytes": ext_bytes[ext]}
            for ext, _ in ext_bytes.most_common(40)
        ],
        "zip_inner_extensions": [
            {"ext": ext, "members": cnt} for ext, cnt in zip_inner_exts.most_common(40)
        ],
    }


def format_markdown(label: str, report: dict) -> str:
    lines = [
        f"## Disc Census: {label} ({report['kind']})",
        "",
        f"- **Files:** {report['total_files']:,} ({report['total_bytes'] / (1024**2):.1f} MiB)",
        f"- **ZIP archives scanned:** {report['zip_archives_scanned']:,} "
        f"({report['zip_members_total']:,} members, "
        f"{report['zip_compressed_bytes'] / (1024**2):.1f} MiB compressed -> "
        f"{report['zip_uncompressed_bytes'] / (1024**2):.1f} MiB uncompressed)",
        f"- **ZIP compression methods:** {report['zip_methods']}",
        f"- **STFS packages detected:** {report['stfs_packages']}",
        "",
        "| Top-level Extension | Files | Size (MiB) |",
        "| --- | ---: | ---: |",
    ]
    for row in report["extensions"][:15]:
        lines.append(f"| `{row['ext']}` | {row['files']:,} | {row['bytes'] / (1024**2):.2f} |")
    if report["zip_inner_extensions"]:
        lines += ["", "| Inner ZIP Extension | Members |", "| --- | ---: |"]
        for row in report["zip_inner_extensions"][:20]:
            lines.append(f"| `{row['ext']}` | {row['members']:,} |")
    return "\n".join(lines) + "\n"


def main() -> int:
    ap = argparse.ArgumentParser(description="Multi-title disc & archive census (RE-05)")
    ap.add_argument("source", type=pathlib.Path, help="Extracted folder or Xbox 360 XISO/XGD3 ISO")
    ap.add_argument("--label", default="", help="Human-readable label for Markdown output")
    ap.add_argument("--no-zips", action="store_true", help="Skip ZIP central directory scanning")
    ap.add_argument("--max-zip-mb", type=int, default=512, help="Max ZIP archive size in MiB to scan")
    ap.add_argument("--json", dest="json_out", type=pathlib.Path, help="Optional JSON output path")
    ap.add_argument("--md", dest="md_out", type=pathlib.Path, help="Optional Markdown output path")
    args = ap.parse_args()

    report = census_source(args.source, scan_zips=not args.no_zips, max_zip_mb=args.max_zip_mb)
    label = args.label or args.source.name
    if args.json_out:
        args.json_out.parent.mkdir(parents=True, exist_ok=True)
        args.json_out.write_text(json.dumps(report, indent=2), encoding="utf-8")
    md = format_markdown(label, report)
    if args.md_out:
        args.md_out.parent.mkdir(parents=True, exist_ok=True)
        args.md_out.write_text(md, encoding="utf-8")
    else:
        print(md)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
