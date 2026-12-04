# Core Multi-Game Racing Architecture & Future-Readiness (`ARCH-*`, `FUT-*`)

> **Scope:** Refactoring Shift Engine from an FH1-coupled codebase into a clean, acyclic, **racing-games-only** C++20 multi-game engine supporting **FH1, FH2 (360), FM3 (360), and FM4 (360)**, with explicit architectural seams ready for **Xbox One ForzaTech** (`FUT-01`–`FUT-10`) and **non-Forza racing games** (`FUT-11`–`FUT-20`).

---

## 1. Current Coupling Baseline (Empirical Codebase Audit)

Before refactoring, every library and application in `shift-engine` was audited for FH1-specific coupling (`colorado`, `fh1::`/`fh1data/`, `gamedb.slt`, hardcoded UI4 scene IDs, FH1 gameplay terms such as `wristband`/`1000 club`/`horizon rally`/`outpost`, and hand-drawn `ui4::` chrome):

| Module | Size (LOC) | Current FH1 Coupling | Target Layer After Refactor |
| --- | ---: | --- | --- |
| `libs/rhi` | 21,823 | **0** (already 100% title-agnostic) | Tier 0 — `shift_rhi` |
| `libs/fh1data` | 12,104 | `fh1::` namespace, 26 Colorado refs, 360-only readers | Split → `shift_vfs` (Tier 0) + `formats/forzatech360` (Format Family) |
| `libs/data` | 314 | FH1 restriction bitmask definitions | `shift_catalog` (schema-driven rules) + per-game bitfield descriptors |
| `libs/cars` | 12,350 | 132 `fh1::` refs, hardcoded `gamedb.slt` / FH1 title ID | `shift_vehicle_assets` (core) + `forzatech360` car/DB adapters |
| `libs/drive` | 21,792 | Very clean (2 Colorado, 13 `fh1::`, 56 FH1 gameplay) | Tier 2 — `shift_drive` (core racing simulation + pluggable handling/tyre models) |
| `libs/audio` | 29,071 | 53 Colorado, 30 `fh1::`, 128 FH1 radio/VO refs | Tier 2 — `shift_audio` (RT mixer/DSP) + `audio/fmod_ex` + per-game radio/VO |
| `libs/world` | 20,023 | 102 Colorado, 270 `fh1::` (open-world PVS/HEXY/FIZ only) | Tier 3 — `shift_world` (unified `IWorldBackend`: OpenWorld + Circuit + Stage) |
| `libs/traffic` | 4,989 | Clean (1 Colorado, 4 `fh1::`) | Tier 3 — `shift_traffic` (open-world road graph & traffic plugin) |
| `libs/garage` | 3,577 | Clean (2 `fh1::`, 6 FH1 gameplay) | Tier 3 — `shift_garage` (upgrades, tuning, PI, livery core + game rules) |
| `libs/freeroam` | 9,082 | 305 FH1 gameplay refs (1000 Club, Wristbands, Outposts) | Tier 4 — `shift_activities` (open-world activity engine) + `games/fh1`, `games/fh2` |
| `libs/race` | 14,755 | 429 FH1 gameplay refs (FTC, Rally, Showcases) | Tier 4 — `shift_race` (core race director/pits/scoring) + per-game careers |
| `libs/profile` | 4,461 | 37 Colorado, 53 FH1 refs | Tier 4 — `shift_profile` (title-scoped save store + legacy importer plugins) |
| `libs/cutscene` | 1,474 | 4 Colorado, 8 FH1 gameplay | Tier 3 — `shift_cutscene` (camera spline & scripted actor runtime) |
| `libs/setup` | 3,613 | 23 Colorado, 45 `fh1::`, FH1 title ID | Tier 1 — `shift_setup` (multi-disc/ISO/STFS/XVD installer + title detector) |
| `apps/carview` | 163,186 | **308 Colorado, 534 `fh1::`, 1,739 FH1 gameplay, 3,154 `ui4::`** | Split → `shift_render` + `shift_ui` + `shift_runtime` shell + `games/<title>` |
| `apps/launcher` | 12,779 | 37 Colorado, single-game FH1 layout | Multi-game library launcher (`shift-launcher`) |

---

## 2. Target Layered Multi-Game Architecture

```text
Tier 5 — Applications & Packaging
  apps/shift-runtime (unified multi-game executable / Android libmain.so / WebGPU WASM)
  apps/launcher (multi-game library, setup, content, saves, mods, Android Wi-Fi sync)
  apps/tools (carbake, soundbake, profile-import, corpus & parity runners — title-parameterized)
        |
        v
Tier 4 — Game Modules ("Cartridges" — isolated per title, zero cross-game deps)
  games/fh1_horizon      games/fh2_360       games/fm3_360       games/fm4_360
  [Future: games/fh3_xb1, games/fm6_xb1, games/thirdparty_racer]
        |
        v
Tier 3 — Format Families & Middleware Runtimes (pluggable by Game Module)
  formats/forzatech360   (ZIP/LZX, .xds, .xpr, .carbin v0x0D..0x11, FPVS, HEXY, .col/.fiz, MLP, .str)
  [Future: formats/forzatech_xb1 (.swatchbin, .modelbin, .plib, .lightdb, XVD)]
  [Future: formats/thirdparty_*]
  ui/shift_ui_anark      (Anark UI4 .bgf/.bsg/.fbf + .dt VFonts + .abc/.sbm + DigitalGauges)
  [Future: ui/shift_ui_scaleform, ui/shift_ui_custom]
  audio/fmod_ex          (FEV1 0x3700/0x4000, FSB4, XMA2, MP3)
  [Future: audio/fmod_studio (.bank), audio/wwise]
        |
        v
Tier 2 — Racing Core Subsystems (100% title-agnostic, headless C++20, zero Vulkan/SDL deps)
  shift_drive       (vehicle physics, pluggable tyre/handling/damage/assist models, rewind, AI, FFB, UDP)
  shift_world       (IWorldBackend: OpenWorldStreamer / CircuitTrackLoader / StageLoader, BVH8 collision, sky/IBL/TOD, VFX)
  shift_race        (RaceDirector, lap/sector/split timing, pit stops, multi-class, drag/drift/rivals, replays)
  shift_garage      (garage roster, tuning, upgrade tree, PI evaluator interface, GPU vinyl/livery baker)
  shift_activities  (open-world collectibles, speed zones, stunts, challenges, road discovery, traffic)
  shift_audio       (lock-free SPSC RT mixer, engine DSP, 3D acoustics, radio/music/VO scheduler)
  shift_ui          (retained UI list, layout, hit-testing, IUiRuntime, typography/atlas, parity audit hooks)
  shift_profile     (title-scoped multi-profile saves, rolling backups, LAN sync, IProfileImporter)
        |
        v
Tier 1 — Engine Presentation, RHI & Content Foundation
  shift_render      (GPU-driven WorldGpu, car/track/cockpit/livery shaders, CSM/IBL/post/RT, Photo Mode)
  shift_rhi         (Vulkan 1.3, Metal 3/MoltenVK, DirectX 12, WebGPU)
  shift_vfs         (virtual mount stack: discs, multi-disc, title updates, DLC, mods, OPFS)
  shift_setup       (title fingerprinting, XISO/STFS/XVD/archive extraction, zero-bake indexers)
```

