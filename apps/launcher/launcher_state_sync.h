// Per-game UI state synchronization and Setup/Content event handlers for
// shift-launcher, keeping main.cpp focused on window/event plumbing.
#pragma once

#include <filesystem>
#include <string>
#include <string_view>

#include "launcher_ui.h"

namespace launcher {

// Strips surrounding quotes and whitespace from pasted or dragged file paths.
std::string sanitize_launcher_path(std::string_view raw);

// Returns the active game's mods directory (FH1 uses paths.mods_dir; other
// titles use <isolated_state_root>/mods).
std::filesystem::path active_mods_dir(const LauncherUiState& st);

// Commits any unsaved text edits in Setup path fields (disc, state, companion)
// to the active game's settings / games_library.ini.
void commit_dirty_setup_fields(LauncherUiState& st);

// Synchronizes all per-game UI fields (disc path, isolated state root,
// companion TU/Disc 2 path, verification checklist, content packages, mods,
// and setup progress) whenever startup completes or the user switches games.
void sync_ui_state_for_active_game(LauncherUiState& st);

// Handles selecting/dropping a game disc folder or ISO for the active game
// (or auto-switching if a different title's disc is fingerprinted).
void handle_disc_source_selected(LauncherUiState& st, const std::filesystem::path& p, bool switch_to_setup = true);

// Updates the active game's isolated state root (FH1 saves to settings.txt;
// FH2/FM3/FM4 save per-game state_root into games_library.ini).
void handle_state_root_selected(LauncherUiState& st, const std::filesystem::path& p, bool switch_to_setup = true);

// Updates the active game's companion path (FH2 Title Update / FM3-FM4 Disc 2)
// and re-runs per-game verification + persists games_library.ini.
void handle_companion_path_selected(LauncherUiState& st, const std::filesystem::path& p, bool switch_to_setup = true);

// Commits dirty text fields and runs per-game disc verification.
void handle_setup_verify(LauncherUiState& st);

// Runs setup for the active game (FH1 uses SetupRunner; FH2/FM3/FM4 run
// instant verification, isolated state creation, and games_library.ini save).
// Returns true if the asynchronous FH1 SetupRunner was started.
bool handle_setup_run(LauncherUiState& st, SetupRunner& setup_runner);

}  // namespace launcher
