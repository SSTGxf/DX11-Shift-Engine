#include "game_library.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <set>
#include <sstream>

#include "setup/stfs.h"
#include "setup/stream_reader.h"
#include "setup/title_fingerprint.h"

namespace launcher {
namespace {

namespace fs = std::filesystem;

std::string lower_ascii(std::string_view s) {
  std::string out(s);
  for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return out;
}

std::string trim(std::string_view s) {
  size_t b = 0;
  while (b < s.size() && std::isspace(static_cast<unsigned char>(s[b]))) ++b;
  size_t e = s.size();
  while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) --e;
  return std::string(s.substr(b, e - b));
}

bool is_alnum_ascii(char c) {
  return std::isalnum(static_cast<unsigned char>(c)) != 0;
}

bool has_token(std::string_view lower_text, std::string_view tok) {
  if (tok.empty() || lower_text.size() < tok.size()) return false;
  size_t pos = 0;
  while ((pos = lower_text.find(tok, pos)) != std::string_view::npos) {
    const bool left_ok = (pos == 0) || !is_alnum_ascii(lower_text[pos - 1]);
    const size_t end = pos + tok.size();
    const bool right_ok = (end == lower_text.size()) || !is_alnum_ascii(lower_text[end]);
    if (left_ok && right_ok) return true;
    pos += 1;
  }
  return false;
}

std::string map_detected_title_to_game_id(setup::DetectedTitle t) {
  switch (t) {
    case setup::DetectedTitle::kFh1: return "fh1";
    case setup::DetectedTitle::kFh2:
    case setup::DetectedTitle::kFh2FastFurious: return "fh2";
    case setup::DetectedTitle::kFm3Disc1:
    case setup::DetectedTitle::kFm3Disc2: return "fm3";
    case setup::DetectedTitle::kFm4Disc1:
    case setup::DetectedTitle::kFm4Disc2: return "fm4";
    default: return {};
  }
}

bool is_detected_disc2(setup::DetectedTitle t) {
  return t == setup::DetectedTitle::kFm3Disc2 || t == setup::DetectedTitle::kFm4Disc2;
}

std::string map_title_id_to_game_id(uint32_t title_id) {
  switch (title_id) {
    case setup::stfs::kFh1TitleId: return "fh1";
    case setup::stfs::kFh2TitleId:
    case setup::stfs::kFh2FastFuriousTitleId: return "fh2";
    case setup::stfs::kFm3TitleId: return "fm3";
    case setup::stfs::kFm4TitleId: return "fm4";
    default: return {};
  }
}

std::string infer_game_id_from_path(std::string_view lower_path) {
  // Check exact Xbox 360 Title IDs first.
  if (lower_path.find("4d5309c9") != std::string_view::npos) return "fh1";
  if (lower_path.find("4d530aa4") != std::string_view::npos ||
      lower_path.find("4d530abe") != std::string_view::npos) {
    return "fh2";
  }
  if (lower_path.find("4d53084d") != std::string_view::npos) return "fm3";
  if (lower_path.find("4d530910") != std::string_view::npos) return "fm4";

  // Check FH2 before FH1 so "forza horizon 2" never matches "forza horizon".
  if (has_token(lower_path, "fh2") || lower_path.find("horizon 2") != std::string_view::npos ||
      lower_path.find("horizon2") != std::string_view::npos ||
      lower_path.find("horizon_2") != std::string_view::npos ||
      lower_path.find("horizon-2") != std::string_view::npos) {
    return "fh2";
  }
  if (has_token(lower_path, "fm4") || lower_path.find("motorsport 4") != std::string_view::npos ||
      lower_path.find("motorsport4") != std::string_view::npos ||
      lower_path.find("motorsport_4") != std::string_view::npos ||
      lower_path.find("motorsport-4") != std::string_view::npos ||
      lower_path.find("forza 4") != std::string_view::npos || lower_path.find("forza4") != std::string_view::npos) {
    return "fm4";
  }
  if (has_token(lower_path, "fm3") || lower_path.find("motorsport 3") != std::string_view::npos ||
      lower_path.find("motorsport3") != std::string_view::npos ||
      lower_path.find("motorsport_3") != std::string_view::npos ||
      lower_path.find("motorsport-3") != std::string_view::npos ||
      lower_path.find("forza 3") != std::string_view::npos || lower_path.find("forza3") != std::string_view::npos) {
    return "fm3";
  }
  if (has_token(lower_path, "fh1") || lower_path.find("horizon 1") != std::string_view::npos ||
      lower_path.find("horizon1") != std::string_view::npos ||
      lower_path.find("horizon_1") != std::string_view::npos ||
      lower_path.find("horizon-1") != std::string_view::npos ||
      lower_path.find("forza horizon") != std::string_view::npos ||
      lower_path.find("forzahorizon") != std::string_view::npos) {
    return "fh1";
  }
  return {};
}

bool is_disc2_hint(std::string_view lower_text) {
  return has_token(lower_text, "disc2") || has_token(lower_text, "d2") ||
         lower_text.find("disc 2") != std::string_view::npos ||
         lower_text.find("disc_2") != std::string_view::npos ||
         lower_text.find("disc-2") != std::string_view::npos ||
         lower_text.find("install disc") != std::string_view::npos ||
         lower_text.find("content disc") != std::string_view::npos;
}

bool is_tu_hint(std::string_view lower_text) {
  return has_token(lower_text, "tu") || has_token(lower_text, "tu1") || has_token(lower_text, "tu2") ||
         has_token(lower_text, "tu3") || has_token(lower_text, "tu4") || has_token(lower_text, "tu5") ||
         lower_text.find("title_update") != std::string_view::npos ||
         lower_text.find("title-update") != std::string_view::npos ||
         lower_text.find("titleupdate") != std::string_view::npos ||
         lower_text.find("title update") != std::string_view::npos ||
         lower_text.find("000b0000") != std::string_view::npos;
}

bool is_dlc_hint(std::string_view lower_text) {
  return has_token(lower_text, "dlc") || lower_text.find("dlc_pack") != std::string_view::npos ||
         lower_text.find("dlcpack") != std::string_view::npos ||
         lower_text.find("car_pack") != std::string_view::npos ||
         lower_text.find("carpack") != std::string_view::npos;
}

std::string normalize_path_key(const fs::path& p) {
  std::error_code ec;
  fs::path n = fs::weakly_canonical(p, ec);
  if (ec || n.empty()) n = p.lexically_normal();
  std::string s = lower_ascii(n.generic_string());
  while (s.size() > 1 && s.back() == '/') s.pop_back();
  return s;
}

bool path_is_within(const fs::path& child, const fs::path& parent) {
  if (child.empty() || parent.empty()) return false;
  const std::string c = normalize_path_key(child);
  const std::string p = normalize_path_key(parent);
  if (c == p) return true;
  return c.size() > p.size() && c.rfind(p, 0) == 0 && c[p.size()] == '/';
}

bool find_direct_child_ci(const fs::path& dir, std::string_view target_lower, fs::path* out_path = nullptr) {
  std::error_code ec;
  if (!fs::is_directory(dir, ec)) return false;
  for (const auto& entry : fs::directory_iterator(dir, fs::directory_options::skip_permission_denied, ec)) {
    if (lower_ascii(entry.path().filename().string()) == target_lower) {
      if (out_path) *out_path = entry.path();
      return true;
    }
  }
  return false;
}

bool dir_has_direct_disc1_layout(const fs::path& dir) {
  std::error_code ec;
  fs::path child;
  if (find_direct_child_ci(dir, "default.xex", &child) && fs::is_regular_file(child, ec)) return true;
  fs::path media_dir;
  if (find_direct_child_ci(dir, "media", &media_dir) && fs::is_directory(media_dir, ec)) {
    fs::path db_dir;
    if (find_direct_child_ci(media_dir, "db", &db_dir) && fs::is_directory(db_dir, ec)) {
      fs::path gamedb;
      if (find_direct_child_ci(db_dir, "gamedb.slt", &gamedb) && fs::is_regular_file(gamedb, ec)) return true;
    }
  }
  return false;
}

bool dir_has_direct_content_install_layout(const fs::path& dir, std::string* out_tid_game_id = nullptr) {
  std::error_code ec;
  fs::path content_dir;
  if (!find_direct_child_ci(dir, "content", &content_dir) || !fs::is_directory(content_dir, ec)) return false;
  fs::path zeros_dir;
  if (!find_direct_child_ci(content_dir, "0000000000000000", &zeros_dir) || !fs::is_directory(zeros_dir, ec)) {
    return false;
  }
  for (const auto& tid_entry : fs::directory_iterator(zeros_dir, fs::directory_options::skip_permission_denied, ec)) {
    if (!tid_entry.is_directory(ec)) continue;
    const std::string tid = lower_ascii(tid_entry.path().filename().string());
    const std::string gid = infer_game_id_from_path(tid);
    if (gid.empty()) continue;
    fs::path mkt_dir;
    if (find_direct_child_ci(tid_entry.path(), "00000002", &mkt_dir) && fs::is_directory(mkt_dir, ec)) {
      if (out_tid_game_id) *out_tid_game_id = gid;
      return true;
    }
  }
  return false;
}

bool dir_has_any_files(const fs::path& dir) {
  std::error_code ec;
  if (!fs::is_directory(dir, ec)) return false;
  for (auto it = fs::recursive_directory_iterator(dir, fs::directory_options::skip_permission_denied, ec);
       !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
    if (it.depth() > 3) {
      it.disable_recursion_pending();
      continue;
    }
    std::error_code fec;
    if (it->is_regular_file(fec)) return true;
  }
  return false;
}

bool is_zip_path(const fs::path& p) {
  return lower_ascii(p.extension().string()) == ".zip";
}

bool is_internal_game_subdir_name(std::string_view lower_name) {
  return lower_name == "media" || lower_name == "cars" || lower_name == "tracks" || lower_name == "audio" ||
         lower_name == "shaders" || lower_name == "textures" || lower_name == "db" || lower_name == "ui";
}

}  // namespace

