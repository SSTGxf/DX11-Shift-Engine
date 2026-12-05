// The world over the player's own files (no game data in the repository):
// Colorado streamed around the free-roam spot of WORLD_GEOMETRY's frame
// dump, the render-road spawn search (the test driver's recovery), then
// the collision ground (COLLISION.md) at the measured spawn and a minute of
// the test driver on it. Skipped (exit 77) unless SHIFT_GAME_ROOT names the
// disc. Synthetic car: no bake needed.
// Spec: WORLD-GEOMETRY (selection by header box, props through the object
// table, the file frame), COLLISION.md (tiles, surfaces, spawn),
// REIMPLEMENTATION_PLAN M3. The render surfaces, LOD choice and the test
// driver are ours.
#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <set>
#include <string>
#include <thread>
#include <vector>

#include "drive/mesh_ground.h"
#include "drive/vehicle.h"
#include "fh1data/archive.h"
#include "fh1data/hex_pvs.h"
#include "fh1data/rmb.h"
#include "world/road_follow.h"
#include "world/stream.h"
#include "world/world.h"
#include "world/world_pvs.h"

namespace world {
std::unique_ptr<drive::Ground> make_fallback_ground_for_test(const drive::MeshGround* primary,
                                                             std::unique_ptr<drive::MeshGround> fallback);
}  // namespace world

namespace {

int failures = 0;
#define CHECK(cond)                                                \
  do {                                                             \
    if (!(cond)) {                                                 \
      std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);  \
      ++failures;                                                  \
    }                                                              \
  } while (0)

drive::CarParams test_car() {
  drive::CarParams p;
  const double r = 0.31;
  p.wheel_centres = {drive::Vec3{-0.72, r, 1.15}, drive::Vec3{0.72, r, 1.15}, drive::Vec3{-0.72, r, -1.15},
                     drive::Vec3{0.72, r, -1.15}};
  p.tyre_radius = {r, r, r, r};
  p.centre_of_mass = {0, 0.5, 0.05};
  p.size = {1.64, 1.3, 3.9};
  return p;
}

void test_pvs_obb_and_lod_selector() {
  // 1. OBB closest-point distance in file frame (-Z) and game frame (+Z).
  fh1::PvsModelObb raw_obb{};
  // Axes: identity; center at file (10, 0, -20) => game (10, 0, +20); half-extents (2, 3, 4).
  raw_obb.values = {1, 0, 0, 0, 1, 0, 0, 0, 1, 10, 0, -20, 2, 3, 4};
  const world::PvsObb obb = world::PvsObb::from_model_obb(raw_obb);

  // Inside OBB -> distance 0.
  CHECK(obb.closest_distance_sq_game({11.5, 2.0, 23.0}) == 0.0);
  // 5 m past +X face -> dist_sq = 25.
  CHECK(std::fabs(obb.closest_distance_sq_game({17.0, 0.0, 20.0}) - 25.0) < 1e-9);
  // Corner outside (+3 along X, +4 along Z) -> dist_sq = 9 + 16 = 25.
  CHECK(std::fabs(obb.closest_distance_sq_game({15.0, 0.0, 28.0}) - 25.0) < 1e-9);

  // Rotated OBB (45 deg in X-Z plane) around origin: half-extents (10, 2, 2).
  const float s = 0.70710678f;
  fh1::PvsModelObb rot_raw{};
  rot_raw.values = {s, 0, -s, 0, 1, 0, s, 0, s, 0, 0, 0, 10, 2, 2};
  const world::PvsObb rot_obb = world::PvsObb::from_model_obb(rot_raw);
  // Point along axis 0 at distance 13 m in file frame: excess = 3 m -> dist_sq = 9.
  CHECK(std::fabs(rot_obb.closest_distance_sq_file({13.0 * s, 0.0, -13.0 * s}) - 9.0) < 1e-5);

  // Local-space placement transform: OBB at origin (extents 1, 1, 1) placed at game (100, 0, 50).
  fh1::PvsModelObb local_raw{};
  local_raw.values = {1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 1, 1};
  fh1data::PvszPlacement lp;
  lp.position = {100.0f, 0.0f, 50.0f};
  lp.rotation = {1, 0, 0, 0, 1, 0, 0, 0, -1};  // identity in file frame
  const world::PvsObb placed = world::PvsObb::from_model_obb(local_raw).transformed_by_placement(lp);
  CHECK(placed.closest_distance_sq_game({100.5, 0.0, 50.0}) == 0.0);
  CHECK(std::fabs(placed.closest_distance_sq_game({105.0, 0.0, 50.0}) - 16.0) < 1e-6);

  // 2. Exact 4-tier LOD selector: [d0=20, d1=40, d2=60].
  const std::array<float, 3> dists{20.0f, 40.0f, 60.0f};
  using namespace world::pvs_flags;

  // Tier 0 (dist = 10 < 20): LOD0 only.
  CHECK(world::PvsEvaluator::evaluate_lod_tiers(kLod0, 100.0, dists));
  CHECK(!world::PvsEvaluator::evaluate_lod_tiers(kLod1, 100.0, dists));
  CHECK(!world::PvsEvaluator::evaluate_lod_tiers(kLod2, 100.0, dists));

  // Tier 1 (20 <= dist = 30 < 40): LOD1 only.
  CHECK(!world::PvsEvaluator::evaluate_lod_tiers(kLod0, 900.0, dists));
  CHECK(world::PvsEvaluator::evaluate_lod_tiers(kLod1, 900.0, dists));
  CHECK(!world::PvsEvaluator::evaluate_lod_tiers(kLod2, 900.0, dists));

  // Tier 2 (40 <= dist = 50 < 60): LOD2 only (regardless of bit 14).
  CHECK(!world::PvsEvaluator::evaluate_lod_tiers(kLod0, 2500.0, dists));
  CHECK(!world::PvsEvaluator::evaluate_lod_tiers(kLod1, 2500.0, dists));
  CHECK(world::PvsEvaluator::evaluate_lod_tiers(kLod2, 2500.0, dists));
  CHECK(world::PvsEvaluator::evaluate_lod_tiers(kLod2 | kCullPastD2, 2500.0, dists));

  // Tier 3 (dist = 100 >= 60): LOD2 stays visible when bit 14 clear, culled when bit 14 set!
  CHECK(world::PvsEvaluator::evaluate_lod_tiers(kLod2, 10000.0, dists));
  CHECK(!world::PvsEvaluator::evaluate_lod_tiers(kLod2 | kCullPastD2, 10000.0, dists));
  CHECK(!world::PvsEvaluator::evaluate_lod_tiers(kLodMask | kCullPastD2, 10000.0, dists));
  CHECK(world::PvsEvaluator::evaluate_lod_tiers(kLodMask, 10000.0, dists));

  // UberLOD: 0x7FFF x 3 = [131008, 131008, 131008] + kLod0 -> visible at 5,000 m.
  const auto uber_dists = fh1data::resolve_pvsz_distances({0x7FFFu, 0x7FFFu, 0x7FFFu});
  CHECK(world::PvsEvaluator::evaluate_lod_tiers(kLod0, 5000.0 * 5000.0, uber_dists));

  // Bypass bit (bit 31) and zero-LOD-mask always draw in main view.
  CHECK(world::PvsEvaluator::evaluate_lod_tiers(kBypassLod | kLod0 | kCullPastD2, 1e10, dists));
  CHECK(world::PvsEvaluator::evaluate_lod_tiers(0u, 1e10, dists));

  // View-mask flags: bit 23 (shadow-only) and bit 24 (cubemap-only).
  CHECK(!world::PvsEvaluator::evaluate_lod_tiers(kShadowOnly | kLod0, 0.0, dists, world::PvsViewKind::kMain));
  CHECK(!world::PvsEvaluator::evaluate_lod_tiers(kShadowOnly | kLod0, 0.0, dists, world::PvsViewKind::kCubemap));
  CHECK(!world::PvsEvaluator::evaluate_lod_tiers(kShadowOnly | kLod0, 0.0, dists, world::PvsViewKind::kReflection));
  CHECK(world::PvsEvaluator::evaluate_lod_tiers(kShadowOnly | kLod0, 0.0, dists, world::PvsViewKind::kShadow));

  CHECK(!world::PvsEvaluator::evaluate_lod_tiers(kCubemapOnly | kLod2, 2500.0, dists, world::PvsViewKind::kMain));
  CHECK(!world::PvsEvaluator::evaluate_lod_tiers(kCubemapOnly | kLod2, 2500.0, dists, world::PvsViewKind::kReflection));
  CHECK(!world::PvsEvaluator::evaluate_lod_tiers(kCubemapOnly | kLod2, 2500.0, dists, world::PvsViewKind::kShadow));
  CHECK(world::PvsEvaluator::evaluate_lod_tiers(kCubemapOnly | kLod2, 2500.0, dists, world::PvsViewKind::kCubemap));

  // Cubemap/reflection views clamp dist_sq = max(dist_sq, d1^2): a near LOD0-only object
  // (dist = 5 m < d0 = 20 m) is clamped to d1 (40 m) and therefore selects LOD2, not LOD0.
  CHECK(!world::PvsEvaluator::evaluate_lod_tiers(kLod0, 25.0, dists, world::PvsViewKind::kCubemap));
  CHECK(world::PvsEvaluator::evaluate_lod_tiers(kLod2, 25.0, dists, world::PvsViewKind::kCubemap));
  CHECK(!world::PvsEvaluator::evaluate_lod_tiers(kLod0, 25.0, dists, world::PvsViewKind::kReflection));
  CHECK(world::PvsEvaluator::evaluate_lod_tiers(kLod2, 25.0, dists, world::PvsViewKind::kReflection));
}

