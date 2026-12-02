// FFmpeg checkasm-style differential correctness + microbenchmark suite for
// all hand-written x86-64 AVX2/FMA/BMI1/F16C MASM kernels:
//   A  : fh1::rasterize_vfont_glyph            (vfont_avx2.asm)
//   B1 : audio::EnvironmentalReverb            (audio_dsp_avx2.asm)
//   B2 : audio::SfxEngine f32 & s16 resampler  (audio_dsp_avx2.asm)
//   C  : drive::MeshGround BVH8 raycast/sphere (bvh8_avx2.asm)
//   D1 : cars::composite_livery                (livery_avx2.asm)
//   D2 : world::skin_spectator_mesh_vertices +
//        world::pack_spectator_world_verts     (spectator_skin_avx2.asm)

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "audio/sfx_engine.h"
#include "audio/world_acoustics.h"
#include "cars/livery.h"
#include "drive/mesh_ground.h"
#include "fh1data/cpu_features.h"
#include "fh1data/vfont.h"
#include "world/world_anim.h"

namespace {

using Clock = std::chrono::steady_clock;

int g_failures = 0;

void check(bool cond, const char* msg) {
  if (!cond) {
    std::fprintf(stderr, "FAIL: %s\n", msg);
    ++g_failures;
  }
}

struct XorShift32 {
  uint32_t s = 0x12345678u;
  uint32_t next() {
    uint32_t x = s;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    s = x;
    return x;
  }
  float uf() { return float(next() & 0xFFFFFFu) / float(0x1000000u); }
  float sf() { return uf() * 2.0f - 1.0f; }
};

template <typename Fn>
double bench_ms(int warmup, int iters, Fn&& fn) {
  for (int i = 0; i < warmup; ++i) fn();
  const auto t0 = Clock::now();
  for (int i = 0; i < iters; ++i) fn();
  const auto t1 = Clock::now();
  return std::chrono::duration<double, std::milli>(t1 - t0).count();
}

// =========================================================================
// Kernel A: vfont.cpp Loop-Blinn Glyph Rasterizer
// =========================================================================
void test_and_bench_vfont() {
  // Build a realistic 48-triangle curved vector glyph (mix of solid interior
  // triangles with sign=+1 and quadratic Bezier skirt triangles with sign=-1).
  fh1::VFontGlyph g;
  g.code_point = 'R';
  g.advance = 0.72f;
  XorShift32 rng{0xA001u};
  for (int t = 0; t < 48; ++t) {
    const float cx = 0.10f + 0.75f * rng.uf();
    const float cy = 0.05f + 0.85f * rng.uf();
    const float r = 0.08f + 0.22f * rng.uf();
    const float a0 = rng.uf() * 6.283185f;
    const float sgn = (t % 3 == 0) ? -1.0f : 1.0f;
    const uint16_t base = uint16_t(g.vertices.size());
    for (int k = 0; k < 3; ++k) {
      const float a = a0 + float(k) * 2.094395f + 0.25f * rng.sf();
      fh1::VFontVertex v;
      v.x = cx + std::cos(a) * r;
      v.y = cy + std::sin(a) * r;
      v.u = (k == 0) ? 0.0f : (k == 1 ? 0.5f : 1.0f);
      v.v = (k == 2) ? 1.0f : 0.0f;
      v.sign = sgn;
      g.vertices.push_back(v);
      g.indices.push_back(uint16_t(base + k));
    }
  }

  // Test both non-multiple-of-8 (61x67) and standard (64x64) glyph sizes
  for (const auto& dim : std::array<std::pair<int, int>, 2>{{{61, 67}, {64, 64}}}) {
    std::vector<uint8_t> ref_img, asm_img;
    fh1::set_x64_asm_kernels_enabled(false);
    fh1::rasterize_vfont_glyph(g, float(dim.second) * 0.8f, 4.3f, float(dim.second) - 6.2f, ref_img, dim.first,
                               dim.second);
    fh1::set_x64_asm_kernels_enabled(true);
    fh1::rasterize_vfont_glyph(g, float(dim.second) * 0.8f, 4.3f, float(dim.second) - 6.2f, asm_img, dim.first,
                               dim.second);

    int max_diff = 0;
    int nonzero_px = 0;
    int diff_px = 0;
    for (size_t i = 0; i < ref_img.size(); ++i) {
      if (ref_img[i] > 0) ++nonzero_px;
      const int d = std::abs(int(ref_img[i]) - int(asm_img[i]));
      if (d > max_diff) max_diff = d;
      if (d > 0) ++diff_px;
    }
    check(nonzero_px > 200, "vfont synthetic glyph has non-trivial coverage");
    check(max_diff <= 1, "vfont AVX2 matches scalar C++ within <= 1 LSB");
    check(diff_px * 100 <= int(ref_img.size()) * 2, "vfont AVX2 matches scalar C++ on >= 98% of pixels");
  }

  std::vector<uint8_t> out;
  constexpr int kIters = 600;
  fh1::set_x64_asm_kernels_enabled(false);
  const double scalar_ms = bench_ms(20, kIters, [&]() {
    fh1::rasterize_vfont_glyph(g, 56.0f, 4.0f, 58.0f, out, 64, 64);
  });
  fh1::set_x64_asm_kernels_enabled(true);
  const double asm_ms = bench_ms(20, kIters, [&]() {
    fh1::rasterize_vfont_glyph(g, 56.0f, 4.0f, 58.0f, out, 64, 64);
  });
  std::printf("[A  vfont Loop-Blinn 64x64x48t] scalar=%7.2f ms | asm=%6.2f ms | speedup=%5.2fx\n", scalar_ms, asm_ms,
              scalar_ms / std::max(asm_ms, 1e-6));
}

// =========================================================================
// Kernel B1: EnvironmentalReverb (8-comb 1-YMM AVX2)
// =========================================================================
void test_and_bench_reverb() {
  audio::ReverbTemplate tmpl{};
  tmpl.decay_time_s = 2.4f;
  tmpl.room_level_mb = -400.0f;
  tmpl.reverb_level_mb = 200.0f;
  tmpl.reflections_level_mb = -200.0f;
  tmpl.reflections_delay_s = 0.015f;
  tmpl.reverb_delay_s = 0.025f;
  tmpl.near_wet = 0.85f;
  tmpl.far_wet = 0.65f;
  tmpl.near_dry = 0.90f;
  tmpl.far_dry = 0.50f;
  tmpl.diffusion_pct = 85.0f;
  tmpl.decay_hf_ratio = 0.65f;

  constexpr int kFrames = 480;
  constexpr int kCheckBlocks = 40;
  std::vector<float> input(size_t(kFrames) * 2u);
  XorShift32 rng{0xB101u};
  for (float& s : input) s = rng.sf() * 0.5f;

  // Check both process_wet() and process()
  for (int mode = 0; mode < 2; ++mode) {
    audio::EnvironmentalReverb rev_ref, rev_asm;
    rev_ref.prepare(48000);
    rev_ref.set_parameters(tmpl);
    rev_asm.prepare(48000);
    rev_asm.set_parameters(tmpl);

    float max_err = 0.0f;
    double energy = 0.0;
    std::vector<float> buf_ref(size_t(kFrames) * 2u), buf_asm(size_t(kFrames) * 2u);
    for (int b = 0; b < kCheckBlocks; ++b) {
      if (mode == 0) {
        fh1::set_x64_asm_kernels_enabled(false);
        rev_ref.process_wet(input.data(), buf_ref.data(), kFrames);
        fh1::set_x64_asm_kernels_enabled(true);
        rev_asm.process_wet(input.data(), buf_asm.data(), kFrames);
      } else {
        buf_ref = input;
        buf_asm = input;
        fh1::set_x64_asm_kernels_enabled(false);
        rev_ref.process(buf_ref.data(), kFrames);
        fh1::set_x64_asm_kernels_enabled(true);
        rev_asm.process(buf_asm.data(), kFrames);
      }
      for (size_t i = 0; i < buf_ref.size(); ++i) {
        energy += double(buf_ref[i]) * double(buf_ref[i]);
        max_err = std::max(max_err, std::fabs(buf_ref[i] - buf_asm[i]));
      }
    }
    check(energy > 1.0, "EnvironmentalReverb produces non-trivial audio energy");
    if (max_err > 5e-5f) {
      std::fprintf(stderr, "  reverb mode=%d max_err=%g\n", mode, max_err);
    }
    check(max_err <= 5e-5f, "EnvironmentalReverb AVX2 matches scalar C++ within 5e-5");
  }

  audio::EnvironmentalReverb rev;
  rev.prepare(48000);
  rev.set_parameters(tmpl);
  std::vector<float> out(size_t(kFrames) * 2u);
  constexpr int kBenchBlocks = 2000;
  fh1::set_x64_asm_kernels_enabled(false);
  const double scalar_ms = bench_ms(20, kBenchBlocks, [&]() { rev.process_wet(input.data(), out.data(), kFrames); });
  rev.reset();
  fh1::set_x64_asm_kernels_enabled(true);
  const double asm_ms = bench_ms(20, kBenchBlocks, [&]() { rev.process_wet(input.data(), out.data(), kFrames); });
  std::printf("[B1 EnvironmentalReverb 8-comb ] scalar=%7.2f ms | asm=%6.2f ms | speedup=%5.2fx\n", scalar_ms, asm_ms,
              scalar_ms / std::max(asm_ms, 1e-6));
}

// =========================================================================
// Kernel B2: SfxEngine Voice Resampler (f32 + s16, stereo + mono)
// =========================================================================
void test_and_bench_sfx_resampler() {
  auto make_engine = [](bool compact_s16) {
    auto eng = std::make_unique<audio::SfxEngine>(48000);
    // Load synthetic looping sine+harmonic samples on the core loops used by render()
    const audio::SfxSoundId ids[] = {
        audio::SfxSoundId::kWind,          audio::SfxSoundId::kTireRollOnRoad, audio::SfxSoundId::kTireSkidOnRoad,
        audio::SfxSoundId::kTransWhine,    audio::SfxSoundId::kTransWhineL3,   audio::SfxSoundId::kTurboSpool,
        audio::SfxSoundId::kTurboSpoolL3,  audio::SfxSoundId::kScWhine,        audio::SfxSoundId::kEngineLfeLoop,
        audio::SfxSoundId::kScrapeLoop,
    };
    int k = 1;
    for (auto id : ids) {
      audio::PcmSample s;
      s.rate = 44100;
      s.data.resize(16384);
      const float freq = 110.0f * float(k++);
      for (size_t i = 0; i < s.data.size(); ++i) {
        const float ph = float(i) * (6.2831853f * freq / 44100.0f);
        s.data[i] = 0.45f * std::sin(ph) + 0.25f * std::sin(2.0f * ph);
      }
      if (compact_s16) s.compact_to_s16();
      eng->set_sample(id, std::move(s));
    }
    return eng;
  };

  audio::VehicleAudioState st{};
  st.speed_mph = 115.0f;
  st.top_speed_mph = 180.0f;
  st.rpm = 6200.0f;
  st.redline_rpm = 7500.0f;
  st.idle_rpm = 900.0f;
  st.throttle = 0.85f;
  st.engine_load = 0.80f;
  st.gear = 3;
  st.forced_induction = 1;
  st.trans_level = 3;
  st.turbo_level = 3;
  st.turbo_psi = 18.0f;
  st.turbo_norm_rpm = 0.85f;
  st.scraping = true;
  st.scrape_intensity = 0.5f;
  for (int w = 0; w < 4; ++w) {
    st.wheels[size_t(w)].surface_group = 0;
    st.wheels[size_t(w)].load = 1.0f;
    st.wheels[size_t(w)].wheel_rpm = 1200.0f;
    st.wheels[size_t(w)].slip_combined = 0.55f;
    st.wheels[size_t(w)].slip_ratio = 0.30f;
    st.wheels[size_t(w)].slip_angle = 0.22f;
  }

  constexpr int kFrames = 480;
  for (int fmt = 0; fmt < 2; ++fmt) {
    const bool is_s16 = (fmt == 1);
    auto eng_ref = make_engine(is_s16);
    auto eng_asm = make_engine(is_s16);
    std::array<std::vector<float>, audio::kBuses> b_ref, b_asm;
    std::array<float*, audio::kBuses> p_ref{}, p_asm{};
    for (int b = 0; b < audio::kBuses; ++b) {
      b_ref[size_t(b)].assign(size_t(kFrames) * 2u, 0.0f);
      b_asm[size_t(b)].assign(size_t(kFrames) * 2u, 0.0f);
      p_ref[size_t(b)] = b_ref[size_t(b)].data();
      p_asm[size_t(b)] = b_asm[size_t(b)].data();
    }
    std::vector<float> lfe_ref(kFrames, 0.0f), lfe_asm(kFrames, 0.0f);

    float max_err = 0.0f;
    double energy = 0.0;
    for (int blk = 0; blk < 20; ++blk) {
      for (int b = 0; b < audio::kBuses; ++b) {
        std::fill(b_ref[size_t(b)].begin(), b_ref[size_t(b)].end(), 0.0f);
        std::fill(b_asm[size_t(b)].begin(), b_asm[size_t(b)].end(), 0.0f);
      }
      std::fill(lfe_ref.begin(), lfe_ref.end(), 0.0f);
      std::fill(lfe_asm.begin(), lfe_asm.end(), 0.0f);
      fh1::set_x64_asm_kernels_enabled(false);
      eng_ref->render(st, p_ref.data(), kFrames, nullptr, lfe_ref.data());
      fh1::set_x64_asm_kernels_enabled(true);
      eng_asm->render(st, p_asm.data(), kFrames, nullptr, lfe_asm.data());
      for (int b = 0; b < audio::kBuses; ++b) {
        for (size_t i = 0; i < b_ref[size_t(b)].size(); ++i) {
          energy += double(b_ref[size_t(b)][i]) * double(b_ref[size_t(b)][i]);
          max_err = std::max(max_err, std::fabs(b_ref[size_t(b)][i] - b_asm[size_t(b)][i]));
        }
      }
      for (int i = 0; i < kFrames; ++i) {
        max_err = std::max(max_err, std::fabs(lfe_ref[size_t(i)] - lfe_asm[size_t(i)]));
      }
    }
    check(energy > 0.1, "SfxEngine renders audible loops");
    if (max_err > 5e-3f) {
      std::fprintf(stderr, "  SfxEngine fmt=%s max_err=%g\n", is_s16 ? "s16" : "f32", max_err);
    }
    // 8-sample sub-block parameter smoothing differs from 1-sample smoothing by < 2e-3 during ramp
    check(max_err <= 5e-3f, "SfxEngine AVX2 voice resampler matches scalar C++");

    constexpr int kBenchBlocks = 1500;
    fh1::set_x64_asm_kernels_enabled(false);
    const double scalar_ms = bench_ms(20, kBenchBlocks, [&]() {
      for (int b = 0; b < audio::kBuses; ++b) std::fill(b_ref[size_t(b)].begin(), b_ref[size_t(b)].end(), 0.0f);
      std::fill(lfe_ref.begin(), lfe_ref.end(), 0.0f);
      eng_ref->render(st, p_ref.data(), kFrames, nullptr, lfe_ref.data());
    });
    fh1::set_x64_asm_kernels_enabled(true);
    const double asm_ms = bench_ms(20, kBenchBlocks, [&]() {
      for (int b = 0; b < audio::kBuses; ++b) std::fill(b_asm[size_t(b)].begin(), b_asm[size_t(b)].end(), 0.0f);
      std::fill(lfe_asm.begin(), lfe_asm.end(), 0.0f);
      eng_asm->render(st, p_asm.data(), kFrames, nullptr, lfe_asm.data());
    });
    std::printf("[B2 SfxEngine resampler (%s)  ] scalar=%7.2f ms | asm=%6.2f ms | speedup=%5.2fx\n",
                is_s16 ? "s16" : "f32", scalar_ms, asm_ms, scalar_ms / std::max(asm_ms, 1e-6));
  }
}

// =========================================================================
// Kernel C: MeshGround Division-Free BVH8/TriPacket8 Raycast + Sphere Gather
// =========================================================================
void test_and_bench_bvh8() {
  // Build a realistic 128x128x2 = 32,768-triangle undulating road + kerb mesh
  constexpr int N = 128;
  std::vector<std::array<float, 3>> pos;
  std::vector<float> grip;
  std::vector<uint8_t> surf;
  pos.reserve(size_t(N) * N * 2u * 3u);
  grip.reserve(size_t(N) * N * 2u);
  surf.reserve(size_t(N) * N * 2u);

  auto height_at = [](int x, int z) -> float {
    const float fx = float(x) * 2.5f;
    const float fz = float(z) * 2.5f;
    return 1.8f * std::sin(fx * 0.04f) * std::cos(fz * 0.03f) + 0.35f * std::sin(fx * 0.17f + fz * 0.11f);
  };
  for (int z = 0; z < N; ++z) {
    for (int x = 0; x < N; ++x) {
      const float x0 = float(x) * 2.5f, x1 = float(x + 1) * 2.5f;
      const float z0 = float(z) * 2.5f, z1 = float(z + 1) * 2.5f;
      const std::array<float, 3> p00{x0, height_at(x, z), z0};
      const std::array<float, 3> p10{x1, height_at(x + 1, z), z0};
      const std::array<float, 3> p01{x0, height_at(x, z + 1), z1};
      const std::array<float, 3> p11{x1, height_at(x + 1, z + 1), z1};
      pos.push_back(p00); pos.push_back(p10); pos.push_back(p11);
      pos.push_back(p00); pos.push_back(p11); pos.push_back(p01);
      grip.push_back(1.0f); grip.push_back(0.95f);
      surf.push_back(0); surf.push_back(5);
    }
  }

  drive::MeshGround mg_orig(pos, grip, surf);
  // Also verify serialize_bvh4 -> deserialize_bvh4 builds BVH8 cleanly!
  const auto blob = mg_orig.serialize_bvh4();
  auto mg_deser = drive::MeshGround::deserialize_bvh4(blob);
  check(mg_deser != nullptr, "MeshGround deserialize_bvh4 succeeds with BVH8 rebuild");
  const drive::MeshGround& mg = mg_deser ? *mg_deser : mg_orig;

  // Generate 10,000 mixed wheel, oblique, and miss rays
  struct Ray {
    drive::Vec3 o, d;
    double max_d;
  };
  std::vector<Ray> rays(10000);
  XorShift32 rng{0xC001u};
  for (size_t i = 0; i < rays.size(); ++i) {
    const double ox = -10.0 + double(rng.uf()) * (N * 2.5 + 20.0);
    const double oz = -10.0 + double(rng.uf()) * (N * 2.5 + 20.0);
    const double oy = 8.0 + double(rng.uf()) * 12.0;
    double dx = (i % 4 == 0) ? 0.0 : double(rng.sf()) * 0.6;
    double dy = -1.0;
    double dz = (i % 4 == 0) ? 0.0 : double(rng.sf()) * 0.6;
    const double inv = 1.0 / std::sqrt(dx * dx + dy * dy + dz * dz);
    rays[i] = {{ox, oy, oz}, {dx * inv, dy * inv, dz * inv}, 40.0};
  }

  int hits_ref = 0, hits_asm = 0, mismatches = 0;
  double max_d_err = 0.0, max_n_err = 0.0;
  for (const Ray& r : rays) {
    drive::Hit hr{}, ha{};
    fh1::set_x64_asm_kernels_enabled(false);
    const bool ok_r = mg.raycast(r.o, r.d, r.max_d, hr);
    fh1::set_x64_asm_kernels_enabled(true);
    const bool ok_a = mg.raycast(r.o, r.d, r.max_d, ha);
    if (ok_r) ++hits_ref;
    if (ok_a) ++hits_asm;
    if (ok_r != ok_a) {
      ++mismatches;
    } else if (ok_r) {
      max_d_err = std::max(max_d_err, std::fabs(hr.distance - ha.distance));
      max_n_err = std::max(max_n_err, std::fabs(hr.normal.x - ha.normal.x) + std::fabs(hr.normal.y - ha.normal.y) +
                                          std::fabs(hr.normal.z - ha.normal.z));
      if (std::fabs(hr.distance - ha.distance) > 1e-9) ++mismatches;
    }
  }
  check(hits_ref > 5000 && hits_ref == hits_asm, "BVH8 AVX2 matches BVH4 SSE2 hit count identically");
  check(mismatches == 0, "BVH8 AVX2 has zero raycast mismatches vs BVH4 SSE2");
  check(max_d_err < 1e-11 && max_n_err < 1e-11, "BVH8 AVX2 FP64 refinement is bit-exact within 1e-11");

  // Verify sphere_contacts parity across 200 queries x 16 chassis spheres
  int sphere_mismatches = 0;
  for (int q = 0; q < 200; ++q) {
    const double cx = 20.0 + double(rng.uf()) * (N * 2.5 - 40.0);
    const double cz = 20.0 + double(rng.uf()) * (N * 2.5 - 40.0);
    const drive::Vec3 inside{cx, 1.0, cz};
    drive::SphereQuery sq[16];
    for (int s = 0; s < 16; ++s) {
      sq[s].centre = {cx + double(rng.sf()) * 2.0, 0.2 + double(rng.sf()) * 1.0, cz + double(rng.sf()) * 2.0};
      sq[s].radius = 0.55;
    }
    drive::SphereHit hr[16], ha[16];
    fh1::set_x64_asm_kernels_enabled(false);
    mg.sphere_contacts(inside, sq, 16, hr);
    fh1::set_x64_asm_kernels_enabled(true);
    mg.sphere_contacts(inside, sq, 16, ha);
    for (int s = 0; s < 16; ++s) {
      if (std::fabs(hr[s].depth - ha[s].depth) > 1e-11 || hr[s].triangle != ha[s].triangle) ++sphere_mismatches;
    }
  }
  check(sphere_mismatches == 0, "BVH8 AVX2 sphere_contacts matches BVH4 SSE2 identically");

  // Benchmark 200,000 raycasts (20 passes x 10,000 rays)
  volatile double sink = 0.0;
  fh1::set_x64_asm_kernels_enabled(false);
  const double sse2_ms = bench_ms(2, 20, [&]() {
    double acc = 0.0;
    for (const Ray& r : rays) {
      drive::Hit h{};
      if (mg.raycast(r.o, r.d, r.max_d, h)) acc += h.distance;
    }
    sink += acc;
  });
  fh1::set_x64_asm_kernels_enabled(true);
  const double avx2_ms = bench_ms(2, 20, [&]() {
    double acc = 0.0;
    for (const Ray& r : rays) {
      drive::Hit h{};
      if (mg.raycast(r.o, r.d, r.max_d, h)) acc += h.distance;
    }
    sink += acc;
  });
  (void)sink;
#if defined(SHIFT_HAVE_ARM64_ASM)
  std::printf("[C  MeshGround 200k raycasts   ] NEON-4=%7.2f ms | NEON-8=%6.2f ms | speedup=%5.2fx\n", sse2_ms, avx2_ms,
              sse2_ms / std::max(avx2_ms, 1e-6));
#else
  std::printf("[C  MeshGround 200k raycasts   ] SSE2-4=%7.2f ms | AVX2-8=%6.2f ms | speedup=%5.2fx\n", sse2_ms, avx2_ms,
              sse2_ms / std::max(avx2_ms, 1e-6));
#endif
}

// =========================================================================
// Kernel D1: Livery Triangle Rasterizer + Porter-Duff Compositor
// =========================================================================
void test_and_bench_livery() {
  cars::LiveryDocument doc;
  const char* shapes[] = {"@rect", "@circle", "@star", "@triangle", "@stripe"};
  const cars::LiveryPlaneKind planes[] = {
      cars::LiveryPlaneKind::kFullAtlas, cars::LiveryPlaneKind::kTop,  cars::LiveryPlaneKind::kLeft,
      cars::LiveryPlaneKind::kRight,     cars::LiveryPlaneKind::kFront, cars::LiveryPlaneKind::kRear,
  };
  XorShift32 rng{0xD101u};
  for (int i = 0; i < 24; ++i) {
    cars::VinylLayer l;
    l.shape_path = shapes[i % 5];
    l.plane = planes[i % 6];
    l.x = 0.15f + 0.70f * rng.uf();
    l.y = 0.15f + 0.70f * rng.uf();
    l.scale_x = 0.18f + 0.35f * rng.uf();
    l.scale_y = 0.18f + 0.35f * rng.uf();
    l.rot_deg = rng.sf() * 180.0f;
    l.skew = rng.sf() * 0.25f;
    l.alpha = (i % 4 == 0) ? 0.65f : 1.0f;
    l.is_mask = (i == 11 || i == 21);
    l.rgb = (rng.next() & 0x00FFFFFFu) | 0x202020u;
    doc.layers.push_back(l);
  }

  // Build synthetic 6-plane LiveryMaskSet (mix of size-matched and non-power-of-two masks)
  cars::LiveryMaskSet masks;
  const char* pnames[] = {"top", "left", "right", "front", "back", "wing"};
  for (int p = 0; p < 6; ++p) {
    cars::LiveryPlaneMask m;
    m.plane_name = pnames[p];
    m.width = (p % 2 == 0) ? 512u : 384u;
    m.height = (p % 2 == 0) ? 512u : 384u;
    m.alpha.resize(size_t(m.width) * m.height);
    for (uint32_t y = 0; y < m.height; ++y) {
      for (uint32_t x = 0; x < m.width; ++x) {
        const float dx = (float(x) / float(m.width)) - 0.5f;
        const float dy = (float(y) / float(m.height)) - 0.5f;
        m.alpha[size_t(y) * m.width + x] = (dx * dx + dy * dy < 0.22f) ? 255u : ((x + y) & 1u ? 180u : 0u);
      }
    }
    masks.planes.push_back(std::move(m));
  }

  // Differential check at odd size (513x513) and standard (1024x1024)
  for (uint32_t sz : {513u, 1024u}) {
    std::vector<uint8_t> ref_rgba, asm_rgba;
    fh1::set_x64_asm_kernels_enabled(false);
    check(cars::composite_livery(doc, nullptr, nullptr, ref_rgba, sz, &masks), "composite_livery scalar ok");
    fh1::set_x64_asm_kernels_enabled(true);
    check(cars::composite_livery(doc, nullptr, nullptr, asm_rgba, sz, &masks), "composite_livery asm ok");
    int max_diff = 0;
    int big_diff = 0;
    int painted = 0;
    for (size_t i = 0; i < ref_rgba.size(); ++i) {
      if (ref_rgba[i] > 0) ++painted;
      const int d = std::abs(int(ref_rgba[i]) - int(asm_rgba[i]));
      if (d > max_diff) max_diff = d;
      if (d > 2) ++big_diff;
    }
    check(painted > 10000, "livery composite paints substantial area");
    if (big_diff > 0) {
      std::fprintf(stderr, "  livery sz=%u max_diff=%d big_diff=%d\n", sz, max_diff, big_diff);
    }
    // Allow tiny <= 2 LSB edge-rounding difference on < 0.1% of pixels (lround vs round-to-even + vrcpps)
    check(big_diff * 1000 <= int(ref_rgba.size()), "livery AVX2 matches scalar C++ on >= 99.9% of bytes");
  }

  std::vector<uint8_t> out;
  constexpr int kIters = 10;
  fh1::set_x64_asm_kernels_enabled(false);
  const double scalar_ms = bench_ms(2, kIters, [&]() {
    cars::composite_livery(doc, nullptr, nullptr, out, 1024u, &masks);
  });
  fh1::set_x64_asm_kernels_enabled(true);
  const double asm_ms = bench_ms(2, kIters, [&]() {
    cars::composite_livery(doc, nullptr, nullptr, out, 1024u, &masks);
  });
  std::printf("[D1 Livery 1024x1024 24-layer  ] scalar=%7.2f ms | asm=%6.2f ms | speedup=%5.2fx\n", scalar_ms, asm_ms,
              scalar_ms / std::max(asm_ms, 1e-6));
}

// =========================================================================
// Kernel D2: Spectator 2-Bone LBS Skinning + F16C WorldVertex Packer
// =========================================================================
void test_and_bench_spectator() {
  // Build a realistic 384-vertex 19-bone rigged spectator mesh (75% rigid 1-bone, 25% 2-bone joints)
  world::SpectatorMeshLod mesh;
  mesh.min_y = -0.05f;
  mesh.has_stand_skeleton = true;
  mesh.vertices.resize(384);
  XorShift32 rng{0xD201u};
  for (size_t i = 0; i < mesh.vertices.size(); ++i) {
    auto& v = mesh.vertices[i];
    v.pos = {rng.sf() * 0.35f, -0.05f + rng.uf() * 1.82f, rng.sf() * 0.25f};
    float nx = rng.sf(), ny = rng.sf(), nz = rng.sf();
    const float il = 1.0f / std::max(1e-4f, std::sqrt(nx * nx + ny * ny + nz * nz));
    v.normal = {nx * il, ny * il, nz * il};
    v.uv = {rng.uf(), rng.uf()};
    v.bone0 = uint8_t(i % 19u);
    if (i % 4u == 0u) {
      v.bone1 = uint8_t((i + 3u) % 19u);
      v.weight0 = uint8_t(120 + (i % 80u));
      v.weight1 = uint8_t(255u - v.weight0);
    } else {
      v.bone1 = v.bone0;
      v.weight0 = 255u;
      v.weight1 = 0u;
    }
  }

  world::SpectatorSkinBone bones[19]{};
  for (int b = 0; b < 19; ++b) {
    const float a = float(b) * 0.23f;
    const float c = std::cos(a), s = std::sin(a);
    bones[b].r[0][0] = c;  bones[b].r[0][1] = 0.0f; bones[b].r[0][2] = s;
    bones[b].r[1][0] = 0.0f; bones[b].r[1][1] = 1.0f; bones[b].r[1][2] = 0.0f;
    bones[b].r[2][0] = -s; bones[b].r[2][1] = 0.0f; bones[b].r[2][2] = c;
    bones[b].t[0] = rng.sf() * 0.2f;
    bones[b].t[1] = rng.sf() * 0.2f;
    bones[b].t[2] = rng.sf() * 0.2f;
  }

  const std::array<float, 2> diff_off{0.25f, 0.50f};
  const std::array<float, 2> lm_off{0.75f, 0.875f};
  const std::array<float, 3> tint_dark{185.0f, 180.0f, 175.0f};
  const std::array<float, 3> tint_light{250.0f, 245.0f, 240.0f};
  const float cyaw = std::cos(0.73f), syaw = std::sin(0.73f);

  std::vector<world::SpectatorVertex> ref_v(mesh.vertices.size()), asm_v(mesh.vertices.size());
  fh1::set_x64_asm_kernels_enabled(false);
  world::skin_spectator_mesh_vertices(mesh, bones, 19, 1234.5f, 42.25f, -987.75f, 1.03f, cyaw, syaw, diff_off, lm_off,
                                      0.125f, 1.0f / 256.0f, tint_dark, tint_light, ref_v.data());
  fh1::set_x64_asm_kernels_enabled(true);
  world::skin_spectator_mesh_vertices(mesh, bones, 19, 1234.5f, 42.25f, -987.75f, 1.03f, cyaw, syaw, diff_off, lm_off,
                                      0.125f, 1.0f / 256.0f, tint_dark, tint_light, asm_v.data());

  float max_p = 0.0f, max_n = 0.0f, max_uv = 0.0f;
  int max_c = 0;
  for (size_t i = 0; i < ref_v.size(); ++i) {
    for (int k = 0; k < 3; ++k) {
      max_p = std::max(max_p, std::fabs(ref_v[i].pos[k] - asm_v[i].pos[k]));
      max_n = std::max(max_n, std::fabs(ref_v[i].normal[k] - asm_v[i].normal[k]));
    }
    for (int k = 0; k < 2; ++k) {
      max_uv = std::max(max_uv, std::fabs(ref_v[i].uv[k] - asm_v[i].uv[k]));
      max_uv = std::max(max_uv, std::fabs(ref_v[i].uv2[k] - asm_v[i].uv2[k]));
    }
    for (int k = 0; k < 4; ++k) {
      max_c = std::max(max_c, std::abs(int(ref_v[i].rgba[k]) - int(asm_v[i].rgba[k])));
    }
  }
  if (max_p > 5e-4f || max_n > 5e-4f || max_uv > 1e-5f || max_c > 1) {
    std::fprintf(stderr, "  spectator skin diff: pos=%g nrm=%g uv=%g col=%d\n", max_p, max_n, max_uv, max_c);
  }
  check(max_p <= 5e-4f && max_n <= 5e-4f && max_uv <= 1e-5f && max_c <= 1,
        "Spectator 2-bone LBS AVX2 matches scalar C++");

  // Test pack_spectator_world_verts (44 B -> 48 B with FP64 origin sub + F16C uv2)
  struct PackedWv {
    float pos[3];
    int8_t nrm[4];
    float uv0[2], uv1[2];
    uint8_t col[4];
    int16_t cen[4];
    uint16_t uv2[2];
  };
  static_assert(sizeof(PackedWv) == 48);
  constexpr uint32_t kPackN = 387;  // non-multiple of 4 to test tail!
  std::vector<world::SpectatorVertex> pack_src(kPackN);
  for (uint32_t i = 0; i < kPackN; ++i) pack_src[i] = ref_v[i % ref_v.size()];
  std::vector<PackedWv> wv_ref(kPackN), wv_asm(kPackN);
  fh1::set_x64_asm_kernels_enabled(false);
  world::pack_spectator_world_verts(pack_src.data(), wv_ref.data(), kPackN, 1200.25, -990.5);
  fh1::set_x64_asm_kernels_enabled(true);
  world::pack_spectator_world_verts(pack_src.data(), wv_asm.data(), kPackN, 1200.25, -990.5);

  int pack_bad = 0;
  for (uint32_t i = 0; i < kPackN; ++i) {
    for (int k = 0; k < 3; ++k) {
      if (std::fabs(wv_ref[i].pos[k] - wv_asm[i].pos[k]) > 1e-5f) ++pack_bad;
      if (std::abs(int(wv_ref[i].nrm[k]) - int(wv_asm[i].nrm[k])) > 1) ++pack_bad;
    }
    if (wv_ref[i].nrm[3] != 0 || wv_asm[i].nrm[3] != 0) ++pack_bad;
    if (std::memcmp(wv_ref[i].uv0, wv_asm[i].uv0, 8) != 0) ++pack_bad;
    if (std::memcmp(wv_ref[i].col, wv_asm[i].col, 4) != 0) ++pack_bad;
    for (int k = 0; k < 2; ++k) {
      if (std::abs(int(wv_ref[i].uv2[k]) - int(wv_asm[i].uv2[k])) > 1) ++pack_bad;
    }
  }
  check(pack_bad == 0, "pack_spectator_world_verts AVX2+F16C matches scalar C++");

  // Benchmark: 60 spectators x 384 verts x 100 frames (= 2.3M skinned verts)
  constexpr int kSkinCalls = 6000;
  fh1::set_x64_asm_kernels_enabled(false);
  const double skin_scalar_ms = bench_ms(50, kSkinCalls, [&]() {
    world::skin_spectator_mesh_vertices(mesh, bones, 19, 1234.5f, 42.25f, -987.75f, 1.03f, cyaw, syaw, diff_off, lm_off,
                                        0.125f, 1.0f / 256.0f, tint_dark, tint_light, ref_v.data());
  });
  fh1::set_x64_asm_kernels_enabled(true);
  const double skin_asm_ms = bench_ms(50, kSkinCalls, [&]() {
    world::skin_spectator_mesh_vertices(mesh, bones, 19, 1234.5f, 42.25f, -987.75f, 1.03f, cyaw, syaw, diff_off, lm_off,
                                        0.125f, 1.0f / 256.0f, tint_dark, tint_light, asm_v.data());
  });
  std::printf("[D2a Spectator 2-bone LBS 2.3Mv] scalar=%7.2f ms | asm=%6.2f ms | speedup=%5.2fx\n", skin_scalar_ms,
              skin_asm_ms, skin_scalar_ms / std::max(skin_asm_ms, 1e-6));

  // Benchmark: packing 60,000 spectator verts x 100 frames (= 6M WorldVertex packs)
  std::vector<world::SpectatorVertex> big_src(60000);
  for (size_t i = 0; i < big_src.size(); ++i) big_src[i] = ref_v[i % ref_v.size()];
  std::vector<PackedWv> big_dst(60000);
  fh1::set_x64_asm_kernels_enabled(false);
  const double pack_scalar_ms = bench_ms(5, 100, [&]() {
    world::pack_spectator_world_verts(big_src.data(), big_dst.data(), 60000u, 1200.25, -990.5);
  });
  fh1::set_x64_asm_kernels_enabled(true);
  const double pack_asm_ms = bench_ms(5, 100, [&]() {
    world::pack_spectator_world_verts(big_src.data(), big_dst.data(), 60000u, 1200.25, -990.5);
  });
  std::printf("[D2b Spectator WorldVert 6M pk ] scalar=%7.2f ms | asm=%6.2f ms | speedup=%5.2fx\n", pack_scalar_ms,
              pack_asm_ms, pack_scalar_ms / std::max(pack_asm_ms, 1e-6));
}

}  // namespace

