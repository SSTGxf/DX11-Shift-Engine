#include "games/fh2/fh2_module.h"

#include <algorithm>
#include <cctype>
#include <memory>

namespace shift::games::fh2 {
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

}  // namespace

Fh2GameModule::Fh2GameModule()
    : desc_(make_fh2_descriptor()),
      layout_(ft360::forza360_layout_fh2()),
      rules_(shift::data::restriction_rules_fh2()) {}

WorldSpawn Fh2GameModule::default_spawn() const {
  return WorldSpawn{
      "festival", "Horizon Europe Festival (Anthem)", 0.0, 2.0, 0.0, 0.0, 0,
  };
}

std::vector<WorldSpawn> Fh2GameModule::named_spawns() const {
  return {
      default_spawn(),
      WorldSpawn{"nice_coast", "Nice Coastal Highway", 1450.0, 5.0, -900.0, 45.0, 0},
      WorldSpawn{"sisteron", "Sisteron Outpost", -1200.0, 12.0, 800.0, 180.0, 0},
  };
}

bool Fh2GameModule::matches_directory(const fs::path& game_root) const {
  std::error_code ec;
  if (fs::is_directory(game_root, ec)) {
    return fs::is_directory(game_root / "media" / "tracks" / "anthem", ec) ||
           fs::is_directory(game_root / "Media" / "Tracks" / "Anthem", ec) ||
           fs::is_regular_file(game_root / "media" / "carchallenges.zip", ec) ||
           fs::is_directory(game_root / "tracks" / "anthem", ec);
  }
  if (fs::is_regular_file(game_root, ec) && eq_ci(game_root.extension().string(), ".iso")) {
    auto iso = shift::vfs::XisoMount::open(game_root, nullptr);
    return iso && (iso->exists("media/tracks/anthem/bin.zip") || iso->exists("media/carchallenges.zip"));
  }
  return false;
}

bool Fh2GameModule::mount_content(shift::vfs::VirtualFileSystem& vfs, const fs::path& base_disc_or_iso,
                                  const fs::path* state_root, std::string* error) const {
  std::error_code ec;
  if (fs::is_directory(base_disc_or_iso, ec)) {
    auto m = shift::vfs::DirectoryMount::open(base_disc_or_iso, error);
    if (!m) return false;
    const std::string prefix = eq_ci(base_disc_or_iso.filename().string(), "media") ? "media" : "";
    vfs.mount(std::move(m), shift::vfs::MountLayer::kBaseDisc, 0, prefix);
  } else {
    auto m = shift::vfs::XisoMount::open(base_disc_or_iso, error);
    if (!m) return false;
    vfs.mount(std::move(m), shift::vfs::MountLayer::kBaseDisc);
  }

  if (state_root && !state_root->empty() && fs::is_directory(*state_root, ec)) {
    const fs::path tu_dir = *state_root / "title-update";
    if (fs::is_directory(tu_dir, ec)) {
      if (auto tu = shift::vfs::DirectoryMount::open(tu_dir, nullptr)) {
        vfs.mount(std::move(tu), shift::vfs::MountLayer::kTitleUpdate);
      }
    }
    const fs::path mods_dir = *state_root / "mods";
    if (fs::is_directory(mods_dir, ec)) {
      if (auto mods = shift::vfs::DirectoryMount::open(mods_dir, nullptr)) {
        vfs.mount(std::move(mods), shift::vfs::MountLayer::kUserMod);
      }
    }
  }
  return true;
}

void register_fh2_module(shift::TitleRegistry& registry) {
  registry.register_module(std::make_unique<Fh2GameModule>());
}

}  // namespace shift::games::fh2
