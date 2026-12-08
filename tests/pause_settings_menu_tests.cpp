// Unit tests for EnginePauseMenu, EngineSettingsMenu (themed across all 5
// Shift Engine titles), settings.txt persistence round-trip, and
// LiveMultiTitleMixer master/music/engine/sfx/mute volume multipliers.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "audio/live_multi_title_mixer.h"
#include "engine_overlay_ui.h"
#include "screens/engine_pause_menu.h"
#include "screens/engine_settings_menu.h"
#include "settings.h"

namespace {

int g_failures = 0;

#define CHECK(cond)                                                        \
  do {                                                                     \
    if (!(cond)) {                                                         \
      std::printf("%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
      ++g_failures;                                                        \
    }                                                                      \
  } while (0)

void set_env_var(const char* name, const char* value) {
#ifdef _WIN32
  _putenv_s(name, value ? value : "");
#else
  if (value && *value) {
    setenv(name, value, 1);
  } else {
    unsetenv(name);
  }
#endif
}

bool find_hit(const std::vector<carview::ui::HitZone>& hits, uint32_t group, int index, carview::ui::HitZone& out) {
  for (const auto& hz : hits) {
    if (hz.group == group && hz.index == index) {
      out = hz;
      return true;
    }
  }
  return false;
}

float compute_rms(const std::vector<float>& stereo) {
  if (stereo.empty()) return 0.0f;
  double sum_sq = 0.0;
  for (float s : stereo) sum_sq += static_cast<double>(s) * static_cast<double>(s);
  return static_cast<float>(std::sqrt(sum_sq / static_cast<double>(stereo.size())));
}

float compute_peak(const std::vector<float>& stereo) {
  float peak = 0.0f;
  for (float s : stereo) peak = std::max(peak, std::fabs(s));
  return peak;
}

void test_pause_menu_rows_and_nav() {
  carview::EnginePauseMenu menu;
  CHECK(!menu.is_open());

  // 1. In-race config with world map and festival hub -> all 8 rows.
  carview::EnginePauseMenuConfig race_cfg{};
  race_cfg.title_label = "RACE PAUSED";
  race_cfg.subtitle = "Circuit Event";
  race_cfg.in_race = true;
  race_cfg.has_world_map = true;
  race_cfg.has_festival_hub = true;
  race_cfg.has_vehicle = true;
  menu.open(race_cfg);

  CHECK(menu.is_open());
  CHECK(menu.row_count() == 8u);
  CHECK(menu.row_action(0) == carview::EnginePauseAction::kResume);
  CHECK(menu.row_label(1) == "Restart Race");
  CHECK(menu.row_action(1) == carview::EnginePauseAction::kRestartOrReset);
  CHECK(menu.row_action(2) == carview::EnginePauseAction::kEngineSettings);
  CHECK(menu.row_action(3) == carview::EnginePauseAction::kWorldMap);
  CHECK(menu.row_action(4) == carview::EnginePauseAction::kFestivalHub);
  CHECK(menu.row_action(5) == carview::EnginePauseAction::kPhotoMode);
  CHECK(menu.row_action(6) == carview::EnginePauseAction::kControls);
  CHECK(menu.row_action(7) == carview::EnginePauseAction::kExitToDesktop);

  // Wrap navigation: Up from 0 wraps to last row, Down wraps back to 0.
  CHECK(menu.handle_nav(carview::ShellNavInput::kUp) == carview::EnginePauseAction::kNone);
  CHECK(menu.selected_index() == 7u);
  CHECK(menu.selected_action() == carview::EnginePauseAction::kExitToDesktop);
  CHECK(menu.handle_nav(carview::ShellNavInput::kDown) == carview::EnginePauseAction::kNone);
  CHECK(menu.selected_index() == 0u);
  CHECK(menu.selected_action() == carview::EnginePauseAction::kResume);

  // Move to Engine Settings and verify update_config preserves selected action.
  menu.handle_nav(carview::ShellNavInput::kDown);
  menu.handle_nav(carview::ShellNavInput::kDown);
  CHECK(menu.selected_action() == carview::EnginePauseAction::kEngineSettings);

  carview::EnginePauseMenuConfig freeroam_cfg{};
  freeroam_cfg.in_race = false;
  freeroam_cfg.showroom_mode = false;
  freeroam_cfg.has_world_map = false;
  freeroam_cfg.has_festival_hub = false;
  freeroam_cfg.has_vehicle = true;
  menu.update_config(freeroam_cfg);
  CHECK(menu.row_count() == 6u);
  CHECK(menu.row_label(1) == "Reset Car to Road");
  CHECK(menu.selected_action() == carview::EnginePauseAction::kEngineSettings);

  // Confirm on Engine Settings returns kEngineSettings.
  CHECK(menu.handle_nav(carview::ShellNavInput::kConfirm) == carview::EnginePauseAction::kEngineSettings);

  // Showroom config omits Reset Car and Photo Mode.
  carview::EnginePauseMenuConfig show_cfg{};
  show_cfg.showroom_mode = true;
  show_cfg.has_vehicle = true;
  menu.update_config(show_cfg);
  CHECK(menu.row_count() == 4u);
  CHECK(menu.row_action(1) == carview::EnginePauseAction::kEngineSettings);
  CHECK(menu.selected_action() == carview::EnginePauseAction::kEngineSettings);

  // Back always closes and returns kResume.
  CHECK(menu.handle_nav(carview::ShellNavInput::kBack) == carview::EnginePauseAction::kResume);
  CHECK(!menu.is_open());
}

void test_pause_menu_pointer_and_themes() {
  carview::EnginePauseMenu menu;
  carview::EnginePauseMenuConfig cfg{};
  cfg.in_race = false;
  cfg.has_world_map = true;
  cfg.has_festival_hub = true;
  cfg.perf_overlay_open = true;
  menu.open(cfg);

  const auto games = shift::ui::supported_overlay_theme_games();
  for (std::string_view gid : games) {
    carview::overlay_ui::set_active_game(gid);
    carview::ui::List ui_list;
    menu.render(ui_list, 1280u, 720u);
    CHECK(!ui_list.empty());
    CHECK(ui_list.hits().size() >= menu.row_count());
  }

  // Test mouse hover vs click on FH2 theme.
  carview::overlay_ui::set_active_game("fh2");
  CHECK(carview::overlay_ui::theme().frosted_glass);
  carview::ui::List ui_list;
  menu.render(ui_list, 1280u, 720u);
  std::vector<carview::ui::HitZone> hits(ui_list.hits().begin(), ui_list.hits().end());

  carview::ui::HitZone settings_hit{};
  CHECK(find_hit(hits, carview::ui::kHitRow, 2, settings_hit));
  const float cx = 0.5f * (settings_hit.x0 + settings_hit.x1);
  const float cy = 0.5f * (settings_hit.y0 + settings_hit.y1);

  // Hover moves cursor without executing.
  CHECK(menu.handle_pointer(cx, cy, 1280u, 720u, false, hits) == carview::EnginePauseAction::kNone);
  CHECK(menu.selected_index() == 2u);
  CHECK(menu.selected_action() == carview::EnginePauseAction::kEngineSettings);

  // Click executes selected row.
  CHECK(menu.handle_pointer(cx, cy, 1280u, 720u, true, hits) == carview::EnginePauseAction::kEngineSettings);
}

void test_settings_menu_nav_stepping_and_rebind() {
  carview::EngineSettingsMenu menu;
  menu.load_tokens({"--fps-cap", "60", "--vsync", "fifo", "--units", "imperial", "--master-volume", "100"});
  menu.open(/*perf_overlay_open=*/false);
  CHECK(menu.is_open());
  CHECK(!menu.capturing_key());

  // Step Frame rate on Display tab.
  CHECK(menu.page().select_id("frame rate"));
  const std::string fps_before = menu.page().value("frame rate");
  auto step_res = menu.handle_nav(carview::ShellNavInput::kRight);
  CHECK(step_res.apply_live);
  CHECK(!step_res.closed);
  CHECK(menu.page().value("frame rate") != fps_before);

  // Step VSync on Display tab.
  CHECK(menu.page().select_id("vsync"));
  const std::string vsync_before = menu.page().value("vsync");
  step_res = menu.handle_nav(carview::ShellNavInput::kRight);
  CHECK(step_res.apply_live);
  CHECK(menu.page().value("vsync") != vsync_before);

  // Switch tabs via nav and raw keys.
  menu.handle_nav(carview::ShellNavInput::kTabNext);
  CHECK(menu.page().active_tab() == carview::SettingsPage::Tab::kAudio);
  CHECK(menu.page().select_id("master volume"));
  const std::string vol_before = menu.page().value("master volume");
  step_res = menu.handle_nav(carview::ShellNavInput::kLeft);
  CHECK(step_res.apply_live);
  CHECK(menu.page().value("master volume") != vol_before);

  // Gameplay tab: Units toggle updates LiveSettings::metric_units.
  menu.handle_nav(carview::ShellNavInput::kTabNext);
  CHECK(menu.page().active_tab() == carview::SettingsPage::Tab::kGameplay);
  CHECK(menu.page().select_id("units"));
  const bool metric_before = menu.page().live_settings().metric_units;
  step_res = menu.handle_nav(carview::ShellNavInput::kRight);
  CHECK(step_res.apply_live);
  CHECK(menu.page().live_settings().metric_units != metric_before);

  // F3 toggles perf overlay.
  const auto f3_res = menu.handle_raw_key(/*SDL_SCANCODE_F3=*/60, 0);
  CHECK(f3_res.toggle_perf_overlay);
  CHECK(menu.perf_overlay_open());

  // Key rebind capture & Escape cancellation.
  menu.page().select_tab(static_cast<int>(carview::SettingsPage::Tab::kControls));
  int rebind_flat = -1;
  std::string orig_key;
  for (const auto& dr : menu.page().display_rows()) {
    if (dr.is_rebind) {
      rebind_flat = dr.flat_index;
      orig_key = dr.value;
      break;
    }
  }
  CHECK(rebind_flat >= 0);
  menu.page().select_row(rebind_flat);
  auto cap_res = menu.handle_nav(carview::ShellNavInput::kConfirm);
  CHECK(!cap_res.apply_live);
  CHECK(menu.capturing_key());

  // Escape cancels capture cleanly without changing binding.
  auto esc_res = menu.handle_raw_key(/*SDL_SCANCODE_ESCAPE=*/41, 27);
  CHECK(!esc_res.closed);
  CHECK(!menu.capturing_key());
  CHECK(menu.page().value("key throttle") == orig_key);

  // Re-enter capture and bind to 'I' (SDL_SCANCODE_I = 4 + 8 = 12).
  menu.handle_nav(carview::ShellNavInput::kConfirm);
  CHECK(menu.capturing_key());
  auto bind_res = menu.handle_raw_key(12, 'i');
  CHECK(bind_res.apply_live);
  CHECK(!menu.capturing_key());
  CHECK(menu.page().value("key throttle") == "I");

  // Back closes with apply_live + persist + closed.
  auto back_res = menu.handle_nav(carview::ShellNavInput::kBack);
  CHECK(back_res.apply_live);
  CHECK(back_res.persist);
  CHECK(back_res.closed);
  CHECK(!menu.is_open());
}

void test_settings_menu_pointer_themes_and_persistence() {
  carview::EngineSettingsMenu menu;
  menu.load_tokens({"--fps-cap", "60", "--master-volume", "80"});
  menu.open(/*perf_overlay_open=*/false);

  // Verify themed rendering across all 5 games.
  for (std::string_view gid : shift::ui::supported_overlay_theme_games()) {
    carview::overlay_ui::set_active_game(gid);
    carview::ui::List ui_list;
    menu.render(ui_list, 1280u, 720u, gid);
    CHECK(!ui_list.empty());
    std::vector<carview::ui::HitZone> hits(ui_list.hits().begin(), ui_list.hits().end());
    carview::ui::HitZone tab0{};
    carview::ui::HitZone row0{};
    CHECK(find_hit(hits, carview::ui::kHitTab, 0, tab0));
    CHECK(find_hit(hits, carview::ui::kHitRow, 0, row0));
  }

  // Test mouse tab switch (DISPLAY -> AUDIO), row hover, and kHitStepLeft / kHitStepRight.
  carview::overlay_ui::set_active_game("fh1");
  CHECK(std::fabs(carview::overlay_ui::theme().panel_tilt_rad) > 1e-4f);
  carview::ui::List ui_list;
  menu.render(ui_list, 1280u, 720u, "FH1");
  std::vector<carview::ui::HitZone> hits(ui_list.hits().begin(), ui_list.hits().end());

  carview::ui::HitZone audio_tab{};
  CHECK(find_hit(hits, carview::ui::kHitTab, 1, audio_tab));
  menu.handle_pointer(0.5f * (audio_tab.x0 + audio_tab.x1), 0.5f * (audio_tab.y0 + audio_tab.y1), 1280u, 720u, true,
                      hits);
  CHECK(menu.page().active_tab() == carview::SettingsPage::Tab::kAudio);

  // Re-render Audio tab and click kHitStepLeft / kHitStepRight on row 0.
  ui_list.clear();
  menu.render(ui_list, 1280u, 720u, "FH1");
  hits.assign(ui_list.hits().begin(), ui_list.hits().end());

  carview::ui::HitZone step_r{};
  carview::ui::HitZone step_l{};
  CHECK(find_hit(hits, carview::ui::kHitStepRight, 0, step_r));
  CHECK(find_hit(hits, carview::ui::kHitStepLeft, 0, step_l));

  const auto r_res =
      menu.handle_pointer(0.5f * (step_r.x0 + step_r.x1), 0.5f * (step_r.y0 + step_r.y1), 1280u, 720u, true, hits);
  CHECK(r_res.apply_live);
  const auto l_res =
      menu.handle_pointer(0.5f * (step_l.x0 + step_l.x1), 0.5f * (step_l.y0 + step_l.y1), 1280u, 720u, true, hits);
  CHECK(l_res.apply_live);

  // Persistence round-trip using a temporary SHIFT_SETTINGS path.
  const std::filesystem::path temp_file = std::filesystem::temp_directory_path() / "shift_pause_settings_menu_test.txt";
  std::error_code ec;
  std::filesystem::remove(temp_file, ec);
  set_env_var("SHIFT_SETTINGS", temp_file.string().c_str());

  CHECK(menu.page().select_id("frame rate"));
  for (int guard = 0; guard < 16 && menu.page().value("frame rate") != "120 fps"; ++guard) {
    menu.page().step(1);
  }
  CHECK(menu.page().value("frame rate") == "120 fps");

  CHECK(menu.page().select_id("units"));
  for (int guard = 0; guard < 8 && menu.page().value("units") != "metric (km/h)"; ++guard) {
    menu.page().step(1);
  }
  CHECK(menu.page().value("units") == "metric (km/h)");

  CHECK(menu.page().select_id("master volume"));
  for (int guard = 0; guard < 16 && menu.page().value("master volume") != "50%"; ++guard) {
    menu.page().step(1);
  }
  CHECK(menu.page().value("master volume") == "50%");

  std::string write_err;
  carview::set_settings_file_disabled(false);
  CHECK(carview::write_settings(temp_file, menu.page().tokens(), &write_err));
  CHECK(write_err.empty());

  const std::vector<std::string> reloaded_tokens = carview::read_settings(temp_file, nullptr);
  CHECK(!reloaded_tokens.empty());

  carview::EngineSettingsMenu reloaded;
  reloaded.load_tokens(reloaded_tokens);
  CHECK(reloaded.page().value("frame rate") == "120 fps");
  CHECK(reloaded.page().value("units") == "metric (km/h)");
  CHECK(reloaded.page().live_settings().metric_units);
  CHECK(reloaded.page().value("master volume") == "50%");

  std::filesystem::remove(temp_file, ec);
  set_env_var("SHIFT_SETTINGS", "");
}

void test_mixer_volume_multipliers() {
  constexpr size_t kFrames = 2400u;

  auto render_engine_block = [&](float master, float engine_vol, bool muted) {
    audio::LiveMultiTitleMixer mixer;
    mixer.configure(audio::audio_profile_for_game("fh2"), 48000);
    mixer.set_master_volume(master);
    mixer.set_music_volume(0.0f);
    mixer.set_engine_volume(engine_vol);
    mixer.set_sfx_volume(0.0f);
    mixer.set_muted(muted);

    audio::LiveAudioTelemetry tel{};
    tel.rpm = 4800.0;
    tel.redline_rpm = 7500.0;
    tel.throttle = 0.85;
    tel.speed_mps = 0.0;
    tel.slip_mag = 0.0;
    mixer.set_telemetry(tel);

    std::vector<float> buf(kFrames * 2u, 0.0f);
    mixer.render_interleaved_f32(buf.data(), kFrames);
    return buf;
  };

  // Master & Mute attenuation.
  const float rms_full = compute_rms(render_engine_block(1.0f, 1.0f, false));
  const float rms_quarter = compute_rms(render_engine_block(0.25f, 1.0f, false));
  const float rms_zero_master = compute_rms(render_engine_block(0.0f, 1.0f, false));
  const float peak_muted = compute_peak(render_engine_block(1.0f, 1.0f, true));
  CHECK(rms_full > 0.02f);
  CHECK(rms_quarter < rms_full * 0.35f);
  CHECK(rms_quarter > rms_full * 0.15f);
  CHECK(rms_zero_master == 0.0f);
  CHECK(peak_muted == 0.0f);

  // Engine volume attenuation.
  const float rms_eng_half = compute_rms(render_engine_block(1.0f, 0.25f, false));
  const float rms_eng_zero = compute_rms(render_engine_block(1.0f, 0.0f, false));
  CHECK(rms_eng_half < rms_full * 0.35f);
  CHECK(rms_eng_zero < 1e-4f);

  // SFX volume attenuation (engine off, high speed + slip + impact).
  auto render_sfx_block = [&](float sfx_vol) {
    audio::LiveMultiTitleMixer mixer;
    mixer.configure(audio::audio_profile_for_game("fh2"), 48000);
    mixer.set_master_volume(1.0f);
    mixer.set_music_volume(0.0f);
    mixer.set_engine_volume(0.0f);
    mixer.set_sfx_volume(sfx_vol);
    mixer.set_muted(false);
    mixer.trigger_collision_thud(0.9f);

    audio::LiveAudioTelemetry tel{};
    tel.rpm = 0.0;
    tel.speed_mps = 42.0;
    tel.slip_mag = 1.1;
    tel.surface = 1u;
    tel.offroad_surface_01 = 0.8f;
    mixer.set_telemetry(tel);

    std::vector<float> buf(kFrames * 2u, 0.0f);
    mixer.render_interleaved_f32(buf.data(), kFrames);
    return buf;
  };
  const float rms_sfx_full = compute_rms(render_sfx_block(1.0f));
  const float rms_sfx_quarter = compute_rms(render_sfx_block(0.25f));
  const float rms_sfx_zero = compute_rms(render_sfx_block(0.0f));
  CHECK(rms_sfx_full > 0.01f);
  CHECK(rms_sfx_quarter < rms_sfx_full * 0.38f);
  CHECK(rms_sfx_zero < 1e-4f);

  // Music volume attenuation (engine & sfx muted, pure stereo sine music).
  auto music_pcm = std::make_shared<std::vector<float>>(kFrames * 2u, 0.0f);
  for (size_t i = 0; i < kFrames; ++i) {
    const float v = 0.5f * std::sin(2.0f * 3.14159265f * 440.0f * static_cast<float>(i) / 48000.0f);
    (*music_pcm)[i * 2u] = v;
    (*music_pcm)[i * 2u + 1u] = v;
  }
  auto render_music_block = [&](float music_vol) {
    audio::LiveMultiTitleMixer mixer;
    mixer.configure(audio::audio_profile_for_game("fh2"), 48000);
    mixer.set_master_volume(1.0f);
    mixer.set_engine_volume(0.0f);
    mixer.set_sfx_volume(0.0f);
    mixer.set_music_volume(music_vol);
    mixer.set_muted(false);
    mixer.set_music_pcm(music_pcm, 48000, "Test Track", "Horizon Pulse");

    std::vector<float> buf(kFrames * 2u, 0.0f);
    mixer.render_interleaved_f32(buf.data(), kFrames);
    return buf;
  };
  const float rms_mus_full = compute_rms(render_music_block(1.0f));
  const float rms_mus_quarter = compute_rms(render_music_block(0.25f));
  const float rms_mus_zero = compute_rms(render_music_block(0.0f));
  CHECK(rms_mus_full > 0.25f);
  CHECK(rms_mus_quarter < rms_mus_full * 0.30f);
  CHECK(rms_mus_quarter > rms_mus_full * 0.20f);
  CHECK(rms_mus_zero == 0.0f);
}

}  // namespace

int main() {
  test_pause_menu_rows_and_nav();
  test_pause_menu_pointer_and_themes();
  test_settings_menu_nav_stepping_and_rebind();
  test_settings_menu_pointer_themes_and_persistence();
  test_mixer_volume_multipliers();
  if (g_failures == 0) {
    std::printf("pause_settings_menu_tests: PASS\n");
    return 0;
  }
  std::printf("pause_settings_menu_tests: FAIL (%d failures)\n", g_failures);
  return 1;
}
