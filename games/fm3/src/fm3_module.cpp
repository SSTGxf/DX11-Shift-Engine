#include "games/fm3/fm3_module.h"

#include <algorithm>
#include <cctype>
#include <initializer_list>
#include <memory>
#include <set>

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

bool ends_with(std::string_view s, std::string_view suffix) {
  return s.size() >= suffix.size() && s.compare(s.size() - suffix.size(), suffix.size(), suffix) == 0;
}

struct DbOverlayCandidate {
  std::string vpath;
  bool is_merge_sqlite = false;
  bool has_numeric_prefix = false;
  uint64_t numeric_prefix = 0;
};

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
    return fs::is_directory(resolve_ci(game_root, {"media", "digitalgauges"}), ec) ||
           fs::is_directory(resolve_ci(game_root, {"media", "tracks", "lagunaseca"}), ec) ||
           fs::is_directory(resolve_ci(game_root, {"digitalgauges"}), ec);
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

  if (disc2_root && !disc2_root->empty()) {
    (void)mount_disc2(vfs, *disc2_root, nullptr, nullptr);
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

bool Fm3GameModule::mount_disc2(shift::vfs::VirtualFileSystem& vfs, const fs::path& disc2_path, size_t* out_packages,
                                std::string* error) {
  return shift::vfs::mount_disc2_stfs_directory_or_iso(vfs, disc2_path, shift::vfs::MountPriority::kDisc2,
                                                       out_packages, error);
}

std::unique_ptr<shift::catalog::ForzaSqliteCatalog> Fm3GameModule::open_catalog(
    const shift::vfs::VirtualFileSystem& vfs, std::string* error) const {
  auto catalog = std::make_unique<shift::catalog::ForzaSqliteCatalog>();
  if (!catalog->load_from_vfs(vfs, layout_, error)) {
    return nullptr;
  }

  std::set<std::string> seen;
  std::vector<DbOverlayCandidate> overlays;
  auto collect_from = [&](std::string_view prefix) {
    for (const auto& vpath : vfs.list_files(prefix)) {
      if (!seen.insert(vpath).second) continue;
      const size_t slash = vpath.rfind('/');
      const std::string_view base =
          (slash == std::string::npos) ? std::string_view(vpath) : std::string_view(vpath).substr(slash + 1);
      const bool is_merge = ends_with(base, "_merge.slt") || ends_with(base, "_patch.slt");
      const bool is_sql = ends_with(base, ".sql");
      if (!is_merge && !is_sql) continue;

      DbOverlayCandidate c;
      c.vpath = vpath;
      c.is_merge_sqlite = is_merge;
      size_t idx = 0;
      uint64_t num = 0;
      while (idx < base.size() && base[idx] >= '0' && base[idx] <= '9') {
        c.has_numeric_prefix = true;
        num = num * 10u + static_cast<uint64_t>(base[idx] - '0');
        ++idx;
      }
      c.numeric_prefix = num;
      overlays.push_back(std::move(c));
    }
  };

  // media/db includes media/db/patch; also scan content/ for mounted Disc 2 / DLC overlays.
  collect_from("media/db");
  collect_from("content");

  std::sort(overlays.begin(), overlays.end(), [](const DbOverlayCandidate& a, const DbOverlayCandidate& b) {
    if (a.has_numeric_prefix != b.has_numeric_prefix) return a.has_numeric_prefix;
    if (a.has_numeric_prefix && a.numeric_prefix != b.numeric_prefix) return a.numeric_prefix < b.numeric_prefix;
    if (a.is_merge_sqlite != b.is_merge_sqlite) return a.is_merge_sqlite;
    return a.vpath < b.vpath;
  });

  if (!overlays.empty()) {
    std::vector<uint8_t> bytes;
    for (const auto& ov : overlays) {
      bytes.clear();
      if (!vfs.read_file(ov.vpath, bytes, error)) {
        return nullptr;
      }
      if (ov.is_merge_sqlite) {
        if (!catalog->apply_merge_sqlite(bytes, ov.vpath, error, /*auto_refresh=*/false)) {
          return nullptr;
        }
      } else {
        size_t start = 0;
        if (bytes.size() >= 3 && bytes[0] == 0xEFu && bytes[1] == 0xBBu && bytes[2] == 0xBFu) {
          start = 3;
        }
        size_t len = bytes.size() - start;
        while (len > 0 && bytes[start + len - 1] == 0u) --len;
        const std::string_view sql_text(reinterpret_cast<const char*>(bytes.data() + start), len);
        if (!sql_text.empty() && !catalog->apply_sql_patch(sql_text, ov.vpath, error, /*auto_refresh=*/false)) {
          return nullptr;
        }
      }
    }
    if (!catalog->refresh(error)) {
      return nullptr;
    }
  }

  return catalog;
}

void register_fm3_module(shift::TitleRegistry& registry) {
  registry.register_module(std::make_unique<Fm3GameModule>());
}

}  // namespace shift::games::fm3
