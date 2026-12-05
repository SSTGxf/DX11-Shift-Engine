#include "ui4_gpu_bridge.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <initializer_list>
#include <unordered_set>

#include "fh1data/ui_scene.h"
#include "fh1data/vfont.h"
#include "fh1data/xds.h"

namespace carview {
namespace {

std::string lower_ascii(std::string_view s) {
  std::string out(s);
  for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return out;
}

bool ends_with_ci(std::string_view s, std::string_view suffix) {
  if (s.size() < suffix.size()) return false;
  return lower_ascii(s.substr(s.size() - suffix.size())) == lower_ascii(suffix);
}

uint32_t pack_rgba_f(const std::array<float, 4>& c) {
  const uint8_t r = uint8_t(std::clamp(c[0] * 255.0f, 0.0f, 255.0f));
  const uint8_t g = uint8_t(std::clamp(c[1] * 255.0f, 0.0f, 255.0f));
  const uint8_t b = uint8_t(std::clamp(c[2] * 255.0f, 0.0f, 255.0f));
  const uint8_t a = uint8_t(std::clamp(c[3] * 255.0f, 0.0f, 255.0f));
  return ui::rgba(r, g, b, a);
}

std::string basename_of(std::string_view p) {
  const size_t pos = p.find_last_of("/\\");
  return std::string(pos == std::string_view::npos ? p : p.substr(pos + 1));
}

std::string clean_texture_relpath(std::string_view raw) {
  std::string out;
  out.reserve(raw.size());
  for (char ch : raw) {
    out.push_back(ch == '\\' ? '/' : static_cast<char>(std::tolower(static_cast<unsigned char>(ch))));
  }
  // Strip Windows drive prefix (e.g. "t:/...").
  if (out.size() >= 2 && std::isalpha(static_cast<unsigned char>(out[0])) && out[1] == ':') {
    out.erase(0, 2);
  }
  while (!out.empty() && out.front() == '/') out.erase(0, 1);
  while (out.size() >= 2 && out[0] == '.' && out[1] == '/') out.erase(0, 2);
  while (out.size() >= 3 && out[0] == '.' && out[1] == '.' && out[2] == '/') out.erase(0, 3);
  return out;
}

std::string replace_ext_xds(std::string_view p) {
  std::string out(p);
  const size_t slash = out.find_last_of("/\\");
  const size_t dot = out.rfind('.');
  if (dot != std::string::npos && (slash == std::string::npos || dot > slash)) {
    out.resize(dot);
  }
  out += ".xds";
  return out;
}

// Binds live telemetry values from UiViewModel onto matching text nodes in a loaded
// AnarkUiRuntime scene (in addition to declarative BGF contracts).
void apply_viewmodel_to_scene_nodes(shift::ui::AnarkUiRuntime& rt, const shift::ui::UiViewModel& vm) {
  auto get_str = [&](std::initializer_list<const char*> keys) -> std::string {
    for (const char* k : keys) {
      if (auto it = vm.strings.find(k); it != vm.strings.end() && !it->second.empty()) {
        return it->second;
      }
      if (auto nit = vm.numbers.find(k); nit != vm.numbers.end()) {
        char buf[64];
        std::snprintf(buf, sizeof(buf), "%.0f", double(nit->second));
        return buf;
      }
    }
    return {};
  };

  const std::string speed_s = get_str({"speed_text", "speed", "speed_kmh", "speed_mph"});
  const std::string rpm_s = get_str({"rpm_text", "rpm"});
  const std::string gear_s = get_str({"gear_text", "gear"});
  const std::string lap_s = get_str({"lap_text", "lap"});
  const std::string pos_s = get_str({"position_text", "position"});
  const std::string car_s = get_str({"car_name", "car"});
  const std::string track_s = get_str({"track_name", "track"});
  const std::string radio_s = get_str({"radio", "soundtrack", "station"});
  const std::string credits_s = get_str({"credits_text", "credits"});
  const std::string xp_s = get_str({"xp_text", "xp"});
  const std::string level_s = get_str({"level_text", "level"});
  const std::string career_s = get_str({"career_status", "status"});

  bool dirty_lap = false;
  if (auto fit = vm.flags.find("dirty_lap"); fit != vm.flags.end()) dirty_lap = fit->second;

  const auto& sc = rt.scene();
  for (size_t i = 0; i < sc.nodes.size(); ++i) {
    const int oi = sc.nodes[i].object_index;
    if (oi < 0 || size_t(oi) >= sc.objects.size()) continue;
    const auto& obj = sc.objects[size_t(oi)];
    if (obj.kind != ft360::UiObjectKind::kText) continue;

    // Exact match already handled by bind_view_model; apply semantic substring fallback.
    if (vm.strings.find(obj.name) != vm.strings.end()) continue;

    const std::string lo = lower_ascii(obj.name);
    if (!speed_s.empty() && (lo.find("speed") != std::string::npos || lo.find("mph") != std::string::npos ||
                             lo.find("kmh") != std::string::npos)) {
      rt.set_node_text(int(i), speed_s);
    } else if (!rpm_s.empty() && (lo.find("rpm") != std::string::npos || lo.find("tach") != std::string::npos)) {
      rt.set_node_text(int(i), rpm_s);
    } else if (!gear_s.empty() && lo.find("gear") != std::string::npos) {
      rt.set_node_text(int(i), gear_s);
    } else if (lo.find("dirty") != std::string::npos) {
      rt.set_node_text(int(i), dirty_lap ? "[!]" : "");
    } else if (!lap_s.empty() && lo.find("lap") != std::string::npos) {
      rt.set_node_text(int(i), lap_s);
    } else if (!pos_s.empty() && (lo.find("pos") != std::string::npos || lo.find("place") != std::string::npos ||
                                  lo.find("rank") != std::string::npos)) {
      rt.set_node_text(int(i), pos_s);
    } else if (!car_s.empty() && (lo.find("carname") != std::string::npos || lo.find("car_name") != std::string::npos ||
                                  lo.find("vehicle") != std::string::npos)) {
      rt.set_node_text(int(i), car_s);
    } else if (!track_s.empty() &&
               (lo.find("track") != std::string::npos || lo.find("circuit") != std::string::npos ||
                lo.find("location") != std::string::npos)) {
      rt.set_node_text(int(i), track_s);
    } else if (!radio_s.empty() && (lo.find("radio") != std::string::npos || lo.find("station") != std::string::npos ||
                                    lo.find("music") != std::string::npos)) {
      rt.set_node_text(int(i), radio_s);
    } else if (!credits_s.empty() &&
               (lo.find("credit") != std::string::npos || lo.find("_cr") != std::string::npos)) {
      rt.set_node_text(int(i), credits_s);
    } else if (!xp_s.empty() && (lo.find("_xp") != std::string::npos || lo == "xp" ||
                                 lo.find("driverxp") != std::string::npos)) {
      rt.set_node_text(int(i), xp_s);
    } else if (!level_s.empty() && (lo.find("level") != std::string::npos || lo.find("lvl") != std::string::npos)) {
      rt.set_node_text(int(i), level_s);
    } else if (!career_s.empty() &&
               (lo.find("career") != std::string::npos || lo.find("status") != std::string::npos)) {
      rt.set_node_text(int(i), career_s);
    }
  }
}

int score_scene_for_screen(std::string_view stem, std::string_view game_id, MultiGameUiScreen screen) {
  const std::string lo = lower_ascii(stem);
  const std::string leaf = lower_ascii(basename_of(stem));
  const bool is_fh2 = (game_id == "fh2");

  int score = 0;
  auto match_any = [&](std::initializer_list<std::pair<const char*, int>> pats) {
    for (const auto& [pat, w] : pats) {
      if (leaf.find(pat) != std::string::npos) {
        score = std::max(score, w + 20);
      } else if (lo.find(pat) != std::string::npos) {
        score = std::max(score, w);
      }
    }
  };

  switch (screen) {
    case MultiGameUiScreen::kHud:
      if (lo.find("replay") != std::string::npos || lo.find("split") != std::string::npos ||
          lo.find("demo") != std::string::npos || lo.find("trial") != std::string::npos) {
        return 0;
      }
      match_any({{"947_hud", 145},
                 {"hud_driving", 130},
                 {"driving_hud", 130},
                 {"racehud", 120},
                 {"ingamehud", 120},
                 {"hud_main", 120},
                 {"h_hud", 115},
                 {"_hud", 110},
                 {"hud", 90}});
      break;
    case MultiGameUiScreen::kPause:
      if (is_fh2) {
        match_any({{"anth_925_pause_menu_firstpass", 160},
                   {"anth_925_pause_menu", 150},
                   {"pausemenu", 125},
                   {"pause_menu", 125},
                   {"h_pause", 115},
                   {"pause", 95}});
      } else {
        match_any({{"pausemenu", 125}, {"pause_menu", 125}, {"h_pause", 115}, {"pause", 95}});
      }
      break;
    case MultiGameUiScreen::kMapOrSeason:
      if (is_fh2) {
        match_any({{"h_map", 155},
                   {"worldmap", 125},
                   {"world_map", 125},
                   {"horizonmap", 120},
                   {"roadtrip", 110},
                   {"road_trip", 110},
                   {"map", 90}});
      } else {
        match_any({{"c_cal_main", 140},
                   {"_cal_main", 135},
                   {"seasonplay", 130},
                   {"season_play", 130},
                   {"calendar", 120},
                   {"_cal_", 115},
                   {"season", 115},
                   {"careerhub", 115},
                   {"career", 105},
                   {"eventlist", 105},
                   {"event_list", 105},
                   {"mainmenu", 95},
                   {"main_menu", 95}});
      }
      break;
    case MultiGameUiScreen::kPreRace:
      if (is_fh2) {
        match_any({{"anth_starting_grid", 160},
                   {"anth_racemenu", 145},
                   {"prerace", 125},
                   {"pre_race", 125},
                   {"eventticket", 120},
                   {"event_ticket", 120},
                   {"eventselect", 110},
                   {"event", 90}});
      } else {
        match_any({{"ini_prerace", 140},
                   {"prerace", 130},
                   {"pre_race", 130},
                   {"starting_grid", 125},
                   {"startinggrid", 125},
                   {"racegrid", 115},
                   {"lobby", 110},
                   {"grid", 90}});
      }
      break;
    case MultiGameUiScreen::kPostRace:
      if (is_fh2) {
        match_any({{"h_post_race_results", 160},
                   {"924_post_race", 140},
                   {"postrace", 125},
                   {"post_race", 125},
                   {"results", 115},
                   {"result", 105},
                   {"leaderboard", 100},
                   {"podium", 95}});
      } else {
        match_any({{"924_post_race", 140},
                   {"postrace", 125},
                   {"post_race", 125},
                   {"results", 115},
                   {"result", 105},
                   {"leaderboard", 100},
                   {"podium", 95}});
      }
      break;
    case MultiGameUiScreen::kTitle:
      if (is_fh2) {
        match_any({{"e3_startscreen", 160},
                   {"h_opening_titles", 150},
                   {"pressstart", 140},
                   {"press_start", 140},
                   {"titlescreen", 135},
                   {"title_screen", 135},
                   {"h_title", 130},
                   {"startscreen", 125},
                   {"start_screen", 125},
                   {"boot", 110},
                   {"title", 95}});
      } else {
        match_any({{"pressstart", 140},
                   {"press_start", 140},
                   {"titlescreen", 135},
                   {"title_screen", 135},
                   {"h_title", 130},
                   {"startscreen", 125},
                   {"start_screen", 125},
                   {"boot", 110},
                   {"title", 95}});
      }
      break;
    case MultiGameUiScreen::kLoading:
      if (lo.find("controller") != std::string::npos || lo.find("gamma") != std::string::npos) {
        return 0;
      }
      if (is_fh2) {
        match_any({{"2_c_ini_loading", 160},
                   {"035_d_loading", 150},
                   {"d_loading", 135},
                   {"loadingscreen", 130},
                   {"loading_screen", 130},
                   {"dynamic_loading", 120},
                   {"loading", 100}});
      } else {
        match_any({{"035_d_loading", 150},
                   {"d_loading", 135},
                   {"loadingscreen", 130},
                   {"loading_screen", 130},
                   {"dynamic_loading", 120},
                   {"loading", 100}});
      }
      break;
    case MultiGameUiScreen::kControls:
      if (is_fh2) {
        match_any({{"h_controller_loading_screen", 165},
                   {"16_dynamic_loading_controller", 150},
                   {"dynamic_loading_controller", 145},
                   {"loading_controller", 135},
                   {"controller", 125},
                   {"controls", 120},
                   {"control_layout", 120},
                   {"gamma", 105}});
      } else {
        match_any({{"16_dynamic_loading_controller", 150},
                   {"dynamic_loading_controller", 145},
                   {"loading_controller", 135},
                   {"controller", 125},
                   {"controls", 120},
                   {"control_layout", 120},
                   {"gamma", 105}});
      }
      break;
  }

  if (score <= 0) return 0;

  // Prefer primary screens over tiny helper popups, debug scenes, or minimap widgets.
  if (lo.find("debug") != std::string::npos || lo.find("test") != std::string::npos) score -= 45;
  if (lo.find("popup") != std::string::npos || lo.find("dialog") != std::string::npos) score -= 25;
  if (lo.find("tooltip") != std::string::npos || lo.find("icon") != std::string::npos) score -= 25;
  if (screen == MultiGameUiScreen::kMapOrSeason && lo.find("minimap") != std::string::npos) score -= 40;
  if (screen == MultiGameUiScreen::kHud && lo.find("mini") != std::string::npos) score -= 15;
  return std::max(1, score);
}

std::string trim_ascii(std::string_view s) {
  size_t b = 0;
  while (b < s.size() && std::isspace(static_cast<unsigned char>(s[b]))) ++b;
  size_t e = s.size();
  while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) --e;
  return std::string(s.substr(b, e - b));
}

// Area/box-filter downsampling for RGBA8 buffers preserving aspect ratio.
void downsample_rgba_box(std::span<const uint8_t> src, uint32_t src_w, uint32_t src_h, uint32_t dst_w, uint32_t dst_h,
                         std::vector<uint8_t>& dst) {
  dst.resize(size_t(dst_w) * size_t(dst_h) * 4u);
  const double rx = double(src_w) / double(dst_w);
  const double ry = double(src_h) / double(dst_h);
  for (uint32_t y = 0; y < dst_h; ++y) {
    const uint32_t sy0 = std::min(src_h - 1u, uint32_t(std::floor(double(y) * ry)));
    const uint32_t sy1 = std::min(src_h, std::max(sy0 + 1u, uint32_t(std::ceil(double(y + 1u) * ry))));
    for (uint32_t x = 0; x < dst_w; ++x) {
      const uint32_t sx0 = std::min(src_w - 1u, uint32_t(std::floor(double(x) * rx)));
      const uint32_t sx1 = std::min(src_w, std::max(sx0 + 1u, uint32_t(std::ceil(double(x + 1u) * rx))));
      uint64_t sr = 0, sg = 0, sb = 0, sa = 0;
      uint64_t count = 0;
      for (uint32_t sy = sy0; sy < sy1; ++sy) {
        const uint8_t* row = src.data() + size_t(sy) * size_t(src_w) * 4u;
        for (uint32_t sx = sx0; sx < sx1; ++sx) {
          const uint8_t* p = row + size_t(sx) * 4u;
          sr += p[0];
          sg += p[1];
          sb += p[2];
          sa += p[3];
          ++count;
        }
      }
      if (count == 0) count = 1;
      const uint64_t half = count / 2u;
      uint8_t* out = dst.data() + (size_t(y) * size_t(dst_w) + size_t(x)) * 4u;
      out[0] = uint8_t((sr + half) / count);
      out[1] = uint8_t((sg + half) / count);
      out[2] = uint8_t((sb + half) / count);
      out[3] = uint8_t((sa + half) / count);
    }
  }
}

std::vector<std::string> build_manufacturer_variants(std::string_view raw_make) {
  std::vector<std::string> base_names;
  auto push_unique = [](std::vector<std::string>& v, std::string s) {
    if (s.empty()) return;
    if (std::find(v.begin(), v.end(), s) == v.end()) v.push_back(std::move(s));
  };

  const std::string trimmed = lower_ascii(trim_ascii(raw_make));
  if (trimmed.empty()) return {};

  // Canonicalize common retail aliases before generating punctuation variants.
  if (trimmed == "vw") {
    push_unique(base_names, "volkswagen");
  } else if (trimmed == "mercedes" || trimmed == "merc" || trimmed == "mercedes benz" ||
             trimmed == "mercedes-benz" || trimmed == "mercedes_benz") {
    push_unique(base_names, "mercedes");
    push_unique(base_names, "mercedes-benz");
    push_unique(base_names, "mercedesbenz");
    push_unique(base_names, "mercedes");
  } else if (trimmed == "chevy") {
    push_unique(base_names, "chevrolet");
  } else if (trimmed == "lambo") {
    push_unique(base_names, "lamborghini");
  } else if (trimmed == "alfa") {
    push_unique(base_names, "alfa romeo");
  } else if (trimmed == "aston") {
    push_unique(base_names, "aston martin");
  } else if (trimmed == "landrover") {
    push_unique(base_names, "land rover");
  } else if (trimmed == "rolls" || trimmed == "rolls royce") {
    push_unique(base_names, "rolls-royce");
  }
  push_unique(base_names, trimmed);

  std::vector<std::string> variants;
  for (const auto& name : base_names) {
    std::string under;
    std::string stripped;
    bool prev_under = false;
    for (char ch : name) {
      const unsigned char uc = static_cast<unsigned char>(ch);
      if (std::isalnum(uc)) {
        under.push_back(ch);
        stripped.push_back(ch);
        prev_under = false;
      } else if (ch == ' ' || ch == '-' || ch == '_' || ch == '/' || ch == '.') {
        if (!under.empty() && !prev_under) {
          under.push_back('_');
          prev_under = true;
        }
      }
    }
    while (!under.empty() && under.back() == '_') under.pop_back();
    push_unique(variants, std::move(under));
    push_unique(variants, std::move(stripped));
  }
  return variants;
}

}  // namespace

