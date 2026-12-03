// World PVS spatial hex grid (Colorado_00.hex, magic "HEXY" v101),
// zone lookup tables (PVSZLookup_00.dat, FilenameMap_00.dat, PVSZoneSpeeds.dat),
// and exact 11-section .pvsz zone parser with Xbox 360 D3D FLOAT16 decoding.
//
// Spec: WORLD-GEOMETRY (horizon1-recomp docs/formats/WORLD_GEOMETRY.md,
// "PVS hex-grid lookup, 4-tier LOD, and MIDDIST depth").
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace fh1data {

// --- Xbox 360 D3D FLOAT16 & PVSZ distance resolution -------------------------

// Decodes an Xbox 360 D3D FLOAT16 value (5-bit exponent, 10-bit mantissa,
// subnormals flushed to zero, no Inf/NaN so exponent 31 is finite:
// 0x7FFF = +131,008.0, 0xBC00 = -1.0).
float d3d_float16_to_float(uint16_t bits);

// Resolves negative distance sentinels (-1.0 / 0xBC00) to the [20, 40, 60] m
// defaults:
//   if d0 < 0: d0 = min(20, next_nonneg) if any non-negative follows, else 20
//   if d1 < 0: d1 = max(40, d0)
//   if d2 < 0: d2 = max(60, d1)
std::array<float, 3> resolve_pvsz_distances(float d0, float d1, float d2);
std::array<float, 3> resolve_pvsz_distances(const std::array<uint16_t, 3>& raw_half_distances);

// --- Colorado_00.hex ("HEXY" v101) flat-top odd-q hex grid -------------------

struct HexCoord {
  int32_t col = 0;
  int32_t row = 0;

  bool operator==(const HexCoord& other) const = default;
};

struct HexGrid {
  static constexpr uint32_t kDefaultEdgeMask = 0x3Fu;
  static constexpr int kDefaultBfsRings = 4;

  uint32_t version = 0;       // 101 on disc
  float hex_radius = 100.0f;  // R in metres (100.0 m for Colorado)
  float origin_x = 0.0f;      // game-frame origin X (-6700.0 m)
  float origin_z = 0.0f;      // game-frame +Z origin (-6495.1904296875 m)
  uint32_t num_zones = 0;     // 1,434 for Colorado
  uint32_t grid_cols = 0;     // 91 for Colorado
  uint32_t grid_rows = 0;     // 60 for Colorado

  // Row-major grid[row * grid_cols + col] -> zoneId in [0, num_zones) or -1.
  std::vector<int32_t> grid;
  // Per-zone (col, row) coordinates, length == num_zones.
  std::vector<HexCoord> zone_coords;
  // Per-zone 6-bit neighbor connectivity mask (bits 0..5), length == num_zones.
  std::vector<uint8_t> edge_masks;

  static bool parse(std::span<const uint8_t> data, HexGrid& out, std::string* error = nullptr);
  static bool load_file(const std::filesystem::path& path, HexGrid& out, std::string* error = nullptr);

  bool empty() const { return grid.empty() || num_zones == 0 || grid_cols == 0 || grid_rows == 0; }
  bool in_bounds(int32_t col, int32_t row) const;
  int32_t zone_at_cell(int32_t col, int32_t row) const;

  // Flat-top odd-q hex coordinates for a game-frame (x, z) position (+Z).
  HexCoord world_to_hex(double x, double z) const;

  // Center (cx, cz) in game frame (+Z) for a given hex cell (col, row).
  std::array<double, 2> hex_center(int32_t col, int32_t row) const;

  // Six adjacent hex cells in exact edgeMasks bit order (bits 0..5).
  static std::array<HexCoord, 6> hex_neighbors(int32_t col, int32_t row);

  // Connected valid neighbor zone IDs for `zone_id` (in bit 0..5 order).
  std::vector<int32_t> zone_neighbors(int32_t zone_id, bool respect_edge_mask = true) const;

  // Exact spatial zone lookup for game-frame (x, z): returns direct cell zone
  // when occupied, otherwise runs a BFS up to `max_bfs_rings` (default 4) and
  // picks the valid cell in the first occupied ring minimizing squared
  // Euclidean distance to (x, z), or -1 if none exists.
  int32_t lookup_zone(double x, double z, int max_bfs_rings = kDefaultBfsRings) const;

  // Active zone ring: primary lookup_zone(x, z) followed by its connected
  // neighbors (up to 7 zones). Empty if lookup_zone returns -1.
  std::vector<int32_t> active_zone_ring(double x, double z, int max_bfs_rings = kDefaultBfsRings) const;
};

// --- FilenameMap_00.dat & PVSZLookup_00.dat ----------------------------------

struct FilenameMap {
  std::vector<std::string> names;

  static bool parse(std::span<const uint8_t> data, FilenameMap& out, std::string* error = nullptr);
  static bool load_file(const std::filesystem::path& path, FilenameMap& out, std::string* error = nullptr);

  bool empty() const { return names.empty(); }
  size_t size() const { return names.size(); }
  std::string_view at(uint32_t index) const;
};

struct PvszLookupEntry {
  uint32_t filename_map_index = 0;
  uint32_t zone_id = 0;
};

struct PvszLookup {
  static constexpr uint32_t kInvalidIndex = 0xFFFFFFFFu;

  std::vector<PvszLookupEntry> entries;
  // Indexed by zone_id; kInvalidIndex when absent.
  std::vector<uint32_t> zone_to_filename_index;

  static bool parse(std::span<const uint8_t> data, PvszLookup& out, std::string* error = nullptr);
  static bool load_file(const std::filesystem::path& path, PvszLookup& out, std::string* error = nullptr);

  bool empty() const { return entries.empty(); }
  size_t size() const { return entries.size(); }
  uint32_t filename_index_for_zone(uint32_t zone_id) const;
  std::string zone_filename(uint32_t zone_id, const FilenameMap& filenames) const;
};

// Parses PVSZoneSpeeds.dat (N big-endian f32 per-zone streaming speed budgets).
bool parse_pvs_zone_speeds(std::span<const uint8_t> data, std::vector<float>& out, std::string* error = nullptr);

// --- Exact 11-section __R00ZNNNNN.pvsz zone parser ---------------------------

struct PvszExternalRef {
  uint32_t resource_id = 0;
  uint32_t param = 0;
  uint32_t type = 0;                // e.g. 2 = .pgeo, 9/0 = .fiz / external resource
  uint32_t filename_map_index = 0;  // index into FilenameMap_00.dat
};

struct PvszPlacement {
  std::array<uint16_t, 3> raw_distances{};  // +0..+5: Xbox 360 D3D FLOAT16
  std::array<float, 3> distances{};         // resolved [d0, d1, d2] in metres
  std::array<float, 3> position{};          // +6..+17: game-frame position ((0,0,0) for world-space)
  std::array<uint16_t, 9> raw_rotation{};   // +18..+35: 3x3 column-major Xbox 360 FLOAT16
  std::array<float, 9> rotation{};          // decoded h0..h8 in file order
  std::array<float, 4> instance_param{};    // +36..+51: per-instance float4
  bool has_extra = false;                   // +52: flag byte
  int32_t link_id = -1;                     // extra: i32 link / physics type
  std::vector<uint8_t> routes;              // extra: u8 routeCount + route bytes (0 = free roam)
  std::string gameplay_id;                  // extra: 32-byte NUL-stripped GameplayID

  bool is_world_space() const {
    return position[0] == 0.0f && position[1] == 0.0f && position[2] == 0.0f;
  }

  // Route visibility rule (WORLD-GEOMETRY Q4): shown when route < 0, when no
  // route list is attached (has_extra == false or routes.empty()), or when
  // `route` appears in `routes`.
  bool shown_on_route(int route) const;
};

struct PvszZone {
  // Section 1: visible object IDs (bits 0..30 = .pvs object index, bit 31 = visibility flag).
  std::vector<uint32_t> raw_object_ids;

  // Sections 2-5: secondary streaming set.
  std::vector<uint16_t> secondary_model_ids;
  std::vector<PvszExternalRef> secondary_external_refs;
  std::vector<uint32_t> secondary_texture_ids;
  std::vector<uint8_t> secondary_texture_flags;

  // Sections 6-9: primary streaming set.
  std::vector<uint16_t> primary_model_ids;
  std::vector<uint32_t> primary_texture_ids;
  std::vector<uint8_t> primary_texture_flags;
  std::vector<PvszExternalRef> primary_external_refs;

  // Section 10: per-object reflection-visibility bools (size == raw_object_ids.size()).
  std::vector<uint8_t> reflection_visible;

  // Section 11: per-object placement records (size == raw_object_ids.size()).
  std::vector<PvszPlacement> placements;

  static uint32_t object_id(uint32_t raw_id) { return raw_id & 0x7FFFFFFFu; }
  static bool object_flag_bit31(uint32_t raw_id) { return (raw_id & 0x80000000u) != 0u; }

  static bool parse(std::span<const uint8_t> data, PvszZone& out, std::string* error = nullptr);
};

}  // namespace fh1data
