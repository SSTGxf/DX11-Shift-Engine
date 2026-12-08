#include "games/fh2/fh2_live_audio_engine.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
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

constexpr double kPi = 3.14159265358979323846;

std::array<double, 5> make_peak_biquad(double fc, double gain_db, double q, double dt) {
  const double w0 = 2.0 * kPi * fc * dt;
  const double a_amp = std::pow(10.0, gain_db / 40.0);
  const double alp = std::sin(w0) / (2.0 * q);
  const double cw = std::cos(w0);
  const double a0 = 1.0 + alp / a_amp;
  return {
      (1.0 + alp * a_amp) / a0, (-2.0 * cw) / a0, (1.0 - alp * a_amp) / a0, (-2.0 * cw) / a0, (1.0 - alp / a_amp) / a0,
  };
}

void balance_single_exhaust_pan(audio::EngineSound& snd) {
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

void decode_anthem_quad_bed(const fs::path& disc_root, const fs::path& cache_dir, std::vector<float>& out) {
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

}  // namespace

Fh2MasterContourFilter::Fh2MasterContourFilter(int sample_rate) {
  configure(sample_rate);
}

void Fh2MasterContourFilter::configure(int sample_rate) {
  const double dt = 1.0 / double(std::max(1, sample_rate));
  const double rc = 1.0 / (2.0 * kPi * 38.0);
  hp_a_ = rc / (rc + dt);
  eq1_ = make_peak_biquad(68.0, 3.2, 1.2, dt);
  eq2_ = make_peak_biquad(500.0, -1.7, 1.0, dt);
  reset();
}

void Fh2MasterContourFilter::process_interleaved(float* stereo, size_t frames) {
  if (!stereo || frames == 0u) return;
  for (size_t i = 0; i < frames; ++i) {
    for (int ch = 0; ch < 2; ++ch) {
      const double x = double(stereo[i * 2u + size_t(ch)]);
      const double hp = hp_a_ * (st_.hpy[ch] + x - st_.hpx[ch]);
      st_.hpx[ch] = x;
      st_.hpy[ch] = hp;
      const double y1 = eq1_[0] * hp + eq1_[1] * st_.s1x1[ch] + eq1_[2] * st_.s1x2[ch] - eq1_[3] * st_.s1y1[ch] -
                        eq1_[4] * st_.s1y2[ch];
      st_.s1x2[ch] = st_.s1x1[ch];
      st_.s1x1[ch] = hp;
      st_.s1y2[ch] = st_.s1y1[ch];
      st_.s1y1[ch] = y1;
      const double y2 = eq2_[0] * y1 + eq2_[1] * st_.s2x1[ch] + eq2_[2] * st_.s2x2[ch] - eq2_[3] * st_.s2y1[ch] -
                        eq2_[4] * st_.s2y2[ch];
      st_.s2x2[ch] = st_.s2x1[ch];
      st_.s2x1[ch] = y1;
      st_.s2y2[ch] = st_.s2y1[ch];
      st_.s2y1[ch] = y2;
      stereo[i * 2u + size_t(ch)] = static_cast<float>(std::clamp(y2, -1.0, 1.0));
    }
  }
}

bool write_fh2_pcm16_stereo_wav(const fs::path& path, int rate, const float* stereo, size_t frames) {
  std::error_code ec;
  if (!path.parent_path().empty()) fs::create_directories(path.parent_path(), ec);
  std::ofstream ofs(path, std::ios::binary | std::ios::trunc);
  if (!ofs) return false;
  const uint32_t db = static_cast<uint32_t>(frames) * 4u, sr = static_cast<uint32_t>(rate);
  const uint32_t h32[2] = {36u + db, 16u};
  const uint16_t h16[4] = {1u, 2u, 4u, 16u};
  const uint32_t br = sr * 4u;
  ofs.write("RIFF", 4).write(reinterpret_cast<const char*>(&h32[0]), 4).write("WAVEfmt ", 8);
  ofs.write(reinterpret_cast<const char*>(&h32[1]), 4).write(reinterpret_cast<const char*>(&h16[0]), 4);
  ofs.write(reinterpret_cast<const char*>(&sr), 4).write(reinterpret_cast<const char*>(&br), 4);
  ofs.write(reinterpret_cast<const char*>(&h16[2]), 4).write("data", 4).write(reinterpret_cast<const char*>(&db), 4);
  std::vector<int16_t> s16(frames * 2u);
  for (size_t i = 0; i < s16.size(); ++i) {
    const float v = std::isfinite(stereo[i]) ? std::clamp(stereo[i], -1.0f, 1.0f) : 0.0f;
    s16[i] = static_cast<int16_t>(std::lrint(v * 32767.0f));
  }
  if (!s16.empty()) ofs.write(reinterpret_cast<const char*>(s16.data()), std::streamsize(s16.size() * 2u));
  return ofs.good();
}

Fh2LiveAudioEngine::Fh2LiveAudioEngine() = default;

Fh2LiveAudioEngine::~Fh2LiveAudioEngine() {
  shutdown();
}

void Fh2LiveAudioEngine::load_anthem_acoustics(const fs::path& disc_root, const fs::path& cache_dir,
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
  decode_anthem_quad_bed(disc_root, cache_dir, quad_amb_stereo_);
  quad_amb_cursor_ = 0u;
  const auto sample = acoustics_.evaluate(float(spawn_pos.x), float(spawn_pos.y), float(spawn_pos.z), 0.0f);
  engine_.set_acoustics_sample(sample);
}

bool Fh2LiveAudioEngine::load_engine_player(const std::string& car_media, const Fh2ActiveCarUpgrades& upgrades,
                                            double idle_rpm, double redline_rpm, std::string* note) {
  cars::Install install{};
  std::string err;
  if (!cars::discover_install(disc_root_, {}, {}, install, &err)) {
    if (note) *note = "discover_install failed: " + err;
    return false;
  }
  audio::SoundFiles files;
  if (!files.open(install, &err)) {
    if (note) *note = "SoundFiles::open failed: " + err;
    return false;
  }
  auto baked = std::make_shared<audio::BakedSound>();
  const audio::UpgradeLevels lvls{upgrades.intake_level, upgrades.exhaust_level};
  if (!audio::decode_engine_sound_runtime(files, car_media, cache_dir_, *baked, &err, lvls)) {
    if (note) *note = "decode_engine_sound_runtime(" + car_media + ") failed: " + err;
    return false;
  }

  balance_single_exhaust_pan(baked->loaded.sound);
  const double safe_idle = std::clamp(idle_rpm > 100.0 ? idle_rpm : 850.0, 400.0, 2500.0);
  const double safe_red = std::clamp(redline_rpm > safe_idle + 1000.0 ? redline_rpm : 7500.0, 3500.0, 14000.0);
  auto ep = std::make_unique<audio::EnginePlayer>(baked->loaded.sound, baked->table(), kSampleRate, safe_idle, safe_red,
                                                  baked->intake_chuff());
  ep->master = kEngineMaster;
  ep->descriptor_scalar = audio::EnginePlayer::descriptor_dsp_scalar(upgrades.intake_level, upgrades.exhaust_level,
                                                                     upgrades.camshaft_level);
  ep->attach_owner(baked);
  engine_ptr_ = ep.get();
  baked_ = std::move(baked);
  upgrades_ = upgrades;
  active_car_media_ = car_media;
  engine_.set_engine_player(std::move(ep));
  if (note) {
    char buf[256];
    std::snprintf(buf, sizeof(buf), "fh2-live-audio: car=%s L(%d/%d/%d) groups=%zu dsp=%.2f", car_media.c_str(),
                  upgrades.intake_level, upgrades.exhaust_level, upgrades.camshaft_level,
                  baked_->loaded.sound.groups.size(), engine_ptr_->descriptor_scalar);
    *note = buf;
  }
  return true;
}

bool Fh2LiveAudioEngine::open(const fs::path& disc_root, const fs::path& cache_dir, const std::string& car_media,
                              const Fh2ActiveCarUpgrades& upgrades, double idle_rpm, double redline_rpm,
                              const drive::Vec3& spawn_pos, bool wait_for_sfx_decode, std::string* note) {
  std::lock_guard<std::mutex> lk(control_mu_);
  active_.store(false, std::memory_order_release);
  disc_root_ = disc_root;
  cache_dir_ = cache_dir.empty() ? (fs::temp_directory_path() / "shift_fh2_audio_cache") : cache_dir;
  contour_.configure(kSampleRate);

  if (!load_engine_player(car_media, upgrades, idle_rpm, redline_rpm, note)) {
    return false;
  }

  (void)engine_.load_mixer_configs(disc_root_);
  engine_.set_playback_system(audio::PlaybackSystem::kHomeTheater);
  engine_.set_master_volume(1.0f);
  engine_.set_mute(false);
  engine_.set_boot_muted(false);
  engine_.set_title_screen(false);
  engine_.set_radio_held(true);
  engine_.set_bus_level(audio::Bus::kMusic, 0.0f);
  engine_.set_bus_level(audio::Bus::kEngine, engine_gain_.load(std::memory_order_relaxed));
  const float sfx_init = sfx_gain_.load(std::memory_order_relaxed);
  for (audio::Bus b :
       {audio::Bus::kOtherCars, audio::Bus::kTyres, audio::Bus::kWind, audio::Bus::kAmbience, audio::Bus::kUi,
        audio::Bus::kVo, audio::Bus::kTransmission, audio::Bus::kSupercharger, audio::Bus::kTurbo,
        audio::Bus::kEngineDamage, audio::Bus::kBackfire, audio::Bus::kSuspension, audio::Bus::kCollision}) {
    engine_.set_bus_level(b, sfx_init);
  }
  engine_.activate_matrix_snapshot("FreeRoam");

  auto sfx = std::make_unique<audio::SfxEngine>(kSampleRate);
  sfx->set_engine_lfe_level(0.0f);
  (void)sfx->load(disc_root_, cache_dir_, baked_->loaded.sound.burble.wavebank);
  engine_.set_sfx_engine(std::move(sfx));

  if (wait_for_sfx_decode) {
    const auto wait_start = std::chrono::steady_clock::now();
    while (engine_.sfx_decoding()) {
      if (std::chrono::steady_clock::now() - wait_start > std::chrono::seconds(45)) break;
      std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
  }

  load_anthem_acoustics(disc_root_, cache_dir_, spawn_pos);
  engine_.drain_commands_if_stopped();

  audio::EnginePlayer::Update u0{};
  u0.rpm = std::max(500.0, idle_rpm);
  u0.throttle = 0.16;
  u0.pos_torque = 0.28;
  u0.view = audio::View::kFollow;
  audio::VehicleAudioState vst0{};
  vst0.rpm = float(u0.rpm);
  vst0.idle_rpm = float(idle_rpm);
  vst0.redline_rpm = float(redline_rpm);
  vst0.gear = 1;
  if (baked_) copy_et_cmt_scales(baked_->loaded.sound, vst0);
  std::vector<float> scratch(2u * 400u, 0.0f);
  for (int i = 0; i < 40; ++i) {
    engine_.set_engine_input(u0);
    engine_.set_vehicle_state(vst0);
    engine_.render_offline(scratch.data(), 400);
  }

  prev_gear_ = 1;
  active_.store(true, std::memory_order_release);
  return true;
}

bool Fh2LiveAudioEngine::swap_car(const std::string& car_media, const Fh2ActiveCarUpgrades& upgrades, double idle_rpm,
                                  double redline_rpm, std::string* note) {
  std::lock_guard<std::mutex> lk(control_mu_);
  if (disc_root_.empty()) return false;
  if (!load_engine_player(car_media, upgrades, idle_rpm, redline_rpm, note)) return false;
  if (baked_) {
    engine_.reload_sfx_burble(disc_root_, cache_dir_, baked_->loaded.sound.burble.wavebank);
  }
  return true;
}

audio::EnginePlayer::Update Fh2LiveAudioEngine::build_engine_update(const drive::Vehicle& v) const {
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

audio::VehicleAudioState Fh2LiveAudioEngine::build_vehicle_state(const drive::Vehicle& v,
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
    wa.surface_group = 0;
    wa.surface_index = 0;
  }
  vst.listener_pos = {float(p.x), float(p.y), float(p.z)};
  vst.listener_vel = {float(vel.x), float(vel.y), float(vel.z)};
  vst.listener_right = {float(right.x), float(right.y), float(right.z)};
  vst.focus_car_pos = vst.listener_pos;
  vst.has_focus_car_pos = true;
  return vst;
}

void Fh2LiveAudioEngine::push_vehicle(const drive::Vehicle& vehicle) {
  if (!active_.load(std::memory_order_acquire)) return;
  const int cur_gear = vehicle.gear();
  if (engine_ptr_ && cur_gear != prev_gear_ && cur_gear >= 1 && prev_gear_ >= 1) {
    engine_ptr_->trigger_shift_boost(cur_gear > prev_gear_);
  }
  prev_gear_ = cur_gear;

  const auto u = build_engine_update(vehicle);
  if (engine_ptr_) {
    const double idle = std::max(1.0, vehicle.params().idle_rpm);
    const double ib = std::clamp((1.28 * idle - vehicle.rpm()) / (0.32 * idle), 0.0, 1.0) *
                      (1.0 - std::clamp(vehicle.applied_throttle(), 0.0, 1.0));
    engine_ptr_->master = kEngineMaster * (1.0 + 0.52 * ib);
  }
  const auto vst = build_vehicle_state(vehicle, u);
  last_speed_mph_.store(vst.speed_mph, std::memory_order_relaxed);
  const float rpm_n =
      std::clamp(float((u.rpm - vst.idle_rpm) / std::max(500.0f, vst.redline_rpm - vst.idle_rpm)), 0.0f, 1.0f);
  rt_load_norm_.store(std::clamp(0.45f * rpm_n + 0.55f * float(u.throttle), 0.0f, 1.0f), std::memory_order_relaxed);
  engine_.set_engine_input(u);
  engine_.set_vehicle_state(vst);
  engine_.set_dynamics_speed(vst.speed_mph, vst.top_speed_mph);
  const drive::Vec3 p = vehicle.position();
  const drive::Vec3 f = drive::rotate(vehicle.orientation(), {0.0, 0.0, 1.0});
  const float hdg = float(std::atan2(f.x, f.z));
  engine_.set_listener_pose({float(p.x), float(p.y), float(p.z)}, hdg);
  engine_.set_acoustics_sample(acoustics_.evaluate(float(p.x), float(p.y), float(p.z), hdg));
}

void Fh2LiveAudioEngine::push_telemetry(const audio::LiveAudioTelemetry& tel, const drive::Vec3& pos, float heading_rad,
                                        double idle_rpm) {
  if (!active_.load(std::memory_order_acquire)) return;
  if (engine_ptr_ && tel.gear != prev_gear_ && tel.gear >= 1 && prev_gear_ >= 1) {
    engine_ptr_->trigger_shift_boost(tel.gear > prev_gear_);
  }
  prev_gear_ = tel.gear;

  audio::EnginePlayer::Update u{};
  u.rpm = std::max(400.0, tel.rpm);
  u.throttle = std::clamp(tel.throttle, 0.0, 1.0);
  const double idle = std::max(400.0, idle_rpm);
  const double ib = std::clamp((1.28 * idle - u.rpm) / (0.32 * idle), 0.0, 1.0) * (1.0 - u.throttle);
  u.throttle = std::max(u.throttle, 0.16 * ib);
  u.pos_torque = std::max(u.throttle, 0.28 * ib);
  u.neg_torque = (tel.throttle < 0.05 && u.rpm > idle * 1.2) ? 0.55 : 0.0;
  u.view = audio::View::kFollow;
  if (engine_ptr_) {
    engine_ptr_->master = kEngineMaster * (1.0 + 0.52 * ib);
  }

  audio::VehicleAudioState vst{};
  vst.speed_mph = float(std::fabs(tel.speed_mps) * 2.2369363);
  vst.top_speed_mph = 215.0f;
  vst.rpm = float(u.rpm);
  vst.idle_rpm = float(idle);
  vst.redline_rpm = float(std::max(idle + 1000.0, tel.redline_rpm));
  vst.throttle = float(u.throttle);
  vst.engine_load = float(std::clamp(std::max(u.pos_torque, u.neg_torque), 0.0, 1.0));
  vst.gear = tel.gear;
  if (baked_) copy_et_cmt_scales(baked_->loaded.sound, vst);
  for (auto& wa : vst.wheels) {
    wa.slip_combined = float(std::clamp(tel.slip_mag, 0.0, 2.0));
    wa.load = 1.0f;
    wa.surface_group = tel.surface;
  }
  vst.listener_pos = {float(pos.x), float(pos.y), float(pos.z)};
  vst.focus_car_pos = vst.listener_pos;
  vst.has_focus_car_pos = true;
  last_speed_mph_.store(vst.speed_mph, std::memory_order_relaxed);
  engine_.set_engine_input(u);
  engine_.set_vehicle_state(vst);
  engine_.set_dynamics_speed(vst.speed_mph, vst.top_speed_mph);
  engine_.set_listener_pose({float(pos.x), float(pos.y), float(pos.z)}, heading_rad);
  engine_.set_acoustics_sample(acoustics_.evaluate(float(pos.x), float(pos.y), float(pos.z), heading_rad));
}

void Fh2LiveAudioEngine::set_muted(bool muted) {
  muted_.store(muted, std::memory_order_release);
}

std::string Fh2LiveAudioEngine::active_car_media() const {
  return active_car_media_;
}

void Fh2LiveAudioEngine::set_music_pcm(std::shared_ptr<const std::vector<float>> stereo_pcm, int src_rate) {
  std::lock_guard<std::mutex> lk(control_mu_);
  if (!stereo_pcm || stereo_pcm->size() < 2u || src_rate <= 0) {
    active_music_slot_.store(-1, std::memory_order_release);
    return;
  }
  const int slot = next_music_slot_;
  next_music_slot_ = (next_music_slot_ + 1) % int(kMusicSlots);
  music_slots_[size_t(slot)].owner = std::move(stereo_pcm);
  music_slots_[size_t(slot)].data = music_slots_[size_t(slot)].owner->data();
  music_slots_[size_t(slot)].frames = music_slots_[size_t(slot)].owner->size() / 2u;
  music_slots_[size_t(slot)].src_rate = src_rate;
  active_music_slot_.store(slot, std::memory_order_release);
}

void Fh2LiveAudioEngine::set_master_gain(float gain) {
  const float g = std::isfinite(gain) ? std::clamp(gain, 0.0f, 2.0f) : 1.0f;
  master_gain_.store(g, std::memory_order_release);
}

void Fh2LiveAudioEngine::set_engine_gain(float gain) {
  const float g = std::isfinite(gain) ? std::clamp(gain, 0.0f, 2.0f) : 1.0f;
  engine_gain_.store(g, std::memory_order_release);
  engine_.set_bus_level(audio::Bus::kEngine, g);
}

void Fh2LiveAudioEngine::set_sfx_gain(float gain) {
  const float g = std::isfinite(gain) ? std::clamp(gain, 0.0f, 2.0f) : 1.0f;
  sfx_gain_.store(g, std::memory_order_release);
  for (audio::Bus b :
       {audio::Bus::kOtherCars, audio::Bus::kTyres, audio::Bus::kWind, audio::Bus::kAmbience, audio::Bus::kUi,
        audio::Bus::kVo, audio::Bus::kTransmission, audio::Bus::kSupercharger, audio::Bus::kTurbo,
        audio::Bus::kEngineDamage, audio::Bus::kBackfire, audio::Bus::kSuspension, audio::Bus::kCollision}) {
    engine_.set_bus_level(b, g);
  }
}

void Fh2LiveAudioEngine::set_music_gain(float gain) {
  const float g = std::isfinite(gain) ? std::clamp(gain, 0.0f, 1.5f) : 0.35f;
  music_gain_.store(g, std::memory_order_release);
}

void Fh2LiveAudioEngine::set_music_duck_gain(float duck_gain) {
  music_duck_gain_.store(std::clamp(duck_gain, 0.0f, 1.0f), std::memory_order_release);
}

void Fh2LiveAudioEngine::set_race_audio_state(int mode, int countdown_stage) {
  race_audio_mode_.store(std::clamp(mode, 0, 3), std::memory_order_release);
  if (countdown_stage > last_countdown_stage_ && countdown_stage >= 1 && countdown_stage <= 3) {
    stinger_is_go_.store(countdown_stage == 3, std::memory_order_release);
    stinger_seq_.fetch_add(1u, std::memory_order_acq_rel);
  }
  last_countdown_stage_ = std::max(0, countdown_stage);
}

void Fh2LiveAudioEngine::set_fmv_audio(audio::AudioEngine::FmvAudioFn fn, void* ctx) {
  engine_.set_fmv_audio(fn, ctx);
}

void Fh2LiveAudioEngine::enable_pcm_tap(const fs::path& wav_path, double max_seconds, bool include_preroll) {
  std::lock_guard<std::mutex> lk(control_mu_);
  tap_enabled_.store(false, std::memory_order_release);
  tap_wav_path_ = wav_path;
  tap_trim_preroll_ = include_preroll;
  const double clamped_s = std::clamp(max_seconds, 1.0, 180.0);
  tap_capacity_frames_ = static_cast<size_t>(std::llround(clamped_s * double(kSampleRate)));
  tap_pcm_.assign(tap_capacity_frames_ * 2u, 0.0f);
  size_t initial_frames = 0u;
  if (include_preroll && tap_capacity_frames_ > static_cast<size_t>(kPrerollFrames)) {
    initial_frames = static_cast<size_t>(kPrerollFrames);
  }
  tap_write_frames_.store(initial_frames, std::memory_order_release);
  tap_enabled_.store(!wav_path.empty(), std::memory_order_release);
}

bool Fh2LiveAudioEngine::flush_pcm_tap(std::string* summary) {
  std::lock_guard<std::mutex> lk(control_mu_);
  tap_enabled_.store(false, std::memory_order_release);
  if (tap_wav_path_.empty()) return false;
  size_t written = std::min(tap_write_frames_.load(std::memory_order_acquire), tap_capacity_frames_);
  if (tap_trim_preroll_ && written > static_cast<size_t>(kPrerollFrames)) {
    written -= static_cast<size_t>(kPrerollFrames);
  }
  if (written == 0u) return false;
  if (!write_fh2_pcm16_stereo_wav(tap_wav_path_, kSampleRate, tap_pcm_.data(), written)) {
    return false;
  }
  if (summary) {
    char buf[192];
    std::snprintf(buf, sizeof(buf), "fh2-live-tap: wrote %s (%zu frames, %.3fs @ %d Hz, source=live_sdl_tap)",
                  tap_wav_path_.string().c_str(), written, double(written) / double(kSampleRate), kSampleRate);
    *summary = buf;
  }
  return true;
}

void Fh2LiveAudioEngine::mix_quad_ambience(float* out_interleaved, size_t frames) {
  if (quad_amb_stereo_.empty()) return;
  const float speed_mph = last_speed_mph_.load(std::memory_order_relaxed);
  const float speed_atten = std::clamp(1.0f - (speed_mph - 35.0f) / 40.0f, 0.55f, 1.0f);
  const float g = 0.75f * speed_atten * sfx_gain_.load(std::memory_order_relaxed);
  if (g <= 1e-4f) return;
  const size_t qframes = quad_amb_stereo_.size() / 2u;
  for (size_t i = 0; i < frames; ++i) {
    const size_t qi = quad_amb_cursor_ % qframes;
    out_interleaved[i * 2u] = std::clamp(out_interleaved[i * 2u] + quad_amb_stereo_[qi * 2u] * g, -1.0f, 1.0f);
    out_interleaved[i * 2u + 1u] =
        std::clamp(out_interleaved[i * 2u + 1u] + quad_amb_stereo_[qi * 2u + 1u] * g, -1.0f, 1.0f);
    ++quad_amb_cursor_;
  }
}

void Fh2LiveAudioEngine::mix_radio_music(float* out_interleaved, size_t frames) {
  const int slot = active_music_slot_.load(std::memory_order_acquire);
  if (slot < 0 || slot >= int(kMusicSlots)) return;
  const float g = music_gain_.load(std::memory_order_relaxed) * music_duck_gain_.load(std::memory_order_relaxed);
  if (g <= 1e-4f) return;
  const MusicSlot& ms = music_slots_[size_t(slot)];
  if (!ms.data || ms.frames < 2u || ms.src_rate <= 0) return;
  if (slot != rt_music_slot_) {
    rt_music_slot_ = slot;
    rt_music_cursor_ = 0.0;
  }
  const double step = double(ms.src_rate) / double(kSampleRate);
  for (size_t i = 0; i < frames; ++i) {
    const size_t i0 = static_cast<size_t>(rt_music_cursor_) % ms.frames;
    const size_t i1 = (i0 + 1u) % ms.frames;
    const float frac = static_cast<float>(rt_music_cursor_ - std::floor(rt_music_cursor_));
    const float ml = ms.data[i0 * 2u] * (1.0f - frac) + ms.data[i1 * 2u] * frac;
    const float mr = ms.data[i0 * 2u + 1u] * (1.0f - frac) + ms.data[i1 * 2u + 1u] * frac;
    out_interleaved[i * 2u] = std::clamp(out_interleaved[i * 2u] + ml * g, -1.0f, 1.0f);
    out_interleaved[i * 2u + 1u] = std::clamp(out_interleaved[i * 2u + 1u] + mr * g, -1.0f, 1.0f);
    rt_music_cursor_ += step;
    if (rt_music_cursor_ >= double(ms.frames)) {
      rt_music_cursor_ -= double(ms.frames);
    }
  }
}

void Fh2LiveAudioEngine::mix_race_pack_and_stinger(float* out_interleaved, size_t frames) {
  const int mode = race_audio_mode_.load(std::memory_order_acquire);
  const uint32_t seq = stinger_seq_.load(std::memory_order_acquire);
  if (seq != rt_stinger_seen_) {
    rt_stinger_seen_ = seq;
    rt_stinger_t_ = 0.0;
    rt_stinger_phase_ = rt_stinger_hi_phase_ = 0.0;
    rt_stinger_go_ = stinger_is_go_.load(std::memory_order_acquire);
  }
  if (mode <= 0 && rt_stinger_t_ >= 1.0) return;
  constexpr double kDt = 1.0 / double(kSampleRate);
  const double a_lp = 1.0 - std::exp(-2.0 * kPi * 42.0 * kDt);
  const double a_hp = std::exp(-2.0 * kPi * 22.0 * kDt);
  const double load = double(rt_load_norm_.load(std::memory_order_relaxed));
  const double g_sub = (mode == 1) ? 0.40 : ((mode >= 2) ? (0.44 + 0.46 * load) : 0.0);
  for (size_t i = 0; i < frames; ++i) {
    double add = 0.0;
    if (g_sub > 1e-4) {
      rt_sub_rng_ ^= rt_sub_rng_ << 13;
      rt_sub_rng_ ^= rt_sub_rng_ >> 17;
      rt_sub_rng_ ^= rt_sub_rng_ << 5;
      const double n = double(rt_sub_rng_ & 0xFFFFu) / 32768.0 - 1.0;
      rt_sub_lp1_ += a_lp * (n - rt_sub_lp1_);
      rt_sub_lp2_ += a_lp * (rt_sub_lp1_ - rt_sub_lp2_);
      rt_sub_hp_ = a_hp * (rt_sub_hp_ + rt_sub_lp2_ - rt_sub_prev_);
      rt_sub_prev_ = rt_sub_lp2_;
      add += rt_sub_hp_ * g_sub;
    }
    if (rt_stinger_t_ < 1.0) {
      const double f_sub = (rt_stinger_go_ ? 40.0 : 35.0) - 8.0 * std::min(rt_stinger_t_, 0.5);
      const double f_hi = rt_stinger_go_ ? 880.0 : 440.0;
      rt_stinger_phase_ += 2.0 * kPi * f_sub * kDt;
      rt_stinger_hi_phase_ += 2.0 * kPi * f_hi * kDt;
      const double env_s = (rt_stinger_go_ ? 0.085 : 0.065) * std::exp(-rt_stinger_t_ * (rt_stinger_go_ ? 2.6 : 3.8));
      const double env_m = (rt_stinger_go_ ? 0.045 : 0.032) * std::exp(-rt_stinger_t_ * (rt_stinger_go_ ? 3.2 : 5.0));
      add += env_s * std::sin(rt_stinger_phase_) +
             env_m * (std::sin(rt_stinger_phase_ * 2.0) + 0.55 * std::sin(rt_stinger_hi_phase_));
      rt_stinger_t_ += kDt;
    }
    out_interleaved[i * 2u] = std::clamp(out_interleaved[i * 2u] + float(add), -1.0f, 1.0f);
    out_interleaved[i * 2u + 1u] = std::clamp(out_interleaved[i * 2u + 1u] + float(add), -1.0f, 1.0f);
  }
}

void Fh2LiveAudioEngine::record_tap_frames(const float* stereo, size_t frames) {
  if (!tap_enabled_.load(std::memory_order_acquire) || tap_capacity_frames_ == 0u) return;
  const size_t cur = tap_write_frames_.load(std::memory_order_relaxed);
  if (cur >= tap_capacity_frames_) return;
  const size_t avail = std::min(frames, tap_capacity_frames_ - cur);
  std::memcpy(tap_pcm_.data() + cur * 2u, stereo, avail * 2u * sizeof(float));
  tap_write_frames_.store(cur + avail, std::memory_order_release);
}

void Fh2LiveAudioEngine::render_stereo_block(float* out_interleaved, size_t frames) {
  if (!out_interleaved || frames == 0u) return;
  const float mg = master_gain_.load(std::memory_order_acquire);
  if (!active_.load(std::memory_order_acquire) || muted_.load(std::memory_order_acquire) || mg <= 1e-5f) {
    std::memset(out_interleaved, 0, frames * 2u * sizeof(float));
    record_tap_frames(out_interleaved, frames);
    return;
  }
  engine_.render_offline(out_interleaved, static_cast<int>(frames));
  mix_quad_ambience(out_interleaved, frames);
  contour_.process_interleaved(out_interleaved, frames);
  mix_radio_music(out_interleaved, frames);
  mix_race_pack_and_stinger(out_interleaved, frames);
  if (std::fabs(mg - 1.0f) > 1e-5f) {
    for (size_t i = 0; i < frames * 2u; ++i) {
      out_interleaved[i] = std::clamp(out_interleaved[i] * mg, -1.0f, 1.0f);
    }
  }
  record_tap_frames(out_interleaved, frames);
}

void Fh2LiveAudioEngine::shutdown() {
  std::lock_guard<std::mutex> lk(control_mu_);
  active_.store(false, std::memory_order_release);
  tap_enabled_.store(false, std::memory_order_release);
  active_music_slot_.store(-1, std::memory_order_release);
  engine_.stop();
  engine_ptr_ = nullptr;
  baked_.reset();
  quad_amb_stereo_.clear();
}

}  // namespace shift::games::fh2
