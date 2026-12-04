# 99% UI Parity Architecture, Anark UI4 Engine & Verification Plan (`UI-*`)

> **Goal:** Achieve **≥99% UI parity** with the retail Xbox 360 games across **FH1, FH2 (360), FM3 (360), and FM4 (360)** — including FM3/FM4's 151 in-cockpit `DigitalGauges` — while isolating UI runtimes behind a clean `IUiRuntime` boundary ready for **Xbox One ForzaTech** (Scaleform/UI5) and **non-Forza racing games**.

---

## 1. Why a Dedicated 99% UI Parity Track Is Necessary

Empirical inspection of all three available Xbox 360 retail discs (FH1, FH2, FM3 Disc 1 + Disc 2) and the current `shift-engine` codebase revealed two decisive facts:

1. **Massive cross-title leverage:** All four Xbox 360 Forza titles share the **exact same UI middleware stack**:
   - **Anark Gameface UI4** scenes (`.bgf` timeline/contracts + `.bsg` scene graph + `.fbf` native objects) in `UI.zip`:
     - **FH1:** 230 base + 39 TU4 `.bgf` scenes, 16 `.dt` Loop-Blinn vector fonts, 113 `.str` string tables, 4,373 `.xds` UI textures.
     - **FH2 (360):** 279 base (+ TU2) `.bgf` scenes, 16 `.dt` vector fonts, 126 `.str` string tables, 4,301 `.xds` UI textures.
     - **FM3 (360):** 115 Disc 1 + 109 Disc 2 `.bgf` scenes + **151 in-cockpit `DigitalGauges/Dash_*.zip` UI4 scenes**, 11 `.dt` vector fonts, 76 `.str` string tables, 4,152 `.xds` UI textures.
     - **FM4 (360):** Anark UI4 scenes + `DigitalGauges` + `.dt` vector fonts + `.str` string tables + Autovista HUD.
   - All three inspected titles even ship the **exact same 5 Anark UI4 Lua behavior files** (`DataBoundText.lua`, `EventFire.lua`, `Fire Event.lua`, `Localizable.lua`, `p_sta_behavior.lua`).
2. **Current gap in `shift-engine`:** Today `apps/carview` has a strong Anark UI4 foundation (`UiScene`, `SceneTimeline`, `SuperStackerCtrl`, Loop-Blinn `.dt` fonts), **but** still contains **3,154 calls to hand-drawn `ui4::` chrome primitives across 50 files** and only references **56 of 230+ FH1 scenes**. Hand-drawn re-approximations drift in spacing, brush masks, crops, transitions, backdrop blur, and localization — making 99% parity impossible until the engine runs **100% scene-driven UI4**.

---

## 2. Quantitative Definition of "99% UI Parity"

Every ported game is scored automatically by `tools/ui-parity-diff.py` (`RE-28`) and `tools/ui-locale-audit.py` (`RE-29`) against live oracle captures (`RE-26`) at reference 1280×720 (and verified at 1440p/4K/ultrawide):

| Parity Dimension | Target Metric | Measurement Method |
| --- | --- | --- |
| **Structural Parity** | **100%** of reachable retail screens & popups | Every retail screen, HUD block, overlay, popup, and `DigitalGauge` renders its authentic disc `.bgf`/`.bsg`/`.fbf` scene — **zero hand-drawn replacement screens** for retail UI (engine-only overlays like Graphics/Mods/Profiler remain cleanly separated). |
| **Visual Pixel Parity** | **≥99.0% mean masked SSIM** (no screen <97.5%); **≤1.0 px median / ≤2.5 px p95 element anchor error** | Masked 2D UI region comparison at 1280×720 against live oracle PNGs (excluding dynamic 3D world background pixels; 3D UI room cameras compared separately). |
| **Motion & Transition Parity** | **±1 frame @ 60 Hz** on slide durations, easing curves, focus scales, and brush wipes | 5-point transition filmstrip diff (0%, 25%, 50%, 75%, 100%) + contract timeline trace comparison (`RE-27`). |
| **Typography & Colour Parity** | **ΔE₂₀₀₀ < 2.0** on tint/text/material swatches; **0 clipped/overflowed labels** | Loop-Blinn `.dt` + `.abc`/`.sbm` CJK rasterization diff across EN + non-Latin locales (`RE-29`). |
| **Audio & Input Parity** | **100%** `ui4audio.xml` event + per-scene override match; **100%** retail button-bar & focus-wrap behavior | Verified via `RE-27` audio cue trace and automated input navigation test suite. |

