#include "windows_perf_policy.h"

#include <algorithm>

namespace carview::modern {

VSync choose_present_vsync(VSync requested, uint32_t available_mask, bool prefer_mailbox_for_fifo) {
  VSync active = resolve_vsync(requested, available_mask);
  if (prefer_mailbox_for_fifo && requested == VSync::kFifo && (available_mask & vsync_bit(VSync::kMailbox)) != 0u) {
    active = VSync::kMailbox;
  }
  return active;
}

double effective_frame_pacer_interval(int fps_cap, double display_hz, VSync requested, VSync active) {
  const double safe_hz = display_hz > 1.0 ? display_hz : 60.0;
  if (requested == VSync::kFifo && active == VSync::kMailbox) {
    const double refresh_interval = 1.0 / safe_hz;
    if (fps_cap > 0) return std::max(refresh_interval, 1.0 / double(fps_cap));
    return refresh_interval;
  }
  return fps_cap_interval(fps_cap, display_hz);
}

bool should_skip_cpu_pacer(VSync active, int fps_cap, int display_hz, bool is_emscripten) {
  if (active != VSync::kFifo) return false;
  if (fps_cap == 0) return true;
  return fps_cap >= (is_emscripten ? 60 : std::max(60, display_hz));
}

WorldLodRadii compute_world_lod_radii(const GraphicsSettings& g, const WorldLodInputs& in) {
  const float lod_mul = g.model_lod == LodQuality::kLow      ? 0.55f
                        : g.model_lod == LodQuality::kMedium ? 0.80f
                        : g.model_lod == LodQuality::kUltra  ? 1.45f
                                                             : 1.0f;
  const double dist_mul = g.draw_distance == LodQuality::kLow      ? 0.60
                          : g.draw_distance == LodQuality::kMedium ? 0.80
                          : g.draw_distance == LodQuality::kUltra  ? 1.35
                                                                   : 1.0;

  double base_far = 3400.0;
  double base_uber = 13000.0;
  double base_tree = in.base_tree;
  double base_prop = in.base_prop;
  double base_model = in.base_model;
  double regather_r = in.regather_r;
  double swap_lag_r = in.swap_lag_r;
  bool is_fast = false;
  bool is_retail = false;

  if (in.is_android) {
    regather_r = 70.0;
    swap_lag_r = 30.0;
    is_fast = (in.preset_name == "low-power" || in.preset_name == "low_power" || in.preset_name == "ultra-low-30" ||
               in.preset_name == "performance-120" || in.preset_name == "performance_120");
    is_retail = (in.preset_name == "retail" || in.preset_name == "default" || in.preset_name.empty());
    base_far = is_fast ? 1800.0 : (in.low_preset ? 2400.0 : (is_retail ? 2600.0 : 3200.0));
    base_uber = is_fast ? 7500.0 : (in.low_preset ? 9000.0 : (is_retail ? 10000.0 : 12000.0));
    base_tree = is_fast ? 620.0 : (in.low_preset ? 720.0 : (is_retail ? 800.0 : 1150.0));
    base_prop = is_fast ? 300.0 : (in.low_preset ? 380.0 : (is_retail ? 440.0 : 540.0));
    base_model = is_fast ? 440.0 : (in.low_preset ? 520.0 : (is_retail ? 580.0 : 700.0));
  }

  WorldLodRadii out{};
  if (!in.no_far) {
    if (g.max_lod) {
      out.far_radius = in.is_android ? 12000.0 : 16000.0;
      out.uberlod_radius = in.is_android ? 14000.0 : 16000.0;
    } else {
      out.far_radius = std::clamp(base_far * dist_mul, 1500.0, 5200.0);
      out.uberlod_radius = std::clamp(base_uber * dist_mul, 6000.0, 16000.0);
    }
  } else {
    out.far_radius = 0.0;
    out.uberlod_radius = 0.0;
  }

  if (!in.no_trees) {
    out.tree_radius = g.max_lod ? (in.is_android ? 2400.0 : 4000.0) : std::clamp(base_tree * dist_mul, 500.0, 3200.0);
  } else {
    out.tree_radius = 0.0;
  }

  double lod0 = 0.0;
  double prop_r = 0.0;
  double near_safe = 0.0;
  if (in.is_android) {
    const double lod0_scale = is_fast ? 0.72 : (in.low_preset ? 0.88 : (is_retail ? 0.95 : 1.0));
    lod0 = std::clamp(in.prop_lod0 * lod0_scale * double(lod_mul), 65.0, 240.0);
    const double min_prop_r = lod0 + in.prop_lod_band + regather_r + swap_lag_r + 35.0;
    prop_r = g.max_lod ? std::clamp(std::max(base_prop * dist_mul, 850.0), 850.0, 1050.0)
                       : std::clamp(std::max(base_prop * dist_mul, min_prop_r), 280.0, 1050.0);
    out.radius = g.max_lod ? std::clamp(std::max(base_model * dist_mul, 1400.0), 1400.0, 1600.0)
                           : std::clamp(std::max(base_model * dist_mul, prop_r + 120.0), 420.0, 1400.0);
    near_safe = std::max(240.0, out.radius - regather_r - swap_lag_r);
  } else {
    prop_r = g.max_lod ? std::clamp(std::max(base_prop * dist_mul, 1200.0), 1200.0, 1400.0)
                       : std::clamp(base_prop * dist_mul, 320.0, 1050.0);
    out.radius = g.max_lod ? std::clamp(std::max(base_model * dist_mul, 2400.0), 2400.0, 2800.0)
                           : std::clamp(base_model * dist_mul, 420.0, 1400.0);
    near_safe = std::max(180.0, out.radius - regather_r - swap_lag_r);
    lod0 = std::clamp(in.prop_lod0 * double(lod_mul), 70.0, 240.0);
  }

  if (g.max_lod) {
    out.far_inner = std::max(280.0, near_safe * 0.72);
    out.far_inner_uberlod = std::max(out.far_inner + 120.0, near_safe - 100.0);
  } else {
    out.far_inner = std::min(280.0, std::max(110.0, near_safe * 0.45));
    out.far_inner_uberlod = std::clamp(near_safe - 100.0, out.far_inner + 100.0, 720.0);
  }
  out.prop_radius = prop_r;
  out.eff_lod0 = g.max_lod ? prop_r : lod0;
  out.prop_near_radius = out.eff_lod0 + in.prop_lod_band + regather_r + swap_lag_r;
  out.edge_end = std::max(out.eff_lod0 + in.prop_lod_band + 20.0, prop_r - regather_r - swap_lag_r);
  out.edge_start = std::max(out.eff_lod0 + in.prop_lod_band, out.edge_end - in.prop_edge_band);
  return out;
}

}  // namespace carview::modern
