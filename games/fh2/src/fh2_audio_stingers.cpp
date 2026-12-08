#include "fh2_audio_stingers.h"

#include <algorithm>
#include <cmath>

namespace shift::games::fh2 {
namespace {

constexpr double kPi = 3.14159265358979323846;

double next_white(uint32_t& rng) {
  rng ^= rng << 13;
  rng ^= rng >> 17;
  rng ^= rng << 5;
  return double(rng & 0xFFFFu) / 32768.0 - 1.0;
}

double freeroam_stinger_duration(uint8_t kind) {
  switch (kind) {
    case 1u:  // kBoardSmash
      return 0.65;
    case 2u:  // kSpeedTrapFlash
      return 0.42;
    case 3u:  // kSpeedTrapPb
      return 0.78;
    case 4u:  // kPerkUnlock
      return 0.62;
    case 5u:  // kFastTravel
      return 0.50;
    default:
      return 0.0;
  }
}

double eval_freeroam_stinger_sample(uint8_t kind, double t, double dt, Fh2FreeroamStingerRtState& st) {
  const double noise = next_white(st.rng);
  if (kind == 1u) {
    // Bonus board smash: wood crack burst + low thud + crisp celebratory chime.
    const double a_lp = 1.0 - std::exp(-2.0 * kPi * 1200.0 * dt);
    st.lp += a_lp * (noise - st.lp);
    const double crack = st.lp * 0.28 * std::exp(-t * 18.0);
    const double f_thud = 72.0 - 34.0 * std::min(t / 0.18, 1.0);
    st.phase1 += 2.0 * kPi * f_thud * dt;
    const double thud = 0.18 * std::exp(-t * 11.0) * std::sin(st.phase1);
    const double f_chime = (t < 0.10) ? 659.25 : 987.77;
    st.phase2 += 2.0 * kPi * f_chime * dt;
    const double chime = 0.09 * std::exp(-std::max(0.0, t - 0.04) * 5.2) * std::sin(st.phase2);
    return crack + thud + chime;
  }
  if (kind == 2u || kind == 3u) {
    // Speed trap camera shutter + flash pop (+ ascending PB triad for kind == 3).
    const double shutter = (t < 0.022) ? (noise * 0.30 * std::exp(-t * 120.0)) : 0.0;
    const double flash_pop = (t >= 0.015 && t < 0.14) ? (noise * 0.12 * std::exp(-(t - 0.015) * 28.0)) : 0.0;
    double f_tone = 880.0;
    if (kind == 3u) {
      f_tone = (t < 0.12) ? 587.33 : ((t < 0.25) ? 880.0 : 1174.66);
    }
    st.phase1 += 2.0 * kPi * f_tone * dt;
    const double tone_env = (kind == 3u ? 0.095 : 0.065) * std::exp(-std::max(0.0, t - 0.03) * 4.5);
    return shutter + flash_pop + tone_env * std::sin(st.phase1);
  }
  if (kind == 4u) {
    // Perk unlock: clean ascending crystalline Horizon chord chime.
    const double f1 = (t < 0.09) ? 523.25 : ((t < 0.19) ? 659.25 : ((t < 0.30) ? 783.99 : 1046.50));
    st.phase1 += 2.0 * kPi * f1 * dt;
    st.phase2 += 2.0 * kPi * (f1 * 0.5) * dt;
    const double env = 0.095 * std::clamp(t / 0.012, 0.0, 1.0) * std::exp(-t * 4.8);
    return env * (std::sin(st.phase1) + 0.45 * std::sin(st.phase2));
  }
  if (kind == 5u) {
    // Fast travel transition low-passed stereo sweep whoosh.
    const double cutoff = 180.0 + 950.0 * std::sin(std::clamp(t / 0.50, 0.0, 1.0) * kPi);
    const double a_lp = 1.0 - std::exp(-2.0 * kPi * cutoff * dt);
    st.lp += a_lp * (noise - st.lp);
    const double env = 0.16 * std::sin(std::clamp(t / 0.50, 0.0, 1.0) * kPi);
    return st.lp * env;
  }
  return 0.0;
}

}  // namespace

void mix_fh2_race_pack_and_stinger(float* out_interleaved, size_t frames, int sample_rate, int mode, double load_norm,
                                   uint32_t stinger_seq, bool stinger_is_go, Fh2RaceStingerRtState& st) {
  if (stinger_seq != st.seen_seq) {
    st.seen_seq = stinger_seq;
    st.t = 0.0;
    st.phase = st.hi_phase = 0.0;
    st.is_go = stinger_is_go;
  }
  if (mode <= 0 && st.t >= 1.0) return;
  const double dt = 1.0 / double(std::max(8000, sample_rate));
  const double a_lp = 1.0 - std::exp(-2.0 * kPi * 42.0 * dt);
  const double a_hp = std::exp(-2.0 * kPi * 22.0 * dt);
  const double g_sub = (mode == 1) ? 0.40 : ((mode >= 2) ? (0.44 + 0.46 * load_norm) : 0.0);
  for (size_t i = 0; i < frames; ++i) {
    double add = 0.0;
    if (g_sub > 1e-4) {
      const double n = next_white(st.sub_rng);
      st.sub_lp1 += a_lp * (n - st.sub_lp1);
      st.sub_lp2 += a_lp * (st.sub_lp1 - st.sub_lp2);
      st.sub_hp = a_hp * (st.sub_hp + st.sub_lp2 - st.sub_prev);
      st.sub_prev = st.sub_lp2;
      add += st.sub_hp * g_sub;
    }
    if (st.t < 1.0) {
      const double f_sub = (st.is_go ? 40.0 : 35.0) - 8.0 * std::min(st.t, 0.5);
      const double f_hi = st.is_go ? 880.0 : 440.0;
      st.phase += 2.0 * kPi * f_sub * dt;
      st.hi_phase += 2.0 * kPi * f_hi * dt;
      const double env_s = (st.is_go ? 0.085 : 0.065) * std::exp(-st.t * (st.is_go ? 2.6 : 3.8));
      const double env_m = (st.is_go ? 0.045 : 0.032) * std::exp(-st.t * (st.is_go ? 3.2 : 5.0));
      add += env_s * std::sin(st.phase) + env_m * (std::sin(st.phase * 2.0) + 0.55 * std::sin(st.hi_phase));
      st.t += dt;
    }
    out_interleaved[i * 2u] = std::clamp(out_interleaved[i * 2u] + float(add), -1.0f, 1.0f);
    out_interleaved[i * 2u + 1u] = std::clamp(out_interleaved[i * 2u + 1u] + float(add), -1.0f, 1.0f);
  }
}

void mix_fh2_freeroam_stinger(float* out_interleaved, size_t frames, int sample_rate, uint32_t seq, uint8_t kind,
                              float sfx_gain, Fh2FreeroamStingerRtState& st) {
  if (seq != st.seen_seq) {
    st.seen_seq = seq;
    st.active_kind = kind;
    st.t = 0.0;
    st.phase1 = st.phase2 = 0.0;
    st.lp = 0.0;
  }
  const double dur = freeroam_stinger_duration(st.active_kind);
  if (st.active_kind == 0u || st.t >= dur || sfx_gain <= 1e-4f) return;
  const double dt = 1.0 / double(std::max(8000, sample_rate));
  const double g = std::clamp(double(sfx_gain), 0.0, 2.0);
  for (size_t i = 0; i < frames; ++i) {
    if (st.t >= dur) break;
    const double s = eval_freeroam_stinger_sample(st.active_kind, st.t, dt, st) * g;
    st.t += dt;
    out_interleaved[i * 2u] = std::clamp(out_interleaved[i * 2u] + float(s), -1.0f, 1.0f);
    out_interleaved[i * 2u + 1u] = std::clamp(out_interleaved[i * 2u + 1u] + float(s), -1.0f, 1.0f);
  }
}

void apply_fh2_menu_audio_filter(float* out_interleaved, size_t frames, int sample_rate, int menu_mode,
                                 Fh2MenuAudioRtState& st) {
  if (menu_mode <= 0 || !out_interleaved || frames == 0u) return;
  const double dt = 1.0 / double(std::max(8000, sample_rate));
  if (menu_mode >= 2) {
    // World Map / Fast Travel modal: heavily ducked & muffled background (matches Oracle -54 dB map floor).
    const double a_lpf = 1.0 - std::exp(-2.0 * kPi * 1200.0 * dt);
    constexpr double kMapGain = 0.065;
    for (size_t i = 0; i < frames; ++i) {
      st.lpf_l += a_lpf * (double(out_interleaved[i * 2u]) - st.lpf_l);
      st.lpf_r += a_lpf * (double(out_interleaved[i * 2u + 1u]) - st.lpf_r);
      out_interleaved[i * 2u] = float(std::clamp(st.lpf_l * kMapGain, -1.0, 1.0));
      out_interleaved[i * 2u + 1u] = float(std::clamp(st.lpf_r * kMapGain, -1.0, 1.0));
    }
    return;
  }
  // Pause / Perks / Autoshow / Hub Garage menus: 2.8 kHz LPF + -3.5 dB attenuation + warm 22-38 Hz room sub-bass.
  const double a_lpf = 1.0 - std::exp(-2.0 * kPi * 2800.0 * dt);
  const double a_sub_lp = 1.0 - std::exp(-2.0 * kPi * 38.0 * dt);
  const double a_sub_hp = std::exp(-2.0 * kPi * 22.0 * dt);
  constexpr double kMenuGain = 0.66;
  constexpr double kMenuSubGain = 1.80;
  for (size_t i = 0; i < frames; ++i) {
    st.lpf_l += a_lpf * (double(out_interleaved[i * 2u]) - st.lpf_l);
    st.lpf_r += a_lpf * (double(out_interleaved[i * 2u + 1u]) - st.lpf_r);
    const double n = next_white(st.rng);
    st.sub_lp1 += a_sub_lp * (n - st.sub_lp1);
    st.sub_lp2 += a_sub_lp * (st.sub_lp1 - st.sub_lp2);
    st.sub_hp = a_sub_hp * (st.sub_hp + st.sub_lp2 - st.sub_prev);
    st.sub_prev = st.sub_lp2;
    const double sub = st.sub_hp * kMenuSubGain;
    out_interleaved[i * 2u] = float(std::clamp(st.lpf_l * kMenuGain + sub, -1.0, 1.0));
    out_interleaved[i * 2u + 1u] = float(std::clamp(st.lpf_r * kMenuGain + sub, -1.0, 1.0));
  }
}

}  // namespace shift::games::fh2