void test_pvs_finley_dam_synthetic() {
  using namespace world::pvs_flags;
  auto make_obj = [](uint16_t member, uint32_t flags) {
    fh1::PvsObject o;
    o.member = member;
    o.field_4 = uint16_t(flags >> 16);
    o.field_6 = uint16_t(flags & 0xFFFFu);
    return o;
  };
  auto make_obb = [](float cx, float cy, float cz_file, float ex, float ey, float ez) {
    fh1::PvsModelObb b;
    b.values = {1, 0, 0, 0, 1, 0, 0, 0, 1, cx, cy, cz_file, ex, ey, ez};
    return b;
  };

  // Synthetic PvsObjectTable modeling Finley Dam (game 6719.6, 172.7, -390.5 -> file +390.5):
  //   obj 0 (member 1): MainDam near geometry (LOD0, cull past d2)
  //   obj 1 (member 2): Shadow_Terrain (bit 23 = shadow-only)
  //   obj 2 (member 3): TERR_CUBE (bit 24 = cubemap-only)
  //   obj 3 (member 4): Distant UberLOD_04A (4 km north, 0x7FFF x 3 + LOD0)
  //   obj 4 (member 5): Overlapping UberLOD23 patch (NOT listed in Zone 1424!)
  //   obj 5 (member 6): Overlapping MIDDIST patch (NOT listed in Zone 1424!)
  //   obj 6 (member 7): Race-only local prop (route 134, hidden in free roam)
  fh1::PvsObjectTable table;
  table.objects = {
      make_obj(1, kLod0 | kCullPastD2),
      make_obj(2, kShadowOnly | kLodMask),
      make_obj(3, kCubemapOnly | kLodMask),
      make_obj(4, kLod0),
      make_obj(5, kLod0),
      make_obj(6, kLod0),
      make_obj(7, kLod0 | kCullPastD2),
  };
  table.model_obbs = {
      make_obb(6720.0f, 173.0f, 390.0f, 80.0f, 40.0f, 80.0f),    // member 1: MainDam
      make_obb(6720.0f, 173.0f, 390.0f, 500.0f, 100.0f, 500.0f), // member 2: Shadow_Terrain
      make_obb(6720.0f, 173.0f, 390.0f, 500.0f, 100.0f, 500.0f), // member 3: TERR_CUBE
      make_obb(6720.0f, 400.0f, -3600.0f, 400.0f, 200.0f, 400.0f), // member 4: distant UberLOD_04A
      make_obb(6720.0f, 173.0f, 390.0f, 500.0f, 100.0f, 500.0f), // member 5: overlapping UberLOD23
      make_obb(6720.0f, 173.0f, 390.0f, 500.0f, 100.0f, 500.0f), // member 6: overlapping MIDDIST
      make_obb(0.0f, 0.0f, 0.0f, 2.0f, 2.0f, 2.0f),              // member 7: race barrier prop
  };

  auto ws_place = [](std::array<float, 3> dists) {
    fh1data::PvszPlacement p;
    p.distances = dists;
    p.position = {0.0f, 0.0f, 0.0f};
    p.rotation = {1, 0, 0, 0, 1, 0, 0, 0, -1};
    return p;
  };
  fh1data::PvszPlacement race_prop;
  race_prop.distances = {100.0f, 250.0f, 500.0f};
  race_prop.position = {6725.0f, 173.0f, -390.0f};
  race_prop.rotation = {1, 0, 0, 0, 1, 0, 0, 0, -1};
  race_prop.has_extra = true;
  race_prop.routes = {134u};

  // Zone 1424 lists MainDam (0), Shadow_Terrain (1), TERR_CUBE (2), distant UberLOD_04A (3),
  // and the race-only prop (6), while omitting overlapping UberLOD23 (4) and MIDDIST (5).
  fh1data::PvszZone zone1424;
  zone1424.raw_object_ids = {0u, 1u, 2u, 3u, 6u};
  zone1424.reflection_visible = {1u, 0u, 0u, 1u, 0u};
  zone1424.placements = {
      ws_place({200.0f, 400.0f, 800.0f}),
      ws_place({200.0f, 400.0f, 800.0f}),
      ws_place({200.0f, 400.0f, 800.0f}),
      ws_place({131008.0f, 131008.0f, 131008.0f}),
      race_prop,
  };

  const std::array<double, 3> dam_cam{6719.6, 172.7, -390.5};
  const auto res = world::PvsEvaluator::filter_visible_models(zone1424, table, dam_cam, {}, 1424);
  CHECK(res.active_zone_id == 1424);
  CHECK(res.contains_world_model(1));   // MainDam kept
  CHECK(res.contains_world_model(4));   // distant UberLOD_04A kept
  CHECK(!res.contains_world_model(2));  // Shadow_Terrain (bit 23) excluded
  CHECK(!res.contains_world_model(3));  // TERR_CUBE (bit 24) excluded
  CHECK(!res.contains_world_model(5));  // overlapping UberLOD23 absent from zone
  CHECK(!res.contains_world_model(6));  // MIDDIST absent from zone
  CHECK(!res.contains_local_model(7));  // race-only prop excluded in free roam (route 0)
  CHECK(res.culled_view_flags == 2u);
  CHECK(res.culled_route == 1u);

  // Route 134 includes the race barrier prop.
  world::PvsFilterOptions race_opt;
  race_opt.route = 134;
  const auto race_res = world::PvsEvaluator::filter_visible_models(zone1424, table, dam_cam, race_opt, 1424);
  CHECK(race_res.contains_local_model(7));
}

