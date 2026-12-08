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

void draw_prerace_sim_panel(ui::List& out_ui, const MultiGameShell& shell, const std::string& on_s,
                            const std::string& off_s, float rx0, float py0, float rw, float ph, float row_h,
                            float row_gap, float s) {
  const auto& a = shell.assists();
  out_ui.shadow(rx0, py0, rx0 + rw, py0 + ph, ui::rgba(0, 0, 0, 165), 6.0f * s, 14.0f * s);
  out_ui.rect(rx0, py0, rx0 + rw, py0 + ph, ui::rgba(14, 18, 28, 232), 6.0f * s, ui::rgba(20, 26, 38, 238));
  out_ui.rect(rx0, py0, rx0 + rw, py0 + 3.5f * s, ui::rgba(246, 134, 18, 255));
  out_ui.frame(rx0, py0, rx0 + rw, py0 + ph, ui::rgba(255, 255, 255, 58), 1.2f * s, 6.0f * s);
  out_ui.text(rx0 + 20.0f * s, py0 + 18.0f * s, "DRIVER & SIMULATION",
              ui::TextStyle{.size = 18.0f * s, .color = ui::rgba(255, 255, 255, 255), .font = ui::Font::kE});
  out_ui.text(
      rx0 + rw - 20.0f * s, py0 + 21.0f * s, "TOTAL: +" + std::to_string(shell.difficulty_credit_bonus_pct()) + "% CR",
      ui::TextStyle{
          .size = 13.0f * s, .color = ui::rgba(255, 206, 68, 255), .align = ui::Align::kRight, .font = ui::Font::kD});

  const std::array<std::pair<const char*, std::string>, 5> drows = {{
      {"DRIVATAR DIFFICULTY", upper_utf8(ai_difficulty_name(a.ai_difficulty))},
      {"STEERING", upper_utf8(steering_assist_mode_name(a.steering_mode))},
      {"SHIFTING", upper_utf8(shifting_mode_name(a.effective_shifting_mode()))},
      {"DAMAGE & TYRE WEAR", upper_utf8(damage_mode_name(a.damage_mode))},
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
        sc.text(child(sd, g, "TitleTapeText_Previous"), upper_utf8(ctx.hub_name));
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
  draw_prerace_sim_panel(out_ui, shell, on_s, off_s, px0 + pw + 28.0f * s, py0, 520.0f * s, ph, row_h, row_gap, s);

  draw_fh2_help_bar(out_ui, fw, fh,
                    {{"A", loc_upper(ctx.loc, "HelpButtons", "IDS_StartRace", "START RACE")},
                     {"B", loc_upper(ctx.loc, "HelpButtons", "IDS_Back", "BACK")}});
  return true;
}

void bind_post_race_standings_rows(SceneScreen& sc, const SceneDraw& sd, int grp, const Fh2RetailMenuContext& ctx,
                                   const PostRaceSummary* pr, int finish_pos, int64_t total_cr_award, double best_lap) {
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
      is_player =
          (int(i + 1u) == finish_pos) || (lower_ascii(raw).find("player") != std::string::npos) ||
          (!ctx.player_name.empty() && lower_ascii(raw).find(lower_ascii(ctx.player_name)) != std::string::npos);
      drv_s = raw;
      if (const size_t dot = drv_s.find(". "); dot != std::string::npos && dot <= 2u) {
        drv_s = drv_s.substr(dot + 2u);
      }
      if (const size_t dash = drv_s.rfind(" - "); dash != std::string::npos) {
        time_s = drv_s.substr(dash + 3u);
        drv_s = drv_s.substr(0, dash);
      }
      if (is_player && !ctx.player_name.empty()) drv_s = ctx.player_name;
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

void draw_post_race_payout_strip(ui::List& out_ui, const Fh2RetailMenuContext& ctx, const PostRaceSummary* pr,
                                 const SceneFrame& f, int64_t total_cr_award, int64_t xp_award) {
  if (!pr && total_cr_award <= 0 && xp_award <= 0) return;
  const float s = f.s;
  const float bx0 = f.x(84.0f), bx1 = f.x(1196.0f), by0 = f.y(572.0f), bh = 66.0f * s;
  out_ui.rect(bx0, by0, bx1, by0 + bh, ui::rgba(12, 16, 26, 228), 5.0f * s);
  out_ui.frame(bx0, by0, bx1, by0 + bh, ui::rgba(246, 134, 18, 165), 1.2f * s, 5.0f * s);

  ui::TextStyle kst{.size = 11.5f * s, .color = ui::rgba(186, 198, 214, 235), .font = ui::Font::kB};
  ui::TextStyle vst{.size = 15.0f * s, .color = ui::rgba(255, 214, 72, 255), .font = ui::Font::kE};
  const std::string cr_detail =
      pr ? (loc_upper(ctx.loc, "PostRace", "IDS_Base", "BASE") + " " + format_credits(int64_t(pr->base_cr)) + "  +  " +
            loc_upper(ctx.loc, "PostRace", "IDS_Assists", "ASSISTS") + " " +
            format_credits(int64_t(pr->assist_bonus_cr)) + "  +  " +
            loc_upper(ctx.loc, "PostRace", "IDS_CleanLap", "CLEAN") + " " + format_credits(int64_t(pr->clean_bonus_cr)))
         : loc_upper(ctx.loc, "PostRace", "IDS_EventReward", "EVENT REWARD");
  out_ui.text(bx0 + 18.0f * s, by0 + 12.0f * s, cr_detail, kst);
  out_ui.text(bx0 + 18.0f * s, by0 + 32.0f * s,
              "+" + format_credits(total_cr_award) + " CR    /    +" + format_credits(xp_award) + " XP", vst);

  const int dlvl = pr ? int(std::max<uint32_t>(1u, pr->driver_level)) : std::max(1, ctx.driver_level);
  const float lprog = pr ? std::clamp(pr->level_progress_01, 0.0f, 1.0f) : 0.5f;
  const float bar_w = 240.0f * s, bar_x1 = bx1 - 18.0f * s, bar_x0 = bar_x1 - bar_w;
  ui::TextStyle lvst = vst;
  lvst.size = 13.0f * s;
  lvst.align = ui::Align::kRight;
  lvst.color = ui::rgba(255, 255, 255, 255);
  out_ui.text(bar_x1, by0 + 14.0f * s,
              loc_upper(ctx.loc, "MyProfile", "IDS_Level", "LEVEL") + " " + std::to_string(dlvl), lvst);
  out_ui.rect(bar_x0, by0 + 38.0f * s, bar_x1, by0 + 48.0f * s, ui::rgba(255, 255, 255, 38), 4.0f * s);
  out_ui.rect(bar_x0, by0 + 38.0f * s, bar_x0 + bar_w * lprog, by0 + 48.0f * s, ui::rgba(246, 134, 18, 255), 4.0f * s);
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
  const std::string event_lbl =
      (pr && !pr->event_title.empty()) ? upper_utf8(pr->event_title) : upper_utf8(ctx.hub_name);
  const int64_t total_cr_award = pr ? int64_t(pr->base_cr + pr->assist_bonus_cr + pr->clean_bonus_cr)
                                    : std::max<int64_t>(0, ctx.post_race_cr_award);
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
      bind_post_race_standings_rows(sc, sd, child(sd, dl, "Group"), ctx, pr, finish_pos, total_cr_award, best_lap);
    }
  }
  prepare_inline_button_bar(sc, sc.node("ButtonBar"));
  const int drawn = sc.draw(out_ui, f);
  draw_post_race_payout_strip(out_ui, ctx, pr, f, total_cr_award, xp_award);

  draw_fh2_help_bar(out_ui, fw, fh,
                    {{"A", loc_upper(ctx.loc, "HelpButtons", "IDS_Continue", "CONTINUE")},
                     {"X", loc_upper(ctx.loc, "PauseMenu", "IDS_Restart", "RESTART")}});
  return drawn > 0;
}

namespace {

void draw_anthem_top_player_bar_only(const Fh2RetailMenuContext& ctx, float fw, float fh, ui::List& out_ui) {
  SceneScreen sc("Anth_RaceMenu");
  if (!sc.ok()) sc = SceneScreen("Anth_STARTING_GRID");
  if (!sc.ok()) return;
  const SceneDraw& sd = sc.scene();
  const int pb = sc.node("PlayerBar");
  if (pb < 0) return;
  sc.bindings().fit_text = false;
  if (const fh1::UiScene* raw = sd.scene(); raw) {
    for (int i = 0; i < int(raw->nodes.size()); ++i) {
      if (raw->nodes[size_t(i)].parent < 0 && i != pb) sc.hide(i);
    }
  }
  bind_anthem_player_bar(sc, pb, ctx);
  (void)sc.draw(out_ui, SceneScreen::frame(fw, fh), pb);
}

bool draw_disc_tile_image(ui::List& out_ui, std::span<const char* const> keys, float x0, float y0, float x1, float y1,
                          uint32_t tint = ui::rgba(255, 255, 255, 255)) {
  std::array<float, 4> uv{};
  for (const char* key : keys) {
    if (key && carview::ui_texture(key, uv)) {
      out_ui.image(x0, y0, x1, y1, uv, tint);
      return true;
    }
  }
  return false;
}

void draw_shadow_text(ui::List& out_ui, float x, float y, const std::string& txt, ui::TextStyle st, float s,
                      float off = 2.0f) {
  ui::TextStyle sh = st;
  sh.color = ui::rgba(0, 0, 0, uint8_t((st.color >> 24u) * 3u / 4u));
  out_ui.text(x + off * s, y + off * s, txt, sh);
  out_ui.text(x, y, txt, st);
}

}  // namespace

bool draw_fh2_championship_event_modal(const Fh2RetailMenuContext& ctx, int cursor, std::string_view hub_title,
                                       std::string_view event_title, std::string_view event_subtitle,
                                       std::string_view division_name, int divs_done, int divs_total, float fw,
                                       float fh, ui::List& out_ui) {
  const SceneFrame f = SceneScreen::frame(fw, fh);
  const float s = f.s;
  out_ui.rect(0.0f, 0.0f, fw, fh, ui::rgba(8, 12, 18, 92));
  draw_anthem_top_player_bar_only(ctx, fw, fh, out_ui);

  // Yellow CHAMPIONSHIP EVENT header tab above hero tile (dynamically fitted to text).
  const ui::TextStyle ev_hdr_st{.size = 33.0f * s, .color = ui::rgba(22, 24, 28, 255), .font = ui::Font::kE};
  const float ev_hdr_w = ui::List::measure("CHAMPIONSHIP EVENT", ev_hdr_st);
  const float ev_hdr_x0 = f.x(254.0f);
  const float ev_hdr_x1 = std::max(f.x(634.0f), ev_hdr_x0 + ev_hdr_w + 38.0f * s);
  out_ui.rect(ev_hdr_x0, f.y(104.0f), ev_hdr_x1, f.y(166.0f), ui::rgba(246, 237, 38, 255));
  out_ui.text(ev_hdr_x0 + 18.0f * s, f.y(120.0f), "CHAMPIONSHIP EVENT", ev_hdr_st);

  // Tile 0 (focused hero): ENTER RACE
  const float hx0 = f.x(254.0f), hy0 = f.y(166.0f), hx1 = f.x(834.0f), hy1 = f.y(552.0f);
  out_ui.shadow(hx0, hy0, hx1, hy1, ui::rgba(0, 0, 0, 140), 0.0f, 16.0f * s);
  static constexpr std::array<const char*, 4> kEventBgKeys = {
      "T:UI4/Anthem/EventTickets/FestivalRaces/670x357/018_670",
      "T:UI4/Anthem/EventTickets/FestivalRaces/670x357/001_670",
      "T:UI4/Anthem/DestinationImages/Images_1280x720/Dest_Sisteron_1280x720",
      "LOADING/BGLOADINGIMAGES/IMAGE2",
  };
  if (!draw_disc_tile_image(out_ui, kEventBgKeys, hx0, hy0, hx1, hy1)) {
    out_ui.rect(hx0, hy0, hx1, hy1, ui::rgba(36, 46, 62, 245));
  }
  out_ui.rect(hx0, hy0, hx1, hy0 + 96.0f * s, ui::rgba(8, 12, 18, 130), 0.0f, ui::rgba(8, 12, 18, 0));
  out_ui.rect(hx0, hy1 - 160.0f * s, hx1, hy1, ui::rgba(8, 10, 16, 0), 0.0f, ui::rgba(8, 10, 16, 215));
  draw_shadow_text(out_ui, hx0 + 20.0f * s, hy0 + 18.0f * s, "ENTER RACE",
                   ui::TextStyle{.size = 34.0f * s, .color = ui::rgba(255, 255, 255, 255), .font = ui::Font::kE}, s);
  draw_shadow_text(out_ui, hx0 + 20.0f * s, hy1 - 104.0f * s, std::string(hub_title),
                   ui::TextStyle{.size = 24.0f * s, .color = ui::rgba(248, 238, 46, 255), .font = ui::Font::kE}, s);
  draw_shadow_text(out_ui, hx0 + 20.0f * s, hy1 - 76.0f * s, std::string(event_title),
                   ui::TextStyle{.size = 30.0f * s, .color = ui::rgba(255, 255, 255, 255), .font = ui::Font::kE}, s);
  out_ui.text(hx0 + 20.0f * s, hy1 - 38.0f * s, std::string(event_subtitle),
              ui::TextStyle{.size = 13.5f * s, .color = ui::rgba(218, 224, 232, 238), .font = ui::Font::kB});
  const std::string div_frac = std::to_string(std::max(0, divs_done)) + "/" + std::to_string(std::max(1, divs_total));
  draw_shadow_text(
      out_ui, hx1 - 22.0f * s, hy1 - 68.0f * s, div_frac,
      ui::TextStyle{
          .size = 30.0f * s, .color = ui::rgba(255, 255, 255, 255), .align = ui::Align::kRight, .font = ui::Font::kE},
      s);
  out_ui.text(
      hx1 - 22.0f * s, hy1 - 36.0f * s, "DIVISIONS COMPLETE",
      ui::TextStyle{
          .size = 13.5f * s, .color = ui::rgba(236, 240, 246, 240), .align = ui::Align::kRight, .font = ui::Font::kD});
  if (cursor == 0) out_ui.rect(hx0, hy1 - 6.0f * s, hx1, hy1, ui::rgba(242, 82, 29, 255));
  out_ui.add_hit(hx0, hy0, hx1, hy1, ui::kHitRow, 0);

  // Tile 1 (top-right): CHANGE DIVISION
  const float rx0 = f.x(836.0f), rx1 = f.x(1014.0f), r1y0 = f.y(173.0f), r1y1 = f.y(356.0f);
  out_ui.rect(rx0, r1y0, rx1, r1y1, ui::rgba(250, 251, 253, 255));
  static constexpr std::array<const char*, 1> kDivIcon = {"T:UI4/Anthem/CarDivisions_Image_183x183"};
  (void)draw_disc_tile_image(out_ui, kDivIcon, rx0 + 28.0f * s, r1y0 + 14.0f * s, rx1, r1y1,
                             ui::rgba(255, 255, 255, 225));
  ui::TextStyle dk_hdr{.size = 22.0f * s, .color = ui::rgba(26, 28, 34, 255), .font = ui::Font::kE};
  out_ui.text(rx0 + 14.0f * s, r1y0 + 18.0f * s, "CHANGE", dk_hdr);
  out_ui.text(rx0 + 14.0f * s, r1y0 + 42.0f * s, "DIVISION", dk_hdr);
  ui::TextStyle dk_sub{.size = 15.0f * s, .color = ui::rgba(40, 44, 52, 245), .font = ui::Font::kB};
  dk_sub.keep_case = true;
  out_ui.text(rx0 + 14.0f * s, r1y1 - 30.0f * s, std::string(division_name), dk_sub);
  if (cursor == 1) out_ui.rect(rx0, r1y1 - 5.0f * s, rx1, r1y1, ui::rgba(242, 82, 29, 255));
  out_ui.add_hit(rx0, r1y0, rx1, r1y1, ui::kHitRow, 1);

  // Tile 2 (bottom-right): SPONSORED CARS
  const float r2y0 = f.y(362.0f), r2y1 = f.y(545.0f);
  out_ui.rect(rx0, r2y0, rx1, r2y1, ui::rgba(250, 251, 253, 255));
  static constexpr std::array<const char*, 2> kSpIcon = {"T:UI4/Anthem/CarSponsor_Image_183x183",
                                                         "T:UI4/Anthem/CarSponsor_Image_202x202"};
  (void)draw_disc_tile_image(out_ui, kSpIcon, rx0 + 18.0f * s, r2y0 + 18.0f * s, rx1, r2y1,
                             ui::rgba(255, 255, 255, 225));
  out_ui.text(rx0 + 14.0f * s, r2y0 + 18.0f * s, "SPONSORED", dk_hdr);
  out_ui.text(rx0 + 14.0f * s, r2y0 + 42.0f * s, "CARS", dk_hdr);
  ui::TextStyle sp_sub = dk_sub;
  sp_sub.size = 12.2f * s;
  out_ui.text(rx0 + 14.0f * s, r2y1 - 44.0f * s, "Finish on the podium", sp_sub);
  out_ui.text(rx0 + 14.0f * s, r2y1 - 26.0f * s, "in a HUMMER.", sp_sub);
  if (cursor == 2) out_ui.rect(rx0, r2y1 - 5.0f * s, rx1, r2y1, ui::rgba(242, 82, 29, 255));
  out_ui.add_hit(rx0, r2y0, rx1, r2y1, ui::kHitRow, 2);

  draw_fh2_help_bar(out_ui, fw, fh, {{"A", "Select"}, {"B", "Back"}, {"X", "Rivals"}});
  return true;
}

bool draw_fh2_saving_loading_screen(const Fh2RetailMenuContext& ctx, const MultiGameUi4Host* ui4_host, double elapsed_s,
                                    float fw, float fh, ui::List& out_ui) {
  if (elapsed_s >= 3.2) {
    if (draw_fh2_loading_scene(ctx, ui4_host, fw, fh, out_ui)) return true;
  }
  const SceneFrame f = SceneScreen::frame(fw, fh);
  const float s = f.s;
  out_ui.rect(0.0f, 0.0f, fw, fh, ui::rgba(4, 6, 10, 255));
  const float cx = f.x(84.0f), cy = f.y(644.0f), rad = 11.0f * s;
  const float a0 = float(elapsed_s * 5.2);
  out_ui.arc(cx, cy, rad, 3.0f * s, 0.0f, 6.28318f, ui::rgba(255, 255, 255, 48));
  out_ui.arc(cx, cy, rad, 3.2f * s, a0, a0 + 2.3f, ui::rgba(248, 250, 255, 240));
  ui::TextStyle st{.size = 16.5f * s, .color = ui::rgba(232, 236, 242, 242), .font = ui::Font::kB};
  st.keep_case = true;
  out_ui.text(f.x(106.0f), f.y(635.0f), "Saving content. Please don't turn off your console.", st);
  return true;
}

bool draw_fh2_grid_intro_banner(std::string_view hub_title, std::string_view event_title, double elapsed_s, float fw,
                                float fh, ui::List& out_ui) {
  if (elapsed_s < 0.5 || elapsed_s > 4.2) return true;
  const float fin = std::clamp(float((elapsed_s - 0.5) / 0.35), 0.0f, 1.0f);
  const float fout = std::clamp(float((4.2 - elapsed_s) / 0.45), 0.0f, 1.0f);
  const float a = std::min(fin, fout);
  if (a <= 0.01f) return true;
  const SceneFrame f = SceneScreen::frame(fw, fh);
  const float s = f.s;
  const uint8_t alpha = uint8_t(std::clamp(a * 255.0f, 0.0f, 255.0f));
  draw_shadow_text(out_ui, f.x(92.0f), f.y(136.0f), std::string(hub_title),
                   ui::TextStyle{.size = 39.0f * s, .color = ui::rgba(248, 238, 46, alpha), .font = ui::Font::kE}, s,
                   2.5f);
  draw_shadow_text(out_ui, f.x(90.0f), f.y(194.0f), std::string(event_title),
                   ui::TextStyle{.size = 66.0f * s, .color = ui::rgba(255, 255, 255, alpha), .font = ui::Font::kE}, s,
                   3.0f);
  return true;
}

bool draw_fh2_prerace_grid_menu(const Fh2RetailMenuContext& ctx, int cursor, std::string_view hub_title,
                                std::string_view event_title, float fw, float fh, ui::List& out_ui) {
  const SceneFrame f = SceneScreen::frame(fw, fh);
  const float s = f.s;
  out_ui.rect(0.0f, 0.0f, fw, fh, ui::rgba(10, 14, 20, 74));
  draw_anthem_top_player_bar_only(ctx, fw, fh, out_ui);

  // Yellow header bar: SISTERON / CITADEL CIRCUIT
  const std::string hub_part = std::string(hub_title) + " / ";
  const ui::TextStyle h_hub{.size = 33.0f * s, .color = ui::rgba(128, 126, 46, 255), .font = ui::Font::kE};
  const ui::TextStyle h_ev{.size = 33.0f * s, .color = ui::rgba(22, 24, 28, 255), .font = ui::Font::kE};
  const float hub_w = ui::List::measure(hub_part, h_hub);
  const float ev_w = ui::List::measure(std::string(event_title), h_ev);
  const float hdr_x0 = f.x(182.0f), hdr_y0 = f.y(106.0f), hdr_y1 = f.y(168.0f);
  const float hdr_x1 = std::max(f.x(598.0f), hdr_x0 + hub_w + ev_w + 40.0f * s);
  out_ui.rect(hdr_x0, hdr_y0, hdr_x1, hdr_y1, ui::rgba(246, 237, 38, 255));
  out_ui.text(hdr_x0 + 18.0f * s, hdr_y0 + 15.0f * s, hub_part, h_hub);
  out_ui.text(hdr_x0 + 18.0f * s + hub_w, hdr_y0 + 15.0f * s, std::string(event_title), h_ev);

  // Col 1: START RACE hero tile
  const float c0x0 = f.x(166.0f), c0y0 = f.y(168.0f), c0x1 = f.x(548.0f), c0y1 = f.y(552.0f);
  out_ui.shadow(c0x0, c0y0, c0x1, c0y1, ui::rgba(0, 0, 0, 145), 0.0f, 16.0f * s);
  static constexpr std::array<const char*, 3> kStartBg = {
      "T:UI4/Anthem/Start_Event_BG",
      "T:UI4/Anthem/Pause_BuyCars1_372x372",
      "LOADING/BGLOADINGIMAGES/IMAGE1",
  };
  if (!draw_disc_tile_image(out_ui, kStartBg, c0x0, c0y0, c0x1, c0y1)) {
    out_ui.rect(c0x0, c0y0, c0x1, c0y1, ui::rgba(42, 46, 56, 245));
  }
  out_ui.rect(c0x0, c0y0, c0x1, c0y0 + 90.0f * s, ui::rgba(8, 10, 16, 135), 0.0f, ui::rgba(8, 10, 16, 0));
  draw_shadow_text(out_ui, c0x0 + 18.0f * s, c0y0 + 18.0f * s, "START RACE",
                   ui::TextStyle{.size = 30.0f * s, .color = ui::rgba(255, 255, 255, 255), .font = ui::Font::kE}, s);
  if (cursor == 0) out_ui.rect(c0x0, c0y1 - 6.0f * s, c0x1, c0y1, ui::rgba(242, 82, 29, 255));
  out_ui.add_hit(c0x0, c0y0, c0x1, c0y1, ui::kHitRow, 0);

  // Col 2: STARTING GRID
  const float ty0 = f.y(174.0f), ty1 = f.y(546.0f);
  const float c1x0 = f.x(554.0f), c1x1 = f.x(738.0f);
  out_ui.rect(c1x0, ty0, c1x1, ty1, ui::rgba(218, 212, 202, 255));
  static constexpr std::array<const char*, 1> kGridIcon = {"T:UI4/Anthem/MenuIcon_StartingGrid"};
  (void)draw_disc_tile_image(out_ui, kGridIcon, c1x0, ty0, c1x1, ty1);
  ui::TextStyle dk_tile{.size = 24.0f * s, .color = ui::rgba(26, 28, 34, 255), .font = ui::Font::kE};
  out_ui.text(c1x0 + 18.0f * s, ty0 + 18.0f * s, "STARTING", dk_tile);
  out_ui.text(c1x0 + 18.0f * s, ty0 + 46.0f * s, "GRID", dk_tile);
  if (cursor == 1) out_ui.rect(c1x0, ty1 - 6.0f * s, c1x1, ty1, ui::rgba(242, 82, 29, 255));
  out_ui.add_hit(c1x0, ty0, c1x1, ty1, ui::kHitRow, 1);

  // Col 3: DIFFICULTY
  const float c2x0 = f.x(744.0f), c2x1 = f.x(928.0f);
  out_ui.rect(c2x0, ty0, c2x1, ty1, ui::rgba(250, 251, 253, 255));
  static constexpr std::array<const char*, 1> kDiffIcon = {"T:UI4/Anthem/MenuIcon_Difficulty"};
  (void)draw_disc_tile_image(out_ui, kDiffIcon, c2x0 + 12.0f * s, ty0 + 150.0f * s, c2x1, ty1,
                             ui::rgba(255, 255, 255, 235));
  out_ui.text(c2x0 + 18.0f * s, ty0 + 18.0f * s, "DIFFICULTY", dk_tile);
  if (cursor == 2) out_ui.rect(c2x0, ty1 - 6.0f * s, c2x1, ty1, ui::rgba(242, 82, 29, 255));
  out_ui.add_hit(c2x0, ty0, c2x1, ty1, ui::kHitRow, 2);

  // Col 4: OPTIONS (top) + QUIT RACE (bottom)
  const float c3x0 = f.x(934.0f), c3x1 = f.x(1118.0f), mid_y = f.y(358.0f);
  out_ui.rect(c3x0, ty0, c3x1, mid_y, ui::rgba(250, 251, 253, 255));
  static constexpr std::array<const char*, 1> kOptIcon = {"T:UI4/Anthem/MenuIcon_Options"};
  (void)draw_disc_tile_image(out_ui, kOptIcon, c3x0 + 26.0f * s, ty0 + 44.0f * s, c3x1, mid_y,
                             ui::rgba(255, 255, 255, 235));
  out_ui.text(c3x0 + 18.0f * s, ty0 + 18.0f * s, "OPTIONS", dk_tile);
  if (cursor == 3) out_ui.rect(c3x0, mid_y - 5.0f * s, c3x1, mid_y, ui::rgba(242, 82, 29, 255));
  out_ui.add_hit(c3x0, ty0, c3x1, mid_y, ui::kHitRow, 3);

  const float qy0 = f.y(362.0f);
  out_ui.rect(c3x0, qy0, c3x1, ty1, ui::rgba(250, 251, 253, 255));
  static constexpr std::array<const char*, 1> kQuitIcon = {"T:UI4/Anthem/MenuIcon_QuitRace"};
  (void)draw_disc_tile_image(out_ui, kQuitIcon, c3x0 + 26.0f * s, qy0 + 44.0f * s, c3x1, ty1,
                             ui::rgba(255, 255, 255, 235));
  out_ui.text(c3x0 + 18.0f * s, qy0 + 18.0f * s, "QUIT RACE", dk_tile);
  if (cursor == 4) out_ui.rect(c3x0, ty1 - 5.0f * s, c3x1, ty1, ui::rgba(242, 82, 29, 255));
  out_ui.add_hit(c3x0, qy0, c3x1, ty1, ui::kHitRow, 4);

  draw_fh2_help_bar(out_ui, fw, fh, {{"A", "Select"}});
  return true;
}

bool draw_fh2_countdown_words(double elapsed_s, bool is_go, double go_remaining_s, float fw, float fh,
                              ui::List& out_ui) {
  const SceneFrame f = SceneScreen::frame(fw, fh);
  const float s = f.s;
  if (is_go) {
    if (go_remaining_s <= 0.01) return false;
    const float t = std::clamp(float(0.78 - go_remaining_s), 0.0f, 0.78f);
    const float fade = (t < 0.10f) ? (t / 0.10f) : std::clamp((0.78f - t) / 0.30f, 0.0f, 1.0f);
    const float pop = (t < 0.14f) ? (1.26f - 0.26f * (t / 0.14f)) : 1.0f;
    const uint8_t a = uint8_t(std::clamp(fade * 255.0f, 0.0f, 255.0f));
    draw_shadow_text(out_ui, f.x(640.0f), f.y(258.0f), "GO!",
                     ui::TextStyle{.size = 112.0f * s * pop,
                                   .color = ui::rgba(255, 255, 255, a),
                                   .align = ui::Align::kCenter,
                                   .font = ui::Font::kE},
                     s, 3.5f);
    return true;
  }
  if (elapsed_s >= 0.55 && elapsed_s < 2.25) {
    const float fin = std::clamp(float((elapsed_s - 0.55) / 0.18), 0.0f, 1.0f);
    const float fout = std::clamp(float((2.25 - elapsed_s) / 0.22), 0.0f, 1.0f);
    const uint8_t a = uint8_t(std::clamp(std::min(fin, fout) * 255.0f, 0.0f, 255.0f));
    draw_shadow_text(
        out_ui, f.x(274.0f), f.y(264.0f), "GET",
        ui::TextStyle{
            .size = 104.0f * s, .color = ui::rgba(255, 255, 255, a), .align = ui::Align::kCenter, .font = ui::Font::kE},
        s, 3.5f);
  } else if (elapsed_s >= 2.25 && elapsed_s < 3.85) {
    const float fin = std::clamp(float((elapsed_s - 2.25) / 0.18), 0.0f, 1.0f);
    const float fout = std::clamp(float((3.85 - elapsed_s) / 0.20), 0.0f, 1.0f);
    const uint8_t a = uint8_t(std::clamp(std::min(fin, fout) * 255.0f, 0.0f, 255.0f));
    draw_shadow_text(
        out_ui, f.x(810.0f), f.y(272.0f), "READY",
        ui::TextStyle{
            .size = 104.0f * s, .color = ui::rgba(255, 255, 255, a), .align = ui::Align::kCenter, .font = ui::Font::kE},
        s, 3.5f);
  }
  return true;
}

}  // namespace fh2ui
}  // namespace carview
