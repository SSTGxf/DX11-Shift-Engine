---
title: Formats & streaming
section: Technical
order: 4
description: Visual and technical guide to Shift Engine's zero-extraction XGD3 ISO and STFS VFS mounting, multi-title ForzaTech 360 parsers (.carbin, .xds, FPVS, HEXY, monolithic .col, .str, .fcx, .crowd), and disc streaming.
---

# Asset formats & disc streaming

Shift Engine parses retail Xbox 360 ForzaTech containers and asset formats directly across *Forza Horizon*, *Forza Horizon 2*, and *Forza Motorsport 3* using clean-room binary readers under `libs/vfs`, `libs/catalog`, `libs/fh1data` (`shift_forzatech360`), `libs/cars`, and `libs/setup`. FH2 and FM3 stream directly from XGD3 `.iso` images and Disc 2 / Title Update STFS containers with zero extraction, while FH1 builds a compact `colorado.index` (~500 MB) and streams vehicles and XMA2 audio directly from disc.

{{diagram:streaming-pvs|Left: four-layer asset overlay stack from mods down to direct retail disc streaming. Right: Colorado's flat-top odd-q HEXY hex grid, 7-zone active ring, and 4-tier D3D FLOAT16 LOD bands.}}

## Format parsers at a glance

<div class="cards">
  <div class="card">
    <p class="card-title">Zero-extraction ISO, STFS &amp; nested ZIP VFS</p>
    <p><code>shift_vfs</code> layers <code>XisoMount</code>, <code>StreamingZipArchive</code> (ForzaTech <code>0x1123</code> direct-offset streaming over multi-GB <code>bin.zip</code>), <code>StfsMount</code> + <code>NestedZipMount</code> for FM3 Disc 2 (<code>--disc2</code>) and FH2 TU2 (<code>--tu</code>), concurrent ZIP/XMem LZX (<code>libmspack</code>), and schema-adaptive <code>ForzaSqliteCatalog</code> across FH1 (221), FH2 (260), and FM3 (177 tables + Disc 2 <code>_merge.slt</code>/<code>.sql</code>).</p>
  </div>
  <div class="card">
    <p class="card-title">Textures (<code>.xds</code>), XPR cubemaps &amp; <code>.str</code> tables</p>
    <p>Decodes BC1/BC2/BC3, <code>DXN</code>/<code>CTX1</code> normal maps, <code>staticCarCubemap.xpr</code> (<code>2_10_10_10</code>/DXT1–5), RGBA8/RGB565/L8/RGBA16F, and 16³ 3D LUTs via CPU or GPU Xenos detiling; <code>StringTableResolver</code> parses retail <code>.str</code> tables with 100% FM3 &amp; FH2 car and track name resolution.</p>
  </div>
  <div class="card">
    <p class="card-title">Multi-version vehicles (<code>.carbin</code> <code>0x0D</code>–<code>0x11</code>)</p>
    <p>Streams FM3 (<code>0x0D</code>/<code>0x0B</code>, 16B/40B vertices) and FH1/FH2 (<code>0x11</code>/<code>0x10</code>) LOD hierarchies, wheel/suspension hardpoints, rotors/calipers, cockpit needles, active aero, paint/livery UVs, and per-vertex deformation offsets bound to <code>drive::VoxelDamageGrid</code>.</p>
  </div>
  <div class="card">
    <p class="card-title">Open worlds, circuits, AI &amp; recordings</p>
    <p>Parses FH1/FH2 <code>FPVS</code> (<code>0x32</code>/<code>0x33</code>), <code>HEXY</code> (<code>0x65</code>, continuous 120 m Anthem streaming across 6 hubs), <code>.pvsz</code>/<code>.fiz</code>, and 273 FH2 <code>.fcx</code>/<code>.fcr</code> Showcase recordings; plus FM3 <code>FPVS 0x18</code>, monolithic circuit <code>.col</code>, <code>MLPDataStart</code> (<code>.geo</code>/<code>.irt</code>/<code>.seg</code>/<code>.pit</code>), <code>carperfpred.bin</code>, and <code>.crowd</code> spectators.</p>
  </div>
</div>

## Validating parsers locally

Unit tests run on synthetic bytes in CI; optional corpus tests validate every format parser against your own local discs (auto-skipping with exit code `77` when unset):

```sh
ctest --test-dir build -LE corpus --output-on-failure
SHIFT_FH1_ROOT=/path/to/fh1/disc SHIFT_FH2_ISO=/path/to/fh2.iso SHIFT_FM3_ROOT=/path/to/fm3/disc1 \
  ctest --test-dir build -L corpus --output-on-failure
```

<div class="visually-hidden" data-agent-text="formats-details">
Headers in libs/fh1data/include/fh1data/: archive.h (FH1 ZIP/LZX via libmspack + inflate.h + xmem.h), xds.h & world_texture.h (Xbox 360 D3D textures: DXT1/3/5, DXN/CTX1, A8R8G8B8, R5G6B5, L8/A8L8, A16B16G16R16F, 16x16x16 3D LUTs, linear 288x160 strip tiles & car thumbnails, --texture-cap enforcement), carbin.h (LOD0-LOD5, hardpoints, cockpit gauges, lamps, deformation tail, -Z forward mirrored to +Z on upload), hex_pvs.h (Colorado_00.hex magic HEXY v101, hex_radius=100.0 m, origin=(-6700.0, -6495.1904296875), 91x60 grid, 1434 zones, 6-bit edge_masks, 4-ring BFS lookup_zone, active_zone_ring up to 7 zones; FilenameMap_00.dat, PVSZLookup_00.dat, PVSZoneSpeeds.dat; 11-section __R00ZNNNNN.pvsz with Xbox 360 D3D FLOAT16 distances where 0x7FFF=+131008.0 and 0xBC00=-1.0 resolves to [20, 40, 60] m defaults), placements.h, props.h, collision.h (.fiz & SurfaceTypes.xml), rmb.h, native_cache.h (serialized MeshGround BVH4 blobs alongside colorado.index), spa.h, stringtables.h, ui_scene.h, vfont.h, cjk_font.h, worker_pool.h.
Source precedence in libs/cars: 1) enabled mods (mods.toml/mod.toml), 2) TU v4 & DLC STFS packages in state/, 3) optional .shiftbake cache, 4) direct retail disc (.iso GDFX or media/).
</div>
