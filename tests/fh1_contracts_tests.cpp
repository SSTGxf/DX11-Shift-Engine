// Behavioral contract verification tests for FH1 subsystems:
// - audio.world_acoustics & fh1_bank_catalog (regional AMB_*.fev, Horns.fev, VO_EN.fev)
// - audio.engine_mixer (AudioEngine init_ui_music, offline render & VO ducking)
// - camera.drive_chase_cockpit (DriveCamera::set_car & all 5 driving modes)
// - camera.cutscene_anark (Cutscene::cam_at, Catmull-Rom sampling & world transform)
// - sky.lighting_model (Dynamic24hSkyModel::evaluate across 24h cycle)
// - physics.tyre_curves (TyreCurves::blend & slip-curve response)
// - physics.vehicle_step (Vehicle::step 60Hz/360Hz WOT/brake/steer & ProfileGround)
// - ui.anark_scene_runtime (FH1 FBF/BSG scene graph, fontmap, stacker & Bezier curves)
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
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
#include "drive/oracle_lap.h"
#include "drive/profile_ground.h"
#include "drive/vehicle.h"
#include "fh1data/car_recording.h"
#include "fh1data/collision.h"
#include "fh1data/db_parity_tables.h"
#include "fh1data/ui_overlay.h"
#include "fh1data/ui_scene.h"
#include "fh1data/xml_audio_tuning.h"
#include "fh1data/xml_effects.h"
#include "fh1data/xml_gamemode_flow.h"
#include "fh1data/xml_surface_physics.h"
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
      "CREATE TABLE VersionInfo (database_version INTEGER); INSERT INTO VersionInfo VALUES (42);"
      "CREATE TABLE NewProfile_CarExperienceUnlocks (CarID INTEGER); INSERT INTO NewProfile_CarExperienceUnlocks "
      "VALUES (309);"
      "CREATE TABLE NewProfile_LastUsedGarageId (LastUsedGarageId INTEGER); INSERT INTO NewProfile_LastUsedGarageId "
      "VALUES (7);";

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
  check(tables.new_profile_template.has_last_used_garage_id && tables.new_profile_template.last_used_garage_id == 7 &&
            tables.new_profile_template.car_experience_unlocks.size() == 1 &&
            tables.new_profile_template.car_experience_unlocks[0] == 309,
        "NewProfile_* template tables load default unlocks and last-used garage ID");
}

void write_be32(std::vector<uint8_t>& buf, size_t off, uint32_t v) {
  buf[off + 0] = static_cast<uint8_t>((v >> 24) & 0xFFu);
  buf[off + 1] = static_cast<uint8_t>((v >> 16) & 0xFFu);
  buf[off + 2] = static_cast<uint8_t>((v >> 8) & 0xFFu);
  buf[off + 3] = static_cast<uint8_t>(v & 0xFFu);
}

void write_bef32(std::vector<uint8_t>& buf, size_t off, float f) {
  uint32_t bits = 0;
  std::memcpy(&bits, &f, sizeof(bits));
  write_be32(buf, off, bits);
}