GameEntry GameLibraryEntry::to_game_entry() const {
  GameEntry ge;
  ge.id = id;
  ge.badge = badge;
  ge.display_name = display_name;
  ge.disc1_path = disc1_path;
  ge.disc2_path = disc2_path;
  ge.tu_path = tu_path;
  ge.dlc_dir = dlc_dir;
  ge.state_root = state_root;
  ge.default_world = default_world;
  ge.default_car = default_car;
  ge.installed = installed;
  ge.profile_imported = profile_imported;
  ge.profile_import_label = effective_profile_status();
  return ge;
}

GameLibrary::GameLibrary() { init_defaults(LauncherPaths{}); }

void GameLibrary::init_defaults(const LauncherPaths& paths) {
  entries_.clear();
  active_id_ = "fh1";

  auto make_entry = [&](std::string id, std::string badge, std::string display_name, int year, std::string mode_label,
                        uint32_t accent, bool direct_iso, bool disc2, std::string def_world, std::string def_car,
                        std::string summary, bool inst) {
    GameLibraryEntry e;
    e.id = std::move(id);
    e.badge = std::move(badge);
    e.display_name = std::move(display_name);
    e.release_year = year;
    e.world_mode_label = std::move(mode_label);
    e.accent_rgba = accent;
    e.supports_direct_iso = direct_iso;
    e.supports_disc2 = disc2;
    e.default_world = std::move(def_world);
    e.default_car = std::move(def_car);
    e.state_root = resolve_game_state_root(paths, e.id);
    e.detected_summary = std::move(summary);
    e.installed = inst;
    e.profile_imported = false;
    e.profile_import_label = "Not Imported";
    entries_.push_back(std::move(e));
  };

  make_entry("fh1", "FH1", "Forza Horizon", 2012, "Open World", 0xE8195EFFu, true, false, "colorado",
             "NIS_SkylineGTRVSpecII_02", {}, false);
  make_entry("fh2", "FH2", "Forza Horizon 2 (360)", 2014, "Open World", 0xF69818FFu, true, false, "Anthem",
             "FER_250GTO_64", {}, false);
  make_entry("fm3", "FM3", "Forza Motorsport 3", 2009, "Circuit", 0xDC2C28FFu, true, true, "LagunaSeca",
             "PEU_206RC_04", {}, false);
  make_entry("fm4", "FM4", "Forza Motorsport 4", 2011, "Circuit", 0x3288F0FFu, true, true, "BerneseAlps", "", {},
             false);
  make_entry("demo_arcade", "ARC", "Shift Arcade Demo", 2026, "Synthetic", 0x3FB96BFFu, false, false, "neon_oval",
             "apex_gt_turbo", "Built-in synthetic cartridge", true);
}

