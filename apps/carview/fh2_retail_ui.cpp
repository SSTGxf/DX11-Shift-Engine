#include "fh2_retail_ui.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "audio/xml.h"
#include "fh1data/ui_scene.h"
#include "fh1data/xds.h"
#include "game_hud.h"
#include "hud_scene.h"
#include "scene_screen.h"
#include "scene_timeline.h"
#include "traffic/roads.h"
#include "ui4_chrome.h"

namespace carview {

namespace {

struct MapTileRgba {
  uint32_t w = 0;
  uint32_t h = 0;
  std::vector<uint8_t> rgba;
  bool attempted = false;
  bool valid = false;
};

struct ProfileColor {
  uint8_t r = 255;
  uint8_t g = 255;
  uint8_t b = 255;
  uint8_t a = 255;
};

struct ProfileRoadStyle {
  float width = 3.0f;
  float outline_width = 5.0f;
  ProfileColor edge{24, 28, 36, 230};
  ProfileColor core{210, 214, 222, 240};
};

struct Fh2MapProfile {
  bool parsed = false;
  std::unordered_map<std::string, ProfileRoadStyle> roads;
  ProfileColor route_edge{8, 74, 108, 225};
  ProfileColor route_core{32, 216, 255, 255};
  ProfileColor track_edge{92, 12, 42, 225};
  ProfileColor track_core{250, 48, 112, 255};
  std::unordered_map<std::string, std::pair<int, int>> icon_cells;
};

}  // namespace

struct Fh2RetailUiBridge {
  static constexpr int kHighRows = 3;
  static constexpr int kHighCols = 5;
  static constexpr uint32_t kMapViewW = 1024;
  static constexpr uint32_t kMapViewH = 576;
  static constexpr uint32_t kMinimapSize = 224;

  shift::vfs::StreamingZipArchive ui_zip;
  shift::vfs::StreamingZipArchive tex_zip;
  shift::vfs::StreamingZipArchive horizon_zip;
  std::unordered_map<std::string, std::unique_ptr<fh1::UiScene>> scene_cache;
  std::unordered_set<std::string> failed_textures;
  const shift::vfs::VirtualFileSystem* vfs = nullptr;
  const shift::catalog::StringTableResolver* loc = nullptr;

  // Lazy-decoded Horizon.zip map tiles kept in RAM; only the visible viewport crop
  // (<=1024x576) and circular minimap (224x224) are uploaded via ui::atlas_update().
  MapTileRgba low_map;
  std::array<MapTileRgba, kHighRows * kHighCols> high_tiles;
  int high_tile_order = 0;  // 0=unknown, 1=high-{r}-{c}, 2=high-{c}-{r}

  std::vector<uint8_t> viewport_rgba;
  std::array<float, 4> viewport_uv{0.0f, 0.0f, 0.0f, 0.0f};
  bool viewport_valid = false;
  float last_vis_u0 = -1.0f;
  float last_vis_v0 = -1.0f;
  float last_vis_u1 = -1.0f;
  float last_vis_v1 = -1.0f;
  uint32_t last_loaded_mask = 0u;

  std::vector<uint8_t> minimap_rgba;
  std::array<float, 4> minimap_uv{0.0f, 0.0f, 0.0f, 0.0f};

  // Persistent MapIconSheet (8x8 atlas) UVs in carview::ui atlas (clamped <=512px).
  std::string icon_sheet_lang;
  std::array<float, 4> icon_sheet_large_uv{0.0f, 0.0f, 0.0f, 0.0f};
  std::array<float, 4> icon_sheet_small_uv{0.0f, 0.0f, 0.0f, 0.0f};
  bool has_icon_sheet_large = false;
  bool has_icon_sheet_small = false;

