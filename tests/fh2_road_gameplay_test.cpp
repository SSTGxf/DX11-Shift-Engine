// Synthetic unit tests for FH2 Free-Roam Road Gameplay Systems:
//  1. Shared-core OpenWorldTrafficHost (spawning, stepping, physics promotion & collision, poses, rewind)
//  2. Physical Fh2HeadToHeadDuel (real drive::Vehicle + race::UnifiedSplineAiBrain, player vs rival win)
//  3. Full Retail Fh2SkillChainTracker (all FH2 skills, Extra Life perk, collision break, Skill Song 2x, idle bank)
//  4. Rewind snapshot capture & restore across all 3 systems.
#include <array>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "drive/vehicle.h"
#include "runtime/open_world_traffic_host.h"
#include "titles/fh2/fh2_road_director.h"
#include "traffic/config.h"
#include "traffic/nav.h"
#include "traffic/roads.h"

namespace {

int g_fail = 0;

void check(bool cond, const char* msg) {
  if (!cond) {
    std::fprintf(stderr, "FAIL: %s\n", msg);
    ++g_fail;
  }
}

drive::CarParams make_test_car(double torque_scale = 420.0) {
  drive::CarParams p{};
  const double r = 0.32;
  p.wheel_centres = {drive::Vec3{-0.78, r, 1.30}, drive::Vec3{0.78, r, 1.30}, drive::Vec3{-0.79, r, -1.25},
                     drive::Vec3{0.79, r, -1.25}};
  p.tyre_radius = {r, r, r, r};
  p.centre_of_mass = {0.0, 0.50, 0.05};
  p.size = {1.84, 1.44, 4.40};
  p.mass = 1400.0;
  p.torque_scale = torque_scale;
  return p;
}

struct SyntheticRoadHarness {
  traffic::NavMap nav;
  traffic::Roads roads;
  traffic::TrafficConfig cfg;
  std::vector<freeroam::FestivalRacerSpec> roster;

  SyntheticRoadHarness() {
    nav.keys = {"road_type", "traffic_density"};
    nav.values = {"asphalt", "3"};
    nav.tags = {{0u, 0u}, {1u, 1u}};
    constexpr uint32_t kNodes = 101u;
    nav.nodes.reserve(kNodes);
    nav.way_nodes.reserve(kNodes);
    nav.node_ways.reserve(kNodes);
    for (uint32_t i = 0; i < kNodes; ++i) {
      traffic::NavNode nd{};
      nd.id = i + 1u;
      nd.x = 0.0f;
      nd.y = 0.0f;
      nd.z = -1000.0f + float(i) * 20.0f;
      nd.way_ref_first = i;
      nd.way_ref_count = 1u;
      nav.nodes.push_back(nd);
      nav.way_nodes.push_back(i);
      nav.node_ways.push_back({0u, i});
    }
    traffic::NavWay w{};
    w.node_first = 0u;
    w.node_count = kNodes;
    w.tag_first = 0u;
    w.tag_count = 2u;
    nav.ways.push_back(w);
    roads.build(nav);

    cfg.models = {{1001, 0, false, false}};
    traffic::DensityEntry te{};
    te.id = 3;
    te.min = 2.5;
    te.max = 4.5;
    te.speed_mph = 45.0;
    te.away_chance = 0.5;
    cfg.traffic[3] = te;
    traffic::DensityEntry fe{};
    fe.id = 3;
    fe.min = 1.5;
    fe.max = 3.0;
    fe.speed_mph = 55.0;
    fe.away_chance = 0.5;
    cfg.festival[3] = fe;
    cfg.min_traffic = 6;
    cfg.max_traffic = 12;
    cfg.initial_cars = 4;
    cfg.initial_max_cars = 6;
    cfg.initial_min_distance = 35.0;
    cfg.spawn_in = 220.0;
    cfg.spawn_out = 280.0;
    cfg.min_festival = 2;
    cfg.max_festival = 4;
    cfg.initial_festival_cars = 2;
    cfg.high_lod_distance = 45.0;

    roster = {
        {0, "LAM_Huracan_14", "LUCA ROSSI", "S1", 865, 1422.0},
        {0, "FER_458Italia_09", "CAMILLE LAURENT", "S1", 850, 1485.0},
    };
  }

