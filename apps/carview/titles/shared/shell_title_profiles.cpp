#include "titles/shared/shell_title_profiles.h"

#include <string>

#include "shift/core/string_utils.h"
#include "ui.h"

namespace carview::shell_titles {

using shift::core::lower_ascii;
using shift::core::upper_ascii;

bool title_uses_horizon_pi_scale(std::string_view game_id) {
  const std::string id = lower_ascii(game_id);
  return id == "fh1" || id == "fh2";
}

ShellTitleProfile resolve_shell_title_profile(std::string_view game_id, std::string_view badge) {
  const std::string id = lower_ascii(game_id);
  const std::string bd = upper_ascii(badge);
  ShellTitleProfile p{};
  p.is_horizon_pi_scale = (id == "fh1" || id == "fh2");
  p.is_horizon_festival = (id == "fh2" || bd == "FH2");
  p.is_motorsport_v4 = (id == "fm4" || bd == "FM4");

  if (p.is_horizon_festival) {
    p.accent_color = ui::rgba(246, 152, 24, 255);
  } else if (p.is_motorsport_v4) {
    p.accent_color = ui::rgba(198, 28, 42, 255);
  } else if (id == "fm3" || bd == "FM3") {
    p.accent_color = ui::rgba(220, 44, 40, 255);
  } else {
    p.accent_color = ui::rgba(44, 206, 252, 255);
  }

  p.secondary_color = p.is_motorsport_v4 ? ui::rgba(166, 184, 206, 255) : ui::rgba(164, 182, 204, 235);
  p.card_bg_top = p.is_motorsport_v4 ? ui::rgba(16, 21, 30, 232) : ui::rgba(13, 18, 28, 224);
  p.card_bg_bottom = p.is_motorsport_v4 ? ui::rgba(11, 15, 23, 242) : ui::rgba(9, 13, 21, 236);
  p.card_border = p.is_motorsport_v4 ? ui::fade(p.secondary_color, 0.30) : ui::rgba(255, 255, 255, 32);
  return p;
}

}  // namespace carview::shell_titles
