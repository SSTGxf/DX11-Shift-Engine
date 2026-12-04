#include "games/fm3/fm3_module.h"

#include <cctype>
#include <memory>

namespace shift::games::fm3 {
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

Fm3GameModule::Fm3GameModule()
    : desc_(make_fm3_descriptor()),
      layout_(ft360::forza360_layout_fm3()),
      rules_(shift::data::restriction_rules_fm3()) {}

WorldSpawn Fm3GameModule::default_spawn() const {
  return WorldSpawn{
      "laguna_grid", "Mazda Raceway Laguna Seca — Start/Finish", 0.0, 1.0, 0.0, 0.0, 0,
  };
}

std::vector<WorldSpawn> Fm3GameModule::named_spawns() const {
  return {
      default_spawn(),
      WorldSpawn{"maple_grid", "Maple Valley Raceway — Full", 0.0, 1.0, 0.0, 0.0, 0},
      WorldSpawn{"camino_grid", "Camino Viejo de Montserrat — Full", 0.0, 1.0, 0.0, 0.0, 0},
  };
}

world::WorldManifest Fm3GameModule::showroom_manifest(std::string_view room) const {
  const std::string_view target = room.empty() ? std::string_view("UITrack") : room;
  world::WorldManifest m = world::make_fm3_circuit_manifest(target, "ribbon_00");
  m.is_showroom = true;
  m.default_spawn = {0.0f, 0.2f, 0.0f};
  m.default_heading_rad = 0.0f;
  return m;
}

bool Fm3GameModule::matches_directory(const fs::path& game_root) const {
  std::error_code ec;
  if (fs::is_directory(game_root, ec)) {
    return fs::is_directory(game_root / "Media" / "DigitalGauges", ec) ||
           fs::is_directory(game_root / "media" / "digitalgauges", ec) ||
           fs::is_directory(game_root / "Media" / "Tracks" / "LagunaSeca", ec) ||
           fs::is_directory(game_root / "DigitalGauges", ec);
  }
  if (fs::is_regular_file(game_root, ec) && eq_ci(game_root.extension().string(), ".iso")) {
    auto iso = shift::vfs::XisoMount::open(game_root, nullptr);
    return iso && (iso->exists("media/digitalgauges") || iso->exists("media/tracks/lagunaseca/bin.zip"));
  }
  return false;
}

bool Fm3GameModule::mount_content(shift::vfs::VirtualFileSystem& vfs, const fs::path& disc1_or_iso,
                                  const fs::path* disc2_root, const fs::path* state_root, std::string* error) const {
  std::error_code ec;
  if (fs::is_directory(disc1_or_iso, ec)) {
    auto m = shift::vfs::DirectoryMount::open(disc1_or_iso, error);
    if (!m) return false;
    const std::string prefix = eq_ci(disc1_or_iso.filename().string(), "media") ? "media" : "";
    vfs.mount(std::move(m), shift::vfs::MountLayer::kBaseDisc, 0, prefix);
  } else {
    auto m = shift::vfs::XisoMount::open(disc1_or_iso, error);
    if (!m) return false;
    vfs.mount(std::move(m), shift::vfs::MountLayer::kBaseDisc);
  }

  if (disc2_root && !disc2_root->empty() && fs::is_directory(*disc2_root, ec)) {
    if (auto d2 = shift::vfs::DirectoryMount::open(*disc2_root, nullptr)) {
      const std::string prefix = eq_ci(disc2_root->filename().string(), "media") ? "media" : "";
      vfs.mount(std::move(d2), shift::vfs::MountLayer::kInstallDisc2, 0, prefix);
    }
  }
  if (state_root && !state_root->empty() && fs::is_directory(*state_root, ec)) {
    const fs::path mods_dir = *state_root / "mods";
    if (fs::is_directory(mods_dir, ec)) {
      if (auto mods = shift::vfs::DirectoryMount::open(mods_dir, nullptr)) {
        vfs.mount(std::move(mods), shift::vfs::MountLayer::kUserMod);
      }
    }
  }
  return true;
}

void register_fm3_module(shift::TitleRegistry& registry) {
  registry.register_module(std::make_unique<Fm3GameModule>());
}

}  // namespace shift::games::fm3
