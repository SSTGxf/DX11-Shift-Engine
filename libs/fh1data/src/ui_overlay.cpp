#include "fh1data/ui_overlay.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <climits>
#include <fstream>
#include <iterator>
#include <set>

#include "fh1data/fs_walk.h"

namespace fh1 {
namespace {

std::string lower(std::string_view s) {
  std::string o(s);
  for (char& c : o) c = char(std::tolower(static_cast<unsigned char>(c)));
  return o;
}

int parse_priority_token(std::string_view name, int fallback = 50) {
  const std::string low = lower(name);
  const size_t p = low.rfind("_pri_");
  if (p == std::string::npos) return fallback;
  size_t q = p + 5;
  if (q >= low.size() || !std::isdigit(static_cast<unsigned char>(low[q]))) return fallback;
  int val = 0;
  while (q < low.size() && std::isdigit(static_cast<unsigned char>(low[q]))) {
    val = val * 10 + (low[q] - '0');
    ++q;
  }
  return val;
}

// Case-insensitive lookup for a loose relative path under `root`.
bool read_loose_ci(const std::filesystem::path& root, const std::filesystem::path& rel,
                   std::vector<uint8_t>& out) {
  std::error_code ec;
  const auto direct = usable_path(root / rel);
  if (std::filesystem::is_regular_file(direct, ec) && !ec) {
    std::ifstream in(direct, std::ios::binary);
    if (!in) return false;
    out.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    return true;
  }
  // Walk component-by-component case-insensitively on case-sensitive filesystems.
  std::filesystem::path cur = root;
  for (const auto& part : rel) {
    if (part.empty() || part == ".") continue;
    const std::string want = lower(part.string());
    std::filesystem::path matched;
    std::error_code dir_ec;
    for (const auto& entry : std::filesystem::directory_iterator(usable_path(cur), dir_ec)) {
      if (dir_ec) break;
      if (lower(entry.path().filename().string()) == want) {
        matched = entry.path();
        break;
      }
    }
    if (matched.empty()) return false;
    cur = std::move(matched);
  }
  const auto final_p = usable_path(cur);
  if (!std::filesystem::is_regular_file(final_p, ec) || ec) return false;
  std::ifstream in(final_p, std::ios::binary);
  if (!in) return false;
  out.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
  return true;
}

constexpr int kV4Priority = 99;

}  // namespace

UiOverlay::UiOverlay(std::filesystem::path game_root, std::filesystem::path v4_media_zip,
                     std::filesystem::path state_root)
    : game_root_(std::move(game_root)), v4_path_(std::move(v4_media_zip)), state_root_(std::move(state_root)) {
  if (state_root_.empty() && !v4_path_.empty()) {
    const auto parent = v4_path_.parent_path();
    if (lower(parent.filename().string()) == "title-update-v4") {
      state_root_ = parent.parent_path();
    }
  }
}

void UiOverlay::add_dlc_zip(std::filesystem::path zip_path, int priority) {
  if (zip_path.empty()) return;
  DlcMount m;
  m.priority = priority;
  m.is_zip = true;
  m.path = std::move(zip_path);
  dlc_mounts_.push_back(std::move(m));
  std::stable_sort(dlc_mounts_.begin(), dlc_mounts_.end(), [](const DlcMount& a, const DlcMount& b) {
    if (a.priority != b.priority) return a.priority > b.priority;
    if (a.is_zip != b.is_zip) return a.is_zip;
    return a.path < b.path;
  });
}

void UiOverlay::add_dlc_ui_dir(std::filesystem::path ui_dir, int priority) {
  if (ui_dir.empty()) return;
  DlcMount m;
  m.priority = priority;
  m.is_zip = false;
  m.path = std::move(ui_dir);
  dlc_mounts_.push_back(std::move(m));
  std::stable_sort(dlc_mounts_.begin(), dlc_mounts_.end(), [](const DlcMount& a, const DlcMount& b) {
    if (a.priority != b.priority) return a.priority > b.priority;
    if (a.is_zip != b.is_zip) return a.is_zip;
    return a.path < b.path;
  });
}

void UiOverlay::ensure_dlc_mounts() {
  if (dlc_scanned_) return;
  dlc_scanned_ = true;

  auto scan_root = [&](const std::filesystem::path& root) {
    if (root.empty()) return;
    std::error_code ec;
    if (!std::filesystem::exists(usable_path(root), ec) || ec) return;
    walk_tree(root, [&](const std::filesystem::directory_entry& e) {
      std::error_code fec;
      const auto p = e.path();
      const std::string fname = lower(p.filename().string());
      if (e.is_regular_file(fec) && !fec) {
        if (fname.size() > 4 && fname.compare(fname.size() - 4, 4, ".zip") == 0) {
          const std::string parent = lower(p.parent_path().filename().string());
          if (parent == "dlczips" && fname.rfind("stringtables", 0) != 0) {
            DlcMount m;
            m.priority = parse_priority_token(fname, 65);
            m.is_zip = true;
            m.path = p;
            dlc_mounts_.push_back(std::move(m));
          }
        }
      } else if (e.is_directory(fec) && !fec) {
        if (fname == "ui" && lower(p.parent_path().filename().string()) == "media") {
          // Avoid duplicating the base disc's media/ui directory.
          if (!game_root_.empty()) {
            std::error_code eq_ec;
            if (std::filesystem::equivalent(usable_path(p), usable_path(game_root_ / "media" / "ui"), eq_ec) &&
                !eq_ec) {
              return true;
            }
          }
          DlcMount m;
          m.priority = parse_priority_token(p.parent_path().parent_path().filename().string(), 65);
          m.is_zip = false;
          m.path = p;
          dlc_mounts_.push_back(std::move(m));
        }
      }
      return true;
    });
  };

  std::vector<std::filesystem::path> scanned_roots;
  auto scan_unique_root = [&](const std::filesystem::path& root) {
    if (root.empty()) return;
    std::error_code ec;
    const auto norm = root.lexically_normal();
    if (!std::filesystem::exists(usable_path(norm), ec) || ec) return;
    for (const auto& prev : scanned_roots) {
      std::error_code eq_ec;
      if (std::filesystem::equivalent(usable_path(prev), usable_path(norm), eq_ec) && !eq_ec) return;
    }
    scanned_roots.push_back(norm);
    scan_root(norm);
  };

  if (!state_root_.empty()) {
    scan_unique_root(state_root_ / "user");
    scan_unique_root(state_root_ / "dlc");
  }
  if (!game_root_.empty()) {
    scan_unique_root(game_root_ / "media" / "DLCZips");
    scan_unique_root(game_root_ / ".." / "dlc");
    scan_unique_root(game_root_ / ".." / ".." / "dlc");
  }

  std::stable_sort(dlc_mounts_.begin(), dlc_mounts_.end(), [](const DlcMount& a, const DlcMount& b) {
    if (a.priority != b.priority) return a.priority > b.priority;
    if (a.is_zip != b.is_zip) return a.is_zip;
    return a.path < b.path;
  });
}

Archive* UiOverlay::open_dlc(DlcMount& m) {
  if (!m.tried) {
    m.tried = true;
    std::string e;
    m.archive = Archive::open(usable_path(m.path), &e);
  }
  return m.archive.get();
}

UiOverlay::File UiOverlay::find_in_dlc_mounts(std::span<const std::string> zip_candidates,
                                              std::span<const std::filesystem::path> loose_candidates,
                                              int min_priority, int max_priority) {
  ensure_dlc_mounts();
  File f;
  for (DlcMount& m : dlc_mounts_) {
    if (m.priority < min_priority || m.priority > max_priority) continue;
    if (m.is_zip) {
      Archive* a = open_dlc(m);
      if (!a) continue;
      for (const std::string& cand : zip_candidates) {
        if (a->find(cand)) {
          f.read = a->read(cand);
          if (f.read.ok()) {
            f.origin = Origin::kDlc;
            return f;
          }
        }
      }
    } else {
      for (const auto& rel : loose_candidates) {
        if (read_loose_ci(m.path, rel, f.read.data)) {
          f.read.error.clear();
          f.origin = Origin::kDlc;
          return f;
        }
      }
    }
  }
  return f;
}

std::filesystem::path UiOverlay::v4_media_zip_of(const std::filesystem::path& state_root) {
  if (state_root.empty()) return {};
  std::error_code ec;
  const auto p = state_root / "title-update-v4" / "media.zip";
  return std::filesystem::is_regular_file(p, ec) ? p : std::filesystem::path{};
}

Archive* UiOverlay::disc(std::unique_ptr<Archive>& slot, bool& tried, const std::filesystem::path& path) {
  if (!tried) {
    tried = true;
    std::string e;
    if (!game_root_.empty()) slot = Archive::open(path, &e);
  }
  return slot.get();
}

Archive* UiOverlay::v4() {
  if (!v4_tried_) {
    v4_tried_ = true;
    std::string e;
    if (!v4_path_.empty()) v4_ = Archive::open(v4_path_, &e);
  }
  return v4_.get();
}

bool UiOverlay::has_v4() { return v4() != nullptr; }

UiOverlay::File UiOverlay::scene_file(std::string_view scene, std::string_view ext) {
  File f;
  const std::string tail = std::string(scene) + "." + std::string(ext);
  const std::array<std::string, 3> zip_cands = {
      "media/ui/scenes/ui4/" + tail,
      "ui/scenes/ui4/" + tail,
      "scenes/ui4/" + tail,
  };
  const std::array<std::filesystem::path, 1> loose_cands = {
      std::filesystem::path("Scenes") / "ui4" / tail,
  };
  // DLC mounts strictly above v4 (priority > 99).
  if (auto hi = find_in_dlc_mounts(zip_cands, loose_cands, kV4Priority + 1, INT_MAX); hi.ok()) return hi;
  // Title Update v4 (priority 99).
  if (Archive* a = v4(); a && a->find("ui/scenes/ui4/" + tail)) {
    f.read = a->read("ui/scenes/ui4/" + tail);
    f.origin = Origin::kV4;
    return f;
  }
  // DLC mounts at or below v4 (e.g. pri_99, pri_65) override base disc.
  if (auto lo = find_in_dlc_mounts(zip_cands, loose_cands, INT_MIN, kV4Priority); lo.ok()) return lo;
  // Base disc.
  if (Archive* a = disc(ui_, ui_tried_, game_root_ / "media" / "UI.zip"); a && a->find("Scenes/ui4/" + tail)) {
    f.read = a->read("Scenes/ui4/" + tail);
    f.origin = Origin::kDisc;
  }
  return f;
}

bool UiOverlay::load_scene(std::string_view scene, UiScene& out, std::string* error, Origin* fbf_origin,
                           Origin* bsg_origin) {
  const File fbf = scene_file(scene, "fbf");
  const File bsg = scene_file(scene, "bsg");
  if (fbf_origin) *fbf_origin = fbf.origin;
  if (bsg_origin) *bsg_origin = bsg.origin;
  if (!fbf.ok() || !bsg.ok()) {
    if (error) *error = !fbf.ok() ? (fbf.read.error.empty() ? "no .fbf" : fbf.read.error)
                                  : (bsg.read.error.empty() ? "no .bsg" : bsg.read.error);
    return false;
  }
  out = UiScene{};
  if (!parse_ui_fbf(fbf.read.data, out, error) || !parse_ui_bsg(bsg.read.data, out, error)) return false;
  const File bgf = scene_file(scene, "bgf");
  if (bgf.ok()) {
    out.has_bgf = parse_ui_bgf(bgf.read.data, out.bgf, nullptr);
    apply_ui_bgf_defaults(out);
  }
  return true;
}

UiOverlay::File UiOverlay::texture(std::string_view path) {
  File f;
  const bool t = path.rfind("T:", 0) == 0;
  const std::string rel = std::string(t ? path.substr(2) : path) + ".xds";
  const std::string v4_name = (t ? "ui/textures/" : "ui/textures/horizon/") + rel;
  std::vector<std::string> zip_cands;
  std::vector<std::filesystem::path> loose_cands;
  if (t) {
    zip_cands = {"media/ui/textures/" + rel, "ui/textures/" + rel, rel};
    loose_cands = {std::filesystem::path("Textures") / rel};
  } else {
    zip_cands = {"media/ui/textures/horizon/" + rel, "ui/textures/horizon/" + rel,
                 "media/ui/textures/" + rel, "ui/textures/" + rel, rel};
    loose_cands = {std::filesystem::path("Textures") / "Horizon" / rel,
                   std::filesystem::path("Textures") / rel};
  }
  if (auto hi = find_in_dlc_mounts(zip_cands, loose_cands, kV4Priority + 1, INT_MAX); hi.ok()) return hi;
  if (Archive* a = v4(); a && a->find(v4_name)) {
    f.read = a->read(v4_name);
    f.origin = Origin::kV4;
    return f;
  }
  if (auto lo = find_in_dlc_mounts(zip_cands, loose_cands, INT_MIN, kV4Priority); lo.ok()) return lo;
  Archive* a = t ? disc(textures_, textures_tried_, game_root_ / "media" / "ui" / "Textures.zip")
                 : disc(horizon_, horizon_tried_, game_root_ / "media" / "ui" / "textures" / "Horizon.zip");
  if (a && a->find(rel)) {
    f.read = a->read(rel);
    f.origin = Origin::kDisc;
  }
  return f;
}

UiOverlay::File UiOverlay::ui_file(std::string_view name) {
  File f;
  const std::string v4_name = "ui/" + lower(name);
  const std::array<std::string, 2> zip_cands = {"media/ui/" + std::string(name), "ui/" + std::string(name)};
  const std::array<std::filesystem::path, 1> loose_cands = {std::filesystem::path(name)};
  if (auto hi = find_in_dlc_mounts(zip_cands, loose_cands, kV4Priority + 1, INT_MAX); hi.ok()) return hi;
  if (Archive* a = v4(); a && a->find(v4_name)) {
    f.read = a->read(v4_name);
    f.origin = Origin::kV4;
    return f;
  }
  if (auto lo = find_in_dlc_mounts(zip_cands, loose_cands, INT_MIN, kV4Priority); lo.ok()) return lo;
  std::error_code ec;
  const auto p = game_root_ / "media" / "ui" / std::string(name);
  if (!game_root_.empty() && std::filesystem::is_regular_file(p, ec)) {
    std::ifstream in(p, std::ios::binary);
    f.read.data.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    f.origin = Origin::kDisc;
  }
  return f;
}

std::vector<std::string> UiOverlay::v4_scene_names() {
  std::set<std::string> names;
  if (Archive* a = v4()) {
    const std::string prefix = "ui/scenes/ui4/";
    for (const auto& m : a->members()) {
      const std::string n = normalize_member_name(m.name);
      if (n.size() > prefix.size() + 4 && n.rfind(prefix, 0) == 0 && n.compare(n.size() - 4, 4, ".fbf") == 0)
        names.insert(n.substr(prefix.size(), n.size() - prefix.size() - 4));
    }
  }
  return {names.begin(), names.end()};
}

}  // namespace fh1
