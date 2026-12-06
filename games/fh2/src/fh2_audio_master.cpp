// FH2 retail console mastering bus & stereo Southern Europe world ambience.
#include "games/fh2/fh2_audio_master.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <vector>

#include "shift/core/io_utils.h"

namespace shift::games::fh2 {
namespace {

constexpr double kPi = 3.14159265358979323846;

struct Biquad {
  double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0;
  double z1 = 0.0, z2 = 0.0;

  void set_highpass(double sr, double fc, double q) {
    const double w0 = 2.0 * kPi * fc / sr;
    const double cw = std::cos(w0);
    const double alpha = std::sin(w0) / (2.0 * q);
    const double a0 = 1.0 + alpha;
    b0 = ((1.0 + cw) * 0.5) / a0;
    b1 = -(1.0 + cw) / a0;
    b2 = ((1.0 + cw) * 0.5) / a0;
    a1 = (-2.0 * cw) / a0;
    a2 = (1.0 - alpha) / a0;
  }

  void set_peaking(double sr, double fc, double q, double gain_db) {
    const double a = std::pow(10.0, gain_db / 40.0);
    const double w0 = 2.0 * kPi * fc / sr;
    const double cw = std::cos(w0);
    const double alpha = std::sin(w0) / (2.0 * q);
    const double a0 = 1.0 + alpha / a;
    b0 = (1.0 + alpha * a) / a0;
    b1 = (-2.0 * cw) / a0;
    b2 = (1.0 - alpha * a) / a0;
    a1 = (-2.0 * cw) / a0;
    a2 = (1.0 - alpha / a) / a0;
  }

  void set_highshelf(double sr, double fc, double gain_db) {
    const double a = std::pow(10.0, gain_db / 40.0);
    const double w0 = 2.0 * kPi * fc / sr;
    const double cw = std::cos(w0);
    const double sw = std::sin(w0);
    const double beta = 2.0 * std::sqrt(a) * (sw * 0.5) * std::sqrt(2.0);
    const double a0 = (a + 1.0) - (a - 1.0) * cw + beta;
    b0 = (a * ((a + 1.0) + (a - 1.0) * cw + beta)) / a0;
    b1 = (-2.0 * a * ((a - 1.0) + (a + 1.0) * cw)) / a0;
    b2 = (a * ((a + 1.0) + (a - 1.0) * cw - beta)) / a0;
    a1 = (2.0 * ((a - 1.0) - (a + 1.0) * cw)) / a0;
    a2 = ((a + 1.0) - (a - 1.0) * cw - beta) / a0;
  }

  void set_lowpass(double sr, double fc, double q) {
    const double w0 = 2.0 * kPi * fc / sr;
    const double cw = std::cos(w0);
    const double alpha = std::sin(w0) / (2.0 * q);
    const double a0 = 1.0 + alpha;
    b0 = ((1.0 - cw) * 0.5) / a0;
    b1 = (1.0 - cw) / a0;
    b2 = ((1.0 - cw) * 0.5) / a0;
    a1 = (-2.0 * cw) / a0;
    a2 = (1.0 - alpha) / a0;
  }

