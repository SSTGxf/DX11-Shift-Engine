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
      sc.text(tt, upper_utf8(title_s));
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
        sc.text(child(sd, ev, "Destination_Text"), upper_utf8(ctx.loading_event));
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
    case 0:  // HOME (exact Anark Grid_Menu_01 slot order: 0=TL, 1=BL, 2=TM yellow, 3=BM yellow, 4=TR, 5=BR-L, 6=BR-R)
      return {
          {loc_upper(loc, "PauseMenu", "IDS_Map", "WORLD MAP"), upper_utf8(ctx.hub_name), 328.0f},
          {loc_upper(loc, "AN_Roadtrip", "IDS_RoadTrip", "ROAD TRIP"),
           std::to_string(ctx.hubs_unlocked) + " / " + std::to_string(std::max(1, ctx.hubs_total)) + " " +
               loc_upper(loc, "Map", "IDS_Hubs", "HUBS"),
           328.0f},
          {loc_upper(loc, "PauseMenu", "IDS_OverallCompletion", "OVERALL COMPLETION"),
           std::to_string(std::max(0, ctx.championships_won)) + " / " +
               std::to_string(std::max(1, ctx.championships_total)),
           154.0f},
          {loc_upper(loc, "Map", "IDS_BarnFinds", "BARN FINDS FOUND"),
           std::to_string(ctx.barns_found) + " / " + std::to_string(std::max(1, ctx.barns_total)), 154.0f},
          {loc_upper(loc, "AN_PauseMenu", "IDS_BuyCars", "BUY CARS"),
           loc_upper(loc, "Garage", "IDS_Autoshow", "AUTOSHOW"), 328.0f},
          {loc_upper(loc, "AN_PauseMenu", "IDS_PhotoMode", "PHOTO MODE"), free_cam_sub, 154.0f},
          {loc_upper(loc, "PauseMenu", "IDS_Tab_Options", "SETTINGS"), ctrl_sub, 154.0f},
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

struct PauseDeferredHit {
  int node = -1;
  uint32_t group = 0;
  int index = -1;
  float dx = 0.0f;
  float dy = 0.0f;
  float stretch_x = 1.0f;
};

void bind_fh2_pause_tabs(SceneScreen& sc, const SceneDraw& sd, const Fh2RetailMenuContext& ctx, int active_tab,
                         int pending_ws, std::vector<PauseDeferredHit>& hits) {
  const std::array<std::string, 4> tab_labels = {
      loc_upper(ctx.loc, "PauseMenu", "IDS_Tab_Home", "HOME"),
      loc_upper(ctx.loc, "PauseMenu", "IDS_Tab_Social", "SOCIAL"),
      loc_upper(ctx.loc, "AN_PauseMenu", "IDS_Autoshow", "CARS"),
      loc_upper(ctx.loc, "AN_PauseMenu", "IDS_Progress", "PROGRESS"),
  };
  const int tc = sc.node("ANTH_TabControl_New");
  if (tc < 0) return;
  sc.show(tc, 1.0f);
  const int items = child(sd, tc, "GROUP_ITEMS");
  float cur_x = 242.0f;
  for (int i = 0; i < 6; ++i) {
    const int tab = child(sd, items, "Tab_" + std::to_string(i + 1));
    if (tab < 0) continue;
    if (i >= 4) {
      sc.hide(tab);
      continue;
    }
    sc.show(tab, 1.0f);
    const int notif = child(sd, tab, "Notification");
    if (i == 3 && pending_ws > 0 && notif >= 0)
      show_subtree_raised(sc, notif, 1.0f);
    else
      sc.hide(notif);

    const int txt = child(sd, tab, "Text_Tab");
    const int bg = child(sd, tab, "TabBg");
    const int div = child(sd, tab, "TabDivider");
    const bool sel = (i == active_tab);
    sc.text(txt, tab_labels[size_t(i)]);
    const float tw = (txt >= 0) ? sd.measure(txt, tab_labels[size_t(i)]) : 64.0f;
    const float tab_w = std::max(80.0f, tw + 30.0f);
    const auto bg_r = (bg >= 0) ? sd.rect(bg) : std::array<float, 4>{250.0f, 0.0f, 330.0f, 40.0f};
    const float orig_bg_w = std::max(24.0f, bg_r[2] - bg_r[0]);
    const float tab_dx = (cur_x + 0.5f * tab_w) - 0.5f * (bg_r[0] + bg_r[2]);
    const float bg_sx = tab_w / orig_bg_w;
    sc.at(tab).dx = tab_dx;
    if (bg >= 0) {
      sc.at(bg).tint = sel ? ui::rgba(255, 241, 57, 255) : ui::rgba(20, 24, 30, 180);
      sc.at(bg).alpha = sel ? 0.99f : 0.72f;
      sc.at(bg).stretch_x = bg_sx;
      hits.push_back({bg, ui::kHitTab, i, tab_dx, 0.0f, bg_sx});
    } else {
      hits.push_back({tab, ui::kHitTab, i, tab_dx, 0.0f, 1.0f});
    }
    if (txt >= 0) {
      sc.at(txt).tint = sel ? ui::rgba(14, 16, 20, 255) : ui::rgba(232, 236, 242, 235);
      sc.at(txt).dx = (cur_x + 0.5f * (tab_w - tw)) - (sd.at(txt)[0] + tab_dx);
    }
    if (div >= 0 && i < 3)
      sc.show(div, 0.55f);
    else
      sc.hide(div);
    cur_x += tab_w + 4.0f;
  }
  if (const int lb = child(sd, tc, "GROUP_LB"); lb >= 0) {
    sc.show(lb, 0.92f);
    sc.at(lb).dx = 0.0f;
  }
  if (const int rb = child(sd, tc, "Component_RB"); rb >= 0) sc.hide(rb);
}

void bind_fh2_pause_grid_tiles(SceneScreen& sc, const SceneDraw& sd, int gm1, int active_tab, int sel_tile,
                               const std::vector<PauseTileSpec>& tiles, std::vector<PauseDeferredHit>& hits,
                               std::array<float, 4>& ws_badge_rect, bool& has_ws_badge) {
  if (gm1 < 0 || tiles.empty()) return;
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
        sc.at(hl).tint = ui::rgba(255, 112, 24, 255);
        sc.at(hl).dy = -40.0f;
      } else {
        sc.hide(hl);
      }
    }
    if (const int sh = child(sd, btn, "Shadow"); sh >= 0) sc.show(sh, sel ? 0.85f : 0.40f);
    const bool yellow_card = (active_tab == 0 && (i == 2u || i == 3u));
    const bool dark_photo_card = (active_tab == 0 && i == 0u);
    const uint32_t card_bg = yellow_card ? ui::rgba(255, 241, 57, 255)
                                         : (dark_photo_card ? ui::rgba(46, 52, 48, 242) : ui::rgba(255, 255, 255, 255));
    const uint32_t title_ink = dark_photo_card ? ui::rgba(248, 250, 252, 255) : ui::rgba(18, 20, 24, 255);
    const uint32_t desc_ink = dark_photo_card ? ui::rgba(205, 212, 218, 220) : ui::rgba(58, 62, 70, 230);
    const PauseTileSpec& sp = tiles[i];

    auto bind_fitted_tile_text = [&](int n, const std::string& raw_txt, float max_w, uint32_t ink) {
      sc.show(n, 1.0f);
      const float tw = sd.measure(n, raw_txt);
      float sc_fit = 1.0f;
      if (tw > max_w && tw > 1.0f) {
        sc_fit = std::clamp(max_w / tw, 0.50f, 1.0f);
        sc.at(n).scale = sc_fit;
      }
      sc.text(n, (tw * sc_fit <= max_w + 1.0f) ? raw_txt : clamp_text_width(sd, n, raw_txt, (max_w / sc_fit) + 1.0f));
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
    if (sp.badge_count > 0 && node_subtree_bounds(sd, btn, ws_badge_rect)) has_ws_badge = true;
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

  const int active_tab = std::clamp(ctx.pause_tab, 0, 3);
  const int pending_ws = std::max(ctx.pending_wheelspins, shell ? shell->context().fh2_pending_wheelspins : 0);
  std::vector<PauseDeferredHit> hits;
  bind_fh2_pause_tabs(sc, sd, ctx, active_tab, pending_ws, hits);

  const std::vector<PauseTileSpec> tiles = build_fh2_pause_tab_tiles(active_tab, ctx, shell);
  const int gm = child(sd, sc.node("Grid_Menu"), "Group");
  sc.hide(child(sd, gm, "Grid_Menu_02"));
  sc.hide(child(sd, gm, "Grid_Menu_03"));
  sc.hide(child(sd, gm, "Grid_Menu_04"));
  const int gm1 = child_path(sd, gm, "Grid_Menu_01/Group");
  const int sel_tile = std::clamp(ctx.pause_tile, 0, int(std::max<size_t>(1, tiles.size())) - 1);
  std::array<float, 4> ws_badge_rect{};
  bool has_ws_badge = false;
  bind_fh2_pause_grid_tiles(sc, sd, gm1, active_tab, sel_tile, tiles, hits, ws_badge_rect, has_ws_badge);

  bind_fh2_pause_home_tiles(sc, gm1, active_tab, sel_tile, ctx);
  bind_anthem_player_bar(sc, sc.node("PlayerBar"), ctx);
  prepare_inline_button_bar(sc, sc.node("ButtonBar"));

  const int drawn = sc.draw(out_ui, f);
  draw_fh2_pause_home_overlays(out_ui, sd, f, gm1, sc.node("ANTH_TabControl_New"), active_tab, sel_tile, pending_ws,
                               ctx);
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
                    {{"A", loc_table(ctx.loc, "HelpButtons", "IDS_Select", "Select")},
                     {"B", loc_table(ctx.loc, "PauseMenu", "IDS_Resume", "Resume")}});
  return drawn > 0;
}

}  // namespace fh2ui
}  // namespace carview
