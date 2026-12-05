#include "drive_session.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

#include "movie_skip.h"
#include "settings.h"
#include "ui4_chrome.h"

namespace carview {

namespace {

// Shared inverse of HudLayout ((fb_xy - hl.origin) / hl.scale) for ultrawide/scaled HUD hit-testing.
carview::TouchPixelPoint screen_to_ui_from_layout(float mx, float my, int win_w, int win_h, int fb_w, int fb_h,
                                                  const carview::modern::GraphicsSettings& gfx,
                                                  const carview::TouchHudViewport& cached_vp) {
  if (cached_vp.phys_w > 1.0f && cached_vp.phys_h > 1.0f) {
    return carview::window_to_ui_point(mx, my, win_w > 0 ? win_w : int(cached_vp.phys_w),
                                       win_h > 0 ? win_h : int(cached_vp.phys_h), cached_vp);
  }
  const float pw = float(std::max(1, fb_w > 0 ? fb_w : win_w));
  const float ph = float(std::max(1, fb_h > 0 ? fb_h : win_h));
  const carview::modern::HudLayout hl =
      carview::modern::hud_layout(pw, ph, gfx.hud_lock_16_9, gfx.hud_scale, gfx.safe_zone);
  const carview::TouchHudViewport vp{pw, ph, hl.origin_x, hl.origin_y, hl.scale, hl.virtual_w, hl.virtual_h};
  return carview::window_to_ui_point(mx, my, win_w > 0 ? win_w : int(pw), win_h > 0 ? win_h : int(ph), vp);
}

}  // namespace

bool DriveSession::ui_mouse_hit(float mx, float my, ui::HitZone& out) {
              int win_w = 0, win_h = 0, fb_w = 0, fb_h = 0;
              if (app.window) {
                SDL_GetWindowSize(app.window, &win_w, &win_h);
                SDL_GetWindowSizeInPixels(app.window, &fb_w, &fb_h);
              }
              const auto pt =
                  screen_to_ui_from_layout(mx, my, win_w, win_h, fb_w, fb_h, host.active_graphics, last_hud_vp);
              return carview::ui::hit_test_zones(last_ui_hits, pt.x, pt.y, out);
}

bool DriveSession::handle_campaign_and_title_event(const SDL_Event& e) {
            if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
              if (e.key.key == SDLK_F3) {
                host.perf_overlay_open = !host.perf_overlay_open;
                host.renderer.set_gpu_timing(host.perf_overlay_open || host.inspector_open || app.playtest_recorder.active());
                return true;
              }
              if (e.key.key == SDLK_F8 && (e.key.mod & SDL_KMOD_CTRL) != 0) {
                host.inspector_open = !host.inspector_open;
                host.renderer.set_inspector_preview(host.inspector_open, host.inspector_view);
                host.renderer.set_gpu_timing(host.perf_overlay_open || host.inspector_open || app.playtest_recorder.active());
                if (!host.inspector_open) host.has_inspector_preview = false;
                return true;
              }
              if (host.inspector_open) {
                int next_v = -1;
                if (e.key.key == SDLK_LEFTBRACKET)
                  next_v = (int(host.inspector_view) + int(carview::InspectorView::kCount) - 1) %
                           int(carview::InspectorView::kCount);
                else if (e.key.key == SDLK_RIGHTBRACKET)
                  next_v = (int(host.inspector_view) + 1) % int(carview::InspectorView::kCount);
                else if (e.key.key >= SDLK_1 && e.key.key <= SDLK_6)
                  next_v = int(e.key.key - SDLK_1);
                if (next_v >= 0) {
                  host.inspector_view = static_cast<carview::InspectorView>(next_v);
                  host.renderer.set_inspector_preview(true, host.inspector_view);
                  return true;
                }
              }
            }
            if (app.skip_vo_with_a && !app.show_title && !menu.open && !settings_page.is_open() && !map_open &&
                !app.fmv_player.active() && !app.campaign.barn_discovery_active() &&
                app.audio_host.telemetry().vo_playing) {
              const bool pad_a =
                  e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && e.gbutton.button == SDL_GAMEPAD_BUTTON_SOUTH;
              if (pad_a) {
                app.audio_host.skip_vo();
                if (!app.campaign.is_blocking_gameplay() && app.campaign.flow().dialogs().active())
                  app.campaign.flow().dialogs().skip_current();
              }
            }
            if (app.campaign.is_blocking_gameplay() && !app.show_title) {
              const bool active_cutscene = app.campaign.cutscenes().active() || app.campaign.barn_discovery_active();
              // Movies and in-engine cutscenes skip on confirm-press (bubble + press again, or Tab,
              // or 0.75 s hold); non-cutscene campaign cinematics keep hold-to-skip.
              const bool require_hold_skip =
                  !app.fmv_player.active() && !active_cutscene && app.campaign.flow().is_cinematic_active() &&
                  !app.campaign.flow().reward_tally().active && !app.headless;
              if (require_hold_skip) {
                return (e.type != SDL_EVENT_GAMEPAD_ADDED && e.type != SDL_EVENT_GAMEPAD_REMOVED &&
                        e.type != SDL_EVENT_JOYSTICK_ADDED && e.type != SDL_EVENT_JOYSTICK_REMOVED);
              }
              const bool adv_key = e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat &&
                                   (e.key.key == SDLK_RETURN || e.key.key == SDLK_KP_ENTER || e.key.key == SDLK_SPACE ||
                                    e.key.key == SDLK_ESCAPE || e.key.key == SDLK_TAB);
              const bool adv_pad = e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN &&
                                   (e.gbutton.button == SDL_GAMEPAD_BUTTON_SOUTH ||
                                    e.gbutton.button == SDL_GAMEPAD_BUTTON_START ||
                                    ((app.fmv_player.active() || active_cutscene) &&
                                     e.gbutton.button == SDL_GAMEPAD_BUTTON_EAST));
              // The tally's help bar shows X for SET GPS: the pad's X does it too.
              const bool gps_key = (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat && e.key.key == SDLK_G) ||
                                   (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN &&
                                    e.gbutton.button == SDL_GAMEPAD_BUTTON_WEST);
              bool mouse_gps = false;
              bool mouse_adv = false;
              if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                if (e.button.button == SDL_BUTTON_LEFT) {
                  carview::ui::HitZone hz{};
                  if (ui_mouse_hit(e.button.x, e.button.y, hz) && hz.group == carview::ui4::kHitButton &&
                      hz.index == 1 && app.campaign.flow().reward_tally().active &&
                      app.campaign.flow().reward_tally().has_next_gps) {
                    mouse_gps = true;
                  } else {
                    mouse_adv = true;
                  }
                } else if (e.button.button == SDL_BUTTON_RIGHT) {
                  mouse_adv = true;
                }
              }
              if ((gps_key || mouse_gps) && app.campaign.flow().reward_tally().active &&
                  app.campaign.flow().reward_tally().has_next_gps && app.gps_solver.ready()) {
                const auto& rt = app.campaign.flow().reward_tally();
                const drive::Vec3 at = vehicle.position();
                fire_satnav_event(app.gps_nav.set_destination(rt.next_gps_xz[0], rt.next_gps_xz[1],
                                                          traffic::GpsDestKind::kFestival, rt.next_gps_label, at.x, at.z));
                notice = "GPS SET TO " + rt.next_gps_label;
                notice_until = vehicle.time() + 3.0;
                app.audio_host.trigger_ui(audio::UiCue::kAccept);
              } else if ((app.fmv_player.active() || active_cutscene) && (adv_key || adv_pad || mouse_adv)) {
                // Story movies and in-engine cutscenes (confirmskip): first press shows the
                // SKIP bubble with the Start glyph; pressing Start / A / Enter / Space / tap
                // while the bubble is visible (or Tab at any time) skips cleanly.
                const double now_s = double(SDL_GetTicksNS()) * 1e-9;
                const bool confirm_key =
                    e.type == SDL_EVENT_KEY_DOWN &&
                    (e.key.key == SDLK_ESCAPE || e.key.key == SDLK_RETURN || e.key.key == SDLK_KP_ENTER ||
                     e.key.key == SDLK_SPACE);
                const bool confirm_pad =
                    e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN &&
                    (e.gbutton.button == SDL_GAMEPAD_BUTTON_START ||
                     (active_cutscene && e.gbutton.button == SDL_GAMEPAD_BUTTON_SOUTH));
                const bool confirm = confirm_key || confirm_pad || (mouse_adv && now_s < fmv_skip_prompt_until);
                const bool dev_skip = e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_TAB;
                if (dev_skip || (confirm && now_s < fmv_skip_prompt_until)) {
                  fmv_skip_prompt_until = -1.0;
                  queued_campaign_actions.push_back(app.campaign.advance_or_skip(app.fmv_player, &app.audio_host));
                } else {
                  fmv_skip_prompt_until = now_s + kFmvSkipPromptSeconds;
                }
              } else if (adv_key || adv_pad || mouse_adv) {
                queued_campaign_actions.push_back(app.campaign.advance_or_skip(app.fmv_player, &app.audio_host));
              }
              return (e.type != SDL_EVENT_GAMEPAD_ADDED && e.type != SDL_EVENT_GAMEPAD_REMOVED && e.type != SDL_EVENT_JOYSTICK_ADDED && e.type != SDL_EVENT_JOYSTICK_REMOVED);
            }
            if (app.campaign.flow().is_onboarding() && e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat &&
                e.key.key == SDLK_TAB) {
              queued_campaign_actions.push_back(app.campaign.advance_or_skip(app.fmv_player, &app.audio_host));
              return true;
            }
            if (app.fmv_player.active()) {
              // The boot splashes and the attract movie skip on a press
              // (movie_skip_event); the press goes no further, so the one
              // that ends the last splash does not also press START.
              // The end of a movie as the render loop ends one that runs out.
              // Forza_Tone before a new career did not skip on A in the
              // original (a press every 5 s through it; Q272).
              const bool career_tone = app.campaign_new_career_pending && app.career_tone_done;
              const bool touch_tap = (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && e.button.button == SDL_BUTTON_LEFT &&
                                      !menu_touch_fingers_.empty());
              if (!career_tone && (carview::movie_skip_event(e) || touch_tap)) {
                app.fmv_player.skip();
                app.audio_host.set_fmv_audio(nullptr, nullptr);
                host.renderer.reset_auto_exposure();
                // A press in a boot splash skips the rest of them too: the
                // original goes from T10_MS_Combined straight to Press Start
                // (Dolby_Corona_Intro never opens; recomp capture, first30a).
                if (app.story_intro.stage() == carview::StoryStage::kBootSplash)
                  apply_story_action(app.story_intro.skip_stage());
                if (title_attract_playing) {
                  title_attract_playing = false;
                  title_idle_s = 0.0;
                  if (!app.no_title) app.show_title = true;
                  app.title.reset();
                }
              }
              return (e.type != SDL_EVENT_GAMEPAD_ADDED && e.type != SDL_EVENT_GAMEPAD_REMOVED &&
                      e.type != SDL_EVENT_JOYSTICK_ADDED && e.type != SDL_EVENT_JOYSTICK_REMOVED);
            }
            if (app.story_intro.stage() == carview::StoryStage::kBootSplash &&
                ((app.story_intro.disclaimer_active() &&
                  (carview::movie_skip_event(e) ||
                   (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && e.button.button == SDL_BUTTON_LEFT &&
                    !menu_touch_fingers_.empty()))) ||
                 (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat && e.key.key == SDLK_TAB))) {
              const auto sa = app.story_intro.skip_stage();
              if (sa.play_fmv) {
                const auto mp = carview::FmvPlayer::resolve_movie(app.game_root_of(), sa.fmv_id);
                if (!mp.empty() && app.fmv_player.open(mp, app.language)) {
                  app.audio_host.set_fmv_audio(
                      [](void* ctx, float* out, int fr) { return static_cast<carview::FmvPlayer*>(ctx)->read_audio(out, fr); },
                      &app.fmv_player);
                }
              }
              if (sa.enter_title_screen && !app.no_title) app.show_title = true;
              return true;
            }
            // 1. Title Screen input (when settings isn't open on top of it).
            if (app.show_title && !settings_page.is_open()) {
              if (e.type == SDL_EVENT_KEY_DOWN || e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN ||
                  e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                title_idle_s = 0.0;
              }
              // The front end's model (title_menu.h) takes each input and names
              // the sound and the action; the app carries the action out.
              auto continue_career = [&]() {
                app.show_title = false;
                if (app.title_video.active()) app.title_video.close();
                app.title_video_tried = false;
                loading_min_until = 0.0;
                if (!app.title_saved_resume_pending) return;
                app.title_saved_resume_pending = false;
                if (host.streamer) {
                  std::string rerr;
                  bool changed = false;
                  const bool ok = host.streamer->update(app.saved_resume_spawn[0], app.saved_resume_spawn[2],
                                                        &changed, &rerr);
                  if (ok && changed && host.streamer->prepared()) {
                    host.ground = &host.streamer->ground();
                    host.follower.set_ground(&host.streamer->ground());
                    host.set_staged_world();
                    world::Spawn rsp;
                    const char* rhow = nullptr;
                    const bool chosen =
                        world::choose_spawn(*host.streamer, app.saved_resume_spawn, nullptr, nullptr, rsp, &rhow);
                    if (chosen) {
                      vehicle.place({rsp.position[0], rsp.position[1] + 0.03, rsp.position[2]}, rsp.heading);
                    }
                    const drive::Vec3 vp = vehicle.position();
                    const drive::Vec3 vf = drive::rotate(vehicle.orientation(), {0, 0, 1});
                    const drive::Ground& fiz_g =
                        host.streamer->uses_collision()
                            ? static_cast<const drive::Ground&>(host.streamer->mesh_ground())
                            : host.streamer->ground();
                    drive::Hit gh{}, wh{};
                    const bool has_valid_ground =
                        chosen && fiz_g.raycast({vp.x, vp.y + 1.5, vp.z}, {0, -1, 0}, 4.5, gh) &&
                        gh.normal.y >= 0.85 && !gh.tyre.is_hand_of_god &&
                        gh.surface != world::kSurfaceInvisible && gh.surface != world::kSurfaceCameraCollision;
                    const bool obstructed =
                        host.streamer->ground().raycast({vp.x, vp.y + 0.8, vp.z}, {0, 1, 0}, 3.5, wh) ||
                        host.streamer->ground().raycast({vp.x, vp.y + 0.7, vp.z}, vf, 2.5, wh);
                    if (!has_valid_ground || obstructed) {
                      bool recovered = world::recover(*host.streamer, vehicle);
                      if (recovered && host.streamer->uses_collision()) {
                        const drive::Vec3 rvp = vehicle.position();
                        drive::Hit rgh{};
                        recovered = fiz_g.raycast({rvp.x, rvp.y + 1.5, rvp.z}, {0, -1, 0}, 4.5, rgh) &&
                                    rgh.normal.y >= 0.85 && !rgh.tyre.is_hand_of_god &&
                                    rgh.surface != world::kSurfaceInvisible &&
                                    rgh.surface != world::kSurfaceCameraCollision;
                      }
                      if (!recovered) {
                        // Saved coordinate (e.g. from Rally) had no valid Colorado .fiz ground:
                        // fall back cleanly to the measured Colorado spawn.
                        const bool prev_async = host.streamer_async;
                        host.streamer->set_async(false);
                        std::string ferr;
                        bool fchanged = false;
                        if (host.streamer->update(world::kSpawnX, world::kSpawnZ, &fchanged, &ferr) && fchanged &&
                            host.streamer->prepared()) {
                          host.ground = &host.streamer->ground();
                          host.follower.set_ground(&host.streamer->ground());
                          host.set_staged_world();
                        }
                        host.streamer->set_async(prev_async);
                        world::Spawn fsp{};
                        if (world::choose_spawn(*host.streamer, nullptr, nullptr, nullptr, fsp)) {
                          vehicle.place({fsp.position[0], fsp.position[1] + 0.03, fsp.position[2]}, fsp.heading);
                        } else {
                          vehicle.place({world::kSpawnX, world::kSpawnY + 0.03, world::kSpawnZ},
                                        world::spawn_heading());
                        }
                      }
                    }
                    drawn_before = vehicle.pose();
                  } else if (ok) {
                    // Async gather is running off-thread: show loading_screen only until ready (no synthetic delay).
                    loading_screen.load_definitions(app.game_root_of(), "freeroam", app.state_root);
                    loading_screen.start({});
                    pending_title_resume_gather = true;
                  }
                } else {
                  vehicle.place({app.saved_resume_spawn[0], app.saved_resume_spawn[1], app.saved_resume_spawn[2]},
                                app.saved_resume_spawn[3]);
                  drawn_before = vehicle.pose();
                }
              };
              auto run_title = [&](carview::TitleMenu::Step st) {
                using A = carview::TitleMenu::Action;
                using C = carview::TitleMenu::Cue;
                switch (st.cue) {
                  case C::kNone: break;
                  case C::kMove: app.audio_host.trigger_ui(audio::UiCue::kMove); break;
                  case C::kAccept: app.audio_host.trigger_ui(audio::UiCue::kAccept); break;
                  case C::kBack: app.audio_host.trigger_ui(audio::UiCue::kCancel); break;
                  case C::kDeny: app.audio_host.trigger_ui(audio::UiCue::kError); break;
                }
                switch (st.action) {
                  case A::kNone: break;
                  case A::kContinueCareer: continue_career(); break;
                  case A::kStartCareer:
                  case A::kNewCareer:
                    if (app.title_video.active()) app.title_video.close();
                    app.title_video_tried = false;
                    app.title_saved_resume_pending = false;
                    start_new_career();
                    break;
                  case A::kFreeRoam:
                    app.show_title = false;
                    app.title_saved_resume_pending = false;
                    if (app.title_video.active()) app.title_video.close();
                    app.title_video_tried = false;
                    break;
                  case A::kSettings:
                    open_settings(-1);
                    break;
                  case A::kQuit: running = false; break;
                  case A::kSaveVideo: {
                    app.display_brightness = app.title.brightness;
                    app.subtitles_enabled = app.title.subtitles;
                    app.fmv_player.set_subtitles_enabled(app.subtitles_enabled);
                    host.renderer.set_display_brightness_offset(
                        carview::Renderer::brightness_offset_for(app.display_brightness));
                    app.saved.video_seen = true;
                    app.saved.brightness = app.display_brightness;
                    app.saved.has_subtitles = true;
                    app.saved.subtitles = app.subtitles_enabled;
                    if (!app.no_save && !app.save_path.empty()) {
                      const bool had_save = app.have_saved;
                      drive::DriveSave s = app.saved;
                      if (!had_save) {
                        // Persist video_seen & display preferences without marking a
                        // playable Corrado career save before start_new_career() runs.
                        s.career_started = false;
                        s.owned_garage = false;
                        s.credits = 0;
                        s.intro_completed = false;
                      }
                      if (s.car.empty()) s.car = app.car.empty() ? std::string("VW_CorradoVR6_95") : app.car;
                      s.video_seen = true;
                      s.brightness = app.display_brightness;
                      s.has_subtitles = true;
                      s.subtitles = app.subtitles_enabled;
                      flush_async_saves();
                      std::string err;
                      if (!drive::write_save(app.save_path, s, &err)) {
                        std::fprintf(stderr, "carview: %s\n", err.c_str());
                      } else if (had_save) {
                        app.saved = s;
                      }
                    }
                    break;
                  }
                }
              };
              carview::TitleMenu& tm = app.title;
              tm.has_save = app.played_career();
              if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
                const SDL_Keycode k = e.key.key;
                if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) run_title(tm.confirm());
                else if (k == SDLK_ESCAPE || k == SDLK_BACKSPACE) run_title(tm.back());
                else if (k == SDLK_UP || k == SDLK_W) run_title(tm.move(-1));
                else if (k == SDLK_DOWN || k == SDLK_S) run_title(tm.move(1));
                else if (k == SDLK_LEFT) { run_title(tm.adjust(-1)); tm.set_video_hold(-1); }
                else if (k == SDLK_RIGHT) { run_title(tm.adjust(1)); tm.set_video_hold(1); }
                else if (k == SDLK_Y) run_title(tm.reset_video());
              }
              if (e.type == SDL_EVENT_KEY_UP) {
                const SDL_Keycode k = e.key.key;
                if ((k == SDLK_LEFT && tm.video_hold_dir < 0) || (k == SDLK_RIGHT && tm.video_hold_dir > 0))
                  tm.set_video_hold(0);
              }
              if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
                const auto b = e.gbutton.button;
                if (b == SDL_GAMEPAD_BUTTON_SOUTH || b == SDL_GAMEPAD_BUTTON_START) run_title(tm.confirm());
                else if (b == SDL_GAMEPAD_BUTTON_EAST) run_title(tm.back());
                else if (b == SDL_GAMEPAD_BUTTON_DPAD_UP) run_title(tm.move(-1));
                else if (b == SDL_GAMEPAD_BUTTON_DPAD_DOWN) run_title(tm.move(1));
                else if (b == SDL_GAMEPAD_BUTTON_DPAD_LEFT) { run_title(tm.adjust(-1)); tm.set_video_hold(-1); }
                else if (b == SDL_GAMEPAD_BUTTON_DPAD_RIGHT) { run_title(tm.adjust(1)); tm.set_video_hold(1); }
                else if (b == SDL_GAMEPAD_BUTTON_NORTH) run_title(tm.reset_video());
              }
              if (e.type == SDL_EVENT_GAMEPAD_BUTTON_UP) {
                const auto b = e.gbutton.button;
                if ((b == SDL_GAMEPAD_BUTTON_DPAD_LEFT && tm.video_hold_dir < 0) ||
                    (b == SDL_GAMEPAD_BUTTON_DPAD_RIGHT && tm.video_hold_dir > 0))
                  tm.set_video_hold(0);
              }
              // Raw SDL_Joystick fallback navigation on title screen (for unmapped USB/BT pads).
              if (e.type == SDL_EVENT_JOYSTICK_BUTTON_DOWN && !SDL_IsGamepad(e.jbutton.which)) {
                const Uint8 b = e.jbutton.button;
                if (b == 0 || b == 7 || b == 9 || b == 11) run_title(tm.confirm());
                else if (b == 1) run_title(tm.back());
              }
              if (e.type == SDL_EVENT_JOYSTICK_HAT_MOTION && !SDL_IsGamepad(e.jhat.which)) {
                if (e.jhat.value == SDL_HAT_UP) run_title(tm.move(-1));
                else if (e.jhat.value == SDL_HAT_DOWN) run_title(tm.move(1));
              }
              if (e.type == SDL_EVENT_MOUSE_MOTION) {
                carview::ui::HitZone hz{};
                if (ui_mouse_hit(e.motion.x, e.motion.y, hz) && hz.group == carview::ui::kHitRow)
                  run_title(tm.hover(hz.index));
              }
              if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                if (e.button.button == SDL_BUTTON_RIGHT) {
                  run_title(tm.back());
                } else if (e.button.button == SDL_BUTTON_LEFT) {
                  carview::ui::HitZone hz{};
                  const bool hit = ui_mouse_hit(e.button.x, e.button.y, hz);
                  if (tm.popup == carview::TitleMenu::Popup::kConfirmNewCareer) {
                    // YES / NO: only their pills (a stray click must not
                    // start a new career over the save).
                    if (hit && hz.group == carview::ui4::kHitButton) {
                      if (hz.index == 0) run_title(tm.confirm());
                      else if (hz.index == 1) run_title(tm.back());
                    }
                  } else if (tm.phase == carview::TitleMenu::Phase::kVideo) {
                    // VIDEO: tapping a row selects it and adjusts brightness/subtitles by side tapped.
                    if (hit && hz.group == carview::ui::kHitRow) {
                      const auto ui_pt = window_to_ui_coords(e.button.x, e.button.y);
                      const int dir = (ui_pt.x < 0.5f * (hz.x0 + hz.x1)) ? -1 : +1;
                      tm.video_row = hz.index;
                      run_title(tm.adjust(dir));
                    } else if (hit && hz.group == carview::ui4::kHitButton && hz.index == 0) run_title(tm.confirm());
                    else if (hit && hz.group == carview::ui4::kHitButton && hz.index == 1) run_title(tm.reset_video());
                  } else if (!tm.menu_visible() || tm.popup != carview::TitleMenu::Popup::kNone) {
                    // Press Start and the one-button popups: a click
                    // anywhere is A.
                    run_title(tm.confirm());
                  } else if (hit && hz.group == carview::ui::kHitRow) {
                    tm.hover(hz.index);
                    if (tm.selected == hz.index) run_title(tm.confirm());
                  } else if (hit && hz.group == carview::ui4::kHitButton) {
                    // The help bar's pills: A SELECT, B BACK.
                    if (hz.index == 0) run_title(tm.confirm());
                    else if (hz.index == 1) run_title(tm.back());
                  }
                }
              }
              if (e.type == SDL_EVENT_MOUSE_WHEEL && tm.menu_visible()) {
                if (e.wheel.y > 0) run_title(tm.move(-1));
                else if (e.wheel.y < 0) run_title(tm.move(1));
              }
              return true;
            }
            // 2. Wristband Collection Ceremony overlay.
            if (ceremony.active) {
              if ((e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat &&
                   (e.key.key == SDLK_RETURN || e.key.key == SDLK_KP_ENTER || e.key.key == SDLK_SPACE ||
                    e.key.key == SDLK_ESCAPE)) ||
                  (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN &&
                   (e.gbutton.button == SDL_GAMEPAD_BUTTON_SOUTH || e.gbutton.button == SDL_GAMEPAD_BUTTON_EAST)) ||
                  (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && e.button.button == SDL_BUTTON_LEFT)) {
                ceremony.active = false;
                // Refresh Events page if it was open underneath.
                if (events_page.is_open()) open_events_browser(events_page.hub_filter());
              }
              return (e.type != SDL_EVENT_GAMEPAD_ADDED && e.type != SDL_EVENT_GAMEPAD_REMOVED && e.type != SDL_EVENT_JOYSTICK_ADDED && e.type != SDL_EVENT_JOYSTICK_REMOVED);
            }
            // 3. Pre-Race Grid Menu (race-grid.png).
  return false;
}

