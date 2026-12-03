---
title: Architecture
section: Technical
order: 1
description: Shift Engine's C++20 library layering, headless-first design, threading model, frame lifecycle, and how to link and embed engine libraries.
---

# Architecture & libraries

Shift Engine is a strictly acyclic stack of C++20 libraries under `libs/` feeding thin application hosts under `apps/`. Every domain library (`fh1data`, `shift_data`, `shift_cars`, `shift_drive`, `shift_audio`, `shift_world`, `shift_traffic`, `shift_garage`, `shift_freeroam`, `shift_race`, `shift_profile`, `shift_setup`) is **headless-first**: zero Vulkan, DirectX 12, Metal, or SDL3 dependencies.

{{diagram:arch-layers|6-tier C++20 library dependency DAG. Lower tiers never depend on higher tiers, and everything inside the dashed boundary builds and tests headlessly.}}

## Design highlights

<div class="cards">
  <div class="card">
    <p class="card-title">Headless-first C++20 libraries</p>
    <p>Link <code>shift_drive</code>, <code>fh1data</code>, or <code>shift_audio</code> directly in CLI tools or <code>ctest</code> suites with no GPU or windowing system.</p>
  </div>
  <div class="card">
    <p class="card-title">Hot car swaps (~213 ms)</p>
    <p><code>DriveWorldHost</code> outlives <code>DriveSession</code>. Swapping cars in My Garage keeps the Vulkan device, pipeline cache, world arenas, and BVH resident.</p>
  </div>
  <div class="card">
    <p class="card-title">Bounded explicit concurrency</p>
    <p>4 clear thread roles: Main/Render, <code>fh1::WorkerPool</code> streaming/AI, deferred GPU resource reaper (0 <code>vkDeviceWaitIdle</code> stalls), and lock-free RT audio.</p>
  </div>
  <div class="card">
    <p class="card-title">Clean-room provenance</p>
    <p>Independently authored from format and behavioral specs; every push is verified by <code>tools/check-provenance.py</code>.</p>
  </div>
</div>

## Embedding a headless library

Link any domain target in CMake to run physics sweeps, inspect archives, or render offline audio with zero game data required for synthetic defaults:

```cmake
add_executable(my_physics_probe main.cpp)
target_link_libraries(my_physics_probe PRIVATE shift_drive)
```

```cpp
#include <cstdio>
#include "drive/vehicle.h"

int main() {
  drive::CarParams params;        // default-constructed synthetic car
  drive::Vehicle car(params);
  drive::FlatGround ground(0.0);

  car.reset({0.0, 0.0, 0.0}, 0.0);
  car.settle_on_ground(ground);

  drive::Input in{};
  in.throttle = 1.0;
  for (int i = 0; i < 120 * 5; ++i) car.step(in, ground);

  std::printf("5s launch: %.1f km/h, gear %d, %.0f rpm\n",
              car.speed() * 3.6, car.gear(), car.rpm());
}
```

With a local disc mounted, `drive::params_from_physics()` loads per-car tables from `gamedb.slt` + `physics.zip`, and `drive::MeshGround` replaces `FlatGround` with Colorado's SIMD BVH mesh.

## Library & runtime map

| Target | Path | Role |
| --- | --- | --- |
| `fh1data` / `shift_data` | `libs/fh1data`, `libs/data` | Format readers (ZIP/LZX, `.xds`, `.carbin`, `HEXY`/`.pvsz`, UI4, VFont/CJK, SPA) and read-only `gamedb.slt` rules. |
| `shift_cars` | `libs/cars` | Disc + TU v4 + DLC resolver, direct-from-disc & `.shiftbake` car loader, `mods.toml` overlay. |
| `shift_drive` | `libs/drive` | 360 Hz vehicle physics, tyres, 4×4 LSD/AWD, BVH4/BVH8 collision, voxel damage, AI, cameras, FFB, UDP telemetry. |
| `shift_audio` | `libs/audio` | Lock-free 48 kHz RT audio thread, in-process XMA2/FSB4, engine DSP, FEV1, 3D acoustics, radio, VO. |
| `shift_world` / `traffic` / `garage` | `libs/world`, `traffic`, `garage` | Colorado cell streaming, collision, 24h sky, VFX, road graph & traffic AI, upgrades/tuning/PI solver. |
| `shift_freeroam` / `race` / `profile` | `libs/freeroam`, `race`, `profile` | Collectibles, barn finds, 1000 Club, race events, Horizon Rally, atomic saves, PinyonShift/Xenia import. |
| `shift_rhi` / `shift_setup` | `libs/rhi`, `libs/setup` | Multi-API RHI (Vulkan 1.3, DX12, Metal 3) + clean-room GDFX/ISO, STFS, mod, and Turnip installers. |
| `carview` / `shift-launcher` | `apps/carview`, `apps/launcher` | Main runtime (`carview_render` + `carview_hud` + `carview`), native GUI launcher, and CLI tools. |

<div class="visually-hidden" data-agent-text="architecture-details">
Thread ownership:
1. Main / Render thread: SDL3 window and event pump, 120 Hz fixed-step simulation, AI/race/free-roam orchestration, UI4 layout, Vulkan/RHI command recording (kFramesInFlight = 2), swapchain present.
2. World streaming & worker pool (fh1::WorkerPool): off-thread ZIP/LZX decompression, .xds texture decoding, Colorado cell/prop/collision gathering, multi-car AI physics fan-out.
3. GPU resource reaper: destroys retired Vulkan buffers, images, and descriptor pools only after frames_done >= retire_tag (zero vkDeviceWaitIdle stalls).
4. Dedicated Audio render thread (audio::AudioEngine): allocation-free, mutex-free 48 kHz stereo mixing fed via lock-free SPSC command queues and TripleBuffer snapshots; background decoder threads decode FSB4/XMA2/MP3 off-thread.
Windowed frame order: SDL_PollEvent -> menu/overlay/campaign dispatch -> fixed-step simulation -> lock-free audio snapshot push -> world streaming poll & GPU upload -> camera/frustum/shadow/cubemap placement -> UI4 build -> Renderer::draw_frame() 10 stages -> queue submit & present.
apps/carview CMake targets: carview_render (static library shared with shift-launcher and tests), carview_hud (static library), carview (executable / Android libmain.so / WebGPU WASM). Runtime shell: showroom_main -> DriveApp (persists across reloads) -> DriveWorldHost (persists across hot car swaps via Showroom::reload_car) -> DriveSession.
</div>

## Deep dives

- [Vehicle physics, tyres, damage & AI](physics.md)
- [Renderer, RHI & shaders](rendering.md)
- [Formats & disc streaming](formats.md)
- [Real-time audio & UI4](audio-and-ui.md)
- [Performance & benchmarks](performance.md)
- [Building from source](building.md)
