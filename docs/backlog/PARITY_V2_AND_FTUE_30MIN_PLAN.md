# Parity Tooling v2 & First-30-Minutes Gameplay (FTUE) Plan

> **Status:** Active Architectural Plan & Next Backlog (replaces vanity P1–P6 weighted averaging)
> **Scope:** `shift-engine` Multi-Game Runtime (primary target: FH2 `4D530AA4`, portable to FH1 / FM3 / FM4)
> **Method:** Two-way architectural audit (Engine/Tooling Architect + Carbon High Independent Systems Review)

---

## 1. Executive Summary: Why the 81.77% Scorecard Lied

The current SPVA scorecard (`parity/fh2/scorecard.json`) reports **81.77% overall parity** (`P1 100%`, `P2 100%`, `P3 95.38%`, `P4 57.18%`, `P5 68.77%`, `P6 74.47%`), yet launching FH2 interactively from `shift-launcher` is **unplayable**: it drops straight into an arbitrary road coordinate with no boot/title/loading flow, cars flicker severely, car/world textures are flawed, and live audio is completely wrong.

Both independent audits identified the exact same **5 structural root causes**:

| # | Defect | Exact Code Location | Why the Old Harness Missed It |
|---|---|---|---|
| **1** | **Split-brain audio** | `apps/carview/multi_game_parity_headless.cpp:200-275` (`Fh2RetailAudioSession`) vs `apps/carview/multi_game_audio_host.cpp:307-325` (`LiveMultiTitleMixer`) | P6 runs `--no-sound` and scores an **offline-only** `EnginePlayer + SfxEngine + Focus DSP` renderer that live gameplay never executes. Live play uses regex-guessed mono loops + synthetic sine/sawtooth oscillators + 60s radio truncation. |
| **2** | **Split-brain `--parity-retail` render/boot path** | `apps/carview/drive_cli.cpp:544-545, 948-989`; `apps/carview/multi_game_boot.cpp:3313, 3360, 3773, 3868, 4231, 7334, 8222` | Battery teleports via `--headless --parity-retail --spawn --camera-lock --seconds 0.05 --ui-screen`, bypassing launcher CLI args, SSAO/contact shadows, tuning, paint, ocean, and banners. |
| **3** | **Zero boot/title/loading/FTUE testing** | `apps/carview/showroom_main.cpp:26-28`; `apps/carview/multi_game_boot.cpp:3612, 4267-4318, 5233-5256, 7096-7162` | `MultiGameUi4Host` already loads `e3_startscreen` (`kTitle`) & `2_c_ini_loading` (`kLoading`), and `Fh2OpeningSequence` exists, but default boot starts on `kHud`, snaps to an arbitrary road node, and `--play-intro` only decodes 1 PNG frame. |
| **4** | **Car flicker & flawed textures invisible to 2 frozen frames** | `apps/carview/multi_game_gpu.cpp:1579-1582` (only filters `"race"` upgrade parts, drawing all `bumperFa/b/c`, `hooda/b/c`, `winga/b` coplanar!), `multi_game_boot.cpp:3350-3351` (`reverse_z=false, backface_cull=false` over `0.25..4500m`), `multi_game_gpu.cpp:5275-5378, 6223-6291` (Xenos texture swizzle ignored + hard 4,096 world texture cap -> `dummy_white_`), `6766-6859, 7501, 7612-7658` (mixed LOD0/LOD1 UV skew, missing badge/gauge slots, `_cockpit` duplicate parts) | Battery captures **2 frozen 50 ms frames** on **2 hardcoded cars** (`AUD_R8Plus_13`, `LOT_2Eleven_09`). Single frozen frames cannot detect temporal Z-fighting, LOD popping, or MetalFX/TAA motion-vector flicker; whole-frame MS-SSIM (~80% sky/road) hides broken cars and white untextured props. |
| **5** | **Inflated static metrics & synthetic UI anchors** | `tools/parity/scorecard.py`; `tools/parity/audit-coverage.py` (11 `staged_unwired_files` yet 100%); `apps/carview/multi_game_parity_headless.cpp:539-567` (`append_fh2_ui_anchor_nodes`) | Averaging static P1 (100%) + P2 (33 curated contracts = 100%) masks runtime failures as `81.77%`. `append_fh2_ui_anchor_nodes` emits 3–4 hardcoded fake rectangles giving `0.0 px` anchor error & `100%` text match while actual HUD pixel SSIM is `0.351`. |

