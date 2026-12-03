---
title: Audio & UI4
section: Technical
order: 5
description: Architecture of Shift Engine's lock-free real-time audio engine (XMA2, engine DSP, FEV1 envelopes, 3D acoustics, radio) and Anark UI4 scene / 4K vector font renderer.
---

# Real-time audio & UI4

Both audio (`libs/audio`) and UI4 scene parsing (`libs/fh1data/include/fh1data/ui_scene.h`, `vfont.h`) are cleanly decoupled from platform I/O, allowing offline deterministic verification (`--audio-out`, `--menu-png`) alongside real-time gameplay.

## Real-time audio architecture (`libs/audio`)

`audio::AudioEngine` (`libs/audio/include/audio/audio_engine.h`) runs on a dedicated **48 kHz stereo render thread** (`block_frames = 480`, ~10 ms blocks into a ~50 ms target ring) with strict real-time guarantees:

- **Zero heap allocations or mutexes on the render thread:** Steady-state parameter updates (`EnginePlayer::Update`, `VehicleAudioState`, `AcousticsSample`, listener pose) cross from the main thread via lock-free **`TripleBuffer`** snapshots (`audio/rt.h`).
- **Lock-free SPSC queues:** Discrete triggers (collisions, landings, UI cues, SatNav/Co-Driver/narrative VO) travel through a single-producer single-consumer command queue. Swapped player instances (`EnginePlayer`, `RadioPlayer`, `SfxEngine`) return to the main thread through a retire queue so destructors never run on the audio thread.
- **Offline mode:** `AudioEngine::render_offline(float* out, int frames)` runs the exact same DSP graph synchronously for `--audio-out file.wav` captures and headless unit tests.

### In-process XMA2, FSB4 & engine synthesis

| Component | Headers | Behavior |
| --- | --- | --- |
| **In-process XMA2 & FSB4** | `audio/fsb4.h`, `audio/xma_decode.h` | Parses FSB4 sample headers and decodes Xbox 360 XMA2 streams directly in-process (bundled FFmpeg XMA2 decoder) on background worker threads, pushing decoded PCM into the mixer with zero FFmpeg CLI requirement. |
| **Engine synthesis & low-mid punch DSP** | `audio/engine_sound.h`, `audio/engine_player.h`, `audio/xml.h` | Reads each car's engine, harmonic, and listener XML curves to crossfade multi-loop RPM/load/throttle beds, applies retail-matched **100–250 Hz low-mid punch DSP** for meatier exhaust/engine presence, and supports independent `EnginePlayer` instances for nearby AI/traffic cars. |
| **FEV1 DSP & SFX** | `audio/fev.h`, `audio/sfx_engine.h`, `audio/snapshots.h` | Evaluates FEV1 DSP envelopes (**Lowpass**, **Tremolo**, **Flange**, **SpeakerLevel**, **Compressor**), 39 mix snapshots across 21 mixer categories, **12-slot exhaust burble/backfire pools** (coupled to visual exhaust flames via `AudioTelemetry::backfire_count`), **615-pair surface collisions**, tyre slip, wind, fireworks, and stereo UI fanfares. |
| **3D World Acoustics** | `audio/world_acoustics.h` | Loads `.soundscape` tiles (1,318 reverb zones, 1,745 ambience zones in Colorado), true-stereo `AMB_Quads`, a **64 m spatial emitter hash**, camera-swing Doppler, tunnel/wall proximity cues, and cockpit/rewind/countdown car DSP modes (`CarDspMode`). |
| **Radio & VO** | `audio/radio.h`, `audio/radio_dj.h`, `audio/runtime_radio.h`, `audio/user_music.h`, `audio/satnav_vo.h`, `audio/codriver_vo.h`, `audio/vo_player.h` | Schedules **Bass Arena**, **Horizon Pulse**, and **Horizon Rocks** from `RadioSystem.xml` on a shared clock via `dr_mp3` with vocal/ident-aware DJ breaks, supports Custom Radio stations, SatNav breath pauses, and Horizon Rally Co-Driver panning with dialog ducking. |

