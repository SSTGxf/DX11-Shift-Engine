// Title-Agnostic RaceDirector & Generalized Racing AI Brain (ARCH-34, ARCH-35).
// Orchestrates Circuit Race, Point-to-Point, Time Trial/Hot Lap (dirty-lap
// detection), Drag, Drift, Showcase, Elimination, and Head-to-Head over any
// IRacingLineProvider (FH1/FH2 OWTM .owt or FM3/FM4 MLPDataStart .geo/.seg/.pit).
#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "drive/motorsport_sim.h"
#include "drive/vehicle.h"
#include "race/racing_line_provider.h"

namespace race {

enum class RaceModeKind : uint8_t {
  kCircuitRace = 0,
  kPointToPoint = 1,
  kTimeTrial = 2,
  kDrag = 3,
  kDrift = 4,
  kShowcase = 5,
  kElimination = 6,
  kHeadToHead = 7,
};

struct RaceRulesConfig {
  RaceModeKind mode = RaceModeKind::kCircuitRace;
  uint32_t total_laps = 3;
  double drag_distance_m = 402.336;  // 1/4 mile default
  double off_track_margin_m = 1.6;   // beyond half-width -> dirty lap
  double wall_hit_dirty_force_n = 15000.0;
};

struct GridSlotPose {
  double x = 0.0;
  double y = 0.0;
  double z = 0.0;
  double heading_rad = 0.0;
  size_t spline_index = 0;
};

struct RacerProgress {
  size_t car_index = 0;
  std::string label;
  bool is_player = false;
  uint32_t lap = 1;
  uint32_t position = 1;  // 1-based standing
  size_t spline_index = 0;
  double lap_distance_m = 0.0;
  double total_distance_m = 0.0;
  double current_lap_s = 0.0;
  double best_lap_s = 0.0;
  double total_race_s = 0.0;
  double drift_points = 0.0;
  double drag_reaction_s = 0.0;
  bool dirty_lap = false;
  bool finished = false;
  bool eliminated = false;
};

// Title-agnostic multi-mode race rules & timing director (ARCH-34).
class RaceDirector {
 public:
  void configure(const IRacingLineProvider& line_provider, const RaceRulesConfig& rules, size_t car_count);

  // Computes a clean 2-wide staggered starting grid behind start/finish along the spline.
  std::vector<GridSlotPose> build_starting_grid(size_t car_count, double row_spacing_m = 7.5,
                                                double lateral_offset_m = 2.0) const;

  void step(std::span<const drive::Vehicle* const> vehicles, double dt_seconds);

  void mark_dirty_lap(size_t car_index);

  const RaceRulesConfig& rules() const { return rules_; }
  const std::vector<RacerProgress>& standings() const { return racers_; }
  const RacerProgress* racer(size_t car_index) const;
  double race_clock_s() const { return race_clock_s_; }
  double lap_length_m() const { return lap_length_m_; }
  bool all_finished() const;

 private:
  RaceRulesConfig rules_{};
  std::vector<AiLinePoint> points_;
  std::vector<double> cum_s_;
  bool closed_ = true;
  double lap_length_m_ = 1000.0;
  double race_clock_s_ = 0.0;
  std::vector<RacerProgress> racers_;
};

// Generalized AI steering/speed/overtaking brain interface (ARCH-35).
struct AiDriverProfile {
  double skill = 0.85;            // 0.40 .. 1.05 corner speed multiplier
  double aggression = 0.50;       // 0.0 .. 1.0 overtake willingness
  double preferred_lane = 0.0;    // [-0.6 .. +0.6] half-width offset bias
  double pit_wear_threshold = 0.78;
  double pit_fuel_threshold = 0.14;
  int race_class_tier = 0;        // 0 = single-class, 1 = GT2, 2 = LMP2, 3 = LMP1
  double class_pace_scale = 1.0;  // scales target speed smoothly by class tier (e.g. LMP1 1.05x vs GT2 0.78x)
  bool yield_under_blue_flag = true;
};

struct BlueFlagTelemetry {
  bool blue_flag_active = false;
  bool overtaking_slower_class = false;
  double lateral_yield_offset_m = 0.0;
};

class IRacingAiBrain {
 public:
  virtual ~IRacingAiBrain() = default;
  virtual drive::Input compute_input(size_t self_index, const drive::Vehicle& self,
                                     std::span<const drive::Vehicle* const> field,
                                     const drive::ConsumablesState* consumables,
                                     drive::PitStopController* pit_ctrl, double dt_seconds) = 0;
};

// Unified AI brain consuming ANY IRacingLineProvider (OWTM .owt or FM3/FM4 MLPDataStart).
class UnifiedSplineAiBrain final : public IRacingAiBrain {
 public:
  UnifiedSplineAiBrain(const IRacingLineProvider& line_provider, AiDriverProfile profile = {});

  void set_field_class_tiers(std::vector<int> tiers);
  BlueFlagTelemetry last_blue_flag() const { return last_blue_flag_; }

  drive::Input compute_input(size_t self_index, const drive::Vehicle& self,
                             std::span<const drive::Vehicle* const> field,
                             const drive::ConsumablesState* consumables,
                             drive::PitStopController* pit_ctrl, double dt_seconds) override;

 private:
  size_t find_nearest_index(const drive::Vec3& pos) const;

  std::vector<AiLinePoint> points_;
  std::vector<double> target_speeds_;
  bool closed_ = true;
  const PitLaneData* pit_lane_ = nullptr;
  AiDriverProfile profile_{};
  size_t last_idx_ = 0;
  double avoid_offset_m_ = 0.0;
  std::vector<int> field_class_tiers_;
  BlueFlagTelemetry last_blue_flag_{};
};

}  // namespace race
