// Wave D Physics, Upgrade/Swap Catalog, Off-Road Surface, Checkpoint Gate,
// and Full-World Rewind Sidecar Bridge for Multi-Game Carview (FH2/FM3/FM4).
#include "wave_d_physics_bridge.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <regex>
#include <utility>

#include "shift/core/string_utils.h"

namespace carview {
namespace {

cars::PhysicsSettings catalog_physics_settings(const shift::vfs::VirtualFileSystem& vfs) {
  std::vector<uint8_t> bytes;
  if (!vfs.read_file("media/physics/physicssettings.ini", bytes, nullptr)) {
    vfs.read_nested_member("media/physics.zip", "physicssettings.ini", bytes, nullptr);
  }
  // Cache by content so remounts and VFS address reuse cannot retain another game's settings.
  thread_local std::string cached_text;
  thread_local cars::PhysicsSettings cached_settings;
  const std::string text(bytes.begin(), bytes.end());
  if (text != cached_text) {
    cars::PhysicsSettings settings;
    if (!text.empty()) cars::parse_physics_settings(text, settings, nullptr);
    cached_settings = std::move(settings);
    cached_text = text;
  }
  return cached_settings;
}

std::string strip_slod_suffix(std::string_view media_name) {
  std::string out(media_name);
  if (shift::vfs::normalize_vpath(out).ends_with("_slod") && out.size() > 5u) {
    out.resize(out.size() - 5u);
  }
  return out;
}

shift::catalog::UpgradeCategory shell_category_to_catalog(UpgradeCategory cat) {
  switch (cat) {
    case UpgradeCategory::kEngine:
      return shift::catalog::UpgradeCategory::kEngine;
    case UpgradeCategory::kExhaust:
      return shift::catalog::UpgradeCategory::kExhaust;
    case UpgradeCategory::kTurboSupercharger:
      return shift::catalog::UpgradeCategory::kTurbo;
    case UpgradeCategory::kBrakes:
      return shift::catalog::UpgradeCategory::kBrakes;
    case UpgradeCategory::kSuspension:
      return shift::catalog::UpgradeCategory::kSuspension;
    case UpgradeCategory::kTyres:
      return shift::catalog::UpgradeCategory::kTires;
    case UpgradeCategory::kWeightReduction:
      return shift::catalog::UpgradeCategory::kWeightReduction;
    case UpgradeCategory::kAero:
      return shift::catalog::UpgradeCategory::kAero;
    case UpgradeCategory::kIntake:
      return shift::catalog::UpgradeCategory::kIntake;
    case UpgradeCategory::kAntiRollBars:
      return shift::catalog::UpgradeCategory::kAntiRollBars;
    case UpgradeCategory::kTransmission:
      return shift::catalog::UpgradeCategory::kTransmission;
    case UpgradeCategory::kDifferential:
      return shift::catalog::UpgradeCategory::kDifferential;
    case UpgradeCategory::kClutch:
      return shift::catalog::UpgradeCategory::kClutch;
    case UpgradeCategory::kEngineSwap:
      return shift::catalog::UpgradeCategory::kEngineSwap;
    case UpgradeCategory::kDrivetrainSwap:
      return shift::catalog::UpgradeCategory::kDrivetrainSwap;
    case UpgradeCategory::kAspirationSwap:
      return shift::catalog::UpgradeCategory::kAspirationSwap;
    case UpgradeCategory::kCount:
      break;
  }
  return shift::catalog::UpgradeCategory::kEngine;
}

UpgradeCategory catalog_category_to_shell(shift::catalog::UpgradeCategory cat) {
  switch (cat) {
    case shift::catalog::UpgradeCategory::kEngine:
      return UpgradeCategory::kEngine;
    case shift::catalog::UpgradeCategory::kExhaust:
      return UpgradeCategory::kExhaust;
    case shift::catalog::UpgradeCategory::kIntake:
      return UpgradeCategory::kIntake;
    case shift::catalog::UpgradeCategory::kAspiration:
    case shift::catalog::UpgradeCategory::kTurbo:
      return UpgradeCategory::kTurboSupercharger;
    case shift::catalog::UpgradeCategory::kBrakes:
      return UpgradeCategory::kBrakes;
    case shift::catalog::UpgradeCategory::kSuspension:
      return UpgradeCategory::kSuspension;
    case shift::catalog::UpgradeCategory::kAntiRollBars:
      return UpgradeCategory::kAntiRollBars;
    case shift::catalog::UpgradeCategory::kWeightReduction:
      return UpgradeCategory::kWeightReduction;
    case shift::catalog::UpgradeCategory::kTires:
      return UpgradeCategory::kTyres;
    case shift::catalog::UpgradeCategory::kTransmission:
      return UpgradeCategory::kTransmission;
    case shift::catalog::UpgradeCategory::kDifferential:
      return UpgradeCategory::kDifferential;
    case shift::catalog::UpgradeCategory::kClutch:
      return UpgradeCategory::kClutch;
    case shift::catalog::UpgradeCategory::kAero:
      return UpgradeCategory::kAero;
    case shift::catalog::UpgradeCategory::kEngineSwap:
      return UpgradeCategory::kEngineSwap;
    case shift::catalog::UpgradeCategory::kDrivetrainSwap:
      return UpgradeCategory::kDrivetrainSwap;
    case shift::catalog::UpgradeCategory::kAspirationSwap:
      return UpgradeCategory::kAspirationSwap;
  }
  return UpgradeCategory::kEngine;
}

bool maxdata_attribute(const std::string& xml, std::string_view tag, std::string_view attr, double& value) {
  const std::regex pattern("<" + std::string(tag) + R"(\b[^>]*\b)" + std::string(attr) + R"(\s*=\s*["']([^"']+)["'])",
                           std::regex::icase);
  std::smatch match;
  if (!std::regex_search(xml, match, pattern)) return false;
  const std::string number = match[1].str();
  char* end = nullptr;
  value = std::strtod(number.c_str(), &end);
  return end == number.c_str() + number.size() && std::isfinite(value);
}

void put_maxdata_tables(const std::vector<uint8_t>& bytes, const std::vector<drive::CarCollisionSphere>& spheres,
                        shift::catalog::CatalogCarPhysicsRows& rows) {
  // MAXData numeric tags are ASCII, including in retail UTF-16 documents.
  std::string xml;
  for (const uint8_t byte : bytes) {
    if (byte != 0) xml.push_back(static_cast<char>(byte));
  }
  xml = shift::core::strip_xml_comments(xml);
  cars::CarCollisionSpheres data;
  data.has_bounds = true;
  for (auto [name, value] : {std::pair{"MinX", &data.min_x},
                             {"MaxX", &data.max_x},
                             {"MinY", &data.min_y},
                             {"MaxY", &data.max_y},
                             {"MinZ", &data.min_z},
                             {"MaxZ", &data.max_z}}) {
    data.has_bounds = maxdata_attribute(xml, "BoundingBox", name, *value) && data.has_bounds;
  }
  maxdata_attribute(xml, "BottomCenterWheelbasePos", "z", data.wheelbase_z);
  for (const auto& sphere : spheres) {
    data.spheres.push_back({sphere.centre.x, sphere.centre.y + data.min_y, sphere.centre.z + data.wheelbase_z,
                            sphere.radius, double(sphere.flags)});
  }
  data.has_spheres = !data.spheres.empty();
  cars::CarPhysics car;
  cars::put_collision_spheres(data, car);
  // Bounds remain useful even when a chassis has no collision spheres.
  if (data.has_bounds && !data.has_spheres) {
    car.values = {{"MAXData.BoundingBox.MinX", data.min_x},
                  {"MAXData.BoundingBox.MaxX", data.max_x},
                  {"MAXData.BoundingBox.MinY", data.min_y},
                  {"MAXData.BoundingBox.MaxY", data.max_y},
                  {"MAXData.BoundingBox.MinZ", data.min_z},
                  {"MAXData.BoundingBox.MaxZ", data.max_z},
                  {"MAXData.BottomCenterWheelbasePos.z", data.wheelbase_z}};
  }
  for (const auto& [key, value] : car.values) rows.values[key] = value;
  for (const auto& [key, value] : car.curves) rows.curves[key] = value;
}

bool load_maxdata_from_car_zip(const shift::vfs::VirtualFileSystem& vfs, std::string_view media_name,
                               std::vector<drive::CarCollisionSphere>& out_spheres,
                               std::array<float, 3>* out_half_extents, shift::catalog::CatalogCarPhysicsRows& rows) {
  if (media_name.empty()) return false;
  const std::string stem_lo = shift::vfs::normalize_vpath(strip_slod_suffix(media_name));
  const std::string zip_vpath = "media/cars/" + stem_lo + ".zip";
  shift::vfs::StreamingZipArchive car_zip;
  if (!car_zip.open(vfs, zip_vpath, nullptr)) return false;

  const auto xml_members = car_zip.list_members_with_suffix(".xml");
  std::string target_member;
  const std::string exact_suffix = stem_lo + "_maxdata.xml";
  for (const auto& m : xml_members) {
    const std::string ml = shift::vfs::normalize_vpath(m);
    if (ml == exact_suffix || ml.ends_with("/" + exact_suffix)) {
      target_member = m;
      break;
    }
    if (target_member.empty() && ml.ends_with("maxdata.xml")) {
      target_member = m;
    }
  }
  if (target_member.empty()) return false;

  std::vector<uint8_t> xml_bytes;
  if (!car_zip.read_member(target_member, xml_bytes, nullptr) || xml_bytes.empty()) {
    return false;
  }
  const bool parsed = drive::parse_maxdata_collision_spheres(xml_bytes, out_spheres, out_half_extents);
  if (parsed) put_maxdata_tables(xml_bytes, out_spheres, rows);
  return parsed;
}

void classify_offroad_and_audio(const drive::SurfacePhysicsEntry& surf, float& out_offroad_01,
                                uint8_t& out_audio_surface) {
  out_offroad_01 = 0.0f;
  out_audio_surface = 0u;
  switch (surf.category) {
    case drive::SurfaceCategory::kVineyard:
      out_offroad_01 = std::max(surf.dust_weight, 0.90f);
      out_audio_surface = 1u;
      break;
    case drive::SurfaceCategory::kGravelTrap:
      out_offroad_01 = std::max(surf.dust_weight, 0.92f);
      out_audio_surface = 1u;
      break;
    case drive::SurfaceCategory::kSand:
      out_offroad_01 = std::max(surf.dust_weight, 0.95f);
      out_audio_surface = 1u;
      break;
    case drive::SurfaceCategory::kDirt:
      out_offroad_01 = std::max(surf.dust_weight, 0.85f);
      out_audio_surface = 1u;
      break;
    case drive::SurfaceCategory::kGrass:
      out_offroad_01 = std::max(surf.dust_weight, 0.55f);
      out_audio_surface = 2u;
      break;
    case drive::SurfaceCategory::kWater:
      out_offroad_01 = 0.50f;
      out_audio_surface = 5u;
      break;
    case drive::SurfaceCategory::kRumbleCurb:
    case drive::SurfaceCategory::kCobble:
      out_offroad_01 = 0.0f;
      out_audio_surface = 3u;
      break;
    default:
      out_offroad_01 = 0.0f;
      out_audio_surface = 0u;
      break;
  }
}

drive::PhysicsRowInput build_fallback_rows_from_summary(const shift::catalog::CatalogCar* summary,
                                                        std::string_view media_name) {
  drive::PhysicsRowInput in{};
  in.car_media_name = std::string(media_name);
  if (!summary) return in;

  in.car_id = summary->id;
  if (summary->curb_weight > 450.0 && summary->curb_weight < 5500.0) {
    in.mass_kg = summary->curb_weight;
  }
  if (summary->drive_type_id == 0) {
    in.drivetrain = drive::PhysicsRowInput::Drivetrain::kFwd;
  } else if (summary->drive_type_id == 2) {
    in.drivetrain = drive::PhysicsRowInput::Drivetrain::kAwd;
  } else {
    in.drivetrain = drive::PhysicsRowInput::Drivetrain::kRwd;
  }
  if (summary->cylinder_count > 0) {
    in.cylinders = summary->cylinder_count;
  }
  if (summary->aspiration_code == 'T') {
    in.aspiration = drive::PhysicsRowInput::Aspiration::kTurbo;
  } else if (summary->aspiration_code == 'S') {
    in.aspiration = drive::PhysicsRowInput::Aspiration::kSupercharged;
  }
  const int pi = std::clamp(summary->performance_index, 100, 999);
  const double pi_t = std::clamp(double(pi - 200) / 750.0, 0.0, 1.2);
  in.peak_power_kw = 95.0 + pi_t * 460.0;
  in.peak_torque_nm = 160.0 + pi_t * 520.0;
  in.redline_rpm = 6500.0 + pi_t * 2000.0;
  return in;
}

double estimate_peak_hp(const drive::CarParams& p, double rows_peak_kw) {
  if (rows_peak_kw > 15.0) {
    return rows_peak_kw * 1.34102209;
  }
  constexpr double kTwoPiOver60 = 2.0 * 3.14159265358979323846 / 60.0;
  const double est_kw = (p.torque_scale * (p.redline_rpm * 0.82 * kTwoPiOver60)) / 1000.0;
  return std::max(0.0, est_kw * 1.34102209);
}

const char* drive_layout_label(drive::CarParams::Layout layout) {
  switch (layout) {
    case drive::CarParams::Layout::kFront:
      return "FWD";
    case drive::CarParams::Layout::kAll:
      return "AWD";
    case drive::CarParams::Layout::kRear:
      return "RWD";
  }
  return "RWD";
}

}  // namespace

