#include "titles/fm4/fm4_autovista.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <string>

#include "shift/core/string_utils.h"
#include "titles/fm4/fm4_autovista_internal.h"

namespace carview {
namespace {

using fm4_autovista_detail::kHotspots;
using fm4_autovista_detail::kPi;
using fm4_autovista_detail::kTwoPi;

float sanitize_float(float v, float fallback = 0.0f) {
  return std::isfinite(v) ? v : fallback;
}

float wrap_pi(float angle) {
  if (!std::isfinite(angle)) return 0.0f;
  angle = std::fmod(angle + kPi, kTwoPi);
  if (angle < 0.0f) angle += kTwoPi;
  return angle - kPi;
}

std::array<float, 3> local_to_world(const drive::Vec3& pos, const drive::Quat& rot, const std::array<float, 3>& local) {
  const drive::Vec3 r = drive::rotate(rot, {local[0], local[1], local[2]});
  return {
      static_cast<float>(pos.x + r.x),
      static_cast<float>(pos.y + r.y),
      static_cast<float>(pos.z + r.z),
  };
}

bool rects_overlap(float ax0, float ay0, float ax1, float ay1, float bx0, float by0, float bx1, float by1) {
  return ax0 < bx1 && ax1 > bx0 && ay0 < by1 && ay1 > by0;
}

float approach_panel_value(float cur, float dst, float alpha) {
  float next = std::clamp(cur + (dst - cur) * alpha, 0.0f, 1.0f);
  if (std::fabs(dst - next) < 0.001f) next = dst;
  return next;
}

}  // namespace

const char* autovista_hotspot_name(int index) {
  const int clamped = std::clamp(index, 0, kAutovistaHotspotCount - 1);
  return kHotspots[static_cast<size_t>(clamped)].title;
}

const char* autovista_hotspot_short_label(int index) {
  const int clamped = std::clamp(index, 0, kAutovistaHotspotCount - 1);
  return kHotspots[static_cast<size_t>(clamped)].short_label;
}

int parse_autovista_hotspot(std::string_view token) {
  if (token.empty()) return -1;
  const std::string t = shift::core::lower_ascii(token);
  if (t == "0" || t == "exterior" || t == "overview" || t == "ext" || t == "hero") {
    return static_cast<int>(AutovistaHotspot::kExterior);
  }
  if (t == "1" || t == "engine" || t == "engine_bay" || t == "enginebay" || t == "hood" || t == "bonnet") {
    return static_cast<int>(AutovistaHotspot::kEngineBay);
  }
  if (t == "2" || t == "cockpit" || t == "interior" || t == "cabin" || t == "controls" || t == "driver") {
    return static_cast<int>(AutovistaHotspot::kCockpit);
  }
  if (t == "3" || t == "rear" || t == "aero" || t == "rear_aero" || t == "rearaero" || t == "trunk" || t == "boot" ||
      t == "wing") {
    return static_cast<int>(AutovistaHotspot::kRearAero);
  }
  if (t == "4" || t == "heritage" || t == "specs" || t == "heritage_specs" || t == "showcase" || t == "all") {
    return static_cast<int>(AutovistaHotspot::kHeritageSpecs);
  }
  return -1;
}

Fm4AutovistaController::Fm4AutovistaController() {
  reset();
}

void Fm4AutovistaController::apply_hotspot_targets(int index, bool snap) {
  const int idx = std::clamp(index, 0, kHotspotCount - 1);
  active_hotspot_ = idx;
  const auto& hs = kHotspots[static_cast<size_t>(idx)];

  dst_target_ = hs.target_local;
  dst_yaw_ = hs.yaw_rad;
  dst_pitch_ = hs.pitch_rad;
  dst_distance_ = hs.distance_m;
  dst_fov_deg_ = hs.fov_deg;

  orbit_yaw_offset_ = 0.0f;
  orbit_pitch_offset_ = 0.0f;
  orbit_zoom_offset_ = 0.0f;

  target_hood_open_ = hs.hood_open;
  target_door_left_open_ = hs.door_left_open;
  target_door_right_open_ = hs.door_right_open;
  target_trunk_open_ = hs.trunk_open;
  all_panels_open_ = (target_hood_open_ > 0.5f && target_door_left_open_ > 0.5f && target_door_right_open_ > 0.5f &&
                      target_trunk_open_ > 0.5f);

  if (snap) {
    cur_target_ = dst_target_;
    cur_yaw_ = dst_yaw_;
    cur_pitch_ = dst_pitch_;
    cur_distance_ = dst_distance_;
    cur_fov_deg_ = dst_fov_deg_;
    cur_hood_open_ = target_hood_open_;
    cur_door_left_open_ = target_door_left_open_;
    cur_door_right_open_ = target_door_right_open_;
    cur_trunk_open_ = target_trunk_open_;
  }
}

void Fm4AutovistaController::reset(const std::string& initial_hotspot) {
  const int parsed = parse_autovista_hotspot(initial_hotspot);
  const int idx = (parsed >= 0) ? parsed : kExterior;
  time_sec_ = 0.0f;
  engine_rev_pulse_ = 0.0f;
  engine_rev_hold_ = 0.0f;
  has_cached_pins_ = false;
  has_cached_pills_ = false;
  apply_hotspot_targets(idx, /*snap=*/true);
}

void Fm4AutovistaController::select_hotspot(int index) {
  apply_hotspot_targets(index, /*snap=*/false);
}

void Fm4AutovistaController::next_hotspot() {
  select_hotspot((active_hotspot_ + 1) % kHotspotCount);
}

void Fm4AutovistaController::prev_hotspot() {
  select_hotspot((active_hotspot_ + kHotspotCount - 1) % kHotspotCount);
}

void Fm4AutovistaController::toggle_all_panels() {
  const bool any_closed = (target_hood_open_ < 0.5f || target_door_left_open_ < 0.5f ||
                           target_door_right_open_ < 0.5f || target_trunk_open_ < 0.5f);
  all_panels_open_ = any_closed;
  const float v = all_panels_open_ ? 1.0f : 0.0f;
  target_hood_open_ = v;
  target_door_left_open_ = v;
  target_door_right_open_ = v;
  target_trunk_open_ = v;
}

void Fm4AutovistaController::trigger_engine_rev() {
  engine_rev_pulse_ = 1.0f;
  engine_rev_hold_ = 0.24f;
}

void Fm4AutovistaController::add_orbit_delta(float dyaw_rad, float dpitch_rad, float dzoom) {
  orbit_yaw_offset_ = wrap_pi(orbit_yaw_offset_ + sanitize_float(dyaw_rad, 0.0f));
  const float min_pitch = -0.10f - dst_pitch_;
  const float max_pitch = 1.15f - dst_pitch_;
  orbit_pitch_offset_ = std::clamp(orbit_pitch_offset_ + sanitize_float(dpitch_rad, 0.0f), min_pitch, max_pitch);

  const float min_dist = (active_hotspot_ == kCockpit) ? 0.65f : 1.75f;
  const float max_dist = 9.0f;
  const float next_dist =
      std::clamp(dst_distance_ + orbit_zoom_offset_ + sanitize_float(dzoom, 0.0f), min_dist, max_dist);
  orbit_zoom_offset_ = next_dist - dst_distance_;
}

bool Fm4AutovistaController::handle_pointer_click(float px, float py, uint32_t fb_w, uint32_t fb_h) {
  if (!std::isfinite(px) || !std::isfinite(py) || fb_w == 0 || fb_h == 0) return false;

  if (has_cached_pills_) {
    for (int i = 0; i < kHotspotCount; ++i) {
      const RectF& r = cached_pill_rects_px_[static_cast<size_t>(i)];
      if (px >= r.x0 && px <= r.x1 && py >= r.y0 && py <= r.y1) {
        select_hotspot(i);
        return true;
      }
    }
  }

  if (has_cached_pins_) {
    const float ui_scale = std::clamp(static_cast<float>(fb_h) / 720.0f, 1.0f, 3.0f);
    const float hit_r = 28.0f * ui_scale;
    int best_idx = -1;
    float best_d2 = hit_r * hit_r;
    for (int i = 0; i < kHotspotCount; ++i) {
      const auto& p = cached_pins_[static_cast<size_t>(i)];
      if (!p.visible) continue;
      const float dx = px - p.x_px;
      const float dy = py - p.y_px;
      const float d2 = dx * dx + dy * dy;
      if (d2 <= best_d2) {
        best_d2 = d2;
        best_idx = i;
      }
    }
    if (best_idx >= 0) {
      select_hotspot(best_idx);
      return true;
    }
  }
  return false;
}

void Fm4AutovistaController::step(float dt_seconds) {
  const float dt = std::clamp(sanitize_float(dt_seconds, 0.0f), 0.0f, 0.25f);
  if (dt <= 0.0f) return;
  time_sec_ += dt;

  const float cam_alpha = 1.0f - std::exp(-dt * 5.8f);
  for (int k = 0; k < 3; ++k) {
    cur_target_[static_cast<size_t>(k)] +=
        (dst_target_[static_cast<size_t>(k)] - cur_target_[static_cast<size_t>(k)]) * cam_alpha;
  }

  const float eff_yaw = wrap_pi(dst_yaw_ + orbit_yaw_offset_);
  cur_yaw_ = wrap_pi(cur_yaw_ + wrap_pi(eff_yaw - cur_yaw_) * cam_alpha);
  const float eff_pitch = std::clamp(dst_pitch_ + orbit_pitch_offset_, -0.10f, 1.15f);
  cur_pitch_ += (eff_pitch - cur_pitch_) * cam_alpha;
  const float eff_dist = std::clamp(dst_distance_ + orbit_zoom_offset_, 0.65f, 9.0f);
  cur_distance_ += (eff_dist - cur_distance_) * cam_alpha;
  cur_fov_deg_ += (dst_fov_deg_ - cur_fov_deg_) * cam_alpha;

  const float panel_alpha = 1.0f - std::exp(-dt * 4.4f);
  cur_hood_open_ = approach_panel_value(cur_hood_open_, target_hood_open_, panel_alpha);
  cur_door_left_open_ = approach_panel_value(cur_door_left_open_, target_door_left_open_, panel_alpha);
  cur_door_right_open_ = approach_panel_value(cur_door_right_open_, target_door_right_open_, panel_alpha);
  cur_trunk_open_ = approach_panel_value(cur_trunk_open_, target_trunk_open_, panel_alpha);

  if (engine_rev_hold_ > 0.0f) {
    engine_rev_hold_ = std::max(0.0f, engine_rev_hold_ - dt);
  } else if (engine_rev_pulse_ > 0.0f) {
    engine_rev_pulse_ *= std::exp(-dt * 2.15f);
    if (engine_rev_pulse_ < 0.002f) engine_rev_pulse_ = 0.0f;
  }
}

void Fm4AutovistaController::apply_to_car_pose(GpuCarPose& pose) const {
  pose.hood_open = std::clamp(cur_hood_open_, 0.0f, 1.0f);
  pose.door_left_open = std::clamp(cur_door_left_open_, 0.0f, 1.0f);
  pose.door_right_open = std::clamp(cur_door_right_open_, 0.0f, 1.0f);
  pose.trunk_open = std::clamp(cur_trunk_open_, 0.0f, 1.0f);
  pose.headlights_on = true;
  if (active_hotspot_ == kRearAero) {
    pose.active_aero_deploy = std::max(pose.active_aero_deploy, 0.85f * pose.trunk_open);
  }
}

float Fm4AutovistaController::engine_rev_rpm_norm() const {
  const float idle_ripple = 0.008f * std::sin(time_sec_ * 9.0f);
  const float rpm = 0.14f + idle_ripple + 0.82f * std::clamp(engine_rev_pulse_, 0.0f, 1.0f);
  return std::clamp(rpm, 0.0f, 1.0f);
}

void Fm4AutovistaController::separate_projected_pins(float min_y, float max_y, float ui_scale, const RectF& bl_rect,
                                                     const RectF& br_rect) const {
  auto clamp_above_bottom = [&](ProjectedPin& p) {
    const float px0 = p.x_log - 18.0f;
    const float px1 = p.x_log + 116.0f;
    if (rects_overlap(px0, p.y_log - 16.0f, px1, p.y_log + 16.0f, bl_rect.x0, bl_rect.y0, bl_rect.x1, bl_rect.y1)) {
      p.y_log = std::max(min_y, bl_rect.y0 - 22.0f);
    }
    if (rects_overlap(px0, p.y_log - 16.0f, px1, p.y_log + 16.0f, br_rect.x0, br_rect.y0, br_rect.x1, br_rect.y1)) {
      p.y_log = std::max(min_y, br_rect.y0 - 22.0f);
    }
    p.x_px = p.x_log * ui_scale;
    p.y_px = p.y_log * ui_scale;
  };

  for (int pass = 0; pass < 2; ++pass) {
    for (int i = 0; i < kHotspotCount; ++i) {
      auto& a = cached_pins_[static_cast<size_t>(i)];
      if (!a.visible) continue;
      for (int j = i + 1; j < kHotspotCount; ++j) {
        auto& b = cached_pins_[static_cast<size_t>(j)];
        if (!b.visible) continue;
        if (std::fabs(a.x_log - b.x_log) >= 110.0f || std::fabs(a.y_log - b.y_log) >= 34.0f) continue;
        const float nudge = 0.5f * (34.0f - std::fabs(a.y_log - b.y_log)) + 1.0f;
        const float dir = (a.y_log <= b.y_log) ? -1.0f : 1.0f;
        a.y_log = std::clamp(a.y_log + dir * nudge, min_y, max_y);
        b.y_log = std::clamp(b.y_log - dir * nudge, min_y, max_y);
        clamp_above_bottom(a);
        clamp_above_bottom(b);
      }
    }
  }
}

void Fm4AutovistaController::project_pins(const float view_proj[16], const drive::Vec3& car_pos,
                                          const drive::Quat& car_rot, uint32_t fb_w, uint32_t fb_h,
                                          const RectF& tl_rect, const RectF& bl_rect, const RectF& br_rect) const {
  if (fb_w == 0 || fb_h == 0) {
    has_cached_pins_ = false;
    return;
  }
  const float ui_scale = std::clamp(static_cast<float>(fb_h) / 720.0f, 1.0f, 3.0f);
  const float vw = static_cast<float>(fb_w) / ui_scale;
  const float vh = static_cast<float>(fb_h) / ui_scale;
  cached_ui_scale_ = ui_scale;

  const float min_x = 34.0f;
  const float max_x = std::max(min_x + 40.0f, vw - 138.0f);
  const float min_y = 34.0f;
  const float max_y = std::max(min_y + 40.0f, vh - 34.0f);

  for (int i = 0; i < kHotspotCount; ++i) {
    auto& out = cached_pins_[static_cast<size_t>(i)];
    out = ProjectedPin{};
    const auto wp = local_to_world(car_pos, car_rot, kHotspots[static_cast<size_t>(i)].pin_local);
    const float cx = view_proj[0] * wp[0] + view_proj[4] * wp[1] + view_proj[8] * wp[2] + view_proj[12];
    const float cy = view_proj[1] * wp[0] + view_proj[5] * wp[1] + view_proj[9] * wp[2] + view_proj[13];
    const float cw = view_proj[3] * wp[0] + view_proj[7] * wp[1] + view_proj[11] * wp[2] + view_proj[15];
    if (!std::isfinite(cw) || cw <= 0.10f) continue;
    const float ndc_x = cx / cw;
    const float ndc_y = cy / cw;
    if (!std::isfinite(ndc_x) || !std::isfinite(ndc_y)) continue;

    const float sx = std::clamp((ndc_x * 0.5f + 0.5f) * vw, min_x, max_x);
    float sy = std::clamp((ndc_y * 0.5f + 0.5f) * vh, min_y, max_y);

    auto push_clear_of = [&](const RectF& card, bool push_down) {
      if (rects_overlap(sx - 18.0f, sy - 16.0f, sx + 116.0f, sy + 16.0f, card.x0, card.y0, card.x1, card.y1)) {
        sy = push_down ? std::min(max_y, card.y1 + 22.0f) : std::max(min_y, card.y0 - 22.0f);
      }
    };
    push_clear_of(tl_rect, /*push_down=*/true);
    push_clear_of(bl_rect, /*push_down=*/false);
    push_clear_of(br_rect, /*push_down=*/false);

    out.x_log = sx;
    out.y_log = sy;
    out.x_px = sx * ui_scale;
    out.y_px = sy * ui_scale;
    out.visible = true;
  }

  separate_projected_pins(min_y, max_y, ui_scale, bl_rect, br_rect);
  has_cached_pins_ = true;
}

void Fm4AutovistaController::build_camera(const drive::Vec3& car_pos, const drive::Quat& car_rot, uint32_t fb_w,
                                          uint32_t fb_h, float out_vp[16], std::array<float, 3>& out_eye) const {
  const float cp = std::cos(cur_pitch_);
  const float sp = std::sin(cur_pitch_);
  const float sy = std::sin(cur_yaw_);
  const float cy = std::cos(cur_yaw_);

  const std::array<float, 3> eye_local{
      cur_target_[0] + cur_distance_ * cp * sy,
      std::max(0.24f, cur_target_[1] + cur_distance_ * sp),
      cur_target_[2] + cur_distance_ * cp * cy,
  };

  out_eye = local_to_world(car_pos, car_rot, eye_local);
  const std::array<float, 3> target_world = local_to_world(car_pos, car_rot, cur_target_);

  const float aspect = (fb_w > 0 && fb_h > 0) ? (static_cast<float>(fb_w) / static_cast<float>(fb_h)) : (16.0f / 9.0f);
  const float near_z = (active_hotspot_ == kCockpit) ? 0.08f : 0.14f;
  build_vulkan_camera_vp(out_eye, target_world, cur_fov_deg_, aspect, near_z, 2500.0f, out_vp);

  if (fb_w > 0 && fb_h > 0) {
    const float ui_scale = std::clamp(static_cast<float>(fb_h) / 720.0f, 1.0f, 3.0f);
    const float vw = static_cast<float>(fb_w) / ui_scale;
    const float vh = static_cast<float>(fb_h) / ui_scale;
    const float tl_w = std::min(510.0f, vw * 0.46f);
    const float bl_w = std::min(560.0f, vw * 0.46f);
    const float br_w = std::min(530.0f, vw * 0.43f);
    const RectF tl_rect{16.0f, 12.0f, 24.0f + tl_w + 8.0f, 156.0f};
    const RectF bl_rect{16.0f, vh - 168.0f, 24.0f + bl_w + 8.0f, vh - 14.0f};
    const RectF br_rect{vw - 24.0f - br_w - 8.0f, vh - 218.0f, vw - 16.0f, vh - 14.0f};
    project_pins(out_vp, car_pos, car_rot, fb_w, fb_h, tl_rect, bl_rect, br_rect);
  }
}

}  // namespace carview
