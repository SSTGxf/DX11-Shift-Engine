// Extended FH1 `physics/surfaceTypes.xml` schema parser: surface categories,
// pairwise CategoryToCategoryParams collision matrix, CarWorldCollFricMods,
// and per-surface noise/torque/TCS/off-road/debug physics fields.
#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace fh1 {

struct SurfaceCategoryPair {
  std::string category0;
  std::string category1;
  float friction_coefficient = 0.5f;
  float low_speed_friction_coefficient = 0.0f;
  bool has_low_speed_friction = false;
  float elasticity = 0.1f;
  float friction_noise_freq_scale = 0.0f;
  float friction_noise_input0 = 0.0f;
  float friction_noise_input1 = 0.0f;
  float friction_noise_output_add0 = 0.0f;
  float friction_noise_output_add1 = 0.0f;
};

struct CarWorldCollFricMods {
  float car_up_axis_y0 = 0.0f;
  float car_up_axis_y1 = 1.0f;
  float friction_scale0 = 1.0f;
  float friction_scale1 = 1.0f;
  float car_damage_scalar = 1.0f;
  float chase_cam_spring_multiplier = 1.0f;
};

struct SurfaceNoiseParams {
  float norm_load_scale0 = 0.0f;
  float norm_load_scale1 = 0.0f;
  float norm_load_scale_torque0 = 0.0f;
  float norm_load_scale_torque1 = 0.0f;
  float rand_freq_min0 = 0.0f;
  float rand_freq_min1 = 0.0f;
  float rand_freq_max0 = 0.0f;
  float rand_freq_max1 = 0.0f;
  float rand_freq_speed_scale0 = 0.0f;
  float rand_freq_speed_scale1 = 0.0f;
  float speed_scale0 = 0.0f;
  float speed_scale1 = 0.0f;
  float speed_scale_torque0 = 0.0f;
  float speed_scale_torque1 = 0.0f;
  float torque_scale = 0.0f;
  float torque_vel = 0.0f;
};

struct SurfacePhysicsDetail {
  std::string name;
  std::string category;
  int32_t canonical_index = -1;
  bool defined = false;

  float heat_tire_scale = 1.0f;
  float minimum_arcade_grip_value = 0.0f;
  float off_road_wet_friction_scale = 1.0f;
  float off_road_wet_peak_sa = 12.0f;
  float steering_max_gees_multiplier = 1.0f;
  float chase_cam_spring_multiplier = 1.0f;
  float car_damage_scalar = 1.0f;

  // TCS & stability multipliers on off-road / low-grip surfaces.
  float tcs_full_effect_mult = 1.0f;
  float tcs_full_steer_slip_awd = 1.0f;
  float tcs_full_steer_slip_fwd = 1.0f;
  float tcs_full_steer_slip_rwd = 1.0f;

  // Lateral/longitudinal steering torque curve parameters.
  float lat_torque_scale0 = 1.0f;
  float lat_torque_scale1 = 1.0f;
  float lat_torque_scale_sa0 = 0.0f;
  float lat_torque_scale_sa1 = 0.0f;
  float torque_lateral_coeff0 = 0.0f;
  float torque_lateral_coeff1 = 0.0f;
  float torque_longitudinal_coeff0 = 0.0f;
  float torque_longitudinal_coeff1 = 0.0f;
  float torque_vel0 = 0.0f;
  float torque_vel1 = 0.0f;

  // Debug overlay RGBA tint.
  std::array<uint8_t, 4> debug_color{255, 255, 255, 255};
  SurfaceNoiseParams noise;
};

struct SurfacePhysicsTable {
  std::vector<std::string> surface_list;
  std::vector<std::string> categories;
  std::vector<SurfaceCategoryPair> category_pairs;
  CarWorldCollFricMods car_world_coll_mods;
  std::vector<SurfacePhysicsDetail> surfaces;
};

// Returns the canonical table of FH1 TU4 + Rally surface element names.
std::span<const std::string_view> canonical_fh1_surface_names();

// Returns the canonical index for a surface element name, or -1 if unknown.
int32_t find_canonical_fh1_surface_index(std::string_view name);

// Parses `physics/surfaceTypes.xml` categories, pairwise matrix, car-world
// friction modifiers, and per-surface extended physics definitions.
bool parse_surface_physics_table(std::string_view xml, SurfacePhysicsTable& out);

// Symmetric lookup in `table.category_pairs` for `(cat0, cat1)` or `(cat1, cat0)`.
const SurfaceCategoryPair* find_surface_category_pair(const SurfacePhysicsTable& table, std::string_view cat0,
                                                      std::string_view cat1);

}  // namespace fh1