void test_rally_terrcube_and_pvs_non_main() {
  // Rally names cubemap stand-ins TERRCUBE_* (no underscore) and shadow meshes
  // shadow_caster / shadow_lod; all must be skipped and excluded from far_level.
  CHECK(world::skipped_object("TERRCUBE_Zone3_Area02_27"));
  CHECK(world::skipped_object("TERR_CUBE_Area_01"));
  CHECK(world::skipped_object("Rally_Shadow_Caster_01"));
  CHECK(world::skipped_object("Track01_Shadow_LOD_02"));
  CHECK(!world::skipped_object("Redstone_A02_LOD00"));

  CHECK(world::far_level("TERRCUBE_Zone3_Area02_27") == 0);
  CHECK(world::far_level("TERRCUBE_Zone3_Area02_27", {"H_BLND1_SPEC"}) == 0);
  CHECK(world::far_level("Rally_Shadow_Caster_01", {"H_BLND1_SPEC"}) == 0);
  CHECK(world::far_level("Track01_Shadow_LOD_02", {"H_BLND1_SPEC"}) == 0);
  CHECK(world::far_level("TERR_Zone_MIDDIST_01_LOD00") == 1);
  CHECK(world::far_level("UberLOD_01_LOD00") == 2);

  // PVS bit 23 (kShadowOnly) and bit 24 (kCubemapOnly) exclusion via kNonMainMask.
  auto make_pvs_obj = [](uint16_t member, uint32_t flags) {
    fh1::PvsObject o;
    o.member = member;
    o.field_4 = uint16_t(flags >> 16);
    o.field_6 = uint16_t(flags & 0xFFFFu);
    return o;
  };
  const fh1::PvsObject terrcube_obj = make_pvs_obj(101, world::pvs_flags::kCubemapOnly | world::pvs_flags::kLodMask);
  const fh1::PvsObject shadow_obj = make_pvs_obj(102, world::pvs_flags::kShadowOnly | world::pvs_flags::kLodMask);
  const fh1::PvsObject road_obj = make_pvs_obj(103, world::pvs_flags::kLod0 | world::pvs_flags::kCullPastD2);

  CHECK((world::pvs_object_flags(terrcube_obj) & world::pvs_flags::kNonMainMask) != 0u);
  CHECK((world::pvs_object_flags(shadow_obj) & world::pvs_flags::kNonMainMask) != 0u);
  CHECK((world::pvs_object_flags(road_obj) & world::pvs_flags::kNonMainMask) == 0u);
  CHECK(!world::PvsEvaluator::view_allows_flags(world::pvs_object_flags(terrcube_obj), world::PvsViewKind::kMain));
  CHECK(!world::PvsEvaluator::view_allows_flags(world::pvs_object_flags(shadow_obj), world::PvsViewKind::kMain));
  CHECK(world::PvsEvaluator::view_allows_flags(world::pvs_object_flags(road_obj), world::PvsViewKind::kMain));

  // H_ROAD* resolves with is_road != 0 (used to promote Rally dirt roads to Surface::kRoad
  // for GroundCover), while grass cards (0x5007 / GRASS / non-opaque) are flagged non-solid.
  const std::array<uint32_t, 8> slots = {1u, world::kNoTexture, world::kNoTexture, world::kNoTexture,
                                         world::kNoTexture, world::kNoTexture, world::kNoTexture, world::kNoTexture};
  const auto road_mat = world::resolve_effect_material("H_ROAD_DIFF2_NORM1_AO_LM", slots, slots, {});
  CHECK(road_mat.material.is_road != 0u);
  CHECK(road_mat.material.blend == world::Blend::kOpaque);
  CHECK(road_mat.material.is_grass == 0u);

  const auto grass_card = world::resolve_effect_material("H_DIFF_NORM_OPAC", slots, slots, {}, {}, 0x00005007u);
  CHECK(grass_card.material.is_grass != 0u);
  CHECK(grass_card.material.blend != world::Blend::kOpaque);
}