size_t load_disc_vfonts_from_vfs(const shift::vfs::VirtualFileSystem& vfs, std::string_view game_id) {
  const std::string gid = lower_ascii(game_id);
  const bool is_fm = (gid == "fm3" || gid == "fm4");

  std::vector<std::string> archive_candidates;
  if (is_fm) {
    archive_candidates = {"media/ui/fonts.zip", "media/ui/fonts_en.zip", "media/fonts.zip", "media/ui.zip"};
  } else {
    archive_candidates = {"media/ui/fonts.zip", "media/ui.zip", "media/ui/fonts_en.zip", "media/fonts.zip"};
  }

  std::unordered_map<std::string, std::shared_ptr<const fh1::VFont>> parsed_by_base;
  std::vector<std::pair<std::string, std::shared_ptr<const fh1::VFont>>> parsed_list;
  bool fontmap_loaded = false;

  auto try_parse_fontmap = [&](std::span<const uint8_t> bytes) {
    if (fontmap_loaded || bytes.empty()) return;
    fh1::UiFontMap map;
    std::string_view xml(reinterpret_cast<const char*>(bytes.data()), bytes.size());
    if (fh1::parse_fontmap_xml(xml, map)) {
      ui::set_font_map(map);
      fontmap_loaded = true;
    }
  };

  auto try_parse_dt = [&](std::string_view member_name, std::span<const uint8_t> bytes) {
    const std::string base = lower_ascii(basename_of(member_name));
    if (base.empty() || parsed_by_base.find(base) != parsed_by_base.end()) return;
    auto f = std::make_shared<fh1::VFont>();
    if (!fh1::parse_vfont(bytes, *f, nullptr)) return;
    parsed_by_base.emplace(base, f);
    parsed_list.emplace_back(base, std::move(f));
  };

  for (const auto& avp : archive_candidates) {
    // Skip scanning the large media/ui.zip if a dedicated fonts archive already supplied fonts & fontmap.
    if (avp == "media/ui.zip" && !parsed_by_base.empty() && fontmap_loaded) continue;

    shift::vfs::StreamingZipArchive arc;
    if (!arc.open(vfs, avp, nullptr)) continue;

    if (!fontmap_loaded) {
      std::vector<uint8_t> fm_bytes;
      std::string fm_member;
      if (arc.has_member("fontmap.xml") && arc.read_member("fontmap.xml", fm_bytes, nullptr)) {
        try_parse_fontmap(fm_bytes);
      } else if (arc.has_member("fonts/fontmap.xml") && arc.read_member("fonts/fontmap.xml", fm_bytes, nullptr)) {
        try_parse_fontmap(fm_bytes);
      } else if (arc.find_by_basename("fontmap.xml", fm_member) && arc.read_member(fm_member, fm_bytes, nullptr)) {
        try_parse_fontmap(fm_bytes);
      }
    }

    const auto dt_members = arc.list_members_with_suffix(".dt");
    for (const auto& m : dt_members) {
      const std::string base = lower_ascii(basename_of(m));
      if (parsed_by_base.find(base) != parsed_by_base.end()) continue;
      std::vector<uint8_t> dt_bytes;
      if (arc.read_member(m, dt_bytes, nullptr)) {
        try_parse_dt(m, dt_bytes);
      }
    }
  }

  // Also scan loose VFS font directories (media/ui/fonts/ and media/fonts/).
  for (const char* dir : {"media/ui/fonts", "media/fonts"}) {
    const auto loose_files = vfs.list_files(dir);
    for (const auto& fpath : loose_files) {
      if (!fontmap_loaded && lower_ascii(basename_of(fpath)) == "fontmap.xml") {
        std::vector<uint8_t> fm_bytes;
        if (vfs.read_file(fpath, fm_bytes, nullptr)) try_parse_fontmap(fm_bytes);
      } else if (ends_with_ci(fpath, ".dt")) {
        const std::string base = lower_ascii(basename_of(fpath));
        if (parsed_by_base.find(base) != parsed_by_base.end()) continue;
        std::vector<uint8_t> dt_bytes;
        if (vfs.read_file(fpath, dt_bytes, nullptr)) try_parse_dt(fpath, dt_bytes);
      }
    }
  }
  if (!fontmap_loaded) {
    std::vector<uint8_t> fm_bytes;
    if (vfs.read_file("media/ui/fontmap.xml", fm_bytes, nullptr)) {
      try_parse_fontmap(fm_bytes);
    }
  }

  if (parsed_by_base.empty()) {
    return 0;
  }

  auto find_exact = [&](std::initializer_list<const char*> names) -> std::shared_ptr<const fh1::VFont> {
    for (const char* n : names) {
      if (auto it = parsed_by_base.find(n); it != parsed_by_base.end()) return it->second;
    }
    return nullptr;
  };

  auto role_a = find_exact({"aru_vector_aa.dt", "a_vector_aa.dt"});
  auto role_b = find_exact({"bru_vector_aa.dt", "b_vector_aa.dt"});
  auto role_e = find_exact({"eru_vector_aa.dt", "e_vector_aa.dt"});
  auto role_d = find_exact({"dru_vector_aa.dt", "d_vector_aa.dt"});
  auto role_c = find_exact({"c_vector_aa.dt", "cru_vector_aa.dt"});
  auto role_sym = find_exact({"sym_vector_aa.dt"});
  std::array<std::shared_ptr<const fh1::VFont>, 5> role_dg{
      find_exact({"dg1_vector_aa.dt"}),
      find_exact({"dg2_vector_aa.dt"}),
      find_exact({"dg3_vector_aa.dt"}),
      find_exact({"dg4_vector_aa.dt"}),
      find_exact({"dg5_vector_aa.dt"}),
  };

  // Heuristic substring fallback for FM3/FM4 or alternate disc .dt font filenames.
  for (const auto& [name, font] : parsed_list) {
    if (!role_sym && (name.find("sym") != std::string::npos || name.find("icon") != std::string::npos)) {
      role_sym = font;
      continue;
    }
    if (name.find("digital") != std::string::npos || name.find("dg") != std::string::npos ||
        name.find("lcd") != std::string::npos) {
      bool assigned_dg = false;
      for (size_t i = 0; i < 5; ++i) {
        const std::string tag = "dg" + std::to_string(i + 1);
        if (!role_dg[i] && name.find(tag) != std::string::npos) {
          role_dg[i] = font;
          assigned_dg = true;
          break;
        }
      }
      if (!assigned_dg) {
        for (size_t i = 0; i < 5; ++i) {
          if (!role_dg[i]) {
            role_dg[i] = font;
            break;
          }
        }
      }
      continue;
    }
    if (!role_e && (name.find("italic") != std::string::npos || name.find("slant") != std::string::npos ||
                    name.rfind("e_", 0) == 0 || name.rfind("eru", 0) == 0)) {
      role_e = font;
    } else if (!role_d && (name.find("bold") != std::string::npos || name.find("heavy") != std::string::npos ||
                           name.find("black") != std::string::npos || name.rfind("d_", 0) == 0 ||
                           name.rfind("dru", 0) == 0)) {
      role_d = font;
    } else if (!role_b && (name.find("condensed") != std::string::npos || name.find("medium") != std::string::npos ||
                           name.find("body") != std::string::npos || name.rfind("b_", 0) == 0 ||
                           name.rfind("bru", 0) == 0)) {
      role_b = font;
    } else if (!role_a && (name.find("regular") != std::string::npos || name.find("sans") != std::string::npos ||
                           name.find("light") != std::string::npos || name.rfind("a_", 0) == 0 ||
                           name.rfind("aru", 0) == 0)) {
      role_a = font;
    } else if (!role_c && (name.rfind("c_", 0) == 0 || name.rfind("cru", 0) == 0)) {
      role_c = font;
    }
  }

  // Ensure core roles (kA/kB/kD/kE) are always populated from the best parsed .dt font
  // whenever any .dt file exists on disc so FM3/FM4/FH2 never fall back to stroke fonts.
  std::shared_ptr<const fh1::VFont> best_general;
  size_t best_general_glyphs = 0;
  std::shared_ptr<const fh1::VFont> best_any;
  size_t best_any_glyphs = 0;
  for (const auto& [name, font] : parsed_list) {
    const size_t gc = font ? font->glyphs.size() : 0u;
    if (!best_any || gc > best_any_glyphs) {
      best_any = font;
      best_any_glyphs = gc;
    }
    const bool is_special = (name.find("sym") != std::string::npos || name.find("icon") != std::string::npos ||
                             name.find("dg") != std::string::npos || name.find("digital") != std::string::npos);
    if (!is_special && (!best_general || gc > best_general_glyphs)) {
      best_general = font;
      best_general_glyphs = gc;
    }
  }
  const auto& fallback_font = best_general ? best_general : best_any;
  if (!role_b) role_b = role_a ? role_a : (role_d ? role_d : (role_e ? role_e : fallback_font));
  if (!role_a) role_a = role_b ? role_b : fallback_font;
  if (!role_d) role_d = role_e ? role_e : (role_b ? role_b : fallback_font);
  if (!role_e) role_e = role_d ? role_d : (role_b ? role_b : fallback_font);

  ui::set_vector_fonts(role_a, role_b, role_e, role_d);
  if (role_c) ui::set_named_vector_font(ui::Font::kC, role_c);
  if (role_sym) ui::set_named_vector_font(ui::Font::kSym, role_sym);
  static constexpr std::array<ui::Font, 5> kDgRoles = {
      ui::Font::kDg1, ui::Font::kDg2, ui::Font::kDg3, ui::Font::kDg4, ui::Font::kDg5,
  };
  for (size_t i = 0; i < 5; ++i) {
    if (role_dg[i]) ui::set_named_vector_font(kDgRoles[i], role_dg[i]);
  }
  ui::prewarm_common_glyphs();
  return parsed_by_base.size();
}

Ui4AtlasSlot Ui4GpuBridge::upload_rgba(Renderer* renderer, std::string_view key, uint32_t w, uint32_t h,
                                       std::span<const uint8_t> rgba, bool force_update, uint32_t max_dim) {
  if (w == 0 || h == 0 || rgba.size() < size_t(w) * size_t(h) * 4u) return {};
  const std::string k = lower_ascii(key);
  auto existing = slots_.find(k);
  if (existing != slots_.end() && existing->second.valid && !force_update) {
    return existing->second;
  }

  // Clamp/downsample oversized textures or textures exceeding max_dim cleanly before packing.
  constexpr uint32_t kMaxPackDim = kRegionSize - 4u;
  const uint32_t limit = (max_dim > 0u) ? std::min(max_dim, kMaxPackDim) : kMaxPackDim;
  uint32_t dst_w = w;
  uint32_t dst_h = h;
  std::vector<uint8_t> downsampled;
  std::span<const uint8_t> upload_pixels = rgba;
  if (std::max(w, h) > limit) {
    const double scale = double(limit) / double(std::max(w, h));
    dst_w = std::clamp<uint32_t>(uint32_t(std::lround(double(w) * scale)), 1u, limit);
    dst_h = std::clamp<uint32_t>(uint32_t(std::lround(double(h) * scale)), 1u, limit);
    downsample_rgba_box(rgba, w, h, dst_w, dst_h, downsampled);
    upload_pixels = downsampled;
  }

  if (existing != slots_.end() && existing->second.valid) {
    if (existing->second.w == dst_w && existing->second.h == dst_h) {
      if (renderer) {
        renderer->ui_atlas_put(existing->second.x, existing->second.y, dst_w, dst_h, upload_pixels);
      }
      return existing->second;
    }
  }

  if (cursor_x_ + dst_w + 2u > kRegionX0 + kRegionSize) {
    cursor_x_ = kRegionX0;
    cursor_y_ += shelf_h_ + 2u;
    shelf_h_ = 0;
  }
  if (cursor_y_ + dst_h + 2u > kRegionY0 + kRegionSize) {
    // Shelf region full: evict previously packed valid slots and reset shelf cursor cleanly
    // (preserving negative-cache miss entries so missing disc paths are not re-scanned).
    for (auto sit = slots_.begin(); sit != slots_.end();) {
      if (sit->second.valid) {
        sit = slots_.erase(sit);
      } else {
        ++sit;
      }
    }
    cursor_x_ = kRegionX0;
    cursor_y_ = kRegionY0;
    shelf_h_ = 0;
  }
  if (cursor_y_ + dst_h + 2u > kRegionY0 + kRegionSize) return {};

  Ui4AtlasSlot slot;
  slot.x = cursor_x_;
  slot.y = cursor_y_;
  slot.w = dst_w;
  slot.h = dst_h;
  const float inv = 1.0f / float(Renderer::kUiAtlas);
  slot.uv = {
      (float(slot.x) + 0.5f) * inv,
      (float(slot.y) + 0.5f) * inv,
      (float(slot.x + slot.w) - 0.5f) * inv,
      (float(slot.y + slot.h) - 0.5f) * inv,
  };
  slot.valid = true;
  cursor_x_ += dst_w + 2u;
  shelf_h_ = std::max(shelf_h_, dst_h);

  if (renderer) {
    renderer->ui_atlas_put(slot.x, slot.y, dst_w, dst_h, upload_pixels);
  }
  slots_[k] = slot;
  return slot;
}

const shift::vfs::StreamingZipArchive* Ui4GpuBridge::get_cached_archive(const shift::vfs::VirtualFileSystem& vfs,
                                                                        std::string_view archive_vpath) {
  if (cached_vfs_ != &vfs) {
    archive_cache_.clear();
    mfr_logo_index_built_ = false;
    mfr_logo_members_.clear();
    cached_vfs_ = &vfs;
  }
  const std::string norm = shift::vfs::normalize_vpath(archive_vpath);
  if (norm.empty()) return nullptr;
  auto it = archive_cache_.find(norm);
  if (it != archive_cache_.end()) {
    return (it->second && it->second->is_open()) ? it->second.get() : nullptr;
  }
  auto arc = std::make_unique<shift::vfs::StreamingZipArchive>();
  (void)arc->open(vfs, norm, nullptr);
  shift::vfs::StreamingZipArchive* raw_ptr = arc.get();
  archive_cache_.emplace(norm, std::move(arc));
  return raw_ptr->is_open() ? raw_ptr : nullptr;
}

Ui4AtlasSlot Ui4GpuBridge::lookup_cached_slot(std::string_view archive_vpath, std::string_view tex_path) const {
  if (tex_path.empty()) return {};
  const std::string scoped = lower_ascii(archive_vpath) + "::" + lower_ascii(tex_path);
  if (auto it = slots_.find(scoped); it != slots_.end()) return it->second;
  const std::string bare = lower_ascii(tex_path);
  if (auto it = slots_.find(bare); it != slots_.end()) return it->second;
  return {};
}

Ui4AtlasSlot Ui4GpuBridge::decode_and_upload_xds(Renderer* renderer, std::string_view cache_key,
                                                 std::span<const uint8_t> raw, uint32_t max_dim) {
  const std::string k = lower_ascii(cache_key);
  fh1::XdsResult decoded = fh1::decode_xds(raw, /*base_only=*/true);
  if (decoded.levels.empty()) {
    slots_[k] = Ui4AtlasSlot{};
    return {};
  }
  const auto& img = decoded.levels[0];
  return upload_rgba(renderer, k, img.width, img.height, img.rgba, /*force_update=*/false, max_dim);
}

Ui4AtlasSlot Ui4GpuBridge::resolve_texture(Renderer* renderer, const shift::vfs::VirtualFileSystem& vfs,
                                           std::string_view archive_vpath, std::string_view tex_path,
                                           uint32_t max_dim) {
  if (tex_path.empty()) return {};
  const std::string key = lower_ascii(archive_vpath) + "::" + lower_ascii(tex_path);
  if (auto it = slots_.find(key); it != slots_.end()) return it->second;
  const std::string bare = lower_ascii(tex_path);
  if (auto it = slots_.find(bare); it != slots_.end() && it->second.valid) return it->second;

  const std::string rel_orig = clean_texture_relpath(tex_path);
  const std::string rel_xds = replace_ext_xds(rel_orig);
  const std::string base_orig = basename_of(rel_orig);
  const std::string base_xds = replace_ext_xds(base_orig);

  // Deduplicated archive search order across per-title UI texture bundles.
  std::vector<std::string> archives;
  auto push_archive = [&](std::string_view avp) {
    const std::string norm = shift::vfs::normalize_vpath(avp);
    if (norm.empty()) return;
    if (std::find(archives.begin(), archives.end(), norm) == archives.end()) {
      archives.push_back(norm);
    }
  };
  push_archive(archive_vpath);
  push_archive("media/ui/textures/horizon.zip");
  push_archive("media/ui/textures.zip");
  push_archive("media/ui.zip");

  std::vector<uint8_t> raw;
  bool ok = false;
  for (const auto& avp : archives) {
    const auto* arc = get_cached_archive(vfs, avp);
    if (!arc) continue;
    std::string matched;
    if (!rel_orig.empty() && arc->has_member(rel_orig) && arc->read_member(rel_orig, raw, nullptr)) {
      ok = true;
    } else if (!rel_xds.empty() && arc->has_member(rel_xds) && arc->read_member(rel_xds, raw, nullptr)) {
      ok = true;
    } else if (!base_orig.empty() && arc->find_by_basename(base_orig, matched) &&
               arc->read_member(matched, raw, nullptr)) {
      ok = true;
    } else if (!base_xds.empty() && arc->find_by_basename(base_xds, matched) &&
               arc->read_member(matched, raw, nullptr)) {
      ok = true;
    }
    if (ok) break;
  }

  // Fallback to direct loose VFS paths (case-insensitive via shift_vfs).
  if (!ok) {
    ok = (!rel_orig.empty() && vfs.read_file(rel_orig, raw, nullptr)) ||
         (!rel_xds.empty() && vfs.read_file(rel_xds, raw, nullptr)) ||
         (!base_xds.empty() && vfs.read_file("media/ui/textures/" + base_xds, raw, nullptr)) ||
         (!base_xds.empty() && vfs.read_file("media/ui/" + base_xds, raw, nullptr));
  }

  if (!ok) {
    slots_[key] = Ui4AtlasSlot{};
    return {};
  }
  return decode_and_upload_xds(renderer, key, raw, max_dim);
}

Ui4AtlasSlot Ui4GpuBridge::resolve_car_thumbnail(Renderer* renderer, const shift::vfs::VirtualFileSystem& vfs,
                                                 int32_t car_ordinal, std::string_view media_name, uint32_t max_dim) {
  const std::string key =
      "__car_thumb::" + std::to_string(car_ordinal) + "::" + lower_ascii(media_name);
  if (auto it = slots_.find(key); it != slots_.end()) return it->second;

  std::vector<std::string> candidates;
  if (car_ordinal > 0) {
    const std::string ord = std::to_string(car_ordinal);
    candidates.push_back("thumbnails/thumbnail_" + ord + ".xds");
    candidates.push_back("thumbnail_" + ord + ".xds");
  }
  if (!media_name.empty()) {
    const std::string mn = lower_ascii(media_name);
    candidates.push_back("thumbnails/" + mn + ".xds");
    candidates.push_back("thumbnails/thumbnail_" + mn + ".xds");
    candidates.push_back(mn + ".xds");
  }

  std::vector<uint8_t> raw;
  bool ok = false;
  static constexpr std::array<const char*, 2> kThumbArchives = {
      "media/ui/textures.zip",
      "media/ui/textures/horizon.zip",
  };
  for (const char* avp : kThumbArchives) {
    const auto* arc = get_cached_archive(vfs, avp);
    if (!arc) continue;
    for (const auto& cand : candidates) {
      std::string matched;
      if (arc->has_member(cand) && arc->read_member(cand, raw, nullptr)) {
        ok = true;
        break;
      }
      const std::string base = basename_of(cand);
      if (arc->find_by_basename(base, matched) && arc->read_member(matched, raw, nullptr)) {
        ok = true;
        break;
      }
    }
    if (ok) break;
  }

  if (!ok) {
    for (const auto& cand : candidates) {
      if (vfs.read_file("media/ui/textures/" + cand, raw, nullptr) || vfs.read_file("media/ui/" + cand, raw, nullptr)) {
        ok = true;
        break;
      }
    }
  }

  if (!ok) {
    slots_[key] = Ui4AtlasSlot{};
    return {};
  }
  Ui4AtlasSlot slot = decode_and_upload_xds(renderer, key, raw, max_dim);
  // FH2 retail Thumbnails/Thumbnail_<ordinal>.xds sheets pack the 3/4 hero studio render on the
  // left ~78% and a tiny top-down silhouette icon strip on the right ~22%. Crop to the hero shot.
  if (slot.valid && car_ordinal > 0 && slot.h > 0u && float(slot.w) >= float(slot.h) * 1.45f) {
    const float u0 = slot.uv[0];
    const float u1 = slot.uv[2];
    const float v0 = slot.uv[1];
    const float v1 = slot.uv[3];
    slot.uv[2] = u0 + (u1 - u0) * 0.77f;
    slot.uv[1] = v0 + (v1 - v0) * 0.05f;
    slot.uv[3] = v0 + (v1 - v0) * 0.94f;
    slots_[key] = slot;
  }
  return slot;
}

Ui4AtlasSlot Ui4GpuBridge::resolve_manufacturer_logo(Renderer* renderer, const shift::vfs::VirtualFileSystem& vfs,
                                                     std::string_view make_name, uint32_t max_dim) {
  if (make_name.empty()) return {};
  const std::string key = "__make_logo::" + lower_ascii(make_name);
  if (auto it = slots_.find(key); it != slots_.end()) return it->second;

  const auto variants = build_manufacturer_variants(make_name);
  if (variants.empty()) {
    slots_[key] = Ui4AtlasSlot{};
    return {};
  }

  std::vector<uint8_t> raw;
  bool ok = false;
  const auto* tex_arc = get_cached_archive(vfs, "media/ui/textures.zip");
  if (tex_arc) {
    for (const auto& v : variants) {
      const std::array<std::string, 4> exact_paths = {
          "ui4/logos/manufacturer_logos_sm/l_man_" + v + "_logo.xds",
          "ui4/logos/manufacturer_logos/l_man_" + v + "_logo.xds",
          "ui4/logos/manufacturer_logos_sm/l_man_" + v + ".xds",
          "ui4/logos/manufacturer_logos/l_man_" + v + ".xds",
      };
      for (const auto& p : exact_paths) {
        if (tex_arc->has_member(p) && tex_arc->read_member(p, raw, nullptr)) {
          ok = true;
          break;
        }
      }
      if (ok) break;
    }

    // Build cached l_man_*.xds member index once per VFS for fast case-insensitive substring fallback.
    if (!ok) {
      if (!mfr_logo_index_built_) {
        mfr_logo_members_.clear();
        for (const auto& m : tex_arc->list_members_with_suffix(".xds")) {
          const std::string lo = lower_ascii(m);
          if (lo.find("l_man_") != std::string::npos) {
            mfr_logo_members_.push_back(lo);
          }
        }
        mfr_logo_index_built_ = true;
      }

      std::string best_member;
      int best_score = 0;
      for (const auto& member : mfr_logo_members_) {
        const std::string leaf = basename_of(member);
        for (const auto& v : variants) {
          const std::string needle = "l_man_" + v;
          if (leaf.find(needle) != std::string::npos) {
            int sc = 10;
            if (member.find("manufacturer_logos_sm/") != std::string::npos) sc += 5;
            if (leaf == needle + "_logo.xds" || leaf == needle + ".xds") sc += 20;
            if (sc > best_score) {
              best_score = sc;
              best_member = member;
            }
          }
        }
      }
      if (!best_member.empty() && tex_arc->read_member(best_member, raw, nullptr)) {
        ok = true;
      }
    }
  }

  // Fallback loose VFS check if not found in media/ui/textures.zip.
  if (!ok) {
    for (const auto& v : variants) {
      if (vfs.read_file("media/ui/textures/ui4/logos/manufacturer_logos_sm/l_man_" + v + "_logo.xds", raw, nullptr) ||
          vfs.read_file("media/ui/textures/ui4/logos/manufacturer_logos/l_man_" + v + "_logo.xds", raw, nullptr)) {
        ok = true;
        break;
      }
    }
  }

  if (!ok) {
    slots_[key] = Ui4AtlasSlot{};
    return {};
  }
  return decode_and_upload_xds(renderer, key, raw, max_dim);
}

Ui4AtlasSlot Ui4GpuBridge::resolve_horizon_sprite(Renderer* renderer, const shift::vfs::VirtualFileSystem& vfs,
                                                  std::string_view rel_path, uint32_t max_dim) {
  if (rel_path.empty()) return {};
  const std::string key = "__horizon_sprite::" + lower_ascii(rel_path);
  if (auto it = slots_.find(key); it != slots_.end()) return it->second;

  const std::string rel_orig = clean_texture_relpath(rel_path);
  const std::string rel_xds = replace_ext_xds(rel_orig);
  const std::string base_orig = basename_of(rel_orig);
  const std::string base_xds = replace_ext_xds(base_orig);

  static constexpr std::array<const char*, 3> kSpriteArchives = {
      "media/ui/textures/horizon.zip",
      "media/ui/textures.zip",
      "media/ui.zip",
  };
  std::vector<uint8_t> raw;
  bool ok = false;
  for (const char* avp : kSpriteArchives) {
    const auto* arc = get_cached_archive(vfs, avp);
    if (!arc) continue;
    std::string matched;
    if (!rel_orig.empty() && arc->has_member(rel_orig) && arc->read_member(rel_orig, raw, nullptr)) {
      ok = true;
    } else if (!rel_xds.empty() && arc->has_member(rel_xds) && arc->read_member(rel_xds, raw, nullptr)) {
      ok = true;
    } else if (!base_orig.empty() && arc->find_by_basename(base_orig, matched) &&
               arc->read_member(matched, raw, nullptr)) {
      ok = true;
    } else if (!base_xds.empty() && arc->find_by_basename(base_xds, matched) &&
               arc->read_member(matched, raw, nullptr)) {
      ok = true;
    }
    if (ok) break;
  }

  if (!ok) {
    ok = (!rel_orig.empty() && vfs.read_file(rel_orig, raw, nullptr)) ||
         (!rel_xds.empty() && vfs.read_file(rel_xds, raw, nullptr)) ||
         (!rel_xds.empty() && vfs.read_file("media/ui/textures/horizon/" + rel_xds, raw, nullptr)) ||
         (!rel_xds.empty() && vfs.read_file("media/ui/textures/" + rel_xds, raw, nullptr));
  }

  if (!ok) {
    slots_[key] = Ui4AtlasSlot{};
    return {};
  }
  return decode_and_upload_xds(renderer, key, raw, max_dim);
}

