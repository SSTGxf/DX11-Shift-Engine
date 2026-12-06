#include "cars/mods.h"
#include "drive/from_physics.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <limits>
#include <mutex>
#include <sstream>
#include <unordered_map>

#include "cars/database.h"
#include "cars/sources.h"
#include <sqlite3.h>
#include "drive/from_bake.h"

namespace drive {
namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr double kDeg = kPi / 180;

double ramp(double x, double x0, double x1) {
  if (x1 == x0) return x >= x1 ? 1 : 0;
  return std::clamp((x - x0) / (x1 - x0), 0.0, 1.0);
}

class DiscPhysicsCache {
 public:
  static DiscPhysicsCache& instance() {
    static DiscPhysicsCache cache;
    return cache;
  }

  void set_root(const std::filesystem::path& game_root, const std::filesystem::path& state_root) {
    std::lock_guard<std::mutex> lock(mu_);
    if (game_root_ == game_root && state_root_ == state_root) return;
    game_root_ = game_root;
    state_root_ = state_root;
    initialized_ = false;
    settings_ = {};
    install_ = {};
    parts_db_.reset();
    by_id_.clear();
    id_by_media_.clear();
  }

  bool load_damage_mods(std::array<DamageModDef, kDamagePartCount>& out, std::string* error) {
    std::lock_guard<std::mutex> lock(mu_);
    if (!ensure_init_locked(error)) return false;
    int rows = 0;
    const bool ok = parts_db_->each(
        "SELECT DamageModName, ModZeroDamage, ModFullDamage, DamageMinImpact, DamageMaxImpact, DamageMin, DamageMax, "
        "RandomImpact, ProbabilityMinImpact, ProbabilityMaxImpact, ProbabilityMin, ProbabilityMax "
        "FROM List_DamageModDef",
        {},
        [&](sqlite3_stmt* st) {
          const auto* name = reinterpret_cast<const char*>(sqlite3_column_text(st, 0));
          const int part = damage_part_by_name(name);
          if (part < 0) return;
          DamageModDef& d = out[size_t(part)];
          double* f[11] = {&d.mod_zero, &d.mod_full, &d.damage_min_impact, &d.damage_max_impact,
                           &d.damage_min, &d.damage_max, &d.random_impact, &d.probability_min_impact,
                           &d.probability_max_impact, &d.probability_min, &d.probability_max};
          for (int k = 0; k < 11; ++k) *f[k] = sqlite3_column_double(st, k + 1);
          ++rows;
        },
        error);
    return ok && rows > 0;
  }

  bool load_settings(cars::PhysicsSettings& out_settings, std::string* error) {
    std::lock_guard<std::mutex> lock(mu_);
    if (!ensure_init_locked(error)) return false;
    out_settings = settings_;
    return true;
  }

  bool load_car(int64_t car_id, const std::string& media_name, cars::CarPhysics& out_car,
                cars::PhysicsSettings& out_settings, std::string* error) {
    std::lock_guard<std::mutex> lock(mu_);
    if (!ensure_init_locked(error)) return false;
    int64_t id = car_id;
    if (id <= 0 && !media_name.empty()) {
      const std::string key = cars::lower(media_name);
      auto mit = id_by_media_.find(key);
      if (mit != id_by_media_.end()) id = mit->second;
    }
    if (id <= 0) {
      if (error) *error = "unknown car id for '" + media_name + "'";
      return false;
    }
    if (auto it = by_id_.find(id); it != by_id_.end()) {
      out_car = it->second;
      out_settings = settings_;
      return true;
    }
    cars::CarPhysics cp;
    static const cars::FittedParts kNone;
    std::string err;
    if (!parts_db_ || !parts_db_->physics(id, kNone, cp, &err)) {
      if (error) *error = err.empty() ? "car physics lookup failed" : err;
      return false;
    }
    {
      cars::CarCollisionSpheres spheres;
      if (cars::load_car_collision_spheres(install_, cp.media_name, spheres, nullptr))
        cars::put_collision_spheres(spheres, cp);
    }
    auto [ins, ok] = by_id_.emplace(id, std::move(cp));
    out_car = ins->second;
    out_settings = settings_;
    return true;
  }

 private:
  bool ensure_init_locked(std::string* error) {
    if (initialized_) return true;
    if (game_root_.empty()) {
      if (error) *error = "no game root configured for disc physics";
      return false;
    }
    std::string err;
    if (!cars::discover_install(game_root_, state_root_, "", install_, &err)) {
      if (error) *error = err;
      return false;
    }
    const auto pzip = cars::mods::resolve(install_.media / "physics.zip");
    if (!cars::load_physics_settings(pzip, settings_, &err)) {
      if (error) *error = err;
      return false;
    }
    auto db = std::make_unique<cars::PartsDb>();
    if (!db->open(install_, &err)) {
      if (error) *error = err;
      return false;
    }
    cars::Database car_db;
    if (cars::load_database(install_, car_db, nullptr)) {
      std::map<std::string, const cars::CarRow*> chosen;
      for (const auto& r : car_db.cars) {
        const std::string key = cars::lower(r.media_name);
        auto& slot = chosen[key];
        if (!slot || (r.selectable && !slot->selectable)) slot = &r;
      }
      for (const auto& [k, r] : chosen) id_by_media_[k] = r->id;
    }
    parts_db_ = std::move(db);
    initialized_ = true;
    return true;
  }

  std::mutex mu_;
  std::filesystem::path game_root_;
  std::filesystem::path state_root_;
  bool initialized_ = false;
  cars::Install install_;
  cars::PhysicsSettings settings_;
  std::unique_ptr<cars::PartsDb> parts_db_;
  std::unordered_map<int64_t, cars::CarPhysics> by_id_;
  std::unordered_map<std::string, int64_t> id_by_media_;
};

}  // namespace

void set_disc_physics_root(const std::filesystem::path& game_root, const std::filesystem::path& state_root) {
  DiscPhysicsCache::instance().set_root(game_root, state_root);
}

bool load_disc_car_physics(int64_t car_id, const std::string& media_name, cars::CarPhysics& out_car,
                           cars::PhysicsSettings& out_settings, std::string* error) {
  return DiscPhysicsCache::instance().load_car(car_id, media_name, out_car, out_settings, error);
}

bool load_disc_damage_mod_defs(std::array<DamageModDef, kDamagePartCount>& out, std::string* error) {
  return DiscPhysicsCache::instance().load_damage_mods(out, error);
}

bool load_disc_physics_settings(cars::PhysicsSettings& out_settings, std::string* error) {
  return DiscPhysicsCache::instance().load_settings(out_settings, error);
}

double sidewall_stretch(double width_mm, double aspect, const cars::PhysicsSettings& s) {
  const double h = width_mm * aspect / 100 / 1000;  // m
  const double h0 = s.get("SidewallScalePeakSA\\TireSidewall0", 0.0781);
  const double h1 = s.get("SidewallScalePeakSA\\TireSidewall1", 0.1143);
  const double f0 = s.get("SidewallScalePeakSA\\TireSidewallScalePeakSASR0", 1);
  const double f1 = s.get("SidewallScalePeakSA\\TireSidewallScalePeakSASR1", 1.5);
  return f0 + (f1 - f0) * ramp(h, h0, h1);
}

void geometry_from_physics(const cars::CarPhysics& car, CarParams& p) {
  const double wheelbase = car.get("Data_CarBody.ModelWheelbase", 2.6);
  for (int i = 0; i < kWheels; ++i) {
    const bool front = axle_of(i) == 0;
    const std::string axle = front ? "Front" : "Rear";
    const double width = car.get("Data_Car." + axle + "TireWidthMM", 225) / 1000;
    const double aspect = car.get("Data_Car." + axle + "TireAspect", 45);
    const double rim = car.get("Data_Car." + axle + "WheelDiameterIN", 17) * 0.0254;
    const double radius = rim / 2 + width * aspect / 100;
    const double track = car.get(std::string("Data_CarBody.Model") + axle + "TrackOuter", 1.75) - width;
    p.tyre_radius[size_t(i)] = radius;
    p.wheel_centres[size_t(i)] = {(i % 2 == 0 ? -0.5 : 0.5) * track, radius, (front ? 0.5 : -0.5) * wheelbase};
  }
}

