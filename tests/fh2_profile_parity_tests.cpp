// Active-mutation retail save round-trip, parity table loader, and UI4 scene
// registry unit tests for Forza Horizon 2 (Xbox 360, 4D530AA4).
#include <sqlite3.h>

#include <cmath>
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

#include "games/fh2/fh2_parity_tables.h"
#include "games/fh2/fh2_profile_export.h"
#include "games/fh2/fh2_ui4_registry.h"
#include "profile/profile.h"
#include "shift/vfs/vfs.h"

namespace {

namespace fs = std::filesystem;
using namespace shift::games::fh2;

int g_failed = 0;

void check(bool cond, const char* expr, int line) {
  if (!cond) {
    std::fprintf(stderr, "FAIL [line %d]: %s\n", line, expr);
    ++g_failed;
  }
}

#define CHECK(x) check((x), #x, __LINE__)

void test_active_save_mutation_roundtrip() {
  const fs::path tmp = fs::temp_directory_path() / "shift_fh2_profile_parity_test";
  std::error_code ec;
  fs::remove_all(tmp, ec);
  fs::create_directories(tmp / "seed", ec);
  fs::create_directories(tmp / "out", ec);

  // Build a realistic binary ForzaProfile.body + PlayerDatabase.sqlite seed.
  Fh2RetailProfileMirror seed{};
  seed.save.credits = 505551;
  seed.save.driver_xp = 341575;
  seed.save.driver_level = 35;
  seed.save.wristband_tier = 4;
  seed.save.skill_points = 12;
  seed.save.total_distance_m = 498661.0;
  seed.total_winnings = 420000;
  seed.num_races = 42;
  seed.num_podiums = 40;
  seed.top_speed_mps = 86.1033;
  seed.career_car_garage_id = 7;
  seed.last_used_garage_id = 7;
  seed.championships_completed = 9;
  seed.championship_trophies_won = 27;
  seed.unlocked_perks = {1, 2, 4, 8};
  seed.destination_visits = {{1, 3}, {2, 2}};
  seed.destination_event_set_unlocks = {10, 11};
  seed.road_trip_events = {{101, 5, 1, 0, 1, 1}};
  garage::Car r8{};
  r8.id = 7;
  r8.car_id = 2010;
  r8.performance_index = 0.9319;
  r8.class_id = 5;
  seed.save.garage.cars.push_back(r8);
  seed.save.garage.selected = 7;

  std::string err;
  CHECK(export_fh2_retail_profile(seed, tmp / "seed", {}, &err));

  // Import seed and apply active career progression mutations (credits, skill
  // token, distance driven, top speed, perk unlock, new car purchase, event win).
  Fh2RetailProfileMirror live{};
  CHECK(import_fh2_retail_profile(tmp / "seed", live, &err));
  CHECK(live.save.credits == 505551);
  CHECK(live.save.skill_points == 12);
  CHECK(live.unlocked_perks.size() == 4u);

  live.save.credits += 5000;
  live.save.driver_xp += 12500;
  live.save.driver_level += 1;
  live.save.skill_points += 1;
  live.save.total_distance_m += 14542.0;
  live.top_speed_mps = 87.4342;
  live.championships_completed += 1;
  live.unlocked_perks.push_back(12);
  live.road_trip_events.push_back({102, 5, 1, 1, 1, 0});
  garage::Car z4{};
  z4.id = 8;
  z4.car_id = 1234;
  z4.performance_index = 0.717;
  z4.class_id = 4;
  live.save.garage.cars.push_back(z4);

  CHECK(export_fh2_retail_profile(live, tmp / "out", tmp / "seed", &err));

  // Re-import exported binary ForzaProfile.body + PlayerDatabase.sqlite and verify every mutation.
  Fh2RetailProfileMirror verify{};
  CHECK(import_fh2_retail_profile(tmp / "out", verify, &err));
  CHECK(verify.save.credits == 510551);
  CHECK(verify.save.driver_xp == 354075);
  CHECK(verify.save.driver_level == 36);
  CHECK(verify.save.skill_points == 13);
  CHECK(std::fabs(verify.save.total_distance_m - 513203.0) < 1.5);
  CHECK(std::fabs(verify.top_speed_mps - 87.4342) < 1e-3);
  CHECK(verify.championships_completed == 10);
  CHECK(verify.unlocked_perks.size() == 5u);
  CHECK(verify.road_trip_events.size() == 2u);
  CHECK(verify.save.garage.cars.size() == 2u);

  fs::remove_all(tmp, ec);
}

void test_parity_tables_and_ui4_registry() {
  CHECK(Fh2ParityTables::single_player_string_tables().size() >= 45u);
  CHECK(Fh2ParityTables::single_player_ambient_fev_banks().size() >= 16u);
  CHECK(Fh2ParityTables::resolve_localized_vo_fev("VO_", "fr") == "media/audio/VO_FR.fev");
  CHECK(Fh2ParityTables::resolve_localized_vo_fev("TU1_VO_", "de") == "media/audio/TU1_VO_DE.fev");
  CHECK(Fh2ParityTables::resolve_localized_vo_fev("SatNav_", "mx") == "media/audio/SatNav_MX.fev");

  sqlite3* db = nullptr;
  CHECK(sqlite3_open_v2(":memory:", &db, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, nullptr) == SQLITE_OK);
  const char* ddl =
      "CREATE TABLE List_UpgradeDrivetrainTransmission("
      "Id INTEGER, DrivetrainID INTEGER, Level INTEGER, IsStock INTEGER, ManufacturerID INTEGER, "
      "MassDiff REAL, Price INTEGER, MomentInertia REAL, GearShiftTime REAL, FinalDriveRatio REAL, "
      "NumGears INTEGER, GearRatio0 REAL, GearRatio1 REAL, GearRatio2 REAL, GearRatio3 REAL, "
      "GearRatio4 REAL, GearRatio5 REAL, GearRatio6 REAL, GearRatio7 REAL, GearRatio8 REAL, CVTShiftTime REAL);"
      "INSERT INTO List_UpgradeDrivetrainTransmission VALUES "
      "(2085003, 2085, 3, 0, 1, -12.0, 13300, 0.05, 0.08, 3.89, 7, -3.1, 3.4, 2.2, 1.6, 1.2, 0.96, 0.78, 0.64, 0, 0);"
      "CREATE TABLE BarnfindCars(Ordinal INTEGER); INSERT INTO BarnfindCars VALUES (1);"
      "CREATE TABLE RoadTripEventTypes(Id INTEGER, Name TEXT); INSERT INTO RoadTripEventTypes VALUES (1, 'Circuit');";
  CHECK(sqlite3_exec(db, ddl, nullptr, nullptr, nullptr) == SQLITE_OK);

  shift::vfs::VirtualFileSystem vfs;
  Fh2ParityTables tables;
  CHECK(tables.load(vfs, db, "EN"));
  CHECK(tables.summary().db_tables_queried >= 3u);
  const auto* tr = tables.find_transmission_upgrade(2085003);
  CHECK(tr != nullptr && tr->num_gears == 7 && std::fabs(tr->final_drive_ratio - 3.89) < 1e-4);
  sqlite3_close(db);

  Fh2Ui4SceneRegistry reg;
  (void)reg.index(vfs);
  CHECK(reg.registered_count() == 47u);
  CHECK(reg.find("Anth_Roadtrip_Dest_Select") != nullptr);
  CHECK(reg.find("h_barn_find_hud") != nullptr);
  CHECK(reg.find("968_TELEMETRY") != nullptr);
}

}  // namespace

int main() {
  test_active_save_mutation_roundtrip();
  test_parity_tables_and_ui4_registry();
  if (g_failed == 0) {
    std::printf("fh2_profile_parity_tests: ALL PASSED\n");
    return 0;
  }
  std::fprintf(stderr, "fh2_profile_parity_tests: %d FAILED\n", g_failed);
  return 1;
}
