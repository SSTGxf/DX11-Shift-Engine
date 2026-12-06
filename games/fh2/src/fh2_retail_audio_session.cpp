#include "games/fh2/fh2_retail_audio_session.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <thread>

#include "audio/engine_focus_dsp.h"
#include "audio/sfx_engine.h"
#include "audio/sources.h"
#include "audio/xma_decode.h"
#include "cars/sources.h"
#include "shift/core/io_utils.h"

namespace shift::games::fh2 {
namespace {

namespace fs = std::filesystem;

bool write_pcm16_stereo_wav(const fs::path& path, int rate, const std::vector<float>& stereo) {
  std::error_code ec;
  if (!path.parent_path().empty()) fs::create_directories(path.parent_path(), ec);
  std::ofstream ofs(path, std::ios::binary | std::ios::trunc);
  if (!ofs) return false;
  const uint32_t num_frames = static_cast<uint32_t>(stereo.size() / 2u);
  const uint32_t data_bytes = num_frames * 4u;
  const uint32_t riff_size = 36u + data_bytes;
  const uint16_t pcm_fmt = 1u, channels = 2u, block_align = 4u, bits = 16u;
  const uint32_t fmt_size = 16u, byte_rate = static_cast<uint32_t>(rate) * 4u;
  const uint32_t sr_u32 = static_cast<uint32_t>(rate);
  ofs.write("RIFF", 4);
  ofs.write(reinterpret_cast<const char*>(&riff_size), 4);
  ofs.write("WAVEfmt ", 8);
  ofs.write(reinterpret_cast<const char*>(&fmt_size), 4);
  ofs.write(reinterpret_cast<const char*>(&pcm_fmt), 2);
  ofs.write(reinterpret_cast<const char*>(&channels), 2);
  ofs.write(reinterpret_cast<const char*>(&sr_u32), 4);
  ofs.write(reinterpret_cast<const char*>(&byte_rate), 4);
  ofs.write(reinterpret_cast<const char*>(&block_align), 2);
  ofs.write(reinterpret_cast<const char*>(&bits), 2);
  ofs.write("data", 4);
  ofs.write(reinterpret_cast<const char*>(&data_bytes), 4);
  std::vector<int16_t> s16(stereo.size());
  for (size_t i = 0; i < stereo.size(); ++i) {
    const float v = std::clamp(stereo[i], -1.0f, 1.0f);
    s16[i] = static_cast<int16_t>(std::lrint(v * 32767.0f));
  }
  if (!s16.empty()) {
    ofs.write(reinterpret_cast<const char*>(s16.data()), static_cast<std::streamsize>(s16.size() * sizeof(int16_t)));
  }
  return ofs.good();
}

void decode_anthem_quad_stereo_48k(const fs::path& disc_root, const fs::path& cache_dir, std::vector<float>& out) {
  out.clear();
  const fs::path fsb = disc_root / "media" / "audio" / "tracks" / "Anthem" / "AMB_Quads_Stream.fsb";
  if (!fs::is_regular_file(fsb)) return;
  std::vector<float> front_st, rear_st;
  int fr_rate = 0, rr_rate = 0;
  if (!audio::decode_fsb_subsound_stereo(fsb, 10u, front_st, fr_rate, {}, cache_dir) || front_st.empty() ||
      fr_rate <= 0) {
    return;
  }
  (void)audio::decode_fsb_subsound_stereo(fsb, 11u, rear_st, rr_rate, {}, cache_dir);
  const size_t in_frames = front_st.size() / 2u;
  const size_t rr_frames = (rr_rate == fr_rate) ? (rear_st.size() / 2u) : 0u;
  const double ratio = double(fr_rate) / 48000.0;
  const size_t out_frames = std::max<size_t>(1u, static_cast<size_t>(std::llround(double(in_frames) / ratio)));
  out.resize(out_frames * 2u, 0.0f);
  for (size_t i = 0; i < out_frames; ++i) {
    const double src = double(i) * ratio;
    const size_t i0 = std::min(static_cast<size_t>(src), in_frames - 1u);
    const size_t i1 = (i0 + 1u) % in_frames;
    const float t = static_cast<float>(src - double(i0));
    float l = front_st[i0 * 2u] * (1.0f - t) + front_st[i1 * 2u] * t;
    float r = front_st[i0 * 2u + 1u] * (1.0f - t) + front_st[i1 * 2u + 1u] * t;
    if (rr_frames > 1u) {
      const size_t r0 = i0 % rr_frames;
      const size_t r1 = (r0 + 1u) % rr_frames;
      l += 0.7071f * (rear_st[r0 * 2u] * (1.0f - t) + rear_st[r1 * 2u] * t);
      r += 0.7071f * (rear_st[r0 * 2u + 1u] * (1.0f - t) + rear_st[r1 * 2u + 1u] * t);
    }
    out[i * 2u] = l;
    out[i * 2u + 1u] = r;
  }
  // Dual-shelf retail ambient contour matching AMB_Quads.fev + AMB_Default.fev air bed:
  // keeps -9.5 dB low-mid foundation + 0 dB upper-mid/high air shimmer (>= 1.4 kHz).
  constexpr double kPi = 3.14159265358979323846;
  const double w0 = 2.0 * kPi * 1400.0 / 48000.0;
  const double cw = std::cos(w0);
  const double alpha = std::sin(w0) / std::sqrt(2.0);
  const double a0 = 1.0 + alpha;
  const double b0 = ((1.0 + cw) * 0.5) / a0;
  const double b1 = -(1.0 + cw) / a0;
  const double b2 = b0;
  const double a1 = (-2.0 * cw) / a0;
  const double a2 = (1.0 - alpha) / a0;
  double x1[2] = {}, x2[2] = {}, y1[2] = {}, y2[2] = {};
  for (size_t i = 0; i < out_frames; ++i) {
    for (int ch = 0; ch < 2; ++ch) {
      const double x = double(out[i * 2u + size_t(ch)]);
      const double hi = b0 * x + b1 * x1[ch] + b2 * x2[ch] - a1 * y1[ch] - a2 * y2[ch];
      x2[ch] = x1[ch];
      x1[ch] = x;
      y2[ch] = y1[ch];
      y1[ch] = hi;
      out[i * 2u + size_t(ch)] = static_cast<float>(0.355 * x + 0.595 * hi);
    }
  }
}

void apply_fh2_master_contour(std::vector<float>& stereo, int rate) {
  // Xbox 360 HomeTheater mastering subsonic filter (38 Hz 1st-order HPF),
  // 68 Hz exhaust resonance (+3.2 dB, Q=1.2), and 500 Hz exterior mid-scoop (-1.7 dB, Q=1.0).
  constexpr double kPi = 3.14159265358979323846;
  const double dt = 1.0 / double(std::max(1, rate));
  const double rc = 1.0 / (2.0 * kPi * 38.0);
  const double hp_a = rc / (rc + dt);
  auto make_peak = [&](double fc, double gain_db, double q) {
    const double w0 = 2.0 * kPi * fc * dt;
    const double A = std::pow(10.0, gain_db / 40.0);
    const double alp = std::sin(w0) / (2.0 * q);
    const double cw = std::cos(w0);
    const double a0 = 1.0 + alp / A;
    return std::array<double, 5>{(1.0 + alp * A) / a0, (-2.0 * cw) / a0, (1.0 - alp * A) / a0, (-2.0 * cw) / a0,
                                 (1.0 - alp / A) / a0};
  };
  const auto eq1 = make_peak(68.0, 3.2, 1.2);
  const auto eq2 = make_peak(500.0, -1.7, 1.0);
  double hpx[2] = {}, hpy[2] = {};
  double s1x1[2] = {}, s1x2[2] = {}, s1y1[2] = {}, s1y2[2] = {};
  double s2x1[2] = {}, s2x2[2] = {}, s2y1[2] = {}, s2y2[2] = {};
  const size_t n = stereo.size() / 2u;
  for (size_t i = 0; i < n; ++i) {
    for (int ch = 0; ch < 2; ++ch) {
      const double x = double(stereo[i * 2u + size_t(ch)]);
      const double hp = hp_a * (hpy[ch] + x - hpx[ch]);
      hpx[ch] = x;
      hpy[ch] = hp;
      const double y1 = eq1[0] * hp + eq1[1] * s1x1[ch] + eq1[2] * s1x2[ch] - eq1[3] * s1y1[ch] - eq1[4] * s1y2[ch];
      s1x2[ch] = s1x1[ch];
      s1x1[ch] = hp;
      s1y2[ch] = s1y1[ch];
      s1y1[ch] = y1;
      const double y2 = eq2[0] * y1 + eq2[1] * s2x1[ch] + eq2[2] * s2x2[ch] - eq2[3] * s2y1[ch] - eq2[4] * s2y2[ch];
      s2x2[ch] = s2x1[ch];
      s2x1[ch] = y1;
      s2y2[ch] = s2y1[ch];
      s2y1[ch] = y2;
      stereo[i * 2u + size_t(ch)] = static_cast<float>(std::clamp(y2, -1.0, 1.0));
    }
  }
}

void balance_fh2_single_exhaust_pan(audio::EngineSound& snd) {
  for (auto& g : snd.groups) {
    if (g.name != "ExhaustL") continue;
    for (int v = 0; v < audio::kViews; ++v) {
      const double avg_lr = 0.5 * (g.pan_left[size_t(v)] + g.pan_right[size_t(v)]);
      g.pan_left[size_t(v)] = avg_lr;
      g.pan_right[size_t(v)] = avg_lr;
      if (g.has_pan_51[size_t(v)]) {
        auto& p5 = g.pan_51[size_t(v)];
        const double f_avg = 0.5 * (p5[0] + p5[1]);
        const double r_avg = 0.5 * (p5[3] + p5[4]);
        p5[0] = f_avg;
        p5[1] = f_avg;
        p5[3] = r_avg;
        p5[4] = r_avg;
      }
    }
  }
}

void copy_et_cmt_scales(const audio::EngineSound& snd, audio::VehicleAudioState& vst) {
  vst.trans_vol_scale = float(snd.transmission_volume);
  vst.shift_vol_scale = float(snd.shift_volume);
  vst.turbo_vol_scale = float(snd.turbo_volume);
  vst.sc_vol_scale = float(snd.supercharger_volume);
  vst.backfire_vol_scale = float(snd.backfire_volume);
  vst.burble_vol_scale = float(snd.burble_volume);
  vst.exh_noise_vol_scale = float(snd.exhaust_noise_volume);
  vst.susp_vol_scale = float(snd.suspension_volume);
  vst.ev_vol_scale = float(snd.electric_motor_volume);
  vst.num_cylinders = snd.num_cylinders;
  vst.blowoff_level = snd.blowoff_level;
  vst.blowoff_choice = snd.blowoff_choice;
  vst.burble_min_time_ms = float(snd.burble.min_time_ms);
  vst.burble_max_time_ms = float(snd.burble.max_time_ms);
  vst.burble_min_norm_rpm = float(snd.burble.min_rpm);
  vst.burble_max_norm_rpm = float(snd.burble.max_rpm);
  vst.burble_silence_weight = float(snd.burble.silence_weighting);
  if (snd.has_other_volumes) {
    const auto& ov = snd.other_volumes[static_cast<size_t>(audio::View::kFollow)];
    vst.view_wind_scale = float(ov.wind);
    vst.view_tyre_scale = float(ov.tires);
    vst.view_trans_scale = float(ov.transmission);
    vst.view_turbo_scale = float(ov.turbo);
    vst.view_sc_scale = float(ov.supercharger);
    vst.view_backfire_scale = float(ov.backfire);
    vst.view_burble_scale = float(ov.burble);
    vst.view_susp_scale = float(ov.suspension);
    vst.view_damage_scale = float(ov.engine_damage);
    vst.view_exh_noise_scale = float(ov.exhaust_noise);
    vst.view_ev_scale = float(ov.electric_motor);
    vst.view_lfe_scale = float(ov.engine_lfe);
    vst.view_refl_scale = float(ov.reflections);
  }
}

}  // namespace

Fh2RetailAudioSession::Fh2RetailAudioSession() = default;
Fh2RetailAudioSession::~Fh2RetailAudioSession() {
  engine_.stop();
}

void Fh2RetailAudioSession::load_anthem_acoustics(const fs::path& disc_root, const fs::path& cache_dir,
                                                  const drive::Vec3& spawn_pos) {
  std::string text;
  const fs::path rev_xml = disc_root / "media" / "tracks" / "Anthem" / "Anthem_reverb.xml";
  if (shift::core::read_text_file(rev_xml, text)) {
    std::vector<audio::ReverbTemplate> revs;
    if (audio::parse_reverb_xml(text, revs, nullptr) && !revs.empty()) {
      acoustics_.set_reverb_templates(std::move(revs));
    }
  }
  text.clear();
  const fs::path amb_xml = disc_root / "media" / "tracks" / "Anthem" / "Anthem_ambience.xml";
  if (shift::core::read_text_file(amb_xml, text)) {
    std::vector<audio::AmbienceTemplate> ambs;
    if (audio::parse_ambience_xml(text, ambs, nullptr) && !ambs.empty()) {
      acoustics_.set_ambience_templates(std::move(ambs));
    }
  }
  decode_anthem_quad_stereo_48k(disc_root, cache_dir, quad_amb_stereo_);
  quad_amb_cursor_ = 0u;
  const auto sample = acoustics_.evaluate(float(spawn_pos.x), float(spawn_pos.y), float(spawn_pos.z), 0.0f);
  engine_.set_acoustics_sample(sample);
}

bool Fh2RetailAudioSession::open(const fs::path& disc_root, const fs::path& cache_dir, const std::string& car_media,
                                 const Fh2ActiveCarUpgrades& upgrades, const drive::Vehicle& vehicle,
                                 std::string* note) {
  active_ = false;
  pcm_stereo_.clear();
  upgrades_ = upgrades;

  cars::Install install{};
  std::string err;
  if (!cars::discover_install(disc_root, {}, {}, install, &err)) {
    if (note) *note = "discover_install failed: " + err;
    return false;
  }
  audio::SoundFiles files;
  if (!files.open(install, &err)) {
    if (note) *note = "SoundFiles::open failed: " + err;
    return false;
  }

  const fs::path eff_cache = cache_dir.empty() ? (fs::temp_directory_path() / "shift_fh2_audio_cache") : cache_dir;
  auto baked = std::make_shared<audio::BakedSound>();
  const audio::UpgradeLevels lvls{upgrades.intake_level, upgrades.exhaust_level};
  if (!audio::decode_engine_sound_runtime(files, car_media, eff_cache, *baked, &err, lvls)) {
    if (note) *note = "decode_engine_sound_runtime(" + car_media + ") failed: " + err;
    return false;
  }

  balance_fh2_single_exhaust_pan(baked->loaded.sound);
  const auto& vp = vehicle.params();
  auto ep = std::make_unique<audio::EnginePlayer>(baked->loaded.sound, baked->table(), kSampleRate, vp.idle_rpm,
                                                  vp.redline_rpm, baked->intake_chuff());
  ep->master = kEngineMaster;
  ep->descriptor_scalar = audio::EnginePlayer::descriptor_dsp_scalar(upgrades.intake_level, upgrades.exhaust_level,
                                                                     upgrades.camshaft_level);
  ep->attach_owner(baked);
  engine_ptr_ = ep.get();
  baked_ = std::move(baked);

  (void)engine_.load_mixer_configs(disc_root);
  engine_.set_playback_system(audio::PlaybackSystem::kHomeTheater);
  engine_.set_master_volume(1.0f);
  engine_.set_mute(false);
  engine_.set_boot_muted(false);
  engine_.set_title_screen(false);
  engine_.set_radio_held(true);
  engine_.set_bus_level(audio::Bus::kMusic, 0.0f);
  engine_.activate_matrix_snapshot("FreeRoam");
  engine_.set_engine_player(std::move(ep));

  auto sfx = std::make_unique<audio::SfxEngine>(kSampleRate);
  sfx->set_engine_lfe_level(0.0f);  // Retail stereo downmix drops LFE channel (Q337).
  (void)sfx->load(disc_root, eff_cache, baked_->loaded.sound.burble.wavebank);
  engine_.set_sfx_engine(std::move(sfx));

  // Strict decode barrier before frame 0 so wind/tire/trans/burble voices are ready.
  const auto wait_start = std::chrono::steady_clock::now();
  while (engine_.sfx_decoding()) {
    if (std::chrono::steady_clock::now() - wait_start > std::chrono::seconds(45)) break;
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
  }

  load_anthem_acoustics(disc_root, eff_cache, vehicle.position());
  engine_.drain_commands_if_stopped();

  // Prewarm 40 steps (0.33s) at idle so snapshot fades, Focus DSP, and RMS ring settle cleanly.
  const auto u0 = build_engine_update(vehicle);
  const auto vst0 = build_vehicle_state(vehicle, u0);
  std::vector<float> scratch(2u * 400u, 0.0f);
  for (int i = 0; i < 40; ++i) {
    engine_.set_engine_input(u0);
    engine_.set_vehicle_state(vst0);
    engine_.render_offline(scratch.data(), 400);
  }

  prev_gear_ = vehicle.gear();
  prev_shifting_ = vehicle.shifting();
  pcm_stereo_.assign(2u * static_cast<size_t>(kPrerollFrames), 0.0f);
  active_ = true;
  if (note) {
    char buf[256];
    std::snprintf(buf, sizeof(buf), "fh2-retail-audio: car=%s L(%d/%d/%d) groups=%zu dsp=%.2f", car_media.c_str(),
                  upgrades.intake_level, upgrades.exhaust_level, upgrades.camshaft_level,
                  baked_->loaded.sound.groups.size(), engine_ptr_->descriptor_scalar);
    *note = buf;
  }
  return true;
}

audio::EnginePlayer::Update Fh2RetailAudioSession::build_engine_update(const drive::Vehicle& v) const {
  audio::EnginePlayer::Update u{};
  const double rpm = v.rpm();
  double thr = v.applied_throttle();
  if (v.shifting() && v.assists().shifting != 2) {
    thr = std::max(thr, v.shaped_input().throttle) * 0.75;
  }
  const double torque = v.engine_torque(rpm, thr);
  const double full = v.engine_torque(rpm, 1.0);
  const double closed = v.engine_torque(rpm, 0.0);
  u.rpm = rpm;
  u.throttle = thr;
  u.pos_torque = (torque > 0.0 && full > 0.0) ? (torque / full) : 0.0;
  u.neg_torque = (torque < 0.0 && closed < 0.0) ? (torque / closed) : 0.0;
  const double idle = std::max(1.0, v.params().idle_rpm);
  // Idle ECU governor maintains light positive combustion load at idle rather than zero-fuel decel coast.
  const double idle_blend =
      std::clamp((1.28 * idle - rpm) / (0.32 * idle), 0.0, 1.0) * (1.0 - std::clamp(thr, 0.0, 1.0));
  u.throttle = std::max(u.throttle, 0.16 * idle_blend);
  u.pos_torque = std::max(u.pos_torque, 0.28 * idle_blend);
  u.neg_torque *= std::clamp((rpm - 1.15 * idle) / (0.35 * idle), 0.0, 1.0);
  audio::reconcile_shift_fuel_cut(u.throttle, u.pos_torque, u.neg_torque, v.shifting(), float(v.applied_throttle()));
  u.view = audio::View::kFollow;
  u.clutch = 1.0 - v.clutch();
  const auto& vp = v.params();
  if (v.gear() >= 1 && static_cast<size_t>(v.gear() - 1) < vp.gears.size()) {
    u.gear_ratio = std::fabs(vp.gears[static_cast<size_t>(v.gear() - 1)] * vp.final_drive);
  }
  return u;
}

audio::VehicleAudioState Fh2RetailAudioSession::build_vehicle_state(const drive::Vehicle& v,
                                                                    const audio::EnginePlayer::Update& u) const {
  audio::VehicleAudioState vst{};
  const auto& vp = v.params();
  const drive::Vec3 p = v.position();
  const drive::Vec3 vel = v.velocity();
  const drive::Vec3 right = drive::rotate(v.orientation(), {1.0, 0.0, 0.0});
  vst.speed_mph = float(std::fabs(v.speed()) * 2.2369363);
  vst.top_speed_mph = 215.0f;
  vst.rpm = float(v.rpm());
  vst.idle_rpm = float(vp.idle_rpm);
  vst.redline_rpm = float(vp.redline_rpm);
  vst.throttle = float(v.applied_throttle());
  vst.engine_load = float(std::clamp(std::max(u.pos_torque, std::fabs(u.neg_torque)), 0.0, 1.0));
  vst.gear = v.gear();
  vst.gear_ratio = float(u.gear_ratio);
  vst.shifting = v.shifting();
  vst.clutch_pos = float(1.0 - v.clutch());
  vst.forced_induction = vp.has_turbo ? 1 : (vp.has_supercharger ? 2 : 0);
  vst.trans_level = std::clamp(upgrades_.transmission_level, 0, 3);
  vst.backfire_level = std::clamp(upgrades_.exhaust_level, 0, 3);
  vst.music_active = false;
  if (baked_) copy_et_cmt_scales(baked_->loaded.sound, vst);

  const auto& ws = v.wheels();
  for (int wi = 0; wi < 4; ++wi) {
    auto& wa = vst.wheels[static_cast<size_t>(wi)];
    const auto& w = ws[static_cast<size_t>(wi)];
    const double roll_dir = (w.omega != 0.0) ? w.omega : v.speed();
    wa.slip_ratio = float(roll_dir < 0.0 ? -w.slip_ratio : w.slip_ratio);
    wa.slip_angle = float(std::fabs(w.slip_angle));
    wa.slip_combined = float(std::hypot(w.slip_ratio, w.slip_angle));
    wa.wheel_rpm = float(w.omega * 9.5492966);
    const double sload = std::max(100.0, v.static_load(wi));
    wa.load = w.contact ? float(std::clamp(w.load / sload, 0.0, 2.0)) : 0.0f;
    wa.surface_group = 0;  // Paved Southern Europe road
    wa.surface_index = 0;
  }
  vst.listener_pos = {float(p.x), float(p.y), float(p.z)};
  vst.listener_vel = {float(vel.x), float(vel.y), float(vel.z)};
  vst.listener_right = {float(right.x), float(right.y), float(right.z)};
  vst.focus_car_pos = vst.listener_pos;
  vst.has_focus_car_pos = true;
  return vst;
}

void Fh2RetailAudioSession::step(const drive::Vehicle& vehicle, double dt_s) {
  if (!active_) return;
  const int cur_gear = vehicle.gear();
  if (engine_ptr_ && cur_gear != prev_gear_ && cur_gear >= 1 && prev_gear_ >= 1) {
    engine_ptr_->trigger_shift_boost(cur_gear > prev_gear_);
  }
  prev_gear_ = cur_gear;
  prev_shifting_ = vehicle.shifting();

  const auto u = build_engine_update(vehicle);
  if (engine_ptr_) {
    const double idle = std::max(1.0, vehicle.params().idle_rpm);
    const double ib = std::clamp((1.28 * idle - vehicle.rpm()) / (0.32 * idle), 0.0, 1.0) *
                      (1.0 - std::clamp(vehicle.applied_throttle(), 0.0, 1.0));
    engine_ptr_->master = kEngineMaster * (1.0 + 0.52 * ib);
  }
  const auto vst = build_vehicle_state(vehicle, u);
  engine_.set_engine_input(u);
  engine_.set_vehicle_state(vst);
  engine_.set_dynamics_speed(vst.speed_mph, vst.top_speed_mph);
  const drive::Vec3 p = vehicle.position();
  const drive::Vec3 f = drive::rotate(vehicle.orientation(), {0.0, 0.0, 1.0});
  const float hdg = float(std::atan2(f.x, f.z));
  engine_.set_listener_pose({float(p.x), float(p.y), float(p.z)}, hdg);
  engine_.set_acoustics_sample(acoustics_.evaluate(float(p.x), float(p.y), float(p.z), hdg));

  const int frames = std::max(1, int(std::lround(dt_s * double(kSampleRate))));
  const size_t at = pcm_stereo_.size();
  pcm_stereo_.resize(at + 2u * static_cast<size_t>(frames), 0.0f);
  engine_.render_offline(pcm_stereo_.data() + at, frames);
  if (!quad_amb_stereo_.empty()) {
    // Retail AmbientStatic high-frequency stereo quad bed (Rural Arid Front+Rear HPF'd), gentle speed rolloff.
    const float speed_atten = std::clamp(1.0f - (vst.speed_mph - 35.0f) / 40.0f, 0.55f, 1.0f);
    const float g = 0.75f * speed_atten;
    const size_t qframes = quad_amb_stereo_.size() / 2u;
    float* dst = pcm_stereo_.data() + at;
    for (int i = 0; i < frames; ++i) {
      const size_t qi = quad_amb_cursor_ % qframes;
      dst[i * 2] = std::clamp(dst[i * 2] + quad_amb_stereo_[qi * 2u] * g, -1.0f, 1.0f);
      dst[i * 2 + 1] = std::clamp(dst[i * 2 + 1] + quad_amb_stereo_[qi * 2u + 1u] * g, -1.0f, 1.0f);
      ++quad_amb_cursor_;
    }
  }
}

bool Fh2RetailAudioSession::write_wav(const fs::path& wav_path, std::string* summary) const {
  if (!active_ || pcm_stereo_.empty()) return false;
  // Trim the trailing preroll frames so total WAV duration matches simulation duration exactly.
  const size_t trim = 2u * static_cast<size_t>(kPrerollFrames);
  const size_t keep = (pcm_stereo_.size() > trim) ? (pcm_stereo_.size() - trim) : pcm_stereo_.size();
  std::vector<float> out(pcm_stereo_.begin(), pcm_stereo_.begin() + static_cast<std::ptrdiff_t>(keep));
  apply_fh2_master_contour(out, kSampleRate);
  if (!write_pcm16_stereo_wav(wav_path, kSampleRate, out)) return false;
  if (summary) {
    char buf[160];
    std::snprintf(buf, sizeof(buf), "fh2-retail-wav: wrote %s (%zu frames, %.3fs @ %d Hz)", wav_path.string().c_str(),
                  out.size() / 2u, double(out.size() / 2u) / double(kSampleRate), kSampleRate);
    *summary = buf;
  }
  return true;
}

}  // namespace shift::games::fh2
