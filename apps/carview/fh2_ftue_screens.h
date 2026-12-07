// FH2 Boot & FTUE UI screen renderer + host bridge (FLOW-201 & FLOW-202).
// Wraps Fh2FlowController and MultiGameFmvRunner cleanly for multi_game_boot.cpp,
// rendering the Starter Car Picker cards (with disc thumbnails/logos) and live
// FTUE stage banners into carview::ui::List.
#pragma once

#include <cstdint>
#include <string>
#include <string_view>

#include "drive_cli.h"
#include "games/fh2/fh2_flow_controller.h"
#include "multi_game_fmv_runner.h"
#include "renderer.h"
#include "shift/vfs/vfs.h"
#include "ui.h"
#include "ui4_gpu_bridge.h"

union SDL_Event;

namespace carview {

class MultiGameAudioHost;

class Fh2BootFlowHost {
 public:
  ~Fh2BootFlowHost() { fmv_.stop(); }

  void init(const DriveConfig& cfg, const shift::vfs::VirtualFileSystem& vfs, bool is_fh2, bool has_existing_save,
            std::string_view initial_car_media, MultiGameUi4Host& ui4_host, MultiGameAudioHost* audio_host = nullptr);

  bool enabled() const { return enabled_; }
  shift::games::fh2::Fh2FlowController& controller() { return flow_; }
  const shift::games::fh2::Fh2FlowController& controller() const { return flow_; }
  MultiGameFmvRunner& fmv() { return fmv_; }

  bool is_blocking_driving() const { return enabled_ && flow_.is_blocking_driving(); }
  bool is_fmv_presenting() const { return enabled_ && flow_.is_fmv_stage() && fmv_.active(); }
  bool is_starter_picker_open() const { return enabled_ && flow_.is_starter_picker_open(); }

  shift::games::fh2::Fh2FlowActions step(const shift::vfs::VirtualFileSystem& vfs, MultiGameUi4Host& ui4_host,
                                         double dt_s, const shift::games::fh2::Fh2FlowInput& input, bool world_ready,
                                         double stage_driven_m, bool race_finished, int race_position);

  // Renders active FMV, Starter Car Picker overlay, or Title/Loading hook.
  // Returns true when this host rendered the fullscreen stage (FMV or Starter Picker).
  bool render_fullscreen_stage(Renderer* renderer, Ui4GpuBridge& bridge, const shift::vfs::VirtualFileSystem& vfs,
                               double dt_s, uint32_t fb_w, uint32_t fb_h, ui::List& out_ui);

  // Renders compact FTUE objective ribbon on HUD during Arrival / Road Trip / Race 1.
  void render_hud_objective_banner(uint32_t fb_w, uint32_t fb_h, ui::List& out_ui) const;

  // Translates SDL key/gamepad events while the boot flow blocks driving.
  // Returns true when the event was consumed by an active FMV/Title/Starter screen.
  bool consume_sdl_event(const SDL_Event& ev, shift::games::fh2::Fh2FlowInput& in_out, bool& running,
                         MultiGameUiScreen active_screen) const;

 private:
  void apply_stage_actions(const shift::vfs::VirtualFileSystem& vfs, MultiGameUi4Host& ui4_host,
                           const shift::games::fh2::Fh2FlowActions& act);

  bool enabled_ = false;
  shift::games::fh2::Fh2FlowController flow_;
  MultiGameFmvRunner fmv_;
};

// Global active flow host pointer so headless FTUE runner (Wave E) can inspect
// and drive the exact same boot/FTUE state machine without bloating monoliths.
Fh2BootFlowHost* active_fh2_boot_flow_host();
void set_active_fh2_boot_flow_host(Fh2BootFlowHost* host);

}  // namespace carview