bool DriveSession::handle_grid_and_map_event(const SDL_Event& e) {
            // A head-to-head's win banner: A/Tap/Back continues to the cash.
            if (!app.race && !menu.open && h2h_screens.screen() == race_flow::Screen::kFinishBanner) {
              const bool a = (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat &&
                              (e.key.key == SDLK_RETURN || e.key.key == SDLK_KP_ENTER || e.key.key == SDLK_SPACE ||
                               e.key.key == SDLK_ESCAPE)) ||
                             (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN &&
                              (e.gbutton.button == SDL_GAMEPAD_BUTTON_SOUTH || e.gbutton.button == SDL_GAMEPAD_BUTTON_EAST)) ||
                             (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
                              (e.button.button == SDL_BUTTON_LEFT || e.button.button == SDL_BUTTON_RIGHT));
              if (a) {
                app.audio_host.trigger_ui(audio::UiCue::kAccept);
                h2h_screens.next();
                return true;
              }
            }
            // The original's pre-race menu (H_GENERIC_TITLE): START RACE /
            // DIFFICULTY / OPTIONS / QUIT RACE, its help bar SELECT alone.
            if (app.race && grid_menu_open && !menu.open && !settings_page.is_open() && !hub_menu.open()) {
              using S = race_flow::Screen;
              constexpr int kRows = int(std::size(carview::kGridRows));
              const bool on_menu = race_screens.screen() == S::kGridMenu && race_screens.ready();
              auto move = [&](int by) {
                if (!on_menu) return;
                grid_menu_selected = carview::wrap_row(grid_menu_selected, by, kRows);
                app.audio_host.trigger_ui(audio::UiCue::kMove);
              };
              auto accept = [&]() {
                // A over the title card brings the menu in.
                if (race_screens.screen() == S::kTitleCard) {
                  race_screens.next();
                  return;
                }
                if (race_screens.screen() == S::kRivalIntro) {
                  race_screens.next();
                  return;
                }
                if (!on_menu) return;
                grid_menu_accept();
              };
              if (e.type == SDL_EVENT_KEY_DOWN) {
                const SDL_Keycode k = e.key.key;
                if (k == SDLK_UP || k == SDLK_W) move(-1);
                else if (k == SDLK_DOWN || k == SDLK_S) move(+1);
                else if (!e.key.repeat && (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE)) accept();
              }
              if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
                const auto b = e.gbutton.button;
                if (b == SDL_GAMEPAD_BUTTON_DPAD_UP) move(-1);
                else if (b == SDL_GAMEPAD_BUTTON_DPAD_DOWN) move(+1);
                else if (b == SDL_GAMEPAD_BUTTON_SOUTH) accept();
              }
              if (on_menu && e.type == SDL_EVENT_MOUSE_MOTION) {
                carview::ui::HitZone hz{};
                if (ui_mouse_hit(e.motion.x, e.motion.y, hz) && hz.group == carview::ui::kHitRow && hz.index >= 0 &&
                    hz.index < kRows && grid_menu_selected != hz.index) {
                  grid_menu_selected = hz.index;
                  app.audio_host.trigger_ui(audio::UiCue::kMove);
                }
              }
              if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && e.button.button == SDL_BUTTON_LEFT) {
                carview::ui::HitZone hz{};
                if (!on_menu) {
                  accept();
                } else if (ui_mouse_hit(e.button.x, e.button.y, hz) && hz.group == carview::ui::kHitRow &&
                           hz.index >= 0 && hz.index < kRows) {
                  grid_menu_selected = hz.index;
                  accept();
                } else if (ui_mouse_hit(e.button.x, e.button.y, hz) && hz.group == carview::ui4::kHitButton) {
                  accept();
                }
              }
              if (e.type == SDL_EVENT_MOUSE_WHEEL) {
                if (e.wheel.y > 0) move(-1);
                else if (e.wheel.y < 0) move(+1);
              }
              return (e.type != SDL_EVENT_GAMEPAD_ADDED && e.type != SDL_EVENT_GAMEPAD_REMOVED && e.type != SDL_EVENT_JOYSTICK_ADDED && e.type != SDL_EVENT_JOYSTICK_REMOVED);
            }
            // 4. Interactive Pause Map (1:1 retail FH1 controls: A/Enter/Click sets GPS
            //    keeping the map open, X/F Fast Travels or clears GPS, Y/Tab centers on car,
            //    LB/RB or Q/E cycles filters, LT/RT/wheel zooms, B/Esc/M/Back closes).
            if (map_open) {
              bool close = false;
              // A rumour reveal's camera move takes no input until its
              // set_cursor trigger.
              if (map_reveal_locked &&
                  (e.type == SDL_EVENT_KEY_DOWN || e.type == SDL_EVENT_KEY_UP || e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN ||
                   e.type == SDL_EVENT_GAMEPAD_BUTTON_UP || e.type == SDL_EVENT_MOUSE_BUTTON_DOWN ||
                   e.type == SDL_EVENT_MOUSE_BUTTON_UP || e.type == SDL_EVENT_MOUSE_MOTION || e.type == SDL_EVENT_MOUSE_WHEEL))
                return true;
              // After A on the heats the map shows PLEASE WAIT and closes by
              // itself; it takes no input meanwhile (first30e r7: B 4 s
              // after A did nothing visible).
              if (map_heats_close_left >= 0.0 &&
                  (e.type == SDL_EVENT_KEY_DOWN || e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN ||
                   e.type == SDL_EVENT_MOUSE_BUTTON_DOWN || e.type == SDL_EVENT_MOUSE_WHEEL))
                return true;
              // The career's locked map (CLockMapScreenForFirstTimeCareer):
              // B, X and Y do nothing; A elsewhere sets and clears a route
              // with the map left open (the original's workshop map,
              // f01281/f01290_first30a_orig.png); A on the Horizon Heats
              // routes there and lets go of the lock (on a route to a career event,
              // Q275). The help bar then gives way
              // to PLEASE WAIT and the map closes by itself (first30e r7
              // n0-h00045; interim delay kMapHeatsCloseSeconds).
              auto try_ftc_locked_map_accept = [&]() -> bool {
                if (!(app.campaign.ftc_active() && app.campaign.ftc().map_locked() && !map_filter_open && !map_details))
                  return false;
                const FtcMapTarget target = ftc_map_target();
                const std::array<double, 3> hp = target.pos;
                const bool have_hp = target.have_pos;
                bool heats = false;
                if (map_selected_marker >= 0 && size_t(map_selected_marker) < cached_map_markers.size()) {
                  const MapMarker& m = cached_map_markers[size_t(map_selected_marker)];
                  heats = (m.kind == MapMarker::kEvent || m.kind == MapMarker::kFestivalSite) &&
                          ((target.event_id > 0 && m.id == std::to_string(target.event_id)) ||
                           (have_hp && std::hypot(m.x - hp[0], m.z - hp[2]) < 60.0));
                }
                if (!heats && have_hp) heats = std::hypot(map_px - hp[0], map_pz - hp[2]) < 80.0;
                if (heats && have_hp && app.gps_solver.ready()) {
                  const drive::Vec3 at = vehicle.position();
                  fire_satnav_event(app.gps_nav.set_destination(hp[0], hp[2], target.gps_kind, target.gps_label,
                                                                at.x, at.z));
                  app.audio_host.trigger_ui(audio::UiCue::kAccept);
                  app.campaign.ftc_release_map_lock();
                  map_heats_close_left = kMapHeatsCloseSeconds;
                  map_dirty = true;
                  return true;
                } else if (heats) {
                  map_route_to_selected();
                  app.campaign.ftc_release_map_lock();
                  map_heats_close_left = kMapHeatsCloseSeconds;
                  map_dirty = true;
                  return true;
                }
                return false;
              };
              if (app.campaign.ftc_active() && app.campaign.ftc().map_locked() && !map_filter_open && !map_details) {
                const bool key = e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat;
                const bool pad = e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN;
                const bool a = (key && (e.key.key == SDLK_RETURN || e.key.key == SDLK_KP_ENTER || e.key.key == SDLK_SPACE)) ||
                               (pad && e.gbutton.button == SDL_GAMEPAD_BUTTON_SOUTH);
                const bool other = (key && (e.key.key == SDLK_ESCAPE || e.key.key == SDLK_M || e.key.key == SDLK_BACKSPACE ||
                                            e.key.key == SDLK_Y || e.key.key == SDLK_TAB)) ||
                                   (pad && (e.gbutton.button == SDL_GAMEPAD_BUTTON_EAST ||
                                            e.gbutton.button == SDL_GAMEPAD_BUTTON_BACK ||
                                            e.gbutton.button == SDL_GAMEPAD_BUTTON_START ||
                                            e.gbutton.button == SDL_GAMEPAD_BUTTON_NORTH));
                if (a && try_ftc_locked_map_accept()) return true;
                if (other) return true;
              }
              // The scene-driven map's filter popup, dialogs, LB and X first.
              if (map_screen_event(e)) return true;
              auto zoom_by = [&](double f) {
                map_cam.nudge_target_zoom(f);
                map_dirty = true;
              };
              auto pan_by = [&](double dx, double dz) {
                map_cam.pan_direct(dx, dz);
                map_cx = map_cam.cx();
                map_cz = map_cam.cz();
                map_dirty = true;
                update_map_selection();
              };
              auto map_center_on_car = [&]() {
                const drive::Vec3 at = vehicle.position();
                pan_by(at.x - map_cx, at.z - map_cz);
                app.audio_host.trigger_ui(audio::UiCue::kMove);
              };
              auto resolve_gps_target = [&](double& tx, double& tz, std::string& label, traffic::GpsDestKind& dk) {
                tx = map_px;
                tz = map_pz;
                label = "CUSTOM WAYPOINT";
                dk = traffic::GpsDestKind::kGeneric;
                if (map_selected_marker >= 0 && size_t(map_selected_marker) < cached_map_markers.size()) {
                  const auto& m = cached_map_markers[size_t(map_selected_marker)];
                  tx = m.x;
                  tz = m.z;
                  label = m.title;
                  if (m.kind == MapMarker::kEvent) {
                    dk = m.icon_tag == "exhibition" ? traffic::GpsDestKind::kShowcase
                                                    : traffic::GpsDestKind::kFestivalRace;
                  } else if (m.kind == MapMarker::kStreetHub) {
                    dk = traffic::GpsDestKind::kStreetRace;
                  } else if (m.kind == MapMarker::kOutpost) {
                    dk = traffic::GpsDestKind::kOutpost;
                  } else if (m.kind == MapMarker::kFestivalSite) {
                    const auto sk = race::FestivalSite::Kind(m.site_or_hub);
                    if (sk == race::FestivalSite::kRaceCentral) dk = traffic::GpsDestKind::kRaceCentral;
                    else if (sk == race::FestivalSite::kAutoshow) dk = traffic::GpsDestKind::kAutoshow;
                    else if (sk == race::FestivalSite::kWorkshop) dk = traffic::GpsDestKind::kWorkshop;
                    else if (sk == race::FestivalSite::kPaintShop) dk = traffic::GpsDestKind::kPaintShop;
                  }
                  return;
                }
                const bool show_barns = map_filter.shows(MapCategory::kBarnFind);
                const bool show_signs = map_filter.shows(MapCategory::kDiscountSign);
                if ((show_barns || show_signs) && app.progress_loaded) {
                  const bool reveal = app.reveal || app.treasure_map_setting ||
                                      slice12.trainer.effective_reveal_collectibles();
                  double best_cd = 280.0 / std::max(0.5, map_zoom);
                  if (show_barns) {
                    for (size_t bi = 0; bi < app.collectibles.barns.size(); ++bi) {
                      const auto& b = app.collectibles.barns[bi];
                      const int st = bi < app.progress.barns.size() ? app.progress.barns[bi].status : freeroam::kBarnNotSpawned;
                      if (!freeroam::barn_discovered(st) && st != freeroam::kBarnRumour && !reveal) continue;
                      const double d = std::hypot(b.at.x - map_cx, b.at.z - map_cz);
                      if (d < best_cd) {
                        best_cd = d;
                        tx = b.at.x;
                        tz = b.at.z;
                        label = b.name.empty() ? "BARN FIND" : b.name;
                      }
                    }
                  }
                  if (show_signs) {
                    for (const auto& sign : app.collectibles.signs) {
                      const bool found = app.progress.signs_found.count(sign.id) > 0;
                      if (!found && !reveal) continue;
                      const double d = std::hypot(sign.at.x - map_cx, sign.at.z - map_cz);
                      if (d < best_cd) {
                        best_cd = d;
                        tx = sign.at.x;
                        tz = sign.at.z;
                        label = "DISCOUNT SIGN";
                      }
                    }
                  }
                }
              };
              auto map_set_gps = [&]() {
                if (app.race != nullptr) {
                  notice = "GPS UNAVAILABLE DURING RACE";
                  notice_until = vehicle.time() + 2.5;
                  app.audio_host.trigger_ui(audio::UiCue::kError);
                  return;
                }
                if (!app.gps_solver.ready()) return;
                const drive::Vec3 at = vehicle.position();
                double tx = map_cx, tz = map_cz;
                std::string label;
                traffic::GpsDestKind dk = traffic::GpsDestKind::kGeneric;
                resolve_gps_target(tx, tz, label, dk);
                // Toggle off if pressing A/Enter/Click again on the active GPS destination;
                // ALWAYS keep the World Map open so the player can inspect the GPS route!
                if (app.gps_nav.active()) {
                  app.gps_nav.clear();
                  app.audio_host.trigger_satnav(audio::SatNavCue::kDestReset);
                  app.audio_host.trigger_ui(audio::UiCue::kCancel);
                } else {
                  const auto gev = app.gps_nav.set_destination(tx, tz, dk, label, at.x, at.z);
                  fire_satnav_event(gev);
                  app.audio_host.trigger_ui(audio::UiCue::kAccept);
                }
                map_dirty = true;
                update_map_selection();
              };
              const bool ftc_map_locked = app.campaign.ftc_active() && app.campaign.ftc().map_locked();
              auto map_fast_travel_or_secondary = [&]() {
                const drive::Vec3 at = vehicle.position();
                const bool ft_anywhere = slice12.trainer.effective_fast_travel_anywhere();
                double target_x = map_cx, target_z = map_cz;
                std::string target_lbl;
                traffic::GpsDestKind target_dk = traffic::GpsDestKind::kGeneric;
                resolve_gps_target(target_x, target_z, target_lbl, target_dk);
                const bool hovering_gps_dest =
                    app.gps_nav.active() &&
                    std::hypot(target_x - app.gps_nav.route().dest_x, target_z - app.gps_nav.route().dest_z) < 120.0;

                if (map_selected_marker >= 0 && size_t(map_selected_marker) < cached_map_markers.size()) {
                  const MapMarker m = cached_map_markers[size_t(map_selected_marker)];
                  const double player_dist = std::hypot(m.x - at.x, m.z - at.z);
                  if (m.kind == MapMarker::kOutpost && app.have_outposts) {
                    if (const auto* op = app.outposts.find_outpost(m.id)) {
                      if (player_dist <= std::max(180.0, op->discovery_radius)) {
                        close_map();
                        open_outpost_hub(op->id);
                        return;
                      }
                      if (app.outpost_progress.is_outpost_discovered(op->id) || ft_anywhere) {
                        if (app.race != nullptr) {
                          notice = "QUIT RACE TO FAST TRAVEL";
                          notice_until = vehicle.time() + 3.0;
                          app.audio_host.trigger_ui(audio::UiCue::kError);
                          return;
                        }
                        // The map's fee: less for each of the outpost's missions done.
                        const int64_t ft_fee = outpost_travel_fee(op->id);
                        if (ft_fee > 0 && app.career.credits < ft_fee) {
                          notice = "NEED " + carview::thousands(ft_fee) + " CR TO FAST TRAVEL";
                          notice_until = vehicle.time() + 3.5;
                          app.audio_host.trigger_ui(audio::UiCue::kError);
                          return;
                        }
                        if (ft_fee > 0) {
                          app.career.credits -= ft_fee;
                          save_now("fast travel");
                        }
                        map_travel_to(op->spawn.x, op->spawn.z, std::atan2(op->spawn.z_axis[0], op->spawn.z_axis[2]),
                                      op->spawn.y);
                        return;
                      }
                      if (app.gps_nav.active() && !hovering_gps_dest) {
                        app.gps_nav.clear();
                        app.audio_host.trigger_satnav(audio::SatNavCue::kDestReset);
                        map_dirty = true;
                        update_map_selection();
                        return;
                      }
                      notice = "DRIVE TO OUTPOST TO UNLOCK FAST TRAVEL";
                      notice_until = vehicle.time() + 3.5;
                      app.audio_host.trigger_ui(audio::UiCue::kError);
                      return;
                    }
                  } else if (m.kind == MapMarker::kFestivalSite) {
                    if (player_dist <= 180.0) {
                      close_map();
                      const auto kind = race::FestivalSite::Kind(m.site_or_hub);
                      if (kind == race::FestivalSite::kRaceCentral) {
                        if (!collect_next_wristband()) open_events_browser(0);
                      } else if (kind == race::FestivalSite::kAutoshow) open_shop_or_autoshow(true);
                      else if (kind == race::FestivalSite::kWorkshop) open_hub_menu(carview::HubMenu::kWorkshop);
                      else if (kind == race::FestivalSite::kPaintShop) open_hub_menu(carview::HubMenu::kPaintBooth);
                      return;
                    }
                    if (app.race != nullptr) {
                      notice = "QUIT RACE TO FAST TRAVEL";
                      notice_until = vehicle.time() + 3.0;
                      app.audio_host.trigger_ui(audio::UiCue::kError);
                      return;
                    }
                    double tx = m.x, tz = m.z, th = 0.0;
                    double ty = std::numeric_limits<double>::quiet_NaN();
                    if (app.have_career_catalog) {
                      if (const auto* site = app.career_catalog.find_site(race::FestivalSite::Kind(m.site_or_hub))) {
                        tx = site->pos[0];
                        ty = site->pos[1];
                        tz = site->pos[2];
                      }
                    }
                    snap_fast_travel_target(tx, tz, th, ty, 500.0);
                    map_travel_to(tx, tz, th, ty);
                    return;
                  } else if (m.kind == MapMarker::kEvent && player_dist <= 180.0) {
                    close_map();
                    if (const auto* ev = app.career_catalog.find_event(m.id)) try_enter_event(*ev);
                    return;
                  } else if (m.kind == MapMarker::kStreetHub && player_dist <= 180.0) {
                    close_map();
                    open_events_browser(m.site_or_hub);
                    return;
                  } else if (m.kind == MapMarker::kPrStunt && player_dist <= 180.0 && app.have_outposts) {
                    if (const auto* st = app.outposts.find_stunt(m.id)) {
                      if (app.race == nullptr) {
                        close_map();
                        start_pr_stunt(*st);
                      }
                    }
                    return;
                  }
                }

                if (ft_anywhere) {
                  if (app.race != nullptr) {
                    notice = "QUIT RACE TO FAST TRAVEL";
                    notice_until = vehicle.time() + 3.0;
                    app.audio_host.trigger_ui(audio::UiCue::kError);
                    return;
                  }
                  double tx = target_x, tz = target_z, th = 0.0;
                  double ty = std::numeric_limits<double>::quiet_NaN();
                  const double max_d = (map_selected_marker >= 0) ? 500.0 : 120.0;
                  if (!snap_fast_travel_target(tx, tz, th, ty, max_d)) {
                    notice = "MOVE CURSOR NEAR A ROAD TO FAST TRAVEL";
                    notice_until = vehicle.time() + 3.0;
                    app.audio_host.trigger_ui(audio::UiCue::kError);
                    return;
                  }
                  map_travel_to(tx, tz, th, ty);
                  return;
                }

                if (app.gps_nav.active() && !hovering_gps_dest) {
                  app.gps_nav.clear();
                  app.audio_host.trigger_satnav(audio::SatNavCue::kDestReset);
                  app.audio_host.trigger_ui(audio::UiCue::kCancel);
                  map_dirty = true;
                  update_map_selection();
                  return;
                }

                map_center_on_car();
              };

              if (e.type == SDL_EVENT_KEY_DOWN) {
                const SDL_Keycode k = e.key.key;
                if (!e.key.repeat && (k == SDLK_M || k == SDLK_ESCAPE) && !ftc_map_locked) {
                  app.audio_host.trigger_ui(audio::UiCue::kCancel);
                  close = true;
                }
                if (!e.key.repeat && (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE || k == SDLK_G)) {
                  if (!try_ftc_locked_map_accept()) map_set_gps();
                }
                if (!e.key.repeat && k == SDLK_F && !ftc_map_locked) map_fast_travel_or_secondary();
                if (!e.key.repeat && k == SDLK_TAB && !ftc_map_locked) map_center_on_car();
                if (!e.key.repeat && k == SDLK_C && app.gps_nav.active() && !ftc_map_locked) {
                  app.gps_nav.clear();
                  app.audio_host.trigger_satnav(audio::SatNavCue::kDestReset);
                  app.audio_host.trigger_ui(audio::UiCue::kCancel);
                  map_dirty = true;
                  update_map_selection();
                }
                if (k == SDLK_EQUALS || k == SDLK_PLUS || k == SDLK_KP_PLUS) zoom_by(1.35);
                if (k == SDLK_MINUS || k == SDLK_KP_MINUS) zoom_by(1 / 1.35);
                if (!e.key.repeat && (k == SDLK_Q || k == SDLK_E) && !ftc_map_locked) {
                  map_filter_open = true;
                  map_dirty = true;
                  update_map_selection();
                  app.audio_host.trigger_ui(audio::UiCue::kMove);
                }
                // WASD / arrow panning is polled continuously each frame via MapCameraController (no discrete jumps!).
              }
              if (e.type == SDL_EVENT_MOUSE_WHEEL) {
                if (e.wheel.y > 0) zoom_by(1.22);
                else if (e.wheel.y < 0) zoom_by(1.0 / 1.22);
              }
              auto screen_click_to_map = [&](float mx, float my) {
                int win_w = 0, win_h = 0;
                if (app.window) SDL_GetWindowSize(app.window, &win_w, &win_h);
                if (win_w > 64 && win_h > 64 && map_w > 64 && map_h > 64) {
                  const double sx = double(mx) * (double(map_w) / double(win_w));
                  const double sy = double(my) * (double(map_h) / double(win_h));
                  const double mpp = app.map_view.map_scale(map_w, map_h, map_zoom);
                  const double dx = (sx - 0.5 * double(map_w)) * mpp;
                  const double dz = -(sy - 0.5 * double(map_h)) * mpp;
                  pan_by(dx, dz);
                  map_cursor_world();
                  if (!try_ftc_locked_map_accept()) map_set_gps();
                }
              };
              if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && e.button.button == SDL_BUTTON_LEFT) {
                // R3-UI-12: guard map click / drag against UI filter tabs, legend toggle, and bottom bar hits.
                carview::ui::HitZone hz{};
                if (ui_mouse_hit(e.button.x, e.button.y, hz)) {
                  map_dragging = false;
                  map_drag_moved = false;
                  if (hz.group == carview::ui::kHitTab && hz.index >= 0 && hz.index < kMapFilterRows &&
                      !ftc_map_locked) {
                    map_filter.toggle(MapFilterRow(hz.index));
                    map_dirty = true;
                    update_map_selection();
                    app.audio_host.trigger_ui(audio::UiCue::kMove);
                  } else if (hz.group == carview::ui4::kHitButton) {
                    if (hz.index == 100) {
                      map_overlay.show_legend = !map_overlay.show_legend;
                      app.audio_host.trigger_ui(audio::UiCue::kMove);
                    } else if ((map_screen_hud.active || !map_screen_hud.prompts.empty()) && hz.index >= 0 &&
                               size_t(hz.index) < map_screen_hud.prompts.size()) {
                      // Scene-driven H_MAP help bar: match exact prompt token (A, B, X, LB, RS).
                      const std::string& pkey = map_screen_hud.prompts[size_t(hz.index)].first;
                      if (pkey == "A") {
                        if (!try_ftc_locked_map_accept()) map_set_gps();
                      } else if (pkey == "B") {
                        if (!ftc_map_locked) {
                          app.audio_host.trigger_ui(audio::UiCue::kCancel);
                          close = true;
                        }
                      } else if (pkey == "X") {
                        if (ftc_map_locked) {
                          if (map_open_details()) map_dirty = true;
                        } else if (map_screen_hud.active) {
                          if (map_selected_marker >= 0 && size_t(map_selected_marker) < cached_map_markers.size() &&
                              map_marker_is_here(cached_map_markers[size_t(map_selected_marker)])) {
                            close_map();
                            const bool h2h_before = festival_mgr && festival_mgr->h2h_active();
                            activate_world_trigger();
                            if (!h2h_before && festival_mgr && festival_mgr->h2h_active()) {
                              app.audio_host.trigger_ui(audio::UiCue::kH2hGo);
                            }
                          } else {
                            map_fast_travel_request();
                            if (map_dialog != MapDialog::kNone) {
                              map_dirty = true;
                            } else if (map_open_details()) {
                              map_dirty = true;
                            } else if (map_selected_marker >= 0 &&
                                       size_t(map_selected_marker) < cached_map_markers.size()) {
                              const MapMarker& m = cached_map_markers[size_t(map_selected_marker)];
                              if ((m.kind == MapMarker::kEvent || m.kind == MapMarker::kStreetHub) && !app.race) {
                                const int hub = m.kind == MapMarker::kStreetHub ? m.site_or_hub : 0;
                                close_map();
                                open_events_browser(hub);
                              }
                            }
                          }
                        } else {
                          map_fast_travel_or_secondary();
                        }
                      } else if (pkey == "LB") {
                        if (!ftc_map_locked) {
                          map_filter_open = true;
                          map_filter_row = map_filter_first = 0;
                          map_dirty = true;
                          update_map_selection();
                          app.audio_host.trigger_ui(audio::UiCue::kMove);
                        }
                      } else if (pkey == "RS") {
                        zoom_by(1.25);
                      }
                    } else if (hz.index == 0) {
                      if (!try_ftc_locked_map_accept()) map_set_gps();
                    } else if (hz.index == 1) {
                      if (!ftc_map_locked) map_fast_travel_or_secondary();
                    } else if (hz.index == 2) {
                      if (!ftc_map_locked) {
                        map_filter_open = true;
                        map_dirty = true;
                        update_map_selection();
                        app.audio_host.trigger_ui(audio::UiCue::kMove);
                      }
                    } else if (hz.index == 3) {
                      zoom_by(1.25);
                    } else if (hz.index == 4) {
                      if (!ftc_map_locked) {
                        app.audio_host.trigger_ui(audio::UiCue::kCancel);
                        close = true;
                      }
                    }
                  }
                } else {
                  map_dragging = true;
                  map_drag_moved = false;
                  map_drag_start_x = e.button.x;
                  map_drag_start_y = e.button.y;
                }
              }
              if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && e.button.button == SDL_BUTTON_RIGHT) {
                if (!ftc_map_locked) {
                  app.audio_host.trigger_ui(audio::UiCue::kCancel);
                  close = true;
                }
              }
              if (e.type == SDL_EVENT_MOUSE_BUTTON_UP && e.button.button == SDL_BUTTON_LEFT) {
                const bool was_click = map_dragging && !map_drag_moved;
                map_dragging = false;
                map_drag_moved = false;
                carview::ui::HitZone up_hz{};
                if (was_click && !ui_mouse_hit(e.button.x, e.button.y, up_hz)) {
                  screen_click_to_map(e.button.x, e.button.y);
                }
              }
              if (e.type == SDL_EVENT_MOUSE_MOTION && map_dragging && map_w > 64 && map_h > 64) {
                if (!map_drag_moved &&
                    std::hypot(double(e.motion.x - map_drag_start_x), double(e.motion.y - map_drag_start_y)) > 6.0) {
                  map_drag_moved = true;
                }
                int win_w = map_w, win_h = map_h;
                if (app.window) SDL_GetWindowSize(app.window, &win_w, &win_h);
                const double dpi_x = (win_w > 64) ? (double(map_w) / double(win_w)) : 1.0;
                const double dpi_y = (win_h > 64) ? (double(map_h) / double(win_h)) : 1.0;
                const double mpp = app.map_view.map_scale(map_w, map_h, map_zoom);
                pan_by(-double(e.motion.xrel) * dpi_x * mpp, double(e.motion.yrel) * dpi_y * mpp);
              }
              if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
                const auto b = e.gbutton.button;
                if ((b == SDL_GAMEPAD_BUTTON_START || b == SDL_GAMEPAD_BUTTON_EAST || b == SDL_GAMEPAD_BUTTON_BACK) &&
                    !ftc_map_locked) {
                  app.audio_host.trigger_ui(audio::UiCue::kCancel);
                  close = true;
                }
                if (b == SDL_GAMEPAD_BUTTON_SOUTH) {
                  if (!try_ftc_locked_map_accept()) map_set_gps();
                }
                if (b == SDL_GAMEPAD_BUTTON_WEST && !ftc_map_locked) map_fast_travel_or_secondary();
                if (b == SDL_GAMEPAD_BUTTON_NORTH && !ftc_map_locked) map_center_on_car();
                if ((b == SDL_GAMEPAD_BUTTON_LEFT_SHOULDER || b == SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER) &&
                    !ftc_map_locked) {
                  map_filter_open = true;
                  map_dirty = true;
                  update_map_selection();
                  app.audio_host.trigger_ui(audio::UiCue::kMove);
                }
                // D-pad panning is polled continuously each frame via MapCameraController (no discrete jumps!).
              }
              if (close) {
                map_dragging = false;
                close_map();
              }
              return (e.type != SDL_EVENT_GAMEPAD_ADDED && e.type != SDL_EVENT_GAMEPAD_REMOVED && e.type != SDL_EVENT_JOYSTICK_ADDED && e.type != SDL_EVENT_JOYSTICK_REMOVED);
            }
            // 5. Race Central / Events / Street Hub browser.
  return false;
}

