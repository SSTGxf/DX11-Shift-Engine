#!/usr/bin/env python3
"""SPVA Multi-Game Oracle Capture Driver (Pillars 3, 4, 5, 6).

Captures golden reference PNGs, telemetry JSONL, decrypted profile snapshots,
and audio WAVs from the retail game's authoritative oracle:
  - fh1 : `pinyon_shift` via `horizon1-recomp/tools/run-fh1-render-test.py`
  - fh2 : `lavender-shift` recomp runner (requires `oracle_runner` in parity/games.toml)
  - fm3 : `cobalt-shift` recomp runner (requires `oracle_runner` in parity/games.toml)
  - fm4 : headless Xenia Edge / Canary driver (guarded by explicit timeout & script check)

All captures land under gitignored `.local/truth/<game>/oracles/<suite>/<shot>/`.

Usage:
  python tools/parity/capture-oracle.py --game fh1 --suite render --route <file.fh1test> --seed <seed_dir> --name <shot_name>
  python tools/parity/capture-oracle.py --game fh1 --suite physics --route <file.fh1test> --seed <seed_dir> --name accel --overwrite
  python tools/parity/capture-oracle.py --game fh1 --list-seeds
"""
from __future__ import annotations

import argparse
import bisect
import hashlib
import json
import math
import os
import shutil
import struct
import subprocess
import sys
import tomllib
import zlib
from datetime import datetime, timezone
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[2]
TRUTH_ROOT = (ROOT / ".local" / "truth").resolve()
GAMES_TOML = ROOT / "parity" / "games.toml"

# Physics oracle binary record layout (matches horizon1-recomp/tools/re/oracle-lap.py).
_PO_HEADER = struct.Struct("<IHHIIQddIIIIIIQ")
_PO_MAGIC = 0x544F5350
_PO_DYN = 0xAD0
_PO_WHEELS = _PO_DYN + 3936
_PO_STRIDE = 1024
_PO_CONTROLS = _PO_DYN + 3904
_PO_POSITION = 0x4EA0
_PO_VELOCITY = 0xC0
_PO_ROWS = (0x70, 0x80, 0x90)


def expand_path(raw: str) -> Path:
    return Path(os.path.expandvars(raw)).expanduser()


def _is_under_truth(path: Path) -> bool:
    try:
        path.resolve().relative_to(TRUTH_ROOT)
        return True
    except ValueError:
        return False


def _clean_stale_output(out_dir: Path, run_state_root: Path, overwrite: bool) -> None:
    """Enforce run-fh1-render-test.py's no-stale-dir contract safely."""
    stale = [p for p in (out_dir, run_state_root) if p.exists()]
    if not stale:
        return
    if not overwrite:
        joined = ", ".join(str(p) for p in stale)
        sys.exit(
            f"[capture-oracle] Refusing to overwrite existing capture artifacts ({joined}). "
            "Pass --overwrite to clean stale output and isolated .state directories, or choose a new --name."
        )
    for p in stale:
        if not _is_under_truth(p):
            sys.exit(f"[capture-oracle] Refusing --overwrite outside {TRUTH_ROOT}: {p}")
        shutil.rmtree(p) if p.is_dir() else p.unlink()


def _encode_png_rgb(w: int, h: int, raw_rgb: bytes) -> bytes:
    """Minimal pure-Python lossless 8-bit RGB PNG encoder (zero external deps)."""
    def chunk(ctype: bytes, data: bytes) -> bytes:
        return struct.pack(">I", len(data)) + ctype + data + struct.pack(">I", zlib.crc32(ctype + data) & 0xFFFFFFFF)

    stride = w * 3
    scanlines = bytearray()
    for y in range(h):
        scanlines.append(0)
        scanlines.extend(raw_rgb[y * stride : (y + 1) * stride])
    ihdr = struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)
    return (
        b"\x89PNG\r\n\x1a\n"
        + chunk(b"IHDR", ihdr)
        + chunk(b"IDAT", zlib.compress(bytes(scanlines), 6))
        + chunk(b"IEND", b"")
    )


