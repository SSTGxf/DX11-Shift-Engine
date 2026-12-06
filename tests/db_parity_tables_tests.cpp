// Synthetic SQLite unit tests for `fh1data/db_parity_tables.h` covering all 7
// FH1 parity DB tables (base + TU/DLC merge overlays) and the 4 single-player
// `.str` lookup helpers (`carchallengeprogress`, `gameoptionpresets`,
// `titleupdate2`, `upgradecar`).
#include <sqlite3.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include "fh1data/db_parity_tables.h"

namespace {

int g_failures = 0;

void check(bool cond, const char* what) {
  if (!cond) {
    std::fprintf(stderr, "FAIL: %s\n", what);
    ++g_failures;
  }
}

bool near(float a, float b, float eps = 1e-4f) {
  return std::fabs(a - b) <= eps;
}

struct DbDeleter {
  void operator()(sqlite3* db) const {
    if (db) sqlite3_close(db);
  }
};
using UniqueDb = std::unique_ptr<sqlite3, DbDeleter>;

bool exec_sql(sqlite3* db, const char* sql) {
  char* err = nullptr;
  const int rc = sqlite3_exec(db, sql, nullptr, nullptr, &err);
  if (rc != SQLITE_OK) {
    std::fprintf(stderr, "SQLite error: %s\n", err ? err : sqlite3_errmsg(db));
    sqlite3_free(err);
    return false;
  }
  return true;
}

std::u16string ascii_to_u16(std::string_view s) {
  std::u16string out;
  out.reserve(s.size());
  for (char c : s) out.push_back(static_cast<char16_t>(static_cast<unsigned char>(c)));
  return out;
}

void put_sorted_entries(fh1::StringTables& tables, std::string_view table_name,
                        std::vector<std::pair<uint16_t, std::string_view>> entries) {
  std::sort(entries.begin(), entries.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
  fh1::StringTable t;
  t.keys.reserve(entries.size());
  t.text.reserve(entries.size());
  for (const auto& [key, val] : entries) {
    t.keys.push_back(key);
    t.text.push_back(ascii_to_u16(val));
  }
  tables.put(table_name, std::move(t));
}

bool create_base_db(const std::filesystem::path& path) {
  sqlite3* raw = nullptr;
  const auto u8 = path.u8string();
  const std::string utf8(reinterpret_cast<const char*>(u8.data()), u8.size());
  if (sqlite3_open(utf8.c_str(), &raw) != SQLITE_OK) return false;
  UniqueDb db(raw);

  static constexpr const char* kSchemaAndData = R"SQL(
    CREATE TABLE Environments (
      Id INTEGER, Location TEXT, ImagePath TEXT, MediaName TEXT, DisplayName TEXT,
      ShortDisplayName TEXT, ThumbImageName TEXT, Description TEXT,
      CountryId INT, ShowOnMap INT, MapX REAL, MapY REAL
    );
    INSERT INTO Environments VALUES
      (34, '_&1001', 'ui/env/colorado.dds', 'Colorado', '_&1002', '_&1003',
       'ColoradoThumb', '_&1004', 10, 1, 12.5, -45.25),
      (35, '_&2001', 'ui/env/rally.dds', 'ColoradoRally', '_&2002', '_&2003',
       'RallyThumb', '_&2004', 10, 0, 1.0, 2.0);

    CREATE TABLE List_ColorClass (ColorClassId INTEGER, ColorClass TEXT, UIColor INT);
    INSERT INTO List_ColorClass VALUES
      (1, 'Black', -16777216),
      (3, 'Blue', -16764673);

    CREATE TABLE List_ColorFinish (ColorFinishID INTEGER, ColorFinish TEXT);
    INSERT INTO List_ColorFinish VALUES
      (0, 'Normal'),
      (1, 'Metallic'),
      (2, 'CarbonFiber');

    CREATE TABLE List_UpgradeDrivetrainTransmission (
      Id INTEGER, DrivetrainID INT, Level INT, IsStock INT, ManufacturerID INT,
      MassDiff REAL, Price INT, MomentInertia REAL, GearShiftTime REAL,
      FinalDriveRatio REAL, NumGears INT,
      GearRatio0 REAL, GearRatio1 REAL, GearRatio2 REAL, GearRatio3 REAL,
      GearRatio4 REAL, GearRatio5 REAL, GearRatio6 REAL, GearRatio7 REAL,
      GearRatio8 REAL, CVTShiftTime REAL
    );
    INSERT INTO List_UpgradeDrivetrainTransmission VALUES
      (3000, 3, 1, 1, 0, 0.0, 0, 0.0116, 0.16, 3.4, 6,
       -3.218, 2.935, 1.975, 1.45, 1.17, 1.0, -1.0, -1.0, -1.0, -1.0),
      (3003, 3, 3, 0, 0, -2.249, 9400, 0.0093, 0.05, 3.3, 7,
       -3.218, 2.89, 1.99, 1.51, 1.2, 1.0, 0.85, -1.0, -1.0, -1.0);

    CREATE TABLE List_UpgradeSpringDamper (
      Id INTEGER, Ordinal INT, Level INT, ManufacturerID INT, MassDiff REAL,
      DragScale REAL, WindInstabilityScale REAL, Price INT, IsStock INT,
      SuspensionDamageModDefID INT, TiresDamageModDefID INT,
      FrontSpringDamperPhysicsID INT, RearSpringDamperPhysicsID INT
    );
    INSERT INTO List_UpgradeSpringDamper VALUES
      (249000, 249, 0, 0, 0.0, 1.0, 1.0, 0, 1, 9, 8, 249000, 249100),
      (249003, 249, 3, 142, -2.0241, 1.0, 1.0, 9400, 0, 9, 8, 249003, 249103);

    CREATE TABLE MultiStageSeriesEvents (Id INTEGER, EventId INT);
    INSERT INTO MultiStageSeriesEvents VALUES (1, 275), (4, 272);

    CREATE TABLE MultiStageSeriesRaces (
      Id INTEGER, MultiStageSeriesEventId INT, StageIndex INT, EventId INT
    );
    INSERT INTO MultiStageSeriesRaces VALUES
      (1, 4, 2, 248),
      (2, 4, 1, 247),
      (3, 4, 3, 249),
      (4, 1, 1, 260);
  )SQL";
  return exec_sql(db.get(), kSchemaAndData);
}

bool create_dlc_merge_db(const std::filesystem::path& path) {
  sqlite3* raw = nullptr;
  const auto u8 = path.u8string();
  const std::string utf8(reinterpret_cast<const char*>(u8.data()), u8.size());
  if (sqlite3_open(utf8.c_str(), &raw) != SQLITE_OK) return false;
  UniqueDb db(raw);

  // Partial DLC merge DB (only contains a subset of tables, like rally/patch merge .slt).
  static constexpr const char* kMergeSql = R"SQL(
    CREATE TABLE List_UpgradeDrivetrainTransmission (
      Id INTEGER, DrivetrainID INT, Level INT, IsStock INT, ManufacturerID INT,
      MassDiff REAL, Price INT, MomentInertia REAL, GearShiftTime REAL,
      FinalDriveRatio REAL, NumGears INT,
      GearRatio0 REAL, GearRatio1 REAL, GearRatio2 REAL, GearRatio3 REAL,
      GearRatio4 REAL, GearRatio5 REAL, GearRatio6 REAL, GearRatio7 REAL,
      GearRatio8 REAL, CVTShiftTime REAL
    );
    INSERT INTO List_UpgradeDrivetrainTransmission VALUES
      (3003, 3, 3, 0, 99, -2.5, 9800, 0.0090, 0.04, 3.55, 7,
       -3.218, 2.89, 1.99, 1.51, 1.2, 1.0, 0.82, -1.0, -1.0, -1.0),
      (10000, 10, 1, 1, 0, 0.0, 0, 0.0116, 0.16, 3.909, 7,
       -2.384, 3.153, 2.176, 1.565, 1.185, 0.935, 0.757, -1.0, -1.0, -1.0);

    CREATE TABLE MultiStageSeriesRaces (
      Id INTEGER, MultiStageSeriesEventId INT, StageIndex INT, EventId INT
    );
    INSERT INTO MultiStageSeriesRaces VALUES (5, 4, 4, 250);
  )SQL";
  return exec_sql(db.get(), kMergeSql);
}

