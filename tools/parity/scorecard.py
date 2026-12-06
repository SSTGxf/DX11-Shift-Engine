#!/usr/bin/env python3
"""SPVA Master Parity Scorecard & Interactive HTML Visual Diff Dashboard.

Aggregates Pillars 1–6 into `parity/<game>/scorecard.json` and renders
`.local/truth/<game>/reports/latest/index.html`.

Enforces:
  - Honest Pillar 2 denominator derived from genuine Ghidra named functions +
    `horizon1-recomp/site/findings/*.toml` + `fh1-symbols.toml` (NEVER `len(code_map.toml)`)
  - Strict validation of every `[[function]]` in `code_map.toml` (valid hex
    `base_addr`/`tu_addr` AND existing `engine_file` on disk)
  - Explicit `[gates]` evaluation from `parity/games.toml` per pillar & overall,
    with `--check-gates` exiting non-zero if any measured pillar fails its gate

Usage:
  python tools/parity/scorecard.py --game fh1
  python tools/parity/scorecard.py --game fh1 --refresh-p1
  python tools/parity/scorecard.py --game fh1 --check-gates
"""
from __future__ import annotations

import argparse
import html
import json
import os
import re
import subprocess
import sys
import tomllib
from datetime import datetime, timezone
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[2]
GAMES_TOML = ROOT / "parity" / "games.toml"

_HEX_ADDR_RE = re.compile(r"^0x[0-9a-fA-F]{8}$")
_FINDING_ADDR_RE = re.compile(r"(?:sub_|0x)(82[0-9a-fA-F]{6})\b")
_AUTO_SYMBOL_PREFIXES = (
    "Function_",
    "thunk_Function_",
    "FUN_",
    "sub_",
    "__save",
    "__rest",
    "LAB_",
    "DAT_",
)


def expand_path(raw: str) -> Path:
    return Path(os.path.expandvars(raw)).expanduser()


def load_json_if(path: Path) -> dict[str, Any] | None:
    if not path.is_file():
        return None
    try:
        return json.loads(path.read_text(encoding="utf-8"))
    except Exception:
        return None


def _is_genuine_symbol_name(name: str) -> bool:
    if not name:
        return False
    return not name.startswith(_AUTO_SYMBOL_PREFIXES)


