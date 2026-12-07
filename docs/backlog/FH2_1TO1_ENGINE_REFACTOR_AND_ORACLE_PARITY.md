# Main Project Goal: Modular Multi-Game Racing Engine & 1:1 FH2 Oracle Parity

**Status:** Active Main Goal — **Wave 0 (Phase 1), Wave 1 (Phase 2), Wave 2 (Slice 0), and Wave 3 (Slice 1) Complete**; ready for **Slice 2 (Festival Hub + 3-Car Starter Picker + Real Car Swap + Save)** (replaces `PORT_FH2_360.md`, `FH2_P4_P5_P6_ARCH_PLAN.md`, `PARITY_V2_AND_FTUE_30MIN_PLAN.md`, and `MULTI_GAME_BACKLOG.md`)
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

## Phase 2 — Real Oracle-vs-Shift Side-by-Side Parity Harness *(Complete — Wave 1)*

Built and verified end-to-end against `.local/truth/fh2/oracle-bin/` (`lavender_shift.exe`, `xinput1_4.dll`, `wasapi_pid_capture.exe`):

1. **Unified Input Timeline (`.xpad.json`):** Pure timestamped Xbox 360 XInput frames (`buttons`, `lt`, `rt`, `lx`, `ly`, `rx`, `ry`) validated by `tools/parity/compare-live-session.py` — **zero `jump_stage`, zero `trigger_event`**. First slice timeline: `config/parity/slice0_cold_boot.xpad.json`.
2. **Dual Live Execution (`apps/carview/runtime/oracle_pad_source.{h,cpp}` + `live_telemetry_writer.{h,cpp}` + `tools/parity/compare-live-session.py`):**
   - **Oracle Run:** Launches `lavender_shift.exe` from a clean pinned seed, injects inputs via `Local\FH2OraclePad` (16-byte `<IHBBhhhh`), captures client-area PNG frames at every checkpoint + continuous stereo 48 kHz WAV via `wasapi_pid_capture.exe`.
   - **Shift Run:** Launches **live windowed `carview.exe`** (`SHIFT_ORACLE_PAD=1`, `--audio-tap`, `--physics-jsonl`), injects the exact same `Local\FH2OraclePad` stream inside `game_session_loop.cpp` / `game_session_input.cpp`, captures client-area PNG frames at matching timestamps + continuous stereo WAV via `wasapi_pid_capture.exe` (plus SDL audio tap) + per-frame live telemetry JSONL (`2,790` frames on Slice 0).
3. **Side-by-Side Report (`report.html` + `session_parity.json` + `parity/fh2/live_slices.json`):**
   - Visual filmstrip showing **Oracle vs Shift + pixel diff heatmap** at every checkpoint (`MS-SSIM`, `SSIM`, `CIELAB ΔE00`, `PSNR`).
   - Playable side-by-side **Oracle vs Shift WAV audio** with LUFS, RMS dBFS, 10-octave spectral delta, centroid error, onset delta, and envelope correlation.
   - **Hard-fail triggers:** Black/missing frames, silent/missing audio, process crashes, or visual/audio gate misses fail the slice immediately.
4. **Honest Scorecard (`tools/parity/scorecard.py`):** Static P1/P2 registry counts removed from `overall_measured_pct` and `headline_pct`; headline parity reflects behavioral P3–P6 + `parity/<game>/live_slices.json` live pass rate (`scorecard.py --game fh2` now honestly reports **`BROKEN_STABILITY — Headline: 37.84%`** instead of the old ~82% inflated average).

**Phase 2 Done Gate (Met — Slice 0 Baseline Recorded):**
- `compare-live-session.py --timeline config/parity/slice0_cold_boot.xpad.json --record-slice` ran cleanly end-to-end against both `lavender_shift.exe` (booted 4.61s) and live `carview.exe` (booted 2.21s) with 0 crashes, producing `.local/truth/fh2/reports/live_sessions/slice0_cold_boot/report.html` and recording `parity/fh2/live_slices.json`.
- Honest Slice 0 baseline mismatches exposed for Phase 3 to fix: `mean_ms_ssim=0.2861`, `mean_delta_e00=26.44`, `audio_score=40.55%` (`lufs_delta=+4.16 dB`, `envelope_corr=0.0`, `max_oct_band_delta=18.13 dB`), `hard_fails=2` (`cp01_boot_splash` black `luma=0.0` while Oracle already displays `FORZA HORIZON 2 / PRESS START`; `cp04_loading` black `luma=0.08`), plus visible text overlap on Shift's `"DESTINATION HUBS"` loading card (`cp05_arrival_ready`).

