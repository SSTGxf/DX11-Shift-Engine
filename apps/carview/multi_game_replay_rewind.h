// Pillar 4 Track 4A: Multi-Car Rewind Ring Buffer, Replay Director with Trackside
// TV Broadcast Cameras, Driving Assists, 3D Speed-Colored Braking/Racing Line Mesh
// Builder, and Pit-Stop Fallback Splines / HUD Banner Helper.
// Clean-room C++20; zero Vulkan/SDL dependencies; 100% headless-testable.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

#include "drive/motorsport_sim.h"
#include "drive/vehicle.h"
#include "multi_game_cameras.h"
#include "race/racing_line_provider.h"

namespace carview {

// ---------------------------------------------------------------------------
// 1. Multi-Car Rewind Ring Buffer & Forza Step-Back Rewind State Machine
// ---------------------------------------------------------------------------

// Companion gameplay state captured alongside every rewind snapshot so
// rewinding restores BOTH vehicles AND race/skill/AI/duel/showcase state cleanly.
struct RewindAuxSnapshot {
  // Race progression state
  double race_timer_s = 0.0;
  uint32_t current_lap = 0;
  uint32_t current_checkpoint = 0;
  uint32_t race_position = 1;
  bool clean_lap = true;
  std::vector<uint8_t> race_state_bytes;

  // Skill chain state (FH2 open-world freeroam)
  double skill_chain_points = 0.0;
  double skill_chain_multiplier = 1.0;
  double skill_chain_timer_s = 0.0;

  // Road AI / traffic / drivatar snapshot blob & schema version
  uint32_t road_ai_version = 0;
  std::vector<uint8_t> road_ai_blob;

  // Head-to-Head duel state
  bool h2h_active = false;
  double h2h_elapsed_s = 0.0;
  double h2h_distance_remaining_m = 0.0;
  uint32_t h2h_rival_id = 0;

  // Active Showcase / Bucket List elapsed time
  bool showcase_active = false;
  double showcase_elapsed_s = 0.0;
  int64_t active_event_id = -1;
};

enum class RewindFlowState : uint8_t {
  kInactive = 0,
  kRewindingStep = 1,
  kPausedPreview = 2,
};

struct RewindWorldFrame {
  double sim_time_s = 0.0;
  std::vector<drive::Vehicle> vehicles;
  std::vector<drive::ConsumablesState> consumables;
  std::vector<drive::PitStopController> pit_controllers;
  RewindAuxSnapshot aux{};
};

class MultiCarRewindBuffer {
 public:
  static constexpr size_t kMaxFrames = 300;           // Default 15.0 s @ 20 Hz
  static constexpr size_t kMaxHistoryFrames = 1200;   // Extended 60.0 s @ 20 Hz
  static constexpr double kSampleIntervalS = 0.05;    // 20 Hz
  static constexpr double kDefaultStepBackS = 4.0;    // Forza ~4.0 s step-back chunk
  static constexpr double kStepAnimDurationS = 0.65;  // ~0.65 s smooth reverse playback

  explicit MultiCarRewindBuffer(size_t max_frames = kMaxFrames);

  void set_max_frames(size_t max_frames);
  size_t max_frames() const { return max_frames_; }

  void reset();

  void record(double sim_time_s, const std::vector<drive::Vehicle>& vehicles,
              const std::vector<drive::ConsumablesState>& consumables,
              const std::vector<drive::PitStopController>& pits, const RewindAuxSnapshot& aux = {});

  bool can_rewind() const { return frames_.size() >= 2; }
  bool is_rewinding() const { return rewinding_; }
  bool is_rewinding_or_preview() const { return rewinding_ || flow_state_ != RewindFlowState::kInactive; }
  RewindFlowState rewind_flow_state() const { return flow_state_; }

  // Legacy continuous hold-to-scrub API (kept intact for existing callers/tests).
  bool begin_rewind();

  bool step_rewind(double dt_s, std::vector<drive::Vehicle>& vehicles,
                   std::vector<drive::ConsumablesState>& consumables,
                   std::vector<drive::PitStopController>& pits);

