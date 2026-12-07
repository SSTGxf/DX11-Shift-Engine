#include "render/color_grading.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "renderer.h"

namespace carview {

void ColorGradingController::set_disc_luts(std::span<const uint8_t> day_lut_16_rgba,
                                           std::span<const uint8_t> night_lut_16_rgba) {
  if (day_lut_16_rgba.size() == world::ColorLut16::kByteSize) {
    disc_day_lut_.assign(day_lut_16_rgba.begin(), day_lut_16_rgba.end());
  } else {
    disc_day_lut_.clear();
  }
  if (night_lut_16_rgba.size() == world::ColorLut16::kByteSize) {
    disc_night_lut_.assign(night_lut_16_rgba.begin(), night_lut_16_rgba.end());
  } else {
    disc_night_lut_.clear();
  }
  disc_luts_dirty_ = true;
}

void ColorGradingController::update(Renderer& renderer, float dt_sec, const world::SkyLightingSample& sky,
                                    const world::TodState* tod_state) {
  const float target_w = target_grading_.active ? 1.0f : 0.0f;
  if (!smooth_init_ || dt_sec <= 1e-5f) {
    smooth_grading_ = target_grading_;
    regional_blend_weight_ = target_w;
    smooth_init_ = true;
  } else {
    const float alpha = 1.0f - std::exp(-std::clamp(dt_sec, 0.0f, 0.25f) / 1.25f);
    auto lerp_f = [alpha](float a, float b) { return a + (b - a) * alpha; };
    regional_blend_weight_ = lerp_f(regional_blend_weight_, target_w);
    if (target_grading_.active) {
      for (size_t k = 0; k < 3; ++k) {
        smooth_grading_.tint_rgb[k] = lerp_f(smooth_grading_.tint_rgb[k], target_grading_.tint_rgb[k]);
        smooth_grading_.fog_rgb[k] = lerp_f(smooth_grading_.fog_rgb[k], target_grading_.fog_rgb[k]);
      }
      smooth_grading_.fog_density = lerp_f(smooth_grading_.fog_density, target_grading_.fog_density);
      smooth_grading_.warmth = lerp_f(smooth_grading_.warmth, target_grading_.warmth);
      smooth_grading_.saturation = lerp_f(smooth_grading_.saturation, target_grading_.saturation);
      smooth_grading_.active = true;
    } else if (regional_blend_weight_ < 0.002f) {
      regional_blend_weight_ = 0.0f;
      smooth_grading_.active = false;
    }
  }

  if (!renderer.post_settings().enabled || external_lut_active_) return;

  const bool has_disc_day = (disc_day_lut_.size() == world::ColorLut16::kByteSize);
  const bool has_disc_night = (disc_night_lut_.size() == world::ColorLut16::kByteSize);
  const bool has_disc_lut = has_disc_day || has_disc_night;

  const float sky_top_sum = sky.sky_top_rgb[0] + sky.sky_top_rgb[1] + sky.sky_top_rgb[2];
  const float night_amount = tod_state ? std::clamp(tod_state->switch_on_lights, 0.0f, 1.0f)
                                       : ((sky.sun_direction[1] < 0.08f || sky_top_sum < 0.30f) ? 1.0f : 0.0f);
  const float nu = std::clamp((night_amount - 0.25f) / (0.78f - 0.25f), 0.0f, 1.0f);
  const float night_blend = nu * nu * (3.0f - 2.0f * nu);

  const float w = std::clamp(regional_blend_weight_, 0.0f, 1.0f);
  if ((w > 0.005f || has_disc_lut) && !renderer.post_settings().lut_enabled) {
    PostSettings ps = renderer.post_settings();
    ps.lut_enabled = true;
    renderer.set_post_settings(ps);
  }
  const bool night_lut_changed =
      has_disc_lut &&
      (last_lut_night_blend_ < 0.0f || (has_disc_night && std::fabs(night_blend - last_lut_night_blend_) > 0.003f));
  const bool params_changed =
      disc_luts_dirty_ || night_lut_changed || (last_lut_weight_ < 0.0f && w > 0.005f) ||
      std::fabs(w - last_lut_weight_) > 0.003f ||
      (w > 0.005f && (std::fabs(smooth_grading_.tint_rgb[0] - last_lut_grading_.tint_rgb[0]) > 0.002f ||
                      std::fabs(smooth_grading_.tint_rgb[1] - last_lut_grading_.tint_rgb[1]) > 0.002f ||
                      std::fabs(smooth_grading_.tint_rgb[2] - last_lut_grading_.tint_rgb[2]) > 0.002f ||
                      std::fabs(smooth_grading_.warmth - last_lut_grading_.warmth) > 0.002f ||
                      std::fabs(smooth_grading_.saturation - last_lut_grading_.saturation) > 0.002f));
  if (!params_changed) return;
  if (!has_disc_lut && !disc_luts_dirty_ && w <= 0.005f && last_lut_weight_ <= 0.005f) return;

  constexpr size_t kVoxels = size_t(world::ColorLut16::kSize) * world::ColorLut16::kSize * world::ColorLut16::kSize;
  const world::ColorLut16 identity_lut = world::ColorLut16::identity();
  world::ColorLut16 modulated = identity_lut;
  const float rw = has_disc_lut ? (w * 0.55f) : w;
  const bool apply_regional = (rw > 0.005f);
  const float sat = apply_regional ? std::clamp(1.0f + (smooth_grading_.saturation - 1.0f) * rw, 0.72f, 1.32f) : 1.0f;
  const float warm = apply_regional ? (std::clamp(smooth_grading_.warmth, -0.5f, 0.5f) * rw) : 0.0f;
  const float tr =
      apply_regional ? (1.0f + (std::clamp(smooth_grading_.tint_rgb[0], 0.75f, 1.25f) - 1.0f) * 0.45f * rw) : 1.0f;
  const float tg =
      apply_regional ? (1.0f + (std::clamp(smooth_grading_.tint_rgb[1], 0.75f, 1.25f) - 1.0f) * 0.45f * rw) : 1.0f;
  const float tb =
      apply_regional ? (1.0f + (std::clamp(smooth_grading_.tint_rgb[2], 0.75f, 1.25f) - 1.0f) * 0.45f * rw) : 1.0f;

  if (has_disc_lut || apply_regional) {
    const uint8_t* day_src = has_disc_day ? disc_day_lut_.data() : identity_lut.rgba.data();
    const uint8_t* night_src = has_disc_night ? disc_night_lut_.data() : day_src;
    for (size_t i = 0; i < kVoxels; ++i) {
      const size_t o = i * 4u;
      const float dr = float(day_src[o + 0]) * (1.0f / 255.0f);
      const float dg = float(day_src[o + 1]) * (1.0f / 255.0f);
      const float db = float(day_src[o + 2]) * (1.0f / 255.0f);
      float r = dr, g = dg, b = db;
      if (has_disc_lut) {
        const float nr = float(night_src[o + 0]) * (1.0f / 255.0f);
        const float ng = float(night_src[o + 1]) * (1.0f / 255.0f);
        const float nb = float(night_src[o + 2]) * (1.0f / 255.0f);
        r = dr + (nr - dr) * night_blend;
        g = dg + (ng - dg) * night_blend;
        b = db + (nb - db) * night_blend;
      }
      if (apply_regional) {
        const float luma = 0.2126f * r + 0.7152f * g + 0.0722f * b;
        r = luma + (r - luma) * sat;
        g = luma + (g - luma) * sat;
        b = luma + (b - luma) * sat;
        const float mid_bell = 4.0f * luma * (1.0f - luma);
        r = r * tr + warm * 0.085f * mid_bell;
        g = g * tg + warm * 0.022f * mid_bell;
        b = b * tb - warm * 0.090f * mid_bell;
      }
      modulated.rgba[o + 0] = uint8_t(std::clamp(int(std::lround(std::clamp(r, 0.0f, 1.0f) * 255.0f)), 0, 255));
      modulated.rgba[o + 1] = uint8_t(std::clamp(int(std::lround(std::clamp(g, 0.0f, 1.0f) * 255.0f)), 0, 255));
      modulated.rgba[o + 2] = uint8_t(std::clamp(int(std::lround(std::clamp(b, 0.0f, 1.0f) * 255.0f)), 0, 255));
      modulated.rgba[o + 3] = 255;
    }
  }
  renderer.set_post_lut(modulated.rgba, world::ColorLut16::kSize);
  last_lut_grading_ = smooth_grading_;
  last_lut_weight_ = w;
  last_lut_night_blend_ = night_blend;
  disc_luts_dirty_ = false;
}

}  // namespace carview