void test_fiz_hend3n_normals() {
  const auto ny = fh1::decode_hend3n(0x001FF800u);  // (0, +1023, 0)
  check(std::fabs(ny[0]) < 1e-4f && std::fabs(ny[1] - 1.0f) < 1e-4f && std::fabs(ny[2]) < 1e-4f,
        "decode_hend3n decodes +Y unit normal");
  const auto nx = fh1::decode_hend3n(0x000003FFu);  // (+1023, 0, 0)
  check(std::fabs(nx[0] - 1.0f) < 1e-4f && std::fabs(nx[1]) < 1e-4f && std::fabs(nx[2]) < 1e-4f,
        "decode_hend3n decodes +X unit normal");
  const auto nz = fh1::decode_hend3n(0x7FC00000u);  // (0, 0, +511)
  check(std::fabs(nz[0]) < 1e-4f && std::fabs(nz[1]) < 1e-4f && std::fabs(nz[2] - 1.0f) < 1e-4f,
        "decode_hend3n decodes +Z unit normal");

  // Real Colorado 0.fiz road normal (0x011FF7F5) and vertical wall normal (0x568002F0).
  const auto road = fh1::decode_hend3n(0x011FF7F5u);
  const float road_len = std::sqrt(road[0] * road[0] + road[1] * road[1] + road[2] * road[2]);
  check(std::fabs(road_len - 1.0f) < 0.01f && road[1] > 0.99f, "decode_hend3n matches Colorado road normal");
  const auto wall = fh1::decode_hend3n(0x568002F0u);
  const float wall_len = std::sqrt(wall[0] * wall[0] + wall[1] * wall[1] + wall[2] * wall[2]);
  check(std::fabs(wall_len - 1.0f) < 0.01f && std::fabs(wall[1]) < 1e-4f && wall[0] > 0.7f && wall[2] > 0.65f,
        "decode_hend3n matches Colorado vertical wall normal");

  // Build synthetic v1 .fiz tile with 3 vertices, 1 triangle, and 1x1 grid.
  constexpr uint32_t kVOff = 128;
  constexpr uint32_t kTOff = kVOff + 3 * 16;
  constexpr uint32_t kGOff = kTOff + 32;
  constexpr uint32_t kCellOff = kGOff + 4;
  constexpr uint32_t kBlockA = kCellOff + 4;
  std::vector<uint8_t> fiz(32 + kBlockA, 0);
  fiz[0] = 'f';
  fiz[1] = 'i';
  fiz[2] = 'z';
  fiz[3] = ' ';
  write_be32(fiz, 4, 1);
  write_be32(fiz, 8, kBlockA);
  write_be32(fiz, 32 + 0, 3);
  write_be32(fiz, 32 + 4, 1);
  write_be32(fiz, 32 + 8, kVOff);
  write_be32(fiz, 32 + 12, kTOff);
  write_be32(fiz, 32 + 16, 1);
  write_be32(fiz, 32 + 20, 1);
  write_be32(fiz, 32 + 56, kGOff);
  for (uint32_t i = 0; i < 3; ++i) {
    write_bef32(fiz, 32 + kVOff + i * 16 + 0, static_cast<float>(i));
    write_be32(fiz, 32 + kVOff + i * 16 + 12, 0x011FF7F5u);
  }
  fiz[32 + kTOff + 2] = 0x80u;
  write_be32(fiz, 32 + kTOff + 4, kVOff);
  write_be32(fiz, 32 + kTOff + 8, kVOff + 16);
  write_be32(fiz, 32 + kTOff + 12, kVOff + 32);
  write_bef32(fiz, 32 + kTOff + 20, 1.0f);
  write_be32(fiz, 32 + kGOff, kCellOff);
  fiz[32 + kCellOff + 1] = 1;

  fh1::FizTile tile;
  std::string err;
  check(fh1::parse_fiz(fiz, tile, &err), "parse_fiz decodes synthetic HEND3N tile");
  check(tile.vertex_normals.size() == 3 && tile.vertex_normals[0][1] > 0.99f && tile.vertex_normals[2][1] > 0.99f,
        "parse_fiz populates per-vertex HEND3N normals");
}

