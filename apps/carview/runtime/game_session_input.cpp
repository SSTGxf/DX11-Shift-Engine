#include "runtime/game_session.h"
#include "runtime/oracle_pad_source.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace carview {

namespace {

static constexpr std::array<std::array<float, 3>, 8> kSwapFallbackPaints{{
    {0.80f, 0.10f, 0.12f},
    {0.10f, 0.36f, 0.86f},
    {0.94f, 0.72f, 0.08f},
    {0.92f, 0.92f, 0.94f},
    {0.14f, 0.64f, 0.28f},
    {0.95f, 0.42f, 0.08f},
    {0.22f, 0.24f, 0.28f},
    {0.58f, 0.14f, 0.76f},
}};

void handle_interactive_camera_and_swaps(GameSession& s, const MultiGameControlActions& actions, bool overlay_open) {
  if (!s.sys.game_shell.is_open() && !overlay_open && actions.hot_swap_track_delta != 0 && !s.showroom_mode &&
      !s.hot_swap_tracks.empty()) {
    const size_t n = s.hot_swap_tracks.size();
    s.hot_swap_track_idx = (s.hot_swap_track_idx + n + size_t(actions.hot_swap_track_delta > 0 ? 1 : n - 1)) % n;
    (void)s.reload_world_or_hub(s.hot_swap_tracks[s.hot_swap_track_idx], 3u);
  }
  const bool ui_blocking_cam =
      s.sys.game_shell.is_open() || (s.sys.ui4_host.active_screen() != MultiGameUiScreen::kHud);
  if (s.sys.photo_mode.active()) {
    if (actions.photo_cycle_preset) s.sys.photo_mode.cycle_preset(1);
    if (std::fabs(actions.orbit_yaw_delta) > 1e-4f || std::fabs(actions.orbit_pitch_delta) > 1e-4f) {
      s.sys.photo_mode.orbit(actions.orbit_yaw_delta, actions.orbit_pitch_delta);
    }
    if (std::fabs(actions.zoom_delta) > 1e-4f) s.sys.photo_mode.dolly(actions.zoom_delta);
    if (actions.drive_input.throttle > 0.1 || actions.drive_input.brake > 0.1 ||
        std::fabs(actions.drive_input.steer) > 0.1) {
      s.sys.photo_mode.pan_local(float(actions.drive_input.steer) * 0.08f,
                                 float(actions.drive_input.throttle - actions.drive_input.brake) * 0.08f, 0.0f);
    }
  } else if (!ui_blocking_cam && s.sys.replay_dir.is_active()) {
    if (actions.cycle_camera) s.sys.replay_dir.cycle_camera(1);
    if (std::fabs(actions.orbit_yaw_delta) > 1e-4f || std::fabs(actions.orbit_pitch_delta) > 1e-4f ||
        std::fabs(actions.zoom_delta) > 1e-4f) {
      s.sys.replay_dir.add_orbit(actions.orbit_yaw_delta, actions.orbit_pitch_delta, actions.zoom_delta);
    }
  } else if (!ui_blocking_cam && s.showroom_mode) {
    if (actions.cycle_camera) s.sys.showroom_cam.cycle_preset(1);
    if (std::fabs(actions.orbit_yaw_delta) > 1e-4f || std::fabs(actions.orbit_pitch_delta) > 1e-4f) {
      s.sys.showroom_cam.drag_orbit(actions.orbit_yaw_delta, actions.orbit_pitch_delta);
    }
    if (std::fabs(actions.zoom_delta) > 1e-4f) s.sys.showroom_cam.zoom(actions.zoom_delta);
  } else if (!ui_blocking_cam) {
    if (actions.cycle_camera) s.sys.cam_rig.cycle_mode(1);
    if (actions.direct_camera >= 0 && actions.direct_camera < 6) {
      s.sys.cam_rig.set_mode(static_cast<DriveCameraMode>(actions.direct_camera));
    }
    s.sys.cam_rig.set_look_back(actions.look_back);
    if (std::fabs(actions.orbit_yaw_delta) > 1e-4f || std::fabs(actions.orbit_pitch_delta) > 1e-4f ||
        std::fabs(actions.zoom_delta) > 1e-4f) {
      s.sys.cam_rig.add_orbit(actions.orbit_yaw_delta, actions.orbit_pitch_delta, actions.zoom_delta);
    }
  }

  if (actions.hot_swap_car_delta != 0 && !s.swappable_cars.empty()) {
    const size_t n = s.swappable_cars.size();
    s.current_car_swap_idx = (s.current_car_swap_idx + n + size_t(actions.hot_swap_car_delta > 0 ? 1 : n - 1)) % n;
    const std::array<float, 3> fb_paint = s.caps.uses_third_party_procedural
                                              ? kSwapFallbackPaints[s.current_car_swap_idx % kSwapFallbackPaints.size()]
                                              : s.mat_profile.default_hero_paint;
    if (s.hot_swap_player_car(s.swappable_cars[s.current_car_swap_idx], /*apply_shell_upgrades=*/false)) {
      if (!s.sys.car_paints.empty()) {
        s.sys.car_paints[0] = resolve_oem_paint_for_car(s.catalog.get(), s.car_stats.media_name, fb_paint);
      }
      std::printf("[%s] hot-swap car -> %s (real_xma_engine=%d bank=%s)\n", s.badge.c_str(),
                  s.car_stats.media_name.c_str(), s.sys.audio_host.using_real_xma_engine() ? 1 : 0,
                  s.sys.audio_host.active_engine_bank_name().empty()
                      ? "-"
                      : s.sys.audio_host.active_engine_bank_name().c_str());
    }
  }
}

}  // namespace

