#!/usr/bin/env python3
"""Multi-title UI4 .str localization & font coverage auditor (RE-29).

Clean-room static validator for ForzaTech 360 UI string tables (.str) and
vector/bitmap font sets (.dt, .abc, .sbm) across FH1, FH2 (folder or XGD3
XISO), and FM3.

Usage:
  python tools/ui-locale-audit.py --self-test
  python tools/ui-locale-audit.py --fh1 <dir> --fh2 <iso-or-dir> --fm3 <dir> [--json out.json]
"""

from __future__ import annotations

import argparse
import io
import json
import os
import re
import struct
import sys
import zipfile
from dataclasses import dataclass, asdict
from pathlib import Path
from typing import Iterable, List, Optional, Tuple


TAG_RE = re.compile(r"\{(/??(?:colour|color|font|size)(?:=[^}]*)?)\}", re.IGNORECASE)
PLACEHOLDER_RE = re.compile(r"\{([0-9])\}")
PROMPT_RE = re.compile(r"\{(A|B|X|Y|LB|RB|LT|RT|LS|RS|START|BACK|DPAD|BTN_[A-Z0-9]+)\}", re.IGNORECASE)


@dataclass
class TitleLocaleReport:
    title: str
    str_files: int = 0
    dt_fonts: int = 0
    cjk_bitmap_fonts: int = 0
    strings_scanned: int = 0
    placeholders_found: int = 0
    prompt_tokens_found: int = 0
    unbalanced_markup_strings: int = 0
    non_ascii_strings: int = 0
    cjk_strings: int = 0
    locales_detected: List[str] = None

    def __post_init__(self) -> None:
        if self.locales_detected is None:
            self.locales_detected = []


def check_markup_balance(text: str) -> bool:
    stack: List[str] = []
    for m in TAG_RE.finditer(text):
        tok = m.group(1).lower()
        if tok.startswith("/"):
            name = tok[1:]
            if name == "color":
                name = "colour"
            if not stack or stack[-1] != name:
                return False
            stack.pop()
        else:
            name = tok.split("=", 1)[0]
            if name == "color":
                name = "colour"
            stack.append(name)
    return len(stack) == 0


def has_cjk(text: str) -> bool:
    for ch in text:
        cp = ord(ch)
        if (0x3000 <= cp <= 0x9FFF) or (0xAC00 <= cp <= 0xD7AF) or (0xFF00 <= cp <= 0xFFEF):
            return True
    return False


def extract_strings_from_str_blob(data: bytes) -> List[str]:
    """Extracts UTF-16LE/BE or UTF-8 string entries from a Forza .str blob."""
    if not data:
        return []
    out: List[str] = []
    # Check UTF-16LE/BE BOM or Forza .str header.
    if data[:2] == b"\xff\xfe":
        decoded = data[2:].decode("utf-16-le", errors="ignore")
        return [s for s in decoded.split("\x00") if s.strip()]
    if data[:2] == b"\xfe\xff":
        decoded = data[2:].decode("utf-16-be", errors="ignore")
        return [s for s in decoded.split("\x00") if s.strip()]

    # Try UTF-16LE scan for runs of >= 3 printable UTF-16LE code units (common in Forza .str).
    if len(data) >= 16 and data.count(b"\x00") > len(data) // 4:
        cur: List[str] = []
        for off in range(0, len(data) - 1, 2):
            cu = data[off] | (data[off + 1] << 8)
            if cu == 0:
                if len(cur) >= 3:
                    out.append("".join(cur))
                cur.clear()
            elif (0x20 <= cu <= 0x7E) or (0xA0 <= cu <= 0xD7FF) or (0xE000 <= cu <= 0xFFFD):
                cur.append(chr(cu))
            else:
                if len(cur) >= 3:
                    out.append("".join(cur))
                cur.clear()
        if len(cur) >= 3:
            out.append("".join(cur))
        if out:
            return out

    # Fallback UTF-8 line/NUL scan.
    text = data.decode("utf-8", errors="ignore")
    for part in re.split(r"[\x00\r\n]+", text):
        s = part.strip()
        if len(s) >= 2:
            out.append(s)
    return out


