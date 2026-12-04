// Multi-game racing library manager for shift-launcher (ARCH-40):
// Manages registered racing titles (FH1, FH2, FM3, FM4, demo_arcade), per-game
// Disc 1 / direct XGD3 ISO / Disc 2 STFS setup, per-game isolated state roots
// (`games/<id>/`), config persistence (`games_library.ini`), and carview launch
// argument generation.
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
  std::filesystem::path disc2_path;  // optional Install Disc 2 / STFS folder
  std::filesystem::path state_root;  // per-game isolated state root
  std::string detected_summary;
  bool installed = false;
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
};

class GameLibrary {
 public:
  GameLibrary();

  // Resets entries to the built-in supported racing titles (FH1, FH2, FM3, FM4, demo_arcade).
  void init_defaults(const LauncherPaths& paths);

  // Persists/loads user-configured per-game disc/ISO/state paths to `<data_root>/games_library.ini`.
  bool load(const std::filesystem::path& file_path);
  bool save(const std::filesystem::path& file_path, std::string* error = nullptr) const;

  const std::vector<GameLibraryEntry>& entries() const { return entries_; }
  std::vector<GameLibraryEntry>& entries() { return entries_; }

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

  // Resolves the isolated per-game state root (`<data_root>/games/<id>` for new titles;
  // `<paths.state_dir>` for FH1 backward compatibility).
  static std::filesystem::path resolve_game_state_root(const LauncherPaths& paths, std::string_view game_id);

  // Builds the exact carview CLI arguments to launch `entry`.
  static std::vector<std::string> build_launch_args(const LauncherPaths& paths, const GameLibraryEntry& entry,
                                                    const MultiGameLaunchOptions& opts = {});

 private:
  std::vector<GameLibraryEntry> entries_;
  std::string active_id_ = "fh1";
};

}  // namespace launcher
