# Forza Horizon 2 (Xbox 360) — Stage-0 Empirical Asset & Container Census (`FH2-01`)

> Clean-room empirical format and container census for **Forza Horizon 2 (Xbox 360, Title ID `4D530AA4` + Title Update v2)** and the standalone **Forza Horizon 2 Presents Fast & Furious (Xbox 360, Title ID `4D530AB5` + Title Update v1)**. All counts and structural layouts were measured read-only against retail Xbox 360 disc images and signed STFS Title Update containers, documenting how FH2 (360) aligns with and extends the ForzaTech 360 baseline ([FORZATECH360_DELTAS.md](../formats/FORZATECH360_DELTAS.md)).

---

## 1. Disc, Standalone Edition & Title Update VFS Overlay

### 1.1 Title Identification & Executables

| Title | Title ID | Disc / Package Layout | Root Executables & Patch Files |
| --- | --- | --- | --- |
| **Forza Horizon 2** (Base Disc) | `0x4D530AA4` | XGD3 GDFX ISO / extracted folder (`Media/` root) | `default.xex`, `SpeechFacade_default.xex`, `XMediaFacade_default.xex` |
| **Forza Horizon 2 — Title Update v2** | `0x4D530AA4` | Signed STFS container (`0x000B0000`, mounted at `MountLayer::kTitleUpdate`) | `default.xexp`, `media.zip`, `Audio/VO/TU1_VO_<LOC>_Stream.fsb` + `.fev` (10 locales) |
| **FH2 Presents Fast & Furious** (Standalone + TU1) | `0x4D530AB5` | Standalone Xbox 360 package / disc + TU v1 STFS (`0x000B0000`) | `default.xex` (Execution Info header `0x00040006` Title ID `0x4D530AB5`), `default.xexp` (TU1), `Media/` Anthem subset + `_FnF` hero cars + Tej Parker VO |

Key VFS mounting and detection properties (`games/fh2/src/fh2_module.cpp`, `libs/setup/src/title_fingerprint.cpp`):

- **Zero-Extraction XGD3 Streaming:** Shift Engine mounts the retail 8.7 GB XGD3 ISO directly via `XisoMount` and opens large inner archives (including the 3.18 GB `Media/Tracks/Anthem/bin.zip`) through `StreamingZipArchive` using random-access range reads (`read_file_range()`).
- **Compression & Extra Fields:** Retail ZIP archives and TU `media.zip` exclusively use **ZIP Method 21 (Xbox 360 XMem LZX)** and **Method 0 (Stored)**, carrying the Turn 10 `0x1123` fast-payload-offset extra field for O(1) central-directory-to-payload seeking.
- **Title Update v2 Overlay Rules:** Mounting TU2 mounts the STFS root at `MountLayer::kTitleUpdate` and then mounts the embedded root `media.zip` at higher sub-priority (`sub_priority + 1`), auto-prefixing `"media"` when `media.zip` stores paths relative to `Media/` (`db/`, `gamemodes/`, `gametunablesettings/`, `tracks/`, `stringtables/`, `audio/`, `ui/`). Any `media/dlczips/*.zip` archives inside the STFS container mount at `sub_priority + 2`.
- **TU2 Localized Voiceover Streams:** TU2 ships 10-language patched voiceover banks under `Audio/VO/TU1_VO_<LOC>_Stream.fsb` paired with matching `.fev` event metadata alongside `default.xexp` and `media.zip`.
- **Fast & Furious Standalone Detection (`4D530AB5`):** `detect_fh2_edition()` classifies a mounted VFS as `Fh2EditionKind::kFastAndFurious` via: (1) XEX2 Execution Info optional header `0x00040006` matching `0x4D530AB5`, (2) VFS path markers (`4d530ab5`, `fastandfurious`, `_fnf`, or any of the 10 `_FnF` hero car packages), or (3) manifest/SKU text inspection.

---

## 2. Open World Census (`Media/Tracks/Anthem/`)

Southern Europe (`Anthem`) reuses the Colorado open-world streaming architecture with bumped container versions and a larger multi-part-flagged world archive.

### 2.1 Root Track Directory (`Media/Tracks/Anthem/`)

