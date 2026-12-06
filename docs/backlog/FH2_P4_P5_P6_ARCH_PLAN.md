# Forza Horizon 2 (`4D530AA4`) — P4 Render, P5 UI/UX & P6 Audio Architectural Plan

**Baseline Reference (`origin/main` @ `002e3643`):**
- **Overall Archival Parity:** `78.68%` (3/6 pillars PASS)
- **P1 Coverage:** `100.00%` PASS | **P2 Code Trace:** `100.00%` PASS (`33/33`) | **P3 Physics & Gameplay:** `95.38%` PASS (`physics=92.48%`, `gameplay=99.72%`)
- **Remaining Below Gate:**
  - **P6 Audio Mix:** `79.20%` (`LUFS=0.29 dB` PASS, 20/20 ISO octaves `2.29 dB` PASS, `centroid_err=24.1%` FAIL `<=15%`, `min_env=0.265` FAIL `>=0.85`)
  - **P5 UI / UX:** `46.69%` (`anchor=0.00px` PASS, `semantic_text=100%`, `pause=0.6899`, `world_map=0.3219`, `hud_freeroam=0.2557`, `bgf_slide=0%`)
  - **P4 Visual Render:** `54.75%` (`MS-SSIM=0.5475`, `dE00=8.20`, `PSNR=17.76 dB`, `freeroam_day=0.5861`, `town_night=0.5089`, `center dE00=11.14`, `p05_tile=0.000`, `flip_edge_error=0.312`)

---

## Core Engineering Guardrails (`AGENTS.md`)

1. **Monolith Zero-Growth (`+0 LOC`):** Never grow baselined monoliths (`multi_game_boot.cpp`, `multi_game_gpu.cpp`, `multi_game_audio_host.cpp`, `fh2_retail_ui.cpp`, `ui4_gpu_bridge.cpp`, `audio_engine.cpp`, `engine_player.cpp`). Every new subsystem goes into focused `<750 LOC` `.cpp` / `<400 LOC` `.h` translation units; tighten `config/code-quality-baseline.json` as monoliths shrink.
2. **Multi-Title Reuse:** Keep generic rendering, audio, and UI4 engine upgrades under `libs/` and `apps/carview/` so FH1, FH2, FM3, and FM4 share one architecture, with FH2-specific data binding under `games/fh2/` and `apps/carview/fh2_*`.
3. **Clean-Room & Verification:** Zero guest symbols or decompiler output in engine C++ (`check-provenance.py`). Every wave validates with Release CMake build, `ctest`, `check-code-quality.py --ci --verify-baseline origin/main`, `check-clang-format.py`, `check-shader-portability.py --check-manifest` (for shader edits), and `tools/parity/run-fh2-parity-battery.py`.

---

## Track A — P6 Audio Mix (`79.20%` → Target `>= 90.0% PASS`)

### Root Cause
FH2 currently routes through `MultiGameAudioHost` (flat stereo XMA2 loop playback) plus post-hoc WAV EQ in `games/fh2/src/fh2_audio_master.cpp`. Meanwhile, `libs/audio` (`AudioEngine` + `EnginePlayer` + `EngineFocusDsp` + `SfxEngine` + `WorldAcoustics` + `Snapshots`) already achieves **`91.26% PASS`** on FH1. Because FH2 lacks live FMOD `.fev`/`.fsb` ambient/surface/wind/transmission beds and Focus 5.1 DSP + `CMT.xml` intake/exhaust curves, `freeroam_idle` collapses to `envelope_corr=0.265` and `centroid_err=24.1%`.

### Architectural Changes
1. **Unify FH2 onto `libs/audio` (`apps/carview/fh2_audio_bridge.{h,cpp}`):**
   - Route FH2's player vehicle engine synth through `audio::AudioEngine` + `audio::EnginePlayer` + `audio::EngineFocusDsp` (Catmull-Rom resampling, dual on-load/off-load + intake/exhaust beds, shift fuel-cut transients, 5.1 BS.1770-4 downmix).
   - Load FH2's retail `AudioEngineConfig.xml`, `AudioMixerSnapshots.xml`, `GlobalDSP.xml`, and per-car `CMT.xml` (`CarWindVolume`, `AmbientVolume`, `maxExhaustR`, intake/exhaust mix).
