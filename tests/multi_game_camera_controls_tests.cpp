// Synthetic unit tests for Pillar 2B: MultiGameInputHost, analog steering curve,
// 6-camera MultiGameCameraRig, 3D CockpitGaugeQuadPose, and active aero / brake glow.
#include <cmath>
#include <cstdio>

#include <SDL3/SDL.h>

#include "drive/vehicle.h"
#include "multi_game_cameras.h"
#include "multi_game_controls.h"

namespace {

int g_fail = 0;

void check(bool cond, const char* msg) {
  if (!cond) {
    std::fprintf(stderr, "FAIL: %s\n", msg);
    ++g_fail;
  }
}

}  // namespace

int main() {
  using namespace carview;

  // 1. Analog steering deadzone, monotonicity, symmetry, and high-speed attenuation.
  check(shape_analog_steer(0.0f, 0.0) == 0.0f, "zero input -> zero steer");
  check(shape_analog_steer(0.05f, 10.0) == 0.0f, "inside deadzone -> zero steer");
  check(shape_analog_steer(-0.07f, 10.0) == 0.0f, "negative inside deadzone -> zero steer");
  const float low_s = shape_analog_steer(0.6f, 5.0);
  const float high_s = shape_analog_steer(0.6f, 70.0);
  check(low_s > 0.1f && low_s < 1.0f, "mid-stick low speed positive steer");
  check(high_s > 0.0f && high_s < low_s, "high speed attenuates steering sensitivity");
  check(std::fabs(shape_analog_steer(-0.6f, 25.0) + shape_analog_steer(0.6f, 25.0)) < 1e-5f,
        "steering curve is odd-symmetric");

  // 2. Event mapping (keyboard, gamepad buttons, mouse orbit/zoom).
  MultiGameInputHost input;
  MultiGameControlActions act{};
  SDL_Event ev{};
  ev.type = SDL_EVENT_KEY_DOWN;
  ev.key.scancode = SDL_SCANCODE_C;
  input.handle_event(ev, act);
  check(act.cycle_camera, "C cycles camera");

  ev.key.scancode = SDL_SCANCODE_5;
  input.handle_event(ev, act);
  check(act.direct_camera == 4, "key 5 selects cockpit camera (index 4)");

  ev.key.scancode = SDL_SCANCODE_R;
  input.handle_event(ev, act);
  check(act.next_radio, "R triggers next radio");

  ev.key.scancode = SDL_SCANCODE_M;
  input.handle_event(ev, act);
  check(act.toggle_mute, "M toggles mute");

  ev.key.scancode = SDL_SCANCODE_RIGHTBRACKET;
  input.handle_event(ev, act);
  check(act.hot_swap_car_delta == 1, "] increments car hot-swap");

  ev.type = SDL_EVENT_GAMEPAD_BUTTON_DOWN;
  ev.gbutton.button = SDL_GAMEPAD_BUTTON_NORTH;
  act.cycle_camera = false;
  input.handle_event(ev, act);
  check(act.cycle_camera, "gamepad Y/North cycles camera");

  // 3. 6-camera rig across all modes + look-back + cockpit 3D DigitalGauge quad.
  drive::CarParams params{};
  drive::Vehicle veh(params);
  drive::FlatGround ground(0.0);
  veh.reset({10.0, 0.25, 20.0}, 0.4);
  veh.settle_on_ground(ground);

  MultiGameCameraRig rig;
  rig.reset_smoothing(veh);
  for (int m = 0; m < 6; ++m) {
    rig.set_mode(static_cast<DriveCameraMode>(m));
    const auto view = rig.update_and_evaluate(veh, 1.0f / 60.0f);
    check(std::isfinite(view.eye[0]) && std::isfinite(view.eye[1]) && std::isfinite(view.eye[2]),
          "camera eye finite across all 6 modes");
    check(view.fovy_deg >= 35.0f && view.fovy_deg <= 80.0f, "camera fovy in valid range");
    check(view.is_cockpit == (m == int(DriveCameraMode::kCockpit)), "is_cockpit set only in cockpit mode");
  }

  rig.set_mode(DriveCameraMode::kChase);
  const auto fwd_view = rig.update_and_evaluate(veh, 1.0f / 60.0f);
  rig.set_look_back(true);
  const auto back_view = rig.update_and_evaluate(veh, 1.0f / 60.0f);
  const float d_fb = std::hypot(fwd_view.eye[0] - back_view.eye[0], fwd_view.eye[2] - back_view.eye[2]);
  check(d_fb > 4.0f, "look-back flips chase camera to front looking back");

  const auto quad = MultiGameCameraRig::compute_cockpit_gauge_quad(veh, 0.1f);
  const float qw = std::hypot(quad.br[0] - quad.bl[0], quad.br[2] - quad.bl[2]);
  const float qh = std::fabs(quad.tl[1] - quad.bl[1]);
  check(qw > 0.15f && qw < 0.65f, "cockpit gauge quad width realistic");
  check(qh > 0.06f && qh < 0.35f, "cockpit gauge quad height realistic");

  // 4. Active aero, brake rotor thermal glow, and night headlights.
  VehicleVisualEffectsState fx{};
  fx = MultiGameCameraRig::update_vehicle_effects(fx, veh, 580.0f, 490.0f, 21.5f, 0.5f);
  check(fx.brake_glow_front > 0.3f, "hot front brake rotor produces glow");
  check(fx.headlights_on, "headlights turn on at 21:30");

  if (g_fail == 0) {
    std::printf("multi_game_camera_controls_tests: ALL PASSED\n");
  }
  return g_fail == 0 ? 0 : 1;
}
