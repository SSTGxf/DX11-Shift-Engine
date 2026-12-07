// Procedural SFX synthesis fallbacks, one-shot voice priorities, and ID mapping tables.
#include "sfx/sfx_internal.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace audio {
namespace {

constexpr double kTwoPi = 6.283185307179586;

struct SynthCtx {
  int rate = 24000;
  uint32_t rng = 1u;
  PcmSample& out;

  float next_noise() {
    rng ^= rng << 13;
    rng ^= rng >> 17;
    rng ^= rng << 5;
    return float(int32_t(rng)) * (1.0f / 2147483648.0f);
  }

  void fill_tone(double dur_s, double f0, double f1, float amp, double decay) {
    const size_t n = size_t(std::max(128.0, dur_s * double(rate)));
    out.data.resize(n);
    double ph = 0.0;
    for (size_t i = 0; i < n; ++i) {
      const double u = double(i) / double(n);
      const double freq = f0 + (f1 - f0) * u;
      ph += kTwoPi * freq / double(rate);
      const float env = float(std::exp(-decay * u) * std::min(1.0, double(i) / 40.0));
      out.data[i] = amp * env * float(std::sin(ph) + 0.25 * std::sin(2.0 * ph));
    }
  }

  void fill_filtered_noise_loop(double dur_s, float lp_a, float hp_a, float amp, double mod_hz = 0.0) {
    const size_t n = size_t(std::max(1024.0, dur_s * double(rate)));
    out.data.resize(n);
    float lp = 0.0f;
    float hp = 0.0f;
    float peak = 1e-4f;
    for (size_t i = 0; i < n; ++i) {
      const float w = next_noise();
      lp += (w - lp) * lp_a;
      hp += (lp - hp) * hp_a;
      const float mod =
          mod_hz > 0.0 ? (0.8f + 0.2f * std::sin(float(kTwoPi * mod_hz * double(i) / double(rate)))) : 1.0f;
      const float s = (lp - hp) * mod;
      out.data[i] = s;
      peak = std::max(peak, std::fabs(s));
    }
    const float norm = amp / peak;
    for (float& s : out.data) s *= norm;
    const size_t xf = std::min<size_t>(256, n / 4);
    for (size_t i = 0; i < xf; ++i) {
      const float t = float(i) / float(xf);
      out.data[n - xf + i] = out.data[n - xf + i] * (1.0f - t) + out.data[i] * t;
    }
  }

