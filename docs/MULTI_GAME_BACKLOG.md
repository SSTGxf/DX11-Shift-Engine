# Shift Engine — Multi-Game Racing Porting Backlog

> **Master Program Plan** for evolving Shift Engine from a single-title *Forza Horizon* (2012, Xbox 360) engine into a clean-room, multi-game **racing engine** supporting **Forza Horizon 2 (Xbox 360)**, **Forza Motorsport 3 (Xbox 360)**, and **Forza Motorsport 4 (Xbox 360)**, with architectural seams ready for **Xbox One ForzaTech titles** and **non-Forza racing games**, targeting **≥99% UI parity**.

---

## 1. Scope, Principles & Hard Boundaries

### 1.1 Racing-Games-Only Scope
Shift Engine is strictly scoped to **racing games**. Every abstraction introduced for multi-game support must serve vehicle racing domains directly and must **never** drift into a general-purpose game engine:

- **In scope (first-class engine primitives):**
  - Vehicles (chassis, suspension, tyres, drivetrain, aero, brakes, damage/deformation, lamps, cockpit gauges, liveries/paint, upgrades/tuning, PI/class rating).
  - Driving environments: **open-world streaming maps** (FH1, FH2, future XB1 Horizon, Burnout/TDU/MCLA), **closed-circuit tracks with multi-ribbon layouts & pit lanes** (FM3, FM4, future FM5–7/GT/PGR), and **point-to-point / rally stages** (FH1 Rally, Fujimi Kaido, DiRT/WRC).
  - Racing simulation & AI: fixed-timestep deterministic vehicle physics (sim, simcade, and arcade handling plugins), racing-line & traffic AI, rubberbanding, pit stops, rewind, replays, ghosts/rivals, driving line, telemetry UDP, wheel FFB & gamepad rumble.
  - Racing presentation: multi-API HDR renderer (Vulkan 1.3, Metal 3, DirectX 12, WebGPU), vehicle/environment PBR & legacy shaders, dynamic 24h sky / IBL / weather, photo mode, showroom/Autovista cameras, and **pluggable UI runtimes targeting ≥99% retail UI parity**.
  - Racing progression & media: career/season/championship/road-trip directors, event restrictions & rewards, garage/autoshow/upgrade/tuning/livery loops, spatial vehicle/engine/tyre/collision audio, radio/music/co-driver/VO, FMV playback, multi-profile saves, mod overlays.
- **Explicitly out of scope (never build into core):**
  - General-purpose ECS/visual scripting, RPG dialogue/inventory systems, FPS combat/navigation meshes, general skeletal animation state machines beyond seated drivers/pit crews/cutscene actors, online multiplayer servers/Xbox Live/auction-house backend emulation (offline stubs & local ghost/save sync only until single-player parity closes).

### 1.2 Independent Implementation & Asset-Hygiene Boundary
Every backlog item across all titles follows Shift Engine's pragmatic **single-session independent-implementation policy** (see [CONTRIBUTING.md](../CONTRIBUTING.md)):

1. **Single-session RE + implementation:** Contributors and AI agents may inspect local player discs, run live recompilation oracles, and use Ghidra/traces in the **same session** as writing `shift-engine` code. There is no rigid two-session Chinese wall.
2. **Unified home for specs & RE workbench tools:** Multi-title format/behavior specs (`docs/specs/`, `docs/formats/`) and offline RE workbench scripts (`tools/re/`) live directly inside `shift-engine` and may include technical RE notes and addresses where useful. Recomp-specific runtime hooks and probes stay in each oracle repository (`horizon1-recomp`, `lavender-shift`, `cobalt-shift`, and the FM4 oracle repo).
3. **Hard source & release guardrails:** Engine implementation files (`libs/`, `apps/`, `tests/`) must be independently written C++20/GLSL/WGSL — never copy-pasted decompiler output, disassembly listings, guest function symbols, or generated translation macros (`tools/check-provenance.py`). Shipped release packages must never contain retail game files, assets, save/encryption keys, shader microcode, PowerPC code, or game-data fingerprints (`tools/check-binary-content.py`).
4. **Bring your own discs:** Players always supply their own retail disc images, extracted folders, title updates, and DLC packages. Zero retail data ever enters this repository or shipped binaries.