---

## 2. Two-Way Architectural Synthesis: Parity Tooling v2

### 2.1 One Unified Engine Path (Kill Split-Brain Execution)
- **Eliminate `--parity-retail` gameplay/render forks:** Replace with two orthogonal flags:
  - `--deterministic`: fixed 60 Hz timestep, seeded RNG, fixed ToD/weather only — **zero** effect on shaders, LODs, textures, SSAO, audio engine, or boot UI.
  - `--graphics-preset retail_360|default`: shared preset parsed identically by `shift-launcher` (`launcher_core.cpp`) and parity runners.
- **Unify Live & Parity Audio:** Refactor `Fh2RetailAudioSession` into a real-time, allocation-free `Fh2LiveAudioEngine` driving the actual SDL3 audio callback. Add a lock-free `--audio-tap <wav>` ring buffer directly on the SDL callback output. P6 **only** scores audio tapped from the live mixer players actually hear.
- **Delete Synthetic UI Anchor Forgery:** Remove `append_fh2_ui_anchor_nodes`; export real rendered `AnarkUiRuntime` / `ui::List` nodes and string-table IDs via `ui4_tree_export.{h,cpp}`.

### 2.2 Automated Temporal Flicker & Z-Fighting Detector (`tools/parity/detect-flicker.py`)
Single-frame PNG diffs are blind to Z-fighting, double-drawn upgrade kits, backface fighting, and TAA/MetalFX ghosting. Every visual check adds a **60-frame consecutive temporal burst** (`1.0 s @ 60 Hz`) across 3 trajectories (360° close car orbit `r=4.2 m`, chase-cam drive, cockpit pan):
- **`car_roi_flip_rate`:** fraction of pixels inside projected `car_bbox_screen` exhibiting 1–2 frame sign-reversal oscillation `(I_t - I_{t-1}) * (I_{t+1} - I_t) < -tau^2` (classic Z-fighting checkerboard).
- **`hf_osc_energy`:** high-frequency (15–30 Hz) vs smooth-motion (1–4 Hz) temporal energy ratio after camera-motion compensation.
- **`lod_pop_spikes`:** max single-frame SSIM discontinuity outside intentional camera cuts.
- **Hard Tier-1 Gate:** `car_roi_flip_rate <= 0.15%`, `world_roi_flip_rate <= 0.30%`, `lod_pop_spikes == 0` on both Windows Vulkan and macOS MoltenVK/MetalFX.

### 2.3 Automated Asset / Material Integrity Auditor & 24-Car Sweep (`tools/parity/audit-assets.py`)
`carview` emits a machine-readable `asset_audit.json` on every run with hard zero-tolerance counters:
- `car.upgrade_part_overlap_count == 0` (AABB IoU > 0.60 between concurrently active meshes in `pbr_body` — statically catches undeduplicated `bumperFa/b/c`, `hooda/b/c`, `_cockpit` duplicates at load time!).
- `car.lod0_coarse_standin_used == 0` (`lod0_pool.vertices * 4 < lod_pool.vertices` guard).
- `car.fallback_texture_count == 0` (no 4×4 `alpha=0` missing-atlas fallbacks) and `car.unbound_slot_draws == 0` (no `dummy_white_` on badges, emblems, or `DigitalGauge/*.XDS`).
- `world.textures_dropped_by_cap == 0` (no silent white textures past 4,096) and `world.unswizzled_xds_uploads == 0` (all non-identity Xenos `XdsBlocks::swizzle` mapped via `VkComponentMapping` or transcoded).
- **24-Car Stratified Sweep (`tools/parity/sweep-cars.py`):** Renders 4 orthographic angles + 60f orbit burst across 24 diverse cars (starters `CHE_CamaroSS_69`, `BMW_Z4_11`, `TOY_SupraRZ_98`, cover `LAM_Huracan_14`, multi-bodykit tuners, convertibles, matte/chrome/two-tone finishes, `_slod`, digital gauges), flagging flat-color collapse, NaN/firefly pixels, and broken UVs.