def _read_ppm_rgb(ppm_path: Path) -> tuple[int, int, bytes]:
    """Read P6 (binary) or P3 (ASCII) 8-bit RGB PPM without external deps."""
    data = ppm_path.read_bytes()
    pos = 0
    n = len(data)

    def next_token() -> bytes:
        nonlocal pos
        while pos < n:
            b = data[pos : pos + 1]
            if b in b" \t\r\n":
                pos += 1
            elif b == b"#":
                while pos < n and data[pos : pos + 1] != b"\n":
                    pos += 1
            else:
                break
        start = pos
        while pos < n and data[pos : pos + 1] not in b" \t\r\n#":
            pos += 1
        return data[start:pos]

    magic = next_token()
    w = int(next_token())
    h = int(next_token())
    maxval = int(next_token())
    if maxval != 255:
        raise ValueError(f"Unsupported PPM maxval={maxval} in {ppm_path}")
    if magic == b"P6":
        if pos < n and data[pos : pos + 1] in b" \t\r\n":
            pos += 1
        rgb = data[pos : pos + w * h * 3]
        if len(rgb) != w * h * 3:
            raise ValueError(f"Truncated P6 PPM payload in {ppm_path}")
        return w, h, rgb
    if magic == b"P3":
        vals = bytearray()
        for _ in range(w * h * 3):
            vals.append(int(next_token()) & 0xFF)
        return w, h, bytes(vals)
    raise ValueError(f"Unsupported PPM magic {magic!r} in {ppm_path}")


def convert_ppms_to_png(out_dir: Path) -> list[str]:
    """Convert every captured *.ppm in out_dir into lossless 8-bit *.png."""
    converted: list[str] = []
    for ppm in sorted(out_dir.rglob("*.ppm")):
        png = ppm.with_suffix(".png")
        try:
            from PIL import Image  # type: ignore

            with Image.open(ppm) as img:
                img.convert("RGB").save(png, format="PNG")
        except ImportError:
            w, h, rgb = _read_ppm_rgb(ppm)
            png.write_bytes(_encode_png_rgb(w, h, rgb))
        converted.append(str(png.relative_to(out_dir)))
    return converted


def extract_pose_metadata(out_dir: Path) -> list[str]:
    """Extract per-capture pose metadata from run-fh1-render-test.py result.json into *.pose.json."""
    result_path = out_dir / "result.json"
    if not result_path.is_file():
        return []
    try:
        res = json.loads(result_path.read_text(encoding="utf-8"))
    except Exception:
        return []

    written: list[str] = []
    # Check captures list/dict and top-level vehicle_pose / poses structures.
    captures = res.get("captures") or res.get("shots") or []
    poses_map = res.get("poses") if isinstance(res.get("poses"), dict) else {}
    global_pose = res.get("vehicle_pose") or res.get("final_pose") or res.get("pose")

    if isinstance(captures, list):
        for item in captures:
            if not isinstance(item, dict):
                continue
            name = item.get("name") or item.get("shot") or (Path(item["path"]).stem if item.get("path") else None)
            pose = item.get("pose") or item.get("vehicle_pose") or (poses_map.get(name) if name else None)
            if name and pose:
                payload = {
                    "shot": name,
                    "frame": item.get("frame"),
                    "pose": pose,
                    "camera": item.get("camera"),
                    "source": "result.json",
                }
                p = out_dir / f"{name}.pose.json"
                p.write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")
                written.append(p.name)

    for name, pose in poses_map.items():
        p = out_dir / f"{name}.pose.json"
        if not p.exists():
            p.write_text(json.dumps({"shot": name, "pose": pose, "source": "result.json"}, indent=2) + "\n", encoding="utf-8")
            written.append(p.name)

    if global_pose and not written:
        for png in sorted(out_dir.glob("*.png")):
            p = out_dir / f"{png.stem}.pose.json"
            p.write_text(
                json.dumps({"shot": png.stem, "pose": global_pose, "source": "result.json"}, indent=2) + "\n",
                encoding="utf-8",
            )
            written.append(p.name)
    return written