### 1.3 Port Ordering & Strategic Rationale

```text
  [RE & Oracle Tooling] ----+
                            |
  [Core Arch Decoupling] ---+---> [99% UI Parity (Anark UI4)]
                            |             |
                            v             v
                    1. FH1 Gold Template (validate decoupling + 99% UI)
                            |
                            v
                    2. FH2 (Xbox 360)  <-- Lowest risk (~81% code & 100% DB superset of FH1;
                            |              live oracle exists in Lavender Shift)
                            v
                    3. FM3 (Xbox 360)  <-- Introduces circuit-track, pit-stop, tuning, DigitalGauges,
                            |              Bink, FEV1 0x3700; live oracle exists (Cobalt Shift / FM3-ReGPU)
                            v
                    4. FM4 (Xbox 360)  <-- Builds on FM3 circuit stack + Autovista, IBL/TOD, Pirelli tyres,
                            |              Rivals, Top Gear; requires Stage-0 FM4 oracle bootstrap
                            v
                    5. Future Readiness (XB1 ForzaTech + Non-Forza Racing Games)
```

- **Why FH2 (360) first:** Empirical disc inspection confirms FH2 (360) shares the same ZIP/LZX container, identical `.xds` (`v3`), identical `.carbin` (`0x11`/`0x10`), identical `FEV1` (`0x4000`), near-identical open-world format (`FPVS` `0x33` vs `0x32`, `HEXY` `0x65`, `.pvsz`/`.pgeo`/`.fiz`/`.nav`), a **strict superset** `gamedb.slt` (all 221 FH1 tables + 39 new tables, only 10 column diffs), and Anark UI4 (279 scenes), with ~81% executable function overlap against FH1 v4 and a working ShiftGlue oracle (`Lavender Shift`). It validates the multi-game abstraction before tackling a different world architecture.
- **Why FM3 (360) second:** FM3 introduces Turn 10's **circuit-track architecture** (20+ discrete tracks, multi-ribbon layouts, monolithic `.col` collision, `FPVS` `0x18`, `MLPDataStart` `.geo`/`.irt`/`.seg`/`.pit` AI/pit data, `carperfpred.bin`), **151 Anark UI4 `DigitalGauges`**, `.carbin` `0x0D`/`0x0B`, `FEV1` `0x3700`, loose `.xma` music, `.bik` video, Disc 2 STFS `_merge.slt`/`.sql` database patches, full tuning/telemetry, and 1,000-layer vinyl groups — **with a working live oracle** (`Cobalt Shift` on ShiftGlue + `FM3-ReGPU` cross-check).
- **Why FM4 (360) third:** FM4 inherits Turn 10's FM3 circuit foundation and adds Autovista, IBL multi-TOD track lighting, Pirelli tyre physics, World Tour, Rivals, and Top Gear. Because FM4 does not yet have a ShiftGlue recompilation oracle, bootstrapping the FM4 oracle runs in parallel with FM3 implementation so FM4 enters execution with full oracle coverage.

---

## 2. Empirical Cross-Title Format & Subsystem Matrix

Measured directly from retail Xbox 360 disc trees (FH1, FH2, FM3 Disc 1 + Disc 2) and Xbox One ForzaTech archives (FH2 F&F XB1, FH4 DLC), with FM4 interpolated from Turn 10's 360 lineage (to be confirmed in `FM4-01` disc census):

