#!/usr/bin/env python3
"""Multi-game Ghidra MCP stdio launcher backed by parity/games.toml (Dual Base + TU4).

Usage:
  python tools/parity/ghidra-mcp.py --game fh1                 # auto: tu4 if built, else base
  python tools/parity/ghidra-mcp.py --game fh1 --program base
  python tools/parity/ghidra-mcp.py --game fh1 --program tu4
  python tools/parity/ghidra-mcp.py --game fh2
"""
from __future__ import annotations

import argparse
import os
import subprocess
import sys
import tomllib
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[2]
GAMES_TOML = ROOT / "parity" / "games.toml"


def expand_path(raw: str) -> Path:
    return Path(os.path.expandvars(raw)).expanduser()


def find_one(base: Path, pattern: str) -> Path | None:
    found = sorted(base.glob(pattern))
    return found[-1] if found else None


def resolve_target(cfg: dict[str, Any], requested: str) -> tuple[str, Path, str, str]:
    tu_dir_raw = cfg.get("ghidra_tu_project_dir", "")
    tu_name = cfg.get("ghidra_tu_project_name", "")
    tu_prog = cfg.get("ghidra_tu_program", "default_tu4.xex")
    tu_dir = expand_path(tu_dir_raw) if tu_dir_raw else None
    tu_ready = bool(tu_dir and tu_name and (tu_dir / f"{tu_name}.gpr").is_file())

    base_dir = expand_path(cfg["ghidra_project_dir"])
    base_name = cfg["ghidra_project_name"]
    base_prog = cfg["ghidra_program"]

    if requested == "auto":
        if tu_ready and tu_dir is not None:
            return "tu4", tu_dir, tu_name, tu_prog
        return "base", base_dir, base_name, base_prog

    if requested == "tu4":
        if not tu_dir or not tu_name:
            sys.exit(
                "TU4 Ghidra project is not configured for this game in parity/games.toml."
            )
        if not tu_ready:
            tu_bin = cfg.get("ghidra_tu_binary", "")
            hint = f" (decoded TU4 image at {tu_bin})" if tu_bin and expand_path(tu_bin).is_file() else ""
            sys.exit(
                f"TU4 Ghidra project not found: {tu_dir / (tu_name + '.gpr')}{hint}. "
                "Use --program base to open the base executable."
            )
        return "tu4", tu_dir, tu_name, tu_prog

    return "base", base_dir, base_name, base_prog


def main() -> None:
    parser = argparse.ArgumentParser(description="Serve local Ghidra project over MCP stdio.")
    parser.add_argument("--game", default="fh1")
    parser.add_argument(
        "--program",
        choices=["auto", "base", "tu4"],
        default="auto",
        help="Target build: tu4 (default when available), base, or auto fallback (default: auto)",
    )
    parser.add_argument("--save", action="store_true")
    parser.add_argument("--transport", default="stdio")
    parser.add_argument(
        "--print-target",
        action="store_true",
        help="Print resolved project/program and exit without starting MCP server",
    )
    args = parser.parse_args()

    reg = tomllib.loads(GAMES_TOML.read_text(encoding="utf-8"))
    if args.game not in reg["games"]:
        sys.exit(f"Unknown game '{args.game}' in {GAMES_TOML}")
    cfg = reg["games"][args.game]

    selected, proj_dir, proj_name, prog_name = resolve_target(cfg, args.program)
    if args.print_target:
        print(
            f"game={args.game} selected={selected} "
            f"project={proj_dir / (proj_name + '.gpr')} program={prog_name}"
        )
        return

    if not (proj_dir / f"{proj_name}.gpr").is_file():
        sys.exit(f"Ghidra project not found: {proj_dir / (proj_name + '.gpr')}")

    tools_dir = expand_path(cfg["ghidra_tools_dir"])
    ghidra_dir = find_one(tools_dir, "ghidra_*")
    jdk_dir = find_one(tools_dir, "jdk-*")
    venv_py = tools_dir / "ghidra-mcp-venv" / ("Scripts/python.exe" if os.name == "nt" else "bin/python")
    if not ghidra_dir or not jdk_dir or not venv_py.is_file():
        sys.exit(f"Ghidra MCP environment incomplete under {tools_dir}")

    env = os.environ.copy()
    env["GHIDRA_INSTALL_DIR"] = str(ghidra_dir)
    env["JAVA_HOME"] = str(jdk_dir)
    env["PATH"] = str(jdk_dir / "bin") + os.pathsep + env.get("PATH", "")

    cmd = [
        str(venv_py),
        "-m",
        "ghidra_mcp",
        "--project-path",
        str(proj_dir),
        "--project-name",
        proj_name,
        "--program-name",
        prog_name,
        "--transport",
        args.transport,
    ]
    if not args.save:
        cmd.append("--read-only")

    sys.exit(subprocess.call(cmd, env=env))


if __name__ == "__main__":
    main()
