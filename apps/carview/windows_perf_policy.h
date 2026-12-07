// Windows/desktop presentation VSync/pacer policy and MAX LOD world-gather radius policy.
#pragma once

#include <cstdint>
#include <string>

#include "render_modern.h"

namespace carview::modern {

// Resolves the Vulkan swapchain present mode. When `prefer_mailbox_for_fifo` is true
// (Windows DWM and high-refresh Android displays), a requested FIFO VSync promotes to
// tear-free triple-buffered MAILBOX when available, paired with FramePacer at display_hz
// to eliminate multi-VBlank vkWaitForFences sawtooth hitches.
VSync choose_present_vsync(VSync requested, uint32_t available_mask, bool prefer_mailbox_for_fifo);

// Computes the CPU FramePacer interval (seconds) for the active presentation mode.
// When FIFO VSync was promoted to tear-free MAILBOX, caps the interval to at least
// 1 / display_hz (or slower if fps_cap < display_hz) so VSync stays refresh-locked
// without rendering excess discarded frames.
double effective_frame_pacer_interval(int fps_cap, double display_hz, VSync requested, VSync active);

// Returns true when hardware FIFO VSync already paces at or below the target rate and
// FramePacer should skip sleeping to avoid double-waiting against VSync.
bool should_skip_cpu_pacer(VSync active, int fps_cap, int display_hz, bool is_emscripten);

struct WorldLodRadii {
  double radius = 920.0;
  double far_radius = 3400.0;
  double uberlod_radius = 13000.0;
  double far_inner = 280.0;
  double far_inner_uberlod = 720.0;
  double prop_radius = 720.0;
  double tree_radius = 2100.0;
  double eff_lod0 = 150.0;
  double prop_near_radius = 360.0;
  double edge_start = 470.0;
  double edge_end = 550.0;
};

struct WorldLodInputs {
  bool is_android = false;
  bool low_preset = false;
  std::string preset_name;
  bool no_far = false;
  bool no_trees = false;
  double base_model = 920.0;
  double base_prop = 720.0;
  double base_tree = 2100.0;
  double regather_r = 120.0;
  double swap_lag_r = 50.0;
  double prop_lod0 = 150.0;
  double prop_lod_band = 40.0;
  double prop_edge_band = 80.0;
};

// Computes world gather radii and prop fade bands from GraphicsSettings.
// When `g.max_lod` is ON, expands full-detail near terrain/hill radius and MIDDIST
// coverage across the world basin so distant hills/mountains stay at max detail.
WorldLodRadii compute_world_lod_radii(const GraphicsSettings& g, const WorldLodInputs& in);

}  // namespace carview::modern
