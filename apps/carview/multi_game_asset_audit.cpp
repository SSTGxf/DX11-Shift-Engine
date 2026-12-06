#include "multi_game_asset_audit.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>
#include <system_error>

#include "shift/core/string_utils.h"

namespace carview {
namespace {

bool is_trivial_box(const std::array<float, 3>& mn, const std::array<float, 3>& mx) {
  const float dx = mx[0] - mn[0];
  const float dy = mx[1] - mn[1];
  const float dz = mx[2] - mn[2];
  return !(dx > 0.02f && dy > 0.02f && dz > 0.02f);
}

std::string canonical_part_root(std::string_view name) {
  std::string lo = shift::core::lower_ascii(name);
  if (lo.size() >= 6 && lo.compare(lo.size() - 6, 6, "_cockp") == 0) lo.resize(lo.size() - 6);
  // Strip trailing single upgrade-variant suffix letter (e.g. bumperfa -> bumperf).
  if (lo.size() >= 5) {
    const char last = lo.back();
    const char prev = lo[lo.size() - 2];
    if (last >= 'a' && last <= 'f' && (prev == 'f' || prev == 'r' || prev == 'l' || prev == 'd' || prev == 'g')) {
      lo.pop_back();
    }
  }
  return lo;
}

bool is_lamp_cover_housing_pair(std::string_view a, std::string_view b) {
  const std::string la = shift::core::lower_ascii(a);
  const std::string lb = shift::core::lower_ascii(b);
  auto is_glass = [](const std::string& s) { return s.rfind("glass", 0) == 0 || s.rfind("lexan", 0) == 0; };
  auto is_lamp = [](const std::string& s) {
    return s.find("light") != std::string::npos || s.find("lamp") != std::string::npos ||
           s.find("mirror") != std::string::npos;
  };
  return (is_glass(la) && is_lamp(lb)) || (is_glass(lb) && is_lamp(la));
}

}  // namespace

void MultiGameAssetAudit::record_car(const CarAssetAuditEntry& entry) {
  ++cars_audited;
  car_upgrade_part_overlap_count += entry.upgrade_part_overlap_count;
  car_lod0_coarse_standin_used += entry.lod0_coarse_standin_used;
  car_fallback_texture_count += entry.fallback_texture_count;
  car_unbound_slot_draws += entry.unbound_slot_draws;
  car_cockpit_duplicate_parts += entry.cockpit_duplicate_parts;
  car_lod_pool_uv_mismatch_count += entry.lod_pool_uv_mismatch_count;
  cars.push_back(entry);
}

bool MultiGameAssetAudit::tier1_passed() const {
  return cars_audited > 0u && car_upgrade_part_overlap_count == 0u && car_lod0_coarse_standin_used == 0u &&
         car_fallback_texture_count == 0u && car_cockpit_duplicate_parts == 0u && world_textures_dropped_by_cap == 0u &&
         world_unswizzled_xds_uploads == 0u;
}

float compute_aabb_iou(const std::array<float, 3>& a_min, const std::array<float, 3>& a_max,
                       const std::array<float, 3>& b_min, const std::array<float, 3>& b_max) {
  const float ix0 = std::max(a_min[0], b_min[0]);
  const float iy0 = std::max(a_min[1], b_min[1]);
  const float iz0 = std::max(a_min[2], b_min[2]);
  const float ix1 = std::min(a_max[0], b_max[0]);
  const float iy1 = std::min(a_max[1], b_max[1]);
  const float iz1 = std::min(a_max[2], b_max[2]);
  if (ix1 <= ix0 || iy1 <= iy0 || iz1 <= iz0) return 0.0f;
  const float inter = (ix1 - ix0) * (iy1 - iy0) * (iz1 - iz0);
  const float va =
      std::max(0.0f, a_max[0] - a_min[0]) * std::max(0.0f, a_max[1] - a_min[1]) * std::max(0.0f, a_max[2] - a_min[2]);
  const float vb =
      std::max(0.0f, b_max[0] - b_min[0]) * std::max(0.0f, b_max[1] - b_min[1]) * std::max(0.0f, b_max[2] - b_min[2]);
  const float uni = va + vb - inter;
  return (uni > 1e-6f) ? std::clamp(inter / uni, 0.0f, 1.0f) : 0.0f;
}

uint32_t audit_car_part_overlaps(const std::vector<PartBoundsRecord>& parts, float iou_threshold,
                                 std::vector<std::string>* out_pairs, uint32_t* out_cockpit_dups) {
  uint32_t overlaps = 0;
  uint32_t cockpit_dups = 0;
  for (size_t i = 0; i < parts.size(); ++i) {
    if (is_trivial_box(parts[i].min_xyz, parts[i].max_xyz)) continue;
    const std::string ri = canonical_part_root(parts[i].name);
    for (size_t j = i + 1u; j < parts.size(); ++j) {
      if (is_trivial_box(parts[j].min_xyz, parts[j].max_xyz)) continue;
      if (is_lamp_cover_housing_pair(parts[i].name, parts[j].name)) continue;
      const float iou = compute_aabb_iou(parts[i].min_xyz, parts[i].max_xyz, parts[j].min_xyz, parts[j].max_xyz);
      if (iou < iou_threshold) continue;
      const std::string rj = canonical_part_root(parts[j].name);
      const bool cross_cockpit = (parts[i].from_cockpit != parts[j].from_cockpit);
      if (cross_cockpit) {
        ++cockpit_dups;
      } else if (ri == rj || iou >= 0.85f) {
        ++overlaps;
      } else {
        continue;
      }
      if (out_pairs && out_pairs->size() < 24u) {
        std::ostringstream oss;
        oss << parts[i].name << " <-> " << parts[j].name << " (iou=" << int(std::lround(iou * 100.0f)) << "%)";
        out_pairs->push_back(oss.str());
      }
    }
  }
  if (out_cockpit_dups) *out_cockpit_dups = cockpit_dups;
  return overlaps;
}

MultiGameAssetAudit& active_multi_game_asset_audit() {
  static MultiGameAssetAudit g_audit;
  return g_audit;
}

void reset_multi_game_asset_audit(std::string_view game_id) {
  auto& a = active_multi_game_asset_audit();
  a = MultiGameAssetAudit{};
  a.game_id = std::string(game_id);
}

bool write_asset_audit_json(const std::filesystem::path& path, const MultiGameAssetAudit& audit, std::string& error) {
  std::error_code ec;
  if (!path.parent_path().empty()) std::filesystem::create_directories(path.parent_path(), ec);
  std::ofstream ofs(path, std::ios::trunc);
  if (!ofs) {
    error = "failed to open asset audit JSON: " + path.string();
    return false;
  }
  ofs << "{\n";
  ofs << "  \"schema\": \"shift-engine.asset-audit.v1\",\n";
  ofs << "  \"game_id\": \"" << shift::core::json_escape(audit.game_id) << "\",\n";
  ofs << "  \"passed\": " << (audit.tier1_passed() ? "true" : "false") << ",\n";
  ofs << "  \"reverse_z_enabled\": " << (audit.reverse_z_enabled ? "true" : "false") << ",\n";
  ofs << "  \"backface_cull_enabled\": " << (audit.backface_cull_enabled ? "true" : "false") << ",\n";
  ofs << "  \"cars_audited\": " << audit.cars_audited << ",\n";
  ofs << "  \"car_upgrade_part_overlap_count\": " << audit.car_upgrade_part_overlap_count << ",\n";
  ofs << "  \"car_lod0_coarse_standin_used\": " << audit.car_lod0_coarse_standin_used << ",\n";
  ofs << "  \"car_fallback_texture_count\": " << audit.car_fallback_texture_count << ",\n";
  ofs << "  \"car_unbound_slot_draws\": " << audit.car_unbound_slot_draws << ",\n";
  ofs << "  \"car_cockpit_duplicate_parts\": " << audit.car_cockpit_duplicate_parts << ",\n";
  ofs << "  \"car_lod_pool_uv_mismatch_count\": " << audit.car_lod_pool_uv_mismatch_count << ",\n";
  ofs << "  \"world_textures_loaded\": " << audit.world_textures_loaded << ",\n";
  ofs << "  \"world_textures_dropped_by_cap\": " << audit.world_textures_dropped_by_cap << ",\n";
  ofs << "  \"world_unswizzled_xds_uploads\": " << audit.world_unswizzled_xds_uploads << ",\n";
  ofs << "  \"world_batches_unbound\": " << audit.world_batches_unbound << ",\n";
  ofs << "  \"cars\": [\n";
  for (size_t i = 0; i < audit.cars.size(); ++i) {
    const auto& c = audit.cars[i];
    ofs << "    {\n";
    ofs << "      \"media_name\": \"" << shift::core::json_escape(c.media_name) << "\",\n";
    ofs << "      \"carbin_member\": \"" << shift::core::json_escape(c.carbin_member) << "\",\n";
    ofs << "      \"body_atlas_member\": \"" << shift::core::json_escape(c.body_atlas_member) << "\",\n";
    ofs << "      \"upgrade_part_overlap_count\": " << c.upgrade_part_overlap_count << ",\n";
    ofs << "      \"lod0_coarse_standin_used\": " << c.lod0_coarse_standin_used << ",\n";
    ofs << "      \"fallback_texture_count\": " << c.fallback_texture_count << ",\n";
    ofs << "      \"unbound_slot_draws\": " << c.unbound_slot_draws << ",\n";
    ofs << "      \"cockpit_duplicate_parts\": " << c.cockpit_duplicate_parts << ",\n";
    ofs << "      \"lod_pool_uv_mismatch_count\": " << c.lod_pool_uv_mismatch_count << ",\n";
    ofs << "      \"overlap_pairs\": [";
    for (size_t pi = 0; pi < c.overlap_pairs.size(); ++pi) {
      if (pi > 0) ofs << ", ";
      ofs << "\"" << shift::core::json_escape(c.overlap_pairs[pi]) << "\"";
    }
    ofs << "]\n    }" << (i + 1u < audit.cars.size() ? "," : "") << "\n";
  }
  ofs << "  ]\n}\n";
  return bool(ofs);
}

}  // namespace carview
