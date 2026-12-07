# Main Project Goal: Modular Multi-Game Racing Engine & 1:1 FH2 Oracle Parity

**Status:** Active Main Goal — **Wave 0 / Phase 1 Complete**; ready for **Phase 2 (`lavender_shift.exe` Side-by-Side Parity Harness)** (replaces `PORT_FH2_360.md`, `FH2_P4_P5_P6_ARCH_PLAN.md`, `PARITY_V2_AND_FTUE_30MIN_PLAN.md`, and `MULTI_GAME_BACKLOG.md`)
**Primary Target:** Forza Horizon 2 (Xbox 360, `4D530AA4`) 1:1 playable port against the live recomp oracle (`lavender_shift.exe`)
**Engine Principle:** `shift-engine` is a general-purpose multi-game racing engine (originally derived from the FH1 open re-implementation). Shared racing-game systems (ONE global renderer, ONE audio host + SFX engine, ONE FMV player, ONE UI4 runtime + shared screens suite, and ONE core drive/simulation/rewind loop) live in reusable core/runtime modules; game-specific content, flows, UI bindings, and career rules live strictly under `games/<title>/` and `apps/carview/titles/<title>/`. **FH1, FH2, FM3, FM4, and Demo Arcade all converge onto this single shared engine** (see [WAVE0_ENGINE_CLEANUP_PLAN.md](WAVE0_ENGINE_CLEANUP_PLAN.md)).

---

## Why This Reset Is Required

Audit of the current codebase and parity harness identified two root causes blocking real playability:

1. **Parity tooling still validates itself instead of the retail game.**
   - Current FTUE scripts (`config/ftue/fh2_first30_m*.shftue`) use `jump_stage` and self-triggering `trigger_event` commands (`finish_race`, `bonus_board`, `speed_trap`, `perk`, `save`) inside a separate headless loop (`ftue_script_runner.cpp`) that never executes the live SDL loop and compares **zero** frames, audio, UI screens, or saves against `lavender_shift.exe`.
   - Static registry counts (`p1_coverage = 100%`, `p2_code_trace = 100%`) remain green even when the game is unplayable, while real behavioral metrics show the gap (`P4 MS-SSIM = 0.57`, `P5 UI SSIM = 0.58`, `P6 audio envelope corr = 0.124`).
   - Fallback decoders (e.g. `render_cinema_presentation_frame()` synthetic byte-visualizer in `libs/audio/src/video_decoder.cpp` with zero FMV audio) silently return success instead of hard-failing.

