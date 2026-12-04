#include "fh1data/car_recording.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace fh1 {
namespace {

uint16_t rd_u16_be(const uint8_t* p) { return static_cast<uint16_t>((uint16_t(p[0]) << 8) | uint16_t(p[1])); }
int16_t rd_i16_be(const uint8_t* p) { return static_cast<int16_t>(rd_u16_be(p)); }
uint32_t rd_u32_be(const uint8_t* p) {
  return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | uint32_t(p[3]);
}
float rd_f32_be(const uint8_t* p) {
  const uint32_t u = rd_u32_be(p);
  float f = 0.0f;
  std::memcpy(&f, &u, sizeof(f));
  return f;
}

}  // namespace

bool parse_car_recording(std::span<const uint8_t> bytes, CarRecording& out, std::string* error) {
  out = CarRecording{};
  if (bytes.size() < 21) {
    if (error) *error = "car recording too small (<21 bytes)";
    return false;
  }

  out.version = rd_u32_be(bytes.data() + 0);
  if (out.version != 2u) {
    if (error) *error = "unsupported car recording version " + std::to_string(out.version);
    return false;
  }
  out.header_flag = bytes[4];
  out.track_count = rd_u32_be(bytes.data() + 5);

  // Empty 21-byte header-only recordings are valid on FH2 discs (e.g. unused AI slots).
  if (bytes.size() < 26 + 34) {
    return true;
  }

  // Constant 34-byte telemetry frames begin at offset 28:
  //   [0..5]   6-byte tick/header (u32 BE tick_ms at +2)
  //   [6..9]   f32 BE time_s (monotonically increasing seconds)
  //   [10..11] u16 BE control_flags (e.g. 0x4000)
  //   [12]     u8 gear_flags
  //   [13..24] 3x f32 BE relative position (x, y, z)
  //   [25..30] 3x i16 BE quantized orientation
  //   [31..33] 3-byte frame footer / record separator
  size_t off = 28;
  float last_t = -1.0f;
  while (off + 31 <= bytes.size()) {
    const uint8_t* p = bytes.data() + off;
    const uint32_t tick = rd_u32_be(p + 2);
    const float t = rd_f32_be(p + 6);
    const uint16_t cflags = rd_u16_be(p + 10);
    const uint8_t gflags = p[12];
    const float x = rd_f32_be(p + 13);
    const float y = rd_f32_be(p + 17);
    const float z = rd_f32_be(p + 21);
    const int16_t q0 = rd_i16_be(p + 25);
    const int16_t q1 = rd_i16_be(p + 27);
    const int16_t q2 = rd_i16_be(p + 29);

    // Stop cleanly if trailing non-frame footer metadata starts.
    if (!std::isfinite(t) || t < -0.01f || t > 36000.0f || (last_t >= 0.0f && t + 0.5f < last_t)) {
      break;
    }
    if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z)) {
      break;
    }

    CarRecordingFrame fr{};
    fr.tick_ms = tick;
    fr.time_s = std::max(0.0f, t);
    fr.control_flags = cflags;
    fr.gear_flags = gflags;
    fr.position = {x, y, z};
    fr.orientation_q = {q0, q1, q2};
    out.frames.push_back(fr);
    last_t = fr.time_s;
    off += 34;
  }
  return true;
}

SampledCarRecordingPose sample_car_recording(const CarRecording& rec, float time_s) {
  SampledCarRecordingPose out{};
  if (rec.frames.empty()) return out;
  out.valid = true;
  if (rec.frames.size() == 1 || time_s <= rec.frames.front().time_s) {
    out.time_s = rec.frames.front().time_s;
    out.position = rec.frames.front().position;
    return out;
  }
  if (time_s >= rec.frames.back().time_s) {
    const auto& prev = rec.frames[rec.frames.size() - 2];
    const auto& last = rec.frames.back();
    out.time_s = last.time_s;
    out.position = last.position;
    const float dt = std::max(1e-4f, last.time_s - prev.time_s);
    out.velocity = {(last.position[0] - prev.position[0]) / dt, (last.position[1] - prev.position[1]) / dt,
                    (last.position[2] - prev.position[2]) / dt};
    out.yaw_rad = std::atan2(out.velocity[0], out.velocity[2]);
    return out;
  }

  auto it = std::lower_bound(rec.frames.begin(), rec.frames.end(), time_s,
                             [](const CarRecordingFrame& f, float t) { return f.time_s < t; });
  const size_t idx1 = static_cast<size_t>(it - rec.frames.begin());
  const size_t idx0 = (idx1 > 0) ? (idx1 - 1) : 0;
  const auto& f0 = rec.frames[idx0];
  const auto& f1 = rec.frames[idx1];
  const float dt = std::max(1e-4f, f1.time_s - f0.time_s);
  const float a = std::clamp((time_s - f0.time_s) / dt, 0.0f, 1.0f);

  out.time_s = time_s;
  for (int k = 0; k < 3; ++k) {
    out.position[size_t(k)] = f0.position[size_t(k)] * (1.0f - a) + f1.position[size_t(k)] * a;
    out.velocity[size_t(k)] = (f1.position[size_t(k)] - f0.position[size_t(k)]) / dt;
  }
  out.yaw_rad = std::atan2(out.velocity[0], out.velocity[2]);
  return out;
}

}  // namespace fh1
