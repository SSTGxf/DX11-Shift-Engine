#include "setup/title_storage.h"

#include <sstream>

#include "setup/title_fingerprint.h"

namespace setup::storage {
namespace {

namespace fs = std::filesystem;

std::string json_escape(std::string_view s) {
  std::string out;
  out.reserve(s.size() + 8);
  for (char c : s) {
    switch (c) {
      case '"': out += "\\\""; break;
      case '\\': out += "\\\\"; break;
      case '\n': out += "\\n"; break;
      case '\r': out += "\\r"; break;
      case '\t': out += "\\t"; break;
      default:
        if (static_cast<unsigned char>(c) >= 0x20u) out.push_back(c);
        break;
    }
  }
  return out;
}

bool create_dir_checked(const fs::path& dir, std::string* error) {
  if (dir.empty()) return true;
  std::error_code ec;
  fs::create_directories(dir, ec);
  if (ec) {
    if (error) *error = "cannot create directory " + dir.generic_string() + ": " + ec.message();
    return false;
  }
  return true;
}

}  // namespace

std::string sanitize_game_id(std::string_view game_id, std::string_view fallback) {
  const std::string norm = setup::normalize_game_id(game_id);
  if (!norm.empty()) return norm;
  if (fallback.empty()) return {};
  const std::string fb = setup::normalize_game_id(fallback);
  return fb.empty() ? std::string("fh1") : fb;
}

fs::path resolve_title_storage_root(const fs::path& base_root, std::string_view game_id) {
  const std::string id = sanitize_game_id(game_id, "fh1");
  return base_root / "games" / id;
}

TitleStoragePaths resolve_title_storage_paths(const fs::path& base_root, std::string_view game_id,
                                              bool prefer_legacy_fh1) {
  const std::string id = sanitize_game_id(game_id, "fh1");
  TitleStoragePaths out;
  out.game_id = id;

  const fs::path scoped_root = base_root / "games" / id;
  if (prefer_legacy_fh1 && id == "fh1") {
    std::error_code ec;
    const bool has_scoped = fs::exists(scoped_root, ec);
    const bool has_legacy = fs::is_regular_file(base_root / "play" / "play.txt", ec) ||
                            fs::is_directory(base_root / "play" / "game" / "media", ec) ||
                            fs::is_regular_file(base_root / "drive" / "save.txt", ec) ||
                            fs::is_directory(base_root / "state" / "title-update-v4", ec) ||
                            fs::is_directory(base_root / "state" / "mods", ec);
    if (!has_scoped && has_legacy) {
      out.root = base_root;
      out.saves_dir = base_root / "drive";
      out.cache_dir = base_root / "cache";
      out.bakes_dir = base_root / "play" / "bake";
      out.config_dir = base_root;
      out.play_dir = base_root / "play";
      out.game_dir = base_root / "play" / "game";
      out.state_dir = base_root / "state";
      out.mods_dir = base_root / "state" / "mods";
      out.dlc_dir = base_root / "state" / "user";
      out.using_legacy_fh1_layout = true;
      return out;
    }
  }

  out.root = scoped_root;
  out.saves_dir = scoped_root / "saves";
  out.cache_dir = scoped_root / "cache";
  out.bakes_dir = scoped_root / "bakes";
  out.config_dir = scoped_root / "config";
  out.play_dir = scoped_root / "play";
  out.game_dir = scoped_root / "play" / "game";
  out.state_dir = scoped_root / "state";
  out.mods_dir = scoped_root / "state" / "mods";
  out.dlc_dir = scoped_root / "state" / "dlc";
  out.using_legacy_fh1_layout = false;
  return out;
}

bool ensure_title_storage_dirs(const TitleStoragePaths& paths, std::string* error) {
  return create_dir_checked(paths.root, error) &&
         create_dir_checked(paths.saves_dir, error) &&
         create_dir_checked(paths.cache_dir, error) &&
         create_dir_checked(paths.bakes_dir, error) &&
         create_dir_checked(paths.config_dir, error) &&
         create_dir_checked(paths.play_dir, error) &&
         create_dir_checked(paths.game_dir, error) &&
         create_dir_checked(paths.state_dir, error) &&
         create_dir_checked(paths.mods_dir, error) &&
         create_dir_checked(paths.dlc_dir, error);
}

std::string opfs_root_for_title(std::string_view game_id, std::string_view fallback) {
  const std::string id = sanitize_game_id(game_id, fallback);
  if (id.empty()) return {};
  return std::string(kOpfsBaseMount) + "/games/" + id + "/";
}

TitleStoragePaths resolve_opfs_title_paths(std::string_view game_id, std::string_view base_mount) {
  std::string mount(base_mount.empty() ? std::string_view(kOpfsBaseMount) : base_mount);
  while (mount.size() > 1 && mount.back() == '/') mount.pop_back();
  return resolve_title_storage_paths(fs::path(mount), game_id, false);
}

std::string title_storage_paths_to_json(const TitleStoragePaths& paths) {
  std::ostringstream ss;
  ss << "{"
     << "\"game_id\":\"" << json_escape(paths.game_id) << "\","
     << "\"root\":\"" << json_escape(paths.root.generic_string()) << "\","
     << "\"saves_dir\":\"" << json_escape(paths.saves_dir.generic_string()) << "\","
     << "\"cache_dir\":\"" << json_escape(paths.cache_dir.generic_string()) << "\","
     << "\"bakes_dir\":\"" << json_escape(paths.bakes_dir.generic_string()) << "\","
     << "\"config_dir\":\"" << json_escape(paths.config_dir.generic_string()) << "\","
     << "\"play_dir\":\"" << json_escape(paths.play_dir.generic_string()) << "\","
     << "\"game_dir\":\"" << json_escape(paths.game_dir.generic_string()) << "\","
     << "\"state_dir\":\"" << json_escape(paths.state_dir.generic_string()) << "\","
     << "\"mods_dir\":\"" << json_escape(paths.mods_dir.generic_string()) << "\","
     << "\"dlc_dir\":\"" << json_escape(paths.dlc_dir.generic_string()) << "\","
     << "\"using_legacy_fh1_layout\":" << (paths.using_legacy_fh1_layout ? "true" : "false")
     << "}";
  return ss.str();
}

}  // namespace setup::storage