void apply_physics(const cars::CarPhysics& car, const cars::PhysicsSettings& s, CarParams& p,
                   std::vector<std::string>* notes) {
  auto get = [&](const std::string& key, double fallback) {
    if (!car.has(key)) {
      if (notes) notes->push_back("no " + key + ": " + std::to_string(fallback));
      return fallback;
    }
    return car.get(key);
  };

  // Mass, centre of mass and inertia.
  const double m = get("List_UpgradeCarBodyWeight.Mass", p.mass);
  p.mass = m;
  const double z_front = (p.wheel_centres[0].z + p.wheel_centres[1].z) / 2;
  const double z_rear = (p.wheel_centres[2].z + p.wheel_centres[3].z) / 2;
  const double track = std::fabs(p.wheel_centres[1].x - p.wheel_centres[0].x);
  p.centre_of_mass.z = z_rear + get("List_UpgradeCarBodyWeight.CMBackFront", 0.5) * (z_front - z_rear);
  p.centre_of_mass.y = get("List_UpgradeCarBodyWeight.CMHeight", p.centre_of_mass.y);
  // CMLeftRight 0.5 is the centre; the side it measures from is our guess.
  p.centre_of_mass.x = (get("List_UpgradeCarBodyWeight.CMLeftRight", 0.5) - 0.5) * track;
  // SPEC-CAR-PHYSICS scenario B, load transfer: scale pitch/roll arms from CMHeight
  // (calibrated at R34 CMHeight 0.4814 m -> 0.27 m pitch / 0.28 m roll, scaling cleanly
  // for low supercars and tall SUVs/trucks without over-clipping narrow or tall builds).
  const double half_track = std::max(0.55, 0.5 * track);
  auto update_transfer_arms = [&]() {
    const double cm_scale = std::clamp(p.centre_of_mass.y / 0.4814, 0.55, 1.85);
    p.longitudinal_pitch_arm = 0.27 * cm_scale;
    p.lateral_roll_arm = std::min(0.28 * cm_scale, std::min(0.70 * half_track, 0.85 * p.centre_of_mass.y));
  };
  update_transfer_arms();
  p.inertia = {};
  p.inertia_box = {get("List_UpgradeCarBodyWeight.BlockDimX", p.inertia_box.x),
                   get("List_UpgradeCarBodyWeight.BlockDimY", p.inertia_box.y),
                   get("List_UpgradeCarBodyWeight.BlockDimZ", p.inertia_box.z)};
  p.gravity = 9.8 * s.get("CarGravityScale", 1);
  p.airborne_gravity_scale = s.get("AirbornGravityScale", 1.15);
  p.per_tyre_off_gravity_scale = s.get("PerTireOffGroundGravityScale", 1.05);

  // Suspension: rates per unit of the car's mass.
  for (int a = 0; a < 2; ++a) {
    const std::string sd = a == 0 ? "FrontSpringDamper." : "RearSpringDamper.";
    const std::string ar = a == 0 ? "FrontAntiSway." : "RearAntiSway.";
    p.spring_rate[a] = get(sd + "DefSpringRate", p.spring_rate[a] / m) * m;
    p.bump_rate[a] = get(sd + "DefDampenBumpRate", p.bump_rate[a] / m) * m;
    p.rebound_rate[a] = get(sd + "DefDampenReboundRate", p.rebound_rate[a] / m) * m;
    p.damper_clamp[a] = std::fabs(get(sd + "DampenBumpClamp", p.damper_clamp[a] / m)) * m;
    const double reb_raw = std::fabs(get(sd + "DampenReboundClamp", p.damper_clamp[a] / m)) * m;
    p.rebound_damper_clamp[a] = reb_raw > 1.0 ? reb_raw : p.damper_clamp[a];
    const double travel = get(sd + "DefRideHeight", 0.2) - get(sd + "MaxCompressHeight", 0.12);
    p.bump_travel[a] = travel > 0.02 ? travel : 0.08;
    p.max_droop[a] = get(sd + "MaxStretchDeltaFromRideHeight", 0.5);
    p.bumpstop_rate[a] = get(sd + "BumpstopStiffness", 200) * m;
    p.bumpstop_damping[a] = get(sd + "BumpstopDamping", 2) * m;
    p.antiroll_rate[a] = get(ar + "DefSwaybarStiffness", p.antiroll_rate[a] / m) * m;
    p.antiroll_damping[a] = get(ar + "SwaybarDamping", 2) * m;
    p.static_toe_rad[a] = std::clamp(car.get(sd + "StaticToe", 0.0), -5.0, 5.0) * kDeg;
    p.static_camber_deg[a] = std::clamp(car.get(sd + "StaticCamber", a == 0 ? -1.0 : -0.8), -5.0, 5.0);
  }
  p.front_caster_deg = std::clamp(car.get("FrontSpringDamper.StaticCaster", 5.0), 1.0, 7.0);

  // Suspension upgrade ride-height CG adjustment:
  // - Rally Suspension (Level == 4): lift static ride height, rest length, sill height, and CoM.
  // - Street/Sport/Race Suspension (Level 1..3): lower CoM height by DefRideHeight - StockRideHeight
  //   matching pi_calc.cpp's virtual-lap CG height.
  const int spring_level = int(std::llround(car.get("List_UpgradeSpringDamper.Level", 0.0)));
  if (spring_level == 4) {
    double lift_sum = 0.0;
    int lift_n = 0;
    for (int a = 0; a < 2; ++a) {
      const std::string sd = a == 0 ? "FrontSpringDamper." : "RearSpringDamper.";
      const std::string stock_k1 =
          a == 0 ? "Data_CarBody.ModelFrontStockRideHeight" : "Data_CarBody.ModelRearStockRideHeight";
      const std::string stock_k2 = a == 0 ? "Data_Car.FrontStockRideHeight" : "Data_Car.RearStockRideHeight";
      if (car.has(sd + "DefRideHeight") && (car.has(stock_k1) || car.has(stock_k2))) {
        const double stock_rh = car.has(stock_k1) ? car.get(stock_k1) : car.get(stock_k2);
        lift_sum += (car.get(sd + "DefRideHeight") - stock_rh);
        ++lift_n;
      }
    }
    const double rally_lift =
        (lift_n > 0 && lift_sum / double(lift_n) > 0.005) ? std::clamp(lift_sum / double(lift_n), 0.01, 0.25) : 0.05;
    p.centre_of_mass.y += rally_lift;
    p.rest_length += rally_lift;
    p.sill_height += rally_lift;
    for (int a = 0; a < 2; ++a) {
      if (lift_n == 0) p.bump_travel[a] += rally_lift;
      p.max_droop[a] = std::max(p.max_droop[a], 0.35);
    }
    update_transfer_arms();
  } else if (spring_level >= 1) {
    double delta_sum = 0.0;
    int delta_n = 0;
    for (int a = 0; a < 2; ++a) {
      const std::string sd = a == 0 ? "FrontSpringDamper." : "RearSpringDamper.";
      const std::string stock_k1 =
          a == 0 ? "Data_CarBody.ModelFrontStockRideHeight" : "Data_CarBody.ModelRearStockRideHeight";
      const std::string stock_k2 = a == 0 ? "Data_Car.FrontStockRideHeight" : "Data_Car.RearStockRideHeight";
      if (car.has(sd + "DefRideHeight") && (car.has(stock_k1) || car.has(stock_k2))) {
        const double stock_rh = car.has(stock_k1) ? car.get(stock_k1) : car.get(stock_k2);
        delta_sum += (car.get(sd + "DefRideHeight") - stock_rh);
        ++delta_n;
      }
    }
    if (delta_n > 0) {
      const double rh_delta = std::clamp(delta_sum / double(delta_n), -0.15, 0.15);
      if (rh_delta < -1e-4) {
        p.centre_of_mass.y = std::max(0.20, p.centre_of_mass.y + rh_delta);
        update_transfer_arms();
      }
    }
  }

  // Tyres.
  auto curves = [&](const char* group, const char* name, TyreCurves& out) {
    const std::string g = group;
    const double max_slip = get(g + ".MaxSlip", out.light.max_slip);
    for (int c = 0; c < 2; ++c) {
      FrictionCurve& f = c == 0 ? out.light : out.heavy;
      if (const auto* v = car.curve(name + std::to_string(c)); v && v->size() >= 2) {
        f.values = *v;
        f.max_slip = max_slip;
      } else if (notes) {
        notes->push_back(std::string("no curve ") + name + std::to_string(c) + ": synthetic");
      }
    }
    out.light_load_kgf = get(g + ".MinLoadCurve", out.light_load_kgf);
    out.heavy_load_kgf = get(g + ".MaxLoadCurve", out.heavy_load_kgf);
    out.load_clamp_kgf = get(g + ".LoadClamp", out.load_clamp_kgf);
  };
  for (int c = 0; c < 2; ++c) {
    p.long_curve_scale[size_t(c)] = get("LongMultiCurve.FrictionScale" + std::to_string(c), 1);
    p.lat_curve_scale[size_t(c)] = get("LatMultiCurve.FrictionScale" + std::to_string(c), 1);
  }
  p.lat_compound_scale = get("List_TireCompound.TorqueFreeLatFrictionScale", 1);
  curves("LongMultiCurve", "long", p.longitudinal);
  curves("LatMultiCurve", "lat", p.lateral);
  for (int a = 0; a < 2; ++a) {
    const std::string axle = a == 0 ? "Front" : "Rear";
    p.sidewall_stretch[a] =
        sidewall_stretch(get("Data_Car." + axle + "TireWidthMM", 225), get("Data_Car." + axle + "TireAspect", 45), s);
    p.long_scale[a] = get("List_UpgradeCarBodyChassisStiffness." + axle + "LongFrictionScale", 1);
    p.lat_scale[a] = get("List_UpgradeCarBodyChassisStiffness." + axle + "LatFrictionScale", 1);
  }
  p.lateral_peak_min_deg = s.get("SidewallScalePeakSA\\TireClampHeavyPeakSALow", 4);
  p.lateral_peak_max_deg = s.get("SidewallScalePeakSA\\TireClampHeavyPeakSAHigh", 18);
  p.accel_scale0 = get("List_TireCompound.TorqueFreeLongFrictionScaleAccel0", 1);
  p.accel_scale1 = get("List_TireCompound.TorqueFreeLongFrictionScaleAccel1", 1);
  p.accel_speed0 = get("List_TireCompound.TorqueFreeLongFrictionScaleAccelSpeed0", 5);
  p.accel_speed1 = get("List_TireCompound.TorqueFreeLongFrictionScaleAccelSpeed1", 15);
  p.wheel_inertia = get("List_TireCompound.MomentInertia", p.wheel_inertia);
  // The tyre-width scale, linear in the width between the compound's two
  // points and clamped (probable).
  for (int a = 0; a < 2; ++a) {
    const double w0 = get("List_TireCompound.TireFricWidth0", 0), w1 = get("List_TireCompound.TireFricWidth1", 0);
    const double s0 = get("List_TireCompound.TireFricScale0", 1), s1 = get("List_TireCompound.TireFricScale1", 1);
    const double width = get(std::string("Data_Car.") + (a == 0 ? "Front" : "Rear") + "TireWidthMM", 225);
    p.width_scale[size_t(a)] = w1 > w0 ? s0 + (s1 - s0) * std::clamp((width - w0) / (w1 - w0), 0.0, 1.0) : 1;
  }
  p.rear_fix_scale = get("Data_Car.FixListingRearFricScale", 1);
  p.fix_slip0 = get("Data_Car.FixListingNormSlip0", 0.5);
  p.fix_slip1 = get("Data_Car.FixListingNormSlip1", 1);
  p.fix_steer0 = get("Data_Car.FixListingSteerAngle0", 0.5);
  p.fix_steer1 = get("Data_Car.FixListingSteerAngle1", 1);
  // Compound/global tyre modifiers: TireMod_FrictionScale, HeatTireScale, List_TireAffectCurve.
  p.tire_mod_friction_scale = std::clamp(car.get("List_TireCompound.TireMod_FrictionScale", 1.0) *
                                             car.get("List_UpgradeTireCompound.TireMod_FrictionScale", 1.0) *
                                             car.get("Data_Car.TireMod_FrictionScale", 1.0) *
                                             s.get("TireMod_FrictionScale", 1.0),
                                         0.1, 3.0);
  p.heat_tire_scale =
      std::clamp(car.get("List_TireCompound.HeatTireScale", 1.0) * s.get("HeatTireScale", 1.0), 0.0, 5.0);
  if (const auto* ta = car.curve("tire_affect") ? car.curve("tire_affect") : car.curve("heat_affect");
      ta && ta->size() >= 2) {
    p.tire_affect_curve.values = *ta;
    p.tire_affect_curve.temp_min_c = car.get("List_TireAffectCurve.MinTemp", 20.0);
    p.tire_affect_curve.temp_max_c = car.get("List_TireAffectCurve.MaxTemp", 180.0);
  }

  // Engine (SPEC-CAR-PHYSICS, Engine torque, forced induction and
  // GameTorqueScale).
  if (const auto* t = car.curve("torque"); t && t->size() >= 3) {
    p.torque_curve.assign(t->begin(), t->end());
    p.torque_curve_slots = double(t->size() - 1);
    if (p.torque_curve.back() < 0) p.torque_curve.pop_back();  // the negative sentinel
  } else if (notes) {
    notes->push_back("no torque curve: synthetic");
  }
  p.torque_curve_max_rpm = get("List_UpgradeEngineCamshaft.TorqueCurveMaxRPM", p.torque_curve_max_rpm);
  double upg_sum = 1.0;
  for (const char* t : {"List_UpgradeEngineValves", "List_UpgradeEngineDisplacement",
                        "List_UpgradeEnginePistonsCompression", "List_UpgradeEngineFuelSystem",
                        "List_UpgradeEngineIgnition", "List_UpgradeEngineExhaust",
                        "List_UpgradeEngineIntake", "List_UpgradeEngineManifold",
                        "List_UpgradeEngineOilCooling", "List_UpgradeEngineRestrictorPlate"}) {
    const std::string k = std::string(t) + ".TorqueScale";
    if (car.has(k)) upg_sum += car.get(k, 1.0) - 1.0;
  }
  std::string turbo_table;
  for (const char* t :
       {"List_UpgradeEngineTurboSingle", "List_UpgradeEngineTurboTwin", "List_UpgradeEngineTurboQuad"}) {
    if (car.has(std::string(t) + ".MaxScale")) {
      turbo_table = t;
      break;
    }
  }
  std::string sc_table;
  for (const char* t : {"List_UpgradeEngineDSC", "List_UpgradeEngineCSC"}) {
    if (car.has(std::string(t) + ".RedlineRPMScale")) {
      sc_table = t;
      break;
    }
  }
  // database.cpp folds upg_sum into List_TorqueCurve.TorqueScale; use explicit
  // BaseTorqueScale when available, otherwise recover the base curve scale safely
  // and apply S_upg (upgrades + RobScale) so boost scales divide identically.
  const double upg_sum_safe = std::max(0.05, upg_sum);
  const double raw_torque_scale =
      car.has("List_TorqueCurve.BaseTorqueScale")
          ? car.get("List_TorqueCurve.BaseTorqueScale", p.torque_scale)
          : get("List_TorqueCurve.TorqueScale", p.torque_scale) / upg_sum_safe;
  double s_upg = upg_sum;
  if (!turbo_table.empty()) s_upg += car.get(turbo_table + ".RobScale", 1.0) - 1.0;
  if (!sc_table.empty()) s_upg += car.get(sc_table + ".RobScale", 1.0) - 1.0;
  s_upg = std::max(0.05, s_upg);
  p.torque_scale = raw_torque_scale * s_upg;
  p.engine_braking = get("List_TorqueCurve.ZeroThrottleTorqueScale", p.engine_braking);
  p.idle_rpm = get("List_UpgradeEngineCamshaft.StallRPM", p.idle_rpm);
  p.redline_rpm = get("List_UpgradeEngineCamshaft.RedlineRPM", p.redline_rpm);
  p.launch_rpm = get("List_UpgradeEngineCamshaft.StartRPM", p.launch_rpm);
  p.engine_inertia = get("Data_Engine.MomentInertia", 0.1) + get("List_UpgradeEngineFlywheel.MomentInertia", 0.1);
  p.game_torque_scale = std::clamp(get("Data_Car.GameTorqueScale", 1.0), 0.5, 1.5);

  const double ic_scale = car.get("List_UpgradeEngineIntercooler.MaxScaleScale", 1.0);
  p.has_turbo = !turbo_table.empty();
  if (p.has_turbo) {
    const double min_s = car.get(turbo_table + ".MinScale", 1.0);
    const double max_s = car.get(turbo_table + ".MaxScale", 1.0);
    p.turbo_tau = std::max(1e-3, 0.01 * car.get(turbo_table + ".MomentInertia", 19.0));
    p.turbo_power_min = 745.7 * car.get(turbo_table + ".PowerMinScale", 10.0);
    p.turbo_power_max = 745.7 * car.get(turbo_table + ".PowerMaxScale", 122.0);
    p.boost_min_psi = 3.675;
    p.boost_max_psi = 14.7 * (2.0 * (max_s - 1.0) + 1.0);
    p.boost_scale_min = 1.0 + (min_s - 1.0) / s_upg;
    p.boost_scale_max = 1.0 + ((max_s - 1.0) + (ic_scale - 1.0)) / s_upg;
    p.turbo_dropoff_rpm0 = car.get(turbo_table + ".TorqueDropOffRPM0", 0.0);
    p.turbo_dropoff_rpm1 = car.get(turbo_table + ".TorqueDropOffRPM1", 0.0);
    p.turbo_dropoff_scale0 = car.get(turbo_table + ".TorqueDropOffScale0", 1.0);
    p.turbo_dropoff_scale1 = car.get(turbo_table + ".TorqueDropOffScale1", 1.0);
  }
  p.has_supercharger = !sc_table.empty();
  if (p.has_supercharger) {
    const double zero_s = car.get(sc_table + ".ZeroRPMScale", 1.0);
    const double red_s = car.get(sc_table + ".RedlineRPMScale", 1.0);
    p.sc_zero_psi = 14.7 * (2.0 * (zero_s - 1.0) + 1.0);
    p.sc_redline_psi = 14.7 * (2.0 * (red_s - 1.0) + 1.0);
    p.sc_scale_zero = 1.0 + (zero_s - 1.0) / s_upg;
    p.sc_scale_redline = 1.0 + ((red_s - 1.0) + (ic_scale - 1.0)) / s_upg;
    p.sc_dropoff_rpm0 = car.get(sc_table + ".TorqueDropOffRPM0", 0.0);
    p.sc_dropoff_rpm1 = car.get(sc_table + ".TorqueDropOffRPM1", 0.0);
    p.sc_dropoff_scale0 = car.get(sc_table + ".TorqueDropOffScale0", 1.0);
    p.sc_dropoff_scale1 = car.get(sc_table + ".TorqueDropOffScale1", 1.0);
  }
  p.boost_lag = 0.0;

  // Drivetrain.
  const int type = int(std::lround(get("Data_Drivetrain.DrivetypeID", 2)));
  p.layout = type == 1 ? CarParams::Layout::kFront : type == 3 ? CarParams::Layout::kAll : CarParams::Layout::kRear;
  p.rear_split = get("List_UpgradeDrivetrainDifferential.RearToqueSplit", 0.5);
  auto read_lsd = [&](const std::string& prefix) {
    CarParams::LsdParams d;
    const std::string base = "List_UpgradeDrivetrainDifferential." + prefix + "LimitedSlip";
    d.accel = get(base + "TorqueAccel", 0);
    d.decel = get(base + "TorqueDecel", 0);
    d.rel_vel_clamp = get(base + "RelVelClamp", 50);
    d.accel_def_in = get(base + "AccelDefInputTorque", 50);
    return d;
  };
  p.front_lsd = read_lsd("Front");
  p.rear_lsd = read_lsd("Rear");
  p.center_lsd = read_lsd("Center");
  const std::string tr = "List_UpgradeDrivetrainTransmission.";
  const int count = int(std::lround(get(tr + "NumGears", 7)));
  std::vector<double> gears;
  for (int g = 1; g < count && g <= 8; ++g) {
    const double r = get(tr + "GearRatio" + std::to_string(g), -1);
    if (r > 0) gears.push_back(r);
  }
  if (!gears.empty()) p.gears = gears;
  p.reverse_gear = std::fabs(get(tr + "GearRatio0", -p.reverse_gear));
  p.final_drive = get(tr + "FinalDriveRatio", p.final_drive);
  p.gearbox_inertia = get(tr + "MomentInertia", p.gearbox_inertia);
  p.gear_shift_time = get(tr + "GearShiftTime", p.gear_shift_time);
  p.driveline_inertia = get("List_UpgradeDrivetrainDriveline.MomentInertia", p.driveline_inertia);
  p.clutch_max_torque = get("List_UpgradeDrivetrainClutch.ClutchMaxTorque", p.clutch_max_torque);
  // Upgraded clutches (Street/Sport/Race) scale torque capacity cleanly with
  // high-torque engine builds while leaving stock clutches at exact DB values.
  const int clutch_level = int(std::llround(car.get("List_UpgradeDrivetrainClutch.Level", 0.0)));
  if (clutch_level >= 1) {
    const double peak_boost = 1.0 + std::max(0.0, p.boost_scale_max - 1.0) +
                              std::max(0.0, p.sc_scale_redline - 1.0);
    const double peak_eng_torque = p.torque_scale * peak_boost;
    const double headroom = clutch_level >= 3 ? 1.35 : (clutch_level == 2 ? 1.20 : 1.10);
    p.clutch_max_torque = std::max(p.clutch_max_torque, peak_eng_torque * headroom);
  }
  p.clutch_in_time = get("List_UpgradeDrivetrainClutch.ClutchInTime", p.clutch_in_time);
  p.clutch_out_time = get("List_UpgradeDrivetrainClutch.ClutchOutTime", p.clutch_out_time);

  // Direct clutch capacity (SPEC-CAR-PHYSICS, Clutch and gearbox states:
  // with direct J = engine + flywheel and unscaled T_engine, no 0.72 factor).
  p.clutch_torque_factor = 1.0;
  p.full_throttle_downshift_safety = std::clamp(s.get("FullThrottleShiftDownSafetyScale", 0.85), 0.70, 0.95);
  p.downshift_brake_fraction = std::clamp(p.upshift_fraction * p.full_throttle_downshift_safety, 0.72, 0.90);
  p.reverse_select_speed = s.get("MaxForwardVelShiftReverseMPH", 15) * 0.44704;
  p.reverse_auto_enter_speed = s.get("MaxForwardSpeedMphToAutoEnterReverse",
                                     s.get("MaxForwardVelShiftReverseMPH", 15)) * 0.44704;
  p.shift_reverse_pause = s.get("ShiftReversePause", 0.0);

  // Brakes (SPEC-CAR-PHYSICS, Brakes): per-car brake constants and 10-point
  // decel table computed from BrakeTorqueSlider, BrakeBiasSlider,
  // BrakeBiasOffsetRear, BiasHandbrake, tyres, mass, geometry, and aero.
  p.use_per_car_brakes = true;
  p.brake_torque_slider = get("List_UpgradeBrakes.BrakeTorqueSlider", 0.5);
  p.brake_bias_slider = get("List_UpgradeBrakes.BrakeBiasSlider", 0.5);
  p.brake_bias_offset_rear = s.get("BrakeBiasOffsetRear", 0.03);
  p.brake_pressure_min_share = s.get("BrakePressureMaxPercentFrontOrRear", 0.25);
  p.bias_handbrake = get("List_UpgradeBrakes.BiasHandbrake", 1.5);
  for (int k = 0; k < 4; ++k) {
    p.brake_input_in[k] = s.get("BrakeInputScale\\BrakeInputScaleInput" + std::to_string(k), p.brake_input_in[k]);
    p.brake_input_out[k] = s.get("BrakeInputScale\\BrakeInputScaleOutput" + std::to_string(k), p.brake_input_out[k]);
  }
  p.abs_ai_release = get("List_UpgradeBrakes.ReleasePointABS", p.abs_ai_release);
  // The tyre's longitudinal scale on a wheel whose applied torque slows it.
  p.brake_friction_scale = get("List_TireCompound.TorqueFreeLongFrictionScaleBrake", 1) *
                           get("List_UpgradeBrakes.GameFrictionScaleBraking", 1);
  p.abs_front_no_steer = get("List_UpgradeBrakes.ReleasePointABSFrontNoSteer", p.abs_front_no_steer);
  p.abs_front_full_steer = get("List_UpgradeBrakes.ReleasePointABSFrontFullSteer", p.abs_front_full_steer);
  p.abs_rear_no_steer = get("List_UpgradeBrakes.ReleasePointABSRearNoSteer", p.abs_rear_no_steer);
  p.abs_rear_full_steer = get("List_UpgradeBrakes.ReleasePointABSRearFullSteer", p.abs_rear_full_steer);
  p.abs_duration = get("List_UpgradeBrakes.DurationABS", p.abs_duration);
  p.no_abs_brake_travel = s.get("NoABSBrakeTravel", p.no_abs_brake_travel);
  p.no_abs_disable_time = s.get("NoABSDisableTime", p.no_abs_disable_time);
  p.no_abs_front_no_steer =
      s.get("NoABSSlipDefNoSteer", s.get("NoABSSlipDefFrontNoSteer", p.no_abs_front_no_steer));
  p.no_abs_front_full_steer =
      s.get("NoABSSlipDefFullSteer", s.get("NoABSSlipDefFrontFullSteer", p.no_abs_front_full_steer));
  p.no_abs_rear_no_steer =
      s.get("NoABSSlipDefNoSteer", s.get("NoABSSlipDefRearNoSteer", p.no_abs_rear_no_steer));
  p.no_abs_rear_full_steer =
      s.get("NoABSSlipDefFullSteer", s.get("NoABSSlipDefRearFullSteer", p.no_abs_rear_full_steer));
  p.abs_off_braking_friction_scale = s.get("ABSOffBrakingFrictionScale", p.abs_off_braking_friction_scale);

  // TCS, STM, and Manual + Clutch settings (PhysicsSettings.ini).
  p.tcs_speed_mph = s.get("TractionControlSpeed", p.tcs_speed_mph);
  p.tcs_steer_scale_rwd = s.get("TCSFullSteerSlipScaleRWD", p.tcs_steer_scale_rwd);
  p.tcs_steer_scale_fwd = s.get("TCSFullSteerSlipScaleFWD", p.tcs_steer_scale_fwd);
  p.tcs_steer_scale_awd = s.get("TCSFullSteerSlipScaleAWD", p.tcs_steer_scale_awd);
  p.tcs_fric_diff = s.get("TCSFullEffectFricDiff", p.tcs_fric_diff);
  p.tcs_yaw_min_deg = s.get("YawMinAngleForTCS", p.tcs_yaw_min_deg);
  p.tcs_yaw_max_deg = s.get("YawMaxAngleForTCS", p.tcs_yaw_max_deg);
  p.tcs_speed_mph_ai = s.get("TractionControlSpeedAI", p.tcs_speed_mph_ai);
  p.tcs_fric_diff_ai = s.get("TCSFullEffectFricDiffAI", p.tcs_fric_diff_ai);
  p.tcs_steer_scale_rwd_ai = s.get("TCSFullSteerSlipScaleRWDAI", p.tcs_steer_scale_rwd_ai);
  p.tcs_steer_scale_fwd_ai = s.get("TCSFullSteerSlipScaleFWDAI", p.tcs_steer_scale_fwd_ai);
  p.tcs_steer_scale_awd_ai = s.get("TCSFullSteerSlipScaleAWDAI", p.tcs_steer_scale_awd_ai);
  // FEEL-10: the car's own TCS slip targets (SPEC-CAR-PHYSICS, Traction
  // control: S_base), gamedb Data_Car.AssistsTCSSlipDefTakeoff below the
  // speed threshold and Data_Car.AssistsTCSSlipDefMoving above it.
  p.tcs_slip_takeoff = get("Data_Car.AssistsTCSSlipDefTakeoff", p.tcs_slip_takeoff);
  p.tcs_slip_moving = get("Data_Car.AssistsTCSSlipDefMoving", p.tcs_slip_moving);
  p.stm_speed_mph = s.get("StabilityManageSpeed", p.stm_speed_mph);
  // The car's STM trigger window (SPEC-CAR-PHYSICS, Stability control:
  // [STMSlipMin, STMSlipMax] for the player), gamedb AutoSteerOverrides
  // row Data_Car.AutoSteerOverrideID.
  p.stm_slip_min = get("AutoSteerOverrides.STMSlipMin", p.stm_slip_min);
  p.stm_slip_max = get("AutoSteerOverrides.STMSlipMax", p.stm_slip_max);
  // FrictionTorqueMod (SPEC-CAR-PHYSICS, Steering assist modes): the yaw
  // torque tables by steering mode, the drivetrain rows (the original always
  // takes the AWD rows, SPEC_QUESTIONS Q68) and the off-road rows.
  {
    auto& ftm = p.friction_torque_mod;
    ftm.mass0_kg = s.get("FrictionTorqueMod\\Mass0KG", ftm.mass0_kg);
    ftm.mass1_kg = s.get("FrictionTorqueMod\\Mass1KG", ftm.mass1_kg);
    auto row = [&](const std::string& name, CarParams::FrictionTorqueModRow& r) {
      const std::string k = "FrictionTorqueMod\\" + name + "\\";
      r.cos_yaw0 = s.get(k + "CosYawAngle0", r.cos_yaw0);
      r.cos_yaw1 = s.get(k + "CosYawAngle1", r.cos_yaw1);
      r.turn_scale0 = s.get(k + "TurnScale0", r.turn_scale0);
      r.straighten_scale0 = s.get(k + "StraightenScale0", r.straighten_scale0);
      r.turn_clamp0 = s.get(k + "TurnClamp0", r.turn_clamp0);
      r.straighten_clamp0 = s.get(k + "StraightenClamp0", r.straighten_clamp0);
      r.turn_scale1 = s.get(k + "TurnScale1", r.turn_scale1);
      r.straighten_scale1 = s.get(k + "StraightenScale1", r.straighten_scale1);
      r.turn_clamp1 = s.get(k + "TurnClamp1", r.turn_clamp1);
      r.straighten_clamp1 = s.get(k + "StraightenClamp1", r.straighten_clamp1);
    };
    static const char* const kTables[3] = {"WithAssists", "NoAssists", "SimulationSteering"};
    for (int t = 0; t < 3; ++t)
      for (int r = 0; r < 2; ++r) row(kTables[t] + std::to_string(r), ftm.steering[size_t(t)][size_t(r)]);
    for (int r = 0; r < 2; ++r) {
      if (p.layout == CarParams::Layout::kFront) {
        row("FWDModifiers" + std::to_string(r), ftm.drivetrain[size_t(r)]);
      } else {
        row("AWDModifiers" + std::to_string(r), ftm.drivetrain[size_t(r)]);
      }
      row("OffRoadModifiers" + std::to_string(r), ftm.off_road[size_t(r)]);
    }
  }
  p.clutch_pedal_dead = s.get("ClutchPedalDistBeforeTorqueStarts", p.clutch_pedal_dead);
  p.clutch_torque_exp = s.get("ClutchTorqueCurveExponent", p.clutch_torque_exp);
  p.clutch_max_vel = s.get("ClutchMaxVel", p.clutch_max_vel);
  p.clutch_vel_no_clutch = s.get("ClutchVelShiftWithoutClutch", p.clutch_vel_no_clutch);
  p.clutch_stall_timeout = s.get("ClutchStallTimeout", p.clutch_stall_timeout);
  p.shift_without_clutch_damage = s.get("ShiftWithoutClutchDamageAmount", p.shift_without_clutch_damage);

  // Input shaping and steering.
  p.throttle_rate = s.get("ControllerDelays\\AccelDelaySpeed", p.throttle_rate);
  p.brake_rate = s.get("ControllerDelays\\BrakeDelaySpeed", p.brake_rate);
  p.handbrake_rate = s.get("ControllerDelays\\HandBrakeDelaySpeed", p.handbrake_rate);
  p.max_steer = get("Data_Car.SteerMaxAngle", 35) * kDeg;
  p.max_steer_filtered = get("Data_Car.SteerMaxAngleFiltered", get("Data_Car.SteerMaxAngle", 35)) * kDeg;
  p.steer_rate = get("Data_Car.SteerMaxAngVelTurning", 105) * kDeg;
  p.straighten_rate = get("Data_Car.SteerMaxAngVelStraighten", 105) * kDeg;
  p.steer_countersteer_rate =
      get("Data_Car.SteerAngVelCountersteer", s.get("SteerDefCountersteerRate", 105)) * kDeg;
  p.steer_dyn_find_peak_rate =
      get("Data_Car.SteerAngVelDynFindPeak", s.get("SteerDefDynSteerFindPeakRate", 105)) * kDeg;
  p.steer_accel_time = std::max(0.0, get("Data_Car.SteerAccelTimeToMaxRate", p.steer_accel_time));
  p.steer_max_gees = get("Data_Car.SteerSpeedSensitiveMaxGees", 1);
  p.steer_min_lock = get("Data_Car.SteerSpeedSensitiveMinMaxAngle", 5) * kDeg;
  // SlowSpeed and FastSpeed are mph: the steering model's setup multiplies
  // both by 0.44704 (FEEL-17, SPEC_QUESTIONS Q69).
  constexpr double kMph = 0.44704;
  p.steer_slow_speed = get("Data_Car.SteerSpeedSensitiveSlowSpeed", p.steer_slow_speed / kMph) * kMph;
  p.steer_fast_speed = get("Data_Car.SteerSpeedSensitiveFastSpeed", p.steer_fast_speed / kMph) * kMph;
  p.steer_fast_rate_scale = std::clamp(get("Data_Car.SteerSpeedSensitiveFastRateScale", p.steer_fast_rate_scale), 0.1, 1.0);
  // PhysicsSettings.ini's SteeringWheelFilter block is not read: the original
  // never binds those keys (FEEL-15, SPEC_QUESTIONS Q70).
  p.steer_cs_rear_slip = s.get("NormRearSlipAngleToCountersteer", 3.0);
  p.steer_friction_clamp = s.get("SteerFrictionClamp", 1.2);
  p.enable_rwd_launch_assist = s.get("EnableRWDLaunchAssist", 0.0) >= 0.5;

  // Aerodynamics (SPEC-CAR-PHYSICS, Aerodynamics): DB BodyAero* and
  // List_AeroPhysics columns are in kgf at 150 mph (67.056 m/s).
  constexpr double kAero = 9.80665 / (67.056 * 67.056);
  double part_drag_scales = 1.0;
  for (const char* t : {"List_UpgradeCarBodyFrontBumper", "List_UpgradeCarBodyHood",
                        "List_UpgradeCarBodyRearBumper", "List_UpgradeCarBodySideSkirt",
                        "List_UpgradeCarBodyTireWidthFront", "List_UpgradeCarBodyTireWidthRear",
                        "List_UpgradeRearWing", "List_UpgradeRimSizeFront", "List_UpgradeRimSizeRear",
                        "List_UpgradeSpringDamper", "List_UpgradeTireCompound", "List_UpgradeEngine",
                        "List_UpgradeEngineCSC", "List_UpgradeEngineDSC", "List_UpgradeEngineExhaust",
                        "List_UpgradeEngineFuelSystem", "List_UpgradeEngineIgnition",
                        "List_UpgradeEngineIntake", "List_UpgradeEngineIntercooler"}) {
    const std::string k = std::string(t) + ".DragScale";
    if (car.has(k)) part_drag_scales *= car.get(k, 1.0);
  }
  p.aero_drag_long =
      get("Data_Car.BodyAeroLongitudinalDrag", 0) * kAero * get("Data_Car.GameDragScale", 1) * part_drag_scales;
  p.aero_drag_lat_front = get("Data_Car.BodyAeroLateralDragFront", 0) * kAero;
  p.aero_drag_lat_rear = get("Data_Car.BodyAeroLateralDragRear", 0) * kAero;
  p.aero_drag_vert = get("Data_Car.BodyAeroVerticalDrag", 0) * kAero;
  p.aero_df_front = (get("Data_Car.BodyAeroForwardDownforceFront", 0) +
                     car.get("List_UpgradeCarBodyRearBumper.BodyAeroForwardDownforceFront", 0)) *
                    kAero;
  p.aero_df_rear = (get("Data_Car.BodyAeroForwardDownforceRear", 0) +
                    car.get("List_UpgradeCarBodyRearBumper.BodyAeroForwardDownforceRear", 0)) *
                   kAero;
  p.aero_zero_df_rad = get("Data_Car.BodyAeroAngleZeroDownforce", 45) * kDeg;
  auto read_aero_part = [&](const std::string& group, double& drag_out, double& df_out) {
    if (!car.has(group + ".Drag0")) {
      drag_out = df_out = 0;
      return;
    }
    const double u = std::clamp(car.get(group + ".DefaultTuneSlider", 0.5), 0.0, 1.0);
    const double d0 = car.get(group + ".Drag0", 0), d1 = car.get(group + ".Drag1", 0);
    const double f0 = car.get(group + ".Downforce0", 0), f1 = car.get(group + ".Downforce1", 0);
    drag_out = (d0 + (d1 - d0) * u) * kAero;
    df_out = (f0 + (f1 - f0) * u) * kAero;
  };
  read_aero_part("FrontBumperAero", p.aero_part_drag_front, p.aero_part_df_front);
  read_aero_part("RearWingAero", p.aero_part_drag_rear, p.aero_part_df_rear);
  p.aero_part_lat_drag_front = car.get("FrontBumperAero.LateralDrag", 0) * kAero;
  p.aero_part_lat_drag = car.get("RearWingAero.LateralDrag", 0) * kAero;
  p.high_speed_drag_v0 = s.get("HighSpeedDragSpeed0MetersSec", 119.3);
  p.high_speed_drag_v1 = s.get("HighSpeedDragSpeed1MetersSec", 122.9);
  p.high_speed_drag_s0 = s.get("HighSpeedDragScale0", 1.0);
  p.high_speed_drag_s1 = s.get("HighSpeedDragScale1", 1.5);
  if (p.aero_drag_long > 0) {
    p.drag_quadratic = p.aero_drag_long + p.aero_part_drag_front + p.aero_part_drag_rear;
    p.drag_constant = 0;
  }

  p.physics_hz = s.get("CarPhysicsUpdateHz", 359);
  p.sputter_start_damage = s.get("EngineDamageLevelStartSputter", p.sputter_start_damage);
  p.sputter_max_per_sec = s.get("EngineDamageMaxSputtersPerSec", p.sputter_max_per_sec);

  // Body-to-world contact (SPEC_QUESTIONS Q100, Q101).
  auto& bc = p.body_collision;
  bc.min_above_ground = s.get("CarCollSphereMinDistAboveGround", bc.min_above_ground);
  bc.ground_min_above_ground = s.get("CarGroundCollSphereMinDistAboveGround", bc.ground_min_above_ground);
  bc.friction_low_mph = s.get("Collision\\FrictionLowSpeedMph", bc.friction_low_mph);
  bc.friction_high_mph = s.get("Collision\\FrictionHighSpeedMph", bc.friction_high_mph);
  bc.world_torque_scale = {s.get("CarObjWorldCollTorqueScalePitch", bc.world_torque_scale.x),
                           s.get("CarObjWorldCollTorqueScaleYaw", bc.world_torque_scale.y),
                           s.get("CarObjWorldCollTorqueScaleRoll", bc.world_torque_scale.z)};
  bc.gimbal_on = s.get("GimbalLock\\GimbalLockOn", bc.gimbal_on ? 1 : 0) != 0;
  bc.gimbal_cos0 = s.get("GimbalLock\\GimbalCosAngle0", bc.gimbal_cos0);
  bc.gimbal_cos1 = s.get("GimbalLock\\GimbalCosAngle1", bc.gimbal_cos1);
  bc.gimbal_k = s.get("GimbalLock\\GimbalSpringK", bc.gimbal_k);
  bc.gimbal_d_compress = s.get("GimbalLock\\GimbalSpringDCompress", bc.gimbal_d_compress);
  bc.gimbal_d_rebound = s.get("GimbalLock\\GimbalSpringDRebound", bc.gimbal_d_rebound);
  bc.gimbal_elasticity = s.get("GimbalLock\\GimbalAngImpulseElasticity", bc.gimbal_elasticity);
  // MAXData's spheres and full geometric bounding box into our frame:
  // y from the box's bottom (ground at stock ride height), z aligned using the
  // authoritative Data_CarBody.BottomCenterWheelbasePosZ (car-frame z = box z +
  // (-BottomCenterWheelbasePosZ)), falling back to MAXData only when absent.
  const double z0 = car.has("Data_CarBody.BottomCenterWheelbasePosZ")
                        ? car.get("Data_CarBody.BottomCenterWheelbasePosZ", 0.0)
                        : car.get("MAXData.BottomCenterWheelbasePos.z", 0.0);
  if (car.has("MAXData.BoundingBox.MinX") && car.has("MAXData.BoundingBox.MaxX") &&
      car.has("MAXData.BoundingBox.MinY") && car.has("MAXData.BoundingBox.MaxY") &&
      car.has("MAXData.BoundingBox.MinZ") && car.has("MAXData.BoundingBox.MaxZ")) {
    const double min_x = car.get("MAXData.BoundingBox.MinX", -0.9);
    const double max_x = car.get("MAXData.BoundingBox.MaxX", 0.9);
    const double min_y = car.get("MAXData.BoundingBox.MinY", 0.0);
    const double max_y = car.get("MAXData.BoundingBox.MaxY", 1.3);
    const double min_z = car.get("MAXData.BoundingBox.MinZ", -2.15);
    const double max_z = car.get("MAXData.BoundingBox.MaxZ", 2.15);
    if (max_x - min_x > 0.8 && max_y - min_y > 0.5 && max_z - min_z > 1.5) {
      p.size = {max_x - min_x, std::max(0.5, (max_y - min_y) - p.sill_height), max_z - min_z};
      p.body_box_z = 0.5 * (min_z + max_z) - z0;
    }
  } else {
    p.body_box_z = 0.5 * (z_front + z_rear);
  }
  if (const auto* sph = car.curve("MAXData.CollSpheres"); sph && sph->size() >= 5) {
    const double y0 = car.get("MAXData.BoundingBox.MinY", 0.0);
    bc.spheres.clear();
    for (size_t i = 0; i + 5 <= sph->size(); i += 5) {
      const auto* v = sph->data() + i;
      if (!(v[3] > 0)) continue;
      bc.spheres.push_back({{v[0], v[1] - y0, v[2] - z0}, v[3], int(std::lround(v[4]))});
    }
  }
}