void test_xml_surface_and_effects_parsers() {
  static constexpr const char* kSurfXml =
      "<Root><SurfaceTypesList><SurfaceType value=\"Asphalt\"/><SurfaceType value=\"Dirt\"/></SurfaceTypesList>"
      "<SurfaceCategories><Car/><HardWorld/><SoftWorld/></SurfaceCategories>"
      "<CategoryToCategoryParams><Node Category0=\"Car\" Category1=\"HardWorld\" FrictionCoefficient=\"0.5\" "
      "LowSpeedFrictionCoefficient=\"0.1\" Elasticity=\"-0.9\" "
      "FrictionNoiseFreqScale=\"5.0\"/></CategoryToCategoryParams>"
      "<CarWorldCollFricMods><CarUpAxisY0 value=\"0.2\"/><FrictionScale1 value=\"0.75\"/></CarWorldCollFricMods>"
      "<SurfaceTypes><Asphalt Category=\"HardWorld\"><HeatTireScale value=\"1.1\"/>"
      "<TCSFullEffectMultiplier value=\"0.85\"/><SurfaceNoiseTorqueScale value=\"0.4\"/>"
      "<DebugColor><ColorRed value=\"200\"/><ColorGreen value=\"100\"/><ColorBlue value=\"50\"/><ColorAlpha "
      "value=\"255\"/>"
      "</DebugColor></Asphalt></SurfaceTypes></Root>";
  fh1::SurfacePhysicsTable st;
  check(fh1::parse_surface_physics_table(kSurfXml, st), "parse_surface_physics_table parses extended physics XML");
  const auto* pair = fh1::find_surface_category_pair(st, "HardWorld", "Car");
  check(pair != nullptr && pair->has_low_speed_friction && std::fabs(pair->elasticity + 0.9f) < 1e-3f &&
            std::fabs(st.car_world_coll_mods.friction_scale1 - 0.75f) < 1e-3f && !st.surfaces.empty() &&
            st.surfaces[0].debug_color[0] == 200 && std::fabs(st.surfaces[0].noise.torque_scale - 0.4f) < 1e-3f,
        "SurfacePhysicsTable preserves categories, pairwise matrix, car mods, and surface noise/debug color");

  static constexpr const char* kFxXml =
      "<Effect Version=\"14\" budget=\"800\" lowerbudget=\"400\">"
      "<TimeOfDayData startH=\"6\" startM=\"30\" endH=\"20\" endM=\"0\"/>"
      "<EmitterProperties type=\"SuperSpray\"><Quantity value=\"200\" var=\"10\"/>"
      "<Size valueX=\"0.02\" valueY=\"0.03\" maxValueX=\"0.05\"/><LockTo camera=\"0\"/></EmitterProperties>"
      "<Behavior><Gravity strength=\"200\" decay=\"0\"/><Wind strength=\"5\" direction.x=\"1\" direction.y=\"0\"/>"
      "<BubbleMotion><Amplitude value=\"0.5\" variation=\"0.1\"/></BubbleMotion></Behavior>"
      "<Render><ParticleType value=\"BillboardedQuad\" dynamic_lighting=\"1\" max_screen_size=\"18\">"
      "<Texture value=\"GR_Dirt_8X1_DIFF.xds\"/><Material><BlendType value=\"alpha\"/>"
      "<RGBStart r=\"1\" g=\"0.9\" b=\"0.8\" a=\"1\"/><FadeOutFrom fadeOutFrom=\"0.5\"/></Material>"
      "</ParticleType></Render></Effect>";
  fh1::ParticleEffectSpec fx;
  check(fh1::parse_particle_effect_xml(kFxXml, fx) && fx.version == 14 && fx.budget == 800 &&
            fx.emitter_type == "SuperSpray" && fx.texture == "GR_Dirt_8X1_DIFF.xds" && fx.has_bubble_motion &&
            std::fabs(fx.material.fade_out_from - 0.5f) < 1e-3f,
        "parse_particle_effect_xml parses emitter, behavior, and render/material blocks");

  static constexpr const char* kCompXml =
      "<Composite><RepeatPeriod time=\"10\"/><Effect><EmitterName name=\"C0\"/>"
      "<FileName name=\"AMB_DIRT_Fire_Base\"/><PosOffset v.x=\"1\" v.y=\"2\" v.z=\"3\" v.w=\"0\"/>"
      "<StartOffset time=\"0\"/><FinishOffset time=\"1\"/></Effect></Composite>";
  fh1::CompositeEffectSpec comp;
  check(fh1::parse_composite_effect_xml(kCompXml, comp) && comp.effects.size() == 1 &&
            comp.effects[0].file_name == "AMB_DIRT_Fire_Base",
        "parse_composite_effect_xml parses composite sub-effects");

  fh1::TrackSystemEffects tfx;
  check(fh1::parse_track_effects_xml("<Track><SystemEffect file=\"Dust2\" system_name=\"Dust2\"/></Track>", tfx) &&
            tfx.system_effects.size() == 1 && tfx.system_effects[0].system_name == "Dust2",
        "parse_track_effects_xml parses SystemEffect bindings");
}

