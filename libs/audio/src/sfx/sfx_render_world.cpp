// Showcase aircraft, fireworks, one-shot voice mixer, and SfxEngine::render orchestrator.
#include "sfx/sfx_internal.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace audio {
namespace {

float* resolve_shot_bus(float* const* buses, Bus b) {
  float* bus = buses[int(b)];
  if (!bus) {
    if (b == Bus::kCollision) {
      bus = buses[int(Bus::kAmbience)];
    } else if (b == Bus::kTransmission || b == Bus::kSupercharger || b == Bus::kTurbo || b == Bus::kEngineDamage ||
               b == Bus::kBackfire || b == Bus::kSuspension) {
      bus = buses[int(Bus::kEngine)];
    }
  }
  return bus;
}

void render_showcase_synth_block(uint8_t kind, float target_gain, float target_pitch, float pl, float pr,
                                 float smooth_coef, int rate, int frames, float* out_bus, double& phase, double& lfo,
                                 float& lp, uint32_t& rng, float& v_gain, float& v_pitch, float& v_left,
                                 float& v_right) {
  constexpr double kTwoPi = 6.283185307179586;
  const double inv_rate = 1.0 / double(rate);
  for (int f = 0; f < frames; ++f) {
    v_gain += (target_gain - v_gain) * smooth_coef;
    v_pitch += (target_pitch - v_pitch) * smooth_coef;
    v_left += (pl - v_left) * smooth_coef;
    v_right += (pr - v_right) * smooth_coef;
    rng ^= rng << 13;
    rng ^= rng >> 17;
    rng ^= rng << 5;
    const float noise = float(int32_t(rng)) * (1.0f / 2147483648.0f);
    float sig = 0.0f;
    if (kind == 4) {
      lfo += kTwoPi * 14.0 * double(v_pitch) * inv_rate;
      phase += kTwoPi * 520.0 * double(v_pitch) * inv_rate;
      const float slap = 0.55f + 0.45f * std::pow(std::max(0.0f, std::sin(float(lfo))), 2.0f);
      lp += (noise - lp) * 0.09f;
      sig = (lp * 1.4f * slap + 0.14f * std::sin(float(phase))) * 0.55f;
    } else if (kind == 2) {
      phase += kTwoPi * 1180.0 * double(v_pitch) * inv_rate;
      lp += (noise - lp) * 0.18f;
      sig = (lp * 1.1f + 0.18f * std::sin(float(phase))) * 0.50f;
    } else if (kind == 1) {
      lfo += kTwoPi * 0.35 * inv_rate;
      const float burst = std::clamp(std::sin(float(lfo)) * 2.5f - 0.8f, 0.0f, 1.0f);
      lp += (noise - lp) * 0.12f;
      sig = lp * (0.65f + 1.40f * burst) * 0.60f;
    } else {
      phase += kTwoPi * (kind == 3 ? 68.0 : 92.0) * double(v_pitch) * inv_rate;
      lp += (noise - lp) * 0.08f;
      sig = (0.42f * std::sin(float(phase)) + 0.28f * std::sin(float(phase * 2.0)) +
             0.15f * std::sin(float(phase * 3.0)) + 0.25f * lp) *
            0.45f;
    }
    if (phase > 1e6) phase = std::fmod(phase, kTwoPi);
    if (lfo > 1e6) lfo = std::fmod(lfo, kTwoPi);
    const float out_s = sig * v_gain;
    out_bus[2 * f] += out_s * v_left;
    out_bus[2 * f + 1] += out_s * v_right;
  }
  if (v_gain < 1e-6f) v_gain = 0.0f;
}

}  // namespace

