#include "perf_overlay.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace carview {

void FrameStats::frame(double now_sec) {
  if (last_ >= 0.0) {
    deltas_.push_back((now_sec - last_) * 1000.0);
    delta_stamps_.push_back(now_sec);
    if (deltas_.size() > keep_) {
      deltas_.pop_front();
      delta_stamps_.pop_front();
    }
  }
  last_ = now_sec;
  ++total_;
  stamps_.push_back(now_sec);
  while (!stamps_.empty() && now_sec - stamps_.front() > window_) stamps_.pop_front();
  while (!generated_recent_.empty() && now_sec - generated_recent_.front().first > window_)
    generated_recent_.pop_front();
}

double FrameStats::fps() const {
  if (stamps_.size() < 2) return 0.0;
  const double span = stamps_.back() - stamps_.front();
  return span > 1e-9 ? double(stamps_.size() - 1) / span : 0.0;
}

double FrameStats::generated_fps() const {
  if (stamps_.size() < 2) return 0.0;
  const double span = stamps_.back() - stamps_.front();
  if (span <= 1e-9) return 0.0;
  uint64_t n = 0;
  for (const auto& g : generated_recent_) n += g.second;
  return double(n) / span;
}

double FrameStats::ms_avg() const {
  if (deltas_.empty()) return 0.0;
  double s = 0.0;
  for (double d : deltas_) s += d;
  return s / double(deltas_.size());
}

double FrameStats::ms_percentile(double q) const {
  if (deltas_.empty()) return 0.0;
  std::vector<double> v(deltas_.begin(), deltas_.end());
  std::sort(v.begin(), v.end());
  const size_t k = std::min(v.size() - 1, size_t(std::clamp(q, 0.0, 1.0) * double(v.size() - 1) + 0.5));
  return v[k];
}

double FrameStats::ms_low_fps(double fraction, double window_sec, size_t max_frames) const {
  if (deltas_.empty()) return 0.0;
  std::vector<double> v;
  v.reserve(max_frames > 0 ? std::min(deltas_.size(), max_frames) : deltas_.size());
  for (size_t i = deltas_.size(); i > 0; --i) {
    const size_t idx = i - 1;
    if (max_frames > 0 && v.size() >= max_frames) break;
    if (window_sec > 0.0 && !v.empty() && idx < delta_stamps_.size() && (last_ - delta_stamps_[idx]) > window_sec) {
      break;
    }
    v.push_back(deltas_[idx]);
  }
  if (v.empty()) return 0.0;
  std::sort(v.begin(), v.end(), std::greater<double>());
  const size_t n = std::max<size_t>(1, size_t(std::ceil(double(v.size()) * std::clamp(fraction, 1e-6, 1.0))));
  double s = 0.0;
  for (size_t i = 0; i < std::min(n, v.size()); ++i) s += v[i];
  const double avg_ms = s / double(std::min(n, v.size()));
  return avg_ms > 1e-6 ? 1000.0 / avg_ms : 0.0;
}

double FrameStats::ms_max() const {
  double m = 0.0;
  for (double d : deltas_) m = std::max(m, d);
  return m;
}

std::vector<float> FrameStats::recent_frame_ms(size_t max_n) const {
  std::vector<float> out;
  if (deltas_.empty() || max_n == 0) return out;
  const size_t n = std::min(deltas_.size(), max_n);
  out.reserve(n);
  const size_t start = deltas_.size() - n;
  for (size_t i = start; i < deltas_.size(); ++i) out.push_back(float(deltas_[i]));
  return out;
}

std::string FrameStats::summary() const {
  char buf[256];
  std::snprintf(buf, sizeof buf, "frames %zu, %.1f fps, frame ms avg %.2f p50 %.2f p95 %.2f p99 %.2f max %.2f", total_,
                fps(), ms_avg(), ms_percentile(0.5), ms_percentile(0.95), ms_percentile(0.99), ms_max());
  return buf;
}

void FrameStats::reset() { *this = FrameStats(window_, keep_); }

std::string format_bytes(uint64_t bytes) {
  char buf[48];
  const double b = double(bytes);
  if (bytes >= (1ull << 30)) std::snprintf(buf, sizeof buf, "%.2f GiB", b / double(1ull << 30));
  else if (bytes >= (1ull << 20)) std::snprintf(buf, sizeof buf, "%.1f MiB", b / double(1ull << 20));
  else if (bytes >= (1ull << 10)) std::snprintf(buf, sizeof buf, "%.1f KiB", b / double(1ull << 10));
  else std::snprintf(buf, sizeof buf, "%llu B", (unsigned long long)bytes);
  return buf;
}

