#include "titles/fh2/fh2_director.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "runtime/game_session.h"
#include "shift/core/string_utils.h"
#include "titles/fh2/fh2_retail_ui.h"
#include "titles/fh2/fh2_retail_ui_tiles.h"

namespace carview {

namespace {

bool handle_fh2_map_sdl_key(GameSession& s, const SDL_Event& ev, std::function<void()> on_sync_wp,
                            std::function<void()> on_toggle_wp, std::function<void()> on_fast_travel) {
  if (ev.type != SDL_EVENT_KEY_DOWN) return false;
  if (!ev.key.repeat && (ev.key.key == SDLK_LEFT || ev.key.key == SDLK_A)) {
    s.sys.ui4_host.fh2_map_select_delta(-1);
    on_sync_wp();
    return true;
  }
  if (!ev.key.repeat && (ev.key.key == SDLK_RIGHT || ev.key.key == SDLK_D)) {
    s.sys.ui4_host.fh2_map_select_delta(+1);
    on_sync_wp();
    return true;
  }
  if (ev.key.key == SDLK_UP || ev.key.key == SDLK_W) {
    s.sys.ui4_host.fh2_map_pan_delta(0.0f, -0.05f);
    return true;
  }
  if (ev.key.key == SDLK_DOWN || ev.key.key == SDLK_S) {
    s.sys.ui4_host.fh2_map_pan_delta(0.0f, +0.05f);
    return true;
  }
  if (ev.key.key == SDLK_EQUALS || ev.key.key == SDLK_KP_PLUS) {
    s.sys.ui4_host.fh2_map_zoom_delta(+0.35f);
    return true;
  }
  if (ev.key.key == SDLK_MINUS || ev.key.key == SDLK_KP_MINUS) {
    s.sys.ui4_host.fh2_map_zoom_delta(-0.35f);
    return true;
  }
  if (!ev.key.repeat && (ev.key.key == SDLK_TAB || ev.key.key == SDLK_F || ev.key.key == SDLK_Y)) {
    auto& ms = s.sys.ui4_host.fh2_map_state();
    ms.filter_mode = (ms.filter_mode + 1) % 3;
    return true;
  }
  if (!ev.key.repeat && ev.key.key == SDLK_X) {
    on_toggle_wp();
    return true;
  }
  if (!ev.key.repeat && (ev.key.key == SDLK_RETURN || ev.key.key == SDLK_KP_ENTER || ev.key.key == SDLK_SPACE)) {
    on_fast_travel();
    return true;
  }
  if (!ev.key.repeat && (ev.key.key == SDLK_ESCAPE || ev.key.key == SDLK_BACKSPACE)) {
    s.sys.ui4_host.set_screen(MultiGameUiScreen::kHud);
    return true;
  }
  return false;
}

bool handle_fh2_map_sdl_pad(GameSession& s, const SDL_Event& ev, float& stick_x, float& stick_y,
                            std::function<void()> on_sync_wp, std::function<void()> on_toggle_wp,
                            std::function<void()> on_fast_travel) {
  if (ev.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
    switch (ev.gbutton.button) {
      case SDL_GAMEPAD_BUTTON_DPAD_LEFT:
        s.sys.ui4_host.fh2_map_select_delta(-1);
        on_sync_wp();
        return true;
      case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:
        s.sys.ui4_host.fh2_map_select_delta(+1);
        on_sync_wp();
        return true;
      case SDL_GAMEPAD_BUTTON_DPAD_UP:
        s.sys.ui4_host.fh2_map_pan_delta(0.0f, -0.05f);
        return true;
      case SDL_GAMEPAD_BUTTON_DPAD_DOWN:
        s.sys.ui4_host.fh2_map_pan_delta(0.0f, +0.05f);
        return true;
      case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER:
        s.sys.ui4_host.fh2_map_zoom_delta(+0.35f);
        return true;
      case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER:
        s.sys.ui4_host.fh2_map_zoom_delta(-0.35f);
        return true;
      case SDL_GAMEPAD_BUTTON_SOUTH:
        on_fast_travel();
        return true;
      case SDL_GAMEPAD_BUTTON_EAST:
        s.sys.ui4_host.set_screen(MultiGameUiScreen::kHud);
        return true;
      case SDL_GAMEPAD_BUTTON_WEST:
        on_toggle_wp();
        return true;
      case SDL_GAMEPAD_BUTTON_NORTH: {
        auto& ms = s.sys.ui4_host.fh2_map_state();
        ms.filter_mode = (ms.filter_mode + 1) % 3;
        return true;
      }
      default:
        return false;
    }
  }
  if (ev.type == SDL_EVENT_GAMEPAD_AXIS_MOTION) {
    const float v = std::clamp(float(ev.gaxis.value) / 32767.0f, -1.0f, 1.0f);
    const float shaped = (std::fabs(v) <= 0.20f) ? 0.0f : v;
    if (ev.gaxis.axis == SDL_GAMEPAD_AXIS_LEFTX) {
      stick_x = shaped;
      return true;
    }
    if (ev.gaxis.axis == SDL_GAMEPAD_AXIS_LEFTY) {
      stick_y = shaped;
      return true;
    }
  }
  return false;
}

}  // namespace

void Fh2SessionDirector::begin_interactive_frame(GameSession& /*s*/) {
  flow_in_ = shift::games::fh2::Fh2FlowInput{};
}

void Fh2SessionDirector::on_sdl_event(GameSession& s, const SDL_Event& ev, bool overlay_open, int /*px_w*/,
                                      int /*px_h*/, bool& running, bool& out_consumed) {
  out_consumed = false;
  if (boot_flow_.consume_sdl_event(ev, flow_in_, running, s.sys.ui4_host.active_screen())) {
    out_consumed = true;
    return;
  }
  const bool map_active =
      !s.sys.game_shell.is_open() && s.sys.ui4_host.active_screen() == MultiGameUiScreen::kMapOrSeason;
  if (map_active) {
    auto sync_wp = [&]() { sync_map_waypoint_from_selection(s); };
    auto tog_wp = [&]() { toggle_map_waypoint_from_selection(s); };
    auto fast_tr = [&]() { try_map_fast_travel(s); };
    if (handle_fh2_map_sdl_key(s, ev, sync_wp, tog_wp, fast_tr) ||
        handle_fh2_map_sdl_pad(s, ev, map_stick_x_, map_stick_y_, sync_wp, tog_wp, fast_tr)) {
      out_consumed = true;
      return;
    }
  } else {
    map_stick_x_ = 0.0f;
    map_stick_y_ = 0.0f;
  }
  if (!s.showroom_mode && !s.sys.game_shell.is_open() && !overlay_open && !s.sys.photo_mode.active() &&
      ev.type == SDL_EVENT_KEY_DOWN && !ev.key.repeat && fh2_session_) {
    if (ev.key.key == SDLK_H && !h2h_.active()) {
      (void)start_h2h_live(s, s.sys.assists_cfg.ai_difficulty);
      out_consumed = true;
    } else if ((ev.key.key == SDLK_RETURN || ev.key.key == SDLK_KP_ENTER) && champ_next_stage_ready_ &&
               fh2_session_->championship().is_active()) {
      if (launch_next_championship_stage(s)) s.reset_rewind_all();
      out_consumed = true;
    } else if ((ev.key.key == SDLK_RETURN || ev.key.key == SDLK_KP_ENTER) && intro_active_ &&
               !fh2_session_->opening().is_completed()) {
      populate_shell_starter_options(s);
      s.sys.game_shell.open_starter_car_picker();
      out_consumed = true;
    }
  }
}

void Fh2SessionDirector::on_interactive_actions(GameSession& s, const MultiGameControlActions& actions,
                                                bool overlay_open, float dt_sec) {
  if (radio_toast_timer_ > 0.0f) radio_toast_timer_ = std::max(0.0f, radio_toast_timer_ - dt_sec);
  if (!s.sys.game_shell.is_open() && s.sys.ui4_host.active_screen() == MultiGameUiScreen::kMapOrSeason) {
    if (std::fabs(actions.zoom_delta) > 1e-4f) s.sys.ui4_host.fh2_map_zoom_delta(-actions.zoom_delta * 0.55f);
    if (std::fabs(map_stick_x_) > 0.01f || std::fabs(map_stick_y_) > 0.01f) {
      s.sys.ui4_host.fh2_map_pan_delta(map_stick_x_ * 0.65f * dt_sec, map_stick_y_ * 0.65f * dt_sec);
    }
  }
  if (s.showroom_mode || s.sys.game_shell.is_open() || overlay_open || s.sys.photo_mode.active() ||
      !actions.activate_or_h2h || !fh2_session_ || s.sys.vehicles.empty()) {
    return;
  }
  if (champ_next_stage_ready_ && fh2_session_->championship().is_active()) {
    if (launch_next_championship_stage(s)) s.reset_rewind_all();
  } else if (car_meet_active_) {
    (void)start_car_meet_showdown_live(s);
  } else if (!h2h_.active() && !showdown_.active && !showcase_dir_.active() &&
             !fh2_session_->championship().is_active() && !fh2_session_->bucket_list().is_active()) {
    const drive::Vec3 p0 = s.sys.vehicles[0]->position();
    if (const auto* bl = find_nearby_bucket_list(p0.x, p0.z)) {
      (void)start_bucket_list_live(s, bl->id);
      return;
    }
    std::string hub_lbl;
    if (find_nearby_festival_or_hub(s, p0.x, p0.z, hub_lbl)) {
      s.sys.ui4_host.set_screen(MultiGameUiScreen::kHud);
      s.sys.game_shell.open(ShellScreen::kMainMenu);
      return;
    }
    for (const auto& dr : road_ai_.drivatars()) {
      if (dr.active && std::hypot(dr.position.x - p0.x, dr.position.z - p0.z) <= 120.0) {
        (void)start_h2h_live(s, s.sys.assists_cfg.ai_difficulty);
        break;
      }
    }
  }
}

bool Fh2SessionDirector::on_toggle_pause_from_hud(GameSession& /*s*/) {
  // Block Pause during blocking FMV/Title/Starter stages and during the initial 2.6 s
  // arrival cutscene handoff (matching retail FH2 where START double-taps skip ArrivalIntro
  // without immediately opening Pause). After 2.6 s, return false so GameSession opens
  // the shared EnginePauseMenu.
  if (boot_flow_.enabled() &&
      (boot_flow_.is_blocking_driving() ||
       (boot_flow_.controller().stage() == shift::games::fh2::Fh2FlowStage::kHuracanArrivalDrive &&
        boot_flow_.controller().snapshot().stage_elapsed_s < 2.6))) {
    return true;
  }
  return false;
}

void Fh2SessionDirector::on_toggle_map_opened(GameSession& s) {
  sync_shell_and_map_state(s);
  sync_map_selection_to_hub(s, active_hub_name(s));
}

void Fh2SessionDirector::on_overlay_nav(GameSession& s, int screen_id, int nav_input, bool& out_handled) {
  out_handled = false;
  const auto scr = static_cast<MultiGameUiScreen>(screen_id);
  const auto nav = static_cast<ShellNavInput>(nav_input);
  if (scr == MultiGameUiScreen::kPause && nav != ShellNavInput::kBack) {
    if (nav == ShellNavInput::kTabNext) {
      s.sys.game_shell.set_fh2_pause_tab((s.sys.game_shell.fh2_pause_tab() + 1) % 6);
    } else if (nav == ShellNavInput::kTabPrev) {
      s.sys.game_shell.set_fh2_pause_tab((s.sys.game_shell.fh2_pause_tab() + 5) % 6);
    } else if (nav == ShellNavInput::kUp || nav == ShellNavInput::kDown || nav == ShellNavInput::kLeft ||
               nav == ShellNavInput::kRight) {
      s.sys.game_shell.open(ShellScreen::kMainMenu);
      (void)s.sys.game_shell.handle_input(nav);
      s.sys.game_shell.close();
    } else if (nav == ShellNavInput::kConfirm) {
      s.sys.game_shell.open(ShellScreen::kMainMenu);
      const ShellStepResult r = s.sys.game_shell.handle_input(ShellNavInput::kConfirm);
      s.sys.ui4_host.set_screen(MultiGameUiScreen::kHud);
      s.handle_shell_result(r);
    }
    out_handled = true;
  } else if (scr == MultiGameUiScreen::kPostRace && nav == ShellNavInput::kConfirm) {
    if (fh2_session_ && champ_next_stage_ready_ && launch_next_championship_stage(s)) s.reset_rewind_all();
  }
}

namespace {

void apply_shell_row_cursor(MultiGameShell& sh, size_t ridx) {
  switch (sh.active_screen()) {
    case ShellScreen::kMainMenu:
      sh.set_main_cursor(ridx);
      break;
    case ShellScreen::kEventPicker:
      sh.set_event_cursor(ridx);
      break;
    case ShellScreen::kGarage:
      sh.set_garage_cursor(ridx);
      break;
    case ShellScreen::kUpgradeTuning:
      if (sh.upgrade_tab() == 0)
        sh.set_upgrade_cursor(ridx);
      else
        sh.set_tuning_cursor(ridx);
      break;
    case ShellScreen::kPerks:
      sh.set_perk_cursor(ridx);
      break;
    case ShellScreen::kStarterCar:
      sh.set_starter_cursor(ridx);
      break;
    case ShellScreen::kPreRace:
      sh.set_prerace_cursor(ridx);
      break;
    default:
      break;
  }
}

void apply_shell_tab_click(GameSession& s, int tab_index) {
  auto& sh = s.sys.game_shell;
  if (sh.is_open()) {
    if (sh.active_screen() == ShellScreen::kMainMenu)
      sh.set_fh2_pause_tab(tab_index);
    else if (sh.active_screen() == ShellScreen::kGarage)
      sh.set_garage_buy_mode(tab_index == 0);
    else if (sh.active_screen() == ShellScreen::kUpgradeTuning)
      sh.set_upgrade_tab(tab_index);
    else if (sh.active_screen() == ShellScreen::kLiveryEditor)
      sh.set_livery_tab(tab_index);
  } else if (s.sys.ui4_host.active_screen() == MultiGameUiScreen::kPause) {
    sh.set_fh2_pause_tab(tab_index);
  }
}

bool compute_map_click_world(const GameSession& s, float mx_px, float my_px, int px_w, int px_h, double& wx,
                             double& wz) {
  const auto& ms = s.sys.ui4_host.fh2_map_state();
  const float zoom = std::clamp(ms.zoom, 1.0f, 2.6f);
  const float half_u = 0.5f / zoom;
  const float half_v = 0.5f / zoom;
  float hu = 0.5f;
  float hv = 0.5f;
  const char* sel_hub = MultiGameUi4Host::fh2_map_hub_name(ms.selected_hub_idx);
  std::array<float, 3> hpos{};
  if (sel_hub && world::try_hub_spawn_for_name(sel_hub, hpos)) {
    (void)fh2_map_world_to_uv(double(hpos[0]), double(hpos[2]), hu, hv);
  }
  const float cu = std::clamp(0.5f + ms.pan_u + (zoom > 1.05f ? (hu - 0.5f) * 0.65f : 0.0f), half_u, 1.0f - half_u);
  const float cv = std::clamp(0.5f + ms.pan_v + (zoom > 1.05f ? (hv - 0.5f) * 0.65f : 0.0f), half_v, 1.0f - half_v);
  const float click_u = (cu - half_u) + std::clamp(mx_px / float(px_w), 0.0f, 1.0f) * (2.0f * half_u);
  const float click_v = (cv - half_v) + std::clamp(my_px / float(px_h), 0.0f, 1.0f) * (2.0f * half_v);
  return fh2_map_uv_to_world(click_u, click_v, wx, wz);
}

}  // namespace

void Fh2SessionDirector::handle_title_pointer(GameSession& s, float mx_px, float my_px, int px_w, int px_h,
                                              bool clicked, bool /*overlay_open*/, const std::vector<ui::HitZone>& hits,
                                              bool& out_handled) {
  out_handled = false;
  if (hits.empty()) return;
  out_handled = true;
  ui::HitZone hz{};
  if (!ui::hit_test_zones(hits, mx_px, my_px, hz)) {
    if (clicked && !s.sys.game_shell.is_open() && s.sys.ui4_host.active_screen() == MultiGameUiScreen::kMapOrSeason &&
        fh2_session_ && fh2_session_->can_fast_travel(/*is_hub=*/false) && px_w > 0 && px_h > 0) {
      double wx = 0.0;
      double wz = 0.0;
      if (compute_map_click_world(s, mx_px, my_px, px_w, px_h, wx, wz)) {
        (void)fast_travel_to_world_pos(s, wx, wz, "SOUTHERN EUROPE ROAD", /*is_hub=*/false);
      }
    }
    return;
  }
  auto& sh = s.sys.game_shell;
  if (hz.group == ui::kHitTab && clicked) {
    apply_shell_tab_click(s, hz.index);
  } else if (hz.group == ui::kHitRow) {
    const size_t ridx = size_t(std::max(0, hz.index));
    if (sh.is_open()) {
      apply_shell_row_cursor(sh, ridx);
      if (clicked) s.handle_shell_result(sh.handle_input(ShellNavInput::kConfirm));
    } else if (s.sys.ui4_host.active_screen() == MultiGameUiScreen::kPause) {
      sh.set_main_cursor(ridx);
      if (clicked) s.dispatch_overlay_nav(ShellNavInput::kConfirm);
    }
  } else if (hz.group == ui::kHitConfirm && clicked) {
    if (sh.is_open())
      s.handle_shell_result(sh.handle_input(ShellNavInput::kConfirm));
    else
      s.dispatch_overlay_nav(ShellNavInput::kConfirm);
  } else if (hz.group == ui::kHitCancel && clicked) {
    if (sh.is_open())
      s.handle_shell_result(sh.handle_input(ShellNavInput::kBack));
    else
      s.dispatch_overlay_nav(ShellNavInput::kBack);
  } else if ((hz.group == ui::kHitStepLeft || hz.group == ui::kHitStepRight) && clicked) {
    const ShellNavInput dir = (hz.group == ui::kHitStepLeft) ? ShellNavInput::kLeft : ShellNavInput::kRight;
    if (sh.is_open())
      s.handle_shell_result(sh.handle_input(dir));
    else
      s.dispatch_overlay_nav(dir);
  } else if (hz.group == kFh2HitFilter && clicked) {
    if (sh.is_open()) {
      if (sh.active_screen() == ShellScreen::kGarage)
        sh.cycle_garage_make_filter(+1);
      else
        s.handle_shell_result(sh.handle_input(ShellNavInput::kFilter));
    } else if (s.sys.ui4_host.active_screen() == MultiGameUiScreen::kMapOrSeason) {
      auto& ms = s.sys.ui4_host.fh2_map_state();
      ms.filter_mode = (ms.filter_mode + 1) % 3;
    }
  } else if (hz.group == kFh2HitWheelspin && clicked && sh.is_open()) {
    const ShellNavInput nav =
        (sh.active_screen() == ShellScreen::kWheelspin) ? ShellNavInput::kConfirm : ShellNavInput::kFilter;
    s.handle_shell_result(sh.handle_input(nav));
  } else if (hz.group == kFh2HitMapHub && !sh.is_open() &&
             s.sys.ui4_host.active_screen() == MultiGameUiScreen::kMapOrSeason) {
    s.sys.ui4_host.fh2_map_state().selected_hub_idx = std::clamp(hz.index, 0, 5);
    if (clicked)
      try_map_fast_travel(s);
    else
      sync_map_waypoint_from_selection(s);
  } else if (hz.group == kFh2HitHelpBtn && clicked) {
    const ShellNavInput nav = (hz.index == 0)   ? ShellNavInput::kConfirm
                              : (hz.index == 1) ? ShellNavInput::kBack
                              : (hz.index == 2) ? ShellNavInput::kSecondary
                                                : ShellNavInput::kFilter;
    if (sh.is_open()) {
      s.handle_shell_result(sh.handle_input(nav));
    } else if (s.sys.ui4_host.active_screen() == MultiGameUiScreen::kMapOrSeason) {
      if (hz.index == 0)
        try_map_fast_travel(s);
      else if (hz.index == 1)
        s.sys.ui4_host.set_screen(MultiGameUiScreen::kHud);
      else if (hz.index == 2)
        toggle_map_waypoint_from_selection(s);
      else if (hz.index == 3) {
        auto& ms = s.sys.ui4_host.fh2_map_state();
        ms.filter_mode = (ms.filter_mode + 1) % 3;
      }
    } else {
      s.dispatch_overlay_nav(nav);
    }
  }
}

void Fh2SessionDirector::on_radio_changed(GameSession& /*s*/, std::string_view label) {
  trigger_radio_toast(label);
}

bool Fh2SessionDirector::step_and_render_blocking_flow(GameSession& s, float dt_sec, uint32_t fb_w, uint32_t fb_h,
                                                       ui::List& out_ui) {
  if (boot_flow_.enabled() && !s.sys.vehicles.empty()) {
    const drive::Vec3 p_now = s.sys.vehicles[0]->position();
    flow_stage_driven_m_ += std::hypot(p_now.x - flow_last_pos_.x, p_now.z - flow_last_pos_.z);
    flow_last_pos_ = p_now;
    const auto* rp0 = s.sys.racing_line ? s.sys.director.racer(0) : nullptr;
    const bool race_finished = (rp0 != nullptr && rp0->finished);
    const int race_pos = rp0 ? std::max(1, int(rp0->position)) : 1;
    const auto flow_act = boot_flow_.step(s.vfs, s.sys.ui4_host, double(dt_sec), flow_in_, /*world_ready=*/true,
                                          flow_stage_driven_m_, race_finished, race_pos);
    if (flow_act.stage_changed) {
      flow_stage_driven_m_ = 0.0;
      if (!flow_act.request_car_swap.empty() &&
          !shift::core::iequals_ascii(s.car_stats.media_name, flow_act.request_car_swap)) {
        (void)s.hot_swap_player_car(flow_act.request_car_swap, /*apply_shell_upgrades=*/false);
      }
      if (flow_act.request_coastal_spawn) teleport_to_coastal_spawn(s);
      if (flow_act.request_start_road_trip) (void)start_road_trip_live(s, 0);
      if (flow_act.request_start_championship) (void)start_championship_live(s, 1);
      if (flow_act.request_save_profile && !s.cfg->no_save && fh2_session_) (void)fh2_session_->save(nullptr);
    }
  }
  if (boot_flow_.is_press_start_backdrop_active() && boot_flow_.fmv().active()) {
    out_ui.clear();
    (void)boot_flow_.render_title_backdrop(&s.sys.renderer, s.sys.ui_bridge, double(dt_sec), fb_w, fb_h, out_ui);
    const Fh2RetailMenuContext tctx = build_retail_menu_ctx(s, s.vfx_time);
    const shift::ui::UiViewModel empty_vm{};
    (void)draw_fh2_retail_overlay_screen(MultiGameUiScreen::kTitle, &s.sys.renderer, s.sys.ui_bridge, s.sys.ui4_host,
                                         empty_vm, tctx, fb_w, fb_h, out_ui);
    return true;
  }
  return boot_flow_.render_fullscreen_stage(&s.sys.renderer, s.sys.ui_bridge, s.vfs, double(dt_sec), fb_w, fb_h,
                                            out_ui);
}

}  // namespace carview
