#include "titles/fh2/fh2_retail_ui_internal.h"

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

#include "game_hud.h"
#include "hud_scene.h"
#include "scene_screen.h"
#include "scene_timeline.h"
#include "shift/core/string_utils.h"
#include "titles/fh2/fh2_retail_ui_tiles.h"
#include "traffic/roads.h"
#include "ui4_chrome.h"

namespace carview {
using shift::core::iends_with_ascii;
using shift::core::lower_ascii;
using namespace fh2ui;
namespace fh2ui {
void draw_fh2_map_pois_and_player(ui::List& out_ui, const Fh2RetailMenuContext& ctx,
                                  const Fh2RetailUiBridge* retail_bridge,
                                  const std::array<std::array<float, 2>, 6>& hub_uv, int sel_idx, int filter_mode,
                                  float vis_u0, float vis_v0, float vis_u1, float vis_v1, float fw, float fh,
                                  float sc_val) {
  auto uv_to_screen = [&](float u, float v) -> std::array<float, 2> {
    return {((u - vis_u0) / std::max(1e-4f, vis_u1 - vis_u0)) * fw,
            ((v - vis_v0) / std::max(1e-4f, vis_v1 - vis_v0)) * fh};
  };
  const bool have_icons = retail_bridge && retail_bridge->has_icon_sheet_large;
  auto draw_sheet_icon = [&](float sx, float sy, float half_sz, int cx, int cy, uint32_t tint) {
    if (!have_icons) return false;
    out_ui.image(sx - half_sz, sy - half_sz, sx + half_sz, sy + half_sz,
                 map_icon_cell_uv(retail_bridge->icon_sheet_large_uv, cx, cy), tint);
    return true;
  };
  for (const auto& poi : ctx.map_pois) {
    const bool is_hub_or_event = (poi.kind == 0u || poi.kind == 5u || poi.kind == 6u);
    const bool is_collectible = (poi.kind == 1u || poi.kind == 2u || poi.kind == 3u || poi.kind == 4u);
    if ((filter_mode == 1 && !is_hub_or_event) || (filter_mode == 2 && !is_collectible) || poi.kind == 0u) continue;
    float pu = 0.0f, pv = 0.0f;
    if (!fh2_map_world_to_uv(poi.x, poi.z, pu, pv)) continue;
    const auto p = uv_to_screen(pu, pv);
    if (p[0] < 18.0f * sc_val || p[0] > fw - 18.0f * sc_val || p[1] < 72.0f * sc_val || p[1] > fh - 72.0f * sc_val) {
      continue;
    }
    int icx = 5, icy = 0;
    uint32_t fb_col = ui::rgba(255, 255, 255, 240);
    float icon_r = 14.0f * sc_val;
    if (poi.kind == 1u) {
      icx = poi.completed ? 0 : 1;
      icy = 3;
      fb_col = ui::rgba(36, 214, 248, 245);
    } else if (poi.kind == 2u) {
      icx = poi.completed ? 1 : 0;
      icy = 4;
      fb_col = ui::rgba(255, 188, 52, 245);
      icon_r = 16.0f * sc_val;
    } else if (poi.kind == 3u) {
      icx = poi.completed ? 7 : 6;
      icy = 3;
      fb_col = ui::rgba(246, 134, 18, 240);
      icon_r = 12.0f * sc_val;
    } else if (poi.kind == 4u) {
      icx = poi.completed ? 4 : 3;
      icy = 1;
      fb_col = ui::rgba(146, 86, 255, 240);
      icon_r = 12.0f * sc_val;
    } else if (poi.kind == 5u) {
      icx = 1;
      icy = 1;
      fb_col = ui::rgba(255, 206, 46, 250);
      icon_r = 16.0f * sc_val;
    } else if (poi.kind == 6u) {
      icx = 4;
      icy = 2;
      fb_col = ui::rgba(244, 58, 98, 255);
      icon_r = 19.0f * sc_val;
    }
    const uint32_t tint = poi.completed ? ui::rgba(195, 200, 210, 220) : ui::rgba(255, 255, 255, 255);
    if (!draw_sheet_icon(p[0], p[1], icon_r, icx, icy, tint)) {
      out_ui.circle(p[0], p[1], icon_r * 0.55f, ui::rgba(10, 14, 22, 220));
      out_ui.circle(p[0], p[1], icon_r * 0.42f, fb_col);
    }
  }
  for (int i = 0; i < 6; ++i) {
    const auto p = uv_to_screen(hub_uv[size_t(i)][0], hub_uv[size_t(i)][1]);
    if (p[0] < 16.0f * sc_val || p[0] > fw - 16.0f * sc_val || p[1] < 64.0f * sc_val || p[1] > fh - 64.0f * sc_val)
      continue;
    const float icon_r = 18.0f * sc_val;
    out_ui.add_hit(p[0] - icon_r, p[1] - icon_r, p[0] + icon_r, p[1] + icon_r, kFh2HitMapHub, i);
  }
  float pu = hub_uv[size_t(sel_idx)][0];
  float pv = hub_uv[size_t(sel_idx)][1];
  if (std::fabs(ctx.map_player_x) > 1e-2f || std::fabs(ctx.map_player_z) > 1e-2f) {
    (void)fh2_map_world_to_uv(double(ctx.map_player_x), double(ctx.map_player_z), pu, pv);
  }
  const auto pp = uv_to_screen(pu, pv);
  if (pp[0] >= 12.0f * sc_val && pp[0] <= fw - 12.0f * sc_val && pp[1] >= 56.0f * sc_val &&
      pp[1] <= fh - 56.0f * sc_val) {
    if (!draw_sheet_icon(pp[0], pp[1], 15.0f * sc_val, 2, 3, ui::rgba(255, 224, 72, 255))) {
      out_ui.circle(pp[0], pp[1], 8.5f * sc_val, ui::rgba(255, 206, 48, 245));
      out_ui.line(pp[0], pp[1] - 6.0f * sc_val, pp[0] - 4.5f * sc_val, pp[1] + 4.0f * sc_val, 2.2f * sc_val,
                  ui::rgba(16, 20, 28, 255));
      out_ui.line(pp[0], pp[1] - 6.0f * sc_val, pp[0] + 4.5f * sc_val, pp[1] + 4.0f * sc_val, 2.2f * sc_val,
                  ui::rgba(16, 20, 28, 255));
    }
  }
}

bool draw_fh2_map_scene_chrome(const Fh2RetailMenuContext& ctx, const SceneFrame& f, float fw, float fh,
                               ui::List& out_ui) {
  SceneScreen sc("H_MAP");
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  sc.bindings().fit_text = false;
  if (const fh1::UiScene* raw_sc = sd.scene()) {
    for (size_t ni = 0; ni < raw_sc->nodes.size(); ++ni) {
      const int oi = raw_sc->nodes[ni].object_index;
      if (oi < 0 || size_t(oi) >= raw_sc->objects.size()) continue;
      const auto& obj = raw_sc->objects[size_t(oi)];
      if (obj.kind != fh1::UiObjectKind::kModel || obj.name == "ButtonGrad") continue;
      const auto r = sd.rect(int(ni));
      if (std::fabs(r[2] - r[0]) > 700.0f && std::fabs(r[3] - r[1]) > 380.0f) sc.hide(int(ni));
    }
  }
  if (const int ov = sc.node("MAP_OVERLAY"); ov >= 0) {
    sc.show(ov, 1.0f);
    sc.hide(child(sd, ov, "CURSOR_WINDOW"));
    sc.hide(child(sd, ov, "CURSOR"));
    sc.hide(child(sd, ov, "CURSOR_SNAP"));
    sc.hide(child(sd, ov, "CONTEXT_POPUP"));
    sc.hide(child(sd, ov, "STATISTICS"));
    if (const int det = child(sd, ov, "DETAIL"); det >= 0) {
      for (int c : sd.children_of(det)) sc.hide(c);
    }
  }
  prepare_inline_button_bar(sc, sc.node("ButtonBar"));
  bind_anthem_player_bar(sc, sc.node("PlayerBar"), ctx);
  sc.hide(sc.node("Tip"));
  const int drawn = sc.draw(out_ui, f);
  draw_fh2_help_bar(out_ui, fw, fh,
                    {{"A", loc_table(ctx.loc, "HelpButtons", "IDS_SetDestination", "Set Route")},
                     {"B", loc_table(ctx.loc, "Map", "IDS_ExitMap", "Exit Map")},
                     {"LB", loc_table(ctx.loc, "Map", "IDS_Filter", "Filter")}});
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

  const auto mf = fh2_default_map_framing(mstate.zoom, pan_u, pan_v);
  const float center_u = mf[0];
  const float center_v = mf[1];
  const float half_u = mf[2];
  const float half_v = mf[3];
  const float vis_u0 = center_u - half_u;
  const float vis_u1 = center_u + half_u;
  const float vis_v0 = center_v - half_v;
  const float vis_v1 = center_v + half_v;

  auto uv_to_screen = [&](float u, float v) -> std::array<float, 2> {
    const float nu = (u - vis_u0) / std::max(1e-4f, vis_u1 - vis_u0);
    const float nv = (v - vis_v0) / std::max(1e-4f, vis_v1 - vis_v0);
    return {nu * fw, nv * fh};
  };

  auto retail_bridge = fh2ui::active_bridge();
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
  draw_fh2_map_roads_and_player(out_ui, ctx, vis_u0, vis_v0, vis_u1, vis_v1, fw, fh, sc_val);
  out_ui.fullscreen_band(0.0f, 0.0f, fw, 92.0f * sc_val, ui::rgba(8, 12, 20, 130), ui::rgba(8, 12, 20, 0));
  out_ui.fullscreen_band(0.0f, fh - 96.0f * sc_val, fw, fh, ui::rgba(8, 12, 20, 0), ui::rgba(8, 12, 20, 115));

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

  draw_fh2_map_pois_and_player(out_ui, ctx, retail_bridge.get(), hub_uv, sel_idx, filter_mode, vis_u0, vis_v0, vis_u1,
                               vis_v1, fw, fh, sc_val);
  const bool drew_chrome = draw_fh2_map_scene_chrome(ctx, f, fw, fh, out_ui);
  return drew_bg || drew_chrome;
}

}  // namespace fh2ui
}  // namespace carview
