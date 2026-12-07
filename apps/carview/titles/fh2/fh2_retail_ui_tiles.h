#pragma once

#include <array>
#include <string>

#include "games/fh2/fh2_profile_export.h"
#include "hud_scene.h"
#include "scene_screen.h"
#include "titles/fh2/fh2_retail_ui.h"
#include "ui.h"

namespace carview {

// Maps a Southern Europe world coordinate (wx, wz) to its nearest Horizon Festival hub name.
std::string fh2_nearest_hub_name(double wx, double wz);

// Resolves the Anthem PlayerBar wristband texture path in Textures.zip for `driver_level`.
std::string fh2_wristband_pb_texture(int driver_level);

// Populates Fh2RetailMenuContext car PI/class/year, driver level, wristband, player name,
// completion percentage, and nearest hub from an imported retail profile mirror.
void apply_fh2_mirror_to_menu_ctx(const shift::games::fh2::Fh2RetailProfileMirror& mirror, bool has_mirror,
                                  int car_year, double player_x, double player_z, Fh2RetailMenuContext& ctx);

// Configures HOME tab retail .xds artwork, hides non-retail subtitles, and positions
// selection chrome across Grid_Menu_01 tiles in Anth_925_PAUSE_MENU_FIRSTPASS.
void bind_fh2_pause_home_tiles(SceneScreen& sc, int gm1, int active_tab, int sel_tile, const Fh2RetailMenuContext& ctx);

// Draws retail HOME pause overlays on top of Grid_Menu_01 (bottom orange selection bar,
// OVERALL COMPLETION circular progress ring, BARN FINDS icon + counter, PHOTO MODE icon,
// and PROGRESS tab notification dot).
void draw_fh2_pause_home_overlays(ui::List& out_ui, const SceneDraw& sd, const SceneFrame& f, int gm1, int tc,
                                  int active_tab, int sel_tile, int pending_ws, const Fh2RetailMenuContext& ctx);

// Returns calibrated default H_MAP framing (center_u, center_v, half_u, half_v) matching retail.
std::array<float, 4> fh2_default_map_framing(float state_zoom, float pan_u, float pan_v);

// Renders the Anthem.nav road network, nearby hub race icons, and retail player level/name
// badge (`35 User`) onto the H_MAP viewport.
void draw_fh2_map_roads_and_player(ui::List& out_ui, const Fh2RetailMenuContext& ctx, float vis_u0, float vis_v0,
                                   float vis_u1, float vis_v1, float fw, float fh, float sc_val);

// Returns the 256-entry Xbox 360 map gamma lift LUT for H_MAP satellite tiles.
const std::array<uint8_t, 256>& fh2_map_gamma_lut();

// Hides stray Anark redline/shift-glow sprites under RPM_ANALOG when below redline,
// and binds needle swooshes only during high-RPM rapid transients.
void clean_fh2_gauge_redline_nodes(SceneScreen& sc, int rpm_root, int needle, double rpm, double redline_rpm,
                                   double rpm_rate);

// Projects local minimap (right_m, fwd_m) with retail 3D tilted radar perspective.
void fh2_minimap_project_persp(double local_r, double local_f, double range_m, float half_sz, float& out_x,
                               float& out_y);

// Draws retail HUD minimap hub/event icons, crisp white player arrow, and proximity event
// entry prompt (`SISTERON / CITADEL CIRCUIT / (X) Enter Race`) when parked at an event.
void draw_fh2_hud_minimap_overlays(ui::List& out_ui, const Fh2RetailHudInput& in, float cx, float cy, float rad,
                                   double range_m, float fw, float fh, float sc_val);

}  // namespace carview
