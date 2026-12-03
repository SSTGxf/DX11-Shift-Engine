---
title: Formats & streaming
section: Technical
order: 4
description: How Shift Engine parses retail Xbox 360 Forza Horizon archives, .iso/STFS containers, gamedb.slt, .xds textures, .carbin models, and Colorado HEXY/.pvsz world visibility tables with zero-bake streaming.
---

# Asset formats & disc streaming

Shift Engine never distributes or embeds game assets. Every parser in `libs/fh1data`, `libs/data`, `libs/cars`, and `libs/setup` reads your retail disc directly using clean-room binary format specifications, with zero dependence on the Xbox 360 executable.

## Zero-bake setup & container layering

### Container readers (`libs/setup`, `libs/fh1data`)

| Container | Library / header | How Shift Engine reads it |
| --- | --- | --- |
| **Xbox 360 `.iso` (XGD3 / XGD2 / XISO)** | `libs/setup` (clean-room GDFX parser) | Reads the disc image's GDFX directory tree directly in 4 MB chunks (on desktop, Android, and WebGPU OPFS) without requiring external ISO tools. |
| **Xbox 360 STFS (`CON` / `LIVE` / `PIRS`)** | `libs/setup` | Verifies and extracts player-owned Title Update v4, Horizon Rally, 1000 Club, and DLC car packs into the user `state/` tree. |
| **FH1 `.zip` / LZX archives** | `fh1data/archive.h`, `fh1data/xmem.h` | Supports stored, Deflate (`inflate.h`), and Xbox `XMEM` LZX compression (`libmspack`) with thread-safe concurrent reads across `fh1::WorkerPool`. |
| **Game database (`gamedb.slt`)** | `libs/data` (SQLite read-only) | Opens the disc's SQLite database read-only and layers Title Update v4, DLC, and `mod.toml` database patches in memory without touching the disc file. |

### Source precedence (`libs/cars`)

Asset resolution follows a deterministic overlay stack from highest to lowest priority:

1. **Enabled mods (`mods.toml` / `mod.toml`)** — live file overrides, DB patches, and hot-reloaded textures.
2. **Title Update v4 & DLC packages** — mounted from `state/` (overrides base disc files and adds Rally / 1000 Club / DLC cars).
3. **Optional `.shiftbake` cache** — pre-baked car geometry/textures if the user chose to run `carbake`.
4. **Retail disc (`media/`)** — direct-from-disc streaming for vehicles, world geometry, UI4, audio, and database.

Because vehicles stream directly from `media/cars/*.zip` and stock audio decodes XMA2 in-process, initial setup only verifies the disc and writes a compact `colorado.index` (~500 MB local footprint instead of an 8 GB mandatory car bake).

## Textures (`.xds`) & Xenos detiling

`fh1data/xds.h` and `fh1data/world_texture.h` parse `.xds` texture headers (endian-swapped Xbox 360 D3D textures):

- **Formats supported:** `DXT1` (BC1), `DXT3` (BC2), `DXT5` (BC3), `DXN` / `CTX1` normal maps (BC5 / decoded RG), `A8R8G8B8`, `R5G6B5`, `L8` / `A8L8`, `A16B16G16R16F`, and 16×16×16 3D LUTs (`TimeOfDay` color grading).
- **Xenos macro/micro detiling:** Decodes Xbox 360 tiled mipmaps both on CPU worker threads (with SIMD helpers) and optionally on the GPU via `rhi/xenos_detile_gpu.h`.
- **Gamma & mip handling:** Preserves sRGB vs. linear texture flags (including linear car thumbnails, 288×160 strip tiles, and normal/roughness maps) and enforces runtime `--texture-cap` limits cleanly for low-VRAM devices.

## Vehicles (`.carbin`) & optional `.shiftbake`

`fh1data/carbin.h` parses `.carbin` model hierarchies directly from disc (or via `carbake` into `.shiftbake`):

- **Scene hierarchy & LODs:** Decodes vertex buffers, quantized normals/UVs, LOD0–LOD5 mesh groups, suspension/wheel hardpoints, brake calipers/rotors, cockpit steering wheel and backlit gauge needles, pop-up/brake/reverse lamp parts, and paint/livery UV layers.
- **Coordinate handedness:** `.carbin` models author `+X right, +Y up, -Z forward`. Upload code mirrors Z to match Shift Engine's `+Z forward` physics and world frame.
- **Damage deformation tail:** Reads per-vertex deformation offsets and lamp crush vectors from `.carbin` and binds them to `drive::VoxelDamageGrid` (`10×10×10` car-space grid) so body panels deform and glass shatters cleanly on impact.

## Colorado world geometry, PVS hex grid & 4-tier LOD

Colorado's open world streams seamlessly using the disc's spatial visibility tables (`libs/fh1data/include/fh1data/hex_pvs.h`, `placements.h`, `props.h`, `collision.h`, `rmb.h`):

### Flat-top odd-q hex grid (`Colorado_00.hex`)

- Magic `"HEXY"` v101, **100.0 m hex radius**, origin `(-6700.0, -6495.1904)`, **91 × 60** grid covering **1,434 zones**, each carrying a 6-bit neighbor connectivity mask (`edge_masks`).
- `HexGrid::lookup_zone(x, z)` maps any world coordinate to its active zone (falling back to a bounded 4-ring BFS minimizing squared distance when outside occupied cells), and `active_zone_ring()` returns the primary zone plus up to 6 connected neighbors.

### Zone lookup & 11-section `.pvsz` files

- `PVSZLookup_00.dat` maps each `zone_id` into `FilenameMap_00.dat` to locate `__R00ZNNNNN.pvsz`, while `PVSZoneSpeeds.dat` supplies per-zone streaming speed budgets.
- Each `.pvsz` file contains 11 sections of external references (`.pgeo` scenery, `.fiz` physics/collision) and per-placement LOD switch distances stored as **Xbox 360 D3D `FLOAT16`** (5-bit exponent, 10-bit mantissa, subnormals flushed to zero, no Inf/NaN so `0x7FFF = +131,008.0` and `0xBC00 = -1.0`).
- `resolve_pvsz_distances()` resolves negative `-1.0` sentinels to the default `[20, 40, 60]` m 4-tier LOD bands, replacing union-of-all-zones overdraw with exact per-zone visibility.

### Collision & `NativeCache`

- `fh1data/collision.h` parses `.fiz` / track collision geometry and `SurfaceTypes.xml` surface attributes (friction, `VelDepFriction`, 9 `Bumpiness` noise modes, soft-ground `Springiness`, drag, and damage scalars).
- `fh1data/native_cache.h` and `drive::MeshGround::serialize_bvh4()` persist pre-built 4-wide SIMD BVH4 blobs alongside `colorado.index`, so warm starts load Colorado tiles without rebuilding collision trees at runtime.

## Local corpus verification tools

Developers working on format parsers can validate changes against their own local disc without ever checking game files into git:

```sh
# Run synthetic unit tests (no disc required; runs in CI)
ctest --test-dir build -LE corpus --output-on-failure

# Run local-disc corpus tests against your own retail disc
SHIFT_GAME_ROOT=/path/to/fh1/disc ctest --test-dir build -L corpus --output-on-failure
```

Corpus tests automatically return exit code `77` (`SKIP_RETURN_CODE 77`) when `SHIFT_GAME_ROOT` is unset.
