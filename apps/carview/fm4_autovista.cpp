#include "fm4_autovista.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace carview {
namespace {

constexpr float kPi = 3.14159265358979323846f;
constexpr float kTwoPi = 2.0f * kPi;

// FM4 Autovista dark slate + crimson translucent glass palette.
constexpr uint32_t kColCrimson = ui::rgba(198, 28, 42, 255);
constexpr uint32_t kColCrimsonBright = ui::rgba(232, 52, 66, 255);
constexpr uint32_t kColGlassTop = ui::rgba(14, 18, 26, 224);
constexpr uint32_t kColGlassBot = ui::rgba(8, 11, 17, 238);
constexpr uint32_t kColBorder = ui::rgba(255, 255, 255, 42);
constexpr uint32_t kColDivider = ui::rgba(255, 255, 255, 28);
constexpr uint32_t kColPillIdle = ui::rgba(24, 31, 44, 218);
constexpr uint32_t kColTextHi = ui::rgba(246, 248, 252, 255);
constexpr uint32_t kColTextMid = ui::rgba(202, 210, 224, 255);
constexpr uint32_t kColTextDim = ui::rgba(154, 166, 186, 255);
constexpr uint32_t kColPanelOpen = ui::rgba(238, 172, 46, 255);
constexpr uint32_t kColPanelShut = ui::rgba(74, 88, 108, 220);

struct HotspotPreset {
  const char* title;
  const char* short_label;
  const char* pill_label;
  const char* narrator_caption;
  std::array<float, 3> target_local;
  std::array<float, 3> pin_local;
  float yaw_rad;
  float pitch_rad;
  float distance_m;
  float fov_deg;
  float hood_open;
  float door_left_open;
  float door_right_open;
  float trunk_open;
};

constexpr std::array<HotspotPreset, kAutovistaHotspotCount> kHotspots = {{
    {
        "EXTERIOR OVERVIEW",
        "EXTERIOR",
        "1 EXT",
        "Sculpted aerodynamic bodywork balances low-drag touring efficiency with high-speed stability. "
        "Inspect the surfacing, shut lines, and clearcoat reflections across the full silhouette.",
        {0.00f, 0.62f, 0.05f},
        {0.92f, 0.88f, 0.92f},
        0.64f,
        0.20f,
        4.65f,
        38.0f,
        0.0f,
        0.0f,
        0.0f,
        0.0f,
    },
    {
        "ENGINE BAY",
        "ENGINE BAY",
        "2 ENG",
        "Raising the hood exposes the powertrain bay, intake plenum, and front cooling architecture. "
        "Engine positioning and induction routing are tuned for crisp throttle response and weight balance.",
        {0.00f, 0.68f, 1.30f},
        {0.00f, 0.90f, 1.48f},
        0.58f,
        0.38f,
        2.45f,
        40.0f,
        1.0f,
        0.0f,
        0.0f,
        0.0f,
    },
    {
        "COCKPIT & CONTROLS",
        "COCKPIT",
        "3 CABIN",
        "Step into the driver-focused cockpit featuring bolstered seating, tactile switchgear, and clear "
        "sightlines across the instrument cluster. Press Space or R to rev the engine live.",
        {-0.26f, 0.80f, 0.55f},
        {-0.88f, 0.96f, 0.06f},
        -2.28f,
        0.14f,
        1.18f,
        48.0f,
        0.0f,
        1.0f,
        0.0f,
        0.0f,
    },
    {
        "REAR AERO & TRUNK",
        "REAR AERO",
        "4 REAR",
        "Rear aerodynamic surfacing manages wake flow and generates balanced rear axle downforce, paired "
        "with the opening rear decklid, tail lamps, diffuser strakes, and tuned exhaust outlets.",
        {0.00f, 0.68f, -1.25f},
        {0.00f, 0.92f, -1.68f},
        2.48f,
        0.24f,
        3.55f,
        40.0f,
        0.0f,
        0.0f,
        0.0f,
        1.0f,
    },
    {
        "HERITAGE & SPECS",
        "SPECS",
        "5 SPECS",
        "Full-open showroom inspection presents chassis proportions, cabin ergonomics, and complete "
        "homologation specifications side by side. Select any numbered hotspot pin to explore further.",
        {0.00f, 0.64f, 0.05f},
        {-0.90f, 0.70f, 1.28f},
        -0.78f,
        0.13f,
        5.15f,
        36.0f,
        0.85f,
        0.90f,
        0.90f,
        0.75f,
    },
}};

float sanitize_float(float v, float fallback = 0.0f) {
  return std::isfinite(v) ? v : fallback;
}

float wrap_pi(float angle) {
  if (!std::isfinite(angle)) return 0.0f;
  angle = std::fmod(angle + kPi, kTwoPi);
  if (angle < 0.0f) angle += kTwoPi;
  return angle - kPi;
}

std::string lower_ascii(std::string_view s) {
  std::string out;
  out.reserve(s.size());
  for (char c : s) {
    out.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
  }
  return out;
}

std::string upper_ascii(std::string_view s) {
  std::string out;
  out.reserve(s.size());
  for (char c : s) {
    out.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(c))));
  }
  return out;
}

