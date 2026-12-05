---
title: Features
section: Start
order: 3
description: Subsystems implemented in Shift Engine across FH1, FH2 (360 + TU2), FM3 (Disc 1 + Disc 2), and FM4 bring-up: zero-extraction ISO/STFS mounting, MultiGameShell, physics, audio/FMV, UI4, wheels, Photo Mode, and replays.
---

# Features

Shift Engine reimplements core racing gameplay, rendering, physics, audio, video, UI, and progression systems in clean-room C++20 while streaming assets and databases directly from your own retail discs.

## Multi-game support

Shift Engine mounts and runs multiple Xbox 360 ForzaTech titles — plus a synthetic non-Forza reference cartridge — through one unified runtime (`TitleRegistry` + `IGameModule`):

- **Zero-extraction XGD3 ISO + STFS Disc 2 / TU2 VFS mounting:** Streams directly from retail `.iso` images (`XisoMount` + `StreamingZipArchive`) and layers Disc 2 Content Install Disc STFS packages (`--disc2`) and Title Update v2 STFS-in-ZIP / nested `media.zip` overlays (`--tu`) in memory without unpacking multi-gigabyte archives to disk.
- **Retail disc `.str` localization (`StringTableResolver`):** Resolves localized vehicle and track strings directly from retail disc `.str` tables, verified at 100% car and track resolution across both FM3 (76 tables, 510/510 cars, 145/145 tracks) and FH2 (126 tables, 216/216 cars, 630/630 tracks).
- **Interactive `MultiGameShell`:** Full interactive career and showroom frontend for FH2 and FM3 covering Main Menu, Event/Hub Picker with live circuit and hub hot-reload, Garage (`Buy Cars` / `My Cars`), tabbed Upgrade & Tuning Shop (with live `+PI` and stat deltas), Paint & Vinyl 1,000-layer Livery Editor (live 1,024² GPU rebake, L↔R mirroring, `.shiftlivery` save/load), Pre-Race grid and assists modal, and a seamless 3-2-1-GO → Post-Race Rewards → atomic save loop.
- **Cockpit rendering, reflections and shadows:** Live 512×128 GPU Rearview Mirror RTT (horizontally mirrored with bezel in Cockpit, Hood, and Bumper views), live 3D in-cockpit `DigitalGauges` (`Media/DigitalGauges/Dash_*.zip`), decoded `staticCarCubemap.xpr` (`2_10_10_10` / DXT1/3/5) environment reflections, and 2048×2048 3-cascade stabilized D32 CSM sun shadows.
- ***Forza Motorsport 3* (Disc 1 + Disc 2 — playable):** Zero-extraction Disc 2 STFS streaming (510 cars, 145 track ribbons including Fujimi Kaido, Le Mans, Laguna Seca, and Maple Valley), `Media/Physics/surfaceTypes.xml` (53 surfaces), multi-class LMP1/GT2 blue-flag yielding and overtaking AI, 360 Hz consumables (3-zone tyre heat/PSI/wear, fuel burn, brake rotor glow), Rewind (`15 s @ 20 Hz`), Pit Stops (`.pit` spline autopilot & timed service), 3D speed-colored braking line, Photo Mode, Replay Director TV broadcast cameras, real FMOD `FSB4`/XMA2 engine audio, loose `.xma` soundtrack playback, and Bink 1 (`.bik`) intro decoding.
- ***Forza Horizon 2* (Xbox 360 + TU2 — playable):** Continuous 120 m Southern Europe (`Anthem`) open-world streaming across all 6 hubs (`Nice`, `Sisteron`, `Montellino`, `Castelletto`, `San Giovanni`, `Saint-Martin`), volumetric 24-hour `realtimesky.zip` sky, Title Update v2 (`--tu`) STFS + `media.zip` overlay, cross-country off-road surface physics, 5 `.fcx`/`.fcr` Showcase events (Steam Train, Aerobatic Jet Team, Horizon Airship, C-130 Cargo Plane, Coastal Finale), Road Trips, Bucket Lists, Perks, Bonus Boards, `Anthem.nav` traffic, `FSB4`/XMA2 engine audio, `dr_mp3` radio stations, and WMV9 (`.wmv`) intro decoding.
- ***Forza Motorsport 4* (bring-up — `descriptor-only`):** Registered in `TitleRegistry` (`fm4`, Title ID `4D530910`) with `Forza360Layout::fm4`, `MultiTodIblLightingModel`, and `HandlingPolicyKind::kMotorsportPirelli` seams in place; full Disc 1 + Disc 2 census and oracle bring-up have not started yet.
- **Cross-platform graphics stack:** Vulkan 1.3 (Windows RTX, Linux, Steam Deck, Android), Metal 3 via MoltenVK (Apple Silicon macOS), DirectX 12 (Windows), and WebGPU (42 WGSL shaders in `/play/`).

## Driving physics and assists

