#!/usr/bin/env python3
"""Batch-export decompiled C++, symbol tables, RTTI vtables, call graph,
ASCII/UTF-16 string xrefs, and cross-build Base->TU4 address maps from local
Ghidra projects into `.local/truth/<game>/code/<base|tu4>/` (SPVA-07 / SPVA-12).

Usage:
  python tools/parity/export-decomp.py --game fh1 --program base --mode named
  python tools/parity/export-decomp.py --game fh1 --program tu4 --mode all
  python tools/parity/export-decomp.py --game fh1 --program both --mode named
  python tools/parity/export-decomp.py --game fh1 --program base --mode filter --filter CCarDynamics
"""
from __future__ import annotations

import argparse
import json
import os
import re
import subprocess
import sys
import tomllib
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[2]
GAMES_TOML = ROOT / "parity" / "games.toml"
SCRIPT_DIR = Path(__file__).resolve().parent / "ghidra"

# Matches inline base -> v4 hex address mappings in fh1-offsets-v4.toml comments:
#   "829423B0 -> 829F5278", "sub_82D1D880 -> sub_82DDF7E0",
#   "base 82803350 -> v4 828B7888", "base 824878D0 = v4 824B75E8"
_RE_OFFSET_ADDR_PAIR = re.compile(
    r"(?:base\s+)?(?:sub_|0x)?([0-9A-Fa-f]{8})\s*(?:->|=)\s*(?:v4\s+)?(?:sub_|0x)?([0-9A-Fa-f]{8})"
)


def expand_path(raw: str) -> Path:
    p = Path(os.path.expandvars(raw)).expanduser()
    return p if p.is_absolute() else (ROOT / p)


def find_one(base: Path, pattern: str) -> Path | None:
    found = sorted(base.glob(pattern))
    return found[-1] if found else None


def short_path(path: Path) -> str:
    resolved = path.resolve()
    if not any(part.startswith(".") for part in resolved.parts) or os.name != "nt":
        return str(resolved)
    import ctypes

    buf = ctypes.create_unicode_buffer(32768)
    if ctypes.windll.kernel32.GetShortPathNameW(str(resolved), buf, len(buf)):
        return buf.value
    return str(resolved)


def _norm_hex32(val: str) -> str:
    s = val.strip().lower()
    if s.startswith("0x"):
        s = s[2:]
    return f"0x{int(s, 16):08x}"


