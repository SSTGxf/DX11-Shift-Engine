// Native Anark UI4 HUD controllers for FH2 Slice 6 freeroam activities:
// Speed Trap & Speed Zone (947_HUD/SpeedCamera), Bonus Board Smash (947_HUD/CombinedNotification),
// Auto-Save (947_HUD/AutosaveIcon), and Head-to-Head (947_HUD/RaceEncounter + H_RACE_ENCOUNTER /
// H_POST_RACE_ENCOUNTER). 100% disc .fbf/.bsg/.bgf driven — zero hand-built fallback rectangles.
#pragma once

#include <cstdint>
#include <string>
#include <string_view>

#include "ui.h"

namespace shift::catalog {
class StringTableResolver;
}
namespace shift::games::fh2 {
class Fh2OpenWorldSession;
}

namespace carview {

class Fh2HeadToHeadDuel;

struct Fh2Slice6HudState {
  // Speed Trap / Speed Zone (947_HUD SpeedCamera)
  bool speed_camera_active = false;
  bool speed_camera_is_zone = false;
  bool speed_camera_live_zone = false;
  bool speed_camera_new_pb = false;
  double speed_camera_kmh = 0.0;
  double speed_camera_best_kmh = 0.0;
  float speed_camera_elapsed_s = 0.0f;
  float speed_camera_alpha = 1.0f;
  int64_t speed_camera_reward_cr = 100;
  std::string speed_camera_name;

  // Bonus Board Smash / Barn Find (947_HUD CombinedNotification)
  bool board_toast_active = false;
  bool board_toast_is_barn = false;
  float board_toast_alpha = 1.0f;
  std::string board_toast_title;
  std::string board_toast_detail;

  // Head-to-Head Challenge (947_HUD RaceEncounter + H_RACE_ENCOUNTER / H_POST_RACE_ENCOUNTER)
  bool h2h_active = false;
  bool h2h_finished = false;
  bool h2h_player_won = false;
  bool h2h_leading = true;
  double h2h_dist_remaining_m = 0.0;
  double h2h_total_distance_m = 0.0;
  double h2h_elapsed_s = 0.0;
  int64_t h2h_stake_cr = 5000;
  std::string h2h_rival_name;
  std::string h2h_rival_make;
  std::string h2h_rival_car;
  std::string h2h_rival_class;
  int h2h_rival_pi = 800;

  // Auto-Save Indicator (947_HUD AutosaveIcon)
  bool saving_active = false;
  float saving_alpha = 1.0f;
  double saving_anim_time_s = 0.0;

  // Common HUD context
  bool metric_units = false;
  float dt_sec = 1.0f / 60.0f;
  const shift::catalog::StringTableResolver* loc = nullptr;
};

struct Fh2Slice6HudSources {
  const shift::games::fh2::Fh2OpenWorldSession* session = nullptr;
  const Fh2HeadToHeadDuel* h2h = nullptr;
  const shift::catalog::StringTableResolver* loc = nullptr;
  bool allow_activity_hud = true;
  bool metric_units = false;
  float dt_sec = 1.0f / 60.0f;
  float speed_banner_timer_s = 0.0f;
  double speed_banner_kmh = 0.0;
  double speed_banner_best_kmh = 0.0;
  bool speed_banner_pb = false;
  bool speed_banner_is_zone = false;
  std::string_view speed_banner_name;
  bool allow_board_toast = true;
  float board_toast_timer_s = 0.0f;
  std::string_view board_toast_title;
  std::string_view board_toast_detail;
  bool saving_active = false;
  float saving_alpha = 0.0f;
  double saving_anim_time_s = 0.0;
};

// Builds Fh2Slice6HudState from director sources and renders active Slice 6 native scenes.
bool render_fh2_slice6_hud_from_sources(const Fh2Slice6HudSources& src, uint32_t fb_w, uint32_t fb_h, ui::List& out_ui);

// Renders active Slice 6 native Anark UI4 HUD scenes into out_ui.
// Returns true if at least one native scene widget drew this frame.
bool render_fh2_slice6_hud_scenes(const Fh2Slice6HudState& st, uint32_t fb_w, uint32_t fb_h, ui::List& out_ui);

// Renders only the native 947_HUD/AutosaveIcon indicator (usable over non-HUD screens).
bool render_fh2_native_autosave_icon(double anim_time_s, float alpha, float dt_sec, uint32_t fb_w, uint32_t fb_h,
                                     ui::List& out_ui, const shift::catalog::StringTableResolver* loc = nullptr);

}  // namespace carview
