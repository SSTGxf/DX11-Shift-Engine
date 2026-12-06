#!/usr/bin/env python3
"""SPVA Pillar 1 — Automated Asset, Schema, XML, UI4 & Audio Coverage Auditor.

Compares `.local/truth/<game>/manifest.json` against comment-stripped C++ string
literals, SQL query AST tokens, scoped parser files, `parity/<game>/parser_bindings.toml`,
and `parity/<game>/known_unused.toml`.

Zero raw substring matching: comments (`//`, `/* ... */`) are stripped before
scanning and only verified string literals, SQL table/column references, and
machine-checked dynamic bindings count as coverage.

Usage:
  python tools/parity/audit-coverage.py --game fh1
  python tools/parity/audit-coverage.py --self-test
"""
from __future__ import annotations

import argparse
import json
import re
import sys
import tempfile
import tomllib
from collections import defaultdict
from datetime import datetime, timezone
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[2]
GAMES_TOML = ROOT / "parity" / "games.toml"

# 30 core retail gameplay/UI/world/DLC DB tables present in FH1 TU4 + DLC SQLite schemas.
FH1_KEY_DB_TABLES = {
    "Data_Car",
    "Data_CarBody",
    "Data_Engine",
    "List_CarMake",
    "CarClasses",
    "List_Country",
    "List_Wheels",
    "List_ColorClass",
    "List_ColorFinish",
    "Combo_Colors",
    "Events",
    "EventParticipants",
    "EventUIColors",
    "Races",
    "Tracks",
    "Environments",
    "AIPlayers",
    "CarChallenges",
    "CarChallengeTitles",
    "ContentOffers",
    "ContentOffersMapping",
    "MultiStageSeriesEvents",
    "MultiStageSeriesRaces",
    "RallyScoring",
    "RallyWristbandLevels",
    "Rewards_DriverLevelv3",
    "Rewards_EventPrizes",
    "Rewards_EventUnlock",
    "List_UpgradeSpringDamper",
    "List_UpgradeTireCompound",
    "List_UpgradeDrivetrainTransmission",
}

_SQL_KEYWORDS = {
    "select", "distinct", "from", "where", "join", "inner", "left", "right", "outer", "cross",
    "on", "and", "or", "not", "in", "is", "null", "as", "order", "by", "group", "having", "limit",
    "offset", "asc", "desc", "union", "all", "insert", "into", "values", "update", "set", "delete",
    "create", "table", "if", "exists", "case", "when", "then", "else", "end", "count", "sum",
    "min", "max", "avg", "coalesce", "ifnull", "cast", "like", "between", "pragma", "table_info",
    "true", "false", "rowid",
}

_IDENT_RE = re.compile(r"[A-Za-z_][A-Za-z0-9_]*")


def strip_cpp_comments(src: str) -> str:
    """Strip all C/C++ `//` and `/* ... */` comments while preserving string/char/raw literals."""
    out: list[str] = []
    i = 0
    n = len(src)
    while i < n:
        ch = src[i]
        # Raw string literal R"delim(...)delim"
        if ch == "R" and i + 1 < n and src[i + 1] == '"':
            j = i + 2
            while j < n and src[j] not in '(" \t\r\n':
                j += 1
            if j < n and src[j] == "(":
                delim = src[i + 2 : j]
                end_seq = f"){delim}\""
                end_pos = src.find(end_seq, j + 1)
                if end_pos != -1:
                    out.append(src[i : end_pos + len(end_seq)])
                    i = end_pos + len(end_seq)
                    continue
        # Double-quoted string literal
        if ch == '"':
            j = i + 1
            while j < n:
                if src[j] == "\\" and j + 1 < n:
                    j += 2
                elif src[j] == '"':
                    j += 1
                    break
                else:
                    j += 1
            out.append(src[i:j])
            i = j
            continue
        # Single-quoted char literal
        if ch == "'":
            j = i + 1
            while j < n:
                if src[j] == "\\" and j + 1 < n:
                    j += 2
                elif src[j] == "'":
                    j += 1
                    break
                else:
                    j += 1
            out.append(src[i:j])
            i = j
            continue
        # Line comment //
        if ch == "/" and i + 1 < n and src[i + 1] == "/":
            i += 2
            while i < n and src[i] != "\n":
                i += 1
            out.append(" ")
            continue
        # Block comment /* ... */
        if ch == "/" and i + 1 < n and src[i + 1] == "*":
            i += 2
            while i + 1 < n and not (src[i] == "*" and src[i + 1] == "/"):
                if src[i] == "\n":
                    out.append("\n")
                i += 1
            i = min(n, i + 2)
            out.append(" ")
            continue
        out.append(ch)
        i += 1
    return "".join(out)