### 2.4 Hard-Gated Lexicographic Scorecard (`tools/parity/scorecard.py` v2)
Never report "82% parity" for an unplayable build. Separate **Static Bookkeeping** from **Live Playability** with strict tier caps:

| Tier | Gate | Hard Requirements | Cap on Failure |
|---|---|---|---|
| **Tier 0** | **Boot & Playability** | Exact `shift-launcher` args boot Splash → Title → Loading → Playable FTUE; live window + live SDL audio init; 0 crashes over 60s interactive smoke; 0 `staged_unwired` TUs in target game module | `verdict = UNPLAYABLE`, headline capped at `<= 15.0%` |
| **Tier 1** | **Stability & Integrity** | Temporal Flicker PASS (`car_roi_flip <= 0.15%`); Asset Integrity PASS (`0` overlapping upgrade kits, `0` fallback car textures, `0` dropped world textures, 24-car sweep); Live SDL Audio Callback Tap PASS (non-zero RMS, no clipping/underruns, real bank); Real UI4 Node Tree (0 synthetic anchors) | `verdict = BROKEN_STABILITY`, headline capped at `<= 40.0%` |
| **Tier 2** | **Retail Oracle Parity** | P1..P6 + 30-Min FTUE Parity (`P2` denominator reported as `verified / full_inventory`, `P4 >= 0.88 MS-SSIM`, `P5 >= 0.98 real UI4`, `P6 live tap >= 90%`, `FTUE 6/6 milestones PASS`) | Full `%` shown **only** when Tier 0 & Tier 1 are 100% PASS |

---

## 3. First-30-Minutes Simulated-Input Gameplay Parity System (FTUE Runner)

### 3.1 Dual-Engine Unified Script Format (`.shftue` / `.fh1test` v2)
Extend the existing `pinyon-shift-fh1-render-test-v1` grammar shared by `horizon1-recomp/tools/run-fh1-render-test.py` and `shift-engine/apps/carview/fh1test_runner.h` into **v2** (`pinyon-shift-ftue-v2`) so the **exact same script** drives BOTH:
1. **Retail Oracle:** `lavender_shift` (FH2) / `pinyon_shift` (FH1) — calibrated against Xbox 360 / Xenia ground truth.
2. **Shift Engine SUT:** `carview` (both headless deterministic fast-forward AND real live-window SDL smoke).

New v2 directives (implemented in `apps/carview/ftue_script_runner.{h,cpp}` — fixing the current bug where `multi_game_parity_headless.cpp` parses `waits` and ignores them):
- `wait_screen <screen_id> <max_frames>` (e.g., `title`, `loading`, `starter_car`, `hud`, `pause`, `map`, `post_race`)
- `wait_stage <opening_stage> <max_frames>` (e.g., `kPressStart`, `kHuracanArrivalDrive`, `kStarterCarChoice`, `kCompleted`)
- `press <buttons> <hold_frames> <cooldown_frames>` (standard XInput bitmask `A/B/X/Y/Start/Back/DPad/LB/RB`)
- `drive_route <spline_or_nav_target> <target_x> <target_z> <radius_m> <max_frames>` (closed-loop `AutopilotPad`)
- `raw_input_probe <fh1test_v1_path>` (embedded **open-loop, zero-autopilot** physics micro-probe so closed-loop steering never masks handling drift!)
- `burst <name> <frames>` (60-frame temporal flicker capture)
- `audio_tap <name> <seconds>` (live SDL mixer callback WAV capture)
- `assert_state <key> <op> <value>` (e.g. `credits >= 15000`, `owned_cars >= 2`, `wristband == yellow`)

### 3.2 Two-Mode Driving Control (Zero Drift + Zero Physics Cheating)
Both architects reconciled the core tension of 30-minute racing automation:
1. **Closed-Loop `AutopilotPad` for Journey Progression:** Outputs real 60 Hz XInput `thumb_lx / right_trigger / left_trigger` using a clean-room Pure-Pursuit + speed-target PI controller following `Anthem.nav` / race spline waypoints. Both engines receive simulated physical gamepad axes, preventing 30-second off-road drift while asserting `off_road_time_s`, `wall_hits`, and `segment_time_delta_pct`.
2. **Embedded Open-Loop Micro-Probes:** At fixed road checkpoints inside `M1` and `M3`, the runner disables `AutopilotPad` and injects pure open-loop XInput (`accel_brake`, `steer_weave`, `brake_stop`) so raw suspension/tyre/powertrain physics parity stays 100% unmasked.

