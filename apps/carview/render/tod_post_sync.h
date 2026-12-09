// Title-agnostic Time-of-Day & PostZone frame synchronization helpers extracted
// from the proven reference drive_world_sync pipeline.
#pragma once

namespace world {
struct PostZoneBlender;
struct TodState;
struct TodSystem;
struct TrackPostConfig;
}  // namespace world

namespace carview {

// Applies blended regional Fog_Templates.xml multipliers to `tod` before uploading to GPU.
void apply_zone_fog_to_tod(world::TodState& tod, const world::PostZoneBlender& zone_blender);

// Applies localized tunnel lighting darkening and TrackSettings.xml SunSize clamps.
void apply_tunnel_and_sun_bounds_to_tod(world::TodState& tod, const world::TrackPostConfig& cfg, float tunnel_blend);

// Returns the most recent tunnel enclosure blend factor [0..1] for downstream title calibration.
float active_tunnel_blend();

// Normalizes horizontal TrackSettings.xml wind direction XZ with a finite +X fallback.
void normalize_wind_direction_xz(const world::TrackPostConfig& cfg, float& out_wx, float& out_wz);

// Advances PostZoneBlender on positive dt, holding smoothly on dt <= 0 unless `snap` is requested.
void update_post_zone_blender(world::PostZoneBlender& zone_blender, const world::TodSystem& tod_system, float game_x,
                              float game_z, float dt_sec, bool snap);

}  // namespace carview
