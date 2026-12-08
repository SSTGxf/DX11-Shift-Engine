#include "titles/fh2/fh2_freeroam_menus.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "runtime/game_session.h"
#include "scene_screen.h"
#include "screens/shell_host.h"
#include "shift/core/string_utils.h"
#include "titles/fh2/fh2_director.h"
#include "titles/fh2/fh2_garage_flow.h"
#include "titles/fh2/fh2_retail_ui_internal.h"
#include "ui/car_stat_widgets.h"
#include "ui4_chrome.h"

namespace carview {
namespace fh2ui {
namespace {

constexpr uint32_t kYellow = ui::rgba(246, 237, 38, 255);
constexpr uint32_t kOrange = ui::rgba(242, 82, 29, 255);
constexpr uint32_t kInk = ui::rgba(20, 22, 26, 255);
constexpr uint32_t kWhite = ui::rgba(255, 255, 255, 255);
constexpr uint32_t kCardWhite = ui::rgba(250, 251, 253, 255);
uint32_t g_live_perks_mask = 0u;

void draw_shadow_txt(ui::List& l, float x, float y, const std::string& txt, ui::TextStyle st, float s,
                     float off = 2.0f) {
  ui::TextStyle sh = st;
  sh.color = ui::rgba(0, 0, 0, uint8_t(std::min<int>(210, int((st.color >> 24) & 0xFFu))));
  l.text(x + off * s, y + off * s, txt, sh);
  l.text(x, y, txt, st);
}

bool draw_disc_img(ui::List& l, std::string_view key, float x0, float y0, float x1, float y1, uint32_t tint = kWhite) {
  std::array<float, 4> uv{};
  if (!carview::ui_texture(std::string(key), uv)) return false;
  l.image(x0, y0, x1, y1, uv, tint);
  return true;
}

void draw_anthem_top_bar(const Fh2RetailMenuContext& ctx, float fw, float fh, ui::List& out_ui) {
  SceneScreen sc("Anth_925_PAUSE_MENU_FIRSTPASS");
  if (!sc.ok()) return;
  const int pb = sc.node("PlayerBar");
  if (pb < 0) return;
  sc.bindings().fit_text = false;
  bind_anthem_player_bar(sc, pb, ctx);
  sc.draw(out_ui, SceneScreen::frame(fw, fh), pb);
}

void draw_pause_tab_strip(ui::List& l, const SceneFrame& f, int active_tab, bool show_notif) {
  const float s = f.s;
  const float y0 = f.y(114.0f), y1 = f.y(156.0f);
  static constexpr std::array<const char*, 4> kTabs = {"HOME", "SOCIAL", "CARS", "PROGRESS"};
  static constexpr std::array<float, 4> kWidths = {84.0f, 92.0f, 82.0f, 118.0f};

  // [LB] badge
  const float lb_x0 = f.x(178.0f), lb_x1 = f.x(246.0f);
  l.rect(lb_x0, y0, lb_x1, y1, ui::rgba(14, 18, 24, 218));
  l.frame(lb_x0 + 18.0f * s, y0 + 11.0f * s, lb_x0 + 48.0f * s, y1 - 11.0f * s, ui::rgba(235, 238, 244, 235), 1.4f * s,
          3.0f * s);
  l.text(lb_x0 + 33.0f * s, y0 + 15.0f * s, "LB",
         ui::TextStyle{.size = 11.5f * s, .color = kWhite, .align = ui::Align::kCenter, .font = ui::Font::kE});

  float cx = lb_x1 + 1.5f * s;
  for (int i = 0; i < 4; ++i) {
    const float tw = kWidths[size_t(i)] * s;
    const bool sel = (i == active_tab);
    l.rect(cx, y0, cx + tw, y1, sel ? kYellow : ui::rgba(14, 18, 24, 218));
    l.text(cx + 0.5f * tw, y0 + 10.0f * s, kTabs[size_t(i)],
           ui::TextStyle{.size = 21.0f * s,
                         .color = sel ? kInk : ui::rgba(246, 248, 252, 248),
                         .align = ui::Align::kCenter,
                         .font = ui::Font::kE});
    l.add_hit(cx, y0, cx + tw, y1, ui::kHitTab, i);
    if (i == 3 && show_notif) {
      const float nx = cx + tw - 12.0f * s, ny = y0 - 2.0f * s;
      l.circle(nx, ny, 10.5f * s, kOrange);
      l.text(nx, ny - 7.5f * s, "!",
             ui::TextStyle{.size = 14.5f * s, .color = kWhite, .align = ui::Align::kCenter, .font = ui::Font::kE});
    }
    cx += tw + 1.5f * s;
  }

  // [RB] badge
  const float rb_x1 = cx + 68.0f * s;
  l.rect(cx, y0, rb_x1, y1, ui::rgba(14, 18, 24, 218));
  l.frame(cx + 20.0f * s, y0 + 11.0f * s, cx + 50.0f * s, y1 - 11.0f * s, ui::rgba(235, 238, 244, 235), 1.4f * s,
          3.0f * s);
  l.text(cx + 35.0f * s, y0 + 15.0f * s, "RB",
         ui::TextStyle{.size = 11.5f * s, .color = kWhite, .align = ui::Align::kCenter, .font = ui::Font::kE});
}

void draw_pause_tile_frame(ui::List& l, float x0, float y0, float x1, float y1, bool sel, uint32_t bg,
                           std::string_view tex, int hit_idx, float s, bool dark_scrim_top = false,
                           bool pad_icon = false) {
  const float lift = sel ? 4.0f * s : 0.0f;
  const float rx0 = x0 - lift, ry0 = y0 - lift, rx1 = x1 + lift, ry1 = y1 + lift;
  if (sel) l.shadow(rx0, ry0, rx1, ry1, ui::rgba(0, 0, 0, 155), 0.0f, 14.0f * s);
  l.rect(rx0, ry0, rx1, ry1, bg);
  if (!tex.empty()) {
    if (pad_icon) {
      const float iw = (rx1 - rx0) * 0.62f, ih = (ry1 - ry0) * 0.62f;
      (void)draw_disc_img(l, tex, rx1 - iw - 6.0f * s, ry1 - ih - 4.0f * s, rx1 - 2.0f * s, ry1 - 2.0f * s,
                          ui::rgba(255, 255, 255, 215));
    } else {
      (void)draw_disc_img(l, tex, rx0, ry0, rx1, ry1);
    }
  }
  if (dark_scrim_top) {
    l.rect(rx0, ry0, rx1, ry0 + 66.0f * s, ui::rgba(8, 12, 18, 125), 0.0f, ui::rgba(8, 12, 18, 0));
  }
  if (sel) l.rect(rx0, ry1 - 6.0f * s, rx1, ry1, kOrange);
  l.add_hit(rx0, ry0, rx1, ry1, ui::kHitRow, hit_idx);
}

void draw_pause_home_tab(ui::List& l, const Fh2RetailMenuContext& ctx, const SceneFrame& f, int sel) {
  const float s = f.s;
  const ui::TextStyle wt{.size = 26.0f * s, .color = kWhite, .font = ui::Font::kE};
  const ui::TextStyle dt{.size = 24.0f * s, .color = kInk, .font = ui::Font::kE};

  // 0: WORLD MAP (TL)
  draw_pause_tile_frame(l, f.x(160), f.y(168), f.x(542), f.y(354), sel == 0, ui::rgba(42, 48, 44, 245),
                        "T:UI4/Anthem/Pause_Home_Map", 0, s, true);
  draw_shadow_txt(l, f.x(180), f.y(186), "WORLD MAP", wt, s);

  // 1: OVERALL COMPLETION (TM yellow ring)
  draw_pause_tile_frame(l, f.x(548), f.y(168), f.x(730), f.y(354), sel == 1, kYellow, "", 1, s);
  l.text(f.x(639), f.y(190), "OVERALL COMPLETION",
         ui::TextStyle{.size = 13.5f * s, .color = kInk, .align = ui::Align::kCenter, .font = ui::Font::kE});
  const int pct = std::clamp(ctx.completion_pct > 0 ? ctx.completion_pct : 26, 0, 100);
  const float rcx = f.x(639), rcy = f.y(276), rrad = 44.0f * s, rth = 13.5f * s;
  l.arc(rcx, rcy, rrad, rth, 0.0f, 6.28318f, ui::rgba(222, 184, 28, 255));
  const float a0 = -1.57079f;
  l.arc(rcx, rcy, rrad, rth, a0, a0 + 6.28318f * (float(pct) / 100.0f), ui::rgba(18, 24, 34, 255));
  l.text(rcx, rcy - 14.0f * s, std::to_string(pct) + "%",
         ui::TextStyle{.size = 25.0f * s, .color = kInk, .align = ui::Align::kCenter, .font = ui::Font::kE});

  // 2: BUY CARS (TR)
  draw_pause_tile_frame(l, f.x(736), f.y(168), f.x(1104), f.y(354), sel == 2, ui::rgba(36, 40, 46, 245),
                        "T:UI4/Anthem/Pause_BuyCars1_372x183", 2, s, true);
  draw_shadow_txt(l, f.x(754), f.y(186), "BUY CARS", wt, s);

  // 3: ONLINE ROAD TRIP / PC SETTINGS (BL)
  draw_pause_tile_frame(l, f.x(160), f.y(360), f.x(542), f.y(546), sel == 3, ui::rgba(232, 236, 240, 245),
                        "T:UI4/Anthem/Pause_Home_Online", 3, s, false);
  l.text(f.x(180), f.y(378), "PC SETTINGS", dt);

  // 4: BARN FINDS FOUND (BM yellow)
  draw_pause_tile_frame(l, f.x(548), f.y(360), f.x(730), f.y(546), sel == 4, kYellow, "", 4, s);
  l.text(f.x(639), f.y(380), "BARN FINDS FOUND",
         ui::TextStyle{.size = 13.5f * s, .color = kInk, .align = ui::Align::kCenter, .font = ui::Font::kE});
  (void)draw_disc_img(l, "T:UI4/Anthem/Infographics/Barn_Find_Icon", f.x(596), f.y(408), f.x(682), f.y(494),
                      ui::rgba(220, 178, 22, 255));
  const std::string bf_s =
      std::to_string(std::max(0, ctx.barns_found)) + " / " + std::to_string(std::max(1, ctx.barns_total));
  l.text(f.x(639), f.y(504), bf_s,
         ui::TextStyle{.size = 22.0f * s, .color = kInk, .align = ui::Align::kCenter, .font = ui::Font::kE});

  // 5: PHOTO MODE (BR-L white)
  draw_pause_tile_frame(l, f.x(736), f.y(360), f.x(918), f.y(546), sel == 5, kCardWhite,
                        "T:UI4/Anthem/PauseMenu/Backgrounds/Photomode", 5, s, false, true);
  l.text(f.x(754), f.y(378), "PHOTO MODE", dt);

  // 6: SETTINGS (BR-R white)
  draw_pause_tile_frame(l, f.x(924), f.y(360), f.x(1104), f.y(546), sel == 6, kCardWhite,
                        "T:UI4/Anthem/PauseMenu/Backgrounds/MyProfile", 6, s, false, true);
  l.text(f.x(942), f.y(378), "SETTINGS", dt);
}

void draw_pause_social_tab(ui::List& l, const Fh2RetailMenuContext& ctx, const SceneFrame& f, int sel) {
  const float s = f.s;
  const ui::TextStyle wt{.size = 26.0f * s, .color = kWhite, .font = ui::Font::kE};
  const ui::TextStyle dt{.size = 24.0f * s, .color = kInk, .font = ui::Font::kE};

  draw_pause_tile_frame(l, f.x(160), f.y(168), f.x(542), f.y(354), sel == 0, ui::rgba(36, 40, 48, 245),
                        "T:UI4/Anthem/Pause_Social_Multiplayer", 0, s, true);
  draw_shadow_txt(l, f.x(180), f.y(186), "FRIENDS", wt, s);

  draw_pause_tile_frame(l, f.x(160), f.y(360), f.x(542), f.y(546), sel == 1, ui::rgba(36, 40, 48, 245),
                        "T:UI4/Anthem/Pause_Social_Rivals", 1, s, true);
  draw_shadow_txt(l, f.x(180), f.y(378), "RIVALS", wt, s);

  draw_pause_tile_frame(l, f.x(548), f.y(168), f.x(914), f.y(546), sel == 2, kCardWhite, "", 2, s);
  l.text(f.x(566), f.y(186), "MESSAGE CENTER", dt);
  l.text(
      f.x(731), f.y(352), "You Have No Messages.",
      ui::TextStyle{
          .size = 21.0f * s, .color = ui::rgba(120, 124, 130, 255), .align = ui::Align::kCenter, .font = ui::Font::kB});

  draw_pause_tile_frame(l, f.x(920), f.y(168), f.x(1104), f.y(354), sel == 3, kCardWhite,
                        "T:UI4/Anthem/Pause_Social_JoinClub", 3, s, false, true);
  l.text(f.x(938), f.y(186), "JOIN A CLUB", dt);

  draw_pause_tile_frame(l, f.x(920), f.y(360), f.x(1104), f.y(546), sel == 4, kYellow, "", 4, s);
  l.text(f.x(1012), f.y(380), "SPEED TRAPS DISCOVERED",
         ui::TextStyle{.size = 12.5f * s, .color = kInk, .align = ui::Align::kCenter, .font = ui::Font::kE});
  (void)draw_disc_img(l, "T:UI4/Anthem/Infographics/Speed_Traps_Discovered", f.x(968), f.y(410), f.x(1056), f.y(494));
  const std::string st_s =
      std::to_string(std::max(0, ctx.speed_traps_cleared)) + " / " + std::to_string(std::max(1, ctx.speed_traps_total));
  l.text(f.x(1012), f.y(504), st_s,
         ui::TextStyle{.size = 22.0f * s, .color = kInk, .align = ui::Align::kCenter, .font = ui::Font::kE});
}

void draw_pause_cars_tab(ui::List& l, const Fh2RetailMenuContext& ctx, const MultiGameShell* shell, const SceneFrame& f,
                         int sel) {
  const float s = f.s;
  const ui::TextStyle wt{.size = 26.0f * s, .color = kWhite, .font = ui::Font::kE};
  const ui::TextStyle dt{.size = 24.0f * s, .color = kInk, .font = ui::Font::kE};

  // 0: BUY CARS (tall hero left)
  draw_pause_tile_frame(l, f.x(160), f.y(168), f.x(542), f.y(546), sel == 0, ui::rgba(220, 224, 228, 255),
                        "T:UI4/Anthem/Pause_BuyCars1_372x372", 0, s, false);
  l.text(f.x(186), f.y(190), "BUY CARS", ui::TextStyle{.size = 34.0f * s, .color = kInk, .font = ui::Font::kE});

  // 1: MY CARS (center-top white)
  draw_pause_tile_frame(l, f.x(548), f.y(168), f.x(914), f.y(354), sel == 1, kCardWhite,
                        "T:UI4/Anthem/Pause_Autoshow_MyCars", 1, s, false, true);
  l.text(f.x(568), f.y(188), "MY CARS", dt);

  // 2: PHOTO ALBUM (center-bottom)
  draw_pause_tile_frame(l, f.x(548), f.y(360), f.x(914), f.y(546), sel == 2, ui::rgba(36, 42, 48, 245),
                        "T:UI4/Anthem/Pause_Progress_PhotoCollection", 2, s, true);
  draw_shadow_txt(l, f.x(568), f.y(378), "PHOTO ALBUM", wt, s);

  // 3: PERKS UNLOCKED (TR yellow 5x5 mini grid)
  draw_pause_tile_frame(l, f.x(920), f.y(168), f.x(1104), f.y(354), sel == 3, kYellow, "", 3, s);
  l.text(f.x(1012), f.y(188), "PERKS UNLOCKED",
         ui::TextStyle{.size = 13.5f * s, .color = kInk, .align = ui::Align::kCenter, .font = ui::Font::kE});
  const uint32_t pmask = shell ? shell->context().fh2_perks_mask : g_live_perks_mask;
  int pcnt = 0;
  for (int i = 0; i < 25; ++i) {
    if (pmask & (1u << uint32_t(i))) ++pcnt;
  }
  const float gx0 = f.x(968), gy0 = f.y(214), gsz = 14.0f * s, ggap = 3.5f * s;
  for (int idx = 0; idx < 25; ++idx) {
    const int r = idx / 5, c = idx % 5;
    const bool lit = (idx >= 20 && (idx - 20) < std::min(5, pcnt)) || (idx < 20 && (24 - idx) < pcnt);
    const float bx = gx0 + float(c) * (gsz + ggap), by = gy0 + float(r) * (gsz + ggap);
    l.rect(bx, by, bx + gsz, by + gsz, lit ? ui::rgba(16, 22, 32, 255) : ui::rgba(222, 184, 24, 255));
  }
  l.text(f.x(1012), f.y(318), std::to_string(pcnt) + " / 25",
         ui::TextStyle{.size = 21.0f * s, .color = kInk, .align = ui::Align::kCenter, .font = ui::Font::kE});

  // 4: SPEED ZONES DISCOVERED (BR yellow)
  draw_pause_tile_frame(l, f.x(920), f.y(360), f.x(1104), f.y(546), sel == 4, kYellow, "", 4, s);
  l.text(f.x(1012), f.y(378), "SPEED ZONES DISCOVERED",
         ui::TextStyle{.size = 12.0f * s, .color = kInk, .align = ui::Align::kCenter, .font = ui::Font::kE});
  (void)draw_disc_img(l, "T:UI4/Anthem/Infographics/Speed_Zone", f.x(952), f.y(406), f.x(1072), f.y(498));
  l.text(f.x(1012), f.y(506), "4 / 12",
         ui::TextStyle{.size = 21.0f * s, .color = kInk, .align = ui::Align::kCenter, .font = ui::Font::kE});
  (void)ctx;
}

void draw_pause_progress_tab(ui::List& l, const Fh2RetailMenuContext& ctx, const SceneFrame& f, int sel) {
  const float s = f.s;
  const ui::TextStyle wt{.size = 26.0f * s, .color = kWhite, .font = ui::Font::kE};
  const ui::TextStyle dt{.size = 24.0f * s, .color = kInk, .font = ui::Font::kE};

  // 0: ROAD TRIP PROGRESS (TL)
  draw_pause_tile_frame(l, f.x(160), f.y(168), f.x(542), f.y(354), sel == 0, kCardWhite,
                        "T:UI4/Anthem/Pause_Progress_RoadtripProgress", 0, s, false, false);
  l.text(f.x(180), f.y(188), "ROAD TRIP PROGRESS", dt);

  // 1: SHOWCASE EVENTS (BL)
  draw_pause_tile_frame(l, f.x(160), f.y(360), f.x(542), f.y(546), sel == 1, ui::rgba(36, 46, 62, 245),
                        "T:UI4/Anthem/Pause_Progress_ShowcaseEvents", 1, s, true);
  draw_shadow_txt(l, f.x(180), f.y(378), "SHOWCASE EVENTS", wt, s);

  // 2: PERKS (tall center)
  draw_pause_tile_frame(l, f.x(548), f.y(168), f.x(730), f.y(546), sel == 2, kCardWhite,
                        "T:UI4/Anthem/Pause_Progress_Perks", 2, s, false, true);
  l.text(f.x(568), f.y(188), "PERKS", dt);
  if (ctx.skill_points_avail > 0) {
    l.rect(f.x(566), f.y(496), f.x(618), f.y(524), kOrange, 3.0f * s);
    l.text(f.x(592), f.y(501), "NEW",
           ui::TextStyle{.size = 16.0f * s, .color = kWhite, .align = ui::Align::kCenter, .font = ui::Font::kE});
  }

  // 3: ACHIEVEMENTS (TR)
  draw_pause_tile_frame(l, f.x(736), f.y(168), f.x(1104), f.y(354), sel == 3, kCardWhite,
                        "T:UI4/Anthem/Pause_Progress_Achievements", 3, s, false, true);
  l.text(f.x(756), f.y(188), "ACHIEVEMENTS", dt);

  // 4: STATS (BR)
  draw_pause_tile_frame(l, f.x(736), f.y(360), f.x(1104), f.y(546), sel == 4, kCardWhite,
                        "T:UI4/Anthem/Pause_Progress_Stats", 4, s, false, true);
  l.text(f.x(756), f.y(378), "STATS", dt);
}

void draw_buy_car_showcase(ui::List& l, const ShellCarEntry& car, bool buy_mode, const SceneFrame& f) {
  const float s = f.s;
  const float px0 = f.x(52), py0 = f.y(164), px1 = f.x(1234), py1 = f.y(512);
  l.rect(px0, py0, px1, py1, ui::rgba(14, 18, 24, 212));

  // Left spec column (Logo + Race Division + optional Price)
  const float lx1 = f.x(304);
  l.rect(px0, py0, lx1, py1, ui::rgba(36, 42, 50, 198));
  bool drew_logo = false;
  if (car.has_make_logo) {
    l.image(f.x(86), f.y(204), f.x(266), f.y(324), car.make_logo_uv, kWhite);
    drew_logo = true;
  } else {
    std::string make_tok = car.make_name;
    for (char& c : make_tok) {
      if (c == ' ' || c == '-') c = '_';
    }
    drew_logo = draw_disc_img(l, "T:UI4/Logos/Manufacturer_Logos_LG/L_MAN_" + make_tok + "_Logo", f.x(86), f.y(204),
                              f.x(266), f.y(324));
  }
  if (!drew_logo) {
    l.text(f.x(178), f.y(252), upper_utf8(car.make_name),
           ui::TextStyle{.size = 24.0f * s, .color = kWhite, .align = ui::Align::kCenter, .font = ui::Font::kE});
  }
  l.rect(px0 + 16.0f * s, f.y(358), lx1 - 16.0f * s, f.y(360), ui::rgba(255, 255, 255, 42));
  l.text(f.x(70), f.y(372), "RACE DIVISION",
         ui::TextStyle{.size = 15.0f * s, .color = ui::rgba(170, 178, 190, 240), .font = ui::Font::kE});
  const std::string disp_lo = shift::core::lower_ascii(car.display_name);
  const std::string div_str =
      (car.year > 0 && car.year <= 1974 && car.current_pi < 620)
          ? "Classic Performance"
          : ((car.current_pi >= 801) ? "Supercars"
                                     : ((disp_lo.find("bowler") != std::string::npos)
                                            ? "Performance Cars"
                                            : ((car.current_pi < 400) ? "Cult Classics" : "Sports Cars")));
  ui::TextStyle div_st{.size = 19.0f * s, .color = kWhite, .font = ui::Font::kB};
  div_st.keep_case = true;
  l.text(f.x(70), f.y(396), div_str, div_st);
  if (buy_mode) {
    l.rect(px0 + 16.0f * s, f.y(434), lx1 - 16.0f * s, f.y(436), ui::rgba(255, 255, 255, 42));
    l.text(f.x(70), f.y(446), "PRICE",
           ui::TextStyle{.size = 15.0f * s, .color = ui::rgba(170, 178, 190, 240), .font = ui::Font::kE});
    const std::string price_s = format_credits(int64_t(car.price_cr));
    l.text(f.x(70), f.y(470), price_s, ui::TextStyle{.size = 25.0f * s, .color = kWhite, .font = ui::Font::kE});
    const float cr_x =
        f.x(70) + ui::List::measure(price_s, ui::TextStyle{.size = 25.0f * s, .font = ui::Font::kE}) + 16.0f * s;
    l.circle(cr_x, f.y(482), 11.0f * s, kWhite);
    l.text(cr_x, f.y(475), "CR",
           ui::TextStyle{.size = 11.0f * s, .color = kInk, .align = ui::Align::kCenter, .font = ui::Font::kE});
  }

  // Center showcase: Make / Model / Year + large car thumbnail
  ui::TextStyle mk_st{.size = 30.0f * s, .color = kWhite, .font = ui::Font::kE};
  mk_st.keep_case = true;
  l.text(f.x(318), f.y(178), car.make_name, mk_st);
  std::string model_s = car.display_name;
  if (model_s.size() > 5 && std::isdigit(static_cast<unsigned char>(model_s[0]))) model_s = model_s.substr(5);
  if (!car.make_name.empty() && model_s.rfind(car.make_name, 0) == 0) {
    model_s = model_s.substr(car.make_name.size());
    while (!model_s.empty() && model_s.front() == ' ') model_s.erase(model_s.begin());
  }
  ui::TextStyle md_st{.size = 25.0f * s, .color = ui::rgba(232, 236, 242, 245), .font = ui::Font::kB};
  md_st.keep_case = true;
  l.text(f.x(318), f.y(212), model_s, md_st);
  l.text(f.x(318), f.y(246), std::to_string(car.year > 1900 ? car.year : 1968),
         ui::TextStyle{.size = 20.0f * s, .color = ui::rgba(224, 228, 236, 240), .font = ui::Font::kE});
  if (car.has_thumb) l.image(f.x(404), f.y(228), f.x(878), f.y(500), car.thumb_uv, kWhite);

  // Right spec column using shared FH1/FH2 car_stat_widgets
  const float rx0 = f.x(982);
  l.rect(rx0, py0, px1, py1, ui::rgba(36, 42, 50, 198));
  const std::string cls =
      car.class_letter.empty() ? MultiGameShell::class_letter_for_pi("fh2", car.current_pi) : car.class_letter;
  ui_widgets::draw_car_class_badge(l, f.x(1010), f.y(182), 72.0f * s, cls, car.current_pi, true);
  const bool is_awd = (disp_lo.find("quattro") != std::string::npos || disp_lo.find("bowler") != std::string::npos ||
                       disp_lo.find("awd") != std::string::npos);
  l.text(f.x(1170), f.y(186), is_awd ? "AWD" : "RWD",
         ui::TextStyle{.size = 18.0f * s, .color = kWhite, .align = ui::Align::kCenter, .font = ui::Font::kE});
  (void)draw_disc_img(l, is_awd ? "T:UI4/Common/Drivetrain_AWD_Mid" : "T:UI4/Common/Drivetrain_RWD_Rear", f.x(1130),
                      f.y(210), f.x(1210), f.y(254));
  l.rect(rx0 + 16.0f * s, f.y(274), px1 - 16.0f * s, f.y(276), ui::rgba(255, 255, 255, 42));
  ui_widgets::draw_car_stat_block_5(l, rx0 + 22.0f * s, f.y(290), px1 - rx0 - 44.0f * s, 42.0f * s, car.stats_0_10,
                                    car.stats_0_10, false, s);
}

}  // namespace

bool draw_fh2_retail_pause_4tab(const Fh2RetailMenuContext& ctx, const MultiGameShell* shell, float fw, float fh,
                                ui::List& out_ui) {
  const SceneFrame f = SceneScreen::frame(fw, fh);
  out_ui.rect(0.0f, 0.0f, fw, fh, ui::rgba(8, 12, 18, 132));
  draw_anthem_top_bar(ctx, fw, fh, out_ui);

  const int tab = std::clamp(ctx.pause_tab, 0, 3);
  const int sel = std::max(0, ctx.pause_tile);
  const bool show_notif = (ctx.skill_points_avail > 0 || ctx.pending_wheelspins > 0);
  draw_pause_tab_strip(out_ui, f, tab, show_notif);

  if (tab == 0)
    draw_pause_home_tab(out_ui, ctx, f, std::clamp(sel, 0, 6));
  else if (tab == 1)
    draw_pause_social_tab(out_ui, ctx, f, std::clamp(sel, 0, 4));
  else if (tab == 2)
    draw_pause_cars_tab(out_ui, ctx, shell, f, std::clamp(sel, 0, 4));
  else
    draw_pause_progress_tab(out_ui, ctx, f, std::clamp(sel, 0, 4));

  draw_fh2_help_bar(out_ui, fw, fh, {{"A", "Select"}, {"B", "Resume"}});
  return true;
}

bool draw_fh2_retail_buy_car_scene(const MultiGameShell& shell, const Fh2RetailMenuContext& ctx, float fw, float fh,
                                   ui::List& out_ui) {
  const SceneFrame f = SceneScreen::frame(fw, fh);
  const float s = f.s;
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
  const ShellCarEntry* cur = shell.catalog_car(vis[cursor]);
  if (!cur) return false;

  out_ui.rect(0.0f, 0.0f, fw, fh, ui::rgba(6, 10, 16, 148));
  draw_anthem_top_bar(ctx, fw, fh, out_ui);

  // Yellow title block: BUY CAR / MY CARS
  const std::string title = buy_mode ? "BUY CAR" : "MY CARS";
  out_ui.rect(f.x(52), f.y(86), f.x(204), f.y(150), kYellow);
  out_ui.text(f.x(70), f.y(104), title, ui::TextStyle{.size = 33.0f * s, .color = kInk, .font = ui::Font::kE});

  draw_buy_car_showcase(out_ui, *cur, buy_mode, f);

  // Bottom 5-card carousel (+ leading dimmed gray slot when at index 0)
  const float cy0 = f.y(520), cy1 = f.y(644), cw = 212.0f * s, gap = 4.0f * s;
  const float start_x = f.x(52);
  const int base_idx = int(cursor) - 1;
  for (int slot = 0; slot < 5; ++slot) {
    const int list_i = base_idx + slot;
    const float sx0 = start_x + float(slot) * (cw + gap);
    const float sx1 = sx0 + cw;
    const bool is_sel = (slot == 1);
    const float ry0 = is_sel ? (cy0 - 6.0f * s) : cy0;
    const float ry1 = is_sel ? (cy1 + 4.0f * s) : cy1;
    if (list_i < 0 || size_t(list_i) >= vis.size()) {
      out_ui.rect(sx0, cy0, sx1, cy1, ui::rgba(128, 130, 126, 205));
      continue;
    }
    const ShellCarEntry* c = shell.catalog_car(vis[size_t(list_i)]);
    if (is_sel) out_ui.shadow(sx0, ry0, sx1, ry1, ui::rgba(0, 0, 0, 145), 0.0f, 12.0f * s);
    out_ui.rect(sx0, ry0, sx1, ry1, kCardWhite);
    if (c && c->has_thumb) {
      out_ui.image(sx0 + 18.0f * s, ry0 + 16.0f * s, sx1 - 18.0f * s, ry1 - 16.0f * s, c->thumb_uv, kWhite);
    } else if (c) {
      out_ui.text(sx0 + 0.5f * cw, ry0 + 48.0f * s, c->make_name,
                  ui::TextStyle{.size = 15.0f * s, .color = kInk, .align = ui::Align::kCenter, .font = ui::Font::kE});
    }
    if (is_sel) out_ui.rect(sx0, ry1 - 6.0f * s, sx1, ry1, kOrange);
    out_ui.add_hit(sx0, ry0, sx1, ry1, ui::kHitRow, list_i);
  }

  draw_fh2_help_bar(
      out_ui, fw, fh,
      {{"A", "Select"}, {"B", "Back"}, {"X", "Sort"}, {"Y", buy_mode ? "Show Affordable Cars" : "Filter Make"}});
  return true;
}

void draw_fh2_retail_my_cars_scene(const MultiGameShell& shell, const Fh2RetailMenuContext& ctx,
                                   const Fh2GarageFlowState& gf, float fw, float fh, ui::List& out_ui) {
  const SceneFrame f = SceneScreen::frame(fw, fh);
  const float s = f.s;
  const std::vector<size_t> owned = collect_fh2_owned_garage_order(shell);
  if (owned.empty()) return;
  const size_t cursor = std::min(gf.my_cars_cursor, owned.size() - 1u);
  const ShellCarEntry* cur = shell.catalog_car(owned[cursor]);
  if (!cur) return;

  out_ui.rect(0.0f, 0.0f, fw, fh, ui::rgba(6, 10, 16, 142));
  draw_anthem_top_bar(ctx, fw, fh, out_ui);
  out_ui.rect(f.x(52), f.y(86), f.x(214), f.y(150), kYellow);
  out_ui.text(f.x(70), f.y(104), "MY CARS", ui::TextStyle{.size = 33.0f * s, .color = kInk, .font = ui::Font::kE});

  draw_buy_car_showcase(out_ui, *cur, false, f);

  const float cy0 = f.y(520), cy1 = f.y(644), cw = 194.0f * s, gap = 4.0f * s;
  const int base_i = int(cursor) - 1;
  const std::string act_media = shift::core::lower_ascii(shell.active_car_media());
  for (int slot = 0; slot < 6; ++slot) {
    const int li = base_i + slot;
    const float sx0 = f.x(52) + float(slot) * (cw + gap), sx1 = sx0 + cw;
    const bool is_sel = (slot == 1);
    const float ry0 = is_sel ? (cy0 - 6.0f * s) : cy0, ry1 = is_sel ? (cy1 + 4.0f * s) : cy1;
    if (li < 0 || size_t(li) >= owned.size()) {
      out_ui.rect(sx0, cy0, sx1, cy1, ui::rgba(80, 84, 88, 175));
      continue;
    }
    const ShellCarEntry* c = shell.catalog_car(owned[size_t(li)]);
    if (is_sel) out_ui.shadow(sx0, ry0, sx1, ry1, ui::rgba(0, 0, 0, 145), 0.0f, 12.0f * s);
    out_ui.rect(sx0, ry0, sx1, ry1, kCardWhite);
    if (c && c->has_thumb) {
      out_ui.image(sx0 + 14.0f * s, ry0 + 16.0f * s, sx1 - 14.0f * s, ry1 - 16.0f * s, c->thumb_uv, kWhite);
    } else if (c) {
      out_ui.text(sx0 + 0.5f * cw, ry0 + 48.0f * s, c->make_name,
                  ui::TextStyle{.size = 14.0f * s, .color = kInk, .align = ui::Align::kCenter, .font = ui::Font::kE});
    }
    if (c && shift::core::lower_ascii(c->media_name) == act_media) {
      (void)draw_disc_img(out_ui, "T:UI4/Anthem/MenuIcon_ChangeCar", sx0 + 8.0f * s, ry1 - 28.0f * s, sx0 + 28.0f * s,
                          ry1 - 8.0f * s, ui::rgba(130, 134, 142, 235));
    }
    if (is_sel) out_ui.rect(sx0, ry1 - 6.0f * s, sx1, ry1, kOrange);
  }
  if (gf.my_cars_action_open) {
    out_ui.rect(0.0f, 0.0f, fw, fh, ui::rgba(4, 8, 14, 172));
    out_ui.text(f.x(456), f.y(208), "SELECT AN ACTION",
                ui::TextStyle{.size = 28.0f * s, .color = kWhite, .font = ui::Font::kE});
    static constexpr std::array<const char*, 4> kActs = {"GET IN CAR", "VIEW CAR", "SELL CAR", "VIEW HISTORY"};
    const int ac = std::clamp(gf.my_cars_action_cursor, 0, 3);
    for (int i = 0; i < 4; ++i) {
      const float ay0 = f.y(254.0f + float(i) * 38.0f), ay1 = ay0 + 35.0f * s;
      const bool fsel = (i == ac);
      const float pad = fsel ? 6.0f * s : 0.0f;
      out_ui.rect(f.x(456) - pad, ay0, f.x(824) + pad, ay1, fsel ? kOrange : kCardWhite);
      out_ui.text(f.x(470), ay0 + 8.0f * s, kActs[size_t(i)],
                  ui::TextStyle{.size = 18.0f * s, .color = fsel ? kWhite : kInk, .font = ui::Font::kE});
    }
    draw_fh2_help_bar(out_ui, fw, fh, {{"A", "Select"}, {"B", "Cancel"}});
    return;
  }
  draw_fh2_help_bar(out_ui, fw, fh,
                    {{"A", "Select"}, {"B", "Back"}, {"DPAD", "Toggle"}, {"X", "Sort"}, {"RT", "Filter"}});
}

void draw_fh2_garage_top_bar(const Fh2RetailMenuContext& ctx, float fw, float fh, ui::List& out_ui) {
  draw_anthem_top_bar(ctx, fw, fh, out_ui);
}

void draw_fh2_yellow_breadcrumb(ui::List& l, float fw, float fh, float x0_c, float y0_c, float min_w_c,
                                const std::string& dim_prefix, const std::string& bold_title) {
  const SceneFrame f = SceneScreen::frame(fw, fh);
  const float s = f.s;
  const ui::TextStyle st_dim{.size = 30.0f * s, .color = ui::rgba(134, 132, 46, 255), .font = ui::Font::kE};
  const ui::TextStyle st_dk{.size = 30.0f * s, .color = kInk, .font = ui::Font::kE};
  const float pw = dim_prefix.empty() ? 0.0f : ui::List::measure(dim_prefix, st_dim);
  const float tw = ui::List::measure(bold_title, st_dk);
  const float bx0 = f.x(x0_c), by0 = f.y(y0_c), by1 = f.y(y0_c + 58.0f);
  const float bw = std::max(min_w_c * s, pw + tw + 40.0f * s);
  l.rect(bx0, by0, bx0 + bw, by1, kYellow);
  if (!dim_prefix.empty()) l.text(bx0 + 18.0f * s, by0 + 14.0f * s, dim_prefix, st_dim);
  l.text(bx0 + 18.0f * s + pw, by0 + 14.0f * s, bold_title, st_dk);
}

void draw_fh2_saving_spinner_toast(double anim_time_s, float alpha, float fw, float fh, ui::List& out_ui) {
  const float a = std::clamp(alpha, 0.0f, 1.0f);
  if (a <= 0.01f) return;
  const SceneFrame f = SceneScreen::frame(fw, fh);
  const float s = f.s;
  const float cx = f.x(84.0f), cy = f.y(644.0f), rad = 11.0f * s;
  const float a0 = float(anim_time_s * 5.6);
  const uint8_t al = uint8_t(a * 245.0f);
  out_ui.arc(cx, cy, rad, 3.0f * s, 0.0f, 6.28318f, ui::rgba(255, 255, 255, uint8_t(a * 55.0f)));
  out_ui.arc(cx, cy, rad, 3.2f * s, a0, a0 + 2.3f, ui::rgba(248, 250, 255, al));
  out_ui.text(f.x(106.0f), f.y(635.0f), "SAVING",
              ui::TextStyle{.size = 16.0f * s, .color = ui::rgba(246, 248, 252, al), .font = ui::Font::kE});
}

void set_fh2_live_perks_mask(uint32_t mask) {
  g_live_perks_mask = mask;
}

}  // namespace fh2ui

bool Fh2SessionDirector::on_toggle_pause_from_hud(GameSession& s) {
  if (race_ui_flow_.phase != Fh2RaceFlowPhase::kNone && race_ui_flow_.phase != Fh2RaceFlowPhase::kRacing) {
    return true;
  }
  if (boot_flow_.enabled() &&
      (boot_flow_.is_blocking_driving() ||
       (boot_flow_.controller().stage() == shift::games::fh2::Fh2FlowStage::kHuracanArrivalDrive &&
        boot_flow_.controller().snapshot().stage_elapsed_s < 2.6))) {
    return true;
  }
  s.sys.game_shell.set_fh2_pause_tab(0);
  s.sys.game_shell.set_main_cursor(0);
  s.sys.ui4_host.set_screen(MultiGameUiScreen::kPause);
  return true;
}

void Fh2SessionDirector::on_toggle_map_opened(GameSession& s) {
  sync_shell_and_map_state(s);
  sync_map_selection_to_hub(s, active_hub_name(s));
  float pu = 0.4210f, pv = 0.3812f;
  if (!s.sys.vehicles.empty()) {
    const drive::Vec3 p0 = s.sys.vehicles[0]->position();
    (void)fh2_map_world_to_uv(p0.x, p0.z, pu, pv);
  }
  freeroam_ui_.map_cursor.reset(pu, pv);
  freeroam_ui_.ft_confirm_open = false;
  s.sys.ui4_host.fh2_map_state().pan_u = 0.0f;
  s.sys.ui4_host.fh2_map_state().pan_v = 0.0f;
}

void Fh2SessionDirector::on_overlay_nav(GameSession& s, int screen_id, int nav_input, bool& out_handled) {
  out_handled = false;
  const auto scr = static_cast<MultiGameUiScreen>(screen_id);
  const auto nav = static_cast<ShellNavInput>(nav_input);
  if (scr == MultiGameUiScreen::kPause && nav != ShellNavInput::kBack) {
    fh2ui::handle_fh2_pause_4tab_nav(s, nav_input);
    out_handled = true;
  } else if (scr == MultiGameUiScreen::kPostRace && nav == ShellNavInput::kConfirm) {
    if (fh2_session_ && champ_next_stage_ready_ && launch_next_championship_stage(s)) {
      s.reset_rewind_all();
    } else if (race_ui_flow_.phase == Fh2RaceFlowPhase::kRacing) {
      race_ui_flow_.phase = Fh2RaceFlowPhase::kNone;
    }
  }
}

bool Fh2SessionDirector::handle_freeroam_ui_sdl_event(GameSession& s, const SDL_Event& ev) {
  auto& fu = freeroam_ui_;
  if (fu.ft_loading_timer_s > 0.0 || fu.ft_rollout_timer_s > 0.0) return true;
  const bool kd = (ev.type == SDL_EVENT_KEY_DOWN && !ev.key.repeat);
  const bool pd = (ev.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN);
  if (!kd && !pd) return false;
  const auto k = ev.key.key;
  const auto b = ev.gbutton.button;
  const bool is_a = (pd && b == SDL_GAMEPAD_BUTTON_SOUTH) || (kd && (k == SDLK_RETURN || k == SDLK_KP_ENTER));
  const bool is_b = (pd && b == SDL_GAMEPAD_BUTTON_EAST) || (kd && (k == SDLK_ESCAPE || k == SDLK_BACKSPACE));
  const bool is_l = (pd && b == SDL_GAMEPAD_BUTTON_DPAD_LEFT) || (kd && (k == SDLK_LEFT || k == SDLK_A));
  const bool is_r = (pd && b == SDL_GAMEPAD_BUTTON_DPAD_RIGHT) || (kd && (k == SDLK_RIGHT || k == SDLK_D));
  const bool is_u = (pd && b == SDL_GAMEPAD_BUTTON_DPAD_UP) || (kd && (k == SDLK_UP || k == SDLK_W));
  const bool is_d = (pd && b == SDL_GAMEPAD_BUTTON_DPAD_DOWN) || (kd && (k == SDLK_DOWN || k == SDLK_S));

  if (fu.ft_confirm_open) {
    if (is_b) {
      fu.ft_confirm_open = false;
    } else if (is_a) {
      fu.ft_confirm_open = false;
      s.sys.ui4_host.set_screen(MultiGameUiScreen::kHud);
      fu.ft_loading_timer_s = 1.45;
      fu.ft_executed = false;
    }
    return true;
  }

  if (s.sys.game_shell.is_open()) {
    const auto scr = s.sys.game_shell.active_screen();
    if (scr == ShellScreen::kPerks) {
      if (fu.perk_confirm_open) {
        if (is_u || is_d)
          fu.perk_confirm_cursor = 1 - fu.perk_confirm_cursor;
        else if (is_b)
          fu.perk_confirm_open = false;
        else if (is_a) {
          const bool do_unlock = (fu.perk_confirm_cursor == 0);
          fu.perk_confirm_open = false;
          if (do_unlock) {
            const ShellStepResult r = s.sys.game_shell.handle_input(ShellNavInput::kConfirm);
            s.handle_shell_result(r);
            fu.perk_flash_timer_s = 0.45;
            fu.saving_toast_timer_s = 1.85;
          }
        }
        return true;
      }
      if (is_u || is_d || is_l || is_r) {
        const int idx = int(std::min<size_t>(24u, s.sys.game_shell.perk_cursor()));
        const int r = std::clamp((idx / 5) + (is_d ? 1 : (is_u ? -1 : 0)), 0, 4);
        const int c = std::clamp((idx % 5) + (is_r ? 1 : (is_l ? -1 : 0)), 0, 4);
        s.sys.game_shell.set_perk_cursor(size_t(r * 5 + c));
        return true;
      }
      if (is_a) {
        const size_t sel = std::min<size_t>(24u, s.sys.game_shell.perk_cursor());
        const auto& sctx = s.sys.game_shell.context();
        const uint32_t mask = sctx.fh2_perks_mask;
        auto is_un = [&](size_t i) { return i < 25u && ((mask & (1u << uint32_t(i))) != 0u); };
        const size_t rr = sel / 5u, cc = sel % 5u;
        const bool adj =
            !is_un(sel) && ((rr > 0u && is_un((rr - 1u) * 5u + cc)) || (rr + 1u < 5u && is_un((rr + 1u) * 5u + cc)) ||
                            (cc > 0u && is_un(rr * 5u + cc - 1u)) || (cc + 1u < 5u && is_un(rr * 5u + cc + 1u)));
        const int cost =
            (sel < s.sys.game_shell.fh2_perks().size()) ? std::max(1, s.sys.game_shell.fh2_perks()[sel].cost_sp) : 1;
        if (adj && sctx.fh2_skill_points >= cost) {
          fu.perk_confirm_open = true;
          fu.perk_confirm_cursor = 0;
          fu.perk_confirm_id = int(sel);
          fu.perk_confirm_cost = cost;
        }
        return true;
      }
      if (is_b) {
        s.sys.game_shell.close();
        s.sys.ui4_host.set_screen(MultiGameUiScreen::kPause);
        return true;
      }
    } else if (scr == ShellScreen::kGarage && is_b) {
      s.sys.game_shell.close();
      s.sys.ui4_host.set_screen(MultiGameUiScreen::kPause);
      return true;
    }
  }
  return false;
}

bool Fh2SessionDirector::step_and_render_freeroam_ui(GameSession& s, float dt_sec, uint32_t fb_w, uint32_t fb_h,
                                                     ui::List& out_ui) {
  auto& fu = freeroam_ui_;
  const double dt = std::max(0.0, double(dt_sec));
  const float fw = float(std::max<uint32_t>(1u, fb_w));
  const float fh = float(std::max<uint32_t>(1u, fb_h));
  if (fu.ft_loading_timer_s > 0.0) {
    fu.ft_loading_timer_s = std::max(0.0, fu.ft_loading_timer_s - dt);
    if (!fu.ft_executed && fu.ft_loading_timer_s <= 0.90) {
      fu.ft_executed = true;
      (void)fast_travel_to_world_pos(s, fu.ft_confirm_wx, fu.ft_confirm_wz, fu.ft_confirm_label, true);
    }
    out_ui.clear();
    Fh2RetailMenuContext lctx = build_retail_menu_ctx(s, s.vfx_time);
    lctx.loading_event = "FAST TRAVEL";
    (void)fh2ui::draw_fh2_loading_scene(lctx, &s.sys.ui4_host, fw, fh, out_ui);
    if (fu.ft_loading_timer_s <= 0.0) fu.ft_rollout_timer_s = 2.4;
    return true;
  }
  if (fu.ft_rollout_timer_s > 0.0) {
    fu.ft_rollout_timer_s = std::max(0.0, fu.ft_rollout_timer_s - dt);
    out_ui.clear();
    return true;
  }
  return false;
}

}  // namespace carview