| Subsystem / Format | FH1 (360, 2012) | FH2 (360, 2014) | FM3 (360, 2009) | FM4 (360, 2011) | XB1 ForzaTech (Future) | Non-Forza Racers (Future) |
| --- | --- | --- | --- | --- | --- | --- |
| **Disc / Container** | XISO + STFS (TU4, DLC) | XISO + STFS (TU2, F&F) | 2× XISO (Disc 1 + Disc 2 STFS) | 2× XISO + TU + STFS DLC | XVD / UWP / `.minizip` | ISO / Folder / PKG / Archive plugin |
| **Archive Codec** | ZIP + XMem LZX (method 21) | ZIP + XMem LZX (method 21) | ZIP + XMem LZX (method 21) | ZIP + XMem LZX (method 21) | ZIP / `.minizip` / LZ4-Zstd | Pluggable `IArchiveCodec` |
| **Database** | `gamedb.slt` (221 tables) | `gamedb.slt` (260 tables; 221/221 superset of FH1, 10 col diffs) | `gamedb.slt` (177 tables; 163 shared w/ FH1, 14 unique) + Disc 2 `_merge.slt`/`.sql` | `gamedb.slt` (~190–210 tables) + Disc 2 / TU merge DBs | `gamedb.slt` (extended) + XML/JSON | Pluggable `ICatalogProvider` (SQLite/XML/BIN/JSON) |
| **Textures** | `.xds` (`v3`), `.xpr`, `.dds` | `.xds` (`v3`, identical), `.xpr`, `.dds` | `.xds` (`v3`, identical), `.xpr`, `.dds`, `.tga` | `.xds` (`v3`), `.xpr`, `.dds` | `.swatchbin` (DXGI BCn, LE) | `.dds` / `.ktx2` / `.tex` / custom via `ITextureCodec` |
| **Car Models** | `.carbin` (`0x11`/`0x10`), 180+ base zips, `brakes/*.rmb.carbin` | `.carbin` (`0x11`/`0x10`, identical), 218 car zips | `.carbin` (`0x0D`/`0x0B`), 316 Disc 1 + Disc 2 zips, `Brakes/*.rmb.carbin` | `.carbin` (`0x0E`–`0x11`) + Autovista hero LODs | `.modelbin` / `.carbin` v2 (64-bit LE) | Pluggable `IVehicleAssetLoader` |
| **World / Track** | Open world (`colorado`): `bin.zip` (230k entries), `FPVS` `0x32`, `HEXY`, `.pvsz`, `.pgeo`, `.sh` | Open world (`Anthem`): `bin.zip` (221k entries), `FPVS` `0x33`, `HEXY` `0x65`, `.pvsz`, `.pgeo`, `.sh` | Circuit tracks (20+ D1 + D2): per-track `bin.zip` (`.bix`/`.bin`/`.fxobj`), `FPVS` `0x18`, `.crowd`, multi-ribbon | Circuit tracks (26+ D1 + D2 + Top Gear): per-track `bin.zip`, `FPVS`, `.crowd`, IBL lighting variants | Open world / circuits: `.plib`, `.lightdb`, `.lightrtudb`, `.track` | `IWorldBackend` (OpenWorld / Circuit / Stage) |
| **Collision** | Tiled `.col` (`133×100`) + 16,934 `.fiz` + `PhysicsDefinitions.bin` | Tiled `.col` (`154×111`) + 28,888 `.fiz` + `PhysicsDefinitions.bin` + `smashableslookup.bin` | Monolithic per-ribbon `.col` (1–3 MB each, e.g. `9×11` grid; no `.fiz`) | Monolithic per-ribbon `.col` | `.col` / `.deform_ban` | `ICollisionWorld` (BVH / Heightfield / Mesh) |
| **AI & Navigation** | `colorado.nav`, `OWTM` `.owt` (46), `aiopenworld.zip` | `Anthem.nav`, `.owt`, `aiopenworld.zip`, `.fcx`/`.fcr` car recordings | `MLPDataStart` `.geo`, `.irt`, `.seg`, `.pit` + `carperfpred.bin` | `MLPDataStart` `.geo`/`.irt`/`.seg`/`.pit` + `carperfpred.bin` + Rivals | `.nav`, `.owt`, `drivatarglobalcache` | `IRacingLineProvider` + `ITrafficGraph` |
| **Lighting & Sky** | Dynamic 24h `realtimesky.zip` + `dynamicpost.zip` + post zones | Dynamic 24h `realtimesky.zip` + `dynamicpost.zip` (360 has no rain) | Baked per-track (`TrackSettings.xml`, `staticCarCubemap.xpr`, no `realtimesky`) | Per-track IBL + multi-TOD lighting presets (Morning/Noon/Dusk) | `hdrskies/`, `timeofday/`, `weather/` (rain/seasons) | `ISkyLightingModel` (Baked / IBL / Dynamic24h / Weather) |
| **UI Runtime** | **Anark UI4** (`UI.zip`: 230+39 `.bgf`/`.bsg`/`.fbf`), 16 `.dt` VFonts, 113 `.str`, 4,373 `.xds` | **Anark UI4** (`UI.zip`: 279 `.bgf`/`.bsg`/`.fbf`), 16 `.dt` VFonts, 126 `.str`, 4,301 `.xds` | **Anark UI4** (`UI.zip`: 115 D1 + 109 D2 `.bgf`/`.bsg`/`.fbf`) + **151 `DigitalGauges` UI4**, 11 `.dt`, 76 `.str`, 4,152 `.xds` | **Anark UI4** + `DigitalGauges` + `.dt` VFonts + `.str` + Autovista HUD | Scaleform / Gameface / HTML UI | Pluggable `IUiRuntime` (Anark / Scaleform / XUI / Custom) |
| **Audio** | FMOD Ex `FEV1` `0x4000` + FSB4/XMA2 + MP3 radio | FMOD Ex `FEV1` `0x4000` + FSB4/XMA2 (1,029) + MP3 radio | FMOD Ex `FEV1` `0x3700` + FSB4/XMA2 + 79 loose `.xma` music | FMOD Ex `FEV1` + FSB4/XMA2 + music + Clarkson/VO | **FMOD Studio `.bank`** (244+ banks) | Pluggable `IAudioAssetBackend` (FMOD Ex / Studio / Wwise / XACT) |
| **Video / FMV** | WMV9 (`.wmv`, 9 files) | WMV9 (`.wmv`, 19 files) | **Bink 1** (`.bik`, 9 files) | `.bik` or `.wmv` (verify in `FM4-01`) | **Bink 2** (`.bk2`) | Pluggable `IVideoDecoder` (FFmpeg / Bink / VP9) |
| **Live Oracle** | **Pinyon Shift** (complete) | **Lavender Shift** (working) | **Cobalt Shift** + **FM3-ReGPU** (working) | **None yet** (Stage-0 bootstrap required) | Native PC / XB1 captures | Native / Emulator / Recomp oracle |

