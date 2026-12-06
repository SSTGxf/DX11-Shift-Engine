// FH2 Free-Roam Road Gameplay Systems:
//  1. Fh2RoadAiSystem      - Collidable Anthem traffic & roaming Drivatars with 3D OBB SAT
//                            impulse physics, stun/spinout recovery, and Rewind snapshots.
//  2. Fh2HeadToHeadDuel    - Physical rival drive::Vehicle steered by race::UnifiedSplineAiBrain
//                            along a road/destination spline to a 3D finish arch, with Rewind snapshots.
//  3. Fh2SkillChainTracker - Full retail FH2 Skill Chain evaluator (Speed, Drift/E-Drift, Near Miss,
//                            Air/Kangaroo, Wreckage/Landscaping, Burnout/Donut, Drafting,
//                            Clean Pass/Trading Paint), Extra Life perk shield, collision chain break,
//                            Skill Song 2x multiplier, and Rewind snapshots.
// Clean-room C++20; zero Vulkan/SDL dependencies; 100% headless-testable.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "drive/vehicle.h"
#include "race/race_director.h"
#include "race/racing_line_provider.h"
#include "traffic/roads.h"
#include "world/world_backend.h"

namespace carview {

// Quaternion product normalized to unit length.
drive::Quat quat_mul_norm(const drive::Quat& a, const drive::Quat& b);

// Samples 4 wheel contact heights around (x, z, heading) to compute grounded chassis height + pitch/roll.
void ground_road_vehicle_4wheels(const world::ICollisionWorld& col, double x, double z, double fallback_y,
                                 double heading, double& out_y, drive::Quat& out_ori);

// ---------------------------------------------------------------------------
// 1. Collidable Fh2RoadAiSystem (Traffic + Roaming Drivatars)
// ---------------------------------------------------------------------------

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

struct Fh2TrafficAgent {
  uint32_t id = 0;
  int road = -1;
  int dir = 1;
  double s = 0.0;
  double lateral = 2.2;
  double speed = 16.0;
  double base_speed = 17.0;
  double accel = 0.0;
  drive::Vec3 position{};
  drive::Vec3 velocity{};
  drive::Quat orientation{};
  double heading = 0.0;
  double yaw_rate = 0.0;
  double steer_angle = 0.0;
  double wheel_spin = 0.0;
  drive::Vec3 half_extents{0.95, 0.72, 2.25};  // m (width/2, height/2, length/2)
  double mass_kg = 1450.0;
  double stun_timer_s = 0.0;
  double spin_yaw_rate = 0.0;
  double last_hit_time_s = -1000.0;
  bool braking = false;
  bool active = false;
  size_t asset_slot = 0;
  std::array<float, 3> paint{0.82f, 0.84f, 0.86f};
};

struct Fh2DrivatarAgent {
  uint32_t id = 0;
  std::string name;
  std::string car_class;
  int pi = 800;
  int road = -1;
  int dir = 1;
  double s = 0.0;
  double lateral = 2.2;
  double target_lateral = 2.2;
  double speed = 28.0;
  double base_speed = 30.0;
  double accel = 0.0;
  drive::Vec3 position{};
  drive::Vec3 velocity{};
  drive::Quat orientation{};
  double heading = 0.0;
  double yaw_rate = 0.0;
  double steer_angle = 0.0;
  double wheel_spin = 0.0;
  drive::Vec3 half_extents{0.95, 0.72, 2.25};  // m (width/2, height/2, length/2)
  double mass_kg = 1520.0;
  double stun_timer_s = 0.0;
  double spin_yaw_rate = 0.0;
  double last_hit_time_s = -1000.0;
  bool braking = false;
  bool active = false;
  size_t asset_slot = 0;
  std::array<float, 3> paint{0.86f, 0.11f, 0.10f};
};

struct RoadAiSnapshot {
  std::vector<Fh2TrafficAgent> traffic;
  std::vector<Fh2DrivatarAgent> drivatars;
  uint64_t rng = 0x464832524F414453ULL;
  bool initialized = false;
};

class Fh2RoadAiSystem {
 public:
  static constexpr size_t kTrafficTargetCount = 14u;
  static constexpr size_t kDrivatarCount = 6u;
  static constexpr double kEuroRightLaneM = 2.2;
  static constexpr double kStunMinSec = 2.5;
  static constexpr double kStunMaxSec = 4.0;

  void reset();

  void populate_initial(const traffic::Roads* roads, const world::ICollisionWorld& col, const drive::Vec3& player_pos,
                        double player_heading);

  void step(double dt, const traffic::Roads* roads, const world::ICollisionWorld& col, const drive::Vec3& player_pos,
            double player_heading, double player_speed);

  // Resolves 3D OBB collisions between player + active race AI vehicles and all active traffic/Drivatar actors.
  // Applies realistic positional separation and momentum/angular impulse to both sides, knocks struck road cars
  // into a damped skid/spinout stun state (2.5-4.0 s), and appends collision events to `out_events`.
  void resolve_player_and_ai_collisions(drive::Vehicle& player, std::span<drive::Vehicle*> race_ai, double sim_time_s,
                                        std::vector<RoadCollisionEvent>& out_events);

  // Walks forward along an Anthem.nav road through connected junctions; returns false on dead-end.
  static bool walk_along(const traffic::Roads& roads, int& road_idx, double& s, int& dir, double dist_m,
                         uint32_t branch_salt);

  RoadAiSnapshot capture_snapshot() const;
  void restore_snapshot(const RoadAiSnapshot& snap);

  const std::vector<Fh2TrafficAgent>& traffic() const { return traffic_; }
  std::vector<Fh2TrafficAgent>& traffic_mut() { return traffic_; }
  const std::vector<Fh2DrivatarAgent>& drivatars() const { return drivatars_; }
  std::vector<Fh2DrivatarAgent>& drivatars_mut() { return drivatars_; }
  bool initialized() const { return initialized_; }