def extract_string_literals(code_no_comments: str) -> list[str]:
    """Extract all C++ string literals, merging adjacent concatenated string literals (`"a" "b"` -> `"ab"`)."""
    literals: list[str] = []
    i = 0
    n = len(code_no_comments)
    while i < n:
        # Check raw string literal R"delim(...)delim"
        if code_no_comments[i] == "R" and i + 1 < n and code_no_comments[i + 1] == '"':
            j = i + 2
            while j < n and code_no_comments[j] not in '(" \t\r\n':
                j += 1
            if j < n and code_no_comments[j] == "(":
                delim = code_no_comments[i + 2 : j]
                end_seq = f"){delim}\""
                end_pos = code_no_comments.find(end_seq, j + 1)
                if end_pos != -1:
                    literals.append(code_no_comments[j + 1 : end_pos])
                    i = end_pos + len(end_seq)
                    continue
        if code_no_comments[i] == '"':
            parts: list[str] = []
            while i < n and code_no_comments[i] == '"':
                j = i + 1
                buf: list[str] = []
                while j < n:
                    c = code_no_comments[j]
                    if c == "\\" and j + 1 < n:
                        nxt = code_no_comments[j + 1]
                        if nxt == "n":
                            buf.append("\n")
                        elif nxt == "t":
                            buf.append("\t")
                        elif nxt == '"':
                            buf.append('"')
                        elif nxt == "\\":
                            buf.append("\\")
                        else:
                            buf.append(nxt)
                        j += 2
                    elif c == '"':
                        j += 1
                        break
                    else:
                        buf.append(c)
                        j += 1
                parts.append("".join(buf))
                # Skip whitespace to concatenate adjacent C++ string literals.
                k = j
                while k < n and code_no_comments[k] in " \t\r\n":
                    k += 1
                if k < n and code_no_comments[k] == '"':
                    i = k
                else:
                    i = j
                    break
            literals.append("".join(parts))
            continue
        i += 1
    return literals


def index_literal_tokens(literals: list[str]) -> set[str]:
    """Build exact lowercased literal set + basename/stem tokens for file paths (never raw arbitrary substrings)."""
    tokens: set[str] = set()
    for lit in literals:
        s = lit.strip()
        if not s:
            continue
        lo = s.lower()
        tokens.add(lo)
        # If literal looks like a path or filename, also register its filename and stem.
        if "/" in lo or "\\" in lo or "." in lo:
            norm = lo.replace("\\", "/")
            base = norm.rsplit("/", 1)[-1]
            if base:
                tokens.add(base)
                if "." in base:
                    stem = base.rsplit(".", 1)[0]
                    if stem:
                        tokens.add(stem)
    return tokens


