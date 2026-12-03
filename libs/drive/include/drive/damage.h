// Car damage + dynamic body/tyre dirt & mud accumulation.
// Implements SPEC-VEHICLE-DAMAGE (docs/specs/VEHICLE_DAMAGE.md):
// - EDamageDifficulty (Cosmetic = 0, Limited = 1 with 0.5 ModFullDamage scaling,
//   Simulation = 2 with full mechanical wear + over-rev damage)
// - 11 List_DamageModDef rows (MPH thresholds converted via * 0.44704 to m/s)
// - 7 car-local axis-aligned 3D mechanical falloff boxes + 21 mechanical channels
// - 10x10x10 (1000-cell, 32,000-byte) trilinear voxel deformation grid with exact
//   algebraic rewind inverse, body vertex deformation, and CPU lamp crush_offset tracking.
//
// Engine settings retain DamageMode {kNone=0, kCosmetic=1, kSimulation=2, kLimited=3}
// alongside the spec's EDamageDifficulty {kCosmetic=0, kLimited=1, kSimulation=2}.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

#include "drive/vehicle.h"

namespace drive {

enum class DamageMode : int {
  kNone = 0,
  kCosmetic = 1,
  kSimulation = 2,
  kLimited = 3,
};

// Exact damage difficulty enum (SPEC-VEHICLE-DAMAGE section 1).
enum class EDamageDifficulty : int {
  kCosmetic = 0,
  kLimited = 1,
  kSimulation = 2,
};

// Confirmed vehicle damage constants (SPEC-VEHICLE-DAMAGE Inputs & sections 1-5).
inline constexpr double kMphToMps = 0.44704;
inline constexpr double kOverRevThresholdRpm = 150.0;
inline constexpr double kOverRevThresholdRadPerSec = 15.707963267948966;  // +150 RPM
inline constexpr double kOverRevCutDelaySec = 0.04;
inline constexpr double kOverRevDamagePerSec = 0.3;                       // RevLimitEngineDamageAmount
inline constexpr double kEngineSputterStartDamage = 0.3;                  // EngineDamageLevelStartSputter
inline constexpr double kEngineSputterMaxRateSim = 1.0;                   // EngineDamageMaxSputtersPerSec
inline constexpr double kEngineSputterMaxRateLimited = 0.5;
inline constexpr double kEngineSputterCutDurationSec = 0.08;
inline constexpr double kClutchWearSpeed = 0.3;
inline constexpr double kCarObjDamageScale = 2.0;
inline constexpr float kMorphDamageScale = 6.0f;
inline constexpr float kTextureDamageScaleExterior = 1.0f;
inline constexpr float kTextureDamageScaleCockpit = 0.03f;
inline constexpr float kDamageSpecularKillAmount = 0.7f;
inline constexpr float kDamageEnvironmentKillAmount = 0.2f;
inline constexpr float kDamageAlphaScaleDefault = 0.25f;
inline constexpr float kDamageAlphaEnvKillDefault = 0.5f;
inline constexpr float kHudDamageAlertThreshold = 0.01f;
inline constexpr float kHudDamageAlertEngineThreshold = 0.0001f;
inline constexpr float kVoxelRewindSnapThreshold = 0.01f;
inline constexpr float kVoxelMaxImpactAmount = 0.95f;
inline constexpr float kVoxelSecondarySpeedOffset = 10000.0f;
inline constexpr float kPartDetachMinRadiusM = 0.5f;
inline constexpr float kGlassBreakThreshold = 0.005f;

EDamageDifficulty to_damage_difficulty(DamageMode mode);
DamageMode from_damage_difficulty(EDamageDifficulty diff);
const char* damage_difficulty_name(EDamageDifficulty diff);
double damage_difficulty_severity_scale(EDamageDifficulty diff);
double damage_difficulty_mechanical_cap(EDamageDifficulty diff);
bool damage_difficulty_overrev_enabled(EDamageDifficulty diff);
bool damage_difficulty_bumpstop_enabled(EDamageDifficulty diff);
double damage_difficulty_sputter_max_rate(EDamageDifficulty diff);

// Surface CarDamageScalar lookup from surfaceTypes.xml (SPEC-VEHICLE-DAMAGE Inputs).
float surface_car_damage_scalar(std::string_view surface_name);

// One List_DamageModDef row (gamedb.slt): impact thresholds are stored in MPH
// as shipped in the database and converted to m/s (* 0.44704) at car init.
struct DamageModDef {
  double mod_zero = 1, mod_full = 1;
  double damage_min_impact = 0, damage_max_impact = 100, damage_min = 0, damage_max = 0;
  double random_impact = 0;
  double probability_min_impact = 0, probability_max_impact = 100, probability_min = 0, probability_max = 1;
};

// Runtime-initialized List_DamageModDef entry with impact thresholds converted
// from MPH to m/s (* 0.44704) and difficulty-scaled `mod_full_eff`.
struct DamageModDefMps {
  double mod_zero = 1.0;
  double mod_full = 1.0;
  double mod_full_eff = 1.0;
  double damage_min_impact_mps = 0.0;
  double damage_max_impact_mps = 100.0 * kMphToMps;
  double damage_min = 0.0;
  double damage_max = 0.0;
  double random_impact = 0.0;
  double probability_min_impact_mps = 0.0;
  double probability_max_impact_mps = 100.0 * kMphToMps;
  double probability_min = 0.0;
  double probability_max = 1.0;
};

enum DamagePart : int {
  kDamageGearBox = 0,
  kDamageDriveline,
  kDamageSteering,
  kDamageBodyDrag,
  kDamageFrontDownforce,
  kDamageRearDownforce,
  kDamageBrakes,
  kDamageTires,
  kDamageSuspension,
  kDamageEngine,
  kDamageMotor,
  kDamagePartCount
};
// The shipped rows (DamageModDefID 1..11 in DamagePart order).
const std::array<DamageModDef, kDamagePartCount>& default_damage_mod_defs();
// The part named by a DamageModName ("GearBox" .. "Motor"); -1: none.
int damage_part_by_name(const char* name);

// Difficulty-adjusted ModFullDamage_eff and modifier evaluation (SPEC-VEHICLE-DAMAGE section 1).
double effective_mod_full_damage(const DamageModDef& def, EDamageDifficulty diff);
double evaluate_damage_modifier(const DamageModDef& def, EDamageDifficulty diff, double accum);
DamageModDefMps init_damage_mod_def(const DamageModDef& row_mph, EDamageDifficulty diff);
std::array<DamageModDefMps, kDamagePartCount> init_damage_mod_defs(
    const std::array<DamageModDef, kDamagePartCount>& rows_mph, EDamageDifficulty diff);

const char* damage_mode_name(DamageMode m);

// 7 car-local axis-aligned 3D mechanical damage falloff boxes (SPEC-VEHICLE-DAMAGE section 2).
enum DamageZone : int {
  kZoneBodyCenter = 0,
  kZoneFront = 1,
  kZoneRear = 2,
  kZoneWheelFL = 3,
  kZoneWheelFR = 4,
  kZoneWheelRR = 5,
  kZoneWheelRL = 6,
  kDamageZoneCount = 7,
};

struct DamageFalloffBox {
  std::array<float, 3> center{};
  std::array<float, 3> inner_half{};
  std::array<float, 3> outer_half{};

