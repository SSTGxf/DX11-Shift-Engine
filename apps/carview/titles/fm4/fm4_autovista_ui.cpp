#include "titles/fm4/fm4_autovista.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <string_view>

#include "shift/core/string_utils.h"
#include "titles/fm4/fm4_autovista_internal.h"

namespace carview {
namespace {

using namespace fm4_autovista_detail;

void draw_spec_cell(ui::List& out_ui, float x, float y, float col_w, const char* label, const std::string& value,
                    const char* fallback) {
  ui::TextStyle lst{};
  lst.size = 9.5f;
  lst.color = kColTextDim;
  out_ui.text(x, y, label, lst);

  ui::TextStyle vst{};
  vst.size = 13.0f;
  vst.color = kColTextHi;
  const std::string display_val = value.empty() ? std::string(fallback) : shift::core::upper_ascii(value);
  out_ui.text(x, y + 13.5f, fit_text_width(display_val, vst, col_w), vst);
}

void draw_panel_chip(ui::List& out_ui, float chips_x0, float pan_y0, float chip_w, float chip_gap, int slot,
                     const char* name, float open_val) {
  const float cx0 = chips_x0 + static_cast<float>(slot) * (chip_w + chip_gap);
  const float cx1 = cx0 + chip_w;
  const float cy0 = pan_y0;
  const float cy1 = pan_y0 + 25.0f;
  const bool is_open = open_val > 0.15f;

  out_ui.rect(cx0, cy0, cx1, cy1, is_open ? ui::rgba(198, 28, 42, 46) : ui::rgba(22, 28, 40, 220), 4.0f);
  out_ui.frame(cx0, cy0, cx1, cy1, is_open ? kColPanelOpen : kColPanelShut, 1.0f, 4.0f);

  if (open_val > 0.01f) {
    out_ui.rect(cx0 + 2.0f, cy1 - 3.0f, cx0 + 2.0f + (chip_w - 4.0f) * std::clamp(open_val, 0.0f, 1.0f), cy1 - 1.0f,
                kColPanelOpen, 1.0f);
  }

  char cbuf[32];
  std::snprintf(cbuf, sizeof(cbuf), "%s: %s", name, is_open ? "OPEN" : "SHUT");
  ui::TextStyle cst{};
  cst.size = 9.5f;
  cst.color = is_open ? kColTextHi : kColTextDim;
  cst.align = ui::Align::kCenter;
  out_ui.text(0.5f * (cx0 + cx1), cy0 + 6.5f, fit_text_width(cbuf, cst, chip_w - 8.0f), cst);
}

}  // namespace

void Fm4AutovistaController::build_hud_pins(ui::List& out_ui, float vw) const {
  const float pulse = 0.5f + 0.5f * std::sin(time_sec_ * 4.2f);
  for (int i = 0; i < kHotspotCount; ++i) {
    const auto& pin = cached_pins_[static_cast<size_t>(i)];
    if (!pin.visible) continue;
    const bool active = (i == active_hotspot_);
    const float cx = pin.x_log;
    const float cy = pin.y_log;

    const float outer_r = active ? (15.5f + 2.5f * pulse) : 12.5f;
    out_ui.circle(cx, cy, outer_r + 2.5f,
                  ui::fade(active ? kColCrimsonBright : ui::rgba(14, 18, 26, 255), active ? 0.34 : 0.60));
    out_ui.arc(cx, cy, outer_r, active ? 2.4f : 1.6f, 0.0f, kTwoPi - 0.01f,
               active ? kColCrimsonBright : ui::rgba(220, 228, 240, 200));

    const float d = active ? 8.5f : 6.8f;
    const uint32_t dcol = active ? kColTextHi : ui::rgba(210, 220, 236, 210);
    out_ui.line(cx, cy - d, cx + d, cy, 1.8f, dcol);
    out_ui.line(cx + d, cy, cx, cy + d, 1.8f, dcol);
    out_ui.line(cx, cy + d, cx - d, cy, 1.8f, dcol);
    out_ui.line(cx - d, cy, cx, cy - d, 1.8f, dcol);
    out_ui.circle(cx, cy, active ? 7.2f : 6.0f, active ? kColCrimson : ui::rgba(16, 22, 32, 230));

    char num_buf[4];
    std::snprintf(num_buf, sizeof(num_buf), "%d", i + 1);
    ui::TextStyle nst{};
    nst.size = 9.5f;
    nst.color = kColTextHi;
    nst.align = ui::Align::kCenter;
    out_ui.text(cx, cy - 4.8f, num_buf, nst);

    ui::TextStyle lst{};
    lst.size = 10.0f;
    lst.color = active ? kColTextHi : kColTextMid;
    const char* short_lbl = kHotspots[static_cast<size_t>(i)].short_label;
    const float lw = std::clamp(ui::List::measure(short_lbl, lst) + 16.0f, 64.0f, 108.0f);
    const float lx0 = cx + outer_r + 6.0f;
    const float lx1 = std::min(vw - 12.0f, lx0 + lw);
    if (lx1 - lx0 >= 40.0f) {
      out_ui.rect(lx0, cy - 11.0f, lx1, cy + 11.0f, active ? ui::rgba(18, 22, 30, 236) : ui::rgba(12, 16, 24, 206),
                  4.0f);
      out_ui.frame(lx0, cy - 11.0f, lx1, cy + 11.0f, active ? kColCrimsonBright : ui::rgba(255, 255, 255, 44),
                   active ? 1.4f : 1.0f, 4.0f);
      out_ui.text(lx0 + 7.0f, cy - 5.5f, fit_text_width(short_lbl, lst, (lx1 - lx0) - 12.0f), lst);
    }
  }
}

void Fm4AutovistaController::build_hud_header_card(ui::List& out_ui, const RectF& card, float ui_scale,
                                                   const AutovistaVehicleSpecs& specs) const {
  const float tl_w = card.x1 - card.x0;
  out_ui.shadow(card.x0, card.y0, card.x1, card.y1, ui::rgba(0, 0, 0, 140), 8.0f, 8.0f);
  out_ui.rect(card.x0, card.y0, card.x1, card.y1, kColGlassTop, 8.0f, kColGlassBot);
  out_ui.frame(card.x0, card.y0, card.x1, card.y1, kColBorder, 1.0f, 8.0f);
  out_ui.rect(card.x0, card.y0 + 6.0f, card.x0 + 4.0f, card.y1 - 6.0f, kColCrimson, 2.0f);

  const float badge_x = card.x0 + 16.0f;
  const float badge_y = card.y0 + 12.0f;
  out_ui.rect(badge_x, badge_y, badge_x + 118.0f, badge_y + 20.0f, kColCrimson, 3.0f);
  ui::TextStyle bst{};
  bst.size = 10.5f;
  bst.color = kColTextHi;
  bst.align = ui::Align::kCenter;
  out_ui.text(badge_x + 59.0f, badge_y + 5.0f, "FM4 AUTOVISTA", bst);

  const char* lod_tag = specs.is_slod ? "[SLOD HERO]" : "[SHOWROOM]";
  const float tag_x0 = badge_x + 126.0f;
  const float tag_w = specs.is_slod ? 94.0f : 92.0f;
  out_ui.rect(tag_x0, badge_y, tag_x0 + tag_w, badge_y + 20.0f,
              specs.is_slod ? ui::rgba(198, 28, 42, 54) : ui::rgba(32, 42, 58, 220), 3.0f);
  out_ui.frame(tag_x0, badge_y, tag_x0 + tag_w, badge_y + 20.0f,
               specs.is_slod ? kColCrimsonBright : ui::rgba(255, 255, 255, 48), 1.0f, 3.0f);
  ui::TextStyle tst{};
  tst.size = 9.5f;
  tst.color = specs.is_slod ? ui::rgba(255, 214, 218, 255) : kColTextMid;
  tst.align = ui::Align::kCenter;
  out_ui.text(tag_x0 + 0.5f * tag_w, badge_y + 5.2f, lod_tag, tst);

  std::string make_year;
  if (!specs.make_name.empty()) make_year = shift::core::upper_ascii(specs.make_name);
  if (specs.year > 1900) {
    if (!make_year.empty()) make_year += "  ";
    make_year += std::to_string(specs.year);
  }
  if (!make_year.empty()) {
    ui::TextStyle myst{};
    myst.size = 11.0f;
    myst.color = kColTextDim;
    myst.align = ui::Align::kRight;
    const float max_my_w = std::max(40.0f, (card.x1 - 16.0f) - (tag_x0 + tag_w + 10.0f));
    out_ui.text(card.x1 - 16.0f, badge_y + 4.5f, fit_text_width(make_year, myst, max_my_w), myst);
  }

  const std::string car_title =
      specs.display_name.empty() ? std::string("FORZA SHOWROOM VEHICLE") : shift::core::upper_ascii(specs.display_name);
  ui::TextStyle ctitle_st{};
  ctitle_st.size = 23.0f;
  ctitle_st.color = kColTextHi;
  out_ui.text(card.x0 + 16.0f, card.y0 + 42.0f, fit_text_width(car_title, ctitle_st, tl_w - 32.0f), ctitle_st);

  const float pills_x0 = card.x0 + 16.0f;
  const float pills_y0 = card.y0 + 82.0f;
  const float pill_gap = 6.0f;
  const float pill_w =
      ((tl_w - 32.0f) - pill_gap * static_cast<float>(kHotspotCount - 1)) / static_cast<float>(kHotspotCount);
  for (int i = 0; i < kHotspotCount; ++i) {
    const float px0 = pills_x0 + static_cast<float>(i) * (pill_w + pill_gap);
    const float px1 = px0 + pill_w;
    const float py1 = pills_y0 + 30.0f;
    const bool active = (i == active_hotspot_);

    out_ui.rect(px0, pills_y0, px1, py1, active ? kColCrimson : kColPillIdle, 4.0f,
                active ? ui::rgba(156, 20, 32, 255) : ui::rgba(18, 24, 34, 232));
    out_ui.frame(px0, pills_y0, px1, py1, active ? kColCrimsonBright : ui::rgba(255, 255, 255, 34), 1.0f, 4.0f);

    ui::TextStyle pst{};
    pst.size = 10.5f;
    pst.color = active ? kColTextHi : kColTextMid;
    pst.align = ui::Align::kCenter;
    out_ui.text(0.5f * (px0 + px1), pills_y0 + 9.5f,
                fit_text_width(kHotspots[static_cast<size_t>(i)].pill_label, pst, pill_w - 10.0f), pst);

    cached_pill_rects_px_[static_cast<size_t>(i)] = {px0 * ui_scale, pills_y0 * ui_scale, px1 * ui_scale,
                                                     py1 * ui_scale};
  }
  has_cached_pills_ = true;
}

void Fm4AutovistaController::build_hud_commentary_card(ui::List& out_ui, const RectF& card) const {
  const float bl_w = card.x1 - card.x0;
  const auto& active_hs = kHotspots[static_cast<size_t>(std::clamp(active_hotspot_, 0, kHotspotCount - 1))];
  out_ui.shadow(card.x0, card.y0, card.x1, card.y1, ui::rgba(0, 0, 0, 145), 8.0f, 8.0f);
  out_ui.rect(card.x0, card.y0, card.x1, card.y1, kColGlassTop, 8.0f, kColGlassBot);
  out_ui.frame(card.x0, card.y0, card.x1, card.y1, kColBorder, 1.0f, 8.0f);
  out_ui.rect(card.x0 + 8.0f, card.y0, card.x1 - 8.0f, card.y0 + 3.0f, kColCrimson, 1.5f);

  char hs_idx_buf[24];
  std::snprintf(hs_idx_buf, sizeof(hs_idx_buf), "HOTSPOT 0%d / 0%d", active_hotspot_ + 1, kHotspotCount);
  ui::TextStyle idx_st{};
  idx_st.size = 10.5f;
  idx_st.color = kColCrimsonBright;
  const float idx_w = out_ui.text(card.x0 + 16.0f, card.y0 + 14.0f, hs_idx_buf, idx_st);

  ui::TextStyle htitle_st{};
  htitle_st.size = 14.5f;
  htitle_st.color = kColTextHi;
  out_ui.text(card.x0 + 26.0f + idx_w, card.y0 + 11.5f,
              fit_text_width(active_hs.title, htitle_st, bl_w - 42.0f - idx_w), htitle_st);
  out_ui.line(card.x0 + 16.0f, card.y0 + 36.0f, card.x1 - 16.0f, card.y0 + 36.0f, 1.0f, kColDivider);

  ui::TextStyle cap_st{};
  cap_st.size = 12.2f;
  cap_st.color = kColTextMid;
  cap_st.keep_case = true;
  const auto cap_lines = wrap_text_lines(active_hs.narrator_caption, cap_st, bl_w - 32.0f, 3);
  for (size_t li = 0; li < cap_lines.size(); ++li) {
    out_ui.text(card.x0 + 16.0f, card.y0 + 45.0f + static_cast<float>(li) * 19.5f, cap_lines[li], cap_st);
  }

  const float rev_y0 = card.y1 - 24.0f;
  if (engine_rev_pulse_ > 0.015f) {
    ui::TextStyle rst{};
    rst.size = 10.0f;
    rst.color = kColCrimsonBright;
    out_ui.text(card.x0 + 16.0f, rev_y0 + 4.0f, "REVVING ENGINE", rst);

    const float bar_x0 = card.x0 + 16.0f + ui::List::measure("REVVING ENGINE", rst) + 12.0f;
    const float bar_x1 = card.x1 - 16.0f;
    out_ui.rect(bar_x0, rev_y0 + 5.0f, bar_x1, rev_y0 + 13.0f, ui::rgba(32, 38, 50, 230), 3.0f);
    const float fill = std::clamp(engine_rev_rpm_norm(), 0.05f, 1.0f);
    out_ui.rect(bar_x0, rev_y0 + 5.0f, bar_x0 + (bar_x1 - bar_x0) * fill, rev_y0 + 13.0f, kColCrimson, 3.0f,
                kColCrimsonBright);
  } else {
    ui::TextStyle sub_st{};
    sub_st.size = 9.5f;
    sub_st.color = kColTextDim;
    out_ui.text(
        card.x0 + 16.0f, rev_y0 + 5.0f,
        fit_text_width("AUTOVISTA TOUR COMMENTARY  //  DRAG TO ORBIT  //  SCROLL TO ZOOM", sub_st, bl_w - 32.0f),
        sub_st);
  }
}

void Fm4AutovistaController::build_hud_specs_card(ui::List& out_ui, const RectF& card,
                                                  const AutovistaVehicleSpecs& specs) const {
  const float br_w = card.x1 - card.x0;
  out_ui.shadow(card.x0, card.y0, card.x1, card.y1, ui::rgba(0, 0, 0, 145), 8.0f, 8.0f);
  out_ui.rect(card.x0, card.y0, card.x1, card.y1, kColGlassTop, 8.0f, kColGlassBot);
  out_ui.frame(card.x0, card.y0, card.x1, card.y1, kColBorder, 1.0f, 8.0f);
  out_ui.rect(card.x0 + 8.0f, card.y0, card.x1 - 8.0f, card.y0 + 3.0f, kColCrimson, 1.5f);

  ui::TextStyle shdr_st{};
  shdr_st.size = 11.5f;
  shdr_st.color = kColTextHi;
  out_ui.text(card.x0 + 16.0f, card.y0 + 14.0f, "VEHICLE SPECIFICATIONS", shdr_st);

  const std::string cls_str = specs.car_class.empty() ? std::string("S") : shift::core::upper_ascii(specs.car_class);
  const float pi_x1 = card.x1 - 16.0f;
  const float pi_x0 = pi_x1 - 46.0f;
  const float cls_x0 = pi_x0 - 28.0f;
  const float badge_top = card.y0 + 9.0f;
  const float badge_bot = card.y0 + 30.0f;

  out_ui.rect(cls_x0, badge_top, pi_x0, badge_bot, class_badge_color(cls_str), 3.0f);
  out_ui.rect(pi_x0, badge_top, pi_x1, badge_bot, ui::rgba(238, 242, 248, 255), 3.0f);
  ui::TextStyle clst{};
  clst.size = 12.0f;
  clst.color = kColTextHi;
  clst.align = ui::Align::kCenter;
  out_ui.text(0.5f * (cls_x0 + pi_x0), badge_top + 4.5f, cls_str, clst);

  char pi_buf[16];
  if (specs.performance_index > 0) {
    std::snprintf(pi_buf, sizeof(pi_buf), "%d", specs.performance_index);
  } else {
    std::snprintf(pi_buf, sizeof(pi_buf), "---");
  }
  ui::TextStyle pist{};
  pist.size = 12.0f;
  pist.color = ui::rgba(14, 18, 26, 255);
  pist.align = ui::Align::kCenter;
  out_ui.text(0.5f * (pi_x0 + pi_x1), badge_top + 4.5f, pi_buf, pist);
  out_ui.line(card.x0 + 16.0f, card.y0 + 37.0f, card.x1 - 16.0f, card.y0 + 37.0f, 1.0f, kColDivider);

  const float col0_x = card.x0 + 16.0f;
  const float col_w = (br_w - 44.0f) * 0.5f;
  const float col1_x = col0_x + col_w + 12.0f;
  draw_spec_cell(out_ui, col0_x, card.y0 + 44.0f, col_w, "POWER", specs.power_label, "FACTORY SPEC");
  draw_spec_cell(out_ui, col1_x, card.y0 + 44.0f, col_w, "WEIGHT", specs.weight_label, "FACTORY SPEC");
  draw_spec_cell(out_ui, col0_x, card.y0 + 81.0f, col_w, "DRIVETRAIN", specs.drivetrain, "RWD");
  draw_spec_cell(out_ui, col1_x, card.y0 + 81.0f, col_w, "LAYOUT", specs.layout, "FRONT-MID");

  const float pan_y0 = card.y0 + 120.0f;
  ui::TextStyle pan_lbl{};
  pan_lbl.size = 9.5f;
  pan_lbl.color = kColTextDim;
  out_ui.text(card.x0 + 16.0f, pan_y0 + 7.5f, "PANELS", pan_lbl);

  const float chips_x0 = card.x0 + 76.0f;
  const float chip_gap = 8.0f;
  const float chip_w = ((card.x1 - 16.0f) - chips_x0 - 2.0f * chip_gap) / 3.0f;
  draw_panel_chip(out_ui, chips_x0, pan_y0, chip_w, chip_gap, 0, "HOOD", cur_hood_open_);
  draw_panel_chip(out_ui, chips_x0, pan_y0, chip_w, chip_gap, 1, "DOORS",
                  std::max(cur_door_left_open_, cur_door_right_open_));
  draw_panel_chip(out_ui, chips_x0, pan_y0, chip_w, chip_gap, 2, "TRUNK", cur_trunk_open_);

  const float foot_y0 = card.y1 - 28.0f;
  out_ui.rect(card.x0 + 1.0f, foot_y0, card.x1 - 1.0f, card.y1 - 1.0f, ui::rgba(6, 9, 14, 215), 6.0f);
  out_ui.line(card.x0 + 12.0f, foot_y0, card.x1 - 12.0f, foot_y0, 1.0f, kColDivider);

  constexpr std::string_view kControlsHint = "[SPACE/R] REV ENGINE  [O] OPEN ALL  [1-5 / TAB] HOTSPOTS  [F8] EXIT";
  ui::TextStyle hst{};
  hst.size = 9.5f;
  hst.color = kColTextMid;
  hst.align = ui::Align::kCenter;
  const float max_hint_w = br_w - 20.0f;
  const float measured_hint = ui::List::measure(kControlsHint, hst);
  if (measured_hint > max_hint_w && measured_hint > 1.0f) {
    hst.size = std::max(7.8f, hst.size * (max_hint_w / measured_hint));
  }
  out_ui.text(0.5f * (card.x0 + card.x1), foot_y0 + 9.0f, fit_text_width(kControlsHint, hst, max_hint_w), hst);
}

void Fm4AutovistaController::build_hud(ui::List& out_ui, uint32_t fb_w, uint32_t fb_h, const float view_proj[16],
                                       const drive::Vec3& car_pos, const drive::Quat& car_rot,
                                       const AutovistaVehicleSpecs& specs) const {
  if (fb_w == 0 || fb_h == 0) return;

  const float ui_scale = std::clamp(static_cast<float>(fb_h) / 720.0f, 1.0f, 3.0f);
  const float vw = static_cast<float>(fb_w) / ui_scale;
  const float vh = static_cast<float>(fb_h) / ui_scale;
  const size_t start_idx = out_ui.items().size();

  constexpr float kMargin = 24.0f;
  const RectF tl{kMargin, 20.0f, kMargin + std::min(510.0f, vw * 0.46f), 148.0f};
  const RectF bl{kMargin, vh - 160.0f, kMargin + std::min(560.0f, vw * 0.46f), vh - 22.0f};
  const RectF br{vw - kMargin - std::min(530.0f, vw * 0.43f), vh - 210.0f, vw - kMargin, vh - 22.0f};

  const RectF tl_guard{tl.x0 - 8.0f, tl.y0 - 8.0f, tl.x1 + 8.0f, tl.y1 + 8.0f};
  const RectF bl_guard{bl.x0 - 8.0f, bl.y0 - 8.0f, bl.x1 + 8.0f, bl.y1 + 8.0f};
  const RectF br_guard{br.x0 - 8.0f, br.y0 - 8.0f, br.x1 + 8.0f, br.y1 + 8.0f};

  project_pins(view_proj, car_pos, car_rot, fb_w, fb_h, tl_guard, bl_guard, br_guard);
  build_hud_pins(out_ui, vw);
  build_hud_header_card(out_ui, tl, ui_scale, specs);
  build_hud_commentary_card(out_ui, bl);
  build_hud_specs_card(out_ui, br, specs);
  out_ui.scale_from(start_idx, ui_scale);
}

}  // namespace carview