def _collect_symbol_inventory(game: str, cfg: dict[str, Any]) -> dict[str, Any]:
    """Gather genuine named/recorded retail function inventory from Ghidra + oracle repo findings."""
    code_dir = ROOT / ".local" / "truth" / game / "code"
    decomp_files: list[Path] = []
    for cand_dir in (code_dir / "decomp", code_dir / "base" / "decomp", code_dir / "tu4" / "decomp"):
        if cand_dir.is_dir():
            decomp_files.extend(cand_dir.rglob("*.c"))

    ghidra_total_funcs = 0
    ghidra_named_funcs = 0
    symbol_addrs_base: set[str] = set()
    symbol_addrs_tu4: set[str] = set()

    sym_sources = [
        ("base", code_dir / "base" / "symbols.json"),
        ("tu4", code_dir / "tu4" / "symbols.json"),
        ("legacy", code_dir / "symbols.json"),
    ]
    seen_sym_files = 0
    for tag, sp in sym_sources:
        if not sp.is_file():
            continue
        if tag == "legacy" and seen_sym_files > 0:
            # Avoid double-counting legacy symbols.json when base/tu4 split already exists.
            continue
        try:
            sj = json.loads(sp.read_text(encoding="utf-8"))
        except Exception:
            continue
        seen_sym_files += 1
        funcs = sj.get("functions", [])
        ghidra_total_funcs = max(ghidra_total_funcs, int(sj.get("count", len(funcs))))
        genuine = 0
        for f in funcs:
            addr_raw = str(f.get("addr", "")).lower().removeprefix("0x")
            if len(addr_raw) == 8:
                norm = f"0x{addr_raw}"
                if tag == "tu4":
                    symbol_addrs_tu4.add(norm)
                else:
                    symbol_addrs_base.add(norm)
            nm = str(f.get("name", ""))
            if _is_genuine_symbol_name(nm):
                genuine += 1
        ghidra_named_funcs = max(ghidra_named_funcs, genuine)

    # Recorded function inventory from oracle_repo (e.g. horizon1-recomp/site/findings/*.toml + fh1-symbols.toml).
    findings_addrs: set[str] = set()
    mod_symbol_addrs: set[str] = set()
    oracle_repo_raw = cfg.get("oracle_repo", "")
    if oracle_repo_raw:
        oracle_repo = expand_path(oracle_repo_raw)
        fdir = oracle_repo / "site" / "findings"
        if fdir.is_dir():
            for fp in sorted(fdir.glob("*.toml")):
                try:
                    fd = tomllib.loads(fp.read_text(encoding="utf-8"))
                except Exception:
                    continue
                for rec in fd.get("finding", []):
                    for field in ("base", "v4"):
                        val = str(rec.get(field, ""))
                        for m in _FINDING_ADDR_RE.finditer(val):
                            addr_int = int(m.group(1), 16)
                            # Code section range for Xbox 360 FH1 (.text ~ 0x823e0000..0x83250000).
                            if 0x823D0000 <= addr_int <= 0x83260000:
                                findings_addrs.add(f"0x{m.group(1).lower()}")

        sym_toml = oracle_repo / "config" / "mod" / f"{game}-symbols.toml"
        if sym_toml.is_file():
            try:
                st = tomllib.loads(sym_toml.read_text(encoding="utf-8"))
                for _k, v in st.get("symbols", {}).items():
                    if isinstance(v, int):
                        mod_symbol_addrs.add(f"0x{v:08x}")
                    elif isinstance(v, str) and _HEX_ADDR_RE.match(v.strip()):
                        mod_symbol_addrs.add(v.strip().lower())
            except Exception:
                pass

    recorded_union = findings_addrs | mod_symbol_addrs
    return {
        "decomp_files": len(decomp_files),
        "ghidra_total_funcs": ghidra_total_funcs,
        "ghidra_named_funcs": ghidra_named_funcs,
        "findings_func_addrs": len(findings_addrs),
        "mod_symbols_count": len(mod_symbol_addrs),
        "recorded_union_count": len(recorded_union),
        "symbol_addrs_base": symbol_addrs_base,
        "symbol_addrs_tu4": symbol_addrs_tu4,
    }


