// Bridges Shift's unified Fh2LiveAudioEngine into MultiGameAudioHost's SDL3
// callback and deterministic headless/FTUE audio tap (AUD-201).
//
// Keeps multi_game_audio_host.h at +0 LOC by registering the active FH2 live
// engine and PCM tap hook externally by MultiGameAudioHost* pointer.
#pragma once

#include <cstddef>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include "audio/live_multi_title_mixer.h"
#include "drive/vehicle.h"
#include "games/fh2/fh2_live_audio_engine.h"

namespace shift::catalog {
class IRacingCatalog;
}

namespace carview {

class MultiGameAudioHost;

class Fh2LiveAudioBridge {
 public:
  Fh2LiveAudioBridge() = default;
  ~Fh2LiveAudioBridge();

  Fh2LiveAudioBridge(const Fh2LiveAudioBridge&) = delete;
  Fh2LiveAudioBridge& operator=(const Fh2LiveAudioBridge&) = delete;

  // Initializes Fh2LiveAudioEngine and binds it to `host` so SDL3's audio
  // callback renders directly from Fh2LiveAudioEngine instead of the generic
  // multi-title mixer.
  bool attach_fh2(MultiGameAudioHost* host, const std::filesystem::path& disc_root,
                  const std::filesystem::path& cache_dir, const std::string& car_media,
                  const shift::games::fh2::Fh2ActiveCarUpgrades& upgrades, double idle_rpm, double redline_rpm,
                  const drive::Vec3& spawn_pos, bool wait_for_sfx_decode, std::string* note = nullptr);

  // Attaches a generic tap-only hook for non-FH2 titles when --audio-tap is active.
  void attach_tap_only(MultiGameAudioHost* host, const std::filesystem::path& wav_path, double max_seconds = 60.0);

  void enable_pcm_tap(const std::filesystem::path& wav_path, double max_seconds = 60.0, bool include_preroll = false);
  bool flush_pcm_tap(std::string* summary = nullptr);

  bool swap_car(const std::string& car_media, const shift::games::fh2::Fh2ActiveCarUpgrades& upgrades, double idle_rpm,
                double redline_rpm, std::string* note = nullptr);

  void push_vehicle(const drive::Vehicle& vehicle, bool muted, bool vo_ducking);
  void sync_music_pcm(std::shared_ptr<const std::vector<float>> stereo_pcm, int src_rate);
  void set_music_gain(float gain);

  // Renders `frames` stereo samples synchronously (used by headless/FTUE steps
  // to drive the exact same RT render_stereo_block path as SDL3 playback).
  void step_offline_frames(size_t frames);

  bool fh2_active() const { return engine_ && engine_->active(); }
  shift::games::fh2::Fh2LiveAudioEngine* engine() { return engine_.get(); }
  void detach();

 private:
  MultiGameAudioHost* host_ = nullptr;
  std::unique_ptr<shift::games::fh2::Fh2LiveAudioEngine> engine_;
  std::filesystem::path generic_tap_path_;
  std::vector<float> generic_tap_pcm_;
  size_t generic_tap_cap_frames_ = 0u;
  std::atomic<size_t> generic_tap_frames_{0u};
  std::atomic<bool> generic_tap_enabled_{false};
  std::vector<float> offline_scratch_;

  friend bool render_multi_game_live_audio_block(MultiGameAudioHost* host, float* out_stereo, size_t frames);
  friend void record_multi_game_generic_tap(MultiGameAudioHost* host, const float* stereo, size_t frames);
};

// Invoked from MultiGameAudioHost::sdl_audio_callback.
// Returns true if the FH2 live audio engine rendered `out_stereo`; returns false
// when the caller should fall back to `MultiGameAudioHost::mixer_`.
bool render_multi_game_live_audio_block(MultiGameAudioHost* host, float* out_stereo, size_t frames);

// Records non-FH2 mixer output into `--audio-tap` when a tap-only bridge is active.
void record_multi_game_generic_tap(MultiGameAudioHost* host, const float* stereo, size_t frames);

// Called by MultiGameAudioHost when a radio track finishes decoding so any
// attached Fh2LiveAudioBridge receives the full-length stereo PCM immediately.
void notify_multi_game_radio_pcm(const MultiGameAudioHost* host, std::shared_ptr<const std::vector<float>> stereo_pcm,
                                 int src_rate);

// Accessor for the active bridge so headless/FTUE helpers can drive the exact
// same Fh2LiveAudioEngine instance without adding fields to monolith structs.
Fh2LiveAudioBridge* active_fh2_audio_bridge();

// Convenience setup for multi_game_boot: attaches Fh2LiveAudioEngine for FH2
// (and enables --audio-tap if requested) across both live and headless modes.
void configure_multi_game_audio_bridge(Fh2LiveAudioBridge& bridge, MultiGameAudioHost& audio_host,
                                       const std::filesystem::path& game_root, const std::filesystem::path& sound_dir,
                                       const std::filesystem::path& audio_tap_path, std::string_view game_id,
                                       std::string_view badge, const std::string& car_media,
                                       const shift::games::fh2::Fh2ActiveCarUpgrades& upgrades,
                                       const drive::Vehicle* player_vehicle, bool headless, bool start_muted);

// Loads or hot-swaps engine audio for `media_name` across both Fh2LiveAudioBridge
// and MultiGameAudioHost, resolving cylinder/aspiration metadata from `catalog`.
bool load_multi_game_car_engine_audio(Fh2LiveAudioBridge& bridge, MultiGameAudioHost& audio_host,
                                      const shift::catalog::IRacingCatalog* catalog, std::string_view media_name,
                                      double idle_rpm, double redline_rpm,
                                      const shift::games::fh2::Fh2ActiveCarUpgrades& upgrades);

void shutdown_multi_game_audio_bridge(Fh2LiveAudioBridge& bridge, MultiGameAudioHost& audio_host,
                                      std::string_view badge, const std::filesystem::path& audit_out_path = {});

}  // namespace carview
