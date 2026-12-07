// Lightweight live interactive session JSONL telemetry recorder for side-by-side parity.
#pragma once

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string_view>

namespace carview {

struct LiveTelemetrySample {
  double elapsed_s = 0.0;
  uint32_t frame = 0;
  std::string_view screen;
  bool shell_open = false;
  std::string_view car_media;
  double pos_x = 0.0;
  double pos_y = 0.0;
  double pos_z = 0.0;
  double speed_kmh = 0.0;
  double rpm = 0.0;
  int gear = 1;
  bool xma_engine = false;
  std::string_view radio_label;
};

class LiveTelemetryWriter {
 public:
  LiveTelemetryWriter() = default;
  ~LiveTelemetryWriter();

  LiveTelemetryWriter(const LiveTelemetryWriter&) = delete;
  LiveTelemetryWriter& operator=(const LiveTelemetryWriter&) = delete;

  bool open(const std::filesystem::path& path);
  bool is_open() const { return ofs_.is_open(); }
  void write_sample(const LiveTelemetrySample& sample);
  void close();

 private:
  std::ofstream ofs_;
  uint32_t written_ = 0;
};

}  // namespace carview