  // Minimum axis falloff weight in [0, 1] at car-local physics point `p_local`.
  float weight(const std::array<float, 3>& p_local) const;
};

struct DamageFalloffBoxes {
  std::array<DamageFalloffBox, kDamageZoneCount> boxes{};
  bool front_engined = true;
  bool is_electric_motor = false;

  // Builds the 7 boxes from physics bbox (center, half), bounding sphere radius
  // (computed as |half| if <= 0), and front/rear wheel longitudinal Z positions.
  static DamageFalloffBoxes build(const std::array<float, 3>& center, const std::array<float, 3>& half,
                                  float bounding_radius, float z_front, float z_rear,
                                  bool front_engined = true, bool is_electric_motor = false);

  float zone_weight(DamageZone zone, const std::array<float, 3>& p_local) const;
};

// All 21 mechanical damage/wear channels serialized for rewind and telemetry
// (SPEC-VEHICLE-DAMAGE State): 9 vehicle-wide + 4 wheels x 3 (LF, RF, LR, RR).
struct MechanicalDamageChannels {
  static constexpr size_t kChannelCount = 21;

  // 9 vehicle-wide channels in [0, 1]:
  float rear_downforce = 0.0f;
  float body_drag = 0.0f;
  float driveline = 0.0f;
  float engine = 0.0f;
  float front_downforce = 0.0f;
  float gearbox = 0.0f;
  float steering = 0.0f;
  float clutch = 0.0f;
  float fuel = 1.0f;  // 1.0 = full .. 0.0 = empty

