// Synthetic unit tests for FH2 Free-Roam Road Gameplay Systems:
//  1. Collidable Fh2RoadAiSystem (3D OBB SAT impulses, stun/spinout & recovery, Drivatars)
//  2. Physical Fh2HeadToHeadDuel (real drive::Vehicle + race::UnifiedSplineAiBrain, player vs rival win)
//  3. Full Retail Fh2SkillChainTracker (all FH2 skills, Extra Life perk, collision break, Skill Song 2x, idle bank)
//  4. Rewind snapshot capture & restore across all 3 systems.
#include <array>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "drive/vehicle.h"
#include "titles/fh2/fh2_road_director.h"

namespace {

int g_fail = 0;

void check(bool cond, const char* msg) {
  if (!cond) {
    std::fprintf(stderr, "FAIL: %s\n", msg);
    ++g_fail;
  }
}

class FlatCollisionWorld final : public world::ICollisionWorld {
 public:
  explicit FlatCollisionWorld(double height = 0.0) : height_(height), ground_(height) {}
  const drive::Ground* ground() const override { return &ground_; }
  size_t triangle_count() const override { return 0; }
  bool sample_height(double /*x*/, double /*z*/, double& out_y, int* out_surface = nullptr) const override {
    out_y = height_;
    if (out_surface) *out_surface = 0;
    return true;
  }

