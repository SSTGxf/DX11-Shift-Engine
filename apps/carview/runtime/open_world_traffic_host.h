// Shared title-agnostic open-world traffic & roaming Festival AI / Drivatar runtime host.
// Owns traffic::Population, traffic::Bodies (full 4-wheel drive::Vehicle physics promotion),
// freeroam::FestivalManager, registered model slots, per-car CarLampState + tunnel roof probes,
// wheel spin integration, sub-tick pose interpolation, chase-camera OBB publication, and rewind.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "drive/contact.h"
#include "drive/lamps.h"
#include "drive/vehicle.h"
#include "freeroam/festival_ai.h"
#include "render/scene_types.h"
#include "traffic/bodies.h"
#include "traffic/population.h"

namespace carview {

struct TrafficModelSlot {
  int64_t car_id = 0;
  size_t scene_asset_idx = 0;
  std::string media_name;
  drive::CarParams params{};
  std::vector<std::array<float, 3>> oem_paints;
  std::array<std::array<float, 3>, 4> wheel_centres_body{{
      {-0.78f, 0.33f, 1.32f},
      {0.78f, 0.33f, 1.32f},
      {-0.78f, 0.33f, -1.32f},
      {0.78f, 0.33f, -1.32f},
  }};
  float wheel_radius = 0.33f;
  bool has_wheel_centres = false;
};

struct OpenWorldPoseSnap {
  drive::Vec3 pos{};
  drive::Quat rot{0.0, 0.0, 0.0, 1.0};
};

struct OpenWorldMapMarker {
  double world_x = 0.0;
  double world_z = 0.0;
  double heading_rad = 0.0;
  bool is_drivatar = false;
  bool is_h2h_rival = false;
  uint32_t actor_id = 0;
};

struct OpenWorldDrivatarTag {
  uint32_t id = 0;
  std::array<float, 3> position{};
  std::string name;
  std::string car_class;
  int pi = 0;
  bool in_h2h = false;
};

struct OpenWorldNearMissActor {
  uint64_t actor_key = 0;
  drive::Vec3 position{};
  drive::Vec3 velocity{};
  double heading_rad = 0.0;
  double speed_mps = 0.0;
  drive::Vec3 half_extents{0.95, 0.72, 2.25};
  bool is_drivatar = false;
};

struct OpenWorldH2hCandidate {
  bool valid = false;
  uint32_t drivatar_id = 0;
  std::string driver_name;
  std::string car_class;
  std::string car_media;
  int pi = 0;
  int64_t wager_credits = 0;
  double distance_m = 1e9;
  drive::Vec3 position{};
  double heading_rad = 0.0;
  double speed_mps = 0.0;
  bool in_activation_box = false;
};

struct OpenWorldDopplerSample {
  float passby_01 = 0.0f;
  float doppler_shift = 0.0f;
  double nearest_dist_m = 1e9;
  double closing_speed_mps = 0.0;
};

struct OpenWorldTrafficStepResult {
  double traffic_player_impulse = 0.0;
  double traffic_player_closing_speed = 0.0;
  freeroam::FestivalCollisionImpulse festival_collision{};
  bool h2h_finished = false;
  freeroam::HeadToHeadResult h2h_result{};
};

class OpenWorldTrafficHost {
 public:
  struct TunnelProbeCache {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    bool under_roof = false;
  };

  struct RewindSnapshot {
    bool valid = false;
    traffic::Population::Snapshot population;
    traffic::Bodies::Snapshot bodies;
    freeroam::FestivalManager::RewindSnapshot festival;
    std::map<uint32_t, OpenWorldPoseSnap> before_traffic;
    std::map<uint32_t, OpenWorldPoseSnap> before_drivatars;
    std::map<uint32_t, drive::CarLampState> traffic_lamps;
    std::map<uint32_t, drive::CarLampState> drivatar_lamps;
    std::map<uint32_t, float> traffic_wheel_spin;
    std::map<uint32_t, float> drivatar_wheel_spin;
    std::map<uint32_t, int64_t> locked_traffic_models;
    int hidden_drivatar_id = -1;
    double last_sim_time = 0.0;
  };

  OpenWorldTrafficHost();
  ~OpenWorldTrafficHost();
  OpenWorldTrafficHost(const OpenWorldTrafficHost&) = delete;
  OpenWorldTrafficHost& operator=(const OpenWorldTrafficHost&) = delete;

  void configure(const traffic::Roads* roads, const traffic::NavMap* nav, const traffic::TrafficConfig& cfg,
                 const std::vector<freeroam::FestivalRacerSpec>& roster, uint64_t seed = 1);

  void register_model(const TrafficModelSlot& slot);
  void clear_models();

  void clear_agents();
  void repopulate(const drive::Vec3& player_pos, const drive::Vec3& player_fwd, const drive::Ground& ground,
                  double tod_sec);

  OpenWorldTrafficStepResult step(double dt, double sim_time, drive::Vehicle& player_veh, const drive::Ground& ground,
                                  const std::vector<drive::Vehicle*>& race_ai, bool reset_ghost_active, double tod_sec,
                                  bool suppressed = false);

  void set_hidden_drivatar(int drivatar_id) { hidden_drivatar_id_ = drivatar_id; }
  int hidden_drivatar() const { return hidden_drivatar_id_; }

