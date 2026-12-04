// Forza Motorsport 3 Single-Player Race Modes: Circuit Race, Point-to-Point,
// Multi-Class, Drag (Christmas Tree + ET/Trap/Red-Light DQ), Drift (Combo Banking +
// Spin/Wall Cancel), Time Trial / Hot Lap (Clean/Dirty + .seg Sector Deltas + Ghost),
// and Free Play / Quick Race (FM3-28).
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "drive/motorsport_sim.h"
#include "drive/vehicle.h"
#include "games/fm3/fm3_progression.h"
#include "race/race_director.h"
#include "race/racing_line_provider.h"

namespace shift::games::fm3 {

enum class Fm3RaceMode : uint8_t {
  kCircuitRace = 0,
  kPointToPoint = 1,
  kMultiClass = 2,
  kDrag = 3,
  kDrift = 4,
  kTimeTrial = 5,  // Time Trial / Hot Lap
  kFreePlay = 6,   // Free Play / Quick Race
};

const char* to_string(Fm3RaceMode mode);

enum class Fm3StartType : uint8_t {
  kStanding = 0,
  kRolling = 1,
};

enum class Fm3DragDistance : uint8_t {
  kEighthMile = 0,   // 201.168 m
  kQuarterMile = 1,  // 402.336 m
  kHalfMile = 2,     // 804.672 m
  kOneMile = 3,      // 1609.344 m
};

double drag_distance_meters(Fm3DragDistance preset);
const char* to_string(Fm3DragDistance preset);

enum class Fm3DragLightState : uint8_t {
  kPreStage = 0,
  kStaged = 1,
  kAmber1 = 2,
  kAmber2 = 3,
  kAmber3 = 4,
  kGreen = 5,
  kRedLightDq = 6,
};

const char* to_string(Fm3DragLightState state);

struct Fm3RaceConfig {
  Fm3RaceMode mode = Fm3RaceMode::kCircuitRace;
  std::string track_name = "LagunaSeca";
  std::string ribbon_name = "ribbon_00";
  uint32_t total_laps = 3;
  size_t grid_size = 8;
  Fm3StartType start_type = Fm3StartType::kStanding;
  Fm3DragDistance drag_distance = Fm3DragDistance::kQuarterMile;
  double drag_tree_step_s = 0.5;          // seconds per amber light (3 ambers = 1.5s)
  double drift_score_scalar = 1.0;        // from Races.DriftScoreScalar
  double wall_hit_dirty_force_n = 15000.0;
  double off_track_margin_m = 1.6;
  Fm3AiDifficulty ai_difficulty = Fm3AiDifficulty::kMedium;
  int64_t player_car_id = 0;
  std::vector<int> car_classes;           // MultiClass bucket per car_index
};

struct Fm3ClassStanding {
  int class_id = 0;
  size_t car_index = 0;
  uint32_t class_position = 1;    // 1..M within class_id
  uint32_t overall_position = 1;  // 1..N overall
  double total_distance_m = 0.0;
  double total_race_s = 0.0;
  bool finished = false;
};

struct Fm3DragCarResult {
  size_t car_index = 0;
  Fm3DragLightState light_state = Fm3DragLightState::kPreStage;
  bool launched = false;
  bool red_light_dq = false;
  bool finished = false;
  double reaction_time_s = 0.0;
  double elapsed_time_s = 0.0;
  double distance_m = 0.0;
  double trap_speed_ms = 0.0;
  double trap_speed_mph = 0.0;
};

struct Fm3DriftCarState {
  size_t car_index = 0;
  double banked_points = 0.0;
  double current_combo_points = 0.0;
  double current_multiplier = 1.0;
  double current_slip_deg = 0.0;
  double clean_straight_hold_s = 0.0;
  uint32_t combos_banked = 0;
  uint32_t combos_cancelled = 0;
  bool last_combo_cancelled = false;

  double total_points() const { return banked_points + current_combo_points; }
};

struct Fm3GhostSample {
  double time_s = 0.0;
  drive::Vec3 pos{};
  drive::Quat rot{};
  double speed_ms = 0.0;
  double steer_rad = 0.0;
};

struct Fm3GhostLap {
  std::string track_id;
  int64_t car_id = 0;
  double lap_time_s = 0.0;
  bool clean = true;
  std::vector<Fm3GhostSample> samples;