---

## 3. Core UI Runtime & Anark UI4 Engine Backlog (`UI-01`–`UI-28`)

### 3.1 Runtime Boundary & Multi-Version Anark UI4 Core (`UI-01`–`UI-09`)

| ID | Item | Description | Dependencies | Size | Exit Gate |
| --- | --- | --- | --- | :-: | --- |
| **UI-01** | **[DONE] Backend-Neutral `shift_ui` & `IUiRuntime` Interface** | Created headless `libs/ui` (`shift_ui` / `shift_ui_anark`, zero Vulkan/SDL/FH1 deps) defining `IUiRuntime`, `UiCanvasFrame`, `UiDrawCommand`, `UiViewModel`, and `UiInputEvent`. | `ARCH-04` | L | **Met** (`ui_runtime_tests` passes; zero Vulkan/SDL/FH1 deps). |
| **UI-02** | **[DONE] Multi-Version FBF/BSG/BGF Parser (`FM3` → `FM4` → `FH1` → `FH2`)** | Verified `parse_ui_fbf` / `parse_ui_bsg` / `parse_ui_bgf` across all 3 retail discs via `AnarkUiRuntime` & `ui4-census.py` covering FH1 (205), FH2 ISO (254), and FM3 (115 + 154 `DigitalGauges`) = 728/728 scenes. | `ARCH-06`, `RE-25` | L | **Met** (728/728 retail scenes parse & execute with 0 failures). |
| **UI-03** | **[DONE] Full 3D Scene-Graph Transforms & Perspective UI Camera Projection** | Implemented full 4×4 hierarchical `Mat4` BSG node transforms (`position`, 3-axis `rotation`, `scale`, `pivot`) and true orthographic + perspective `kCamera` projection in `libs/ui/src/anark_runtime.cpp`. | `UI-02`, `RE-25` | M | **Met** (synthetic ortho + perspective projection tests pass in `ui_runtime_tests`). |
| **UI-04** | **[DONE] Non-Quad UI Geometry & Mesh Renderer** | Emits 4×4-projected `UiDrawKind::kPolygon` mesh draw commands for all non-quad `UiGeometry` records in `AnarkUiRuntime` (verified across 3,631 non-quad geometries on FH1/FH2/FM3). | `UI-02`, `UI-03` | M | **Met** (`ui_runtime_tests --corpus` verifies non-quad polygon emission across all 3 titles). |
| **UI-05** | **[DONE] Complete Material, Multi-Texture, Mask, Crop & Stencil/Clip Pipeline** | Propagates additive/alpha blend, primary + secondary mask texture paths, animated UV offset/scale/rotation, transparent-border vs repeat addressing, and hierarchical `kClipPush`/`kClipPop` rects in `AnarkUiRuntime`. | `UI-02`, `UI-04` | L | **Met** (`shift_ui` draw command pipeline verified). |
| **UI-06** | **[DONE] Complete BGF Timeline Evaluator (Cubic Bezier Curves & All Action Handlers)** | Bracketed Newton-Raphson cubic Bezier evaluation (`evaluate_bgf_curve`), dynamic curves, loop/ping-pong/play-through flags, and all 7 union BGF action handlers (`kGotoSlide`, `kSetProperty`, `kGotoTime`, `kPlay`, `kPause`, `0x6444A519`, `0x06875030`) implemented in `AnarkUiRuntime` & `SceneTimeline`. | `UI-02`, `RE-25`, `RE-27` | M | **Met** (all 7 union handlers from `RE-25` handled; Bezier unit tests pass). |
| **UI-07** | **[DONE] Anark UI4 Behavior & Contract Engine (`DataBoundText`, `EventFire`, `Localizable`)** | Implemented declarative `ContractRegistry` and built-in `Localizable`, `DataBoundText`, and `EventFire` handlers bound via `UiViewModel` in `AnarkUiRuntime`. | `UI-02`, `UI-06`, `RE-25` | L | **Met** (`ui_runtime_tests` verifies contract registration & view-model binding). |
| **UI-08** | **[DONE] Complete Layout & Widget Contracts (`SuperStacker`, `Linkage`, Lists, Carousels, Sliders, Tabs)** | Implemented headless `SuperStacker` (Modes 0/1/2) and `SuperStackerLinkage` (coordinating up to 8 stackers) inside `shift_ui` alongside existing `carview` stacker/carousel/slider widgets. | `UI-07`, `RE-27` | L | **Met** (Modes 0/1/2 + linked stacker reflow tests pass in `ui_runtime_tests`). |
| **UI-09** | **UI Backdrop Blur, Screen-Transition Fades & Post-Composite Parity** | Implement authentic world-behind-UI Gaussian/kawase backdrop blur (matching pause/options/stats/popup blur radius, tint, and fade curves in FH1/FH2/FM3/FM4), scene-driven loading crossfades, and separate UI-over-HDR tone/gamma calibration (ensuring HDR10 paper-white scaling preserves exact SDR UI colours). | `UI-01`, `ARCH-04` | M | Backdrop blur and HDR UI white-level match oracle captures within ΔE < 2.0 on both SDR and HDR10 displays. |

