// Runtime ISA feature detection (x86-64 AVX2/FMA/BMI1/F16C and ARM64 NEON/FP16)
// plus global toggle for hand-written assembly kernels (for checkasm-style A/B
// verification and benchmarking).
#pragma once

#include <atomic>
#include <cstdint>

#if defined(_MSC_VER) && (defined(_M_X64) || defined(_M_IX86))
#include <immintrin.h>
#include <intrin.h>
#endif

namespace fh1 {

inline bool detect_x64_avx2_fma_bmi1_f16c() noexcept {
#if defined(_MSC_VER) && defined(_M_X64)
  int cpu_info[4] = {0, 0, 0, 0};
  __cpuid(cpu_info, 0);
  const int max_leaf = cpu_info[0];
  if (max_leaf < 7) return false;

  __cpuid(cpu_info, 1);
  const uint32_t ecx1 = static_cast<uint32_t>(cpu_info[2]);
  const bool osxsave = (ecx1 & (1u << 27)) != 0u;
  const bool avx = (ecx1 & (1u << 28)) != 0u;
  const bool fma = (ecx1 & (1u << 12)) != 0u;
  const bool f16c = (ecx1 & (1u << 29)) != 0u;
  if (!osxsave || !avx || !fma || !f16c) return false;

  // Verify OS saves both XMM (bit 1) and YMM (bit 2) state on context switch.
  const uint64_t xcr0 = _xgetbv(0);
  if ((xcr0 & 0x6ull) != 0x6ull) return false;

  __cpuidex(cpu_info, 7, 0);
  const uint32_t ebx7 = static_cast<uint32_t>(cpu_info[1]);
  const bool bmi1 = (ebx7 & (1u << 3)) != 0u;
  const bool avx2 = (ebx7 & (1u << 5)) != 0u;
  return avx2 && bmi1;
#else
  return false;
#endif
}

inline bool cpu_has_x64_avx2_kernels() noexcept {
  static const bool supported = detect_x64_avx2_fma_bmi1_f16c();
  return supported;
}

inline bool cpu_has_arm64_neon_kernels() noexcept {
#if defined(__aarch64__) || defined(_M_ARM64)
  // NEON (AdvSIMD), FMA, and IEEE-754 FP16 conversion (fcvtn/fcvtn2) are mandatory
  // on Apple Silicon (M1-M4) and ARMv8.0+ AArch64 targets.
  return true;
#else
  return false;
#endif
}

inline std::atomic<bool>& asm_kernels_toggle() noexcept {
  static std::atomic<bool> enabled{true};
  return enabled;
}

inline bool use_x64_asm_kernels() noexcept {
#if defined(SHIFT_HAVE_X64_ASM)
  return asm_kernels_toggle().load(std::memory_order_relaxed) && cpu_has_x64_avx2_kernels();
#else
  return false;
#endif
}

inline bool use_arm64_asm_kernels() noexcept {
#if defined(SHIFT_HAVE_ARM64_ASM)
  return asm_kernels_toggle().load(std::memory_order_relaxed) && cpu_has_arm64_neon_kernels();
#else
  return false;
#endif
}

inline bool use_asm_kernels() noexcept {
  return use_x64_asm_kernels() || use_arm64_asm_kernels();
}

inline void set_asm_kernels_enabled(bool enabled) noexcept {
  asm_kernels_toggle().store(enabled, std::memory_order_relaxed);
}

inline void set_x64_asm_kernels_enabled(bool enabled) noexcept {
  set_asm_kernels_enabled(enabled);
}

}  // namespace fh1
