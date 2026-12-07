// Reverse-Z / Forward-Z Vulkan camera projection and dynamic motion-vector sync.
#pragma once

#include <array>
#include <span>

#include "render/scene_types.h"

namespace carview {

class Renderer;

void configure_multi_game_depth_options(bool& out_reverse_z, bool& out_backface_cull);
void set_multi_game_reverse_z_active(bool enabled);
bool multi_game_reverse_z_active();

// Builds column-major perspective * look_at in left-handed world frame
// (+X right, +Y up, +Z forward) with Vulkan Y-down NDC and optional Reverse-Z.
void build_multi_game_camera_vp(const std::array<float, 3>& eye, const std::array<float, 3>& target,
                                const std::array<float, 3>& up_vec, float fovy_deg, float aspect, float near_z,
                                float far_z, bool reverse_z, float out_vp[16]);

// Feeds active vehicle OBBs to Renderer's temporal motion-vector pass.
void sync_multi_game_motion_objects(Renderer& renderer, std::span<const GpuCarPose> cars,
                                    std::span<const std::array<float, 3>> half_extents);

}  // namespace carview
