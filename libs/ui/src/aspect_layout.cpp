#include "shift/ui/aspect_layout.h"

#include <algorithm>
#include <cmath>

namespace shift::ui {

AspectCategory AspectLayout::classify_aspect(float width, float height) {
  const float w = std::max(width, 1.0f);
  const float h = std::max(height, 1.0f);
  const float a = w / h;
  if (a < 1.467f) return AspectCategory::k4x3;
  if (a < 1.689f) return AspectCategory::k16x10;
  if (a < 1.972f) return AspectCategory::k16x9;
  if (a < 2.260f) return AspectCategory::k19_5x9;
  if (a < 2.950f) return AspectCategory::k21x9;
  return AspectCategory::k32x9;
}

float AspectLayout::clamp_hud_scale(float scale) {
  if (!std::isfinite(scale)) return 1.0f;
  return std::clamp(scale, kMinHudScale, kMaxHudScale);
}

float AspectLayout::clamp_safe_zone(float sz) {
  if (!std::isfinite(sz)) return 0.0f;
  return std::clamp(sz, kMinSafeZone, kMaxSafeZone);
}

AspectLayout AspectLayout::compute(float viewport_w, float viewport_h, float safe_zone, float hud_scale,
                                   bool lock_16_9) {
  AspectLayout out{};
  out.viewport_w = (std::isfinite(viewport_w) && viewport_w > 1.0f) ? viewport_w : kDesignWidth;
  out.viewport_h = (std::isfinite(viewport_h) && viewport_h > 1.0f) ? viewport_h : kDesignHeight;
  out.safe_zone = clamp_safe_zone(safe_zone);
  out.hud_scale = clamp_hud_scale(hud_scale);
  out.lock_16_9 = lock_16_9;
  out.aspect_ratio = out.viewport_w / out.viewport_h;
  out.category = classify_aspect(out.viewport_w, out.viewport_h);

  const float inset_x = out.viewport_w * out.safe_zone;
  const float inset_y = out.viewport_h * out.safe_zone;
  out.safe_rect = {
      inset_x,
      inset_y,
      std::max(inset_x + 1.0f, out.viewport_w - inset_x),
      std::max(inset_y + 1.0f, out.viewport_h - inset_y),
  };

  const float usable_w = out.safe_rect.width();
  const float usable_h = out.safe_rect.height();

  if (out.lock_16_9 && (usable_w / usable_h) > kDesignAspect) {
    const float locked_w = usable_h * kDesignAspect;
    const float cx = out.safe_rect.center_x();
    out.hud_bounds = {cx - 0.5f * locked_w, out.safe_rect.y0, cx + 0.5f * locked_w, out.safe_rect.y1};
  } else {
    out.hud_bounds = out.safe_rect;
  }

  out.base_scale = std::min(usable_w / kDesignWidth, usable_h / kDesignHeight);
  out.uniform_scale = out.base_scale * out.hud_scale;

  const float cx = 0.5f * out.viewport_w;
  const float cy = 0.5f * out.viewport_h;
  const float half_cw = 0.5f * kDesignWidth * out.uniform_scale;
  const float half_ch = 0.5f * kDesignHeight * out.uniform_scale;
  out.canvas_rect = {cx - half_cw, cy - half_ch, cx + half_cw, cy + half_ch};
  return out;
}

std::array<float, 2> AspectLayout::map_canvas_point(float design_x, float design_y) const {
  const float cx = 0.5f * viewport_w;
  const float cy = 0.5f * viewport_h;
  return {
      cx + (design_x - 0.5f * kDesignWidth) * uniform_scale,
      cy + (design_y - 0.5f * kDesignHeight) * uniform_scale,
  };
}

std::array<float, 2> AspectLayout::map_scene_point(float scene_x, float scene_y) const {
  const float cx = 0.5f * viewport_w;
  const float cy = 0.5f * viewport_h;
  return {
      cx + scene_x * uniform_scale,
      cy - scene_y * uniform_scale,
  };
}

UiRect AspectLayout::map_canvas_rect(float design_x0, float design_y0, float design_x1, float design_y1) const {
  const auto p0 = map_canvas_point(design_x0, design_y0);
  const auto p1 = map_canvas_point(design_x1, design_y1);
  return {p0[0], p0[1], p1[0], p1[1]};
}

std::array<float, 2> AspectLayout::pin_point(UiAnchor anchor, float offset_x_design, float offset_y_design) const {
  const int idx = static_cast<int>(anchor);
  const int col = idx % 3;  // 0=L, 1=C, 2=R
  const int row = idx / 3;  // 0=T, 1=M, 2=B

  float x = hud_bounds.center_x();
  if (col == 0) x = hud_bounds.x0;
  else if (col == 2) x = hud_bounds.x1;

  float y = hud_bounds.center_y();
  if (row == 0) y = hud_bounds.y0;
  else if (row == 2) y = hud_bounds.y1;

  return {x + offset_x_design * uniform_scale, y + offset_y_design * uniform_scale};
}

UiRect AspectLayout::pin_rect(UiAnchor anchor, float design_w, float design_h, float margin_x_design,
                              float margin_y_design) const {
  const float sw = std::max(0.0f, design_w) * uniform_scale;
  const float sh = std::max(0.0f, design_h) * uniform_scale;
  const float mx = margin_x_design * uniform_scale;
  const float my = margin_y_design * uniform_scale;

  const int idx = static_cast<int>(anchor);
  const int col = idx % 3;
  const int row = idx / 3;

  float x0 = 0.0f;
  if (col == 0) x0 = hud_bounds.x0 + mx;
  else if (col == 1) x0 = hud_bounds.center_x() - 0.5f * sw + mx;
  else x0 = hud_bounds.x1 - mx - sw;

  float y0 = 0.0f;
  if (row == 0) y0 = hud_bounds.y0 + my;
  else if (row == 1) y0 = hud_bounds.center_y() - 0.5f * sh + my;
  else y0 = hud_bounds.y1 - my - sh;

  return {x0, y0, x0 + sw, y0 + sh};
}

}  // namespace shift::ui