  void fill_harmonic_loop(double dur_s, double base_hz, float amp, float noise_mix) {
    const size_t n = size_t(std::max(1024.0, dur_s * double(rate)));
    const double cycles = std::max(1.0, std::round(base_hz * double(n) / double(rate)));
    out.data.resize(n);
    float lp = 0.0f;
    for (size_t i = 0; i < n; ++i) {
      const double ph = kTwoPi * cycles * double(i) / double(n);
      lp += (next_noise() - lp) * 0.12f;
      const float h = 0.50f * std::sin(float(ph)) + 0.28f * std::sin(float(2.0 * ph)) +
                      0.14f * std::sin(float(3.0 * ph)) + 0.08f * std::sin(float(4.0 * ph));
      out.data[i] = amp * (h * (1.0f - noise_mix) + lp * noise_mix);
    }
  }
};

bool synth_wind_and_tires(SfxSoundId id, SynthCtx& ctx) {
  switch (id) {
    case SfxSoundId::kWind:
      ctx.fill_filtered_noise_loop(1.2, 0.07f, 0.008f, 0.45f, 1.5);
      return true;
    case SfxSoundId::kTireRollOnRoad:
    case SfxSoundId::kTireRollTrackway:
    case SfxSoundId::kRallyTireRollTarmac:
      ctx.fill_filtered_noise_loop(0.8, 0.14f, 0.02f, 0.38f, 18.0);
      return true;
    case SfxSoundId::kTireRollOffRoad:
    case SfxSoundId::kTireRollGrass:
    case SfxSoundId::kTireRollBrick:
    case SfxSoundId::kRallyTireRollGravel:
    case SfxSoundId::kRallyTireRollDirt:
    case SfxSoundId::kRallyTireRollMud:
      ctx.fill_filtered_noise_loop(0.8, 0.24f, 0.04f, 0.44f, 26.0);
      return true;
    case SfxSoundId::kTireSkidOnRoad:
    case SfxSoundId::kTireSkidTrackway:
    case SfxSoundId::kTireSkidBrick:
    case SfxSoundId::kRallyTireSkidTarmac:
      ctx.fill_harmonic_loop(0.6, 860.0, 0.34f, 0.45f);
      return true;
    case SfxSoundId::kTireSkidOffRoad:
    case SfxSoundId::kTireSkidGrass:
    case SfxSoundId::kRallyTireSkidGravel:
    case SfxSoundId::kRallyTireSkidDirt:
    case SfxSoundId::kRallyTireSkidMud:
      ctx.fill_filtered_noise_loop(0.7, 0.32f, 0.06f, 0.48f, 14.0);
      return true;
    case SfxSoundId::kSurfaceHardToHard:
    case SfxSoundId::kSurfaceDirtToHard:
      ctx.fill_tone(0.11, 130.0, 62.0, 0.42f, 6.0);
      return true;
    case SfxSoundId::kSurfaceLeavesOn:
    case SfxSoundId::kSurfaceLeavesOff:
      ctx.fill_filtered_noise_loop(0.16, 0.46f, 0.22f, 0.36f, 34.0);
      return true;
    default:
      return false;
  }
}

bool synth_powertrain_and_chassis(SfxSoundId id, SynthCtx& ctx) {
  switch (id) {
    case SfxSoundId::kTransWhine:
    case SfxSoundId::kTransWhineL1:
    case SfxSoundId::kTransWhineL2:
    case SfxSoundId::kTransWhineL3:
      ctx.fill_harmonic_loop(0.5, 420.0 + 90.0 * double(int(id) - int(SfxSoundId::kTransWhine)), 0.28f, 0.08f);
      return true;
    case SfxSoundId::kShiftStart:
    case SfxSoundId::kShiftComplete:
      ctx.fill_tone(0.08, 190.0, 95.0, 0.45f, 8.0);
      return true;
    case SfxSoundId::kTurboSpool:
    case SfxSoundId::kTurboSpoolL2:
    case SfxSoundId::kTurboSpoolL3:
      ctx.fill_harmonic_loop(0.5, 1650.0 + 220.0 * double(int(id) - int(SfxSoundId::kTurboSpool)), 0.22f, 0.28f);
      return true;
    case SfxSoundId::kTurboBovLo:
    case SfxSoundId::kTurboBovLoL2:
    case SfxSoundId::kTurboBovLoL3:
    case SfxSoundId::kTurboBovHi:
    case SfxSoundId::kTurboBovHiL2:
    case SfxSoundId::kTurboBovHiL3: {
      const size_t n = size_t(0.28 * double(ctx.rate));
      ctx.out.data.resize(n);
      float lp = 0.0f;
      for (size_t i = 0; i < n; ++i) {
        const double u = double(i) / double(n);
        lp += (ctx.next_noise() - lp) * 0.35f;
        const float flutter = 0.65f + 0.35f * std::sin(float(kTwoPi * 24.0 * u * 0.28));
        ctx.out.data[i] = lp * 0.55f * flutter * float(std::exp(-4.5 * u));
      }
      return true;
    }
    case SfxSoundId::kScWhine:
    case SfxSoundId::kScWhineL2:
    case SfxSoundId::kScWhineL3:
    case SfxSoundId::kScCscL1:
    case SfxSoundId::kScCscL2:
    case SfxSoundId::kScCscL3:
      ctx.fill_harmonic_loop(0.5, 1250.0, 0.24f, 0.10f);
      return true;
    case SfxSoundId::kEngineLfeLoop:
      ctx.fill_harmonic_loop(0.6, 58.0, 0.45f, 0.05f);
      return true;
    case SfxSoundId::kElectricMotor:
      ctx.fill_harmonic_loop(0.5, 280.0, 0.26f, 0.04f);
      return true;
    case SfxSoundId::kElectricMotorMid:
      ctx.fill_harmonic_loop(0.5, 640.0, 0.22f, 0.03f);
      return true;
    case SfxSoundId::kElectricMotorHigh:
      ctx.fill_harmonic_loop(0.5, 1380.0, 0.16f, 0.02f);
      return true;
    case SfxSoundId::kExhNoise:
      ctx.fill_filtered_noise_loop(0.8, 0.28f, 0.10f, 0.34f, 11.0);
      return true;
    case SfxSoundId::kEngineDamageLoop: {
      const size_t n = size_t(0.6 * double(ctx.rate));
      ctx.out.data.resize(n);
      float lp = 0.0f;
      for (size_t i = 0; i < n; ++i) {
        const double t = double(i) / double(ctx.rate);
        const double cyc = std::fmod(t * 22.0, 1.0);
        const float knock = float(std::exp(-28.0 * cyc) * std::sin(kTwoPi * 760.0 * t));
        lp += (ctx.next_noise() - lp) * 0.32f;
        ctx.out.data[i] = 0.38f * knock + 0.18f * lp;
      }
      return true;
    }
    case SfxSoundId::kEngineMisfire:
      ctx.fill_tone(0.14, 155.0, 65.0, 0.48f, 9.0);
      return true;
    case SfxSoundId::kRoadsideReflection:
      ctx.fill_filtered_noise_loop(0.6, 0.24f, 0.16f, 0.30f, 5.0);
      return true;
    case SfxSoundId::kActiveAero:
      ctx.fill_tone(0.32, 320.0, 640.0, 0.32f, 3.8);
      return true;
    default:
      return false;
  }
}

bool synth_impacts_and_exhaust(SfxSoundId id, SynthCtx& ctx) {
  switch (id) {
    case SfxSoundId::kSuspensionBottom:
    case SfxSoundId::kImpactLfe:
    case SfxSoundId::kBackfireLfe:
    case SfxSoundId::kCarLandingLight:
    case SfxSoundId::kCarLandingHeavy:
    case SfxSoundId::kCarLandingDirt:
      ctx.fill_tone(id == SfxSoundId::kCarLandingHeavy ? 0.24 : 0.18, id == SfxSoundId::kCarLandingHeavy ? 110.0 : 95.0,
                    32.0, id == SfxSoundId::kCarLandingHeavy ? 0.78f : 0.65f, 6.5);
      return true;
    case SfxSoundId::kImpact3d:
    case SfxSoundId::kBreakProp:
    case SfxSoundId::kBreakWood:
    case SfxSoundId::kBreakMetal:
    case SfxSoundId::kBreakGlass:
    case SfxSoundId::kBreakPlastic:
    case SfxSoundId::kBreakFoliage:
    case SfxSoundId::kBreakStone:
    case SfxSoundId::kBreakFence:
    case SfxSoundId::kGlassShatter:
    case SfxSoundId::kGlassSideWindow:
    case SfxSoundId::kGlassRearWindow:
    case SfxSoundId::kGlassTaillight:
    case SfxSoundId::kGlassLexan: {
      const bool glass =
          (id == SfxSoundId::kGlassShatter || id == SfxSoundId::kBreakGlass || id == SfxSoundId::kGlassSideWindow ||
           id == SfxSoundId::kGlassRearWindow || id == SfxSoundId::kGlassTaillight || id == SfxSoundId::kGlassLexan);
      const bool metal = (id == SfxSoundId::kBreakMetal || id == SfxSoundId::kBreakFence);
      const bool foliage = (id == SfxSoundId::kBreakFoliage);
      const size_t n = size_t((foliage ? 0.20 : 0.26) * double(ctx.rate));
      ctx.out.data.resize(n);
      float lp = 0.0f;
      const float alpha = (id == SfxSoundId::kGlassTaillight) ? 0.78f
                          : (id == SfxSoundId::kGlassLexan)   ? 0.50f
                          : glass                             ? 0.65f
                          : metal                             ? 0.48f
                          : foliage                           ? 0.36f
                                                              : 0.22f;
      const double tone_hz = metal ? 420.0 : (id == SfxSoundId::kBreakPlastic ? 210.0 : 75.0);
      for (size_t i = 0; i < n; ++i) {
        const double u = double(i) / double(n);
        lp += (ctx.next_noise() - lp) * alpha;
        const float thud =
            (glass || foliage) ? 0.0f : 0.45f * std::sin(float(kTwoPi * tone_hz * double(i) / double(ctx.rate)));
        ctx.out.data[i] = (lp * 0.65f + thud) * float(std::exp(-6.5 * u));
      }
      return true;
    }
    case SfxSoundId::kScrapeLoop:
    case SfxSoundId::kScrapeMetal:
    case SfxSoundId::kScrapeDirt:
    case SfxSoundId::kScrapeWood: {
      const float lp_a = (id == SfxSoundId::kScrapeMetal) ? 0.54f : (id == SfxSoundId::kScrapeDirt ? 0.28f : 0.42f);
      ctx.fill_filtered_noise_loop(0.6, lp_a, 0.14f, 0.42f, 12.0);
      return true;
    }
    case SfxSoundId::kWhoosh3d: {
      const size_t n = size_t(0.45 * double(ctx.rate));
      ctx.out.data.resize(n);
      float lp = 0.0f;
      for (size_t i = 0; i < n; ++i) {
        const double u = double(i) / double(n);
        const float env = float(std::sin(3.14159265 * u));
        lp += (ctx.next_noise() - lp) * (0.08f + 0.25f * env);
        ctx.out.data[i] = lp * env * 0.65f;
      }
      return true;
    }
    case SfxSoundId::kBackfirePop:
    case SfxSoundId::kBackfirePop1:
    case SfxSoundId::kBackfirePop2:
    case SfxSoundId::kBackfirePop3:
    case SfxSoundId::kBackfirePop4:
    case SfxSoundId::kBackfirePop5:
    case SfxSoundId::kBackfirePop6:
    case SfxSoundId::kBackfirePop7:
    case SfxSoundId::kBackfirePop8:
    case SfxSoundId::kBackfirePop9:
    case SfxSoundId::kBackfirePop10:
    case SfxSoundId::kBackfirePop11: {
      const size_t n = size_t(0.14 * double(ctx.rate));
      ctx.out.data.resize(n);
      float lp = 0.0f;
      for (size_t i = 0; i < n; ++i) {
        const double u = double(i) / double(n);
        lp += (ctx.next_noise() - lp) * 0.28f;
        ctx.out.data[i] = (lp * 0.8f + 0.35f * std::sin(float(kTwoPi * 110.0 * double(i) / double(ctx.rate)))) *
                          float(std::exp(-11.0 * u));
      }
      return true;
    }
    case SfxSoundId::kBurblePop0:
    case SfxSoundId::kBurblePop1:
    case SfxSoundId::kBurblePop2:
    case SfxSoundId::kBurblePop3:
    case SfxSoundId::kBurblePop4:
    case SfxSoundId::kBurblePop5:
    case SfxSoundId::kBurblePop6:
    case SfxSoundId::kBurblePop7:
    case SfxSoundId::kBurblePop8:
    case SfxSoundId::kBurblePop9:
    case SfxSoundId::kBurblePop10:
    case SfxSoundId::kBurblePop11: {
      const size_t n = size_t(0.075 * double(ctx.rate));
      ctx.out.data.resize(n);
      float lp = 0.0f;
      for (size_t i = 0; i < n; ++i) {
        const double u = double(i) / double(n);
        lp += (ctx.next_noise() - lp) * 0.36f;
        ctx.out.data[i] = (lp * 0.65f + 0.22f * std::sin(float(kTwoPi * 165.0 * double(i) / double(ctx.rate)))) *
                          float(std::exp(-14.0 * u));
      }
      return true;
    }
    default:
      return false;
  }
}

bool synth_ui_and_other_cars(SfxSoundId id, SynthCtx& ctx) {
  switch (id) {
    case SfxSoundId::kUiAccept:
      ctx.fill_tone(0.12, 660.0, 880.0, 0.35f, 6.0);
      return true;
    case SfxSoundId::kUiCancel:
      ctx.fill_tone(0.12, 520.0, 340.0, 0.32f, 6.5);
      return true;
    case SfxSoundId::kUiMove:
      ctx.fill_tone(0.05, 580.0, 620.0, 0.25f, 10.0);
      return true;
    case SfxSoundId::kUiError:
      ctx.fill_tone(0.18, 220.0, 175.0, 0.38f, 5.0);
      return true;
    case SfxSoundId::kUiMenuOpen:
      ctx.fill_tone(0.14, 440.0, 660.0, 0.30f, 5.5);
      return true;
    case SfxSoundId::kRewindTapeStart:
      ctx.fill_tone(0.22, 820.0, 260.0, 0.40f, 4.0);
      return true;
    case SfxSoundId::kRewindTapeStop:
      ctx.fill_tone(0.16, 260.0, 780.0, 0.40f, 5.0);
      return true;
    case SfxSoundId::kRewindLoop:
      ctx.fill_harmonic_loop(0.5, 340.0, 0.22f, 0.35f);
      return true;
    case SfxSoundId::kCountdown321:
      ctx.fill_tone(0.24, 880.0, 880.0, 0.42f, 5.5);
      return true;
    case SfxSoundId::kUiCountdownTick:
      ctx.fill_tone(0.12, 880.0, 880.0, 0.38f, 8.5);
      return true;
    case SfxSoundId::kUiLap: {
      const size_t n = size_t(0.26 * double(ctx.rate));
      ctx.out.data.resize(n);
      double ph = 0.0;
      for (size_t i = 0; i < n; ++i) {
        const double u = double(i) / double(n);
        ph += kTwoPi * (u < 0.45 ? 784.0 : 1046.5) / double(ctx.rate);
        const float env = float(std::exp(-4.2 * u) * std::min(1.0, double(i) / 30.0));
        ctx.out.data[i] = 0.40f * env * float(std::sin(ph) + 0.30 * std::sin(2.0 * ph));
      }
      return true;
    }
    case SfxSoundId::kUiWristbandUnlock: {
      const size_t n = size_t(0.42 * double(ctx.rate));
      ctx.out.data.resize(n);
      double ph = 0.0;
      for (size_t i = 0; i < n; ++i) {
        const double u = double(i) / double(n);
        const double f = u < 0.33 ? 523.25 : (u < 0.66 ? 659.25 : 1046.5);
        ph += kTwoPi * f / double(ctx.rate);
        const float env = float(std::exp(-2.8 * u) * std::min(1.0, double(i) / 30.0));
        ctx.out.data[i] = 0.44f * env * float(std::sin(ph) + 0.35 * std::sin(1.5 * ph));
      }
      return true;
    }
    case SfxSoundId::kSignSmash:
    case SfxSoundId::kUiSkillAward:
    case SfxSoundId::kAchievementReward:
    case SfxSoundId::kUiSpeedCamera:
      ctx.fill_tone(0.22, 740.0, 1180.0, 0.38f, 4.5);
      return true;
    case SfxSoundId::kOtherCarLoop:
    case SfxSoundId::kOtherCarLoop1:
    case SfxSoundId::kOtherCarLoop2:
    case SfxSoundId::kOtherCarLoop3:
    case SfxSoundId::kOtherCarLoop4:
    case SfxSoundId::kTrafficCarLoop: {
      const double hz =
          (id == SfxSoundId::kTrafficCarLoop)
              ? 82.0
              : (id == SfxSoundId::kOtherCarLoop4 ? 112.0
                                                  : (95.0 + 18.0 * double(int(id) - int(SfxSoundId::kOtherCarLoop))));
      ctx.fill_harmonic_loop(0.6, hz, 0.34f, 0.20f);
      return true;
    }
    case SfxSoundId::kOtherCarLoopHi:
    case SfxSoundId::kOtherCarLoop1Hi:
    case SfxSoundId::kOtherCarLoop2Hi:
    case SfxSoundId::kOtherCarLoop3Hi:
    case SfxSoundId::kOtherCarLoop4Hi:
    case SfxSoundId::kTrafficCarLoopHi: {
      const double hz = (id == SfxSoundId::kTrafficCarLoopHi)
                            ? 155.0
                            : (185.0 + 28.0 * double(int(id) - int(SfxSoundId::kOtherCarLoopHi)));
      ctx.fill_harmonic_loop(0.6, hz, 0.34f, 0.16f);
      return true;
    }
    default:
      return false;
  }
}

}  // namespace

