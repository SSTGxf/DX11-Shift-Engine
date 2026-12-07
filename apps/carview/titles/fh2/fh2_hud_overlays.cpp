#include "titles/fh2/fh2_hud_overlays.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "drive/motorsport_sim.h"
#include "drive/vehicle.h"
#include "minimap_hud.h"
#include "race/race_director.h"
#include "race/racing_line_provider.h"
#include "renderer.h"
#include "runtime/session_post.h"
#include "titles/fh2/fh2_world_fx.h"

namespace carview {
namespace {

bool draw_fh2_native_driving_hud(const SessionHudParams& p, const Fh2RetailMenuContext* fh2_menu_ctx,
                                 ui::List& out_ui) {
  const HudModeOverlay& mo = *p.mode_overlay;
  Fh2RetailHudInput hin{};
  hin.speed_kmh = std::fabs(p.vehicle->speed()) * 3.6;
  hin.rpm = p.vehicle->rpm();
  hin.rpm_rate = mo.rpm_rate;
  hin.redline_rpm = p.vehicle->params().redline_rpm;
  hin.gear = p.vehicle->gear();
  hin.metric_units = p.metric_units;
  hin.abs_enabled = mo.abs_enabled;
  hin.tcs_enabled = mo.tcs_enabled;
  hin.stm_enabled = mo.stm_enabled;
  hin.abs_active = mo.abs_active;
  hin.tcs_active = mo.tcs_active;
  hin.stm_active = mo.stm_active;
  hin.sim_time = p.vehicle->time();

  if (p.player_prog && p.total_cars > 1u) {
    hin.in_race = true;
    hin.circuit = (p.minimap_line != nullptr && p.minimap_line->is_closed_circuit());
    hin.place = int(p.player_prog->position);
    hin.total_cars = int(p.total_cars);
    hin.lap = int(p.player_prog->lap);
    hin.total_laps = hin.circuit ? 3 : 1;
    hin.progress_01 = (p.minimap_line && p.minimap_line->lap_length_m() > 1.0)
                          ? std::clamp(p.player_prog->lap_distance_m / p.minimap_line->lap_length_m(), 0.0, 1.0)
                          : 0.0;
    hin.race_clock_s = p.vehicle->time();
    hin.current_lap_s = p.player_prog->current_lap_s;
    hin.last_lap_s = mo.last_lap_s;
    hin.best_lap_s = p.player_prog->best_lap_s;
    if (fh2_menu_ctx) hin.standings = fh2_menu_ctx->grid_rows;
  }

  hin.in_countdown = mo.in_countdown;
  hin.countdown_remaining_s = mo.countdown_remaining_s;
  hin.countdown_digit = mo.countdown_digit;
  hin.show_skill_chain = mo.show_skill_chain;
  hin.skill_points = int(mo.skill_chain_points);
  hin.skill_mult = mo.skill_chain_mult;
  hin.skill_timer_01 = mo.skill_chain_timer_01;
  hin.skill_label = mo.skill_chain_label;
  hin.skill_song_active = mo.skill_chain_song_active;
  hin.speed_trap_flash_alpha = mo.speed_trap_flash_alpha;
  if (mo.show_speed_trap_banner) {
    hin.show_speed_trap = true;
    hin.speed_trap_kmh = mo.speed_trap_kmh;
    hin.speed_trap_pb = mo.speed_trap_pb;
    hin.speed_trap_name = mo.speed_trap_detail;
  }
  if (mo.show_board_toast && !mo.board_toast_title.empty()) {
    hin.show_notification = true;
    hin.notify_title = mo.board_toast_title;
    hin.notify_detail = mo.board_toast_detail;
    hin.notify_is_board = (mo.board_toast_title.find("BOARD") != std::string::npos);
    hin.notify_is_barn = (mo.board_toast_title.find("BARN") != std::string::npos);
  }
  hin.show_skill_banked = mo.show_skill_banked_toast;
  hin.skill_banked_title = mo.skill_banked_title;
  hin.skill_banked_detail = mo.skill_banked_detail;
  hin.skill_banked_alpha = mo.skill_banked_alpha;
  hin.show_fast_travel = mo.show_fast_travel_banner;
  hin.fast_travel_title = mo.fast_travel_title;
  hin.fast_travel_detail = mo.fast_travel_detail;
  hin.fast_travel_alpha = mo.fast_travel_alpha;
  hin.show_radio_toast = mo.show_radio_toast;
  hin.radio_station = mo.radio_station;
  hin.radio_track = mo.radio_track;
  hin.radio_toast_alpha = mo.radio_toast_alpha;
  hin.vo_subtitle = std::string(p.vo_subtitle);
  hin.show_mode_banner = mo.show_banner;
  hin.mode_banner_top_right = mo.banner_top_right;
  hin.mode_banner_title = mo.banner_title;
  hin.mode_banner_detail = mo.banner_detail;
  hin.mode_banner_progress = mo.banner_progress;
  hin.mode_banner_accent = mo.banner_accent;
  hin.show_mirror_bezel = mo.show_mirror;
  hin.has_view_proj = mo.has_view_proj;
  hin.view_proj = mo.view_proj;
  hin.camera_eye = mo.camera_eye;
  hin.drivatars.reserve(mo.drivatar_tags.size());
  for (const auto& t : mo.drivatar_tags) {
    hin.drivatars.push_back(Fh2RetailNameTag{t.position, t.name, t.car_class, t.pi});
  }
  hin.minimap_line = p.minimap_line;
  if (fh2_menu_ctx) {
    hin.loc = fh2_menu_ctx->loc;
    hin.vfs = fh2_menu_ctx->vfs;
    hin.lang = fh2_menu_ctx->lang;
    hin.nav_roads = fh2_menu_ctx->nav_roads;
    hin.gps_route = fh2_menu_ctx->gps_route;
  }
  hin.minimap_cars.reserve(p.minimap_cars.size());
  for (const auto& mc : p.minimap_cars) {
    hin.minimap_cars.push_back(
        Fh2RetailMinimapCar{mc.world_x, mc.world_z, mc.heading_rad, mc.is_player, mc.color_rgba});
  }
  const drive::Vec3 vp = p.vehicle->position();
  hin.player_x = vp.x;
  hin.player_z = vp.z;
  hin.player_heading_rad = p.minimap_cars.empty() ? 0.0 : p.minimap_cars[0].heading_rad;

  if (!draw_fh2_retail_hud(out_ui, hin, p.fb_w, p.fb_h)) return false;
  if (p.tel_page != TelemetryPage::kOff) {
    const float ui_scale = std::clamp(float(p.fb_h) / 720.0f, 1.0f, 3.0f);
    const float vw = float(p.fb_w) / ui_scale;
    const float vh = float(p.fb_h) / ui_scale;
    const float pad = 14.0f;
    const size_t tel_start = out_ui.items().size();
    const float tw = std::clamp(vw * 0.30f, 236.0f, 290.0f);
    const float th = 164.0f;
    const float ty = std::max(pad + 64.0f, vh - pad - 180.0f - th);
    draw_motorsport_telemetry_hud(p.tel_page, *p.vehicle, *p.consumables, pad, ty, tw, th, out_ui);
    out_ui.scale_from(tel_start, ui_scale);
  }
  return true;
}

void draw_fh2_drivatar_tags(const SessionHudParams& p, float vw, float vh, ui::List& out_ui) {
  const HudModeOverlay& mo = *p.mode_overlay;
  if (!mo.has_view_proj || mo.drivatar_tags.empty()) return;

  struct ProjectedPill {
    float sx = 0.0f;
    float sy = 0.0f;
    float dist = 0.0f;
    float alpha = 1.0f;
    const DrivatarHudTag* tag = nullptr;
  };
  std::vector<ProjectedPill> pills;
  pills.reserve(mo.drivatar_tags.size());
  const auto& vp = mo.view_proj;
  const auto& eye = mo.camera_eye;

  for (const auto& tag : mo.drivatar_tags) {
    const float wx = tag.position[0];
    const float wy = tag.position[1] + 2.15f;
    const float wz = tag.position[2];
    const float dist =
        std::sqrt((wx - eye[0]) * (wx - eye[0]) + (wy - eye[1]) * (wy - eye[1]) + (wz - eye[2]) * (wz - eye[2]));
    if (dist < 12.0f || dist > 175.0f) continue;

    const float cx = vp[0] * wx + vp[4] * wy + vp[8] * wz + vp[12];
    const float cy = vp[1] * wx + vp[5] * wy + vp[9] * wz + vp[13];
    const float cz = vp[2] * wx + vp[6] * wy + vp[10] * wz + vp[14];
    const float cw = vp[3] * wx + vp[7] * wy + vp[11] * wz + vp[15];
    if (cw <= 0.1f) continue;

    const float ndc_x = cx / cw;
    const float ndc_y = cy / cw;
    const float ndc_z = cz / cw;
    if (!std::isfinite(ndc_x) || !std::isfinite(ndc_y) || !std::isfinite(ndc_z)) continue;
    if (ndc_z < 0.0f || ndc_z > 1.0f || ndc_x < -1.02f || ndc_x > 1.02f || ndc_y < -1.02f || ndc_y > 1.02f) continue;

    const float sx = (ndc_x * 0.5f + 0.5f) * vw;
    const float sy = (ndc_y * 0.5f + 0.5f) * vh;
    if (sx < 32.0f || sx > vw - 32.0f || sy < 72.0f || sy > vh - 32.0f) continue;

    const float alpha = (dist <= 110.0f) ? 1.0f : std::clamp((175.0f - dist) / (175.0f - 110.0f), 0.0f, 1.0f);
    if (alpha > 0.03f) pills.push_back(ProjectedPill{sx, sy, dist, alpha, &tag});
  }

  std::sort(pills.begin(), pills.end(), [](const ProjectedPill& a, const ProjectedPill& b) { return a.dist > b.dist; });

  for (const auto& pill : pills) {
    const auto& tag = *pill.tag;
    const uint8_t tx_a = uint8_t(std::clamp(pill.alpha * 248.0f, 0.0f, 255.0f));
    ui::TextStyle name_st{};
    name_st.font = ui::Font::kB;
    name_st.size = 9.2f;
    name_st.color = ui::rgba(246, 248, 252, tx_a);

    ui::TextStyle cls_st{};
    cls_st.font = ui::Font::kE;
    cls_st.size = 8.0f;
    cls_st.color = ui::rgba(255, 255, 255, tx_a);
    cls_st.align = ui::Align::kCenter;

    char pi_buf[16];
    std::snprintf(pi_buf, sizeof(pi_buf), "%d", tag.pi);
    ui::TextStyle pi_st{};
    pi_st.font = ui::Font::kB;
    pi_st.size = 8.2f;
    pi_st.color = ui::rgba(196, 208, 224, uint8_t(std::clamp(pill.alpha * 198.0f, 0.0f, 255.0f)));

    const float cls_w = (tag.car_class.size() > 1u) ? 20.0f : 16.0f;
    const float name_w = ui::List::measure(tag.name, name_st);
    const float pi_w = ui::List::measure(pi_buf, pi_st);
    const float pill_w = 5.0f + cls_w + 6.0f + name_w + 6.0f + pi_w + 7.0f;
    const float x0 = std::clamp(pill.sx - 0.5f * pill_w, 8.0f, vw - pill_w - 8.0f);
    const float y1 = pill.sy - 6.0f;
    const float y0 = y1 - 20.0f;
    const float tip_x = std::clamp(pill.sx, x0 + 8.0f, x0 + pill_w - 8.0f);

    out_ui.shadow(x0, y0, x0 + pill_w, y1, ui::rgba(0, 0, 0, uint8_t(pill.alpha * 110.0f)), 4.0f, 6.0f);
    out_ui.rect(x0, y0, x0 + pill_w, y1, ui::rgba(12, 16, 24, uint8_t(std::clamp(pill.alpha * 204.0f, 0.0f, 255.0f))),
                4.0f);
    out_ui.frame(x0, y0, x0 + pill_w, y1,
                 ui::rgba(255, 255, 255, uint8_t(std::clamp(pill.alpha * 54.0f, 0.0f, 255.0f))), 1.0f, 4.0f);
    out_ui.rect(x0 + 3.0f, y0 + 2.5f, x0 + 3.0f + cls_w, y1 - 2.5f,
                fh2_class_badge_color(tag.car_class, uint8_t(std::clamp(pill.alpha * 242.0f, 0.0f, 255.0f))), 2.5f);
    out_ui.text(x0 + 3.0f + 0.5f * cls_w, y0 + 6.0f, tag.car_class, cls_st);
    out_ui.text(x0 + 9.0f + cls_w, y0 + 5.2f, tag.name, name_st);
    out_ui.text(x0 + 15.0f + cls_w + name_w, y0 + 5.8f, pi_buf, pi_st);

    const uint32_t tick_col = ui::rgba(246, 152, 24, uint8_t(pill.alpha * 220.0f));
    out_ui.line(tip_x - 4.0f, y1 + 0.5f, tip_x, y1 + 5.0f, 1.5f, tick_col);
    out_ui.line(tip_x + 4.0f, y1 + 0.5f, tip_x, y1 + 5.0f, 1.5f, tick_col);
  }
}

void draw_centered_toast_box(float vw, float& next_y, float alpha, const std::string& title, const std::string& detail,
                             uint32_t accent, bool top_bottom_bars, ui::Font detail_font, float title_size, float min_w,
                             float max_w, ui::List& out_ui) {
  const float a = std::clamp(alpha, 0.0f, 1.0f);
  ui::TextStyle t_st{};
  t_st.font = ui::Font::kE;
  t_st.size = title_size;
  t_st.color = ui::rgba(255, 252, 242, uint8_t(a * 255.0f));
  t_st.align = ui::Align::kCenter;
  while (t_st.size > 9.0f && ui::List::measure(title, t_st) > max_w - 36.0f) t_st.size -= 0.5f;

  ui::TextStyle d_st{};
  d_st.font = detail_font;
  d_st.size = 9.2f;
  d_st.color = ui::rgba(220, 232, 246, uint8_t(a * 240.0f));
  d_st.align = ui::Align::kCenter;

  const float text_w = std::max(ui::List::measure(title, t_st), ui::List::measure(detail, d_st));
  const float bw = std::clamp(text_w + 46.0f, min_w, max_w);
  const float bh = detail.empty() ? 33.0f : 46.0f;
  const float bx = 0.5f * (vw - bw);
  const float by = next_y;

  out_ui.shadow(bx, by, bx + bw, by + bh, ui::rgba(0, 0, 0, uint8_t(a * 145.0f)), 6.0f, 11.0f);
  out_ui.rect(bx, by, bx + bw, by + bh, ui::rgba(14, 18, 26, uint8_t(a * 232.0f)), 6.0f);
  if (top_bottom_bars) {
    out_ui.rect(bx, by, bx + bw, by + 3.0f, accent, 2.0f);
    out_ui.rect(bx, by + bh - 3.0f, bx + bw, by + bh, accent, 2.0f);
  } else {
    out_ui.rect(bx, by, bx + 5.0f, by + bh, accent, 2.0f);
    out_ui.rect(bx + bw - 5.0f, by, bx + bw, by + bh, accent, 2.0f);
  }
  out_ui.text(bx + 0.5f * bw, by + 8.5f, title, t_st);
  if (!detail.empty()) out_ui.text(bx + 0.5f * bw, by + 26.0f, detail, d_st);
  next_y = by + bh + 8.0f;
}

void draw_fh2_center_toasts(const SessionHudParams& p, float vw, float vh, float& next_toast_y, ui::List& out_ui) {
  const HudModeOverlay& mo = *p.mode_overlay;

  if (mo.speed_trap_flash_alpha > 0.005f) {
    const float fa = std::clamp(mo.speed_trap_flash_alpha, 0.0f, 1.0f);
    const uint8_t veil_a = uint8_t(std::clamp(fa * fa * 64.0f, 0.0f, 255.0f));
    if (veil_a > 0) out_ui.rect(0.0f, 0.0f, vw, vh, ui::rgba(255, 255, 255, veil_a), 0.0f);
    out_ui.frame(0.0f, 0.0f, vw, vh, ui::rgba(255, 255, 255, uint8_t(std::clamp(fa * 224.0f, 0.0f, 255.0f))), 18.0f,
                 0.0f);
    out_ui.frame(18.0f, 18.0f, vw - 18.0f, vh - 18.0f,
                 ui::rgba(255, 250, 236, uint8_t(std::clamp(fa * 116.0f, 0.0f, 255.0f))), 12.0f, 0.0f);
  }

  if (mo.show_skill_chain && mo.skill_chain_points > 0) {
    const std::string skill_tag = mo.skill_chain_label.empty() ? std::string("SKILL CHAIN") : mo.skill_chain_label;
    char mult_buf[24];
    std::snprintf(mult_buf, sizeof(mult_buf), "%.1f", double(std::max(1.0f, mo.skill_chain_mult)));
    const std::string counter_text = format_comma_int(int(mo.skill_chain_points)) + "  x  " + mult_buf;
    const std::string top_label = mo.skill_chain_song_active ? (skill_tag + "  [SKILL SONG 2X]") : skill_tag;

    ui::TextStyle tag_st{};
    tag_st.font = ui::Font::kD;
    tag_st.size = 9.5f;
    tag_st.color = mo.skill_chain_song_active ? ui::rgba(255, 168, 224, 252) : ui::rgba(255, 222, 128, 250);
    tag_st.align = ui::Align::kCenter;

    ui::TextStyle num_glow_st{};
    num_glow_st.font = ui::Font::kE;
    num_glow_st.size = 16.5f;
    num_glow_st.color = ui::rgba(250, 162, 22, 118);
    num_glow_st.align = ui::Align::kCenter;
    ui::TextStyle num_st = num_glow_st;
    num_st.color = ui::rgba(255, 252, 240, 255);

    const float text_w = std::max(ui::List::measure(top_label, tag_st), ui::List::measure(counter_text, num_st));
    const float sw = std::clamp(text_w + 54.0f, 228.0f, std::min(360.0f, vw - 40.0f));
    const float sh = 54.0f;
    const float sx = 0.5f * (vw - sw);
    const float sy =
        mo.show_mirror ? std::max(92.0f, next_toast_y - 4.0f) : (mo.show_speed_trap_banner ? next_toast_y : 14.0f);
    const uint32_t chain_acc = mo.skill_chain_song_active ? ui::rgba(255, 86, 178, 255) : ui::rgba(252, 186, 28, 255);

    out_ui.shadow(sx, sy, sx + sw, sy + sh, ui::rgba(0, 0, 0, 155), 6.0f, 12.0f);
    out_ui.rect(sx, sy, sx + sw, sy + sh, ui::rgba(14, 17, 24, 228), 6.0f);
    out_ui.frame(sx, sy, sx + sw, sy + sh, ui::rgba(252, 192, 42, 168), 1.25f, 6.0f);
    out_ui.rect(sx + 2.0f, sy, sx + sw - 2.0f, sy + 3.0f, chain_acc, 2.0f);
    out_ui.text(sx + 0.5f * sw, sy + 7.0f, top_label, tag_st);
    out_ui.text(sx + 0.5f * sw, sy + 21.5f, counter_text, num_glow_st);
    out_ui.text(sx + 0.5f * sw, sy + 20.5f, counter_text, num_st);

    const float bar_x0 = sx + 14.0f;
    const float bar_x1 = sx + sw - 14.0f;
    const float t01 = std::clamp(mo.skill_chain_timer_01, 0.0f, 1.0f);
    out_ui.rect(bar_x0, sy + sh - 9.0f, bar_x1, sy + sh - 4.0f, ui::rgba(44, 50, 64, 212), 2.0f);
    if (t01 > 0.01f)
      out_ui.rect(bar_x0, sy + sh - 9.0f, bar_x0 + (bar_x1 - bar_x0) * t01, sy + sh - 4.0f, chain_acc, 2.0f);
    next_toast_y = std::max(next_toast_y, sy + sh + 8.0f);
  }

  if (mo.show_speed_trap_banner && !mo.speed_trap_title.empty()) {
    const uint8_t a = uint8_t(std::clamp(mo.speed_trap_alpha, 0.0f, 1.0f) * 255.0f);
    draw_centered_toast_box(vw, next_toast_y, mo.speed_trap_alpha, mo.speed_trap_title, mo.speed_trap_detail,
                            ui::rgba(248, 162, 24, a), true, ui::Font::kB, 13.0f, 360.0f, std::min(620.0f, vw - 40.0f),
                            out_ui);
  }
  if (mo.show_board_toast && !mo.board_toast_title.empty()) {
    const uint8_t a = uint8_t(std::clamp(mo.board_toast_alpha, 0.0f, 1.0f) * 255.0f);
    draw_centered_toast_box(vw, next_toast_y, mo.board_toast_alpha, mo.board_toast_title, mo.board_toast_detail,
                            ui::rgba(250, 194, 34, a), false, ui::Font::kB, 12.5f, 320.0f, std::min(540.0f, vw - 40.0f),
                            out_ui);
  }
  if (mo.show_skill_banked_toast && !mo.skill_banked_title.empty()) {
    const uint8_t a = uint8_t(std::clamp(mo.skill_banked_alpha, 0.0f, 1.0f) * 255.0f);
    draw_centered_toast_box(vw, next_toast_y, mo.skill_banked_alpha, mo.skill_banked_title, mo.skill_banked_detail,
                            ui::rgba(252, 188, 32, a), true, ui::Font::kB, 12.5f, 300.0f, std::min(520.0f, vw - 40.0f),
                            out_ui);
  }
  if (mo.show_fast_travel_banner && !mo.fast_travel_title.empty()) {
    const uint8_t a = uint8_t(std::clamp(mo.fast_travel_alpha, 0.0f, 1.0f) * 255.0f);
    draw_centered_toast_box(vw, next_toast_y, mo.fast_travel_alpha, mo.fast_travel_title, mo.fast_travel_detail,
                            ui::rgba(246, 152, 24, a), false, ui::Font::kD, 13.0f, 320.0f, std::min(540.0f, vw - 40.0f),
                            out_ui);
  }
}

}  // namespace

TitleHudHooks make_fh2_hud_hooks(const Fh2RetailMenuContext* fh2_menu_ctx) {
  TitleHudHooks hooks{};
  hooks.try_draw_overlay_screen = [fh2_menu_ctx](MultiGameUiScreen screen, const SessionHudParams& p,
                                                 ui::List& out_ui) -> bool {
    if (!fh2_menu_ctx || !p.ui4_host || !p.renderer || !p.ui_bridge || !p.ui_vm) return false;
    return draw_fh2_retail_overlay_screen(screen, p.renderer, *p.ui_bridge, *p.ui4_host, *p.ui_vm, *fh2_menu_ctx,
                                          p.fb_w, p.fb_h, out_ui);
  };
  hooks.try_draw_overlay_fallback = [](MultiGameUiScreen screen, const SessionHudParams& p, ui::List& out_ui) -> bool {
    if (screen != MultiGameUiScreen::kMapOrSeason || !p.ui4_host || !p.renderer || !p.ui_bridge || !p.ui_vm) {
      return false;
    }
    const drive::Vec3 pos = p.vehicle->position();
    return p.ui4_host->render_fh2_world_map(p.renderer, *p.ui_bridge, p.active_hub, float(pos.x), float(pos.z),
                                            *p.ui_vm, p.fb_w, p.fb_h, out_ui);
  };
  hooks.try_draw_native_hud = [fh2_menu_ctx](const SessionHudParams& p, ui::List& out_ui) -> bool {
    return draw_fh2_native_driving_hud(p, fh2_menu_ctx, out_ui);
  };
  hooks.draw_world_tags = [](const SessionHudParams& p, float vw, float vh, ui::List& out_ui) {
    draw_fh2_drivatar_tags(p, vw, vh, out_ui);
  };
  hooks.draw_title_toasts = [](const SessionHudParams& p, float vw, float vh, float& next_toast_y, ui::List& out_ui) {
    draw_fh2_center_toasts(p, vw, vh, next_toast_y, out_ui);
  };
  hooks.try_draw_native_tachometer = [](const SessionHudParams& p, const shift::ui::DigitalGaugeTelemetry& tel,
                                        ui::List& out_ui) -> bool {
    if (!p.ui4_host || !p.renderer || !p.ui_bridge) return false;
    return p.ui4_host->render_fh2_retail_tachometer(p.renderer, *p.ui_bridge, tel.rpm, tel.redline_rpm, tel.speed_kmh,
                                                    tel.gear, p.mode_overlay->abs_active, p.mode_overlay->tcs_active,
                                                    p.fb_w, p.fb_h, out_ui);
  };
  return hooks;
}

}  // namespace carview