drive::PhysicsRowInput catalog_rows_to_physics_input(const shift::catalog::CatalogCarPhysicsRows& rows) {
  drive::PhysicsRowInput in{};
  in.car_id = rows.car_id;
  in.car_media_name = rows.media_name;

  in.peak_torque_nm = rows.peak_torque_nm;
  in.peak_power_kw = rows.peak_power_kw;
  in.idle_rpm = rows.idle_rpm;
  in.redline_rpm = rows.redline_rpm;
  in.rev_limit_rpm = rows.rev_limit_rpm;
  if (rows.rev_limit_rpm > rows.redline_rpm) {
    in.torque_curve_max_rpm = rows.rev_limit_rpm;
  }
  if (const auto* tc = rows.curve("torque"); tc && !tc->empty()) {
    in.torque_curve = *tc;
  }
  if (rows.aspiration_code == 'T' || (rows.aspiration_type_id >= 2 && rows.aspiration_type_id <= 4)) {
    in.aspiration = drive::PhysicsRowInput::Aspiration::kTurbo;
  } else if (rows.aspiration_code == 'S' || rows.aspiration_type_id == 5 || rows.aspiration_type_id == 6) {
    in.aspiration = drive::PhysicsRowInput::Aspiration::kSupercharged;
  } else {
    in.aspiration = drive::PhysicsRowInput::Aspiration::kNatural;
  }
  in.boost_max_scale = rows.boost_scale_max;
  in.cylinders = (rows.cylinder_count > 0) ? rows.cylinder_count : 4;
  in.engine_inertia = rows.engine_inertia;

  in.mass_kg = rows.curb_mass_kg;
  in.weight_dist_front = rows.weight_dist_front;
  in.cog_height_m = rows.cog_height_m;
  in.wheelbase_m = rows.wheelbase_m;
  in.front_track_m = rows.front_track_width_m;
  in.rear_track_m = rows.rear_track_width_m;

  in.front_tyre_width_mm = rows.front_tire_width_mm;
  in.front_tyre_aspect = rows.front_tire_aspect;
  in.front_rim_diameter_in = rows.front_rim_diameter_in;
  in.rear_tyre_width_mm = rows.rear_tire_width_mm;
  in.rear_tyre_aspect = rows.rear_tire_aspect;
  in.rear_rim_diameter_in = rows.rear_rim_diameter_in;
  in.tyre_grip_scale = rows.tire_grip_scale;

  in.num_gears = std::clamp(rows.num_gears, 1, 8);
  for (size_t i = 0; i < 8u; ++i) {
    in.gear_ratios[i] = rows.gear_ratios[i + 1u];
  }
  in.reverse_gear = (std::fabs(rows.gear_ratios[0]) > 0.1) ? std::fabs(rows.gear_ratios[0]) : 3.40;
  in.final_drive = rows.final_drive;
  in.gear_shift_time = rows.gear_shift_time_s;
  if (rows.drivetrain_layout == 0) {
    in.drivetrain = drive::PhysicsRowInput::Drivetrain::kFwd;
  } else if (rows.drivetrain_layout == 2) {
    in.drivetrain = drive::PhysicsRowInput::Drivetrain::kAwd;
  } else {
    in.drivetrain = drive::PhysicsRowInput::Drivetrain::kRwd;
  }
  in.awd_rear_split = rows.awd_rear_torque_split;
  if (rows.diff_front_accel_lock > 0.0) in.front_lsd_accel = rows.diff_front_accel_lock;
  if (rows.diff_front_decel_lock > 0.0) in.front_lsd_decel = rows.diff_front_decel_lock;
  if (rows.diff_rear_accel_lock > 0.0) in.rear_lsd_accel = rows.diff_rear_accel_lock;
  if (rows.diff_rear_decel_lock > 0.0) in.rear_lsd_decel = rows.diff_rear_decel_lock;
  if (rows.diff_center_lock > 0.0) in.center_lsd_accel = rows.diff_center_lock;

  in.drag_cd = rows.drag_cd;
  in.frontal_area_m2 = rows.frontal_area_m2;
  in.front_downforce_n = rows.front_downforce_n;
  in.rear_downforce_n = rows.rear_downforce_n;

  in.brake_torque_nm = rows.brake_torque_nm;
  in.brake_torque_slider = rows.brake_torque_slider;
  in.brake_bias_front = rows.brake_bias_front;

  in.front_spring_rate_n_m = rows.front_spring_rate_n_per_m;
  in.rear_spring_rate_n_m = rows.rear_spring_rate_n_per_m;
  in.front_bump_rate_ns_m = rows.front_damper_bump;
  in.rear_bump_rate_ns_m = rows.rear_damper_bump;
  in.front_rebound_rate_ns_m = rows.front_damper_rebound;
  in.rear_rebound_rate_ns_m = rows.rear_damper_rebound;
  in.front_arb_rate_n_m = rows.front_arb_stiffness;
  in.rear_arb_rate_n_m = rows.rear_arb_stiffness;
  in.front_ride_height_m = rows.front_ride_height_m;
  in.rear_ride_height_m = rows.rear_ride_height_m;

  return in;
}

