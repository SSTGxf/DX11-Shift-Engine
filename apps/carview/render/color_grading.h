// Smooth regional post-processing & day/night 16^3 disc 3D LUT blending controller.
#pragma once

#include <cstdint>
#include <span>
#include <vector>

#include "render/scene_types.h"
#include "world/sky_lighting.h"
#include "world/tod.h"

namespace carview {

class Renderer;

class ColorGradingController {
 public:
  void set_external_lut_active(bool active) { external_lut_active_ = active; }
  bool external_lut_active() const { return external_lut_active_; }

  void set_regional_grading(const RegionalGradingParams& grading) { target_grading_ = grading; }
  void set_disc_luts(std::span<const uint8_t> day_lut_16_rgba, std::span<const uint8_t> night_lut_16_rgba);

  void update(Renderer& renderer, float dt_sec, const world::SkyLightingSample& sky, const world::TodState* tod_state);

  const RegionalGradingParams& smoothed_grading() const { return smooth_grading_; }
  float regional_blend_weight() const { return regional_blend_weight_; }

 private:
  bool external_lut_active_ = false;
  bool smooth_init_ = false;
  bool disc_luts_dirty_ = false;
  float regional_blend_weight_ = 0.0f;
  float last_lut_weight_ = -1.0f;
  float last_lut_night_blend_ = -1.0f;
  RegionalGradingParams target_grading_{};
  RegionalGradingParams smooth_grading_{};
  RegionalGradingParams last_lut_grading_{};
  std::vector<uint8_t> disc_day_lut_;
  std::vector<uint8_t> disc_night_lut_;
};

}  // namespace carview
