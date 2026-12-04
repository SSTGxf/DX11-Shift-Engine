#include "minimap_hud.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>
#include <vector>

namespace carview {

void draw_circuit_minimap(const race::IRacingLineProvider& line, std::span<const MinimapCarMarker> cars,
                          std::string_view title, float x, float y, float w, float h, ui::List& out) {
  const auto& raw_pts = line.ai_line().points;
  if (raw_pts.size() < 2 || line.lap_length_m() <= 1.0) return;

  // Panel chrome.
  out.shadow(x, y, x + w, y + h, ui::rgba(0, 0, 0, 140), 6.0f, 10.0f);
  out.rect(x, y, x + w, y + h, ui::rgba(12, 16, 24, 212), 6.0f);
  out.rect(x, y, x + w, y + 3.0f, ui::rgba(56, 180, 248, 255), 1.0f);

  ui::TextStyle hdr{};
  hdr.size = 9.0f;
  hdr.color = ui::rgba(225, 234, 248, 245);
  out.text(x + 8.0f, y + 6.0f, title.empty() ? "CIRCUIT MAP" : title, hdr);

  // Downsample centerline to <= 180 segments for clean GPU rendering.
  struct Pt2 {
    double x = 0.0;
    double z = 0.0;
  };
  const size_t stride = std::max<size_t>(1, raw_pts.size() / 180u);
  std::vector<Pt2> pts;
  pts.reserve(raw_pts.size() / stride + 1);
  double min_x = std::numeric_limits<double>::max(), max_x = -std::numeric_limits<double>::max();
  double min_z = std::numeric_limits<double>::max(), max_z = -std::numeric_limits<double>::max();
  for (size_t i = 0; i < raw_pts.size(); i += stride) {
    const double px = double(raw_pts[i].x);
    const double pz = double(raw_pts[i].z);
    pts.push_back(Pt2{px, pz});
    min_x = std::min(min_x, px);
    max_x = std::max(max_x, px);
    min_z = std::min(min_z, pz);
    max_z = std::max(max_z, pz);
  }

  const float pad = 12.0f;
  const float top_pad = 22.0f;
  const float avail_w = std::max(16.0f, w - 2.0f * pad);
  const float avail_h = std::max(16.0f, h - top_pad - pad);
  const double span_x = std::max(10.0, max_x - min_x);
  const double span_z = std::max(10.0, max_z - min_z);
  const float scale = static_cast<float>(std::min(avail_w / span_x, avail_h / span_z));
  const float ox = x + pad + (avail_w - static_cast<float>(span_x) * scale) * 0.5f;
  const float oy = y + top_pad + (avail_h - static_cast<float>(span_z) * scale) * 0.5f;

  auto to_screen = [&](double wx, double wz) -> std::pair<float, float> {
    const float sx = ox + static_cast<float>(wx - min_x) * scale;
    const float sy = oy + static_cast<float>(max_z - wz) * scale;  // north-up
    return {sx, sy};
  };

  // Draw track ribbon outline + asphalt inner stroke.
  const size_t segs = line.is_closed_circuit() ? pts.size() : (pts.size() - 1);
  for (size_t i = 0; i < segs; ++i) {
    const auto [x0, y0] = to_screen(pts[i].x, pts[i].z);
    const auto [x1, y1] = to_screen(pts[(i + 1) % pts.size()].x, pts[(i + 1) % pts.size()].z);
    out.line(x0, y0, x1, y1, 5.5f, ui::rgba(36, 44, 58, 240));
  }
  for (size_t i = 0; i < segs; ++i) {
    const auto [x0, y0] = to_screen(pts[i].x, pts[i].z);
    const auto [x1, y1] = to_screen(pts[(i + 1) % pts.size()].x, pts[(i + 1) % pts.size()].z);
    out.line(x0, y0, x1, y1, 3.0f, ui::rgba(205, 214, 228, 245));
  }

  // Pit lane overlay (amber ribbon when present; MLP .pit splines are Z-up [x, y_horiz, z_up]).
  if (const auto* pit = line.pit_lane(); pit && pit->valid()) {
    auto draw_pit_poly = [&](const std::vector<std::array<float, 3>>& poly) {
      for (size_t i = 0; i + 1 < poly.size(); ++i) {
        const double x0w = double(poly[i][0]), z0w = double(poly[i][1]);
        const double x1w = double(poly[i + 1][0]), z1w = double(poly[i + 1][1]);
        if (x0w < min_x - 40.0 || x0w > max_x + 40.0 || z0w < min_z - 40.0 || z0w > max_z + 40.0) continue;
        if (std::hypot(x1w - x0w, z1w - z0w) > 45.0) continue;
        const auto [x0, y0] = to_screen(x0w, z0w);
        const auto [x1, y1] = to_screen(x1w, z1w);
        out.line(x0, y0, x1, y1, 2.0f, ui::rgba(248, 178, 36, 235));
      }
    };
    draw_pit_poly(pit->pit_in);
    draw_pit_poly(pit->pit_out);
  }

  // Start/Finish bar at point 0.
  {
    const auto [sx, sy] = to_screen(double(raw_pts[0].x), double(raw_pts[0].z));
    double dx = double(raw_pts[1].x - raw_pts[0].x);
    double dz = double(raw_pts[1].z - raw_pts[0].z);
    const double dlen = std::max(1e-6, std::hypot(dx, dz));
    const float nx = static_cast<float>(-dz / dlen);
    const float ny = static_cast<float>(-dx / dlen);
    out.line(sx - nx * 5.0f, sy - ny * 5.0f, sx + nx * 5.0f, sy + ny * 5.0f, 3.0f, ui::rgba(255, 255, 255, 255));
  }

  // Sector markers (cyan ticks).
  const auto sectors = line.sectors();
  const size_t sstep = std::max<size_t>(1, sectors.size() / 4);
  for (size_t i = 1; i < sectors.size(); i += sstep) {
    const int32_t idx = std::clamp<int32_t>(sectors[i].start_index, 0, int32_t(raw_pts.size() - 1));
    const auto [sx, sy] = to_screen(double(raw_pts[size_t(idx)].x), double(raw_pts[size_t(idx)].z));
    out.rect(sx - 2.0f, sy - 2.0f, sx + 2.0f, sy + 2.0f, ui::rgba(56, 200, 255, 220), 1.0f);
  }

  // Rival car dots first, then player directional arrow on top.
  for (const auto& c : cars) {
    if (c.is_player) continue;
    const auto [sx, sy] = to_screen(c.world_x, c.world_z);
    out.rect(sx - 3.0f, sy - 3.0f, sx + 3.0f, sy + 3.0f, ui::rgba(10, 12, 18, 240), 3.0f);
    out.rect(sx - 2.2f, sy - 2.2f, sx + 2.2f, sy + 2.2f, c.color_rgba, 2.2f);
  }
  for (const auto& c : cars) {
    if (!c.is_player) continue;
    const auto [sx, sy] = to_screen(c.world_x, c.world_z);
    const float fx = static_cast<float>(std::sin(c.heading_rad));
    const float fy = static_cast<float>(-std::cos(c.heading_rad));
    out.rect(sx - 4.5f, sy - 4.5f, sx + 4.5f, sy + 4.5f, ui::rgba(255, 255, 255, 255), 4.5f);
    out.rect(sx - 3.3f, sy - 3.3f, sx + 3.3f, sy + 3.3f, ui::rgba(232, 38, 34, 255), 3.3f);
    out.line(sx, sy, sx + fx * 7.5f, sy + fy * 7.5f, 2.2f, ui::rgba(255, 224, 64, 255));
  }
}

}  // namespace carview