shift::catalog::CatalogFittedParts shell_fitted_to_catalog_parts(const CarFittedUpgrades& fitted) {
  shift::catalog::CatalogFittedParts out{};
  for (size_t i = 0; i < MultiGameShell::kConversionCategoryStart; ++i) {
    const auto cat = shell_category_to_catalog(static_cast<UpgradeCategory>(i));
    if (fitted.levels[i] > 0) {
      out.set_level(cat, fitted.levels[i]);
    }
    if (fitted.part_ids[i] != 0) {
      out.set_part(cat, static_cast<int64_t>(fitted.part_ids[i]));
    }
  }

  constexpr size_t kEngSwap = static_cast<size_t>(UpgradeCategory::kEngineSwap);
  constexpr size_t kDrvSwap = static_cast<size_t>(UpgradeCategory::kDrivetrainSwap);
  constexpr size_t kAspSwap = static_cast<size_t>(UpgradeCategory::kAspirationSwap);

  if (fitted.fitted_engine_swap_id > 0) {
    out.engine_swap_id = static_cast<int64_t>(fitted.fitted_engine_swap_id);
  } else if (fitted.part_ids[kEngSwap] != 0) {
    out.engine_swap_id = static_cast<int64_t>(fitted.part_ids[kEngSwap]);
  }

  if (fitted.part_ids[kDrvSwap] != 0) {
    out.drivetrain_swap_id = static_cast<int64_t>(fitted.part_ids[kDrvSwap]);
  } else if (fitted.fitted_drivetrain_swap == 0) {
    out.drivetrain_swap_id = static_cast<int64_t>(shift::catalog::DrivetrainSwapKind::kRWD);
  } else if (fitted.fitted_drivetrain_swap == 1) {
    out.drivetrain_swap_id = static_cast<int64_t>(shift::catalog::DrivetrainSwapKind::kFWD);
  } else if (fitted.fitted_drivetrain_swap == 2) {
    out.drivetrain_swap_id = static_cast<int64_t>(shift::catalog::DrivetrainSwapKind::kAWD);
  }

  if (fitted.part_ids[kAspSwap] != 0) {
    out.aspiration_swap_id = static_cast<int64_t>(fitted.part_ids[kAspSwap]);
  } else if (fitted.fitted_aspiration_swap == 0) {
    out.aspiration_swap_id = static_cast<int64_t>(shift::catalog::AspirationSwapKind::kNaturallyAspirated);
  } else if (fitted.fitted_aspiration_swap == 1) {
    out.aspiration_swap_id = static_cast<int64_t>(shift::catalog::AspirationSwapKind::kTwinTurbo);
  } else if (fitted.fitted_aspiration_swap == 2) {
    out.aspiration_swap_id = static_cast<int64_t>(shift::catalog::AspirationSwapKind::kSuperchargerDSC);
  }

  return out;
}

