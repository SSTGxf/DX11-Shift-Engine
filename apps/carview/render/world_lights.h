// Data-driven world streetlamp & festival emissive fixture extractor and night lighting helpers.
#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <span>
#include <vector>

#include "world/world.h"
#include "world/world_backend.h"

namespace carview {

struct WorldGlowSpritePod {
  float pos_radius[4];
  float dir_inner[4];
  float color_outer[4];
  float extra[4];
};
static_assert(sizeof(WorldGlowSpritePod) == 64);

void extract_world_light_fixtures(const void* host_key, std::span<const world::WorldVisualBatch> batches);
void ingest_world_coll_obj_lights(const void* host_key, const std::filesystem::path& world_dir);
void clear_world_light_fixtures(const void* host_key);

// Builds Showroom-compatible world::WorldGlow records from all extracted fixtures for host_key.
std::vector<world::WorldGlow> collect_world_light_glows(const void* host_key);

void compute_night_reflect_tint(float night_amt, float out_rgba[4]);
float compute_car_lamp_night_scale(uint8_t lamp_channel, float night_amt, bool hdr_post);
void adjust_rear_lamp_glow(float local_z, uint8_t channel_mask, float night_factor, float& inner_cos, float& outer_cos,
                           float& gscale, float& radius_m, float& view_bias_m);

void fill_world_dyn_lights(const void* host_key, const float focus_xyz[3], float night_amt, float dyn_pos[6][4],
                           float dyn_col[6][4], int& dyn_count);
void append_world_glow_sprites(const void* host_key, const std::array<float, 3>& eye_xyz, float night_factor,
                               float hdr_scale, WorldGlowSpritePod* out_sprites, uint32_t& count, uint32_t max_sprites);

}  // namespace carview
