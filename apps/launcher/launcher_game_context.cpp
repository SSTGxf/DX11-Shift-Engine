#include "launcher_game_context.h"

#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <system_error>
#include <vector>

#include "setup/title_fingerprint.h"
#include "shift/core/string_utils.h"

namespace launcher {
namespace {

namespace fs = std::filesystem;

std::string norm_id(std::string_view id) {
  const std::string s = shift::core::lower_ascii(id);
  return s.empty() ? std::string("fh1") : s;
}

fs::path find_child_ci(const fs::path& dir, std::string_view want_lower) {
  std::error_code ec;
  if (dir.empty() || !fs::is_directory(dir, ec)) return {};
  for (const auto& de : fs::directory_iterator(dir, ec)) {
    if (shift::core::lower_ascii(de.path().filename().string()) == want_lower) return de.path();
  }
  return {};
}

fs::path find_rel_ci(const fs::path& root, std::string_view rel) {
  fs::path cur = root;
  size_t pos = 0;
  while (pos < rel.size()) {
    size_t slash = rel.find('/', pos);
    if (slash == std::string_view::npos) slash = rel.size();
    const std::string seg = shift::core::lower_ascii(rel.substr(pos, slash - pos));
    if (!seg.empty()) {
      cur = find_child_ci(cur, seg);
      if (cur.empty()) return {};
    }
    pos = slash + 1;
  }
  return cur;
}

int count_zip_archives(const fs::path& dir) {
  std::error_code ec;
  if (dir.empty() || !fs::is_directory(dir, ec)) return 0;
  int count = 0;
  for (const auto& de : fs::directory_iterator(dir, ec)) {
    if (de.is_regular_file(ec) && shift::core::iends_with_ascii(de.path().filename().string(), ".zip")) {
      ++count;
    }
  }
  return count;
}

uint64_t file_size_or_zero(const fs::path& p) {
  std::error_code ec;
  if (p.empty() || !fs::is_regular_file(p, ec)) return 0;
  return fs::file_size(p, ec);
}

bool dir_has_any_files(const fs::path& dir) {
  std::error_code ec;
  if (dir.empty() || !fs::is_directory(dir, ec)) return false;
  auto it = fs::directory_iterator(dir, ec);
  return !ec && it != fs::directory_iterator{};
}

bool has_stfs_magic(const fs::path& p) {
  std::ifstream f(p, std::ios::binary);
  if (!f) return false;
  char magic[4]{};
  f.read(magic, 4);
  if (f.gcount() != 4) return false;
  return (magic[0] == 'C' && magic[1] == 'O' && magic[2] == 'N' && magic[3] == ' ') ||
         (magic[0] == 'P' && magic[1] == 'I' && magic[2] == 'R' && magic[3] == 'S') ||
         (magic[0] == 'L' && magic[1] == 'I' && magic[2] == 'V' && magic[3] == 'E');
}

bool is_other_forza_title_name(std::string_view lo) {
  return lo.find("fh1") != std::string_view::npos || lo.find("horizon 1") != std::string_view::npos ||
         lo.find("horizon_1") != std::string_view::npos || lo.find("4000d145") != std::string_view::npos ||
         lo.find("fm3") != std::string_view::npos || lo.find("fm4") != std::string_view::npos ||
         lo.find("motorsport") != std::string_view::npos || lo.find("fast & furious") != std::string_view::npos ||
         lo.find("fast and furious") != std::string_view::npos || lo.find("11bc0a01") != std::string_view::npos;
}

fs::path detect_sibling_companion(std::string_view gid, const fs::path& base_dir) {
  std::error_code ec;
  if (base_dir.empty() || !fs::is_directory(base_dir, ec)) return {};
  if (gid == "fh2") {
    for (const char* name : {"update", "tu2", "tu", "title_update", "titleupdate"}) {
      if (auto p = find_child_ci(base_dir, name); !p.empty() && is_supported_title_update_path(p)) return p;
    }
    fs::path best_fh2_match;
    for (const auto& de : fs::directory_iterator(base_dir, ec)) {
      const fs::path cand = de.path();
      if (!is_supported_title_update_path(cand)) continue;
      const std::string lo = shift::core::lower_ascii(cand.filename().string());
      if (is_other_forza_title_name(lo)) continue;
      if (lo.find("54fd9324") != std::string::npos) return cand;
      const bool mentions_fh2 = lo.find("horizon 2") != std::string::npos || lo.find("horizon2") != std::string::npos ||
                                lo.find("fh2") != std::string::npos || lo.find("4d530aa4") != std::string::npos;
      const bool mentions_tu = lo.find("title update") != std::string::npos || lo.find("tu2") != std::string::npos;
      if (mentions_fh2 && mentions_tu && best_fh2_match.empty()) best_fh2_match = cand;
    }
    return best_fh2_match;
  } else if (gid == "fm3" || gid == "fm4") {
    for (const char* name : {"disc2", "disc 2", "disc_2", "install_disc", "content"}) {
      if (auto p = find_child_ci(base_dir, name); !p.empty()) return p;
    }
  }
  return {};
}

std::string title_name_for(std::string_view gid) {
  if (gid == "fh2") return "Forza Horizon 2 (360)";
  if (gid == "fm3") return "Forza Motorsport 3";
  if (gid == "fm4") return "Forza Motorsport 4";
  if (gid == "demo_arcade") return "Shift Arcade Demo";
  return "Forza Horizon";
}

DiscVerification verify_non_fh1_iso(std::string_view gid, const fs::path& iso_path, const fs::path& companion_path) {
  DiscVerification res;
  res.looks_like_iso = true;
  res.resolved_root = iso_path;
  res.sufficient_space = true;

  const auto fp = setup::fingerprint_iso_path(iso_path);
  res.iso_format = fp.format_label.empty() ? "XISO" : fp.format_label;
  const bool matched_other = (fp.valid && !fp.game_id.empty() && fp.game_id != gid);
  const bool iso_ok = fp.valid && !matched_other;
  res.valid = iso_ok;

  const char* world_lbl =
      (gid == "fh2") ? "Southern Europe World (Anthem)" : (gid == "fm3" ? "FM3 Circuit Tracks" : "FM4 Circuit Tracks");
  const char* comp_lbl = (gid == "fh2") ? "Title Update (TU2)" : "Install Disc 2";
  std::error_code ec;
  const bool has_comp = !companion_path.empty() && fs::exists(companion_path, ec);

  res.items.push_back({world_lbl, "media/tracks", true, iso_ok, 0, {}});
  res.items.push_back({"Game Database (gamedb.slt)", "media/db/gamedb.slt", true, iso_ok && fp.has_gamedb, 0, {}});
  res.items.push_back({"Audio & Radio Banks", "media/audio", false, iso_ok, 0, {}});
  res.items.push_back({"UI Scenes Archive", "media/ui", false, iso_ok, 0, {}});
  res.items.push_back({comp_lbl, "", false, has_comp, file_size_or_zero(companion_path), {}});
  res.items.push_back({"Vehicle Archives (media/cars/)", "media/cars", true, iso_ok, 0, {}});

  if (matched_other) {
    res.summary = "Selected ISO appears to be " + fp.display_name + ", not " + title_name_for(gid) + ".";
  } else if (iso_ok) {
    res.summary = "Ready (" + res.iso_format +
                  " direct streaming): " + (fp.display_name.empty() ? title_name_for(gid) : fp.display_name) + ".";
  } else {
    res.summary = "Could not recognize a valid " + title_name_for(gid) + " Xbox 360 ISO at " + iso_path.string() + ".";
  }
  return res;
}

}  // namespace

ResolvedGameSource resolve_nested_game_source(std::string_view game_id, const fs::path& input_path) {
  ResolvedGameSource out;
  const std::string gid = norm_id(game_id);
  std::error_code ec;
  if (input_path.empty() || !fs::exists(input_path, ec)) return out;
  if (is_iso_image_path(input_path)) {
    out.disc_root = input_path;
    out.auto_companion = detect_sibling_companion(gid, input_path.parent_path());
    return out;
  }
  if (!fs::is_directory(input_path, ec)) return out;

  if (!find_child_ci(input_path, "media").empty()) {
    out.disc_root = input_path;
    out.auto_companion = detect_sibling_companion(gid, input_path);
    if (out.auto_companion.empty()) out.auto_companion = detect_sibling_companion(gid, input_path.parent_path());
    return out;
  }

  // Handle nested layouts such as `<lavender-mac>/game/disc/media` + `<lavender-mac>/game/update`.
  static constexpr std::array<const char*, 5> kNested = {"disc", "disc1", "disc 1", "disc_1", "game"};
  for (const char* sub : kNested) {
    const fs::path cand = find_child_ci(input_path, sub);
    if (cand.empty() || !fs::is_directory(cand, ec)) continue;
    if (!find_child_ci(cand, "media").empty()) {
      out.disc_root = cand;
      out.auto_companion = detect_sibling_companion(gid, input_path);
      return out;
    }
    if (const fs::path nested_disc = find_child_ci(cand, "disc");
        !nested_disc.empty() && !find_child_ci(nested_disc, "media").empty()) {
      out.disc_root = nested_disc;
      out.auto_companion = detect_sibling_companion(gid, cand);
      return out;
    }
  }

  out.disc_root = input_path;
  out.auto_companion = detect_sibling_companion(gid, input_path);
  return out;
}

bool is_supported_title_update_path(const fs::path& p) {
  std::error_code ec;
  if (p.empty() || !fs::exists(p, ec)) return false;
  if (fs::is_directory(p, ec)) return true;
  if (!fs::is_regular_file(p, ec)) return false;
  const std::string ext = shift::core::lower_ascii(p.extension().string());
  if (ext == ".zip") return true;
  if (ext == ".7z" || ext == ".rar" || ext == ".iso" || ext == ".xex" || ext == ".txt") return false;
  return has_stfs_magic(p);
}

DiscVerification verify_game_disc_source(std::string_view game_id, const fs::path& selected_path,
                                         const fs::path& companion_path, const fs::path& target_extract_dir) {
  const std::string gid = norm_id(game_id);
  if (gid == "fh1") {
    return verify_disc_folder(selected_path, target_extract_dir);
  }
  if (gid == "demo_arcade") {
    DiscVerification res;
    res.valid = true;
    res.summary = "Shift Arcade Demo is built in — ready to launch immediately.";
    return res;
  }
  if (selected_path.empty()) {
    DiscVerification res;
    res.summary = "Select a " + title_name_for(gid) + " .iso image or extracted disc folder containing media/.";
    return res;
  }
  std::error_code ec;
  if (!fs::exists(selected_path, ec)) {
    DiscVerification res;
    res.summary = "Path does not exist: " + selected_path.string();
    return res;
  }
  if (is_iso_image_path(selected_path)) {
    return verify_non_fh1_iso(gid, selected_path, companion_path);
  }

  const auto resolved = resolve_nested_game_source(gid, selected_path);
  const fs::path root = resolved.disc_root.empty() ? selected_path : resolved.disc_root;
  const fs::path eff_comp = !companion_path.empty() ? companion_path : resolved.auto_companion;

  DiscVerification res;
  res.resolved_root = root;
  res.sufficient_space = true;

  const fs::path media_dir = find_child_ci(root, "media");
  const fs::path db_path = find_rel_ci(root, "media/db/gamedb.slt");
  const fs::path cars_dir = find_rel_ci(root, "media/cars");
  const fs::path tracks_dir = find_rel_ci(root, "media/tracks");
  const fs::path audio_dir = find_rel_ci(root, "media/audio");
  const fs::path ui_dir = find_rel_ci(root, "media/ui");

  fs::path world_path;
  std::string world_lbl;
  std::string world_rel;
  if (gid == "fh2") {
    world_path = find_rel_ci(root, "media/tracks/anthem");
    world_lbl = "Southern Europe World (Anthem)";
    world_rel = "media/tracks/Anthem";
  } else {
    world_path = tracks_dir;
    world_lbl = (gid == "fm3") ? "FM3 Circuit Tracks (media/tracks/)" : "FM4 Circuit Tracks (media/tracks/)";
    world_rel = "media/tracks";
  }

  const bool has_world = !world_path.empty() && dir_has_any_files(world_path);
  const bool has_db = !db_path.empty() && fs::is_regular_file(db_path, ec);
  const int car_zips = count_zip_archives(cars_dir);
  const bool has_cars = car_zips > 0 || dir_has_any_files(cars_dir);
  const bool has_audio = dir_has_any_files(audio_dir);
  const bool has_ui = dir_has_any_files(ui_dir);
  const bool has_comp = !eff_comp.empty() && fs::exists(eff_comp, ec);
  res.car_archive_count = car_zips;

  const char* comp_lbl = (gid == "fh2") ? "Title Update (TU2)" : "Install Disc 2";
  res.items.push_back({world_lbl, world_rel, true, has_world, 0, {}});
  res.items.push_back(
      {"Game Database (gamedb.slt)", "media/db/gamedb.slt", true, has_db, file_size_or_zero(db_path), {}});
  res.items.push_back({"Audio & Radio Banks", "media/audio", false, has_audio, 0, {}});
  res.items.push_back({"UI4 Scenes (media/ui/)", "media/ui", false, has_ui, 0, {}});
  res.items.push_back({comp_lbl, "", false, has_comp, file_size_or_zero(eff_comp), {}});
  res.items.push_back({"Vehicle Archives (media/cars/)", "media/cars", true, has_cars, 0, {}});

  // Guard against pointing an FH1 Colorado folder at FH2/FM3/FM4 or vice versa.
  const auto fp = setup::fingerprint_directory(root);
  const bool wrong_title = (fp.valid && !fp.game_id.empty() && fp.game_id != gid);
  res.valid = has_world && has_db && has_cars && !wrong_title;

  if (wrong_title) {
    res.summary = "Detected " + fp.display_name + " under " + root.string() + " (switch game pill to " +
                  shift::core::upper_ascii(fp.game_id) + " or pick a " + title_name_for(gid) + " folder).";
  } else if (res.valid) {
    res.summary = "Verified " + title_name_for(gid) + " (" + std::to_string(car_zips) + " car archives" +
                  (has_comp ? (gid == "fh2" ? ", TU2 detected" : ", Disc 2 detected") : "") + ") — ready for Setup.";
  } else if (media_dir.empty()) {
    res.summary = "Missing required files under " + selected_path.string() + " (need " + world_rel +
                  ", media/db/gamedb.slt, media/cars/).";
  } else {
    res.summary = "Incomplete " + title_name_for(gid) + " folder under " + root.string() + " (need " + world_rel +
                  ", media/db/gamedb.slt, media/cars/).";
  }
  return res;
}

ContentStatus scan_game_content_status(const GameLibraryEntry* entry, const LauncherPaths& paths) {
  if (!entry || entry->id.empty() || entry->id == "fh1") {
    return scan_content_packages(paths.state_dir, paths.mods_dir, paths.play_dir);
  }
  ContentStatus st;
  std::error_code ec;
  const std::string& gid = entry->id;
  const fs::path sroot =
      entry->state_root.empty() ? GameLibrary::resolve_game_state_root(paths, gid) : entry->state_root;

  auto push_pkg = [&](const std::string& id, const std::string& title, const fs::path& p, const std::string& missing) {
    ContentPackage pkg;
    pkg.id = id;
    pkg.title = title;
    pkg.installed = !p.empty() && fs::exists(p, ec);
    pkg.enabled = pkg.installed;
    pkg.detail = pkg.installed ? p.string() : missing;
    st.packages.push_back(std::move(pkg));
  };

  if (gid == "fh2") {
    push_pkg("fh2_tu2", "Title Update 2 (TU2)", entry->tu_path,
             "Configure Title Update path in Setup or Import Folder");
    push_pkg("fh2_dlc", "DLC / Car Packs Directory", entry->dlc_dir, "Optional: drop STFS or select DLC folder");
    st.has_v4 = !entry->tu_path.empty() && fs::exists(entry->tu_path, ec);
  } else if (gid == "fm3" || gid == "fm4") {
    push_pkg(gid + "_disc2", "Install Disc 2 (Extra Cars & Tracks)", entry->disc2_path,
             "Configure Install Disc 2 in Setup");
    push_pkg(gid + "_tu", "Title Update", entry->tu_path, "Optional: select Title Update package or folder");
    push_pkg(gid + "_dlc", "DLC / Track Packs Directory", entry->dlc_dir, "Optional: select DLC folder");
  }

  ContentPackage prof_pkg;
  prof_pkg.id = gid + "_profile";
  prof_pkg.title = "Xbox 360 Retail Profile";
  prof_pkg.installed = entry->profile_imported;
  prof_pkg.enabled = entry->profile_imported;
  prof_pkg.detail = entry->effective_profile_status();
  st.packages.push_back(std::move(prof_pkg));

  int mounted = 0;
  for (const auto& p : st.packages) {
    if (p.installed) ++mounted;
  }
  st.dlc_installed_count = mounted;
  st.notice = entry->display_name + ": " + std::to_string(mounted) + " of " + std::to_string(st.packages.size()) +
              " companion items configured (state: " + sroot.string() + ").";
  return st;
}

bool apply_non_fh1_game_setup(GameLibrary& lib, const LauncherPaths& paths, std::string_view game_id,
                              const fs::path& disc_input, const fs::path& state_input, const fs::path& companion_input,
                              SetupProgress& out_progress, DiscVerification& out_check, std::string& out_notice) {
  const std::string gid = norm_id(game_id);
  out_progress = SetupProgress{};
  out_progress.stage_count = 3;
  out_progress.log_lines.push_back("Starting setup for " + title_name_for(gid) + "...");

  const auto resolved = resolve_nested_game_source(gid, disc_input);
  const fs::path eff_comp = !companion_input.empty() ? companion_input : resolved.auto_companion;
  out_check = verify_game_disc_source(gid, disc_input, eff_comp);
  out_progress.log_lines.push_back("Source check: " + out_check.summary);

  if (!out_check.valid) {
    out_progress.finished = true;
    out_progress.success = false;
    out_progress.stage_index = 1;
    out_progress.fraction = 0.33f;
    out_progress.stage_label = "Verification failed";
    out_progress.error_text = out_check.summary;
    out_notice = out_check.summary;
    return false;
  }

  const fs::path final_disc = out_check.resolved_root.empty() ? disc_input : out_check.resolved_root;
  const fs::path final_state = state_input.empty() ? GameLibrary::resolve_game_state_root(paths, gid) : state_input;

  std::error_code ec;
  fs::create_directories(final_state, ec);
  if (ec) {
    out_progress.finished = true;
    out_progress.success = false;
    out_progress.stage_label = "Failed to create state folder";
    out_progress.error_text = "Could not create " + final_state.string() + ": " + ec.message();
    out_progress.log_lines.push_back("ERROR: " + out_progress.error_text);
    out_notice = out_progress.error_text;
    return false;
  }

  auto* entry = lib.find(gid);
  if (!entry) {
    out_progress.finished = true;
    out_progress.success = false;
    out_progress.stage_label = "Unknown title";
    out_notice = "Unknown game id: " + gid;
    return false;
  }

  entry->disc1_path = final_disc;
  entry->state_root = final_state;
  if (gid == "fh2") {
    entry->tu_path = eff_comp;
  } else if (gid == "fm3" || gid == "fm4") {
    entry->disc2_path = eff_comp;
  }
  entry->installed = true;
  entry->detected_summary = out_check.summary;

  out_progress.log_lines.push_back("Game root:  " + final_disc.string());
  out_progress.log_lines.push_back("State root: " + final_state.string());
  if (!eff_comp.empty()) {
    out_progress.log_lines.push_back((gid == "fh2" ? "Title Update: " : "Install Disc 2: ") + eff_comp.string());
  }

  if (!paths.data_root.empty()) {
    std::string serr;
    if (lib.save(paths.data_root / "games_library.ini", &serr)) {
      out_progress.log_lines.push_back("Saved " + (paths.data_root / "games_library.ini").string());
    } else if (!serr.empty()) {
      out_progress.log_lines.push_back("Warning: failed to save games_library.ini: " + serr);
    }
  }

  out_progress.finished = true;
  out_progress.success = true;
  out_progress.stage_index = 3;
  out_progress.fraction = 1.0f;
  out_progress.stage_label = "Setup complete — " + entry->display_name + " ready to play";
  out_notice = entry->display_name + " configured and ready to play.";
  return true;
}

std::string game_page_header(const GameLibrary& lib, std::string_view page_name) {
  if (const auto* ge = lib.active_entry()) {
    return std::string(page_name) + "  \xE2\x80\x94  " + ge->display_name;
  }
  return std::string(page_name);
}

std::string game_companion_label(std::string_view game_id) {
  const std::string gid = norm_id(game_id);
  if (gid == "fh2") return "Title Update";
  if (gid == "fm3" || gid == "fm4") return "Install Disc 2";
  return {};
}

std::string game_companion_placeholder(std::string_view game_id) {
  const std::string gid = norm_id(game_id);
  if (gid == "fh2") return "Optional: TU2 update folder, .zip, or STFS (auto-detected if sibling update/ exists)";
  if (gid == "fm3" || gid == "fm4") return "Optional: Install Disc 2 .iso or extracted folder for extra cars & tracks";
  return {};
}

std::string game_saves_import_heading(std::string_view game_id) {
  const std::string gid = norm_id(game_id);
  if (gid == "fh2") return "Import Xbox 360 Profile (Forza Horizon 2 / Lavender-Shift)";
  if (gid == "fm3") return "Import Xbox 360 Profile (Forza Motorsport 3)";
  if (gid == "fm4") return "Import Xbox 360 Profile (Forza Motorsport 4)";
  return "Import from PinyonShift / Horizon 1";
}

std::string game_content_footer_hint(std::string_view game_id) {
  const std::string gid = norm_id(game_id);
  if (gid == "fh2") {
    return "Configure Title Update 2 (TU2) in Setup or drop Xbox 360 STFS DLC packages here.";
  }
  if (gid == "fm3" || gid == "fm4") {
    return "Configure Install Disc 2 in Setup or drop Xbox 360 STFS car/track DLC packages here.";
  }
  return "Drag and drop Xbox 360 STFS packages (CON / LIVE / PIRS) for Title Update v4, Rally, 1000 Club, or DLC — or "
         "click Import STFS.";
}

std::string game_setup_mode_summary(std::string_view game_id, const DiscVerification& check) {
  const std::string gid = norm_id(game_id);
  if (gid == "fh1") {
    return "Direct-from-disc streaming \xE2\x80\x94 no 5.6 GB car bake required";
  }
  if (check.looks_like_iso) {
    return "Direct-from-ISO streaming for " + title_name_for(gid) + " \xE2\x80\x94 no extraction required";
  }
  return "Direct-from-disc streaming for " + title_name_for(gid) + " \xE2\x80\x94 isolated state under games/" + gid;
}

void summarize_active_game_sidebar_status(const GameLibrary& lib, const PlayConfig& fh1_play, bool& out_ready,
                                          std::string& out_title, std::string& out_sub) {
  int ready_titles = 0;
  const int show_games = std::min<int>(4, int(lib.entries().size()));
  for (int i = 0; i < show_games; ++i) {
    const auto& e = lib.entries()[size_t(i)];
    if (e.installed || (e.id == "fh1" && fh1_play.is_ready())) ++ready_titles;
  }
  const auto* active = lib.active_entry();
  if (active) {
    out_ready = active->installed || (active->id == "fh1" && fh1_play.is_ready());
    out_title = active->badge + (out_ready ? "  \xC2\xB7  Ready" : "  \xC2\xB7  Setup needed");
  } else {
    out_ready = fh1_play.is_ready() || ready_titles > 0;
    out_title = out_ready ? "Game ready" : "Setup required";
  }
  out_sub = std::to_string(ready_titles) + " / " + std::to_string(show_games) + " titles ready";
}

}  // namespace launcher