def extract_maneuver_physics_bin(bin_path: Path, out_dir: Path, hz: int = 60) -> tuple[Path, Path] | None:
    """Fallback maneuver-generic 60 Hz JSONL + initial_body.json extractor for physics-oracle.bin."""
    steps: list[dict[str, Any]] = []
    t = 0.0
    with bin_path.open("rb") as stream:
        while True:
            head = stream.read(_PO_HEADER.size)
            if len(head) < _PO_HEADER.size:
                break
            magic, _, kind, window, tick, frame, dt, _gdt, _body, size, *_ = _PO_HEADER.unpack(head)
            if magic != _PO_MAGIC:
                break
            blob = stream.read(size)
            if len(blob) < size:
                break
            if kind != 0 or window != 0:
                continue
            wheels = [_PO_WHEELS + _PO_STRIDE * w for w in range(4)]
            raw_gear = blob[_PO_DYN + 2240]
            gear = -1 if raw_gear == 0 else (0 if raw_gear >= 9 else int(raw_gear))
            steps.append(
                {
                    "tick": tick,
                    "frame": frame,
                    "t": t,
                    "dt": dt,
                    "pos": struct.unpack_from(">fff", blob, _PO_POSITION),
                    "vel": struct.unpack_from(">fff", blob, _PO_VELOCITY),
                    "axes": [struct.unpack_from(">fff", blob, r) for r in _PO_ROWS],
                    "speed": struct.unpack_from(">f", blob, _PO_DYN + 3128)[0],
                    "rpm": struct.unpack_from(">f", blob, _PO_DYN + 324)[0] * 60.0 / (2.0 * math.pi),
                    "gear": gear,
                    "controls": [struct.unpack_from(">f", blob, _PO_CONTROLS + 4 * i)[0] for i in range(5)],
                    "surface": [int(blob[w + 337]) for w in wheels],
                    "contact": [int(blob[w + 796] != 0) for w in wheels],
                }
            )
            t += abs(dt)

    if len(steps) < 2:
        return None

    # Repair single-step control zero glitches (matches oracle-lap.py).
    for i in range(1, len(steps) - 1):
        for c in range(5):
            a, b, nxt = steps[i - 1]["controls"][c], steps[i]["controls"][c], steps[i + 1]["controls"][c]
            if b == 0.0 and a != 0.0 and nxt != 0.0 and (a > 0) == (nxt > 0):
                steps[i]["controls"][c] = 0.5 * (a + nxt)

    t0 = steps[0]["t"]
    t_end = steps[-1]["t"]
    times = [s["t"] for s in steps]
    jsonl_path = out_dir / "oracle_physics.jsonl"
    init_path = out_dir / "initial_body.json"

    n = int(math.floor((t_end - t0) * hz)) + 1
    with jsonl_path.open("w", encoding="utf-8", newline="\n") as out:
        for k in range(n):
            tk = t0 + k / hz
            i = max(0, min(bisect.bisect_right(times, tk) - 1, len(steps) - 2))
            a, b = steps[i], steps[i + 1]
            u = 0.0 if b["t"] == a["t"] else min(1.0, max(0.0, (tk - a["t"]) / (b["t"] - a["t"])))
            lerp3 = lambda p, q: [round(x + (y - x) * u, 5) for x, y in zip(p, q)]
            pos = lerp3(a["pos"], b["pos"])
            vel = lerp3(a["vel"], b["vel"])
            fwd = lerp3(a["axes"][2], b["axes"][2])
            up = lerp3(a["axes"][1], b["axes"][1])
            spd = a["speed"] + (b["speed"] - a["speed"]) * u
            rpm = a["rpm"] + (b["rpm"] - a["rpm"]) * u
            ctrl = [a["controls"][c] + (b["controls"][c] - a["controls"][c]) * u for c in range(5)]
            near = a if u < 0.5 else b
            rec = {
                "event": "fh1.physics_trace",
                "frame": k,
                "t_s": round(k / hz, 6),
                "x": round(pos[0], 4),
                "y": round(pos[1], 4),
                "z": round(pos[2], 4),
                "vx": round(vel[0], 4),
                "vy": round(vel[1], 4),
                "vz": round(vel[2], 4),
                "speed_mps": round(spd, 4),
                "rpm": round(rpm, 1),
                "gear": near["gear"],
                "gas": round(ctrl[0], 4),
                "brake": round(ctrl[1], 4),
                "steer": round(ctrl[2], 4),
                "clutch": round(ctrl[3], 4),
                "handbrake": round(ctrl[4], 4),
                "yaw_deg": round(math.degrees(math.atan2(fwd[0], fwd[2])), 3),
                "forward": fwd,
                "up": up,
                "surfaces": near["surface"],
                "contact": near["contact"],
                "cars": f"0:CAR:0:{spd:.3f}:{rpm:.0f}:{near['gear']}:{ctrl[0]:.3f}:{ctrl[1]:.3f}:{ctrl[2]:.3f}",
            }
            out.write(json.dumps(rec, separators=(",", ":")) + "\n")

    s0 = steps[0]
    fwd0 = s0["axes"][2]
    init_body = {
        "position": list(s0["pos"]),
        "velocity": list(s0["vel"]),
        "forward": list(fwd0),
        "up": list(s0["axes"][1]),
        "speed_mps": s0["speed"],
        "rpm": s0["rpm"],
        "gear": s0["gear"],
        "yaw_deg": math.degrees(math.atan2(fwd0[0], fwd0[2])),
        "steps_total": len(steps),
        "duration_s": round(t_end - t0, 4),
    }
    init_path.write_text(json.dumps(init_body, indent=2) + "\n", encoding="utf-8")
    return jsonl_path, init_path


