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
#include "runtime/game_session.h"
#include "scene_screen.h"
#include "scene_timeline.h"
#include "shift/core/string_utils.h"
#include "titles/fh2/fh2_freeroam_menus.h"
#include "titles/fh2/fh2_ftue_screens.h"
#include "titles/fh2/fh2_garage_flow.h"
#include "titles/fh2/fh2_retail_ui_tiles.h"
#include "traffic/roads.h"
#include "ui/ui4_scene_toolkit.h"
#include "ui4_chrome.h"

namespace carview {
using shift::core::iends_with_ascii;
using shift::core::lower_ascii;
using namespace fh2ui;
namespace fh2ui {
// --- Retail FH2 Overlay & Menu Scenes -------------------------------------

bool draw_fh2_video_calibration_scene(const Fh2RetailMenuContext& ctx, float fw, float fh, ui::List& out_ui) {
  SceneScreen sc("830_GAMMA_ADJUST");
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  const SceneFrame f = SceneScreen::frame(fw, fh);
  sc.bindings().fit_text = false;

  (void)ui4_timeline_cache().drive_slide(sc, "fh2:830_GAMMA_ADJUST", "DEFAULT", 1.0f / 60.0f, 0u, false);
  sc.show(sc.node("BG_Fade"), 0.25f);
  for (const char* p : {"PlayerBar", "Group_FOOTER/ButtonBar", "Group_BLADE/Group_MENU/Old",
                        "Group_BLADE/Group_MENU/Group_NINE_GRID_GAMMA", "Group_BLADE/Group_MENU/Group_NINE_GRID_GAMMA2",
                        "Group_BLADE/Group_MENU/SELECTION_BAR2", "Group_BLADE/Group_MENU/SELECTION_BAR3"}) {
    sc.hide(sc.node(p));
  }

  if (const int tt = sc.node("TitleTape"); tt >= 0) {
    ui4kit::show_subtree_raised(sc, tt, 1.0f);
    const int grp = child(sd, tt, "Group");
    sc.hide(child(sd, grp, "TitleTapeText_Previous"));
    sc.text(child(sd, grp, "TitleTapeText"), loc_upper(ctx.loc, "Options", "IDS_Video", "VIDEO"));
  }

  static constexpr uint8_t kTileLuma[5] = {8, 16, 24, 32, 42};
  for (int i = 1; i <= 5; ++i) {
    const int gn = sc.node("Group_NINE_GRID_" + std::to_string(i));
    if (gn < 0) continue;
    ui4kit::show_subtree_raised(sc, gn, 1.0f);
    const uint8_t luma = kTileLuma[i - 1];
    if (const int bx = child(sd, gn, "box_" + std::to_string(i)); bx >= 0) {
      sc.at(bx).tint = ui::rgba(luma, luma, luma, 255);
    }
    if (const int tx = child(sd, gn, "Text_" + std::to_string(i)); tx >= 0) {
      sc.text(tx, std::to_string(i));
      sc.at(tx).tint = ui::rgba(0, 0, 0, 255);
    }
  }
  if (const int gb = sc.node("Gamma_Backer"); gb >= 0) {
    sc.show(gb, 1.0f);
    sc.at(gb).tint = ui::rgba(4, 4, 6, 255);
  }

  if (const int gs = sc.node("GAMMA_SLIDER"); gs >= 0) {
    ui4kit::show_subtree_raised(sc, gs, 1.0f);
    const int g = child(sd, gs, "Group");
    sc.text(child(sd, g, "Text_Label"), "Brightness");
    sc.text(child(sd, g, "Text_Setting"), "60");
    if (const int sb = child(sd, g, "SELECTION_BAR"); sb >= 0) {
      sc.show(sb, 1.0f);
      if (const int r = child(sd, sb, "Rectangle"); r >= 0) sc.at(r).tint = ui::rgba(242, 82, 29, 255);
    }
    if (const int ts = child(sd, g, "TUNING_SLIDER"); ts >= 0) {
      sc.hide(child(sd, ts, "Slider_History"));
      sc.hide(child_path(sd, ts, "Slider_Fill/ARROWS"));
      const int empty = child_path(sd, ts, "PROGRESS_BAR_STATIC_BKG/StatBarEmpty");
      const int fill = child_path(sd, ts, "Slider_Fill/Group/StatBarFill");
      float bar_len = 220.0f;
      if (empty >= 0) {
        const auto er = sd.rect(empty);
        if (er[2] - er[0] > 24.0f && er[2] - er[0] < 400.0f) bar_len = er[2] - er[0];
        sc.at(empty).visible_width = bar_len;
      }
      if (fill >= 0) sc.at(fill).visible_width = bar_len * 0.60f;
    }
  }

  if (const int ss = sc.node("SUBTITLE_SPINNER"); ss >= 0) {
    ui4kit::show_subtree_raised(sc, ss, 1.0f);
    sc.hide(child(sd, ss, "EMPTY_BAR"));
    const int g = child(sd, ss, "Group");
    sc.text(child(sd, g, "Text_Label"), "Subtitles");
    sc.text(child(sd, g, "Text_Current"), "Disable");
    sc.hide(child(sd, g, "Text_Prev"));
    sc.hide(child(sd, g, "Text_Next"));
    sc.hide(child(sd, g, "Text_Percent"));
    sc.hide(child(sd, g, "ARROWS"));
    if (const int sb = child(sd, g, "SELECTION_BAR"); sb >= 0) {
      if (const int r = child(sd, sb, "Rectangle"); r >= 0) sc.at(r).tint = ui::rgba(246, 246, 248, 255);
    }
  }

  if (const int gd = sc.node("Group_DESCRIPTION"); gd >= 0) {
    ui4kit::show_subtree_raised(sc, gd, 1.0f);
    sc.hide(child(sd, gd, "TEXT_TITLE"));
    const int dn = child_path(sd, gd, "SCROLLING_TEXT/TEXT_DESCRIPTION");
    const std::string desc =
        "To adjust the brightness of your screen, move the slider so that the '1' is barely visible.";
    sc.text(dn, dn >= 0 ? sc.wrap(dn, desc, 490.0f) : desc);
  }

  const int drawn = sc.draw(out_ui, f);
  out_ui.add_hit(0.0f, 0.0f, fw, fh, ui::kHitConfirm, 0);
  draw_fh2_help_bar(out_ui, fw, fh, {{"A", "Save"}, {"Y", "Reset to Default"}});
  return drawn > 0;
}

bool draw_fh2_title_scene(const Fh2RetailMenuContext& ctx, float fw, float fh, ui::List& out_ui) {
  if (const auto* bf = active_fh2_boot_flow_host(); bf && bf->is_video_calibration_active()) {
    return draw_fh2_video_calibration_scene(ctx, fw, fh, out_ui);
  }
  const SceneFrame f = SceneScreen::frame(fw, fh);
  // Subtle dark bottom edge vignette matching retail FH2 PressStart screen.
  out_ui.fullscreen_band(0.0f, fh - 110.0f * f.s, fw, fh, ui::rgba(8, 12, 20, 0), ui::rgba(8, 12, 20, 195));

  // Retail FH2 Title Screen (120_P_PRE_SPLASH): Content group rests off-screen right
  // until shifted by (-405, +248) into the bottom-right quadrant over looping PressStart.wmv.
  bool drew_scene_logo = false;
  SceneScreen sc("120_P_PRE_SPLASH");
  if (sc.ok()) {
    SceneTimeline tl;
    tl.bind(sc.scene().scene());
    if (tl.ok()) {
      tl.go_to(0, "Start");
      tl.advance(2.0f);
      (void)sc.play(tl);
    }
    sc.bindings().ignore_zero_alpha = true;
    sc.bindings().fit_text = false;
    for (const char* n : {"Video", "Fader", "Start", "Install", "ButtonBar", "BREADCRUMB", "menu_shadow", "Menu"}) {
      sc.hide(sc.node(n));
    }
    if (const int content = sc.node("Content"); content >= 0) {
      show_subtree_raised(sc, content, 1.0f);
      sc.at(content).dx = -405.0f;
      sc.at(content).dy = 248.0f;
      if (const int tape = sc.node("TitleTape"); tape >= 0) sc.at(tape).scale = 1.0f;
      const std::string prompt = loc_upper(ctx.loc, "Main", "IDS_PressStart", "PRESS START");
      if (const int tt = sc.node("TitleTapeText"); tt >= 0) sc.text(tt, prompt);
      drew_scene_logo = (sc.draw(out_ui, f) > 0);
    }
  }
  if (!drew_scene_logo) {
    std::array<float, 4> logo_uv{};
    if (ui4::texture("T:UI4/Common/Forza_Logo5_2", logo_uv) || ui4::texture("OpeningTitles/HorizonLogo", logo_uv)) {
      out_ui.image(f.x(928.0f), f.y(414.0f), f.x(1168.0f), f.y(592.0f), logo_uv, ui::rgba(255, 255, 255, 255));
    }
    out_ui.rect(f.x(932.0f), f.y(597.0f), f.x(1164.0f), f.y(599.0f), ui::rgba(255, 255, 255, 225));
    const std::string prompt = loc_upper(ctx.loc, "Main", "IDS_PressStart", "PRESS START");
    const ui::TextStyle pts = ui4::style(ui::Font::kB, 21.0f * f.s, ui::rgba(255, 255, 255, 245), ui::Align::kCenter);
    out_ui.text(f.x(1048.0f), f.y(605.0f), prompt, pts);
  }
  out_ui.add_hit(0.0f, 0.0f, fw, fh, ui::kHitConfirm, 0);
  return true;
}

bool draw_fh2_controller_loading_scene(const Fh2RetailMenuContext& ctx, float fw, float fh, ui::List& out_ui) {
  SceneScreen sc("H_CONTROLLER_LOADING_SCREEN");
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  const SceneFrame f = SceneScreen::frame(fw, fh);
  sc.bindings().fit_text = false;

  sc.hide(sc.node("Group-360_WHEEL"));
  sc.hide(sc.node("Group_BRISTOL"));
  sc.hide(sc.node("Group_PEDALS"));
  sc.hide(sc.node("OptionsBacker"));
  sc.hide(sc.node("CONTROL_IMAGE"));
  sc.hide(sc.node("Line"));
  sc.hide(sc.node("Text_Anim"));

  sc.show(sc.node("BG"), 1.0f);
  sc.show(sc.node("Dimmer"), 0.56f);
  sc.show(sc.node("Group_CONTROL"), 1.0f);

  if (const int gt = sc.node("Group_TEXT"); gt >= 0) {
    sc.show(gt, 1.0f);
    auto bind_ctrl = [&](std::string_view grp_name, std::string_view txt_name, std::string_view id, std::string_view fb,
                         float target_x, float target_y) {
      const int g = child_ci(sd, gt, grp_name);
      if (g < 0) return;
      show_subtree_raised(sc, g, 1.0f);
      int t = child_ci(sd, g, txt_name);
      if (t < 0) t = first_text_child(sd, g);
      if (t >= 0) {
        sc.show(t, 1.0f);
        sc.text(t, loc_upper(ctx.loc, "Controls", id, fb));
        sc.at(g).dx = target_x - sd.at(t)[0];
        sc.at(g).dy = target_y - sd.at(t)[1];
      }
    };
    // Match exact retail orange pointer callout tips on H_CONTROLLER_LOADING_SCREEN.
    bind_ctrl("Group_LT", "TEXT_LT", "IDS_Brake", "BRAKE", 482.0f, 236.0f);
    bind_ctrl("Group_LTS", "TEXT_LTS", "IDS_Steering", "STEERING", 472.0f, 366.0f);
    bind_ctrl("Group_RT", "TEXT_RT", "IDS_Gas", "GAS", 796.0f, 236.0f);
    bind_ctrl("Group_RB", "TEXT_RB", "IDS_ChangeView", "CHANGE VIEW", 796.0f, 280.0f);
    bind_ctrl("Group_Y", "TEXT_Y", "IDS_Rewind", "REWIND", 796.0f, 320.0f);
    bind_ctrl("Group_B", "TEXT_B", "IDS_EBrake", "E-BRAKE", 796.0f, 418.0f);
    bind_ctrl("Group_RTS", "TEXT_RTS", "IDS_FreeLook", "FREE LOOK", 796.0f, 452.0f);
    for (const char* hide_grp : {"Group_A", "Group_X", "Group_LB", "Group_DPadUp", "Group_BACK"}) {
      sc.hide(child_ci(sd, gt, hide_grp));
    }
  }
  if (const int info = sc.node("Info"); info >= 0) {
    show_subtree_raised(sc, info, 1.0f);
    sc.hide(child(sd, info, "TEXT_LOADING"));
    const int sp = child(sd, info, "Spinner");
    const int spin = child(sd, sp, "LoadSpinner");
    if (spin >= 0) {
      sc.at(info).dx = 1185.0f - sd.at(spin)[0];
      sc.at(info).dy = 656.0f - sd.at(spin)[1];
      sc.at(spin).extra_angle = -float(ctx.anim_time * 3.8);
    }
  }
  return sc.draw(out_ui, f) > 0;
}

bool draw_fh2_loading_scene(const Fh2RetailMenuContext& ctx, const MultiGameUi4Host* ui4_host, float fw, float fh,
                            ui::List& out_ui) {
  if (const auto* bf = active_fh2_boot_flow_host(); bf && bf->is_fresh_boot_loading()) {
    if (draw_fh2_controller_loading_scene(ctx, fw, fh, out_ui)) return true;
  }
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
      // Never draw Event_Info directly over Body_Text (fixes text collision on tip loading cards).
      if (!ctx.loading_event.empty() && tip_s.empty()) {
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

bool draw_fh2_pause_scene(const Fh2RetailMenuContext& ctx, const MultiGameShell* shell, float fw, float fh,
                          ui::List& out_ui) {
  return draw_fh2_retail_pause_4tab(ctx, shell, fw, fh, out_ui);
}

void handle_fh2_pause_4tab_nav(GameSession& s, int nav_input) {
  const auto nav = static_cast<ShellNavInput>(nav_input);
  auto& sh = s.sys.game_shell;
  const int tab = std::clamp(sh.fh2_pause_tab(), 0, 3);
  int cur = int(sh.main_cursor());
  if (nav == ShellNavInput::kTabNext) {
    sh.set_fh2_pause_tab(std::min(3, tab + 1));
    sh.set_main_cursor(0);
    return;
  }
  if (nav == ShellNavInput::kTabPrev) {
    sh.set_fh2_pause_tab(std::max(0, tab - 1));
    sh.set_main_cursor(0);
    return;
  }
  if (nav == ShellNavInput::kLeft || nav == ShellNavInput::kRight || nav == ShellNavInput::kUp ||
      nav == ShellNavInput::kDown) {
    const int d =
        (nav == ShellNavInput::kLeft) ? 0 : (nav == ShellNavInput::kRight ? 1 : (nav == ShellNavInput::kUp ? 2 : 3));
    static constexpr int kHome[7][4] = {{0, 1, 0, 3}, {0, 2, 1, 4}, {1, 2, 2, 5}, {3, 4, 0, 3},
                                        {3, 5, 1, 4}, {4, 6, 2, 5}, {5, 6, 2, 6}};
    static constexpr int k5Col[5][4] = {{0, 2, 0, 1}, {1, 2, 0, 1}, {0, 3, 2, 2}, {2, 3, 3, 4}, {2, 4, 3, 4}};
    static constexpr int kCars[5][4] = {{0, 1, 0, 0}, {0, 3, 1, 2}, {0, 4, 1, 2}, {1, 3, 3, 4}, {2, 4, 3, 4}};
    const int next = (tab == 0) ? kHome[std::clamp(cur, 0, 6)][d]
                                : (tab == 2 ? kCars[std::clamp(cur, 0, 4)][d] : k5Col[std::clamp(cur, 0, 4)][d]);
    sh.set_main_cursor(size_t(next));
    return;
  }
  if (nav != ShellNavInput::kConfirm) return;
  s.sys.ui4_host.set_screen(MultiGameUiScreen::kHud);
  if ((tab == 0 && cur == 0)) {
    s.sys.ui4_host.set_screen(MultiGameUiScreen::kMapOrSeason);
    s.title->on_toggle_map_opened(s);
  } else if ((tab == 0 && cur == 2) || (tab == 2 && cur == 0)) {
    sh.set_garage_buy_mode(true);
    sh.set_garage_cursor(0);
    sh.open(ShellScreen::kGarage);
  } else if (tab == 2 && cur == 1) {
    sh.set_garage_buy_mode(false);
    sh.set_garage_cursor(0);
    sh.open(ShellScreen::kGarage);
  } else if ((tab == 3 && cur == 2) || (tab == 2 && cur == 3)) {
    sh.set_perk_cursor(12);  // Center (2,2) CHAMELEON matching retail FH2
    sh.open(ShellScreen::kPerks);
  } else if (tab == 0 && cur == 5) {
    ShellStepResult r{};
    r.open_photo_mode = true;
    s.handle_shell_result(r);
  } else if (tab == 0 && (cur == 3 || cur == 6)) {
    s.open_engine_settings_menu(/*return_to_pause=*/false);
  } else if (tab == 3 && (cur == 0 || cur == 1)) {
    sh.open(ShellScreen::kEventPicker);
  } else {
    s.sys.ui4_host.set_screen(MultiGameUiScreen::kPause);
  }
}

namespace {

void bind_car_select_showcase(SceneScreen& sc, const SceneDraw& sd, const ShellCarEntry& car, bool buy_mode,
                              std::array<float, 4>& out_car_rect) {
  constexpr uint32_t kWhite = ui::rgba(255, 255, 255, 255);
  const int cs = sc.node("CAR_STATS");
  if (cs < 0) return;
  sc.show(cs, 1.0f);
  for (const char* h : {"CAR_RENTAL", "BUY_CAR", "BARNFIND_TEXT", "Infobar", "Pill02", "CatagoryBar1", "CatagoryBar2"})
    sc.hide(sd.find(h, cs));
  std::string model_s = car.display_name;
  if (model_s.size() > 5 && std::isdigit(static_cast<unsigned char>(model_s[0]))) model_s = model_s.substr(5);
  if (!car.make_name.empty() && model_s.rfind(car.make_name, 0) == 0) {
    model_s = model_s.substr(car.make_name.size());
    while (!model_s.empty() && model_s.front() == ' ') model_s.erase(model_s.begin());
  }
  if (const int cn = sd.find("TEXT_CAR_NAME", cs); cn >= 0) {
    sc.show(sd.find("TitleBar", cs), 1.0f);
    sc.show(cn, 1.0f);
    sc.text(cn, model_s);
    sc.at(cn).tint = kWhite;
  }
  const int info = sd.find("INFO", cs);
  if (info >= 0) {
    ui4kit::show_subtree_raised(sc, info, 1.0f);
    for (const char* th :
         {"FLAG", "CAR_LEVEL", "Tokens_Stacker", "Token_Icon_white", "TEXT_PRICE_TOKENS", "TEXT_PRICE_DISCOUNT"}) {
      sc.hide(sd.find(th, info));
    }
    sc.text(sd.find("TEXT_MANUFACTURER", info), car.make_name);
    sc.text(sd.find("TEXT_YEAR", info), std::to_string(car.year > 1900 ? car.year : 1968));
    const std::string cls =
        car.class_letter.empty() ? MultiGameShell::class_letter_for_pi("fh2", car.current_pi) : car.class_letter;
    if (const int csm = sd.find("CLASS_SM", info); csm >= 0) {
      sc.hide(sd.find("CLASS_Gradient", csm));
      sc.text(sd.find("TEXT_PI", csm), std::to_string(car.current_pi));
      if (const int cln = sd.find("CLASS", csm); cln >= 0) sc.at(cln).texture = class_lg_texture(cls);
    }
    const std::string disp_lo = shift::core::lower_ascii(car.display_name);
    const bool is_awd = (disp_lo.find("quattro") != std::string::npos || disp_lo.find("bowler") != std::string::npos ||
                         disp_lo.find("awd") != std::string::npos);
    sc.text(sd.find("TEXT_DRIVETRAIN", info), is_awd ? "AWD" : "RWD");
    if (const int dt = sd.find("DRIVETRAIN", info); dt >= 0) {
      sc.show(dt, 1.0f);
      sc.at(dt).texture = is_awd ? "T:UI4/Common/Drivetrain_AWD_Front" : "T:UI4/Common/Drivetrain_RWD_Rear";
      sc.at(dt).tint = kWhite;
    }
    if (const int lg = sd.find("LOGO", info); lg >= 0) {
      std::string make_tok = car.make_name;
      for (char& ch : make_tok) {
        if (ch == ' ' || ch == '-') ch = '_';
      }
      sc.at(lg).texture = "T:UI4/Logos/Manufacturer_Logos_LG/L_MAN_" + make_tok + "_Logo";
    }
    const std::string div_str =
        (car.current_pi < 400)
            ? "Cult Classics"
            : ((car.year > 0 && car.year <= 1974 && car.current_pi < 620)
                   ? "Classic Performance"
                   : ((car.current_pi >= 801)
                          ? "Supercars"
                          : ((disp_lo.find("bowler") != std::string::npos) ? "Performance Cars" : "Sports Cars")));
    sc.text(sd.find("TEXT_BUCKET_TITLE", info), "RACE DIVISION");
    sc.text(sd.find("TEXT_BUCKET", info), div_str);
    if (const int pr = sd.find("PRICE", info); pr >= 0) {
      if (buy_mode) {
        ui4kit::show_subtree_raised(sc, pr, 1.0f);
        sc.text(sd.find("TEXT_PRICE_TITLE", pr), "PRICE");
        sc.text(sd.find("TEXT_PRICE_CREDITS", pr), format_credits(int64_t(car.price_cr)));
        for (const char* th : {"Tokens_Stacker", "Token_Icon_white", "TEXT_PRICE_TOKENS", "TEXT_PRICE_DISCOUNT"})
          sc.hide(sd.find(th, pr));
      } else {
        sc.hide(pr);
      }
    }
  }
  static constexpr std::array<const char*, 5> kStatNames = {"SPEED", "HANDLING", "ACCELERATION", "LAUNCH", "BRAKING"};
  if (const int st = sd.find("STATS", cs); st >= 0) {
    ui4kit::show_subtree_raised(sc, st, 1.0f);
    for (int i = 0; i < 5; ++i) {
      const std::string bname =
          (i == 0) ? "CAR_STATS_PERFORMANCE_BARS" : ("CAR_STATS_PERFORMANCE_BARS" + std::to_string(i + 1));
      const int row = sd.find(bname, st);
      if (row < 0) continue;
      const float val = std::clamp(car.stats_0_10[size_t(i)], 0.0f, 10.0f);
      char vbuf[16];
      std::snprintf(vbuf, sizeof(vbuf), "%.1f", val);
      sc.text(sd.find("TEXT_NAME", row), kStatNames[size_t(i)]);
      sc.text(sd.find("TEXT_VALUE", row), vbuf);
      if (const int bar = sd.find("Bar", row); bar >= 0) ui4kit::show_subtree_raised(sc, bar, 1.0f);
      sc.hide(sd.find("Rectangle_Back", row));
      if (const int emp = sd.find("StatBarEmpty", row); emp >= 0) {
        sc.show(emp, 0.45f);
        sc.at(emp).texture = "DIRTTEXTURES/STATBAREMPTY";
        sc.at(emp).tint = ui::rgba(140, 148, 162, 255);
        sc.at(emp).visible_width = 170.0f;
      }
      if (const int fill = sd.find("StatBarFill", row); fill >= 0) {
        sc.show(fill, 1.0f);
        sc.at(fill).texture = "DIRTTEXTURES/STATBARFILL";
        sc.at(fill).tint = kWhite;
        sc.at(fill).visible_width = std::max(2.0f, 170.0f * (val * 0.1f));
      }
    }
  }
  if (const int ct = sd.find("Car_Thumb_", cs); ct >= 0) {
    out_car_rect = sd.rect(ct);
    if (car.has_thumb) sc.hide(ct);
  }
}

bool draw_car_select_scene_common(const MultiGameShell& shell, const Fh2RetailMenuContext& ctx,
                                  const std::vector<size_t>& list, size_t cursor, bool buy_mode,
                                  const std::string& title,
                                  const std::vector<std::pair<std::string, std::string>>& prompts, float fw, float fh,
                                  ui::List& out_ui) {
  constexpr uint32_t kWhite = ui::rgba(255, 255, 255, 255);
  constexpr uint32_t kOrange = ui::rgba(242, 82, 29, 255);
  if (list.empty()) return false;
  const ShellCarEntry* cur = shell.catalog_car(list[std::min(cursor, list.size() - 1u)]);
  if (!cur) return false;
  SceneScreen sc("108_C_BUY_CARSELECT");
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  const SceneFrame f = SceneScreen::frame(fw, fh);
  sc.bindings().fit_text = false;

  sc.show(sc.node("BG_Fade"), 0.58f);
  for (const char* h : {"Timer", "BlackOut", "OnlineRoadtrip_Background", "PACK_NAME", "PRICE_INFO", "SPINNER"})
    sc.hide(sc.node(h));
  if (const int tt = sc.node("TitleTape"); tt >= 0) {
    ui4kit::show_subtree_raised(sc, tt, 1.0f);
    const int grp = child(sd, tt, "Group"), prev = child(sd, grp, "TitleTapeText_Previous"),
              main = child(sd, grp, "TitleTapeText");
    sc.hide(prev);
    sc.text(main, title);
    if (prev >= 0 && main >= 0) sc.at(main).dx = sd.at(prev)[0] - sd.at(main)[0];
  }

  std::array<float, 4> hero_rect{404.0f, 228.0f, 878.0f, 500.0f};
  bind_car_select_showcase(sc, sd, *cur, buy_mode, hero_rect);

  struct SlotThumb {
    int node = -1;
    int list_idx = -1;
    std::array<float, 4> rect{};
    const ShellCarEntry* car = nullptr;
  };
  std::vector<SlotThumb> slot_thumbs;
  const int clist = sc.node("CAR_LIST");
  float list_dx = 0.0f;
  if (clist >= 0) {
    sc.show(clist, 1.0f);
    sc.show(sd.find("Group", clist), 1.0f);
    if (const int s1 = sd.find("CAR_LIST_ITEM_1", clist); s1 >= 0) {
      const int bg1 = sd.find("Rectangle", s1);
      const float x1 = (bg1 >= 0) ? sd.rect(bg1)[0] : sd.at(s1)[0];
      if (x1 < 120.0f) {
        list_dx = 240.0f - x1;
        sc.at(clist).dx = list_dx;
      }
    }
  }
  const int base_idx = int(cursor) - 1;
  for (int slot = 0; slot < 15; ++slot) {
    const int item = (clist >= 0) ? sd.find("CAR_LIST_ITEM_" + std::to_string(slot), clist) : -1;
    if (item < 0) continue;
    if (slot >= 6) {
      sc.hide(item);
      continue;
    }
    const int list_i = base_idx + slot;
    ui4kit::show_subtree_raised(sc, item, 1.0f);
    sc.hide(sd.find("Icons", item));
    sc.hide(sd.find("CLUB_IMAGE", item));
    if (list_i < 0 || size_t(list_i) >= list.size()) {
      sc.hide(sd.find("HL_Orange", item));
      sc.hide(sd.find("CAR_IMAGE_NEW", item));
      if (const int bg = sd.find("Rectangle", item); bg >= 0) sc.at(bg).tint = ui::rgba(110, 114, 118, 200);
      continue;
    }
    const bool is_sel = (slot == 1);
    if (const int hl = sd.find("HL_Orange", item); hl >= 0) {
      if (is_sel) {
        sc.show(hl, 1.0f);
        sc.at(hl).tint = kOrange;
      } else {
        sc.hide(hl);
      }
    }
    if (const int sh = sd.find("Shadow", item); sh >= 0) sc.show(sh, is_sel ? 0.85f : 0.40f);
    const ShellCarEntry* c = shell.catalog_car(list[size_t(list_i)]);
    const int img = sd.find("CAR_IMAGE_NEW", item);
    std::array<float, 4> ir{};
    if (img >= 0) {
      ir = sd.rect(img);
      if (c && c->has_thumb) sc.hide(img);
    }
    slot_thumbs.push_back({item, list_i, ir, c});
  }

  bind_anthem_player_bar(sc, sc.node("PlayerBar"), ctx);
  prepare_inline_button_bar(sc, sc.node("ButtonBar"));
  const int drawn = sc.draw(out_ui, f);

  if (cur->has_thumb && hero_rect[2] > hero_rect[0] && hero_rect[3] > hero_rect[1]) {
    out_ui.image(f.x(hero_rect[0]), f.y(hero_rect[1]), f.x(hero_rect[2]), f.y(hero_rect[3]), cur->thumb_uv, kWhite);
  }
  for (const auto& st : slot_thumbs) {
    (void)ui4kit::emit_scene_hit(out_ui, sd, f, st.node, ui::kHitRow, st.list_idx, list_dx, 0.0f, 1.0f);
    if (st.car && st.car->has_thumb && st.rect[2] > st.rect[0] && st.rect[3] > st.rect[1]) {
      out_ui.image(f.x(st.rect[0] + list_dx), f.y(st.rect[1]), f.x(st.rect[2] + list_dx), f.y(st.rect[3]),
                   st.car->thumb_uv, kWhite);
    }
  }
  draw_fh2_help_bar(out_ui, fw, fh, prompts);
  return drawn > 0;
}

}  // namespace

bool draw_fh2_retail_buy_car_scene(const MultiGameShell& shell, const Fh2RetailMenuContext& ctx, float fw, float fh,
                                   ui::List& out_ui) {
  const bool buy_mode = shell.garage_buy_mode();
  std::vector<size_t> vis = shell.visible_garage_indices();
  if (vis.empty()) return false;
  if (buy_mode) {
    std::stable_sort(vis.begin(), vis.end(), [&](size_t a, size_t b) {
      const auto* ca = shell.catalog_car(a);
      const auto* cb = shell.catalog_car(b);
      const int pa = ca ? ca->current_pi : 999, pb = cb ? cb->current_pi : 999;
      if (pa != pb) return pa < pb;
      return (ca ? ca->make_name : "") < (cb ? cb->make_name : "");
    });
  }
  const size_t cursor = std::min(shell.garage_cursor(), vis.size() - 1u);
  const std::string title = buy_mode ? "BUY CAR" : "MY CARS";
  const std::vector<std::pair<std::string, std::string>> prompts = {
      {"A", "Select"},
      {"B", "Back"},
      {"DPAD", "Toggle"},
      {"X", "Sort"},
      {"Y", buy_mode ? "Show Affordable Cars" : "Filter Make"},
      {"RT", "Filter"},
  };
  return draw_car_select_scene_common(shell, ctx, vis, cursor, buy_mode, title, prompts, fw, fh, out_ui);
}

void draw_fh2_retail_my_cars_scene(const MultiGameShell& shell, const Fh2RetailMenuContext& ctx,
                                   const Fh2GarageFlowState& gf, float fw, float fh, ui::List& out_ui) {
  const std::vector<size_t> owned = collect_fh2_owned_garage_order(shell);
  if (owned.empty()) return;
  const size_t cursor = std::min(gf.my_cars_cursor, owned.size() - 1u);
  const std::vector<std::pair<std::string, std::string>> prompts =
      gf.my_cars_action_open ? std::vector<std::pair<std::string, std::string>>{}
                             : std::vector<std::pair<std::string, std::string>>{
                                   {"A", "Select"}, {"B", "Back"}, {"DPAD", "Toggle"}, {"X", "Sort"}, {"RT", "Filter"}};
  (void)draw_car_select_scene_common(shell, ctx, owned, cursor, false, "MY CARS", prompts, fw, fh, out_ui);
  if (gf.my_cars_action_open) {
    ui4kit::ModalSpec ms{};
    ms.title = "SELECT AN ACTION";
    ms.options = {"GET IN CAR", "VIEW CAR", "SELL CAR", "VIEW HISTORY"};
    ms.selected_option = std::clamp(gf.my_cars_action_cursor, 0, 3);
    ms.prompts = {{"A", "Select"}, {"B", "Cancel"}};
    (void)ui4kit::draw_retail_popup_menu(out_ui, ms, fw, fh, 1.0f / 60.0f);
  }
}

}  // namespace fh2ui
}  // namespace carview
