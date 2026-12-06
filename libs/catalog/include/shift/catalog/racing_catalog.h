// Schema-adaptive racing catalog & in-memory SQLite overlay merger (ARCH-09, ARCH-10).
//
// Decouples vehicle, manufacturer, track, and event lookup from fixed FH1
// SQLite columns. ForzaSqliteCatalog introspects PRAGMA table_info at open time
// so FH1 (221 tables), FH2 (260 tables), FM3 (177 tables), and FM4 gamedb.slt
// databases — plus Disc 2 / DLC *_merge.slt and .sql overlays — all load cleanly
// into canonical racing structs. Non-Forza titles can implement IRacingCatalog
// over JSON/XML/binary tables without touching SQLite (FUT-11).
#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "data/event_restrictions.h"
#include "forzatech360/layout.h"
#include "shift/vfs/vfs.h"

namespace shift::catalog {

struct CatalogMake {
  int64_t id = 0;
  std::string display_name;
  std::string manufacturer_code;
  int64_t country_id = 0;
  std::string icon_path;
};

struct CatalogCar {
  int64_t id = 0;
  int64_t make_id = 0;
  int32_t year = 0;
  std::string display_name;
  std::string model_short;
  std::string media_name;
  int32_t class_id = 0;
  int32_t base_cost = 0;
  int32_t performance_index = 0;
  int32_t drive_type_id = 0;
  int32_t region_id = 0;
  int32_t country_id = 0;
  int64_t stock_wheel_id = 0;
  int64_t gauge_id = 0;
  double curb_weight = 0.0;
  bool selectable = true;
  bool drivable = true;
  bool unicorn = false;
  bool has_livery = false;
  bool race_livery = false;
  std::array<float, 5> ratings_0_10{0.0f, 0.0f, 0.0f, 0.0f, 0.0f};  // Speed, Handling, Accel, Launch, Braking
  bool has_ratings = false;
  int32_t cylinder_count = 0;        // 4, 5, 6, 8, 10, 12, 16, 2/3 (rotary), 0=unknown
  bool is_rotary = false;
  char aspiration_code = 'N';        // 'N'=Natural, 'T'=Turbo, 'S'=Supercharged
  std::array<float, 3> oem_paint_rgb{0.82f, 0.14f, 0.12f};
  bool has_oem_paint = false;
  bool oem_paint_metallic = true;
};

struct CatalogPaintSwatch {
  std::array<float, 3> rgb{0.82f, 0.14f, 0.12f};
  bool metallic = true;
  int32_t sequence = 0;
};

struct CatalogCarPhysics {
  int64_t car_id = 0;
  double mass_kg = 0.0;
  double weight_dist_front = 0.52;
  int32_t drive_type = 1;  // 0=FWD, 1=RWD, 2=AWD
  double peak_power_kw = 0.0;
  double peak_torque_nm = 0.0;
  double idle_rpm = 900.0;
  double redline_rpm = 7200.0;
  double rev_limit_rpm = 7550.0;
  int32_t num_gears = 6;
  double final_drive = 3.70;
  std::vector<double> gear_ratios;
  double drag_coeff = 0.32;
  double frontal_area_m2 = 2.05;
  double front_downforce_n = 0.0;
  double rear_downforce_n = 0.0;
  double offroad_power_scale = 1.0;
  double offroad_front_grip_scale = 1.0;
  double offroad_rear_grip_scale = 1.0;
  double tyre_grip_scale = 1.0;
  bool loaded_from_db = false;
};

enum class UpgradeCategory : int32_t {
  kEngine = 0,
  kExhaust,
  kIntake,
  kAspiration,
  kTurbo,
  kBrakes,
  kSuspension,
  kAntiRollBars,
  kWeightReduction,
  kTires,
  kTransmission,
  kDifferential,
  kClutch,
  kAero,
  kEngineSwap,
  kDrivetrainSwap,
  kAspirationSwap,
};

const char* upgrade_category_name(UpgradeCategory category) noexcept;

enum class DrivetrainSwapKind : int32_t {
  kStock = 0,
  kFWD = 1,
  kRWD = 2,
  kAWD = 3,
};

enum class AspirationSwapKind : int32_t {
  kStock = 0,
  kNaturallyAspirated = 1,
  kSingleTurbo = 2,
  kTwinTurbo = 3,
  kQuadTurbo = 4,
  kSuperchargerDSC = 5,
  kSuperchargerCSC = 6,
};

// Fitted upgrade selection and optional powertrain/drivetrain/aspiration swaps.
// Supports category levels (0=Stock, 1=Street, 2=Sport, 3=Race, 4=Rally),
// explicit per-category DB part IDs, or exact List_Upgrade* table->Id overrides.
struct CatalogFittedParts {
  std::map<UpgradeCategory, int32_t> levels;
  std::map<UpgradeCategory, int64_t> part_ids;
  std::map<std::string, int64_t> table_part_ids;

