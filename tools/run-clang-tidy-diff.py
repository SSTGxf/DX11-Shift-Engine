#!/usr/bin/env python3
"""Parallel clang-tidy diff runner for shift-engine.

Runs clang-tidy only over C++ translation units touched relative to `--base` (or passed via `--files`),
using CMake's `compile_commands.json` inside `--build-dir`.
"""
from __future__ import annotations

import argparse
import concurrent.futures
import glob
import json
import os
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TU_EXTS = {".cc", ".cpp", ".cxx", ".mm"}
SCAN_ROOTS = ("apps/", "games/", "libs/", "tests/")


def find_clang_tidy() -> str | None:
    env_override = os.environ.get("SHIFT_CLANG_TIDY")
    if env_override and Path(env_override).is_file():
        return env_override

    on_path = shutil.which("clang-tidy")
    if on_path:
        return on_path

    candidates: list[str] = [
        r"C:\Program Files\LLVM\bin\clang-tidy.exe",
        r"C:\Program Files (x86)\LLVM\bin\clang-tidy.exe",
        "/opt/homebrew/bin/clang-tidy",
        "/usr/local/bin/clang-tidy",
        "/usr/bin/clang-tidy",
    ]
    for pattern in (
        r"C:\Program Files\Microsoft Visual Studio\*\*\VC\Tools\Llvm\x64\bin\clang-tidy.exe",
        r"C:\Program Files\Microsoft Visual Studio\*\*\VC\Tools\Llvm\bin\clang-tidy.exe",
    ):
        candidates.extend(sorted(glob.glob(pattern), reverse=True))

    for cand in candidates:
        if Path(cand).is_file():
            return cand
    return None


def norm_key(path: Path) -> str:
    return os.path.normcase(str(path.resolve()))


def load_compile_db_files(build_dir: Path) -> dict[str, Path]:
    db_path = build_dir / "compile_commands.json"
    if not db_path.is_file():
        raise FileNotFoundError(f"compile_commands.json not found in {build_dir}")
    entries = json.loads(db_path.read_text(encoding="utf-8"))
    mapping: dict[str, Path] = {}
    for entry in entries:
        raw_file = entry.get("file")
        raw_dir = entry.get("directory")
        if not raw_file:
            continue
        p = Path(raw_file)
        if not p.is_absolute() and raw_dir:
            p = Path(raw_dir) / p
        mapping[norm_key(p)] = p.resolve()
    return mapping


def git_touched_tus(base_ref: str) -> list[Path]:
    # Try merge-base diff `<base>...HEAD` first, fall back to direct `git diff <base>`.
    proc = subprocess.run(
        ["git", "diff", "--name-only", "--diff-filter=ACMR", f"{base_ref}...HEAD"],
        cwd=ROOT,
        capture_output=True,
        text=True,
    )
    if proc.returncode != 0:
        proc = subprocess.run(
            ["git", "diff", "--name-only", "--diff-filter=ACMR", base_ref],
            cwd=ROOT,
            capture_output=True,
            text=True,
            check=True,
        )
    # Also include uncommitted working-tree modified TUs when comparing against HEAD/local base.
    wt_proc = subprocess.run(
        ["git", "diff", "--name-only", "--diff-filter=ACMR"],
        cwd=ROOT,
        capture_output=True,
        text=True,
    )
    seen: set[str] = set()
    tus: list[Path] = []
    for raw in proc.stdout.splitlines() + (wt_proc.stdout.splitlines() if wt_proc.returncode == 0 else []):
        rel = raw.strip().replace("\\", "/")
        if not rel or rel in seen:
            continue
        seen.add(rel)
        if not rel.startswith(SCAN_ROOTS):
            continue
        p = (ROOT / rel).resolve()
        if p.is_file() and p.suffix.lower() in TU_EXTS:
            tus.append(p)
    return tus


def run_one_tu(binary: str, build_dir: Path, tu_path: Path) -> tuple[Path, int, str]:
    cmd = [
        binary,
        "-p",
        str(build_dir),
        "--quiet",
        str(tu_path),
    ]
    proc = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True)
    combined = ((proc.stdout or "") + "\n" + (proc.stderr or "")).strip()
    return tu_path, proc.returncode, combined


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Run clang-tidy in parallel on touched C++ translation units.")
    parser.add_argument("--build-dir", default="build", help="CMake build directory containing compile_commands.json.")
    parser.add_argument("--base", default="HEAD~1", help="Git ref to diff against (default: HEAD~1).")
    parser.add_argument("--files", nargs="+", help="Explicit .cpp files to analyze instead of git diff.")
    parser.add_argument(
        "-j",
        "--jobs",
        type=int,
        default=min(os.cpu_count() or 4, 8),
        help="Parallel worker count (default: min(cpu_count, 8)).",
    )
    args = parser.parse_args(argv)

    binary = find_clang_tidy()
    if binary is None:
        print(
            "ERROR: clang-tidy not found in PATH, C:\\Program Files\\LLVM\\bin, Visual Studio LLVM, or Homebrew.",
            file=sys.stderr,
        )
        return 1

    build_dir = Path(args.build_dir)
    if not build_dir.is_absolute():
        build_dir = (ROOT / build_dir).resolve()

    try:
        db_files = load_compile_db_files(build_dir)
    except FileNotFoundError as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        return 1

    if args.files:
        candidates = [
            (Path(f) if Path(f).is_absolute() else (ROOT / f)).resolve()
            for f in args.files
            if Path(f).suffix.lower() in TU_EXTS
        ]
    else:
        candidates = git_touched_tus(args.base)

    targets = [p for p in candidates if norm_key(p) in db_files]
    skipped = len(candidates) - len(targets)

    if not targets:
        print(f"clang-tidy-diff: 0 matching TUs in {build_dir.name}/compile_commands.json (skipped {skipped}).")
        return 0

    print(f"clang-tidy-diff: analyzing {len(targets)} TU(s) with {args.jobs} worker(s)...")
    failed = 0
    with concurrent.futures.ThreadPoolExecutor(max_workers=max(1, args.jobs)) as pool:
        futures = [pool.submit(run_one_tu, binary, build_dir, tu) for tu in targets]
        for fut in concurrent.futures.as_completed(futures):
            tu, rc, out = fut.result()
            rel = tu.relative_to(ROOT).as_posix() if tu.is_relative_to(ROOT) else str(tu)
            if rc != 0:
                failed += 1
                print(f"--- clang-tidy FAILED: {rel} ---", file=sys.stderr)
                if out:
                    print(out, file=sys.stderr)
            else:
                print(f"  OK: {rel}")

    if failed:
        print(f"clang-tidy-diff: {failed} of {len(targets)} TU(s) failed.", file=sys.stderr)
        return 1
    print(f"clang-tidy-diff: OK ({len(targets)} TU(s) clean, {skipped} skipped).")
    return 0


if __name__ == "__main__":
    sys.exit(main())