void GameSession::dispatch_overlay_nav(ShellNavInput nav) {
  const MultiGameUiScreen scr = sys.ui4_host.active_screen();
  bool handled = false;
  title->on_overlay_nav(*this, static_cast<int>(scr), static_cast<int>(nav), handled);
  if (handled) return;

  if (scr == MultiGameUiScreen::kPause) {
    if (nav == ShellNavInput::kBack) sys.ui4_host.set_screen(MultiGameUiScreen::kHud);
  } else if (scr == MultiGameUiScreen::kControls) {
    if (nav == ShellNavInput::kBack) {
      sys.ui4_host.set_screen(MultiGameUiScreen::kHud);
      if (controls_return_to_shell) {
        controls_return_to_shell = false;
        sys.game_shell.open(ShellScreen::kMainMenu);
      }
    }
  } else if (scr == MultiGameUiScreen::kPreRace) {
    if (nav == ShellNavInput::kConfirm) {
      sys.ui4_host.set_screen(MultiGameUiScreen::kHud);
      ShellStepResult r{};
      r.start_race = true;
      handle_shell_result(r);
    } else if (nav == ShellNavInput::kBack) {
      sys.ui4_host.set_screen(MultiGameUiScreen::kHud);
    }
  } else if (scr == MultiGameUiScreen::kPostRace) {
    if (nav == ShellNavInput::kConfirm) {
      sys.game_shell.open(ShellScreen::kPostRace);
      const ShellStepResult r = sys.game_shell.handle_input(ShellNavInput::kConfirm);
      sys.game_shell.close();
      sys.ui4_host.set_screen(MultiGameUiScreen::kHud);
      handle_shell_result(r);
      bool post_handled = false;
      title->on_overlay_nav(*this, static_cast<int>(scr), static_cast<int>(nav), post_handled);
    } else if (nav == ShellNavInput::kSecondary) {
      ShellStepResult r{};
      r.restart_race = true;
      handle_shell_result(r);
    } else if (nav == ShellNavInput::kBack) {
      sys.ui4_host.set_screen(MultiGameUiScreen::kHud);
    }
  }
}

