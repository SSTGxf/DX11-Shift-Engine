#include "fh1data/crowd.h"

#include <cmath>
#include <limits>

#include "fh1data/bytes.h"
#include "fh1data/placements.h"

namespace fh1 {
namespace {

constexpr uint32_t kCrowdVersionV2 = 2u;
constexpr size_t kCrowdHeaderBytes = 12u;
constexpr size_t kCrowdClusterBytes = 52u;
constexpr size_t kCrowdSpectatorBytes = 16u;
constexpr uint32_t kMaxClusters = 1u << 20;
constexpr uint32_t kMaxSpectators = 1u << 22;

bool fail(std::string* error, const std::string& msg) {
  if (error) *error = msg;
  return false;
}

float sanitize_half(uint16_t bits) {
  const float v = half_to_float(bits);
  return std::isfinite(v) ? v : 0.0f;
}

}  // namespace

bool parse_crowd_file(std::span<const uint8_t> bytes, CrowdData& out, std::string* error) {
  out = CrowdData{};
  if (bytes.size() < kCrowdHeaderBytes) {
    return fail(error, "crowd file shorter than 12-byte header");
  }

  const uint32_t version = load_be32(&bytes[0]);
  const uint32_t cluster_count = load_be32(&bytes[4]);
  const uint32_t spectator_count = load_be32(&bytes[8]);
  if (version != kCrowdVersionV2) {
    return fail(error, "unsupported crowd version " + std::to_string(version) + " (expected 2)");
  }
  out.version = version;

  // Stub .crowd files are 12 bytes with 0 clusters and 0 spectators.
  if (cluster_count == 0u && spectator_count == 0u) {
    return true;
  }
  if (cluster_count > kMaxClusters || spectator_count > kMaxSpectators) {
    return fail(error, "crowd counts out of range");
  }

  const uint64_t clusters_bytes = uint64_t(cluster_count) * kCrowdClusterBytes;
  const uint64_t spectators_bytes = uint64_t(spectator_count) * kCrowdSpectatorBytes;
  const uint64_t required = uint64_t(kCrowdHeaderBytes) + clusters_bytes + spectators_bytes;
  if (required > bytes.size()) {
    return fail(error, "crowd file truncated: need " + std::to_string(required) + " bytes, have " +
                           std::to_string(bytes.size()));
  }

  out.clusters.resize(cluster_count);
  size_t off = kCrowdHeaderBytes;
  for (uint32_t i = 0; i < cluster_count; ++i) {
    const uint8_t* p = &bytes[off];
    CrowdCluster& c = out.clusters[i];
    c.aabb_min = {load_bef32(p + 0), load_bef32(p + 4), load_bef32(p + 8)};
    c.aabb_max = {load_bef32(p + 12), load_bef32(p + 16), load_bef32(p + 20)};
    c.sphere_center = {load_bef32(p + 24), load_bef32(p + 28), load_bef32(p + 32)};
    c.sphere_radius = load_bef32(p + 36);
    c.flags = load_be32(p + 40);
    c.start_index = load_be32(p + 44);
    c.count = load_be32(p + 48);
    off += kCrowdClusterBytes;
  }

  // Map each spectator index to its owning cluster for sphere_center offset addition.
  constexpr uint32_t kNoOwner = std::numeric_limits<uint32_t>::max();
  std::vector<uint32_t> owner(spectator_count, kNoOwner);
  for (uint32_t ci = 0; ci < cluster_count; ++ci) {
    const CrowdCluster& c = out.clusters[ci];
    if (c.start_index >= spectator_count || c.count == 0u) continue;
    const uint32_t end = static_cast<uint32_t>(
        std::min<uint64_t>(uint64_t(c.start_index) + uint64_t(c.count), uint64_t(spectator_count)));
    for (uint32_t si = c.start_index; si < end; ++si) {
      owner[si] = ci;
    }
  }

  out.spectators.resize(spectator_count);
  for (uint32_t i = 0; i < spectator_count; ++i) {
    const uint8_t* p = &bytes[off];
    CrowdSpectator& s = out.spectators[i];
    s.seated = p[0];
    s.variant_id = p[1];
    s.tint_alpha = p[2];
    s.flags = p[3];
    s.reserved = load_be32(p + 4);
    const float dx = sanitize_half(load_be16(p + 8));
    const float dy = sanitize_half(load_be16(p + 10));
    const float dz = sanitize_half(load_be16(p + 12));
    s.yaw_rad = sanitize_half(load_be16(p + 14));

    if (owner[i] != kNoOwner) {
      s.cluster_index = owner[i];
      const auto& center = out.clusters[owner[i]].sphere_center;
      s.pos = {center[0] + dx, center[1] + dy, center[2] + dz};
    } else {
      s.cluster_index = 0u;
      s.pos = {dx, dy, dz};
    }
    off += kCrowdSpectatorBytes;
  }

  return true;
}

}  // namespace fh1
