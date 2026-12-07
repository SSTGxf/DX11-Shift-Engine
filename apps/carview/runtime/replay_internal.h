// Internal polyline and interpolation helpers shared by replay_buffer, replay_director, and driving_assists.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <vector>

#include "drive/vehicle.h"
#include "race/racing_line_provider.h"

namespace carview::replay_detail {

constexpr double kPi = 3.14159265358979323846;
constexpr double kTwoPi = 2.0 * kPi;
constexpr float kPiF = 3.14159265358979323846f;
constexpr float kTwoPiF = 2.0f * kPiF;

inline double lerp_d(double a, double b, double t) {
  return a + (b - a) * t;
}
inline float lerp_f(float a, float b, float t) {
  return a + (b - a) * t;
}

inline float smoothstep_f(float x) {
  const float t = std::clamp(x, 0.0f, 1.0f);
  return t * t * (3.0f - 2.0f * t);
}

inline std::array<float, 4> slerp_wxyz(const std::array<float, 4>& a, const std::array<float, 4>& b, float t) {
  t = std::clamp(t, 0.0f, 1.0f);
  float cos_theta = a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3];
  const float sign = (cos_theta < 0.0f) ? -1.0f : 1.0f;
  cos_theta = std::clamp(cos_theta * sign, 0.0f, 1.0f);

  float w0 = 1.0f - t;
  float w1 = t;
  if (cos_theta < 0.9995f) {
    const float theta = std::acos(cos_theta);
    const float sin_theta = std::sin(theta);
    if (sin_theta > 1e-5f) {
      w0 = std::sin((1.0f - t) * theta) / sin_theta;
      w1 = std::sin(t * theta) / sin_theta;
    }
  }

  std::array<float, 4> q{
      a[0] * w0 + sign * b[0] * w1,
      a[1] * w0 + sign * b[1] * w1,
      a[2] * w0 + sign * b[2] * w1,
      a[3] * w0 + sign * b[3] * w1,
  };
  const float len = std::sqrt(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
  if (len > 1e-6f && std::isfinite(len)) {
    const float inv = 1.0f / len;
    return {q[0] * inv, q[1] * inv, q[2] * inv, q[3] * inv};
  }
  return {1.0f, 0.0f, 0.0f, 0.0f};
}

inline drive::Quat to_drive_quat(const std::array<float, 4>& wxyz) {
  const double len = std::sqrt(double(wxyz[0]) * wxyz[0] + double(wxyz[1]) * wxyz[1] + double(wxyz[2]) * wxyz[2] +
                               double(wxyz[3]) * wxyz[3]);
  if (len <= 1e-9 || !std::isfinite(len)) return {0.0, 0.0, 0.0, 1.0};
  return {double(wxyz[1]) / len, double(wxyz[2]) / len, double(wxyz[3]) / len, double(wxyz[0]) / len};
}

inline float wrap_pi_f(float angle) {
  if (!std::isfinite(angle)) return 0.0f;
  angle = std::fmod(angle + kPiF, kTwoPiF);
  if (angle < 0.0f) angle += kTwoPiF;
  return angle - kPiF;
}

// Lightweight polyline representation of an `IRacingLineProvider` racing line
// for projection, arc-length evaluation, curvature estimation, and pit generation.
struct SampledPolyline {
  struct Pt {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    double cx = 0.0;
    double cy = 0.0;
    double cz = 0.0;
    double half_width = 6.0;
    double s = 0.0;
  };

  std::vector<Pt> pts;
  bool closed = false;
  double total_length = 0.0;

  static SampledPolyline build(const race::IRacingLineProvider& provider) {
    SampledPolyline out;
    const auto& ai = provider.ai_line();
    const size_t n = ai.points.size();
    if (n < 2) return out;

    out.closed = provider.is_closed_circuit() || ai.closed;
    out.pts.reserve(n);

    double s = 0.0;
    for (size_t i = 0; i < n; ++i) {
      const auto& p = ai.points[i];
      const double rx = double(p.race_x());
      const double ry = double(p.race_y());
      const double rz = double(p.race_z());
      if (!out.pts.empty()) {
        const double ds = std::hypot(rx - out.pts.back().x, rz - out.pts.back().z);
        if (ds < 1e-4) continue;
        s += ds;
      }
      Pt pt{};
      pt.x = rx;
      pt.y = ry;
      pt.z = rz;
      pt.cx = double(p.x);
      pt.cy = double(p.y);
      pt.cz = double(p.z);
      const float hw = p.half_width();
      pt.half_width = (std::isfinite(hw) && hw > 1.0f) ? double(hw) : 6.0;
      pt.s = s;
      out.pts.push_back(pt);
    }

    if (out.pts.size() < 2) {
      out.pts.clear();
      return out;
    }

    out.total_length = out.pts.back().s;
    if (out.closed) {
      const double close_ds = std::hypot(out.pts.front().x - out.pts.back().x, out.pts.front().z - out.pts.back().z);
      if (close_ds > 1e-4) {
        out.total_length += close_ds;
      }
    }
    return out;
  }

  bool empty() const { return pts.size() < 2 || total_length <= 1e-4; }