---

## 3. Core Architecture Refactoring Backlog (`ARCH-01`–`ARCH-44`)

### 3.1 Game Module Boundary & Title Registry (`ARCH-01`–`ARCH-04`)

| ID | Item | Description | Dependencies | Size | Exit Gate |
| --- | --- | --- | --- | :-: | --- |
| **ARCH-01** | **[DONE] Define `IGameModule` & `GameDescriptor` Contracts** | Created `libs/core/include/shift/game_module.h` (`shift_core`) defining the coarse-grained racing-only cartridge interface: title ID, display metadata, format-family/world-mode/lighting/UI/audio/video/physics enums, `GameCapabilities`, `GameContentPaths`, `WorldSpawn`, and `IGameModule` (RTTI-free, zero per-substep virtual calls). | — | M | **Met** (`libs/core`, `multi_game_arch_tests`). |
| **ARCH-02** | **[DONE] Title Registry & CLI/Runtime Game Selection** | Created `TitleRegistry` (`libs/core/include/shift/title_registry.h`), `resolve_game_state_paths()` (per-game `games/<id>/` with automatic legacy FH1 fallback), and `--game <id>` / `--list-games` / directory auto-detection in `apps/carview/drive_cli.*`. | `ARCH-01` | M | **Met** (`multi_game_arch_tests`, `carview --list-games`). |
| **ARCH-03** | **[IN PROGRESS] Extract FH1 into `games/fh1` Module (Strangler-Fig Migration)** | Created `games/fh1` (`shift_game_fh1`, `Fh1GameModule : IGameModule`) encapsulating FH1's `GameDescriptor`, `Forza360Layout`, Colorado spawns, restriction rules, campaign metadata, and layered VFS content mounter. Remaining: incrementally migrate `apps/carview` FH1 gameplay screen/director TUs (`first_time_career*`, `campaign_director`, `rally_hub`, `club_*`) into `games/fh1`. | `ARCH-01`, `ARCH-02` | XL | Foundation met (`multi_game_arch_tests`, 0 `games/*` includes in `libs/*`); full `apps/carview` extraction pending. |
| **ARCH-04** | **[IN PROGRESS] Decouple `apps/carview` into `shift_render` + Thin `shift_runtime` Host** | Established clean Tier-4 `games/fh1` boundary and wired `shift_core` / `shift_vfs` / `shift_catalog` / `shift_game_fh1` into `carview` with acyclic DAG. Remaining: split `apps/carview` into `libs/render`, `libs/ui`, and thin `apps/shift-runtime` shell. | `ARCH-03` | XL | Acyclic CMake DAG verified; render/UI library extraction continues in follow-up slices. |

### 3.2 Virtual File System, Multi-Disc Mounting & Format Families (`ARCH-05`–`ARCH-08`)

| ID | Item | Description | Dependencies | Size | Exit Gate |
| --- | --- | --- | --- | :-: | --- |
| **ARCH-05** | **[DONE] Layered Virtual File System (`shift_vfs`)** | Built `libs/vfs` (`shift_vfs`) with thread-safe priority mount stack (`Base Disc < Disc 2 < TU < DLC < Mods`), case-insensitive path normalization, `DirectoryMount`, `ZipArchiveMount`, direct-from-ISO `XisoMount`, `MemoryMount`, and transparent `read_nested_member` (ZIP Store/Deflate/XMem LZX). | — | L | **Met** (synthetic + concurrent tests + live FH2 XGD3 ISO mount in `multi_game_arch_tests`). |
| **ARCH-06** | **[DONE] Parameterize `libs/fh1data` → `formats/forzatech360`** | Added `Forza360Layout` presets (`fh1`/`fh2`/`fm3`/`fm4`), case-insensitive `resolve_layout_path()`, `ft360`/`forzatech360` namespace aliases, `forzatech360/layout.h`, and `shift_forzatech360` / `shift::forzatech360` CMake aliases with 100% backward compatibility. | `ARCH-05` | M | **Met** (`fh1data_tests` + `multi_game_arch_tests`). |
| **ARCH-07** | **[DONE] Multi-Disc XISO & STFS Content Package Installer (`shift_setup`)** | Added `setup/title_fingerprint.h` (clean-room XEX2 Execution ID metadata reader, `fingerprint_directory`, `fingerprint_iso_path` for FH1, FH2, FM3 Disc 1+2, FM4 Disc 1+2), `install_disc2_directory()`, and title-ID-aware STFS destination routing in `libs/setup/src/stfs.cpp`. | `ARCH-05` | M | **Met** (synthetic + real FH1/FH2 ISO/FM3 disc fingerprinting verified). |
| **ARCH-08** | **[DONE] Pluggable Archive & Texture Codec Registry** | Built `ArchiveCodecRegistry` (`zip_store`, `zip_deflate`, `zip_xmem_lzx`, `xiso_gdfx`, `stfs`) and `TextureCodecRegistry` (`xds_v3`, `dds`, `tga`) in `libs/vfs/include/shift/vfs/codecs.h` ready for XB1 `.minizip`/`.swatchbin` and non-Forza codecs. | `ARCH-05`, `ARCH-06` | M | **Met** (synthetic codec round-trip tests pass in `multi_game_arch_tests`). |

