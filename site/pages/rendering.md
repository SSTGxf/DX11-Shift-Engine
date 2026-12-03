---
title: Renderer & shaders
section: Technical
order: 3
description: Shift Engine's multi-API RHI (Vulkan 1.3, DirectX 12, Metal 3, WebGPU), 10-stage HDR frame pipeline, GPU-driven WorldGpu culling, CSM shadows, sky/terrain/water shaders, and GLSL-to-WGSL toolchain.
---

# Renderer, RHI & shaders

Shift Engine renders Colorado and every vehicle on one unified HDR pipeline targeting **Vulkan 1.3**, **DirectX 12**, **Metal 3 (via MoltenVK + Apple MetalFX)**, and **WebGPU (42 native WGSL shaders)**.

## Multi-API RHI (`libs/rhi`)

`libs/rhi` (`namespace shift::rhi`) exposes a thin, explicit abstraction over modern command-list APIs:

| Header | Purpose |
| --- | --- |
| `rhi/rhi.h` & `rhi/rhi_types.h` | `Device`, `Swapchain`, `CommandList`, `BindGroup` / `BindlessTable`, `BufferDesc`, `TextureDesc`, `SamplerDesc`, `QueryPool`, `AccelStruct` (BLAS/TLAS), and `create_device(DeviceDesc)` factory (`Auto`, `Vulkan`, `D3D12`, `Metal`). |
| `rhi/render_graph.h` | Declarative pass dependency graph (`RenderGraph`) with automatic resource lifetime & barrier synthesis and `wait_for_last_execution()` fence guards for slow/software adapters. |
| `rhi/vis_buffer.h` & `rhi/meshlet.h` | Visibility buffer & meshlet geometry representation for modern RHI experiments and tests. |
| `rhi/clustered_lights.h` | 3D frustum-clustered local light grid for multi-car headlights, taillights, and festival light sources. |
| `rhi/xenos_detile_gpu.h` | Compute-shader Xbox 360 tiled texture detiling on the GPU. |
| `rhi/post_fx_compute.h` | Compute post-processing passes (bloom, exposure, tonemap, upscaling). |

Select a backend at runtime with `--backend auto|vulkan|dx12|metal`, or list compiled backends and detected GPUs with `carview --list-backends`.

## 10-stage HDR frame pipeline (`apps/carview`)

Inside `Renderer::draw_frame()` (`renderer_frame.cpp`, `renderer_post.cpp`, `renderer_modern_record.cpp`, `showroom_draw.cpp`), every frame executes up to 10 stages, lazily allocating optional targets only when enabled by the active preset:

```text
1. Pre-pass hooks (SceneHooks::before)
   - Per-frame UBOs, 24h Sky/ToD uniforms, clustered lights
   - Amortized dynamic environment cubemap + 3-band cockpit rear/side mirrors
   - GPU-driven WorldGpu frustum + Hi-Z occlusion culling (world_cull.comp, tree_cull.comp)
2. Cascaded Sun Shadows (showroom_shadows.cpp)
   - 2- or 3-cascade D32 reverse-Z shadow atlas (Near / Mid / Far)
   - Configurable Shadow Draw Distance (Low .. Ultra / Extended) scaling cascade
     splits and tree-shadow cutoffs (including Far-cascade tree cutouts on macOS)
   - Optional PCSS soft penumbra filtering
3. Main HDR Scene Pass (reverse-Z, optional Z-prepass, live MSAA 1x / 2x / 4x)
   - Discard-free opaque world pass (early_fragment_tests) + terrain/road blending
   - Grass shells, cutout foliage/props (with per-material kAnimTreeSway bit so
     static banners like G-SHOCK/bunting never inherit tree wind flutter)
   - Reflective Colorado lake/reservoir water shader
   - Early-Z sky dome & 9,096-star starfield drawn after opaque geometry at far depth
   - Instanced player/AI/traffic cars (clearcoat PBR, voxel damage deformation,
     backlit gauges, car glass, projected headlights)
4. Hi-Z Depth Pyramid & Soft Particles / Glows (hiz_gen.comp)
   - Builds mip chain for next-frame occlusion culling and Hi-Z SSR
   - Soft particles, tyre smoke, skidmarks, smashable debris, fireworks, lamp glows
5. Modern Screen-Space Passes (renderer_modern_record.cpp, lazy-allocated)
   - XeGTAO / SSAO, screen-space contact shadows (SSCS), Hi-Z SSR reflections
   - Occluded volumetric sun shafts & atmospheric fog
   - Per-object / camera motion vectors + McGuire tile-based motion blur
6. Optional Hardware Ray Tracing / Path Tracing (rt_scene.cpp, rt_pipeline.cpp)
   - BLAS/TLAS updates, Tier-1 ray-query reflections/shadows/AO, and
     real-time / Photo Mode path tracing with ReSTIR DI + SVGF denoiser
7. Post-Processing Chain (renderer_post.cpp)
   - 6-level bloom pyramid, adaptive auto-exposure, retail 16x16x16 3D LUT grading,
     filmic tonemapping, and optical Photo Mode effects
8. Anti-Aliasing, Upscaling & Output Calibration
   - FXAA, CAS, FSR1, TAAU, Apple MetalFX (and macOS 26+ MetalFX Frame Interpolation)
   - Optional Variable Rate Shading (--vrs)
   - Per-monitor HDR10 / scRGB swapchain calibration
9. UI4 Instanced Overlay Pass (renderer_ui.cpp)
   - Single-pass instanced 96-byte UI4 quads/glyphs/masked images + CPU debug overlays
10. Queue Submit & Swapchain Present
   - Frame-in-flight retirement ring (kFramesInFlight = 2); zero vkDeviceWaitIdle() stalls
```

