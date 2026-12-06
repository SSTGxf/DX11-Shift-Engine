#include "fh1data/db_parity_tables.h"

#include <sqlite3.h>

#include <algorithm>
#include <memory>
#include <unordered_map>

namespace fh1 {
namespace {

struct StmtDeleter {
  void operator()(sqlite3_stmt* stmt) const {
    if (stmt) sqlite3_finalize(stmt);
  }
};
using UniqueStmt = std::unique_ptr<sqlite3_stmt, StmtDeleter>;

struct DbDeleter {
  void operator()(sqlite3* db) const {
    if (db) sqlite3_close(db);
  }
};
using UniqueDb = std::unique_ptr<sqlite3, DbDeleter>;

bool fail(std::string* error, std::string_view msg) {
  if (error) *error = std::string(msg);
  return false;
}

std::string col_text(sqlite3_stmt* stmt, int col) {
  const unsigned char* raw = sqlite3_column_text(stmt, col);
  return raw ? reinterpret_cast<const char*>(raw) : std::string{};
}

bool table_exists(sqlite3* db, const char* table_name, std::string* error) {
  static constexpr const char* kSql = "SELECT 1 FROM sqlite_master WHERE type = 'table' AND name = ?1 LIMIT 1";
  sqlite3_stmt* raw = nullptr;
  if (sqlite3_prepare_v2(db, kSql, -1, &raw, nullptr) != SQLITE_OK) {
    return fail(error, sqlite3_errmsg(db));
  }
  UniqueStmt stmt(raw);
  sqlite3_bind_text(stmt.get(), 1, table_name, -1, SQLITE_STATIC);
  return sqlite3_step(stmt.get()) == SQLITE_ROW;
}

bool prepare_query(sqlite3* db, const char* sql, UniqueStmt& out, std::string* error) {
  sqlite3_stmt* raw = nullptr;
  if (sqlite3_prepare_v2(db, sql, -1, &raw, nullptr) != SQLITE_OK) {
    return fail(error, sqlite3_errmsg(db));
  }
  out.reset(raw);
  return true;
}

template <typename Row, typename KeyFn>
void merge_by_key(std::vector<Row>& dst, const std::vector<Row>& src, KeyFn key_fn) {
  if (src.empty()) return;
  std::unordered_map<int32_t, size_t> index;
  index.reserve(dst.size() + src.size());
  for (size_t i = 0; i < dst.size(); ++i) index[key_fn(dst[i])] = i;
  for (const Row& row : src) {
    const int32_t key = key_fn(row);
    auto it = index.find(key);
    if (it != index.end()) {
      dst[it->second] = row;
    } else {
      index[key] = dst.size();
      dst.push_back(row);
    }
  }
}

std::string resolve_or_fallback(const StringTables& tables, std::string_view table_name, std::string_view key_id,
                                std::string_view fallback) {
  if (auto resolved = tables.resolve_by_id(table_name, key_id)) return *resolved;
  return std::string(fallback);
}

}  // namespace

void DbParityTables::merge_from(const DbParityTables& overlay) {
  merge_by_key(environments, overlay.environments, [](const EnvironmentRow& r) { return r.id; });
  merge_by_key(color_classes, overlay.color_classes, [](const ColorClassRow& r) { return r.color_class_id; });
  merge_by_key(color_finishes, overlay.color_finishes, [](const ColorFinishRow& r) { return r.color_finish_id; });
  merge_by_key(upgrade_transmissions, overlay.upgrade_transmissions,
               [](const UpgradeTransmissionRow& r) { return r.id; });
  merge_by_key(upgrade_spring_dampers, overlay.upgrade_spring_dampers,
               [](const UpgradeSpringDamperRow& r) { return r.id; });
  merge_by_key(multi_stage_series_events, overlay.multi_stage_series_events,
               [](const MultiStageSeriesEventRow& r) { return r.id; });
  merge_by_key(multi_stage_series_races, overlay.multi_stage_series_races,
               [](const MultiStageSeriesRaceRow& r) { return r.id; });
  car_specs.merge_from(overlay.car_specs);
  event_specs.merge_from(overlay.event_specs);
  upgrade_catalog.merge_from(overlay.upgrade_catalog);
  world_livery_catalog.merge_from(overlay.world_livery_catalog);
  new_profile_template.merge_from(overlay.new_profile_template);
}

bool load_environments(sqlite3* db, std::vector<EnvironmentRow>& out, std::string* error) {
  out.clear();
  if (!db) return fail(error, "null sqlite3 handle");
  if (!table_exists(db, "Environments", error)) return true;

  static constexpr const char* kSql =
      "SELECT Id, Location, ImagePath, MediaName, DisplayName, ShortDisplayName, "
      "ThumbImageName, Description, CountryId, ShowOnMap, MapX, MapY "
      "FROM Environments ORDER BY Id";
  UniqueStmt stmt;
  if (!prepare_query(db, kSql, stmt, error)) return false;

  int rc = SQLITE_OK;
  while ((rc = sqlite3_step(stmt.get())) == SQLITE_ROW) {
    EnvironmentRow row;
    row.id = sqlite3_column_int(stmt.get(), 0);
    row.location = col_text(stmt.get(), 1);
    row.image_path = col_text(stmt.get(), 2);
    row.media_name = col_text(stmt.get(), 3);
    row.display_name = col_text(stmt.get(), 4);
    row.short_display_name = col_text(stmt.get(), 5);
    row.thumb_image_name = col_text(stmt.get(), 6);
    row.description = col_text(stmt.get(), 7);
    row.country_id = sqlite3_column_int(stmt.get(), 8);
    row.show_on_map = sqlite3_column_int(stmt.get(), 9) != 0;
    row.map_x = static_cast<float>(sqlite3_column_double(stmt.get(), 10));
    row.map_y = static_cast<float>(sqlite3_column_double(stmt.get(), 11));
    out.push_back(std::move(row));
  }
  return rc == SQLITE_DONE ? true : fail(error, sqlite3_errmsg(db));
}

bool load_color_classes(sqlite3* db, std::vector<ColorClassRow>& out, std::string* error) {
  out.clear();
  if (!db) return fail(error, "null sqlite3 handle");
  if (!table_exists(db, "List_ColorClass", error)) return true;

  static constexpr const char* kSql =
      "SELECT ColorClassId, ColorClass, UIColor FROM List_ColorClass ORDER BY ColorClassId";
  UniqueStmt stmt;
  if (!prepare_query(db, kSql, stmt, error)) return false;

  int rc = SQLITE_OK;
  while ((rc = sqlite3_step(stmt.get())) == SQLITE_ROW) {
    ColorClassRow row;
    row.color_class_id = sqlite3_column_int(stmt.get(), 0);
    row.color_class = col_text(stmt.get(), 1);
    row.ui_color = sqlite3_column_int(stmt.get(), 2);
    out.push_back(std::move(row));
  }
  return rc == SQLITE_DONE ? true : fail(error, sqlite3_errmsg(db));
}

bool load_color_finishes(sqlite3* db, std::vector<ColorFinishRow>& out, std::string* error) {
  out.clear();
  if (!db) return fail(error, "null sqlite3 handle");
  if (!table_exists(db, "List_ColorFinish", error)) return true;

  static constexpr const char* kSql = "SELECT ColorFinishID, ColorFinish FROM List_ColorFinish ORDER BY ColorFinishID";
  UniqueStmt stmt;
  if (!prepare_query(db, kSql, stmt, error)) return false;

  int rc = SQLITE_OK;
  while ((rc = sqlite3_step(stmt.get())) == SQLITE_ROW) {
    ColorFinishRow row;
    row.color_finish_id = sqlite3_column_int(stmt.get(), 0);
    row.color_finish = col_text(stmt.get(), 1);
    out.push_back(std::move(row));
  }
  return rc == SQLITE_DONE ? true : fail(error, sqlite3_errmsg(db));
}

bool load_upgrade_transmissions(sqlite3* db, std::vector<UpgradeTransmissionRow>& out, std::string* error) {
  out.clear();
  if (!db) return fail(error, "null sqlite3 handle");
  if (!table_exists(db, "List_UpgradeDrivetrainTransmission", error)) return true;

  static constexpr const char* kSql =
      "SELECT Id, DrivetrainID, Level, IsStock, ManufacturerID, MassDiff, Price, "
      "MomentInertia, GearShiftTime, FinalDriveRatio, NumGears, "
      "GearRatio0, GearRatio1, GearRatio2, GearRatio3, GearRatio4, "
      "GearRatio5, GearRatio6, GearRatio7, GearRatio8, CVTShiftTime "
      "FROM List_UpgradeDrivetrainTransmission ORDER BY Id";
  UniqueStmt stmt;
  if (!prepare_query(db, kSql, stmt, error)) return false;

  int rc = SQLITE_OK;
  while ((rc = sqlite3_step(stmt.get())) == SQLITE_ROW) {
    UpgradeTransmissionRow row;
    row.id = sqlite3_column_int(stmt.get(), 0);
    row.drivetrain_id = sqlite3_column_int(stmt.get(), 1);
    row.level = sqlite3_column_int(stmt.get(), 2);
    row.is_stock = sqlite3_column_int(stmt.get(), 3) != 0;
    row.manufacturer_id = sqlite3_column_int(stmt.get(), 4);
    row.mass_diff = static_cast<float>(sqlite3_column_double(stmt.get(), 5));
    row.price = sqlite3_column_int(stmt.get(), 6);
    row.moment_inertia = static_cast<float>(sqlite3_column_double(stmt.get(), 7));
    row.gear_shift_time = static_cast<float>(sqlite3_column_double(stmt.get(), 8));
    row.final_drive_ratio = static_cast<float>(sqlite3_column_double(stmt.get(), 9));
    row.num_gears = sqlite3_column_int(stmt.get(), 10);
    for (int g = 0; g < 9; ++g) {
      row.gear_ratios[static_cast<size_t>(g)] = static_cast<float>(sqlite3_column_double(stmt.get(), 11 + g));
    }
    row.cvt_shift_time = static_cast<float>(sqlite3_column_double(stmt.get(), 20));
    out.push_back(row);
  }
  return rc == SQLITE_DONE ? true : fail(error, sqlite3_errmsg(db));
}

bool load_upgrade_spring_dampers(sqlite3* db, std::vector<UpgradeSpringDamperRow>& out, std::string* error) {
  out.clear();
  if (!db) return fail(error, "null sqlite3 handle");
  if (!table_exists(db, "List_UpgradeSpringDamper", error)) return true;

  static constexpr const char* kSql =
      "SELECT Id, Ordinal, Level, ManufacturerID, MassDiff, DragScale, "
      "WindInstabilityScale, Price, IsStock, SuspensionDamageModDefID, "
      "TiresDamageModDefID, FrontSpringDamperPhysicsID, RearSpringDamperPhysicsID "
      "FROM List_UpgradeSpringDamper ORDER BY Id";
  UniqueStmt stmt;
  if (!prepare_query(db, kSql, stmt, error)) return false;

  int rc = SQLITE_OK;
  while ((rc = sqlite3_step(stmt.get())) == SQLITE_ROW) {
    UpgradeSpringDamperRow row;
    row.id = sqlite3_column_int(stmt.get(), 0);
    row.ordinal = sqlite3_column_int(stmt.get(), 1);
    row.level = sqlite3_column_int(stmt.get(), 2);
    row.manufacturer_id = sqlite3_column_int(stmt.get(), 3);
    row.mass_diff = static_cast<float>(sqlite3_column_double(stmt.get(), 4));
    row.drag_scale = static_cast<float>(sqlite3_column_double(stmt.get(), 5));
    row.wind_instability_scale = static_cast<float>(sqlite3_column_double(stmt.get(), 6));
    row.price = sqlite3_column_int(stmt.get(), 7);
    row.is_stock = sqlite3_column_int(stmt.get(), 8) != 0;
    row.suspension_damage_mod_def_id = sqlite3_column_int(stmt.get(), 9);
    row.tires_damage_mod_def_id = sqlite3_column_int(stmt.get(), 10);
    row.front_spring_damper_physics_id = sqlite3_column_int(stmt.get(), 11);
    row.rear_spring_damper_physics_id = sqlite3_column_int(stmt.get(), 12);
    out.push_back(row);
  }
  return rc == SQLITE_DONE ? true : fail(error, sqlite3_errmsg(db));
}

bool load_multi_stage_series_events(sqlite3* db, std::vector<MultiStageSeriesEventRow>& out, std::string* error) {
  out.clear();
  if (!db) return fail(error, "null sqlite3 handle");
  if (!table_exists(db, "MultiStageSeriesEvents", error)) return true;

  static constexpr const char* kSql = "SELECT Id, EventId FROM MultiStageSeriesEvents ORDER BY Id";
  UniqueStmt stmt;
  if (!prepare_query(db, kSql, stmt, error)) return false;

  int rc = SQLITE_OK;
  while ((rc = sqlite3_step(stmt.get())) == SQLITE_ROW) {
    MultiStageSeriesEventRow row;
    row.id = sqlite3_column_int(stmt.get(), 0);
    row.event_id = sqlite3_column_int(stmt.get(), 1);
    out.push_back(row);
  }
  return rc == SQLITE_DONE ? true : fail(error, sqlite3_errmsg(db));
}

bool load_multi_stage_series_races(sqlite3* db, std::vector<MultiStageSeriesRaceRow>& out, std::string* error) {
  out.clear();
  if (!db) return fail(error, "null sqlite3 handle");
  if (!table_exists(db, "MultiStageSeriesRaces", error)) return true;

  static constexpr const char* kSql =
      "SELECT Id, MultiStageSeriesEventId, StageIndex, EventId "
      "FROM MultiStageSeriesRaces ORDER BY MultiStageSeriesEventId, StageIndex, Id";
  UniqueStmt stmt;
  if (!prepare_query(db, kSql, stmt, error)) return false;

  int rc = SQLITE_OK;
  while ((rc = sqlite3_step(stmt.get())) == SQLITE_ROW) {
    MultiStageSeriesRaceRow row;
    row.id = sqlite3_column_int(stmt.get(), 0);
    row.multi_stage_series_event_id = sqlite3_column_int(stmt.get(), 1);
    row.stage_index = sqlite3_column_int(stmt.get(), 2);
    row.event_id = sqlite3_column_int(stmt.get(), 3);
    out.push_back(row);
  }
  return rc == SQLITE_DONE ? true : fail(error, sqlite3_errmsg(db));
}

bool load_db_parity_tables(sqlite3* db, DbParityTables& out, std::string* error) {
  out = DbParityTables{};
  if (!load_environments(db, out.environments, error)) return false;
  if (!load_color_classes(db, out.color_classes, error)) return false;
  if (!load_color_finishes(db, out.color_finishes, error)) return false;
  if (!load_upgrade_transmissions(db, out.upgrade_transmissions, error)) return false;
  if (!load_upgrade_spring_dampers(db, out.upgrade_spring_dampers, error)) return false;
  if (!load_multi_stage_series_events(db, out.multi_stage_series_events, error)) return false;
  if (!load_multi_stage_series_races(db, out.multi_stage_series_races, error)) return false;
  if (!load_db_car_specs(db, out.car_specs, error)) return false;
  if (!load_db_event_specs(db, out.event_specs, error)) return false;
  if (!load_db_upgrade_catalog(db, out.upgrade_catalog, error)) return false;
  if (!load_db_world_livery_catalog(db, out.world_livery_catalog, error)) return false;
  if (!load_db_new_profile_template(db, out.new_profile_template, error)) return false;
  return true;
}

bool load_db_parity_tables_from_file(const std::filesystem::path& db_path, DbParityTables& out, std::string* error) {
  out = DbParityTables{};
  sqlite3* raw = nullptr;
  const auto u8 = db_path.u8string();
  const std::string utf8_path(reinterpret_cast<const char*>(u8.data()), u8.size());
  if (sqlite3_open_v2(utf8_path.c_str(), &raw, SQLITE_OPEN_READONLY, nullptr) != SQLITE_OK) {
    std::string msg = raw ? sqlite3_errmsg(raw) : "failed to open SQLite database";
    if (raw) sqlite3_close(raw);
    return fail(error, msg);
  }
  UniqueDb db(raw);
  return load_db_parity_tables(db.get(), out, error);
}

bool load_db_parity_tables_merged(const std::vector<std::filesystem::path>& db_paths, DbParityTables& out,
                                  std::string* error) {
  out = DbParityTables{};
  for (const auto& path : db_paths) {
    DbParityTables layer;
    if (!load_db_parity_tables_from_file(path, layer, error)) return false;
    out.merge_from(layer);
  }
  return true;
}

bool load_db_parity_tables_from_sql_script(std::string_view sql_script, DbParityTables& out, std::string* error) {
  out = DbParityTables{};
  sqlite3* raw = nullptr;
  if (sqlite3_open(":memory:", &raw) != SQLITE_OK) {
    std::string msg = raw ? sqlite3_errmsg(raw) : "failed to open in-memory SQLite database";
    if (raw) sqlite3_close(raw);
    return fail(error, msg);
  }
  UniqueDb db(raw);
  std::string script(sql_script);
  char* err_msg = nullptr;
  if (sqlite3_exec(db.get(), script.c_str(), nullptr, nullptr, &err_msg) != SQLITE_OK) {
    std::string msg = err_msg ? err_msg : sqlite3_errmsg(db.get());
    if (err_msg) sqlite3_free(err_msg);
    return fail(error, msg);
  }
  return load_db_parity_tables(db.get(), out, error);
}

const EnvironmentRow* find_environment_by_id(const DbParityTables& tables, int32_t id) {
  for (const auto& row : tables.environments) {
    if (row.id == id) return &row;
  }
  return nullptr;
}

const ColorClassRow* find_color_class_by_id(const DbParityTables& tables, int32_t color_class_id) {
  for (const auto& row : tables.color_classes) {
    if (row.color_class_id == color_class_id) return &row;
  }
  return nullptr;
}

const ColorFinishRow* find_color_finish_by_id(const DbParityTables& tables, int32_t color_finish_id) {
  for (const auto& row : tables.color_finishes) {
    if (row.color_finish_id == color_finish_id) return &row;
  }
  return nullptr;
}

std::vector<const MultiStageSeriesRaceRow*> stages_for_series_event(const DbParityTables& tables,
                                                                    int32_t multi_stage_series_event_id) {
  std::vector<const MultiStageSeriesRaceRow*> stages;
  for (const auto& row : tables.multi_stage_series_races) {
    if (row.multi_stage_series_event_id == multi_stage_series_event_id) {
      stages.push_back(&row);
    }
  }
  std::sort(stages.begin(), stages.end(), [](const MultiStageSeriesRaceRow* a, const MultiStageSeriesRaceRow* b) {
    return a->stage_index != b->stage_index ? a->stage_index < b->stage_index : a->id < b->id;
  });
  return stages;
}

std::string resolve_car_challenge_progress(const StringTables& tables, std::string_view key_id,
                                           std::string_view fallback) {
  return resolve_or_fallback(tables, "carchallengeprogress", key_id, fallback);
}

std::string resolve_game_option_preset(const StringTables& tables, std::string_view key_id, std::string_view fallback) {
  return resolve_or_fallback(tables, "gameoptionpresets", key_id, fallback);
}

std::string resolve_title_update2_text(const StringTables& tables, std::string_view key_id, std::string_view fallback) {
  return resolve_or_fallback(tables, "titleupdate2", key_id, fallback);
}

std::string resolve_upgrade_car_text(const StringTables& tables, std::string_view key_id, std::string_view fallback) {
  return resolve_or_fallback(tables, "upgradecar", key_id, fallback);
}

std::string resolve_missing_dlc_garage_warning(const StringTables& tables) {
  static constexpr uint16_t kMissingDlcWarningHash = 0x44E6u;
  if (auto resolved = tables.resolve_by_key("titleupdate2", kMissingDlcWarningHash)) return *resolved;
  return "You have cars in your garage that are missing DLC content.";
}

std::string resolve_yellow_wristband_progress_label(const StringTables& tables) {
  return resolve_car_challenge_progress(tables, "IDS_3YellowWristbandEvents",
                                        "Complete 3 Yellow Wristband Festival Events");
}

UpgradeCarLabels resolve_upgrade_car_labels(const StringTables& tables) {
  UpgradeCarLabels labels;
  labels.install_title = resolve_upgrade_car_text(tables, "IDS_InstallPart_Title", "INSTALL");
  labels.buy_and_install_title = resolve_upgrade_car_text(tables, "IDS_BuyAndInstallPart_Title", "INSTALL");
  labels.sell_part_title = resolve_upgrade_car_text(tables, "IDS_SellPart_Title", "SELL PART");
  labels.power_format = resolve_upgrade_car_text(tables, "IDS_Power_Format", "power ({0} )");
  labels.torque_format = resolve_upgrade_car_text(tables, "IDS_Torque_Format", "torque ({0} )");
  labels.rpm_label = resolve_upgrade_car_text(tables, "IDS_RPM", "rpm (x1000)");
  labels.rally_tires_desc = resolve_upgrade_car_text(
      tables, "IDS_RALLY_TIRE_DESC", "A special tire compound optimized specifically for rally racing!");
  labels.rally_gears_desc = resolve_upgrade_car_text(tables, "IDS_RALLY_GEARS_DESC",
                                                     "A special transmission optimized specifically for rally racing!");
  labels.rally_shocks_desc = resolve_upgrade_car_text(
      tables, "IDS_RALLY_SHOCKS_DESC", "A special springs and dampers setup optimized specifically for rally racing!");
  return labels;
}

GameOptionPresetLabels resolve_game_option_preset_labels(const StringTables& tables) {
  GameOptionPresetLabels labels;
  labels.circuit_race = resolve_game_option_preset(tables, "IDS_PresetCircuitRace", "CIRCUIT RACE");
  labels.point_to_point = resolve_game_option_preset(tables, "IDS_PresetPointToPoint", "POINT-TO-POINT RACE");
  labels.street_race = resolve_game_option_preset(tables, "IDS_PresetStreetRace", "STREET RACE");
  labels.festival_race = resolve_game_option_preset(tables, "IDS_PresetFestivalRace", "FESTIVAL RACE");
  labels.rally = resolve_game_option_preset(tables, "IDS_PresetRally", "RALLY");
  labels.star_showdown = resolve_game_option_preset(tables, "IDS_PresetNemesisRace", "STAR SHOWDOWN");
  labels.free_roam = resolve_game_option_preset(tables, "IDS_PresetFreeRoam", "FREE ROAM");
  labels.exhibition = resolve_game_option_preset(tables, "IDS_PresetExhibition", "EXHIBITION RACE");
  labels.headline = resolve_game_option_preset(tables, "IDS_PresetHeadline", "HEADLINE RACE");
  return labels;
}

}  // namespace fh1