void Ui4GpuBridge::emit_to_ui_list(Renderer* renderer, const shift::vfs::VirtualFileSystem* vfs,
                                   std::string_view archive_vpath, std::span<const shift::ui::UiDrawCommand> cmds,
                                   float src_w, float src_h, float dst_x, float dst_y, float dst_w, float dst_h,
                                   ui::List& out_list) {
  const float sx = dst_w / std::max(1.0f, src_w);
  const float sy = dst_h / std::max(1.0f, src_h);
  std::vector<std::array<float, 4>> clip_stack;

  auto resolve_or_lookup = [&](std::string_view path) -> Ui4AtlasSlot {
    if (path.empty()) return {};
    if (vfs) return resolve_texture(renderer, *vfs, archive_vpath, path);
    return lookup_cached_slot(archive_vpath, path);
  };

  for (const auto& cmd : cmds) {
    if (cmd.kind == shift::ui::UiDrawKind::kClipPush) {
      float cx0 = dst_x + cmd.bounds[0] * sx;
      float cy0 = dst_y + cmd.bounds[1] * sy;
      float cx1 = dst_x + cmd.bounds[2] * sx;
      float cy1 = dst_y + cmd.bounds[3] * sy;
      if (cx1 < cx0) std::swap(cx0, cx1);
      if (cy1 < cy0) std::swap(cy0, cy1);
      if (!clip_stack.empty()) {
        const auto& p = clip_stack.back();
        cx0 = std::max(cx0, p[0]);
        cy0 = std::max(cy0, p[1]);
        cx1 = std::min(cx1, p[2]);
        cy1 = std::min(cy1, p[3]);
      }
      clip_stack.push_back({cx0, cy0, cx1, cy1});
      continue;
    }
    if (cmd.kind == shift::ui::UiDrawKind::kClipPop) {
      if (!clip_stack.empty()) clip_stack.pop_back();
      continue;
    }

    const uint32_t col = pack_rgba_f(cmd.color);
    if ((col >> 24) == 0) continue;

    float x0 = dst_x + cmd.bounds[0] * sx;
    float y0 = dst_y + cmd.bounds[1] * sy;
    float x1 = dst_x + cmd.bounds[2] * sx;
    float y1 = dst_y + cmd.bounds[3] * sy;
    if (x1 < x0) std::swap(x0, x1);
    if (y1 < y0) std::swap(y0, y1);
    if (x1 <= x0 + 0.5f || y1 <= y0 + 0.5f) continue;

    // Clamp to active clip rect (culling elements strictly outside the clip region).
    float nx0 = x0, ny0 = y0, nx1 = x1, ny1 = y1;
    if (!clip_stack.empty()) {
      const auto& cr = clip_stack.back();
      if (cr[2] <= cr[0] + 0.5f || cr[3] <= cr[1] + 0.5f) continue;
      nx0 = std::max(x0, cr[0]);
      ny0 = std::max(y0, cr[1]);
      nx1 = std::min(x1, cr[2]);
      ny1 = std::min(y1, cr[3]);
      if (nx1 <= nx0 + 0.5f || ny1 <= ny0 + 0.5f) continue;
    }

    auto clip_uv = [&](const std::array<float, 4>& uv) -> std::array<float, 4> {
      const float inv_w = 1.0f / std::max(1e-4f, x1 - x0);
      const float inv_h = 1.0f / std::max(1e-4f, y1 - y0);
      const float tx0 = std::clamp((nx0 - x0) * inv_w, 0.0f, 1.0f);
      const float tx1 = std::clamp((nx1 - x0) * inv_w, 0.0f, 1.0f);
      const float ty0 = std::clamp((ny0 - y0) * inv_h, 0.0f, 1.0f);
      const float ty1 = std::clamp((ny1 - y0) * inv_h, 0.0f, 1.0f);
      return {
          uv[0] + (uv[2] - uv[0]) * tx0,
          uv[1] + (uv[3] - uv[1]) * ty0,
          uv[0] + (uv[2] - uv[0]) * tx1,
          uv[1] + (uv[3] - uv[1]) * ty1,
      };
    };

    const uint32_t flags = (cmd.blend == shift::ui::UiBlendMode::kAdditive) ? ui::kUiFlagAdditive : 0u;

    if (cmd.kind == shift::ui::UiDrawKind::kQuad) {
      // Detect rotated / tilted quad from projected corners (TL, TR, BR, BL).
      bool is_rotated = false;
      float q_cx = 0.5f * (nx0 + nx1);
      float q_cy = 0.5f * (ny0 + ny1);
      float q_hw = 0.5f * (nx1 - nx0);
      float q_hh = 0.5f * (ny1 - ny0);
      float q_angle = 0.0f;
      {
        std::array<std::array<float, 2>, 4> qc{};
        for (size_t c = 0; c < 4; ++c) {
          qc[c] = {dst_x + cmd.quad_corners[c][0] * sx, dst_y + cmd.quad_corners[c][1] * sy};
        }
        const float ex = qc[1][0] - qc[0][0];
        const float ey = qc[1][1] - qc[0][1];
        const float fx = qc[3][0] - qc[0][0];
        const float fy = qc[3][1] - qc[0][1];
        const float w_edge = std::hypot(ex, ey);
        const float h_edge = std::hypot(fx, fy);
        if (w_edge > 0.5f && h_edge > 0.5f) {
          const float ang = std::atan2(ey, ex);
          if (std::fabs(ang) > 1e-3f) {
            is_rotated = true;
            q_cx = 0.25f * (qc[0][0] + qc[1][0] + qc[2][0] + qc[3][0]);
            q_cy = 0.25f * (qc[0][1] + qc[1][1] + qc[2][1] + qc[3][1]);
            q_hw = 0.5f * w_edge;
            q_hh = 0.5f * h_edge;
            q_angle = ang;
          }
        }
      }

      const Ui4AtlasSlot slot0 = resolve_or_lookup(cmd.tex0_path);
      if (slot0.valid) {
        if (!cmd.mask_path.empty()) {
          const Ui4AtlasSlot slot1 = resolve_or_lookup(cmd.mask_path);
          if (slot1.valid) {
            uint32_t mflags = flags;
            if (cmd.border_transparent) mflags |= ui::kMaskBorderTransparent;
            if (cmd.repeat_uv) mflags |= ui::kMaskRepeat;
            const std::array<float, 4> uv0_xf{cmd.uv_scale[0], cmd.uv_scale[1], cmd.uv_offset[0], cmd.uv_offset[1]};
            if (is_rotated) {
              out_list.image_masked_rotated(q_cx, q_cy, q_hw, q_hh, q_angle, slot0.uv, slot1.uv, col, uv0_xf, mflags);
            } else {
              out_list.image_masked(nx0, ny0, nx1, ny1, clip_uv(slot0.uv), clip_uv(slot1.uv), col, uv0_xf, mflags);
            }
            continue;
          }
        }
        if (is_rotated) {
          out_list.image_rotated(q_cx, q_cy, q_hw, q_hh, q_angle, slot0.uv, col, flags);
        } else {
          out_list.image(nx0, ny0, nx1, ny1, clip_uv(slot0.uv), col, 0.0f, flags);
        }
        continue;
      }

      // If the sprite explicitly requested a texture that could not be resolved, skip it rather than
      // drawing an opaque solid-colour placeholder box over gameplay.
      if (!cmd.tex0_path.empty()) {
        continue;
      }

      // Filter out untextured full-screen opaque placeholder/debug backdrop rectangles
      // (no texture, covers > 80% of canvas width & height, neutral grey/white/black)
      // so Anark UI4 overlays never obscure the 3D scene with giant grey boxes.
      {
        const float qw = is_rotated ? (2.0f * q_hw) : (nx1 - nx0);
        const float qh = is_rotated ? (2.0f * q_hh) : (ny1 - ny0);
        const bool covers_canvas = (qw >= dst_w * 0.80f && qh >= dst_h * 0.80f);
        const float cmax = std::max({cmd.color[0], cmd.color[1], cmd.color[2]});
        const float cmin = std::min({cmd.color[0], cmd.color[1], cmd.color[2]});
        const bool is_neutral = (cmax - cmin) <= 0.12f;
        if (covers_canvas && is_neutral && cmd.color[3] >= 0.75f) {
          continue;
        }
      }

      if (is_rotated) {
        out_list.turn(q_cx, q_cy, q_angle);
        out_list.rect(q_cx - q_hw, q_cy - q_hh, q_cx + q_hw, q_cy + q_hh, col);
        out_list.unturn();
      } else {
        out_list.rect(nx0, ny0, nx1, ny1, col);
      }
    } else if (cmd.kind == shift::ui::UiDrawKind::kPolygon) {
      // Only emit textured polygons (never draw debug wireframe outlines or opaque placeholder boxes).
      if (!cmd.tex0_path.empty()) {
        const Ui4AtlasSlot slot0 = resolve_or_lookup(cmd.tex0_path);
        if (slot0.valid) {
          out_list.image(nx0, ny0, nx1, ny1, clip_uv(slot0.uv), col, 0.0f, flags);
        }
      }
    } else if (cmd.kind == shift::ui::UiDrawKind::kText && !cmd.text.empty()) {
      ui::TextStyle ts{};
      ts.size = std::clamp(cmd.font_size * sy, 9.0f, 64.0f);
      ts.color = col;
      if (!cmd.font_name.empty()) {
        ts.font = ui::resolve_font_name(cmd.font_name);
      } else {
        const std::string nlo = lower_ascii(cmd.node_name);
        const bool is_heading = (cmd.font_size >= 26.0f) || (nlo.find("title") != std::string::npos) ||
                                (nlo.find("head") != std::string::npos);
        ts.font = is_heading ? ui::Font::kE : ui::Font::kB;
      }
      ts.align = cmd.horz_align == 1 ? ui::Align::kCenter : (cmd.horz_align == 2 ? ui::Align::kRight : ui::Align::kLeft);
      const float tx = cmd.horz_align == 1 ? 0.5f * (nx0 + nx1) : (cmd.horz_align == 2 ? nx1 : nx0);
      const float measured_h = std::max(ts.size, ui::List::measure_height(cmd.text, ts));
      float ty = ny0;
      if (cmd.vert_align == 1) {
        ty = ny0 + 0.5f * ((ny1 - ny0) - measured_h);
      } else if (cmd.vert_align == 2) {
        ty = ny1 - measured_h;
      }

      if (cmd.has_shadow) {
        std::array<float, 4> scol = cmd.shadow_color;
        if (scol[3] <= 0.001f) {
          scol = {0.0f, 0.0f, 0.0f, 0.72f * cmd.color[3]};
        } else {
          scol[3] *= cmd.color[3];
        }
        const uint32_t shadow_rgba = pack_rgba_f(scol);
        if ((shadow_rgba >> 24) > 0) {
          const bool has_off = (std::fabs(cmd.shadow_offset[0]) > 1e-4f || std::fabs(cmd.shadow_offset[1]) > 1e-4f);
          const float ox = has_off ? (cmd.shadow_offset[0] * sx) : (1.5f * sx);
          const float oy = has_off ? (cmd.shadow_offset[1] * sy) : (1.5f * sy);
          ui::TextStyle ss = ts;
          ss.color = shadow_rgba;
          out_list.text(tx + ox, ty + oy, cmd.text, ss);
        }
      }
      out_list.text(tx, ty, cmd.text, ts);
    }
  }
}

// ---- MultiGameUi4Host (FH2-29/30/31, FM3-34/35) ----

MultiGameUiScreen parse_multi_game_ui_screen(std::string_view name) {
  const std::string lo = lower_ascii(name);
  if (lo == "pause" || lo == "pausemenu" || lo == "pause_menu") return MultiGameUiScreen::kPause;
  if (lo == "map" || lo == "worldmap" || lo == "world_map" || lo == "roadtrip" || lo == "road_trip" ||
      lo == "season" || lo == "seasonplay" || lo == "career" || lo == "calendar" || lo == "map_or_season") {
    return MultiGameUiScreen::kMapOrSeason;
  }
  if (lo == "prerace" || lo == "pre_race" || lo == "pre-race" || lo == "event" || lo == "lobby" || lo == "grid") {
    return MultiGameUiScreen::kPreRace;
  }
  if (lo == "postrace" || lo == "post_race" || lo == "post-race" || lo == "results" || lo == "result" ||
      lo == "leaderboard") {
    return MultiGameUiScreen::kPostRace;
  }
  if (lo == "title" || lo == "pressstart" || lo == "press_start" || lo == "press-start" || lo == "boot" ||
      lo == "titlescreen" || lo == "title_screen") {
    return MultiGameUiScreen::kTitle;
  }
  if (lo == "loading" || lo == "load" || lo == "loadingscreen" || lo == "loading_screen") {
    return MultiGameUiScreen::kLoading;
  }
  if (lo == "controls" || lo == "controller" || lo == "gamma" || lo == "control" || lo == "keybinds" ||
      lo == "controls_gamma") {
    return MultiGameUiScreen::kControls;
  }
  return MultiGameUiScreen::kHud;
}

const char* multi_game_ui_screen_name(MultiGameUiScreen screen) {
  switch (screen) {
    case MultiGameUiScreen::kHud: return "hud";
    case MultiGameUiScreen::kPause: return "pause";
    case MultiGameUiScreen::kMapOrSeason: return "map_or_season";
    case MultiGameUiScreen::kPreRace: return "prerace";
    case MultiGameUiScreen::kPostRace: return "postrace";
    case MultiGameUiScreen::kTitle: return "title";
    case MultiGameUiScreen::kLoading: return "loading";
    case MultiGameUiScreen::kControls: return "controls";
  }
  return "hud";
}

bool is_fullscreen_overlay_screen(MultiGameUiScreen screen) {
  return screen == MultiGameUiScreen::kTitle || screen == MultiGameUiScreen::kLoading ||
         screen == MultiGameUiScreen::kControls;
}

namespace {

void parse_loading_tips_xml_into(std::string_view xml, std::vector<std::pair<std::string, std::string>>& out) {
  out.clear();
  if (xml.empty()) return;

  std::vector<fh1::UiLoadingTip> parsed;
  if (fh1::parse_loading_defs_xml(xml, parsed)) {
    out.reserve(parsed.size());
    for (auto& t : parsed) {
      if (!t.title_key.empty() || !t.message_key.empty()) {
        out.emplace_back(std::move(t.title_key), std::move(t.message_key));
      }
    }
    if (!out.empty()) return;
  }

  // Case-insensitive fallback for alternate LoadingDefs.xml tag/attribute casing.
  auto extract_attr_ci = [](std::string_view tag, std::string_view attr_lo) -> std::string {
    const std::string tag_lo = lower_ascii(tag);
    size_t pos = 0;
    while ((pos = tag_lo.find(attr_lo, pos)) != std::string::npos) {
      if (pos > 0 && std::isalnum(static_cast<unsigned char>(tag_lo[pos - 1]))) {
        pos += attr_lo.size();
        continue;
      }
      size_t i = pos + attr_lo.size();
      while (i < tag.size() && std::isspace(static_cast<unsigned char>(tag[i]))) ++i;
      if (i >= tag.size() || tag[i] != '=') {
        pos = i;
        continue;
      }
      ++i;
      while (i < tag.size() && std::isspace(static_cast<unsigned char>(tag[i]))) ++i;
      if (i >= tag.size() || (tag[i] != '"' && tag[i] != '\'')) return {};
      const char q = tag[i++];
      const size_t end = tag.find(q, i);
      if (end == std::string_view::npos) return {};
      return std::string(tag.substr(i, end - i));
    }
    return {};
  };

  size_t pos = 0;
  while (pos < xml.size()) {
    const size_t lt = xml.find('<', pos);
    if (lt == std::string_view::npos) break;
    if (xml.compare(lt, 4, "<!--") == 0) {
      const size_t cend = xml.find("-->", lt + 4);
      if (cend == std::string_view::npos) break;
      pos = cend + 3;
      continue;
    }
    const size_t gt = xml.find('>', lt + 1);
    if (gt == std::string_view::npos) break;
    const std::string_view tag = xml.substr(lt, gt - lt + 1);
    if (tag.size() >= 5 && lower_ascii(tag.substr(0, 4)) == "<tip" &&
        std::isspace(static_cast<unsigned char>(tag[4]))) {
      std::string ttl = extract_attr_ci(tag, "title");
      std::string msg = extract_attr_ci(tag, "message");
      if (!ttl.empty() || !msg.empty()) {
        out.emplace_back(std::move(ttl), std::move(msg));
      }
    }
    pos = gt + 1;
  }
}

}  // namespace

bool MultiGameUi4Host::init(const shift::vfs::VirtualFileSystem& vfs, std::string_view game_id, std::string* error) {
  vfs_ = &vfs;
  game_id_ = lower_ascii(game_id);
  last_cmds_.clear();
  last_cmd_count_ = 0;
  loading_tips_.clear();
  for (auto& s : slots_) {
    s = ScreenSlot{};
  }

  struct SceneCandidate {
    std::string stem;
    std::string archive_vpath;
    std::string fbf_path;
    std::string bsg_path;
    std::string bgf_path;
    bool from_archive = true;
  };

  std::vector<SceneCandidate> candidates;
  shift::vfs::StreamingZipArchive ui_zip;
  const bool have_ui_zip = ui_zip.open(vfs, "media/ui.zip", nullptr);

  // Parse Media/ui/LoadingDefs.xml (loose VFS first, then media/ui.zip fallback) for loading screen tip keys.
  {
    std::vector<uint8_t> loading_defs_bytes;
    bool have_defs = vfs.read_file("media/ui/LoadingDefs.xml", loading_defs_bytes, nullptr);
    if (!have_defs && have_ui_zip) {
      std::string matched;
      if (ui_zip.has_member("loadingdefs.xml")) {
        have_defs = ui_zip.read_member("loadingdefs.xml", loading_defs_bytes, nullptr);
      } else if (ui_zip.find_by_basename("loadingdefs.xml", matched)) {
        have_defs = ui_zip.read_member(matched, loading_defs_bytes, nullptr);
      }
    }
    if (have_defs && !loading_defs_bytes.empty()) {
      std::string_view xml(reinterpret_cast<const char*>(loading_defs_bytes.data()), loading_defs_bytes.size());
      parse_loading_tips_xml_into(xml, loading_tips_);
    }
  }

  auto collect_from_paths = [&](const std::vector<std::string>& paths, const std::string& archive_vpath,
                                bool from_archive) {
    std::unordered_map<std::string, std::array<std::string, 3>> grouped;
    for (const auto& p : paths) {
      int kind = -1;
      if (ends_with_ci(p, ".fbf")) kind = 0;
      else if (ends_with_ci(p, ".bsg")) kind = 1;
      else if (ends_with_ci(p, ".bgf")) kind = 2;
      if (kind < 0) continue;
      const std::string stem_key = lower_ascii(p.substr(0, p.size() - 4));
      grouped[stem_key][size_t(kind)] = p;
    }
    for (auto& [stem_key, files] : grouped) {
      if (files[0].empty() || files[1].empty()) continue;
      SceneCandidate c{};
      c.stem = stem_key;
      c.archive_vpath = archive_vpath;
      c.fbf_path = std::move(files[0]);
      c.bsg_path = std::move(files[1]);
      c.bgf_path = std::move(files[2]);
      c.from_archive = from_archive;
      candidates.push_back(std::move(c));
    }
  };

  if (have_ui_zip) {
    collect_from_paths(ui_zip.list_members(), "media/ui.zip", true);
  }
  // Always also check loose media/ui/ fallback files.
  const auto loose_files = vfs.list_files("media/ui");
  if (!loose_files.empty()) {
    collect_from_paths(loose_files, {}, false);
  }

  if (candidates.empty()) {
    if (error) *error = "no Anark UI4 scenes found in media/ui.zip or media/ui/";
    return false;
  }

  auto try_load_candidate = [&](const SceneCandidate& cand, std::unique_ptr<shift::ui::AnarkUiRuntime>& out_rt,
                                size_t& out_cmds) -> bool {
    std::vector<uint8_t> fbf, bsg, bgf;
    bool ok = false;
    if (cand.from_archive && have_ui_zip) {
      ok = ui_zip.read_member(cand.fbf_path, fbf, nullptr) && ui_zip.read_member(cand.bsg_path, bsg, nullptr);
      if (ok && !cand.bgf_path.empty()) {
        (void)ui_zip.read_member(cand.bgf_path, bgf, nullptr);
      }
    } else {
      ok = vfs.read_file(cand.fbf_path, fbf, nullptr) && vfs.read_file(cand.bsg_path, bsg, nullptr);
      if (ok && !cand.bgf_path.empty()) {
        (void)vfs.read_file(cand.bgf_path, bgf, nullptr);
      }
    }
    if (!ok) return false;

    auto rt = std::make_unique<shift::ui::AnarkUiRuntime>();
    if (!rt->load_scene_bytes(cand.stem, fbf, bsg, bgf, nullptr)) {
      return false;
    }
    rt->step(1.0f / 60.0f);
    shift::ui::UiCanvasFrame probe_frame{};
    probe_frame.width = 1280.0f;
    probe_frame.height = 720.0f;
    std::vector<shift::ui::UiDrawCommand> probe_cmds;
    rt->emit_draw_list(probe_frame, probe_cmds);
    out_cmds = probe_cmds.size();
    out_rt = std::move(rt);
    return true;
  };

  std::unordered_set<std::string> used_stems;
  for (size_t s_idx = 0; s_idx < kScreenCount; ++s_idx) {
    const MultiGameUiScreen scr = static_cast<MultiGameUiScreen>(s_idx);
    std::vector<std::pair<int, size_t>> ranked;
    for (size_t ci = 0; ci < candidates.size(); ++ci) {
      const int sc = score_scene_for_screen(candidates[ci].stem, game_id_, scr);
      if (sc > 0) ranked.emplace_back(sc, ci);
    }
    std::sort(ranked.begin(), ranked.end(), [&](const auto& a, const auto& b) {
      if (a.first != b.first) return a.first > b.first;
      return candidates[a.second].stem < candidates[b.second].stem;
    });

    std::unique_ptr<shift::ui::AnarkUiRuntime> fallback_rt;
    size_t fallback_ci = size_t(-1);
    size_t tried = 0;
    constexpr size_t kMaxProbePerScreen = 10;

    // Prefer unused scene stems first, then allow reuse only if nothing else matched.
    for (int pass = 0; pass < 2 && !slots_[s_idx].loaded; ++pass) {
      for (const auto& [score_val, ci] : ranked) {
        (void)score_val;
        const bool already_used = used_stems.find(candidates[ci].stem) != used_stems.end();
        if (pass == 0 && already_used) continue;
        if (pass == 1 && !already_used) continue;
        if (tried >= kMaxProbePerScreen) break;
        ++tried;

        std::unique_ptr<shift::ui::AnarkUiRuntime> rt;
        size_t cmd_count = 0;
        if (!try_load_candidate(candidates[ci], rt, cmd_count)) continue;

        if (cmd_count > 0) {
          slots_[s_idx].loaded = true;
          slots_[s_idx].archive_vpath = candidates[ci].archive_vpath;
          slots_[s_idx].scene_stem = candidates[ci].stem;
          slots_[s_idx].runtime = std::move(rt);
          used_stems.insert(candidates[ci].stem);
          break;
        }
        if (!fallback_rt) {
          fallback_rt = std::move(rt);
          fallback_ci = ci;
        }
      }
    }

    if (!slots_[s_idx].loaded && fallback_rt && fallback_ci < candidates.size()) {
      slots_[s_idx].loaded = true;
      slots_[s_idx].archive_vpath = candidates[fallback_ci].archive_vpath;
      slots_[s_idx].scene_stem = candidates[fallback_ci].stem;
      slots_[s_idx].runtime = std::move(fallback_rt);
      used_stems.insert(candidates[fallback_ci].stem);
    }
  }

  if (loaded_scene_count() == 0) {
    if (error) *error = "failed to load any matching disc UI4 scenes for " + game_id_;
    return false;
  }
  return true;
}