  // 4 wheels x 3 channels in [0, 1] (LF=0, RF=1, LR=2, RR=3):
  std::array<float, 4> tire_wear{0.0f, 0.0f, 0.0f, 0.0f};
  std::array<float, 4> brakes{0.0f, 0.0f, 0.0f, 0.0f};
  std::array<float, 4> suspension{0.0f, 0.0f, 0.0f, 0.0f};

  // Steering alignment pull sign (+1 / -1), locked on the first steering hit.
  bool steer_pull_locked = false;
  float steer_pull_sign = 1.0f;

  std::array<float, kChannelCount> to_array() const;
  void from_array(const std::array<float, kChannelCount>& a);
};

// Primary / secondary visual impact curve output (SPEC-VEHICLE-DAMAGE section 4.1).
struct VoxelImpactCurveParams {
  float radius_m = 0.0f;
  float amount = 0.0f;
};

VoxelImpactCurveParams compute_voxel_impact_params(float speed_mps, bool is_secondary = false);

struct VoxelImpactEvent {
  std::array<float, 3> p_car{};  // .carbin car-space (+X right, +Y up, -Z forward)
  float radius_m = 0.0f;
  float amount = 0.0f;
  float bias = 0.5f;
  double timestamp_s = 0.0;
};

// 10 x 10 x 10 car-space voxel deformation grid (1,000 cells x 8 corner floats
// = 32,000 bytes) with exact algebraic rewind inverse, trilinear vertex lookup,
// and CPU lamp `crush_offset / 256` displacement (SPEC-VEHICLE-DAMAGE sections 4-5).
struct VoxelDamageGrid {
  static constexpr int kGridDim = 10;
  static constexpr size_t kCellCount = 1000;
  static constexpr size_t kCornersPerCell = 8;
  static constexpr size_t kByteSize = kCellCount * kCornersPerCell * sizeof(float);  // 32,000 bytes

  std::array<float, 3> bbox_min{-0.95f, 0.0f, -2.25f};
  std::array<float, 3> bbox_max{0.95f, 1.35f, 2.25f};
  // Lazily allocated to kCellCount cells (32,000 bytes) on first impact or ensure_allocated().
  // Within each cell: f[0..3] = upper-Y face (-0.5,+0.5,-0.5),(+0.5,+0.5,-0.5),(+0.5,+0.5,+0.5),(-0.5,+0.5,+0.5);
  //                   f[4..7] = lower-Y face at -0.5 in Y in the same XZ order.
  std::vector<std::array<float, 8>> cells;
  std::vector<VoxelImpactEvent> history;

  static size_t cell_index(int cx, int cy, int cz) {
    return size_t(100 * cz + 10 * cy + cx);
  }
  static float schlick_falloff(float dist, float radius, float bias = 0.5f);
  static float apply_corner_damage(float val_old, float delta);
  static float rewind_corner_damage(float val_cur, float delta);

  void ensure_allocated();
  bool empty() const { return cells.empty(); }
  size_t byte_size() const { return cells.size() * kCornersPerCell * sizeof(float); }
  void set_bounds(const std::array<float, 3>& min_pt, const std::array<float, 3>& max_pt);
  void reset();

  // Applies an impact directly in .carbin car-space (+X right, +Y up, -Z forward).
  void apply_impact_car_space(const std::array<float, 3>& p_car, float radius_m, float amount,
                              float bias = 0.5f, double timestamp_s = 0.0, bool record_history = true);

