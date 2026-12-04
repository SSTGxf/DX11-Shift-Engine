#include "world/sky_lighting.h"

#include <algorithm>
#include <cctype>
#include <cmath>

namespace world {
namespace {

constexpr float kPi = 3.14159265358979323846f;

std::string lower_ascii(std::string_view s) {
  std::string out(s);
  for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return out;
}

std::array<float, 3> lerp3(const std::array<float, 3>& a, const std::array<float, 3>& b, float t) {
  t = std::clamp(t, 0.0f, 1.0f);
  return {a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t};
}

std::array<float, 3> normalize3(std::array<float, 3> v) {
  const float len = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
  if (len > 1e-6f) return {v[0] / len, v[1] / len, v[2] / len};
  return {0.0f, 1.0f, 0.0f};
}

}  // namespace

BakedTrackLightingModel::BakedTrackLightingModel(const CircuitTrackLighting& settings, std::string cubemap_vpath)
    : settings_(settings), cubemap_vpath_(std::move(cubemap_vpath)) {}

SkyLightingSample BakedTrackLightingModel::evaluate(float /*hour_of_day*/) const {
  SkyLightingSample s{};
  s.kind = SkyLightingKind::kBakedTrack;
  s.cubemap_vpath = cubemap_vpath_;
  s.skybox_height_offset = settings_.skybox_height_offset;
  if (settings_.parsed) {
    s.ambient_rgb = settings_.ambient_rgb;
    s.sh_top_rgb = settings_.sh_top_rgb;
    s.sh_bottom_rgb = settings_.sh_bottom_rgb;
    s.sun_rgb = settings_.sh_dir_rgb;
    // Derive crisp California/circuit sky tones from SH hemisphere while avoiding washed-out white.
    s.sky_top_rgb = {
        std::clamp(settings_.sh_top_rgb[0] * 0.65f + 0.08f, 0.10f, 0.55f),
        std::clamp(settings_.sh_top_rgb[1] * 0.85f + 0.18f, 0.24f, 0.72f),
        std::clamp(settings_.sh_top_rgb[2] * 1.10f + 0.34f, 0.48f, 0.92f),
    };
    s.sky_horizon_rgb = {
        std::clamp(settings_.sh_dir_rgb[0] * 0.55f + 0.32f, 0.55f, 0.92f),
        std::clamp(settings_.sh_dir_rgb[1] * 0.55f + 0.35f, 0.60f, 0.92f),
        std::clamp(settings_.sh_dir_rgb[2] * 0.50f + 0.42f, 0.68f, 0.95f),
    };
    s.ground_bounce_rgb = {
        std::clamp(settings_.sh_bottom_rgb[0] + 0.14f, 0.10f, 0.45f),
        std::clamp(settings_.sh_bottom_rgb[1] + 0.14f, 0.10f, 0.45f),
        std::clamp(settings_.sh_bottom_rgb[2] + 0.12f, 0.08f, 0.42f),
    };
    s.fog_rgb = settings_.fog_enabled ? settings_.fog_color_rgb : s.sky_horizon_rgb;
  } else {
    s.sky_top_rgb = {0.20f, 0.42f, 0.74f};
    s.sky_horizon_rgb = {0.74f, 0.80f, 0.88f};
    s.ground_bounce_rgb = {0.18f, 0.17f, 0.15f};
    s.sun_rgb = {1.02f, 0.96f, 0.86f};
    s.ambient_rgb = {0.28f, 0.30f, 0.34f};
    s.sh_top_rgb = {0.42f, 0.50f, 0.65f};
    s.sh_bottom_rgb = {0.16f, 0.14f, 0.12f};
    s.fog_rgb = s.sky_horizon_rgb;
  }
  if (settings_.has_sun_dir) {
    auto d = settings_.sun_dir;
    if (d[1] < 0.0f) {
      d = {-d[0], -d[1], -d[2]};
    }
    s.sun_direction = normalize3(d);
  } else {
    s.sun_direction = normalize3({0.46f, 0.76f, -0.45f});
  }
  if (settings_.fog_enabled && settings_.fog_far_density > 0.0f) {
    const float span = std::max(settings_.fog_far - settings_.fog_near, 10.0f);
    const float dens = std::clamp(settings_.fog_far_density, 0.001f, 0.98f);
    s.fog_density = std::clamp(-std::log(1.0f - dens) / span, 0.00002f, 0.05f);
  } else {
    s.fog_density = 0.00055f;
  }
  s.exposure = 1.0f;
  return s;
}

Dynamic24hSkyModel::Dynamic24hSkyModel(bool mediterranean_palette, const TodSystem* tod_system,
                                       std::string world_label)
    : mediterranean_(mediterranean_palette), tod_system_(tod_system) {
  if (world_label.empty()) {
    world_label = mediterranean_ ? "Mediterranean" : "Temperate";
  }
  proc_name_ = "Dynamic24hSky(" + world_label + ")";
  tod_name_ = "Dynamic24hSky(TodSystem/" + world_label + ")";
}

SkyLightingSample Dynamic24hSkyModel::evaluate(float hour_of_day) const {
  if (tod_system_ && tod_system_->loaded_tod) {
    TodClock clk{};
    clk.set_hour(static_cast<double>(hour_of_day));
    const TodState ts = tod_system_->evaluate(clk);
    SkyLightingSample s{};
    s.kind = SkyLightingKind::kDynamic24h;
    const float gain = std::clamp(ts.sky_gain, 0.1f, 4.0f);
    s.sky_top_rgb = {
        std::clamp(ts.atmo_top[0] * gain, 0.0f, 4.0f),
        std::clamp(ts.atmo_top[1] * gain, 0.0f, 4.0f),
        std::clamp(ts.atmo_top[2] * gain, 0.0f, 4.0f),
    };
    s.sky_horizon_rgb = {
        std::clamp(ts.atmo_bottom[0], 0.0f, 4.0f),
        std::clamp(ts.atmo_bottom[1], 0.0f, 4.0f),
        std::clamp(ts.atmo_bottom[2], 0.0f, 4.0f),
    };
    s.ground_bounce_rgb = ts.hl_bottom;
    s.sun_direction = normalize3(ts.sun_dir);
    s.sun_rgb = ts.sun_color;
    s.ambient_rgb = ts.ambient_color;
    s.sh_top_rgb = ts.hl_top;
    s.sh_bottom_rgb = ts.hl_bottom;
    s.fog_rgb = ts.fog_color;
    s.fog_density = std::clamp(ts.fog_density * 0.02f, 0.00005f, 0.05f);
    s.exposure = std::clamp(1.0f + tod_system_->post_config.exposure_bias * 0.25f, 0.25f, 4.0f);
    return s;
  }

  float h = std::fmod(hour_of_day, 24.0f);
  if (h < 0.0f) h += 24.0f;

  // Solar elevation peaks at 13:00 (0.0 at 6:00 and 20:00).
  const float phase = (h - 6.0f) / 14.0f * kPi;
  const float sun_elev = std::sin(std::clamp(phase, -0.35f, kPi + 0.35f));
  const float sun_az = (h - 6.0f) / 14.0f * kPi;
  const float day_k = std::clamp((sun_elev + 0.12f) / 0.62f, 0.0f, 1.0f);
  const float golden_k = std::clamp(1.0f - std::fabs(sun_elev - 0.18f) * 3.2f, 0.0f, 1.0f);

  const std::array<float, 3> night_top{0.02f, 0.04f, 0.10f};
  const std::array<float, 3> night_hor{0.05f, 0.08f, 0.16f};
  const std::array<float, 3> noon_top = mediterranean_ ? std::array<float, 3>{0.12f, 0.42f, 0.80f}
                                                       : std::array<float, 3>{0.16f, 0.38f, 0.74f};
  const std::array<float, 3> noon_hor = mediterranean_ ? std::array<float, 3>{0.74f, 0.84f, 0.92f}
                                                       : std::array<float, 3>{0.78f, 0.82f, 0.86f};
  const std::array<float, 3> gold_hor = mediterranean_ ? std::array<float, 3>{0.96f, 0.66f, 0.38f}
                                                       : std::array<float, 3>{0.92f, 0.62f, 0.36f};

  SkyLightingSample s{};
  s.kind = SkyLightingKind::kDynamic24h;
  s.sky_top_rgb = lerp3(night_top, noon_top, day_k);
  s.sky_horizon_rgb = lerp3(lerp3(night_hor, noon_hor, day_k), gold_hor, golden_k * 0.75f);
  s.ground_bounce_rgb = lerp3({0.04f, 0.05f, 0.06f}, {0.24f, 0.22f, 0.18f}, day_k);
  s.sun_direction = normalize3({std::cos(sun_az) * 0.75f, std::max(0.12f, sun_elev), -0.45f});
  s.sun_rgb = lerp3(lerp3({0.20f, 0.25f, 0.40f}, {1.06f, 0.98f, 0.88f}, day_k), {1.10f, 0.72f, 0.42f},
                    golden_k * 0.70f);
  s.ambient_rgb = lerp3({0.08f, 0.10f, 0.16f}, {0.30f, 0.32f, 0.36f}, day_k);
  s.sh_top_rgb = lerp3({0.08f, 0.12f, 0.22f}, {0.44f, 0.56f, 0.72f}, day_k);
  s.sh_bottom_rgb = s.ground_bounce_rgb;
  s.fog_rgb = s.sky_horizon_rgb;
  s.fog_density = mediterranean_ ? 0.00050f : 0.00065f;
  s.exposure = 1.0f;
  return s;
}

MultiTodIblLightingModel::MultiTodIblLightingModel(IblTodPreset preset, std::string probe_vpath)
    : preset_(preset), probe_vpath_(std::move(probe_vpath)) {}

SkyLightingSample MultiTodIblLightingModel::evaluate(float /*hour_of_day*/) const {
  SkyLightingSample s{};
  s.kind = SkyLightingKind::kMultiTodIbl;
  s.cubemap_vpath = probe_vpath_;
  switch (preset_) {
    case IblTodPreset::kMorning:
      s.sky_top_rgb = {0.20f, 0.40f, 0.70f};
      s.sky_horizon_rgb = {0.88f, 0.80f, 0.68f};
      s.sun_direction = normalize3({0.75f, 0.38f, -0.52f});
      s.sun_rgb = {1.05f, 0.88f, 0.68f};
      s.ambient_rgb = {0.26f, 0.28f, 0.32f};
      break;
    case IblTodPreset::kDusk:
      s.sky_top_rgb = {0.14f, 0.22f, 0.46f};
      s.sky_horizon_rgb = {0.92f, 0.56f, 0.34f};
      s.sun_direction = normalize3({-0.78f, 0.24f, -0.58f});
      s.sun_rgb = {1.08f, 0.68f, 0.40f};
      s.ambient_rgb = {0.22f, 0.20f, 0.24f};
      break;
    case IblTodPreset::kNight:
      s.sky_top_rgb = {0.03f, 0.05f, 0.12f};
      s.sky_horizon_rgb = {0.08f, 0.11f, 0.20f};
      s.sun_direction = normalize3({0.30f, 0.65f, -0.70f});
      s.sun_rgb = {0.32f, 0.38f, 0.55f};
      s.ambient_rgb = {0.10f, 0.12f, 0.18f};
      break;
    case IblTodPreset::kAfternoon:
      s.sky_top_rgb = {0.16f, 0.42f, 0.78f};
      s.sky_horizon_rgb = {0.84f, 0.82f, 0.76f};
      s.sun_direction = normalize3({-0.45f, 0.68f, -0.58f});
      s.sun_rgb = {1.08f, 0.94f, 0.78f};
      s.ambient_rgb = {0.29f, 0.30f, 0.32f};
      break;
    case IblTodPreset::kNoon:
    default:
      s.sky_top_rgb = {0.16f, 0.44f, 0.80f};
      s.sky_horizon_rgb = {0.76f, 0.83f, 0.90f};
      s.sun_direction = normalize3({0.36f, 0.85f, -0.38f});
      s.sun_rgb = {1.06f, 1.00f, 0.92f};
      s.ambient_rgb = {0.30f, 0.32f, 0.36f};
      break;
  }
  s.sh_top_rgb = s.sky_top_rgb;
  s.sh_bottom_rgb = s.ground_bounce_rgb;
  s.fog_rgb = s.sky_horizon_rgb;
  s.fog_density = 0.00050f;
  s.exposure = 1.02f;
  return s;
}

std::unique_ptr<ISkyLightingModel> create_sky_lighting_model(std::string_view game_id,
                                                             const CircuitTrackLighting* track_settings,
                                                             IblTodPreset tod_preset,
                                                             std::string_view cubemap_vpath,
                                                             const TodSystem* tod_system,
                                                             std::string_view world_label) {
  const std::string id = lower_ascii(game_id);
  if (id == "fm3") {
    std::string cube = cubemap_vpath.empty() ? std::string("media/tracks/staticcarcubemap.xpr")
                                             : std::string(cubemap_vpath);
    return std::make_unique<BakedTrackLightingModel>(track_settings ? *track_settings : CircuitTrackLighting{},
                                                     std::move(cube));
  }
  if (id == "fm4") {
    return std::make_unique<MultiTodIblLightingModel>(tod_preset, std::string(cubemap_vpath));
  }
  if (id == "fh2") {
    return std::make_unique<Dynamic24hSkyModel>(/*mediterranean_palette=*/true, tod_system, std::string(world_label));
  }
  return std::make_unique<Dynamic24hSkyModel>(/*mediterranean_palette=*/false, tod_system, std::string(world_label));
}

std::unique_ptr<ISkyLightingModel> create_sky_lighting_model(const WorldManifest& manifest,
                                                             const CircuitTrackLighting* track_settings,
                                                             IblTodPreset tod_preset,
                                                             const TodSystem* tod_system) {
  return create_sky_lighting_model(manifest.game_id, track_settings, tod_preset, manifest.cubemap_vpath, tod_system,
                                   manifest.world_name);
}

}  // namespace world