fs::path GameLibrary::resolve_game_state_root(const LauncherPaths& paths, std::string_view game_id) {
  const std::string id = lower_ascii(game_id);
  if (id.empty() || id == "fh1") {
    return paths.state_dir.empty() ? fs::path("state") : paths.state_dir;
  }
  const fs::path base = paths.data_root.empty() ? fs::path("data") : paths.data_root;
  return base / "games" / id;
}

std::vector<GameEntry> GameLibrary::game_entries() const {
  std::vector<GameEntry> out;
  out.reserve(entries_.size());
  for (const auto& e : entries_) out.push_back(e.to_game_entry());
  return out;
}

const GameLibraryEntry* GameLibrary::find(std::string_view game_id) const {
  const std::string want = lower_ascii(game_id);
  for (const auto& e : entries_) {
    if (e.id == want) return &e;
  }
  return nullptr;
}

GameLibraryEntry* GameLibrary::find(std::string_view game_id) {
  const std::string want = lower_ascii(game_id);
  for (auto& e : entries_) {
    if (e.id == want) return &e;
  }
  return nullptr;
}

bool GameLibrary::select_game(std::string_view game_id) {
  if (auto* e = find(game_id)) {
    active_id_ = e->id;
    return true;
  }
  return false;
}

std::string GameLibrary::configure_source(std::string_view game_id, const fs::path& disc1_or_iso,
                                          const fs::path& disc2_optional, std::string* error) {
  std::error_code ec;
  if (disc1_or_iso.empty() || !fs::exists(disc1_or_iso, ec)) {
    if (error) *error = "selected path does not exist: " + disc1_or_iso.string();
    return {};
  }

  setup::TitleFingerprint fp{};
  if (is_iso_image_path(disc1_or_iso)) {
    fp = setup::fingerprint_iso_path(disc1_or_iso);
  } else {
    fp = setup::fingerprint_directory(disc1_or_iso);
  }

  std::string target_id = lower_ascii(game_id);
  if (target_id.empty()) {
    target_id = map_detected_title_to_game_id(fp.title);
  }
  if (target_id.empty()) {
    if (error) *error = "could not detect racing title from: " + disc1_or_iso.string();
    return {};
  }

  auto* entry = find(target_id);
  if (!entry) {
    if (error) *error = "unknown game_id: " + target_id;
    return {};
  }

  if (is_detected_disc2(fp.title) && !entry->disc1_path.empty() && disc2_optional.empty()) {
    entry->disc2_path = disc1_or_iso;
  } else {
    entry->disc1_path = disc1_or_iso;
    if (!disc2_optional.empty()) entry->disc2_path = disc2_optional;
    entry->installed = true;
  }
  entry->detected_summary = fp.valid ? fp.summary : ("Configured: " + disc1_or_iso.filename().string());
  return entry->id;
}