  // Converts physics-space impact (+Z forward) to car-space (x, y, -z), evaluates
  // the piecewise-linear impact curve, and accumulates onto the 10x10x10 grid.
  void apply_impact_physics_space(const std::array<float, 3>& p_phys, float speed_mps,
                                  bool is_secondary = false, float bias = 0.5f,
                                  double timestamp_s = 0.0, bool record_history = true);

  // Exact algebraic rewind inverse: `(val - delta) / (1 - delta)` with < 0.01 snap to 0.
  void rewind_impact_car_space(const std::array<float, 3>& p_car, float radius_m, float amount,
                               float bias = 0.5f);
  bool rewind_last_impact();
  size_t rewind_to_time(double target_timestamp_s);

  // Exact CPU mirror of the car vertex shader's trilinear 10x10x10 cell lookup.
  float sample_trilinear(const std::array<float, 3>& pos_car) const;
  float compute_morph_t(const std::array<float, 3>& pos_car, float morph_scale = kMorphDamageScale,
                        float clamp_min = 0.0f, float clamp_max = 1.0f) const;
  float compute_tex_t(const std::array<float, 3>& pos_car, float tex_scale = kTextureDamageScaleExterior,
                      float clamp_min = 0.0f, float clamp_max = 1.0f) const;
  std::array<float, 3> deform_vertex(const std::array<float, 3>& pos_car,
                                     const std::array<float, 3>& morph_delta_meters,
                                     float morph_scale = kMorphDamageScale,
                                     float clamp_min = 0.0f, float clamp_max = 1.0f) const;

  // CPU lamp `crush_offset / 256` displacement tracking (SPEC-VEHICLE-DAMAGE section 4.4).
  std::array<float, 3> displace_lamp_car_space(const std::array<float, 3>& lamp_pos_car,
                                               const std::array<int8_t, 3>& crush_offset,
                                               float morph_scale = kMorphDamageScale) const;
  std::array<float, 3> displace_lamp_body_space(const std::array<float, 3>& lamp_pos_body,
                                                const std::array<int8_t, 3>& crush_offset,
                                                float morph_scale = kMorphDamageScale) const;
};

// Part detachment damage accumulation & algebraic rewind inverse (SPEC-VEHICLE-DAMAGE section 4.2).
float accumulate_part_impact_damage(float cur_part_dmg, const std::array<float, 3>& part_center_car,
                                    float part_radius_m, const std::array<float, 3>& p_car,
                                    float impact_radius_m, float impact_amount, float* out_delta_p = nullptr);
float rewind_part_impact_damage(float cur_part_dmg, float delta_p);

// Pixel-shader paint scrape wipe & cracked glass reference helpers (SPEC-VEHICLE-DAMAGE sections 5.2-5.3).
struct PaintScrapeResult {
  std::array<float, 3> albedo{};
  float spec_mult = 1.0f;
  float env_mult = 1.0f;
};

PaintScrapeResult evaluate_paint_scrape_wipe(const std::array<float, 3>& clean_paint_rgb,
                                             const std::array<float, 4>& dmg_tex_rgba, float tex_t,
                                             float damage_alpha_scale = kDamageAlphaScaleDefault,
                                             float spec_kill = kDamageSpecularKillAmount,
                                             float env_kill = kDamageEnvironmentKillAmount,
                                             float alpha_env_kill = kDamageAlphaEnvKillDefault);

struct CrackedGlassResult {
  std::array<float, 3> rgb{};
  float alpha = 0.0f;
};

CrackedGlassResult evaluate_cracked_glass(const std::array<float, 3>& glass_rgb, float glass_alpha,
                                          const std::array<float, 4>& crack_rgba, float g_dmg,
                                          float glass_max_opacity = 1.0f);

struct DamageMultipliers {
  double engine_torque = 1.0;     // 0.05..1.0 (limp-home 0.15 when fuel == 0)
  double shift_time_add = 0.0;    // +s (clutch grind)
  double shift_time_scale = 1.0;  // GearBox: 1..8 (1..4.5 Limited)
  double brake_power = 1.0;       // 0.10..1.0 (aggregate mean across wheels)
  double aero_drag = 1.0;         // 1.0..2.0 (1.0..1.5 Limited)
  double aero_downforce = 1.0;    // mean of the two below
  double aero_downforce_front = 1.0, aero_downforce_rear = 1.0;  // Front/RearDownforce 1..0.1 (1..0.55 Limited)
  std::array<double, 4> tyre_grip{1.0, 1.0, 1.0, 1.0};        // 0.65..1.0 (tyre wear)
  std::array<double, 4> suspension_scale{1.0, 1.0, 1.0, 1.0}; // 0.20..1.0 (0.60..1.0 Limited)
  double steer_pull_rad = 0.0;    // signed front alignment pull (+/-2 deg Limited, +/-4 deg Sim)
  std::array<double, 2> brake_power_axle{1.0, 1.0};  // 0.10..1.0 (0 front, 1 rear)
  double clutch_capacity = 1.0;   // 0.45..1.0 (Manual+Clutch grind wear)
  double driveline_loss_scale = 1.0;  // Driveline: 1..8 (1..4.5 Limited)
  std::array<double, 4> brake_power_wheel{1.0, 1.0, 1.0, 1.0};  // per-wheel LF, RF, LR, RR
};

struct CarDamageState {
  static constexpr float kLampBreakThreshold = 0.45f;

