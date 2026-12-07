#include "runtime/preset_config.h"

#include "drive_cli.h"
#include "shift/core/string_utils.h"
#include "titles/shared/title_preset_caps.h"

namespace carview {

MultiGameGraphicsPreset parse_multi_game_graphics_preset(std::string_view name) {
  const std::string lo = shift::core::lower_ascii(shift::core::trim_ascii(name));
  if (lo == "retail_360" || lo == "retail360" || lo == "xbox360" || lo == "360") {
    return MultiGameGraphicsPreset::kRetail360;
  }
  return MultiGameGraphicsPreset::kDefault;
}

std::string multi_game_graphics_preset_name(MultiGameGraphicsPreset preset) {
  switch (preset) {
    case MultiGameGraphicsPreset::kRetail360:
      return "retail_360";
    case MultiGameGraphicsPreset::kDefault:
    default:
      return "default";
  }
}

void apply_deterministic_runtime_defaults(DriveConfig& cfg, bool cli_traffic_seed_explicit,
                                          bool cli_race_seed_explicit) {
  cfg.deterministic = true;
  cfg.mods_off = true;
  cfg.cli_perf_overlay = false;
  cfg.cli_frame_inspector = false;
  cfg.cli_dev_hints = false;
  cfg.debug_title = false;
  cfg.timed_autosave = false;
  if (!cli_traffic_seed_explicit) cfg.traffic_seed = 1;
  if (!cli_race_seed_explicit) cfg.race_options.seed = 1;
  cfg.race_options.ai_mode = race::AiMode::kStock;
  cfg.race_options.rubberband = true;
  cfg.race_options.rubberband_tuning.enabled = true;
}

void apply_multi_game_graphics_preset(DriveConfig& cfg, MultiGameGraphicsPreset preset, bool cli_size_explicit,
                                      bool cli_sscs_explicit) {
  cfg.graphics_preset = multi_game_graphics_preset_name(preset);
  if (preset != MultiGameGraphicsPreset::kRetail360) return;

  if (!cli_size_explicit) {
    cfg.width = 1280;
    cfg.height = 720;
    cfg.size_given = true;
  }
  cfg.cli_graphics.scale = 1;
  cfg.cli_graphics.base_540p = false;
  cfg.cli_graphics.render_height = 720u;
  cfg.cli_graphics.hdr = false;
  cfg.cli_graphics.auto_hdr = false;
  cfg.cli_graphics.vrs = false;
  cfg.cli_graphics.dynamic_resolution = false;
  cfg.cli_graphics.upscaler = modern::Upscaler::kBilinear;
  cfg.cli_graphics.sharpening = 0.0f;
  cfg.cli_graphics.frame_gen = modern::FrameGen::kOff;
  cfg.cli_graphics.rt_mode = rt::RtMode::kOff;
  cfg.cli_graphics.aa = modern::AaMode::kOff;
  cfg.cli_graphics.ssao = modern::SsaoQuality::kOff;
  if (!cli_sscs_explicit) cfg.cli_graphics.contact_shadows = modern::ContactShadows::kLow;
  cfg.cli_graphics.hex_tiling = false;
  cfg.cli_graphics.velocity_blur = modern::VelocityBlur::kOff;
  cfg.cli_graphics.shadow_pcss = modern::ShadowPcss::kOff;
  cfg.cli_graphics.ssr = modern::SsrQuality::kOff;
  cfg.cli_graphics.volumetric_fog = modern::VolumetricFog::kOff;
  cfg.cli_graphics.car_detail = false;
  cfg.cli_graphics.hud_scale = 100.0f;
  cfg.cli_graphics.safe_zone = 0.0f;
  cfg.cli_graphics.hud_lock_16_9 = true;
  cfg.cli_graphics.fps_cap = title_presets::retail_360_fps_cap(cfg.game_id);
  cfg.metric_units = true;
  cfg.display_brightness = 50;
  cfg.touch_controls.set_visibility(TouchVisibility::kOff);
}

}  // namespace carview
