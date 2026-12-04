// Unified Circuit & Open-World Minimap HUD Renderer (UI-16):
// Renders a normalized track ribbon from any race::IRacingLineProvider (FM3 MLPDataStart
// or FH1/FH2 OWTM), optional pit-lane spline, start/finish checkered marker, sector ticks,
// and live player + rival markers directly onto carview's GPU ui::List.
#pragma once

#include <cstdint>
#include <span>
#include <string_view>

#include "race/racing_line_provider.h"
#include "ui.h"

namespace carview {

struct MinimapCarMarker {
  double world_x = 0.0;
  double world_z = 0.0;
  double heading_rad = 0.0;
  uint32_t color_rgba = 0xFFFFFFFFu;
  bool is_player = false;
};

void draw_circuit_minimap(const race::IRacingLineProvider& line, std::span<const MinimapCarMarker> cars,
                          std::string_view title, float x, float y, float w, float h, ui::List& out);

}  // namespace carview