  // Parsed MapProfileFullscreen.xml & MapProfileMinimap.xml.
  bool profiles_loaded = false;
  Fh2MapProfile full_profile;
  Fh2MapProfile mini_profile;
};

namespace {

std::weak_ptr<Fh2RetailUiBridge> g_active_bridge;

std::string lower_ascii(std::string_view s) {
  std::string out(s);
  for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return out;
}

std::string upper_ascii(std::string_view s) {
  return ui::unicode_uppercase_utf8(s);
}

bool ends_with_ci(std::string_view s, std::string_view suffix) {
  if (s.size() < suffix.size()) return false;
  return lower_ascii(s.substr(s.size() - suffix.size())) == lower_ascii(suffix);
}

int child(const SceneDraw& sd, int parent, std::string_view name) {
  if (parent < 0) return -1;
  for (int c : sd.children_of(parent)) {
    if (sd.object_name(c) == name) return c;
  }
  return -1;
}

int child_ci(const SceneDraw& sd, int parent, std::string_view name) {
  if (parent < 0) return -1;
  const std::string want = lower_ascii(name);
  for (int c : sd.children_of(parent)) {
    if (lower_ascii(sd.object_name(c)) == want) return c;
  }
  return -1;
}

int child_path(const SceneDraw& sd, int parent, std::string_view path) {
  int n = parent;
  while (n >= 0 && !path.empty()) {
    const size_t cut = path.find('/');
    n = child(sd, n, path.substr(0, cut));
    path = (cut == std::string_view::npos) ? std::string_view{} : path.substr(cut + 1);
  }
  return n;
}

int first_text_child(const SceneDraw& sd, int parent) {
  if (parent < 0 || !sd.scene()) return -1;
  const auto& sc = *sd.scene();
  for (int c : sd.children_of(parent)) {
    const int oi = sc.nodes[size_t(c)].object_index;
    if (oi >= 0 && size_t(oi) < sc.objects.size() && sc.objects[size_t(oi)].kind == fh1::UiObjectKind::kText) {
      return c;
    }
    if (const int nested = first_text_child(sd, c); nested >= 0) return nested;
  }
  return -1;
}

void show_subtree_raised(SceneScreen& sc, int node, float root_alpha = 1.0f) {
  if (node < 0) return;
  sc.show(node, root_alpha);
  const fh1::UiScene* scene = sc.scene().scene();
  std::function<void(int)> walk = [&](int cur) {
    for (int c : sc.scene().children_of(cur)) {
      if (scene && scene->nodes[size_t(c)].opacity <= 1e-4f) {
        sc.at(c).alpha = 1.0f;
      }
      walk(c);
    }
  };
  walk(node);
}

std::string format_credits(int64_t cr) {
  std::string s = std::to_string(std::max<int64_t>(0, cr));
  std::string out;
  out.reserve(s.size() + s.size() / 3);
  for (size_t i = 0; i < s.size(); ++i) {
    if (i > 0 && (s.size() - i) % 3 == 0) out.push_back(',');
    out.push_back(s[i]);
  }
  return out;
}

bool has_unformatted_placeholder(std::string_view s) {
  for (size_t i = 0; i + 1 < s.size(); ++i) {
    if (s[i] == '{' && std::isdigit(static_cast<unsigned char>(s[i + 1]))) {
      const size_t close = s.find('}', i + 2);
      if (close != std::string_view::npos && close <= i + 3) return true;
    }
    if (s[i] == '%') {
      const char n = s[i + 1];
      if (n == 's' || n == 'd' || n == 'i' || n == 'u' || n == 'f' || n == 'l') return true;
    }
  }
  return false;
}

std::string loc_format_1(std::string_view tmpl, std::string_view arg0) {
  std::string out;
  out.reserve(tmpl.size() + arg0.size());
  size_t pos = 0;
  while (pos < tmpl.size()) {
    const size_t hit = tmpl.find("{0}", pos);
    if (hit == std::string_view::npos) {
      out.append(tmpl.substr(pos));
      break;
    }
    out.append(tmpl.substr(pos, hit - pos));
    out.append(arg0);
    pos = hit + 3u;
  }
  return out;
}

std::string loc_table_raw(const shift::catalog::StringTableResolver* loc, std::string_view table, std::string_view id) {
  if (!loc || id.empty()) return {};
  // Support qualified "Table:IDS_..." references (e.g. LoadingDefs.xml "Tips:IDS_*").
  if (const size_t colon = id.find(':'); colon != std::string_view::npos && colon > 0 && colon + 1 < id.size()) {
    if (auto res = loc->resolve_in_table(id.substr(0, colon), id.substr(colon + 1)); res && !res->empty()) {
      return *res;
    }
    return {};
  }
  if (!table.empty()) {
    if (auto res = loc->resolve_in_table(table, id); res && !res->empty()) return *res;
  }
  return {};
}

// Strict table-scoped localization lookup: NEVER falls back to global cross-table
// loc->resolve(id), preventing 16-bit hash collisions across unrelated .str tables.
// Also rejects unformatted {0}/{1}/%s templates and runaway multi-sentence strings.
std::string loc_table(const shift::catalog::StringTableResolver* loc, std::string_view table, std::string_view id,
                      std::string_view fallback, size_t max_len = 0u) {
  std::string res = loc_table_raw(loc, table, id);
  if (!res.empty() && !has_unformatted_placeholder(res)) {
    const size_t cap = (max_len > 0u) ? max_len
                                      : (!fallback.empty() ? std::max<size_t>(fallback.size() * 3u + 16u, 48u) : 0u);
    if (cap == 0u || res.size() <= cap) {
      return res;
    }
  }
  return std::string(fallback);
}

std::string loc_upper(const shift::catalog::StringTableResolver* loc, std::string_view table, std::string_view id,
                      std::string_view fallback, size_t max_len = 0u) {
  return upper_ascii(loc_table(loc, table, id, fallback, max_len));
}

std::string loc_lang_fallback(std::string_view lang, std::string_view en, std::string_view es, std::string_view fr,
                              std::string_view de, std::string_view it) {
  const std::string l = lower_ascii(lang);
  if (l.rfind("es", 0) == 0 && !es.empty()) return std::string(es);
  if (l.rfind("fr", 0) == 0 && !fr.empty()) return std::string(fr);
  if (l.rfind("de", 0) == 0 && !de.empty()) return std::string(de);
  if (l.rfind("it", 0) == 0 && !it.empty()) return std::string(it);
  return std::string(en);
}

std::string format_fh2_perk_desc(std::string_view title, std::string_view raw_desc) {
  if (raw_desc.empty()) return "Unlock this Horizon Festival perk.";
  if (!has_unformatted_placeholder(raw_desc)) return std::string(raw_desc);
  const std::string t = lower_ascii(title);
  const std::string d = lower_ascii(raw_desc);
  std::string val = "10%";
  if (d.find("0.1") != std::string::npos || t.find("shortcut") != std::string::npos) {
    val = "0.2";
  } else if (d.find("later") != std::string::npos || t.find("hang on") != std::string::npos) {
    val = "1.5s";
  } else if (d.find("multiplier") != std::string::npos || t.find("legend") != std::string::npos) {
    val = "6x";
  } else if (d.find("vote") != std::string::npos || t.find("bribe") != std::string::npos) {
    val = "2x";
  } else if (d.find("infected") != std::string::npos || d.find("ghost") != std::string::npos ||
             t.find("immune") != std::string::npos || t.find("ghost") != std::string::npos) {
    val = "5s";
  } else if (d.find("150mph") != std::string::npos || t.find("fast lane") != std::string::npos) {
    val = "10,000";
  } else if (d.find("paint") != std::string::npos || t.find("chameleon") != std::string::npos) {
    val = "100%";
  } else if (d.find("sponsor") != std::string::npos || d.find("combo") != std::string::npos ||
             d.find("challenge") != std::string::npos || d.find("range") != std::string::npos ||
             t.find("sell-out") != std::string::npos || t.find("eagle") != std::string::npos ||
             t.find("show off") != std::string::npos) {
    val = "25%";
  } else if (d.find("clean") != std::string::npos || d.find("drift") != std::string::npos ||
             d.find("near miss") != std::string::npos || d.find("wristband") != std::string::npos ||
             t.find("drift") != std::string::npos || t.find("clean") != std::string::npos) {
    val = "20%";
  } else if (d.find("head to head") != std::string::npos || d.find("rivals") != std::string::npos ||
             t.find("bounty") != std::string::npos || t.find("brute") != std::string::npos) {
    val = "15%";
  } else if (d.find("discount") != std::string::npos || d.find("upgrade") != std::string::npos ||
             d.find("autoshow") != std::string::npos || d.find("xp") != std::string::npos ||
             t.find("discount") != std::string::npos || t.find("bargain") != std::string::npos) {
    val = "10%";
  }
  std::string out = loc_format_1(raw_desc, val);
  // Guard against any secondary {1} placeholder in unexpected strings.
  if (has_unformatted_placeholder(out)) {
    return "Permanent " + val + " Horizon Festival perk bonus.";
  }
  return out;
}

// Computes tight canvas-space bounding box of a scene node or its visible model descendants
// using RE-05 scene_node_cropped_rect().
bool node_subtree_bounds(const SceneDraw& sd, int node, std::array<float, 4>& out_rect) {
  if (node < 0) return false;
  std::array<float, 4> direct{};
  if (scene_node_cropped_rect(sd, node, direct) && (direct[2] - direct[0] > 4.0f) && (direct[3] - direct[1] > 4.0f)) {
    out_rect = direct;
    return true;
  }
  bool any = false;
  float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
  std::function<void(int)> walk = [&](int cur) {
    const std::string_view nm = sd.object_name(cur);
    if (nm == "Guides" || nm == "Shadow" || nm == "MessageCount" || nm == "JoinFriend" || nm == "Lock_USE_Small" ||
        nm.rfind("Locked_Tile", 0) == 0 || nm.rfind("Infographics_", 0) == 0) {
      return;
    }
    std::array<float, 4> r{};
    if (scene_node_cropped_rect(sd, cur, r) && (r[2] - r[0] > 2.0f) && (r[3] - r[1] > 2.0f)) {
      // Ignore oversized full-screen backdrops when computing button bounds.
      if ((r[2] - r[0]) < 900.0f || (r[3] - r[1]) < 450.0f) {
        x0 = std::min(x0, r[0]);
        y0 = std::min(y0, r[1]);
        x1 = std::max(x1, r[2]);
        y1 = std::max(y1, r[3]);
        any = true;
      }
    }
    for (int c : sd.children_of(cur)) walk(c);
  };
  walk(node);
  if (!any || x1 <= x0 + 2.0f || y1 <= y0 + 2.0f) return false;
  out_rect = {x0, y0, x1, y1};
  return true;
}

bool emit_node_hit(ui::List& out_ui, const SceneDraw& sd, const SceneFrame& f, int node, uint32_t group, int index,
                   float dx_canvas = 0.0f, float dy_canvas = 0.0f, float stretch_x = 1.0f) {
  std::array<float, 4> r{};
  if (!node_subtree_bounds(sd, node, r)) return false;
  float x0 = r[0] + dx_canvas;
  float y0 = r[1] + dy_canvas;
  float x1 = r[2] + dx_canvas;
  float y1 = r[3] + dy_canvas;
  if (std::fabs(stretch_x - 1.0f) > 1e-3f) {
    const float cx = 0.5f * (x0 + x1);
    const float hw = 0.5f * (x1 - x0) * stretch_x;
    x0 = cx - hw;
    x1 = cx + hw;
  }
  out_ui.add_hit(f.x(x0), f.y(y0), f.x(x1), f.y(y1), group, index);
  return true;
}

std::string class_sm_texture(std::string_view cls) {
  const std::string c = upper_ascii(cls);
  if (c == "D") return "PICLASS/CLASS_D_SM";
  if (c == "C") return "PICLASS/CLASS_C_SM";
  if (c == "B") return "PICLASS/CLASS_B_SM";
  if (c == "A") return "PICLASS/CLASS_A_SM";
  if (c == "S1") return "PICLASS/CLASS_S1_SM";
  if (c == "S2") return "PICLASS/CLASS_S2_SM";
  if (c == "X" || c == "R1" || c == "R2" || c == "R3") return "PICLASS/CLASS_X_SM";
  return "PICLASS/CLASS_S1_SM";
}

std::string class_lg_texture(std::string_view cls) {
  const std::string c = upper_ascii(cls);
  if (c == "D") return "PICLASS/CLASS_D";
  if (c == "C") return "PICLASS/CLASS_C";
  if (c == "B") return "PICLASS/CLASS_B";
  if (c == "A") return "PICLASS/CLASS_A";
  if (c == "S1") return "PICLASS/CLASS_S1";
  if (c == "S2") return "PICLASS/CLASS_S2";
  if (c == "X") return "PICLASS/CLASS_X";
  return "PICLASS/CLASS_A";
}

// Truncates text cleanly with "..." so its measured width never exceeds `max_w` (canvas px).
std::string clamp_text_width(const SceneDraw& sd, int node, std::string_view raw, float max_w) {
  if (node < 0 || max_w <= 16.0f || sd.measure(node, raw) <= max_w) return std::string(raw);
  std::string s(raw);
  while (s.size() > 3u) {
    s.pop_back();
    while (!s.empty() && (static_cast<unsigned char>(s.back()) & 0xC0u) == 0x80u) s.pop_back();
    if (sd.measure(node, s + "...") <= max_w) return s + "...";
  }
  return s.empty() ? std::string(raw) : (s + "...");
}

// --- Horizon.zip Map Tile Cache, MapProfile XML & MapIconSheet -------------

bool read_bridge_asset(Fh2RetailUiBridge& bridge, const shift::vfs::VirtualFileSystem* vfs, std::string_view rel_path,
                       std::vector<uint8_t>& out) {
  out.clear();
  const std::string lo = lower_ascii(rel_path);
  const size_t slash = lo.find_last_of('/');
  const std::string base = (slash == std::string::npos) ? lo : lo.substr(slash + 1);

  auto try_zip = [&](shift::vfs::StreamingZipArchive& z) -> bool {
    if (!z.is_open()) return false;
    if (z.has_member(lo) && z.read_member(lo, out, nullptr)) return !out.empty();
    std::string matched;
    if (!base.empty() && z.find_by_basename(base, matched) && z.read_member(matched, out, nullptr)) {
      return !out.empty();
    }
    return false;
  };
  if (try_zip(bridge.horizon_zip)) return true;
  if (try_zip(bridge.tex_zip)) return true;
  if (try_zip(bridge.ui_zip)) return true;

  const shift::vfs::VirtualFileSystem* use_vfs = vfs ? vfs : bridge.vfs;
  if (use_vfs) {
    if (use_vfs->read_file(lo, out, nullptr) && !out.empty()) return true;
    if (use_vfs->read_file("media/ui/" + lo, out, nullptr) && !out.empty()) return true;
    if (use_vfs->read_file("media/ui/textures/" + lo, out, nullptr) && !out.empty()) return true;
    if (use_vfs->read_file("media/ui/textures/horizon/" + lo, out, nullptr) && !out.empty()) return true;
  }
  return false;
}

bool decode_xds_into_tile(std::span<const uint8_t> raw, MapTileRgba& dst) {
  fh1::XdsResult x = fh1::decode_xds(raw, /*base_only=*/true);
  if (x.levels.empty() || x.levels[0].rgba.empty()) return false;
  if (!x.header.gamma && x.header.format == 6u) {
    fh1::convert_linear_premul_to_srgb_straight(x.levels[0]);
  }
  dst.w = x.levels[0].width;
  dst.h = x.levels[0].height;
  dst.rgba = std::move(x.levels[0].rgba);
  dst.valid = (dst.w > 0u && dst.h > 0u);
  return dst.valid;
}

void downsample_halving_to_limit(fh1::RgbaImage& img, uint32_t max_dim) {
  while (img.width > max_dim || img.height > max_dim) {
    const uint32_t nw = std::max(1u, img.width >> 1u);
    const uint32_t nh = std::max(1u, img.height >> 1u);
    fh1::RgbaImage next{};
    next.width = nw;
    next.height = nh;
    next.rgba.resize(size_t(nw) * nh * 4u);
    for (uint32_t y = 0; y < nh; ++y) {
      const uint32_t sy0 = std::min(y * 2u, img.height - 1u);
      const uint32_t sy1 = std::min(y * 2u + 1u, img.height - 1u);
      for (uint32_t x0 = 0; x0 < nw; ++x0) {
        const uint32_t sx0 = std::min(x0 * 2u, img.width - 1u);
        const uint32_t sx1 = std::min(x0 * 2u + 1u, img.width - 1u);
        const uint8_t* p00 = &img.rgba[(size_t(sy0) * img.width + sx0) * 4u];
        const uint8_t* p10 = &img.rgba[(size_t(sy0) * img.width + sx1) * 4u];
        const uint8_t* p01 = &img.rgba[(size_t(sy1) * img.width + sx0) * 4u];
        const uint8_t* p11 = &img.rgba[(size_t(sy1) * img.width + sx1) * 4u];
        uint8_t* dst = &next.rgba[(size_t(y) * nw + x0) * 4u];
        for (int c = 0; c < 4; ++c) {
          dst[c] = uint8_t((uint32_t(p00[c]) + p10[c] + p01[c] + p11[c] + 2u) >> 2u);
        }
      }
    }
    img = std::move(next);
  }
}

ProfileColor xml_color_or(const audio::XmlNode* n, ProfileColor fb) {
  if (!n) return fb;
  return {
      uint8_t(std::clamp(int(std::lround(n->number("r", fb.r))), 0, 255)),
      uint8_t(std::clamp(int(std::lround(n->number("g", fb.g))), 0, 255)),
      uint8_t(std::clamp(int(std::lround(n->number("b", fb.b))), 0, 255)),
      uint8_t(std::clamp(int(std::lround(n->number("a", fb.a))), 0, 255)),
  };
}

void parse_fh2_map_profile_xml(std::string_view xml_text, Fh2MapProfile& out) {
  audio::XmlNode root;
  if (!audio::parse_xml(xml_text, root, nullptr)) return;
  const audio::XmlNode* profile = audio::iequals(root.name, "Profile") ? &root : root.child("Profile");
  if (!profile) return;
  out.parsed = true;
  for (const auto& g : profile->children) {
    if (!audio::iequals(g.name, "Group")) continue;
    const audio::XmlNode* filter = g.child("Filter");
    if (!filter) continue;
    const std::string tag = lower_ascii(filter->attr("tag"));
    const std::string val = lower_ascii(filter->attr("value"));
    if (tag == "road_type") {
      ProfileRoadStyle rs{};
      for (const auto& sym : g.children) {
        if (!audio::iequals(sym.name, "Symbolizer")) continue;
        const std::string st = lower_ascii(sym.attr("type"));
        const audio::XmlNode* sz = sym.child("Size");
        if (st.find("fade") != std::string::npos) {
          rs.outline_width = float(sz ? sz->number("value", 5.0) : 5.0);
          rs.edge = xml_color_or(sym.child("ColourPrimary"), rs.edge);
        } else if (st.rfind("line_coloured", 0) == 0) {
          rs.width = float(sz ? sz->number("value", 3.0) : 3.0);
          rs.edge = xml_color_or(sym.child("ColourPrimary"), rs.edge);
          rs.core = xml_color_or(sym.child("ColourSecondary"), rs.edge);
          rs.core.a = 255;
        }
      }
      out.roads[val] = rs;
    } else if (tag == "type" && (val == "route" || val == "track")) {
      for (const auto& sym : g.children) {
        if (!audio::iequals(sym.name, "Symbolizer")) continue;
        const std::string st = lower_ascii(sym.attr("type"));
        if (st.rfind("line_coloured", 0) == 0) {
          if (val == "route") {
            out.route_edge = xml_color_or(sym.child("ColourPrimary"), out.route_edge);
            out.route_core = xml_color_or(sym.child("ColourSecondary"), out.route_core);
          } else {
            out.track_edge = xml_color_or(sym.child("ColourPrimary"), out.track_edge);
            out.track_core = xml_color_or(sym.child("ColourSecondary"), out.track_core);
          }
        }
      }
    } else if (tag == "activity_type" || tag == "vehicle_type") {
      for (const auto& sym : g.children) {
        if (!audio::iequals(sym.name, "Symbolizer")) continue;
        const audio::XmlNode* atlas = sym.child("Atlas");
        if (!atlas) continue;
        if (!out.icon_cells.count(val)) {
          out.icon_cells[val] = {int(atlas->number("x", 0)), int(atlas->number("y", 0))};
        }
      }
    }
  }
}

void ensure_map_profiles_loaded(Fh2RetailUiBridge& bridge, const shift::vfs::VirtualFileSystem* vfs) {
  if (bridge.profiles_loaded) return;
  bridge.profiles_loaded = true;
  std::vector<uint8_t> bytes;
  if (read_bridge_asset(bridge, vfs, "media/ui/mapprofilefullscreen.xml", bytes) ||
      read_bridge_asset(bridge, vfs, "mapprofilefullscreen.xml", bytes)) {
    std::string_view sv(reinterpret_cast<const char*>(bytes.data()), bytes.size());
    parse_fh2_map_profile_xml(sv, bridge.full_profile);
  }
  if (read_bridge_asset(bridge, vfs, "media/ui/mapprofileminimap.xml", bytes) ||
      read_bridge_asset(bridge, vfs, "mapprofileminimap.xml", bytes)) {
    std::string_view sv(reinterpret_cast<const char*>(bytes.data()), bytes.size());
    parse_fh2_map_profile_xml(sv, bridge.mini_profile);
  }
}

void ensure_map_icon_sheets_loaded(Fh2RetailUiBridge& bridge, const shift::vfs::VirtualFileSystem* vfs,
                                   std::string_view lang) {
  const std::string lcode = lang.empty() ? std::string("EN") : upper_ascii(lang);
  if (bridge.icon_sheet_lang == lcode && (bridge.has_icon_sheet_large || bridge.has_icon_sheet_small)) {
    return;
  }
  bridge.icon_sheet_lang = lcode;
  auto load_sheet = [&](std::string_view filename, std::string_view atlas_key, std::array<float, 4>& out_uv) -> bool {
    const std::string key = std::string(atlas_key) + "." + lower_ascii(lcode);
    if (ui::atlas_find(key, out_uv)) return true;
    std::vector<uint8_t> raw;
    const std::string loc_p = "map/icons/mapicons/" + lower_ascii(lcode) + "/" + lower_ascii(filename);
    const std::string en_p = "map/icons/mapicons/en/" + lower_ascii(filename);
    bool got = false;
    if (bridge.horizon_zip.is_open()) {
      if (lcode != "EN" && bridge.horizon_zip.has_member(loc_p)) {
        got = bridge.horizon_zip.read_member(loc_p, raw, nullptr);
      }
      if (!got && bridge.horizon_zip.has_member(en_p)) {
        got = bridge.horizon_zip.read_member(en_p, raw, nullptr);
      }
    }
    if (!got) {
      got = (lcode != "EN" && read_bridge_asset(bridge, vfs, loc_p, raw)) ||
            read_bridge_asset(bridge, vfs, en_p, raw);
    }
    if (!got || raw.empty()) return false;
    fh1::XdsResult x = fh1::decode_xds(raw, /*base_only=*/true);
    if (x.levels.empty() || x.levels[0].rgba.empty()) return false;
    if (!x.header.gamma && x.header.format == 6u) {
      fh1::convert_linear_premul_to_srgb_straight(x.levels[0]);
    }
    fh1::RgbaImage img = std::move(x.levels[0]);
    downsample_halving_to_limit(img, 512u);
    return ui::atlas_image(key, img.width, img.height, img.rgba, out_uv, /*transient=*/false);
  };
  bridge.has_icon_sheet_large = load_sheet("MapIconSheet.xds", "fh2.map.icons.large", bridge.icon_sheet_large_uv);
  bridge.has_icon_sheet_small = load_sheet("MapIconSheetSmall.xds", "fh2.map.icons.small", bridge.icon_sheet_small_uv);
}

std::array<float, 4> map_icon_cell_uv(const std::array<float, 4>& sheet_uv, int cx, int cy) {
  const float du = (sheet_uv[2] - sheet_uv[0]) / 8.0f;
  const float dv = (sheet_uv[3] - sheet_uv[1]) / 8.0f;
  const float eps_u = du * 0.02f;
  const float eps_v = dv * 0.02f;
  return {
      sheet_uv[0] + float(cx) * du + eps_u,
      sheet_uv[1] + float(cy) * dv + eps_v,
      sheet_uv[0] + float(cx + 1) * du - eps_u,
      sheet_uv[1] + float(cy + 1) * dv - eps_v,
  };
}

std::pair<int, int> resolve_profile_icon_cell(const Fh2MapProfile& prof, std::string_view key, int def_x, int def_y) {
  if (auto it = prof.icon_cells.find(lower_ascii(key)); it != prof.icon_cells.end()) {
    return it->second;
  }
  return {def_x, def_y};
}

void ensure_low_map_loaded(Fh2RetailUiBridge& bridge, const shift::vfs::VirtualFileSystem* vfs) {
  if (bridge.low_map.attempted) return;
  bridge.low_map.attempted = true;
  std::vector<uint8_t> raw;
  if (read_bridge_asset(bridge, vfs, "map/background/low-0-0.xds", raw)) {
    (void)decode_xds_into_tile(raw, bridge.low_map);
  }
}

void detect_high_tile_order(Fh2RetailUiBridge& bridge) {
  if (bridge.high_tile_order != 0 || !bridge.horizon_zip.is_open()) return;
  // Probe an asymmetric (r=0, c=3) coordinate to tell high-{r}-{c}.xds from high-{c}-{r}.xds cleanly.
  if (bridge.horizon_zip.has_member("map/background/high-0-3.xds")) {
    bridge.high_tile_order = 1;
  } else if (bridge.horizon_zip.has_member("map/background/high-3-0.xds")) {
    bridge.high_tile_order = 2;
  } else {
    bridge.high_tile_order = 1;
  }
}

void ensure_high_tile_loaded(Fh2RetailUiBridge& bridge, const shift::vfs::VirtualFileSystem* vfs, int r, int c) {
  if (r < 0 || r >= Fh2RetailUiBridge::kHighRows || c < 0 || c >= Fh2RetailUiBridge::kHighCols) return;
  MapTileRgba& tile = bridge.high_tiles[size_t(r * Fh2RetailUiBridge::kHighCols + c)];
  if (tile.attempted) return;
  tile.attempted = true;
  detect_high_tile_order(bridge);

  const std::string rc_path = "map/background/high-" + std::to_string(r) + "-" + std::to_string(c) + ".xds";
  const std::string cr_path = "map/background/high-" + std::to_string(c) + "-" + std::to_string(r) + ".xds";
  const std::string& primary = (bridge.high_tile_order == 2) ? cr_path : rc_path;
  const std::string& fallback = (bridge.high_tile_order == 2) ? rc_path : cr_path;

  std::vector<uint8_t> raw;
  bool got = false;
  if (bridge.horizon_zip.is_open()) {
    if (bridge.horizon_zip.has_member(primary)) {
      got = bridge.horizon_zip.read_member(primary, raw, nullptr);
    } else if (bridge.horizon_zip.has_member(fallback)) {
      got = bridge.horizon_zip.read_member(fallback, raw, nullptr);
    }
  }
  if (!got) {
    got = read_bridge_asset(bridge, vfs, primary, raw) || read_bridge_asset(bridge, vfs, fallback, raw);
  }
  if (got && !raw.empty()) {
    (void)decode_xds_into_tile(raw, tile);
  }
}

inline void sample_tile_bilinear(const MapTileRgba& tile, float fx, float fy, uint8_t out_rgb[3]) {
  const float px = std::clamp(fx * float(tile.w) - 0.5f, 0.0f, float(tile.w - 1u));
  const float py = std::clamp(fy * float(tile.h) - 0.5f, 0.0f, float(tile.h - 1u));
  const uint32_t x0 = uint32_t(px);
  const uint32_t y0 = uint32_t(py);
  const uint32_t x1 = std::min(x0 + 1u, tile.w - 1u);
  const uint32_t y1 = std::min(y0 + 1u, tile.h - 1u);
  const float tx = px - float(x0);
  const float ty = py - float(y0);
  const float w00 = (1.0f - tx) * (1.0f - ty);
  const float w10 = tx * (1.0f - ty);
  const float w01 = (1.0f - tx) * ty;
  const float w11 = tx * ty;
  const uint8_t* p00 = &tile.rgba[(size_t(y0) * tile.w + x0) * 4u];
  const uint8_t* p10 = &tile.rgba[(size_t(y0) * tile.w + x1) * 4u];
  const uint8_t* p01 = &tile.rgba[(size_t(y1) * tile.w + x0) * 4u];
  const uint8_t* p11 = &tile.rgba[(size_t(y1) * tile.w + x1) * 4u];
  for (int ch = 0; ch < 3; ++ch) {
    const float v = p00[ch] * w00 + p10[ch] * w10 + p01[ch] * w01 + p11[ch] * w11;
    out_rgb[ch] = uint8_t(std::clamp(int(v + 0.5f), 0, 255));
  }
}

bool sample_map_uv_rgb(const Fh2RetailUiBridge& bridge, float u, float v, uint8_t out_rgb[3]) {
  const float cu = std::clamp(u, 0.0f, 0.99999f);
  const float cv = std::clamp(v, 0.0f, 0.99999f);
  const float gx = cu * float(Fh2RetailUiBridge::kHighCols);
  const float gy = cv * float(Fh2RetailUiBridge::kHighRows);
  const int c = std::clamp(int(gx), 0, Fh2RetailUiBridge::kHighCols - 1);
  const int r = std::clamp(int(gy), 0, Fh2RetailUiBridge::kHighRows - 1);
  const MapTileRgba& ht = bridge.high_tiles[size_t(r * Fh2RetailUiBridge::kHighCols + c)];
  if (ht.valid) {
    sample_tile_bilinear(ht, gx - float(c), gy - float(r), out_rgb);
    return true;
  }
  if (bridge.low_map.valid) {
    sample_tile_bilinear(bridge.low_map, cu, cv, out_rgb);
    return true;
  }
  out_rgb[0] = 18;
  out_rgb[1] = 32;
  out_rgb[2] = 48;
  return false;
}

bool update_map_viewport_composite(Fh2RetailUiBridge& bridge, const shift::vfs::VirtualFileSystem* vfs, float vis_u0,
                                   float vis_v0, float vis_u1, float vis_v1, std::array<float, 4>& out_uv) {
  ensure_low_map_loaded(bridge, vfs);
  const int c0 = std::clamp(int(std::floor(vis_u0 * float(Fh2RetailUiBridge::kHighCols))), 0,
                            Fh2RetailUiBridge::kHighCols - 1);
  const int c1 = std::clamp(int(std::floor(vis_u1 * float(Fh2RetailUiBridge::kHighCols))), 0,
                            Fh2RetailUiBridge::kHighCols - 1);
  const int r0 = std::clamp(int(std::floor(vis_v0 * float(Fh2RetailUiBridge::kHighRows))), 0,
                            Fh2RetailUiBridge::kHighRows - 1);
  const int r1 = std::clamp(int(std::floor(vis_v1 * float(Fh2RetailUiBridge::kHighRows))), 0,
                            Fh2RetailUiBridge::kHighRows - 1);
  uint32_t loaded_mask = bridge.low_map.valid ? (1u << 16u) : 0u;
  for (int r = r0; r <= r1; ++r) {
    for (int c = c0; c <= c1; ++c) {
      ensure_high_tile_loaded(bridge, vfs, r, c);
      const size_t idx = size_t(r * Fh2RetailUiBridge::kHighCols + c);
      if (bridge.high_tiles[idx].valid) loaded_mask |= (1u << uint32_t(idx));
    }
  }
  if (loaded_mask == 0u) return false;

  const bool same_view = bridge.viewport_valid && std::fabs(bridge.last_vis_u0 - vis_u0) < 1e-4f &&
                         std::fabs(bridge.last_vis_v0 - vis_v0) < 1e-4f &&
                         std::fabs(bridge.last_vis_u1 - vis_u1) < 1e-4f &&
                         std::fabs(bridge.last_vis_v1 - vis_v1) < 1e-4f &&
                         bridge.last_loaded_mask == loaded_mask;
  if (same_view && ui::atlas_find("fh2.map.viewport", out_uv)) {
    return true;
  }

  constexpr uint32_t W = Fh2RetailUiBridge::kMapViewW;
  constexpr uint32_t H = Fh2RetailUiBridge::kMapViewH;
  bridge.viewport_rgba.resize(size_t(W) * size_t(H) * 4u);
  const float du = (vis_u1 - vis_u0) / float(W);
  const float dv = (vis_v1 - vis_v0) / float(H);

  for (uint32_t y = 0; y < H; ++y) {
    const float v = vis_v0 + (float(y) + 0.5f) * dv;
    uint8_t* row = &bridge.viewport_rgba[size_t(y) * size_t(W) * 4u];
    for (uint32_t x = 0; x < W; ++x) {
      const float u = vis_u0 + (float(x) + 0.5f) * du;
      uint8_t rgb[3];
      (void)sample_map_uv_rgb(bridge, u, v, rgb);
      uint8_t* dst = row + size_t(x) * 4u;
      dst[0] = rgb[0];
      dst[1] = rgb[1];
      dst[2] = rgb[2];
      dst[3] = 255u;
    }
  }

  if (!ui::atlas_update("fh2.map.viewport", W, H, bridge.viewport_rgba, bridge.viewport_uv)) {
    return false;
  }
  bridge.viewport_valid = true;
  bridge.last_vis_u0 = vis_u0;
  bridge.last_vis_v0 = vis_v0;
  bridge.last_vis_u1 = vis_u1;
  bridge.last_vis_v1 = vis_v1;
  bridge.last_loaded_mask = loaded_mask;
  out_uv = bridge.viewport_uv;
  return true;
}

// Binds FH2's shared Anthem PlayerBar (MiddleRow CarInfo + BottomRow PlayerInfo/CreditInfo,
// hiding TopRow SP/MP wristband clutter and reflowing PlayerInfo left of CreditInfo with zero overlap).
void bind_anthem_player_bar(SceneScreen& sc, int player_bar, const Fh2RetailMenuContext& ctx) {
  if (player_bar < 0) return;
  const SceneDraw& sd = sc.scene();
  if (sd.scene()) {
    const int p_parent = sd.scene()->nodes[size_t(player_bar)].parent;
    if (p_parent >= 0) sc.show(p_parent, 1.0f);
  }
  sc.show(player_bar, 1.0f);
  sc.hide(child(sd, player_bar, "TopRow"));
  if (const int mid = child(sd, player_bar, "MiddleRow"); mid >= 0) {
    sc.show(mid, 1.0f);
    const int ci = child(sd, mid, "CarInfo");
    sc.show(ci, 1.0f);
    const int car_txt = child(sd, ci, "TEXT_CAR");
    sc.text(car_txt, clamp_text_width(sd, car_txt, ctx.car_name, 320.0f));
    if (const int cls_sm = child(sd, ci, "CLASS_SM"); cls_sm >= 0) {
      sc.show(cls_sm, 1.0f);
      const int grp = child(sd, cls_sm, "Group");
      const int pi_node = (grp >= 0) ? child(sd, grp, "TEXT_PI") : sd.find("TEXT_PI", cls_sm);
      sc.text(pi_node, std::to_string(ctx.car_pi));
      if (const int badge = sd.find("CLASS_A", cls_sm); badge >= 0) {
        sc.at(badge).texture = class_sm_texture(ctx.car_class);
      }
    }
  }
  if (const int bot = child(sd, player_bar, "BottomRow"); bot >= 0) {
    sc.show(bot, 1.0f);
    const std::string cr_str = format_credits(ctx.credits);
    float credit_left_x = 1140.0f;
    if (const int cr = child(sd, bot, "CreditInfo"); cr >= 0) {
      sc.show(cr, 1.0f);
      const int cr_txt = child(sd, cr, "TEXT_CR");
      const int cr_ico = child(sd, cr, "CreditIcon_38px");
      sc.text(cr_txt, cr_str);
      const float cr_w = (cr_txt >= 0) ? sd.measure(cr_txt, cr_str) : 64.0f;
      const float target_cr_x = 1234.0f - cr_w;
      const float orig_cr_x = (cr_txt >= 0) ? sd.at(cr_txt)[0] : 1205.0f;
      const float shift_cr = target_cr_x - orig_cr_x;
      sc.at(cr).dx = shift_cr;
      credit_left_x = (cr_ico >= 0) ? (sd.rect(cr_ico)[0] + shift_cr) : (target_cr_x - 32.0f);
    }
    const int sb1 = child(sd, bot, "SplitBar1");
    const float split_x = credit_left_x - 14.0f;
    if (sb1 >= 0) {
      sc.at(sb1).dx = split_x - sd.at(sb1)[0];
    }
    if (const int pi = child(sd, bot, "PlayerInfo"); pi >= 0) {
      sc.show(pi, 1.0f);
      const int ptxt = child(sd, pi, "TEXT_Player");
      sc.text(ptxt, ctx.player_name);
      const float pw = (ptxt >= 0) ? sd.measure(ptxt, ctx.player_name) : 96.0f;
      const float target_p_x = split_x - 16.0f - pw;
      const float orig_p_x = (ptxt >= 0) ? sd.at(ptxt)[0] : 1089.0f;
      sc.at(pi).dx = target_p_x - orig_p_x;
      if (const int wb = child(sd, pi, "Wristband"); wb >= 0) {
        sc.show(wb, 1.0f);
        if (const int lv = sd.find("Text", wb); lv >= 0) {
          sc.text(lv, std::to_string(std::max(1, ctx.driver_level)));
        }
      }
    }
    sc.hide(child(sd, bot, "TokenInfo"));
    sc.hide(child(sd, bot, "SplitBar2"));
  }
}

// Hides the inline scene ButtonBar placeholders (which have empty labels) and keeps its
// bottom ButtonGrad gradient so our FH2 help bar draws cleanly over it.
void prepare_inline_button_bar(SceneScreen& sc, int button_bar) {
  if (button_bar < 0) return;
  const SceneDraw& sd = sc.scene();
  sc.show(button_bar, 1.0f);
  sc.hide(child(sd, button_bar, "Buttons"));
}

// Draws FH2's real retail controller button glyphs + crisp localized Anthem help labels along
// the bottom edge, emitting kFh2HitHelpBtn HitZones on every rendered prompt pill.
void draw_fh2_help_bar(ui::List& out_ui, float fw, float fh,
                       const std::vector<std::pair<std::string, std::string>>& prompts) {
  const float s = fh / 720.0f;
  const SceneFrame f = hud_frame(HudAnchor::kBottomLeft, fw, fh, s);
  const float cy = 668.0f;
  const float r = 11.0f;
  float x = 76.0f;

  ui::TextStyle st{};
  st.font = ui::Font::kE;
  st.size = 13.5f * s;
  st.color = ui::rgba(246, 248, 252, 248);

  int hit_idx = 0;
  for (const auto& [btn, label] : prompts) {
    if (label.empty()) continue;
    const float hw = ui4::button_glyph_half_width(btn.c_str(), r);
    const float gcx = x + hw;
    const float lbl_x = gcx + hw + 8.0f;
    const float tw_px = ui::List::measure(label, st);
    const float tw_c = tw_px / std::max(0.1f, s);

    const float px0 = f.x(x - 6.0f);
    const float py0 = f.y(cy - 14.0f);
    const float px1 = f.x(lbl_x + tw_c + 12.0f);
    const float py1 = f.y(cy + 14.0f);
    out_ui.rect(px0, py0, px1, py1, ui::rgba(10, 14, 22, 170), 4.0f * s);
    out_ui.add_hit(px0, py0, px1, py1, kFh2HitHelpBtn, hit_idx++);
    ui4::button_glyph(out_ui, f.x(gcx), f.y(cy), r * s, btn.c_str());
    out_ui.text(f.x(lbl_x), f.y(cy - 6.5f), label, st);
    x = lbl_x + tw_c + 24.0f;
  }
}

// --- 947_HUD GAUGE_ANALOG (FH2 Anthem) ------------------------------------

constexpr float kFh2DialZero = 2.34f;
constexpr float kFh2BandInner = 59.0f;
constexpr float kFh2BandOuter = 84.0f;
constexpr int kFh2BandSteps = 8;
constexpr uint32_t kFh2Orange = ui::rgba(255, 138, 0, 255);
constexpr uint32_t kFh2RedZone = ui::rgba(255, 42, 42, 255);
constexpr uint32_t kFh2LeadingZero = ui::rgba(215, 215, 220, 82);
constexpr uint32_t kFh2White = ui::rgba(255, 255, 255, 255);

float fh2_dial_angle(double v_krpm, const DialScale& ds) {
  const double t = std::clamp(v_krpm / double(ds.top), 0.0, 1.0);
  return kFh2DialZero - 2.0f * kFh2DialZero * float(t);
}

void fh2_place_slots(SceneScreen& sc, int group, const std::vector<float>& angles) {
  const SceneDraw& sd = sc.scene();
  const std::vector<int> slots = sd.children_of(group);
  for (size_t i = 0; i < slots.size(); ++i) {
    const int rot = child(sd, slots[i], "rotation");
    if (i >= angles.size() || rot < 0) {
      sc.hide(slots[i]);
      continue;
    }
    sc.at(rot).turn = angles[i] - sd.angle(rot);
  }
}

bool draw_fh2_gauge_analog(ui::List& l, const Fh2RetailHudInput& in, const SceneFrame& f) {
  SceneScreen sc(kHudScene);
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  const int gauge = sc.node("GAUGE_ANALOG");
  const int rpm_root = child(sd, gauge, "RPM_ANALOG");
  const int elements = child(sd, rpm_root, "Elements");
  if (gauge < 0 || elements < 0) return false;

  const DialScale ds = dial_scale(in.redline_rpm);
  const int marks = ds.top / ds.step;
  const int numerals = ds.last / ds.step;

  std::vector<float> large, mid, small;
  for (int i = 0; i <= marks; ++i) large.push_back(fh2_dial_angle(i * ds.step, ds));
  for (int i = 0; i < marks; ++i) {
    mid.push_back(fh2_dial_angle((i + 0.5) * ds.step, ds));
    small.push_back(fh2_dial_angle((i + 0.25) * ds.step, ds));
    small.push_back(fh2_dial_angle((i + 0.75) * ds.step, ds));
  }
  fh2_place_slots(sc, child(sd, elements, "Large_Hatches"), large);
  fh2_place_slots(sc, child(sd, elements, "Mid_Hatches"), mid);
  fh2_place_slots(sc, child(sd, elements, "Small_Hatches"), small);

  const int numbers = child(sd, elements, "Numbers");
  const std::vector<int> num_slots = sd.children_of(numbers);
  for (size_t i = 0; i < num_slots.size(); ++i) {
    const int rot = child(sd, num_slots[i], "rotation");
    const int txt = child(sd, rot, "Text");
    if (int(i) > numerals || rot < 0 || txt < 0) {
      sc.hide(num_slots[i]);
      continue;
    }
    const float turn = large[i] - sd.angle(rot);
    sc.at(rot).turn = turn;
    sc.text(txt, std::to_string(int(i) * ds.step));
    sc.at(txt).extra_angle = -(sd.angle(txt) + turn);
  }

  // Hide unclipped half-ring sprites under _P_Tach_Needle so exact clipped arcs render below.
  const int needle = child(sd, elements, "_P_Tach_Needle");
  if (needle >= 0) {
    sc.hide(child(sd, needle, "rotation"));
    sc.hide(child(sd, needle, "rotation2"));
    sc.hide(child(sd, needle, "Redline"));
    sc.at(needle).turn = fh2_dial_angle(in.rpm / 1000.0, ds);
    if (const int bar = child_path(sd, needle, "Group/Rectangle"); bar >= 0) {
      sc.at(bar).dy = -14.0f;
    }
    const int swooshes = child_path(sd, needle, "Group/Swooshes");
    const float rate = float(std::clamp(in.rpm_rate / 6000.0, -1.0, 1.0));
    if (const int up = child_path(sd, swooshes, "Up/Uptrail"); up >= 0) {
      sc.at(up).alpha = std::max(0.0f, rate);
      sc.at(up).dx = 18.0f;
      sc.at(up).dy = 1.0f;
    }
    if (const int dn = child_path(sd, swooshes, "Down/DownTrail"); dn >= 0) {
      sc.at(dn).alpha = std::max(0.0f, -rate);
      sc.at(dn).dx = -18.0f;
      sc.at(dn).dy = 1.0f;
    }
  }
  if (const int rpm_mph = child(sd, elements, "RPM_and_MPH"); rpm_mph >= 0) {
    sc.hide(child(sd, rpm_mph, "Redline"));
  }

  // Speed: 3 digits, dimmed leading zeros.
  const double shown = in.metric_units ? std::fabs(in.speed_kmh) : std::fabs(in.speed_kmh) * 0.62137119;
  const int v = std::min(999, int(std::lround(shown)));
  char digits[8];
  std::snprintf(digits, sizeof(digits), "%03d", v);
  const int lead = (v >= 100) ? 0 : (v >= 10) ? 1 : 2;
  const int speedo = child_path(sd, child(sd, gauge, "Speedo"), "Group");
  for (int i = 0; i < 3; ++i) {
    const int d = child(sd, speedo, "digit" + std::to_string(i));
    sc.text(d, std::string(1, digits[i]));
    if (d >= 0 && i < lead) sc.at(d).tint = kFh2LeadingZero;
  }
  const std::string unit_lbl = in.metric_units ? loc_upper(in.loc, "Activities", "IDS_KmPerHour", "KM/H")
                                               : loc_upper(in.loc, "Activities", "IDS_Mph", "MPH");
  sc.text(child(sd, gauge, "TEXT_SPEED_UNIT_ANALOG"), unit_lbl);

  // Gear indicator: bind pre-rendered yellow gear sprites directly.
  const int gear = child(sd, gauge, "TEXT_GEAR_ANALOG");
  sc.hide(gear);
  const int clamped_gear = std::clamp(in.gear, -1, 8);
  const std::string gear_str =
      (clamped_gear < 0) ? "R" : (clamped_gear == 0) ? "N" : std::to_string(clamped_gear);
  const std::string gear_tex = "HUD/DIALS/HUD_DIAL_DIGITAL_GEAR_" + gear_str;
  bool bound_gear_sprite = false;
  std::function<void(int)> bind_gear_sprites = [&](int n) {
    const std::string tk = lower_ascii(sd.texture_key_of(n));
    if (tk.find("hud_dial_digital_gear_") != std::string::npos) {
      sc.show(n, 1.0f);
      sc.at(n).texture = gear_tex;
      bound_gear_sprite = true;
    }
    for (int c : sd.children_of(n)) bind_gear_sprites(c);
  };
  bind_gear_sprites(gauge);
  if (!bound_gear_sprite && gear >= 0) {
    sc.show(gear, 1.0f);
    sc.text(gear, gear_str);
    sc.at(gear).tint = kFh2White;
  }

  // ASSIST_ICONS
  const int assists = child(sd, gauge, "ASSIST_ICONS");
  auto bind_assist = [&](std::string_view name, std::string_view off_name, bool enabled, bool active) {
    const int a = child(sd, assists, name);
    if (a < 0) return;
    if (!enabled) {
      sc.hide(a);
      return;
    }
    sc.show(a, 1.0f);
    sc.hide(child(sd, a, off_name));
    sc.hide(child(sd, a, "Rectangle_OFF"));
    if (const int on = child(sd, a, "Rectangle_ON"); on >= 0) {
      sc.show(on, active ? 1.0f : 0.35f);
      sc.at(on).tint = active ? kFh2White : ui::rgba(136, 142, 152, 255);
    }
    if (const int glow = child(sd, a, "Glow"); glow >= 0) {
      if (active) sc.show(glow, 0.85f);
      else sc.hide(glow);
    }
  };
  bind_assist("HUD_ABS", "ABSOff", in.abs_enabled, in.abs_active);
  bind_assist("HUD_TCS", "TCS_OFF", in.tcs_enabled, in.tcs_active);
  bind_assist("HUD_STM", "Rectangle_OFF", in.stm_enabled, in.stm_active);
  sc.hide(child(sd, assists, "HUD_SHIFT_LIGHT"));
  sc.hide(child(sd, gauge, "FUEL_ANALOG"));

  const std::vector<int> over = {child(sd, elements, "Large_Hatches"), child(sd, elements, "Mid_Hatches"),
                                 child(sd, elements, "Small_Hatches"), numbers, needle};
  for (int n : over) {
    if (n >= 0) sc.at(n).visible = false;
  }
  const int drawn = sc.draw(l, f, gauge);

  // Clipped RPM sweep and redline arcs inside MainBackRing's radius [59..84 px].
  const auto hub = sd.at(rpm_root);
  const float hx = f.x(hub[0]);
  const float hy = f.y(hub[1]);
  const float a_start = -kFh2DialZero;
  const float a_rpm = -fh2_dial_angle(in.rpm / 1000.0, ds);
  const float a_red0 = -fh2_dial_angle(in.redline_rpm / 1000.0, ds);
  const float a_end = kFh2DialZero;

  const float fill_end = std::clamp(a_rpm, a_start, a_end);
  if (fill_end > a_start + 0.02f) {
    for (int i = 0; i < kFh2BandSteps; ++i) {
      const float k = float(i) / float(kFh2BandSteps - 1);
      const float r = kFh2BandInner + (kFh2BandOuter - kFh2BandInner) * (float(i) + 0.5f) / float(kFh2BandSteps);
      const float a = 0.14f + 0.44f * k;
      l.arc(hx, hy, r * f.s, ((kFh2BandOuter - kFh2BandInner) / float(kFh2BandSteps)) * f.s + 0.5f, a_start, fill_end,
            ui::fade(kFh2Orange, a), true);
    }
    l.arc(hx, hy, (kFh2BandOuter + 1.25f) * f.s, 2.5f * f.s, a_start, fill_end, ui::fade(kFh2White, 0.92f), true);
  }
  if (a_end > a_red0 + 0.02f) {
    for (int i = 0; i < kFh2BandSteps; ++i) {
      const float k = float(i) / float(kFh2BandSteps - 1);
      const float r = kFh2BandInner + (kFh2BandOuter - kFh2BandInner) * (float(i) + 0.5f) / float(kFh2BandSteps);
      const float a = 0.28f + 0.56f * k;
      l.arc(hx, hy, r * f.s, ((kFh2BandOuter - kFh2BandInner) / float(kFh2BandSteps)) * f.s + 0.5f, a_red0, a_end,
            ui::fade(kFh2RedZone, a), true);
    }
    l.arc(hx, hy, (kFh2BandOuter + 1.25f) * f.s, 2.5f * f.s, a_red0, a_end, ui::fade(kFh2RedZone, 0.98f), true);
  }

  for (int n : over) {
    if (n < 0) continue;
    sc.at(n).visible.reset();
    sc.draw(l, f, n);
  }
  return drawn > 0;
}

// --- 947_HUD Race Blocks (EndConditionBlock, PlaceBlock, HUDTimes, PositionIndicators) ---

bool draw_fh2_race_blocks(ui::List& l, const Fh2RetailHudInput& in, float fw, float fh, float sc_val) {
  SceneScreen sc(kHudScene);
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  sc.bindings().fit_text = false;

  const SceneFrame tl = hud_frame(HudAnchor::kTopLeft, fw, fh, sc_val);
  const SceneFrame tr = hud_frame(HudAnchor::kTopRight, fw, fh, sc_val);

  // 1. EndConditionBlock (top-left)
  if (const int ec = sc.node("EndConditionBlock"); ec >= 0) {
    sc.show(ec, 1.0f);
    const int units = child(sd, ec, "TEXT_ENDCON_UNITS");
    const int cur = child(sd, ec, "TEXT_ENDCON_CURRENT");
    const int slash = child(sd, ec, "TEXT_ENDCON_SLASH");
    const int fin = child(sd, ec, "TEXT_ENDCON_FINAL");
    if (in.circuit) {
      const std::string u_str = loc_upper(in.loc, "InGame", "IDS_Laps", "LAPS");
      const std::string c_str = std::to_string(std::clamp(in.lap, 1, std::max(1, in.total_laps)));
      const std::string s_str = "/";
      const std::string f_str = std::to_string(std::max(1, in.total_laps));
      sc.text(units, u_str);
      sc.text(cur, c_str);
      sc.text(slash, s_str);
      sc.text(fin, f_str);
      if (units >= 0 && cur >= 0 && slash >= 0 && fin >= 0) {
        const float ux = sd.at(units)[0];
        const float uw = sd.measure(units, u_str);
        const float cw = sd.measure(cur, c_str);
        const float sw = sd.measure(slash, s_str);
        const float fw_txt = sd.measure(fin, f_str);
        const float cur_right = ux + uw + 14.0f + cw;
        const float slash_right = cur_right + 4.0f + sw;
        const float fin_right = slash_right + 4.0f + fw_txt;
        sc.at(cur).dx = cur_right - sd.at(cur)[0];
        sc.at(slash).dx = slash_right - sd.at(slash)[0];
        sc.at(fin).dx = fin_right - sd.at(fin)[0];
      }
    } else {
      const std::string pct = std::to_string(int(std::lround(std::clamp(in.progress_01, 0.0, 1.0) * 100.0))) + "%";
      const std::string lbl = loc_upper(in.loc, "InGame", "IDS_Progress", "PROGRESS");
      sc.text(units, pct);
      sc.text(cur, lbl);
      sc.hide(slash);
      sc.hide(fin);
      if (units >= 0 && cur >= 0) {
        const float ux = sd.at(units)[0];
        const float uw = sd.measure(units, pct);
        const float lw = sd.measure(cur, lbl);
        sc.at(cur).dx = (ux + uw + 14.0f + lw) - sd.at(cur)[0];
      }
    }
    sc.draw(l, tl, ec);
  }

  // 2. HUDTimes (top-left under EndConditionBlock)
  if (const int lines = child_path(sd, sc.node("HUDTimes"), "HUDTimes"); lines >= 0) {
    struct Row {
      std::string title;
      std::string value;
    };
    std::vector<Row> rows;
    rows.push_back({loc_upper(in.loc, "InGame", "IDS_Race", "RACE"), hud_clock(in.race_clock_s)});
    if (in.circuit) {
      rows.push_back({loc_upper(in.loc, "InGame", "IDS_CurrentLapTimeLabel", "LAP"), hud_clock(in.current_lap_s)});
      if (in.last_lap_s > 0.01) {
        rows.push_back({loc_upper(in.loc, "InGame", "IDS_Last", "LAST"), hud_clock(in.last_lap_s)});
      }
      if (in.best_lap_s > 0.01) {
        rows.push_back({loc_upper(in.loc, "InGame", "IDS_Best", "BEST"), hud_clock(in.best_lap_s)});
      }
    }
    for (int i = 0; i < 5; ++i) {
      const std::string n = std::to_string(i + 1);
      const int line = child(sd, lines, "LINE" + n);
      if (line < 0) continue;
      if (i >= int(rows.size())) {
        sc.hide(line);
        continue;
      }
      sc.show(line, 1.0f);
      const int title = child(sd, line, "TEXT_TITLE_" + n);
      const int vg = child(sd, line, "value");
      const int val = child(sd, vg, "TEXT_VALUE_" + n);
      sc.show(title, 1.0f);
      sc.show(vg, 1.0f);
      sc.show(val, 1.0f);
      sc.text(title, rows[size_t(i)].title);
      sc.text(val, rows[size_t(i)].value);
      for (int c : sd.children_of(vg)) {
        if (c != val) sc.hide(c);
      }
      if (const int bar = child(sd, line, "Bar"); bar >= 0) {
        sc.show(bar, 0.55f);
        sc.at(bar).tint = ui::rgba(14, 18, 26, 255);
        sc.at(bar).visible_width = 172.0f;
      }
    }
    sc.draw(l, tl, lines);
  }

  // 3. PlaceBlock (top-right)
  if (const int pb = sc.node("PlaceBlock"); pb >= 0) {
    sc.show(pb, 1.0f);
    const int lbl = child(sd, pb, "TEXT_PLACE_LABEL");
    const int pos = child(sd, pb, "TEXT_PLACE");
    const int slash = child(sd, pb, "TEXT_PLACE_SLASH");
    const int maxn = child(sd, pb, "TEXT_PLACE_MAX");
    const std::string p_str = std::to_string(std::max(1, in.place));
    const std::string m_str = std::to_string(std::max(1, in.total_cars));
    sc.show(lbl, 1.0f);
    sc.show(pos, 1.0f);
    sc.show(slash, 1.0f);
    sc.show(maxn, 1.0f);
    sc.text(lbl, loc_upper(in.loc, "InGame", "IDS_Place", "POS"));
    sc.text(pos, p_str);
    sc.text(slash, "/");
    sc.text(maxn, m_str);
    if (lbl >= 0 && pos >= 0) {
      const float pw = sd.measure(pos, p_str);
      const float target_lbl_right = sd.at(pos)[0] - pw - 10.0f;
      sc.at(lbl).dx = target_lbl_right - sd.at(lbl)[0];
    }
    sc.draw(l, tr, pb);
  }

  // 4. PositionIndicators (top-right live 4-driver standings ribbon below PlaceBlock).
  if (!in.standings.empty()) {
    const int pi_root = sc.node("PositionIndicators");
    const int bars = child(sd, pi_root, "LeaderboardBars");
    if (pi_root >= 0 && bars >= 0) {
      sc.show(pi_root, 1.0f);
      sc.at(pi_root).dy = 22.0f;
      const std::vector<int> slots = sd.children_of(bars);
      std::vector<size_t> pick;
      const size_t n = in.standings.size();
      size_t me = 0;
      for (size_t i = 0; i < n; ++i) {
        if (in.standings[i].player) me = i;
      }
      if (n <= 4 || me < 3) {
        for (size_t i = 0; i < std::min<size_t>(n, 4); ++i) pick.push_back(i);
      } else {
        const size_t last = std::min(n - 1, me + 1);
        pick = {0, last - 2, last - 1, last};
      }

      for (size_t k = 0; k < slots.size(); ++k) {
        if (k >= pick.size()) {
          sc.hide(slots[k]);
          continue;
        }
        sc.show(slots[k], 1.0f);
        sc.hide(child(sd, slots[k], "M_LOB_Mic"));
        sc.hide(child(sd, slots[k], "HUDPositionTime"));
        const RaceHudRow& row = in.standings[pick[k]];
        const int bar_grp = child_path(sd, slots[k], "HUDPositionBar/Bar");
        sc.show(bar_grp, 1.0f);
        sc.hide(child(sd, bar_grp, "icon"));
        std::string gname = row.name;
        if (gname.size() > 16) gname = gname.substr(0, 15) + ".";
        sc.text(child(sd, bar_grp, "TEXT_GAMERTAG"), gname);
        sc.text(child(sd, bar_grp, "TEXT_POSITION"), std::to_string(row.place));
        if (const int bg1 = child_path(sd, bar_grp, "Bar/Bar"); bg1 >= 0) {
          sc.show(bg1, row.player ? 0.90f : 0.62f);
          sc.at(bg1).tint = row.player ? ui::rgba(244, 132, 16, 255) : ui::rgba(14, 18, 26, 255);
          sc.at(bg1).visible_width = 216.0f;
          sc.at(bg1).dx = (1204.0f - 216.0f) - sd.rect(bg1)[0];
        }
        if (const int bg2 = child_path(sd, bar_grp, "Bar/Bar2"); bg2 >= 0) {
          sc.show(bg2, row.player ? 0.95f : 0.45f);
          sc.at(bg2).tint = row.player ? ui::rgba(255, 164, 32, 255) : ui::rgba(255, 255, 255, 255);
        }
      }
      sc.draw(l, tr, pi_root);
    }
  }
  return true;
}

// --- 947_HUD DrivingSkill (Skill Chain + Timer Bar + 2X Skill Song Gold State) ---

void draw_fh2_skill_chain(ui::List& l, const Fh2RetailHudInput& in, float fw, float fh, float sc_val) {
  if (!in.show_skill_chain || in.skill_points <= 0) return;
  SceneScreen sc(kHudScene);
  if (!sc.ok()) return;
  const SceneDraw& sd = sc.scene();
  const int root = sc.node("DrivingSkill");
  if (root < 0) return;
  const SceneFrame top = hud_frame(HudAnchor::kTop, fw, fh, sc_val);
  sc.bindings().fit_text = false;
  sc.show(root, 1.0f);

  const uint32_t score_col = in.skill_song_active ? ui::rgba(255, 224, 68, 255) : ui::rgba(255, 212, 36, 255);
  const int comp = child(sd, root, "CompleteComponent");
  const int sg = child(sd, comp, "ScoreGroup");
  const int sg_anim = child(sd, sg, "anim_helper");
  if (sg_anim >= 0) {
    sc.show(sg_anim, 1.0f);
    const int tot = child_path(sd, sg_anim, "Total/anim_helper");
    sc.show(tot, 1.0f);
    const int t_tot = child(sd, tot, "TEXT_TOTAL");
    const std::string pts_str = format_credits(in.skill_points);
    sc.show(t_tot, 1.0f);
    sc.text(t_tot, pts_str);
    sc.at(t_tot).tint = score_col;

    const int mult = child_path(sd, sg_anim, "Multiplier/anim_helper");
    sc.show(mult, 1.0f);
    sc.hide(child_path(sd, sg_anim, "Multiplier/Flash"));
    sc.hide(child_path(sd, sg_anim, "Total/Flash"));
    const int tx = child(sd, mult, "TEXT_X");
    const int tm = child_path(sd, mult, "anim_helper/TEXT_MULTIPLIER");
    char mbuf[16];
    std::snprintf(mbuf, sizeof(mbuf), "%.1f", std::max(1.0f, in.skill_mult));
    sc.show(tx, 1.0f);
    sc.text(tx, "x");
    sc.show(tm, 1.0f);
    sc.text(tm, mbuf);
    if (in.skill_song_active) {
      if (tx >= 0) sc.at(tx).tint = ui::rgba(255, 232, 92, 255);
      if (tm >= 0) sc.at(tm).tint = ui::rgba(255, 232, 92, 255);
    }
    if (const int bg = child(sd, mult, "Skill_Mutliply_BG"); bg >= 0) {
      sc.show(bg, in.skill_song_active ? 0.92f : 0.72f);
      if (in.skill_song_active) sc.at(bg).tint = ui::rgba(212, 146, 16, 255);
    }
    if (t_tot >= 0 && tx >= 0) {
      const float pw = sd.measure(t_tot, pts_str);
      sc.at(t_tot).dx = (sd.at(tx)[0] - 18.0f - pw) - sd.at(t_tot)[0];
    }
  }

  const int sk1 = child_path(sd, comp, "SkillGroup/Skill1");
  const int sk2 = child_path(sd, comp, "SkillGroup/Skill2");
  sc.hide(sk2);
  if (sk1 >= 0) {
    sc.hide(child(sd, sk1, "Flash"));
    const int a1 = child(sd, sk1, "anim_helper");
    sc.show(a1, 1.0f);
    const int sk = child(sd, a1, "Skill");
    sc.show(sk, 1.0f);
    sc.hide(child(sd, sk, "ComboIcon"));
    const std::string lbl =
        in.skill_label.empty() ? loc_upper(in.loc, "Skills", "IDS_Skill_Drift", "DRIFT") : upper_ascii(in.skill_label);
    sc.text(child(sd, sk, "TEXT_POP_SKILLNAME"), lbl);
    sc.text(child(sd, sk, "SkillValue"), "");
    if (const int bg = child(sd, sk, "Skill_Combo_BG"); bg >= 0) {
      sc.show(bg, 0.68f);
      if (in.skill_song_active) sc.at(bg).tint = ui::rgba(48, 34, 8, 255);
      sc.at(bg).visible_width = 216.0f;
      sc.at(bg).dx = (640.0f - 108.0f) - sd.rect(bg)[0];
    }
  }
  sc.draw(l, top, root);

  // Skill chain bank timer progress bar + optional 2X SKILL SONG gold pill cleanly beneath DrivingSkill.
  const float bar_w = 210.0f * sc_val;
  const float bar_h = 4.5f * sc_val;
  const float bar_x0 = top.x(640.0f) - 0.5f * bar_w;
  const float bar_y0 = top.y(144.0f);
  const float t01 = std::clamp(in.skill_timer_01, 0.0f, 1.0f);
  if (t01 > 0.005f) {
    l.rect(bar_x0 - 1.0f * sc_val, bar_y0 - 1.0f * sc_val, bar_x0 + bar_w + 1.0f * sc_val,
           bar_y0 + bar_h + 1.0f * sc_val, ui::rgba(10, 14, 20, 185), 2.5f * sc_val);
    const uint32_t fill_col =
        in.skill_song_active ? ui::rgba(255, 214, 48, 252)
                             : (t01 < 0.28f ? ui::rgba(255, 86, 48, 250) : ui::rgba(255, 168, 24, 248));
    l.rect(bar_x0, bar_y0, bar_x0 + bar_w * t01, bar_y0 + bar_h, fill_col, 2.0f * sc_val);
  }
  if (in.skill_song_active) {
    const std::string song_lbl = loc_upper(in.loc, "Skills", "IDS_SkillSong", "2X SKILL SONG");
    ui::TextStyle sst{};
    sst.font = ui::Font::kE;
    sst.size = 11.0f * sc_val;
    sst.align = ui::Align::kCenter;
    sst.color = ui::rgba(20, 14, 4, 255);
    const float pw = std::max(122.0f * sc_val, ui::List::measure(song_lbl, sst) + 22.0f * sc_val);
    const float ph = 18.0f * sc_val;
    const float px0 = top.x(640.0f) - 0.5f * pw;
    const float py0 = bar_y0 + bar_h + 5.0f * sc_val;
    l.rect(px0, py0, px0 + pw, py0 + ph, ui::rgba(255, 208, 42, 248), 3.0f * sc_val, ui::rgba(232, 148, 16, 248));
    l.frame(px0, py0, px0 + pw, py0 + ph, ui::rgba(255, 246, 186, 245), 1.0f * sc_val, 3.0f * sc_val);
    l.text(top.x(640.0f), py0 + 3.5f * sc_val, song_lbl, sst);
  }
}

// --- 947_HUD Notifications (Priority Queue: Speed Trap > Barn/Board > Skill Banked > Fast Travel > Radio) ---

bool draw_fh2_radio_toast_scene(ui::List& l, const Fh2RetailHudInput& in, float fw, float fh, float sc_val) {
  const float alpha = std::clamp(in.radio_toast_alpha > 0.0f ? in.radio_toast_alpha : 1.0f, 0.0f, 1.0f);
  if (alpha <= 0.01f) return false;
  SceneScreen sc("H_RADIO_ONLY");
  const int rs = sc.ok() ? sc.node("RadioStation") : -1;
  if (!sc.ok() || rs < 0) return false;
  const SceneDraw& sd = sc.scene();
  const SceneFrame f = SceneScreen::frame(fw, fh);
  sc.bindings().fit_text = false;
  sc.bindings().opacity = alpha;
  sc.hide(sc.node("HUDInstruction"));

  const int content = sc.node("CompleteElement/Content", rs);
  if (content >= 0) sc.show(content, 1.0f);
  const int logos = sc.node("RSLogos", content);
  const int off_grp = sc.node("RadioOffIcon", logos);
  const bool radio_off = in.radio_track.empty() && lower_ascii(in.radio_station).find("off") != std::string::npos;
  if (radio_off) {
    if (logos >= 0) {
      for (int c : sd.children_of(logos)) {
        if (c != off_grp) sc.hide(c);
      }
    }
    if (off_grp >= 0) {
      sc.show(off_grp, 1.0f);
      sc.text(sc.node("Text", off_grp),
              in.radio_station.empty() ? loc_upper(in.loc, "InGame", "IDS_RadioOff", "RADIO OFF") : in.radio_station);
    }
    sc.hide(sc.node("Track", content));
    sc.hide(sc.node("Artist", content));
  } else {
    sc.hide(off_grp);
    if (logos >= 0) {
      bool shown_one = false;
      for (int c : sd.children_of(logos)) {
        if (c == off_grp) continue;
        if (!shown_one) {
          sc.show(c, 1.0f);
          shown_one = true;
        } else {
          sc.hide(c);
        }
      }
    }
    const std::string track_s =
        in.radio_track.empty() ? loc_upper(in.loc, "Radio", "IDS_HorizonRadio", "HORIZON RADIO") : in.radio_track;
    const std::string station_s =
        in.radio_station.empty() ? loc_upper(in.loc, "Radio", "IDS_HorizonPulse", "HORIZON PULSE") : in.radio_station;
    if (const int trk = sc.node("Track", content); trk >= 0) {
      sc.show(trk, 1.0f);
      const int tt = sc.node("Text", trk);
      const int tb = sc.node("Bar", trk);
      sc.text(tt, track_s);
      if (tb >= 0 && tt >= 0) {
        const float tw = sd.measure(tt, track_s);
        const auto br = sd.rect(tb);
        sc.at(tb).dx = (sd.at(tt)[0] - tw - 18.0f) - br[0];
        sc.at(tb).visible_width = std::clamp(tw + 32.0f, 84.0f, std::max(84.0f, br[2] - br[0]));
        sc.at(tb).tint = ui::rgba(16, 20, 28, 240);
      }
    }
    if (const int art = sc.node("Artist", content); art >= 0) {
      sc.show(art, 1.0f);
      const int at = sc.node("Text", art);
      const int ab = sc.node("Bar", art);
      sc.text(at, station_s);
      if (ab >= 0 && at >= 0) {
        const float aw = sd.measure(at, station_s);
        const auto br = sd.rect(ab);
        sc.at(ab).dx = (sd.at(at)[0] - aw - 18.0f) - br[0];
        sc.at(ab).visible_width = std::clamp(aw + 32.0f, 84.0f, std::max(84.0f, br[2] - br[0]));
        sc.at(ab).tint = ui::rgba(246, 134, 18, 248);
      }
    }
  }
  (void)sc_val;
  return sc.draw(l, f, rs) > 0;
}

bool draw_fh2_speed_camera_native(ui::List& l, const Fh2RetailHudInput& in, float fw, float fh, float sc_val) {
  SceneScreen sc(kHudScene);
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  const int root = sc.node("SpeedCamera");
  const int group = child(sd, root, "SpeedGroup");
  if (root < 0 || group < 0) return false;

  const double val = in.metric_units ? in.speed_trap_kmh : (in.speed_trap_kmh * 0.62137119);
  char sbuf[32];
  std::snprintf(sbuf, sizeof(sbuf), "%.1f", val);
  const std::string unit_s = in.metric_units ? loc_upper(in.loc, "Activities", "IDS_KmPerHour", "KM/H")
                                             : loc_upper(in.loc, "Activities", "IDS_Mph", "MPH");
  const std::string title_s = in.speed_trap_name.empty()
                                  ? loc_upper(in.loc, "Activities", "IDS_Description_SpeedCamera", "SPEED TRAP")
                                  : upper_ascii(in.speed_trap_name);
  const std::string new_pb_s = loc_upper(in.loc, "Activities", "IDS_NewPB", "NEW PB!");

  sc.bindings().fit_text = false;
  sc.show(root, 1.0f);
  sc.show(group, 1.0f);
  if (const int title = child(sd, group, "Title"); title >= 0) {
    show_subtree_raised(sc, title, 1.0f);
    sc.text(child(sd, title, "Text"), title_s);
  }
  if (const int speed = child(sd, group, "Speed"); speed >= 0) {
    show_subtree_raised(sc, speed, 1.0f);
    sc.text(child(sd, speed, "speed"), sbuf);
    sc.text(child(sd, speed, "mph"), unit_s);
  }
  sc.hide(child(sd, group, "SpeedPB"));
  if (const int icon = child(sd, group, "PBIcon"); icon >= 0) {
    if (in.speed_trap_pb) {
      show_subtree_raised(sc, icon, 1.0f);
      sc.text(child(sd, icon, "NEW_PB"), new_pb_s);
    } else {
      sc.hide(icon);
    }
  }
  sc.hide(child(sd, root, "CompLines"));
  sc.hide(child(sd, root, "Summary"));
  sc.hide(child(sd, root, "LeaderboardText"));
  return sc.draw(l, hud_frame(HudAnchor::kBottom, fw, fh, sc_val), root) > 0;
}

void draw_fh2_notification(ui::List& l, const Fh2RetailHudInput& in, float fw, float fh, float sc_val) {
  // Speed trap camera flash border (independent of notification card so it flashes crisply on pass).
  if (in.speed_trap_flash_alpha > 0.01f) {
    const float fa = std::clamp(in.speed_trap_flash_alpha, 0.0f, 1.0f);
    const float edge = 28.0f * sc_val;
    const uint32_t flash_hi = ui::rgba(255, 255, 255, uint8_t(210.0f * fa));
    const uint32_t flash_lo = ui::rgba(255, 255, 255, 0);
    l.fullscreen_band(0.0f, 0.0f, fw, edge, flash_hi, flash_lo);
    l.fullscreen_band(0.0f, fh - edge, fw, fh, flash_lo, flash_hi);
    l.frame(0.0f, 0.0f, fw, fh, ui::rgba(255, 255, 255, uint8_t(235.0f * fa)), 6.0f * sc_val);
  }

  // Priority queue: Speed Trap > Barn/Board > Skill Banked > Fast Travel > Radio Toast.
  std::string title, detail;
  const char* icon_pick = "MiscIcon";
  float card_alpha = 1.0f;
  uint32_t bg_tint = 0u;

  if (in.show_speed_trap) {
    if (draw_fh2_speed_camera_native(l, in, fw, fh, sc_val)) return;
    char spd[80];
    const double val = in.metric_units ? in.speed_trap_kmh : (in.speed_trap_kmh * 0.62137119);
    const std::string unit_s = in.metric_units ? loc_upper(in.loc, "Activities", "IDS_KmPerHour", "KM/H")
                                               : loc_upper(in.loc, "Activities", "IDS_Mph", "MPH");
    const std::string pb_s = in.speed_trap_pb ? ("  " + loc_upper(in.loc, "Activities", "IDS_NewPB", "NEW PB!")) : "";
    std::snprintf(spd, sizeof(spd), "%.1f %s%s", val, unit_s.c_str(), pb_s.c_str());
    title = in.speed_trap_name.empty() ? loc_upper(in.loc, "Activities", "IDS_Description_SpeedCamera", "SPEED TRAP")
                                       : upper_ascii(in.speed_trap_name);
    detail = spd;
    icon_pick = "SponsorIcon";
  } else if (in.show_notification && !in.notify_title.empty()) {
    title = in.notify_title;
    detail = in.notify_detail;
    icon_pick = in.notify_is_barn ? "Icon_Barnfind" : (in.notify_is_board ? "Icon_CrashBoard" : "MiscIcon");
  } else if (in.show_skill_banked && !in.skill_banked_title.empty()) {
    title = in.skill_banked_title;
    detail = in.skill_banked_detail;
    card_alpha = std::clamp(in.skill_banked_alpha > 0.0f ? in.skill_banked_alpha : 1.0f, 0.0f, 1.0f);
    bg_tint = ui::rgba(56, 40, 10, 255);
    icon_pick = "MiscIcon";
  } else if (in.show_fast_travel && !in.fast_travel_title.empty()) {
    title = in.fast_travel_title;
    detail = in.fast_travel_detail;
    card_alpha = std::clamp(in.fast_travel_alpha > 0.0f ? in.fast_travel_alpha : 1.0f, 0.0f, 1.0f);
    icon_pick = "MiscIcon";
  } else if (in.show_radio_toast) {
    if (draw_fh2_radio_toast_scene(l, in, fw, fh, sc_val)) return;
    title = in.radio_station.empty() ? loc_upper(in.loc, "Radio", "IDS_HorizonRadio", "HORIZON RADIO")
                                     : upper_ascii(in.radio_station);
    detail = in.radio_track;
    card_alpha = std::clamp(in.radio_toast_alpha > 0.0f ? in.radio_toast_alpha : 1.0f, 0.0f, 1.0f);
    icon_pick = "MiscIcon";
  } else {
    return;
  }

  if (card_alpha <= 0.01f) return;

  SceneScreen sc(kHudScene);
  if (!sc.ok()) return;
  const SceneDraw& sd = sc.scene();
  const int root = sc.node("CombinedNotification");
  if (root < 0) return;
  const int dt = child_path(sd, root, "State/DoubleTape");
  if (dt < 0) return;

  sc.bindings().opacity = card_alpha;
  sc.show(root, 1.0f);
  sc.show(dt, 1.0f);
  sc.hide(child(sd, dt, "RankIcon"));
  sc.hide(child(sd, dt, "Credits"));
  sc.hide(child(sd, dt, "TEXT3"));
  if (const int icons = child(sd, dt, "Icons"); icons >= 0) {
    for (int c : sd.children_of(icons)) sc.hide(c);
    sc.show(child(sd, icons, icon_pick), 1.0f);
  }
  sc.show(child(sd, dt, "TEXT2"), 1.0f);
  sc.text(child(sd, dt, "TEXT2"), title);
  sc.show(child(sd, dt, "TEXT1"), 1.0f);
  sc.text(child(sd, dt, "TEXT1"), detail);
  if (const int bg = child(sd, dt, "Speed_cam_bg"); bg >= 0) {
    sc.show(bg, 0.85f);
    if (bg_tint != 0u) sc.at(bg).tint = bg_tint;
    sc.at(bg).visible_width = 420.0f;
  }
  sc.draw(l, hud_frame(HudAnchor::kBottom, fw, fh, sc_val), root);
}

// --- 947_HUD Extended Overlays: VO Subtitle, Mode Banner, Rearview Mirror Bezel ---

void draw_fh2_vo_subtitle(ui::List& l, const Fh2RetailHudInput& in, float fw, float fh, float sc_val) {
  if (in.vo_subtitle.empty()) return;
  ui::TextStyle st{};
  st.font = ui::Font::kB;
  st.size = 15.0f * sc_val;
  st.align = ui::Align::kCenter;
  st.color = ui::rgba(248, 250, 255, 252);
  st.keep_case = true;

  const float max_w = std::min(780.0f * sc_val, fw - 120.0f * sc_val);
  std::vector<std::string> lines;
  size_t pos = 0;
  std::string cur;
  while (pos < in.vo_subtitle.size() && lines.size() < 2u) {
    while (pos < in.vo_subtitle.size() && in.vo_subtitle[pos] == ' ') ++pos;
    if (pos >= in.vo_subtitle.size()) break;
    size_t end = pos;
    while (end < in.vo_subtitle.size() && in.vo_subtitle[end] != ' ' && in.vo_subtitle[end] != '\n') ++end;
    const std::string word = in.vo_subtitle.substr(pos, end - pos);
    const std::string cand = cur.empty() ? word : (cur + " " + word);
    if (ui::List::measure(cand, st) <= max_w || cur.empty()) {
      cur = cand;
    } else {
      lines.push_back(cur);
      cur = word;
    }
    if (end < in.vo_subtitle.size() && in.vo_subtitle[end] == '\n') {
      lines.push_back(cur);
      cur.clear();
    }
    pos = end + (end < in.vo_subtitle.size() ? 1u : 0u);
  }
  if (!cur.empty() && lines.size() < 2u) lines.push_back(cur);
  if (lines.empty()) return;

  float widest = 0.0f;
  for (const auto& ln : lines) widest = std::max(widest, ui::List::measure(ln, st));
  const float pad_x = 18.0f * sc_val;
  const float pad_y = 9.0f * sc_val;
  const float line_step = 20.0f * sc_val;
  const float box_w = std::min(max_w + 2.0f * pad_x, widest + 2.0f * pad_x);
  const float box_h = float(lines.size()) * line_step + 2.0f * pad_y - 4.0f * sc_val;
  const float cx = fw * 0.5f;
  const float y1 = fh - 74.0f * sc_val;
  const float y0 = y1 - box_h;

  l.rect(cx - 0.5f * box_w, y0, cx + 0.5f * box_w, y1, ui::rgba(10, 14, 22, 198), 5.0f * sc_val);
  l.frame(cx - 0.5f * box_w, y0, cx + 0.5f * box_w, y1, ui::rgba(255, 255, 255, 42), 1.0f * sc_val, 5.0f * sc_val);
  for (size_t i = 0; i < lines.size(); ++i) {
    l.text(cx, y0 + pad_y + float(i) * line_step, lines[i], st);
  }
}

void draw_fh2_mode_banner(ui::List& l, const Fh2RetailHudInput& in, float fw, float fh, float sc_val) {
  if (!in.show_mode_banner || in.mode_banner_title.empty()) return;
  (void)fh;
  const uint32_t accent = in.mode_banner_accent ? in.mode_banner_accent : ui::rgba(246, 134, 18, 255);
  const bool has_prog = (in.mode_banner_progress >= 0.0f);

  ui::TextStyle tst{};
  tst.font = ui::Font::kE;
  tst.size = 15.0f * sc_val;
  tst.color = ui::rgba(255, 255, 255, 255);
  ui::TextStyle dst{};
  dst.font = ui::Font::kB;
  dst.size = 12.0f * sc_val;
  dst.color = ui::rgba(218, 226, 238, 240);

  const float tw = ui::List::measure(in.mode_banner_title, tst);
  const float dw = in.mode_banner_detail.empty() ? 0.0f : ui::List::measure(in.mode_banner_detail, dst);
  const float bw = std::clamp(std::max(tw, dw) + 44.0f * sc_val, 320.0f * sc_val, fw * 0.78f);
  const float max_text_w = std::max(80.0f * sc_val, bw - 32.0f * sc_val);
  if (tw > max_text_w && tw > 1.0f) {
    tst.size *= std::clamp(max_text_w / tw, 0.70f, 1.0f);
  }
  if (dw > max_text_w && dw > 1.0f) {
    dst.size *= std::clamp(max_text_w / dw, 0.70f, 1.0f);
  }
  const float bh = (in.mode_banner_detail.empty() ? 38.0f : 56.0f) * sc_val + (has_prog ? 12.0f * sc_val : 0.0f);

  const float x0 = in.mode_banner_top_right ? (fw - 42.0f * sc_val - bw) : (0.5f * (fw - bw));
  const float y0 = in.mode_banner_top_right ? (184.0f * sc_val) : (32.0f * sc_val);
  const float x1 = x0 + bw;
  const float y1 = y0 + bh;

  l.shadow(x0, y0, x1, y1, ui::rgba(0, 0, 0, 155), 5.0f * sc_val, 10.0f * sc_val);
  l.rect(x0, y0, x1, y1, ui::rgba(14, 18, 28, 228), 5.0f * sc_val, ui::rgba(20, 26, 38, 236));
  l.rect(x0, y0 + 2.0f * sc_val, x0 + 4.5f * sc_val, y1 - 2.0f * sc_val, accent, 2.0f * sc_val);
  l.frame(x0, y0, x1, y1, ui::rgba(255, 255, 255, 52), 1.0f * sc_val, 5.0f * sc_val);

  l.text(x0 + 16.0f * sc_val, y0 + 10.0f * sc_val, in.mode_banner_title, tst);
  if (!in.mode_banner_detail.empty()) {
    l.text(x0 + 16.0f * sc_val, y0 + 31.0f * sc_val, in.mode_banner_detail, dst);
  }
  if (has_prog) {
    const float px0 = x0 + 16.0f * sc_val;
    const float px1 = x1 - 16.0f * sc_val;
    const float py0 = y1 - 11.0f * sc_val;
    const float ph = 5.0f * sc_val;
    l.rect(px0, py0, px1, py0 + ph, ui::rgba(255, 255, 255, 38), 2.5f * sc_val);
    const float p01 = std::clamp(in.mode_banner_progress, 0.0f, 1.0f);
    l.rect(px0, py0, px0 + (px1 - px0) * p01, py0 + ph, accent, 2.5f * sc_val);
  }
}

void draw_fh2_mirror_bezel(ui::List& l, const Fh2RetailHudInput& in, float fw, float fh, float sc_val) {
  if (!in.show_mirror_bezel) return;
  (void)fh;
  const float mw = 296.0f * sc_val;
  const float mh = 72.0f * sc_val;
  const float x0 = 0.5f * (fw - mw);
  const float y0 = 18.0f * sc_val;
  const float x1 = x0 + mw;
  const float y1 = y0 + mh;
  const float rad = 10.0f * sc_val;

  // Hollow crisp bezel only — never fill the interior so the live 3D rearview mirror shines through.
  l.frame(x0 - 2.0f * sc_val, y0 - 2.0f * sc_val, x1 + 2.0f * sc_val, y1 + 2.0f * sc_val,
          ui::rgba(10, 14, 20, 235), 4.0f * sc_val, rad + 2.0f * sc_val);
  l.frame(x0, y0, x1, y1, ui::rgba(218, 226, 238, 175), 1.4f * sc_val, rad);
  l.rect(0.5f * (x0 + x1) - 18.0f * sc_val, y0 - 6.0f * sc_val, 0.5f * (x0 + x1) + 18.0f * sc_val,
         y0 - 1.5f * sc_val, ui::rgba(18, 22, 30, 235), 2.0f * sc_val);
}

// --- Circular Heading-Up 947_HUD Minimap (3x5 Tiles + nav_roads + GPS + Line + Compass) ---

void raster_minimap_capsule(std::vector<uint8_t>& buf, uint32_t sz, float ax, float ay, float bx, float by, float width,
                            uint8_t cr, uint8_t cg, uint8_t cb, uint8_t ca) {
  if (ca == 0u) return;
  const float half_r = 0.5f * width;
  const float r_out = half_r + 0.65f;
  const float r_in = std::max(0.0f, half_r - 0.5f);
  const float r_out2 = r_out * r_out;
  const float r_in2 = r_in * r_in;
  const int x0 = std::max(0, int(std::floor(std::min(ax, bx) - r_out)));
  const int x1 = std::min(int(sz) - 1, int(std::ceil(std::max(ax, bx) + r_out)));
  const int y0 = std::max(0, int(std::floor(std::min(ay, by) - r_out)));
  const int y1 = std::min(int(sz) - 1, int(std::ceil(std::max(ay, by) + r_out)));
  if (x0 > x1 || y0 > y1) return;

  const float dx = bx - ax;
  const float dy = by - ay;
  const float len2 = dx * dx + dy * dy;
  const float inv_len2 = (len2 > 1e-5f) ? (1.0f / len2) : 0.0f;
  const float base_a = float(ca) / 255.0f;

  for (int y = y0; y <= y1; ++y) {
    const float py = float(y) + 0.5f - ay;
    uint8_t* row = &buf[size_t(y) * size_t(sz) * 4u];
    for (int x = x0; x <= x1; ++x) {
      const float px = float(x) + 0.5f - ax;
      const float t = (len2 > 1e-5f) ? std::clamp((px * dx + py * dy) * inv_len2, 0.0f, 1.0f) : 0.0f;
      const float ex = px - t * dx;
      const float ey = py - t * dy;
      const float d2 = ex * ex + ey * ey;
      if (d2 >= r_out2) continue;
      const float cov = (d2 <= r_in2) ? 1.0f : std::clamp((r_out - std::sqrt(d2)) / (r_out - r_in), 0.0f, 1.0f);
      const float a = cov * base_a;
      if (a <= 1e-3f) continue;
      uint8_t* dst = row + size_t(x) * 4u;
      const float inv = 1.0f - a;
      dst[0] = uint8_t(std::clamp(int(dst[0] * inv + float(cr) * a + 0.5f), 0, 255));
      dst[1] = uint8_t(std::clamp(int(dst[1] * inv + float(cg) * a + 0.5f), 0, 255));
      dst[2] = uint8_t(std::clamp(int(dst[2] * inv + float(cb) * a + 0.5f), 0, 255));
    }
  }
}

void draw_fh2_retail_minimap(ui::List& l, const Fh2RetailHudInput& in, float fw, float fh, float sc_val) {
  (void)fw;
  const float rad = 76.0f * sc_val;
  const float cx = 42.0f * sc_val + rad;
  const float cy = fh - 34.0f * sc_val - rad;

  constexpr uint32_t kSz = Fh2RetailUiBridge::kMinimapSize;
  const float half_sz = 0.5f * float(kSz);
  const double range_m = in.in_race ? 235.0 : 275.0;
  const float px_per_m = (half_sz - 6.0f) / float(range_m);

  // Heading-up basis: forward=(sin h, cos h), right=(cos h, -sin h) in ForzaTech (+X right, +Z north).
  const double fwd_x = std::sin(in.player_heading_rad);
  const double fwd_z = std::cos(in.player_heading_rad);
  const double right_x = fwd_z;
  const double right_z = -fwd_x;

  auto world_to_buf = [&](double wx, double wz, float& bx, float& by) {
    const double dx = wx - in.player_x;
    const double dz = wz - in.player_z;
    const double local_r = dx * right_x + dz * right_z;
    const double local_f = dx * fwd_x + dz * fwd_z;
    bx = half_sz + float(local_r) * px_per_m;
    by = half_sz - float(local_f) * px_per_m;
  };

  auto bridge = g_active_bridge.lock();
  if (bridge) {
    ensure_map_profiles_loaded(*bridge, in.vfs);
    ensure_map_icon_sheets_loaded(*bridge, in.vfs, in.lang);
    ensure_low_map_loaded(*bridge, in.vfs);
    float pu = 0.5f, pv = 0.5f;
    if (fh2_map_world_to_uv(in.player_x, in.player_z, pu, pv)) {
      const int cc = std::clamp(int(pu * float(Fh2RetailUiBridge::kHighCols)), 0, Fh2RetailUiBridge::kHighCols - 1);
      const int rr = std::clamp(int(pv * float(Fh2RetailUiBridge::kHighRows)), 0, Fh2RetailUiBridge::kHighRows - 1);
      for (int dr = -1; dr <= 1; ++dr) {
        for (int dc = -1; dc <= 1; ++dc) {
          ensure_high_tile_loaded(*bridge, in.vfs, rr + dr, cc + dc);
        }
      }
    }
  }

  std::vector<uint8_t> local_buf;
  std::vector<uint8_t>& buf = bridge ? bridge->minimap_rgba : local_buf;
  buf.assign(size_t(kSz) * size_t(kSz) * 4u, 0u);

  // 1. Sample 3x5 high-res map tiles (with low-0-0 fallback) into the circular radar disc.
  const float disc_r = half_sz - 2.0f;
  const float feather_r0 = disc_r - 12.0f;
  const double m_per_px = 1.0 / double(px_per_m);

  for (uint32_t y = 0; y < kSz; ++y) {
    const float dy_px = (float(y) + 0.5f) - half_sz;
    const float dy2 = dy_px * dy_px;
    const double local_f = -double(dy_px) * m_per_px;
    uint8_t* row = &buf[size_t(y) * size_t(kSz) * 4u];
    for (uint32_t x = 0; x < kSz; ++x) {
      const float dx_px = (float(x) + 0.5f) - half_sz;
      const float r = std::sqrt(dx_px * dx_px + dy2);
      if (r >= disc_r) continue;
      const double local_r = double(dx_px) * m_per_px;
      const double wx = in.player_x + local_r * right_x + local_f * fwd_x;
      const double wz = in.player_z + local_r * right_z + local_f * fwd_z;
      uint8_t rgb[3] = {20, 30, 42};
      float u = 0.5f, v = 0.5f;
      if (bridge && fh2_map_world_to_uv(wx, wz, u, v) && u >= 0.0f && u <= 1.0f && v >= 0.0f && v <= 1.0f) {
        (void)sample_map_uv_rgb(*bridge, u, v, rgb);
        // Subtle Horizon dark-slate tint so bright roads & GPS lines remain legible.
        rgb[0] = uint8_t((uint32_t(rgb[0]) * 185u + 16u * 70u) / 255u);
        rgb[1] = uint8_t((uint32_t(rgb[1]) * 185u + 22u * 70u) / 255u);
        rgb[2] = uint8_t((uint32_t(rgb[2]) * 185u + 30u * 70u) / 255u);
      }
      const float edge_a = (r <= feather_r0) ? 1.0f : std::clamp((disc_r - r) / (disc_r - feather_r0), 0.0f, 1.0f);
      uint8_t* dst = row + size_t(x) * 4u;
      dst[0] = rgb[0];
      dst[1] = rgb[1];
      dst[2] = rgb[2];
      dst[3] = uint8_t(std::clamp(int(edge_a * 228.0f + 0.5f), 0, 255));
    }
  }

  // 2. Rasterize real nav_roads segments around the player (free roam & races).
  if (in.nav_roads && !in.nav_roads->roads().empty()) {
    const auto segs = in.nav_roads->segments_within(in.player_x, in.player_z, range_m * 1.15);
    const auto& roads = in.nav_roads->roads();
    for (int pass = 0; pass < 2; ++pass) {
      for (const auto& [ri, si] : segs) {
        if (ri < 0 || size_t(ri) >= roads.size()) continue;
        const auto& rd = roads[size_t(ri)];
        if (si < 0 || size_t(si + 1) >= rd.points.size()) continue;
        float ax = 0.0f, ay = 0.0f, bx = 0.0f, by = 0.0f;
        world_to_buf(rd.points[size_t(si)].x, rd.points[size_t(si)].z, ax, ay);
        world_to_buf(rd.points[size_t(si + 1)].x, rd.points[size_t(si + 1)].z, bx, by);
        const bool is_dirt = lower_ascii(rd.type).find("dirt") != std::string::npos;
        const bool is_hwy = lower_ascii(rd.type).find("freeway") != std::string::npos;
        float w = is_hwy ? 5.6f : (is_dirt ? 3.2f : 4.2f);
        ProfileColor col = (pass == 0) ? ProfileColor{18, 22, 30, 220}
                                       : (is_dirt ? ProfileColor{186, 152, 114, 235} : ProfileColor{224, 228, 236, 240});
        if (bridge && bridge->mini_profile.parsed) {
          if (auto it = bridge->mini_profile.roads.find(lower_ascii(rd.type)); it != bridge->mini_profile.roads.end()) {
            w = std::clamp(it->second.width * 0.45f, 2.5f, 7.5f);
            col = (pass == 0) ? it->second.edge : it->second.core;
          }
        }
        raster_minimap_capsule(buf, kSz, ax, ay, bx, by, pass == 0 ? (w + 2.4f) : w, col.r, col.g, col.b, col.a);
      }
    }
  }

  // 3. Rasterize active race spline (if present) and GPS route (Horizon cyan).
  if (in.minimap_line && in.minimap_line->lap_length_m() > 10.0) {
    const auto& pts = in.minimap_line->ai_line().points;
    const size_t stride = std::max<size_t>(1u, pts.size() / 240u);
    const ProfileColor rcol = in.in_race ? ProfileColor{58, 212, 255, 250} : ProfileColor{214, 222, 234, 225};
    for (int pass = 0; pass < 2; ++pass) {
      for (size_t i = stride; i < pts.size(); i += stride) {
        float ax = 0.0f, ay = 0.0f, bx = 0.0f, by = 0.0f;
        world_to_buf(double(pts[i - stride].x), double(pts[i - stride].z), ax, ay);
        world_to_buf(double(pts[i].x), double(pts[i].z), bx, by);
        if ((ax < -8.0f && bx < -8.0f) || (ax > float(kSz) + 8.0f && bx > float(kSz) + 8.0f) ||
            (ay < -8.0f && by < -8.0f) || (ay > float(kSz) + 8.0f && by > float(kSz) + 8.0f)) {
          continue;
        }
        raster_minimap_capsule(buf, kSz, ax, ay, bx, by, pass == 0 ? 7.0f : 4.2f, pass == 0 ? 18u : rcol.r,
                               pass == 0 ? 24u : rcol.g, pass == 0 ? 34u : rcol.b, pass == 0 ? 220u : rcol.a);
      }
    }
  }

  if (in.gps_route.size() >= 2u) {
    const ProfileColor g_edge =
        (bridge && bridge->mini_profile.parsed) ? bridge->mini_profile.route_edge : ProfileColor{8, 72, 108, 235};
    const ProfileColor g_core =
        (bridge && bridge->mini_profile.parsed) ? bridge->mini_profile.route_core : ProfileColor{24, 220, 255, 255};
    for (int pass = 0; pass < 2; ++pass) {
      for (size_t i = 1; i < in.gps_route.size(); ++i) {
        float ax = 0.0f, ay = 0.0f, bx = 0.0f, by = 0.0f;
        world_to_buf(in.gps_route[i - 1][0], in.gps_route[i - 1][1], ax, ay);
        world_to_buf(in.gps_route[i][0], in.gps_route[i][1], bx, by);
        if ((ax < -8.0f && bx < -8.0f) || (ax > float(kSz) + 8.0f && bx > float(kSz) + 8.0f) ||
            (ay < -8.0f && by < -8.0f) || (ay > float(kSz) + 8.0f && by > float(kSz) + 8.0f)) {
          continue;
        }
        const ProfileColor& c = (pass == 0) ? g_edge : g_core;
        raster_minimap_capsule(buf, kSz, ax, ay, bx, by, pass == 0 ? 7.6f : 4.6f, c.r, c.g, c.b, c.a);
      }
    }
  }

  // Re-apply circular alpha mask after line rasterization so roads feather cleanly at the radar rim.
  for (uint32_t y = 0; y < kSz; ++y) {
    const float dy_px = (float(y) + 0.5f) - half_sz;
    const float dy2 = dy_px * dy_px;
    uint8_t* row = &buf[size_t(y) * size_t(kSz) * 4u];
    for (uint32_t x = 0; x < kSz; ++x) {
      const float dx_px = (float(x) + 0.5f) - half_sz;
      const float r = std::sqrt(dx_px * dx_px + dy2);
      if (r >= disc_r) {
        row[size_t(x) * 4u + 3u] = 0u;
      } else if (r > feather_r0) {
        const float edge_a = std::clamp((disc_r - r) / (disc_r - feather_r0), 0.0f, 1.0f);
        row[size_t(x) * 4u + 3u] = uint8_t(std::clamp(int(edge_a * 228.0f + 0.5f), 0, 255));
      }
    }
  }

  std::array<float, 4> mm_uv{};
  if (ui::atlas_update("fh2.hud.minimap", kSz, kSz, buf, mm_uv)) {
    if (bridge) bridge->minimap_uv = mm_uv;
    l.image(cx - rad, cy - rad, cx + rad, cy + rad, mm_uv, ui::rgba(255, 255, 255, 255));
  } else {
    l.rect(cx - rad, cy - rad, cx + rad, cy + rad, ui::rgba(10, 14, 22, 165), rad);
  }

  // Crisp Horizon radar outer bezel rings.
  l.frame(cx - rad - 1.5f * sc_val, cy - rad - 1.5f * sc_val, cx + rad + 1.5f * sc_val, cy + rad + 1.5f * sc_val,
          ui::rgba(255, 255, 255, 200), 2.0f * sc_val, rad + 1.5f * sc_val);
  l.frame(cx - rad + 1.5f * sc_val, cy - rad + 1.5f * sc_val, cx + rad - 1.5f * sc_val, cy + rad - 1.5f * sc_val,
          ui::rgba(18, 24, 34, 175), 1.0f * sc_val, rad - 1.5f * sc_val);

  // Rotating North compass indicator on radar rim.
  {
    const float nx = cx - float(std::sin(in.player_heading_rad)) * (rad + 1.0f * sc_val);
    const float ny = cy - float(std::cos(in.player_heading_rad)) * (rad + 1.0f * sc_val);
    const float nr = 8.5f * sc_val;
    l.circle(nx, ny, nr + 1.2f * sc_val, ui::rgba(10, 14, 22, 235));
    l.circle(nx, ny, nr, ui::rgba(246, 134, 18, 248));
    ui::TextStyle nst{};
    nst.font = ui::Font::kE;
    nst.size = 9.5f * sc_val;
    nst.align = ui::Align::kCenter;
    nst.color = ui::rgba(255, 255, 255, 255);
    l.text(nx, ny - 4.6f * sc_val, "N", nst);
  }

  // Rival car dots inside radar.
  const float scale_screen = (rad - 6.0f * sc_val) / float(range_m);
  const float max_dot_r2 = (rad - 7.0f * sc_val) * (rad - 7.0f * sc_val);
  for (const auto& car : in.minimap_cars) {
    if (car.is_player) continue;
    const double dx = car.x - in.player_x;
    const double dz = car.z - in.player_z;
    const double local_r = dx * right_x + dz * right_z;
    const double local_f = dx * fwd_x + dz * fwd_z;
    const float sx = cx + float(local_r) * scale_screen;
    const float sy = cy - float(local_f) * scale_screen;
    if ((sx - cx) * (sx - cx) + (sy - cy) * (sy - cy) > max_dot_r2) continue;
    if (bridge && bridge->has_icon_sheet_small) {
      const auto cell = resolve_profile_icon_cell(bridge->mini_profile, "ai", 4, 3);
      const float ir = 7.5f * sc_val;
      l.image(sx - ir, sy - ir, sx + ir, sy + ir, map_icon_cell_uv(bridge->icon_sheet_small_uv, cell.first, cell.second),
              car.color ? car.color : ui::rgba(255, 255, 255, 245));
    } else {
      l.circle(sx, sy, 4.2f * sc_val, ui::rgba(10, 12, 16, 220));
      l.circle(sx, sy, 3.0f * sc_val, car.color ? car.color : ui::rgba(255, 255, 255, 240));
    }
  }

  // Player directional chevron at radar center (pointing UP).
  if (bridge && bridge->has_icon_sheet_small) {
    const auto cell = resolve_profile_icon_cell(bridge->mini_profile, "player_local", 2, 3);
    const float ir = 11.0f * sc_val;
    l.image(cx - ir, cy - ir, cx + ir, cy + ir, map_icon_cell_uv(bridge->icon_sheet_small_uv, cell.first, cell.second),
            ui::rgba(255, 224, 96, 255));
  } else {
    const float a = 7.5f * sc_val;
    l.line(cx, cy - a, cx - a * 0.72f, cy + a * 0.75f, 2.6f * sc_val, ui::rgba(255, 162, 20, 255));
    l.line(cx, cy - a, cx + a * 0.72f, cy + a * 0.75f, 2.6f * sc_val, ui::rgba(255, 162, 20, 255));
    l.circle(cx, cy, 3.2f * sc_val, ui::rgba(255, 224, 80, 255));
  }
}

// --- Retail FH2 Overlay & Menu Scenes -------------------------------------

bool draw_fh2_title_scene(const Fh2RetailMenuContext& ctx, float fw, float fh, ui::List& out_ui) {
  const SceneFrame f = SceneScreen::frame(fw, fh);
  out_ui.fullscreen_band(0.0f, 0.0f, fw, 140.0f * f.s, ui::rgba(8, 12, 20, 145), ui::rgba(8, 12, 20, 0));
  out_ui.fullscreen_band(0.0f, fh - 160.0f * f.s, fw, fh, ui::rgba(8, 12, 20, 0), ui::rgba(8, 12, 20, 210));

  SceneScreen sc("E3_StartScreen");
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  sc.hide(sc.node("TitleTape"));

  if (const int e3logo = sc.node("Logo"); e3logo >= 0) {
    sc.show(e3logo, 1.0f);
    sc.at(e3logo).texture = "E3/E3LARGELOGO";
    sc.at(e3logo).scale = 1.18f;
    sc.at(e3logo).dx = 640.0f - sd.at(e3logo)[0];
    sc.at(e3logo).dy = 175.0f - sd.at(e3logo)[1];
  }
  if (const int tape2 = sc.node("TitleTape2"); tape2 >= 0) {
    const float pulse = 0.78f + 0.22f * float(0.5 + 0.5 * std::sin(ctx.anim_time * 3.0));
    show_subtree_raised(sc, tape2, pulse);
    sc.at(tape2).dx = 640.0f - sd.at(tape2)[0];
    sc.at(tape2).dy = 642.0f - sd.at(tape2)[1];
    const int tt = child_path(sd, tape2, "Group/TitleTapeText");
    const std::string prompt = loc_upper(ctx.loc, "Main", "IDS_PressStart", "PRESS START");
    if (tt >= 0) {
      sc.text(tt, prompt);
      sc.at(tt).tint = ui::rgba(255, 255, 255, 255);
      const float tw = sd.measure(tt, prompt);
      sc.at(tt).dx = (sd.at(tape2)[0] - 0.5f * tw) - sd.at(tt)[0];
    }
    if (const int ct = child_path(sd, tape2, "Group/Crisp_Tape"); ct >= 0) {
      sc.at(ct).tint = ui::rgba(246, 134, 18, 255);
      sc.at(ct).visible_width = 340.0f;
      sc.at(ct).dx = (sd.at(tape2)[0] - 170.0f) - sd.rect(ct)[0];
    }
    if (const int st = child_path(sd, tape2, "Group/Smudge_Tape"); st >= 0) {
      sc.at(st).tint = ui::rgba(14, 18, 26, 215);
    }
    out_ui.add_hit(f.x(460.0f), f.y(612.0f), f.x(820.0f), f.y(676.0f), ui::kHitConfirm, 0);
  }
  return sc.draw(out_ui, f) > 0;
}

bool draw_fh2_loading_scene(const Fh2RetailMenuContext& ctx, const MultiGameUi4Host* ui4_host, float fw, float fh,
                            ui::List& out_ui) {
  SceneScreen sc("2_C_INI_LOADING");
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  const SceneFrame f = SceneScreen::frame(fw, fh);
  sc.bindings().fit_text = false;

  // Cycle LOADING/BGLOADINGIMAGES/IMAGE1..IMAGE6 via ctx.loading_bg_index!
  const int bg = sc.node("BG");
  if (bg >= 0) {
    const int bg_num = ((ctx.loading_bg_index % 6) + 6) % 6 + 1;
    sc.show(bg, 1.0f);
    sc.at(bg).texture = "LOADING/BGLOADINGIMAGES/IMAGE" + std::to_string(bg_num);
  }
  sc.hide(sc.node("Fade"));
  sc.hide(sc.node("TipImage"));

  std::string title_s = ctx.loading_title;
  std::string tip_s = ctx.loading_tip;
  if ((title_s.empty() || tip_s.empty()) && ui4_host && ui4_host->loading_tip_count() > 0u) {
    const auto [tk, mk] = ui4_host->loading_tip_keys(size_t(std::max(0, ctx.loading_tip_index)));
    if (title_s.empty() && !tk.empty()) {
      title_s = loc_table(ctx.loc, "Loading", tk, "");
    }
    if (tip_s.empty() && !mk.empty()) {
      tip_s = loc_table(ctx.loc, "Loading", mk, "");
    }
  }
  if (title_s.empty()) title_s = ctx.hub_name;
  if (tip_s.empty()) {
    tip_s = loc_table(ctx.loc, "Loading", "IDS_LoadingTip_Default",
                      "Explore Southern Europe across " + std::to_string(std::max(1, ctx.hubs_total)) +
                          " Road Trip hubs, " + std::to_string(std::max(1, ctx.boards_total)) + " Bonus Boards, and " +
                          std::to_string(std::max(1, ctx.barns_total)) + " Barn Finds.");
  }

  const int layout = sc.node("TipLayout");
  if (layout >= 0) {
    sc.show(layout, 1.0f);
    if (const int tt_grp = child(sd, layout, "Title_Text"); tt_grp >= 0) {
      sc.show(tt_grp, 1.0f);
      const int tt = child(sd, tt_grp, "TitleText");
      sc.show(tt, 1.0f);
      sc.text(tt, upper_ascii(title_s));
    }
    sc.hide(child(sd, layout, "Stat_Text"));
    if (const int body = child(sd, layout, "Body_Text"); body >= 0) {
      sc.show(body, 1.0f);
      const int l1_txt = child_path(sd, body, "Line_1/TipText");
      const std::string wrapped = (l1_txt >= 0) ? sc.wrap(l1_txt, tip_s, 760.0f) : tip_s;
      std::vector<std::string> lines;
      size_t p = 0;
      while (p < wrapped.size() && lines.size() < 8) {
        const size_t nl = wrapped.find('\n', p);
        lines.push_back(nl == std::string::npos ? wrapped.substr(p) : wrapped.substr(p, nl - p));
        p = (nl == std::string::npos) ? wrapped.size() : (nl + 1);
      }
      for (int i = 1; i <= 8; ++i) {
        const int ln = child(sd, body, "Line_" + std::to_string(i));
        if (ln < 0) continue;
        if (size_t(i - 1) < lines.size()) {
          sc.show(ln, 1.0f);
          const int t = child(sd, ln, "TipText");
          sc.show(t, 1.0f);
          sc.text(t, lines[size_t(i - 1)]);
        } else {
          sc.hide(ln);
        }
      }
    }
    if (const int ev = child(sd, layout, "Event_Info"); ev >= 0) {
      if (!ctx.loading_event.empty()) {
        sc.show(ev, 1.0f);
        sc.text(child(sd, ev, "Destination_Text"), upper_ascii(ctx.loading_event));
        sc.hide(child(sd, ev, "TRACK"));
        sc.hide(child(sd, ev, "EVENT"));
      } else {
        sc.hide(ev);
      }
    }
  }

  if (const int info = sc.node("Info"); info >= 0) {
    sc.show(info, 1.0f);
    const int tl = child(sd, info, "TEXT_LOADING");
    const int sp = child(sd, info, "Spinner");
    const int spin = child(sd, sp, "LoadSpinner");
    const float cur_spin_x = (spin >= 0) ? sd.at(spin)[0] : 758.0f;
    const float cur_spin_y = (spin >= 0) ? sd.at(spin)[1] : 361.0f;
    sc.at(info).dx = 1200.0f - cur_spin_x;
    sc.at(info).dy = 656.0f - cur_spin_y;
    if (tl >= 0) {
      sc.show(tl, 1.0f);
      sc.text(tl, loc_upper(ctx.loc, "Common", "IDS_Loading", "LOADING"));
      sc.at(tl).dx = (cur_spin_x - 36.0f) - sd.at(tl)[0];
      sc.at(tl).dy = cur_spin_y - sd.at(tl)[1];
    }
    sc.show(sp, 1.0f);
    if (spin >= 0) {
      sc.show(spin, 1.0f);
      sc.at(spin).extra_angle = -float(ctx.anim_time * 3.8);
    }
  }

  return sc.draw(out_ui, f) > 0;
}

bool draw_fh2_controls_scene(const Fh2RetailMenuContext& ctx, float fw, float fh, ui::List& out_ui) {
  SceneScreen sc("H_CONTROLLER_LOADING_SCREEN");
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  const SceneFrame f = SceneScreen::frame(fw, fh);
  sc.bindings().fit_text = false;

  sc.hide(sc.node("Group-360_WHEEL"));
  sc.hide(sc.node("Group_BRISTOL"));
  sc.hide(sc.node("OptionsBacker"));
  sc.hide(sc.node("Info"));
  sc.hide(sc.node("CONTROL_IMAGE"));
  sc.hide(sc.node("Line"));

  sc.show(sc.node("BG"), 1.0f);
  sc.show(sc.node("Dimmer"), 0.28f);
  sc.show(sc.node("Group_CONTROL"), 1.0f);
  sc.show(sc.node("Group_PEDALS"), 1.0f);

  if (const int gt = sc.node("Group_TEXT"); gt >= 0) {
    sc.show(gt, 1.0f);
    auto bind_ctrl = [&](std::string_view grp_name, std::string_view txt_name, std::string_view id,
                         std::string_view fb) {
      const int g = child_ci(sd, gt, grp_name);
      if (g < 0) return;
      sc.show(g, 1.0f);
      int t = child_ci(sd, g, txt_name);
      if (t < 0) t = first_text_child(sd, g);
      if (t >= 0) {
        sc.show(t, 1.0f);
        sc.text(t, loc_upper(ctx.loc, "Controls", id, fb));
      }
    };
    bind_ctrl("Group_RT", "TEXT_RT", "IDS_Accelerate", "ACCELERATE");
    bind_ctrl("Group_LT", "TEXT_LT", "IDS_BrakeReverse", "BRAKE / REVERSE");
    bind_ctrl("Group_Y", "TEXT_Y", "IDS_Rewind", "REWIND");
    bind_ctrl("Group_B", "TEXT_B", "IDS_EBrake", "E-BRAKE");
    bind_ctrl("Group_A", "TEXT_A", "IDS_Handbrake", "HANDBRAKE / SELECT");
    bind_ctrl("Group_X", "TEXT_X", "IDS_HeadToHead", "HEAD-TO-HEAD");
    bind_ctrl("Group_RTS", "TEXT_RTS", "IDS_LookAround", "LOOK AROUND");
    bind_ctrl("Group_LTS", "TEXT_LTS", "IDS_Steering", "STEERING");
    bind_ctrl("Group_RB", "TEXT_RB", "IDS_ChangeCamera", "CHANGE CAMERA");
    bind_ctrl("Group_LB", "TEXT_LB", "IDS_Clutch", "CLUTCH");
    bind_ctrl("Group_DPadUp", "TEXT_DPadUp", "IDS_Camera", "CAMERA");
    sc.hide(child(sd, gt, "Group_BACK"));
  }
  if (const int ta = sc.node("Text_Anim"); ta >= 0) {
    sc.show(ta, 1.0f);
    sc.text(child(sd, ta, "InfoText"), loc_upper(ctx.loc, "Controls", "IDS_BackToGame", "PRESS B OR ESC TO RETURN"));
    sc.hide(child(sd, ta, "InfoText2"));
    sc.hide(child(sd, ta, "InfoText3"));
  }

  const int drawn = sc.draw(out_ui, f);
  draw_fh2_help_bar(out_ui, fw, fh, {{"B", loc_upper(ctx.loc, "HelpButtons", "IDS_Back", "BACK")}});
  return drawn > 0;
}

struct PauseTileSpec {
  std::string title;
  std::string desc;
  float max_title_w = 240.0f;
  int badge_count = 0;
};

std::vector<PauseTileSpec> build_fh2_pause_tab_tiles(int tab, const Fh2RetailMenuContext& ctx,
                                                     const MultiGameShell* shell) {
  const auto* loc = ctx.loc;
  const int pending_ws = std::max(ctx.pending_wheelspins, shell ? shell->context().fh2_pending_wheelspins : 0);
  const int avail_sp = std::max(ctx.skill_points_avail, shell ? shell->context().fh2_skill_points : 0);
  const std::string free_cam_sub =
      loc_lang_fallback(ctx.lang, "FREE CAMERA", "CÁMARA LIBRE", "CAMÉRA LIBRE", "FREIE KAMERA", "FOTOCAMERA LIBERA");
  const std::string ctrl_sub =
      loc_lang_fallback(ctx.lang, "GAMEPAD LAYOUT", "MANDOS Y TECLAS", "COMMANDES", "STEUERUNG", "COMANDI");
  switch (std::clamp(tab, 0, 5)) {
    case 0:  // HOME
      return {
          {loc_upper(loc, "PauseMenu", "IDS_Resume", "RESUME"), upper_ascii(ctx.hub_name), 328.0f},
          {loc_upper(loc, "PauseMenu", "IDS_Map", "WORLD MAP"),
           loc_upper(loc, "PauseMenu", "IDS_MapDesc", "FAST TRAVEL & EVENTS"), 328.0f},
          {loc_upper(loc, "PauseMenu", "IDS_CareerEvents", "CAREER EVENTS"),
           loc_upper(loc, "PauseMenu", "IDS_CareerEventsDesc", "CHAMPIONSHIPS"), 154.0f},
          {loc_upper(loc, "AN_Roadtrip", "IDS_RoadTrip", "ROAD TRIP"),
           std::to_string(ctx.hubs_unlocked) + " / " + std::to_string(std::max(1, ctx.hubs_total)) + " " +
               loc_upper(loc, "Map", "IDS_Hubs", "HUBS"),
           154.0f},
          {loc_upper(loc, "InGame", "IDS_BucketList", "BUCKET LISTS"),
           loc_upper(loc, "PauseMenu", "IDS_BucketListDesc", "OPEN-ROAD CHALLENGES"), 328.0f},
          {loc_upper(loc, "AN_PauseMenu", "IDS_PhotoMode", "PHOTO MODE"), free_cam_sub, 154.0f},
          {loc_upper(loc, "PauseMenu", "IDS_Controls", "CONTROLS"), ctrl_sub, 154.0f},
      };
    case 1:  // MAP
      return {
          {loc_upper(loc, "AN_PauseMenu", "IDS_Map", "WORLD MAP"),
           loc_upper(loc, "Map", "IDS_SouthernEurope", "SOUTHERN EUROPE"), 328.0f},
          {loc_upper(loc, "PauseMenu", "IDS_FastTravel", "FAST TRAVEL"),
           ctx.fast_travel_free ? loc_upper(loc, "Main", "IDS_Free", "FREE")
                                : (format_credits(ctx.fast_travel_cost_cr) + " CR"),
           328.0f},
          {loc_upper(loc, "Map", "IDS_GpsRoute", "GPS"),
           loc_upper(loc, "HelpButtons", "IDS_SetDestination", "SET ROUTE"), 154.0f},
      };
    case 2:  // CARS
      return {
          {loc_upper(loc, "ScreenTitles", "IDS_Garage", "GARAGE"),
           loc_upper(loc, "AN_PauseMenu", "IDS_MyCars", "MY CARS"), 328.0f},
          {loc_upper(loc, "Garage", "IDS_Autoshow", "AUTOSHOW"),
           loc_upper(loc, "AN_PauseMenu", "IDS_BuyCars", "BUY CARS"), 328.0f},
          {loc_upper(loc, "ScreenTitles", "IDS_Upgrades", "UPGRADES"),
           loc_upper(loc, "Upgrades", "IDS_Performance", "TUNING & PARTS"), 154.0f},
          {loc_upper(loc, "Workshop", "IDS_Paint", "PAINT & LIVERY"),
           loc_upper(loc, "Paint", "IDS_DesignVinyls", "VINYLS & PAINT"), 154.0f},
          {loc_upper(loc, "Main", "IDS_Showroom", "SHOWROOM"),
           loc_upper(loc, "Garage", "IDS_InspectCar", "INSPECT VEHICLE"), 328.0f},
          {loc_upper(loc, "Map", "IDS_BarnFinds", "BARN FINDS"),
           std::to_string(ctx.barns_found) + " / " + std::to_string(std::max(1, ctx.barns_total)), 154.0f},
      };
    case 3:  // SOCIAL
      return {
          {loc_upper(loc, "Social", "IDS_CarMeet", "CAR MEET"),
           loc_upper(loc, "Social", "IDS_Showdown", "HORIZON SHOWDOWN"), 328.0f},
          {loc_upper(loc, "Social", "IDS_HeadToHead", "HEAD-TO-HEAD"),
           loc_upper(loc, "Social", "IDS_OpenRoadDuels", "OPEN-ROAD DUELS"), 328.0f},
          {loc_upper(loc, "Social", "IDS_Showcases", "SHOWCASES"),
           loc_upper(loc, "Social", "IDS_FestivalSpectacles", "FESTIVAL EVENTS"), 154.0f},
      };
    case 4:  // PROGRESS
      return {
          {loc_upper(loc, "Perks", "IDS_Perks", "PERKS"),
           std::to_string(std::max(0, avail_sp)) + " " + loc_upper(loc, "Perks", "IDS_SkillPoints", "SKILL POINTS"),
           328.0f},
          {loc_upper(loc, "Wheelspin", "IDS_Wheelspin", "WHEELSPIN"),
           std::to_string(std::max(0, pending_ws)) + " " + loc_upper(loc, "Wheelspin", "IDS_Pending", "PENDING"),
           328.0f, pending_ws},
          {loc_upper(loc, "Profile", "IDS_DriverProfile", "DRIVER PROFILE"),
           loc_upper(loc, "MyProfile", "IDS_Level", "LVL") + " " + std::to_string(std::max(1, ctx.driver_level)) +
               " - " + format_credits(ctx.credits) + " CR",
           154.0f},
      };
    case 5:  // OPTIONS
    default:
      return {
          {loc_upper(loc, "ScreenTitles", "IDS_Assists", "DIFFICULTY"),
           loc_upper(loc, "Options", "IDS_AssistsDesc", "ABS / TCS / STM"), 328.0f},
          {loc_upper(loc, "Options", "IDS_Controls", "CONTROLS"), ctrl_sub, 328.0f},
          {loc_upper(loc, "Options", "IDS_HudUnits", "HUD UNITS"),
           loc_upper(loc, "Options", "IDS_UnitsDesc", "MPH / KM/H"), 154.0f},
      };
  }
}

bool draw_fh2_pause_scene(const Fh2RetailMenuContext& ctx, const MultiGameShell* shell, float fw, float fh,
                          ui::List& out_ui) {
  SceneScreen sc("Anth_925_PAUSE_MENU_FIRSTPASS");
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  const SceneFrame f = SceneScreen::frame(fw, fh);
  sc.bindings().fit_text = false;

  sc.show(sc.node("BG_Fade"), 0.55f);
  sc.hide(sc.node("Multiplayer_Timer"));
  sc.hide(sc.node("PopupTimeGroup"));
  sc.hide(sc.node("EndOfRaceCountdown"));
  sc.hide(sc.node("ScreenTitle"));

  const std::array<std::string, 6> tab_labels = {
      loc_upper(ctx.loc, "PauseMenu", "IDS_Tab_Home", "HOME"),
      loc_upper(ctx.loc, "PauseMenu", "IDS_Map", "MAP"),
      loc_upper(ctx.loc, "AN_PauseMenu", "IDS_Autoshow", "CARS"),
      loc_upper(ctx.loc, "PauseMenu", "IDS_Tab_Social", "SOCIAL"),
      loc_upper(ctx.loc, "AN_PauseMenu", "IDS_Progress", "PROGRESS"),
      loc_upper(ctx.loc, "PauseMenu", "IDS_Tab_Options", "OPTIONS"),
  };
  const int active_tab = std::clamp(ctx.pause_tab, 0, 5);
  const int pending_ws = std::max(ctx.pending_wheelspins, shell ? shell->context().fh2_pending_wheelspins : 0);

  struct DeferredHit {
    int node = -1;
    uint32_t group = 0;
    int index = -1;
    float dx = 0.0f;
    float dy = 0.0f;
    float stretch_x = 1.0f;
  };
  std::vector<DeferredHit> hits;

  if (const int tc = sc.node("ANTH_TabControl_New"); tc >= 0) {
    sc.show(tc, 1.0f);
    const int items = child(sd, tc, "GROUP_ITEMS");
    float cur_x = 176.0f;
    for (int i = 0; i < 6; ++i) {
      const int tab = child(sd, items, "Tab_" + std::to_string(i + 1));
      if (tab < 0) continue;
      sc.show(tab, 1.0f);
      const int notif = child(sd, tab, "Notification");
      if (i == 4 && pending_ws > 0 && notif >= 0) {
        show_subtree_raised(sc, notif, 1.0f);
      } else {
        sc.hide(notif);
      }
      const int txt = child(sd, tab, "Text_Tab");
      const int bg = child(sd, tab, "TabBg");
      const int div = child(sd, tab, "TabDivider");
      const bool sel = (i == active_tab);
      sc.text(txt, tab_labels[size_t(i)]);
      const float tw = (txt >= 0) ? sd.measure(txt, tab_labels[size_t(i)]) : 64.0f;
      const float tab_w = std::max(84.0f, tw + 34.0f);
      const auto bg_r = (bg >= 0) ? sd.rect(bg) : std::array<float, 4>{250.0f, 0.0f, 330.0f, 40.0f};
      const float orig_bg_w = std::max(24.0f, bg_r[2] - bg_r[0]);
      const float orig_bg_cx = 0.5f * (bg_r[0] + bg_r[2]);
      const float target_cx = cur_x + 0.5f * tab_w;
      const float tab_dx = target_cx - orig_bg_cx;
      const float bg_sx = tab_w / orig_bg_w;
      sc.at(tab).dx = tab_dx;
      if (bg >= 0) {
        sc.at(bg).tint = sel ? ui::rgba(246, 134, 18, 255) : ui::rgba(28, 32, 42, 230);
        sc.at(bg).alpha = sel ? 0.98f : 0.85f;
        sc.at(bg).stretch_x = bg_sx;
        hits.push_back({bg, ui::kHitTab, i, tab_dx, 0.0f, bg_sx});
      } else {
        hits.push_back({tab, ui::kHitTab, i, tab_dx, 0.0f, 1.0f});
      }
      if (txt >= 0) {
        sc.at(txt).tint = sel ? ui::rgba(255, 255, 255, 255) : ui::rgba(210, 218, 228, 235);
        // Center Text_Tab (left-aligned in FBF) inside the stretched TabBg box.
        const float target_txt_x = cur_x + 0.5f * (tab_w - tw);
        sc.at(txt).dx = target_txt_x - (sd.at(txt)[0] + tab_dx);
      }
      if (div >= 0) sc.hide(div);
      cur_x += tab_w + 6.0f;
    }
    sc.hide(child(sd, tc, "GROUP_LB"));
    sc.hide(child(sd, tc, "Component_RB"));
  }

  const std::vector<PauseTileSpec> tiles = build_fh2_pause_tab_tiles(active_tab, ctx, shell);
  const int gm = child(sd, sc.node("Grid_Menu"), "Group");
  sc.hide(child(sd, gm, "Grid_Menu_02"));
  sc.hide(child(sd, gm, "Grid_Menu_03"));
  sc.hide(child(sd, gm, "Grid_Menu_04"));
  const int gm1 = child_path(sd, gm, "Grid_Menu_01/Group");
  std::array<float, 4> ws_badge_rect{};
  bool has_ws_badge = false;
  if (gm1 >= 0 && !tiles.empty()) {
    const int sel_tile = std::clamp(ctx.pause_tile, 0, int(tiles.size()) - 1);
    const std::vector<int> btns = sd.children_of(gm1);
    for (size_t i = 0; i < btns.size(); ++i) {
      const int btn = btns[i];
      if (btn < 0) continue;
      if (i >= tiles.size()) {
        sc.hide(btn);
        continue;
      }
      sc.show(btn, 1.0f);
      std::function<void(int)> clean_tile_chrome = [&](int n) {
        const std::string_view nm = sd.object_name(n);
        if (nm == "Guides" || nm == "MessageCount" || nm == "JoinFriend" || nm == "Lock_USE_Small" ||
            nm.rfind("Locked_Tile", 0) == 0 || nm.rfind("Infographics_", 0) == 0) {
          sc.hide(n);
          return;
        }
        for (int c : sd.children_of(n)) clean_tile_chrome(c);
      };
      clean_tile_chrome(btn);

      const bool sel = (int(i) == sel_tile);
      if (const int hl = child(sd, btn, "Orange_HL"); hl >= 0) {
        if (sel) {
          sc.show(hl, 1.0f);
          sc.at(hl).tint = ui::rgba(255, 136, 14, 255);
          sc.at(hl).dy = -40.0f;
        } else {
          sc.hide(hl);
        }
      }
      if (const int sh = child(sd, btn, "Shadow"); sh >= 0) {
        sc.show(sh, sel ? 0.90f : 0.45f);
      }
      const uint32_t card_bg = sel ? ui::rgba(255, 255, 255, 255) : ui::rgba(240, 242, 246, 236);
      const uint32_t title_ink = sel ? ui::rgba(20, 22, 28, 255) : ui::rgba(36, 40, 48, 255);
      const uint32_t desc_ink = ui::rgba(82, 88, 102, 255);
      const PauseTileSpec& sp = tiles[i];

      auto bind_fitted_tile_text = [&](int n, const std::string& raw_txt, float max_w, uint32_t ink) {
        sc.show(n, 1.0f);
        const float tw = sd.measure(n, raw_txt);
        float sc_fit = 1.0f;
        if (tw > max_w && tw > 1.0f) {
          sc_fit = std::clamp(max_w / tw, 0.50f, 1.0f);
          sc.at(n).scale = sc_fit;
        }
        const std::string out_txt =
            (tw * sc_fit <= max_w + 1.0f) ? raw_txt : clamp_text_width(sd, n, raw_txt, (max_w / sc_fit) + 1.0f);
        sc.text(n, out_txt);
        sc.at(n).tint = ink;
      };

      std::function<void(int)> bind_tile_nodes = [&](int n) {
        const std::string_view nm = sd.object_name(n);
        if (nm == "Guides" || nm == "MessageCount" || nm == "JoinFriend" || nm == "Lock_USE_Small" ||
            nm.rfind("Locked_Tile", 0) == 0 || nm.rfind("Infographics_", 0) == 0) {
          return;
        }
        if (nm == "White_BG") {
          sc.show(n, 1.0f);
          sc.at(n).tint = card_bg;
        } else if (nm == "Button_Text") {
          bind_fitted_tile_text(n, sp.title, sp.max_title_w, title_ink);
        } else if (nm == "Desc_Text") {
          bind_fitted_tile_text(n, sp.desc, sp.max_title_w, desc_ink);
        }
        for (int c : sd.children_of(n)) bind_tile_nodes(c);
      };
      bind_tile_nodes(btn);

      hits.push_back({btn, ui::kHitRow, int(i), 0.0f, 0.0f, 1.0f});
      if (sp.badge_count > 0 && node_subtree_bounds(sd, btn, ws_badge_rect)) {
        has_ws_badge = true;
      }
    }
  }

  bind_anthem_player_bar(sc, sc.node("PlayerBar"), ctx);
  prepare_inline_button_bar(sc, sc.node("ButtonBar"));

  const int drawn = sc.draw(out_ui, f);
  for (const auto& h : hits) {
    (void)emit_node_hit(out_ui, sd, f, h.node, h.group, h.index, h.dx, h.dy, h.stretch_x);
  }
  if (has_ws_badge && pending_ws > 0) {
    const float bx1 = f.x(ws_badge_rect[2] - 10.0f);
    const float by0 = f.y(ws_badge_rect[1] + 10.0f);
    const std::string badge = std::to_string(pending_ws);
    ui::TextStyle bst{};
    bst.font = ui::Font::kE;
    bst.size = 12.0f * f.s;
    bst.align = ui::Align::kCenter;
    bst.color = ui::rgba(20, 14, 6, 255);
    const float bw = std::max(24.0f * f.s, ui::List::measure(badge, bst) + 14.0f * f.s);
    const float bh = 22.0f * f.s;
    out_ui.rect(bx1 - bw, by0, bx1, by0 + bh, ui::rgba(255, 206, 36, 255), 11.0f * f.s);
    out_ui.text(bx1 - 0.5f * bw, by0 + 4.5f * f.s, badge, bst);
  }

  draw_fh2_help_bar(out_ui, fw, fh,
                    {{"A", loc_upper(ctx.loc, "HelpButtons", "IDS_Select", "SELECT")},
                     {"B", loc_upper(ctx.loc, "PauseMenu", "IDS_Resume", "RESUME")},
                     {"LB", loc_upper(ctx.loc, "Common", "IDS_PrevTab", "PREV TAB")},
                     {"RB", loc_upper(ctx.loc, "Common", "IDS_NextTab", "NEXT TAB")}});
  return drawn > 0;
}

bool draw_fh2_map_scene(Renderer* renderer, Ui4GpuBridge& bridge, MultiGameUi4Host& ui4_host,
                        const shift::ui::UiViewModel& vm, const Fh2RetailMenuContext& ctx, float fw, float fh,
                        ui::List& out_ui) {
  (void)vm;
  const SceneFrame f = SceneScreen::frame(fw, fh);
  const float sc_val = f.s;
  bool drew_bg = false;

  out_ui.rect(0.0f, 0.0f, fw, fh, ui::rgba(14, 28, 44, 255));

  const auto& mstate = ui4_host.fh2_map_state();
  const int sel_idx = std::clamp(mstate.selected_hub_idx, 0, 5);
  const float zoom = std::clamp(mstate.zoom, 1.0f, 2.6f);
  const float pan_u = std::clamp(mstate.pan_u, -0.35f, 0.35f);
  const float pan_v = std::clamp(mstate.pan_v, -0.35f, 0.35f);
  const int filter_mode = std::clamp(mstate.filter_mode, 0, 2);

  struct HubWorldDef {
    const char* name;
    double wx;
    double wz;
    bool festival;
  };
  static constexpr std::array<HubWorldDef, 6> kHubDefs = {{
      {"SISTERON", -4150.0, -1727.4, false},
      {"SAINT-MARTIN", 1965.0, -3075.0, false},
      {"NICE", -344.9, -5813.2, false},
      {"CASTELLETTO", 9544.5, -7944.3, true},
      {"SAN GIOVANNI", 5221.8, -3423.0, false},
      {"MONTELLINO", 8845.0, -2810.0, false},
  }};
  std::array<std::array<float, 2>, 6> hub_uv{};
  for (size_t i = 0; i < 6u; ++i) {
    float hu = 0.5f, hv = 0.5f;
    (void)fh2_map_world_to_uv(kHubDefs[i].wx, kHubDefs[i].wz, hu, hv);
    hub_uv[i] = {std::clamp(hu, 0.02f, 0.98f), std::clamp(hv, 0.02f, 0.98f)};
  }

  // Compute visible UV window centered on selected hub + pan offset, clamped to [0..1].
  const float half_u = 0.5f / zoom;
  const float half_v = 0.5f / zoom;
  const float center_u = std::clamp(0.5f + pan_u + (zoom > 1.05f ? (hub_uv[size_t(sel_idx)][0] - 0.5f) * 0.65f : 0.0f),
                                    half_u, 1.0f - half_u);
  const float center_v = std::clamp(0.5f + pan_v + (zoom > 1.05f ? (hub_uv[size_t(sel_idx)][1] - 0.5f) * 0.65f : 0.0f),
                                    half_v, 1.0f - half_v);
  const float vis_u0 = center_u - half_u;
  const float vis_u1 = center_u + half_u;
  const float vis_v0 = center_v - half_v;
  const float vis_v1 = center_v + half_v;

  auto uv_to_screen = [&](float u, float v) -> std::array<float, 2> {
    const float nu = (u - vis_u0) / std::max(1e-4f, vis_u1 - vis_u0);
    const float nv = (v - vis_v0) / std::max(1e-4f, vis_v1 - vis_v0);
    return {nu * fw, nv * fh};
  };

  auto retail_bridge = g_active_bridge.lock();
  if (retail_bridge) {
    ensure_map_profiles_loaded(*retail_bridge, ctx.vfs);
    ensure_map_icon_sheets_loaded(*retail_bridge, ctx.vfs, ctx.lang);
    std::array<float, 4> vp_uv{};
    if (update_map_viewport_composite(*retail_bridge, ctx.vfs, vis_u0, vis_v0, vis_u1, vis_v1, vp_uv)) {
      out_ui.image(0.0f, 0.0f, fw, fh, vp_uv, ui::rgba(255, 255, 255, 255));
      drew_bg = true;
    }
  }
  if (!drew_bg && ctx.vfs) {
    const Ui4AtlasSlot map_slot =
        bridge.resolve_horizon_sprite(renderer, *ctx.vfs, "Map/background/low-0-0.xds", 1024u);
    if (map_slot.valid) {
      const std::array<float, 4> cropped = {
          map_slot.uv[0] + vis_u0 * (map_slot.uv[2] - map_slot.uv[0]),
          map_slot.uv[1] + vis_v0 * (map_slot.uv[3] - map_slot.uv[1]),
          map_slot.uv[0] + vis_u1 * (map_slot.uv[2] - map_slot.uv[0]),
          map_slot.uv[1] + vis_v1 * (map_slot.uv[3] - map_slot.uv[1]),
      };
      out_ui.image(0.0f, 0.0f, fw, fh, cropped, ui::rgba(255, 255, 255, 255));
      drew_bg = true;
    }
  }

  // Subtle top/bottom vignette so H_MAP's PlayerBar and ButtonBar stay legible.
  out_ui.fullscreen_band(0.0f, 0.0f, fw, 92.0f * sc_val, ui::rgba(8, 12, 20, 185), ui::rgba(8, 12, 20, 0));
  out_ui.fullscreen_band(0.0f, fh - 96.0f * sc_val, fw, fh, ui::rgba(8, 12, 20, 0), ui::rgba(8, 12, 20, 200));

  // GPS route polyline projected through fh2_map_world_to_uv().
  if (ctx.gps_route.size() >= 2u) {
    const uint32_t glow_col = ui::rgba(24, 212, 255, 120);
    const uint32_t core_col = ui::rgba(88, 238, 255, 252);
    for (size_t i = 1; i < ctx.gps_route.size(); ++i) {
      float u0 = 0.0f, v0 = 0.0f, u1 = 0.0f, v1 = 0.0f;
      if (!fh2_map_world_to_uv(ctx.gps_route[i - 1][0], ctx.gps_route[i - 1][1], u0, v0) ||
          !fh2_map_world_to_uv(ctx.gps_route[i][0], ctx.gps_route[i][1], u1, v1)) {
        continue;
      }
      const auto p0 = uv_to_screen(u0, v0);
      const auto p1 = uv_to_screen(u1, v1);
      if ((p0[0] < -24.0f && p1[0] < -24.0f) || (p0[0] > fw + 24.0f && p1[0] > fw + 24.0f) ||
          (p0[1] < -24.0f && p1[1] < -24.0f) || (p0[1] > fh + 24.0f && p1[1] > fh + 24.0f)) {
        continue;
      }
      out_ui.line(p0[0], p0[1], p1[0], p1[1], 7.0f * sc_val, glow_col);
      out_ui.line(p0[0], p0[1], p1[0], p1[1], 3.0f * sc_val, core_col);
    }
  }

  const bool have_icons = retail_bridge && retail_bridge->has_icon_sheet_large;
  auto draw_sheet_icon = [&](float sx, float sy, float half_sz, int cx, int cy, uint32_t tint) {
    if (!have_icons) return false;
    out_ui.image(sx - half_sz, sy - half_sz, sx + half_sz, sy + half_sz,
                 map_icon_cell_uv(retail_bridge->icon_sheet_large_uv, cx, cy), tint);
    return true;
  };

  // Render filtered ctx.map_pois using real 8x8 MapIconSheet atlas icons!
  for (const auto& poi : ctx.map_pois) {
    const bool is_hub_or_event = (poi.kind == 0u || poi.kind == 5u || poi.kind == 6u);
    const bool is_collectible = (poi.kind == 1u || poi.kind == 2u || poi.kind == 3u || poi.kind == 4u);
    if (filter_mode == 1 && !is_hub_or_event) continue;
    if (filter_mode == 2 && !is_collectible) continue;
    if (poi.kind == 0u) continue;  // 6 hubs are rendered with interactive HitZones below.

    float pu = 0.0f, pv = 0.0f;
    if (!fh2_map_world_to_uv(poi.x, poi.z, pu, pv)) continue;
    const auto p = uv_to_screen(pu, pv);
    if (p[0] < 18.0f * sc_val || p[0] > fw - 18.0f * sc_val || p[1] < 72.0f * sc_val || p[1] > fh - 72.0f * sc_val) {
      continue;
    }

    int icx = 5, icy = 0;
    uint32_t fb_col = ui::rgba(255, 255, 255, 240);
    float icon_r = 14.0f * sc_val;
    switch (poi.kind) {
      case 1u:  // speed_camera
        icx = poi.completed ? 0 : 1;
        icy = 3;
        fb_col = ui::rgba(36, 214, 248, 245);
        break;
      case 2u:  // barnfind
        icx = poi.completed ? 1 : 0;
        icy = 4;
        fb_col = ui::rgba(255, 188, 52, 245);
        icon_r = 16.0f * sc_val;
        break;
      case 3u:  // flyer_credits (XP / credits board)
        icx = poi.completed ? 7 : 6;
        icy = 3;
        fb_col = ui::rgba(246, 134, 18, 240);
        icon_r = 12.0f * sc_val;
        break;
      case 4u:  // flyer_fasttravel
        icx = poi.completed ? 4 : 3;
        icy = 1;
        fb_col = ui::rgba(146, 86, 255, 240);
        icon_r = 12.0f * sc_val;
        break;
      case 5u:  // bucket_list_slot
        icx = 1;
        icy = 1;
        fb_col = ui::rgba(255, 206, 46, 250);
        icon_r = 16.0f * sc_val;
        break;
      case 6u:  // racecentral (festival)
        icx = 4;
        icy = 2;
        fb_col = ui::rgba(244, 58, 98, 255);
        icon_r = 19.0f * sc_val;
        break;
      default:
        break;
    }
    const uint32_t tint = poi.completed ? ui::rgba(195, 200, 210, 220) : ui::rgba(255, 255, 255, 255);
    if (!draw_sheet_icon(p[0], p[1], icon_r, icx, icy, tint)) {
      out_ui.circle(p[0], p[1], icon_r * 0.55f, ui::rgba(10, 14, 22, 220));
      out_ui.circle(p[0], p[1], icon_r * 0.42f, fb_col);
    }
  }

  // Render the 6 calibrated Southern Europe hubs + kFh2HitMapHub HitZones.
  std::array<float, 2> sel_screen = {fw * 0.5f, fh * 0.5f};
  ui::TextStyle pin_st{};
  pin_st.font = ui::Font::kE;
  pin_st.size = 11.5f * sc_val;
  pin_st.color = ui::rgba(255, 255, 255, 250);
  pin_st.align = ui::Align::kCenter;

  for (int i = 0; i < 6; ++i) {
    const auto p = uv_to_screen(hub_uv[size_t(i)][0], hub_uv[size_t(i)][1]);
    const bool sel = (i == sel_idx);
    if (sel) sel_screen = p;
    if (p[0] < 16.0f * sc_val || p[0] > fw - 16.0f * sc_val || p[1] < 64.0f * sc_val || p[1] > fh - 64.0f * sc_val) {
      continue;
    }
    const float icon_r = (sel ? 21.0f : 16.5f) * sc_val;
    if (sel) {
      out_ui.arc(p[0], p[1], icon_r + 5.0f * sc_val, 2.4f * sc_val, 0.0f, 6.2831853f, ui::rgba(255, 198, 48, 245),
                 false);
    }
    const int icx = kHubDefs[size_t(i)].festival ? 4 : 5;
    const int icy = kHubDefs[size_t(i)].festival ? 2 : 0;
    if (!draw_sheet_icon(p[0], p[1], icon_r, icx, icy, ui::rgba(255, 255, 255, 255))) {
      const float r = (sel ? 12.0f : 8.5f) * sc_val;
      const uint32_t col = sel ? ui::rgba(255, 136, 14, 255) : ui::rgba(244, 62, 98, 240);
      out_ui.circle(p[0], p[1], r + 2.5f * sc_val, ui::rgba(10, 14, 22, 220));
      out_ui.circle(p[0], p[1], r, col);
    }
    const float tw = ui::List::measure(kHubDefs[size_t(i)].name, pin_st);
    const float pill_y0 = p[1] + icon_r + 2.0f * sc_val;
    out_ui.rect(p[0] - 0.5f * tw - 7.0f * sc_val, pill_y0, p[0] + 0.5f * tw + 7.0f * sc_val, pill_y0 + 18.0f * sc_val,
                sel ? ui::rgba(246, 134, 18, 232) : ui::rgba(12, 16, 24, 212), 3.0f * sc_val);
    out_ui.text(p[0], pill_y0 + 3.0f * sc_val, kHubDefs[size_t(i)].name, pin_st);

    const float hit_r = std::max(icon_r + 6.0f * sc_val, 0.5f * tw + 8.0f * sc_val);
    out_ui.add_hit(p[0] - hit_r, p[1] - icon_r - 4.0f * sc_val, p[0] + hit_r, pill_y0 + 20.0f * sc_val, kFh2HitMapHub,
                   i);
  }

  // Real player chevron at fh2_map_world_to_uv(ctx.map_player_x, ctx.map_player_z).
  {
    float pu = hub_uv[size_t(sel_idx)][0];
    float pv = hub_uv[size_t(sel_idx)][1];
    if (std::fabs(ctx.map_player_x) > 1e-2f || std::fabs(ctx.map_player_z) > 1e-2f) {
      (void)fh2_map_world_to_uv(double(ctx.map_player_x), double(ctx.map_player_z), pu, pv);
    }
    const auto pp = uv_to_screen(pu, pv);
    if (pp[0] >= 12.0f * sc_val && pp[0] <= fw - 12.0f * sc_val && pp[1] >= 56.0f * sc_val &&
        pp[1] <= fh - 56.0f * sc_val) {
      const float pr = 15.0f * sc_val;
      if (!draw_sheet_icon(pp[0], pp[1], pr, 2, 3, ui::rgba(255, 224, 72, 255))) {
        out_ui.circle(pp[0], pp[1], 8.5f * sc_val, ui::rgba(255, 206, 48, 245));
        out_ui.line(pp[0], pp[1] - 6.0f * sc_val, pp[0] - 4.5f * sc_val, pp[1] + 4.0f * sc_val, 2.2f * sc_val,
                    ui::rgba(16, 20, 28, 255));
        out_ui.line(pp[0], pp[1] - 6.0f * sc_val, pp[0] + 4.5f * sc_val, pp[1] + 4.0f * sc_val, 2.2f * sc_val,
                    ui::rgba(16, 20, 28, 255));
      }
    }
  }

  // Composite the REAL retail H_MAP Anark UI4 scene right on top!
  SceneScreen sc("H_MAP");
  if (!sc.ok()) return drew_bg;
  const SceneDraw& sd = sc.scene();
  sc.bindings().fit_text = false;

  if (const fh1::UiScene* raw_sc = sd.scene()) {
    for (size_t ni = 0; ni < raw_sc->nodes.size(); ++ni) {
      const int oi = raw_sc->nodes[ni].object_index;
      if (oi < 0 || size_t(oi) >= raw_sc->objects.size()) continue;
      const auto& obj = raw_sc->objects[size_t(oi)];
      if (obj.kind != fh1::UiObjectKind::kModel) continue;
      if (obj.name == "ButtonGrad") continue;
      const auto r = sd.rect(int(ni));
      if (std::fabs(r[2] - r[0]) > 700.0f && std::fabs(r[3] - r[1]) > 380.0f) {
        sc.hide(int(ni));
      }
    }
  }

  if (const int ov = sc.node("MAP_OVERLAY"); ov >= 0) {
    sc.show(ov, 1.0f);
    sc.hide(child(sd, ov, "CURSOR_WINDOW"));
    // Move CURSOR and CURSOR_SNAP to the selected hub's canvas coordinates!
    const float sel_cx = (sel_screen[0] - f.ox) / std::max(0.1f, f.s);
    const float sel_cy = (sel_screen[1] - f.oy) / std::max(0.1f, f.s);
    if (const int cur = child(sd, ov, "CURSOR"); cur >= 0) {
      show_subtree_raised(sc, cur, 0.90f);
      sc.at(cur).dx = sel_cx - sd.at(cur)[0];
      sc.at(cur).dy = sel_cy - sd.at(cur)[1];
    }
    if (const int snap = child(sd, ov, "CURSOR_SNAP"); snap >= 0) {
      show_subtree_raised(sc, snap, 0.78f);
      sc.at(snap).dx = sel_cx - sd.at(snap)[0];
      sc.at(snap).dy = sel_cy - sd.at(snap)[1];
    }

    const std::string sel_hub = MultiGameUi4Host::fh2_map_hub_name(sel_idx);
    const std::string filt_str =
        (filter_mode == 1) ? loc_upper(ctx.loc, "Map", "IDS_Filter_HubsEvents", "HUBS & EVENTS")
        : (filter_mode == 2) ? loc_upper(ctx.loc, "Map", "IDS_Filter_Collectibles", "COLLECTIBLES")
                             : loc_upper(ctx.loc, "InGame", "IDS_Filter_All", "ALL");
    if (const int cp = child(sd, ov, "CONTEXT_POPUP"); cp >= 0) {
      sc.show(cp, 1.0f);
      sc.hide(child(sd, cp, "InfoBoxClass"));
      if (const int ib = child(sd, cp, "InfoBox"); ib >= 0) {
        sc.show(ib, 1.0f);
        const std::string info_s =
            upper_ascii(sel_hub) + "  -  " + loc_upper(ctx.loc, "Map", "IDS_RoadTripHub", "ROAD TRIP HUB") + "  [" +
            filt_str + "]";
        const int info_txt = child(sd, ib, "TEXT_INFO");
        sc.text(info_txt, info_s);
        if (const int pill = child(sd, ib, "Pill"); pill >= 0) {
          const float iw = (info_txt >= 0) ? sd.measure(info_txt, info_s) : 280.0f;
          sc.at(pill).tint = ui::rgba(14, 18, 26, 232);
          sc.at(pill).visible_width = std::clamp(iw + 36.0f, 260.0f, 480.0f);
        }
      }
    }

    const std::string ft_cost_s = ctx.fast_travel_free ? loc_upper(ctx.loc, "Main", "IDS_Free", "FREE")
                                                       : (format_credits(ctx.fast_travel_cost_cr) + " CR");
    if (const int st = child(sd, ov, "STATISTICS"); st >= 0) {
      sc.show(st, 1.0f);
      const int grp = child(sd, st, "Group");
      sc.hide(child(sd, grp, "MapIcon"));
      sc.text(child(sd, grp, "TEXT_TITLE"), loc_upper(ctx.loc, "Map", "IDS_HorizonEurope", "HORIZON EUROPE"));
      if (const int tbar = child(sd, grp, "MapEventTitleBar"); tbar >= 0) {
        for (int c : sd.children_of(tbar)) sc.at(c).tint = ui::rgba(246, 134, 18, 240);
      }
      struct StatRow {
        std::string name;
        std::string val;
      };
      const std::array<StatRow, 6> stats = {{
          {loc_upper(ctx.loc, "Map", "IDS_Stat_Hubs", "ROAD TRIP HUBS"),
           std::to_string(ctx.hubs_unlocked) + " / " + std::to_string(std::max(1, ctx.hubs_total))},
          {loc_upper(ctx.loc, "Map", "IDS_Stat_Championships", "CHAMPIONSHIPS"),
           std::to_string(ctx.championships_won) + " / " + std::to_string(std::max(1, ctx.championships_total))},
          {loc_upper(ctx.loc, "Map", "IDS_Stat_BonusBoards", "BONUS BOARDS"),
           std::to_string(ctx.boards_smashed) + " / " + std::to_string(std::max(1, ctx.boards_total))},
          {loc_upper(ctx.loc, "Map", "IDS_Stat_BarnFinds", "BARN FINDS"),
           std::to_string(ctx.barns_found) + " / " + std::to_string(std::max(1, ctx.barns_total))},
          {loc_upper(ctx.loc, "Map", "IDS_Stat_SpeedTraps", "SPEED TRAPS"),
           std::to_string(ctx.speed_traps_cleared) + " / " + std::to_string(std::max(1, ctx.speed_traps_total))},
          {loc_upper(ctx.loc, "PauseMenu", "IDS_FastTravel", "FAST TRAVEL"), ft_cost_s},
      }};
      for (int i = 0; i < 6; ++i) {
        const int srow = child(sd, grp, "Stat" + std::to_string(i + 1));
        if (srow < 0) continue;
        sc.show(srow, 1.0f);
        const int name_n = child_path(sd, srow, "NameGroup/TEXT_NAME");
        const int val_n = child_path(sd, srow, "ValueGroup/TEXT_VALUE");
        // Clamp label width cleanly inside the 280px bar so zero label ever collides with its right-aligned value.
        if (name_n >= 0) {
          const float nw = sd.measure(name_n, stats[size_t(i)].name);
          const float max_name_w = 176.0f;
          float nsc = 1.0f;
          if (nw > max_name_w && nw > 1.0f) {
            nsc = std::clamp(max_name_w / nw, 0.72f, 1.0f);
            sc.at(name_n).scale = nsc;
          }
          const std::string& raw_name = stats[size_t(i)].name;
          const std::string out_name =
              (nw * nsc <= max_name_w + 1.0f) ? raw_name : clamp_text_width(sd, name_n, raw_name, (max_name_w / nsc) + 1.0f);
          sc.text(name_n, out_name);
        }
        sc.text(val_n, stats[size_t(i)].val);
        if (const int bar = child(sd, srow, "MapEventBar"); bar >= 0) {
          for (int c : sd.children_of(bar)) sc.at(c).tint = ui::rgba(14, 18, 26, 228);
        }
      }
    }

    if (const int det = child(sd, ov, "DETAIL"); det >= 0) {
      for (int c : sd.children_of(det)) sc.hide(c);
    }
  }
  prepare_inline_button_bar(sc, sc.node("ButtonBar"));
  bind_anthem_player_bar(sc, sc.node("PlayerBar"), ctx);
  sc.hide(sc.node("Tip"));

  const int drawn = sc.draw(out_ui, f);
  const std::string ft_cost_btn = ctx.fast_travel_free ? loc_upper(ctx.loc, "Main", "IDS_Free", "FREE")
                                                       : (format_credits(ctx.fast_travel_cost_cr) + " CR");
  std::string ft_prompt = loc_table_raw(ctx.loc, "HelpButtons", "IDS_FastTravel");
  if (!ft_prompt.empty() && ft_prompt.find("{0}") != std::string::npos) {
    ft_prompt = upper_ascii(loc_format_1(ft_prompt, ft_cost_btn));
  } else {
    ft_prompt = loc_upper(ctx.loc, "PauseMenu", "IDS_FastTravel", "FAST TRAVEL") + " (" + ft_cost_btn + ")";
  }
  draw_fh2_help_bar(out_ui, fw, fh,
                    {{"A", ft_prompt},
                     {"X", loc_upper(ctx.loc, "HelpButtons", "IDS_SetDestination", "SET GPS")},
                     {"Y", loc_upper(ctx.loc, "Map", "IDS_Filter", "FILTER")},
                     {"B", loc_upper(ctx.loc, "HelpButtons", "IDS_Back", "CLOSE MAP")}});
  return drew_bg || (drawn > 0);
}

bool draw_fh2_starting_grid_scene(const Fh2RetailMenuContext& ctx, float fw, float fh, ui::List& out_ui) {
  SceneScreen sc("Anth_STARTING_GRID");
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  const SceneFrame f = SceneScreen::frame(fw, fh);
  sc.bindings().fit_text = false;

  sc.show(sc.node("BG_Fade"), 0.55f);
  sc.hide(sc.node("Timer"));

  const int rh = sc.node("RotationHelper");
  if (rh >= 0) {
    sc.show(rh, 1.0f);
    if (const int tt = child(sd, rh, "TitleTape"); tt >= 0) {
      sc.show(tt, 1.0f);
      const int g = child(sd, tt, "Group");
      sc.hide(child(sd, g, "TitleTapeText_Previous"));
      sc.text(child(sd, g, "TitleTapeText"), loc_upper(ctx.loc, "PreRace", "IDS_StartingGrid", "STARTING GRID"));
    }
    if (const int dl = child(sd, rh, "DRIVER_LIST"); dl >= 0) {
      sc.show(dl, 1.0f);
      sc.hide(child(sd, dl, "PLAYER"));
      sc.hide(child(sd, dl, "NAV_POSITION_INDICATOR"));
      if (const int hd = child(sd, dl, "Heading"); hd >= 0) {
        sc.show(hd, 1.0f);
        const int ht = child(sd, hd, "Text");
        sc.text(child(sd, ht, "TEXT_POSITION"), loc_upper(ctx.loc, "InGame", "IDS_Place", "POS"));
        sc.text(child(sd, ht, "TEXT_PLAYER"), loc_upper(ctx.loc, "PreRace", "IDS_Driver", "DRIVER"));
        sc.text(child(sd, ht, "TEXT_CAR"), loc_upper(ctx.loc, "PreRace", "IDS_Car", "CAR"));
        sc.text(child(sd, ht, "TEXT_CLASS"), loc_upper(ctx.loc, "MyProfile", "IDS_Class", "CLASS"));
        if (const int hr = child(sd, hd, "Rectangle"); hr >= 0) {
          sc.at(hr).tint = ui::rgba(14, 18, 26, 232);
        }
      }
      const int grp = child(sd, dl, "Group");
      const size_t n = std::min<size_t>(8u, ctx.grid_rows.size());
      for (size_t i = 0; i < 8u; ++i) {
        const int item = child(sd, grp, "I_LIST_ITEM" + std::to_string(i + 1));
        if (item < 0) continue;
        if (i >= n) {
          sc.hide(item);
          continue;
        }
        sc.show(item, 1.0f);
        const int pill = child(sd, item, "Pill");
        sc.show(pill, 1.0f);
        const RaceHudRow& row = ctx.grid_rows[i];
        sc.text(child(sd, pill, "TEXT_POSITION"), std::to_string(row.place));
        sc.text(child(sd, pill, "TEXT_PLAYER"), row.name);
        sc.hide(child(sd, pill, "TEXT_CLUB"));
        sc.hide(child(sd, pill, "TeamColor"));
        sc.hide(child(sd, pill, "Wristband"));
        const int ci = child(sd, pill, "CarInfoGroup");
        const std::string car_s = (i < ctx.grid_cars.size()) ? ctx.grid_cars[i] : ctx.car_name;
        const std::string cls_s = (i < ctx.grid_classes.size()) ? ctx.grid_classes[i] : ctx.car_class;
        const int pi_val = (i < ctx.grid_pis.size()) ? ctx.grid_pis[i] : ctx.car_pi;
        const int car_n = child(sd, ci, "TEXT_CAR");
        sc.text(car_n, clamp_text_width(sd, car_n, car_s, 248.0f));
        if (const int csm = child(sd, ci, "CLASS_SM"); csm >= 0) {
          sc.show(csm, 1.0f);
          sc.text(child_path(sd, csm, "Group/TEXT_PI"), std::to_string(pi_val));
          if (const int badge = child_path(sd, csm, "Group/CLASS_A"); badge >= 0) {
            sc.at(badge).texture = class_sm_texture(cls_s);
          }
        }
        if (const int rect = child(sd, pill, "Rectangle"); rect >= 0) {
          sc.show(rect, row.player ? 0.92f : 0.72f);
          sc.at(rect).tint = row.player ? ui::rgba(246, 134, 18, 255) : ui::rgba(18, 22, 30, 255);
        }
      }
    }
  }
  bind_anthem_player_bar(sc, sc.node("PlayerBar"), ctx);
  prepare_inline_button_bar(sc, sc.node("ButtonBar"));
  const int drawn = sc.draw(out_ui, f);
  draw_fh2_help_bar(out_ui, fw, fh,
                    {{"A", loc_upper(ctx.loc, "HelpButtons", "IDS_StartRace", "START RACE")},
                     {"B", loc_upper(ctx.loc, "HelpButtons", "IDS_Back", "BACK")}});
  return drawn > 0;
}

bool draw_fh2_prerace_assists_scene(const MultiGameShell& shell, const Fh2RetailMenuContext& ctx, float fw, float fh,
                                    ui::List& out_ui) {
  const SceneFrame f = SceneScreen::frame(fw, fh);
  const float s = f.s;

  // Render Anth_RaceMenu (fallback Anth_STARTING_GRID) as the authentic Anark backdrop!
  bool drew_scene = false;
  {
    SceneScreen sc("Anth_RaceMenu");
    if (!sc.ok()) sc = SceneScreen("Anth_STARTING_GRID");
    if (sc.ok()) {
      const SceneDraw& sd = sc.scene();
      sc.bindings().fit_text = false;
      const int bg_fade = sc.node("BG_Fade");
      const int tt = sc.node("TitleTape");
      const int pb = sc.node("PlayerBar");
      const int bb = sc.node("ButtonBar");
      if (const fh1::UiScene* raw = sd.scene(); raw)
        for (int i = 0; i < int(raw->nodes.size()); ++i)
          if (raw->nodes[size_t(i)].parent < 0 && i != bg_fade && i != tt && i != pb && i != bb) sc.hide(i);
      sc.show(bg_fade, 0.58f);
      sc.hide(sc.node("Timer"));
      sc.hide(sc.node("Multiplayer_Timer"));
      if (tt >= 0) {
        sc.show(tt, 1.0f);
        const int g = child(sd, tt, "Group");
        sc.text(child(sd, g, "TitleTapeText_Previous"), upper_ascii(ctx.hub_name));
        sc.text(child(sd, g, "TitleTapeText"), loc_upper(ctx.loc, "PreRace", "IDS_PreRace", "PRE-RACE"));
      }
      bind_anthem_player_bar(sc, pb, ctx);
      prepare_inline_button_bar(sc, bb);
      drew_scene = sc.draw(out_ui, f) > 0;
    }
  }
  if (!drew_scene) out_ui.fullscreen_backdrop(0.0f, 0.0f, fw, fh, ui::rgba(10, 14, 22, 185));
  const auto& a = shell.assists();
  const size_t cur = std::min<size_t>(4u, shell.prerace_cursor());
  const std::string on_s = loc_upper(ctx.loc, "Options", "IDS_On", "ON");
  const std::string off_s = loc_upper(ctx.loc, "Options", "IDS_Off", "OFF");
  const std::string line_s = (a.suggested_line == SuggestedLineMode::kOff) ? off_s
                             : (a.suggested_line == SuggestedLineMode::kBrakingOnly)
                                 ? loc_upper(ctx.loc, "Options", "IDS_BrakingOnly", "BRAKING")
                                 : loc_upper(ctx.loc, "Options", "IDS_Full", "FULL");
  const std::array<std::tuple<std::string, std::string, bool>, 5> rows = {{
      {loc_upper(ctx.loc, "InGame", "IDS_ABS", "ABS"), a.abs ? on_s : off_s, false},
      {loc_upper(ctx.loc, "InGame", "IDS_TCS", "TCS"), a.tcs ? on_s : off_s, false},
      {loc_upper(ctx.loc, "InGame", "IDS_STM", "STM"), a.stm ? on_s : off_s, false},
      {loc_upper(ctx.loc, "Options", "IDS_BrakingLine", "BRAKING LINE"), line_s, false},
      {loc_upper(ctx.loc, "HelpButtons", "IDS_StartRace", "START RACE"),
       "+" + std::to_string(shell.assist_cr_bonus_pct()) + "% CR", true},
  }};
  const float px0 = f.x(84.0f), py0 = f.y(184.0f), pw = 540.0f * s, ph = 398.0f * s;
  const float row_h = 54.0f * s, row_gap = 10.0f * s;
  auto draw_card_frame = [&](float x0, float w, const std::string& title, const std::string& badge) {
    out_ui.shadow(x0, py0, x0 + w, py0 + ph, ui::rgba(0, 0, 0, 165), 6.0f * s, 14.0f * s);
    out_ui.rect(x0, py0, x0 + w, py0 + ph, ui::rgba(14, 18, 28, 232), 6.0f * s, ui::rgba(20, 26, 38, 238));
    out_ui.rect(x0, py0, x0 + w, py0 + 3.5f * s, ui::rgba(246, 134, 18, 255));
    out_ui.frame(x0, py0, x0 + w, py0 + ph, ui::rgba(255, 255, 255, 58), 1.2f * s, 6.0f * s);
    ui::TextStyle hst{.size = 18.0f * s, .color = ui::rgba(255, 255, 255, 255), .font = ui::Font::kE};
    ui::TextStyle bst{
        .size = 13.0f * s, .color = ui::rgba(255, 206, 68, 255), .align = ui::Align::kRight, .font = ui::Font::kD};
    out_ui.text(x0 + 20.0f * s, py0 + 18.0f * s, title, hst);
    out_ui.text(x0 + w - 20.0f * s, py0 + 21.0f * s, badge, bst);
  };
  draw_card_frame(px0, pw, loc_upper(ctx.loc, "Options", "IDS_DifficultyAssists", "DIFFICULTY & ASSISTS"),
                  loc_upper(ctx.loc, "PreRace", "IDS_AssistBonus", "BONUS") + ": +" +
                      std::to_string(shell.assist_cr_bonus_pct()) + "% CR");
  const float row_x0 = px0 + 18.0f * s, row_w = pw - 36.0f * s;
  float ry = py0 + 58.0f * s;
  for (size_t i = 0; i < rows.size(); ++i) {
    const auto& [r_lbl, r_val, r_cta] = rows[i];
    const bool sel = (i == cur);
    const uint32_t bg = r_cta ? (sel ? ui::rgba(246, 134, 18, 255) : ui::rgba(196, 98, 14, 232))
                              : (sel ? ui::rgba(246, 134, 18, 240) : ui::rgba(26, 32, 46, 224));
    out_ui.rect(row_x0, ry, row_x0 + row_w, ry + row_h, bg, 5.0f * s);
    out_ui.frame(row_x0, ry, row_x0 + row_w, ry + row_h,
                 sel ? ui::rgba(255, 244, 210, 245) : ui::rgba(255, 255, 255, 42), sel ? 1.8f * s : 1.0f * s, 5.0f * s);
    const uint32_t vc = sel ? ui::rgba(255, 255, 255, 255) : ui::rgba(255, 212, 92, 248);
    out_ui.text(row_x0 + 18.0f * s, ry + 18.5f * s, r_lbl,
                {.size = 15.5f * s, .color = ui::rgba(255, 255, 255, 255), .font = ui::Font::kE});
    out_ui.text(row_x0 + row_w - 42.0f * s, ry + 18.5f * s, r_val,
                {.size = 15.5f * s, .color = vc, .align = ui::Align::kRight, .font = ui::Font::kE});
    out_ui.add_hit(row_x0, ry, row_x0 + row_w, ry + row_h, r_cta ? ui::kHitConfirm : ui::kHitRow, int(i));
    if (!r_cta) {
      const float ax_l = row_x0 + row_w - 156.0f * s, ax_r = row_x0 + row_w - 22.0f * s;
      ui4::opt_arrow(out_ui, ax_l, ry + 0.5f * row_h, 14.0f * s, -1, ui::rgba(255, 255, 255, 230));
      ui4::opt_arrow(out_ui, ax_r, ry + 0.5f * row_h, 14.0f * s, +1, ui::rgba(255, 255, 255, 230));
      out_ui.add_hit(ax_l - 14.0f * s, ry, ax_l + 14.0f * s, ry + row_h, ui::kHitStepLeft, int(i));
      out_ui.add_hit(ax_r - 14.0f * s, ry, ax_r + 14.0f * s, ry + row_h, ui::kHitStepRight, int(i));
    }
    ry += row_h + row_gap;
  }
  const float rx0 = px0 + pw + 28.0f * s, rw = 520.0f * s;
  draw_card_frame(rx0, rw, "DRIVER & SIMULATION",
                  "TOTAL: +" + std::to_string(shell.difficulty_credit_bonus_pct()) + "% CR");
  const std::array<std::pair<const char*, std::string>, 5> drows = {{
      {"DRIVATAR DIFFICULTY", upper_ascii(ai_difficulty_name(a.ai_difficulty))},
      {"STEERING", upper_ascii(steering_assist_mode_name(a.steering_mode))},
      {"SHIFTING", upper_ascii(shifting_mode_name(a.effective_shifting_mode()))},
      {"DAMAGE & TYRE WEAR", upper_ascii(damage_mode_name(a.damage_mode))},
      {"REWIND", a.rewind_enabled ? on_s : off_s},
  }};
  float dry = py0 + 58.0f * s;
  for (const auto& dr : drows) {
    out_ui.rect(rx0 + 18.0f * s, dry, rx0 + rw - 18.0f * s, dry + row_h, ui::rgba(26, 32, 46, 224), 5.0f * s);
    out_ui.frame(rx0 + 18.0f * s, dry, rx0 + rw - 18.0f * s, dry + row_h, ui::rgba(255, 255, 255, 42), 1.0f * s,
                 5.0f * s);
    out_ui.text(rx0 + 36.0f * s, dry + 18.5f * s, dr.first,
                ui::TextStyle{.size = 15.0f * s, .color = ui::rgba(220, 228, 240, 255), .font = ui::Font::kE});
    out_ui.text(
        rx0 + rw - 36.0f * s, dry + 18.5f * s, dr.second,
        ui::TextStyle{
            .size = 15.0f * s, .color = ui::rgba(255, 212, 92, 248), .align = ui::Align::kRight, .font = ui::Font::kE});
    dry += row_h + row_gap;
  }

  draw_fh2_help_bar(out_ui, fw, fh,
                    {{"A", loc_upper(ctx.loc, "HelpButtons", "IDS_StartRace", "START RACE")},
                     {"B", loc_upper(ctx.loc, "HelpButtons", "IDS_Back", "BACK")}});
  return true;
}

bool draw_fh2_post_race_scene(const Fh2RetailMenuContext& ctx, float fw, float fh, ui::List& out_ui) {
  SceneScreen sc("H_POST_RACE_RESULTS");
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  const SceneFrame f = SceneScreen::frame(fw, fh);
  sc.bindings().fit_text = false;

  const PostRaceSummary* pr = ctx.post_race;
  const int finish_pos = pr ? int(std::max<uint32_t>(1u, pr->finish_position)) : std::max(1, ctx.post_race_place);
  const int total_racers =
      pr ? int(std::max<uint32_t>(1u, pr->total_racers)) : int(std::max<size_t>(1u, ctx.grid_rows.size()));
  const std::string event_lbl = (pr && !pr->event_title.empty()) ? upper_ascii(pr->event_title) : upper_ascii(ctx.hub_name);
  const int64_t total_cr_award =
      pr ? int64_t(pr->base_cr + pr->assist_bonus_cr + pr->clean_bonus_cr) : std::max<int64_t>(0, ctx.post_race_cr_award);
  const int64_t xp_award = pr ? int64_t(pr->xp_earned) : std::max<int64_t>(0, ctx.post_race_xp_award);
  const double best_lap = (pr && pr->best_lap_s > 0.01) ? pr->best_lap_s : ctx.post_race_time_s;

  sc.hide(sc.node("Timer"));
  const int rh = sc.node("RotationHelper");
  if (rh >= 0) {
    sc.show(rh, 1.0f);
    if (const int dl = child(sd, rh, "DRIVER_LIST"); dl >= 0) {
      sc.show(dl, 1.0f);
      sc.hide(child(sd, dl, "PLAYER"));
      sc.hide(child(sd, dl, "NAV_POSITION_INDICATOR"));
      if (const int st = child(sd, dl, "Screen_Titles"); st >= 0) {
        sc.show(st, 1.0f);
        if (const int tt = child(sd, st, "TitleTape"); tt >= 0) {
          sc.show(tt, 1.0f);
          const int g = child(sd, tt, "Group");
          sc.hide(child(sd, g, "TitleTapeText_Previous"));
          sc.text(child(sd, g, "TitleTapeText"), loc_upper(ctx.loc, "PostRace", "IDS_RaceResults", "RACE RESULTS"));
        }
        if (const int et = child(sd, st, "EventTape"); et >= 0) {
          sc.show(et, 1.0f);
          const int g = child(sd, et, "Group");
          sc.text(child(sd, g, "Text_Event"), event_lbl);
          sc.text(child(sd, g, "Text_Event_Number"), std::to_string(finish_pos));
          sc.text(child(sd, g, "Text_Slash"), "/");
          sc.text(child(sd, g, "Text_Event_Max_Number"), std::to_string(total_racers));
        }
      }
      if (const int hd = child(sd, dl, "Heading"); hd >= 0) {
        sc.show(hd, 1.0f);
        const int ht = child(sd, hd, "Text");
        sc.text(child(sd, ht, "TEXT_POSITION"), loc_upper(ctx.loc, "InGame", "IDS_Place", "POS"));
        sc.text(child(sd, ht, "TEXT_PLAYER"), loc_upper(ctx.loc, "PostRace", "IDS_Driver", "DRIVER"));
        sc.text(child(sd, ht, "TEXT_CAR"), loc_upper(ctx.loc, "PostRace", "IDS_Car", "CAR"));
        sc.text(child(sd, ht, "TEXT_CLASS"), loc_upper(ctx.loc, "MyProfile", "IDS_Class", "CLASS"));
        sc.text(child(sd, ht, "TEXT_HEADER1"), loc_upper(ctx.loc, "InGame", "IDS_Time", "TIME"));
        sc.text(child(sd, ht, "TEXT_HEADER2"), loc_upper(ctx.loc, "PostRace", "IDS_Reward", "REWARD"));
        sc.hide(child(sd, ht, "TEXT_HEADER3"));
        if (const int hr = child(sd, hd, "Rectangle"); hr >= 0) {
          sc.at(hr).tint = ui::rgba(14, 18, 26, 232);
        }
      }
      const int grp = child(sd, dl, "Group");
      const bool use_pr_rows = (pr && !pr->standings_rows.empty());
      const size_t n = std::min<size_t>(8u, use_pr_rows ? pr->standings_rows.size() : ctx.grid_rows.size());
      for (size_t i = 0; i < 8u; ++i) {
        const std::string nm = (i == 0) ? "I_LIST_ITEM" : ("I_LIST_ITEM" + std::to_string(i + 1));
        const int item = child(sd, grp, nm);
        if (item < 0) continue;
        if (i >= n) {
          sc.hide(item);
          continue;
        }
        sc.show(item, 1.0f);
        const int pill = child(sd, item, "Pill");
        const int bar = child(sd, item, "BAR");
        sc.show(pill, 1.0f);
        sc.show(bar, 1.0f);
        sc.hide(child(sd, pill, "TEXT_CLUB"));
        sc.hide(child(sd, pill, "TeamColor"));
        sc.hide(child(sd, pill, "Online"));
        sc.hide(child(sd, pill, "Wristband_LB"));

        bool is_player = false;
        std::string pos_s = std::to_string(i + 1u);
        std::string drv_s;
        std::string car_s = (i < ctx.grid_cars.size()) ? ctx.grid_cars[i] : ctx.car_name;
        std::string cls_s = (i < ctx.grid_classes.size()) ? ctx.grid_classes[i] : ctx.car_class;
        int pi_val = (i < ctx.grid_pis.size()) ? ctx.grid_pis[i] : ctx.car_pi;
        std::string time_s = (best_lap > 0.01) ? hud_clock(best_lap + double(i) * 1.15) : "--:--.---";
        std::string rew_s;

        if (use_pr_rows) {
          const std::string& raw = pr->standings_rows[i];
          is_player = (int(i + 1u) == finish_pos) || (lower_ascii(raw).find("player") != std::string::npos) ||
                      (!ctx.player_name.empty() && lower_ascii(raw).find(lower_ascii(ctx.player_name)) != std::string::npos);
          drv_s = raw;
          const size_t dash = raw.rfind(" - ");
          if (dash != std::string::npos) {
            drv_s = raw.substr(0, dash);
            time_s = raw.substr(dash + 3u);
          }
          rew_s = is_player ? ("+" + format_credits(total_cr_award) + " CR") : "";
        } else {
          const RaceHudRow& row = ctx.grid_rows[i];
          is_player = row.player;
          pos_s = std::to_string(row.place);
          drv_s = row.name;
          rew_s = is_player ? ("+" + format_credits(total_cr_award) + " CR") : "";
        }

        sc.text(child(sd, pill, "TEXT_POSITION"), pos_s);
        const int drv_n = child(sd, pill, "TEXT_PLAYER");
        sc.text(drv_n, clamp_text_width(sd, drv_n, drv_s, 210.0f));
        const int ci = child(sd, pill, "CarInfoGroup");
        const int car_n = child(sd, ci, "TEXT_CAR");
        sc.text(car_n, clamp_text_width(sd, car_n, car_s, 200.0f));
        if (const int csm = child(sd, ci, "CLASS_SM"); csm >= 0) {
          sc.show(csm, 1.0f);
          sc.text(child_path(sd, csm, "Group/TEXT_PI"), std::to_string(pi_val));
          if (const int badge = child_path(sd, csm, "Group/CLASS_A"); badge >= 0) {
            sc.at(badge).texture = class_sm_texture(cls_s);
          }
        }
        sc.text(child(sd, pill, "TEXT_RESULT1"), time_s);
        sc.text(child(sd, pill, "TEXT_RESULT2"), rew_s);
        sc.hide(child(sd, pill, "TEXT_RESULT3"));
        if (const int rect = child(sd, bar, "Rectangle"); rect >= 0) {
          sc.show(rect, is_player ? 0.92f : 0.74f);
          sc.at(rect).tint = is_player ? ui::rgba(246, 134, 18, 255) : ui::rgba(18, 22, 30, 255);
        }
      }
    }
  }
  prepare_inline_button_bar(sc, sc.node("ButtonBar"));
  const int drawn = sc.draw(out_ui, f);

  // Payout & Driver Level Breakdown Strip cleanly docked below standings!
  if (pr || total_cr_award > 0 || xp_award > 0) {
    const float s = f.s;
    const float bx0 = f.x(84.0f);
    const float bx1 = f.x(1196.0f);
    const float by0 = f.y(572.0f);
    const float bh = 66.0f * s;
    out_ui.rect(bx0, by0, bx1, by0 + bh, ui::rgba(12, 16, 26, 228), 5.0f * s);
    out_ui.frame(bx0, by0, bx1, by0 + bh, ui::rgba(246, 134, 18, 165), 1.2f * s, 5.0f * s);

    ui::TextStyle kst{};
    kst.font = ui::Font::kB;
    kst.size = 11.5f * s;
    kst.color = ui::rgba(186, 198, 214, 235);
    ui::TextStyle vst{};
    vst.font = ui::Font::kE;
    vst.size = 15.0f * s;
    vst.color = ui::rgba(255, 214, 72, 255);

    const std::string cr_detail =
        pr ? (loc_upper(ctx.loc, "PostRace", "IDS_Base", "BASE") + " " + format_credits(int64_t(pr->base_cr)) +
              "  +  " + loc_upper(ctx.loc, "PostRace", "IDS_Assists", "ASSISTS") + " " +
              format_credits(int64_t(pr->assist_bonus_cr)) + "  +  " +
              loc_upper(ctx.loc, "PostRace", "IDS_CleanLap", "CLEAN") + " " +
              format_credits(int64_t(pr->clean_bonus_cr)))
           : loc_upper(ctx.loc, "PostRace", "IDS_EventReward", "EVENT REWARD");
    out_ui.text(bx0 + 18.0f * s, by0 + 12.0f * s, cr_detail, kst);
    out_ui.text(bx0 + 18.0f * s, by0 + 32.0f * s,
                "+" + format_credits(total_cr_award) + " CR    /    +" + format_credits(xp_award) + " XP", vst);

    const int dlvl = pr ? int(std::max<uint32_t>(1u, pr->driver_level)) : std::max(1, ctx.driver_level);
    const float lprog = pr ? std::clamp(pr->level_progress_01, 0.0f, 1.0f) : 0.5f;
    const float bar_w = 240.0f * s;
    const float bar_x1 = bx1 - 18.0f * s;
    const float bar_x0 = bar_x1 - bar_w;
    ui::TextStyle lvst = vst;
    lvst.size = 13.0f * s;
    lvst.align = ui::Align::kRight;
    lvst.color = ui::rgba(255, 255, 255, 255);
    out_ui.text(bar_x1, by0 + 14.0f * s,
                loc_upper(ctx.loc, "MyProfile", "IDS_Level", "LEVEL") + " " + std::to_string(dlvl), lvst);
    out_ui.rect(bar_x0, by0 + 38.0f * s, bar_x1, by0 + 48.0f * s, ui::rgba(255, 255, 255, 38), 4.0f * s);
    out_ui.rect(bar_x0, by0 + 38.0f * s, bar_x0 + bar_w * lprog, by0 + 48.0f * s, ui::rgba(246, 134, 18, 255),
                4.0f * s);
  }

  draw_fh2_help_bar(out_ui, fw, fh,
                    {{"A", loc_upper(ctx.loc, "HelpButtons", "IDS_Continue", "CONTINUE")},
                     {"X", loc_upper(ctx.loc, "PauseMenu", "IDS_Restart", "RESTART")}});
  return drawn > 0;
}

bool draw_fh2_garage_scene(const MultiGameShell& shell, const Fh2RetailMenuContext& ctx, float fw, float fh,
                           ui::List& out_ui) {
  SceneScreen sc("Anth_Garage");
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  const SceneFrame f = SceneScreen::frame(fw, fh);
  const float s = f.s;
  sc.bindings().fit_text = false;

  sc.show(sc.node("BG_Fade"), 0.50f);
  sc.hide(sc.node("Multiplayer_Timer"));
  sc.hide(sc.node("PopupTimeGroup"));
  sc.hide(sc.node("EndOfRaceCountdown"));
  sc.hide(sc.node("ScreenTitle"));

  const bool is_starter = (shell.active_screen() == ShellScreen::kStarterCar);
  const bool buy_mode = shell.garage_buy_mode();
  const std::vector<size_t> vis = is_starter ? std::vector<size_t>{} : shell.visible_garage_indices();
  const int gm1 = child_path(sd, sc.node("Grid_Menu"), "Group/Grid_Menu_01");
  if (gm1 >= 0) {
    if (const int title_tape = child(sd, gm1, "TitleTape"); title_tape >= 0) {
      if (!is_starter) {
        // Hide the scene's yellow TitleTape (which otherwise collides with our AUTOSHOW / MY CARS / MAKE tabs).
        sc.hide(title_tape);
      } else if (const int tt = child(sd, title_tape, "Group"); tt >= 0) {
        const int tt_prev = child(sd, tt, "TitleTapeText_Previous");
        const int tt_main = child(sd, tt, "TitleTapeText");
        sc.hide(tt_prev);
        sc.text(tt_main, loc_upper(ctx.loc, "Garage", "IDS_ChooseFirstCar", "CHOOSE YOUR FIRST CAR"));
        if (tt_prev >= 0 && tt_main >= 0) {
          sc.at(tt_main).dx = sd.at(tt_prev)[0] - sd.at(tt_main)[0];
        }
      }
    }

    const int grp = child(sd, gm1, "Group");
    static constexpr const char* kIcons[5] = {"MenuIcon_Garage", "MenuIcon_Paint", "MenuIcon_ChangeCar",
                                              "MenuIcon_BarnFinds", "MenuIcon_BarnFinds"};
    const size_t total = is_starter ? shell.fh2_starter_options().size() : vis.size();
    const size_t cursor = (total == 0u) ? 0u : std::min(is_starter ? shell.starter_cursor() : shell.garage_cursor(), total - 1u);
    const size_t window_start = (total <= 5u) ? 0u : std::min(cursor > 2u ? cursor - 2u : 0u, total - 5u);

    std::array<std::array<float, 4>, 5> card_thumb_rects{};
    std::array<const ShellCarEntry*, 5> card_cars{};
    std::array<int, 5> card_btn_nodes{-1, -1, -1, -1, -1};
    for (size_t i = 0; i < 5u; ++i) {
      const int btn = child(sd, grp, "Button_" + std::to_string(i));
      if (btn < 0) continue;
      const size_t idx = window_start + i;
      if (idx >= total) {
        sc.hide(btn);
        continue;
      }
      card_btn_nodes[i] = btn;
      sc.show(btn, 1.0f);
      sc.hide(child(sd, btn, "Guides"));
      sc.hide(child(sd, btn, "MessageCount"));
      const bool sel = (idx == cursor);
      if (const int hl = child(sd, btn, "Orange_HL"); hl >= 0) {
        if (sel) {
          sc.show(hl, 1.0f);
          sc.at(hl).tint = ui::rgba(255, 136, 14, 255);
        } else {
          sc.hide(hl);
        }
      }
      if (const int wb = child(sd, btn, "White_BG"); wb >= 0) {
        sc.at(wb).tint = sel ? ui::rgba(255, 255, 255, 255) : ui::rgba(238, 240, 244, 232);
      }
      const int icon_n = child(sd, btn, kIcons[i]);
      if (icon_n >= 0) {
        card_thumb_rects[i] = sd.rect(icon_n);
      }

      std::string title_s, desc_s;
      if (is_starter) {
        const auto& opt = shell.fh2_starter_options()[idx];
        title_s = opt.display_name;
        desc_s = opt.class_letter + " " + std::to_string(opt.pi) + "  -  " +
                 loc_upper(ctx.loc, "Main", "IDS_Free", "FREE");
        if (icon_n >= 0) sc.show(icon_n, 0.90f);
      } else if (const ShellCarEntry* car = shell.catalog_car(vis[idx])) {
        card_cars[i] = car;
        title_s = car->display_name;
        desc_s = car->class_letter + " " + std::to_string(car->current_pi) + "  -  " +
                 (car->owned ? loc_upper(ctx.loc, "Garage", "IDS_Owned", "OWNED")
                             : (format_credits(int64_t(car->price_cr)) + " CR"));
        if (icon_n >= 0) {
          if (car->has_thumb) sc.hide(icon_n);
          else sc.show(icon_n, 0.85f);
        }
      }
      const int bt = child(sd, btn, "Button_Text");
      const int dt = child(sd, btn, "Desc_Text");
      sc.show(bt, 1.0f);
      sc.show(dt, 1.0f);
      sc.text(bt, bt >= 0 ? sc.wrap(bt, title_s, 152.0f) : title_s);
      sc.text(dt, clamp_text_width(sd, dt, desc_s, 154.0f));
      if (bt >= 0) sc.at(bt).tint = ui::rgba(20, 22, 28, 255);
      if (dt >= 0) sc.at(dt).tint = ui::rgba(74, 80, 94, 255);
    }

    bind_anthem_player_bar(sc, sc.node("PlayerBar"), ctx);
    prepare_inline_button_bar(sc, sc.node("ButtonBar"));
    const int drawn = sc.draw(out_ui, f);

    // Emit HitZones on visible cards from real Anark Button_i bounds + composite disc thumbnails.
    for (size_t i = 0; i < 5u; ++i) {
      if (card_btn_nodes[i] >= 0) {
        (void)emit_node_hit(out_ui, sd, f, card_btn_nodes[i], ui::kHitRow, int(window_start + i));
      }
      if (!card_cars[i] || !card_cars[i]->has_thumb) continue;
      const auto& r = card_thumb_rects[i];
      if (r[2] <= r[0] || r[3] <= r[1]) continue;
      out_ui.image(f.x(r[0] - 10.0f), f.y(r[1] + 10.0f), f.x(r[2] + 10.0f), f.y(r[3] - 12.0f), card_cars[i]->thumb_uv,
                   ui::rgba(255, 255, 255, 255));
    }

    // Active tab pills (AUTOSHOW vs MY CARS) + make filter pill + status_banner().
    if (!is_starter) {
      ui::TextStyle pst{};
      pst.font = ui::Font::kE;
      pst.size = 12.5f * s;
      pst.align = ui::Align::kCenter;

      float tx = f.x(76.0f);
      const float ty = f.y(132.0f);
      const float th = 30.0f * s;
      const std::array<std::string, 2> gtabs = {
          loc_upper(ctx.loc, "Garage", "IDS_Autoshow", "AUTOSHOW"),
          loc_upper(ctx.loc, "AN_PauseMenu", "IDS_MyCars", "MY CARS"),
      };
      for (int ti = 0; ti < 2; ++ti) {
        const bool active = (shell.garage_tab() == ti);
        const float tw = std::max(108.0f * s, ui::List::measure(gtabs[size_t(ti)], pst) + 26.0f * s);
        out_ui.rect(tx, ty, tx + tw, ty + th, active ? ui::rgba(246, 134, 18, 250) : ui::rgba(16, 20, 30, 220),
                    4.0f * s);
        out_ui.frame(tx, ty, tx + tw, ty + th, active ? ui::rgba(255, 240, 200, 235) : ui::rgba(255, 255, 255, 52),
                     1.1f * s, 4.0f * s);
        pst.color = active ? ui::rgba(255, 255, 255, 255) : ui::rgba(204, 214, 228, 235);
        out_ui.text(tx + 0.5f * tw, ty + 7.5f * s, gtabs[size_t(ti)], pst);
        out_ui.add_hit(tx, ty, tx + tw, ty + th, ui::kHitTab, ti);
        tx += tw + 8.0f * s;
      }

      // Active make filter pill (kFh2HitFilter).
      const std::string filt_lbl =
          loc_upper(ctx.loc, "Garage", "IDS_Make", "MAKE") + ": " + upper_ascii(shell.garage_make_filter());
      const float fw_pill = std::max(132.0f * s, ui::List::measure(filt_lbl, pst) + 28.0f * s);
      out_ui.rect(tx + 8.0f * s, ty, tx + 8.0f * s + fw_pill, ty + th, ui::rgba(16, 22, 34, 228), 4.0f * s);
      out_ui.frame(tx + 8.0f * s, ty, tx + 8.0f * s + fw_pill, ty + th, ui::rgba(255, 206, 68, 190), 1.1f * s,
                   4.0f * s);
      pst.color = ui::rgba(255, 222, 118, 255);
      out_ui.text(tx + 8.0f * s + 0.5f * fw_pill, ty + 7.5f * s, filt_lbl, pst);
      out_ui.add_hit(tx + 8.0f * s, ty, tx + 8.0f * s + fw_pill, ty + th, kFh2HitFilter, 0);

      // Status banner toast when non-empty.
      if (const std::string banner = shell.status_banner(); !banner.empty()) {
        ui::TextStyle bst{};
        bst.font = ui::Font::kD;
        bst.size = 12.5f * s;
        bst.align = ui::Align::kRight;
        bst.color = ui::rgba(255, 230, 128, 255);
        const float bw = ui::List::measure(banner, bst) + 24.0f * s;
        const float bx1 = f.x(1204.0f);
        out_ui.rect(bx1 - bw, ty, bx1, ty + th, ui::rgba(14, 18, 28, 225), 4.0f * s);
        out_ui.frame(bx1 - bw, ty, bx1, ty + th, ui::rgba(246, 134, 18, 175), 1.0f * s, 4.0f * s);
        out_ui.text(bx1 - 12.0f * s, ty + 7.5f * s, banner, bst);
      }

      if (total == 0u) {
        const std::string empty_s = loc_upper(ctx.loc, "Garage", "IDS_NoCarsMatch", "NO CARS MATCH FILTER");
        ui::TextStyle est{};
        est.font = ui::Font::kE;
        est.size = 18.0f * s;
        est.align = ui::Align::kCenter;
        est.color = ui::rgba(235, 240, 248, 245);
        out_ui.rect(f.x(380.0f), f.y(330.0f), f.x(900.0f), f.y(400.0f), ui::rgba(14, 18, 28, 225), 6.0f * s);
        out_ui.text(f.x(640.0f), f.y(356.0f), empty_s, est);
      }
    }

    std::vector<std::pair<std::string, std::string>> prompts;
    if (is_starter) {
      prompts = {{"A", loc_upper(ctx.loc, "Garage", "IDS_ChooseCar", "CHOOSE CAR")}};
    } else {
      prompts = {
          {"A", buy_mode ? loc_upper(ctx.loc, "Garage", "IDS_BuyDrive", "BUY / DRIVE")
                         : loc_upper(ctx.loc, "Garage", "IDS_Drive", "DRIVE")},
          {"Y", loc_upper(ctx.loc, "Garage", "IDS_FilterMake", "FILTER MAKE")},
          {"B", loc_upper(ctx.loc, "HelpButtons", "IDS_Back", "BACK")},
      };
    }
    draw_fh2_help_bar(out_ui, fw, fh, prompts);
    return drawn > 0;
  }
  return false;
}

bool draw_fh2_skill_tree_scene(const MultiGameShell& shell, const Fh2RetailMenuContext& ctx, float fw, float fh,
                               ui::List& out_ui) {
  SceneScreen sc("Anth_Skill_Tree");
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  const SceneFrame f = SceneScreen::frame(fw, fh);
  const float s = f.s;
  sc.bindings().fit_text = false;

  if (const int tt = child_path(sd, sc.node("TitleTape"), "Group"); tt >= 0) {
    const int tt_prev = child(sd, tt, "TitleTapeText_Previous");
    const int tt_main = child(sd, tt, "TitleTapeText");
    sc.hide(tt_prev);
    sc.text(tt_main, loc_upper(ctx.loc, "Perks", "IDS_Perks", "PERKS"));
    if (tt_prev >= 0 && tt_main >= 0) {
      sc.at(tt_main).dx = sd.at(tt_prev)[0] - sd.at(tt_main)[0];
    }
  }

  const auto& perks = shell.fh2_perks();
  auto perk_at = [&](size_t i) -> ShellFh2PerkEntry {
    if (i < perks.size()) return perks[i];
    ShellFh2PerkEntry fb{};
    fb.id = int(i);
    fb.row = int(i / 5u);
    fb.col = int(i % 5u);
    fb.cost_sp = 1;
    fb.title = loc_upper(ctx.loc, "Perks", "IDS_SkillPerk", "SKILL PERK") + " #" + std::to_string(i + 1u);
    fb.desc = loc_table(ctx.loc, "Perks", "IDS_PerkDescFallback", "Unlock this Horizon Festival perk.");
    return fb;
  };

  const size_t sel = std::min<size_t>(24u, shell.perk_cursor());
  const auto& sctx = shell.context();
  const uint32_t mask = sctx.fh2_perks_mask;
  auto is_unlocked = [&](size_t i) -> bool { return i < 25u && ((mask & (1u << uint32_t(i))) != 0u); };
  auto is_adjacent = [&](size_t i) -> bool {
    if (i >= 25u || is_unlocked(i)) return false;
    const size_t r = i / 5u, c = i % 5u;
    return (r > 0u && is_unlocked((r - 1u) * 5u + c)) || (r + 1u < 5u && is_unlocked((r + 1u) * 5u + c)) ||
           (c > 0u && is_unlocked(r * 5u + (c - 1u))) || (c + 1u < 5u && is_unlocked(r * 5u + (c + 1u)));
  };

  std::array<int, 25> item_nodes{};
  item_nodes.fill(-1);
  const int tree = sc.node("SkillTree");
  if (tree >= 0) {
    sc.show(tree, 1.0f);
    const int items = child(sd, tree, "Group");
    for (size_t i = 0; i < 25u; ++i) {
      const int item = child(sd, items, "SkillTree_Item_" + std::to_string(i + 1));
      if (item < 0) continue;
      item_nodes[i] = item;
      sc.show(item, 1.0f);
      const bool unlocked = is_unlocked(i);
      const bool adj = is_adjacent(i);
      const bool focused = (i == sel);
      const int spin = child_path(sd, item, "Button/Group/SpinGroup");
      // 3 distinct tile states: unlocked (gold), adjacent-unlockable (bright white), locked-distant (dark).
      sc.show(child(sd, spin, "Icon"), unlocked ? 1.0f : (adj ? 0.92f : (focused ? 0.65f : 0.32f)));
      if (unlocked) {
        sc.show(child(sd, spin, "Background_Yellow"), 1.0f);
        sc.hide(child(sd, spin, "Background_White"));
        sc.hide(child(sd, spin, "Background_Locked"));
      } else if (adj) {
        sc.hide(child(sd, spin, "Background_Yellow"));
        sc.show(child(sd, spin, "Background_White"), focused ? 1.0f : 0.88f);
        sc.hide(child(sd, spin, "Background_Locked"));
      } else {
        sc.hide(child(sd, spin, "Background_Yellow"));
        sc.hide(child(sd, spin, "Background_White"));
        sc.show(child(sd, spin, "Background_Locked"), focused ? 0.95f : 0.78f);
      }
      if (focused) {
        sc.show(child_path(sd, item, "Button/Group/Background_Flash"), 0.72f);
        sc.show(child(sd, item, "Outline"), 1.0f);
      } else {
        sc.hide(child_path(sd, item, "Button/Group/Background_Flash"));
        sc.hide(child(sd, item, "Outline"));
      }
    }
    sc.hide(child(sd, tree, "DescBacker"));
  }

  const ShellFh2PerkEntry cur_perk = perk_at(sel);
  if (const int desc = sc.node("Description"); desc >= 0) {
    sc.show(desc, 1.0f);
    const int dg = child(sd, desc, "Group");
    const bool unlocked = is_unlocked(sel);
    const bool adj = is_adjacent(sel);
    sc.text(child(sd, dg, "TEXT_TITLE"), upper_ascii(cur_perk.title));
    // Hide TEXT_HEADER_DESCRIPTION (sits only 13px above TEXT_DESCRIPTION and collides with wrapped body text).
    sc.hide(child(sd, dg, "TEXT_HEADER_DESCRIPTION"));
    const std::string clean_desc = format_fh2_perk_desc(cur_perk.title, cur_perk.desc);
    const int dnode = child(sd, dg, "TEXT_DESCRIPTION");
    sc.text(dnode, dnode >= 0 ? sc.wrap(dnode, clean_desc, 255.0f) : clean_desc);
    if (unlocked) {
      const int tp = child(sd, dg, "TEXT_PURCHASED");
      sc.text(tp, loc_upper(ctx.loc, "Perks", "IDS_Unlocked", "UNLOCKED"));
      if (tp >= 0) sc.at(tp).dx = 36.0f;
      sc.hide(child(sd, dg, "TEXT_LOCKED"));
      sc.hide(child(sd, dg, "Locked_Icon"));
    } else {
      const int tl = child(sd, dg, "TEXT_LOCKED");
      const int cost = std::max(1, cur_perk.cost_sp);
      const std::string cost_s =
          std::to_string(cost) + " " +
          (cost == 1 ? loc_upper(ctx.loc, "Perks", "IDS_SkillPoint", "SKILL POINT")
                     : loc_upper(ctx.loc, "Perks", "IDS_SkillPoints", "SKILL POINTS")) +
          (adj ? "" : (" (" + loc_upper(ctx.loc, "Perks", "IDS_Locked", "LOCKED") + ")"));
      sc.text(tl, cost_s);
      if (tl >= 0) sc.at(tl).dx = 36.0f;
      sc.hide(child(sd, dg, "TEXT_PURCHASED"));
      sc.hide(child(sd, dg, "Locked_Icon"));
    }
    if (const int tb = child(sd, dg, "TitleBacker"); tb >= 0) {
      sc.show(tb, 0.94f);
      sc.at(tb).tint = ui::rgba(246, 134, 18, 255);
      sc.at(tb).dy = -245.0f;
    }
    if (const int db = child(sd, dg, "DescBacker"); db >= 0) {
      sc.show(db, 0.85f);
      sc.at(db).tint = ui::rgba(16, 20, 28, 255);
      sc.at(db).dy = -100.0f;
    }
  }

  const int sp_avail = std::max(0, sctx.fh2_skill_points);
  const int ws_pending = std::max(ctx.pending_wheelspins, sctx.fh2_pending_wheelspins);
  const std::string last_ws =
      !ctx.last_wheelspin_label.empty() ? ctx.last_wheelspin_label : sctx.fh2_last_wheelspin_label;

  if (const int prog = sc.node("Progress"); prog >= 0) {
    sc.show(prog, 1.0f);
    const int pg = child(sd, prog, "Group2");
    sc.text(child(sd, pg, "TEXT_TITLE"),
            loc_upper(ctx.loc, "Perks", "IDS_SkillPointsAvailable", "SKILL POINTS AVAILABLE") + ": " +
                std::to_string(sp_avail));
    if (const int tb = child(sd, pg, "TitleBacker"); tb >= 0) {
      sc.show(tb, 0.90f);
      sc.at(tb).tint = ui::rgba(24, 30, 42, 255);
      sc.at(tb).dy = 72.0f;
    }
    if (const int db = child(sd, pg, "DescBacker"); db >= 0) {
      sc.show(db, 0.82f);
      sc.at(db).tint = ui::rgba(14, 18, 26, 255);
      sc.at(db).dy = 128.0f;
    }
    sc.hide(child(sd, pg, "LineSeperator"));
  }

  out_ui.rect(0.0f, 0.0f, fw, fh, ui::rgba(8, 12, 20, 130));
  bind_anthem_player_bar(sc, sc.node("PlayerBar"), ctx);
  prepare_inline_button_bar(sc, sc.node("ButtonBar"));
  const int drawn = sc.draw(out_ui, f);

  // Emit HitZones on all 25 perk nodes from real Anark bounds!
  for (size_t i = 0; i < 25u; ++i) {
    if (item_nodes[i] >= 0) {
      (void)emit_node_hit(out_ui, sd, f, item_nodes[i], ui::kHitRow, int(i));
    }
  }

  // Pending Wheelspins + interactive Y: WHEELSPIN pill (kFh2HitWheelspin) + last prize readout.
  {
    const float wx0 = f.x(878.0f);
    const float wx1 = f.x(1204.0f);
    const float wy0 = f.y(536.0f);
    const float wy1 = f.y(612.0f);
    const uint32_t bg = (ws_pending > 0) ? ui::rgba(246, 134, 18, 240) : ui::rgba(22, 28, 40, 224);
    out_ui.rect(wx0, wy0, wx1, wy1, bg, 5.0f * s);
    out_ui.frame(wx0, wy0, wx1, wy1, (ws_pending > 0) ? ui::rgba(255, 232, 132, 245) : ui::rgba(255, 255, 255, 58),
                 1.4f * s, 5.0f * s);
    out_ui.add_hit(wx0, wy0, wx1, wy1, kFh2HitWheelspin, 0);

    ui::TextStyle wt{};
    wt.font = ui::Font::kE;
    wt.size = 13.5f * s;
    wt.color = ui::rgba(255, 255, 255, 255);
    out_ui.text(wx0 + 14.0f * s, wy0 + 11.0f * s,
                loc_upper(ctx.loc, "Wheelspin", "IDS_PendingWheelspins", "PENDING WHEELSPINS") + ": " +
                    std::to_string(std::max(0, ws_pending)),
                wt);

    ui::TextStyle wd{};
    wd.font = ui::Font::kB;
    wd.size = 11.5f * s;
    wd.color = ui::rgba(255, 244, 210, 245);
    const std::string sub = !last_ws.empty()
                                ? last_ws
                                : loc_upper(ctx.loc, "Wheelspin", "IDS_PressYWheelspin", "Y: WHEELSPIN");
    out_ui.text(wx0 + 14.0f * s, wy0 + 36.0f * s, sub, wd);
  }

  draw_fh2_help_bar(out_ui, fw, fh,
                    {{"A", loc_upper(ctx.loc, "Perks", "IDS_UnlockPerk", "UNLOCK PERK")},
                     {"Y", loc_upper(ctx.loc, "Wheelspin", "IDS_Wheelspin", "WHEELSPIN")},
                     {"B", loc_upper(ctx.loc, "HelpButtons", "IDS_Back", "BACK")}});
  return drawn > 0;
}

bool draw_fh2_event_hub_scene(const MultiGameShell& shell, const Fh2RetailMenuContext& ctx, float fw, float fh,
                              ui::List& out_ui) {
  const auto& rows = shell.fh2_career_events();
  const size_t n = rows.size();
  const size_t sel = (n == 0u) ? 0u : std::min(shell.event_cursor(), n - 1u);

  // Select mode-specific retail scene variant when available, falling back cleanly to Anth_EventHub.
  std::string scene_name = "Anth_EventHub";
  if (n > 0u) {
    const std::string m = lower_ascii(rows[sel].mode);
    if (m == "bucketlist" && carview::ui_scene("Anth_EventHub_BucketList") != nullptr) {
      scene_name = "Anth_EventHub_BucketList";
    } else if (m == "showcase" && carview::ui_scene("Anth_EventHub_Showcase") != nullptr) {
      scene_name = "Anth_EventHub_Showcase";
    } else if (m == "roadtrip" && carview::ui_scene("Anth_DestinationHub") != nullptr) {
      scene_name = "Anth_DestinationHub";
    }
  }
  SceneScreen sc(scene_name);
  if (!sc.ok() && scene_name != "Anth_EventHub") {
    sc = SceneScreen("Anth_EventHub");
  }
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  const SceneFrame f = SceneScreen::frame(fw, fh);
  sc.bindings().fit_text = false;

  sc.show(sc.node("BG_Fade"), 0.50f);
  sc.hide(sc.node("Multiplayer_Timer"));
  sc.hide(sc.node("PopupTimeGroup"));
  sc.hide(sc.node("EndOfRaceCountdown"));
  sc.hide(sc.node("ScreenTitle"));

  std::array<int, 3> btn_nodes{-1, -1, -1};
  std::array<int, 3> btn_row_idx{-1, -1, -1};
  const int gm1 = child_path(sd, sc.node("Grid_Menu"), "Group/Grid_Menu_01");
  if (gm1 >= 0) {
    if (const int tt = child_path(sd, gm1, "TitleTape/Group"); tt >= 0) {
      sc.text(child(sd, tt, "TitleTapeText_Previous"), upper_ascii(ctx.hub_name));
      const int tt_cur = child(sd, tt, "TitleTapeText");
      const std::string ev_lbl = loc_upper(ctx.loc, "Events", "IDS_HorizonEvents", "HORIZON EVENTS");
      sc.text(tt_cur, ev_lbl);
      if (tt_cur >= 0) {
        const float w = sd.measure(tt_cur, ev_lbl);
        if (w > 186.0f) sc.at(tt_cur).scale *= std::clamp(186.0f / w, 0.72f, 0.94f);
      }
    }

    // Scrolling 3-tile window around shell.event_cursor() across shell.fh2_career_events().
    const size_t window_start = (n <= 3u) ? 0u : std::min(sel > 0u ? sel - 1u : 0u, n - 3u);
    const int grp = child(sd, gm1, "Group");

    for (size_t slot = 0; slot < 3u; ++slot) {
      const int btn = child(sd, grp, "Button_" + std::to_string(slot));
      if (btn < 0) continue;
      const size_t ridx = window_start + slot;
      const bool has_row = (ridx < n);
      if (n > 0u && !has_row) {
        sc.hide(btn);
        continue;
      }
      btn_nodes[slot] = btn;
      btn_row_idx[slot] = has_row ? int(ridx) : int(slot);
      sc.show(btn, 1.0f);
      sc.hide(child(sd, btn, "Guides"));
      sc.hide(child(sd, btn, "MessageCount"));
      sc.hide(child(sd, btn, "STATUS_LABEL_RIGHT"));

      const bool is_sel = has_row ? (ridx == sel) : (slot == 0u);
      if (const int hl = child(sd, btn, "Orange_HL"); hl >= 0) {
        if (is_sel) {
          sc.show(hl, 1.0f);
          sc.at(hl).tint = ui::rgba(255, 136, 14, 255);
        } else {
          sc.hide(hl);
        }
      }

      const std::string cat_s = has_row
                                    ? upper_ascii(rows[ridx].category.empty() ? rows[ridx].mode : rows[ridx].category)
                                    : loc_upper(ctx.loc, "Events", "IDS_Championship", "CHAMPIONSHIP");
      const std::string title_s = has_row ? upper_ascii(rows[ridx].title)
                                          : (upper_ascii(ctx.hub_name) + " " +
                                             loc_upper(ctx.loc, "Events", "IDS_Championship", "CHAMPIONSHIP"));
      const std::string sub_s = has_row ? upper_ascii(rows[ridx].subtitle)
                                        : loc_upper(ctx.loc, "Events", "IDS_SeriesDesc", "4-EVENT HORIZON SERIES");
      const std::string rew_s =
          has_row && !rows[ridx].reward_text.empty()
              ? upper_ascii(rows[ridx].reward_text)
              : loc_upper(ctx.loc, "Events", "IDS_SouthernEurope", "SOUTHERN EUROPE");

      if (const int timg = child(sd, btn, "TicketImage"); timg >= 0) {
        sc.at(timg).texture = "LOADING/BGLOADINGIMAGES/IMAGE" + std::to_string(((ridx % 6u) + 1u));
      }
      const int bt_node = child(sd, btn, "Button_Text");
      sc.text(bt_node, cat_s);
      if (bt_node >= 0 && slot > 0u) {
        const float bw = sd.measure(bt_node, cat_s);
        if (bw > 144.0f) sc.at(bt_node).scale *= std::clamp(144.0f / bw, 0.68f, 0.92f);
      }
      if (const int rd = child(sd, btn, "RaceDetails"); rd >= 0) {
        sc.text(child(sd, rd, "Race_Title_01_Text"), title_s);
        sc.text(child(sd, rd, "Race_Title_02_Text"), sub_s);
        sc.text(child(sd, rd, "Race_Details_Text"), rew_s);
      }
      if (const int rc = child(sd, btn, "Races_Completed"); rc >= 0) {
        sc.text(child(sd, rc, "Races_Title_Text"), loc_upper(ctx.loc, "Events", "IDS_Completed", "COMPLETED"));
        sc.text(child(sd, rc, "Races_Completed_Number_Text"), std::to_string(ctx.championships_won));
        sc.text(child(sd, rc, "Race_Slash_Text"), "/");
        sc.text(child(sd, rc, "Races_Max_Number_Text"), std::to_string(std::max(1, ctx.championships_total)));
      }
      if (const int d1 = child(sd, btn, "Desc_Text"); d1 >= 0) {
        sc.text(d1, clamp_text_width(sd, d1, title_s, 152.0f));
      }
      if (const int clg = child(sd, btn, "CLASS_LG"); clg >= 0) {
        sc.show(clg, 1.0f);
        const int pi_node = child_path(sd, clg, "Group/TEXT_PI");
        sc.text(pi_node, std::to_string(ctx.car_pi));
        if (pi_node >= 0) {
          sc.at(pi_node).dy += 34.0f;
          sc.at(pi_node).tint = ui::rgba(24, 26, 32, 255);
        }
        if (const int cls_m = child_path(sd, clg, "Group/CLASS"); cls_m >= 0) {
          sc.at(cls_m).texture = class_lg_texture(ctx.car_class);
        }
      }
      sc.hide(child(sd, btn, "Division_Text"));
      if (const int bstates = child(sd, btn, "ButtonStates"); bstates >= 0) {
        sc.hide(child(sd, bstates, "STATUS_LABEL"));
        const int bd = child(sd, bstates, "Desc_Text");
        sc.text(bd, clamp_text_width(sd, bd, title_s, 152.0f));
      }
    }
  }

  bind_anthem_player_bar(sc, sc.node("PlayerBar"), ctx);
  prepare_inline_button_bar(sc, sc.node("ButtonBar"));
  const int drawn = sc.draw(out_ui, f);

  for (size_t slot = 0; slot < 3u; ++slot) {
    if (btn_nodes[slot] >= 0 && btn_row_idx[slot] >= 0) {
      (void)emit_node_hit(out_ui, sd, f, btn_nodes[slot], ui::kHitRow, btn_row_idx[slot]);
    }
  }

  draw_fh2_help_bar(out_ui, fw, fh,
                    {{"A", loc_upper(ctx.loc, "Events", "IDS_StartEvent", "START EVENT")},
                     {"B", loc_upper(ctx.loc, "HelpButtons", "IDS_Back", "BACK")}});
  return drawn > 0;
}

// --- Newly Wired Retail Anark Scenes: Upgrades/Tuning, Paint/Livery, Wheelspin ---

bool draw_fh2_upgrade_tuning_scene(const MultiGameShell& shell, const Fh2RetailMenuContext& ctx, float fw, float fh,
                                   ui::List& out_ui) {
  const SceneFrame f = SceneScreen::frame(fw, fh);
  const float s = f.s;
  const int tab = std::clamp(shell.upgrade_tab(), 0, 1);

  // Load 527_C_UPG_UPGRADES (fallback C_UPG_WORKSHOP) for real retail title tape + chrome.
  bool drew_scene = false;
  {
    SceneScreen sc("527_C_UPG_UPGRADES");
    if (!sc.ok()) sc = SceneScreen("C_UPG_WORKSHOP");
    if (sc.ok()) {
      const SceneDraw& sd = sc.scene();
      sc.bindings().fit_text = false;
      const int blade = sc.node("Group_BLADE");
      const int title_tape = (blade >= 0) ? child(sd, blade, "TitleTape") : sc.node("TitleTape");
      if (const fh1::UiScene* raw = sd.scene(); raw && title_tape >= 0) {
        for (int i = 0; i < int(raw->nodes.size()); ++i) {
          const int par = raw->nodes[size_t(i)].parent;
          if (par < 0 && i != blade && i != title_tape) sc.hide(i);
          if (blade >= 0 && par == blade && i != title_tape) sc.hide(i);
        }
        const int tt = child_path(sd, title_tape, "Group/TitleTapeText");
        sc.text(tt, tab == 0 ? loc_upper(ctx.loc, "ScreenTitles", "IDS_Upgrades", "UPGRADES")
                             : loc_upper(ctx.loc, "Upgrades", "IDS_Tuning", "TUNING"));
      }
      bind_anthem_player_bar(sc, sc.node("PlayerBar"), ctx);
      prepare_inline_button_bar(sc, sc.node("ButtonBar"));
      drew_scene = sc.draw(out_ui, f) > 0;
    }
  }
  if (!drew_scene) {
    out_ui.fullscreen_backdrop(0.0f, 0.0f, fw, fh, ui::rgba(10, 14, 22, 165));
  }

  // UPGRADES / TUNING tab pills.
  const float lx0 = f.x(76.0f);
  const float ly0 = f.y(136.0f);
  const float lw = 560.0f * s;
  {
    ui::TextStyle tst{};
    tst.font = ui::Font::kE;
    tst.size = 13.0f * s;
    tst.align = ui::Align::kCenter;
    const std::array<std::string, 2> utabs = {
        loc_upper(ctx.loc, "ScreenTitles", "IDS_Upgrades", "UPGRADES"),
        loc_upper(ctx.loc, "Upgrades", "IDS_Tuning", "TUNING"),
    };
    float tx = lx0;
    for (int ti = 0; ti < 2; ++ti) {
      const bool active = (tab == ti);
      const float tw = 148.0f * s;
      const float th = 30.0f * s;
      out_ui.rect(tx, ly0, tx + tw, ly0 + th, active ? ui::rgba(246, 134, 18, 250) : ui::rgba(16, 20, 30, 224),
                  4.0f * s);
      out_ui.frame(tx, ly0, tx + tw, ly0 + th, active ? ui::rgba(255, 240, 200, 240) : ui::rgba(255, 255, 255, 48),
                   1.1f * s, 4.0f * s);
      tst.color = active ? ui::rgba(255, 255, 255, 255) : ui::rgba(204, 214, 228, 230);
      out_ui.text(tx + 0.5f * tw, ly0 + 8.0f * s, utabs[size_t(ti)], tst);
      out_ui.add_hit(tx, ly0, tx + tw, ly0 + th, ui::kHitTab, ti);
      tx += tw + 8.0f * s;
    }
  }

  // Left card: 8 Upgrade Categories OR 7 Tuning Sliders.
  const float list_y0 = ly0 + 40.0f * s;
  const float list_h = 434.0f * s;
  out_ui.shadow(lx0, list_y0, lx0 + lw, list_y0 + list_h, ui::rgba(0, 0, 0, 155), 6.0f * s, 12.0f * s);
  out_ui.rect(lx0, list_y0, lx0 + lw, list_y0 + list_h, ui::rgba(14, 18, 28, 232), 6.0f * s);
  out_ui.rect(lx0, list_y0, lx0 + lw, list_y0 + 3.0f * s, ui::rgba(246, 134, 18, 255));
  out_ui.frame(lx0, list_y0, lx0 + lw, list_y0 + list_h, ui::rgba(255, 255, 255, 52), 1.0f * s, 6.0f * s);

  if (tab == 0) {
    struct UpgMeta {
      const char* id;
      const char* fb;
      int64_t base_cost;
      std::array<int, 3> pi_deltas;
    };
    static constexpr std::array<UpgMeta, 8> kCats = {{
        {"IDS_Upg_Engine", "ENGINE", 4500, {14, 26, 40}},
        {"IDS_Upg_Exhaust", "EXHAUST", 2200, {6, 12, 18}},
        {"IDS_Upg_Turbo", "TURBO", 6000, {18, 34, 52}},
        {"IDS_Upg_Brakes", "BRAKES", 2800, {5, 10, 16}},
        {"IDS_Upg_Suspension", "SUSPENSION", 3200, {8, 16, 24}},
        {"IDS_Upg_Tyres", "TYRES", 4000, {12, 25, 40}},
        {"IDS_Upg_Weight", "WEIGHT", 3500, {10, 21, 34}},
        {"IDS_Upg_Aero", "AERO", 3000, {7, 14, 22}},
    }};
    static constexpr std::array<const char*, 4> kTiers = {"STOCK", "STREET", "SPORT", "RACE"};
    const size_t sel = std::min<size_t>(7u, shell.upgrade_cursor());
    const float row_h = 46.0f * s;
    const float row_step = 51.0f * s;
    for (size_t i = 0; i < 8u; ++i) {
      const float ry = list_y0 + 14.0f * s + float(i) * row_step;
      const bool focused = (i == sel);
      const int tier = std::clamp(shell.upgrade_tier(i), 0, 3);
      out_ui.rect(lx0 + 14.0f * s, ry, lx0 + lw - 14.0f * s, ry + row_h,
                  focused ? ui::rgba(246, 134, 18, 242) : ui::rgba(24, 30, 44, 218), 4.0f * s);
      out_ui.add_hit(lx0 + 14.0f * s, ry, lx0 + lw - 14.0f * s, ry + row_h, ui::kHitRow, int(i));

      ui::TextStyle nst{};
      nst.font = ui::Font::kE;
      nst.size = 14.0f * s;
      nst.color = ui::rgba(255, 255, 255, 255);
      out_ui.text(lx0 + 26.0f * s, ry + 15.0f * s, loc_upper(ctx.loc, "Upgrades", kCats[i].id, kCats[i].fb), nst);

      ui::TextStyle tst = nst;
      tst.font = ui::Font::kD;
      tst.size = 12.0f * s;
      tst.align = ui::Align::kCenter;
      tst.color = focused ? ui::rgba(255, 255, 255, 255) : ui::rgba(255, 208, 72, 248);
      out_ui.text(lx0 + 275.0f * s, ry + 16.0f * s, kTiers[size_t(tier)], tst);

      std::string right_s;
      if (tier >= 3) {
        right_s = loc_upper(ctx.loc, "Upgrades", "IDS_Maxed", "MAXED");
      } else {
        const int64_t cost = kCats[i].base_cost * int64_t(tier + 1);
        const int dpi = kCats[i].pi_deltas[size_t(tier)] - (tier > 0 ? kCats[i].pi_deltas[size_t(tier - 1)] : 0);
        right_s = "+" + std::to_string(dpi) + " PI  |  " + format_credits(cost) + " CR";
      }
      ui::TextStyle rst = nst;
      rst.font = ui::Font::kB;
      rst.size = 12.0f * s;
      rst.align = ui::Align::kRight;
      rst.color = focused ? ui::rgba(255, 255, 255, 255) : ui::rgba(210, 222, 236, 240);
      out_ui.text(lx0 + lw - 26.0f * s, ry + 16.0f * s, right_s, rst);
    }
  } else {
    const auto& t = shell.tuning();
    struct TuneRow {
      std::string name;
      double val;
      double lo;
      double hi;
      std::string fmt;
    };
    char b0[24], b1[24], b2[24], b3[24], b4[24], b5[24], b6[24];
    std::snprintf(b0, sizeof(b0), "%.1f PSI", t.tyre_psi_front);
    std::snprintf(b1, sizeof(b1), "%.1f PSI", t.tyre_psi_rear);
    std::snprintf(b2, sizeof(b2), "%.2f", t.final_drive);
    std::snprintf(b3, sizeof(b3), "%.0f N", t.downforce_front_n);
    std::snprintf(b4, sizeof(b4), "%.0f N", t.downforce_rear_n);
    std::snprintf(b5, sizeof(b5), "%.0f%%", t.brake_balance_front * 100.0);
    std::snprintf(b6, sizeof(b6), "%.0f%%", t.diff_accel_rear * 100.0);
    const std::array<TuneRow, 7> trows = {{
        {loc_upper(ctx.loc, "Tuning", "IDS_TyrePsiFront", "TYRE PSI FRONT"), t.tyre_psi_front, 15.0, 55.0, b0},
        {loc_upper(ctx.loc, "Tuning", "IDS_TyrePsiRear", "TYRE PSI REAR"), t.tyre_psi_rear, 15.0, 55.0, b1},
        {loc_upper(ctx.loc, "Tuning", "IDS_FinalDrive", "FINAL DRIVE"), t.final_drive, 2.20, 6.10, b2},
        {loc_upper(ctx.loc, "Tuning", "IDS_AeroFront", "AERO FRONT"), t.downforce_front_n, 100.0, 1800.0, b3},
        {loc_upper(ctx.loc, "Tuning", "IDS_AeroRear", "AERO REAR"), t.downforce_rear_n, 150.0, 2400.0, b4},
        {loc_upper(ctx.loc, "Tuning", "IDS_BrakeBalance", "BRAKE BALANCE"), t.brake_balance_front, 0.30, 0.75, b5},
        {loc_upper(ctx.loc, "Tuning", "IDS_DiffAccel", "DIFF ACCEL"), t.diff_accel_rear, 0.00, 1.00, b6},
    }};
    const size_t sel = std::min<size_t>(6u, shell.tuning_cursor());
    const float row_h = 52.0f * s;
    const float row_step = 58.0f * s;
    for (size_t i = 0; i < trows.size(); ++i) {
      const float ry = list_y0 + 14.0f * s + float(i) * row_step;
      const bool focused = (i == sel);
      out_ui.rect(lx0 + 14.0f * s, ry, lx0 + lw - 14.0f * s, ry + row_h,
                  focused ? ui::rgba(246, 134, 18, 232) : ui::rgba(24, 30, 44, 218), 4.0f * s);
      out_ui.add_hit(lx0 + 14.0f * s, ry, lx0 + lw - 14.0f * s, ry + row_h, ui::kHitRow, int(i));

      ui::TextStyle nst{};
      nst.font = ui::Font::kE;
      nst.size = 13.0f * s;
      nst.color = ui::rgba(255, 255, 255, 255);
      out_ui.text(lx0 + 26.0f * s, ry + 8.0f * s, trows[i].name, nst);

      ui::TextStyle vst = nst;
      vst.align = ui::Align::kRight;
      vst.color = focused ? ui::rgba(255, 255, 255, 255) : ui::rgba(255, 214, 72, 250);
      out_ui.text(lx0 + lw - 48.0f * s, ry + 8.0f * s, trows[i].fmt, vst);

      const float sx0 = lx0 + 26.0f * s;
      const float sx1 = lx0 + lw - 48.0f * s;
      const float sy0 = ry + 32.0f * s;
      const float frac = float(std::clamp((trows[i].val - trows[i].lo) / std::max(1e-4, trows[i].hi - trows[i].lo), 0.0, 1.0));
      out_ui.rect(sx0, sy0, sx1, sy0 + 7.0f * s, ui::rgba(10, 14, 22, 210), 3.5f * s);
      out_ui.rect(sx0, sy0, sx0 + (sx1 - sx0) * frac, sy0 + 7.0f * s,
                  focused ? ui::rgba(255, 255, 255, 245) : ui::rgba(246, 134, 18, 245), 3.5f * s);

      const float alx = lx0 + lw - 38.0f * s;
      const float arx = lx0 + lw - 22.0f * s;
      out_ui.add_hit(sx0, sy0 - 6.0f * s, 0.5f * (sx0 + sx1), ry + row_h, ui::kHitStepLeft, int(i));
      out_ui.add_hit(0.5f * (sx0 + sx1), sy0 - 6.0f * s, arx + 8.0f * s, ry + row_h, ui::kHitStepRight, int(i));
      ui4::opt_arrow(out_ui, alx, ry + 15.0f * s, 11.0f * s, -1, ui::rgba(255, 255, 255, 220));
      ui4::opt_arrow(out_ui, arx, ry + 15.0f * s, 11.0f * s, +1, ui::rgba(255, 255, 255, 220));
    }
  }

  // Right card: Live Car Stats & Class/PI Readout.
  {
    const float rx0 = f.x(848.0f);
    const float ry0 = list_y0;
    const float rw = 356.0f * s;
    const float rh = 310.0f * s;
    out_ui.shadow(rx0, ry0, rx0 + rw, ry0 + rh, ui::rgba(0, 0, 0, 155), 6.0f * s, 12.0f * s);
    out_ui.rect(rx0, ry0, rx0 + rw, ry0 + rh, ui::rgba(14, 18, 28, 232), 6.0f * s);
    out_ui.rect(rx0, ry0, rx0 + rw, ry0 + 3.0f * s, ui::rgba(246, 134, 18, 255));
    out_ui.frame(rx0, ry0, rx0 + rw, ry0 + rh, ui::rgba(255, 255, 255, 52), 1.0f * s, 6.0f * s);

    const ShellCarEntry* car = shell.active_car();
    const std::string cname = car ? car->display_name : ctx.car_name;
    const std::string ccls = car ? car->class_letter : ctx.car_class;
    const int cpi = car ? car->current_pi : ctx.car_pi;
    const std::array<float, 5> stats = car ? car->stats_0_10 : std::array<float, 5>{7.2f, 6.8f, 7.6f, 7.1f, 6.9f};

    ui::TextStyle hst{};
    hst.font = ui::Font::kE;
    hst.size = 15.0f * s;
    hst.color = ui::rgba(255, 255, 255, 255);
    out_ui.text(rx0 + 18.0f * s, ry0 + 16.0f * s, upper_ascii(cname), hst);

    ui::TextStyle pist = hst;
    pist.size = 13.5f * s;
    pist.color = ui::rgba(255, 208, 72, 255);
    out_ui.text(rx0 + 18.0f * s, ry0 + 40.0f * s, ccls + "  " + std::to_string(cpi), pist);

    const std::array<std::string, 5> slbls = {
        loc_upper(ctx.loc, "Stats", "IDS_Speed", "SPEED"),
        loc_upper(ctx.loc, "Stats", "IDS_Handling", "HANDLING"),
        loc_upper(ctx.loc, "Stats", "IDS_Acceleration", "ACCEL"),
        loc_upper(ctx.loc, "Stats", "IDS_Launch", "LAUNCH"),
        loc_upper(ctx.loc, "Stats", "IDS_Braking", "BRAKING"),
    };
    for (size_t i = 0; i < 5u; ++i) {
      const float sy = ry0 + 76.0f * s + float(i) * 42.0f * s;
      ui::TextStyle lst{};
      lst.font = ui::Font::kB;
      lst.size = 11.5f * s;
      lst.color = ui::rgba(196, 208, 224, 240);
      out_ui.text(rx0 + 18.0f * s, sy, slbls[i], lst);

      char vbuf[16];
      std::snprintf(vbuf, sizeof(vbuf), "%.1f", double(stats[i]));
      ui::TextStyle vst = lst;
      vst.font = ui::Font::kD;
      vst.align = ui::Align::kRight;
      vst.color = ui::rgba(255, 255, 255, 255);
      out_ui.text(rx0 + rw - 18.0f * s, sy, vbuf, vst);

      const float bx0 = rx0 + 18.0f * s;
      const float bx1 = rx0 + rw - 18.0f * s;
      const float by0 = sy + 18.0f * s;
      out_ui.rect(bx0, by0, bx1, by0 + 8.0f * s, ui::rgba(255, 255, 255, 34), 3.0f * s);
      out_ui.rect(bx0, by0, bx0 + (bx1 - bx0) * std::clamp(stats[i] / 10.0f, 0.0f, 1.0f), by0 + 8.0f * s,
                  ui::rgba(246, 134, 18, 250), 3.0f * s);
    }
  }

  draw_fh2_help_bar(out_ui, fw, fh,
                    {{"A", tab == 0 ? loc_upper(ctx.loc, "HelpButtons", "IDS_Install", "INSTALL")
                                    : loc_upper(ctx.loc, "Upgrades", "IDS_ApplySave", "SAVE TUNE")},
                     {"LB", loc_upper(ctx.loc, "Common", "IDS_PrevTab", "PREV TAB")},
                     {"RB", loc_upper(ctx.loc, "Common", "IDS_NextTab", "NEXT TAB")},
                     {"B", loc_upper(ctx.loc, "HelpButtons", "IDS_Back", "BACK")}});
  return true;
}

bool draw_fh2_paint_livery_scene(const MultiGameShell& shell, const Fh2RetailMenuContext& ctx, float fw, float fh,
                                 ui::List& out_ui) {
  const SceneFrame f = SceneScreen::frame(fw, fh);
  const float s = f.s;
  const int tab = std::clamp(shell.livery_tab(), 0, 2);

  bool drew_scene = false;
  {
    SceneScreen sc("PaintHub");
    if (!sc.ok()) sc = SceneScreen("707_PAINT_CAR");
    if (sc.ok()) {
      sc.bindings().fit_text = false;
      // Hide PaintHub's colliding menu icon cards, artist Guide magenta squares, and yellow TitleTape
      // so PlayerBar + ButtonBar + clean left editor panel frame the live 3D car cleanly.
      sc.hide(sc.node("Grid_Menu"));
      sc.hide(sc.node("TitleTape"));
      sc.hide(sc.node("Multiplayer_Timer"));
      sc.hide(sc.node("PopupTimeGroup"));
      sc.hide(sc.node("EndOfRaceCountdown"));
      sc.hide(sc.node("ScreenTitle"));
      sc.show(sc.node("BG_Fade"), 0.22f);
      bind_anthem_player_bar(sc, sc.node("PlayerBar"), ctx);
      prepare_inline_button_bar(sc, sc.node("ButtonBar"));
      drew_scene = sc.draw(out_ui, f) > 0;
    }
  }
  if (!drew_scene) {
    out_ui.fullscreen_backdrop(0.0f, 0.0f, fw, fh, ui::rgba(10, 14, 22, 145));
  }

  // Clean header + PAINT / VINYLS / LAYERS tabs (leaving the live 3D car unobstructed on the right).
  const float lx0 = f.x(76.0f);
  const float ly0 = f.y(136.0f);
  const float lw = 440.0f * s;
  {
    ui::TextStyle hst{};
    hst.font = ui::Font::kE;
    hst.size = 22.0f * s;
    hst.color = ui::rgba(255, 255, 255, 255);
    out_ui.text(lx0 + 2.0f * s, f.y(96.0f), loc_upper(ctx.loc, "Workshop", "IDS_Paint", "PAINT & LIVERY"), hst);
  }
  {
    ui::TextStyle tst{};
    tst.font = ui::Font::kE;
    tst.size = 12.5f * s;
    tst.align = ui::Align::kCenter;
    const std::array<std::string, 3> ptabs = {
        loc_upper(ctx.loc, "Paint", "IDS_Paint", "PAINT"),
        loc_upper(ctx.loc, "Paint", "IDS_Vinyls", "VINYLS"),
        loc_upper(ctx.loc, "Paint", "IDS_Layers", "LAYERS"),
    };
    const float tw = (lw - 12.0f * s) / 3.0f;
    for (int ti = 0; ti < 3; ++ti) {
      const float tx = lx0 + float(ti) * (tw + 6.0f * s);
      const bool active = (tab == ti);
      out_ui.rect(tx, ly0, tx + tw, ly0 + 30.0f * s, active ? ui::rgba(246, 134, 18, 250) : ui::rgba(16, 20, 30, 224),
                  4.0f * s);
      out_ui.frame(tx, ly0, tx + tw, ly0 + 30.0f * s,
                   active ? ui::rgba(255, 240, 200, 240) : ui::rgba(255, 255, 255, 48), 1.1f * s, 4.0f * s);
      tst.color = active ? ui::rgba(255, 255, 255, 255) : ui::rgba(204, 214, 228, 230);
      out_ui.text(tx + 0.5f * tw, ly0 + 8.5f * s, ptabs[size_t(ti)], tst);
      out_ui.add_hit(tx, ly0, tx + tw, ly0 + 30.0f * s, ui::kHitTab, ti);
    }
  }

  const float panel_y0 = ly0 + 38.0f * s;
  const float panel_h = 430.0f * s;
  out_ui.shadow(lx0, panel_y0, lx0 + lw, panel_y0 + panel_h, ui::rgba(0, 0, 0, 155), 6.0f * s, 12.0f * s);
  out_ui.rect(lx0, panel_y0, lx0 + lw, panel_y0 + panel_h, ui::rgba(14, 18, 28, 232), 6.0f * s);
  out_ui.rect(lx0, panel_y0, lx0 + lw, panel_y0 + 3.0f * s, ui::rgba(246, 134, 18, 255));
  out_ui.frame(lx0, panel_y0, lx0 + lw, panel_y0 + panel_h, ui::rgba(255, 255, 255, 52), 1.0f * s, 6.0f * s);

  static constexpr std::array<const char*, 5> kFinishes = {"MANUFACTURER", "METALLIC", "MATTE", "PEARL", "TWO-TONE"};
  static constexpr std::array<const char*, 10> kSwatches = {
      "ROSSO CORSA", "RACING BLUE", "PAPAYA ORANGE", "PEARL WHITE",  "RACING YELLOW",
      "RACING GREEN", "CARBON MATTE", "GULF BLUE",    "LIQUID SILVER", "MIDNIGHT VIOLET",
  };
  static constexpr std::array<uint32_t, 10> kSwatchCol = {
      ui::rgba(209, 28, 31, 255),  ui::rgba(20, 76, 199, 255),  ui::rgba(245, 112, 15, 255),
      ui::rgba(240, 242, 247, 255), ui::rgba(242, 199, 20, 255), ui::rgba(15, 82, 46, 255),
      ui::rgba(33, 36, 41, 255),   ui::rgba(107, 191, 235, 255), ui::rgba(189, 199, 212, 255),
      ui::rgba(71, 31, 117, 255),
  };
  static constexpr std::array<const char*, 4> kPresets = {"MOTORSPORT", "HORIZON", "GULF", "CLEAN STOCK"};
  static constexpr std::array<const char*, 8> kShapes = {
      "RACING STRIPE", "CHEVRON", "NUMBER PLATE", "STAR", "FLAME SWOOSH", "CIRCLE RING", "MOTORSPORT BAND", "CHECKER",
  };

  auto draw_kv_row = [&](int idx, float ry, std::string_view key, std::string_view val, bool sel, bool steps) {
    const float rh = 52.0f * s;
    out_ui.rect(lx0 + 14.0f * s, ry, lx0 + lw - 14.0f * s, ry + rh,
                sel ? ui::rgba(246, 134, 18, 240) : ui::rgba(24, 30, 44, 218), 4.0f * s);
    out_ui.add_hit(lx0 + 14.0f * s, ry, lx0 + lw - 14.0f * s, ry + rh, ui::kHitRow, idx);

    ui::TextStyle kst{};
    kst.font = ui::Font::kB;
    kst.size = 11.5f * s;
    kst.color = sel ? ui::rgba(255, 244, 218, 245) : ui::rgba(182, 196, 214, 230);
    out_ui.text(lx0 + 26.0f * s, ry + 8.0f * s, key, kst);

    ui::TextStyle vst{};
    vst.font = ui::Font::kE;
    vst.size = 14.5f * s;
    vst.color = ui::rgba(255, 255, 255, 255);
    out_ui.text(lx0 + 26.0f * s, ry + 26.0f * s, val, vst);

    if (steps) {
      const float ax_l = lx0 + lw - 62.0f * s;
      const float ax_r = lx0 + lw - 28.0f * s;
      ui4::opt_arrow(out_ui, ax_l, ry + 0.5f * rh, 12.0f * s, -1, ui::rgba(255, 255, 255, 235));
      ui4::opt_arrow(out_ui, ax_r, ry + 0.5f * rh, 12.0f * s, +1, ui::rgba(255, 255, 255, 235));
      out_ui.add_hit(ax_l - 14.0f * s, ry, ax_l + 14.0f * s, ry + rh, ui::kHitStepLeft, idx);
      out_ui.add_hit(ax_r - 14.0f * s, ry, ax_r + 14.0f * s, ry + rh, ui::kHitStepRight, idx);
    }
  };

  if (tab == 0) {
    const size_t sel = std::min<size_t>(2u, shell.livery_paint_row());
    draw_kv_row(0, panel_y0 + 18.0f * s, loc_upper(ctx.loc, "Paint", "IDS_Finish", "PAINT FINISH"),
                kFinishes[shell.livery_finish_style() % kFinishes.size()], sel == 0u, true);
    draw_kv_row(1, panel_y0 + 82.0f * s, loc_upper(ctx.loc, "Paint", "IDS_Swatch", "BODY COLOR"),
                kSwatches[shell.livery_paint_swatch() % kSwatches.size()], sel == 1u, true);
    draw_kv_row(2, panel_y0 + 146.0f * s, loc_upper(ctx.loc, "Paint", "IDS_Preset", "LIVERY PRESET"),
                kPresets[shell.livery_preset_idx() % kPresets.size()], sel == 2u, true);

    // 10 color swatch chips preview grid.
    const float gx0 = lx0 + 18.0f * s;
    const float gy0 = panel_y0 + 220.0f * s;
    const float cw = (lw - 36.0f * s - 4.0f * 8.0f * s) / 5.0f;
    const float ch = 46.0f * s;
    for (size_t i = 0; i < 10u; ++i) {
      const float cx0 = gx0 + float(i % 5u) * (cw + 8.0f * s);
      const float cy0 = gy0 + float(i / 5u) * (ch + 8.0f * s);
      const bool active = (i == shell.livery_paint_swatch() % 10u);
      out_ui.rect(cx0, cy0, cx0 + cw, cy0 + ch, kSwatchCol[i], 4.0f * s);
      out_ui.frame(cx0, cy0, cx0 + cw, cy0 + ch, active ? ui::rgba(255, 255, 255, 255) : ui::rgba(255, 255, 255, 64),
                   active ? 2.4f * s : 1.0f * s, 4.0f * s);
    }
  } else if (tab == 1) {
    const size_t sel = shell.livery_vinyl_row();
    draw_kv_row(0, panel_y0 + 18.0f * s, loc_upper(ctx.loc, "Paint", "IDS_VinylShape", "VINYL SHAPE"),
                kShapes[shell.livery_shape_index() % kShapes.size()], sel == 0u, true);
    draw_kv_row(1, panel_y0 + 80.0f * s, loc_upper(ctx.loc, "Paint", "IDS_PositionX", "POSITION X"),
                loc_upper(ctx.loc, "Paint", "IDS_AdjustLeftRight", "LEFT / RIGHT"), sel == 1u, true);
    draw_kv_row(2, panel_y0 + 142.0f * s, loc_upper(ctx.loc, "Paint", "IDS_PositionY", "POSITION Y"),
                loc_upper(ctx.loc, "Paint", "IDS_AdjustLeftRight", "LEFT / RIGHT"), sel == 2u, true);
    draw_kv_row(3, panel_y0 + 204.0f * s, loc_upper(ctx.loc, "Paint", "IDS_Scale", "SCALE"),
                loc_upper(ctx.loc, "Paint", "IDS_AdjustLeftRight", "LEFT / RIGHT"), sel == 3u, true);
    draw_kv_row(4, panel_y0 + 266.0f * s, loc_upper(ctx.loc, "Paint", "IDS_Rotation", "ROTATION"),
                loc_upper(ctx.loc, "Paint", "IDS_AdjustLeftRight", "LEFT / RIGHT"), sel == 4u, true);
    draw_kv_row(6, panel_y0 + 328.0f * s, loc_upper(ctx.loc, "Paint", "IDS_StampLayer", "STAMP VINYL LAYER"),
                std::to_string(shell.livery_layer_count()) + " " + loc_upper(ctx.loc, "Paint", "IDS_Layers", "LAYERS"),
                sel >= 5u, false);
  } else {
    const auto& layers = shell.livery_document().layers;
    const size_t sel = layers.empty() ? 0u : std::min(shell.livery_layer_cursor(), layers.size() - 1u);
    if (layers.empty()) {
      ui::TextStyle est{};
      est.font = ui::Font::kB;
      est.size = 13.5f * s;
      est.align = ui::Align::kCenter;
      est.color = ui::rgba(196, 208, 224, 235);
      out_ui.text(lx0 + 0.5f * lw, panel_y0 + 190.0f * s,
                  loc_upper(ctx.loc, "Paint", "IDS_NoLayers", "NO VINYL LAYERS YET"), est);
    } else {
      const size_t vis_n = std::min<size_t>(6u, layers.size());
      const size_t start = (layers.size() <= vis_n) ? 0u : std::min(sel > 2u ? sel - 2u : 0u, layers.size() - vis_n);
      for (size_t i = 0; i < vis_n; ++i) {
        const size_t idx = start + i;
        const auto& lyr = layers[idx];
        const char* sh_name = kShapes[size_t(lyr.shape) % kShapes.size()];
        const char* side_name = (lyr.side == cars::livery::VinylSide::kLeft)    ? "LEFT"
                                : (lyr.side == cars::livery::VinylSide::kRight) ? "RIGHT"
                                : (lyr.side == cars::livery::VinylSide::kFront) ? "FRONT"
                                : (lyr.side == cars::livery::VinylSide::kRear)  ? "REAR"
                                : (lyr.side == cars::livery::VinylSide::kWing)  ? "WING"
                                                                                : "TOP";
        draw_kv_row(int(idx), panel_y0 + 18.0f * s + float(i) * 62.0f * s,
                    loc_upper(ctx.loc, "Livery", "IDS_Layer", "LAYER") + " #" + std::to_string(idx + 1u) + " (" +
                        side_name + ")",
                    sh_name, idx == sel, false);
      }
    }
  }

  // Right status card showing active livery & banner.
  if (const std::string banner = shell.status_banner(); !banner.empty()) {
    const float rx1 = f.x(1204.0f);
    const float ry0 = ly0;
    ui::TextStyle bst{};
    bst.font = ui::Font::kD;
    bst.size = 12.5f * s;
    bst.align = ui::Align::kRight;
    bst.color = ui::rgba(255, 228, 128, 255);
    const float bw = ui::List::measure(banner, bst) + 26.0f * s;
    out_ui.rect(rx1 - bw, ry0, rx1, ry0 + 30.0f * s, ui::rgba(14, 18, 28, 228), 4.0f * s);
    out_ui.frame(rx1 - bw, ry0, rx1, ry0 + 30.0f * s, ui::rgba(246, 134, 18, 185), 1.0f * s, 4.0f * s);
    out_ui.text(rx1 - 12.0f * s, ry0 + 8.5f * s, banner, bst);
  }

  draw_fh2_help_bar(out_ui, fw, fh,
                    {{"A", loc_upper(ctx.loc, "HelpButtons", "IDS_Apply", "APPLY")},
                     {"LB", loc_upper(ctx.loc, "Common", "IDS_PrevTab", "PREV TAB")},
                     {"RB", loc_upper(ctx.loc, "Common", "IDS_NextTab", "NEXT TAB")},
                     {"B", loc_upper(ctx.loc, "HelpButtons", "IDS_Back", "BACK")}});
  return true;
}

bool draw_fh2_wheelspin_scene(const MultiGameShell& shell, const Fh2RetailMenuContext& ctx, float fw, float fh,
                              ui::List& out_ui) {
  const SceneFrame f = SceneScreen::frame(fw, fh);
  const float s = f.s;

  // Keep H_CAR_TOMBOLA's stray unpopulated slanted smudge tapes, notification bar, and timer hidden
  // so our centered Horizon Wheelspin modal card renders crisply over a clean dimmed backdrop.
  {
    SceneScreen sc("H_CAR_TOMBOLA");
    if (sc.ok()) {
      sc.bindings().fit_text = false;
      sc.hide(sc.node("CarRotationHelper"));
      sc.hide(sc.node("NotificationVisibilityHelper"));
      sc.hide(sc.node("Timer"));
      sc.hide(sc.node("RotationHelper"));
      bind_anthem_player_bar(sc, sc.node("PlayerBar"), ctx);
      prepare_inline_button_bar(sc, sc.node("ButtonBar"));
      (void)sc.draw(out_ui, f);
    }
  }
  out_ui.fullscreen_backdrop(0.0f, 0.0f, fw, fh, ui::rgba(10, 14, 24, 165));

  const int pending = std::max(ctx.pending_wheelspins, shell.context().fh2_pending_wheelspins);
  const std::string last_prize =
      !ctx.last_wheelspin_label.empty() ? ctx.last_wheelspin_label : shell.context().fh2_last_wheelspin_label;

  // Center Horizon Wheelspin Prize Reel card.
  const float cx = fw * 0.5f;
  const float mw = 740.0f * s;
  const float mh = 360.0f * s;
  const float mx0 = cx - 0.5f * mw;
  const float my0 = f.y(178.0f);
  out_ui.shadow(mx0, my0, mx0 + mw, my0 + mh, ui::rgba(0, 0, 0, 185), 8.0f * s, 16.0f * s);
  out_ui.rect(mx0, my0, mx0 + mw, my0 + mh, ui::rgba(14, 18, 30, 238), 8.0f * s, ui::rgba(22, 26, 42, 244));
  out_ui.rect(mx0, my0, mx0 + mw, my0 + 4.0f * s, ui::rgba(255, 206, 42, 255));
  out_ui.frame(mx0, my0, mx0 + mw, my0 + mh, ui::rgba(255, 214, 78, 175), 1.5f * s, 8.0f * s);

  ui::TextStyle hst{};
  hst.font = ui::Font::kE;
  hst.size = 24.0f * s;
  hst.align = ui::Align::kCenter;
  hst.color = ui::rgba(255, 255, 255, 255);
  out_ui.text(cx, my0 + 20.0f * s, loc_upper(ctx.loc, "Wheelspin", "IDS_HorizonWheelspin", "HORIZON WHEELSPIN"), hst);

  ui::TextStyle pst{};
  pst.font = ui::Font::kD;
  pst.size = 13.5f * s;
  pst.align = ui::Align::kCenter;
  pst.color = (pending > 0) ? ui::rgba(255, 214, 68, 255) : ui::rgba(176, 188, 206, 225);
  out_ui.text(cx, my0 + 52.0f * s,
              loc_upper(ctx.loc, "Wheelspin", "IDS_PendingWheelspins", "SPINS REMAINING") + ": " +
                  std::to_string(std::max(0, pending)),
              pst);

  // 5-slot prize reel strip.
  struct ReelPrize {
    const char* label;
    uint32_t bg;
    uint32_t border;
  };
  static constexpr std::array<ReelPrize, 7> kReel = {{
      {"25,000 CR", ui::rgba(28, 36, 52, 240), ui::rgba(130, 156, 192, 180)},
      {"50,000 CR", ui::rgba(26, 48, 38, 240), ui::rgba(74, 218, 132, 210)},
      {"100,000 CR", ui::rgba(52, 30, 56, 240), ui::rgba(232, 74, 152, 220)},
      {"JACKPOT 250,000 CR", ui::rgba(78, 52, 12, 248), ui::rgba(255, 214, 52, 255)},
      {"SUPERCAR PRIZE", ui::rgba(68, 22, 34, 248), ui::rgba(255, 92, 118, 250)},
      {"75,000 CR", ui::rgba(24, 42, 62, 240), ui::rgba(66, 192, 255, 215)},
      {"150,000 CR", ui::rgba(62, 38, 14, 245), ui::rgba(255, 168, 36, 240)},
  }};
  const size_t base_slot = size_t(std::floor(std::max(0.0, ctx.anim_time) * 1.4)) % kReel.size();
  const float reel_y0 = my0 + 92.0f * s;
  const float slot_w = 128.0f * s;
  const float slot_h = 104.0f * s;
  const float slot_gap = 12.0f * s;
  const float reel_x0 = cx - 2.5f * slot_w - 2.0f * slot_gap;
  for (int i = 0; i < 5; ++i) {
    const float sx0 = reel_x0 + float(i) * (slot_w + slot_gap);
    const bool center = (i == 2);
    const auto& item = kReel[(base_slot + size_t(i)) % kReel.size()];
    out_ui.rect(sx0, reel_y0, sx0 + slot_w, reel_y0 + slot_h, item.bg, 6.0f * s);
    out_ui.frame(sx0, reel_y0, sx0 + slot_w, reel_y0 + slot_h,
                 center ? ui::rgba(255, 224, 78, 255) : item.border, center ? 2.6f * s : 1.1f * s, 6.0f * s);
    ui::TextStyle rst{};
    rst.font = center ? ui::Font::kE : ui::Font::kD;
    rst.size = (center ? 13.0f : 11.0f) * s;
    rst.align = ui::Align::kCenter;
    rst.color = ui::rgba(255, 255, 255, center ? 255 : 210);
    out_ui.text(sx0 + 0.5f * slot_w, reel_y0 + 44.0f * s, item.label, rst);
  }

  // Last Wheelspin Prize Banner.
  if (!last_prize.empty()) {
    const float by0 = reel_y0 + slot_h + 18.0f * s;
    out_ui.rect(mx0 + 36.0f * s, by0, mx0 + mw - 36.0f * s, by0 + 38.0f * s, ui::rgba(246, 134, 18, 225), 5.0f * s);
    ui::TextStyle lpt{};
    lpt.font = ui::Font::kE;
    lpt.size = 15.0f * s;
    lpt.align = ui::Align::kCenter;
    lpt.color = ui::rgba(255, 255, 255, 255);
    out_ui.text(cx, by0 + 11.0f * s, upper_ascii(last_prize), lpt);
  }

  // Interactive A: SPIN & B: BACK buttons with HitZones.
  const float btn_y0 = my0 + mh - 64.0f * s;
  const float btn_h = 44.0f * s;
  const float spin_w = 210.0f * s;
  const float back_w = 160.0f * s;
  const float spin_x0 = cx - spin_w - 10.0f * s;
  const float back_x0 = cx + 10.0f * s;
  out_ui.rect(spin_x0, btn_y0, spin_x0 + spin_w, btn_y0 + btn_h,
              (pending > 0) ? ui::rgba(246, 134, 18, 252) : ui::rgba(52, 58, 70, 220), 5.0f * s);
  out_ui.frame(spin_x0, btn_y0, spin_x0 + spin_w, btn_y0 + btn_h, ui::rgba(255, 236, 176, 240), 1.4f * s, 5.0f * s);
  out_ui.add_hit(spin_x0, btn_y0, spin_x0 + spin_w, btn_y0 + btn_h, ui::kHitConfirm, 0);

  out_ui.rect(back_x0, btn_y0, back_x0 + back_w, btn_y0 + btn_h, ui::rgba(26, 32, 46, 236), 5.0f * s);
  out_ui.frame(back_x0, btn_y0, back_x0 + back_w, btn_y0 + btn_h, ui::rgba(255, 255, 255, 76), 1.2f * s, 5.0f * s);
  out_ui.add_hit(back_x0, btn_y0, back_x0 + back_w, btn_y0 + btn_h, ui::kHitCancel, 0);

  ui::TextStyle bt{};
  bt.font = ui::Font::kE;
  bt.size = 15.0f * s;
  bt.align = ui::Align::kCenter;
  bt.color = ui::rgba(255, 255, 255, 255);
  out_ui.text(spin_x0 + 0.5f * spin_w, btn_y0 + 14.0f * s,
              "A: " + loc_upper(ctx.loc, "Wheelspin", "IDS_Spin", "SPIN"), bt);
  out_ui.text(back_x0 + 0.5f * back_w, btn_y0 + 14.0f * s,
              "B: " + loc_upper(ctx.loc, "HelpButtons", "IDS_Back", "BACK"), bt);

  draw_fh2_help_bar(out_ui, fw, fh,
                    {{"A", loc_upper(ctx.loc, "Wheelspin", "IDS_Spin", "SPIN")},
                     {"B", loc_upper(ctx.loc, "HelpButtons", "IDS_Back", "BACK")}});
  return true;
}

}  // namespace

std::shared_ptr<Fh2RetailUiBridge> install_fh2_retail_ui_vfs(
    const shift::vfs::VirtualFileSystem& vfs, const shift::catalog::StringTableResolver& loc) {
  auto state = std::make_shared<Fh2RetailUiBridge>();
  state->vfs = &vfs;
  state->loc = &loc;
  (void)state->ui_zip.open(vfs, "media/ui.zip", nullptr);
  (void)state->tex_zip.open(vfs, "media/ui/textures.zip", nullptr);
  (void)state->horizon_zip.open(vfs, "media/ui/textures/horizon.zip", nullptr);
  g_active_bridge = state;

  carview::set_game_text([state](const std::string& raw) -> std::string {
    if (!state->loc) return raw;
    if (auto resolved = state->loc->resolve(raw)) return *resolved;
    return raw;
  });

  carview::set_ui_textures([state](const std::string& path, std::array<float, 4>& uv) -> bool {
    if (carview::ui::atlas_find(path, uv)) return true;
    if (state->failed_textures.count(path)) return false;

    std::string rel = path;
    bool prefer_tex_zip = false;
    if (rel.size() >= 2 && rel[0] == 'T' && rel[1] == ':') {
      prefer_tex_zip = true;
      rel.erase(0, 2);
    }
    for (char& ch : rel) {
      if (ch == '\\') ch = '/';
    }
    if (!ends_with_ci(rel, ".xds")) rel += ".xds";
    const std::string rel_lo = lower_ascii(rel);
    const size_t slash = rel_lo.find_last_of('/');
    const std::string base = (slash == std::string::npos) ? rel_lo : rel_lo.substr(slash + 1);

    auto try_read_zip = [&](shift::vfs::StreamingZipArchive& z, std::vector<uint8_t>& out) -> bool {
      if (!z.is_open()) return false;
      std::string resolved;
      if (z.has_member(rel_lo)) {
        resolved = rel_lo;
      } else if (!z.find_by_basename(base, resolved)) {
        return false;
      }
      return z.read_member(resolved, out, nullptr);
    };

    std::vector<uint8_t> raw;
    bool got = false;
    if (prefer_tex_zip) {
      got = try_read_zip(state->tex_zip, raw) || try_read_zip(state->horizon_zip, raw);
    } else {
      got = try_read_zip(state->horizon_zip, raw) || try_read_zip(state->tex_zip, raw);
    }
    if (!got && state->vfs) {
      got = state->vfs->read_file("media/ui/textures/" + rel_lo, raw, nullptr) ||
            state->vfs->read_file("media/ui/" + rel_lo, raw, nullptr);
    }
    if (!got || raw.empty()) {
      state->failed_textures.insert(path);
      return false;
    }

    fh1::XdsResult x = fh1::decode_xds(raw, false);
    if (x.levels.empty()) {
      state->failed_textures.insert(path);
      return false;
    }
    if (!x.header.gamma && x.header.format == 6u) {
      fh1::convert_linear_premul_to_srgb_straight(x.levels[0]);
    }

    const bool is_bg = (rel_lo.find("bgloading") != std::string::npos || rel_lo.find("openingtitles") != std::string::npos);
    const uint32_t max_dim = is_bg ? 1024u : 512u;
    fh1::RgbaImage img = std::move(x.levels[0]);
    downsample_halving_to_limit(img, max_dim);
    return carview::ui::atlas_image(path, img.width, img.height, img.rgba, uv);
  });

  carview::set_ui_scenes([state](const std::string& name) -> const fh1::UiScene* {
    const std::string key = lower_ascii(name);
    if (auto it = state->scene_cache.find(key); it != state->scene_cache.end()) {
      return it->second.get();
    }
    auto& slot = state->scene_cache[key];
    if (!state->ui_zip.is_open()) return nullptr;
    const std::string stem = "scenes/ui4/" + key;
    std::vector<uint8_t> fbf, bsg, bgf;
    if (!state->ui_zip.read_member(stem + ".fbf", fbf, nullptr) ||
        !state->ui_zip.read_member(stem + ".bsg", bsg, nullptr)) {
      return nullptr;
    }
    auto sc = std::make_unique<fh1::UiScene>();
    if (!fh1::parse_ui_fbf(fbf, *sc, nullptr) || !fh1::parse_ui_bsg(bsg, *sc, nullptr)) {
      return nullptr;
    }
    if (state->ui_zip.read_member(stem + ".bgf", bgf, nullptr) && fh1::parse_ui_bgf(bgf, sc->bgf, nullptr)) {
      sc->has_bgf = true;
      fh1::apply_ui_bgf_defaults(*sc);
    }
    slot = std::move(sc);
    return slot.get();
  });

  carview::install_scene_help_bar();
  return state;
}

bool draw_fh2_retail_hud(ui::List& out_ui, const Fh2RetailHudInput& in, uint32_t fb_w, uint32_t fb_h) {
  if (carview::ui_scene(std::string(kHudScene)) == nullptr) return false;
  const float fw = float(std::max<uint32_t>(1u, fb_w));
  const float fh = float(std::max<uint32_t>(1u, fb_h));
  const float sc = std::min(fw / 1280.0f, fh / 720.0f);

  // 1. Real 3D-to-2D Drivatar overhead nameplates.
  if (in.has_view_proj && !in.drivatars.empty()) {
    std::vector<carview::NameTagHud> tags;
    tags.reserve(in.drivatars.size());
    const auto& vp = in.view_proj;
    const auto& eye = in.camera_eye;
    for (const auto& tag : in.drivatars) {
      const float wx = tag.position[0], wy = tag.position[1] + 2.15f, wz = tag.position[2];
      const float dist = std::sqrt((wx - eye[0]) * (wx - eye[0]) + (wy - eye[1]) * (wy - eye[1]) +
                                   (wz - eye[2]) * (wz - eye[2]));
      if (dist < 10.0f || dist > 140.0f) continue;
      const float cx = vp[0] * wx + vp[4] * wy + vp[8] * wz + vp[12];
      const float cy = vp[1] * wx + vp[5] * wy + vp[9] * wz + vp[13];
      const float cz = vp[2] * wx + vp[6] * wy + vp[10] * wz + vp[14];
      const float cw = vp[3] * wx + vp[7] * wy + vp[11] * wz + vp[15];
      if (cw <= 0.1f) continue;
      const float ndc_x = cx / cw, ndc_y = cy / cw, ndc_z = cz / cw;
      if (!std::isfinite(ndc_x) || !std::isfinite(ndc_y) || ndc_z < 0.0f || ndc_z > 1.0f) continue;
      if (ndc_x < -1.0f || ndc_x > 1.0f || ndc_y < -1.0f || ndc_y > 1.0f) continue;
      carview::NameTagHud nt{};
      nt.screen_x = (ndc_x * 0.5f + 0.5f) * fw;
      nt.screen_y = (ndc_y * 0.5f + 0.5f) * fh;
      nt.name = tag.name;
      nt.distance_m = dist;
      nt.car_class = tag.car_class;
      nt.pi = tag.pi;
      tags.push_back(std::move(nt));
    }
    if (!tags.empty()) {
      carview::render_world_labels_and_nameplates(out_ui, tags, nullptr, in.in_race, fw, fh, in.metric_units);
    }
  }

  // 2. Real 947_HUD Analog Tachometer / Speedo / Gear / Assist Icons.
  const bool drew_dial = draw_fh2_gauge_analog(out_ui, in, hud_frame(HudAnchor::kBottomRight, fw, fh, sc));

  // 3. Real 947_HUD Race Blocks.
  if (in.in_race && in.total_cars > 1) {
    (void)draw_fh2_race_blocks(out_ui, in, fw, fh, sc);
  }

  // 4. Real 947_HUD Countdown (I_321_Go).
  if (in.in_countdown) {
    carview::RaceHud rh{};
    rh.phase = carview::RaceHud::kCountdown;
    rh.clock = -in.countdown_remaining_s;
    rh.digit = in.countdown_digit;
    (void)carview::draw_hud_countdown(out_ui, rh, fw, fh, sc);
  }

  // 5. Real 947_HUD Skill Chain (DrivingSkill + timer bar + 2X Skill Song gold state).
  draw_fh2_skill_chain(out_ui, in, fw, fh, sc);

  // 6. Real 947_HUD Priority Notification Queue & Speed Trap Flash.
  draw_fh2_notification(out_ui, in, fw, fh, sc);

  // 7. Heading-Up Circular Radar Minimap (3x5 tiles + nav_roads + GPS + spline + compass).
  draw_fh2_retail_minimap(out_ui, in, fw, fh, sc);

  // 8. Extended Anthem Overlays: Mode Banner, Rearview Mirror Bezel, VO Subtitle.
  draw_fh2_mode_banner(out_ui, in, fw, fh, sc);
  draw_fh2_mirror_bezel(out_ui, in, fw, fh, sc);
  draw_fh2_vo_subtitle(out_ui, in, fw, fh, sc);

  return drew_dial;
}

bool draw_fh2_retail_overlay_screen(MultiGameUiScreen screen, Renderer* renderer, Ui4GpuBridge& bridge,
                                    MultiGameUi4Host& ui4_host, const shift::ui::UiViewModel& vm,
                                    const Fh2RetailMenuContext& ctx, uint32_t fb_w, uint32_t fb_h, ui::List& out_ui) {
  const float fw = float(std::max<uint32_t>(1u, fb_w));
  const float fh = float(std::max<uint32_t>(1u, fb_h));
  switch (screen) {
    case MultiGameUiScreen::kTitle:
      return draw_fh2_title_scene(ctx, fw, fh, out_ui);
    case MultiGameUiScreen::kLoading:
      return draw_fh2_loading_scene(ctx, &ui4_host, fw, fh, out_ui);
    case MultiGameUiScreen::kControls:
      return draw_fh2_controls_scene(ctx, fw, fh, out_ui);
    case MultiGameUiScreen::kPause:
      return draw_fh2_pause_scene(ctx, nullptr, fw, fh, out_ui);
    case MultiGameUiScreen::kMapOrSeason:
      return draw_fh2_map_scene(renderer, bridge, ui4_host, vm, ctx, fw, fh, out_ui);
    case MultiGameUiScreen::kPreRace:
      return draw_fh2_starting_grid_scene(ctx, fw, fh, out_ui);
    case MultiGameUiScreen::kPostRace:
      return draw_fh2_post_race_scene(ctx, fw, fh, out_ui);
    case MultiGameUiScreen::kHud:
    default:
      return false;
  }
}

bool draw_fh2_retail_shell_screen(const MultiGameShell& shell, const Fh2RetailMenuContext& ctx, uint32_t fb_w,
                                  uint32_t fb_h, ui::List& out_ui) {
  const float fw = float(std::max<uint32_t>(1u, fb_w));
  const float fh = float(std::max<uint32_t>(1u, fb_h));
  switch (shell.active_screen()) {
    case ShellScreen::kMainMenu: {
      Fh2RetailMenuContext mctx = ctx;
      mctx.pause_tab = shell.fh2_pause_tab();
      mctx.pause_tile = int(shell.main_cursor());
      return draw_fh2_pause_scene(mctx, &shell, fw, fh, out_ui);
    }
    case ShellScreen::kGarage:
    case ShellScreen::kStarterCar:
      return draw_fh2_garage_scene(shell, ctx, fw, fh, out_ui);
    case ShellScreen::kPerks:
      return draw_fh2_skill_tree_scene(shell, ctx, fw, fh, out_ui);
    case ShellScreen::kEventPicker:
      return draw_fh2_event_hub_scene(shell, ctx, fw, fh, out_ui);
    case ShellScreen::kUpgradeTuning:
      return draw_fh2_upgrade_tuning_scene(shell, ctx, fw, fh, out_ui);
    case ShellScreen::kLiveryEditor:
      return draw_fh2_paint_livery_scene(shell, ctx, fw, fh, out_ui);
    case ShellScreen::kWheelspin:
      return draw_fh2_wheelspin_scene(shell, ctx, fw, fh, out_ui);
    case ShellScreen::kPreRace:
      return draw_fh2_prerace_assists_scene(shell, ctx, fw, fh, out_ui);
    case ShellScreen::kPostRace: {
      Fh2RetailMenuContext pctx = ctx;
      if (!pctx.post_race) pctx.post_race = &shell.post_race();
      return draw_fh2_post_race_scene(pctx, fw, fh, out_ui);
    }
    default:
      return false;
  }
}

}  // namespace carview