std::vector<ShellUpgradeOption> catalog_upgrades_to_shell_options(const shift::catalog::CatalogCarUpgrades& upg) {
  std::vector<ShellUpgradeOption> out;
  out.reserve(upg.options.size());
  std::array<int, MultiGameShell::kUpgradeCategoryCount> conv_seq{};

  for (const auto& opt : upg.options) {
    if (opt.is_stock || opt.level <= 0) continue;
    const UpgradeCategory shell_cat = catalog_category_to_shell(opt.category);
    const size_t cat_idx = static_cast<size_t>(shell_cat);
    const bool is_conv = MultiGameShell::is_conversion_category(shell_cat);

    ShellUpgradeOption sopt{};
    sopt.category = shell_cat;
    sopt.level = is_conv ? (++conv_seq[cat_idx]) : std::clamp(opt.level, 1, 4);
    sopt.part_id = static_cast<int32_t>(opt.part_id);
    sopt.label = opt.label.empty() ? std::string(MultiGameShell::upgrade_category_name(shell_cat)) : opt.label;
    sopt.description = opt.table_name;
    sopt.cost_cr = static_cast<uint64_t>(std::max<int32_t>(0, opt.price_cr));
    sopt.pi_delta = opt.pi_delta;
    sopt.power_scale = (opt.power_scale > 0.05) ? opt.power_scale : opt.torque_scale;
    sopt.mass_delta_kg = opt.mass_delta_kg;
    sopt.grip_scale = (opt.grip_scale > 0.05) ? opt.grip_scale : 1.0;
    sopt.is_conversion_swap = is_conv;

    if (opt.drivetrain_override.has_value()) {
      const int32_t drv = *opt.drivetrain_override;
      sopt.swap_drivetrain = (drv == 0) ? 1 : (drv == 2 ? 2 : 0);  // Shell: 0=RWD, 1=FWD, 2=AWD
    }
    if (opt.aspiration_override.has_value()) {
      const int32_t asp = *opt.aspiration_override;
      sopt.swap_aspiration = (asp == 1) ? 0 : ((asp == 5 || asp == 6) ? 2 : 1);  // Shell: 0=NA, 1=Turbo, 2=SC
    }
    if (opt.swap_engine_id.has_value()) {
      sopt.swap_engine_id = static_cast<int32_t>(*opt.swap_engine_id);
    }
    out.push_back(std::move(sopt));
  }
  return out;
}

