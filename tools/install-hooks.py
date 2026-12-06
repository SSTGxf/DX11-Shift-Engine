#!/usr/bin/env python3
"""Configure local git core.hooksPath to .githooks idempotently."""
from __future__ import annotations

import os
import stat
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
HOOKS_DIR = ROOT / ".githooks"


def main() -> int:
    if not (ROOT / ".git").exists():
        print("install-hooks: .git not found; skipping.", file=sys.stderr)
        return 1

    if not HOOKS_DIR.is_dir():
        print(f"install-hooks: {HOOKS_DIR} directory missing.", file=sys.stderr)
        return 1

    cur = subprocess.run(
        ["git", "config", "--get", "core.hooksPath"],
        cwd=ROOT,
        capture_output=True,
        text=True,
    )
    current_val = cur.stdout.strip() if cur.returncode == 0 else ""

    if current_val != ".githooks":
        subprocess.run(
            ["git", "config", "core.hooksPath", ".githooks"],
            cwd=ROOT,
            check=True,
        )
        print("install-hooks: set git core.hooksPath = .githooks")
    else:
        print("install-hooks: git core.hooksPath already set to .githooks")

    if os.name != "nt":
        for hook_name in ("pre-commit", "pre-push"):
            hook_path = HOOKS_DIR / hook_name
            if hook_path.is_file():
                mode = hook_path.stat().st_mode
                hook_path.chmod(mode | stat.S_IXUSR | stat.S_IXGRP | stat.S_IXOTH)

    return 0


if __name__ == "__main__":
    sys.exit(main())
