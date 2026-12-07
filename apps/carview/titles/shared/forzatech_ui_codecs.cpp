#include "titles/shared/forzatech_ui_codecs.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <initializer_list>
#include <memory>
#include <unordered_map>

#include "fh1data/ui_scene.h"
#include "fh1data/vfont.h"
#include "fh1data/xds.h"
#include "shift/core/string_utils.h"

namespace carview {
namespace {

using shift::core::iends_with_ascii;
using shift::core::lower_ascii;

std::string basename_of(std::string_view p) {
  const size_t pos = p.find_last_of("/\\");
  return std::string(pos == std::string_view::npos ? p : p.substr(pos + 1));
}

int score_patterns(std::string_view lo, std::string_view leaf,
                   std::initializer_list<std::pair<const char*, int>> pats) {
  int score = 0;
  for (const auto& [pat, w] : pats) {
    if (leaf.find(pat) != std::string_view::npos)
      score = std::max(score, w + 20);
    else if (lo.find(pat) != std::string_view::npos)
      score = std::max(score, w);
  }
  return score;
}

std::string extract_xml_attr_ci(std::string_view tag, std::string_view attr_lo) {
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
}

using FontMapByBase = std::unordered_map<std::string, std::shared_ptr<const fh1::VFont>>;
using FontEntryList = std::vector<std::pair<std::string, std::shared_ptr<const fh1::VFont>>>;

void assign_vfont_roles(const FontMapByBase& parsed_by_base, const FontEntryList& parsed_list) {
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
      find_exact({"dg1_vector_aa.dt"}), find_exact({"dg2_vector_aa.dt"}), find_exact({"dg3_vector_aa.dt"}),
      find_exact({"dg4_vector_aa.dt"}), find_exact({"dg5_vector_aa.dt"}),
  };

  for (const auto& [name, font] : parsed_list) {
    if (!role_sym && (name.find("sym") != std::string::npos || name.find("icon") != std::string::npos)) {
      role_sym = font;
      continue;
    }
    if (name.find("digital") != std::string::npos || name.find("dg") != std::string::npos ||
        name.find("lcd") != std::string::npos) {
      bool assigned = false;
      for (size_t i = 0; i < 5 && !assigned; ++i) {
        if (!role_dg[i] && name.find("dg" + std::to_string(i + 1)) != std::string::npos) {
          role_dg[i] = font;
          assigned = true;
        }
      }
      for (size_t i = 0; i < 5 && !assigned; ++i) {
        if (!role_dg[i]) {
          role_dg[i] = font;
          assigned = true;
        }
      }
      continue;
    }
    if (!role_e && (name.find("italic") != std::string::npos || name.find("slant") != std::string::npos ||
                    name.rfind("e_", 0) == 0 || name.rfind("eru", 0) == 0)) {
      role_e = font;
    } else if (!role_d &&
               (name.find("bold") != std::string::npos || name.find("heavy") != std::string::npos ||
                name.find("black") != std::string::npos || name.rfind("d_", 0) == 0 || name.rfind("dru", 0) == 0)) {
      role_d = font;
    } else if (!role_b &&
               (name.find("condensed") != std::string::npos || name.find("medium") != std::string::npos ||
                name.find("body") != std::string::npos || name.rfind("b_", 0) == 0 || name.rfind("bru", 0) == 0)) {
      role_b = font;
    } else if (!role_a &&
               (name.find("regular") != std::string::npos || name.find("sans") != std::string::npos ||
                name.find("light") != std::string::npos || name.rfind("a_", 0) == 0 || name.rfind("aru", 0) == 0)) {
      role_a = font;
    } else if (!role_c && (name.rfind("c_", 0) == 0 || name.rfind("cru", 0) == 0)) {
      role_c = font;
    }
  }

  std::shared_ptr<const fh1::VFont> best_general, best_any;
  size_t best_general_glyphs = 0, best_any_glyphs = 0;
  for (const auto& [name, font] : parsed_list) {
    const size_t gc = font ? font->glyphs.size() : 0u;
    if (!best_any || gc > best_any_glyphs) {
      best_any = font;
      best_any_glyphs = gc;
    }
    const bool is_special = name.find("sym") != std::string::npos || name.find("icon") != std::string::npos ||
                            name.find("dg") != std::string::npos || name.find("digital") != std::string::npos;
    if (!is_special && (!best_general || gc > best_general_glyphs)) {
      best_general = font;
      best_general_glyphs = gc;
    }
  }
  const auto& fb = best_general ? best_general : best_any;
  if (!role_b) role_b = role_a ? role_a : (role_d ? role_d : (role_e ? role_e : fb));
  if (!role_a) role_a = role_b ? role_b : fb;
  if (!role_d) role_d = role_e ? role_e : (role_b ? role_b : fb);
  if (!role_e) role_e = role_d ? role_d : (role_b ? role_b : fb);