CarParams params_for_car_text(const cars::bake::CarInfo& car, const std::string& text, std::vector<std::string>* notes);

CarParams params_for_baked_car(const cars::bake::CarInfo& car, const std::filesystem::path& bake_dir,
                               std::vector<std::string>* notes) {
  std::string name = car.media_name;
  for (char& c : name) c = char(std::tolower(static_cast<unsigned char>(c)));
  {
    const auto rel = std::filesystem::path("cars") / (name + ".physics.txt");
    const auto path = bake_dir.empty() ? cars::mods::resolve_bake(rel) : cars::mods::resolve(bake_dir / rel);
    if (!path.empty()) {
      std::ifstream in(path, std::ios::binary);
      if (in) {
        std::stringstream ss;
        ss << in.rdbuf();
        return params_for_car_text(car, ss.str(), notes);
      }
    }
  }
  cars::CarPhysics disc_rows;
  cars::PhysicsSettings disc_settings;
  std::string disc_err;
  if (load_disc_car_physics(car.car_id, car.media_name, disc_rows, disc_settings, &disc_err)) {
    CarParams p = params_from_bake(car);
    apply_physics(disc_rows, disc_settings, p, notes);
    return p;
  }
  if (notes) {
    notes->push_back("no physics rows for " + car.media_name +
                     (disc_err.empty() ? "" : " (" + disc_err + ")") + ": the synthetic car's physics");
  }
  return params_from_bake(car);
}

