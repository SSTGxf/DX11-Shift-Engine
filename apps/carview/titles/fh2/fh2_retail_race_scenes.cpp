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
      if (const size_t dash = raw.rfind(" - "); dash != std::string::npos) {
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

}  // namespace fh2ui
}  // namespace carview
