#include "titles/fm4/fm4_director.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>

#include "audio/multi_title_audio.h"
#include "runtime/game_session.h"
#include "shift/core/string_utils.h"
#include "ui.h"

namespace carview {

namespace fs = std::filesystem;
using shift::core::lower_ascii;

TitleSessionCaps Fm4SessionDirector::caps() const {
  TitleSessionCaps c{};
  c.badge = "FM4";
  c.hud_accent_rgba = ui::rgba(198, 28, 42, 255);
  c.default_showroom_room = "Homespace";
  c.supports_tuning = true;
  c.load_disc_surface_xml = true;
  c.always_shape_simulation_steering = true;
  c.use_ibl_preset_for_dusk_lights = true;
  c.max_distinct_rivals = 11u;
  return c;
}

bool Fm4SessionDirector::mount_and_open_catalog(GameSession& s, int& out_exit_code) {
  autovista_active_ = s.cfg->autovista;
  fs::path dlc_root = s.cfg->dlc_dir;
  if (dlc_root.empty()) {
    if (const char* env_dlc = std::getenv("SHIFT_FM4_DLC_DIR"); env_dlc && *env_dlc) dlc_root = env_dlc;
  }
  if (s.game_root.empty()) {
    const char* env_primary = std::getenv("SHIFT_FM4_ROOT");
    const char* env_alt = std::getenv("SHIFT_FM4_ISO");
    if (env_primary && *env_primary)
      s.game_root = env_primary;
    else if (env_alt && *env_alt)
      s.game_root = env_alt;
  }
  if (s.game_root.empty() && dlc_root.empty() && s.cfg->tu_path.empty()) {
    std::fprintf(stderr, "carview: --game %s requires --game-dir <disc-dir-or-iso> (or --dlc-dir <stfs-dir>)\n",
                 s.game_id.c_str());
    out_exit_code = 2;
    return false;
  }

  fs::path disc2_root = s.cfg->disc2_path;
  if (disc2_root.empty()) {
    if (const char* env_d2 = std::getenv("SHIFT_FM4_DISC2"); env_d2 && *env_d2) disc2_root = env_d2;
  }
  fs::path tu_root = s.cfg->tu_path;
  if (tu_root.empty()) {
    if (const char* env_tu = std::getenv("SHIFT_FM4_TU"); env_tu && *env_tu) tu_root = env_tu;
  }
  const fs::path* d2_ptr = disc2_root.empty() ? nullptr : &disc2_root;
  const fs::path* tu_ptr = tu_root.empty() ? nullptr : &tu_root;
  const fs::path* dlc_ptr = dlc_root.empty() ? nullptr : &dlc_root;
  shift::games::fm4::Fm4MountStats mstats{};
  std::string err;
  if (!fm4_mod_.mount_content(s.vfs, s.game_root, d2_ptr, tu_ptr, dlc_ptr, &s.cfg->resolved_state_paths.root, &mstats,
                              &err)) {
    std::fprintf(stderr, "carview(fm4): mount failed: %s\n", err.c_str());
    out_exit_code = 1;
    return false;
  }
  std::printf("[FM4] mount: disc1=%d disc2=%d tu=%d dlc_pkgs=%zu dlc_files=%zu cars=%zu tracks=%zu\n",
              mstats.disc1_mounted ? 1 : 0, mstats.disc2_mounted ? 1 : 0, mstats.tu_mounted ? 1 : 0,
              mstats.dlc_packages_mounted, mstats.dlc_files_mounted, mstats.cars_discovered, mstats.tracks_discovered);

  auto fm4_cat = fm4_mod_.open_catalog(s.vfs, &err);
  if (!fm4_cat) {
    std::fprintf(stderr, "carview(fm4): catalog load failed: %s\n", err.c_str());
    out_exit_code = 1;
    return false;
  }
  s.catalog = std::move(fm4_cat);
  return true;
}

bool Fm4SessionDirector::open_world_backend(GameSession& s, int& out_exit_code) {
  std::string requested_world;
  if (!s.cfg->world_dir.empty()) {
    requested_world = s.cfg->world_dir.filename().string();
    if (requested_world.empty()) requested_world = s.cfg->world_dir.string();
  }
  std::string track_name =
      s.showroom_mode ? s.showroom_room : (requested_world.empty() ? s.default_world : requested_world);
  const auto avail_tracks = fm4_mod_.discover_tracks(s.vfs);
  const std::string tlo = lower_ascii(track_name);
  bool exists = false;
  for (const auto& t : avail_tracks) {
    if (lower_ascii(t) == tlo) {
      exists = true;
      break;
    }
  }
  if (!exists && !avail_tracks.empty()) {
    track_name = avail_tracks.front();
    for (const auto& t : avail_tracks) {
      if (lower_ascii(t) == "physicstrack") {
        track_name = t;
        break;
      }
    }
  }

  const auto manifest =
      s.showroom_mode ? fm4_mod_.showroom_manifest(track_name) : fm4_mod_.circuit_manifest(track_name, "ribbon_00");
  std::string err;
  if (!s.open_circuit_track(manifest, track_name, /*allow_collision_fallback=*/true, err)) {
    std::fprintf(stderr, "carview(fm4): track '%s' load failed: %s\n", track_name.c_str(), err.c_str());
    out_exit_code = 1;
    return false;
  }
  return true;
}

bool Fm4SessionDirector::discover_swappable_cars(const GameSession& s, std::vector<std::string>& out) const {
  out = fm4_mod_.discover_cars(s.vfs);
  return true;
}

std::vector<std::string> Fm4SessionDirector::discover_hot_swap_tracks(const GameSession& s) const {
  return fm4_mod_.discover_tracks(s.vfs);
}

void Fm4SessionDirector::on_world_and_grid_ready(GameSession& s) {
  const fs::path& base_state_root = s.base_state_root;
  fm4_career_ = std::make_unique<shift::games::fm4::Fm4CareerSession>();
  fm4_save_path_ = shift::games::fm4::Fm4CareerSession::default_save_path(base_state_root);
  if (!s.cfg->no_save && fs::exists(fm4_save_path_)) {
    (void)fm4_career_->load(fm4_save_path_, nullptr);
  }
  if (!fm4_career_->loyalty_imported()) {
    const fs::path fm3_saves_dir = base_state_root / "games" / "fm3" / "saves";
    if (fs::exists(fm3_saves_dir)) {
      shift::games::fm4::Fm4LoyaltyImportResult lres{};
      if (fm4_career_->import_fm3_loyalty(fm3_saves_dir, lres, nullptr) && !lres.already_imported) {
        std::printf("[FM4] loyalty-import: FM3 Lv %d -> +%lld CR, %zu gift cars\n", lres.fm3_driver_level,
                    static_cast<long long>(lres.bonus_cr_awarded), lres.gift_cars_awarded.size());
      }
    }
  }
  fm4_career_->set_active_car_media(s.car_stats.media_name);
  const std::string active_mk = shift::games::fm4::Fm4CareerSession::infer_make_from_car_media(s.car_stats.media_name);
  const auto* aff = fm4_career_->manufacturer_affinity(active_mk);
  std::printf("[FM4] career: World Tour S%d/%d (%s) - CR %lld - LVL %d - Affinity(%s)=Lv%d (%d%% off) - %s\n",
              fm4_career_->world_tour_season(), shift::games::fm4::Fm4CareerSession::kMaxSeason,
              shift::games::fm4::Fm4CareerSession::season_name(fm4_career_->world_tour_season()),
              static_cast<long long>(fm4_career_->credits()), fm4_career_->driver_level(), active_mk.c_str(),
              aff ? aff->level : 0, fm4_career_->upgrade_discount_percent(active_mk),
              fm4_career_->rivals_summary_text().c_str());

  if (autovista_active_) {
    autovista_.reset(s.cfg->autovista_hotspot);
  }
}

void Fm4SessionDirector::get_initial_shell_progression(const GameSession& /*s*/, uint64_t& start_cr, uint32_t& start_lv,
                                                       uint64_t& start_xp) const {
  if (!fm4_career_) return;
  start_cr = std::max<uint64_t>(start_cr, uint64_t(std::max<int64_t>(0, fm4_career_->credits())));
  start_lv = std::max<uint32_t>(1u, uint32_t(std::max(1, fm4_career_->driver_level())));
  start_xp = uint64_t(std::max<int64_t>(0, fm4_career_->driver_xp()));
}

std::vector<ShellEventEntry> Fm4SessionDirector::build_initial_shell_events(const GameSession& s) const {
  std::vector<ShellEventEntry> shell_events;
  if (!fm4_career_) return shell_events;
  const std::string mk = shift::games::fm4::Fm4CareerSession::infer_make_from_car_media(s.car_stats.media_name);
  int32_t cls = 5;
  if (s.catalog) {
    if (const auto* cc = s.catalog->find_car_by_media(s.car_stats.media_name); cc && cc->class_id > 0) {
      cls = cc->class_id;
    }
  }
  const auto wt_cards = fm4_career_->build_adaptive_event_cards(cls, mk);
  for (const auto& card : wt_cards) {
    ShellEventEntry se{};
    se.id = card.event_id;
    se.title = card.title;
    char sub[128];
    std::snprintf(sub, sizeof(sub), "%s - %s - %u Laps - +%lld Affinity XP", card.category.c_str(),
                  card.track_display.c_str(), card.laps, static_cast<long long>(card.affinity_xp_reward));
    se.subtitle = sub;
    se.world_or_hub = card.track_media;
    se.laps = card.laps;
    se.reward_cr = uint64_t(std::max<int64_t>(1000, card.base_cr_payout));
    se.reward_xp = uint32_t(std::max<int64_t>(250, card.driver_xp_reward));
    se.completed = (fm4_career_->event_medal(card.event_id) != shift::games::fm4::Fm4EventMedal::kNone);
    shell_events.push_back(std::move(se));
  }
  for (const auto& rv : fm4_career_->rivals_events()) {
    if (shell_events.size() >= 6u) break;
    const auto* ar = fm4_career_->active_rival(rv.event_id);
    ShellEventEntry se{};
    se.id = rv.event_id;
    se.title = "RIVALS: " + rv.title;
    char sub[128];
    if (ar) {
      std::snprintf(sub, sizeof(sub), "Beat %s (%.2fs Clean) - Bounty %lld CR", ar->driver_tag.c_str(), ar->lap_time_s,
                    static_cast<long long>(ar->bounty_cr));
    } else {
      std::snprintf(sub, sizeof(sub), "Rivals Ladder Cleared (%d beaten)", rv.rivals_beaten);
    }
    se.subtitle = sub;
    se.world_or_hub = rv.track_media;
    se.laps = 2u;
    se.reward_cr = ar ? uint64_t(std::max<int64_t>(1000, ar->bounty_cr)) : 12000u;
    se.reward_xp = 1500u;
    se.completed = (rv.rivals_beaten > 0);
    shell_events.push_back(std::move(se));
  }
  return shell_events;
}

void Fm4SessionDirector::on_shell_ready(GameSession& s) {
  sync_shell_context(s);
}

void Fm4SessionDirector::on_after_car_swap(GameSession& s, std::string_view media_name) {
  if (!fm4_career_) return;
  fm4_career_->set_active_car_media(std::string(media_name));
  sync_shell_context(s);
}

bool Fm4SessionDirector::reload_world_or_hub(GameSession& s, std::string_view target_name, uint32_t target_laps,
                                             bool& out_success) {
  const auto manifest = fm4_mod_.circuit_manifest(std::string(target_name), "ribbon_00");
  out_success = s.reload_circuit_track(manifest, target_name, target_laps, /*allow_collision_fallback=*/true);
  return true;
}

void Fm4SessionDirector::step_autovista(GameSession& /*s*/, float dt_sec, int headless_step, int headless_total) {
  if (!autovista_active_) return;
  if (headless_step >= 0 && headless_step == std::max(1, headless_total / 2)) {
    autovista_.trigger_engine_rev();
  }
  autovista_.step(dt_sec);
}

void Fm4SessionDirector::on_sdl_event(GameSession& s, const SDL_Event& ev, bool overlay_open, int px_w, int px_h,
                                      bool& /*running*/, bool& out_consumed) {
  (void)overlay_open;
  out_consumed = false;
  if (ev.type == SDL_EVENT_KEY_DOWN && !ev.key.repeat) {
    if (ev.key.key == SDLK_F8) {
      autovista_active_ = !autovista_active_;
      if (autovista_active_) {
        s.sys.game_shell.close();
        autovista_.reset(s.cfg->autovista_hotspot);
      }
      std::printf("[%s] autovista: %s\n", s.badge.c_str(), autovista_active_ ? "ON" : "OFF");
      out_consumed = true;
      return;
    }
    if (autovista_active_ && !s.sys.game_shell.is_open()) {
      if (ev.key.key >= SDLK_1 && ev.key.key <= SDLK_5) {
        autovista_.select_hotspot(int(ev.key.key - SDLK_1));
        out_consumed = true;
      } else if (ev.key.key == SDLK_TAB) {
        autovista_.next_hotspot();
        out_consumed = true;
      } else if (ev.key.key == SDLK_O) {
        autovista_.toggle_all_panels();
        out_consumed = true;
      } else if (ev.key.key == SDLK_SPACE || ev.key.key == SDLK_R) {
        autovista_.trigger_engine_rev();
        out_consumed = true;
      } else if (ev.key.key == SDLK_LEFT) {
        autovista_.add_orbit_delta(-0.18f, 0.0f, 0.0f);
        out_consumed = true;
      } else if (ev.key.key == SDLK_RIGHT) {
        autovista_.add_orbit_delta(0.18f, 0.0f, 0.0f);
        out_consumed = true;
      } else if (ev.key.key == SDLK_UP) {
        autovista_.add_orbit_delta(0.0f, 0.08f, 0.0f);
        out_consumed = true;
      } else if (ev.key.key == SDLK_DOWN) {
        autovista_.add_orbit_delta(0.0f, -0.08f, 0.0f);
        out_consumed = true;
      }
      if (out_consumed) return;
    }
  }
  if (autovista_active_ && !s.sys.game_shell.is_open() && ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
      ev.button.button == SDL_BUTTON_LEFT && s.win) {
    int cur_log_w = int(s.fb_w), cur_log_h = int(s.fb_h);
    SDL_GetWindowSize(s.win, &cur_log_w, &cur_log_h);
    const float sx = cur_log_w > 0 ? float(px_w) / float(cur_log_w) : 1.0f;
    const float sy = cur_log_h > 0 ? float(px_h) / float(cur_log_h) : 1.0f;
    (void)autovista_.handle_pointer_click(ev.button.x * sx, ev.button.y * sy, uint32_t(std::max(1, px_w)),
                                          uint32_t(std::max(1, px_h)));
  }
}

void Fm4SessionDirector::handle_shell_result(GameSession& s, const ShellStepResult& sres) {
  if (!sres.launch_autovista) return;
  s.sys.game_shell.close();
  autovista_active_ = true;
  autovista_.reset(s.cfg->autovista_hotspot);
  LoadedCarStats slod_stats{};
  size_t slod_idx = s.player_asset_idx;
  std::string slod_err;
  if (s.sys.gpu_host.load_and_upload_car(s.vfs, *s.catalog, s.car_stats.media_name, s.default_car, s.mat_profile,
                                         slod_stats, slod_idx, slod_err, /*prefer_slod=*/true)) {
    s.car_stats = slod_stats;
    s.active_car_label = s.resolve_car_label(s.car_stats.media_name);
    s.player_asset_idx = slod_idx;
    if (!s.car_asset_indices.empty()) s.car_asset_indices[0] = s.player_asset_idx;
  }
  std::printf("[%s] autovista: launched from shell (slod=%d)\n", s.badge.c_str(), s.car_stats.is_slod ? 1 : 0);
}

void Fm4SessionDirector::augment_audio_telemetry(const GameSession& /*s*/, audio::LiveAudioTelemetry& tel) const {
  if (!autovista_active_) return;
  const float rev = autovista_.engine_rev_rpm_norm();
  tel.rpm = 950.0 + double(rev) * std::max(1000.0, tel.redline_rpm - 1150.0);
  tel.throttle = double(rev);
}

std::string Fm4SessionDirector::build_career_status(const GameSession& s) const {
  if (!fm4_career_) return {};
  const std::string mk = shift::games::fm4::Fm4CareerSession::infer_make_from_car_media(s.car_stats.media_name);
  const auto* aff = fm4_career_->manufacturer_affinity(mk);
  const int aff_lv = aff ? aff->level : 0;
  const int disc = fm4_career_->upgrade_discount_percent(mk);
  char buf[224];
  std::snprintf(buf, sizeof(buf), "FM4 WORLD TOUR S%d/%d (%s) - CR %lld - LVL %d - AFFINITY %s LV%d (%d%% OFF)",
                fm4_career_->world_tour_season(), shift::games::fm4::Fm4CareerSession::kMaxSeason,
                shift::games::fm4::Fm4CareerSession::season_name(fm4_career_->world_tour_season()),
                static_cast<long long>(fm4_career_->credits()), fm4_career_->driver_level(), mk.c_str(), aff_lv, disc);
  return buf;
}

void Fm4SessionDirector::get_ui_progression(const GameSession& /*s*/, int64_t& credits, int64_t& xp, int& level) const {
  if (!fm4_career_) return;
  credits = fm4_career_->credits();
  xp = fm4_career_->driver_xp();
  level = fm4_career_->driver_level();
}

void Fm4SessionDirector::append_extra_poses(GameSession& /*s*/, bool /*dusk_or_night*/, bool /*night_lights*/,
                                            std::vector<GpuCarPose>& poses) {
  if (autovista_active_ && !poses.empty()) {
    autovista_.apply_to_car_pose(poses[0]);
  }
}

bool Fm4SessionDirector::eval_title_camera(const GameSession& s, uint32_t fb_w, uint32_t fb_h, float out_vp[16],
                                           std::array<float, 3>& out_eye, float& out_near_z, float& out_far_z,
                                           std::string& out_cam_name) const {
  if (!autovista_active_ || s.sys.vehicles.empty()) return false;
  autovista_.build_camera(s.sys.vehicles[0]->position(), s.sys.vehicles[0]->orientation(), fb_w, fb_h, out_vp, out_eye);
  out_cam_name = std::string("AUTOVISTA: ") + autovista_.active_hotspot_title();
  out_near_z = (autovista_.active_hotspot() == Fm4AutovistaController::kCockpit) ? 0.08f : 0.14f;
  out_far_z = 2500.0f;
  return true;
}

bool Fm4SessionDirector::render_title_hud_override(GameSession& s, double /*anim_time_s*/, uint32_t fb_w, uint32_t fb_h,
                                                   const float vp[16], ui::List& out_ui) {
  if (!autovista_active_ || s.sys.vehicles.empty() || !vp) return false;
  const auto av_specs = build_autovista_specs(s);
  autovista_.build_hud(out_ui, fb_w, fb_h, vp, s.sys.vehicles[0]->position(), s.sys.vehicles[0]->orientation(),
                       av_specs);
  return true;
}

void Fm4SessionDirector::on_post_race_award(GameSession& s, uint32_t finish_pos, uint32_t total_racers,
                                            uint64_t base_cr, uint64_t /*total_award_cr*/, uint32_t xp_earned,
                                            bool clean_lap) {
  if (!fm4_career_) return;
  shift::games::fm4::Fm4RaceResultInput fm4_in{};
  fm4_in.event_id = s.track_label;
  fm4_in.finish_position = int(finish_pos);
  fm4_in.total_racers = int(total_racers);
  fm4_in.car_make = shift::games::fm4::Fm4CareerSession::infer_make_from_car_media(s.car_stats.media_name);
  fm4_in.base_cr_payout = int64_t(base_cr);
  fm4_in.base_driver_xp = int64_t(xp_earned);
  fm4_in.base_affinity_xp = 1600;
  fm4_in.difficulty_bonus_pct = difficulty_cr_bonus_pct(s.sys.assists_cfg);
  fm4_in.clean_lap = clean_lap;
  (void)fm4_career_->record_world_tour_race_result(fm4_in);
  sync_shell_context(s);
  if (!s.cfg->no_save && !fm4_save_path_.empty()) (void)fm4_career_->save(fm4_save_path_, nullptr);
}

void Fm4SessionDirector::on_shell_credits_mutated(GameSession& s, const ShellStepResult& /*sres*/) {
  if (!fm4_career_ || fm4_save_path_.empty()) return;
  fm4_career_->set_credits(int64_t(s.sys.game_shell.credits()));
  if (!s.cfg->no_save) (void)fm4_career_->save(fm4_save_path_, nullptr);
  sync_shell_context(s);
}

void Fm4SessionDirector::save_session(GameSession& s) {
  if (!s.cfg->no_save && fm4_career_ && !fm4_save_path_.empty()) {
    (void)fm4_career_->save(fm4_save_path_, nullptr);
  }
}

AutovistaVehicleSpecs Fm4SessionDirector::build_autovista_specs(const GameSession& s) const {
  AutovistaVehicleSpecs sp{};
  sp.display_name = s.active_car_label;
  sp.make_name = shift::games::fm4::Fm4CareerSession::infer_make_from_car_media(s.car_stats.media_name);
  sp.year = 2012;
  sp.performance_index = 685;
  if (s.catalog) {
    std::string lookup_media = s.car_stats.media_name;
    if (lower_ascii(lookup_media).ends_with("_slod") && lookup_media.size() > 5u) {
      lookup_media.resize(lookup_media.size() - 5u);
    }
    if (const auto* cc = s.catalog->find_car_by_media(lookup_media)) {
      const std::string mk = s.resolve_make_label(cc->make_id, cc->media_name);
      if (!mk.empty()) sp.make_name = mk;
      if (cc->year > 1900) sp.year = int32_t(cc->year);
      if (cc->performance_index > 0) sp.performance_index = int32_t(cc->performance_index);
      if (cc->curb_weight > 400.0 && cc->curb_weight < 5000.0) {
        char wbuf[32];
        std::snprintf(wbuf, sizeof(wbuf), "%.0f KG", cc->curb_weight);
        sp.weight_label = wbuf;
      }
    }
  }
  sp.car_class = MultiGameShell::class_letter_for_pi(s.game_id, uint32_t(std::max(100, sp.performance_index)));
  if (sp.weight_label.empty()) sp.weight_label = "1495 KG";
  if (sp.power_label.empty()) {
    const int est_hp = std::clamp(220 + (sp.performance_index - 300), 180, 920);
    sp.power_label = std::to_string(est_hp) + " HP";
  }
  sp.is_slod = s.car_stats.is_slod;
  sp.has_hood_panel = s.car_stats.has_hood_mesh;
  sp.has_door_panels = s.car_stats.has_door_left_mesh || s.car_stats.has_door_right_mesh;
  sp.has_trunk_panel = s.car_stats.has_trunk_mesh;
  return sp;
}

void Fm4SessionDirector::sync_shell_context(GameSession& s) const {
  if (!fm4_career_) return;
  ShellContext ctx = s.sys.game_shell.context();
  ctx.fm4_world_tour_season = fm4_career_->world_tour_season();
  ctx.fm4_world_tour_max_seasons = shift::games::fm4::Fm4CareerSession::kMaxSeason;
  const std::string mk = shift::games::fm4::Fm4CareerSession::infer_make_from_car_media(s.car_stats.media_name);
  ctx.fm4_affinity_make = mk;
  if (const auto* aff = fm4_career_->manufacturer_affinity(mk)) {
    ctx.fm4_affinity_level = aff->level;
  }
  ctx.fm4_affinity_discount_pct = fm4_career_->upgrade_discount_percent(mk);
  ctx.fm4_loyalty_imported = fm4_career_->loyalty_imported();
  ctx.fm4_rivals_summary = fm4_career_->rivals_summary_text();
  s.sys.game_shell.set_context(ctx);
}

}  // namespace carview