  void resume_from_rewind(std::vector<drive::Vehicle>& vehicles, std::vector<drive::ConsumablesState>& consumables,
                          std::vector<drive::PitStopController>& pits, double& out_sim_time_s,
                          RewindAuxSnapshot* out_aux = nullptr);

  void cancel_rewind(std::vector<drive::Vehicle>& vehicles, std::vector<drive::ConsumablesState>& consumables,
                     std::vector<drive::PitStopController>& pits, double& out_sim_time_s,
                     RewindAuxSnapshot* out_aux = nullptr);

  // Forza step-back Rewind state machine:
  //   Y -> begin_rewind_step(4.0) -> kRewindingStep (~0.65 s smooth reverse) -> kPausedPreview
  //   Y (in kPausedPreview) -> steps back another ~4.0 s chunk up to full buffer history
  //   A -> confirm_resume(...) -> commits snapshot, truncates future frames -> kInactive
  //   B -> cancel_rewind(...) -> restores pre-rewind live snapshot -> kInactive
  bool begin_rewind_step(double step_s = kDefaultStepBackS, double anim_duration_s = kStepAnimDurationS);

  bool step_rewind_flow(double dt_s, std::vector<drive::Vehicle>* out_vehicles = nullptr,
                        std::vector<drive::ConsumablesState>* out_consumables = nullptr,
                        std::vector<drive::PitStopController>* out_pits = nullptr,
                        RewindAuxSnapshot* out_aux = nullptr);

  bool confirm_resume(std::vector<drive::Vehicle>& vehicles, std::vector<drive::ConsumablesState>& consumables,
                      std::vector<drive::PitStopController>& pits, double& out_sim_time_s,
                      RewindAuxSnapshot* out_aux = nullptr);
  bool confirm_resume();
  bool cancel_rewind();

  const std::vector<drive::Vehicle>& preview_vehicle_states() const { return preview_vehicles_; }
  const std::vector<drive::ConsumablesState>& preview_consumables() const { return preview_consumables_; }
  const std::vector<drive::PitStopController>& preview_pit_controllers() const { return preview_pits_; }
  const RewindAuxSnapshot& preview_aux_snapshot() const { return preview_aux_; }

  size_t frame_count() const { return frames_.size(); }
  double oldest_time_s() const { return frames_.empty() ? 0.0 : frames_.front().sim_time_s; }
  double newest_time_s() const { return frames_.empty() ? 0.0 : frames_.back().sim_time_s; }
  double current_scrub_time_s() const { return scrub_time_s_; }
  float scrub_progress_01() const;
  float rewind_progress_01() const { return scrub_progress_01(); }
  float step_anim_progress_01() const;

 private:
  void evaluate_preview_at(double t_s);

  std::deque<RewindWorldFrame> frames_;
  size_t max_frames_ = kMaxFrames;
  bool rewinding_ = false;
  RewindFlowState flow_state_ = RewindFlowState::kInactive;
  double scrub_time_s_ = 0.0;
  double step_start_time_s_ = 0.0;
  double step_target_time_s_ = 0.0;
  double step_anim_elapsed_s_ = 0.0;
  double step_anim_duration_s_ = kStepAnimDurationS;

  bool has_pre_rewind_snapshot_ = false;
  RewindWorldFrame pre_rewind_snapshot_{};
  std::vector<drive::Vehicle> preview_vehicles_;
  std::vector<drive::ConsumablesState> preview_consumables_;
  std::vector<drive::PitStopController> preview_pits_;
  RewindAuxSnapshot preview_aux_{};
};

using MultiGameRewindBuffer = MultiCarRewindBuffer;

// ---------------------------------------------------------------------------
// 2. Replay Director & Trackside TV Broadcast Cameras
// ---------------------------------------------------------------------------

enum class ReplayCameraMode : uint8_t {
  kTvBroadcast = 0,
  kChase = 1,
  kOrbit = 2,
  kCockpit = 3,
  kBumper = 4,
};

const char* replay_camera_mode_name(ReplayCameraMode mode);

struct TracksideCameraPod {
  std::array<float, 3> pos{};
  float trigger_s_m = 0.0f;
  float min_fov_deg = 22.0f;
  float max_fov_deg = 50.0f;
};

struct ReplayCarPose {
  std::array<float, 3> pos{};
  std::array<float, 4> ori_wxyz{1.0f, 0.0f, 0.0f, 0.0f};
  float speed_mps = 0.0f;
  float steer_rad = 0.0f;
  float wheel_spin_rad = 0.0f;
  float throttle = 0.0f;
  float brake = 0.0f;
  int gear = 1;
  float rpm = 1000.0f;
};

ReplayCarPose capture_replay_car_pose(const drive::Vehicle& vehicle);

struct ReplayFrame {
  double time_s = 0.0;
  std::vector<ReplayCarPose> cars;
};

class MultiGameReplayDirector {
 public:
  static constexpr size_t kMaxFrames = 12000;        // 10 min @ 20 Hz
  static constexpr double kSampleIntervalS = 0.05;   // 20 Hz