---

## Phase 3 — 1:1 FH2 Vertical Slices Against `lavender_shift.exe`

Each slice is iterated against `compare-live-session.py` until Oracle and Shift match visually, audibly, and interactively before moving to the next slice:

| Slice | Gameplay Span | 1:1 Parity Requirements |
| --- | --- | --- |
| **Slice 0** *(PASS — Wave 2)* | Cold Boot → Title Screen (`PressStart.wmv` + `120_P_PRE_SPLASH`) → Video Calibration → Controller Loading (`H_CONTROLLER_LOADING_SCREEN`) → `ToneVideo.wmv` | **Verified live against `lavender_shift.exe` (`0` hard fails, `0` gate fails):** `mean_ms_ssim=0.7683` (`cp01≈0.97`, `cp03≈0.97`), `mean_delta_e00=9.17`, `audio_lufs_delta=0.154 dB`, `audio_envelope_corr=0.8753` (`±500 ms` lag-aligned), real looping `PressStart.wmv` + `ToneVideo.wmv` WMA Pro audio at `-4.2 dB` bus gain with zero engine/radio leakage, `120_P_PRE_SPLASH` `FORZA HORIZON 2 / PRESS START`, first-boot `VIDEO` calibration, `H_CONTROLLER_LOADING_SCREEN` + spinner, and `2_C_INI_LOADING` text-overlap fix. |
| **Slice 1** *(PASS — Wave 3)* | Huracán Coastal Arrival Drive (`Castelletto` waterfront rolling arrival → manual RT drive) | **Verified live against `lavender_shift.exe` (`0` hard fails, `0` gate fails, `2/2` live slices passing):** `mean_ms_ssim=0.4670` (`cp01=0.9423`, `cp02=0.7136`, dynamic 90 MPH coastal shots `cp03=0.2422` / `cp04=0.2069` / `cp05=0.2302`), `mean_delta_e00=16.21`, `audio_lufs_delta=0.765 dB`, `audio_rms_delta=0.06 dB`, `audio_envelope_corr=0.769`, `max_oct_band_delta=6.1 dB`. Key root-cause fixes: filtered reflection-cubemap stand-in terrain meshes (`Area_*_Cubemap_LOD02`, `uberlod` materials) in `world_backend.cpp`; fixed multi-title streaming GPU texture ID collision in `world_backend_render_source.cpp` via stable global `SlotKey -> record` registry; added persistent `SceneHost::set_player_body_paint` (Giallo Midas cover paint), dark vulcanized rubber tire shading in `vfs_carbin_bake.cpp`, FH2 `calibrate_tod_state` Mediterranean midday sun/hemisphere/Riviera-sky hook, retail 2-press `START` `(>) Skip` & `kArrivalIntro` crosswalk fade-in, Castelletto rolling arrival handoff (`override_player_drive_input`), wider chase camera framing (`camera_rig.cpp`), and clean retail arrival HUD (`(i) Drive to the Festival`, `Press RT to accelerate`). |
| **Slice 2** | Festival Hub + 3-Car Starter Picker + Real Car Swap + Save | Real Anark UI4 starter picker + 3D showroom camera/lighting, real live swap into chosen starter (`CHE_CamaroSS_69` / `BMW_Z4_11` / `TOY_SupraRZ_98`), real profile save write matching retail format. |
| **Slice 3** | Road Trip Convoy → Championship Race 1 → Podium / CR / XP / Save | Real `Anthem.nav` GPS route + Drivatar convoy to Castelletto, real `gamedb.slt` 12-car Championship event (grid, countdown, checkpoints, AI pack, finish, podium UI4, CR/XP/wristband payout, save). |
| **Slice 4** | Freeroam Core Loop (First 30 Min Complete) | Pause menu, World Map + Fast Travel, Garage/Autoshow/Upgrades, real physical Bonus Board smash, real Speed Trap camera flash & PB, Perk unlock, clean exit + reload continuity verified against `lavender_shift.exe`. |

---

## Immediate Execution Order