bool MultiGameUi4Host::has_disc_scene(MultiGameUiScreen s) const {
  const size_t idx = size_t(s);
  return idx < kScreenCount && slots_[idx].loaded && slots_[idx].runtime != nullptr;
}

std::string MultiGameUi4Host::scene_name(MultiGameUiScreen s) const {
  const size_t idx = size_t(s);
  if (idx >= kScreenCount || !slots_[idx].loaded) return {};
  return slots_[idx].scene_stem;
}

std::string MultiGameUi4Host::active_scene_name() const { return scene_name(active_screen_); }

size_t MultiGameUi4Host::loaded_scene_count() const {
  size_t count = 0;
  for (const auto& s : slots_) {
    if (s.loaded && s.runtime != nullptr) ++count;
  }
  return count;
}

void MultiGameUi4Host::cycle_screen() {
  active_screen_ = static_cast<MultiGameUiScreen>((uint8_t(active_screen_) + 1u) % uint8_t(kScreenCount));
}

std::pair<std::string, std::string> MultiGameUi4Host::loading_tip_keys(size_t index) const {
  if (loading_tips_.empty()) return {};
  return loading_tips_[index % loading_tips_.size()];
}

namespace {

std::string upper_ascii(std::string_view s) {
  std::string out(s);
  for (char& c : out) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
  return out;
}

std::string vm_string(const shift::ui::UiViewModel& vm, std::initializer_list<const char*> keys,
                      std::string_view fallback) {
  for (const char* k : keys) {
    if (auto it = vm.strings.find(k); it != vm.strings.end() && !it->second.empty()) {
      return it->second;
    }
  }
  return std::string(fallback);
}

float vm_number(const shift::ui::UiViewModel& vm, std::initializer_list<const char*> keys, float fallback) {
  for (const char* k : keys) {
    if (auto it = vm.numbers.find(k); it != vm.numbers.end() && std::isfinite(it->second)) {
      return it->second;
    }
  }
  return fallback;
}

size_t utf8_next_char(std::string_view s, size_t i) {
  if (i >= s.size()) return s.size();
  const unsigned char b = static_cast<unsigned char>(s[i]);
  size_t len = 1;
  if ((b & 0xE0u) == 0xC0u) len = 2;
  else if ((b & 0xF0u) == 0xE0u) len = 3;
  else if ((b & 0xF8u) == 0xF0u) len = 4;
  return std::min(s.size(), i + len);
}

std::vector<std::string> wrap_text_lines(std::string_view text, const ui::TextStyle& style, float max_width_px,
                                         size_t max_lines) {
  std::vector<std::string> lines;
  if (text.empty() || max_lines == 0u) return lines;
  const float limit = std::max(24.0f, max_width_px);

  auto push_line = [&](std::string line) {
    if (lines.size() < max_lines) {
      lines.push_back(std::move(line));
    }
  };

  size_t pos = 0;
  while (pos < text.size() && lines.size() < max_lines) {
    const size_t nl = text.find('\n', pos);
    const std::string_view para =
        (nl == std::string_view::npos) ? text.substr(pos) : text.substr(pos, nl - pos);
    pos = (nl == std::string_view::npos) ? text.size() : (nl + 1u);

    std::string current;
    size_t wpos = 0;
    while (wpos < para.size() && lines.size() < max_lines) {
      while (wpos < para.size() && (para[wpos] == ' ' || para[wpos] == '\t' || para[wpos] == '\r')) ++wpos;
      if (wpos >= para.size()) break;
      size_t wend = wpos;
      while (wend < para.size() && para[wend] != ' ' && para[wend] != '\t' && para[wend] != '\r') ++wend;
      const std::string_view word = para.substr(wpos, wend - wpos);
      wpos = wend;

      std::string cand = current.empty() ? std::string(word) : (current + " " + std::string(word));
      if (ui::List::measure(cand, style) <= limit) {
        current = std::move(cand);
        continue;
      }
      if (!current.empty()) {
        push_line(std::move(current));
        current.clear();
        if (lines.size() >= max_lines) break;
      }
      if (ui::List::measure(word, style) <= limit) {
        current = std::string(word);
      } else {
        // Hard-wrap long unbroken tokens cleanly along UTF-8 codepoint boundaries.
        std::string chunk;
        size_t ci = 0;
        while (ci < word.size() && lines.size() < max_lines) {
          const size_t nxt = utf8_next_char(word, ci);
          const std::string next_chunk = chunk + std::string(word.substr(ci, nxt - ci));
          if (!chunk.empty() && ui::List::measure(next_chunk, style) > limit) {
            push_line(std::move(chunk));
            chunk = std::string(word.substr(ci, nxt - ci));
          } else {
            chunk = next_chunk;
          }
          ci = nxt;
        }
        current = std::move(chunk);
      }
    }
    if (!current.empty() && lines.size() < max_lines) {
      push_line(std::move(current));
    }
  }
  return lines;
}

Ui4AtlasSlot resolve_overlay_logo(Renderer* renderer, Ui4GpuBridge& bridge, const shift::vfs::VirtualFileSystem* vfs,
                                  const shift::ui::UiViewModel& vm) {
  if (!vfs) return {};
  const std::string logo_key = vm_string(vm, {"logo_tex_id", "title_logo"}, "");
  if (!logo_key.empty()) {
    Ui4AtlasSlot slot = bridge.resolve_horizon_sprite(renderer, *vfs, logo_key, 512u);
    if (slot.valid) return slot;
    slot = bridge.resolve_texture(renderer, *vfs, "media/ui/textures/horizon.zip", logo_key, 512u);
    if (slot.valid) return slot;
  }
  return bridge.resolve_horizon_sprite(renderer, *vfs, "E3/LogoMedium.xds", 512u);
}

}  // namespace

void MultiGameUi4Host::render_title_screen(Renderer* renderer, Ui4GpuBridge& bridge, const shift::ui::UiViewModel& vm,
                                           uint32_t fb_w, uint32_t fb_h, ui::List& out_ui) {
  const float fw = float(std::max<uint32_t>(1u, fb_w));
  const float fh = float(std::max<uint32_t>(1u, fb_h));
  const float sc = std::min(fw / 1280.0f, fh / 720.0f);
  const float cx = fw * 0.5f;
  const float pulse = 0.5f + 0.5f * std::sin(map_anim_time_ * 3.2f);

  // Soft cinema vignette framing the live 3D Mediterranean backdrop.
  out_ui.fullscreen_band(0.0f, 0.0f, fw, 148.0f * sc, ui::rgba(8, 12, 20, 214), ui::rgba(8, 12, 20, 0));
  out_ui.fullscreen_band(0.0f, fh - 236.0f * sc, fw, fh, ui::rgba(8, 12, 20, 0), ui::rgba(8, 12, 20, 232));
  out_ui.fullscreen_band(0.0f, fh * 0.20f, fw, fh * 0.42f, ui::rgba(10, 14, 24, 18), ui::rgba(10, 14, 24, 88));
  out_ui.fullscreen_band(0.0f, fh * 0.42f, fw, fh * 0.62f, ui::rgba(10, 14, 24, 88), ui::rgba(10, 14, 24, 14));

  // Centered retail FORZA HORIZON 2 logo (.xds via bridge when available, crisp kE typography fallback).
  const Ui4AtlasSlot logo_slot = resolve_overlay_logo(renderer, bridge, vfs_, vm);
  float below_logo_y = fh * 0.43f;
  if (logo_slot.valid) {
    const float aspect = (logo_slot.h > 0u) ? (float(logo_slot.w) / float(logo_slot.h)) : 2.6f;
    float lh = 132.0f * sc;
    float lw = lh * aspect;
    const float max_lw = std::max(160.0f * sc, fw - 120.0f * sc);
    if (lw > max_lw) {
      lw = max_lw;
      lh = lw / std::max(0.25f, aspect);
    }
    const float ly0 = std::clamp(fh * 0.24f, 52.0f * sc, fh - 280.0f * sc);
    out_ui.image(cx - lw * 0.5f, ly0, cx + lw * 0.5f, ly0 + lh, logo_slot.uv, ui::rgba(255, 255, 255, 255));
    below_logo_y = ly0 + lh + 20.0f * sc;
  } else {
    const float title_y = std::clamp(fh * 0.28f, 76.0f * sc, fh - 280.0f * sc);
    ui::TextStyle over_st{};
    over_st.font = ui::Font::kD;
    over_st.size = 16.0f * sc;
    over_st.tracking = 0.22f;
    over_st.align = ui::Align::kCenter;
    over_st.color = ui::rgba(255, 198, 118, 240);
    out_ui.text(cx, title_y - 26.0f * sc, "PLAYGROUND GAMES  //  HORIZON FESTIVAL", over_st);

    const std::string hero_title = vm_string(vm, {"title_heading"}, "FORZA HORIZON 2");
    ui::TextStyle title_st{};
    title_st.font = ui::Font::kE;
    title_st.size = 52.0f * sc;
    title_st.align = ui::Align::kCenter;
    title_st.color = ui::rgba(255, 255, 255, 255);
    ui::TextStyle title_sh = title_st;
    title_sh.color = ui::rgba(0, 0, 0, 195);
    out_ui.text(cx + 2.5f * sc, title_y + 3.0f * sc, hero_title, title_sh);
    out_ui.text(cx, title_y, hero_title, title_st);

    const float rule_hw = std::min(210.0f * sc, fw * 0.32f);
    const float rule_y = title_y + 62.0f * sc;
    out_ui.rect(cx - rule_hw, rule_y, cx + rule_hw, rule_y + 3.0f * sc, ui::rgba(255, 122, 34, 245), 1.5f * sc,
                ui::rgba(244, 58, 98, 245));
    below_logo_y = rule_y + 18.0f * sc;
  }

  // Subtitle: SOUTHERN EUROPE FESTIVAL with flanking accent lines.
  {
    const std::string subtitle = vm_string(vm, {"title_subtitle"}, "SOUTHERN EUROPE FESTIVAL");
    ui::TextStyle sub_st{};
    sub_st.font = ui::Font::kD;
    sub_st.size = 17.0f * sc;
    sub_st.tracking = 0.08f;
    sub_st.align = ui::Align::kCenter;
    sub_st.color = ui::rgba(255, 228, 178, 248);
    ui::TextStyle sub_sh = sub_st;
    sub_sh.color = ui::rgba(0, 0, 0, 175);
    out_ui.text(cx + 1.5f * sc, below_logo_y + 1.5f * sc, subtitle, sub_sh);
    out_ui.text(cx, below_logo_y, subtitle, sub_st);

    const float sub_w = ui::List::measure(subtitle, sub_st);
    const float line_len = 56.0f * sc;
    const float gap = 16.0f * sc;
    const float ly = below_logo_y + 8.5f * sc;
    if (cx - sub_w * 0.5f - gap - line_len >= 40.0f * sc) {
      out_ui.rect(cx - sub_w * 0.5f - gap - line_len, ly, cx - sub_w * 0.5f - gap, ly + 1.8f * sc,
                  ui::rgba(255, 144, 56, 195));
      out_ui.rect(cx + sub_w * 0.5f + gap, ly, cx + sub_w * 0.5f + gap + line_len, ly + 1.8f * sc,
                  ui::rgba(255, 144, 56, 195));
    }
  }

  // Glowing sunset-orange [PRESS ENTER / A TO START] CTA pill.
  {
    const std::string cta_label = vm_string(vm, {"cta_text"}, "[PRESS ENTER / A TO START]");
    ui::TextStyle cta_st{};
    cta_st.font = ui::Font::kE;
    cta_st.size = 16.5f * sc;
    cta_st.align = ui::Align::kCenter;
    cta_st.color = ui::rgba(255, 255, 255, 255);

    const float cta_h = 46.0f * sc;
    const float cta_w = std::clamp(ui::List::measure(cta_label, cta_st) + 64.0f * sc, 320.0f * sc, fw - 96.0f * sc);
    const float cta_x0 = cx - cta_w * 0.5f;
    const float cta_x1 = cx + cta_w * 0.5f;
    const float cta_y0 = fh - 166.0f * sc;
    const float cta_y1 = cta_y0 + cta_h;
    const float rad = cta_h * 0.5f;

    out_ui.shadow(cta_x0, cta_y0, cta_x1, cta_y1, ui::rgba(255, 104, 28, uint8_t(110 + 70 * pulse)), rad, 14.0f * sc);
    out_ui.rect(cta_x0, cta_y0, cta_x1, cta_y1, ui::rgba(255, 132, 34, 248), rad, ui::rgba(232, 62, 42, 248));
    out_ui.frame(cta_x0, cta_y0, cta_x1, cta_y1, ui::rgba(255, 234, 192, uint8_t(188 + 64 * pulse)), 1.6f * sc, rad);

    ui::TextStyle cta_sh = cta_st;
    cta_sh.color = ui::rgba(0, 0, 0, 175);
    const float text_y = cta_y0 + 0.5f * (cta_h - cta_st.size);
    out_ui.text(cx + 1.2f * sc, text_y + 1.2f * sc, cta_label, cta_sh);
    out_ui.text(cx, text_y, cta_label, cta_st);
  }

  // Clean bottom edition bar.
  {
    const float bar_h = 48.0f * sc;
    const float bar_y0 = fh - bar_h;
    out_ui.fullscreen_band(0.0f, bar_y0, fw, fh, ui::rgba(10, 14, 22, 224), ui::rgba(8, 11, 18, 242));
    out_ui.rect(0.0f, bar_y0, fw, bar_y0 + 1.5f * sc, ui::rgba(255, 134, 52, 185));

    const std::string edition =
        vm_string(vm, {"edition_bar"}, "TITLE UPDATE V2  -  10 LOCALES  -  PRESS [ESC] FOR FESTIVAL MENU");
    ui::TextStyle ed_st{};
    ed_st.font = ui::Font::kB;
    ed_st.size = 12.5f * sc;
    ed_st.align = ui::Align::kCenter;
    ed_st.color = ui::rgba(214, 224, 238, 235);
    out_ui.text(cx, bar_y0 + 0.5f * (bar_h - ed_st.size), edition, ed_st);
  }
}

void MultiGameUi4Host::render_loading_screen(Renderer* renderer, Ui4GpuBridge& bridge, const shift::ui::UiViewModel& vm,
                                             uint32_t fb_w, uint32_t fb_h, ui::List& out_ui) {
  const float fw = float(std::max<uint32_t>(1u, fb_w));
  const float fh = float(std::max<uint32_t>(1u, fb_h));
  const float sc = std::min(fw / 1280.0f, fh / 720.0f);
  const float pad = 38.0f * sc;

  // Dark translucent vignette over the live Southern Europe horizon.
  out_ui.fullscreen_backdrop(0.0f, 0.0f, fw, fh, ui::rgba(8, 12, 20, 152));
  out_ui.fullscreen_band(0.0f, 0.0f, fw, 128.0f * sc, ui::rgba(7, 10, 18, 225), ui::rgba(7, 10, 18, 0));
  out_ui.fullscreen_band(0.0f, fh - 252.0f * sc, fw, fh, ui::rgba(7, 10, 18, 0), ui::rgba(7, 10, 18, 242));

  // Top-left FORZA HORIZON 2 badge.
  const Ui4AtlasSlot logo_slot = resolve_overlay_logo(renderer, bridge, vfs_, vm);
  if (logo_slot.valid) {
    const float aspect = (logo_slot.h > 0u) ? (float(logo_slot.w) / float(logo_slot.h)) : 2.6f;
    float lh = 44.0f * sc;
    float lw = std::min(256.0f * sc, lh * aspect);
    lh = lw / std::max(0.25f, aspect);
    out_ui.image(pad, 30.0f * sc, pad + lw, 30.0f * sc + lh, logo_slot.uv, ui::rgba(255, 255, 255, 255));
  } else {
    const float bx0 = pad;
    const float by0 = 30.0f * sc;
    const float bw = 252.0f * sc;
    const float bh = 42.0f * sc;
    out_ui.rect(bx0, by0, bx0 + bw, by0 + bh, ui::rgba(14, 19, 30, 226), 6.0f * sc);
    out_ui.rect(bx0, by0 + 2.0f * sc, bx0 + 4.5f * sc, by0 + bh - 2.0f * sc, ui::rgba(255, 118, 36, 250), 2.0f * sc);
    out_ui.frame(bx0, by0, bx0 + bw, by0 + bh, ui::rgba(255, 255, 255, 58), 1.2f * sc, 6.0f * sc);
    ui::TextStyle bst{};
    bst.font = ui::Font::kE;
    bst.size = 18.0f * sc;
    bst.color = ui::rgba(255, 255, 255, 255);
    out_ui.text(bx0 + 16.0f * sc, by0 + 12.0f * sc, "FORZA HORIZON 2", bst);
  }

  // Top-right destination header ("LOADING ANTHEM // SOUTHERN EUROPE").
  {
    std::string dest = vm_string(vm, {"loading_destination", "destination"}, "");
    if (dest.empty()) {
      const std::string track = vm_string(vm, {"track_name", "location"}, "ANTHEM");
      dest = "LOADING " + upper_ascii(track) + " // SOUTHERN EUROPE";
    }
    ui::TextStyle dst_st{};
    dst_st.font = ui::Font::kE;
    dst_st.size = 17.5f * sc;
    dst_st.align = ui::Align::kRight;
    dst_st.color = ui::rgba(255, 255, 255, 255);
    ui::TextStyle dst_sh = dst_st;
    dst_sh.color = ui::rgba(0, 0, 0, 185);
    out_ui.text(fw - pad + 1.5f * sc, 35.5f * sc, dest, dst_sh);
    out_ui.text(fw - pad, 34.0f * sc, dest, dst_st);

    const float dw = std::min(380.0f * sc, ui::List::measure(dest, dst_st));
    out_ui.rect(fw - pad - dw, 58.0f * sc, fw - pad, 60.5f * sc, ui::rgba(255, 122, 36, 238), 1.2f * sc);

    ui::TextStyle sub_st{};
    sub_st.font = ui::Font::kB;
    sub_st.size = 11.5f * sc;
    sub_st.align = ui::Align::kRight;
    sub_st.color = ui::rgba(190, 206, 226, 225);
    out_ui.text(fw - pad, 67.0f * sc, "HORIZON FESTIVAL ROAD TRIP  |  SOUTHERN EUROPE", sub_st);
  }

  // Bottom-left localized tip card.
  const float card_w = std::min(620.0f * sc, fw * 0.52f);
  const float card_h = 152.0f * sc;
  const float card_x0 = pad;
  const float card_x1 = card_x0 + card_w;
  const float card_y1 = fh - pad;
  const float card_y0 = card_y1 - card_h;
  {
    out_ui.shadow(card_x0, card_y0, card_x1, card_y1, ui::rgba(0, 0, 0, 175), 7.0f * sc, 14.0f * sc);
    out_ui.rect(card_x0, card_y0, card_x1, card_y1, ui::rgba(11, 16, 26, 226), 7.0f * sc, ui::rgba(16, 22, 34, 238));
    out_ui.rect(card_x0, card_y0 + 3.0f * sc, card_x0 + 4.5f * sc, card_y1 - 3.0f * sc,
                ui::rgba(255, 122, 36, 250), 2.0f * sc, ui::rgba(244, 58, 98, 250));
    out_ui.frame(card_x0, card_y0, card_x1, card_y1, ui::rgba(255, 255, 255, 62), 1.2f * sc, 7.0f * sc);

    const std::string tip_title = vm_string(vm, {"loading_tip_title"}, "HORIZON FESTIVAL TIP");
    const std::string tip_body = vm_string(
        vm, {"loading_tip_body"}, "DRIFT, JUMP, AND WEAVE THROUGH TRAFFIC TO BUILD YOUR SKILL CHAIN.");

    ui::TextStyle tt_st{};
    tt_st.font = ui::Font::kE;
    tt_st.size = 16.0f * sc;
    tt_st.color = ui::rgba(255, 192, 78, 255);
    out_ui.text(card_x0 + 20.0f * sc, card_y0 + 18.0f * sc, tip_title, tt_st);

    out_ui.rect(card_x0 + 20.0f * sc, card_y0 + 44.0f * sc, card_x1 - 20.0f * sc, card_y0 + 45.2f * sc,
                ui::rgba(255, 255, 255, 38));

    ui::TextStyle tb_st{};
    tb_st.font = ui::Font::kB;
    tb_st.size = 13.5f * sc;
    tb_st.color = ui::rgba(234, 240, 248, 245);
    const auto lines = wrap_text_lines(tip_body, tb_st, card_w - 42.0f * sc, 4u);
    float ty = card_y0 + 56.0f * sc;
    const float pitch = 20.5f * sc;
    for (const auto& ln : lines) {
      out_ui.text(card_x0 + 20.0f * sc, ty, ln, tb_st);
      ty += pitch;
    }
  }

  // Bottom-right animated sunset-orange progress bar with percentage.
  {
    const float max_pw = std::max(220.0f * sc, fw - (card_x1 + 32.0f * sc) - pad);
    const float prog_w = std::min(430.0f * sc, max_pw);
    const float px1 = fw - pad;
    const float px0 = px1 - prog_w;
    const float py1 = fh - pad;
    const float py0 = py1 - 96.0f * sc;

    float progress = vm_number(vm, {"loading_progress", "progress"}, -1.0f);
    if (progress < 0.0f) {
      progress = 0.15f + 0.83f * std::fmod(map_anim_time_ * 0.14f, 1.0f);
    }
    progress = std::clamp(progress, 0.0f, 1.0f);
    const int pct = std::clamp(int(std::lround(progress * 100.0f)), 0, 100);

    // Subtle radial spinner + status label.
    const float spin_cx = px0 + 11.0f * sc;
    const float spin_cy = py0 + 22.0f * sc;
    const float spin_r = 8.5f * sc;
    const float spin_a0 = std::fmod(map_anim_time_ * 4.5f, 6.2831853f);
    out_ui.arc(spin_cx, spin_cy, spin_r, 2.2f * sc, 0.0f, 6.2831853f, ui::rgba(255, 255, 255, 42), false);
    out_ui.arc(spin_cx, spin_cy, spin_r, 2.6f * sc, spin_a0, spin_a0 + 2.3f, ui::rgba(255, 134, 42, 250), true);

    ui::TextStyle lbl_st{};
    lbl_st.font = ui::Font::kD;
    lbl_st.size = 13.0f * sc;
    lbl_st.color = ui::rgba(220, 230, 244, 240);
    out_ui.text(px0 + 28.0f * sc, py0 + 16.0f * sc, "STREAMING WORLD", lbl_st);

    char pbuf[16];
    std::snprintf(pbuf, sizeof(pbuf), "%d%%", pct);
    ui::TextStyle pct_st{};
    pct_st.font = ui::Font::kE;
    pct_st.size = 28.0f * sc;
    pct_st.align = ui::Align::kRight;
    pct_st.color = ui::rgba(255, 255, 255, 255);
    out_ui.text(px1, py0 + 4.0f * sc, pbuf, pct_st);

    // Progress bar track + sunset-orange fill.
    const float bar_y0 = py0 + 44.0f * sc;
    const float bar_h = 11.0f * sc;
    const float bar_r = bar_h * 0.5f;
    out_ui.rect(px0, bar_y0, px1, bar_y0 + bar_h, ui::rgba(16, 22, 34, 230), bar_r);
    out_ui.frame(px0, bar_y0, px1, bar_y0 + bar_h, ui::rgba(255, 255, 255, 58), 1.0f * sc, bar_r);

    const float fill_w = std::max(bar_h, prog_w * progress);
    out_ui.rect(px0, bar_y0, px0 + fill_w, bar_y0 + bar_h, ui::rgba(255, 148, 42, 252), bar_r,
                ui::rgba(244, 62, 74, 252));
    if (fill_w > 18.0f * sc) {
      out_ui.rect(px0 + fill_w - 14.0f * sc, bar_y0 + 1.5f * sc, px0 + fill_w - 2.0f * sc,
                  bar_y0 + bar_h - 1.5f * sc, ui::rgba(255, 242, 212, 225), 3.0f * sc);
    }

    ui::TextStyle foot_st{};
    foot_st.font = ui::Font::kB;
    foot_st.size = 11.5f * sc;
    foot_st.align = ui::Align::kRight;
    foot_st.color = ui::rgba(176, 192, 212, 220);
    const std::string tip_meta =
        loading_tips_.empty() ? "PRESS [F2] TO CYCLE SCREENS"
                              : ("LOADING DEFS: " + std::to_string(loading_tips_.size()) + " TIPS READY");
    out_ui.text(px1, bar_y0 + 22.0f * sc, tip_meta, foot_st);
  }
}

