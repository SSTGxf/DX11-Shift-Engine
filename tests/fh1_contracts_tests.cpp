// Behavioral contract verification tests for FH1 subsystems:
// - audio.world_acoustics & fh1_bank_catalog (regional AMB_*.fev, Horns.fev, VO_EN.fev)
// - audio.engine_mixer (AudioEngine init_ui_music, offline render & VO ducking)
// - camera.drive_chase_cockpit (DriveCamera::set_car & all 5 driving modes)
// - camera.cutscene_anark (Cutscene::cam_at, Catmull-Rom sampling & world transform)
// - sky.lighting_model (Dynamic24hSkyModel::evaluate across 24h cycle)
// - physics.tyre_curves (TyreCurves::blend & slip-curve response)
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "audio/audio_engine.h"
#include "audio/fh1_bank_catalog.h"
#include "audio/vo_player.h"
#include "audio/world_acoustics.h"
#include "cutscene/cutscene.h"
#include "drive/cameras.h"
#include "drive/vehicle.h"
#include "fh1data/car_recording.h"
#include "fh1data/db_parity_tables.h"
#include "fh1data/ui_overlay.h"
#include "world/sky_lighting.h"

namespace {

int g_failures = 0;

void check(bool cond, const char* msg) {
  if (!cond) {
    std::fprintf(stderr, "FAIL: %s\n", msg);
    ++g_failures;
  }
}

void test_fh1_bank_catalog_and_acoustics() {
  const auto fevs = audio::fh1_ambience_fev_names();
  check(fevs.size() == 13, "fh1_ambience_fev_names exposes all 13 Colorado/ColoradoDirt ambience banks");

  const char* required_regions[] = {
      "AMB_Festival.fev", "AMB_Foothills.fev", "AMB_Main_Town.fev", "AMB_Mountains.fev",
      "AMB_Plains.fev",   "AMB_Red_Rock.fev",  "AMB_Redstone.fev",  "AMB_Reservoir.fev",
  };
  for (const char* name : required_regions) {
    const bool present =
        std::any_of(fevs.begin(), fevs.end(), [name](const char* f) { return std::string(f) == name; });
    check(present, name);
  }

  check(audio::fh1_ambience_fev_priority("amb_quads.fev") < audio::fh1_ambience_fev_priority("AMB_Default.fev"),
        "AMB_Quads sorts ahead of AMB_Default");
  check(audio::fh1_ambience_fev_priority("AMB_Festival.fev") < audio::fh1_ambience_fev_priority("AMB_Reservoir.fev"),
        "AMB_Festival sorts ahead of AMB_Reservoir");
  check(audio::fh1_ambience_fev_priority("AMB_Reservoir.fev") < audio::fh1_ambience_fev_priority("AMB_Unknown.fev"),
        "known regional bank sorts ahead of unknown bank");

  std::error_code ec;
  const auto tmp_dir = std::filesystem::temp_directory_path(ec) / "shift_fh1_contracts_vo_test";
  std::filesystem::remove_all(tmp_dir, ec);
  std::filesystem::create_directories(tmp_dir, ec);
  {
    std::ofstream out(tmp_dir / "VO_EN.fev", std::ios::binary);
    out << "FEV1";
  }
  const auto resolved_vo = audio::resolve_fh1_vo_fev(tmp_dir, "ZZ");
  check(resolved_vo.filename() == "VO_EN.fev", "resolve_fh1_vo_fev falls back to VO_EN.fev");
  std::filesystem::path bank_out;
  uint32_t sub_out = 99u;
  check(!audio::resolve_fh1_horn_sample(tmp_dir, 2, false, bank_out, sub_out),
        "resolve_fh1_horn_sample returns false cleanly when Horns.fev is absent");
  std::filesystem::remove_all(tmp_dir, ec);

  audio::WorldAcousticsData acoustics;
  check(!acoustics.load_configs(std::filesystem::path{}, nullptr),
        "WorldAcousticsData::load_configs rejects empty path cleanly");
}

void test_audio_engine_mixer() {
  audio::AudioEngine eng(48000);
  eng.init_ui_music(std::filesystem::path{});

  auto vo = std::make_unique<audio::VoPlayer>(48000, false);
  audio::PcmSample tone;
  tone.rate = 48000;
  tone.data.resize(4800, 0.25f);
  vo->set_clip("contract_vo", std::move(tone));
  eng.set_vo_player(std::move(vo));
  eng.trigger_vo("contract_vo");

  std::vector<float> stereo(512 * 2, 0.0f);
  eng.render_offline(stereo.data(), 512);
  bool all_finite = true;
  double energy = 0.0;
  for (float s : stereo) {
    if (!std::isfinite(s)) all_finite = false;
    energy += double(s) * double(s);
  }
  check(all_finite, "AudioEngine::render_offline outputs finite samples");
  check(energy > 0.01, "AudioEngine::render_offline routes active VO to master bus");
  check(eng.telemetry().vo_playing, "AudioEngine telemetry tracks active VO");
  eng.skip_vo();
  eng.render_offline(stereo.data(), 512);
  check(!eng.telemetry().vo_playing, "AudioEngine::skip_vo clears active VO");
}

void test_drive_cameras() {
  drive::DriveCamera cam;
  drive::CameraTuning tuning;
  tuning.chase[0].height = 0.25;
  tuning.chase[0].radius = 0.6;
  tuning.chase[0].height_min = 0.5;
  tuning.chase[0].height_max = 4.0;
  tuning.chase[0].fov = 48.5;
  tuning.chase[0].near_clip = 0.30;
  tuning.chase[1].height = 0.65;
  tuning.chase[1].radius = 1.0;
  tuning.chase[1].height_min = 0.5;
  tuning.chase[1].height_max = 4.5;
  tuning.chase[1].fov = 50.0;
  tuning.chase[1].near_clip = 0.30;
  cam.set_tuning(tuning);

  drive::CameraCar car;
  car.box_min = {-0.95, 0.15, -2.25};
  car.box_max = {0.95, 1.38, 2.25};
  car.com = {0.0, 0.52, 0.10};
  car.steering_wheel = {-0.36, 0.92, 0.35};
  car.has_cockpit_mesh = true;
  cam.set_car(car);

  drive::CameraInput in;
  in.speed = 25.0;
  in.contact = 1.0;
  in.wheel_ground_y = {0.0, 0.0, 0.0, 0.0};

  cam.set_mode(drive::CameraMode::kFollowLow);
  const auto low = cam.update(1.0, in);
  check(!low.interior, "kFollowLow is exterior");
  check(low.eye[2] < -2.0, "kFollowLow eye sits behind vehicle");
  check(low.eye[1] > car.box_max[1], "kFollowLow eye sits above roofline");
  check(low.fov_degrees > 30.0 && low.fov_degrees < 90.0 && low.near_clip > 0.05, "kFollowLow lens valid");

  cam.set_mode(drive::CameraMode::kFollowHigh);
  const auto high = cam.update(1.0, in);
  check(high.eye[1] > low.eye[1], "kFollowHigh sits higher than kFollowLow");

  cam.set_mode(drive::CameraMode::kCockpit);
  const auto cockpit = cam.update(1.0, in);
  check(cockpit.interior, "kCockpit enables interior rendering");

  cam.set_mode(drive::CameraMode::kHood);
  const auto hood = cam.update(1.0, in);
  check(!hood.interior && hood.eye[2] > low.eye[2], "kHood sits forward of chase cam");

  cam.set_mode(drive::CameraMode::kBumper);
  const auto bumper = cam.update(1.0, in);
  check(!bumper.interior && bumper.eye[2] > hood.eye[2], "kBumper sits ahead of hood cam");

  cam.set_look(3.14159265358979323846);
  const auto look_back = cam.update(1.0, in);
  check(look_back.forward[2] < -0.5, "look-back flips forward vector behind vehicle");
}

void test_cutscene_camera_tracks() {
  cutscene::Cutscene cs;
  cs.name = "contract_intro";
  cs.duration = 4.0;

  cutscene::Cam c0;
  c0.start = 0.0;
  c0.duration = 2.0;
  c0.keys.push_back({0.0, {0.0, 1.5, -5.0}, 0.0, 4.0, 0.0, 45.0});
  c0.keys.push_back({2.0, {2.0, 2.0, -3.0}, 15.0, 6.0, 0.0, 50.0});
  c0.fade_in.duration = 0.5;
  c0.fade_in.color = {0.0f, 0.0f, 0.0f, 1.0f};

  cutscene::Cam c1;
  c1.start = 2.0;
  c1.duration = 2.0;
  c1.keys.push_back({0.0, {-3.0, 1.8, 4.0}, 180.0, 5.0, 0.0, 40.0});
  c1.keys.push_back({2.0, {-1.0, 1.8, 6.0}, 180.0, 5.0, 0.0, 42.0});

  cs.cams.push_back(std::move(c0));
  cs.cams.push_back(std::move(c1));

  check(cs.cam_at(0.25) == 0, "Cutscene::cam_at selects first cut before boundary");
  check(cs.cam_at(2.0) == 1, "Cutscene::cam_at switches to second cut at boundary");
  check(cs.cam_at(3.9) == 1, "Cutscene::cam_at holds second cut through end");

  const auto s_mid = cutscene::sample(cs, 1.0);
  check(s_mid.cam_index == 0, "sample reports cut 0 at t=1.0");
  check(std::fabs(s_mid.pose.pos[0] - 1.0) < 1e-3 && std::fabs(s_mid.pose.fov - 47.5) < 1e-3,
        "sample interpolates position and FOV linearly for 2-key cut");
  const auto s_fade = cutscene::sample(cs, 0.25);
  check(s_fade.overlay.alpha > 0.1f && s_fade.overlay.alpha < 0.9f, "fade_in produces intermediate overlay alpha");

  const auto wcam = cutscene::to_world(s_mid.pose, cutscene::Frame{{10.0, 0.0, 20.0}, 0.0});
  const double flen = std::sqrt(wcam.forward[0] * wcam.forward[0] + wcam.forward[1] * wcam.forward[1] +
                                wcam.forward[2] * wcam.forward[2]);
  check(std::fabs(flen - 1.0) < 1e-5, "cutscene::to_world outputs unit forward direction");
}

void test_sky_lighting_model() {
  world::Dynamic24hSkyModel colorado_sky(false, nullptr, "Colorado");
  const float hours[] = {0.0f, 6.0f, 12.0f, 18.0f, 23.5f};
  for (float h : hours) {
    const auto s = colorado_sky.evaluate(h);
    const float slen = std::sqrt(s.sun_direction[0] * s.sun_direction[0] + s.sun_direction[1] * s.sun_direction[1] +
                                 s.sun_direction[2] * s.sun_direction[2]);
    check(std::isfinite(slen) && std::fabs(slen - 1.0f) < 1e-3f, "Dynamic24hSkyModel sun_direction is unit length");
    for (int c = 0; c < 3; ++c) {
      check(std::isfinite(s.sky_top_rgb[c]) && s.sky_top_rgb[c] >= 0.0f, "sky_top_rgb finite non-negative");
      check(std::isfinite(s.sun_rgb[c]) && s.sun_rgb[c] >= 0.0f, "sun_rgb finite non-negative");
    }
  }
  const auto noon = colorado_sky.evaluate(12.0f);
  const auto midnight = colorado_sky.evaluate(0.0f);
  const float noon_luma = noon.sun_rgb[0] + noon.sun_rgb[1] + noon.sun_rgb[2];
  const float night_luma = midnight.sun_rgb[0] + midnight.sun_rgb[1] + midnight.sun_rgb[2];
  check(noon.sun_direction[1] > midnight.sun_direction[1], "noon sun elevation exceeds midnight");
  check(noon_luma > night_luma, "noon sunlight radiance exceeds midnight");

  world::BakedTrackLightingModel baked;
  const auto b = baked.evaluate(12.0f);
  check(b.kind == world::SkyLightingKind::kBakedTrack, "BakedTrackLightingModel reports kBakedTrack kind");
}

void test_tyre_curves() {
  drive::TyreCurves tc;
  tc.light = drive::synthetic_curve(1.0, 0.12, 0.72);
  tc.heavy = drive::synthetic_curve(1.0, 0.16, 0.65);
  tc.light_load_kgf = 100.0;
  tc.heavy_load_kgf = 900.0;
  tc.load_clamp_kgf = 2000.0;

  check(std::fabs(tc.blend(50.0) - 0.0) < 1e-6, "TyreCurves::blend clamps low load to 0");
  check(std::fabs(tc.blend(500.0) - 0.5) < 1e-6, "TyreCurves::blend interpolates midpoint to 0.5");
  check(std::fabs(tc.blend(1500.0) - 1.0) < 1e-6, "TyreCurves::blend clamps high load to 1");

  const double v0 = tc.value(0.0, 500.0, 1.0);
  const double v_peak = tc.value(tc.peak_slip(500.0, 1.0), 500.0, 1.0);
  const double v_tail = tc.value(1.0, 500.0, 1.0);
  check(std::fabs(v0) < 1e-6, "TyreCurves::value is 0 at zero slip");
  check(v_peak > 0.95 && v_peak <= 1.01, "TyreCurves::value reaches peak friction");
  check(v_tail < v_peak && v_tail > 0.5, "TyreCurves::value decays smoothly into sliding tail");
}

void test_ui_xml_parsers() {
  static constexpr const char* kRespackXml =
      "<resource><package name=\"PaintshopInt\" useHeap=\"fixed\">"
      "<scene path=\"GAME:\\Media\\UI\\Scenes\\UI4\\508_C_LIV_VINYL_SELECT.bgf\"/>"
      "<texture path=\"T:ui/palette\"/><font path=\"A\" size=\"24\"/>"
      "</package></resource>";
  fh1::UiRespack respack;
  check(fh1::parse_ui_respack_xml(kRespackXml, respack), "parse_ui_respack_xml parses packages");
  check(respack.packages.size() == 1 && respack.packages[0].name == "PaintshopInt" &&
            respack.packages[0].use_heap == "fixed" && respack.packages[0].scenes.size() == 1 &&
            respack.packages[0].textures.size() == 1 && respack.packages[0].fonts.size() == 1 &&
            respack.packages[0].fonts[0].size == 24,
        "UiRespack preserves package scenes, textures, and fonts");

  static constexpr const char* kLoadingXml =
      "<LoadingDefinitions><LoadingGroup name=\"freeroam\" order=\"random\" tipcount=\"2\">"
      "<Tip layout=\"1\" displaytime=\"8\" title=\"Tips:T1\" message=\"Tips:M1\"/>"
      "</LoadingGroup></LoadingDefinitions>";
  fh1::UiLoadingDefs defs;
  check(fh1::parse_ui_loading_defs_xml(kLoadingXml, defs), "parse_ui_loading_defs_xml parses groups");
  check(defs.groups.size() == 1 && defs.groups[0].tip_count == 2 && defs.groups[0].tips.size() == 1 &&
            std::fabs(defs.groups[0].tips[0].display_time - 8.0f) < 1e-3f,
        "UiLoadingDefs preserves group order, tipcount, and tips");

  static constexpr const char* kMapXml =
      "<MapRenderProfiles><Profile name=\"fullscreen\">"
      "<animations><animation name=\"pulse\" loop=\"pingpong\" speed=\"1.5\">"
      "<frame advance=\"0.6\"><key type=\"alpha\" value=\"1\" ease=\"both\"/>"
      "<trigger type=\"audio\" value=\"Map_Reveal\"/></frame></animation></animations>"
      "<Group name=\"roads\"><Filter tag=\"road_type\" value=\"dirt\"/>"
      "<Symbolizer type=\"line_coloured\" sort_order=\"110\" wait_for_load=\"true\">"
      "<Atlas name=\"icons\" x=\"1\" y=\"2\" x_slots=\"8\" y_slots=\"4\"/>"
      "<Tiles horizontal=\"4\" vertical=\"4\" low_priority=\"true\"/>"
      "<VisibleRange min_distance=\"10\" max_distance=\"500\" min_fade_distance=\"5\" max_fade_distance=\"600\"/>"
      "<Clamping clamp=\"true\" clip=\"false\" rotate=\"true\"/>"
      "<ColourPrimary r=\"250\" g=\"0\" b=\"100\" a=\"255\"/>"
      "<ColourSecondary r=\"120\" g=\"120\" b=\"120\" a=\"200\"/>"
      "<Angle angle=\"45\"/><Size value=\"14\"/><SnapSize value=\"60\" pull=\"false\"/>"
      "<Offset x=\"1\" y=\"2\" z=\"3\"/><Mode value=\"world\"/><PlacementRatio value=\"0.5\"/>"
      "<Texture value=\"horizon/map/road.tga\"/></Symbolizer></Group></Profile></MapRenderProfiles>";
  std::vector<fh1::UiMapRenderProfile> profiles;
  check(fh1::parse_ui_map_profile_xml(kMapXml, profiles), "parse_ui_map_profile_xml parses profiles");
  check(profiles.size() == 1 && profiles[0].animations.size() == 1 && profiles[0].groups.size() == 1 &&
            profiles[0].groups[0].symbolizers.size() == 1 &&
            profiles[0].groups[0].symbolizers[0].colour_primary[0] == 250 &&
            profiles[0].groups[0].symbolizers[0].atlas_x_slots == 8 &&
            profiles[0].groups[0].symbolizers[0].tiles_horizontal == 4,
        "UiMapRenderProfile preserves animations, filters, symbolizer atlas, tiles, and colors");
}

void test_db_parity_extended_loaders() {
  static constexpr const char* kSql =
      "CREATE TABLE Data_Car (Id INTEGER, CarTypeID INT, \"Time:0-60-sec\" REAL, \"TopSpeed-mph\" REAL, "
      "SteerMaxAngle REAL, BodyAeroLongitudinalDrag REAL, OffRoadEnginePowerScale REAL);"
      "INSERT INTO Data_Car VALUES (1544, 3, 3.2, 206.0, 0.72, 0.34, 0.92);"
      "CREATE TABLE Data_Engine (EngineID INTEGER, \"EngineMass-kg\" REAL, \"StockBoost-bar\" REAL, Rotary INT);"
      "INSERT INTO Data_Engine VALUES (10, 215.5, 1.2, 0);"
      "CREATE TABLE Data_CarBody (Id INTEGER, ModelFrontStockRideHeight REAL, ModelRearStockRideHeight REAL, "
      "BottomCenterWheelbasePosx REAL, BottomCenterWheelbasePosZ REAL, PristineBoundingBoxMinX REAL, "
      "PristineBoundingBoxMinY REAL, PristineBoundingBoxMinZ REAL, PristineBoundingBoxMaxX REAL, "
      "PristineBoundingBoxMaxY REAL, PristineBoundingBoxMaxZ REAL);"
      "INSERT INTO Data_CarBody VALUES (1544, 0.14, 0.15, 0.0, 0.05, -0.95, 0.1, -2.2, 0.95, 1.3, 2.2);"
      "CREATE TABLE List_UpgradeEngineIntake (Id INTEGER, EngineID INT, Level INT, IsStock INT, "
      "ManufacturerID INT, MassDiff REAL, Price INT, TorqueScale REAL);"
      "INSERT INTO List_UpgradeEngineIntake VALUES (1, 10, 2, 0, 5, -2.5, 1400, 1.06);"
      "CREATE TABLE CameraOverrides (CarId INTEGER, CamFollowLowHeightOffset REAL, CamFollowLowRadiusOffset REAL, "
      "CamFollowLowTargetYOffset REAL, CamFollowHighHeightOffset REAL, CamFollowHighRadiusOffset REAL, "
      "CamFollowHighTargetYOffset REAL);"
      "INSERT INTO CameraOverrides VALUES (1544, 0.1, 0.2, 0.3, 0.4, 0.5, 0.6);"
      "CREATE TABLE VersionInfo (database_version INTEGER); INSERT INTO VersionInfo VALUES (42);";

  fh1::DbParityTables tables;
  std::string err;
  check(fh1::load_db_parity_tables_from_sql_script(kSql, tables, &err),
        "load_db_parity_tables_from_sql_script loads extended parity tables");
  const auto* car = fh1::find_car_spec_by_id(tables.car_specs, 1544);
  check(car != nullptr && std::fabs(car->benchmarks.time_0_60_sec - 3.2f) < 1e-3f &&
            std::fabs(car->benchmarks.top_speed_mph - 206.0f) < 1e-2f &&
            std::fabs(car->steering.steer_max_angle - 0.72f) < 1e-3f,
        "Data_Car loader reads quoted hyphen/colon benchmark columns and steering specs");
  const auto* eng = fh1::find_engine_spec_by_id(tables.car_specs, 10);
  check(eng != nullptr && std::fabs(eng->engine_mass_kg - 215.5f) < 1e-2f &&
            std::fabs(eng->stock_boost_bar - 1.2f) < 1e-2f,
        "Data_Engine loader reads EngineMass-kg and StockBoost-bar");
  check(tables.car_specs.car_bodies.size() == 1 && tables.upgrade_catalog.upgrade_parts.size() == 1 &&
            fh1::count_upgrade_parts_in_category(tables.upgrade_catalog, fh1::UpgradePartCategory::kEngineIntake) == 1,
        "Data_CarBody and List_UpgradeEngineIntake load cleanly");
  const auto* cam_ovr = fh1::find_camera_override_by_car(tables.world_livery_catalog, 1544);
  check(cam_ovr != nullptr && std::fabs(cam_ovr->follow_low_height - 0.1f) < 1e-3f &&
            tables.world_livery_catalog.database_version == 42,
        "CameraOverrides and VersionInfo load cleanly");
}

}  // namespace

int main() {
  test_fh1_bank_catalog_and_acoustics();
  test_audio_engine_mixer();
  test_drive_cameras();
  test_cutscene_camera_tracks();
  test_sky_lighting_model();
  test_tyre_curves();
  test_ui_xml_parsers();
  test_db_parity_extended_loaders();
  if (g_failures == 0) {
    std::printf("fh1_contracts_tests: PASS (all 8 subsystem contract suites)\n");
    return 0;
  }
  std::fprintf(stderr, "fh1_contracts_tests: %d failure(s)\n", g_failures);
  return 1;
}
