// CarParams from a stock car's database rows and PhysicsSettings.ini
// (cars/physics.h), by SPEC-CAR-PHYSICS items 4 to 6. The wheel geometry
// comes from the bake (from_bake.h) when there is one, else from
// Data_CarBody and the tyre sizes (geometry_from_physics).
#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <map>
#include <span>
#include <string>
#include <vector>

#include "cars/bake_format.h"
#include "cars/physics.h"
#include "drive/damage.h"
#include "drive/vehicle.h"

namespace drive {

// The wheel centres and radii from Data_CarBody (ModelWheelbase, the outer
// tracks) and Data_Car's tyre sizes: the axles at z = +-wheelbase / 2, the
// wheels standing on y = 0 at their outer radius.
void geometry_from_physics(const cars::CarPhysics& car, CarParams& p);

// Everything but the geometry, which must already be in `p` (the centre of
// mass is placed between its axles). `notes` gets what had to fall back.
void apply_physics(const cars::CarPhysics& car, const cars::PhysicsSettings& settings, CarParams& p,
                   std::vector<std::string>* notes = nullptr);

// The sidewall factor for a tyre of this width (mm) and aspect
// (SPEC-CAR-PHYSICS, Curves: SidewallScalePeakSA).
double sidewall_stretch(double width_mm, double aspect, const cars::PhysicsSettings& settings);

// A baked car's parameters: the bake's geometry, then the physics rows
// carbake wrote beside it (<bake>/cars/<media name>.physics.txt) when they
// are there, or directly from the game disc (gamedb.slt + media/physics.zip)
// when set_disc_physics_root() has been configured. Without either, the car
// is the synthetic one; `notes` says so.
CarParams params_for_baked_car(const cars::bake::CarInfo& car, const std::filesystem::path& bake_dir,
                               std::vector<std::string>* notes = nullptr);

// Configures the fallback game disc root (and optional state root for v4/DLC)
// used for zero-bake in-memory physics loading when .physics.txt files are
// absent. Thread-safe.
void set_disc_physics_root(const std::filesystem::path& game_root, const std::filesystem::path& state_root = {});

// Loads a stock car's CarPhysics rows and game-wide PhysicsSettings directly
// from the configured disc root (cached in memory per car). Thread-safe.
bool load_disc_car_physics(int64_t car_id, const std::string& media_name, cars::CarPhysics& out_car,
                           cars::PhysicsSettings& out_settings, std::string* error = nullptr);

// gamedb.slt's List_DamageModDef rows from the configured disc root, by
// DamageModName into `out` (DamagePart order; rows not found keep their
// value). Thread-safe.
bool load_disc_damage_mod_defs(std::array<DamageModDef, kDamagePartCount>& out, std::string* error = nullptr);

// Loads the cached game-wide PhysicsSettings from media/physics.zip. Thread-safe.
bool load_disc_physics_settings(cars::PhysicsSettings& out_settings, std::string* error = nullptr);

// Player car-tuning sliders matching Career_Garage.Tuning_* (35 values).
// A negative value (default -1.0) means stock / unmodified; non-negative or
// signed alignment values apply when tuned.
struct CarTune {
  double front_tire_pressure_psi = -1.0;  // 15..55 PSI (default ~30)
  double rear_tire_pressure_psi = -1.0;
  double final_drive = -1.0;                                    // ratio (e.g. 2.2..6.1)
  std::array<double, 8> gears{-1, -1, -1, -1, -1, -1, -1, -1};  // ratios per gear 1..8
  // Alignment (degrees); sentinel < -90 means stock.
  double front_camber_deg = -100.0;  // -5.0..+5.0 deg
  double rear_camber_deg = -100.0;
  double front_toe_deg = -100.0;  // -5.0..+5.0 deg
  double rear_toe_deg = -100.0;
  double front_caster_deg = -100.0;  // 1.0..7.0 deg
  // Anti-roll bars, springs, ride height, damping: normalized [0..1] across DB Min..Max
  // (-1.0 = stock Def*).
  double front_arb = -1.0;
  double rear_arb = -1.0;
  double front_spring = -1.0;
  double rear_spring = -1.0;
  double front_ride_height = -1.0;  // [0..1] MinRideHeight..MaxRideHeight
  double rear_ride_height = -1.0;
  double front_rebound = -1.0;  // [0..1] MinDampenReboundRate..MaxDampenReboundRate
  double rear_rebound = -1.0;
  double front_bump = -1.0;  // [0..1] MinDampenBumpRate..MaxDampenBumpRate
  double rear_bump = -1.0;
  // Aero downforce sliders [0..1] (Drag0..Drag1, Downforce0..Downforce1).
  double front_downforce = -1.0;
  double rear_downforce = -1.0;
  // Brakes: balance [0..1] (0 = rear, 1 = front), pressure [0..2] (1.0 = 100%).
  double brake_balance = -1.0;
  double brake_pressure = -1.0;
  // Differential lock percentages [0..1] (0..100%), center split [0..1] (0 = front, 1 = rear).
  double front_diff_accel = -1.0;
  double front_diff_decel = -1.0;
  double rear_diff_accel = -1.0;
  double rear_diff_decel = -1.0;
  double center_diff_split = -1.0;

