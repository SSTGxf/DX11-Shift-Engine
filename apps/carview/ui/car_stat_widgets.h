// Shared Forza-style car class/PI badge and 5-stat delta bar widgets
// extracted from FH1's hub_scene.cpp for reuse across FH1 and FH2 UIs.
#pragma once

#include <array>
#include <cstdint>
#include <string_view>

#include "ui.h"

namespace carview {
namespace ui_widgets {

// Returns Forza class badge background color for a class letter ("D", "C", "B", "A", "S1", "S2", "X", "R1"..).
uint32_t class_badge_color_for_letter(std::string_view cls_letter);

// Draws a Forza class/PI badge either horizontally ([S2][956]) or vertically stacked ([D]/[486]).
void draw_car_class_badge(ui::List& l, float x, float y, float h, std::string_view cls_letter, int pi,
                          bool vertical_stacked = false);

// Draws a single 0..10 car performance stat bar with optional green/red preview delta.
void draw_car_stat_bar(ui::List& l, float x, float y, float w, float h, std::string_view label, float base_val,
                       float preview_val, bool show_diff, float s = 1.0f);

// Draws the 5 standard car performance stat bars (SPEED, HANDLING, ACCELERATION, LAUNCH, BRAKING).
void draw_car_stat_block_5(ui::List& l, float x, float y, float w, float row_step,
                           const std::array<float, 5>& base_stats, const std::array<float, 5>& preview_stats,
                           bool show_diff, float s = 1.0f);

}  // namespace ui_widgets
}  // namespace carview
