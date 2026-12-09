// Title-agnostic Time-of-Day & PostZone frame synchronization helpers.
#include "render/tod_post_sync.h"

#include <algorithm>
#include <cmath>

#include "world/tod.h"

namespace carview {
namespace {
float g_active_tunnel_blend = 0.0f;
}  // namespace

float active_tunnel_blend() {
  return g_active_tunnel_blend;
}

void apply_zone_fog_to_tod(world::TodState& tod, const world::PostZoneBlender& zone_blender) {
  const auto& ft = zone_blender.fog;
  for (int k = 0; k < 3; ++k) {
    tod.fog_color[k] *= ft.color[k];
    tod.fog_sun_scatter_color[k] *= ft.sun_scatter_color[k];
  }
  tod.fog_density *= ft.density;
  tod.fog_start *= ft.start_distance;
  tod.fog_sun_scatter_power *= ft.sun_scatter_power;
  if (ft.has_sun_scatter_start) {
    tod.fog_sun_scatter_start = std::max(0.0f, ft.sun_scatter_start_distance);
  }
  if (ft.has_sun_scatter_rampup) {
    tod.fog_sun_scatter_rampup = std::max(1.0f, ft.sun_scatter_rampup_distance);
  }
  tod.fog_height_fade_amount *= ft.height_fade_amount;
  tod.fog_height_fade_start *= ft.height_fade_start;
  tod.fog_height_fade_end *= ft.height_fade_end;
}

void apply_tunnel_and_sun_bounds_to_tod(world::TodState& tod, const world::TrackPostConfig& cfg, float tunnel_blend) {
  const float t = std::clamp(tunnel_blend, 0.0f, 1.0f);
  g_active_tunnel_blend = t;
  if (t > 0.001f) {
    const float sun_keep = 1.0f - 0.86f * t;
    const float car_sun_keep = 1.0f - 0.82f * t;
    const float world_sky_keep = 1.0f - 0.62f * t;
    const float world_gnd_keep = 1.0f - 0.48f * t;
    const float car_sky_keep = 1.0f - 0.58f * t;
    const float car_gnd_keep = 1.0f - 0.42f * t;
    for (int k = 0; k < 3; ++k) {
      tod.sun_color[k] *= sun_keep;
      tod.car_sun_color[k] *= car_sun_keep;
      tod.hl_top[k] *= world_sky_keep;
      tod.hl_bottom[k] *= world_gnd_keep;
      tod.car_hl_top[k] *= car_sky_keep;
      tod.car_hl_bottom[k] *= car_gnd_keep;
    }
    tod.shadow_intensity *= (1.0f - 0.70f * t);
  }
  if (cfg.sun_size_max >= cfg.sun_size_min && cfg.sun_size_max > 0.0f) {
    tod.sun_object_size = std::clamp(tod.sun_object_size, cfg.sun_size_min, cfg.sun_size_max);
  }
}

void normalize_wind_direction_xz(const world::TrackPostConfig& cfg, float& out_wx, float& out_wz) {
  const float wx_raw = std::isfinite(cfg.wind_dir[0]) ? cfg.wind_dir[0] : 1.0f;
  const float wz_raw = std::isfinite(cfg.wind_dir[2]) ? cfg.wind_dir[2] : 0.0f;
  const float wlen = std::sqrt(wx_raw * wx_raw + wz_raw * wz_raw);
  if (wlen > 1e-4f) {
    out_wx = wx_raw / wlen;
    out_wz = wz_raw / wlen;
  } else {
    out_wx = 1.0f;
    out_wz = 0.0f;
  }
}

void update_post_zone_blender(world::PostZoneBlender& zone_blender, const world::TodSystem& tod_system, float game_x,
                              float game_z, float dt_sec, bool snap) {
  if (!zone_blender.initialized || snap) {
    zone_blender.update(tod_system.zones, tod_system.post_config, game_x, game_z, 0.0f, true);
  } else if (dt_sec > 0.0f) {
    zone_blender.update(tod_system.zones, tod_system.post_config, game_x, game_z, dt_sec, false);
  }
}

}  // namespace carview