  static std::vector<TracksideCameraPod> build_trackside_tv_cameras(
      const race::IRacingLineProvider& line, float interval_m = 220.0f);

  static std::vector<TracksideCameraPod> parse_track_seg_cams_xml(std::string_view xml);

  void reset();

  void set_track_cameras(std::vector<TracksideCameraPod> pods);
  const std::vector<TracksideCameraPod>& track_cameras() const { return tv_pods_; }
  void set_lap_length(float lap_length_m);

  void record_frame(double time_s, const std::vector<ReplayCarPose>& cars);
  void record_frame(double time_s, const std::vector<drive::Vehicle>& vehicles);

  bool enter_replay();
  void exit_replay();
  bool is_active() const { return active_; }

  void set_paused(bool paused) { paused_ = paused; }
  bool is_paused() const { return paused_; }

  void set_speed(float speed);
  float speed() const { return speed_; }

  void scrub_to_normalized(float t01);
  float normalized_time_01() const;

  void set_camera_mode(ReplayCameraMode mode);
  ReplayCameraMode camera_mode() const { return camera_mode_; }
  void cycle_camera(int delta = 1);

  void set_focus_car(size_t index) { focus_car_ = index; }
  size_t focus_car() const { return focus_car_; }

  void add_orbit(float dyaw, float dpitch, float dzoom = 0.0f);

  void step(double dt_s);

  std::vector<ReplayCarPose> evaluate_cars() const;

  DriveCameraView evaluate_tv_camera(const ReplayCarPose& focus_car, float track_s_m) const;
  DriveCameraView evaluate_camera(const ReplayCarPose& focus_car, float track_s_m) const;

  size_t frame_count() const { return frames_.size(); }
  double playback_time_s() const { return playback_time_s_; }
  double start_time_s() const { return frames_.empty() ? 0.0 : frames_.front().time_s; }
  double end_time_s() const { return frames_.empty() ? 0.0 : frames_.back().time_s; }
  double duration_s() const {
    return frames_.size() >= 2 ? (frames_.back().time_s - frames_.front().time_s) : 0.0;
  }

 private:
  std::deque<ReplayFrame> frames_;
  std::vector<TracksideCameraPod> tv_pods_;
  float lap_length_m_ = 0.0f;

  bool active_ = false;
  bool paused_ = false;
  float speed_ = 1.0f;
  double playback_time_s_ = 0.0;
  ReplayCameraMode camera_mode_ = ReplayCameraMode::kTvBroadcast;
  size_t focus_car_ = 0;

