#!/usr/bin/env python3
"""Refuse generated translation code or guest function symbols in engine sources.

Shift Engine code under libs/, apps/, and tests/ is independently written
(not transcribed from decompiler output or generated recompilation code).
Technical RE documentation under docs/ and offline RE workbench tools under
tools/re/ are exempt from this check; shipped release packages remain gated by
tools/check-binary-content.py.

    python tools/check-provenance.py
"""
from __future__ import annotations

import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
ENGINE_ROOTS = ("libs/", "apps/", "tests/")
SOURCES = {".c", ".cc", ".cpp", ".cxx", ".h", ".hh", ".hpp", ".inl", ".glsl", ".comp", ".vert", ".frag", ".wgsl", ".cmake"}
PATTERNS = [
    (re.compile(r"\bsub_8[23][0-9A-Fa-f]{6}\b"), "a guest function name"),
    (re.compile(r"\bctx\.(?:r|f|v|cr|lr|ctr)\d*\b"), "generated-code register access"),
    (re.compile(r"\bREX_(?:LOAD|STORE)_|\b__imp__sub_|\bPPC_FUNC|\bDEFINE_REX_FUNC"), "generated-code macro"),
]
SELF = Path(__file__).resolve()


def tracked() -> list[Path]:
    out = subprocess.run(["git", "ls-files", "-z"], cwd=ROOT, capture_output=True, check=True).stdout
    return [ROOT / p for p in out.decode().split("\0") if p]


def main() -> int:
    problems = []
    for path in tracked():
        rel = path.relative_to(ROOT).as_posix()
        if not rel.startswith(ENGINE_ROOTS):
            continue
        if path.suffix.lower() not in SOURCES or path.resolve() == SELF or not path.is_file():
            continue
        text = path.read_text(encoding="utf-8", errors="replace")
        for line_no, line in enumerate(text.splitlines(), 1):
            for pattern, what in PATTERNS:
                match = pattern.search(line)
                if match:
                    problems.append(f"{rel}:{line_no}: {what} `{match.group(0)}`")
    for problem in problems:
        print(problem, file=sys.stderr)
    if not problems:
        print("provenance: no guest symbols or generated-code macros in engine sources")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
