// ForzaTech UI4 asset codecs & per-title scene heuristics.
// Isolates fh1data/{xds,vfont,ui_scene} and title-specific Anark stem scoring
// outside apps/carview/ui/ so the shared UI4 runtime remains title-agnostic.
#pragma once

#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "ui/ui4_gpu_bridge.h"

namespace carview {

bool decode_forzatech_xds_base(std::span<const uint8_t> raw, uint32_t& out_w, uint32_t& out_h,
                               std::vector<uint8_t>& out_rgba);

void parse_forzatech_loading_tips_xml(std::string_view xml, std::vector<std::pair<std::string, std::string>>& out);

int score_forzatech_ui4_scene(std::string_view stem, std::string_view game_id, MultiGameUiScreen screen);

bool title_uses_satellite_world_map_overlay(std::string_view game_id);

}  // namespace carview