  bool valid() const { return lap_time_s > 0.0 && samples.size() >= 2; }
};

std::string serialize_ghost_lap(const Fm3GhostLap& ghost);
bool parse_ghost_lap(std::string_view text, Fm3GhostLap& out, std::string* err = nullptr);

struct Fm3TimeTrialState {
  uint32_t current_sector = 0;
  std::vector<double> current_sector_splits_s;
  std::vector<double> best_sector_splits_s;
  std::vector<double> sector_deltas_s;  // negative = ahead of best lap
  double best_clean_lap_s = 0.0;
  double best_any_lap_s = 0.0;
  bool current_lap_dirty = false;
  uint32_t certified_clean_laps = 0;
  uint32_t dirty_laps = 0;
};

struct Fm3RaceStepOutput {
  double race_clock_s = 0.0;
  uint32_t player_position = 1;
  uint32_t player_lap = 1;
  bool player_dirty_lap = false;
  bool player_finished = false;
  bool all_finished = false;
  Fm3DragLightState drag_light = Fm3DragLightState::kGreen;
  double player_drift_total = 0.0;
  double player_drift_combo = 0.0;
  bool has_ghost_sample = false;
  Fm3GhostSample ghost_pose{};
  std::vector<drive::Input> pit_override_inputs;
  std::vector<bool> pit_override_active;
};

class Fm3MotorsportRaceSession {
 public:
  bool start(const race::IRacingLineProvider& line_provider, const Fm3RaceConfig& config);

  Fm3RaceStepOutput step(double dt_seconds, std::span<drive::Vehicle* const> vehicles,
                         std::span<drive::ConsumablesState> consumables = {},
                         const drive::MotorsportTuning* tuning = nullptr);

  // Explicit runtime/test event notifications (wall impact, off-track excursion, pit request).
  void notify_wall_hit(size_t car_index);
  void notify_off_track(size_t car_index);
  void request_pit_stop(size_t car_index);

  // Loads an existing best-lap ghost (e.g. from disk) for Time Trial / Hot Lap playback.
  void set_best_ghost(Fm3GhostLap ghost);

  // Samples the active best-lap ghost at `lap_time_s` with linear pos + nlerp orientation.
  bool sample_ghost(double lap_time_s, Fm3GhostSample& out) const;

  bool active() const { return active_; }
  const Fm3RaceConfig& config() const { return config_; }
  const race::RaceDirector& director() const { return director_; }
  const std::vector<race::GridSlotPose>& starting_grid() const { return starting_grid_; }
  const std::vector<Fm3ClassStanding>& class_standings() const { return class_standings_; }
  std::vector<Fm3ClassStanding> standings_for_class(int class_id) const;
  const std::vector<Fm3DragCarResult>& drag_results() const { return drag_results_; }
  const std::vector<Fm3DriftCarState>& drift_states() const { return drift_states_; }
  const Fm3TimeTrialState& time_trial() const { return time_trial_; }
  const Fm3GhostLap& best_ghost() const { return best_ghost_; }
  const std::vector<drive::PitStopController>& pit_controllers() const { return pit_controllers_; }

 private:
  void recompute_multiclass_standings();
  void step_drag(double dt, std::span<drive::Vehicle* const> vehicles);
  void step_drift(double dt, std::span<drive::Vehicle* const> vehicles);
  void step_time_trial(double dt, std::span<drive::Vehicle* const> vehicles);
  double distance_to_racing_line(const drive::Vec3& pos) const;

  bool active_ = false;
  Fm3RaceConfig config_{};
  race::RaceDirector director_;
  drive::HandlingPolicyConfig handling_policy_{};
  std::vector<race::GridSlotPose> starting_grid_;
  std::vector<race::AiLinePoint> spline_points_;
  std::vector<double> spline_cum_s_;
  std::vector<size_t> sector_end_indices_;
  race::PitLaneData pit_lane_{};
  bool has_pit_lane_ = false;
  double lap_length_m_ = 1000.0;

  std::vector<drive::PitStopController> pit_controllers_;
  std::vector<Fm3ClassStanding> class_standings_;

  // Drag state
  double drag_tree_clock_s_ = 0.0;
  double drag_green_time_s_ = 0.0;
  Fm3DragLightState drag_light_ = Fm3DragLightState::kPreStage;
  std::vector<Fm3DragCarResult> drag_results_;

  // Drift state
  std::vector<Fm3DriftCarState> drift_states_;

  // Time Trial / Hot Lap + Ghost state
  Fm3TimeTrialState time_trial_{};
  uint32_t tt_prev_lap_ = 1;
  double tt_last_lap_time_s_ = 0.0;
  double tt_last_sample_t_ = -1.0;
  Fm3GhostLap recording_ghost_{};
  Fm3GhostLap best_ghost_{};
};

}  // namespace shift::games::fm3
