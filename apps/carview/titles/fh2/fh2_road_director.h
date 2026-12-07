// FH2 Free-Roam Road Gameplay Systems:
//  1. Fh2RoadAiSystem      - Collidable Anthem traffic & roaming Drivatars with 3D OBB SAT
//                            impulse physics, stun/spinout recovery, and Rewind snapshots.
//  2. Fh2HeadToHeadDuel    - Physical rival drive::Vehicle steered by race::UnifiedSplineAiBrain
//                            along a road/destination spline to a 3D finish arch, with Rewind snapshots.
//  3. Fh2SkillChainTracker - Full retail FH2 Skill Chain evaluator (in titles/fh2/fh2_skill_chain.h).
// Clean-room C++20; zero Vulkan/SDL dependencies; 100% headless-testable.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "drive/vehicle.h"
#include "race/race_director.h"
#include "race/racing_line_provider.h"
#include "titles/fh2/fh2_skill_chain.h"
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
  bool grounded_once = false;
  double ground_x = 0.0;
  double ground_z = 0.0;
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
  bool grounded_once = false;
  double ground_x = 0.0;
  double ground_z = 0.0;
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

  bool has_spawn_clearance(const drive::Vec3& player_pos, double x, double z, double min_player_d,
                           double min_car_d) const;
  static bool place_agent_on_road(const traffic::Roads* roads, const world::ICollisionWorld& col,
                                  const drive::Vec3& player_pos, int road_idx, double s, int dir, double lat,
                                  drive::Vec3& out_pos, drive::Quat& out_ori, double& out_head);
  bool try_add_traffic_at_walk(const traffic::Roads* roads, const world::ICollisionWorld& col,
                               const drive::Vec3& player_pos, int player_road, double player_s, double dist_along,
                               int walk_dir, int travel_dir, double speed_mps);
  void populate_traffic_from_segments(const traffic::Roads& roads, const world::ICollisionWorld& col,
                                      const drive::Vec3& player_pos);
  void populate_traffic_fallback(const world::ICollisionWorld& col, const drive::Vec3& player_pos,
                                 double player_heading);
  void populate_drivatars(const traffic::Roads* roads, const world::ICollisionWorld& col, const drive::Vec3& player_pos,
                          double player_heading, int player_road, double player_s, int player_dir);

  bool nearest_obstacle_ahead(uint32_t self_id, const drive::Vec3& pos, double heading, const drive::Vec3& player_pos,
                              double player_heading, double player_speed, double& out_gap, double& out_speed) const;
  void recycle_agent(const traffic::Roads* roads, const world::ICollisionWorld& col, const drive::Vec3& player_pos,
                     double player_heading, uint32_t id, int& road_io, double& s_io, int& dir_io, drive::Vec3& pos_io,
                     drive::Vec3& vel_io, drive::Quat& ori_io, double& head_io, double& yaw_rate_io, double& stun_io,
                     double& spin_io, double cruise_spd, double min_r, double max_r);
  void step_traffic_agent(double dt, const traffic::Roads* roads, const world::ICollisionWorld& col,
                          const drive::Vec3& player_pos, double player_heading, double player_speed,
                          Fh2TrafficAgent& t);
  void step_drivatar_agent(double dt, const traffic::Roads* roads, const world::ICollisionWorld& col,
                           const drive::Vec3& player_pos, double player_heading, double player_speed,
                           Fh2DrivatarAgent& dr);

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

}  // namespace carview