void MultiGameUi4Host::render_controls_screen(Renderer* renderer, Ui4GpuBridge& bridge,
                                              const shift::ui::UiViewModel& vm, uint32_t fb_w, uint32_t fb_h,
                                              ui::List& out_ui) {
  const float fw = float(std::max<uint32_t>(1u, fb_w));
  const float fh = float(std::max<uint32_t>(1u, fb_h));
  const float sc = std::min(fw / 1280.0f, fh / 720.0f);

  // Dark translucent glass backdrop.
  out_ui.fullscreen_backdrop(0.0f, 0.0f, fw, fh, ui::rgba(8, 12, 20, 216));

  // Header & footer bars.
  const float header_h = 66.0f * sc;
  const float footer_h = 48.0f * sc;
  out_ui.fullscreen_band(0.0f, 0.0f, fw, header_h, ui::rgba(14, 19, 30, 238), ui::rgba(10, 14, 22, 220));
  out_ui.rect(0.0f, header_h - 2.5f * sc, fw, header_h, ui::rgba(255, 118, 36, 240), 0.0f,
              ui::rgba(244, 58, 98, 240));

  float hdr_x = 38.0f * sc;
  const Ui4AtlasSlot logo_slot = resolve_overlay_logo(renderer, bridge, vfs_, vm);
  if (logo_slot.valid) {
    const float lh = 34.0f * sc;
    const float lw = std::min(150.0f * sc, lh * ((logo_slot.h > 0u) ? (float(logo_slot.w) / float(logo_slot.h)) : 2.6f));
    out_ui.image(hdr_x, 0.5f * (header_h - lh), hdr_x + lw, 0.5f * (header_h + lh), logo_slot.uv,
                 ui::rgba(255, 255, 255, 255));
    hdr_x += lw + 18.0f * sc;
  }
  {
    ui::TextStyle hst{};
    hst.font = ui::Font::kE;
    hst.size = 20.0f * sc;
    hst.color = ui::rgba(255, 255, 255, 255);
    out_ui.text(hdr_x, 22.0f * sc, "CONTROLS & DISPLAY CALIBRATION", hst);
  }
  {
    ui::TextStyle rst{};
    rst.font = ui::Font::kD;
    rst.size = 13.0f * sc;
    rst.align = ui::Align::kRight;
    rst.color = ui::rgba(255, 208, 112, 245);
    out_ui.text(fw - 38.0f * sc, 25.5f * sc, "CONTROLLER LAYOUT  //  GAMMA", rst);
  }

  // Two balanced side-by-side glass panels.
  const float py0 = header_h + 24.0f * sc;
  const float py1 = fh - footer_h - 24.0f * sc;
  const float outer_m = 38.0f * sc;
  const float panel_gap = 26.0f * sc;
  const float inner_w = std::min(fw - 2.0f * outer_m, 1204.0f * sc);
  const float start_x = 0.5f * (fw - inner_w);
  const float left_w = inner_w * 0.54f;
  const float right_w = inner_w - left_w - panel_gap;
  const float lx0 = start_x;
  const float lx1 = lx0 + left_w;
  const float rx0 = lx1 + panel_gap;
  const float rx1 = rx0 + right_w;

  auto draw_glass_panel = [&](float x0, float y0, float x1, float y1, std::string_view title, uint32_t accent) {
    out_ui.shadow(x0, y0, x1, y1, ui::rgba(0, 0, 0, 175), 8.0f * sc, 14.0f * sc);
    out_ui.rect(x0, y0, x1, y1, ui::rgba(13, 18, 28, 228), 8.0f * sc, ui::rgba(18, 24, 38, 238));
    out_ui.rect(x0 + 2.0f * sc, y0, x1 - 2.0f * sc, y0 + 3.0f * sc, accent, 2.0f * sc);
    out_ui.frame(x0, y0, x1, y1, ui::rgba(255, 255, 255, 62), 1.2f * sc, 8.0f * sc);

    ui::TextStyle pst{};
    pst.font = ui::Font::kE;
    pst.size = 16.5f * sc;
    pst.color = ui::rgba(255, 255, 255, 255);
    out_ui.text(x0 + 20.0f * sc, y0 + 18.0f * sc, title, pst);
    out_ui.rect(x0 + 20.0f * sc, y0 + 46.0f * sc, x1 - 20.0f * sc, y0 + 47.2f * sc, ui::rgba(255, 255, 255, 42));
  };

  // Left Panel: CONTROLLER / KEYBOARD LAYOUT with crisp keycap pills.
  draw_glass_panel(lx0, py0, lx1, py1, "CONTROLLER / KEYBOARD LAYOUT", ui::rgba(255, 122, 36, 245));
  {
    const float key_pill_w = 114.0f * sc;
    const float pad_pill_w = 104.0f * sc;
    const float key_x1 = lx1 - 18.0f * sc;
    const float key_x0 = key_x1 - key_pill_w;
    const float pad_x1 = key_x0 - 14.0f * sc;
    const float pad_x0 = pad_x1 - pad_pill_w;

    ui::TextStyle col_st{};
    col_st.font = ui::Font::kD;
    col_st.size = 11.0f * sc;
    col_st.color = ui::rgba(255, 198, 96, 235);
    out_ui.text(lx0 + 22.0f * sc, py0 + 56.0f * sc, "ACTION", col_st);
    col_st.align = ui::Align::kCenter;
    out_ui.text(0.5f * (pad_x0 + pad_x1), py0 + 56.0f * sc, "GAMEPAD", col_st);
    out_ui.text(0.5f * (key_x0 + key_x1), py0 + 56.0f * sc, "KEYBOARD", col_st);

    struct ControlRow {
      const char* action;
      const char* gamepad;
      const char* keyboard;
    };
    static constexpr std::array<ControlRow, 10> kBindings = {{
        {"ACCELERATE", "RT", "W / UP"},
        {"BRAKE / REVERSE", "LT", "S / DOWN"},
        {"STEER", "LS", "A / D"},
        {"HANDBRAKE", "A", "SPACE"},
        {"REWIND", "Y", "R"},
        {"HEAD-TO-HEAD", "X", "H"},
        {"WORLD MAP", "BACK", "M"},
        {"PHOTO MODE", "D-PAD UP", "P"},
        {"CAMERA", "RB", "C"},
        {"HORIZON MENU", "START", "ESC"},
    }};

    const float list_y0 = py0 + 78.0f * sc;
    const float list_h = std::max(100.0f * sc, (py1 - 16.0f * sc) - list_y0);
    const float row_step = list_h / float(kBindings.size());
    const float row_h = std::max(24.0f * sc, row_step - 6.0f * sc);
    const float pill_h = std::min(25.0f * sc, row_h - 6.0f * sc);

    ui::TextStyle act_st{};
    act_st.font = ui::Font::kB;
    act_st.size = 13.0f * sc;
    act_st.color = ui::rgba(238, 244, 252, 248);

    ui::TextStyle pad_st{};
    pad_st.font = ui::Font::kD;
    pad_st.size = 11.0f * sc;
    pad_st.align = ui::Align::kCenter;
    pad_st.color = ui::rgba(255, 224, 168, 255);

    ui::TextStyle key_st = pad_st;
    key_st.color = ui::rgba(218, 236, 255, 255);

    for (size_t i = 0; i < kBindings.size(); ++i) {
      const float ry0 = list_y0 + float(i) * row_step;
      const float ry1 = ry0 + row_h;
      const uint32_t row_bg = (i % 2u == 0u) ? ui::rgba(255, 255, 255, 14) : ui::rgba(255, 255, 255, 6);
      out_ui.rect(lx0 + 16.0f * sc, ry0, lx1 - 16.0f * sc, ry1, row_bg, 5.0f * sc);
      out_ui.text(lx0 + 24.0f * sc, ry0 + 0.5f * (row_h - act_st.size), kBindings[i].action, act_st);

      const float py_top = ry0 + 0.5f * (row_h - pill_h);
      const float py_bot = py_top + pill_h;
      const float cap_ty = py_top + 0.5f * (pill_h - pad_st.size);

      // Gamepad keycap pill.
      out_ui.rect(pad_x0, py_top, pad_x1, py_bot, ui::rgba(44, 28, 20, 236), 5.0f * sc);
      out_ui.frame(pad_x0, py_top, pad_x1, py_bot, ui::rgba(255, 138, 52, 215), 1.1f * sc, 5.0f * sc);
      out_ui.text(0.5f * (pad_x0 + pad_x1), cap_ty, kBindings[i].gamepad, pad_st);

      // Keyboard keycap pill.
      out_ui.rect(key_x0, py_top, key_x1, py_bot, ui::rgba(22, 32, 48, 236), 5.0f * sc);
      out_ui.frame(key_x0, py_top, key_x1, py_bot, ui::rgba(116, 178, 236, 195), 1.1f * sc, 5.0f * sc);
      out_ui.text(0.5f * (key_x0 + key_x1), cap_ty, kBindings[i].keyboard, key_st);
    }
  }

  // Right Panel: DISPLAY & GAMMA CALIBRATION with 3-band Dark / Mid / Bright bar + live resolution readout.
  draw_glass_panel(rx0, py0, rx1, py1, "DISPLAY & GAMMA CALIBRATION", ui::rgba(66, 186, 255, 245));
  {
    const float gx0 = rx0 + 20.0f * sc;
    const float gx1 = rx1 - 20.0f * sc;
    const float gw = gx1 - gx0;

    ui::TextStyle sec_st{};
    sec_st.font = ui::Font::kD;
    sec_st.size = 12.0f * sc;
    sec_st.color = ui::rgba(255, 206, 112, 245);
    out_ui.text(gx0, py0 + 60.0f * sc, "3-BAND GAMMA REFERENCE BAR", sec_st);

    const float band_y0 = py0 + 84.0f * sc;
    const float band_h = 114.0f * sc;
    const float band_gap = 12.0f * sc;
    const float sw_w = (gw - 2.0f * band_gap) / 3.0f;

    struct GammaSwatch {
      const char* label;
      const char* level;
      uint32_t bg;
      uint32_t emblem_bg;
      uint32_t emblem_fg;
      uint32_t label_col;
    };
    static constexpr std::array<GammaSwatch, 3> kSwatches = {{
        {"DARK / SHADOW", "BARELY VISIBLE", ui::rgba(14, 15, 18, 255), ui::rgba(26, 28, 34, 255),
         ui::rgba(42, 46, 54, 255), ui::rgba(182, 194, 212, 235)},
        {"MIDTONE / 50%", "BALANCED", ui::rgba(116, 120, 128, 255), ui::rgba(148, 152, 160, 255),
         ui::rgba(214, 218, 226, 255), ui::rgba(244, 248, 255, 248)},
        {"BRIGHT / PEAK", "CRISP DETAIL", ui::rgba(232, 236, 242, 255), ui::rgba(210, 214, 222, 255),
         ui::rgba(176, 182, 194, 255), ui::rgba(24, 30, 42, 248)},
    }};

    for (size_t i = 0; i < kSwatches.size(); ++i) {
      const float sx0 = gx0 + float(i) * (sw_w + band_gap);
      const float sx1 = sx0 + sw_w;
      const float scx = 0.5f * (sx0 + sx1);
      const float scy = band_y0 + 46.0f * sc;
      out_ui.rect(sx0, band_y0, sx1, band_y0 + band_h, kSwatches[i].bg, 6.0f * sc);
      out_ui.frame(sx0, band_y0, sx1, band_y0 + band_h, ui::rgba(255, 255, 255, 72), 1.1f * sc, 6.0f * sc);

      out_ui.circle(scx, scy, 22.0f * sc, kSwatches[i].emblem_bg);
      ui::TextStyle h_st{};
      h_st.font = ui::Font::kE;
      h_st.size = 20.0f * sc;
      h_st.align = ui::Align::kCenter;
      h_st.color = kSwatches[i].emblem_fg;
      out_ui.text(scx, scy - 10.0f * sc, "H", h_st);

      ui::TextStyle sl_st{};
      sl_st.font = ui::Font::kD;
      sl_st.size = 10.0f * sc;
      sl_st.align = ui::Align::kCenter;
      sl_st.color = kSwatches[i].label_col;
      out_ui.text(scx, band_y0 + band_h - 32.0f * sc, kSwatches[i].label, sl_st);

      ui::TextStyle lv_st = sl_st;
      lv_st.font = ui::Font::kB;
      lv_st.size = 9.5f * sc;
      out_ui.text(scx, band_y0 + band_h - 18.0f * sc, kSwatches[i].level, lv_st);
    }

    // 8-step grayscale linearity ramp bar.
    const float ramp_y0 = band_y0 + band_h + 14.0f * sc;
    const float ramp_h = 14.0f * sc;
    constexpr int kSteps = 8;
    const float step_w = gw / float(kSteps);
    for (int i = 0; i < kSteps; ++i) {
      const uint8_t v = uint8_t(16 + i * 33);
      out_ui.rect(gx0 + float(i) * step_w, ramp_y0, gx0 + float(i + 1) * step_w, ramp_y0 + ramp_h,
                  ui::rgba(v, v, v, 255));
    }
    out_ui.frame(gx0, ramp_y0, gx1, ramp_y0 + ramp_h, ui::rgba(255, 255, 255, 62), 1.0f * sc);

    // Calibration note (wrapped cleanly).
    ui::TextStyle note_st{};
    note_st.font = ui::Font::kB;
    note_st.size = 12.0f * sc;
    note_st.color = ui::rgba(196, 210, 228, 232);
    const auto note_lines = wrap_text_lines(
        "ADJUST DISPLAY BRIGHTNESS UNTIL THE DARK EMBLEM IS BARELY VISIBLE AND THE BRIGHT EMBLEM REMAINS DISTINCT.",
        note_st, gw, 3u);
    float ny = ramp_y0 + ramp_h + 14.0f * sc;
    for (const auto& ln : note_lines) {
      out_ui.text(gx0, ny, ln, note_st);
      ny += 17.5f * sc;
    }

    // Live Resolution & Display Telemetry Readout Card.
    const float tel_y0 = std::max(ny + 12.0f * sc, py1 - 216.0f * sc);
    const float tel_y1 = py1 - 18.0f * sc;
    out_ui.rect(gx0, tel_y0, gx1, tel_y1, ui::rgba(10, 14, 22, 224), 6.0f * sc);
    out_ui.frame(gx0, tel_y0, gx1, tel_y1, ui::rgba(66, 186, 255, 118), 1.1f * sc, 6.0f * sc);

    ui::TextStyle th_st{};
    th_st.font = ui::Font::kD;
    th_st.size = 12.0f * sc;
    th_st.color = ui::rgba(132, 214, 255, 248);
    out_ui.text(gx0 + 16.0f * sc, tel_y0 + 14.0f * sc, "LIVE DISPLAY TELEMETRY", th_st);
    out_ui.rect(gx0 + 16.0f * sc, tel_y0 + 34.0f * sc, gx1 - 16.0f * sc, tel_y0 + 35.0f * sc,
                ui::rgba(255, 255, 255, 36));

    char res_buf[48];
    std::snprintf(res_buf, sizeof(res_buf), "%u x %u", fb_w, fb_h);
    char scale_buf[48];
    std::snprintf(scale_buf, sizeof(scale_buf), "%.2fx (%s)", double(sc), sc >= 1.5f ? "HiDPI" : "STANDARD");
    char aspect_buf[48];
    const float aspect = fw / fh;
    std::snprintf(aspect_buf, sizeof(aspect_buf), "%.2f:1", double(aspect));
    char gamma_buf[48];
    const float gamma_val = std::clamp(vm_number(vm, {"gamma", "display_gamma"}, 2.2f), 1.4f, 3.0f);
    std::snprintf(gamma_buf, sizeof(gamma_buf), "%.2f sRGB", double(gamma_val));
    const std::string scene_label =
        slots_[size_t(MultiGameUiScreen::kControls)].loaded
            ? upper_ascii(basename_of(slots_[size_t(MultiGameUiScreen::kControls)].scene_stem))
            : "GPU OVERLAY";

    const std::array<std::pair<const char*, std::string>, 5> rows = {{
        {"RESOLUTION", res_buf},
        {"UI SCALE", scale_buf},
        {"ASPECT RATIO", aspect_buf},
        {"TARGET GAMMA", gamma_buf},
        {"UI4 SCENE", scene_label},
    }};

    const float r_start = tel_y0 + 44.0f * sc;
    const float r_step = std::min(29.0f * sc, std::max(18.0f * sc, (tel_y1 - 10.0f * sc - r_start) / float(rows.size())));
    ui::TextStyle rk_st{};
    rk_st.font = ui::Font::kB;
    rk_st.size = 12.0f * sc;
    rk_st.color = ui::rgba(176, 192, 212, 232);
    ui::TextStyle rv_st{};
    rv_st.font = ui::Font::kD;
    rv_st.size = 12.5f * sc;
    rv_st.align = ui::Align::kRight;
    rv_st.color = ui::rgba(250, 252, 255, 255);

    for (size_t i = 0; i < rows.size(); ++i) {
      const float y = r_start + float(i) * r_step;
      out_ui.text(gx0 + 16.0f * sc, y, rows[i].first, rk_st);
      out_ui.text(gx1 - 16.0f * sc, y, rows[i].second, rv_st);
    }
  }

  // Bottom footer bar.
  {
    const float fy0 = fh - footer_h;
    out_ui.fullscreen_band(0.0f, fy0, fw, fh, ui::rgba(12, 16, 24, 236), ui::rgba(8, 12, 18, 244));
    out_ui.rect(0.0f, fy0, fw, fy0 + 1.5f * sc, ui::rgba(255, 255, 255, 56));

    ui::TextStyle fl_st{};
    fl_st.font = ui::Font::kB;
    fl_st.size = 12.0f * sc;
    fl_st.color = ui::rgba(208, 220, 236, 238);
    out_ui.text(38.0f * sc, fy0 + 17.5f * sc, "INPUT PROFILE: STANDARD  |  GAMEPAD + KEYBOARD ACTIVE", fl_st);

    ui::TextStyle fr_st = fl_st;
    fr_st.align = ui::Align::kRight;
    fr_st.color = ui::rgba(176, 192, 214, 228);
    out_ui.text(fw - 38.0f * sc, fy0 + 17.5f * sc, "[ESC] PAUSE   [M] WORLD MAP   [F2] CYCLE SCREEN", fr_st);
  }
}

