// Colorado's collision: the `N.fiz` tiles in bin.zip, the `.col` index that
// places them on a lattice, and the surface table the triangles index.
// Spec: COLLISION.md (horizon1-recomp docs/formats, 43346e1d). Everything is
// big-endian and already in the game frame (no z negation).
#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace fh1 {

// One `N.fiz` tile: header, block A (vertices, triangles, a 12 x 12 grid of
// 10 m cells) and block B (`OWBB`, skipped by its size).
struct FizTriangle {
  uint8_t flags = 0;    // not decoded
  uint8_t surface = 0;  // index into the surface list
  // The route word (COLLISION.md, Route groups): 0x8000 collides whatever
  // route is active; bit i (i < 15) while route i of the tile's list is.
  uint16_t word = 0;
  uint32_t edges = 0;             // offset 28, not decoded (0x00FFFFFF on most)
  std::array<uint32_t, 3> v{};    // vertex indices
  std::array<float, 3> normal{};  // unit, (b - a) x (c - a) normalised
};

struct FizTile {
  uint32_t version = 0;
  uint32_t block_a_size = 0, block_b_size = 0, block_b_records = 0;
  uint32_t grid_x = 0, grid_z = 0;
  std::array<float, 4> box{};   // xmin, zmin, xmax, zmax
  std::array<float, 2> cell{};  // cell size x, z
  // The tile's route list (block A +60, as many as the count at +122):
  // track route numbers, bit i of a triangle's word naming entry i.
  std::vector<uint16_t> routes;
  std::vector<std::array<float, 3>> vertices;
  // Per-vertex unit normals decoded from the 4th 32-bit word of each 16-byte
  // `.fiz` vertex (Xbox 360 D3DDECLTYPE_HEND3N, big-endian 11-11-10 signed).
  std::vector<std::array<float, 3>> vertex_normals;
  std::vector<FizTriangle> triangles;
  // Per grid cell (x fastest), the triangle indices listed in it.
  std::vector<std::vector<uint16_t>> grid;
};

// Decodes an Xbox 360 D3DDECLTYPE_HEND3N 32-bit word (11-11-10 signed packed
// normal: X bits [0..10] / 1023, Y bits [11..21] / 1023, Z bits [22..31] / 511).
std::array<float, 3> decode_hend3n(uint32_t packed);

// Parses a tile; false and `error` on a malformed one.
bool parse_fiz(std::span<const uint8_t> data, FizTile& tile, std::string* error);

// `Ribbon_00/Colorado_track_00.col`: the lattice and one record per tile.
struct ColRecord {
  uint32_t stream_offset = 0;
  uint32_t tile = 0;  // N of N.fiz
  uint32_t cell = 0;  // j * width + i
  uint32_t block_size = 0;
};

struct ColIndex {
  uint32_t width = 0, height = 0;  // cells in x (i) and z (j)
  float x0 = 0, z0 = 0;            // lattice origin, game frame
  float cell_size = 100;           // m (COLLISION.md lattice)
  std::vector<ColRecord> records;
};

bool parse_col(std::span<const uint8_t> data, ColIndex& index, std::string* error);

// Parses a ForzaTech 360 monolithic circuit `.col` file (FM3/FM4, ARCH-20):
// reads the `ColIndex` lattice plus all inline collision tiles stored at each
// record's `stream_offset` (stride 32-byte vertices, 32-byte triangles).
bool parse_monolithic_col(std::span<const uint8_t> data, ColIndex& index, std::vector<FizTile>& out_tiles,
                          std::string* error = nullptr);

// `surfaceTypes.xml` (physics.zip): the list order gives the indices; each
// surface's definition its category and FrictionScale. An index with no
// definition gets Asphalt's values (COLLISION.md name quirk) and `defined`
// false.
struct SurfaceType {
  std::string name;
  std::string category;
  float friction_scale = 1;
  // The tyre's columns (SPEC-CAR-PHYSICS, Tyre model: Off-road surfaces).
  float rear_grip = 1;                 // RearGripMultiplier, on the rear wheels
  float off_roadness = 0;              // OffRoadness
  float off_road_peak_sa = 12;         // OffRoadDryPeakSA, degrees
  float handbrake_grip = 1;            // HandbrakeGripMultiplier
  float tcs_speed_scale = 1;           // TCandStabilitySpeedMultiplier
  float max_steering_lock_cap = 1.0f;  // MaxSteeringLockCap (0..1 multiplier on steering lock)
  float steering_rate_mult = 1.0f;     // SteeringRateMultiplier (surface steering speed scale)
  float aero_drag_scale = 1.0f;        // Aerodynamics drag scale (e.g. deep water/mud drag)
  float linear_drag = 0.0f;            // LinearDrag
  float angular_drag = 0.0f;           // AngularDrag
  float friction_torque_scale = 1.0f;  // FrictionTorqueScale / SteerTorque
  // Friction/VelDepFriction (SPEC-CAR-PHYSICS, Surface drag).
  float vel_peak0 = 0, vel_peak = 8;
  float vel_long0 = 0, vel_long = 0.01f;
  float vel_lat0 = 0, vel_lat = 0.03f;
  // Bumpiness (COLLISION.md, Runtime SurfaceType evaluation).
  int bump_noise_type = 0;
  float bump_frequency = 0;
  float bump_clamp_min = -1, bump_clamp_max = 1;
  float bump_scale = 0, bump_offset = 0;
  float bump_rumble = 0;
  // Springiness (COLLISION.md, soft-ground contact).
  bool is_springy = false;
  float spring_k = 0, spring_comp_d = 0, spring_reb_d = 0;
  float spring_norm_y_cutoff = 0.707f, spring_speed_cutoff = 4.0f;
  // Flags (COLLISION.md).
  bool is_penalty_surface = false;
  bool is_hand_of_god = false;
  // Skidmarks, tyre smoke/dust/gravel plumes & sparks (SPEC-VFX-AND-PARTICLES).
  uint8_t skid_r = 0, skid_g = 0, skid_b = 0, skid_a = 0;
  int skid_texture_index = 0;  // 0 = asphalt rubber, 1 = off-road tyre rut
  float skid_min_intensity = 0.0f;
  float smoke_weight = 0.0f;
  float dust_weight = 0.0f;
  float dirt_weight = 0.0f;
  float grass_weight = 0.0f;
  float gravel_weight = 0.0f;
  float leaf_weight = 0.0f;
  float litter_weight = 0.0f;
  bool should_spark = false;
  bool defined = false;
  uint8_t dust_variant = 1;  // 1 = Dust, 2 = Dust2 (TU4 Dirt2), 3 = Dust3 (TU4 Dirt3)
  uint8_t dirt_variant = 1;  // 1 = Dirt, 2 = Dirt2 (TU4 Dirt2), 3 = Dirt3 (TU4 Dirt3)
};

bool parse_surface_types(std::string_view xml, std::vector<SurfaceType>& out, std::string* error);

// Merges/overlays a second `surfaceTypes.xml` (e.g. TU4/Rally surfaces 68..71)
// onto an already-parsed surface list, updating existing entries when defined
// and appending newly listed surfaces.
bool overlay_surface_types(std::string_view xml, std::vector<SurfaceType>& surfaces, std::string* error = nullptr);

}  // namespace fh1