  float orbit_yaw_ = 0.65f;
  float orbit_pitch_ = 0.24f;
  float orbit_distance_ = 5.6f;
};

// ---------------------------------------------------------------------------
// 3. Driving Assists & Difficulty CR Bonus
// ---------------------------------------------------------------------------

enum class SuggestedLineMode : uint8_t {
  kOff = 0,
  kBrakingOnly = 1,
  kFull = 2,
};

enum class SteeringAssistMode : uint8_t {
  kAssisted = 0,
  kNormal = 1,
  kSimulation = 2,
};

enum class ShiftingMode : uint8_t {
  kAutomatic = 0,
  kManual = 1,
  kManualWithClutch = 2,
};

enum class DamageMode : uint8_t {
  kNone = 0,
  kCosmetic = 1,
  kSimulation = 2,
};

inline const char* steering_assist_mode_name(SteeringAssistMode mode) {
  switch (mode) {
    case SteeringAssistMode::kAssisted:
      return "ASSISTED";
    case SteeringAssistMode::kNormal:
      return "NORMAL";
    case SteeringAssistMode::kSimulation:
      return "SIMULATION";
  }
  return "NORMAL";
}

inline const char* shifting_mode_name(ShiftingMode mode) {
  switch (mode) {
    case ShiftingMode::kAutomatic:
      return "AUTOMATIC";
    case ShiftingMode::kManual:
      return "MANUAL";
    case ShiftingMode::kManualWithClutch:
      return "MANUAL + CLUTCH";
  }
  return "AUTOMATIC";
}

inline const char* damage_mode_name(DamageMode mode) {
  switch (mode) {
    case DamageMode::kNone:
      return "NONE";
    case DamageMode::kCosmetic:
      return "COSMETIC";
    case DamageMode::kSimulation:
      return "SIMULATION";
  }
  return "COSMETIC";
}

inline const char* ai_difficulty_name(uint8_t tier) {
  static constexpr std::array<const char*, 8> kNames = {
      "NEW RACER", "INEXPERIENCED", "AVERAGE", "ABOVE AVERAGE", "HIGHLY SKILLED", "EXPERT", "PRO", "UNBEATABLE",
  };
  return kNames[static_cast<size_t>(std::min<uint8_t>(tier, 7u))];
}

struct DrivingAssistsConfig {
  bool abs = true;
  bool tcs = true;
  bool stm = true;
  bool autobrake = false;
  bool auto_shift = true;  // Legacy flag kept synchronized with shifting_mode
  SuggestedLineMode suggested_line = SuggestedLineMode::kFull;

  // Retail Forza Horizon 2 driving assist & difficulty modes.
  SteeringAssistMode steering_mode = SteeringAssistMode::kNormal;
  ShiftingMode shifting_mode = ShiftingMode::kAutomatic;
  DamageMode damage_mode = DamageMode::kCosmetic;
  bool rewind_enabled = true;
  uint8_t ai_difficulty = 3;  // 0=New Racer .. 7=Unbeatable (default 3=Above Average)

  void set_shifting_mode(ShiftingMode mode) {
    shifting_mode = mode;
    auto_shift = (mode == ShiftingMode::kAutomatic);
  }

  void set_auto_shift(bool automatic) {
    auto_shift = automatic;
    if (automatic) {
      shifting_mode = ShiftingMode::kAutomatic;
    } else if (shifting_mode == ShiftingMode::kAutomatic) {
      shifting_mode = ShiftingMode::kManual;
    }
  }

  ShiftingMode effective_shifting_mode() const {
    if (!auto_shift && shifting_mode == ShiftingMode::kAutomatic) {
      return ShiftingMode::kManual;
    }
    return shifting_mode;
  }

  // Maps all assist settings cleanly onto libs/drive's native drive::VehicleAssists struct.
  drive::VehicleAssists to_vehicle_assists() const {
    drive::VehicleAssists va{};
    va.braking = autobrake ? 0 : (abs ? 1 : 2);
    va.steering = static_cast<int>(steering_mode);
    va.traction_control = tcs;
    va.stability_control = stm;
    va.shifting = static_cast<int>(effective_shifting_mode());
    va.engine_steer_assist = (steering_mode == SteeringAssistMode::kAssisted);
    return va;
  }

  // Maps DamageMode onto drive::Vehicle::DamageMods mechanical-damage flags.
  drive::Vehicle::DamageMods to_damage_mods_baseline() const {
    drive::Vehicle::DamageMods dm{};
    const bool sim_damage = (damage_mode == DamageMode::kSimulation);
    dm.mechanical_damage = sim_damage;
    dm.sputter_full_rate = sim_damage;
    return dm;
  }

