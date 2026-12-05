#include "drive/motorsport_sim.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <sstream>

namespace drive {
namespace {

constexpr double kPi = 3.14159265358979323846;

std::string lower_ascii(std::string_view s) {
  std::string out(s);
  for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return out;
}

double thermal_grip_curve(double temp_c, double optimal_c) {
  const double delta = temp_c - optimal_c;
  if (delta < 0.0) {
    // Cold tyre loses up to 16% grip smoothly.
    const double cold = std::clamp(-delta / 70.0, 0.0, 1.0);
    return 1.0 - 0.16 * cold * cold;
  }
  // Overheated tyre loses up to 24% grip above optimal window.
  const double hot = std::clamp(delta / 75.0, 0.0, 1.0);
  return 1.0 - 0.24 * hot * hot;
}

double psi_grip_curve(double psi) {
  // Peak contact patch around 32-34 PSI hot; too soft or over-inflated reduces grip slightly.
  const double diff = std::fabs(psi - 33.0);
  return std::clamp(1.0 - 0.0025 * std::max(0.0, diff - 2.0), 0.88, 1.02);
}

double pirelli_thermal_grip_curve(double temp_c, double optimal_c, double flex_gain) {
  const double delta = temp_c - optimal_c;
  if (delta < 0.0) {
    const double cold = std::clamp(-delta / 68.0, 0.0, 1.0);
    return 1.0 - 0.17 * cold * cold;
  }
  const double hot = std::clamp(delta / 70.0, 0.0, 1.0);
  double mult = 1.0 - 0.22 * hot * hot;
  // Sharper Pirelli thermal dropoff beyond the 115 C overheating threshold.
  if (temp_c > 115.0) {
    const double over = std::clamp((temp_c - 115.0) / 45.0, 0.0, 1.0);
    const double cliff_scale = 0.24 + 0.35 * std::max(0.0, flex_gain);
    mult -= cliff_scale * over * over;
  }
  return std::clamp(mult, 0.50, 1.0);
}

double pirelli_camber_grip_bonus(double camber_deg, double sensitivity, double lat_load) {
  if (sensitivity <= 0.0) return 0.0;
  const double sens_norm = std::clamp(sensitivity / 0.14, 0.0, 1.5);
  if (camber_deg >= 0.0) {
    // Positive camber reduces cornering contact patch.
    return -std::clamp(camber_deg * 0.012 * sens_norm, 0.0, 0.05);
  }
  // Smooth contact-patch gain peaking at -2.0 deg (strong across -1.5..-2.5 deg), 0 at 0 deg.
  const double neg = -camber_deg;
  const double peak_shape = (neg / 2.0) * std::exp(1.0 - neg / 2.0);
  const double load_engagement = std::clamp(0.45 + 0.55 * lat_load, 0.45, 1.0);
  return 0.05 * sens_norm * peak_shape * load_engagement;
}

}  // namespace

HandlingPolicyConfig handling_policy_for_game(std::string_view game_id) {
  const std::string id = lower_ascii(game_id);
  HandlingPolicyConfig cfg{};
  if (id == "fm3") {
    cfg.kind = HandlingPolicyKind::kMotorsport360Hz;
    cfg.substep_hz = 360.0;
    cfg.enable_thermal_wear = true;
    cfg.enable_fuel_mass = true;
    cfg.enable_brake_fade = true;
    cfg.enable_drafting = true;
    cfg.thermal_heat_rate = 1.0;
    cfg.wear_rate_scale = 1.0;
    cfg.fuel_burn_scale = 1.0;
    cfg.optimal_tyre_temp_c = 92.0;
    cfg.grip_drop_at_full_wear = 0.30;
    return cfg;
  }
  if (id == "fm4") {
    cfg.kind = HandlingPolicyKind::kMotorsportPirelli;
    cfg.substep_hz = 360.0;
    cfg.enable_thermal_wear = true;
    cfg.enable_fuel_mass = true;
    cfg.enable_brake_fade = true;
    cfg.enable_drafting = true;
    cfg.thermal_heat_rate = 1.12;
    cfg.wear_rate_scale = 1.08;
    cfg.fuel_burn_scale = 1.0;
    cfg.optimal_tyre_temp_c = 96.0;
    cfg.grip_drop_at_full_wear = 0.32;
    cfg.simulation_steering = false;
    cfg.pirelli_camber_sensitivity = 0.14;
    cfg.pirelli_carcass_flex_gain = 0.18;
    return cfg;
  }
  if (id == "demo_arcade" || id == "arcade") {
    cfg.kind = HandlingPolicyKind::kArcadeSimcade;
    cfg.substep_hz = 240.0;
    cfg.enable_thermal_wear = false;
    cfg.enable_fuel_mass = false;
    cfg.enable_brake_fade = false;
    cfg.enable_drafting = true;
    cfg.boost_torque_mult = 1.55;
    return cfg;
  }
  // FH1 / FH2 default: bit-identical Horizon baseline.
  cfg.kind = HandlingPolicyKind::kForzaHorizon;
  cfg.substep_hz = 359.0;
  cfg.enable_thermal_wear = false;
  cfg.enable_fuel_mass = false;
  cfg.enable_brake_fade = false;
  cfg.enable_drafting = true;
  return cfg;
}

double shape_simulation_steering(double raw_steer, double speed_mps, double yaw_rate_rad_s, bool simulation_mode) {
  const double s = std::clamp(raw_steer, -1.0, 1.0);
  if (simulation_mode) {
    // FM4 Simulation Steering: direct 1:1 unassisted steering linearity with no speed attenuation
    // or artificial counter-steer damping buffer.
    return s;
  }
  // Normal Steering: subtle speed-dependent smoothing/attenuation + gentle counter-steer damping.
  const double speed = std::max(0.0, std::fabs(speed_mps));
  const double speed_t = std::clamp((speed - 12.0) / 58.0, 0.0, 1.0);
  const double speed_atten = 1.0 - 0.28 * speed_t;
  const double smoothed = s * (0.80 + 0.20 * s * s);
  double out = smoothed * speed_atten;
  const double yaw_mag = std::min(2.5, std::fabs(yaw_rate_rad_s));
  if (s * yaw_rate_rad_s < 0.0 && yaw_mag > 0.05) {
    const double counter_damp = std::clamp(1.0 - 0.14 * std::min(1.0, yaw_mag), 0.80, 1.0);
    out *= counter_damp;
  }
  return std::clamp(out, -1.0, 1.0);
}

void apply_tuning_to_car_params(const MotorsportTuning& t, CarParams& p) {
  p.final_drive = std::clamp(t.final_drive, 2.0, 6.5);
  p.gears.resize(6);
  for (size_t i = 0; i < 6; ++i) {
    p.gears[i] = std::clamp(t.gears[i], 0.45, 5.5);
  }
  p.static_camber_deg[0] = std::clamp(t.camber_front_deg, -5.0, 5.0);
  p.static_camber_deg[1] = std::clamp(t.camber_rear_deg, -5.0, 5.0);
  p.static_toe_rad[0] = std::clamp(t.toe_front_deg, -5.0, 5.0) * (kPi / 180.0);
  p.static_toe_rad[1] = std::clamp(t.toe_rear_deg, -5.0, 5.0) * (kPi / 180.0);
  p.front_caster_deg = std::clamp(t.caster_deg, 1.0, 7.0);

  p.antiroll_rate[0] = std::clamp(t.arb_front, 1.0, 65.0) * 600.0;
  p.antiroll_rate[1] = std::clamp(t.arb_rear, 1.0, 65.0) * 600.0;

  p.spring_rate[0] = std::clamp(t.spring_front_n_per_mm, 25.0, 350.0) * 1000.0;
  p.spring_rate[1] = std::clamp(t.spring_rear_n_per_mm, 25.0, 350.0) * 1000.0;
  p.ride_height_delta[0] = std::clamp(t.ride_height_front_m, -0.06, 0.06);
  p.ride_height_delta[1] = std::clamp(t.ride_height_rear_m, -0.06, 0.06);

  p.rebound_rate[0] = std::clamp(t.rebound_front, 1.0, 20.0) * 750.0;
  p.rebound_rate[1] = std::clamp(t.rebound_rear, 1.0, 20.0) * 750.0;
  p.bump_rate[0] = std::clamp(t.bump_front, 1.0, 20.0) * 650.0;
  p.bump_rate[1] = std::clamp(t.bump_rear, 1.0, 20.0) * 650.0;

  // Convert reference downforce (N at 200 km/h = 55.56 m/s) to N/(m/s)^2 aero coefficients.
  constexpr double kRefV2 = 55.5556 * 55.5556;
  p.aero_part_df_front = std::clamp(t.downforce_front_n, 0.0, 4500.0) / kRefV2;
  p.aero_part_df_rear = std::clamp(t.downforce_rear_n, 0.0, 6000.0) / kRefV2;

  // Brake balance & pressure scale.
  const double bias = std::clamp(t.brake_balance_front, 0.30, 0.75);
  const double scale = std::clamp(t.brake_pressure_scale, 0.50, 2.00);
  p.brake_bias_slider = bias;
  p.brake_torque_slider = std::clamp(scale * 0.5, 0.0, 1.0);
  const double total_torque = 6600.0 * scale;
  p.front_brake_torque = total_torque * bias;
  p.rear_brake_torque = total_torque * (1.0 - bias);

  // Differential lock & AWD split.
  p.rear_lsd.accel = std::clamp(t.diff_accel_rear, 0.0, 1.0) * 420.0;
  p.rear_lsd.decel = std::clamp(t.diff_decel_rear, 0.0, 1.0) * 280.0;
  p.rear_split = std::clamp(t.diff_center_split, 0.1, 0.9);

  // Tyre cold-PSI sidewall stiffness & subtle contact-patch grip modulation.
  p.sidewall_stretch[0] = std::clamp(1.35 - (t.tyre_psi_front - 28.0) * 0.015, 0.85, 1.65);
  p.sidewall_stretch[1] = std::clamp(1.35 - (t.tyre_psi_rear - 28.0) * 0.015, 0.85, 1.65);
}

std::string serialize_tuning(const MotorsportTuning& t) {
  char buf[1024];
  std::snprintf(buf, sizeof(buf),
                "tyre_psi_front=%.2f\ntyre_psi_rear=%.2f\nfinal_drive=%.3f\n"
                "gear1=%.3f\ngear2=%.3f\ngear3=%.3f\ngear4=%.3f\ngear5=%.3f\ngear6=%.3f\n"
                "camber_front_deg=%.2f\ncamber_rear_deg=%.2f\ntoe_front_deg=%.2f\ntoe_rear_deg=%.2f\ncaster_deg=%.2f\n"
                "arb_front=%.2f\narb_rear=%.2f\nspring_front=%.2f\nspring_rear=%.2f\n"
                "ride_height_front=%.4f\nride_height_rear=%.4f\n"
                "rebound_front=%.2f\nrebound_rear=%.2f\nbump_front=%.2f\nbump_rear=%.2f\n"
                "downforce_front=%.1f\ndownforce_rear=%.1f\n"
                "brake_balance_front=%.3f\nbrake_pressure_scale=%.3f\n"
                "diff_accel_rear=%.3f\ndiff_decel_rear=%.3f\ndiff_center_split=%.3f\n",
                t.tyre_psi_front, t.tyre_psi_rear, t.final_drive, t.gears[0], t.gears[1], t.gears[2], t.gears[3],
                t.gears[4], t.gears[5], t.camber_front_deg, t.camber_rear_deg, t.toe_front_deg, t.toe_rear_deg,
                t.caster_deg, t.arb_front, t.arb_rear, t.spring_front_n_per_mm, t.spring_rear_n_per_mm,
                t.ride_height_front_m, t.ride_height_rear_m, t.rebound_front, t.rebound_rear, t.bump_front, t.bump_rear,
                t.downforce_front_n, t.downforce_rear_n, t.brake_balance_front, t.brake_pressure_scale,
                t.diff_accel_rear, t.diff_decel_rear, t.diff_center_split);
  return std::string(buf);
}

bool parse_tuning(std::string_view text, MotorsportTuning& out) {
  out = MotorsportTuning{};
  std::istringstream iss{std::string(text)};
  std::string line;
  int parsed = 0;
  while (std::getline(iss, line)) {
    const size_t eq = line.find('=');
    if (eq == std::string::npos) continue;
    const std::string k = lower_ascii(line.substr(0, eq));
    double val = 0.0;
    try {
      val = std::stod(line.substr(eq + 1));
    } catch (...) {
      continue;
    }
    if (k == "tyre_psi_front") out.tyre_psi_front = val;
    else if (k == "tyre_psi_rear") out.tyre_psi_rear = val;
    else if (k == "final_drive") out.final_drive = val;
    else if (k == "gear1") out.gears[0] = val;
    else if (k == "gear2") out.gears[1] = val;
    else if (k == "gear3") out.gears[2] = val;
    else if (k == "gear4") out.gears[3] = val;
    else if (k == "gear5") out.gears[4] = val;
    else if (k == "gear6") out.gears[5] = val;
    else if (k == "camber_front_deg") out.camber_front_deg = val;
    else if (k == "camber_rear_deg") out.camber_rear_deg = val;
    else if (k == "toe_front_deg") out.toe_front_deg = val;
    else if (k == "toe_rear_deg") out.toe_rear_deg = val;
    else if (k == "caster_deg") out.caster_deg = val;
    else if (k == "arb_front") out.arb_front = val;
    else if (k == "arb_rear") out.arb_rear = val;
    else if (k == "spring_front") out.spring_front_n_per_mm = val;
    else if (k == "spring_rear") out.spring_rear_n_per_mm = val;
    else if (k == "ride_height_front") out.ride_height_front_m = val;
    else if (k == "ride_height_rear") out.ride_height_rear_m = val;
    else if (k == "rebound_front") out.rebound_front = val;
    else if (k == "rebound_rear") out.rebound_rear = val;
    else if (k == "bump_front") out.bump_front = val;
    else if (k == "bump_rear") out.bump_rear = val;
    else if (k == "downforce_front") out.downforce_front_n = val;
    else if (k == "downforce_rear") out.downforce_rear_n = val;
    else if (k == "brake_balance_front") out.brake_balance_front = val;
    else if (k == "brake_pressure_scale") out.brake_pressure_scale = val;
    else if (k == "diff_accel_rear") out.diff_accel_rear = val;
    else if (k == "diff_decel_rear") out.diff_decel_rear = val;
    else if (k == "diff_center_split") out.diff_center_split = val;
    else continue;
    ++parsed;
  }
  return parsed > 0;
}

double ConsumablesState::max_tyre_wear() const {
  double m = 0.0;
  for (const auto& t : tyres) m = std::max(m, t.wear);
  return m;
}

Vehicle::DamageMods ConsumablesState::to_damage_mods() const {
  Vehicle::DamageMods dm{};
  dm.engine_torque = std::clamp(1.0 - 0.45 * damage.engine, 0.35, 1.0);
  dm.engine_damage = damage.engine;
  dm.shift_time_scale = 1.0 + 1.5 * damage.transmission;
  dm.clutch_capacity = std::clamp(1.0 - 0.50 * damage.clutch, 0.35, 1.0);
  dm.aero_drag = 1.0 + 0.35 * damage.aero;
  dm.aero_downforce = std::clamp(1.0 - 0.55 * damage.aero, 0.30, 1.0);
  dm.steer_pull_rad = damage.steering * 0.08;

  // Fold per-wheel tyre grip multiplier & brake fade directly into Vehicle::DamageMods!
  double front_fade = 1.0, rear_fade = 1.0;
  for (size_t i = 0; i < kWheels; ++i) {
    dm.tyre_grip[i] = std::clamp(tyres[i].grip_multiplier, 0.50, 1.08);
    dm.suspension_scale[i] = std::clamp(1.0 - 0.40 * damage.suspension, 0.50, 1.0);
    const double over = std::max(0.0, tyres[i].brake_temp_c - 720.0);
    const double fade = std::clamp(1.0 - over / 900.0, 0.55, 1.0);
    if (i < 2) front_fade = std::min(front_fade, fade);
    else rear_fade = std::min(rear_fade, fade);
  }
  dm.brake_power_axle = {front_fade, rear_fade};
  return dm;
}

void init_consumables(ConsumablesState& state, const CarParams& params, const MotorsportTuning& tuning,
                      double fuel_capacity_liters) {
  state = ConsumablesState{};
  state.fuel_capacity_liters = std::max(10.0, fuel_capacity_liters);
  state.fuel_liters = state.fuel_capacity_liters;
  state.base_mass_kg = params.mass;
  state.current_mass_kg = params.mass + state.fuel_liters * state.fuel_density_kg_per_l;
  for (size_t i = 0; i < kWheels; ++i) {
    const double cold_psi = (i < 2) ? tuning.tyre_psi_front : tuning.tyre_psi_rear;
    state.tyres[i].temp_inner_c = 66.0;
    state.tyres[i].temp_mid_c = 65.0;
    state.tyres[i].temp_outer_c = 64.0;
    state.tyres[i].pressure_psi = cold_psi * (273.15 + 65.0) / (273.15 + 22.0);
    state.tyres[i].wear = 0.0;
    state.tyres[i].brake_temp_c = 110.0;
    state.tyres[i].brake_glow = 0.0;
    state.tyres[i].grip_multiplier = 1.0;
  }
}

void step_consumables(ConsumablesState& state, const Vehicle& vehicle, const MotorsportTuning& tuning,
                      const HandlingPolicyConfig& policy, double dt, double ambient_c) {
  if (dt <= 0.0) return;
  const double speed = std::fabs(vehicle.speed());
  state.total_distance_m += speed * dt;

  // 1. Fuel consumption (liters/s scaled by RPM & throttle demand).
  if (policy.enable_fuel_mass && state.fuel_liters > 0.0) {
    const double rpm_frac = std::clamp(vehicle.rpm() / std::max(1000.0, vehicle.params().redline_rpm), 0.1, 1.2);
    const double load_frac = 0.12 + 0.88 * std::clamp(vehicle.applied_throttle(), 0.0, 1.0);
    const double burn_lps = 0.032 * rpm_frac * load_frac * policy.fuel_burn_scale;
    const double burned = std::min(state.fuel_liters, burn_lps * dt);
    state.fuel_liters -= burned;
    state.fuel_consumed_liters += burned;
  }
  state.current_mass_kg = state.base_mass_kg + state.fuel_liters * state.fuel_density_kg_per_l;

  // 2. Per-wheel 3-zone tyre thermal, dynamic PSI expansion, progressive wear, and brake rotor thermal fade.
  const auto& wheels = vehicle.wheels();
  const double lat_g = vehicle.lateral_g();
  for (size_t i = 0; i < kWheels; ++i) {
    auto& ts = state.tyres[i];
    const auto& w = wheels[i];
    const bool is_front = (i < 2);
    const bool is_right = (i == 1 || i == 3);
    const double cold_psi = is_front ? tuning.tyre_psi_front : tuning.tyre_psi_rear;
    const double camber_deg = is_front ? tuning.camber_front_deg : tuning.camber_rear_deg;

    // Slip energy + rolling carcass flexing heats tyres; airflow cools them toward ambient.
    const double slip_mag = std::min(2.5, std::hypot(w.slip_ratio, w.slip_angle));
    const double load_norm = std::clamp(w.load / 4000.0, 0.0, 2.5);
    const double cool_rate = 0.035 + 0.0022 * speed;
    const bool is_pirelli = (policy.kind == HandlingPolicyKind::kMotorsportPirelli);

    double heat_in = 0.0;
    double w_in = 1.0;
    double w_mid = 1.0;
    double w_out = 1.0;
    double pirelli_lat_load = 0.0;

    if (is_pirelli) {
      // FM4 Pirelli 360 Hz carcass model: camber angle + lateral slip load drive inner/mid/outer thermal gradient.
      const double lat_slip = std::min(1.5, std::fabs(w.slip_angle));
      pirelli_lat_load = std::clamp(std::fabs(lat_g) + lat_slip * 1.8, 0.0, 3.0);
      const double flex_heat = 1.0 + policy.pirelli_carcass_flex_gain * lat_slip * (0.6 + 0.4 * load_norm);
      heat_in = w.contact ? (0.45 * speed * 0.04 + 14.5 * slip_mag * load_norm) * policy.thermal_heat_rate * flex_heat
                          : 0.0;
      const double pirelli_camber_scale =
          0.12 + policy.pirelli_camber_sensitivity * (0.65 + 0.55 * pirelli_lat_load);
      const double camber_bias = std::clamp(-camber_deg * pirelli_camber_scale, -0.52, 0.52);
      const double corner_outer_bias =
          std::clamp((is_right ? -lat_g : lat_g) * (0.25 + 0.20 * policy.pirelli_carcass_flex_gain), -0.38, 0.38);
      const double psi_crown_bias = std::clamp((ts.pressure_psi - 32.0) * 0.03, -0.20, 0.25);

      w_in = std::clamp(1.0 + camber_bias - corner_outer_bias * 0.85, 0.40, 1.95);
      w_mid = std::clamp(1.0 + psi_crown_bias + 0.08 * policy.pirelli_carcass_flex_gain * pirelli_lat_load, 0.65, 1.65);
      w_out = std::clamp(1.0 - camber_bias + corner_outer_bias, 0.40, 1.95);
    } else {
      heat_in =
          w.contact ? (0.45 * speed * 0.04 + 14.5 * slip_mag * load_norm) * policy.thermal_heat_rate : 0.0;
      // Camber & lateral cornering load shift heat between inner, middle, and outer tread zones.
      const double camber_bias = std::clamp(-camber_deg * 0.12, -0.35, 0.35);  // negative camber warms inner shoulder
      const double corner_outer_bias = std::clamp((is_right ? -lat_g : lat_g) * 0.25, -0.30, 0.30);
      const double psi_crown_bias = std::clamp((ts.pressure_psi - 32.0) * 0.03, -0.20, 0.25);

      w_in = std::clamp(1.0 + camber_bias - corner_outer_bias, 0.45, 1.75);
      w_mid = std::clamp(1.0 + psi_crown_bias, 0.65, 1.55);
      w_out = std::clamp(1.0 - camber_bias + corner_outer_bias, 0.45, 1.75);
    }

    ts.temp_inner_c += (heat_in * w_in - (ts.temp_inner_c - ambient_c) * cool_rate) * dt;
    ts.temp_mid_c += (heat_in * w_mid - (ts.temp_mid_c - ambient_c) * cool_rate) * dt;
    ts.temp_outer_c += (heat_in * w_out - (ts.temp_outer_c - ambient_c) * cool_rate) * dt;
    // Lateral conduction between adjacent tread zones keeps temperatures realistic.
    const double cond = std::clamp(0.45 * dt, 0.0, 0.25);
    const double ti = ts.temp_inner_c, tm = ts.temp_mid_c, to = ts.temp_outer_c;
    ts.temp_inner_c = std::clamp(ti + (tm - ti) * cond, ambient_c, 220.0);
    ts.temp_mid_c = std::clamp(tm + ((ti + to) * 0.5 - tm) * cond, ambient_c, 220.0);
    ts.temp_outer_c = std::clamp(to + (tm - to) * cond, ambient_c, 220.0);

    // Ideal-gas dynamic tyre pressure expansion from mean carcass temperature.
    const double mean_t = ts.mean_temp_c();
    ts.pressure_psi = cold_psi * (273.15 + mean_t) / (273.15 + ambient_c);

    // Progressive tyre wear from distance + high slip + overheating.
    if (policy.enable_thermal_wear && w.contact) {
      const double overheat = 1.0 + std::max(0.0, (mean_t - 115.0) * 0.03);
      const double wear_delta = (0.000018 * speed + 0.0018 * slip_mag * load_norm) * overheat * policy.wear_rate_scale * dt;
      ts.wear = std::clamp(ts.wear + wear_delta, 0.0, 1.0);
      const double wear_mult = 1.0 - policy.grip_drop_at_full_wear * ts.wear;
      if (is_pirelli) {
        const double slip_a = std::fabs(w.slip_angle);
        const double flex_peak =
            (slip_a > 0.01) ? std::exp(-std::pow((slip_a - 0.11) / 0.11, 2.0)) : 0.0;
        const double flex_bonus =
            0.015 * std::clamp(policy.pirelli_carcass_flex_gain / 0.18, 0.0, 1.5) * flex_peak;
        const double camber_mult =
            1.0 + pirelli_camber_grip_bonus(camber_deg, policy.pirelli_camber_sensitivity, pirelli_lat_load) + flex_bonus;
        ts.grip_multiplier =
            pirelli_thermal_grip_curve(mean_t, policy.optimal_tyre_temp_c, policy.pirelli_carcass_flex_gain) *
            psi_grip_curve(ts.pressure_psi) * wear_mult * camber_mult;
      } else {
        ts.grip_multiplier =
            thermal_grip_curve(mean_t, policy.optimal_tyre_temp_c) * psi_grip_curve(ts.pressure_psi) * wear_mult;
      }
    } else {
      ts.grip_multiplier = 1.0;
    }

    // Brake rotor temperature + glow (using shaped brake input + axle balance bias).
    const double brake_cmd = std::max(std::clamp(w.brake, 0.0, 1.0), std::clamp(vehicle.shaped_input().brake, 0.0, 1.0));
    const double axle_bias = is_front ? tuning.brake_balance_front : (1.0 - tuning.brake_balance_front);
    const double brake_heat = brake_cmd * speed * (12.0 * axle_bias + 3.0) * tuning.brake_pressure_scale;
    const double brake_cool = (0.045 + 0.004 * speed) * (ts.brake_temp_c - ambient_c);
    ts.brake_temp_c = std::clamp(ts.brake_temp_c + (brake_heat - brake_cool) * dt, ambient_c, 1150.0);
    ts.brake_glow = std::clamp((ts.brake_temp_c - 420.0) / 500.0, 0.0, 1.0);
  }
}

void service_pit_stop(ConsumablesState& state, const MotorsportTuning& tuning, bool replace_tyres, bool refuel,
                      bool repair_damage) {
  if (replace_tyres) {
    for (size_t i = 0; i < kWheels; ++i) {
      const double cold_psi = (i < 2) ? tuning.tyre_psi_front : tuning.tyre_psi_rear;
      state.tyres[i].wear = 0.0;
      state.tyres[i].temp_inner_c = 78.0;
      state.tyres[i].temp_mid_c = 78.0;
      state.tyres[i].temp_outer_c = 78.0;
      state.tyres[i].pressure_psi = cold_psi * (273.15 + 78.0) / (273.15 + 22.0);
      state.tyres[i].grip_multiplier = 1.0;
    }
  }
  if (refuel) {
    state.fuel_liters = state.fuel_capacity_liters;
    state.current_mass_kg = state.base_mass_kg + state.fuel_liters * state.fuel_density_kg_per_l;
  }
  if (repair_damage) {
    state.damage = MechanicalDamageState{};
  }
}

MultiCarContactStats resolve_multi_car_contacts(std::span<Vehicle*> vehicles, std::span<ConsumablesState> consumables) {
  MultiCarContactStats stats{};
  const size_t n = vehicles.size();
  constexpr double kCarRadius = 1.55;  // horizontal bounding capsule/circle radius (m)
  constexpr double kMinDist = kCarRadius * 2.0;

  for (size_t i = 0; i < n; ++i) {
    Vehicle* a = vehicles[i];
    if (!a) continue;
    for (size_t j = i + 1; j < n; ++j) {
      Vehicle* b = vehicles[j];
      if (!b) continue;
      const Vec3 pa = a->position();
      const Vec3 pb = b->position();
      if (std::fabs(pa.y - pb.y) > 2.2) continue;
      const double dx = pb.x - pa.x;
      const double dz = pb.z - pa.z;
      const double dist2 = dx * dx + dz * dz;
      if (dist2 >= kMinDist * kMinDist) continue;

      const double dist = std::sqrt(std::max(1e-6, dist2));
      const Vec3 normal{dx / dist, 0.0, dz / dist};  // A -> B
      const double overlap = kMinDist - dist;

      // Symmetric positional separation prevents tunneling in dense 16-car packs.
      const Vec3 sep = normal * (0.52 * overlap);
      a->translate(sep * -1.0);
      b->translate(sep);

      const Vec3 rel_v = b->velocity() - a->velocity();
      const double vn = dot(rel_v, normal);
      ++stats.contact_pairs;
      if (vn < 0.0) {
        const double closing = -vn;
        stats.max_closing_speed_ms = std::max(stats.max_closing_speed_ms, closing);
        const double inv_ma = 1.0 / std::max(400.0, a->params().mass);
        const double inv_mb = 1.0 / std::max(400.0, b->params().mass);
        const double restitution = 0.22;
        const double j_imp = (1.0 + restitution) * closing / (inv_ma + inv_mb);
        const Vec3 mid = (pa + pb) * 0.5;
        a->apply_impulse(mid, normal * (-j_imp), 0.35);
        b->apply_impulse(mid, normal * j_imp, 0.35);

        // Transfer mechanical damage on hard impacts (> 4 m/s closing speed).
        if (closing > 4.0) {
          const double dmg = std::clamp((closing - 4.0) * 0.015, 0.0, 0.25);
          if (i < consumables.size()) {
            consumables[i].damage.aero = std::clamp(consumables[i].damage.aero + dmg, 0.0, 1.0);
            consumables[i].damage.suspension = std::clamp(consumables[i].damage.suspension + dmg * 0.5, 0.0, 1.0);
          }
          if (j < consumables.size()) {
            consumables[j].damage.aero = std::clamp(consumables[j].damage.aero + dmg, 0.0, 1.0);
            consumables[j].damage.suspension = std::clamp(consumables[j].damage.suspension + dmg * 0.5, 0.0, 1.0);
          }
        }
      }
    }
  }
  return stats;
}

DraftState compute_field_draft(size_t self_index, std::span<const Vehicle* const> field) {
  if (self_index >= field.size() || !field[self_index]) return DraftState{};
  auto to_dc = [](const Vehicle& v) {
    DraftCar dc{};
    dc.position = v.position();
    dc.forward = rotate(v.orientation(), {0.0, 0.0, 1.0});
    dc.speed = std::fabs(v.speed());
    dc.width = v.params().size.x;
    dc.front_df_coeff = v.params().aero_part_df_front;
    dc.rear_df_coeff = v.params().aero_part_df_rear;
    return dc;
  };
  const DraftCar self_dc = to_dc(*field[self_index]);
  std::vector<DraftCar> leaders;
  leaders.reserve(field.size());
  for (size_t i = 0; i < field.size(); ++i) {
    if (i == self_index || !field[i]) continue;
    leaders.push_back(to_dc(*field[i]));
  }
  if (leaders.empty()) return DraftState{};
  return compute_follower_draft(self_dc, leaders.data(), leaders.size());
}

void PitStopController::request_pit_entry() {
  if (state == PitState::kOnTrack) {
    state = PitState::kPitEntry;
    spline_cursor = 0;
  }
}

bool PitStopController::step(Vehicle& vehicle, ConsumablesState& consumables, const MotorsportTuning& tuning,
                             std::span<const std::array<float, 3>> pit_in_spline,
                             std::span<const std::array<float, 3>> pit_out_spline, double dt, Input& out_input) {
  if (state == PitState::kOnTrack) return false;
  out_input = Input{};

  auto follow_spline = [&](std::span<const std::array<float, 3>> sp, double target_speed) -> bool {
    if (sp.empty()) return true;
    const Vec3 pos = vehicle.position();
    // Advance cursor toward nearest forward point.
    while (spline_cursor + 1 < sp.size()) {
      const double d_cur = std::hypot(double(sp[spline_cursor][0]) - pos.x, double(sp[spline_cursor][2]) - pos.z);
      const double d_nxt =
          std::hypot(double(sp[spline_cursor + 1][0]) - pos.x, double(sp[spline_cursor + 1][2]) - pos.z);
      if (d_nxt <= d_cur || d_cur < 3.5) ++spline_cursor;
      else break;
    }
    const size_t aim_idx = std::min(sp.size() - 1, spline_cursor + 3);
    const Vec3 fwd = rotate(vehicle.orientation(), {0.0, 0.0, 1.0});
    const Vec3 right = rotate(vehicle.orientation(), {1.0, 0.0, 0.0});
    const double dx = double(sp[aim_idx][0]) - pos.x;
    const double dz = double(sp[aim_idx][2]) - pos.z;
    const double lat = dx * right.x + dz * right.z;
    const double lon = std::max(0.5, dx * fwd.x + dz * fwd.z);
    out_input.steer = std::clamp(std::atan2(lat, lon) * 1.6, -1.0, 1.0);
    const double spd = std::fabs(vehicle.speed());
    if (spd < target_speed - 0.6) out_input.throttle = 0.55;
    else if (spd > target_speed + 0.6) out_input.brake = 0.65;
    else out_input.throttle = 0.15;

    const double dist_end = std::hypot(double(sp.back()[0]) - pos.x, double(sp.back()[2]) - pos.z);
    return dist_end < 4.5 || spline_cursor + 1 >= sp.size();
  };

  if (state == PitState::kPitEntry) {
    if (follow_spline(pit_in_spline, pit_speed_limit_ms)) {
      state = PitState::kPitServicing;
      service_timer_s = service_duration_s;
    }
    return true;
  }

  if (state == PitState::kPitServicing) {
    out_input.throttle = 0.0;
    out_input.brake = 1.0;
    service_timer_s -= dt;
    if (service_timer_s <= 0.0) {
      service_pit_stop(consumables, tuning, /*replace_tyres=*/true, /*refuel=*/true, /*repair_damage=*/true);
      ++stops_completed;
      state = PitState::kPitExit;
      spline_cursor = 0;
    }
    return true;
  }

  if (state == PitState::kPitExit) {
    if (follow_spline(pit_out_spline, pit_speed_limit_ms)) {
      state = PitState::kOnTrack;
      spline_cursor = 0;
    }
    return true;
  }

  return false;
}

}  // namespace drive
