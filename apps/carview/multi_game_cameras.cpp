#include "multi_game_cameras.h"

#include <algorithm>
#include <cmath>

namespace carview {
namespace {

constexpr float kPi = 3.14159265358979323846f;
constexpr float kTwoPi = 2.0f * kPi;

float wrap_pi(float angle) {
  if (!std::isfinite(angle)) return 0.0f;
  angle = std::fmod(angle + kPi, kTwoPi);
  if (angle < 0.0f) angle += kTwoPi;
  return angle - kPi;
}

std::array<float, 3> to_f3(const drive::Vec3& v) {
  return {static_cast<float>(v.x), static_cast<float>(v.y), static_cast<float>(v.z)};
}

std::array<float, 3> add3(const std::array<float, 3>& a, const std::array<float, 3>& b) {
  return {a[0] + b[0], a[1] + b[1], a[2] + b[2]};
}

std::array<float, 3> mul3(const std::array<float, 3>& a, float s) {
  return {a[0] * s, a[1] * s, a[2] * s};
}

std::array<float, 3> normalize3(const std::array<float, 3>& v) {
  const float len = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
  if (len <= 1e-6f) return {0.0f, 0.0f, 1.0f};
  const float inv = 1.0f / len;
  return {v[0] * inv, v[1] * inv, v[2] * inv};
}

std::array<float, 3> body_to_world(const drive::Vec3& pos, const drive::Quat& rot, const std::array<float, 3>& local) {
  const drive::Vec3 rotated = drive::rotate(rot, {local[0], local[1], local[2]});
  return {
      static_cast<float>(pos.x + rotated.x),
      static_cast<float>(pos.y + rotated.y),
      static_cast<float>(pos.z + rotated.z),
  };
}

struct BodyDims {
  float width = 1.8f;
  float height = 1.3f;
  float length = 4.3f;
};

BodyDims clamped_body_dims(const drive::Vehicle& vehicle) {
  const drive::Vec3 s = vehicle.params().size;
  BodyDims d{};
  d.width = std::clamp(static_cast<float>(s.x), 1.4f, 2.4f);
  d.height = std::clamp(static_cast<float>(s.y), 1.0f, 2.1f);
  d.length = std::clamp(static_cast<float>(s.z), 3.2f, 5.8f);
  return d;
}

// Exact critically-damped spring step toward target 0 for error x and velocity v.
// Unconditionally stable for any dt >= 0 (including large headless steps).
void step_critical_spring(float& x, float& v, float omega, float dt) {
  if (dt <= 0.0f || omega <= 0.0f) return;
  const float e = std::exp(-omega * dt);
  const float c2 = v + omega * x;
  x = (x + c2 * dt) * e;
  v = (v - omega * c2 * dt) * e;
}

}  // namespace

const char* drive_camera_mode_name(DriveCameraMode mode) {
  switch (mode) {
    case DriveCameraMode::kChase: return "Chase";
    case DriveCameraMode::kFarChase: return "Far Chase";
    case DriveCameraMode::kHood: return "Hood";
    case DriveCameraMode::kBumper: return "Bumper";
    case DriveCameraMode::kCockpit: return "Cockpit";
    case DriveCameraMode::kOrbit: return "Orbit";
  }
  return "Chase";
}

void MultiGameCameraRig::set_mode(DriveCameraMode mode) {
  const int raw = static_cast<int>(mode);
  if (raw >= 0 && raw <= 5) {
    mode_ = mode;
  }
}

void MultiGameCameraRig::cycle_mode(int delta) {
  constexpr int kModeCount = 6;
  int idx = (static_cast<int>(mode_) + delta) % kModeCount;
  if (idx < 0) idx += kModeCount;
  mode_ = static_cast<DriveCameraMode>(idx);
}

void MultiGameCameraRig::add_orbit(float dyaw, float dpitch, float dzoom) {
  if (std::isfinite(dyaw)) orbit_yaw_ = wrap_pi(orbit_yaw_ + dyaw);
  if (std::isfinite(dpitch)) orbit_pitch_ = std::clamp(orbit_pitch_ + dpitch, 0.04f, 1.25f);
  if (std::isfinite(dzoom)) orbit_distance_ = std::clamp(orbit_distance_ + dzoom, 2.6f, 18.0f);
}

void MultiGameCameraRig::set_look_back(bool active) {
  look_back_ = active;
}

void MultiGameCameraRig::reset_smoothing(const drive::Vehicle& vehicle) {
  const drive::Vec3 fwd = drive::rotate(vehicle.orientation(), {0.0, 0.0, 1.0});
  smooth_yaw_ = std::atan2(static_cast<float>(fwd.x), static_cast<float>(fwd.z));
  smooth_yaw_vel_ = 0.0f;
  prev_speed_mps_ = static_cast<float>(vehicle.speed());
  const float speed_kmh = std::fabs(prev_speed_mps_) * 3.6f;
  const float speed_u = std::clamp(speed_kmh / 300.0f, 0.0f, 1.0f);
  smooth_speed_fov_ = speed_u * (0.40f + 0.60f * speed_u) * 9.0f;
  smooth_long_g_ = 0.0f;
  smooth_lat_g_ = 0.0f;
  initialized_ = true;
}

DriveCameraView MultiGameCameraRig::update_and_evaluate(const drive::Vehicle& vehicle, float dt) {
  if (!initialized_) {
    reset_smoothing(vehicle);
  }

  const float clamped_dt = (std::isfinite(dt) && dt > 0.0f) ? std::min(dt, 0.25f) : 0.0f;
  const drive::Vec3 pos = vehicle.position();
  const drive::Quat rot = vehicle.orientation();
  const drive::Vec3 fwd_d = drive::rotate(rot, {0.0, 0.0, 1.0});
  const drive::Vec3 right_d = drive::rotate(rot, {1.0, 0.0, 0.0});
  const drive::Vec3 up_d = drive::rotate(rot, {0.0, 1.0, 0.0});
  const std::array<float, 3> fwd = normalize3(to_f3(fwd_d));
  const std::array<float, 3> right = normalize3(to_f3(right_d));
  const std::array<float, 3> up = normalize3(to_f3(up_d));
  const BodyDims dims = clamped_body_dims(vehicle);

  const float speed_mps = static_cast<float>(vehicle.speed());
  const float abs_speed_mps = std::fabs(speed_mps);
  const float speed_kmh = abs_speed_mps * 3.6f;
  const float car_yaw = std::atan2(static_cast<float>(fwd_d.x), static_cast<float>(fwd_d.z));

  if (clamped_dt > 1e-5f) {
    // Critically damped yaw spring for Horizon chase/orbit follow.
    const float spring_mult = std::clamp(static_cast<float>(vehicle.surface_chase_cam_spring_mult()), 0.5f, 2.0f);
    const float base_omega = (mode_ == DriveCameraMode::kFarChase) ? 6.0f : 7.4f;
    const float omega = base_omega * std::sqrt(spring_mult);
    float yaw_err = wrap_pi(smooth_yaw_ - car_yaw);
    step_critical_spring(yaw_err, smooth_yaw_vel_, omega, clamped_dt);
    smooth_yaw_ = wrap_pi(car_yaw + yaw_err);

    // Smooth longitudinal & lateral g-forces for cockpit inertia & chase surge.
    const float raw_long_g = std::clamp((speed_mps - prev_speed_mps_) / (clamped_dt * 9.81f), -2.5f, 2.5f);
    const float raw_lat_g = std::clamp(static_cast<float>(vehicle.lateral_g()), -2.5f, 2.5f);
    const float g_alpha = 1.0f - std::exp(-clamped_dt / 0.12f);
    smooth_long_g_ += (raw_long_g - smooth_long_g_) * g_alpha;
    smooth_lat_g_ += (raw_lat_g - smooth_lat_g_) * g_alpha;
    prev_speed_mps_ = speed_mps;

    // Smooth Horizon speed-sense dynamic FOV kick (+0..+9 deg smoothly scaling up to 300 km/h).
    const float speed_u = std::clamp(speed_kmh / 300.0f, 0.0f, 1.0f);
    const float target_fov_boost = speed_u * (0.40f + 0.60f * speed_u) * 9.0f;
    const float fov_alpha = 1.0f - std::exp(-clamped_dt / 0.26f);
    smooth_speed_fov_ += (target_fov_boost - smooth_speed_fov_) * fov_alpha;
  }

  DriveCameraView view{};
  view.near_z = 0.25f;
  view.far_z = 4500.0f;
  view.is_cockpit = false;

  const std::array<float, 3> base = to_f3(pos);

  switch (mode_) {
    case DriveCameraMode::kChase:
    case DriveCameraMode::kFarChase: {
      const bool far_mode = (mode_ == DriveCameraMode::kFarChase);
      const float view_yaw = look_back_ ? wrap_pi(smooth_yaw_ + kPi) : smooth_yaw_;
      const std::array<float, 3> dir{std::sin(view_yaw), 0.0f, std::cos(view_yaw)};
      const std::array<float, 3> lat_dir{dir[2], 0.0f, -dir[0]};

      // Horizon spring-damped chase feel: gentle acceleration pull-back (+0..+0.38 m)
      // plus subtle high-speed setback & cornering sway.
      const float speed_pull = std::clamp(speed_kmh / 300.0f, 0.0f, 1.0f) * (far_mode ? 0.72f : 0.52f);
      const float accel_pull = std::clamp(smooth_long_g_ * (far_mode ? 0.38f : 0.32f), -0.22f, 0.38f);
      const float back =
          (far_mode ? (2.75f + 0.98f * dims.length) : (1.95f + 0.72f * dims.length)) + speed_pull + accel_pull;
      const float height = far_mode ? (1.05f + 1.02f * dims.height) : (0.78f + 0.78f * dims.height);
      const float sway = std::clamp(-smooth_lat_g_ * 0.14f, -0.35f, 0.35f);

      view.eye = {
          base[0] - dir[0] * back + lat_dir[0] * sway,
          base[1] + height,
          base[2] - dir[2] * back + lat_dir[2] * sway,
      };
      const float look_ahead = (far_mode ? 0.55f : 0.45f) * dims.length;
      view.target = {
          base[0] + dir[0] * look_ahead,
          base[1] + (far_mode ? 0.58f : 0.55f) * dims.height,
          base[2] + dir[2] * look_ahead,
      };
      view.fovy_deg = (far_mode ? 54.0f : 52.0f) + smooth_speed_fov_;
      view.near_z = 0.25f;
      break;
    }

    case DriveCameraMode::kHood: {
      const float bob_x = std::clamp(-smooth_lat_g_ * 0.020f, -0.03f, 0.03f);
      const float bob_y = std::clamp(-smooth_long_g_ * 0.012f, -0.02f, 0.02f);
      const float bob_z = std::clamp(-smooth_long_g_ * 0.025f, -0.04f, 0.04f);
      const std::array<float, 3> local_eye{
          bob_x,
          0.78f * dims.height + bob_y,
          (look_back_ ? -0.18f : 0.16f) * dims.length + bob_z,
      };
      view.eye = body_to_world(pos, rot, local_eye);

      const float pitch_bob = std::clamp(smooth_long_g_ * 0.015f, -0.035f, 0.035f);
      std::array<float, 3> look_dir = look_back_ ? mul3(fwd, -1.0f) : fwd;
      look_dir = normalize3(add3(look_dir, mul3(up, pitch_bob)));
      view.target = add3(view.eye, mul3(look_dir, 25.0f));
      view.fovy_deg = 58.0f + smooth_speed_fov_ * 0.72f;
      view.near_z = 0.12f;
      break;
    }

    case DriveCameraMode::kBumper: {
      const float bumper_y = std::max(0.42f, 0.38f * dims.height);
      const float bumper_z = look_back_ ? (-0.50f * dims.length - 0.08f) : (0.50f * dims.length + 0.08f);
      view.eye = body_to_world(pos, rot, {0.0f, bumper_y, bumper_z});

      const std::array<float, 3> look_dir = look_back_ ? mul3(fwd, -1.0f) : fwd;
      view.target = add3(view.eye, mul3(look_dir, 25.0f));
      view.fovy_deg = 62.0f + smooth_speed_fov_ * 0.80f;
      view.near_z = 0.10f;
      break;
    }

    case DriveCameraMode::kCockpit: {
      // LHD interior driver eye cleanly positioned over the dashboard & steering wheel
      // with subtle cornering head-roll and braking/acceleration pitch inertia.
      const float head_roll_x = std::clamp(-smooth_lat_g_ * 0.034f, -0.052f, 0.052f);
      const float head_roll_dip = -std::clamp(std::fabs(smooth_lat_g_) * 0.008f, 0.0f, 0.016f);
      const float brake_pitch_y = std::clamp(smooth_long_g_ * 0.014f, -0.026f, 0.018f);
      const float head_y = brake_pitch_y + head_roll_dip;
      const float head_z = std::clamp(-smooth_long_g_ * 0.038f, -0.055f, 0.060f);
      const std::array<float, 3> local_eye{
          -0.34f + head_roll_x,
          1.08f + head_y,
          -0.14f + head_z,
      };
      view.eye = body_to_world(pos, rot, local_eye);

      // Subtle braking nose-dive pitch inertia + apex-seeking cornering gaze through windshield.
      const float pitch_inertia = -0.020f + std::clamp(smooth_long_g_ * 0.022f, -0.045f, 0.030f);
      const float apex_yaw = look_back_ ? 0.0f : std::clamp(smooth_lat_g_ * 0.050f, -0.095f, 0.095f);
      std::array<float, 3> look_dir = look_back_ ? mul3(fwd, -1.0f) : fwd;
      look_dir = normalize3(add3(add3(look_dir, mul3(up, pitch_inertia)), mul3(right, apex_yaw)));
      view.target = add3(view.eye, mul3(look_dir, 22.0f));
      view.fovy_deg = 58.0f + smooth_speed_fov_ * 0.40f;
      view.near_z = 0.08f;
      view.is_cockpit = true;
      break;
    }

    case DriveCameraMode::kOrbit: {
      const float azimuth = wrap_pi(smooth_yaw_ + kPi + orbit_yaw_ + (look_back_ ? kPi : 0.0f));
      const float horiz = orbit_distance_ * std::cos(orbit_pitch_);
      const float vert = orbit_distance_ * std::sin(orbit_pitch_);
      view.target = {base[0], base[1] + 0.55f * dims.height, base[2]};
      view.eye = {
          view.target[0] + std::sin(azimuth) * horiz,
          std::max(base[1] + 0.25f, view.target[1] + vert),
          view.target[2] + std::cos(azimuth) * horiz,
      };
      view.fovy_deg = 48.0f;
      view.near_z = 0.20f;
      break;
    }
  }

  return view;
}

CockpitGaugeQuadPose MultiGameCameraRig::compute_cockpit_gauge_quad(const drive::Vehicle& vehicle, float body_lift_y) {
  const drive::Vec3 pos = vehicle.position();
  const drive::Quat rot = vehicle.orientation();

  // Place the 256x128 (2:1 aspect) interior DigitalGauge cluster directly ahead of the LHD driver's eye,
  // tilted ~14 degrees upward so its face normal points cleanly toward the driver.
  const std::array<float, 3> center_local{
      -0.34f,
      0.90f + body_lift_y,
      0.54f,
  };

  constexpr float kHalfW = 0.14f;  // 0.28 m wide
  constexpr float kHalfH = 0.07f;  // 0.14 m tall (exact 2:1 for 256x128 RTT)
  constexpr float kTiltRad = 0.2443461f;  // ~14 degrees
  const float ct = std::cos(kTiltRad);
  const float st = std::sin(kTiltRad);

  // Local basis in car frame (+X right, +Y up, +Z forward):
  // Driver faces +Z, so quad right = +X, quad up = (0, cos(t), sin(t)),
  // and outward normal pointing back toward driver = (0, sin(t), -cos(t)).
  const std::array<float, 3> right_local{kHalfW, 0.0f, 0.0f};
  const std::array<float, 3> up_local{0.0f, ct * kHalfH, st * kHalfH};
  const std::array<float, 3> normal_local{0.0f, st, -ct};

  const std::array<float, 3> bl_local = add3(add3(center_local, mul3(right_local, -1.0f)), mul3(up_local, -1.0f));
  const std::array<float, 3> br_local = add3(add3(center_local, right_local), mul3(up_local, -1.0f));
  const std::array<float, 3> tr_local = add3(add3(center_local, right_local), up_local);
  const std::array<float, 3> tl_local = add3(add3(center_local, mul3(right_local, -1.0f)), up_local);

  CockpitGaugeQuadPose quad{};
  quad.bl = body_to_world(pos, rot, bl_local);
  quad.br = body_to_world(pos, rot, br_local);
  quad.tr = body_to_world(pos, rot, tr_local);
  quad.tl = body_to_world(pos, rot, tl_local);
  quad.normal = normalize3(to_f3(drive::rotate(rot, {normal_local[0], normal_local[1], normal_local[2]})));
  return quad;
}

VehicleVisualEffectsState MultiGameCameraRig::update_vehicle_effects(const VehicleVisualEffectsState& prev,
                                                                     const drive::Vehicle& vehicle,
                                                                     float brake_temp_front_c, float brake_temp_rear_c,
                                                                     float hour_of_day, float dt) {
  const float clamped_dt = (std::isfinite(dt) && dt > 0.0f) ? std::min(dt, 0.25f) : 0.0f;
  const float speed_kmh = static_cast<float>(std::fabs(vehicle.speed()) * 3.6);

  float max_wheel_brake = 0.0f;
  for (const auto& w : vehicle.wheels()) {
    max_wheel_brake = std::max(max_wheel_brake, static_cast<float>(w.brake));
  }
  const float shaped_brake = std::clamp(static_cast<float>(vehicle.shaped_input().brake), 0.0f, 1.0f);
  const float effective_brake = std::max(shaped_brake, max_wheel_brake);

  // Active aero wing deployment: deploys smoothly above 110 km/h, plus aggressive airbrake boost under hard braking.
  float aero_target = 0.0f;
  if (speed_kmh > 110.0f) {
    aero_target = std::clamp((speed_kmh - 110.0f) / 110.0f, 0.0f, 1.0f) * 0.72f;
  }
  if (speed_kmh > 75.0f && effective_brake > 0.35f) {
    const float brake_t = std::clamp((effective_brake - 0.35f) / 0.45f, 0.0f, 1.0f);
    const float speed_t = std::clamp((speed_kmh - 75.0f) / 45.0f, 0.0f, 1.0f);
    aero_target = std::max(aero_target, 0.45f + 0.55f * brake_t * speed_t);
  }
  aero_target = std::clamp(aero_target, 0.0f, 1.0f);

  const float aero_rate = (aero_target > prev.active_aero_deploy) ? 4.0f : 1.5f;
  const float aero_alpha = clamped_dt > 0.0f ? (1.0f - std::exp(-aero_rate * clamped_dt)) : 1.0f;

  // Brake rotor glow: combines thermal rotor temperature (visible glow starting ~320 C to peak ~780 C)
  // with kinetic hard-braking heat flash at high speeds.
  const float thermal_front =
      std::isfinite(brake_temp_front_c) ? std::clamp((brake_temp_front_c - 320.0f) / 460.0f, 0.0f, 1.0f) : 0.0f;
  const float thermal_rear =
      std::isfinite(brake_temp_rear_c) ? std::clamp((brake_temp_rear_c - 320.0f) / 460.0f, 0.0f, 1.0f) : 0.0f;
  const float kinetic_brake =
      std::clamp(effective_brake * std::clamp((speed_kmh - 50.0f) / 140.0f, 0.0f, 1.0f), 0.0f, 1.0f);
  const float target_front_glow = std::clamp(std::max(thermal_front, kinetic_brake * 0.55f), 0.0f, 1.0f);
  const float target_rear_glow = std::clamp(std::max(thermal_rear, kinetic_brake * 0.35f), 0.0f, 1.0f);

  auto step_glow = [clamped_dt](float current, float target) {
    const float rate = (target > current) ? 3.5f : 0.45f;
    const float alpha = clamped_dt > 0.0f ? (1.0f - std::exp(-rate * clamped_dt)) : 1.0f;
    return std::clamp(current + (target - current) * alpha, 0.0f, 1.0f);
  };

  float wrapped_hour = std::isfinite(hour_of_day) ? std::fmod(hour_of_day + 24.0f, 24.0f) : 12.0f;

  VehicleVisualEffectsState out{};
  out.active_aero_deploy =
      std::clamp(prev.active_aero_deploy + (aero_target - prev.active_aero_deploy) * aero_alpha, 0.0f, 1.0f);
  out.brake_glow_front = step_glow(prev.brake_glow_front, target_front_glow);
  out.brake_glow_rear = step_glow(prev.brake_glow_rear, target_rear_glow);
  out.brake_lights_on = (effective_brake > 0.05f) || vehicle.rest_hold() || vehicle.shaped_input().handbrake ||
                        (speed_kmh < 1.5f && vehicle.applied_throttle() < 0.02);
  out.reverse_lights_on = (vehicle.gear() < 0);
  out.headlights_on = (wrapped_hour < 6.5f) || (wrapped_hour >= 18.5f);
  return out;
}

}  // namespace carview