void test_fallback_ground_sphere_contacts() {
  // Primary .fiz road: clean flat floor at y = 0 covering x in [-20, 20], z in [-20, 20].
  std::vector<std::array<float, 3>> primary_tris = {
      {-20.0f, 0.0f, -20.0f}, {-20.0f, 0.0f, 20.0f}, {20.0f, 0.0f, 20.0f},
      {-20.0f, 0.0f, -20.0f}, {20.0f, 0.0f, 20.0f},  {20.0f, 0.0f, -20.0f},
  };
  drive::MeshGround primary(std::move(primary_tris));

  // Fallback visual mesh containing:
  //  1. A vertical blocking triangle sitting right across the open .fiz road at z = 1.0
  //  2. A horizontal floating slab at y = 1.0 over the open .fiz road
  //  3. An off-strip vertical wall at x = 50, z = 1.0 (outside primary .fiz coverage)
  //  4. An off-strip flat dirt floor at y = 0.5 around x = 60, z = 0 (outside primary .fiz)
  std::vector<std::array<float, 3>> fallback_tris = {
      // 1. Vertical blocking wall on the road at z = 1.0
      {-5.0f, 0.0f, 1.0f}, {5.0f, 0.0f, 1.0f}, {5.0f, 4.0f, 1.0f},
      {-5.0f, 0.0f, 1.0f}, {5.0f, 4.0f, 1.0f}, {-5.0f, 4.0f, 1.0f},
      // 2. Floating horizontal slab over the road at y = 1.0
      {-5.0f, 1.0f, -5.0f}, {-5.0f, 1.0f, 5.0f}, {5.0f, 1.0f, 5.0f},
      {-5.0f, 1.0f, -5.0f}, {5.0f, 1.0f, 5.0f},  {5.0f, 1.0f, -5.0f},
      // 3. Off-strip vertical wall at x = 50, z = 1.0
      {45.0f, 0.0f, 1.0f}, {55.0f, 0.0f, 1.0f}, {55.0f, 4.0f, 1.0f},
      {45.0f, 0.0f, 1.0f}, {55.0f, 4.0f, 1.0f}, {45.0f, 4.0f, 1.0f},
      // 4. Off-strip flat dirt floor at y = 0.5 around (60, 0)
      {55.0f, 0.5f, -5.0f}, {55.0f, 0.5f, 5.0f}, {65.0f, 0.5f, 5.0f},
      {55.0f, 0.5f, -5.0f}, {65.0f, 0.5f, 5.0f}, {65.0f, 0.5f, -5.0f},
  };
  auto fallback = std::make_unique<drive::MeshGround>(std::move(fallback_tris));

  // Sanity check: querying fallback directly DOES hit the blocking wall on the road.
  {
    const drive::Vec3 inside{0.0, 0.8, 0.0};
    const drive::SphereQuery q{{0.0, 0.8, 0.8}, 0.5};
    drive::SphereHit raw_hit{};
    fallback->sphere_contacts(inside, &q, 1, &raw_hit);
    CHECK(raw_hit.depth > 0.0);
  }

  auto composite = world::make_fallback_ground_for_test(&primary, std::move(fallback));

  // On open .fiz road: primary has clean ground underneath inside -> ZERO sphere hits
  // even though fallback has both a vertical wall and a raised slab intersecting the sphere.
  {
    const drive::Vec3 inside{0.0, 0.8, 0.0};
    const drive::SphereQuery q{{0.0, 0.8, 0.8}, 0.5};
    drive::SphereHit hit{};
    composite->sphere_contacts(inside, &q, 1, &hit);
    CHECK(hit.depth == 0.0);
  }

  // Off-strip (no primary .fiz ground under x = 50): vertical fallback wall (normal.y < 0.5)
  // must STILL return zero hits so visual scenery never acts as an invisible wall.
  {
    const drive::Vec3 inside{50.0, 0.8, 0.0};
    const drive::SphereQuery q{{50.0, 0.8, 0.8}, 0.5};
    drive::SphereHit hit{};
    composite->sphere_contacts(inside, &q, 1, &hit);
    CHECK(hit.depth == 0.0);
  }

  // Off-strip (no primary .fiz ground under x = 60): floor-like fallback surface
  // (normal.y >= 0.5) IS accepted so off-strip yards still support the car.
  {
    const drive::Vec3 inside{60.0, 1.0, 0.0};
    const drive::SphereQuery q{{60.0, 0.8, 0.0}, 0.5};
    drive::SphereHit hit{};
    composite->sphere_contacts(inside, &q, 1, &hit);
    CHECK(hit.depth > 0.0);
    CHECK(hit.normal.y >= 0.5);
  }
}

}  // namespace

