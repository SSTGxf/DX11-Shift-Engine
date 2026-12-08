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
#include "titles/fh2/fh2_freeroam_menus.h"
#include "titles/fh2/fh2_retail_ui_tiles.h"
#include "traffic/roads.h"
#include "ui4_chrome.h"

namespace carview {
using shift::core::iends_with_ascii;
using shift::core::lower_ascii;
using namespace fh2ui;
namespace fh2ui {
void draw_fh2_garage_filter_bar(ui::List& out_ui, const MultiGameShell& shell, const Fh2RetailMenuContext& ctx,
                                const SceneFrame& f, size_t total) {
  const float s = f.s;
  ui::TextStyle pst{.size = 12.5f * s, .align = ui::Align::kCenter, .font = ui::Font::kE};
  float tx = f.x(76.0f);
  const float ty = f.y(132.0f), th = 30.0f * s;
  const std::array<std::string, 2> gtabs = {
      loc_upper(ctx.loc, "Garage", "IDS_Autoshow", "AUTOSHOW"),
      loc_upper(ctx.loc, "AN_PauseMenu", "IDS_MyCars", "MY CARS"),
  };
  for (int ti = 0; ti < 2; ++ti) {
    const bool active = (shell.garage_tab() == ti);
    const float tw = std::max(108.0f * s, ui::List::measure(gtabs[size_t(ti)], pst) + 26.0f * s);
    out_ui.rect(tx, ty, tx + tw, ty + th, active ? ui::rgba(246, 134, 18, 250) : ui::rgba(16, 20, 30, 220), 4.0f * s);
    out_ui.frame(tx, ty, tx + tw, ty + th, active ? ui::rgba(255, 240, 200, 235) : ui::rgba(255, 255, 255, 52),
                 1.1f * s, 4.0f * s);
    pst.color = active ? ui::rgba(255, 255, 255, 255) : ui::rgba(204, 214, 228, 235);
    out_ui.text(tx + 0.5f * tw, ty + 7.5f * s, gtabs[size_t(ti)], pst);
    out_ui.add_hit(tx, ty, tx + tw, ty + th, ui::kHitTab, ti);
    tx += tw + 8.0f * s;
  }
  const std::string filt_lbl =
      loc_upper(ctx.loc, "Garage", "IDS_Make", "MAKE") + ": " + upper_utf8(shell.garage_make_filter());
  const float fw_pill = std::max(132.0f * s, ui::List::measure(filt_lbl, pst) + 28.0f * s);
  out_ui.rect(tx + 8.0f * s, ty, tx + 8.0f * s + fw_pill, ty + th, ui::rgba(16, 22, 34, 228), 4.0f * s);
  out_ui.frame(tx + 8.0f * s, ty, tx + 8.0f * s + fw_pill, ty + th, ui::rgba(255, 206, 68, 190), 1.1f * s, 4.0f * s);
  pst.color = ui::rgba(255, 222, 118, 255);
  out_ui.text(tx + 8.0f * s + 0.5f * fw_pill, ty + 7.5f * s, filt_lbl, pst);
  out_ui.add_hit(tx + 8.0f * s, ty, tx + 8.0f * s + fw_pill, ty + th, kFh2HitFilter, 0);

  if (const std::string banner = shell.status_banner(); !banner.empty()) {
    ui::TextStyle bst{
        .size = 12.5f * s, .color = ui::rgba(255, 230, 128, 255), .align = ui::Align::kRight, .font = ui::Font::kD};
    const float bw = ui::List::measure(banner, bst) + 24.0f * s;
    const float bx1 = f.x(1204.0f);
    out_ui.rect(bx1 - bw, ty, bx1, ty + th, ui::rgba(14, 18, 28, 225), 4.0f * s);
    out_ui.frame(bx1 - bw, ty, bx1, ty + th, ui::rgba(246, 134, 18, 175), 1.0f * s, 4.0f * s);
    out_ui.text(bx1 - 12.0f * s, ty + 7.5f * s, banner, bst);
  }
  if (total == 0u) {
    ui::TextStyle est{
        .size = 18.0f * s, .color = ui::rgba(235, 240, 248, 245), .align = ui::Align::kCenter, .font = ui::Font::kE};
    out_ui.rect(f.x(380.0f), f.y(330.0f), f.x(900.0f), f.y(400.0f), ui::rgba(14, 18, 28, 225), 6.0f * s);
    out_ui.text(f.x(640.0f), f.y(356.0f), loc_upper(ctx.loc, "Garage", "IDS_NoCarsMatch", "NO CARS MATCH FILTER"), est);
  }
}

void bind_fh2_garage_card_slot(SceneScreen& sc, const SceneDraw& sd, int btn, const char* icon_name, bool is_starter,
                               bool sel, size_t idx, const std::vector<size_t>& vis, const MultiGameShell& shell,
                               const Fh2RetailMenuContext& ctx, std::array<float, 4>& out_rect,
                               const ShellCarEntry*& out_car) {
  sc.show(btn, 1.0f);
  sc.hide(child(sd, btn, "Guides"));
  sc.hide(child(sd, btn, "MessageCount"));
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
  const int icon_n = child(sd, btn, icon_name);
  if (icon_n >= 0) out_rect = sd.rect(icon_n);
  std::string title_s, desc_s;
  if (is_starter) {
    const auto& opt = shell.fh2_starter_options()[idx];
    title_s = opt.display_name;
    desc_s = opt.class_letter + " " + std::to_string(opt.pi) + "  -  " + loc_upper(ctx.loc, "Main", "IDS_Free", "FREE");
    const std::string opt_lo = lower_ascii(opt.media_name);
    const size_t n_cars = shell.catalog_car_count();
    for (size_t ci = 0; ci < n_cars; ++ci) {
      const ShellCarEntry* cand = shell.catalog_car(ci);
      if (cand && lower_ascii(cand->media_name) == opt_lo) {
        out_car = cand;
        break;
      }
    }
    if (icon_n >= 0) {
      if (out_car && out_car->has_thumb)
        sc.hide(icon_n);
      else
        sc.show(icon_n, 0.90f);
    }
  } else if (const ShellCarEntry* car = shell.catalog_car(vis[idx])) {
    out_car = car;
    title_s = car->display_name;
    desc_s = car->class_letter + " " + std::to_string(car->current_pi) + "  -  " +
             (car->owned ? loc_upper(ctx.loc, "Garage", "IDS_Owned", "OWNED")
                         : (format_credits(int64_t(car->price_cr)) + " CR"));
    if (icon_n >= 0) {
      if (car->has_thumb)
        sc.hide(icon_n);
      else
        sc.show(icon_n, 0.85f);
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

bool draw_fh2_garage_scene(const MultiGameShell& shell, const Fh2RetailMenuContext& ctx, float fw, float fh,
                           ui::List& out_ui) {
  if (shell.active_screen() != ShellScreen::kStarterCar) {
    if (draw_fh2_retail_buy_car_scene(shell, ctx, fw, fh, out_ui)) return true;
  }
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
    const size_t cursor =
        (total == 0u) ? 0u : std::min(is_starter ? shell.starter_cursor() : shell.garage_cursor(), total - 1u);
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
      bind_fh2_garage_card_slot(sc, sd, btn, kIcons[i], is_starter, idx == cursor, idx, vis, shell, ctx,
                                card_thumb_rects[i], card_cars[i]);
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

    if (!is_starter) draw_fh2_garage_filter_bar(out_ui, shell, ctx, f, total);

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

void bind_fh2_skill_tree_panels(SceneScreen& sc, const SceneDraw& sd, const Fh2RetailMenuContext& ctx,
                                const ShellFh2PerkEntry& cur_perk, bool unlocked, bool adj, int sp_avail) {
  if (const int desc = sc.node("Description"); desc >= 0) {
    sc.show(desc, 1.0f);
    const int dg = child(sd, desc, "Group");
    sc.text(child(sd, dg, "TEXT_TITLE"), upper_utf8(cur_perk.title));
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
      const std::string cost_s = std::to_string(cost) + " " +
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
}

void draw_fh2_skill_wheelspin_card(ui::List& out_ui, const Fh2RetailMenuContext& ctx, const SceneFrame& f,
                                   int ws_pending, const std::string& last_ws) {
  const float s = f.s;
  const float wx0 = f.x(878.0f), wx1 = f.x(1204.0f), wy0 = f.y(536.0f), wy1 = f.y(612.0f);
  const uint32_t bg = (ws_pending > 0) ? ui::rgba(246, 134, 18, 240) : ui::rgba(22, 28, 40, 224);
  out_ui.rect(wx0, wy0, wx1, wy1, bg, 5.0f * s);
  out_ui.frame(wx0, wy0, wx1, wy1, (ws_pending > 0) ? ui::rgba(255, 232, 132, 245) : ui::rgba(255, 255, 255, 58),
               1.4f * s, 5.0f * s);
  out_ui.add_hit(wx0, wy0, wx1, wy1, kFh2HitWheelspin, 0);
  out_ui.text(wx0 + 14.0f * s, wy0 + 11.0f * s,
              loc_upper(ctx.loc, "Wheelspin", "IDS_PendingWheelspins", "PENDING WHEELSPINS") + ": " +
                  std::to_string(std::max(0, ws_pending)),
              ui::TextStyle{.size = 13.5f * s, .color = ui::rgba(255, 255, 255, 255), .font = ui::Font::kE});
  const std::string sub =
      !last_ws.empty() ? last_ws : loc_upper(ctx.loc, "Wheelspin", "IDS_PressYWheelspin", "Y: WHEELSPIN");
  out_ui.text(wx0 + 14.0f * s, wy0 + 36.0f * s, sub,
              ui::TextStyle{.size = 11.5f * s, .color = ui::rgba(255, 244, 210, 245), .font = ui::Font::kB});
}

namespace {

constexpr uint32_t kPerkYellow = ui::rgba(246, 237, 38, 255);
constexpr uint32_t kPerkOrange = ui::rgba(242, 82, 29, 255);
constexpr uint32_t kPerkInk = ui::rgba(20, 22, 26, 255);
constexpr uint32_t kPerkWhite = ui::rgba(255, 255, 255, 255);
constexpr uint32_t kPerkCardWhite = ui::rgba(250, 251, 253, 255);

static constexpr std::array<const char*, 25> kPerkIconKeys = {
    "T:UI4/Anthem/SkillTree/Icons_Large/Skill_Legend",
    "T:UI4/Anthem/SkillTree/Icons_Large/Challenger",
    "T:UI4/Anthem/SkillTree/Icons_Large/Et_Tu_Brute",
    "T:UI4/Anthem/SkillTree/Icons_Large/Discount_Parts",
    "T:UI4/Anthem/SkillTree/Icons_Large/Fast_Travel_Anywhere",
    "T:UI4/Anthem/SkillTree/Icons_Large/XP_Everywhere",
    "T:UI4/Anthem/SkillTree/Icons_Large/Bribe_Ride",
    "T:UI4/Anthem/SkillTree/Icons_Large/Bounty_Hunter",
    "T:UI4/Anthem/SkillTree/Icons_Large/Eagle_Eyes",
    "T:UI4/Anthem/SkillTree/Icons_Large/Bargain_Hunter",
    "T:UI4/Anthem/SkillTree/Icons_Large/Hard_Core",
    "T:UI4/Anthem/SkillTree/Icons_Large/Ghost_King",
    "T:UI4/Anthem/SkillTree/Icons_Large/Chameleon",
    "T:UI4/Anthem/SkillTree/Icons_Large/Profit_Share",
    "T:UI4/Anthem/SkillTree/Icons_Large/Drift_Star",
    "T:UI4/Anthem/SkillTree/Icons_Large/Hot_Lapper",
    "T:UI4/Anthem/SkillTree/Icons_Large/Skill_Shortcut",
    "T:UI4/Anthem/SkillTree/Icons_Large/Immune_System",
    "T:UI4/Anthem/SkillTree/Icons_Large/Show_Off",
    "T:UI4/Anthem/SkillTree/Icons_Large/Most_Wanted",
    "T:UI4/Anthem/SkillTree/Icons_Large/Clubbed_Up",
    "T:UI4/Anthem/SkillTree/Icons_Large/Its_a_Lottery",
    "T:UI4/Anthem/SkillTree/Icons_Large/Life_In_The_Fast_Lane",
    "T:UI4/Anthem/SkillTree/Icons_Large/Its_Not_Easy_Being_Clean",
    "T:UI4/Anthem/SkillTree/Icons_Large/Risk_Taker",
};

bool draw_perk_img(ui::List& l, std::string_view key, float x0, float y0, float x1, float y1, uint32_t tint) {
  std::array<float, 4> uv{};
  if (!carview::ui_texture(std::string(key), uv)) return false;
  l.image(x0, y0, x1, y1, uv, tint);
  return true;
}

void draw_perk_top_bar(const Fh2RetailMenuContext& ctx, float fw, float fh, ui::List& out_ui) {
  SceneScreen sc("Anth_925_PAUSE_MENU_FIRSTPASS");
  if (!sc.ok()) return;
  const int pb = sc.node("PlayerBar");
  if (pb < 0) return;
  sc.bindings().fit_text = false;
  bind_anthem_player_bar(sc, pb, ctx);
  sc.draw(out_ui, SceneScreen::frame(fw, fh), pb);
}

void draw_perk_unlock_confirm_modal(ui::List& l, const Fh2FreeroamUiFlowState& flow, const SceneFrame& f, float fw,
                                    float fh) {
  const float s = f.s;
  l.rect(0.0f, 0.0f, fw, fh, ui::rgba(4, 6, 10, 178));
  l.text(f.x(456), f.y(214), "UNLOCK PERK?",
         ui::TextStyle{.size = 33.0f * s, .color = kPerkWhite, .font = ui::Font::kE});
  l.rect(f.x(454), f.y(258), f.x(826), f.y(332), ui::rgba(36, 44, 54, 245));
  ui::TextStyle msg_st{.size = 16.5f * s, .color = ui::rgba(232, 236, 242, 246), .font = ui::Font::kB};
  msg_st.keep_case = true;
  const int cost = std::max(1, flow.perk_confirm_cost);
  const std::string line1 = "This perk will cost you " + std::to_string(cost) +
                            (cost == 1 ? " Skill Point. Are you" : " Skill Points. Are you");
  l.text(f.x(468), f.y(274), line1, msg_st);
  l.text(f.x(468), f.y(298), "sure you want to unlock this perk?", msg_st);

  const bool yes_sel = (flow.perk_confirm_cursor == 0);
  l.rect(yes_sel ? f.x(448) : f.x(454), f.y(332), yes_sel ? f.x(832) : f.x(826), f.y(370),
         yes_sel ? kPerkOrange : kPerkCardWhite);
  l.text(f.x(464), f.y(341), "YES, UNLOCK PERK",
         ui::TextStyle{.size = 19.5f * s, .color = yes_sel ? kPerkWhite : kPerkInk, .font = ui::Font::kE});
  l.rect(!yes_sel ? f.x(448) : f.x(454), f.y(370), !yes_sel ? f.x(832) : f.x(826), f.y(408),
         !yes_sel ? kPerkOrange : kPerkCardWhite);
  l.text(f.x(464), f.y(379), "NO",
         ui::TextStyle{.size = 19.5f * s, .color = !yes_sel ? kPerkWhite : kPerkInk, .font = ui::Font::kE});
  draw_fh2_help_bar(l, fw, fh, {{"A", "Ok"}});
}

void draw_perk_right_panels(ui::List& l, const ShellFh2PerkEntry& cur, size_t sel, bool unlocked, bool adj,
                            int sp_avail, int unlocked_cnt, const SceneFrame& f) {
  const float s = f.s;
  l.rect(f.x(638), f.y(154), f.x(1128), f.y(214), ui::rgba(28, 34, 42, 245));
  l.text(f.x(660), f.y(172), upper_utf8(cur.title),
         ui::TextStyle{.size = 24.0f * s, .color = kPerkWhite, .font = ui::Font::kE});
  l.rect(f.x(638), f.y(214), f.x(1128), f.y(462), ui::rgba(14, 18, 24, 212));
  (void)draw_perk_img(l, kPerkIconKeys[sel % 25u], f.x(670), f.y(254), f.x(804), f.y(388), kPerkWhite);
  l.text(f.x(852), f.y(242), "DESCRIPTION",
         ui::TextStyle{.size = 14.5f * s, .color = ui::rgba(182, 190, 202, 240), .font = ui::Font::kE});
  const std::string desc = format_fh2_perk_desc(cur.title, cur.desc);
  ui::TextStyle dst{.size = 18.0f * s, .color = kPerkWhite, .font = ui::Font::kB};
  dst.keep_case = true;
  std::string line, word;
  float dy = f.y(268);
  auto flush_line = [&]() {
    if (!line.empty()) {
      l.text(f.x(852), dy, line, dst);
      dy += 23.0f * s;
      line.clear();
    }
  };
  for (size_t i = 0; i <= desc.size(); ++i) {
    if (i == desc.size() || desc[i] == ' ') {
      const std::string cand = line.empty() ? word : (line + " " + word);
      if (!line.empty() && ui::List::measure(cand, dst) > 252.0f * s) {
        flush_line();
        line = word;
      } else {
        line = cand;
      }
      word.clear();
    } else {
      word.push_back(desc[i]);
    }
  }
  flush_line();
  if (unlocked) {
    l.text(f.x(852), f.y(388), "UNLOCKED", ui::TextStyle{.size = 22.0f * s, .color = kPerkWhite, .font = ui::Font::kE});
  } else {
    l.text(f.x(852), f.y(366), adj ? "COST" : "LOCKED",
           ui::TextStyle{.size = 14.5f * s, .color = ui::rgba(182, 190, 202, 240), .font = ui::Font::kE});
    (void)draw_perk_img(l, "T:UI4/Anthem/SkillTree/Skill_Icon", f.x(852), f.y(392), f.x(886), f.y(426), kPerkWhite);
    l.text(f.x(896), f.y(386), std::to_string(std::max(1, cur.cost_sp)),
           ui::TextStyle{.size = 42.0f * s, .color = kPerkYellow, .font = ui::Font::kE});
  }
  l.rect(f.x(638), f.y(468), f.x(1128), f.y(524), ui::rgba(28, 34, 42, 245));
  l.text(f.x(660), f.y(484), "PROGRESS", ui::TextStyle{.size = 24.0f * s, .color = kPerkWhite, .font = ui::Font::kE});
  l.rect(f.x(638), f.y(524), f.x(1128), f.y(638), ui::rgba(14, 18, 24, 212));
  l.rect(f.x(882), f.y(534), f.x(884), f.y(628), ui::rgba(255, 255, 255, 36));
  l.text(f.x(660), f.y(542), "AVAILABLE SKILL POINTS",
         ui::TextStyle{.size = 14.5f * s, .color = ui::rgba(198, 204, 214, 240), .font = ui::Font::kE});
  (void)draw_perk_img(l, "T:UI4/Anthem/SkillTree/Skill_Icon", f.x(662), f.y(574), f.x(696), f.y(608), kPerkWhite);
  l.text(f.x(706), f.y(564), std::to_string(std::max(0, sp_avail)),
         ui::TextStyle{.size = 46.0f * s, .color = kPerkYellow, .font = ui::Font::kE});
  l.text(f.x(906), f.y(542), "PERKS",
         ui::TextStyle{.size = 14.5f * s, .color = ui::rgba(198, 204, 214, 240), .font = ui::Font::kE});
  const std::string pnum = std::to_string(unlocked_cnt);
  const ui::TextStyle pbig{.size = 46.0f * s, .color = kPerkYellow, .font = ui::Font::kE};
  l.text(f.x(906), f.y(564), pnum, pbig);
  l.text(f.x(906) + ui::List::measure(pnum, pbig) + 6.0f * s, f.y(564), "/ 25",
         ui::TextStyle{.size = 46.0f * s, .color = ui::rgba(148, 152, 160, 240), .font = ui::Font::kE});
}

}  // namespace

bool draw_fh2_retail_perks_grid(const MultiGameShell& shell, const Fh2RetailMenuContext& ctx,
                                const Fh2FreeroamUiFlowState* flow, float fw, float fh, ui::List& out_ui) {
  const SceneFrame f = SceneScreen::frame(fw, fh);
  const float s = f.s;
  out_ui.rect(0.0f, 0.0f, fw, fh, ui::rgba(8, 12, 18, 148));
  draw_perk_top_bar(ctx, fw, fh, out_ui);
  out_ui.rect(f.x(150), f.y(86), f.x(278), f.y(148), kPerkYellow);
  out_ui.text(f.x(168), f.y(104), "PERKS", ui::TextStyle{.size = 33.0f * s, .color = kPerkInk, .font = ui::Font::kE});

  const auto& perks = shell.fh2_perks();
  const size_t sel = std::min<size_t>(24u, shell.perk_cursor());
  const uint32_t mask = shell.context().fh2_perks_mask;
  const int sp_avail = std::max(0, shell.context().fh2_skill_points);
  auto is_un = [&](size_t i) { return i < 25u && ((mask & (1u << uint32_t(i))) != 0u); };
  auto is_adj = [&](size_t i) {
    if (i >= 25u || is_un(i)) return false;
    const size_t r = i / 5u, c = i % 5u;
    return (r > 0u && is_un((r - 1u) * 5u + c)) || (r + 1u < 5u && is_un((r + 1u) * 5u + c)) ||
           (c > 0u && is_un(r * 5u + c - 1u)) || (c + 1u < 5u && is_un(r * 5u + c + 1u));
  };
  int unlocked_cnt = 0;
  for (size_t i = 0; i < 25u; ++i) {
    if (is_un(i)) ++unlocked_cnt;
  }

  out_ui.rect(f.x(150), f.y(154), f.x(634), f.y(638), ui::rgba(148, 150, 154, 232));
  const float cell = 86.0f * s, gap = 7.5f * s;
  for (int pass = 0; pass < 2; ++pass) {
    for (size_t i = 0; i < 25u; ++i) {
      const bool focused = (i == sel);
      if ((pass == 0 && focused) || (pass == 1 && !focused)) continue;
      const size_t r = i / 5u, c = i % 5u;
      const float lift = focused ? 5.0f * s : 0.0f;
      const float cx0 = f.x(162.0f) + float(c) * (cell + gap) - lift;
      const float cy0 = f.y(166.0f) + float(r) * (cell + gap) - lift;
      const float cx1 = cx0 + cell + 2.0f * lift, cy1 = cy0 + cell + 2.0f * lift;
      const bool un = is_un(i), adj = is_adj(i);
      const uint32_t bg = un ? kPerkYellow : (adj ? kPerkCardWhite : ui::rgba(180, 182, 186, 224));
      const uint32_t ic_tint = (un || adj) ? ui::rgba(26, 28, 32, 255) : ui::rgba(128, 130, 136, 170);
      if (focused) out_ui.shadow(cx0, cy0, cx1, cy1, ui::rgba(0, 0, 0, 155), 0.0f, 12.0f * s);
      out_ui.rect(cx0, cy0, cx1, cy1, bg, 6.0f * s);
      (void)draw_perk_img(out_ui, kPerkIconKeys[i], cx0 + 10.0f * s, cy0 + 10.0f * s, cx1 - 10.0f * s, cy1 - 10.0f * s,
                          ic_tint);
      if (focused) {
        if (flow && flow->perk_flash_timer_s > 0.0) {
          const uint8_t fa = uint8_t(std::clamp(flow->perk_flash_timer_s / 0.45, 0.0, 1.0) * 215.0);
          out_ui.rect(cx0, cy0, cx1, cy1, ui::rgba(255, 255, 255, fa), 6.0f * s);
        }
        out_ui.frame(cx0, cy0, cx1, cy1, kPerkOrange, 4.0f * s, 6.0f * s);
      }
      out_ui.add_hit(cx0, cy0, cx1, cy1, ui::kHitRow, int(i));
    }
  }

  ShellFh2PerkEntry cur{};
  if (sel < perks.size()) {
    cur = perks[sel];
  } else {
    cur.id = int(sel);
    cur.cost_sp = 1;
    cur.title = (sel == 12u) ? "CHAMELEON" : ((sel == 7u) ? "BOUNTY HUNTER" : ("PERK #" + std::to_string(sel + 1u)));
    cur.desc = (sel == 7u) ? "Festival Cars with Head to Head bounties can be seen on the mini-map"
                           : "Win 25% more Credits when you earn a new Wristband";
  }
  const bool cur_un = is_un(sel), cur_adj = is_adj(sel);
  draw_perk_right_panels(out_ui, cur, sel, cur_un, cur_adj, sp_avail, unlocked_cnt, f);

  if (flow && flow->perk_confirm_open) {
    draw_perk_unlock_confirm_modal(out_ui, *flow, f, fw, fh);
  } else {
    std::vector<std::pair<std::string, std::string>> prompts;
    if (!cur_un && cur_adj && sp_avail >= std::max(1, cur.cost_sp)) prompts.push_back({"A", "Unlock Perk"});
    prompts.push_back({"B", "Back"});
    draw_fh2_help_bar(out_ui, fw, fh, prompts);
  }
  if (flow && flow->saving_toast_timer_s > 0.0) {
    draw_fh2_saving_spinner_toast(ctx.anim_time, float(std::min(1.0, flow->saving_toast_timer_s / 0.35)), fw, fh,
                                  out_ui);
  }
  return true;
}

bool draw_fh2_skill_tree_scene(const MultiGameShell& shell, const Fh2RetailMenuContext& ctx, float fw, float fh,
                               ui::List& out_ui) {
  return draw_fh2_retail_perks_grid(shell, ctx, nullptr, fw, fh, out_ui);
}

void bind_fh2_event_hub_slot(SceneScreen& sc, const SceneDraw& sd, int btn, size_t slot, size_t ridx,
                             const Fh2CareerEventRow* row, bool is_sel, const Fh2RetailMenuContext& ctx) {
  sc.show(btn, 1.0f);
  sc.hide(child(sd, btn, "Guides"));
  sc.hide(child(sd, btn, "MessageCount"));
  sc.hide(child(sd, btn, "STATUS_LABEL_RIGHT"));
  if (const int hl = child(sd, btn, "Orange_HL"); hl >= 0) {
    if (is_sel) {
      sc.show(hl, 1.0f);
      sc.at(hl).tint = ui::rgba(255, 136, 14, 255);
    } else {
      sc.hide(hl);
    }
  }
  const std::string cat_s = row ? upper_utf8(row->category.empty() ? row->mode : row->category)
                                : loc_upper(ctx.loc, "Events", "IDS_Championship", "CHAMPIONSHIP");
  const std::string title_s =
      row ? upper_utf8(row->title)
          : (upper_utf8(ctx.hub_name) + " " + loc_upper(ctx.loc, "Events", "IDS_Championship", "CHAMPIONSHIP"));
  const std::string sub_s =
      row ? upper_utf8(row->subtitle) : loc_upper(ctx.loc, "Events", "IDS_SeriesDesc", "4-EVENT HORIZON SERIES");
  const std::string rew_s = (row && !row->reward_text.empty())
                                ? upper_utf8(row->reward_text)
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
  if (const int d1 = child(sd, btn, "Desc_Text"); d1 >= 0) sc.text(d1, clamp_text_width(sd, d1, title_s, 152.0f));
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
      sc.text(child(sd, tt, "TitleTapeText_Previous"), upper_utf8(ctx.hub_name));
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
      const bool is_sel = has_row ? (ridx == sel) : (slot == 0u);
      bind_fh2_event_hub_slot(sc, sd, btn, slot, ridx, has_row ? &rows[ridx] : nullptr, is_sel, ctx);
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

}  // namespace fh2ui
}  // namespace carview