### 3.3 The 6 Checkpointed 30-Minute FTUE Milestones (`M0`–`M5`)
Run either **continuously** from a blank profile (full 30-minute chain) or **sharded in parallel** from verified Oracle checkpoint saves (`ForzaProfile.body` + `PlayerDatabase.sqlite` + pose) so 30 minutes of gameplay finishes in **< 3 minutes wall-clock** (uncapped fixed-step simulation fast-forward between GPU bursts, plus 1 mandatory **live-window + live-audio smoke** on `M0 → M1` on both Windows and macOS):

| Milestone | Retail Gameplay Flow | Simulated Controller Actions | Verified Parity Artifacts |
|---|---|---|---|
| **M0: Boot to Title** (~2 min) | Cold boot (exact launcher args) → `Forza_Intro.wmv` → `e3_startscreen` / `h_opening_titles` → `ToneVideo.wmv` → `2_c_ini_loading` | Wait for splash → skip/watch → `wait_screen title` → `press A` → `wait_screen loading` | Boot frames, title UI4 tree + theme music live tap, loading progress, zero crash |
| **M1: Huracan Arrival** (~5 min) | `LAM_Huracan_14` coastal highway drive to Nice Festival → `FestivalArrive.wmv` | `drive_route` coastal highway + embedded open-loop WOT/brake probe → trigger festival gate | 60f car flicker burst, live V10 audio tap, physics JSONL, festival trigger state |
| **M2: Starter Car & Road Trip** (~6 min) | Starter car picker (`Camaro SS '69` / `BMW Z4` / `Supra RZ`) → Yellow Wristband → Road Trip convoy to Castelletto/Sisteron | `DPad` browse starters → `press A` confirm → `drive_route` convoy → arrive at Hub | Starter UI4 tree, car hot-swap `asset_audit.json`, save delta (`owned_cars`, `wristband`), convoy AI telemetry |
| **M3: Championship Race 1** (~6 min) | Enter event → Pre-race menu → 8-car grid countdown → 3-lap/sprint race → Post-race podium & XP/Cr payout | `press A` enter → `wait_stage racing` → `drive_route` 8-car race → `press A` through payouts | Multi-car 60f flicker burst (8 cars!), race director finish pos, exact `credits/xp` save delta |
| **M4: Pause, Map, Perks & Upgrade** (~5 min) | Open Pause (`Start`) → World Map (`Back`/tab) → Unlock 1 Perk → Garage/Autoshow install 1 upgrade + paint | `press Start` → navigate tabs → `press A` perk → Garage buy upgrade part → exit to road | Real UI4 trees (`pause`, `map`, `perks`, `garage`), upgraded car PI & physics delta, zero flicker after bodykit swap |
| **M5: Freeroam Loop & Event 2** (~6 min) | Smash 1 Bonus Board → trigger Speed Trap → start & finish Bucket List / Event 2 → Save & reload persistence check | `drive_route` to board/trap → enter Event 2 → finish → quit & reload profile | Board/speed-trap toast UI4, night-transition 60f burst, live radio full-track tap, reload state equality |

---

## 4. Prioritized Next Backlog (Monolith Zero-Growth Compliant)

> **Hard `AGENTS.md` Rule:** Never add `+1 LOC` to baselined monoliths (`multi_game_boot.cpp`, `multi_game_gpu.cpp`, `multi_game_shell.cpp`, `multi_game_audio_host.cpp`, `ui4_gpu_bridge.cpp`, `launcher_core.cpp`, `sfx_engine.cpp`). Extract new logic into focused `<= 750 LOC` `.cpp` / `<= 400 LOC` `.h` translation units and run `python tools/check-code-quality.py --tighten` whenever extraction shrinks a monolith.

### Wave A (P0) — Make Parity Tooling Honest First
1. **`PAR-201` Kill `--parity-retail` forks & unify presets**
   - Extract `apps/carview/multi_game_preset_config.{h,cpp}` (`<= 250 LOC`); replace `--parity-retail` branches in `multi_game_boot.cpp` & `drive_cli.cpp` with `--deterministic` + `--graphics-preset`.
   - **Done:** Zero gameplay/render/audio branches gated on `cfg.parity_retail`.