def extract_sql_references(literals: list[str]) -> tuple[set[str], set[str], dict[str, set[str]]]:
    """Extract SQL table names and column references from SQL string literals."""
    tables: set[str] = set()
    global_cols: set[str] = set()
    cols_by_table: dict[str, set[str]] = defaultdict(set)

    sql_trigger = re.compile(r"\b(?:select|insert\s+into|update|delete\s+from|pragma\s+table_info)\b", re.IGNORECASE)
    table_clause_re = re.compile(
        r"\b(?:from|join|into|update)\s+[\"`\[]?([A-Za-z_][A-Za-z0-9_]*)[\"`\]]?(?:\s+(?:as\s+)?([A-Za-z_][A-Za-z0-9_]*))?",
        re.IGNORECASE,
    )
    pragma_re = re.compile(r"table_info\s*\(\s*[\"'`\[]?([A-Za-z_][A-Za-z0-9_]*)[\"'`\]]?\s*\)", re.IGNORECASE)
    dotted_re = re.compile(r"\b([A-Za-z_][A-Za-z0-9_]*)\.([A-Za-z_][A-Za-z0-9_]*)\b")

    for lit in literals:
        if not sql_trigger.search(lit):
            continue
        # 1. Discover tables & aliases inside this SQL statement.
        stmt_tables: list[str] = []
        alias_map: dict[str, str] = {}
        for m in table_clause_re.finditer(lit):
            tbl = m.group(1).lower()
            if tbl in _SQL_KEYWORDS:
                continue
            tables.add(tbl)
            stmt_tables.append(tbl)
            alias_map[tbl] = tbl
            al = m.group(2)
            if al and al.lower() not in _SQL_KEYWORDS:
                alias_map[al.lower()] = tbl
        for m in pragma_re.finditer(lit):
            tbl = m.group(1).lower()
            tables.add(tbl)
            stmt_tables.append(tbl)

        # 2. Extract qualified `table_or_alias.column` references.
        for m in dotted_re.finditer(lit):
            lhs = m.group(1).lower()
            col = m.group(2).lower()
            if col in _SQL_KEYWORDS:
                continue
            global_cols.add(col)
            if lhs in alias_map:
                cols_by_table[alias_map[lhs]].add(col)

        # 3. Extract unqualified column identifiers in SELECT / WHERE / ORDER BY / GROUP BY / SET.
        for tok in _IDENT_RE.findall(lit):
            lo = tok.lower()
            if lo in _SQL_KEYWORDS or lo in alias_map or lo in tables:
                continue
            global_cols.add(lo)
            if len(stmt_tables) == 1:
                cols_by_table[stmt_tables[0]].add(lo)
            else:
                for t in stmt_tables:
                    cols_by_table[t].add(lo)

    return tables, global_cols, cols_by_table


def scan_source_files(file_paths: list[Path]) -> dict[Path, tuple[str, list[str]]]:
    """Read, strip comments, and extract string literals for a list of C++ source files."""
    cache: dict[Path, tuple[str, list[str]]] = {}
    for p in file_paths:
        if p in cache or not p.is_file():
            continue
        try:
            raw = p.read_text(encoding="utf-8", errors="ignore")
        except OSError:
            continue
        stripped = strip_cpp_comments(raw)
        lits = extract_string_literals(stripped)
        cache[p] = (stripped, lits)
    return cache


def collect_repo_cpp_files(roots: list[str], base_root: Path = ROOT) -> list[Path]:
    exts = {".h", ".hpp", ".cpp", ".cc", ".c", ".glsl", ".frag", ".vert", ".comp"}
    out: list[Path] = []
    for rel in roots:
        base = base_root / rel
        if not base.is_dir():
            continue
        for p in sorted(base.rglob("*")):
            if p.is_file() and p.suffix.lower() in exts:
                out.append(p)
    return out


def verify_parser_bindings(
    bindings_cfg: dict[str, Any],
    base_root: Path = ROOT,
) -> tuple[dict[tuple[str, str], set[str]], list[dict[str, str]]]:
    """Load & machine-verify every [[binding]] pattern against comment-stripped source files."""
    verified: dict[tuple[str, str], set[str]] = defaultdict(set)
    invalid: list[dict[str, str]] = []
    for entry in bindings_cfg.get("binding", []):
        kind = str(entry.get("kind", "")).lower()
        cat = str(entry.get("category", "")).lower()
        rel_file = str(entry.get("file", ""))
        pattern = str(entry.get("pattern", ""))
        tokens = [str(t).lower() for t in entry.get("tokens", [])]
        fpath = base_root / rel_file
        if not rel_file or not fpath.is_file():
            invalid.append({"file": rel_file, "pattern": pattern, "reason": "file_not_found"})
            continue
        stripped = strip_cpp_comments(fpath.read_text(encoding="utf-8", errors="ignore"))
        if not pattern or pattern not in stripped:
            invalid.append({"file": rel_file, "pattern": pattern, "reason": "pattern_not_in_comment_stripped_code"})
            continue
        verified[(kind, cat)].update(tokens)
    return verified, invalid


