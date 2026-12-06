#include "fh1data/db_car_specs.h"

#include <sqlite3.h>

#include <memory>
#include <string_view>
#include <unordered_map>

namespace fh1 {
namespace {

struct StmtDeleter {
  void operator()(sqlite3_stmt* s) const {
    if (s) sqlite3_finalize(s);
  }
};
using UniqueStmt = std::unique_ptr<sqlite3_stmt, StmtDeleter>;

bool fail(std::string* error, std::string_view msg) {
  if (error) *error = std::string(msg);
  return false;
}

bool table_exists(sqlite3* db, const char* name, std::string* error) {
  static constexpr const char* kSql = "SELECT 1 FROM sqlite_master WHERE type = 'table' AND name = ?1 LIMIT 1";
  sqlite3_stmt* raw = nullptr;
  if (sqlite3_prepare_v2(db, kSql, -1, &raw, nullptr) != SQLITE_OK) return fail(error, sqlite3_errmsg(db));
  UniqueStmt stmt(raw);
  sqlite3_bind_text(stmt.get(), 1, name, -1, SQLITE_STATIC);
  return sqlite3_step(stmt.get()) == SQLITE_ROW;
}

bool prepare(sqlite3* db, const char* sql, UniqueStmt& out, std::string* error) {
  sqlite3_stmt* raw = nullptr;
  if (sqlite3_prepare_v2(db, sql, -1, &raw, nullptr) != SQLITE_OK) return fail(error, sqlite3_errmsg(db));
  out.reset(raw);
  return true;
}

std::string text_col(sqlite3_stmt* stmt, int idx) {
  if (idx < 0) return {};
  const unsigned char* raw = sqlite3_column_text(stmt, idx);
  return raw ? reinterpret_cast<const char*>(raw) : std::string{};
}

class RowReader {
 public:
  explicit RowReader(sqlite3_stmt* stmt) : stmt_(stmt) {
    const int n = sqlite3_column_count(stmt);
    cols_.reserve(static_cast<size_t>(n));
    for (int i = 0; i < n; ++i) {
      const char* name = sqlite3_column_name(stmt, i);
      if (name) cols_.emplace(name, i);
    }
  }
  int32_t i32(const char* name, int32_t def = 0) const {
    auto it = cols_.find(name);
    return it == cols_.end() ? def : sqlite3_column_int(stmt_, it->second);
  }
  float f32(const char* name, float def = 0.0f) const {
    auto it = cols_.find(name);
    return it == cols_.end() ? def : static_cast<float>(sqlite3_column_double(stmt_, it->second));
  }
  bool flag(const char* name, bool def = false) const {
    auto it = cols_.find(name);
    return it == cols_.end() ? def : (sqlite3_column_int(stmt_, it->second) != 0);
  }
  std::string str(const char* name) const {
    auto it = cols_.find(name);
    return it == cols_.end() ? std::string{} : text_col(stmt_, it->second);
  }