1. **Done (Wave 0):** Phase 1 — `multi_game_boot.{h,cpp}` and all parallel `multi_game_*` files retired into `apps/carview/{render,audio,fmv,ui,screens,runtime}/` + `apps/carview/titles/<id>/`, `Q013`–`Q017` enforced, FH2 cold-boot FMV & `Fh2FlowActions` wired live, and full CTest suite green (`105/105`).
2. **Done (Wave 1):** Phase 2 — `Local\FH2OraclePad` bridge + live telemetry wired into `carview.exe`, `tools/parity/compare-live-session.py` verified end-to-end on Slice 0 against `lavender_shift.exe`, `parity/fh2/live_slices.json` recorded, and `scorecard.py` updated to honest behavioral + live-slice scoring (`37.84%`).
3. **Done (Wave 2):** Slice 0 — Live Oracle-vs-Shift parity passed (`1/1`, `mean_ms_ssim=0.7683`, `mean_delta_e00=9.17`, `lufs_delta=0.154 dB`, `envelope_corr=0.8753`, `0` hard fails, `0` gate fails); `parity/fh2/live_slices.json` & `parity/fh2/scorecard.json` updated.
4. **Done (Wave 3):** Slice 1 — Live Oracle-vs-Shift parity passed (`2/2` live slices passing: `slice0_cold_boot` + `slice1_huracan_arrival`, `ms_ssim=0.4670`, `de00=16.21`, `lufs_delta=0.765 dB`, `envelope_corr=0.769`, `0` hard fails, `0` gate fails); fixed `Area_*_Cubemap_LOD02` terrain proxy overlap, multi-title world-streaming texture ID collisions, persistent player body paint override, FH2 midday ToD/Riviera-sky calibration, dark tire rubber shading, and Castelletto rolling coastal arrival handoff.
5. **Done (Wave 3.5):** Core Vehicle Wheels/Stance, World Z-Fighting/LOD/Flicker Elimination & 1:1 Driving Parity — Verified via synchronized 15 fps `side_by_side.mp4` video inspection (`2/2` live slices passing: `slice0_cold_boot` `ms_ssim=0.6479`, `de00=14.12`; `slice1_huracan_arrival` `ms_ssim=0.4633`–`0.4797`, `de00=16.01`–`16.78`, `lufs_delta=0.06 dB`, `0` hard fails, `0` gate fails):
   - **DB-Driven Wheels, Stock Rims & Wheel-Arch Stance (`libs/catalog/src/racing_catalog_visual.cpp`, `apps/carview/titles/shared/vfs_carbin_bake.cpp`, `apps/carview/render/showroom_bake_wheels.cpp`):** Added schema-adaptive `query_car_visual_geometry` reading `Data_Car`, `List_Wheels`, `Data_CarBody`, `CarTrackOffsets`, and `CarPartPositions`; replaced first-alphabetical fallback wheel zip with real stock `wheel_media`, applied FH1 outer-track/tire-radius/lift/pitch stance math, and added vertex-bounds tire flange fallback for asymmetric non-kind-3 rims (eliminating oversized protruding tires and exposed tan inner barrel).
   - **World PVS Flag/LOD Filtering, Decal Depth Bias, Material Dedup & `.bix` Mip Fix (`libs/world/src/world_backend_lod.{h,cpp}`, `libs/world/src/world_backend.cpp`, `apps/carview/titles/shared/world_backend_render_source.cpp`, `apps/carview/showroom_world_stream.cpp`):** Added 4-tier PVS main-view visibility filtering, cross-chunk `LOD00` AABB overlap suppression, placed LOD sibling deduplication, safe `.bix` mip-0 header decoding, `m.decal = 1u` depth bias for non-water `kAlpha` overlays, 23-field `MaterialKey` deduplication + `WorldTextureCollector` `<= 4090` cap, and world-origin preservation across streaming recenters (eliminating Castelletto apartment LOD Z-fighting, blurry walls, and coplanar road overlays).
   - **Driving Visuals & Arrival Sync (`apps/carview/runtime/game_session_render.cpp`, `apps/carview/titles/fh2/fh2_world_fx.cpp`, `fh2_gps_checkpoints.cpp`, `fh2_director_render.cpp`, `fh2_director_sim.cpp`):** Wired speed-proportional radial motion blur, emerald-green 3D driving-line chevrons with hill-following collision height tracking, synchronized `"RACE TO / THE FESTIVAL"` opening title (`[2.0s, 5.2s]`), suppressed arrival-drive skill-chain toasts, and tuned Castelletto bend pace.
