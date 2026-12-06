# Shift Parity Verification Architecture (SPVA)

Deterministic, source-of-truth parity verification for porting retail Xbox 360 titles (`FH1`, `FH2`, `FM3`, `FM4`) to `shift-engine`.

All copyrighted retail assets, Ghidra databases, decompiled C++ pseudocode, and golden oracle captures live strictly inside gitignored `.local/truth/<game>/`.

## Quick Start

```powershell
# 1. Build local archival truth vault + manifest.json (disc + TU + DLCs + decoded strings)
python tools/parity/setup-truth.py --game fh1

# 2. Export searchable decompiled C++ pseudocode, symbols.json, callgraph.json & string xrefs
python tools/parity/export-decomp.py --game fh1 --mode named
# Or launch live Ghidra MCP (stdio):
python tools/parity/ghidra-mcp.py --game fh1

# 3. Pillar 1 — Automated coverage & ignored-data audit
python tools/parity/audit-coverage.py --game fh1

# 4. Capture golden oracle shots/telemetry (FH1=pinyon_shift, FH2=lavender-shift, FM3=cobalt-shift, FM4=Xenia Edge/Canary)
python tools/parity/capture-oracle.py --game fh1 --list-seeds
python tools/parity/capture-oracle.py --game fh1 --suite render --name festival --seed <seed> --route <route.fh1test>

# 5. Diff Shift Engine (--headless --parity-retail) against Oracle
python tools/parity/diff-visual.py  --game fh1 --suite ui     --oracle-dir <A> --shift-dir <B>
python tools/parity/diff-visual.py  --game fh1 --suite render --oracle-dir <A> --shift-dir <B>
python tools/parity/diff-physics.py --game fh1 --oracle <lap.jsonl> --shift <shift.jsonl>
python tools/parity/diff-audio.py   --game fh1 --oracle-dir <A> --shift-dir <B>

# 6. Compute weighted 6-pillar scorecard + HTML visual dashboard
python tools/parity/scorecard.py --game fh1 --refresh-p1
```