void test_xml_gamemode_and_audio_parsers() {
  static constexpr const char* kGmXml =
      "<StateGroup id=\"global\"><State id=\"reset_car_damage\"><Entry id=\"enter\" target=\".exit\"/>"
      "<Exit id=\"exit\"/><Behaviour id=\"CResetCarDamage\" all_cars=\"true\" fade_duration=\"0.5\"/>"
      "<RadioDJRequests><Festival enabled=\"true\" gameplayEvent=\"FestivalIntro\"/></RadioDJRequests>"
      "</State></StateGroup>";
  fh1::GamemodeStateGroup gm;
  check(fh1::parse_gamemode_state_group_xml(kGmXml, gm) && gm.id == "global" && gm.states.size() == 1 &&
            gm.states[0].behaviours.size() == 1 && gm.states[0].behaviours[0].id == "CResetCarDamage" &&
            gm.states[0].radio_dj_rules.size() == 1 && gm.states[0].radio_dj_rules[0].is_festival,
        "parse_gamemode_state_group_xml parses state transitions, behaviours, and RadioDJRequests");

  static constexpr const char* kCsXml =
      "<CutsceneManager><Cutscene name=\"RallyIntro\" Duration=\"12.5\" PlaybackMode=\"Once\">"
      "<ActivityManager><Activity name=\"IntroAct\" type=\"Camera\"/></ActivityManager>"
      "<Cams CutQueueType=\"FIFO\" NumCams=\"1\"><Cam Type=\"Animated\" StartCut=\"0\" duration=\"12.5\">"
      "<Anim NumKeys=\"1\" PosAnimType=\"Spline\"><Key Time=\"0\" PosX=\"1\" PosY=\"2\" PosZ=\"3\" FOV=\"40\"/></Anim>"
      "<PostEffectsAnim DOFMode=\"Simple\" NumKeys=\"1\"><Key Time=\"0\" Exposure=\"0.5\"/></PostEffectsAnim>"
      "<FadeInOptions Duration=\"0.4\" Color.w=\"1\"/></Cam></Cams>"
      "<Events><Event time=\"1.5\"><EventTrigger id=\"t0\" event=\"PlayVO\" snapToGround=\"true\"/></Event></Events>"
      "</Cutscene></CutsceneManager>";
  fh1::CutsceneManifest csm;
  check(fh1::parse_cutscene_manifest_xml(kCsXml, csm) && csm.cutscenes.size() == 1 &&
            csm.cutscenes[0].cams.size() == 1 && csm.cutscenes[0].cams[0].keys.size() == 1 &&
            csm.cutscenes[0].cams[0].post_keys.size() == 1 && csm.cutscenes[0].event_triggers.size() == 1 &&
            std::fabs(csm.cutscenes[0].event_triggers[0].event_time - 1.5f) < 1e-3f,
        "parse_cutscene_manifest_xml parses cams, keys, post effects, and timed event triggers");

  static constexpr const char* kEngXml =
      "<Engine><EngineSettings audio_rpm_idle=\"800\" audio_rpm_redline=\"5777\" num_cylinders=\"8\"/>"
      "<VolumeAdjustments EngineVolume=\"0.8\" BackfireVolume=\"0.6\"/>"
      "<GlobalCarVolume><PhysicsCoeff RPM=\"0.1\" Throttle=\"0.9\"/>"
      "<ThreePointCurve x0=\"0\" y0=\"0.68\" x1=\"0.5\" y1=\"0.8\" x2=\"1\" y2=\"1\"/></GlobalCarVolume>"
      "<TrashDSP Active=\"1\" Cutoff1=\"200\"><Band1 effecttype=\"Tube\" overdrive=\"0.5\"/></TrashDSP></Engine>";
  fh1::EngineAudioTuningSpec et;
  check(fh1::parse_engine_audio_tuning_xml(kEngXml, et) && et.num_cylinders == 8 &&
            std::fabs(et.audio_rpm_redline - 5777.0f) < 1e-2f && et.curves.size() == 1 && et.trash_bands.size() == 1,
        "parse_engine_audio_tuning_xml parses EngineSettings, curves, and TrashDSP bands");

  fh1::TireSurfaceAudioMap tmap;
  check(fh1::parse_tire_surface_audio_xml(
            "<Tires><SurfaceMap PhysicsSurface=\"Asphalt\" Lod1EventGroup=\"OnRoad\" SurfaceIndex=\"0\"/></Tires>",
            tmap) &&
            tmap.entries.size() == 1 && tmap.entries[0].physics_surface == "Asphalt",
        "parse_tire_surface_audio_xml parses tire surface maps");

  fh1::DialogueScriptCatalog dlg;
  check(fh1::parse_dialogue_script_xml(
            "<DialogueScript><Trigger id=\"BarnFind\"><Filename id=\"Dak_1\" soundbankIndex=\"485\"/></Trigger>"
            "<TriggerZone name=\"Z0\" position.x=\"10\" position.z=\"20\" radius=\"50\" "
            "maxMPH=\"120\"/></DialogueScript>",
            dlg) &&
            dlg.triggers.size() == 1 && dlg.triggers[0].filenames.size() == 1 && dlg.zones.size() == 1,
        "parse_dialogue_script_xml parses dialogue triggers and zones");
}

