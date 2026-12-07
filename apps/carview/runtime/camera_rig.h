// 6-Camera Driving Suite + 3D Cockpit DigitalGauge Mount + Active Aero / Brake Glow State.
// Pure math + drive::Vehicle interface (no Vulkan/SDL dependency; 100% headless-testable).
#pragma once

#include <array>
#include <cstdint>

#include "drive/vehicle.h"

namespace carview {

enum class DriveCameraMode : uint8_t {
  kChase = 0,
  kFarChase = 1,
  kHood = 2,
  kBumper = 3,
  kCockpit = 4,
  kOrbit = 5,
};

const char* drive_camera_mode_name(DriveCameraMode mode);

struct DriveCameraView {
  std::array<float, 3> eye{};
  std::array<float, 3> target{};
  float fovy_deg = 52.0f;
  float near_z = 0.25f;
  float far_z = 4500.0f;
  bool is_cockpit = false;
};

struct CockpitGaugeQuadPose {
  std::array<float, 3> bl{};
  std::array<float, 3> br{};
  std::array<float, 3> tr{};
  std::array<float, 3> tl{};
  std::array<float, 3> normal{};
};

struct VehicleVisualEffectsState {
  float active_aero_deploy = 0.0f;
  float brake_glow_front = 0.0f;
  float brake_glow_rear = 0.0f;
  bool brake_lights_on = false;
  bool reverse_lights_on = false;
  bool headlights_on = false;
};

class MultiGameCameraRig {
 public:
  MultiGameCameraRig() = default;

  void set_mode(DriveCameraMode mode);
  DriveCameraMode mode() const { return mode_; }
  void cycle_mode(int delta = 1);

  void add_orbit(float dyaw, float dpitch, float dzoom = 0.0f);
  void set_look_back(bool active);
  void reset_smoothing(const drive::Vehicle& vehicle);

  DriveCameraView update_and_evaluate(const drive::Vehicle& vehicle, float dt);

  static CockpitGaugeQuadPose compute_cockpit_gauge_quad(const drive::Vehicle& vehicle, float body_lift_y = 0.0f);

  static VehicleVisualEffectsState update_vehicle_effects(const VehicleVisualEffectsState& prev,
                                                          const drive::Vehicle& vehicle, float brake_temp_front_c,
                                                          float brake_temp_rear_c, float hour_of_day, float dt);

 private:
  void step_smoothing(const drive::Vehicle& vehicle, float car_yaw, float speed_mps, float speed_kmh, float clamped_dt);

  DriveCameraMode mode_ = DriveCameraMode::kChase;
  bool look_back_ = false;
  bool initialized_ = false;

  float smooth_yaw_ = 0.0f;
  float smooth_yaw_vel_ = 0.0f;
  float smooth_speed_fov_ = 0.0f;
  float smooth_long_g_ = 0.0f;
  float smooth_lat_g_ = 0.0f;
  float prev_speed_mps_ = 0.0f;

  float orbit_yaw_ = 0.55f;
  float orbit_pitch_ = 0.24f;
  float orbit_distance_ = 5.4f;
};

}  // namespace carview