bool CarTune::is_default() const {
  if (front_tire_pressure_psi >= 0 || rear_tire_pressure_psi >= 0 || final_drive >= 0) return false;
  for (double g : gears)
    if (g > 0) return false;
  if (front_camber_deg > -90 || rear_camber_deg > -90 || front_toe_deg > -90 || rear_toe_deg > -90 ||
      front_caster_deg > -90)
    return false;
  if (front_arb >= 0 || rear_arb >= 0 || front_spring >= 0 || rear_spring >= 0 || front_ride_height >= 0 ||
      rear_ride_height >= 0 || front_rebound >= 0 || rear_rebound >= 0 || front_bump >= 0 || rear_bump >= 0 ||
      front_downforce >= 0 || rear_downforce >= 0 || brake_balance >= 0 || brake_pressure >= 0 ||
      front_diff_accel >= 0 || front_diff_decel >= 0 || rear_diff_accel >= 0 || rear_diff_decel >= 0 ||
      center_diff_split >= 0)
    return false;
  return true;
}

void apply_tune(const CarTune& tune, const cars::CarPhysics& car, CarParams& p) {
  if (tune.is_default()) return;
  const double m = std::max(1.0, p.mass);
  auto lerp = [](double a, double b, double u) { return a + (b - a) * std::clamp(u, 0.0, 1.0); };

  // Gate every tuning category (except tire pressure, always unlocked) on the
  // same part-level unlock predicates as build_tune_sliders(), so downgrading
  // or selling Race parts never leaves stale tuning sliders active in physics.
  // Minimal synthetic CarPhysics fixtures that omit part-level rows stay open.
  const int trans_lvl = int(std::llround(car.get("List_UpgradeDrivetrainTransmission.Level", 0.0)));
  const int susp_lvl = int(std::llround(car.get("List_UpgradeSpringDamper.Level", 0.0)));
  const int arb_f_lvl = int(std::llround(car.get("List_UpgradeAntiSwayFront.Level", 0.0)));
  const int arb_r_lvl = int(std::llround(car.get("List_UpgradeAntiSwayRear.Level", 0.0)));
  const int brake_lvl = int(std::llround(car.get("List_UpgradeBrakes.Level", 0.0)));
  const int diff_lvl = int(std::llround(car.get("List_UpgradeDrivetrainDifferential.Level", 0.0)));

  const bool gears_unlocked = !car.has("List_UpgradeDrivetrainTransmission.Level") || trans_lvl >= 3;
  const bool has_susp_row = car.has("List_UpgradeSpringDamper.Level") &&
                            (car.has("FrontSpringDamper.DefSpringRate") ||
                             car.has("FrontSpringDamper.DefRideHeight") ||
                             car.has("List_UpgradeDrivetrainTransmission.Level") ||
                             car.has("List_UpgradeBrakes.Level"));
  const bool susp_unlocked = !has_susp_row || susp_lvl >= 3;
  const bool arb_unlocked[2] = {
      !car.has("List_UpgradeAntiSwayFront.Level") || arb_f_lvl >= 3,
      !car.has("List_UpgradeAntiSwayRear.Level") || arb_r_lvl >= 3,
  };
  const bool brake_unlocked = !car.has("List_UpgradeBrakes.Level") || brake_lvl >= 3;
  const bool diff_unlocked = !car.has("List_UpgradeDrivetrainDifferential.Level") || diff_lvl >= 3;
  const bool front_aero_unlocked =
      car.has("FrontBumperAero.Drag0") && car.has("FrontBumperAero.Downforce1") &&
      car.get("FrontBumperAero.Downforce1", 0.0) > car.get("FrontBumperAero.Downforce0", 0.0) + 1e-3;
  const bool rear_aero_unlocked =
      car.has("RearWingAero.Drag0") && car.has("RearWingAero.Downforce1") &&
      car.get("RearWingAero.Downforce1", 0.0) > car.get("RearWingAero.Downforce0", 0.0) + 1e-3;

  // 1. Tyre pressures (15..55 PSI, optimal nominal ~30 PSI — always unlocked).
  // Lower pressure softens sidewall (more longitudinal launch compliance, slightly wider slip peak),
  // excessive low/high pressure rolls off peak grip smoothly (~3-5%).
  const double pressures[2] = {tune.front_tire_pressure_psi, tune.rear_tire_pressure_psi};
  for (int a = 0; a < 2; ++a) {
    if (pressures[a] < 0) continue;
    const double psi = std::clamp(pressures[a], 15.0, 55.0);
    const double delta = (psi - 30.0) / 25.0;  // [-0.6, +1.0]
    const double grip_factor = 1.0 - 0.045 * delta * delta;
    const double lat_bias = 1.0 + 0.015 * std::clamp(delta, -0.5, 0.5);
    const double long_bias = 1.0 - 0.02 * std::clamp(delta, -0.5, 0.5);
    p.lat_scale[a] *= grip_factor * lat_bias;
    p.long_scale[a] *= grip_factor * long_bias;
    p.sidewall_stretch[a] *= std::clamp(1.0 - 0.12 * delta, 0.80, 1.25);
  }

  // 2. Gearing (requires Race Transmission).
  if (gears_unlocked) {
    if (tune.final_drive > 0.1) p.final_drive = std::clamp(tune.final_drive, 1.5, 6.5);
    for (size_t i = 0; i < p.gears.size() && i < tune.gears.size(); ++i) {
      if (tune.gears[i] > 0.1) p.gears[i] = std::clamp(tune.gears[i], 0.4, 6.0);
    }
  }

  // 3. Alignment (camber, toe, caster — requires Race/Rally Suspension). The
  // tuned angles are stored; they carry no grip multipliers of the engine's own (FEEL-01).
  if (susp_unlocked) {
    const double cambers[2] = {tune.front_camber_deg, tune.rear_camber_deg};
    const double toes[2] = {tune.front_toe_deg, tune.rear_toe_deg};
    for (int a = 0; a < 2; ++a) {
      if (cambers[a] > -90.0) {
        const double c = std::clamp(cambers[a], -5.0, 5.0);
        p.static_camber_deg[a] = c;
      }
      if (toes[a] > -90.0) {
        const double t = std::clamp(toes[a], -5.0, 5.0);
        p.static_toe_rad[a] = t * kDeg;  // drawn only (FEEL-03)
      }
    }
    if (tune.front_caster_deg > -90.0) {
      const double caster = std::clamp(tune.front_caster_deg, 1.0, 7.0);
      p.front_caster_deg = caster;
    }
  }

  // 4. Anti-roll bars, springs, ride height, damping.
  const double arbs[2] = {tune.front_arb, tune.rear_arb};
  const double springs[2] = {tune.front_spring, tune.rear_spring};
  const double heights[2] = {tune.front_ride_height, tune.rear_ride_height};
  const double rebounds[2] = {tune.front_rebound, tune.rear_rebound};
  const double bumps[2] = {tune.front_bump, tune.rear_bump};
  double rh_delta_sum = 0.0;
  int rh_count = 0;
  for (int a = 0; a < 2; ++a) {
    const std::string sd = a == 0 ? "FrontSpringDamper." : "RearSpringDamper.";
    const std::string ar = a == 0 ? "FrontAntiSway." : "RearAntiSway.";
    if (arb_unlocked[a] && arbs[a] >= 0) {
      const double lo = car.get(ar + "MinSwaybarStiffness", p.antiroll_rate[a] / m * 0.4);
      const double hi = car.get(ar + "MaxSwaybarStiffness", p.antiroll_rate[a] / m * 2.2);
      p.antiroll_rate[a] = lerp(lo, hi, arbs[a]) * m;
    }
    if (susp_unlocked) {
      if (springs[a] >= 0) {
        const double lo = car.get(sd + "MinSpringRate", p.spring_rate[a] / m * 0.5);
        const double hi = car.get(sd + "MaxSpringRate", p.spring_rate[a] / m * 2.0);
        p.spring_rate[a] = lerp(lo, hi, springs[a]) * m;
      }
      if (heights[a] >= 0) {
        const double def_rh = car.get(sd + "DefRideHeight", 0.16);
        const double lo = car.get(sd + "MinRideHeight", std::max(0.05, def_rh - 0.04));
        const double hi = car.get(sd + "MaxRideHeight", def_rh + 0.04);
        const double rh = lerp(lo, hi, heights[a]);
        const double compress = car.get(sd + "MaxCompressHeight", lo * 0.75);
        p.bump_travel[a] = std::max(0.025, rh - compress);
        const double dh = std::clamp(rh - def_rh, -0.15, 0.15);
        p.ride_height_delta[a] = dh;
        rh_delta_sum += dh;
        ++rh_count;
      }
      if (rebounds[a] >= 0) {
        const double lo = car.get(sd + "MinDampenReboundRate", p.rebound_rate[a] / m * 0.4);
        const double hi = car.get(sd + "MaxDampenReboundRate", p.rebound_rate[a] / m * 2.0);
        p.rebound_rate[a] = lerp(lo, hi, rebounds[a]) * m;
      }
      if (bumps[a] >= 0) {
        const double lo = car.get(sd + "MinDampenBumpRate", p.bump_rate[a] / m * 0.4);
        const double hi = car.get(sd + "MaxDampenBumpRate", p.bump_rate[a] / m * 2.0);
        p.bump_rate[a] = lerp(lo, hi, bumps[a]) * m;
      }
    }
  }
  if (rh_count > 0) {
    const double mean_dh = rh_delta_sum / double(rh_count);
    p.centre_of_mass.y = std::max(0.20, p.centre_of_mass.y + mean_dh);
    p.lateral_roll_arm = std::max(0.12, p.lateral_roll_arm + mean_dh * 0.5);
    p.longitudinal_pitch_arm = std::max(0.12, p.longitudinal_pitch_arm + mean_dh * 0.5);
  }

  // 5. Aerodynamics (front bumper & rear wing downforce sliders — requires adjustable aero).
  constexpr double kAero = 9.80665 / (67.056 * 67.056);
  if (front_aero_unlocked && tune.front_downforce >= 0) {
    const double u = std::clamp(tune.front_downforce, 0.0, 1.0);
    p.aero_part_drag_front = lerp(car.get("FrontBumperAero.Drag0", 0), car.get("FrontBumperAero.Drag1", 0), u) * kAero;
    p.aero_part_df_front =
        lerp(car.get("FrontBumperAero.Downforce0", 0), car.get("FrontBumperAero.Downforce1", 0), u) * kAero;
  }
  if (rear_aero_unlocked && tune.rear_downforce >= 0) {
    const double u = std::clamp(tune.rear_downforce, 0.0, 1.0);
    p.aero_part_drag_rear = lerp(car.get("RearWingAero.Drag0", 0), car.get("RearWingAero.Drag1", 0), u) * kAero;
    p.aero_part_df_rear =
        lerp(car.get("RearWingAero.Downforce0", 0), car.get("RearWingAero.Downforce1", 0), u) * kAero;
  }
  if (p.aero_drag_long > 0) {
    p.drag_quadratic = p.aero_drag_long + p.aero_part_drag_front + p.aero_part_drag_rear;
  }

  // 6. Brakes (balance 0..1 front share, pressure 0..2 — requires Race Brakes).
  if (brake_unlocked) {
    if (tune.brake_balance >= 0) p.brake_bias_slider = std::clamp(tune.brake_balance, 0.0, 1.0);
    if (tune.brake_pressure >= 0) {
      // 1.0 = default (slider 0.5), 2.0 = max (slider 1.0), 0.0 = min (slider 0.0).
      p.brake_torque_slider = std::clamp(tune.brake_pressure * 0.5, 0.0, 1.0);
    }
  }

  // 7. Differential (accel/decel lock 0..1 scaling LSD lock torque, center split 0..1 rear — requires Race Diff).
  if (diff_unlocked) {
    if (tune.front_diff_accel >= 0) {
      const double base_t = std::max(400.0, car.get("List_UpgradeDrivetrainDifferential.FrontLimitedSlipTorqueAccel", 600.0));
      p.front_lsd.accel = base_t * std::clamp(tune.front_diff_accel, 0.0, 1.0) * 1.5;
    }
    if (tune.front_diff_decel >= 0) {
      const double base_t = std::max(300.0, car.get("List_UpgradeDrivetrainDifferential.FrontLimitedSlipTorqueDecel", 400.0));
      p.front_lsd.decel = base_t * std::clamp(tune.front_diff_decel, 0.0, 1.0) * 1.5;
    }
    if (tune.rear_diff_accel >= 0) {
      const double base_t = std::max(600.0, car.get("List_UpgradeDrivetrainDifferential.RearLimitedSlipTorqueAccel", 1000.0));
      p.rear_lsd.accel = base_t * std::clamp(tune.rear_diff_accel, 0.0, 1.0) * 1.5;
    }
    if (tune.rear_diff_decel >= 0) {
      const double base_t = std::max(400.0, car.get("List_UpgradeDrivetrainDifferential.RearLimitedSlipTorqueDecel", 600.0));
      p.rear_lsd.decel = base_t * std::clamp(tune.rear_diff_decel, 0.0, 1.0) * 1.5;
    }
    if (tune.center_diff_split >= 0 && p.layout == CarParams::Layout::kAll) {
      p.rear_split = std::clamp(tune.center_diff_split, 0.0, 1.0);
    }
  }
}

