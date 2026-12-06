// SQLite loaders for FH1 gamedb.slt / TU4 / DLC merge parity tables
// (`Environments`, `List_ColorClass`, `List_ColorFinish`,
// `List_UpgradeDrivetrainTransmission`, `List_UpgradeSpringDamper`,
// `MultiStageSeriesEvents`, `MultiStageSeriesRaces`) and single-player `.str`
// string-table lookup helpers (`carchallengeprogress`, `gameoptionpresets`,
// `titleupdate2`, `upgradecar`).
#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

#include "fh1data/db_car_specs.h"
#include "fh1data/db_event_specs.h"
#include "fh1data/db_new_profile_template.h"
#include "fh1data/db_upgrade_catalog.h"
#include "fh1data/db_world_livery_catalog.h"
#include "fh1data/stringtables.h"

struct sqlite3;

namespace fh1 {

struct EnvironmentRow {
  int32_t id = 0;
  std::string location;
  std::string image_path;
  std::string media_name;
  std::string display_name;
  std::string short_display_name;
  std::string thumb_image_name;
  std::string description;
  int32_t country_id = 0;
  bool show_on_map = false;
  float map_x = 0.0f;
  float map_y = 0.0f;
};

struct ColorClassRow {
  int32_t color_class_id = 0;
  std::string color_class;
  int32_t ui_color = 0;  // Packed ARGB color value from List_ColorClass.UIColor.
};

struct ColorFinishRow {
  int32_t color_finish_id = 0;
  std::string color_finish;
};

struct UpgradeTransmissionRow {
  int32_t id = 0;
  int32_t drivetrain_id = 0;
  int32_t level = 0;
  bool is_stock = false;
  int32_t manufacturer_id = 0;
  float mass_diff = 0.0f;
  int32_t price = 0;
  float moment_inertia = 0.0f;
  float gear_shift_time = 0.0f;
  float final_drive_ratio = 0.0f;
  int32_t num_gears = 0;
  std::array<float, 9> gear_ratios{};  // GearRatio0 (reverse) .. GearRatio8.
  float cvt_shift_time = -1.0f;
};

struct UpgradeSpringDamperRow {
  int32_t id = 0;
  int32_t ordinal = 0;
  int32_t level = 0;
  int32_t manufacturer_id = 0;
  float mass_diff = 0.0f;
  float drag_scale = 1.0f;
  float wind_instability_scale = 1.0f;
  int32_t price = 0;
  bool is_stock = false;
  int32_t suspension_damage_mod_def_id = 0;
  int32_t tires_damage_mod_def_id = 0;
  int32_t front_spring_damper_physics_id = 0;
  int32_t rear_spring_damper_physics_id = 0;
};

struct MultiStageSeriesEventRow {
  int32_t id = 0;
  int32_t event_id = 0;
};

struct MultiStageSeriesRaceRow {
  int32_t id = 0;
  int32_t multi_stage_series_event_id = 0;
  int32_t stage_index = 0;
  int32_t event_id = 0;
};

struct DbParityTables {
  std::vector<EnvironmentRow> environments;
  std::vector<ColorClassRow> color_classes;
  std::vector<ColorFinishRow> color_finishes;
  std::vector<UpgradeTransmissionRow> upgrade_transmissions;
  std::vector<UpgradeSpringDamperRow> upgrade_spring_dampers;
  std::vector<MultiStageSeriesEventRow> multi_stage_series_events;
  std::vector<MultiStageSeriesRaceRow> multi_stage_series_races;
  DbCarSpecs car_specs;
  DbEventSpecs event_specs;
  DbUpgradeCatalog upgrade_catalog;
  DbWorldLiveryCatalog world_livery_catalog;
  DbNewProfileTemplate new_profile_template;

