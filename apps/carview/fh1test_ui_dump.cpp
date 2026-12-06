#include "fh1test_ui_dump.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <thread>

#include "drive_helpers_runtime.h"
#include "drive_session.h"
#include "fh1test_runner.h"
#include "focus_audio_state.h"
#include "hud_screen.h"
#include "pause_screen.h"
#include "scene_screen.h"
#include "shift/core/string_utils.h"

namespace carview {
namespace {

using shift::core::json_escape;

constexpr uint8_t kUiMaskAlphaThreshold = 16u;

const char* ui_kind_name(uint32_t kind) {
  static constexpr const char* kNames[] = {"round_rect", "line", "arc", "glyph", "image", "image_masked"};
  return kind < 6 ? kNames[kind] : "unknown";
}

bool open_dump_file(const std::filesystem::path& path, std::ofstream& out, const char* what, std::string& error) {
  if (path.has_parent_path()) {
    std::error_code ec;
    std::filesystem::create_directories(path.parent_path(), ec);
  }
  out.open(path, std::ios::binary);
  if (!out) {
    error = std::string("cannot write ") + what + ": " + path.string();
    return false;
  }
  return true;
}

bool write_solid_mask_png(const std::filesystem::path& path, uint32_t width, uint32_t height, uint8_t value,
                          std::string& error) {
  if (path.has_parent_path()) {
    std::error_code ec;
    std::filesystem::create_directories(path.parent_path(), ec);
  }
  const size_t pixels = size_t(width) * size_t(height);
  std::vector<uint8_t> mask(pixels * 4u, 255u);
  if (value != 255u) {
    for (size_t i = 0; i < pixels; ++i) {
      mask[i * 4u + 0u] = mask[i * 4u + 1u] = mask[i * 4u + 2u] = value;
    }
  }
  if (!write_png(path.string(), width, height, 4, mask.data())) {
    error = "cannot write UI alpha mask PNG: " + path.string();
    return false;
  }
  return true;
}

std::array<float, 4> scene_text_screen_bbox(const SceneScreen& sc, int node, const SceneFrame& f,
                                            const std::string& text, float dx = 0.0f) {
  const SceneDraw& sd = sc.scene();
  auto r = sd.rect(node);
  if (r[2] - r[0] < 4.0f || r[3] - r[1] < 4.0f) {
    const auto c = sd.at(node);
    const float tw = std::max(24.0f, sd.measure(node, text));
    const float half_h = 14.0f;
    r = (c[0] > 640.0f) ? std::array<float, 4>{c[0] - tw, c[1] - half_h, c[0], c[1] + half_h}
                        : std::array<float, 4>{c[0], c[1] - half_h, c[0] + tw, c[1] + half_h};
  }
  return {f.x(r[0] + dx), f.y(r[1]), f.x(r[2] + dx), f.y(r[3])};
}

void push_scene_text_node(std::vector<Fh1UiTextNode>& out, const SceneScreen& sc, const SceneFrame& f,
                          std::string_view full_path, std::string_view rel_path, int under, std::string text,
                          float dx = 0.0f) {
  if (text.empty()) return;
  const int n = sc.node(rel_path, under);
  if (n < 0) return;
  const auto bbox = scene_text_screen_bbox(sc, n, f, text, dx);
  out.push_back({std::string(full_path), std::move(text), bbox, true, {}});
}

void collect_player_bar_nodes(const DriveHud& d, std::string_view scene_name, float w, float h,
                              std::vector<Fh1UiTextNode>& out) {
  SceneScreen sc(scene_name);
  if (!sc.ok()) return;
  const int bar = sc.node("PlayerBar");
  if (bar < 0) return;
  const SceneFrame f = SceneScreen::frame(w, h);
  const int car = sc.node("MiddleRow/TEXT_CAR", bar);
  const bool left_bar = (car >= 0) && (sc.scene().at(car)[0] < 640.0f);
  const float mid_dx = left_bar ? 0.0f : 4.0f;
  push_scene_text_node(out, sc, f, "PlayerBar/MiddleRow/TEXT_CAR", "MiddleRow/TEXT_CAR", bar, d.car_name, mid_dx);
  if (!d.car_class.empty()) {
    push_scene_text_node(out, sc, f, "PlayerBar/MiddleRow/CLASS_SM/Group/TEXT_PI", "MiddleRow/CLASS_SM/Group/TEXT_PI",
                         bar, std::to_string(d.car_pi), mid_dx);
  }
  if (d.credits >= 0) {
    push_scene_text_node(out, sc, f, "PlayerBar/BottomRow/TEXT_CR", "BottomRow/TEXT_CR", bar,
                         format1(text_of(pause_text::kCredits), thousands(d.credits)));
  }
  if (const int band = sc.node("TopRow/SP/Wristband", bar); band >= 0 && !d.band_name.empty()) {
    const auto br = sc.scene().rect(band);
    out.push_back({"PlayerBar/TopRow/SP/Wristband",
                   d.band_name,
                   {f.x(br[0] + 45.0f), f.y(br[1] + 16.0f), f.x(br[2] - 48.0f), f.y(br[3] - 18.0f)},
                   true,
                   {}});
  }
  if (!d.band_next.empty()) {
    if (d.band_collect_ready) {
      push_scene_text_node(out, sc, f, "PlayerBar/TopRow/SP/Next_Level", "TopRow/SP/Next_Level", bar,
                           format1(text_of(pause_text::kCollectWristband), shift::core::upper_ascii(d.band_next)));
    } else {
      push_scene_text_node(out, sc, f, "PlayerBar/TopRow/SP/Next_Level", "TopRow/SP/Next_Level", bar, "Nxt Lvl",
                           left_bar ? 0.0f : 29.0f);
      if (d.band_hi > 0) {
        push_scene_text_node(out, sc, f, "PlayerBar/TopRow/SP/Points", "TopRow/SP/Points", bar,
                             thousands(std::max(0, d.band_hi - d.band_points)) + " PTS", left_bar ? 0.0f : 26.0f);
      }
    }
  }
}

void collect_button_bar_nodes(const ui::List& ui_list, std::vector<Fh1UiTextNode>& out) {
  for (const auto& hz : ui_list.hits()) {
    if (hz.group != ui4::kHitButton || hz.index < 0) continue;
    out.push_back({"ButtonBar/Prompt" + std::to_string(hz.index), "", {hz.x0, hz.y0, hz.x1, hz.y1}, true, {}});
  }
}

void collect_pause_text_nodes(const DriveHud& d, const PauseScreenHud& ps, const ui::List& ui_list, float w, float h,
                              std::vector<Fh1UiTextNode>& out) {
  for (const auto& hz : ui_list.hits()) {
    if (hz.group != ui::kHitRow || hz.index < 0 || size_t(hz.index) >= ps.rows.size()) continue;
    const char* slide = (hz.index == ps.selected)  ? "FOCUSED"
                        : (hz.index < ps.selected) ? "BLURREDABOVE"
                                                   : "BLURREDBELOW";
    out.push_back({"Option_List/Button" + std::to_string(hz.index) + "/Text",
                   ps.rows[size_t(hz.index)],
                   {hz.x0, hz.y0, hz.x1, hz.y1},
                   true,
                   slide});
  }
  collect_player_bar_nodes(d, kPauseScene, w, h, out);
  collect_button_bar_nodes(ui_list, out);
  std::string title, message;
  std::vector<std::pair<std::string, std::string>> prompts;
  if (pause_popup_text(ps, title, message, prompts)) {
    out.push_back({"Popup/Title", std::move(title), {0.25f * w, 0.35f * h, 0.75f * w, 0.42f * h}, true, {}});
    out.push_back({"Popup/Message", std::move(message), {0.25f * w, 0.42f * h, 0.75f * w, 0.56f * h}, true, {}});
  }
}

void collect_map_text_nodes(const DriveSession& s, const DriveHud& d, const ui::List& ui_list, float w, float h,
                            std::vector<Fh1UiTextNode>& out) {
  collect_player_bar_nodes(d, "H_MAP", w, h, out);
  collect_button_bar_nodes(ui_list, out);
  const MapPopupHud& p = s.map_screen_hud.popup;
  if (p.kind != MapPopupKind::kNone && !p.title.empty()) {
    const SceneFrame f = SceneScreen::frame(w, h);
    out.push_back({"Map/Popup/Title",
                   p.title,
                   {f.x(p.x - 95.0f), f.y(p.y - 135.0f), f.x(p.x + 95.0f), f.y(p.y - 45.0f)},
                   true,
                   {}});
  }
}

void collect_driving_text_nodes(const DriveSession& s, const DriveHud& d, const ui::List& ui_list, float w, float h,
                                std::vector<Fh1UiTextNode>& out) {
  if (d.minimap_visible && d.minimap_size > 0.0f) {
    out.push_back({"HUD/Minimap",
                   "",
                   {d.minimap_x, d.minimap_y, d.minimap_x + d.minimap_size, d.minimap_y + d.minimap_size},
                   true,
                   {}});
  }
  const double disp_speed = d.metric_units ? d.kmh : (d.kmh * 0.621371192);
  const std::string gear_str = (d.gear < 0) ? "R" : (d.gear == 0 ? "N" : std::to_string(d.gear));
  out.push_back({"HUD/Speedometer/Speed",
                 std::to_string(int(std::lround(disp_speed))),
                 {0.82f * w, 0.76f * h, 0.96f * w, 0.92f * h},
                 true,
                 {}});
  out.push_back({"HUD/Speedometer/Gear", gear_str, {0.848f * w, 0.835f * h, 0.873f * w, 0.875f * h}, true, {}});
  if (s.world_marker.visible && s.world_marker.in_range && !s.app.race) {
    float tx0 = w, ty0 = h, tx1 = 0.0f, ty1 = 0.0f;
    float px0 = w, py0 = h, px1 = 0.0f, py1 = 0.0f;
    for (const auto& it : ui_list.items()) {
      if (it.kind != ui::kImage || ((it.color >> 24) & 0xFFu) == 0u) continue;
      if (it.rect[1] < 0.15f * h || it.rect[3] > 0.45f * h) continue;
      if (it.rect[0] < 0.20f * w || it.rect[2] > 0.90f * w) continue;
      if (it.rect[1] >= 0.33f * h) {
        px0 = std::min(px0, it.rect[0]), py0 = std::min(py0, it.rect[1]);
        px1 = std::max(px1, it.rect[2]), py1 = std::max(py1, it.rect[3]);
      } else {
        tx0 = std::min(tx0, it.rect[0]), ty0 = std::min(ty0, it.rect[1]);
        tx1 = std::max(tx1, it.rect[2]), ty1 = std::max(ty1, it.rect[3]);
      }
    }
    if (tx1 <= tx0) {
      tx0 = s.world_marker.screen_x - 140.0f, ty0 = s.world_marker.screen_y - 40.0f;
      tx1 = s.world_marker.screen_x + 140.0f, ty1 = s.world_marker.screen_y;
    }
    if (px1 <= px0) {
      px0 = s.world_marker.screen_x - 100.0f, py0 = s.world_marker.screen_y;
      px1 = s.world_marker.screen_x + 100.0f, py1 = s.world_marker.screen_y + 28.0f;
    }
    if (!s.world_marker.title.empty()) {
      out.push_back({"WorldMarker/Title", s.world_marker.title, {tx0, ty0, tx1, ty1}, true, {}});
    }
    if (!s.world_marker.prompt.empty()) {
      out.push_back({"WorldMarker/Prompt", s.world_marker.prompt, {px0, py0, px1, py1}, true, {}});
    }
  }
}

void update_fh1test_world_marker(DriveSession& s, const ShowroomFrame& cam_frame) {
  s.world_marker = WorldMarkerHud{};
  if (!s.map_open) s.active_trigger = WorldTrigger{};
  if (s.app.race || s.app.show_title || s.menu.open || s.map_open ||
      (!s.app.have_career_catalog && !s.app.have_outposts) || s.app.width == 0 || s.app.height == 0)
    return;
  const drive::Vec3 at = s.vehicle.position();
  if (s.app.have_career_catalog)
    s.active_trigger = select_world_trigger(s.app.career_catalog, s.app.career, s.app.collected_wristband,
                                            s.app.current_pop_rank(), at.x, at.z);
  if (s.app.have_outposts) {
    for (const auto& op : s.app.outposts.outposts) {
      const double d = std::hypot(op.trigger.x - at.x, op.trigger.z - at.z);
      if (d > std::max(160.0, op.discovery_radius)) continue;
      const bool in_r = d <= op.trigger_radius;
      if (s.active_trigger.kind != WorldTrigger::kNone && !(in_r && !s.active_trigger.in_range) &&
          !(in_r == s.active_trigger.in_range && d < s.active_trigger.dist))
        continue;
      s.active_trigger = WorldTrigger{WorldTrigger::kOutpost, nullptr, nullptr, nullptr, in_r, d, &op};
    }
  }
  if (s.active_trigger.kind == WorldTrigger::kNone) return;
  std::array<double, 3> p{};
  if (s.active_trigger.kind == WorldTrigger::kOutpost && s.active_trigger.outpost) {
    const auto& op = *s.active_trigger.outpost;
    p = {op.trigger.x, op.trigger.y, op.trigger.z};
    s.world_marker.is_festival = true, s.world_marker.title = op.display_name;
    s.world_marker.sponsor = text_of({"Activities", "IDS_Description_GasStation", 0, "HORIZON OUTPOST"});
    s.world_marker.subtitle = s.world_marker.sponsor;
    s.world_marker.prompt = text_of(hud_text::kEnterNow);
    s.world_marker.icon = "ICONS/ACTIVATIONZONEICONS/HORIZONOUTPOST";
    s.world_marker.badge = s.app.outpost_progress.is_outpost_discovered(op.id) ? "HUB" : "NEW";
  } else if (s.active_trigger.site) {
    p = s.active_trigger.site->pos;
    s.world_marker.is_festival = true, s.world_marker.title = s.active_trigger.site->name;
    s.world_marker.subtitle = "HORIZON FESTIVAL", s.world_marker.prompt = "ENTER NOW";
  } else if (s.active_trigger.hub) {
    p = s.active_trigger.hub->trigger_pos;
    s.world_marker.title = "STREET RACE HUB " + std::to_string(s.active_trigger.hub->id);
    s.world_marker.subtitle = "STREET RACING", s.world_marker.prompt = "ENTER HUB";
  } else if (s.active_trigger.event) {
    const auto& ev = *s.active_trigger.event;
    p = ev.trigger_pos;
    const std::string ename = game_text(ev.name_ref);
    s.world_marker.title = (!ename.empty() && ename.rfind("_&", 0) != 0) ? ename : ev.horizon_id;
    s.world_marker.eligible = true;
    s.world_marker.subtitle = std::string(race::CareerCatalog::event_style_label(ev)) + "  \xE2\x80\xA2  " +
                              thousands(int64_t(ev.cash_prize)) + " Cr";
    s.world_marker.prompt = text_of(hud_text::kEnterNow);
    s.world_marker.sponsor = event_sponsor(ev.event_id);
    if (!s.world_marker.sponsor.empty()) {
      s.world_marker.title = event_name_without_sponsor(s.world_marker.title, s.world_marker.sponsor);
      s.world_marker.prompt = text_of(hud_text::kSignMeUp);
    }
    s.world_marker.icon = std::string("ICONS/ACTIVATIONZONEICONS/") + (ev.laps > 1 ? "CIRCUIT" : "P2P") +
                          std::to_string(std::clamp(ev.level + 1, 0, 7));
  }
  const float fw = float(s.app.width), fh = float(s.app.height);
  float sx = 0.5f * fw, sy = 0.35f * fh;
  const bool on = project_world_point(cam_frame, s.info, s.vehicle, p[0], p[1] + 2.6, p[2], fw, fh, sx, sy);
  if (on || s.active_trigger.in_range) {
    s.world_marker.visible = true, s.world_marker.in_range = s.active_trigger.in_range;
    s.world_marker.screen_x = on ? sx : 0.5f * fw, s.world_marker.screen_y = on ? sy : 0.32f * fh;
    s.world_marker.distance_m = s.active_trigger.dist;
  }
}

void fill_fh1test_player_bar(DriveSession& s, DriveHud& d) {
  d.car_name = car_name(s.app.car);
  if (!s.app.wristbands.levels.empty() && !s.app.campaign.ftc_active()) {
    const int cur = std::clamp(s.app.collected_wristband, 0, int(s.app.wristbands.levels.size()) - 1);
    const int pend = s.app.have_career_catalog ? s.app.career_catalog.pending_wristband(s.app.career.wristband_points,
                                                                                        s.app.collected_wristband)
                                               : -1;
    d.band_points = s.app.career.wristband_points, d.band_lo = s.app.wristbands.levels[size_t(cur)].first;
    d.band_hi = size_t(cur + 1) < s.app.wristbands.levels.size() ? s.app.wristbands.levels[size_t(cur + 1)].first : -1;
    d.band_name = game_text(s.app.wristbands.levels[size_t(cur)].second) + " WRISTBAND";
    d.band_level = cur + 1, d.band_collect_ready = pend >= 0;
    const int nxt = pend >= 0 ? pend : (cur + 1);
    if (nxt >= 0 && size_t(nxt) < s.app.wristbands.levels.size())
      d.band_next = game_text(s.app.wristbands.levels[size_t(nxt)].second);
  }
  int64_t cid = 0;
  int clid = 2;
  s.current_car_info(cid, clid);
  if (!s.app.class_bands.empty() && size_t(clid) < s.app.class_bands.size())
    d.car_class = s.app.class_bands[size_t(clid)].name;
  if (const garage::Car* sc = s.app.career_garage.selected_car(); sc && !s.app.class_bands.empty())
    d.car_pi = garage::shown_index(sc->performance_index, s.app.class_bands);
  else if (const auto* sp = s.app.have_career_catalog ? s.app.career_catalog.find_car(cid) : nullptr;
           sp && !s.app.class_bands.empty())
    d.car_pi = garage::shown_index(sp->stock_pi, s.app.class_bands);
}

void build_fh1test_ui_dump_list(DriveSession& s, double sim_now_s, ui::List& out_ui,
                                std::vector<Fh1UiTextNode>& out_text_nodes) {
  out_text_nodes.clear();
  if (!s.app.hud && !s.app.show_title && !s.menu.open && !s.map_open && !s.hub_menu.open()) return;
  const float w = float(s.app.width), h = float(s.app.height);
  if (s.hub_menu.open() && !s.menu.open) {
    HubMenuHud hm{};
    fill_hub_menu(s.hub_menu, hm);
    draw_hub_menu(out_ui, hm, w, h);
    for (const auto& hz : out_ui.hits()) {
      if (hz.group == ui::kHitRow && hz.index >= 0 && size_t(hz.index) < hm.rows.size()) {
        out_text_nodes.push_back({"HubMenu/Row" + std::to_string(hz.index),
                                  hm.rows[size_t(hz.index)],
                                  {hz.x0, hz.y0, hz.x1, hz.y1},
                                  true,
                                  {}});
      }
    }
    return;
  }
  DriveHud d{};
  d.kmh = std::fabs(s.vehicle.speed()) * 3.6, d.rpm = s.vehicle.rpm(), d.redline_rpm = s.vehicle.params().redline_rpm;
  d.gear = s.vehicle.gear(), d.time = s.app.show_title ? s.title_orbit_time : s.vehicle.time();
  d.metric_units = s.app.metric_units, d.speedo_mode = s.live_hud_speedo_mode, d.hud = s.live_hud;
  d.credits = s.app.career.credits, d.popularity_rank = s.app.current_pop_rank();
  PauseScreenHud ps{};
  std::vector<SponsorChallengeRow> ps_sponsors;
  TitleScreenHud ts{};
  if (s.map_open && s.map_overlay.active) {
    s.map_screen_fill();
    s.map_overlay.screen = &s.map_screen_hud, d.map_overlay = &s.map_overlay, d.driving = false;
    fill_fh1test_player_bar(s, d);
  } else if (s.menu.open) {
    fill_pause_screen(s.menu, sim_now_s, ps);
    ps.rally_champion = s.app.rally_catalog.loaded && s.app.rally_catalog.champion_unlocked(s.app.saved);
    if (s.menu.screen == PauseMenu::Screen::kSponsorChallenges && s.app.have_skills_data)
      ps_sponsors = s.sponsor_rows(), ps.sponsors = &ps_sponsors;
    d.pause = true, d.driving = false, d.pause_screen = &ps;
    fill_fh1test_player_bar(s, d);
  } else if (s.app.show_title) {
    ts.active = true, ts.menu = s.app.title, d.title_screen = &ts, d.driving = false;
  } else {
    d.driving = true;
    if (s.mm_size > 0.0f) {
      out_ui.image(s.mm_x, s.mm_y, s.mm_x + s.mm_size, s.mm_y + s.mm_size, s.mm_uv);
      d.minimap_visible = true, d.minimap_x = s.mm_x, d.minimap_y = s.mm_y, d.minimap_size = s.mm_size;
    }
    if (s.world_marker.visible && !s.app.race) d.world_marker = &s.world_marker;
  }
  build_drive_hud(out_ui, d, w, h);
  if (d.driving && s.radio_popup_gpu.alpha > 0.005f) draw_radio_popup_gpu(out_ui, s.radio_popup_gpu, w, h);

  if (d.pause && d.pause_screen) {
    collect_pause_text_nodes(d, ps, out_ui, w, h, out_text_nodes);
  } else if (s.map_open && s.map_overlay.active) {
    collect_map_text_nodes(s, d, out_ui, w, h, out_text_nodes);
  } else if (d.driving) {
    collect_driving_text_nodes(s, d, out_ui, w, h, out_text_nodes);
  }
}

}  // namespace

double fh1test_sim_now_s(double sim_t_s) {
  using Clock = std::chrono::steady_clock;
  static const Clock::time_point kSimEpoch{};
  const auto sim_tp = kSimEpoch + std::chrono::microseconds(std::llround(sim_t_s * 1e6));
  return std::chrono::duration<double>(sim_tp.time_since_epoch()).count();
}

bool write_ui_tree_json(const std::filesystem::path& path, std::string_view capture_name, uint64_t frame,
                        uint32_t width, uint32_t height, std::span<const ui::Instance> items, std::string& error,
                        std::span<const Fh1UiTextNode> text_nodes) {
  std::ofstream out;
  if (!open_dump_file(path, out, "UI tree JSON", error)) return false;
  const size_t total_nodes = text_nodes.size() + items.size();
  out << "{\n  \"schema\": \"shift-engine.ui-tree.v1\",\n  \"capture\": \"" << json_escape(capture_name)
      << "\",\n  \"frame\": " << frame << ",\n  \"width\": " << width << ",\n  \"height\": " << height
      << ",\n  \"node_count\": " << total_nodes << ",\n  \"nodes\": [\n";
  size_t emitted = 0;
  for (const auto& tn : text_nodes) {
    char bbox[128];
    std::snprintf(bbox, sizeof(bbox), "[%.2f,%.2f,%.2f,%.2f]", tn.screen_bbox[0], tn.screen_bbox[1], tn.screen_bbox[2],
                  tn.screen_bbox[3]);
    out << "    {\"path\":\"" << json_escape(tn.path)
        << "\",\"kind\":\"text\",\"visible\":" << (tn.visible ? "true" : "false") << ",\"screen_bbox\":" << bbox
        << ",\"text\":\"" << json_escape(tn.text) << "\"";
    if (!tn.active_bgf_slide.empty()) {
      out << ",\"active_bgf_slide\":\"" << json_escape(tn.active_bgf_slide) << "\"";
    }
    out << "}" << (++emitted < total_nodes ? "," : "") << "\n";
  }
  for (size_t i = 0; i < items.size(); ++i) {
    const auto& it = items[i];
    const char* kind = ui_kind_name(it.kind);
    const bool visible = ((it.color >> 24) & 0xFFu) != 0u;
    char tex_id[96] = "", row[640];
    if (it.kind == ui::kImage || it.kind == ui::kImageMasked)
      std::snprintf(tex_id, sizeof(tex_id), "atlas:%.4f,%.4f,%.4f,%.4f", it.q[0], it.q[1], it.q[2], it.q[3]);
    const float bx0 = std::min(it.rect[0], it.rect[2]);
    const float by0 = std::min(it.rect[1], it.rect[3]);
    const float bx1 = std::max(it.rect[0], it.rect[2]);
    const float by1 = std::max(it.rect[1], it.rect[3]);
    std::snprintf(row, sizeof(row),
                  "    {\"index\":%zu,\"path\":\"draw/%s/%zu\",\"kind\":\"%s\",\"visible\":%s,"
                  "\"x0\":%.2f,\"y0\":%.2f,\"x1\":%.2f,\"y1\":%.2f,\"screen_bbox\":[%.2f,%.2f,%.2f,%.2f],"
                  "\"color\":\"0x%08X\",\"opacity\":%.4f,\"texture_id\":\"%s\"}%s\n",
                  i, kind, i, kind, visible ? "true" : "false", bx0, by0, bx1, by1, bx0, by0, bx1, by1, it.color,
                  double((it.color >> 24) & 0xFFu) / 255.0, tex_id, (++emitted < total_nodes) ? "," : "");
    out << row;
  }
  out << "  ]\n}\n";
  return bool(out);
}

bool write_ui_alpha_mask_png(const std::filesystem::path& path, uint32_t width, uint32_t height,
                             std::span<const ui::Instance> items, std::string& error) {
  if (width == 0 || height == 0) {
    error = "invalid mask dimensions";
    return false;
  }
  if (path.has_parent_path()) {
    std::error_code ec;
    std::filesystem::create_directories(path.parent_path(), ec);
  }
  const size_t pixels = size_t(width) * size_t(height);
  std::vector<uint8_t> raster(pixels * 4u, 0u), mask(pixels * 4u, 0u);
  const bool no_cpu_atlas = ui::gpu_atlas_mode() || ui::atlas_cpu_bytes() == 0;
  if (!items.empty() && !no_cpu_atlas) ui::rasterize(items, raster, width, height);
  if (!items.empty() && no_cpu_atlas) {
    std::vector<ui::Instance> shapes;
    for (const ui::Instance& it : items) {
      if (it.kind != ui::kImage && it.kind != ui::kImageMasked) {
        shapes.push_back(it);
        continue;
      }
      if ((it.color >> 24) == 0u) continue;
      const int x0 = std::max(0, int(std::floor(it.rect[0]))), y0 = std::max(0, int(std::floor(it.rect[1])));
      const int x1 = std::min(int(width), int(std::ceil(it.rect[2]))),
                y1 = std::min(int(height), int(std::ceil(it.rect[3])));
      for (int y = y0; y < y1; ++y)
        for (int x = x0; x < x1; ++x) raster[(size_t(y) * width + size_t(x)) * 4u + 3u] = 255u;
    }
    if (!shapes.empty()) ui::rasterize(shapes, raster, width, height);
  }
  for (size_t i = 0; i < pixels; ++i) {
    const uint8_t* s = &raster[i * 4u];
    const uint8_t v = (s[3] >= kUiMaskAlphaThreshold || s[0] >= kUiMaskAlphaThreshold ||
                       s[1] >= kUiMaskAlphaThreshold || s[2] >= kUiMaskAlphaThreshold)
                          ? 255u
                          : 0u;
    mask[i * 4u + 0u] = mask[i * 4u + 1u] = mask[i * 4u + 2u] = v;
    mask[i * 4u + 3u] = 255u;
  }
  if (!write_png(path.string(), width, height, 4, mask.data())) {
    error = "cannot write UI alpha mask PNG: " + path.string();
    return false;
  }
  return true;
}

bool write_ui_alpha_mask_gpu(Renderer& renderer, const std::filesystem::path& path, uint32_t width, uint32_t height,
                             std::span<const ui::Instance> items, bool map_open, std::string& error) {
  if (width == 0 || height == 0) {
    error = "invalid mask dimensions";
    return false;
  }
  if (!map_open && renderer.last_ui_shape_count() == 0u) {
    return write_solid_mask_png(path, width, height, 0u, error);
  }
  if (renderer.hdr_active() != modern::HdrMode::kOff) {
    return write_ui_alpha_mask_png(path, width, height, items, error);
  }
  const bool prev_skip = renderer.skip_scene();
  renderer.set_skip_scene(true);
  renderer.set_overlay_scaled(std::vector<uint8_t>{0u, 0u, 0u, 0u}, 1u, 1u, 0, 0, width, height, 0);
  std::vector<uint8_t> ui_rgba;
  std::string gpu_err;
  const bool gpu_ok = renderer.render_offscreen(FrameConstants{}, width, height, ui_rgba, gpu_err);
  renderer.set_overlay({}, 0, 0, 0, 0, 0);
  renderer.set_skip_scene(prev_skip);
  const size_t pixels = size_t(width) * size_t(height);
  if (!gpu_ok || ui_rgba.size() < pixels * 4u) {
    return write_ui_alpha_mask_png(path, width, height, items, error);
  }
  if (path.has_parent_path()) {
    std::error_code ec;
    std::filesystem::create_directories(path.parent_path(), ec);
  }
  std::vector<uint8_t> mask(pixels * 4u, 255u);
  for (size_t i = 0; i < pixels; ++i) {
    const uint8_t* s = &ui_rgba[i * 4u];
    const uint8_t v = (s[3] >= kUiMaskAlphaThreshold || s[0] >= kUiMaskAlphaThreshold ||
                       s[1] >= kUiMaskAlphaThreshold || s[2] >= kUiMaskAlphaThreshold)
                          ? 255u
                          : 0u;
    mask[i * 4u + 0u] = mask[i * 4u + 1u] = mask[i * 4u + 2u] = v;
    mask[i * 4u + 3u] = 255u;
  }
  if (!write_png(path.string(), width, height, 4, mask.data())) {
    error = "cannot write UI alpha mask PNG: " + path.string();
    return false;
  }
  return true;
}

void prepare_fh1test_audio_mix(DriveSession& s, bool script_has_audio_capture) {
  const bool want_audio = script_has_audio_capture || !s.app.audio_out.empty() || s.app.audio_mix;
  if (!want_audio) return;
  if ((script_has_audio_capture || s.app.audio_mix) && s.app.audio_host.has_audio()) {
    const auto game_root = s.app.game_root_of();
    const auto sfx_cache = !s.app.sound_dir.empty() ? s.app.sound_dir : (s.app.state_root / "sound-cache");
    if (!game_root.empty()) {
      s.app.audio_host.init_sfx(game_root, sfx_cache, s.app.audio_host.car_burble_bank(), s.app.state_root);
      s.app.audio_host.init_acoustics(game_root, sfx_cache, s.app.world_dir, s.app.rally_catalog.package_dir, false);
    }
  }
  if (s.app.audio_host.sfx_decoding()) {
    const auto w0 = std::chrono::steady_clock::now();
    while (s.app.audio_host.sfx_decoding() && std::chrono::steady_clock::now() - w0 < std::chrono::seconds(240))
      std::this_thread::sleep_for(std::chrono::milliseconds(50));
    std::printf("fh1test audio: sfx banks ready after %.1f s\n",
                std::chrono::duration<double>(std::chrono::steady_clock::now() - w0).count());
  }
}

void prewarm_fh1test_audio(DriveSession& s, int frames) {
  if (frames <= 0 || !s.app.audio_host.has_audio()) return;
  const int samples_per_frame = AudioHost::kAudioRate / 60;
  const audio::View view = s.audio_view();
  const audio::EnginePlayer::Update eng = s.sound_inputs(view);
  audio::VehicleAudioState vst{};
  fill_focus_audio_state(s.vehicle, eng, s.host.collision, s.app.audio_host, vst);
  vst.cockpit_view = (view == audio::View::kCockpit);
  const drive::Vec3 vp = s.vehicle.position();
  const drive::Vec3 vf = drive::rotate(s.vehicle.orientation(), {0.0, 0.0, 1.0});
  const float heading = float(std::atan2(vf.x, vf.z));
  std::vector<float> scratch(2u * size_t(samples_per_frame), 0.0f);
  for (int i = 0; i < frames; ++i) {
    s.app.audio_host.update_vehicle(vst, s.app.race != nullptr, false, false, 0);
    s.app.audio_host.update_world_acoustics(float(vp.x), float(vp.y), float(vp.z), heading);
    s.app.audio_host.render_offline(eng, scratch.data(), samples_per_frame);
  }
}

void step_fh1test_audio_capture(DriveSession& s, bool script_has_audio_capture, double& audio_capture_remaining_s) {
  if (audio_capture_remaining_s <= 0.0 || !s.app.audio_host.has_audio()) return;
  const audio::View view = s.audio_view();
  const audio::EnginePlayer::Update eng = s.sound_inputs(view);
  if (s.app.audio_mix || script_has_audio_capture) {
    audio::VehicleAudioState vst{};
    fill_focus_audio_state(s.vehicle, eng, s.host.collision, s.app.audio_host, vst);
    vst.cockpit_view = (view == audio::View::kCockpit);
    s.app.audio_host.update_vehicle(vst, s.app.race != nullptr, false, false, 0);
    const drive::Vec3 vp = s.vehicle.position(), vf = drive::rotate(s.vehicle.orientation(), {0.0, 0.0, 1.0});
    s.app.audio_host.update_world_acoustics(float(vp.x), float(vp.y), float(vp.z), float(std::atan2(vf.x, vf.z)));
  }
  const int frames = int(std::lround(AudioHost::kAudioRate * drive::Vehicle::kStep));
  const size_t at = s.audio_track.size();
  s.audio_track.resize(at + 2u * size_t(frames), 0.0f);
  s.app.audio_host.render_offline(eng, s.audio_track.data() + at, frames);
  audio_capture_remaining_s = std::max(0.0, audio_capture_remaining_s - drive::Vehicle::kStep);
}

void prepare_fh1test_capture_ui(DriveSession& s, const ShowroomFrame& cam_frame, double logical_dt, double sim_t_s,
                                ui::List& out_ui, std::vector<Fh1UiTextNode>& out_text_nodes) {
  const double sim_now_s = fh1test_sim_now_s(sim_t_s);
  if (s.menu.open) s.menu.note_shown(sim_now_s);
  update_fh1test_world_marker(s, cam_frame);
  s.host.renderer.set_skip_scene(s.map_open);
  s.host.showroom.set_scene_frozen(s.menu.open || s.hub_menu.open() || s.settings_page.is_open() ||
                                   s.career_page.is_open() || s.events_page.is_open());
  if (s.map_open && s.app.map_view.ready()) {
    s.map_screen_step(logical_dt, 0.0f, 0.0f, 0.0f);
    MapScene ms = s.map_scene();
    s.cached_map_markers = ms.markers, ms.filter = s.map_filter;
    s.update_map_selection();
    ms.selected_marker = s.map_selected_marker;
    s.map_anim_fill(ms);
    HudImage img =
        s.app.map_view.pause_map(ms, int(s.app.width), int(s.app.height), s.map_zoom, s.map_cx, s.map_cz, true);
    s.host.renderer.set_overlay_scaled(std::move(img.rgba), img.width, img.height, 0, 0, s.app.width, s.app.height, 2);
    s.set_hud(int(s.app.width), int(s.app.height), "", nullptr);
  } else {
    const bool modal = fh1test_is_sim_paused(s);
    if (s.app.hud || modal) {
      if (s.app.hud && !modal) {
        s.set_minimap(int(s.app.height), true, int(s.app.width));
        s.set_radio_popup(int(s.app.height));
      }
      s.set_hud(int(s.app.width), int(s.app.height), "", &s.menu);
    } else {
      s.host.renderer.set_ui({});
    }
  }
  build_fh1test_ui_dump_list(s, sim_now_s, out_ui, out_text_nodes);
  // Keep pause menu animation 100% deterministic on the rendered GPU frame as
  // well as in `.ui.json` / `.mask.png` (independent of host wall-clock speed).
  if (s.menu.open && !s.map_open) {
    upload_ui_atlas(s.host.renderer, false);
    s.host.renderer.set_ui(out_ui.items());
  }
}

bool write_fh1test_capture_ui_outputs(DriveSession& s, std::string_view capture_name, uint64_t frame,
                                      const std::filesystem::path& ui_json_path,
                                      const std::filesystem::path& mask_png_path, const ui::List& capture_ui,
                                      std::span<const Fh1UiTextNode> text_nodes, std::string& error) {
  if (!write_ui_tree_json(ui_json_path, capture_name, frame, s.app.width, s.app.height, capture_ui.items(), error,
                          text_nodes)) {
    return false;
  }
  return write_ui_alpha_mask_gpu(s.host.renderer, mask_png_path, s.app.width, s.app.height, capture_ui.items(),
                                 s.map_open, error);
}

}  // namespace carview
