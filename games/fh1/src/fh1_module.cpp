#include "games/fh1/fh1_module.h"

#include <algorithm>
#include <cctype>
#include <memory>

#include "world/world.h"

namespace shift::games::fh1 {
namespace fs = std::filesystem;

namespace {

bool eq_ci(std::string_view a, std::string_view b) {
  if (a.size() != b.size()) return false;
  for (size_t i = 0; i < a.size(); ++i) {
    if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i]))) {
      return false;
    }
  }
  return true;
}

bool ends_with_ci(std::string_view s, std::string_view suffix) {
  if (s.size() < suffix.size()) return false;
  return eq_ci(s.substr(s.size() - suffix.size()), suffix);
}

}  // namespace

Fh1GameModule::Fh1GameModule()
    : desc_(shift::make_fh1_descriptor()),
      layout_(::fh1::forza360_layout_fh1()),
      restriction_rules_(shift::data::restriction_rules_fh1()) {}

shift::WorldSpawn Fh1GameModule::default_spawn() const {
  shift::WorldSpawn s;
  s.id = "festival_road";
  s.label = "Horizon Festival Reference Road";
  s.x = world::kDumpCameraX;
  s.y = 0.0;
  s.z = world::kDumpCameraZ;
  s.heading_deg = world::kDumpCameraHeading;
  s.ribbon_id = 0;
  return s;
}

std::vector<shift::WorldSpawn> Fh1GameModule::named_spawns() const {
  return {
      default_spawn(),
      {"daks_workshop", "Dak's Garage & Workshop", -1027.3, 0.0, -145.6, 0.0, 0},
      {"red_rock", "Red Rock Canyon", -5423.0, 0.0, -3181.0, 0.0, 0},
      {"rally_colorado_dirt", "Horizon Rally (ColoradoDirt)", 0.0, 0.0, 0.0, 0.0, 0},
  };
}

bool Fh1GameModule::matches_directory(const fs::path& game_root) const {
  std::error_code ec;
  if (game_root.empty() || !fs::is_directory(game_root, ec)) return false;
  const fs::path db = ::fh1::resolve_layout_path(game_root, layout_.db_rel_path);
  const fs::path colorado_bin = ::fh1::resolve_layout_path(game_root, layout_.track_bin_zip("colorado"));
  return !db.empty() && !colorado_bin.empty();
}

bool Fh1GameModule::mount_content(shift::vfs::VirtualFileSystem& vfs, const fs::path& game_root,
                                  const shift::GameStatePaths* state_paths, std::string* error) const {
  std::error_code ec;
  if (game_root.empty() || !fs::exists(game_root, ec)) {
    if (error) *error = "FH1 game root does not exist: " + game_root.string();
    return false;
  }

  // Layer 1: Base Disc (ISO or extracted directory).
  if (fs::is_regular_file(game_root, ec) && ends_with_ci(game_root.filename().string(), ".iso")) {
    auto iso = shift::vfs::XisoMount::open(game_root, error);
    if (!iso) return false;
    vfs.mount(std::move(iso), shift::vfs::MountLayer::kBaseDisc);
  } else {
    auto dir = shift::vfs::DirectoryMount::open(game_root, error);
    if (!dir) return false;
    const std::string prefix = eq_ci(game_root.filename().string(), "media") ? "media" : "";
    vfs.mount(std::move(dir), shift::vfs::MountLayer::kBaseDisc, 0, prefix);
  }

  if (!state_paths) return true;

  // Layer 3: Title Update v4 media.zip (when present).
  const fs::path tu_media_zip = state_paths->updates_dir / "media.zip";
  if (fs::is_regular_file(tu_media_zip, ec)) {
    if (auto tu = shift::vfs::ZipArchiveMount::open(tu_media_zip, nullptr)) {
      vfs.mount(std::move(tu), shift::vfs::MountLayer::kTitleUpdate, 0, "media");
    }
  }

  // Layer 4: Installed DLC directories (sorted deterministically).
  const fs::path dlc_container = state_paths->using_legacy_fh1_layout
                                     ? (state_paths->dlc_dir / "0000000000000000" / "4D5309C9" / "00000002")
                                     : state_paths->dlc_dir;
  if (fs::is_directory(dlc_container, ec)) {
    std::vector<fs::path> dlc_dirs;
    for (const auto& entry : fs::directory_iterator(dlc_container, ec)) {
      if (entry.is_directory(ec)) dlc_dirs.push_back(entry.path());
    }
    std::sort(dlc_dirs.begin(), dlc_dirs.end());
    int32_t pri = 1;
    for (const auto& d : dlc_dirs) {
      if (auto dm = shift::vfs::DirectoryMount::open(d, nullptr)) {
        vfs.mount(std::move(dm), shift::vfs::MountLayer::kDlc, pri++, "");
      }
    }
  }

  // Layer 5: User Mods directory (highest priority).
  if (fs::is_directory(state_paths->mods_dir, ec)) {
    if (auto mm = shift::vfs::DirectoryMount::open(state_paths->mods_dir, nullptr)) {
      vfs.mount(std::move(mm), shift::vfs::MountLayer::kUserMod, 0, "");
    }
  }

  return true;
}

void register_fh1_module(shift::TitleRegistry& registry) {
  registry.register_module(std::make_unique<Fh1GameModule>());
}

void register_all_builtin_games(shift::TitleRegistry& registry) {
  register_fh1_module(registry);
  shift::register_builtin_forza360_descriptors(registry);
}

}  // namespace shift::games::fh1
