// Hardware Xenos swizzle mapping and world texture budget helpers for
// MultiGameGpuHost (fixing swapped DXT5/BC5 channels and 4,096 texture drops).
#pragma once

#include <volk.h>

#include <array>
#include <cstdint>

namespace carview {

// Maps Xenos fetch-constant swizzle selectors (`0=R, 1=G, 2=B, 3=A, 4=ZERO, 5=ONE`)
// into a hardware `VkComponentMapping` for `VkImageViewCreateInfo::components`.
VkComponentMapping xenos_swizzle_to_vk_components(const std::array<uint8_t, 4>& swizzle);

// Returns true when `swizzle` differs from identity `{0, 1, 2, 3}`.
bool is_non_identity_xenos_swizzle(const std::array<uint8_t, 4>& swizzle);

// World texture and material set limits sized for full open-world maps (Anthem).
inline constexpr uint32_t kMultiGameMaxWorldTextures = 12288u;
inline constexpr uint32_t kMultiGameMaxWorldMatSets = 12288u;
inline constexpr uint32_t kMultiGameDescriptorMaxSets = 16384u;
inline constexpr uint32_t kMultiGameDescriptorMaxSamplers = 131072u;

}  // namespace carview