### 3.3 Schema-Adaptive Database & Catalog Layer (`ARCH-09`–`ARCH-11`)

| ID | Item | Description | Dependencies | Size | Exit Gate |
| --- | --- | --- | --- | :-: | --- |
| **ARCH-09** | **[DONE] Title-Agnostic `IRacingCatalog` & Schema-Adaptive SQLite Adapter** | Built `libs/catalog` (`shift_catalog`) with `IRacingCatalog` and `ForzaSqliteCatalog` introspecting `PRAGMA table_info` at open time to map FH1 (221 tables), FH2 (260 tables), FM3 (177 tables), and FM4 `gamedb.slt` into canonical `CatalogMake`/`CatalogCar`/`CatalogTrack`/`CatalogEvent` structs. | `ARCH-06`, `RE-08` | L | **Met** (opens real FH1, FH2 ISO, and FM3 `gamedb.slt` cleanly with 0 errors). |
| **ARCH-10** | **[DONE] In-Memory SQLite Merge & `.sql` Patch Applicator** | Implemented `ForzaSqliteCatalog::apply_merge_sqlite()` (in-memory `ATTACH` + shared-column `INSERT OR REPLACE`) and transactional `apply_sql_patch()` with automatic rollback on SQL errors. | `ARCH-09` | M | **Met** (synthetic merge + SQL patch + rollback tests pass in `multi_game_arch_tests`). |
| **ARCH-11** | **[DONE] Parameterized Event Restriction & Eligibility Evaluator** | Extended `libs/data/event_restrictions` with `RestrictionRuleTable` presets (`fh1`, `fh2`, `fm3`, `fm4`) supporting all empirically verified FM3/FH2 bits alongside 100% backward-compatible FH1 decoding. | `ARCH-09` | S | **Met** (decodes 120/120 FH1, 716/716 FH2, and 262/262 FM3 retail rows = 1,098/1,098). |

### 3.4 Vehicle Asset & Physics Simulation Abstraction (`ARCH-12`–`ARCH-16`)

| ID | Item | Description | Dependencies | Size | Exit Gate |
| --- | --- | --- | --- | :-: | --- |
| **ARCH-12** | **Multi-Version `.carbin` Loader (`0x0D`/`0x0B` through `0x11`/`0x10`+)** | Extend `formats/forzatech360/carbin` to parse FM3 (`0x0D`/`0x0B`), FM4 (including Autovista extra interior/engine-bay LODs & animated door/hood/trunk nodes), and FH1/FH2 (`0x11`/`0x10`) carbins, unifying into a canonical `VehicleMeshAsset` with LODs, calipers/rotors, cockpit, lamps, damage crush tails, and attachment bones. | `ARCH-06`, `RE-09` | L | Corpus test parses 100% of car, brake, and wheel `.carbin` files across FH1 (180+), FH2 (218), and FM3 (316+ D1 & D2) with 0 failures. |
| **ARCH-13** | **Pluggable Vehicle Handling & Tyre Model Interface (`ITyreModel`, `IHandlingModel`)** | Extract the tyre force curve, surface friction, thermal/wear model, and assist shaping inside `libs/drive` behind a zero-overhead compile-time/per-vehicle policy boundary supporting: (1) **ForzaTech Horizon** (FH1/FH2 off-road + asphalt combined-slip), (2) **ForzaTech Motorsport FM3** (360 Hz circuit tyre thermal/pressure/wear/flat-spot), (3) **ForzaTech Motorsport FM4** (Pirelli carcass/slip curves), and (4) future **XB1 Forza & Arcade/Simcade** models (nitrous, drift assist, boost). | `ARCH-01` | L | FH1 physics unit tests & oracle lap remain bit-identical; synthetic tests verify swapping tyre/thermal policies cleanly at 360 Hz. |
| **ARCH-14** | **Consumables Simulation: Tyre Wear, Thermal Zones, Fuel Burn & Simulation Damage** | Extend `libs/drive` (`Vehicle`, `VehicleDamage`) with inner/middle/outer tyre carcass/surface temperatures, dynamic tyre pressure, progressive grip degradation from wear, fuel tank mass & consumption rate (affecting chassis weight & balance), brake rotor thermal fade, and mechanical damage channels (engine, transmission, aero, suspension, clutch, steering). | `ARCH-13` | L | Synthetic and oracle-compared FM3/FM4 stint tests verify fuel mass delta, thermal curves, wear drop-off, and mechanical power/drag penalties. |
| **ARCH-15** | **Car-to-Car Soft/Rigid Collision, Drafting & Pit-Lane Physics** | Upgrade `libs/drive` multi-car contact resolution (accurate OBB/capsule impulse, rubbing, spin-outs, damage transfer), slipstream/drafting wake cones, pit-lane speed limiter, pit-lane autopilot spline handoff, and pit-stop service timer (tyre change, refuel, damage repair). | `ARCH-14` | M | Multi-car pack stress test (16 cars on circuit) runs deterministically at 360 Hz with zero tunneling or NaN impulses. |
| **ARCH-16** | **Generalized PI / Virtual-Lap Performance Predictor** | Support both FH1/FH2 database/virtual-lap PI calculation and FM3/FM4 `AI/PerfPrediction/carperfpred.bin` physics-driven PI evaluation so upgraded & tuned cars compute exact retail PI and class letters across all 4 titles. | `ARCH-09`, `ARCH-13`, `RE-10` | M | Stock & upgraded PI values match retail `gamedb.slt` / oracle within ±1 PI across FH1, FH2, and FM3 car corpuses. |

### 3.5 Unified World & Track Architecture (`ARCH-17`–`ARCH-22`)