 private:
  sqlite3_stmt* stmt_ = nullptr;
  std::unordered_map<std::string, int> cols_;
};

template <typename Row, typename KeyFn>
void merge_rows(std::vector<Row>& dst, const std::vector<Row>& src, KeyFn key_fn) {
  if (src.empty()) return;
  std::unordered_map<int32_t, size_t> index;
  index.reserve(dst.size() + src.size());
  for (size_t i = 0; i < dst.size(); ++i) index[key_fn(dst[i])] = i;
  for (const Row& r : src) {
    const int32_t k = key_fn(r);
    if (auto it = index.find(k); it != index.end()) {
      dst[it->second] = r;
    } else {
      index[k] = dst.size();
      dst.push_back(r);
    }
  }
}

void read_car_steering(const RowReader& r, CarSteeringSpecs& s) {
  s.steer_max_angle = r.f32("SteerMaxAngle");
  s.steer_max_angle_filtered = r.f32("SteerMaxAngleFiltered");
  s.steer_max_ang_vel_turning = r.f32("SteerMaxAngVelTurning");
  s.steer_max_ang_vel_straighten = r.f32("SteerMaxAngVelStraighten");
  s.steer_ang_vel_countersteer = r.f32("SteerAngVelCountersteer");
  s.steer_ang_vel_dyn_find_peak = r.f32("SteerAngVelDynFindPeak");
  s.steer_accel_time_to_max_rate = r.f32("SteerAccelTimeToMaxRate");
  s.steer_speed_sensitive_max_gees = r.f32("SteerSpeedSensitiveMaxGees");
  s.steer_speed_sensitive_min_max_angle = r.f32("SteerSpeedSensitiveMinMaxAngle");
  s.steer_speed_sensitive_slow_speed = r.f32("SteerSpeedSensitiveSlowSpeed");
  s.steer_speed_sensitive_fast_speed = r.f32("SteerSpeedSensitiveFastSpeed");
  s.steer_speed_sensitive_fast_rate_scale = r.f32("SteerSpeedSensitiveFastRateScale");
  s.assists_tcs_slip_def_takeoff = r.f32("AssistsTCSSlipDefTakeoff");
  s.assists_tcs_slip_def_moving = r.f32("AssistsTCSSlipDefMoving");
  s.auto_steer_override_id = r.i32("AutoSteerOverrideID");
  s.fix_listing_rear_fric_scale = r.f32("FixListingRearFricScale");
  s.fix_listing_norm_slip0 = r.f32("FixListingNormSlip0");
  s.fix_listing_norm_slip1 = r.f32("FixListingNormSlip1");
  s.fix_listing_steer_angle0 = r.f32("FixListingSteerAngle0");
  s.fix_listing_steer_angle1 = r.f32("FixListingSteerAngle1");
}

void read_car_aero_and_benchmarks(const RowReader& r, CarAeroSpecs& a, CarBenchmarkSpecs& b) {
  a.longitudinal_drag = r.f32("BodyAeroLongitudinalDrag");
  a.vertical_drag = r.f32("BodyAeroVerticalDrag");
  a.lateral_drag_front = r.f32("BodyAeroLateralDragFront");
  a.lateral_drag_rear = r.f32("BodyAeroLateralDragRear");
  a.forward_downforce_front = r.f32("BodyAeroForwardDownforceFront");
  a.forward_downforce_rear = r.f32("BodyAeroForwardDownforceRear");
  a.angle_zero_downforce = r.f32("BodyAeroAngleZeroDownforce");
  a.wi_force_scale = r.f32("BodyAeroWIForceScale");
  a.tire_aero_hack_should_apply = r.flag("TireAeroHackShouldApply");
  a.tire_aero_hack_min_spring_load = r.f32("TireAeroHackMinSpringLoad");
  a.tire_aero_hack_max_spring_load = r.f32("TireAeroHackMaxSpringLoad");
  b.time_0_60_sec = r.f32("Time:0-60-sec");
  b.time_0_100_sec = r.f32("Time:0-100-sec");
  b.quarter_mile_time_sec = r.f32("QuarterMileTime-sec");
  b.quarter_mile_speed_mph = r.f32("QuarterMileSpeed-mph");
  b.top_speed_mph = r.f32("TopSpeed-mph");
  b.sim_peak_ang_vel = r.f32("SimPeakAngVel");
  b.sim_peak_torque_ang_vel = r.f32("SimPeakTorqueAngVel");
  b.sim_redline_ang_vel = r.f32("SimRedlineAngVel");
  b.sim_time_to_60_mph = r.f32("SimTimeTo60MPH");
  b.sim_time_to_100_mph = r.f32("SimTimeTo100MPH");
  b.sim_time_quarter_mile = r.f32("SimTimeQuarterMile");
  b.sim_speed_quarter_mile = r.f32("SimSpeedQuarterMile");
  b.sim_top_speed = r.f32("SimTopSpeed");
  b.sim_brake_distance_60_mph = r.f32("SimBrakeDistance60MPH");
  b.sim_brake_distance_100_mph = r.f32("SimBrakeDistance100MPH");
  b.sim_lat_gees_60_mph = r.f32("SimLatGees60MPH");
  b.sim_lat_gees_120_mph = r.f32("SimLatGees120MPH");
}

bool load_cars(sqlite3* db, std::vector<CarSpecRow>& out, std::string* error) {
  out.clear();
  if (!table_exists(db, "Data_Car", error)) return true;
  UniqueStmt stmt;
  if (!prepare(db, "SELECT * FROM Data_Car ORDER BY Id", stmt, error)) return false;
  const RowReader r(stmt.get());
  int rc = SQLITE_OK;
  while ((rc = sqlite3_step(stmt.get())) == SQLITE_ROW) {
    CarSpecRow row;
    row.id = r.i32("Id");
    row.car_type_id = r.i32("CarTypeID");
    row.car_class_modifier = r.f32("CarClassModifier");
    row.family_model_id = r.i32("FamilyModelID");
    row.family_body_id = r.i32("FamilyBodyID");
    row.family_special_id = r.i32("FamilySpecialID");
    row.material_type_id = r.i32("MaterialTypeID");
    row.powertrain_id = r.i32("PowertrainID");
    row.weight_distribution = r.f32("WeightDistribution");
    row.num_gears = r.i32("NumGears");
    row.tire_brand_id = r.i32("TireBrandID");
    row.base_rarity = r.f32("BaseRarity");
    row.speed_limiter_id = r.i32("SpeedLimiterID");
    row.ai_player_id = r.i32("AIPlayerID");
    row.game_torque_scale = r.f32("GameTorqueScale", 1.0f);
    row.game_drag_scale = r.f32("GameDragScale", 1.0f);
    row.thumbnail = r.str("Thumbnail");
    row.content_id = r.i32("ContentId");
    row.is_purchased = r.flag("IsPurchased");
    row.is_arcade = r.flag("IsArcade");
    row.is_installed = r.flag("IsInstalled");
    row.gauge_id = r.i32("GaugeID");
    row.engine_config_id = r.i32("EngineConfigID");
    row.region_id = r.i32("RegionID");
    row.make_name = r.str("MakeName");
    row.make_icon = r.str("MakeIcon");
    row.cylinder_id = r.i32("CylinderID");
    row.aspiration_type_id = r.i32("AspirationTypeId");
    row.displacement = r.f32("Displacement");
    row.model_id = r.i32("ModelId");
    row.is_car_experience_unlocked = r.flag("IsCarExperienceUnlocked");
    row.has_car_experience = r.flag("HasCarExperience");
    row.specials = r.str("Specials");
    row.is_rentable = r.flag("IsRentable");
    row.off_road_engine_power_scale = r.f32("OffRoadEnginePowerScale", 1.0f);
    row.off_road_front_wheel_grip_scale = r.f32("OffRoadFrontWheelGripScale", 1.0f);
    row.off_road_rear_wheel_grip_scale = r.f32("OffRoadRearWheelGripScale", 1.0f);
    row.off_road_tcs_full_effect_multiplier = r.f32("OffRoadTCSFullEffectMultiplier", 1.0f);
    row.is_camera_collidable = r.flag("IsCameraCollidable", true);
    row.use_box_camera_collision = r.flag("UseBoxCameraCollision");
    read_car_steering(r, row.steering);
    read_car_aero_and_benchmarks(r, row.aero, row.benchmarks);
    out.push_back(std::move(row));
  }
  return rc == SQLITE_DONE ? true : fail(error, sqlite3_errmsg(db));
}

bool load_car_bodies(sqlite3* db, std::vector<CarBodySpecRow>& out, std::string* error) {
  out.clear();
  if (!table_exists(db, "Data_CarBody", error)) return true;
  static constexpr const char* kSql =
      "SELECT Id, ModelFrontStockRideHeight, ModelRearStockRideHeight, "
      "BottomCenterWheelbasePosx, BottomCenterWheelbasePosZ, "
      "PristineBoundingBoxMinX, PristineBoundingBoxMinY, PristineBoundingBoxMinZ, "
      "PristineBoundingBoxMaxX, PristineBoundingBoxMaxY, PristineBoundingBoxMaxZ "
      "FROM Data_CarBody ORDER BY Id";
  UniqueStmt stmt;
  if (!prepare(db, kSql, stmt, error)) return false;
  int rc = SQLITE_OK;
  while ((rc = sqlite3_step(stmt.get())) == SQLITE_ROW) {
    CarBodySpecRow row;
    row.id = sqlite3_column_int(stmt.get(), 0);
    row.front_stock_ride_height = static_cast<float>(sqlite3_column_double(stmt.get(), 1));
    row.rear_stock_ride_height = static_cast<float>(sqlite3_column_double(stmt.get(), 2));
    row.wheelbase_center_x = static_cast<float>(sqlite3_column_double(stmt.get(), 3));
    row.wheelbase_center_z = static_cast<float>(sqlite3_column_double(stmt.get(), 4));
    row.bbox_min_x = static_cast<float>(sqlite3_column_double(stmt.get(), 5));
    row.bbox_min_y = static_cast<float>(sqlite3_column_double(stmt.get(), 6));
    row.bbox_min_z = static_cast<float>(sqlite3_column_double(stmt.get(), 7));
    row.bbox_max_x = static_cast<float>(sqlite3_column_double(stmt.get(), 8));
    row.bbox_max_y = static_cast<float>(sqlite3_column_double(stmt.get(), 9));
    row.bbox_max_z = static_cast<float>(sqlite3_column_double(stmt.get(), 10));
    out.push_back(row);
  }
  return rc == SQLITE_DONE ? true : fail(error, sqlite3_errmsg(db));
}

bool load_engines(sqlite3* db, std::vector<EngineSpecRow>& out, std::string* error) {
  out.clear();
  if (!table_exists(db, "Data_Engine", error)) return true;
  UniqueStmt stmt;
  if (!prepare(db, "SELECT * FROM Data_Engine ORDER BY EngineID", stmt, error)) return false;
  const RowReader r(stmt.get());
  int rc = SQLITE_OK;
  while ((rc = sqlite3_step(stmt.get())) == SQLITE_ROW) {
    EngineSpecRow row;
    row.engine_id = r.i32("EngineID");
    row.engine_mass_kg = r.f32("EngineMass-kg");
    row.cylinder_id = r.i32("CylinderID");
    row.compression = r.f32("Compression");
    row.variable_timing_id = r.i32("VariableTimingID");
    row.aspiration_id_stock = r.i32("AspirationID_Stock");
    row.stock_boost_bar = r.f32("StockBoost-bar");
    row.moment_inertia = r.f32("MomentInertia");
    row.gas_tank_size = r.f32("GasTankSize");
    row.torque_steer_left_speed_scale = r.f32("TorqueSteerLeftSpeedScale", 1.0f);
    row.torque_steer_right_speed_scale = r.f32("TorqueSteerRightSpeedScale", 1.0f);
    row.graphing_max_torque = r.f32("EngineGraphingMaxTorque");
    row.graphing_max_power = r.f32("EngineGraphingMaxPower");
    row.engine_rotation = r.i32("EngineRotation");
    row.carbureted = r.flag("Carbureted");
    row.diesel = r.flag("Diesel");
    row.rotary = r.flag("Rotary");
    out.push_back(row);
  }
  return rc == SQLITE_DONE ? true : fail(error, sqlite3_errmsg(db));
}

bool load_classes_makes_countries(sqlite3* db, DbCarSpecs& out, std::string* error) {
  if (table_exists(db, "CarClasses", error)) {
    static constexpr const char* kSql =
        "SELECT Id, DisplayName, Description, CarImagePath, ClassColor, SecondaryColor, "
        "BadgeTexturePathPrefix, CareerMinEligiblePI FROM CarClasses ORDER BY Id";
    UniqueStmt stmt;
    if (!prepare(db, kSql, stmt, error)) return false;
    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
      out.car_classes.push_back({sqlite3_column_int(stmt.get(), 0), text_col(stmt.get(), 1), text_col(stmt.get(), 2),
                                 text_col(stmt.get(), 3), sqlite3_column_int(stmt.get(), 4),
                                 sqlite3_column_int(stmt.get(), 5), text_col(stmt.get(), 6),
                                 sqlite3_column_int(stmt.get(), 7)});
    }
  }
  if (table_exists(db, "List_CarMake", error)) {
    UniqueStmt stmt;
    if (!prepare(db, "SELECT ID, CountryID, IconPathLight FROM List_CarMake ORDER BY ID", stmt, error)) return false;
    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
      out.car_makes.push_back(
          {sqlite3_column_int(stmt.get(), 0), sqlite3_column_int(stmt.get(), 1), text_col(stmt.get(), 2)});
    }
  }
  if (table_exists(db, "List_Country", error)) {
    UniqueStmt stmt;
    if (!prepare(db, "SELECT CountryID, RegionID FROM List_Country ORDER BY CountryID", stmt, error)) return false;
    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
      out.countries.push_back({sqlite3_column_int(stmt.get(), 0), sqlite3_column_int(stmt.get(), 1)});
    }
  }
  return true;
}