def audit_entries(title: str, entries: Iterable[Tuple[str, Optional[bytes]]]) -> TitleLocaleReport:
    rep = TitleLocaleReport(title=title)
    locales = set()
    locale_re = re.compile(r"(?:^|[/_.-])(en|fr|de|es|it|pt|ja|jp|ko|kr|zh|cht|chs|pl|ru|nl|sv|da|fi|nb|cs|hu|el)(?:[/_.-]|$)", re.IGNORECASE)

    for rel_path, blob in entries:
        low = rel_path.replace("\\", "/").lower()
        m = locale_re.search(low)
        if m:
            locales.add(m.group(1).lower())
        if low.endswith(".dt"):
            rep.dt_fonts += 1
        elif low.endswith(".abc") or low.endswith(".sbm"):
            rep.cjk_bitmap_fonts += 1
        elif low.endswith(".str"):
            rep.str_files += 1
            if blob is not None:
                for s in extract_strings_from_str_blob(blob):
                    rep.strings_scanned += 1
                    rep.placeholders_found += len(PLACEHOLDER_RE.findall(s))
                    rep.prompt_tokens_found += len(PROMPT_RE.findall(s))
                    if not check_markup_balance(s):
                        rep.unbalanced_markup_strings += 1
                    if any(ord(ch) > 127 for ch in s):
                        rep.non_ascii_strings += 1
                    if has_cjk(s):
                        rep.cjk_strings += 1

    rep.locales_detected = sorted(locales)
    return rep


def iter_zip_members(zf: zipfile.ZipFile, prefix: str) -> Iterable[Tuple[str, Optional[bytes]]]:
    for info in zf.infolist():
        low = info.filename.lower()
        if low.endswith((".str", ".dt", ".abc", ".sbm")):
            blob = None
            if low.endswith(".str") and info.compress_type in (zipfile.ZIP_STORED, zipfile.ZIP_DEFLATED):
                try:
                    blob = zf.read(info)
                except Exception:
                    blob = None
            yield (f"{prefix}/{info.filename}", blob)


def iter_directory_ui_assets(root: Path) -> Iterable[Tuple[str, Optional[bytes]]]:
    for dirpath, _, filenames in os.walk(root):
        for fn in filenames:
            full = Path(dirpath) / fn
            rel = str(full.relative_to(root)).replace("\\", "/")
            low = fn.lower()
            if low.endswith((".str", ".dt", ".abc", ".sbm")):
                blob = full.read_bytes() if low.endswith(".str") else None
                yield (rel, blob)
            elif low.endswith(".zip") and ("stringtables" in rel.lower() or "fonts" in rel.lower() or low == "ui.zip"):
                try:
                    with zipfile.ZipFile(full, "r") as zf:
                        yield from iter_zip_members(zf, rel)
                except Exception:
                    pass