  // Optional swaps (<= 0 means keep stock unless a negative synthetic part_id
  // from CatalogUpgradeOption is passed):
  // - engine_swap_id: List_UpgradeEngine.Id, Data_Engine.EngineID, or synthetic swap id
  // - drivetrain_swap_id: List_UpgradeDrivetrain.Id, DrivetrainSwapKind (1=FWD, 2=RWD, 3=AWD), or synthetic swap id
  // - aspiration_swap_id: AspirationSwapKind (1=NA, 2=SingleTurbo, 3=TwinTurbo, 4=QuadTurbo, 5=DSC, 6=CSC),
  //                       forced-induction row Id (> 6), or synthetic swap id
  int64_t engine_swap_id = 0;
  int64_t drivetrain_swap_id = 0;
  int64_t aspiration_swap_id = 0;

  int32_t level_of(UpgradeCategory cat) const {
    auto it = levels.find(cat);
    return it == levels.end() ? 0 : it->second;
  }

  void set_level(UpgradeCategory cat, int32_t level) { levels[cat] = level; }
  void set_part(UpgradeCategory cat, int64_t part_id) { part_ids[cat] = part_id; }

  bool is_stock() const {
    if (engine_swap_id != 0 || drivetrain_swap_id != 0 || aspiration_swap_id != 0) return false;
    for (const auto& [_, lvl] : levels) {
      if (lvl != 0) return false;
    }
    for (const auto& [_, pid] : part_ids) {
      if (pid != 0) return false;
    }
    return table_part_ids.empty();
  }
};

// Full stock or upgrade-modified physics rows extracted schema-adaptively from
// FH1/FH2/FM3/FM4 gamedb.slt tables. Carries both strongly-typed physical
// parameters and raw `Table.Column` numeric values + curves compatible with
// `cars::CarPhysics` / `drive::apply_physics`.
struct CatalogCarPhysicsRows {
  int64_t car_id = 0;
  std::string media_name;
  std::string display_name;
  int64_t active_engine_id = 0;
  int64_t active_drivetrain_id = 0;
  int64_t active_body_id = 0;
  bool loaded_from_db = false;
  bool has_rally_upgrades = false;
  std::string tire_brand_name;
  std::vector<std::string> tables_loaded;

  // Mass, CoG, geometry, chassis
  double curb_mass_kg = 1400.0;
  double stock_mass_kg = 1400.0;
  double weight_dist_front = 0.52;
  double cog_height_m = 0.48;
  double wheelbase_m = 2.65;
  double front_track_width_m = 1.56;
  double rear_track_width_m = 1.56;
  double chassis_stiffness_scale = 1.0;

  // Front & rear tyres
  double front_tire_width_mm = 225.0;
  double front_tire_aspect = 45.0;
  double front_rim_diameter_in = 17.0;
  double rear_tire_width_mm = 245.0;
  double rear_tire_aspect = 40.0;
  double rear_rim_diameter_in = 17.0;
  double tire_grip_scale = 1.0;
  double offroad_grip_scale = 1.0;
  double offroad_power_scale = 1.0;

  // Engine & forced induction
  double peak_power_kw = 180.0;
  double peak_torque_nm = 280.0;
  double idle_rpm = 900.0;
  double peak_torque_rpm = 4500.0;
  double peak_power_rpm = 6500.0;
  double redline_rpm = 7200.0;
  double rev_limit_rpm = 7550.0;
  double torque_scale = 1.0;
  double boost_max_psi = 0.0;
  double boost_scale_max = 1.0;
  char aspiration_code = 'N';      // 'N'=NA, 'T'=Turbo, 'S'=Supercharged
  int32_t aspiration_type_id = 1;  // 1=NA, 2=SingleTurbo, 3=TwinTurbo, 4=QuadTurbo, 5=DSC, 6=CSC
  int32_t cylinder_count = 0;
  double displacement_cc = 0.0;
  double engine_inertia = 0.20;