def audit_from_inputs(
    game: str,
    manifest: dict[str, Any],
    known_unused: dict[str, Any],
    bindings_cfg: dict[str, Any],
    engine_roots: list[str],
    base_root: Path = ROOT,
    key_tables_override: set[str] | None = None,
) -> dict[str, Any]:
    unused_scenes = {k.lower(): str(v) for k, v in known_unused.get("ui4_scenes", {}).items()}
    unused_xml_attrs = {k.lower(): str(v) for k, v in known_unused.get("xml_attributes", {}).items()}
    unused_db_tables = {k.lower(): str(v) for k, v in known_unused.get("db_tables", {}).items()}

    all_cpp_files = collect_repo_cpp_files(engine_roots, base_root=base_root)
    file_cache = scan_source_files(all_cpp_files)

    all_literals: list[str] = []
    for _, lits in file_cache.values():
        all_literals.extend(lits)
    global_lit_tokens = index_literal_tokens(all_literals)

    verified_bindings, invalid_bindings = verify_parser_bindings(bindings_cfg, base_root=base_root)

    # Scoped XML parser token sets (using parser_bindings.toml [xml_scopes] when available).
    xml_scopes_cfg = bindings_cfg.get("xml_scopes", {})
    xml_tokens_by_cat: dict[str, set[str]] = {}
    for cat, rel_files in xml_scopes_cfg.items():
        cat_lits: list[str] = []
        for rf in rel_files:
            fp = base_root / rf
            if fp not in file_cache and fp.is_file():
                file_cache.update(scan_source_files([fp]))
            if fp in file_cache:
                cat_lits.extend(file_cache[fp][1])
        if cat_lits:
            xml_tokens_by_cat[cat] = index_literal_tokens(cat_lits)

    # SQL references extracted from SQL literals across all C++ files (plus scoped sql files).
    sql_tables, sql_global_cols, sql_cols_by_table = extract_sql_references(all_literals)
    sql_scope_files = bindings_cfg.get("sql_scopes", {}).get("files", [])
    sql_scope_lits: list[str] = []
    for rf in sql_scope_files:
        fp = base_root / rf
        if fp in file_cache:
            sql_scope_lits.extend(file_cache[fp][1])
    sql_scope_lit_tokens = index_literal_tokens(sql_scope_lits) if sql_scope_lits else global_lit_tokens

    # 1. UI4 Scenes coverage (reachable_retail only in denominator; dead_on_disc tracked separately!).
    ui_wired: list[str] = []
    ui_unused: list[dict[str, str]] = []
    ui_dead_on_disc: list[dict[str, str]] = []
    ui_missing: list[dict[str, Any]] = []
    ui_bound = verified_bindings.get(("ui4_scene", ""), set())

    for key, info in sorted(manifest.get("ui4_scenes", {}).items()):
        lo = key.lower()
        if lo in unused_scenes:
            ui_unused.append({"scene": info["name"], "reason": unused_scenes[lo]})
        elif info.get("reachability") == "dead_on_disc":
            ui_dead_on_disc.append({"scene": info["name"], "reason": info.get("dead_reason", "dead_on_disc")})
        elif lo in global_lit_tokens or f"{lo}.bsg" in global_lit_tokens or f"{lo}.bgf" in global_lit_tokens or lo in ui_bound:
            ui_wired.append(info["name"])
        else:
            ui_missing.append({"scene": info["name"], "source": info.get("source", ""), "has_bgf": info.get("has_bgf", False)})

    # 2. XML Tags & Attributes coverage (scoped parser literals + verified parser_bindings.toml).
    xml_audit: dict[str, Any] = {}
    xml_total = 0
    xml_covered = 0
    for cat, schema in sorted(manifest.get("xml_schemas", {}).items()):
        scoped_tokens = xml_tokens_by_cat.get(cat, global_lit_tokens)
        bound_tags = verified_bindings.get(("xml_tag", cat.lower()), set()) | verified_bindings.get(("xml_tag", ""), set())
        bound_attrs = verified_bindings.get(("xml_attr", cat.lower()), set()) | verified_bindings.get(("xml_attr", ""), set())

        cat_missing_tags: list[str] = []
        cat_missing_attrs: list[str] = []
        cat_checked = 0
        cat_hit = 0
        for tag in schema.get("tags", []):
            tl = tag.lower()
            cat_checked += 1
            xml_total += 1
            if tl in scoped_tokens or tl in bound_tags:
                cat_hit += 1
                xml_covered += 1
            else:
                cat_missing_tags.append(tag)
        for tag, attrs in schema.get("attributes_by_tag", {}).items():
            for attr in attrs:
                al = attr.lower()
                if al in unused_xml_attrs:
                    continue
                cat_checked += 1
                xml_total += 1
                if al in scoped_tokens or al in bound_attrs or f"{tag.lower()}.{al}" in bound_attrs:
                    cat_hit += 1
                    xml_covered += 1
                else:
                    cat_missing_attrs.append(f"{tag}.{attr}")
        xml_audit[cat] = {
            "files": schema.get("files", 0),
            "scoped_parser_files": len(xml_scopes_cfg.get(cat, [])),
            "checked": cat_checked,
            "covered": cat_hit,
            "pct": round(100.0 * cat_hit / cat_checked, 2) if cat_checked else 100.0,
            "missing_tags": cat_missing_tags[:40],
            "missing_attrs": cat_missing_attrs[:60],
        }

    # 3. SQLite DB Tables AND Columns coverage (SQL AST tokens + verified bindings).
    db_schema = manifest.get("db_schema", {})
    bound_tables = verified_bindings.get(("db_table", ""), set())
    bound_cols = verified_bindings.get(("db_column", ""), set())

    def table_is_referenced(tbl: str) -> bool:
        lo = tbl.lower()
        return lo in sql_tables or lo in sql_scope_lit_tokens or lo in bound_tables

    def column_is_referenced(tbl: str, col: str) -> bool:
        tl, cl = tbl.lower(), col.lower()
        return (
            cl in sql_cols_by_table.get(tl, set())
            or cl in sql_global_cols
            or f"{tl}.{cl}" in bound_cols
            or cl in bound_cols
        )

    db_used_all: list[str] = []
    db_unreferenced: list[dict[str, Any]] = []
    for tbl, info in sorted(db_schema.items()):
        if tbl.lower() in unused_db_tables:
            continue
        if table_is_referenced(tbl):
            db_used_all.append(tbl)
        else:
            db_unreferenced.append({"table": tbl, "rows": info.get("rows", 0), "source": info.get("source", "")})

    key_set = key_tables_override if key_tables_override is not None else (FH1_KEY_DB_TABLES if game == "fh1" else set(db_schema.keys()))
    key_tables = [t for t in sorted(key_set) if t in db_schema]
    key_tables_not_in_manifest = [t for t in sorted(key_set) if t not in db_schema]
    key_used = [t for t in key_tables if table_is_referenced(t)]
    key_missing = [t for t in key_tables if not table_is_referenced(t)]

    # Column-level audit across key DB tables!
    key_cols_total = 0
    key_cols_used = 0
    key_cols_missing: list[str] = []
    for tbl in key_tables:
        for col in db_schema[tbl].get("columns", []):
            key_cols_total += 1
            if table_is_referenced(tbl) and column_is_referenced(tbl, col):
                key_cols_used += 1
            else:
                key_cols_missing.append(f"{tbl}.{col}")

    # 4. String Tables coverage (exact literal / stem match in comment-stripped code).
    str_used: list[str] = []
    str_missing: list[dict[str, Any]] = []
    bound_strs = verified_bindings.get(("string_table", ""), set())
    for tbl, info in sorted(manifest.get("string_tables", {}).items()):
        lo = tbl.lower()
        if lo in global_lit_tokens or f"{lo}.str" in global_lit_tokens or lo in bound_strs:
            str_used.append(tbl)
        else:
            str_missing.append({"table": tbl, "count": info.get("count", 0), "source": info.get("source", "")})

    # 5. Audio Banks (.fev) coverage (exact literal / stem match in comment-stripped code).
    fev_list = manifest.get("audio_banks", {}).get("fev", [])
    fev_used: list[str] = []
    fev_missing: list[str] = []
    bound_fevs = verified_bindings.get(("audio_fev", ""), set())
    for fev in fev_list:
        fl = fev.lower()
        stem = Path(fev).stem.lower()
        if fl in global_lit_tokens or stem in global_lit_tokens or fl in bound_fevs or stem in bound_fevs:
            fev_used.append(fev)
        else:
            fev_missing.append(fev)

    def pct(hit: int, total: int) -> float:
        return round(100.0 * hit / total, 2) if total > 0 else 0.0

    ui_eff_total = len(ui_wired) + len(ui_missing)
    subscores = {
        "ui4_scenes": {
            "covered": len(ui_wired),
            "total": ui_eff_total,
            "unused_verified": len(ui_unused),
            "dead_on_disc": len(ui_dead_on_disc),
            "pct": pct(len(ui_wired), ui_eff_total) if ui_eff_total else 100.0,
        },
        "xml_club_challenges": xml_audit.get("club_challenges", {"covered": 0, "checked": 0, "pct": 100.0}),
        "xml_all_schemas": {"covered": xml_covered, "total": xml_total, "pct": pct(xml_covered, xml_total) if xml_total else 100.0},
        "db_key_tables": {
            "covered": len(key_used),
            "total": len(key_tables),
            "not_in_manifest": len(key_tables_not_in_manifest),
            "pct": pct(len(key_used), len(key_tables)) if key_tables else 0.0,
        },
        "db_key_columns": {
            "covered": key_cols_used,
            "total": key_cols_total,
            "pct": pct(key_cols_used, key_cols_total) if key_cols_total else 0.0,
        },
        "db_all_tables": {
            "covered": len(db_used_all),
            "total": len(db_used_all) + len(db_unreferenced),
            "pct": pct(len(db_used_all), len(db_used_all) + len(db_unreferenced)) if db_schema else 0.0,
        },
        "string_tables": {
            "covered": len(str_used),
            "total": len(str_used) + len(str_missing),
            "locales": len(manifest.get("string_locales", [])),
            "pct": pct(len(str_used), len(str_used) + len(str_missing)) if manifest.get("string_tables") else 100.0,
        },
        "audio_fev_banks": {
            "covered": len(fev_used),
            "total": len(fev_list),
            "fev_events_total": manifest.get("audio_banks", {}).get("fev_events_total", 0),
            "pct": pct(len(fev_used), len(fev_list)) if fev_list else 100.0,
        },
    }

    # Pillar 1 aggregate across retail content dimensions (includes DB column coverage!).
    db_combined_pct = 0.60 * subscores["db_key_tables"]["pct"] + 0.40 * subscores["db_key_columns"]["pct"]
    pillar_pct = round(
        0.30 * subscores["ui4_scenes"]["pct"]
        + 0.25 * db_combined_pct
        + 0.20 * subscores["xml_all_schemas"]["pct"]
        + 0.15 * subscores["string_tables"]["pct"]
        + 0.10 * subscores["audio_fev_banks"]["pct"],
        2,
    )

    return {
        "game": game,
        "pillar": "p1_coverage",
        "status": "measured",
        "method": "comment_stripped_literals_and_sql_ast",
        "generated_at": datetime.now(timezone.utc).isoformat(),
        "score_pct": pillar_pct,
        "subscores": subscores,
        "invalid_parser_bindings": invalid_bindings,
        "gaps": {
            "ui4_scenes_missing": ui_missing,
            "ui4_scenes_verified_unused": ui_unused,
            "ui4_scenes_dead_on_disc": ui_dead_on_disc,
            "db_key_tables_missing": key_missing,
            "db_key_tables_not_in_manifest": key_tables_not_in_manifest,
            "db_key_columns_missing_sample": key_cols_missing[:80],
            "db_all_tables_unreferenced_top": sorted(db_unreferenced, key=lambda x: -x["rows"])[:40],
            "string_tables_missing": str_missing,
            "audio_fev_missing": fev_missing,
            "xml_by_category": xml_audit,
        },
    }