Car physics run at a fixed 120 Hz outer rate (`3 x 360 Hz` internal substeps) decoupled from the display refresh rate (`libs/drive` — see the full [Vehicle physics deep dive](physics.md) for equations, solvers, BVH8 collision, and voxel damage):

- **Per-car database parameters:** Mass, inertia, drivetrain, torque curves, gear ratios, forced-induction boost lag, brake torque and bias, aerodynamic drag and downforce, axle differentials, suspension geometry and upgrade parts are read directly from your disc's `gamedb.slt` (streaming cars on the fly without a multi-gigabyte car bake, or optionally from `.shiftbake` files).
- **Surface physics:** FH1 Colorado surface friction/bumpiness/damping, FM3's retail `Media/Physics/surfaceTypes.xml` (53 surfaces including asphalt, rumble curbs, grass, gravel traps, dirt, sand, cobble, and walls), and FH2's cross-country off-road surface profiles (`Fh2OffRoadSurfaceProfile`) feeding directly into 360 Hz grip, rolling drag, skidmarks, and dust/smoke VFX.
- **Motorsport consumables, pit stops and damage:** 3-zone Inner/Mid/Outer tyre thermal model, dynamic PSI, progressive wear, fuel burn, brake rotor temperature/glow, pit-lane speed limiter & `.pit` autopilot service (`PitStopController`), plus cosmetic/simulation vehicle damage using `.carbin` deformation tails, soft-body voxel deformation grids, panel denting, scratch overlays, and cracked glass.
- **Transmission and assists:** Automatic, Manual and Manual+Clutch shifting; toggleable ABS, traction control (TCS), stability management (STM), steering assist and auto-brake, with difficulty reward bonuses.
- **3D driving line and rewind:** Full or braking-only 3D speed-colored racing line projected onto the road surface, and a rolling rewind ring buffer (`15 s @ 20 Hz` in multi-game titles) with rewind camera playback.
- **AI drivers, multi-class blue flags and rubberbanding controls:** Multi-car race AI (including FM3 multi-class LMP1/GT2 pace scaling, blue-flag off-line yielding, and overtaking lane selection) and free-roam road traffic running on a persistent worker pool. Live **Difficulty** settings let you adjust opponent skill and tune **AI Rubberbanding** directly — toggle it completely off (`Fair` mode) or customize overall **Strength**, **Catchup**, and **Slowdown** scales (`0%–150%`, or via `--no-rubberband`, `--rubberband-strength`, `--rubberband-catchup`, `--rubberband-slowdown`).

## Audio and radio

Audio runs on a dedicated allocation-free real-time thread (`libs/audio`, `apps/carview/audio_host.cpp`, `apps/carview/multi_game_audio.cpp`):

- **Engine synthesis, multi-version `FEV1` & DSP:** Parses `FEV1` `0x3500`/`0x3700` (FM3) and `0x4000` (FH1/FH2) and decodes retail `FSB4`/XMA2 engine loops in-process (or reads optional offline `soundbake` PCM banks). At runtime the engine crossfades loops by RPM, load and throttle, applies retail-matched low-mid punch DSP (`100–250 Hz` presence) and FEV1 DSP envelopes (Lowpass, Tremolo, Flange, SpeakerLevel and Compressor), plays 12-slot exhaust burble/backfire pools, and drives surface collisions, tyre slip, wind, fireworks and stereo UI fanfares.
- **3D spatial acoustics:** True-stereo `AMB_Quads`, a 64 m emitter spatial hash, camera-swing Doppler, tunnel/wall proximity cues, SatNav breath pauses and CoDriver panning.
- **Radio stations and soundtracks:** Schedules FH1 (**Bass Arena**, **Horizon Pulse**, **Horizon Rocks**) and FH2 radio stations via `dr_mp3` with ident/vocal-aware DJ scheduling and VO ducking, and decodes FM3's loose `.xma` soundtrack tracks in-process.
- **Bink 1 & WMV9 intro video decoders:** Clean-room `Bink1VideoDecoder` (`.bik`, FM3) and `WmvAsfVideoDecoder` (`.wmv`, FH1/FH2) support intro playback (`--play-intro`).
- **Custom radio and mix controls:** Separate volume levels for engine, other cars, tyres, wind, ambience, voiceover and music, plus your own music tracks packed asynchronously through the launcher's [Custom Radio Station Builder](modding.md#custom-radio-station-builder).

## Colorado world, career and DLC

