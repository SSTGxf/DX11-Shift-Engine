#!/usr/bin/env python3
"""Diff-only and new-file clang-format checker for shift-engine.

Enforces:
  - 100% strict whole-file formatting on newly added C/C++/Obj-C++ files (`--files`, or status A in `--staged`/`--diff`).
  - Diff-hunk formatting (`--lines=A:B`) on modified lines of existing files in `--staged` and `--diff <ref>` modes.

Auto-discovers clang-format across PATH, C:\\Program Files\\LLVM\\bin, Visual Studio LLVM toolsets, and Homebrew.
"""
from __future__ import annotations

import argparse
import glob
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CPP_EXTS = {".c", ".cc", ".cpp", ".cxx", ".h", ".hh", ".hpp", ".inl", ".mm"}
SCAN_ROOTS = ("apps/", "games/", "libs/", "tests/")
HUNK_RE = re.compile(r"^@@ -\d+(?:,\d+)? \+(\d+)(?:,(\d+))? @@")


def find_clang_format() -> str | None:
    env_override = os.environ.get("SHIFT_CLANG_FORMAT")
    if env_override and Path(env_override).is_file():
        return env_override

    on_path = shutil.which("clang-format")
    if on_path:
        return on_path

    candidates: list[str] = [
        r"C:\Program Files\LLVM\bin\clang-format.exe",
        r"C:\Program Files (x86)\LLVM\bin\clang-format.exe",
        "/opt/homebrew/bin/clang-format",
        "/usr/local/bin/clang-format",
        "/usr/bin/clang-format",
    ]
    for pattern in (
        r"C:\Program Files\Microsoft Visual Studio\*\*\VC\Tools\Llvm\x64\bin\clang-format.exe",
        r"C:\Program Files\Microsoft Visual Studio\*\*\VC\Tools\Llvm\bin\clang-format.exe",
    ):
        candidates.extend(sorted(glob.glob(pattern), reverse=True))

    for cand in candidates:
        if Path(cand).is_file():
            return cand
    return None


def is_cpp_file(rel_path: str) -> bool:
    if not rel_path.startswith(SCAN_ROOTS):
        return False
    return Path(rel_path).suffix.lower() in CPP_EXTS


def is_generated_file(path: Path) -> bool:
    try:
        with path.open("r", encoding="utf-8", errors="replace") as f:
            head = "".join(f.readline() for _ in range(5))
    except OSError:
        return False
    return "// Auto-generated" in head


def parse_diff_line_ranges(diff_text: str) -> list[tuple[int, int]]:
    """Parse unified -U0 diff output into inclusive 1-based (start, end) added/modified line ranges."""
    ranges: list[tuple[int, int]] = []
    for line in diff_text.splitlines():
        m = HUNK_RE.match(line)
        if not m:
            continue
        start = int(m.group(1))
        count = 1 if m.group(2) is None else int(m.group(2))
        if count <= 0:
            continue  # Pure deletion hunk; no new/modified lines to check.
        end = start + count - 1
        ranges.append((start, end))
    return ranges


def run_clang_format(
    binary: str,
    file_path: Path,
    line_ranges: list[tuple[int, int]] | None = None,
    *,
    fix: bool = False,
) -> tuple[bool, str]:
    cmd = [binary, "--style=file"]
    if line_ranges:
        for start, end in line_ranges:
            cmd.append(f"--lines={start}:{end}")
    if fix:
        cmd.append("-i")
    else:
        cmd.extend(["--dry-run", "--Werror"])
    cmd.append(str(file_path))

    proc = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True)
    output = (proc.stderr or "") + (proc.stdout or "")
    return proc.returncode == 0, output.strip()


def git_changed_entries(staged: bool, diff_ref: str | None) -> list[tuple[str, str]]:
    """Return list of (status_code, rel_path) for added/copied/modified/renamed files."""
    if staged:
        cmd = ["git", "diff", "--cached", "--name-status", "--diff-filter=ACMR", "-z"]
    else:
        assert diff_ref is not None
        cmd = ["git", "diff", diff_ref, "--name-status", "--diff-filter=ACMR", "-z"]

    proc = subprocess.run(cmd, cwd=ROOT, capture_output=True, check=True)
    parts = [p for p in proc.stdout.decode("utf-8", errors="replace").split("\0") if p]
    entries: list[tuple[str, str]] = []
    i = 0
    while i < len(parts):
        status = parts[i]
        i += 1
        if status.startswith(("R", "C")):
            # Rename/Copy has old_path then new_path
            if i + 1 < len(parts):
                entries.append((status[0], parts[i + 1]))
            i += 2
        else:
            if i < len(parts):
                entries.append((status[0], parts[i]))
            i += 1
    return entries


def git_file_diff(rel_path: str, staged: bool, diff_ref: str | None) -> str:
    if staged:
        cmd = ["git", "diff", "--cached", "-U0", "--", rel_path]
    else:
        assert diff_ref is not None
        cmd = ["git", "diff", diff_ref, "-U0", "--", rel_path]
    proc = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True, encoding="utf-8", errors="replace", check=True)
    return proc.stdout