def audit_game(game: str) -> dict[str, Any]:
    reg = tomllib.loads(GAMES_TOML.read_text(encoding="utf-8"))
    cfg = reg["games"][game]
    truth_dir = ROOT / ".local" / "truth" / game
    manifest_path = truth_dir / "manifest.json"
    if not manifest_path.is_file():
        sys.exit(f"Missing {manifest_path}; run `python tools/parity/setup-truth.py --game {game}` first.")
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))

    unused_path = ROOT / "parity" / game / "known_unused.toml"
    known_unused = tomllib.loads(unused_path.read_text(encoding="utf-8")) if unused_path.is_file() else {}

    bindings_path = ROOT / "parity" / game / "parser_bindings.toml"
    bindings_cfg = tomllib.loads(bindings_path.read_text(encoding="utf-8")) if bindings_path.is_file() else {}

    report = audit_from_inputs(
        game=game,
        manifest=manifest,
        known_unused=known_unused,
        bindings_cfg=bindings_cfg,
        engine_roots=cfg.get("engine_code_roots", ["apps/carview", f"games/{game}", "libs"]),
        base_root=ROOT,
    )

    out_dir = ROOT / "parity" / game
    out_dir.mkdir(parents=True, exist_ok=True)
    (out_dir / "coverage.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    return report


def run_self_test() -> int:
    with tempfile.TemporaryDirectory() as td:
        tmp = Path(td)
        src_dir = tmp / "libs" / "fake"
        src_dir.mkdir(parents=True)

        # Negative control: comments AND unquoted identifiers MUST NOT count as covered!
        (src_dir / "parser.cpp").write_text(
            """
            // <FakeXmlTag> FakeTable "CommentedScene" "FakeXmlAttr"
            /* Multi-line comment:
               SELECT FakeCol FROM FakeTable;
               "BlockCommentTag" "BlockCommentAttr"
            */
            int FakeXmlTag = 42;
            void parse_real() {
                const char* q = "SELECT Id, ModelName "
                                "FROM RealTable WHERE Year > 2000";
                const char* t = "RealXmlTag";
                const char* a = "RealXmlAttr";
                const char* ui = "UI4/RealScene.bsg";
                const char* st = "realstrings.str";
                const char* fv = "RealAudio.fev";
                // Dynamic pattern inside real code:
                const char* dyn = "dyn_param" + std::to_string(0);
            }
            """,
            encoding="utf-8",
        )

        # 1. Negative control manifest: everything lives ONLY in comments or bare identifiers -> 0% covered!
        neg_manifest = {
            "ui4_scenes": {
                "commentedscene": {"name": "CommentedScene", "source": "disc", "has_bgf": True, "reachability": "reachable_retail"},
                "deadkinect": {"name": "704_Kinect_Main", "source": "disc_zip", "has_bgf": True, "reachability": "dead_on_disc", "dead_reason": "Kinect leftover"},
            },
            "xml_schemas": {
                "neg_xml": {
                    "files": 1,
                    "tags": ["FakeXmlTag", "BlockCommentTag"],
                    "attributes_by_tag": {"FakeXmlTag": ["FakeXmlAttr", "BlockCommentAttr"]},
                }
            },
            "db_schema": {
                "FakeTable": {"rows": 10, "columns": ["FakeCol"], "source": "disc"},
            },
            "string_tables": {},
            "audio_banks": {"fev": [], "fsb": []},
        }
        # Also include a forged binding whose pattern only exists inside a comment -> MUST be rejected!
        forged_bindings = {
            "xml_scopes": {"neg_xml": ["libs/fake/parser.cpp"]},
            "binding": [
                {
                    "kind": "xml_tag",
                    "category": "neg_xml",
                    "tokens": ["FakeXmlTag"],
                    "file": "libs/fake/parser.cpp",
                    "pattern": "<FakeXmlTag>",  # only appears in `//` comment!
                }
            ],
        }
        neg_rep = audit_from_inputs(
            game="test",
            manifest=neg_manifest,
            known_unused={},
            bindings_cfg=forged_bindings,
            engine_roots=["libs/fake"],
            base_root=tmp,
            key_tables_override={"FakeTable"},
        )
        assert neg_rep["subscores"]["xml_all_schemas"]["pct"] == 0.0, neg_rep["subscores"]
        assert neg_rep["subscores"]["db_key_tables"]["pct"] == 0.0, neg_rep["subscores"]
        assert neg_rep["subscores"]["db_key_columns"]["pct"] == 0.0, neg_rep["subscores"]
        assert neg_rep["subscores"]["ui4_scenes"]["pct"] == 0.0, neg_rep["subscores"]
        assert neg_rep["subscores"]["ui4_scenes"]["dead_on_disc"] == 1, neg_rep["subscores"]
        assert len(neg_rep["invalid_parser_bindings"]) == 1, neg_rep["invalid_parser_bindings"]

        # 2. Positive control manifest: real string literals, concatenated SQL, verified dynamic binding -> 100%!
        pos_manifest = {
            "ui4_scenes": {
                "realscene": {"name": "RealScene", "source": "tu", "has_bgf": True, "reachability": "reachable_retail"},
                "deadkinect": {"name": "704_Kinect_Main", "source": "disc_zip", "has_bgf": True, "reachability": "dead_on_disc"},
            },
            "xml_schemas": {
                "pos_xml": {
                    "files": 1,
                    "tags": ["RealXmlTag"],
                    "attributes_by_tag": {"RealXmlTag": ["RealXmlAttr", "dyn_param0"]},
                }
            },
            "db_schema": {
                "RealTable": {"rows": 5, "columns": ["Id", "ModelName", "Year"], "source": "tu"},
            },
            "string_tables": {"realstrings": {"count": 10, "source": "tu"}},
            "audio_banks": {"fev": ["RealAudio.fev"], "fsb": []},
        }
        good_bindings = {
            "xml_scopes": {"pos_xml": ["libs/fake/parser.cpp"]},
            "binding": [
                {
                    "kind": "xml_attr",
                    "category": "pos_xml",
                    "tokens": ["dyn_param0"],
                    "file": "libs/fake/parser.cpp",
                    "pattern": '"dyn_param" + std::to_string(0)',
                }
            ],
        }
        pos_rep = audit_from_inputs(
            game="test",
            manifest=pos_manifest,
            known_unused={},
            bindings_cfg=good_bindings,
            engine_roots=["libs/fake"],
            base_root=tmp,
            key_tables_override={"RealTable"},
        )
        assert pos_rep["score_pct"] == 100.0, pos_rep
        assert pos_rep["subscores"]["db_key_columns"]["pct"] == 100.0, pos_rep["subscores"]
        assert pos_rep["subscores"]["ui4_scenes"]["total"] == 1 and pos_rep["subscores"]["ui4_scenes"]["dead_on_disc"] == 1
        assert len(pos_rep["invalid_parser_bindings"]) == 0

    print(
        f"audit-coverage self-test PASSED: comment-only xml={neg_rep['subscores']['xml_all_schemas']['pct']}%, "
        f"comment-only db={neg_rep['subscores']['db_key_tables']['pct']}%, "
        f"forged_binding_rejected={len(neg_rep['invalid_parser_bindings'])}, "
        f"real_literals_score={pos_rep['score_pct']}%"
    )
    return 0


def main() -> None:
    parser = argparse.ArgumentParser(description="SPVA Pillar 1 coverage & ignored-data auditor.")
    parser.add_argument("--self-test", action="store_true", help="Run comment-stripping & SQL/XML self-tests")
    parser.add_argument("--game", default="fh1")
    args = parser.parse_args()

    if args.self_test:
        sys.exit(run_self_test())

    r = audit_game(args.game)
    s = r["subscores"]
    print(f"=== SPVA Pillar 1 Coverage Audit ({args.game}) : {r['score_pct']:.2f}% ===")
    print(
        f"  UI4 scenes:      {s['ui4_scenes']['covered']}/{s['ui4_scenes']['total']} ({s['ui4_scenes']['pct']}%)  "
        f"[+{s['ui4_scenes']['unused_verified']} unused, +{s['ui4_scenes']['dead_on_disc']} dead_on_disc]"
    )
    print(
        f"  DB key tables:   {s['db_key_tables']['covered']}/{s['db_key_tables']['total']} ({s['db_key_tables']['pct']}%)  "
        f"| key cols: {s['db_key_columns']['covered']}/{s['db_key_columns']['total']} ({s['db_key_columns']['pct']}%) "
        f"(all DB: {s['db_all_tables']['covered']}/{s['db_all_tables']['total']})"
    )
    print(f"  XML tags/attrs:  {s['xml_all_schemas']['covered']}/{s['xml_all_schemas']['total']} ({s['xml_all_schemas']['pct']}%)")
    if "club_challenges" in r["gaps"]["xml_by_category"]:
        cc = r["gaps"]["xml_by_category"]["club_challenges"]
        print(f"    1000 Club XML: {cc['covered']}/{cc['checked']} ({cc['pct']}%)")
    print(f"  String tables:   {s['string_tables']['covered']}/{s['string_tables']['total']} ({s['string_tables']['pct']}%) [{s['string_tables']['locales']} locales]")
    print(f"  Audio .fev:      {s['audio_fev_banks']['covered']}/{s['audio_fev_banks']['total']} ({s['audio_fev_banks']['pct']}%) [{s['audio_fev_banks']['fev_events_total']} events]")
    if r["invalid_parser_bindings"]:
        print(f"  WARNING invalid parser_bindings: {r['invalid_parser_bindings']}")
    if r["gaps"]["db_key_tables_missing"]:
        print("  Missing key DB tables:", r["gaps"]["db_key_tables_missing"])


if __name__ == "__main__":
    main()
