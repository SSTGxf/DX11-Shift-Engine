// WebGPU (emdawnwebgpu) drop-in replacement for volk.h when building for Emscripten.
// Uses standard Khronos Vulkan 1.4 struct/enum definitions from Vulkan-Headers
// while routing every Vulkan API entry point directly into vk_wgpu_shim.cpp.
#pragma once

#include <vulkan/vulkan.h>

#ifdef __cplusplus
extern "C" {
#endif

inline VkResult volkInitialize(void) { return VK_SUCCESS; }
inline uint32_t volkGetInstanceVersion(void) { return VK_API_VERSION_1_3; }
inline void volkLoadInstance(VkInstance) {}
inline void volkLoadInstanceOnly(VkInstance) {}
inline void volkLoadDevice(VkDevice) {}

// Helper called from Renderer under SHIFT_WEBGPU instead of SDL_Vulkan_CreateSurface.
VkResult shift_wgpu_create_surface(void* sdl_window, VkSurfaceKHR* out_surface);
void shift_wgpu_set_canvas_size(uint32_t width, uint32_t height);
void shift_wgpu_get_canvas_size(uint32_t* out_width, uint32_t* out_height);
void shift_wgpu_set_tab_hidden(int hidden);
int shift_wgpu_is_tab_hidden(void);
void shift_wgpu_request_quit(void);
int shift_wgpu_poll_quit_requested(void);
void shift_wgpu_request_canvas_download(const char* filename);
void shift_wgpu_wait_frame_pacing(void);

#ifdef __cplusplus
}
#endif