| File / Archive | Size / Count | Format & Role |
| --- | --- | --- |
| `bin.zip` | **3.18 GB** (multi-part-flagged ZIP; ~220,842 total entries) | Primary open-world streaming archive (XMem LZX Method 21 + `0x1123` fast-offset extra fields): **28,888** `.fiz` collision tiles, **37,531** `.bix` world textures (plus `_B.bix` base mip pairs), and **89,617** `.bin` visual chunk/prop/CAFF payloads (`.rmb.bin`, `.pgeo.bin`, `.pvsz.bin`, `.stx.bin`) |
| `Anthem.nav` | **996 KB** | Open-world road network graph: **19,615** nodes across **570** roads (right-hand European traffic, GPS solver, Drivatar routing, road discovery) |
| `Anthem.owr` / `Anthem.oww` | Binary descriptors | Open-world route and world region metadata |
| `ColorGradingLookup.dds` | **16,512 bytes** | 128-byte DDS volume header + 16×16×16 32-bit BGRA8 day color grading LUT (16,384 bytes payload) |
| `ColorGradingLookup_Night.dds` | **16,512 bytes** | 128-byte DDS volume header + 16×16×16 32-bit BGRA8 night color grading LUT (16,384 bytes payload) |
| `staticcarcubemap.xpr` | `XPR2` (`TXCM`) | Pre-baked environment reflection cubemap for vehicles and water |
| `TrackSettings.xml` | XML | Environment lighting, sky, and track rendering configuration |
| `airborne_challenges.xml` | XML | Jump / airborne challenge trigger definitions across Anthem |

### 2.2 Ribbon Metadata (`Media/Tracks/Anthem/Ribbon_00/`)

| File | Format / Measured Version | Role |
| --- | --- | --- |
| `Anthem_00.hex` | `HEXY` version **`0x65`** (`104 × 50` cell grid) | Spatial hex streaming index mapping world coordinates to active PVS zones |
| `Anthem_00.pvs` | `FPVS` version **`0x33`** (+1 over FH1 `0x32`) | Potentially Visible Set object, texture, and zone table |
| `Anthem_track_00.col` | `154 × 111` tile lattice | Static collision index referencing the 28,888 `.fiz` tiles inside `bin.zip` |
| `pvszlookup_00.dat` / `filenamemap_00.dat` | Binary lookup tables | Zone-to-payload and hash-to-member-name resolution for `bin.zip` |
| `PostProcessingZones_Safe.xml` | XML polygons | Regional post-processing and color-grading zone overrides across Southern Europe |
| `TimeOfDayA.xml` | XML keyframes | 24-hour sun/sky/fog/ambient/emissive and `day_color_grade`/`night_color_grade` curves |
| `Bucket_Challenges_StartEnd_Locations.xml` | XML coordinates | Start, trigger, and destination coordinates for all 30 Bucket List challenges |
| `GameObjs.xml` | XML placements | Interactive gameplay objects (Bonus Boards, Speed Traps/Zones, festival markers) |
| `CollObjs.xml` | XML placements | Dynamic/smashable world collision object placements |
| `ParticleEmitters.xml` | XML emitters | Ambient world VFX emitters (dust, spray, smoke, festival effects) |
| `SmashableEffects.xml` | XML rules | Debris, sound, and VFX bindings for smashable props (paired with `Media/smashableslookup.bin`) |

---

## 3. Track & Showroom Directories (`Media/Tracks/`)

FH2 ships **7** total directories under `Media/Tracks/`: the `Anthem` open world, five UI/render showrooms, and one test environment.

| Track Directory | Category | Verified Contents |
| --- | --- | --- |
| `Anthem` | Open World | 3.18 GB `bin.zip`, `Anthem.nav`, day/night `ColorGradingLookup*.dds`, `staticcarcubemap.xpr`, `TrackSettings.xml`, `airborne_challenges.xml`, `Ribbon_00/` |
| `uiautoshow` | Showroom (Autoshow) | `bin.zip`, `0.fiz` (48-triangle bounding shell), `staticcarcubemap.xpr`, `Ribbon_00/` (`uiautoshow_00.pvs`, `.hex`, `_track_00.col`) |
| `uiworkshop` | Showroom (Upgrade / Garage) | `bin.zip`, `0.fiz` (48-triangle bounding shell), `staticcarcubemap.xpr`, `Ribbon_00/` |
| `uipaintshop` | Showroom (Paint & Livery) | `bin.zip`, `0.fiz` (48-triangle bounding shell), `staticcarcubemap.xpr`, `Ribbon_00/` |
| `uithumbnail` | Render Room (Standard Thumbnails) | `bin.zip`, `0.fiz` (48-triangle bounding shell), `staticcarcubemap.xpr`, `Ribbon_00/` |
| `uithumbig` | Render Room (Large Thumbnails) | `bin.zip`, `0.fiz` (48-triangle bounding shell), `staticcarcubemap.xpr`, `Ribbon_00/` |
| `test` | Dev / Physics Test Track | `bin.zip`, `0.fiz` (48-triangle bounding shell), `staticcarcubemap.xpr`, `Ribbon_00/` |