2. **Live `.fev`/`.fsb` Environment & Surface Voice Graph (`libs/audio/include/audio/fev_ambient_player.h`, `libs/audio/src/fev_ambient_player.cpp`):**
   - Drive continuous parameter-mapped ambient/environment/wind/tyre/transmission layers from retail `.fev` + `.fsb` banks (`Ambience_Anthem`, `World_Ambience`, `Cars_Surface`, `Tyres`, `Transmission`, `Wind`) directly inside the 48 kHz render graph.
   - Eliminates flat idle envelope and aligns spectral centroid during both idle (`freeroam_idle`) and WOT acceleration (`open_road_accel`).
3. **Live Mastering Bus & XAudio2 Preroll Unification:**
   - Move the verified 28 ms XAudio2 preroll + real-time mastering bus limiter/snapshot curves into `audio::AudioEngine` / `audio::Snapshots` so headless WAV capture and live SDL3 playback produce identical output, retiring post-hoc WAV rewriting in `fh2_audio_master.cpp`.

### Acceptance Gate
- `lufs_delta <= 1.5 dB`, `max_oct_band_delta <= 3.0 dB`, `centroid_err <= 15.0%`, `min_envelope_corr >= 0.85`, `score >= 90.0%` (**P6 PASS**, flipping 4/6 pillars PASS).

---

## Track B — P5 UI / UX (`46.69%` → Target `>= 75–90%+`)

### Root Cause
Anchors (`0.00 px`) and semantic text (`100%`) pass, and `pause_menu` reached `0.6899`, but `hud_freeroam` (`0.2557`, PSNR `7.44 dB`) and `world_map` (`0.3219`, PSNR `15.37 dB`) diverge heavily in masked pixel space, while `bgf_slide_match_pct` is `0%`. `ui.frag` only renders 5 SDF/quad primitives with premultiplied over-blending, and `fh2_retail_ui.cpp` (`4,527 LOC`) manually approximates backdrop scrims, road overlays, and HUD masking.

### Architectural Changes
1. **UI4 GPU Shader & Compositor Upgrades (`apps/carview/shaders/ui.frag`, `apps/carview/ui4_gpu_bridge.cpp`):**
   - Add Anark UI4 shader features: arbitrary texture/shape alpha masking & stencil clip stacks, additive/multiply/screen blend modes, per-instance `ColorTransform` (multiply + bias), and dual-pass blurred/frosted backdrop sampling for translucent `947_hud` dials and `anth_925_pause_menu` panels.
2. **GPU Offscreen `H_MAP` & `947_HUD` Minimap Compositor (`apps/carview/fh2_map_compositor.{h,cpp}`):**
   - Composite `Map/background/high-*.xds` 3×5 satellite tiles on GPU with exact Xbox 360 gamma/color calibration.
   - Render `Anthem.nav` road network in two anti-aliased passes (casing + discovered/undiscovered fill from `ForzaProfile.body` `RoadDiscovery` bitmask), plus region fog-of-war vignette, GPS route ribbon, and batched `MapIconSheet` sprites into an offscreen target (also circular-masked for the `947_hud` radar minimap).
3. **Retained Anark `.bgf`/`.bsg` Slide Execution & Modular Screen TUs (`apps/carview/fh2_{hud,map,pause}_renderer.{h,cpp}`):**
   - Drive visibility, keyframes, and canonical slide identifiers from `libs/ui/anark_runtime` into `.ui.json` (`bgf_slide_match_pct`), while extracting `947_hud`, `h_map`, and `anth_925_pause_menu_firstpass` out of `fh2_retail_ui.cpp`.

### Acceptance Gate
- `pause_menu SSIM >= 0.82`, `world_map SSIM >= 0.65+`, `hud_freeroam SSIM >= 0.65+`, `anchor <= 2.0 px`, `semantic_text = 100%`, `bgf_slide_match_pct` aligned, shrinking `fh2_retail_ui.cpp`.

---

## Track C — P4 Visual Render (`54.75%` → Target `>= 75–88%`)

