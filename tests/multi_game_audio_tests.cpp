// Synthetic unit tests for LiveMultiTitleMixer (FH2-17, FH2-18, FM3-23, FM3-24).
// 100% synthetic — zero retail disc files, zero SDL/Vulkan dependencies.
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "audio/live_multi_title_mixer.h"
#include "audio/multi_title_audio.h"

namespace {

constexpr double kTwoPi = 6.283185307179586476925286766559;

int g_failures = 0;

void check(bool cond, const char* expr, int line) {
  if (!cond) {
    std::fprintf(stderr, "FAIL line %d: %s\n", line, expr);
    ++g_failures;
  }
}

#define CHECK(expr) check(static_cast<bool>(expr), #expr, __LINE__)

struct BlockMetrics {
  float peak = 0.0f;
  float rms = 0.0f;
  bool all_finite = true;
};

BlockMetrics analyze_stereo(const std::vector<float>& pcm) {
  BlockMetrics m{};
  double sum_sq = 0.0;
  for (float s : pcm) {
    if (!std::isfinite(s)) {
      m.all_finite = false;
      continue;
    }
    const float a = std::fabs(s);
    if (a > m.peak) m.peak = a;
    sum_sq += static_cast<double>(s) * static_cast<double>(s);
  }
  if (!pcm.empty()) {
    m.rms = static_cast<float>(std::sqrt(sum_sq / static_cast<double>(pcm.size())));
  }
  return m;
}

std::shared_ptr<const std::vector<float>> make_stereo_sine(int sample_rate,
                                                           size_t frames,
                                                           double freq_l_hz,
                                                           double freq_r_hz,
                                                           float amp) {
  auto buf = std::make_shared<std::vector<float>>(frames * 2u, 0.0f);
  for (size_t i = 0; i < frames; ++i) {
    const double t = static_cast<double>(i) / static_cast<double>(sample_rate);
    (*buf)[i * 2u] = amp * static_cast<float>(std::sin(kTwoPi * freq_l_hz * t));
    (*buf)[i * 2u + 1u] = amp * static_cast<float>(std::sin(kTwoPi * freq_r_hz * t));
  }
  return buf;
}

void test_driving_states_and_limiter() {
  for (const char* game_id : {"fh2", "fm3"}) {
    audio::LiveMultiTitleMixer mixer;
    const auto profile = audio::audio_profile_for_game(game_id);
    mixer.configure(profile, 48000);
    if (std::string(game_id) == "fm3") {
      CHECK(mixer.fev_version() == audio::LiveMultiTitleMixer::kFevVersionFm3);
    } else {
      CHECK(mixer.fev_version() == audio::LiveMultiTitleMixer::kFevVersionFh2);
    }

    constexpr size_t kFrames = 4800;  // 100 ms blocks
    std::vector<float> buf(kFrames * 2u, 0.0f);

    // 1. Idle
    audio::LiveAudioTelemetry tel{};
    tel.rpm = 900.0;
    tel.redline_rpm = 7500.0;
    tel.throttle = 0.0;
    tel.speed_mps = 0.0;
    tel.gear = 1;
    mixer.set_telemetry(tel);
    mixer.render_interleaved_f32(buf.data(), kFrames);
    const auto idle_m = analyze_stereo(buf);
    CHECK(idle_m.all_finite);
    CHECK(idle_m.peak <= 0.99f);
    CHECK(idle_m.rms > 0.01f);

    // 2. WOT acceleration + active aero
    tel.rpm = 6200.0;
    tel.throttle = 1.0;
    tel.speed_mps = 55.0;
    tel.gear = 3;
    tel.active_aero = 0.85f;
    mixer.set_telemetry(tel);
    mixer.render_interleaved_f32(buf.data(), kFrames);
    const auto wot_m = analyze_stereo(buf);
    CHECK(wot_m.all_finite);
    CHECK(wot_m.peak <= 0.99f);
    CHECK(wot_m.rms > 0.05f);
    CHECK(wot_m.rms > idle_m.rms);

    // 3. Gearshift pop
    mixer.trigger_gearshift_pop();
    mixer.render_interleaved_f32(buf.data(), kFrames);
    const auto pop_m = analyze_stereo(buf);
    CHECK(pop_m.all_finite);
    CHECK(pop_m.peak <= 0.99f);
    CHECK(pop_m.rms > 0.01f);

    // 4. Tyre slip (asphalt + curb)
    tel.slip_mag = 0.95;
    tel.speed_mps = 32.0;
    tel.surface = 0;
    mixer.set_telemetry(tel);
    mixer.render_interleaved_f32(buf.data(), kFrames);
    const auto slip_asphalt_m = analyze_stereo(buf);
    CHECK(slip_asphalt_m.all_finite);
    CHECK(slip_asphalt_m.peak <= 0.99f);
    CHECK(slip_asphalt_m.rms > 0.01f);

    tel.surface = 3;  // curb rumble
    mixer.set_telemetry(tel);
    mixer.render_interleaved_f32(buf.data(), kFrames);
    const auto slip_curb_m = analyze_stereo(buf);
    CHECK(slip_curb_m.all_finite);
    CHECK(slip_curb_m.peak <= 0.99f);
    CHECK(slip_curb_m.rms > 0.01f);

    // 5. Collision thud + master overdrive limiter check (peak must never exceed 0.98)
    mixer.set_master_volume(2.0f);
    tel.rpm = 7450.0;  // near redline limiter
    tel.collision_impulse = 1.25;
    mixer.set_telemetry(tel);
    mixer.trigger_collision_thud(1.3f);
    mixer.render_interleaved_f32(buf.data(), kFrames);
    const auto col_m = analyze_stereo(buf);
    CHECK(col_m.all_finite);
    CHECK(col_m.peak <= 0.985f);
    CHECK(col_m.rms > 0.05f);

    const auto st = mixer.stats();
    CHECK(st.frames_rendered == kFrames * 6u);
    CHECK(st.peak_abs <= 0.985f);
    CHECK(st.rms > 0.01f);
  }
}

void test_mute_zeroes_output() {
  audio::LiveMultiTitleMixer mixer;
  mixer.configure(audio::audio_profile_for_game("fm3"), 48000);

  auto music = make_stereo_sine(48000, 4800, 440.0, 550.0, 0.7f);
  mixer.set_music_pcm(music, 48000, "Track 1", "FM3 Soundtrack");
  mixer.set_music_volume(0.8f);

  audio::LiveAudioTelemetry tel{};
  tel.rpm = 5500.0;
  tel.throttle = 1.0;
  tel.speed_mps = 40.0;
  mixer.set_telemetry(tel);

  mixer.set_muted(true);
  CHECK(mixer.muted());

  std::vector<float> buf(2048u * 2u, 1.0f);
  mixer.render_interleaved_f32(buf.data(), 2048u);
  const auto muted_m = analyze_stereo(buf);
  CHECK(muted_m.all_finite);
  CHECK(muted_m.peak == 0.0f);
  CHECK(muted_m.rms == 0.0f);
  const auto st = mixer.stats();
  CHECK(st.peak_abs == 0.0f);
  CHECK(st.rms == 0.0f);
  CHECK(!st.music_playing);

  mixer.set_muted(false);
  CHECK(!mixer.muted());
  mixer.render_interleaved_f32(buf.data(), 2048u);
  const auto unmuted_m = analyze_stereo(buf);
  CHECK(unmuted_m.all_finite);
  CHECK(unmuted_m.rms > 0.05f);
  CHECK(unmuted_m.peak <= 0.985f);
}

void test_music_resampling_and_vo_ducking() {
  audio::LiveMultiTitleMixer mixer;
  mixer.configure(audio::audio_profile_for_game("fh2"), 48000);
  mixer.set_master_volume(1.0f);
  mixer.set_music_volume(0.80f);

  // Engine off (rpm == 0) so we cleanly isolate resampled music & VO ducking envelope.
  audio::LiveAudioTelemetry tel{};
  tel.rpm = 0.0;
  tel.throttle = 0.0;
  tel.speed_mps = 0.0;
  mixer.set_telemetry(tel);

  // Settle engine-off envelope first.
  std::vector<float> settle(4800u * 2u, 0.0f);
  mixer.render_interleaved_f32(settle.data(), 4800u);

  // 44.1 kHz stereo sine wave (440 Hz L, 660 Hz R) resampled to 48 kHz.
  auto music_44k = make_stereo_sine(44100, 44100, 440.0, 660.0, 0.65f);
  mixer.set_music_pcm(music_44k, 44100, "Festival Drive", "Horizon Pulse");
  CHECK(mixer.current_music_title() == "Festival Drive");
  CHECK(mixer.current_music_station() == "Horizon Pulse");

  // Render 100 ms of unducked music at 48 kHz.
  std::vector<float> unducked(4800u * 2u, 0.0f);
  mixer.render_interleaved_f32(unducked.data(), 4800u);
  const auto unducked_m = analyze_stereo(unducked);
  CHECK(unducked_m.all_finite);
  CHECK(unducked_m.peak <= 0.985f);
  CHECK(unducked_m.rms > 0.25f);
  CHECK(mixer.stats().music_playing);

  // Estimate left-channel fundamental via positive-going zero crossings to verify 44.1->48 kHz resampling.
  int crossings = 0;
  for (size_t i = 1; i < 4800u; ++i) {
    if (unducked[(i - 1u) * 2u] <= 0.0f && unducked[i * 2u] > 0.0f) {
      ++crossings;
    }
  }
  // 440 Hz over 0.1 s = ~44 cycles (allow small margin +/- 2 cycles).
  CHECK(crossings >= 42 && crossings <= 46);

  // Trigger VO duck (-8 dB) for 0.30 s with subtitle.
  mixer.trigger_vo_duck(0.30f, "Turn left at the next junction.");
  CHECK(mixer.active_subtitle() == "Turn left at the next junction.");

  // Advance 50 ms so the smooth ducking attack settles, then measure 100 ms while ducked.
  std::vector<float> attack(2400u * 2u, 0.0f);
  mixer.render_interleaved_f32(attack.data(), 2400u);
  CHECK(mixer.active_subtitle() == "Turn left at the next junction.");

  std::vector<float> ducked(4800u * 2u, 0.0f);
  mixer.render_interleaved_f32(ducked.data(), 4800u);
  const auto ducked_m = analyze_stereo(ducked);
  CHECK(ducked_m.all_finite);
  CHECK(ducked_m.rms > 0.05f);
  // -8 dB attenuation => ~0.398x linear amplitude (verify clearly < 0.55x unducked RMS).
  CHECK(ducked_m.rms < unducked_m.rms * 0.55f);

  // Render past VO expiry (250 ms more) + release tail (250 ms), verify subtitle clears & music recovers.
  std::vector<float> release(12000u * 2u, 0.0f);
  mixer.render_interleaved_f32(release.data(), 12000u);
  CHECK(mixer.active_subtitle().empty());

  std::vector<float> recovered(14400u * 2u, 0.0f);
  mixer.render_interleaved_f32(recovered.data(), 14400u);
  const auto rec_m = analyze_stereo(recovered);
  CHECK(rec_m.all_finite);
  CHECK(rec_m.rms > ducked_m.rms * 1.6f);
}

void test_multithread_lock_free_stress() {
  audio::LiveMultiTitleMixer mixer;
  mixer.configure(audio::audio_profile_for_game("fm3"), 48000);
  mixer.set_master_volume(1.0f);
  mixer.set_music_volume(0.6f);

  std::vector<std::shared_ptr<const std::vector<float>>> buffers;
  buffers.push_back(make_stereo_sine(44100, 4410, 330.0, 440.0, 0.5f));
  buffers.push_back(make_stereo_sine(48000, 4800, 520.0, 620.0, 0.55f));
  buffers.push_back(make_stereo_sine(32000, 3200, 260.0, 390.0, 0.45f));
  buffers.push_back(make_stereo_sine(22050, 2205, 410.0, 510.0, 0.5f));
  const int rates[4] = {44100, 48000, 32000, 22050};

  constexpr int kRenderBlocks = 200;
  constexpr size_t kBlockFrames = 256;
  std::atomic<bool> rt_done{false};
  std::atomic<int> bad_samples{0};

  std::thread audio_thread([&]() {
    std::vector<float> out(kBlockFrames * 2u, 0.0f);
    for (int i = 0; i < kRenderBlocks; ++i) {
      mixer.render_interleaved_f32(out.data(), kBlockFrames);
      for (float s : out) {
        if (!std::isfinite(s) || std::fabs(s) > 0.99f) {
          bad_samples.fetch_add(1, std::memory_order_relaxed);
        }
      }
      if ((i & 7) == 0) {
        std::this_thread::yield();
      }
    }
    rt_done.store(true, std::memory_order_release);
  });

  int iter = 0;
  while (!rt_done.load(std::memory_order_acquire) || iter < 250) {
    audio::LiveAudioTelemetry tel{};
    tel.rpm = 1200.0 + static_cast<double>((iter * 97) % 6200);
    tel.redline_rpm = 7500.0;
    tel.throttle = static_cast<double>((iter * 13) % 100) / 100.0;
    tel.brake = ((iter % 11) == 0) ? 0.8 : 0.0;
    tel.speed_mps = static_cast<double>((iter * 5) % 85);
    tel.slip_mag = ((iter % 7) == 0) ? 0.85 : 0.05;
    tel.collision_impulse = ((iter % 29) == 0) ? 0.9 : 0.0;
    tel.gear = 1 + (iter % 6);
    tel.surface = static_cast<uint8_t>(iter % 6);
    tel.handbrake = ((iter % 19) == 0);
    tel.active_aero = static_cast<float>((iter % 10)) * 0.1f;
    mixer.set_telemetry(tel);

    if ((iter % 3) == 0) {
      const size_t idx = static_cast<size_t>(iter) % buffers.size();
      mixer.set_music_pcm(buffers[idx], rates[idx], "Track " + std::to_string(idx), "FM3 Soundtrack");
    } else if ((iter % 17) == 0) {
      mixer.set_music_pcm(nullptr, 48000, {}, {});
    }
    if ((iter % 13) == 0) mixer.trigger_gearshift_pop();
    if ((iter % 23) == 0) mixer.trigger_collision_thud(0.8f);
    if ((iter % 31) == 0) mixer.trigger_vo_duck(0.15f, "Approaching apex");
    (void)mixer.stats();
    ++iter;
    if (iter > 4000 && rt_done.load(std::memory_order_acquire)) break;
  }

  audio_thread.join();

  CHECK(bad_samples.load(std::memory_order_relaxed) == 0);
  const auto final_stats = mixer.stats();
  CHECK(final_stats.frames_rendered == static_cast<uint64_t>(kRenderBlocks) * kBlockFrames);
  CHECK(final_stats.peak_abs <= 0.99f);
}

}  // namespace

int main() {
  test_driving_states_and_limiter();
  test_mute_zeroes_output();
  test_music_resampling_and_vo_ducking();
  test_multithread_lock_free_stress();

  if (g_failures == 0) {
    std::printf("multi_game_audio_tests: ALL PASSED\n");
    return 0;
  }
  std::fprintf(stderr, "multi_game_audio_tests: %d FAILURE(S)\n", g_failures);
  return 1;
}