  // Drivetrain & transmission (Gear0 = reverse, Gear1..Gear8 = forward)
  int32_t drivetrain_layout = 1;  // 0=FWD, 1=RWD, 2=AWD
  double awd_rear_torque_split = 0.50;
  int32_t num_gears = 6;
  double final_drive = 3.70;
  std::array<double, 9> gear_ratios{-3.20, 3.42, 2.18, 1.54, 1.18, 0.94, 0.76, 0.0, 0.0};
  double gear_shift_time_s = 0.16;
  double clutch_max_torque_nm = 550.0;
  double diff_front_accel_lock = 0.0;
  double diff_front_decel_lock = 0.0;
  double diff_rear_accel_lock = 0.0;
  double diff_rear_decel_lock = 0.0;
  double diff_center_lock = 0.0;

  // Aerodynamics (downforce in Newtons at 150 mph / 67.056 m/s)
  double drag_cd = 0.32;
  double frontal_area_m2 = 2.05;
  double front_downforce_n = 0.0;
  double rear_downforce_n = 0.0;
  double front_aero_adjustable_max_n = 0.0;
  double rear_aero_adjustable_max_n = 0.0;

  // Brakes
  double brake_bias_front = 0.55;
  double brake_torque_nm = 3200.0;
  double brake_torque_slider = 0.50;
  double brake_friction_scale = 1.0;

  // Suspension & anti-roll bars (effective N/m and N*s/m)
  double front_spring_rate_n_per_m = 45000.0;
  double rear_spring_rate_n_per_m = 48000.0;
  double front_damper_bump = 3500.0;
  double rear_damper_bump = 3600.0;
  double front_damper_rebound = 5200.0;
  double rear_damper_rebound = 5400.0;
  double front_arb_stiffness = 18000.0;
  double rear_arb_stiffness = 16000.0;
  double front_ride_height_m = 0.16;
  double rear_ride_height_m = 0.17;

  // Performance Index (anchored to Data_Car.PerformanceIndex)
  int32_t stock_pi = 0;
  int32_t performance_index = 0;
  int32_t class_id = 0;

  // Raw numeric table values ("TableName.ColumnName") and curves ("torque", "lat0", "lat1", "long0", "long1")
  std::map<std::string, double> values;
  std::map<std::string, std::vector<double>> curves;

  bool has_value(const std::string& key) const { return values.count(key) != 0; }
  double get_value(const std::string& key, double fallback = 0.0) const {
    auto it = values.find(key);
    return it == values.end() ? fallback : it->second;
  }
  const std::vector<double>* curve(const std::string& name) const {
    auto it = curves.find(name);
    return it == curves.end() ? nullptr : &it->second;
  }
  std::vector<double> forward_gear_ratios() const {
    std::vector<double> out;
    const int count = (num_gears < 1) ? 0 : (num_gears > 8 ? 8 : num_gears);
    out.reserve(static_cast<size_t>(count));
    for (int i = 1; i <= count; ++i) {
      if (gear_ratios[static_cast<size_t>(i)] > 0.0) out.push_back(gear_ratios[static_cast<size_t>(i)]);
    }
    return out;
  }
  CatalogCarPhysics to_summary() const {
    CatalogCarPhysics p;
    p.car_id = car_id;
    p.mass_kg = curb_mass_kg;
    p.weight_dist_front = weight_dist_front;
    p.drive_type = drivetrain_layout;
    p.peak_power_kw = peak_power_kw;
    p.peak_torque_nm = peak_torque_nm;
    p.idle_rpm = idle_rpm;
    p.redline_rpm = redline_rpm;
    p.rev_limit_rpm = rev_limit_rpm;
    p.num_gears = num_gears;
    p.final_drive = final_drive;
    p.gear_ratios = forward_gear_ratios();
    p.drag_coeff = drag_cd;
    p.frontal_area_m2 = frontal_area_m2;
    p.front_downforce_n = front_downforce_n;
    p.rear_downforce_n = rear_downforce_n;
    p.offroad_power_scale = offroad_power_scale;
    p.offroad_front_grip_scale = offroad_grip_scale;
    p.offroad_rear_grip_scale = offroad_grip_scale;
    p.tyre_grip_scale = tire_grip_scale;
    p.loaded_from_db = loaded_from_db;
    return p;
  }
};

struct CatalogUpgradeOption {
  UpgradeCategory category = UpgradeCategory::kEngine;
  int32_t level = 0;  // 0=Stock, 1=Street, 2=Sport, 3=Race, 4=Rally, or swap ID
  int64_t part_id = 0;
  std::string table_name;
  std::string label;
  int32_t price_cr = 0;
  double mass_delta_kg = 0.0;
  double power_scale = 1.0;
  double torque_scale = 1.0;
  double grip_scale = 1.0;
  double brake_scale = 1.0;
  double downforce_delta_n = 0.0;
  std::optional<int32_t> drivetrain_override;  // 0=FWD, 1=RWD, 2=AWD
  std::optional<int64_t> swap_engine_id;
  std::optional<int32_t> aspiration_override;  // AspirationSwapKind value (1..6)
  int32_t pi_delta = 0;
  bool is_stock = false;
  bool from_db = false;
};

struct CatalogCarUpgrades {
  int64_t car_id = 0;
  std::string media_name;
  int32_t stock_pi = 0;
  std::vector<CatalogUpgradeOption> options;

