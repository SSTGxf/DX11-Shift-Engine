// World PVS spatial evaluator, file-frame OBB closest-point distance,
// exact 4-tier LOD flag selector, and zone-scoped visible model filtering.
//
// Spec: WORLD-GEOMETRY (horizon1-recomp docs/formats/WORLD_GEOMETRY.md,
// "PVS hex-grid lookup, 4-tier LOD, and MIDDIST depth").
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include "fh1data/hex_pvs.h"
#include "fh1data/placements.h"

namespace world {

// Bit flags stored in the 32-bit flags word (+4) of each 18-byte object record
// in Colorado_00.pvs.
namespace pvs_flags {
inline constexpr uint32_t kLod0 = 0x00000800u;         // bit 11: draw in tier 0 (dist < d0)
inline constexpr uint32_t kLod1 = 0x00001000u;         // bit 12: draw in tier 1 (d0 <= dist < d1)
inline constexpr uint32_t kLod2 = 0x00002000u;         // bit 13: draw in tier 2 (d1 <= dist < d2, or >= d2 if bit 14 clear)
inline constexpr uint32_t kLodMask = 0x00003800u;      // bits 11..13 (_NoLOD sets all three)
inline constexpr uint32_t kCullPastD2 = 0x00004000u;   // bit 14: cull when dist >= d2
inline constexpr uint32_t kShadowOnly = 0x00800000u;   // bit 23: shadow pass only (Shadow_Terrain_*)
inline constexpr uint32_t kCubemapOnly = 0x01000000u;  // bit 24: cubemap faces only (TERR_CUBE_*)
inline constexpr uint32_t kNonMainMask = kShadowOnly | kCubemapOnly;  // 0x01800000u
inline constexpr uint32_t kBypassLod = 0x80000000u;    // bit 31: bypass LOD distance test
}  // namespace pvs_flags

// Extracts the big-endian u32 flags word (+4..+7) from a parsed fh1::PvsObject.
inline uint32_t pvs_object_flags(const fh1::PvsObject& obj) {
  return (static_cast<uint32_t>(obj.field_4) << 16) | static_cast<uint32_t>(obj.field_6);
}

// Render view pass selector for PVS flag & distance clamping semantics.
enum class PvsViewKind : uint8_t {
  kMain,        // main camera view: excludes shadow-only (bit 23) and cubemap-only (bit 24)
  kCubemap,     // cubemap faces (views 0..5): clamps dist_sq >= d1^2; excludes shadow-only
  kReflection,  // reflection views (views 6..8): clamps dist_sq >= d1^2; checks sec6 bool; excludes shadow/cubemap-only
  kShadow,      // shadow pass (view 24): excludes cubemap-only
};

// File-frame (-Z) oriented bounding box from Colorado_00.pvs (15 floats:
// 3 orthonormal axis rows, OBB center, and 3 half-extents).
struct PvsObb {
  std::array<std::array<float, 3>, 3> axes{{{1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}}};
  std::array<float, 3> center{};
  std::array<float, 3> half_extents{};

  static PvsObb from_model_obb(const fh1::PvsModelObb& raw);

  // Transforms this local-space model OBB into file-frame world space using a
  // .pvsz placement record (world-space placements with identity rotation are
  // returned unchanged).
  PvsObb transformed_by_placement(const fh1data::PvszPlacement& placement) const;

  // Squared Euclidean distance from a file-frame (-Z) point to the closest
  // point on this OBB (0.0 when inside the OBB).
  double closest_distance_sq_file(const std::array<double, 3>& point_file) const;

  // Squared Euclidean distance from a game-frame (+Z) point to the closest
  // point on this OBB (negates Z into file frame).
  double closest_distance_sq_game(const std::array<double, 3>& point_game) const;
};

struct PvsVisibleEntry {
  uint32_t zone_entry_index = 0;    // index into PvszZone::raw_object_ids / placements
  uint32_t object_id = 0;           // bits 0..30 (.pvs object table index)
  uint16_t render_model_index = 0;  // 1-based coloradoout.<member>.rmb.bin index
  int16_t lod_sibling_delta = 0;    // signed delta to higher-detail LOD sibling
  uint32_t flags = 0;               // .pvs object flags
  double distance_sq = 0.0;         // squared distance from camera to OBB
  bool world_space = false;         // true when placement position == (0,0,0)
  bool visibility_flag = false;     // bit 31 of raw_object_ids[zone_entry_index]
};

struct PvsFilterOptions {
  PvsViewKind view = PvsViewKind::kMain;
  int route = 0;                   // 0 = free roam, -1 = all routes
  bool include_world_space = true;
  bool include_local_space = true;
  bool require_valid_obb = false;  // when false, falls back to placement position distance if OBB missing
};

struct PvsFilterResult {
  int32_t active_zone_id = -1;
  std::vector<PvsVisibleEntry> visible;
  std::vector<uint16_t> visible_world_models;  // sorted, deduplicated world-space render_model_index values
  std::vector<uint16_t> visible_local_models;  // sorted, deduplicated local-space render_model_index values