6. **Done (Wave 3.6 — Playtest Hardening: Stutter-Free Async Streaming, Shared F3 View, Invisible Collisions & Gearbox/Reverse):**
   - **Zero-Stutter Async Open-World Streaming & Saves (`libs/world/include/world/open_world_async_streamer.h`, `libs/world/src/open_world_async_streamer.cpp`, `apps/carview/render/scene_host_async_world.cpp`, `apps/carview/titles/fh2/fh2_async_save.{h,cpp}`, `apps/carview/runtime/game_session_loop.cpp`):** Replaced synchronous 120 m main-thread streaming (`wait_idle()` x2 + blocking `poll_world(true)` + destroyed local `rmb_cache` + warm grass cache wipes) with persistent thread-safe LRU caches (`.rmb.bin`/`.pvsz`/`.pgeo`/`.fiz`), resident GPU texture skipping (`has_or_queued_world_texture`), off-thread `build_world`/`stage_world` + deferred texture queue, non-blocking per-frame `begin_world` + `poll_world(false)`, background `Fh2AsyncSaveQueue` for mid-drive saves, and move-threshold Road-AI 4-wheel BVH raycast amortization.
   - **Shared F3 Perf/Debug/Hitch Overlay Across All 5 Titles (`apps/carview/runtime/perf_overlay_host.{h,cpp}`, `drive_hud_sync.cpp`, `control_mapper.{h,cpp}`, `game_session*.cpp`):** Extracted FH1's exact F3 overlay + 5 s sticky hitch culprit banner into title-agnostic `PerfOverlayState` / `append_shared_perf_overlay`, enabled per-title `overlay_ui::set_active_game(game_id)`, shrunk `drive_hud_sync.cpp` by 89 LOC, and fixed the `LB` dual-binding (`LB` = Clutch only; `X`/`B` = Shift Down/Up; `A` = Handbrake; `RB` = Cycle Camera).
   - **Invisible Collision Elimination (`libs/world/src/world_collision_filter.{h,cpp}`, `libs/world/src/world_backend.cpp`, `libs/drive/src/mesh_ground.cpp`, `fh2_director_events.cpp`, `tests/world_collision_filter_tests.cpp`):** Applied FH1-identical `.fiz` filtering (`CameraCollision` `sf=49`, `(flags & 0x08u) != 0`, `tri.word` event route mask, 8 m apron centroid deduplication, `surfacetypes.xml` grip/`SurfaceTyre`), raised collision window cap `64 -> 100`, widened far-origin float32 `kBoxPad`, and wired `set_active_route` on FH2 event transitions.
   - **Gearbox & Stuck-in-Reverse Fixes (`libs/drive/src/vehicle_gearbox.cpp`, `vehicle.cpp`, `from_physics.cpp`, `libs/catalog/src/racing_catalog.cpp`, `fh2_parity_hooks.cpp`, `fh2_director_world.cpp`, `driving_assists.cpp`, `tests/gearbox_parity_tests.cpp`):** Fixed near-stop auto-reverse entry (`1.5 m/s`, `0.25 s` pause), unrestricted Automatic Reverse exit, paddle pedal-swap consistency, `kLaunch` backward-rolling anti-stall recovery, forward-only STM braking, countdown hold brake `0.4` + single-substep `shift` consumption, upshift `kClutchOut` throttle recovery, wheelspin limiter escape, `0.65 s` anti-hunt cooldown, crisp 7-speed DCT timings, 7th-gear `NumGears` preservation, and proper rolling `launch()` on Castelletto arrival (`slice1_huracan_arrival` new all-time best `ms_ssim=0.4823`, `de00=15.37`; `slice0_cold_boot` `ms_ssim=0.6492`, `de00=13.25`; `2/2` live slices passing).
7. **Next (Wave 4):** Grind **Slice 2 → Slice 3 → Slice 4** strictly one by one against `lavender_shift.exe`, starting with **Slice 2** (Nice Horizon Festival arrival trigger into `FestivalArrive.wmv` + 3-Car Starter Picker + real car swap + retail save write).