bool sfx_synthesize_fallback(SfxSoundId id, int rate, PcmSample& out) {
  out.rate = rate;
  SynthCtx ctx{rate, 0x9E3779B9u ^ (uint32_t(id) * 2654435761u), out};
  return synth_wind_and_tires(id, ctx) || synth_powertrain_and_chassis(id, ctx) || synth_impacts_and_exhaust(id, ctx) ||
         synth_ui_and_other_cars(id, ctx);
}

uint8_t sfx_one_shot_priority(SfxSoundId id) {
  switch (id) {
    case SfxSoundId::kCountdown321:
    case SfxSoundId::kUiCountdownGo:
    case SfxSoundId::kUiCountdownTick:
    case SfxSoundId::kUiRaceFinish:
    case SfxSoundId::kUiLap:
    case SfxSoundId::kUiWristbandUnlock:
    case SfxSoundId::kUiRankUp:
    case SfxSoundId::kAchievementReward:
    case SfxSoundId::kRewindTapeStart:
    case SfxSoundId::kRewindTapeStop:
      return 100;
    case SfxSoundId::kImpactLfe:
    case SfxSoundId::kBackfireLfe:
    case SfxSoundId::kImpact3d:
    case SfxSoundId::kImpactCarOnCar:
    case SfxSoundId::kImpactDirt:
    case SfxSoundId::kImpactMetal:
    case SfxSoundId::kImpactWood:
    case SfxSoundId::kGlassShatter:
    case SfxSoundId::kGlassSideWindow:
    case SfxSoundId::kGlassRearWindow:
    case SfxSoundId::kGlassTaillight:
    case SfxSoundId::kGlassLexan:
    case SfxSoundId::kCarLandingHeavy:
    case SfxSoundId::kCarLandingLight:
    case SfxSoundId::kCarLandingDirt:
    case SfxSoundId::kUiAccept:
    case SfxSoundId::kUiCancel:
    case SfxSoundId::kUiError:
    case SfxSoundId::kUiMenuOpen:
    case SfxSoundId::kUiCheckpoint:
    case SfxSoundId::kUiSkillAward:
    case SfxSoundId::kUiSkillMulti:
    case SfxSoundId::kUiSkillBank:
    case SfxSoundId::kUiSkillBreak:
    case SfxSoundId::kUiSpeedCamera:
    case SfxSoundId::kUiPhotoShutter:
    case SfxSoundId::kUiPurchase:
    case SfxSoundId::kUiCarAdded:
    case SfxSoundId::kUiH2hGo:
    case SfxSoundId::kUiH2hLoss:
    case SfxSoundId::kSignSmash:
      return 80;
    case SfxSoundId::kSurfaceHardToHard:
    case SfxSoundId::kSurfaceDirtToHard:
    case SfxSoundId::kSurfaceLeavesOn:
    case SfxSoundId::kSurfaceLeavesOff:
    case SfxSoundId::kBurblePop0:
    case SfxSoundId::kBurblePop1:
    case SfxSoundId::kBurblePop2:
    case SfxSoundId::kBurblePop3:
    case SfxSoundId::kBurblePop4:
    case SfxSoundId::kBurblePop5:
    case SfxSoundId::kBurblePop6:
    case SfxSoundId::kBurblePop7:
    case SfxSoundId::kBurblePop8:
    case SfxSoundId::kBurblePop9:
    case SfxSoundId::kBurblePop10:
    case SfxSoundId::kBurblePop11:
    case SfxSoundId::kUiMove:
      return 20;
    default:
      return 50;
  }
}

