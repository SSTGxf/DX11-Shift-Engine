#include "drive_session.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <string>

#include "display_hdr_win.h"
#include "settings.h"

namespace carview {

namespace {
// Latch preventing gamepad X from leaking into Layout 3 Brake while held after
// activating a world prompt (Festival/Outpost/Event/Hub/H2H).
bool g_x_prompt_consumed = false;
// Per-pad analog trigger threshold latches for layouts binding LT/RT to ShiftDown/ShiftUp.
std::map<std::pair<SDL_JoystickID, int>, bool> g_trigger_shift_latched;
}  // namespace

void DriveSession::try_trigger_rewind() {
              drive::RewindCameraState cs;
              if (have_rig) cs.rig = rig;
              cs.view = last_cam_view;
              cs.has_view = have_cam_view;
              cs.front_view = app.front;
              const double rc = app.race ? app.race->session().clock() : vehicle.time();
              const auto sh = app.skill_tracker ? app.skill_tracker->hud() : freeroam::SkillHudState{};
              const double sk_timer = app.skill_tracker ? app.skill_tracker->chain_remaining_s(vehicle.time()) : 0.0;
              drive::RewindExtraState rw_extra{};
              rw_extra.rotor_heat = {rotor_heat, rotor_heat, rotor_heat, rotor_heat};
              rw_extra.prev_rumble_gear = prev_rumble_gear;
              rw_extra.cam_state = have_rig ? int(rig.mode()) : 0;
              rw_extra.prev_audio_checkpoint = prev_audio_checkpoint;
              rw_extra.prev_audio_lap = prev_audio_lap;
              if (app.speed_tracker) {
                rw_extra.speed_trap_state = carview::rewind_codec::encode_speed_records(
                    app.speed_tracker->save_traps(), app.speed_tracker->save_zones());
              }
              const std::string active_pr =
                  app.pr_stunt_session.active() ? app.pr_stunt_session.stunt().id : std::string{};
              rw_extra.pr_stunt_state = carview::rewind_codec::encode_pr_stunt_state(
                  app.outpost_progress.discovered_outposts, app.outpost_progress.completed_pr_stunts, active_pr);
              rw_extra.signs_state = carview::rewind_codec::encode_string_set(app.progress.signs_found);
              if (rewind_buf.trigger(vehicle.time(), rc, vehicle, cs, uint64_t(std::max(0, sh.chain_points)),
                                     std::max(1, sh.multiplier), sk_timer, &rw_extra)) {
                capture_world_rewind(rewind_buf.cancel_snapshot_id());
                app.rally_stage_signals.rewound = true;  // achievement 214
              } else {
                if (!rewind_buf.enabled()) notice = "rewind is off", notice_until = vehicle.time() + 2;
              }
}

bool DriveSession::touch_blocks_driving() const {
  return app.show_title || app.fmv_player.active() ||
         app.story_intro.stage() == carview::StoryStage::kBootSplash ||
         app.story_intro.disclaimer_active() || loading_screen.active() ||
         app.campaign.is_blocking_gameplay() || ceremony.active || grid_menu_open ||
         event_summary_open() || menu.open || map_open || picking || events_page.is_open() ||
         outpost_hub_open || garage_open || shop.is_open() || autoshow.is_open() ||
         career_page.is_open() || hub_menu.open() || settings_page.is_open() || paint_open ||
         club_open || car_club_open || app.rally_hub_open || app.rally_service_open ||
         app.rally_results_open || rally_entry != carview::RallyEntryPopup::kNone ||
         h2h_screens.active() || photo_mode.active() || replay_viewer.active() ||
         replay_viewer.browser_open() || achievements.screen_open() || mods_page.is_open() ||
         save_page.is_open() || slice12.trainer_overlay.is_open() ||
         slice12.cam_editor_overlay.is_open() || rewind_buf.active() ||
         (app.race && app.race->player_finished());
}

carview::TouchPixelPoint DriveSession::window_to_ui_coords(float mx, float my) const {
  int win_w = 0, win_h = 0;
  if (app.window) SDL_GetWindowSize(app.window, &win_w, &win_h);
  if (last_hud_vp.phys_w > 1.0f && last_hud_vp.phys_h > 1.0f) {
    return carview::window_to_ui_point(mx, my, win_w > 0 ? win_w : int(last_hud_vp.phys_w),
                                       win_h > 0 ? win_h : int(last_hud_vp.phys_h), last_hud_vp);
  }
  const float sx = (win_w > 0 && last_ui_w > 0) ? (float(last_ui_w) / float(win_w)) : 1.0f;
  const float sy = (win_h > 0 && last_ui_h > 0) ? (float(last_ui_h) / float(win_h)) : 1.0f;
  return {mx * sx, my * sy};
}

void DriveSession::poll_sdl_events() {
  // Always sync safe-area insets (display cutouts / gesture bars) and release
  // driving touch fingers immediately on programmatic modal transitions.
  if (app.window) {
    SDL_Rect safe{};
    int win_w = 0, win_h = 0;
    SDL_GetWindowSize(app.window, &win_w, &win_h);
    if (win_w > 0 && win_h > 0 && SDL_GetWindowSafeArea(app.window, &safe)) {
      app.touch_controls.set_safe_insets(
          carview::touch_safe_insets_from_rect(safe.x, safe.y, safe.w, safe.h, win_w, win_h));
    }
  }
  {
    const bool modal_now = touch_blocks_driving();
    if (modal_now && !prev_touch_menu_open_) {
      app.touch_controls.clear_fingers();
    } else if (!modal_now && prev_touch_menu_open_) {
      menu_touch_fingers_.clear();
      menu_pinch_prev_dist_ = 0.0f;
      menu_scroll_accum_x_ = 0.0f;
      menu_scroll_accum_y_ = 0.0f;
      touch_holding_cutscene_skip_ = false;
    }
    prev_touch_menu_open_ = modal_now;
  }
  // Clear rewind history when entering a Barn Find discovery so stale snapshots never leak across it.
  if (app.campaign.barn_discovery_active() && !world_rewind_snaps.empty()) {
    rewind_buf.reset_history(vehicle.time());
    world_rewind_snaps.clear();
  }
#ifdef __EMSCRIPTEN__
  if (shift_wgpu_poll_quit_requested()) {
    save_now("web exit");
    running = false;
    return;
  }
  {
    static bool s_web_hidden = false;
    const bool now_hidden = shift_wgpu_is_tab_hidden() != 0;
    if (now_hidden != s_web_hidden) {
      s_web_hidden = now_hidden;
      if (now_hidden) {
        window_occluded = true;
        gamepad_rumble.reset();
        for (SDL_Gamepad* pad : pads) {
          SDL_RumbleGamepad(pad, 0, 0, 0);
        }
        slice12.release_all(pads);
        g_trigger_shift_latched.clear();
        save_now("tab hidden");
        app.audio_host.stop_device();
      } else {
        window_occluded = false;
        window_minimized = false;
        last_tick_ns = SDL_GetTicksNS();
        host.frame_pacer.reset();
        app.audio_host.start_device();
      }
    }
  }
#endif
  auto mute_all_haptics = [&]() {
    gamepad_rumble.reset();
    for (SDL_Gamepad* pad : pads) {
      SDL_RumbleGamepad(pad, 0, 0, 0);
#ifndef __EMSCRIPTEN__
      SDL_RumbleGamepadTriggers(pad, 0, 0, 0);
#endif
    }
    slice12.release_all(pads);
    g_trigger_shift_latched.clear();
  };
  SDL_Event e;
  while (SDL_PollEvent(&e)) {
            // Suppress SDL3's synthesized touch-to-mouse events inside DriveSession
            // so finger events never double-fire clicks or flash Keyboard glyphs (P0-1).
            if (((e.type == SDL_EVENT_MOUSE_BUTTON_DOWN || e.type == SDL_EVENT_MOUSE_BUTTON_UP) &&
                 e.button.which == SDL_TOUCH_MOUSEID) ||
                (e.type == SDL_EVENT_MOUSE_MOTION && e.motion.which == SDL_TOUCH_MOUSEID) ||
                (e.type == SDL_EVENT_MOUSE_WHEEL && e.wheel.which == SDL_TOUCH_MOUSEID)) {
              continue;
            }
            if ((e.type == SDL_EVENT_KEY_DOWN || e.type == SDL_EVENT_KEY_UP) && e.key.key == SDLK_AC_BACK) {
              e.key.key = SDLK_ESCAPE;
            }
            if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_TERMINATING) running = false;
            // Android / mobile lifecycle (WILL/DID_ENTER_BACKGROUND, FOREGROUND, LOW_MEMORY).
            if (const auto lc = app_lifecycle.handle_event(e.type, app.audio_host.running()); lc.handled) {
              if (e.type == SDL_EVENT_WILL_ENTER_BACKGROUND || e.type == SDL_EVENT_DID_ENTER_BACKGROUND) {
                app.touch_controls.clear_fingers();
                menu_touch_fingers_.clear();
                touch_holding_cutscene_skip_ = false;
                map_dragging = false;
                map_drag_moved = false;
                mute_all_haptics();
                host.renderer.suspend_surface();
              } else if (e.type == SDL_EVENT_WILL_ENTER_FOREGROUND || e.type == SDL_EVENT_DID_ENTER_FOREGROUND) {
                host.renderer.resume_surface();
              }
              if (lc.pause_audio) app.audio_host.stop_device();
              if (lc.flush_save) save_now("background");
              if (lc.wait_gpu_idle) host.renderer.wait_idle();
              if (lc.recreate_swapchain) host.renderer.invalidate_swapchain();
              if (lc.resume_audio) app.audio_host.start_device();
              if (lc.reset_frame_clock) {
                window_minimized = false;
                window_occluded = false;
                last_tick_ns = SDL_GetTicksNS();
                host.frame_pacer.reset();
              }
              if (lc.trim_memory) {
                host.showroom.set_low_memory_mode(true);
                host.showroom.set_world_texture_budget({48u * 1024u * 1024u, 256u});
                host.showroom.drain_world_buffer_pool();
                if (!festival_guests.empty()) {
                  host.renderer.wait_idle();
                  host.showroom.set_instances({});
                  festival_guests.clear();
                }
                carview::trim_android_memory();
              }
              continue;
            }
            if (e.type == SDL_EVENT_DISPLAY_CURRENT_MODE_CHANGED && app.window) {
              const SDL_DisplayID disp = SDL_GetDisplayForWindow(app.window);
              if (const SDL_DisplayMode* dm = disp ? SDL_GetCurrentDisplayMode(disp) : nullptr) {
                if (dm->refresh_rate > 10.0f) {
                  host.display_hz = int(std::lround(dm->refresh_rate));
                  host.renderer.set_display_hz(host.display_hz);
                  host.frame_pacer.set_interval(carview::modern::fps_cap_interval(host.active_graphics.fps_cap, host.display_hz));
                }
              }
              continue;
            }
#ifdef __ANDROID__
            if (e.type == SDL_EVENT_SENSOR_UPDATE && app.accel_sensor &&
                e.sensor.which == SDL_GetSensorID(app.accel_sensor)) {
              if (app.touch_controls.visibility() != carview::TouchVisibility::kOff &&
                  app.touch_controls.steer_mode() == carview::TouchSteerMode::kTilt) {
                const SDL_DisplayID disp = app.window ? SDL_GetDisplayForWindow(app.window) : SDL_GetPrimaryDisplay();
                const SDL_DisplayOrientation cur_ori =
                    disp ? SDL_GetCurrentDisplayOrientation(disp) : SDL_ORIENTATION_LANDSCAPE;
                const SDL_DisplayOrientation nat_ori =
                    disp ? SDL_GetNaturalDisplayOrientation(disp) : SDL_ORIENTATION_PORTRAIT;
                const bool landscape_natural =
                    (nat_ori == SDL_ORIENTATION_LANDSCAPE || nat_ori == SDL_ORIENTATION_LANDSCAPE_FLIPPED);
                const float roll_rad = carview::compute_tilt_roll_rad(
                    e.sensor.data[0], e.sensor.data[1], e.sensor.data[2], int(cur_ori), landscape_natural);
                app.touch_controls.set_tilt_roll(roll_rad);
              }
              continue;
            }
#endif
            // Instant alt-tab / focus / occlusion fast path (handled before any overlay
            // continue guards; ZERO wait_idle and ZERO swapchain recreate on focus gain).
            if (e.type == SDL_EVENT_WINDOW_FOCUS_LOST) {
              app.touch_controls.clear_fingers();
              menu_touch_fingers_.clear();
              touch_holding_cutscene_skip_ = false;
              map_dragging = false;
              map_drag_moved = false;
              host.renderer.set_window_focused(false);
              mute_all_haptics();
              slice12.on_sdl_event(e, pads);
            } else if (e.type == SDL_EVENT_WINDOW_FOCUS_GAINED) {
              window_minimized = false;
              window_occluded = false;
              host.renderer.set_window_focused(true);
              slice12.on_sdl_event(e, pads);
              last_tick_ns = SDL_GetTicksNS();
              host.frame_pacer.reset();
            } else if (e.type == SDL_EVENT_WINDOW_MINIMIZED) {
              app.touch_controls.clear_fingers();
              menu_touch_fingers_.clear();
              touch_holding_cutscene_skip_ = false;
              map_dragging = false;
              map_drag_moved = false;
              window_minimized = true;
              mute_all_haptics();
            } else if (e.type == SDL_EVENT_WINDOW_RESTORED || e.type == SDL_EVENT_WINDOW_EXPOSED) {
              window_minimized = false;
              window_occluded = false;
              last_tick_ns = SDL_GetTicksNS();
              host.frame_pacer.reset();
            } else if (e.type == SDL_EVENT_WINDOW_OCCLUDED) {
              app.touch_controls.clear_fingers();
              menu_touch_fingers_.clear();
              touch_holding_cutscene_skip_ = false;
              map_dragging = false;
              map_drag_moved = false;
              window_occluded = true;
              mute_all_haptics();
            }
            // Universal controller hot-plug (works on title screen, every menu, and driving).
            if (e.type == SDL_EVENT_GAMEPAD_ADDED) {
              bool dup = false;
              for (SDL_Gamepad* p : pads)
                if (SDL_GetGamepadID(p) == e.gdevice.which) dup = true;
              if (!dup) {
                if (SDL_Gamepad* pad = SDL_OpenGamepad(e.gdevice.which)) {
                  pads.push_back(pad);
                  std::printf("gamepad: %s\n", SDL_GetGamepadName(pad) ? SDL_GetGamepadName(pad) : "(unnamed)");
                  slice12.invalidate_dualsense_state();
                  slice12.sync_pad_capabilities(pads, true);
                  slice12.sync_wheel_devices();
                }
              }
              continue;
            }
            if (e.type == SDL_EVENT_GAMEPAD_REMOVED) {
              g_trigger_shift_latched.erase({e.gdevice.which, int(SDL_GAMEPAD_AXIS_LEFT_TRIGGER)});
              g_trigger_shift_latched.erase({e.gdevice.which, int(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER)});
              bool removed_active = false;
              const bool was_pad_input = !slice12.last_input_was_keyboard_;
              for (size_t k = 0; k < pads.size(); ++k)
                if (SDL_GetGamepadID(pads[k]) == e.gdevice.which) {
                  SDL_CloseGamepad(pads[k]);
                  pads.erase(pads.begin() + long(k));
                  removed_active = true;
                  if (pads.empty()) g_x_prompt_consumed = false;
                  mute_all_haptics();
                  slice12.invalidate_dualsense_state();
                  slice12.sync_pad_capabilities(pads, false);
                  slice12.sync_wheel_devices();
                  break;
                }
              if (removed_active) {
                if ((was_pad_input || pads.empty()) && !touch_blocks_driving() && !picking) {
                  open_menu();
                  notice = "CONTROLLER DISCONNECTED — GAME PAUSED";
                  notice_until = vehicle.time() + 3.5;
                } else if (pads.empty()) {
                  notice = "CONTROLLER DISCONNECTED";
                  notice_until = vehicle.time() + 3.0;
                }
              }
              continue;
            }
            if (e.type == SDL_EVENT_JOYSTICK_ADDED || e.type == SDL_EVENT_JOYSTICK_REMOVED) {
              bool removed_wheel = false;
              if (e.type == SDL_EVENT_JOYSTICK_REMOVED) {
                for (const auto& w : slice12.wheel_joysticks_) {
                  if (w.id == e.jdevice.which) {
                    removed_wheel = true;
                    break;
                  }
                }
              }
              slice12.sync_wheel_devices();
              if (removed_wheel) {
                mute_all_haptics();
                if (!touch_blocks_driving() && !picking) {
                  open_menu();
                  notice = "WHEEL DISCONNECTED — GAME PAUSED";
                  notice_until = vehicle.time() + 3.5;
                }
              }
              continue;
            }
            if (e.type == SDL_EVENT_GAMEPAD_BUTTON_UP && e.gbutton.button == SDL_GAMEPAD_BUTTON_WEST) {
              g_x_prompt_consumed = false;
            }
            if (e.type == SDL_EVENT_GAMEPAD_AXIS_MOTION &&
                (e.gaxis.axis == SDL_GAMEPAD_AXIS_LEFT_TRIGGER || e.gaxis.axis == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER)) {
              const float trig_norm = std::clamp(float(e.gaxis.value) / 32767.0f, 0.0f, 1.0f);
              if (trig_norm < 0.35f) {
                g_trigger_shift_latched[{e.gaxis.which, int(e.gaxis.axis)}] = false;
              }
            }
            // Drop background input events whenever unfocused, minimized, occluded, or backgrounded.
            const bool input_focused =
                slice12.window_focused_ && !window_minimized && !window_occluded && !app_lifecycle.backgrounded;
            if (!input_focused) {
              continue;
            }
            // R3-UI-02: Auto-switch UI4 GlyphSet (Keyboard / Xbox / PlayStation) by most recent active input device.
            if ((e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) || e.type == SDL_EVENT_MOUSE_BUTTON_DOWN ||
                e.type == SDL_EVENT_MOUSE_WHEEL) {
              slice12.notify_keyboard_or_mouse_input();
            } else if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
              slice12.notify_gamepad_input(e.gbutton.which, pads);
              app.touch_controls.notify_gamepad_input(touch_clock_s());
            } else if (e.type == SDL_EVENT_GAMEPAD_AXIS_MOTION) {
              // Only a stick or trigger pushed past the threshold switches the
              // glyphs, not one resting there: a drifting stick or a trigger
              // that rests off zero sends motion events all the time, and
              // took the help bar back to the pad's buttons after a key.
              static std::map<std::pair<SDL_JoystickID, int>, bool> axis_out;
              bool& out = axis_out[{e.gaxis.which, int(e.gaxis.axis)}];
              const bool now_out = std::abs(int(e.gaxis.value)) > 10000;
              if (now_out && !out) {
                slice12.notify_gamepad_input(e.gaxis.which, pads);
                app.touch_controls.notify_gamepad_input(touch_clock_s());
              }
              out = now_out;
            } else if ((e.type == SDL_EVENT_JOYSTICK_BUTTON_DOWN ||
                        (e.type == SDL_EVENT_JOYSTICK_HAT_MOTION && e.jhat.value != SDL_HAT_CENTERED)) &&
                       !SDL_IsGamepad(e.type == SDL_EVENT_JOYSTICK_BUTTON_DOWN ? e.jbutton.which : e.jhat.which)) {
              slice12.notify_gamepad_input(0, pads);
              app.touch_controls.notify_gamepad_input(touch_clock_s());
            }
            // macOS Command shortcuts (Cmd+,, Ctrl+Cmd+F, Cmd+Shift+P, Cmd+Shift+B, Cmd+T, Cmd+Q).
            if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
#if defined(__APPLE__)
              constexpr bool kIsMacOs = true;
#else
              constexpr bool kIsMacOs = false;
#endif
              const auto sc = carview::match_macos_shortcut(e.key.key, e.key.mod, kIsMacOs);
              if (sc == carview::PlatformShortcut::kQuit) {
                running = false;
                continue;
              } else if (sc == carview::PlatformShortcut::kSettings) {
                open_settings(-1);
                settings_live_overlay = true;
                app.audio_host.trigger_ui(audio::UiCue::kMenuOpen);
                continue;
              } else if (sc == carview::PlatformShortcut::kToggleFullscreen) {
#ifndef __EMSCRIPTEN__
                const bool fs = (SDL_GetWindowFlags(app.window) & SDL_WINDOW_FULLSCREEN) != 0;
                app.fullscreen = !fs;
                SDL_SetWindowFullscreen(app.window, !fs);
#endif
                continue;
              } else if (sc == carview::PlatformShortcut::kPhotoMode && !picking &&
                         !((app.race && results_page > 0) || race_quitting ||
                           (race_screens.active() && race_screens.screen() >= race_flow::Screen::kFinishBanner) ||
                           app.rally_results_open || app.rally_service_open ||
                           (app.race && app.race->player_finished()))) {
                const drive::Vec3 pat = vehicle.position();
                const drive::Vec3 pf = drive::rotate(vehicle.orientation(), {0, 0, 1});
                photo_mode.set_metric_units(app.metric_units);
                photo_mode.enter({pat.x, pat.y, pat.z}, std::atan2(pf.x, pf.z),
                                 carview::PhotoLimits::from_settings(live_photo_through_walls, live_photo_wider_limits));
                continue;
              } else if (sc == carview::PlatformShortcut::kBugBookmark && app.playtest_recorder.active()) {
                playtest_bug_mark_requested = true;
                continue;
              } else if (sc == carview::PlatformShortcut::kTrainerOrTime) {
                app.tod_clock.step_hours(1.0);
                if (traffic) traffic->set_hour(app.tod_clock.hour());
                notice = "MACOS CMD+T: STEPPED TIME +1H";
                notice_until = vehicle.time() + 2.5;
                continue;
              }
            }
            // Android / touchscreen multi-touch driving controls & menu tap/drag/pinch routing.
            if (e.type == SDL_EVENT_FINGER_DOWN || e.type == SDL_EVENT_FINGER_MOTION ||
                e.type == SDL_EVENT_FINGER_UP || e.type == SDL_EVENT_FINGER_CANCELED) {
              int live_px_w = app.width, live_px_h = app.height;
              int live_win_w = app.width, live_win_h = app.height;
              if (app.window) {
                SDL_GetWindowSizeInPixels(app.window, &live_px_w, &live_px_h);
                SDL_GetWindowSize(app.window, &live_win_w, &live_win_h);
              }
              const int win_w = live_win_w > 0 ? live_win_w : std::max(1, live_px_w);
              const int win_h = live_win_h > 0 ? live_win_h : std::max(1, live_px_h);
              const bool touch_menu_open = touch_blocks_driving();
              if (touch_menu_open) {
                const uint64_t tid = uint64_t(e.tfinger.touchID);
                const int64_t fid = int64_t(e.tfinger.fingerID);
                const auto pt = carview::touch_norm_to_coords(e.tfinger.x, e.tfinger.y, win_w, win_h);
                const SDL_WindowID wid = e.tfinger.windowID;
                const uint64_t ts = e.tfinger.timestamp;
                auto find_mf = [&]() -> MenuTouchFinger* {
                  for (auto& f : menu_touch_fingers_)
                    if (f.touch_id == tid && f.finger_id == fid) return &f;
                  return nullptr;
                };
                if (e.type == SDL_EVENT_FINGER_CANCELED) {
                  menu_touch_fingers_.erase(
                      std::remove_if(menu_touch_fingers_.begin(), menu_touch_fingers_.end(),
                                     [&](const MenuTouchFinger& f) { return f.touch_id == tid && f.finger_id == fid; }),
                      menu_touch_fingers_.end());
                  menu_pinch_prev_dist_ = 0.0f;
                  touch_holding_cutscene_skip_ = false;
                  continue;
                }
                if (e.type == SDL_EVENT_FINGER_DOWN) {
                  menu_touch_fingers_.erase(
                      std::remove_if(menu_touch_fingers_.begin(), menu_touch_fingers_.end(),
                                     [&](const MenuTouchFinger& f) { return f.touch_id == tid && f.finger_id == fid; }),
                      menu_touch_fingers_.end());
                  menu_touch_fingers_.push_back({tid, fid, pt.x, pt.y, pt.x, pt.y, false, false});
                  if (app.campaign.is_cinematic_camera_active() && !app.fmv_player.active()) {
                    touch_holding_cutscene_skip_ = true;
                  }
                  if (menu_touch_fingers_.size() >= 2) {
                    const auto& f0 = menu_touch_fingers_[0];
                    const auto& f1 = menu_touch_fingers_[1];
                    menu_pinch_prev_dist_ = std::hypot(f1.x - f0.x, f1.y - f0.y);
                    // Cancel active map drag when transitioning into 2-finger pinch.
                    map_dragging = false;
                    continue;
                  }
                  menu_scroll_accum_x_ = 0.0f;
                  menu_scroll_accum_y_ = 0.0f;
                  SDL_Event m{};
                  m.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
                  m.button.timestamp = ts;
                  m.button.windowID = wid;
                  m.button.which = 0;
                  m.button.button = SDL_BUTTON_LEFT;
                  m.button.down = true;
                  m.button.clicks = 1;
                  m.button.x = pt.x;
                  m.button.y = pt.y;
                  e = m;
                } else if (e.type == SDL_EVENT_FINGER_MOTION) {
                  MenuTouchFinger* mf = find_mf();
                  if (!mf) continue;
                  const float dx = pt.x - mf->x;
                  const float dy = pt.y - mf->y;
                  mf->x = pt.x;
                  mf->y = pt.y;
                  if (std::hypot(pt.x - mf->start_x, pt.y - mf->start_y) > 14.0f) mf->dragged = true;

                  if (menu_touch_fingers_.size() >= 2) {
                    const auto& f0 = menu_touch_fingers_[0];
                    const auto& f1 = menu_touch_fingers_[1];
                    const float cur_dist = std::hypot(f1.x - f0.x, f1.y - f0.y);
                    if (menu_pinch_prev_dist_ > 12.0f && cur_dist > 12.0f) {
                      const float ratio = std::clamp(cur_dist / menu_pinch_prev_dist_, 0.75f, 1.35f);
                      if (map_open && !map_filter_open && !map_details && map_dialog == carview::MapDialog::kNone) {
                        map_cam.nudge_target_zoom(double(ratio));
                        map_dirty = true;
                      } else if (photo_mode.active() && !photo_mode.gallery_open()) {
                        photo_touch_zoom_ += (ratio - 1.0f) * 14.0f;
                        photo_touch_pan_x_ += (dx / float(win_w)) * 10.0f;
                        photo_touch_pan_y_ -= (dy / float(win_h)) * 10.0f;
                      } else if (paint_open && livery_editor.is_open() && !livery_editor.catalog_open() &&
                                 livery_editor.tab() == carview::EditorTab::kVinylLayers) {
                        const float ds = (ratio - 1.0f) * 0.6f;
                        livery_editor.transform_layer_continuous(0.0f, 0.0f, ds, ds, 0.0f, vehicle.time());
                        sync_livery_preview(true);
                      }
                    }
                    menu_pinch_prev_dist_ = cur_dist;
                    continue;
                  }

                  // Single-finger Photo Mode camera orbit when dragging outside HUD buttons.
                  if (photo_mode.active() && !photo_mode.gallery_open()) {
                    carview::ui::HitZone start_hz{};
                    if (!ui_mouse_hit(mf->start_x, mf->start_y, start_hz)) {
                      photo_touch_look_yaw_ += (dx / float(win_w)) * 18.0f;
                      photo_touch_look_pitch_ -= (dy / float(win_h)) * 18.0f;
                      continue;
                    }
                  }
                  // Single-finger Livery Editor vinyl drag when dragging outside HUD controls.
                  if (paint_open && livery_editor.is_open() && !livery_editor.catalog_open() &&
                      livery_editor.tab() == carview::EditorTab::kVinylLayers && mf->dragged) {
                    carview::ui::HitZone start_hz{};
                    if (!ui_mouse_hit(mf->start_x, mf->start_y, start_hz)) {
                      livery_editor.transform_layer_continuous(dx / float(win_w) * 1.4f, dy / float(win_h) * 1.4f,
                                                               0.0f, 0.0f, 0.0f, vehicle.time());
                      sync_livery_preview(true);
                      mf->scrolled = true;
                      continue;
                    }
                  }
                  // Single-finger drag-to-scroll for scrollable lists & horizontal ticket carousels.
                  const bool direct_drag_screen =
                      map_open || photo_mode.active() || replay_viewer.active() || app.hub_orbit_dragging ||
                      (paint_open && livery_editor.is_open() && !livery_editor.catalog_open());
                  if (!direct_drag_screen && mf->dragged) {
                    menu_scroll_accum_y_ += dy;
                    menu_scroll_accum_x_ += dx;
                    constexpr float kStepY = 38.0f;
                    constexpr float kStepX = 58.0f;
                    float wheel_y = 0.0f;
                    if (std::fabs(menu_scroll_accum_y_) >= kStepY) {
                      wheel_y = (menu_scroll_accum_y_ > 0.0f) ? 1.0f : -1.0f;
                      menu_scroll_accum_y_ -= wheel_y * kStepY;
                    } else if (std::fabs(menu_scroll_accum_x_) >= kStepX &&
                               (events_page.is_open() || outpost_hub_open || garage_open || autoshow.is_open() ||
                                app.rally_hub_open || event_summary_open())) {
                      wheel_y = (menu_scroll_accum_x_ > 0.0f) ? 1.0f : -1.0f;
                      menu_scroll_accum_x_ -= wheel_y * kStepX;
                    }
                    if (wheel_y != 0.0f) {
                      mf->scrolled = true;
                      SDL_Event w{};
                      w.type = SDL_EVENT_MOUSE_WHEEL;
                      w.wheel.timestamp = ts;
                      w.wheel.windowID = wid;
                      w.wheel.which = 0;
                      w.wheel.x = 0.0f;
                      w.wheel.y = wheel_y;
                      w.wheel.mouse_x = pt.x;
                      w.wheel.mouse_y = pt.y;
                      e = w;
                    } else {
                      continue;
                    }
                  } else {
                    SDL_Event m{};
                    m.type = SDL_EVENT_MOUSE_MOTION;
                    m.motion.timestamp = ts;
                    m.motion.windowID = wid;
                    m.motion.which = 0;
                    m.motion.state = SDL_BUTTON_LMASK;
                    m.motion.x = pt.x;
                    m.motion.y = pt.y;
                    m.motion.xrel = dx;
                    m.motion.yrel = dy;
                    e = m;
                  }
                } else if (e.type == SDL_EVENT_FINGER_UP) {
                  bool suppress_up = (menu_touch_fingers_.size() >= 2);
                  if (const MenuTouchFinger* mf = find_mf()) {
                    if (mf->scrolled) suppress_up = true;
                  }
                  menu_touch_fingers_.erase(
                      std::remove_if(menu_touch_fingers_.begin(), menu_touch_fingers_.end(),
                                     [&](const MenuTouchFinger& f) { return f.touch_id == tid && f.finger_id == fid; }),
                      menu_touch_fingers_.end());
                  if (menu_touch_fingers_.size() < 2) menu_pinch_prev_dist_ = 0.0f;
                  if (menu_touch_fingers_.empty()) touch_holding_cutscene_skip_ = false;
                  if (suppress_up) continue;
                  SDL_Event m{};
                  m.type = SDL_EVENT_MOUSE_BUTTON_UP;
                  m.button.timestamp = ts;
                  m.button.windowID = wid;
                  m.button.which = 0;
                  m.button.button = SDL_BUTTON_LEFT;
                  m.button.down = false;
                  m.button.clicks = 1;
                  m.button.x = pt.x;
                  m.button.y = pt.y;
                  e = m;
                }
              } else {
                app.touch_controls.handle_sdl_event(e, float(std::max(1, live_px_w)), float(std::max(1, live_px_h)),
                                                    touch_clock_s());
                continue;
              }
            }
    if (handle_campaign_and_title_event(e)) continue;
    if (handle_grid_and_map_event(e)) continue;
    if (handle_events_and_outpost_event(e)) continue;
    if (handle_hub_shop_event(e)) continue;
    if (handle_rally_career_club_event(e)) continue;
    if (handle_dev_overlays_event(e)) continue;
    if (handle_settings_and_media_event(e)) continue;
            const bool in_post_race =
                (app.race && results_page > 0) || race_quitting ||
                (race_screens.active() && race_screens.screen() >= race_flow::Screen::kFinishBanner) ||
                app.rally_results_open || app.rally_service_open || (app.race && app.race->player_finished());
            auto activate_world_trigger_with_h2h_cue = [&]() {
              const bool h2h_before = festival_mgr && festival_mgr->h2h_active();
              const bool ok = activate_world_trigger();
              if (!h2h_before && festival_mgr && festival_mgr->h2h_active()) {
                app.audio_host.trigger_ui(audio::UiCue::kH2hGo);
              }
              return ok;
            };
            auto key_bound_to_any_action = [&](std::string_view k) {
              for (size_t i = 0; i < size_t(drive::ControlAction::kCount); ++i) {
                if (live_controls.keys.matches(static_cast<drive::ControlAction>(i), k)) return true;
              }
              return false;
            };
            auto try_open_club_details_shortcut = [&]() -> bool {
              if (in_post_race || app.race || picking || touch_blocks_driving()) return false;
              if (club_car < 0 || !app.club_data.cars.count(club_car) || !club_record()) return false;
              club_open_menu();
              if (club_open && club_menu.open() && !club_menu_data.gated()) {
                if (app.fmv_player.active()) app.fmv_player.close();
                club_menu.show_details(club_menu_data, club_car, carview::ClubMenu::Screen::kClosed);
                if (club_menu.tutorial_to > app.saved.club_tutorial) {
                  app.saved.club_tutorial = club_menu.tutorial_to;
                  club_menu_data.tutorial = club_menu.tutorial_to;
                  club_menu.tutorial_to = 0;
                  save_now("1000 club");
                }
              }
              return true;
            };
            if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
              const bool on_banner = app.race && app.race->player_finished() && !picking && results_page == 0;
              if (e.key.key == SDLK_ESCAPE) {
                if (on_banner && results_table) results_table = false;  // B: back to the banner
                else if (app.race && race_screens.screen() == race_flow::Screen::kStayInCar) race_back();  // B: NO
                else if (picking) picking = false;
                else if (!app.race && app.pr_stunt_session.active()) {
                  app.pr_stunt_session.cancel();
                  app.gps_nav.clear();
                  notice = "PR STUNT CANCELLED";
                  notice_until = vehicle.time() + 2.5;
                } else if (!in_post_race) {
                  open_menu();
                }
              }
              const std::string kn = sdl_key_name(e.key.key);
              if ((e.key.key == SDLK_UP || e.key.key == SDLK_DOWN) && !key_bound_to_any_action(kn) &&
                  try_open_club_details_shortcut()) {
                continue;
              }
              const bool photo_key = live_controls.keys.matches(drive::ControlAction::kPhotoMode, kn);
              if (!in_post_race && photo_key && !picking) {
                const drive::Vec3 pat = vehicle.position();
                const drive::Vec3 pf = drive::rotate(vehicle.orientation(), {0, 0, 1});
                photo_mode.set_metric_units(app.metric_units);
                photo_mode.enter({pat.x, pat.y, pat.z}, std::atan2(pf.x, pf.z),
                                 carview::PhotoLimits::from_settings(live_photo_through_walls, live_photo_wider_limits));
              }
              if (e.key.key != SDLK_F3 && live_controls.keys.matches(drive::ControlAction::kTelemetry, kn)) {
                host.perf_overlay_open = !host.perf_overlay_open;
                host.renderer.set_gpu_timing(host.perf_overlay_open || host.inspector_open || app.playtest_recorder.active());
                notice = host.perf_overlay_open ? "TELEMETRY OVERLAY: ON" : "TELEMETRY OVERLAY: OFF";
                notice_until = vehicle.time() + 2.0;
              }
              if (on_banner && e.key.key == SDLK_BACKSPACE) results_table = false;
              else if (!on_banner && !in_post_race && e.key.key == SDLK_BACKSPACE && !key_bound_to_any_action(kn))
                try_trigger_rewind();
              if (on_banner && e.key.key == SDLK_X) results_table = true;  // X: RACE RESULTS
              if (on_banner && e.key.key == SDLK_V) open_replay_viewer(false);  // V: VIEW REPLAY
              if (!in_post_race && !app.race && live_controls.keys.matches(drive::ControlAction::kActivate, kn))
                activate_world_trigger_with_h2h_cue();
              if (!in_post_race && live_controls.keys.matches(drive::ControlAction::kReset, kn)) put_back();
              if (!on_banner && !in_post_race && live_controls.keys.matches(drive::ControlAction::kRewind, kn))
                try_trigger_rewind();
              if (!in_post_race && live_controls.keys.matches(drive::ControlAction::kShiftUp, kn)) pending_shift = +1;
              if (!in_post_race && live_controls.keys.matches(drive::ControlAction::kShiftDown, kn)) pending_shift = -1;
              if (e.key.key == SDLK_L) {
                if (e.key.mod & SDL_KMOD_SHIFT) {
                  light_override = (light_override + 1) % 4;
                  const char* lnames[4] = {"lights: auto", "lights: low beam", "lights: full beam", "lights: fog"};
                  notice = lnames[light_override];
                  notice_until = vehicle.time() + 2;
                } else {
                  driving_line_mode =
                      static_cast<drive::DrivingLineMode>((static_cast<int>(driving_line_mode) + 1) % 3);
                  live_controls.assists.driving_line = static_cast<int>(driving_line_mode);
                  app.race_options.assists = to_difficulty_assists(live_controls.assists, int(car_damage.mode));
                  if (app.race) app.race->set_assists(app.race_options.assists);
                  const char* names[3] = {"driving line: off", "driving line: braking only", "driving line: full"};
                  notice = names[static_cast<int>(driving_line_mode)];
                  notice_until = vehicle.time() + 2;
                }
              }
              if (!in_post_race && live_controls.keys.matches(drive::ControlAction::kMap, kn)) open_map();
              if (live_controls.keys.matches(drive::ControlAction::kRadioPrev, kn)) radio_press(-1);
              if (live_controls.keys.matches(drive::ControlAction::kRadioNext, kn)) radio_press(+1);
              if (app.audio_host.handle_key(e.key.key, e.key.mod, notice)) notice_until = vehicle.time() + 3;
              // SwitchCamera (the rig); without the rig, the front view.
              if (!in_post_race && live_controls.keys.matches(drive::ControlAction::kSwitchCamera, kn)) {
                if (have_rig) rig.cycle();
                else app.front = !app.front;
              }
              if (!in_post_race && e.key.key == SDLK_LEFTBRACKET) browse(-1);
              if (!in_post_race && e.key.key == SDLK_RIGHTBRACKET) browse(1);
              const bool results = app.race && app.race->player_finished() && !picking;
              if (results && (e.key.key == SDLK_RETURN || e.key.key == SDLK_KP_ENTER)) race_continue();
              else if (!in_post_race && (e.key.key == SDLK_RETURN || e.key.key == SDLK_KP_ENTER)) {
                if (picking) take_pick();
                else activate_world_trigger_with_h2h_cue();
              }
              if (results && e.key.key == SDLK_Y) race_restart();
              if (e.key.key == SDLK_T) {
                const bool back = (e.key.mod & SDL_KMOD_SHIFT) != 0;
                app.tod_clock.step_hours(back ? -1.0 : 1.0);
                if (traffic) traffic->set_hour(app.tod_clock.hour());
                const int tot_min = int(app.tod_clock.tod_sec / 60.0);
                char line_buf[64];
                std::snprintf(line_buf, sizeof line_buf, "TIME %02d:%02d", (tot_min / 60) % 24, tot_min % 60);
                notice = line_buf;
                notice_until = vehicle.time() + 3;
              }
              // F6: live tabbed FH1/Pinyon Shift Settings overlay (Shift+F6 opens live Camera Editor).
              if (e.key.key == SDLK_F6) {
                if (e.key.mod & SDL_KMOD_SHIFT) {
                  slice12.cam_editor_overlay.open(slice12.cam_editor_cfg, slice12.imm_cam_cfg, slice12.ht_cfg);
                } else {
                  open_settings(-1);
                  settings_live_overlay = true;
                }
                app.audio_host.trigger_ui(audio::UiCue::kMenuOpen);
              }
              // F10: Pinyon Shift Trainer overlay (isolated user-modded save).
              if (e.key.key == SDLK_F10) {
                slice12.trainer_overlay.toggle();
                app.audio_host.trigger_ui(slice12.trainer_overlay.is_open() ? audio::UiCue::kMenuOpen : audio::UiCue::kCancel);
              }
              // F5: reload the mods' replacement textures (texture_mods.h).
              if (e.key.key == SDLK_F5 && !e.key.repeat) reload_mod_textures();
              // F7: Pinyon Shift-style Achievements screen.
              if (e.key.key == SDLK_F7) {
                eval_achievements(false);
                achievements.open_screen();
                app.audio_host.trigger_ui(audio::UiCue::kMenuOpen);
              }
              // F8: real Vulkan swapchain PNG capture to <user-data>/photos/ (or browser download on Web).
              if (e.key.key == SDLK_F8) {
#ifdef __EMSCRIPTEN__
                shift_wgpu_request_canvas_download("shift-engine-shot.png");
                notice = "SCREENSHOT DOWNLOADING...";
                notice_until = vehicle.time() + 2.5;
#else
                pending_shot = PendingShot::kF8;
                host.renderer.request_capture(show_hud);
#endif
              }
              // F12: pose report (carview-pose-N.txt) + companion PNG in photos/.
              if (e.key.key == SDLK_F12) {
                const drive::Vec3 at = vehicle.position();
                const drive::Vec3 f = drive::rotate(vehicle.orientation(), {0, 0, 1});
                char name[64], line_buf[96];
                std::snprintf(name, sizeof name, "carview-pose-%d.txt", ++app.pose_shot_counter);
#ifdef __EMSCRIPTEN__
                std::error_code pec;
                std::filesystem::create_directories(photos_dir, pec);
                const std::string pose_path = (photos_dir / name).string();
                if (FILE* pf = std::fopen(pose_path.c_str(), "w")) {
                  std::fprintf(pf, "car %s\nposition %.2f %.2f %.2f\nheading %.1f deg\nspeed %.1f km/h\n"
                               "time %.2f s\nhour %s\ncamera %s\nspawn %.2f %.2f %.2f %.4f\n",
                               app.car.c_str(), at.x, at.y, at.z, std::atan2(f.x, f.z) * 57.29578, vehicle.speed() * 3.6,
                               vehicle.time(), traffic ? std::to_string(traffic->hour()).c_str() : "12 (no traffic)",
                               have_rig ? drive::camera_mode_name(rig.mode()) : (app.front ? "front" : "chase"), at.x, at.y, at.z,
                               std::atan2(f.x, f.z));
                  std::fclose(pf);
                }
                char png_name[64];
                std::snprintf(png_name, sizeof png_name, "shift-engine-pose-%d.png", app.pose_shot_counter);
                shift_wgpu_request_canvas_download(png_name);
                std::snprintf(line_buf, sizeof line_buf, "pose + png downloading: %s", png_name);
#else
                if (FILE* pf = std::fopen(name, "w")) {
                  std::fprintf(pf, "car %s\nposition %.2f %.2f %.2f\nheading %.1f deg\nspeed %.1f km/h\n"
                               "time %.2f s\nhour %s\ncamera %s\nspawn %.2f %.2f %.2f %.4f\n",
                               app.car.c_str(), at.x, at.y, at.z, std::atan2(f.x, f.z) * 57.29578, vehicle.speed() * 3.6,
                               vehicle.time(), traffic ? std::to_string(traffic->hour()).c_str() : "12 (no traffic)",
                               have_rig ? drive::camera_mode_name(rig.mode()) : (app.front ? "front" : "chase"), at.x, at.y, at.z,
                               std::atan2(f.x, f.z));
                  std::fclose(pf);
                  std::snprintf(line_buf, sizeof line_buf, "pose + png saved: %s", name);
                  pending_f12_pose_name = name;
                  pending_shot = PendingShot::kF12;
                  host.renderer.request_capture(show_hud);
                } else {
                  std::snprintf(line_buf, sizeof line_buf, "cannot write %s", name);
                }
#endif
                notice = line_buf;
                notice_until = vehicle.time() + 3;
              }
              if (e.key.key == SDLK_H || e.key.key == SDLK_F2) {
                const bool h2h_active_now = !in_post_race && e.key.key == SDLK_H && festival_mgr && !app.race &&
                                            festival_mgr->h2h_active();
                const bool h2h_prompt = !in_post_race && e.key.key == SDLK_H && festival_mgr && !app.race &&
                                        festival_mgr->hud(vehicle.time()).prompt_visible;
                if (h2h_active_now) {
                  festival_mgr->cancel_head_to_head();
                  app.audio_host.trigger_ui(audio::UiCue::kCancel);
                  notice = "HEAD-TO-HEAD RACE CANCELLED";
                  notice_until = vehicle.time() + 2.5;
                  minimap_at = -1;
                } else if (h2h_prompt) {
                  const drive::Vec3 fp = vehicle.position();
                  const drive::Vec3 ff = drive::rotate(vehicle.orientation(), {0, 0, 1});
                  if (festival_mgr->start_head_to_head({fp.x, fp.y, fp.z}, std::atan2(ff.x, ff.z), vehicle.time())) {
                    club_pending.encounter_started = true;
                    app.audio_host.trigger_ui(audio::UiCue::kH2hGo);
                    notice = "HEAD-TO-HEAD RACE STARTED!";
                    notice_until = vehicle.time() + 2.5;
                    minimap_at = -1;
                  }
                } else if (!in_post_race) {
                  show_hud = !show_hud;
                  if (!show_hud) {
                    for (int layer : {0, 1, 3}) host.renderer.set_overlay({}, 0, 0, 0, 0, layer);
                    host.renderer.set_ui({});
                    mm_size = 0;
                  }
                  radio_popup_gpu = {};
                  minimap_at = -1;
                }
              }
            }
            if (e.type == SDL_EVENT_GAMEPAD_AXIS_MOTION &&
                (e.gaxis.axis == SDL_GAMEPAD_AXIS_LEFT_TRIGGER || e.gaxis.axis == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER)) {
              const float trig_norm = std::clamp(float(e.gaxis.value) / 32767.0f, 0.0f, 1.0f);
              bool& latched = g_trigger_shift_latched[{e.gaxis.which, int(e.gaxis.axis)}];
              if (trig_norm < 0.35f) {
                latched = false;
              } else if (trig_norm > 0.50f && !latched) {
                latched = true;
                if (!in_post_race && !picking) {
                  const drive::ControllerLayout pad_layout = drive::apply_handbrake_clutch_swap(
                      drive::default_controller_layout(live_controls.layout_id), live_controls.switch_handbrake_clutch);
                  const drive::PadControl pc = (e.gaxis.axis == SDL_GAMEPAD_AXIS_LEFT_TRIGGER)
                                                   ? drive::PadControl::kLeftTrigger
                                                   : drive::PadControl::kRightTrigger;
                  const std::string_view act = pad_layout.action_for(pc);
                  if (act == "ShiftUp") pending_shift = +1;
                  else if (act == "ShiftDown") pending_shift = -1;
                }
              }
            }
            if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
              const drive::ControllerLayout pad_layout = drive::apply_handbrake_clutch_swap(
                  drive::default_controller_layout(live_controls.layout_id), live_controls.switch_handbrake_clutch);
              const drive::PadControl pc = pad_control_from_button(e.gbutton.button);
              const std::string_view act = pad_layout.action_for(pc);
              // R3-UI-02: Consume X completely when activating a world prompt (Festival/Outpost/Event/Hub/H2H/picker)
              // so it never leaks into ShiftDown / ShiftUp / Rewind / Brake on any controller layout.
              if (e.gbutton.button == SDL_GAMEPAD_BUTTON_WEST && !in_post_race) {
                const bool has_prompt =
                    picking || active_trigger.in_range || (!app.race && app.campaign.ftc_sign_up_event() > 0) ||
                    (festival_mgr && !app.race && festival_mgr->hud(vehicle.time()).prompt_visible);
                if (has_prompt) {
                  if (picking) take_pick();
                  else activate_world_trigger_with_h2h_cue();
                  g_x_prompt_consumed = true;
                  continue;
                }
              }
              if (!in_post_race && e.gbutton.button == SDL_GAMEPAD_BUTTON_START) open_menu();
              if (!in_post_race && act == "Rewind" && !picking) {
                try_trigger_rewind();
              } else if (!in_post_race && e.gbutton.button == SDL_GAMEPAD_BUTTON_BACK) {
                if (rewind_buf.rewind_on_back() && !picking) try_trigger_rewind();
                else open_map();
              } else if (!in_post_race && act == "Map") {
                open_map();
              }
              const auto gb = e.gbutton.button;
              if ((gb == SDL_GAMEPAD_BUTTON_DPAD_UP || gb == SDL_GAMEPAD_BUTTON_DPAD_DOWN) && act.empty() &&
                  try_open_club_details_shortcut())
                continue;
              if (!in_post_race && act == "PhotoMode" && !picking) {
                const drive::Vec3 pat = vehicle.position();
                const drive::Vec3 pf = drive::rotate(vehicle.orientation(), {0, 0, 1});
                photo_mode.set_metric_units(app.metric_units);
                photo_mode.enter({pat.x, pat.y, pat.z}, std::atan2(pf.x, pf.z),
                                 carview::PhotoLimits::from_settings(live_photo_through_walls, live_photo_wider_limits));
              }
              if (!in_post_race && act == "Telemetry" && !picking) {
                host.perf_overlay_open = !host.perf_overlay_open;
                host.renderer.set_gpu_timing(host.perf_overlay_open || host.inspector_open || app.playtest_recorder.active());
                notice = host.perf_overlay_open ? "TELEMETRY OVERLAY: ON" : "TELEMETRY OVERLAY: OFF";
                notice_until = vehicle.time() + 2.0;
              }
              if (act == "RadioLeft") radio_press(-1);
              if (act == "RadioRight") radio_press(+1);
              if (!in_post_race && act == "ShiftUp") pending_shift = +1;
              if (!in_post_race && act == "ShiftDown") pending_shift = -1;
              if (!in_post_race && act == "SwitchCamera") {
                if (picking || !have_rig) browse(1);
                else rig.cycle();
              }
              if (!in_post_race && picking && e.gbutton.button == SDL_GAMEPAD_BUTTON_LEFT_SHOULDER) browse(-1);
              if (!in_post_race && picking && e.gbutton.button == SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER &&
                  act != "SwitchCamera")
                browse(1);
              if (app.race && app.race->player_finished() && !picking) {
                if (e.gbutton.button == SDL_GAMEPAD_BUTTON_SOUTH) race_continue();
                if (e.gbutton.button == SDL_GAMEPAD_BUTTON_NORTH) race_restart();
                // X opens the RACE RESULTS table from the banner; B closes it or opens Replay (SPEC-EVENT-REWARDS).
                if (results_page == 0 && e.gbutton.button == SDL_GAMEPAD_BUTTON_WEST) results_table = true;
                if (results_page == 0 && e.gbutton.button == SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER) open_replay_viewer(false);
                if (e.gbutton.button == SDL_GAMEPAD_BUTTON_EAST) {
                  if (results_table) results_table = false;
                  else if (results_page == 0) open_replay_viewer(false);
                  else race_back();
                }
              }
            }
            if (app.race && app.race->player_finished() && !picking && e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
              const bool on_stay = (race_screens.screen() == race_flow::Screen::kStayInCar);
              if (e.button.button == SDL_BUTTON_RIGHT) {
                if (results_table) {
                  app.audio_host.trigger_ui(audio::UiCue::kCancel);
                  results_table = false;
                } else if (on_stay) {
                  race_back();
                } else if (results_page == 0) {
                  app.audio_host.trigger_ui(audio::UiCue::kCancel);
                  race_continue();
                }
              } else if (e.button.button == SDL_BUTTON_LEFT) {
                carview::ui::HitZone hz{};
                if (ui_mouse_hit(e.button.x, e.button.y, hz) && hz.group == carview::ui4::kHitButton) {
                  if (results_page == 0 && results_table) {
                    app.audio_host.trigger_ui(audio::UiCue::kCancel);
                    results_table = false;
                  } else if (results_page == 0) {
                    app.audio_host.trigger_ui(audio::UiCue::kAccept);
                    if (hz.index == 0) race_continue();
                    else if (hz.index == 1) race_restart();
                    else if (hz.index == 2) results_table = true;
                    else if (hz.index == 3) open_replay_viewer(false);
                  } else if (on_stay && hz.index == 1) {
                    race_back();
                  } else {
                    app.audio_host.trigger_ui(audio::UiCue::kAccept);
                    race_continue();
                  }
                } else if (!on_stay) {
                  app.audio_host.trigger_ui(audio::UiCue::kAccept);
                  if (results_table) results_table = false;
                  else race_continue();
                }
              }
            }
  }
  // R3-UI-01 / INP-12 / INP-22: Left-stick menu navigation + held D-pad repeat
  // with deadzone, axis-dominance lock & modal-screen transition latch routed through
  // the FULL modal input chain across all core screens (excluding continuous analog
  // left-stick modes: World Map pan when filter is closed, Photo Mode camera flight,
  // and Livery vinyl drag).
  static MenuStickNav menu_stick_nav;
  static bool menu_stick_was_active = false;
  static uint32_t prev_modal_screen_id = 0;
  static SDL_GamepadButton dpad_held_btn = SDL_GAMEPAD_BUTTON_INVALID;
  static double dpad_next_repeat_s = 0.0;
  static bool dpad_latched_until_release = false;
  const bool livery_non_vinyl_open =
      paint_open && (!livery_editor.is_open() || livery_editor.catalog_open() ||
                     livery_editor.tab() != carview::EditorTab::kVinylLayers);
  const bool title_nav_open = app.show_title && !settings_page.is_open() && app.title.menu_visible();
  const bool map_filter_nav_open = map_open && map_filter_open;
  const bool blocking_video_or_map =
      app.fmv_player.active() || loading_screen.active() || (map_open && !map_filter_open) ||
      (photo_mode.active() && !photo_mode.gallery_open()) || rewind_buf.active();
  const bool nav_input_focused =
      slice12.window_focused_ && !window_minimized && !window_occluded && !app_lifecycle.backgrounded;
  uint32_t modal_screen_id = 0;
  if (title_nav_open) modal_screen_id |= (1u << 0);
  if (app.race && grid_menu_open) modal_screen_id |= (1u << 1);
  if (events_page.is_open()) modal_screen_id |= (1u << 2);
  if (event_summary_open()) modal_screen_id |= (1u << 3);
  if (outpost_hub_open) modal_screen_id |= (1u << 4);
  if (garage_open) modal_screen_id |= (1u << 5);
  if (autoshow.is_open()) modal_screen_id |= (1u << 6);
  if (shop.is_open()) modal_screen_id |= (1u << 7);
  if (livery_non_vinyl_open) modal_screen_id |= (1u << 8);
  if (club_open) modal_screen_id |= (1u << 9);
  if (car_club_open) modal_screen_id |= (1u << 10);
  if (app.rally_hub_open) modal_screen_id |= (1u << 11);
  if (app.rally_service_open) modal_screen_id |= (1u << 12);
  if (app.rally_results_open) modal_screen_id |= (1u << 13);
  if (replay_viewer.browser_open()) modal_screen_id |= (1u << 14);
  if (photo_mode.active() && photo_mode.gallery_open()) modal_screen_id |= (1u << 15);
  if (settings_page.is_open() && !settings_page.capturing_key()) modal_screen_id |= (1u << 16);
  if (menu.open) modal_screen_id |= (1u << 17);
  if (career_page.is_open()) modal_screen_id |= (1u << 18);
  if (hub_menu.open()) modal_screen_id |= (1u << 19);
  if (achievements.screen_open()) modal_screen_id |= (1u << 20);
  if (mods_page.is_open()) modal_screen_id |= (1u << 21);
  if (save_page.is_open()) modal_screen_id |= (1u << 22);
  if (slice12.trainer_overlay.is_open()) modal_screen_id |= (1u << 23);
  if (slice12.cam_editor_overlay.is_open()) modal_screen_id |= (1u << 24);
  if (map_filter_nav_open) modal_screen_id |= (1u << 25);
  const bool menu_nav_active =
      nav_input_focused && !pads.empty() && !blocking_video_or_map && (modal_screen_id != 0);
  auto dispatch_synthetic_dpad = [&](SDL_JoystickID which, SDL_GamepadButton btn) {
    slice12.notify_gamepad_input(which, pads);
    SDL_Event syn{};
    syn.type = SDL_EVENT_GAMEPAD_BUTTON_DOWN;
    syn.gbutton.which = which;
    syn.gbutton.down = true;
    syn.gbutton.button = static_cast<Uint8>(btn);
    if (!handle_campaign_and_title_event(syn) &&
        !handle_grid_and_map_event(syn) &&
        !handle_events_and_outpost_event(syn) &&
        !handle_hub_shop_event(syn) &&
        !handle_rally_career_club_event(syn) &&
        !handle_dev_overlays_event(syn)) {
      handle_settings_and_media_event(syn);
    }
  };
  if (!menu_nav_active) {
    menu_stick_nav.reset();
    menu_stick_was_active = false;
    prev_modal_screen_id = 0;
    dpad_held_btn = SDL_GAMEPAD_BUTTON_INVALID;
    dpad_next_repeat_s = 0.0;
    dpad_latched_until_release = false;
  } else {
    double best_lx = 0.0, best_ly = 0.0, best_mag2 = -1.0;
    SDL_JoystickID best_which = 0;
    SDL_GamepadButton cur_dpad = SDL_GAMEPAD_BUTTON_INVALID;
    SDL_JoystickID dpad_which = 0;
    for (SDL_Gamepad* pad : pads) {
      const double lx = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTX) / 32767.0;
      const double ly = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTY) / 32767.0;
      const double mag2 = lx * lx + ly * ly;
      if (mag2 > best_mag2) {
        best_mag2 = mag2;
        best_lx = lx;
        best_ly = ly;
        best_which = SDL_GetGamepadID(pad);
      }
      if (cur_dpad == SDL_GAMEPAD_BUTTON_INVALID) {
        if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_UP)) cur_dpad = SDL_GAMEPAD_BUTTON_DPAD_UP;
        else if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_DOWN)) cur_dpad = SDL_GAMEPAD_BUTTON_DPAD_DOWN;
        else if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_LEFT)) cur_dpad = SDL_GAMEPAD_BUTTON_DPAD_LEFT;
        else if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_RIGHT)) cur_dpad = SDL_GAMEPAD_BUTTON_DPAD_RIGHT;
        if (cur_dpad != SDL_GAMEPAD_BUTTON_INVALID) dpad_which = SDL_GetGamepadID(pad);
      }
    }
    const bool screen_changed = (!menu_stick_was_active) || (modal_screen_id != prev_modal_screen_id);
    if (screen_changed) {
      menu_stick_was_active = true;
      prev_modal_screen_id = modal_screen_id;
      if (std::fabs(best_lx) >= menu_stick_nav.release_threshold ||
          std::fabs(best_ly) >= menu_stick_nav.release_threshold) {
        menu_stick_nav.latch_until_neutral();
      } else {
        menu_stick_nav.reset();
      }
      dpad_held_btn = SDL_GAMEPAD_BUTTON_INVALID;
      dpad_next_repeat_s = 0.0;
      dpad_latched_until_release = (cur_dpad != SDL_GAMEPAD_BUTTON_INVALID);
    }
    const double now_s = double(SDL_GetTicksNS()) * 1e-9;
    const MenuStickNav::Dir dir = menu_stick_nav.update(best_lx, best_ly, now_s);
    if (dir != MenuStickNav::Dir::kNone) {
      SDL_GamepadButton stick_btn = SDL_GAMEPAD_BUTTON_INVALID;
      switch (dir) {
        case MenuStickNav::Dir::kUp: stick_btn = SDL_GAMEPAD_BUTTON_DPAD_UP; break;
        case MenuStickNav::Dir::kDown: stick_btn = SDL_GAMEPAD_BUTTON_DPAD_DOWN; break;
        case MenuStickNav::Dir::kLeft: stick_btn = SDL_GAMEPAD_BUTTON_DPAD_LEFT; break;
        case MenuStickNav::Dir::kRight: stick_btn = SDL_GAMEPAD_BUTTON_DPAD_RIGHT; break;
        case MenuStickNav::Dir::kNone: break;
      }
      if (stick_btn != SDL_GAMEPAD_BUTTON_INVALID) {
        dispatch_synthetic_dpad(best_which, stick_btn);
      }
    }
    // Held D-pad auto-repeat (initial press was already handled by SDL_EVENT_GAMEPAD_BUTTON_DOWN).
    if (cur_dpad == SDL_GAMEPAD_BUTTON_INVALID) {
      dpad_held_btn = SDL_GAMEPAD_BUTTON_INVALID;
      dpad_next_repeat_s = 0.0;
      dpad_latched_until_release = false;
    } else if (!dpad_latched_until_release) {
      constexpr double kDpadInitialDelayS = 0.38;
      constexpr double kDpadRepeatIntervalS = 0.11;
      if (cur_dpad != dpad_held_btn) {
        dpad_held_btn = cur_dpad;
        dpad_next_repeat_s = now_s + kDpadInitialDelayS;
      } else if (now_s >= dpad_next_repeat_s) {
        dpad_next_repeat_s = now_s + kDpadRepeatIntervalS;
        dispatch_synthetic_dpad(dpad_which, cur_dpad);
      }
    }
  }
}

