// Active-mutation retail save round-trip, parity table loader, and UI4 scene
// registry unit tests for Forza Horizon 2 (Xbox 360, 4D530AA4).
#include <sqlite3.h>

#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "fh1data/pgeo_header.h"
#include "games/fh2/fh2_audio_master.h"
#include "games/fh2/fh2_parity_tables.h"
#include "games/fh2/fh2_profile_export.h"
#include "games/fh2/fh2_ui4_registry.h"
#include "games/fh2/fh2_xml_schemas.h"
#include "profile/profile.h"
#include "shift/vfs/vfs.h"
#include "world/world.h"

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
  seed.current_car_distance_m = 0.0;
  seed.time_driven_s = 15658;
  seed.current_car_time_driven_s = 0;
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
  live.current_car_distance_m += 69.0;
  live.time_driven_s += 5;
  live.current_car_time_driven_s += 5;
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
  CHECK(std::fabs(verify.current_car_distance_m - 69.0) < 1.5);
  CHECK(verify.time_driven_s == 15663);
  CHECK(verify.current_car_time_driven_s == 5);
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

void test_audio_master_bus() {
  const fs::path wav = fs::temp_directory_path() / "shift_fh2_audio_master_test.wav";
  std::error_code ec;
  fs::remove(wav, ec);

  // Synthesize a 0.5s stereo 48 kHz sine test WAV and run the FH2 mastering bus over it.
  const uint32_t sr = 48000u;
  const uint32_t n = sr / 2u;
  const uint32_t data_bytes = n * 4u;
  const uint32_t riff_sz = 36u + data_bytes;
  const uint16_t fmt = 1u, ch = 2u, align = 4u, bits = 16u;
  const uint32_t fmt_sz = 16u, byte_rate = sr * 4u;
  {
    std::ofstream ofs(wav, std::ios::binary | std::ios::trunc);
    ofs.write("RIFF", 4);
    ofs.write(reinterpret_cast<const char*>(&riff_sz), 4);
    ofs.write("WAVEfmt ", 8);
    ofs.write(reinterpret_cast<const char*>(&fmt_sz), 4);
    ofs.write(reinterpret_cast<const char*>(&fmt), 2);
    ofs.write(reinterpret_cast<const char*>(&ch), 2);
    ofs.write(reinterpret_cast<const char*>(&sr), 4);
    ofs.write(reinterpret_cast<const char*>(&byte_rate), 4);
    ofs.write(reinterpret_cast<const char*>(&align), 2);
    ofs.write(reinterpret_cast<const char*>(&bits), 2);
    ofs.write("data", 4);
    ofs.write(reinterpret_cast<const char*>(&data_bytes), 4);
    std::vector<int16_t> pcm(n * 2u, 0);
    for (uint32_t i = 0; i < n; ++i) {
      const int16_t s = static_cast<int16_t>(std::sin(2.0 * 3.14159265 * 220.0 * double(i) / double(sr)) * 8000.0);
      pcm[i * 2u] = s;
      pcm[i * 2u + 1u] = s;
    }
    ofs.write(reinterpret_cast<const char*>(pcm.data()), static_cast<std::streamsize>(pcm.size() * 2u));
  }
  std::vector<audio::LiveAudioTelemetry> frames(60u);
  for (size_t i = 0; i < frames.size(); ++i) {
    frames[i].throttle = (i < 30u) ? 0.0 : 1.0;
    frames[i].speed_mps = (i < 30u) ? 0.0 : 25.0;
  }
  std::string err;
  CHECK(apply_fh2_retail_master_wav(wav, frames, 1.0 / 120.0, &err));
  CHECK(fs::file_size(wav, ec) == 44u + data_bytes);
  fs::remove(wav, ec);
}

void test_xml_schemas_and_world_lod() {
  Fh2XmlSchemaRuntime rt;
  Fh2XmlCategoryStats st{};
  CHECK(rt.parse_xml_text(fh2_track_xml_spec(),
                          "<Track><AmbientColour numKeys=\"2\"/><AtmosphereTopColour numKeys=\"1\"/></Track>", st));
  CHECK(st.files_parsed == 1u && st.tags_matched >= 2u && st.attrs_matched >= 2u);

  Fh2XmlCategoryStats ui_st{};
  CHECK(rt.parse_xml_text(fh2_ui_xml_spec(),
                          "<MapRenderProfiles><LoadingGroup name=\"fh2\" order=\"1\"/></MapRenderProfiles>", ui_st));
  CHECK(ui_st.tags_matched >= 2u && ui_st.attrs_matched >= 2u);

  Fh2XmlCategoryStats cc_st{};
  CHECK(rt.parse_xml_text(fh2_carchallenges_xml_spec(), "<Challenge><NamedTransforms/></Challenge>", cc_st));
  CHECK(cc_st.tags_matched == 1u);

  world::WorldLodFilter lod;
  const std::array<float, 3> bmin{0.0f, 0.0f, 0.0f};
  const std::array<float, 3> bmax{10.0f, 10.0f, 10.0f};
  lod.add("sisteron_road", 0, bmin, bmax);
  CHECK(!lod.suppressed("sisteron_road", 0, bmin, bmax));
  CHECK(lod.suppressed("sisteron_road", 2, bmin, bmax));
}