  void set_player_pi(int pi);
  void set_difficulty_scale(double scale);
  void set_challenges_enabled(bool enabled);

  void append_gpu_poses(const drive::Vec3& player_pos, double tod_sec, float blend_alpha,
                        std::vector<GpuCarPose>& out_poses) const;

  void collect_minimap_markers(std::vector<OpenWorldMapMarker>& out) const;
  void collect_drivatar_tags(std::vector<OpenWorldDrivatarTag>& out) const;
  void collect_near_miss_actors(std::vector<OpenWorldNearMissActor>& out) const;
  OpenWorldH2hCandidate nearest_h2h_candidate(const drive::Vec3& player_pos, double player_heading,
                                              double max_dist_m = 45.0, double sim_time = 0.0) const;
  OpenWorldDopplerSample compute_doppler_passby(const drive::Vec3& player_pos, const drive::Vec3& player_vel) const;

  void contact_bodies(std::vector<drive::ContactBody>& out, int group);

  RewindSnapshot capture_rewind() const;
  void restore_rewind(const RewindSnapshot& snap);

  bool configured() const { return roads_ != nullptr && population_ != nullptr; }
  size_t model_count() const { return models_.size(); }
  size_t traffic_count() const { return population_ ? population_->cars().size() : 0u; }
  size_t physics_body_count() const { return bodies_ ? bodies_->count() : 0u; }
  size_t drivatar_count() const { return festival_ ? festival_->cars().size() : 0u; }

  const traffic::Population* population() const { return population_.get(); }
  traffic::Population* population_mut() { return population_.get(); }
  const traffic::Bodies* bodies() const { return bodies_.get(); }
  traffic::Bodies* bodies_mut() { return bodies_.get(); }
  const freeroam::FestivalManager* festival() const { return festival_.get(); }
  freeroam::FestivalManager* festival_mut() { return festival_.get(); }
  const OpenWorldTrafficStepResult& last_step_result() const { return last_step_; }

  // Internal helpers shared between open_world_traffic_host.cpp and open_world_traffic_poses.cpp.
  static drive::Quat lane_orientation(double heading, double pitch, double roll);
  static OpenWorldPoseSnap blend_pose(const OpenWorldPoseSnap& a, const OpenWorldPoseSnap& b, double alpha);
  static bool probe_tunnel_roof(const drive::Ground* ground, const drive::Vec3& pos);
  static const drive::CarParams& default_sedan_params();

 private:
  void rebuild_subsystems();
  void sync_available_models();
  bool sample_ground_height(double x, double z, double y_hint, double& out_y) const;
  const TrafficModelSlot* resolve_traffic_slot(uint32_t car_id, int64_t model_id) const;
  const TrafficModelSlot* resolve_drivatar_slot(const freeroam::FestivalAiCar& fc) const;
  const drive::CarParams* lookup_model_params(int64_t model_id) const;
  void snapshot_before_poses();
  void update_lamps_and_wheels(double dt, double tod_sec, const drive::Vec3& player_pos, const drive::Ground& ground);
  void update_traffic_lamps_and_wheels(double dt, double tod_sec, const drive::Vec3& player_pos,
                                       const drive::Ground& ground);
  void update_drivatar_lamps_and_wheels(double dt, double tod_sec, const drive::Vec3& player_pos,
                                        const drive::Ground& ground);
  void publish_camera_obbs(const drive::Vec3& player_pos, const std::vector<traffic::ExternalVehicle>& race_obs) const;
  void prune_stale_car_maps();
  bool is_drivatar_hidden(uint32_t id) const { return hidden_drivatar_id_ >= 0 && int(id) == hidden_drivatar_id_; }

  const traffic::Roads* roads_ = nullptr;
  const traffic::NavMap* nav_ = nullptr;
  traffic::NavMap empty_nav_{};
  traffic::TrafficConfig config_{};
  std::vector<freeroam::FestivalRacerSpec> roster_;
  uint64_t seed_ = 1;
  int player_pi_ = 500;
  double difficulty_scale_ = 1.0;
  bool challenges_enabled_ = true;

  std::unique_ptr<traffic::Population> population_;
  std::unique_ptr<traffic::Bodies> bodies_;
  std::unique_ptr<freeroam::FestivalManager> festival_;
  const drive::Ground* active_ground_ = nullptr;

  std::vector<TrafficModelSlot> models_;
  std::map<int64_t, size_t> model_by_id_;
  std::map<std::string, size_t> model_by_media_;

  std::vector<std::pair<uint32_t, OpenWorldPoseSnap>> before_traffic_;
  std::vector<std::pair<uint32_t, OpenWorldPoseSnap>> before_drivatars_;
  std::map<uint32_t, drive::CarLampState> traffic_lamps_;
  std::map<uint32_t, drive::CarLampState> drivatar_lamps_;
  std::map<uint32_t, float> traffic_wheel_spin_;
  std::map<uint32_t, float> drivatar_wheel_spin_;
  std::map<uint32_t, TunnelProbeCache> traffic_tunnel_cache_;
  std::map<uint32_t, TunnelProbeCache> drivatar_tunnel_cache_;
  std::map<uint32_t, int64_t> locked_traffic_models_;

  int hidden_drivatar_id_ = -1;
  double last_sim_time_ = 0.0;
  OpenWorldTrafficStepResult last_step_{};
};

}  // namespace carview