bool load_colors_wheels_tires(sqlite3* db, DbCarSpecs& out, std::string* error) {
  if (table_exists(db, "Combo_Colors", error)) {
    UniqueStmt stmt;
    if (!prepare(db, "SELECT ID, ColorClassId FROM Combo_Colors ORDER BY ID", stmt, error)) return false;
    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
      out.combo_colors.push_back({sqlite3_column_int(stmt.get(), 0), sqlite3_column_int(stmt.get(), 1)});
    }
  }
  if (table_exists(db, "List_Wheels", error)) {
    static constexpr const char* kSql = "SELECT ID, Type, Lip, CenterCap, Logo, IconPath FROM List_Wheels ORDER BY ID";
    UniqueStmt stmt;
    if (!prepare(db, kSql, stmt, error)) return false;
    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
      out.wheels.push_back({sqlite3_column_int(stmt.get(), 0), text_col(stmt.get(), 1),
                            sqlite3_column_int(stmt.get(), 2), sqlite3_column_int(stmt.get(), 3),
                            sqlite3_column_int(stmt.get(), 4), text_col(stmt.get(), 5)});
    }
  }
  if (table_exists(db, "List_UpgradeTireCompound", error)) {
    static constexpr const char* kSql =
        "SELECT Id, ManufacturerID, Price, MassDiff, DragScale, WindInstabilityScale "
        "FROM List_UpgradeTireCompound ORDER BY Id";
    UniqueStmt stmt;
    if (!prepare(db, kSql, stmt, error)) return false;
    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
      out.tire_compounds.push_back({sqlite3_column_int(stmt.get(), 0), sqlite3_column_int(stmt.get(), 1),
                                    sqlite3_column_int(stmt.get(), 2),
                                    static_cast<float>(sqlite3_column_double(stmt.get(), 3)),
                                    static_cast<float>(sqlite3_column_double(stmt.get(), 4)),
                                    static_cast<float>(sqlite3_column_double(stmt.get(), 5))});
    }
  }
  return true;
}

}  // namespace