- **Open world streaming & 4-tier PVS/LOD:** Background workers stream Colorado's terrain tiles, props, road network, kind-7 billboard trees, collision meshes, smashable objects and far-ring UberLOD geometry using the disc's visibility tables (`PVSZLookup`) and 4-tier LOD selection without stalling the render thread.
- **Time of day, terrain, water & lighting:** Calibrated 24-hour sky and time-of-day curves, sun/moon position, stars, terrain/road blending, reflective lake/reservoir water shaders, grass shells, cascaded sun shadows with configurable **Shadow Draw Distance** (`Low` through `Ultra` / `Extended`, extending Mid/Far cascade & tree shadow range), dynamic environment cubemaps, car headlights and backlit interior instrument gauges.
- **Free roam and progression:** Road discovery, discount signs, barn finds, speed traps and speed zones, skill chains, sponsor challenges, popularity levels, manufacturer affinity, outposts, street races, PR stunts and showcases.
- **Garage, Autoshow and tuning:** 240+ disc cars (plus imported DLC cars), Autoshow manufacturer and color selection, My Garage with instant hot car swaps (~0.21 s), performance upgrades, PI recalculation, tuning, visual parts, rims and the livery/paint editor.
- **DLC, Title Update v4, Rally and 1000 Club:** Verify and import your own Xbox 360 STFS packages (`CON`/`LIVE`/`PIRS`) or extracted offer folders in `shift-launcher`, Android setup, or `/play/`. With your Title Update v4 and expansion files mounted, **Horizon Rally** (rally stages and co-driver pace notes) and offline **1000 Club** medal challenges are supported.

## UI4 interface and overlays

Shift Engine parses the disc's Anark UI4 scene graphs (`.bgf`, `.bsg`, `.fbf`, including `SUPER_STACKER` and 9-slice pane layouts), `.xds` masks and artwork, and all 11 vector fonts (`fontmap.xml`) directly:

- **Authentic tilted chrome and 4K typography:** Menus, HUD, pause menu, Autoshow, garage, event hubs, map and Shift Engine's own utility screens share the game's tilted blade layout and vector typography with 4K VFont rasterization buckets (up to 192 px), atlas eviction protection, small-text pixel snapping, uniform scaling across 4:3, 16:10, 16:9, ultrawide and portrait displays, inverse hit-testing, and Metric/Imperial unit parity across HUD, PR Stunts, 1000 Club and tuning sliders.
- **Live settings (<kbd>F6</kbd>):** Change graphics presets (default `retail` 1:1 Xbox 360 parity with automatic `custom` switching), shadows and **Shadow Draw Distance**, MSAA (`Off`/`2x`/`4x`), LOD/anisotropy, XeGTAO, Hi-Z SSR, FXAA, bloom, upscaling (CAS, FSR1, TAAU, Apple MetalFX), per-monitor HDR10 calibration, audio mix, assists, difficulty & **AI Rubberbanding**, touch options and camera settings without restarting (kept bidirectionally in sync with `shift-launcher`).
- **Trainer (<kbd>F10</kbd>):** Separate cheat profile for credits, wristbands, time of day, game speed, free camera and testing tools so career saves stay untouched.
- **Frame inspector and telemetry overlay (<kbd>F3</kbd>):** Live frame-time, 12-phase hitch profiler, CPU/GPU/RAM/swap/thermal hardware metrics, VRAM/RSS and draw-count telemetry.

## Controllers, wheels, DualSense and head tracking

- **Gamepads and keyboard:** Native SDL3 controller support (Xbox, PlayStation, Nintendo Switch, Steam Input, generic USB/BT gamepads) with platform-matched button glyphs (including Nintendo Switch), controller disconnect pause/notice, rumble (including WebGPU browser rumble relay), full keyboard driving with live-resolved glyph prompts and colliding-rebind swap, plus an Android multi-touch HUD.
- **Racing wheels and Separate USB devices:** Combined or multi-USB Separate Devices evaluation (wheel base + separate pedals + H-shifter / handbrake), steering/throttle/brake/clutch axis mapping with deadzones, saturation, linearity curves, and force-feedback tuning (including Xbox-licensed wheel FFB recognition).
- **DualSense:** Adaptive trigger resistance (throttle/brake feedback with pedal-swap gating) and lightbar integration over USB.
- **Head tracking and UDP telemetry:** OpenTrack UDP head-tracking input for cockpit and hood cameras, plus outbound Forza-style UDP physics telemetry for external dashboards and motion rigs.

## Photo Mode, replays and achievements

- **Photo Mode (<kbd>P</kbd> in FH1 / <kbd>F6</kbd> in `MultiGameShell`) and Horizon Promo:** Free orbit/dolly/pan/Dutch-tilt camera with filmic grading presets (`516_I_EFFECTSMODE` in FH1; 5 presets in `MultiGamePhotoMode` across FH2/FM3), aperture/shutter/exposure/filter controls, HUD-free PNG export (`stb_image_write`), 2-step gallery deletion and Horizon Promo occlusion-checked car capture.
- **Replays and Replay Director:** Rolling race and free-roam replay capture with seek/scrub, vehicle grounding, camera switching, focused-car / reverse audio, and `MultiGameReplayDirector` (`F7` in FH2/FM3) featuring elevated TV broadcast camera pods (`TrackSegCams.xml` / auto-generated pods) and slow-motion playback.
- **Achievements (<kbd>F7</kbd> in FH1):** Reads your disc's SPA achievement definitions and 64×64 icons, tracks progress bars and live unlock toasts offline, and groups achievements by wristband tier and category.
