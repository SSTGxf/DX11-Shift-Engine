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

}  // namespace

int main() {
  test_rwd_launch_assist_default_and_ramp();
  test_pad_turn_in_keeps_narrow_lock_armed();
  test_braking_downshifts_complete_sequentially();
  test_wheelspin_upshift_guard_and_abs_decel();
  test_miata_upgrade_tire_radius_and_aspect();
  if (g_failures > 0) {
    std::fprintf(stderr, "vehicle_parity_tests: %d failure(s)\n", g_failures);
    return 1;
  }
  std::printf("vehicle_parity_tests: all checks passed\n");
  return 0;
}
