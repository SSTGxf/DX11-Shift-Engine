// FH2 Free-Roam Skill Chain Tracker (Speed, Drift/E-Drift, Near Miss, Air/Kangaroo,
// Wreckage/Landscaping, Burnout/Donut, Drafting, Clean Pass/Trading Paint, Extra Life,
// Skill Song 2x multiplier, and Rewind snapshots).
// Clean-room C++20; zero Vulkan/SDL dependencies; 100% headless-testable.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "drive/vehicle.h"

namespace carview {

struct OpenWorldNearMissActor;

struct RoadCollisionEvent {
  double relative_speed_mps = 0.0;
  double impulse_ns = 0.0;
  bool is_drivatar = false;
  size_t actor_index = 0;
  uint32_t actor_id = 0;
  bool involves_player = false;
  size_t race_ai_index = 0;
  drive::Vec3 contact_point{};
  drive::Vec3 contact_normal{};
};

struct SkillChainBankEvent {
  bool banked = false;
  int64_t base_score = 0;
  double base_multiplier = 1.0;
  double effective_multiplier = 1.0;
  bool skill_song_active = false;
  int64_t total_banked_score = 0;
};

struct SkillChainStepContext {
  const drive::Vehicle* player = nullptr;
  std::span<const OpenWorldNearMissActor> road_actors{};
  std::span<const drive::Vehicle* const> opponents{};
  std::span<const RoadCollisionEvent> collisions{};
  double sim_time_s = 0.0;
  double perk_max_mult_bonus = 0.0;  // 0.0 -> 5.0x base cap; 1.0 -> 6.0x base cap
  bool skill_song_active = false;
  bool has_extra_life_perk = false;
  bool auto_bank_on_idle = true;
};

struct OpponentPassState {
  double last_lon_m = 0.0;
  bool valid = false;
  bool was_ahead = false;
  double pass_cooldown_s = 0.0;
  double recent_brush_timer_s = 0.0;
};

struct SkillChainSnapshot {
  int64_t base_score = 0;
  double multiplier = 1.0;
  double combo_timer_s = 0.0;
  bool skill_song_active = false;
  double perk_max_mult_bonus = 0.0;
  std::string last_skill_label;
  int last_skill_pts = 0;
  bool chain_broken_event = false;
  bool extra_life_used = false;
  double step_skill_delta = 0.0;
  double step_drift_delta = 0.0;
  int step_near_miss_delta = 0;
  float banked_toast_timer = 0.0f;
  std::string banked_toast_title;
  std::string banked_toast_detail;

  double sim_time_s = 0.0;
  double speed_sustain_s = 0.0;
  double speed_cd_s = 0.0;
  double drift_sustain_s = 0.0;
  double drift_cd_s = 0.0;
  double airborne_s = 0.0;
  double kangaroo_cd_s = 0.0;
  std::vector<double> air_landing_times;
  int smash_combo_count = 0;
  double smash_combo_timer_s = 0.0;
  double burnout_sustain_s = 0.0;
  double burnout_cd_s = 0.0;
  double donut_accum_rad = 0.0;
  double donut_cd_s = 0.0;
  int donut_tier = 0;
  double draft_sustain_s = 0.0;
  double draft_cd_s = 0.0;
  std::vector<std::pair<uint64_t, double>> near_miss_cooldowns;
  std::vector<OpponentPassState> opponent_states;
  bool impact_count_init = false;
  uint64_t last_body_impact_count = 0;
};

class Fh2SkillChainTracker {
 public:
  static constexpr double kBankIdleSec = 5.0;
  static constexpr double kBaseMaxMultiplier = 5.0;
  static constexpr double kHardCollisionThresholdMps = 11.0;  // ~40 km/h
  static constexpr double kNearMissMaxGapM = 3.5;
  static constexpr double kNearMissMinSpeedKmh = 65.0;
  static constexpr double kAirMinDurationSec = 0.35;
  static constexpr double kDraftMaxDistM = 18.0;
  static constexpr double kDraftMinSpeedKmh = 110.0;

  // Live chain & HUD state.
  int64_t base_score = 0;
  double multiplier = 1.0;
  double combo_timer_s = 0.0;
  bool skill_song_active = false;
  std::string last_skill_label;
  int last_skill_pts = 0;
  bool chain_broken_event = false;
  bool extra_life_used = false;

