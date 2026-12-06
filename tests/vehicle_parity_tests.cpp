// Regression tests for vehicle physics and upgrade parity fixes:
// - EnableRWDLaunchAssist default-off and forward speed ramp (5..11 m/s)
// - Pad steering narrow-lock arming from straight driving at speed
// - Sequential braking downshifts (no kGearChange skip / kClutchOut chaining)
// - Driven wheelspin upshift guard and immediate ABS pressure recovery
// - Tire width upgrade preserving outer radius and sidewall stretch on FH1 disc
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "cars/physics.h"
#include "cars/sources.h"
#include "drive/from_physics.h"
#include "drive/mesh_ground.h"
#include "drive/vehicle.h"

namespace {

int g_failures = 0;

void check_impl(bool cond, const char* expr, int line) {
  if (!cond) {
    std::fprintf(stderr, "FAIL [line %d]: %s\n", line, expr);
    ++g_failures;
  }
}

#define CHECK(expr) check_impl((expr), #expr, __LINE__)

drive::CarParams make_rwd_roadster() {
  drive::CarParams p{};
  const double r = 0.2888;
  p.wheel_centres = {drive::Vec3{-0.71, r, 1.13}, drive::Vec3{0.71, r, 1.13}, drive::Vec3{-0.71, r, -1.13},
                     drive::Vec3{0.71, r, -1.13}};
  p.tyre_radius = {r, r, r, r};
  p.centre_of_mass = {0, 0.422, 0.02};
  p.mass = 900.0;
  p.layout = drive::CarParams::Layout::kRear;
  p.redline_rpm = 7300.0;
  p.torque_curve_max_rpm = 8500.0;
  p.torque_scale = 340.0;
  p.gears = {3.136, 1.888, 1.330, 1.000, 0.814};
  p.final_drive = 4.10;
  p.max_steer = 42.0 * 3.14159265358979323846 / 180.0;
  p.use_per_car_brakes = false;
  p.front_brake_torque = 3200.0;
  p.rear_brake_torque = 1800.0;
  return p;
}

void test_rwd_launch_assist_default_and_ramp() {
  const drive::CarParams defaults{};
  CHECK(!defaults.enable_rwd_launch_assist);

  // Verify PhysicsSettings without EnableRWDLaunchAssist keeps it disabled,
  // and setting it explicitly turns it on.
  cars::PhysicsSettings s_off{};
  cars::PhysicsSettings s_on{};
  std::string err;
  CHECK(cars::parse_physics_settings("EnableRWDLaunchAssist 1\n", s_on, &err));
  CHECK(s_off.get("EnableRWDLaunchAssist", 0.0) < 0.5);
  CHECK(s_on.get("EnableRWDLaunchAssist", 0.0) >= 0.5);

  // Below 5 m/s, the forward ramp is 0 so enabling RWD launch assist must not
  // artificially clamp low-speed launch wheelspin relative to disabled.
  drive::CarParams p_off = make_rwd_roadster();
  p_off.enable_rwd_launch_assist = false;
  drive::CarParams p_on = p_off;
  p_on.enable_rwd_launch_assist = true;

  const drive::FlatGround flat;
  drive::Vehicle v_off(p_off), v_on(p_on);
  v_off.reset({0, 0, 0}, 0);
  v_on.reset({0, 0, 0}, 0);
  for (int i = 0; i < 60; ++i) {
    v_off.step({0, 1.0, 0, false}, flat);
    v_on.step({0, 1.0, 0, false}, flat);
  }
  CHECK(v_off.speed() < 5.0);
  CHECK(std::fabs(v_off.speed() - v_on.speed()) < 0.05);
}

void test_pad_turn_in_keeps_narrow_lock_armed() {
  const drive::CarParams p = make_rwd_roadster();
  const drive::FlatGround flat;
  drive::Vehicle v(p);
  v.launch({0, 0, 0}, 0, 14.0);

  // Drive straight at speed for 0.5 s so centered_straight is active.
  for (int i = 0; i < 60; ++i) v.step({0.0, 0.3, 0.0, false}, flat);
  CHECK(v.speed() > 12.0);
  CHECK(std::fabs(v.wheels()[0].steer) < 0.02);

  // Snap full left pad stick: initial turn-in must target the speed-sensitive
  // narrowed lock rather than sweeping toward 42 deg full lock.
  double max_abs_steer_deg = 0.0;
  for (int i = 0; i < 18; ++i) {
    v.step({-1.0, 0.3, 0.0, false}, flat);
    const double deg = std::fabs(v.wheels()[0].steer) * 180.0 / 3.14159265358979323846;
    if (deg > max_abs_steer_deg) max_abs_steer_deg = deg;
  }
  CHECK(max_abs_steer_deg > 4.0);
  CHECK(max_abs_steer_deg < 22.0);
}

void test_braking_downshifts_complete_sequentially() {
  const drive::CarParams p = make_rwd_roadster();
  const drive::FlatGround flat;
  drive::Vehicle v(p);
  v.launch({0, 0, 0}, 0, 34.0);
  for (int i = 0; i < 12; ++i) v.step({0, 0.5, 0, false}, flat);
  CHECK(v.gear() >= 3);

  bool saw_gear2_engaged = false;
  bool skipped_3_to_1 = false;
  int gear2_steps = 0;
  int prev_gear = v.gear();
  for (int i = 0; i < 420; ++i) {
    v.step({0, 0.0, 1.0, false}, flat);
    const int g = v.gear();
    if (prev_gear >= 3 && g == 1) skipped_3_to_1 = true;
    if (g == 2) {
      ++gear2_steps;
      if (v.gear_state() == drive::Vehicle::GearState::kEngaged) saw_gear2_engaged = true;
    }
    prev_gear = g;
    if (v.speed() < 1.0) break;
  }
  CHECK(!skipped_3_to_1);
  CHECK(saw_gear2_engaged);
  CHECK(gear2_steps >= 40);
}

void test_wheelspin_upshift_guard_and_abs_decel() {
  drive::CarParams p = make_rwd_roadster();
  p.torque_scale = 520.0;  // induce sustained RWD 1st-gear wheelspin
  const drive::FlatGround flat;
  drive::Vehicle v(p);
  v.reset({0, 0, 0}, 0);
  // Launch under WOT for 1.2 s: high wheelspin must hold 1st gear past the old
  // 0.35 s redline timeout rather than shifting prematurely into 2nd.
  bool held_first_under_spin = false;
  for (int i = 0; i < 144; ++i) {
    v.step({0, 1.0, 0, false}, flat);
    const double rear_sr = 0.5 * (std::fabs(v.wheels()[2].slip_ratio) + std::fabs(v.wheels()[3].slip_ratio));
    if (v.gear() == 1 && v.rpm() > 6900.0 && rear_sr > 1.0) held_first_under_spin = true;
  }
  CHECK(held_first_under_spin);

  // Straight-line ABS stop from 25 m/s should maintain strong deceleration.
  drive::Vehicle vb(make_rwd_roadster());
  vb.launch({0, 0, 0}, 0, 25.0);
  for (int i = 0; i < 12; ++i) vb.step({0, 0.2, 0, false}, flat);
  const double v0 = vb.speed();
  const double t0 = vb.time();
  double t_half = -1.0;
  for (int i = 0; i < 240; ++i) {
    vb.step({0, 0.0, 1.0, false}, flat);
    if (vb.speed() <= 10.0) {
      t_half = vb.time() - t0;
      break;
    }
  }
  CHECK(t_half > 0.0);
  const double abs_decel = (v0 - 10.0) / t_half;
  CHECK(abs_decel > 11.0);
}

void test_miata_upgrade_tire_radius_and_aspect() {
  const char* root = std::getenv("SHIFT_GAME_ROOT");
  if (!root || !*root) return;

  cars::Install inst;
  std::string err;
  if (!cars::discover_install(root, {}, {}, inst, &err)) return;

  cars::PhysicsSettings settings;
  CHECK(cars::load_physics_settings(inst.media / "physics.zip", settings, &err));

  // Compare stock MAZ_Miata_94 (CarId 1110) against upgraded tire width (235 mm)
  // and sport camshaft (558001).
  cars::FittedParts upgraded;
  upgraded["List_UpgradeCarBodyTireWidthFront"] = 1110005;
  upgraded["List_UpgradeCarBodyTireWidthRear"] = 1110005;
  upgraded["List_UpgradeEngineCamshaft"] = 558001;

  std::vector<cars::CarPhysics> stock_rows, upg_rows;
  const std::vector<cars::FittedParts> fitted{upgraded};
  CHECK(cars::load_car_physics(inst, {1110}, stock_rows, &err));
  CHECK(cars::load_car_physics(inst, {1110}, upg_rows, &err, &fitted));
  if (stock_rows.size() != 1 || upg_rows.size() != 1) return;

  drive::CarParams stock{}, upg{};
  drive::geometry_from_physics(stock_rows[0], stock);
  drive::apply_physics(stock_rows[0], settings, stock);
  drive::geometry_from_physics(upg_rows[0], upg);
  drive::apply_physics(upg_rows[0], settings, upg);

  // Outer tire radius must be preserved (~0.2888 m), sidewall stretch stays
  // ~1.454 (not clamped to 1.500), width scale reflects 235 mm, redline is
  // 7300 rpm, and EnableRWDLaunchAssist stays off by default.
  CHECK(std::fabs(stock.tyre_radius[0] - 0.2888) < 0.002);
  CHECK(std::fabs(upg.tyre_radius[0] - stock.tyre_radius[0]) < 0.001);
  CHECK(std::fabs(upg.tyre_radius[2] - stock.tyre_radius[2]) < 0.001);
  CHECK(upg_rows[0].get("Data_Car.FrontTireWidthMM") > 230.0);
  CHECK(upg_rows[0].get("Data_Car.FrontTireAspect") < 48.0);
  CHECK(std::fabs(upg.sidewall_stretch[0] - stock.sidewall_stretch[0]) < 0.01);
  CHECK(upg.width_scale[0] > stock.width_scale[0]);
  CHECK(std::fabs(upg.redline_rpm - 7300.0) < 1.0);
  CHECK(std::fabs(upg.torque_curve_max_rpm - 8500.0) < 1.0);
  CHECK(!upg.enable_rwd_launch_assist);
}

drive::SurfaceTyre make_guardrail_surface() {
  drive::SurfaceTyre s{};
  s.coll_elasticity = -0.9;
  s.coll_low_speed_friction = 0.1;
  s.coll_friction = 0.5;
  return s;
}

drive::MeshGround make_wall_ground(float z_wall, float height) {
  const float h = 200.0f;
  drive::MeshGround g(
      {
          {-h, 0, -h},
          {h, 0, h},
          {h, 0, -h},
          {-h, 0, -h},
          {-h, 0, h},
          {h, 0, h},
          {-100, 0, z_wall},
          {100, height, z_wall},
          {100, 0, z_wall},
          {-100, 0, z_wall},
          {-100, height, z_wall},
          {100, height, z_wall},
      },
      {}, {0, 0, 1, 1});
  g.set_surface_tyres({drive::SurfaceTyre{}, make_guardrail_surface()});
  return g;
}

double heading_rad(const drive::Vehicle& v) {
  const drive::Vec3 fwd = drive::rotate(v.orientation(), {0, 0, 1});
  return std::atan2(fwd.x, fwd.z);
}

void test_guardrail_high_speed_glance_parity() {
  // Verify Collision\CarWorldTorqueScale is loaded by apply_physics.
  cars::PhysicsSettings ps{};
  std::string err;
  CHECK(cars::parse_physics_settings("Collision\\CarWorldTorqueScale 0.08\n", ps, &err));
  drive::CarParams loaded = make_rwd_roadster();
  drive::apply_physics(cars::CarPhysics{}, ps, loaded);
  CHECK(std::fabs(loaded.body_collision.car_world_torque_scale - 0.08) < 1e-12);

  // High-speed glancing guardrail impact with negative surface elasticity (-0.9)
  // must cancel closing velocity cleanly without spinning out or launching.
  const drive::MeshGround wall = make_wall_ground(25.0f, 2.0f);
  drive::Vehicle v(make_rwd_roadster());
  const double start_heading = 1.30;  // ~15.5 deg glancing angle into z = 25 wall
  v.launch({0, 0, 20.0}, start_heading, 28.5);
  const uint64_t impacts0 = v.last_body_impact().count;
  double max_vy = 0.0, max_z = -1e9, max_yaw_delta_deg = 0.0;
  for (int i = 0; i < 60; ++i) {
    v.step({0, 0.2, 0, false}, wall);
    max_vy = std::max(max_vy, v.velocity().y);
    max_z = std::max(max_z, v.position().z);
    const double dy = std::fabs(heading_rad(v) - start_heading) * 180.0 / 3.14159265358979323846;
    max_yaw_delta_deg = std::max(max_yaw_delta_deg, dy);
  }
  CHECK(v.last_body_impact().count > impacts0);
  CHECK(v.speed() > 18.0);
  CHECK(max_yaw_delta_deg < 15.0);
  CHECK(max_vy < 1.5);
  CHECK(max_z < 25.0);
}

void test_steep_bank_no_catapult_negative_elasticity() {
  const float h = 200.0f;
  drive::MeshGround bank(
      {
          {-h, 0, -h},
          {h, 0, h},
          {h, 0, -h},
          {-h, 0, -h},
          {-h, 0, h},
          {h, 0, h},
          {-30, 0, 20},
          {30, 3.0f, 21.5f},
          {30, 0, 20},
          {-30, 0, 20},
          {-30, 3.0f, 21.5f},
          {30, 3.0f, 21.5f},
      },
      {}, {0, 0, 0, 0});
  bank.set_surface_tyres({make_guardrail_surface()});
  drive::Vehicle v(make_rwd_roadster());
  v.launch({0, 0, 8.0}, 0.12, 38.0);
  double max_y = 0.0, max_vy = 0.0;
  for (int i = 0; i < 150; ++i) {
    v.step({0, 0.2, 0, false}, bank);
    max_y = std::max(max_y, v.position().y);
    max_vy = std::max(max_vy, v.velocity().y);
  }
  CHECK(max_y < 1.0);
  CHECK(max_vy < 3.2);
}

void test_standing_launch_tcs_no_low_speed_slip_spike() {
  const drive::FlatGround flat;
  auto run_launch = [&](double takeoff_slip, double& max_rear_sr, double& min_rpm_after_peak) {
    drive::CarParams p = make_rwd_roadster();
    p.tcs_slip_takeoff = takeoff_slip;
    p.tcs_slip_moving = 0.5;
    drive::Vehicle v(p);
    drive::VehicleAssists assists{};
    assists.traction_control = true;
    v.set_assists(assists);
    v.reset({0, 0, 0}, 0);
    max_rear_sr = 0.0;
    min_rpm_after_peak = 1e9;
    bool reached_launch_rpm = false;
    int tcs_steps = 0;
    for (int i = 0; i < 180; ++i) {
      v.step({0, 1.0, 0, false}, flat);
      if (v.speed() < 6.0) {
        const double rear_sr = 0.5 * (v.wheels()[2].slip_ratio + v.wheels()[3].slip_ratio);
        max_rear_sr = std::max(max_rear_sr, rear_sr);
        if (v.tcs_active()) ++tcs_steps;
      }
      if (v.rpm() > 4500.0) reached_launch_rpm = true;
      if (reached_launch_rpm && v.gear() == 1 && v.speed() < 6.0) {
        min_rpm_after_peak = std::min(min_rpm_after_peak, v.rpm());
      }
    }
    return tcs_steps;
  };
  double max_sr_high = 0.0, min_rpm_high = 0.0;
  const int tcs_high = run_launch(33.0, max_sr_high, min_rpm_high);
  double max_sr_low = 0.0, min_rpm_low = 0.0;
  const int tcs_low = run_launch(1.0, max_sr_low, min_rpm_low);
  CHECK(max_sr_high < 30.0);
  CHECK(tcs_high == 0);
  CHECK(min_rpm_high > 4200.0);
  CHECK(tcs_low > 0);
}

}  // namespace

int main() {
  test_rwd_launch_assist_default_and_ramp();
  test_pad_turn_in_keeps_narrow_lock_armed();
  test_braking_downshifts_complete_sequentially();
  test_wheelspin_upshift_guard_and_abs_decel();
  test_miata_upgrade_tire_radius_and_aspect();
  test_guardrail_high_speed_glance_parity();
  test_steep_bank_no_catapult_negative_elasticity();
  test_standing_launch_tcs_no_low_speed_slip_spike();
  if (g_failures > 0) {
    std::fprintf(stderr, "vehicle_parity_tests: %d failure(s)\n", g_failures);
    return 1;
  }
  std::printf("vehicle_parity_tests: all checks passed\n");
  return 0;
}