def _discover_decoded_xex_image(oracle_repo: Path, explicit: str) -> Path | None:
    if explicit:
        p = expand_path(explicit)
        return p if p.is_file() else None
    candidates = [
        oracle_repo / ".local" / "game" / "tu4-inspect" / "default.bin",
        oracle_repo / ".local" / "game" / "tu4-inspect" / "base.bin",
        oracle_repo / ".local" / "game" / "base" / "default.bin",
        oracle_repo / ".local" / "game" / "v4" / "default.bin",
    ]
    for c in candidates:
        if c.is_file():
            return c
    return None


def _run_profile_export(oracle_repo: Path, run_state_root: Path, out_dir: Path, xex_image: str) -> dict[str, Any]:
    """Invoke horizon1-recomp/tools/re/profile-export.py if present to emit plaintext save artifacts."""
    exporter = oracle_repo / "tools" / "re" / "profile-export.py"
    if not exporter.is_file():
        return {"status": "skipped", "reason": f"exporter not found: {exporter}"}
    if not run_state_root.is_dir():
        return {"status": "skipped", "reason": f"isolated state root missing: {run_state_root}"}

    profiles = sorted((run_state_root / "user").glob("**/ForzaProfile/ForzaProfile")) if (run_state_root / "user").is_dir() else []
    if not profiles:
        return {"status": "skipped", "reason": f"no ForzaProfile found under {run_state_root / 'user'}"}

    profile_dir = profiles[0].parent
    # Locate 16-hex-char XUID folder in the path above ForzaProfile.
    xuid = ""
    for part in profile_dir.parts:
        if len(part) == 16 and all(c in "0123456789abcdefABCDEF" for c in part) and part != "0000000000000000":
            xuid = part
            break
    if not xuid:
        return {"status": "skipped", "reason": f"could not infer 16-hex XUID from {profile_dir}"}

    image = _discover_decoded_xex_image(oracle_repo, xex_image)
    if not image:
        return {"status": "skipped", "reason": "decoded XEX image not found (pass --xex-image <default.bin>)"}

    export_dir = out_dir / "profile_export"
    cmd = [
        sys.executable,
        str(exporter),
        "export",
        str(profile_dir),
        "--image",
        str(image),
        "--xuid",
        xuid,
        "--out",
        str(export_dir),
    ]
    print("[capture-oracle] exporting plaintext profile:", " ".join(cmd))
    res = subprocess.run(cmd, cwd=str(oracle_repo), capture_output=True, text=True)
    if res.returncode != 0:
        return {
            "status": "error",
            "returncode": res.returncode,
            "stderr": res.stderr.strip(),
        }
    return {
        "status": "ok",
        "xuid": xuid,
        "image": str(image),
        "out_dir": str(export_dir),
        "has_body": (export_dir / "ForzaProfile.body").is_file(),
        "has_sqlite": (export_dir / "PlayerDatabase.sqlite").is_file(),
    }


BENIGN_ARCHIVE_MODS = {"zz-archive-patches"}


