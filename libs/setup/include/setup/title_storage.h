// Per-title isolated storage root resolution for Android, desktop, and WebGPU OPFS (ARCH-41, ARCH-42).
// Guarantees FH1, FH2, FM3, and FM4 never share saves, caches, bakes, or config directories.
#pragma once

#include <filesystem>
#include <string>
#include <string_view>

namespace setup::storage {

inline constexpr const char* kOpfsBaseMount = "/shift-opfs";

struct TitleStoragePaths {
  std::string game_id;               // canonical "fh1", "fh2", "fm3", "fm4"
  std::filesystem::path root;        // <base_root>/games/<game_id>
  std::filesystem::path saves_dir;   // <root>/saves
  std::filesystem::path cache_dir;   // <root>/cache
  std::filesystem::path bakes_dir;   // <root>/bakes
  std::filesystem::path config_dir;  // <root>/config
  std::filesystem::path play_dir;    // <root>/play
  std::filesystem::path game_dir;    // <root>/play/game
  std::filesystem::path state_dir;   // <root>/state
  std::filesystem::path mods_dir;    // <root>/state/mods
  std::filesystem::path dlc_dir;     // <root>/state/dlc
  bool using_legacy_fh1_layout = false;
};

// Normalizes `game_id` into a canonical title slug ("fh1", "fh2", "fm3", "fm4").
// Rejects unknown values and path traversal tokens; returns `fallback` when unrecognized.
std::string sanitize_game_id(std::string_view game_id, std::string_view fallback = "fh1");

// Resolves the isolated per-title storage root: `<base_root>/games/<game_id>`.
std::filesystem::path resolve_title_storage_root(const std::filesystem::path& base_root,
                                                 std::string_view game_id);

// Resolves all per-title isolated subdirectories (`saves/`, `cache/`, `bakes/`, `config/`,
// `play/`, `play/game/`, `state/`, `state/mods/`, `state/dlc/`) under `<base_root>/games/<game_id>/`.
// When `prefer_legacy_fh1` is true and `game_id` resolves to "fh1", preserves pre-multi-game
// FH1 layouts (`<base_root>/play`, `<base_root>/state`, `<base_root>/drive`) if they already
// exist and `<base_root>/games/fh1` has not been created yet.
TitleStoragePaths resolve_title_storage_paths(const std::filesystem::path& base_root,
                                              std::string_view game_id,
                                              bool prefer_legacy_fh1 = false);

// Creates all subdirectories in `paths` on disk.
bool ensure_title_storage_dirs(const TitleStoragePaths& paths, std::string* error = nullptr);

// Formats the isolated browser OPFS virtual mount path for a title:
//   opfs_root_for_title("fh1") -> "/shift-opfs/games/fh1/"
//   opfs_root_for_title("fh2") -> "/shift-opfs/games/fh2/"
//   opfs_root_for_title("fm3") -> "/shift-opfs/games/fm3/"
//   opfs_root_for_title("fm4") -> "/shift-opfs/games/fm4/"
// Returns "" if `game_id` is unrecognized and `fallback` is empty.
std::string opfs_root_for_title(std::string_view game_id, std::string_view fallback = "fh1");

// Resolves a full TitleStoragePaths tree rooted inside browser OPFS (`/shift-opfs/games/<game_id>/`).
TitleStoragePaths resolve_opfs_title_paths(std::string_view game_id,
                                           std::string_view base_mount = kOpfsBaseMount);

// Serializes TitleStoragePaths to JSON for Android JNI and WebGPU BroadcastChannel bridges.
std::string title_storage_paths_to_json(const TitleStoragePaths& paths);

}  // namespace setup::storage
