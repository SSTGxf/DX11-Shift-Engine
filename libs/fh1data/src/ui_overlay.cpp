#include "fh1data/ui_overlay.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <climits>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <set>
#include <utility>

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
bool read_loose_ci(const std::filesystem::path& root, const std::filesystem::path& rel, std::vector<uint8_t>& out) {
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

struct XmlTagToken {
  std::string name;
  bool closing = false;
  bool self_closing = false;
  std::vector<std::pair<std::string, std::string>> attrs;
};

std::string_view attr_val(const XmlTagToken& tok, std::string_view key) {
  for (const auto& [k, v] : tok.attrs) {
    if (k == key) return v;
  }
  return {};
}

int32_t attr_i32(const XmlTagToken& tok, std::string_view key, int32_t def = 0) {
  const std::string_view v = attr_val(tok, key);
  return v.empty() ? def : static_cast<int32_t>(std::strtol(std::string(v).c_str(), nullptr, 10));
}

float attr_f32(const XmlTagToken& tok, std::string_view key, float def = 0.0f) {
  const std::string_view v = attr_val(tok, key);
  return v.empty() ? def : std::strtof(std::string(v).c_str(), nullptr);
}

bool attr_bool(const XmlTagToken& tok, std::string_view key, bool def = false) {
  const std::string v = lower(attr_val(tok, key));
  if (v.empty()) return def;
  return v == "true" || v == "1" || v == "yes";
}

bool next_xml_tag(std::string_view xml, size_t& pos, XmlTagToken& tok) {
  tok = XmlTagToken{};
  while (pos < xml.size()) {
    const size_t lt = xml.find('<', pos);
    if (lt == std::string_view::npos) return false;
    if (xml.compare(lt, 4, "<!--") == 0) {
      const size_t end_c = xml.find("-->", lt + 4);
      pos = (end_c == std::string_view::npos) ? xml.size() : (end_c + 3);
      continue;
    }
    if (lt + 1 < xml.size() && (xml[lt + 1] == '?' || xml[lt + 1] == '!')) {
      const size_t gt = xml.find('>', lt + 2);
      pos = (gt == std::string_view::npos) ? xml.size() : (gt + 1);
      continue;
    }
    const size_t gt = xml.find('>', lt + 1);
    if (gt == std::string_view::npos) return false;
    pos = gt + 1;
    size_t i = lt + 1;
    while (i < gt && std::isspace(static_cast<unsigned char>(xml[i]))) ++i;
    if (i < gt && xml[i] == '/') {
      tok.closing = true;
      ++i;
    }
    const size_t name_start = i;
    while (i < gt && !std::isspace(static_cast<unsigned char>(xml[i])) && xml[i] != '/') ++i;
    tok.name = std::string(xml.substr(name_start, i - name_start));
    size_t tail = gt;
    while (tail > i && std::isspace(static_cast<unsigned char>(xml[tail - 1]))) --tail;
    if (tail > i && xml[tail - 1] == '/') {
      tok.self_closing = true;
      --tail;
    }
    while (i < tail) {
      while (i < tail && std::isspace(static_cast<unsigned char>(xml[i]))) ++i;
      const size_t ks = i;
      while (i < tail && xml[i] != '=' && !std::isspace(static_cast<unsigned char>(xml[i]))) ++i;
      const std::string key(xml.substr(ks, i - ks));
      while (i < tail && (std::isspace(static_cast<unsigned char>(xml[i])) || xml[i] == '=')) ++i;
      static constexpr char kDoubleQuote = 0x22;
      if (i >= tail || (xml[i] != kDoubleQuote && xml[i] != '\'')) break;
      const char q = xml[i++];
      const size_t vs = i;
      while (i < tail && xml[i] != q) ++i;
      tok.attrs.emplace_back(key, std::string(xml.substr(vs, i - vs)));
      if (i < tail) ++i;
    }
    return !tok.name.empty();
  }
  return false;
}

void parse_symbolizer_child(const XmlTagToken& tok, UiMapSymbolizer& sym) {
  if (tok.name == "Atlas") {
    sym.atlas_name = std::string(attr_val(tok, "name"));
    sym.atlas_x = attr_i32(tok, "x");
    sym.atlas_y = attr_i32(tok, "y");
    sym.atlas_x_slots = attr_i32(tok, "x_slots");
    sym.atlas_y_slots = attr_i32(tok, "y_slots");
  } else if (tok.name == "Tiles") {
    sym.tiles_horizontal = attr_i32(tok, "horizontal");
    sym.tiles_vertical = attr_i32(tok, "vertical");
    sym.tiles_low_priority = attr_bool(tok, "low_priority");
  } else if (tok.name == "VisibleRange") {
    sym.min_distance = attr_f32(tok, "min_distance");
    sym.max_distance = attr_f32(tok, "max_distance");
    sym.min_fade_distance = attr_f32(tok, "min_fade_distance");
    sym.max_fade_distance = attr_f32(tok, "max_fade_distance");
  } else if (tok.name == "Clamping") {
    sym.clamp = attr_bool(tok, "clamp");
    sym.clip = attr_bool(tok, "clip");
    sym.rotate = attr_bool(tok, "rotate");
  } else if (tok.name == "ColourPrimary" || tok.name == "ColourSecondary") {
    auto& dst = (tok.name == "ColourPrimary") ? sym.colour_primary : sym.colour_secondary;
    dst = {static_cast<uint8_t>(attr_i32(tok, "r", 255)), static_cast<uint8_t>(attr_i32(tok, "g", 255)),
           static_cast<uint8_t>(attr_i32(tok, "b", 255)), static_cast<uint8_t>(attr_i32(tok, "a", 255))};
  } else if (tok.name == "Angle") {
    sym.angle = attr_f32(tok, "angle");
  } else if (tok.name == "Animation") {
    sym.anim_name = std::string(attr_val(tok, "animation"));
    sym.anim_event = std::string(attr_val(tok, "event"));
  } else if (tok.name == "Offset" || tok.name == "DynamicOffset" || tok.name == "DynamicFinalOffset") {
    std::array<float, 3> v{attr_f32(tok, "x"), attr_f32(tok, "y"), attr_f32(tok, "z")};
    if (tok.name == "Offset")
      sym.offset = v;
    else if (tok.name == "DynamicOffset")
      sym.dynamic_offset = v;
    else
      sym.dynamic_final_offset = v;
  } else if (tok.name == "Size") {
    sym.size = attr_f32(tok, "value");
  } else if (tok.name == "DynamicSize") {
    sym.dynamic_size = attr_f32(tok, "value");
  } else if (tok.name == "SnapSize") {
    sym.snap_size = attr_f32(tok, "value");
    sym.snap_pull = attr_bool(tok, "pull");
  } else if (tok.name == "DynamicSnapSize") {
    sym.dynamic_snap_size = attr_f32(tok, "value");
  } else if (tok.name == "LayerSortBias") {
    sym.layer_sort_bias = attr_f32(tok, "value");
  } else if (tok.name == "LayerSortScale") {
    sym.layer_sort_scale = attr_f32(tok, "value");
  } else if (tok.name == "MinSortOrder") {
    sym.min_sort_order = attr_i32(tok, "value");
  } else if (tok.name == "MaxSortOrder") {
    sym.max_sort_order = attr_i32(tok, "value");
  } else if (tok.name == "Mode") {
    sym.mode = std::string(attr_val(tok, "value"));
  } else if (tok.name == "PlacementRatio") {
    sym.placement_ratio = attr_f32(tok, "value");
  } else if (tok.name == "Texture") {
    sym.texture = std::string(attr_val(tok, "value"));
  }
}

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
                                              std::span<const std::filesystem::path> loose_candidates, int min_priority,
                                              int max_priority) {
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

bool UiOverlay::has_v4() {
  return v4() != nullptr;
}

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
    if (error)
      *error = !fbf.ok() ? (fbf.read.error.empty() ? "no .fbf" : fbf.read.error)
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
    zip_cands = {"media/ui/textures/horizon/" + rel, "ui/textures/horizon/" + rel, "media/ui/textures/" + rel,
                 "ui/textures/" + rel, rel};
    loose_cands = {std::filesystem::path("Textures") / "Horizon" / rel, std::filesystem::path("Textures") / rel};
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

bool parse_ui_respack_xml(std::string_view xml, UiRespack& out) {
  out = UiRespack{};
  bool in_resource = false;
  UiRespackPackage* cur_pkg = nullptr;
  size_t pos = 0;
  XmlTagToken tok;
  while (next_xml_tag(xml, pos, tok)) {
    if (tok.name == "resource") {
      in_resource = !tok.closing;
      continue;
    }
    if (!in_resource) continue;
    if (tok.name == "package") {
      if (tok.closing) {
        cur_pkg = nullptr;
      } else if (tok.self_closing && cur_pkg) {
        cur_pkg->nested_packages.emplace_back(attr_val(tok, "name"));
      } else {
        out.packages.push_back(UiRespackPackage{
            std::string(attr_val(tok, "name")), std::string(attr_val(tok, "useHeap")), {}, {}, {}, {}});
        cur_pkg = &out.packages.back();
      }
    } else if (cur_pkg && !tok.closing) {
      if (tok.name == "scene")
        cur_pkg->scenes.emplace_back(attr_val(tok, "path"));
      else if (tok.name == "texture")
        cur_pkg->textures.emplace_back(attr_val(tok, "path"));
      else if (tok.name == "font")
        cur_pkg->fonts.push_back({std::string(attr_val(tok, "path")), attr_i32(tok, "size")});
    }
  }
  return !out.packages.empty();
}

bool parse_ui_loading_defs_xml(std::string_view xml, UiLoadingDefs& out) {
  out = UiLoadingDefs{};
  bool in_root = false;
  UiLoadingGroup* cur_group = nullptr;
  size_t pos = 0;
  XmlTagToken tok;
  while (next_xml_tag(xml, pos, tok)) {
    if (tok.name == "LoadingDefinitions") {
      in_root = !tok.closing;
      continue;
    }
    if (!in_root) continue;
    if (tok.name == "LoadingGroup") {
      if (tok.closing) {
        cur_group = nullptr;
      } else {
        UiLoadingGroup g;
        g.name = std::string(attr_val(tok, "name"));
        g.order = std::string(attr_val(tok, "order"));
        g.tip_count = attr_i32(tok, "tipcount");
        out.groups.push_back(std::move(g));
        cur_group = &out.groups.back();
      }
    } else if (tok.name == "Tip" && cur_group && !tok.closing) {
      UiLoadingDefTip tip;
      tip.layout = attr_i32(tok, "layout");
      tip.display_time = attr_f32(tok, "displaytime");
      tip.title = std::string(attr_val(tok, "title"));
      tip.message = std::string(attr_val(tok, "message"));
      cur_group->tips.push_back(std::move(tip));
    }
  }
  return !out.groups.empty();
}

bool parse_ui_map_profile_xml(std::string_view xml, std::vector<UiMapRenderProfile>& out) {
  out.clear();
  bool in_root = false;
  bool in_anims = false;
  UiMapRenderProfile* prof = nullptr;
  UiMapAnimation* anim = nullptr;
  UiMapAnimFrame* frame = nullptr;
  UiMapGroup* group = nullptr;
  UiMapSymbolizer* sym = nullptr;
  size_t pos = 0;
  XmlTagToken tok;
  while (next_xml_tag(xml, pos, tok)) {
    if (tok.name == "MapRenderProfiles") {
      in_root = !tok.closing;
      continue;
    }
    if (!in_root) continue;
    if (tok.name == "Profile") {
      prof = tok.closing ? nullptr : &out.emplace_back(UiMapRenderProfile{std::string(attr_val(tok, "name")), {}, {}});
      continue;
    }
    if (!prof) continue;
    if (tok.name == "animations") {
      in_anims = !tok.closing;
    } else if (in_anims && tok.name == "animation") {
      if (tok.closing) {
        anim = nullptr;
      } else {
        UiMapAnimation a;
        a.name = std::string(attr_val(tok, "name"));
        a.animation = std::string(attr_val(tok, "animation"));
        a.event = std::string(attr_val(tok, "event"));
        a.loop = std::string(attr_val(tok, "loop"));
        a.speed = attr_f32(tok, "speed", 1.0f);
        prof->animations.push_back(std::move(a));
        anim = tok.self_closing ? nullptr : &prof->animations.back();
      }
    } else if (anim && tok.name == "frame") {
      frame = tok.closing ? nullptr : &anim->frames.emplace_back(UiMapAnimFrame{attr_f32(tok, "advance"), {}, {}});
      if (tok.self_closing) frame = nullptr;
    } else if (frame && tok.name == "key" && !tok.closing) {
      frame->keys.push_back({std::string(attr_val(tok, "type")), std::string(attr_val(tok, "value")),
                             std::string(attr_val(tok, "ease"))});
    } else if (frame && tok.name == "trigger" && !tok.closing) {
      frame->triggers.push_back({std::string(attr_val(tok, "type")), std::string(attr_val(tok, "value"))});
    } else if (tok.name == "Group") {
      group =
          tok.closing ? nullptr : &prof->groups.emplace_back(UiMapGroup{std::string(attr_val(tok, "name")), {}, {}});
    } else if (group && tok.name == "Filter" && !tok.closing) {
      group->filters.push_back({std::string(attr_val(tok, "tag")), std::string(attr_val(tok, "value"))});
    } else if (group && tok.name == "Symbolizer") {
      if (tok.closing) {
        sym = nullptr;
      } else {
        UiMapSymbolizer s;
        s.type = std::string(attr_val(tok, "type"));
        s.sort_order = attr_i32(tok, "sort_order");
        s.wait_for_load = attr_bool(tok, "wait_for_load");
        group->symbolizers.push_back(std::move(s));
        sym = tok.self_closing ? nullptr : &group->symbolizers.back();
      }
    } else if (sym && !tok.closing) {
      parse_symbolizer_child(tok, *sym);
    }
  }
  return !out.empty();
}

bool UiOverlay::load_respack(UiRespack& out) {
  const File f = ui_file("respack.xml");
  if (!f.ok()) return false;
  return parse_ui_respack_xml(std::string_view(reinterpret_cast<const char*>(f.read.data.data()), f.read.data.size()),
                              out);
}

bool UiOverlay::load_loading_defs(UiLoadingDefs& out) {
  const File f = ui_file("LoadingDefs.xml");
  if (!f.ok()) return false;
  return parse_ui_loading_defs_xml(
      std::string_view(reinterpret_cast<const char*>(f.read.data.data()), f.read.data.size()), out);
}

bool UiOverlay::load_map_render_profile(std::string_view xml_name, std::vector<UiMapRenderProfile>& out) {
  const File f = ui_file(xml_name);
  if (!f.ok()) return false;
  return parse_ui_map_profile_xml(
      std::string_view(reinterpret_cast<const char*>(f.read.data.data()), f.read.data.size()), out);
}

}  // namespace fh1
