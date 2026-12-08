#include "ui/map_cursor.h"

#include <algorithm>
#include <cmath>

namespace carview {

void SharedMapCursor::reset(float u, float v) {
  cursor_u_ = std::clamp(u, 0.02f, 0.98f);
  cursor_v_ = std::clamp(v, 0.02f, 0.98f);
  cam_u_ = cursor_u_;
  cam_v_ = cursor_v_;
  initialized_ = true;
}

void SharedMapCursor::step(float stick_x, float stick_y, float dt_sec, const MapCursorParams& params) {
  if (!initialized_) return;
  const float dt = std::clamp(dt_sec, 0.0f, 0.25f);
  if (dt <= 0.0f) return;
  auto shape = [](float v) {
    const float a = std::fabs(v);
    return (a <= 1e-4f) ? 0.0f : std::copysign(std::pow(a, 2.6f), v);
  };
  cursor_u_ = std::clamp(cursor_u_ + shape(stick_x) * params.pan_speed_u_per_s * dt, params.min_u, params.max_u);
  cursor_v_ = std::clamp(cursor_v_ + shape(stick_y) * params.pan_speed_v_per_s * dt, params.min_v, params.max_v);
}

std::array<float, 4> SharedMapCursor::update_viewport(float zoom, float base_half_u, float base_half_v,
                                                      const MapCursorParams& params) {
  const float z = std::clamp(zoom, 0.85f, 3.0f);
  const float half_u = std::clamp(base_half_u / z, 0.08f, 0.50f);
  const float half_v = std::clamp(base_half_v / z, 0.08f, 0.50f);

  const float allow_u = std::max(0.01f, half_u * (1.0f - 2.0f * params.follow_margin_x));
  const float allow_v = std::max(0.01f, half_v * (1.0f - 2.0f * params.follow_margin_y));

  if (cursor_u_ < cam_u_ - allow_u) cam_u_ = cursor_u_ + allow_u;
  if (cursor_u_ > cam_u_ + allow_u) cam_u_ = cursor_u_ - allow_u;
  if (cursor_v_ < cam_v_ - allow_v) cam_v_ = cursor_v_ + allow_v;
  if (cursor_v_ > cam_v_ + allow_v) cam_v_ = cursor_v_ - allow_v;

  cam_u_ = std::clamp(cam_u_, half_u, 1.0f - half_u);
  cam_v_ = std::clamp(cam_v_, half_v, 1.0f - half_v);
  return {cam_u_ - half_u, cam_v_ - half_v, cam_u_ + half_u, cam_v_ + half_v};
}

MapCursorSnapResult SharedMapCursor::snap_to_poi(const std::vector<MapCursorPoi>& pois,
                                                 const std::array<float, 4>& vis_uv, float fw, float fh,
                                                 const MapCursorParams& params) const {
  MapCursorSnapResult best{};
  const float du = std::max(1e-4f, vis_uv[2] - vis_uv[0]);
  const float dv = std::max(1e-4f, vis_uv[3] - vis_uv[1]);
  const float sc = std::min(fw / 1280.0f, fh / 720.0f);
  const float max_r = std::max(8.0f, params.snap_radius_px * sc);
  const float cx = ((cursor_u_ - vis_uv[0]) / du) * fw;
  const float cy = ((cursor_v_ - vis_uv[1]) / dv) * fh;

  float best_score = 1e9f;
  for (size_t i = 0; i < pois.size(); ++i) {
    const auto& poi = pois[i];
    const float px = ((poi.u - vis_uv[0]) / du) * fw;
    const float py = ((poi.v - vis_uv[1]) / dv) * fh;
    if (px < -max_r || px > fw + max_r || py < -max_r || py > fh + max_r) continue;
    const float dist = std::hypot(px - cx, py - cy);
    if (dist > max_r) continue;
    const float score = poi.priority ? (dist * 0.72f) : dist;
    if (score < best_score) {
      best_score = score;
      best.snapped = true;
      best.poi_index = int(i);
      best.poi_id = poi.id;
      best.snap_u = poi.u;
      best.snap_v = poi.v;
      best.dist_px = dist;
    }
  }
  return best;
}

}  // namespace carview