drive::CarParams build_vehicle_params_from_catalog_detailed(
    const shift::catalog::IRacingCatalog* catalog, const shift::vfs::VirtualFileSystem& vfs,
    std::string_view media_name, const CarFittedUpgrades* fitted, const drive::MotorsportTuning* tuning,
    double physics_hz, std::string_view log_badge, WaveDVehicleBuildDetails* out_details, std::string* out_note) {
  const std::string lookup_media = strip_slod_suffix(media_name);
  const shift::catalog::CatalogFittedParts cat_fitted =
      fitted ? shell_fitted_to_catalog_parts(*fitted) : shift::catalog::CatalogFittedParts{};

  shift::catalog::CatalogCarPhysicsRows rows{};
  bool got_rows = false;
  if (catalog && !lookup_media.empty()) {
    got_rows = catalog->query_car_physics_rows(lookup_media, cat_fitted, rows, nullptr);
  }

  drive::PhysicsRowInput input = got_rows
                                     ? catalog_rows_to_physics_input(rows)
                                     : build_fallback_rows_from_summary(
                                           catalog ? catalog->find_car_by_media(lookup_media) : nullptr, lookup_media);

  std::array<float, 3> maxdata_extents{0.0f, 0.0f, 0.0f};
  const bool have_maxdata =
      load_maxdata_from_car_zip(vfs, lookup_media, input.collision_spheres, &maxdata_extents, rows);
  if (have_maxdata && maxdata_extents[0] > 0.2f && maxdata_extents[1] > 0.2f && maxdata_extents[2] > 0.5f) {
    input.body_half_extents = maxdata_extents;
  }

  drive::CarParams params;
  if ((got_rows && rows.loaded_from_db && !rows.values.empty()) || have_maxdata) {
    const cars::PhysicsSettings settings = catalog_physics_settings(vfs);
    params = drive::build_car_params_from_catalog_tables(input, rows.values, rows.curves, &settings, out_note);
  } else {
    params = drive::build_car_params_from_rows(input, out_note);
  }
  if (physics_hz >= 60.0) {
    params.physics_hz = physics_hz;
  }
  if (tuning) {
    drive::apply_motorsport_tuning_to_params(*tuning, params);
  }

  const std::array<float, 3> half_extents =
      (have_maxdata && maxdata_extents[0] > 0.2f && maxdata_extents[1] > 0.2f && maxdata_extents[2] > 0.5f)
          ? maxdata_extents
          : std::array<float, 3>{float(params.size.x * 0.5), float(params.size.y * 0.5), float(params.size.z * 0.5)};

  const double peak_hp = estimate_peak_hp(params, got_rows ? rows.peak_power_kw : input.peak_power_kw);
  const char* drv_lbl = drive_layout_label(params.layout);
  if (out_details) {
    out_details->half_extents = half_extents;
    out_details->offroad_front_grip = got_rows ? std::clamp(rows.offroad_grip_scale, 0.35, 1.50) : 1.0;
    out_details->offroad_rear_grip = got_rows ? std::clamp(rows.offroad_grip_scale, 0.35, 1.50) : 1.0;
    out_details->offroad_power = got_rows ? std::clamp(rows.offroad_power_scale, 0.45, 1.35) : 1.0;
    out_details->peak_hp = peak_hp;
    out_details->performance_index = got_rows ? rows.performance_index : 0;
    out_details->maxdata_spheres = params.body_collision.spheres.size();
    out_details->drive_label = drv_lbl;
    out_details->loaded_from_db = got_rows && rows.loaded_from_db;
  }
  if (!log_badge.empty()) {
    std::printf("[%.*s] car-physics-wave-d: %s mass=%.0fkg drive=%s gears=%zu hp=%.0f maxdata_spheres=%zu\n",
                int(log_badge.size()), log_badge.data(), lookup_media.c_str(), params.mass, drv_lbl,
                params.gears.size(), peak_hp, params.body_collision.spheres.size());
  }
  return params;
}