def _executable_provenance(exe_path: Path | None) -> dict[str, Any]:
    """Compute executable path, UTC mtime, and SHA-256 digest for oracle provenance."""
    if exe_path is None or not exe_path.is_file():
        return {"path": str(exe_path) if exe_path else None, "exists": False, "mtime_utc": None, "sha256": None}
    st = exe_path.stat()
    mtime_utc = datetime.fromtimestamp(st.st_mtime, tz=timezone.utc).isoformat()
    h = hashlib.sha256()
    with exe_path.open("rb") as f:
        while True:
            chunk = f.read(1024 * 1024)
            if not chunk:
                break
            h.update(chunk)
    return {
        "path": str(exe_path.resolve()),
        "exists": True,
        "size_bytes": st.st_size,
        "mtime_utc": mtime_utc,
        "sha256": h.hexdigest(),
    }


def _locate_fh1_executable(cfg: dict[str, Any], out_dir: Path) -> Path | None:
    """Find `pinyon_shift.exe` / `pinyon_shift` from result.json build.directory or games.toml oracle_build_dir."""
    cand_dirs: list[Path] = []
    res_file = out_dir / "result.json"
    if res_file.is_file():
        try:
            rj = json.loads(res_file.read_text(encoding="utf-8"))
            bdir = (rj.get("build") or {}).get("directory")
            if bdir:
                cand_dirs.append(Path(bdir))
        except Exception:
            pass
    if cfg.get("oracle_build_dir"):
        cand_dirs.append(expand_path(cfg["oracle_build_dir"]))
    for d in cand_dirs:
        for name in ("pinyon_shift.exe", "pinyon_shift"):
            p = d / name
            if p.is_file():
                return p
    return None


def _check_result_enabled_mods(out_dir: Path, allow_mods: bool) -> tuple[dict[str, Any], bool]:
    """Inspect `result.json` `config.enabled_mods`; warn/fail on gameplay/camera mods unless `--allow-mods`."""
    res_file = out_dir / "result.json"
    if not res_file.is_file():
        return {"enabled_mods": [], "non_retail_mods": [], "allow_mods": allow_mods, "checked": False}, True
    try:
        rj = json.loads(res_file.read_text(encoding="utf-8"))
    except Exception:
        return {"enabled_mods": [], "non_retail_mods": [], "allow_mods": allow_mods, "checked": False}, True

    raw = (rj.get("config") or {}).get("enabled_mods")
    if raw is None:
        raw = rj.get("enabled_mods")
    if isinstance(raw, str):
        enabled = [m.strip() for m in raw.split(",") if m.strip()]
    elif isinstance(raw, list):
        enabled = [str(m).strip() for m in raw if str(m).strip()]
    else:
        enabled = []

    non_retail = [m for m in enabled if m.lower() not in BENIGN_ARCHIVE_MODS]
    info: dict[str, Any] = {
        "checked": True,
        "enabled_mods": enabled,
        "non_retail_mods": non_retail,
        "allow_mods": allow_mods,
    }
    if non_retail:
        joined = ", ".join(non_retail)
        if allow_mods:
            print(
                f"[capture-oracle] WARNING: non-retail oracle mod(s) active ({joined}); proceeding due to --allow-mods.",
                file=sys.stderr,
            )
            return info, True
        err = f"non-retail oracle mod(s) active in result.json config.enabled_mods ({joined}); disable mods or pass --allow-mods"
        info["provenance_error"] = err
        print(f"[capture-oracle] PROVENANCE ERROR: {err}", file=sys.stderr)
        return info, False
    return info, True


