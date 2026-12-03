#include "drive/damage.h"

#include <algorithm>
#include <cmath>
#include <string_view>
#include <utility>

namespace drive {
namespace {

constexpr double kDegToRad = 3.14159265358979323846 / 180.0;
constexpr double kRpmToRadPerSec = 2.0 * 3.14159265358979323846 / 60.0;

constexpr int kCornerOffset[8][3] = {
    {0, 1, 0},  // f[0]: (-0.5, +0.5, -0.5)
    {1, 1, 0},  // f[1]: (+0.5, +0.5, -0.5)
    {1, 1, 1},  // f[2]: (+0.5, +0.5, +0.5)
    {0, 1, 1},  // f[3]: (-0.5, +0.5, +0.5)
    {0, 0, 0},  // f[4]: (-0.5, -0.5, -0.5)
    {1, 0, 0},  // f[5]: (+0.5, -0.5, -0.5)
    {1, 0, 1},  // f[6]: (+0.5, -0.5, +0.5)
    {0, 0, 1},  // f[7]: (-0.5, -0.5, +0.5)
};

double ramp01(double x, double x0, double x1) {
  return x1 > x0 ? std::clamp((x - x0) / (x1 - x0), 0.0, 1.0) : (x >= x1 ? 1.0 : 0.0);
}

float lerpf(float a, float b, float t) { return a + (b - a) * t; }

double xorshift32_unit(uint32_t& state) {
  if (state == 0u) state = 0x9E3779B9u;
  state ^= state << 13;
  state ^= state >> 17;
  state ^= state << 5;
  return double(state) / 4294967296.0;
}

template <typename Fn>
void visit_voxel_corners(VoxelDamageGrid& grid, const std::array<float, 3>& p_car, float radius_m, float amount,
                         float bias, Fn&& fn) {
  const float r = std::max(0.0f, radius_m);
  const float a = std::clamp(amount, 0.0f, kVoxelMaxImpactAmount);
  if (r <= 1e-6f || a <= 0.0f) return;

  grid.ensure_allocated();
  const float step_x = (grid.bbox_max[0] - grid.bbox_min[0]) / float(VoxelDamageGrid::kGridDim);
  const float step_y = (grid.bbox_max[1] - grid.bbox_min[1]) / float(VoxelDamageGrid::kGridDim);
  const float step_z = (grid.bbox_max[2] - grid.bbox_min[2]) / float(VoxelDamageGrid::kGridDim);

  const float r2 = r * r;
  for (int cz = 0; cz < VoxelDamageGrid::kGridDim; ++cz) {
    for (int cy = 0; cy < VoxelDamageGrid::kGridDim; ++cy) {
      for (int cx = 0; cx < VoxelDamageGrid::kGridDim; ++cx) {
        auto& cell = grid.cells[VoxelDamageGrid::cell_index(cx, cy, cz)];
        for (int k = 0; k < 8; ++k) {
          const float px = grid.bbox_min[0] + float(cx + kCornerOffset[k][0]) * step_x;
          const float py = grid.bbox_min[1] + float(cy + kCornerOffset[k][1]) * step_y;
          const float pz = grid.bbox_min[2] + float(cz + kCornerOffset[k][2]) * step_z;
          const float dx = px - p_car[0];
          const float dy = py - p_car[1];
          const float dz = pz - p_car[2];
          const float d2 = dx * dx + dy * dy + dz * dz;
          if (d2 > r2) continue;
          const float falloff = VoxelDamageGrid::schlick_falloff(std::sqrt(d2), r, bias);
          const float delta = falloff * a;
          if (delta > 0.0f) {
            fn(cell[size_t(k)], delta);
          }
        }
      }
    }
  }
}

void apply_cosmetic_impact(CarDamageState& s, float local_x, float local_y, float local_z, float impact_speed_mps) {
  if (impact_speed_mps < 2.2f) return;

  // Severity scales smoothly from 2.2 m/s (~5 mph scuff) to 30 m/s (~67 mph hard crash).
  const float sev = std::clamp((impact_speed_mps - 2.2f) / 26.0f, 0.03f, 0.85f);

  const float ax = std::fabs(local_x);
  const float az = std::fabs(local_z);
  const bool roof_hit = local_y > 1.15f;
  const bool front_hit = local_z > 0.35f && az >= ax * 0.65f;
  const bool rear_hit = local_z < -0.35f && az >= ax * 0.65f;
  const bool left_hit = local_x < -0.25f && ax >= az * 0.55f;
  const bool right_hit = local_x > 0.25f && ax >= az * 0.55f;

  if (front_hit) s.zone_front = std::min(1.0f, s.zone_front + sev);
  if (rear_hit) s.zone_rear = std::min(1.0f, s.zone_rear + sev);
  if (left_hit) s.zone_left = std::min(1.0f, s.zone_left + sev);
  if (right_hit) s.zone_right = std::min(1.0f, s.zone_right + sev);
  if (roof_hit) s.zone_roof = std::min(1.0f, s.zone_roof + sev);

  // Fallback when impact point is near center: apply to nearest primary face.
  if (!front_hit && !rear_hit && !left_hit && !right_hit && !roof_hit) {
    if (local_z >= 0.0f) s.zone_front = std::min(1.0f, s.zone_front + sev);
    else s.zone_rear = std::min(1.0f, s.zone_rear + sev);
  }

  // 4-corner damage accumulation (car-local +X right, +Z forward):
  auto corner_lateral_weights = [](float lx, float& left_w, float& right_w) {
    const float cx = std::clamp(lx / 0.45f, -1.0f, 1.0f);
    if (cx < 0.0f) {
      const float mag = -cx;
      left_w = 0.55f + 0.45f * mag;
      right_w = 0.55f * std::max(0.0f, 1.0f - mag * 1.4f);
    } else if (cx > 0.0f) {
      left_w = 0.55f * std::max(0.0f, 1.0f - cx * 1.4f);
      right_w = 0.55f + 0.45f * cx;
    } else {
      left_w = 0.55f;
      right_w = 0.55f;
    }
  };
  if (front_hit || (!front_hit && !rear_hit && !left_hit && !right_hit && !roof_hit && local_z >= 0.0f)) {
    float lw = 0.0f, rw = 0.0f;
    corner_lateral_weights(local_x, lw, rw);
    s.corner_fl = std::min(1.0f, s.corner_fl + sev * lw);
    s.corner_fr = std::min(1.0f, s.corner_fr + sev * rw);
  }
  if (rear_hit || (!front_hit && !rear_hit && !left_hit && !right_hit && !roof_hit && local_z < 0.0f)) {
    float lw = 0.0f, rw = 0.0f;
    corner_lateral_weights(local_x, lw, rw);
    s.corner_rl = std::min(1.0f, s.corner_rl + sev * lw);
    s.corner_rr = std::min(1.0f, s.corner_rr + sev * rw);
  }
  if (left_hit && !front_hit && !rear_hit) {
    if (local_z > 0.45f) {
      const float z_w = std::clamp((local_z - 0.35f) / 1.0f, 0.0f, 0.75f);
      s.corner_fl = std::min(1.0f, s.corner_fl + sev * z_w);
    } else if (local_z < -0.45f) {
      const float z_w = std::clamp((-local_z - 0.35f) / 1.0f, 0.0f, 0.75f);
      s.corner_rl = std::min(1.0f, s.corner_rl + sev * z_w);
    }
  }
  if (right_hit && !front_hit && !rear_hit) {
    if (local_z > 0.45f) {
      const float z_w = std::clamp((local_z - 0.35f) / 1.0f, 0.0f, 0.75f);
      s.corner_fr = std::min(1.0f, s.corner_fr + sev * z_w);
    } else if (local_z < -0.45f) {
      const float z_w = std::clamp((-local_z - 0.35f) / 1.0f, 0.0f, 0.75f);
      s.corner_rr = std::min(1.0f, s.corner_rr + sev * z_w);
    }
  }

  // Deterministic part detachment & hood-ajar progression at high zone impact thresholds.
  if (s.zone_front >= 0.85f) s.front_bumper_detached = true;
  if (s.zone_rear >= 0.85f) s.rear_bumper_detached = true;
  if (s.zone_rear >= 0.78f || s.zone_roof >= 0.70f) s.wing_detached = true;
  if (s.zone_left >= 0.65f || s.corner_fl >= 0.85f) s.left_mirror_detached = true;
  if (s.zone_right >= 0.65f || s.corner_fr >= 0.85f) s.right_mirror_detached = true;
  if (s.zone_front > 0.55f) {
    const float ajar = std::clamp((s.zone_front - 0.55f) / 0.35f, 0.0f, 1.0f);
    s.hood_ajar = std::max(s.hood_ajar, ajar);
  }

  // Windshield/glass cracks on moderate-to-hard front or roof hits.
  if ((front_hit || roof_hit) && impact_speed_mps > 8.5f) {
    s.glass_crack = std::min(1.0f, s.glass_crack + sev * 0.85f);
  }
  s.scratch_amount = std::min(1.0f, std::max({s.zone_front, s.zone_rear, s.zone_left, s.zone_right, s.zone_roof}) * 0.92f +
                                        0.25f * sev);
}

void sync_summary_from_channels(CarDamageState& s) {
  const auto& c = s.channels;
  s.part_damage[kDamageGearBox] = c.gearbox;
  s.part_damage[kDamageDriveline] = c.driveline;
  s.part_damage[kDamageSteering] = c.steering;
  s.part_damage[kDamageBodyDrag] = c.body_drag;
  s.part_damage[kDamageFrontDownforce] = c.front_downforce;
  s.part_damage[kDamageRearDownforce] = c.rear_downforce;
  s.part_damage[kDamageBrakes] = 0.25f * (c.brakes[0] + c.brakes[1] + c.brakes[2] + c.brakes[3]);
  s.part_damage[kDamageTires] = 0.25f * (c.tire_wear[0] + c.tire_wear[1] + c.tire_wear[2] + c.tire_wear[3]);
  s.part_damage[kDamageSuspension] = 0.25f * (c.suspension[0] + c.suspension[1] + c.suspension[2] + c.suspension[3]);
  if (s.falloff_boxes.is_electric_motor) {
    s.part_damage[kDamageMotor] = c.engine;
  } else {
    s.part_damage[kDamageEngine] = c.engine;
  }

  s.engine_damage = std::max(s.engine_damage, c.engine);
  s.trans_damage = std::max(s.trans_damage, c.gearbox);
  s.clutch_damage = std::max(s.clutch_damage, c.clutch);
  s.brake_damage_axle[0] = 0.5f * (c.brakes[0] + c.brakes[1]);
  s.brake_damage_axle[1] = 0.5f * (c.brakes[2] + c.brakes[3]);
  s.brake_damage = 0.5f * (s.brake_damage_axle[0] + s.brake_damage_axle[1]);
  s.aero_damage = std::max({c.body_drag, c.front_downforce, c.rear_downforce});
  s.suspension_damage = c.suspension;
  s.tyre_wear = c.tire_wear;
  s.fuel_fraction = c.fuel;
  s.steer_pull_sign = c.steer_pull_sign;
}

void apply_spec_mechanical_collision(CarDamageState& s, float local_x, float local_y, float local_z,
                                     double v_imp_mps) {
  const EDamageDifficulty diff = s.difficulty();
  const double cap = damage_difficulty_mechanical_cap(diff);
  if (cap <= 0.0 || v_imp_mps <= 0.0) return;

  const auto defs = init_damage_mod_defs(s.mod_defs, diff);
  const std::array<float, 3> p_local{local_x, local_y, local_z};

  auto roll = [&](int part_idx, float zone_w, float& accum) -> bool {
    if (zone_w <= 0.0f) return false;
    const DamageModDefMps& d = defs[size_t(part_idx)];
    if (v_imp_mps < d.damage_min_impact_mps || !(d.damage_max > 0.0)) return false;
    const double p = d.probability_min + (d.probability_max - d.probability_min) *
                                             ramp01(v_imp_mps, d.probability_min_impact_mps, d.probability_max_impact_mps);
    if (xorshift32_unit(s.rng) >= p) return false;
    const double v_eff = v_imp_mps * (1.0 + d.random_impact * (2.0 * xorshift32_unit(s.rng) - 1.0));
    const double d_raw =
        d.damage_min + (d.damage_max - d.damage_min) * ramp01(v_eff, d.damage_min_impact_mps, d.damage_max_impact_mps);
    const float before = accum;
    accum = float(std::min(double(accum) + d_raw * double(zone_w) * cap, cap));
    return accum > before;
  };

  // Zone 0: Body / Center -> GearBox, Driveline, BodyDrag
  const float w_body = s.falloff_boxes.zone_weight(kZoneBodyCenter, p_local);
  roll(kDamageGearBox, w_body, s.channels.gearbox);
  roll(kDamageDriveline, w_body, s.channels.driveline);
  roll(kDamageBodyDrag, w_body, s.channels.body_drag);

  // Zone 1: Front -> Steering, FrontDownforce; + Engine/Motor & Clutch if front-engined
  const float w_front = s.falloff_boxes.zone_weight(kZoneFront, p_local);
  if (roll(kDamageSteering, w_front, s.channels.steering) && !s.channels.steer_pull_locked) {
    s.channels.steer_pull_sign = (local_x > 0.0f) ? 1.0f : -1.0f;
    s.channels.steer_pull_locked = true;
  }
  roll(kDamageFrontDownforce, w_front, s.channels.front_downforce);

  // Zone 2: Rear -> RearDownforce; + Engine/Motor & Clutch if mid/rear-engined
  const float w_rear = s.falloff_boxes.zone_weight(kZoneRear, p_local);
  roll(kDamageRearDownforce, w_rear, s.channels.rear_downforce);

  const int engine_part = s.falloff_boxes.is_electric_motor ? kDamageMotor : kDamageEngine;
  const float w_engine = s.falloff_boxes.front_engined ? w_front : w_rear;
  roll(engine_part, w_engine, s.channels.engine);
  roll(kDamageGearBox, w_engine, s.channels.clutch);

  // Zones 3..6: Wheels (FL->0, FR->1, RR->3, RL->2) -> per-wheel Brakes, Suspension, Tires
  constexpr std::pair<DamageZone, size_t> kWheelZones[4] = {
      {kZoneWheelFL, 0u},
      {kZoneWheelFR, 1u},
      {kZoneWheelRR, 3u},
      {kZoneWheelRL, 2u},
  };
  for (const auto& [zone, wi] : kWheelZones) {
    const float ww = s.falloff_boxes.zone_weight(zone, p_local);
    roll(kDamageBrakes, ww, s.channels.brakes[wi]);
    roll(kDamageSuspension, ww, s.channels.suspension[wi]);
    roll(kDamageTires, ww, s.channels.tire_wear[wi]);
  }

  sync_summary_from_channels(s);
}

}  // namespace

EDamageDifficulty to_damage_difficulty(DamageMode mode) {
  switch (mode) {
    case DamageMode::kLimited: return EDamageDifficulty::kLimited;
    case DamageMode::kSimulation: return EDamageDifficulty::kSimulation;
    case DamageMode::kCosmetic:
    case DamageMode::kNone:
    default: return EDamageDifficulty::kCosmetic;
  }
}

DamageMode from_damage_difficulty(EDamageDifficulty diff) {
  switch (diff) {
    case EDamageDifficulty::kLimited: return DamageMode::kLimited;
    case EDamageDifficulty::kSimulation: return DamageMode::kSimulation;
    case EDamageDifficulty::kCosmetic:
    default: return DamageMode::kCosmetic;
  }
}

const char* damage_difficulty_name(EDamageDifficulty diff) {
  switch (diff) {
    case EDamageDifficulty::kCosmetic: return "Cosmetic";
    case EDamageDifficulty::kLimited: return "Limited";
    case EDamageDifficulty::kSimulation: return "Simulation";
    default: return "Cosmetic";
  }
}

double damage_difficulty_severity_scale(EDamageDifficulty diff) {
  return diff == EDamageDifficulty::kSimulation ? 1.0 : 0.5;
}

double damage_difficulty_mechanical_cap(EDamageDifficulty diff) {
  return diff == EDamageDifficulty::kCosmetic ? 0.0 : 1.0;
}

bool damage_difficulty_overrev_enabled(EDamageDifficulty diff) {
  return diff == EDamageDifficulty::kSimulation;
}

bool damage_difficulty_bumpstop_enabled(EDamageDifficulty diff) {
  return diff == EDamageDifficulty::kLimited || diff == EDamageDifficulty::kSimulation;
}

double damage_difficulty_sputter_max_rate(EDamageDifficulty diff) {
  switch (diff) {
    case EDamageDifficulty::kSimulation: return kEngineSputterMaxRateSim;
    case EDamageDifficulty::kLimited: return kEngineSputterMaxRateLimited;
    case EDamageDifficulty::kCosmetic:
    default: return 0.0;
  }
}

float surface_car_damage_scalar(std::string_view surface_name) {
  if (surface_name == "GuardRail") return 2.0f;
  if (surface_name == "CarCarbonFiber" || surface_name == "CarPartAluminum" || surface_name == "CarPartCarbonFiber")
    return 1.65f;
  if (surface_name == "CarAluminum") return 1.6f;
  return 1.0f;
}

const char* damage_mode_name(DamageMode m) {
  switch (m) {
    case DamageMode::kNone: return "NONE";
    case DamageMode::kCosmetic: return "COSMETIC";
    case DamageMode::kSimulation: return "SIMULATION";
    case DamageMode::kLimited: return "LIMITED";
    default: return "COSMETIC";
  }
}

const std::array<DamageModDef, kDamagePartCount>& default_damage_mod_defs() {
  // gamedb.slt List_DamageModDef as shipped: ModZeroDamage, ModFullDamage,
  // DamageMinImpact, DamageMaxImpact, DamageMin, DamageMax, RandomImpact,
  // ProbabilityMinImpact, ProbabilityMaxImpact, ProbabilityMin, ProbabilityMax.
  static const std::array<DamageModDef, kDamagePartCount> rows{{
      {1.0, 8.0, 25, 100, 0.2, 1.0, 0.1, 0, 75, 0.3, 1.0},    // GearBox
      {1.0, 8.0, 25, 100, 0.1, 1.0, 0.2, 0, 75, 0.3, 1.0},    // Driveline
      {0.0, 4.0, 25, 100, 0.25, 1.0, 0.1, 0, 75, 0.3, 1.0},   // Steering
      {1.0, 2.0, 5, 75, 0.05, 1.0, 0.2, 0, 40, 0.5, 1.0},     // BodyDrag
      {1.0, 0.1, 5, 50, 0.1, 1.0, 0.2, 0, 30, 0.5, 1.0},      // FrontDownforce
      {1.0, 0.1, 5, 50, 0.1, 1.0, 0.2, 0, 30, 0.5, 1.0},      // RearDownforce
      {1.0, 0.1, 10, 100, 0.1, 1.0, 0.05, 0, 75, 0.3, 1.0},   // Brakes
      {1.0, 1.0, 20, 150, 0.0, 0.0, 0.3, 0, 150, 0.3, 1.0},   // Tires
      {1.0, 0.2, 15, 100, 0.2, 1.0, 0.05, 0, 75, 0.3, 1.0},   // Suspension
      {1.0, 0.05, 15, 100, 0.2, 1.0, 0.05, 0, 75, 0.2, 1.0},  // Engine
      {1.0, 0.05, 15, 100, 0.2, 1.0, 0.05, 0, 75, 0.2, 1.0},  // Motor
  }};
  return rows;
}

int damage_part_by_name(const char* name) {
  static const char* names[kDamagePartCount] = {"GearBox",        "Driveline",     "Steering",  "BodyDrag",
                                                "FrontDownforce", "RearDownforce", "Brakes",    "Tires",
                                                "Suspension",     "Engine",        "Motor"};
  if (!name) return -1;
  for (int i = 0; i < kDamagePartCount; ++i)
    if (std::string_view(name) == names[i]) return i;
  return -1;
}

double effective_mod_full_damage(const DamageModDef& def, EDamageDifficulty diff) {
  const double scale = damage_difficulty_severity_scale(diff);
  return def.mod_zero + scale * (def.mod_full - def.mod_zero);
}

double evaluate_damage_modifier(const DamageModDef& def, EDamageDifficulty diff, double accum) {
  if (diff == EDamageDifficulty::kCosmetic) return def.mod_zero;
  const double mod_full_eff = effective_mod_full_damage(def, diff);
  return def.mod_zero + (mod_full_eff - def.mod_zero) * std::clamp(accum, 0.0, 1.0);
}

DamageModDefMps init_damage_mod_def(const DamageModDef& row_mph, EDamageDifficulty diff) {
  DamageModDefMps out{};
  out.mod_zero = row_mph.mod_zero;
  out.mod_full = row_mph.mod_full;
  out.mod_full_eff = effective_mod_full_damage(row_mph, diff);
  out.damage_min_impact_mps = row_mph.damage_min_impact * kMphToMps;
  out.damage_max_impact_mps = row_mph.damage_max_impact * kMphToMps;
  out.damage_min = row_mph.damage_min;
  out.damage_max = row_mph.damage_max;
  out.random_impact = row_mph.random_impact;
  out.probability_min_impact_mps = row_mph.probability_min_impact * kMphToMps;
  out.probability_max_impact_mps = row_mph.probability_max_impact * kMphToMps;
  out.probability_min = row_mph.probability_min;
  out.probability_max = row_mph.probability_max;
  return out;
}

std::array<DamageModDefMps, kDamagePartCount> init_damage_mod_defs(
    const std::array<DamageModDef, kDamagePartCount>& rows_mph, EDamageDifficulty diff) {
  std::array<DamageModDefMps, kDamagePartCount> out{};
  for (size_t i = 0; i < kDamagePartCount; ++i) {
    out[i] = init_damage_mod_def(rows_mph[i], diff);
  }
  return out;
}

float DamageFalloffBox::weight(const std::array<float, 3>& p_local) const {
  float w = 1.0f;
  for (size_t a = 0; a < 3; ++a) {
    const float d = std::fabs(p_local[a] - center[a]);
    const float span = outer_half[a] - inner_half[a];
    float wa = 0.0f;
    if (span > 1e-6f) {
      wa = std::clamp(1.0f - (d - inner_half[a]) / span, 0.0f, 1.0f);
    } else {
      wa = (d <= inner_half[a]) ? 1.0f : 0.0f;
    }
    w = std::min(w, wa);
  }
  return w;
}

DamageFalloffBoxes DamageFalloffBoxes::build(const std::array<float, 3>& center, const std::array<float, 3>& half,
                                             float bounding_radius, float z_front, float z_rear, bool front_engined,
                                             bool is_electric_motor) {
  DamageFalloffBoxes out{};
  out.front_engined = front_engined;
  out.is_electric_motor = is_electric_motor;

  const float cx = center[0], cy = center[1], cz = center[2];
  const float hx = std::fabs(half[0]), hy = std::fabs(half[1]), hz = std::fabs(half[2]);
  const float R = (bounding_radius > 0.0f) ? bounding_radius : std::sqrt(hx * hx + hy * hy + hz * hz);
  const float W = std::fabs(z_front - z_rear);

  // Zone 0: Body / Center
  out.boxes[kZoneBodyCenter] = {{0.0f, 0.0f, 0.0f}, {2.0f * R, 2.0f * R, 2.0f * R}, {3.0f * R, 3.0f * R, 3.0f * R}};
  // Zone 1: Front
  out.boxes[kZoneFront] = {{cx, cy, cz + hz}, {hx + 1.0f, hy + 1.0f, 0.9f * hz}, {hx + 2.0f, hy + 2.0f, 1.1f * hz}};
  // Zone 2: Rear
  out.boxes[kZoneRear] = {{cx, cy, cz - hz}, {hx + 1.0f, hy + 1.0f, 0.9f * hz}, {hx + 2.0f, hy + 2.0f, 1.1f * hz}};
  // Zones 3..6: Wheels (FL, FR, RR, RL)
  const std::array<float, 3> wheel_inner{0.9f * hx, 1.25f * hy, 0.45f * W};
  const std::array<float, 3> wheel_outer{1.1f * hx, 1.50f * hy, 0.55f * W};
  out.boxes[kZoneWheelFL] = {{cx - hx, cy - hy, z_front}, wheel_inner, wheel_outer};
  out.boxes[kZoneWheelFR] = {{cx + hx, cy - hy, z_front}, wheel_inner, wheel_outer};
  out.boxes[kZoneWheelRR] = {{cx + hx, cy - hy, z_rear}, wheel_inner, wheel_outer};
  out.boxes[kZoneWheelRL] = {{cx - hx, cy - hy, z_rear}, wheel_inner, wheel_outer};
  return out;
}

float DamageFalloffBoxes::zone_weight(DamageZone zone, const std::array<float, 3>& p_local) const {
  const int idx = int(zone);
  if (idx < 0 || idx >= kDamageZoneCount) return 0.0f;
  return boxes[size_t(idx)].weight(p_local);
}

std::array<float, MechanicalDamageChannels::kChannelCount> MechanicalDamageChannels::to_array() const {
  return {
      rear_downforce,
      body_drag,
      driveline,
      engine,
      front_downforce,
      gearbox,
      steering,
      clutch,
      fuel,
      tire_wear[0],
      tire_wear[1],
      tire_wear[2],
      tire_wear[3],
      brakes[0],
      brakes[1],
      brakes[2],
      brakes[3],
      suspension[0],
      suspension[1],
      suspension[2],
      suspension[3],
  };
}

void MechanicalDamageChannels::from_array(const std::array<float, kChannelCount>& a) {
  rear_downforce = std::clamp(a[0], 0.0f, 1.0f);
  body_drag = std::clamp(a[1], 0.0f, 1.0f);
  driveline = std::clamp(a[2], 0.0f, 1.0f);
  engine = std::clamp(a[3], 0.0f, 1.0f);
  front_downforce = std::clamp(a[4], 0.0f, 1.0f);
  gearbox = std::clamp(a[5], 0.0f, 1.0f);
  steering = std::clamp(a[6], 0.0f, 1.0f);
  clutch = std::clamp(a[7], 0.0f, 1.0f);
  fuel = std::clamp(a[8], 0.0f, 1.0f);
  for (size_t i = 0; i < 4; ++i) {
    tire_wear[i] = std::clamp(a[9 + i], 0.0f, 1.0f);
    brakes[i] = std::clamp(a[13 + i], 0.0f, 1.0f);
    suspension[i] = std::clamp(a[17 + i], 0.0f, 1.0f);
  }
}

VoxelImpactCurveParams compute_voxel_impact_params(float speed_mps, bool is_secondary) {
  VoxelImpactCurveParams out{};
  if (is_secondary || speed_mps >= kVoxelSecondarySpeedOffset) {
    const float v = (speed_mps >= kVoxelSecondarySpeedOffset) ? (speed_mps - kVoxelSecondarySpeedOffset) : speed_mps;
    const float v_lo = float(30.0 * kMphToMps);
    const float v_hi = float(60.0 * kMphToMps);
    const float t = std::clamp((v - v_lo) / (v_hi - v_lo), 0.0f, 1.0f);
    out.radius_m = 0.5f * t;
    out.amount = std::clamp(0.9f * t, 0.0f, kVoxelMaxImpactAmount);
    return out;
  }

  const float v = std::max(0.0f, speed_mps);
  const float v60 = float(60.0 * kMphToMps);
  const float v120 = float(120.0 * kMphToMps);
  const float v180 = float(180.0 * kMphToMps);
  if (v <= 0.0f) return out;
  if (v <= v60) {
    const float t = v / v60;
    out.radius_m = lerpf(0.0f, 0.4f, t);
    out.amount = lerpf(0.0f, 0.2f, t);
  } else if (v <= v120) {
    const float t = (v - v60) / (v120 - v60);
    out.radius_m = lerpf(0.4f, 1.0f, t);
    out.amount = lerpf(0.2f, 0.5f, t);
  } else if (v <= v180) {
    const float t = (v - v120) / (v180 - v120);
    out.radius_m = lerpf(1.0f, 3.0f, t);
    out.amount = lerpf(0.5f, 1.0f, t);
  } else {
    out.radius_m = 3.0f;
    out.amount = 1.0f;
  }
  out.amount = std::clamp(out.amount, 0.0f, kVoxelMaxImpactAmount);
  return out;
}

float VoxelDamageGrid::schlick_falloff(float dist, float radius, float bias) {
  if (radius <= 1e-6f || dist >= radius) return 0.0f;
  const float t = std::clamp(1.0f - dist / radius, 0.0f, 1.0f);
  if (t <= 0.0f) return 0.0f;
  if (t >= 1.0f) return 1.0f;
  const float b = std::clamp(bias, 1e-4f, 1.0f - 1e-4f);
  return t / ((1.0f / b - 2.0f) * (1.0f - t) + 1.0f);
}

float VoxelDamageGrid::apply_corner_damage(float val_old, float delta) {
  const float d = std::clamp(delta, 0.0f, kVoxelMaxImpactAmount);
  return std::clamp(val_old + (1.0f - val_old) * d, 0.0f, 1.0f);
}

float VoxelDamageGrid::rewind_corner_damage(float val_cur, float delta) {
  const float d = std::clamp(delta, 0.0f, kVoxelMaxImpactAmount);
  const float denom = 1.0f - d;
  if (denom <= 1e-6f) return 0.0f;
  float v = (val_cur - d) / denom;
  if (v < kVoxelRewindSnapThreshold) v = 0.0f;
  return std::clamp(v, 0.0f, 1.0f);
}

void VoxelDamageGrid::ensure_allocated() {
  if (cells.size() != kCellCount) {
    cells.assign(kCellCount, std::array<float, 8>{});
  }
}

void VoxelDamageGrid::set_bounds(const std::array<float, 3>& min_pt, const std::array<float, 3>& max_pt) {
  bbox_min = min_pt;
  bbox_max = max_pt;
}

void VoxelDamageGrid::reset() {
  cells.clear();
  history.clear();
}

void VoxelDamageGrid::apply_impact_car_space(const std::array<float, 3>& p_car, float radius_m, float amount,
                                             float bias, double timestamp_s, bool record_history) {
  const float a = std::clamp(amount, 0.0f, kVoxelMaxImpactAmount);
  if (radius_m <= 1e-6f || a <= 0.0f) return;
  visit_voxel_corners(*this, p_car, radius_m, a, bias,
                      [](float& corner, float delta) { corner = apply_corner_damage(corner, delta); });
  if (record_history) {
    history.push_back(VoxelImpactEvent{p_car, radius_m, a, bias, timestamp_s});
  }
}

void VoxelDamageGrid::apply_impact_physics_space(const std::array<float, 3>& p_phys, float speed_mps,
                                                 bool is_secondary, float bias, double timestamp_s,
                                                 bool record_history) {
  const VoxelImpactCurveParams curve = compute_voxel_impact_params(speed_mps, is_secondary);
  if (curve.radius_m <= 1e-6f || curve.amount <= 0.0f) return;
  // Convert physics +Z forward to .carbin -Z forward: p_car = (p.x, p.y, -p.z).
  const std::array<float, 3> p_car{p_phys[0], p_phys[1], -p_phys[2]};
  apply_impact_car_space(p_car, curve.radius_m, curve.amount, bias, timestamp_s, record_history);
}

void VoxelDamageGrid::rewind_impact_car_space(const std::array<float, 3>& p_car, float radius_m, float amount,
                                              float bias) {
  if (cells.size() != kCellCount) return;
  const float a = std::clamp(amount, 0.0f, kVoxelMaxImpactAmount);
  if (radius_m <= 1e-6f || a <= 0.0f) return;
  visit_voxel_corners(*this, p_car, radius_m, a, bias,
                      [](float& corner, float delta) { corner = rewind_corner_damage(corner, delta); });
}

bool VoxelDamageGrid::rewind_last_impact() {
  if (history.empty()) return false;
  const VoxelImpactEvent ev = history.back();
  history.pop_back();
  rewind_impact_car_space(ev.p_car, ev.radius_m, ev.amount, ev.bias);
  return true;
}

size_t VoxelDamageGrid::rewind_to_time(double target_timestamp_s) {
  size_t undone = 0;
  while (!history.empty() && history.back().timestamp_s > target_timestamp_s) {
    rewind_last_impact();
    ++undone;
  }
  return undone;
}

float VoxelDamageGrid::sample_trilinear(const std::array<float, 3>& pos_car) const {
  if (cells.size() != kCellCount) return 0.0f;
  int cell[3]{};
  float frac[3]{};
  for (size_t a = 0; a < 3; ++a) {
    const float span = bbox_max[a] - bbox_min[a];
    const float scale = span > 1e-6f ? (float(kGridDim) / span) : 0.0f;
    const float g = std::clamp((pos_car[a] - bbox_min[a]) * scale, 0.0f, float(kGridDim));
    const int c = std::clamp(int(std::floor(g)), 0, kGridDim - 1);
    cell[a] = c;
    frac[a] = std::clamp(g - float(c), 0.0f, 1.0f);
  }
  const auto& v = cells[cell_index(cell[0], cell[1], cell[2])];
  // c_hi = v[0..3] = (0,1,0),(1,1,0),(1,1,1),(0,1,1)
  // c_lo = v[4..7] = (0,0,0),(1,0,0),(1,0,1),(0,0,1)
  // y_lerp = lerp(c_lo.xywz, c_hi.xywz, frac.y) -> (x0z0, x1z0, x0z1, x1z1)
  const float y_x0z0 = lerpf(v[4], v[0], frac[1]);
  const float y_x1z0 = lerpf(v[5], v[1], frac[1]);
  const float y_x0z1 = lerpf(v[7], v[3], frac[1]);
  const float y_x1z1 = lerpf(v[6], v[2], frac[1]);
  const float z_x0 = lerpf(y_x0z0, y_x0z1, frac[2]);
  const float z_x1 = lerpf(y_x1z0, y_x1z1, frac[2]);
  return std::clamp(lerpf(z_x0, z_x1, frac[0]), 0.0f, 1.0f);
}

float VoxelDamageGrid::compute_morph_t(const std::array<float, 3>& pos_car, float morph_scale, float clamp_min,
                                       float clamp_max) const {
  const float dmg = sample_trilinear(pos_car);
  const float d_clamped = std::clamp(dmg, clamp_min, clamp_max);
  return std::clamp(d_clamped * morph_scale, 0.0f, 1.0f);
}

float VoxelDamageGrid::compute_tex_t(const std::array<float, 3>& pos_car, float tex_scale, float clamp_min,
                                     float clamp_max) const {
  const float dmg = sample_trilinear(pos_car);
  const float d_clamped = std::clamp(dmg, clamp_min, clamp_max);
  return std::clamp(d_clamped * tex_scale, 0.0f, 1.0f);
}

std::array<float, 3> VoxelDamageGrid::deform_vertex(const std::array<float, 3>& pos_car,
                                                    const std::array<float, 3>& morph_delta_meters, float morph_scale,
                                                    float clamp_min, float clamp_max) const {
  const float mt = compute_morph_t(pos_car, morph_scale, clamp_min, clamp_max);
  return {
      pos_car[0] + mt * morph_delta_meters[0],
      pos_car[1] + mt * morph_delta_meters[1],
      pos_car[2] + mt * morph_delta_meters[2],
  };
}

std::array<float, 3> VoxelDamageGrid::displace_lamp_car_space(const std::array<float, 3>& lamp_pos_car,
                                                              const std::array<int8_t, 3>& crush_offset,
                                                              float morph_scale) const {
  const float mt = compute_morph_t(lamp_pos_car, morph_scale);
  return {
      lamp_pos_car[0] + mt * (float(crush_offset[0]) / 256.0f),
      lamp_pos_car[1] + mt * (float(crush_offset[1]) / 256.0f),
      lamp_pos_car[2] + mt * (float(crush_offset[2]) / 256.0f),
  };
}

std::array<float, 3> VoxelDamageGrid::displace_lamp_body_space(const std::array<float, 3>& lamp_pos_body,
                                                               const std::array<int8_t, 3>& crush_offset,
                                                               float morph_scale) const {
  const std::array<float, 3> pos_car{lamp_pos_body[0], lamp_pos_body[1], -lamp_pos_body[2]};
  const float mt = compute_morph_t(pos_car, morph_scale);
  return {
      lamp_pos_body[0] + mt * (float(crush_offset[0]) / 256.0f),
      lamp_pos_body[1] + mt * (float(crush_offset[1]) / 256.0f),
      lamp_pos_body[2] + mt * (float(crush_offset[2]) / 256.0f),
  };
}

float accumulate_part_impact_damage(float cur_part_dmg, const std::array<float, 3>& part_center_car,
                                    float part_radius_m, const std::array<float, 3>& p_car, float impact_radius_m,
                                    float impact_amount, float* out_delta_p) {
  if (out_delta_p) *out_delta_p = 0.0f;
  if (impact_radius_m <= kPartDetachMinRadiusM || impact_amount <= 0.0f) return cur_part_dmg;
  const float dx = part_center_car[0] - p_car[0];
  const float dy = part_center_car[1] - p_car[1];
  const float dz = part_center_car[2] - p_car[2];
  const float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
  const float sum_r = std::max(0.0f, part_radius_m) + impact_radius_m;
  if (sum_r <= 1e-6f || dist >= sum_r) return cur_part_dmg;
  const float delta_p = std::clamp((1.0f - dist / sum_r) * std::clamp(impact_amount, 0.0f, kVoxelMaxImpactAmount), 0.0f,
                                   kVoxelMaxImpactAmount);
  if (out_delta_p) *out_delta_p = delta_p;
  return VoxelDamageGrid::apply_corner_damage(cur_part_dmg, delta_p);
}

float rewind_part_impact_damage(float cur_part_dmg, float delta_p) {
  return VoxelDamageGrid::rewind_corner_damage(cur_part_dmg, delta_p);
}

PaintScrapeResult evaluate_paint_scrape_wipe(const std::array<float, 3>& clean_paint_rgb,
                                             const std::array<float, 4>& dmg_tex_rgba, float tex_t,
                                             float damage_alpha_scale, float spec_kill, float env_kill,
                                             float alpha_env_kill) {
  PaintScrapeResult out{};
  const float t = std::clamp(tex_t, 0.0f, 1.0f);
  const float a_dmg = std::clamp(dmg_tex_rgba[3], 0.0f, 1.0f);
  const float alpha_scale = std::max(1e-4f, damage_alpha_scale);
  const float clean_w = std::clamp(((1.0f - t) - (a_dmg - alpha_scale)) / alpha_scale, 0.0f, 1.0f);
  for (size_t i = 0; i < 3; ++i) {
    const float dmg_rgb = dmg_tex_rgba[i] * a_dmg;
    out.albedo[i] = lerpf(dmg_rgb, clean_paint_rgb[i], clean_w);
  }
  out.spec_mult = std::clamp(1.0f - t * spec_kill * a_dmg, 0.0f, 1.0f);
  out.env_mult = std::clamp(1.0f - t * env_kill, 0.0f, 1.0f) *
                 std::clamp(1.0f - t * alpha_env_kill * a_dmg, 0.0f, 1.0f);
  return out;
}

CrackedGlassResult evaluate_cracked_glass(const std::array<float, 3>& glass_rgb, float glass_alpha,
                                          const std::array<float, 4>& crack_rgba, float g_dmg,
                                          float glass_max_opacity) {
  CrackedGlassResult out{glass_rgb, glass_alpha};
  if (g_dmg > 0.0f) {
    for (size_t i = 0; i < 3; ++i) {
      out.rgb[i] = glass_rgb[i] + crack_rgba[i] * g_dmg;
    }
    const float lum = (crack_rgba[0] + crack_rgba[1] + crack_rgba[2]) / 3.0f;
    out.alpha = (glass_alpha + g_dmg * lum) * crack_rgba[3];
  }
  out.alpha = std::clamp(out.alpha, 0.0f, std::clamp(glass_max_opacity, 0.0f, 1.0f));
  return out;
}

void CarDamageState::reset() {
  const DamageMode keep_mode = mode;
  const auto keep_defs = mod_defs;
  const auto keep_boxes = falloff_boxes;
  const bool keep_spec = spec_model_active;
  const auto keep_bmin = voxel_grid.bbox_min;
  const auto keep_bmax = voxel_grid.bbox_max;
  *this = CarDamageState{};
  mode = keep_mode;
  mod_defs = keep_defs;
  falloff_boxes = keep_boxes;
  spec_model_active = keep_spec;
  voxel_grid.set_bounds(keep_bmin, keep_bmax);
}

void CarDamageState::set_difficulty(EDamageDifficulty diff) {
  mode = from_damage_difficulty(diff);
  spec_model_active = true;
}

EDamageDifficulty CarDamageState::difficulty() const { return to_damage_difficulty(mode); }

void CarDamageState::configure_falloff_boxes(const std::array<float, 3>& center, const std::array<float, 3>& half,
                                             float bounding_radius, float z_front, float z_rear, bool front_engined,
                                             bool is_electric_motor) {
  falloff_boxes =
      DamageFalloffBoxes::build(center, half, bounding_radius, z_front, z_rear, front_engined, is_electric_motor);
  // Mirror car-space exterior bbox (-Z forward) onto the 10x10x10 voxel grid.
  voxel_grid.set_bounds({center[0] - half[0], center[1] - half[1], -center[2] - half[2]},
                        {center[0] + half[0], center[1] + half[1], -center[2] + half[2]});
  spec_model_active = true;
}

void CarDamageState::record_collision(float local_x, float local_y, float local_z, float impact_speed_mps,
                                      float surface_damage_scalar, float rollover_scale, double timestamp_s,
                                      bool is_secondary) {
  spec_model_active = true;
  if (mode == DamageMode::kNone) return;

  if (!is_secondary) {
    apply_cosmetic_impact(*this, local_x, local_y, local_z, impact_speed_mps);
  }
  voxel_grid.apply_impact_physics_space({local_x, local_y, local_z}, impact_speed_mps, is_secondary, 0.5f, timestamp_s);

  if (!is_secondary) {
    const double v_imp = double(impact_speed_mps) * double(surface_damage_scalar) * double(rollover_scale);
    apply_spec_mechanical_collision(*this, local_x, local_y, local_z, v_imp);
  }
}

void CarDamageState::record_impact(float local_x, float local_y, float local_z, float impact_speed_mps) {
  if (mode == DamageMode::kNone || impact_speed_mps < 2.2f) return;

  apply_cosmetic_impact(*this, local_x, local_y, local_z, impact_speed_mps);
  voxel_grid.apply_impact_physics_space({local_x, local_y, local_z}, impact_speed_mps);

  if (!mechanical()) return;

  if (spec_model_active) {
    apply_spec_mechanical_collision(*this, local_x, local_y, local_z, double(impact_speed_mps));
    return;
  }

  // Legacy Q102 unzoned impact path for callers that do not configure falloff boxes / EDamageDifficulty.
  const double mph = double(impact_speed_mps) / kMphToMps;
  const double share = mode == DamageMode::kLimited ? 0.5 : 1.0;
  for (int i = 0; i < kDamagePartCount; ++i) {
    const DamageModDef& d = mod_defs[size_t(i)];
    const double impact = mph * (1.0 + d.random_impact * (2.0 * xorshift32_unit(rng) - 1.0));
    if (impact < d.damage_min_impact || !(d.damage_max > 0)) continue;
    const double chance = d.probability_min + (d.probability_max - d.probability_min) *
                                                  ramp01(impact, d.probability_min_impact, d.probability_max_impact);
    if (xorshift32_unit(rng) >= chance) continue;
    const double add =
        d.damage_min + (d.damage_max - d.damage_min) * ramp01(impact, d.damage_min_impact, d.damage_max_impact);
    part_damage[size_t(i)] = float(std::clamp(double(part_damage[size_t(i)]) + add * share, 0.0, 1.0));
  }
  engine_damage = std::max(engine_damage, std::max(part_damage[kDamageEngine], part_damage[kDamageMotor]));
  trans_damage = std::max(trans_damage, part_damage[kDamageGearBox]);
  brake_damage = std::max(brake_damage, part_damage[kDamageBrakes]);
  brake_damage_axle = {brake_damage, brake_damage};
  aero_damage = std::max({aero_damage, part_damage[kDamageBodyDrag], part_damage[kDamageFrontDownforce],
                          part_damage[kDamageRearDownforce]});
  for (auto& sd : suspension_damage) sd = std::max(sd, part_damage[kDamageSuspension]);
  steer_pull_sign = local_x < 0 ? -1.0f : 1.0f;

  // Keep 21-channel struct mirrored.
  channels.gearbox = part_damage[kDamageGearBox];
  channels.driveline = part_damage[kDamageDriveline];
  channels.steering = part_damage[kDamageSteering];
  channels.body_drag = part_damage[kDamageBodyDrag];
  channels.front_downforce = part_damage[kDamageFrontDownforce];
  channels.rear_downforce = part_damage[kDamageRearDownforce];
  channels.engine = std::max(part_damage[kDamageEngine], part_damage[kDamageMotor]);
  channels.clutch = clutch_damage;
  channels.fuel = fuel_fraction;
  channels.brakes = {brake_damage, brake_damage, brake_damage, brake_damage};
  channels.suspension = suspension_damage;
  channels.tire_wear = tyre_wear;
  channels.steer_pull_sign = steer_pull_sign;
}

void CarDamageState::record_clutch_grind(float amount) {
  if (!mechanical() || amount <= 0.0f) return;
  clutch_damage = std::min(1.0f, clutch_damage + amount);
  trans_damage = std::min(1.0f, trans_damage + amount * 0.75f);
  channels.clutch = std::min(1.0f, channels.clutch + amount);
  channels.gearbox = std::min(1.0f, channels.gearbox + amount * 0.75f);
}

void CarDamageState::step_overrev_rad(double dt, double engine_rad_s, double redline_rad_s,
                                      double rev_limiter_cut_elapsed_s) {
  if (dt <= 0.0 || mode == DamageMode::kNone) return;
  if (!damage_difficulty_overrev_enabled(difficulty())) return;
  if (rev_limiter_cut_elapsed_s < kOverRevCutDelaySec) return;
  if (engine_rad_s <= redline_rad_s + kOverRevThresholdRadPerSec) return;

  const float add = float(kOverRevDamagePerSec * dt);
  channels.engine = std::min(1.0f, channels.engine + add);
  const int eng_part = falloff_boxes.is_electric_motor ? kDamageMotor : kDamageEngine;
  part_damage[size_t(eng_part)] = std::min(1.0f, part_damage[size_t(eng_part)] + add);
  engine_damage = std::max(engine_damage, channels.engine);
}

void CarDamageState::step_overrev(double dt, double engine_rpm, double redline_rpm,
                                  double rev_limiter_cut_elapsed_s) {
  step_overrev_rad(dt, engine_rpm * kRpmToRadPerSec, redline_rpm * kRpmToRadPerSec, rev_limiter_cut_elapsed_s);
}

void CarDamageState::step_bumpstop(double dt, const std::array<double, 4>& compression_m, double threshold_m,
                                   double min_time_s, double damage_per_sec) {
  if (dt <= 0.0 || mode == DamageMode::kNone) return;
  if (!damage_difficulty_bumpstop_enabled(difficulty())) return;
  for (size_t w = 0; w < 4; ++w) {
    if (compression_m[w] > threshold_m) {
      bumpstop_time_s[w] += dt;
      if (bumpstop_time_s[w] > min_time_s && damage_per_sec > 0.0) {
        const float add = float(damage_per_sec * dt);
        channels.suspension[w] = std::min(1.0f, channels.suspension[w] + add);
        suspension_damage[w] = std::max(suspension_damage[w], channels.suspension[w]);
      }
    } else {
      bumpstop_time_s[w] = 0.0;
    }
  }
  part_damage[kDamageSuspension] =
      0.25f * (channels.suspension[0] + channels.suspension[1] + channels.suspension[2] + channels.suspension[3]);
}

double CarDamageState::engine_sputter_rate_hz() const {
  if (!mechanical() || mode == DamageMode::kNone) return 0.0;
  const double eng = double(spec_model_active ? channels.engine : engine_damage);
  if (eng <= kEngineSputterStartDamage) return 0.0;
  const double t = std::clamp((eng - kEngineSputterStartDamage) / (1.0 - kEngineSputterStartDamage), 0.0, 1.0);
  return t * damage_difficulty_sputter_max_rate(difficulty());
}

bool CarDamageState::step_engine_sputter(double dt) {
  if (dt <= 0.0 || !mechanical() || mode == DamageMode::kNone) {
    sputter_cut_remaining_s = 0.0;
    return false;
  }
  if (sputter_cut_remaining_s > 0.0) {
    sputter_cut_remaining_s = std::max(0.0, sputter_cut_remaining_s - dt);
    return true;
  }
  const double rate = engine_sputter_rate_hz();
  if (rate <= 0.0) return false;
  if (xorshift32_unit(rng) < rate * dt) {
    sputter_cut_remaining_s = kEngineSputterCutDurationSec;
    return true;
  }
  return false;
}

void CarDamageState::step(double dt, double speed_mps, bool offroad, double throttle, double rpm_norm,
                          const std::array<double, 4>& wheel_slip) {
  if (dt <= 0.0) return;
  const double v = std::fabs(speed_mps);

  // Dynamic body & tyre dirt/mud accumulation off-road; gradual dust shedding on tarmac.
  // Active even when DamageMode == kNone (dirt is environmental, not collision damage).
  if (offroad && v > 1.5) {
    const double rate = std::min(1.0, v / 25.0);
    tyre_dirt = float(std::min(1.0, double(tyre_dirt) + dt * 0.14 * rate));
    body_dirt = float(std::min(1.0, double(body_dirt) + dt * 0.055 * rate));
  } else if (!offroad && v > 8.0) {
    // Tyres scrub mud off faster on asphalt than the lower bodywork does.
    tyre_dirt = float(std::max(0.0, double(tyre_dirt) - dt * 0.035 * std::min(1.0, v / 30.0)));
    body_dirt = float(std::max(0.0, double(body_dirt) - dt * 0.004 * std::min(1.0, v / 40.0)));
  }

  if (mode != DamageMode::kSimulation) return;

  // Tyre wear proportional to speed and slip ratio (~30 min hard driving to full wear).
  for (size_t i = 0; i < 4; ++i) {
    const double slip = std::clamp(std::fabs(wheel_slip[i]), 0.0, 2.0);
    const double wear_rate = (0.00018 + 0.0022 * slip * slip) * std::min(1.5, v / 30.0);
    tyre_wear[i] = float(std::min(1.0, double(tyre_wear[i]) + dt * wear_rate));
    channels.tire_wear[i] = tyre_wear[i];
  }

  // Fuel consumption proportional to throttle & RPM (~25 min WOT tank).
  const double burn = (0.00004 + 0.00062 * std::clamp(throttle, 0.0, 1.0) * std::clamp(rpm_norm, 0.15, 1.0)) * dt;
  fuel_fraction = float(std::max(0.0, double(fuel_fraction) - burn));
  channels.fuel = fuel_fraction;
}

bool CarDamageState::rewind_visual_last_impact() { return voxel_grid.rewind_last_impact(); }

size_t CarDamageState::rewind_visual_to_time(double target_timestamp_s) {
  return voxel_grid.rewind_to_time(target_timestamp_s);
}

CarDamageState CarDamageState::snapshot() const { return *this; }

void CarDamageState::restore_snapshot(const CarDamageState& snap) { *this = snap; }

DamageMultipliers CarDamageState::multipliers() const {
  DamageMultipliers m;
  if (!mechanical()) return m;

  if (spec_model_active) {
    const EDamageDifficulty diff = difficulty();
    const int eng_part = falloff_boxes.is_electric_motor ? kDamageMotor : kDamageEngine;
    m.engine_torque = evaluate_damage_modifier(mod_defs[size_t(eng_part)], diff, double(channels.engine));
    if (channels.fuel <= 1e-4f) m.engine_torque = std::min(m.engine_torque, 0.15);
    m.shift_time_scale = evaluate_damage_modifier(mod_defs[kDamageGearBox], diff, double(channels.gearbox));
    m.driveline_loss_scale = evaluate_damage_modifier(mod_defs[kDamageDriveline], diff, double(channels.driveline));
    m.shift_time_add = 0.60 * double(channels.clutch);
    m.clutch_capacity = 1.0 - 0.55 * std::clamp(double(channels.clutch), 0.0, 1.0);
    m.aero_drag = evaluate_damage_modifier(mod_defs[kDamageBodyDrag], diff, double(channels.body_drag));
    m.aero_downforce_front =
        evaluate_damage_modifier(mod_defs[kDamageFrontDownforce], diff, double(channels.front_downforce));
    m.aero_downforce_rear =
        evaluate_damage_modifier(mod_defs[kDamageRearDownforce], diff, double(channels.rear_downforce));
    m.aero_downforce = 0.5 * (m.aero_downforce_front + m.aero_downforce_rear);
    for (size_t w = 0; w < 4; ++w) {
      m.brake_power_wheel[w] = evaluate_damage_modifier(mod_defs[kDamageBrakes], diff, double(channels.brakes[w]));
      m.suspension_scale[w] =
          evaluate_damage_modifier(mod_defs[kDamageSuspension], diff, double(channels.suspension[w]));
      m.tyre_grip[w] = diff == EDamageDifficulty::kSimulation ? 1.0 - 0.35 * double(channels.tire_wear[w]) : 1.0;
    }
    m.brake_power_axle[0] = 0.5 * (m.brake_power_wheel[0] + m.brake_power_wheel[1]);
    m.brake_power_axle[1] = 0.5 * (m.brake_power_wheel[2] + m.brake_power_wheel[3]);
    m.brake_power = 0.5 * (m.brake_power_axle[0] + m.brake_power_axle[1]);
    m.steer_pull_rad = double(channels.steer_pull_sign) *
                       evaluate_damage_modifier(mod_defs[kDamageSteering], diff, double(channels.steering)) * kDegToRad;
    return m;
  }

  // Legacy Q102 multiplier path for unconfigured CarDamageState callers.
  auto mod = [&](int part) {
    const DamageModDef& d = mod_defs[size_t(part)];
    return d.mod_zero + (d.mod_full - d.mod_zero) * std::clamp(double(part_damage[size_t(part)]), 0.0, 1.0);
  };
  m.engine_torque = std::min(mod(kDamageEngine), mod(kDamageMotor));
  if (fuel_fraction <= 1e-4f) m.engine_torque = std::min(m.engine_torque, 0.15);
  m.shift_time_scale = mod(kDamageGearBox);
  m.driveline_loss_scale = mod(kDamageDriveline);
  m.shift_time_add = 0.60 * double(clutch_damage);
  m.brake_power_axle[0] = m.brake_power_axle[1] = mod(kDamageBrakes);
  m.brake_power = mod(kDamageBrakes);
  m.brake_power_wheel = {m.brake_power, m.brake_power, m.brake_power, m.brake_power};
  m.clutch_capacity = 1.0 - 0.55 * std::clamp(double(clutch_damage), 0.0, 1.0);
  m.aero_drag = mod(kDamageBodyDrag);
  m.aero_downforce_front = mod(kDamageFrontDownforce);
  m.aero_downforce_rear = mod(kDamageRearDownforce);
  m.aero_downforce = 0.5 * (m.aero_downforce_front + m.aero_downforce_rear);
  for (size_t i = 0; i < 4; ++i) {
    m.tyre_grip[i] = mode == DamageMode::kSimulation ? 1.0 - 0.35 * double(tyre_wear[i]) : 1.0;
    m.suspension_scale[i] = mod(kDamageSuspension);
  }
  m.steer_pull_rad = double(steer_pull_sign) * mod(kDamageSteering) * kDegToRad;
  return m;
}

void CarDamageState::apply_to_params(CarParams& p) const {
  if (!mechanical()) return;
  const DamageMultipliers m = multipliers();
  p.torque_scale *= m.engine_torque;
  p.gear_shift_time = p.gear_shift_time * m.shift_time_scale + m.shift_time_add;
  p.clutch_torque_factor *= m.clutch_capacity;
  p.brake_friction_scale *= m.brake_power;
  p.front_brake_torque *= m.brake_power_axle[0];
  p.rear_brake_torque *= m.brake_power_axle[1];
  p.aero_drag_long *= m.aero_drag;
  p.drag_quadratic *= m.aero_drag;
  p.aero_df_front *= m.aero_downforce_front;
  p.aero_df_rear *= m.aero_downforce_rear;
  p.aero_part_df_front *= m.aero_downforce_front;
  p.aero_part_df_rear *= m.aero_downforce_rear;
  const double front_grip = 0.5 * (m.tyre_grip[0] + m.tyre_grip[1]);
  const double rear_grip = 0.5 * (m.tyre_grip[2] + m.tyre_grip[3]);
  p.width_scale[0] *= front_grip;
  p.width_scale[1] *= rear_grip;
  const double front_susp = 0.5 * (m.suspension_scale[0] + m.suspension_scale[1]);
  const double rear_susp = 0.5 * (m.suspension_scale[2] + m.suspension_scale[3]);
  p.spring_rate[0] *= front_susp;
  p.spring_rate[1] *= rear_susp;
  p.bump_rate[0] *= front_susp;
  p.bump_rate[1] *= rear_susp;
  p.rebound_rate[0] *= front_susp;
  p.rebound_rate[1] *= rear_susp;
}

}  // namespace drive
