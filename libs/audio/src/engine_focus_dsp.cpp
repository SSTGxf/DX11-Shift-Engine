#include "audio/engine_focus_dsp.h"

#include <algorithm>
#include <cmath>

#include "audio/snapshots.h"

namespace audio {
namespace {
constexpr double kPi = 3.14159265358979323846;
constexpr double kLn2 = 0.69314718055994530942;
constexpr double kInvSqrt2 = 0.70710678118654752440;

double safe_clamp(double v, double lo, double hi, double fallback) {
  if (!std::isfinite(v)) return fallback;
  return std::clamp(v, lo, hi);
}

double shape_band_sample(double x, const TrashBandParams& n, double out_gain) {
  if (n.type == 0) return x;
  const double u = x * n.in * n.drive;
  double shaped = u;
  if (n.type == 1) {
    // Rational soft-clip: slope 1 at 0, peak 1.2071, asymptote +/-1.
    shaped = u * (1.0 + std::fabs(u)) / (1.0 + u * u);
  } else if (n.type == 2) {
    // Parabolic clip: small-signal slope 2x (+6 dB), hard clip +/-1 for |u| >= 1.
    const double a = std::min(std::fabs(u), 1.0);
    const double sgn = u < 0.0 ? -1.0 : (u > 0.0 ? 1.0 : 0.0);
    shaped = sgn * (1.0 - (1.0 - a) * (1.0 - a));
  }
  return out_gain * (n.mix * shaped + (1.0 - n.mix) * x);
}

void set_onepole_pair(double fc, int rate, FocusOnePole& lp, FocusOnePole& hp) {
  const double k = std::tan(kPi * std::min(fc, 0.499 * double(rate)) / double(rate));
  const double a1 = (k - 1.0) / (k + 1.0);
  lp.b0 = lp.b1 = k / (1.0 + k);
  lp.a1 = a1;
  hp.b0 = 1.0 / (1.0 + k);
  hp.b1 = -hp.b0;
  hp.a1 = a1;
}
}  // namespace

void FocusBiquad::set_lowpass(double fc, double q, int rate) {
  const double sr = double(std::max(8000, rate));
  fc = safe_clamp(fc, 20.0, 0.45 * sr, 0.45 * sr);
  q = safe_clamp(q, 0.1, 12.0, 0.707);
  const double w0 = 2.0 * kPi * fc / sr;
  const double cos_w0 = std::cos(w0);
  const double alpha = std::sin(w0) / (2.0 * q);
  const double a0 = 1.0 + alpha;
  if (!(a0 > 1e-9) || !std::isfinite(a0)) {
    set_bypass();
    return;
  }
  tb0 = ((1.0 - cos_w0) * 0.5) / a0;
  tb1 = (1.0 - cos_w0) / a0;
  tb2 = ((1.0 - cos_w0) * 0.5) / a0;
  ta1 = (-2.0 * cos_w0) / a0;
  ta2 = (1.0 - alpha) / a0;
  if (!std::isfinite(tb0) || !std::isfinite(tb1) || !std::isfinite(tb2) || !std::isfinite(ta1) || !std::isfinite(ta2)) {
    set_bypass();
    return;
  }
  enabled = true;
}

void FocusBiquad::set_peq(double fc, double bw_oct, double linear_gain, int rate) {
  const double sr = double(std::max(8000, rate));
  fc = safe_clamp(fc, 20.0, 0.45 * sr, 1000.0);
  bw_oct = safe_clamp(bw_oct, 0.1, 6.0, 1.0);
  linear_gain = safe_clamp(linear_gain, 0.05, 3.0, 1.0);
  if (std::fabs(linear_gain - 1.0) < 1e-4) {
    set_bypass();
    return;
  }
  // FMOD Ex's ParamEQ takes the gain as the RBJ A itself, so the peak is gain^2.
  const double a_val = linear_gain;
  const double w0 = 2.0 * kPi * fc / sr;
  const double sin_w0 = std::sin(w0);
  const double cos_w0 = std::cos(w0);
  const double alpha = sin_w0 > 1e-6 ? sin_w0 * std::sinh((kLn2 * 0.5) * bw_oct * (w0 / sin_w0)) : 1e-6;
  const double a0 = 1.0 + alpha / a_val;
  if (!(a0 > 1e-9) || !std::isfinite(a0)) {
    set_bypass();
    return;
  }
  tb0 = (1.0 + alpha * a_val) / a0;
  tb1 = (-2.0 * cos_w0) / a0;
  tb2 = (1.0 - alpha * a_val) / a0;
  ta1 = (-2.0 * cos_w0) / a0;
  ta2 = (1.0 - alpha / a_val) / a0;
  if (!std::isfinite(tb0) || !std::isfinite(tb1) || !std::isfinite(tb2) || !std::isfinite(ta1) || !std::isfinite(ta2)) {
    set_bypass();
    return;
  }
  enabled = true;
}

void FocusBiquad::set_bypass() {
  enabled = false;
  primed = false;
  b0 = tb0 = 1.0;
  b1 = b2 = a1 = a2 = 0.0;
  tb1 = tb2 = ta1 = ta2 = 0.0;
  z1 = z2 = 0.0;
}

double FocusBiquad::tick(double x, double smooth) {
  if (!std::isfinite(x)) x = 0.0;
  if (!enabled) {
    z1 = 0.0;
    z2 = 0.0;
    primed = false;
    return x;
  }
  if (!primed) {
    b0 = tb0;
    b1 = tb1;
    b2 = tb2;
    a1 = ta1;
    a2 = ta2;
    primed = true;
  } else {
    b0 += (tb0 - b0) * smooth;
    b1 += (tb1 - b1) * smooth;
    b2 += (tb2 - b2) * smooth;
    a1 += (ta1 - a1) * smooth;
    a2 += (ta2 - a2) * smooth;
  }
  const double y = b0 * x + z1;
  z1 = b1 * x - a1 * y + z2;
  z2 = b2 * x - a2 * y;
  if (!std::isfinite(y) || !std::isfinite(z1) || !std::isfinite(z2) || std::fabs(y) > 1e4) {
    z1 = 0.0;
    z2 = 0.0;
    return 0.0;
  }
  if (std::fabs(z1) < 1e-18) z1 = 0.0;
  if (std::fabs(z2) < 1e-18) z2 = 0.0;
  return y;
}

double FocusOnePole::tick(double x) {
  const double y = b0 * x + b1 * x1 - a1 * y1;
  x1 = x;
  y1 = std::isfinite(y) ? y : 0.0;
  if (std::fabs(y1) < 1e-20) y1 = 0.0;
  return y1;
}

void EngineFocusDsp::configure_peq(bool active, double fc, double bw_oct, double linear_gain, int rate) {
  for (size_t c = 0; c < kFocusSurroundChannels; ++c) {
    if (active) {
      focus_peq_[c].set_peq(fc, bw_oct, linear_gain, rate);
    } else {
      focus_peq_[c].set_bypass();
    }
  }
}

void EngineFocusDsp::configure_trash_crossovers(double cutoff1_hz, double cutoff2_hz, int rate) {
  const double nyq = 0.5 * double(rate);
  c1_on_ = cutoff1_hz > 0.0 && cutoff1_hz < nyq;
  c2_on_ = cutoff2_hz > 0.0 && cutoff2_hz < nyq;
  const double f1 = std::max(cutoff1_hz, 1.0);
  const double f2 = std::max(cutoff2_hz, 1.0);
  for (size_t c = 0; c < kFocusSurroundChannels; ++c) {
    set_onepole_pair(f1, rate, lp1_[c], hp1_[c]);
    set_onepole_pair(f2, rate, lp2_[c], hp2_[c]);
  }
}

void EngineFocusDsp::process_chunk(float* ch5_interleaved, int frames, bool run_focus_peq, bool run_trash,
                                   const std::array<TrashBandParams, 3>& bands, double shift_factor, double post_gain,
                                   const EngineCompressorConfig& comp_cfg, double smooth, int rate,
                                   bool fold_51_to_stereo, float* out_stereo) {
  const size_t nch = fold_51_to_stereo ? kFocusSurroundChannels : 2;
  std::array<double, 3> out_gain{1.0, 1.0, 1.0};
  for (size_t b = 0; b < 3; ++b) {
    out_gain[b] = std::pow(10.0, bands[b].out_db * shift_factor / 20.0);
  }
  const bool run_comp = comp_cfg.active;
  const bool comp_inf = std::isinf(comp_cfg.ratio);
  double comp_thresh_lin = 1.0, comp_makeup_lin = 1.0, comp_inv_ratio_m1 = -1.0;
  double comp_att_c = 0.0, comp_rel_c = 0.0;
  if (run_comp) {
    comp_thresh_lin = std::pow(10.0, comp_cfg.threshold_db / 20.0);
    comp_makeup_lin = std::pow(10.0, comp_cfg.makeup_db / 20.0);
    comp_inv_ratio_m1 = comp_inf ? -1.0 : ((1.0 / std::max(1.0, comp_cfg.ratio)) - 1.0);
    comp_att_c = std::exp(-1.0 / (std::max(0.5, comp_cfg.attack_ms) * 0.001 * double(rate)));
    comp_rel_c = std::exp(-1.0 / (std::max(5.0, comp_cfg.release_ms) * 0.001 * double(rate)));
  }

  for (int f = 0; f < frames; ++f) {
    std::array<double, kFocusSurroundChannels> ch{};
    const size_t base = size_t(f) * kFocusSurroundChannels;
    double peak = 0.0;
    for (size_t c = 0; c < nch; ++c) {
      double x = double(ch5_interleaved[base + c]);
      if (run_focus_peq) x = focus_peq_[c].tick(x, smooth);
      if (run_trash) {
        const double lo = c1_on_ ? lp1_[c].tick(x) : 0.0;
        const double lp2 = c2_on_ ? lp2_[c].tick(x) : x;
        const double mid = c1_on_ ? hp1_[c].tick(lp2) : lp2;
        const double hi = c2_on_ ? hp2_[c].tick(x) : 0.0;
        x = (c1_on_ ? shape_band_sample(lo, bands[0], out_gain[0]) : 0.0) +
            shape_band_sample(mid, bands[1], out_gain[1]) +
            (c2_on_ ? shape_band_sample(hi, bands[2], out_gain[2]) : 0.0);
      }
      x *= post_gain;
      ch[c] = x;
      peak = std::max(peak, std::fabs(x));
    }
    if (run_comp) {
      const double c_env = peak > comp_env_ ? comp_att_c : comp_rel_c;
      comp_env_ = c_env * comp_env_ + (1.0 - c_env) * peak;
      if (!std::isfinite(comp_env_) || comp_env_ < 1e-18) comp_env_ = 0.0;
      double g = 1.0;
      if (comp_env_ > comp_thresh_lin && comp_thresh_lin > 1e-9) {
        g = comp_inf ? (comp_thresh_lin / comp_env_) : std::pow(comp_env_ / comp_thresh_lin, comp_inv_ratio_m1);
      }
      comp_gain_ = g;
      const double total_g = g * comp_makeup_lin;
      for (size_t c = 0; c < nch; ++c) ch[c] *= total_g;
    }
    // BS.775 stereo fold after nonlinear DSP: L = FL + 0.707*C + 0.707*RL, R = FR + 0.707*C + 0.707*RR.
    const double out_l = fold_51_to_stereo ? (ch[0] + kInvSqrt2 * ch[2] + kInvSqrt2 * ch[3]) : ch[0];
    const double out_r = fold_51_to_stereo ? (ch[1] + kInvSqrt2 * ch[2] + kInvSqrt2 * ch[4]) : ch[1];
    if (std::isfinite(out_l)) out_stereo[2 * f] += float(out_l);
    if (std::isfinite(out_r)) out_stereo[2 * f + 1] += float(out_r);
  }
}

void EngineFocusDsp::smooth_inputs(double now_s, bool muted, double& rpm, double& throttle, double& pos_torque,
                                   double& neg_torque) {
  (void)rpm;
  const double dt = now_s - sm_last_time_s_;
  if (!sm_primed_ || muted || !(dt > 1e-5) || dt > 0.25) {
    sm_primed_ = !muted;
    sm_last_time_s_ = now_s;
    sm_thr1_ = sm_thr2_ = throttle;
    sm_pos1_ = sm_pos2_ = pos_torque;
    sm_neg1_ = sm_neg2_ = neg_torque;
    return;
  }
  sm_last_time_s_ = now_s;
  // Asymmetric two-stage causal smoother modeling retail ~30 Hz audio-thread
  // polling + FMOD Ex multi-block ramps: crisp attack on throttle-on/rev-limit
  // recovery, smooth release on fuel cuts so brief rev-limiter bounces match
  // retail ~3 dB ripple depth instead of sagging -3 dB overall.
  const auto step2 = [dt](double target, double& s1, double& s2, double tau_up, double tau_dn) {
    const double a1 = 1.0 - std::exp(-dt / (target > s1 ? tau_up : tau_dn));
    s1 += (target - s1) * a1;
    const double a2 = 1.0 - std::exp(-dt / (s1 > s2 ? tau_up : tau_dn));
    s2 += (s1 - s2) * a2;
    return s2;
  };
  throttle = step2(throttle, sm_thr1_, sm_thr2_, 0.008, 0.012);
  pos_torque = step2(pos_torque, sm_pos1_, sm_pos2_, 0.008, 0.012);
  neg_torque = step2(neg_torque, sm_neg1_, sm_neg2_, 0.010, 0.014);
}

void reconcile_shift_fuel_cut(double& throttle, double& pos_torque, double& neg_torque, bool shifting,
                              float applied_throttle) {
  if (!shifting) return;
  const double app = std::isfinite(applied_throttle) ? std::clamp(double(applied_throttle), 0.0, 1.0) : 0.0;
  const double cap_thr = app * 0.75;
  if (throttle > cap_thr + 1e-4 && app < 0.85) {
    throttle = cap_thr;
    pos_torque = std::min(pos_torque, app);
    if (app < 0.10 && std::fabs(neg_torque) < 0.25) neg_torque = 0.45 * (1.0 - app * 10.0);
  }
}

void MasterRmsStage::stabilize_stereo_downmix(float* stereo, int frames) {
  if (!stereo || frames <= 0) return;
  const double sr = double(std::max(8000, rate_));
  constexpr int kSub = 64;
  for (int off = 0; off < frames; off += kSub) {
    const int n = std::min(kSub, frames - off);
    double sum_sq = 0.0;
    for (int i = 0; i < n; ++i) {
      const double l = double(stereo[2 * (off + i)]);
      const double r = double(stereo[2 * (off + i) + 1]);
      sum_sq += l * l + r * r;
    }
    const double rms = std::sqrt(sum_sq / (2.0 * double(n)) + 1e-12);
    const double dt = double(n) / sr;
    double g_tgt = 1.0;
    if (!beat_.primed && rms > 1e-4) {
      beat_.env_fast = beat_.env_slow = rms;
      beat_.primed = true;
    } else if (beat_.primed) {
      const double af = 1.0 - std::exp(-dt / 0.003);
      const double as = 1.0 - std::exp(-dt / (rms > beat_.env_slow ? 0.032 : 0.052));
      beat_.env_fast += (rms - beat_.env_fast) * af;
      beat_.env_slow += (rms - beat_.env_slow) * as;
      if (beat_.env_fast > 1e-4) {
        g_tgt = std::clamp(std::pow(beat_.env_slow / beat_.env_fast, 0.90), 0.65, 1.45);
      }
    }
    const double ag = 1.0 - std::exp(-dt / 0.003);
    const double prev_g = beat_.gain;
    if (target_gain_ > 0.99f) {
      const double est_rms = beat_.env_fast * g_tgt;
      constexpr double kStereoPeakKnee = 0.120;
      if (est_rms > kStereoPeakKnee) g_tgt *= (kStereoPeakKnee + (est_rms - kStereoPeakKnee) * 0.45) / est_rms;
    }
    beat_.gain += (g_tgt - beat_.gain) * ag;
    const double g_step = (beat_.gain - prev_g) / double(n);
    for (int i = 0; i < n; ++i) {
      const float g = float(prev_g + g_step * double(i + 1));
      float& l = stereo[2 * (off + i)];
      float& r = stereo[2 * (off + i) + 1];
      l = std::clamp(l * g, -1.0f, 1.0f);
      r = std::clamp(r * g, -1.0f, 1.0f);
      peak_ = std::max(peak_, std::max(std::fabs(l), std::fabs(r)));
    }
  }
}

}  // namespace audio
