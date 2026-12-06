// True 5.1 non-LFE Focus DSP chain (FocusPEQ -> 3-band TrashDSP -> peak
// safety Compressor -> BS.775 stereo fold) and shift fuel-cut reconciliation.
// Spec: SPEC-ENGINE-SOUND "Harmonic and engine-tuning DSP stages", "Mix basics".
#pragma once

#include <array>
#include <cmath>
#include <cstddef>

#include "audio/engine_sound.h"

namespace audio {

// Number of non-LFE surround channels in the FMOD Ex 5.1 mix (FL, FR, C, RL, RR).
inline constexpr size_t kFocusSurroundChannels = 5;

struct FocusBiquad {
  bool enabled = false;
  bool primed = false;
  double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0;
  double tb0 = 1.0, tb1 = 0.0, tb2 = 0.0, ta1 = 0.0, ta2 = 0.0;
  double z1 = 0.0, z2 = 0.0;

  void set_lowpass(double fc, double q, int rate);
  void set_peq(double fc, double bw_oct, double linear_gain, int rate);
  void set_bypass();
  double tick(double x, double smooth);
};

struct FocusOnePole {
  double b0 = 1.0, b1 = 0.0, a1 = 0.0, x1 = 0.0, y1 = 0.0;
  double tick(double x);
};

struct TrashBandParams {
  int type = 0;
  double in = 1.0;
  double drive = 1.0;
  double mix = 0.0;
  double out_db = 0.0;
};

class EngineFocusDsp {
 public:
  void configure_peq(bool active, double fc, double bw_oct, double linear_gain, int rate);
  void configure_trash_crossovers(double cutoff1_hz, double cutoff2_hz, int rate);

  void process_chunk(float* ch5_interleaved, int frames, bool run_focus_peq, bool run_trash,
                     const std::array<TrashBandParams, 3>& bands, double shift_factor, double post_gain,
                     const EngineCompressorConfig& comp_cfg, double smooth, int rate, bool fold_51_to_stereo,
                     float* out_stereo);

  double compressor_gain() const { return comp_gain_; }
  bool c1_on() const { return c1_on_; }
  bool c2_on() const { return c2_on_; }

  // 2-stage causal parameter smoother modeling retail ~30 Hz CAudioEngine::Update
  // + FMOD Ex multi-block DSP parameter ramps (primed on first update or reset).
  void smooth_inputs(double now_s, bool muted, double& rpm, double& throttle, double& pos_torque, double& neg_torque);

 private:
  std::array<FocusBiquad, kFocusSurroundChannels> focus_peq_{};
  std::array<FocusOnePole, kFocusSurroundChannels> lp1_{};
  std::array<FocusOnePole, kFocusSurroundChannels> hp1_{};
  std::array<FocusOnePole, kFocusSurroundChannels> lp2_{};
  std::array<FocusOnePole, kFocusSurroundChannels> hp2_{};
  bool c1_on_ = true;
  bool c2_on_ = true;
  double comp_env_ = 0.0;
  double comp_gain_ = 1.0;
  bool sm_primed_ = false;
  double sm_last_time_s_ = 0.0;
  double sm_rpm1_ = 0.0, sm_rpm2_ = 0.0;
  double sm_thr1_ = 0.0, sm_thr2_ = 0.0;
  double sm_pos1_ = 0.0, sm_pos2_ = 0.0;
  double sm_neg1_ = 0.0, sm_neg2_ = 0.0;
};

// Reconciles shift fuel-cut engine throttle (SPEC-ENGINE-SOUND): during an
// active shift whose applied engine throttle has cut to ~0, audio throttle
// follows 0.75 * engine_throttle (~0) instead of 0.75 * driver pedal.
void reconcile_shift_fuel_cut(double& throttle, double& pos_torque, double& neg_torque, bool shifting,
                              float applied_throttle);

}  // namespace audio