def iter_xiso_ui_assets(iso_path: Path) -> Iterable[Tuple[str, Optional[bytes]]]:
    """Minimal read-only XISO/GDFX walker for UI.zip / .str / .dt / .abc / .sbm."""
    with open(iso_path, "rb") as f:
        f.seek(0, os.SEEK_END)
        file_size = f.tell()
        part_off = None
        for cand in (0x0FD90000, 0x02080000, 0x18300000, 0):
            if cand + 32 * 2048 + 20 <= file_size:
                f.seek(cand + 32 * 2048)
                if f.read(20) == b"MICROSOFT*XBOX*MEDIA":
                    part_off = cand
                    break
        if part_off is None:
            return
        f.seek(part_off + 32 * 2048 + 20)
        root_sec, root_sz = struct.unpack("<II", f.read(8))

        def walk_dir(sec: int, sz: int, prefix: str) -> Iterable[Tuple[str, Optional[bytes]]]:
            if sec == 0 or sz == 0:
                return
            f.seek(part_off + sec * 2048)
            buf = f.read(sz)
            stack = [0]
            visited = set()
            while stack:
                off = stack.pop()
                if off in visited or off + 14 > len(buf):
                    continue
                visited.add(off)
                left, right, fsec, fsz, attr, nlen = struct.unpack_from("<HHIIBB", buf, off)
                if left and left != 0xFFFF:
                    stack.append(left * 4)
                if right and right != 0xFFFF:
                    stack.append(right * 4)
                if off + 14 + nlen > len(buf):
                    continue
                name = buf[off + 14 : off + 14 + nlen].decode("latin1", errors="ignore")
                rel = f"{prefix}/{name}" if prefix else name
                if attr & 0x10:
                    yield from walk_dir(fsec, fsz, rel)
                else:
                    low = name.lower()
                    if low.endswith((".str", ".dt", ".abc", ".sbm")):
                        blob = None
                        if low.endswith(".str") and fsz < 16 * 1024 * 1024:
                            f.seek(part_off + fsec * 2048)
                            blob = f.read(fsz)
                        yield (rel, blob)
                    elif low.endswith(".zip") and (
                        "stringtables" in rel.lower() or "fonts" in rel.lower() or low == "ui.zip"
                    ) and fsz < 512 * 1024 * 1024:
                        f.seek(part_off + fsec * 2048)
                        zbytes = f.read(fsz)
                        try:
                            with zipfile.ZipFile(io.BytesIO(zbytes), "r") as zf:
                                yield from iter_zip_members(zf, rel)
                        except Exception:
                            pass

        yield from walk_dir(root_sec, root_sz, "")


def evaluate_strict_gate(reports: List[TitleLocaleReport]) -> Tuple[bool, List[str]]:
    """Validates strict locale & font coverage invariants across audited title reports."""
    failures: List[str] = []
    for rep in reports:
        if rep.unbalanced_markup_strings > 0:
            failures.append(
                f"{rep.title}: {rep.unbalanced_markup_strings} string(s) have unbalanced markup tags"
            )
        if rep.str_files > 0 and rep.dt_fonts == 0:
            failures.append(
                f"{rep.title}: {rep.str_files} .str file(s) found but 0 .dt vector fonts for glyph coverage"
            )
        if rep.cjk_strings > 0 and rep.cjk_bitmap_fonts == 0:
            failures.append(
                f"{rep.title}: {rep.cjk_strings} CJK string(s) found but 0 .abc/.sbm bitmap fonts for CJK coverage"
            )
    return (len(failures) == 0, failures)