Each non-Anthem showroom ships a compact `0.fiz` collision shell (48 triangles) encapsulating the studio bounds; see [FH2_BEHAVIORAL_DELTA.md](FH2_BEHAVIORAL_DELTA.md#27-showroom-10-m-fiz-bounding-shell-vs-studio-floor-grounding) for floor-grounding rules when the bounding canopy sits ~10 m above the studio floor.

---

## 4. Vehicles, Wheels, Physics & Recordings

| Asset Tree / Archive | Verified Count / Size | Format & Structural Notes |
| --- | --- | --- |
| `Media/cars/*.zip` | **219** `.zip` packages | Contains v5 `.carbin` models (`0x11`/`0x10`, `kind = 5` exterior/LOD0/cockpit with 28-byte packed vertex stride, `kind = 1` rotors/calipers), **2048×2048** `.xds` (`v3`) liveries/textures, `carattribs.xml`, and `shadersettings.xml` |
| `Media/db/gamedb.slt` | **260** SQLite tables | Strict superset of FH1's 221 tables (+39 new tables, 10 shared tables with added columns, 0 removed): **216** drivable/selectable cars, **51** makes, **630** track rows, **716** `EventRestrictions` rows |
| `Media/wheels/*.zip` | **417** wheel `.zip` packages | Stock and aftermarket rim `.carbin` geometry + `.xds` textures (paired with **120** `brakes/*.rmb.carbin` rotor/caliper models) |
| `Media/carrecordings/` | **273** recordings (**148** `.fcx` + **125** `.fcr`) | Big-endian v2 choreography files (`u32 version = 2`, `u8 flag`, `u32 track_count`, constant **34-byte** telemetry frames starting at offset 28: `tick_ms`, `time_s`, `control_flags`, `gear_flags`, XYZ position, 3× `i16` quantized orientation; **18,695** frames parsed across the full disc) for Barn Finds, Car Meets, Road Trips, and Showcases |
| `Media/physics.zip` | Physics archive | Surface grip/rolling-resistance definitions including `surfaceTypes.xml` (extended for Southern Europe cross-country fields, vineyards, dirt, gravel, mud, sand, shallow water) |
| `Media/PhysicsDefinitions.bin` | Binary table | Compiled chassis, tyre, and surface physics lookup tables |
| `Media/smashableslookup.bin` | Binary table | Smashable prop physics/material lookup table |
| `Media/Livery.zip` | **20 MB** | Manufacturer decals, vinyl shapes, and livery editor assets |

Note on car count reconciliation: `Media/cars/` holds **219** `.zip` archives on disc (including non-playable/traffic/preset/cover entries), while `Media/db/gamedb.slt` exposes **216** drivable/selectable vehicle rows (`IsDrivable` / `IsSelectable`) across 51 manufacturers.

---

## 5. Audio Census (`Media/audio/`)

All FH2 event banks use FMOD Ex **`FEV1` version `0x00400000`** (**47** `.fev` banks, matching FH1 and FM4), paired with **1,029** total FSB4/XMA2 `.fsb` sample banks across vehicles, radio, VO, world ambience, and UI.

| Audio Path / Bank | Measured Count / Layout | Naming & Content Details |
| --- | --- | --- |
| `Media/audio/cars/Engines/Soundbanks/LOD1/` | **970** `.fsb` engine banks | Structured signature naming: `<Cyl>[R]<N\|T\|S><Tier>_<Code>_<EngAmb\|Exh\|Int>.fsb` (e.g., `12N2_F365_Exh.fsb`, `2RN3_FBRX7_EngAmb.fsb`), separating exterior ambient (`_EngAmb`), exhaust (`_Exh`), interior (`_Int`), and `Traffic_*` banks |
| `Media/audio/Radio/Radio_Music.fsb` + `Radio_Music.lst` | **85** licensed music tracks (+ festival/menu cues) | Multi-subsound FSB4/XMA2 stream bank indexed line-for-line by `Radio_Music.lst` across **6** radio stations (**Horizon Pulse**, **Horizon Bass Arena**, **Horizon XS**, **Hospital Records**, **Ninja Tune**, **Innovative Leisure**) plus **Autoshow**, **PaintShop**, and **PreRace** festival cues (with `blank*` placeholder slots skipped) |
| `Media/audio/Radio/Radio_VO_EN.fsb` | Radio DJ / stinger bank | Station bumpers, stingers, and Horizon Festival DJ voiceovers (Ben & Ashley) |
| `Media/audio/Radio/SatNav_EN.fsb` | GPS / ANNA bank | Turn-by-turn navigation and destination arrival cues |
| TU2 `Audio/VO/TU1_VO_<LOC>_Stream.fsb` + `.fev` | **10** locale stream pairs | Title Update v2 localized speech patches mounted over base disc VO |

---

## 6. UI, Fonts, Localization & FMVs

### 6.1 Anark UI4 Scenes (`Media/UI.zip`)

| Metric | Measured Value | Notes |
| --- | ---: | --- |
| Total `.ui4` / scene member files | **787** | **279** `.bgf` behavior graphs + **254** `.bsg` scene graphs + **254** `.fbf` binary frame tracks (all 254 full scene sets parse with 0 failures; 57,247 total nodes, 1,160 non-quad geometries, 328 unique contracts) |
| Unique BGF action handler hashes | **7** | Identical 7-hash union across FH1/FH2/FM3 (`SetProperty`, `GotoSlide`, `GotoTime`, `Play`, `Pause`, `0x6444A519`, `0x06875030`) |
| Primary mapped shell & HUD scenes | **8 / 8** | `e3_startscreen` (Title), `035_d_loading` (Loading), `16_dynamic_loading_controller` (Controls), `947_hud` (Driving HUD), `925_pause_menu` (Pause Menu), `h_map` (Southern Europe Map), `4_c_ini_prerace` (Pre-Race), `924_post_race` (Post-Race) |

### 6.2 UI Textures, Fonts & Loading Tips

| Archive / File | Measured Size / Count | Notable Contents |
| --- | --- | --- |
| `Media/ui/Textures.zip` | **230 MB** (**4,301** `.xds` textures) | `Hud/Dials/*` (`MainBackRing.xds`, `MainBackRing_Inner.xds`, `Redline.xds`, `CenterRing.xds`, `Needle.xds`, `ABSOn.xds`, `ABSOff.xds`), `Map/background/low-0-0.xds`, `E3/LogoMedium.xds`, `Vehicles/Large/*`, `Manufacturers/*` |
| `Media/ui/Fonts.zip` | **16** `.dt` VFonts | Vector/distance-field UI fonts used across HUD, menus, and localized scripts |
| `Media/ui/LoadingDefs.xml` | **90** loading tips | Grouped tip definitions (`<group>` / `displaytime` / `Tips:IDS_*` keys) resolved via string tables |

### 6.3 Localization (`Media/StringTables/`)

- **14** locale ZIP archives under `Media/StringTables/`: **12** shipping player locales (`EN`, `GB`, `JP`, `FR`, `DE`, `ES`, `MX`, `IT`, `BR`, `CHT`, `PL`, `RU`) plus **2** development/localization diagnostic archives (`DEV`, `LOC`).
- Each locale archive contains **126** `.str` binary tables (`LSB2` format) totaling **14,580** localized entries, resolving `_&<packed_u32>` hashes across `Data_Car` (216/216 cars), `List_CarMake` (51/51 makes), `Tracks` (630/630 rows), UI4 contracts, and `LoadingDefs.xml`.

### 6.4 Full-Motion Videos (`Media/ui/Videos/`)

FH2 ships **19** WMV9 (`.wmv`) video files under `Media/ui/Videos/`:

| Video Path | Role |
| --- | --- |
| `PressStart.wmv` | Title / Press Start attract loop |
| `splash_intros/*.wmv` | Publisher/studio boot intros (including `Forza_Intro.wmv`) |
| `anthem/ToneVideo.wmv` | Horizon Europe opening tone montage prior to the Huracán arrival drive |
| `Ferry.wmv` | Mediterranean ferry arrival / crossing cinematic |
| `AmalfiIntro.wmv` | Coastal highway introduction sequence |
| `FestivalArrive.wmv` | Horizon Festival arrival and Road Trip briefing video |
| `PostFinalEvent.wmv` | Horizon Finale victory and credits sequence |
| `Barn_Find_01.wmv` .. `Barn_Find_10.wmv` | 10 individual Barn Find discovery & restoration reveal cutscenes |

---

## 7. Gameplay & Supporting Archives

| Archive | Measured Contents | Role |
| --- | --- | --- |
| `Media/aiopenworld.zip` | **90** `.owt` (`OWTM`) route files | Point-to-point, circuit, street, and cross-country AI racing lines and checkpoint splines for Anthem championships and Road Trips |
| `Media/gamemodes.zip` | Mode & world placement XMLs | `barnfinds.xml`, `bucketlist_activations.xml`, `career_event_activations.xml`, `Anthem_DestinationHUB.xml`, `Anthem_Workshops.xml` |
| `Media/carchallenges.zip` | **136** challenge XMLs | Per-car skill/speed/location challenge definitions (`Fh2CarChallengeRunner`) |
| `Media/gametunablesettings.zip` | `AIOpenWorld.xml`, `GlobalRegistry.xml` | Traffic density profiles, speed limits, festival Drivatar spawning, and open-world gameplay tunables |
| `Media/realtimesky.zip` | Sky dome textures & parameters | 24-hour volumetric cloud/moon assets (`RealTimeSkyAssets`) |
| `Media/dynamicpost.zip` | Post-processing templates & LUTs | Per-zone color grading, bloom, fog, and vignette parameter templates |