namespace {

// Canonical GPU pipeline stage order so telemetry rows never swap left/right or
// up/down when two stages have similar frame times.
int canonical_stage_rank(std::string_view name) {
  static constexpr std::string_view kOrder[] = {
      "shadows",        "rt_bvh",         "env_cubemap",     "env_prefilter",
      "cockpit_mirrors","setup",          "zpre",            "hiz_cull",
      "hiz_build",      "scene",          "world gpu",       "world opaque",
      "world cut-outs", "world blended",  "car_opaque",      "car_glass",
      "sky",            "particles",      "contact_shadow",  "gtao",
      "sscs",           "ssr",            "volumetric",      "motion",
      "mblur_tiles",    "bloom",          "post",            "fxaa",
      "hdr",            "upscale",        "ui",              "rest",
  };
  for (int i = 0; i < int(std::size(kOrder)); ++i) {
    if (name == kOrder[i]) return i;
  }
  return int(std::size(kOrder));
}

bool canonical_stage_less(const std::pair<std::string, double>& a, const std::pair<std::string, double>& b) {
  const int ra = canonical_stage_rank(a.first);
  const int rb = canonical_stage_rank(b.first);
  if (ra != rb) return ra < rb;
  return a.first < b.first;
}

std::vector<std::pair<std::string, double>> stable_gpu_passes(const PerfInfo& p, size_t max_count = 6) {
  std::vector<std::pair<std::string, double>> out;
  out.reserve(p.gpu_stages.size());
  for (const auto& [name, ms] : p.gpu_stages) {
    if (ms >= 0.005) out.emplace_back(name, ms);
  }
  if (out.size() > max_count) {
    std::stable_sort(out.begin(), out.end(), [](const auto& a, const auto& b) { return a.second > b.second; });
    out.resize(max_count);
  }
  std::stable_sort(out.begin(), out.end(), canonical_stage_less);
  return out;
}

void fit_overlay_text(std::string_view text, ui::TextStyle& ts, float max_w, float min_size) {
  if (max_w <= 8.0f) return;
  while (ts.size > min_size && ui::List::measure(text, ts) > max_w) ts.size *= 0.92f;
}

std::string format_tri_count(uint32_t tris) {
  char buf[24];
  if (tris >= 1000000u) std::snprintf(buf, sizeof buf, "%.2fM", double(tris) / 1e6);
  else if (tris >= 1000u) std::snprintf(buf, sizeof buf, "%.0fk", double(tris) / 1e3);
  else std::snprintf(buf, sizeof buf, "%u", tris);
  return buf;
}

}  // namespace

void PerfOverlaySmoother::reset() {
  cpu_ema_ = -1.0;
  gpu_ema_ = -1.0;
  stages_.clear();
}

void PerfOverlaySmoother::update(double dt_s, double raw_cpu_ms, double raw_gpu_ms,
                                 const std::vector<std::pair<std::string, double>>& raw_stages, PerfInfo& out) {
  const double dt = std::clamp(dt_s, 1e-4, 0.25);
  const double alpha = 1.0 - std::exp(-dt / 0.25);
  if (raw_cpu_ms >= 0.0) {
    cpu_ema_ = (cpu_ema_ < 0.0) ? raw_cpu_ms : (cpu_ema_ + (raw_cpu_ms - cpu_ema_) * alpha);
  }
  if (raw_gpu_ms >= 0.0) {
    gpu_ema_ = (gpu_ema_ < 0.0) ? raw_gpu_ms : (gpu_ema_ + (raw_gpu_ms - gpu_ema_) * alpha);
  } else {
    gpu_ema_ = -1.0;
  }
  for (auto& st : stages_) {
    st.age_s += dt;
    st.ema_ms *= (1.0 - alpha);
  }
  for (const auto& [name, ms] : raw_stages) {
    if (name.empty()) continue;
    auto it = std::find_if(stages_.begin(), stages_.end(), [&](const StageEntry& e) { return e.name == name; });
    if (it == stages_.end()) {
      if (ms >= 0.005) stages_.push_back({name, ms, 0.0});
    } else {
      // Undo the pre-decay above and apply proper EMA toward `ms`.
      const double prev = (1.0 - alpha) > 1e-6 ? (it->ema_ms / (1.0 - alpha)) : 0.0;
      it->ema_ms = prev + (ms - prev) * alpha;
      if (ms >= 0.005) it->age_s = 0.0;
    }
  }
  // Keep recently active stages visible for 2.0 s so intermittent passes
  // (e.g. cubemap/particles) do not blink, then cleanly retire disabled passes.
  stages_.erase(std::remove_if(stages_.begin(), stages_.end(),
                               [](const StageEntry& e) { return e.age_s > 2.0; }),
                stages_.end());
  out.cpu_ms = cpu_ema_;
  out.gpu_ms = gpu_ema_;
  out.gpu_stages.clear();
  out.gpu_stages.reserve(stages_.size());
  for (const auto& st : stages_) {
    if (st.ema_ms >= 0.005) out.gpu_stages.emplace_back(st.name, st.ema_ms);
  }
  if (out.gpu_stages.size() > 6) {
    std::stable_sort(out.gpu_stages.begin(), out.gpu_stages.end(),
                     [](const auto& a, const auto& b) { return a.second > b.second; });
    out.gpu_stages.resize(6);
  }
  std::stable_sort(out.gpu_stages.begin(), out.gpu_stages.end(), canonical_stage_less);
}

