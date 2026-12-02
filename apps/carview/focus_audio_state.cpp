#include "focus_audio_state.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <iterator>
#include <string>
#include <string_view>
#include <unordered_map>

#include "audio_host.h"
#include "drive/lamps.h"
#include "drive_helpers_runtime.h"

namespace carview {
namespace {

template <typename Arr>
void copy_fixed_name(std::string_view src, Arr& dst) {
  const size_t cap = std::size(dst);
  if (cap == 0) return;
  char* out = std::data(dst);
  const size_t n = std::min(src.size(), cap - 1);
  if (n > 0) std::memcpy(out, src.data(), n);
  std::memset(out + n, 0, cap - n);
}

struct FocusAudioHistory {
  double last_sim_time = -1.0;
  float turbo_norm_rpm = 0.0f;
  float boost_car_wind = 0.0f;
  std::array<double, 4> prev_compression{};
  std::array<float, 4> prev_susp_vel{};
  bool initialized = false;
};

FocusAudioHistory& focus_history_for(const drive::Vehicle* key) {
  thread_local std::unordered_map<const drive::Vehicle*, FocusAudioHistory> hist_map;
  if (hist_map.size() > 16u && hist_map.find(key) == hist_map.end()) {
    hist_map.clear();
  }
  return hist_map[key];
}

}  // namespace

uint8_t collision_surface_hint(const world::Collision& col, int surf_idx) {
  const auto& surfs = col.surfaces();
  if (surf_idx < 0 || size_t(surf_idx) >= surfs.size()) return 0;
  const auto& sf = surfs[size_t(surf_idx)];
  const std::string name = lower_ascii(sf.name);
  const std::string cat = lower_ascii(sf.category);
  if (cat == "guardrail" || name.find("guardrail") != std::string::npos || name.find("metal") != std::string::npos ||
      name.find("steel") != std::string::npos || name.find("rail") != std::string::npos) {
    return 3;  // Metal/Guardrail
  }
  if (name.find("wood") != std::string::npos || name.find("timber") != std::string::npos ||
      name.find("plank") != std::string::npos || name.find("fence") != std::string::npos) {
    return 4;  // Wood/Prop
  }
  if (cat == "softworld" || sf.off_roadness >= 0.25f || name.find("dirt") != std::string::npos ||
      name.find("grass") != std::string::npos || name.find("gravel") != std::string::npos ||
      name.find("sand") != std::string::npos || name.find("mud") != std::string::npos ||
      name.find("snow") != std::string::npos) {
    return 2;  // Dirt/Grass
  }
  return 0;  // Asphalt/Concrete
}

void fill_focus_audio_state(const drive::Vehicle& vehicle, const audio::EnginePlayer::Update& engine_in,
                            const world::Collision& collision, const AudioHost& host,
                            audio::VehicleAudioState& vst) {
  const auto& vp = vehicle.params();
  const drive::Vec3 vpos = vehicle.position();
  const drive::Vec3 vvel = vehicle.velocity();
  const drive::Vec3 vright = drive::rotate(vehicle.orientation(), {1, 0, 0});
  vst.speed_mph = float(std::fabs(vehicle.speed()) * 2.2369363);
  vst.top_speed_mph = float(
      std::clamp(double(drive::CockpitAnimState::estimate_dial_max_speed_mps(vp)) * 2.2369363, 90.0, 280.0));
  vst.rpm = float(vehicle.rpm());
  vst.idle_rpm = float(vp.idle_rpm);
  vst.redline_rpm = float(vp.redline_rpm);
  vst.throttle = float(vehicle.applied_throttle());
  vst.engine_load = float(std::clamp(std::max(engine_in.pos_torque, std::fabs(engine_in.neg_torque)), 0.0, 1.0));
  vst.gear = vehicle.gear();
  if (vst.gear < 0) {
    vst.gear_ratio = float(std::fabs(vp.reverse_gear * vp.final_drive));
  } else if (vst.gear >= 1 && size_t(vst.gear - 1) < vp.gears.size()) {
    vst.gear_ratio = float(std::fabs(vp.gears[size_t(vst.gear - 1)] * vp.final_drive));
  }
  vst.shifting = vehicle.shifting();
  vst.clutch_pos = float(1.0 - vehicle.clutch());
  vst.forced_induction = vp.has_turbo ? 1 : (vp.has_supercharger ? 2 : 0);
  vst.turbo_psi = float(vehicle.boost_psi());
  float raw_turbo_norm = 0.0f;
  if (vp.has_turbo && vp.boost_max_psi > 1.0) {
    const double denom = std::max(1.0, vp.boost_max_psi - vp.boost_min_psi);
    raw_turbo_norm = float(std::clamp((vehicle.boost_psi() - vp.boost_min_psi) / denom, 0.0, 1.2));
  }
  const auto& ws = vehicle.wheels();
  int grounded_wheels = 0;
  for (int wi = 0; wi < 4; ++wi) {
    if (ws[size_t(wi)].contact) ++grounded_wheels;
  }
  const float speed_wind_boost = std::clamp((vst.speed_mph - 180.0f) / 60.0f, 0.0f, 1.0f);
  const float air_wind_boost =
      (grounded_wheels == 0 && vst.speed_mph > 35.0f) ? std::clamp((vst.speed_mph - 35.0f) / 80.0f, 0.25f, 1.0f) : 0.0f;
  const float target_boost_wind = std::max(speed_wind_boost, air_wind_boost);

  auto& hist = focus_history_for(&vehicle);
  const double sim_t = vehicle.time();
  if (!hist.initialized || sim_t < hist.last_sim_time - 1e-4 || (sim_t - hist.last_sim_time) > 0.5) {
    hist.turbo_norm_rpm = raw_turbo_norm;
    hist.boost_car_wind = target_boost_wind;
    for (int wi = 0; wi < 4; ++wi) {
      hist.prev_compression[size_t(wi)] = ws[size_t(wi)].compression;
      hist.prev_susp_vel[size_t(wi)] = 0.0f;
    }
    hist.last_sim_time = sim_t;
    hist.initialized = true;
  } else if (sim_t > hist.last_sim_time + 1e-5) {
    const double dt = std::clamp(sim_t - hist.last_sim_time, 1e-4, 0.25);
    // AUD-20: turbine spool inertia (fast ~45 ms spool-up, gradual ~0.35 s spool-down on lift).
    if (vp.has_turbo) {
      const double tau = (raw_turbo_norm >= hist.turbo_norm_rpm) ? 0.045 : 0.35;
      const float alpha = float(1.0 - std::exp(-dt / tau));
      hist.turbo_norm_rpm += (raw_turbo_norm - hist.turbo_norm_rpm) * alpha;
    } else {
      hist.turbo_norm_rpm = 0.0f;
    }
    // AUD-07: smooth airborne / high-speed (>180 mph) wind boost envelope.
    const double wind_tau = (target_boost_wind >= hist.boost_car_wind) ? 0.18 : 0.30;
    const float wind_alpha = float(1.0 - std::exp(-dt / wind_tau));
    hist.boost_car_wind += (target_boost_wind - hist.boost_car_wind) * wind_alpha;
    // AUD-23: per-wheel suspension compression velocity d(compression)/dt (m/s).
    for (int wi = 0; wi < 4; ++wi) {
      const double comp = ws[size_t(wi)].compression;
      const double vel = (comp - hist.prev_compression[size_t(wi)]) / dt;
      hist.prev_susp_vel[size_t(wi)] = std::isfinite(vel) ? float(std::clamp(vel, -10.0, 10.0)) : 0.0f;
      hist.prev_compression[size_t(wi)] = comp;
    }
    hist.last_sim_time = sim_t;
  }

  vst.turbo_norm_rpm = hist.turbo_norm_rpm;
  vst.music_active = host.music_active();
  [&](auto& st) {
    if constexpr (requires { st.boost_car_wind; }) {
      st.boost_car_wind = hist.boost_car_wind;
    }
    if constexpr (requires { st.wheel_susp_vel; }) {
      for (size_t wi = 0; wi < 4; ++wi) st.wheel_susp_vel[wi] = hist.prev_susp_vel[wi];
    }
  }(vst);
  vst.bov_open = vehicle.bov_open();
  vst.supercharger_norm_rpm = vp.has_supercharger && vp.redline_rpm > 1.0
                                  ? float(std::clamp(vehicle.rpm() / vp.redline_rpm, 0.0, 1.2))
                                  : 0.0f;
  const auto& body_c = vehicle.strongest_body_contact();
  vst.scraping = body_c.force > 800.0 && vst.speed_mph > 6.0f;
  vst.scrape_intensity = vst.scraping ? float(std::clamp(body_c.force / 24000.0, 0.15, 1.0)) : 0.0f;
  const auto& surfs = collision.surfaces();
  if (vst.scraping && body_c.surface >= 0 && size_t(body_c.surface) < surfs.size()) {
    vst.scrape_surface_hint = collision_surface_hint(collision, body_c.surface);
  }
  [&](auto& st) {
    if constexpr (requires { st.collision_surface_name; }) {
      if (body_c.force > 0.0 && body_c.surface >= 0 && size_t(body_c.surface) < surfs.size()) {
        copy_fixed_name(surfs[size_t(body_c.surface)].name, st.collision_surface_name);
      } else {
        copy_fixed_name({}, st.collision_surface_name);
      }
    }
  }(vst);
  for (int wi = 0; wi < 4; ++wi) {
    auto& wa = vst.wheels[size_t(wi)];
    const auto& wstate = ws[size_t(wi)];
    // Signed against the wheel's direction of roll, as the game feeds Tires.fev:
    // a wheel spinning faster than the ground is positive whichever way it turns
    // (the original plays PeelOut for a reverse burnout too), a locking one negative.
    const double roll_dir = wstate.omega != 0.0 ? wstate.omega : vehicle.speed();
    wa.slip_ratio = float(roll_dir < 0.0 ? -wstate.slip_ratio : wstate.slip_ratio);
    wa.slip_angle = float(std::fabs(wstate.slip_angle));
    wa.slip_combined = float(std::hypot(wstate.slip_ratio, wstate.slip_angle));
    wa.wheel_rpm = float(wstate.omega * 9.5492966);
    const double sload = std::max(100.0, vehicle.static_load(wi));
    wa.load = wstate.contact ? float(std::clamp(wstate.load / sload, 0.0, 2.0)) : 0.0f;
    const int axle = wi < 2 ? 0 : 1;
    if (wstate.contact && wstate.compression > vp.bump_travel[size_t(axle)] * 0.92)
      wa.bottom_out_force = float(wstate.compression - vp.bump_travel[size_t(axle)] * 0.92);
    uint8_t sgrp = 0;
    int16_t sidx = -1;
    std::string_view surf_name;
    if (wstate.surface >= 0 && size_t(wstate.surface) < surfs.size()) {
      const auto& sf = surfs[size_t(wstate.surface)];
      surf_name = sf.name;
      if (!sf.name.empty()) {
        sgrp = host.map_tire_surface_group(sf.name);
        sidx = host.map_tire_surface_index(sf.name);
      } else if (sf.off_roadness > 0.5f) {
        sgrp = 2;
      } else if (sf.off_roadness > 0.05f) {
        sgrp = 1;
      }
    }
    wa.surface_group = sgrp;
    wa.surface_index = sidx;
    [&](auto& wout) {
      if constexpr (requires { wout.surface_name; }) {
        copy_fixed_name(surf_name, wout.surface_name);
      }
    }(wa);
  }
  vst.listener_pos = {float(vpos.x), float(vpos.y), float(vpos.z)};
  vst.listener_right = {float(vright.x), float(vright.y), float(vright.z)};
  vst.listener_vel = {float(vvel.x), float(vvel.y), float(vvel.z)};
}

}  // namespace carview
