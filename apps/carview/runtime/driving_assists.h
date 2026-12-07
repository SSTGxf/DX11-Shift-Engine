// Driving Assists, Difficulty CR Bonus, 3D Racing/Braking Line Mesh Builder, and Pit Banner.
// Clean-room C++20; zero Vulkan/SDL dependencies; 100% headless-testable.
#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

#include "drive/motorsport_sim.h"
#include "drive/vehicle.h"
#include "race/racing_line_provider.h"

namespace carview {

// ---------------------------------------------------------------------------
// 3. Driving Assists & Difficulty CR Bonus
// ---------------------------------------------------------------------------

enum class SuggestedLineMode : uint8_t {
  kOff = 0,
  kBrakingOnly = 1,
  kFull = 2,
};

enum class SteeringAssistMode : uint8_t {
  kAssisted = 0,
  kNormal = 1,
  kSimulation = 2,
};

enum class ShiftingMode : uint8_t {
  kAutomatic = 0,
  kManual = 1,
  kManualWithClutch = 2,
};

enum class DamageMode : uint8_t {
  kNone = 0,
  kCosmetic = 1,
  kSimulation = 2,
};

inline const char* steering_assist_mode_name(SteeringAssistMode mode) {
  switch (mode) {
    case SteeringAssistMode::kAssisted:
      return "ASSISTED";
    case SteeringAssistMode::kNormal:
      return "NORMAL";
    case SteeringAssistMode::kSimulation:
      return "SIMULATION";
  }
  return "NORMAL";
}

inline const char* shifting_mode_name(ShiftingMode mode) {
  switch (mode) {
    case ShiftingMode::kAutomatic:
      return "AUTOMATIC";
    case ShiftingMode::kManual:
      return "MANUAL";
    case ShiftingMode::kManualWithClutch:
      return "MANUAL + CLUTCH";
  }
  return "AUTOMATIC";
}

inline const char* damage_mode_name(DamageMode mode) {
  switch (mode) {
    case DamageMode::kNone:
      return "NONE";
    case DamageMode::kCosmetic:
      return "COSMETIC";
    case DamageMode::kSimulation:
      return "SIMULATION";
  }
  return "COSMETIC";
}

inline const char* ai_difficulty_name(uint8_t tier) {
  static constexpr std::array<const char*, 8> kNames = {
      "NEW RACER", "INEXPERIENCED", "AVERAGE", "ABOVE AVERAGE", "HIGHLY SKILLED", "EXPERT", "PRO", "UNBEATABLE",
  };
  return kNames[static_cast<size_t>(std::min<uint8_t>(tier, 7u))];
}

struct DrivingAssistsConfig {
  bool abs = true;
  bool tcs = true;
  bool stm = true;
  bool autobrake = false;
  bool auto_shift = true;  // Legacy flag kept synchronized with shifting_mode
  SuggestedLineMode suggested_line = SuggestedLineMode::kFull;

  // Retail Forza Horizon 2 driving assist & difficulty modes.
  SteeringAssistMode steering_mode = SteeringAssistMode::kNormal;
  ShiftingMode shifting_mode = ShiftingMode::kAutomatic;
  DamageMode damage_mode = DamageMode::kCosmetic;
  bool rewind_enabled = true;
  uint8_t ai_difficulty = 3;  // 0=New Racer .. 7=Unbeatable (default 3=Above Average)

  void set_shifting_mode(ShiftingMode mode) {
    shifting_mode = mode;
    auto_shift = (mode == ShiftingMode::kAutomatic);
  }

  void set_auto_shift(bool automatic) {
    auto_shift = automatic;
    if (automatic) {
      shifting_mode = ShiftingMode::kAutomatic;
    } else if (shifting_mode == ShiftingMode::kAutomatic) {
      shifting_mode = ShiftingMode::kManual;
    }
  }

  ShiftingMode effective_shifting_mode() const {
    if (!auto_shift && shifting_mode == ShiftingMode::kAutomatic) {
      return ShiftingMode::kManual;
    }
    return shifting_mode;
  }

  // Maps all assist settings cleanly onto libs/drive's native drive::VehicleAssists struct.
  drive::VehicleAssists to_vehicle_assists() const {
    drive::VehicleAssists va{};
    va.braking = autobrake ? 0 : (abs ? 1 : 2);
    va.steering = static_cast<int>(steering_mode);
    va.traction_control = tcs;
    va.stability_control = stm;
    va.shifting = static_cast<int>(effective_shifting_mode());
    va.engine_steer_assist = (steering_mode == SteeringAssistMode::kAssisted);
    return va;
  }