  ui::set_vector_fonts(role_a, role_b, role_e, role_d);
  if (role_c) ui::set_named_vector_font(ui::Font::kC, role_c);
  if (role_sym) ui::set_named_vector_font(ui::Font::kSym, role_sym);
  static constexpr std::array<ui::Font, 5> kDgRoles = {ui::Font::kDg1, ui::Font::kDg2, ui::Font::kDg3, ui::Font::kDg4,
                                                       ui::Font::kDg5};
  for (size_t i = 0; i < 5; ++i) {
    if (role_dg[i]) ui::set_named_vector_font(kDgRoles[i], role_dg[i]);
  }
  ui::prewarm_common_glyphs();
}

}  // namespace

bool decode_forzatech_xds_base(std::span<const uint8_t> raw, uint32_t& out_w, uint32_t& out_h,
                               std::vector<uint8_t>& out_rgba) {
  fh1::XdsResult decoded = fh1::decode_xds(raw, /*base_only=*/true);
  if (decoded.levels.empty()) return false;
  out_w = decoded.levels[0].width;
  out_h = decoded.levels[0].height;
  out_rgba = std::move(decoded.levels[0].rgba);
  return out_w > 0u && out_h > 0u && !out_rgba.empty();
}

void parse_forzatech_loading_tips_xml(std::string_view xml, std::vector<std::pair<std::string, std::string>>& out) {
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
      std::string ttl = extract_xml_attr_ci(tag, "title");
      std::string msg = extract_xml_attr_ci(tag, "message");
      if (!ttl.empty() || !msg.empty()) out.emplace_back(std::move(ttl), std::move(msg));
    }
    pos = gt + 1;
  }
}