| ID | Item | Description | Dependencies | Size | Exit Gate |
| --- | --- | --- | --- | :-: | --- |
| **ARCH-17** | **Unified `IWorldBackend` Interface (Open World, Circuit, Point-to-Point)** | Abstract `libs/world` behind `IWorldBackend` providing common queries to `shift_render` and `shift_drive`: active render batches/instances, `ICollisionWorld` surface/ray/wheel queries, environment lighting/sky probes, crowd/spectator instances, dynamic/smashable props, and world streaming/loading status. | `ARCH-01`, `ARCH-06` | L | FH1 Colorado runs through `OpenWorldBackend` with zero frame-time regression and identical world-polish test pass rate. |
| **ARCH-18** | **Generalized Open-World Backend (`OpenWorldBackend` — FH1 & FH2)** | Parameterize `OpenWorldBackend` to consume any ForzaTech 360 open world (`colorado` `FPVS 0x32`, `Anthem` `FPVS 0x33` / `HEXY 0x65`), reading world bounds, grid dimensions (`133×100` vs `154×111`), `.pvsz`, `.pgeo`, `.fiz`, `PhysicsDefinitions.bin`, optional `smashableslookup.bin`, and ribbon IDs from a `WorldManifest` instead of hardcoded constants. | `ARCH-17`, `RE-09` | L | Streams both Colorado and Anthem (FH2) asynchronously without main-thread hitches >2 ms. |
| **ARCH-19** | **New Circuit-Track Backend (`CircuitTrackBackend` — FM3 & FM4)** | Implement a dedicated circuit/point-to-point track loader for Turn 10 tracks (`Tracks/<TrackName>/bin.zip` + `Ribbon_XX/`): parses `FPVS` `0x18` (and FM4 variant), loads full-track or ribbon-scoped `.bix`/`.bin` scenery into `WorldGpu` persistent arenas, handles reverse/variant ribbons, curbs/rumble strips, trackside brake markers, animated flags/marshals, and `.crowd` grandstand packs. | `ARCH-17`, `RE-09`, `RE-10` | XL | Loads and renders FM3 Laguna Seca, Maple Valley, Le Mans, and Fujimi Kaido into `WorldGpu` with GPU frustum + Hi-Z culling at <2 ms GPU on desktop RTX-class / <12 ms on UHD-class iGPU. |
| **ARCH-20** | **Monolithic Circuit `.col` Collision Reader & BVH8 Builder** | Implement clean-room parser for FM3/FM4 monolithic per-ribbon `.col` collision meshes (e.g. 1–3 MB spatial-grid collision meshes with per-triangle surface IDs, walls, curbs, gravel traps, and pit barriers), building Shift Engine's SIMD AVX2/NEON BVH8 acceleration structure (`ICollisionWorld`). | `ARCH-17`, `RE-09`, `RE-20` | L | Ground-height & surface-ID queries match Cobalt Shift oracle within ≤1 cm along full laps of Laguna Seca and Fujimi Kaido. |
| **ARCH-21** | **Unified Track Spline, Racing Line & Pit-Lane System (`IRacingLineProvider`)** | Unify FH1/FH2 `OWTM` `.owt` + `.nav` route splines with FM3/FM4 `MLPDataStart` `.geo` (centerline/widths/banking), `.irt` (ideal racing line), `.seg` (sector splits & start/finish/checkpoint planes), and `.pit` (pit entry/box/exit splines) behind `IRacingLineProvider` consumed by Race AI, 3D Driving Line, Minimap, and Sector Timing. | `ARCH-17`, `RE-10` | M | All FH1 `.owt` and 100% of FM3 Disc 1 + Disc 2 `.geo`/`.irt`/`.seg`/`.pit` files load into unified spline queries with unit test coverage. |
| **ARCH-22** | **Dynamic Trackside Props, Skidmarks, Grass & Smashable Abstraction** | Decouple smashable cones/barriers/signs/tyre walls (`CollObjects.xml`, `PhysicsDefinitions.bin`, `smashableslookup.bin`), procedural grass/trees, and persistent rubber/skidmarks/marbles per world backend so circuit tracks get persistent racing-line rubber & tyre barriers while open worlds keep breakable fences/boards. | `ARCH-18`, `ARCH-19` | M | Circuit tyre-wall/cone physics and open-world smashable pooling pass headless deterministic tests. |

### 3.6 Renderer, Lighting, Sky & Livery Pipeline (`ARCH-23`–`ARCH-28`)