std::vector<std::string> perf_overlay_lines(const PerfInfo& p) {
  std::vector<std::string> out;
  char buf[200];
  if (p.generated_fps > 0.5)
    std::snprintf(buf, sizeof buf, "FPS %.0f  real %.0f + generated %.0f", p.fps + p.generated_fps, p.fps,
                  p.generated_fps);
  else
    std::snprintf(buf, sizeof buf, "FPS %.0f  real %.0f + generated 0", p.fps, p.fps);
  if (p.fps_1pct_low > 0.5) {
    char low_buf[48];
    std::snprintf(low_buf, sizeof low_buf, "  1%% low %.0f", p.fps_1pct_low);
    out.push_back(std::string(buf) + low_buf);
  } else {
    out.push_back(buf);
  }
  std::snprintf(buf, sizeof buf, "RENDER %ux%u  OUTPUT %ux%u", p.render_w, p.render_h, p.output_w, p.output_h);
  out.push_back(buf);
  if (p.cpu_ms >= 0.0 || p.gpu_ms >= 0.0) {
    std::string line = "CPU ";
    if (p.cpu_ms >= 0.0) {
      std::snprintf(buf, sizeof buf, "%.2f ms", p.cpu_ms);
      line += buf;
    } else {
      line += "-";
    }
    line += "   GPU ";
    if (p.gpu_ms >= 0.0) {
      std::snprintf(buf, sizeof buf, "%.2f ms", p.gpu_ms);
      line += buf;
    } else {
      line += "(n/a)";
    }
    out.push_back(line);
  }
  // Compact top-6 non-zero GPU passes in stable canonical pipeline order.
  const auto passes = stable_gpu_passes(p, 6);
  for (size_t i = 0; i < passes.size(); i += 2) {
    char left[64];
    std::snprintf(left, sizeof left, "%s %.2fms", passes[i].first.c_str(), passes[i].second);
    if (i + 1 < passes.size()) {
      char right[64];
      std::snprintf(right, sizeof right, "  |  %s %.2fms", passes[i + 1].first.c_str(), passes[i + 1].second);
      out.push_back(std::string(left) + right);
    } else {
      out.push_back(left);
    }
  }
  if (p.vram_budget > 0 || p.vram_used > 0 || p.rss_mib > 0.5) {
    std::string line = "VRAM " + format_bytes(p.vram_used);
    if (p.vram_budget > 0) line += " / " + format_bytes(p.vram_budget);
    if (p.rss_mib > 0.5) {
      std::snprintf(buf, sizeof buf, "  RAM %.0f MiB", p.rss_mib);
      line += buf;
    }
    out.push_back(line);
  }
  if (p.has_hw_telemetry) {
    std::string hw = "HW";
    if (p.sys_cpu_pct >= 0.0) {
      if (p.proc_cpu_pct >= 0.0)
        std::snprintf(buf, sizeof buf, "  CPU %.0f%% (APP %.0f%%)", p.sys_cpu_pct, p.proc_cpu_pct);
      else
        std::snprintf(buf, sizeof buf, "  CPU %.0f%%", p.sys_cpu_pct);
      hw += buf;
    }
    if (p.gpu_util_pct >= 0.0) {
      std::snprintf(buf, sizeof buf, "  GPU %.0f%%", p.gpu_util_pct);
      hw += buf;
    }
    if (p.sys_ram_total_gib > 0.1) {
      std::snprintf(buf, sizeof buf, "  SYS %.1f/%.1f GiB", p.sys_ram_used_gib, p.sys_ram_total_gib);
      hw += buf;
    }
    if (p.swap_used_gib >= 0.1) {
      std::snprintf(buf, sizeof buf, "  SWAP %.1fG", p.swap_used_gib);
      hw += buf;
    }
    if (!p.hw_pressure_badge.empty()) hw += "  " + p.hw_pressure_badge;
    out.push_back(hw);
  }
  if (p.resident_cells || p.resident_draws) {
    std::snprintf(buf, sizeof buf, "DRAWS %u drawn / %u culled (%u res)", p.draws_drawn, p.draws_culled,
                  p.resident_draws ? p.resident_draws : p.resident_cells);
    out.push_back(buf);
  }
  {
    std::string line = std::string("HDR ") + (p.hdr ? "ON" : "OFF");
    line += "  VSYNC " + (p.vsync.empty() ? std::string("-") : p.vsync);
    if (!p.upscaler.empty()) line += "  " + p.upscaler;
    if (!p.frame_generation.empty() && p.frame_generation != "OFF") line += "  FG " + p.frame_generation;
    out.push_back(line);
  }
  if (!p.backend.empty() || !p.device.empty()) {
    std::string dev_line = p.backend;
    if (!p.device.empty()) {
      if (!dev_line.empty()) dev_line += "  |  ";
      dev_line += p.device;
    }
    out.push_back(dev_line);
  }
  if (!p.build.empty()) out.push_back(p.build);
  return out;
}