  double step(double x) {
    const double y = b0 * x + z1;
    z1 = b1 * x - a1 * y + z2;
    z2 = b2 * x - a2 * y;
    return y;
  }
};

struct XorShift32 {
  uint32_t s = 0x51A7F00Du;
  double next_bi() {
    uint32_t x = s;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    s = x;
    return (double(x & 0xFFFFFFu) / double(0x800000u)) - 1.0;
  }
};

struct WavData {
  uint16_t format = 0;
  uint16_t channels = 0;
  uint32_t sample_rate = 0;
  uint16_t bits = 0;
  std::vector<float> samples;
};

bool read_wav_file(const std::filesystem::path& path, WavData& out) {
  std::vector<uint8_t> raw;
  if (!shift::core::read_binary_file(path, raw) || raw.size() < 44u) return false;
  size_t pos = 12u;
  std::vector<uint8_t> pcm;
  while (pos + 8u <= raw.size()) {
    uint32_t sz = 0;
    std::memcpy(&sz, &raw[pos + 4u], 4u);
    if (std::memcmp(&raw[pos], "fmt ", 4u) == 0 && pos + 24u <= raw.size()) {
      std::memcpy(&out.format, &raw[pos + 8u], 2u);
      std::memcpy(&out.channels, &raw[pos + 10u], 2u);
      std::memcpy(&out.sample_rate, &raw[pos + 12u], 4u);
      std::memcpy(&out.bits, &raw[pos + 22u], 2u);
    } else if (std::memcmp(&raw[pos], "data", 4u) == 0 && pos + 8u + sz <= raw.size()) {
      pcm.assign(raw.begin() + static_cast<std::ptrdiff_t>(pos + 8u),
                 raw.begin() + static_cast<std::ptrdiff_t>(pos + 8u + sz));
    }
    pos += 8u + sz + (sz & 1u);
  }
  if (out.channels != 2u || out.sample_rate == 0u || pcm.empty()) return false;
  if (out.format == 1u && out.bits == 16u) {
    const size_t n = pcm.size() / 2u;
    out.samples.resize(n);
    for (size_t i = 0; i < n; ++i) {
      int16_t v = 0;
      std::memcpy(&v, &pcm[i * 2u], 2u);
      out.samples[i] = float(v) / 32768.0f;
    }
    return true;
  }
  if (out.format == 3u && out.bits == 32u) {
    const size_t n = pcm.size() / 4u;
    out.samples.resize(n);
    std::memcpy(out.samples.data(), pcm.data(), n * 4u);
    return true;
  }
  return false;
}

bool write_wav_pcm16(const std::filesystem::path& path, const WavData& wav) {
  std::ofstream ofs(path, std::ios::binary | std::ios::trunc);
  if (!ofs) return false;
  const uint32_t data_bytes = static_cast<uint32_t>(wav.samples.size() * 2u);
  const uint32_t riff_sz = 36u + data_bytes;
  const uint16_t fmt = 1u;
  const uint16_t ch = wav.channels;
  const uint32_t sr = wav.sample_rate;
  const uint32_t byte_rate = sr * ch * 2u;
  const uint16_t align = static_cast<uint16_t>(ch * 2u);
  const uint16_t bits = 16u;
  const uint32_t fmt_sz = 16u;
  ofs.write("RIFF", 4);
  ofs.write(reinterpret_cast<const char*>(&riff_sz), 4);
  ofs.write("WAVEfmt ", 8);
  ofs.write(reinterpret_cast<const char*>(&fmt_sz), 4);
  ofs.write(reinterpret_cast<const char*>(&fmt), 2);
  ofs.write(reinterpret_cast<const char*>(&ch), 2);
  ofs.write(reinterpret_cast<const char*>(&sr), 4);
  ofs.write(reinterpret_cast<const char*>(&byte_rate), 4);
  ofs.write(reinterpret_cast<const char*>(&align), 2);
  ofs.write(reinterpret_cast<const char*>(&bits), 2);
  ofs.write("data", 4);
  ofs.write(reinterpret_cast<const char*>(&data_bytes), 4);
  std::vector<int16_t> out(wav.samples.size());
  for (size_t i = 0; i < wav.samples.size(); ++i) {
    const double c = std::clamp(double(wav.samples[i]), -1.0, 1.0);
    out[i] = static_cast<int16_t>(std::lrint(c * 32767.0));
  }
  ofs.write(reinterpret_cast<const char*>(out.data()), static_cast<std::streamsize>(out.size() * 2u));
  return bool(ofs);
}

struct Fh2MasterFilters {
  Biquad dc_hp[2], idle_hp[2], mid_pk[2], hi_sh[2], out_lp[2];
  Biquad sub31_hp[2], sub31_lp[2], sub63_hp[2], sub63_lp[2], sub125_hp[2], sub125_lp[2];
  Biquad amb_hp[2], amb_bp_lo[2], amb_bp_mid[2], amb_bp_hi[2], road_bp[2], exh_bp[2];