---

## 3. Backlog Document Suite

Every domain and port has a dedicated, actionable backlog with itemized IDs, dependencies, effort sizes (`S`/`M`/`L`/`XL`), clean-room specs required, and quantitative acceptance gates:

| Document | Prefix | Scope & Contents |
| --- | --- | --- |
| [docs/backlog/RE_TOOLS_AND_ORACLES.md](backlog/RE_TOOLS_AND_ORACLES.md) | `RE-*` | Clean-room dual-role tooling, cross-title binary/RTTI/DB/format/shader RE workbench, Lavender Shift & Cobalt Shift oracle harnesses, FM4 oracle bootstrap, and automated 99% UI capture/diff/trace tools (`RE-01`–`RE-29`). |
| [docs/backlog/ENGINE_ARCHITECTURE.md](backlog/ENGINE_ARCHITECTURE.md) | `ARCH-*`, `FUT-*` | Decoupling `shift-engine`'s 14 libs + `carview` (163k LOC) + `launcher` into racing-scoped core + format families + pluggable `IGameModule` cartridges (`ARCH-01`–`ARCH-44`), plus XB1 ForzaTech (`FUT-01`–`FUT-10`) and Non-Forza Racing (`FUT-11`–`FUT-20`) readiness tracks. |
| [docs/backlog/UI_PARITY_99.md](backlog/UI_PARITY_99.md) | `UI-*` | Quantitative ≥99% UI parity standard, `IUiRuntime` abstraction, complete multi-version Anark Gameface UI4 engine (`shift_ui_anark`), retiring all 3,154 hand-drawn `ui4::` retail calls, `DigitalGauges`, typography/CJK, 3D UI rooms, and per-game screen matrices (`UI-01`–`UI-28`). |
| [docs/backlog/PORT_FH2_360.md](backlog/PORT_FH2_360.md) | `FH2-*` | Complete *Forza Horizon 2* (Xbox 360 + TU v2 + optional F&F) port backlog from Stage-0 census through release (`FH2-01`–`FH2-36`). |
| [docs/backlog/PORT_FM3_360.md](backlog/PORT_FM3_360.md) | `FM3-*` | Complete *Forza Motorsport 3* (Xbox 360 Disc 1 + Disc 2 Ultimate Collection) port backlog including circuit architecture, pit stops, tuning/telemetry, DigitalGauges, 1,000-layer vinyl editor, and Season Play (`FM3-01`–`FM3-42`). |
| [docs/backlog/PORT_FM4_360.md](backlog/PORT_FM4_360.md) | `FM4-*` | Complete *Forza Motorsport 4* (Xbox 360 Disc 1 + Disc 2 + TU + DLC) port backlog including Stage-0 oracle bootstrap, Autovista, IBL multi-TOD lighting, Pirelli tyres, World Tour, Rivals, and Top Gear (`FM4-01`–`FM4-38`). |

