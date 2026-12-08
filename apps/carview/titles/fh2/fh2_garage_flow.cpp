#include "titles/fh2/fh2_garage_flow.h"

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
#include "titles/fh2/fh2_freeroam_menus.h"
#include "titles/fh2/fh2_retail_ui_internal.h"

namespace carview {
namespace fh2ui {
namespace {

constexpr uint32_t kYellow = ui::rgba(246, 237, 38, 255);
constexpr uint32_t kOrange = ui::rgba(242, 82, 29, 255);
constexpr uint32_t kInk = ui::rgba(20, 22, 26, 255);
constexpr uint32_t kWhite = ui::rgba(255, 255, 255, 255);
constexpr uint32_t kCardWhite = ui::rgba(250, 251, 253, 255);

// Measured Oracle transition timings (synced to slice5_garage_upgrades_swap.xpad.json).
constexpr double kSwapLoadSec = 6.2;
constexpr double kWorkshopLoadSec = 2.4;
constexpr double kAutoUpgradeSaveSec = 5.8;
constexpr double kLeavingLoadSec = 2.4;

struct PadButtons {
  bool a = false, b = false, x = false, l = false, r = false, u = false, d = false, lb = false, rb = false,
       start = false;
};

bool decode_pad_event(const SDL_Event& ev, PadButtons& out) {
  const bool kd = (ev.type == SDL_EVENT_KEY_DOWN && !ev.key.repeat);
  const bool pd = (ev.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN);
  if (!kd && !pd) return false;
  const auto k = ev.key.key;
  const auto b = ev.gbutton.button;
  out.a = (pd && b == SDL_GAMEPAD_BUTTON_SOUTH) || (kd && (k == SDLK_RETURN || k == SDLK_KP_ENTER));
  out.b = (pd && b == SDL_GAMEPAD_BUTTON_EAST) || (kd && (k == SDLK_ESCAPE || k == SDLK_BACKSPACE));
  out.x = (pd && b == SDL_GAMEPAD_BUTTON_WEST) || (kd && k == SDLK_X);
  out.l = (pd && b == SDL_GAMEPAD_BUTTON_DPAD_LEFT) || (kd && (k == SDLK_LEFT || k == SDLK_A));
  out.r = (pd && b == SDL_GAMEPAD_BUTTON_DPAD_RIGHT) || (kd && (k == SDLK_RIGHT || k == SDLK_D));
  out.u = (pd && b == SDL_GAMEPAD_BUTTON_DPAD_UP) || (kd && (k == SDLK_UP || k == SDLK_W));
  out.d = (pd && b == SDL_GAMEPAD_BUTTON_DPAD_DOWN) || (kd && (k == SDLK_DOWN || k == SDLK_S));
  out.lb = (pd && b == SDL_GAMEPAD_BUTTON_LEFT_SHOULDER) || (kd && k == SDLK_Q);
  out.rb = (pd && b == SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER) || (kd && k == SDLK_E);
  out.start = (pd && b == SDL_GAMEPAD_BUTTON_START);
  return true;
}

bool draw_disc_img(ui::List& l, std::string_view key, float x0, float y0, float x1, float y1, uint32_t tint = kWhite) {
  std::array<float, 4> uv{};
  if (!carview::ui_texture(std::string(key), uv)) return false;
  l.image(x0, y0, x1, y1, uv, tint);
  return true;
}

void draw_shadow_txt(ui::List& l, float x, float y, const std::string& txt, ui::TextStyle st, float s,
                     float off = 2.0f) {
  ui::TextStyle sh = st;
  sh.color = ui::rgba(0, 0, 0, uint8_t(std::min<int>(210, int((st.color >> 24) & 0xFFu))));
  l.text(x + off * s, y + off * s, txt, sh);
  l.text(x, y, txt, st);
}

void draw_tall_tile(ui::List& l, float x0, float y0, float x1, float y1, bool sel, uint32_t bg, std::string_view tex,
                    const std::string& title, bool photo, int hit_idx, float s) {
  const float ry0 = sel ? (y0 - 6.0f * s) : y0;
  const float ry1 = sel ? (y1 + 4.0f * s) : y1;
  if (sel) l.shadow(x0, ry0, x1, ry1, ui::rgba(0, 0, 0, 155), 0.0f, 14.0f * s);
  l.rect(x0, ry0, x1, ry1, bg);
  if (!tex.empty()) {
    if (photo) {
      (void)draw_disc_img(l, tex, x0, ry0, x1, ry1);
      l.fullscreen_band(x0, ry0, x1, ry0 + 96.0f * s, ui::rgba(0, 0, 0, 155), ui::rgba(0, 0, 0, 0));
    } else {
      const float iw = (x1 - x0) * 0.88f;
      (void)draw_disc_img(l, tex, x1 - iw + 10.0f * s, ry1 - iw + 10.0f * s, x1 + 6.0f * s, ry1 + 6.0f * s,
                          ui::rgba(220, 224, 228, 225));
    }
  }
  const size_t nl = title.find('\n');
  const ui::TextStyle st{.size = 24.0f * s, .color = photo ? kWhite : kInk, .font = ui::Font::kE};
  auto put_line = [&](float y, const std::string& line) {
    if (photo)
      draw_shadow_txt(l, x0 + 15.0f * s, y, line, st, s);
    else
      l.text(x0 + 15.0f * s, y, line, st);
  };
  if (nl == std::string::npos) {
    put_line(ry0 + 18.0f * s, title);
  } else {
    put_line(ry0 + 16.0f * s, title.substr(0, nl));
    put_line(ry0 + 42.0f * s, title.substr(nl + 1u));
  }
  if (sel) l.rect(x0, ry1 - 6.0f * s, x1, ry1, kOrange);
  l.add_hit(x0, ry0, x1, ry1, ui::kHitRow, hit_idx);
}

void prefetch_owned_thumbs(GameSession& s, const std::vector<size_t>& owned) {
  const size_t lim = std::min<size_t>(owned.size(), 12u);
  for (size_t i = 0; i < lim; ++i) (void)s.ensure_shell_car_artwork(owned[i]);
}

size_t find_active_owned_cursor(const MultiGameShell& shell, const std::vector<size_t>& owned) {
  const std::string act_lo = shift::core::lower_ascii(shell.active_car_media());
  for (size_t i = 0; i < owned.size(); ++i) {
    if (const ShellCarEntry* c = shell.catalog_car(owned[i]); c && shift::core::lower_ascii(c->media_name) == act_lo) {
      return i;
    }
  }
  return 0u;
}

int default_auto_class_for_pi(int pi) {
  if (pi <= 500) return 0;
  if (pi <= 600) return 1;
  if (pi <= 700) return 2;
  if (pi <= 800) return 3;
  return 4;
}

std::array<float, 3> swatch_grid_rgb(int col, int row) {
  if (col <= 0) {
    const float g = std::clamp(0.04f + float(row) * (0.94f / 9.0f), 0.0f, 1.0f);
    return {g, g, g};
  }
  const float hue = float(col - 1) * (360.0f / 23.0f);
  const float sat = (row <= 5) ? 0.94f : std::clamp(0.94f - float(row - 5) * 0.16f, 0.24f, 0.94f);
  const float val = (row <= 5) ? std::clamp(0.20f + float(row) * 0.16f, 0.20f, 1.0f) : 1.0f;
  const float c = val * sat;
  const float hp = std::fmod(std::max(0.0f, hue), 360.0f) / 60.0f;
  const float x = c * (1.0f - std::fabs(std::fmod(hp, 2.0f) - 1.0f));
  const int sec = std::clamp(int(hp), 0, 5);
  const std::array<std::array<float, 3>, 6> kRgb = {{{c, x, 0}, {x, c, 0}, {0, c, x}, {0, x, c}, {x, 0, c}, {c, 0, x}}};
  const float m = val - c;
  return {std::clamp(kRgb[size_t(sec)][0] + m, 0.0f, 1.0f), std::clamp(kRgb[size_t(sec)][1] + m, 0.0f, 1.0f),
          std::clamp(kRgb[size_t(sec)][2] + m, 0.0f, 1.0f)};
}

void draw_hub_landing(ui::List& l, const Fh2RetailMenuContext& ctx, const Fh2GarageFlowState& gf, float fw, float fh) {
  const SceneFrame f = SceneScreen::frame(fw, fh);
  const float s = f.s;
  l.rect(0.0f, 0.0f, fw, fh, ui::rgba(8, 12, 18, 118));
  draw_fh2_garage_top_bar(ctx, fw, fh, l);
  draw_fh2_yellow_breadcrumb(l, fw, fh, 382.0f, 124.0f, 156.0f, "",
                             upper_utf8(gf.hub_name.empty() ? "SISTERON" : gf.hub_name));

  const int cur = std::clamp(gf.hub_landing_cursor, 0, 2);
  {
    const bool sel = (cur == 0);
    const float x0 = f.x(374), y0 = f.y(184) - (sel ? 4.0f * s : 0.0f), x1 = f.x(724), y1 = f.y(358);
    if (sel) l.shadow(x0, y0, x1, y1, ui::rgba(0, 0, 0, 155), 0.0f, 12.0f * s);
    l.rect(x0, y0, x1, y1, ui::rgba(32, 42, 56, 245));
    (void)draw_disc_img(l, "T:UI4/Anthem/DestinationImages/Images_372x183/Dest_Sisteron_372x183", x0, y0, x1, y1);
    l.fullscreen_band(x0, y0, x1, y0 + 70.0f * s, ui::rgba(0, 0, 0, 130), ui::rgba(0, 0, 0, 0));
    l.fullscreen_band(x0, y1 - 80.0f * s, x1, y1, ui::rgba(0, 0, 0, 0), ui::rgba(0, 0, 0, 175));
    draw_shadow_txt(l, x0 + 14.0f * s, y0 + 16.0f * s, "PROGRESS",
                    ui::TextStyle{.size = 25.0f * s, .color = kWhite, .font = ui::Font::kE}, s);
    draw_shadow_txt(l, x0 + 14.0f * s, y1 - 54.0f * s, "EVENTS COMPLETE",
                    ui::TextStyle{.size = 13.0f * s, .color = kWhite, .font = ui::Font::kE}, s);
    draw_shadow_txt(l, x0 + 14.0f * s, y1 - 38.0f * s, "5",
                    ui::TextStyle{.size = 28.0f * s, .color = kYellow, .font = ui::Font::kE}, s);
    draw_shadow_txt(l, x0 + 34.0f * s, y1 - 33.0f * s, "/8",
                    ui::TextStyle{.size = 22.0f * s, .color = kWhite, .font = ui::Font::kE}, s);
    if (sel) l.rect(x0, y1 - 6.0f * s, x1, y1, kOrange);
  }
  {
    const bool sel = (cur == 1);
    const float x0 = f.x(374), y0 = f.y(362), x1 = f.x(724), y1 = f.y(530) + (sel ? 4.0f * s : 0.0f);
    if (sel) l.shadow(x0, y0, x1, y1, ui::rgba(0, 0, 0, 155), 0.0f, 12.0f * s);
    l.rect(x0, y0, x1, y1, ui::rgba(220, 224, 230, 245));
    (void)draw_disc_img(l, "T:UI4/Anthem/DestinationImages/Hub_OnlineRoadtrip_372x183", x0, y0, x1, y1);
    l.fullscreen_band(x0, y1 - 64.0f * s, x1, y1, ui::rgba(0, 0, 0, 0), ui::rgba(0, 0, 0, 160));
    l.text(x0 + 14.0f * s, y0 + 16.0f * s, "PC SETTINGS",
           ui::TextStyle{.size = 24.0f * s, .color = kInk, .font = ui::Font::kE});
    draw_shadow_txt(l, x0 + 16.0f * s, y1 - 28.0f * s, "0 FRIENDS ONLINE",
                    ui::TextStyle{.size = 13.0f * s, .color = kWhite, .font = ui::Font::kE}, s);
    if (sel) l.rect(x0, y1 - 6.0f * s, x1, y1, kOrange);
  }
  draw_tall_tile(l, f.x(728), f.y(188), f.x(896), f.y(530), cur == 2, kCardWhite, "T:UI4/Anthem/MenuIcon_GarageIcon",
                 "GARAGE", false, 2, s);
  draw_fh2_help_bar(l, fw, fh, {{"A", "Select"}, {"B", "Resume"}});
}

void draw_garage_4tile(ui::List& l, const Fh2RetailMenuContext& ctx, const Fh2GarageFlowState& gf, float fw, float fh) {
  const SceneFrame f = SceneScreen::frame(fw, fh);
  const float s = f.s;
  l.rect(0.0f, 0.0f, fw, fh, ui::rgba(8, 12, 18, gf.in_workshop_bay ? 72 : 122));
  draw_fh2_garage_top_bar(ctx, fw, fh, l);

  const std::string prefix = (gf.has_swapped_car || gf.in_workshop_bay)
                                 ? "SELECT CAR / "
                                 : (upper_utf8(gf.hub_name.empty() ? "SISTERON" : gf.hub_name) + " / ");
  draw_fh2_yellow_breadcrumb(l, fw, fh, 296.0f, 126.0f, 272.0f, prefix, "GARAGE");

  struct TileDef {
    const char* title;
    const char* tex;
    bool photo;
  };
  static constexpr std::array<TileDef, 4> kTiles = {{
      {"PAINT SHOP", "T:UI4/Anthem/Pause_PaintJobs_372x372", true},
      {"UPGRADES", "T:UI4/Anthem/MenuIcon_Upgrades", false},
      {"MY CARS", "T:UI4/Anthem/MenuIcon_ChangeCar", false},
      {"BARN FINDS", "T:UI4/Anthem/MenuIcon_BarnFinds", false},
  }};
  const float tw = 170.0f * s, gap = 3.0f * s;
  const int cur = std::clamp(gf.garage_menu_cursor, 0, 3);
  for (int i = 0; i < 4; ++i) {
    const float tx0 = f.x(296) + float(i) * (tw + gap);
    draw_tall_tile(l, tx0, f.y(188), tx0 + tw, f.y(532), i == cur, kCardWhite, kTiles[size_t(i)].tex,
                   kTiles[size_t(i)].title, kTiles[size_t(i)].photo, i, s);
  }
  draw_fh2_help_bar(l, fw, fh, {{"A", "Select"}, {"B", "Back"}});
}

void draw_upgrades_3tile(ui::List& l, const Fh2RetailMenuContext& ctx, const Fh2GarageFlowState& gf, float fw,
                         float fh) {
  const SceneFrame f = SceneScreen::frame(fw, fh);
  const float s = f.s;
  l.rect(0.0f, 0.0f, fw, fh, ui::rgba(8, 12, 18, gf.in_workshop_bay ? 64 : 118));
  draw_fh2_garage_top_bar(ctx, fw, fh, l);
  draw_fh2_yellow_breadcrumb(l, fw, fh, 382.0f, 126.0f, 290.0f, "GARAGE / ", "UPGRADES");

  struct UTile {
    const char* title;
    const char* tex;
    bool photo;
  };
  static constexpr std::array<UTile, 3> kTiles = {{
      {"AUTO\nUPGRADE", "T:UI4/Anthem/MenuIcon_UpgradeAuto", false},
      {"CUSTOM\nUPGRADE", "T:UI4/Anthem/MenuIcon_UpgradeCustom", false},
      {"MY UPGRADE\nSETUPS", "T:UI4/Anthem/Upgrade_Image_Cars1", true},
  }};
  const float tw = 172.0f * s, gap = 4.0f * s;
  const int cur = std::clamp(gf.upgrades_menu_cursor, 0, 2);
  for (int i = 0; i < 3; ++i) {
    const float tx0 = f.x(374) + float(i) * (tw + gap);
    draw_tall_tile(l, tx0, f.y(188), tx0 + tw, f.y(530), i == cur, kCardWhite, kTiles[size_t(i)].tex,
                   kTiles[size_t(i)].title, kTiles[size_t(i)].photo, i, s);
  }
  draw_fh2_help_bar(l, fw, fh, {{"A", "Select"}, {"B", "Back"}});
}

void draw_auto_upgrade_info(ui::List& l, float fw, float fh) {
  const SceneFrame f = SceneScreen::frame(fw, fh);
  const float s = f.s;
  l.rect(0.0f, 0.0f, fw, fh, ui::rgba(6, 10, 16, 160));
  l.text(f.x(454), f.y(254), "AUTO UPGRADE", ui::TextStyle{.size = 28.0f * s, .color = kWhite, .font = ui::Font::kE});
  l.rect(f.x(454), f.y(296), f.x(826), f.y(392), ui::rgba(46, 52, 60, 232));
  ui::TextStyle bt{.size = 15.5f * s, .color = ui::rgba(232, 236, 242, 245), .font = ui::Font::kB};
  bt.keep_case = true;
  l.text(f.x(468), f.y(312), "Auto Upgrade will automatically upgrade your car to", bt);
  l.text(f.x(468), f.y(336), "the PI Class you choose giving you less time in the", bt);
  l.text(f.x(468), f.y(360), "garage and more time on the road.", bt);
  draw_fh2_help_bar(l, fw, fh, {{"A", "Ok"}, {"B", "Cancel"}, {"X", "Don't Show Message Again"}});
}

void draw_paint_color_select(ui::List& l, const Fh2RetailMenuContext& ctx, const Fh2GarageFlowState& gf, float fw,
                             float fh) {
  const SceneFrame f = SceneScreen::frame(fw, fh);
  const float s = f.s;
  draw_fh2_garage_top_bar(ctx, fw, fh, l);
  draw_fh2_yellow_breadcrumb(l, fw, fh, 52.0f, 76.0f, 412.0f, "PAINT SHOP / ", "COLOR SELECT");

  static constexpr std::array<const char*, 5> kTabs = {"NORMAL COLORS", "METALLIC COLORS", "MATTE COLORS",
                                                       "SPECIAL COLORS", "MANUFACTURER COLORS"};
  const float ty0 = f.y(428), ty1 = f.y(470);
  l.rect(f.x(52), ty0, f.x(122), ty1, ui::rgba(24, 28, 34, 232));
  l.text(f.x(87), ty0 + 13.0f * s, "LB",
         ui::TextStyle{.size = 13.0f * s, .color = kWhite, .align = ui::Align::kCenter, .font = ui::Font::kE});
  float tx = f.x(124);
  const int cur_tab = std::clamp(gf.paint_tab, 0, 4);
  for (int i = 0; i < 5; ++i) {
    const float tw = (i == 4 ? 236.0f : (i == 1 ? 186.0f : 168.0f)) * s;
    const bool sel = (i == cur_tab);
    l.rect(tx, ty0, tx + tw, ty1, sel ? kYellow : ui::rgba(24, 28, 34, 232));
    l.text(tx + 0.5f * tw, ty0 + 11.0f * s, kTabs[size_t(i)],
           ui::TextStyle{
               .size = 17.5f * s, .color = sel ? kInk : kWhite, .align = ui::Align::kCenter, .font = ui::Font::kE});
    tx += tw + 2.0f * s;
  }
  l.rect(tx, ty0, f.x(1110), ty1, ui::rgba(24, 28, 34, 232));
  l.text(0.5f * (tx + f.x(1110)), ty0 + 13.0f * s, "RB",
         ui::TextStyle{.size = 13.0f * s, .color = kWhite, .align = ui::Align::kCenter, .font = ui::Font::kE});

  const auto cur_rgb = swatch_grid_rgb(gf.paint_col, gf.paint_row);
  const uint32_t cur_col =
      ui::rgba(uint8_t(cur_rgb[0] * 255.0f), uint8_t(cur_rgb[1] * 255.0f), uint8_t(cur_rgb[2] * 255.0f), 255);
  l.rect(f.x(52), f.y(474), f.x(126), f.y(616), cur_col);
  l.frame(f.x(52), f.y(474), f.x(126), f.y(616), kOrange, 3.0f * s);

  const float gx0 = f.x(138), gy0 = f.y(476), cell_w = 45.2f * s, cell_h = 13.8f * s;
  for (int r = 0; r < 10; ++r) {
    for (int c = 0; c < 24; ++c) {
      const auto rgb = swatch_grid_rgb(c, r);
      const float x0 = gx0 + float(c) * cell_w, y0 = gy0 + float(r) * cell_h;
      l.rect(x0, y0, x0 + cell_w - 1.0f * s, y0 + cell_h - 1.0f * s,
             ui::rgba(uint8_t(rgb[0] * 255.0f), uint8_t(rgb[1] * 255.0f), uint8_t(rgb[2] * 255.0f), 255));
      if (c == gf.paint_col && r == gf.paint_row) {
        l.frame(x0 - 1.5f * s, y0 - 1.5f * s, x0 + cell_w + 0.5f * s, y0 + cell_h + 0.5f * s, kWhite, 2.2f * s);
      }
    }
  }
  draw_fh2_help_bar(
      l, fw, fh, {{"A", "Ok"}, {"B", "Back"}, {"X", "Color Fine Tune"}, {"LS", "Advanced Camera"}, {"START", "Save"}});
}

void draw_leaving_garage_modal(ui::List& l, const Fh2RetailMenuContext& ctx, const Fh2GarageFlowState& gf, float fw,
                               float fh) {
  draw_garage_4tile(l, ctx, gf, fw, fh);
  const SceneFrame f = SceneScreen::frame(fw, fh);
  const float s = f.s;
  l.rect(0.0f, 0.0f, fw, fh, ui::rgba(4, 8, 14, 168));
  l.text(f.x(454), f.y(264), "LEAVING GARAGE", ui::TextStyle{.size = 28.0f * s, .color = kWhite, .font = ui::Font::kE});
  l.rect(f.x(454), f.y(304), f.x(826), f.y(382), ui::rgba(48, 54, 62, 232));
  ui::TextStyle bt{.size = 16.5f * s, .color = ui::rgba(232, 236, 242, 245), .font = ui::Font::kB};
  bt.keep_case = true;
  l.text(f.x(468), f.y(324), "Are you sure you want to leave the Garage?", bt);
  draw_fh2_help_bar(l, fw, fh, {{"A", "Ok"}, {"B", "Cancel"}});
}

void handle_hub_and_garage_menu_input(Fh2GarageFlowState& gf, GameSession& s, const PadButtons& p) {
  if (gf.phase == Fh2GaragePhase::kHubLanding) {
    if (p.r)
      gf.hub_landing_cursor = 2;
    else if (p.l && gf.hub_landing_cursor == 2)
      gf.hub_landing_cursor = 0;
    else if (p.d && gf.hub_landing_cursor == 0)
      gf.hub_landing_cursor = 1;
    else if (p.u && gf.hub_landing_cursor == 1)
      gf.hub_landing_cursor = 0;
    else if (p.b)
      gf.phase = Fh2GaragePhase::kNone;
    else if (p.a) {
      if (gf.hub_landing_cursor == 2) {
        gf.phase = Fh2GaragePhase::kGarageMenu;
        gf.garage_menu_cursor = 0;
      } else if (gf.hub_landing_cursor == 0) {
        gf.phase = Fh2GaragePhase::kNone;
        s.sys.game_shell.open(ShellScreen::kEventPicker);
      } else {
        gf.phase = Fh2GaragePhase::kNone;
        s.open_engine_settings_menu(false);
      }
    }
    return;
  }
  if (p.l)
    gf.garage_menu_cursor = std::max(0, gf.garage_menu_cursor - 1);
  else if (p.r)
    gf.garage_menu_cursor = std::min(3, gf.garage_menu_cursor + 1);
  else if (p.b) {
    gf.phase = gf.in_workshop_bay ? Fh2GaragePhase::kLeavingGarageModal : Fh2GaragePhase::kHubLanding;
    if (!gf.in_workshop_bay) gf.hub_landing_cursor = 2;
  } else if (p.a) {
    if (gf.garage_menu_cursor == 0) {
      gf.entered_workshop_paint = true;
      gf.workshop_target_phase = Fh2GaragePhase::kPaintColorSelect;
      gf.phase = gf.in_workshop_bay ? Fh2GaragePhase::kPaintColorSelect : Fh2GaragePhase::kWorkshopLoading;
      gf.load_remaining_s = kWorkshopLoadSec;
      gf.load_action_executed = false;
    } else if (gf.garage_menu_cursor == 1) {
      gf.phase = Fh2GaragePhase::kUpgradesMenu;
      gf.upgrades_menu_cursor = 0;
    } else if (gf.garage_menu_cursor == 2) {
      const auto owned = collect_fh2_owned_garage_order(s.sys.game_shell);
      prefetch_owned_thumbs(s, owned);
      gf.phase = Fh2GaragePhase::kMyCarsBrowser;
      gf.my_cars_action_open = false;
      gf.my_cars_cursor = find_active_owned_cursor(s.sys.game_shell, owned);
    } else {
      gf.phase = Fh2GaragePhase::kNone;
      s.sys.game_shell.open(ShellScreen::kEventPicker);
    }
  }
}

void handle_my_cars_input(Fh2GarageFlowState& gf, GameSession& s, const PadButtons& p) {
  const auto owned = collect_fh2_owned_garage_order(s.sys.game_shell);
  if (gf.my_cars_action_open) {
    if (p.u)
      gf.my_cars_action_cursor = std::max(0, gf.my_cars_action_cursor - 1);
    else if (p.d)
      gf.my_cars_action_cursor = std::min(3, gf.my_cars_action_cursor + 1);
    else if (p.b)
      gf.my_cars_action_open = false;
    else if (p.a) {
      const int act = gf.my_cars_action_cursor;
      gf.my_cars_action_open = false;
      if (act == 0 && gf.my_cars_cursor < owned.size()) {
        if (const ShellCarEntry* c = s.sys.game_shell.catalog_car(owned[gf.my_cars_cursor])) {
          gf.pending_swap_media = c->media_name;
          gf.pending_swap_label = c->display_name;
          gf.phase = Fh2GaragePhase::kSwapLoading;
          gf.load_remaining_s = kSwapLoadSec;
          gf.load_action_executed = false;
        }
      }
    }
    return;
  }
  if (p.l && gf.my_cars_cursor > 0u)
    --gf.my_cars_cursor;
  else if (p.r && gf.my_cars_cursor + 1u < owned.size())
    ++gf.my_cars_cursor;
  else if (p.b) {
    if (gf.opened_from_pause) {
      gf.phase = Fh2GaragePhase::kNone;
      s.sys.ui4_host.set_screen(MultiGameUiScreen::kPause);
    } else {
      gf.phase = Fh2GaragePhase::kGarageMenu;
      gf.garage_menu_cursor = 2;
    }
  } else if (p.a && gf.my_cars_cursor < owned.size()) {
    const ShellCarEntry* c = s.sys.game_shell.catalog_car(owned[gf.my_cars_cursor]);
    const std::string act_lo = shift::core::lower_ascii(s.sys.game_shell.active_car_media());
    if (c && shift::core::lower_ascii(c->media_name) != act_lo) {
      gf.my_cars_action_open = true;
      gf.my_cars_action_cursor = 0;
    } else {
      gf.phase = gf.opened_from_pause ? Fh2GaragePhase::kNone : Fh2GaragePhase::kGarageMenu;
    }
  }
}

}  // namespace

std::vector<size_t> collect_fh2_owned_garage_order(const MultiGameShell& shell) {
  std::vector<size_t> out;
  const size_t n = shell.catalog_car_count();
  for (size_t i = 0; i < n; ++i) {
    if (const ShellCarEntry* c = shell.catalog_car(i); c && c->owned) out.push_back(i);
  }
  if (out.empty() && n > 0u) out.push_back(0u);
  const std::string act_lo = shift::core::lower_ascii(shell.active_car_media());
  std::stable_sort(out.begin(), out.end(), [&](size_t a, size_t b) {
    const auto* ca = shell.catalog_car(a);
    const auto* cb = shell.catalog_car(b);
    const bool aa = ca && shift::core::lower_ascii(ca->media_name) == act_lo;
    const bool ab = cb && shift::core::lower_ascii(cb->media_name) == act_lo;
    if (aa != ab) return aa;
    const int pa = ca ? ca->current_pi : 999, pb = cb ? cb->current_pi : 999;
    if (pa != pb) return pa < pb;
    return (ca ? ca->make_name : "") < (cb ? cb->make_name : "");
  });
  return out;
}

void open_fh2_hub_landing_menu(Fh2GarageFlowState& gf, std::string_view hub_name) {
  gf.phase = Fh2GaragePhase::kHubLanding;
  gf.phase_elapsed_s = 0.0;
  gf.hub_name = hub_name.empty() ? "SISTERON" : std::string(hub_name);
  gf.hub_landing_cursor = 0;
  gf.opened_from_pause = false;
  gf.my_cars_action_open = false;
}

void open_fh2_my_cars_from_pause(Fh2GarageFlowState& gf, GameSession& s) {
  const auto owned = collect_fh2_owned_garage_order(s.sys.game_shell);
  prefetch_owned_thumbs(s, owned);
  gf.phase = Fh2GaragePhase::kMyCarsBrowser;
  gf.phase_elapsed_s = 0.0;
  gf.opened_from_pause = true;
  gf.my_cars_action_open = false;
  gf.my_cars_cursor = find_active_owned_cursor(s.sys.game_shell, owned);
}

}  // namespace fh2ui

bool Fh2SessionDirector::handle_garage_flow_sdl_event(GameSession& s, const SDL_Event& ev) {
  auto& gf = garage_flow_;
  if (!gf.is_active()) return false;
  if (gf.is_loading() || gf.phase == Fh2GaragePhase::kAutoUpgradeSaving) return true;
  fh2ui::PadButtons p{};
  if (!fh2ui::decode_pad_event(ev, p)) return false;

  if (gf.phase == Fh2GaragePhase::kHubLanding || gf.phase == Fh2GaragePhase::kGarageMenu) {
    fh2ui::handle_hub_and_garage_menu_input(gf, s, p);
  } else if (gf.phase == Fh2GaragePhase::kMyCarsBrowser) {
    fh2ui::handle_my_cars_input(gf, s, p);
  } else if (gf.phase == Fh2GaragePhase::kUpgradesMenu) {
    if (p.l)
      gf.upgrades_menu_cursor = std::max(0, gf.upgrades_menu_cursor - 1);
    else if (p.r)
      gf.upgrades_menu_cursor = std::min(2, gf.upgrades_menu_cursor + 1);
    else if (p.b) {
      gf.phase = Fh2GaragePhase::kGarageMenu;
      gf.garage_menu_cursor = 1;
    } else if (p.a) {
      gf.entered_workshop_paint = false;
      gf.workshop_target_phase = (gf.upgrades_menu_cursor == 0)
                                     ? (gf.auto_upgrade_info_dismissed ? Fh2GaragePhase::kAutoUpgradeClasses
                                                                       : Fh2GaragePhase::kAutoUpgradeInfo)
                                     : Fh2GaragePhase::kCustomUpgradeCats;
      gf.auto_class_cursor = fh2ui::default_auto_class_for_pi(s.sys.game_shell.active_car_pi());
      gf.phase = gf.in_workshop_bay ? gf.workshop_target_phase : Fh2GaragePhase::kWorkshopLoading;
      gf.load_remaining_s = fh2ui::kWorkshopLoadSec;
      gf.load_action_executed = false;
    }
  } else if (gf.phase == Fh2GaragePhase::kAutoUpgradeInfo) {
    if (p.b)
      gf.phase = Fh2GaragePhase::kUpgradesMenu;
    else if (p.a || p.x) {
      if (p.x) gf.auto_upgrade_info_dismissed = true;
      gf.auto_class_cursor = fh2ui::default_auto_class_for_pi(s.sys.game_shell.active_car_pi());
      gf.phase = Fh2GaragePhase::kAutoUpgradeClasses;
    }
  } else if (gf.phase == Fh2GaragePhase::kAutoUpgradeClasses) {
    if (p.l)
      gf.auto_class_cursor = std::max(0, gf.auto_class_cursor - 1);
    else if (p.r)
      gf.auto_class_cursor = std::min(4, gf.auto_class_cursor + 1);
    else if (p.b)
      gf.phase = Fh2GaragePhase::kUpgradesMenu;
    else if (p.a && preview_auto_upgrade_class(s, gf.auto_class_cursor, gf.auto_preview) && gf.auto_preview.valid) {
      gf.phase = Fh2GaragePhase::kAutoUpgradeBuyModal;
    }
  } else if (gf.phase == Fh2GaragePhase::kAutoUpgradeBuyModal) {
    if (p.b)
      gf.phase = Fh2GaragePhase::kAutoUpgradeClasses;
    else if (p.a) {
      (void)apply_auto_upgrade_class(s, gf.auto_class_cursor);
      gf.phase = Fh2GaragePhase::kAutoUpgradeSaving;
      gf.load_remaining_s = fh2ui::kAutoUpgradeSaveSec;
      gf.load_action_executed = true;
    }
  } else if (gf.phase == Fh2GaragePhase::kCustomUpgradeCats) {
    if (p.l)
      gf.custom_cat_cursor = std::max(0, gf.custom_cat_cursor - 1);
    else if (p.r)
      gf.custom_cat_cursor = std::min(5, gf.custom_cat_cursor + 1);
    else if (p.b)
      gf.phase = Fh2GaragePhase::kUpgradesMenu;
    else if (p.a) {
      s.sys.game_shell.set_upgrade_tab(0);
      s.sys.game_shell.open(ShellScreen::kUpgradeTuning);
    }
  } else if (gf.phase == Fh2GaragePhase::kPaintColorSelect) {
    if (p.lb)
      gf.paint_tab = (gf.paint_tab + 4) % 5;
    else if (p.rb)
      gf.paint_tab = (gf.paint_tab + 1) % 5;
    else if (p.l)
      gf.paint_col = std::max(0, gf.paint_col - 1);
    else if (p.r)
      gf.paint_col = std::min(23, gf.paint_col + 1);
    else if (p.u)
      gf.paint_row = std::max(0, gf.paint_row - 1);
    else if (p.d)
      gf.paint_row = std::min(9, gf.paint_row + 1);
    if (p.l || p.r || p.u || p.d || p.lb || p.rb) {
      apply_garage_paint_color(s, fh2ui::swatch_grid_rgb(gf.paint_col, gf.paint_row), gf.paint_tab, false);
    }
    if (p.a || p.start || p.b) {
      if (p.a || p.start)
        apply_garage_paint_color(s, fh2ui::swatch_grid_rgb(gf.paint_col, gf.paint_row), gf.paint_tab, true);
      gf.phase = Fh2GaragePhase::kGarageMenu;
      gf.garage_menu_cursor = 0;
    }
  } else if (gf.phase == Fh2GaragePhase::kLeavingGarageModal) {
    if (p.b)
      gf.phase = Fh2GaragePhase::kGarageMenu;
    else if (p.a) {
      gf.phase = Fh2GaragePhase::kLeavingLoading;
      gf.load_remaining_s = fh2ui::kLeavingLoadSec;
      gf.load_action_executed = false;
    }
  }
  return true;
}

bool Fh2SessionDirector::step_and_render_garage_flow(GameSession& s, float dt_sec, uint32_t fb_w, uint32_t fb_h,
                                                     ui::List& out_ui) {
  auto& gf = garage_flow_;
  if (!gf.is_active()) return false;
  const double dt = std::max(0.0, double(dt_sec));
  gf.phase_elapsed_s += dt;
  const float fw = float(std::max<uint32_t>(1u, fb_w));
  const float fh = float(std::max<uint32_t>(1u, fb_h));

  if (gf.phase == Fh2GaragePhase::kSwapLoading) {
    gf.load_remaining_s = std::max(0.0, gf.load_remaining_s - dt);
    if (!gf.load_action_executed && gf.load_remaining_s <= fh2ui::kSwapLoadSec * 0.55) {
      gf.load_action_executed = true;
      if (!gf.pending_swap_media.empty()) {
        (void)s.hot_swap_player_car(gf.pending_swap_media, /*apply_shell_upgrades=*/true);
        sync_shell_and_map_state(s);
        gf.has_swapped_car = true;
      }
    }
    out_ui.clear();
    Fh2RetailMenuContext lctx = build_retail_menu_ctx(s, s.vfx_time);
    lctx.loading_event = "SELECT CAR";
    (void)fh2ui::draw_fh2_loading_scene(lctx, &s.sys.ui4_host, fw, fh, out_ui);
    if (gf.load_remaining_s <= 0.0) {
      gf.phase = gf.opened_from_pause ? Fh2GaragePhase::kNone : Fh2GaragePhase::kGarageMenu;
      gf.garage_menu_cursor = 2;
      if (gf.opened_from_pause) s.sys.ui4_host.set_screen(MultiGameUiScreen::kHud);
    }
    return true;
  }
  if (gf.phase == Fh2GaragePhase::kWorkshopLoading) {
    gf.load_remaining_s = std::max(0.0, gf.load_remaining_s - dt);
    if (!gf.load_action_executed && gf.load_remaining_s <= fh2ui::kWorkshopLoadSec * 0.65) {
      gf.load_action_executed = true;
      (void)enter_garage_workshop_bay(s, gf.entered_workshop_paint);
      gf.in_workshop_bay = true;
    }
    out_ui.clear();
    Fh2RetailMenuContext lctx = build_retail_menu_ctx(s, s.vfx_time);
    lctx.loading_event = gf.entered_workshop_paint ? "PAINT SHOP" : "UPGRADES";
    (void)fh2ui::draw_fh2_loading_scene(lctx, &s.sys.ui4_host, fw, fh, out_ui);
    if (gf.load_remaining_s <= 0.0) {
      gf.phase = gf.workshop_target_phase;
      gf.phase_elapsed_s = 0.0;
    }
    return true;
  }
  if (gf.phase == Fh2GaragePhase::kAutoUpgradeSaving) {
    gf.load_remaining_s = std::max(0.0, gf.load_remaining_s - dt);
    out_ui.clear();
    const Fh2RetailMenuContext mctx = build_retail_menu_ctx(s, s.vfx_time);
    fh2ui::draw_fh2_garage_top_bar(mctx, fw, fh, out_ui);
    fh2ui::draw_fh2_saving_spinner_toast(s.vfx_time, 1.0f, fw, fh, out_ui);
    if (gf.load_remaining_s <= 0.0) {
      gf.phase = Fh2GaragePhase::kUpgradesMenu;
      gf.upgrades_menu_cursor = 0;
    }
    return true;
  }
  if (gf.phase == Fh2GaragePhase::kLeavingLoading) {
    gf.load_remaining_s = std::max(0.0, gf.load_remaining_s - dt);
    if (!gf.load_action_executed && gf.load_remaining_s <= fh2ui::kLeavingLoadSec * 0.65) {
      gf.load_action_executed = true;
      exit_garage_workshop_bay(s);
      gf.in_workshop_bay = false;
    }
    out_ui.clear();
    Fh2RetailMenuContext lctx = build_retail_menu_ctx(s, s.vfx_time);
    lctx.loading_event = gf.hub_name;
    (void)fh2ui::draw_fh2_loading_scene(lctx, &s.sys.ui4_host, fw, fh, out_ui);
    if (gf.load_remaining_s <= 0.0) {
      gf.phase = Fh2GaragePhase::kHubLanding;
      gf.hub_landing_cursor = 0;
    }
    return true;
  }

  if (s.sys.game_shell.is_open()) return false;
  out_ui.clear();
  const Fh2RetailMenuContext mctx = build_retail_menu_ctx(s, s.vfx_time);
  switch (gf.phase) {
    case Fh2GaragePhase::kHubLanding:
      fh2ui::draw_hub_landing(out_ui, mctx, gf, fw, fh);
      break;
    case Fh2GaragePhase::kGarageMenu:
      fh2ui::draw_garage_4tile(out_ui, mctx, gf, fw, fh);
      break;
    case Fh2GaragePhase::kMyCarsBrowser:
      fh2ui::draw_fh2_retail_my_cars_scene(s.sys.game_shell, mctx, gf, fw, fh, out_ui);
      break;
    case Fh2GaragePhase::kUpgradesMenu:
      fh2ui::draw_upgrades_3tile(out_ui, mctx, gf, fw, fh);
      break;
    case Fh2GaragePhase::kAutoUpgradeInfo:
      fh2ui::draw_auto_upgrade_info(out_ui, fw, fh);
      break;
    case Fh2GaragePhase::kAutoUpgradeClasses:
      fh2ui::draw_fh2_auto_upgrade_classes_scene(mctx, gf, fw, fh, out_ui);
      break;
    case Fh2GaragePhase::kAutoUpgradeBuyModal:
      fh2ui::draw_fh2_auto_upgrade_buy_modal_scene(mctx, gf, fw, fh, out_ui);
      break;
    case Fh2GaragePhase::kCustomUpgradeCats:
      fh2ui::draw_fh2_custom_upgrade_cats_scene(mctx, gf, fw, fh, out_ui);
      break;
    case Fh2GaragePhase::kPaintColorSelect:
      fh2ui::draw_paint_color_select(out_ui, mctx, gf, fw, fh);
      break;
    case Fh2GaragePhase::kLeavingGarageModal:
      fh2ui::draw_leaving_garage_modal(out_ui, mctx, gf, fw, fh);
      break;
    default:
      return false;
  }
  return true;
}

bool Fh2SessionDirector::eval_garage_camera(const GameSession& s, uint32_t fb_w, uint32_t fb_h, float out_vp[16],
                                            std::array<float, 3>& out_eye, float& out_near_z, float& out_far_z,
                                            std::string& out_cam_name) const {
  if (!garage_flow_.is_in_workshop_bay() || s.sys.vehicles.empty()) return false;
  const drive::Vec3 pos = s.sys.vehicles[0]->position();
  const drive::Vec3 fwd = drive::rotate(s.sys.vehicles[0]->orientation(), {0.0, 0.0, 1.0});
  const float hdg = std::atan2(float(fwd.x), float(fwd.z));
  const float aspect = fb_h > 0u ? float(fb_w) / float(fb_h) : (16.0f / 9.0f);
  out_near_z = 0.15f;
  out_far_z = 500.0f;

  const bool paint_cam = (garage_flow_.phase == Fh2GaragePhase::kPaintColorSelect);
  const float sway = std::sin(float(garage_flow_.phase_elapsed_s) * 0.16f) * 0.03f;
  const float ang = paint_cam ? (hdg - 0.54f + sway) : (hdg + 0.56f + sway);
  const float rad = paint_cam ? 3.85f : 4.25f;
  const float eye_h = paint_cam ? 1.58f : 0.94f;
  const float tgt_h = paint_cam ? 0.58f : 0.62f;
  const float fov = paint_cam ? 38.0f : 40.0f;
  const std::array<float, 3> target{float(pos.x), float(pos.y) + tgt_h, float(pos.z)};
  out_eye = {target[0] + std::sin(ang) * rad, float(pos.y) + eye_h, target[2] + std::cos(ang) * rad};
  build_vulkan_camera_vp(out_eye, target, fov, aspect, out_near_z, out_far_z, out_vp);
  out_cam_name = paint_cam ? "HORIZON PAINT SHOP" : "HORIZON WORKSHOP";
  return true;
}

}  // namespace carview