### 3.2 Typography, Rich Markup & Localization Parity (`UI-10`–`UI-13`)

| ID | Item | Description | Dependencies | Size | Exit Gate |
| --- | --- | --- | --- | :-: | --- |
| **UI-10** | **[DONE] Loop-Blinn `.dt` Vector Font Parity & FBF v1007+ Text Effects** | Implemented `TextEffectStyle` (FBF v1007 drop shadow RGBA/offset, outline/glow, tracking, leading) and `wrap_rich_text()` in `libs/ui/include/shift/ui/text_markup.h` + `src/text_markup.cpp`, audited across all 45 `.dt` fonts (FH1 18, FH2 16, FM3 11) via `tools/ui-locale-audit.py`. | `UI-02` | M | **Met** (synthetic wrapping/alignment/effect tests pass in `ui_runtime_tests`; 45 `.dt` fonts audited). |
| **UI-11** | **[DONE] Rich `.str` Text Markup, Inline Controller Icons & Word-Wrap Engine** | Implemented `parse_rich_str_markup()` and `map_prompt_glyph()` (`libs/ui/src/text_markup.cpp`) supporting `{colour=...}`/`{font=...}`/`{size=...}`, `{0}..{9}` positional args, inline controller prompt icons for Xbox 360 / PlayStation / Steam Deck / Keyboard, and unbalanced tag detection. | `UI-10`, `RE-29` | M | **Met** (`ui_runtime_tests` + 5,462 `.str` files audited with 0 unbalanced markup errors). |
| **UI-12** | **[DONE] CJK & Extended Bitmap Font Parity (`.abc` / `.sbm` / `.tex`)** | Implemented UTF-8 codepoint decoding (`decode_utf8_codepoints`) and clean-room `BitmapFontTable` (`.sbm`/`.abc` glyph metrics & missing-glyph measurement) in `libs/ui/src/text_markup.cpp`; verified 18 CJK bitmap fonts across FH1/FH2/FM3. | `UI-10`, `RE-29` | M | **Met** (`ui_runtime_tests` CJK `.sbm` tests + `ui-locale-audit.py` across 37 locale packs pass). |
| **UI-13** | **Aspect-Ratio Adaptation (16:9 Exact, 21:9/32:9 Ultrawide, 16:10 Deck, 4:3, Safe Zone, HUD Scale)** | Guarantee exact pixel-for-pixel 1280×720 (scaled cleanly to 1080p/1440p/4K) layout at 16:9 while anchoring HUD corners cleanly on 16:10 (Steam Deck), 21:9/32:9 ultrawide, and mobile aspect ratios with configurable HUD Scale (80–120%) and Safe Zone (0–10%) without stretching menus or distorting circular gauges. | `UI-03`, `UI-08` | M | 16:9 passes 99% parity gate; 16:10, 21:9, and 19.5:9 Android aspect ratios render with 0 overlapping HUD elements. |