| ID | Item | Description | Dependencies | Size | Exit Gate |
| --- | --- | --- | --- | :-: | --- |
| **ARCH-23** | **Pluggable `ISkyLightingModel` (Baked Track, IBL Multi-TOD, Dynamic 24h Sky)** | Generalize `showroom_sky` / `showroom_env` / `tod` into three first-class racing lighting models: (1) **Static Baked Track** (`TrackSettings.xml` + `staticCarCubemap.xpr`, FM3), (2) **Multi-TOD Image-Based Lighting (IBL)** (per-track sky domes + environment probe sets + HDR reflections, FM4), and (3) **Dynamic 24h Procedural Sky** (`realtimesky.zip` + `dynamicpost.zip` + post zones, FH1/FH2). | `ARCH-04`, `RE-12` | L | Each lighting mode produces clean HDR output across Vulkan, Metal, DX12, and WebGPU without shader permutation explosion. |
| **ARCH-24** | **Shader-Family Material Mapper (ForzaTech 360 Unified)** | Generalize `world_frag.glsl` and `showroom_frag.glsl` material decoding via data-driven `MaterialProfile` tables per title (`fh1`, `fh2`, `fm3`, `fm4`) covering asphalt detail/road-strip blending, curbs, rubbered-in racing grooves, car paint clearcoat/metallic/flake/matte/carbon, glass/interior, and brake rotor thermal glow. | `ARCH-23`, `RE-12` | L | All 56+ SPIR-V and 42+ WGSL shaders pass `check-shader-portability.py`; no regressions on FH1 world/car captures. |
| **ARCH-25** | **Cockpit In-World Render-to-Texture Surface (`DigitalGauges` & Mirrors)** | Add GPU render-to-texture targets bound directly to vehicle interior material slots so FM3/FM4's 151 Anark UI4 `DigitalGauges/Dash_*.zip` scenes render crisply onto cockpit LCDs/HUD displays at native resolution alongside 3-band/rearview mirrors and live analog needles. | `ARCH-04`, `UI-14` | M | Cockpit LCD renders live RPM/gear/speed/lap/telemetry UI4 scenes at ≥60 Hz with <0.15 ms GPU cost. |
| **ARCH-26** | **Showroom, Homespace & Autovista Camera/Room Host** | Generalize `hub_room` (`uiautoshow`, `uiworkshop`, `uipaintshop`) to host any 3D UI room (`UITrack`, `UIWhite`, `UILivery`, `UIupgrades` in FM3; FM4 Homespaces & Autovista hangars/studios), `HomeSpaceCams.xml`, `UICarTargetCameraPresets.xml`, interactive orbit/walkaround cameras, and animated car-part states (doors, hood, trunk, engine bay, convertible roof, active aero). | `ARCH-04`, `ARCH-12` | M | Renders all FH1, FH2, FM3, and FM4 showroom rooms with interactive part-opening animation support. |
| **ARCH-27** | **GPU Virtual-Canvas Livery & 1,000-Layer Vinyl Compositor** | Upgrade the livery renderer into a high-precision GPU decal compositor supporting Top/Left/Right/Front/Rear/Wing UV projections, up to 1,000 vinyl layers per side, grouped/nested vinyl layer groups, metallic/matte mask channels, per-car seam bleed handling (preventing edge gaps), and 2048²/4096² mipmapped output cached per car. | `ARCH-04`, `ARCH-12`, `RE-20` | L | Composits complex 500+ layer FM3/FM4/FH2 liveries in <4 ms on GPU and matches Cobalt Shift / FM3-ReGPU livery reference captures without seam gaps. |
| **ARCH-28** | **Multi-Title Photo Mode & Replay Camera Suite** | Generalize Photo Mode (shutter speed/motion blur, aperture/DoF, exposure, contrast, color, sepia, vignette, free-cam bounds) and Replay Director (TV trackside cameras, chase/orbit/bumper/wheel cams, slow-mo, scrub bar, telemetry overlay) across open-world and circuit titles. | `ARCH-04`, `ARCH-21` | M | Deterministic replay playback and high-res screenshot export work identically on open-world and circuit races. |

### 3.7 Audio & Video Pipeline Generalization (`ARCH-29`–`ARCH-33`)