def compute_code_trace(game: str, cfg: dict[str, Any]) -> dict[str, Any]:
    """Pillar 2: compute honest code traceability score against real retail function inventory."""
    inv = _collect_symbol_inventory(game, cfg)
    code_map_path = ROOT / "parity" / game / "code_map.toml"

    # Honest denominator: max of recorded findings+symbols inventory and genuinely-named Ghidra functions.
    inventory_denominator = max(inv["recorded_union_count"], inv["ghidra_named_funcs"])

    if not code_map_path.is_file():
        return {
            "status": "not_seeded",
            "score_pct": 0.0,
            "mapped": 0,
            "valid_mapped": 0,
            "verified": 0,
            "partial": 0,
            "missing": 0,
            "invalid_entries": [],
            "inventory_denominator": inventory_denominator,
            "findings_func_addrs": inv["findings_func_addrs"],
            "mod_symbols_count": inv["mod_symbols_count"],
            "decomp_files": inv["decomp_files"],
            "ghidra_total_funcs": inv["ghidra_total_funcs"],
            "ghidra_named_funcs": inv["ghidra_named_funcs"],
        }

    data = tomllib.loads(code_map_path.read_text(encoding="utf-8"))
    entries = data.get("function", [])

    valid_entries: list[dict[str, Any]] = []
    invalid_entries: list[dict[str, Any]] = []
    verified_in_ghidra = 0

    for idx, e in enumerate(entries):
        sym = str(e.get("retail_symbol", f"entry_{idx}"))
        base_addr = str(e.get("base_addr", "")).strip()
        tu_addr = str(e.get("tu_addr", "")).strip()
        eng_file = str(e.get("engine_file", "")).strip()

        reasons: list[str] = []
        has_valid_base = bool(base_addr and _HEX_ADDR_RE.match(base_addr))
        has_valid_tu = bool(tu_addr and _HEX_ADDR_RE.match(tu_addr))
        if not (has_valid_base or has_valid_tu):
            reasons.append("missing_or_invalid_hex_addr")
        if base_addr and not has_valid_base:
            reasons.append(f"bad_base_addr:{base_addr}")
        if tu_addr and not has_valid_tu:
            reasons.append(f"bad_tu_addr:{tu_addr}")
        if not eng_file or not (ROOT / eng_file).is_file():
            reasons.append(f"missing_engine_file:{eng_file or '<empty>'}")

        if reasons:
            invalid_entries.append({"retail_symbol": sym, "reasons": reasons})
            continue

        if (has_valid_base and base_addr.lower() in inv["symbol_addrs_base"]) or (
            has_valid_tu and tu_addr.lower() in inv["symbol_addrs_tu4"]
        ):
            verified_in_ghidra += 1
        valid_entries.append(e)

    verified = sum(1 for e in valid_entries if e.get("status") in ("verified_1to1", "enhanced"))
    partial = sum(1 for e in valid_entries if e.get("status") == "partial")
    missing = sum(1 for e in valid_entries if e.get("status") == "missing")

    # Never divide by `len(code_map.toml)` when real retail inventory exists!
    denom = max(inventory_denominator, len(valid_entries))
    score_pct = round(100.0 * (verified + 0.5 * partial) / denom, 2) if denom > 0 else 0.0

    return {
        "status": "measured" if denom > 0 else "not_seeded",
        "score_pct": score_pct,
        "mapped": len(entries),
        "valid_mapped": len(valid_entries),
        "verified": verified,
        "partial": partial,
        "missing": missing,
        "addr_verified_in_ghidra": verified_in_ghidra,
        "invalid_entries": invalid_entries,
        "inventory_denominator": denom,
        "findings_func_addrs": inv["findings_func_addrs"],
        "mod_symbols_count": inv["mod_symbols_count"],
        "decomp_files": inv["decomp_files"],
        "ghidra_total_funcs": inv["ghidra_total_funcs"],
        "ghidra_named_funcs": inv["ghidra_named_funcs"],
    }


def evaluate_pillar_gate(pillar_key: str, pillar: dict[str, Any], gates: dict[str, Any]) -> tuple[bool | None, str]:
    """Evaluate `[gates]` from parity/games.toml for one pillar. Returns `(gate_passed, detail)`."""
    if pillar.get("status") != "measured" or pillar.get("score_pct") is None:
        return None, "pending_oracle"

    score = float(pillar["score_pct"])
    if pillar_key == "p1_coverage":
        req = float(gates.get("p1_coverage", 100.0))
        ok = score >= req
        return ok, f"{score:.2f}% >= {req:.1f}%"

    if pillar_key == "p2_code_trace":
        req = float(gates.get("p2_code_trace", 99.0))
        invalids = len(pillar.get("invalid_entries", []))
        ok = score >= req and invalids == 0
        return ok, f"{score:.2f}% >= {req:.1f}% (invalid_entries={invalids})"

    if pillar_key == "p3_physics_gameplay":
        req = float(gates.get("p3_physics_gameplay", 99.5))
        ok = score >= req
        return ok, f"{score:.2f}% >= {req:.1f}%"

    if pillar_key == "p4_visual_render":
        req_ssim = float(gates.get("p4_visual_ssim", 0.960))
        mean_ssim = float(pillar.get("mean_ssim", score / 100.0))
        ok = mean_ssim >= req_ssim and bool(pillar.get("passed", True))
        return ok, f"mean_ssim={mean_ssim:.4f} >= {req_ssim:.3f}"

    if pillar_key == "p5_ui_ux":
        req_mean = float(gates.get("p5_ui_mean_ssim", 0.990))
        req_min = float(gates.get("p5_ui_min_ssim", 0.975))
        req_anch = float(gates.get("p5_ui_median_anchor_px", 1.0))
        mean_ssim = float(pillar.get("mean_ssim", score / 100.0))
        min_ssim = float(pillar.get("min_ssim", mean_ssim))
        med_anch = float(pillar.get("median_anchor_px", 0.0))
        ok = mean_ssim >= req_mean and min_ssim >= req_min and med_anch <= req_anch and bool(pillar.get("passed", True))
        return ok, f"mean={mean_ssim:.4f}>={req_mean:.3f}, min={min_ssim:.4f}>={req_min:.3f}, anchor={med_anch:.2f}px<={req_anch:.1f}px"

    if pillar_key == "p6_audio_mix":
        req_lufs = float(gates.get("p6_audio_lufs_delta_db", 1.5))
        max_lufs = float(pillar.get("max_lufs_delta_db", 0.0))
        ok = max_lufs <= req_lufs and bool(pillar.get("passed", True))
        return ok, f"max_lufs_delta={max_lufs:.2f}dB <= {req_lufs:.1f}dB"

    return None, "unknown_pillar"


