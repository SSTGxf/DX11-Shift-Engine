// Clean-room carbin upgrade-variant deduplication, stand-in/coarse LOD0 guard,
// cockpit overlap filtering, and multi-atlas texture selection for MultiGameGpuHost.
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

#include "fh1data/carbin.h"
#include "multi_game_asset_audit.h"

namespace carview {

struct CarUpgradeFilter {
  std::unordered_set<std::string> present_lower_parts;

  void index_carbin(const fh1::Carbin& cb);

  // Returns true if `part_name` is a non-stock aftermarket bodykit variant
  // (e.g. bumperFb/c, hoodb/c, wingb, bumperFrace) or broken glass (`glass*b`)
  // that would overlap coplanar stock geometry and cause Z-fighting.
  bool should_skip_upgrade_variant(std::string_view part_name) const;
};

// Returns true if `pool` is a Forza placeholder/stand-in box (<=6 verts,
// 17-vert 0.2m cube, or <=24 verts sitting exclusively on AABB corners).
bool is_stub_carbin_pool(const fh1::CarbinPool& pool);

// Selects the best non-stand-in drawable LOD for `part`, rejecting coarse LOD0
// pools whose vertex count is < 25% of `part.lod_pool` (matching FH1).
uint32_t choose_best_carbin_lod(const fh1::CarbinPart& part, bool* out_rejected_coarse_lod0 = nullptr);

// Computes transformed car-local AABB (`z` flipped) for a carbin part.
PartBoundsRecord build_carbin_part_bounds(const fh1::CarbinPart& part, bool from_cockpit);

// Returns true if a part inside `_cockpit.carbin` belongs to the exterior shell
// (hood, doors, trunk, lamps, mirrors, bumpers, fenders, glass, roof, wipers).
bool is_cockpit_exterior_shell_part(std::string_view part_name_lower);

// Returns true if a `_cockpit.carbin` part duplicates an already-emitted
// exterior part by canonical family or 3D AABB IoU >= `iou_threshold`.
bool is_cockpit_part_duplicate(const PartBoundsRecord& cand, const std::vector<PartBoundsRecord>& emitted_exterior,
                               float iou_threshold = 0.55f);

struct CarAtlasSelection {
  std::string body_lod0_xds;
  std::string body_lod1_xds;
  std::string badge_xds;
  std::string interior_alpha_xds;
};

// Resolves both LOD0 and LOD1+ body atlases plus badge/interior_alpha textures
// from a car archive's member list so LOD1 fallback parts never skew against
// LOD0 atlas UVs.
CarAtlasSelection select_car_atlas_members(const std::vector<std::string>& member_names, std::string_view media_name,
                                           bool loaded_lod0);

}  // namespace carview