def run_self_test() -> int:
    sample_en = (
        "Press {A} to start {colour=#FFAA00}Laguna Seca{/colour} Lap {0}/{1}\n"
        "Use {LT} to brake and {RT} to accelerate\n"
    ).encode("utf-8")
    sample_jp = "レース開始 {A} {colour=#00FF00}筑波サーキット{/colour}\n".encode("utf-8")
    rep = audit_entries(
        "synthetic",
        [
            ("UI/Strings/en/hud.str", sample_en),
            ("UI/Strings/ja/hud.str", sample_jp),
            ("UI/Fonts/ForzaMain.dt", None),
            ("UI/Fonts/JP_Main.abc", None),
            ("UI/Fonts/JP_Main.sbm", None),
        ],
    )
    assert rep.str_files == 2, rep
    assert rep.dt_fonts == 1, rep
    assert rep.cjk_bitmap_fonts == 2, rep
    assert rep.strings_scanned == 3, rep
    assert rep.placeholders_found == 2, rep
    assert rep.prompt_tokens_found == 4, rep
    assert rep.unbalanced_markup_strings == 0, rep
    assert rep.cjk_strings == 1, rep
    assert "en" in rep.locales_detected and "ja" in rep.locales_detected, rep

    ok, errs = evaluate_strict_gate([rep])
    assert ok and not errs, (ok, errs)

    # Strict gate catches unbalanced markup.
    bad_markup = audit_entries(
        "bad_markup",
        [
            ("UI/Strings/en/bad.str", b"{colour=#FF0000}Broken Tag\n"),
            ("UI/Fonts/ForzaMain.dt", None),
        ],
    )
    ok_bad, errs_bad = evaluate_strict_gate([bad_markup])
    assert not ok_bad and any("unbalanced" in e for e in errs_bad), (ok_bad, errs_bad)

    # Strict gate catches missing CJK bitmap fonts when CJK strings are present.
    no_cjk_font = audit_entries(
        "no_cjk_font",
        [
            ("UI/Strings/ja/hud.str", sample_jp),
            ("UI/Fonts/ForzaMain.dt", None),
        ],
    )
    ok_cjk, errs_cjk = evaluate_strict_gate([no_cjk_font])
    assert not ok_cjk and any("CJK" in e for e in errs_cjk), (ok_cjk, errs_cjk)

    # Strict gate catches missing .dt vector fonts when .str files exist.
    no_dt_font = audit_entries(
        "no_dt_font",
        [("UI/Strings/en/hud.str", sample_en)],
    )
    ok_dt, errs_dt = evaluate_strict_gate([no_dt_font])
    assert not ok_dt and any(".dt" in e for e in errs_dt), (ok_dt, errs_dt)

    print("ui-locale-audit.py: self-test passed")
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description="Multi-title ForzaTech UI4 locale & font auditor (RE-29)")
    ap.add_argument("--self-test", action="store_true", help="Run synthetic unit self-test and exit")
    ap.add_argument("--fh1", type=Path, help="FH1 extracted disc directory")
    ap.add_argument("--fh2", type=Path, help="FH2 extracted directory or XGD3 .iso")
    ap.add_argument("--fm3", type=Path, help="FM3 extracted disc directory")
    ap.add_argument("--json", type=Path, help="Optional JSON report output path")
    ap.add_argument(
        "--strict",
        action="store_true",
        help="Fail non-zero on unbalanced markup, missing font glyph coverage, or missing paths",
    )
    args = ap.parse_args()

    if args.self_test:
        return run_self_test()

    reports: List[TitleLocaleReport] = []
    missing_paths: List[str] = []
    for title, path in (("fh1", args.fh1), ("fh2", args.fh2), ("fm3", args.fm3)):
        if path is None:
            continue
        if not path.exists():
            print(f"[warn] {title}: path not found: {path}", file=sys.stderr)
            missing_paths.append(f"{title}: path not found: {path}")
            continue
        if path.is_file() and path.suffix.lower() == ".iso":
            rep = audit_entries(title, iter_xiso_ui_assets(path))
        else:
            rep = audit_entries(title, iter_directory_ui_assets(path))
        reports.append(rep)
        print(
            f"[{title}] .str={rep.str_files} .dt={rep.dt_fonts} cjk_bmp={rep.cjk_bitmap_fonts} "
            f"strings={rep.strings_scanned} placeholders={rep.placeholders_found} prompts={rep.prompt_tokens_found} "
            f"unbalanced={rep.unbalanced_markup_strings} cjk={rep.cjk_strings} locales={len(rep.locales_detected)}"
        )

    if args.json:
        args.json.parent.mkdir(parents=True, exist_ok=True)
        args.json.write_text(json.dumps([asdict(r) for r in reports], indent=2), encoding="utf-8")

    if args.strict:
        strict_ok, strict_failures = evaluate_strict_gate(reports)
        all_failures = missing_paths + strict_failures
        if not reports and not all_failures:
            all_failures.append("no title directories or ISOs were audited")
        if all_failures or not strict_ok:
            for msg in all_failures:
                print(f"[strict-fail] {msg}", file=sys.stderr)
            return 1

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
