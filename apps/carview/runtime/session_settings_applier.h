// Shared title-agnostic live settings applier & boot hydrator for GameSession.
// Applies SettingsPage values live across Renderer, Showroom, SDL_Window,
// DrivingAssistsConfig, MultiGameInputHost, MultiGameCameraRig,
// MultiCarRewindBuffer, MultiGameShell, VfsAudioHost, and per-title audio hooks,
// and persists merged tokens to settings.txt when requested.
#pragma once

#include <functional>
#include <string>
#include <vector>

struct SDL_Window;

namespace carview {

namespace modern {
class FramePacer;
struct GraphicsSettings;
}  // namespace modern

struct AudioConfig;
struct DrivingAssistsConfig;
class MultiCarRewindBuffer;
class MultiGameCameraRig;
class MultiGameInputHost;
class MultiGameShell;
class Renderer;
class SettingsPage;
class Showroom;
class VfsAudioHost;

struct SessionSettingsTargets {
  Renderer* renderer = nullptr;
  Showroom* showroom = nullptr;
  SDL_Window* win = nullptr;
  DrivingAssistsConfig* assists = nullptr;
  MultiGameInputHost* input_host = nullptr;
  MultiGameCameraRig* cam_rig = nullptr;
  MultiCarRewindBuffer* rewind_buf = nullptr;
  MultiGameShell* shell = nullptr;
  VfsAudioHost* audio_host = nullptr;
  bool* live_metric_units = nullptr;
  AudioConfig* live_audio_cfg = nullptr;
  modern::FramePacer* frame_pacer = nullptr;
  double display_hz = 60.0;
  std::function<void()> on_assists_changed;
  std::function<void(const AudioConfig&)> on_audio_changed;
  std::function<void(const modern::GraphicsSettings&)> on_lod_and_draw_distance;
};

// Loads merged startup tokens into `page`, applies all settings live without
// rewriting disk, and marks `page` clean.
void hydrate_session_settings(SettingsPage& page, const std::vector<std::string>& merged_tokens,
                              const SessionSettingsTargets& t);

// Applies all display/graphics, gameplay/assists/controls, and audio settings
// from `page` live to every non-null target in `t`. When `persist_to_disk` is
// true and `!settings_file_disabled()`, writes `page.tokens()` to
// `settings_path()`. Returns true on success.
bool apply_session_settings_live(const SettingsPage& page, const SessionSettingsTargets& t, bool persist_to_disk,
                                 std::string* notice_out = nullptr);

}  // namespace carview