bool GameLibrary::configure_extras(std::string_view game_id, const fs::path& disc2_path, const fs::path& tu_path,
                                   const fs::path& dlc_dir) {
  auto* entry = find(game_id);
  if (!entry) return false;
  if (!disc2_path.empty()) entry->disc2_path = disc2_path;
  if (!tu_path.empty()) entry->tu_path = tu_path;
  if (!dlc_dir.empty()) entry->dlc_dir = dlc_dir;
  return true;
}

bool GameLibrary::set_profile_import_status(std::string_view game_id, bool imported, std::string_view label) {
  auto* entry = find(game_id);
  if (!entry) return false;
  entry->profile_imported = imported;
  entry->profile_import_label =
      label.empty() ? (imported ? "Xbox 360 Profile Imported" : "Not Imported") : std::string(label);
  return true;
}

void GameLibrary::refresh_profile_import_statuses(const LauncherPaths& paths,
                                                  const std::vector<SaveProfileEntry>& save_profiles) {
  bool fh1_profile_imported = false;
  for (const auto& p : save_profiles) {
    if (p.imported_career) {
      fh1_profile_imported = true;
      break;
    }
  }
  for (auto& e : entries_) {
    if (e.id == "demo_arcade") continue;
    std::string detected_label;
    bool detected = detect_game_profile_imported(paths, e.id, e.state_root, &detected_label);
    if (e.id == "fh1" && fh1_profile_imported) {
      detected = true;
      detected_label = "Xbox 360 Profile Imported";
    }
    if (detected) {
      e.profile_imported = true;
      if (e.profile_import_label.empty() || e.profile_import_label == "Not Imported") {
        e.profile_import_label = detected_label.empty() ? "Xbox 360 Profile Imported" : detected_label;
      }
    } else if (e.profile_import_label.empty()) {
      e.profile_import_label = e.profile_imported ? "Xbox 360 Profile Imported" : "Not Imported";
    }
  }
}