drive::CarParams build_vehicle_params_from_catalog(const shift::catalog::IRacingCatalog* catalog,
                                                   const shift::vfs::VirtualFileSystem& vfs,
                                                   std::string_view media_name, const CarFittedUpgrades* fitted,
                                                   const drive::MotorsportTuning* tuning,
                                                   std::array<float, 3>* out_half_extents, std::string* out_note) {
  WaveDVehicleBuildDetails details{};
  drive::CarParams params =
      build_vehicle_params_from_catalog_detailed(catalog, vfs, media_name, fitted, tuning, 0.0, {}, &details, out_note);
  if (out_half_extents) {
    *out_half_extents = details.half_extents;
  }
  return params;
}

void populate_shell_upgrades_for_car(const shift::catalog::IRacingCatalog* catalog, std::string_view media_name,
                                     MultiGameShell& shell) {
  if (!catalog || media_name.empty()) return;
  const std::string lookup = strip_slod_suffix(media_name);
  shift::catalog::CatalogCarUpgrades cat_upg{};
  if (!catalog->query_car_upgrades(lookup, cat_upg, nullptr) || cat_upg.options.empty()) {
    return;
  }
  auto shell_opts = catalog_upgrades_to_shell_options(cat_upg);
  if (!shell_opts.empty()) {
    shell.set_available_upgrades_for_car(std::string(media_name), std::move(shell_opts));
  }
}