std::array<float, 3> local_to_world(const drive::Vec3& pos, const drive::Quat& rot,
                                    const std::array<float, 3>& local) {
  const drive::Vec3 r = drive::rotate(rot, {local[0], local[1], local[2]});
  return {
      static_cast<float>(pos.x + r.x),
      static_cast<float>(pos.y + r.y),
      static_cast<float>(pos.z + r.z),
  };
}

std::string fit_text_width(std::string_view text, const ui::TextStyle& style, float max_width) {
  if (text.empty() || max_width <= 8.0f) return {};
  if (ui::List::measure(text, style) <= max_width) return std::string(text);
  constexpr std::string_view kEllipsis = "...";
  const float ell_w = ui::List::measure(kEllipsis, style);
  if (ell_w >= max_width) return {};
  std::string cur(text);
  while (!cur.empty()) {
    cur.pop_back();
    while (!cur.empty() && cur.back() == ' ') cur.pop_back();
    if (ui::List::measure(cur, style) + ell_w <= max_width) {
      return cur + "...";
    }
  }
  return {};
}

std::vector<std::string> wrap_text_lines(std::string_view text, const ui::TextStyle& style, float max_width,
                                         size_t max_lines) {
  std::vector<std::string> lines;
  if (text.empty() || max_lines == 0 || max_width <= 16.0f) return lines;

  std::string current;
  size_t pos = 0;
  while (pos < text.size()) {
    while (pos < text.size() && text[pos] == ' ') ++pos;
    if (pos >= text.size()) break;
    size_t end = pos;
    while (end < text.size() && text[end] != ' ') ++end;
    const std::string_view word = text.substr(pos, end - pos);
    pos = end;

    std::string candidate = current.empty() ? std::string(word) : (current + " " + std::string(word));
    if (ui::List::measure(candidate, style) <= max_width) {
      current = std::move(candidate);
    } else {
      if (!current.empty()) {
        lines.push_back(std::move(current));
        if (lines.size() + 1 >= max_lines) {
          std::string rest(word);
          if (pos < text.size()) {
            rest.append(text.substr(pos));
          }
          lines.push_back(fit_text_width(rest, style, max_width));
          return lines;
        }
      }
      current = fit_text_width(word, style, max_width);
    }
  }
  if (!current.empty() && lines.size() < max_lines) {
    lines.push_back(std::move(current));
  }
  return lines;
}

uint32_t class_badge_color(std::string_view cls_raw) {
  const std::string c = upper_ascii(cls_raw);
  if (c == "X") return ui::rgba(26, 26, 30, 255);
  if (c == "R1") return ui::rgba(148, 40, 176, 255);
  if (c == "R2") return ui::rgba(52, 92, 198, 255);
  if (c == "R3") return ui::rgba(220, 48, 48, 255);
  if (c == "S") return ui::rgba(198, 28, 42, 255);
  if (c == "A") return ui::rgba(218, 86, 28, 255);
  if (c == "B") return ui::rgba(224, 152, 24, 255);
  if (c == "C") return ui::rgba(208, 194, 34, 255);
  if (c == "D") return ui::rgba(56, 168, 72, 255);
  if (c == "E") return ui::rgba(40, 146, 206, 255);
  if (c == "F") return ui::rgba(116, 134, 154, 255);
  return kColCrimson;
}

bool rects_overlap(float ax0, float ay0, float ax1, float ay1, float bx0, float by0, float bx1, float by1) {
  return ax0 < bx1 && ax1 > bx0 && ay0 < by1 && ay1 > by0;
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
  const std::string t = lower_ascii(token);
  if (t == "0" || t == "exterior" || t == "overview" || t == "ext" || t == "hero") {
    return static_cast<int>(AutovistaHotspot::kExterior);
  }
  if (t == "1" || t == "engine" || t == "engine_bay" || t == "enginebay" || t == "hood" || t == "bonnet") {
    return static_cast<int>(AutovistaHotspot::kEngineBay);
  }
  if (t == "2" || t == "cockpit" || t == "interior" || t == "cabin" || t == "controls" || t == "driver") {
    return static_cast<int>(AutovistaHotspot::kCockpit);
  }
  if (t == "3" || t == "rear" || t == "aero" || t == "rear_aero" || t == "rearaero" || t == "trunk" ||
      t == "boot" || t == "wing") {
    return static_cast<int>(AutovistaHotspot::kRearAero);
  }
  if (t == "4" || t == "heritage" || t == "specs" || t == "heritage_specs" || t == "showcase" || t == "all") {
    return static_cast<int>(AutovistaHotspot::kHeritageSpecs);
  }
  return -1;
}