  DamageMode mode = DamageMode::kCosmetic;
  // The DamageModDef rows in use (the loaded ones, else the shipped ones)
  // and each part's damage (0..1) under Limited and Simulation.
  std::array<DamageModDef, kDamagePartCount> mod_defs = default_damage_mod_defs();
  std::array<float, kDamagePartCount> part_damage{};
  uint32_t rng = 0x9E3779B9u;  // the impact rolls' state
  // Whether impacts damage the car's parts, and whether tyres wear and
  // fuel burns (Simulation only; Lobby IDS_OptionDamageDifficultyDesc).
  bool mechanical() const { return mode == DamageMode::kSimulation || mode == DamageMode::kLimited; }

  // Spec-model mechanical channels (21 floats), 7 axis-aligned falloff boxes,
  // and 10x10x10 trilinear voxel deformation grid.
  MechanicalDamageChannels channels{};
  DamageFalloffBoxes falloff_boxes =
      DamageFalloffBoxes::build({0.0f, 0.5f, 0.0f}, {0.9f, 0.65f, 2.2f}, 0.0f, 1.35f, -1.35f, true, false);
  VoxelDamageGrid voxel_grid{};
  std::array<double, 4> bumpstop_time_s{0.0, 0.0, 0.0, 0.0};
  double sputter_cut_remaining_s = 0.0;
  bool spec_model_active = false;

  // Cosmetic zones (0.0 = pristine .. 1.0 = heavily dented/scratched).
  float zone_front = 0.0f;
  float zone_rear = 0.0f;
  float zone_left = 0.0f;
  float zone_right = 0.0f;
  float zone_roof = 0.0f;
  // 4-corner impact accumulation (0.0 = intact .. 1.0 = crushed) for independent
  // FL/FR headlight and RL/RR taillight breakage.
  float corner_fl = 0.0f;
  float corner_fr = 0.0f;
  float corner_rl = 0.0f;
  float corner_rr = 0.0f;
  float glass_crack = 0.0f;      // windshield/window spiderweb cracking (0..1)
  float scratch_amount = 0.0f;   // aggregate scratch/dent surface blend (0..1)

  // Deterministic part detachment & hood-ajar states unlocked at high zone impact thresholds.
  bool front_bumper_detached = false;
  bool rear_bumper_detached = false;
  bool left_mirror_detached = false;
  bool right_mirror_detached = false;
  bool wing_detached = false;
  float hood_ajar = 0.0f;        // 0.0 = latched .. 1.0 = popped open

  // Dynamic environmental dirt & mud (0..1) — active in ALL damage modes including None.
  float body_dirt = 0.0f;
  float tyre_dirt = 0.0f;

  bool headlight_fl_broken() const { return corner_fl >= kLampBreakThreshold; }
  bool headlight_fr_broken() const { return corner_fr >= kLampBreakThreshold; }
  bool taillight_rl_broken() const { return corner_rl >= kLampBreakThreshold; }
  bool taillight_rr_broken() const { return corner_rr >= kLampBreakThreshold; }

