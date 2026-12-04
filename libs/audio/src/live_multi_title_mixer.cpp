#include "audio/live_multi_title_mixer.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>

#if defined(_MSC_VER)
#pragma warning(push, 0)
#elif defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wall"
#pragma GCC diagnostic ignored "-Wextra"
#endif
#define DR_MP3_NO_STDIO
#include "dr_mp3.h"
#if defined(_MSC_VER)
#pragma warning(pop)
#elif defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

namespace audio {
namespace {

constexpr double kTwoPi = 6.283185307179586476925286766559;

std::string lower_ascii(std::string_view s) {
  std::string out(s);
  for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return out;
}

uint32_t default_fev_version_for_profile(const AudioTitleProfile& profile) {
  const std::string id = lower_ascii(profile.game_id);
  if (id == "fm3" || id == "fm4" || profile.uses_loose_xma_music) {
    return LiveMultiTitleMixer::kFevVersionFm3;
  }
  return LiveMultiTitleMixer::kFevVersionFh2;
}

inline double sanitize_double(double v, double fallback) noexcept {
  return std::isfinite(v) ? v : fallback;
}

inline float sanitize_float(float v, float fallback) noexcept {
  return std::isfinite(v) ? v : fallback;
}

inline float flush_denormal(float x) noexcept {
  return (std::fabs(x) < 1.0e-20f) ? 0.0f : x;
}

inline float soft_limit(float x) noexcept {
  if (!std::isfinite(x)) return 0.0f;
  constexpr float kLim = LiveMultiTitleMixer::kMasterPeakLimit;
  const float y = kLim * std::tanh(x / kLim);
  return std::clamp(y, -kLim, kLim);
}

inline float next_noise(uint32_t& state) noexcept {
  // Fast deterministic xorshift32 PRNG in [-1, 1], zero allocations.
  uint32_t x = state;
  x ^= x << 13;
  x ^= x >> 17;
  x ^= x << 5;
  state = (x != 0u) ? x : 0x2468ACE1u;
  return (static_cast<float>((state >> 8) & 0xFFFFu) / 32767.5f) - 1.0f;
}

}  // namespace

bool decode_mp3_stereo_interleaved(std::span<const uint8_t> mp3_bytes,
                                   std::vector<float>& stereo_out,
                                   int& out_rate,
                                   std::string* error) {
  stereo_out.clear();
  out_rate = 0;
  if (mp3_bytes.empty()) {
    if (error) *error = "empty mp3 buffer";
    return false;
  }

  drmp3 dec{};
  if (drmp3_init_memory(&dec, mp3_bytes.data(), mp3_bytes.size(), nullptr) == 0) {
    if (error) *error = "failed to decode mp3 stream";
    return false;
  }

  const int ch = static_cast<int>(dec.channels);
  const int sr = static_cast<int>(dec.sampleRate);
  if (ch <= 0 || sr <= 0) {
    drmp3_uninit(&dec);
    if (error) *error = "invalid mp3 stream format";
    return false;
  }

  constexpr drmp3_uint64 kChunkFrames = 4096;
  std::vector<float> scratch(static_cast<size_t>(kChunkFrames) * static_cast<size_t>(ch));
  for (;;) {
    const drmp3_uint64 got = drmp3_read_pcm_frames_f32(&dec, kChunkFrames, scratch.data());
    if (got == 0) break;
    const size_t base = stereo_out.size();
    stereo_out.resize(base + static_cast<size_t>(got) * 2u);
    if (ch == 1) {
      for (drmp3_uint64 i = 0; i < got; ++i) {
        const float s = scratch[static_cast<size_t>(i)];
        stereo_out[base + static_cast<size_t>(i) * 2u] = s;
        stereo_out[base + static_cast<size_t>(i) * 2u + 1u] = s;
      }
    } else {
      for (drmp3_uint64 i = 0; i < got; ++i) {
        const size_t src = static_cast<size_t>(i) * static_cast<size_t>(ch);
        stereo_out[base + static_cast<size_t>(i) * 2u] = scratch[src];
        stereo_out[base + static_cast<size_t>(i) * 2u + 1u] = scratch[src + 1u];
      }
    }
  }
  drmp3_uninit(&dec);

  if (stereo_out.empty()) {
    if (error) *error = "mp3 stream decoded zero pcm frames";
    return false;
  }
  out_rate = sr;
  return true;
}

LiveMultiTitleMixer::LiveMultiTitleMixer()
    : profile_buf_(ProfileParams{}), telemetry_buf_(LiveAudioTelemetry{}) {
  configure(audio_profile_for_game("fh2"), 48000);
}

LiveMultiTitleMixer::~LiveMultiTitleMixer() = default;

void LiveMultiTitleMixer::configure(const AudioTitleProfile& profile, int sample_rate) {
  const int sr = std::clamp(sample_rate, 8000, 192000);
  const uint32_t fev_ver = default_fev_version_for_profile(profile);

  ProfileParams p{};
  p.sample_rate = sr;
  p.fev_version = fev_ver;
  p.engine_intake_gain = std::clamp(profile.engine_intake_gain, 0.0f, 3.0f);
  p.engine_exhaust_gain = std::clamp(profile.engine_exhaust_gain, 0.0f, 3.0f);
  p.gearbox_whine_gain = std::clamp(profile.gearbox_whine_gain, 0.0f, 2.0f);
  p.tyre_screech_threshold = std::clamp(profile.tyre_screech_threshold, 0.02f, 1.5f);
  p.tyre_screech_gain = std::clamp(profile.tyre_screech_gain, 0.0f, 3.0f);
  p.curb_rumble_gain = std::clamp(profile.curb_rumble_gain, 0.0f, 3.0f);
  p.cockpit_reverb_wet = std::clamp(profile.cockpit_reverb_wet, 0.0f, 1.0f);
  p.pit_lane_ambience_gain = std::clamp(profile.pit_lane_ambience_gain, 0.0f, 2.0f);
  p.uses_loose_xma_music = profile.uses_loose_xma_music;

  configured_sample_rate_.store(sr, std::memory_order_release);
  configured_fev_version_.store(fev_ver, std::memory_order_release);
  music_volume_.store(std::clamp(profile.music_default_gain, 0.0f, 2.0f), std::memory_order_relaxed);
  profile_buf_.write(p);
}

void LiveMultiTitleMixer::set_fev_version(uint32_t fev_version) {
  configured_fev_version_.store(fev_version, std::memory_order_release);
}

uint32_t LiveMultiTitleMixer::fev_version() const {
  return configured_fev_version_.load(std::memory_order_acquire);
}

int LiveMultiTitleMixer::sample_rate() const {
  return configured_sample_rate_.load(std::memory_order_acquire);
}

void LiveMultiTitleMixer::set_telemetry(const LiveAudioTelemetry& tel) {
  telemetry_buf_.write(tel);
}

void LiveMultiTitleMixer::set_master_volume(float vol) {
  master_volume_.store(std::clamp(sanitize_float(vol, 1.0f), 0.0f, 2.0f), std::memory_order_relaxed);
}

float LiveMultiTitleMixer::master_volume() const {
  return master_volume_.load(std::memory_order_relaxed);
}

void LiveMultiTitleMixer::set_music_volume(float vol) {
  music_volume_.store(std::clamp(sanitize_float(vol, 0.4f), 0.0f, 2.0f), std::memory_order_relaxed);
}

float LiveMultiTitleMixer::music_volume() const {
  return music_volume_.load(std::memory_order_relaxed);
}

void LiveMultiTitleMixer::set_muted(bool muted) {
  muted_.store(muted, std::memory_order_release);
}

bool LiveMultiTitleMixer::muted() const {
  return muted_.load(std::memory_order_acquire);
}

void LiveMultiTitleMixer::set_music_pcm(std::shared_ptr<const std::vector<float>> interleaved_stereo,
                                        int src_rate,
                                        std::string title,
                                        std::string station) {
  {
    std::lock_guard<std::mutex> lk(meta_mu_);
    music_title_ = std::move(title);
    music_station_ = std::move(station);
  }

  std::lock_guard<std::mutex> writer_lk(music_writer_mu_);
  const size_t frames = (interleaved_stereo && src_rate > 0) ? (interleaved_stereo->size() / 2u) : 0u;
  if (frames == 0u) {
    active_music_slot_.store(-1, std::memory_order_seq_cst);
    const int pinned = rt_pinned_slot_.load(std::memory_order_seq_cst);
    for (int i = 0; i < kMusicSlots; ++i) {
      if (i != pinned) {
        music_slots_[static_cast<size_t>(i)] = MusicSlot{};
      }
    }
    return;
  }

  const int current_active = active_music_slot_.load(std::memory_order_acquire);
  const int pinned = rt_pinned_slot_.load(std::memory_order_seq_cst);
  int chosen = -1;
  for (int i = 0; i < kMusicSlots; ++i) {
    if (i != current_active && i != pinned) {
      chosen = i;
      break;
    }
  }
  if (chosen < 0) {
    // Impossible with kMusicSlots >= 3 (at most 2 slots are active/pinned).
    return;
  }

  auto& slot = music_slots_[static_cast<size_t>(chosen)];
  slot.owner = std::move(interleaved_stereo);
  slot.data = slot.owner->data();
  slot.frames = frames;
  slot.src_rate = std::clamp(src_rate, 8000, 192000);
  slot.generation = ++music_gen_counter_;

  // Publish new slot atomically; seq_cst pairs with RT hazard-slot validation.
  active_music_slot_.store(chosen, std::memory_order_seq_cst);

  // Reclaim stale owners in unpinned, inactive slots on the main thread so
  // memory is never freed on the RT audio thread.
  const int pinned_after = rt_pinned_slot_.load(std::memory_order_seq_cst);
  for (int i = 0; i < kMusicSlots; ++i) {
    if (i != chosen && i != pinned_after && music_slots_[static_cast<size_t>(i)].owner) {
      music_slots_[static_cast<size_t>(i)] = MusicSlot{};
    }
  }
}

void LiveMultiTitleMixer::trigger_vo_duck(float duration_sec, std::string subtitle) {
  const float clean_dur = std::max(0.0f, sanitize_float(duration_sec, 0.0f));
  {
    std::lock_guard<std::mutex> lk(meta_mu_);
    vo_subtitle_ = (clean_dur > 0.0f) ? std::move(subtitle) : std::string{};
  }
  vo_duck_duration_sec_.store(clean_dur, std::memory_order_relaxed);
  vo_duck_active_.store(clean_dur > 0.0f, std::memory_order_release);
  vo_duck_seq_.fetch_add(1u, std::memory_order_release);
}

std::string LiveMultiTitleMixer::active_subtitle() const {
  if (!vo_duck_active_.load(std::memory_order_acquire)) return {};
  std::lock_guard<std::mutex> lk(meta_mu_);
  return vo_subtitle_;
}

std::string LiveMultiTitleMixer::current_music_title() const {
  std::lock_guard<std::mutex> lk(meta_mu_);
  return music_title_;
}

std::string LiveMultiTitleMixer::current_music_station() const {
  std::lock_guard<std::mutex> lk(meta_mu_);
  return music_station_;
}

void LiveMultiTitleMixer::trigger_gearshift_pop() {
  gearshift_pop_seq_.fetch_add(1u, std::memory_order_release);
}

void LiveMultiTitleMixer::trigger_collision_thud(float strength) {
  const float clamped = std::clamp(sanitize_float(strength, 0.0f), 0.0f, 1.5f);
  if (clamped <= 0.01f) return;
  collision_pending_strength_.store(clamped, std::memory_order_relaxed);
  collision_seq_.fetch_add(1u, std::memory_order_release);
}

void LiveMultiTitleMixer::render_interleaved_f32(float* out_stereo, size_t frames) {
  if (!out_stereo || frames == 0u) return;

  // 1. Lock-free parameter & telemetry intake.
  profile_buf_.read(rt_profile_);
  const bool fresh_tel = telemetry_buf_.read(rt_tel_);

  const int sr = std::clamp(rt_profile_.sample_rate, 8000, 192000);
  const double inv_sr = 1.0 / static_cast<double>(sr);
  const uint32_t fev_ver = configured_fev_version_.load(std::memory_order_relaxed);
  const bool is_fm3_profile = (fev_ver == kFevVersionFm3) || rt_profile_.uses_loose_xma_music;

  const bool is_muted = muted_.load(std::memory_order_acquire);
  const float master_vol = master_volume_.load(std::memory_order_relaxed);
  const float music_vol = music_volume_.load(std::memory_order_relaxed);

  // 2. Consume VO ducking trigger.
  const uint32_t vo_seq = vo_duck_seq_.load(std::memory_order_acquire);
  if (vo_seq != rt_vo_duck_seq_) {
    rt_vo_duck_seq_ = vo_seq;
    const float dur = std::max(0.0f, vo_duck_duration_sec_.load(std::memory_order_relaxed));
    vo_duck_remaining_samples_ = static_cast<uint64_t>(std::llround(static_cast<double>(dur) * static_cast<double>(sr)));
  }

  // 3. Consume one-shot transient triggers + telemetry-driven shifts/impacts.
  const uint32_t pop_seq = gearshift_pop_seq_.load(std::memory_order_acquire);
  if (pop_seq != rt_pop_seq_) {
    rt_pop_seq_ = pop_seq;
    pop_env_ = 1.0f;
  }

  const uint32_t col_seq = collision_seq_.load(std::memory_order_acquire);
  if (col_seq != rt_collision_seq_) {
    rt_collision_seq_ = col_seq;
    const float s = std::clamp(collision_pending_strength_.load(std::memory_order_relaxed), 0.1f, 1.5f);
    thud_strength_ = std::max(thud_strength_, s);
    thud_env_ = 1.0f;
    phase_thud_ = 0.0;
  }

  const double raw_rpm = sanitize_double(rt_tel_.rpm, 900.0);
  const double raw_redline = std::clamp(sanitize_double(rt_tel_.redline_rpm, 7500.0), 3000.0, 16000.0);
  const double raw_throttle = std::clamp(sanitize_double(rt_tel_.throttle, 0.0), 0.0, 1.0);
  const double raw_brake = std::clamp(sanitize_double(rt_tel_.brake, 0.0), 0.0, 1.0);
  const double raw_speed = std::clamp(sanitize_double(rt_tel_.speed_mps, 0.0), 0.0, 140.0);
  const double raw_slip = std::clamp(sanitize_double(rt_tel_.slip_mag, 0.0), 0.0, 3.0);
  const double raw_col = std::clamp(sanitize_double(rt_tel_.collision_impulse, 0.0), 0.0, 2.0);
  const float raw_aero = std::clamp(sanitize_float(rt_tel_.active_aero, 0.0f), 0.0f, 1.0f);

  if (fresh_tel) {
    if (rt_tel_.gear != prev_gear_) {
      if (prev_gear_ > 0 && rt_tel_.gear > 0 && raw_rpm > raw_redline * 0.45) {
        pop_env_ = std::max(pop_env_, 0.72f);
      }
      prev_gear_ = rt_tel_.gear;
    }
    if (raw_col > 0.08 && raw_col > prev_collision_impulse_ + 0.04) {
      thud_strength_ = std::max(thud_strength_, static_cast<float>(std::min(1.5, raw_col)));
      thud_env_ = 1.0f;
      phase_thud_ = 0.0;
    }
    prev_collision_impulse_ = raw_col;
  }

  // 4. Hazard-pin the active pre-decoded music slot (lock-free, zero allocations).
  int pinned_slot = -1;
  for (int attempt = 0; attempt < 8; ++attempt) {
    const int cand = active_music_slot_.load(std::memory_order_acquire);
    rt_pinned_slot_.store(cand, std::memory_order_seq_cst);
    if (active_music_slot_.load(std::memory_order_seq_cst) == cand) {
      pinned_slot = cand;
      break;
    }
    rt_pinned_slot_.store(-1, std::memory_order_release);
  }

  const float* music_data = nullptr;
  size_t music_frames = 0;
  int music_src_rate = sr;
  if (pinned_slot >= 0 && pinned_slot < kMusicSlots) {
    const auto& slot = music_slots_[static_cast<size_t>(pinned_slot)];
    if (slot.data != nullptr && slot.frames > 0u && slot.src_rate > 0) {
      music_data = slot.data;
      music_frames = slot.frames;
      music_src_rate = slot.src_rate;
      if (slot.generation != rt_music_gen_) {
        rt_music_gen_ = slot.generation;
        music_cursor_ = 0.0;
      }
    }
  }

  const double music_step =
      (music_frames > 0u) ? (static_cast<double>(music_src_rate) / static_cast<double>(sr)) : 0.0;

  // 5. Fast muted path: exact zero output while keeping VO timers and music cursor advancing.
  if (is_muted || master_vol <= 1.0e-6f) {
    std::memset(out_stereo, 0, frames * 2u * sizeof(float));
    if (vo_duck_remaining_samples_ > 0u) {
      vo_duck_remaining_samples_ =
          (vo_duck_remaining_samples_ > frames) ? (vo_duck_remaining_samples_ - frames) : 0u;
    }
    if (vo_duck_remaining_samples_ == 0u && vo_duck_seq_.load(std::memory_order_acquire) == rt_vo_duck_seq_) {
      vo_duck_active_.store(false, std::memory_order_release);
    }
    if (music_frames > 0u) {
      music_cursor_ += music_step * static_cast<double>(frames);
      const double mf = static_cast<double>(music_frames);
      if (music_cursor_ >= mf) {
        music_cursor_ = std::fmod(music_cursor_, mf);
      }
    }
    rt_pinned_slot_.store(-1, std::memory_order_release);
    stat_frames_rendered_.fetch_add(frames, std::memory_order_relaxed);
    stat_peak_abs_.store(0.0f, std::memory_order_relaxed);
    stat_rms_.store(0.0f, std::memory_order_relaxed);
    stat_music_playing_.store(false, std::memory_order_relaxed);
    return;
  }

  // 6. Per-block filter coefficients (all scalar, stack-only).
  const double target_rpm = (raw_rpm > 50.0) ? std::clamp(raw_rpm, 600.0, 14000.0) : 600.0;
  const float target_engine_on = (raw_rpm > 50.0) ? 1.0f : 0.0f;
  const double kSmoothFast = 1.0 - std::exp(-inv_sr / 0.012);
  const double kSmoothMed = 1.0 - std::exp(-inv_sr / 0.025);
  const float kDuckAttack = 1.0f - std::exp(static_cast<float>(-inv_sr / 0.020));
  const float kDuckRelease = 1.0f - std::exp(static_cast<float>(-inv_sr / 0.140));
  const float kPopDecay = std::exp(static_cast<float>(-inv_sr / 0.065));
  const float kThudDecay = std::exp(static_cast<float>(-inv_sr / 0.155));
  const float kExhaustLpAlpha = 1.0f - std::exp(static_cast<float>(-kTwoPi * (is_fm3_profile ? 1650.0 : 1250.0) * inv_sr));
  const float kWindLpAlpha = 1.0f - std::exp(static_cast<float>(-kTwoPi * 480.0 * inv_sr));
  const float kThudLpAlpha = 1.0f - std::exp(static_cast<float>(-kTwoPi * 190.0 * inv_sr));
  const float kPopLpAlpha = 1.0f - std::exp(static_cast<float>(-kTwoPi * 1400.0 * inv_sr));
  const float kReverbAlpha = 1.0f - std::exp(static_cast<float>(-kTwoPi * 360.0 * inv_sr));

  // Title-specific harmonic voicing: FM3 (0x3700) motorsport circuit vs FH2 (0x4000) open-world.
  const double firing_mult = is_fm3_profile ? 2.5 : 2.0;
  const float h4_weight = is_fm3_profile ? 0.16f : 0.09f;
  const float h5_weight = is_fm3_profile ? 0.10f : 0.05f;
  const float sub_weight = is_fm3_profile ? 0.14f : 0.22f;
  const float exhaust_scale = is_fm3_profile ? 0.30f : 0.27f;
  const float intake_scale = is_fm3_profile ? 0.17f : 0.15f;

  // Tyre bandpass center frequency based on surface type.
  double tyre_center_hz = 860.0;
  float tyre_tonal_mix = 0.58f;
  switch (rt_tel_.surface) {
    case 1:  // dirt / gravel
      tyre_center_hz = 410.0;
      tyre_tonal_mix = 0.15f;
      break;
    case 2:  // grass
      tyre_center_hz = 620.0;
      tyre_tonal_mix = 0.10f;
      break;
    case 3:  // curb / cobble
      tyre_center_hz = 260.0;
      tyre_tonal_mix = 0.22f;
      break;
    case 4:  // metal / bridge
      tyre_center_hz = 520.0;
      tyre_tonal_mix = 0.45f;
      break;
    case 5:  // mud
      tyre_center_hz = 300.0;
      tyre_tonal_mix = 0.12f;
      break;
    default:  // asphalt
      tyre_center_hz = is_fm3_profile ? 940.0 : 820.0;
      tyre_tonal_mix = 0.58f;
      break;
  }
  const float tyre_f = std::clamp(static_cast<float>(2.0 * std::sin(0.5 * kTwoPi * tyre_center_hz * inv_sr)), 0.02f, 0.85f);
  const float tyre_q_damp = (rt_tel_.surface == 0u) ? 0.38f : 0.72f;

  double sum_sq = 0.0;
  float block_peak = 0.0f;

  for (size_t i = 0; i < frames; ++i) {
    // Smooth telemetry parameters.
    smooth_rpm_ += (target_rpm - smooth_rpm_) * kSmoothFast;
    smooth_throttle_ += (raw_throttle - smooth_throttle_) * kSmoothFast;
    smooth_speed_ += (raw_speed - smooth_speed_) * kSmoothMed;
    smooth_slip_ += (raw_slip - smooth_slip_) * kSmoothFast;
    smooth_engine_on_ += (target_engine_on - smooth_engine_on_) * static_cast<float>(kSmoothFast);
    const float prev_aero = smooth_aero_;
    smooth_aero_ += (raw_aero - smooth_aero_) * static_cast<float>(kSmoothMed);
    const float aero_vel = std::fabs(smooth_aero_ - prev_aero) * static_cast<float>(sr);

    // --- Engine multi-harmonic synthesis ---
    const double fund_hz = (smooth_rpm_ / 60.0) * firing_mult;
    phase_eng_ += kTwoPi * fund_hz * inv_sr;
    phase_intake_ += kTwoPi * (fund_hz * 1.5) * inv_sr;
    if (phase_eng_ >= kTwoPi) phase_eng_ -= kTwoPi;
    if (phase_intake_ >= kTwoPi) phase_intake_ -= kTwoPi;

    // Rev-limiter fuel cut stutter near redline.
    float limiter_gate = 1.0f;
    if (smooth_rpm_ >= raw_redline * 0.965 && smooth_throttle_ > 0.35) {
      const double lim_hz = is_fm3_profile ? 21.0 : 17.5;
      phase_limiter_ += kTwoPi * lim_hz * inv_sr;
      if (phase_limiter_ >= kTwoPi) phase_limiter_ -= kTwoPi;
      limiter_gate = (phase_limiter_ < (kTwoPi * 0.58)) ? 1.0f : 0.14f;
    }

    const float rpm_norm = static_cast<float>(std::clamp((smooth_rpm_ - 700.0) / std::max(1000.0, raw_redline - 700.0), 0.0, 1.1));
    const float load_env = (0.30f + 0.70f * static_cast<float>(smooth_throttle_)) * limiter_gate;

    const float raw_exhaust =
        sub_weight * static_cast<float>(std::sin(phase_eng_ * 0.5)) +
        0.52f * static_cast<float>(std::sin(phase_eng_)) +
        0.30f * static_cast<float>(std::sin(phase_eng_ * 2.0)) +
        0.16f * static_cast<float>(std::sin(phase_eng_ * 3.0)) +
        h4_weight * static_cast<float>(std::sin(phase_eng_ * 4.0)) +
        h5_weight * static_cast<float>(std::sin(phase_eng_ * 5.0));

    // Load-shaped soft saturation + exhaust low-pass resonance.
    const float drive_amt = 1.0f + 1.35f * static_cast<float>(smooth_throttle_) + 0.55f * rpm_norm;
    const float shaped_exhaust = std::tanh(raw_exhaust * drive_amt * 0.65f);
    exhaust_lp_ += (shaped_exhaust - exhaust_lp_) * kExhaustLpAlpha;
    const float exhaust = (0.55f * exhaust_lp_ + 0.45f * shaped_exhaust) *
                          rt_profile_.engine_exhaust_gain * load_env * exhaust_scale * smooth_engine_on_;

    const float intake_wave =
        0.62f * static_cast<float>(std::sin(phase_intake_)) +
        0.38f * static_cast<float>(std::sin(phase_intake_ * 2.0));
    const float intake = intake_wave * rt_profile_.engine_intake_gain *
                         (0.22f + 0.78f * static_cast<float>(smooth_throttle_)) *
                         (0.45f + 0.55f * rpm_norm) * intake_scale * smooth_engine_on_;

    // Sequential gearbox whine proportional to speed + RPM.
    const double whine_hz = 290.0 + smooth_speed_ * 25.0 + smooth_rpm_ * 0.055;
    phase_whine_ += kTwoPi * whine_hz * inv_sr;
    if (phase_whine_ >= kTwoPi) phase_whine_ -= kTwoPi;
    const float whine_speed_env = static_cast<float>(std::clamp(smooth_speed_ / 40.0, 0.0, 1.0));
    const float whine = static_cast<float>(std::sin(phase_whine_)) * rt_profile_.gearbox_whine_gain *
                        whine_speed_env * (0.55f + 0.45f * static_cast<float>(smooth_throttle_)) * 0.09f *
                        smooth_engine_on_;

    // Gearshift pop / exhaust backfire crackle decay.
    const float white = next_noise(rng_state_);
    float pop_sig = 0.0f;
    if (pop_env_ > 1.0e-4f) {
      pop_lp_ += (white - pop_lp_) * kPopLpAlpha;
      const float crackle = (pop_env_ > 0.55f) ? (0.65f * white + 0.35f * pop_lp_) : pop_lp_;
      pop_sig = crackle * pop_env_ * pop_env_ * (is_fm3_profile ? 0.38f : 0.34f);
      pop_env_ *= kPopDecay;
    } else {
      pop_env_ = 0.0f;
    }

    // --- Tyre scrub / screech filtered noise + surface rumble ---
    const double eff_slip = smooth_slip_ + ((rt_tel_.handbrake && smooth_speed_ > 2.5) ? 0.55 : 0.0) +
                            ((raw_brake > 0.75 && smooth_speed_ > 10.0) ? 0.18 : 0.0);
    float tyre_sig = 0.0f;
    if (eff_slip > static_cast<double>(rt_profile_.tyre_screech_threshold) && smooth_speed_ > 1.5) {
      const float slip_env = static_cast<float>(
          std::clamp((eff_slip - static_cast<double>(rt_profile_.tyre_screech_threshold)) * 1.65, 0.0, 1.0));
      // State-variable bandpass on noise.
      const float hp = white - tyre_bp_y2_ - tyre_q_damp * tyre_bp_y1_;
      tyre_bp_y1_ += tyre_f * hp;
      tyre_bp_y2_ += tyre_f * tyre_bp_y1_;
      phase_tyre_ += kTwoPi * (tyre_center_hz + 170.0 * static_cast<double>(slip_env)) * inv_sr;
      if (phase_tyre_ >= kTwoPi) phase_tyre_ -= kTwoPi;
      const float tonal = static_cast<float>(std::sin(phase_tyre_));
      tyre_sig = (tyre_tonal_mix * tonal + (1.0f - tyre_tonal_mix) * std::clamp(tyre_bp_y1_, -1.5f, 1.5f)) *
                 slip_env * rt_profile_.tyre_screech_gain * 0.20f;
    }

    // Curb / cobble rumble when driving over surface 3.
    float curb_sig = 0.0f;
    if (rt_tel_.surface == 3u && smooth_speed_ > 1.5) {
      phase_curb_ += kTwoPi * (30.0 + smooth_speed_ * 0.95) * inv_sr;
      if (phase_curb_ >= kTwoPi) phase_curb_ -= kTwoPi;
      const float spd_env = static_cast<float>(std::clamp(smooth_speed_ / 25.0, 0.0, 1.0));
      curb_sig = static_cast<float>(std::sin(phase_curb_)) * spd_env * rt_profile_.curb_rumble_gain * 0.16f;
    }

    // --- Aerodynamic wind rush + active-aero servo whoosh ---
    const float speed_norm = static_cast<float>(std::clamp(smooth_speed_ / 75.0, 0.0, 1.35));
    const float wind_gain = speed_norm * speed_norm * 0.085f;
    wind_lp1_ += (white - wind_lp1_) * kWindLpAlpha;
    wind_lp2_ += (wind_lp1_ - wind_lp2_) * kWindLpAlpha;
    float wind_sig = wind_lp2_ * wind_gain;

    // Active aero servo / airflow modulation when wing moves or deploys at speed.
    if (aero_vel > 0.02f || (smooth_aero_ > 0.05f && smooth_speed_ > 18.0)) {
      const double aero_hz = 220.0 + 340.0 * static_cast<double>(smooth_aero_) + smooth_speed_ * 2.5;
      phase_aero_ += kTwoPi * aero_hz * inv_sr;
      if (phase_aero_ >= kTwoPi) phase_aero_ -= kTwoPi;
      const float servo_env = std::clamp(aero_vel * 0.25f, 0.0f, 1.0f);
      const float drag_env = smooth_aero_ * static_cast<float>(std::clamp(smooth_speed_ / 60.0, 0.0, 1.0));
      wind_sig += (static_cast<float>(std::sin(phase_aero_)) * servo_env * 0.06f) +
                  (wind_lp1_ * drag_env * 0.045f);
    }

    // --- Collision impulse low-pass thud ---
    float thud_sig = 0.0f;
    if (thud_env_ > 1.0e-4f) {
      const double thud_hz = 38.0 + 78.0 * static_cast<double>(thud_env_);
      phase_thud_ += kTwoPi * thud_hz * inv_sr;
      if (phase_thud_ >= kTwoPi) phase_thud_ -= kTwoPi;
      thud_lp_ += (white - thud_lp_) * kThudLpAlpha;
      const float impact_body = 0.72f * static_cast<float>(std::sin(phase_thud_)) + 0.28f * thud_lp_;
      thud_sig = impact_body * thud_env_ * std::min(1.2f, thud_strength_) * 0.48f;
      thud_env_ *= kThudDecay;
    } else {
      thud_env_ = 0.0f;
      thud_strength_ = 0.0f;
    }

    // --- VO ducking envelope ---
    float duck_target = 1.0f;
    if (vo_duck_remaining_samples_ > 0u) {
      --vo_duck_remaining_samples_;
      duck_target = kVoDuckGainLinear;
    }
    const float duck_alpha = (duck_target < current_duck_) ? kDuckAttack : kDuckRelease;
    current_duck_ += (duck_target - current_duck_) * duck_alpha;

    // --- Pre-decoded stereo music playback + linear resampling ---
    float mus_l = 0.0f;
    float mus_r = 0.0f;
    if (music_frames > 0u && music_vol > 1.0e-5f) {
      const double mf = static_cast<double>(music_frames);
      while (music_cursor_ >= mf) music_cursor_ -= mf;
      if (music_cursor_ < 0.0) music_cursor_ = 0.0;
      const size_t i0 = static_cast<size_t>(music_cursor_);
      const size_t i1 = (i0 + 1u < music_frames) ? (i0 + 1u) : 0u;
      const float frac = static_cast<float>(music_cursor_ - static_cast<double>(i0));
      const float l0 = music_data[i0 * 2u];
      const float r0 = music_data[i0 * 2u + 1u];
      const float l1 = music_data[i1 * 2u];
      const float r1 = music_data[i1 * 2u + 1u];
      const float gain = music_vol * current_duck_;
      mus_l = (l0 + (l1 - l0) * frac) * gain;
      mus_r = (r0 + (r1 - r0) * frac) * gain;
      music_cursor_ += music_step;
    }

    // --- Stereo mixdown + subtle cockpit reverb sheen + master soft limiter ---
    const float sfx_center = exhaust + intake + whine + pop_sig + tyre_sig + curb_sig + wind_sig + thud_sig;
    float dry_l = sfx_center + intake * 0.14f - exhaust * 0.07f + wind_sig * 0.18f;
    float dry_r = sfx_center - intake * 0.14f + exhaust * 0.07f - wind_sig * 0.18f;

    const float wet = rt_profile_.cockpit_reverb_wet * 0.16f;
    reverb_l_ += (dry_r - reverb_l_) * kReverbAlpha;
    reverb_r_ += (dry_l - reverb_r_) * kReverbAlpha;

    const float mix_l = soft_limit((dry_l + reverb_l_ * wet + mus_l) * master_vol);
    const float mix_r = soft_limit((dry_r + reverb_r_ * wet + mus_r) * master_vol);

    out_stereo[i * 2u] = mix_l;
    out_stereo[i * 2u + 1u] = mix_r;

    const float abs_l = std::fabs(mix_l);
    const float abs_r = std::fabs(mix_r);
    block_peak = std::max(block_peak, std::max(abs_l, abs_r));
    sum_sq += static_cast<double>(mix_l) * static_cast<double>(mix_l) +
              static_cast<double>(mix_r) * static_cast<double>(mix_r);
  }

  // Flush any tiny filter denormals once per block.
  exhaust_lp_ = flush_denormal(exhaust_lp_);
  tyre_bp_y1_ = flush_denormal(tyre_bp_y1_);
  tyre_bp_y2_ = flush_denormal(tyre_bp_y2_);
  wind_lp1_ = flush_denormal(wind_lp1_);
  wind_lp2_ = flush_denormal(wind_lp2_);
  pop_lp_ = flush_denormal(pop_lp_);
  thud_lp_ = flush_denormal(thud_lp_);
  reverb_l_ = flush_denormal(reverb_l_);
  reverb_r_ = flush_denormal(reverb_r_);

  if (vo_duck_remaining_samples_ == 0u && vo_duck_seq_.load(std::memory_order_acquire) == rt_vo_duck_seq_) {
    vo_duck_active_.store(false, std::memory_order_release);
  }

  // Release hazard pin on music slot.
  rt_pinned_slot_.store(-1, std::memory_order_release);

  // Publish RT metrics.
  const float block_rms = static_cast<float>(std::sqrt(sum_sq / static_cast<double>(frames * 2u)));
  stat_frames_rendered_.fetch_add(frames, std::memory_order_relaxed);
  stat_peak_abs_.store(block_peak, std::memory_order_relaxed);
  stat_rms_.store(block_rms, std::memory_order_relaxed);
  stat_music_playing_.store(music_frames > 0u && music_vol > 1.0e-5f, std::memory_order_relaxed);
}

LiveMixerStats LiveMultiTitleMixer::stats() const {
  LiveMixerStats s{};
  s.frames_rendered = stat_frames_rendered_.load(std::memory_order_relaxed);
  s.peak_abs = stat_peak_abs_.load(std::memory_order_relaxed);
  s.rms = stat_rms_.load(std::memory_order_relaxed);
  s.music_playing = stat_music_playing_.load(std::memory_order_relaxed);
  return s;
}

}  // namespace audio