def run_fh1_oracle(cfg: dict[str, Any], args: argparse.Namespace, out_dir: Path) -> int:
    oracle_repo = expand_path(cfg["oracle_repo"])
    runner = expand_path(cfg["oracle_runner"])
    if not runner.is_file():
        sys.exit(f"FH1 oracle runner not found: {runner}")

    if args.list_seeds:
        seeds_dir = oracle_repo / ".local" / "render-seeds"
        routes_dir = oracle_repo / "config" / "render-tests"
        print("Available FH1 render seeds:")
        if seeds_dir.is_dir():
            for p in sorted(seeds_dir.iterdir()):
                print(f"  {p}")
        print("Available FH1 .fh1test routes:")
        if routes_dir.is_dir():
            for p in sorted(routes_dir.glob("*.fh1test")):
                print(f"  {p}")
        return 0

    if not args.route or not args.seed:
        sys.exit("FH1 oracle capture requires --route <.fh1test> and --seed <render-seed-dir>")

    run_state_root = out_dir.with_name(f"{out_dir.name}.state")
    # Never create out_dir before run-fh1-render-test.py (it enforces non-existence!).
    out_dir.parent.mkdir(parents=True, exist_ok=True)
    _clean_stale_output(out_dir, run_state_root, overwrite=args.overwrite)

    cmd = [
        sys.executable,
        str(runner),
        str(expand_path(args.route)),
        "--state-root",
        str(expand_path(args.seed)),
        "--output",
        str(out_dir),
        "--hidden",
        "--no-performance-gate",
    ]
    extra = [a for a in (args.extra or []) if a != "--"]
    if not any(a in ("--baseline-dir", "--record-baseline") for a in extra):
        cmd.append("--record-baseline")
    build_dir_raw = cfg.get("oracle_build_dir", "")
    if build_dir_raw and not any(a.startswith("--build-directory") for a in extra):
        build_dir = expand_path(build_dir_raw)
        if build_dir.is_dir():
            cmd.extend(["--build-directory", str(build_dir)])
    if args.suite == "physics":
        if not any("pinyon_shift_physics_oracle" in a for a in extra):
            cmd.append("--game-argument=--pinyon_shift_physics_oracle=true")
        if not any("pinyon_shift_physics_trace" in a for a in extra):
            cmd.append("--game-argument=--pinyon_shift_physics_trace=6")
    if args.timeout and not any(a.startswith("--timeout") for a in extra):
        cmd.extend(["--timeout", str(args.timeout)])
    cmd.extend(extra)

    print("[capture-oracle] executing:", " ".join(cmd))
    res = subprocess.run(cmd, cwd=str(oracle_repo))

    post_steps: dict[str, Any] = {}
    if out_dir.is_dir():
        if args.suite in ("render", "ui"):
            converted = convert_ppms_to_png(out_dir)
            poses = extract_pose_metadata(out_dir)
            post_steps["ppm_to_png"] = converted
            post_steps["pose_files"] = poses
            if converted:
                print(f"[capture-oracle] converted {len(converted)} PPM capture(s) to PNG")
            if poses:
                print(f"[capture-oracle] extracted {len(poses)} pose metadata file(s)")

        if args.suite == "physics":
            po_bin = out_dir / "physics-oracle.bin"
            if po_bin.is_file():
                oracle_lap = oracle_repo / "tools" / "re" / "oracle-lap.py"
                lap_ok = False
                if oracle_lap.is_file():
                    lap_cmd = [sys.executable, str(oracle_lap), str(out_dir), "--output", str(out_dir)]
                    print("[capture-oracle] running oracle-lap.py:", " ".join(lap_cmd))
                    lap_res = subprocess.run(lap_cmd, cwd=str(oracle_repo), capture_output=True, text=True)
                    if lap_res.returncode == 0 and (out_dir / "lap.jsonl").is_file():
                        lap_ok = True
                        post_steps["physics_extract"] = {"tool": "oracle-lap.py", "output": "lap.jsonl"}
                    else:
                        post_steps["oracle_lap_note"] = (lap_res.stderr or lap_res.stdout).strip()[:300]
                if not lap_ok:
                    extracted = extract_maneuver_physics_bin(po_bin, out_dir)
                    if extracted:
                        post_steps["physics_extract"] = {
                            "tool": "maneuver_extractor",
                            "jsonl": extracted[0].name,
                            "initial_body": extracted[1].name,
                        }
                        print(f"[capture-oracle] extracted maneuver telemetry -> {extracted[0]}")
            else:
                res_file = out_dir / "result.json"
                if res_file.is_file():
                    try:
                        ev_log = Path(json.loads(res_file.read_text(encoding="utf-8")).get("event_log", ""))
                        if ev_log.is_file():
                            dst = out_dir / "physics_trace.jsonl"
                            shutil.copy2(ev_log, dst)
                            post_steps["physics_extract"] = {"tool": "event_log_copy", "jsonl": dst.name}
                    except Exception:
                        pass

        if args.suite == "gameplay":
            post_steps["profile_export"] = _run_profile_export(oracle_repo, run_state_root, out_dir, args.xex_image)

        exe_prov = _executable_provenance(_locate_fh1_executable(cfg, out_dir))
        mod_check, mods_ok = _check_result_enabled_mods(out_dir, allow_mods=bool(getattr(args, "allow_mods", False)))

        meta = {
            "game": "fh1",
            "suite": args.suite,
            "oracle": "pinyon_shift",
            "oracle_executable": exe_prov,
            "mods_provenance": mod_check,
            "route": str(args.route),
            "seed": str(args.seed),
            "returncode": res.returncode,
            "post_steps": post_steps,
            "captured_at": datetime.now(timezone.utc).isoformat(),
        }
        (out_dir / "oracle_meta.json").write_text(json.dumps(meta, indent=2) + "\n", encoding="utf-8")
        if not mods_ok:
            return 3

    return res.returncode


