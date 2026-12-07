#include "titles/fm3/fm3_director.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>

#include "runtime/game_session.h"
#include "ui.h"

namespace carview {

namespace fs = std::filesystem;

TitleSessionCaps Fm3SessionDirector::caps() const {
  TitleSessionCaps c{};
  c.badge = "FM3";
  c.hud_accent_rgba = ui::rgba(220, 44, 40, 255);
  c.default_showroom_room = "UITrack";
  c.supports_tuning = true;
  c.load_disc_surface_xml = true;
  c.max_distinct_rivals = 7u;
  return c;
}

bool Fm3SessionDirector::mount_and_open_catalog(GameSession& s, int& out_exit_code) {
  if (s.game_root.empty()) {
    if (const char* env_root = std::getenv("SHIFT_FM3_ROOT"); env_root && *env_root) {
      s.game_root = env_root;
    }
  }
  if (s.game_root.empty()) {
    std::fprintf(stderr, "carview: --game %s requires --game-dir <disc-dir-or-iso>\n", s.game_id.c_str());
    out_exit_code = 2;
    return false;
  }

  fs::path disc2_root = s.cfg->disc2_path;
  if (disc2_root.empty()) {
    if (const char* env_d2 = std::getenv("SHIFT_FM3_DISC2"); env_d2 && *env_d2) disc2_root = env_d2;
  }
  const fs::path* d2_ptr = disc2_root.empty() ? nullptr : &disc2_root;
  std::string err;
  if (!fm3_mod_.mount_content(s.vfs, s.game_root, d2_ptr, &s.cfg->resolved_state_paths.root, &err)) {
    std::fprintf(stderr, "carview(fm3): mount failed: %s\n", err.c_str());
    out_exit_code = 1;
    return false;
  }
  if (d2_ptr) {
    std::printf("[FM3] disc2: mounted STFS overlay (%s)\n", disc2_root.filename().string().c_str());
  }

  auto sql_cat = fm3_mod_.open_catalog(s.vfs, &err);
  if (!sql_cat) {
    std::fprintf(stderr, "carview(fm3): catalog load failed: %s\n", err.c_str());
    out_exit_code = 1;
    return false;
  }
  s.catalog = std::move(sql_cat);
  return true;
}

bool Fm3SessionDirector::open_world_backend(GameSession& s, int& out_exit_code) {
  std::string requested_world;
  if (!s.cfg->world_dir.empty()) {
    requested_world = s.cfg->world_dir.filename().string();
    if (requested_world.empty()) requested_world = s.cfg->world_dir.string();
  }
  const std::string track_name =
      s.showroom_mode ? s.showroom_room : (requested_world.empty() ? s.default_world : requested_world);
  const auto manifest =
      s.showroom_mode ? fm3_mod_.showroom_manifest(track_name) : fm3_mod_.circuit_manifest(track_name, "ribbon_00");
  std::string err;
  if (!s.open_circuit_track(manifest, track_name, /*allow_collision_fallback=*/false, err)) {
    std::fprintf(stderr, "carview(fm3): track '%s' load failed: %s\n", track_name.c_str(), err.c_str());
    out_exit_code = 1;
    return false;
  }
  return true;
}

std::vector<std::string> Fm3SessionDirector::discover_hot_swap_tracks(const GameSession& /*s*/) const {
  return {"LagunaSeca", "MapleValley", "LeMans", "Tsukuba", "FujimiKaido"};
}

void Fm3SessionDirector::on_world_and_grid_ready(GameSession& s) {
  if (s.showroom_mode) return;
  const fs::path& base_state_root = s.base_state_root;
  fm3_session_ = std::make_unique<shift::games::fm3::Fm3MotorsportSession>();
  std::string serr;
  if (!fm3_session_->init(s.vfs, base_state_root, &serr)) {
    fm3_session_.reset();
    return;
  }
  if (s.sys.mlp_provider) {
    using Fm3Mode = shift::games::fm3::Fm3RaceMode;
    Fm3Mode fm3_mode = Fm3Mode::kCircuitRace;
    if (s.mode_lo == "drag")
      fm3_mode = Fm3Mode::kDrag;
    else if (s.mode_lo == "drift")
      fm3_mode = Fm3Mode::kDrift;
    else if (s.mode_lo == "timetrial" || s.mode_lo == "hotlap")
      fm3_mode = Fm3Mode::kTimeTrial;
    else if (s.mode_lo == "p2p" || s.mode_lo == "pointtopoint")
      fm3_mode = Fm3Mode::kPointToPoint;
    else if (s.mode_lo == "multiclass")
      fm3_mode = Fm3Mode::kMultiClass;
    else if (s.mode_lo == "freeplay")
      fm3_mode = Fm3Mode::kFreePlay;
    shift::games::fm3::Fm3RaceConfig rcfg{};
    rcfg.total_laps = 3;
    rcfg.grid_size = s.total_cars;
    (void)fm3_session_->start_mode(fm3_mode, *s.sys.mlp_provider, rcfg);
  }
  const std::string fm3_sum = fm3_session_->hud_summary();
  std::printf("[%s] career: %s (events=%zu, calendar_days=%zu)\n", s.badge.c_str(), fm3_sum.c_str(),
              fm3_session_->catalog().events().size(), fm3_session_->calendar().days.size());
}

void Fm3SessionDirector::get_initial_shell_progression(const GameSession& /*s*/, uint64_t& start_cr, uint32_t& start_lv,
                                                       uint64_t& start_xp) const {
  if (!fm3_session_) return;
  start_cr = std::max<uint64_t>(start_cr, uint64_t(std::max<int64_t>(0, fm3_session_->progression().credits())));
  start_lv = std::max<uint32_t>(1u, uint32_t(std::max(1, fm3_session_->progression().driver_level())));
  start_xp = uint64_t(std::max<int64_t>(0, fm3_session_->progression().driver_xp()));
}

std::vector<ShellEventEntry> Fm3SessionDirector::build_initial_shell_events(const GameSession& s) const {
  const std::string t_laguna = s.resolve_track_label("LagunaSeca", "Laguna Seca");
  const std::string t_maple = s.resolve_track_label("MapleValley", "Maple Valley");
  const std::string t_lemans = s.resolve_track_label("LeMans", "Le Mans");
  const std::string t_tsukuba = s.resolve_track_label("Tsukuba", "Tsukuba");
  const std::string t_fujimi = s.resolve_track_label("FujimiKaido", "Fujimi Kaido");
  return {
      {"fm3_laguna", t_laguna + " Endurance Cup", t_laguna + " - 3 Laps - Class R2", "LagunaSeca", 3, 18500, 1650,
       false},
      {"fm3_maple", t_maple + " GT Championship", t_maple + " - 3 Laps - Class A", "MapleValley", 3, 14500, 1350,
       false},
      {"fm3_lemans", t_lemans + " Prototype Cup", t_lemans + " - 2 Laps - Class R1", "LeMans", 2, 32000, 2800, false},
      {"fm3_tsukuba", t_tsukuba + " Clubman Sprint", t_tsukuba + " - 4 Laps - Class B", "Tsukuba", 4, 11000, 1150,
       false},
      {"fm3_fujimi", t_fujimi + " Mountain Touge", t_fujimi + " - Stage - Class S", "FujimiKaido", 1, 26000, 2400,
       false},
  };
}

bool Fm3SessionDirector::reload_world_or_hub(GameSession& s, std::string_view target_name, uint32_t target_laps,
                                             bool& out_success) {
  const auto manifest = fm3_mod_.circuit_manifest(std::string(target_name), "ribbon_00");
  out_success = s.reload_circuit_track(manifest, target_name, target_laps, /*allow_collision_fallback=*/false);
  if (out_success && fm3_session_ && s.sys.mlp_provider) {
    shift::games::fm3::Fm3RaceConfig fm3_rcfg{};
    fm3_rcfg.total_laps = std::max<uint32_t>(1u, target_laps);
    fm3_rcfg.grid_size = s.total_cars;
    (void)fm3_session_->start_mode(shift::games::fm3::Fm3RaceMode::kCircuitRace, *s.sys.mlp_provider, fm3_rcfg);
  }
  return true;
}

void Fm3SessionDirector::post_step_field(GameSession& s, bool /*interactive_player*/, const drive::Input& /*player_in*/,
                                         float dt_sec, const std::vector<drive::CarContactEvent>& /*car_contacts*/) {
  if (!fm3_session_ || !s.sys.mlp_provider) return;
  std::vector<drive::Vehicle*> mut_ptrs;
  mut_ptrs.reserve(s.sys.vehicles.size());
  for (auto& v : s.sys.vehicles) mut_ptrs.push_back(v.get());
  (void)fm3_session_->step(double(dt_sec), mut_ptrs, s.sys.consumables);
}

std::string Fm3SessionDirector::build_career_status(const GameSession& /*s*/) const {
  return fm3_session_ ? fm3_session_->hud_summary() : std::string{};
}

void Fm3SessionDirector::get_ui_progression(const GameSession& /*s*/, int64_t& credits, int64_t& xp, int& level) const {
  if (!fm3_session_) return;
  credits = fm3_session_->progression().credits();
  xp = fm3_session_->progression().driver_xp();
  level = fm3_session_->progression().driver_level();
}

void Fm3SessionDirector::on_post_race_award(GameSession& s, uint32_t /*finish_pos*/, uint32_t /*total_racers*/,
                                            uint64_t /*base_cr*/, uint64_t total_award_cr, uint32_t xp_earned,
                                            bool /*clean_lap*/) {
  if (!fm3_session_) return;
  fm3_session_->mutable_progression().set_credits(fm3_session_->progression().credits() + int64_t(total_award_cr));
  (void)fm3_session_->mutable_progression().add_driver_xp(int64_t(xp_earned), fm3_session_->catalog());
  if (!s.cfg->no_save) (void)fm3_session_->save(nullptr);
}

void Fm3SessionDirector::on_shell_credits_mutated(GameSession& s, const ShellStepResult& /*sres*/) {
  if (!fm3_session_) return;
  fm3_session_->mutable_progression().set_credits(int64_t(s.sys.game_shell.credits()));
  if (!s.cfg->no_save) (void)fm3_session_->save(nullptr);
}

void Fm3SessionDirector::save_session(GameSession& s) {
  if (!s.cfg->no_save && fm3_session_) {
    (void)fm3_session_->save(nullptr);
  }
}

}  // namespace carview
