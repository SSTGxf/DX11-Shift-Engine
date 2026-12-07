// Unit tests for Wave E FTUE v2 script parser, assertions, and AutopilotPad (FTUE-201).
#include <cmath>
#include <iostream>
#include <string>
#include <vector>

#include "autopilot_pad.h"
#include "ftue_script_runner.h"

namespace {

int g_failures = 0;

#define EXPECT(cond)                                                            \
  do {                                                                          \
    if (!(cond)) {                                                              \
      std::cerr << "FAIL [" << __FILE__ << ":" << __LINE__ << "]: " #cond "\n"; \
      ++g_failures;                                                             \
    }                                                                           \
  } while (0)

void test_ftue_script_parser_and_assertions() {
  const std::string text = R"(
# First-30-min FTUE v2 sample script
clock 60
wait_stage BootSplash timeout=10
press A hold=0.1
wait_screen title timeout=5
drive_route 350 speed_kmh=105 timeout=45
raw_input_probe 4.5
burst arrival 30
audio_tap arrival_live.wav 3.0
capture arrival_frame
assert_state stage == HuracanArrivalDrive
assert_state distance_m >= 280
assert_state credits >= 25000
stop
)";
  carview::FtueScript script{};
  std::string err;
  EXPECT(carview::parse_ftue_script(text, script, err));
  EXPECT(script.clock_hz == 60u);
  EXPECT(script.steps.size() == 12u);
  EXPECT(script.steps[0].kind == carview::FtueStepKind::kWaitStage);
  EXPECT(script.steps[3].kind == carview::FtueStepKind::kDriveRoute);
  EXPECT(std::fabs(script.steps[3].distance_m - 350.0) < 1e-3);
  EXPECT(std::fabs(script.steps[3].speed_kmh - 105.0) < 1e-3);
  EXPECT(script.steps[5].kind == carview::FtueStepKind::kBurst && script.steps[5].frames == 30u);

  // Invalid directive and removed self-faking shortcuts must fail cleanly.
  carview::FtueScript bad{};
  EXPECT(!carview::parse_ftue_script("bogus_cmd 123\n", bad, err));
  EXPECT(!err.empty());
  err.clear();
  EXPECT(!carview::parse_ftue_script("jump_stage HuracanArrivalDrive\n", bad, err));
  EXPECT(!err.empty());
  err.clear();
  EXPECT(!carview::parse_ftue_script("trigger_event bonus_board\n", bad, err));
  EXPECT(!err.empty());

  // Assertion evaluator (numeric + string + negative cases).
  carview::FtueRuntimeState st{};
  st.stage = "HuracanArrivalDrive";
  st.screen = "hud";
  st.active_car = "TOY_SupraRZ_98";
  st.distance_m = 312.5;
  st.credits = 40000;
  st.races_completed = 1;

  std::string det;
  EXPECT(carview::evaluate_ftue_assertion(st, "stage", "==", "huracanarrivaldrive", det));
  EXPECT(carview::evaluate_ftue_assertion(st, "active_car", "==", "TOY_SupraRZ_98", det));
  EXPECT(carview::evaluate_ftue_assertion(st, "distance_m", ">=", "280", det));
  EXPECT(carview::evaluate_ftue_assertion(st, "credits", ">", "25000", det));
  EXPECT(!carview::evaluate_ftue_assertion(st, "races_completed", ">=", "2", det));
  EXPECT(!carview::evaluate_ftue_assertion(st, "unknown_key", "==", "1", det));
}

void test_autopilot_pad_10km_curved_corridor() {
  // Build a gentle 10 km S-curve waypoint corridor and simulate a bicycle kinematic model at 60 Hz.
  std::vector<carview::AutopilotWaypoint> route;
  constexpr double kStepM = 25.0;
  constexpr int kPoints = 401;  // 10,000 m
  for (int i = 0; i < kPoints; ++i) {
    const double s = double(i) * kStepM;
    const double x = 85.0 * std::sin(s / 800.0);
    route.push_back(carview::AutopilotWaypoint{x, s, 100.0});
  }

  carview::AutopilotPad ap;
  ap.set_route(route);
  carview::AutopilotVehiclePose pose{0.0, 0.0, 0.0, 0.0};

  constexpr double dt = 1.0 / 60.0;
  double max_cte = 0.0;
  double peak_kmh = 0.0;
  constexpr double kWheelbase = 2.65;

  for (int tick = 0; tick < 60 * 480; ++tick) {
    carview::AutopilotTelemetry tel{};
    const auto pad = ap.compute_pad(pose, dt, &tel);
    max_cte = std::max(max_cte, tel.cross_track_error_m);

    const double thr = double(pad.right_trigger) / 255.0;
    const double brk = double(pad.left_trigger) / 255.0;
    const double steer_rad = (double(pad.thumb_lx) / 32767.0) * 0.42;
    const double accel = 6.5 * thr - 9.5 * brk - 0.0018 * pose.speed_mps * pose.speed_mps;
    pose.speed_mps = std::clamp(pose.speed_mps + accel * dt, 0.0, 45.0);
    pose.heading_rad += (pose.speed_mps / kWheelbase) * std::tan(steer_rad) * dt;
    pose.x += std::sin(pose.heading_rad) * pose.speed_mps * dt;
    pose.z += std::cos(pose.heading_rad) * pose.speed_mps * dt;
    peak_kmh = std::max(peak_kmh, pose.speed_mps * 3.6);
    if (ap.route_completed(pose, 25.0)) break;
  }

  EXPECT(ap.route_completed(pose, 25.0));
  EXPECT(max_cte < 3.5);
  EXPECT(peak_kmh > 85.0);

  // Raw open-loop input probe exercises launch -> coast -> steer -> brake.
  const auto p0 = carview::sample_raw_input_probe_pad(0.5);
  const auto p1 = carview::sample_raw_input_probe_pad(2.5);
  const auto p2 = carview::sample_raw_input_probe_pad(3.5);
  const auto p3 = carview::sample_raw_input_probe_pad(4.5);
  EXPECT(p0.right_trigger == 255u && p0.thumb_lx == 0);
  EXPECT(p1.right_trigger == 0u && p1.left_trigger == 0u);
  EXPECT(p2.thumb_lx > 8000 && p2.right_trigger > 100u);
  EXPECT(p3.left_trigger == 255u);
}

}  // namespace

int main() {
  test_ftue_script_parser_and_assertions();
  test_autopilot_pad_10km_curved_corridor();
  if (g_failures > 0) {
    std::cerr << g_failures << " test assertion(s) failed.\n";
    return 1;
  }
  std::cout << "fh2_ftue_runner_tests: all assertions passed.\n";
  return 0;
}