bool MultiGameUi4Host::render_active(Renderer* renderer, Ui4GpuBridge& bridge, const shift::ui::UiViewModel& vm,
                                     float dt, uint32_t fb_w, uint32_t fb_h, ui::List& out_ui) {
  last_cmds_.clear();
  last_cmd_count_ = 0;
  map_anim_time_ += std::clamp(dt, 0.0f, 0.1f);

  // Fullscreen GPU overlay screens (FH2-29: Title / Press Start, Dynamic Loading, Controls & Gamma).
  if (is_fullscreen_overlay_screen(active_screen_)) {
    const size_t idx = size_t(active_screen_);
    if (idx < kScreenCount && slots_[idx].loaded && slots_[idx].runtime) {
      slots_[idx].runtime->bind_view_model(vm);
      apply_viewmodel_to_scene_nodes(*slots_[idx].runtime, vm);
      slots_[idx].runtime->step(std::clamp(dt, 0.0f, 0.1f));
      shift::ui::UiCanvasFrame frame{};
      frame.width = 1280.0f;
      frame.height = 720.0f;
      slots_[idx].runtime->emit_draw_list(frame, last_cmds_);
      last_cmd_count_ = last_cmds_.size();
    }
    if (active_screen_ == MultiGameUiScreen::kTitle) {
      render_title_screen(renderer, bridge, vm, fb_w, fb_h, out_ui);
    } else if (active_screen_ == MultiGameUiScreen::kLoading) {
      render_loading_screen(renderer, bridge, vm, fb_w, fb_h, out_ui);
    } else if (active_screen_ == MultiGameUiScreen::kControls) {
      render_controls_screen(renderer, bridge, vm, fb_w, fb_h, out_ui);
    }
    if (last_cmd_count_ == 0u) last_cmd_count_ = out_ui.items().size();
    return !out_ui.empty();
  }

  // Retail FH2 World Map (h_map) override when disc satellite map artwork is available.
  if (game_id_ == "fh2" && active_screen_ == MultiGameUiScreen::kMapOrSeason && vfs_ != nullptr) {
    const size_t map_idx = size_t(MultiGameUiScreen::kMapOrSeason);
    if (slots_[map_idx].loaded && slots_[map_idx].runtime) {
      slots_[map_idx].runtime->bind_view_model(vm);
      apply_viewmodel_to_scene_nodes(*slots_[map_idx].runtime, vm);
      slots_[map_idx].runtime->step(std::clamp(dt, 0.0f, 0.1f));
      shift::ui::UiCanvasFrame frame{};
      frame.width = 1280.0f;
      frame.height = 720.0f;
      slots_[map_idx].runtime->emit_draw_list(frame, last_cmds_);
      last_cmd_count_ = last_cmds_.size();
    }

    std::string_view active_hub;
    for (const char* k : {"hub", "location", "track_name"}) {
      if (auto hit = vm.strings.find(k); hit != vm.strings.end() && !hit->second.empty()) {
        active_hub = hit->second;
        break;
      }
    }
    float px = 0.0f;
    float pz = 0.0f;
    if (auto it = vm.numbers.find("player_x"); it != vm.numbers.end()) px = it->second;
    if (auto it = vm.numbers.find("player_z"); it != vm.numbers.end()) pz = it->second;

    if (render_fh2_world_map(renderer, bridge, active_hub, px, pz, vm, fb_w, fb_h, out_ui)) {
      if (last_cmd_count_ == 0u) last_cmd_count_ = out_ui.items().size();
      return true;
    }
  }

  const size_t idx = size_t(active_screen_);
  if (idx >= kScreenCount || !slots_[idx].loaded || !slots_[idx].runtime) {
    return false;
  }

  auto& slot = slots_[idx];
  slot.runtime->bind_view_model(vm);
  apply_viewmodel_to_scene_nodes(*slot.runtime, vm);
  slot.runtime->step(std::clamp(dt, 0.0f, 0.1f));

  shift::ui::UiCanvasFrame frame{};
  frame.width = 1280.0f;
  frame.height = 720.0f;
  slot.runtime->emit_draw_list(frame, last_cmds_);
  last_cmd_count_ = last_cmds_.size();
  if (last_cmds_.empty()) {
    return false;
  }

  const float fw = float(std::max<uint32_t>(1u, fb_w));
  const float fh = float(std::max<uint32_t>(1u, fb_h));
  const float scale = std::min(fw / 1280.0f, fh / 720.0f);
  const float dst_w = 1280.0f * scale;
  const float dst_h = 720.0f * scale;
  const float dst_x = 0.5f * (fw - dst_w);
  const float dst_y = 0.5f * (fh - dst_h);

  bridge.emit_to_ui_list(renderer, vfs_, slot.archive_vpath, last_cmds_, 1280.0f, 720.0f, dst_x, dst_y, dst_w, dst_h,
                         out_ui);
  return true;
}

bool MultiGameUi4Host::render_fh2_retail_tachometer(Renderer* renderer, Ui4GpuBridge& bridge, float rpm,
                                                    float redline_rpm, float speed_kmh, int gear, bool abs_active,
                                                    bool tcs_active, uint32_t fb_w, uint32_t fb_h, ui::List& out_ui) {
  if (!vfs_) return false;

  const Ui4AtlasSlot main_ring = bridge.resolve_horizon_sprite(renderer, *vfs_, "Hud/Dials/MainBackRing.xds", 256u);
  if (!main_ring.valid) return false;

  const Ui4AtlasSlot inner_ring =
      bridge.resolve_horizon_sprite(renderer, *vfs_, "Hud/Dials/MainBackRing_Inner.xds", 256u);
  const Ui4AtlasSlot redline_ring = bridge.resolve_horizon_sprite(renderer, *vfs_, "Hud/Dials/Redline.xds", 256u);
  const Ui4AtlasSlot center_ring = bridge.resolve_horizon_sprite(renderer, *vfs_, "Hud/Dials/CenterRing.xds", 128u);
  const Ui4AtlasSlot needle_slot = bridge.resolve_horizon_sprite(renderer, *vfs_, "Hud/Dials/Needle.xds", 256u);
  const Ui4AtlasSlot abs_on = bridge.resolve_horizon_sprite(renderer, *vfs_, "Hud/Dials/ABSOn.xds", 64u);
  const Ui4AtlasSlot abs_off = bridge.resolve_horizon_sprite(renderer, *vfs_, "Hud/Dials/ABSOff.xds", 64u);

  const float fw = float(std::max<uint32_t>(1u, fb_w));
  const float fh = float(std::max<uint32_t>(1u, fb_h));
  const float sc = std::min(fw / 1280.0f, fh / 720.0f);

  // Bottom-right safe-zone analog dial placement (1280x720 logical scaled cleanly to HiDPI).
  const float dial_r = 112.0f * sc;
  const float cx = fw - (48.0f * sc) - dial_r;
  const float cy = fh - (38.0f * sc) - dial_r;

  const float safe_redline = std::max(1500.0f, redline_rpm);
  const float max_rpm = safe_redline * 1.12f;
  const float rpm_norm = std::clamp(rpm / max_rpm, 0.0f, 1.0f);
  const float red_norm = std::clamp(safe_redline / max_rpm, 0.72f, 0.94f);
  const bool in_redline = rpm >= safe_redline * 0.94f;

  constexpr float kDegToRad = 3.14159265358979323846f / 180.0f;
  const float a_start = -130.0f * kDegToRad;
  const float a_end = 115.0f * kDegToRad;
  const float a_red = a_start + (a_end - a_start) * red_norm;
  const float a_cur = a_start + (a_end - a_start) * rpm_norm;

  // Soft translucent dark dial backing for contrast over sunlit Mediterranean roads.
  out_ui.circle(cx, cy, dial_r * 1.01f, ui::rgba(10, 14, 22, 168));

  // Authentic disc dial rings.
  out_ui.image(cx - dial_r, cy - dial_r, cx + dial_r, cy + dial_r, main_ring.uv, ui::rgba(255, 255, 255, 245));
  if (inner_ring.valid) {
    const float ir = dial_r * 0.88f;
    out_ui.image(cx - ir, cy - ir, cx + ir, cy + ir, inner_ring.uv, ui::rgba(255, 255, 255, 225));
  }
  if (redline_ring.valid) {
    const float rr = dial_r * 0.96f;
    out_ui.image(cx - rr, cy - rr, cx + rr, cy + rr, redline_ring.uv, ui::rgba(255, 255, 255, 245));
  }

  // RPM tick arc & glowing Horizon sweep up to current RPM.
  const float arc_r = dial_r * 0.77f;
  out_ui.arc(cx, cy, arc_r, 5.0f * sc, a_start, a_end, ui::rgba(255, 255, 255, 36), true);
  out_ui.arc(cx, cy, arc_r, 5.5f * sc, a_red, a_end, ui::rgba(242, 42, 68, 205), true);
  if (rpm_norm > 0.008f) {
    const uint32_t glow_col = in_redline ? ui::rgba(255, 48, 72, 110) : ui::rgba(255, 118, 48, 95);
    const uint32_t sweep_col = in_redline ? ui::rgba(255, 58, 78, 245) : ui::rgba(255, 246, 232, 235);
    out_ui.arc(cx, cy, arc_r, 10.0f * sc, a_start, a_cur, glow_col, false);
    out_ui.arc(cx, cy, arc_r, 4.5f * sc, a_start, a_cur, sweep_col, true);
  }

  // Crisp perimeter major RPM tick marks.
  constexpr int kTicks = 9;
  for (int i = 0; i < kTicks; ++i) {
    const float f = float(i) / float(kTicks - 1);
    const float ang = a_start + (a_end - a_start) * f;
    const float s = std::sin(ang);
    const float c = std::cos(ang);
    const float r0 = dial_r * 0.67f;
    const float r1 = dial_r * 0.83f;
    const uint32_t tcol = (f >= red_norm) ? ui::rgba(255, 62, 78, 225) : ui::rgba(235, 242, 250, 175);
    out_ui.line(cx + s * r0, cy - c * r0, cx + s * r1, cy - c * r1, 1.8f * sc, tcol);
  }

  // Crisp glowing Horizon tapered needle (cleanly bounded inside dial ring, zero unclipped square edges).
  {
    const float s = std::sin(a_cur);
    const float c = std::cos(a_cur);
    const float tip_r = dial_r * 0.80f;
    const float tail_r = dial_r * 0.14f;
    const float x0 = cx - s * tail_r;
    const float y0 = cy + c * tail_r;
    const float x1 = cx + s * tip_r;
    const float y1 = cy - c * tip_r;
    out_ui.line(x0, y0, x1, y1, 7.5f * sc, in_redline ? ui::rgba(255, 36, 62, 105) : ui::rgba(255, 86, 48, 88));
    out_ui.line(x0, y0, x1, y1, 3.2f * sc, in_redline ? ui::rgba(255, 52, 72, 255) : ui::rgba(255, 82, 46, 255));
    out_ui.line(cx + s * (dial_r * 0.28f), cy - c * (dial_r * 0.28f), x1, y1, 1.4f * sc, ui::rgba(255, 242, 232, 235));
  }

  // Dark inner dial readout disc + subtle authentic CenterRing.xds halo so digits never collide with ring artwork.
  out_ui.circle(cx, cy, dial_r * 0.44f, ui::rgba(11, 15, 23, 218));
  if (center_ring.valid) {
    const float cr = dial_r * 0.48f;
    out_ui.image(cx - cr, cy - cr, cx + cr, cy + cr, center_ring.uv, ui::rgba(255, 255, 255, 165));
  }

  // Prominent Gear readout (upper center) & Speed + KM/H readout (lower center) cleanly framed inside inner disc.
  char gbuf[8];
  if (gear < 0) std::snprintf(gbuf, sizeof(gbuf), "R");
  else if (gear == 0) std::snprintf(gbuf, sizeof(gbuf), "N");
  else std::snprintf(gbuf, sizeof(gbuf), "%d", std::clamp(gear, 1, 8));

  const float gear_box_w = 34.0f * sc;
  const float gear_box_h = 28.0f * sc;
  const float gear_y0 = cy - dial_r * 0.44f;
  out_ui.rect(cx - gear_box_w * 0.5f, gear_y0, cx + gear_box_w * 0.5f, gear_y0 + gear_box_h,
              ui::rgba(18, 22, 32, 235), 5.0f * sc);
  out_ui.frame(cx - gear_box_w * 0.5f, gear_y0, cx + gear_box_w * 0.5f, gear_y0 + gear_box_h,
               in_redline ? ui::rgba(255, 62, 78, 245) : ui::rgba(255, 134, 52, 230), 1.5f * sc, 5.0f * sc);

  ui::TextStyle gear_st{};
  gear_st.font = ui::Font::kE;
  gear_st.size = 21.0f * sc;
  gear_st.align = ui::Align::kCenter;
  gear_st.color = in_redline ? ui::rgba(255, 76, 88, 255) : ui::rgba(255, 255, 255, 255);
  out_ui.text(cx, gear_y0 + 3.5f * sc, gbuf, gear_st);

  char sbuf[16];
  std::snprintf(sbuf, sizeof(sbuf), "%.0f", std::max(0.0f, speed_kmh));
  const float spd_y = cy - 4.0f * sc;
  ui::TextStyle spd_st{};
  spd_st.font = ui::Font::kD;
  spd_st.size = 32.0f * sc;
  spd_st.align = ui::Align::kCenter;
  spd_st.color = ui::rgba(250, 252, 255, 255);
  {
    ui::TextStyle sh = spd_st;
    sh.color = ui::rgba(0, 0, 0, 195);
    out_ui.text(cx + 1.4f * sc, spd_y + 1.4f * sc, sbuf, sh);
    out_ui.text(cx, spd_y, sbuf, spd_st);
  }

  ui::TextStyle unit_st{};
  unit_st.font = ui::Font::kB;
  unit_st.size = 11.0f * sc;
  unit_st.align = ui::Align::kCenter;
  unit_st.color = ui::rgba(196, 212, 232, 235);
  out_ui.text(cx, spd_y + 33.0f * sc, "KM/H", unit_st);

  // Unified sleek ABS / TCS indicator strip neatly docked at bottom-left of dial.
  const float strip_w = 88.0f * sc;
  const float strip_h = 22.0f * sc;
  const float strip_x0 = cx - dial_r - strip_w - 8.0f * sc;
  const float strip_y0 = cy + dial_r - strip_h - 6.0f * sc;
  out_ui.rect(strip_x0, strip_y0, strip_x0 + strip_w, strip_y0 + strip_h, ui::rgba(14, 18, 26, 212), 5.0f * sc);
  out_ui.frame(strip_x0, strip_y0, strip_x0 + strip_w, strip_y0 + strip_h, ui::rgba(255, 255, 255, 42), 1.0f * sc,
               5.0f * sc);

  const float half_w = strip_w * 0.5f;
  const Ui4AtlasSlot& abs_sprite = abs_active ? abs_on : abs_off;
  if (abs_sprite.valid) {
    out_ui.image(strip_x0 + 4.0f * sc, strip_y0 + 3.0f * sc, strip_x0 + half_w - 3.0f * sc, strip_y0 + strip_h - 3.0f * sc,
                 abs_sprite.uv, ui::rgba(255, 255, 255, abs_active ? 250 : 180));
  } else {
    ui::TextStyle ist{};
    ist.font = ui::Font::kD;
    ist.size = 11.0f * sc;
    ist.align = ui::Align::kCenter;
    ist.color = abs_active ? ui::rgba(255, 192, 56, 255) : ui::rgba(135, 150, 170, 170);
    out_ui.text(strip_x0 + half_w * 0.5f, strip_y0 + 5.0f * sc, "ABS", ist);
  }
  out_ui.rect(strip_x0 + half_w - 0.5f * sc, strip_y0 + 4.0f * sc, strip_x0 + half_w + 0.5f * sc,
              strip_y0 + strip_h - 4.0f * sc, ui::rgba(255, 255, 255, 38));
  {
    ui::TextStyle tst{};
    tst.font = ui::Font::kD;
    tst.size = 11.0f * sc;
    tst.align = ui::Align::kCenter;
    tst.color = tcs_active ? ui::rgba(255, 192, 56, 255) : ui::rgba(135, 150, 170, 170);
    out_ui.text(strip_x0 + half_w + half_w * 0.5f, strip_y0 + 5.0f * sc, "TCS", tst);
  }

  (void)needle_slot;
  return true;
}

namespace {

// Southern Europe (Anthem) world bounds from retail MapProfileFullscreen.xml:
// <Tiles horizontal="5" vertical="3"/>, <Size value="12000"/>, <Offset x="-7000" y="0" z="-11000"/>
// matching the 5x3 Horizon.zip high-res tile grid aspect ratio (5120x3072 = 5:3):
//   west = -7000, width = 12000 * (5 / 3) = 20000 (east = +13000)
//   south = -11000, height = 12000 (north = -11000 + 12000 = +1000)
constexpr double kFh2MapWest = -7000.0;
constexpr double kFh2MapWidth = 20000.0;   // east = +13000.0
constexpr double kFh2MapNorth = 1000.0;    // south = -11000.0
constexpr double kFh2MapHeight = 12000.0;  // 20000 / 12000 == 5/3

struct Fh2MapHubInfo {
  const char* name;
  const char* region;
  const char* status;
  double wx;
  double wz;
  bool is_festival;
};

// Authentic Southern Europe (French Riviera / Provence -> Italian Riviera / Tuscany) 6 FH2 hubs,
// using their real Anthem world coordinates projected through fh2_map_world_to_uv().
constexpr std::array<Fh2MapHubInfo, 6> kFh2MapHubs = {{
    {"Sisteron", "PROVENCE ALPS", "CHAMPIONSHIP HUB - 4 STAGES", -4150.0, -1727.4, false},
    {"Saint-Martin", "FRENCH RIVIERA", "ROAD TRIP HUB - 4 STAGES", 1965.0, -3075.0, false},
    {"Nice", "COTE D'AZUR", "CHAMPIONSHIP HUB - 4 STAGES", -344.9, -5813.2, false},
    {"Castelletto", "ITALIAN RIVIERA", "HORIZON FESTIVAL - 6 EVENTS", 9544.5, -7944.3, true},
    {"San Giovanni", "SAN GIOVANNI HILLS", "CHAMPIONSHIP HUB - 4 STAGES", 5221.8, -3423.0, false},
    {"Montellino", "TUSCAN HILLS", "CHAMPIONSHIP HUB - 4 STAGES", 8845.0, -2810.0, false},
}};

bool clip_segment_to_rect(float& x0, float& y0, float& x1, float& y1,
                          float rx0, float ry0, float rx1, float ry1) {
  const float dx = x1 - x0;
  const float dy = y1 - y0;
  float t0 = 0.0f;
  float t1 = 1.0f;
  auto clip = [&](float p, float q) -> bool {
    if (std::fabs(p) < 1e-6f) return q >= 0.0f;
    const float r = q / p;
    if (p < 0.0f) {
      if (r > t1) return false;
      if (r > t0) t0 = r;
    } else {
      if (r < t0) return false;
      if (r < t1) t1 = r;
    }
    return true;
  };
  if (!clip(-dx, x0 - rx0) || !clip(dx, rx1 - x0) || !clip(-dy, y0 - ry0) || !clip(dy, ry1 - y0)) {
    return false;
  }
  const float nx0 = x0 + t0 * dx;
  const float ny0 = y0 + t0 * dy;
  const float nx1 = x0 + t1 * dx;
  const float ny1 = y0 + t1 * dy;
  x0 = nx0;
  y0 = ny0;
  x1 = nx1;
  y1 = ny1;
  return true;
}

std::string format_grouped_credits(int64_t value) {
  const int64_t clamped = std::max<int64_t>(0, value);
  const std::string digits = std::to_string(clamped);
  std::string out;
  out.reserve(digits.size() + digits.size() / 3u);
  for (size_t i = 0; i < digits.size(); ++i) {
    if (i > 0 && ((digits.size() - i) % 3u) == 0u) out.push_back(',');
    out.push_back(digits[i]);
  }
  return out;
}

}  // namespace

bool fh2_map_world_to_uv(double wx, double wz, float& out_u, float& out_v) {
  if (!std::isfinite(wx) || !std::isfinite(wz)) return false;
  out_u = float((wx - kFh2MapWest) / kFh2MapWidth);
  out_v = float((kFh2MapNorth - wz) / kFh2MapHeight);
  return true;
}

bool fh2_map_uv_to_world(float u, float v, double& out_wx, double& out_wz) {
  if (!std::isfinite(u) || !std::isfinite(v)) return false;
  out_wx = kFh2MapWest + double(u) * kFh2MapWidth;
  out_wz = kFh2MapNorth - double(v) * kFh2MapHeight;
  return true;
}

const char* MultiGameUi4Host::fh2_map_hub_name(int idx) {
  constexpr int kCount = int(kFh2MapHubs.size());
  int norm = idx % kCount;
  if (norm < 0) norm += kCount;
  return kFh2MapHubs[size_t(norm)].name;
}

void MultiGameUi4Host::fh2_map_select_delta(int delta) {
  constexpr int kCount = int(kFh2MapHubs.size());
  int next = (fh2_map_state_.selected_hub_idx + delta) % kCount;
  if (next < 0) next += kCount;
  fh2_map_state_.selected_hub_idx = next;
}

void MultiGameUi4Host::fh2_map_zoom_delta(float dz) {
  fh2_map_state_.zoom = std::clamp(fh2_map_state_.zoom + dz, 1.0f, 2.6f);
}

void MultiGameUi4Host::fh2_map_pan_delta(float du, float dv) {
  fh2_map_state_.pan_u = std::clamp(fh2_map_state_.pan_u + du, -0.35f, 0.35f);
  fh2_map_state_.pan_v = std::clamp(fh2_map_state_.pan_v + dv, -0.35f, 0.35f);
}