LibraryDiscoveryReport GameLibrary::discover_in_folder(const fs::path& scan_root) {
  LibraryDiscoveryReport report;
  report.scanned_root = scan_root;
  std::error_code ec;
  if (scan_root.empty() || !fs::is_directory(scan_root, ec)) {
    report.summary = "Scan folder not found.";
    return report;
  }

  std::set<std::string> matched_titles;
  std::set<std::string> matched_disc2;
  std::set<std::string> matched_tu;
  std::set<std::string> matched_dlc;
  std::vector<fs::path> discovered_disc1_roots;

  auto record_disc1 = [&](const std::string& gid, const fs::path& p, const std::string& summary) {
    auto* entry = find(gid);
    if (!entry) return;
    entry->disc1_path = p;
    entry->installed = true;
    if (!summary.empty()) entry->detected_summary = summary;
    matched_titles.insert(gid);
    if (fs::is_directory(p, ec)) discovered_disc1_roots.push_back(p);
  };

  auto record_disc2 = [&](const std::string& gid, const fs::path& p) {
    auto* entry = find(gid);
    if (!entry || !entry->supports_disc2) return;
    entry->disc2_path = p;
    matched_disc2.insert(gid);
  };

  auto record_tu = [&](const std::string& gid, const fs::path& p) {
    auto* entry = find(gid);
    if (!entry) return;
    // Prefer an explicit TU file (.zip or STFS) over a generic folder if both exist.
    if (!entry->tu_path.empty() && fs::is_regular_file(entry->tu_path, ec) && fs::is_directory(p, ec)) {
      return;
    }
    entry->tu_path = p;
    matched_tu.insert(gid);
  };

  auto record_dlc = [&](const std::string& gid, const fs::path& dir) {
    auto* entry = find(gid);
    if (!entry) return;
    if (!entry->disc2_path.empty() && path_is_within(dir, entry->disc2_path)) return;
    entry->dlc_dir = dir;
    matched_dlc.insert(gid);
  };

  auto find_enclosing_game_id = [&](const fs::path& p) -> std::string {
    for (const auto& e : entries_) {
      if (e.id == "demo_arcade" || e.disc1_path.empty()) continue;
      if (path_is_within(p, e.disc1_path)) return e.id;
      if (e.disc1_path.has_parent_path() && e.disc1_path.parent_path() != scan_root &&
          path_is_within(p, e.disc1_path.parent_path())) {
        return e.id;
      }
    }
    return {};
  };

  auto rel_lower_of = [&](const fs::path& p) -> std::string {
    std::error_code rec;
    const fs::path rel = fs::relative(p, scan_root, rec);
    return lower_ascii((rec ? p.filename() : rel).generic_string());
  };

  // Pass 1: Discover Disc 1 / Play Discs and Disc 2 Content Install folders/ISOs.
  auto inspect_dir_for_disc = [&](const fs::path& dir) -> bool {
    const std::string rel_l = rel_lower_of(dir);
    if (dir_has_direct_disc1_layout(dir)) {
      const auto fp = setup::fingerprint_directory(dir);
      std::string gid = map_detected_title_to_game_id(fp.title);
      if (gid.empty()) gid = infer_game_id_from_path(rel_l);
      if (!gid.empty() && !is_detected_disc2(fp.title)) {
        record_disc1(gid, dir, fp.valid ? fp.summary : ("Disc folder: " + dir.filename().string()));
        return true;
      }
    }
    std::string tid_gid;
    if (dir_has_direct_content_install_layout(dir, &tid_gid)) {
      const bool looks_dlc = is_dlc_hint(rel_l) && !is_disc2_hint(rel_l);
      const auto* target = find(tid_gid);
      if (target && target->supports_disc2 && !looks_dlc) {
        record_disc2(tid_gid, dir);
        return true;
      }
      if (!tid_gid.empty()) {
        record_dlc(tid_gid, dir);
        return true;
      }
    }
    return false;
  };

  // Check scan_root itself first (in case the user pointed directly at a single game root).
  (void)inspect_dir_for_disc(scan_root);

  std::vector<fs::path> fallback_iso_candidates;
  for (auto it = fs::recursive_directory_iterator(scan_root, fs::directory_options::skip_permission_denied, ec);
       !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
    const fs::path p = it->path();
    std::error_code fec;
    if (it->is_directory(fec)) {
      const std::string name_l = lower_ascii(p.filename().string());
      if (it.depth() >= 4 || is_internal_game_subdir_name(name_l)) {
        it.disable_recursion_pending();
        continue;
      }
      if (inspect_dir_for_disc(p)) {
        // Don't descend into media/ of a matched disc root, but still allow Pass 2 to check sibling files.
        continue;
      }
    } else if (it->is_regular_file(fec) && is_iso_image_path(p)) {
      const auto fp = setup::fingerprint_iso_path(p);
      const std::string gid = map_detected_title_to_game_id(fp.title);
      if (fp.valid && !gid.empty()) {
        if (is_detected_disc2(fp.title)) {
          record_disc2(gid, p);
        } else {
          record_disc1(gid, p, fp.summary);
        }
      } else {
        fallback_iso_candidates.push_back(p);
      }
    }
  }

  // Fallback for synthetic/unparseable ISO placeholders named clearly by title + disc number.
  for (const auto& iso : fallback_iso_candidates) {
    const std::string rel_l = rel_lower_of(iso);
    const std::string gid = infer_game_id_from_path(rel_l);
    if (gid.empty()) continue;
    auto* entry = find(gid);
    if (!entry) continue;
    if (is_disc2_hint(rel_l) && entry->supports_disc2 && entry->disc2_path.empty()) {
      record_disc2(gid, iso);
    } else if (!is_disc2_hint(rel_l) && entry->disc1_path.empty()) {
      record_disc1(gid, iso, "ISO image: " + iso.filename().string());
    }
  }

  // Pass 2: Discover Title Updates (.zip / STFS / extracted dir) and DLC STFS directories.
  auto is_inside_game_media = [&](const fs::path& p) -> bool {
    for (const auto& d1 : discovered_disc1_roots) {
      fs::path media_dir;
      if (find_direct_child_ci(d1, "media", &media_dir) && path_is_within(p, media_dir)) {
        return true;
      }
    }
    return false;
  };

  for (auto it = fs::recursive_directory_iterator(scan_root, fs::directory_options::skip_permission_denied, ec);
       !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
    const fs::path p = it->path();
    std::error_code fec;
    if (it->is_directory(fec)) {
      const std::string name_l = lower_ascii(p.filename().string());
      if (it.depth() >= 6 || is_internal_game_subdir_name(name_l) || is_inside_game_media(p)) {
        it.disable_recursion_pending();
        continue;
      }
      const std::string rel_l = rel_lower_of(p);

      // Standard Xbox 360 Title Update folder: .../0000000000000000/<tid>/000B0000
      if (name_l == "000b0000") {
        const std::string gid = infer_game_id_from_path(rel_l);
        if (!gid.empty() && dir_has_any_files(p)) record_tu(gid, p);
        continue;
      }
      // Standard Xbox 360 Marketplace DLC folder: .../0000000000000000/<tid>/00000002
      if (name_l == "00000002") {
        const std::string gid = infer_game_id_from_path(rel_l);
        if (!gid.empty() && dir_has_any_files(p)) record_dlc(gid, p);
        continue;
      }
      // Named DLC directory (e.g. FM4_DLC, FM4/DLC, FH1/DLC)
      if (is_dlc_hint(name_l) && !is_disc2_hint(rel_l) && dir_has_any_files(p)) {
        std::string gid = infer_game_id_from_path(rel_l);
        if (gid.empty()) gid = find_enclosing_game_id(p);
        if (!gid.empty()) record_dlc(gid, p);
        continue;
      }
      // Named extracted Title Update directory (e.g. title-update-v4, FH2_TU2)
      if (is_tu_hint(name_l) && dir_has_any_files(p)) {
        std::string gid = infer_game_id_from_path(rel_l);
        if (gid.empty()) gid = find_enclosing_game_id(p);
        if (!gid.empty()) record_tu(gid, p);
        continue;
      }
    } else if (it->is_regular_file(fec)) {
      if (is_inside_game_media(p)) continue;
      const std::string name_l = lower_ascii(p.filename().string());
      const std::string rel_l = rel_lower_of(p);

      // STFS container inspection (Title Update vs Marketplace DLC)
      if (is_stfs_package_file(p)) {
        std::string serr;
        auto reader = setup::StreamReader::open_path(p, &serr);
        if (reader) {
          setup::stfs::Header hdr;
          if (setup::stfs::parse_header(*reader, hdr, nullptr)) {
            std::string gid = map_title_id_to_game_id(hdr.title_id);
            if (gid.empty()) gid = infer_game_id_from_path(rel_l);
            if (gid.empty()) gid = find_enclosing_game_id(p);
            if (!gid.empty()) {
              if (hdr.content_type == setup::stfs::kContentTypeTitleUpdate || is_tu_hint(name_l)) {
                record_tu(gid, p);
              } else if (hdr.content_type == setup::stfs::kContentTypeMarketplace) {
                record_dlc(gid, p.parent_path());
              }
            }
          }
        }
        continue;
      }

      // Title Update .zip package (e.g. FH2_TU2.zip, FM4_TU.zip)
      if (is_zip_path(p) && is_tu_hint(name_l)) {
        std::string gid = infer_game_id_from_path(rel_l);
        if (gid.empty()) gid = find_enclosing_game_id(p);
        if (!gid.empty()) record_tu(gid, p);
      }
    }
  }

  report.titles_found = static_cast<int>(matched_titles.size());
  report.disc2_found = static_cast<int>(matched_disc2.size());
  report.tu_found = static_cast<int>(matched_tu.size());
  report.dlc_dirs_found = static_cast<int>(matched_dlc.size());
  report.matched_game_ids.assign(matched_titles.begin(), matched_titles.end());

  if (report.titles_found == 0 && report.disc2_found == 0 && report.tu_found == 0 && report.dlc_dirs_found == 0) {
    report.summary = "No supported racing titles found in " + scan_root.filename().string() + ".";
  } else {
    std::ostringstream oss;
    oss << "Discovered " << report.titles_found << " title(s)";
    if (report.disc2_found > 0) oss << ", " << report.disc2_found << " Disc 2";
    if (report.tu_found > 0) oss << ", " << report.tu_found << " TU";
    if (report.dlc_dirs_found > 0) oss << ", " << report.dlc_dirs_found << " DLC dir(s)";
    oss << ".";
    report.summary = oss.str();
  }
  return report;
}

