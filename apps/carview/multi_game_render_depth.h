// Reverse-Z / Forward-Z Vulkan camera projection and dynamic motion-vector
// synchronization for multi-game titles (FH2 / FM3 / FM4).
#pragma once

#include <array>
#include <span>

#include "multi_game_gpu.h"

namespace carview {

class Renderer;

// Configures Renderer::Options for Reverse-Z + backface culling and records
// the active depth flags in the Wave-A asset integrity audit.
void configure_multi_game_depth_options(bool& out_reverse_z, bool& out_backface_cull);

// Global toggle synchronized with `Renderer::reverse_z()` so all
// `build_vulkan_camera_vp*` callers automatically emit Reverse-Z [1..0]
// matrices when `ropts.reverse_z = true`.
void set_multi_game_reverse_z_active(bool enabled);
bool multi_game_reverse_z_active();

// Builds column-major perspective * look_at in Forza's left-handed world frame
// (+X right, +Y up, +Z forward) with Vulkan Y-down NDC and optional Reverse-Z.
void build_multi_game_camera_vp(const std::array<float, 3>& eye, const std::array<float, 3>& target,
                                const std::array<float, 3>& up_vec, float fovy_deg, float aspect, float near_z,
                                float far_z, bool reverse_z, float out_vp[16]);

// Feeds active vehicle OBBs to Renderer's temporal motion-vector pass so
// TAA / MetalFX upscalers do not ghost or shimmer moving cars.
void sync_multi_game_motion_objects(Renderer& renderer, std::span<const GpuCarPose> cars,
                                    std::span<const std::array<float, 3>> half_extents);

}  // namespace carview