### 3.3 Specialized Racing UI Components (`UI-14`–`UI-18`)

| ID | Item | Description | Dependencies | Size | Exit Gate |
| --- | --- | --- | --- | :-: | --- |
| **UI-14** | **[DONE] In-Cockpit `DigitalGauges` UI4 Host (FM3 & FM4 — 151+ Dashboards)** | Implemented headless `AnarkUiRuntime::bind_digital_gauge(DigitalGaugeTelemetry)` (154/154 FM3 `DigitalGauges/Dash_*.zip` verified in corpus) AND live GPU `DigitalGaugeRttHost` (`apps/carview/ui4_gpu_bridge.cpp`, `ARCH-25`) streaming 256×128 RTT textures to `Renderer`'s GPU UI pass. | `UI-02`, `UI-06`, `ARCH-25` | L | **Met** (154/154 corpus scenes pass + live RTX 4080 GPU DigitalGauge RTT verified on FM3 Laguna Seca). |
| **UI-15** | **[DONE] Motorsport Real-Time Telemetry HUD Suite (FM3 & FM4)** | Implemented 5-page live driving telemetry HUD (`apps/carview/telemetry_hud.h/.cpp`: General Power/Torque/Boost/Fuel, Friction Circle G-Meter & 4-wheel loads, Suspension Travel, 4-corner 3-Zone Inner/Mid/Outer Tyre Heat + PSI + Wear + Brake C + Fuel, Mechanical Damage) driven by 360 Hz vehicle channels (`--telemetry-page` / `T` key). | `UI-08`, `ARCH-14` | M | **Met** (verified visually on GPU RTX 4080 FM3 Laguna Seca, Maple Valley, and Tsukuba 8-car races). |
| **UI-16** | **[DONE] Interactive World Map & Circuit Minimap Renderer** | Implemented `draw_circuit_minimap()` (`apps/carview/minimap_hud.h/.cpp`) rendering normalized track ribbon outlines, pit lanes, start/finish bars, sector markers, and live player/rival markers from any `IRacingLineProvider` alongside FH1's `H_MAP` open-world map. | `UI-05`, `ARCH-21` | M | **Met** (live RTX 4080 GPU Laguna Seca 8-car circuit minimap verified visually). |
| **UI-17** | **1,000-Layer Livery & Vinyl Editor UI Parity** | Build scene-driven Paint Shop & Vinyl Group Editor (`501_C_LIV_COLOR`, `506_C_LIV_LAYER_SELECT`, FM3/FM4 vinyl stack/transform/skew/spin/mask/group/mirror/flip/apply-decal scenes) wired to the GPU virtual-canvas compositor (`ARCH-27`), supporting factory manufacturer paint swatches, special finishes (matte, metallic, two-tone, carbon, chrome, wood), and rim/caliper/tint painting. | `UI-08`, `ARCH-27` | L | Full layer stack editing, grouping, mirroring across sides, and paint selection match retail UX and visual captures. |
| **UI-18** | **3D UI Showroom / Homespace / Autovista Integration & Crowd/DJ Parity** | Close the remaining 3D UI backdrop gaps (`Q223`, `Q261`, `Q129` camera angle/zoom limits, live car-select turntable transitions, animated Showroom DJ/crowd actors in FH1/FH2, Homespace lighting in FM3, and Autovista interactive hotspot pins + exploded-part focus cameras in FM4). | `ARCH-26`, `UI-03` | L | Showroom/Garage/Autoshow/Autovista UI+3D framing matches oracle captures with zero cropped roofs or missing room props. |