  static DrivingAssistsConfig assists_preset(std::string_view name);
};

DrivingAssistsConfig assists_preset(std::string_view name);

// Legacy 5-assist CR bonus (preserved for Pillar 4A regression compatibility).
int difficulty_cr_bonus_pct(const DrivingAssistsConfig& cfg);

// Full retail Forza Horizon 2 difficulty & assists credit bonus %.
inline int difficulty_credit_bonus_pct(const DrivingAssistsConfig& cfg) {
  int bonus = 0;
  // Braking: Assisted/Autobrake (+0%), ABS On (+10%), ABS Off (+20%)
  if (!cfg.autobrake) {
    bonus += 10;
    if (!cfg.abs) bonus += 10;
  }
  // Steering: Assisted (+0%), Normal (+5%), Simulation (+10%)
  if (cfg.steering_mode == SteeringAssistMode::kNormal) {
    bonus += 5;
  } else if (cfg.steering_mode == SteeringAssistMode::kSimulation) {
    bonus += 10;
  }
  // Traction & Stability Control
  if (!cfg.tcs) bonus += 10;
  if (!cfg.stm) bonus += 10;
  // Shifting: Automatic (+0%), Manual (+5%), Manual + Clutch (+10%)
  const ShiftingMode shift_m = cfg.effective_shifting_mode();
  if (shift_m == ShiftingMode::kManual) {
    bonus += 5;
  } else if (shift_m == ShiftingMode::kManualWithClutch) {
    bonus += 10;
  }
  // Suggested Line: Full (+0%), Braking Only (+5%), Off (+10%)
  if (cfg.suggested_line == SuggestedLineMode::kBrakingOnly) {
    bonus += 5;
  } else if (cfg.suggested_line == SuggestedLineMode::kOff) {
    bonus += 10;
  }
  // Damage & Tire Wear: None (+0%), Cosmetic (+5%), Simulation (+10%)
  if (cfg.damage_mode == DamageMode::kCosmetic) {
    bonus += 5;
  } else if (cfg.damage_mode == DamageMode::kSimulation) {
    bonus += 10;
  }
  // Rewind: On (+0%), Off (+15%)
  if (!cfg.rewind_enabled) {
    bonus += 15;
  }
  // Drivatar AI Difficulty: 0=New Racer (+0%) .. 7=Unbeatable (+35%)
  const int ai = std::clamp(static_cast<int>(cfg.ai_difficulty), 0, 7);
  bonus += ai * 5;
  return bonus;
}

struct AssistTelemetry {
  bool abs_active = false;
  bool tcs_active = false;
  bool stm_active = false;
  bool autobrake_active = false;
  bool clutch_gated = false;
  double target_corner_speed_mps = 0.0;
};

AssistTelemetry apply_driving_assists(const DrivingAssistsConfig& cfg,
                                      const drive::Vehicle& vehicle,
                                      const race::IRacingLineProvider* line,
                                      drive::Input& io_input);

// ---------------------------------------------------------------------------
// 4. 3D Dynamic Speed-Colored Racing/Braking Line Mesh Builder
// ---------------------------------------------------------------------------

struct RacingLineVertex {
  std::array<float, 3> pos{};
  std::array<float, 4> rgba{};
};

struct RacingLineMesh {
  std::vector<RacingLineVertex> vertices;
  std::vector<uint32_t> indices;
};

RacingLineMesh build_3d_racing_line_ribbon(
    const race::IRacingLineProvider& line,
    const std::array<float, 3>& car_pos,
    double car_speed_mps,
    SuggestedLineMode mode,
    const std::function<bool(double, double, double&)>& sample_ground_y,
    double lookahead_m = 260.0,
    double step_m = 3.0);

// ---------------------------------------------------------------------------
// 5. Pit-Stop Fallback Splines & HUD Banner Helper
// ---------------------------------------------------------------------------

void build_fallback_pit_splines(const race::IRacingLineProvider& line,
                                std::vector<std::array<float, 3>>& out_pit_in,
                                std::vector<std::array<float, 3>>& out_pit_out);

struct PitBannerInfo {
  bool visible = false;
  std::string title;
  std::string detail;
  float progress_01 = 0.0f;
};

PitBannerInfo format_pit_banner(const drive::PitStopController& pit,
                                const drive::ConsumablesState& cons);

}  // namespace carview
