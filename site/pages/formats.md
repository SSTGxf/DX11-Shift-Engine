---
title: Formats & streaming
section: Technical
order: 4
description: Visual and technical guide to Shift Engine's zero-bake disc streaming, .iso/STFS containers, gamedb.slt, .xds textures, .carbin models, and Colorado HEXY/.pvsz world visibility tables.
---

# Asset formats & disc streaming

Shift Engine parses retail Xbox 360 *Forza Horizon* containers and asset formats directly using clean-room binary readers under `libs/fh1data`, `libs/data`, `libs/cars`, and `libs/setup`. Vehicles stream directly from disc and stock XMA2 audio decodes in-process, reducing initial setup to a compact `colorado.index` (~500 MB local footprint).

{{diagram:streaming-pvs|Left: four-layer asset overlay stack from mods down to direct retail disc streaming. Right: Colorado's flat-top odd-q HEXY hex grid, 7-zone active ring, and 4-tier D3D FLOAT16 LOD bands.}}

## Format parsers at a glance

<div class="cards">
  <div class="card">
    <p class="card-title">Disc, STFS &amp; archive containers</p>
    <p>Clean-room GDFX/XISO reader (4 MB streaming chunks on desktop, Android, and WebGPU OPFS), STFS (<code>CON</code>/<code>LIVE</code>/<code>PIRS</code>) extractor, concurrent FH1 ZIP/LZX (<code>libmspack</code>), and read-only SQLite <code>gamedb.slt</code> with in-memory TU v4 / DLC / mod patches.</p>
  </div>
  <div class="card">
    <p class="card-title">Textures (<code>.xds</code>) &amp; Xenos detiling</p>
    <p>Decodes BC1/BC2/BC3, <code>DXN</code>/<code>CTX1</code> normal maps, RGBA8/RGB565/L8/RGBA16F, and 16³ 3D LUTs with CPU worker or GPU compute (<code>rhi/xenos_detile_gpu.h</code>) macro/micro detiling and exact sRGB vs. linear handling.</p>
  </div>
  <div class="card">
    <p class="card-title">Vehicles (<code>.carbin</code>) &amp; damage tail</p>
    <p>Streams LOD0–LOD5 hierarchies, suspension/wheel hardpoints, rotors/calipers, cockpit needles, lamps, paint/livery UVs, and per-vertex deformation offsets bound to <code>drive::VoxelDamageGrid</code> (mirroring Z from <code>-Z</code> to <code>+Z</code> forward on upload).</p>
  </div>
  <div class="card">
    <p class="card-title">Colorado PVS &amp; cached BVH4</p>
    <p>Parses <code>Colorado_00.hex</code> (<code>"HEXY"</code> v101, 100 m radius, 1,434 zones), <code>PVSZLookup_00.dat</code>, and 11-section <code>.pvsz</code> files with Xbox 360 D3D <code>FLOAT16</code> LOD distances; persists pre-built SIMD BVH4 collision blobs in <code>NativeCache</code>.</p>
  </div>
</div>

## Validating parsers locally

Unit tests run on synthetic bytes in CI; optional corpus tests validate every format parser against your own local disc (auto-skipping with exit code `77` when `SHIFT_GAME_ROOT` is unset):

```sh
ctest --test-dir build -LE corpus --output-on-failure
SHIFT_GAME_ROOT=/path/to/fh1/disc ctest --test-dir build -L corpus --output-on-failure
```

<div class="visually-hidden" data-agent-text="formats-details">
Headers in libs/fh1data/include/fh1data/: archive.h (FH1 ZIP/LZX via libmspack + inflate.h + xmem.h), xds.h & world_texture.h (Xbox 360 D3D textures: DXT1/3/5, DXN/CTX1, A8R8G8B8, R5G6B5, L8/A8L8, A16B16G16R16F, 16x16x16 3D LUTs, linear 288x160 strip tiles & car thumbnails, --texture-cap enforcement), carbin.h (LOD0-LOD5, hardpoints, cockpit gauges, lamps, deformation tail, -Z forward mirrored to +Z on upload), hex_pvs.h (Colorado_00.hex magic HEXY v101, hex_radius=100.0 m, origin=(-6700.0, -6495.1904296875), 91x60 grid, 1434 zones, 6-bit edge_masks, 4-ring BFS lookup_zone, active_zone_ring up to 7 zones; FilenameMap_00.dat, PVSZLookup_00.dat, PVSZoneSpeeds.dat; 11-section __R00ZNNNNN.pvsz with Xbox 360 D3D FLOAT16 distances where 0x7FFF=+131008.0 and 0xBC00=-1.0 resolves to [20, 40, 60] m defaults), placements.h, props.h, collision.h (.fiz & SurfaceTypes.xml), rmb.h, native_cache.h (serialized MeshGround BVH4 blobs alongside colorado.index), spa.h, stringtables.h, ui_scene.h, vfont.h, cjk_font.h, worker_pool.h.
Source precedence in libs/cars: 1) enabled mods (mods.toml/mod.toml), 2) TU v4 & DLC STFS packages in state/, 3) optional .shiftbake cache, 4) direct retail disc (.iso GDFX or media/).
</div>