def _xenia_supports_automation(xenia_bin: str) -> tuple[bool, str]:
    """Verify whether the Xenia binary exposes scripted parity automation flags."""
    try:
        probe = subprocess.run([xenia_bin, "--help"], capture_output=True, text=True, timeout=10)
        help_text = (probe.stdout or "") + "\n" + (probe.stderr or "")
    except Exception as exc:
        return False, f"failed to query `{xenia_bin} --help`: {exc}"

    required_tokens = ("--parity-script", "--parity_script", "--input_script")
    if any(tok in help_text for tok in required_tokens):
        return True, "scripted automation flag detected"
    return (
        False,
        "Stock Xenia lacks scripted input/capture automation flags (--parity-script / --input_script) "
        "and hangs indefinitely under --headless=true. Provide a parity-instrumented Xenia build or "
        "pass --allow-unscripted-xenia with an explicit --timeout to capture a bounded boot test.",
    )


def run_xenia_oracle(cfg: dict[str, Any], args: argparse.Namespace, out_dir: Path) -> int:
    xenia_bin = os.environ.get("XENIA_CANARY_BIN") or shutil.which("xenia_canary") or shutil.which("xenia_edge")
    if not xenia_bin:
        print(
            "[capture-oracle] Xenia Edge/Canary binary not found. Set XENIA_CANARY_BIN=/path/to/xenia_canary.exe "
            "or put xenia_canary/xenia_edge on PATH.",
            file=sys.stderr,
        )
        return 2
    if not args.xex:
        print("[capture-oracle] Xenia oracle capture requires --xex <path-to-default.xex-or-iso>", file=sys.stderr)
        return 2
    if not args.timeout or args.timeout <= 0:
        print("[capture-oracle] Xenia oracle capture requires a positive --timeout <seconds>.", file=sys.stderr)
        return 2

    supported, reason = _xenia_supports_automation(xenia_bin)
    if not supported and not args.allow_unscripted_xenia:
        print(f"[capture-oracle] Xenia automation preflight FAILED: {reason}", file=sys.stderr)
        return 2

    out_dir.parent.mkdir(parents=True, exist_ok=True)
    _clean_stale_output(out_dir, out_dir.with_name(f"{out_dir.name}.state"), overwrite=args.overwrite)
    out_dir.mkdir(parents=True, exist_ok=True)

    cmd = [
        xenia_bin,
        str(expand_path(args.xex)),
        "--headless=true",
        f"--log_file={out_dir / 'xenia.log'}",
    ]
    if args.route and supported:
        cmd.append(f"--parity-script={expand_path(args.route)}")
    extra = [a for a in (args.extra or []) if a != "--"]
    cmd.extend(extra)

    print(f"[capture-oracle] executing (timeout={args.timeout}s):", " ".join(cmd))
    timed_out = False
    try:
        res = subprocess.run(cmd, timeout=args.timeout)
        rc = res.returncode
    except subprocess.TimeoutExpired:
        timed_out = True
        rc = 124
        print(f"[capture-oracle] Xenia oracle timed out after {args.timeout}s", file=sys.stderr)

    meta = {
        "game": args.game,
        "suite": args.suite,
        "oracle": Path(xenia_bin).name,
        "oracle_executable": _executable_provenance(Path(xenia_bin)),
        "xex": str(args.xex),
        "timeout_s": args.timeout,
        "timed_out": timed_out,
        "returncode": rc,
        "captured_at": datetime.now(timezone.utc).isoformat(),
    }
    (out_dir / "oracle_meta.json").write_text(json.dumps(meta, indent=2) + "\n", encoding="utf-8")
    return rc


