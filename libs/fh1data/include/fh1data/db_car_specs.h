// Extended vehicle, body, engine, class, make, wheel, tire, and paint SQLite
// metadata loaders for FH1 gamedb.slt / TU4 / DLC merge databases.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

struct sqlite3;

namespace fh1 {

struct CarSteeringSpecs {
  float steer_max_angle = 0.0f;
  float steer_max_angle_filtered = 0.0f;
  float steer_max_ang_vel_turning = 0.0f;
  float steer_max_ang_vel_straighten = 0.0f;
  float steer_ang_vel_countersteer = 0.0f;
  float steer_ang_vel_dyn_find_peak = 0.0f;
  float steer_accel_time_to_max_rate = 0.0f;
  float steer_speed_sensitive_max_gees = 0.0f;
  float steer_speed_sensitive_min_max_angle = 0.0f;
  float steer_speed_sensitive_slow_speed = 0.0f;
  float steer_speed_sensitive_fast_speed = 0.0f;
  float steer_speed_sensitive_fast_rate_scale = 0.0f;
  float assists_tcs_slip_def_takeoff = 0.0f;
  float assists_tcs_slip_def_moving = 0.0f;
  int32_t auto_steer_override_id = 0;
  float fix_listing_rear_fric_scale = 0.0f;
  float fix_listing_norm_slip0 = 0.0f;
  float fix_listing_norm_slip1 = 0.0f;
  float fix_listing_steer_angle0 = 0.0f;
  float fix_listing_steer_angle1 = 0.0f;
};

struct CarAeroSpecs {
  float longitudinal_drag = 0.0f;
  float vertical_drag = 0.0f;
  float lateral_drag_front = 0.0f;
  float lateral_drag_rear = 0.0f;
  float forward_downforce_front = 0.0f;
  float forward_downforce_rear = 0.0f;
  float angle_zero_downforce = 0.0f;
  float wi_force_scale = 0.0f;
  bool tire_aero_hack_should_apply = false;
  float tire_aero_hack_min_spring_load = 0.0f;
  float tire_aero_hack_max_spring_load = 0.0f;
};

struct CarBenchmarkSpecs {
  float time_0_60_sec = 0.0f;
  float time_0_100_sec = 0.0f;
  float quarter_mile_time_sec = 0.0f;
  float quarter_mile_speed_mph = 0.0f;
  float top_speed_mph = 0.0f;
  float sim_peak_ang_vel = 0.0f;
  float sim_peak_torque_ang_vel = 0.0f;
  float sim_redline_ang_vel = 0.0f;
  float sim_time_to_60_mph = 0.0f;
  float sim_time_to_100_mph = 0.0f;
  float sim_time_quarter_mile = 0.0f;
  float sim_speed_quarter_mile = 0.0f;
  float sim_top_speed = 0.0f;
  float sim_brake_distance_60_mph = 0.0f;
  float sim_brake_distance_100_mph = 0.0f;
  float sim_lat_gees_60_mph = 0.0f;
  float sim_lat_gees_120_mph = 0.0f;
};

struct CarSpecRow {
  int32_t id = 0;
  int32_t car_type_id = 0;
  float car_class_modifier = 0.0f;
  int32_t family_model_id = 0;
  int32_t family_body_id = 0;
  int32_t family_special_id = 0;
  int32_t material_type_id = 0;
  int32_t powertrain_id = 0;
  float weight_distribution = 0.0f;
  int32_t num_gears = 0;
  int32_t tire_brand_id = 0;
  float base_rarity = 0.0f;
  int32_t speed_limiter_id = 0;
  int32_t ai_player_id = 0;
  float game_torque_scale = 1.0f;
  float game_drag_scale = 1.0f;
  std::string thumbnail;
  int32_t content_id = 0;
  bool is_purchased = false;
  bool is_arcade = false;
  bool is_installed = false;
  int32_t gauge_id = 0;
  int32_t engine_config_id = 0;
  int32_t region_id = 0;
  std::string make_name;
  std::string make_icon;
  int32_t cylinder_id = 0;
  int32_t aspiration_type_id = 0;
  float displacement = 0.0f;
  int32_t model_id = 0;
  bool is_car_experience_unlocked = false;
  bool has_car_experience = false;
  std::string specials;
  bool is_rentable = false;
  float off_road_engine_power_scale = 1.0f;
  float off_road_front_wheel_grip_scale = 1.0f;
  float off_road_rear_wheel_grip_scale = 1.0f;
  float off_road_tcs_full_effect_multiplier = 1.0f;
  bool is_camera_collidable = true;
  bool use_box_camera_collision = false;
  CarSteeringSpecs steering;
  CarAeroSpecs aero;
  CarBenchmarkSpecs benchmarks;
};

struct CarBodySpecRow {
  int32_t id = 0;
  float front_stock_ride_height = 0.0f;
  float rear_stock_ride_height = 0.0f;
  float wheelbase_center_x = 0.0f;
  float wheelbase_center_z = 0.0f;
  float bbox_min_x = 0.0f;
  float bbox_min_y = 0.0f;
  float bbox_min_z = 0.0f;
  float bbox_max_x = 0.0f;
  float bbox_max_y = 0.0f;
  float bbox_max_z = 0.0f;
};

struct EngineSpecRow {
  int32_t engine_id = 0;
  float engine_mass_kg = 0.0f;
  int32_t cylinder_id = 0;
  float compression = 0.0f;
  int32_t variable_timing_id = 0;
  int32_t aspiration_id_stock = 0;
  float stock_boost_bar = 0.0f;
  float moment_inertia = 0.0f;
  float gas_tank_size = 0.0f;
  float torque_steer_left_speed_scale = 1.0f;
  float torque_steer_right_speed_scale = 1.0f;
  float graphing_max_torque = 0.0f;
  float graphing_max_power = 0.0f;
  int32_t engine_rotation = 0;
  bool carbureted = false;
  bool diesel = false;
  bool rotary = false;
};

struct CarClassMetaRow {
  int32_t id = 0;
  std::string display_name;
  std::string description;
  std::string car_image_path;
  int32_t class_color = 0;
  int32_t secondary_color = 0;
  std::string badge_texture_path_prefix;
  int32_t career_min_eligible_pi = 0;
};

struct CarMakeMetaRow {
  int32_t id = 0;
  int32_t country_id = 0;
  std::string icon_path_light;
};

struct CountryMetaRow {
  int32_t country_id = 0;
  int32_t region_id = 0;
};

struct ComboColorMetaRow {
  int32_t id = 0;
  int32_t color_class_id = 0;
};

struct WheelMetaRow {
  int32_t id = 0;
  std::string type;
  int32_t lip = 0;
  int32_t center_cap = 0;
  int32_t logo = 0;
  std::string icon_path;
};

struct UpgradeTireCompoundMetaRow {
  int32_t id = 0;
  int32_t manufacturer_id = 0;
  int32_t price = 0;
  float mass_diff = 0.0f;
  float drag_scale = 1.0f;
  float wind_instability_scale = 1.0f;
};

struct DbCarSpecs {
  std::vector<CarSpecRow> cars;
  std::vector<CarBodySpecRow> car_bodies;
  std::vector<EngineSpecRow> engines;
  std::vector<CarClassMetaRow> car_classes;
  std::vector<CarMakeMetaRow> car_makes;
  std::vector<CountryMetaRow> countries;
  std::vector<ComboColorMetaRow> combo_colors;
  std::vector<WheelMetaRow> wheels;
  std::vector<UpgradeTireCompoundMetaRow> tire_compounds;

  void merge_from(const DbCarSpecs& overlay);
};

bool load_db_car_specs(sqlite3* db, DbCarSpecs& out, std::string* error = nullptr);
const CarSpecRow* find_car_spec_by_id(const DbCarSpecs& specs, int32_t car_id);
const EngineSpecRow* find_engine_spec_by_id(const DbCarSpecs& specs, int32_t engine_id);

}  // namespace fh1