CarParams params_for_fitted_car(const cars::bake::CarInfo& car, const std::filesystem::path& bake_dir,
                                const cars::CarPhysics& rows, std::vector<std::string>* notes,
                                const CarTune* tune) {
  std::string name = car.media_name;
  for (char& c : name) c = char(std::tolower(static_cast<unsigned char>(c)));
  CarParams p = params_from_bake(car);
  cars::PhysicsSettings settings;
  bool have_settings = false;
  {
    const auto rel = std::filesystem::path("cars") / (name + ".physics.txt");
    const auto path = bake_dir.empty() ? cars::mods::resolve_bake(rel) : cars::mods::resolve(bake_dir / rel);
    if (!path.empty()) {
      std::ifstream in(path, std::ios::binary);
      if (in) {
        std::stringstream ss;
        ss << in.rdbuf();
        cars::CarPhysics stock;
        std::string error;
        have_settings = cars::physics_from_text(ss.str(), stock, settings, &error);
      }
    }
  }
  if (!have_settings) {
    have_settings = load_disc_physics_settings(settings, nullptr);
  }
  if (!have_settings) {
    if (notes) notes->push_back("no physics settings for " + car.media_name + ": the synthetic car's physics");
    return p;
  }
  cars::CarPhysics effective_rows = rows;
  const bool need_steer = !effective_rows.has("AutoSteerOverrides.STMSlipMin") &&
                          effective_rows.has("Data_Car.AutoSteerOverrideID");
  const bool need_spheres = effective_rows.curve("MAXData.CollSpheres") == nullptr;
  if (need_steer || need_spheres) {
    cars::CarPhysics disc;
    cars::PhysicsSettings unused;
    if (load_disc_car_physics(car.car_id, car.media_name, disc, unused, nullptr)) {
      for (const auto& [k, v] : disc.values)
        if ((need_steer && k.rfind("AutoSteerOverrides.", 0) == 0) ||
            (need_spheres && k.rfind("MAXData.", 0) == 0))
          effective_rows.values[k] = v;
      if (need_spheres)
        if (const auto* sph = disc.curve("MAXData.CollSpheres")) effective_rows.curves["MAXData.CollSpheres"] = *sph;
    }
  }
  apply_physics(effective_rows, settings, p, notes);
  if (tune) apply_tune(*tune, effective_rows, p);
  return p;
}

CarParams params_for_car_text(const cars::bake::CarInfo& car, const std::string& text, std::vector<std::string>* notes) {
  CarParams p = params_from_bake(car);
  cars::CarPhysics rows;
  cars::PhysicsSettings settings;
  std::string error;
  if (!cars::physics_from_text(text, rows, settings, &error)) {
    if (notes) notes->push_back(error + ": the synthetic car's physics");
    return p;
  }
  // Bakes written before the AutoSteerOverrides row was joined lack the
  // car's STM window: take that row from the disc's database.
  // Bakes carry no MAXData: the collision spheres come from the disc too.
  const bool need_steer = !rows.has("AutoSteerOverrides.STMSlipMin") && rows.has("Data_Car.AutoSteerOverrideID");
  const bool need_spheres = rows.curve("MAXData.CollSpheres") == nullptr;
  if (need_steer || need_spheres) {
    cars::CarPhysics disc;
    cars::PhysicsSettings unused;
    if (load_disc_car_physics(car.car_id, car.media_name, disc, unused, nullptr)) {
      for (const auto& [k, v] : disc.values)
        if ((need_steer && k.rfind("AutoSteerOverrides.", 0) == 0) || (need_spheres && k.rfind("MAXData.", 0) == 0))
          rows.values[k] = v;
      if (need_spheres)
        if (const auto* sph = disc.curve("MAXData.CollSpheres")) rows.curves["MAXData.CollSpheres"] = *sph;
    }
  }
  apply_physics(rows, settings, p, notes);
  return p;
}

namespace {

bool finite_pos(double v, double lo = 1e-6) {
  return std::isfinite(v) && v >= lo;
}

std::string lower_ascii_str(std::string_view sv) {
  std::string out(sv);
  for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return out;
}

std::string decode_xml_bytes(std::span<const uint8_t> bytes) {
  if (bytes.empty()) return {};
  // UTF-8 BOM
  if (bytes.size() >= 3 && bytes[0] == 0xEF && bytes[1] == 0xBB && bytes[2] == 0xBF) {
    return std::string(reinterpret_cast<const char*>(bytes.data() + 3), bytes.size() - 3);
  }
  // UTF-16LE BOM
  if (bytes.size() >= 2 && bytes[0] == 0xFF && bytes[1] == 0xFE) {
    std::string out;
    out.reserve((bytes.size() - 2) / 2);
    for (size_t i = 2; i + 1 < bytes.size(); i += 2) {
      const uint16_t ch = static_cast<uint16_t>(bytes[i]) | (static_cast<uint16_t>(bytes[i + 1]) << 8);
      out.push_back(ch < 128 ? static_cast<char>(ch) : ' ');
    }
    return out;
  }
  // UTF-16BE BOM
  if (bytes.size() >= 2 && bytes[0] == 0xFE && bytes[1] == 0xFF) {
    std::string out;
    out.reserve((bytes.size() - 2) / 2);
    for (size_t i = 2; i + 1 < bytes.size(); i += 2) {
      const uint16_t ch = (static_cast<uint16_t>(bytes[i]) << 8) | static_cast<uint16_t>(bytes[i + 1]);
      out.push_back(ch < 128 ? static_cast<char>(ch) : ' ');
    }
    return out;
  }
  return std::string(reinterpret_cast<const char*>(bytes.data()), bytes.size());
}

// Case-insensitive attribute extractor on a single XML open tag substring ("<Tag ...>").
bool extract_xml_attr_ci(std::string_view elem, std::string_view elem_lower, std::string_view attr_lower, double& out) {
  for (size_t pos = elem_lower.find(attr_lower); pos != std::string_view::npos;
       pos = elem_lower.find(attr_lower, pos + 1)) {
    if (pos == 0 || !std::isspace(static_cast<unsigned char>(elem_lower[pos - 1]))) continue;
    size_t q = pos + attr_lower.size();
    while (q < elem.size() && std::isspace(static_cast<unsigned char>(elem[q]))) ++q;
    if (q >= elem.size() || elem[q] != '=') continue;
    ++q;
    while (q < elem.size() && std::isspace(static_cast<unsigned char>(elem[q]))) ++q;
    if (q >= elem.size() || (elem[q] != '"' && elem[q] != '\'')) continue;
    const char quote = elem[q];
    ++q;
    const size_t val_end = elem.find(quote, q);
    if (val_end == std::string_view::npos) return false;
    const std::string num_str(elem.substr(q, val_end - q));
    char* end_ptr = nullptr;
    const double v = std::strtod(num_str.c_str(), &end_ptr);
    if (end_ptr == num_str.c_str() || !std::isfinite(v)) return false;
    out = v;
    return true;
  }
  return false;
}

// Finds the first open tag `<tag_lower ...>` (case-insensitive) and returns the tag substring.
bool find_xml_open_tag_ci(std::string_view xml, std::string_view xml_lower, std::string_view tag_lower,
                          size_t start_pos, size_t& tag_start, size_t& tag_end) {
  const std::string needle = "<" + std::string(tag_lower);
  for (size_t pos = xml_lower.find(needle, start_pos); pos != std::string_view::npos;
       pos = xml_lower.find(needle, pos + 1)) {
    const size_t after = pos + needle.size();
    if (after >= xml_lower.size()) break;
    const char c = xml_lower[after];
    if (c != '>' && c != '/' && !std::isspace(static_cast<unsigned char>(c))) continue;
    const size_t close = xml.find('>', after);
    if (close == std::string_view::npos) return false;
    tag_start = pos;
    tag_end = close + 1;
    return true;
  }
  return false;
}

}  // namespace

