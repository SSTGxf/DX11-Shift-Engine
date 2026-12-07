# Main Project Goal: Modular Multi-Game Racing Engine & 1:1 FH2 Oracle Parity

**Status:** Active Main Goal (replaces `PORT_FH2_360.md`, `FH2_P4_P5_P6_ARCH_PLAN.md`, `PARITY_V2_AND_FTUE_30MIN_PLAN.md`, and `MULTI_GAME_BACKLOG.md`)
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

## Phase 1 — Dismantle `multi_game_boot.cpp` into Shared Engine + Per-Game Hooks

Decompose `apps/carview/multi_game_boot.cpp` (10,427 LOC → `<250 LOC` thin entry dispatcher) into clean, reusable racing-engine modules plus isolated game hooks:

### 1.1 Shared Racing Engine Modules (`apps/carview/runtime_*.{h,cpp}`)
| Module | Responsibility |
| --- | --- |
| `runtime_game_hooks.h` | Polymorphic `IGameRuntimeHooks` (`on_boot`, `on_input`, `on_tick`, `on_render_ui`, `on_car_swap`, `on_race_finish`, `on_save`) implemented cleanly per title (`games/fh2/`, `games/fm3/`, `games/fm4/`, future titles). |
| `runtime_session.{h,cpp}` | `GameRuntimeSession` owning VFS, `IRacingCatalog`, `IWorldBackend`, `ISkyLightingModel`, `Renderer`, `MultiGameGpuHost`, vehicles, `RaceDirector`, audio host/bridge, `MultiGameUi4Host`, and **shared FFmpeg `FmvPlayer`** (real WMV9/VC-1 + WMA Pro audio + `.def` + subtitles — zero synthetic byte visualizer). |
| `runtime_world_loader.{h,cpp}` | Shared VFS mount, catalog/string-table init, world/sky/GPU/car upload, and real live car/track/hub hot-swap (`swap_player_car`, `teleport_player_spawn`). |
| `runtime_post_and_sky.{h,cpp}` | Shared ToD, color LUT loading, sun view projection, and post-processing calibration (`build_multi_game_post_settings`, `try_load_track_lut_from_vfs`). |
| `runtime_vfx_and_rewind.{h,cpp}` | Shared tyre smoke/dust/sparks/backfire VFX library, multi-car OBB contacts, and 15 s multi-car Rewind/Replay. |
| `runtime_hud_composer.{h,cpp}` | Shared GPU HUD compositor (mirror, minimap, standings, telemetry, radio/VO bar) delegating title-specific HUD/UI chrome to `IGameRuntimeHooks`. |
| `runtime_live_loop.{h,cpp}` | Single unified live SDL3 window/input/sim/render loop supporting both real controllers and live `Local\FH2OraclePad` / scripted XInput injection (eliminating headless-only divergence). |

### 1.2 FH2-Specific Runtime Modules (`games/fh2/` + `apps/carview/fh2_*.{h,cpp}`)
- `fh2_mode_director.{h,cpp}` — Extracts the ~4,000 LOC of FH2-only Road Trip, Championship, Bucket List, H2H, Car Meet, Barn Finds, Speed Traps, Bonus Boards, Skill Chains, GPS ribbon & checkpoints out of `multi_game_boot.cpp`.
- `fh2_boot_sequence.{h,cpp}` — Real live FH2 boot & campaign controller using shared FFmpeg `FmvPlayer` (with audio!), wiring `request_car_swap`, `request_coastal_spawn`, `is_blocking_driving()`, and real `RaceDirector` finish triggers into `GameRuntimeSession`.
- `fh2_ui4_screens.{h,cpp}` — Real disc Anark UI4 scene execution (`SceneScreen` / `SceneTimeline` / `AnarkUiRuntime`) replacing hand-coded rectangle mockups screen by screen.

**Phase 1 Done Gate:**
- `multi_game_boot.cpp` is `<250 LOC` and graduated off `config/code-quality-baseline.json`.
- All shared `runtime_*` and `fh2_*` units are `<= 750 LOC` (`<= 120 LOC` per function) and pass `check-code-quality.py --ci --verify-baseline origin/main`.
- Real WMV9 + WMA Pro FMV audio plays in live FH2 boot (synthetic visualizer removed from passing).
- All live FH2 flow actions (`request_car_swap`, `request_coastal_spawn`, `is_blocking_driving`, race finish) execute for real inside `runtime_live_loop.cpp`.
- All FH1, FH2, FM3, FM4, and launcher CTests pass with zero regressions.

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

1. **Now:** Phase 1.1 & 1.2 — Extract shared `runtime_*` modules + `fh2_*` modules out of `multi_game_boot.cpp` in clean incremental commits (keeping build & CTests green on every commit), wire real FFmpeg `FmvPlayer` and fix live `Fh2BootFlowHost` actions.
2. **Next:** Phase 2 — Build `tools/parity/compare-live-session.py` driving `lavender_shift.exe` and live `carview.exe` from the exact same XInput script.
3. **Then:** Grind **Slice 0 → Slice 1 → Slice 2 → Slice 3 → Slice 4** strictly one by one against `lavender_shift.exe`.