drive::CarParams make_contract_sports_car() {
  drive::CarParams p{};
  const double r = 0.30;
  p.wheel_centres = {drive::Vec3{-0.75, r, 1.25}, drive::Vec3{0.75, r, 1.25}, drive::Vec3{-0.75, r, -1.25},
                     drive::Vec3{0.75, r, -1.25}};
  p.tyre_radius = {r, r, r, r};
  p.centre_of_mass = {0.0, 0.45, 0.05};
  p.mass = 1150.0;
  p.layout = drive::CarParams::Layout::kRear;
  p.redline_rpm = 7200.0;
  p.torque_curve_max_rpm = 8200.0;
  p.torque_scale = 360.0;
  p.gears = {3.20, 1.95, 1.35, 1.00, 0.80};
  p.final_drive = 4.05;
  p.max_steer = 40.0 * 3.14159265358979323846 / 180.0;
  p.use_per_car_brakes = false;
  p.front_brake_torque = 3400.0;
  p.rear_brake_torque = 1900.0;
  return p;
}

void test_vehicle_step_and_profile_ground() {
  const drive::CarParams params = make_contract_sports_car();
  const drive::FlatGround flat;

  // 1. WOT launch acceleration, full braking, and steering yaw response through Vehicle::step.
  drive::Vehicle v(params);
  v.reset({0.0, 0.0, 0.0}, 0.0);
  for (int i = 0; i < 240; ++i) v.step({0.0, 1.0, 0.0, false}, flat);
  const double wot_speed = v.speed();
  const drive::Vec3 wot_pos = v.position();
  check(std::isfinite(wot_speed) && wot_speed > 8.0, "Vehicle::step accelerates smoothly under WOT");
  check(std::isfinite(wot_pos.z) && wot_pos.z > 5.0, "Vehicle::step integrates forward displacement");
  check(v.rpm() > params.idle_rpm && v.gear() >= 1, "Vehicle::step drives engine RPM and forward gear");
  for (const auto& w : v.wheels()) check(w.contact, "Vehicle::step maintains 4-wheel contact on FlatGround");

  for (int i = 0; i < 120; ++i) v.step({0.0, 0.0, 0.45, false}, flat);
  check(std::isfinite(v.speed()) && v.speed() >= -0.2 && v.speed() < wot_speed * 0.6,
        "Vehicle::step decelerates cleanly under full braking");

  drive::Vehicle vs(params);
  vs.launch({0.0, 0.0, 0.0}, 0.0, 16.0);
  for (int i = 0; i < 60; ++i) vs.step({0.6, 0.35, 0.0, false}, flat);
  const drive::Vec3 fwd = drive::rotate(vs.orientation(), {0.0, 0.0, 1.0});
  check(std::isfinite(fwd.x) && fwd.x > 0.05, "Vehicle::step turns heading right under positive steer input");

  // 2. ProfileGround & make_oracle_profile_ground fallback and downhill elevation tracking.
  drive::OracleLine empty_line;
  empty_line.start = {0.0, 10.0, 5.0, 20.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 1.0, 1.0};
  const drive::ProfileGround fallback = drive::make_oracle_profile_ground(empty_line);
  check(std::fabs(fallback.height(0.0) - 5.0) < 1e-6 && std::fabs(fallback.height(50.0) - 3.20) < 0.05,
        "make_oracle_profile_ground falls back to spawn_road profile when samples < 2");

  drive::OracleLine downhill;
  downhill.start = {0.0, 0.0, 10.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 1.0, 1.0};
  for (int i = 0; i <= 10; ++i) {
    drive::LineSample s{};
    s.t = double(i) * 0.5;
    s.distance = double(i) * 10.0;
    s.z = s.distance;
    s.y = 10.0 - 0.05 * s.distance;
    downhill.samples.push_back(s);
  }
  const drive::ProfileGround slope_ground = drive::make_oracle_profile_ground(downhill, 3.0);
  check(std::fabs(slope_ground.height(40.0) - 8.0) < 1e-4 && std::fabs(slope_ground.slope(40.0) + 0.05) < 1e-4,
        "make_oracle_profile_ground builds exact elevation and slope from OracleLine");
  drive::Hit hit{};
  check(slope_ground.raycast({0.0, 15.0, 40.0}, {0.0, -1.0, 0.0}, 20.0, hit) && std::fabs(hit.distance - 7.0) < 1e-3 &&
            hit.normal.z > 0.04 && hit.normal.y > 0.99,
        "ProfileGround::raycast reports exact downhill hit distance and tilted normal");

  drive::Vehicle vp(params);
  vp.launch({0.0, 10.0, 0.0}, 0.0, 14.0);
  for (int i = 0; i < 180; ++i) vp.step({0.0, 0.4, 0.0, false}, slope_ground);
  const drive::Vec3 p_end = vp.position();
  const double expected_y = slope_ground.height(slope_ground.distance_along(p_end.x, p_end.z));
  check(p_end.z > 15.0 && p_end.y < 9.5 && std::fabs(p_end.y - expected_y) < 0.8,
        "Vehicle::step tracks downhill ProfileGround elevation smoothly");
  for (const auto& w : vp.wheels()) check(w.contact, "Vehicle::step keeps all 4 wheels grounded on ProfileGround");
}