---

## 4. Program Phases & Master Milestones

Each milestone has an explicit, measurable go/no-go gate. No port advances past a milestone until its automated corpus, oracle parity, performance, and clean-room checks pass.

| Phase | Milestone | Objective | Primary Dependencies | Quantitative Exit Gate |
| --- | --- | --- | --- | --- |
| **Phase 0** | **MG-0: RE Workbench & Multi-Title Foundation** *(In Progress — `RE-01`, `RE-05`, `RE-08`, `RE-10`, `RE-25`, `RE-28`, `RE-29` Done)* | Stand up multi-title clean-room RE tools, disc/DB/format/UI census across FH1/FH2/FM3, and initiate FM4 Stage-0 oracle bootstrap. | `RE-01`–`RE-14`, `RE-25`–`RE-27`, `FM4-01` | 100% file/archive/DB/UI inventory published for FH1, FH2, FM3; provenance & spec linters pass multi-title rules; FM4 oracle route selected. |
| **Phase 1** | **MG-1: Core Racing Engine Decoupling** *(DONE — `ARCH-01`–`ARCH-15`, `ARCH-17`–`ARCH-36`, `ARCH-38`–`ARCH-40`, `ARCH-43`, `ARCH-44` Done; `ARCH-41` Android & `ARCH-42` WebGPU multi-game pending; FH1 gameplay extracted into `games/fh1/gameplay`, core headers scrubbed of `fh1data/`/`fh1::`, unified `IGameModule` boot + full HDR RGBA16F post-chain [Hable filmic, 5-level bloom, GTAO/SSAO, SSCS, FXAA, 3D LUTs, contact AO shadows, projected night headlights, roughness-prefiltered IBL cubemaps] + PBR car/cubemap/VFX + 1,000-layer livery + Rewind/Replay/Photo Mode + STFS Disc 2 streaming host + updated multi-game docs site for `fh1`/`fh2`/`fm3`/`demo_arcade`)* | Refactor `shift-engine` into title-agnostic racing core (`shift_core`, `shift_vfs`, `shift_catalog`, `shift_forzatech360`, `IGameModule`), extract FH1 into `games/fh1`, add multi-game launcher & setup. | `ARCH-01`–`ARCH-44` | FH1 passes 100% of existing 90 unit test suites, corpus tests, benchmark parity (±2% vs v0.3.2), and zero `colorado`/`fh1::` leaks in core headers. |
| **Phase 2** | **MG-2: 99% UI Parity Engine (FH1 Gold Template)** *(In Progress — `UI-01`–`UI-17`, `UI-19`–`UI-27`, `RE-28`, `RE-29` Done; `UI-28` In Progress with synthetic UI4/shell/localization suites active in CI & `ui-parity-diff.py --self-test`/`--strict` verified; retail `.dt` VFont loading [FH2 16 fonts, FM3 11 fonts], GPU atlas dirty-patch flushing, `.xds` car thumbnails/manufacturer logos/title logo, retail FH2 `Hud/Dials/*` tachometer, Southern Europe `Map/background/low-0-0.xds` World Map, and GPU `.dt` VFont DigitalGauge verified at 720p & 1440p Retina)* | Complete `shift_ui` + `shift_ui_anark` runtime, retire all hand-drawn retail `ui4::` chrome in FH1, validate with automated UI oracle diff harness. | `UI-01`–`UI-25`, `RE-25`–`RE-29` | **100%** of FH1 reachable retail screens scene-driven; **≥99.0% mean SSIM** (no screen <97.5%) and **≤1.0 px median anchor error** vs Pinyon Shift at 1280×720; 100% `ui4audio.xml` cue match. |
| **Phase 3** | **MG-3: Forza Horizon 2 (360) Complete Port** *(In Progress — `FH2-02`–`FH2-09`, `FH2-10`–`FH2-33` Done; `FH2-35` In Progress [desktop + provenance/binary-content verified, Android/WebGPU/UI oracle SSIM gate pending]; full HDR RGBA16F post-chain + contact AO shadows + projected night headlights, 16 retail `.dt` VFonts + `.xds` car thumbnails/make logos/HUD dials, 4-ring far-horizon Anthem streaming + `.pgeo` secondary props + Mediterranean Sea water plane + `PostProcessingZones_Safe.xml` regional grading [`CoteDAzureCoast`/`AmalfiCoast`/`Provence`/`Tuscany`], 14 multi-model `Anthem.nav` traffic + 6 roaming Horizon Drivatars with 3D-to-2D `.dt` VFont overhead pills, Speed Trap camera gantries + PB flash banners + live Skill Chain counter/banking, Bonus Board debris VFX, unit-accurate `gamedb.slt` per-car physics/PI/ratings [15/15 cars 4/4 grounded], live FH2 upgrades/tuning, real `Radio_Music.fsb` [85 tracks] + `Radio_VO_EN.lst` DJ cues + `cars/Engines` XMA2 loops + off-road gravel/Doppler audio, interactive pan/zoom `h_map` World Map with Fast Travel & activity icons, 5×5 Perks Grid & Horizon Wheelspin, Autoshow manufacturer filter, cockpit + Rearview Mirror RTT, volumetric 24h sky, TU2 overlay & 5 `.fcx` Showcases verified at 720p & 1440p Retina)* | Deliver full playable FH2 (360 + TU2) on Shift Engine: Southern Europe open world, 218 cars, Road Trips, Bucket Lists, Perks, Car Meets, Showcases, Radio, ≥99% UI parity. | `MG-1`, `MG-2`, `RE-15`–`RE-17`, `FH2-01`–`FH2-36` | All 218 cars pass M1 silhouette IoU ≥0.97; Anthem world streams within budget; physics lap within 2% of Lavender Shift; career & save import verified; UI ≥99.0% SSIM vs Lavender Shift. |
| **Phase 4** | **MG-4: Forza Motorsport 3 (360) Complete Port** *(In Progress — `FM3-02`, `FM3-03`, `FM3-06`–`FM3-10`, `FM3-12`–`FM3-16`, `FM3-18`–`FM3-24`, `FM3-26`–`FM3-32`, `FM3-34`–`FM3-38`, `FM3-42` Done; interactive `MultiGameShell`, retail `.str` localization, zero-extraction Disc 2 STFS streaming [510 cars, 145 tracks, Fujimi Kaido 2.55M tris], `surfaceTypes.xml` [53 surfaces], multi-class LMP1/GT2 blue-flag AI, 1,000-layer livery editor, Rewind/Pit Stops/3D braking line/Photo Mode/Replay Director, live 512×128 Rearview Mirror RTT & 3D `DigitalGauges`, XPR cubemaps, 3-cascade CSM, real `FSB4`/XMA2 audio, Bink 1 intros, and clean provenance/binary-content audits verified)* | Deliver full playable FM3 (Disc 1 + Disc 2) on Shift Engine: circuit-track backend, 360 Hz physics/pit/wear/fuel, 151 `DigitalGauges`, Season Play, Tuning, 1,000-layer Livery, ≥99% UI parity. | `MG-1`, `MG-2`, `RE-18`–`RE-20`, `FM3-01`–`FM3-42` | 100% Disc 1 + Disc 2 cars & tracks parse and render; 360 Hz lap time within 1.5% of Cobalt Shift / FM3-ReGPU; all 151 `DigitalGauges` render live; UI ≥99.0% SSIM vs Cobalt Shift. |
| **Phase 5** | **MG-5: Forza Motorsport 4 (360) Complete Port** *(In Progress — `FM4-01`, `FM4-03`, `FM4-04`, `FM4-07`, `FM4-08`, `FM4-09`, `FM4-13`, `FM4-14`, `FM4-18`, `FM4-19`, `FM4-25`, `FM4-26`, `FM4-27`, `FM4-29`, `FM4-32` Done)* | Deliver full playable FM4 (Disc 1 + Disc 2 + TU + DLC) on Shift Engine: Autovista, IBL multi-TOD tracks, Pirelli tyre physics, World Tour, Rivals, Top Gear, ≥99% UI parity. | `MG-4`, `RE-21`–`RE-24`, `FM4-01`–`FM4-38` | 100% Disc 1 + Disc 2 + Autovista cars & tracks render; Pirelli lap within 1.5% of FM4 oracle; Autovista interactive hotspots & VO work; UI ≥99.0% SSIM vs FM4 oracle. |
| **Phase 6** | **MG-6: Cross-Platform Release & Future Readiness** *(In Progress — `ARCH-40`, `ARCH-43`, `ARCH-44`, `FM3-42`, `FUT-20` Done; `ARCH-41` Android & `ARCH-42` WebGPU multi-game pending; synthetic non-Forza `games/demo_arcade` cartridge running in CI)* | Ship unified multi-game builds (Windows, Linux/Steam Deck, macOS, Android, WebGPU) and validate XB1 ForzaTech & Non-Forza racing plugin seams with synthetic proof-of-concept cartridges. | `ARCH-40`–`ARCH-44`, `FUT-01`–`FUT-20` | Zero-bake streaming works for all 4 titles across desktop/Android/Web; `check-provenance.py` & `check-binary-content.py` clean; synthetic XB1-format & non-Forza arcade plugin test cartridges pass CI. |

