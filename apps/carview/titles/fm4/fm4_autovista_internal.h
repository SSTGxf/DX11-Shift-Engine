// Internal constants, hotspot presets, and text helpers shared across FM4 Autovista TUs.
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "shift/core/string_utils.h"
#include "titles/fm4/fm4_autovista.h"

namespace carview::fm4_autovista_detail {

inline constexpr float kPi = 3.14159265358979323846f;
inline constexpr float kTwoPi = 2.0f * kPi;

// FM4 Autovista dark slate + crimson translucent glass palette.
inline constexpr uint32_t kColCrimson = ui::rgba(198, 28, 42, 255);
inline constexpr uint32_t kColCrimsonBright = ui::rgba(232, 52, 66, 255);
inline constexpr uint32_t kColGlassTop = ui::rgba(14, 18, 26, 224);
inline constexpr uint32_t kColGlassBot = ui::rgba(8, 11, 17, 238);
inline constexpr uint32_t kColBorder = ui::rgba(255, 255, 255, 42);
inline constexpr uint32_t kColDivider = ui::rgba(255, 255, 255, 28);
inline constexpr uint32_t kColPillIdle = ui::rgba(24, 31, 44, 218);
inline constexpr uint32_t kColTextHi = ui::rgba(246, 248, 252, 255);
inline constexpr uint32_t kColTextMid = ui::rgba(202, 210, 224, 255);
inline constexpr uint32_t kColTextDim = ui::rgba(154, 166, 186, 255);
inline constexpr uint32_t kColPanelOpen = ui::rgba(238, 172, 46, 255);
inline constexpr uint32_t kColPanelShut = ui::rgba(74, 88, 108, 220);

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

inline constexpr std::array<HotspotPreset, kAutovistaHotspotCount> kHotspots = {{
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

inline std::string fit_text_width(std::string_view text, const ui::TextStyle& style, float max_width) {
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

inline std::vector<std::string> wrap_text_lines(std::string_view text, const ui::TextStyle& style, float max_width,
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
          if (pos < text.size()) rest.append(text.substr(pos));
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

inline uint32_t class_badge_color(std::string_view cls_raw) {
  const std::string c = shift::core::upper_ascii(cls_raw);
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

}  // namespace carview::fm4_autovista_detail
