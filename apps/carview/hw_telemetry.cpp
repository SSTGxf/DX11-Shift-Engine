#include "hw_telemetry.h"

#include "benchmark.h"
#include "fh1data/worker_pool.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <thread>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#elif defined(__APPLE__)
#include <CoreFoundation/CoreFoundation.h>
#include <IOKit/IOKitLib.h>
#include <mach/mach.h>
#include <mach/mach_host.h>
#include <mach/processor_info.h>
#include <sys/resource.h>
#include <sys/sysctl.h>
#else
#include <fstream>
#include <sstream>
#include <sys/resource.h>
#endif

namespace carview {
namespace {

#ifdef _WIN32
uint64_t filetime_u64(const FILETIME& ft) {
  return (uint64_t(ft.dwHighDateTime) << 32) | uint64_t(ft.dwLowDateTime);
}
#endif

#ifdef __APPLE__
double query_macos_iokit_gpu_util() {
  double best = -1.0;
  CFMutableDictionaryRef matching = IOServiceMatching("IOAccelerator");
  if (!matching) return -1.0;
  io_iterator_t it = 0;
  if (IOServiceGetMatchingServices(0, matching, &it) != KERN_SUCCESS) return -1.0;
  io_object_t service = 0;
  while ((service = IOIteratorNext(it)) != 0) {
    CFTypeRef prop = IORegistryEntryCreateCFProperty(service, CFSTR("PerformanceStatistics"), kCFAllocatorDefault, 0);
    if (prop && CFGetTypeID(prop) == CFDictionaryGetTypeID()) {
      auto dict = static_cast<CFDictionaryRef>(prop);
      const CFStringRef keys[2] = {CFSTR("Device Utilization %"), CFSTR("GPU Core Utilization")};
      for (int k = 0; k < 2; ++k) {
        CFTypeRef val = CFDictionaryGetValue(dict, keys[k]);
        if (val && CFGetTypeID(val) == CFNumberGetTypeID()) {
          int64_t raw = 0;
          if (CFNumberGetValue(static_cast<CFNumberRef>(val), kCFNumberSInt64Type, &raw)) {
            double pct = (k == 0) ? double(raw) : (double(raw) / 10000000.0);
            pct = std::clamp(pct, 0.0, 100.0);
            if (pct > best) best = pct;
            break;
          }
        }
      }
    }
    if (prop) CFRelease(prop);
    IOObjectRelease(service);
  }
  IOObjectRelease(it);
  return best;
}
#endif

}  // namespace

HwTelemetrySampler::~HwTelemetrySampler() {
  if (inflight_.valid()) inflight_.wait();
}

const HwTelemetrySnapshot& HwTelemetrySampler::sample(double now_sec, double gpu_ms, double frame_ms,
                                                      double interval_sec) {
#ifndef __EMSCRIPTEN__
  if (inflight_.valid() && inflight_.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
    PollResult r = inflight_.get();
    if (r.have_sys_cpu) {
      prev_sys_active_ = r.cur_sys_active;
      prev_sys_total_ = r.cur_sys_total;
    }
    if (r.have_proc_cpu) prev_proc_cpu_sec_ = r.cur_proc_cpu_sec;
    prev_wall_sec_ = r.now_sec;
    have_prev_ = true;
    cached_ = std::move(r.snapshot);
  }
  if (!inflight_.valid() && (!cached_.valid || (now_sec - last_poll_sec_) >= std::max(0.1, interval_sec))) {
    last_poll_sec_ = now_sec;
    if (logical_cpus_ <= 1) {
      const unsigned hc = std::thread::hardware_concurrency();
      logical_cpus_ = hc > 0 ? uint32_t(hc) : 1u;
    }
    const bool have_prev = have_prev_;
    const double prev_wall = prev_wall_sec_;
    const uint64_t prev_act = prev_sys_active_;
    const uint64_t prev_tot = prev_sys_total_;
    const double prev_proc = prev_proc_cpu_sec_;
    const uint32_t lcpus = logical_cpus_;
    auto promise = std::make_shared<std::promise<PollResult>>();
    inflight_ = promise->get_future();
    fh1::submit_job(
        [promise = std::move(promise), now_sec, gpu_ms, frame_ms, have_prev, prev_wall, prev_act, prev_tot, prev_proc,
         lcpus]() {
          try {
            promise->set_value(
                poll_raw(now_sec, gpu_ms, frame_ms, have_prev, prev_wall, prev_act, prev_tot, prev_proc, lcpus));
          } catch (...) {
            promise->set_value(PollResult{});
          }
        },
        fh1::JobLane::kBackground);
  }
#else
  if (!cached_.valid || (now_sec - last_poll_sec_) >= std::max(0.1, interval_sec)) {
    if (logical_cpus_ <= 1) {
      const unsigned hc = std::thread::hardware_concurrency();
      logical_cpus_ = hc > 0 ? uint32_t(hc) : 1u;
    }
    PollResult r = poll_raw(now_sec, gpu_ms, frame_ms, have_prev_, prev_wall_sec_, prev_sys_active_, prev_sys_total_,
                            prev_proc_cpu_sec_, logical_cpus_);
    if (r.have_sys_cpu) {
      prev_sys_active_ = r.cur_sys_active;
      prev_sys_total_ = r.cur_sys_total;
    }
    if (r.have_proc_cpu) prev_proc_cpu_sec_ = r.cur_proc_cpu_sec;
    prev_wall_sec_ = r.now_sec;
    have_prev_ = true;
    cached_ = std::move(r.snapshot);
    last_poll_sec_ = now_sec;
  }
#endif
  return cached_;
}

HwTelemetrySampler::PollResult HwTelemetrySampler::poll_raw(double now_sec, double gpu_ms, double frame_ms,
                                                            bool have_prev, double prev_wall_sec,
                                                            uint64_t prev_sys_active, uint64_t prev_sys_total,
                                                            double prev_proc_cpu_sec, uint32_t logical_cpus) {
  HwTelemetrySnapshot s;
  s.valid = true;
  s.proc_rss_mib = double(bench::query_process_memory().rss_bytes) / (1024.0 * 1024.0);

  uint64_t cur_sys_active = 0;
  uint64_t cur_sys_total = 0;
  bool have_sys_cpu = false;
  double cur_proc_cpu_sec = 0.0;
  bool have_proc_cpu = false;

#ifdef _WIN32
  {
    FILETIME ft_idle{}, ft_kernel{}, ft_user{};
    if (GetSystemTimes(&ft_idle, &ft_kernel, &ft_user)) {
      const uint64_t idle = filetime_u64(ft_idle);
      const uint64_t kern = filetime_u64(ft_kernel);
      const uint64_t user = filetime_u64(ft_user);
      cur_sys_total = kern + user;
      cur_sys_active = (cur_sys_total >= idle) ? (cur_sys_total - idle) : 0;
      have_sys_cpu = true;
    }
    FILETIME ft_c{}, ft_e{}, ft_pk{}, ft_pu{};
    if (GetProcessTimes(GetCurrentProcess(), &ft_c, &ft_e, &ft_pk, &ft_pu)) {
      cur_proc_cpu_sec = double(filetime_u64(ft_pk) + filetime_u64(ft_pu)) * 1e-7;
      have_proc_cpu = true;
    }
    MEMORYSTATUSEX ms{};
    ms.dwLength = sizeof(ms);
    if (GlobalMemoryStatusEx(&ms)) {
      constexpr double kGiB = 1024.0 * 1024.0 * 1024.0;
      s.sys_ram_total_gib = double(ms.ullTotalPhys) / kGiB;
      s.sys_ram_used_gib = double(ms.ullTotalPhys - ms.ullAvailPhys) / kGiB;
      if (ms.dwMemoryLoad >= 92) s.pressure_badge = "MEM CRIT";
      else if (ms.dwMemoryLoad >= 85) s.pressure_badge = "MEM WARN";
    }
  }
#elif defined(__APPLE__)
  {
    const mach_port_t host = mach_host_self();
    natural_t num_cpus = 0;
    processor_info_array_t cpu_info = nullptr;
    mach_msg_type_number_t num_info = 0;
    if (host_processor_info(host, PROCESSOR_CPU_LOAD_INFO, &num_cpus, &cpu_info, &num_info) ==
        KERN_SUCCESS) {
      for (natural_t i = 0; i < num_cpus; ++i) {
        const uint64_t u = uint64_t(static_cast<uint32_t>(cpu_info[CPU_STATE_MAX * i + CPU_STATE_USER]));
        const uint64_t sy = uint64_t(static_cast<uint32_t>(cpu_info[CPU_STATE_MAX * i + CPU_STATE_SYSTEM]));
        const uint64_t ni = uint64_t(static_cast<uint32_t>(cpu_info[CPU_STATE_MAX * i + CPU_STATE_NICE]));
        const uint64_t id = uint64_t(static_cast<uint32_t>(cpu_info[CPU_STATE_MAX * i + CPU_STATE_IDLE]));
        cur_sys_active += u + sy + ni;
        cur_sys_total += u + sy + ni + id;
      }
      have_sys_cpu = (num_cpus > 0);
      vm_deallocate(mach_task_self(), reinterpret_cast<vm_address_t>(cpu_info),
                    vm_size_t(num_info) * sizeof(integer_t));
    }
    struct rusage ru{};
    if (getrusage(RUSAGE_SELF, &ru) == 0) {
      cur_proc_cpu_sec = double(ru.ru_utime.tv_sec) + double(ru.ru_utime.tv_usec) * 1e-6 +
                         double(ru.ru_stime.tv_sec) + double(ru.ru_stime.tv_usec) * 1e-6;
      have_proc_cpu = true;
    }
    uint64_t total_mem = 0;
    size_t sz = sizeof(total_mem);
    if (sysctlbyname("hw.memsize", &total_mem, &sz, nullptr, 0) == 0 && total_mem > 0) {
      constexpr double kGiB = 1024.0 * 1024.0 * 1024.0;
      s.sys_ram_total_gib = double(total_mem) / kGiB;
      vm_size_t page_size = 0;
      host_page_size(host, &page_size);
      vm_statistics64_data_t vm{};
      mach_msg_type_number_t count = HOST_VM_INFO64_COUNT;
      if (host_statistics64(host, HOST_VM_INFO64, reinterpret_cast<host_info64_t>(&vm), &count) ==
          KERN_SUCCESS) {
        const uint64_t used_pages = uint64_t(vm.active_count) + uint64_t(vm.wire_count) +
                                    uint64_t(vm.compressor_page_count);
        s.sys_ram_used_gib = std::min(s.sys_ram_total_gib, double(used_pages) * double(page_size) / kGiB);
      }
    }
    mach_port_deallocate(mach_task_self(), host);
    struct xsw_usage swap{};
    size_t sw_sz = sizeof(swap);
    if (sysctlbyname("vm.swapusage", &swap, &sw_sz, nullptr, 0) == 0) {
      s.swap_used_gib = double(swap.xsu_used) / (1024.0 * 1024.0 * 1024.0);
    }
    int pressure = 0;
    size_t p_sz = sizeof(pressure);
    if (sysctlbyname("kern.memorystatus_vm_pressure_level", &pressure, &p_sz, nullptr, 0) == 0) {
      if (pressure >= 4) s.pressure_badge = "MEM CRIT";
      else if (pressure >= 2) s.pressure_badge = "MEM WARN";
    }
    const double hw_gpu = query_macos_iokit_gpu_util();
    if (hw_gpu >= 0.0) {
      s.gpu_util_pct = hw_gpu;
      s.gpu_util_hardware = true;
    }
  }
#else
  {
    std::ifstream f("/proc/stat");
    std::string line;
    if (std::getline(f, line) && line.rfind("cpu ", 0) == 0) {
      std::istringstream iss(line.substr(4));
      uint64_t user = 0, nice = 0, sys = 0, idle = 0, iowait = 0, irq = 0, softirq = 0, steal = 0;
      if (iss >> user >> nice >> sys >> idle) {
        iss >> iowait >> irq >> softirq >> steal;
        cur_sys_active = user + nice + sys + irq + softirq + steal;
        cur_sys_total = cur_sys_active + idle + iowait;
        have_sys_cpu = (cur_sys_total > 0);
      }
    }
    struct rusage ru{};
    if (getrusage(RUSAGE_SELF, &ru) == 0) {
      cur_proc_cpu_sec = double(ru.ru_utime.tv_sec) + double(ru.ru_utime.tv_usec) * 1e-6 +
                         double(ru.ru_stime.tv_sec) + double(ru.ru_stime.tv_usec) * 1e-6;
      have_proc_cpu = true;
    }
    std::ifstream mf("/proc/meminfo");
    uint64_t mem_total_kb = 0, mem_avail_kb = 0, swap_total_kb = 0, swap_free_kb = 0;
    while (std::getline(mf, line)) {
      if (line.rfind("MemTotal:", 0) == 0) std::sscanf(line.c_str() + 9, "%llu", (unsigned long long*)&mem_total_kb);
      else if (line.rfind("MemAvailable:", 0) == 0) std::sscanf(line.c_str() + 13, "%llu", (unsigned long long*)&mem_avail_kb);
      else if (line.rfind("SwapTotal:", 0) == 0) std::sscanf(line.c_str() + 10, "%llu", (unsigned long long*)&swap_total_kb);
      else if (line.rfind("SwapFree:", 0) == 0) std::sscanf(line.c_str() + 9, "%llu", (unsigned long long*)&swap_free_kb);
    }
    if (mem_total_kb > 0) {
      constexpr double kKiBToGiB = 1.0 / (1024.0 * 1024.0);
      s.sys_ram_total_gib = double(mem_total_kb) * kKiBToGiB;
      s.sys_ram_used_gib = double(mem_total_kb > mem_avail_kb ? (mem_total_kb - mem_avail_kb) : 0) * kKiBToGiB;
      if (swap_total_kb > swap_free_kb) {
        s.swap_used_gib = double(swap_total_kb - swap_free_kb) * kKiBToGiB;
      }
    }
  }
#endif

  if (have_prev) {
    const double dt = now_sec - prev_wall_sec;
    if (have_sys_cpu && cur_sys_total > prev_sys_total && cur_sys_active >= prev_sys_active) {
      const double da = double(cur_sys_active - prev_sys_active);
      const double dtot = double(cur_sys_total - prev_sys_total);
      s.sys_cpu_pct = std::clamp(100.0 * da / dtot, 0.0, 100.0);
    }
    if (have_proc_cpu && dt > 0.05) {
      const double dproc = std::max(0.0, cur_proc_cpu_sec - prev_proc_cpu_sec);
      s.proc_cpu_pct = std::clamp(100.0 * dproc / (dt * double(logical_cpus)), 0.0, 100.0);
    }
  }
  if (!s.gpu_util_hardware && gpu_ms >= 0.0 && frame_ms > 0.1) {
    s.gpu_util_pct = std::clamp(100.0 * gpu_ms / frame_ms, 0.0, 100.0);
  }

  PollResult out{};
  out.snapshot = std::move(s);
  out.now_sec = now_sec;
  out.cur_sys_active = cur_sys_active;
  out.cur_sys_total = cur_sys_total;
  out.have_sys_cpu = have_sys_cpu;
  out.cur_proc_cpu_sec = cur_proc_cpu_sec;
  out.have_proc_cpu = have_proc_cpu;
  return out;
}

}  // namespace carview