void test_sqlite_tables() {
  const std::filesystem::path tmp_dir = std::filesystem::temp_directory_path() / "shift_db_parity_tables_test";
  std::error_code ec;
  std::filesystem::remove_all(tmp_dir, ec);
  std::filesystem::create_directories(tmp_dir, ec);

  const auto base_path = tmp_dir / "gamedb.slt";
  const auto merge_path = tmp_dir / "rally_merge.slt";
  check(create_base_db(base_path), "create synthetic base gamedb.slt");
  check(create_dlc_merge_db(merge_path), "create synthetic DLC merge .slt");

  fh1::DbParityTables base_tables;
  std::string err;
  check(fh1::load_db_parity_tables_from_file(base_path, base_tables, &err), "load base gamedb.slt");
  check(base_tables.environments.size() == 2, "Environments row count");
  if (const auto* env = fh1::find_environment_by_id(base_tables, 34)) {
    check(env->media_name == "Colorado", "Environments.MediaName");
    check(env->show_on_map, "Environments.ShowOnMap");
    check(near(env->map_x, 12.5f) && near(env->map_y, -45.25f), "Environments.MapX/MapY");
    check(env->country_id == 10, "Environments.CountryId");
  } else {
    check(false, "find_environment_by_id(34)");
  }

  check(base_tables.color_classes.size() == 2, "List_ColorClass row count");
  if (const auto* cc = fh1::find_color_class_by_id(base_tables, 1)) {
    check(cc->color_class == "Black" && cc->ui_color == -16777216, "List_ColorClass fields");
  } else {
    check(false, "find_color_class_by_id(1)");
  }

  check(base_tables.color_finishes.size() == 3, "List_ColorFinish row count");
  if (const auto* cf = fh1::find_color_finish_by_id(base_tables, 2)) {
    check(cf->color_finish == "CarbonFiber", "List_ColorFinish fields");
  } else {
    check(false, "find_color_finish_by_id(2)");
  }

  check(base_tables.upgrade_transmissions.size() == 2, "List_UpgradeDrivetrainTransmission row count");
  check(base_tables.upgrade_transmissions[0].is_stock && base_tables.upgrade_transmissions[0].num_gears == 6,
        "Transmission stock fields");
  check(near(base_tables.upgrade_transmissions[0].gear_ratios[0], -3.218f), "Transmission GearRatio0");
  check(near(base_tables.upgrade_transmissions[1].gear_ratios[6], 0.85f), "Transmission GearRatio6");

  check(base_tables.upgrade_spring_dampers.size() == 2, "List_UpgradeSpringDamper row count");
  check(base_tables.upgrade_spring_dampers[1].ordinal == 249 &&
            base_tables.upgrade_spring_dampers[1].front_spring_damper_physics_id == 249003 &&
            base_tables.upgrade_spring_dampers[1].rear_spring_damper_physics_id == 249103,
        "SpringDamper fields");

  check(base_tables.multi_stage_series_events.size() == 2, "MultiStageSeriesEvents row count");
  check(base_tables.multi_stage_series_races.size() == 4, "MultiStageSeriesRaces row count");

  // Merged base + partial DLC merge DB (verifies missing tables are tolerated & PK overrides work).
  fh1::DbParityTables merged;
  check(fh1::load_db_parity_tables_merged({base_path, merge_path}, merged, &err), "load merged base+DLC");
  check(merged.environments.size() == 2, "merged Environments preserved");
  check(merged.upgrade_transmissions.size() == 3, "merged Transmission count (1 override + 1 insert)");
  check(merged.upgrade_transmissions[1].id == 3003 && merged.upgrade_transmissions[1].price == 9800 &&
            near(merged.upgrade_transmissions[1].final_drive_ratio, 3.55f),
        "merged Transmission PK override");
  check(merged.upgrade_transmissions[2].id == 10000 && merged.upgrade_transmissions[2].drivetrain_id == 10,
        "merged Transmission DLC insert");

  const auto stages = fh1::stages_for_series_event(merged, 4);
  check(stages.size() == 4, "MultiStageSeriesRaces stages count after merge");
  if (stages.size() == 4) {
    check(stages[0]->stage_index == 1 && stages[0]->event_id == 247, "stage 1 sorted");
    check(stages[1]->stage_index == 2 && stages[1]->event_id == 248, "stage 2 sorted");
    check(stages[2]->stage_index == 3 && stages[2]->event_id == 249, "stage 3 sorted");
    check(stages[3]->stage_index == 4 && stages[3]->event_id == 250, "stage 4 merged");
  }

  std::filesystem::remove_all(tmp_dir, ec);
}

