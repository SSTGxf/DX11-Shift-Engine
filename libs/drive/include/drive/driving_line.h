// 3D Driving / Braking Line: modes Off / Braking Only / Full, 10-point
// speed-vs-deceleration table from the car's actual tyres/mass/brakes/aero,
// curvature corner speed, backward 1/75 s braking integration, +-5 m/s
// Yellow/Red/Green colour band, and 3D road ribbon mesh builder.
//
// Spec: SPEC-CAR-PHYSICS (docs/specs/CAR_PHYSICS.md, "3D Driving / Braking Line").
#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <vector>

#include "drive/ai_driver.h"
#include "drive/vehicle.h"

namespace drive {

// The engine's driving-line modes. Profile Main/SuggestedLine runs the other
// way (0 = Full, 1 = Braking Only, 2 = Off; SPEC_QUESTIONS Q71).
enum class DrivingLineMode : int {
  kOff = 0,
  kBrakingOnly = 1,
  kFull = 2,
};

struct DrivingLineColor {
  uint8_t r = 192;
  uint8_t g = 164;
  uint8_t b = 52;
  uint8_t a = 255;
};

// Exact RGBs from SPEC-CAR-PHYSICS "3D Driving / Braking Line".
inline constexpr DrivingLineColor kDrivingLineYellow{192, 164, 52, 255};
inline constexpr DrivingLineColor kDrivingLineRed{192, 39, 52, 255};
inline constexpr DrivingLineColor kDrivingLineGreen{44, 147, 44, 255};

// Evaluates the +-5.0 m/s colour band around v_target (t = clamp(|dv| * 0.2, 0, 1)).
DrivingLineColor driving_line_color(double v_target, double v_car, DrivingLineMode mode);

// 10-point speed-vs-deceleration & speed-vs-lateral capability table built at
// car init from CarParams using ai_capacity (6-pass load transfer, aero
// downforce/lift, drag, and realistic player ABS/pedal braking margin).
struct BrakingTable {
  static constexpr int kPoints = 10;
  static constexpr double kSpeedStepMps = 10.0;  // 0, 10, 20, ..., 90 m/s
  static constexpr double kBrakeSafetyMargin = 0.82;  // ABS cycling + brake ramp + pedal margin
  std::array<double, kPoints> decel_mps2{};      // positive braking decel (m/s^2)
  std::array<double, kPoints> lateral_mps2{};    // speed-dependent lateral capability (m/s^2)
  double lateral_mu = 1.0;                       // effective lateral grip at 20 m/s (mu_lat)

  static BrakingTable build(const CarParams& p);
  double decel_at(double speed_mps) const;
  double lateral_at(double speed_mps) const;
};

struct DrivingLineOptions {
  static constexpr double kGravity = 9.81;
  static constexpr double kBrakeStepS = 1.0 / 75.0;  // 0.0133333 s fixed step

  double behind_m = 0.0;
  double ahead_m = 175.0;
  double brake_lookahead_m = 340.0;
  double sample_step_m = 1.5;
  double half_width_m = 0.56;         // retail FH1 ~1.12 m ribbon width
  double lift_m = 0.065;              // crown-safe hover above road surface
  double max_speed_mps = 110.0;
  double safety_factor = 0.9;         // cornering safety factor (spec: 0.8..1.01, 0.9)
  double slope_curvature = 0.75;      // vertical crest/dip unloading factor (SPEC-RACE-AI)
  double brake_damage_scale = 1.0;    // live simulation brake damage factor (0.5..1.0)
  double grip_damage_scale = 1.0;     // live simulation tyre grip damage factor (0.5..1.0)
  double loop_length_m = 0.0;         // > 0 wraps closed-circuit distances modulo lap length
  double exit_accel_mps2 = 0.0;       // 0 = retail FH1 instant green unwind past apex
  double color_smooth_sigma_m = 0.0;  // 0 = crisp retail FH1 brake-here threshold
  double near_fade_start_m = 3.2;     // ahead of car center where ribbon fades in (clears front bumper)
  double near_fade_end_m = 8.0;       // ahead of car center where ribbon reaches full opacity
  double far_fade_m = 36.0;           // smooth fade-out distance at far horizon end
  bool fade_ends = true;
};

// Minimal jitter filter on car speed for driving-line colour evaluation:
// responsive in real time (~20 ms) so braking immediately unwinds red -> yellow -> green.
struct DrivingLineSmoother {
  double tau_up_s = 0.02;
  double tau_down_s = 0.02;
  double snap_delta_mps = 15.0;
  double speed_mps = 0.0;
  bool initialized = false;

  void reset() {
    speed_mps = 0.0;
    initialized = false;
  }

  double update(double raw_speed_mps, double dt_s);
};

struct DrivingLineSample {
  float x = 0.0f, y = 0.0f, z = 0.0f;
  float right_x = 1.0f, right_z = 0.0f;
  float tilt_dy = 0.0f;  // vertical slope per metre along right vector (for banked/cambered roads)
  float dist = 0.0f;
  float v_corner = 0.0f;
  float v_target = 0.0f;
  DrivingLineColor color{};
};

// Evaluates target speeds along the car's lookahead spline window via
// curvature corner speed + backward 1/75 s braking integration, and assigns
// per-sample colours for `mode`.
void build_driving_line(const RacingLine& line, const BrakingTable& table, double car_dist,
                        double car_speed, DrivingLineMode mode,
                        std::vector<DrivingLineSample>& out,
                        const DrivingLineOptions& opt = {});

// Assisted braking's target speed (Braking == 0; SPEC-CAR-PHYSICS
// "Auto-Brake", FEEL-14): the driving line's v_target at `car_dist`, from the
// car's own braking table, as the Braking Only line computes it. False when
// the line is too short to give one.
bool auto_brake_target(const RacingLine& line, const BrakingTable& table, double car_dist, double car_speed,
                       double& v_target);
// The same on a path that starts at the car (free roam: a GPS route or a
// road ahead), given as points in the game frame.
bool auto_brake_target_on_path(std::span<const float> x, std::span<const float> z, const BrakingTable& table,
                               double car_speed, double& v_target);

struct DrivingLineVertex {
  float x = 0.0f, y = 0.0f, z = 0.0f;
  float u = 0.0f, s = 0.0f;  // lateral u in {-1, +1}, continuous spline arc length s (m)
  uint8_t r = 255, g = 255, b = 255, a = 255;
};

// Converts ribbon samples into world-space triangles (3 vertices per triangle)
// lifted `lift_m` above the road surface.
void build_driving_line_mesh(const std::vector<DrivingLineSample>& samples, double half_width_m,
                             double lift_m, std::vector<DrivingLineVertex>& out_triangles);

}  // namespace drive
