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

MultiGameGraphicsPreset parse_multi_game_graphics_preset(std::string_view name);
std::string multi_game_graphics_preset_name(MultiGameGraphicsPreset preset);
void apply_deterministic_runtime_defaults(DriveConfig& cfg, bool cli_traffic_seed_explicit,
                                          bool cli_race_seed_explicit);
void apply_multi_game_graphics_preset(DriveConfig& cfg, MultiGameGraphicsPreset preset, bool cli_size_explicit,
                                      bool cli_sscs_explicit);

}  // namespace carview
