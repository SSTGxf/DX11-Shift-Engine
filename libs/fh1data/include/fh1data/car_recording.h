// Clean-room parser & playback sampler for Forza Horizon 2 .fcx / .fcr car recordings
// (FH2-20): big-endian version 2 header + 34-byte telemetry keyframe stream
// (tick_ms, time_s, control flags, relative XYZ displacement, quantized orientation).
#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace fh1 {

struct CarRecordingFrame {
  uint32_t tick_ms = 0;
  float time_s = 0.0f;
  uint16_t control_flags = 0;
  uint8_t gear_flags = 0;
  std::array<float, 3> position{0.0f, 0.0f, 0.0f};
  std::array<int16_t, 3> orientation_q{0, 0, 0};
};

struct CarRecording {
  uint32_t version = 0;
  uint8_t header_flag = 0;
  uint32_t track_count = 0;
  std::vector<CarRecordingFrame> frames;

  double duration_s() const { return frames.empty() ? 0.0 : double(frames.back().time_s); }
};

struct SampledCarRecordingPose {
  float time_s = 0.0f;
  std::array<float, 3> position{0.0f, 0.0f, 0.0f};
  std::array<float, 3> velocity{0.0f, 0.0f, 0.0f};
  float yaw_rad = 0.0f;
  bool valid = false;
};

// Parses an FH2 .fcx or .fcr binary car recording buffer.
bool parse_car_recording(std::span<const uint8_t> bytes, CarRecording& out, std::string* error = nullptr);

// Linearly interpolates position, velocity, and heading at `time_s` (clamped to [0, duration_s]).
SampledCarRecordingPose sample_car_recording(const CarRecording& rec, float time_s);

}  // namespace fh1