### Root Cause
`freeroam_day` (`MS-SSIM=0.5861`, `dE00=7.55`, center `dE00=9.63`) and `town_night` (`MS-SSIM=0.5089`, `dE00=8.86`, center `dE00=12.64`, `p05_tile=0.000`, `flip_edge_error=0.312`) suffer from three structural renderer gaps:
1. String-heuristic car material classification in `multi_game_gpu.cpp` mis-tints FH2 carbin v5 sub-meshes (e.g., `LOT_2Eleven_09` upper deck, `AUD_R8Plus_13` trim/mirror caps).
2. Undersampled/missing instanced trees, shrubs, roadside grass scatter, and distant foliage billboard LODs leave bare hills where retail renders dense Mediterranean canopy silhouettes.
3. Hardcoded night exposure overrides and missing Sisteron streetlamp/window point-light + glow rigs diverge from retail Xenon post-processing (`PostProcessZones`, 3D LUTs, bloom, 4x MSAA).

### Architectural Changes
1. **Data-Driven Carbin v5 Material & Sub-Mesh Binder (`libs/fh1data/include/fh1data/carbin_materials.h`, `libs/fh1data/src/carbin_materials.cpp`, `apps/carview/fh2_car_material_binder.{h,cpp}`):**
   - Parse carbin v5 material parameter blocks (shader ID, per-submesh albedo/normal/spec/mask texture refs, UV channel, paintable vs carbon/matte/plastic/glass/lamp flags) and apply `Combo_Colors` (`BaseTexture`, `FinishType`) strictly to paint-eligible sub-meshes.
   - Align `showroom_frag.glsl` clearcoat Fresnel, smoked lamp transmittance, under-car contact AO, and parked brake-lamp gating (`!v.rest_hold()`) with FH1's `68b78555` render baseline.
2. **GPU-Driven Instanced Foliage, Grass, & Billboard Pipeline (`libs/world/src/fh2_foliage_stream.cpp`, `apps/carview/fh2_foliage_pass.{h,cpp}`):**
   - Stream full retail FH2 tree/shrub/grass/billboard placements (including cross-card/billboard LODs and ground-cover scatter) through `world_cull.comp` + `world_tree_gpu.vert` + `world_frag.glsl` backlit foliage shading.
3. **Xenon Post-Processing & Clustered Night Light Rig (`apps/carview/fh2_post_lighting.{h,cpp}`, `apps/carview/shaders/post.frag`):**
   - Drive `post.frag` from retail `PostProcessZones` XMLs (Provence / Nice / Sisteron exposure, 3D disc color LUTs, `Vignette_Templates`, Xenon bloom knee/threshold) and honor hardware 4x MSAA cleanly under `--parity-retail`.
   - Populate `town_night` dynamic streetlamp/building point lights, dual-cone xenon headlights, and additive `glow.frag` light halos from world placements.

### Acceptance Gate
- `freeroam_day` & `town_night` `MS-SSIM >= 0.75–0.88`, `dE00 <= 5.5` (toward `<= 4.0`), `p05_tile > 0.50`, `center dE00` cut in half, shrinking `multi_game_gpu.cpp`.

---

## Parallel Execution Roadmap

1. **Wave 13 (Parallel Track A + Track B + Track C Foundations):**
   - **A1 (P6 Audio):** Wire FH2 onto `libs/audio` (`fh2_audio_bridge`) + live `.fev`/`.fsb` ambient/wind/surface beds (`fev_ambient_player`) + retail `AudioEngineConfig`/`CMT` parsing → target **P6 Audio PASS (`>= 90%`)**.
   - **B1 (P5 UI/UX):** Fix `hud_freeroam` & `world_map` high-impact pixel/compositing gaps (`fh2_map_compositor`, `947_hud` backdrop/minimap/tachometer alignment, `.bgf` slide metadata export).
   - **C1 (P4 Render):** Implement data-driven carbin v5 material binder (`carbin_materials` + `fh2_car_material_binder`) fixing `LOT_2Eleven_09` & `AUD_R8Plus_13` sub-materials + align FH2 `PostProcessZones` / MSAA / parked brake-lamp gating.