void test_pgeo_header_layout() {
  std::vector<uint8_t> fh2_tile(0xD0u, 0u);
  fh2_tile[0x58] = 0x30u;  // non-zero long header flag
  fh2_tile[0x84] = 3u;     // 3 u16 route IDs at +0x86
  fh2_tile[0x86] = 0x09u;
  fh2_tile[0x87] = 0xA9u;  // 2473
  fh2_tile[0x88] = 0x00u;
  fh2_tile[0x89] = 0x00u;  // 0 (freeroam)
  fh2_tile[0x8A] = 0x09u;
  fh2_tile[0x8B] = 0xACu;  // 2476
  const char* name = "models_area_47";
  std::memcpy(&fh2_tile[0xAC], name, 14);
  size_t hsz = 0;
  bool has_rt = false;
  std::vector<uint8_t> routes;
  CHECK(fh1::parse_pgeo_header_layout(fh2_tile, 15u, hsz, has_rt, routes, true));
  CHECK(hsz == 0xACu);
  CHECK(has_rt);
  CHECK(routes.size() == 3u);
  CHECK(routes[0] == 255u && routes[1] == 0u && routes[2] == 255u);

  std::vector<uint8_t> fh1_tile(0xB0u, 0u);
  fh1_tile[0x58] = 0x01u;
  fh1_tile[0x84] = 2u;
  fh1_tile[0x85] = 0u;
  fh1_tile[0x86] = 12u;
  std::memcpy(&fh1_tile[0x98], "colorado_prop", 13);
  CHECK(fh1::parse_pgeo_header_layout(fh1_tile, 14u, hsz, has_rt, routes, true));
  CHECK(hsz == 0x98u);
  CHECK(has_rt && routes.size() == 2u && routes[0] == 0u && routes[1] == 12u);
}

void test_profile_display_metrics() {
  const fs::path tmp = fs::temp_directory_path() / "shift_fh2_display_metrics_test";
  std::error_code ec;
  fs::remove_all(tmp, ec);
  fs::create_directories(tmp, ec);

  profile::Body body{};
  profile::set_field_int(body.fields, "Main/Credits", 510551);
  profile::set_field_int(body.fields, "Main/XP", 341575);
  profile::set_field_int(body.fields, "Main/Level", 0);
  profile::set_field_int(body.fields, "Main/Wristband", 0);
  profile::set_field_int(body.fields, "Main/CareerCar", 7);
  profile::set_field_int(body.fields, "Main/ChampionshipsCompleted", 9);
  profile::set_field_int(body.fields, "CompareStats/CarChampionshipEventsWon", 33);
  profile::set_field_int(body.fields, "CompareStats/ShowcasesWon", 4);
  const auto body_bytes = profile::serialize_body(body);
  {
    std::ofstream ofs(tmp / "ForzaProfile.body", std::ios::binary | std::ios::trunc);
    ofs.write(reinterpret_cast<const char*>(body_bytes.data()), static_cast<std::streamsize>(body_bytes.size()));
  }
  sqlite3* db = nullptr;
  CHECK(sqlite3_open((tmp / "PlayerDatabase.sqlite").string().c_str(), &db) == SQLITE_OK);
  if (db) {
    const char* sql =
        "CREATE TABLE Career_Garage (Id INTEGER PRIMARY KEY, CarId INTEGER, PerformanceIndex REAL, ClassID INTEGER, "
        "DefaultManufacturerColorIndex INTEGER, CurbWeight REAL, SimPeakPower REAL, SimPeakTorque REAL, "
        "SimRedlineAngVel REAL, TireCompound INTEGER, Transmission INTEGER, Clutch INTEGER, "
        "OriginalOwner TEXT, Intake INTEGER, Exhaust INTEGER, Camshaft INTEGER, AspirationTypeId INTEGER);"
        "INSERT INTO Career_Garage VALUES (7, 2010, 0.931891441345, 5, 1, 14.5, 4200.0, 5.4, 911.0, 1002, 1003, 1002, "
        "'User', 1001, 1002, 1003, 2);"
        "CREATE TABLE PerkUnlock (UnlockId INTEGER);"
        "INSERT INTO PerkUnlock VALUES (1),(2),(3),(4);";
    CHECK(sqlite3_exec(db, sql, nullptr, nullptr, nullptr) == SQLITE_OK);
    sqlite3_close(db);
  }
  shift::games::fh2::Fh2RetailProfileMirror mirror{};
  std::string err;
  CHECK(shift::games::fh2::import_fh2_retail_profile(tmp, mirror, &err));
  CHECK(mirror.display_driver_level == 35);
  CHECK(mirror.display_wristband_tier == 4);
  CHECK(mirror.player_name == "User");
  CHECK(mirror.active_car_upgrades.valid);
  CHECK(mirror.active_car_upgrades.class_id == 5);
  CHECK(mirror.active_car_upgrades.display_pi == 956);
  CHECK(mirror.active_car_upgrades.intake_level == 1);
  CHECK(mirror.active_car_upgrades.exhaust_level == 2);
  CHECK(mirror.active_car_upgrades.camshaft_level == 3);
  CHECK(mirror.active_car_upgrades.aspiration_type_id == 2);
  CHECK(mirror.overall_completion_pct == 26);
  fs::remove_all(tmp, ec);
}

}  // namespace

int main() {
  test_active_save_mutation_roundtrip();
  test_parity_tables_and_ui4_registry();
  test_audio_master_bus();
  test_xml_schemas_and_world_lod();
  test_pgeo_header_layout();
  test_profile_display_metrics();
  if (g_failed == 0) {
    std::printf("fh2_profile_parity_tests: ALL PASSED\n");
    return 0;
  }
  std::fprintf(stderr, "fh2_profile_parity_tests: %d FAILED\n", g_failed);
  return 1;
}
