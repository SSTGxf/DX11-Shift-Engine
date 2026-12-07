#include "titles/fh2/fh2_ftue_screens.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cstdio>

#include "audio/vfs_audio_host.h"
#include "shift/core/string_utils.h"

namespace carview {
namespace {

Fh2BootFlowHost* g_active_boot_flow = nullptr;

MultiGameUiScreen map_flow_screen(shift::games::fh2::Fh2FlowUiScreen s) {
  switch (s) {
    case shift::games::fh2::Fh2FlowUiScreen::kHud:
      return MultiGameUiScreen::kHud;
    case shift::games::fh2::Fh2FlowUiScreen::kPause:
      return MultiGameUiScreen::kPause;
    case shift::games::fh2::Fh2FlowUiScreen::kMap:
      return MultiGameUiScreen::kMapOrSeason;
    case shift::games::fh2::Fh2FlowUiScreen::kPreRace:
      return MultiGameUiScreen::kPreRace;
    case shift::games::fh2::Fh2FlowUiScreen::kPostRace:
      return MultiGameUiScreen::kPostRace;
    case shift::games::fh2::Fh2FlowUiScreen::kTitle:
      return MultiGameUiScreen::kTitle;
    case shift::games::fh2::Fh2FlowUiScreen::kLoading:
      return MultiGameUiScreen::kLoading;
    case shift::games::fh2::Fh2FlowUiScreen::kControls:
      return MultiGameUiScreen::kControls;
  }
  return MultiGameUiScreen::kHud;
}

bool should_bypass_retail_boot(const DriveConfig& cfg) {
  if (!cfg.ftue_script_path.empty()) return false;
  if (cfg.headless) return true;
  if (cfg.showroom || cfg.autovista || cfg.photo_mode || cfg.burst_frames > 0u) return true;
  if (!cfg.fh1test_script_path.empty()) return true;
  if (cfg.cli_spawn_given || cfg.no_title) return true;
  if (!cfg.ui_screen.empty() && !shift::core::iequals_ascii(cfg.ui_screen, "hud")) return true;
  if (!cfg.game_mode.empty() && !shift::core::iequals_ascii(cfg.game_mode, "freeroam") &&
      !shift::core::iequals_ascii(cfg.game_mode, "intro")) {
    return true;
  }
  return false;
}

}  // namespace

Fh2BootFlowHost::~Fh2BootFlowHost() {
  fmv_.stop();
  if (audio_host_) audio_host_->set_gameplay_audio_suppressed(false);
}

void Fh2BootFlowHost::init(const DriveConfig& cfg, const shift::vfs::VirtualFileSystem& vfs, bool is_fh2,
                           bool has_existing_save, std::string_view initial_car_media, MultiGameUi4Host& ui4_host,
                           VfsAudioHost* audio_host) {
  enabled_ = is_fh2;
  audio_host_ = audio_host;
  if (!enabled_) return;
  fmv_.attach_audio_host(audio_host);
  const bool bypass = should_bypass_retail_boot(cfg);
  const bool live_fresh_loading = !bypass && !has_existing_save && cfg.ftue_script_path.empty() && !cfg.headless;
  flow_.set_min_loading_seconds(live_fresh_loading ? shift::games::fh2::Fh2FlowController::kFreshBootLoadingSeconds
                                                   : shift::games::fh2::Fh2FlowController::kMinLoadingSeconds);
  flow_.set_arrival_distance_meters(live_fresh_loading
                                        ? shift::games::fh2::Fh2FlowController::kLiveArrivalDistanceMeters
                                        : shift::games::fh2::Fh2FlowController::kArrivalDistanceMeters);
  flow_.set_arrival_intro_enabled(live_fresh_loading);
  const bool skip_intros = cfg.skip_intro_movies && cfg.ftue_script_path.empty();
  const auto act = flow_.start(has_existing_save, bypass, initial_car_media, skip_intros);
  apply_stage_actions(vfs, ui4_host, act);
  std::printf("[FH2] boot-flow: stage=%s bypass=%d fresh_profile=%d skip_intros=%d screen=%s\n",
              shift::games::fh2::to_string(flow_.stage()), bypass ? 1 : 0, has_existing_save ? 0 : 1,
              skip_intros ? 1 : 0, multi_game_ui_screen_name(ui4_host.active_screen()));
}

void Fh2BootFlowHost::apply_stage_actions(const shift::vfs::VirtualFileSystem& vfs, MultiGameUi4Host& ui4_host,
                                          const shift::games::fh2::Fh2FlowActions& act) {
  if (!act.stage_changed) return;
  ui4_host.set_screen(map_flow_screen(act.target_screen));
  if (audio_host_) {
    audio_host_->set_gameplay_audio_suppressed(flow_.is_blocking_driving());
  }
  if (!act.request_fmv_vpath.empty()) {
    std::string note;
    (void)fmv_.start(vfs, act.request_fmv_vpath, /*skippable=*/!act.request_fmv_loop, act.request_fmv_loop, 1.5, &note);
    if (!note.empty()) std::printf("[FH2] %s\n", note.c_str());
  } else if ((act.new_stage == shift::games::fh2::Fh2FlowStage::kVideoCalibration ||
              (act.new_stage == shift::games::fh2::Fh2FlowStage::kLoading && flow_.is_fresh_boot_loading())) &&
             fmv_.active()) {
    // Retail FH2 keeps PressStart.wmv + title music running seamlessly across
    // Video Calibration and the first seconds of Huracán Controller Loading.
  } else {
    fmv_.stop();
  }
  std::printf("[FH2] flow-stage -> %s (screen=%s)\n", shift::games::fh2::to_string(act.new_stage),
              multi_game_ui_screen_name(ui4_host.active_screen()));
}

shift::games::fh2::Fh2FlowActions Fh2BootFlowHost::step(const shift::vfs::VirtualFileSystem& vfs,
                                                        MultiGameUi4Host& ui4_host, double dt_s,
                                                        const shift::games::fh2::Fh2FlowInput& input, bool world_ready,
                                                        double stage_driven_m, bool race_finished, int race_position) {
  if (!enabled_) return {};
  if (flow_.is_fmv_stage()) {
    const bool is_tone = (flow_.stage() == shift::games::fh2::Fh2FlowStage::kToneVideo);
    if (!is_tone && (input.skip_cutscene || input.press_a || input.press_start)) {
      fmv_.skip();
    }
  } else if (flow_.is_fresh_boot_loading() && fmv_.active() && flow_.snapshot().stage_elapsed_s >= 1.4) {
    // Match Oracle's exact ~4.8s silence window right before ToneVideo begins.
    fmv_.stop();
  }
  const bool fmv_done = !flow_.is_fmv_stage() || fmv_.finished() || !fmv_.active();
  const auto act = flow_.update(dt_s, input, fmv_done, world_ready, stage_driven_m, race_finished, race_position);
  if (act.stage_changed) {
    apply_stage_actions(vfs, ui4_host, act);
  }
  return act;
}

bool Fh2BootFlowHost::render_title_backdrop(Renderer* renderer, Ui4GpuBridge& bridge, double dt_s, uint32_t fb_w,
                                            uint32_t fb_h, ui::List& out_ui) {
  if (!enabled_ || !is_press_start_backdrop_active() || !fmv_.active()) return false;
  return fmv_.step_and_render(renderer, bridge, dt_s, fb_w, fb_h, out_ui);
}

bool Fh2BootFlowHost::render_fullscreen_stage(Renderer* renderer, Ui4GpuBridge& bridge,
                                              const shift::vfs::VirtualFileSystem& vfs, double dt_s, uint32_t fb_w,
                                              uint32_t fb_h, ui::List& out_ui) {
  if (!enabled_) return false;
  auto draw_skip_prompt = [&](float w, float h) {
    const float sc = std::min(w / 1280.0f, h / 720.0f);
    const float px0 = 64.0f * sc;
    const float py0 = h - 64.0f * sc;
    const float pw = 22.0f * sc;
    const float ph = 14.0f * sc;
    out_ui.frame(px0, py0, px0 + pw, py0 + ph, ui::rgba(244, 246, 250, 240), 1.6f * sc, 5.0f * sc);
    ui::TextStyle icon_ts{};
    icon_ts.font = ui::Font::kB;
    icon_ts.size = 10.5f * sc;
    icon_ts.align = ui::Align::kCenter;
    icon_ts.color = ui::rgba(244, 246, 250, 245);
    out_ui.text(px0 + pw * 0.52f, py0 + 1.5f * sc, ">", icon_ts);
    ui::TextStyle skip_ts{};
    skip_ts.font = ui::Font::kB;
    skip_ts.size = 18.0f * sc;
    skip_ts.keep_case = true;
    skip_ts.color = ui::rgba(0, 0, 0, 180);
    out_ui.text(px0 + pw + 9.0f * sc + 1.5f * sc, py0 - 2.0f * sc + 1.5f * sc, "Skip", skip_ts);
    skip_ts.color = ui::rgba(248, 250, 255, 248);
    out_ui.text(px0 + pw + 9.0f * sc, py0 - 2.0f * sc, "Skip", skip_ts);
  };

  if (flow_.is_fmv_stage() && fmv_.active()) {
    out_ui.clear();
    const bool drew = fmv_.step_and_render(renderer, bridge, dt_s, fb_w, fb_h, out_ui);
    if (drew && flow_.tone_skip_prompt_visible()) {
      draw_skip_prompt(float(std::max<uint32_t>(1u, fb_w)), float(std::max<uint32_t>(1u, fb_h)));
    }
    return drew;
  }
  if (flow_.is_arrival_intro()) {
    out_ui.clear();
    const float w = float(std::max<uint32_t>(1u, fb_w));
    const float h = float(std::max<uint32_t>(1u, fb_h));
    out_ui.rect(0.0f, 0.0f, w, h, ui::rgba(5, 5, 5, 255));
    if (flow_.tone_skip_prompt_visible()) draw_skip_prompt(w, h);
    return true;
  }
  if (!flow_.is_starter_picker_open()) return false;

  out_ui.clear();
  const float w = float(std::max<uint32_t>(1u, fb_w));
  const float h = float(std::max<uint32_t>(1u, fb_h));
  out_ui.rect(0.0f, 0.0f, w, h, ui::rgba(10, 14, 22, 232));
  out_ui.rect(0.0f, 0.0f, w, h * 0.13f, ui::rgba(18, 22, 34, 245));
  out_ui.rect(0.0f, h * 0.13f, w, h * 0.13f + 3.0f, ui::rgba(246, 152, 24, 255));

  ui::TextStyle hdr{};
  hdr.size = std::max(22.0f, h * 0.042f);
  hdr.color = ui::rgba(255, 255, 255, 255);
  out_ui.text(w * 0.05f, h * 0.032f, "CHOOSE YOUR FIRST HORIZON CAR", hdr);

  ui::TextStyle sub{};
  sub.size = std::max(13.0f, h * 0.020f);
  sub.color = ui::rgba(210, 218, 230, 220);
  out_ui.text(w * 0.05f, h * 0.088f, "Horizon Festival - Nice, Southern Europe", sub);

  const auto& opts = flow_.starter_options();
  const int sel = flow_.selected_starter_index();
  const float card_gap = w * 0.025f;
  const float card_w = (w * 0.90f - card_gap * 2.0f) / 3.0f;
  const float card_h = h * 0.56f;
  const float card_y = h * 0.21f;

  for (size_t i = 0; i < opts.size() && i < 3u; ++i) {
    const auto& opt = opts[i];
    const bool active = (int(i) == sel);
    const float cx = w * 0.05f + float(i) * (card_w + card_gap);
    out_ui.rect(cx, card_y, cx + card_w, card_y + card_h,
                active ? ui::rgba(28, 36, 52, 248) : ui::rgba(18, 22, 32, 224));
    if (active) {
      out_ui.rect(cx, card_y, cx + card_w, card_y + 5.0f, ui::rgba(246, 152, 24, 255));
      out_ui.rect(cx, card_y + card_h - 4.0f, cx + card_w, card_y + card_h, ui::rgba(246, 152, 24, 255));
    }

    const float tx0 = cx + card_w * 0.06f;
    const float ty0 = card_y + card_h * 0.08f;
    const float tx1 = tx0 + card_w * 0.88f;
    const float ty1 = ty0 + card_h * 0.48f;
    const Ui4AtlasSlot thumb = bridge.resolve_car_thumbnail(renderer, vfs, 0, opt.media_name, 256u);
    if (thumb.valid) {
      out_ui.image(tx0, ty0, tx1, ty1, thumb.uv, ui::rgba(255, 255, 255, 255));
    } else {
      out_ui.rect(tx0, ty0, tx1, ty1, ui::rgba(36, 44, 62, 220));
    }

    ui::TextStyle name_ts{};
    name_ts.size = std::max(16.0f, h * 0.026f);
    name_ts.color = active ? ui::rgba(255, 255, 255, 255) : ui::rgba(210, 214, 224, 210);
    out_ui.text(cx + card_w * 0.06f, card_y + card_h * 0.62f, opt.display_name, name_ts);

    char pi_buf[64];
    std::snprintf(pi_buf, sizeof(pi_buf), "CLASS %s  |  PI %d  |  %d", opt.class_letter.c_str(), opt.pi, opt.year);
    ui::TextStyle pi_ts{};
    pi_ts.size = std::max(13.0f, h * 0.020f);
    pi_ts.color = ui::rgba(246, 152, 24, 245);
    out_ui.text(cx + card_w * 0.06f, card_y + card_h * 0.74f, pi_buf, pi_ts);

    if (active) {
      out_ui.rect(cx + card_w * 0.06f, card_y + card_h * 0.84f, cx + card_w * 0.94f, card_y + card_h * 0.94f,
                  ui::rgba(246, 152, 24, 240));
      ui::TextStyle btn_ts{};
      btn_ts.size = std::max(13.0f, h * 0.020f);
      btn_ts.color = ui::rgba(14, 16, 22, 255);
      out_ui.text(cx + card_w * 0.18f, card_y + card_h * 0.865f, "PRESS A / ENTER TO SELECT", btn_ts);
    }
  }

  ui::TextStyle foot{};
  foot.size = std::max(13.0f, h * 0.020f);
  foot.color = ui::rgba(216, 222, 234, 220);
  out_ui.text(w * 0.05f, h * 0.86f, "[LEFT / RIGHT] BROWSE STARTER CARS   [A / ENTER] CONFIRM & BEGIN ROAD TRIP", foot);
  return true;
}

void Fh2BootFlowHost::render_hud_objective_banner(uint32_t fb_w, uint32_t fb_h, ui::List& out_ui) const {
  if (!enabled_) return;
  const float w = float(std::max<uint32_t>(1u, fb_w));
  const float h = float(std::max<uint32_t>(1u, fb_h));
  const float sc = std::min(w / 1280.0f, h / 720.0f);
  if (flow_.stage() == shift::games::fh2::Fh2FlowStage::kHuracanArrivalDrive) {
    // Retail FH2 top-left arrival objective: clean yellow (i) circle + "Drive to the Festival" text.
    const float cx = 62.0f * sc;
    const float cy = 44.0f * sc;
    const float r = 10.5f * sc;
    out_ui.circle(cx + 1.0f * sc, cy + 1.5f * sc, r, ui::rgba(0, 0, 0, 120));
    out_ui.circle(cx, cy, r, ui::rgba(246, 206, 36, 248));
    ui::TextStyle badge_ts{};
    badge_ts.font = ui::Font::kB;
    badge_ts.size = 14.0f * sc;
    badge_ts.align = ui::Align::kCenter;
    badge_ts.keep_case = true;
    badge_ts.color = ui::rgba(20, 24, 30, 255);
    out_ui.text(cx, cy - 7.5f * sc, "i", badge_ts);

    ui::TextStyle obj_ts{};
    obj_ts.font = ui::Font::kB;
    obj_ts.size = 18.0f * sc;
    obj_ts.keep_case = true;
    obj_ts.color = ui::rgba(0, 0, 0, 185);
    out_ui.text(cx + 18.0f * sc + 1.5f * sc, cy - 9.5f * sc + 1.5f * sc, "Drive to the Festival", obj_ts);
    obj_ts.color = ui::rgba(250, 252, 255, 250);
    out_ui.text(cx + 18.0f * sc, cy - 9.5f * sc, "Drive to the Festival", obj_ts);
    return;
  }
  const std::string title = flow_.objective_title();
  if (title.empty()) return;
  const std::string detail = flow_.objective_detail();
  const float bx = w * 0.03f;
  const float by = h * 0.035f;
  const float bw = w * 0.34f;
  const float bh = h * 0.082f;
  out_ui.rect(bx, by, bx + bw, by + bh, ui::rgba(12, 16, 26, 195));
  out_ui.rect(bx, by, bx + 5.0f, by + bh, ui::rgba(246, 152, 24, 255));
  ui::TextStyle t1{};
  t1.size = std::max(13.0f, h * 0.020f);
  t1.color = ui::rgba(246, 152, 24, 255);
  out_ui.text(bx + 14.0f, by + 8.0f, title, t1);
  if (!detail.empty()) {
    ui::TextStyle t2{};
    t2.size = std::max(11.0f, h * 0.016f);
    t2.color = ui::rgba(236, 240, 248, 235);
    out_ui.text(bx + 14.0f, by + bh * 0.50f, detail, t2);
  }
}

bool Fh2BootFlowHost::consume_sdl_event(const SDL_Event& ev, shift::games::fh2::Fh2FlowInput& in_out, bool& running,
                                        MultiGameUiScreen active_screen) const {
  if (!is_blocking_driving()) return false;
  if (ev.type == SDL_EVENT_QUIT) {
    running = false;
    return true;
  }
  if (ev.type == SDL_EVENT_KEY_DOWN && !ev.key.repeat) {
    if (ev.key.key == SDLK_RETURN || ev.key.key == SDLK_KP_ENTER || ev.key.key == SDLK_SPACE) in_out.press_a = true;
    if (ev.key.key == SDLK_ESCAPE) in_out.skip_cutscene = true;
    if (ev.key.key == SDLK_LEFT || ev.key.key == SDLK_A) in_out.nav_left = true;
    if (ev.key.key == SDLK_RIGHT || ev.key.key == SDLK_D) in_out.nav_right = true;
  } else if (ev.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
    if (ev.gbutton.button == SDL_GAMEPAD_BUTTON_SOUTH) in_out.press_a = true;
    if (ev.gbutton.button == SDL_GAMEPAD_BUTTON_START) in_out.press_start = true;
    if (ev.gbutton.button == SDL_GAMEPAD_BUTTON_DPAD_LEFT) in_out.nav_left = true;
    if (ev.gbutton.button == SDL_GAMEPAD_BUTTON_DPAD_RIGHT) in_out.nav_right = true;
  }
  return is_fmv_presenting() || is_starter_picker_open() || active_screen == MultiGameUiScreen::kTitle;
}

Fh2BootFlowHost* active_fh2_boot_flow_host() {
  return g_active_boot_flow;
}

void set_active_fh2_boot_flow_host(Fh2BootFlowHost* host) {
  g_active_boot_flow = host;
}

}  // namespace carview