void configure_race_director_checkpoints(race::RaceDirector& director, const race::IRacingLineProvider& line,
                                         bool is_cross_country) {
  const auto& pts = line.ai_line().points;
  if (pts.size() < 4u) return;
  const double half_w = is_cross_country ? 24.0 : 16.0;
  auto gates = race::RaceDirector::build_checkpoint_gates_from_spline(pts, 250.0, half_w, line.is_closed_circuit());
  director.set_checkpoint_gates(std::move(gates));
}

void sync_race_director_and_brains(race::RaceDirector& director,
                                   std::span<const std::unique_ptr<race::UnifiedSplineAiBrain>> brains,
                                   uint8_t ai_difficulty, bool rubberbanding) {
  const auto tier = static_cast<race::AiDifficultyTier>(std::clamp<uint8_t>(ai_difficulty, 0u, 7u));
  director.set_ai_difficulty(tier);
  director.set_rubberbanding(rubberbanding);
  for (size_t i = 0; i < brains.size(); ++i) {
    if (brains[i]) {
      director.sync_ai_brain(i, *brains[i]);
    }
  }
}

bool load_surface_table_from_vfs(const shift::vfs::VirtualFileSystem& vfs, drive::SurfacePhysicsTable& out) {
  std::vector<uint8_t> bytes;
  for (const auto path : {"media/physics/surfacetypes.xml", "media/physics/surfaceTypes.xml"}) {
    if (vfs.read_file(path, bytes, nullptr)) {
      return drive::parse_surface_types_xml(std::string(bytes.begin(), bytes.end()), out, nullptr);
    }
  }
  for (const auto member : {"surfacetypes.xml", "surfaceTypes.xml", "Physics/surfaceTypes.xml"}) {
    if (vfs.read_nested_member("media/physics.zip", member, bytes, nullptr)) {
      return drive::parse_surface_types_xml(std::string(bytes.begin(), bytes.end()), out, nullptr);
    }
  }
  out = drive::SurfacePhysicsTable::make_fh2_offroad_defaults();
  return false;
}