void DbCarSpecs::merge_from(const DbCarSpecs& o) {
  merge_rows(cars, o.cars, [](const CarSpecRow& r) { return r.id; });
  merge_rows(car_bodies, o.car_bodies, [](const CarBodySpecRow& r) { return r.id; });
  merge_rows(engines, o.engines, [](const EngineSpecRow& r) { return r.engine_id; });
  merge_rows(car_classes, o.car_classes, [](const CarClassMetaRow& r) { return r.id; });
  merge_rows(car_makes, o.car_makes, [](const CarMakeMetaRow& r) { return r.id; });
  merge_rows(countries, o.countries, [](const CountryMetaRow& r) { return r.country_id; });
  merge_rows(combo_colors, o.combo_colors, [](const ComboColorMetaRow& r) { return r.id; });
  merge_rows(wheels, o.wheels, [](const WheelMetaRow& r) { return r.id; });
  merge_rows(tire_compounds, o.tire_compounds, [](const UpgradeTireCompoundMetaRow& r) { return r.id; });
}

bool load_db_car_specs(sqlite3* db, DbCarSpecs& out, std::string* error) {
  out = DbCarSpecs{};
  if (!db) return fail(error, "null sqlite3 handle");
  if (!load_cars(db, out.cars, error)) return false;
  if (!load_car_bodies(db, out.car_bodies, error)) return false;
  if (!load_engines(db, out.engines, error)) return false;
  if (!load_classes_makes_countries(db, out, error)) return false;
  if (!load_colors_wheels_tires(db, out, error)) return false;
  return true;
}

const CarSpecRow* find_car_spec_by_id(const DbCarSpecs& specs, int32_t car_id) {
  for (const auto& r : specs.cars) {
    if (r.id == car_id) return &r;
  }
  return nullptr;
}

const EngineSpecRow* find_engine_spec_by_id(const DbCarSpecs& specs, int32_t engine_id) {
  for (const auto& r : specs.engines) {
    if (r.engine_id == engine_id) return &r;
  }
  return nullptr;
}

}  // namespace fh1