Fm4AutovistaController::Fm4AutovistaController() { reset(); }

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
  all_panels_open_ = (target_hood_open_ > 0.5f && target_door_left_open_ > 0.5f &&
                      target_door_right_open_ > 0.5f && target_trunk_open_ > 0.5f);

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
  const float next_dist = std::clamp(dst_distance_ + orbit_zoom_offset_ + sanitize_float(dzoom, 0.0f), min_dist, max_dist);
  orbit_zoom_offset_ = next_dist - dst_distance_;
}

bool Fm4AutovistaController::handle_pointer_click(float px, float py, uint32_t fb_w, uint32_t fb_h) {
  if (!std::isfinite(px) || !std::isfinite(py) || fb_w == 0 || fb_h == 0) return false;

  // 1. Check top-left hotspot selector pills first so HUD clicks never fall through.
  if (has_cached_pills_) {
    for (int i = 0; i < kHotspotCount; ++i) {
      const RectF& r = cached_pill_rects_px_[static_cast<size_t>(i)];
      if (px >= r.x0 && px <= r.x1 && py >= r.y0 && py <= r.y1) {
        select_hotspot(i);
        return true;
      }
    }
  }

  // 2. Hit-test projected 3D hotspot pins on the car (closest within scaled hit radius).
  if (has_cached_pins_) {
    const float ui_scale = std::clamp(static_cast<float>(fb_h) / 720.0f, 1.0f, 3.0f);
    const float hit_r = 28.0f * ui_scale;
    const float hit_r2 = hit_r * hit_r;
    int best_idx = -1;
    float best_d2 = hit_r2;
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

  // Smooth exponential damping for camera orbit/transition.
  const float cam_alpha = 1.0f - std::exp(-dt * 5.8f);
  for (int k = 0; k < 3; ++k) {
    cur_target_[static_cast<size_t>(k)] +=
        (dst_target_[static_cast<size_t>(k)] - cur_target_[static_cast<size_t>(k)]) * cam_alpha;
  }

  const float eff_yaw = wrap_pi(dst_yaw_ + orbit_yaw_offset_);
  const float yaw_delta = wrap_pi(eff_yaw - cur_yaw_);
  cur_yaw_ = wrap_pi(cur_yaw_ + yaw_delta * cam_alpha);

  const float eff_pitch = std::clamp(dst_pitch_ + orbit_pitch_offset_, -0.10f, 1.15f);
  cur_pitch_ += (eff_pitch - cur_pitch_) * cam_alpha;

  const float eff_dist = std::clamp(dst_distance_ + orbit_zoom_offset_, 0.65f, 9.0f);
  cur_distance_ += (eff_dist - cur_distance_) * cam_alpha;

  cur_fov_deg_ += (dst_fov_deg_ - cur_fov_deg_) * cam_alpha;

  // Smooth articulated panel opening/closing (hydraulic damper feel).
  const float panel_alpha = 1.0f - std::exp(-dt * 4.4f);
  auto approach_panel = [&](float& cur, float dst) {
    cur = std::clamp(cur + (dst - cur) * panel_alpha, 0.0f, 1.0f);
    if (std::fabs(dst - cur) < 0.001f) cur = dst;
  };
  approach_panel(cur_hood_open_, target_hood_open_);
  approach_panel(cur_door_left_open_, target_door_left_open_);
  approach_panel(cur_door_right_open_, target_door_right_open_);
  approach_panel(cur_trunk_open_, target_trunk_open_);

  // Engine rev pulse hold + smooth decay back to idle.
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

void Fm4AutovistaController::project_pins(const float view_proj[16], const drive::Vec3& car_pos,
                                          const drive::Quat& car_rot, uint32_t fb_w, uint32_t fb_h,
                                          const RectF& tl_rect, const RectF& bl_rect,
                                          const RectF& br_rect) const {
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
    if (!std::isfinite(cw) || cw <= 0.10f) {
      out.visible = false;
      continue;
    }
    const float ndc_x = cx / cw;
    const float ndc_y = cy / cw;
    if (!std::isfinite(ndc_x) || !std::isfinite(ndc_y)) {
      out.visible = false;
      continue;
    }

    float sx = (ndc_x * 0.5f + 0.5f) * vw;
    float sy = (ndc_y * 0.5f + 0.5f) * vh;
    sx = std::clamp(sx, min_x, max_x);
    sy = std::clamp(sy, min_y, max_y);

    // Keep pin + its right-hand label pill clear of the 3 HUD cards.
    auto push_clear_of = [&](const RectF& card, bool push_down) {
      const float px0 = sx - 18.0f;
      const float py0 = sy - 16.0f;
      const float px1 = sx + 116.0f;
      const float py1 = sy + 16.0f;
      if (rects_overlap(px0, py0, px1, py1, card.x0, card.y0, card.x1, card.y1)) {
        if (push_down) {
          sy = std::min(max_y, card.y1 + 22.0f);
        } else {
          sy = std::max(min_y, card.y0 - 22.0f);
        }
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

  // Lightly separate any overlapping visible pins so labels remain crisp and clickable.
  for (int pass = 0; pass < 2; ++pass) {
    for (int i = 0; i < kHotspotCount; ++i) {
      auto& a = cached_pins_[static_cast<size_t>(i)];
      if (!a.visible) continue;
      for (int j = i + 1; j < kHotspotCount; ++j) {
        auto& b = cached_pins_[static_cast<size_t>(j)];
        if (!b.visible) continue;
        if (std::fabs(a.x_log - b.x_log) < 110.0f && std::fabs(a.y_log - b.y_log) < 34.0f) {
          const float nudge = 0.5f * (34.0f - std::fabs(a.y_log - b.y_log)) + 1.0f;
          if (a.y_log <= b.y_log) {
            a.y_log = std::clamp(a.y_log - nudge, min_y, max_y);
            b.y_log = std::clamp(b.y_log + nudge, min_y, max_y);
          } else {
            a.y_log = std::clamp(a.y_log + nudge, min_y, max_y);
            b.y_log = std::clamp(b.y_log - nudge, min_y, max_y);
          }
          // Re-enforce bottom card clearance after separation.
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
          clamp_above_bottom(a);
          clamp_above_bottom(b);
        }
      }
    }
  }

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

  // Refresh cached pin projections even if build_hud has not run yet this frame.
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

void Fm4AutovistaController::build_hud(ui::List& out_ui, uint32_t fb_w, uint32_t fb_h, const float view_proj[16],
                                       const drive::Vec3& car_pos, const drive::Quat& car_rot,
                                       const AutovistaVehicleSpecs& specs) const {
  if (fb_w == 0 || fb_h == 0) return;

  const float ui_scale = std::clamp(static_cast<float>(fb_h) / 720.0f, 1.0f, 3.0f);
  const float vw = static_cast<float>(fb_w) / ui_scale;
  const float vh = static_cast<float>(fb_h) / ui_scale;
  const size_t start_idx = out_ui.items().size();

  // Compute logical card bounds (guaranteed non-overlapping at 1280x720, 2560x1440, and narrower aspect ratios).
  constexpr float kMargin = 24.0f;
  const float tl_x0 = kMargin;
  const float tl_y0 = 20.0f;
  const float tl_w = std::min(510.0f, vw * 0.46f);
  const float tl_h = 128.0f;
  const float tl_x1 = tl_x0 + tl_w;
  const float tl_y1 = tl_y0 + tl_h;

  const float bl_x0 = kMargin;
  const float bl_w = std::min(560.0f, vw * 0.46f);
  const float bl_h = 138.0f;
  const float bl_y1 = vh - 22.0f;
  const float bl_y0 = bl_y1 - bl_h;
  const float bl_x1 = bl_x0 + bl_w;

  const float br_w = std::min(530.0f, vw * 0.43f);
  const float br_h = 188.0f;
  const float br_x1 = vw - kMargin;
  const float br_x0 = br_x1 - br_w;
  const float br_y1 = vh - 22.0f;
  const float br_y0 = br_y1 - br_h;

  const RectF tl_guard{tl_x0 - 8.0f, tl_y0 - 8.0f, tl_x1 + 8.0f, tl_y1 + 8.0f};
  const RectF bl_guard{bl_x0 - 8.0f, bl_y0 - 8.0f, bl_x1 + 8.0f, bl_y1 + 8.0f};
  const RectF br_guard{br_x0 - 8.0f, br_y0 - 8.0f, br_x1 + 8.0f, br_y1 + 8.0f};

  // -------------------------------------------------------------------------
  // 1. Projected 3D Hotspot Pins on the car (drawn behind the corner glass cards).
  // -------------------------------------------------------------------------
  project_pins(view_proj, car_pos, car_rot, fb_w, fb_h, tl_guard, bl_guard, br_guard);

  const float pulse = 0.5f + 0.5f * std::sin(time_sec_ * 4.2f);
  for (int i = 0; i < kHotspotCount; ++i) {
    const auto& pin = cached_pins_[static_cast<size_t>(i)];
    if (!pin.visible) continue;
    const bool active = (i == active_hotspot_);
    const float cx = pin.x_log;
    const float cy = pin.y_log;

    // Outer subtle glow / pulse ring.
    const float outer_r = active ? (15.5f + 2.5f * pulse) : 12.5f;
    out_ui.circle(cx, cy, outer_r + 2.5f, ui::fade(active ? kColCrimsonBright : ui::rgba(14, 18, 26, 255), active ? 0.34 : 0.60));
    out_ui.arc(cx, cy, outer_r, active ? 2.4f : 1.6f, 0.0f, kTwoPi - 0.01f,
               active ? kColCrimsonBright : ui::rgba(220, 228, 240, 200));

    // Inner rotated diamond accent.
    const float d = active ? 8.5f : 6.8f;
    out_ui.line(cx, cy - d, cx + d, cy, 1.8f, active ? kColTextHi : ui::rgba(210, 220, 236, 210));
    out_ui.line(cx + d, cy, cx, cy + d, 1.8f, active ? kColTextHi : ui::rgba(210, 220, 236, 210));
    out_ui.line(cx, cy + d, cx - d, cy, 1.8f, active ? kColTextHi : ui::rgba(210, 220, 236, 210));
    out_ui.line(cx - d, cy, cx, cy - d, 1.8f, active ? kColTextHi : ui::rgba(210, 220, 236, 210));
    out_ui.circle(cx, cy, active ? 7.2f : 6.0f, active ? kColCrimson : ui::rgba(16, 22, 32, 230));

    char num_buf[4];
    std::snprintf(num_buf, sizeof(num_buf), "%d", i + 1);
    ui::TextStyle nst{};
    nst.size = 9.5f;
    nst.color = kColTextHi;
    nst.align = ui::Align::kCenter;
    out_ui.text(cx, cy - 4.8f, num_buf, nst);

    // Crisp label pill beside the pin.
    ui::TextStyle lst{};
    lst.size = 10.0f;
    lst.color = active ? kColTextHi : kColTextMid;
    const char* short_lbl = kHotspots[static_cast<size_t>(i)].short_label;
    const float lw = std::clamp(ui::List::measure(short_lbl, lst) + 16.0f, 64.0f, 108.0f);
    const float lx0 = cx + outer_r + 6.0f;
    const float lx1 = std::min(vw - 12.0f, lx0 + lw);
    const float ly0 = cy - 11.0f;
    const float ly1 = cy + 11.0f;
    if (lx1 - lx0 >= 40.0f) {
      out_ui.rect(lx0, ly0, lx1, ly1, active ? ui::rgba(18, 22, 30, 236) : ui::rgba(12, 16, 24, 206), 4.0f);
      out_ui.frame(lx0, ly0, lx1, ly1, active ? kColCrimsonBright : ui::rgba(255, 255, 255, 44), active ? 1.4f : 1.0f,
                   4.0f);
      out_ui.text(lx0 + 7.0f, ly0 + 5.5f, fit_text_width(short_lbl, lst, (lx1 - lx0) - 12.0f), lst);
    }
  }

  // -------------------------------------------------------------------------
  // 2. Top-Left Card: FM4 AUTOVISTA badge + car identity + 1..5 hotspot pills.
  // -------------------------------------------------------------------------
  out_ui.shadow(tl_x0, tl_y0, tl_x1, tl_y1, ui::rgba(0, 0, 0, 140), 8.0f, 8.0f);
  out_ui.rect(tl_x0, tl_y0, tl_x1, tl_y1, kColGlassTop, 8.0f, kColGlassBot);
  out_ui.frame(tl_x0, tl_y0, tl_x1, tl_y1, kColBorder, 1.0f, 8.0f);
  out_ui.rect(tl_x0, tl_y0 + 6.0f, tl_x0 + 4.0f, tl_y1 - 6.0f, kColCrimson, 2.0f);

  // Badge row.
  const float badge_x = tl_x0 + 16.0f;
  const float badge_y = tl_y0 + 12.0f;
  out_ui.rect(badge_x, badge_y, badge_x + 118.0f, badge_y + 20.0f, kColCrimson, 3.0f);
  ui::TextStyle bst{};
  bst.size = 10.5f;
  bst.color = kColTextHi;
  bst.align = ui::Align::kCenter;
  out_ui.text(badge_x + 59.0f, badge_y + 5.0f, "FM4 AUTOVISTA", bst);

  const char* lod_tag = specs.is_slod ? "[SLOD HERO]" : "[SHOWROOM]";
  const float tag_x0 = badge_x + 126.0f;
  const float tag_w = specs.is_slod ? 94.0f : 92.0f;
  out_ui.rect(tag_x0, badge_y, tag_x0 + tag_w, badge_y + 20.0f,
              specs.is_slod ? ui::rgba(198, 28, 42, 54) : ui::rgba(32, 42, 58, 220), 3.0f);
  out_ui.frame(tag_x0, badge_y, tag_x0 + tag_w, badge_y + 20.0f,
               specs.is_slod ? kColCrimsonBright : ui::rgba(255, 255, 255, 48), 1.0f, 3.0f);
  ui::TextStyle tst{};
  tst.size = 9.5f;
  tst.color = specs.is_slod ? ui::rgba(255, 214, 218, 255) : kColTextMid;
  tst.align = ui::Align::kCenter;
  out_ui.text(tag_x0 + 0.5f * tag_w, badge_y + 5.2f, lod_tag, tst);

  // Make & Year right-aligned on the badge row.
  std::string make_year;
  if (!specs.make_name.empty()) make_year = upper_ascii(specs.make_name);
  if (specs.year > 1900) {
    if (!make_year.empty()) make_year += "  ";
    make_year += std::to_string(specs.year);
  }
  if (!make_year.empty()) {
    ui::TextStyle myst{};
    myst.size = 11.0f;
    myst.color = kColTextDim;
    myst.align = ui::Align::kRight;
    const float max_my_w = std::max(40.0f, (tl_x1 - 16.0f) - (tag_x0 + tag_w + 10.0f));
    out_ui.text(tl_x1 - 16.0f, badge_y + 4.5f, fit_text_width(make_year, myst, max_my_w), myst);
  }

  // Car display name.
  const std::string car_title =
      specs.display_name.empty() ? std::string("FORZA SHOWROOM VEHICLE") : upper_ascii(specs.display_name);
  ui::TextStyle ctitle_st{};
  ctitle_st.size = 23.0f;
  ctitle_st.color = kColTextHi;
  out_ui.text(tl_x0 + 16.0f, tl_y0 + 42.0f, fit_text_width(car_title, ctitle_st, tl_w - 32.0f), ctitle_st);

  // 5 Hotspot selector pills (1..5).
  const float pills_x0 = tl_x0 + 16.0f;
  const float pills_y0 = tl_y0 + 82.0f;
  const float pills_h = 30.0f;
  const float pill_gap = 6.0f;
  const float pills_total_w = tl_w - 32.0f;
  const float pill_w = (pills_total_w - pill_gap * static_cast<float>(kHotspotCount - 1)) /
                       static_cast<float>(kHotspotCount);

  for (int i = 0; i < kHotspotCount; ++i) {
    const float px0 = pills_x0 + static_cast<float>(i) * (pill_w + pill_gap);
    const float px1 = px0 + pill_w;
    const float py0 = pills_y0;
    const float py1 = pills_y0 + pills_h;
    const bool active = (i == active_hotspot_);

    out_ui.rect(px0, py0, px1, py1, active ? kColCrimson : kColPillIdle, 4.0f,
                active ? ui::rgba(156, 20, 32, 255) : ui::rgba(18, 24, 34, 232));
    out_ui.frame(px0, py0, px1, py1, active ? kColCrimsonBright : ui::rgba(255, 255, 255, 34), 1.0f, 4.0f);

    ui::TextStyle pst{};
    pst.size = 10.5f;
    pst.color = active ? kColTextHi : kColTextMid;
    pst.align = ui::Align::kCenter;
    out_ui.text(0.5f * (px0 + px1), py0 + 9.5f,
                fit_text_width(kHotspots[static_cast<size_t>(i)].pill_label, pst, pill_w - 10.0f), pst);

    cached_pill_rects_px_[static_cast<size_t>(i)] = {px0 * ui_scale, py0 * ui_scale, px1 * ui_scale, py1 * ui_scale};
  }
  has_cached_pills_ = true;

  // -------------------------------------------------------------------------
  // 3. Bottom-Left Card: Active Hotspot Title + Narrator Subtitle Commentary.
  // -------------------------------------------------------------------------
  const auto& active_hs = kHotspots[static_cast<size_t>(std::clamp(active_hotspot_, 0, kHotspotCount - 1))];
  out_ui.shadow(bl_x0, bl_y0, bl_x1, bl_y1, ui::rgba(0, 0, 0, 145), 8.0f, 8.0f);
  out_ui.rect(bl_x0, bl_y0, bl_x1, bl_y1, kColGlassTop, 8.0f, kColGlassBot);
  out_ui.frame(bl_x0, bl_y0, bl_x1, bl_y1, kColBorder, 1.0f, 8.0f);
  out_ui.rect(bl_x0 + 8.0f, bl_y0, bl_x1 - 8.0f, bl_y0 + 3.0f, kColCrimson, 1.5f);

  char hs_idx_buf[24];
  std::snprintf(hs_idx_buf, sizeof(hs_idx_buf), "HOTSPOT 0%d / 0%d", active_hotspot_ + 1, kHotspotCount);
  ui::TextStyle idx_st{};
  idx_st.size = 10.5f;
  idx_st.color = kColCrimsonBright;
  const float idx_w = out_ui.text(bl_x0 + 16.0f, bl_y0 + 14.0f, hs_idx_buf, idx_st);

  ui::TextStyle htitle_st{};
  htitle_st.size = 14.5f;
  htitle_st.color = kColTextHi;
  out_ui.text(bl_x0 + 26.0f + idx_w, bl_y0 + 11.5f,
              fit_text_width(active_hs.title, htitle_st, bl_w - 42.0f - idx_w), htitle_st);

  out_ui.line(bl_x0 + 16.0f, bl_y0 + 36.0f, bl_x1 - 16.0f, bl_y0 + 36.0f, 1.0f, kColDivider);

  ui::TextStyle cap_st{};
  cap_st.size = 12.2f;
  cap_st.color = kColTextMid;
  cap_st.keep_case = true;
  const auto cap_lines = wrap_text_lines(active_hs.narrator_caption, cap_st, bl_w - 32.0f, 3);
  for (size_t li = 0; li < cap_lines.size(); ++li) {
    out_ui.text(bl_x0 + 16.0f, bl_y0 + 45.0f + static_cast<float>(li) * 19.5f, cap_lines[li], cap_st);
  }

  // Bottom strip: live engine revving bar when revving, else narration subtitle cue.
  const float rev_y0 = bl_y1 - 24.0f;
  if (engine_rev_pulse_ > 0.015f) {
    ui::TextStyle rst{};
    rst.size = 10.0f;
    rst.color = kColCrimsonBright;
    out_ui.text(bl_x0 + 16.0f, rev_y0 + 4.0f, "REVVING ENGINE", rst);

    const float bar_x0 = bl_x0 + 16.0f + ui::List::measure("REVVING ENGINE", rst) + 12.0f;
    const float bar_x1 = bl_x1 - 16.0f;
    const float bar_y0 = rev_y0 + 5.0f;
    const float bar_y1 = rev_y0 + 13.0f;
    out_ui.rect(bar_x0, bar_y0, bar_x1, bar_y1, ui::rgba(32, 38, 50, 230), 3.0f);
    const float fill = std::clamp(engine_rev_rpm_norm(), 0.05f, 1.0f);
    out_ui.rect(bar_x0, bar_y0, bar_x0 + (bar_x1 - bar_x0) * fill, bar_y1, kColCrimson, 3.0f, kColCrimsonBright);
  } else {
    ui::TextStyle sub_st{};
    sub_st.size = 9.5f;
    sub_st.color = kColTextDim;
    out_ui.text(bl_x0 + 16.0f, rev_y0 + 5.0f,
                fit_text_width("AUTOVISTA TOUR COMMENTARY  //  DRAG TO ORBIT  //  SCROLL TO ZOOM", sub_st, bl_w - 32.0f),
                sub_st);
  }

  // -------------------------------------------------------------------------
  // 4. Bottom-Right Card: Vehicle Specification Sheet + Panel State + Controls.
  // -------------------------------------------------------------------------
  out_ui.shadow(br_x0, br_y0, br_x1, br_y1, ui::rgba(0, 0, 0, 145), 8.0f, 8.0f);
  out_ui.rect(br_x0, br_y0, br_x1, br_y1, kColGlassTop, 8.0f, kColGlassBot);
  out_ui.frame(br_x0, br_y0, br_x1, br_y1, kColBorder, 1.0f, 8.0f);
  out_ui.rect(br_x0 + 8.0f, br_y0, br_x1 - 8.0f, br_y0 + 3.0f, kColCrimson, 1.5f);

  ui::TextStyle shdr_st{};
  shdr_st.size = 11.5f;
  shdr_st.color = kColTextHi;
  out_ui.text(br_x0 + 16.0f, br_y0 + 14.0f, "VEHICLE SPECIFICATIONS", shdr_st);

  // Forza Class + PI badge (top-right of spec card).
  const std::string cls_str = specs.car_class.empty() ? std::string("S") : upper_ascii(specs.car_class);
  const float pi_x1 = br_x1 - 16.0f;
  const float pi_x0 = pi_x1 - 46.0f;
  const float cls_x1 = pi_x0;
  const float cls_x0 = cls_x1 - 28.0f;
  const float badge_top = br_y0 + 9.0f;
  const float badge_bot = br_y0 + 30.0f;

  out_ui.rect(cls_x0, badge_top, cls_x1, badge_bot, class_badge_color(cls_str), 3.0f);
  out_ui.rect(pi_x0, badge_top, pi_x1, badge_bot, ui::rgba(238, 242, 248, 255), 3.0f);
  ui::TextStyle clst{};
  clst.size = 12.0f;
  clst.color = kColTextHi;
  clst.align = ui::Align::kCenter;
  out_ui.text(0.5f * (cls_x0 + cls_x1), badge_top + 4.5f, cls_str, clst);

  char pi_buf[16];
  if (specs.performance_index > 0) {
    std::snprintf(pi_buf, sizeof(pi_buf), "%d", specs.performance_index);
  } else {
    std::snprintf(pi_buf, sizeof(pi_buf), "---");
  }
  ui::TextStyle pist{};
  pist.size = 12.0f;
  pist.color = ui::rgba(14, 18, 26, 255);
  pist.align = ui::Align::kCenter;
  out_ui.text(0.5f * (pi_x0 + pi_x1), badge_top + 4.5f, pi_buf, pist);

  out_ui.line(br_x0 + 16.0f, br_y0 + 37.0f, br_x1 - 16.0f, br_y0 + 37.0f, 1.0f, kColDivider);

  // 2x2 Specification grid (Power, Weight, Drivetrain, Layout).
  const float col0_x = br_x0 + 16.0f;
  const float col_w = (br_w - 44.0f) * 0.5f;
  const float col1_x = col0_x + col_w + 12.0f;

  auto draw_spec_cell = [&](float x, float y, const char* label, const std::string& value, const char* fallback) {
    ui::TextStyle lst{};
    lst.size = 9.5f;
    lst.color = kColTextDim;
    out_ui.text(x, y, label, lst);

    ui::TextStyle vst{};
    vst.size = 13.0f;
    vst.color = kColTextHi;
    const std::string display_val = value.empty() ? std::string(fallback) : upper_ascii(value);
    out_ui.text(x, y + 13.5f, fit_text_width(display_val, vst, col_w), vst);
  };

  draw_spec_cell(col0_x, br_y0 + 44.0f, "POWER", specs.power_label, "FACTORY SPEC");
  draw_spec_cell(col1_x, br_y0 + 44.0f, "WEIGHT", specs.weight_label, "FACTORY SPEC");
  draw_spec_cell(col0_x, br_y0 + 81.0f, "DRIVETRAIN", specs.drivetrain, "RWD");
  draw_spec_cell(col1_x, br_y0 + 81.0f, "LAYOUT", specs.layout, "FRONT-MID");

  // Articulated Panels state strip ([HOOD] [DOORS] [TRUNK]).
  const float pan_y0 = br_y0 + 120.0f;
  ui::TextStyle pan_lbl{};
  pan_lbl.size = 9.5f;
  pan_lbl.color = kColTextDim;
  out_ui.text(br_x0 + 16.0f, pan_y0 + 7.5f, "PANELS", pan_lbl);

  const float chips_x0 = br_x0 + 76.0f;
  const float chips_w = (br_x1 - 16.0f) - chips_x0;
  const float chip_gap = 8.0f;
  const float chip_w = (chips_w - 2.0f * chip_gap) / 3.0f;

  auto draw_panel_chip = [&](int slot, const char* name, float open_val) {
    const float cx0 = chips_x0 + static_cast<float>(slot) * (chip_w + chip_gap);
    const float cx1 = cx0 + chip_w;
    const float cy0 = pan_y0;
    const float cy1 = pan_y0 + 25.0f;
    const bool is_open = open_val > 0.15f;

    out_ui.rect(cx0, cy0, cx1, cy1, is_open ? ui::rgba(198, 28, 42, 46) : ui::rgba(22, 28, 40, 220), 4.0f);
    out_ui.frame(cx0, cy0, cx1, cy1, is_open ? kColPanelOpen : kColPanelShut, 1.0f, 4.0f);

    // Subtle open-progress indicator bar along bottom of chip.
    if (open_val > 0.01f) {
      out_ui.rect(cx0 + 2.0f, cy1 - 3.0f, cx0 + 2.0f + (chip_w - 4.0f) * std::clamp(open_val, 0.0f, 1.0f), cy1 - 1.0f,
                  kColPanelOpen, 1.0f);
    }

    char cbuf[32];
    std::snprintf(cbuf, sizeof(cbuf), "%s: %s", name, is_open ? "OPEN" : "SHUT");
    ui::TextStyle cst{};
    cst.size = 9.5f;
    cst.color = is_open ? kColTextHi : kColTextDim;
    cst.align = ui::Align::kCenter;
    out_ui.text(0.5f * (cx0 + cx1), cy0 + 6.5f, fit_text_width(cbuf, cst, chip_w - 8.0f), cst);
  };

  draw_panel_chip(0, "HOOD", cur_hood_open_);
  draw_panel_chip(1, "DOORS", std::max(cur_door_left_open_, cur_door_right_open_));
  draw_panel_chip(2, "TRUNK", cur_trunk_open_);

  // Controls footer band.
  const float foot_y0 = br_y1 - 28.0f;
  out_ui.rect(br_x0 + 1.0f, foot_y0, br_x1 - 1.0f, br_y1 - 1.0f, ui::rgba(6, 9, 14, 215), 6.0f);
  out_ui.line(br_x0 + 12.0f, foot_y0, br_x1 - 12.0f, foot_y0, 1.0f, kColDivider);

  constexpr std::string_view kControlsHint =
      "[SPACE/R] REV ENGINE  [O] OPEN ALL  [1-5 / TAB] HOTSPOTS  [F8] EXIT";
  ui::TextStyle hst{};
  hst.size = 9.5f;
  hst.color = kColTextMid;
  hst.align = ui::Align::kCenter;
  const float max_hint_w = br_w - 20.0f;
  const float measured_hint = ui::List::measure(kControlsHint, hst);
  if (measured_hint > max_hint_w && measured_hint > 1.0f) {
    hst.size = std::max(7.8f, hst.size * (max_hint_w / measured_hint));
  }
  out_ui.text(0.5f * (br_x0 + br_x1), foot_y0 + 9.0f, fit_text_width(kControlsHint, hst, max_hint_w), hst);

  out_ui.scale_from(start_idx, ui_scale);
}

}  // namespace carview