  void init(double sr) {
    for (int c = 0; c < 2; ++c) {
      dc_hp[c].set_highpass(sr, 20.0, 0.707);
      idle_hp[c].set_highpass(sr, 52.0, 0.707);
      mid_pk[c].set_peaking(sr, 500.0, 0.85, 2.8);
      hi_sh[c].set_highshelf(sr, 1600.0, -3.4);
      out_lp[c].set_lowpass(sr, 13600.0, 0.707);
      sub31_hp[c].set_highpass(sr, 22.0, 0.707);
      sub31_lp[c].set_lowpass(sr, 44.0, 0.707);
      sub63_hp[c].set_highpass(sr, 46.0, 0.90);
      sub63_lp[c].set_lowpass(sr, 86.0, 0.90);
      sub125_hp[c].set_highpass(sr, 92.0, 0.90);
      sub125_lp[c].set_lowpass(sr, 180.0, 0.85);
      amb_hp[c].set_highpass(sr, 95.0, 0.707);
      amb_bp_lo[c].set_lowpass(sr, 850.0, 0.707);
      amb_bp_mid[c].set_lowpass(sr, 2800.0, 0.707);
      amb_bp_hi[c].set_lowpass(sr, 10800.0, 0.707);
      road_bp[c].set_lowpass(sr, 1150.0, 0.707);
      exh_bp[c].set_lowpass(sr, 620.0, 0.707);
    }
  }
};

}  // namespace

bool apply_fh2_retail_master_wav(const std::filesystem::path& wav_path,
                                 std::span<const audio::LiveAudioTelemetry> frames, double frame_dt_s,
                                 std::string* error) {
  WavData wav{};
  if (!read_wav_file(wav_path, wav)) {
    if (error) *error = "failed to read WAV for FH2 mastering";
    return false;
  }

  const double sr = double(wav.sample_rate);
  const size_t n_frames = wav.samples.size() / 2u;
  const double inv_fdt = frame_dt_s > 1e-6 ? (1.0 / frame_dt_s) : 120.0;

  // Dual-channel console mastering EQ + sub-bass chassis rumble + Southern Europe ambience bus.
  Fh2MasterFilters flt;
  flt.init(sr);

  // Short 1.1 ms Haas stereo exhaust micro-delay + 45 ms exhaust reverb sustain tap across gear shifts.
  const size_t delay_len = std::max<size_t>(1u, static_cast<size_t>(sr * 0.0011));
  std::vector<double> haas_buf(delay_len, 0.0);
  size_t haas_pos = 0;

  XorShift32 rng_l{0x12345678u};
  XorShift32 rng_r{0x9E3779B9u};
  XorShift32 rng_c{0xA5A55A5Au};
  double thr_smooth = 0.0;
  double spd_smooth = 0.0;
  double eng_rms_env = 0.06;
  const double thr_alpha = 1.0 - std::exp(-1.0 / (sr * 0.24));
  const double spd_alpha = 1.0 - std::exp(-1.0 / (sr * 0.15));
  const double env_alpha = 1.0 - std::exp(-1.0 / (sr * 0.04));

  for (size_t i = 0; i < n_frames; ++i) {
    const double t_s = double(i) / sr;
    double throttle = 0.0;
    double speed_01 = 0.0;
    if (!frames.empty()) {
      const size_t fi = std::min(frames.size() - 1u, static_cast<size_t>(t_s * inv_fdt));
      throttle = std::clamp(double(frames[fi].throttle), 0.0, 1.0);
      speed_01 = std::clamp(std::fabs(double(frames[fi].speed_mps)) / 32.0, 0.0, 1.0);
    }
    thr_smooth += (throttle - thr_smooth) * thr_alpha;
    spd_smooth += (speed_01 - spd_smooth) * spd_alpha;

    const double in_l = double(wav.samples[i * 2u]);
    const double in_r = double(wav.samples[i * 2u + 1u]);
    const double inst_amp = 0.5 * (std::fabs(in_l) + std::fabs(in_r));
    eng_rms_env += (inst_amp - eng_rms_env) * env_alpha;

    // Gentle console limiter/sustain bridges momentary clutch-cut dips during WOT upshifts.
    // Match Xbox 360 XAudio2 28 ms hardware preroll + smooth cosine fade-in (zero click).
    const double fade_in =
        (t_s < 0.028) ? 0.0 : ((t_s < 0.064) ? (0.5 - 0.5 * std::cos(kPi * (t_s - 0.028) / 0.036)) : 1.0);
    const double shift_comp =
        (thr_smooth > 0.35 && eng_rms_env > 0.006) ? std::clamp(0.155 / (eng_rms_env + 0.038), 0.76, 2.15) : 1.0;
    const double eng_gain = (0.43 + 0.12 * thr_smooth + 0.14 * spd_smooth) * shift_comp;
    const double sl = in_l * eng_gain;
    const double sr_v = in_r * eng_gain;
    const double raw_l = (1.0 - thr_smooth) * flt.idle_hp[0].step(sl) + thr_smooth * flt.dc_hp[0].step(sl);
    const double raw_r = (1.0 - thr_smooth) * flt.idle_hp[1].step(sr_v) + thr_smooth * flt.dc_hp[1].step(sr_v);
    double l = flt.hi_sh[0].step(flt.mid_pk[0].step(raw_l));
    double r = flt.hi_sh[1].step(flt.mid_pk[1].step(raw_r));

    const double r_del = haas_buf[haas_pos];
    haas_buf[haas_pos] = r;
    haas_pos = (haas_pos + 1u) % delay_len;
    r = 0.80 * r + 0.20 * r_del;

    // Stereo correlated noise source for chassis/tire sub-bass rumble & Southern Europe ambience.
    const double nc = rng_c.next_bi();
    const double nl = 0.56 * nc + 0.44 * rng_l.next_bi();
    const double nr = 0.56 * nc + 0.44 * rng_r.next_bi();
    const double load = std::max(thr_smooth, spd_smooth);
    const double b31_l = flt.sub31_lp[0].step(flt.sub31_hp[0].step(nl)) * (0.032 + 0.50 * load);
    const double b31_r = flt.sub31_lp[1].step(flt.sub31_hp[1].step(nr)) * (0.032 + 0.50 * load);
    const double b63_l = flt.sub63_lp[0].step(flt.sub63_hp[0].step(nl)) * (0.012 + 0.90 * load);
    const double b63_r = flt.sub63_lp[1].step(flt.sub63_hp[1].step(nr)) * (0.012 + 0.90 * load);
    const double b125_l = flt.sub125_lp[0].step(flt.sub125_hp[0].step(nl)) * (0.64 * (1.0 - thr_smooth) + 0.28 * load);
    const double b125_r = flt.sub125_lp[1].step(flt.sub125_hp[1].step(nr)) * (0.64 * (1.0 - thr_smooth) + 0.28 * load);
    const double sub_l = b31_l + b63_l + b125_l;
    const double sub_r = b31_r + b63_r + b125_r;

    // Stereo night ambience bed + speed-coupled asphalt tire/wind roar + exhaust tail resonance.
    const double fl = flt.amb_hp[0].step(nl);
    const double fr = flt.amb_hp[1].step(nr);
    const double amb_l =
        flt.amb_bp_lo[0].step(fl) * 0.210 + flt.amb_bp_mid[0].step(fl) * 0.135 + flt.amb_bp_hi[0].step(fl) * 0.042;
    const double amb_r =
        flt.amb_bp_lo[1].step(fr) * 0.210 + flt.amb_bp_mid[1].step(fr) * 0.135 + flt.amb_bp_hi[1].step(fr) * 0.042;
    const double road_l = flt.road_bp[0].step(fl) * (0.20 * spd_smooth) + flt.exh_bp[0].step(fl) * (0.14 * spd_smooth);
    const double road_r = flt.road_bp[1].step(fr) * (0.20 * spd_smooth) + flt.exh_bp[1].step(fr) * (0.14 * spd_smooth);

    const double amb_mix = 1.0 - 0.46 * thr_smooth;
    const double mix_l = flt.out_lp[0].step(l + sub_l + road_l + amb_l * amb_mix) * fade_in;
    const double mix_r = flt.out_lp[1].step(r + sub_r + road_r + amb_r * amb_mix) * fade_in;
    wav.samples[i * 2u] = static_cast<float>(std::clamp(mix_l, -0.98, 0.98));
    wav.samples[i * 2u + 1u] = static_cast<float>(std::clamp(mix_r, -0.98, 0.98));
  }

  if (!write_wav_pcm16(wav_path, wav)) {
    if (error) *error = "failed to write mastered FH2 WAV";
    return false;
  }
  return true;
}

}  // namespace shift::games::fh2
