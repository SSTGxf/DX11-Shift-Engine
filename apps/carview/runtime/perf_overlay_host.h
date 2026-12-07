// Shared F3 Performance/Debug/Hitch Overlay host across all Shift Engine titles.
#pragma once

#include <cstdint>
#include <string>

#include "hw_telemetry.h"
#include "perf_overlay.h"

struct SDL_Window;

namespace drive {
class Vehicle;
}

namespace carview {

class Renderer;
class Showroom;
namespace modern {
struct GraphicsSettings;
}

struct PerfOverlayState {
  bool open = false;
  double last_cpu_ms = -1.0;
  int display_hz = 60;
  FrameStats frame_stats;
  PerfOverlaySmoother smoother;
  HwTelemetrySampler hw_sampler;
  std::string last_hitch_text;
  double last_hitch_until_s = -1e9;
  double clock_s = -1.0;

  void init(bool cli_open, Renderer& renderer, SDL_Window* win);
  void toggle(Renderer& renderer, bool keep_gpu_timing = false);
  void record_frame(const Renderer& renderer, double cpu_ms, double frame_ms);
  void record_hitch(double now_s, double total_ms, const char* culprit, double sim_ms, double stream_ms, double hud_ms,
                    double gpu_wait_ms, double present_ms);
};

// Lightweight non-owning adapter so callers with pre-existing fields (e.g. DriveWorldHost)
// can share the exact same F3 PerfInfo assembly path without duplicating logic.
struct PerfOverlayRefs {
  bool open = false;
  double last_cpu_ms = -1.0;
  int display_hz = 60;
  const FrameStats* frame_stats = nullptr;
  PerfOverlaySmoother* smoother = nullptr;
  HwTelemetrySampler* hw_sampler = nullptr;
  const std::string* last_hitch_text = nullptr;
  double last_hitch_until_s = -1e9;
};

struct PerfOverlayInputs {
  const Renderer* renderer = nullptr;
  const Showroom* showroom = nullptr;
  const modern::GraphicsSettings* graphics = nullptr;
  const drive::Vehicle* vehicle = nullptr;
  uint32_t viewport_w = 1280u;
  uint32_t viewport_h = 720u;
  float scale = 1.0f;
  uint32_t resident_cells = 0u;
  bool streaming_active = false;
  uint64_t audio_underruns = 0u;
  bool metric_units = true;
  bool headless = false;
  double now_s = -1.0;
};

float append_shared_perf_overlay(PerfOverlayState& st, const PerfOverlayInputs& in, ui::List& out_ui);
float append_shared_perf_overlay(const PerfOverlayRefs& refs, const PerfOverlayInputs& in, ui::List& out_ui);

}  // namespace carview