void SfxEngineOps::render_showcase_and_fireworks(SfxEngine& eng, const SfxRenderCtx& ctx) {
  const auto& st = ctx.st;
  if (float* other_bus = ctx.buses[int(Bus::kOtherCars)]) {
    if (ctx.sim_live && st.showcase.active) {
      const Vec3f sc_lp = clamp_audio_position(st.listener_pos);
      const Vec3f sp = clamp_audio_position(st.showcase.pos);
      const float dist = std::hypot(sp.x - sc_lp.x, sp.y - sc_lp.y, sp.z - sc_lp.z);
      const float atten = std::clamp(1.0f / (1.0f + (dist / 42.0f) * (dist / 42.0f)), 0.0f, 1.0f) *
                          std::clamp(1.0f - (dist - 180.0f) / 140.0f, 0.0f, 1.0f);
      const float doppler =
          compute_doppler_pitch(st.listener_pos, st.listener_vel, st.showcase.pos, st.showcase.vel, 1.0f);
      float pl = 0.707f, pr = 0.707f;
      compute_stereo_pan(st.listener_pos, st.listener_right, st.showcase.pos, pl, pr);
      const float man_mod = 1.0f + 0.14f * std::clamp(std::fabs(st.showcase.bank), 0.0f, 1.0f) +
                            0.12f * std::clamp(st.showcase.pitch, -0.5f, 0.8f);
      const float spd_mod = 0.85f + 0.30f * std::clamp(st.showcase.speed_mps / 80.0f, 0.0f, 1.2f);
      const float target_pitch = std::clamp(spd_mod * man_mod * doppler, 0.45f, 2.2f);
      const float target_gain = 0.72f * atten * ctx.view_other;
      SfxSoundId sid = SfxSoundId::kShowcaseP51;
      if (st.showcase.kind == 1)
        sid = SfxSoundId::kShowcaseBalloon;
      else if (st.showcase.kind == 2)
        sid = SfxSoundId::kShowcaseJet;
      else if (st.showcase.kind == 3)
        sid = eng.resolve_fallback(SfxSoundId::kShowcaseBiplane, SfxSoundId::kShowcaseP51);
      else if (st.showcase.kind == 4)
        sid = eng.resolve_fallback(SfxSoundId::kShowcaseHeli, SfxSoundId::kShowcaseP51);
      eng.last_showcase_id_ = sid;
      eng.last_showcase_kind_ = st.showcase.kind;
      const PcmSample* sc_pcm = eng.samples_[size_t(sid)];
      if (sc_pcm && !sc_pcm->empty()) {
        eng.last_showcase_used_synth_ = false;
        eng.mix_loop(eng.showcase_voice_, sid, target_gain, target_pitch, pl, pr, other_bus, ctx.frames);
      } else if ((eng.procedural_mode_ || sid == SfxSoundId::kShowcaseJet) &&
                 (target_gain > 1e-4f || eng.showcase_voice_.gain > 1e-4f)) {
        eng.last_showcase_used_synth_ = true;
        render_showcase_synth_block(st.showcase.kind, target_gain, target_pitch, pl, pr, eng.smooth_, eng.rate_,
                                    ctx.frames, other_bus, eng.showcase_synth_phase_, eng.showcase_synth_lfo_,
                                    eng.showcase_synth_lp_, eng.showcase_synth_rng_, eng.showcase_voice_.gain,
                                    eng.showcase_voice_.pitch, eng.showcase_voice_.left, eng.showcase_voice_.right);
      }
    } else if (eng.showcase_voice_.gain > 1e-4f) {
      const float fade_smooth = float(1.0 - std::exp(-1.0 / (0.003 * double(eng.rate_))));
      if (eng.last_showcase_used_synth_) {
        render_showcase_synth_block(eng.last_showcase_kind_, 0.0f, eng.showcase_voice_.pitch, eng.showcase_voice_.left,
                                    eng.showcase_voice_.right, fade_smooth, eng.rate_, ctx.frames, other_bus,
                                    eng.showcase_synth_phase_, eng.showcase_synth_lfo_, eng.showcase_synth_lp_,
                                    eng.showcase_synth_rng_, eng.showcase_voice_.gain, eng.showcase_voice_.pitch,
                                    eng.showcase_voice_.left, eng.showcase_voice_.right);
      } else {
        const float saved = eng.smooth_;
        eng.smooth_ = fade_smooth;
        eng.mix_loop(eng.showcase_voice_, eng.last_showcase_id_, 0.0f, eng.showcase_voice_.pitch,
                     eng.showcase_voice_.left, eng.showcase_voice_.right, other_bus, ctx.frames);
        eng.smooth_ = saved;
      }
    } else {
      eng.showcase_voice_.gain = 0.0f;
    }
  }

  float* fw_bus = ctx.buses[int(Bus::kAmbience)]
                      ? ctx.buses[int(Bus::kAmbience)]
                      : (ctx.buses[int(Bus::kCollision)] ? ctx.buses[int(Bus::kCollision)]
                                                         : (ctx.buses[int(Bus::kWind)] ? ctx.buses[int(Bus::kWind)]
                                                                                       : ctx.buses[int(Bus::kEngine)]));
  if (!fw_bus) return;
  const float inv_rate_f = 1.0f / float(eng.rate_);
  const float fw_scale = ctx.sim_live ? ctx.view_amb : 0.0f;
  for (auto& fw : eng.firework_voices_) {
    if (!fw.active) continue;
    for (int f = 0; f < ctx.frames; ++f) {
      if (fw.elapsed >= fw.total_frames) {
        fw.active = false;
        break;
      }
      const float t_s = float(fw.elapsed) * inv_rate_f;
      const float attack = std::min(1.0f, t_s * 240.0f);
      fw.thump_phase += 6.2831853f * fw.thump_freq * std::exp(-t_s * 4.5f) * inv_rate_f;
      if (fw.thump_phase > 628.31853f) fw.thump_phase -= 628.31853f;
      const float thump = std::sin(fw.thump_phase) * std::exp(-t_s * 13.5f) * attack * 0.72f;
      fw.rng ^= fw.rng << 13;
      fw.rng ^= fw.rng >> 17;
      fw.rng ^= fw.rng << 5;
      const float noise = float(int32_t(fw.rng)) * (1.0f / 2147483648.0f);
      fw.crackle_lp += (noise - fw.crackle_lp) * 0.28f;
      const float sparkle =
          (t_s > 0.065f && (fw.rng & 0x1Fu) == 0u) ? (noise * std::exp(-(t_s - 0.065f) * 3.0f) * 0.90f) : 0.0f;
      fw.lp_z +=
          (thump + (noise - fw.crackle_lp) * std::exp(-t_s * 5.2f) * attack * 0.65f + sparkle - fw.lp_z) * fw.lp_alpha;
      const float out_s = fw.lp_z * fw.gain * fw_scale;
      if (std::isfinite(out_s)) {
        fw_bus[2 * f] += out_s * fw.left;
        fw_bus[2 * f + 1] += out_s * fw.right;
      }
      ++fw.elapsed;
    }
  }
}

