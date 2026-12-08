#include "titles/fh2/fh2_retail_ui_internal.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "scene_screen.h"
#include "shift/core/string_utils.h"
#include "titles/fh2/fh2_garage_flow.h"
#include "titles/fh2/fh2_retail_ui_tiles.h"
#include "ui/car_stat_widgets.h"
#include "ui4_chrome.h"

namespace carview {
using shift::core::iends_with_ascii;
using shift::core::lower_ascii;
using namespace fh2ui;
namespace fh2ui {
// --- Newly Wired Retail Anark Scenes: Upgrades/Tuning, Paint/Livery, Wheelspin ---

void draw_fh2_upgrade_list(ui::List& out_ui, const MultiGameShell& shell, const Fh2RetailMenuContext& ctx, float lx0,
                           float list_y0, float lw, float s) {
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
  const float row_h = 46.0f * s, row_step = 51.0f * s;
  for (size_t i = 0; i < 8u; ++i) {
    const float ry = list_y0 + 14.0f * s + float(i) * row_step;
    const bool focused = (i == sel);
    const int tier = std::clamp(shell.upgrade_tier(i), 0, 3);
    out_ui.rect(lx0 + 14.0f * s, ry, lx0 + lw - 14.0f * s, ry + row_h,
                focused ? ui::rgba(246, 134, 18, 242) : ui::rgba(24, 30, 44, 218), 4.0f * s);
    out_ui.add_hit(lx0 + 14.0f * s, ry, lx0 + lw - 14.0f * s, ry + row_h, ui::kHitRow, int(i));

    ui::TextStyle nst{.size = 14.0f * s, .color = ui::rgba(255, 255, 255, 255), .font = ui::Font::kE};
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
}

void draw_fh2_tuning_list(ui::List& out_ui, const MultiGameShell& shell, const Fh2RetailMenuContext& ctx, float lx0,
                          float list_y0, float lw, float s) {
  const auto& t = shell.tuning();
  struct TuneRow {
    std::string name;
    double val, lo, hi;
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
  const float row_h = 52.0f * s, row_step = 58.0f * s;
  for (size_t i = 0; i < trows.size(); ++i) {
    const float ry = list_y0 + 14.0f * s + float(i) * row_step;
    const bool focused = (i == sel);
    out_ui.rect(lx0 + 14.0f * s, ry, lx0 + lw - 14.0f * s, ry + row_h,
                focused ? ui::rgba(246, 134, 18, 232) : ui::rgba(24, 30, 44, 218), 4.0f * s);
    out_ui.add_hit(lx0 + 14.0f * s, ry, lx0 + lw - 14.0f * s, ry + row_h, ui::kHitRow, int(i));
    ui::TextStyle nst{.size = 13.0f * s, .color = ui::rgba(255, 255, 255, 255), .font = ui::Font::kE};
    out_ui.text(lx0 + 26.0f * s, ry + 8.0f * s, trows[i].name, nst);
    ui::TextStyle vst = nst;
    vst.align = ui::Align::kRight;
    vst.color = focused ? ui::rgba(255, 255, 255, 255) : ui::rgba(255, 214, 72, 250);
    out_ui.text(lx0 + lw - 48.0f * s, ry + 8.0f * s, trows[i].fmt, vst);
    const float sx0 = lx0 + 26.0f * s, sx1 = lx0 + lw - 48.0f * s, sy0 = ry + 32.0f * s;
    const float frac =
        float(std::clamp((trows[i].val - trows[i].lo) / std::max(1e-4, trows[i].hi - trows[i].lo), 0.0, 1.0));
    out_ui.rect(sx0, sy0, sx1, sy0 + 7.0f * s, ui::rgba(10, 14, 22, 210), 3.5f * s);
    out_ui.rect(sx0, sy0, sx0 + (sx1 - sx0) * frac, sy0 + 7.0f * s,
                focused ? ui::rgba(255, 255, 255, 245) : ui::rgba(246, 134, 18, 245), 3.5f * s);
    const float alx = lx0 + lw - 38.0f * s, arx = lx0 + lw - 22.0f * s;
    out_ui.add_hit(sx0, sy0 - 6.0f * s, 0.5f * (sx0 + sx1), ry + row_h, ui::kHitStepLeft, int(i));
    out_ui.add_hit(0.5f * (sx0 + sx1), sy0 - 6.0f * s, arx + 8.0f * s, ry + row_h, ui::kHitStepRight, int(i));
    ui4::opt_arrow(out_ui, alx, ry + 15.0f * s, 11.0f * s, -1, ui::rgba(255, 255, 255, 220));
    ui4::opt_arrow(out_ui, arx, ry + 15.0f * s, 11.0f * s, +1, ui::rgba(255, 255, 255, 220));
  }
}

void draw_fh2_car_stats_card(ui::List& out_ui, const MultiGameShell& shell, const Fh2RetailMenuContext& ctx,
                             const SceneFrame& f, float list_y0) {
  const float s = f.s;
  const float rx0 = f.x(848.0f), ry0 = list_y0, rw = 356.0f * s, rh = 310.0f * s;
  out_ui.shadow(rx0, ry0, rx0 + rw, ry0 + rh, ui::rgba(0, 0, 0, 155), 6.0f * s, 12.0f * s);
  out_ui.rect(rx0, ry0, rx0 + rw, ry0 + rh, ui::rgba(14, 18, 28, 232), 6.0f * s);
  out_ui.rect(rx0, ry0, rx0 + rw, ry0 + 3.0f * s, ui::rgba(246, 134, 18, 255));
  out_ui.frame(rx0, ry0, rx0 + rw, ry0 + rh, ui::rgba(255, 255, 255, 52), 1.0f * s, 6.0f * s);

  const ShellCarEntry* car = shell.active_car();
  const std::string cname = car ? car->display_name : ctx.car_name;
  const std::string ccls = car ? car->class_letter : ctx.car_class;
  const int cpi = car ? car->current_pi : ctx.car_pi;
  const std::array<float, 5> stats = car ? car->stats_0_10 : std::array<float, 5>{7.2f, 6.8f, 7.6f, 7.1f, 6.9f};

  ui::TextStyle hst{.size = 15.0f * s, .color = ui::rgba(255, 255, 255, 255), .font = ui::Font::kE};
  out_ui.text(rx0 + 18.0f * s, ry0 + 16.0f * s, upper_utf8(cname), hst);
  ui_widgets::draw_car_class_badge(out_ui, rx0 + 18.0f * s, ry0 + 40.0f * s, 22.0f * s, ccls, cpi, false);
  ui_widgets::draw_car_stat_block_5(out_ui, rx0 + 18.0f * s, ry0 + 76.0f * s, rw - 36.0f * s, 42.0f * s, stats, stats,
                                    false, s);
}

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

  if (tab == 0)
    draw_fh2_upgrade_list(out_ui, shell, ctx, lx0, list_y0, lw, s);
  else
    draw_fh2_tuning_list(out_ui, shell, ctx, lx0, list_y0, lw, s);

  draw_fh2_car_stats_card(out_ui, shell, ctx, f, list_y0);

  draw_fh2_help_bar(out_ui, fw, fh,
                    {{"A", tab == 0 ? loc_upper(ctx.loc, "HelpButtons", "IDS_Install", "INSTALL")
                                    : loc_upper(ctx.loc, "Upgrades", "IDS_ApplySave", "SAVE TUNE")},
                     {"LB", loc_upper(ctx.loc, "Common", "IDS_PrevTab", "PREV TAB")},
                     {"RB", loc_upper(ctx.loc, "Common", "IDS_NextTab", "NEXT TAB")},
                     {"B", loc_upper(ctx.loc, "HelpButtons", "IDS_Back", "BACK")}});
  return true;
}

void draw_fh2_paint_tab_body(ui::List& out_ui, const MultiGameShell& shell, const Fh2RetailMenuContext& ctx, int tab,
                             float lx0, float panel_y0, float lw, float s) {
  static constexpr std::array<const char*, 5> kFinishes = {"MANUFACTURER", "METALLIC", "MATTE", "PEARL", "TWO-TONE"};
  static constexpr std::array<const char*, 10> kSwatches = {
      "ROSSO CORSA",  "RACING BLUE",  "PAPAYA ORANGE", "PEARL WHITE",   "RACING YELLOW",
      "RACING GREEN", "CARBON MATTE", "GULF BLUE",     "LIQUID SILVER", "MIDNIGHT VIOLET",
  };
  static constexpr std::array<uint32_t, 10> kSwatchCol = {
      ui::rgba(209, 28, 31, 255),   ui::rgba(20, 76, 199, 255),   ui::rgba(245, 112, 15, 255),
      ui::rgba(240, 242, 247, 255), ui::rgba(242, 199, 20, 255),  ui::rgba(15, 82, 46, 255),
      ui::rgba(33, 36, 41, 255),    ui::rgba(107, 191, 235, 255), ui::rgba(189, 199, 212, 255),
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
    out_ui.text(lx0 + 26.0f * s, ry + 8.0f * s, key,
                ui::TextStyle{.size = 11.5f * s,
                              .color = sel ? ui::rgba(255, 244, 218, 245) : ui::rgba(182, 196, 214, 230),
                              .font = ui::Font::kB});
    out_ui.text(lx0 + 26.0f * s, ry + 26.0f * s, val,
                ui::TextStyle{.size = 14.5f * s, .color = ui::rgba(255, 255, 255, 255), .font = ui::Font::kE});
    if (steps) {
      const float ax_l = lx0 + lw - 62.0f * s, ax_r = lx0 + lw - 28.0f * s;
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
    const float gx0 = lx0 + 18.0f * s, gy0 = panel_y0 + 220.0f * s;
    const float cw = (lw - 36.0f * s - 4.0f * 8.0f * s) / 5.0f, ch = 46.0f * s;
    for (size_t i = 0; i < 10u; ++i) {
      const float cx0 = gx0 + float(i % 5u) * (cw + 8.0f * s), cy0 = gy0 + float(i / 5u) * (ch + 8.0f * s);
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
      out_ui.text(lx0 + 0.5f * lw, panel_y0 + 190.0f * s,
                  loc_upper(ctx.loc, "Paint", "IDS_NoLayers", "NO VINYL LAYERS YET"),
                  ui::TextStyle{.size = 13.5f * s,
                                .color = ui::rgba(196, 208, 224, 235),
                                .align = ui::Align::kCenter,
                                .font = ui::Font::kB});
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

  draw_fh2_paint_tab_body(out_ui, shell, ctx, tab, lx0, panel_y0, lw, s);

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

void draw_fh2_wheelspin_reel(ui::List& out_ui, double anim_time, float cx, float reel_y0, float s) {
  struct ReelPrize {
    const char* label;
    uint32_t bg, border;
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
  const size_t base_slot = size_t(std::floor(std::max(0.0, anim_time) * 1.4)) % kReel.size();
  const float slot_w = 128.0f * s, slot_h = 104.0f * s, slot_gap = 12.0f * s;
  const float reel_x0 = cx - 2.5f * slot_w - 2.0f * slot_gap;
  for (int i = 0; i < 5; ++i) {
    const float sx0 = reel_x0 + float(i) * (slot_w + slot_gap);
    const bool center = (i == 2);
    const auto& item = kReel[(base_slot + size_t(i)) % kReel.size()];
    out_ui.rect(sx0, reel_y0, sx0 + slot_w, reel_y0 + slot_h, item.bg, 6.0f * s);
    out_ui.frame(sx0, reel_y0, sx0 + slot_w, reel_y0 + slot_h, center ? ui::rgba(255, 224, 78, 255) : item.border,
                 center ? 2.6f * s : 1.1f * s, 6.0f * s);
    out_ui.text(sx0 + 0.5f * slot_w, reel_y0 + 44.0f * s, item.label,
                ui::TextStyle{.size = (center ? 13.0f : 11.0f) * s,
                              .color = ui::rgba(255, 255, 255, center ? 255 : 210),
                              .align = ui::Align::kCenter,
                              .font = center ? ui::Font::kE : ui::Font::kD});
  }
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

  const float reel_y0 = my0 + 92.0f * s;
  const float slot_h = 104.0f * s;
  draw_fh2_wheelspin_reel(out_ui, ctx.anim_time, cx, reel_y0, s);

  // Last Wheelspin Prize Banner.
  if (!last_prize.empty()) {
    const float by0 = reel_y0 + slot_h + 18.0f * s;
    out_ui.rect(mx0 + 36.0f * s, by0, mx0 + mw - 36.0f * s, by0 + 38.0f * s, ui::rgba(246, 134, 18, 225), 5.0f * s);
    ui::TextStyle lpt{};
    lpt.font = ui::Font::kE;
    lpt.size = 15.0f * s;
    lpt.align = ui::Align::kCenter;
    lpt.color = ui::rgba(255, 255, 255, 255);
    out_ui.text(cx, by0 + 11.0f * s, upper_utf8(last_prize), lpt);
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
  out_ui.text(spin_x0 + 0.5f * spin_w, btn_y0 + 14.0f * s, "A: " + loc_upper(ctx.loc, "Wheelspin", "IDS_Spin", "SPIN"),
              bt);
  out_ui.text(back_x0 + 0.5f * back_w, btn_y0 + 14.0f * s,
              "B: " + loc_upper(ctx.loc, "HelpButtons", "IDS_Back", "BACK"), bt);

  draw_fh2_help_bar(out_ui, fw, fh,
                    {{"A", loc_upper(ctx.loc, "Wheelspin", "IDS_Spin", "SPIN")},
                     {"B", loc_upper(ctx.loc, "HelpButtons", "IDS_Back", "BACK")}});
  return true;
}

void draw_fh2_auto_upgrade_classes_scene(const Fh2RetailMenuContext& ctx, const Fh2GarageFlowState& gf, float fw,
                                         float fh, ui::List& out_ui) {
  const SceneFrame f = SceneScreen::frame(fw, fh);
  const float s = f.s;
  draw_fh2_garage_top_bar(ctx, fw, fh, out_ui);
  draw_fh2_yellow_breadcrumb(out_ui, fw, fh, 52.0f, 76.0f, 412.0f, "UPGRADES / ", "AUTO UPGRADE");

  struct ClsDef {
    const char* cls;
    const char* title;
    int top_pi;
    const char* tex;
    const char* d1;
    const char* d2;
  };
  static constexpr std::array<ClsDef, 5> kCls = {{
      {"D", "D CLASS", 500, "T:UI4/Anthem/Upgrade_Class_Images/Cars_ClassD_193x118",
       "Standard production class. Affordable passenger", "cars and classic cars."},
      {"C", "C CLASS", 600, "T:UI4/Anthem/Upgrade_Class_Images/Cars_ClassC_193x118",
       "Sport compacts and classic muscle upgraded for", "brisk acceleration and sharper grip."},
      {"B", "B CLASS", 700, "T:UI4/Anthem/Upgrade_Class_Images/Cars_ClassB_193x118",
       "Balanced performance sports cars with upgraded", "suspension, tires, and mid-range power."},
      {"A", "A CLASS", 800, "T:UI4/Anthem/Upgrade_Class_Images/Cars_ClassA_193x118",
       "High-performance coupes and track-bred machines", "built for Horizon championships."},
      {"S1", "S1 CLASS", 900, "T:UI4/Anthem/Upgrade_Class_Images/Cars_ClassS1_193x118",
       "Supercar class delivering extreme grip, aero", "downforce, and blistering acceleration."},
  }};
  const int cur = std::clamp(gf.auto_class_cursor, 0, 4);
  out_ui.rect(f.x(52), f.y(172), f.x(374), f.y(224), ui::rgba(36, 44, 54, 224));
  out_ui.rect(f.x(52), f.y(224), f.x(374), f.y(494), ui::rgba(46, 54, 64, 178));
  out_ui.text(f.x(70), f.y(186), kCls[size_t(cur)].title,
              ui::TextStyle{.size = 24.0f * s, .color = ui::rgba(255, 255, 255, 255), .font = ui::Font::kE});
  ui::TextStyle dst{.size = 15.5f * s, .color = ui::rgba(232, 236, 242, 240), .font = ui::Font::kB};
  dst.keep_case = true;
  out_ui.text(f.x(70), f.y(246), kCls[size_t(cur)].d1, dst);
  out_ui.text(f.x(70), f.y(270), kCls[size_t(cur)].d2, dst);

  out_ui.rect(f.x(52), f.y(500), f.x(234), f.y(626), ui::rgba(210, 214, 218, 128));
  const float cw = 194.0f * s, gap = 4.0f * s;
  for (int i = 0; i < 5; ++i) {
    const bool sel = (i == cur);
    const float cx0 = f.x(238) + float(i) * (cw + gap), cx1 = cx0 + cw;
    const float cy0 = sel ? f.y(494) : f.y(500), cy1 = sel ? f.y(630) : f.y(626);
    if (sel) out_ui.shadow(cx0, cy0, cx1, cy1, ui::rgba(0, 0, 0, 155), 0.0f, 12.0f * s);
    out_ui.rect(cx0, cy0, cx1, cy1, ui::rgba(26, 32, 40, 240));
    std::array<float, 4> uv{};
    if (carview::ui_texture(kCls[size_t(i)].tex, uv)) {
      out_ui.image(cx0, cy0, cx1 - 54.0f * s, cy1, uv, ui::rgba(255, 255, 255, 255));
    }
    ui_widgets::draw_car_class_badge(out_ui, cx1 - 54.0f * s, cy0, 92.0f * s, kCls[size_t(i)].cls,
                                     kCls[size_t(i)].top_pi, true);
    if (sel) out_ui.rect(cx0, cy1 - 6.0f * s, cx1, cy1, ui::rgba(242, 82, 29, 255));
  }
  draw_fh2_help_bar(out_ui, fw, fh, {{"A", "Search"}, {"B", "Back"}});
}

void draw_fh2_auto_upgrade_buy_modal_scene(const Fh2RetailMenuContext& ctx, const Fh2GarageFlowState& gf, float fw,
                                           float fh, ui::List& out_ui) {
  const SceneFrame f = SceneScreen::frame(fw, fh);
  const float s = f.s;
  out_ui.rect(0.0f, 0.0f, fw, fh, ui::rgba(6, 10, 16, 168));
  draw_fh2_garage_top_bar(ctx, fw, fh, out_ui);

  const auto& p = gf.auto_preview;
  const float mx0 = f.x(420), mx1 = f.x(858), cx = 0.5f * (mx0 + mx1);
  constexpr uint32_t kWhite = ui::rgba(255, 255, 255, 255);
  constexpr uint32_t kLime = ui::rgba(176, 220, 44, 255);
  out_ui.text(mx0, f.y(142), "BUY AND INSTALL",
              ui::TextStyle{.size = 29.0f * s, .color = kWhite, .font = ui::Font::kE});
  out_ui.rect(mx0, f.y(188), mx1, f.y(236), ui::rgba(32, 38, 46, 240));
  out_ui.rect(mx0, f.y(236), mx1, f.y(426), ui::rgba(40, 46, 54, 218));
  out_ui.text(mx0 + 22.0f * s, f.y(202), "PREVIOUS",
              ui::TextStyle{.size = 21.0f * s, .color = kWhite, .font = ui::Font::kE});
  out_ui.text(mx1 - 22.0f * s, f.y(202), "NEW",
              ui::TextStyle{.size = 21.0f * s, .color = kWhite, .align = ui::Align::kRight, .font = ui::Font::kE});

  auto put_row = [&](float yc, const std::string& lv, const std::string& mid, const std::string& rv) {
    out_ui.text(mx0 + 22.0f * s, f.y(yc), lv, ui::TextStyle{.size = 21.0f * s, .color = kWhite, .font = ui::Font::kE});
    ui::TextStyle ms{
        .size = 16.5f * s, .color = ui::rgba(220, 226, 234, 240), .align = ui::Align::kCenter, .font = ui::Font::kB};
    ms.keep_case = true;
    out_ui.text(cx, f.y(yc + 4.0f), mid, ms);
    out_ui.text(mx1 - 22.0f * s, f.y(yc), rv,
                ui::TextStyle{.size = 21.0f * s, .color = kLime, .align = ui::Align::kRight, .font = ui::Font::kE});
  };
  char b1[32], b2[32];
  put_row(260.0f, format_credits(p.prev_weight_kg) + " kg", "Weight", format_credits(p.new_weight_kg) + " kg");
  put_row(300.0f, std::to_string(p.prev_power_kw) + " KW", "Peak Power", std::to_string(p.new_power_kw) + " KW");
  std::snprintf(b1, sizeof(b1), "%.3f", double(p.prev_lat_g));
  std::snprintf(b2, sizeof(b2), "%.3f", double(p.new_lat_g));
  put_row(340.0f, b1, "Lateral G's", b2);

  ui_widgets::draw_car_class_badge(out_ui, mx0 + 22.0f * s, f.y(380), 25.0f * s, p.prev_class, p.prev_pi, false);
  ui::TextStyle cs{
      .size = 16.5f * s, .color = ui::rgba(220, 226, 234, 240), .align = ui::Align::kCenter, .font = ui::Font::kB};
  cs.keep_case = true;
  out_ui.text(cx, f.y(384), "Class", cs);
  ui_widgets::draw_car_class_badge(out_ui, mx1 - 22.0f * s - 70.0f * s, f.y(380), 25.0f * s, p.new_class, p.new_pi,
                                   false);

  out_ui.rect(mx0, f.y(430), mx1, f.y(520), ui::rgba(36, 42, 50, 232));
  ui::TextStyle qst{.size = 16.5f * s, .color = ui::rgba(232, 236, 242, 245), .font = ui::Font::kB};
  qst.keep_case = true;
  const std::string cost_s = format_credits(p.cost_cr) + " Cr";
  out_ui.text(mx0 + 22.0f * s, f.y(450), "Are you sure you want to buy and install all", qst);
  out_ui.text(mx0 + 22.0f * s, f.y(476), "parts found for " + cost_s + "?", qst);

  out_ui.rect(mx0 - 6.0f * s, f.y(522), mx1 + 6.0f * s, f.y(558), ui::rgba(242, 82, 29, 255));
  out_ui.text(mx0 + 10.0f * s, f.y(530), "BUY",
              ui::TextStyle{.size = 20.0f * s, .color = kWhite, .font = ui::Font::kE});
  out_ui.text(mx1 - 10.0f * s, f.y(530), cost_s,
              ui::TextStyle{.size = 20.0f * s, .color = kWhite, .align = ui::Align::kRight, .font = ui::Font::kE});
  draw_fh2_help_bar(out_ui, fw, fh, {{"A", "Yes"}, {"B", "No"}});
}

void draw_fh2_custom_upgrade_cats_scene(const Fh2RetailMenuContext& ctx, const Fh2GarageFlowState& gf, float fw,
                                        float fh, ui::List& out_ui) {
  const SceneFrame f = SceneScreen::frame(fw, fh);
  const float s = f.s;
  draw_fh2_garage_top_bar(ctx, fw, fh, out_ui);
  draw_fh2_yellow_breadcrumb(out_ui, fw, fh, 42.0f, 76.0f, 444.0f, "UPGRADES / ", "CUSTOM UPGRADE");

  struct CatDef {
    const char *name, *tex, *d1, *d2;
  };
  static constexpr std::array<CatDef, 6> kCats = {{
      {"Aero and Appearance", "T:UI4/Upgrades/Aero_Appearance/aero_appearance_LG_Icon",
       "Weight and aerodynamic upgrades improve", "acceleration, speed, and cornering downforce."},
      {"Tires and Rims", "T:UI4/Upgrades/Tires_Rims/tires_rims_LG_Icon", "Upgrade tire compound, width, and rims",
       "for sharper lateral grip and braking."},
      {"Engine", "T:UI4/Upgrades/Engine_Power/engine_power_LG_Icon", "Increase peak horsepower and torque",
       "with intake, camshafts, and exhaust."},
      {"Platform and Handling", "T:UI4/Upgrades/Platform_Handling/platform_handling_LG_Icon",
       "Upgraded brakes, springs, ARBs, and weight", "reduction sharpen chassis response."},
      {"Drivetrain", "T:UI4/Upgrades/Drivetrain/drivetrain_LG_Icon", "Race clutch, transmission, and diff",
       "deliver power cleanly to the road."},
      {"Conversion", "T:UI4/Upgrades/Conversion/conversion_LG_Icon", "Engine swaps, drivetrain conversions,",
       "and aspiration transform your build."},
  }};
  const int cur = std::clamp(gf.custom_cat_cursor, 0, 5);
  out_ui.rect(f.x(42), f.y(148), f.x(360), f.y(206), ui::rgba(36, 44, 54, 224));
  out_ui.rect(f.x(42), f.y(206), f.x(360), f.y(472), ui::rgba(46, 54, 64, 178));
  ui::TextStyle hst{.size = 25.0f * s, .color = ui::rgba(255, 255, 255, 255), .font = ui::Font::kE};
  hst.keep_case = true;
  out_ui.text(f.x(60), f.y(164), kCats[size_t(cur)].name, hst);
  ui::TextStyle dst{.size = 15.0f * s, .color = ui::rgba(232, 236, 242, 240), .font = ui::Font::kB};
  dst.keep_case = true;
  out_ui.text(f.x(60), f.y(226), kCats[size_t(cur)].d1, dst);
  out_ui.text(f.x(60), f.y(250), kCats[size_t(cur)].d2, dst);

  out_ui.rect(f.x(42), f.y(478), f.x(178), f.y(622), ui::rgba(210, 214, 218, 128));
  const float cw = 148.0f * s, gap = 3.0f * s;
  for (int i = 0; i < 6; ++i) {
    const bool sel = (i == cur);
    const float cx0 = f.x(182) + float(i) * (cw + gap), cx1 = cx0 + cw;
    const float cy0 = sel ? f.y(470) : f.y(478), cy1 = sel ? f.y(628) : f.y(622);
    if (sel) out_ui.shadow(cx0, cy0, cx1, cy1, ui::rgba(0, 0, 0, 145), 0.0f, 12.0f * s);
    out_ui.rect(cx0, cy0, cx1, cy1, ui::rgba(250, 251, 253, 255));
    std::array<float, 4> uv{};
    if (carview::ui_texture(kCats[size_t(i)].tex, uv)) {
      out_ui.image(cx0 + 18.0f * s, cy0 + 18.0f * s, cx1 - 18.0f * s, cy1 - 18.0f * s, uv,
                   ui::rgba(255, 255, 255, 255));
    }
    if (sel) out_ui.rect(cx0, cy1 - 6.0f * s, cx1, cy1, ui::rgba(242, 82, 29, 255));
  }
  draw_fh2_help_bar(out_ui, fw, fh, {{"A", "Select"}, {"B", "Back"}, {"X", "Toggle View"}, {"START", "Setup Manager"}});
}

}  // namespace fh2ui
}  // namespace carview
