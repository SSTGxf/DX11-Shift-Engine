// Bundled GPU, UI, Audio, Input, Replay, and Race subsystems owned by GameSession.
// Separated from game_session.h to keep header include counts cleanly under the Q006 ceiling.
#pragma once

#include "audio/vfs_audio_host.h"
#include "drive/motorsport_sim.h"
#include "drive/surface_types.h"
#include "drive/vehicle.h"
#include "race/race_director.h"
#include "race/racing_line_provider.h"
#include "render/scene_host.h"
#include "render/showroom_camera.h"
#include "renderer.h"
#include "runtime/camera_rig.h"
#include "runtime/control_mapper.h"
#include "runtime/replay_rewind.h"
#include "screens/photo_mode_session.h"
#include "screens/shell_host.h"

namespace carview {

struct GameSessionSystems {
  Renderer renderer;
  SceneHost gpu_host{renderer};
  Ui4GpuBridge ui_bridge;
  DigitalGaugeRttHost gauge_host;
  MultiGameUi4Host ui4_host;
  MultiGameShell game_shell;
  RaceFlowController race_flow;
  VfsAudioHost audio_host;
  MultiGameInputHost input_host;
  MultiGameCameraRig cam_rig;
  MultiGameShowroomCamera showroom_cam;
  MultiGamePhotoMode photo_mode;
  DrivingAssistsConfig assists_cfg;
  AssistTelemetry last_assist_tel{};
  MultiCarRewindBuffer rewind_buf;
  MultiGameReplayDirector replay_dir;

  race::MlpCircuitData mlp;
  std::unique_ptr<race::MlpRacingLineProvider> mlp_provider;
  std::unique_ptr<race::OwtRacingLineProvider> owt_provider;
  const race::IRacingLineProvider* racing_line = nullptr;
  bool has_mlp = false;
  race::RaceDirector director;
  std::vector<race::GridSlotPose> grid;

  drive::FlatGround fallback_ground{0.0};
  const drive::Ground* ground = &fallback_ground;
  drive::SurfacePhysicsTable surface_table;
  drive::HandlingPolicyConfig handling_policy{};
  drive::MotorsportTuning tuning{};
  drive::CarParams base_params{};
  drive::CarParams player_stock_params{};

  std::vector<std::unique_ptr<drive::Vehicle>> vehicles;
  std::vector<std::array<float, 3>> car_half_extents;
  std::vector<double> car_offroad_front_grip;
  std::vector<double> car_offroad_rear_grip;
  std::vector<double> car_offroad_power;
  std::vector<drive::Vehicle::DamageMods> car_sim_damage;
  std::vector<drive::ConsumablesState> consumables;
  std::vector<drive::PitStopController> pit_ctrls;
  std::vector<std::unique_ptr<race::UnifiedSplineAiBrain>> brains;
  std::vector<std::array<float, 3>> car_paints;
  std::vector<VehicleVisualEffectsState> field_fx;
  std::vector<int> grid_class_tiers;
  std::vector<std::array<float, 3>> pit_in_spline;
  std::vector<std::array<float, 3>> pit_out_spline;
};

}  // namespace carview