def generate_base_to_tu4_map(cfg: dict[str, Any], code_root: Path) -> Path | None:
    """Build `.local/truth/<game>/code/addr_map_base_to_tu4.json` from
    `fh1-offsets-v4.toml`, `fh1-symbols.toml`, and (when present) `function-map.json`."""
    v4_offsets_raw = cfg.get("ghidra_base_to_tu_map", "")
    func_map_raw = cfg.get("ghidra_base_to_tu_func_map", "")
    v4_offsets_path = expand_path(v4_offsets_raw) if v4_offsets_raw else None
    func_map_path = expand_path(func_map_raw) if func_map_raw else None

    if (not v4_offsets_path or not v4_offsets_path.is_file()) and (
        not func_map_path or not func_map_path.is_file()
    ):
        return None

    sources: list[str] = []
    offsets_out: dict[str, dict[str, Any]] = {}
    changed_offsets: dict[str, dict[str, Any]] = {}
    comment_sites: list[dict[str, str]] = []
    base_to_tu4: dict[str, str] = {}

    # 1. Load optional sibling fh1-symbols.toml to compute base vs v4 offset deltas.
    base_offsets: dict[str, int] = {}
    if v4_offsets_path and v4_offsets_path.is_file():
        sib_symbols = v4_offsets_path.with_name("fh1-symbols.toml")
        if sib_symbols.is_file():
            try:
                sym_doc = tomllib.loads(sib_symbols.read_text(encoding="utf-8"))
                base_offsets = {
                    k: int(v) for k, v in sym_doc.get("offsets", {}).items()
                }
                sources.append(str(sib_symbols))
            except Exception as exc:
                print(f"[export-decomp] warning: failed parsing {sib_symbols}: {exc}", file=sys.stderr)

        # 2. Parse fh1-offsets-v4.toml values + inline comment base->v4 address pairs.
        raw_text = v4_offsets_path.read_text(encoding="utf-8")
        v4_doc = tomllib.loads(raw_text)
        sources.append(str(v4_offsets_path))

        line_comments: dict[str, str] = {}
        for line in raw_text.splitlines():
            stripped = line.strip()
            if not stripped or stripped.startswith("#") or "#" not in stripped:
                continue
            lhs, comment = stripped.split("#", 1)
            m_key = re.match(r'^"([^"]+)"\s*=', lhs.strip())
            if m_key:
                key = m_key.group(1)
                note = comment.strip()
                line_comments[key] = note
                for m_pair in _RE_OFFSET_ADDR_PAIR.finditer(note):
                    b_hex = _norm_hex32(m_pair.group(1))
                    v_hex = _norm_hex32(m_pair.group(2))
                    base_to_tu4[b_hex] = v_hex
                    comment_sites.append({
                        "offset_key": key,
                        "base": b_hex,
                        "tu4": v_hex,
                        "note": note,
                    })

        for key, v4_val in sorted(v4_doc.get("offsets", {}).items()):
            v4_int = int(v4_val)
            b_int = base_offsets.get(key)
            changed = (b_int is not None) and (b_int != v4_int)
            entry: dict[str, Any] = {
                "base": b_int,
                "tu4": v4_int,
                "changed": changed,
                "note": line_comments.get(key, ""),
            }
            offsets_out[key] = entry
            if changed:
                changed_offsets[key] = {
                    "base": b_int,
                    "tu4": v4_int,
                    "delta": v4_int - b_int,
                }

    # 3. Merge full function-map.json and optional sibling hook-map.json.
    func_map_count = 0
    if func_map_path and func_map_path.is_file():
        try:
            fmap = json.loads(func_map_path.read_text(encoding="utf-8"))
            if isinstance(fmap, dict):
                for b_addr, v_addr in fmap.items():
                    base_to_tu4[_norm_hex32(b_addr)] = _norm_hex32(v_addr)
                    func_map_count += 1
                sources.append(str(func_map_path))
        except Exception as exc:
            print(f"[export-decomp] warning: failed parsing {func_map_path}: {exc}", file=sys.stderr)

        hook_map_path = func_map_path.with_name("hook-map.json")
        if hook_map_path.is_file():
            try:
                hmap = json.loads(hook_map_path.read_text(encoding="utf-8"))
                if isinstance(hmap, dict):
                    for b_addr, v_addr in hmap.items():
                        base_to_tu4[_norm_hex32(b_addr)] = _norm_hex32(v_addr)
                    sources.append(str(hook_map_path))
            except Exception as exc:
                print(f"[export-decomp] warning: failed parsing {hook_map_path}: {exc}", file=sys.stderr)

    # Build reverse map (tu4 -> base).
    tu4_to_base = {v: k for k, v in base_to_tu4.items()}

    payload = {
        "sources": sources,
        "offset_count": len(offsets_out),
        "changed_offset_count": len(changed_offsets),
        "changed_offsets": changed_offsets,
        "offsets": offsets_out,
        "comment_verified_sites_count": len(comment_sites),
        "comment_verified_sites": comment_sites,
        "function_map_count": func_map_count,
        "total_addr_mappings": len(base_to_tu4),
        "base_to_tu4": dict(sorted(base_to_tu4.items())),
        "tu4_to_base": dict(sorted(tu4_to_base.items())),
    }

    out_path = code_root / "addr_map_base_to_tu4.json"
    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")
    print(
        f"[export-decomp] wrote {out_path} "
        f"({len(base_to_tu4)} addr mappings, {len(offsets_out)} offsets, "
        f"{len(changed_offsets)} changed offsets)"
    )
    return out_path


def resolve_classes_json(cfg: dict[str, Any], target_prog: str, override: str) -> Path | None:
    if override:
        p = expand_path(override)
        return p if p.is_file() else None
    if target_prog == "base":
        raw = cfg.get("ghidra_classes_json", "")
        if raw:
            p = expand_path(raw)
            if p.is_file():
                return p
        oracle_repo = cfg.get("oracle_repo", "")
        if oracle_repo:
            cand = expand_path(oracle_repo) / ".local" / "generated" / "default" / "classes.json"
            if cand.is_file():
                return cand
    elif target_prog == "tu4":
        raw = cfg.get("ghidra_tu_classes_json", "")
        if raw:
            p = expand_path(raw)
            if p.is_file():
                return p
        oracle_repo = cfg.get("oracle_repo", "")
        if oracle_repo:
            for sub in ("generated-v4", "generated-tu4", "generated-v4-probe"):
                cand = expand_path(oracle_repo) / ".local" / sub / "default" / "classes.json"
                if cand.is_file():
                    return cand
    return None


def resolve_program_spec(cfg: dict[str, Any], target_prog: str) -> tuple[Path, str, str]:
    if target_prog == "base":
        proj_dir = expand_path(cfg["ghidra_project_dir"])
        proj_name = cfg["ghidra_project_name"]
        program = cfg["ghidra_program"]
        return proj_dir, proj_name, program
    if target_prog == "tu4":
        if "ghidra_tu_project_dir" not in cfg or "ghidra_tu_project_name" not in cfg:
            sys.exit(
                "TU4 Ghidra project keys (`ghidra_tu_project_dir`, `ghidra_tu_project_name`, "
                "`ghidra_tu_program`) are not configured for this game in parity/games.toml."
            )
        proj_dir = expand_path(cfg["ghidra_tu_project_dir"])
        proj_name = cfg["ghidra_tu_project_name"]
        program = cfg.get("ghidra_tu_program", "default_tu4.xex")
        return proj_dir, proj_name, program
    sys.exit(f"Unsupported program target: {target_prog}")