int main() {
  test_pvs_obb_and_lod_selector();
  test_pvs_finley_dam_synthetic();
  test_rally_terrcube_and_pvs_non_main();
  test_fallback_ground_sphere_contacts();
  if (failures) {
    std::printf("%d synthetic world_tests failure(s)\n", failures);
    return 1;
  }

  const char* root = std::getenv("SHIFT_GAME_ROOT");
  if (!root) {
    std::printf("world_tests: synthetic PVS tests passed; SHIFT_GAME_ROOT not set, corpus skipped\n");
    return 77;
  }
  namespace fs = std::filesystem;
  const fs::path colorado = fs::path(root) / "media" / "tracks" / "colorado";
  const fs::path cache = fs::temp_directory_path() / "shift-engine-tests" / "colorado.index";
  world::World w;
  std::string error;
  if (!w.open(colorado, cache, &error)) {
    std::printf("FAIL open: %s\n", error.c_str());
    return 1;
  }
  // WORLD_GEOMETRY: 14,291 render models, every one parses; 11,898
  // world-space by our 200 m rule.
  size_t ok = 0, world_space = 0;
  for (const auto& m : w.models()) {
    ok += m.ok;
    world_space += m.ok && m.world_space;
  }
  std::printf("models %zu, parsed %zu, world-space %zu, prop placements %zu\n", w.models().size(), ok, world_space,
              w.placement_count());
  CHECK(w.models().size() == 14291 && ok == 14291 && world_space == 11898);
  CHECK(w.placement_count() > 0);

  // WORLD-MATERIALS: the texture records by type (4 .bix, 0 CAFF, 1 and 3
  // no file), and a gather with its render data around the dumped camera:
  // every slot-0 texture decodes and every vertex layout is known.
  {
    size_t types[5] = {};
    for (const auto& t : w.textures())
      if (t.type < 5) ++types[t.type];
    std::printf("texture records %zu: %zu .bix, %zu CAFF, %zu type 1, %zu type 3\n", w.textures().size(), types[4],
                types[0], types[1], types[3]);
    CHECK(w.textures().size() == 19613 && types[4] == 5234 && types[0] == 2965 && types[1] == 11409 && types[3] == 5);
    world::GatherOptions o;
    o.render_data = true;
    world::Mesh mesh;
    world::GatherStats gs;
    CHECK(w.gather(world::kDumpCameraX, world::kDumpCameraZ, o, mesh, &gs, &error));
    CHECK(mesh.material.size() == mesh.triangles() && mesh.uv0.size() == mesh.positions.size() &&
          mesh.normals.size() == mesh.positions.size());
    std::set<uint32_t> textures;
    size_t untextured = 0;
    size_t vertex_blend = 0, splat = 0;
    for (const auto& m : mesh.materials) {
      if (m.albedo != world::kNoTexture) textures.insert(m.albedo);
      else ++untextured;
      // Terrain layers (WORLD-MATERIALS, Terrain shading): Blend_B and
      // Splat decode too.
      if (m.layer_b != world::kNoTexture) textures.insert(m.layer_b);
      if (m.splat != world::kNoTexture) textures.insert(m.splat);
      vertex_blend += m.layers == world::Layers::kVertexBlend && m.layer_b != world::kNoTexture;
      splat += m.layers == world::Layers::kSplat && m.splat != world::kNoTexture;
    }
    std::printf("terrain layers: %zu vertex-blended materials with Blend_B, %zu with a Splat\n", vertex_blend, splat);
    CHECK(vertex_blend > 0 && splat > 0);
    size_t decoded = 0;
    for (uint32_t r : textures) {
      fh1::WorldTexture t;
      std::string e;
      if (w.read_texture(r, t, &e) && t.blocks.levels.size() == t.levels) ++decoded;
      else std::printf("  texture record %u: %s\n", r, e.c_str());
    }
    std::printf("render data: %zu materials (%zu without a slot-0 file), %zu textures, %zu decode; %zu models with "
                "the default UV scale, %zu submeshes without a material\n",
                mesh.materials.size(), untextured, textures.size(), decoded, gs.default_uv_models.size(),
                gs.no_material);
    CHECK(!textures.empty() && decoded == textures.size() && gs.no_material == 0);

    // A bundle-only record (WORLD-MATERIALS, Small textures): the power-line
    // cables' 4203, a 4 x 4 DXT1 of 3 levels, level 0 all (33, 34, 33).
    {
      fh1::WorldTexture cable;
      std::string e;
      const bool ok = w.read_texture(4203, cable, &e);
      if (!ok) std::printf("  record 4203: %s\n", e.c_str());
      CHECK(ok && cable.width == 4 && cable.height == 4 && cable.levels == 3 && cable.blocks.levels.size() == 3);
      if (ok && cable.blocks.levels[0].blocks.size() >= 8) {
        const uint8_t* b = cable.blocks.levels[0].blocks.data();
        // Texel 0 of the first DXT1 block (four-colour mode when c0 > c1).
        const uint16_t c[2] = {uint16_t(b[0] | b[1] << 8), uint16_t(b[2] | b[3] << 8)};
        int rgb[2][3];
        for (int k = 0; k < 2; ++k)
          rgb[k][0] = (c[k] >> 11) * 255 / 31, rgb[k][1] = ((c[k] >> 5) & 63) * 255 / 63, rgb[k][2] = (c[k] & 31) * 255 / 31;
        const int index = b[4] & 3;
        int texel[3];
        for (int i = 0; i < 3; ++i)
          texel[i] = index < 2 ? rgb[index][i]
                     : c[0] > c[1] ? (index == 2 ? (2 * rgb[0][i] + rgb[1][i]) / 3 : (rgb[0][i] + 2 * rgb[1][i]) / 3)
                                   : (index == 2 ? (rgb[0][i] + rgb[1][i]) / 2 : 0);
        const int r = texel[0], g = texel[1], bl = texel[2];
        std::printf("  record 4203 texel 0: %d %d %d\n", r, g, bl);
        CHECK(std::abs(r - 33) <= 4 && std::abs(g - 34) <= 4 && std::abs(bl - 33) <= 4);
      }
    }

    // The far ring (ours): MIDDIST and UberLOD terrain beyond far_inner,
    // never ground or road, its materials marked far.
    world::GatherOptions fo = o;
    fo.far_radius = 3000;
    world::Mesh far_mesh;
    world::GatherStats fs;
    CHECK(w.gather(world::kDumpCameraX, world::kDumpCameraZ, fo, far_mesh, &fs, &error));
    size_t far_tris = 0, far_bad = 0, far_inside = 0;
    for (size_t t = 0; t < far_mesh.triangles(); ++t) {
      if (!far_mesh.materials[far_mesh.material[t]].far) continue;
      ++far_tris;
      far_bad += far_mesh.ground[t] || far_mesh.surface[t] == world::Surface::kRoad;
      bool inside = true;
      for (int k = 0; k < 3; ++k) {
        const auto& p = far_mesh.positions[t * 3 + size_t(k)];
        inside = inside && std::hypot(p[0] - world::kDumpCameraX, p[2] - world::kDumpCameraZ) < fo.far_inner;
      }
      far_inside += inside;
    }
    std::printf("far ring: %zu models, %zu triangles (%zu marked far, %zu within far_inner over near-ground holes), "
                "near triangles %zu as before\n",
                fs.far_models, fs.far_triangles, far_tris, fs.far_fill_triangles, far_mesh.triangles() - far_tris);
    CHECK(fs.far_models > 50 && far_tris == fs.far_triangles && far_tris > 10000);
    CHECK(far_bad == 0 && far_inside <= fs.far_fill_triangles);
    CHECK(far_mesh.triangles() - far_tris == mesh.triangles());

    // Tree sprites (WORLD-MATERIALS, Tree billboards): the file records
    // near the camera stand on the drawn terrain (the spec: all within 1 m,
    // median 0.08 m below) and use the frame's atlases.
    world::GatherOptions to = o;
    to.tree_radius = 600;
    world::Mesh tree_mesh;
    world::GatherStats ts;
    CHECK(w.gather(world::kDumpCameraX, world::kDumpCameraZ, to, tree_mesh, &ts, &error));
    std::vector<std::array<float, 3>> terrain;
    for (size_t t = 0; t < mesh.triangles(); ++t)
      if (mesh.surface[t] != world::Surface::kProp)  // the drawn world-space models
        for (int k = 0; k < 3; ++k) terrain.push_back(mesh.positions[t * 3 + size_t(k)]);
    const drive::MeshGround ground(std::move(terrain));
    std::vector<double> below;
    std::set<uint32_t> atlases;
    size_t sprites = 0;
    for (size_t t = 0; t < tree_mesh.triangles(); ++t) {
      const auto& m = tree_mesh.materials[tree_mesh.material[t]];
      if (m.layers != world::Layers::kBillboard) continue;
      atlases.insert(w.textures()[m.albedo].id);
      if (++sprites % 2 == 0) continue;  // two triangles per sprite
      const auto& b = tree_mesh.positions[t * 3];
      drive::Hit h;
      if (ground.raycast({b[0], b[1] + 40.0, b[2]}, {0, -1, 0}, 80, h)) below.push_back(40.0 - h.distance);  // ground minus base
    }
    std::sort(below.begin(), below.end());
    size_t within = 0;
    for (double d : below) within += std::fabs(d) < 1.0;
    const double median = below.empty() ? 0 : below[below.size() / 2];
    std::string names;
    for (uint32_t id : atlases) names += " " + std::to_string(id);
    std::printf("tree sprites within 600 m: %zu (%zu without an atlas), %zu over the terrain, %zu within 1 m, median "
                "%.2f m below; atlas IDs%s\n",
                ts.trees, ts.trees_untextured, below.size(), within, median, names.c_str());
    CHECK(ts.trees > 3000 && ts.trees_untextured == 0);
    CHECK(!below.empty() && within >= below.size() * 99 / 100 && std::fabs(median) < 0.3);
    CHECK(tree_mesh.triangles() == mesh.triangles() + 2 * ts.trees);
  }

  // The dumped camera, game frame (file frame 1999.0, 145.4, -962.9).
  const double x = world::kDumpCameraX, z = world::kDumpCameraZ;
  world::Streamer render(w, world::GatherOptions{});
  CHECK(render.update(x, z, nullptr, &error));
  const auto& st = render.stats();
  size_t road = 0;
  for (auto s : render.mesh().surface) road += s == world::Surface::kRoad;
  std::printf("gathered %zu world-space models, %zu props, %zu triangles (%zu road, %zu in the stand-in ground)\n",
              st.world_models, st.props, render.mesh().triangles(), road, render.mesh_ground().triangle_count());
  CHECK(st.world_models > 100 && st.props > 100 && road > 1000);

  // Named props hidden by GameplayID (SPEC-FREEROAM-COLLECTIBLES): the
  // first discount sign stands at 1410.35, 128.44, 3126.53 (GameObjs.xml).
  {
    world::GatherOptions o;
    o.hidden = std::make_shared<const std::set<std::string>>(std::set<std::string>{"flyer_001", "flyer_002"});
    world::Streamer near_sign(w, o);
    CHECK(near_sign.update(1410.35, 3126.53, nullptr, &error));
    std::printf("near flyer_001: %zu props, %zu hidden by name\n", near_sign.stats().props,
                near_sign.stats().props_hidden);
    CHECK(near_sign.stats().props_hidden == 1);
    // A barn's door variants and its car are named props too (DoorInfo,
    // TriggerZone object), one placement each.
    o.hidden = std::make_shared<const std::set<std::string>>(
        std::set<std::string>{"bf_bug_eb110bf_92_closed", "bf_bug_eb110bf_92_open", "bf_bug_eb110bf_92_closedc",
                              "bf_bug_eb110bf_92_openc", "barnfind_bug_eb110bf_92"});
    world::Streamer barn(w, o);
    CHECK(barn.update(1418.5, -5366.8, nullptr, &error));
    std::printf("barn find 01: %zu of %zu props hidden by name\n", barn.stats().props_hidden, barn.stats().props);
    CHECK(barn.stats().props_hidden == 5);

    // Regression: Streamer::set_options() across a route change (0 -> 42 -> 0) MUST preserve
    // hidden discount signs (options.hidden + options.hidden_positions) and clear any stale
    // pending_hidden_positions_ so the smashed sign never reappears after a race!
    {
      world::GatherOptions ro;
      ro.route = 0;
      world::Streamer sign_stream(w, ro);
      CHECK(sign_stream.update(1410.35, 3126.53, nullptr, &error));
      CHECK(sign_stream.stats().props_hidden == 0);

      // Simulate smashing flyer_001 during free roam: update hidden + hidden_positions,
      // and leave a stale pending_hidden_positions_ (nullptr) queued before set_options.
      ro.hidden = std::make_shared<const std::set<std::string>>(std::set<std::string>{"flyer_001"});
      auto hpos = std::make_shared<std::vector<world::GatherOptions::HiddenSphere>>();
      hpos->push_back({{1410.35f, 128.44f, 3126.53f}, 3.5f, true});
      ro.hidden_positions = hpos;
      sign_stream.set_hidden_positions(nullptr);  // stale pending clear that set_options must discard

      // Enter race route 42 (free-roam-only discount signs are filtered out by route),
      // then return to free roam route 0 via set_options(): flyer_001 MUST stay hidden!
      ro.route = 42;
      sign_stream.set_options(ro);
      CHECK(sign_stream.update(1410.35, 3126.53, nullptr, &error));
      CHECK(sign_stream.stats().props_off_route > 0);

      ro.route = 0;
      sign_stream.set_options(ro);
      CHECK(sign_stream.update(1410.35, 3126.53, nullptr, &error));
      CHECK(sign_stream.stats().props_hidden >= 1);

      // Verify persistent hidden_positions alone (even without options.hidden) still hides flyer_001.
      ro.hidden = nullptr;
      sign_stream.set_options(ro);
      CHECK(sign_stream.update(1410.35, 3126.53, nullptr, &error));
      CHECK(sign_stream.stats().props_hidden >= 1);

      // Verify a non-persistent hidden sphere with large radius (4.5 m) placed 2.5 m away from
      // flyer_001 does NOT accidentally hide flyer_001, while placing it at flyer_001 (< 0.05 m) DOES.
      auto non_persist_far = std::make_shared<std::vector<world::GatherOptions::HiddenSphere>>();
      non_persist_far->push_back({{1412.85f, 128.44f, 3126.53f}, 4.5f, false});
      ro.hidden_positions = non_persist_far;
      sign_stream.set_options(ro);
      CHECK(sign_stream.update(1410.35, 3126.53, nullptr, &error));
      CHECK(sign_stream.stats().props_hidden == 0);

      auto non_persist_exact = std::make_shared<std::vector<world::GatherOptions::HiddenSphere>>();
      non_persist_exact->push_back({{1410.35f, 128.44f, 3126.53f}, 4.5f, false});
      ro.hidden_positions = non_persist_exact;
      sign_stream.set_options(ro);
      CHECK(sign_stream.update(1410.35, 3126.53, nullptr, &error));
      CHECK(sign_stream.stats().props_hidden >= 1);
    }
  }

  world::Spawn spawn;
  CHECK(world::find_spawn(render.mesh(), x, z, spawn, &world::kDumpCameraHeading));
  std::printf("spawn %.3f %.3f %.3f heading %.4f, %.2f m from the search point\n", spawn.position[0],
              spawn.position[1], spawn.position[2], spawn.heading, spawn.distance);
  CHECK(spawn.distance < 5);
  // The dumped camera stood 1.8 m above the road there (145.4 m).
  CHECK(spawn.position[1] > 140 && spawn.position[1] < 145.4);
  drive::Hit hit;
  CHECK(render.ground().raycast({spawn.position[0], spawn.position[1] + 2, spawn.position[2]}, {0, -1, 0}, 5, hit));
  CHECK(std::fabs(hit.distance - 2) < 0.05 && hit.normal.y > 0.9);

  // The collision ground and the measured spawn on it: Asphalt, 0.48 m
  // under the settled body reference point.
  const fs::path media = fs::path(root) / "media";
  world::Collision collision;
  std::string warning;
  if (!collision.open(colorado, media / "physics.zip", &error, &warning)) {
    std::printf("FAIL collision: %s\n", error.c_str());
    return 1;
  }
  world::Streamer stream(w, world::GatherOptions{}, 200, &collision);
  CHECK(stream.update(world::kSpawnX, world::kSpawnZ, nullptr, &error));
  const char* how = "";
  CHECK(world::choose_spawn(stream, nullptr, nullptr, nullptr, spawn, &how));
  CHECK(stream.ground().raycast({spawn.position[0], spawn.position[1] + 2, spawn.position[2]}, {0, -1, 0}, 5, hit));
  std::printf("collision: %zu tiles, %zu triangles in the ground; spawn %s %.3f %.3f %.3f heading %.4f on %s\n",
              stream.collision_mesh().tiles, stream.mesh_ground().triangle_count(), how, spawn.position[0],
              spawn.position[1], spawn.position[2], spawn.heading, collision.surface_name(hit.surface).c_str());
  CHECK(hit.surface == world::kSurfaceAsphalt);
  CHECK(std::fabs(world::kSpawnY - (spawn.position[1] + 2 - hit.distance) - 0.48) < 0.03);
  CHECK(std::fabs(spawn.heading * 180 / 3.14159265358979 - 126.1) < 0.1);

  // A minute of the test driver: on the ground throughout, moving on.
  drive::Vehicle v(test_car());
  v.reset({spawn.position[0], spawn.position[1], spawn.position[2]}, spawn.heading);
  world::RoadFollower follower;
  follower.rebuild(stream.mesh());
  follower.set_ground(&stream.ground());
  int airborne = 0, longest_airborne = 0, gathers = 0;
  double path = 0;
  drive::Vec3 last = v.position();
  for (int i = 0; i < 120 * 60; ++i) {
    v.step(follower.input(v), stream.ground());
    bool changed = false;
    const drive::Vec3 at = v.position();
    CHECK(stream.update(at.x, at.z, &changed, &error));
    if (changed) {
      follower.rebuild(stream.mesh());
      follower.set_ground(&stream.ground());
      ++gathers;
    }
    bool contact = false;
    for (const auto& wh : v.wheels()) contact = contact || wh.contact;
    airborne = contact ? 0 : airborne + 1;
    longest_airborne = std::max(longest_airborne, airborne);
    path += std::hypot(at.x - last.x, at.z - last.z);
    last = at;
  }
  const drive::Vec3 up = drive::rotate(v.orientation(), {0, 1, 0});
  std::printf("a minute of the test driver: %.0f m driven, %d gathers, longest airborne %.2f s, upright %.2f\n",
              path, gathers, longest_airborne * drive::Vehicle::kStep, up.y);
  CHECK(path > 400);
  CHECK(longest_airborne < 120);
  CHECK(up.y > 0.8);

  // Walls: from the spawn, full throttle and steering right after 2 s puts
  // the car into the concrete barrier at about 50 km/h. It must hit it (a
  // sharp loss of speed) and never cross a wall: no upright collision
  // triangle between its centre at one step and the next (the body's
  // contact points against the collision).
  {
    drive::Vehicle wv(test_car());
    wv.reset({spawn.position[0], spawn.position[1], spawn.position[2]}, spawn.heading);
    double sharpest = 0;  // the largest speed loss over 0.25 s, km/h
    int crossings = 0;
    std::vector<double> kmh;
    for (int i = 0; i < 120 * 8; ++i) {
      drive::Input in;
      in.throttle = i < 240 ? 1.0 : 0.8;
      in.steer = i < 240 ? 0.0 : 0.6;
      const drive::Vec3 before = wv.position();
      wv.step(in, stream.ground());
      const drive::Vec3 now = wv.position();
      const drive::Vec3 from{before.x, before.y + 0.4, before.z};
      const drive::Vec3 d{now.x - before.x, now.y - before.y, now.z - before.z};
      const double len = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
      drive::Hit h;
      if (len > 1e-6 && stream.ground().raycast(from, d * (1 / len), len, h) && std::fabs(h.normal.y) < 0.5)
        ++crossings;
      kmh.push_back(std::fabs(wv.speed()) * 3.6);
      if (kmh.size() > 30) sharpest = std::max(sharpest, kmh[kmh.size() - 31] - kmh.back());
    }
    std::printf("wall: sharpest speed loss %.1f km/h in 0.25 s, %d wall crossings\n", sharpest, crossings);
    CHECK(sharpest > 20);
    CHECK(crossings == 0);
  }

  // A background gather: the car keeps the old ground until the new one is
  // swapped in by an update, then the centre and ground are the new ones.
  {
    world::Streamer bg(w, world::GatherOptions{}, 200, &collision);
    bg.set_async(true);
    CHECK(bg.update(world::kSpawnX, world::kSpawnZ, nullptr, &error));  // the first gather runs in the call
    const double fx = world::kSpawnX + 300, fz = world::kSpawnZ;
    bool changed = false;
    CHECK(bg.update(fx, fz, &changed, &error));
    CHECK(!changed && bg.gathering() && bg.centre_x() == world::kSpawnX);
    const auto t0 = std::chrono::steady_clock::now();
    int polls = 0;
    while (!changed && std::chrono::steady_clock::now() - t0 < std::chrono::seconds(60)) {
      std::this_thread::sleep_for(std::chrono::milliseconds(5));
      CHECK(bg.update(fx, fz, &changed, &error));
      ++polls;
    }
    std::printf("background gather: swapped after %d polls (%.2f s on the worker), centre %.1f %.1f, %zu "
                "triangles in the ground\n",
                polls, bg.last_gather_seconds(), bg.centre_x(), bg.centre_z(), bg.mesh_ground().triangle_count());
    CHECK(changed && bg.centre_x() == fx && bg.gathers() == 2 && !bg.gathering());
    CHECK(bg.mesh_ground().triangle_count() > 1000);

    // With the lead (carview's live drive), the same move centres the gather
    // min(regather * 0.5, 75 m, 0.2 x the 750 m collision radius) further along it.
    world::Streamer led(w, world::GatherOptions{}, 200, &collision);
    led.set_async(true);
    led.set_lead(true);
    CHECK(led.update(world::kSpawnX, world::kSpawnZ, nullptr, &error));
    changed = false;
    CHECK(led.update(fx, fz, &changed, &error));
    const auto t1 = std::chrono::steady_clock::now();
    while (!changed && std::chrono::steady_clock::now() - t1 < std::chrono::seconds(60)) {
      std::this_thread::sleep_for(std::chrono::milliseconds(5));
      CHECK(led.update(fx, fz, &changed, &error));
    }
    std::printf("led background gather: centre %.1f %.1f\n", led.centre_x(), led.centre_z());
    CHECK(changed && std::fabs(led.centre_x() - (fx + 75)) < 1e-6 && std::fabs(led.centre_z() - fz) < 1e-6);
  }

  // Horizon Festival gather: physics-only .fiz PVS entries are classified separately
  // rather than reported as unresolved render props, and reflective festival arches
  // carry their authored environment reflection strength.
  {
    world::GatherOptions fest_opt;
    fest_opt.render_data = true;
    fest_opt.radius = 600.0;
    fest_opt.prop_radius = 600.0;
    fest_opt.prop_near_radius = 120.0;
    fest_opt.route = 0;
    world::Mesh fest_mesh;
    world::GatherStats fest_st;
    CHECK(w.gather(-1027.3, -145.6, fest_opt, fest_mesh, &fest_st, &error));
    size_t refl_arch_mats = 0;
    for (const auto& mm : fest_mesh.materials) {
      if (mm.effect == "H_DIFF_SPEC_REFL_AO_4_LM" && mm.decal_noise_c4[1] < -0.1f) ++refl_arch_mats;
    }
    // Large festival buildings (>= 25 m) are promoted to fade == 0, so no fade == 1/2
    // triangle exceeds the 40 m prop reach threshold.
    float max_fade_lod_reach = 0.0f;
    for (size_t t = 0; t < fest_mesh.triangles(); ++t) {
      const uint8_t f = fest_mesh.materials[fest_mesh.material[t]].fade;
      if ((f != 1 && f != 2) || t >= fest_mesh.instance.size()) continue;
      for (int k = 0; k < 3; ++k) {
        const auto& p = fest_mesh.positions[t * 3 + size_t(k)];
        const auto& inst = fest_mesh.instance[t];
        const float dx = p[0] - inst[0], dy = p[1] - inst[1], dz = p[2] - inst[2];
        max_fade_lod_reach = std::max(max_fade_lod_reach, std::sqrt(dx * dx + dy * dy + dz * dz));
      }
    }
    std::printf("festival gather: %zu props placed, %zu physics-only (.fiz), %zu unresolved, %zu reflective arch materials, "
                "max fade1/2 reach %.1f m\n",
                fest_st.props, fest_st.props_physics_only, fest_st.prop_unresolved, refl_arch_mats, max_fade_lod_reach);
    CHECK(fest_st.props > 3500);
    CHECK(fest_st.props_physics_only == 327);
    CHECK(fest_st.prop_unresolved == 0);
    CHECK(refl_arch_mats > 0);
    CHECK(max_fade_lod_reach <= 40.0f);
  }

  // RE-03 PVS hex-grid lookup, 11-section .pvsz parsing, 4-tier OBB LOD selector,
  // and Finley Dam Zone 1424 MIDDIST/UberLOD exclusion over the player's files.
  {
    const fs::path ribbon = colorado / "Ribbon_00";
    world::PvsEvaluator pvs;
    std::string pvs_err;
    CHECK(pvs.load_hex_grid(ribbon / "Colorado_00.hex", &pvs_err));
    CHECK(pvs.load_lookup(ribbon / "PVSZLookup_00.dat", ribbon / "FilenameMap_00.dat", &pvs_err));

    std::ifstream pvs_in(ribbon / "Colorado_00.pvs", std::ios::binary | std::ios::ate);
    CHECK(static_cast<bool>(pvs_in));
    std::vector<uint8_t> pvs_bytes(static_cast<size_t>(std::max<std::streamoff>(0, pvs_in.tellg())));
    pvs_in.seekg(0, std::ios::beg);
    if (!pvs_bytes.empty()) {
      pvs_in.read(reinterpret_cast<char*>(pvs_bytes.data()), static_cast<std::streamsize>(pvs_bytes.size()));
    }
    fh1::PvsObjectTable obj_table;
    CHECK(fh1::parse_object_table(pvs_bytes, obj_table, &pvs_err));
    pvs.set_object_table(&obj_table);

    auto bin_zip = fh1::Archive::open_shared(colorado / "bin.zip", &pvs_err);
    CHECK(bin_zip != nullptr);

    // RI-0.4 camera -> Zone 1063.
    const int32_t z1063 = pvs.lookup_zone(1999.040, 962.878);
    CHECK(z1063 == 1063);
    const std::string z1063_name = pvs.zone_filename(z1063);
    CHECK(z1063_name == "__R00Z01063.pvsz");
    if (bin_zip && !z1063_name.empty()) {
      const auto rr = bin_zip->read(z1063_name);
      CHECK(rr.ok());
      fh1data::PvszZone zone;
      CHECK(fh1data::PvszZone::parse(rr.data, zone, &pvs_err));
      const auto vis = pvs.filter_visible_models(zone, {1999.040, 145.383, 962.878});
      CHECK(vis.active_zone_id == 1063);
      CHECK(vis.visible_world_models.size() >= 73u);
      CHECK(!vis.visible_local_models.empty());
      CHECK(vis.culled_view_flags > 0u);
    }

    // Finley Dam gorge -> Zone 1424: 0 MIDDIST models and only distant northern-horizon
    // UberLOD_04A/04B (excluding all overlapping UberLOD patches without artificial depth bias).
    const int32_t z1424 = pvs.lookup_zone(6719.6, -390.5);
    CHECK(z1424 == 1424);
    const std::string z1424_name = pvs.zone_filename(z1424);
    CHECK(z1424_name == "__R00Z01424.pvsz");
    if (bin_zip && !z1424_name.empty()) {
      const auto rr = bin_zip->read(z1424_name);
      CHECK(rr.ok());
      fh1data::PvszZone zone;
      CHECK(fh1data::PvszZone::parse(rr.data, zone, &pvs_err));
      const auto vis = pvs.filter_visible_models(zone, {6719.6, 172.7, -390.5});
      CHECK(vis.active_zone_id == 1424);
      size_t middist_count = 0;
      std::vector<std::string> uber_names;
      for (uint16_t mem : vis.visible_world_models) {
        char member_buf[64];
        std::snprintf(member_buf, sizeof member_buf, "coloradoout.%05u.rmb.bin", unsigned(mem));
        const auto mrr = bin_zip->read(member_buf);
        if (!mrr.ok()) continue;
        fh1::RenderModel rm;
        if (!fh1::parse_render_model(mrr.data, rm, &pvs_err) || rm.objects.empty()) continue;
        std::string upper = rm.objects[0].name;
        for (char& c : upper) c = char(std::toupper(static_cast<unsigned char>(c)));
        if (upper.find("MIDDIST") != std::string::npos) ++middist_count;
        if (upper.find("UBERLOD") != std::string::npos) uber_names.push_back(rm.objects[0].name);
      }
      std::printf("finley dam Zone 1424 PVS: %zu world models, %zu MIDDIST, %zu UberLOD\n",
                  vis.visible_world_models.size(), middist_count, uber_names.size());
      CHECK(middist_count == 0u);
      CHECK(uber_names.size() == 2u);
    }
  }

  if (failures) {
    std::printf("%d failure(s)\n", failures);
    return 1;
  }
  std::printf("world_tests: all passed\n");
  return 0;
}