namespace {

struct BoundShot {
  const PcmSample* pcm = nullptr;
  const PcmSample* pcm_r = nullptr;
  bool has_stereo = false;
  float* bus = nullptr;
  size_t n = 0;
  float gain = 0.0f;
  float pitch = 1.0f;
  float left = 0.707f;
  float right = 0.707f;
  double step = 1.0;
  double attack_n = 0.0;
  double release_n = 0.0;
  bool route_mono_lfe = false;
};

void reset_shot_for_promotion(SfxEngineOps::OneShot& o) {
  o.id = o.next_id;
  o.ui = o.next_ui;
  o.ev = o.next_ev;
  o.bus = o.next_bus;
  o.phase = 0.0;
  o.gain = o.next_gain;
  o.left = o.next_left;
  o.right = o.next_right;
  o.pitch = o.next_pitch;
  o.priority = o.next_priority;
  o.spawn_seq = o.next_spawn_seq;
  o.pan_sweep = false;
  o.pan_elapsed_frames = 0;
  o.pan_dur_frames = 0;
  o.is_countdown_ui = false;
  o.lpf_z_l = 0.0f;
  o.lpf_z_r = 0.0f;
  o.stealing = false;
  o.fade_rem_frames = 0;
  o.fade_total_frames = 0;
}

}  // namespace