  bool is_default() const;
};

// Applies non-default CarTune sliders onto `p` using the bounds in `car`.
void apply_tune(const CarTune& tune, const cars::CarPhysics& car, CarParams& p);

// The same car with other rows (its fitted parts, SPEC-GARAGE-UPGRADES):
// the bake's geometry and the PhysicsSettings the bake wrote, `rows` for
// the rest. Without the bake's physics file, the synthetic car.
CarParams params_for_fitted_car(const cars::bake::CarInfo& car, const std::filesystem::path& bake_dir,
                                const cars::CarPhysics& rows, std::vector<std::string>* notes = nullptr,
                                const CarTune* tune = nullptr);

// Alias for car-local collision spheres parsed from retail `<car>_maxdata.xml`.
using CarCollisionSphere = CarParams::CollSphere;

// Lightweight, header-self-contained catalog/database physics row input for
// building true per-car CarParams directly from VFS/gamedb.slt data without
// coupling libs/drive to shift_catalog or requiring filesystem bake files.
struct PhysicsRowInput {
  enum class Drivetrain : uint8_t {
    kFwd = 0,
    kRwd = 1,
    kAwd = 2,
  };

  enum class Aspiration : uint8_t {
    kNatural = 0,
    kTurbo = 1,
    kSupercharged = 2,
  };

  // Optional identity metadata (for diagnostics / notes).
  int64_t car_id = 0;
  std::string car_media_name;

  // Engine (stock or upgraded).
  double peak_torque_nm = 0.0;        // rated peak engine torque (N*m); <= 0 derives from peak_power_kw
  double peak_power_kw = 0.0;         // rated peak engine power (kW); <= 0 derives from peak_torque_nm
  double idle_rpm = 850.0;            // stall/idle RPM
  double redline_rpm = 7000.0;        // redline RPM
  double rev_limit_rpm = 0.0;         // <= redline_rpm derives redline + 350 RPM
  double torque_curve_max_rpm = 0.0;  // <= redline_rpm derives from rev_limit_rpm
  std::vector<double> torque_curve;  // optional normalized torque samples [0..1]; empty synthesizes power-matched curve
  Aspiration aspiration = Aspiration::kNatural;
  double boost_max_scale = 1.0;  // forced-induction peak boost scale (> 1.0); <= 1.0 uses default for aspiration
  int cylinders = 4;             // cylinder count (influences engine inertia & torque curve shape)
  double engine_inertia = 0.0;   // kg*m^2 (engine + flywheel); <= 0 derives from cylinders/torque
  double engine_braking = 0.0;   // N*m closed-throttle braking; <= 0 derives from peak_torque_nm

  // Mass, weight distribution, centre of gravity & body geometry.
  double mass_kg = 1400.0;
  double weight_dist_front = 0.52;                           // front axle static weight share [0.25..0.75]
  double cog_height_m = 0.48;                                // centre of gravity height above ground (m)
  double cog_left_right = 0.50;                              // lateral CoG balance (0.5 = centred)
  double wheelbase_m = 2.65;                                 // axle-to-axle distance (m)
  double front_track_m = 1.56;                               // front wheel-centre track width (m)
  double rear_track_m = 1.56;                                // rear wheel-centre track width (m)
  std::array<float, 3> body_half_extents{0.0f, 0.0f, 0.0f};  // optional OBB half-extents (hx, hy, hz) in m