## GPU-driven world rendering (`WorldGpu`) & portability

Colorado's terrain, buildings, props, and 60,000+ billboard trees live in persistent GPU vertex/index arenas (`world_gpu.cpp`, `showroom_world_gpu.cpp`):

- **Split bindless descriptors:** Rather than binding `COMBINED_IMAGE_SAMPLER[4096]` (which exceeds per-stage sampler limits on Apple Silicon / Metal 3 Argument Buffers and many mobile GPUs), `WorldGpu` binds **1 immutable `VK_DESCRIPTOR_TYPE_SAMPLER`** alongside **`VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE[4096]`**.
- **World texture LRU & zero-hitch retirement:** World textures stream into a bounded LRU descriptor table. Despawned traffic actors and evicted textures are placed on a frame-tagged retirement ring and destroyed by the reaper thread once `frames_done >= retire_tag`.
- **TBDR transient MSAA:** On tile-based GPUs (Apple Silicon, Qualcomm Adreno, ARM Mali), MSAA color and offscreen depth targets use `VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT` / lazily allocated memory with `DONT_CARE` store ops so resolves stay on-chip instead of flushing full-resolution buffers to system RAM.
- **Persistent `VkPipelineCache`:** All graphics and compute pipelines share a vendor-, device-, and UUID-validated `vk_pipeline_cache.bin`, eliminating repeated shader compilation hitches across restarts.
- **macOS MoltenVK note:** Indirect draw culling (`gpu_world`) is currently disabled by default on macOS to avoid MoltenVK indirect-buffer issues, falling back to direct CPU-culled draws (`0.66–1.35 ms` CPU p50 on M4 Pro).
- **WebGPU (`/play/`):** Uses CPU frustum culling into indexed WebGPU draws with BC compressed textures and 42 WGSL shaders compiled via Emscripten (`apps/carview/webgpu/`).

## World lighting, shadows & retail material parity

- **Calibrated 24-hour Sky & Time-of-Day (`showroom_sky.cpp`, `libs/world`):** Reads `TimeOfDayA` (110 curves), 16 Colorado climate zones, 22 retail 16³ 3D LUTs, and `realtimesky.zip` (9,096 stars) with calibrated noon, sunset, and night scattering/exposure constants.
- **Shadow Draw Distance:** Exposed live in Pause → Settings → Video (`Low` through `Ultra` / `Extended`). Scales both terrain cascade distances and Mid/Far-cascade tree shadow cutout radii consistently across Windows, Linux, and macOS.
- **World material shaders:** Implement multi-layer terrain/road blending with detail normals and optional hex-tiling (anti-repetition), reflective lake/reservoir water (`LAKE_*`), grass shells, and per-material wind sway (`kAnimTreeSway`) restricted strictly to vegetation so alpha-tested banners and bunting remain crisp.

## Authoring & regenerating shaders

Source GLSL shaders live under `apps/carview/shaders/` (`.vert`, `.frag`, `.comp`, `.glsl`), prebuilt SPIR-V binaries under `apps/carview/shaders/prebuilt/` (56 shaders), and generated WebGPU WGSL shaders under `apps/carview/webgpu/wgsl/` (42 shaders).

When editing any shader, always run the full regeneration and portability gate before committing:

```sh
# 1. Recompile prebuilt SPIR-V (auto-detects glslc / glslangValidator)
python tools/regenerate-shaders.py [--compiler /path/to/glslc]

# 2. Regenerate WebGPU WGSL shaders from GLSL/SPIR-V
python tools/generate-wgsl.py

# 3. Verify Vulkan 1.3 / Metal 3 / DX12 / WebGPU portability manifest
python tools/check-shader-portability.py --check-manifest
```

CI runs `check-shader-portability.py --check-manifest` on every push and release tag to guarantee that no shader uses unguarded desktop-only features or drifts out of sync with the prebuilt SPIR-V / WGSL manifests.