  double normalize_s(double s) const {
    if (total_length <= 1e-6) return 0.0;
    if (closed) {
      s = std::fmod(s, total_length);
      if (s < 0.0) s += total_length;
      return s;
    }
    return std::clamp(s, 0.0, total_length);
  }

  struct Eval {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    double cx = 0.0;
    double cy = 0.0;
    double cz = 0.0;
    double tx = 0.0;
    double tz = 1.0;
    double half_width = 6.0;
  };

  Eval evaluate(double raw_s) const {
    Eval e{};
    if (empty()) return e;
    const double s = normalize_s(raw_s);
    const size_t n = pts.size();

    size_t i0 = 0;
    size_t i1 = 1;
    double seg_t = 0.0;

    if (s >= pts.back().s) {
      if (closed && total_length > pts.back().s + 1e-6) {
        i0 = n - 1;
        i1 = 0;
        seg_t = std::clamp((s - pts.back().s) / (total_length - pts.back().s), 0.0, 1.0);
      } else {
        i0 = n - 2;
        i1 = n - 1;
        seg_t = 1.0;
      }
    } else {
      auto it = std::upper_bound(pts.begin(), pts.end(), s, [](double val, const Pt& pt) { return val < pt.s; });
      if (it == pts.begin()) {
        i0 = 0;
        i1 = 1;
        seg_t = 0.0;
      } else {
        i1 = static_cast<size_t>(it - pts.begin());
        i0 = i1 - 1;
        const double denom = pts[i1].s - pts[i0].s;
        seg_t = (denom > 1e-9) ? std::clamp((s - pts[i0].s) / denom, 0.0, 1.0) : 0.0;
      }
    }

    const Pt& a = pts[i0];
    const Pt& b = pts[i1];
    e.x = lerp_d(a.x, b.x, seg_t);
    e.y = lerp_d(a.y, b.y, seg_t);
    e.z = lerp_d(a.z, b.z, seg_t);
    e.cx = lerp_d(a.cx, b.cx, seg_t);
    e.cy = lerp_d(a.cy, b.cy, seg_t);
    e.cz = lerp_d(a.cz, b.cz, seg_t);
    e.half_width = lerp_d(a.half_width, b.half_width, seg_t);

    const double dx = b.x - a.x;
    const double dz = b.z - a.z;
    const double len = std::hypot(dx, dz);
    if (len > 1e-9) {
      e.tx = dx / len;
      e.tz = dz / len;
    } else {
      e.tx = 0.0;
      e.tz = 1.0;
    }
    return e;
  }

  // Signed horizontal curvature (1/m): positive when turning right (+X when facing +Z).
  double curvature_at(double raw_s, double chord_m = 8.0) const {
    if (empty()) return 0.0;
    const double chord = std::min(chord_m, std::max(1.5, total_length * 0.15));
    const double s_mid = normalize_s(raw_s);
    const double s_prev = closed ? normalize_s(s_mid - chord) : std::max(0.0, s_mid - chord);
    const double s_next = closed ? normalize_s(s_mid + chord) : std::min(total_length, s_mid + chord);
    if (!closed && (s_mid - s_prev < 0.5 || s_next - s_mid < 0.5)) return 0.0;

    const Eval a = evaluate(s_prev);
    const Eval b = evaluate(s_mid);
    const Eval c = evaluate(s_next);

    const double ax = a.x - b.x;
    const double az = a.z - b.z;
    const double bx = c.x - b.x;
    const double bz = c.z - b.z;
    const double la = std::hypot(ax, az);
    const double lb = std::hypot(bx, bz);
    const double lc = std::hypot(c.x - a.x, c.z - a.z);
    const double denom = la * lb * lc;
    if (denom <= 1e-6) return 0.0;
    const double cross2 = ax * bz - az * bx;
    return (2.0 * cross2) / denom;
  }

  double project_xz(double x, double z) const {
    if (empty()) return 0.0;
    const size_t n = pts.size();
    const size_t seg_count = closed ? n : (n - 1);
    double best_d2 = std::numeric_limits<double>::max();
    double best_s = 0.0;

    for (size_t i = 0; i < seg_count; ++i) {
      const size_t j = (i + 1) % n;
      const double ax = pts[i].x;
      const double az = pts[i].z;
      const double dx = pts[j].x - ax;
      const double dz = pts[j].z - az;
      const double len2 = dx * dx + dz * dz;
      double t = 0.0;
      if (len2 > 1e-12) {
        t = std::clamp(((x - ax) * dx + (z - az) * dz) / len2, 0.0, 1.0);
      }
      const double px = ax + dx * t;
      const double pz = az + dz * t;
      const double ex = x - px;
      const double ez = z - pz;
      const double d2 = ex * ex + ez * ez;
      if (d2 < best_d2) {
        best_d2 = d2;
        const double seg_len = (j == 0) ? (total_length - pts[i].s) : (pts[j].s - pts[i].s);
        best_s = pts[i].s + seg_len * t;
      }
    }
    return normalize_s(best_s);
  }
};

}  // namespace carview::replay_detail
