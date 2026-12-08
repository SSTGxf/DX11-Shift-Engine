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
  const int sp_avail = std::max(0, sctx.fh2_skill_points);
  const int ws_pending = std::max(ctx.pending_wheelspins, sctx.fh2_pending_wheelspins);
  const std::string last_ws =
      !ctx.last_wheelspin_label.empty() ? ctx.last_wheelspin_label : sctx.fh2_last_wheelspin_label;
  bind_fh2_skill_tree_panels(sc, sd, ctx, cur_perk, is_unlocked(sel), is_adjacent(sel), sp_avail);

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

  draw_fh2_skill_wheelspin_card(out_ui, ctx, f, ws_pending, last_ws);

  draw_fh2_help_bar(out_ui, fw, fh,
                    {{"A", loc_upper(ctx.loc, "Perks", "IDS_UnlockPerk", "UNLOCK PERK")},
                     {"Y", loc_upper(ctx.loc, "Wheelspin", "IDS_Wheelspin", "WHEELSPIN")},
                     {"B", loc_upper(ctx.loc, "HelpButtons", "IDS_Back", "BACK")}});
  return drawn > 0;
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
