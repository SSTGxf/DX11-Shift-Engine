#include "ui/car_stat_widgets.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

namespace carview {
namespace ui_widgets {

uint32_t class_badge_color_for_letter(std::string_view cls_letter) {
  if (cls_letter == "E" || cls_letter == "F") return ui::rgba(92, 168, 72, 255);
  if (cls_letter == "D") return ui::rgba(46, 178, 238, 255);
  if (cls_letter == "C") return ui::rgba(244, 196, 36, 255);
  if (cls_letter == "B") return ui::rgba(242, 118, 28, 255);
  if (cls_letter == "A") return ui::rgba(226, 44, 44, 255);
  if (cls_letter == "S1" || cls_letter == "S") return ui::rgba(146, 72, 224, 255);
  if (cls_letter == "S2") return ui::rgba(44, 102, 236, 255);
  if (cls_letter == "X" || cls_letter == "R1") return ui::rgba(72, 196, 62, 255);
  return ui::rgba(44, 102, 236, 255);
}

void draw_car_class_badge(ui::List& l, float x, float y, float h, std::string_view cls_letter, int pi,
                          bool vertical_stacked) {
  const uint32_t bg = class_badge_color_for_letter(cls_letter);
  const std::string cls_s(cls_letter.empty() ? "S1" : cls_letter);
  const std::string pi_s = std::to_string(std::clamp(pi, 100, 999));
  if (vertical_stacked) {
    const float w = h * 0.98f;
    const float half_h = h * 0.5f;
    l.rect(x, y, x + w, y + half_h, bg);
    l.rect(x, y + half_h, x + w, y + h, ui::rgba(250, 251, 253, 255));
    l.text(x + 0.5f * w, y + half_h * 0.17f, cls_s,
           ui::TextStyle{.size = half_h * 0.66f,
                         .color = ui::rgba(255, 255, 255, 255),
                         .align = ui::Align::kCenter,
                         .font = ui::Font::kE});
    l.text(x + 0.5f * w, y + half_h + half_h * 0.18f, pi_s,
           ui::TextStyle{.size = half_h * 0.62f,
                         .color = ui::rgba(20, 22, 26, 255),
                         .align = ui::Align::kCenter,
                         .font = ui::Font::kE});
    return;
  }
  const float cw = h * 1.15f;
  const float pw = h * 1.65f;
  l.rect(x, y, x + cw, y + h, bg);
  l.rect(x + cw, y, x + cw + pw, y + h, ui::rgba(250, 251, 253, 255));
  l.text(
      x + 0.5f * cw, y + h * 0.16f, cls_s,
      ui::TextStyle{
          .size = h * 0.68f, .color = ui::rgba(255, 255, 255, 255), .align = ui::Align::kCenter, .font = ui::Font::kE});
  l.text(x + cw + 0.5f * pw, y + h * 0.18f, pi_s,
         ui::TextStyle{
             .size = h * 0.64f, .color = ui::rgba(20, 22, 26, 255), .align = ui::Align::kCenter, .font = ui::Font::kE});
}

void draw_car_stat_bar(ui::List& l, float x, float y, float w, float h, std::string_view label, float base_val,
                       float preview_val, bool show_diff, float s) {
  const float val_b = std::clamp(base_val, 0.5f, 10.0f);
  const float val_p = std::clamp(preview_val, 0.5f, 10.0f);
  const float bx0 = x;
  const float bx1 = x + std::max(40.0f * s, w - 46.0f * s);
  const float by0 = y + std::max(16.0f * s, h * 0.56f);
  const float bh = std::max(6.0f * s, h * 0.22f);

  l.text(x, y, label, ui::TextStyle{.size = 13.0f * s, .color = ui::rgba(218, 224, 232, 240), .font = ui::Font::kE});

  const float u_base = std::clamp(val_b / 10.0f, 0.0f, 1.0f);
  const float u_prev = std::clamp(val_p / 10.0f, 0.0f, 1.0f);
  l.rect(bx0, by0, bx1, by0 + bh, ui::rgba(14, 18, 24, 210));
  if (!show_diff || std::fabs(val_p - val_b) < 0.02f) {
    l.rect(bx0, by0, bx0 + (bx1 - bx0) * u_base, by0 + bh, ui::rgba(255, 255, 255, 255));
  } else if (val_p > val_b) {
    l.rect(bx0, by0, bx0 + (bx1 - bx0) * u_base, by0 + bh, ui::rgba(235, 240, 248, 245));
    l.rect(bx0 + (bx1 - bx0) * u_base, by0, bx0 + (bx1 - bx0) * u_prev, by0 + bh, ui::rgba(164, 218, 48, 255));
  } else {
    l.rect(bx0, by0, bx0 + (bx1 - bx0) * u_prev, by0 + bh, ui::rgba(235, 240, 248, 245));
    l.rect(bx0 + (bx1 - bx0) * u_prev, by0, bx0 + (bx1 - bx0) * u_base, by0 + bh, ui::rgba(240, 72, 62, 255));
  }

  char vbuf[16];
  std::snprintf(vbuf, sizeof(vbuf), "%.1f", double(show_diff ? val_p : val_b));
  uint32_t vcol = ui::rgba(255, 255, 255, 255);
  if (show_diff && val_p > val_b + 0.02f) {
    vcol = ui::rgba(164, 218, 48, 255);
  } else if (show_diff && val_p < val_b - 0.02f) {
    vcol = ui::rgba(248, 86, 74, 255);
  }
  l.text(x + w, y + 8.0f * s, vbuf,
         ui::TextStyle{.size = 19.0f * s, .color = vcol, .align = ui::Align::kRight, .font = ui::Font::kE});
}

void draw_car_stat_block_5(ui::List& l, float x, float y, float w, float row_step,
                           const std::array<float, 5>& base_stats, const std::array<float, 5>& preview_stats,
                           bool show_diff, float s) {
  static constexpr std::array<const char*, 5> kLabels = {"SPEED", "HANDLING", "ACCELERATION", "LAUNCH", "BRAKING"};
  for (size_t i = 0; i < 5u; ++i) {
    draw_car_stat_bar(l, x, y + float(i) * row_step, w, row_step * 0.82f, kLabels[i], base_stats[i], preview_stats[i],
                      show_diff, s);
  }
}

}  // namespace ui_widgets
}  // namespace carview