  size_t evaluated = 0;
  size_t culled_view_flags = 0;   // shadow-only (bit 23) or cubemap-only (bit 24)
  size_t culled_route = 0;        // filtered by route list
  size_t culled_reflection = 0;   // filtered by sec6 reflection-visibility bool
  size_t culled_lod = 0;          // filtered by 4-tier OBB distance LOD test

  bool contains_world_model(uint16_t render_model_index) const;
  bool contains_local_model(uint16_t render_model_index) const;
};

// Evaluates spatial PVS zone lookup (Colorado_00.hex), zone filename resolution
// (PVSZLookup_00.dat + FilenameMap_00.dat), and exact 4-tier OBB distance LOD
// filtering over .pvsz zone files and the .pvs object/OBB table.
class PvsEvaluator {
 public:
  // View-mask filter for shadow-only (bit 23) and cubemap-only (bit 24) flags.
  static bool view_allows_flags(uint32_t flags, PvsViewKind view);

  // Exact 4-tier LOD selector on squared distance `dist_sq` against resolved
  // [d0, d1, d2] thresholds (with cubemap/reflection dist_sq >= d1^2 clamp).
  static bool evaluate_lod_tiers(uint32_t flags, double dist_sq, const std::array<float, 3>& distances,
                                 PvsViewKind view = PvsViewKind::kMain);

  // Computes file-frame OBB closest-point squared distance from a game-frame
  // camera position and evaluates the 4-tier LOD selector.
  static bool evaluate_object_lod(uint32_t flags, const PvsObb& obb_file, const std::array<double, 3>& camera_game,
                                  const std::array<float, 3>& distances, PvsViewKind view = PvsViewKind::kMain,
                                  double* out_dist_sq = nullptr);

  // Stateless zone-scoped visible model filtering helper: evaluates every entry
  // of `zone` against `object_table` (flags + file-frame OBBs) at `camera_game`.
  // Natively excludes shadow/cubemap-only models and zone-absent MIDDIST /
  // UberLOD patches (such as Finley Dam Zone 1424) with zero artificial depth bias.
  static PvsFilterResult filter_visible_models(const fh1data::PvszZone& zone, const fh1::PvsObjectTable& object_table,
                                               const std::array<double, 3>& camera_game,
                                               const PvsFilterOptions& options = {}, int32_t zone_id = -1);

  bool load_hex_grid(const std::filesystem::path& hex_path, std::string* error = nullptr);
  bool load_lookup(const std::filesystem::path& lookup_path, const std::filesystem::path& filename_map_path,
                   std::string* error = nullptr);

  void set_hex_grid(fh1data::HexGrid grid);
  void set_lookup(fh1data::PvszLookup lookup, fh1data::FilenameMap filenames);
  void set_object_table(const fh1::PvsObjectTable* table) { object_table_ = table; }

  const fh1data::HexGrid& hex_grid() const { return hex_grid_; }
  const fh1data::PvszLookup& lookup() const { return lookup_; }
  const fh1data::FilenameMap& filenames() const { return filenames_; }
  const fh1::PvsObjectTable* object_table() const { return object_table_; }

  int32_t lookup_zone(double game_x, double game_z, int max_bfs_rings = fh1data::HexGrid::kDefaultBfsRings) const;
  std::vector<int32_t> active_zone_ring(double game_x, double game_z,
                                        int max_bfs_rings = fh1data::HexGrid::kDefaultBfsRings) const;
  std::string zone_filename(int32_t zone_id) const;

  // Stateful overload using the bound object table and hex grid.
  PvsFilterResult filter_visible_models(const fh1data::PvszZone& zone, const std::array<double, 3>& camera_game,
                                        const PvsFilterOptions& options = {}) const;

 private:
  fh1data::HexGrid hex_grid_;
  fh1data::PvszLookup lookup_;
  fh1data::FilenameMap filenames_;
  const fh1::PvsObjectTable* object_table_ = nullptr;
};

}  // namespace world