void SfxEngineOps::render_one_shots(SfxEngine& eng, const SfxRenderCtx& ctx) {
  auto bind_shot = [&](const SfxEngine::OneShot& o, BoundShot& b) -> bool {
    const size_t idx = size_t(o.id);
    if (o.ev >= 0) {
      b.pcm = o.ev < SfxEngine::kMaxEventSamples ? eng.event_samples_[size_t(o.ev)] : nullptr;
      b.pcm_r = nullptr;
    } else if (o.ui >= 0) {
      b.pcm = o.ui < SfxEngine::kMaxUiSamples ? eng.ui_samples_[size_t(o.ui)] : nullptr;
      b.pcm_r = o.ui < SfxEngine::kMaxUiSamples ? eng.ui_samples_r_[size_t(o.ui)] : nullptr;
    } else {
      b.pcm = idx < eng.samples_.size() ? eng.samples_[idx] : nullptr;
      b.pcm_r = idx < eng.samples_r_.size() ? eng.samples_r_[idx] : nullptr;
    }
    if (!b.pcm || b.pcm->empty() || !std::isfinite(o.phase) || o.phase < 0.0) return false;
    b.bus = resolve_shot_bus(ctx.buses, o.bus);
    b.n = b.pcm->frame_count();
    b.has_stereo = (b.pcm_r != nullptr && b.pcm_r->frame_count() == b.n);
    b.gain = sfx_safe_clamp(o.gain, 0.0f, 4.0f, 0.0f);
    b.pitch = sfx_safe_clamp(o.pitch, 0.25f, 4.0f, 1.0f);
    b.left = sfx_safe_clamp(o.left, 0.0f, 2.0f, 0.707f);
    b.right = sfx_safe_clamp(o.right, 0.0f, 2.0f, 0.707f);
    b.step = double(b.pitch) * double(std::max(1, b.pcm->rate)) / double(eng.rate_);
    b.attack_n = std::min<double>(64.0, double(b.n) * 0.125);
    b.release_n = std::min<double>(64.0, double(b.n) * 0.125);
    b.route_mono_lfe =
        (ctx.lfe_out != nullptr) && o.ui < 0 && (o.id == SfxSoundId::kImpactLfe || o.id == SfxSoundId::kBackfireLfe);
    return true;
  };
  auto promote_shot = [&](SfxEngine::OneShot& o, BoundShot& b) -> bool {
    reset_shot_for_promotion(o);
    return bind_shot(o, b);
  };

  for (auto& o : eng.one_shots_) {
    if (!o.active) continue;
    BoundShot b{};
    if (!bind_shot(o, b) && !(o.stealing && promote_shot(o, b))) {
      o.active = false;
      continue;
    }
    const bool use_cd_lpf = o.is_countdown_ui && ctx.st.countdown_seq_elapsed_s > 0.0f;
    float cd_alpha = 1.0f;
    if (use_cd_lpf) {
      const float cd_u = std::clamp(ctx.st.countdown_seq_elapsed_s / 3.5f, 0.0f, 1.0f);
      const float cd_fc = 2600.0f + (18000.0f - 2600.0f) * cd_u * cd_u;
      cd_alpha = std::clamp(1.0f - std::exp(-6.2831853f * cd_fc / float(eng.rate_)), 0.02f, 1.0f);
    }
    for (int f = 0; f < ctx.frames; ++f) {
      if (o.stealing && o.fade_rem_frames <= 0 && !promote_shot(o, b)) {
        o.active = false;
        break;
      }
      const size_t k = size_t(o.phase);
      if (k >= b.n) {
        if (o.stealing && promote_shot(o, b)) continue;
        o.active = false;
        break;
      }
      float steal_env = 1.0f;
      if (o.stealing) {
        steal_env = float(std::max(0, o.fade_rem_frames)) / float(std::max(1, o.fade_total_frames));
        --o.fade_rem_frames;
      }
      if (b.route_mono_lfe || b.bus) {
        float cur_l = b.left, cur_r = b.right;
        if (o.pan_sweep && o.pan_dur_frames > 0) {
          const float u = std::clamp(float(o.pan_elapsed_frames) / float(o.pan_dur_frames), 0.0f, 1.0f);
          cur_l = o.pan_start_l + (o.pan_end_l - o.pan_start_l) * u;
          cur_r = o.pan_start_r + (o.pan_end_r - o.pan_start_r) * u;
          if (o.pan_elapsed_frames < o.pan_dur_frames) ++o.pan_elapsed_frames;
        }
        const double frac = o.phase - double(k);
        const float a = b.pcm->sample_at(k);
        const float bn = (k + 1 < b.n) ? b.pcm->sample_at(k + 1) : 0.0f;
        float env = steal_env;
        if (b.attack_n > 1.0 && o.phase < b.attack_n) env *= float(o.phase / b.attack_n);
        const double rem = double(b.n) - o.phase;
        if (b.release_n > 1.0 && rem < b.release_n)
          env = std::min(env, float(std::max(0.0, rem / b.release_n)) * steal_env);
        float s_l = (a + (bn - a) * float(frac)) * b.gain * env;
        float s_r = s_l;
        if (b.has_stereo) {
          const float ar = b.pcm_r->sample_at(k);
          const float br = (k + 1 < b.n) ? b.pcm_r->sample_at(k + 1) : 0.0f;
          s_r = (ar + (br - ar) * float(frac)) * b.gain * env;
        }
        if (use_cd_lpf) {
          o.lpf_z_l += (s_l - o.lpf_z_l) * cd_alpha;
          s_l = o.lpf_z_l;
          if (b.has_stereo) {
            o.lpf_z_r += (s_r - o.lpf_z_r) * cd_alpha;
            s_r = o.lpf_z_r;
          } else {
            s_r = s_l;
          }
        }
        if (std::isfinite(s_l) && std::isfinite(s_r)) {
          if (b.route_mono_lfe) {
            ctx.lfe_out[f] += 0.5f * (s_l + s_r);
          } else {
            b.bus[2 * f] += s_l * cur_l;
            b.bus[2 * f + 1] += s_r * cur_r;
          }
        }
      }
      o.phase += b.step;
    }
  }
}

