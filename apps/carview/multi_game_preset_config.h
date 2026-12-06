// Shared multi-game deterministic & graphics preset resolver used identically
// by interactive launches, shift-launcher, and parity/FTUE runs.
#pragma once

#include <string>
#include <string_view>

namespace carview {

struct DriveConfig;

enum class MultiGameGraphicsPreset {
  kDefault = 0,
  kRetail360 = 1,
};

// Parses a preset name ("retail_360", "retail360", "360", "default", "modern").
MultiGameGraphicsPreset parse_multi_game_graphics_preset(std::string_view name);

// Canonical lowercase string name for a preset.
std::string multi_game_graphics_preset_name(MultiGameGraphicsPreset preset);

// Applies strictly deterministic runtime defaults (fixed RNG seeds, 60 Hz step
// discipline, disabled random overlays) WITHOUT altering shaders, rendering
// features, audio engine selection, car paint, or boot UI flow.
void apply_deterministic_runtime_defaults(DriveConfig& cfg, bool cli_traffic_seed_explicit,
                                          bool cli_race_seed_explicit);

// Applies a documented graphics preset identically across interactive and
// automated runs (eliminating `--parity-retail` hidden code forks).
void apply_multi_game_graphics_preset(DriveConfig& cfg, MultiGameGraphicsPreset preset, bool cli_size_explicit,
                                      bool cli_sscs_explicit);

}  // namespace carview
