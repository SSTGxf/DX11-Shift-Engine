// Per-game verification, setup execution, content scanning, and UI context
// helpers for shift-launcher (FH1, FH2, FM3, FM4).
#pragma once

#include <filesystem>
#include <string>
#include <string_view>

#include "game_library.h"
#include "launcher_core.h"

namespace launcher {

struct ResolvedGameSource {
  std::filesystem::path disc_root;
  std::filesystem::path auto_companion;  // auto-detected sibling TU (FH2) or Disc 2 (FM3/FM4)
};

// Returns true when `p` is a supported Title Update source (directory, .zip, or STFS container).
bool is_supported_title_update_path(const std::filesystem::path& p);

// Resolves direct or nested extracted disc directories (e.g. `<root>/media`,
// `<root>/disc/media`, `<root>/Disc1/media`) and auto-detects sibling `update/`
// (FH2) or `disc2/` (FM3/FM4) folders when present.
ResolvedGameSource resolve_nested_game_source(std::string_view game_id, const std::filesystem::path& input_path);

// Verifies an ISO image or extracted disc folder against the selected title's
// expected layout (FH1 Colorado, FH2 Anthem, FM3/FM4 circuits + gamedb + cars).
DiscVerification verify_game_disc_source(std::string_view game_id, const std::filesystem::path& selected_path,
                                         const std::filesystem::path& companion_path = {},
                                         const std::filesystem::path& target_extract_dir = {});

// Scans per-game Content / DLC / TU / Disc 2 status for the active title.
ContentStatus scan_game_content_status(const GameLibraryEntry* entry, const LauncherPaths& paths);

// Runs instant per-game setup for FH2 / FM3 / FM4: verifies the disc/ISO,
// resolves nested `disc/` + sibling TU/Disc 2, prepares the isolated per-game
// state root, updates GameLibrary, and saves `games_library.ini`.
bool apply_non_fh1_game_setup(GameLibrary& lib, const LauncherPaths& paths, std::string_view game_id,
                              const std::filesystem::path& disc_input, const std::filesystem::path& state_input,
                              const std::filesystem::path& companion_input, SetupProgress& out_progress,
                              DiscVerification& out_check, std::string& out_notice);

// Per-game UI presentation helpers.
std::string game_page_header(const GameLibrary& lib, std::string_view page_name);
std::string game_companion_label(std::string_view game_id);
std::string game_companion_placeholder(std::string_view game_id);
std::string game_saves_import_heading(std::string_view game_id);
std::string game_content_footer_hint(std::string_view game_id);
std::string game_setup_mode_summary(std::string_view game_id, const DiscVerification& check);
void summarize_active_game_sidebar_status(const GameLibrary& lib, const PlayConfig& fh1_play, bool& out_ready,
                                          std::string& out_title, std::string& out_sub);

}  // namespace launcher