def run_export_one(
    *,
    game: str,
    cfg: dict[str, Any],
    target_prog: str,
    mode: str,
    filter_str: str,
    classes_override: str,
    run_fix_xenon: bool,
    save_fixes: bool,
    ghidra_dir: Path,
    jdk_dir: Path,
    code_root: Path,
) -> int:
    proj_dir, proj_name, program = resolve_program_spec(cfg, target_prog)
    gpr_path = proj_dir / f"{proj_name}.gpr"
    if not gpr_path.is_file():
        hint = ""
        if target_prog == "tu4":
            tu_bin = cfg.get("ghidra_tu_binary", "")
            if tu_bin and expand_path(tu_bin).is_file():
                hint = (
                    f"\n  Local decoded TU4 image found at: {tu_bin}\n"
                    f"  Import it into {gpr_path} (program '{program}') before running --program tu4."
                )
        print(f"[export-decomp] Ghidra project not found: {gpr_path}{hint}", file=sys.stderr)
        return 2

    out_dir = code_root / target_prog
    out_dir.mkdir(parents=True, exist_ok=True)

    classes_json = resolve_classes_json(cfg, target_prog, classes_override)

    headless = ghidra_dir / "support" / ("analyzeHeadless.bat" if os.name == "nt" else "analyzeHeadless")
    env = os.environ.copy()
    env["JAVA_HOME"] = str(jdk_dir)
    env["PATH"] = str(jdk_dir / "bin") + os.pathsep + env.get("PATH", "")

    cmd = [
        str(headless),
        short_path(proj_dir),
        proj_name,
        "-process",
        program,
        "-noanalysis",
    ]
    if not save_fixes:
        cmd.append("-readOnly")
    cmd.extend(["-scriptPath", short_path(SCRIPT_DIR)])
    if run_fix_xenon:
        cmd.extend(["-preScript", "UpgradeToXenon.java"])
        cmd.extend(["-preScript", "FixXenonProgram.java"])

    # ExportDecomp.java args: <outDir> <mode> [filter|-] [classesJsonPath]
    filter_arg = filter_str if filter_str else "-"
    cmd.extend([
        "-postScript",
        "ExportDecomp.java",
        short_path(out_dir),
        mode,
        filter_arg,
    ])
    if classes_json is not None:
        cmd.append(short_path(classes_json))

    print(
        f"[export-decomp] running Ghidra headless "
        f"(game={game}, program={target_prog}:{program}, mode={mode}, "
        f"fix_xenon={run_fix_xenon}, read_only={not save_fixes}, "
        f"classes={'yes' if classes_json else 'no'})..."
    )
    res = subprocess.run(cmd, env=env, stdin=subprocess.DEVNULL)
    return res.returncode


def main() -> None:
    parser = argparse.ArgumentParser(
        description="Batch-export Ghidra decompilation into .local/truth/<game>/code/<base|tu4>/"
    )
    parser.add_argument("--game", default="fh1")
    parser.add_argument(
        "--program",
        choices=["base", "tu4", "both"],
        default="base",
        help="Which executable build to export (default: base)",
    )
    parser.add_argument("--mode", choices=["index", "named", "filter", "all"], default="named")
    parser.add_argument("--filter", default="", help="Substring, hex address, or class name when --mode filter")
    parser.add_argument("--classes-json", default="", help="Optional override path to RTTI classes.json")
    parser.add_argument(
        "--no-fix-xenon",
        action="store_true",
        help="Skip FixXenonProgram.java pre-script (.rdata read-only + millicode fixups)",
    )
    parser.add_argument(
        "--save-fixes",
        action="store_true",
        help="Persist FixXenonProgram.java changes to the .gpr project (omits -readOnly)",
    )
    args = parser.parse_args()

    reg = tomllib.loads(GAMES_TOML.read_text(encoding="utf-8"))
    if args.game not in reg["games"]:
        sys.exit(f"Unknown game '{args.game}' in {GAMES_TOML}")
    cfg = reg["games"][args.game]

    tools_dir = expand_path(cfg["ghidra_tools_dir"])
    ghidra_dir = find_one(tools_dir, "ghidra_*")
    jdk_dir = find_one(tools_dir, "jdk-*")
    if not ghidra_dir or not jdk_dir:
        sys.exit(f"Missing Ghidra or JDK under {tools_dir}")

    code_root = ROOT / ".local" / "truth" / args.game / "code"
    code_root.mkdir(parents=True, exist_ok=True)

    # Always generate/refresh cross-build Base->TU4 address map when configured.
    generate_base_to_tu4_map(cfg, code_root)

    targets = ["base", "tu4"] if args.program == "both" else [args.program]
    rc = 0
    for target_prog in targets:
        prog_rc = run_export_one(
            game=args.game,
            cfg=cfg,
            target_prog=target_prog,
            mode=args.mode,
            filter_str=args.filter,
            classes_override=args.classes_json,
            run_fix_xenon=not args.no_fix_xenon,
            save_fixes=args.save_fixes,
            ghidra_dir=ghidra_dir,
            jdk_dir=jdk_dir,
            code_root=code_root,
        )
        if prog_rc != 0:
            rc = prog_rc
    sys.exit(rc)


if __name__ == "__main__":
    main()