def render_html(scorecard: dict[str, Any], out_html: Path) -> None:
    out_html.parent.mkdir(parents=True, exist_ok=True)
    pillars = scorecard["pillars"]
    overall = scorecard["overall_measured_pct"]
    archival = scorecard["overall_archival_pct"]
    gates_ok = scorecard["overall_gates_passed"]

    rows = []
    for key, label in [
        ("p1_coverage", "P1 — Asset, Format & Schema Coverage"),
        ("p2_code_trace", "P2 — Decompiled Code Traceability"),
        ("p3_physics_gameplay", "P3 — Lockstep Physics, Gameplay & Save"),
        ("p4_visual_render", "P4 — Visual & Shader Render Parity"),
        ("p5_ui_ux", "P5 — UI4, UX & BGF Motion Parity"),
        ("p6_audio_mix", "P6 — Audio, Mix & VO Parity"),
    ]:
        p = pillars[key]
        pct = p.get("score_pct")
        st = p.get("status", "pending")
        gp = p.get("gate_passed")
        gdetail = p.get("gate_detail", "")
        bar_w = f"{min(100.0, max(0.0, float(pct))):.1f}%" if pct is not None else "0%"
        color = "#22c55e" if gp is True else "#f59e0b" if (pct or 0) >= 75 else "#ef4444"
        if st != "measured":
            color = "#64748b"
        gate_badge = (
            "<span class='badge pass'>GATE PASS</span>"
            if gp is True
            else "<span class='badge fail'>GATE FAIL</span>"
            if gp is False
            else "<span class='badge'>PENDING</span>"
        )
        val_txt = f"{pct:.2f}%" if pct is not None else "PENDING ORACLE"
        rows.append(
            f"<tr><td><strong>{html.escape(label)}</strong><div class='sub'>{html.escape(gdetail)}</div></td>"
            f"<td><span class='badge {st}'>{html.escape(st)}</span> {gate_badge}</td>"
            f"<td style='width:32%'><div class='bar'><div style='width:{bar_w};background:{color}'></div></div></td>"
            f"<td class='num'>{val_txt}</td></tr>"
        )

    p1_gaps_html = ""
    cov = load_json_if(ROOT / "parity" / scorecard["game"] / "coverage.json")
    if cov:
        missing_ui = [x["scene"] for x in cov["gaps"].get("ui4_scenes_missing", [])]
        missing_fev = cov["gaps"].get("audio_fev_missing", [])
        missing_str = [x["table"] for x in cov["gaps"].get("string_tables_missing", [])]
        missing_db = cov["gaps"].get("db_key_tables_missing", [])
        p1_gaps_html = (
            "<h2>Pillar 1 — Top Actionable Coverage Gaps</h2>"
            f"<p><strong>Missing Key DB Tables ({len(missing_db)}):</strong> <code>{html.escape(', '.join(missing_db[:30]) or 'none')}</code></p>"
            f"<p><strong>Unreferenced Reachable UI4 Scenes ({len(missing_ui)}):</strong> <code>{html.escape(', '.join(missing_ui[:30]) or 'none')}</code></p>"
            f"<p><strong>Unreferenced String Tables ({len(missing_str)}):</strong> <code>{html.escape(', '.join(missing_str[:30]) or 'none')}</code></p>"
            f"<p><strong>Unreferenced Audio .fev Banks ({len(missing_fev)}):</strong> <code>{html.escape(', '.join(missing_fev[:30]) or 'none')}</code></p>"
        )

    p2 = pillars["p2_code_trace"]
    gate_summary_color = "#22c55e" if gates_ok else "#ef4444"
    gate_summary_text = "ALL MEASURED GATES PASS" if gates_ok else "GATES FAILING"

    doc = f"""<!doctype html>
<html lang="en"><head><meta charset="utf-8"><title>SPVA Parity Dashboard — {html.escape(scorecard['game'].upper())}</title>
<style>
body {{ font-family: system-ui, -apple-system, sans-serif; background:#0b0f17; color:#e2e8f0; margin:32px auto; max-width:1120px; padding:0 20px; }}
h1, h2 {{ color:#f8fafc; }}
.kpi {{ display:grid; grid-template-columns:repeat(4,1fr); gap:16px; margin:20px 0 28px; }}
.card {{ background:#131b29; border:1px solid #243047; border-radius:10px; padding:18px; }}
.card .big {{ font-size:28px; font-weight:700; margin-top:6px; }}
.sub {{ font-size:12px; color:#94a3b8; margin-top:3px; }}
table {{ width:100%; border-collapse:collapse; background:#131b29; border:1px solid #243047; border-radius:10px; overflow:hidden; }}
td, th {{ padding:12px 14px; border-bottom:1px solid #1e293b; text-align:left; }}
.num {{ text-align:right; font-variant-numeric:tabular-nums; font-weight:600; }}
.bar {{ height:12px; background:#1e293b; border-radius:6px; overflow:hidden; }}
.bar > div {{ height:100%; border-radius:6px; }}
.badge {{ padding:3px 8px; border-radius:99px; font-size:11px; text-transform:uppercase; background:#1e293b; color:#94a3b8; }}
.badge.measured {{ background:#1e3a8a; color:#93c5fd; }}
.badge.pass {{ background:#14532d; color:#86efac; }}
.badge.fail {{ background:#7f1d1d; color:#fca5a5; }}
code {{ background:#1e293b; padding:2px 6px; border-radius:4px; font-size:12px; color:#cbd5e1; }}
</style></head><body>
<h1>Shift Parity Verification Architecture — {html.escape(scorecard['name'])}</h1>
<p>Generated {html.escape(scorecard['generated_at'])} · Oracle: <code>{html.escape(scorecard['oracle_kind'])}</code></p>
<div class="kpi">
  <div class="card"><div>Archival Parity (All 6 Pillars)</div><div class="big">{archival:.2f}%</div></div>
  <div class="card"><div>Measured Pillars Average</div><div class="big">{overall:.2f}%</div></div>
  <div class="card"><div>P2 Inventory Progress</div><div class="big">{p2.get('valid_mapped', 0)} / {p2.get('inventory_denominator', 0)}</div><div class="sub">{p2.get('ghidra_named_funcs', 0)} Ghidra named · {p2.get('findings_func_addrs', 0)} findings</div></div>
  <div class="card"><div>Release Gate Status</div><div class="big" style="color:{gate_summary_color};font-size:20px">{gate_summary_text}</div></div>
</div>
<table>
  <thead><tr><th>Pillar</th><th>Status &amp; Gate</th><th>Progress</th><th class="num">Score</th></tr></thead>
  <tbody>{''.join(rows)}</tbody>
</table>
{p1_gaps_html}
</body></html>"""
    out_html.write_text(doc, encoding="utf-8")