void dispatch_interactive_sdl_event(GameSession& s, const SDL_Event& ev, MultiGameControlActions& actions,
                                    bool& running, bool& post_race_restart_key, int cur_px_w, int cur_px_h) {
  if (ev.type == SDL_EVENT_WINDOW_FOCUS_GAINED) s.sys.renderer.set_window_focused(true);
  if (ev.type == SDL_EVENT_WINDOW_FOCUS_LOST) s.sys.renderer.set_window_focused(false);
  if (ev.type == SDL_EVENT_KEY_DOWN && !ev.key.repeat && ev.key.scancode == SDL_SCANCODE_F3) {
    s.sys.input_host.handle_event(ev, actions, true);
    return;
  }
  const bool overlay_open_ev = !s.sys.game_shell.is_open() && s.sys.ui4_host.active_screen() != MultiGameUiScreen::kHud;
  bool consumed = false;
  s.title->on_sdl_event(s, ev, overlay_open_ev, cur_px_w, cur_px_h, running, consumed);
  if (consumed) return;
  if (!s.sys.game_shell.is_open() && s.sys.ui4_host.active_screen() == MultiGameUiScreen::kTitle) {
    const bool dk = (ev.type == SDL_EVENT_KEY_DOWN && !ev.key.repeat &&
                     (ev.key.key == SDLK_RETURN || ev.key.key == SDLK_KP_ENTER || ev.key.key == SDLK_SPACE));
    const bool dp = (ev.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN &&
                     (ev.gbutton.button == SDL_GAMEPAD_BUTTON_SOUTH || ev.gbutton.button == SDL_GAMEPAD_BUTTON_START));
    const bool dm = (ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN && ev.button.which != SDL_TOUCH_MOUSEID &&
                     ev.button.button == SDL_BUTTON_LEFT);
    if (dk || dp || dm) {
      s.sys.ui4_host.set_screen(MultiGameUiScreen::kHud);
      return;
    }
  }
  if (!s.sys.game_shell.is_open() && s.sys.ui4_host.active_screen() == MultiGameUiScreen::kPostRace &&
      ev.type == SDL_EVENT_KEY_DOWN && !ev.key.repeat && ev.key.scancode == SDL_SCANCODE_R) {
    post_race_restart_key = true;
    return;
  }
  s.sys.input_host.handle_event(ev, actions, s.sys.game_shell.is_open() || overlay_open_ev);
}

void poll_interactive_sdl_events(GameSession& s, MultiGameControlActions& actions, bool& running,
                                 bool& post_race_restart_key, int cur_px_w, int cur_px_h, OraclePadSource* oracle_pad) {
  SDL_Event ev;
  while (SDL_PollEvent(&ev)) {
    dispatch_interactive_sdl_event(s, ev, actions, running, post_race_restart_key, cur_px_w, cur_px_h);
  }
  if (oracle_pad && oracle_pad->enabled()) {
    std::vector<SDL_Event> synth;
    oracle_pad->poll_events(synth);
    for (const SDL_Event& sev : synth) {
      dispatch_interactive_sdl_event(s, sev, actions, running, post_race_restart_key, cur_px_w, cur_px_h);
    }
  }
}