bool DriveSession::handle_events_and_outpost_event(const SDL_Event& e) {
            // The event summary (H_EVENT_SUMMARY) and its car select.
            if (event_summary_open()) {
              if (e.type == SDL_EVENT_KEY_DOWN) {
                const SDL_Keycode k = e.key.key;
                if (!e.key.repeat && (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE)) event_summary_accept();
                else if (!e.key.repeat && (k == SDLK_ESCAPE || k == SDLK_BACKSPACE)) event_summary_back();
                else if (!e.key.repeat && (k == SDLK_Y || k == SDLK_TAB)) event_summary_restrictions();
                else if (k == SDLK_UP || k == SDLK_W || k == SDLK_LEFT || k == SDLK_A) event_summary_move(-1);
                else if (k == SDLK_DOWN || k == SDLK_S || k == SDLK_RIGHT || k == SDLK_D) event_summary_move(+1);
              }
              if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
                const auto b = e.gbutton.button;
                if (b == SDL_GAMEPAD_BUTTON_SOUTH) event_summary_accept();
                else if (b == SDL_GAMEPAD_BUTTON_EAST) event_summary_back();
                else if (b == SDL_GAMEPAD_BUTTON_NORTH) event_summary_restrictions();
                else if (b == SDL_GAMEPAD_BUTTON_DPAD_UP || b == SDL_GAMEPAD_BUTTON_DPAD_LEFT) event_summary_move(-1);
                else if (b == SDL_GAMEPAD_BUTTON_DPAD_DOWN || b == SDL_GAMEPAD_BUTTON_DPAD_RIGHT) event_summary_move(+1);
              }
              if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                if (e.button.button == SDL_BUTTON_LEFT) {
                  carview::ui::HitZone hz{};
                  const bool hit = ui_mouse_hit(e.button.x, e.button.y, hz);
                  if (hit && hz.group == carview::ui4::kHitButton) {
                    if (hz.index == 0) event_summary_accept();
                    else if (hz.index == 1) event_summary_back();
                    else if (hz.index == 2) event_summary_restrictions();
                  } else if (entry_screens.screen() == race_flow::Screen::kCarSelect && hit &&
                             hz.group == carview::ui::kHitRow) {
                    const int total_tiles = int(event_cars.size()) + 1;
                    if (hz.index >= 0 && hz.index < total_tiles) {
                      if (event_car_selected == hz.index) {
                        event_summary_accept();
                      } else {
                        event_car_selected = hz.index;
                        app.audio_host.trigger_ui(audio::UiCue::kMove);
                      }
                    }
                  } else if (entry_screens.screen() != race_flow::Screen::kCarSelect) {
                    event_summary_accept();
                  }
                } else if (e.button.button == SDL_BUTTON_RIGHT) {
                  event_summary_back();
                }
              }
              if (e.type == SDL_EVENT_MOUSE_WHEEL && entry_screens.screen() == race_flow::Screen::kCarSelect) {
                if (e.wheel.y > 0) event_summary_move(-1);
                else if (e.wheel.y < 0) event_summary_move(+1);
              }
              return (e.type != SDL_EVENT_GAMEPAD_ADDED && e.type != SDL_EVENT_GAMEPAD_REMOVED &&
                      e.type != SDL_EVENT_JOYSTICK_ADDED && e.type != SDL_EVENT_JOYSTICK_REMOVED);
            }
            if (events_page.is_open()) {
              auto close_events = [&]() {
                events_page.close();
                if (!hub_menu.open() && hub_menu_from_pause) {
                  menu.open = true;
                  menu.screen = garage_pause_screen;
                  menu.selected = garage_pause_selected;
                  menu.shown_selected = -1;
                  hub_menu_from_pause = false;
                }
                app.audio_host.trigger_ui(audio::UiCue::kCancel);
              };
              auto confirm_event = [&]() {
                const auto* sel = events_page.selected_entry();
                if (!sel) return;
                if (sel->is_collect_wristband) {
                  collect_next_wristband();
                  return;
                }
                if (!sel->unlocked) {
                  notice = sel->reason;
                  notice_until = vehicle.time() + 3.5;
                  return;
                }
                if (sel->event) open_event_summary(*sel->event);
              };
              if (e.type == SDL_EVENT_KEY_DOWN) {
                const SDL_Keycode k = e.key.key;
                if (k == SDLK_ESCAPE && !e.key.repeat) {
                  close_events();
                } else if (k == SDLK_UP || k == SDLK_W) {
                  events_page.move(-1);
                  app.audio_host.trigger_ui(audio::UiCue::kMove);
                } else if (k == SDLK_DOWN || k == SDLK_S) {
                  events_page.move(1);
                  app.audio_host.trigger_ui(audio::UiCue::kMove);
                } else if (k == SDLK_LEFT || k == SDLK_A || k == SDLK_Q) {
                  events_page.switch_tab(-1);
                  app.audio_host.trigger_ui(audio::UiCue::kMove);
                } else if (k == SDLK_RIGHT || k == SDLK_D || k == SDLK_E) {
                  events_page.switch_tab(1);
                  app.audio_host.trigger_ui(audio::UiCue::kMove);
                } else if ((k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) && !e.key.repeat) {
                  app.audio_host.trigger_ui(audio::UiCue::kAccept);
                  confirm_event();
                }
              }
              if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
                const auto b = e.gbutton.button;
                if (b == SDL_GAMEPAD_BUTTON_START || b == SDL_GAMEPAD_BUTTON_EAST) {
                  close_events();
                } else if (b == SDL_GAMEPAD_BUTTON_DPAD_UP) {
                  events_page.move(-1);
                  app.audio_host.trigger_ui(audio::UiCue::kMove);
                } else if (b == SDL_GAMEPAD_BUTTON_DPAD_DOWN) {
                  events_page.move(1);
                  app.audio_host.trigger_ui(audio::UiCue::kMove);
                } else if (b == SDL_GAMEPAD_BUTTON_DPAD_LEFT || b == SDL_GAMEPAD_BUTTON_LEFT_SHOULDER) {
                  events_page.switch_tab(-1);
                  app.audio_host.trigger_ui(audio::UiCue::kMove);
                } else if (b == SDL_GAMEPAD_BUTTON_DPAD_RIGHT || b == SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER) {
                  events_page.switch_tab(1);
                  app.audio_host.trigger_ui(audio::UiCue::kMove);
                } else if (b == SDL_GAMEPAD_BUTTON_SOUTH) {
                  app.audio_host.trigger_ui(audio::UiCue::kAccept);
                  confirm_event();
                }
              }
              if (e.type == SDL_EVENT_MOUSE_MOTION) {
                carview::ui::HitZone hz{};
                if (ui_mouse_hit(e.motion.x, e.motion.y, hz) && hz.group == carview::ui::kHitRow && hz.index >= 0 &&
                    size_t(hz.index) != events_page.selected_index()) {
                  events_page.select_index(size_t(hz.index));
                  app.audio_host.trigger_ui(audio::UiCue::kMove);
                }
              }
              if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                if (e.button.button == SDL_BUTTON_RIGHT) {
                  close_events();
                } else if (e.button.button == SDL_BUTTON_LEFT) {
                  carview::ui::HitZone hz{};
                  if (ui_mouse_hit(e.button.x, e.button.y, hz)) {
                    if (hz.group == carview::ui::kHitTab) {
                      events_page.set_tab(hz.index);
                      app.audio_host.trigger_ui(audio::UiCue::kMove);
                    } else if (hz.group == carview::ui::kHitRow && hz.index >= 0) {
                      events_page.select_index(size_t(hz.index));
                      app.audio_host.trigger_ui(audio::UiCue::kAccept);
                      confirm_event();
                    } else if (hz.group == carview::ui4::kHitButton) {
                      if (hz.index == 0) {
                        app.audio_host.trigger_ui(audio::UiCue::kAccept);
                        confirm_event();
                      } else if (hz.index == 1) {
                        events_page.switch_tab(1);
                        app.audio_host.trigger_ui(audio::UiCue::kMove);
                      } else if (hz.index == 2) {
                        close_events();
                      }
                    }
                  }
                }
              }
              if (e.type == SDL_EVENT_MOUSE_WHEEL) {
                if (e.wheel.y > 0) events_page.move(-1);
                else if (e.wheel.y < 0) events_page.move(1);
                app.audio_host.trigger_ui(audio::UiCue::kMove);
              }
              return (e.type != SDL_EVENT_GAMEPAD_ADDED && e.type != SDL_EVENT_GAMEPAD_REMOVED && e.type != SDL_EVENT_JOYSTICK_ADDED && e.type != SDL_EVENT_JOYSTICK_REMOVED);
            }
            // 5b. Regional Horizon Outpost Hub menu.
            if (outpost_hub_open) {
              const size_t n = outpost_hub_items.size();
              auto confirm_outpost_item = [&]() {
                if (!n || outpost_hub_pick >= n) return;
                const auto item = outpost_hub_items[outpost_hub_pick];
                outpost_hub_open = false;
                switch (item.kind) {
                  case OutpostHubItem::kPrStunt:
                    if (const auto* st = app.outposts.find_stunt(item.ref_id)) start_pr_stunt(*st);
                    break;
                  case OutpostHubItem::kGarage:
                    open_garage_browser(false);
                    garage_from = GarageFrom::kOutpostHub;  // B comes back here
                    break;
                  case OutpostHubItem::kNearbyEvents:
                    open_events_browser(0);
                    break;
                  case OutpostHubItem::kFastTravelFestival:
                  case OutpostHubItem::kFastTravelOutpost:
                    if (app.race != nullptr) {
                      notice = "QUIT RACE TO FAST TRAVEL";
                      notice_until = vehicle.time() + 3.0;
                    } else {
                      // The map's rule: the festival places are free, an
                      // outpost costs less for each of its missions done.
                      const int64_t ft_fee =
                          item.kind == OutpostHubItem::kFastTravelFestival ? 0 : outpost_travel_fee(item.ref_id);
                      if (ft_fee > 0 && app.career.credits < ft_fee) {
                        notice = "NEED " + carview::thousands(ft_fee) + " CR TO FAST TRAVEL";
                        notice_until = vehicle.time() + 3.5;
                        app.audio_host.trigger_ui(audio::UiCue::kError);
                      } else {
                        if (ft_fee > 0) {
                          app.career.credits -= ft_fee;
                          save_now("fast travel");
                        }
                        if (app.pr_stunt_session.active()) {
                          app.pr_stunt_session.cancel();
                          app.gps_nav.clear();
                        }
                        double dest_x = item.dest_x;
                        double dest_y = std::numeric_limits<double>::quiet_NaN();
                        double dest_z = item.dest_z;
                        double dest_heading = 0.0;
                        bool has_outpost_pose = false;
                        if (item.kind == OutpostHubItem::kFastTravelOutpost && app.have_outposts) {
                          if (const auto* op = app.outposts.find_outpost(item.ref_id)) {
                            dest_x = op->spawn.x;
                            dest_y = op->spawn.y;
                            dest_z = op->spawn.z;
                            dest_heading = std::atan2(op->spawn.z_axis[0], op->spawn.z_axis[2]);
                            has_outpost_pose = true;
                          }
                        }
                        if (!has_outpost_pose) {
                          const traffic::Roads* roads =
                              app.gps_solver.ready()
                                  ? &app.gps_solver.roads()
                                  : (!festival_roads.roads().empty() ? &festival_roads : nullptr);
                          if (roads) {
                            const traffic::RoadHit rhit = roads->nearest(dest_x, dest_z, false, 150.0);
                            if (rhit.road >= 0 && size_t(rhit.road) < roads->roads().size()) {
                              std::array<double, 2> dir{0.0, 1.0};
                              roads->point_at(rhit.road, rhit.s, nullptr, &dir);
                              if (std::hypot(dir[0], dir[1]) > 1e-4) dest_heading = std::atan2(dir[0], dir[1]);
                            }
                          }
                        }
                        app.spawn[0] = dest_x;
                        app.spawn[1] = std::isfinite(dest_y) ? dest_y : 0.0;
                        app.spawn[2] = dest_z;
                        app.spawn[3] = dest_heading;
                        app.have_spawn = true;
                        app.fast_travel = true;
                        app.fast_travel_has_y = std::isfinite(dest_y);
                        app.next_car = app.car;
                        running = false;
                      }
                    }
                    break;
                }
              };
              if (e.type == SDL_EVENT_KEY_DOWN) {
                const SDL_Keycode k = e.key.key;
                if (k == SDLK_ESCAPE && !e.key.repeat) {
                  outpost_hub_open = false;
                  app.audio_host.trigger_ui(audio::UiCue::kCancel);
                } else if (n && (k == SDLK_UP || k == SDLK_W || k == SDLK_LEFT || k == SDLK_A)) {
                  outpost_hub_pick = (outpost_hub_pick + n - 1) % n;
                  app.audio_host.trigger_ui(audio::UiCue::kMove);
                } else if (n && (k == SDLK_DOWN || k == SDLK_S || k == SDLK_RIGHT || k == SDLK_D)) {
                  outpost_hub_pick = (outpost_hub_pick + 1) % n;
                  app.audio_host.trigger_ui(audio::UiCue::kMove);
                } else if ((k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) && !e.key.repeat) {
                  app.audio_host.trigger_ui(audio::UiCue::kAccept);
                  confirm_outpost_item();
                }
              }
              if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
                const auto b = e.gbutton.button;
                if (b == SDL_GAMEPAD_BUTTON_START || b == SDL_GAMEPAD_BUTTON_EAST) {
                  outpost_hub_open = false;
                  app.audio_host.trigger_ui(audio::UiCue::kCancel);
                } else if (n && (b == SDL_GAMEPAD_BUTTON_DPAD_UP || b == SDL_GAMEPAD_BUTTON_DPAD_LEFT)) {
                  outpost_hub_pick = (outpost_hub_pick + n - 1) % n;
                  app.audio_host.trigger_ui(audio::UiCue::kMove);
                } else if (n && (b == SDL_GAMEPAD_BUTTON_DPAD_DOWN || b == SDL_GAMEPAD_BUTTON_DPAD_RIGHT)) {
                  outpost_hub_pick = (outpost_hub_pick + 1) % n;
                  app.audio_host.trigger_ui(audio::UiCue::kMove);
                } else if (b == SDL_GAMEPAD_BUTTON_SOUTH) {
                  app.audio_host.trigger_ui(audio::UiCue::kAccept);
                  confirm_outpost_item();
                }
              }
              if (e.type == SDL_EVENT_MOUSE_MOTION && n > 0) {
                carview::ui::HitZone hz{};
                if (ui_mouse_hit(e.motion.x, e.motion.y, hz) && hz.group == carview::ui::kHitRow &&
                    hz.index >= 0 && size_t(hz.index) < n && outpost_hub_pick != size_t(hz.index)) {
                  outpost_hub_pick = size_t(hz.index);
                  app.audio_host.trigger_ui(audio::UiCue::kMove);
                }
              }
              if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                if (e.button.button == SDL_BUTTON_RIGHT) {
                  outpost_hub_open = false;
                  app.audio_host.trigger_ui(audio::UiCue::kCancel);
                } else if (e.button.button == SDL_BUTTON_LEFT && n > 0) {
                  carview::ui::HitZone hz{};
                  if (ui_mouse_hit(e.button.x, e.button.y, hz)) {
                    if (hz.group == carview::ui::kHitRow && hz.index >= 0 && size_t(hz.index) < n) {
                      outpost_hub_pick = size_t(hz.index);
                      app.audio_host.trigger_ui(audio::UiCue::kAccept);
                      confirm_outpost_item();
                    } else if (hz.group == carview::ui4::kHitButton) {
                      if (hz.index == 0) {
                        app.audio_host.trigger_ui(audio::UiCue::kAccept);
                        confirm_outpost_item();
                      } else if (hz.index == 1) {
                        outpost_hub_open = false;
                        app.audio_host.trigger_ui(audio::UiCue::kCancel);
                      }
                    }
                  }
                }
              }
              if (e.type == SDL_EVENT_MOUSE_WHEEL && n > 0) {
                if (e.wheel.y > 0) outpost_hub_pick = (outpost_hub_pick + n - 1) % n;
                else if (e.wheel.y < 0) outpost_hub_pick = (outpost_hub_pick + 1) % n;
                app.audio_host.trigger_ui(audio::UiCue::kMove);
              }
              return (e.type != SDL_EVENT_GAMEPAD_ADDED && e.type != SDL_EVENT_GAMEPAD_REMOVED && e.type != SDL_EVENT_JOYSTICK_ADDED && e.type != SDL_EVENT_JOYSTICK_REMOVED);
            }
            // 6. Garage car browser (horizontal carousel + Sort/Filter/Sell Car).
  return false;
}

}  // namespace carview