std::array<float, 4> perf_overlay_rect(const PerfInfo& info, float width, float height, float scale) {
  if (width <= 0 || height <= 0) return {0, 0, 0, 0};
  const float k = std::clamp(height / 1080.0f, 0.65f, 4.0f) * std::max(scale, 0.25f);
  const float pad_y = 9.0f * k;
  const float row_h = 18.0f * k;
  const float pass_h = 15.5f * k;
  // Reserve a fixed 3-row (6-slot) GPU pass grid whenever GPU timing is enabled
  // so the panel height never grows or shrinks as passes come and go.
  const bool show_pass_grid = (info.gpu_ms >= 0.0) || !info.gpu_stages.empty();
  const int pass_rows = show_pass_grid ? 3 : 0;
  const bool show_spark = info.show_graph || !info.frame_ms_history.empty();

  int main_rows = 3;  // FPS, CPU/GPU, RES
  if (info.vram_budget > 0 || info.vram_used > 0 || info.rss_mib > 0.5) ++main_rows;
  if (info.has_hw_telemetry) ++main_rows;
  if (info.resident_cells || info.resident_draws || info.draws_drawn || info.world_triangles) ++main_rows;
  ++main_rows;  // VSync/HDR/Upscaler/Features
  if (info.has_world_telemetry) ++main_rows;
  if (!info.last_hitch_text.empty()) ++main_rows;
  if (!info.backend.empty() || !info.device.empty() || !info.build.empty()) ++main_rows;

  const float panel_w = std::min(404.0f * k, std::max(240.0f * k, width * 0.36f));
  const float graph_h = show_spark ? (32.0f * k) : 0.0f;
  const float panel_h = 2.0f * pad_y + float(main_rows) * row_h + graph_h +
                        (pass_rows > 0 ? (6.0f * k + float(pass_rows) * pass_h) : 0.0f);
  // Anchor top-right so top-left FH1 banners ("DRIVE TO THE HORIZON FESTIVAL",
  // "OPTIONS", "HORIZON AUTOSHOW", "REWARD TALLY", "START RACE") stay unobstructed.
  const float x0 = std::max(12.0f * k, width - panel_w - 12.0f * k);
  const float y0 = 12.0f * k;
  return {x0, y0, x0 + panel_w, y0 + panel_h};
}

float perf_overlay_right_inset(const PerfInfo& info, float width, float height, float scale) {
  const auto r = perf_overlay_rect(info, width, height, scale);
  if (r[2] <= r[0] || width <= 0.0f) return 0.0f;
  return std::max(0.0f, width - r[0]);
}