bool GameLibrary::save(const fs::path& file_path, std::string* error) const {
  std::error_code ec;
  if (file_path.has_parent_path()) fs::create_directories(file_path.parent_path(), ec);
  std::ofstream f(file_path, std::ios::binary | std::ios::trunc);
  if (!f) {
    if (error) *error = "cannot write game library file: " + file_path.string();
    return false;
  }
  f << "active=" << active_id_ << "\n";
  for (const auto& e : entries_) {
    f << "[" << e.id << "]\n";
    f << "disc1=" << e.disc1_path.string() << "\n";
    f << "disc2=" << e.disc2_path.string() << "\n";
    f << "tu_path=" << e.tu_path.string() << "\n";
    f << "dlc_dir=" << e.dlc_dir.string() << "\n";
    f << "state=" << e.state_root.string() << "\n";
    f << "installed=" << (e.installed ? "1" : "0") << "\n";
    f << "summary=" << e.detected_summary << "\n";
    f << "profile_imported=" << (e.profile_imported ? "1" : "0") << "\n";
    f << "profile_import_label=" << e.effective_profile_status() << "\n";
  }
  return f.good();
}

bool GameLibrary::load(const fs::path& file_path) {
  std::ifstream f(file_path);
  if (!f) return false;
  std::string line;
  GameLibraryEntry* cur = nullptr;
  bool saw_profile_label = false;
  while (std::getline(f, line)) {
    const std::string t = trim(line);
    if (t.empty() || t[0] == '#') continue;
    if (t.front() == '[' && t.back() == ']') {
      cur = find(t.substr(1, t.size() - 2));
      saw_profile_label = false;
      continue;
    }
    const size_t eq = t.find('=');
    if (eq == std::string::npos) continue;
    const std::string k = lower_ascii(trim(t.substr(0, eq)));
    const std::string v = trim(t.substr(eq + 1));
    if (!cur) {
      if (k == "active") select_game(v);
      continue;
    }
    if (k == "disc1" || k == "disc1_path" || k == "game_dir") {
      cur->disc1_path = v;
    } else if (k == "disc2" || k == "disc2_path") {
      cur->disc2_path = v;
    } else if (k == "tu" || k == "tu_path") {
      cur->tu_path = v;
    } else if (k == "dlc" || k == "dlc_dir") {
      cur->dlc_dir = v;
    } else if ((k == "state" || k == "state_root") && !v.empty()) {
      cur->state_root = v;
    } else if (k == "installed") {
      cur->installed = (v == "1" || lower_ascii(v) == "true");
    } else if (k == "summary") {
      cur->detected_summary = v;
    } else if (k == "profile_imported") {
      cur->profile_imported = (v == "1" || lower_ascii(v) == "true");
      if (!saw_profile_label) {
        cur->profile_import_label = cur->profile_imported ? "Xbox 360 Profile Imported" : "Not Imported";
      }
    } else if (k == "profile_import_label") {
      saw_profile_label = true;
      cur->profile_import_label =
          v.empty() ? (cur->profile_imported ? "Xbox 360 Profile Imported" : "Not Imported") : v;
    }
  }
  return true;
}

std::vector<std::string> GameLibrary::build_launch_args(const LauncherPaths& paths, const GameLibraryEntry& entry,
                                                        const MultiGameLaunchOptions& opts) {
  GameLaunchOptions gopts;
  gopts.mode = opts.mode;
  gopts.preset = opts.preset;
  gopts.backend = opts.backend;
  gopts.width = opts.width;
  gopts.height = opts.height;
  gopts.fullscreen = opts.fullscreen;
  gopts.world_override = opts.world_override;
  gopts.car_override = opts.car_override;
  gopts.ai_count = opts.ai_count;
  gopts.extra_args = opts.extra_args;
  return build_game_launch_args(paths, entry.to_game_entry(), gopts);
}

}  // namespace launcher
