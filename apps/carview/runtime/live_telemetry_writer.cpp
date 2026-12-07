#include "runtime/live_telemetry_writer.h"

#include <cstdio>

#include "shift/core/string_utils.h"

namespace carview {

LiveTelemetryWriter::~LiveTelemetryWriter() {
  close();
}

bool LiveTelemetryWriter::open(const std::filesystem::path& path) {
  close();
  if (path.empty()) return false;
  std::error_code ec;
  if (path.has_parent_path()) std::filesystem::create_directories(path.parent_path(), ec);
  ofs_.open(path, std::ios::trunc);
  written_ = 0;
  return ofs_.is_open();
}

void LiveTelemetryWriter::write_sample(const LiveTelemetrySample& s) {
  if (!ofs_.is_open()) return;
  ofs_ << "{\"t_s\":" << s.elapsed_s << ",\"frame\":" << s.frame << ",\"screen\":\""
       << shift::core::json_escape(s.screen) << "\",\"shell_open\":" << (s.shell_open ? "true" : "false")
       << ",\"car\":\"" << shift::core::json_escape(s.car_media) << "\",\"pos\":[" << s.pos_x << "," << s.pos_y << ","
       << s.pos_z << "],\"speed_kmh\":" << s.speed_kmh << ",\"rpm\":" << s.rpm << ",\"gear\":" << s.gear
       << ",\"xma_engine\":" << (s.xma_engine ? "true" : "false") << ",\"radio\":\""
       << shift::core::json_escape(s.radio_label) << "\"}\n";
  if ((++written_ % 10u) == 0u) ofs_.flush();
}

void LiveTelemetryWriter::close() {
  if (ofs_.is_open()) {
    ofs_.flush();
    ofs_.close();
  }
}

}  // namespace carview
