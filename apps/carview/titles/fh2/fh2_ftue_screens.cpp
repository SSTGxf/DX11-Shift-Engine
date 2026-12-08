#include "titles/fh2/fh2_ftue_screens.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "audio/vfs_audio_host.h"
#include "shift/catalog/racing_catalog.h"
#include "shift/core/string_utils.h"

namespace carview {
namespace {

Fh2BootFlowHost* g_active_boot_flow = nullptr;

MultiGameUiScreen map_flow_screen(shift::games::fh2::Fh2FlowUiScreen s) {
  switch (s) {
    case shift::games::fh2::Fh2FlowUiScreen::kHud:
      return MultiGameUiScreen::kHud;
    case shift::games::fh2::Fh2FlowUiScreen::kPause:
      return MultiGameUiScreen::kPause;
    case shift::games::fh2::Fh2FlowUiScreen::kMap:
      return MultiGameUiScreen::kMapOrSeason;
    case shift::games::fh2::Fh2FlowUiScreen::kPreRace:
      return MultiGameUiScreen::kPreRace;
    case shift::games::fh2::Fh2FlowUiScreen::kPostRace:
      return MultiGameUiScreen::kPostRace;
    case shift::games::fh2::Fh2FlowUiScreen::kTitle:
      return MultiGameUiScreen::kTitle;
    case shift::games::fh2::Fh2FlowUiScreen::kLoading:
      return MultiGameUiScreen::kLoading;
    case shift::games::fh2::Fh2FlowUiScreen::kControls:
      return MultiGameUiScreen::kControls;
  }
  return MultiGameUiScreen::kHud;
}

bool should_bypass_retail_boot(const DriveConfig& cfg) {
  if (!cfg.ftue_script_path.empty()) return false;
  if (cfg.headless) return true;
  if (cfg.showroom || cfg.autovista || cfg.photo_mode || cfg.burst_frames > 0u) return true;
  if (!cfg.fh1test_script_path.empty()) return true;
  if (cfg.cli_spawn_given || cfg.no_title) return true;
  if (!cfg.ui_screen.empty() && !shift::core::iequals_ascii(cfg.ui_screen, "hud")) return true;
  if (!cfg.game_mode.empty() && !shift::core::iequals_ascii(cfg.game_mode, "freeroam") &&
      !shift::core::iequals_ascii(cfg.game_mode, "intro")) {
    return true;
  }
  return false;
}

uint32_t rgb01_to_rgba(const std::array<float, 3>& rgb, uint8_t alpha = 255u) {
  const auto c = [](float v) -> uint8_t { return static_cast<uint8_t>(std::clamp(std::lround(v * 255.0f), 0l, 255l)); };
  return ui::rgba(c(rgb[0]), c(rgb[1]), c(rgb[2]), alpha);
}

uint32_t class_badge_color(std::string_view cls) {
  if (cls == "D") return ui::rgba(52, 182, 228, 255);
  if (cls == "C") return ui::rgba(232, 188, 28, 255);
  if (cls == "B") return ui::rgba(246, 134, 24, 255);
  if (cls == "A") return ui::rgba(218, 46, 46, 255);
  if (cls == "S1") return ui::rgba(148, 72, 224, 255);
  if (cls == "S2") return ui::rgba(44, 114, 232, 255);
  return ui::rgba(246, 152, 24, 255);
}

void draw_skip_prompt(ui::List& out_ui, float w, float h) {
  const float sc = std::min(w / 1280.0f, h / 720.0f);
  const float px0 = 64.0f * sc;
  const float py0 = h - 64.0f * sc;
  const float pw = 22.0f * sc;
  const float ph = 14.0f * sc;
  out_ui.frame(px0, py0, px0 + pw, py0 + ph, ui::rgba(244, 246, 250, 240), 1.6f * sc, 5.0f * sc);
  ui::TextStyle icon_ts{};
  icon_ts.font = ui::Font::kB;
  icon_ts.size = 10.5f * sc;
  icon_ts.align = ui::Align::kCenter;
  icon_ts.color = ui::rgba(244, 246, 250, 245);
  out_ui.text(px0 + pw * 0.52f, py0 + 1.5f * sc, ">", icon_ts);
  ui::TextStyle skip_ts{};
  skip_ts.font = ui::Font::kB;
  skip_ts.size = 18.0f * sc;
  skip_ts.keep_case = true;
  skip_ts.color = ui::rgba(0, 0, 0, 180);
  out_ui.text(px0 + pw + 9.0f * sc + 1.5f * sc, py0 - 2.0f * sc + 1.5f * sc, "Skip", skip_ts);
  skip_ts.color = ui::rgba(248, 250, 255, 248);
  out_ui.text(px0 + pw + 9.0f * sc, py0 - 2.0f * sc, "Skip", skip_ts);
}

void draw_starter_header(ui::List& out_ui, float w, float h, float sc, int step) {
  const float hdr_h = 84.0f * sc;
  out_ui.rect(0.0f, 0.0f, w, hdr_h, ui::rgba(12, 16, 26, 186), 0.0f, ui::rgba(12, 16, 26, 108));
  out_ui.rect(0.0f, hdr_h - 2.5f * sc, w, hdr_h, ui::rgba(246, 152, 24, 235));
  out_ui.rect(36.0f * sc, 16.0f * sc, 41.0f * sc, 66.0f * sc, ui::rgba(246, 152, 24, 255), 2.0f * sc);

  const char* title = (step == 0) ? "HORIZON RECOMMENDS - CHOOSE YOUR FIRST CAR" : "SELECT FACTORY PAINT";
  ui::TextStyle hdr{};
  hdr.font = ui::Font::kE;
  hdr.size = 24.0f * sc;
  hdr.color = ui::rgba(255, 255, 255, 252);
  out_ui.text(54.0f * sc, 16.0f * sc, title, hdr);

  ui::TextStyle sub{};
  sub.font = ui::Font::kB;
  sub.size = 14.5f * sc;
  sub.keep_case = true;
  sub.color = ui::rgba(218, 226, 238, 230);
  out_ui.text(54.0f * sc, 48.0f * sc, "Horizon Festival - Nice, Southern Europe", sub);

  const char* pill = (step == 0) ? "STEP 1 / 2  -  VEHICLE" : "STEP 2 / 2  -  PAINT";
  const float pw = 198.0f * sc;
  const float px0 = w - 40.0f * sc - pw;
  const float py0 = 24.0f * sc;
  out_ui.rect(px0, py0, px0 + pw, py0 + 34.0f * sc, ui::rgba(22, 28, 42, 198), 6.0f * sc);
  out_ui.frame(px0, py0, px0 + pw, py0 + 34.0f * sc, ui::rgba(246, 152, 24, 220), 1.3f * sc, 6.0f * sc);
  ui::TextStyle pts{};
  pts.font = ui::Font::kD;
  pts.size = 13.0f * sc;
  pts.align = ui::Align::kCenter;
  pts.color = ui::rgba(255, 214, 128, 250);
  out_ui.text(px0 + pw * 0.5f, py0 + 9.5f * sc, pill, pts);
  (void)h;
}

void draw_starter_spec_card(ui::List& out_ui, float w, float h, float sc,
                            const shift::games::fh2::Fh2FlowController& flow,
                            const shift::games::fh2::Fh2StarterCarOption& opt,
                            const shift::catalog::IRacingCatalog* catalog) {
  const shift::catalog::CatalogCar* cc = catalog ? catalog->find_car_by_media(opt.media_name) : nullptr;
  const int year = (cc && cc->year > 0) ? cc->year : opt.year;
  const int pi = (cc && cc->performance_index > 0) ? cc->performance_index : opt.pi;
  const std::string make_name = opt.make_name;
  std::string model_name = opt.display_name;
  const std::string prefix = std::to_string(opt.year) + " " + opt.make_name + " ";
  if (model_name.size() > prefix.size() && model_name.compare(0, prefix.size(), prefix) == 0) {
    model_name.erase(0, prefix.size());
  }

  std::array<float, 5> stats{5.6f, 5.4f, 6.2f, 5.8f, 5.5f};
  if (cc && cc->has_ratings) {
    stats = cc->ratings_0_10;
  } else {
    const float base = std::clamp(float(pi) / 100.0f, 3.2f, 8.8f);
    stats = {std::clamp(base + 0.3f, 1.0f, 10.0f), std::clamp(base - 0.2f, 1.0f, 10.0f),
             std::clamp(base + 0.5f, 1.0f, 10.0f), std::clamp(base + 0.1f, 1.0f, 10.0f),
             std::clamp(base - 0.1f, 1.0f, 10.0f)};
  }

  const float cw = 336.0f * sc;
  const float ch = 312.0f * sc;
  const float cx0 = w - 36.0f * sc - cw;
  const float cy0 = std::max(102.0f * sc, (h - ch) * 0.42f);
  out_ui.shadow(cx0, cy0, cx0 + cw, cy0 + ch, ui::rgba(0, 0, 0, 110), 8.0f * sc, 14.0f * sc);
  out_ui.rect(cx0, cy0, cx0 + cw, cy0 + ch, ui::rgba(14, 18, 28, 188), 8.0f * sc, ui::rgba(10, 14, 22, 168));
  out_ui.frame(cx0, cy0, cx0 + cw, cy0 + ch, ui::rgba(255, 255, 255, 58), 1.2f * sc, 8.0f * sc);
  out_ui.rect(cx0, cy0, cx0 + cw, cy0 + 4.0f * sc, ui::rgba(246, 152, 24, 245), 2.0f * sc);

  const float pad = 18.0f * sc;
  char ym_buf[96];
  std::snprintf(ym_buf, sizeof(ym_buf), "%d %s", year, make_name.c_str());
  ui::TextStyle ym_ts{.size = 13.0f * sc, .color = ui::rgba(246, 174, 62, 245), .font = ui::Font::kD};
  out_ui.text(cx0 + pad, cy0 + 16.0f * sc, ym_buf, ym_ts);

  ui::TextStyle mod_ts{.size = 20.0f * sc, .color = ui::rgba(255, 255, 255, 255), .font = ui::Font::kE};
  out_ui.text(cx0 + pad, cy0 + 36.0f * sc, model_name, mod_ts);

  const float by = cy0 + 68.0f * sc;
  const float bh = 26.0f * sc;
  out_ui.rect(cx0 + pad, by, cx0 + pad + 34.0f * sc, by + bh, class_badge_color(opt.class_letter), 4.0f * sc);
  out_ui.rect(cx0 + pad + 36.0f * sc, by, cx0 + pad + 94.0f * sc, by + bh, ui::rgba(244, 246, 250, 242), 4.0f * sc);
  ui::TextStyle cls_ts{
      .size = 14.0f * sc, .color = ui::rgba(255, 255, 255, 255), .align = ui::Align::kCenter, .font = ui::Font::kE};
  out_ui.text(cx0 + pad + 17.0f * sc, by + 5.5f * sc, opt.class_letter, cls_ts);
  ui::TextStyle pi_ts{
      .size = 14.0f * sc, .color = ui::rgba(18, 22, 30, 255), .align = ui::Align::kCenter, .font = ui::Font::kE};
  out_ui.text(cx0 + pad + 65.0f * sc, by + 5.5f * sc, std::to_string(pi), pi_ts);

  ui::TextStyle free_ts{
      .size = 13.0f * sc, .color = ui::rgba(132, 236, 162, 245), .align = ui::Align::kRight, .font = ui::Font::kD};
  out_ui.text(cx0 + cw - pad, by + 6.0f * sc, "FESTIVAL GIFT - FREE", free_ts);

  static constexpr std::array<const char*, 5> kStatLabels = {
      "SPEED", "HANDLING", "ACCELERATION", "LAUNCH", "BRAKING",
  };
  const float bar_x0 = cx0 + pad + 114.0f * sc;
  const float bar_w = cw - pad * 2.0f - 152.0f * sc;
  float sy = cy0 + 112.0f * sc;
  for (size_t i = 0; i < 5u; ++i) {
    const float val = std::clamp(stats[i], 0.0f, 10.0f);
    ui::TextStyle lbl_ts{.size = 12.0f * sc, .color = ui::rgba(210, 218, 230, 235), .font = ui::Font::kB};
    out_ui.text(cx0 + pad, sy, kStatLabels[i], lbl_ts);
    const float by0 = sy + 3.0f * sc;
    const float by1 = by0 + 8.0f * sc;
    out_ui.rect(bar_x0, by0, bar_x0 + bar_w, by1, ui::rgba(255, 255, 255, 36), 3.0f * sc);
    out_ui.rect(bar_x0, by0, bar_x0 + bar_w * (val * 0.1f), by1, ui::rgba(246, 152, 24, 245), 3.0f * sc);
    char vbuf[16];
    std::snprintf(vbuf, sizeof(vbuf), "%.1f", val);
    ui::TextStyle val_ts{
        .size = 12.5f * sc, .color = ui::rgba(246, 250, 255, 248), .align = ui::Align::kRight, .font = ui::Font::kD};
    out_ui.text(cx0 + cw - pad, sy - 0.5f * sc, vbuf, val_ts);
    sy += 27.0f * sc;
  }

  const float py = cy0 + ch - 46.0f * sc;
  out_ui.line(cx0 + pad, py - 10.0f * sc, cx0 + cw - pad, py - 10.0f * sc, 1.0f * sc, ui::rgba(255, 255, 255, 42));
  const uint32_t swatch_col = rgb01_to_rgba(flow.selected_paint_rgb(), 255u);
  out_ui.rect(cx0 + pad, py, cx0 + pad + 26.0f * sc, py + 24.0f * sc, swatch_col, 4.0f * sc);
  out_ui.frame(cx0 + pad, py, cx0 + pad + 26.0f * sc, py + 24.0f * sc, ui::rgba(255, 255, 255, 190), 1.2f * sc,
               4.0f * sc);
  const char* pname = flow.selected_paint_name();
  std::string plabel = std::string("PAINT: ") + (pname && *pname ? pname : "FACTORY OEM");
  ui::TextStyle p_ts{.size = 13.0f * sc, .color = ui::rgba(234, 240, 248, 245), .font = ui::Font::kD};
  out_ui.text(cx0 + pad + 36.0f * sc, py + 5.0f * sc, plabel, p_ts);
}

void draw_starter_car_carousel(Renderer* renderer, Ui4GpuBridge& bridge, const shift::vfs::VirtualFileSystem& vfs,
                               ui::List& out_ui, float w, float h, float sc,
                               const shift::games::fh2::Fh2FlowController& flow) {
  const auto& opts = flow.starter_options();
  const int sel = flow.selected_starter_index();
  const size_t count = std::min<size_t>(opts.size(), 3u);
  if (count == 0u) return;

  const float card_gap = 18.0f * sc;
  const float card_w = 324.0f * sc;
  const float card_h = 132.0f * sc;
  const float total_w = float(count) * card_w + float(count - 1u) * card_gap;
  const float start_x = std::max(36.0f * sc, (w - total_w) * 0.5f);
  const float base_y = h - 52.0f * sc - card_h;

  for (size_t i = 0; i < count; ++i) {
    const auto& opt = opts[i];
    const bool active = (int(i) == sel);
    const float lift = active ? 8.0f * sc : 0.0f;
    const float cx = start_x + float(i) * (card_w + card_gap);
    const float cy = base_y - lift;

    out_ui.shadow(cx, cy, cx + card_w, cy + card_h, ui::rgba(0, 0, 0, active ? 130 : 80), 8.0f * sc, 10.0f * sc);
    out_ui.rect(cx, cy, cx + card_w, cy + card_h, active ? ui::rgba(24, 32, 48, 212) : ui::rgba(14, 18, 28, 168),
                8.0f * sc);
    out_ui.frame(cx, cy, cx + card_w, cy + card_h, active ? ui::rgba(246, 152, 24, 255) : ui::rgba(255, 255, 255, 52),
                 active ? 2.4f * sc : 1.1f * sc, 8.0f * sc);
    if (active) {
      out_ui.rect(cx + 2.0f * sc, cy + 2.0f * sc, cx + card_w - 2.0f * sc, cy + 6.0f * sc, ui::rgba(246, 152, 24, 255),
                  2.0f * sc);
    }

    const float tx0 = cx + 10.0f * sc;
    const float ty0 = cy + 12.0f * sc;
    const float tx1 = cx + 132.0f * sc;
    const float ty1 = cy + card_h - 12.0f * sc;
    const Ui4AtlasSlot thumb = bridge.resolve_car_thumbnail(renderer, vfs, opt.car_id, opt.media_name, 256u);
    if (thumb.valid) {
      out_ui.image(tx0, ty0, tx1, ty1, thumb.uv, ui::rgba(255, 255, 255, 255), 5.0f * sc);
    } else {
      out_ui.rect(tx0, ty0, tx1, ty1, ui::rgba(32, 40, 56, 190), 5.0f * sc);
    }

    std::string short_model = opt.display_name;
    const std::string card_prefix = std::to_string(opt.year) + " " + opt.make_name + " ";
    if (short_model.size() > card_prefix.size() && short_model.compare(0, card_prefix.size(), card_prefix) == 0) {
      short_model.erase(0, card_prefix.size());
    }
    const float rx = tx1 + 12.0f * sc;
    ui::TextStyle yr_ts{.size = 11.5f * sc, .color = ui::rgba(246, 174, 62, 240), .font = ui::Font::kD};
    out_ui.text(rx, cy + 18.0f * sc, std::to_string(opt.year) + " " + opt.make_name, yr_ts);

    ui::TextStyle nm_ts{.size = 14.0f * sc,
                        .color = active ? ui::rgba(255, 255, 255, 255) : ui::rgba(216, 222, 232, 225),
                        .font = ui::Font::kE};
    out_ui.text(rx, cy + 40.0f * sc, short_model, nm_ts);

    char pbuf[48];
    std::snprintf(pbuf, sizeof(pbuf), "%s %d  -  FREE", opt.class_letter.c_str(), opt.pi);
    ui::TextStyle p_ts{.size = 12.0f * sc, .color = ui::rgba(196, 212, 232, 235), .font = ui::Font::kB};
    out_ui.text(rx, cy + 88.0f * sc, pbuf, p_ts);

    out_ui.add_hit(cx, cy, cx + card_w, cy + card_h, ui::kHitRow, int(i));
  }
}

void draw_starter_paint_carousel(ui::List& out_ui, float w, float h, float sc,
                                 const shift::games::fh2::Fh2FlowController& flow) {
  const auto& paints = shift::games::fh2::Fh2FlowController::starter_paint_options();
  if (paints.empty()) return;
  const int sel = flow.selected_paint_index();
  const size_t n = paints.size();

  const float tile_w = 116.0f * sc;
  const float tile_h = 84.0f * sc;
  const float gap = 10.0f * sc;
  const float total_w = float(n) * tile_w + float(n - 1u) * gap;
  const float panel_pad = 14.0f * sc;
  const float px0 = std::max(24.0f * sc, (w - total_w) * 0.5f - panel_pad);
  const float py0 = h - 56.0f * sc - tile_h - panel_pad * 2.0f;
  const float px1 = px0 + total_w + panel_pad * 2.0f;
  const float py1 = py0 + tile_h + panel_pad * 2.0f;

  out_ui.rect(px0, py0, px1, py1, ui::rgba(14, 18, 28, 178), 10.0f * sc);
  out_ui.frame(px0, py0, px1, py1, ui::rgba(255, 255, 255, 52), 1.1f * sc, 10.0f * sc);

  const float start_x = px0 + panel_pad;
  const float tile_y = py0 + panel_pad;
  for (size_t i = 0; i < n; ++i) {
    const bool active = (int(i) == sel);
    const float lift = active ? 6.0f * sc : 0.0f;
    const float sx = start_x + float(i) * (tile_w + gap);
    const float sy = tile_y - lift;

    out_ui.rect(sx, sy, sx + tile_w, sy + tile_h, active ? ui::rgba(28, 36, 54, 228) : ui::rgba(18, 22, 34, 185),
                6.0f * sc);
    out_ui.rect(sx + 8.0f * sc, sy + 8.0f * sc, sx + tile_w - 8.0f * sc, sy + tile_h - 26.0f * sc,
                rgb01_to_rgba(paints[i].rgb, 255u), 4.0f * sc);
    out_ui.frame(sx + 8.0f * sc, sy + 8.0f * sc, sx + tile_w - 8.0f * sc, sy + tile_h - 26.0f * sc,
                 ui::rgba(255, 255, 255, 130), 1.0f * sc, 4.0f * sc);
    out_ui.frame(sx, sy, sx + tile_w, sy + tile_h, active ? ui::rgba(246, 152, 24, 255) : ui::rgba(255, 255, 255, 48),
                 active ? 2.4f * sc : 1.0f * sc, 6.0f * sc);

    ui::TextStyle nts{.size = 9.5f * sc,
                      .color = active ? ui::rgba(255, 255, 255, 255) : ui::rgba(202, 210, 224, 220),
                      .align = ui::Align::kCenter,
                      .font = ui::Font::kB};
    std::string short_lbl = paints[i].name ? paints[i].name : "";
    if (const size_t sp = short_lbl.find(' '); sp != std::string::npos && short_lbl.size() > 12u) {
      short_lbl = short_lbl.substr(0, sp);
    }
    out_ui.text(sx + tile_w * 0.5f, sy + tile_h - 19.5f * sc, short_lbl, nts);
    out_ui.add_hit(sx, sy, sx + tile_w, sy + tile_h, ui::kHitRow, int(i));
  }
}

void draw_starter_footer(ui::List& out_ui, float w, float h, float sc, int step) {
  const float bar_h = 44.0f * sc;
  const float y0 = h - bar_h;
  out_ui.rect(0.0f, y0, w, h, ui::rgba(10, 14, 22, 176));

  ui::TextStyle hint{.size = 13.0f * sc, .color = ui::rgba(216, 224, 238, 228), .font = ui::Font::kB};
  const char* nav_txt =
      (step == 0) ? "[LEFT / RIGHT / STICK] BROWSE STARTER CARS" : "[LEFT / RIGHT / STICK] BROWSE FACTORY PAINTS";
  out_ui.text(36.0f * sc, y0 + 14.0f * sc, nav_txt, hint);

  const float btn_h = 28.0f * sc;
  const float by = y0 + 8.0f * sc;
  const char* ok_lbl = (step == 0) ? "[A / ENTER] SELECT CAR" : "[A / ENTER] CONFIRM & DRIVE";
  const float ok_w = 236.0f * sc;
  const float ok_x0 = w - 36.0f * sc - ok_w;
  out_ui.rect(ok_x0, by, ok_x0 + ok_w, by + btn_h, ui::rgba(246, 152, 24, 240), 5.0f * sc);
  ui::TextStyle ok_ts{
      .size = 13.0f * sc, .color = ui::rgba(16, 18, 24, 255), .align = ui::Align::kCenter, .font = ui::Font::kE};
  out_ui.text(ok_x0 + ok_w * 0.5f, by + 7.0f * sc, ok_lbl, ok_ts);
  out_ui.add_hit(ok_x0, by, ok_x0 + ok_w, by + btn_h, ui::kHitConfirm, 0);

  if (step == 1) {
    const float bk_w = 154.0f * sc;
    const float bk_x0 = ok_x0 - 12.0f * sc - bk_w;
    out_ui.rect(bk_x0, by, bk_x0 + bk_w, by + btn_h, ui::rgba(32, 38, 52, 222), 5.0f * sc);
    out_ui.frame(bk_x0, by, bk_x0 + bk_w, by + btn_h, ui::rgba(255, 255, 255, 110), 1.1f * sc, 5.0f * sc);
    ui::TextStyle bk_ts{
        .size = 13.0f * sc, .color = ui::rgba(244, 248, 255, 245), .align = ui::Align::kCenter, .font = ui::Font::kD};
    out_ui.text(bk_x0 + bk_w * 0.5f, by + 7.0f * sc, "[B / ESC] BACK", bk_ts);
    out_ui.add_hit(bk_x0, by, bk_x0 + bk_w, by + btn_h, ui::kHitCancel, 0);
  }
}

}  // namespace

Fh2BootFlowHost::~Fh2BootFlowHost() {
  fmv_.stop();
  if (audio_host_) audio_host_->set_gameplay_audio_suppressed(false);
}

void Fh2BootFlowHost::init(const DriveConfig& cfg, const shift::vfs::VirtualFileSystem& vfs, bool is_fh2,
                           bool has_existing_save, std::string_view initial_car_media, MultiGameUi4Host& ui4_host,
                           VfsAudioHost* audio_host, bool arrived_at_festival) {
  enabled_ = is_fh2;
  audio_host_ = audio_host;
  stick_nav_dir_ = 0;
  if (!enabled_) return;
  fmv_.attach_audio_host(audio_host);
  const bool bypass = should_bypass_retail_boot(cfg);
  const bool live_fresh_loading = !bypass && !has_existing_save && cfg.ftue_script_path.empty() && !cfg.headless;
  const bool live_saved_loading = !bypass && has_existing_save && cfg.ftue_script_path.empty() && !cfg.headless;
  const double load_secs = live_fresh_loading
                               ? shift::games::fh2::Fh2FlowController::kFreshBootLoadingSeconds
                               : (live_saved_loading ? 5.6 : shift::games::fh2::Fh2FlowController::kMinLoadingSeconds);
  flow_.set_min_loading_seconds(load_secs);
  flow_.set_arrival_distance_meters(live_fresh_loading
                                        ? shift::games::fh2::Fh2FlowController::kLiveArrivalDistanceMeters
                                        : shift::games::fh2::Fh2FlowController::kArrivalDistanceMeters);
  flow_.set_arrival_intro_enabled(live_fresh_loading);
  flow_.set_two_step_starter_picker(live_fresh_loading || arrived_at_festival);
  const bool skip_intros = cfg.skip_intro_movies && cfg.ftue_script_path.empty();
  const auto act = flow_.start(has_existing_save, bypass, initial_car_media, skip_intros, arrived_at_festival);
  apply_stage_actions(vfs, ui4_host, act);
  std::printf("[FH2] boot-flow: stage=%s bypass=%d fresh_profile=%d arrived=%d skip_intros=%d screen=%s\n",
              shift::games::fh2::to_string(flow_.stage()), bypass ? 1 : 0, has_existing_save ? 0 : 1,
              arrived_at_festival ? 1 : 0, skip_intros ? 1 : 0, multi_game_ui_screen_name(ui4_host.active_screen()));
}

void Fh2BootFlowHost::apply_stage_actions(const shift::vfs::VirtualFileSystem& vfs, MultiGameUi4Host& ui4_host,
                                          const shift::games::fh2::Fh2FlowActions& act) {
  if (!act.stage_changed) return;
  ui4_host.set_screen(map_flow_screen(act.target_screen));
  if (audio_host_) {
    const bool suppress_audio = flow_.is_blocking_driving() && !flow_.is_starter_picker_open();
    audio_host_->set_gameplay_audio_suppressed(suppress_audio);
  }
  if (!act.request_fmv_vpath.empty()) {
    std::string note;
    (void)fmv_.start(vfs, act.request_fmv_vpath, /*skippable=*/!act.request_fmv_loop, act.request_fmv_loop, 1.5, &note);
    if (!note.empty()) std::printf("[FH2] %s\n", note.c_str());
  } else if ((act.new_stage == shift::games::fh2::Fh2FlowStage::kVideoCalibration ||
              act.new_stage == shift::games::fh2::Fh2FlowStage::kLoading) &&
             fmv_.active()) {
    // Retail FH2 keeps PressStart.wmv + title music running seamlessly across
    // Video Calibration and the first ~1.6 s of Loading ("LOADING... PLEASE WAIT").
  } else {
    fmv_.stop();
  }
  std::printf("[FH2] flow-stage -> %s (screen=%s)\n", shift::games::fh2::to_string(act.new_stage),
              multi_game_ui_screen_name(ui4_host.active_screen()));
}

shift::games::fh2::Fh2FlowActions Fh2BootFlowHost::step(const shift::vfs::VirtualFileSystem& vfs,
                                                        MultiGameUi4Host& ui4_host, double dt_s,
                                                        const shift::games::fh2::Fh2FlowInput& input, bool world_ready,
                                                        double stage_driven_m, bool race_finished, int race_position,
                                                        const std::array<double, 3>* player_pos) {
  if (!enabled_) return {};
  if (flow_.is_fmv_stage()) {
    const bool two_press_fmv = (flow_.stage() == shift::games::fh2::Fh2FlowStage::kToneVideo ||
                                flow_.stage() == shift::games::fh2::Fh2FlowStage::kFestivalArrive);
    if (!two_press_fmv && (input.skip_cutscene || input.press_a || input.press_start)) {
      fmv_.skip();
    } else if (two_press_fmv && input.skip_cutscene) {
      fmv_.skip();
    }
  } else if (flow_.stage() == shift::games::fh2::Fh2FlowStage::kLoading && fmv_.active() &&
             flow_.snapshot().stage_elapsed_s >= (flow_.is_fresh_boot_loading() ? 1.4 : 1.6)) {
    // Match Oracle's silence transition from PressStart "LOADING..." into the loading card.
    fmv_.stop();
  }
  const bool fmv_done = !flow_.is_fmv_stage() || fmv_.finished() || !fmv_.active();
  const auto act =
      flow_.update(dt_s, input, fmv_done, world_ready, stage_driven_m, race_finished, race_position, player_pos);
  if (act.stage_changed) {
    apply_stage_actions(vfs, ui4_host, act);
  }
  return act;
}

bool Fh2BootFlowHost::render_title_backdrop(Renderer* renderer, Ui4GpuBridge& bridge, double dt_s, uint32_t fb_w,
                                            uint32_t fb_h, ui::List& out_ui) {
  if (!enabled_ || !is_press_start_backdrop_active() || !fmv_.active()) return false;
  return fmv_.step_and_render(renderer, bridge, dt_s, fb_w, fb_h, out_ui);
}

bool Fh2BootFlowHost::render_fullscreen_stage(Renderer* renderer, Ui4GpuBridge& bridge,
                                              const shift::vfs::VirtualFileSystem& vfs, double dt_s, uint32_t fb_w,
                                              uint32_t fb_h, ui::List& out_ui,
                                              const shift::catalog::IRacingCatalog* catalog) {
  if (!enabled_) return false;
  const float w = float(std::max<uint32_t>(1u, fb_w));
  const float h = float(std::max<uint32_t>(1u, fb_h));

  if (flow_.is_fmv_stage() && fmv_.active()) {
    out_ui.clear();
    const bool drew = fmv_.step_and_render(renderer, bridge, dt_s, fb_w, fb_h, out_ui);
    if (drew && flow_.tone_skip_prompt_visible()) {
      draw_skip_prompt(out_ui, w, h);
    }
    return drew;
  }
  if (flow_.is_arrival_intro()) {
    out_ui.clear();
    out_ui.rect(0.0f, 0.0f, w, h, ui::rgba(5, 5, 5, 255));
    if (flow_.tone_skip_prompt_visible()) draw_skip_prompt(out_ui, w, h);
    return true;
  }
  if (!flow_.is_starter_picker_open()) return false;

  out_ui.clear();
  const float sc = std::min(w / 1280.0f, h / 720.0f);
  const int step = flow_.starter_picker_step();
  draw_starter_header(out_ui, w, h, sc, step);

  const auto& opts = flow_.starter_options();
  if (!opts.empty()) {
    const size_t sel = size_t(std::clamp(flow_.selected_starter_index(), 0, int(opts.size()) - 1));
    draw_starter_spec_card(out_ui, w, h, sc, flow_, opts[sel], catalog);
  }
  if (step == 0) {
    draw_starter_car_carousel(renderer, bridge, vfs, out_ui, w, h, sc, flow_);
  } else {
    draw_starter_paint_carousel(out_ui, w, h, sc, flow_);
  }
  draw_starter_footer(out_ui, w, h, sc, step);
  return true;
}

bool Fh2BootFlowHost::handle_starter_pointer(float mx_px, float my_px, bool clicked,
                                             const std::vector<ui::HitZone>& hits,
                                             shift::games::fh2::Fh2FlowInput& in_out) {
  if (!is_starter_picker_open() || hits.empty()) return false;
  ui::HitZone hz{};
  if (!ui::hit_test_zones(hits, mx_px, my_px, hz)) return false;

  if (hz.group == ui::kHitRow && hz.index >= 0) {
    if (flow_.starter_picker_step() == 0) {
      const int prev = flow_.selected_starter_index();
      flow_.set_selected_starter_index(hz.index);
      if (clicked && hz.index == prev) in_out.press_a = true;
    } else {
      const int prev = flow_.selected_paint_index();
      flow_.set_selected_paint_index(hz.index);
      if (clicked && hz.index == prev) in_out.press_a = true;
    }
    return true;
  }
  if (hz.group == ui::kHitConfirm) {
    if (clicked) in_out.press_a = true;
    return true;
  }
  if (hz.group == ui::kHitCancel) {
    if (clicked) in_out.press_b = true;
    return true;
  }
  return false;
}

void Fh2BootFlowHost::render_hud_objective_banner(uint32_t fb_w, uint32_t fb_h, ui::List& out_ui) const {
  if (!enabled_) return;
  const float w = float(std::max<uint32_t>(1u, fb_w));
  const float h = float(std::max<uint32_t>(1u, fb_h));
  const float sc = std::min(w / 1280.0f, h / 720.0f);
  if (flow_.stage() == shift::games::fh2::Fh2FlowStage::kHuracanArrivalDrive) {
    // Retail FH2 top-left arrival objective: clean yellow (i) circle + "Drive to the Festival" text.
    const float cx = 62.0f * sc;
    const float cy = 44.0f * sc;
    const float r = 10.5f * sc;
    out_ui.circle(cx + 1.0f * sc, cy + 1.5f * sc, r, ui::rgba(0, 0, 0, 120));
    out_ui.circle(cx, cy, r, ui::rgba(246, 206, 36, 248));
    ui::TextStyle badge_ts{};
    badge_ts.font = ui::Font::kB;
    badge_ts.size = 14.0f * sc;
    badge_ts.align = ui::Align::kCenter;
    badge_ts.keep_case = true;
    badge_ts.color = ui::rgba(20, 24, 30, 255);
    out_ui.text(cx, cy - 7.5f * sc, "i", badge_ts);

    ui::TextStyle obj_ts{};
    obj_ts.font = ui::Font::kB;
    obj_ts.size = 18.0f * sc;
    obj_ts.keep_case = true;
    obj_ts.color = ui::rgba(0, 0, 0, 185);
    out_ui.text(cx + 18.0f * sc + 1.5f * sc, cy - 9.5f * sc + 1.5f * sc, "Drive to the Festival", obj_ts);
    obj_ts.color = ui::rgba(250, 252, 255, 250);
    out_ui.text(cx + 18.0f * sc, cy - 9.5f * sc, "Drive to the Festival", obj_ts);
    return;
  }
  const std::string title = flow_.objective_title();
  if (title.empty()) return;
  const std::string detail = flow_.objective_detail();
  const float bx = w * 0.03f;
  const float by = h * 0.035f;
  const float bw = w * 0.34f;
  const float bh = h * 0.082f;
  out_ui.rect(bx, by, bx + bw, by + bh, ui::rgba(12, 16, 26, 195));
  out_ui.rect(bx, by, bx + 5.0f, by + bh, ui::rgba(246, 152, 24, 255));
  ui::TextStyle t1{};
  t1.size = std::max(13.0f, h * 0.020f);
  t1.color = ui::rgba(246, 152, 24, 255);
  out_ui.text(bx + 14.0f, by + 8.0f, title, t1);
  if (!detail.empty()) {
    ui::TextStyle t2{};
    t2.size = std::max(11.0f, h * 0.016f);
    t2.color = ui::rgba(236, 240, 248, 235);
    out_ui.text(bx + 14.0f, by + bh * 0.50f, detail, t2);
  }
}

bool Fh2BootFlowHost::consume_sdl_event(const SDL_Event& ev, shift::games::fh2::Fh2FlowInput& in_out, bool& running,
                                        MultiGameUiScreen active_screen) {
  if (!is_blocking_driving()) {
    stick_nav_dir_ = 0;
    return false;
  }
  if (ev.type == SDL_EVENT_QUIT) {
    running = false;
    return true;
  }
  if (ev.type == SDL_EVENT_KEY_DOWN && !ev.key.repeat) {
    if (ev.key.key == SDLK_RETURN || ev.key.key == SDLK_KP_ENTER || ev.key.key == SDLK_SPACE) in_out.press_a = true;
    if (ev.key.key == SDLK_BACKSPACE) in_out.press_b = true;
    if (ev.key.key == SDLK_ESCAPE) {
      if (is_starter_picker_open())
        in_out.press_b = true;
      else
        in_out.skip_cutscene = true;
    }
    if (ev.key.key == SDLK_LEFT || ev.key.key == SDLK_A) in_out.nav_left = true;
    if (ev.key.key == SDLK_RIGHT || ev.key.key == SDLK_D) in_out.nav_right = true;
  } else if (ev.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
    if (ev.gbutton.button == SDL_GAMEPAD_BUTTON_SOUTH) in_out.press_a = true;
    if (ev.gbutton.button == SDL_GAMEPAD_BUTTON_EAST) in_out.press_b = true;
    if (ev.gbutton.button == SDL_GAMEPAD_BUTTON_START) in_out.press_start = true;
    if (ev.gbutton.button == SDL_GAMEPAD_BUTTON_DPAD_LEFT) in_out.nav_left = true;
    if (ev.gbutton.button == SDL_GAMEPAD_BUTTON_DPAD_RIGHT) in_out.nav_right = true;
  } else if (ev.type == SDL_EVENT_GAMEPAD_AXIS_MOTION && ev.gaxis.axis == SDL_GAMEPAD_AXIS_LEFTX) {
    const float v = std::clamp(float(ev.gaxis.value) / 32767.0f, -1.0f, 1.0f);
    if (std::fabs(v) <= 0.25f) {
      stick_nav_dir_ = 0;
    } else if (v <= -0.55f && stick_nav_dir_ != -1) {
      stick_nav_dir_ = -1;
      in_out.nav_left = true;
    } else if (v >= 0.55f && stick_nav_dir_ != 1) {
      stick_nav_dir_ = 1;
      in_out.nav_right = true;
    }
  }
  return is_fmv_presenting() || is_starter_picker_open() || active_screen == MultiGameUiScreen::kTitle;
}

Fh2BootFlowHost* active_fh2_boot_flow_host() {
  return g_active_boot_flow;
}

void set_active_fh2_boot_flow_host(Fh2BootFlowHost* host) {
  g_active_boot_flow = host;
}

}  // namespace carview
