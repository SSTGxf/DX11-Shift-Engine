#pragma once

#include <array>
#include <span>
#include <vector>

#include "drive/vehicle.h"

namespace drive::detail {

// Computes angle-weighted smooth vertex normals across up-facing triangles
// (normal.y > 0.5) whose face normals agree within a ~41-degree crease limit.
// Steep/vertical faces and sharp edges keep their exact flat triangle normal.
void build_smooth_vertex_normals(std::span<const std::array<float, 3>> positions,
                                 std::vector<std::array<float, 3>>& out_normals);

// Evaluates the barycentric smooth normal at `hit_point` on triangle `tri_idx`,
// falling back to `face_normal` for steep faces or missing vertex normals.
Vec3 interpolate_smooth_normal(std::span<const std::array<float, 3>> positions,
                               std::span<const std::array<float, 3>> vertex_normals, int tri_idx, const Vec3& hit_point,
                               const Vec3& face_normal, const Vec3& ray_dir);

}  // namespace drive::detail
