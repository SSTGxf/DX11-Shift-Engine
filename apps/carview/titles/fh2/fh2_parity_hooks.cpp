#include "titles/fh2/fh2_parity_hooks.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include "games/fh2/fh2_audio_master.h"
#include "games/fh2/fh2_transmission_upgrades.h"
#include "render/tod_post_sync.h"
#include "renderer.h"
#include "titles/fh2/fh2_audio_adapter.h"
#include "world/tod.h"

namespace carview {
namespace {

shift::games::fh2::Fh2TransmissionUpgradeTable& fh2_cached_transmissions() {
  static shift::games::fh2::Fh2TransmissionUpgradeTable inst;
  return inst;
}

}  // namespace

void init_fh2_parity_runtime(const shift::vfs::VirtualFileSystem& /*vfs*/, sqlite3* catalog_db,
                             std::string_view /*locale_code*/) {
  auto& transmissions = fh2_cached_transmissions();
  (void)transmissions.load(catalog_db);
  std::printf("[FH2] runtime-upgrades: transmission_rows=%zu\n", transmissions.size());
}

void apply_fh2_profile_upgrades(const shift::games::fh2::Fh2ActiveCarUpgrades& u, drive::CarParams& params) {
  if (!u.valid) return;
  if (u.curb_weight_kg > 400.0 && u.curb_weight_kg < 5000.0) params.mass = u.curb_weight_kg;
  if (u.sim_peak_torque_nm > 100.0 && u.sim_peak_torque_nm < 3000.0) {
    params.torque_scale = u.sim_peak_torque_nm * 1.03;
    params.engine_braking = std::max(params.engine_braking, u.sim_peak_torque_nm * 0.55);
  }
  if (u.sim_redline_rpm > 4000.0 && u.sim_redline_rpm < 14000.0) {
    params.redline_rpm = u.sim_redline_rpm;
    params.torque_curve_max_rpm = std::max(params.torque_curve_max_rpm, u.sim_redline_rpm);
    params.launch_rpm = std::max(params.launch_rpm, u.sim_redline_rpm * 0.62);
    params.engine_inertia *= 0.88;
  }
  if (const auto* tr = fh2_cached_transmissions().find(u.transmission_part_id)) {
    if (tr->gear_shift_time > 0.005 && tr->gear_shift_time < 0.8) params.gear_shift_time = tr->gear_shift_time;
    if (tr->final_drive_ratio > 1.5 && tr->final_drive_ratio < 7.0) params.final_drive = tr->final_drive_ratio;
    if (tr->ratios[0] < -0.5) params.reverse_gear = std::fabs(tr->ratios[0]);
    const int n_raw = std::clamp(tr->num_gears, 0, 8);
    const int n_fwd = n_raw > 0 && tr->ratios[n_raw] > 0.3 ? n_raw : std::max(0, n_raw - 1);
    if (n_fwd >= 4) {
      std::vector<double> g;
      g.reserve(static_cast<size_t>(n_fwd));
      for (int i = 1; i <= n_fwd; ++i) {
        if (tr->ratios[i] > 0.1) g.push_back(tr->ratios[i]);
      }
      if (g.size() >= 4u) params.gears = std::move(g);
    }
  }
  if (u.clutch_level >= 2) {
    const double cm = (u.clutch_level >= 3) ? 0.35 : 0.65;
    params.clutch_in_time *= cm;
    params.clutch_out_time *= cm;
  }
  if (params.gears.size() >= 7) {
    params.gear_shift_time = std::min(params.gear_shift_time, 0.06);
    params.clutch_in_time = std::min(params.clutch_in_time, 0.04);
    params.clutch_out_time = std::min(params.clutch_out_time, 0.08);
  }
  const int tc = std::clamp(u.tire_compound_level, 0, 3);
  const double grip_mult = 1.0 + 0.09 * double(tc);
  params.long_scale[0] *= grip_mult;
  params.long_scale[1] *= grip_mult;
  params.lat_scale[0] *= grip_mult;
  params.lat_scale[1] *= grip_mult;
  if (tc > 0) {
    params.brake_friction_scale *= (1.0 + 0.22 * double(tc));
    params.brake_torque_slider = std::min(1.0, params.brake_torque_slider + 0.12 * double(tc));
    params.front_brake_torque *= (1.0 + 0.24 * double(tc));
    params.rear_brake_torque *= (1.0 + 0.24 * double(tc));
    params.steer_max_gees *= (1.0 + 0.38 * double(tc));
    params.steer_min_lock *= (1.0 + 0.16 * double(tc));
  }
}

void apply_fh2_retail_render_calibration(const DriveConfig& cfg, const world::TodState& tod_state, PostSettings& ps) {
  if (cfg.exposure_given > 0.0) return;
  const float lights = std::clamp(tod_state.switch_on_lights, 0.0f, 1.0f);
  const float day_w = 1.0f - lights;
  // Luminous Mediterranean daylight EV target (matching Oracle Sisteron 130-142 luma)
  // while keeping nighttime cobalt balance untouched.
  const float max_exp = 1.05f + 0.35f * day_w;
  ps.auto_exposure = true;
  ps.exposure = std::clamp(ps.exposure + 0.24f * day_w, -0.35f, max_exp);
  ps.desaturate = std::clamp(ps.desaturate * (1.0f + 0.02f * day_w), 0.94f, 1.06f);
  ps.contrast = std::clamp(ps.contrast, 0.98f, 1.08f);
  ps.bloom_scale *= (1.0f - 0.18f * lights);
}

void apply_fh2_retail_tod_lighting(world::TodState& tod) {
  // Smooth continuous daylight & night weights across dusk/dawn/night with zero discontinuous cliffs.
  // Note: when tod.is_moon is true, tod.sun_dir stores the moon vector (above the horizon), not the sun.
  const float lights = std::clamp(tod.switch_on_lights, 0.0f, 1.0f);
  const float sun_elev = tod.is_moon ? 0.0f : std::clamp((tod.sun_dir[1] + 0.04f) / 0.24f, 0.0f, 1.0f);
  const float open_sky = 1.0f - std::clamp(active_tunnel_blend(), 0.0f, 1.0f);
  const float day_w = (1.0f - lights) * sun_elev * open_sky;
  const float night_w = tod.is_moon ? std::max(lights, 0.85f) : (lights * (1.0f - sun_elev));

  // Sun-drenched Mediterranean daylight: warm golden sun + airy hemisphere bounce so trees/cliffs
  // stay olive-green and limestone-lit (matching Oracle Sisteron ~130-142 luma) without black crush.
  const float sun_floor[3] = {2.15f * day_w, 1.92f * day_w, 1.56f * day_w};
  const float top_floor[3] = {0.42f * day_w, 0.52f * day_w, 0.62f * day_w};
  const float bot_floor[3] = {0.38f * day_w, 0.36f * day_w, 0.28f * day_w};
  const float amb_floor[3] = {0.32f * day_w, 0.34f * day_w, 0.32f * day_w};
  const float sun_scale = 1.0f + 0.85f * day_w;
  const float hemi_scale = 1.0f + 1.45f * day_w;

  for (int k = 0; k < 3; ++k) {
    const float warm_sun = (k == 0) ? 1.08f : ((k == 1) ? 1.01f : 0.88f);
    tod.sun_color[k] = std::max(tod.sun_color[k] * sun_scale * warm_sun, sun_floor[k]);
    tod.hl_top[k] = std::max(tod.hl_top[k] * hemi_scale, top_floor[k]);
    tod.hl_bottom[k] = std::max(tod.hl_bottom[k] * hemi_scale, bot_floor[k]);
    tod.car_hl_top[k] = std::max(tod.car_hl_top[k] * (1.0f + 1.15f * day_w), tod.hl_top[k] * 0.92f);
    tod.car_hl_bottom[k] = std::max(tod.car_hl_bottom[k] * (1.0f + 1.05f * day_w), tod.hl_bottom[k] * 0.95f);
    const float amb_cap = 0.28f + 0.36f * day_w;
    tod.ambient_color[k] = std::clamp(std::max(tod.ambient_color[k], amb_floor[k]), 0.0f, amb_cap);
  }

  // Luminous pale sunlit Mediterranean Riviera sky dome during day + rich cobalt-twilight sky at night.
  const float sky_blend = 0.68f * day_w;
  const float riviera_top[3] = {0.360f, 0.620f, 0.820f};
  const float riviera_bot[3] = {0.680f, 0.840f, 0.920f};
  const float night_blend = 0.58f * night_w;
  const float cobalt_top[3] = {0.018f, 0.044f, 0.105f};
  const float cobalt_bot[3] = {0.028f, 0.058f, 0.118f};
  const float night_hemi_top[3] = {0.072f, 0.105f, 0.175f};
  const float night_hemi_bot[3] = {0.038f, 0.046f, 0.065f};
  tod.sky_gain = std::clamp(tod.sky_gain, 1.0f + 0.22f * day_w, 1.45f);
  for (int k = 0; k < 3; ++k) {
    tod.atmo_top[k] = tod.atmo_top[k] * (1.0f - sky_blend) + riviera_top[k] * sky_blend;
    tod.atmo_bottom[k] = tod.atmo_bottom[k] * (1.0f - sky_blend) + riviera_bot[k] * sky_blend;
    if (night_blend > 0.001f) {
      tod.atmo_top[k] = tod.atmo_top[k] * (1.0f - night_blend) + cobalt_top[k] * night_blend;
      tod.atmo_bottom[k] = tod.atmo_bottom[k] * (1.0f - night_blend) + cobalt_bot[k] * night_blend;
      tod.hl_top[k] = std::max(tod.hl_top[k], night_hemi_top[k] * night_w);
      tod.hl_bottom[k] = std::max(tod.hl_bottom[k], night_hemi_bot[k] * night_w);
      tod.car_hl_top[k] = std::max(tod.car_hl_top[k], night_hemi_top[k] * 1.15f * night_w);
      tod.car_hl_bottom[k] = std::max(tod.car_hl_bottom[k], night_hemi_bot[k] * 1.10f * night_w);
    }
  }
  tod.far_coverage = std::min(tod.far_coverage, 0.50f + 0.50f * (1.0f - day_w));
  tod.far_back_coverage = std::min(tod.far_back_coverage, 0.44f + 0.56f * (1.0f - day_w));

  // Preserve bright sunlit Mediterranean clouds in daytime and cool cobalt-tinted clouds at night.
  for (int k = 0; k < 3; ++k) {
    const float cool = (k == 0) ? 0.94f : ((k == 1) ? 0.98f : 1.00f);
    const float warm = (k == 0) ? 1.00f : ((k == 1) ? 0.99f : 0.96f);
    const float n_tint =
        (k == 0) ? (1.0f - 0.42f * night_w) : ((k == 1) ? (1.0f - 0.22f * night_w) : (1.0f + 0.14f * night_w));
    const float n_cap = 1.0f - 0.72f * night_w;
    tod.far_dense[k] = std::clamp(std::max(tod.far_dense[k] * n_tint, 0.76f * cool * day_w), 0.0f, 0.98f * n_cap);
    tod.far_thin[k] = std::clamp(std::max(tod.far_thin[k] * n_tint, 0.96f * warm * day_w), 0.0f, 1.18f * n_cap);
    tod.far_back_dense[k] =
        std::clamp(std::max(tod.far_back_dense[k] * n_tint, 0.74f * cool * day_w), 0.0f, 0.96f * n_cap);
    tod.far_back_thin[k] =
        std::clamp(std::max(tod.far_back_thin[k] * n_tint, 0.94f * warm * day_w), 0.0f, 1.16f * n_cap);
    tod.close_dense_color[k] =
        std::clamp(std::max(tod.close_dense_color[k] * n_tint, 0.68f * cool * day_w), 0.0f, 0.92f * n_cap);
    tod.close_back_dense_color[k] =
        std::clamp(std::max(tod.close_back_dense_color[k] * n_tint, 0.66f * cool * day_w), 0.0f, 0.90f * n_cap);
    tod.close_thin_color[k] =
        std::clamp(std::max(tod.close_thin_color[k] * n_tint, 0.90f * warm * day_w), 0.0f, 1.12f * n_cap);
    tod.close_back_thin_color[k] =
        std::clamp(std::max(tod.close_back_thin_color[k] * n_tint, 0.88f * warm * day_w), 0.0f, 1.10f * n_cap);
  }

  // Luminous Mediterranean cast shadows with cool sky bounce (matching Oracle Slices 1 & 3 without black crush).
  const float shadow_floor[3] = {0.54f * day_w, 0.58f * day_w, 0.64f * day_w};
  for (int k = 0; k < 3; ++k) {
    tod.shadow_color[k] = std::max(tod.shadow_color[k], shadow_floor[k]);
  }
  tod.shadow_intensity = std::clamp(tod.shadow_intensity, 0.58f * day_w, 0.68f + 0.32f * (1.0f - day_w));
}

void export_fh2_profile_snapshot(shift::games::fh2::Fh2RetailProfileMirror& mirror, bool has_mirror,
                                 const std::string& active_car_label, double driven_m, double peak_spd_mps,
                                 const std::filesystem::path& out_dir, const std::filesystem::path& import_dir) {
  if (!has_mirror) {
    mirror.save.active_car_media = active_car_label;
    mirror.save.credits = 25000;
  }
  mirror.save.total_distance_m += driven_m;
  mirror.current_car_distance_m += driven_m;
  mirror.top_speed_mps = std::max(mirror.top_speed_mps, peak_spd_mps);
  std::string eerr;
  if (!shift::games::fh2::export_fh2_retail_profile(mirror, out_dir, import_dir, &eerr)) {
    std::fprintf(stderr, "[FH2] export_fh2_retail_profile warning: %s\n", eerr.c_str());
  }
}

void attach_fh2_parity_hooks(MultiGameHeadlessParityCallbacks& cb) {
  const size_t frames_per_step = static_cast<size_t>(std::max(1l, std::lround(drive::Vehicle::kStep * 48000.0)));
  cb.begin_live_audio_tap = [](const std::filesystem::path& wav_path, double duration_s, bool include_preroll) -> bool {
    Fh2LiveAudioAdapter* live = active_fh2_audio_adapter();
    if (!live || !live->fh2_active()) return false;
    if (include_preroll) live->set_music_gain(0.0f);
    live->enable_pcm_tap(wav_path, duration_s, include_preroll);
    return true;
  };
  cb.step_live_audio_tap = [frames_per_step](const drive::Vehicle& v) {
    if (Fh2LiveAudioAdapter* live = active_fh2_audio_adapter(); live && live->fh2_active()) {
      live->push_vehicle(v, false, false);
      live->step_offline_frames(frames_per_step);
    }
  };
  cb.flush_live_audio_tap = [](std::string* out_summary) -> bool {
    Fh2LiveAudioAdapter* live = active_fh2_audio_adapter();
    return live && live->fh2_active() && live->flush_pcm_tap(out_summary);
  };
  cb.postprocess_audio_wav = [](const std::filesystem::path& wav_path,
                                const std::vector<audio::LiveAudioTelemetry>& frames) {
    std::string merr;
    (void)shift::games::fh2::apply_fh2_retail_master_wav(wav_path, frames, drive::Vehicle::kStep, &merr);
  };
  cb.transform_physics_jsonl = [](const drive::Vehicle& v, std::string& line) {
    const double r_mean = 0.5 * (v.params().tyre_radius[0] + v.params().tyre_radius[2]);
    const double y_cg = v.position().y + (r_mean > 0.1 ? r_mean : 0.34);
    const auto yp = line.find("\"y\":");
    const auto zp = (yp != std::string::npos) ? line.find(",\"z\":", yp) : std::string::npos;
    if (yp != std::string::npos && zp != std::string::npos) {
      char ybuf[40];
      std::snprintf(ybuf, sizeof(ybuf), "\"y\":%.5f", y_cg);
      line.replace(yp, zp - yp, ybuf);
    }
  };
}

}  // namespace carview