  std::vector<CatalogUpgradeOption> options_for(UpgradeCategory category) const {
    std::vector<CatalogUpgradeOption> out;
    for (const auto& opt : options) {
      if (opt.category == category) out.push_back(opt);
    }
    return out;
  }
};

struct CatalogTrack {
  int64_t id = 0;
  std::string display_name;
  std::string short_name;
  std::string media_name;
  int32_t ribbon_index = 0;
  int32_t reverse_index = -1;
  double length_meters = 0.0;
  bool active = true;
  bool is_homespace = false;
  bool is_reverse = false;
};

struct CatalogEvent {
  int64_t id = 0;
  std::string name;
  int32_t level = 0;
  int32_t career_type_id = 0;
  int32_t number_of_races = 1;
  int32_t number_of_drivers = 8;
  int32_t cash_prize = 0;
  int32_t target_class = 0;
  bool is_dlc = false;
  shift::data::EventRestrictions restrictions;
};

struct CatalogSchemaInfo {
  std::string detected_profile = "unknown";  // "fh1", "fh2", "fm3", "fm4", "generic"
  size_t table_count = 0;
  bool has_road_trips = false;
  bool has_perks = false;
  bool has_digital_gauges = false;
  bool has_champ_series = false;
  bool has_event_buckets = false;
  size_t restriction_rows_total = 0;
  size_t restriction_rows_decoded = 0;
  std::vector<std::string> patches_applied;
};

// Title-agnostic read-only racing catalog interface (SQLite or non-SQLite).
class IRacingCatalog {
 public:
  virtual ~IRacingCatalog() = default;

  virtual const CatalogSchemaInfo& schema_info() const = 0;
  virtual const std::vector<CatalogMake>& makes() const = 0;
  virtual const std::vector<CatalogCar>& cars() const = 0;
  virtual const std::vector<CatalogTrack>& tracks() const = 0;
  virtual const std::vector<CatalogEvent>& events() const = 0;

  virtual const CatalogCar* find_car(int64_t id) const = 0;
  virtual const CatalogCar* find_car_by_media(std::string_view media_name) const = 0;
  virtual const CatalogMake* find_make(int64_t id) const = 0;
  virtual const CatalogTrack* find_track(int64_t id) const = 0;

  virtual CatalogCarPhysics query_car_physics(int64_t /*car_id*/) const { return {}; }
  virtual std::vector<CatalogPaintSwatch> query_car_oem_paints(int64_t /*car_id*/) const { return {}; }
  virtual bool query_car_physics_rows(int64_t /*car_id*/, const CatalogFittedParts& /*fitted*/,
                                      CatalogCarPhysicsRows& /*out*/, std::string* /*error*/ = nullptr) const {
    return false;
  }
  virtual bool query_car_physics_rows(std::string_view /*media_name*/, const CatalogFittedParts& /*fitted*/,
                                      CatalogCarPhysicsRows& /*out*/, std::string* /*error*/ = nullptr) const {
    return false;
  }
  virtual bool query_car_upgrades(int64_t /*car_id*/, CatalogCarUpgrades& /*out*/,
                                  std::string* /*error*/ = nullptr) const {
    return false;
  }
  virtual bool query_car_upgrades(std::string_view /*media_name*/, CatalogCarUpgrades& /*out*/,
                                  std::string* /*error*/ = nullptr) const {
    return false;
  }
};

// Schema-adaptive SQLite catalog for ForzaTech 360 & XB1 gamedb.slt files.
class ForzaSqliteCatalog final : public IRacingCatalog {
 public:
  ForzaSqliteCatalog();
  ~ForzaSqliteCatalog() override;
  ForzaSqliteCatalog(const ForzaSqliteCatalog&) = delete;
  ForzaSqliteCatalog& operator=(const ForzaSqliteCatalog&) = delete;

