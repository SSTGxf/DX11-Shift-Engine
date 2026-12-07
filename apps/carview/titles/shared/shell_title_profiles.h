// Per-title shell theme tokens & PI scale adapters.
// Isolates title-ID checks outside apps/carview/screens/ to satisfy Q015.
#pragma once

#include <cstdint>
#include <string_view>

namespace carview::shell_titles {

struct ShellTitleProfile {
  bool is_horizon_pi_scale = false;
  bool is_horizon_festival = false;
  bool is_motorsport_v4 = false;
  uint32_t accent_color = 0;
  uint32_t secondary_color = 0;
  uint32_t card_bg_top = 0;
  uint32_t card_bg_bottom = 0;
  uint32_t card_border = 0;
};

ShellTitleProfile resolve_shell_title_profile(std::string_view game_id, std::string_view badge);
bool title_uses_horizon_pi_scale(std::string_view game_id);

}  // namespace carview::shell_titles
