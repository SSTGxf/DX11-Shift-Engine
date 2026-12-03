---
title: Architecture
section: Technical
order: 1
description: Shift Engine's C++20 library layering, headless-first design, threading model, frame lifecycle, and how to link and embed engine libraries.
---

# Architecture & libraries

Shift Engine is organized as an acyclic stack of C++20 libraries under `libs/` feeding thin application hosts under `apps/`. Every domain library (`fh1data`, `shift_data`, `shift_cars`, `shift_drive`, `shift_audio`, `shift_world`, `shift_traffic`, `shift_garage`, `shift_freeroam`, `shift_race`, `shift_profile`, `shift_setup`) is **headless-first**: it compiles and runs with **zero dependency on Vulkan, DirectX 12, Metal, SDL3, or any windowing system**.

That separation makes physics, audio synthesis, format parsers, world streaming, collision, race AI, career progression, and save serialization fast to test in `ctest -LE corpus` and easy to embed in standalone CLI tools, telemetry harnesses, or custom frontends.

## Library dependency DAG

Lower tiers never depend on higher tiers:

```text
Tier 5 — Applications & Presentation
  apps/carview (carview_render + carview_hud + carview)
  apps/launcher (shift-launcher)
  apps/carbake, apps/soundbake, apps/profile-import, apps/drive
        |
        v
Tier 4 — Game Modes, Persistence & RHI
  shift_freeroam       shift_race            shift_profile       shift_rhi       shift_setup
  (collectibles,       (events, career,      (saves, backups,    (Vulkan 1.3,    (GDFX/XISO,
   outposts, skills,    showcases, Rally)     Pinyon/Xenia        DX12, Metal 3,  STFS, mods,
   1000 Club)                                 import, LAN sync)   RenderGraph)    Turnip)
        |                    |                      |
        v                    v                      v
Tier 3 — World, Traffic, Garage & Cutscenes
  shift_world          shift_traffic         shift_garage        shift_cutscene
  (Colorado streaming, (road graph, AI       (garage inventory,  (cinematic
   collision, sky,      traffic, GPS)         upgrades, tuning,   tracks &
   smashables, VFX)                           PI calculator)      rig evaluation)
        |                    |                      |
        +--------------------+----------------------+
                             |
                             v
Tier 2 — Core Simulation & Audio
  shift_drive                                shift_audio
  (360 Hz vehicle physics, tyres,            (lock-free SPSC RT mixer,
   BVH4/8 collision, damage, AI,              engine synth, XMA2/FSB4,
   cameras, rewind, FFB, UDP)                 SFX, radio, VO, acoustics)
        |                                           |
        +---------------------+---------------------+
                              v
Tier 1 — Asset Resolution & Baking
  shift_cars
  (disc / TU4 / DLC resolver, car catalog, direct-from-disc & .shiftbake loader, mods)
                              |
                              v
Tier 0 — Format Readers & Rules (zero internal dependencies)
  fh1data                                    shift_data
  (ZIP/LZX, .xds, .carbin, world/PVS,        (read-only gamedb.slt rules,
   .bgf/.bsg/.fbf UI4, VFont/CJK, SPA)        event restrictions & queries)
```

### Target reference

