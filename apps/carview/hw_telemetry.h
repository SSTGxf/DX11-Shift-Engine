// Cross-platform throttled (2 Hz) hardware utilization sampler for the F3
// telemetry overlay: system & process CPU %, GPU utilization % (macOS IOKit
// IOAccelerator on Apple Silicon/Intel, GPU duty-cycle fallback elsewhere),
// process RSS, system RAM / swap usage, and memory-pressure / thermal status.
#pragma once

#include <cstdint>
#include <future>
#include <string>

namespace carview {

struct HwTelemetrySnapshot {
  bool valid = false;
  double sys_cpu_pct = -1.0;     // 0..100 total system CPU usage
  double proc_cpu_pct = -1.0;    // 0..100 process share of total CPU capacity
  double gpu_util_pct = -1.0;    // 0..100 hardware GPU utilization (or duty cycle)
  bool gpu_util_hardware = false;
  double proc_rss_mib = 0.0;
  double sys_ram_used_gib = 0.0;
  double sys_ram_total_gib = 0.0;
  double swap_used_gib = 0.0;
  std::string pressure_badge;    // empty when nominal; e.g. "MEM WARN", "MEM CRIT", "THERM"
};

class HwTelemetrySampler {
 public:
  HwTelemetrySampler() = default;
  ~HwTelemetrySampler();
  HwTelemetrySampler(const HwTelemetrySampler&) = delete;
  HwTelemetrySampler& operator=(const HwTelemetrySampler&) = delete;

  // Polls OS counters asynchronously at most once per `interval_sec` (default 0.5 s = 2 Hz),
  // so main-thread callers never stall on macOS IOKit/Mach or Windows/Linux OS queries.
  // `gpu_ms` and `frame_ms` supply a duty-cycle fallback when hardware GPU % is unavailable.
  const HwTelemetrySnapshot& sample(double now_sec, double gpu_ms, double frame_ms, double interval_sec = 0.5);

 private:
  struct PollResult {
    HwTelemetrySnapshot snapshot{};
    double now_sec = 0.0;
    uint64_t cur_sys_active = 0;
    uint64_t cur_sys_total = 0;
    bool have_sys_cpu = false;
    double cur_proc_cpu_sec = 0.0;
    bool have_proc_cpu = false;
  };
  static PollResult poll_raw(double now_sec, double gpu_ms, double frame_ms, bool have_prev, double prev_wall_sec,
                             uint64_t prev_sys_active, uint64_t prev_sys_total, double prev_proc_cpu_sec,
                             uint32_t logical_cpus);

  HwTelemetrySnapshot cached_{};
  double last_poll_sec_ = -1e9;
  bool have_prev_ = false;
  double prev_wall_sec_ = 0.0;
  uint64_t prev_sys_active_ = 0;
  uint64_t prev_sys_total_ = 0;
  double prev_proc_cpu_sec_ = 0.0;
  uint32_t logical_cpus_ = 1;
  std::future<PollResult> inflight_;
};

}  // namespace carview
