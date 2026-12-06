#include "launcher_state_sync.h"

#include <algorithm>
#include <system_error>

#include "launcher_game_context.h"
#include "setup/title_fingerprint.h"
#include "shift/core/string_utils.h"

namespace launcher {
namespace {

namespace fs = std::filesystem;

std::string active_id_or_fh1(const LauncherUiState& st) {
  const std::string id = shift::core::lower_ascii(st.game_library.active_game_id());
  return id.empty() ? std::string("fh1") : id;
}

fs::path active_state_dir(const LauncherUiState& st) {
  const std::string gid = active_id_or_fh1(st);
  if (gid == "fh1") return st.paths.state_dir;
  if (const auto* ge = st.game_library.find(gid);
      ge && !ge->state_root.empty() && (ge->state_root.is_absolute() || st.paths.data_root.empty())) {
    return ge->state_root;
  }
  return GameLibrary::resolve_game_state_root(st.paths, gid);
}

void save_library_if_possible(const LauncherUiState& st) {
  if (!st.paths.data_root.empty()) {
    (void)st.game_library.save(st.paths.data_root / "games_library.ini");
  }
}

}  // namespace

std::string sanitize_launcher_path(std::string_view raw) {
  std::string s(shift::core::trim_ascii(raw));
  if (s.size() >= 2 && ((s.front() == '"' && s.back() == '"') || (s.front() == '\'' && s.back() == '\''))) {
    s = s.substr(1, s.size() - 2);
  }
  return std::string(shift::core::trim_ascii(s));
}

fs::path active_mods_dir(const LauncherUiState& st) {
  const std::string gid = active_id_or_fh1(st);
  if (gid == "fh1") return st.paths.mods_dir;
  return active_state_dir(st) / "mods";
}

void commit_dirty_setup_fields(LauncherUiState& st) {
  const std::string gid = active_id_or_fh1(st);
  st.disc_path_input = sanitize_launcher_path(st.disc_path_input);
  st.companion_path_input = sanitize_launcher_path(st.companion_path_input);
  const std::string cleaned_state = sanitize_launcher_path(st.state_path_input);
  if (cleaned_state != active_state_dir(st).string()) {
    handle_state_root_selected(st, cleaned_state, /*switch_to_setup=*/false);
  }
  if (gid != "fh1") {
    if (auto* ge = st.game_library.find(gid)) {
      const fs::path comp(st.companion_path_input);
      const bool changed =
          (gid == "fh2" && ge->tu_path != comp) || ((gid == "fm3" || gid == "fm4") && ge->disc2_path != comp);
      if (gid == "fh2")
        ge->tu_path = comp;
      else if (gid == "fm3" || gid == "fm4")
        ge->disc2_path = comp;
      if (changed) save_library_if_possible(st);
    }
  }
}

void sync_ui_state_for_active_game(LauncherUiState& st) {
  const std::string gid = active_id_or_fh1(st);
  const auto* ge = st.game_library.find(gid);
  const fs::path eff_state = active_state_dir(st);

  if (gid == "fh1") {
    st.disc_path_input = !st.play_cfg.game_root.empty() ? st.play_cfg.game_root.string()
                                                        : (ge ? ge->disc1_path.string() : std::string{});
    st.state_path_input = st.paths.state_dir.string();
    st.companion_path_input.clear();
  } else {
    if (gid == "fh2") {
      if (auto* mut_ge = st.game_library.find("fh2");
          mut_ge && !mut_ge->tu_path.empty() && !is_supported_title_update_path(mut_ge->tu_path)) {
        const auto res = resolve_nested_game_source("fh2", mut_ge->disc1_path);
        mut_ge->tu_path = is_supported_title_update_path(res.auto_companion) ? res.auto_companion : fs::path{};
        save_library_if_possible(st);
        ge = mut_ge;
      }
    }
    st.disc_path_input = ge ? ge->disc1_path.string() : std::string{};
    st.state_path_input = eff_state.string();
    if (ge) {
      st.companion_path_input = (gid == "fh2") ? ge->tu_path.string() : ge->disc2_path.string();
    } else {
      st.companion_path_input.clear();
    }
  }

  if (ge && !ge->default_car.empty()) {
    st.launch_car = ge->default_car;
  }

  const auto extract_dir = resolve_iso_extract_dir(st.paths, st.paths.play_dir, eff_state);
  st.disc_check = verify_game_disc_source(gid, st.disc_path_input, st.companion_path_input, extract_dir);
  st.content_status = scan_game_content_status(ge, st.paths);

  const fs::path mods_root = (gid == "fh1") ? st.paths.mods_dir : (eff_state / "mods");
  st.mods = scan_mods(mods_root);
  st.save_iso = evaluate_save_isolation(st.mods);
  if (st.selected_mod >= int(st.mods.size())) st.selected_mod = std::max(0, int(st.mods.size()) - 1);

  if (!st.setup_progress.running) {
    st.setup_progress = SetupProgress{};
    if (ge && ge->installed) {
      st.setup_progress.finished = true;
      st.setup_progress.success = true;
      st.setup_progress.fraction = 1.0f;
      st.setup_progress.stage_label = "Ready — " + ge->display_name + " configured";
    }
  }
}

void handle_disc_source_selected(LauncherUiState& st, const fs::path& p, bool switch_to_setup) {
  std::string gid = active_id_or_fh1(st);
  st.disc_path_input = sanitize_launcher_path(p.string());
  const auto resolved = resolve_nested_game_source(gid, st.disc_path_input);
  const fs::path probe_root = resolved.disc_root.empty() ? fs::path(st.disc_path_input) : resolved.disc_root;

  // Auto-switch only if the user selected a clearly valid disc belonging to another title.
  const auto fp = is_iso_image_path(probe_root) ? setup::fingerprint_iso_path(probe_root)
                                                : setup::fingerprint_directory(probe_root);
  if (fp.valid && !fp.game_id.empty() && fp.game_id != gid && st.game_library.select_game(fp.game_id)) {
    gid = fp.game_id;
    const auto re_res = resolve_nested_game_source(gid, st.disc_path_input);
    st.state_path_input = active_state_dir(st).string();
    if (gid != "fh1" && !re_res.auto_companion.empty()) {
      st.companion_path_input = re_res.auto_companion.string();
    } else if (gid == "fh1") {
      st.companion_path_input.clear();
    }
  } else if (gid != "fh1" && st.companion_path_input.empty() && !resolved.auto_companion.empty()) {
    st.companion_path_input = resolved.auto_companion.string();
  }

  const auto extract_dir = resolve_iso_extract_dir(st.paths, st.paths.play_dir, active_state_dir(st));
  st.disc_check = verify_game_disc_source(gid, st.disc_path_input, st.companion_path_input, extract_dir);
  if (st.disc_check.valid && gid != "fh1") {
    SetupProgress tmp_prog;
    apply_non_fh1_game_setup(st.game_library, st.paths, gid, st.disc_path_input, st.state_path_input,
                             st.companion_path_input, tmp_prog, st.disc_check, st.banner_notice);
    if (!st.disc_check.resolved_root.empty()) st.disc_path_input = st.disc_check.resolved_root.string();
    st.setup_progress = std::move(tmp_prog);
    st.content_status = scan_game_content_status(st.game_library.find(gid), st.paths);
  } else if (st.disc_check.valid && gid == "fh1") {
    if (!st.game_library.configure_source("fh1", st.disc_path_input).empty()) save_library_if_possible(st);
    st.banner_notice = st.disc_check.summary;
  } else {
    st.banner_notice = st.disc_check.summary;
  }
  if (switch_to_setup) st.active_tab = LauncherTab::kSetup;
}

void handle_state_root_selected(LauncherUiState& st, const fs::path& p, bool switch_to_setup) {
  const std::string gid = active_id_or_fh1(st);
  const std::string cleaned = sanitize_launcher_path(p.string());
  const fs::path default_state = GameLibrary::resolve_game_state_root(st.paths, gid);
  const fs::path chosen = cleaned.empty() ? default_state : fs::path(cleaned);
  st.state_path_input = chosen.string();

  if (gid == "fh1") {
    const fs::path fh1_def = st.paths.data_root.empty() ? fs::path{} : (st.paths.data_root / "state");
    const bool is_def = (!fh1_def.empty() && chosen == fh1_def);
    st.paths.state_dir = chosen;
    save_state_root_setting(st.paths.settings_file, is_def ? fs::path{} : st.paths.state_dir);
    if (!st.play_cfg.game_root.empty()) {
      write_play_config(st.paths.play_dir, st.play_cfg.game_root, is_def ? fs::path{} : st.paths.state_dir);
      st.play_cfg.state_root = is_def ? fs::path{} : st.paths.state_dir;
    }
  } else if (auto* ge = st.game_library.find(gid)) {
    ge->state_root = chosen;
    save_library_if_possible(st);
  }

  st.content_status = scan_game_content_status(st.game_library.find(gid), st.paths);
  st.banner_notice = "State folder set to " + chosen.string();
  if (!st.disc_path_input.empty()) {
    const auto extract_dir = resolve_iso_extract_dir(st.paths, st.paths.play_dir, chosen);
    st.disc_check = verify_game_disc_source(gid, st.disc_path_input, st.companion_path_input, extract_dir);
  }
  if (switch_to_setup) st.active_tab = LauncherTab::kSetup;
}

void handle_companion_path_selected(LauncherUiState& st, const fs::path& p, bool switch_to_setup) {
  const std::string gid = active_id_or_fh1(st);
  st.companion_path_input = sanitize_launcher_path(p.string());
  if (auto* ge = st.game_library.find(gid)) {
    if (gid == "fh2")
      ge->tu_path = st.companion_path_input;
    else if (gid == "fm3" || gid == "fm4")
      ge->disc2_path = st.companion_path_input;
    save_library_if_possible(st);
  }
  const auto extract_dir = resolve_iso_extract_dir(st.paths, st.paths.play_dir, active_state_dir(st));
  st.disc_check = verify_game_disc_source(gid, st.disc_path_input, st.companion_path_input, extract_dir);
  st.content_status = scan_game_content_status(st.game_library.find(gid), st.paths);
  const std::string lbl = game_companion_label(gid);
  st.banner_notice = st.companion_path_input.empty()
                         ? ("Cleared " + (lbl.empty() ? std::string("companion") : lbl) + " path.")
                         : ((lbl.empty() ? std::string("Companion") : lbl) + " set to " + st.companion_path_input);
  if (switch_to_setup) st.active_tab = LauncherTab::kSetup;
}

void handle_setup_verify(LauncherUiState& st) {
  commit_dirty_setup_fields(st);
  const std::string gid = active_id_or_fh1(st);
  if (gid != "fh1" && st.companion_path_input.empty()) {
    const auto resolved = resolve_nested_game_source(gid, st.disc_path_input);
    if (!resolved.auto_companion.empty()) st.companion_path_input = resolved.auto_companion.string();
  }
  const auto extract_dir = resolve_iso_extract_dir(st.paths, st.paths.play_dir, active_state_dir(st));
  st.disc_check = verify_game_disc_source(gid, st.disc_path_input, st.companion_path_input, extract_dir);
  st.banner_notice = st.disc_check.summary;
}

bool handle_setup_run(LauncherUiState& st, SetupRunner& setup_runner) {
  commit_dirty_setup_fields(st);
  const std::string gid = active_id_or_fh1(st);
  if (gid != "fh1") {
    const auto resolved = resolve_nested_game_source(gid, st.disc_path_input);
    if (st.companion_path_input.empty() && !resolved.auto_companion.empty()) {
      st.companion_path_input = resolved.auto_companion.string();
    }
    if (apply_non_fh1_game_setup(st.game_library, st.paths, gid, st.disc_path_input, st.state_path_input,
                                 st.companion_path_input, st.setup_progress, st.disc_check, st.banner_notice)) {
      if (!st.disc_check.resolved_root.empty()) st.disc_path_input = st.disc_check.resolved_root.string();
      st.content_status = scan_game_content_status(st.game_library.find(gid), st.paths);
    }
    return false;
  }
  SetupOptions sopts;
  sopts.game_root = st.disc_path_input;
  sopts.state_root = st.paths.state_dir;
  sopts.play_dir = st.paths.play_dir;
  sopts.all_sounds = st.setup_all_sounds;
  sopts.build_index = st.setup_build_index;
  if (!setup_runner.start(st.paths, sopts)) {
    st.banner_notice = "Setup is already running.";
    return false;
  }
  return true;
}

}  // namespace launcher