  // Merges overlay/TU/DLC rows by primary key (later entries replace matching IDs).
  void merge_from(const DbParityTables& overlay);
};

// Per-table SQLite loaders. When a table does not exist in a partial DLC/TU
// merge database (e.g. `1401000_merge.slt`), the loader succeeds with 0 rows.
bool load_environments(sqlite3* db, std::vector<EnvironmentRow>& out, std::string* error = nullptr);
bool load_color_classes(sqlite3* db, std::vector<ColorClassRow>& out, std::string* error = nullptr);
bool load_color_finishes(sqlite3* db, std::vector<ColorFinishRow>& out, std::string* error = nullptr);
bool load_upgrade_transmissions(sqlite3* db, std::vector<UpgradeTransmissionRow>& out, std::string* error = nullptr);
bool load_upgrade_spring_dampers(sqlite3* db, std::vector<UpgradeSpringDamperRow>& out, std::string* error = nullptr);
bool load_multi_stage_series_events(sqlite3* db, std::vector<MultiStageSeriesEventRow>& out,
                                    std::string* error = nullptr);
bool load_multi_stage_series_races(sqlite3* db, std::vector<MultiStageSeriesRaceRow>& out,
                                   std::string* error = nullptr);

// Loads all 7 parity tables from an already-open SQLite handle.
bool load_db_parity_tables(sqlite3* db, DbParityTables& out, std::string* error = nullptr);

// Opens `db_path` read-only and loads all present parity tables.
bool load_db_parity_tables_from_file(const std::filesystem::path& db_path, DbParityTables& out,
                                     std::string* error = nullptr);

// Loads base `gamedb.slt` followed by TU/DLC merge `.slt` files in priority order.
bool load_db_parity_tables_merged(const std::vector<std::filesystem::path>& db_paths, DbParityTables& out,
                                  std::string* error = nullptr);

// Creates a temporary in-memory SQLite DB from `sql_script` and runs `load_db_parity_tables`.
bool load_db_parity_tables_from_sql_script(std::string_view sql_script, DbParityTables& out,
                                           std::string* error = nullptr);

// Lookup helpers over loaded parity tables.
const EnvironmentRow* find_environment_by_id(const DbParityTables& tables, int32_t id);
const ColorClassRow* find_color_class_by_id(const DbParityTables& tables, int32_t color_class_id);
const ColorFinishRow* find_color_finish_by_id(const DbParityTables& tables, int32_t color_finish_id);
std::vector<const MultiStageSeriesRaceRow*> stages_for_series_event(const DbParityTables& tables,
                                                                    int32_t multi_stage_series_event_id);

// Single-player `.str` string-table helpers (`carchallengeprogress`,
// `gameoptionpresets`, `titleupdate2`, `upgradecar`).
struct UpgradeCarLabels {
  std::string install_title;
  std::string buy_and_install_title;
  std::string sell_part_title;
  std::string power_format;
  std::string torque_format;
  std::string rpm_label;
  std::string rally_tires_desc;
  std::string rally_gears_desc;
  std::string rally_shocks_desc;
};

struct GameOptionPresetLabels {
  std::string circuit_race;
  std::string point_to_point;
  std::string street_race;
  std::string festival_race;
  std::string rally;
  std::string star_showdown;
  std::string free_roam;
  std::string exhibition;
  std::string headline;
};

std::string resolve_car_challenge_progress(const StringTables& tables, std::string_view key_id,
                                           std::string_view fallback);
std::string resolve_game_option_preset(const StringTables& tables, std::string_view key_id, std::string_view fallback);
std::string resolve_title_update2_text(const StringTables& tables, std::string_view key_id, std::string_view fallback);
std::string resolve_upgrade_car_text(const StringTables& tables, std::string_view key_id, std::string_view fallback);

// Resolves the TU2 missing-DLC garage car warning (hash 0x44E6 in `titleupdate2.str`).
std::string resolve_missing_dlc_garage_warning(const StringTables& tables);
// Resolves the Yellow Wristband progression text from `carchallengeprogress.str`.
std::string resolve_yellow_wristband_progress_label(const StringTables& tables);
// Resolves core single-player upgrade shop & rally-part labels from `upgradecar.str`.
UpgradeCarLabels resolve_upgrade_car_labels(const StringTables& tables);
// Resolves single-player race mode preset labels from `gameoptionpresets.str`.
GameOptionPresetLabels resolve_game_option_preset_labels(const StringTables& tables);

}  // namespace fh1