void push_be32(std::vector<uint8_t>& out, uint32_t v) {
  out.push_back(static_cast<uint8_t>((v >> 24) & 0xFFu));
  out.push_back(static_cast<uint8_t>((v >> 16) & 0xFFu));
  out.push_back(static_cast<uint8_t>((v >> 8) & 0xFFu));
  out.push_back(static_cast<uint8_t>(v & 0xFFu));
}

void push_bef32(std::vector<uint8_t>& out, float f) {
  uint32_t bits = 0;
  std::memcpy(&bits, &f, sizeof(bits));
  push_be32(out, bits);
}

void push_be_str(std::vector<uint8_t>& out, std::string_view s) {
  push_be32(out, static_cast<uint32_t>(s.size()));
  out.insert(out.end(), s.begin(), s.end());
}

void push_bsg_node(std::vector<uint8_t>& bsg, uint32_t obj_id, float px, float py, float sx, float sy) {
  push_be32(bsg, 0xFFFFFFFFu);
  push_be32(bsg, obj_id);
  push_be32(bsg, 0u);
  const float vals[] = {px,   py,   0.0f,   0.0f,   0.0f, 0.0f,  sx,    sy,   1.0f, 0.0f,
                        0.0f, 0.0f, -50.0f, -50.0f, 0.0f, 50.0f, 50.0f, 0.0f, 1.0f};
  for (float v : vals) push_bef32(bsg, v);
  push_be32(bsg, 0u);
  push_be32(bsg, 1u);
}

