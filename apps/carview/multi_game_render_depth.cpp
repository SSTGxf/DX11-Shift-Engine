#include "multi_game_render_depth.h"

#include <algorithm>
#include <atomic>
#include <cmath>

#include "multi_game_asset_audit.h"
#include "renderer.h"

namespace carview {
namespace {

std::atomic<bool> g_reverse_z_active{false};

struct Vec3f {
  float x, y, z;
};

Vec3f sub(Vec3f a, Vec3f b) {
  return {a.x - b.x, a.y - b.y, a.z - b.z};
}
float dot(Vec3f a, Vec3f b) {
  return a.x * b.x + a.y * b.y + a.z * b.z;
}
Vec3f cross(Vec3f a, Vec3f b) {
  return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
Vec3f norm(Vec3f v) {
  const float len = std::sqrt(dot(v, v));
  return (len > 1e-6f) ? Vec3f{v.x / len, v.y / len, v.z / len} : Vec3f{0.0f, 0.0f, 1.0f};
}

void mat4_mul_col(const float a[16], const float b[16], float out[16]) {
  for (int c = 0; c < 4; ++c) {
    for (int r = 0; r < 4; ++r) {
      out[c * 4 + r] = a[0 * 4 + r] * b[c * 4 + 0] + a[1 * 4 + r] * b[c * 4 + 1] + a[2 * 4 + r] * b[c * 4 + 2] +
                       a[3 * 4 + r] * b[c * 4 + 3];
    }
  }
}

}  // namespace

void configure_multi_game_depth_options(bool& out_reverse_z, bool& out_backface_cull) {
  out_reverse_z = true;
  out_backface_cull = true;
  set_multi_game_reverse_z_active(true);
  auto& aud = active_multi_game_asset_audit();
  aud.reverse_z_enabled = true;
  aud.backface_cull_enabled = true;
}

void set_multi_game_reverse_z_active(bool enabled) {
  g_reverse_z_active.store(enabled, std::memory_order_relaxed);
}

bool multi_game_reverse_z_active() {
  return g_reverse_z_active.load(std::memory_order_relaxed);
}

void build_multi_game_camera_vp(const std::array<float, 3>& eye, const std::array<float, 3>& target,
                                const std::array<float, 3>& up_vec, float fovy_deg, float aspect, float near_z,
                                float far_z, bool reverse_z, float out_vp[16]) {
  constexpr float kPi = 3.14159265358979323846f;
  const Vec3f e{eye[0], eye[1], eye[2]};
  const Vec3f t{target[0], target[1], target[2]};
  const Vec3f fwd = norm(sub(t, e));
  Vec3f ref_up = norm({up_vec[0], up_vec[1], up_vec[2]});
  if (std::fabs(dot(ref_up, fwd)) > 0.995f) ref_up = {0.0f, 0.0f, 1.0f};
  // Forza game-frame is left-handed (+X right, +Y up, +Z forward).
  const Vec3f right = norm(cross(ref_up, fwd));
  const Vec3f up = cross(fwd, right);

  float view[16]{};
  view[0] = right.x;
  view[4] = right.y;
  view[8] = right.z;
  view[12] = -dot(right, e);
  view[1] = up.x;
  view[5] = up.y;
  view[9] = up.z;
  view[13] = -dot(up, e);
  view[2] = -fwd.x;
  view[6] = -fwd.y;
  view[10] = -fwd.z;
  view[14] = dot(fwd, e);
  view[3] = 0.0f;
  view[7] = 0.0f;
  view[11] = 0.0f;
  view[15] = 1.0f;

  const float safe_near = std::max(0.02f, near_z);
  const float safe_far = std::max(safe_near + 1.0f, far_z);
  const float f = 1.0f / std::tan(fovy_deg * (kPi / 180.0f) * 0.5f);
  float proj[16]{};
  proj[0] = f / std::max(aspect, 0.25f);
  proj[5] = -f;  // Vulkan Y-down NDC
  proj[11] = -1.0f;
  if (reverse_z) {
    // Reverse-Z [1..0]: maps z = near -> 1.0, z = far -> 0.0 for ~100x better depth precision.
    proj[10] = safe_near / (safe_far - safe_near);
    proj[14] = (safe_far * safe_near) / (safe_far - safe_near);
  } else {
    proj[10] = safe_far / (safe_near - safe_far);
    proj[14] = (safe_far * safe_near) / (safe_near - safe_far);
  }
  mat4_mul_col(proj, view, out_vp);
}

void sync_multi_game_motion_objects(Renderer& renderer, std::span<const GpuCarPose> cars,
                                    std::span<const std::array<float, 3>> half_extents) {
  Renderer::MotionSceneState ms{};
  const uint32_t count = uint32_t(std::min<size_t>(cars.size(), Renderer::MotionSceneState::kMaxDynamicCars));
  ms.dynamic_car_count = count;
  for (uint32_t i = 0; i < count; ++i) {
    const auto& c = cars[i];
    const std::array<float, 3> he =
        (i < half_extents.size()) ? half_extents[i] : std::array<float, 3>{0.95f, 0.68f, 2.25f};
    const drive::Vec3 rx = drive::rotate(c.orientation, {1.0, 0.0, 0.0});
    const drive::Vec3 ry = drive::rotate(c.orientation, {0.0, 1.0, 0.0});
    const drive::Vec3 rz = drive::rotate(c.orientation, {0.0, 0.0, 1.0});
    auto& dst = ms.dynamic_cars[i];
    dst.model_id = uintptr_t(i + 1u);
    const float m[16] = {
        float(rx.x),         float(rx.y),         float(rx.z),         0.0f,
        float(ry.x),         float(ry.y),         float(ry.z),         0.0f,
        float(rz.x),         float(rz.y),         float(rz.z),         0.0f,
        float(c.position.x), float(c.position.y), float(c.position.z), 1.0f,
    };
    for (int k = 0; k < 16; ++k) dst.model[k] = m[k];
    dst.bmin[0] = -he[0];
    dst.bmin[1] = 0.0f;
    dst.bmin[2] = -he[2];
    dst.bmax[0] = he[0];
    dst.bmax[1] = he[1] * 2.0f;
    dst.bmax[2] = he[2];
  }
  renderer.set_motion_scene(ms);
}

void mat4_mul_col(const float a[16], const float b[16], float out[16]) {
  for (int c = 0; c < 4; ++c) {
    for (int r = 0; r < 4; ++r) {
      out[c * 4 + r] = a[0 * 4 + r] * b[c * 4 + 0] + a[1 * 4 + r] * b[c * 4 + 1] + a[2 * 4 + r] * b[c * 4 + 2] +
                       a[3 * 4 + r] * b[c * 4 + 3];
    }
  }
}

}  // namespace carview