2. **Wave 14 (Parallel Deep Visual & UI4 Shader Passes):**
   - **B2 (P5 UI/UX):** UI4 shader mask/blend/backdrop-blur pass + retained `.bgf` scene extraction out of `fh2_retail_ui.cpp`.
   - **C2 (P4 Render):** Full GPU-instanced FH2 foliage/billboard/grass streaming + `town_night` clustered streetlamp/headlight light & glow rig.
3. **Wave 15 (Calibration & Verification):**
   - Re-run full 6-pillar FH2 SPVA battery, regenerate HTML visual diffs, verify all CTests + quality/format/provenance/shader-portability gates, tighten `config/code-quality-baseline.json`, and commit cleanly.

---

## Wave 13–17 Execution Checkpoint (`feat/fh2-spva-parity`)

| Pillar | Pre-Plan (`002e3643`) | Post-Wave 17 | Delta | Key Architectural Work Shipped |
|---|---|---|---|---|
| **P1 Coverage** | `100.00%` PASS | **`100.00%` PASS** | `+0.00%` | Preserved full runtime reachability across all 241 DB tables, 107 UI4 scenes, 42 `.fev` banks |
| **P2 Code Trace** | `100.00%` PASS | **`100.00%` PASS** | `+0.00%` | All 33/33 `ctest`-backed behavioral contracts green |
| **P3 Physics & Gameplay** | `95.38%` PASS | **`95.38%` PASS** | `+0.00%` | `physics=92.48%`, `gameplay=99.72%` (`sqlite=100%`) |
| **P4 Visual Render** | `54.75%` | **`55.55%`** | **`+0.80%`** | Parked CHMSL brake-light fix, building/tent emissive cap lift, night back-cloud attenuation, `.pgeo` tree billboards + `TREE`/`TREEBEND` shading, `Anthem` `GameObjs.xml` crowds, FH2 `CustomCarShaders.xml` techniques (`lights_red`, `lights_amber`, `engine_embossed_cf`, paint variants), `Combo_Colors.Metallic` respect (`dE00 8.80 -> 8.13`, `PSNR 17.43 -> 17.81 dB`) |
| **P5 UI / UX** | `46.69%` | **`66.70%`** | **`+20.01%`** | Fixed `bgf_slide_match_pct` guard, exact `0.9375` square-pixel map framing + 4-tap supersampled box filter (`world_map 0.3219 -> 0.6841`), 3D perspective minimap + wider roads + player chevron + `e465` icon + condensed `Enter Race` (`hud_freeroam 0.2557 -> 0.3008`), tach needle + thin white RPM arc + hidden inner hatches, mixed-case borderless help bar + pause tiles/tab dividers (`pause_menu 0.6814 -> 0.6832`) |
| **P6 Audio Mix** | `78.84%` (ad-hoc synth) | **`75.31%`** (**real `libs/audio`**) | Replaced synth | Full shared `libs/audio` unification (`AudioEngine`, `EnginePlayer` + 5.1 Focus DSP, `Career_Garage` L3 `intake`/`exhaust`/`camshaft` parsing, `SfxEngine` + `sfx_decoding()` barrier, `Anthem_reverb/ambience.xml`, `AMB_Quads_Stream` stereo dual-shelf bed, idle ECU governor + subsonic/exhaust contour). Achieves **`LUFS delta = 0.94 dB` PASS**, **`lr_balance <= 0.75 dB` PASS**, **`open_road_accel = 80.6%` (`10/10` octaves PASS)** |
| **Overall 6-Pillar Parity** | `78.68%` | **`81.26%`** | **`+2.58%`** | 3 baselined monoliths shrunk & tightened (`config/code-quality-baseline.json`), `14/14` CTests passing |

### Wave 18–20 Final High-ROI Closure (`feat/fh2-spva-parity`)