void test_ui_scene_anark_contract() {
  // Synthetic v1008 FBF (kModel + kMaterial + kText with shadow) + BSG scene graph.
  std::vector<uint8_t> fbf;
  push_be32(fbf, 1008u);
  push_be32(fbf, 3u);
  push_be32(fbf, 4u);
  push_be32(fbf, 100u);
  push_be_str(fbf, "HudPanel");
  push_be32(fbf, 0u);
  push_bef32(fbf, 0.0f);
  push_be32(fbf, 5u);
  push_be32(fbf, 101u);
  push_be_str(fbf, "HudMat");
  for (float c : {0.1f, 0.2f, 0.3f, 0.9f}) push_bef32(fbf, c);
  fbf.insert(fbf.end(), 76u, 0u);
  push_be32(fbf, 0u);
  fbf.insert(fbf.end(), 8u, 0u);
  push_be32(fbf, 1u);
  push_be32(fbf, 200u);
  push_be_str(fbf, "SpeedText");
  push_be32(fbf, 0u);
  push_be_str(fbf, "180");
  push_be_str(fbf, "");
  push_bef32(fbf, 0.25f);
  push_bef32(fbf, 0.10f);
  push_be_str(fbf, "horizon_d");
  for (uint32_t w : {32u, 1u, 1u, 2u}) push_be32(fbf, w);
  fbf.insert(fbf.end(), 16u, 0u);
  fbf.push_back(0u);
  push_bef32(fbf, -1.0f);
  fbf.push_back(1u);
  fbf.push_back(1u);
  for (float s : {0.0f, 0.0f, 0.0f, 0.75f, 2.0f, 2.0f}) push_bef32(fbf, s);
  fbf.insert(fbf.end(), 34u, 0u);

  std::vector<uint8_t> bsg(8u, 0u);
  const char tag[8] = {'F', 'G', 'B', 'k', 'r', 'a', 'n', 'A'};
  bsg.insert(bsg.end(), tag, tag + 8);
  bsg.insert(bsg.end(), 20u, 0u);
  push_be32(bsg, 2u);
  push_be32(bsg, 0u);
  push_be32(bsg, 2u * 96u);
  push_bsg_node(bsg, 100u, 120.0f, -80.0f, 3.0f, 1.5f);
  push_bsg_node(bsg, 200u, 120.0f, -80.0f, 1.0f, 1.0f);
  push_be32(bsg, 0u);

  fh1::UiScene scene;
  std::string err;
  check(fh1::parse_ui_fbf(fbf, scene, &err), "parse_ui_fbf parses v1008 FBF objects and text effects");
  check(fh1::parse_ui_bsg(bsg, scene, &err), "parse_ui_bsg resolves BSG nodes onto FBF objects");
  check(scene.objects.size() == 3 && scene.nodes.size() == 2 && scene.nodes[0].object_index == 0 &&
            scene.nodes[1].object_index == 2 && std::fabs(scene.nodes[0].x - 120.0f) < 1e-3f &&
            scene.objects[2].text_has_shadow && scene.objects[2].text_default == "180",
        "UiScene preserves node canvas transforms and FBF text shadow/default fields");

  fh1::UiBgfCurve curve;
  curve.keys.push_back({0.0f, 0.0f, 200.0f, 0.0f, 800.0f, 1.0f});
  curve.keys.push_back({1000.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f});
  check(std::fabs(fh1::evaluate_bgf_curve(curve, 0.0f)) < 1e-4f &&
            std::fabs(fh1::evaluate_bgf_curve(curve, 500.0f) - 0.5f) < 0.05f &&
            std::fabs(fh1::evaluate_bgf_curve(curve, 1000.0f) - 1.0f) < 1e-4f,
        "evaluate_bgf_curve evaluates cubic Bezier timeline cleanly");

  fh1::UiFontMap fm;
  check(fh1::parse_fontmap_xml("<fontmap><mapping fontname=\"Horizon D Bold\" target=\"D\"/></fontmap>", fm) &&
            fm.resolve("horizon d bold") == "D",
        "parse_fontmap_xml resolves case-insensitive FBF font targets");
  const auto stacked = fh1::reflow_stacker(100.0f, -40.0f, 3);
  check(stacked.size() == 3 && std::fabs(stacked[0] - 100.0f) < 1e-4f && std::fabs(stacked[2] - 20.0f) < 1e-4f,
        "reflow_stacker computes deterministic SuperStacker offsets");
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
  test_fiz_hend3n_normals();
  test_xml_surface_and_effects_parsers();
  test_xml_gamemode_and_audio_parsers();
  test_vehicle_step_and_profile_ground();
  test_ui_scene_anark_contract();
  if (g_failures == 0) {
    std::printf("fh1_contracts_tests: PASS (all 13 subsystem contract suites)\n");
    return 0;
  }
  std::fprintf(stderr, "fh1_contracts_tests: %d failure(s)\n", g_failures);
  return 1;
}
