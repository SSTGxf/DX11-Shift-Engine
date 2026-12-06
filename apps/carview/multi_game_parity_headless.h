// Headless SPVA parity runner for multi-game titles (FH2 / FM3 / FM4):
// supports `--parity-retail`, `--fh1test`, `--fh1test-out`, `--camera-lock`,
// `--physics-jsonl`, `--dump-ui-tree` (GPU pixel-tight `.mask.png` + `.ui.json`),
// `--export-profile-out`, and deterministic WAV capture.
#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

#include "audio/live_multi_title_mixer.h"
#include "drive/cameras.h"
#include "drive/controls.h"
#include "drive/vehicle.h"
#include "drive_cli.h"
#include "fh1test_ui_dump.h"
#include "games/fh2/fh2_profile_export.h"
#include "ui.h"
#include "ui4_gpu_bridge.h"

struct sqlite3;
namespace shift::vfs {
class VirtualFileSystem;
}
namespace world {
struct TodState;
}

namespace carview {

class Renderer;
struct PostSettings;

struct MultiGameParityFrame {
  float vp[16]{};
  std::array<float, 3> eye{0.0f, 0.0f, 0.0f};
  bool is_cockpit = false;
  bool hide_hud = false;
  std::string cam_name;
  float near_z = 0.25f;
  float far_z = 4500.0f;
  float proj00 = 1.0f;
  float proj11 = 1.0f;
};

struct MultiGameHeadlessParityCallbacks {
  // Advances one 1/60s simulation step (interactive_player=true for .fh1test XInput).
  std::function<void(int step, bool interactive_player, const drive::Input& input)> step_sim;
  // Builds camera view/projection (or uses camera_lock when supplied).
  std::function<void(int step, const drive::CameraView* lock_view, MultiGameParityFrame& out)> eval_camera;
  // Builds UI draw list + semantic text nodes for the current screen/HUD state.
  std::function<void(int step, const MultiGameParityFrame& cam, ui::List& out_ui,
                     std::vector<Fh1UiTextNode>& out_nodes)>
      build_ui;
  // Syncs GPU scene, poses, ToD, post/LUT, and renders RGBA offscreen frame.
  std::function<bool(int step, const MultiGameParityFrame& cam, const ui::List& ui_list, std::vector<uint8_t>& out_rgba,
                     std::string& err)>
      render_frame;
  // Samples current frame audio telemetry for LiveMultiTitleMixer WAV export.
  std::function<audio::LiveAudioTelemetry(bool handbrake)> sample_audio;
  // Writes WAV capture synchronously.
  std::function<bool(const std::filesystem::path& wav_path, const std::vector<audio::LiveAudioTelemetry>& frames,
                     std::string& summary)>
      write_audio_wav;
  // Switches active UI screen on Start/Back/Menu button edges in .fh1test scripts.
  std::function<void(MultiGameUiScreen screen)> set_ui_screen;
  std::function<MultiGameUiScreen()> get_ui_screen;
  // Exports binary retail profile (ForzaProfile.body + PlayerDatabase.sqlite) when requested.
  std::function<void(const std::filesystem::path& out_dir)> export_profile;
  // Returns player vehicle pointer for 60 Hz physics JSONL telemetry.
  std::function<const drive::Vehicle*()> player_vehicle;
};

// Indexes FH2 single-player SQLite parity tables, `.str` string tables,
// Southern Europe `.fev` audio banks, and single-player UI4 scene registry.
void init_fh2_parity_runtime(const shift::vfs::VirtualFileSystem& vfs, sqlite3* catalog_db,
                             std::string_view locale_code);

// Applies fitted retail FH2 Career_Garage upgrades (weight, power, torque,
// redline, tyre compound) onto CarParams so SPVA physics runs match the oracle car.
void apply_fh2_profile_upgrades(const shift::games::fh2::Fh2ActiveCarUpgrades& u, drive::CarParams& params);

// Applies FH2 retail night-exposure calibration under `--parity-retail`.
void apply_fh2_retail_render_calibration(const DriveConfig& cfg, const world::TodState& tod_state, PostSettings& ps);

// Resolves FH2 retail garage paint color (e.g. burnt orange for active R8 / 2-Eleven).
std::array<float, 3> resolve_fh2_retail_paint(const shift::games::fh2::Fh2RetailProfileMirror& mirror, bool has_mirror,
                                              std::string_view media_name, std::array<float, 3> fallback);

// Exports live-mutated FH2 retail profile snapshot (ForzaProfile.body + PlayerDatabase.sqlite).
void export_fh2_profile_snapshot(shift::games::fh2::Fh2RetailProfileMirror& mirror, bool has_mirror,
                                 const std::string& active_car_label, double driven_m, double peak_spd_mps,
                                 const std::filesystem::path& out_dir, const std::filesystem::path& import_dir);

// Scores a candidate car body .xds atlas member (honoring Combo_Colors BaseTexture variants).
int score_car_body_atlas(std::string_view base_lower, std::string_view media_name, bool loaded_lod0);

// Appends screen-accurate semantic FH2 UI anchor boxes for `.ui.json` verification.
void append_fh2_ui_anchor_nodes(MultiGameUiScreen screen, uint32_t fb_w, uint32_t fb_h, double speed_disp, int gear,
                                const std::string& car_label, const std::string& hub_name,
                                std::vector<Fh1UiTextNode>& out_nodes);

// Executes the multi-game headless loop (standard multi-shot OR lockstep `.fh1test`
// SPVA parity capture) and returns 0 on success.
int run_multi_game_headless_parity(const DriveConfig& cfg, Renderer& renderer, const std::string& game_id,
                                   const std::string& badge, uint32_t fb_w, uint32_t fb_h,
                                   const MultiGameHeadlessParityCallbacks& cb);

}  // namespace carview
