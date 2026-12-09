#include "ui/ui4_gpu_bridge.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "ui4_chrome.h"

namespace carview {
namespace {

void draw_fh2_tach_readout(ui::List& out_ui, float cx, float cy, float dial_r, float sc, float speed_kmh, int gear,
                           bool in_redline, bool abs_active, bool tcs_active, const Ui4AtlasSlot& abs_sprite) {
  char gbuf[8];
  if (gear < 0)
    std::snprintf(gbuf, sizeof(gbuf), "R");
  else if (gear == 0)
    std::snprintf(gbuf, sizeof(gbuf), "N");
  else
    std::snprintf(gbuf, sizeof(gbuf), "%d", std::clamp(gear, 1, 8));

  const float gear_box_w = 34.0f * sc;
  const float gear_box_h = 28.0f * sc;
  const float gear_y0 = cy - dial_r * 0.44f;
  out_ui.rect(cx - gear_box_w * 0.5f, gear_y0, cx + gear_box_w * 0.5f, gear_y0 + gear_box_h, ui::rgba(18, 22, 32, 235),
              5.0f * sc);
  out_ui.frame(cx - gear_box_w * 0.5f, gear_y0, cx + gear_box_w * 0.5f, gear_y0 + gear_box_h,
               in_redline ? ui::rgba(255, 62, 78, 245) : ui::rgba(255, 134, 52, 230), 1.5f * sc, 5.0f * sc);

  ui::TextStyle gear_st{};
  gear_st.font = ui::Font::kE;
  gear_st.size = 21.0f * sc;
  gear_st.align = ui::Align::kCenter;
  gear_st.color = in_redline ? ui::rgba(255, 76, 88, 255) : ui::rgba(255, 255, 255, 255);
  out_ui.text(cx, gear_y0 + 3.5f * sc, gbuf, gear_st);

  char sbuf[16];
  std::snprintf(sbuf, sizeof(sbuf), "%.0f", std::max(0.0f, speed_kmh));
  const float spd_y = cy - 4.0f * sc;
  ui::TextStyle spd_st{};
  spd_st.font = ui::Font::kD;
  spd_st.size = 32.0f * sc;
  spd_st.align = ui::Align::kCenter;
  spd_st.color = ui::rgba(250, 252, 255, 255);
  ui::TextStyle sh = spd_st;
  sh.color = ui::rgba(0, 0, 0, 195);
  out_ui.text(cx + 1.4f * sc, spd_y + 1.4f * sc, sbuf, sh);
  out_ui.text(cx, spd_y, sbuf, spd_st);

  ui::TextStyle unit_st{};
  unit_st.font = ui::Font::kB;
  unit_st.size = 11.0f * sc;
  unit_st.align = ui::Align::kCenter;
  unit_st.color = ui::rgba(196, 212, 232, 235);
  out_ui.text(cx, spd_y + 33.0f * sc, "KM/H", unit_st);

  const float strip_w = 88.0f * sc;
  const float strip_h = 22.0f * sc;
  const float strip_x0 = cx - dial_r - strip_w - 8.0f * sc;
  const float strip_y0 = cy + dial_r - strip_h - 6.0f * sc;
  out_ui.rect(strip_x0, strip_y0, strip_x0 + strip_w, strip_y0 + strip_h, ui::rgba(14, 18, 26, 212), 5.0f * sc);
  out_ui.frame(strip_x0, strip_y0, strip_x0 + strip_w, strip_y0 + strip_h, ui::rgba(255, 255, 255, 42), 1.0f * sc,
               5.0f * sc);

  const float half_w = strip_w * 0.5f;
  if (abs_sprite.valid) {
    out_ui.image(strip_x0 + 4.0f * sc, strip_y0 + 3.0f * sc, strip_x0 + half_w - 3.0f * sc,
                 strip_y0 + strip_h - 3.0f * sc, abs_sprite.uv, ui::rgba(255, 255, 255, abs_active ? 250 : 180));
  } else {
    ui::TextStyle ist{};
    ist.font = ui::Font::kD;
    ist.size = 11.0f * sc;
    ist.align = ui::Align::kCenter;
    ist.color = abs_active ? ui::rgba(255, 192, 56, 255) : ui::rgba(135, 150, 170, 170);
    out_ui.text(strip_x0 + half_w * 0.5f, strip_y0 + 5.0f * sc, "ABS", ist);
  }
  out_ui.rect(strip_x0 + half_w - 0.5f * sc, strip_y0 + 4.0f * sc, strip_x0 + half_w + 0.5f * sc,
              strip_y0 + strip_h - 4.0f * sc, ui::rgba(255, 255, 255, 38));
  ui::TextStyle tst{};
  tst.font = ui::Font::kD;
  tst.size = 11.0f * sc;
  tst.align = ui::Align::kCenter;
  tst.color = tcs_active ? ui::rgba(255, 192, 56, 255) : ui::rgba(135, 150, 170, 170);
  out_ui.text(strip_x0 + half_w * 1.5f, strip_y0 + 5.0f * sc, "TCS", tst);
}

}  // namespace

bool MultiGameUi4Host::render_fh2_retail_tachometer(Renderer* renderer, Ui4GpuBridge& bridge, float rpm,
                                                    float redline_rpm, float speed_kmh, int gear, bool abs_active,
                                                    bool tcs_active, uint32_t fb_w, uint32_t fb_h, ui::List& out_ui) {
  if (!vfs_ || ui4::suppress_retail_fallback("947_HUD")) return false;
  ui4::record_retail_fallback_draw("947_HUD");
  const Ui4AtlasSlot main_ring = bridge.resolve_horizon_sprite(renderer, *vfs_, "Hud/Dials/MainBackRing.xds", 256u);
  if (!main_ring.valid) return false;

  const Ui4AtlasSlot inner_ring =
      bridge.resolve_horizon_sprite(renderer, *vfs_, "Hud/Dials/MainBackRing_Inner.xds", 256u);
  const Ui4AtlasSlot redline_ring = bridge.resolve_horizon_sprite(renderer, *vfs_, "Hud/Dials/Redline.xds", 256u);
  const Ui4AtlasSlot center_ring = bridge.resolve_horizon_sprite(renderer, *vfs_, "Hud/Dials/CenterRing.xds", 128u);
  const Ui4AtlasSlot abs_on = bridge.resolve_horizon_sprite(renderer, *vfs_, "Hud/Dials/ABSOn.xds", 64u);
  const Ui4AtlasSlot abs_off = bridge.resolve_horizon_sprite(renderer, *vfs_, "Hud/Dials/ABSOff.xds", 64u);

  const float fw = float(std::max<uint32_t>(1u, fb_w));
  const float fh = float(std::max<uint32_t>(1u, fb_h));
  const float sc = std::min(fw / 1280.0f, fh / 720.0f);
  const float dial_r = 112.0f * sc;
  const float cx = fw - (48.0f * sc) - dial_r;
  const float cy = fh - (38.0f * sc) - dial_r;

  const float safe_redline = std::max(1500.0f, redline_rpm);
  const float max_rpm = safe_redline * 1.12f;
  const float rpm_norm = std::clamp(rpm / max_rpm, 0.0f, 1.0f);
  const float red_norm = std::clamp(safe_redline / max_rpm, 0.72f, 0.94f);
  const bool in_redline = rpm >= safe_redline * 0.94f;

  constexpr float kDegToRad = 3.14159265358979323846f / 180.0f;
  const float a_start = -130.0f * kDegToRad;
  const float a_end = 115.0f * kDegToRad;
  const float a_red = a_start + (a_end - a_start) * red_norm;
  const float a_cur = a_start + (a_end - a_start) * rpm_norm;

  out_ui.circle(cx, cy, dial_r * 1.01f, ui::rgba(10, 14, 22, 168));
  out_ui.image(cx - dial_r, cy - dial_r, cx + dial_r, cy + dial_r, main_ring.uv, ui::rgba(255, 255, 255, 245));
  if (inner_ring.valid) {
    const float ir = dial_r * 0.88f;
    out_ui.image(cx - ir, cy - ir, cx + ir, cy + ir, inner_ring.uv, ui::rgba(255, 255, 255, 225));
  }
  if (redline_ring.valid) {
    const float rr = dial_r * 0.96f;
    out_ui.image(cx - rr, cy - rr, cx + rr, cy + rr, redline_ring.uv, ui::rgba(255, 255, 255, 245));
  }

  const float arc_r = dial_r * 0.77f;
  out_ui.arc(cx, cy, arc_r, 5.0f * sc, a_start, a_end, ui::rgba(255, 255, 255, 36), true);
  out_ui.arc(cx, cy, arc_r, 5.5f * sc, a_red, a_end, ui::rgba(242, 42, 68, 205), true);
  if (rpm_norm > 0.008f) {
    const uint32_t glow_col = in_redline ? ui::rgba(255, 48, 72, 110) : ui::rgba(255, 118, 48, 95);
    const uint32_t sweep_col = in_redline ? ui::rgba(255, 58, 78, 245) : ui::rgba(255, 246, 232, 235);
    out_ui.arc(cx, cy, arc_r, 10.0f * sc, a_start, a_cur, glow_col, false);
    out_ui.arc(cx, cy, arc_r, 4.5f * sc, a_start, a_cur, sweep_col, true);
  }

  for (int i = 0; i < 9; ++i) {
    const float f = float(i) / 8.0f;
    const float ang = a_start + (a_end - a_start) * f;
    const float s = std::sin(ang);
    const float c = std::cos(ang);
    const uint32_t tcol = (f >= red_norm) ? ui::rgba(255, 62, 78, 225) : ui::rgba(235, 242, 250, 175);
    out_ui.line(cx + s * dial_r * 0.67f, cy - c * dial_r * 0.67f, cx + s * dial_r * 0.83f, cy - c * dial_r * 0.83f,
                1.8f * sc, tcol);
  }

  const float ns = std::sin(a_cur);
  const float nc = std::cos(a_cur);
  const float nx0 = cx - ns * dial_r * 0.14f;
  const float ny0 = cy + nc * dial_r * 0.14f;
  const float nx1 = cx + ns * dial_r * 0.80f;
  const float ny1 = cy - nc * dial_r * 0.80f;
  out_ui.line(nx0, ny0, nx1, ny1, 7.5f * sc, in_redline ? ui::rgba(255, 36, 62, 105) : ui::rgba(255, 86, 48, 88));
  out_ui.line(nx0, ny0, nx1, ny1, 3.2f * sc, in_redline ? ui::rgba(255, 52, 72, 255) : ui::rgba(255, 82, 46, 255));
  out_ui.line(cx + ns * dial_r * 0.28f, cy - nc * dial_r * 0.28f, nx1, ny1, 1.4f * sc, ui::rgba(255, 242, 232, 235));

  out_ui.circle(cx, cy, dial_r * 0.44f, ui::rgba(11, 15, 23, 218));
  if (center_ring.valid) {
    const float cr = dial_r * 0.48f;
    out_ui.image(cx - cr, cy - cr, cx + cr, cy + cr, center_ring.uv, ui::rgba(255, 255, 255, 165));
  }
  draw_fh2_tach_readout(out_ui, cx, cy, dial_r, sc, speed_kmh, gear, in_redline, abs_active, tcs_active,
                        abs_active ? abs_on : abs_off);
  return true;
}

}  // namespace carview