| CMake target | Path | Public deps | Primary responsibilities |
| --- | --- | --- | --- |
| `fh1data` | `libs/fh1data` | — | Format parsers: FH1 ZIP/LZX, `.xds` textures, `.carbin` models, Colorado scenery/PVS (`HEXY`, `.pvsz`), `.bgf`/`.bsg`/`.fbf` UI4 scenes, vector/CJK fonts, SPA achievements, string tables, `NativeCache`, `WorkerPool`. |
| `shift_data` | `libs/data` | — | Read-only SQLite access to `gamedb.slt`, car/upgrade/event queries, restriction validation. |
| `shift_cars` | `libs/cars` | `fh1data` | Disc + Title Update v4 + DLC source layering, merged car catalog, direct-from-disc & `.shiftbake` car loading, unified `mods.toml` / `mod.toml` overlay. |
| `shift_drive` | `libs/drive` | `shift_cars` | Fixed-step `Vehicle` physics, tyres, suspension, coupled 4×4 LSD/AWD, `MeshGround` BVH4/BVH8 (AVX2/NEON), `VoxelDamageGrid`, `AiDriver`, cameras, rewind, FFB/Separate USB wheels, DualSense, OpenTrack, Forza UDP Telemetry Out. |
| `shift_audio` | `libs/audio` | `shift_cars`, `fh1data` | Allocation-free RT `AudioEngine`, lock-free SPSC queues & `TripleBuffer`, in-process XMA2/FSB4 decoding, engine harmonic/loop synthesis, FEV1 envelopes, 3D world acoustics, `RadioSystem.xml` + `dr_mp3`, sat-nav/co-driver/narrative VO. |
| `shift_world` | `libs/world` | `fh1data`, `shift_drive` | Colorado & Rally cell streaming, collision mesh assembly, 24-hour `TimeOfDay` & sky, smashables, VFX particles/skidmarks, animated world props & spectators. |
| `shift_traffic` | `libs/traffic` | `shift_drive` | Road graph, free-roam traffic AI, GPS routing and turn prompts. |
| `shift_garage` | `libs/garage` | `shift_cars`, `shift_drive` | Player garage, upgrade installs, tuning sliders, Performance Index (PI) solver, Rally kits. |
| `shift_freeroam` | `libs/freeroam` | `shift_traffic` | Road discovery, discount signs, barn finds, outposts, PR stunts, speed traps/zones, skill chains, roamers, 1000 Club. |
| `shift_race` | `libs/race` | `shift_drive`, `shift_traffic`, `shift_data`, `fh1data`, `shift_cars` | Event orchestration, `CampaignFlow`, showcases, head-to-head, Rally championships and pace notes. |
| `shift_profile` | `libs/profile` | `shift_drive`, `shift_garage`, `fh1data` | Atomic career saves, rolling backups, multi-profile management, read-only PinyonShift/Xenia import, LAN save sync. |
| `shift_rhi` | `libs/rhi` | — | Multi-backend graphics abstraction (Vulkan 1.3, DirectX 12, Metal 3), `RenderGraph`, visibility buffer, clustered lighting, GPU Xenos detiling. |
| `shift_setup` | `libs/setup` | `fh1data` | Clean-room GDFX/XISO extractor, STFS (`CON`/`LIVE`/`PIRS`) installer, mod & Mesa Turnip installer, zero-bake world indexer. |

## Embedding headless libraries in your own C++ tool

Because `libs/` targets carry no SDL3 or Vulkan dependency, you can link any domain library directly in CMake (for example, to run physics sweeps, test tyre setups, parse archives, or render offline audio):

```cmake
add_executable(my_physics_probe main.cpp)
target_link_libraries(my_physics_probe PRIVATE shift_drive)
```

```cpp
#include <cstdio>
#include "drive/vehicle.h"

int main() {
  // Default-constructed CarParams builds a clean synthetic car (zero game data needed).
  drive::CarParams params;
  drive::Vehicle car(params);
  drive::FlatGround ground(0.0);

  car.reset({0.0, 0.0, 0.0}, 0.0);
  car.settle_on_ground(ground);

  drive::Input in{};
  in.throttle = 1.0;

  // Step 5 seconds at the fixed 120 Hz outer rate (internally 3 x 360 Hz substeps).
  for (int i = 0; i < 120 * 5; ++i) {
    car.step(in, ground);
  }
  std::printf("5s launch: %.1f km/h, gear %d, %.0f rpm\n",
              car.speed() * 3.6, car.gear(), car.rpm());
  return 0;
}
```

When you have a local disc mounted, `drive::params_from_physics()` (`libs/drive/include/drive/from_physics.h`) populates `drive::CarParams` from `gamedb.slt` + `physics.zip` + `.carbin` wheel geometry, and `drive::MeshGround` (`libs/drive/include/drive/mesh_ground.h`) replaces `FlatGround` with Colorado's SIMD BVH terrain mesh.

## Runtime host structure (`apps/carview`)

`apps/carview` splits presentation and gameplay hosting into three CMake targets:

1. **`carview_render` (static library):** Renderer (`renderer_*`), GPU-driven scene & world host (`showroom_*`, `world_gpu`), optional hardware RT/PT (`rt_scene`, `rt_pipeline`), UI4 instanced renderer (`ui`, `ui_scene`, `ui4_chrome`), platform/gamepad/touch helpers, frame inspector, and benchmark collector. Shared by `carview`, `shift-launcher`, and headless UI/render tests.
2. **`carview_hud` (static library):** Modular HUD builders (`game_hud_core`, `game_hud_race`, `game_hud_freeroam`, `game_hud_menus`), `hud_scene`, and `rally_hub`.
3. **`carview` (executable / Android `libmain.so` / WebGPU WASM):** Top-level CLI dispatch (`drive_cli`), persistent app shell (`DriveApp`), world host persisting across hot car swaps (`DriveWorldHost`), active session (`DriveSession`), and loop phases (`drive_simulation`, `drive_world_sync`, `drive_hud_sync`, `drive_render_loop`, `drive_frame_render`).

