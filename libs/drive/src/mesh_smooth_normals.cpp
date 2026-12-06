#include "mesh_smooth_normals.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace drive::detail {
namespace {

constexpr float kUpNormalMinY = 0.5f;
constexpr float kCreaseCosMin = 0.75f;  // ~41.4 deg crease preserves ramps, curbs, banks, walls
constexpr double kQuantScale = 512.0;   // ~2 mm spatial welding grid
constexpr size_t kMaxFanGroup = 48;

struct CornerEntry {
  int32_t qx, qy, qz;
  uint32_t corner;
  std::array<float, 3> face_n;
  float angle;
};

bool same_key(const CornerEntry& a, const CornerEntry& b) {
  return a.qx == b.qx && a.qy == b.qy && a.qz == b.qz;
}

std::array<float, 3> sub_f(const std::array<float, 3>& a, const std::array<float, 3>& b) {
  return {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
}

float dot_f(const std::array<float, 3>& a, const std::array<float, 3>& b) {
  return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

std::array<float, 3> cross_f(const std::array<float, 3>& a, const std::array<float, 3>& b) {
  return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
}

std::array<float, 3> normalize_f(const std::array<float, 3>& v, const std::array<float, 3>& fallback) {
  const float len2 = dot_f(v, v);
  if (!(len2 > 1e-12f)) return fallback;
  const float inv = 1.0f / std::sqrt(len2);
  return {v[0] * inv, v[1] * inv, v[2] * inv};
}

float corner_angle(const std::array<float, 3>& p, const std::array<float, 3>& q, const std::array<float, 3>& r) {
  const auto e1 = normalize_f(sub_f(q, p), {1.0f, 0.0f, 0.0f});
  const auto e2 = normalize_f(sub_f(r, p), {0.0f, 1.0f, 0.0f});
  return std::acos(std::clamp(dot_f(e1, e2), -1.0f, 1.0f));
}

int32_t quantize(float v) {
  return static_cast<int32_t>(std::llround(static_cast<double>(v) * kQuantScale));
}

}  // namespace

void build_smooth_vertex_normals(std::span<const std::array<float, 3>> positions,
                                 std::vector<std::array<float, 3>>& out_normals) {
  const size_t n_tris = positions.size() / 3;
  out_normals.assign(n_tris * 3, {0.0f, 0.0f, 0.0f});
  if (n_tris == 0) return;

  std::vector<CornerEntry> entries;
  entries.reserve(n_tris * 3);

  for (size_t t = 0; t < n_tris; ++t) {
    const auto& a = positions[t * 3 + 0];
    const auto& b = positions[t * 3 + 1];
    const auto& c = positions[t * 3 + 2];
    auto fn = normalize_f(cross_f(sub_f(b, a), sub_f(c, a)), {0.0f, 0.0f, 0.0f});
    if (fn[1] < 0.0f) fn = {-fn[0], -fn[1], -fn[2]};
    if (fn[1] <= kUpNormalMinY) continue;
    const std::array<float, 3> pts[3] = {a, b, c};
    for (int ci = 0; ci < 3; ++ci) {
      const float ang = corner_angle(pts[ci], pts[(ci + 1) % 3], pts[(ci + 2) % 3]);
      entries.push_back({quantize(pts[ci][0]), quantize(pts[ci][1]), quantize(pts[ci][2]),
                         static_cast<uint32_t>(t * 3 + size_t(ci)), fn, ang});
    }
  }

  std::sort(entries.begin(), entries.end(), [](const CornerEntry& l, const CornerEntry& r) {
    if (l.qx != r.qx) return l.qx < r.qx;
    if (l.qy != r.qy) return l.qy < r.qy;
    return l.qz < r.qz;
  });

  size_t i = 0;
  while (i < entries.size()) {
    size_t j = i + 1;
    while (j < entries.size() && same_key(entries[i], entries[j])) ++j;
    const size_t count = j - i;
    if (count > kMaxFanGroup) {
      for (size_t k = i; k < j; ++k) out_normals[entries[k].corner] = entries[k].face_n;
      i = j;
      continue;
    }
    for (size_t k = i; k < j; ++k) {
      const auto& ek = entries[k];
      std::array<float, 3> sum{0.0f, 0.0f, 0.0f};
      for (size_t m = i; m < j; ++m) {
        const auto& em = entries[m];
        if (dot_f(ek.face_n, em.face_n) >= kCreaseCosMin) {
          sum[0] += em.face_n[0] * em.angle;
          sum[1] += em.face_n[1] * em.angle;
          sum[2] += em.face_n[2] * em.angle;
        }
      }
      out_normals[ek.corner] = normalize_f(sum, ek.face_n);
    }
    i = j;
  }
}

Vec3 interpolate_smooth_normal(std::span<const std::array<float, 3>> positions,
                               std::span<const std::array<float, 3>> vertex_normals, int tri_idx, const Vec3& hit_point,
                               const Vec3& face_normal, const Vec3& ray_dir) {
  const size_t base = size_t(tri_idx) * 3;
  if (tri_idx < 0 || base + 2 >= vertex_normals.size() || base + 2 >= positions.size()) return face_normal;
  if (std::fabs(face_normal.y) <= kUpNormalMinY) return face_normal;
  const auto& n0 = vertex_normals[base + 0];
  const auto& n1 = vertex_normals[base + 1];
  const auto& n2 = vertex_normals[base + 2];
  if (dot_f(n0, n0) < 0.5f || dot_f(n1, n1) < 0.5f || dot_f(n2, n2) < 0.5f) return face_normal;

  const Vec3 a{positions[base + 0][0], positions[base + 0][1], positions[base + 0][2]};
  const Vec3 b{positions[base + 1][0], positions[base + 1][1], positions[base + 1][2]};
  const Vec3 c{positions[base + 2][0], positions[base + 2][1], positions[base + 2][2]};
  const Vec3 v0 = b - a;
  const Vec3 v1 = c - a;
  const Vec3 v2 = hit_point - a;
  const double d00 = dot(v0, v0), d01 = dot(v0, v1), d11 = dot(v1, v1);
  const double d20 = dot(v2, v0), d21 = dot(v2, v1);
  const double denom = d00 * d11 - d01 * d01;
  if (!(std::fabs(denom) > 1e-12)) return face_normal;
  const double v = std::clamp((d11 * d20 - d01 * d21) / denom, 0.0, 1.0);
  const double w = std::clamp((d00 * d21 - d01 * d20) / denom, 0.0, 1.0);
  const double u = std::clamp(1.0 - v - w, 0.0, 1.0);
  Vec3 n{u * n0[0] + v * n1[0] + w * n2[0], u * n0[1] + v * n1[1] + w * n2[1], u * n0[2] + v * n1[2] + w * n2[2]};
  const double len = std::sqrt(dot(n, n));
  if (!(len > 1e-9)) return face_normal;
  n = n * (1.0 / len);
  if (dot(n, ray_dir) > 0.0) n = n * -1.0;
  return n;
}

}  // namespace drive::detail
