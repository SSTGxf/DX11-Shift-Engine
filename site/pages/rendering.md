---
title: Renderer & shaders
section: Technical
order: 3
description: Visual and technical guide to Shift Engine's multi-API RHI (Vulkan 1.3, DirectX 12, Metal 3, WebGPU), 10-stage HDR frame pipeline, WorldGpu culling, CSM shadows, sky/terrain/water shaders, and shader toolchain.
---

# Renderer, RHI & shaders

Shift Engine renders Colorado and every vehicle on one unified reverse-Z HDR pipeline spanning **Vulkan 1.3**, **DirectX 12**, **Metal 3 (MoltenVK + Apple MetalFX)**, and **WebGPU (42 WGSL shaders)**. Optional heavy targets allocate lazily only when enabled by the active preset.

{{diagram:render-pipeline|10-stage HDR frame pipeline inside Renderer::draw_frame() and the four compiled RHI/shader targets.}}

## Key rendering subsystems

<div class="cards">
  <div class="card">
    <p class="card-title">Multi-API RHI (<code>libs/rhi</code>)</p>
    <p>Explicit <code>Device</code>, <code>Swapchain</code>, <code>CommandList</code>, <code>RenderGraph</code>, clustered local lights, visibility buffer, and GPU Xenos detiling. Select with <code>--backend auto|vulkan|dx12|metal</code> or inspect via <code>--list-backends</code>.</p>
  </div>
  <div class="card">
    <p class="card-title">GPU-driven <code>WorldGpu</code> &amp; TBDR</p>
    <p>Persistent world/tree arenas culled by compute frustum + Hi-Z occlusion using split bindless (<code>1× sampler + 4096 images</code>), transient on-chip MSAA for tile GPUs, persistent <code>VkPipelineCache</code>, and zero-stall retirement rings.</p>
  </div>
  <div class="card">
    <p class="card-title">24h Sky, Terrain, Water &amp; Shadows</p>
    <p>Calibrated <code>TimeOfDayA</code> (110 curves, 16 zones, 22 retail 16³ LUTs, 9,096 stars), terrain/road blending, grass shells, <code>LAKE_*</code> water, vegetation-only <code>kAnimTreeSway</code>, and live <strong>Shadow Draw Distance</strong> (Low..Extended) including Far tree shadows.</p>
  </div>
  <div class="card">
    <p class="card-title">Modern post &amp; optional RT/PT</p>
    <p>Lazy-allocated XeGTAO, SSCS, Hi-Z SSR, volumetric shafts, McGuire motion blur, optional Vulkan RT/PT (ReSTIR DI + SVGF), CAS/FSR1/TAAU/MetalFX, VRS, and per-monitor HDR10/scRGB output.</p>
  </div>
</div>

## Platform notes

| Platform | World culling | Pipeline / memory optimizations |
| --- | --- | --- |
| **Windows / Linux** | GPU-driven `WorldGpu` + Hi-Z compute | Persistent `VkPipelineCache`, optional VRS (`-18%` GPU at 1080p on RTX 4080), optional Vulkan RT/PT. |
| **macOS (Apple Silicon)** | CPU-culled direct draws (`gpu_world=0` avoids MoltenVK indirect bugs; `0.66–1.35 ms` CPU p50 on M4 Pro) | Split offscreen/present queues, TBDR transient MSAA, persistent `VkPipelineCache`, Apple MetalFX (+ Frame Interpolation on macOS 26+). |
| **Android (arm64)** | Split bindless on Turnip; CPU-culled fallback on stock drivers | Bundled Mesa Turnip (rootless via `libadrenotools`), TBDR transient MSAA, VRS + ADPF presets. |
| **WebGPU (`/play/`)** | CPU frustum culling into indexed draws | 42 native WGSL shaders, BC compressed textures, WASM SIMD128 + pthreads. |

## Authoring & regenerating shaders

Source GLSL lives in `apps/carview/shaders/`, prebuilt SPIR-V in `apps/carview/shaders/prebuilt/` (56 shaders), and generated WGSL in `apps/carview/webgpu/wgsl/` (42 shaders). After any shader edit, run all three checks before committing:

```sh
python tools/regenerate-shaders.py [--compiler /path/to/glslc]
python tools/generate-wgsl.py
python tools/check-shader-portability.py --check-manifest
```

<div class="visually-hidden" data-agent-text="rendering-details">
libs/rhi headers: rhi/rhi.h, rhi/rhi_types.h (Device, Swapchain, CommandList, BindGroup, BindlessTable, BufferDesc, TextureDesc, SamplerDesc, QueryPool, AccelStruct, create_device), rhi/render_graph.h (RenderGraph with wait_for_last_execution guard), rhi/vis_buffer.h, rhi/meshlet.h, rhi/clustered_lights.h, rhi/xenos_detile_gpu.h, rhi/post_fx_compute.h.
apps/carview renderer modules: renderer_device, renderer_resources, renderer_swapchain, renderer_frame, renderer_modern_setup, renderer_modern_record, renderer_post, renderer_ui; showroom_car_load, showroom_car_state, showroom_pipelines, showroom_upload, showroom_world_stream, showroom_world_gpu, showroom_shadows, showroom_env, showroom_sky, showroom_lights, showroom_vfx, showroom_actors, showroom_draw; world_gpu, rt_scene, rt_pipeline.
Key portability details: split bindless (1 immutable sampler + 4096 sampled images), VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT with DONT_CARE store ops for TBDR MSAA, vk_pipeline_cache.bin validated by vendor/device/UUID, kAnimTreeSway material flag restricting wind sway to foliage so static banners (G-SHOCK, bunting) never Z-fight, and Far-cascade tree shadow cutouts enabled across Windows/Linux/macOS when Shadow Draw Distance scales up.
</div>
