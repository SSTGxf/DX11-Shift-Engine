#include "world/material_profile.h"

#include <cctype>
#include <string>

namespace world {
namespace {

std::string lower_ascii(std::string_view s) {
  std::string out(s);
  for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return out;
}

}  // namespace

MaterialProfile material_profile_for_game(std::string_view game_id) {
  const std::string id = lower_ascii(game_id);
  MaterialProfile p{};
  p.game_id = id.empty() ? "fh1" : id;

  if (id == "fh2") {
    p.default_hero_paint = {0.95f, 0.58f, 0.08f};  // Horizon Europe warm metallic gold/orange
    p.paint_clearcoat_strength = 0.72f;
    p.paint_metallic_flake = 0.35f;
    p.glass_tint_scale = 0.32f;
    p.glass_specular_boost = 0.92f;
    p.brake_rotor_glow_scale = 0.90f;
    p.asphalt_albedo = {0.26f, 0.27f, 0.29f};
    p.asphalt_detail_contrast = 0.16f;
    p.grass_albedo = {0.28f, 0.47f, 0.20f};  // Mediterranean olive/vineyard green
    p.gravel_albedo = {0.66f, 0.56f, 0.40f};
    p.track_rubber_groove_darkening = 0.10f;
    p.water_deep_rgb = {0.02f, 0.18f, 0.34f};     // Mediterranean Riviera deep blue
    p.water_shallow_rgb = {0.08f, 0.46f, 0.54f};  // Riviera turquoise coast
    p.water_foam_strength = 0.80f;
    p.road_spec_scale = 1.10f;
    p.road_glossiness = 28.0f;
    p.foliage_sss_tint = {0.40f, 0.54f, 0.18f};
    p.night_emissive_boost = 1.45f;
    return p;
  }

  if (id == "fm3") {
    p.default_hero_paint = {0.80f, 0.10f, 0.12f};  // Motorsport Rosso Corsa
    p.paint_clearcoat_strength = 0.78f;
    p.paint_metallic_flake = 0.22f;
    p.glass_tint_scale = 0.36f;
    p.glass_specular_boost = 0.95f;
    p.brake_rotor_glow_scale = 1.25f;
    p.asphalt_albedo = {0.23f, 0.24f, 0.26f};
    p.asphalt_detail_contrast = 0.18f;
    p.curb_primary_rgb = {0.78f, 0.14f, 0.14f};
    p.curb_secondary_rgb = {0.90f, 0.90f, 0.88f};
    p.grass_albedo = {0.25f, 0.42f, 0.18f};
    p.gravel_albedo = {0.62f, 0.55f, 0.42f};
    p.track_rubber_groove_darkening = 0.24f;
    p.water_deep_rgb = {0.04f, 0.12f, 0.20f};
    p.water_shallow_rgb = {0.12f, 0.28f, 0.34f};
    p.water_foam_strength = 0.45f;
    p.road_spec_scale = 1.25f;
    p.road_glossiness = 36.0f;
    p.foliage_sss_tint = {0.30f, 0.46f, 0.15f};
    p.night_emissive_boost = 0.85f;
    return p;
  }

  if (id == "fm4") {
    p.default_hero_paint = {0.86f, 0.12f, 0.10f};  // Ferrari 458 hero red
    p.paint_clearcoat_strength = 0.85f;
    p.paint_metallic_flake = 0.30f;
    p.glass_tint_scale = 0.30f;
    p.glass_specular_boost = 1.00f;
    p.brake_rotor_glow_scale = 1.35f;
    p.asphalt_albedo = {0.22f, 0.23f, 0.25f};
    p.asphalt_detail_contrast = 0.20f;
    p.track_rubber_groove_darkening = 0.26f;
    p.water_deep_rgb = {0.03f, 0.14f, 0.24f};
    p.water_shallow_rgb = {0.10f, 0.32f, 0.40f};
    p.water_foam_strength = 0.50f;
    p.road_spec_scale = 1.35f;
    p.road_glossiness = 42.0f;
    p.foliage_sss_tint = {0.32f, 0.48f, 0.16f};
    p.night_emissive_boost = 0.90f;
    return p;
  }

  // FH1 Colorado default.
  p.default_hero_paint = {0.88f, 0.16f, 0.10f};
  p.paint_clearcoat_strength = 0.68f;
  p.paint_metallic_flake = 0.28f;
  p.grass_albedo = {0.26f, 0.40f, 0.19f};
  p.gravel_albedo = {0.58f, 0.44f, 0.32f};  // Colorado red rock / dirt
  p.water_deep_rgb = {0.03f, 0.13f, 0.22f};
  p.water_shallow_rgb = {0.11f, 0.32f, 0.38f};
  p.water_foam_strength = 0.65f;
  p.road_spec_scale = 1.0f;
  p.road_glossiness = 24.0f;
  p.foliage_sss_tint = {0.36f, 0.48f, 0.16f};
  p.night_emissive_boost = 1.35f;
  return p;
}

}  // namespace world