  // Simulation mechanical wear & damage (0 = healthy .. 1 = severe).
  float engine_damage = 0.0f;
  float trans_damage = 0.0f;
  float clutch_damage = 0.0f;
  float brake_damage = 0.0f;
  std::array<float, 2> brake_damage_axle{0.0f, 0.0f};  // 0 front, 1 rear
  float aero_damage = 0.0f;
  std::array<float, 4> suspension_damage{0.0f, 0.0f, 0.0f, 0.0f};  // LF, RF, LR, RR
  std::array<float, 4> tyre_wear{0.0f, 0.0f, 0.0f, 0.0f};          // 0 = fresh .. 1 = bald
  float fuel_fraction = 1.0f;                                      // 1 = full .. 0 = empty
  float steer_pull_sign = 1.0f;  // the Steering part's pull side

  void reset();

  // Configures EDamageDifficulty (activates exact SPEC-VEHICLE-DAMAGE model).
  void set_difficulty(EDamageDifficulty diff);
  EDamageDifficulty difficulty() const;

  // Configures the 7 axis-aligned 3D falloff boxes and exterior voxel grid bounds.
  void configure_falloff_boxes(const std::array<float, 3>& center, const std::array<float, 3>& half,
                               float bounding_radius, float z_front, float z_rear,
                               bool front_engined = true, bool is_electric_motor = false);

  // Full SPEC-VEHICLE-DAMAGE collision update: updates cosmetic zones, 10x10x10
  // voxel grid, and (in Limited/Simulation) all 7 falloff boxes + 21 channels.
  void record_collision(float local_x, float local_y, float local_z, float impact_speed_mps,
                        float surface_damage_scalar = 1.0f, float rollover_scale = 1.0f,
                        double timestamp_s = 0.0, bool is_secondary = false);

  // Records a collision impact in car-local coordinates (+X right, +Y up, +Z forward)
  // with closing speed `impact_speed_mps` (m/s).
  void record_impact(float local_x, float local_y, float local_z, float impact_speed_mps);

  // Records a Manual-with-Clutch gear grind (accumulates clutch & transmission wear).
  void record_clutch_grind(float amount = 0.06f);

  // Continuous over-rev damage (Simulation only): holding engine speed above
  // redline + 150 RPM (+15.708 rad/s) past the 0.04 s rev-limiter cut adds 0.3 * dt.
  void step_overrev_rad(double dt, double engine_rad_s, double redline_rad_s,
                        double rev_limiter_cut_elapsed_s = 0.05);
  void step_overrev(double dt, double engine_rpm, double redline_rpm,
                    double rev_limiter_cut_elapsed_s = 0.05);

  // Continuous bumpstop wear (Limited & Simulation).
  void step_bumpstop(double dt, const std::array<double, 4>& compression_m, double threshold_m = 0.0,
                     double min_time_s = 0.0, double damage_per_sec = 0.0);

  // Engine sputter rate (0/s Cosmetic, up to 0.5/s Limited, up to 1.0/s Simulation
  // above 0.3 engine damage) and 0.08 s torque cut stepper.
  double engine_sputter_rate_hz() const;
  bool step_engine_sputter(double dt);

  // Advances dirt/mud accumulation (on gravel/dirt/mud off-road surfaces) and, in
  // Simulation mode, tyre wear & fuel consumption.
  void step(double dt, double speed_mps, bool offroad, double throttle, double rpm_norm,
            const std::array<double, 4>& wheel_slip);

  // Exact algebraic rewind of visual voxel deformation + full lossless snapshot undo.
  bool rewind_visual_last_impact();
  size_t rewind_visual_to_time(double target_timestamp_s);
  CarDamageState snapshot() const;
  void restore_snapshot(const CarDamageState& snap);

  // Returns runtime physics multipliers (all 1.0 unless mechanical() is true).
  DamageMultipliers multipliers() const;

  // Applies mechanical degradation onto a copy of `CarParams`.
  void apply_to_params(CarParams& p) const;
};

}  // namespace drive