 private:
  static double wrap_angle(double a);
  static double lerp_angle(double a, double b, double t);
  uint32_t next_rand_u32();

  std::vector<Fh2TrafficAgent> traffic_;
  std::vector<Fh2DrivatarAgent> drivatars_;
  uint64_t rng_ = 0x464832524F414453ULL;
  bool initialized_ = false;
};

// ---------------------------------------------------------------------------
// 2. Physical Fh2HeadToHeadDuel (Real drive::Vehicle + UnifiedSplineAiBrain)
// ---------------------------------------------------------------------------

enum class H2hWinner : uint8_t {
  kNone = 0,
  kPlayer = 1,
  kRival = 2,
};

struct H2hSnapshot {
  bool active = false;
  bool finished = false;
  H2hWinner winner = H2hWinner::kNone;
  bool rival_settled = false;
  std::string rival_name;
  int64_t stake_cr = 5000;
  uint8_t ai_difficulty = 50;
  drive::Vec3 start_pos{};
  double start_heading = 0.0;
  drive::Vec3 finish_pos{};
  double finish_heading_rad = 0.0;
  std::vector<std::array<float, 3>> route_pts;
  double total_distance_m = 0.0;
  double player_dist_to_finish_m = 0.0;
  double rival_dist_to_finish_m = 0.0;
  double player_lead_m = 0.0;
  double elapsed_s = 0.0;
  double step_accum_s = 0.0;
  std::optional<drive::Vehicle> rival_vehicle;
};

class Fh2HeadToHeadDuel {
 public:
  static constexpr double kFinishArchRadiusM = 18.0;

  void start(const drive::CarParams& rival_params, const drive::Vec3& start_pos, double start_heading,
             const drive::Vec3& finish_pos, const std::vector<std::array<float, 3>>& route_pts, std::string rival_name,
             int64_t stake_cr, uint8_t ai_difficulty);

  // Steps the physical rival drive::Vehicle at Vehicle::kStep driven by UnifiedSplineAiBrain,
  // updates live distances/lead, and detects winner crossing within kFinishArchRadiusM (18 m).
  void step(double dt_s, const drive::Ground& ground, const drive::Vehicle& player);

  void cancel();
  void reset();

  drive::Vehicle* rival_vehicle() { return rival_vehicle_.get(); }
  const drive::Vehicle* rival_vehicle() const { return rival_vehicle_.get(); }

  bool active() const { return active_; }
  bool finished() const { return finished_; }
  H2hWinner winner() const { return winner_; }
  bool player_won() const { return winner_ == H2hWinner::kPlayer; }
  bool rival_won() const { return winner_ == H2hWinner::kRival; }

  const std::string& rival_name() const { return rival_name_; }
  int64_t stake_cr() const { return stake_cr_; }
  uint8_t ai_difficulty() const { return ai_difficulty_; }
  const drive::Vec3& start_pos() const { return start_pos_; }
  const drive::Vec3& finish_pos() const { return finish_pos_; }
  double finish_heading_rad() const { return finish_heading_rad_; }
  double total_distance_m() const { return total_distance_m_; }
  double player_dist_to_finish_m() const { return player_dist_to_finish_m_; }
  double rival_dist_to_finish_m() const { return rival_dist_to_finish_m_; }
  double player_lead_m() const { return player_lead_m_; }
  double elapsed_s() const { return elapsed_s_; }

  H2hSnapshot capture_snapshot() const;
  void restore_snapshot(const H2hSnapshot& snap);

 private:
  void build_spline_and_brain();
  void update_distances_and_finish(const drive::Vehicle& player);

  bool active_ = false;
  bool finished_ = false;
  H2hWinner winner_ = H2hWinner::kNone;
  bool rival_settled_ = false;

  std::string rival_name_;
  int64_t stake_cr_ = 5000;
  uint8_t ai_difficulty_ = 50;
  drive::Vec3 start_pos_{};
  double start_heading_ = 0.0;
  drive::Vec3 finish_pos_{};
  double finish_heading_rad_ = 0.0;
  std::vector<std::array<float, 3>> route_pts_;

  double total_distance_m_ = 0.0;
  double player_dist_to_finish_m_ = 0.0;
  double rival_dist_to_finish_m_ = 0.0;
  double player_lead_m_ = 0.0;
  double elapsed_s_ = 0.0;
  double step_accum_s_ = 0.0;

  std::unique_ptr<drive::Vehicle> rival_vehicle_;
  std::unique_ptr<race::OwtRacingLineProvider> line_provider_;
  std::unique_ptr<race::UnifiedSplineAiBrain> ai_brain_;
};

// ---------------------------------------------------------------------------
// 3. Full Retail Fh2SkillChainTracker
// ---------------------------------------------------------------------------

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
  const Fh2RoadAiSystem* road_ai = nullptr;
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
  // Returns true if the active chain was broken.
  bool on_hard_collision(double rel_speed_mps, bool has_extra_life_perk);

  // Records a light side-by-side paint brush against an active race/H2H opponent so an overtake
  // triggers "TRADING PAINT" instead of "CLEAN PASS".
  void on_opponent_paint_brush(size_t opponent_index, double rel_speed_mps);

  // Immediately banks the current active chain (if base_score > 0) and resets it.
  SkillChainBankEvent bank_now();

  SkillChainSnapshot capture_snapshot() const;
  void restore_snapshot(const SkillChainSnapshot& snap);

 private:
  bool can_near_miss(uint64_t key) const;
  void mark_near_miss(uint64_t key, double cooldown_s = 4.0);
  void tick_internal_timers(double dt_s);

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