void build_perf_overlay(ui::List& list, const PerfInfo& info, float width, float height, float scale) {
  if (width <= 0 || height <= 0) return;
  const float k = std::clamp(height / 1080.0f, 0.65f, 4.0f) * std::max(scale, 0.25f);
  const auto r = perf_overlay_rect(info, width, height, scale);
  const float x0 = r[0], y0 = r[1], x1 = r[2], y1 = r[3];
  const float panel_w = x1 - x0;
  const float pad_x = 12.0f * k;
  const float pad_y = 9.0f * k;
  const float row_h = 18.0f * k;
  const float pass_h = 15.5f * k;
  const float inner_w = panel_w - 2.0f * pad_x;

  // Compact translucent dark telemetry card with Horizon pink left accent bar.
  list.rect(x0, y0, x1, y1, ui::rgba(10, 12, 16, 236), 3.0f * k);
  list.frame(x0, y0, x1, y1, ui::rgba(255, 255, 255, 36), 1.0f * k, 3.0f * k);
  list.rect(x0, y0, x0 + 3.0f * k, y1, ui::rgba(0xF9, 0x00, 0x64, 240));

  auto make_ts = [&](float sz, uint32_t col, ui::Align align = ui::Align::kLeft) {
    ui::TextStyle ts;
    ts.size = sz * k;
    ts.weight = 0.11f;
    ts.color = col;
    ts.align = align;
    ts.font = ui::Font::kB;
    ts.keep_case = true;
    return ts;
  };

  float y = y0 + pad_y;
  char buf[200];

  // Row 0: FPS / 1% & 0.1% Low / Frame ms
  {
    const double shown_fps = info.generated_fps > 0.5 ? (info.fps + info.generated_fps) : info.fps;
    const double frame_ms = shown_fps > 0.5 ? (1000.0 / shown_fps) : 0.0;
    const uint32_t fps_col = shown_fps >= 55.0   ? ui::rgba(108, 236, 146)
                             : shown_fps >= 30.0 ? ui::rgba(255, 206, 72)
                                                 : ui::rgba(255, 102, 92);
    if (info.generated_fps > 0.5)
      std::snprintf(buf, sizeof buf, "FPS %.0f (%.0f+%.0f)", shown_fps, info.fps, info.generated_fps);
    else
      std::snprintf(buf, sizeof buf, "FPS %.0f", shown_fps);
    list.text(x0 + pad_x, y, buf, make_ts(12.5f, fps_col));

    if (info.fps_1pct_low > 0.5) {
      if (info.fps_01pct_low > 0.5)
        std::snprintf(buf, sizeof buf, "1%% %.0f  0.1%% %.0f", info.fps_1pct_low, info.fps_01pct_low);
      else
        std::snprintf(buf, sizeof buf, "1%% LOW %.0f", info.fps_1pct_low);
      list.text(x0 + pad_x + inner_w * 0.36f, y + 0.8f * k, buf, make_ts(10.6f, ui::rgba(218, 226, 238)));
    }
    if (frame_ms > 0.0) {
      std::snprintf(buf, sizeof buf, "%.1f ms", frame_ms);
      list.text(x1 - pad_x, y + 0.8f * k, buf, make_ts(11.0f, ui::rgba(176, 184, 198), ui::Align::kRight));
    }
    y += row_h;
  }

  // Optional fixed-height rolling frame-time sparkline (8.3 ms / 16.7 ms guides)
  if (info.show_graph || !info.frame_ms_history.empty()) {
    const float gx0 = x0 + pad_x;
    const float gy0 = y + 2.0f * k;
    const float gw = inner_w;
    const float gh = 26.0f * k;
    list.rect(gx0, gy0, gx0 + gw, gy0 + gh, ui::rgba(255, 255, 255, 12), 2.0f * k);
    constexpr float kMaxMs = 33.333f;
    const float y60 = gy0 + gh * (1.0f - 16.667f / kMaxMs);
    const float y120 = gy0 + gh * (1.0f - 8.333f / kMaxMs);
    list.rect(gx0, y60, gx0 + gw, y60 + 1.0f * k, ui::rgba(255, 206, 72, 48));
    list.rect(gx0, y120, gx0 + gw, y120 + 1.0f * k, ui::rgba(108, 236, 146, 48));
    const size_t n = std::min<size_t>(info.frame_ms_history.size(), 96u);
    if (n > 0) {
      const size_t start = info.frame_ms_history.size() - n;
      const float step = gw / 96.0f;
      const float bw = std::max(1.0f, step - 0.5f * k);
      const float x_base = gx0 + float(96u - n) * step;
      for (size_t i = 0; i < n; ++i) {
        const float ms = std::clamp(info.frame_ms_history[start + i], 0.0f, kMaxMs);
        const float bh = std::max(1.0f, (ms / kMaxMs) * (gh - 2.0f * k));
        const uint32_t col = ms <= 9.0f    ? ui::rgba(108, 236, 146, 210)
                             : ms <= 17.5f ? ui::rgba(255, 206, 72, 215)
                                           : ui::rgba(255, 102, 92, 225);
        const float bx = x_base + float(i) * step;
        list.rect(bx, gy0 + gh - bh, bx + bw, gy0 + gh, col);
      }
    }
    y += 32.0f * k;
  }

  // Row 1: CPU / GPU timing + Bottleneck badge
  {
    std::string left = "CPU ";
    if (info.cpu_ms >= 0.0) {
      std::snprintf(buf, sizeof buf, "%.2f ms", info.cpu_ms);
      left += buf;
    } else {
      left += "-";
    }
    list.text(x0 + pad_x, y, left, make_ts(11.2f, ui::rgba(232, 236, 244)));

    std::string mid = "GPU ";
    if (info.gpu_ms >= 0.0) {
      std::snprintf(buf, sizeof buf, "%.2f ms", info.gpu_ms);
      mid += buf;
    } else {
      mid += "n/a";
    }
    list.text(x0 + pad_x + inner_w * 0.42f, y, mid, make_ts(11.2f, ui::rgba(232, 236, 244)));

    if (info.cpu_ms >= 0.0 && info.gpu_ms >= 0.0) {
      const double budget = info.target_fps > 0 ? (1000.0 / double(info.target_fps)) : 8.33;
      const char* tag = "BAL";
      uint32_t tcol = ui::rgba(148, 214, 255);
      if (std::max(info.cpu_ms, info.gpu_ms) < budget * 0.88) {
        tag = "SYNC";
        tcol = ui::rgba(108, 236, 146);
      } else if (info.gpu_ms > info.cpu_ms * 1.18) {
        tag = "GPU";
        tcol = ui::rgba(255, 168, 88);
      } else if (info.cpu_ms > info.gpu_ms * 1.18) {
        tag = "CPU";
        tcol = ui::rgba(255, 118, 128);
      }
      list.text(x1 - pad_x, y + 0.5f * k, tag, make_ts(10.0f, tcol, ui::Align::kRight));
    }
    y += row_h;
  }

  // Fixed-height 3-row (6-slot) GPU pass breakdown in canonical pipeline order
  // with subtle load micro-bars so rows never jump or resize the panel.
  const bool show_pass_grid = (info.gpu_ms >= 0.0) || !info.gpu_stages.empty();
  if (show_pass_grid) {
    const auto passes = stable_gpu_passes(info, 6);
    const double total_gpu = std::max(info.gpu_ms, 0.25);
    list.rect(x0 + pad_x, y + 1.0f * k, x1 - pad_x, y + 2.0f * k, ui::rgba(255, 255, 255, 24));
    y += 5.0f * k;
    const float col_w = (inner_w - 10.0f * k) * 0.5f;
    for (int row = 0; row < 3; ++row) {
      for (int col = 0; col < 2; ++col) {
        const size_t idx = size_t(row * 2 + col);
        const float cx = x0 + pad_x + float(col) * (col_w + 10.0f * k);
        if (idx < passes.size()) {
          const auto& [name, ms] = passes[idx];
          const float frac = float(std::clamp(ms / total_gpu, 0.0, 1.0));
          list.rect(cx, y + 1.0f * k, cx + col_w * frac, y + pass_h - 2.0f * k, ui::rgba(0xF9, 0x00, 0x64, 34),
                    1.5f * k);
          ui::TextStyle ns = make_ts(10.0f, ui::rgba(174, 182, 196));
          fit_overlay_text(name, ns, col_w - 46.0f * k, 7.5f * k);
          list.text(cx, y, name, ns);
          std::snprintf(buf, sizeof buf, "%.2f ms", ms);
          list.text(cx + col_w, y, buf, make_ts(10.0f, ui::rgba(222, 228, 238), ui::Align::kRight));
        }
      }
      y += pass_h;
    }
    y += 1.0f * k;
  }

  // Row: Render -> Output resolution + Scale % / Retina DPI / DRS
  {
    const float pct = info.output_h > 0 ? (100.0f * float(info.render_h) / float(info.output_h)) : 100.0f;
    char dpi_tag[20] = "";
    if (info.pixel_density > 1.05f) {
      if (std::fabs(info.pixel_density - std::round(info.pixel_density)) < 0.05f)
        std::snprintf(dpi_tag, sizeof dpi_tag, " @%.0fx", std::round(info.pixel_density));
      else
        std::snprintf(dpi_tag, sizeof dpi_tag, " @%.1fx", info.pixel_density);
    }
    if (info.drs_scale < 0.995f)
      std::snprintf(buf, sizeof buf, "RES %ux%u -> %ux%u (%.0f%% DRS %.0f%%)%s", info.render_w, info.render_h,
                    info.output_w, info.output_h, pct, info.drs_scale * 100.0f, dpi_tag);
    else if (info.render_w == info.output_w && info.render_h == info.output_h)
      std::snprintf(buf, sizeof buf, "RES %ux%u (100%%)%s", info.output_w, info.output_h, dpi_tag);
    else
      std::snprintf(buf, sizeof buf, "RES %ux%u -> %ux%u (%.0f%%)%s", info.render_w, info.render_h, info.output_w,
                    info.output_h, pct, dpi_tag);
    ui::TextStyle ts = make_ts(10.6f, ui::rgba(216, 222, 232));
    fit_overlay_text(buf, ts, inner_w, 8.0f * k);
    list.text(x0 + pad_x, y, buf, ts);
    y += row_h;
  }

  // Row: VRAM / World Textures / RAM
  if (info.vram_budget > 0 || info.vram_used > 0 || info.rss_mib > 0.5) {
    std::string vram = "VRAM " + format_bytes(info.vram_used);
    if (info.vram_budget > 0) vram += " / " + format_bytes(info.vram_budget);
    if (info.world_tex_count > 0) {
      std::snprintf(buf, sizeof buf, "  TEX %u (%s)", info.world_tex_count, format_bytes(info.world_tex_bytes).c_str());
      vram += buf;
    }
    ui::TextStyle vs = make_ts(10.2f, ui::rgba(216, 222, 232));
    fit_overlay_text(vram, vs, info.rss_mib > 0.5 ? inner_w * 0.72f : inner_w, 7.5f * k);
    list.text(x0 + pad_x, y, vram, vs);
    if (info.rss_mib > 0.5) {
      std::snprintf(buf, sizeof buf, "RAM %.0f MiB", info.rss_mib);
      list.text(x1 - pad_x, y, buf, make_ts(10.2f, ui::rgba(178, 186, 200), ui::Align::kRight));
    }
    y += row_h;
  }

  // Row: Hardware Utilization (2 Hz sampled CPU %, GPU %, System RAM/Swap + Pressure)
  if (info.has_hw_telemetry) {
    std::string hw = "HW";
    if (info.sys_cpu_pct >= 0.0) {
      if (info.proc_cpu_pct >= 0.0)
        std::snprintf(buf, sizeof buf, "  CPU %.0f%% (APP %.0f%%)", info.sys_cpu_pct, info.proc_cpu_pct);
      else
        std::snprintf(buf, sizeof buf, "  CPU %.0f%%", info.sys_cpu_pct);
      hw += buf;
    }
    if (info.gpu_util_pct >= 0.0) {
      std::snprintf(buf, sizeof buf, "  GPU %.0f%%", info.gpu_util_pct);
      hw += buf;
    }
    if (info.sys_ram_total_gib > 0.1) {
      std::snprintf(buf, sizeof buf, "  SYS %.1f/%.1fG", info.sys_ram_used_gib, info.sys_ram_total_gib);
      hw += buf;
    }
    if (info.swap_used_gib >= 0.1) {
      std::snprintf(buf, sizeof buf, " SWP %.1fG", info.swap_used_gib);
      hw += buf;
    }
    const bool has_badge = !info.hw_pressure_badge.empty();
    ui::TextStyle hs = make_ts(10.0f, ui::rgba(196, 212, 232));
    fit_overlay_text(hw, hs, has_badge ? inner_w * 0.78f : inner_w, 7.5f * k);
    list.text(x0 + pad_x, y, hw, hs);
    if (has_badge) {
      const uint32_t bcol = info.hw_pressure_badge.find("CRIT") != std::string::npos ? ui::rgba(255, 102, 92)
                                                                                     : ui::rgba(255, 206, 72);
      list.text(x1 - pad_x, y, info.hw_pressure_badge, make_ts(9.8f, bcol, ui::Align::kRight));
    }
    y += row_h;
  }

  // Row: Geometry / Draws / Culling / Shadows / UI / Streaming
  if (info.resident_cells || info.resident_draws || info.draws_drawn || info.world_triangles) {
    std::string dline;
    if (info.world_triangles > 0) {
      std::snprintf(buf, sizeof buf, "DRAWS %u (%s tri)  CULL %u", info.draws_drawn,
                    format_tri_count(info.world_triangles).c_str(), info.draws_culled + info.hiz_culled);
      dline = buf;
    } else {
      std::snprintf(buf, sizeof buf, "DRAWS %u / %u culled (%u res)", info.draws_drawn, info.draws_culled,
                    info.resident_draws ? info.resident_draws : info.resident_cells);
      dline = buf;
    }
    if (info.shadow_draws > 0) {
      std::snprintf(buf, sizeof buf, "  SHAD %u", info.shadow_draws);
      dline += buf;
    }
    if (info.ui_shapes > 0) {
      std::snprintf(buf, sizeof buf, "  UI %u", info.ui_shapes);
      dline += buf;
    }
    if (info.streaming_active || info.upload_queue > 0) {
      std::snprintf(buf, sizeof buf, "  %s", info.streaming_active ? "STR" : "UP");
      dline += buf;
    }
    ui::TextStyle ts = make_ts(10.0f, ui::rgba(182, 190, 204));
    fit_overlay_text(dline, ts, inner_w, 7.5f * k);
    list.text(x0 + pad_x, y, dline, ts);
    y += row_h;
  }

  // Row: VSync / HDR / Upscaler / FrameGen / Active Render Features
  {
    std::string flags = "VSYNC " + (info.vsync.empty() ? std::string("-") : info.vsync);
    flags += std::string("  HDR ") + (info.hdr ? "ON" : "OFF");
    if (!info.upscaler.empty()) flags += "  " + info.upscaler;
    if (!info.frame_generation.empty() && info.frame_generation != "OFF") flags += "  FG " + info.frame_generation;
    if (!info.render_features.empty()) flags += "  |  " + info.render_features;
    ui::TextStyle ts = make_ts(10.0f, ui::rgba(196, 204, 218));
    fit_overlay_text(flags, ts, inner_w, 7.5f * k);
    list.text(x0 + pad_x, y, flags, ts);
    y += row_h;
  }

  // Optional live vehicle / world position / audio health row
  if (info.has_world_telemetry) {
    const double spd = info.metric_units ? info.speed_kmh : (info.speed_kmh * 0.621371);
    const char* unit = info.metric_units ? "km/h" : "mph";
    char gch[8];
    if (info.gear < 0) std::snprintf(gch, sizeof gch, "R");
    else if (info.gear == 0) std::snprintf(gch, sizeof gch, "N");
    else std::snprintf(gch, sizeof gch, "G%d", info.gear);
    std::snprintf(buf, sizeof buf, "%.0f %s  %s  %.0f RPM  |  %.0f, %.0f, %.0f", spd, unit, gch, info.rpm,
                  info.world_pos[0], info.world_pos[1], info.world_pos[2]);
    std::string wline(buf);
    if (info.audio_underruns > 0) {
      std::snprintf(buf, sizeof buf, "  AUD!%llu", (unsigned long long)info.audio_underruns);
      wline += buf;
    }
    ui::TextStyle ts = make_ts(10.0f, info.audio_underruns > 0 ? ui::rgba(255, 206, 72) : ui::rgba(176, 192, 214));
    fit_overlay_text(wline, ts, inner_w, 7.5f * k);
    list.text(x0 + pad_x, y, wline, ts);
    y += row_h;
  }

  // Optional sticky last-hitch diagnostic breakdown (e.g. "HITCH 19.4ms [submit 11.2 / acq 4.1]")
  if (!info.last_hitch_text.empty()) {
    ui::TextStyle ts = make_ts(10.0f, ui::rgba(255, 168, 88));
    fit_overlay_text(info.last_hitch_text, ts, inner_w, 7.5f * k);
    list.text(x0 + pad_x, y, info.last_hitch_text, ts);
    y += row_h;
  }

  // Footer: Active Backend + GPU Device + Real Build Version
  if (!info.backend.empty() || !info.device.empty() || !info.build.empty()) {
    std::string foot = info.backend;
    if (!info.device.empty()) {
      if (!foot.empty()) foot += "  |  ";
      foot += info.device;
    }
    if (!info.build.empty()) {
      if (!foot.empty()) foot += "  |  ";
      foot += info.build;
    }
    ui::TextStyle ts = make_ts(9.8f, ui::rgba(148, 156, 170));
    fit_overlay_text(foot, ts, inner_w, 7.5f * k);
    list.text(x0 + pad_x, y, foot, ts);
  }
}

}  // namespace carview