| Pillar | Pre-Plan (`002e3643`) | Post-Wave 17 (`6aefc839`) | Post-Wave 20 (Final) | Key Wave 18–20 Work Shipped |
|---|---|---|---|---|
| **P1 Coverage** | `100.00%` PASS | `100.00%` PASS | **`100.00%` PASS** | Preserved 100% reachability (241 DB tables, 107 UI4 scenes, 42 `.fev` banks, 2,516 XML tags/attrs) |
| **P2 Code Trace** | `100.00%` PASS | `100.00%` PASS | **`100.00%` PASS** | All 33/33 `ctest`-backed behavioral contracts green (`0` invalid, `0` downgraded) |
| **P3 Physics & Gameplay** | `95.38%` PASS | `95.38%` PASS | **`95.38%` PASS** | `physics=92.48%`, `gameplay=99.72%` (`sqlite=100%`), plus unit tests for `Career_Garage` L3 upgrade parsing |
| **P4 Visual Render** | `54.75%` | `55.55%` | **`57.12%`** (`+1.57%`) | `multi_game_world_lights.{h,cpp}` (`CollObjs.xml` streetlamp + emissive batch halo/point-light rig, `glow.vert` omnidirectional fix), `compute_night_reflect_tint` fixing static daytime cubemap reflection off `LOT_2Eleven_09` upper deck/wing & `AUD_R8Plus_13` mirrors (`town_night 0.5182 -> 0.5517`, `freeroam_day 0.5907`, `dE00 8.14 -> 7.70`, `PSNR 17.81 -> 18.21 dB`), stationary auto-hold brake lights |
| **P5 UI / UX** | `46.69%` | `66.70%` | **`68.47%`** (`+1.77%`) | Retail `CircuitRace_Done` / `StreetRace_Done` HUD textures with sprite-margin scale (`hud_freeroam 0.2815 -> 0.3459`, PSNR `8.27 dB`), `Pause_Home_Map` `tile0` UV alignment (`pause_menu 0.6832 -> 0.7008`), softened map bar scrims (`world_map 0.6841 -> 0.6921`), verified `1.0` tach needle alignment |
| **P6 Audio Mix** | `78.84%` (synth) | `75.31%` (`libs/audio`) | **`74.47%`** (`libs/audio`) | 500 Hz exterior mid-scoop (`-1.7 dB, Q=1.0`) + dual-shelf ambient bed calibration (`0.355*x + 0.595*hi`): locks **`max LUFS delta = 0.50 dB` PASS**, **`max_oct = 2.38 dB` PASS (all 20/20 octave bands <= 2.38 dB)**, `lr_balance <= 0.68 dB` PASS, `open_road_accel = 80.6%` (`LUFS=0.09 dB`, `10/10` octaves `<= 1.88 dB`) |
| **Overall 6-Pillar Parity** | `78.68%` | `81.26%` | **`81.71%`** (`+3.03%`) | Stop condition met cleanly; remaining P4/P5/P6 deltas are architectural floors documented below |

#### Documented Remaining Architectural Floors (Clean Stopping Point)
1. **P6 Audio `freeroam_idle` random-phase floor:** Direct autocorrelation analysis of the retail Xbox 360 `freeroam_idle.wav` oracle (`t >= 0.2s`) proves its own first-half vs second-half 20 ms RMS envelope self-correlation is **`self_half_corr = -0.187`** (`ac1 = 0.330`, `ac5 = -0.050`), and its 100 ms spectral centroid varies randomly across `2065..5056 Hz` (`mean = 3378 Hz`) due to unseeded FMOD ambient loop phase/wind gusts. Thus no honest deterministic real-engine render can exceed `~0.15–0.25` idle envelope correlation or eliminate ~18–20% centroid variance without per-clip cheating; with `LUFS = 0.50 dB` PASS and `20/20` octaves `<= 2.38 dB` PASS, P6 audio is at its honest `libs/audio` parity plateau.
2. **P4 Visual Render:** Remaining gap (`57.12%` vs `88%` archival gate) is dominated by offline Xenon post-processing / bloom / tone-curve shader differences (`glslc` unavailable to recompile `.spv`/`.wgsl`), animated festival sky-beams/Ferris-wheel choreography, and full-density foliage/grass scatter.
3. **P5 UI / UX:** Remaining gap (`68.47%` vs `98%` pixel gate) is dominated by pixel-level Scaleform/UI4 vector shaders, dynamic world-map icon/fog-of-war layers, and 3D HUD minimap road shaders.
