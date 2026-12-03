#include "fh1data/hex_pvs.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <limits>
#include <set>
#include <utility>

#include "fh1data/bytes.h"

namespace fh1data {
namespace {

constexpr double kSqrt3 = 1.73205080756887729353;
constexpr uint32_t kMaxReasonableZones = 1u << 20;

bool fail(std::string* error, const std::string& why) {
  if (error) *error = why;
  return false;
}

bool read_file_bytes(const std::filesystem::path& path, std::vector<uint8_t>& out, std::string* error) {
  std::ifstream in(path, std::ios::binary | std::ios::ate);
  if (!in) return fail(error, "failed to open file: " + path.string());
  const std::streamoff size = in.tellg();
  if (size < 0) return fail(error, "failed to determine file size: " + path.string());
  out.resize(static_cast<size_t>(size));
  in.seekg(0, std::ios::beg);
  if (size > 0 && !in.read(reinterpret_cast<char*>(out.data()), size)) {
    return fail(error, "failed to read file: " + path.string());
  }
  return true;
}

std::string strip_nul(const uint8_t* p, size_t n) {
  size_t end = 0;
  while (end < n && p[end] != 0) ++end;
  return std::string(reinterpret_cast<const char*>(p), end);
}

}  // namespace

// --- Xbox 360 D3D FLOAT16 & PVSZ distance resolution -------------------------

float d3d_float16_to_float(uint16_t bits) {
  // Xbox 360 D3D FLOAT16: zero/subnormal exponent flushes to 0.0; exponent 31
  // is normal finite (no Inf/NaN), so 0x7FFF decodes to +131,008.0f.
  if ((bits & 0x7C00u) == 0u) return 0.0f;
  const uint32_t sign = static_cast<uint32_t>(bits >> 15) << 31;
  const uint32_t exp = (static_cast<uint32_t>((bits >> 10) & 0x1Fu) + 112u) << 23;
  const uint32_t mant = static_cast<uint32_t>(bits & 0x03FFu) << 13;
  const uint32_t f32_bits = sign | exp | mant;
  float out = 0.0f;
  std::memcpy(&out, &f32_bits, sizeof out);
  return out;
}

std::array<float, 3> resolve_pvsz_distances(float d0, float d1, float d2) {
  if (d0 < 0.0f) {
    if (d1 >= 0.0f) {
      d0 = std::min(20.0f, d1);
    } else if (d2 >= 0.0f) {
      d0 = std::min(20.0f, d2);
    } else {
      d0 = 20.0f;
    }
  }
  if (d1 < 0.0f) {
    d1 = std::max(40.0f, d0);
  }
  if (d2 < 0.0f) {
    d2 = std::max(60.0f, d1);
  }
  return {d0, d1, d2};
}

std::array<float, 3> resolve_pvsz_distances(const std::array<uint16_t, 3>& raw_half_distances) {
  return resolve_pvsz_distances(d3d_float16_to_float(raw_half_distances[0]),
                                d3d_float16_to_float(raw_half_distances[1]),
                                d3d_float16_to_float(raw_half_distances[2]));
}

// --- HexGrid ("HEXY" v101) ---------------------------------------------------

bool HexGrid::parse(std::span<const uint8_t> data, HexGrid& out, std::string* error) {
  out = HexGrid{};
  if (data.size() < 32) return fail(error, "hex grid shorter than 32-byte header");
  if (std::memcmp(data.data(), "HEXY", 4) != 0) return fail(error, "hex grid missing HEXY magic");

  try {
    fh1::BeReader r(data, 4);
    out.version = r.u32();
    out.hex_radius = r.f32();
    out.origin_x = r.f32();
    out.origin_z = r.f32();
    out.num_zones = r.u32();
    out.grid_cols = r.u32();
    out.grid_rows = r.u32();

    if (!std::isfinite(out.hex_radius) || out.hex_radius <= 0.0f) {
      return fail(error, "hex grid has non-positive or non-finite radius");
    }
    if (!std::isfinite(out.origin_x) || !std::isfinite(out.origin_z)) {
      return fail(error, "hex grid has non-finite origin");
    }
    if (out.grid_cols == 0 || out.grid_rows == 0) {
      return fail(error, "hex grid has zero dimensions");
    }
    if (out.num_zones > kMaxReasonableZones) {
      return fail(error, "hex grid zone count out of range");
    }

    const uint64_t cell_count = static_cast<uint64_t>(out.grid_cols) * static_cast<uint64_t>(out.grid_rows);
    if (cell_count > r.remaining() / 4u) {
      return fail(error, "hex grid cell table runs past end of file");
    }
    out.grid.resize(static_cast<size_t>(cell_count));
    for (int32_t& cell : out.grid) {
      cell = r.i32();
      if (cell < -1 || (cell >= 0 && static_cast<uint32_t>(cell) >= out.num_zones)) {
        return fail(error, "hex grid cell contains out-of-range zone ID " + std::to_string(cell));
      }
    }

    if (static_cast<uint64_t>(out.num_zones) > r.remaining() / 8u) {
      return fail(error, "hex grid zone_coords table runs past end of file");
    }
    out.zone_coords.resize(out.num_zones);
    for (HexCoord& coord : out.zone_coords) {
      coord.col = r.i32();
      coord.row = r.i32();
    }

    out.edge_masks.assign(out.num_zones, static_cast<uint8_t>(kDefaultEdgeMask));
    if (out.version >= 101 && r.remaining() > 0) {
      if (r.remaining() < out.num_zones) {
        return fail(error, "hex grid edge_masks table truncated");
      }
      const auto masks = r.raw(out.num_zones);
      std::memcpy(out.edge_masks.data(), masks.data(), out.num_zones);
    }
  } catch (const fh1::FormatError& e) {
    out = HexGrid{};
    return fail(error, e.what());
  }
  return true;
}

bool HexGrid::load_file(const std::filesystem::path& path, HexGrid& out, std::string* error) {
  std::vector<uint8_t> bytes;
  if (!read_file_bytes(path, bytes, error)) return false;
  return parse(bytes, out, error);
}

bool HexGrid::in_bounds(int32_t col, int32_t row) const {
  return col >= 0 && row >= 0 && static_cast<uint32_t>(col) < grid_cols && static_cast<uint32_t>(row) < grid_rows;
}

int32_t HexGrid::zone_at_cell(int32_t col, int32_t row) const {
  if (!in_bounds(col, row)) return -1;
  return grid[static_cast<size_t>(row) * static_cast<size_t>(grid_cols) + static_cast<size_t>(col)];
}

HexCoord HexGrid::world_to_hex(double x, double z) const {
  const double R = static_cast<double>(hex_radius);
  const double half_r = 0.5 * R;
  const double step_x = 1.5 * R;
  const double H = kSqrt3 * R;
  const double half_h = 0.5 * H;

  const double dx = x - static_cast<double>(origin_x);
  double dz = z - static_cast<double>(origin_z);

  int32_t col = static_cast<int32_t>(std::trunc(dx / step_x)) - (dx < 0.0 ? 1 : 0);
  if ((col & 1) != 0) {
    dz -= half_h;
  }
  int32_t row = static_cast<int32_t>(std::trunc(dz / H)) - (dz < 0.0 ? 1 : 0);

  // Flat-top left-edge beveled triangles.
  const double rx = dx - static_cast<double>(col) * step_x;
  if (rx < half_r) {
    const double tx = rx / half_r;
    const double rz = dz - static_cast<double>(row) * H;
    if (rz < half_h) {
      if ((rz / half_h) < (1.0 - tx)) {
        col -= 1;
        if ((col & 1) != 0) row -= 1;
      }
    } else {
      if (((rz - half_h) / half_h) > tx) {
        col -= 1;
        if ((col & 1) == 0) row += 1;
      }
    }
  }
  return {col, row};
}

std::array<double, 2> HexGrid::hex_center(int32_t col, int32_t row) const {
  const double R = static_cast<double>(hex_radius);
  const double H = kSqrt3 * R;
  const double half_h = 0.5 * H;
  const double cx = static_cast<double>(origin_x) + 1.5 * R * static_cast<double>(col) + R;
  const double cz = static_cast<double>(origin_z) + H * static_cast<double>(row) +
                    (((col & 1) != 0) ? half_h : 0.0) + half_h;
  return {cx, cz};
}

std::array<HexCoord, 6> HexGrid::hex_neighbors(int32_t col, int32_t row) {
  if ((col & 1) == 0) {
    // Even column: (c,r-1), (c-1,r-1), (c-1,r), (c,r+1), (c+1,r), (c+1,r-1)
    return {{
        {col, row - 1},
        {col - 1, row - 1},
        {col - 1, row},
        {col, row + 1},
        {col + 1, row},
        {col + 1, row - 1},
    }};
  }
  // Odd column: (c,r-1), (c-1,r), (c-1,r+1), (c,r+1), (c+1,r+1), (c+1,r)
  return {{
      {col, row - 1},
      {col - 1, row},
      {col - 1, row + 1},
      {col, row + 1},
      {col + 1, row + 1},
      {col + 1, row},
  }};
}

std::vector<int32_t> HexGrid::zone_neighbors(int32_t zone_id, bool respect_edge_mask) const {
  std::vector<int32_t> result;
  if (zone_id < 0 || static_cast<uint32_t>(zone_id) >= num_zones) return result;
  const HexCoord cell = zone_coords[static_cast<size_t>(zone_id)];
  const uint8_t mask = (static_cast<size_t>(zone_id) < edge_masks.size())
                           ? edge_masks[static_cast<size_t>(zone_id)]
                           : static_cast<uint8_t>(kDefaultEdgeMask);
  const auto nbrs = hex_neighbors(cell.col, cell.row);
  result.reserve(6);
  for (size_t dir = 0; dir < 6; ++dir) {
    if (respect_edge_mask && ((mask & (1u << dir)) == 0u)) continue;
    const int32_t zid = zone_at_cell(nbrs[dir].col, nbrs[dir].row);
    if (zid >= 0) result.push_back(zid);
  }
  return result;
}

int32_t HexGrid::lookup_zone(double x, double z, int max_bfs_rings) const {
  if (empty() || !std::isfinite(x) || !std::isfinite(z)) return -1;

  const HexCoord start = world_to_hex(x, z);
  const int32_t direct = zone_at_cell(start.col, start.row);
  if (direct >= 0) return direct;

  if (max_bfs_rings <= 0) return -1;

  std::set<std::pair<int32_t, int32_t>> visited;
  visited.emplace(start.col, start.row);
  std::vector<HexCoord> frontier{start};

  for (int ring = 1; ring <= max_bfs_rings; ++ring) {
    std::vector<HexCoord> next_frontier;
    int32_t best_zone = -1;
    double best_dist_sq = std::numeric_limits<double>::infinity();

    for (const HexCoord& cell : frontier) {
      const auto nbrs = hex_neighbors(cell.col, cell.row);
      for (const HexCoord& nb : nbrs) {
        if (!visited.emplace(nb.col, nb.row).second) continue;
        next_frontier.push_back(nb);
        const int32_t zid = zone_at_cell(nb.col, nb.row);
        if (zid >= 0) {
          const auto center = hex_center(nb.col, nb.row);
          const double dcx = center[0] - x;
          const double dcz = center[1] - z;
          const double dist_sq = dcx * dcx + dcz * dcz;
          if (best_zone < 0 || dist_sq < best_dist_sq || (dist_sq == best_dist_sq && zid < best_zone)) {
            best_zone = zid;
            best_dist_sq = dist_sq;
          }
        }
      }
    }

    if (best_zone >= 0) return best_zone;
    frontier = std::move(next_frontier);
    if (frontier.empty()) break;
  }

  return -1;
}

std::vector<int32_t> HexGrid::active_zone_ring(double x, double z, int max_bfs_rings) const {
  std::vector<int32_t> ring;
  const int32_t primary = lookup_zone(x, z, max_bfs_rings);
  if (primary < 0) return ring;
  ring.reserve(7);
  ring.push_back(primary);
  for (int32_t nb : zone_neighbors(primary, true)) {
    ring.push_back(nb);
  }
  return ring;
}

// --- FilenameMap_00.dat & PVSZLookup_00.dat ----------------------------------

bool FilenameMap::parse(std::span<const uint8_t> data, FilenameMap& out, std::string* error) {
  out = FilenameMap{};
  if (data.empty()) return true;
  if (data.size() < 4) return fail(error, "FilenameMap shorter than 4 bytes");

  const uint32_t first_offset = fh1::load_be32(data.data());
  if (first_offset < 4u || (first_offset % 4u) != 0u || first_offset > data.size()) {
    return fail(error, "FilenameMap invalid first offset " + std::to_string(first_offset));
  }
  const uint32_t count = first_offset / 4u;
  out.names.resize(count);
  for (uint32_t i = 0; i < count; ++i) {
    const uint32_t off = fh1::load_be32(&data[static_cast<size_t>(i) * 4u]);
    if (off < first_offset || off >= data.size()) {
      out = FilenameMap{};
      return fail(error, "FilenameMap offset out of bounds at entry " + std::to_string(i));
    }
    const uint8_t* p = &data[off];
    const size_t max_len = data.size() - off;
    const void* nul = std::memchr(p, '\0', max_len);
    const size_t len = nul ? static_cast<size_t>(static_cast<const uint8_t*>(nul) - p) : max_len;
    out.names[i].assign(reinterpret_cast<const char*>(p), len);
  }
  return true;
}

bool FilenameMap::load_file(const std::filesystem::path& path, FilenameMap& out, std::string* error) {
  std::vector<uint8_t> bytes;
  if (!read_file_bytes(path, bytes, error)) return false;
  return parse(bytes, out, error);
}

std::string_view FilenameMap::at(uint32_t index) const {
  if (index >= names.size()) return {};
  return names[index];
}

bool PvszLookup::parse(std::span<const uint8_t> data, PvszLookup& out, std::string* error) {
  out = PvszLookup{};
  if (data.empty() || (data.size() % 8u) != 0u) {
    return fail(error, "PVSZLookup size " + std::to_string(data.size()) + " is not a positive multiple of 8");
  }
  const size_t count = data.size() / 8u;
  out.entries.resize(count);
  uint32_t max_zone = 0;
  for (size_t i = 0; i < count; ++i) {
    const uint32_t fn_idx = fh1::load_be32(&data[i * 8u]);
    const uint32_t zone_id = fh1::load_be32(&data[i * 8u + 4u]);
    if (zone_id >= kMaxReasonableZones) {
      out = PvszLookup{};
      return fail(error, "PVSZLookup zone_id out of range: " + std::to_string(zone_id));
    }
    out.entries[i] = {fn_idx, zone_id};
    if (zone_id > max_zone) max_zone = zone_id;
  }
  out.zone_to_filename_index.assign(static_cast<size_t>(max_zone) + 1u, kInvalidIndex);
  for (const PvszLookupEntry& e : out.entries) {
    out.zone_to_filename_index[e.zone_id] = e.filename_map_index;
  }
  return true;
}

bool PvszLookup::load_file(const std::filesystem::path& path, PvszLookup& out, std::string* error) {
  std::vector<uint8_t> bytes;
  if (!read_file_bytes(path, bytes, error)) return false;
  return parse(bytes, out, error);
}

uint32_t PvszLookup::filename_index_for_zone(uint32_t zone_id) const {
  if (zone_id >= zone_to_filename_index.size()) return kInvalidIndex;
  return zone_to_filename_index[zone_id];
}

std::string PvszLookup::zone_filename(uint32_t zone_id, const FilenameMap& filenames) const {
  const uint32_t idx = filename_index_for_zone(zone_id);
  if (idx == kInvalidIndex) return {};
  return std::string(filenames.at(idx));
}

bool parse_pvs_zone_speeds(std::span<const uint8_t> data, std::vector<float>& out, std::string* error) {
  out.clear();
  if ((data.size() % 4u) != 0u) {
    return fail(error, "PVSZoneSpeeds size " + std::to_string(data.size()) + " is not a multiple of 4");
  }
  const size_t n = data.size() / 4u;
  out.resize(n);
  for (size_t i = 0; i < n; ++i) {
    out[i] = fh1::load_bef32(&data[i * 4u]);
  }
  return true;
}

// --- Exact 11-section .pvsz parser -------------------------------------------

bool PvszPlacement::shown_on_route(int route) const {
  if (route < 0) return true;
  if (!has_extra || routes.empty()) return true;
  const uint8_t want = static_cast<uint8_t>(route);
  for (uint8_t r : routes) {
    if (r == want) return true;
  }
  return false;
}

namespace {

void read_u16_section(fh1::BeReader& r, std::vector<uint16_t>& out, const char* label) {
  const uint32_t n = r.u32();
  if (n > r.remaining() / 2u) {
    throw fh1::FormatError(std::string("pvsz ") + label + " count exceeds remaining bytes");
  }
  out.resize(n);
  for (uint16_t& v : out) v = r.u16();
}

void read_u32_section(fh1::BeReader& r, std::vector<uint32_t>& out, const char* label) {
  const uint32_t n = r.u32();
  if (n > r.remaining() / 4u) {
    throw fh1::FormatError(std::string("pvsz ") + label + " count exceeds remaining bytes");
  }
  out.resize(n);
  for (uint32_t& v : out) v = r.u32();
}

void read_u8_section(fh1::BeReader& r, std::vector<uint8_t>& out, const char* label) {
  const uint32_t n = r.u32();
  if (n > r.remaining()) {
    throw fh1::FormatError(std::string("pvsz ") + label + " count exceeds remaining bytes");
  }
  const auto span = r.raw(n);
  out.assign(span.begin(), span.end());
}

void read_extref_section(fh1::BeReader& r, std::vector<PvszExternalRef>& out, const char* label) {
  const uint32_t n = r.u32();
  if (n > r.remaining() / 16u) {
    throw fh1::FormatError(std::string("pvsz ") + label + " count exceeds remaining bytes");
  }
  out.resize(n);
  for (PvszExternalRef& ref : out) {
    ref.resource_id = r.u32();
    ref.param = r.u32();
    ref.type = r.u32();
    ref.filename_map_index = r.u32();
  }
}

}  // namespace

bool PvszZone::parse(std::span<const uint8_t> data, PvszZone& out, std::string* error) {
  out = PvszZone{};
  try {
    fh1::BeReader r(data, 0);

    // Section 1: visible object IDs (u32 count + u32 entries).
    read_u32_section(r, out.raw_object_ids, "sec1 object IDs");
    const size_t n1 = out.raw_object_ids.size();

    // Sections 2-5: secondary streaming set.
    read_u16_section(r, out.secondary_model_ids, "sec2 secondary models");
    read_extref_section(r, out.secondary_external_refs, "sec3 secondary external refs");
    read_u32_section(r, out.secondary_texture_ids, "sec4 secondary textures");
    read_u8_section(r, out.secondary_texture_flags, "sec5 secondary texture flags");
    if (out.secondary_texture_flags.size() != out.secondary_texture_ids.size()) {
      throw fh1::FormatError("pvsz sec5 texture flag count mismatches sec4 texture ID count");
    }

    // Sections 6-9: primary streaming set.
    read_u16_section(r, out.primary_model_ids, "sec6 primary models");
    read_u32_section(r, out.primary_texture_ids, "sec7 primary textures");
    read_u8_section(r, out.primary_texture_flags, "sec8 primary texture flags");
    if (out.primary_texture_flags.size() != out.primary_texture_ids.size()) {
      throw fh1::FormatError("pvsz sec8 texture flag count mismatches sec7 texture ID count");
    }
    read_extref_section(r, out.primary_external_refs, "sec9 primary external refs");

    // Section 10: per-object reflection-visibility bools (n10 == n1).
    read_u8_section(r, out.reflection_visible, "sec10 reflection visibility");
    if (out.reflection_visible.size() != n1) {
      throw fh1::FormatError("pvsz sec10 reflection count " + std::to_string(out.reflection_visible.size()) +
                             " mismatches sec1 count " + std::to_string(n1));
    }

    // Section 11: placement records (n11 == n1).
    const uint32_t n11 = r.u32();
    if (n11 != n1) {
      throw fh1::FormatError("pvsz sec11 placement count " + std::to_string(n11) + " mismatches sec1 count " +
                             std::to_string(n1));
    }
    if (n11 > r.remaining() / 53u) {
      throw fh1::FormatError("pvsz sec11 placement records exceed remaining bytes");
    }

    out.placements.resize(n11);
    for (uint32_t i = 0; i < n11; ++i) {
      PvszPlacement& p = out.placements[i];
      for (int k = 0; k < 3; ++k) p.raw_distances[static_cast<size_t>(k)] = r.u16();
      p.distances = resolve_pvsz_distances(p.raw_distances);
      for (int k = 0; k < 3; ++k) p.position[static_cast<size_t>(k)] = r.f32();
      for (int k = 0; k < 9; ++k) {
        p.raw_rotation[static_cast<size_t>(k)] = r.u16();
        p.rotation[static_cast<size_t>(k)] = d3d_float16_to_float(p.raw_rotation[static_cast<size_t>(k)]);
      }
      for (int k = 0; k < 4; ++k) p.instance_param[static_cast<size_t>(k)] = r.f32();
      const uint8_t flag = r.u8();
      if (flag != 0u && flag != 1u) {
        throw fh1::FormatError("pvsz placement " + std::to_string(i) + " has invalid extra flag " +
                               std::to_string(flag));
      }
      p.has_extra = (flag == 1u);
      if (p.has_extra) {
        p.link_id = r.i32();
        const uint8_t route_count = r.u8();
        const auto route_bytes = r.raw(route_count);
        p.routes.assign(route_bytes.begin(), route_bytes.end());
        const auto name_bytes = r.raw(32);
        p.gameplay_id = strip_nul(name_bytes.data(), name_bytes.size());
      }
    }

    if (r.remaining() != 0) {
      throw fh1::FormatError("pvsz has " + std::to_string(r.remaining()) + " unexpected trailing bytes");
    }
  } catch (const fh1::FormatError& e) {
    out = PvszZone{};
    return fail(error, e.what());
  }
  return true;
}

}  // namespace fh1data
