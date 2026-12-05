// Multi-game racing library manager for shift-launcher (ARCH-40):
// Manages registered racing titles (FH1, FH2, FM3, FM4, demo_arcade), per-game
// Disc 1 / direct XGD3 ISO / Disc 2 STFS / Title Update / DLC directory setup,
// auto-discovery from any user-scanned folder, per-game isolated state roots
// (`games/<id>/`), config persistence (`games_library.ini`), profile import
// status, and Career Menu / Quick Race launch argument generation.
#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

#include "launcher_core.h"

namespace launcher {

struct GameLibraryEntry {
  std::string id;                // "fh1", "fh2", "fm3", "fm4", "demo_arcade"
  std::string badge;             // "FH1", "FH2", "FM3", "FM4", "ARC"
  std::string display_name;
  int release_year = 2012;
  std::string world_mode_label;  // "Open World" or "Circuit"
  uint32_t accent_rgba = 0xE8195EFFu;
  bool supports_direct_iso = true;
  bool supports_disc2 = false;
  std::string default_world;
  std::string default_car;

  // User-configured content paths for this title.
  std::filesystem::path disc1_path;  // extracted folder OR .iso image
  std::filesystem::path disc2_path;  // optional Install Disc 2 / STFS folder or .iso
  std::filesystem::path state_root;  // per-game isolated state root
  std::string detected_summary;
  bool installed = false;

  // Extended multi-game companion content & profile import slots (ARCH-40).
  std::filesystem::path tu_path;     // optional Title Update (.zip, STFS file, or extracted dir)
  std::filesystem::path dlc_dir;     // optional DLC STFS directory
  bool profile_imported = false;
  std::string profile_import_label = "Not Imported";

  bool has_disc2() const { return !disc2_path.empty(); }
  bool has_tu() const { return !tu_path.empty(); }
  bool has_dlc() const { return !dlc_dir.empty(); }
  std::string effective_profile_status() const {
    if (!profile_import_label.empty()) return profile_import_label;
    return profile_imported ? "Xbox 360 Profile Imported" : "Not Imported";
  }
  GameEntry to_game_entry() const;
};

struct MultiGameLaunchOptions {
  std::string preset = "high";
  std::string backend = "auto";
  int width = 0;
  int height = 0;
  bool fullscreen = false;
  std::string world_override;
  std::string car_override;
  int ai_count = 0;
  std::string extra_args;
  LaunchMode mode = LaunchMode::kQuickRace;
};

struct LibraryDiscoveryReport {
  std::filesystem::path scanned_root;
  int titles_found = 0;
  int disc2_found = 0;
  int tu_found = 0;
  int dlc_dirs_found = 0;
  std::vector<std::string> matched_game_ids;
  std::string summary;
};

class GameLibrary {
 public:
  GameLibrary();

  // Resets entries to the built-in supported racing titles (FH1, FH2, FM3, FM4, demo_arcade).
  void init_defaults(const LauncherPaths& paths);

  // Persists/loads user-configured per-game disc/ISO/TU/DLC/profile/state slots to `<data_root>/games_library.ini`.
  bool load(const std::filesystem::path& file_path);
  bool save(const std::filesystem::path& file_path, std::string* error = nullptr) const;

  const std::vector<GameLibraryEntry>& entries() const { return entries_; }
  std::vector<GameLibraryEntry>& entries() { return entries_; }
  std::vector<GameEntry> game_entries() const;

  const GameLibraryEntry* find(std::string_view game_id) const;
  GameLibraryEntry* find(std::string_view game_id);

  const std::string& active_game_id() const { return active_id_; }
  bool select_game(std::string_view game_id);
  const GameLibraryEntry* active_entry() const { return find(active_id_); }

  // Configures and auto-fingerprints a folder or direct XGD3/XISO .iso for `game_id`
  // (or auto-detects which title it belongs to when `game_id` is empty).
  // Returns the matched game_id on success, or empty string on failure.
  std::string configure_source(std::string_view game_id, const std::filesystem::path& disc1_or_iso,
                               const std::filesystem::path& disc2_optional = {}, std::string* error = nullptr);

  // Updates optional Disc 2, Title Update, and DLC directory slots for a title.
  bool configure_extras(std::string_view game_id, const std::filesystem::path& disc2_path,
                        const std::filesystem::path& tu_path, const std::filesystem::path& dlc_dir);

  // Sets or refreshes per-title Profile Import status.
  bool set_profile_import_status(std::string_view game_id, bool imported, std::string_view label = {});
  void refresh_profile_import_statuses(const LauncherPaths& paths,
                                       const std::vector<SaveProfileEntry>& save_profiles = {});

  // Auto-discovers FH1, FH2 (+ TU2 .zip/STFS), FM3 (Disc 1 + Disc 2 .iso/dir),
  // and FM4 (Disc 1 + Disc 2 + TU + DLC dir) cleanly from any user-scanned folder.
  LibraryDiscoveryReport discover_in_folder(const std::filesystem::path& scan_root);

  // Resolves the isolated per-game state root (`<data_root>/games/<id>` for new titles;
  // `<paths.state_dir>` for FH1 backward compatibility).
  static std::filesystem::path resolve_game_state_root(const LauncherPaths& paths, std::string_view game_id);

  // Builds the exact carview CLI arguments to launch `entry` in Quick Race or Career Menu mode.
  static std::vector<std::string> build_launch_args(const LauncherPaths& paths, const GameLibraryEntry& entry,
                                                    const MultiGameLaunchOptions& opts = {});

 private:
  std::vector<GameLibraryEntry> entries_;
  std::string active_id_ = "fh1";
};

}  // namespace launcher
