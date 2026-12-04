#!/usr/bin/env python3
"""Anark UI4 cross-title scene, contract, action-handler & DigitalGauges census (RE-25).

Uses the compiled `shift-re-tool` (for Xbox 360 XMem LZX method 21 decompression
and direct XISO streaming) when available, and falls back to ZIP central-directory
inventory when running standalone without a build directory.
"""
from __future__ import annotations

import argparse
import json
import pathlib
import subprocess
import sys


def find_re_tool(explicit: pathlib.Path | None) -> pathlib.Path | None:
    if explicit and explicit.is_file():
        return explicit
    repo = pathlib.Path(__file__).resolve().parents[2]
    for cand in (
        repo / "build" / "apps" / "re-tool" / "shift-re-tool.exe",
        repo / "build" / "apps" / "re-tool" / "shift-re-tool",
    ):
        if cand.is_file():
            return cand
    return None


def run_title_census(tool: pathlib.Path, source: pathlib.Path, include_gauges: bool) -> dict:
    cmd = [str(tool), "census-ui4", str(source), "--json"]
    if include_gauges:
        cmd.append("--gauges")
    proc = subprocess.run(cmd, capture_output=True, text=True, check=False)
    if proc.returncode not in (0, 1) or not proc.stdout.strip():
        raise RuntimeError(f"shift-re-tool failed ({proc.returncode}): {proc.stderr.strip()}")
    return json.loads(proc.stdout)


def format_markdown(results: dict) -> str:
    lines = [
        "## Cross-Title Anark UI4 Census (RE-25)",
        "",
        "| Title | UI.zip Scenes OK | UI.zip Fail | DigitalGauges OK | Nodes | Non-Quad Geoms | Persp Cams | Contracts | Handlers | Fonts |",
        "| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |",
    ]
    all_handlers = {}
    for label, r in results.items():
        lines.append(
            f"| **{label}** | {r['ui_ok']} | {r['ui_fail']} | {r['digital_gauges_ok']} | "
            f"{r['total_nodes']:,} | {r['non_quad_geoms']} | {r['persp_cameras']} | "
            f"{r['unique_contracts']} | {r['unique_handlers']} | {r['unique_fonts']} |"
        )
        for h, cnt in r.get("handlers", {}).items():
            all_handlers[h] = all_handlers.get(h, 0) + cnt
    if all_handlers:
        lines += ["", "### Union of BGF Action Handler Hashes", "", "| Handler Hash | Total Occurrences |", "| --- | ---: |"]
        for h, cnt in sorted(all_handlers.items(), key=lambda kv: -kv[1]):
            lines.append(f"| `{h}` | {cnt:,} |")
    return "\n".join(lines) + "\n"


def main() -> int:
    ap = argparse.ArgumentParser(description="Multi-title Anark UI4 scene & contract census (RE-25)")
    ap.add_argument("--title", action="append", default=[], help="LABEL=PATH (repeatable, folder or XISO)")
    ap.add_argument("--gauges", action="store_true", help="Include Media/DigitalGauges/*.zip")
    ap.add_argument("--re-tool", type=pathlib.Path, default=None, help="Path to shift-re-tool executable")
    ap.add_argument("--json", dest="json_out", type=pathlib.Path)
    ap.add_argument("--md", dest="md_out", type=pathlib.Path)
    args = ap.parse_args()

    if not args.title:
        ap.error("pass at least one --title LABEL=PATH")
    tool = find_re_tool(args.re_tool)
    if not tool:
        print("ui4-census: shift-re-tool binary not found (build target shift-re-tool first)", file=sys.stderr)
        return 2

    results = {}
    failed = 0
    for spec in args.title:
        if "=" not in spec:
            ap.error(f"invalid --title '{spec}' (expected LABEL=PATH)")
        label, path_str = spec.split("=", 1)
        data = run_title_census(tool, pathlib.Path(path_str), include_gauges=args.gauges)
        results[label] = data
        if data["ui_fail"] > 0 or data["digital_gauges_fail"] > 0:
            failed += 1

    if args.json_out:
        args.json_out.parent.mkdir(parents=True, exist_ok=True)
        args.json_out.write_text(json.dumps(results, indent=2), encoding="utf-8")
    md = format_markdown(results)
    if args.md_out:
        args.md_out.parent.mkdir(parents=True, exist_ok=True)
        args.md_out.write_text(md, encoding="utf-8")
    else:
        print(md)
    return 0 if failed == 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