### 3.4 FH1 Gold-Template Migration — Retiring Hand-Drawn `ui4::` Chrome (`UI-19`–`UI-25`)

Before scaling to FH2, FM3, and FM4, FH1 serves as the **99% UI Parity Gold Template** to prove the entire `shift_ui_anark` pipeline end-to-end and retire all 3,154 legacy hand-drawn `ui4::` retail calls:

| ID | Item | Description | Dependencies | Size | Exit Gate |
| --- | --- | --- | --- | :-: | --- |
| **UI-19** | **FH1 Boot, Front End, Loading & Attract Flow 100% Scene-Driven** | Complete timeline & layout parity for `120_P_PRE_SPLASH`, `830_GAMMA_ADJUST`, `H_OPENING_TITLES`, `2_C_INI_LOADING`, `H_CONTROLS`, `H_GENERIC_TITLE`, and boot disclaimers/FMV subtitles; remove all hand-drawn fallbacks. | `UI-05`, `UI-06`, `UI-07` | M | ≥99% SSIM vs Pinyon Shift on all boot/title/loading captures. |
| **UI-20** | **FH1 Driving HUD, Notifications, Skill Chains, Speed Traps & Rewind/Replay HUD** | Complete 100% scene-driven `947_HUD` (analog & digital tach/speedo, boost, gear, lap/pos/progress, skill chain bank/multiplier, speed trap/zone toasts, radio popup, GPS distance, barn-find/outpost/road-discovery banners, wrong-way, missed checkpoint, driving tutor), `921_I_REWIND`, and `926_REPLAY_HUD`. | `UI-04`, `UI-06`, `UI-08` | L | ≥99% SSIM vs Pinyon Shift across free-roam, circuit race, sprint, showcase, rewind, and replay HUD captures. |
| **UI-21** | **FH1 Pause, Profile, Options, Audio, Controls, Stats & Message Center** | Complete 100% scene-driven `925_PAUSE_MENU`, `H_GENERIC`, `300_I_OPT_ASSISTS_DIFFICULTY`, `837_I_AUDIO_OPTIONS`, `831_C_OPT_CONTROLLER` (removing the manual +66 px/label/panel interims via true entry timeline!), `H_STATISTICS` (all 3 tabs: General/Records/Time), `H_SPONSOR_CHALLENGE_STATUS`, `802_MESSAGE_CENTER`, `834_CREDITS`, and `H_MESSAGE_POPUP`. | `UI-05`, `UI-06`, `UI-08` | M | Zero manual interim offsets or measured dark quads remain; ≥99% SSIM across all pause/option sub-screens. |
| **UI-22** | **FH1 World Map, Race Entry Tickets, Grid & Post-Race Ceremonies** | Complete 100% scene-driven `H_MAP`, `H_EVENT_SUMMARY`, `H_RACE_ENCOUNTER`, `H_STREET_RACE_HUB`, `H_POST_RACE_FINISHED`, `H_POST_RACE_RESULTS`, `H_POST_RACE_CREDITS_BREAKDOWN`, `H_POST_RACE_CAREER_POINTS`, `H_POST_RACE_WON_CAR`, and `H_HORIZON_CHAMPION` with authentic slide transitions & audio cues. | `UI-06`, `UI-16` | M | ≥99% SSIM across map, event tickets, pre-race grid, and complete post-race sequence. |
| **UI-23** | **FH1 Autoshow, Garage, Upgrade Shop, Paint Shop & Barn Finds** | Complete 100% scene-driven `115_C_BUY_MFRSELECT`, `108_C_BUY_CARSELECT`, `106_C_CAR_LIST`, `114_C_BUY_BUYCAR_COLOR`, `527_C_UPG_UPGRADES`, `568_C_UPG_WIZ_SEARCH`, `501_C_LIV_COLOR`, `506_C_LIV_LAYER_SELECT`, `075_SHOWROOM_HOMESPACE`, and `H_MISSIONS_HUB` (retiring measured band interims behind the 7-slot strip). | `UI-05`, `UI-08`, `UI-17`, `UI-18` | L | ≥99% SSIM across manufacturer select, car select, garage, upgrades, paint/livery, and barn finds. |
| **UI-24** | **FH1 Horizon Rally, 1000 Club & Photo Mode Screens** | Complete 100% scene-driven `H_RALLY_HUB`, `H_POST_RACE_RALLY_POINTS`, `H_CAR_CHALLENGE_HUB`, `H_CAR_CHALLENGE_DETAILS`, `H_CAR_CHALLENGE_BUY_CARSELECT`, `H_CAR_CHALLENGE_ACHIEVEMENTS`, `H_CAR_CHALLENGE_STAT_BARS_*`, and `516_I_EFFECTSMODE` (Photo Mode). | `UI-06`, `UI-08` | M | ≥99% SSIM across Rally, 1000 Club, and Photo Mode captures. |
| **UI-25** | **Delete Legacy Hand-Drawn Retail `ui4_chrome` Paths & Separate Engine Overlay** | Remove all hand-drawn retail screen fallbacks from `apps/carview`, leaving only a clean, minimal engine-only overlay toolkit (`engine_overlay_ui`) for Shift Engine's own non-retail menus (Graphics/RHI Settings, Mods, Save Sync, Frame Profiler F3, Trainer, Touch HUD). | `UI-19`–`UI-24`, `RE-28` | M | **FH1 99% UI Parity Gate (`MG-2`) passes:** 100% retail screens scene-driven, ≥99.0% mean SSIM, ≤1.0 px median anchor error, 0 `ui4::` retail calls remaining. |

