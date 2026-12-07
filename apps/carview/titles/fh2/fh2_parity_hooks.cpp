#include "titles/fh2/fh2_parity_hooks.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include "games/fh2/fh2_audio_master.h"
#include "games/fh2/fh2_transmission_upgrades.h"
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
  ps.auto_exposure = false;
  // Retail FH2 Mediterranean midday renders crisp & luminous (luma ~138); night blends to 1.20.
  ps.exposure = 1.94f - 0.74f * lights;
  if (lights > 0.05f) {
    ps.bloom_scale *= 0.85f;
  }
}

void apply_fh2_retail_tod_lighting(world::TodState& tod) {
  const float day_w = std::clamp(1.0f - tod.switch_on_lights, 0.0f, 1.0f);
  if (day_w <= 0.01f) return;
  // FH2 TimeOfDayA.xml stores SunColor/HLTopColour/HLBottomColour/AmbientColour in a lower linear
  // scale than the shared world + sky shaders expect; lift direct sun and hemisphere bounce to match
  // retail sunlit Mediterranean noon (~luma 135-142) while keeping sky_gain below Hable white-clip.
  const float sun_floor[3] = {2.50f * day_w, 2.30f * day_w, 1.96f * day_w};
  const float top_scale = 1.0f + 5.6f * day_w;
  const float bot_scale = 1.0f + 6.8f * day_w;
  const float top_floor[3] = {0.52f * day_w, 0.64f * day_w, 0.76f * day_w};
  const float bot_floor[3] = {0.64f * day_w, 0.59f * day_w, 0.50f * day_w};
  for (int k = 0; k < 3; ++k) {
    tod.sun_color[k] = std::max(tod.sun_color[k] * (1.0f + 1.8f * day_w), sun_floor[k]);
    tod.hl_top[k] = std::max(tod.hl_top[k] * top_scale, top_floor[k]);
    tod.hl_bottom[k] = std::max(tod.hl_bottom[k] * bot_scale, bot_floor[k]);
    tod.car_hl_top[k] = std::max(tod.car_hl_top[k] * (1.0f + 2.4f * day_w), tod.hl_top[k] * 0.80f);
    tod.car_hl_bottom[k] = std::max(tod.car_hl_bottom[k] * (1.0f + 2.6f * day_w), tod.hl_bottom[k] * 0.78f);
    tod.ambient_color[k] = std::max(tod.ambient_color[k], 0.64f * (tod.hl_top[k] + tod.hl_bottom[k]));
  }
  // Keep midday Mediterranean sky dome in luminous Riviera cyan-blue (without clipping to flat white).
  tod.sky_gain = std::clamp(tod.sky_gain, 1.05f, 1.28f);
  tod.atmo_top[0] = 0.10f * day_w + tod.atmo_top[0] * (1.0f - day_w);
  tod.atmo_top[1] = 0.42f * day_w + tod.atmo_top[1] * (1.0f - day_w);
  tod.atmo_top[2] = 0.70f * day_w + tod.atmo_top[2] * (1.0f - day_w);
  tod.atmo_bottom[0] = 0.34f * day_w + tod.atmo_bottom[0] * (1.0f - day_w);
  tod.atmo_bottom[1] = 0.68f * day_w + tod.atmo_bottom[1] * (1.0f - day_w);
  tod.atmo_bottom[2] = 0.82f * day_w + tod.atmo_bottom[2] * (1.0f - day_w);
  tod.far_coverage = std::min(tod.far_coverage, 0.42f + 0.58f * (1.0f - day_w));
  tod.far_back_coverage = std::min(tod.far_back_coverage, 0.36f + 0.64f * (1.0f - day_w));
  for (int k = 0; k < 3; ++k) {
    const float sky_tint = (k == 0) ? 0.84f : ((k == 1) ? 0.96f : 1.00f);
    tod.far_dense[k] = std::max(tod.far_dense[k], 0.72f * sky_tint * day_w);
    tod.far_thin[k] = std::max(tod.far_thin[k], 0.92f * sky_tint * day_w);
    tod.far_back_dense[k] = std::max(tod.far_back_dense[k], 0.70f * sky_tint * day_w);
    tod.far_back_thin[k] = std::max(tod.far_back_thin[k], 0.90f * sky_tint * day_w);
    tod.close_dense_color[k] = std::max(tod.close_dense_color[k], 0.62f * sky_tint * day_w);
    tod.close_back_dense_color[k] = std::max(tod.close_back_dense_color[k], 0.60f * sky_tint * day_w);
    tod.close_thin_color[k] = std::max(tod.close_thin_color[k], 0.84f * sky_tint * day_w);
    tod.close_back_thin_color[k] = std::max(tod.close_back_thin_color[k], 0.82f * sky_tint * day_w);
  }
  tod.shadow_color[0] = std::max(tod.shadow_color[0], 0.76f * day_w);
  tod.shadow_color[1] = std::max(tod.shadow_color[1], 0.82f * day_w);
  tod.shadow_color[2] = std::max(tod.shadow_color[2], 0.88f * day_w);
  tod.shadow_intensity = std::min(tod.shadow_intensity, 0.54f + 0.46f * (1.0f - day_w));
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