### Hot car swaps vs. world lifetime

`DriveWorldHost` intentionally outlives `DriveSession` and individual vehicles. Changing cars in My Garage, repainting in the livery editor, installing upgrades, or entering/exiting a race calls `Showroom::reload_car()` in place: the Vulkan device, pipeline cache, world geometry arenas, resident world texture LRU, and collision BVH stay live, cutting car switches from ~12 seconds down to **~213 ms**.

## Threading model & frame lifecycle

Concurrency is explicit and bounded — no ad-hoc detached threads or hidden global locks:

| Thread | Ownership | Synchronization |
| --- | --- | --- |
| **Main / Render thread** | SDL3 window & event pump, fixed-step simulation, AI/race/free-roam orchestration, UI4 layout, Vulkan/RHI command recording (`kFramesInFlight = 2`), swapchain present. | Reads completed async staging results at frame boundaries; never blocks on disk I/O during gameplay. |
| **World streaming & worker pool** (`fh1::WorkerPool`) | Off-thread `.zip`/LZX decompression, `.xds` texture decoding, Colorado cell/prop/collision gathering, multi-car AI physics fan-out. | Lock-free job queue / per-frame join before render submission. |
| **GPU resource reaper** | Destroys retired Vulkan buffers, images, and descriptor pools from streaming evictions or traffic despawns. | Reaps objects only after `frames_done >= retire_tag` — zero `vkDeviceWaitIdle()` stalls during streaming. |
| **Audio render thread** (`audio::AudioEngine`) | Real-time 48 kHz stereo mixing, engine synthesis, FEV1 DSP, 3D acoustics, radio playback (`dr_mp3`). | Strictly allocation-free and mutex-free in steady state; communicates with main thread via SPSC command queues and `TripleBuffer` snapshots. Background decoder threads decode FSB4/XMA2/MP3 assets off-thread. |

### Typical windowed frame order

```text
1. SDL_PollEvent + gamepad / wheel / DualSense / touch sampling
2. Menu, overlay, and campaign state dispatch
3. Fixed-timestep simulation (120 Hz outer, 360 Hz inner vehicle substeps; AI, traffic, race, VFX, smashables)
4. Lock-free audio snapshot push (TripleBuffer + SPSC discrete SFX/VO triggers)
5. World streaming poll & incremental GPU arena / LRU texture uploads
6. Camera update + frustum, 2/3-cascade CSM shadow, and cubemap/mirror placement
7. UI4 HUD, minimap, and active screen list build (carview::ui::List)
8. Renderer::draw_frame():
     env cubemap -> CSM shadows -> Z-prepass / HDR scene -> Hi-Z & particles
     -> modern screen-space passes (XeGTAO/SSCS/SSR/volumetrics/motion blur)
     -> optional RT/PT -> bloom/auto-exposure/3D LUT/tonemap/upscale/HDR10
     -> instanced UI4 pass -> queue submit & swapchain present
```

## Further technical reading

- [Vehicle physics, tyres, damage & AI](physics.md) — deep dive into `libs/drive` equations, solvers, BVH8 assembly kernels, voxel damage, AI planning, and UDP telemetry.
- [Renderer, RHI & shaders](rendering.md) — multi-API RHI, GPU-driven `WorldGpu`, shadows, sky/terrain/water shaders, and GLSL/SPIR-V/WGSL toolchain.
- [Asset formats & disc streaming](formats.md) — zero-bake `.iso`/STFS streaming, `gamedb.slt`, `.xds`, `.carbin`, and `HEXY`/`.pvsz` world visibility.
- [Real-time audio & UI4](audio-and-ui.md) — lock-free audio thread, engine DSP, 3D acoustics, Anark UI4 scenes, and 4K VFont atlas.
- [Performance](performance.md) — cross-device uncapped benchmarks and `tools/benchmark.py`.
- [Building](building.md) — compiling from source on Windows, Linux, macOS, Android, and WebGPU, plus unit & corpus tests.