void apply_offroad_surface_mods_to_vehicle(drive::Vehicle& vehicle, const drive::SurfacePhysicsTable& surface_table,
                                           const drive::ConsumablesState& consumables,
                                           const drive::HandlingPolicyConfig& policy,
                                           const drive::Vehicle::DamageMods& persistent_sim_damage,
                                           bool sim_damage_enabled, bool is_fh2, const traffic::Roads* fh2_roads,
                                           double offroad_front_grip, double offroad_rear_grip, double offroad_power,
                                           float* out_offroad_01, uint8_t* out_audio_surface) {
  drive::DamageMods dmods{};
  if (sim_damage_enabled) {
    dmods = persistent_sim_damage;
    dmods.mechanical_damage = true;
    dmods.sputter_full_rate = true;
    if (policy.enable_thermal_wear || policy.enable_brake_fade) {
      const drive::DamageMods cmods = consumables.to_damage_mods();
      dmods.brake_power *= cmods.brake_power;
      dmods.brake_power_axle[0] *= cmods.brake_power_axle[0];
      dmods.brake_power_axle[1] *= cmods.brake_power_axle[1];
      for (size_t wi = 0; wi < 4u; ++wi) dmods.tyre_grip[wi] *= cmods.tyre_grip[wi];
    }
  } else {
    dmods =
        (policy.enable_thermal_wear || policy.enable_brake_fade) ? consumables.to_damage_mods() : drive::DamageMods{};
    dmods.mechanical_damage = false;
    dmods.sputter_full_rate = false;
  }

  uint8_t ground_surf_id = 0u;
  bool has_ground_surface = false;
  for (const auto& w : vehicle.wheels()) {
    if (w.contact && w.surface >= 0) {
      ground_surf_id = static_cast<uint8_t>(w.surface);
      has_ground_surface = true;
      break;
    }
  }
  const drive::SurfacePhysicsEntry& surf = surface_table.lookup(ground_surf_id);
  float offroad_01 = 0.0f;
  uint8_t audio_surf = 0u;
  classify_offroad_and_audio(surf, offroad_01, audio_surf);

  if (is_fh2 && !has_ground_surface && fh2_roads && !fh2_roads->roads().empty()) {
    const drive::Vec3 vp = vehicle.position();
    const auto rhit = fh2_roads->nearest(vp.x, vp.z, false, 36.0);
    if (rhit.road < 0 || rhit.distance > 15.0) {
      const float road_off = (rhit.road < 0) ? 1.0f : std::clamp(float((rhit.distance - 15.0) / 7.0), 0.0f, 1.0f);
      const drive::SurfacePhysicsEntry off_surf = surface_table.lookup_by_name(road_off > 0.60f ? "Vineyard" : "Dirt");
      offroad_01 = std::max(offroad_01, road_off * std::max(off_surf.dust_weight, 0.85f));
      audio_surf = 1u;
    }
  }

  // Vehicle::substep already applies Hit.grip and SurfaceTyre per wheel.
  (void)offroad_front_grip;
  (void)offroad_rear_grip;
  (void)offroad_power;

  vehicle.set_damage_mods(dmods);
  if (out_offroad_01) *out_offroad_01 = offroad_01;
  if (out_audio_surface) *out_audio_surface = audio_surf;
}

void WaveDRewindSidecarRing::clear() {
  entries_.clear();
  has_pre_rewind_ = false;
  pre_rewind_ = WaveDRewindSidecarEntry{};
}

void WaveDRewindSidecarRing::record(double sim_time_s, WaveDRewindSidecarEntry entry) {
  if (!entries_.empty() && sim_time_s - entries_.back().sim_time_s < MultiCarRewindBuffer::kSampleIntervalS * 0.9) {
    return;
  }
  entry.sim_time_s = sim_time_s;
  entries_.push_back(std::move(entry));
  while (entries_.size() > MultiCarRewindBuffer::kMaxHistoryFrames) {
    entries_.pop_front();
  }
}

void WaveDRewindSidecarRing::capture_pre_rewind(WaveDRewindSidecarEntry entry) {
  pre_rewind_ = std::move(entry);
  has_pre_rewind_ = true;
}

void WaveDRewindSidecarRing::truncate_after(double sim_time_s) {
  while (!entries_.empty() && entries_.back().sim_time_s > sim_time_s + 1e-4) {
    entries_.pop_back();
  }
  has_pre_rewind_ = false;
}

const WaveDRewindSidecarEntry* WaveDRewindSidecarRing::find_nearest(double sim_time_s) const {
  if (entries_.empty()) return nullptr;
  const WaveDRewindSidecarEntry* best = &entries_.front();
  double best_dt = std::fabs(best->sim_time_s - sim_time_s);
  for (const auto& e : entries_) {
    const double d = std::fabs(e.sim_time_s - sim_time_s);
    if (d < best_dt) {
      best_dt = d;
      best = &e;
    }
  }
  return best;
}

}  // namespace carview