---

## 5. Program-Level Risk Register & Mitigations

| ID | Risk | Severity | Affected Ports | Mitigation / Fallback |
| --- | --- | --- | --- | --- |
| **RK-01** | **FM4 has no ShiftGlue oracle yet** — without a live FM4 oracle, physics handling, IBL lighting, and 99% UI parity cannot be verified quantitatively. | **Critical** | FM4 | Run `RE-21`–`RE-24` (FM4 Stage-0 oracle bootstrap) in parallel with FH2/FM3. Evaluate ShiftGlue FM4 recomp vs automated FM4-ReGPU / Xenia Canary harness at a 2-week Stage-0 gate. |
| **RK-02** | **Anark UI4 version drift & undocumented contracts** — FM3 (`2009`) vs FH2 (`2014`) span 5 years of Anark UI4 evolution; 3,154 legacy hand-drawn `ui4::` calls in `carview` risk creating a hybrid maintenance trap. | **High** | All 4 titles | Build `shift_ui_anark` against a combined 4-disc FBF/BSG/BGF corpus test (`UI-02`) before porting screens; enforce a strict "no new hand-drawn retail UI" policy after `MG-2`. |
| **RK-03** | **FM3/FM4 monolithic `.col` & circuit `FPVS` `0x18` differences** — circuit tracks do not use FH1's `.fiz`/`.pgeo`/`.pvsz`/`HEXY` open-world pipeline. | **High** | FM3, FM4 | Timebox circuit `.col` + `FPVS` `0x18` + `bin.zip` material decode (`FM3-04`–`FM3-07`) with Cobalt Shift frame-dump & ground-query correlation (`RE-19`). Fallback for PVS: compute GPU-driven frustum + Hi-Z occlusion directly (already proven in `WorldGpu`). |
| **RK-04** | **FM3/FM4 1,000-layer vinyl editor & UV projection parity** — vinyl gaps and compositing mismatches are notoriously subtle (confirmed in FM3-ReGPU `VINYLISSUES.md`). | **Medium-High** | FM3, FM4, FH2 | Implement GPU virtual-canvas decal baker (`ARCH-27`, `FM3-29`) validated against Cobalt Shift / FM3-ReGPU livery reference captures (`RE-20`). |
| **RK-05** | **Monolithic `apps/carview` (163k LOC) decoupling regression** — refactoring 68 Colorado-coupled and 98 FH1-gameplay-coupled files could break FH1 parity. | **High** | FH1, all ports | Strangler-fig refactor behind `IGameModule` (`ARCH-01`–`ARCH-04`) gated on existing FH1 unit tests (80+ suites), campaign E2E tests (`test-campaign-e2e.py`), and `benchmark.py` at every PR. |
| **RK-06** | **Over-abstraction beyond racing scope** — trying to support XB1 and non-Forza games could turn Shift Core into a bloated generic engine that hurts frame time on handhelds/WebGPU. | **Medium** | Core, Android, Web | Keep core data-oriented (POD structs, SoA arrays, compile-time or coarse-grained module boundaries — never virtual dispatch per vertex/particle/tyre substep). Gate every `ARCH-*` PR on 8-car race frame-time budgets. |
| **RK-07** | **Retail asset or translated-code leakage across 4 titles** — inspecting multiple discs and recomps in the same session increases accidental asset/macro/key leakage into commits or releases. | **High** | All repos | Extend `tools/check-provenance.py` (`RE-02`) on `libs/`/`apps/`/`tests/` for generated-code macros across all toolchains (ReXGlue/XenonRecomp/ReGPU) and keep `tools/check-binary-content.py` strict on every multi-disc release build. |
| **RK-08** | **Bink (`.bik`/`.bk2`) & WMV9 licensing/decoding across platforms (Android/WebGPU)** — FM3 uses `.bik`, FH1/FH2 use `.wmv`, XB1 uses `.bk2`. | **Medium** | FM3, FM4, XB1, Web | Use FFmpeg's clean-room `bink` / `wmv3` decoders (`ARCH-33`) with optional offline transcode fallback in setup/WebGPU OPFS pipeline where codec support is constrained. |

