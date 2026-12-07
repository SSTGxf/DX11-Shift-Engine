// Automated C++ asset, geometry overlap, LOD, and texture integrity telemetry
// for Parity Tooling v2 (Tier-1 Stability & Integrity gates).
#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace carview {

struct PartBoundsRecord {
  std::string name;
  std::array<float, 3> min_xyz{0.0f, 0.0f, 0.0f};
  std::array<float, 3> max_xyz{0.0f, 0.0f, 0.0f};
  bool from_cockpit = false;
};

struct CarAssetAuditEntry {
  std::string media_name;
  std::string carbin_member;
  std::string body_atlas_member;
  uint32_t upgrade_part_overlap_count = 0;
  uint32_t lod0_coarse_standin_used = 0;
  uint32_t fallback_texture_count = 0;
  uint32_t unbound_slot_draws = 0;
  uint32_t cockpit_duplicate_parts = 0;
  uint32_t lod_pool_uv_mismatch_count = 0;
  std::vector<std::string> overlap_pairs;
};

struct MultiGameAssetAudit {
  std::string game_id;
  bool reverse_z_enabled = false;
  bool backface_cull_enabled = false;
  uint32_t cars_audited = 0;
  uint32_t car_upgrade_part_overlap_count = 0;
  uint32_t car_lod0_coarse_standin_used = 0;
  uint32_t car_fallback_texture_count = 0;
  uint32_t car_unbound_slot_draws = 0;
  uint32_t car_cockpit_duplicate_parts = 0;
  uint32_t car_lod_pool_uv_mismatch_count = 0;
  uint32_t world_textures_loaded = 0;
  uint32_t world_textures_dropped_by_cap = 0;
  uint32_t world_unswizzled_xds_uploads = 0;
  uint32_t world_batches_unbound = 0;
  std::vector<CarAssetAuditEntry> cars;

  void record_car(const CarAssetAuditEntry& entry);
  bool tier1_passed() const;
};

// Computes 3D Axis-Aligned Bounding Box Intersection-over-Union in [0..1].
float compute_aabb_iou(const std::array<float, 3>& a_min, const std::array<float, 3>& a_max,
                       const std::array<float, 3>& b_min, const std::array<float, 3>& b_max);

// Detects concurrently active car parts whose bounding boxes overlap above
// `iou_threshold` (catches undeduplicated upgrade bodykits & cockpit duplicates).
uint32_t audit_car_part_overlaps(const std::vector<PartBoundsRecord>& parts, float iou_threshold,
                                 std::vector<std::string>* out_pairs = nullptr, uint32_t* out_cockpit_dups = nullptr);

// Global per-run audit accumulator (decoupled from baselined monolith headers).
MultiGameAssetAudit& active_multi_game_asset_audit();
void reset_multi_game_asset_audit(std::string_view game_id);

// Serializes the complete audit report to JSON for `tools/parity/scorecard.py`.
bool write_asset_audit_json(const std::filesystem::path& path, const MultiGameAssetAudit& audit, std::string& error);

}  // namespace carview
