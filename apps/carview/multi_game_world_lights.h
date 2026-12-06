// Data-driven world streetlamp & festival emissive fixture extractor for
// MultiGameGpuHost (emits omnidirectional night halos into glow_vb_ and fills
// unused frame.dyn_light_pos[0..5] dynamic point-light slots).
#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <span>

#include "world/world_backend.h"

namespace carview {

struct WorldGlowSpritePod {
  float pos_radius[4];
  float dir_inner[4];
  float color_outer[4];
  float extra[4];
};
static_assert(sizeof(WorldGlowSpritePod) == 64);

// Scans uploaded world VisualBatches for emissive streetlamps, building lamps,
// and festival floodlights, caching deduplicated 3D light fixtures per host.
void extract_world_light_fixtures(const void* host_key, std::span<const world::WorldVisualBatch> batches);

// Ingests real placed streetlamp/lamppost smashables from Ribbon_00/CollObjs.xml
// so open-world night towns and highways emit authentic elevated sodium halos
// and dynamic point lights.
void ingest_world_coll_obj_lights(const void* host_key, const std::filesystem::path& world_dir);

// Scales static daytime cubemap reflections down smoothly at night so glossy
// car paint and satin trim never reflect bright sunny skies under night ToD.
void compute_night_reflect_tint(float night_amt, float out_rgba[4]);

// Returns HDR emissive scale for a car lamp channel (boosts dark-lens rear
// tail/brake LEDs at night).
float compute_car_lamp_night_scale(uint8_t lamp_channel, float night_amt, bool hdr_post);

// Adjusts rear car lamp glow cones, radius, and depth bias so recessed
// taillights remain visible from chase-camera elevation at night.
void adjust_rear_lamp_glow(float local_z, uint8_t channel_mask, float night_factor, float& inner_cos, float& outer_cos,
                           float& gscale, float& radius_m, float& view_bias_m);

// Releases cached light fixtures when the owning MultiGameGpuHost is destroyed.
void clear_world_light_fixtures(const void* host_key);

// Fills remaining frame.dyn_light_pos/col slots [dyn_count..6) with the nearest
// active night world lights around the camera/player.
void fill_world_dyn_lights(const void* host_key, const float focus_xyz[3], float night_amt, float dyn_pos[6][4],
                           float dyn_col[6][4], int& dyn_count);

// Appends omnidirectional night glow halos for nearby streetlamp/festival
// fixtures into glow_vb_ up to max_sprites.
void append_world_glow_sprites(const void* host_key, const std::array<float, 3>& eye_xyz, float night_factor,
                               float hdr_scale, WorldGlowSpritePod* out_sprites, uint32_t& count, uint32_t max_sprites);

}  // namespace carview
