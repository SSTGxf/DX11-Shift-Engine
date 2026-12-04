#include "games/fh2/fh2_module.h"

#include <algorithm>
#include <cctype>
#include <initializer_list>
#include <memory>

namespace shift::games::fh2 {
namespace fs = std::filesystem;

namespace {

std::string lower_ascii(std::string_view s) {
  std::string out(s);
  for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return out;
}

bool eq_ci(std::string_view a, std::string_view b) {
  if (a.size() != b.size()) return false;
  for (size_t i = 0; i < a.size(); ++i) {
    if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i]))) {
      return false;
    }
  }
  return true;
}

fs::path resolve_ci(const fs::path& root, std::initializer_list<std::string_view> parts) {
  std::error_code ec;
  fs::path cur = root;
  for (std::string_view part : parts) {
    if (!fs::is_directory(cur, ec)) return {};
    const fs::path direct = cur / part;
    if (fs::exists(direct, ec)) {
      cur = direct;
      continue;
    }
    fs::path matched;
    for (const auto& entry : fs::directory_iterator(cur, ec)) {
      if (eq_ci(entry.path().filename().string(), part)) {
        matched = entry.path();
        break;
      }
    }
    if (matched.empty()) return {};
    cur = std::move(matched);
  }
  return cur;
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

world::WorldManifest Fh2GameModule::showroom_manifest(std::string_view room) const {
  const std::string rlo = room.empty() ? std::string("uiautoshow") : lower_ascii(room);
  world::WorldManifest m;
  m.game_id = "fh2";
  m.world_name = rlo;
  m.ribbon_name = "ribbon_00";
  m.kind = world::WorldKind::kOpenWorld;
  m.bin_zip_vpath = "media/tracks/" + rlo + "/bin.zip";
  m.col_vpath = "media/tracks/" + rlo + "/ribbon_00/" + rlo + "_track_00.col";
  m.pvs_vpath = "media/tracks/" + rlo + "/ribbon_00/" + rlo + "_00.pvs";
  m.hex_vpath = "media/tracks/" + rlo + "/ribbon_00/" + rlo + "_00.hex";
  m.pvsz_lookup_vpath = "media/tracks/" + rlo + "/ribbon_00/pvszlookup_00.dat";
  m.filename_map_vpath = "media/tracks/" + rlo + "/ribbon_00/filenamemap_00.dat";
  m.track_settings_vpath = "media/tracks/" + rlo + "/tracksettings.xml";
  m.cubemap_vpath = "media/tracks/" + rlo + "/staticcarcubemap.xpr";
  m.crowd_vpath = "media/tracks/" + rlo + "/ribbon_00/" + rlo + "_00.crowd";
  m.is_showroom = true;
  m.default_spawn = {0.0f, 0.2f, 0.0f};
  m.default_heading_rad = 0.0f;
  return m;
}

bool Fh2GameModule::matches_directory(const fs::path& game_root) const {
  std::error_code ec;
  if (fs::is_directory(game_root, ec)) {
    return fs::is_directory(resolve_ci(game_root, {"media", "tracks", "anthem"}), ec) ||
           fs::is_regular_file(resolve_ci(game_root, {"media", "carchallenges.zip"}), ec) ||
           fs::is_directory(resolve_ci(game_root, {"tracks", "anthem"}), ec);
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