void GameSession::process_interactive_input(MultiGameControlActions& actions, bool& running, float dt_sec,
                                            uint32_t& /*photo_seq*/, bool& post_race_restart_key,
                                            OraclePadSource* oracle_pad) {
  title->begin_interactive_frame(*this);
  int cur_px_w = int(fb_w), cur_px_h = int(fb_h);
  if (win) SDL_GetWindowSizeInPixels(win, &cur_px_w, &cur_px_h);
  poll_interactive_sdl_events(*this, actions, running, post_race_restart_key, cur_px_w, cur_px_h, oracle_pad);
  if (actions.toggle_perf_overlay) perf_overlay.toggle(sys.renderer);

  sys.input_host.set_steering_mode(int(sys.assists_cfg.steering_mode));
  const double player_speed = sys.vehicles.empty() ? 0.0 : std::fabs(sys.vehicles[0]->speed());
  sys.input_host.sample_continuous(player_speed, actions);
  if (oracle_pad && oracle_pad->enabled()) {
    oracle_pad->apply_continuous(player_speed, int(sys.assists_cfg.steering_mode), actions);
  }
  if (actions.quit) running = false;
  if (actions.cycle_telemetry) {
    int next_p = int(tel_page) + 1;
    if (next_p > 4) next_p = -1;
    tel_page = static_cast<TelemetryPage>(next_p);
  }
  if (actions.next_radio) sys.audio_host.next_station();
  if (actions.prev_radio) sys.audio_host.prev_station();
  const std::string cur_radio = sys.audio_host.now_playing_label();
  if (actions.next_radio || actions.prev_radio || (!cur_radio.empty() && cur_radio != last_radio_label)) {
    last_radio_label = cur_radio;
    title->on_radio_changed(*this, cur_radio);
  }
  if (actions.toggle_mute) sys.audio_host.toggle_mute();
  if (actions.cycle_braking_line && !showroom_mode) {
    sys.assists_cfg.suggested_line =
        static_cast<SuggestedLineMode>((static_cast<uint8_t>(sys.assists_cfg.suggested_line) + 1u) % 3u);
  }
  if (actions.request_pit && !showroom_mode && !sys.pit_ctrls.empty() && !sys.pit_in_spline.empty()) {
    sys.pit_ctrls[0].request_pit_entry();
  }
  if (actions.toggle_photo_mode && !sys.vehicles.empty()) {
    if (sys.photo_mode.active()) {
      sys.photo_mode.exit();
    } else {
      const drive::Vec3 p = sys.vehicles[0]->position();
      const drive::Vec3 fwd = drive::rotate(sys.vehicles[0]->orientation(), {0.0, 0.0, 1.0});
      sys.photo_mode.set_ground_floor_y(float(p.y));
      sys.photo_mode.enter({float(p.x), float(p.y), float(p.z)}, float(std::atan2(fwd.x, fwd.z)));
    }
  }
  if (actions.toggle_replay && !showroom_mode && !sys.photo_mode.active()) {
    if (sys.replay_dir.is_active())
      sys.replay_dir.exit_replay();
    else
      (void)sys.replay_dir.enter_replay();
  }
  if (actions.toggle_shell) {
    if (sys.game_shell.is_open()) {
      sys.game_shell.close();
    } else {
      sys.ui4_host.set_screen(MultiGameUiScreen::kHud);
      sys.game_shell.open(ShellScreen::kMainMenu);
    }
  }

  const bool overlay_open = !sys.game_shell.is_open() && sys.ui4_host.active_screen() != MultiGameUiScreen::kHud;
  title->on_interactive_actions(*this, actions, overlay_open, dt_sec);

  if (sys.game_shell.is_open()) {
    if (actions.shell_nav != 0)
      handle_shell_result(sys.game_shell.handle_input(static_cast<ShellNavInput>(actions.shell_nav)));
  } else if (overlay_open) {
    if (post_race_restart_key)
      dispatch_overlay_nav(ShellNavInput::kSecondary);
    else if (actions.shell_nav != 0)
      dispatch_overlay_nav(static_cast<ShellNavInput>(actions.shell_nav));
  }

  if ((sys.game_shell.is_open() || overlay_open) && (actions.mouse_moved || actions.mouse_clicked) && win) {
    int cur_win_w = int(fb_w), cur_win_h = int(fb_h);
    SDL_GetWindowSize(win, &cur_win_w, &cur_win_h);
    const float mx_px = actions.mouse_x * (cur_win_w > 0 ? float(cur_px_w) / float(cur_win_w) : 1.0f);
    const float my_px = actions.mouse_y * (cur_win_h > 0 ? float(cur_px_h) / float(cur_win_h) : 1.0f);
    bool ptr_handled = false;
    title->handle_title_pointer(*this, mx_px, my_px, cur_px_w, cur_px_h, actions.mouse_clicked, overlay_open,
                                last_ui_hits, ptr_handled);
    if (!ptr_handled && sys.game_shell.is_open()) {
      handle_shell_result(sys.game_shell.handle_pointer(mx_px, my_px, uint32_t(std::max(1, cur_px_w)),
                                                        uint32_t(std::max(1, cur_px_h)), actions.mouse_clicked));
    }
  }

  if (title->is_driving_input_blocked(*this)) {
    actions.toggle_pause = false;
    actions.toggle_map_season = false;
  }
  if (actions.toggle_pause && sys.rewind_buf.is_rewinding_or_preview()) {
    actions.rewind_cancel = true;
    actions.toggle_pause = false;
  }
  if (actions.toggle_pause) {
    if (sys.game_shell.is_open())
      handle_shell_result(sys.game_shell.handle_input(ShellNavInput::kBack));
    else if (sys.ui4_host.active_screen() == MultiGameUiScreen::kControls)
      dispatch_overlay_nav(ShellNavInput::kBack);
    else if (sys.ui4_host.active_screen() != MultiGameUiScreen::kHud)
      sys.ui4_host.set_screen(MultiGameUiScreen::kHud);
    else if (!title->on_toggle_pause_from_hud(*this))
      sys.ui4_host.set_screen(MultiGameUiScreen::kPause);
  }
  if (actions.toggle_map_season) {
    if (sys.game_shell.is_open()) sys.game_shell.close();
    const bool opening_map = (sys.ui4_host.active_screen() != MultiGameUiScreen::kMapOrSeason);
    sys.ui4_host.set_screen(opening_map ? MultiGameUiScreen::kMapOrSeason : MultiGameUiScreen::kHud);
    if (opening_map) title->on_toggle_map_opened(*this);
  }
  if (actions.cycle_ui_screen) sys.ui4_host.cycle_screen();
  handle_interactive_camera_and_swaps(*this, actions, overlay_open);
}

}  // namespace carview
