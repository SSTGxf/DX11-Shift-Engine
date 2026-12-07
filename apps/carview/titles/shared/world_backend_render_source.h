// Converts world::IWorldBackend visual batches (+ optional MLP circuit fallback)
// into Showroom::WorldTriangles for the unified global renderer.
#pragma once

#include <cstddef>
#include <span>
#include <string>

#include "race/racing_line_provider.h"
#include "showroom.h"
#include "world/material_profile.h"
#include "world/world_backend.h"

namespace carview {

// Extracts world::IWorldBackend::visual_batches() and textures into `out_triangles`
// relative to `(origin_x, origin_z)` for Showroom::set_world / stage_world + WorldGpu.
// When `resident_check` is non-null, textures already resident or queued in Showroom
// emit their stable record ID without re-reading or decoding .bix/.xds bytes.
bool build_world_triangles_from_backend(const world::IWorldBackend& backend, const world::MaterialProfile& mat,
                                        const race::MlpCircuitData* mlp, const void* lights_host_key, double origin_x,
                                        double origin_z, WorldTriangles& out_triangles, size_t& out_world_tris,
                                        size_t& out_xds_textures_used, std::string& error,
                                        const Showroom* resident_check = nullptr);

// Thread-safe span overload for async streaming snapshots: reads geometry exclusively
// from `batches` and only decodes textures not yet resident/queued in `resident_check`.
bool build_world_triangles_from_batches(const world::IWorldBackend& backend,
                                        std::span<const world::WorldVisualBatch> batches,
                                        const world::MaterialProfile& mat, const void* lights_host_key, double origin_x,
                                        double origin_z, WorldTriangles& out_triangles, size_t& out_world_tris,
                                        size_t& out_xds_textures_used, std::string& error,
                                        const Showroom* resident_check = nullptr);

}  // namespace carview