bool MultiGameUi4Host::render_fh2_world_map(Renderer* renderer, Ui4GpuBridge& bridge, std::string_view active_hub,
                                            float player_x, float player_z, const shift::ui::UiViewModel& vm,
                                            uint32_t fb_w, uint32_t fb_h, ui::List& out_ui) {
  if (!vfs_) return false;

  const Ui4AtlasSlot map_slot = bridge.resolve_horizon_sprite(renderer, *vfs_, "Map/background/low-0-0.xds", 1024u);
  if (!map_slot.valid) return false;

  const Ui4AtlasSlot festival_icon =
      bridge.resolve_horizon_sprite(renderer, *vfs_, "Kitparts/FestivalMapIcon.xds", 96u);
  const Ui4AtlasSlot map_pin = bridge.resolve_horizon_sprite(renderer, *vfs_, "DirtMasks/MapPin.xds", 64u);
  const Ui4AtlasSlot logo_slot = bridge.resolve_horizon_sprite(renderer, *vfs_, "E3/LogoMedium.xds", 256u);
  (void)festival_icon;
  (void)map_pin;

  const float fw = float(std::max<uint32_t>(1u, fb_w));
  const float fh = float(std::max<uint32_t>(1u, fb_h));
  const float sc = std::min(fw / 1280.0f, fh / 720.0f);

  // Full-screen translucent dark Horizon backdrop.
  out_ui.fullscreen_backdrop(0.0f, 0.0f, fw, fh, ui::rgba(9, 13, 21, 232));

  // Header & Footer retail Horizon bars.
  const float header_h = 66.0f * sc;
  const float footer_h = 62.0f * sc;
  out_ui.rect(0.0f, 0.0f, fw, header_h, ui::rgba(14, 19, 30, 238), 0.0f, ui::rgba(10, 14, 22, 210));
  out_ui.rect(0.0f, header_h - 2.5f * sc, fw, header_h, ui::rgba(244, 62, 98, 235));

  // Compute aspect-preserving viewport for low-0-0.xds satellite map.
  const float pad_x = 34.0f * sc;
  const float pad_y = 18.0f * sc;
  const float avail_w = std::max(64.0f, fw - 2.0f * pad_x);
  const float avail_h = std::max(64.0f, fh - header_h - footer_h - 2.0f * pad_y);
  const float map_aspect = (map_slot.h > 0u) ? (float(map_slot.w) / float(map_slot.h)) : 1.0f;
  float mv_w = avail_w;
  float mv_h = mv_w / std::max(0.25f, map_aspect);
  if (mv_h > avail_h) {
    mv_h = avail_h;
    mv_w = mv_h * map_aspect;
  }
  const float mx0 = 0.5f * (fw - mv_w);
  const float my0 = header_h + pad_y + 0.5f * (avail_h - mv_h);
  const float mx1 = mx0 + mv_w;
  const float my1 = my0 + mv_h;

  // Match active player hub (default to Castelletto / Festival Hub when unspecified or Anthem).
  size_t active_idx = 3u;
  const std::string hub_lo = lower_ascii(active_hub);
  if (!hub_lo.empty()) {
    for (size_t i = 0; i < kFh2MapHubs.size(); ++i) {
      const std::string hname = lower_ascii(kFh2MapHubs[i].name);
      if (hub_lo.find(hname) != std::string::npos || hname.find(hub_lo) != std::string::npos) {
        active_idx = i;
        break;
      }
    }
  }

  // Normalize interactive map state (selected destination hub, zoom, pan).
  int raw_sel = fh2_map_state_.selected_hub_idx % int(kFh2MapHubs.size());
  if (raw_sel < 0) raw_sel += int(kFh2MapHubs.size());
  const size_t selected_idx = size_t(raw_sel);
  const float zoom = std::clamp(fh2_map_state_.zoom, 1.0f, 2.6f);
  const float pan_u = std::clamp(fh2_map_state_.pan_u, -0.35f, 0.35f);
  const float pan_v = std::clamp(fh2_map_state_.pan_v, -0.35f, 0.35f);
  const int filter_mode = fh2_map_state_.filter_mode;

  // Compute calibrated UV for each hub using the shared Anthem world-to-UV projection.
  std::array<std::array<float, 2>, 6> hub_uv{};
  for (size_t i = 0; i < kFh2MapHubs.size(); ++i) {
    float hu = 0.5f, hv = 0.5f;
    (void)fh2_map_world_to_uv(kFh2MapHubs[i].wx, kFh2MapHubs[i].wz, hu, hv);
    hub_uv[i] = {std::clamp(hu, 0.02f, 0.98f), std::clamp(hv, 0.02f, 0.98f)};
  }

  // Aspect-preserving UV crop window centered on selected destination hub + pan offset, clamped cleanly to [0..1].
  const float half_u = 0.5f / zoom;
  const float half_v = 0.5f / zoom;
  const float center_u = std::clamp(hub_uv[selected_idx][0] + pan_u, half_u, 1.0f - half_u);
  const float center_v = std::clamp(hub_uv[selected_idx][1] + pan_v, half_v, 1.0f - half_v);
  const float vis_u0 = center_u - half_u;
  const float vis_u1 = center_u + half_u;
  const float vis_v0 = center_v - half_v;
  const float vis_v1 = center_v + half_v;

  const std::array<float, 4> cropped_uv = {
      map_slot.uv[0] + vis_u0 * (map_slot.uv[2] - map_slot.uv[0]),
      map_slot.uv[1] + vis_v0 * (map_slot.uv[3] - map_slot.uv[1]),
      map_slot.uv[0] + vis_u1 * (map_slot.uv[2] - map_slot.uv[0]),
      map_slot.uv[1] + vis_v1 * (map_slot.uv[3] - map_slot.uv[1]),
  };

  out_ui.shadow(mx0, my0, mx1, my1, ui::rgba(0, 0, 0, 175), 6.0f * sc, 18.0f * sc);
  out_ui.image(mx0, my0, mx1, my1, cropped_uv, ui::rgba(255, 255, 255, 255), 4.0f * sc);

  auto map_pt = [&](float u, float v) -> std::array<float, 2> {
    const float nu = (u - vis_u0) / std::max(1e-4f, vis_u1 - vis_u0);
    const float nv = (v - vis_v0) / std::max(1e-4f, vis_v1 - vis_v0);
    return {mx0 + nu * mv_w, my0 + nv * mv_h};
  };
  auto in_map = [&](const std::array<float, 2>& p, float margin) -> bool {
    return p[0] >= mx0 + margin && p[0] <= mx1 - margin && p[1] >= my0 + margin && p[1] <= my1 - margin;
  };

  const float pulse = 0.5f + 0.5f * std::sin(map_anim_time_ * 4.2f);
  constexpr float kTwoPi = 6.28318530717958647692f;
  constexpr float kHalfPi = 1.57079632679489661923f;
  constexpr float kQuarterPi = 0.78539816339744830962f;

  // Barn Find translucent amber rumour search zones (Provence & Montellino countryside).
  if (filter_mode == 0 || filter_mode == 2) {
    static constexpr std::array<std::array<float, 2>, 2> kBarnFinds = {{
        {0.14f, 0.54f},  // Provence countryside
        {0.67f, 0.26f},  // Montellino / Tuscan countryside
    }};
    const float base_barn_r = 24.0f * sc * std::sqrt(zoom);
    for (const auto& bf : kBarnFinds) {
      const auto p = map_pt(bf[0], bf[1]);
      if (!in_map(p, 10.0f * sc)) continue;
      const float max_r = std::min({p[0] - mx0 - 4.0f * sc, mx1 - p[0] - 4.0f * sc,
                                    p[1] - my0 - 4.0f * sc, my1 - p[1] - 4.0f * sc});
      const float r = std::min(base_barn_r, max_r);
      if (r < 8.0f * sc) continue;
      out_ui.circle(p[0], p[1], r, ui::rgba(248, 162, 34, 44));
      out_ui.arc(p[0], p[1], r, 2.0f * sc, 0.0f, kTwoPi,
                 ui::rgba(255, 196, 72, uint8_t(135 + 60 * pulse)), false);
      if (r > 13.0f * sc) {
        out_ui.arc(p[0], p[1], r * 0.62f, 1.2f * sc, 0.0f, kTwoPi, ui::rgba(255, 214, 118, 95), false);
      }
      // Subtle center barn badge.
      out_ui.circle(p[0], p[1], 5.5f * sc, ui::rgba(24, 18, 10, 215));
      out_ui.circle(p[0], p[1], 3.8f * sc, ui::rgba(255, 188, 52, 240));
    }
  }

  // GPS Road Trip corridor links connecting the 6 hubs, with shortest-path GPS highlight
  // in vibrant Horizon magenta between current player hub and selected destination hub.
  static constexpr std::array<std::pair<size_t, size_t>, 8> kRoutes = {{
      {0, 1}, {0, 2}, {2, 3}, {1, 3}, {1, 4}, {3, 4}, {3, 5}, {4, 5},
  }};
  std::array<bool, 8> gps_route_edge{};
  if (active_idx != selected_idx) {
    std::array<float, 6> dist{};
    dist.fill(1e9f);
    std::array<int, 6> prev_node{};
    prev_node.fill(-1);
    std::array<int, 6> prev_edge{};
    prev_edge.fill(-1);
    std::array<bool, 6> visited{};
    dist[active_idx] = 0.0f;
    for (size_t step = 0; step < 6u; ++step) {
      int u = -1;
      for (size_t i = 0; i < 6u; ++i) {
        if (!visited[i] && (u < 0 || dist[i] < dist[size_t(u)])) u = int(i);
      }
      if (u < 0 || dist[size_t(u)] >= 1e8f) break;
      visited[size_t(u)] = true;
      for (size_t ei = 0; ei < kRoutes.size(); ++ei) {
        const auto [a, b] = kRoutes[ei];
        if (a != size_t(u) && b != size_t(u)) continue;
        const size_t v = (a == size_t(u)) ? b : a;
        const float w = std::hypot(hub_uv[a][0] - hub_uv[b][0], hub_uv[a][1] - hub_uv[b][1]);
        if (dist[size_t(u)] + w < dist[v]) {
          dist[v] = dist[size_t(u)] + w;
          prev_node[v] = u;
          prev_edge[v] = int(ei);
        }
      }
    }
    for (int cur = int(selected_idx); cur >= 0 && cur != int(active_idx); cur = prev_node[size_t(cur)]) {
      const int ei = prev_edge[size_t(cur)];
      if (ei < 0) break;
      gps_route_edge[size_t(ei)] = true;
    }
  }

  // Pass 0: ambient sky-blue highway corridors; Pass 1: active magenta GPS corridor on top.
  for (int pass = 0; pass < 2; ++pass) {
    for (size_t ei = 0; ei < kRoutes.size(); ++ei) {
      const bool is_gps = gps_route_edge[ei];
      if ((pass == 0 && is_gps) || (pass == 1 && !is_gps)) continue;
      const auto [a, b] = kRoutes[ei];
      const auto pa = map_pt(hub_uv[a][0], hub_uv[a][1]);
      const auto pb = map_pt(hub_uv[b][0], hub_uv[b][1]);
      float x0 = pa[0], y0 = pa[1], x1 = pb[0], y1 = pb[1];
      if (!clip_segment_to_rect(x0, y0, x1, y1, mx0 + 2.0f * sc, my0 + 2.0f * sc,
                                mx1 - 2.0f * sc, my1 - 2.0f * sc)) {
        continue;
      }
      if (is_gps) {
        out_ui.line(x0, y0, x1, y1, (8.0f + 1.5f * pulse) * sc, ui::rgba(255, 38, 102, 132));
        out_ui.line(x0, y0, x1, y1, 3.4f * sc, ui::rgba(255, 76, 132, 252));
        out_ui.line(x0, y0, x1, y1, 1.2f * sc, ui::rgba(255, 224, 236, 225));
      } else {
        out_ui.line(x0, y0, x1, y1, 4.2f * sc, ui::rgba(68, 184, 255, 64));
        out_ui.line(x0, y0, x1, y1, 1.6f * sc, ui::rgba(148, 220, 255, 178));
      }
    }
  }

  // Activity icons: 4 Speed Traps (cyan diamonds) & 3 Bucket Lists (golden star badges "BL").
  if (filter_mode == 0 || filter_mode == 2) {
    static constexpr std::array<std::array<float, 2>, 4> kSpeedTraps = {{
        {0.29f, 0.29f},  // Alpine highway (Sisteron -> Saint-Martin)
        {0.24f, 0.46f},  // Western coastal highway (Sisteron -> Nice)
        {0.49f, 0.58f},  // Riviera coastal highway (Nice -> Castelletto)
        {0.73f, 0.49f},  // Italian highway (Castelletto -> Montellino)
    }};
    for (const auto& st : kSpeedTraps) {
      const auto p = map_pt(st[0], st[1]);
      if (!in_map(p, 14.0f * sc)) continue;
      const float outer_s = 8.4f * sc;
      const float inner_s = 6.6f * sc;
      out_ui.turn(p[0], p[1], kQuarterPi);
      out_ui.rect(p[0] - outer_s, p[1] - outer_s, p[0] + outer_s, p[1] + outer_s, ui::rgba(10, 16, 26, 225));
      out_ui.rect(p[0] - inner_s, p[1] - inner_s, p[0] + inner_s, p[1] + inner_s, ui::rgba(0, 212, 246, 245));
      out_ui.unturn();
      // Crisp bright cyan diamond border + speed flash core.
      const float r = 10.0f * sc;
      const uint32_t rim = ui::rgba(186, 248, 255, 240);
      out_ui.line(p[0], p[1] - r, p[0] + r, p[1], 1.4f * sc, rim);
      out_ui.line(p[0] + r, p[1], p[0], p[1] + r, 1.4f * sc, rim);
      out_ui.line(p[0], p[1] + r, p[0] - r, p[1], 1.4f * sc, rim);
      out_ui.line(p[0] - r, p[1], p[0], p[1] - r, 1.4f * sc, rim);
      out_ui.line(p[0] - 3.2f * sc, p[1] + 2.2f * sc, p[0] + 0.6f * sc, p[1] - 3.0f * sc, 1.8f * sc,
                  ui::rgba(12, 22, 34, 245));
      out_ui.line(p[0] + 0.6f * sc, p[1] - 3.0f * sc, p[0] + 3.2f * sc, p[1] + 2.2f * sc, 1.8f * sc,
                  ui::rgba(12, 22, 34, 245));
    }

    static constexpr std::array<std::array<float, 2>, 3> kBucketLists = {{
        {0.12f, 0.22f},  // Near Sisteron
        {0.24f, 0.66f},  // Near Nice
        {0.86f, 0.24f},  // Near Tuscany / Montellino
    }};
    for (const auto& bl : kBucketLists) {
      const auto p = map_pt(bl[0], bl[1]);
      if (!in_map(p, 16.0f * sc)) continue;
      // Soft golden star flare rays + circular gold medallion + crisp "BL" badge.
      const float ray = 14.0f * sc;
      out_ui.line(p[0] - ray, p[1], p[0] + ray, p[1], 1.8f * sc, ui::rgba(255, 222, 92, 165));
      out_ui.line(p[0], p[1] - ray, p[0], p[1] + ray, 1.8f * sc, ui::rgba(255, 222, 92, 165));
      out_ui.circle(p[0], p[1], 13.5f * sc, ui::rgba(255, 198, 42, 54));
      out_ui.circle(p[0], p[1], 11.2f * sc, ui::rgba(18, 14, 8, 228));
      out_ui.circle(p[0], p[1], 9.4f * sc, ui::rgba(246, 186, 36, 250));
      out_ui.arc(p[0], p[1], 9.8f * sc, 1.3f * sc, 0.0f, kTwoPi, ui::rgba(255, 244, 176, 245), false);
      ui::TextStyle bl_st{};
      bl_st.font = ui::Font::kD;
      bl_st.size = 9.5f * sc;
      bl_st.align = ui::Align::kCenter;
      bl_st.color = ui::rgba(20, 14, 6, 255);
      out_ui.text(p[0], p[1] - 4.8f * sc, "BL", bl_st);
    }
  }

  // Render the 6 calibrated Southern Europe hubs with distinct Current Player Hub &
  // Selected Destination Hub states, clipped cleanly to the map viewport.
  for (size_t i = 0; i < kFh2MapHubs.size(); ++i) {
    const auto& hub = kFh2MapHubs[i];
    const auto p = map_pt(hub_uv[i][0], hub_uv[i][1]);
    if (!in_map(p, 12.0f * sc)) continue;

    const bool is_active = (i == active_idx);
    const bool is_selected = (i == selected_idx);
    const float icon_r = (hub.is_festival ? 15.0f : 10.5f) * sc;

    // Current Player Hub: glowing magenta pulse beacon.
    if (is_active) {
      const float pulse_r = (21.0f + 6.5f * pulse) * sc;
      out_ui.arc(p[0], p[1], pulse_r, 2.8f * sc, 0.0f, kTwoPi,
                 ui::rgba(255, 64, 112, uint8_t(125 + 95 * (1.0f - pulse))), false);
      out_ui.circle(p[0], p[1], 18.0f * sc, ui::rgba(255, 72, 118, 68));
    }

    // Selected Destination Hub: bright crisp white/gold selection reticle ring + crosshair ticks.
    if (is_selected) {
      const float ret_r = icon_r + (9.5f + 2.2f * pulse) * sc;
      out_ui.circle(p[0], p[1], ret_r + 3.0f * sc, ui::rgba(255, 214, 78, 42));
      out_ui.arc(p[0], p[1], ret_r + 3.0f * sc, 2.0f * sc, 0.0f, kTwoPi,
                 ui::rgba(255, 212, 68, uint8_t(165 + 70 * pulse)), false);
      const float gap = 0.22f;
      for (int q = 0; q < 4; ++q) {
        const float a0 = float(q) * kHalfPi + gap;
        const float a1 = float(q + 1) * kHalfPi - gap;
        out_ui.arc(p[0], p[1], ret_r, 2.4f * sc, a0, a1, ui::rgba(255, 255, 255, 252), true);
      }
      const float t0 = ret_r - 2.0f * sc;
      const float t1 = ret_r + 6.5f * sc;
      const uint32_t tick_col = ui::rgba(255, 224, 112, 250);
      out_ui.line(p[0], p[1] - t0, p[0], p[1] - t1, 2.0f * sc, tick_col);
      out_ui.line(p[0], p[1] + t0, p[0], p[1] + t1, 2.0f * sc, tick_col);
      out_ui.line(p[0] - t0, p[1], p[0] - t1, p[1], 2.0f * sc, tick_col);
      out_ui.line(p[0] + t0, p[1], p[0] + t1, p[1], 2.0f * sc, tick_col);
    }

    if (hub.is_festival) {
      // Crisp Horizon Festival gold-magenta emblem medallion.
      out_ui.circle(p[0], p[1], icon_r + 3.0f * sc, ui::rgba(14, 18, 26, 220));
      out_ui.circle(p[0], p[1], icon_r, ui::rgba(244, 58, 98, 252));
      out_ui.arc(p[0], p[1], icon_r - 1.5f * sc, 2.0f * sc, 0.0f, kTwoPi, ui::rgba(255, 214, 72, 248), false);
      ui::TextStyle hicon{};
      hicon.font = ui::Font::kE;
      hicon.size = 16.0f * sc;
      hicon.align = ui::Align::kCenter;
      hicon.color = ui::rgba(255, 255, 255, 255);
      out_ui.text(p[0], p[1] - 8.5f * sc, "H", hicon);
    } else {
      out_ui.circle(p[0], p[1], icon_r + 2.5f * sc, ui::rgba(10, 14, 22, 220));
      const uint32_t core_col = is_active     ? ui::rgba(255, 62, 108, 255)
                                : is_selected ? ui::rgba(255, 206, 62, 255)
                                              : ui::rgba(66, 190, 255, 245);
      out_ui.circle(p[0], p[1], icon_r, core_col);
      out_ui.circle(p[0], p[1], icon_r * 0.44f, ui::rgba(255, 255, 255, 252));
    }

    // Crisp .dt VFont hub name pill clipped inside map viewport bounds.
    ui::TextStyle hst{};
    hst.font = (is_active || is_selected) ? ui::Font::kE : ui::Font::kB;
    hst.size = (is_selected ? 15.0f : (is_active ? 14.5f : 13.0f)) * sc;
    hst.align = ui::Align::kCenter;
    hst.color = (is_active || is_selected) ? ui::rgba(255, 255, 255, 255) : ui::rgba(226, 234, 244, 240);
    const float tw = ui::List::measure(hub.name, hst);
    const float pw = std::max(64.0f * sc, tw + 18.0f * sc);
    const float ph = 22.0f * sc;
    const float py0 = p[1] + icon_r + (is_selected ? 11.0f : 5.0f) * sc;
    if (py0 + ph <= my1 - 6.0f * sc && py0 >= my0 + 4.0f * sc) {
      const float pill_cx = std::clamp(p[0], mx0 + pw * 0.5f + 6.0f * sc, mx1 - pw * 0.5f - 6.0f * sc);
      const uint32_t pill_bg = is_selected ? ui::rgba(26, 22, 16, 236)
                               : is_active ? ui::rgba(28, 16, 26, 230)
                                           : ui::rgba(12, 16, 24, 212);
      const uint32_t pill_br = is_selected ? ui::rgba(255, 214, 76, 250)
                               : is_active ? ui::rgba(255, 76, 122, 245)
                                           : ui::rgba(130, 152, 178, 130);
      out_ui.rect(pill_cx - pw * 0.5f, py0, pill_cx + pw * 0.5f, py0 + ph, pill_bg, 4.0f * sc);
      out_ui.frame(pill_cx - pw * 0.5f, py0, pill_cx + pw * 0.5f, py0 + ph, pill_br,
                   (is_selected ? 1.6f : 1.2f) * sc, 4.0f * sc);
      out_ui.text(pill_cx, py0 + 4.0f * sc, hub.name, hst);
    }
  }

  // Player position glowing gold chevron using the unified Anthem world-to-UV projection.
  float pu = hub_uv[active_idx][0];
  float pv = hub_uv[active_idx][1];
  if (std::fabs(player_x) > 1e-2f || std::fabs(player_z) > 1e-2f) {
    (void)fh2_map_world_to_uv(double(player_x), double(player_z), pu, pv);
  }
  pu = std::clamp(pu, 0.02f, 0.98f);
  pv = std::clamp(pv, 0.02f, 0.98f);
  const auto pp = map_pt(pu, pv);
  if (in_map(pp, 10.0f * sc)) {
    out_ui.circle(pp[0], pp[1], (11.0f + 3.0f * pulse) * sc, ui::rgba(255, 198, 42, 85));
    out_ui.circle(pp[0], pp[1], 7.0f * sc, ui::rgba(255, 212, 64, 242));
    out_ui.line(pp[0], pp[1] - 6.0f * sc, pp[0] - 4.5f * sc, pp[1] + 4.0f * sc, 2.2f * sc, ui::rgba(16, 20, 28, 255));
    out_ui.line(pp[0], pp[1] - 6.0f * sc, pp[0] + 4.5f * sc, pp[1] + 4.0f * sc, 2.2f * sc, ui::rgba(16, 20, 28, 255));
  }

  // Crisp map frame drawn over clipped map content.
  out_ui.frame(mx0, my0, mx1, my1, ui::rgba(255, 255, 255, 76), 1.5f * sc, 4.0f * sc);

  // Subtle top-left zoom & filter telemetry pill inside map viewport (never overlaps hubs).
  {
    const char* filt_label = (filter_mode == 1) ? "HUBS & EVENTS"
                           : (filter_mode == 2) ? "COLLECTIBLES"
                                                : "ALL";
    char zbuf[48];
    std::snprintf(zbuf, sizeof(zbuf), "%.1fx  |  %s", double(zoom), filt_label);
    ui::TextStyle zst{};
    zst.font = ui::Font::kB;
    zst.size = 11.5f * sc;
    zst.color = ui::rgba(218, 228, 242, 235);
    const float zw = ui::List::measure(zbuf, zst) + 18.0f * sc;
    const float zh = 22.0f * sc;
    const float zx0 = mx0 + 12.0f * sc;
    const float zy0 = my0 + 12.0f * sc;
    out_ui.rect(zx0, zy0, zx0 + zw, zy0 + zh, ui::rgba(11, 15, 24, 206), 4.0f * sc);
    out_ui.frame(zx0, zy0, zx0 + zw, zy0 + zh, ui::rgba(255, 255, 255, 52), 1.0f * sc, 4.0f * sc);
    out_ui.text(zx0 + 9.0f * sc, zy0 + 5.0f * sc, zbuf, zst);
  }

  // Sleek translucent Selected Destination / Fast Travel Card docked inside bottom-right corner
  // of map viewport (~275x112 logical px, zero overlap with hub labels).
  {
    const auto& sel_hub = kFh2MapHubs[selected_idx];
    const float card_w = std::min(275.0f * sc, std::max(180.0f * sc, mv_w - 28.0f * sc));
    const float card_h = 112.0f * sc;
    const float card_x1 = mx1 - 14.0f * sc;
    const float card_y1 = my1 - 14.0f * sc;
    const float card_x0 = card_x1 - card_w;
    const float card_y0 = card_y1 - card_h;
    const bool at_current = (selected_idx == active_idx);

    out_ui.shadow(card_x0, card_y0, card_x1, card_y1, ui::rgba(0, 0, 0, 170), 6.0f * sc, 12.0f * sc);
    out_ui.rect(card_x0, card_y0, card_x1, card_y1, ui::rgba(11, 15, 24, 224), 6.0f * sc, ui::rgba(18, 24, 36, 236));
    out_ui.rect(card_x0 + 2.0f * sc, card_y0, card_x1 - 2.0f * sc, card_y0 + 3.0f * sc,
                at_current ? ui::rgba(255, 206, 72, 235) : ui::rgba(244, 58, 102, 245));
    out_ui.frame(card_x0, card_y0, card_x1, card_y1, ui::rgba(255, 255, 255, 72), 1.2f * sc, 6.0f * sc);

    const float tx = card_x0 + 13.0f * sc;
    {
      ui::TextStyle name_st{};
      name_st.font = ui::Font::kE;
      name_st.size = 18.0f * sc;
      name_st.color = ui::rgba(255, 255, 255, 255);
      out_ui.text(tx, card_y0 + 11.0f * sc, sel_hub.name, name_st);
    }
    {
      ui::TextStyle reg_st{};
      reg_st.font = ui::Font::kD;
      reg_st.size = 11.5f * sc;
      reg_st.color = ui::rgba(255, 208, 86, 248);
      out_ui.text(tx, card_y0 + 34.0f * sc, sel_hub.region, reg_st);
    }
    {
      ui::TextStyle stat_st{};
      stat_st.font = ui::Font::kB;
      stat_st.size = 11.5f * sc;
      stat_st.color = ui::rgba(196, 212, 232, 235);
      out_ui.text(tx, card_y0 + 52.0f * sc, sel_hub.status, stat_st);
    }

    // Crisp magenta/gold Fast Travel CTA bar.
    const float cta_x0 = card_x0 + 11.0f * sc;
    const float cta_x1 = card_x1 - 11.0f * sc;
    const float cta_y1 = card_y1 - 10.0f * sc;
    const float cta_y0 = cta_y1 - 26.0f * sc;
    std::string cta_label;
    uint32_t cta_top = 0;
    uint32_t cta_bot = 0;
    uint32_t cta_border = 0;
    uint32_t cta_text = ui::rgba(255, 255, 255, 255);

    if (at_current) {
      cta_label = "CURRENT LOCATION";
      cta_top = ui::rgba(32, 38, 52, 232);
      cta_bot = ui::rgba(24, 28, 40, 232);
      cta_border = ui::rgba(255, 210, 88, 175);
      cta_text = ui::rgba(255, 224, 132, 255);
    } else if (fh2_map_state_.fast_travel_free) {
      cta_label = "[ENTER] FAST TRAVEL - FREE";
      cta_top = ui::rgba(232, 168, 28, 248);
      cta_bot = ui::rgba(192, 128, 16, 248);
      cta_border = ui::rgba(255, 240, 162, 248);
      cta_text = ui::rgba(18, 14, 8, 255);
    } else {
      cta_label = "[ENTER] FAST TRAVEL - " + format_grouped_credits(fh2_map_state_.fast_travel_cost_cr) + " CR";
      cta_top = ui::rgba(236, 44, 96, 248);
      cta_bot = ui::rgba(188, 26, 72, 248);
      cta_border = ui::rgba(255, 204, 86, 238);
      cta_text = ui::rgba(255, 255, 255, 255);
    }

    out_ui.rect(cta_x0, cta_y0, cta_x1, cta_y1, cta_top, 4.0f * sc, cta_bot);
    out_ui.frame(cta_x0, cta_y0, cta_x1, cta_y1, cta_border, 1.2f * sc, 4.0f * sc);

    ui::TextStyle cta_st{};
    cta_st.font = ui::Font::kD;
    cta_st.size = 11.5f * sc;
    cta_st.align = ui::Align::kCenter;
    cta_st.color = cta_text;
    out_ui.text(0.5f * (cta_x0 + cta_x1), cta_y0 + 7.0f * sc, cta_label, cta_st);
  }

  // Header contents: Horizon logo + title + active hub pill.
  float title_x = 28.0f * sc;
  if (logo_slot.valid) {
    const float lh = 38.0f * sc;
    const float lw = lh * ((logo_slot.h > 0u) ? (float(logo_slot.w) / float(logo_slot.h)) : 2.5f);
    out_ui.image(title_x, (header_h - lh) * 0.5f, title_x + lw, (header_h + lh) * 0.5f, logo_slot.uv,
                 ui::rgba(255, 255, 255, 255));
    title_x += lw + 18.0f * sc;
  }
  {
    ui::TextStyle htitle{};
    htitle.font = ui::Font::kE;
    htitle.size = 24.0f * sc;
    htitle.color = ui::rgba(255, 255, 255, 255);
    out_ui.text(title_x, 19.0f * sc, "WORLD MAP  //  SOUTHERN EUROPE", htitle);
  }
  {
    const std::string badge = std::string("ACTIVE HUB: ") + kFh2MapHubs[active_idx].name;
    ui::TextStyle bst{};
    bst.font = ui::Font::kD;
    bst.size = 15.0f * sc;
    bst.align = ui::Align::kRight;
    bst.color = ui::rgba(255, 224, 150, 255);
    out_ui.text(fw - 28.0f * sc, 23.0f * sc, badge, bst);
  }

  // Bottom legend & VM stats bar (location / car / CR / XP).
  const float fy0 = fh - footer_h;
  out_ui.rect(0.0f, fy0, fw, fh, ui::rgba(12, 16, 24, 236));
  out_ui.rect(0.0f, fy0, fw, fy0 + 1.5f * sc, ui::rgba(255, 255, 255, 58));

  auto vm_str = [&](std::initializer_list<const char*> keys, const char* def) -> std::string {
    for (const char* k : keys) {
      if (auto it = vm.strings.find(k); it != vm.strings.end() && !it->second.empty()) return it->second;
    }
    return def;
  };
  const std::string loc_str = vm_str({"location", "track_name"}, kFh2MapHubs[active_idx].name);
  const std::string car_str = vm_str({"car_name", "car"}, "HORIZON GARAGE");
  const std::string cr_str = vm_str({"credits_text", "credits"}, "0 CR");
  const std::string xp_str = vm_str({"xp_text", "xp"}, "0 XP");

  ui::TextStyle fst{};
  fst.font = ui::Font::kB;
  fst.size = 13.0f * sc;
  fst.color = ui::rgba(232, 238, 248, 245);
  const std::string stats_line = loc_str + "  |  " + car_str + "  |  " + cr_str;
  out_ui.text(28.0f * sc, fy0 + 22.0f * sc, stats_line, fst);

  ui::TextStyle hint_st{};
  hint_st.font = ui::Font::kB;
  hint_st.size = 12.0f * sc;
  hint_st.align = ui::Align::kRight;
  hint_st.color = ui::rgba(168, 184, 204, 225);
  out_ui.text(fw - 28.0f * sc, fy0 + 22.5f * sc,
              "[LEFT/RIGHT] HUB  [+/-] ZOOM  [ENTER] FAST TRAVEL  [M] CLOSE", hint_st);

  return true;
}

