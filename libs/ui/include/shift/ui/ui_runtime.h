// Backend-neutral UI runtime interface (UI-01).
// Headless C++20 with zero Vulkan, SDL, or title-specific gameplay dependencies.
// Implemented by AnarkUiRuntime (Xbox 360 ForzaTech UI4) today, and ready for
// Scaleform/UI5 (Xbox One) or custom/HTML racing UIs in future cartridges.
#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "shift/ui/aspect_layout.h"

namespace shift::ui {

struct UiCanvasFrame {
  float width = 1280.0f;
  float height = 720.0f;
  float safe_zone = 0.0f;   // 0.0 .. 0.10 fractional inset
  float hud_scale = 1.0f;   // 0.80 .. 1.20 HUD scale factor
  bool lock_16_9 = false;   // when true on >16:9 displays, center-lock anchored HUD bounds to 16:9

  AspectLayout aspect_layout() const {
    return AspectLayout::compute(width, height, safe_zone, hud_scale, lock_16_9);
  }
};

enum class UiDrawKind : uint8_t {
  kQuad = 0,
  kPolygon = 1,
  kText = 2,
  kClipPush = 3,
  kClipPop = 4,
};

enum class UiBlendMode : uint8_t {
  kAlpha = 0,
  kAdditive = 1,
  kMultiply = 2,
};

// Backend-neutral draw command emitted by any IUiRuntime implementation.
struct UiDrawCommand {
  UiDrawKind kind = UiDrawKind::kQuad;
  UiBlendMode blend = UiBlendMode::kAlpha;
  int node_index = -1;
  std::string node_name;
  float depth_z = 0.0f;

  // Screen-space projected quad corners (TL, TR, BR, BL) in canvas pixels (y down).
  std::array<std::array<float, 2>, 4> quad_corners{};
  // Non-quad polygon vertices (kPolygon, UI-04) in screen-space canvas pixels.
  std::vector<std::array<float, 2>> polygon_points;
  // Axis-aligned bounding box [x0, y0, x1, y1] (used by kQuad, kText, kClipPush).
  std::array<float, 4> bounds{};

  // Color & material (RGBA 0..1).
  std::array<float, 4> color{1.0f, 1.0f, 1.0f, 1.0f};
  std::string tex0_path;
  std::string mask_path;  // optional secondary mask texture (UI-05)
  std::array<float, 2> uv_offset{0.0f, 0.0f};
  std::array<float, 2> uv_scale{1.0f, 1.0f};
  float uv_rotation = 0.0f;
  bool border_transparent = false;  // address mode 4 vs clamp/repeat
  bool repeat_uv = false;

  // Text payload (kText).
  std::string text;
  std::string font_name;
  float font_size = 24.0f;
  uint8_t horz_align = 0;  // 0=L, 1=C, 2=R
  uint8_t vert_align = 1;  // 0=T, 1=M, 2=B
  bool word_wrap = false;
  float wrap_width_px = -1.0f;
  bool has_shadow = false;
  std::array<float, 4> shadow_color{0.0f, 0.0f, 0.0f, 0.0f};
  std::array<float, 2> shadow_offset{0.0f, 0.0f};
};

// Typed view-model bound to declarative UI contracts & behaviors (UI-07).
struct UiViewModel {
  std::unordered_map<std::string, std::string> strings;
  std::unordered_map<std::string, float> numbers;
  std::unordered_map<std::string, bool> flags;
  std::unordered_map<std::string, std::string> states;

  void set_string(std::string_view key, std::string val) { strings[std::string(key)] = std::move(val); }
  void set_number(std::string_view key, float val) { numbers[std::string(key)] = val; }
  void set_flag(std::string_view key, bool val) { flags[std::string(key)] = val; }
  void set_state(std::string_view key, std::string val) { states[std::string(key)] = std::move(val); }
};

enum class UiInputAction : uint8_t {
  kUp = 0,
  kDown = 1,
  kLeft = 2,
  kRight = 3,
  kAccept = 4,
  kBack = 5,
  kTabPrev = 6,
  kTabNext = 7,
  kCustom = 8,
};

struct UiInputEvent {
  UiInputAction action = UiInputAction::kAccept;
  std::string custom_event;  // e.g. "FOCUS", "BLUR", "START_OUTRO"
  int target_owner = -1;
};

// Abstract racing UI runtime boundary (UI-01).
class IUiRuntime {
 public:
  virtual ~IUiRuntime() = default;

  virtual std::string_view runtime_name() const = 0;
  virtual bool has_scene() const = 0;
  virtual std::string_view active_scene_name() const = 0;

  virtual void bind_view_model(const UiViewModel& vm) = 0;
  virtual int dispatch_input(const UiInputEvent& ev) = 0;
  virtual void step(float dt_seconds) = 0;
  virtual void emit_draw_list(const UiCanvasFrame& frame, std::vector<UiDrawCommand>& out) const = 0;
};

}  // namespace shift::ui