void DriveSession::sample_driving_input(drive::Input& in, double& rig_look) {
          const bool input_focused =
              slice12.window_focused_ && !window_minimized && !window_occluded && !app_lifecycle.backgrounded;
          if (!input_focused) {
            in = drive::Input{};
            rig_look = 0.0;
            camera_pull.look_target = 0.0;
            pad_was_driving_ = false;
            rig.set_look(0.0);
            return;
          }
          const bool* keys = SDL_GetKeyboardState(nullptr);
          constexpr double kLookPi = 3.14159265358979323846;
          // Assisted braking looks as far ahead as the driving line brakes (FEEL-14).
          constexpr double kAutoBrakeLookM = drive::DrivingLineOptions{}.brake_lookahead_m;
          drive::Input kb_in;
          kb_in.steer = (action_key_down(keys, live_controls.keys, drive::ControlAction::kSteerRight) ? 1.0 : 0.0) -
                        (action_key_down(keys, live_controls.keys, drive::ControlAction::kSteerLeft) ? 1.0 : 0.0);
          kb_in.throttle = action_key_down(keys, live_controls.keys, drive::ControlAction::kThrottle) ? 1.0 : 0.0;
          kb_in.brake = action_key_down(keys, live_controls.keys, drive::ControlAction::kBrake) ? 1.0 : 0.0;
          kb_in.handbrake = action_key_down(keys, live_controls.keys, drive::ControlAction::kHandbrake);
          kb_in.clutch = action_key_down(keys, live_controls.keys, drive::ControlAction::kClutch) ? 1.0 : 0.0;
          // Look around: keyboard LookBack / LookLeft / LookRight keys, plus the
          // gamepad right stick's LookBack / LookLeft / LookRight snaps (and the
          // stick click's LookStraightBack) in every camera (FEEL-26).
          const bool kb_look_back = action_key_down(keys, live_controls.keys, drive::ControlAction::kLookBack);
          const bool kb_look_left = action_key_down(keys, live_controls.keys, drive::ControlAction::kLookLeft);
          const bool kb_look_right = action_key_down(keys, live_controls.keys, drive::ControlAction::kLookRight);
          double kb_look = 0.0;
          if (kb_look_back) kb_look = kLookPi;
          else if (kb_look_left && !kb_look_right) kb_look = -0.5 * kLookPi;
          else if (kb_look_right && !kb_look_left) kb_look = 0.5 * kLookPi;
          camera_pull.look_target = kb_look_back ? kLookPi : -kb_look;
          rig_look = kb_look;
          const drive::ControllerLayout pad_layout = drive::apply_handbrake_clutch_swap(
              drive::default_controller_layout(live_controls.layout_id), live_controls.switch_handbrake_clutch);
          const auto& dz = live_controls.deadzones;
          const drive::PadControl gas_ctrl = pad_layout.control_for("Gas");
          const drive::PadControl brake_ctrl = pad_layout.control_for("Brake");
          const drive::PadControl hb_ctrl = pad_layout.control_for("Handbrake");
          const drive::PadControl clutch_ctrl = pad_layout.control_for("Clutch");
          drive::Input pad_in;
          bool pad_used = false;
          bool pad_was_wheel = false;
          for (SDL_Gamepad* pad : pads) {
            auto axis = [&](SDL_GamepadAxis a) { return SDL_GetGamepadAxis(pad, a) / 32767.0; };
            const char* pname = SDL_GetGamepadName(pad);
            const bool is_wheel_pad = carview::is_racing_wheel_device(
                SDL_GetGamepadVendor(pad), SDL_GetGamepadProduct(pad), pname ? pname : "");
            // A wheel takes WheelAdvancedOptions' dead zones, a pad
            // ControllerAdvancedOptions' (FEEL-18).
            static const drive::ControlDeadzones kWheelDz = drive::ControlDeadzones::wheel_defaults();
            const drive::ControlDeadzones& pdz = is_wheel_pad ? kWheelDz : dz;
            const double raw_steer = axis(SDL_GAMEPAD_AXIS_LEFTX);
            const double steer =
                is_wheel_pad
                    ? drive::shape_wheel_steering(
                          drive::apply_deadzone_signed(raw_steer, pdz.steering_inside, pdz.steering_outside),
                          slice12.wheel_shaping)
                    : drive::apply_deadzone_signed(raw_steer, pdz.steering_inside, pdz.steering_outside);
            const double raw_throttle =
                (g_x_prompt_consumed && gas_ctrl == drive::PadControl::kButtonX)
                    ? 0.0
                    : pad_control_value(pad, gas_ctrl, pdz.throttle_inside, pdz.throttle_outside);
            const double raw_brake =
                (g_x_prompt_consumed && brake_ctrl == drive::PadControl::kButtonX)
                    ? 0.0
                    : pad_control_value(pad, brake_ctrl, pdz.brake_inside, pdz.brake_outside);
            const double throttle = is_wheel_pad ? drive::shape_wheel_pedal(raw_throttle, slice12.wheel_shaping) : raw_throttle;
            const double brake = is_wheel_pad ? drive::shape_wheel_pedal(raw_brake, slice12.wheel_shaping) : raw_brake;
            const bool handbrake =
                !(g_x_prompt_consumed && hb_ctrl == drive::PadControl::kButtonX) &&
                pad_control_value(pad, hb_ctrl, pdz.handbrake_inside, pdz.handbrake_outside) > 0.5;
            const double clutch =
                (g_x_prompt_consumed && clutch_ctrl == drive::PadControl::kButtonX)
                    ? 0.0
                    : pad_control_value(pad, clutch_ctrl, pdz.clutch_inside, pdz.clutch_outside);
            // Right-stick camera look (SPEC-CAMERAS, look-around): the stick picks
            // one of the original's targets, back (pi) or left/right (pi/2), which
            // the look spring reaches; released, it springs forward again. The
            // chase cameras no longer orbit continuously (an engine invention).
            const double rx = axis(SDL_GAMEPAD_AXIS_RIGHTX), ry = axis(SDL_GAMEPAD_AXIS_RIGHTY);
            if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_RIGHT_STICK)) {
              rig_look = kLookPi;
              camera_pull.look_target = kLookPi;
            } else {
              const double snap = drive::right_stick_look_target(rx, ry);
              if (snap != 0.0) {
                rig_look = snap;
                camera_pull.look_target = snap > 0.75 * kLookPi ? kLookPi : -snap;
              }
            }
            if (steer != 0 || throttle > 0 || brake > 0 || handbrake || clutch > 0) {
              pad_in.steer = steer;
              pad_in.throttle = throttle;
              pad_in.brake = brake;
              pad_in.handbrake = handbrake;
              pad_in.clutch = clutch;
              pad_used = true;
              pad_was_wheel = is_wheel_pad;
              // The glyphs switch when the pad starts driving, not on every
              // frame it does: this runs behind the menus too, and a pad
              // held off zero kept taking their help bars back from a key.
              if (!pad_was_driving_) slice12.notify_gamepad_input(SDL_GetGamepadID(pad), pads);
              app.touch_controls.notify_gamepad_input(touch_clock_s());
              break;
            }
          }
          pad_was_driving_ = pad_used;
          if (!pad_used &&
              (kb_in.steer != 0 || kb_in.throttle > 0 || kb_in.brake > 0 || kb_in.handbrake || kb_in.clutch > 0)) {
            slice12.notify_keyboard_or_mouse_input();
          }
          const carview::RawJoystickDriveOutput raw_joy = slice12.sample_raw_joystick_input(dz);
          if (!pad_used && raw_joy.any_active) {
            const double snap = drive::right_stick_look_target(raw_joy.look_x, raw_joy.look_y);
            if (snap != 0.0) {
              rig_look = snap;
              camera_pull.look_target = snap > 0.75 * kLookPi ? kLookPi : -snap;
            }
            app.touch_controls.notify_gamepad_input(touch_clock_s());
          }
          const carview::RawJoystickDriveOutput wheel_joy = slice12.sample_wheel_input(vehicle.gear(), pads);
          if (wheel_joy.input.shift != 0) pending_shift = wheel_joy.input.shift;
          in = carview::merge_driving_inputs(kb_in, pad_in, pad_used, raw_joy.input, raw_joy.any_active,
                                             wheel_joy.input, wheel_joy.any_active);
          if (wheel_joy.any_active || (pad_used && pad_was_wheel)) {
            in.linear_steer = true;
            in.wheel_900 = wheel_joy.any_active ? wheel_joy.input.wheel_900 : slice12.wheel_900_linear;
          }
          const bool gyro_steered = slice12.apply_gyro_input(in);
          bool touch_analog_steered = false;
          bool touch_digital_steered = false;
          // Apply Android multi-touch controls & edge-triggered HUD actions.
          const double t_now = touch_clock_s();
          app.touch_controls.set_gamepad_connected(!pads.empty() || slice12.has_any_raw_controller());
          app.touch_controls.set_show_shift_paddles(live_controls.assists.shifting != 0);
          app.touch_controls.set_show_clutch(live_controls.assists.shifting == 2);
          {
            std::string act_lbl;
            if (!app.race) {
              if (app.campaign.ftc_sign_up_event() > 0) {
                act_lbl = "SIGN UP";
              } else if (!app.campaign.ftc_active() && !loading_screen.active() && !ftc_open_map_pending) {
                if (active_trigger.in_range) {
                  act_lbl = "ENTER";
                } else if (festival_mgr && festival_mgr->hud(vehicle.time()).prompt_visible) {
                  act_lbl = "RACE H2H";
                } else if (!app.colorado_world() && app.rally_catalog.loaded) {
                  const drive::Vec3 at = vehicle.position();
                  for (const auto& ch : app.rally_catalog.championships) {
                    if ((std::fabs(ch.trigger_x) > 1e-3 || std::fabs(ch.trigger_z) > 1e-3) &&
                        std::hypot(ch.trigger_x - at.x, ch.trigger_z - at.z) <= 65.0) {
                      act_lbl = "RALLY";
                      break;
                    }
                  }
                }
              }
            }
            app.touch_controls.set_activate_prompt(std::move(act_lbl));
          }
          app.touch_controls.update(t_now);
          {
            const bool touch_post_race =
                (app.race && results_page > 0) || race_quitting ||
                (race_screens.active() && race_screens.screen() >= race_flow::Screen::kFinishBanner) ||
                app.rally_results_open || app.rally_service_open || (app.race && app.race->player_finished());
            const carview::TouchActions ta = app.touch_controls.consume_actions();
            if (!touch_post_race && ta.pause) open_menu();
            if (!touch_post_race && ta.map) open_map();
            if (!touch_post_race && ta.activate) {
              const bool h2h_before = festival_mgr && festival_mgr->h2h_active();
              activate_world_trigger();
              if (!h2h_before && festival_mgr && festival_mgr->h2h_active()) {
                app.audio_host.trigger_ui(audio::UiCue::kH2hGo);
              }
            }
            if (!touch_post_race && ta.camera) {
              if (have_rig) rig.cycle();
              else app.front = !app.front;
            }
            if (ta.radio_next) radio_press(+1);
            if (!touch_post_race && ta.shift_up) pending_shift = +1;
            if (!touch_post_race && ta.shift_down) pending_shift = -1;
            if (!touch_post_race && ta.rewind) try_trigger_rewind();
            if (!touch_post_race && ta.reset) put_back();
            if (!touch_post_race && ta.photo && !picking) {
              const drive::Vec3 pat = vehicle.position();
              const drive::Vec3 pf = drive::rotate(vehicle.orientation(), {0, 0, 1});
              photo_mode.set_metric_units(app.metric_units);
              photo_mode.enter({pat.x, pat.y, pat.z}, std::atan2(pf.x, pf.z),
                               carview::PhotoLimits::from_settings(live_photo_through_walls, live_photo_wider_limits));
            }
            if (ta.mode_changed) {
              const auto sfile = settings_path();
              if (!sfile.empty()) {
                static constexpr const char* kSteerToks[3] = {"buttons", "stick", "tilt"};
                std::vector<std::string> toks = read_settings(sfile, nullptr);
                toks.push_back("--touch-steer");
                toks.push_back(kSteerToks[std::clamp(int(app.touch_controls.steer_mode()), 0, 2)]);
                write_settings(sfile, toks, nullptr);
              }
            }
            const carview::TouchDriveOutput to = app.touch_controls.output();
            if (to.active) {
              const bool phys_steering =
                  std::fabs(kb_in.steer) > 1e-3 || (pad_used && std::fabs(pad_in.steer) > 1e-3) ||
                  (raw_joy.any_active && std::fabs(raw_joy.input.steer) > 1e-3) ||
                  (wheel_joy.any_active && std::fabs(wheel_joy.input.steer) > 1e-3) || gyro_steered;
              const bool touch_is_tilt = (app.touch_controls.steer_mode() == carview::TouchSteerMode::kTilt);
              if (to.steer_active && !(touch_is_tilt && phys_steering)) {
                in.steer = to.steer;
                touch_analog_steered = !to.digital_steer;
                touch_digital_steered = to.digital_steer;
              }
              in.throttle = std::max(in.throttle, to.throttle);
              in.brake = std::max(in.brake, to.brake);
              in.handbrake = in.handbrake || to.handbrake;
              in.clutch = std::max(in.clutch, to.clutch);
              if (to.look_back) {
                rig_look = kLookPi;
                camera_pull.look_target = kLookPi;
              }
            }
          }
          const bool kb_driving_active =
              (kb_in.steer != 0.0 || kb_in.throttle > 0.0 || kb_in.brake > 0.0 || kb_in.handbrake || kb_in.clutch > 0.0);
          in.input_is_keyboard =
              !touch_analog_steered && !gyro_steered && !in.linear_steer &&
              (std::fabs(kb_in.steer) > 1e-3 || touch_digital_steered ||
               (!pad_used && !raw_joy.any_active && !wheel_joy.any_active &&
                (slice12.last_input_was_keyboard_ || kb_driving_active)));

          // Assisted Steering lane guidance (Steering == 0) & Auto-Brake (Braking == 0)
          // in both active races (racing line) and free roam (active GPS route or road spline).
          if (!app.cruise && !grid_menu_open && !(app.race && app.race->player_finished())) {
            const bool want_lane = (live_controls.assists.steering == 0);
            const bool want_auto_brake = (live_controls.assists.braking == 0);
            if (want_lane || want_auto_brake) {
              const drive::Vec3 car_pos = vehicle.position();
              const drive::Vec3 car_fwd = drive::rotate(vehicle.orientation(), {0, 0, 1});
              const double car_hdg = std::atan2(car_fwd.x, car_fwd.z);
              const double car_spd = vehicle.speed();
              const double look_d = std::clamp(std::fabs(car_spd) * 0.35, 4.0, 20.0);

              if (app.race) {
                const double car_prog = app.race->player_progress();
                if (want_lane) {
                  const drive::RacingLine& rline = app.race->racing_line();
                  if (rline.size() >= 2 && rline.length() > 1.0) {
                    double rx = 0.0, ry = 0.0, rz = 0.0, r_hdg = 0.0;
                    rline.pose(car_prog, 0.0, rx, ry, rz, r_hdg);
                    const double lat_off = (car_pos.x - rx) * std::cos(r_hdg) - (car_pos.z - rz) * std::sin(r_hdg);
                    double ax = 0.0, ay = 0.0, az = 0.0, ahead_hdg = r_hdg;
                    rline.pose(std::min(rline.length(), car_prog + look_d), 0.0, ax, ay, az, ahead_hdg);
                    const double hdg_err = std::remainder(ahead_hdg - car_hdg, 2.0 * kLookPi);
                    if (std::fabs(hdg_err) < 1.2 && std::fabs(lat_off) < 25.0) {
                      in.has_assist_lane = true;
                      in.assist_heading_error_rad = hdg_err;
                      in.assist_lateral_offset_m = lat_off;
                    }
                  }
                }
                double v_target = 0.0;
                if (want_auto_brake &&
                    drive::auto_brake_target(app.race->racing_line(), braking_table, car_prog, car_spd, v_target)) {
                  in.has_auto_brake_target = true;
                  in.auto_brake_target_speed = v_target;
                }
              } else {
                // Free-roam lane guidance & curvature lookahead auto-brake:
                // prefer active GPS route when on-route, otherwise nearest road spline.
                bool guided = false;
                if (app.gps_nav.active() && app.gps_nav.route().valid && app.gps_nav.route().points.size() >= 2 &&
                    app.gps_nav.route().s.size() == app.gps_nav.route().points.size() &&
                    app.gps_nav.guidance().off_route_m < 25.0) {
                  const auto& route = app.gps_nav.route();
                  auto sample_gps = [&](double sq, double& px, double& pz, double& tx, double& tz) {
                    sq = std::clamp(sq, 0.0, route.total_length);
                    auto it = std::upper_bound(route.s.begin(), route.s.end(), sq);
                    size_t idx = (it == route.s.begin()) ? 0 : size_t((it - route.s.begin()) - 1);
                    if (idx + 1 >= route.points.size()) idx = route.points.size() - 2;
                    const double s0 = route.s[idx], s1 = route.s[idx + 1];
                    const double frac = (s1 > s0 + 1e-6) ? std::clamp((sq - s0) / (s1 - s0), 0.0, 1.0) : 0.0;
                    const auto& p0 = route.points[idx];
                    const auto& p1 = route.points[idx + 1];
                    px = p0.x + (p1.x - p0.x) * frac;
                    pz = p0.z + (p1.z - p0.z) * frac;
                    const double dx = p1.x - p0.x, dz = p1.z - p0.z;
                    const double len = std::hypot(dx, dz);
                    if (len > 1e-6) {
                      tx = dx / len;
                      tz = dz / len;
                    } else {
                      tx = 0.0;
                      tz = 1.0;
                    }
                  };
                  const double s_cur = app.gps_nav.guidance().route_progress_m;
                  double rx = 0.0, rz = 0.0, tx0 = 0.0, tz0 = 1.0;
                  sample_gps(s_cur, rx, rz, tx0, tz0);
                  double ax = 0.0, az = 0.0, tx1 = tx0, tz1 = tz0;
                  sample_gps(s_cur + look_d, ax, az, tx1, tz1);
                  const double lat_off = (car_pos.x - rx) * tz0 - (car_pos.z - rz) * tx0;
                  const double hdg_err = std::remainder(std::atan2(tx1, tz1) - car_hdg, 2.0 * kLookPi);
                  if (want_lane && std::fabs(hdg_err) < 1.2 && std::fabs(lat_off) < 25.0) {
                    in.has_assist_lane = true;
                    in.assist_heading_error_rad = hdg_err;
                    in.assist_lateral_offset_m = lat_off;
                  }
                  if (want_auto_brake && car_spd > 3.0) {
                    // The route ahead as a path from the car (FEEL-14).
                    std::vector<float> px{float(rx)}, pz{float(rz)};
                    for (double da = 4.0; da <= kAutoBrakeLookM && s_cur + da <= route.total_length; da += 4.0) {
                      double qx = 0.0, qz = 0.0, qtx = 0.0, qtz = 1.0;
                      sample_gps(s_cur + da, qx, qz, qtx, qtz);
                      px.push_back(float(qx));
                      pz.push_back(float(qz));
                    }
                    double v_target = 0.0;
                    if (drive::auto_brake_target_on_path(px, pz, braking_table, car_spd, v_target)) {
                      in.has_auto_brake_target = true;
                      in.auto_brake_target_speed = v_target;
                    }
                  }
                  guided = true;
                }
                if (!guided) {
                  const traffic::Roads* roads =
                      app.gps_solver.ready() ? &app.gps_solver.roads()
                                             : (!festival_roads.roads().empty() ? &festival_roads : nullptr);
                  if (roads) {
                    const traffic::RoadHit rhit = roads->nearest(car_pos.x, car_pos.z, false, 20.0);
                    if (rhit.road >= 0 && size_t(rhit.road) < roads->roads().size() && rhit.distance < 18.0) {
                      const traffic::Road& rd = roads->roads()[size_t(rhit.road)];
                      std::array<double, 2> dir0{0.0, 1.0};
                      const traffic::P3 p0 = roads->point_at(rhit.road, rhit.s, nullptr, &dir0);
                      const double align = car_fwd.x * dir0[0] + car_fwd.z * dir0[1];
                      if (std::fabs(align) > 0.34 && rd.length > 2.0) {
                        const double travel_sign = align >= 0.0 ? 1.0 : -1.0;
                        const double tx0 = dir0[0] * travel_sign, tz0 = dir0[1] * travel_sign;
                        if (want_lane) {
                          const double lat_off = (car_pos.x - p0.x) * tz0 - (car_pos.z - p0.z) * tx0;
                          std::array<double, 2> dir1 = dir0;
                          roads->point_at(rhit.road, std::clamp(rhit.s + travel_sign * look_d, 0.0, rd.length), nullptr,
                                          &dir1);
                          const double ahead_hdg = std::atan2(dir1[0] * travel_sign, dir1[1] * travel_sign);
                          const double hdg_err = std::remainder(ahead_hdg - car_hdg, 2.0 * kLookPi);
                          if (std::fabs(hdg_err) < 1.2 && std::fabs(lat_off) < 25.0) {
                            in.has_assist_lane = true;
                            in.assist_heading_error_rad = hdg_err;
                            in.assist_lateral_offset_m = lat_off;
                          }
                        }
                        if (want_auto_brake && car_spd > 3.0) {
                          // The road ahead as a path from the car (FEEL-14).
                          std::vector<float> px{float(p0.x)}, pz{float(p0.z)};
                          for (double da = 4.0; da <= kAutoBrakeLookM; da += 4.0) {
                            const double sd = rhit.s + travel_sign * da;
                            if (sd < 0.0 || sd > rd.length) break;
                            const traffic::P3 q = roads->point_at(rhit.road, sd, nullptr, nullptr);
                            px.push_back(float(q.x));
                            pz.push_back(float(q.z));
                          }
                          double v_target = 0.0;
                          if (drive::auto_brake_target_on_path(px, pz, braking_table, car_spd, v_target)) {
                            in.has_auto_brake_target = true;
                            in.auto_brake_target_speed = v_target;
                          }
                        }
                      }
                    }
                  }
                }
              }
            }
          }
          rig.set_look(rig_look);
}

}  // namespace carview