CarParams build_car_params_from_rows(const PhysicsRowInput& rows, std::string* note) {
  cars::CarPhysics cp;
  cp.car_id = rows.car_id;
  cp.media_name = rows.car_media_name;
  const cars::PhysicsSettings settings{};  // retail-calibrated defaults used by apply_physics()

  // 1. Wheelbase, tracks & tyre dimensions (Data_CarBody / Data_Car).
  const double wheelbase = finite_pos(rows.wheelbase_m, 1.4) ? std::clamp(rows.wheelbase_m, 1.5, 4.5) : 2.65;
  const double front_w_mm =
      finite_pos(rows.front_tyre_width_mm, 80.0) ? std::clamp(rows.front_tyre_width_mm, 125.0, 425.0) : 225.0;
  const double front_aspect =
      finite_pos(rows.front_tyre_aspect, 15.0) ? std::clamp(rows.front_tyre_aspect, 20.0, 85.0) : 45.0;
  const double front_rim_in =
      finite_pos(rows.front_rim_diameter_in, 10.0) ? std::clamp(rows.front_rim_diameter_in, 12.0, 26.0) : 17.0;
  const double rear_w_mm =
      finite_pos(rows.rear_tyre_width_mm, 80.0) ? std::clamp(rows.rear_tyre_width_mm, 125.0, 455.0) : front_w_mm;
  const double rear_aspect =
      finite_pos(rows.rear_tyre_aspect, 15.0) ? std::clamp(rows.rear_tyre_aspect, 20.0, 85.0) : front_aspect;
  const double rear_rim_in =
      finite_pos(rows.rear_rim_diameter_in, 10.0) ? std::clamp(rows.rear_rim_diameter_in, 12.0, 26.0) : front_rim_in;
  const double front_track = finite_pos(rows.front_track_m, 0.9) ? std::clamp(rows.front_track_m, 1.0, 2.3) : 1.56;
  const double rear_track = finite_pos(rows.rear_track_m, 0.9) ? std::clamp(rows.rear_track_m, 1.0, 2.3) : front_track;

  cp.values["Data_CarBody.ModelWheelbase"] = wheelbase;
  cp.values["Data_CarBody.ModelFrontTrackOuter"] = front_track + front_w_mm / 1000.0;
  cp.values["Data_CarBody.ModelRearTrackOuter"] = rear_track + rear_w_mm / 1000.0;
  cp.values["Data_Car.FrontTireWidthMM"] = front_w_mm;
  cp.values["Data_Car.FrontTireAspect"] = front_aspect;
  cp.values["Data_Car.FrontWheelDiameterIN"] = front_rim_in;
  cp.values["Data_Car.RearTireWidthMM"] = rear_w_mm;
  cp.values["Data_Car.RearTireAspect"] = rear_aspect;
  cp.values["Data_Car.RearWheelDiameterIN"] = rear_rim_in;

  // 2. Mass, CoG, body bounding box & inertia box.
  const double mass = finite_pos(rows.mass_kg, 350.0) ? std::clamp(rows.mass_kg, 400.0, 6000.0) : 1400.0;
  const double wf =
      (std::isfinite(rows.weight_dist_front) && rows.weight_dist_front > 0.20 && rows.weight_dist_front < 0.80)
          ? std::clamp(rows.weight_dist_front, 0.25, 0.75)
          : 0.52;
  const double cog_h = finite_pos(rows.cog_height_m, 0.18) ? std::clamp(rows.cog_height_m, 0.22, 1.15) : 0.48;
  const double cog_lr = (std::isfinite(rows.cog_left_right) && rows.cog_left_right > 0.30 && rows.cog_left_right < 0.70)
                            ? rows.cog_left_right
                            : 0.50;

  double size_x = std::max(front_track + front_w_mm / 1000.0, rear_track + rear_w_mm / 1000.0) + 0.08;
  double size_y = std::clamp(cog_h * 2.55, 1.05, 1.95);
  double size_z = std::clamp(wheelbase * 1.66, 3.20, 5.80);
  if (rows.body_half_extents[0] > 0.35f && rows.body_half_extents[1] > 0.25f && rows.body_half_extents[2] > 0.80f &&
      std::isfinite(rows.body_half_extents[0]) && std::isfinite(rows.body_half_extents[1]) &&
      std::isfinite(rows.body_half_extents[2])) {
    size_x = 2.0 * double(rows.body_half_extents[0]);
    size_y = 2.0 * double(rows.body_half_extents[1]);
    size_z = 2.0 * double(rows.body_half_extents[2]);
  }
  cp.values["List_UpgradeCarBodyWeight.Mass"] = mass;
  cp.values["List_UpgradeCarBodyWeight.CMBackFront"] = wf;
  cp.values["List_UpgradeCarBodyWeight.CMHeight"] = cog_h;
  cp.values["List_UpgradeCarBodyWeight.CMLeftRight"] = cog_lr;
  cp.values["List_UpgradeCarBodyWeight.BlockDimX"] = size_x * 0.90;
  cp.values["List_UpgradeCarBodyWeight.BlockDimY"] = size_y * 0.85;
  cp.values["List_UpgradeCarBodyWeight.BlockDimZ"] = size_z * 0.88;
  cp.values["MAXData.BoundingBox.MinX"] = -0.5 * size_x;
  cp.values["MAXData.BoundingBox.MaxX"] = 0.5 * size_x;
  cp.values["MAXData.BoundingBox.MinY"] = 0.0;
  cp.values["MAXData.BoundingBox.MaxY"] = size_y;
  cp.values["MAXData.BoundingBox.MinZ"] = -0.5 * size_z;
  cp.values["MAXData.BoundingBox.MaxZ"] = 0.5 * size_z;
  cp.values["MAXData.BottomCenterWheelbasePos.z"] = 0.0;

  // 3. Engine: RPM band, peak torque/power reconciliation, aspiration, inertia & torque curve.
  const double idle_rpm =
      (std::isfinite(rows.idle_rpm) && rows.idle_rpm >= 450.0 && rows.idle_rpm <= 2500.0) ? rows.idle_rpm : 850.0;
  const double redline_rpm =
      (std::isfinite(rows.redline_rpm) && rows.redline_rpm >= 3800.0 && rows.redline_rpm <= 15000.0)
          ? std::max(idle_rpm + 2000.0, rows.redline_rpm)
          : 7000.0;
  const double rev_limit = (std::isfinite(rows.rev_limit_rpm) && rows.rev_limit_rpm > redline_rpm + 50.0)
                               ? rows.rev_limit_rpm
                               : (redline_rpm + 350.0);
  const double curve_max_rpm =
      (std::isfinite(rows.torque_curve_max_rpm) && rows.torque_curve_max_rpm > redline_rpm + 50.0)
          ? rows.torque_curve_max_rpm
          : (redline_rpm + 2.0 * std::clamp(rev_limit - redline_rpm, 150.0, 1800.0));
  const double launch_rpm = std::clamp(idle_rpm + 0.45 * (redline_rpm - idle_rpm), 2200.0, 5800.0);

  constexpr double kTwoPiOver60 = 2.0 * kPi / 60.0;
  double peak_nm = finite_pos(rows.peak_torque_nm, 40.0) ? rows.peak_torque_nm : 0.0;
  double peak_kw = finite_pos(rows.peak_power_kw, 20.0) ? rows.peak_power_kw : 0.0;
  if (peak_nm <= 0.0 && peak_kw > 0.0) {
    const double est_omega = std::max(200.0, redline_rpm * 0.80 * kTwoPiOver60);
    peak_nm = (peak_kw * 1000.0) / est_omega;
  }
  if (peak_kw <= 0.0 && peak_nm > 0.0) {
    const double est_omega = std::max(200.0, redline_rpm * 0.82 * kTwoPiOver60);
    peak_kw = (peak_nm * 0.86 * est_omega) / 1000.0;
  }
  if (peak_nm <= 0.0) {
    peak_nm = 280.0;
    peak_kw = (peak_nm * 0.86 * redline_rpm * 0.82 * kTwoPiOver60) / 1000.0;
  }
  peak_nm = std::clamp(peak_nm, 65.0, 2600.0);
  peak_kw = std::clamp(peak_kw, 25.0, 2000.0);

  double base_torque_scale = peak_nm;
  if (rows.aspiration == PhysicsRowInput::Aspiration::kTurbo) {
    const double max_s = (std::isfinite(rows.boost_max_scale) && rows.boost_max_scale > 1.02)
                             ? std::clamp(rows.boost_max_scale, 1.05, 2.50)
                             : 1.35;
    cp.values["List_UpgradeEngineTurboSingle.MinScale"] = 1.0;
    cp.values["List_UpgradeEngineTurboSingle.MaxScale"] = max_s;
    cp.values["List_UpgradeEngineTurboSingle.RobScale"] = 1.0;
    cp.values["List_UpgradeEngineTurboSingle.MomentInertia"] = 16.0;
    cp.values["List_UpgradeEngineTurboSingle.PowerMinScale"] = 10.0;
    cp.values["List_UpgradeEngineTurboSingle.PowerMaxScale"] = std::clamp(peak_kw * 0.45, 55.0, 220.0);
    cp.values["List_UpgradeEngineTurboSingle.TorqueDropOffRPM0"] = 0.0;
    cp.values["List_UpgradeEngineTurboSingle.TorqueDropOffRPM1"] = 0.0;
    cp.values["List_UpgradeEngineTurboSingle.TorqueDropOffScale0"] = 1.0;
    cp.values["List_UpgradeEngineTurboSingle.TorqueDropOffScale1"] = 1.0;
    base_torque_scale = peak_nm / max_s;
  } else if (rows.aspiration == PhysicsRowInput::Aspiration::kSupercharged) {
    const double red_s = (std::isfinite(rows.boost_max_scale) && rows.boost_max_scale > 1.02)
                             ? std::clamp(rows.boost_max_scale, 1.05, 2.20)
                             : 1.28;
    const double zero_s = 1.0 + 0.45 * (red_s - 1.0);
    cp.values["List_UpgradeEngineDSC.ZeroRPMScale"] = zero_s;
    cp.values["List_UpgradeEngineDSC.RedlineRPMScale"] = red_s;
    cp.values["List_UpgradeEngineDSC.RobScale"] = 1.0;
    cp.values["List_UpgradeEngineDSC.TorqueDropOffRPM0"] = 0.0;
    cp.values["List_UpgradeEngineDSC.TorqueDropOffRPM1"] = 0.0;
    cp.values["List_UpgradeEngineDSC.TorqueDropOffScale0"] = 1.0;
    cp.values["List_UpgradeEngineDSC.TorqueDropOffScale1"] = 1.0;
    base_torque_scale = peak_nm / red_s;
  }

  cp.values["List_TorqueCurve.BaseTorqueScale"] = base_torque_scale;
  cp.values["List_TorqueCurve.TorqueScale"] = base_torque_scale;
  cp.values["List_TorqueCurve.ZeroThrottleTorqueScale"] = finite_pos(rows.engine_braking, 5.0)
                                                              ? std::clamp(rows.engine_braking, 10.0, 220.0)
                                                              : std::clamp(peak_nm * 0.13, 25.0, 140.0);
  cp.values["List_UpgradeEngineCamshaft.StallRPM"] = idle_rpm;
  cp.values["List_UpgradeEngineCamshaft.RedlineRPM"] = redline_rpm;
  cp.values["List_UpgradeEngineCamshaft.StartRPM"] = launch_rpm;
  cp.values["List_UpgradeEngineCamshaft.TorqueCurveMaxRPM"] = curve_max_rpm;
  cp.values["Data_Car.GameTorqueScale"] = 1.0;

  const int cyl = std::clamp(rows.cylinders > 0 ? rows.cylinders : 4, 2, 16);
  const double total_eng_inertia = finite_pos(rows.engine_inertia, 0.03)
                                       ? std::clamp(rows.engine_inertia, 0.05, 0.80)
                                       : std::clamp(0.11 + 0.014 * double(std::min(cyl, 8)) + 0.00012 * peak_nm -
                                                        (redline_rpm > 7800.0 ? 0.03 : 0.0),
                                                    0.12, 0.42);
  cp.values["Data_Engine.MomentInertia"] = total_eng_inertia * 0.55;
  cp.values["List_UpgradeEngineFlywheel.MomentInertia"] = total_eng_inertia * 0.45;

  if (rows.torque_curve.size() >= 3) {
    cp.curves["torque"] = rows.torque_curve;
  } else {
    const double peak_power_omega = std::max(200.0, redline_rpm * 0.86 * kTwoPiOver60);
    const double high_rpm_norm = std::clamp((peak_kw * 1000.0) / (peak_nm * peak_power_omega), 0.56, 1.0);
    // Shape peak-torque RPM fraction by aspiration & cylinder character.
    double mid_frac = 0.50;
    double low_floor = 0.72;
    if (rows.aspiration == PhysicsRowInput::Aspiration::kTurbo) {
      mid_frac = 0.40;
      low_floor = 0.78;
    } else if (cyl >= 10 || redline_rpm >= 8000.0) {
      mid_frac = 0.62;
      low_floor = 0.66;
    } else if (cyl >= 8 && redline_rpm <= 6600.0) {
      mid_frac = 0.44;
      low_floor = 0.80;
    }
    constexpr int kCurveSamples = 17;
    std::vector<double> tc(static_cast<size_t>(kCurveSamples), 0.60);
    const double r_mid = idle_rpm + mid_frac * (redline_rpm - idle_rpm);
    const double r_hi = redline_rpm * 0.86;
    for (int si = 0; si < kCurveSamples; ++si) {
      const double r = curve_max_rpm * (double(si) / double(kCurveSamples - 1));
      double n = 0.60;
      if (r <= idle_rpm) {
        const double u = std::clamp(r / std::max(1.0, idle_rpm), 0.0, 1.0);
        n = 0.52 + (low_floor - 0.52) * u;
      } else if (r <= r_mid) {
        const double u = std::clamp((r - idle_rpm) / std::max(1.0, r_mid - idle_rpm), 0.0, 1.0);
        n = low_floor + (1.0 - low_floor) * (u * (2.0 - u));
      } else if (r <= r_hi) {
        const double u = std::clamp((r - r_mid) / std::max(1.0, r_hi - r_mid), 0.0, 1.0);
        n = 1.0 + (high_rpm_norm - 1.0) * (u * u);
      } else if (r <= redline_rpm) {
        const double u = std::clamp((r - r_hi) / std::max(1.0, redline_rpm - r_hi), 0.0, 1.0);
        n = high_rpm_norm * (1.0 - 0.10 * u);
      } else {
        const double u = std::clamp((r - redline_rpm) / std::max(1.0, curve_max_rpm - redline_rpm), 0.0, 1.0);
        n = high_rpm_norm * (0.90 - 0.32 * u);
      }
      tc[static_cast<size_t>(si)] = std::clamp(n, 0.40, 1.0);
    }
    cp.curves["torque"] = std::move(tc);
  }

  // 4. Suspension natural frequency, critical damping & anti-roll bars.
  const double kw_per_ton = peak_kw / (mass / 1000.0);
  const double nat_freq_f = std::clamp(1.52 + (kw_per_ton - 80.0) * 0.0032, 1.48, 2.60);
  const double nat_freq_r = nat_freq_f * 1.06;
  const double corner_mass_f = 0.5 * wf * mass;
  const double corner_mass_r = 0.5 * (1.0 - wf) * mass;
  const double omega_f = 2.0 * kPi * nat_freq_f;
  const double omega_r = 2.0 * kPi * nat_freq_r;

  const double k_f = finite_pos(rows.front_spring_rate_n_m, 5000.0)
                         ? std::clamp(rows.front_spring_rate_n_m, 8000.0, 450000.0)
                         : (corner_mass_f * omega_f * omega_f);
  const double k_r = finite_pos(rows.rear_spring_rate_n_m, 5000.0)
                         ? std::clamp(rows.rear_spring_rate_n_m, 8000.0, 450000.0)
                         : (corner_mass_r * omega_r * omega_r);
  const double c_crit_f = 2.0 * std::sqrt(k_f * corner_mass_f);
  const double c_crit_r = 2.0 * std::sqrt(k_r * corner_mass_r);
  const double bump_f = finite_pos(rows.front_bump_rate_ns_m, 200.0)
                            ? std::clamp(rows.front_bump_rate_ns_m, 300.0, 40000.0)
                            : (0.35 * c_crit_f);
  const double bump_r = finite_pos(rows.rear_bump_rate_ns_m, 200.0)
                            ? std::clamp(rows.rear_bump_rate_ns_m, 300.0, 40000.0)
                            : (0.35 * c_crit_r);
  const double reb_f = finite_pos(rows.front_rebound_rate_ns_m, 300.0)
                           ? std::clamp(rows.front_rebound_rate_ns_m, 400.0, 60000.0)
                           : (0.72 * c_crit_f);
  const double reb_r = finite_pos(rows.rear_rebound_rate_ns_m, 300.0)
                           ? std::clamp(rows.rear_rebound_rate_ns_m, 400.0, 60000.0)
                           : (0.72 * c_crit_r);
  const double arb_f_bias = (rows.drivetrain == PhysicsRowInput::Drivetrain::kFwd) ? 0.24 : 0.30;
  const double arb_r_bias = (rows.drivetrain == PhysicsRowInput::Drivetrain::kFwd) ? 0.32 : 0.24;
  const double arb_f = finite_pos(rows.front_arb_rate_n_m, 500.0)
                           ? std::clamp(rows.front_arb_rate_n_m, 1000.0, 120000.0)
                           : (k_f * arb_f_bias);
  const double arb_r = finite_pos(rows.rear_arb_rate_n_m, 500.0) ? std::clamp(rows.rear_arb_rate_n_m, 1000.0, 120000.0)
                                                                 : (k_r * arb_r_bias);
  const double rh_f =
      finite_pos(rows.front_ride_height_m, 0.04) ? std::clamp(rows.front_ride_height_m, 0.06, 0.45) : 0.16;
  const double rh_r =
      finite_pos(rows.rear_ride_height_m, 0.04) ? std::clamp(rows.rear_ride_height_m, 0.06, 0.45) : 0.17;

  auto put_axle_susp = [&](const std::string& sd, const std::string& ar, double k_val, double b_val, double r_val,
                           double arb_val, double rh_val, double camber_deg) {
    cp.values[sd + "DefSpringRate"] = k_val / mass;
    cp.values[sd + "DefDampenBumpRate"] = b_val / mass;
    cp.values[sd + "DefDampenReboundRate"] = r_val / mass;
    cp.values[sd + "DampenBumpClamp"] = std::max(8.0, 4.0 * b_val / mass);
    cp.values[sd + "DampenReboundClamp"] = std::max(10.0, 4.0 * r_val / mass);
    cp.values[sd + "DefRideHeight"] = rh_val;
    cp.values[sd + "MaxCompressHeight"] = std::max(0.03, rh_val - 0.08);
    cp.values[sd + "MaxStretchDeltaFromRideHeight"] = 0.35;
    cp.values[sd + "BumpstopStiffness"] = 200.0;
    cp.values[sd + "BumpstopDamping"] = 2.0;
    cp.values[sd + "StaticToe"] = 0.0;
    cp.values[sd + "StaticCamber"] = camber_deg;
    cp.values[ar + "DefSwaybarStiffness"] = arb_val / mass;
    cp.values[ar + "SwaybarDamping"] = 2.0;
  };
  put_axle_susp("FrontSpringDamper.", "FrontAntiSway.", k_f, bump_f, reb_f, arb_f, rh_f, -1.0);
  put_axle_susp("RearSpringDamper.", "RearAntiSway.", k_r, bump_r, reb_r, arb_r, rh_r, -0.8);
  cp.values["FrontSpringDamper.StaticCaster"] = 5.2;

  // 5. Tyres with realistic load sensitivity, width scaling & compound grip.
  const auto long0 = synthetic_curve(1.1, 0.15, 0.85);
  const auto long1 = synthetic_curve(1.1, 0.13, 0.83);
  const auto lat0 = synthetic_curve(49.5, 7.5, 0.85);
  const auto lat1 = synthetic_curve(49.5, 6.0, 0.83);
  cp.curves["long0"] = long0.values;
  cp.curves["long1"] = long1.values;
  cp.curves["lat0"] = lat0.values;
  cp.curves["lat1"] = lat1.values;
  cp.values["LongMultiCurve.MaxSlip"] = 1.1;
  cp.values["LongMultiCurve.MinLoadCurve"] = 10.1972;
  cp.values["LongMultiCurve.MaxLoadCurve"] = 1019.72;
  cp.values["LongMultiCurve.LoadClamp"] = 5000.0;
  cp.values["LongMultiCurve.FrictionScale0"] = 1.10;
  cp.values["LongMultiCurve.FrictionScale1"] = 0.90;
  cp.values["LatMultiCurve.MaxSlip"] = 49.5;
  cp.values["LatMultiCurve.MinLoadCurve"] = 10.1972;
  cp.values["LatMultiCurve.MaxLoadCurve"] = 1019.72;
  cp.values["LatMultiCurve.LoadClamp"] = 5000.0;
  cp.values["LatMultiCurve.FrictionScale0"] = 1.12;
  cp.values["LatMultiCurve.FrictionScale1"] = 0.88;

  const double grip_scale = finite_pos(rows.tyre_grip_scale, 0.25) ? std::clamp(rows.tyre_grip_scale, 0.45, 2.20) : 1.0;
  const double fg_scale = finite_pos(rows.front_grip_scale, 0.25) ? std::clamp(rows.front_grip_scale, 0.50, 1.80) : 1.0;
  const double rg_scale = finite_pos(rows.rear_grip_scale, 0.25) ? std::clamp(rows.rear_grip_scale, 0.50, 1.80) : 1.0;
  const double mean_rim = 0.5 * (front_rim_in + rear_rim_in);
  const double mean_w = 0.5 * (front_w_mm + rear_w_mm);
  cp.values["List_TireCompound.TorqueFreeLatFrictionScale"] = 1.0;
  cp.values["List_TireCompound.TorqueFreeLongFrictionScaleAccel0"] = 1.18;
  cp.values["List_TireCompound.TorqueFreeLongFrictionScaleAccel1"] = 1.08;
  cp.values["List_TireCompound.TorqueFreeLongFrictionScaleAccelSpeed0"] = 5.0;
  cp.values["List_TireCompound.TorqueFreeLongFrictionScaleAccelSpeed1"] = 15.0;
  cp.values["List_TireCompound.TorqueFreeLongFrictionScaleBrake"] = 1.75;
  cp.values["List_TireCompound.MomentInertia"] =
      std::clamp(1.0 + 0.055 * (mean_rim - 14.0) * (mean_w / 225.0), 1.0, 2.8);
  cp.values["List_TireCompound.TireFricWidth0"] = 165.0;
  cp.values["List_TireCompound.TireFricWidth1"] = 345.0;
  cp.values["List_TireCompound.TireFricScale0"] = 0.92;
  cp.values["List_TireCompound.TireFricScale1"] = 1.14;
  cp.values["List_TireCompound.TireMod_FrictionScale"] = grip_scale;
  cp.values["List_UpgradeCarBodyChassisStiffness.FrontLongFrictionScale"] = fg_scale;
  cp.values["List_UpgradeCarBodyChassisStiffness.FrontLatFrictionScale"] = fg_scale;
  cp.values["List_UpgradeCarBodyChassisStiffness.RearLongFrictionScale"] = rg_scale;
  cp.values["List_UpgradeCarBodyChassisStiffness.RearLatFrictionScale"] = rg_scale;
  cp.values["Data_Car.FixListingRearFricScale"] = 1.0;
  cp.values["Data_Car.FixListingNormSlip0"] = 0.5;
  cp.values["Data_Car.FixListingNormSlip1"] = 1.0;
  cp.values["Data_Car.FixListingSteerAngle0"] = 0.5;
  cp.values["Data_Car.FixListingSteerAngle1"] = 1.0;

  // 6. Drivetrain, LSDs & 1..8-speed gearbox.
  int drive_type_id = 2;  // RWD
  double rear_split = 1.0;
  if (rows.drivetrain == PhysicsRowInput::Drivetrain::kFwd) {
    drive_type_id = 1;
    rear_split = 0.0;
  } else if (rows.drivetrain == PhysicsRowInput::Drivetrain::kAwd) {
    drive_type_id = 3;
    rear_split = std::clamp(std::isfinite(rows.awd_rear_split) ? rows.awd_rear_split : 0.65, 0.05, 0.95);
  }
  cp.values["Data_Drivetrain.DrivetypeID"] = double(drive_type_id);
  cp.values["List_UpgradeDrivetrainDifferential.RearToqueSplit"] = rear_split;

  auto put_lsd = [&](const std::string& prefix, double accel_in, double decel_in, double def_acc, double def_dec) {
    const std::string base = "List_UpgradeDrivetrainDifferential." + prefix + "LimitedSlip";
    cp.values[base + "TorqueAccel"] = (accel_in >= 0.0 && std::isfinite(accel_in)) ? accel_in : def_acc;
    cp.values[base + "TorqueDecel"] = (decel_in >= 0.0 && std::isfinite(decel_in)) ? decel_in : def_dec;
    cp.values[base + "RelVelClamp"] = 50.0;
    cp.values[base + "AccelDefInputTorque"] = 50.0;
  };
  const double def_f_lsd = (drive_type_id == 1 || drive_type_id == 3) ? 140.0 : 0.0;
  const double def_r_lsd = (drive_type_id == 2 || drive_type_id == 3) ? 240.0 : 0.0;
  const double def_c_lsd = (drive_type_id == 3) ? 300.0 : 0.0;
  put_lsd("Front", rows.front_lsd_accel, rows.front_lsd_decel, def_f_lsd, def_f_lsd * 0.45);
  put_lsd("Rear", rows.rear_lsd_accel, rows.rear_lsd_decel, def_r_lsd, def_r_lsd * 0.50);
  put_lsd("Center", rows.center_lsd_accel, rows.center_lsd_decel, def_c_lsd, def_c_lsd * 0.50);

  const int req_gears = std::clamp(rows.num_gears > 0 ? rows.num_gears : 6, 1, 8);
  std::vector<double> fwd_gears;
  fwd_gears.reserve(static_cast<size_t>(req_gears));
  for (int g = 0; g < req_gears; ++g) {
    const double r = rows.gear_ratios[static_cast<size_t>(g)];
    if (std::isfinite(r) && r > 0.35 && r < 7.0) {
      fwd_gears.push_back(r);
    }
  }
  if (static_cast<int>(fwd_gears.size()) < req_gears) {
    // Fill any missing upper gears smoothly if caller set num_gears > provided non-zero entries.
    if (fwd_gears.empty()) {
      const double g1 = 3.40;
      const double gtop = (req_gears >= 7) ? 0.68 : 0.80;
      for (int g = 0; g < req_gears; ++g) {
        const double t = (req_gears > 1) ? double(g) / double(req_gears - 1) : 0.0;
        fwd_gears.push_back(g1 * std::pow(gtop / g1, t));
      }
    } else {
      while (static_cast<int>(fwd_gears.size()) < req_gears) {
        fwd_gears.push_back(std::max(0.45, fwd_gears.back() * 0.82));
      }
    }
  }
  // List_UpgradeDrivetrainTransmission.NumGears counts reverse + forward gears.
  cp.values["List_UpgradeDrivetrainTransmission.NumGears"] = double(fwd_gears.size() + 1);
  cp.values["List_UpgradeDrivetrainTransmission.GearRatio0"] =
      -std::clamp(finite_pos(rows.reverse_gear, 0.5) ? rows.reverse_gear : 3.40, 1.0, 6.0);
  for (size_t i = 0; i < fwd_gears.size(); ++i) {
    cp.values["List_UpgradeDrivetrainTransmission.GearRatio" + std::to_string(i + 1)] = fwd_gears[i];
  }
  cp.values["List_UpgradeDrivetrainTransmission.FinalDriveRatio"] =
      finite_pos(rows.final_drive, 1.5) ? std::clamp(rows.final_drive, 1.8, 6.5) : 3.70;
  cp.values["List_UpgradeDrivetrainTransmission.MomentInertia"] = 0.014;
  cp.values["List_UpgradeDrivetrainTransmission.GearShiftTime"] = finite_pos(rows.gear_shift_time, 0.01)
                                                                      ? std::clamp(rows.gear_shift_time, 0.03, 0.50)
                                                                      : (fwd_gears.size() >= 7 ? 0.08 : 0.16);
  cp.values["List_UpgradeDrivetrainDriveline.MomentInertia"] = 0.004;
  cp.values["List_UpgradeDrivetrainClutch.ClutchMaxTorque"] = std::max(900.0, peak_nm * 2.4);
  cp.values["List_UpgradeDrivetrainClutch.ClutchInTime"] = fwd_gears.size() >= 7 ? 0.06 : 0.14;
  cp.values["List_UpgradeDrivetrainClutch.ClutchOutTime"] = fwd_gears.size() >= 7 ? 0.12 : 0.26;

  // 7. Brakes (per-car decel table + bias/pressure sliders).
  const double brake_bias =
      (std::isfinite(rows.brake_bias_front) && rows.brake_bias_front > 0.1 && rows.brake_bias_front < 0.95)
          ? std::clamp(rows.brake_bias_front, 0.25, 0.85)
          : 0.55;
  double brake_slider = std::clamp(std::isfinite(rows.brake_torque_slider) ? rows.brake_torque_slider : 0.5, 0.0, 1.0);
  if (finite_pos(rows.brake_torque_nm, 200.0)) {
    brake_slider = std::clamp(rows.brake_torque_nm / 7200.0, 0.15, 1.0);
  }
  cp.values["List_UpgradeBrakes.BrakeTorqueSlider"] = brake_slider;
  cp.values["List_UpgradeBrakes.BrakeBiasSlider"] = brake_bias;
  cp.values["List_UpgradeBrakes.BiasHandbrake"] = 1.5;
  cp.values["List_UpgradeBrakes.GameFrictionScaleBraking"] = 1.0;
  cp.values["List_UpgradeBrakes.ReleasePointABS"] = 0.71;
  cp.values["List_UpgradeBrakes.ReleasePointABSFrontNoSteer"] = 3.0;
  cp.values["List_UpgradeBrakes.ReleasePointABSFrontFullSteer"] = 0.5;
  cp.values["List_UpgradeBrakes.ReleasePointABSRearNoSteer"] = 2.5;
  cp.values["List_UpgradeBrakes.ReleasePointABSRearFullSteer"] = 2.0;
  cp.values["List_UpgradeBrakes.DurationABS"] = 0.05;

  // 8. Steering & assists.
  const double max_steer = finite_pos(rows.max_steer_deg, 10.0) ? std::clamp(rows.max_steer_deg, 15.0, 55.0) : 35.0;
  cp.values["Data_Car.SteerMaxAngle"] = max_steer;
  cp.values["Data_Car.SteerMaxAngleFiltered"] = max_steer;
  cp.values["Data_Car.SteerMaxAngVelTurning"] = 105.0;
  cp.values["Data_Car.SteerMaxAngVelStraighten"] = 105.0;
  cp.values["Data_Car.SteerAngVelCountersteer"] = 105.0;
  cp.values["Data_Car.SteerAngVelDynFindPeak"] = 105.0;
  cp.values["Data_Car.SteerAccelTimeToMaxRate"] = 0.08;
  cp.values["Data_Car.SteerSpeedSensitiveMaxGees"] = 1.0;
  cp.values["Data_Car.SteerSpeedSensitiveMinMaxAngle"] = 5.0;
  cp.values["Data_Car.SteerSpeedSensitiveSlowSpeed"] = 30.0;
  cp.values["Data_Car.SteerSpeedSensitiveFastSpeed"] = 150.0;
  cp.values["Data_Car.SteerSpeedSensitiveFastRateScale"] = 0.45;
  cp.values["Data_Car.AssistsTCSSlipDefTakeoff"] = 1.0;
  cp.values["Data_Car.AssistsTCSSlipDefMoving"] = 0.85;
  cp.values["AutoSteerOverrides.STMSlipMin"] = 1.2;
  cp.values["AutoSteerOverrides.STMSlipMax"] = 2.5;

  // 9. Aerodynamics (converted to DB kgf @ 150 mph units so apply_physics computes exact N/(m/s)^2).
  constexpr double kAero = 9.80665 / (67.056 * 67.056);
  constexpr double kRefV2 = 55.5556 * 55.5556;  // 200 km/h squared
  const double cd = (std::isfinite(rows.drag_cd) && rows.drag_cd > 0.12 && rows.drag_cd < 1.5) ? rows.drag_cd : 0.32;
  const double area = (std::isfinite(rows.frontal_area_m2) && rows.frontal_area_m2 > 0.7 && rows.frontal_area_m2 < 6.0)
                          ? rows.frontal_area_m2
                          : std::clamp(size_x * size_y * 0.80, 1.5, 4.5);
  const double drag_k = std::clamp(0.5 * 1.225 * cd * area, 0.12, 2.00);
  const double df_front_k =
      std::clamp(std::isfinite(rows.front_downforce_n) ? rows.front_downforce_n : 0.0, 0.0, 5000.0) / kRefV2;
  const double df_rear_k =
      std::clamp(std::isfinite(rows.rear_downforce_n) ? rows.rear_downforce_n : 0.0, 0.0, 6500.0) / kRefV2;
  cp.values["Data_Car.BodyAeroLongitudinalDrag"] = drag_k / kAero;
  cp.values["Data_Car.GameDragScale"] = 1.0;
  cp.values["Data_Car.BodyAeroLateralDragFront"] = (drag_k * 1.35) / kAero;
  cp.values["Data_Car.BodyAeroLateralDragRear"] = (drag_k * 1.35) / kAero;
  cp.values["Data_Car.BodyAeroVerticalDrag"] = (drag_k * 1.90) / kAero;
  cp.values["Data_Car.BodyAeroForwardDownforceFront"] = df_front_k / kAero;
  cp.values["Data_Car.BodyAeroForwardDownforceRear"] = df_rear_k / kAero;
  cp.values["Data_Car.BodyAeroAngleZeroDownforce"] = 45.0;

  CarParams p{};
  geometry_from_physics(cp, p);
  std::vector<std::string> apply_notes;
  apply_physics(cp, settings, p, note ? &apply_notes : nullptr);

  if (finite_pos(rows.brake_torque_nm, 200.0)) {
    const double total_bt = std::clamp(rows.brake_torque_nm * 2.0, 1200.0, 20000.0);
    p.front_brake_torque = total_bt * brake_bias;
    p.rear_brake_torque = total_bt * (1.0 - brake_bias);
  }
  if (!rows.collision_spheres.empty()) {
    p.body_collision.spheres = rows.collision_spheres;
  }

  if (note) {
    const char* dt_label = (drive_type_id == 1) ? "FWD" : ((drive_type_id == 3) ? "AWD" : "RWD");
    std::ostringstream oss;
    oss << (rows.car_media_name.empty() ? "row_car" : rows.car_media_name) << " mass=" << int(std::llround(p.mass))
        << "kg " << dt_label << " " << int(std::llround(peak_kw)) << "kW/" << int(std::llround(peak_nm))
        << "Nm gears=" << p.gears.size();
    if (!apply_notes.empty()) {
      oss << " (fallbacks=" << apply_notes.size() << ")";
    }
    *note = oss.str();
  }
  return p;
}

