#include "titles/fh2/fh2_freeroam_activities.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdio>

#include "freeroam/board_smash.h"
#include "runtime/game_session.h"
#include "shift/core/string_utils.h"
#include "titles/fh2/fh2_parity_hooks.h"
#include "wave_d_physics_bridge.h"

namespace carview {
namespace {

using shift::core::lower_ascii;

std::string extract_trailing_digits(std::string_view id) {
  std::string num;
  for (size_t i = id.size(); i-- > 0;) {
    const unsigned char c = static_cast<unsigned char>(id[i]);
    if (std::isdigit(c)) {
      num.insert(num.begin(), static_cast<char>(c));
    } else if (!num.empty()) {
      break;
    }
  }
  return num;
}

std::string strip_leading_zeros(std::string_view num) {
  size_t i = 0;
  while (i + 1u < num.size() && num[i] == '0') ++i;
  return std::string(num.substr(i));
}

int class_id_for_fh2_pi(int pi) {
  if (pi <= 500) return 0;  // D
  if (pi <= 600) return 1;  // C
  if (pi <= 700) return 2;  // B
  if (pi <= 800) return 3;  // A
  if (pi <= 900) return 4;  // S1
  if (pi <= 998) return 5;  // S2
  return 6;                 // X
}

garage::Car* find_active_garage_car(shift::games::fh2::Fh2OpenWorldSession& sess,
                                    const shift::catalog::IRacingCatalog* cat, std::string_view active_media) {
  auto& g = sess.garage();
  if (garage::Car* sel = g.find(g.selected)) return sel;
  if (cat && !active_media.empty()) {
    if (const auto* cc = cat->find_car_by_media(active_media)) {
      for (auto& gc : g.cars) {
        if (gc.car_id == int64_t(cc->id)) {
          g.selected = gc.id;
          return &gc;
        }
      }
    }
  }
  return g.cars.empty() ? nullptr : &g.cars.front();
}

}  // namespace

std::string localize_fh2_speed_camera_name(const GameSession& s, std::string_view raw_id, int scoreboard_id,
                                           bool is_zone, std::string_view fallback) {
  auto try_key = [&](const std::string& key) -> std::string {
    if (key.empty()) return {};
    if (auto resolved = s.loc.resolve(key); resolved && !resolved->empty()) {
      if (!shift::catalog::StringTableResolver::is_unresolved_key(*resolved)) return *resolved;
    }
    return {};
  };

  if (std::string hit = try_key(std::string(raw_id)); !hit.empty()) return hit;
  const std::string digits = extract_trailing_digits(raw_id);
  const std::string trimmed = digits.empty() ? std::string() : strip_leading_zeros(digits);
  if (scoreboard_id > 0) {
    const std::string sid = std::to_string(scoreboard_id);
    for (const char* pfx : {is_zone ? "IDS_AverageSpeed_" : "IDS_SpeedCamera_",
                            is_zone ? "IDS_SpeedZone_" : "IDS_SpeedTrap_", "IDS_SpeedCamera_"}) {
      if (std::string hit = try_key(std::string(pfx) + sid); !hit.empty()) return hit;
    }
  }
  if (!digits.empty()) {
    for (const std::string& n : {digits, trimmed}) {
      for (const char* pfx : {is_zone ? "IDS_SpeedCameraZone_" : "IDS_SpeedCamera_",
                              is_zone ? "IDS_SpeedZone_" : "IDS_SpeedTrap_", "IDS_AverageSpeed_"}) {
        if (std::string hit = try_key(std::string(pfx) + n); !hit.empty()) return hit;
      }
    }
    return (is_zone ? "SPEED ZONE " : "SPEED TRAP ") + trimmed;
  }
  if (!fallback.empty()) {
    std::string fb = s.resolve_localized_text(fallback, fallback);
    const std::string low = lower_ascii(fb);
    if (low.rfind("speedcamera ", 0) == 0) {
      return "SPEED TRAP " + strip_leading_zeros(fb.substr(12));
    }
    return fb;
  }
  return is_zone ? "SPEED ZONE" : "SPEED TRAP";
}

void hide_fh2_smashed_bonus_boards(GameSession& s, const shift::games::fh2::Fh2OpenWorldSession& sess) {
  if (s.showroom_mode || !s.backend) return;
  const auto& boards = sess.catalog().bonus_boards;
  const auto& smashed = sess.collectibles().board_smashed_flags();
  Showroom* sr = s.sys.gpu_host.showroom();
  for (size_t bi = 0; bi < boards.size() && bi < smashed.size(); ++bi) {
    if (smashed[bi] == 0u) continue;
    const double bx = boards[bi].position[0];
    const double bz = boards[bi].position[2];
    const double gy = sample_fh2_safe_road_ground_y(s.backend->collision(), bx, bz, boards[bi].position[1]);
    const std::array<float, 3> bpos{float(bx), float(gy), float(bz)};
    if (sr) (void)sr->hide_world_props_near(bpos, 3.5f, /*persistent=*/true, /*broad=*/true);
    if (s.smash_world_loaded) s.smash_world.record_hidden_prop(bpos, 3.5f);
  }
}

bool handle_fh2_bonus_board_smash(GameSession& s, const shift::games::fh2::Fh2OpenWorldSession& sess, size_t board_idx,
                                  std::vector<BoardDebrisParticle>& board_debris, uint64_t& debris_rng_state,
                                  Fh2SkillChainTracker& skill_chain, Fh2LiveAudioAdapter& audio_bridge,
                                  float& toast_timer, std::string& toast_title, std::string& toast_detail) {
  const auto& boards = sess.collectibles().boards();
  if (board_idx >= boards.size() || s.sys.vehicles.empty() || !s.backend) return false;
  const auto& bd = boards[board_idx];
  const double gy =
      sample_fh2_safe_road_ground_y(s.backend->collision(), bd.position[0], bd.position[2], bd.position[1]);
  const std::array<float, 3> ground_pos{float(bd.position[0]), float(gy), float(bd.position[2])};
  const std::array<float, 3> burst_pos{ground_pos[0], ground_pos[1] + 0.9f, ground_pos[2]};

  // 1. Hide intact static billboard prop on GPU and record persistent hidden sphere (FH1 pattern).
  if (Showroom* sr = s.sys.gpu_host.showroom()) {
    (void)sr->hide_world_props_near(ground_pos, 3.5f, /*persistent=*/true, /*broad=*/true);
  }
  if (s.smash_world_loaded) s.smash_world.record_hidden_prop(ground_pos, 3.5f);

  // 2. Apply shared FH1-derived 20 kg break deceleration impulse to player car.
  drive::Vehicle& veh = *s.sys.vehicles[0];
  const drive::Vec3 pvel = veh.velocity();
  const auto imp = freeroam::compute_board_break_impulse({pvel.x, pvel.y, pvel.z}, veh.params().mass);
  if (std::hypot(imp[0], imp[2]) > 1e-3) {
    veh.apply_impulse(veh.centre_of_mass(), {imp[0], imp[1], imp[2]}, 0.0);
  }

  // 3. Spawn physical shatter meshes + wooden/gold splinters + spark/dust burst.
  const std::array<float, 3> pvel_f{float(pvel.x), float(pvel.y), float(pvel.z)};
  if (s.smash_world_loaded) {
    const float cy = std::cos(float(bd.yaw_rad));
    const float sy = std::sin(float(bd.yaw_rad));
    (void)s.smash_world.spawn_flyer_shatter(ground_pos, {cy, 0.0f, -sy}, {0.0f, 1.0f, 0.0f}, {sy, 0.0f, cy}, pvel_f);
  }
  spawn_board_splinter_burst(board_debris, debris_rng_state, burst_pos, pvel_f, float(gy));
  s.particle_sys.spawn_burst("sparkscollision", burst_pos, {0.0f, 1.0f, 0.0f}, pvel_f, 18, 1.25f, float(gy));
  s.particle_sys.spawn_burst("dust1", burst_pos, {0.0f, 1.0f, 0.0f}, pvel_f, 14, 1.10f, float(gy));

  // 4. Trigger audio stinger + skill chain + HUD notification copy.
  audio_bridge.trigger_freeroam_stinger(shift::games::fh2::Fh2FreeroamStinger::kBoardSmash);
  toast_timer = 4.0f;
  const int smashed_now = sess.collectibles().boards_smashed();
  const int total_now = sess.collectibles().total_boards();
  if (bd.kind == shift::games::fh2::Fh2BonusBoardKind::kFastTravel) {
    const int64_t ft_cost = sess.fast_travel_cost_cr();
    toast_title = "FAST TRAVEL DISCOUNT  -  BONUS BOARD SMASHED";
    char bdet[128];
    std::snprintf(bdet, sizeof(bdet), "FAST TRAVEL COST: %s CR  //  BOARDS %d / %d",
                  format_comma_int(int(ft_cost)).c_str(), smashed_now, total_now);
    toast_detail = bdet;
  } else {
    const int xp_val = (bd.xp_value > 0) ? bd.xp_value : 5000;
    toast_title = "+" + format_comma_int(xp_val) + " XP  -  BONUS BOARD SMASHED";
    char bdet[96];
    std::snprintf(bdet, sizeof(bdet), "BOARDS SMASHED: %d / %d", smashed_now, total_now);
    toast_detail = bdet;
  }
  skill_chain.set_perk_max_mult_bonus(sess.progression().perks().skill_chain_multiplier_bonus());
  skill_chain.award_skill("BONUS BOARD", 1000, 0.50);
  return true;
}

void trigger_fh2_speed_activity_audio_and_flash(GameSession& s, const freeroam::SpeedActivityEvent& sev,
                                                std::vector<Fh2SpeedTrapInstance>& speed_traps,
                                                Fh2LiveAudioAdapter& audio_bridge) {
  if (sev.kind == freeroam::SpeedActivityEvent::kTrapTriggered) {
    const double kmh = sev.speed_mph * 1.609344;
    for (auto& trap : speed_traps) {
      if (trap.id != sev.id) continue;
      trap.triggered = true;
      trap.best_kmh = std::max(trap.best_kmh, kmh);
      const std::array<float, 3> flash_pos{float(trap.road_center[0]), float(trap.road_center[1] + 2.2),
                                           float(trap.road_center[2])};
      s.particle_sys.trigger_speed_camera_flash(flash_pos);
      break;
    }
    audio_bridge.trigger_freeroam_stinger(sev.is_new_pb ? shift::games::fh2::Fh2FreeroamStinger::kSpeedTrapPb
                                                        : shift::games::fh2::Fh2FreeroamStinger::kSpeedTrapFlash);
  } else if (sev.kind == freeroam::SpeedActivityEvent::kZoneCompleted) {
    audio_bridge.trigger_freeroam_stinger(sev.is_new_pb ? shift::games::fh2::Fh2FreeroamStinger::kSpeedTrapPb
                                                        : shift::games::fh2::Fh2FreeroamStinger::kSpeedTrapFlash);
  }
}

void cancel_fh2_speed_zone_on_rewind(shift::games::fh2::Fh2OpenWorldSession* sess) {
  if (!sess) return;
  if (auto* st = sess->collectibles().speed_tracker()) {
    st->cancel_active();
  }
}

void drain_fh2_async_world_for_teleport(GameSession& s) {
  s.sys.gpu_host.shutdown_async_world_stream();
  s.sys.renderer.wait_idle();
}

bool try_fh2_retail_hub_spawn(std::string_view hub_name, std::array<double, 3>& out_pos, double& out_heading_rad) {
  const std::string lo = lower_ascii(hub_name);
  // Montellino Hub fast-travel paved apron pose (just outside the HORIZON concrete corner,
  // facing -120.3 deg WSW across the open vineyard crest; matches retail Hub fast-travel exit).
  if (lo == "montellino" || lo == "montichello") {
    out_pos = {8885.0, 154.2, -2863.2};
    out_heading_rad = -2.10;
    return true;
  }
  std::array<float, 3> hpos{};
  float hhead = 0.0f;
  if (!world::try_hub_spawn_for_name(hub_name, hpos, &hhead)) return false;
  out_pos = {double(hpos[0]), double(hpos[1]), double(hpos[2])};
  out_heading_rad = double(hhead);
  return true;
}

double sample_fh2_safe_road_ground_y(const world::ICollisionWorld& col, double x, double z, double ref_y) {
  double hit_y = ref_y;
  if (!col.sample_height(x, z, hit_y) || !std::isfinite(hit_y)) return ref_y;
  if (std::fabs(ref_y) > 0.01 && std::fabs(hit_y - ref_y) > 4.0) return ref_y;
  return hit_y;
}

void finalize_fh2_teleport_camera_and_state(GameSession& s, shift::games::fh2::Fh2OpenWorldSession* sess,
                                            Fh2LiveAudioAdapter& audio_bridge, std::string_view hub_name,
                                            bool play_audio_cue) {
  if (!s.sys.vehicles.empty()) {
    s.sys.cam_rig.reset_smoothing(*s.sys.vehicles[0]);
    s.sys.drive_cam.reset();
  }
  s.sys.has_vehicle_poses_before = false;
  if (!hub_name.empty()) {
    s.current_hub_name = std::string(hub_name);
    s.track_label = s.default_world + " (" + s.current_hub_name + ")";
    if (sess) sess->set_active_hub(lower_ascii(hub_name));
  }
  if (sess) {
    if (s.has_tod) sess->set_tod_hour(float(s.tod_clock.hour()));
    hide_fh2_smashed_bonus_boards(s, *sess);
  }
  if (play_audio_cue) {
    audio_bridge.trigger_freeroam_stinger(shift::games::fh2::Fh2FreeroamStinger::kFastTravel);
  }
}

bool fh2_is_car_owned_in_garage(const shift::games::fh2::Fh2OpenWorldSession* sess,
                                const shift::catalog::IRacingCatalog* cat, int64_t car_id) {
  if (!sess) return false;
  for (const auto& gc : sess->garage().cars) {
    if (gc.car_id == car_id) return true;
  }
  if (cat) {
    if (const auto* cc = cat->find_car(car_id)) {
      if (!cc->media_name.empty() && lower_ascii(cc->media_name) == lower_ascii(sess->active_car_media())) {
        return true;
      }
    }
  }
  return false;
}

bool fh2_extract_saved_upgrades(const garage::Car& gcar, CarFittedUpgrades& out) {
  out = CarFittedUpgrades{};
  bool any = false;
  for (size_t i = 0; i < out.levels.size(); ++i) {
    const std::string key = "ShellUpg_" + std::to_string(i);
    if (const auto it = gcar.slots.find(key); it != gcar.slots.end() && it->second > 0) {
      out.levels[i] = static_cast<int>(it->second);
      any = true;
    }
    const std::string pid_key = "ShellPart_" + std::to_string(i);
    if (const auto it = gcar.slots.find(pid_key); it != gcar.slots.end() && it->second > 0) {
      out.part_ids[i] = static_cast<int32_t>(it->second);
    }
  }
  if (const auto it = gcar.slots.find("ShellEngSwap"); it != gcar.slots.end() && it->second >= 0) {
    out.fitted_engine_swap_id = static_cast<int32_t>(it->second);
    any = true;
  }
  if (const auto it = gcar.slots.find("ShellDriveSwap"); it != gcar.slots.end() && it->second >= 0) {
    out.fitted_drivetrain_swap = static_cast<int>(it->second);
    any = true;
  }
  if (const auto it = gcar.slots.find("ShellAspSwap"); it != gcar.slots.end() && it->second >= 0) {
    out.fitted_aspiration_swap = static_cast<int>(it->second);
    any = true;
  }
  return any;
}

void fh2_store_fitted_upgrades(const CarFittedUpgrades& fitted, int active_pi, std::string_view /*game_id*/,
                               garage::Car& gcar) {
  for (size_t i = 0; i < fitted.levels.size(); ++i) {
    const std::string key = "ShellUpg_" + std::to_string(i);
    const std::string pid_key = "ShellPart_" + std::to_string(i);
    if (fitted.levels[i] > 0) {
      gcar.slots[key] = int64_t(fitted.levels[i]);
    } else {
      gcar.slots.erase(key);
    }
    if (fitted.part_ids[i] > 0) {
      gcar.slots[pid_key] = int64_t(fitted.part_ids[i]);
    } else {
      gcar.slots.erase(pid_key);
    }
  }
  if (fitted.fitted_engine_swap_id >= 0)
    gcar.slots["ShellEngSwap"] = int64_t(fitted.fitted_engine_swap_id);
  else
    gcar.slots.erase("ShellEngSwap");
  if (fitted.fitted_drivetrain_swap >= 0)
    gcar.slots["ShellDriveSwap"] = int64_t(fitted.fitted_drivetrain_swap);
  else
    gcar.slots.erase("ShellDriveSwap");
  if (fitted.fitted_aspiration_swap >= 0)
    gcar.slots["ShellAspSwap"] = int64_t(fitted.fitted_aspiration_swap);
  else
    gcar.slots.erase("ShellAspSwap");
  if (active_pi >= 100) {
    gcar.performance_index = std::clamp(double(active_pi) / 1000.0, 0.1, 1.0);
    gcar.class_id = class_id_for_fh2_pi(active_pi);
  }
}

void sync_fh2_shell_persistence(GameSession& s, shift::games::fh2::Fh2OpenWorldSession& sess,
                                const ShellStepResult& sres, Fh2LiveAudioAdapter& audio_bridge) {
  if (sres.unlock_fh2_perk_id >= 0) {
    audio_bridge.trigger_freeroam_stinger(shift::games::fh2::Fh2FreeroamStinger::kPerkUnlock);
  }
  if ((sres.apply_custom_livery || sres.apply_livery) && !s.sys.car_paints.empty()) {
    sess.set_active_paint_rgb(s.sys.car_paints[0]);
  }
  if (sres.apply_tuning || sres.dirty_physics_rebuild || sres.save_requested) {
    if (garage::Car* gcar = find_active_garage_car(sess, s.catalog.get(), s.car_stats.media_name)) {
      fh2_store_fitted_upgrades(s.sys.game_shell.fitted_upgrades(), s.sys.game_shell.active_car_pi(), s.game_id, *gcar);
      if (sres.apply_tuning) {
        sess.car_tunes()[gcar->id] = s.sys.tuning;
      }
    }
  }
  sync_fh2_exit_state(s, sess);
}

void sync_fh2_exit_state(const GameSession& s, shift::games::fh2::Fh2OpenWorldSession& sess) {
  if (!s.car_stats.media_name.empty()) sess.set_active_car_media(s.car_stats.media_name);
  if (!s.current_hub_name.empty()) sess.set_active_hub(lower_ascii(s.current_hub_name));
  if (s.has_tod) sess.set_tod_hour(float(s.tod_clock.hour()));
}

void apply_fh2_saved_car_upgrades_and_tune(GameSession& s, const shift::games::fh2::Fh2SaveState& save,
                                           shift::games::fh2::Fh2RetailProfileMirror& retail_mirror) {
  const garage::Car* gcar = save.garage.find(save.garage.selected);
  if (!gcar || !s.catalog) return;
  CarFittedUpgrades fitted{};
  const bool has_shell_upg = fh2_extract_saved_upgrades(*gcar, fitted);
  const auto tune_it = save.car_tunes.find(gcar->id);
  const bool has_tune = (tune_it != save.car_tunes.end());
  if (has_tune) s.sys.tuning = tune_it->second;
  if (has_shell_upg || has_tune) {
    WaveDVehicleBuildDetails pdet{};
    s.sys.base_params = build_vehicle_params_from_catalog_detailed(
        s.catalog.get(), s.vfs, s.car_stats.media_name, has_shell_upg ? &fitted : nullptr,
        has_tune ? &s.sys.tuning : nullptr, s.sys.handling_policy.substep_hz, s.badge, &pdet);
    s.player_offroad_front_grip = pdet.offroad_front_grip;
    s.player_offroad_rear_grip = pdet.offroad_rear_grip;
    s.player_offroad_power = pdet.offroad_power;
    if (!s.sys.car_half_extents.empty()) s.sys.car_half_extents[0] = pdet.half_extents;
    if (!s.sys.car_offroad_front_grip.empty()) s.sys.car_offroad_front_grip[0] = pdet.offroad_front_grip;
    if (!s.sys.car_offroad_rear_grip.empty()) s.sys.car_offroad_rear_grip[0] = pdet.offroad_rear_grip;
    if (!s.sys.car_offroad_power.empty()) s.sys.car_offroad_power[0] = pdet.offroad_power;
    if (has_shell_upg) return;
  }
  const auto* stock_cc = s.catalog->find_car(gcar->car_id);
  if (!stock_cc && !s.car_stats.media_name.empty()) stock_cc = s.catalog->find_car_by_media(s.car_stats.media_name);
  if (!stock_cc || gcar->class_id <= stock_cc->class_id) return;
  const int steps = std::clamp(gcar->class_id - stock_cc->class_id, 1, 3);
  shift::games::fh2::Fh2ActiveCarUpgrades u{};
  u.valid = true;
  u.curb_weight_kg = std::max(900.0, s.sys.base_params.mass * (1.0 - 0.11 * double(steps)));
  u.sim_peak_torque_nm = s.sys.base_params.torque_scale * (1.0 + 0.48 * double(steps));
  u.sim_redline_rpm = std::min(10000.0, s.sys.base_params.redline_rpm + 500.0 * double(steps));
  u.intake_level = u.exhaust_level = u.camshaft_level = std::min(3, 1 + steps);
  u.clutch_level = u.transmission_level = 3;
  u.tire_compound_level = 1;
  apply_fh2_profile_upgrades(u, s.sys.base_params);
  retail_mirror.active_car_upgrades = u;
}

}  // namespace carview