---

## Anark UI4 & 4K vector typography

### Disc format parsers (`libs/fh1data`)

- **UI4 scene graphs (`fh1data/ui_scene.h`):** Parses retail `.bgf`, `.bsg`, and `.fbf` scene hierarchies, including **`SUPER_STACKER`** dynamic list containers, **9-slice** scalable panes (`BigPane01`), 2-texture alpha masks, per-node UV transforms, and keyframe animations.
- **Vector & CJK fonts (`fh1data/vfont.h`, `fh1data/cjk_font.h`):** Parses `fontmap.xml` and all **11 retail vector font roles** (`A`, `B`, `C`, `D`, `E`, `SYM`, `DG1..DG5`) plus CJK bitmap fonts (`CHTB`, `CHSB`, `JPB`, `KORB`) and UTF-8 case folding covering Latin-1, Latin Extended-A, and Cyrillic.

### Single-pass instanced UI renderer (`apps/carview/ui.h`)

Every screen (HUD, pause menu, Autoshow, garage, event hubs, map, Photo Mode, and Shift Engine's own overlays) emits a flat `carview::ui::List` of **96-byte `ui::Instance`** structs rendered in a single instanced GPU pass (`shaders/ui.frag`) — or rasterized identically on the CPU for headless `--menu-png` tests:

| `Kind` | Description |
| --- | --- |
| `kRoundRect` | Signed-distance anti-aliased rounded rectangle (fill or stroke, vertical 2-color gradient, softness). |
| `kLine` | Anti-aliased round-capped line segment. |
| `kArc` | Analytical SDF gauge arc (`a0..a1` clockwise from 12 o'clock) for tachometers and progress rings. |
| `kGlyph` | Fallback stroke-font glyph sampled from a pre-baked **512×512 `R8_UNORM` SDF atlas** (`StrokeSdfAtlas`, 8×8 grid of 64×64 cells), eliminating per-pixel segment loops on GPU. |
| `kImage` | Tinted or rotated atlas quad with optional 2D affine UV matrix (`kUiFlagUvXform`) and additive blending (`kUiFlagAdditive`). |
| `kImageMasked` | Dual-texture masked quad (base image + separate mask UV + border-transparent / tiled repeat flags) for FH1's signature tilted brushstroke blades and HUD masks. |

### 4K UI atlas layout & glyph eviction protection

The UI texture atlas (`kAtlasSize = 4096` on desktop, `2048` on low-VRAM presets; GPU-only patch uploads avoiding a 64 MiB CPU shadow copy) is partitioned into three explicit horizontal bands so heavy artwork streaming can never starve menu text:

```text
Rows    0 .. 1023 : Vector font glyph cache (rasterized in size buckets up to 192 px,
                    with prewarmed common HUD ASCII glyphs and per-frame eviction
                    protection so active menu letters never fall back to blurry low-res slots)
Rows 1024 .. 2047 : Persistent HUD & UI4 chrome textures (tachometer, masks, controller glyphs)
Rows 2048 .. 4095 : LRU-evicted transient artwork (event tickets, car thumbnails, logos, upgrades)
```

### Multi-aspect scaling & inverse hit-testing

- **Uniform scaling:** UI4 screens lay out in a 16:9 virtual canvas and scale uniformly across **4:3, 16:10, 16:9, 21:9/32:9 ultrawide, and mobile portrait** viewports, while background/fullscreen quads opt into physical edge-to-edge coverage (`kUiFlagFullscreen`, `kUiFlagFullscreenCover`, `kUiFlagFullscreenX`).
- **Inverse hit-testing:** Mouse and touch coordinates map through the exact inverse of the tilted-blade UI transform so every menu button, slider, and list item hits cleanly at any aspect ratio or DPI scale.
- **Headless UI inspection:** Developers can render any HUD or menu screen offline to PNG without opening a window via `carview --play <dir> --menu-png out.png` (or `--map-png`, `--career-png`, `--demo-upgrade-shop`, `--demo-photo-mode`, `--demo-touch-hud`).