void test_single_player_string_tables() {
  fh1::StringTables empty;
  check(fh1::resolve_yellow_wristband_progress_label(empty) == "Complete 3 Yellow Wristband Festival Events",
        "carchallengeprogress fallback");
  check(fh1::resolve_game_option_preset_labels(empty).rally == "RALLY", "gameoptionpresets fallback");
  check(fh1::resolve_upgrade_car_labels(empty).sell_part_title == "SELL PART", "upgradecar fallback");
  check(!fh1::resolve_missing_dlc_garage_warning(empty).empty(), "titleupdate2 fallback");

  fh1::StringTables localized;
  put_sorted_entries(localized, "carchallengeprogress.str",
                     {{fh1::string_hash("IDS_3YellowWristbandEvents"), "Terminez 3 epreuves Bracelet Jaune"}});
  put_sorted_entries(
      localized, "gameoptionpresets",
      {{fh1::string_hash("IDS_PresetRally"), "RALLYE"}, {fh1::string_hash("IDS_PresetStreetRace"), "COURSE DE RUE"}});
  put_sorted_entries(localized, "titleupdate2",
                     {{uint16_t{0x44E6u}, "Contenu DLC manquant dans votre garage."},
                      {fh1::string_hash("IDS_InvalidSharedCar"), "Voiture non synchronisee."}});
  put_sorted_entries(localized, "upgradecar",
                     {{fh1::string_hash("IDS_InstallPart_Title"), "INSTALLER"},
                      {fh1::string_hash("IDS_RALLY_TIRE_DESC"), "Pneus rallye speciaux!"}});

  check(fh1::resolve_yellow_wristband_progress_label(localized) == "Terminez 3 epreuves Bracelet Jaune",
        "carchallengeprogress localized");
  const auto presets = fh1::resolve_game_option_preset_labels(localized);
  check(presets.rally == "RALLYE" && presets.street_race == "COURSE DE RUE", "gameoptionpresets localized");
  check(fh1::resolve_missing_dlc_garage_warning(localized) == "Contenu DLC manquant dans votre garage.",
        "titleupdate2 hash 0x44E6 localized");
  check(fh1::resolve_title_update2_text(localized, "IDS_InvalidSharedCar", "fallback") == "Voiture non synchronisee.",
        "titleupdate2 IDS localized");
  const auto upg = fh1::resolve_upgrade_car_labels(localized);
  check(upg.install_title == "INSTALLER" && upg.rally_tires_desc == "Pneus rallye speciaux!", "upgradecar localized");
}

}  // namespace

int main() {
  test_sqlite_tables();
  test_single_player_string_tables();
  if (g_failures > 0) {
    std::fprintf(stderr, "db_parity_tables_tests FAILED (%d failures)\n", g_failures);
    return 1;
  }
  std::printf("db_parity_tables_tests PASSED\n");
  return 0;
}
