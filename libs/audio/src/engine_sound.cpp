#include "audio/engine_sound.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <limits>

namespace audio {

double DrivetrainSpring::step(const DrivetrainSpringConfig& cfg, double dt, double torque_delta, double clutch,
                              double flywheel_rpm, bool is_remote) {
  const double c = std::isfinite(clutch) ? std::clamp(clutch, 0.0, 1.0) : 0.0;
  if (!cfg.enabled || c >= cfg.clutch_engage_point) {
    reset();
    return 0.0;
  }
  const double u = std::isfinite(torque_delta) ? std::clamp(torque_delta, -30.0, 30.0) : 0.0;
  const double clamped_dt = std::isfinite(dt) ? std::clamp(dt, 0.0, 0.025) : 0.0;
  if (clamped_dt <= 0.0) return last_osc_rpm;

  constexpr double kTwoPi = 6.28318530717958647692;
  const double m1 = std::max(1e-4, cfg.mass1);
  const double m2 = std::max(1e-4, cfg.mass2);
  const double w1 = std::max(kTwoPi * cfg.spring_f1, 0.0);
  const double w2 = std::max(kTwoPi * cfg.spring_f2, 0.0);
  const double k1 = (w1 * w1) / m1;
  const double k2 = (w2 * w2) / m2;
  const double c1 = (2.0 / m1) * std::sqrt(k1 * m1) * std::max(cfg.damper_r1, 0.0);
  const double c2 = (2.0 / m2) * std::sqrt(k2 * m2) * std::max(cfg.damper_r2, 0.0);

  // Two half-steps of h = min(dt, 0.025) * 0.5 using unconditionally stable
  // backward Euler on each cascaded 1-DOF mass-spring-damper stage.
  const double h = clamped_dt * 0.5;
  const double denom1 = 1.0 + h * c1 + h * h * k1;
  const double denom2 = 1.0 + h * c2 + h * h * k2;
  for (int sub = 0; sub < 2; ++sub) {
    v1 = (v1 + h * (u - k1 * x1)) / denom1;
    x1 += h * v1;
    v2 = (v2 + h * (k2 * (x1 - x2))) / denom2;
    x2 += h * v2;
    if (!std::isfinite(x1) || !std::isfinite(v1) || !std::isfinite(x2) || !std::isfinite(v2)) {
      reset();
      return 0.0;
    }
  }
  const double osc_raw = v2 * cfg.scalar * (1.0 - c) * (is_remote ? cfg.remote_scalar : 1.0);
  const double fw = std::isfinite(flywheel_rpm) ? std::fabs(flywheel_rpm) : 0.0;
  const double lim = std::fabs(cfg.clamp * fw);
  last_osc_rpm = std::clamp(osc_raw, -lim, lim);
  return last_osc_rpm;
}

double Param::eval(const SoundInputs& in, bool neg_raises) const {
  if (!present) return 1;
  // Confirmed SPEC-ENGINE-SOUND: braking raises x whether neg_torque is signed [-1, 0] or magnitude [0, 1].
  const double mag = in.neg_torque < 0 ? -in.neg_torque : in.neg_torque;
  const double neg = neg_raises ? mag : -mag;
  const double v = rpm * in.n + throttle * in.throttle + pos_torque * in.pos_torque + neg_torque * neg;
  if (v <= x[0]) return y[0];
  if (v >= x[2]) return y[2];
  const int k = v <= x[1] ? 0 : 1;
  const double span = x[k + 1] - x[k];
  if (span <= 0) return y[k + 1];
  return y[k] + (y[k + 1] - y[k]) * (v - x[k]) / span;
}

double audio_rpm(double rpm, double idle, double redline, double audio_idle, double audio_redline, double* n) {
  const double span = redline - idle;
  const double nn = span != 0 ? (rpm - idle) / span : 0;
  if (n) *n = nn;
  return audio_idle + (audio_redline - audio_idle) * nn;
}

size_t crossfade(const std::vector<Loop>& loops, double r, double* out_gains, size_t out_cap) {
  const size_t n = std::min(loops.size(), out_cap);
  if (!out_gains || n == 0) return 0;
  for (size_t i = 0; i < n; ++i) {
    out_gains[i] = 0.0;
    const Loop& l = loops[i];
    if (r < l.rpm_min || r > l.rpm_max) continue;
    // The missing neighbour's edges are 0 and 32,000 (spec).
    const double prev_max = i > 0 ? loops[i - 1].rpm_max : 0.0;
    const double next_min = i + 1 < loops.size() ? loops[i + 1].rpm_min : 32000.0;
    double t = 1;
    if (i > 0 && r < prev_max) {
      const double span = prev_max - l.rpm_min;
      t = span > 0 ? (r - l.rpm_min) / span : 1;
    } else if (i + 1 < loops.size() && r > next_min) {
      const double span = l.rpm_max - next_min;
      t = span > 0 ? (l.rpm_max - r) / span : 1;
    }
    t = std::clamp(t, 0.0, 1.0);
    out_gains[i] = t >= 1 ? 1.0 : std::log2(1 + t);
  }
  return n;
}

std::vector<double> crossfade(const std::vector<Loop>& loops, double r) {
  std::vector<double> gains(loops.size(), 0.0);
  crossfade(loops, r, gains.data(), gains.size());
  return gains;
}

double pitch_ratio(const Loop& l, double r) {
  const double s = std::max(1, l.rpm_sample);
  const double slope = r <= s ? l.pitch_min : l.pitch_max;
  return l.pitch + slope * (r - s) / s;
}

void resolve_loop_indices(std::vector<Loop>& loops, int n, const std::vector<int>& channels) {
  for (Loop& l : loops) {
    const int i = std::max(0, l.bank_index);
    if (n <= 0) {
      l.sample = 0, l.channel = 0;
      continue;
    }
    l.sample = i % n;
    const int ch = i / n;
    // Past a mono bank: the same mono sample (spec, 65 ExhaustR records).
    const int available = size_t(l.sample) < channels.size() ? channels[size_t(l.sample)] : 1;
    l.channel = ch < available ? ch : 0;
  }
}

bool silent_name(const std::string& name) {
  std::string s;
  for (char c : name) s += char(std::tolower(static_cast<unsigned char>(c)));
  const size_t slash = s.find_last_of("/\\");
  if (slash != std::string::npos) s = s.substr(slash + 1);
  return s.empty() || s == "na.xml" || s == "na.fsb" || (s.rfind("na_", 0) == 0 && s.size() > 7 &&
                                                         s.compare(s.size() - 7, 7, "_ht.xml") == 0);
}

namespace {

Param read_param(const XmlNode* node) {
  Param p;
  if (!node) return p;
  const XmlNode* coeff = node->child("PhysicsCoeff");
  const XmlNode* curve = node->child("ThreePointCurve");
  if (!coeff || !curve) return p;
  p.present = true;
  auto c01 = [](double v) { return std::clamp(v, 0.0, 1.0); };
  p.rpm = c01(coeff->number("RPM"));
  p.throttle = c01(coeff->number("Throttle"));
  p.pos_torque = c01(coeff->number("PosTorque"));
  p.neg_torque = c01(coeff->number("NegTorque"));
  for (int k = 0; k < 3; ++k) {
    const std::string i = std::to_string(k);
    p.x[size_t(k)] = c01(curve->number("x" + i, 0.5 * k));
    p.y[size_t(k)] = curve->number("y" + i, 1);
  }
  return p;
}

int group_number(const std::string& name) {
  if (iequals(name, "EngineIntake")) return 0;
  if (iequals(name, "EngineAmbient")) return 1;
  return 2;  // ExhaustL and ExhaustR share the exhaust's settings
}

Param constant_param(double val) {
  Param p;
  p.present = true;
  p.y = {val, val, val};
  return p;
}

double first_attr_number(const XmlNode& node, std::initializer_list<const char*> names, double fallback) {
  for (const char* nm : names) {
    if (node.has(nm)) return node.number(nm, fallback);
  }
  return fallback;
}

PeqConfig read_focus_peq(const XmlNode* node) {
  PeqConfig p;
  if (!node) return p;
  if (node->has("Active") && node->number("Active", 0) < 1) return p;
  p.gain = read_param(node->child("Gain"));
  p.center_freq = read_param(node->child("CenterFrequency"));
  p.bandwidth = read_param(node->child("Bandwidth"));
  if (!p.gain.present && node->has("Gain")) p.gain = constant_param(node->number("Gain", 1.0));
  if (!p.center_freq.present && (node->has("CenterFrequency") || node->has("Center"))) {
    p.center_freq = constant_param(first_attr_number(*node, {"CenterFrequency", "Center"}, 1000.0));
  }
  if (!p.bandwidth.present && node->has("Bandwidth")) p.bandwidth = constant_param(node->number("Bandwidth", 1.0));
  p.active = p.gain.present && p.center_freq.present && p.bandwidth.present;
  return p;
}

}  // namespace

bool read_engine_tuning(const XmlNode& engine, EngineSound& out, std::vector<HarmonicRef>& harmonics,
                        std::string* error, UpgradeLevels levels) {
  if (!iequals(engine.name, "Engine")) {
    if (error) *error = "not an engine tuning (root " + engine.name + ")";
    return false;
  }
  if (const XmlNode* s = engine.child("EngineSettings")) {
    out.audio_rpm_idle = std::min(32000.0, s->number("audio_rpm_idle", out.audio_rpm_idle));
    out.audio_rpm_redline = std::min(32000.0, s->number("audio_rpm_redline", out.audio_rpm_redline));
    out.num_cylinders = int(s->number("num_cylinders", 0));
    for (int k = 0; k < 3; ++k) {
      const std::string pfx = "blowoffL" + std::to_string(k + 1);
      out.blowoff_level[size_t(k)] = std::clamp(int(s->number(pfx + "Level", k + 1)), 1, 3);
      out.blowoff_choice[size_t(k)] = std::clamp(int(s->number(pfx + "Choice", 1)), 1, 5);
    }
    out.drivetrain_spring.enabled = s->number("drivetrain_spring_enabled", 0) >= 1.0;
    out.drivetrain_spring.spring_f1 = std::clamp(s->number("drivetrain_springF1", 8.0), 0.5, 120.0);
    out.drivetrain_spring.damper_r1 = std::clamp(s->number("drivetrain_damperR1", 0.5), 0.0, 50.0);
    out.drivetrain_spring.mass1 = std::clamp(s->number("drivetrain_mass1", 1.0), 1e-4, 1000.0);
    out.drivetrain_spring.spring_f2 = std::clamp(s->number("drivetrain_springF2", 16.0), 0.5, 120.0);
    out.drivetrain_spring.damper_r2 = std::clamp(s->number("drivetrain_damperR2", 0.5), 0.0, 50.0);
    out.drivetrain_spring.mass2 = std::clamp(s->number("drivetrain_mass2", 1.0), 1e-4, 1000.0);
    out.drivetrain_spring.scalar = std::clamp(s->number("drivetrain_scalar", 1.0), 0.0, 10000.0);
    out.drivetrain_spring.remote_scalar = std::clamp(s->number("drivetrain_remote_scalar", 1.0), 0.0, 10000.0);
    out.drivetrain_spring.clamp = std::clamp(s->number("drivetrain_clamp", 400.0), 0.0, 2500.0);
    out.drivetrain_spring.clutch_engage_point =
        std::clamp(s->number("drivetrain_clutch_engage_point", 0.95), 0.0, 1.0);
    out.open_cockpit = s->number("opencockpit", 0.0) >= 1.0 || iequals(s->attr("opencockpit"), "true");
  }
  if (const XmlNode* v = engine.child("VolumeAdjustments")) {
    out.engine_volume = v->number("EngineVolume", 1);
    out.transmission_volume = v->number("TransmissionVolume", 1);
    out.shift_volume = v->number("ShiftVolume", 1);
    out.supercharger_volume = v->number("SuperChargerVolume", 1);
    out.electric_motor_volume = v->number("ElectricMotorVolume", 1);
    out.turbo_volume = v->number("TurboVolume", 1);
    out.suspension_volume = v->number("SuspensionVolume", 1);
    out.backfire_volume = v->number("BackfireVolume", 1);
    out.burble_volume = v->number("BurbleVolume", 0);
  }
  // Per-car ShiftVolumeScalar (ShiftVolBoostUpPct/Time, ShiftVolBoostDownPct/Time).
  {
    const XmlNode* svs = engine.child("ShiftVolumeScalar");
    if (!svs) {
      if (const XmlNode* s = engine.child("EngineSettings")) svs = s->child("ShiftVolumeScalar");
    }
    if (!svs) {
      if (const XmlNode* v = engine.child("VolumeAdjustments")) svs = v->child("ShiftVolumeScalar");
    }
    const XmlNode* src = svs;
    if (!src) {
      if (const XmlNode* s = engine.child("EngineSettings");
          s && (s->has("ShiftVolBoostUpPct") || s->has("ShiftVolBoostDownPct"))) {
        src = s;
      } else if (const XmlNode* v = engine.child("VolumeAdjustments");
                 v && (v->has("ShiftVolBoostUpPct") || v->has("ShiftVolBoostDownPct"))) {
        src = v;
      }
    }
    if (src) {
      // A factor (1 = no change) on the Trash bands' output gain in dB (Q322).
      auto norm_pct = [](double raw) {
        if (!std::isfinite(raw)) return 1.0;
        return std::clamp(raw, 0.0, 10.0);
      };
      auto norm_time_s = [](double raw) {
        if (!std::isfinite(raw) || raw <= 0.0) return 0.0;
        const double sec = raw > 5.0 ? (raw * 0.001) : raw;
        return std::clamp(sec, 0.0, 3.0);
      };
      out.shift_volume_scalar.boost_up_pct =
          norm_pct(first_attr_number(*src, {"ShiftVolBoostUpPct", "BoostUpPct", "UpPct"}, 1.0));
      out.shift_volume_scalar.boost_up_time_s =
          norm_time_s(first_attr_number(*src, {"ShiftVolBoostUpTime", "BoostUpTime", "UpTime"}, 0.0));
      out.shift_volume_scalar.boost_down_pct =
          norm_pct(first_attr_number(*src, {"ShiftVolBoostDownPct", "BoostDownPct", "DownPct"}, 1.0));
      out.shift_volume_scalar.boost_down_time_s =
          norm_time_s(first_attr_number(*src, {"ShiftVolBoostDownTime", "BoostDownTime", "DownTime"}, 0.0));
      out.shift_volume_scalar.present =
          std::fabs(out.shift_volume_scalar.boost_up_pct) > 1e-4 ||
          std::fabs(out.shift_volume_scalar.boost_down_pct) > 1e-4 ||
          out.shift_volume_scalar.boost_up_time_s > 1e-4 ||
          out.shift_volume_scalar.boost_down_time_s > 1e-4;
    }
  }
  out.global_volume = read_param(engine.child("GlobalCarVolume"));
  const XmlNode* ht_root = engine.child("HarmonicTunings");
  auto find_focus_dsp = [&](std::string_view tag, int& out_group) -> const XmlNode* {
    // Scope FocusPEQ / Distortion / TrashDSP primarily to EmissionGroup2 (Exhaust).
    out_group = 2;
    if (ht_root) {
      static constexpr std::pair<const char*, int> kEgOrder[3] = {
          {"EmissionGroup2", 2},
          {"EmissionGroup1", 1},
          {"EmissionGroup0", 0},
      };
      for (const auto& [eg, gidx] : kEgOrder) {
        if (const XmlNode* g = ht_root->child(eg)) {
          if (const XmlNode* n = g->child(tag)) {
            out_group = gidx;
            return n;
          }
        }
      }
      if (const XmlNode* n = ht_root->child(tag)) {
        out_group = 2;
        return n;
      }
    }
    return engine.child(tag);
  };
  out.focus_peq = read_focus_peq(find_focus_dsp("FocusPEQ", out.focus_peq_group));
  if (const XmlNode* dist = find_focus_dsp("Distortion", out.distortion_group)) {
    const bool active = !dist->has("Active") || dist->number("Active", 0) >= 1.0;
    if (active) {
      out.distortion.level = read_param(dist->child("DistortionLevel"));
      if (!out.distortion.level.present) out.distortion.level = read_param(dist->child("Level"));
      out.distortion.level_scalar =
          std::clamp(first_attr_number(*dist, {"DistortionLevel", "Level", "Drive"}, 0.0), 0.0, 1.0);
      out.distortion.volume_compensate =
          std::clamp(first_attr_number(*dist, {"VolumeCompensate", "GainCompensate"}, 1.0), 0.1, 3.0);
      out.distortion.active = out.distortion.level.present || out.distortion.level_scalar > 1e-4;
    }
  }
  if (const XmlNode* trash = find_focus_dsp("TrashDSP", out.trash_dsp_group)) {
    const bool active = !trash->has("Active") || trash->number("Active", 0) >= 1.0;
    if (active) {
      // Confirmed TrashDSP defaults & ranges: Cutoff1 941 Hz, Cutoff2 4520 Hz
      // enforced >= Cutoff1 + 10 Hz; VolumeCompensate unclamped >= 0 (DSPScalar
      // offsets clamp it to [0, 1]).
      out.trash_dsp.use_curves = trash->number("UseCurves", 0) >= 1.0;
      out.trash_dsp.cutoff1_hz = std::clamp(trash->number("Cutoff1", 941.0), 0.0, 19000.0);
      out.trash_dsp.cutoff2_hz =
          std::clamp(trash->number("Cutoff2", 4520.0), std::min(out.trash_dsp.cutoff1_hz + 10.0, 19000.0), 19000.0);
      out.trash_dsp.volume_compensate = std::max(0.0, trash->number("VolumeCompensate", 1.0));
      // The disc names the bands Band1, Band2 and Band3 (685 tunings each).
      static constexpr const char* kBandNames[3][2] = {
          {"Band1", "Low"},
          {"Band2", "Mid"},
          {"Band3", "High"},
      };
      for (int bi = 0; bi < 3; ++bi) {
        const XmlNode* bn = nullptr;
        for (const char* nm : kBandNames[bi]) {
          bn = trash->child(nm);
          if (bn) break;
        }
        if (!bn && size_t(bi) < trash->children.size()) bn = &trash->children[size_t(bi)];
        if (!bn) continue;
        TrashBandConfig& tb = out.trash_dsp.bands[size_t(bi)];
        // On the disc the band gains are decibels (0 = unity; 810 of the
        // bands' outputgain values are 0, others run -3..+3) and mix is a
        // percentage (80 on 1,739 bands). Read as linear factors, a 0 dB
        // band multiplies by zero and silences the focus car's exhaust.
        // Ranges: inputgain -30..20 dB, overdrive 0..10, mix 0..100 %,
        // outputgain -40..10 dB, effecttype 0..2.
        tb.effect_type = std::clamp(int(std::lround(first_attr_number(*bn, {"effecttype", "EffectType"}, 0.0))), 0, 2);
        tb.input_gain_db = std::clamp(first_attr_number(*bn, {"inputgain", "InputGain"}, 0.0), -30.0, 20.0);
        tb.output_gain_db = std::clamp(first_attr_number(*bn, {"outputgain", "OutputGain"}, 0.0), -40.0, 10.0);
        tb.input_gain = std::pow(10.0, tb.input_gain_db / 20.0);
        tb.output_gain = std::pow(10.0, tb.output_gain_db / 20.0);
        tb.overdrive = std::clamp(first_attr_number(*bn, {"overdrive", "Overdrive"}, 0.0), 0.0, 10.0);
        tb.mix = std::clamp(first_attr_number(*bn, {"mix", "Mix"}, 0.0) / 100.0, 0.0, 1.0);
        tb.input_gain_curve = read_param(bn->child("inputgain"));
        tb.overdrive_curve = read_param(bn->child("overdrive"));
        tb.mix_curve = read_param(bn->child("mix"));
        tb.output_gain_curve = read_param(bn->child("outputgain"));
      }
      // The game runs Trash whenever it is Active, whatever the bands hold: it
      // also sets the focus engine's group volume (VolumeCompensate).
      out.trash_dsp.active = true;
    }
  }
  if (const XmlNode* comp = find_focus_dsp("Compressor", out.compressor_group)) {
    const bool bypassed = comp->has("Bypass") && (comp->number("Bypass", 0.0) >= 1.0 || iequals(comp->attr("Bypass"), "true"));
    const bool active = !bypassed && (!comp->has("Active") || comp->number("Active", 0.0) >= 1.0 || iequals(comp->attr("Active"), "true"));
    if (active) {
      double thresh = first_attr_number(*comp, {"Threshold", "ThresholdDb", "ThresholdDB"}, 0.0);
      if (thresh > 0.0 && thresh < 1.0) thresh = 20.0 * std::log10(thresh);
      out.compressor.threshold_db = std::clamp(thresh, -60.0, 0.0);

      // Per-car <Compressor> acts as an infinite-ratio 0 dBFS peak safety limiter
      // (all disc _ET.xml files use Threshold=0 dB, Attack=50 ms, Release=50 ms,
      // GainMakeup=0 dB); honor explicit Ratio when authored.
      if (comp->has("Ratio") || comp->has("CompressionRatio")) {
        double ratio = first_attr_number(*comp, {"Ratio", "CompressionRatio"}, 0.0);
        if (ratio <= 0.0 || ratio >= 100.0) {
          out.compressor.ratio = std::numeric_limits<double>::infinity();
        } else {
          if (ratio < 1.0) ratio = 1.0 / ratio;
          out.compressor.ratio = std::clamp(ratio, 1.0, 100.0);
        }
      } else {
        out.compressor.ratio = std::numeric_limits<double>::infinity();
      }

      double att = first_attr_number(*comp, {"Attack", "AttackMs", "AttackTime"}, 50.0);
      if (att > 0.0 && att < 0.5) att *= 1000.0;  // accept seconds or ms
      out.compressor.attack_ms = std::clamp(att, 0.5, 500.0);

      double rel = first_attr_number(*comp, {"Release", "ReleaseMs", "ReleaseTime"}, 50.0);
      if (rel > 0.0 && rel < 2.0) rel *= 1000.0;  // accept seconds or ms
      out.compressor.release_ms = std::clamp(rel, 5.0, 2000.0);

      out.compressor.makeup_db =
          std::clamp(first_attr_number(*comp, {"GainMakeup", "MakeupGain", "MakeupDb", "Makeup"}, 0.0), -12.0, 30.0);
      out.compressor.active = true;
    }
  }
  if (const XmlNode* ds = engine.child("DSPScalar")) {
    auto& d = out.dsp_scalar;
    d.present = true;
    d.peq_gain_max = ds->number("PEQGainMax", 0);
    d.peq_freq_max = ds->number("PEQFreqMax", 0);
    d.peq_bandwidth_max = ds->number("PEQBandwidthMax", 0);
    d.trash_od_max = {ds->number("TrashBand1ODMax", 0), ds->number("TrashBand2ODMax", 0),
                      ds->number("TrashBand3ODMax", 0)};
    d.trash_volcomp_min = ds->number("TrashVolCompMin", 0);
    d.dsp_max_scalar = ds->number("DSPMaxScalar", 0);
  }
  const int in_lv = std::clamp(levels.intake, 0, 3);
  const int ex_lv = std::clamp(levels.exhaust, 0, 3);
  if (const XmlNode* chuff = engine.child("IntakeChuffVolume")) {
    for (int k = in_lv; k >= 0; --k) {
      if (const XmlNode* lv_node = chuff->child("L" + std::to_string(k))) {
        out.intake_chuff_volume = read_param(lv_node);
        break;
      }
    }
  }
  harmonics.clear();
  auto pick_upgrade = [](const XmlNode* up, int lv) -> std::string {
    if (!up) return {};
    for (int k = lv; k >= 0; --k) {
      const std::string f = up->attr("L" + std::to_string(k));
      if (!f.empty()) return f;
    }
    return {};
  };
  const std::pair<const char*, int> groups[3] = {
      {"EngineIntake", in_lv}, {"EngineAmbient", 0}, {"Exhaust", ex_lv}};
  for (const auto& [element, lv] : groups) {
    const XmlNode* g = engine.child(element);
    const std::string file = pick_upgrade(g ? g->child("Upgrade") : nullptr, lv);
    if (file.empty() || silent_name(file)) continue;
    harmonics.push_back({element, file});
  }
  return true;
}

bool read_harmonic(const XmlNode& engine, const XmlNode& harmonic, const std::string& element, EngineSound& out,
                   std::string* error) {
  if (!iequals(harmonic.name, "Soundbank")) {
    if (error) *error = "not a harmonic tuning (root " + harmonic.name + ")";
    return false;
  }
  const std::string bank = harmonic.attr("name");
  if (bank.empty() || silent_name(bank)) return true;
  double ht_idle_gain_reset = 0;
  if (const XmlNode* es = harmonic.child("EngineSettings"))
    ht_idle_gain_reset = es->number("audio_rpm_idle_gain_reset", 0);
  if (iequals(element, "Exhaust")) {
    if (const XmlNode* en = harmonic.child("ExhaustNoise"))
      out.exhaust_noise_volume = en->number("Volume", out.exhaust_noise_volume);
    if (const XmlNode* b = harmonic.child("Burble")) {
      if (const XmlNode* wb = b->child("Wavebank")) {
        out.burble.wavebank = wb->attr("name");
        out.burble.burbles = int(wb->number("burbles", 0));
        out.burble.backfires = int(wb->number("backfires", 0));
      }
      out.burble.volume = read_param(b->child("Volume"));
      if (const XmlNode* tm = b->child("Timer")) {
        out.burble.min_time_ms = tm->number("MinTime", 0);
        out.burble.max_time_ms = tm->number("MaxTime", 0);
        out.burble.min_rpm = tm->number("MinRPM", 0);
        out.burble.max_rpm = tm->number("MaxRPM", 0);
        out.burble.silence_weighting = tm->number("SilenceWeighting", 100);
      }
    }
  }
  auto read_peq = [](const XmlNode* node, bool check_active = true) -> PeqConfig {
    PeqConfig p;
    if (!node) return p;
    if (check_active) {
      if (node->number("Active", 0) < 1) return p;
    } else if (node->has("Active") && node->number("Active", 1) < 1) {
      return p;
    }
    p.gain = read_param(node->child("Gain"));
    p.center_freq = read_param(node->child("CenterFrequency"));
    p.bandwidth = read_param(node->child("Bandwidth"));
    p.active = p.gain.present && p.center_freq.present && p.bandwidth.present;
    return p;
  };
  std::vector<std::string> names;
  if (iequals(element, "Exhaust")) names = {"ExhaustL", "ExhaustR"};
  else names = {element};
  for (const auto& name : names) {
    const XmlNode* set = harmonic.child(name);
    if (!set) continue;
    Group g;
    g.name = name;
    g.bank = bank;
    g.idle_gain_reset = ht_idle_gain_reset;
    for (const auto& l : set->children) {
      if (!iequals(l.name, "Loop") || g.loops.size() >= 16) continue;
      Loop loop;
      loop.bank_index = int(l.number("wavebankindex"));
      loop.rpm_min = int(std::clamp(l.number("rpm_min"), 0.0, 32000.0));
      loop.rpm_max = int(std::clamp(l.number("rpm_max"), 0.0, 32000.0));
      loop.rpm_sample = int(std::clamp(l.number("rpm_sample", 1), 1.0, 32000.0));
      loop.volume = l.number("volume", 1);
      loop.pitch = l.number("pitch", 1);
      loop.pitch_min = l.number("pitchMin", 1);
      loop.pitch_max = l.number("pitchMax", 1);
      g.loops.push_back(loop);
    }
    if (g.loops.empty()) continue;
    // Engine tuning's EmissionGroup<g> overrides harmonic tuning's DSP block.
    const std::string eg = "HarmonicTunings/EmissionGroup" + std::to_string(group_number(name));
    const XmlNode* engine_group = engine.find(eg);
    const XmlNode* dsp = harmonic.child("DSP");
    const XmlNode* gain = engine_group ? engine_group->find("Volume/Gain") : nullptr;
    if (!gain && dsp) gain = dsp->find("Volume/Gain");
    g.gain = read_param(gain);

    const XmlNode* lp = engine_group ? engine_group->child("Lowpass") : nullptr;
    if (!lp && dsp) lp = dsp->child("Lowpass");
    if (lp && lp->number("Active") >= 1) {
      g.lowpass_cutoff = read_param(lp->child("CutoffFrequency"));
      g.lowpass_resonance = read_param(lp->child("Resonance"));
      g.lowpass = g.lowpass_cutoff.present;
    }

    const XmlNode* peq = engine_group ? engine_group->child("PEQ") : nullptr;
    if (!peq && dsp) peq = dsp->child("PEQ");
    g.peq = read_peq(peq);

    const XmlNode* lpeq = engine_group ? engine_group->child("LoadPEQ") : nullptr;
    if (!lpeq && dsp) lpeq = dsp->child("LoadPEQ");
    if (lpeq && (!lpeq->has("Active") || lpeq->number("Active", 1) >= 1)) {
      // FH1 places Active="1" on <LoadPEQ>, not on <PosLoad>/<NegLoad>.
      g.load_peq.pos_load = read_peq(lpeq->child("PosLoad"), false);
      g.load_peq.neg_load = read_peq(lpeq->child("NegLoad"), false);
      g.load_peq.active = g.load_peq.pos_load.active || g.load_peq.neg_load.active;
    }

    const XmlNode* exp = engine_group ? engine_group->child("Expander") : nullptr;
    if (!exp && dsp) exp = dsp->child("Expander");
    if (exp) {
      g.expander.max_gain = read_param(exp->child("MaxGain"));
      if (const XmlNode* st = exp->child("Settings")) {
        g.expander.attack_ms = std::max(0.0, st->number("AttackTime", 0));
        g.expander.hold_ms = std::max(0.0, st->number("HoldTime", 0));
        g.expander.release_ms = std::max(0.0, st->number("ReleaseTime", 0));
      }
      g.expander.present = g.expander.max_gain.present;
    }

    out.groups.push_back(std::move(g));
  }
  return true;
}

void read_model_tuning(const XmlNode& model, EngineSound& out) {
  if (const XmlNode* basic = model.find("Listener/Basic")) {
    static const char* kViewNames[kViews] = {"Follow", "Cockpit", "Front", "Default"};
    for (int v = 0; v < kViews; ++v) {
      const XmlNode* view = basic->child(kViewNames[v]);
      if (!view) continue;
      const XmlNode* levels = view->child("EmissionGroupVolumes");
      for (Group& g : out.groups) {
        if (levels && levels->has(g.name)) g.view_level[size_t(v)] = levels->number(g.name, 1);
        // Confirmed FMOD Ex 5.1 -> stereo matrix (SPEC-ENGINE-SOUND):
        // L = FL + 0.707*C + 0.707*RL, R = FR + 0.707*C + 0.707*RR (LFE omitted).
        if (const XmlNode* pan = view->child("SurroundPan" + g.name)) {
          const double fl = std::clamp(pan->number("Left"), 0.0, 2.0);
          const double fr = std::clamp(pan->number("Right"), 0.0, 2.0);
          const double c = std::clamp(pan->number("Center"), 0.0, 2.0);
          const double rl = std::clamp(pan->number("LeftRear"), 0.0, 2.0);
          const double rr = std::clamp(pan->number("RightRear"), 0.0, 2.0);
          const double l = fl + 0.70710678 * c + 0.70710678 * rl;
          const double r = fr + 0.70710678 * c + 0.70710678 * rr;
          g.pan_left[size_t(v)] = std::clamp(l, 0.0, 2.0);
          g.pan_right[size_t(v)] = std::clamp(r, 0.0, 2.0);
          g.pan_51[size_t(v)] = {fl, fr, c, rl, rr};
          g.has_pan_51[size_t(v)] = (fl + fr + c + rl + rr) > 1e-6;
          if (pan->has("Pan3d")) {
            g.pan_3d[size_t(v)] = std::clamp(pan->number("Pan3d", 0.0), 0.0, 1.0);
          }
        }
      }
      if (const XmlNode* ov = view->child("OtherVolumes")) {
        out.has_other_volumes = true;
        ViewOtherVolumes& dst = out.other_volumes[size_t(v)];
        auto clamp_vol = [](double val) { return std::clamp(val, 0.0, 2.5); };
        dst.wind = clamp_vol(first_attr_number(*ov, {"Wind", "CarWind", "WindVolume", "CarWindVolume"}, 1.0));
        dst.tires = clamp_vol(first_attr_number(*ov, {"Tires", "Tire", "TiresVolume", "TireVolume"}, 1.0));
        dst.transmission =
            clamp_vol(first_attr_number(*ov, {"Transmission", "Trans", "TransmissionVolume"}, 1.0));
        dst.turbo = clamp_vol(first_attr_number(*ov, {"Turbo", "TurboVolume"}, 1.0));
        dst.supercharger =
            clamp_vol(first_attr_number(*ov, {"SuperCharger", "Supercharger", "SuperChargerVolume"}, 1.0));
        dst.backfire = clamp_vol(first_attr_number(*ov, {"Backfire", "BackfireVolume"}, 1.0));
        dst.burble = clamp_vol(first_attr_number(*ov, {"Burble", "BurbleVolume"}, dst.backfire));
        dst.suspension = clamp_vol(first_attr_number(*ov, {"Suspension", "SuspensionVolume"}, 1.0));
        dst.engine_damage =
            clamp_vol(first_attr_number(*ov, {"EngineDamage", "Damage", "EngineDamageVolume"}, 1.0));
        dst.exhaust_noise =
            clamp_vol(first_attr_number(*ov, {"ExhaustNoise", "ExhNoise", "ExhaustNoiseVolume"}, 1.0));
        dst.electric_motor =
            clamp_vol(first_attr_number(*ov, {"ElectricMotor", "Electric", "ElectricMotorVolume"}, 1.0));
        dst.engine_lfe = clamp_vol(first_attr_number(*ov, {"EngineLFE", "LFE", "EngineLFEVolume"}, 1.0));
        dst.reflections = clamp_vol(
            first_attr_number(*ov, {"Reflections", "RoadsideReflections", "ReflectionsVolume", "AmbientVolume"}, 1.0));
      }
    }
  }

  // Parse <Chassis> 3D emitter positions, orientations, and directional cones per emission group.
  if (const XmlNode* chassis = model.child("Chassis")) {
    auto read_vec3 = [](const XmlNode* node, std::initializer_list<const char*> xs,
                        std::initializer_list<const char*> ys, std::initializer_list<const char*> zs,
                        std::array<double, 3>& out_v) -> bool {
      if (!node) return false;
      bool any = false;
      for (const char* k : xs) {
        if (node->has(k)) { out_v[0] = node->number(k, out_v[0]); any = true; break; }
      }
      for (const char* k : ys) {
        if (node->has(k)) { out_v[1] = node->number(k, out_v[1]); any = true; break; }
      }
      for (const char* k : zs) {
        if (node->has(k)) { out_v[2] = node->number(k, out_v[2]); any = true; break; }
      }
      return any;
    };
    for (Group& g : out.groups) {
      const XmlNode* em = chassis->child(g.name);
      if (!em) continue;
      ChassisEmitterConfig cfg{};
      // Default cone direction: +z (rear) for exhaust, -z (front) for intake/ambient.
      cfg.orientation = (iequals(g.name, "ExhaustL") || iequals(g.name, "ExhaustR"))
                            ? std::array<double, 3>{0.0, 0.0, 1.0}
                            : std::array<double, 3>{0.0, 0.0, -1.0};
      read_vec3(em, {"posX", "x", "X"}, {"posY", "y", "Y"}, {"posZ", "z", "Z"}, cfg.pos);
      if (const XmlNode* pnode = em->child("OriginPosition") ? em->child("OriginPosition") : em->child("Position")) {
        read_vec3(pnode, {"x", "X", "i", "I"}, {"y", "Y", "j", "J"}, {"z", "Z", "k", "K"}, cfg.pos);
      }
      read_vec3(em, {"dirX", "orientX", "coneDirX"}, {"dirY", "orientY", "coneDirY"},
                {"dirZ", "orientZ", "coneDirZ"}, cfg.orientation);
      const XmlNode* onode = em->child("OriginOrientation");
      if (!onode) onode = em->child("Orientation") ? em->child("Orientation") : em->child("Direction");
      if (onode) {
        read_vec3(onode, {"i", "I", "x", "X"}, {"j", "J", "y", "Y"}, {"k", "K", "z", "Z"}, cfg.orientation);
      }
      const double olen = std::sqrt(cfg.orientation[0] * cfg.orientation[0] + cfg.orientation[1] * cfg.orientation[1] +
                                    cfg.orientation[2] * cfg.orientation[2]);
      if (olen > 1e-6) {
        cfg.orientation[0] /= olen;
        cfg.orientation[1] /= olen;
        cfg.orientation[2] /= olen;
      }
      const XmlNode* cone = em->child("Cone") ? em->child("Cone") : em;
      cfg.inner_angle_deg =
          std::clamp(first_attr_number(*cone, {"innerAngle", "InnerAngle", "InsideAngle"}, 360.0), 0.0, 360.0);
      cfg.outer_angle_deg = std::clamp(
          first_attr_number(*cone, {"outerAngle", "OuterAngle", "OutsideAngle"}, 360.0), cfg.inner_angle_deg, 360.0);
      cfg.outer_volume =
          std::clamp(first_attr_number(*cone, {"outerVolume", "OuterVolume", "OutsideVolume"}, 1.0), 0.0, 1.0);
      cfg.present = true;
      g.chassis = cfg;
    }
  }
}

}  // namespace audio
