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
// 1. Multi-Car Rewind Ring Buffer (15.0 s @ 20 Hz = 300 frames)
// ---------------------------------------------------------------------------

struct RewindWorldFrame {
  double sim_time_s = 0.0;
  std::vector<drive::Vehicle> vehicles;
  std::vector<drive::ConsumablesState> consumables;
  std::vector<drive::PitStopController> pit_controllers;
};

class MultiCarRewindBuffer {
 public:
  static constexpr size_t kMaxFrames = 300;
  static constexpr double kSampleIntervalS = 0.05;  // 20 Hz -> 15.0 s window

  void reset();

  void record(double sim_time_s, const std::vector<drive::Vehicle>& vehicles,
              const std::vector<drive::ConsumablesState>& consumables,
              const std::vector<drive::PitStopController>& pits);

  bool can_rewind() const { return frames_.size() >= 2; }
  bool is_rewinding() const { return rewinding_; }

  bool begin_rewind();

  bool step_rewind(double dt_s, std::vector<drive::Vehicle>& vehicles,
                   std::vector<drive::ConsumablesState>& consumables,
                   std::vector<drive::PitStopController>& pits);

  void resume_from_rewind(std::vector<drive::Vehicle>& vehicles,
                          std::vector<drive::ConsumablesState>& consumables,
                          std::vector<drive::PitStopController>& pits,
                          double& out_sim_time_s);

  void cancel_rewind(std::vector<drive::Vehicle>& vehicles,
                     std::vector<drive::ConsumablesState>& consumables,
                     std::vector<drive::PitStopController>& pits,
                     double& out_sim_time_s);

  size_t frame_count() const { return frames_.size(); }
  double oldest_time_s() const { return frames_.empty() ? 0.0 : frames_.front().sim_time_s; }
  double newest_time_s() const { return frames_.empty() ? 0.0 : frames_.back().sim_time_s; }
  double current_scrub_time_s() const { return scrub_time_s_; }
  float scrub_progress_01() const;

 private:
  std::deque<RewindWorldFrame> frames_;
  bool rewinding_ = false;
  double scrub_time_s_ = 0.0;
};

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

struct DrivingAssistsConfig {
  bool abs = true;
  bool tcs = true;
  bool stm = true;
  bool autobrake = false;
  bool auto_shift = true;
  SuggestedLineMode suggested_line = SuggestedLineMode::kFull;

  static DrivingAssistsConfig assists_preset(std::string_view name);
};

DrivingAssistsConfig assists_preset(std::string_view name);

int difficulty_cr_bonus_pct(const DrivingAssistsConfig& cfg);

struct AssistTelemetry {
  bool abs_active = false;
  bool tcs_active = false;
  bool stm_active = false;
  bool autobrake_active = false;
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