int main() {
#if defined(SHIFT_HAVE_X64_ASM)
  std::printf("CPU x86-64 AVX2+FMA+BMI1+F16C support: %s\n", fh1::cpu_has_x64_avx2_kernels() ? "YES" : "NO");
  std::printf("SHIFT_HAVE_X64_ASM: ENABLED\n");
#elif defined(SHIFT_HAVE_ARM64_ASM)
  std::printf("CPU ARM64 NEON+FMA+FP16 support: %s\n", fh1::cpu_has_arm64_neon_kernels() ? "YES" : "NO");
  std::printf("SHIFT_HAVE_ARM64_ASM: ENABLED\n");
#else
  std::printf("Hand-written ASM kernels: DISABLED (portable C++ fallback)\n");
#endif

  test_and_bench_vfont();
  test_and_bench_reverb();
  test_and_bench_sfx_resampler();
  test_and_bench_bvh8();
  test_and_bench_livery();
  test_and_bench_spectator();

  // Restore default enabled state
  fh1::set_x64_asm_kernels_enabled(true);

  if (g_failures > 0) {
    std::fprintf(stderr, "asm_kernels_tests: %d failure(s)\n", g_failures);
    return 1;
  }
  std::printf("asm_kernels_tests: ALL CHECKS PASSED\n");
  return 0;
}