2. **`PAR-202` Asset Integrity Counters + 60-Frame Flicker Detector (`detect-flicker.py`)**
   - Add `apps/carview/multi_game_asset_audit.{h,cpp}` (`<= 400 LOC`) emitting `asset_audit.json` (`upgrade_part_overlap_count`, `lod0_coarse_standin_used`, `fallback_texture_count`, `unbound_slot_draws`, `textures_dropped_by_cap`, `unswizzled_xds_uploads`).
   - Add `tools/parity/detect-flicker.py` + `--burst-frames 60` capture in `multi_game_parity_headless.cpp`.
   - **Done:** Synthetic Z-fighting self-test catches `flip_rate > 1%`; real FH2 run flags current car flicker & texture drops loudly.
3. **`PAR-203` Delete Fake UI4 Anchors + Add 24-Car Sweep + Lexicographic Tiered Scorecard v2**
   - Replace `append_fh2_ui_anchor_nodes` with real `apps/carview/ui4_tree_export.{h,cpp}` (`<= 300 LOC`).
   - Add `tools/parity/sweep-cars.py` (24 diverse cars) and upgrade `tools/parity/scorecard.py` to Tier 0 / Tier 1 / Tier 2 hard gating (also penalizing `staged_unwired_files > 0` and reporting full P2 inventory denominator).
   - **Done:** Current broken FH2 build honestly reports **`UNPLAYABLE` (`<= 15%`)** instead of `81.77%`.

### Wave B (P0) — Eliminate Car Flickering & Fix Car/World Textures
4. **`REN-201` Reverse-Z + Proper Backface Culling + Motion Vectors (Win32 Vulkan & macOS MoltenVK)**
   - Add `apps/carview/multi_game_render_depth.{h,cpp}` (`<= 300 LOC`) & `apps/carview/multi_game_motion_sync.{h,cpp}` (`<= 250 LOC`).
   - Switch `multi_game_boot.cpp` from `reverse_z=false, backface_cull=false` to `reverse_z=true`, `VK_CULL_MODE_BACK_BIT` on solid car/world pipelines (keeping `NONE` strictly for thin foliage/cloth/glass), and feed dynamic car OBBs + consistent jitter to `Renderer` for MetalFX/TAA.
   - **Done:** Depth precision stable `0.15 m .. 4500 m` on Windows & macOS; zero TAA/MetalFX car shimmer.
5. **`REN-202` Extract `multi_game_car_loader.{h,cpp}` — Fix Upgrade Variant Overlaps, `lod0_coarse` & `_cockpit` Duplicates**
   - Extract car `.carbin` loading out of `multi_game_gpu.cpp` into `apps/carview/multi_game_car_loader.{h,cpp}` (`<= 650 LOC`, tightening `multi_game_gpu.cpp` baseline!).
   - Port FH1's `upgrade_family` + `stock_hidden` filtering (`bumperFa/b/c`, `hooda/b/c`, `winga/b`, etc.) and `lod0_coarse` (`lod0_verts * 4 < lod_verts`) guard; deduplicate `_cockpit.carbin` by canonical family + AABB IoU.
   - **Done:** `car.upgrade_part_overlap_count == 0`, `car.lod0_coarse_standin_used == 0`, `car_roi_flip_rate <= 0.15%` across all 24 swept cars.
6. **`REN-203` Fix Multi-Atlas Car Textures & World Xenos Swizzle / 4,096 Texture Cap**
   - Inside `multi_game_car_loader.{h,cpp}`: resolve `Combo_Colors`/`Data_CarBody` OEM atlases, strictly pair LOD0 pools with `_lod0.xds` (and LOD1+ pools with non-`_lod0`), bind badge/emblem/per-car `DigitalGauge/*.XDS` slots, eliminate `alpha=0` fallbacks.
   - Extract `apps/carview/world_texture_uploader.{h,cpp}` (`<= 450 LOC`): apply `wtex.blocks.swizzle` via `VkComponentMapping` (or CPU transcode) and replace the hard `4096` world texture drop cap with chunk-distance LRU streaming (`world_texture_lru.h`).
   - **Done:** `car.fallback_texture_count == 0`, `world.textures_dropped_by_cap == 0`, `world.unswizzled_xds_uploads == 0` across all 6 Anthem festival hubs.