def main() -> None:
    parser = argparse.ArgumentParser(description="SPVA multi-game Oracle Capture Driver.")
    parser.add_argument("--game", default="fh1", choices=["fh1", "fh2", "fm3", "fm4"])
    parser.add_argument("--suite", default="render", choices=["ui", "render", "physics", "gameplay", "audio"])
    parser.add_argument("--name", default="run", help="Capture folder name under .local/truth/<game>/oracles/<suite>/")
    parser.add_argument("--route", default="", help="Scripted input route (.fh1test / .shreplay)")
    parser.add_argument("--seed", default="", help="Pinned read-only save seed directory")
    parser.add_argument("--xex", default="", help="Executable/ISO path for Xenia oracle")
    parser.add_argument("--xex-image", default="", help="Decoded base/v4 XEX image for gameplay profile decryption")
    parser.add_argument("--overwrite", action="store_true", help="Clean existing capture directory and .state dir before running")
    parser.add_argument("--timeout", type=int, default=300, help="Explicit timeout in seconds (required for Xenia)")
    parser.add_argument("--allow-unscripted-xenia", action="store_true", help="Allow bounded unscripted Xenia smoke run")
    parser.add_argument(
        "--allow-mods",
        action="store_true",
        help="Allow non-retail oracle mods (e.g. immersive_camera) in result.json config.enabled_mods without failing",
    )
    parser.add_argument("--list-seeds", action="store_true")
    parser.add_argument("extra", nargs=argparse.REMAINDER)
    args = parser.parse_args()

    reg = tomllib.loads(GAMES_TOML.read_text(encoding="utf-8"))
    cfg = reg["games"][args.game]
    out_dir = ROOT / ".local" / "truth" / args.game / "oracles" / args.suite / args.name

    if args.game == "fh1":
        sys.exit(run_fh1_oracle(cfg, args, out_dir))
    elif cfg.get("oracle_kind") == "xenia":
        sys.exit(run_xenia_oracle(cfg, args, out_dir))
    else:
        oracle_repo = expand_path(cfg.get("oracle_repo", ""))
        runner_raw = cfg.get("oracle_runner", "")
        if not runner_raw:
            print(
                f"[capture-oracle] ERROR: No `oracle_runner` configured for '{args.game}' in parity/games.toml "
                f"(oracle_repo={oracle_repo}, exists={oracle_repo.is_dir()}). "
                f"Wire the title's headless test driver path under [games.{args.game}].oracle_runner before capturing.",
                file=sys.stderr,
            )
            sys.exit(2)
        runner = expand_path(runner_raw)
        if not runner.is_file():
            print(f"[capture-oracle] ERROR: Configured oracle_runner not found for '{args.game}': {runner}", file=sys.stderr)
            sys.exit(2)
        if not args.route or not args.seed:
            print(f"[capture-oracle] ERROR: '{args.game}' capture requires --route and --seed", file=sys.stderr)
            sys.exit(2)
        out_dir.parent.mkdir(parents=True, exist_ok=True)
        _clean_stale_output(out_dir, out_dir.with_name(f"{out_dir.name}.state"), overwrite=args.overwrite)
        cmd = [
            sys.executable,
            str(runner),
            str(expand_path(args.route)),
            "--state-root",
            str(expand_path(args.seed)),
            "--output",
            str(out_dir),
            "--hidden",
            "--no-performance-gate",
            *[a for a in (args.extra or []) if a != "--"],
        ]
        print("[capture-oracle] executing:", " ".join(cmd))
        res = subprocess.run(cmd, cwd=str(oracle_repo) if oracle_repo.is_dir() else None)
        sys.exit(res.returncode)


if __name__ == "__main__":
    main()