### 3.5 Cross-Title UI Reuse & Engine Overlay Parity (`UI-26`–`UI-28`)

| ID | Item | Description | Dependencies | Size | Exit Gate |
| --- | --- | --- | --- | :-: | --- |
| **UI-26** | **Shared Engine Overlay Skinning Across Titles** | Allow Shift Engine's own non-retail overlays (F6 Graphics/Display/Input Settings, F3 Profiler, F7 Achievements, Mods, Save Sync) to pull each active game's own disc font and accent colour palette automatically so engine menus feel native inside FH1, FH2, FM3, and FM4. | `UI-01`, `UI-25` | S | Engine overlay adapts cleanly across all 4 titles and passes visual readability checks on desktop, Deck, and Android. |
| **UI-27** | **Per-Title Controller / Wheel / Keyboard / Touch Prompt Glyph Maps** | Generalize `BUTTON_BAR_SCENE` glyph resolution across FH1, FH2, FM3, and FM4 button-icon textures (`UI4/Common/*` vs FM3/FM4 icon sheets), plus clean PlayStation/Steam Deck/Keyboard/Mouse/Touch glyph overrides. | `UI-08`, `UI-11` | S | All prompt bars display crisp, non-clipped glyphs for Xbox, PlayStation, Keyboard, and Touch across all 4 games. |
| **UI-28** | **Continuous 99% UI Parity CI & Regression Gate** | Integrate synthetic UI4 scene/timeline/SuperStacker/typography unit tests into GitHub Actions CI and automated 4-title `ui-parity-diff.py` local regression suites run before every release tag. | `RE-28`, `RE-29`, `UI-25` | S | Any PR that degrades masked SSIM >0.2% or shifts layout anchors >1 px on any title fails the parity gate automatically. |
