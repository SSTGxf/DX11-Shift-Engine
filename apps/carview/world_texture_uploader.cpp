#include "world_texture_uploader.h"

namespace carview {
namespace {

VkComponentSwizzle map_xenos_channel(uint8_t sel) {
  switch (sel) {
    case 0u:
      return VK_COMPONENT_SWIZZLE_R;
    case 1u:
      return VK_COMPONENT_SWIZZLE_G;
    case 2u:
      return VK_COMPONENT_SWIZZLE_B;
    case 3u:
      return VK_COMPONENT_SWIZZLE_A;
    case 4u:
      return VK_COMPONENT_SWIZZLE_ZERO;
    case 5u:
      return VK_COMPONENT_SWIZZLE_ONE;
    default:
      return VK_COMPONENT_SWIZZLE_IDENTITY;
  }
}

}  // namespace

VkComponentMapping xenos_swizzle_to_vk_components(const std::array<uint8_t, 4>& swizzle) {
  return VkComponentMapping{
      map_xenos_channel(swizzle[0]),
      map_xenos_channel(swizzle[1]),
      map_xenos_channel(swizzle[2]),
      map_xenos_channel(swizzle[3]),
  };
}

bool is_non_identity_xenos_swizzle(const std::array<uint8_t, 4>& swizzle) {
  return swizzle[0] != 0u || swizzle[1] != 1u || swizzle[2] != 2u || swizzle[3] != 3u;
}

}  // namespace carview