2. **FH2 is trapped inside a 10,427-LOC viewer monolith (`apps/carview/multi_game_boot.cpp`).**
   - `multi_game_boot.cpp` mixes shared rendering/audio/physics/UI infrastructure with ~4,000 LOC of FH2-only logic inside a single 7,600-LOC function (`run_multi_game_drive`).
   - Live gameplay actions (`request_car_swap`, `request_coastal_spawn`, `is_blocking_driving()`, real race finish detection) are unwired in the live loop.
   - FH2 duplicates broken copies of systems FH1 already solved cleanly (e.g., FH1's real FFmpeg `FmvPlayer` with WMV9/VC-1 + WMA Pro audio + `.def` language tracks + subtitles, and real Anark `SceneScreen` / `SceneTimeline` UI4 execution).

---

## Hard Non-Negotiable Rules Going Forward

1. **Zero self-referential test theater:** No `jump_stage`, no `trigger_event`, no headless-only parity simulation forks, no synthetic FMV bars, no paper-checklist headline inflation.
2. **Oracle-first verification:** Every slice is verified by feeding the **exact same real XInput controller timeline** into both `lavender_shift.exe` (via `Local\FH2OraclePad`) and live `carview.exe`, diffing synchronized frames, live speaker WAVs, UI4 trees, telemetry, and saves side by side.
3. **One vertical slice to true 1:1 parity before moving on:** Never start Slice `N+1` while Slice `N` fails visual, audio, UI, or interactive parity against `lavender_shift.exe`.
4. **Zero growth on monoliths:** Dismantle `multi_game_boot.cpp` into focused `<750 LOC` translation units (`<= 400 LOC` headers, `<= 120 LOC` functions) and tighten `config/code-quality-baseline.json` at every step until `multi_game_boot.cpp` graduates completely.
5. **FH1 stays untouched and green:** Never regress FH1's existing runtime or tests.

---

## Phase 1 — Dismantle `multi_game_boot.cpp` into Shared Engine + Per-Game Hooks *(Complete — Wave 0)*

Completed in Wave 0 ([WAVE0_ENGINE_CLEANUP_PLAN.md](WAVE0_ENGINE_CLEANUP_PLAN.md)): `apps/carview/multi_game_boot.{h,cpp}` and all parallel `multi_game_*` files are deleted, `apps/carview/showroom_main.cpp` (32 LOC) dispatches every title through `run_game_session(app, *mod)`, and the codebase now follows the converged module layout:

### 1.1 Shared Racing Engine Modules (`apps/carview/{render,audio,fmv,ui,screens,runtime}/`)
| Subsystem | Converged Modules (all `<= 750 LOC`, `Q015`-clean) |
| --- | --- |
| `runtime/` | `game_session_director.h` (`ITitleSessionDirector` + `TitleSessionCaps`), `game_session_systems.h`, `game_session.{h,cpp}` split across `game_session_{init,world,vehicles,sim,shell,render,input,loop}.cpp`, `camera_rig.*`, `control_mapper.*`, `replay_rewind.*`, `parity_headless.*`, `session_hud.*`, `session_post.*`, `preset_config.*`, `asset_audit.*`. |
| `render/` | `scene_host.*`, `showroom_camera.*`, `render_depth.*`, `world_lights.*`, `procedural_vfx.*`, `cockpit_gauge_quad.*`, `color_grading.*`, `texture_swizzle.*`. |
| `audio/` & `fmv/` | `vfs_audio_host.*`, `vfs_engine_bank_loader.*`, `vfs_fmv_runner.*`, `fmv_player_core.cpp` (real WMV9/MF + WMA Pro audio, zero synthetic fallback via `Q016`). |
| `ui/` & `screens/` | `ui4_atlas.*`, `ui4_scene_emitter.*`, `ui4_scene_host.*`, `ui4_overlay_screens.*`, `shell_host.*`, `photo_mode_session.*`. |

### 1.2 Per-Title Directors (`apps/carview/titles/<title>/` + `games/<title>/`)
- `titles/shared/title_director_registry.cpp` — Sole `game_id` factory mapping every title to its `ITitleSessionDirector`.
- `titles/fh2/fh2_director.{h,cpp}` (`fh2_director_{init,world,events,shell,sim,input,render}.cpp`), `fh2_retail_*`, `fh2_road_*`, `fh2_ftue_screens.*`, `fh2_audio_adapter.*`, `fh2_parity_hooks.*` — All `Fh2FlowActions` outputs (`request_car_swap`, `request_coastal_spawn`, `is_blocking_driving()`, `request_fmv_vpath`, real `RaceDirector` finish/position) wired live; self-faking `jump_stage`/`trigger_event` directives removed and blocked by `Q016`.
- `titles/fh1/`, `titles/fm3/`, `titles/fm4/`, `titles/demo_arcade/` — Isolated per-title directors (including FM4 Autovista under `titles/fm4/`).

**Phase 1 Done Gate (All Met):**
- `multi_game_boot.{h,cpp}` and all `multi_game_*` files deleted (`0` remain); `config/code-quality-baseline.json` tightened from `400` to `373` files.
- All shared `apps/carview/{render,audio,fmv,ui,screens,runtime}/` units pass `check-code-quality.py --self-test --ci --verify-baseline origin/main` with `Q013`–`Q017` active.
- Real WMV9 + WMA Pro FMV (`Forza_Intro.wmv` 1280×720 30fps `audio=1`) verified in live FH2 cold boot (`fh2_first30_m0.shftue`: `4/4` assertions passed, `0` errors).
- Full non-corpus CTest suite at **105/105 (100% green)** across FH1, FH2, FM3, FM4, and launcher targets.

---

## Phase 2 — Real Oracle-vs-Shift Side-by-Side Parity Harness

Build `tools/parity/compare-live-session.py` using the live recomp oracle in `.local/truth/fh2/oracle-bin/` (`lavender_shift.exe`, `xinput1_4.dll`, `wasapi_pid_capture.exe`):

1. **Unified Input Timeline (`.xpad.json`):** Pure timestamped Xbox 360 XInput frames (`buttons`, `lt`, `rt`, `lx`, `ly`, `rx`, `ry`) — **zero `jump_stage`, zero `trigger_event`**.
2. **Dual Live Execution:**
   - **Oracle Run:** Launches `lavender_shift.exe` from a clean pinned seed, injects inputs via `Local\FH2OraclePad`, records frames at every checkpoint + continuous stereo WAV via `wasapi_pid_capture.exe` + memory telemetry + post-run save.
   - **Shift Run:** Launches **live windowed `carview.exe`** from the identical seed, injects the exact same XInput stream inside `runtime_live_loop.cpp`, records frames at matching timestamps + continuous stereo WAV via live `sdl_audio_callback` PCM tap + UI4 tree JSON + telemetry + post-run save.
3. **Side-by-Side Report (`report.html` + `session_parity.json`):**
   - Visual filmstrip showing **Oracle vs Shift + pixel diff heatmap** at every checkpoint.
   - Playable side-by-side **Oracle vs Shift WAV audio** with LUFS, 10-octave spectral delta, centroid error, and envelope correlation.
   - Physics pose/speed/camera divergence curves & binary save diff.
   - **Hard-fail triggers:** Any synthetic/fallback video frame, silent/missing FMV or engine audio, missing UI4 scene, car overlap, fallback texture, or visual/audio/physics threshold miss fails the slice immediately.
4. **Honest Scorecard:** Remove static P1/P2 registry counts from headline percentages; headline parity reflects **verified live Oracle-vs-Shift slice pass rate + behavioral P3/P4/P5/P6 metrics**.

**Phase 2 Done Gate:**
- `compare-live-session.py` runs end-to-end on Slice 0 against `lavender_shift.exe` and produces an honest, visual side-by-side `report.html` showing every remaining mismatch clearly.

---

## Phase 3 — 1:1 FH2 Vertical Slices Against `lavender_shift.exe`

Each slice is iterated against `compare-live-session.py` until Oracle and Shift match visually, audibly, and interactively before moving to the next slice:

| Slice | Gameplay Span | 1:1 Parity Requirements |
| --- | --- | --- |
| **Slice 0** | Cold Boot → Splash FMVs → Title Screen → `ToneVideo.wmv` → Loading | Real FFmpeg WMV9+WMA Pro playback (`Forza_Intro.wmv`, `ToneVideo.wmv`), real Anark UI4 `e3_startscreen` + `PressStart.wmv` backdrop + theme music, real `2_c_ini_loading` UI4 + tips, identical button transitions. |
| **Slice 1** | Huracán Coastal Arrival Drive → Nice Festival → `FestivalArrive.wmv` | Exact Cote d'Azur spawn pose, `LAM_Huracan_15` geometry/materials/paint/exhaust audio, lighting/sky/foliage/road/camera/handling matching `lavender_shift.exe`, Ben VO + Horizon Pulse cue, real arrival trigger into `FestivalArrive.wmv`. |
| **Slice 2** | Festival Hub + 3-Car Starter Picker + Real Car Swap + Save | Real Anark UI4 starter picker + 3D showroom camera/lighting, real live swap into chosen starter (`CHE_CamaroSS_69` / `BMW_Z4_11` / `TOY_SupraRZ_98`), real profile save write matching retail format. |
| **Slice 3** | Road Trip Convoy → Championship Race 1 → Podium / CR / XP / Save | Real `Anthem.nav` GPS route + Drivatar convoy to Castelletto, real `gamedb.slt` 12-car Championship event (grid, countdown, checkpoints, AI pack, finish, podium UI4, CR/XP/wristband payout, save). |
| **Slice 4** | Freeroam Core Loop (First 30 Min Complete) | Pause menu, World Map + Fast Travel, Garage/Autoshow/Upgrades, real physical Bonus Board smash, real Speed Trap camera flash & PB, Perk unlock, clean exit + reload continuity verified against `lavender_shift.exe`. |

---

## Immediate Execution Order

1. **Done (Wave 0):** Phase 1 — `multi_game_boot.{h,cpp}` and all parallel `multi_game_*` files retired into `apps/carview/{render,audio,fmv,ui,screens,runtime}/` + `apps/carview/titles/<id>/`, `Q013`–`Q017` enforced, FH2 cold-boot FMV & `Fh2FlowActions` wired live, and full CTest suite green (`105/105`).
2. **Now (Wave 1):** Phase 2 — Build `tools/parity/compare-live-session.py` driving `lavender_shift.exe` and live `carview.exe` from the exact same XInput script.
3. **Next:** Grind **Slice 0 → Slice 1 → Slice 2 → Slice 3 → Slice 4** strictly one by one against `lavender_shift.exe`.