 private:
  double height_ = 0.0;
  drive::FlatGround ground_;
};

drive::CarParams make_test_car(double torque_scale = 420.0) {
  drive::CarParams p{};
  const double r = 0.32;
  p.wheel_centres = {drive::Vec3{-0.78, r, 1.30}, drive::Vec3{0.78, r, 1.30}, drive::Vec3{-0.79, r, -1.25},
                     drive::Vec3{0.79, r, -1.25}};
  p.tyre_radius = {r, r, r, r};
  p.centre_of_mass = {0.0, 0.50, 0.05};
  p.mass = 1400.0;
  p.torque_scale = torque_scale;
  return p;
}

void test_road_ai_obb_collision_and_stun() {
  using namespace carview;

  FlatCollisionWorld col(0.0);
  Fh2RoadAiSystem road_ai;

  // Populate default fallback road AI (14 traffic + 6 drivatars) first to verify populate_initial.
  road_ai.populate_initial(nullptr, col, {0.0, 0.0, 0.0}, 0.0);
  check(road_ai.initialized(), "road_ai initialized after populate_initial");
  check(road_ai.traffic().size() == Fh2RoadAiSystem::kTrafficTargetCount, "14 initial traffic vehicles");
  check(road_ai.drivatars().size() == Fh2RoadAiSystem::kDrivatarCount, "6 initial roaming drivatars");

  // Focused deterministic 3D OBB test setup.
  road_ai.reset();
  Fh2TrafficAgent t{};
  t.id = 1;
  t.active = true;
  t.position = {0.55, 0.0, 3.4};  // slight lateral offset so hit induces strong spin torque
  t.heading = 0.0;
  t.orientation = {0.0, 0.0, 0.0, 1.0};
  t.base_speed = 10.0;
  t.speed = 10.0;
  t.velocity = {0.0, 0.0, 10.0};
  road_ai.traffic_mut().push_back(t);

  drive::Vehicle player(make_test_car());
  // 1) Vertical 3D SAT reject: player jumping 3.0 m above traffic car must NOT collide.
  player.launch({0.55, 3.0, 3.4}, 0.0, 28.0);
  std::vector<RoadCollisionEvent> air_events;
  road_ai.resolve_player_and_ai_collisions(player, {}, 1.0, air_events);
  check(air_events.empty(), "3D OBB rejects mid-air jump above traffic car");

  // 2) Ground-level high-speed rear-end/offset impact at 28 m/s vs 10 m/s traffic car (18 m/s closing).
  player.launch({0.0, 0.0, 0.0}, 0.0, 28.0);
  const double player_vz_before = player.velocity().z;
  const double traffic_vz_before = road_ai.traffic()[0].velocity.z;
  std::vector<RoadCollisionEvent> hit_events;
  road_ai.resolve_player_and_ai_collisions(player, {}, 5.0, hit_events);

  check(hit_events.size() == 1u, "OBB overlap emits 1 RoadCollisionEvent");
  if (!hit_events.empty()) {
    const auto& ev = hit_events[0];
    check(ev.involves_player, "collision event flags player involvement");
    check(!ev.is_drivatar, "collision event identifies traffic (not drivatar)");
    check(ev.actor_index == 0u && ev.actor_id == 1u, "collision event identifies actor index and id");
    check(ev.impulse_ns > 5000.0, "high-speed OBB impact imparts significant impulse (>5000 N*s)");
    check(ev.relative_speed_mps > 12.0, "collision event reports closing relative speed (>12 m/s)");
  }

  check(player.velocity().z < player_vz_before - 3.0, "player vehicle loses forward speed from collision impulse");
  const auto& struck = road_ai.traffic()[0];
  check(struck.velocity.z > traffic_vz_before + 3.0, "struck traffic gains forward momentum from impulse");
  check(struck.stun_timer_s >= Fh2RoadAiSystem::kStunMinSec && struck.stun_timer_s <= Fh2RoadAiSystem::kStunMaxSec,
        "struck traffic enters stun timer in [2.5, 4.0] s");
  check(std::fabs(struck.spin_yaw_rate) > 0.25, "struck traffic receives spinout yaw rate");
  check(std::fabs(struck.last_hit_time_s - 5.0) < 1e-6, "struck traffic records last_hit_time_s");

  // 3) Step stunned traffic: heading rotates while skidding, spin damps, and recovers cleanly after stun expires.
  const double heading_at_hit = struck.heading;
  const double spin_at_hit = std::fabs(struck.spin_yaw_rate);
  for (int i = 0; i < 120; ++i) {  // 1.0 s
    road_ai.step(drive::Vehicle::kStep, nullptr, col, {0.0, 0.0, -40.0}, 0.0, 0.0);
  }
  check(std::fabs(road_ai.traffic()[0].heading - heading_at_hit) > 0.15, "stunned traffic rotates during spinout");
  check(std::fabs(road_ai.traffic()[0].spin_yaw_rate) < spin_at_hit, "stunned traffic spin rate damps over time");
  check(road_ai.traffic()[0].stun_timer_s > 0.0, "traffic remains stunned at 1.0 s");

  for (int i = 0; i < 420; ++i) {  // +3.5 s (total 4.5 s > kStunMaxSec)
    road_ai.step(drive::Vehicle::kStep, nullptr, col, {0.0, 0.0, -40.0}, 0.0, 0.0);
  }
  check(road_ai.traffic()[0].stun_timer_s == 0.0, "traffic stun expires after 4.5 s");
  check(road_ai.traffic()[0].spin_yaw_rate == 0.0, "recovered traffic clears spin_yaw_rate");
  check(road_ai.traffic()[0].speed > 2.0, "recovered traffic smoothly resumes lane speed");

  // 4) Race AI vs Roaming Drivatar collision test.
  Fh2DrivatarAgent dr{};
  dr.id = 101;
  dr.name = "LUCA ROSSI";
  dr.active = true;
  dr.position = {40.0, 0.0, 3.0};
  dr.heading = 0.0;
  dr.orientation = {0.0, 0.0, 0.0, 1.0};
  dr.speed = 8.0;
  dr.base_speed = 25.0;
  dr.velocity = {0.0, 0.0, 8.0};
  road_ai.drivatars_mut().push_back(dr);

  drive::Vehicle race_ai_car(make_test_car());
  race_ai_car.launch({40.2, 0.0, 0.0}, 0.0, 26.0);
  player.reset({-100.0, 0.0, -100.0}, 0.0);
  std::array<drive::Vehicle*, 1> ai_list{&race_ai_car};
  std::vector<RoadCollisionEvent> ai_events;
  road_ai.resolve_player_and_ai_collisions(player, ai_list, 10.0, ai_events);
  check(ai_events.size() == 1u, "race AI collides with roaming drivatar");
  if (!ai_events.empty()) {
    check(!ai_events[0].involves_player && ai_events[0].is_drivatar && ai_events[0].race_ai_index == 0u,
          "drivatar collision event reports race AI index and is_drivatar=true");
  }
  check(road_ai.drivatars()[0].stun_timer_s >= Fh2RoadAiSystem::kStunMinSec, "struck drivatar enters stun");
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
    Fh2RoadAiSystem road_ai;
    Fh2TrafficAgent t{};
    t.id = 7;
    t.active = true;
    t.position = {3.1, 0.0, 0.0};  // center dist 3.1 m, surface gap ~1.25 m <= 3.5 m
    t.heading = 0.0;
    t.speed = 12.0;
    road_ai.traffic_mut().push_back(t);

    drive::Vehicle player(car_p);
    make_grounded_pose(player, {0.0, 0.0, 0.0}, 0.0, 24.0, {0.0, 0.0, 24.0}, {});  // 86.4 km/h
    SkillChainStepContext ctx{};
    ctx.player = &player;
    ctx.road_ai = &road_ai;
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

  FlatCollisionWorld col(0.0);
  const drive::FlatGround ground(0.0);
  const drive::CarParams car_p = make_test_car(450.0);

  // 1. RoadAiSystem snapshot
  Fh2RoadAiSystem road_ai;
  road_ai.populate_initial(nullptr, col, {0.0, 0.0, 0.0}, 0.0);
  road_ai.step(0.05, nullptr, col, {0.0, 0.0, 0.0}, 0.0, 15.0);
  const RoadAiSnapshot road_snap = road_ai.capture_snapshot();
  const drive::Vec3 saved_t0_pos = road_ai.traffic()[0].position;
  const drive::Vec3 saved_d0_pos = road_ai.drivatars()[0].position;

  // Mutate heavily
  for (int i = 0; i < 60; ++i) {
    road_ai.step(0.05, nullptr, col, {0.0, 0.0, 30.0}, 0.0, 30.0);
  }
  road_ai.traffic_mut()[0].stun_timer_s = 3.2;
  check(std::hypot(road_ai.traffic()[0].position.x - saved_t0_pos.x, road_ai.traffic()[0].position.z - saved_t0_pos.z) >
            5.0,
        "traffic advances significantly before rewind");
  road_ai.restore_snapshot(road_snap);
  check(std::fabs(road_ai.traffic()[0].position.z - saved_t0_pos.z) < 1e-9 && road_ai.traffic()[0].stun_timer_s == 0.0,
        "RoadAiSnapshot restores traffic position and stun state exactly");
  check(std::fabs(road_ai.drivatars()[0].position.z - saved_d0_pos.z) < 1e-9,
        "RoadAiSnapshot restores drivatar position exactly");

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
  test_road_ai_obb_collision_and_stun();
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
