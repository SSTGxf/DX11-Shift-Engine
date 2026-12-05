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
#include <memory>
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
