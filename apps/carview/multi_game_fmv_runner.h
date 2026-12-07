// Live and headless FMV runner for multi-game disc videos (.wmv / .bik)
// (FLOW-201). Routes `.wmv` through the unified VFS-streaming FmvPlayer
// (Media Foundation / FFmpeg with real WMA Pro audio -> MultiGameAudioHost)
// and `.bik` through audio::Bink1VideoDecoder.
#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "audio/video_decoder.h"
#include "drive_cli.h"
#include "fmv_player.h"
#include "renderer.h"
#include "shift/vfs/vfs.h"
#include "ui.h"
#include "ui4_gpu_bridge.h"

namespace carview {

class MultiGameAudioHost;

class MultiGameFmvRunner {
 public:
  MultiGameFmvRunner() = default;
  ~MultiGameFmvRunner() { stop(); }

  void attach_audio_host(MultiGameAudioHost* audio_host);

  bool start(const shift::vfs::VirtualFileSystem& vfs, std::string_view vpath, bool skippable = true, bool loop = false,
             double fallback_duration_s = 1.5, std::string* note = nullptr);

  void skip();
  void stop();

  bool active() const { return active_; }
  bool finished() const { return finished_; }
  bool skippable() const { return skippable_; }
  bool looping() const { return loop_; }
  const std::string& active_vpath() const { return active_vpath_; }
  uint32_t frames_decoded() const { return frames_decoded_; }

  // Steps playback clock by `dt_s`, decodes any due video frame, uploads it to
  // `bridge`, and draws a fullscreen letterboxed quad into `out_ui`.
  // Returns true while the FMV is actively presenting on screen.
  bool step_and_render(Renderer* renderer, Ui4GpuBridge& bridge, double dt_s, uint32_t fb_w, uint32_t fb_h,
                       ui::List& out_ui);

 private:
  void detach_audio();
  static void fmv_audio_trampoline(void* ctx, float* out_stereo, int frames);

  FmvPlayer wmv_player_;
  MultiGameAudioHost* audio_host_ = nullptr;
  bool using_wmv_ = false;
  bool audio_attached_ = false;
  std::unique_ptr<audio::IVideoDecoder> decoder_;
  std::vector<uint8_t> frame_rgba_;
  uint32_t video_w_ = 0;
  uint32_t video_h_ = 0;
  double video_fps_ = 30.0;
  double clock_s_ = 0.0;
  double next_frame_s_ = 0.0;
  double fallback_duration_s_ = 1.5;
  uint32_t frames_decoded_ = 0;
  bool has_frame_ = false;
  bool active_ = false;
  bool finished_ = false;
  bool skippable_ = true;
  bool loop_ = false;
  std::string active_vpath_;
};

// Handles explicit `--play-intro [vpath]` headless capture (extracted from
// multi_game_boot.cpp to keep the monolith under baseline LOC).
// Returns >= 0 when the caller should exit immediately with that exit code,
// or -1 when execution should continue normally.
int run_multi_game_play_intro_cli(const DriveConfig& cfg, const shift::vfs::VirtualFileSystem& vfs,
                                  std::string_view game_id, std::string_view badge);

}  // namespace carview