int score_primary_screen_stem(std::string_view lo, std::string_view leaf, bool is_fh2, MultiGameUiScreen screen) {
  switch (screen) {
    case MultiGameUiScreen::kHud:
      if (lo.find("replay") != std::string::npos || lo.find("split") != std::string::npos ||
          lo.find("demo") != std::string::npos || lo.find("trial") != std::string::npos) {
        return 0;
      }
      return score_patterns(lo, leaf,
                            {{"947_hud", 145},
                             {"hud_driving", 130},
                             {"driving_hud", 130},
                             {"racehud", 120},
                             {"ingamehud", 120},
                             {"hud_main", 120},
                             {"h_hud", 115},
                             {"_hud", 110},
                             {"hud", 90}});
    case MultiGameUiScreen::kPause:
      return is_fh2
                 ? score_patterns(lo, leaf,
                                  {{"anth_925_pause_menu_firstpass", 160},
                                   {"anth_925_pause_menu", 150},
                                   {"pausemenu", 125},
                                   {"pause_menu", 125},
                                   {"h_pause", 115},
                                   {"pause", 95}})
                 : score_patterns(lo, leaf, {{"pausemenu", 125}, {"pause_menu", 125}, {"h_pause", 115}, {"pause", 95}});
    case MultiGameUiScreen::kMapOrSeason:
      return is_fh2 ? score_patterns(lo, leaf,
                                     {{"h_map", 155},
                                      {"worldmap", 125},
                                      {"world_map", 125},
                                      {"horizonmap", 120},
                                      {"roadtrip", 110},
                                      {"road_trip", 110},
                                      {"map", 90}})
                    : score_patterns(lo, leaf,
                                     {{"c_cal_main", 140},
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
    case MultiGameUiScreen::kPreRace:
      return is_fh2 ? score_patterns(lo, leaf,
                                     {{"anth_starting_grid", 160},
                                      {"anth_racemenu", 145},
                                      {"prerace", 125},
                                      {"pre_race", 125},
                                      {"eventticket", 120},
                                      {"event_ticket", 120},
                                      {"eventselect", 110},
                                      {"event", 90}})
                    : score_patterns(lo, leaf,
                                     {{"ini_prerace", 140},
                                      {"prerace", 130},
                                      {"pre_race", 130},
                                      {"starting_grid", 125},
                                      {"startinggrid", 125},
                                      {"racegrid", 115},
                                      {"lobby", 110},
                                      {"grid", 90}});
    default:
      return 0;
  }
}

int score_overlay_screen_stem(std::string_view lo, std::string_view leaf, bool is_fh2, MultiGameUiScreen screen) {
  switch (screen) {
    case MultiGameUiScreen::kPostRace:
      return is_fh2 ? score_patterns(lo, leaf,
                                     {{"h_post_race_results", 160},
                                      {"924_post_race", 140},
                                      {"postrace", 125},
                                      {"post_race", 125},
                                      {"results", 115},
                                      {"result", 105},
                                      {"leaderboard", 100},
                                      {"podium", 95}})
                    : score_patterns(lo, leaf,
                                     {{"924_post_race", 140},
                                      {"postrace", 125},
                                      {"post_race", 125},
                                      {"results", 115},
                                      {"result", 105},
                                      {"leaderboard", 100},
                                      {"podium", 95}});
    case MultiGameUiScreen::kTitle:
      return is_fh2 ? score_patterns(lo, leaf,
                                     {{"e3_startscreen", 160},
                                      {"h_opening_titles", 150},
                                      {"pressstart", 140},
                                      {"press_start", 140},
                                      {"titlescreen", 135},
                                      {"title_screen", 135},
                                      {"h_title", 130},
                                      {"startscreen", 125},
                                      {"start_screen", 125},
                                      {"boot", 110},
                                      {"title", 95}})
                    : score_patterns(lo, leaf,
                                     {{"pressstart", 140},
                                      {"press_start", 140},
                                      {"titlescreen", 135},
                                      {"title_screen", 135},
                                      {"h_title", 130},
                                      {"startscreen", 125},
                                      {"start_screen", 125},
                                      {"boot", 110},
                                      {"title", 95}});
    case MultiGameUiScreen::kLoading:
      if (lo.find("controller") != std::string::npos || lo.find("gamma") != std::string::npos) return 0;
      return is_fh2 ? score_patterns(lo, leaf,
                                     {{"2_c_ini_loading", 160},
                                      {"035_d_loading", 150},
                                      {"d_loading", 135},
                                      {"loadingscreen", 130},
                                      {"loading_screen", 130},
                                      {"dynamic_loading", 120},
                                      {"loading", 100}})
                    : score_patterns(lo, leaf,
                                     {{"035_d_loading", 150},
                                      {"d_loading", 135},
                                      {"loadingscreen", 130},
                                      {"loading_screen", 130},
                                      {"dynamic_loading", 120},
                                      {"loading", 100}});
    case MultiGameUiScreen::kControls:
      return is_fh2 ? score_patterns(lo, leaf,
                                     {{"h_controller_loading_screen", 165},
                                      {"16_dynamic_loading_controller", 150},
                                      {"dynamic_loading_controller", 145},
                                      {"loading_controller", 135},
                                      {"controller", 125},
                                      {"controls", 120},
                                      {"control_layout", 120},
                                      {"gamma", 105}})
                    : score_patterns(lo, leaf,
                                     {{"16_dynamic_loading_controller", 150},
                                      {"dynamic_loading_controller", 145},
                                      {"loading_controller", 135},
                                      {"controller", 125},
                                      {"controls", 120},
                                      {"control_layout", 120},
                                      {"gamma", 105}});
    default:
      return 0;
  }
}

int score_forzatech_ui4_scene(std::string_view stem, std::string_view game_id, MultiGameUiScreen screen) {
  const std::string lo = lower_ascii(stem);
  const std::string leaf = lower_ascii(basename_of(stem));
  const bool is_fh2 = (game_id == "fh2");
  int score = score_primary_screen_stem(lo, leaf, is_fh2, screen);
  if (score == 0) score = score_overlay_screen_stem(lo, leaf, is_fh2, screen);
  if (score <= 0) return 0;
  if (lo.find("debug") != std::string::npos || lo.find("test") != std::string::npos) score -= 45;
  if (lo.find("popup") != std::string::npos || lo.find("dialog") != std::string::npos) score -= 25;
  if (lo.find("tooltip") != std::string::npos || lo.find("icon") != std::string::npos) score -= 25;
  if (screen == MultiGameUiScreen::kMapOrSeason && lo.find("minimap") != std::string::npos) score -= 40;
  if (screen == MultiGameUiScreen::kHud && lo.find("mini") != std::string::npos) score -= 15;
  return std::max(1, score);
}

bool title_uses_satellite_world_map_overlay(std::string_view game_id) {
  return lower_ascii(game_id) == "fh2";
}

size_t load_disc_vfonts_from_vfs(const shift::vfs::VirtualFileSystem& vfs, std::string_view game_id) {
  const std::string gid = lower_ascii(game_id);
  const bool is_fm = (gid == "fm3" || gid == "fm4");
  const std::array<const char*, 4> archive_candidates =
      is_fm
          ? std::array<const char*, 4>{"media/ui/fonts.zip", "media/ui/fonts_en.zip", "media/fonts.zip", "media/ui.zip"}
          : std::array<const char*, 4>{"media/ui/fonts.zip", "media/ui.zip", "media/ui/fonts_en.zip",
                                       "media/fonts.zip"};

  FontMapByBase parsed_by_base;
  FontEntryList parsed_list;
  bool fontmap_loaded = false;
  auto try_parse_fontmap = [&](std::span<const uint8_t> bytes) {
    if (fontmap_loaded || bytes.empty()) return;
    fh1::UiFontMap map;
    if (fh1::parse_fontmap_xml(std::string_view(reinterpret_cast<const char*>(bytes.data()), bytes.size()), map)) {
      ui::set_font_map(map);
      fontmap_loaded = true;
    }
  };
  auto try_parse_dt = [&](std::string_view member_name, std::span<const uint8_t> bytes) {
    const std::string base = lower_ascii(basename_of(member_name));
    if (base.empty() || parsed_by_base.count(base)) return;
    auto f = std::make_shared<fh1::VFont>();
    if (!fh1::parse_vfont(bytes, *f, nullptr)) return;
    parsed_by_base.emplace(base, f);
    parsed_list.emplace_back(base, std::move(f));
  };

  for (const char* avp : archive_candidates) {
    if (std::string_view(avp) == "media/ui.zip" && !parsed_by_base.empty() && fontmap_loaded) continue;
    shift::vfs::StreamingZipArchive arc;
    if (!arc.open(vfs, avp, nullptr)) continue;
    if (!fontmap_loaded) {
      std::vector<uint8_t> fm_bytes;
      std::string fm_member;
      if ((arc.has_member("fontmap.xml") && arc.read_member("fontmap.xml", fm_bytes, nullptr)) ||
          (arc.has_member("fonts/fontmap.xml") && arc.read_member("fonts/fontmap.xml", fm_bytes, nullptr)) ||
          (arc.find_by_basename("fontmap.xml", fm_member) && arc.read_member(fm_member, fm_bytes, nullptr))) {
        try_parse_fontmap(fm_bytes);
      }
    }
    for (const auto& m : arc.list_members_with_suffix(".dt")) {
      if (parsed_by_base.count(lower_ascii(basename_of(m)))) continue;
      std::vector<uint8_t> dt_bytes;
      if (arc.read_member(m, dt_bytes, nullptr)) try_parse_dt(m, dt_bytes);
    }
  }

  for (const char* dir : {"media/ui/fonts", "media/fonts"}) {
    for (const auto& fpath : vfs.list_files(dir)) {
      if (!fontmap_loaded && lower_ascii(basename_of(fpath)) == "fontmap.xml") {
        std::vector<uint8_t> fm_bytes;
        if (vfs.read_file(fpath, fm_bytes, nullptr)) try_parse_fontmap(fm_bytes);
      } else if (iends_with_ascii(fpath, ".dt") && !parsed_by_base.count(lower_ascii(basename_of(fpath)))) {
        std::vector<uint8_t> dt_bytes;
        if (vfs.read_file(fpath, dt_bytes, nullptr)) try_parse_dt(fpath, dt_bytes);
      }
    }
  }
  if (!fontmap_loaded) {
    std::vector<uint8_t> fm_bytes;
    if (vfs.read_file("media/ui/fontmap.xml", fm_bytes, nullptr)) try_parse_fontmap(fm_bytes);
  }
  if (parsed_by_base.empty()) return 0;
  assign_vfont_roles(parsed_by_base, parsed_list);
  return parsed_by_base.size();
}

}  // namespace carview