  // Front & rear tyres + compound grip scales.
  double front_tyre_width_mm = 225.0;
  double front_tyre_aspect = 45.0;
  double front_rim_diameter_in = 17.0;
  double rear_tyre_width_mm = 225.0;
  double rear_tyre_aspect = 45.0;
  double rear_rim_diameter_in = 17.0;
  double tyre_grip_scale = 1.0;   // compound-level grip multiplier (TireMod_FrictionScale)
  double front_grip_scale = 1.0;  // optional front-axle friction scale
  double rear_grip_scale = 1.0;   // optional rear-axle friction scale

  // Transmission (up to 8 forward gears) & drivetrain.
  int num_gears = 6;  // forward gear count [1..8]
  std::array<double, 8> gear_ratios{3.30, 2.13, 1.55, 1.21, 1.00, 0.82, 0.0, 0.0};
  double reverse_gear = 3.40;  // reverse ratio magnitude
  double final_drive = 3.70;
  double gear_shift_time = 0.0;  // s; <= 0 derives from gearbox (faster for 7/8-speed)
  Drivetrain drivetrain = Drivetrain::kRwd;
  double awd_rear_split = 0.65;   // AWD rear torque share [0..1]
  double front_lsd_accel = -1.0;  // N*m; < 0 uses drivetrain default
  double front_lsd_decel = -1.0;
  double rear_lsd_accel = -1.0;
  double rear_lsd_decel = -1.0;
  double center_lsd_accel = -1.0;
  double center_lsd_decel = -1.0;

  // Aerodynamics (downforce in N at 200 km/h reference speed).
  double drag_cd = 0.32;
  double frontal_area_m2 = 2.05;
  double front_downforce_n = 0.0;
  double rear_downforce_n = 0.0;

  // Brakes.
  double brake_torque_nm = 0.0;      // optional per-axle brake torque hint (N*m); <= 0 uses brake_torque_slider
  double brake_torque_slider = 0.5;  // [0..1] List_UpgradeBrakes.BrakeTorqueSlider
  double brake_bias_front = 0.55;    // [0..1] front brake bias share (0 = rear, 1 = front)

  // Suspension springs, dampers, anti-roll bars & ride height (<= 0 derives per-car natural frequency & damping).
  double front_spring_rate_n_m = 0.0;
  double rear_spring_rate_n_m = 0.0;
  double front_bump_rate_ns_m = 0.0;
  double rear_bump_rate_ns_m = 0.0;
  double front_rebound_rate_ns_m = 0.0;
  double rear_rebound_rate_ns_m = 0.0;
  double front_arb_rate_n_m = 0.0;
  double rear_arb_rate_n_m = 0.0;
  double front_ride_height_m = 0.0;
  double rear_ride_height_m = 0.0;

  // Steering lock.
  double max_steer_deg = 35.0;

  // Optional collision spheres parsed from `<car>_maxdata.xml`.
  std::vector<CarCollisionSphere> collision_spheres;
};

// Builds a physically valid, per-car CarParams from catalog/database rows by
// reusing the exact geometry_from_physics() + apply_physics() conversion math.
CarParams build_car_params_from_rows(const PhysicsRowInput& rows, std::string* note = nullptr);

// Preserves complete catalog tables and curves; summary rows supply missing values.
CarParams build_car_params_from_catalog_tables(const PhysicsRowInput& rows, const std::map<std::string, double>& values,
                                               const std::map<std::string, std::vector<double>>& curves,
                                               const cars::PhysicsSettings* settings = nullptr,
                                               std::string* note_out = nullptr);

// Parses retail `<car>_maxdata.xml` collision spheres and optional OBB half-extents
// directly from VFS bytes (no filesystem path required).
bool parse_maxdata_collision_spheres(std::span<const uint8_t> xml_bytes, std::vector<CarCollisionSphere>& out_spheres,
                                     std::array<float, 3>* out_half_extents = nullptr);

}  // namespace drive