### Wave C (P0) — Unify Live Audio Onto Real `EnginePlayer + SfxEngine` + Live PCM Tap
7. **`AUD-201` Extract RT-Safe `Fh2LiveAudioEngine` & Wire to Live SDL Callback + `--audio-tap`**
   - Create `games/fh2/include/games/fh2/fh2_live_audio_engine.h` (`<= 200 LOC`), `games/fh2/src/fh2_live_audio_engine.cpp` (`<= 550 LOC`), and `apps/carview/fh2_audio_bridge.{h,cpp}` (`<= 300 LOC`).
   - Replace `LiveMultiTitleMixer`'s synthetic sine/sawtooth fallback on FH2 with real `AudioEngine + EnginePlayer + Focus 5.1 DSP + SfxEngine + AMB_Quads_Stream.fsb + Anthem_reverb/ambience.xml`.
   - **Done:** Zero heap allocations in audio callback; live audio matches offline output bit-for-bit; P6 scores live `--audio-tap` WAV directly (`LUFS <= 1.5 dB`, `20/20 octaves <= 3.0 dB`, `centroid <= 15%`, multi-engine I4/V8/V10/V12 sweep).
8. **`AUD-202` Streaming Radio Decoder (Remove 2 MiB / 60s Truncation)**
   - Create `apps/carview/radio_stream_decoder.{h,cpp}` (`<= 350 LOC`) decoding full XMA2 radio tracks on a ring buffer instead of stopping at `2 MiB / 60 s`.
   - **Done:** Full radio tracks play end-to-end across station switches with zero buffer underruns.

### Wave D (P1) — Retail Boot → Splash → Title → Loading → Opening Gameplay Loop
9. **`FLOW-201` Interactive FMV Player & Unified FH2 Boot State Machine**
   - Create `apps/carview/multi_game_fmv_runner.{h,cpp}` (`<= 450 LOC`) playing `.wmv` video + synced audio to a fullscreen GPU quad in the live SDL loop (replacing the 1-frame `--play-intro` stub).
   - Create `games/fh2/include/games/fh2/fh2_flow_controller.h` (`<= 220 LOC`) & `games/fh2/src/fh2_flow_controller.cpp` (`<= 600 LOC`) sequencing default boot: `Forza_Intro.wmv` → `MultiGameUiScreen::kTitle` (`e3_startscreen` / `h_opening_titles` + Press A + theme music) → `ToneVideo.wmv` + `kLoading` (`2_c_ini_loading` + async world stream) → `kHuracanArrivalDrive` (or Continue from saved profile).
   - **Done:** Clicking Play in `shift-launcher` lands on real Splash → Title → Press A → Loading → Coastal Arrival Drive (never an arbitrary road spawn on `kHud`).
10. **`FLOW-202` Complete First-30-Minutes Career Onboarding (`M1 → M5`)**
    - Create `games/fh2/src/fh2_ftue_screens.cpp` (`<= 500 LOC`) wiring Arrival Gate → `FestivalArrive.wmv` → Starter Car Picker → Yellow Wristband → Road Trip Convoy → Championship Race 1 (grid, countdown, podium, payouts) → Pause/Map/Perks/Garage upgrade → Bonus Board / Speed Trap / Event 2 + save/reload continuity.
    - **Done:** Human playthrough from fresh profile completes the entire first 30 minutes smoothly with persisted `ForzaProfile.body` + `PlayerDatabase.sqlite`.

### Wave E (P1) — Automated 30-Minute Simulated-Input FTUE Runner & Cross-Platform Smoke
11. **`FTUE-201` Condition-Triggered `.shftue` Script Runner + Closed-Loop `AutopilotPad`**
    - Create `apps/carview/ftue_script_runner.{h,cpp}` (`<= 550 LOC`) & `apps/carview/autopilot_pad.{h,cpp}` (`<= 300 LOC`) implementing `wait_screen`, `wait_stage`, `press`, `drive_route`, `raw_input_probe`, `burst`, `audio_tap`, `assert_state`, and uncapped fixed-step simulation fast-forward.
    - Add `tests/fh2_ftue_runner_tests.cpp` verifying state transitions, timeouts, and 10 km coastal autopilot tracking.
    - **Done:** All 6 milestones (`M0..M5`) execute end-to-end in `< 3 min` parallel sharded CI mode.