---

## 6. Global Backlog Size Summary

| Track | Document | Items | Focus |
| --- | --- | ---: | --- |
| RE Tools & Oracles | `docs/backlog/RE_TOOLS_AND_ORACLES.md` | 29 (`RE-01`–`RE-29`) | Clean-room pipeline, static RE workbench, FH2/FM3/FM4 oracles, automated UI diffing |
| Core Architecture | `docs/backlog/ENGINE_ARCHITECTURE.md` | 44 (`ARCH-01`–`ARCH-44`) | Multi-game racing core, format families, circuit + open-world backends, launcher/setup |
| 99% UI Parity | `docs/backlog/UI_PARITY_99.md` | 28 (`UI-01`–`UI-28`) | `IUiRuntime`, complete Anark UI4 engine, `DigitalGauges`, FH1 gold-template migration |
| FH2 (360) Port | `docs/backlog/PORT_FH2_360.md` | 36 (`FH2-01`–`FH2-36`) | Southern Europe world, Road Trips, Bucket Lists, Perks, Car Meets, 218 cars, 279 UI scenes |
| FM3 (360) Port | `docs/backlog/PORT_FM3_360.md` | 42 (`FM3-01`–`FM3-42`) | Circuit tracks, Disc 2 packs, 360 Hz physics/pits/wear, 151 DigitalGauges, Tuning, Livery, Season Play |
| FM4 (360) Port | `docs/backlog/PORT_FM4_360.md` | 38 (`FM4-01`–`FM4-38`) | FM4 oracle bootstrap, Autovista, IBL/multi-TOD, Pirelli tyres, World Tour, Rivals, Top Gear |
| Future Readiness | `docs/backlog/ENGINE_ARCHITECTURE.md` | 20 (`FUT-01`–`FUT-20`) | Xbox One ForzaTech formats/weather/FMOD Studio + Non-Forza racing plugins |
| **Total** | **6 backlog tracks** | **237 items** | Complete end-to-end roadmap |