bool parse_maxdata_collision_spheres(std::span<const uint8_t> xml_bytes, std::vector<CarCollisionSphere>& out_spheres,
                                     std::array<float, 3>* out_half_extents) {
  out_spheres.clear();
  if (xml_bytes.empty()) return false;

  const std::string xml = decode_xml_bytes(xml_bytes);
  if (xml.empty()) return false;
  const std::string xml_lower = lower_ascii_str(xml);

  // 1. Optional <BoundingBox MinX=... MaxX=... MinY=... MaxY=... MinZ=... MaxZ=.../>
  double min_x = 0.0, max_x = 0.0, min_y = 0.0, max_y = 0.0, min_z = 0.0, max_z = 0.0;
  bool has_bounds = false;
  size_t bb_start = 0, bb_end = 0;
  if (find_xml_open_tag_ci(xml, xml_lower, "boundingbox", 0, bb_start, bb_end)) {
    const std::string_view elem(xml.data() + bb_start, bb_end - bb_start);
    const std::string_view elem_lo(xml_lower.data() + bb_start, bb_end - bb_start);
    const bool ok_min_x = extract_xml_attr_ci(elem, elem_lo, "minx", min_x);
    const bool ok_max_x = extract_xml_attr_ci(elem, elem_lo, "maxx", max_x);
    const bool ok_min_y = extract_xml_attr_ci(elem, elem_lo, "miny", min_y);
    const bool ok_max_y = extract_xml_attr_ci(elem, elem_lo, "maxy", max_y);
    const bool ok_min_z = extract_xml_attr_ci(elem, elem_lo, "minz", min_z);
    const bool ok_max_z = extract_xml_attr_ci(elem, elem_lo, "maxz", max_z);
    if (ok_min_x && ok_max_x && ok_min_y && ok_max_y && ok_min_z && ok_max_z && max_x > min_x && max_y > min_y &&
        max_z > min_z) {
      has_bounds = true;
      if (out_half_extents) {
        *out_half_extents = {static_cast<float>(0.5 * (max_x - min_x)), static_cast<float>(0.5 * (max_y - min_y)),
                             static_cast<float>(0.5 * (max_z - min_z))};
      }
    }
  }

  // 2. Optional <BottomCenterWheelbasePos z="..."/>
  double wheelbase_z = 0.0;
  size_t wb_start = 0, wb_end = 0;
  if (find_xml_open_tag_ci(xml, xml_lower, "bottomcenterwheelbasepos", 0, wb_start, wb_end)) {
    const std::string_view elem(xml.data() + wb_start, wb_end - wb_start);
    const std::string_view elem_lo(xml_lower.data() + wb_start, wb_end - wb_start);
    extract_xml_attr_ci(elem, elem_lo, "z", wheelbase_z);
  }

  // 3. <CollSpheres> ... </CollSpheres> (supports <Sphere0>, <Sphere1>, ... and repeated <Sphere>/<CollSphere> tags).
  size_t cs_start = 0, cs_open_end = 0;
  if (find_xml_open_tag_ci(xml, xml_lower, "collspheres", 0, cs_start, cs_open_end)) {
    const size_t cs_close = xml_lower.find("</collspheres>", cs_open_end);
    const size_t scan_end = (cs_close != std::string::npos) ? cs_close : xml.size();
    size_t pos = cs_open_end;
    while (pos < scan_end) {
      const size_t lt = xml.find('<', pos);
      if (lt == std::string::npos || lt >= scan_end) break;
      const size_t gt = xml.find('>', lt + 1);
      if (gt == std::string::npos || gt > scan_end) break;
      pos = gt + 1;

      // Skip comments, closing tags, and XML processing instructions.
      if (lt + 1 >= gt || xml[lt + 1] == '/' || xml[lt + 1] == '!' || xml[lt + 1] == '?') continue;

      size_t name_end = lt + 1;
      while (name_end < gt && !std::isspace(static_cast<unsigned char>(xml[name_end])) && xml[name_end] != '/') {
        ++name_end;
      }
      const std::string_view tag_lo(xml_lower.data() + lt + 1, name_end - (lt + 1));
      const bool is_sphere_tag = (tag_lo.rfind("sphere", 0) == 0) || (tag_lo.rfind("collsphere", 0) == 0);
      if (!is_sphere_tag) continue;

      const std::string_view elem(xml.data() + lt, gt - lt + 1);
      const std::string_view elem_lo(xml_lower.data() + lt, gt - lt + 1);
      double px = 0.0, py = 0.0, pz = 0.0, radius = 0.0, flags = 0.0;
      const bool ok_x = extract_xml_attr_ci(elem, elem_lo, "posx", px) || extract_xml_attr_ci(elem, elem_lo, "x", px);
      const bool ok_y = extract_xml_attr_ci(elem, elem_lo, "posy", py) || extract_xml_attr_ci(elem, elem_lo, "y", py);
      const bool ok_z = extract_xml_attr_ci(elem, elem_lo, "posz", pz) || extract_xml_attr_ci(elem, elem_lo, "z", pz);
      const bool ok_r =
          extract_xml_attr_ci(elem, elem_lo, "radius", radius) || extract_xml_attr_ci(elem, elem_lo, "r", radius);
      extract_xml_attr_ci(elem, elem_lo, "flags", flags);
      if (!ok_x || !ok_y || !ok_z || !ok_r || !(radius > 0.0) || !std::isfinite(radius)) continue;

      CarCollisionSphere sphere{};
      sphere.centre = {px, py - min_y, pz - wheelbase_z};
      sphere.radius = radius;
      sphere.flags = static_cast<int>(std::llround(flags));
      out_spheres.push_back(sphere);
    }
  }

  // If <BoundingBox> was absent, derive OBB half-extents from the sphere envelope.
  if (!has_bounds && out_half_extents && !out_spheres.empty()) {
    double lo_x = std::numeric_limits<double>::infinity();
    double hi_x = -std::numeric_limits<double>::infinity();
    double lo_y = std::numeric_limits<double>::infinity();
    double hi_y = -std::numeric_limits<double>::infinity();
    double lo_z = std::numeric_limits<double>::infinity();
    double hi_z = -std::numeric_limits<double>::infinity();
    for (const auto& s : out_spheres) {
      lo_x = std::min(lo_x, s.centre.x - s.radius);
      hi_x = std::max(hi_x, s.centre.x + s.radius);
      lo_y = std::min(lo_y, s.centre.y - s.radius);
      hi_y = std::max(hi_y, s.centre.y + s.radius);
      lo_z = std::min(lo_z, s.centre.z - s.radius);
      hi_z = std::max(hi_z, s.centre.z + s.radius);
    }
    if (hi_x > lo_x && hi_y > lo_y && hi_z > lo_z) {
      *out_half_extents = {static_cast<float>(0.5 * (hi_x - lo_x)), static_cast<float>(0.5 * (hi_y - lo_y)),
                           static_cast<float>(0.5 * (hi_z - lo_z))};
    }
  }

  return !out_spheres.empty() || (out_half_extents != nullptr && has_bounds);
}

}  // namespace drive