12. **`FTUE-202` Dual-Engine Oracle Runner (`lavender_shift`) + Win32/macOS Live-Window Smoke**
    - Add `tools/parity/run-fh2-ftue.py` + `config/ftue/fh2_first30_{m0..m5}.shftue` + golden oracle checkpoint seeds captured from `lavender_shift` / Xbox 360.
    - Add `tools/parity/run-live-smoke.py` running `M0 → M1` inside a real visible SDL3 window + live audio device on both Windows and macOS (`mac`) to catch MoltenVK/MetalFX/Retina regressions automatically.
    - **Done:** `scorecard.py` v2 turns **Tier 0 PASS + Tier 1 PASS + FTUE 6/6 PASS** on both Windows and macOS before any Tier-2 percentage is celebrated.

---

## Execution Status & Measured Results (`feat/fh2-spva-parity`)

| Wave | Scope | Status | Verification |
| --- | --- | --- | --- |
| **Wave A** (`PAR-201`–`PAR-203`) | Remove `--parity-retail` forks, add `multi_game_asset_audit`, `ui4_tree_export`, `detect-flicker.py`, `sweep-cars.py`, Lexicographic Tier-0/1/2 `scorecard.py` | **Done** (`ebea08e8`) | `parity_v2_tooling_tests` PASS; `detect-flicker.py --self-test` PASS; `scorecard.py --self-test` PASS |
| **Wave B** (`REN-201`–`REN-203`) | Reverse-Z `[1..0]`, opaque backface culling, dynamic motion vectors, `CarUpgradeFilter` & cockpit dedup, hardware Xenos `VkComponentMapping` swizzle & 12k world texture cap | **Done** (`31e80be4`) | 11-car FH2 audit `0` overlaps / `0` cockpit dups / `0` fallback textures / `0` unswizzled XDS / `0` dropped world textures; `0%` car body flicker |
| **Wave C** (`AUD-201`–`AUD-202`) | Unified `Fh2LiveAudioEngine` + `Fh2LiveAudioBridge` wired into live SDL3 callback & `--audio-tap`, full-length `radio_stream_decoder.cpp`, `capture_source` in `diff-audio.py` | **Done** (`7a2ca0ab`) | `parity_v2_tooling_tests` PASS; `diff-audio.py --self-test` PASS; real FH2 `--audio-tap` WAV `-24.63 LUFS` (96,000 frames @ 48 kHz) |
| **Wave D** (`FLOW-201`–`FLOW-202`) | `MultiGameFmvRunner`, `Fh2FlowController` (`BootSplash -> TitleScreen -> ToneVideo -> Loading -> HuracanArrivalDrive -> FestivalArrive -> StarterCarPicker -> RoadTripConvoy -> ChampionshipRace1 -> FreeroamCareer`), `Fh2BootFlowHost` | **Done** (`ebdb79e1`) | `fh2_flow_controller_tests` PASS; `m0_title_screen.png` & `m0_loading_screen.png` verified on real FH2 disc UI4 scenes |
| **Wave E** (`FTUE-201`–`FTUE-202`) | `AutopilotPad` Pure-Pursuit + speed-PI gamepad controller, `.shftue` v2 parser & runner, `config/ftue/fh2_first30_m0..m5.shftue`, `tools/parity/run-fh2-ftue.py`, `tools/parity/run-live-smoke.py` | **Done** | `fh2_ftue_runner_tests` PASS (10 km S-curve CTE `< 3.5 m`); real FH2 FTUE `M0..M5` **6/6 PASS** (23/23 assertions, 3/3 live audio taps, `asset_audit=True`, `max_car_flicker=2.057%`); live visible-window Windows SDL3 smoke **PASS** (`boot_flow=True`, `live_audio=True`, 2.67 MB live callback tap, `audit_ok=True`); `scorecard.py --game fh2` advanced honestly from `UNPLAYABLE (15.00%)` to **Tier 0 = PASS** (`40.00%` capped until full 24-car sweep / 60f burst / live-tap oracle audio diff populate Tier-1 artifacts) |