  // Maps DamageMode onto drive::Vehicle::DamageMods mechanical-damage flags.
  drive::Vehicle::DamageMods to_damage_mods_baseline() const {
    drive::Vehicle::DamageMods dm{};
    const bool sim_damage = (damage_mode == DamageMode::kSimulation);
    dm.mechanical_damage = sim_damage;
    dm.sputter_full_rate = sim_damage;
    return dm;
  }

  static DrivingAssistsConfig assists_preset(std::string_view name);
};

DrivingAssistsConfig assists_preset(std::string_view name);

// Legacy 5-assist CR bonus (preserved for Pillar 4A regression compatibility).
int difficulty_cr_bonus_pct(const DrivingAssistsConfig& cfg);

// Full retail Forza Horizon 2 difficulty & assists credit bonus %.
inline int difficulty_credit_bonus_pct(const DrivingAssistsConfig& cfg) {
  int bonus = 0;
  // Braking: Assisted/Autobrake (+0%), ABS On (+10%), ABS Off (+20%)
  if (!cfg.autobrake) {
    bonus += 10;
    if (!cfg.abs) bonus += 10;
  }
  // Steering: Assisted (+0%), Normal (+5%), Simulation (+10%)
  if (cfg.steering_mode == SteeringAssistMode::kNormal) {
    bonus += 5;
  } else if (cfg.steering_mode == SteeringAssistMode::kSimulation) {
    bonus += 10;
  }
  // Traction & Stability Control
  if (!cfg.tcs) bonus += 10;
  if (!cfg.stm) bonus += 10;
  // Shifting: Automatic (+0%), Manual (+5%), Manual + Clutch (+10%)
  const ShiftingMode shift_m = cfg.effective_shifting_mode();
  if (shift_m == ShiftingMode::kManual) {
    bonus += 5;
  } else if (shift_m == ShiftingMode::kManualWithClutch) {
    bonus += 10;
  }
  // Suggested Line: Full (+0%), Braking Only (+5%), Off (+10%)
  if (cfg.suggested_line == SuggestedLineMode::kBrakingOnly) {
    bonus += 5;
  } else if (cfg.suggested_line == SuggestedLineMode::kOff) {
    bonus += 10;
  }
  // Damage & Tire Wear: None (+0%), Cosmetic (+5%), Simulation (+10%)
  if (cfg.damage_mode == DamageMode::kCosmetic) {
    bonus += 5;
  } else if (cfg.damage_mode == DamageMode::kSimulation) {
    bonus += 10;
  }
  // Rewind: On (+0%), Off (+15%)
  if (!cfg.rewind_enabled) {
    bonus += 15;
  }
  // Drivatar AI Difficulty: 0=New Racer (+0%) .. 7=Unbeatable (+35%)
  const int ai = std::clamp(static_cast<int>(cfg.ai_difficulty), 0, 7);
  bonus += ai * 5;
  return bonus;
}

struct AssistTelemetry {
  bool abs_active = false;
  bool tcs_active = false;
  bool stm_active = false;
  bool autobrake_active = false;
  bool clutch_gated = false;
  double target_corner_speed_mps = 0.0;
};

AssistTelemetry apply_driving_assists(const DrivingAssistsConfig& cfg, const drive::Vehicle& vehicle,
                                      const race::IRacingLineProvider* line, drive::Input& io_input);

// ---------------------------------------------------------------------------
// 4. 3D Dynamic Speed-Colored Racing/Braking Line Mesh Builder
// ---------------------------------------------------------------------------

struct RacingLineVertex {
  std::array<float, 3> pos{};
  std::array<float, 4> rgba{};
};

struct RacingLineMesh {
  std::vector<RacingLineVertex> vertices;
  std::vector<uint32_t> indices;
};

RacingLineMesh build_3d_racing_line_ribbon(const race::IRacingLineProvider& line, const std::array<float, 3>& car_pos,
                                           double car_speed_mps, SuggestedLineMode mode,
                                           const std::function<bool(double, double, double&)>& sample_ground_y,
                                           double lookahead_m = 260.0, double step_m = 3.0);

// ---------------------------------------------------------------------------
// 5. Pit-Stop Fallback Splines & HUD Banner Helper
// ---------------------------------------------------------------------------

void build_fallback_pit_splines(const race::IRacingLineProvider& line, std::vector<std::array<float, 3>>& out_pit_in,
                                std::vector<std::array<float, 3>>& out_pit_out);

struct PitBannerInfo {
  bool visible = false;
  std::string title;
  std::string detail;
  float progress_01 = 0.0f;
};

PitBannerInfo format_pit_banner(const drive::PitStopController& pit, const drive::ConsumablesState& cons);

}  // namespace carview