  // Per-step deltas for Bucket Lists and Fh2OpenWorldSession.
  double step_skill_delta = 0.0;
  double step_drift_delta = 0.0;
  int step_near_miss_delta = 0;

  // HUD toast state for Banking / Extra Life / Chain Broken.
  float banked_toast_timer = 0.0f;
  std::string banked_toast_title;
  std::string banked_toast_detail;

  void reset_chain();
  void reset_all();

  void set_perk_max_mult_bonus(double bonus);
  void set_skill_song_active(bool active) { skill_song_active = active; }

  double max_base_multiplier() const { return kBaseMaxMultiplier + std::max(0.0, perk_max_mult_bonus_); }
  double effective_multiplier() const { return multiplier * (skill_song_active ? 2.0 : 1.0); }
  float combo_timer_remaining_01() const;

  void award_skill(std::string_view label, int pts, double mult_step);

  // Evaluates all FH2 driving skills, collision breaks, and idle banking for one step.
  SkillChainBankEvent step(double dt_s, const SkillChainStepContext& ctx);

  // Triggered when the player smashes fences, props, or bushes.
  void on_smashable_broken(int points, bool is_landscaping);

  // Evaluates a hard impact (>= 11.0 m/s): consumes Extra Life perk once per chain if owned,
  // otherwise breaks the active chain and sets `chain_broken_event = true`.
  bool on_hard_collision(double rel_speed_mps, bool has_extra_life_perk);

  // Records a light side-by-side paint brush against an active race/H2H opponent so an overtake
  // triggers "TRADING PAINT" instead of "CLEAN PASS".
  void on_opponent_paint_brush(size_t opponent_index, double rel_speed_mps);

  // Immediately banks the current active chain (if base_score > 0) and resets it.
  SkillChainBankEvent bank_now();

  SkillChainSnapshot capture_snapshot() const;
  void restore_snapshot(const SkillChainSnapshot& snap);

 private:
  struct PlayerMotion {
    drive::Vec3 pos{};
    drive::Vec3 vel{};
    drive::Vec3 fwd{};
    drive::Vec3 right{};
    double fwd_speed_mps = 0.0;
    double speed_kmh = 0.0;
    int grounded_wheels = 0;
    double max_wheel_slip_ratio = 0.0;
    double max_wheel_slip_angle = 0.0;
    double max_wheelspin_excess = 0.0;
  };

  static PlayerMotion sample_player_motion(const drive::Vehicle& player);
  bool can_near_miss(uint64_t key) const;
  void mark_near_miss(uint64_t key, double cooldown_s = 4.0);
  void tick_internal_timers(double dt_s);
  void eval_speed_and_drift(double dt_s, const drive::Vehicle& player, const PlayerMotion& m, bool hard_crash);
  void eval_air_and_stunts(double dt_s, const drive::Vehicle& player, const PlayerMotion& m, bool hard_crash);
  void eval_near_miss(const SkillChainStepContext& ctx, const drive::Vehicle& player, const PlayerMotion& m,
                      bool hard_crash);
  void eval_drafting(double dt_s, const SkillChainStepContext& ctx, const drive::Vehicle& player, const PlayerMotion& m,
                     bool hard_crash);
  void eval_opponent_passes(const SkillChainStepContext& ctx, const drive::Vehicle& player, const PlayerMotion& m,
                            bool hard_crash);

  double perk_max_mult_bonus_ = 0.0;
  double sim_time_s_ = 0.0;

  double speed_sustain_s_ = 0.0;
  double speed_cd_s_ = 0.0;

  double drift_sustain_s_ = 0.0;
  double drift_cd_s_ = 0.0;

  double airborne_s_ = 0.0;
  double kangaroo_cd_s_ = 0.0;
  std::vector<double> air_landing_times_;

  int smash_combo_count_ = 0;
  double smash_combo_timer_s_ = 0.0;

  double burnout_sustain_s_ = 0.0;
  double burnout_cd_s_ = 0.0;
  double donut_accum_rad_ = 0.0;
  double donut_cd_s_ = 0.0;
  int donut_tier_ = 0;

  double draft_sustain_s_ = 0.0;
  double draft_cd_s_ = 0.0;

  std::vector<std::pair<uint64_t, double>> near_miss_cooldowns_;
  std::vector<OpponentPassState> opponent_states_;

  bool impact_count_init_ = false;
  uint64_t last_body_impact_count_ = 0;
};

}  // namespace carview