void SfxEngine::render(const VehicleAudioState& st, float* const* buses, int frames, EnginePlayer* focus_engine,
                       float* lfe_out) {
  if (frames <= 0) return;
  drain_loaded();
  drain_other_engines();
  const double prev_time_s = time_s_;
  const double dt = double(frames) / double(rate_);
  time_s_ += dt;

  static constexpr SfxCamSubAcoustics kCamSub[5] = {
      {{0.84f, 0.54f, 0.80f, 0.58f}, {0.54f, 0.84f, 0.58f, 0.80f}, 0.96f, 1.04f, 1.00f, 1.06f},
      {{0.78f, 0.62f, 0.76f, 0.64f}, {0.62f, 0.78f, 0.64f, 0.76f}, 1.00f, 1.00f, 1.06f, 0.92f},
      {{0.89f, 0.45f, 0.78f, 0.62f}, {0.45f, 0.89f, 0.62f, 0.78f}, 1.12f, 0.84f, 1.12f, 0.85f},
      {{0.93f, 0.36f, 0.80f, 0.60f}, {0.36f, 0.93f, 0.60f, 0.80f}, 1.22f, 0.78f, 1.20f, 0.78f},
      {{0.88f, 0.48f, 0.82f, 0.57f}, {0.48f, 0.88f, 0.57f, 0.82f}, 1.08f, 0.88f, 0.86f, 0.88f},
  };
  const int cam_sub = (st.camera_submode == 0 && st.cockpit_view) ? 4 : std::clamp(st.camera_submode, 0, 4);
  const SfxRenderCtx ctx{st,
                         buses,
                         frames,
                         dt,
                         prev_time_s,
                         !st.sim_paused,
                         focus_engine,
                         lfe_out,
                         sfx_safe_clamp(st.view_wind_scale, 0.0f, 2.5f, 1.0f),
                         sfx_safe_clamp(st.view_tyre_scale, 0.0f, 2.5f, 1.0f),
                         sfx_safe_clamp(st.view_trans_scale, 0.0f, 2.5f, 1.0f),
                         sfx_safe_clamp(st.view_turbo_scale, 0.0f, 2.5f, 1.0f),
                         sfx_safe_clamp(st.view_sc_scale, 0.0f, 2.5f, 1.0f),
                         sfx_safe_clamp(st.view_backfire_scale, 0.0f, 2.5f, 1.0f),
                         sfx_safe_clamp(st.view_burble_scale, 0.0f, 2.5f, 1.0f),
                         sfx_safe_clamp(st.view_susp_scale, 0.0f, 2.5f, 1.0f),
                         sfx_safe_clamp(st.view_ambience_scale, 0.0f, 2.5f, 1.0f),
                         sfx_safe_clamp(st.view_other_cars_scale, 0.0f, 2.5f, 1.0f),
                         sfx_safe_clamp(st.view_damage_scale, 0.0f, 2.5f, 1.0f),
                         sfx_safe_clamp(st.view_exh_noise_scale, 0.0f, 2.5f, 1.0f),
                         sfx_safe_clamp(st.view_ev_scale, 0.0f, 2.5f, 1.0f),
                         sfx_safe_clamp(st.view_lfe_scale, 0.0f, 2.5f, 1.0f),
                         sfx_safe_clamp(st.view_refl_scale, 0.0f, 2.5f, 1.0f),
                         kCamSub[cam_sub]};

  SfxEngineOps::render_wind(*this, ctx);
  SfxEngineOps::render_tyres_and_suspension(*this, ctx);
  float norm_rpm = 0.0f;
  float cur_thr = 0.0f;
  bool shift_rising = false;
  bool hard_liftoff = false;
  bool rev_limiter_cut = false;
  SfxEngineOps::render_powertrain(*this, ctx, norm_rpm, cur_thr, shift_rising, hard_liftoff, rev_limiter_cut);
  SfxEngineOps::render_backfire_and_burble(*this, ctx, norm_rpm, cur_thr, shift_rising, hard_liftoff, rev_limiter_cut);
  SfxEngineOps::render_env_and_misc(*this, ctx, norm_rpm, cur_thr);
  SfxEngineOps::render_other_cars(*this, ctx);
  SfxEngineOps::render_showcase_and_fireworks(*this, ctx);
  SfxEngineOps::render_one_shots(*this, ctx);
}

}  // namespace audio
