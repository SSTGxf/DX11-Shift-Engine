// ForzaTech 360 `.crowd` v2 spectator placement parser (FM3/FM4/FH).
//
// Big-endian binary layout:
//   - Header (12 B): u32 version (2), u32 cluster_count, u32 spectator_count
//     (stub .crowd files are 12 bytes with 0 clusters and 0 spectators)
//   - cluster_count * 52-byte cluster records:
//     float aabb_min[3], float aabb_max[3], float sphere_center[3],
//     float sphere_radius, u32 flags, u32 start_index, u32 count
//   - spectator_count * 16-byte spectator entries:
//     u8 seated, u8 variant_id, u8 tint_alpha, u8 flags, u32 reserved,
//     u16 be_f16_dx, u16 be_f16_dy, u16 be_f16_dz, u16 be_f16_yaw
//     (world position = owning cluster sphere_center + (dx, dy, dz))
#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace fh1 {

struct CrowdCluster {
  std::array<float, 3> aabb_min{};
  std::array<float, 3> aabb_max{};
  std::array<float, 3> sphere_center{};
  float sphere_radius = 0.0f;
  uint32_t flags = 0;
  uint32_t start_index = 0;
  uint32_t count = 0;
};

struct CrowdSpectator {
  std::array<float, 3> pos{};
  float yaw_rad = 0.0f;
  uint8_t seated = 0;
  uint8_t variant_id = 0;
  uint8_t tint_alpha = 0;
  uint8_t flags = 0;
  uint32_t reserved = 0;
  uint32_t cluster_index = 0;
};

struct CrowdData {
  uint32_t version = 0;
  std::vector<CrowdCluster> clusters;
  std::vector<CrowdSpectator> spectators;
};

bool parse_crowd_file(std::span<const uint8_t> bytes, CrowdData& out, std::string* error = nullptr);

}  // namespace fh1