SfxSoundId turbo_bov_sound_id(int level_1_to_3, int choice_1_to_5, bool hi) {
  const int lvl = std::clamp(level_1_to_3, 1, 3);
  const int ch = std::clamp(choice_1_to_5, 1, 5);
  static constexpr SfxSoundId kTable[3][5][2] = {
      {{SfxSoundId::kTurboBovLo, SfxSoundId::kTurboBovHi},
       {SfxSoundId::kTurboBovL1C2Lo, SfxSoundId::kTurboBovL1C2Hi},
       {SfxSoundId::kTurboBovL1C3Lo, SfxSoundId::kTurboBovL1C3Hi},
       {SfxSoundId::kTurboBovL1C4Lo, SfxSoundId::kTurboBovL1C4Hi},
       {SfxSoundId::kTurboBovL1C5Lo, SfxSoundId::kTurboBovL1C5Hi}},
      {{SfxSoundId::kTurboBovLoL2, SfxSoundId::kTurboBovHiL2},
       {SfxSoundId::kTurboBovL2C2Lo, SfxSoundId::kTurboBovL2C2Hi},
       {SfxSoundId::kTurboBovL2C3Lo, SfxSoundId::kTurboBovL2C3Hi},
       {SfxSoundId::kTurboBovL2C4Lo, SfxSoundId::kTurboBovL2C4Hi},
       {SfxSoundId::kTurboBovL2C5Lo, SfxSoundId::kTurboBovL2C5Hi}},
      {{SfxSoundId::kTurboBovLoL3, SfxSoundId::kTurboBovHiL3},
       {SfxSoundId::kTurboBovL3C2Lo, SfxSoundId::kTurboBovL3C2Hi},
       {SfxSoundId::kTurboBovL3C3Lo, SfxSoundId::kTurboBovL3C3Hi},
       {SfxSoundId::kTurboBovL3C4Lo, SfxSoundId::kTurboBovL3C4Hi},
       {SfxSoundId::kTurboBovL3C5Lo, SfxSoundId::kTurboBovL3C5Hi}},
  };
  return kTable[lvl - 1][ch - 1][hi ? 1 : 0];
}

SfxSoundId smash_material_sound_id(SmashMaterial mat, uint8_t surface_hint) {
  SmashMaterial effective = mat;
  if (effective == SmashMaterial::kDefault) {
    if (surface_hint == 2)
      effective = SmashMaterial::kFoliage;
    else if (surface_hint == 3)
      effective = SmashMaterial::kMetal;
    else if (surface_hint == 4)
      effective = SmashMaterial::kWood;
  }
  switch (effective) {
    case SmashMaterial::kWood:
      return SfxSoundId::kBreakWood;
    case SmashMaterial::kMetal:
      return SfxSoundId::kBreakMetal;
    case SmashMaterial::kGlass:
      return SfxSoundId::kBreakGlass;
    case SmashMaterial::kPlastic:
      return SfxSoundId::kBreakPlastic;
    case SmashMaterial::kFoliage:
      return SfxSoundId::kBreakFoliage;
    case SmashMaterial::kStone:
      return SfxSoundId::kBreakStone;
    case SmashMaterial::kFence:
      return SfxSoundId::kBreakFence;
    case SmashMaterial::kDefault:
    case SmashMaterial::kCount:
    default:
      return SfxSoundId::kBreakProp;
  }
}

}  // namespace audio