  void configure_host(carview::OpenWorldTrafficHost& host, const drive::CarParams& car_p) const {
    carview::TrafficModelSlot tslot{};
    tslot.car_id = 1001;
    tslot.scene_asset_idx = 3u;
    tslot.media_name = "FOR_Fiesta_09";
    tslot.params = car_p;
    carview::TrafficModelSlot dslot{};
    dslot.car_id = 0;
    dslot.scene_asset_idx = 4u;
    dslot.media_name = "LAM_Huracan_14";
    dslot.params = car_p;
    host.clear_models();
    host.register_model(tslot);
    host.register_model(dslot);
    host.configure(&roads, &nav, cfg, roster, 2014u);
  }
};

void test_open_world_traffic_host_spawning_collision_and_outputs() {
  using namespace carview;

  const drive::FlatGround ground(0.0);
  const drive::CarParams car_p = make_test_car();
  SyntheticRoadHarness h;
  OpenWorldTrafficHost host;
  h.configure_host(host, car_p);
  check(host.configured(), "OpenWorldTrafficHost configured with synthetic road network");
  check(host.model_count() == 2u, "OpenWorldTrafficHost registers traffic and drivatar model slots");

  constexpr double kNoonSec = 14.0 * 3600.0;
  host.repopulate({0.0, 0.0, 0.0}, {0.0, 0.0, 1.0}, ground, kNoonSec);
  drive::Vehicle player(car_p);
  player.reset({0.0, 0.0, 0.0}, 0.0);
  player.settle_on_ground(ground);

  double sim_t = 0.0;
  for (int i = 0; i < 60; ++i) {
    sim_t += drive::Vehicle::kStep;
    (void)host.step(drive::Vehicle::kStep, sim_t, player, ground, {}, false, kNoonSec, false);
  }
  check(host.traffic_count() > 0u, "OpenWorldTrafficHost spawns open-world traffic cars");
  check(host.drivatar_count() > 0u, "OpenWorldTrafficHost spawns roaming Drivatars");

  std::vector<OpenWorldMapMarker> markers;
  std::vector<OpenWorldDrivatarTag> tags;
  std::vector<OpenWorldNearMissActor> actors;
  std::vector<GpuCarPose> poses;
  host.collect_minimap_markers(markers);
  host.collect_drivatar_tags(tags);
  host.collect_near_miss_actors(actors);
  host.append_gpu_poses(player.position(), kNoonSec, 1.0f, poses);
  check(markers.size() == host.traffic_count() + host.drivatar_count(),
        "minimap markers match active traffic+drivatars");
  check(tags.size() == host.drivatar_count(), "drivatar HUD tags match active drivatars");
  check(actors.size() == host.traffic_count() + host.drivatar_count(), "near-miss actors match active road agents");
  check(!poses.empty(), "append_gpu_poses emits GPU car poses for open-world traffic/drivatars");

  // Verify hidden drivatar filtering (used when a Drivatar is promoted into a physical H2H duel).
  if (!tags.empty()) {
    const uint32_t hid = tags.front().id;
    host.set_hidden_drivatar(int(hid));
    std::vector<OpenWorldDrivatarTag> filtered_tags;
    host.collect_drivatar_tags(filtered_tags);
    check(filtered_tags.size() + 1u == tags.size(), "set_hidden_drivatar hides active H2H drivatar from HUD tags");
    host.set_hidden_drivatar(-1);
  }

  // Physics body promotion & player collision impulse test: launch player into nearest traffic car.
  if (host.population() && !host.population()->cars().empty()) {
    const auto target = host.population()->cars().front();
    const double fx = std::sin(target.heading);
    const double fz = std::cos(target.heading);
    player.launch({target.position.x - fx * 6.0, 0.0, target.position.z - fz * 6.0}, target.heading,
                  std::max(30.0, target.speed + 22.0));
    double max_impulse = 0.0;
    size_t max_bodies = 0u;
    drive::Input full_gas{};
    full_gas.throttle = 1.0;
    for (int i = 0; i < 90; ++i) {
      sim_t += drive::Vehicle::kStep;
      player.step(full_gas, ground);
      const auto res = host.step(drive::Vehicle::kStep, sim_t, player, ground, {}, false, kNoonSec, false);
      max_bodies = std::max(max_bodies, host.physics_body_count());
      max_impulse = std::max(max_impulse, res.traffic_player_impulse);
      if (max_impulse > 500.0) break;
    }
    check(max_bodies > 0u, "nearby traffic car promotes into a 4-wheel drive::Vehicle physics body");
    check(max_impulse > 500.0, "high-speed impact with promoted traffic body imparts player collision impulse");
  }

  // Verify suppression cleanly clears all open-world traffic & Drivatars during scripted races.
  sim_t += drive::Vehicle::kStep;
  (void)host.step(drive::Vehicle::kStep, sim_t, player, ground, {}, false, kNoonSec, /*suppressed=*/true);
  check(host.traffic_count() == 0u && host.drivatar_count() == 0u && host.physics_body_count() == 0u,
        "suppressed=true clears active traffic, drivatars, and physics bodies");
}

void test_head_to_head_physical_duel() {
  using namespace carview;

  const drive::FlatGround ground(0.0);
  const drive::CarParams car_p = make_test_car(460.0);

  // Build straight road spline from z=0 to z=200.
  std::vector<std::array<float, 3>> route;
  for (int i = 0; i <= 20; ++i) {
    route.push_back({0.0f, 0.0f, float(i * 10)});
  }

  // Scenario A: Rival wins against stationary player.
  {
    Fh2HeadToHeadDuel duel;
    duel.start(car_p, {3.0, 0.0, 0.0}, 0.0, {0.0, 0.0, 200.0}, route, "CAMILLE LAURENT", 5000, 85);
    check(duel.active() && !duel.finished(), "H2H duel starts active and unfinished");
    check(duel.rival_vehicle() != nullptr, "H2H exposes physical rival drive::Vehicle pointer");
    check(duel.rival_name() == "CAMILLE LAURENT" && duel.stake_cr() == 5000, "H2H stores rival metadata");

    drive::Vehicle player(car_p);
    player.reset({-3.0, 0.0, 0.0}, 0.0);
    player.settle_on_ground(ground);

    double max_rival_speed = 0.0;
    for (int i = 0; i < 1800 && duel.active(); ++i) {  // up to 15 s
      duel.step(drive::Vehicle::kStep, ground, player);
      if (duel.rival_vehicle()) {
        max_rival_speed = std::max(max_rival_speed, std::fabs(duel.rival_vehicle()->speed()));
      }
    }
    check(max_rival_speed > 20.0, "physical H2H rival accelerates above 20 m/s under UnifiedSplineAiBrain");
    check(duel.rival_vehicle()->wheels()[2].omega > 40.0, "physical H2H rival wheels spin while driving");
    check(duel.finished() && !duel.active(), "H2H finishes when rival crosses finish arch");
    check(duel.rival_won() && duel.winner() == H2hWinner::kRival, "H2H detects rival victory");
    check(duel.player_lead_m() < -100.0, "H2H reports negative player lead (deficit) when player is behind");
  }

  // Scenario B: Fast player beats rival to finish arch.
  {
    Fh2HeadToHeadDuel duel;
    duel.start(car_p, {3.0, 0.0, 0.0}, 0.0, {0.0, 0.0, 200.0}, route, "ELENA RICCI", 7500, 30);

    drive::Vehicle player(car_p);
    player.launch({-3.0, 0.0, 20.0}, 0.0, 48.0);  // flying start for player
    drive::Input full_gas{};
    full_gas.throttle = 1.0;

    for (int i = 0; i < 1200 && duel.active(); ++i) {
      player.step(full_gas, ground);
      duel.step(drive::Vehicle::kStep, ground, player);
    }
    check(duel.finished() && !duel.active(), "H2H finishes when player crosses finish arch");
    check(duel.player_won() && duel.winner() == H2hWinner::kPlayer, "H2H detects player victory");
    check(duel.player_lead_m() > 10.0, "H2H reports positive player lead when player wins");
  }
}

void test_skill_chain_all_skills_and_mechanics() {
  using namespace carview;

  const drive::FlatGround ground(0.0);
  const drive::CarParams car_p = make_test_car(520.0);

  // Helper to ground a vehicle's wheel contacts at a given pose & velocity without mutating velocity.
  auto make_grounded_pose = [&](drive::Vehicle& v, const drive::Vec3& pos, double heading, double speed_mps,
                                const drive::Vec3& vel_override, const drive::Vec3& ang_override) {
    v.launch(pos, heading, std::max(0.1, speed_mps));
    drive::Input idle{};
    v.step(idle, ground);
    auto pose = v.pose();
    pose.pos = pos + drive::Vec3{0.0, v.params().centre_of_mass.y, 0.0};
    pose.vel = vel_override;
    pose.ang = ang_override;
    for (auto& w : pose.wheels) w.contact = true;
    v.set_pose(pose);
  };

  // 1. SPEED tiers (>160 / >225 / >290 km/h)
  {
    Fh2SkillChainTracker tr;
    drive::Vehicle player(car_p);
    make_grounded_pose(player, {0.0, 0.0, 0.0}, 0.0, 50.0, {0.0, 0.0, 50.0}, {});  // 180 km/h
    SkillChainStepContext ctx{};
    ctx.player = &player;
    ctx.auto_bank_on_idle = false;
    bool got_speed = false;
    for (int i = 0; i < 100; ++i) {
      ctx.sim_time_s = double(i + 1) * drive::Vehicle::kStep;
      tr.step(drive::Vehicle::kStep, ctx);
      if (tr.last_skill_label == "SPEED") got_speed = true;
    }
    check(got_speed && tr.base_score >= 200, "SkillChain awards SPEED above 160 km/h");

    // Escalate to >290 km/h (85 m/s = 306 km/h)
    make_grounded_pose(player, {0.0, 0.0, 0.0}, 0.0, 85.0, {0.0, 0.0, 85.0}, {});
    bool got_ult_speed = false;
    for (int i = 100; i < 320; ++i) {
      ctx.sim_time_s = double(i + 1) * drive::Vehicle::kStep;
      tr.step(drive::Vehicle::kStep, ctx);
      if (tr.last_skill_label == "ULTIMATE SPEED") got_ult_speed = true;
    }
    check(got_ult_speed, "SkillChain awards ULTIMATE SPEED above 290 km/h");
  }

  // 2. DRIFT & E-DRIFT
  {
    Fh2SkillChainTracker tr;
    drive::Vehicle player(car_p);
    // Forward +Z, moving diagonally at 25 m/s forward + 10 m/s sideways (~22 deg slip angle, ~97 km/h)
    make_grounded_pose(player, {0.0, 0.0, 0.0}, 0.0, 25.0, {10.0, 0.0, 25.0}, {});
    SkillChainStepContext ctx{};
    ctx.player = &player;
    ctx.auto_bank_on_idle = false;
    bool got_drift = false;
    double total_drift_delta = 0.0;
    for (int i = 0; i < 60; ++i) {
      ctx.sim_time_s = double(i + 1) * drive::Vehicle::kStep;
      tr.step(drive::Vehicle::kStep, ctx);
      total_drift_delta += tr.step_drift_delta;
      if (tr.last_skill_label.find("DRIFT") != std::string::npos) got_drift = true;
    }
    check(got_drift && total_drift_delta > 250.0, "SkillChain awards DRIFT and accumulates step_drift_delta");
  }

  // 3. NEAR MISS (passing traffic within 3.5 m at >65 km/h without collision)
  {
    Fh2SkillChainTracker tr;
    OpenWorldNearMissActor t{};
    t.actor_key = 7u;
    t.position = {3.1, 0.0, 0.0};  // center dist 3.1 m, surface gap ~1.25 m <= 3.5 m
    t.heading_rad = 0.0;
    t.speed_mps = 12.0;
    t.is_drivatar = false;
    std::array<OpenWorldNearMissActor, 1> road_actors{t};

    drive::Vehicle player(car_p);
    make_grounded_pose(player, {0.0, 0.0, 0.0}, 0.0, 24.0, {0.0, 0.0, 24.0}, {});  // 86.4 km/h
    SkillChainStepContext ctx{};
    ctx.player = &player;
    ctx.road_actors = road_actors;
    ctx.sim_time_s = 1.0;
    ctx.auto_bank_on_idle = false;
    tr.step(drive::Vehicle::kStep, ctx);
    check(tr.last_skill_label == "NEAR MISS", "SkillChain awards NEAR MISS passing traffic within 3.5 m at >65 km/h");
    check(tr.step_near_miss_delta == 1, "SkillChain increments step_near_miss_delta on Near Miss");

    // Passing same car again immediately must respect cooldown.
    ctx.sim_time_s = 1.1;
    tr.step(drive::Vehicle::kStep, ctx);
    check(tr.step_near_miss_delta == 0, "Near Miss respects per-actor cooldown");
  }

  // 4. AIR & KANGAROO (all 4 wheels airborne > 0.35 s, landing cleanly; 3 hops -> KANGAROO)
  {
    Fh2SkillChainTracker tr;
    drive::Vehicle player(car_p);
    SkillChainStepContext ctx{};
    ctx.player = &player;
    ctx.auto_bank_on_idle = false;

    bool got_air = false;
    bool got_kangaroo = false;
    double sim_t = 0.0;
    for (int hop = 0; hop < 3; ++hop) {
      // Airborne for 0.45 s (54 steps)
      auto air_pose = player.pose();
      air_pose.pos = {0.0, 3.5, 0.0};
      air_pose.rot = {0.0, 0.0, 0.0, 1.0};
      air_pose.vel = {0.0, 0.0, 22.0};
      for (auto& w : air_pose.wheels) w.contact = false;
      player.set_pose(air_pose);
      for (int i = 0; i < 54; ++i) {
        sim_t += drive::Vehicle::kStep;
        ctx.sim_time_s = sim_t;
        tr.step(drive::Vehicle::kStep, ctx);
      }
      // Clean landing
      auto land_pose = player.pose();
      land_pose.pos = {0.0, 0.5, 0.0};
      for (auto& w : land_pose.wheels) w.contact = true;
      player.set_pose(land_pose);
      sim_t += drive::Vehicle::kStep;
      ctx.sim_time_s = sim_t;
      tr.step(drive::Vehicle::kStep, ctx);
      if (tr.last_skill_label == "AIR") got_air = true;
      if (tr.last_skill_label == "KANGAROO") got_kangaroo = true;
    }
    check(got_air, "SkillChain awards AIR on clean landing after >0.35 s airborne");
    check(got_kangaroo, "SkillChain awards KANGAROO after 3 clean air landings within 6 s");
  }

  // 5. WRECKAGE & LANDSCAPING
  {
    Fh2SkillChainTracker tr;
    tr.on_smashable_broken(200, false);
    check(tr.last_skill_label == "WRECKAGE" && tr.base_score == 200 && tr.step_skill_delta == 200.0,
          "on_smashable_broken awards WRECKAGE");
    tr.on_smashable_broken(100, true);
    check(tr.last_skill_label == "LANDSCAPING" && tr.base_score == 300, "on_smashable_broken awards LANDSCAPING");
    tr.on_smashable_broken(250, false);
    check(tr.last_skill_label == "AWESOME WRECKAGE", "rapid smashes escalate to AWESOME WRECKAGE");
  }

  // 6. BURNOUT & DONUT
  {
    Fh2SkillChainTracker tr;
    drive::Vehicle player(car_p);
    make_grounded_pose(player, {0.0, 0.0, 0.0}, 0.0, 2.0, {0.0, 0.0, 2.0}, {});
    auto pose = player.pose();
    pose.wheels[2].omega = 45.0;  // ~14.4 m/s rear wheel spin while car crawls at 2 m/s
    pose.wheels[3].omega = 45.0;
    pose.wheels[2].slip_ratio = 1.2;
    pose.wheels[3].slip_ratio = 1.2;
    player.set_pose(pose);

    SkillChainStepContext ctx{};
    ctx.player = &player;
    ctx.auto_bank_on_idle = false;
    bool got_burnout = false;
    for (int i = 0; i < 80; ++i) {
      ctx.sim_time_s = double(i + 1) * drive::Vehicle::kStep;
      tr.step(drive::Vehicle::kStep, ctx);
      if (tr.last_skill_label == "BURNOUT") got_burnout = true;
    }
    check(got_burnout, "SkillChain awards BURNOUT for high wheelspin at low forward speed");

    // Now sustained yaw spin at low speed -> DONUT
    pose.ang = {0.0, 2.6, 0.0};  // 2.6 rad/s -> >4.5 rad in ~1.8 s
    player.set_pose(pose);
    bool got_donut = false;
    for (int i = 80; i < 340; ++i) {
      ctx.sim_time_s = double(i + 1) * drive::Vehicle::kStep;
      tr.step(drive::Vehicle::kStep, ctx);
      if (tr.last_skill_label == "DONUT") got_donut = true;
    }
    check(got_donut, "SkillChain awards DONUT for sustained low-speed yaw rotation");
  }

  // 7. DRAFTING (within 18 m behind another car at >110 km/h)
  {
    Fh2SkillChainTracker tr;
    drive::Vehicle player(car_p);
    drive::Vehicle leader(car_p);
    make_grounded_pose(player, {0.0, 0.0, 0.0}, 0.0, 36.0, {0.0, 0.0, 36.0}, {});   // 129.6 km/h
    make_grounded_pose(leader, {0.4, 0.0, 12.0}, 0.0, 36.0, {0.0, 0.0, 36.0}, {});  // 12 m ahead
    std::array<const drive::Vehicle*, 1> opps{&leader};

    SkillChainStepContext ctx{};
    ctx.player = &player;
    ctx.opponents = opps;
    ctx.auto_bank_on_idle = false;
    bool got_draft = false;
    for (int i = 0; i < 90; ++i) {
      ctx.sim_time_s = double(i + 1) * drive::Vehicle::kStep;
      tr.step(drive::Vehicle::kStep, ctx);
      if (tr.last_skill_label == "DRAFTING") got_draft = true;
    }
    check(got_draft, "SkillChain awards DRAFTING trailing within 18 m at >110 km/h");
  }

  // 8. CLEAN PASS & TRADING PAINT
  {
    Fh2SkillChainTracker tr;
    drive::Vehicle player(car_p);
    drive::Vehicle opp_clean(car_p);
    drive::Vehicle opp_paint(car_p);

    // Overtake opp_clean smoothly at lat = 3.2 m (clean!)
    make_grounded_pose(opp_clean, {3.2, 0.0, 20.0}, 0.0, 22.0, {0.0, 0.0, 22.0}, {});
    std::array<const drive::Vehicle*, 1> opps1{&opp_clean};
    SkillChainStepContext ctx{};
    ctx.player = &player;
    ctx.opponents = opps1;
    ctx.auto_bank_on_idle = false;
    bool got_clean_pass = false;
    for (int i = 0; i < 60; ++i) {
      const double z = 14.0 + double(i) * 0.25;  // smoothly overtakes z=20 -> z=28.75
      make_grounded_pose(player, {0.0, 0.0, z}, 0.0, 32.0, {0.0, 0.0, 32.0}, {});
      ctx.sim_time_s = double(i + 1) * drive::Vehicle::kStep;
      tr.step(drive::Vehicle::kStep, ctx);
      if (tr.last_skill_label == "CLEAN PASS") got_clean_pass = true;
    }
    check(got_clean_pass, "SkillChain awards CLEAN PASS when cleanly overtaking an opponent");

    // Overtake opp_paint after light paint brush -> TRADING PAINT
    tr.reset_all();
    make_grounded_pose(opp_paint, {1.9, 0.0, 20.0}, 0.0, 22.0, {0.0, 0.0, 22.0}, {});
    std::array<const drive::Vehicle*, 1> opps2{&opp_paint};
    ctx.opponents = opps2;
    bool got_trading_paint = false;
    for (int i = 0; i < 60; ++i) {
      const double z = 14.0 + double(i) * 0.25;
      make_grounded_pose(player, {0.0, 0.0, z}, 0.0, 32.0, {0.0, 0.0, 32.0}, {});
      ctx.sim_time_s = double(i + 1) * drive::Vehicle::kStep;
      tr.step(drive::Vehicle::kStep, ctx);
      if (tr.last_skill_label == "TRADING PAINT") got_trading_paint = true;
    }
    check(got_trading_paint, "SkillChain awards TRADING PAINT when overtaking with door-to-door brush");
  }

  // 9. EXTRA LIFE PERK, COLLISION CHAIN BREAK, SKILL SONG 2X, PERK 6X/12X CAP, & 5.0 s IDLE BANK
  {
    Fh2SkillChainTracker tr;
    tr.set_perk_max_mult_bonus(1.0);  // 6.0x base cap
    for (int i = 0; i < 30; ++i) tr.award_skill("DRIFT", 200, 0.25);
    check(std::fabs(tr.multiplier - 6.0) < 1e-6, "Perk raises base multiplier cap to 6.0x");
    tr.set_skill_song_active(true);
    check(std::fabs(tr.effective_multiplier() - 12.0) < 1e-6, "Skill Song doubles 6.0x perk multiplier to 12.0x");

    // Light bump (< 11 m/s) does NOT consume Extra Life or break chain.
    const int64_t score_before = tr.base_score;
    check(!tr.on_hard_collision(8.5, true), "light bump (<11 m/s) does not break chain");
    check(!tr.extra_life_used && tr.base_score == score_before, "light bump does not consume Extra Life");

    // 1st hard crash (>= 11 m/s) with Extra Life perk absorbs impact and preserves chain!
    check(!tr.on_hard_collision(14.5, true), "1st hard crash absorbed by Extra Life perk");
    check(tr.extra_life_used, "Extra Life marked as used for this chain");
    check(!tr.chain_broken_event && tr.base_score == score_before && std::fabs(tr.multiplier - 6.0) < 1e-6,
          "Extra Life preserves base_score and multiplier");

    // 2nd hard crash in same chain breaks the chain!
    check(tr.on_hard_collision(15.0, true), "2nd hard crash breaks the chain");
    check(tr.chain_broken_event && tr.base_score == 0 && std::fabs(tr.multiplier - 1.0) < 1e-6,
          "chain break resets score to 0 and multiplier to 1.0x");

    // Without Extra Life, 1st hard crash breaks immediately.
    tr.award_skill("SPEED", 1000, 0.5);
    check(tr.on_hard_collision(12.0, false), "1st hard crash without Extra Life breaks immediately");
    check(tr.chain_broken_event && tr.base_score == 0, "chain broken cleanly without Extra Life");

    // Skill Song 2x idle banking after 5.0 s (base cap 5.0x -> 10.0x with Skill Song).
    tr.reset_all();
    tr.set_perk_max_mult_bonus(0.0);
    for (int i = 0; i < 25; ++i) tr.award_skill("SPEED", 200, 0.25);
    check(std::fabs(tr.multiplier - 5.0) < 1e-6, "normal base multiplier caps at 5.0x");
    SkillChainStepContext ctx{};
    ctx.skill_song_active = true;
    ctx.auto_bank_on_idle = true;
    SkillChainBankEvent banked{};
    for (int i = 0; i < 610; ++i) {  // ~5.08 s idle
      ctx.sim_time_s = double(i + 1) * drive::Vehicle::kStep;
      const auto ev = tr.step(drive::Vehicle::kStep, ctx);
      if (ev.banked) {
        banked = ev;
        break;
      }
    }
    check(banked.banked, "SkillChain auto-banks cleanly after 5.0 s idle");
    check(banked.base_score == 5000 && std::fabs(banked.effective_multiplier - 10.0) < 1e-6 &&
              banked.total_banked_score == 50000,
          "Skill Song doubles 5.0x multiplier to 10.0x on bank (5000 * 10 = 50000)");
    check(tr.base_score == 0 && std::fabs(tr.multiplier - 1.0) < 1e-6, "chain resets cleanly after banking");
  }
}

void test_rewind_snapshots_all_three_systems() {
  using namespace carview;

  const drive::FlatGround ground(0.0);
  const drive::CarParams car_p = make_test_car(450.0);

  // 1. OpenWorldTrafficHost rewind snapshot
  SyntheticRoadHarness h;
  OpenWorldTrafficHost host;
  h.configure_host(host, car_p);
  constexpr double kNoonSec = 14.0 * 3600.0;
  host.repopulate({0.0, 0.0, 0.0}, {0.0, 0.0, 1.0}, ground, kNoonSec);
  drive::Vehicle rw_player(car_p);
  rw_player.reset({0.0, 0.0, 0.0}, 0.0);
  rw_player.settle_on_ground(ground);
  double sim_t = 0.0;
  for (int i = 0; i < 30; ++i) {
    sim_t += drive::Vehicle::kStep;
    (void)host.step(drive::Vehicle::kStep, sim_t, rw_player, ground, {}, false, kNoonSec, false);
  }
  const OpenWorldTrafficHost::RewindSnapshot host_snap = host.capture_rewind();
  check(host_snap.valid && host.traffic_count() > 0u, "OpenWorldTrafficHost captures valid rewind snapshot");
  const size_t saved_t_count = host.traffic_count();
  const size_t saved_d_count = host.drivatar_count();
  const double saved_t0_z = host.population()->cars().front().position.z;

  // Advance heavily so traffic cars move significantly before rewind.
  for (int i = 0; i < 180; ++i) {
    sim_t += drive::Vehicle::kStep;
    (void)host.step(drive::Vehicle::kStep, sim_t, rw_player, ground, {}, false, kNoonSec, false);
  }
  check(
      !host.population()->cars().empty() && std::fabs(host.population()->cars().front().position.z - saved_t0_z) > 2.0,
      "traffic advances significantly before rewind");
  host.restore_rewind(host_snap);
  check(host.traffic_count() == saved_t_count && host.drivatar_count() == saved_d_count,
        "OpenWorldTrafficHost::RewindSnapshot restores exact traffic and drivatar counts");
  check(
      !host.population()->cars().empty() && std::fabs(host.population()->cars().front().position.z - saved_t0_z) < 1e-9,
      "OpenWorldTrafficHost::RewindSnapshot restores traffic position exactly");

  // 2. Fh2HeadToHeadDuel snapshot
  Fh2HeadToHeadDuel duel;
  std::vector<std::array<float, 3>> route{{0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 160.0f}};
  duel.start(car_p, {2.0, 0.0, 0.0}, 0.0, {0.0, 0.0, 160.0}, route, "MATTEO CONTI", 5000, 75);
  drive::Vehicle player(car_p);
  player.reset({-2.0, 0.0, 0.0}, 0.0);
  for (int i = 0; i < 120; ++i) duel.step(drive::Vehicle::kStep, ground, player);
  const H2hSnapshot h2h_snap = duel.capture_snapshot();
  const double saved_rival_z = duel.rival_vehicle()->position().z;
  const double saved_elapsed = duel.elapsed_s();

  // Advance until rival wins
  for (int i = 0; i < 1800 && duel.active(); ++i) duel.step(drive::Vehicle::kStep, ground, player);
  check(duel.finished() && duel.rival_won(), "H2H finishes before rewind");

  duel.restore_snapshot(h2h_snap);
  check(duel.active() && !duel.finished() && duel.winner() == H2hWinner::kNone,
        "H2hSnapshot restores active unfinished duel from finished state");
  check(duel.rival_vehicle() != nullptr && std::fabs(duel.rival_vehicle()->position().z - saved_rival_z) < 1e-9 &&
            std::fabs(duel.elapsed_s() - saved_elapsed) < 1e-9,
        "H2hSnapshot restores physical rival vehicle pose and elapsed time exactly");
  // Confirm restored duel continues simulating cleanly
  for (int i = 0; i < 60; ++i) duel.step(drive::Vehicle::kStep, ground, player);
  check(duel.rival_vehicle()->position().z > saved_rival_z + 1.0,
        "H2H rival resumes driving cleanly after snapshot restore");

  // 3. Fh2SkillChainTracker snapshot
  Fh2SkillChainTracker tr;
  tr.award_skill("AWESOME DRIFT", 500, 0.5);
  tr.award_skill("NEAR MISS", 500, 0.35);
  (void)tr.on_hard_collision(13.0, true);  // consumes Extra Life
  const SkillChainSnapshot sc_snap = tr.capture_snapshot();

  // Break the chain after snapshot
  check(tr.on_hard_collision(15.0, true), "2nd hard crash breaks chain after snapshot");
  check(tr.base_score == 0 && tr.chain_broken_event, "chain broken before rewind");

  tr.restore_snapshot(sc_snap);
  check(tr.base_score == 1000 && std::fabs(tr.multiplier - 1.85) < 1e-6 && tr.extra_life_used && !tr.chain_broken_event,
        "SkillChainSnapshot restores score, multiplier, Extra Life state, and clears broken flag");
}

}  // namespace

int main() {
  test_open_world_traffic_host_spawning_collision_and_outputs();
  test_head_to_head_physical_duel();
  test_skill_chain_all_skills_and_mechanics();
  test_rewind_snapshots_all_three_systems();

  if (g_fail != 0) {
    std::fprintf(stderr, "fh2_road_gameplay_test: %d failure(s)\n", g_fail);
    return 1;
  }
  std::printf("fh2_road_gameplay_test: all checks passed\n");
  return 0;
}
