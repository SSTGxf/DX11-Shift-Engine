// Shared FH1-derived physical Bonus Board / Discount Sign swept-OBB collision
// and break-deceleration impulse helpers used across FH1 and FH2.
#pragma once

#include <array>

namespace freeroam {

constexpr double kDefaultBoardBreakSpeedMps = 0.1;
constexpr double kDefaultBoardHalfWidthM = 2.05;
constexpr double kDefaultBoardHalfDepthM = 0.45;
constexpr double kDefaultBoardHeightToleranceM = 3.5;
constexpr double kDefaultBoardMassKg = 20.0;

struct BoardHitBox {
  double x = 0.0;
  double y = 0.0;
  double z = 0.0;
  std::array<double, 2> x_axis{1.0, 0.0};  // horizontal width axis in XZ
  std::array<double, 2> z_axis{0.0, 1.0};  // horizontal thickness axis in XZ
  double half_width = kDefaultBoardHalfWidthM;
  double half_depth = kDefaultBoardHalfDepthM;
  double height_tolerance = kDefaultBoardHeightToleranceM;
};

struct SweptCarFootprint {
  double x = 0.0;
  double y = 0.0;
  double z = 0.0;
  double forward_x = 0.0;
  double forward_z = 1.0;
  double half_width = 0.9;
  double half_length = 2.2;
  double speed_mps = 0.0;
  double moved_m = 0.0;
};

BoardHitBox make_board_hitbox_from_yaw(double x, double y, double z, double yaw_rad,
                                       double half_width = kDefaultBoardHalfWidthM,
                                       double half_depth = kDefaultBoardHalfDepthM,
                                       double height_tolerance = kDefaultBoardHeightToleranceM);

// 2D XZ swept OBB-vs-OBB overlap test with vertical height tolerance.
bool test_board_obb_hit(const SweptCarFootprint& car, const BoardHitBox& board,
                        double min_break_speed_mps = kDefaultBoardBreakSpeedMps);

// Linear deceleration impulse (N*s) imparted to the car upon smashing a sign/board.
std::array<double, 3> compute_board_break_impulse(const std::array<double, 3>& car_vel_mps, double car_mass_kg,
                                                  double board_mass_kg = kDefaultBoardMassKg);

}  // namespace freeroam