| ID | Item | Description | Dependencies | Size | Exit Gate |
| --- | --- | --- | --- | :-: | --- |
| **ARCH-29** | **Multi-Version FMOD Ex `FEV1` Reader (`0x3700` & `0x4000`)** | Extend `libs/audio/fev` to parse both `FEV1` version `0x3700` (FM3) and `0x4000` (FH1/FH2, and intermediate FM4 versions), exposing event definitions, parameter envelopes, 3D rolloffs, and DSP chains through a backend-neutral `IAudioEventBank` interface (ready for FMOD Studio `.bank` in XB1). | `ARCH-06`, `RE-09` | M | Corpus test parses 100% of `.fev` files across FH1 (34), FH2 (47), and FM3 (39 + 6 Disc 2) with 0 errors. |
| **ARCH-30** | **Unified Music & Radio Scheduler (MP3 Radio + Loose XMA Soundtrack)** | Abstract `libs/audio/radio` into `IMusicDirector` supporting: (1) Multi-station licensed radio with DJ state rules, idents, skill songs, and custom user playlists (FH1/FH2), and (2) Context-driven menu/race soundtrack playback streaming **loose `.xma` tracks** (FM3's 79 `Audio/Music/*.xma` files and FM4's soundtrack) on the background decoder thread. | `ARCH-29` | M | Lock-free RT audio thread streams FM3 loose `.xma` music and FH1/FH2 MP3 radio with 0 xruns and instant menu↔race crossfade. |
| **ARCH-31** | **Engine, Tyre, Surface & Cockpit Acoustics Calibration Profiles** | Parameterize `EnginePlayer`, `SfxEngine`, `WorldAcoustics`, `BackfireTimerConfig`, and `AudioMixerSnapshots` per game so FM3/FM4's rawer motorsport intake/exhaust/transmission whine, curb rumble, pit-lane ambience, and tunnel/grandstand reverb load cleanly from each title's XML/FEV configs. | `ARCH-29` | M | Isolated audio stem capture tests pass within ±1.5 dB envelope tolerance against each title's live oracle. |
| **ARCH-32** | **Generalized Voiceover & Narration Pipeline** | Unify FH1's `satnav_vo`, `codriver_vo`, and `vo_player` into `IVoDirector` with priority queues, ducking snapshots, and subtitle triggers supporting FH2's Ben/Ashley/ANNA sat-nav, FM3's career/menu VO, and FM4's Top Gear / Autovista Jeremy Clarkson & narrator commentary. | `ARCH-29` | S | Subtitle sync, mixer ducking, and locale fallback pass synthetic unit tests for all 4 titles. |
| **ARCH-33** | **Pluggable FMV Decoder (`WMV9`, `Bink 1 .bik`, Future `Bink 2 .bk2`)** | Extend `fmv_player` via `IVideoDecoder` to decode both `.wmv` (WMV9 + WMA Pro, FH1/FH2) and **`.bik` (Bink 1 video + Bink audio, FM3's 9 disc movies and FM4)** cleanly via FFmpeg (`libavcodec`/`libavformat`) with synchronized subtitle XML playback and WebGPU/Android fallback. | `ARCH-04` | M | 100% of FH1 (9 `.wmv`), FH2 (19 `.wmv`), and FM3 (9 `.bik`) retail videos decode with A/V sync within ±15 ms. |

### 3.8 Gameplay Systems, Career & Persistence Separation (`ARCH-34`–`ARCH-39`)

| ID | Item | Description | Dependencies | Size | Exit Gate |
| --- | --- | --- | --- | :-: | --- |
| **ARCH-34** | **Core `RaceDirector` & Multi-Mode Rules Engine** | Extract title-agnostic race orchestration in `libs/race`: Circuit Race (laps, grid, standing/rolling starts, pit stops, multi-class buckets, yellow/dirty-lap flags), Point-to-Point / Sprint, Time Trial / Hot Lap / Rivals Ghost, Drag (staging tree, reaction time, 1/4–1 mile splits), Drift (angle/speed/line zone scoring), Showcase, and Elimination/Head-to-Head. | `ARCH-01`, `ARCH-21` | L | Headless synthetic race suite validates all 8 race modes deterministically. |
| **ARCH-35** | **Generalized Racing AI Framework (`IRacingAiBrain`)** | Split `libs/drive/ai_driver` into shared vehicle-control mechanics (speed planner, friction-circle braking, overtaking, avoidance, pit-stop strategy, difficulty scalars, optional rubberbanding) driven by either open-world `OWTM` lines (FH1/FH2) or circuit `MLPDataStart` `.irt`/`.geo`/`.pit` lines (FM3/FM4). | `ARCH-21`, `ARCH-34` | L | 8–16 car AI fields complete clean laps on both open-world and circuit tracks without pileups, matching oracle finish-time distributions within 3%. |
| **ARCH-36** | **Unified Garage, Full Tuning Setup & Upgrade Catalog** | Extend `libs/garage` to support full Motorsport tuning parameters (tyre pressures, final drive + 6–10 gear ratios, camber/toe/caster, anti-roll bars, spring rates, ride height, rebound/bump damping, front/rear downforce, brake balance/pressure, accel/decel/center diff) persisted per car and applied live into `Vehicle` physics, plus upgrade-install discounts (FH1 signs, FH2 perks, FM3/FM4 manufacturer affinity). | `ARCH-09`, `ARCH-13` | M | Changing every tuning slider measurably alters vehicle telemetry/handling and persists across save/load. |
| **ARCH-37** | **Open-World Activity Framework (`shift_activities`)** | Generalize `libs/freeroam` into a data-driven open-world activity engine (collectible boards/signs, barn finds, speed traps/zones, road discovery, skill chains, roaming AI/drivatars, destination hubs/car meets, bucket-list/challenge triggers) parameterized by `games/fh1` and `games/fh2`. | `ARCH-03`, `ARCH-18` | M | FH1 freeroam tests pass unchanged; framework accepts FH2's 150 bonus boards, 10 barn finds, 30 bucket lists, and 6 hubs as pure configuration. |
| **ARCH-38** | **Title-Scoped Career Save Format & Legacy Importer Plugin API** | Refactor `libs/profile` so saves are versioned, title-scoped JSON/binary bundles (`saves/<game_id>/<profile>/`) with rolling backups and LAN Wi-Fi sync. Introduce `IProfileImporter` plugins for read-only import from Pinyon Shift (FH1), Lavender Shift (FH2), Cobalt Shift / FM3-ReGPU (FM3), FM4 oracle, and Xenia plaintext exports — plus FM3→FM4 loyalty import! | `ARCH-02`, `RE-14` | M | Multi-title save round-trip, backup/restore, and LAN sync tests pass; zero cross-title save collisions. |
| **ARCH-39** | **Multi-Title Mod Overlay & Native Mod API (`shift_mod_api` v2)** | Extend `libs/cars/mods` and `shift_mod_api.h` with `game_id` targeting in `mods.toml`, title-version compatibility checks, VFS file overlays, SQLite DB patch mods, shader/texture mods, and custom car/track pack hooks. | `ARCH-05`, `ARCH-09` | S | FH1 mods keep working with backward compatibility; mods scoped to `fm3` never mount when launching `fh2`. |

### 3.9 Multi-Game Launcher, Cross-Platform Packaging & CI (`ARCH-40`–`ARCH-44`)

| ID | Item | Description | Dependencies | Size | Exit Gate |
| --- | --- | --- | --- | :-: | --- |
| **ARCH-40** | **Multi-Game Library UI in `shift-launcher`** | Upgrade `apps/launcher` into a multi-game racing library: left game-selector rail (FH1, FH2, FM3, FM4, future titles), per-game Setup (supporting Disc 1 + Disc 2 + TU + DLC), per-game Saves/Import, per-game Mods/Radio, shared Graphics/Controller calibration, and per-game Android Wi-Fi Sync. | `ARCH-02`, `ARCH-07`, `ARCH-38` | L | Launcher manages all installed titles cleanly on Windows, Linux/Steam Deck, and macOS with full gamepad navigation. |
| **ARCH-41** | **Android Multi-Game `SetupActivity` & Storage Manager** | Extend Android's launcher-first APK (`SetupActivity` + `DriveActivity`) to host multiple installed titles, stream Disc 1/Disc 2/DLC from internal storage or SD card, support per-title Wi-Fi Sync, and preserve Adreno Turnip + per-device graphics presets. | `ARCH-07`, `ARCH-40` | M | Single `shift-drive-arm64.apk` installs and launches FH1, FH2, and FM3 on Android arm64 without re-packaging per title. |
| **ARCH-42** | **WebGPU / WASM Multi-Game OPFS Support** | Extend `site/play/` and `apps/carview/webgpu/` to detect dropped `.iso` title (FH1/FH2/FM3/FM4), mount Disc 1 + optional Disc 2 into title-scoped OPFS folders, and select the matching `IGameModule` in the browser. | `ARCH-02`, `ARCH-07` | M | Dropping FH1, FH2, or FM3 ISO onto `/play/` detects the title and boots into showroom/drive in WebGPU. |
| **ARCH-43** | **Multi-Title Corpus & Synthetic CI Test Matrix** | Parameterize `*-corpus` apps (`forza360-corpus`, `car-corpus`, `ui4-corpus`, `track-corpus`, `audio-corpus`) to run against `SHIFT_GAME_ROOT_<TITLE>` locally (skipping with exit code `77` when unset) while running 100% synthetic multi-game unit tests in GitHub Actions CI. | `ARCH-06`, `ARCH-09` | M | CI stays 100% synthetic & fast (<5 min); local 4-disc sweep validates every parser across FH1, FH2, FM3, and FM4. |
| **ARCH-44** | **Documentation Site Multi-Game Architecture & Player Guides** | Update `site/pages/` and `site/features.toml` once multi-game support lands, covering multi-title setup, per-game feature parity status, and `site/build.py` link validation. | `ARCH-40` | S | `python site/build.py` passes with 0 broken links/anchors and accurate multi-game coverage tables. |

---

## 4. Future-Readiness Track: Xbox One ForzaTech & Non-Forza Racing Games (`FUT-*`)

These items ensure **nothing** built for FH2/FM3/FM4 hardcodes 360-era or Turn-10-only assumptions, and define the staged on-ramp for the next generation of ports.

### 4.1 Xbox One ForzaTech Readiness (`FUT-01`–`FUT-10`)
*(Informed by empirical inspection of Xbox One ForzaTech packages: UWP/XVD `Mount/media/`, `.minizip`, `.swatchbin`, `.modelbin`, `.plib`/`.lightdb`/`.lightrtudb`, `hdrskies/`, `weather/`, `FMOD Studio .bank`, `Bink 2 .bk2`, `drivatarglobalcache`, `gamedb.slt`.)*

| ID | Item | Architectural Seam / Work Needed | Dependencies | Size | Readiness Gate |
| --- | --- | --- | --- | :-: | --- |
| **FUT-01** | **64-Bit Little-Endian & XVD/UWP Container VFS Plugin** | Add `XvdContainer` / `UwpMount` + `.minizip` / LZ4-Zstd archive readers to `shift_vfs` (`ARCH-05`), ensuring all core asset loaders are endian-neutral (`ByteReader` configurable LE/BE). | `ARCH-05`, `ARCH-08` | M | Synthetic LE archive + `.minizip` tests pass; zero big-endian assumptions in `shift_core`. |
| **FUT-02** | **`.swatchbin` Texture Codec (DXGI BC1–BC7 + HDR BC6H)** | Add `swatchbin` decoder to `ITextureCodec` supporting XB1/PC DXGI block-compressed formats (BC4, BC5, BC6H, BC7, sRGB/linear, texture arrays, cubemaps, streaming mip tails) into `shift_rhi`. | `ARCH-08` | M | Synthetic `.swatchbin` BC1–BC7 + BC6H upload passes on Vulkan, Metal, DX12, WebGPU. |
| **FUT-03** | **`.modelbin` / `.carbin` v2 Geometry & Material Loader** | Create `formats/forzatech_xb1` module reading XB1 little-endian `.modelbin` / `.carbin` v2 meshes, PBR material swatches (albedo, metalness, roughness, clearcoat, normal, AO), and Forzavista animation rigs into canonical `VehicleMeshAsset`. | `ARCH-12`, `FUT-02` | L | Synthetic `.modelbin` loads cleanly into `shift_render` PBR car shader. |
| **FUT-04** | **XB1 Open-World & Circuit World Format (`.plib`, `.lightdb`, `.lightrtudb`, `.track`)** | Design `IWorldBackend` extension for XB1 streaming libraries (`.plib` prop libraries, `.lightdb`/`.lightrtudb` precomputed/runtime lighting databases, `.track`, `.deform_ban` deformable terrain/snow/mud maps). | `ARCH-17`, `ARCH-23` | XL | Format spec & prototype loader render an XB1 track/world sector into `WorldGpu`. |
| **FUT-05** | **Full Physically Based Rendering (PBR) Car & World Material Pipeline** | Extend `shift_render` shaders with a dedicated metallic-roughness PBR + multi-lobe car clearcoat + wet-surface roughness/puddle darkening path alongside legacy 360 shading profiles. | `ARCH-24`, `FUT-02` | L | PBR material validation sphere & wet/dry asphalt transition pass visual/shader-portability checks. |
| **FUT-06** | **Dynamic Weather, Wetness, Puddles & Seasons System** | Extend `ISkyLightingModel` (`ARCH-23`) and `ITyreModel` (`ARCH-13`) with dynamic rain/storm/snow precipitation, `hdrskies/` time-lapse sky domes, animated screen/windshield raindrops + wipers, standing-water puddle hydroplaning, dynamic grip interpolation (dry↔damp↔wet↔snow/ice), and seasonal foliage/terrain swaps. | `ARCH-13`, `ARCH-23`, `FUT-05` | XL | Synthetic dry→rain→puddle test smoothly shifts sky, road reflections, wiper animation, and tyre hydroplaning grip. |
| **FUT-07** | **FMOD Studio `.bank` Audio Backend (`audio/fmod_studio`)** | Implement clean-room FMOD Studio `.bank` / `.strings.bank` container parser (RIFF `FSB5` Vorbis/FADPCM/PCM + Studio event/parameter/bus metadata) behind `IAudioEventBank` (`ARCH-29`). | `ARCH-29` | L | Parses XB1 `.bank` headers & plays decoded `FSB5` engine/SFX streams on Shift Engine's lock-free RT mixer. |
| **FUT-08** | **Bink 2 (`.bk2`) Video Decoder Integration** | Wire FFmpeg's Bink 2 / fallback decoder into `IVideoDecoder` (`ARCH-33`) for XB1 Forza intro and showcase movies. | `ARCH-33` | S | Decodes synthetic/local `.bk2` video + audio stream with A/V sync. |
| **FUT-09** | **XB1 UI Runtime Seam (Scaleform GFx / HTML-Gameface UI5)** | Keep `IUiRuntime` (`UI-01`) clean so Scaleform SWF/GFx or newer ForzaTech UI5/HTML-based frontends plug into `shift_ui` without altering `shift_runtime` or `shift_render`. | `UI-01` | L | Mock non-Anark `IUiRuntime` plugin passes full screen-stack, input-routing, and audit-harness tests. |
| **FUT-10** | **Drivatar Local Cache & Offline Roster Adapter** | Support reading XB1 `drivatarglobalcache` / AI driver behavior profiles (aggression, braking point variance, overtake style, livery assignment) into `IRacingAiBrain` offline without Xbox Live. | `ARCH-35` | M | AI field exhibits differentiated per-driver aggression/line profiles driven by data tables. |

### 4.2 Non-Forza Racing Game Readiness (`FUT-11`–`FUT-20`)
*(Scoped strictly to racing games: e.g., sim racers, arcade street racers, rally/off-road racers, combat/boost racers — Project Gotham, Midnight Club, Burnout, Need for Speed, DiRT/GRID, Gran Turismo, Test Drive Unlimited, Blur, Split/Second.)*

| ID | Item | Architectural Seam / Work Needed | Dependencies | Size | Readiness Gate |
| --- | --- | --- | --- | :-: | --- |
| **FUT-11** | **Non-SQLite Catalog & Metadata Providers (`ICatalogProvider`)** | Ensure zero core engine modules assume `gamedb.slt` exists. Support XML, JSON, INI, binary table, and custom struct-array car/track/event catalogs through `ICatalogProvider`. | `ARCH-09` | M | Synthetic JSON-backed non-Forza test cartridge boots full showroom, race, and garage with no SQLite file. |
| **FUT-12** | **Arcade & Simcade Handling Plugin Suite** | Add modular vehicle-physics extensions to `shift_drive` (`ARCH-13`) that non-Forza racers require: arcade drift-angle lock/assist, nitrous/boost tanks & recharge mechanics (near-miss/drift/oncoming/drafting), slipstream slingshot, stunt/air-control torque, crash-cam/takedown impact detection, and simplified 4-wheel raycast arcade suspensions. | `ARCH-13`, `ARCH-15` | L | Synthetic arcade-racer test cartridge runs deterministic boost/drift/near-miss physics at 120–360 Hz. |
| **FUT-13** | **Generic Coordinate-System & Unit Normalization Layer** | Formalize a canonical engine coordinate convention (right-handed or left-handed Y-up meters, documented explicitly) with automatic handedness/up-axis/unit transform adapters at `IVehicleAssetLoader`, `IWorldBackend`, and `IRacingLineProvider` boundaries so games authored in Z-up, centimeters, or opposite handedness import cleanly without duplicating shaders or physics math. | `ARCH-12`, `ARCH-17` | S | Synthetic Z-up & flipped-handedness track/car test passes collision, camera, and rendering parity checks. |
| **FUT-14** | **Generic Track/World Importer Contract (Heightfield + Spline Road + Arbitrary Mesh)** | Ensure `IWorldBackend` and `ICollisionWorld` support non-Forza world representations: heightfield terrains with splatmaps, procedural spline-extruded roads, sector/chunk streaming grids, and arbitrary indexed triangle-mesh tracks (e.g., RenderWare, EGO, Chameleon, GT formats) without needing `FPVS`/`HEXY`/`.fiz`. | `ARCH-17`, `ARCH-20` | M | Synthetic heightfield + spline-road + custom-mesh track loads, streams, collides, and renders via `WorldGpu`. |
| **FUT-15** | **Generic Vehicle Skeleton & Articulation Contract** | Generalize `VehicleMeshAsset` beyond Forza's fixed part-slot IDs: support arbitrary named bone/part hierarchies (detachable bumpers/doors/hoods, pop-up headlights, motorcycle lean/fork compression/rider IK, open-wheel exposed suspension wishbones, monster-truck/rally long-travel suspension, animated spoilers/exhaust flaps). | `ARCH-12` | M | Synthetic open-wheel + animated-wing + pop-up-headlight test vehicle articulates cleanly in showroom and drive. |
| **FUT-16** | **Non-Forza Audio Backend Seams (Wwise, XACT, Custom Bank/Stream)** | Keep `shift_audio` RT mixer strictly decoupled from FMOD concepts (`IAudioEventBank` + `IEngineSynthSource`), allowing Wwise `.bnk`/`.wem`, Xbox 360 XACT `.xwb`/`.xsb`, Criterion/EA SNS/ASF, or standard OGG/Opus/WAV sample packs to drive engine pitch/load loops, SFX, and dynamic music. | `ARCH-29`, `ARCH-30` | M | Synthetic WAV/Opus sample-bank plugin drives full engine synth + collision SFX + music on RT mixer. |
| **FUT-17** | **Non-Forza UI Runtime & HUD Composition Seams** | Support registering external UI runtimes via `IUiRuntime` (Scaleform GFx/SWF, Xbox 360 XUI `.xur`/`.xui`, Flash-like vector trees, or declarative JSON/retained HUD layouts) using Shift Engine's shared GPU 2D/3D batched renderer, glyph atlas, and `tools/ui-parity-diff.py` harness. | `UI-01`, `RE-28` | M | Declarative non-Anark test HUD renders and passes `ui-parity-diff.py` at 1280×720 and 4K. |
| **FUT-18** | **Flexible Progression, Economy & Event-Mode Plugin Hooks** | Decouple `shift_race` and `shift_profile` from Forza-specific currency/PI/wristband assumptions: allow custom scoring systems (kudos/style points, reputation/heat/police pursuit meter, takedown count, championship points, license tests, sponsor goals) via `IGameModule` hooks. | `ARCH-34`, `ARCH-38` | M | Synthetic "Kudos / Boost / License Test" mode passes headless race & profile persistence tests. |
| **FUT-19** | **Multi-Platform Disc & Archive Setup Extensions** | Keep `shift_setup` container-agnostic so future ports can add PS2/PS3/GC/Wii/PC/Xbox-Original container extractors (ISO9660/UDF, PS3 PKG/PSARC, PC loose/BIG/VIV/BND2) alongside XISO/STFS/XVD. | `ARCH-07`, `ARCH-08` | S | Plugin registration API documented and verified with synthetic ISO9660 test fixture. |
| **FUT-20** | **Synthetic Non-Forza Racing Reference Cartridge (`games/demo_arcade`)** | Build a tiny, 100% synthetic, zero-copyright arcade circuit/open-road test cartridge using procedural geometry, JSON catalog, arcade drift/boost physics, WAV audio, and non-Anark UI to continuously prove in CI that **Shift Core has zero hidden ForzaTech dependencies**. | `FUT-11`–`FUT-18` | M | Runs headlessly in CI (`ctest -LE corpus`) on every PR, catching accidental Forza coupling immediately. |