  // Opens a gamedb.slt into a private in-memory SQLite instance (read-only on disc).
  bool open_bytes(std::span<const uint8_t> db_bytes, std::string_view profile_hint = {},
                  std::string* error = nullptr);
  bool open_file(const std::filesystem::path& db_path, std::string_view profile_hint = {},
                 std::string* error = nullptr);

  // Opens layout.db_rel_path from VFS and refreshes canonical tables.
  bool load_from_vfs(const shift::vfs::VirtualFileSystem& vfs, const ft360::Forza360Layout& layout,
                     std::string* error = nullptr);

  // Applies an overlay *_merge.slt (INSERT OR REPLACE on shared tables/columns)
  // in memory, then refreshes canonical views if `auto_refresh` is true.
  bool apply_merge_sqlite(std::span<const uint8_t> merge_bytes, std::string_view origin_label,
                          std::string* error = nullptr, bool auto_refresh = true);

  // Applies a raw .sql patch script (FM3/FM4 Disc 2 & DLC) inside a transaction.
  bool apply_sql_patch(std::string_view sql_text, std::string_view origin_label, std::string* error = nullptr,
                       bool auto_refresh = true);

  // Re-reads canonical catalog structs from the current in-memory SQLite DB.
  bool refresh(std::string* error = nullptr);

  // Queries whether a table / column exists in the loaded database.
  bool has_table(std::string_view table_name) const;
  bool has_column(std::string_view table_name, std::string_view column_name) const;
  std::vector<std::string> table_names() const;

  const CatalogSchemaInfo& schema_info() const override { return schema_; }
  const std::vector<CatalogMake>& makes() const override { return makes_; }
  const std::vector<CatalogCar>& cars() const override { return cars_; }
  const std::vector<CatalogTrack>& tracks() const override { return tracks_; }
  const std::vector<CatalogEvent>& events() const override { return events_; }

  const CatalogCar* find_car(int64_t id) const override;
  const CatalogCar* find_car_by_media(std::string_view media_name) const override;
  const CatalogMake* find_make(int64_t id) const override;
  const CatalogTrack* find_track(int64_t id) const override;
  CatalogCarPhysics query_car_physics(int64_t car_id) const override;
  std::vector<CatalogPaintSwatch> query_car_oem_paints(int64_t car_id) const override;
  bool query_car_physics_rows(int64_t car_id, const CatalogFittedParts& fitted, CatalogCarPhysicsRows& out,
                              std::string* error = nullptr) const override;
  bool query_car_physics_rows(std::string_view media_name, const CatalogFittedParts& fitted, CatalogCarPhysicsRows& out,
                              std::string* error = nullptr) const override;
  bool query_car_upgrades(int64_t car_id, CatalogCarUpgrades& out, std::string* error = nullptr) const override;
  bool query_car_upgrades(std::string_view media_name, CatalogCarUpgrades& out,
                          std::string* error = nullptr) const override;

 private:
  struct SqliteState;
  std::unique_ptr<SqliteState> state_;
  std::string profile_hint_;
  CatalogSchemaInfo schema_;
  std::vector<CatalogMake> makes_;
  std::vector<CatalogCar> cars_;
  std::vector<CatalogTrack> tracks_;
  std::vector<CatalogEvent> events_;
  std::unordered_map<int64_t, size_t> car_by_id_;
  std::unordered_map<std::string, size_t> car_by_media_;
  std::unordered_map<int64_t, size_t> make_by_id_;
  std::unordered_map<int64_t, size_t> track_by_id_;
};

}  // namespace shift::catalog
