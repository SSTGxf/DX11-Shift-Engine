// FH1 `effects/*.xml` schema parsers: single particle emitter specs
// (`<Effect>`), composite multi-emitter bundles (`<Composite>`), and per-track
// system effect bindings (`defaulttrack.xml` `<Track>`).
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace fh1 {

struct EffectValueVar {
  float value = 0.0f;
  float variation = 0.0f;
};

struct ParticleSizeSpec {
  float value_x = 0.0f;
  float value_y = 0.0f;
  float variation_x = 0.0f;
  float variation_y = 0.0f;
  float grow_for_x = 0.0f;
  float grow_for_y = 0.0f;
  float shrink_for_x = 0.0f;
  float shrink_for_y = 0.0f;
  float max_value_x = 0.0f;
  float max_value_y = 0.0f;
  float end_value_x = 0.0f;
  float end_value_y = 0.0f;
  float grow_from = 0.0f;
  float shrink_to = 0.0f;
  float width = 0.0f;
  float height = 0.0f;
  float length = 0.0f;
};

struct ParticleWindSpec {
  float strength = 0.0f;
  float decay = 0.0f;
  float frequency = 0.0f;
  float scale = 0.0f;
  float turbulence = 0.0f;
  std::array<float, 4> direction{0.0f, 0.0f, 0.0f, 0.0f};
};

struct ParticleMaterialSpec {
  std::string blend_type;
  std::array<float, 4> rgb_start{1.0f, 1.0f, 1.0f, 1.0f};
  std::array<float, 4> rgb_mid{1.0f, 1.0f, 1.0f, 1.0f};
  std::array<float, 4> rgb_end{1.0f, 1.0f, 1.0f, 0.0f};
  float near_fade = 0.0f;
  float fade_in_to = 0.0f;
  float fade_out_from = 1.0f;
};

struct ParticleEffectSpec {
  int32_t version = 0;
  int32_t budget = 0;
  int32_t lower_budget = 0;

  // TimeOfDayData active window.
  int32_t tod_start_h = 0;
  int32_t tod_start_m = 0;
  int32_t tod_end_h = 24;
  int32_t tod_end_m = 0;

  // EmitterProperties.
  std::string emitter_type;
  EffectValueVar off_axis;
  EffectValueVar off_plane;
  EffectValueVar quantity;
  EffectValueVar velocity;
  float emit_start = 0.0f;
  float emit_end = 0.0f;
  bool emit_infinite = false;
  uint32_t display_until = 0;
  EffectValueVar life;
  int32_t density_version = 0;
  float density = 0.0f;
  int32_t shader_type_version = 0;
  std::string particle_shader_type;
  float anim_rate = 0.0f;
  int32_t anim_frames_x = 1;
  int32_t anim_frames_y = 1;
  int32_t gradient_rows = 1;
  bool render_in_mirror = false;
  ParticleSizeSpec size;
  EffectValueVar spin_time;
  EffectValueVar spin_phase;
  std::string spin_axis_type;
  bool spin_axis_alternate = false;
  std::array<float, 3> spin_axis{0.0f, 1.0f, 0.0f};
  bool lock_to_camera = false;
  int32_t surface_effect_id = 0;

  // Behavior.
  float motion_inheritance_influence = 0.0f;
  float motion_inheritance_mult = 0.0f;
  float motion_inheritance_offset = 0.0f;
  float motion_inheritance_var = 0.0f;
  float gravity_strength = 0.0f;
  float gravity_decay = 0.0f;
  float friction_strength = 0.0f;
  float friction_start_from = 0.0f;
  float friction_velocity_kept = 1.0f;
  ParticleWindSpec wind;
  bool has_bubble_motion = false;
  EffectValueVar bubble_amplitude;
  std::string particle_spawn_type;

  // Render / ParticleType / Material.
  std::string particle_type;
  bool dynamic_lighting = false;
  bool zsort = false;
  float max_screen_size = 0.0f;
  bool force_edge_on_fade_off = false;
  bool facing_matches_velocity = false;
  std::array<float, 4> light_influence{0.0f, 1.0f, 1.0f, 1.0f};
  float headlight_power = 0.0f;
  std::array<float, 4> specular_light_influence{0.0f, 1.0f, 0.0f, 0.0f};
  std::string texture;
  std::string texture2;
  ParticleMaterialSpec material;
};

struct CompositeSubEffect {
  std::string emitter_name;
  std::string file_name;
  std::array<float, 4> pos_offset{0.0f, 0.0f, 0.0f, 0.0f};
  float start_offset = 0.0f;
  float finish_offset = 0.0f;
};

struct CompositeEffectSpec {
  float repeat_period = 0.0f;
  std::vector<CompositeSubEffect> effects;
};

struct TrackSystemEffectEntry {
  std::string file;
  std::string system_name;
};

struct TrackSystemEffects {
  std::vector<TrackSystemEffectEntry> system_effects;
};

bool parse_particle_effect_xml(std::string_view xml, ParticleEffectSpec& out);
bool parse_composite_effect_xml(std::string_view xml, CompositeEffectSpec& out);
bool parse_track_effects_xml(std::string_view xml, TrackSystemEffects& out);

}  // namespace fh1