// ---- DigitalGaugeRttHost (ARCH-25 & UI-14) ----

bool DigitalGaugeRttHost::load_from_vfs(const shift::vfs::VirtualFileSystem& vfs, std::string_view preferred_dash,
                                        std::string* error) {
  loaded_ = false;
  archive_vpath_.clear();
  scene_stem_.clear();

  // Locate a matching FM3/FM4 DigitalGauges/Dash_*.zip in VFS.
  std::string chosen_zip;
  if (!preferred_dash.empty()) {
    const std::string cand = "media/digitalgauges/" + lower_ascii(preferred_dash) + ".zip";
    if (vfs.exists(cand)) chosen_zip = cand;
  }
  if (chosen_zip.empty()) {
    const auto files = vfs.list_files("media/digitalgauges");
    for (const auto& f : files) {
      if (ends_with_ci(f, ".zip")) {
        chosen_zip = f;
        break;
      }
    }
  }
  if (chosen_zip.empty()) {
    if (error) *error = "no media/digitalgauges/*.zip found in VFS";
    return false;
  }

  std::vector<uint8_t> zip_bytes;
  if (!vfs.read_file(chosen_zip, zip_bytes, error)) return false;

  std::vector<shift::vfs::ZipMemberInfo> members;
  if (!shift::vfs::list_zip_members_from_bytes(zip_bytes, members, error)) return false;

  // Find the primary .fbf/.bsg stem inside the Dash_*.zip.
  std::string stem;
  for (const auto& m : members) {
    if (ends_with_ci(m.name, ".fbf")) {
      stem = m.name.substr(0, m.name.size() - 4);
      break;
    }
  }
  if (stem.empty()) {
    if (error) *error = "no .fbf scene found inside " + chosen_zip;
    return false;
  }

  if (!runtime_.load_scene_from_vfs(vfs, chosen_zip, stem, error)) return false;
  archive_vpath_ = chosen_zip;
  scene_stem_ = stem;
  rtt_rgba_.assign(size_t(kRttWidth) * size_t(kRttHeight) * 4u, 0);
  loaded_ = true;
  return true;
}

Ui4AtlasSlot DigitalGaugeRttHost::update_rtt(Renderer* renderer, Ui4GpuBridge& bridge,
                                             const shift::ui::DigitalGaugeTelemetry& tel, float dt_seconds) {
  if (loaded_) {
    runtime_.bind_digital_gauge(tel);
    runtime_.step(dt_seconds);
    shift::ui::UiCanvasFrame frame{};
    frame.width = float(kRttWidth);
    frame.height = float(kRttHeight);
    last_cmds_.clear();
    runtime_.emit_draw_list(frame, last_cmds_);
  }

  // Render crisp 256x128 cockpit LCD RTT surface (ready for in-cockpit material binding & HUD preview).
  if (rtt_rgba_.size() != size_t(kRttWidth) * size_t(kRttHeight) * 4u) {
    rtt_rgba_.assign(size_t(kRttWidth) * size_t(kRttHeight) * 4u, 0);
  }
  // Dark OLED cluster background.
  for (size_t i = 0; i < size_t(kRttWidth) * size_t(kRttHeight); ++i) {
    rtt_rgba_[i * 4u + 0u] = 10;
    rtt_rgba_[i * 4u + 1u] = 14;
    rtt_rgba_[i * 4u + 2u] = 20;
    rtt_rgba_[i * 4u + 3u] = 236;
  }

  ui::List rtt_list;
  // Crisp outer LCD bezel & Motorsport red/orange accent header.
  rtt_list.frame(2.0f, 2.0f, float(kRttWidth) - 2.0f, float(kRttHeight) - 2.0f, ui::rgba(70, 82, 98, 220), 2.0f, 6.0f);
  rtt_list.rect(8.0f, 8.0f, float(kRttWidth) - 8.0f, 12.0f, ui::rgba(220, 44, 40, 255), 2.0f);

  // Segmented RPM bar across top of the digital cluster (green -> amber -> redline).
  const float rpm_frac = std::clamp(tel.rpm / std::max(1000.0f, tel.redline_rpm), 0.0f, 1.0f);
  constexpr int kSegs = 20;
  const float bar_x0 = 12.0f;
  const float bar_w = float(kRttWidth) - 24.0f;
  const float seg_w = (bar_w - float(kSegs - 1) * 2.0f) / float(kSegs);
  for (int i = 0; i < kSegs; ++i) {
    const float f = float(i + 1) / float(kSegs);
    const bool lit = f <= rpm_frac + 0.02f;
    const uint32_t col = !lit ? ui::rgba(32, 38, 46, 200)
                              : (f > 0.85f ? ui::rgba(244, 42, 36, 255)
                                           : (f > 0.65f ? ui::rgba(248, 178, 28, 255) : ui::rgba(46, 224, 108, 255)));
    const float sx = bar_x0 + float(i) * (seg_w + 2.0f);
    const float sh = 14.0f + float(i) * 0.45f;
    rtt_list.rect(sx, 36.0f - sh * 0.5f, sx + seg_w, 36.0f + sh * 0.5f, col, 1.5f);
  }

  // Gear box (left) + Digital speed (center-right) + RPM / Lap readout (bottom).
  rtt_list.rect(14.0f, 52.0f, 64.0f, 104.0f, ui::rgba(24, 30, 40, 240), 5.0f);
  rtt_list.frame(14.0f, 52.0f, 64.0f, 104.0f, ui::rgba(230, 56, 48, 255), 1.5f, 5.0f);
  char gbuf[8];
  if (tel.gear < 0) std::snprintf(gbuf, sizeof(gbuf), "R");
  else if (tel.gear == 0) std::snprintf(gbuf, sizeof(gbuf), "N");
  else std::snprintf(gbuf, sizeof(gbuf), "%d", tel.gear);
  ui::TextStyle gstyle{};
  gstyle.font = ui::Font::kStroke;
  gstyle.size = 34.0f;
  gstyle.color = ui::rgba(255, 255, 255, 255);
  gstyle.align = ui::Align::kCenter;
  rtt_list.text(39.0f, 61.0f, gbuf, gstyle);

  const float spd = tel.metric_units ? tel.speed_kmh : (tel.speed_kmh * 0.621371f);
  char sbuf[32];
  std::snprintf(sbuf, sizeof(sbuf), "%.0f", spd);
  ui::TextStyle sstyle{};
  sstyle.font = ui::Font::kStroke;
  sstyle.size = 32.0f;
  sstyle.color = ui::rgba(245, 248, 252, 255);
  sstyle.align = ui::Align::kRight;
  rtt_list.text(192.0f, 56.0f, sbuf, sstyle);

  ui::TextStyle ustyle{};
  ustyle.font = ui::Font::kStroke;
  ustyle.size = 11.0f;
  ustyle.color = ui::rgba(165, 178, 195, 255);
  ustyle.align = ui::Align::kLeft;
  rtt_list.text(198.0f, 74.0f, tel.metric_units ? "KMH" : "MPH", ustyle);

  char bbuf[64];
  std::snprintf(bbuf, sizeof(bbuf), "%.0f RPM  LAP %d/%d", tel.rpm, tel.lap, tel.total_laps);
  ui::TextStyle bstyle{};
  bstyle.font = ui::Font::kStroke;
  bstyle.size = 10.0f;
  bstyle.color = ui::rgba(142, 212, 255, 240);
  bstyle.align = ui::Align::kLeft;
  rtt_list.text(74.0f, 96.0f, bbuf, bstyle);

  if (loaded_) {
    ui::TextStyle tag_style{};
    tag_style.font = ui::Font::kStroke;
    tag_style.size = 8.5f;
    tag_style.color = ui::rgba(130, 146, 165, 220);
    tag_style.align = ui::Align::kRight;
    char dbuf[48];
    std::snprintf(dbuf, sizeof(dbuf), "UI4:%zu", last_cmds_.size());
    rtt_list.text(float(kRttWidth) - 10.0f, 112.0f, dbuf, tag_style);
  }

  ui::rasterize(rtt_list.items(), rtt_rgba_, kRttWidth, kRttHeight);
  rtt_slot_ = bridge.upload_rgba(renderer, "__digital_gauge_rtt__", kRttWidth, kRttHeight, rtt_rgba_,
                                 /*force_update=*/true);
  return rtt_slot_;
}

void DigitalGaugeRttHost::append_hud_widget(Renderer* renderer, Ui4GpuBridge& bridge,
                                            const shift::ui::DigitalGaugeTelemetry& tel, float x, float y, float w,
                                            float h, ui::List& ui_list) {
  // Keep cockpit RTT texture fresh for in-cockpit material binding & tests.
  (void)update_rtt(renderer, bridge, tel, 1.0f / 60.0f);

  // Render crisp GPU-native HUD cluster using retail .dt VFonts directly (full Retina sharpness at 1440p).
  const float sx = w / float(kRttWidth);
  const float sy = h / float(kRttHeight);
  ui_list.shadow(x, y, x + w, y + h, ui::rgba(0, 0, 0, 155), 8.0f * sy, 12.0f * sy);
  ui_list.rect(x, y, x + w, y + h, ui::rgba(12, 16, 24, 228), 7.0f * sy, ui::rgba(16, 22, 32, 236));
  ui_list.frame(x, y, x + w, y + h, ui::rgba(92, 108, 128, 210), 1.5f * sy, 7.0f * sy);
  ui_list.rect(x + 8.0f * sx, y + 7.0f * sy, x + w - 8.0f * sx, y + 11.0f * sy, ui::rgba(224, 46, 42, 245), 2.0f * sy);

  const float rpm_frac = std::clamp(tel.rpm / std::max(1000.0f, tel.redline_rpm), 0.0f, 1.0f);
  constexpr int kSegs = 20;
  const float bar_x0 = x + 12.0f * sx;
  const float bar_w = w - 24.0f * sx;
  const float seg_gap = 2.0f * sx;
  const float seg_w = (bar_w - float(kSegs - 1) * seg_gap) / float(kSegs);
  for (int i = 0; i < kSegs; ++i) {
    const float f = float(i + 1) / float(kSegs);
    const bool lit = f <= rpm_frac + 0.02f;
    const uint32_t col = !lit ? ui::rgba(34, 42, 52, 200)
                              : (f > 0.85f ? ui::rgba(244, 44, 38, 255)
                                           : (f > 0.65f ? ui::rgba(248, 178, 28, 255) : ui::rgba(46, 224, 108, 255)));
    const float seg_x = bar_x0 + float(i) * (seg_w + seg_gap);
    const float seg_h = (14.0f + float(i) * 0.45f) * sy;
    const float cy_bar = y + 34.0f * sy;
    ui_list.rect(seg_x, cy_bar - seg_h * 0.5f, seg_x + seg_w, cy_bar + seg_h * 0.5f, col, 1.5f * sy);
  }

  // Gear box + crisp .dt VFont digit.
  const float gx0 = x + 14.0f * sx;
  const float gy0 = y + 52.0f * sy;
  const float gx1 = x + 64.0f * sx;
  const float gy1 = y + 106.0f * sy;
  ui_list.rect(gx0, gy0, gx1, gy1, ui::rgba(22, 28, 38, 240), 5.0f * sy);
  ui_list.frame(gx0, gy0, gx1, gy1, ui::rgba(232, 56, 48, 255), 1.6f * sy, 5.0f * sy);

  char gbuf[8];
  if (tel.gear < 0) std::snprintf(gbuf, sizeof(gbuf), "R");
  else if (tel.gear == 0) std::snprintf(gbuf, sizeof(gbuf), "N");
  else std::snprintf(gbuf, sizeof(gbuf), "%d", tel.gear);
  ui::TextStyle gstyle{};
  gstyle.font = ui::Font::kE;
  gstyle.size = 34.0f * sy;
  gstyle.color = ui::rgba(255, 255, 255, 255);
  gstyle.align = ui::Align::kCenter;
  ui_list.text(0.5f * (gx0 + gx1), gy0 + 8.0f * sy, gbuf, gstyle);

  const float spd = tel.metric_units ? tel.speed_kmh : (tel.speed_kmh * 0.621371f);
  char sbuf[32];
  std::snprintf(sbuf, sizeof(sbuf), "%.0f", spd);
  ui::TextStyle sstyle{};
  sstyle.font = ui::Font::kD;
  sstyle.size = 36.0f * sy;
  sstyle.color = ui::rgba(248, 250, 255, 255);
  sstyle.align = ui::Align::kRight;
  ui_list.text(x + 194.0f * sx, y + 52.0f * sy, sbuf, sstyle);

  ui::TextStyle ustyle{};
  ustyle.font = ui::Font::kB;
  ustyle.size = 12.5f * sy;
  ustyle.color = ui::rgba(176, 190, 210, 240);
  ustyle.align = ui::Align::kLeft;
  ui_list.text(x + 200.0f * sx, y + 71.0f * sy, tel.metric_units ? "KM/H" : "MPH", ustyle);

  char bbuf[64];
  std::snprintf(bbuf, sizeof(bbuf), "%.0f RPM  LAP %d/%d", tel.rpm, tel.lap, tel.total_laps);
  ui::TextStyle bstyle{};
  bstyle.font = ui::Font::kB;
  bstyle.size = 11.5f * sy;
  bstyle.color = ui::rgba(148, 216, 255, 245);
  bstyle.align = ui::Align::kLeft;
  ui_list.text(x + 74.0f * sx, y + 95.0f * sy, bbuf, bstyle);
}

}  // namespace carview
