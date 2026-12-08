#include "freeroam/board_smash.h"

#include <algorithm>
#include <cmath>

namespace freeroam {

BoardHitBox make_board_hitbox_from_yaw(double x, double y, double z, double yaw_rad, double half_width,
                                       double half_depth, double height_tolerance) {
  BoardHitBox box{};
  box.x = x;
  box.y = y;
  box.z = z;
  const double cy = std::cos(yaw_rad);
  const double sy = std::sin(yaw_rad);
  box.x_axis = {cy, -sy};
  box.z_axis = {sy, cy};
  box.half_width = half_width;
  box.half_depth = half_depth;
  box.height_tolerance = height_tolerance;
  return box;
}

bool test_board_obb_hit(const SweptCarFootprint& car, const BoardHitBox& board, double min_break_speed_mps) {
  if (std::fabs(car.speed_mps) <= min_break_speed_mps) return false;
  if (std::fabs(board.y - car.y) > board.height_tolerance) return false;

  const double fl = std::hypot(car.forward_x, car.forward_z);
  const double fx = (fl > 1e-6) ? (car.forward_x / fl) : 0.0;
  const double fz = (fl > 1e-6) ? (car.forward_z / fl) : 1.0;
  // Right axis in game frame (+Y up, +Z forward): right = (fz, -fx).
  const double rx = fz;
  const double rz = -fx;

  // Extend car footprint backward along its travel direction so fast vehicles
  // cannot tunnel through thin boards between simulation ticks.
  const double sweep = std::clamp(car.moved_m, 0.0, 6.0);
  const double travel_sign = (car.speed_mps >= 0.0) ? 1.0 : -1.0;
  const double car_cx = car.x - fx * (0.5 * sweep * travel_sign);
  const double car_cz = car.z - fz * (0.5 * sweep * travel_sign);
  const double car_hl = std::max(0.5, car.half_length) + 0.5 * sweep;
  const double car_hw = std::max(0.4, car.half_width);
  const double board_hw = std::max(0.25, board.half_width);
  const double board_hd = std::max(0.15, board.half_depth);

  const double dx = board.x - car_cx;
  const double dz = board.z - car_cz;
  const double max_r = car_hl + car_hw + board_hw + 1.0;
  if (dx * dx + dz * dz > max_r * max_r) return false;

  double sx_x = board.x_axis[0];
  double sx_z = board.x_axis[1];
  const double sxl = std::hypot(sx_x, sx_z);
  if (sxl > 1e-4) {
    sx_x /= sxl;
    sx_z /= sxl;
  } else {
    sx_x = 1.0;
    sx_z = 0.0;
  }
  double sz_x = board.z_axis[0];
  double sz_z = board.z_axis[1];
  const double dot_xz = sz_x * sx_x + sz_z * sx_z;
  sz_x -= dot_xz * sx_x;
  sz_z -= dot_xz * sx_z;
  const double szl = std::hypot(sz_x, sz_z);
  if (szl > 1e-4) {
    sz_x /= szl;
    sz_z /= szl;
  } else {
    sz_x = -sx_z;
    sz_z = sx_x;
  }

  auto separated = [&](double ax, double az) {
    const double dist = std::fabs(dx * ax + dz * az);
    const double r_car = car_hl * std::fabs(fx * ax + fz * az) + car_hw * std::fabs(rx * ax + rz * az);
    const double r_board = board_hw * std::fabs(sx_x * ax + sx_z * az) + board_hd * std::fabs(sz_x * ax + sz_z * az);
    return dist > r_car + r_board;
  };
  return !separated(fx, fz) && !separated(rx, rz) && !separated(sx_x, sx_z) && !separated(sz_x, sz_z);
}

std::array<double, 3> compute_board_break_impulse(const std::array<double, 3>& car_vel_mps, double car_mass_kg,
                                                  double board_mass_kg) {
  const double planar_spd = std::hypot(car_vel_mps[0], car_vel_mps[2]);
  if (planar_spd <= 0.3 || board_mass_kg <= 0.0) return {0.0, 0.0, 0.0};
  const double mass = std::max(500.0, car_mass_kg);
  const double decel = std::clamp(board_mass_kg / (mass + board_mass_kg), 0.005, 0.035);
  return {-car_vel_mps[0] * decel * mass, 0.0, -car_vel_mps[2] * decel * mass};
}

}  // namespace freeroam