def cmd_check_diff(binary: str, *, staged: bool, diff_ref: str | None, fix: bool) -> int:
    entries = git_changed_entries(staged=staged, diff_ref=diff_ref)
    checked = 0
    failed = 0

    for status, rel in entries:
        if not is_cpp_file(rel):
            continue
        full = ROOT / rel
        if not full.is_file() or is_generated_file(full):
            continue

        if status == "A":
            ranges = None  # Strict whole-file formatting on newly added files.
        else:
            diff_text = git_file_diff(rel, staged=staged, diff_ref=diff_ref)
            ranges = parse_diff_line_ranges(diff_text)
            if not ranges:
                continue

        checked += 1
        ok, out = run_clang_format(binary, full, ranges, fix=fix)
        if not ok:
            failed += 1
            mode = "new file" if ranges is None else f"lines {','.join(f'{a}:{b}' for a, b in ranges)}"
            print(f"clang-format violation ({mode}): {rel}", file=sys.stderr)
            if out:
                print(out, file=sys.stderr)

    if failed:
        print(
            f"clang-format: {failed} of {checked} file(s) need formatting. "
            f"Run with `--fix` or format touched lines with clang-format.",
            file=sys.stderr,
        )
        return 1

    if checked:
        print(f"clang-format: OK ({checked} file(s) checked).")
    return 0


def cmd_check_files(binary: str, paths: list[str], *, fix: bool) -> int:
    checked = 0
    failed = 0
    for raw in paths:
        p = Path(raw)
        if not p.is_absolute():
            p = (ROOT / p).resolve()
        if not p.is_file() or p.suffix.lower() not in CPP_EXTS or is_generated_file(p):
            continue
        checked += 1
        ok, out = run_clang_format(binary, p, None, fix=fix)
        if not ok:
            failed += 1
            print(f"clang-format violation: {raw}", file=sys.stderr)
            if out:
                print(out, file=sys.stderr)
    if failed:
        print(f"clang-format: {failed} of {checked} file(s) failed.", file=sys.stderr)
        return 1
    print(f"clang-format: OK ({checked} file(s) checked).")
    return 0


def cmd_self_test() -> int:
    failures: list[str] = []

    sample_diff = (
        "diff --git a/apps/a.cpp b/apps/a.cpp\n"
        "@@ -10,0 +11,3 @@ void f() {\n"
        "+  int a = 1;\n"
        "+  int b = 2;\n"
        "+  int c = 3;\n"
        "@@ -20,2 +23,0 @@ void g() {\n"
        "-  old1();\n"
        "-  old2();\n"
        "@@ -30 +31 @@ void h() {\n"
        "-  x();\n"
        "+  y();\n"
    )
    ranges = parse_diff_line_ranges(sample_diff)
    if ranges != [(11, 13), (31, 31)]:
        failures.append(f"parse_diff_line_ranges: got {ranges!r}, expected [(11, 13), (31, 31)]")

    binary = find_clang_format()
    if binary is None:
        failures.append("find_clang_format: clang-format binary not found on this machine")
    else:
        with tempfile.TemporaryDirectory() as td:
            tmp = Path(td)
            # Copy repo .clang-format so --style=file picks it up deterministically.
            shutil.copy2(ROOT / ".clang-format", tmp / ".clang-format")
            bad_file = tmp / "sample.cpp"
            bad_file.write_text("int   foo( int a,int b ){return a+b;}\n", encoding="utf-8")
            ok_bad, _ = run_clang_format(binary, bad_file)
            if ok_bad:
                failures.append("clang-format failed to reject badly formatted sample.cpp")

            good_file = tmp / "good.cpp"
            good_file.write_text("int foo(int a, int b) {\n  return a + b;\n}\n", encoding="utf-8")
            ok_good, out_good = run_clang_format(binary, good_file)
            if not ok_good:
                failures.append(f"clang-format rejected cleanly formatted good.cpp: {out_good}")

    if failures:
        for f in failures:
            print(f"FAIL: {f}", file=sys.stderr)
        return 1
    print(f"clang-format self-test: all checks passed (binary: {binary}).")
    return 0


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Shift Engine diff-only & new-file clang-format gate.")
    parser.add_argument("--staged", action="store_true", help="Check staged C++ files.")
    parser.add_argument("--diff", metavar="GIT_REF", help="Check C++ files changed relative to GIT_REF.")
    parser.add_argument("--files", nargs="+", help="Check full-file formatting on specific paths.")
    parser.add_argument("--fix", action="store_true", help="Format in-place instead of dry-run check.")
    parser.add_argument("--self-test", action="store_true", help="Run internal synthetic unit tests.")
    args = parser.parse_args(argv)

    if args.self_test:
        return cmd_self_test()

    binary = find_clang_format()
    if binary is None:
        print(
            "ERROR: clang-format not found in PATH, C:\\Program Files\\LLVM\\bin, Visual Studio LLVM, or Homebrew.",
            file=sys.stderr,
        )
        return 1

    if args.staged:
        return cmd_check_diff(binary, staged=True, diff_ref=None, fix=args.fix)
    if args.diff:
        return cmd_check_diff(binary, staged=False, diff_ref=args.diff, fix=args.fix)
    if args.files:
        return cmd_check_files(binary, args.files, fix=args.fix)

    parser.print_help()
    return 2


if __name__ == "__main__":
    sys.exit(main())
