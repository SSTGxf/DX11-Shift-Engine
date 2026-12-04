// Resolution-independent & ultrawide UI layout math (UI-13).
// Supports 16:9 (pixel-exact 720p -> 1080p/1440p/4K), 16:10, 21:9, 32:9, 4:3,
// and 19.5:9 (mobile) with uniform non-stretching scaling, configurable HUD
// scale (0.80..1.20), safe-zone inset (0.00..0.10), and 9-point corner/edge
// anchoring with zero overlap.
#pragma once

#include <array>
#include <cstdint>

namespace shift::ui {

enum class AspectCategory : uint8_t {
  k4x3 = 0,
  k16x10 = 1,
  k16x9 = 2,
  k19_5x9 = 3,
  k21x9 = 4,
  k32x9 = 5,
};

enum class UiAnchor : uint8_t {
  kTopLeft = 0,
  kTopCenter = 1,
  kTopRight = 2,
  kMiddleLeft = 3,
  kCenter = 4,
  kMiddleRight = 5,
  kBottomLeft = 6,
  kBottomCenter = 7,
  kBottomRight = 8,
};

struct UiRect {
  float x0 = 0.0f;
  float y0 = 0.0f;
  float x1 = 0.0f;
  float y1 = 0.0f;

  float width() const { return x1 - x0; }
  float height() const { return y1 - y0; }
  float center_x() const { return 0.5f * (x0 + x1); }
  float center_y() const { return 0.5f * (y0 + y1); }

  // Strict open-interval intersection test (touching edges do not count as overlap).
  bool overlaps(const UiRect& other, float eps = 1e-3f) const {
    return (x0 + eps < other.x1) && (other.x0 + eps < x1) && (y0 + eps < other.y1) && (other.y0 + eps < y1);
  }

  // Returns true if this rect lies completely inside `outer` within `eps` tolerance.
  bool contained_in(const UiRect& outer, float eps = 1e-2f) const {
    return (x0 >= outer.x0 - eps) && (y0 >= outer.y0 - eps) && (x1 <= outer.x1 + eps) && (y1 <= outer.y1 + eps);
  }
};

struct AspectLayout {
  static constexpr float kDesignWidth = 1280.0f;
  static constexpr float kDesignHeight = 720.0f;
  static constexpr float kDesignAspect = kDesignWidth / kDesignHeight;
  static constexpr float kMinHudScale = 0.80f;
  static constexpr float kMaxHudScale = 1.20f;
  static constexpr float kMinSafeZone = 0.00f;
  static constexpr float kMaxSafeZone = 0.10f;

  float viewport_w = kDesignWidth;
  float viewport_h = kDesignHeight;
  float safe_zone = 0.0f;
  float hud_scale = 1.0f;
  bool lock_16_9 = false;

  float aspect_ratio = kDesignAspect;
  AspectCategory category = AspectCategory::k16x9;
  float base_scale = 1.0f;     // uniform fit scale inside safe_rect before hud_scale
  float uniform_scale = 1.0f;  // non-stretching element scale (base_scale * hud_scale)

  UiRect safe_rect{0.0f, 0.0f, kDesignWidth, kDesignHeight};
  UiRect hud_bounds{0.0f, 0.0f, kDesignWidth, kDesignHeight};
  UiRect canvas_rect{0.0f, 0.0f, kDesignWidth, kDesignHeight};

  static AspectCategory classify_aspect(float width, float height);
  static float clamp_hud_scale(float scale);
  static float clamp_safe_zone(float safe_zone);

  static AspectLayout compute(float viewport_w, float viewport_h, float safe_zone = 0.0f, float hud_scale = 1.0f,
                              bool lock_16_9 = false);

  // Maps a 1280x720 top-left design coordinate into screen pixels (uniform, non-stretching).
  std::array<float, 2> map_canvas_point(float design_x, float design_y) const;

  // Maps a centered y-up Anark/UI4 scene coordinate (origin at 640, 360) into screen pixels (y down).
  std::array<float, 2> map_scene_point(float scene_x, float scene_y) const;

  // Maps a 1280x720 top-left design rectangle into screen pixels with uniform scaling.
  UiRect map_canvas_rect(float design_x0, float design_y0, float design_x1, float design_y1) const;

  // Returns the screen-space anchor reference point inside hud_bounds plus a scaled design-space offset.
  std::array<float, 2> pin_point(UiAnchor anchor, float offset_x_design = 0.0f, float offset_y_design = 0.0f) const;

  // Pins a widget of design-space size (design_w x design_h) to one of the 9 anchor points inside
  // hud_bounds with uniform non-stretching scale and scaled margins from the anchored edge(s).
  UiRect pin_rect(UiAnchor anchor, float design_w, float design_h, float margin_x_design = 0.0f,
                  float margin_y_design = 0.0f) const;
};

}  // namespace shift::ui