def main() -> None:
    parser = argparse.ArgumentParser(description="Compute SPVA Parity Scorecard and HTML Dashboard.")
    parser.add_argument("--game", default="fh1")
    parser.add_argument("--refresh-p1", action="store_true", help="Re-run audit-coverage.py first")
    parser.add_argument("--check-gates", action="store_true", help="Exit non-zero if any measured pillar fails its [gates] threshold")
    args = parser.parse_args()

    reg = tomllib.loads(GAMES_TOML.read_text(encoding="utf-8"))
    cfg = reg["games"][args.game]
    weights = reg["weights"]
    gates = reg.get("gates", {})

    if args.refresh_p1:
        subprocess.check_call([sys.executable, str(ROOT / "tools/parity/audit-coverage.py"), "--game", args.game])

    pdir = ROOT / "parity" / args.game
    p1 = load_json_if(pdir / "coverage.json")
    p2 = compute_code_trace(args.game, cfg)
    p3 = load_json_if(pdir / "physics_gameplay.json")
    p4 = load_json_if(pdir / "render_parity.json")
    p5 = load_json_if(pdir / "ui_parity.json")
    p6 = load_json_if(pdir / "audio_parity.json")

    keep_fields = (
        "subscores",
        "mapped",
        "valid_mapped",
        "verified",
        "partial",
        "missing",
        "invalid_entries",
        "inventory_denominator",
        "findings_func_addrs",
        "mod_symbols_count",
        "decomp_files",
        "ghidra_total_funcs",
        "ghidra_named_funcs",
        "mean_ssim",
        "min_ssim",
        "median_anchor_px",
        "max_lufs_delta_db",
        "passed",
        "physics_score_pct",
        "gameplay_score_pct",
    )

    def wrap(d: dict[str, Any] | None) -> dict[str, Any]:
        if not d:
            return {"status": "pending_oracle", "score_pct": None}
        return {
            "status": d.get("status", "measured"),
            "score_pct": d.get("score_pct", 0.0),
            **{k: v for k, v in d.items() if k in keep_fields},
        }

    pillars = {
        "p1_coverage": wrap(p1),
        "p2_code_trace": p2,
        "p3_physics_gameplay": wrap(p3),
        "p4_visual_render": wrap(p4),
        "p5_ui_ux": wrap(p5),
        "p6_audio_mix": wrap(p6),
    }

    archival_sum = 0.0
    meas_num = 0.0
    meas_den = 0.0
    measured_gate_results: list[bool] = []
    failed_gates: list[str] = []

    for k, w in weights.items():
        p = pillars[k]
        gp, gdetail = evaluate_pillar_gate(k, p, gates)
        p["gate_passed"] = gp
        p["gate_detail"] = gdetail
        sc = p.get("score_pct")
        st = p.get("status")
        if st == "measured" and sc is not None:
            archival_sum += w * float(sc)
            meas_num += w * float(sc)
            meas_den += w
            if gp is not None:
                measured_gate_results.append(gp)
                if not gp:
                    failed_gates.append(f"{k} ({gdetail})")

    overall_gates_passed = bool(measured_gate_results) and all(measured_gate_results)

    scorecard = {
        "game": args.game,
        "name": cfg["name"],
        "oracle_kind": cfg.get("oracle_kind", ""),
        "generated_at": datetime.now(timezone.utc).isoformat(),
        "overall_archival_pct": round(archival_sum, 2),
        "overall_measured_pct": round(meas_num / meas_den, 2) if meas_den > 0 else 0.0,
        "overall_gates_passed": overall_gates_passed,
        "failed_gates": failed_gates,
        "weights": weights,
        "gates": gates,
        "pillars": pillars,
    }

    pdir.mkdir(parents=True, exist_ok=True)
    out_json = pdir / "scorecard.json"
    out_json.write_text(json.dumps(scorecard, indent=2) + "\n", encoding="utf-8")
    out_html = ROOT / ".local" / "truth" / args.game / "reports" / "latest" / "index.html"
    render_html(scorecard, out_html)

    print(f"=== SPVA Scorecard ({args.game}) ===")
    print(f"  Archival Parity (6 pillars): {scorecard['overall_archival_pct']:.2f}%")
    print(f"  Measured Pillars Average:    {scorecard['overall_measured_pct']:.2f}%")
    print(f"  Gates Passed (measured):     {overall_gates_passed}")
    for k, p in pillars.items():
        g_str = "PASS" if p["gate_passed"] is True else ("FAIL" if p["gate_passed"] is False else "-")
        sc_str = f"{p['score_pct']:.2f}%" if p["score_pct"] is not None else "-"
        print(f"    {k:<22s}: {p['status']:<15s} {sc_str:<8s} gate={g_str:<4s} ({p['gate_detail']})")
    if p2.get("invalid_entries"):
        print(f"  WARNING invalid code_map.toml entries: {p2['invalid_entries']}")
    print(f"  JSON: {out_json}")
    print(f"  HTML: {out_html}")

    if args.check_gates and not overall_gates_passed:
        print(f"[scorecard] GATE CHECK FAILED: {', '.join(failed_gates)}", file=sys.stderr)
        sys.exit(1)


if __name__ == "__main__":
    main()
