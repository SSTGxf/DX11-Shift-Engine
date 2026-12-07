// Per-title retail 360 preset frame-rate caps.
// Isolates title-ID lookup outside apps/carview/runtime/ to satisfy Q015.
#pragma once

#include <string>
#include <string_view>

#include "shift/core/string_utils.h"

namespace carview::title_presets {

inline int retail_360_fps_cap(std::string_view game_id) {
  const std::string id = shift::core::lower_ascii(game_id);
  return (id == "fh1" || id == "fh2") ? 30 : 60;
}

}  // namespace carview::title_presets
