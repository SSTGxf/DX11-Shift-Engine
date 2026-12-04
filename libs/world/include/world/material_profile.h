// Unified ForzaTech 360 Per-Title Material Profile Tables (ARCH-24).
// Parameterizes car paint clearcoat, glass tint, brake rotor thermal glow,
// and world/track surface shading across FH1, FH2, FM3, and FM4 without
// shader permutation explosion.
#pragma once

#include <array>
#include <string>
#include <string_view>

namespace world {

struct MaterialProfile {
  std::string game_id;
  std::array<float, 3> default_hero_paint{0.82f, 0.14f, 0.12f};
  float paint_clearcoat_strength = 0.65f;
  float paint_metallic_flake = 0.25f;
  float glass_tint_scale = 0.35f;
  float glass_specular_boost = 0.90f;
  float brake_rotor_glow_scale = 1.0f;

  // World/track surface material calibration.
  std::array<float, 3> asphalt_albedo{0.25f, 0.26f, 0.28f};
  float asphalt_detail_contrast = 0.14f;
  std::array<float, 3> curb_primary_rgb{0.76f, 0.16f, 0.14f};
  std::array<float, 3> curb_secondary_rgb{0.88f, 0.88f, 0.86f};
  std::array<float, 3> grass_albedo{0.24f, 0.44f, 0.19f};
  std::array<float, 3> gravel_albedo{0.60f, 0.52f, 0.38f};
  std::array<float, 3> concrete_albedo{0.68f, 0.68f, 0.66f};
  float track_rubber_groove_darkening = 0.18f;

  // Water, road specular, foliage subsurface scattering, and night emissive calibration.
  std::array<float, 3> water_deep_rgb{0.03f, 0.13f, 0.22f};
  std::array<float, 3> water_shallow_rgb{0.11f, 0.32f, 0.38f};
  float water_foam_strength = 0.65f;
  float road_spec_scale = 1.0f;
  float road_glossiness = 24.0f;
  std::array<float, 3> foliage_sss_tint{0.36f, 0.48f, 0.16f};
  float night_emissive_boost = 1.35f;
};

MaterialProfile material_profile_for_game(std::string_view game_id);

}  // namespace world
