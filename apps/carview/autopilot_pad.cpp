#include "autopilot_pad.h"

#include <algorithm>
#include <cmath>

namespace carview {
namespace {

constexpr double kPi = 3.14159265358979323846;

double wrap_angle_rad(double a) {
  while (a > kPi) a -= 2.0 * kPi;
  while (a < -kPi) a += 2.0 * kPi;
  return a;
}

}  // namespace

void AutopilotPad::set_route(std::vector<AutopilotWaypoint> waypoints) {
  waypoints_ = std::move(waypoints);
  reset();
}

void AutopilotPad::set_straight_corridor(double start_x, double start_z, double heading_rad, double length_m,
                                         double target_kmh) {
  waypoints_.clear();
  const double step_m = 25.0;
  const int count = std::max(2, static_cast<int>(std::ceil(std::max(50.0, length_m) / step_m)) + 1);
  const double fx = std::sin(heading_rad);
  const double fz = std::cos(heading_rad);
  waypoints_.reserve(static_cast<size_t>(count));
  for (int i = 0; i < count; ++i) {
    const double d = double(i) * step_m;
    waypoints_.push_back(AutopilotWaypoint{start_x + fx * d, start_z + fz * d, target_kmh});
  }
  reset();
}

void AutopilotPad::reset() {
  cursor_ = 0;
  speed_integral_ = 0.0;
  smoothed_steer_ = 0.0;
}

bool AutopilotPad::route_completed(const AutopilotVehiclePose& pose, double arrival_radius_m) const {
  if (waypoints_.empty()) return true;
  if (cursor_ + 1u < waypoints_.size()) return false;
  const auto& last = waypoints_.back();
  return std::hypot(last.x - pose.x, last.z - pose.z) <= std::max(2.0, arrival_radius_m);
}

double AutopilotPad::advance_lookahead_target(const AutopilotVehiclePose& pose, double lookahead_m, double& out_tx,
                                              double& out_tz, double& out_target_kmh) {
  const size_t n = waypoints_.size();
  // Advance cursor monotonically along closest forward waypoint window.
  double best_d = 1e18;
  size_t best_idx = cursor_;
  const size_t search_end = std::min(n, cursor_ + 12u);
  for (size_t i = cursor_; i < search_end; ++i) {
    const double d = std::hypot(waypoints_[i].x - pose.x, waypoints_[i].z - pose.z);
    if (d < best_d) {
      best_d = d;
      best_idx = i;
    }
  }
  cursor_ = best_idx;

  // Compute perpendicular cross-track error against the active route segment.
  double cte = best_d;
  if (n >= 2u) {
    const size_t seg = (cursor_ + 1u < n) ? cursor_ : (n - 2u);
    const auto& a = waypoints_[seg];
    const auto& b = waypoints_[seg + 1u];
    const double sx = b.x - a.x;
    const double sz = b.z - a.z;
    const double slen = std::hypot(sx, sz);
    if (slen > 1e-4) {
      cte = std::fabs((pose.x - a.x) * sz - (pose.z - a.z) * sx) / slen;
    }
  }

  // Pick lookahead point at least `lookahead_m` ahead of `pose`.
  size_t aim = cursor_;
  while (aim + 1u < n && std::hypot(waypoints_[aim].x - pose.x, waypoints_[aim].z - pose.z) < lookahead_m) {
    ++aim;
  }
  out_tx = waypoints_[aim].x;
  out_tz = waypoints_[aim].z;
  out_target_kmh = waypoints_[aim].target_kmh;
  return cte;
}

Fh1TestGamepad AutopilotPad::compute_pad(const AutopilotVehiclePose& pose, double dt_s, AutopilotTelemetry* out_tel) {
  Fh1TestGamepad pad{};
  if (waypoints_.empty()) {
    pad.right_trigger = 160u;
    return pad;
  }

  const double speed_mps = std::max(0.0, pose.speed_mps);
  const double lookahead_m = std::clamp(6.0 + 0.32 * speed_mps, 6.0, 20.0);
  double tx = pose.x;
  double tz = pose.z + 20.0;
  double target_kmh = 95.0;
  const double cte = advance_lookahead_target(pose, lookahead_m, tx, tz, target_kmh);

  const double dx = tx - pose.x;
  const double dz = tz - pose.z;
  const double desired_heading = std::atan2(dx, dz);
  const double heading_err = wrap_angle_rad(desired_heading - pose.heading_rad);

  // Pure-Pursuit curvature command mapped onto normalized XInput left stick [-1..+1].
  const double dist = std::max(2.0, std::hypot(dx, dz));
  constexpr double kWheelbaseM = 2.65;
  constexpr double kMaxSteerRad = 0.42;
  const double curvature = (2.0 * std::sin(heading_err)) / dist;
  const double raw_steer = std::clamp(std::atan(curvature * kWheelbaseM) / kMaxSteerRad, -1.0, 1.0);
  const double alpha = std::clamp(dt_s * 18.0, 0.20, 1.0);
  smoothed_steer_ += alpha * (raw_steer - smoothed_steer_);

  // Cornering speed reduction proportional to heading error magnitude.
  const double corner_factor = std::clamp(1.0 - 0.55 * std::fabs(heading_err), 0.40, 1.0);
  const double target_mps = std::max(5.0, (target_kmh * corner_factor) / 3.6);
  const double spd_err = target_mps - speed_mps;
  speed_integral_ = std::clamp(speed_integral_ + spd_err * std::clamp(dt_s, 0.0, 0.05), -6.0, 6.0);
  const double accel_cmd = 0.22 * spd_err + 0.05 * speed_integral_;

  if (accel_cmd >= 0.0) {
    pad.right_trigger = static_cast<uint8_t>(std::clamp(std::lround(accel_cmd * 255.0), 0l, 255l));
    pad.left_trigger = 0u;
  } else {
    pad.right_trigger = 0u;
    pad.left_trigger = static_cast<uint8_t>(std::clamp(std::lround(-accel_cmd * 255.0), 0l, 255l));
  }
  pad.thumb_lx = static_cast<int16_t>(std::clamp(std::lround(smoothed_steer_ * 32767.0), -32767l, 32767l));

  if (out_tel) {
    out_tel->active_waypoint = cursor_;
    out_tel->cross_track_error_m = cte;
    out_tel->heading_error_rad = heading_err;
    out_tel->target_kmh = target_kmh * corner_factor;
  }
  return pad;
}

Fh1TestGamepad sample_raw_input_probe_pad(double elapsed_s) {
  Fh1TestGamepad pad{};
  if (elapsed_s < 2.0) {
    // 0..2s: Full WOT straight launch.
    pad.right_trigger = 255u;
  } else if (elapsed_s < 3.0) {
    // 2..3s: Coast off-throttle to measure aero + engine braking.
    pad.right_trigger = 0u;
  } else if (elapsed_s < 4.0) {
    // 3..4s: Steady 35% right steering input under moderate throttle.
    pad.right_trigger = 160u;
    pad.thumb_lx = 11468;
  } else {
    // 4s+: Full brake stop test.
    pad.left_trigger = 255u;
  }
  return pad;
}

}  // namespace carview
