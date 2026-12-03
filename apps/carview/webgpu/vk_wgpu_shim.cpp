// Native WebGPU (emdawnwebgpu) backend for Shift Engine's Vulkan 1.3 dynamic-rendering
// and VMA resource layer under Emscripten.
//
// Maps Shift Engine's 40 WGSL shaders (generated from apps/carview/shaders/*.{vert,frag}
// via tools/generate-wgsl.py) directly onto WebGPU with:
//   - @group(0): frame/pass bindings (UBO/SSBO at binding B; split textures at B, samplers at B+16)
//   - @group(1): material bindings (textures at B, samplers at B+16; glow_tex[7] at B..B+6 + B+16)
//   - @group(2): global dynamic-offset push-constant uniform ring (256-byte aligned, single upload/frame)
//   - WGSL @id(N) override constants mapped 1:1 from VkSpecializationInfo
//   - Native BC1/BC3/BC5/BC7 textures when adapter supports texture-compression-bc
//   - Reversed-Z Depth32Float, 1x/4x MSAA, dynamic depth bias pipeline caching, and fullscreen blit
#include <volk.h>
#include <vk_mem_alloc.h>

#include <emscripten.h>
#include <emscripten/html5.h>
#include <webgpu/webgpu.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

extern "C" {
VKAPI_ATTR VkResult VKAPI_CALL vkCreateDebugUtilsMessengerEXT(VkInstance, const VkDebugUtilsMessengerCreateInfoEXT*,
                                                              const VkAllocationCallbacks*,
                                                              VkDebugUtilsMessengerEXT* pMessenger) {
  if (pMessenger) *pMessenger = VK_NULL_HANDLE;
  return VK_SUCCESS;
}
VKAPI_ATTR void VKAPI_CALL vkDestroyDebugUtilsMessengerEXT(VkInstance, VkDebugUtilsMessengerEXT,
                                                           const VkAllocationCallbacks*) {}
VKAPI_ATTR void VKAPI_CALL vkCmdSetFragmentShadingRateKHR(VkCommandBuffer, const VkExtent2D*,
                                                          const VkFragmentShadingRateCombinerOpKHR[2]) {}
}

namespace {

constexpr uint32_t kWgslMagic = 0x5747534Cu;  // 'WGSL'
constexpr uint32_t kPushAlign = 256u;
constexpr uint32_t kPushRingCapacity = 8u * 1024u * 1024u;  // 8 MiB (~32k draws/frame)

inline WGPUStringView wgpu_sv(const char* s) {
  if (!s) return WGPUStringView{nullptr, 0};
  return WGPUStringView{s, std::strlen(s)};
}
inline WGPUStringView wgpu_sv(const std::string& s) {
  return WGPUStringView{s.data(), s.size()};
}

// Yields one display frame back to the browser event loop via JSPI so OffscreenCanvas
// commits the WebGPU swapchain texture cleanly at native display refresh (60-240 Hz).
EM_ASYNC_JS(void, js_raf_yield, (), {
  if (typeof requestAnimationFrame === 'function') {
    await new Promise(resolve => requestAnimationFrame(resolve));
  } else {
    await new Promise(resolve => setTimeout(resolve, 16));
  }
});

EM_JS(void, js_query_canvas_size, (uint32_t* out_w, uint32_t* out_h), {
  let w = 1280, h = 720;
  try {
    if (typeof Module !== 'undefined' && Module['canvas']) {
      w = Module['canvas'].width || w;
      h = Module['canvas'].height || h;
    } else if (typeof document !== 'undefined') {
      const c = document.getElementById('canvas');
      if (c) {
        w = c.width || Math.round(c.clientWidth * (window.devicePixelRatio || 1)) || w;
        h = c.height || Math.round(c.clientHeight * (window.devicePixelRatio || 1)) || h;
      }
    }
  } catch (e) {}
  HEAPU32[out_w >> 2] = w > 0 ? w : 1280;
  HEAPU32[out_h >> 2] = h > 0 ? h : 720;
});

EM_JS(void, js_export_canvas_png, (const char* filename_ptr), {
  const filename = UTF8ToString(filename_ptr) || 'shift-engine-photo.png';
  try {
    let oc = null;
    if (typeof GL !== 'undefined' && GL.offscreenCanvases) {
      const entry = GL.offscreenCanvases['canvas'] || Object.values(GL.offscreenCanvases)[0];
      if (entry) oc = entry.offscreenCanvas || entry;
    }
    if (!oc && typeof Module !== 'undefined' && Module['canvas']) oc = Module['canvas'];
    if (oc && typeof oc.convertToBlob === 'function') {
      oc.convertToBlob({ type: 'image/png' }).then(b => b.arrayBuffer()).then(ab => {
        if (globalThis.__shiftChannel) {
          globalThis.__shiftChannel.postMessage({ type: 'download_png', filename, bytes: new Uint8Array(ab) });
        }
      }).catch(e => console.error('[shift-wgpu] convertToBlob failed:', e));
    }
  } catch (e) {
    console.error('[shift-wgpu] screenshot export failed:', e);
  }
});

// Software BC1/BC2/BC3/BC4/BC5 -> RGBA8 fallback for WebGPU adapters without texture-compression-bc.
bool is_srgb_bc_vk_format(VkFormat fmt) {
  return fmt == VK_FORMAT_BC1_RGB_SRGB_BLOCK || fmt == VK_FORMAT_BC1_RGBA_SRGB_BLOCK ||
         fmt == VK_FORMAT_BC2_SRGB_BLOCK || fmt == VK_FORMAT_BC3_SRGB_BLOCK || fmt == VK_FORMAT_BC7_SRGB_BLOCK;
}

void decode_bc1_block_rgba(const uint8_t* b, uint8_t px[16][4], bool force_4color) {
  const uint16_t c0 = uint16_t(b[0]) | (uint16_t(b[1]) << 8);
  const uint16_t c1 = uint16_t(b[2]) | (uint16_t(b[3]) << 8);
  uint8_t pal[4][4] = {};
  auto unpack = [](uint16_t c, uint8_t out[4]) {
    const uint8_t r = uint8_t((c >> 11) & 31);
    const uint8_t g = uint8_t((c >> 5) & 63);
    const uint8_t bl = uint8_t(c & 31);
    out[0] = uint8_t((r << 3) | (r >> 2));
    out[1] = uint8_t((g << 2) | (g >> 4));
    out[2] = uint8_t((bl << 3) | (bl >> 2));
    out[3] = 255;
  };
  unpack(c0, pal[0]);
  unpack(c1, pal[1]);
  if (force_4color || c0 > c1) {
    for (int k = 0; k < 3; ++k) {
      pal[2][k] = uint8_t((2 * pal[0][k] + pal[1][k] + 1) / 3);
      pal[3][k] = uint8_t((pal[0][k] + 2 * pal[1][k] + 1) / 3);
    }
    pal[2][3] = pal[3][3] = 255;
  } else {
    for (int k = 0; k < 3; ++k) pal[2][k] = uint8_t((pal[0][k] + pal[1][k]) / 2);
    pal[2][3] = 255;
    pal[3][3] = 0;
  }
  const uint32_t idx =
      uint32_t(b[4]) | (uint32_t(b[5]) << 8) | (uint32_t(b[6]) << 16) | (uint32_t(b[7]) << 24);
  for (int i = 0; i < 16; ++i) std::memcpy(px[i], pal[(idx >> (2 * i)) & 3], 4);
}

void decode_bc4_channel(const uint8_t* b, uint8_t out[16]) {
  const uint8_t a0 = b[0], a1 = b[1];
  uint8_t pal[8];
  pal[0] = a0;
  pal[1] = a1;
  if (a0 > a1) {
    for (int k = 1; k < 7; ++k) pal[k + 1] = uint8_t(((7 - k) * a0 + k * a1 + 3) / 7);
  } else {
    for (int k = 1; k < 5; ++k) pal[k + 1] = uint8_t(((5 - k) * a0 + k * a1 + 2) / 5);
    pal[6] = 0;
    pal[7] = 255;
  }
  uint64_t bits = 0;
  for (int k = 0; k < 6; ++k) bits |= uint64_t(b[2 + k]) << (8 * k);
  for (int i = 0; i < 16; ++i) out[i] = pal[(bits >> (3 * i)) & 7];
}

void decode_bc_slice_to_rgba8(VkFormat fmt, const uint8_t* src, size_t src_len, uint32_t w, uint32_t h,
                              uint32_t blocks_x, uint32_t blocks_y, uint32_t bpb, std::vector<uint8_t>& out_rgba) {
  out_rgba.assign(size_t(w) * size_t(h) * 4u, 255u);
  const uint32_t bx_n = std::min(blocks_x, (w + 3u) / 4u);
  const uint32_t by_n = std::min(blocks_y, (h + 3u) / 4u);
  for (uint32_t by = 0; by < by_n; ++by) {
    for (uint32_t bx = 0; bx < bx_n; ++bx) {
      const size_t boff = (size_t(by) * blocks_x + bx) * bpb;
      if (boff + bpb > src_len) continue;
      const uint8_t* b = src + boff;
      uint8_t px[16][4];
      switch (fmt) {
        case VK_FORMAT_BC1_RGB_UNORM_BLOCK:
        case VK_FORMAT_BC1_RGB_SRGB_BLOCK:
          decode_bc1_block_rgba(b, px, true);
          for (int i = 0; i < 16; ++i) px[i][3] = 255;
          break;
        case VK_FORMAT_BC1_RGBA_UNORM_BLOCK:
        case VK_FORMAT_BC1_RGBA_SRGB_BLOCK:
          decode_bc1_block_rgba(b, px, false);
          break;
        case VK_FORMAT_BC2_UNORM_BLOCK:
        case VK_FORMAT_BC2_SRGB_BLOCK:
          decode_bc1_block_rgba(b + 8, px, true);
          for (int i = 0; i < 16; ++i) px[i][3] = uint8_t(((b[i / 2] >> ((i & 1) * 4)) & 15) * 17);
          break;
        case VK_FORMAT_BC3_UNORM_BLOCK:
        case VK_FORMAT_BC3_SRGB_BLOCK: {
          decode_bc1_block_rgba(b + 8, px, true);
          uint8_t a[16];
          decode_bc4_channel(b, a);
          for (int i = 0; i < 16; ++i) px[i][3] = a[i];
          break;
        }
        case VK_FORMAT_BC4_UNORM_BLOCK:
        case VK_FORMAT_BC4_SNORM_BLOCK: {
          uint8_t r[16];
          decode_bc4_channel(b, r);
          for (int i = 0; i < 16; ++i) {
            px[i][0] = px[i][1] = px[i][2] = r[i];
            px[i][3] = 255;
          }
          break;
        }
        case VK_FORMAT_BC5_UNORM_BLOCK:
        case VK_FORMAT_BC5_SNORM_BLOCK: {
          uint8_t r[16], g[16];
          decode_bc4_channel(b, r);
          decode_bc4_channel(b + 8, g);
          for (int i = 0; i < 16; ++i) {
            px[i][0] = r[i];
            px[i][1] = g[i];
            px[i][2] = 0;
            px[i][3] = 255;
          }
          break;
        }
        default:
          for (int i = 0; i < 16; ++i) {
            px[i][0] = px[i][1] = px[i][2] = 128;
            px[i][3] = 255;
          }
          break;
      }
      for (int i = 0; i < 16; ++i) {
        const uint32_t x = bx * 4u + uint32_t(i % 4);
        const uint32_t y = by * 4u + uint32_t(i / 4);
        if (x < w && y < h) std::memcpy(&out_rgba[(size_t(y) * w + x) * 4u], px[i], 4);
      }
    }
  }
}

bool is_wgpu_renderable_format(WGPUTextureFormat fmt, bool rg11b10_renderable) {
  switch (fmt) {
    case WGPUTextureFormat_R8Unorm:
    case WGPUTextureFormat_RG8Unorm:
    case WGPUTextureFormat_RGBA8Unorm:
    case WGPUTextureFormat_RGBA8UnormSrgb:
    case WGPUTextureFormat_BGRA8Unorm:
    case WGPUTextureFormat_BGRA8UnormSrgb:
    case WGPUTextureFormat_RGB10A2Unorm:
    case WGPUTextureFormat_R16Float:
    case WGPUTextureFormat_RG16Float:
    case WGPUTextureFormat_RGBA16Float:
    case WGPUTextureFormat_R32Float:
    case WGPUTextureFormat_RG32Float:
    case WGPUTextureFormat_RGBA32Float:
    case WGPUTextureFormat_Depth16Unorm:
    case WGPUTextureFormat_Depth32Float:
    case WGPUTextureFormat_Depth24PlusStencil8:
    case WGPUTextureFormat_Depth32FloatStencil8:
      return true;
    case WGPUTextureFormat_RG11B10Ufloat:
      return rg11b10_renderable;
    default:
      return false;
  }
}

// ---------------------------------------------------------------------------
// Format & Enum Conversions
// ---------------------------------------------------------------------------

bool is_depth_vk_format(VkFormat fmt) {
  return fmt == VK_FORMAT_D32_SFLOAT || fmt == VK_FORMAT_D24_UNORM_S8_UINT ||
         fmt == VK_FORMAT_D16_UNORM || fmt == VK_FORMAT_D32_SFLOAT_S8_UINT;
}

bool is_bc_vk_format(VkFormat fmt) {
  switch (fmt) {
    case VK_FORMAT_BC1_RGB_UNORM_BLOCK:
    case VK_FORMAT_BC1_RGB_SRGB_BLOCK:
    case VK_FORMAT_BC1_RGBA_UNORM_BLOCK:
    case VK_FORMAT_BC1_RGBA_SRGB_BLOCK:
    case VK_FORMAT_BC2_UNORM_BLOCK:
    case VK_FORMAT_BC2_SRGB_BLOCK:
    case VK_FORMAT_BC3_UNORM_BLOCK:
    case VK_FORMAT_BC3_SRGB_BLOCK:
    case VK_FORMAT_BC4_UNORM_BLOCK:
    case VK_FORMAT_BC4_SNORM_BLOCK:
    case VK_FORMAT_BC5_UNORM_BLOCK:
    case VK_FORMAT_BC5_SNORM_BLOCK:
    case VK_FORMAT_BC7_UNORM_BLOCK:
    case VK_FORMAT_BC7_SRGB_BLOCK:
      return true;
    default:
      return false;
  }
}

WGPUTextureFormat vk_to_wgpu_format(VkFormat fmt) {
  switch (fmt) {
    case VK_FORMAT_R8_UNORM: return WGPUTextureFormat_R8Unorm;
    case VK_FORMAT_R8_SNORM: return WGPUTextureFormat_R8Snorm;
    case VK_FORMAT_R8G8_UNORM: return WGPUTextureFormat_RG8Unorm;
    case VK_FORMAT_R8G8_SNORM: return WGPUTextureFormat_RG8Snorm;
    case VK_FORMAT_R8G8B8A8_UNORM: return WGPUTextureFormat_RGBA8Unorm;
    case VK_FORMAT_R8G8B8A8_SRGB: return WGPUTextureFormat_RGBA8UnormSrgb;
    case VK_FORMAT_B8G8R8A8_UNORM: return WGPUTextureFormat_BGRA8Unorm;
    case VK_FORMAT_B8G8R8A8_SRGB: return WGPUTextureFormat_BGRA8UnormSrgb;
    case VK_FORMAT_A2B10G10R10_UNORM_PACK32: return WGPUTextureFormat_RGB10A2Unorm;
    case VK_FORMAT_R16_SFLOAT: return WGPUTextureFormat_R16Float;
    case VK_FORMAT_R16G16_SFLOAT: return WGPUTextureFormat_RG16Float;
    case VK_FORMAT_R16G16B16A16_SFLOAT: return WGPUTextureFormat_RGBA16Float;
    case VK_FORMAT_R32_SFLOAT: return WGPUTextureFormat_R32Float;
    case VK_FORMAT_R32G32_SFLOAT: return WGPUTextureFormat_RG32Float;
    case VK_FORMAT_R32G32B32A32_SFLOAT: return WGPUTextureFormat_RGBA32Float;
    case VK_FORMAT_B10G11R11_UFLOAT_PACK32: return WGPUTextureFormat_RG11B10Ufloat;
    case VK_FORMAT_D16_UNORM: return WGPUTextureFormat_Depth16Unorm;
    case VK_FORMAT_D32_SFLOAT: return WGPUTextureFormat_Depth32Float;
    case VK_FORMAT_D24_UNORM_S8_UINT: return WGPUTextureFormat_Depth24PlusStencil8;
    case VK_FORMAT_D32_SFLOAT_S8_UINT: return WGPUTextureFormat_Depth32FloatStencil8;
    case VK_FORMAT_BC1_RGB_UNORM_BLOCK:
    case VK_FORMAT_BC1_RGBA_UNORM_BLOCK: return WGPUTextureFormat_BC1RGBAUnorm;
    case VK_FORMAT_BC1_RGB_SRGB_BLOCK:
    case VK_FORMAT_BC1_RGBA_SRGB_BLOCK: return WGPUTextureFormat_BC1RGBAUnormSrgb;
    case VK_FORMAT_BC2_UNORM_BLOCK: return WGPUTextureFormat_BC2RGBAUnorm;
    case VK_FORMAT_BC2_SRGB_BLOCK: return WGPUTextureFormat_BC2RGBAUnormSrgb;
    case VK_FORMAT_BC3_UNORM_BLOCK: return WGPUTextureFormat_BC3RGBAUnorm;
    case VK_FORMAT_BC3_SRGB_BLOCK: return WGPUTextureFormat_BC3RGBAUnormSrgb;
    case VK_FORMAT_BC4_UNORM_BLOCK: return WGPUTextureFormat_BC4RUnorm;
    case VK_FORMAT_BC4_SNORM_BLOCK: return WGPUTextureFormat_BC4RSnorm;
    case VK_FORMAT_BC5_UNORM_BLOCK: return WGPUTextureFormat_BC5RGUnorm;
    case VK_FORMAT_BC5_SNORM_BLOCK: return WGPUTextureFormat_BC5RGSnorm;
    case VK_FORMAT_BC7_UNORM_BLOCK: return WGPUTextureFormat_BC7RGBAUnorm;
    case VK_FORMAT_BC7_SRGB_BLOCK: return WGPUTextureFormat_BC7RGBAUnormSrgb;
    default: return WGPUTextureFormat_RGBA8Unorm;
  }
}

VkFormat wgpu_to_vk_format(WGPUTextureFormat fmt) {
  switch (fmt) {
    case WGPUTextureFormat_BGRA8Unorm: return VK_FORMAT_B8G8R8A8_UNORM;
    case WGPUTextureFormat_BGRA8UnormSrgb: return VK_FORMAT_B8G8R8A8_SRGB;
    case WGPUTextureFormat_RGBA8Unorm: return VK_FORMAT_R8G8B8A8_UNORM;
    case WGPUTextureFormat_RGBA8UnormSrgb: return VK_FORMAT_R8G8B8A8_SRGB;
    case WGPUTextureFormat_RGBA16Float: return VK_FORMAT_R16G16B16A16_SFLOAT;
    case WGPUTextureFormat_RG11B10Ufloat: return VK_FORMAT_B10G11R11_UFLOAT_PACK32;
    case WGPUTextureFormat_Depth32Float: return VK_FORMAT_D32_SFLOAT;
    default: return VK_FORMAT_B8G8R8A8_UNORM;
  }
}

void format_block_metrics(VkFormat fmt, uint32_t& block_w, uint32_t& block_h, uint32_t& bytes_per_block) {
  switch (fmt) {
    case VK_FORMAT_BC1_RGB_UNORM_BLOCK:
    case VK_FORMAT_BC1_RGB_SRGB_BLOCK:
    case VK_FORMAT_BC1_RGBA_UNORM_BLOCK:
    case VK_FORMAT_BC1_RGBA_SRGB_BLOCK:
    case VK_FORMAT_BC4_UNORM_BLOCK:
    case VK_FORMAT_BC4_SNORM_BLOCK:
      block_w = 4; block_h = 4; bytes_per_block = 8; return;
    case VK_FORMAT_BC2_UNORM_BLOCK:
    case VK_FORMAT_BC2_SRGB_BLOCK:
    case VK_FORMAT_BC3_UNORM_BLOCK:
    case VK_FORMAT_BC3_SRGB_BLOCK:
    case VK_FORMAT_BC5_UNORM_BLOCK:
    case VK_FORMAT_BC5_SNORM_BLOCK:
    case VK_FORMAT_BC7_UNORM_BLOCK:
    case VK_FORMAT_BC7_SRGB_BLOCK:
      block_w = 4; block_h = 4; bytes_per_block = 16; return;
    case VK_FORMAT_R8_UNORM:
    case VK_FORMAT_R8_SNORM:
      block_w = 1; block_h = 1; bytes_per_block = 1; return;
    case VK_FORMAT_R8G8_UNORM:
    case VK_FORMAT_R8G8_SNORM:
    case VK_FORMAT_R16_SFLOAT:
    case VK_FORMAT_D16_UNORM:
      block_w = 1; block_h = 1; bytes_per_block = 2; return;
    case VK_FORMAT_R16G16B16A16_SFLOAT:
    case VK_FORMAT_R32G32_SFLOAT:
      block_w = 1; block_h = 1; bytes_per_block = 8; return;
    case VK_FORMAT_R32G32B32A32_SFLOAT:
      block_w = 1; block_h = 1; bytes_per_block = 16; return;
    default:
      block_w = 1; block_h = 1; bytes_per_block = 4; return;
  }
}

WGPUVertexFormat vk_to_wgpu_vertex_format(VkFormat fmt) {
  switch (fmt) {
    case VK_FORMAT_R32_SFLOAT: return WGPUVertexFormat_Float32;
    case VK_FORMAT_R32G32_SFLOAT: return WGPUVertexFormat_Float32x2;
    case VK_FORMAT_R32G32B32_SFLOAT: return WGPUVertexFormat_Float32x3;
    case VK_FORMAT_R32G32B32A32_SFLOAT: return WGPUVertexFormat_Float32x4;
    case VK_FORMAT_R32G32B32A32_UINT: return WGPUVertexFormat_Uint32x4;
    case VK_FORMAT_R32G32B32A32_SINT: return WGPUVertexFormat_Sint32x4;
    case VK_FORMAT_R16G16_UNORM: return WGPUVertexFormat_Unorm16x2;
    case VK_FORMAT_R16G16_SNORM: return WGPUVertexFormat_Snorm16x2;
    case VK_FORMAT_R16G16_SFLOAT: return WGPUVertexFormat_Float16x2;
    case VK_FORMAT_R16G16B16A16_SNORM: return WGPUVertexFormat_Snorm16x4;
    case VK_FORMAT_R16G16B16A16_UNORM: return WGPUVertexFormat_Unorm16x4;
    case VK_FORMAT_R16G16B16A16_SINT: return WGPUVertexFormat_Sint16x4;
    case VK_FORMAT_R16G16B16A16_UINT: return WGPUVertexFormat_Uint16x4;
    case VK_FORMAT_R16G16B16A16_SFLOAT: return WGPUVertexFormat_Float16x4;
    case VK_FORMAT_R8G8B8A8_UNORM: return WGPUVertexFormat_Unorm8x4;
    case VK_FORMAT_R8G8B8A8_SNORM: return WGPUVertexFormat_Snorm8x4;
    case VK_FORMAT_R8G8B8A8_UINT: return WGPUVertexFormat_Uint8x4;
    case VK_FORMAT_R8G8B8A8_SINT: return WGPUVertexFormat_Sint8x4;
    default: return WGPUVertexFormat_Float32x4;
  }
}

WGPUCompareFunction vk_to_wgpu_compare(VkCompareOp op) {
  switch (op) {
    case VK_COMPARE_OP_NEVER: return WGPUCompareFunction_Never;
    case VK_COMPARE_OP_LESS: return WGPUCompareFunction_Less;
    case VK_COMPARE_OP_EQUAL: return WGPUCompareFunction_Equal;
    case VK_COMPARE_OP_LESS_OR_EQUAL: return WGPUCompareFunction_LessEqual;
    case VK_COMPARE_OP_GREATER: return WGPUCompareFunction_Greater;
    case VK_COMPARE_OP_NOT_EQUAL: return WGPUCompareFunction_NotEqual;
    case VK_COMPARE_OP_GREATER_OR_EQUAL: return WGPUCompareFunction_GreaterEqual;
    case VK_COMPARE_OP_ALWAYS: return WGPUCompareFunction_Always;
    default: return WGPUCompareFunction_Always;
  }
}

WGPUBlendFactor vk_to_wgpu_blend_factor(VkBlendFactor f) {
  switch (f) {
    case VK_BLEND_FACTOR_ZERO: return WGPUBlendFactor_Zero;
    case VK_BLEND_FACTOR_ONE: return WGPUBlendFactor_One;
    case VK_BLEND_FACTOR_SRC_COLOR: return WGPUBlendFactor_Src;
    case VK_BLEND_FACTOR_ONE_MINUS_SRC_COLOR: return WGPUBlendFactor_OneMinusSrc;
    case VK_BLEND_FACTOR_SRC_ALPHA: return WGPUBlendFactor_SrcAlpha;
    case VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA: return WGPUBlendFactor_OneMinusSrcAlpha;
    case VK_BLEND_FACTOR_DST_COLOR: return WGPUBlendFactor_Dst;
    case VK_BLEND_FACTOR_ONE_MINUS_DST_COLOR: return WGPUBlendFactor_OneMinusDst;
    case VK_BLEND_FACTOR_DST_ALPHA: return WGPUBlendFactor_DstAlpha;
    case VK_BLEND_FACTOR_ONE_MINUS_DST_ALPHA: return WGPUBlendFactor_OneMinusDstAlpha;
    case VK_BLEND_FACTOR_CONSTANT_COLOR:
    case VK_BLEND_FACTOR_CONSTANT_ALPHA: return WGPUBlendFactor_Constant;
    case VK_BLEND_FACTOR_ONE_MINUS_CONSTANT_COLOR:
    case VK_BLEND_FACTOR_ONE_MINUS_CONSTANT_ALPHA: return WGPUBlendFactor_OneMinusConstant;
    case VK_BLEND_FACTOR_SRC_ALPHA_SATURATE: return WGPUBlendFactor_SrcAlphaSaturated;
    default: return WGPUBlendFactor_One;
  }
}

WGPUBlendOperation vk_to_wgpu_blend_op(VkBlendOp op) {
  switch (op) {
    case VK_BLEND_OP_ADD: return WGPUBlendOperation_Add;
    case VK_BLEND_OP_SUBTRACT: return WGPUBlendOperation_Subtract;
    case VK_BLEND_OP_REVERSE_SUBTRACT: return WGPUBlendOperation_ReverseSubtract;
    case VK_BLEND_OP_MIN: return WGPUBlendOperation_Min;
    case VK_BLEND_OP_MAX: return WGPUBlendOperation_Max;
    default: return WGPUBlendOperation_Add;
  }
}

WGPUAddressMode vk_to_wgpu_address(VkSamplerAddressMode m) {
  switch (m) {
    case VK_SAMPLER_ADDRESS_MODE_REPEAT: return WGPUAddressMode_Repeat;
    case VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT: return WGPUAddressMode_MirrorRepeat;
    case VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE:
    case VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER:
    default: return WGPUAddressMode_ClampToEdge;
  }
}

// ---------------------------------------------------------------------------
// WGSL Reflection (extracts @group/@binding types and @id overrides)
// ---------------------------------------------------------------------------

enum class WgslVarKind : uint8_t {
  kUniform = 0,
  kReadOnlyStorage,
  kTex2D,
  kTex2DUnfilterable,
  kTexCube,
  kTex3D,
  kTexDepth2D,
  kSamplerFiltering,
  kSamplerNonFiltering,
  kSamplerComparison,
};

struct WgslBindingInfo {
  uint32_t group = 0;
  uint32_t binding = 0;
  WgslVarKind kind = WgslVarKind::kUniform;
};

enum class WgslOverrideType : uint8_t { kBool = 0, kI32, kU32, kF32 };

struct WgslOverrideInfo {
  uint32_t id = 0;
  WgslOverrideType type = WgslOverrideType::kBool;
};

bool is_unfilterable_depth_name(std::string_view name) {
  return name.find("depth_tex") != std::string_view::npos ||
         name.find("scene_depth") != std::string_view::npos ||
         name.find("shadow_depth_raw") != std::string_view::npos ||
         name.find("hiz_tex") != std::string_view::npos;
}

void parse_wgsl_reflection(std::string_view src, std::vector<WgslBindingInfo>& out_bindings,
                           std::vector<WgslOverrideInfo>& out_overrides) {
  out_bindings.clear();
  out_overrides.clear();
  size_t pos = 0;
  const size_t n = src.size();

  auto skip_ws = [&](size_t& p) {
    while (p < n && (src[p] == ' ' || src[p] == '\t' || src[p] == '\r' || src[p] == '\n')) ++p;
  };
  auto read_u32 = [&](size_t& p, uint32_t& out) -> bool {
    skip_ws(p);
    if (p >= n || !std::isdigit(static_cast<unsigned char>(src[p]))) return false;
    uint32_t v = 0;
    while (p < n && std::isdigit(static_cast<unsigned char>(src[p]))) {
      v = v * 10u + uint32_t(src[p] - '0');
      ++p;
    }
    out = v;
    return true;
  };

  while (pos < n) {
    // Parse @id(N) override name: type
    if (src.compare(pos, 4, "@id(") == 0) {
      size_t p = pos + 4;
      uint32_t id = 0;
      if (read_u32(p, id)) {
        size_t colon = src.find(':', p);
        size_t semi = src.find(';', p);
        if (colon != std::string_view::npos && semi != std::string_view::npos && colon < semi) {
          std::string_view ty = src.substr(colon + 1, semi - colon - 1);
          WgslOverrideType ot = WgslOverrideType::kBool;
          if (ty.find("bool") != std::string_view::npos) ot = WgslOverrideType::kBool;
          else if (ty.find("i32") != std::string_view::npos) ot = WgslOverrideType::kI32;
          else if (ty.find("u32") != std::string_view::npos) ot = WgslOverrideType::kU32;
          else if (ty.find("f32") != std::string_view::npos) ot = WgslOverrideType::kF32;
          out_overrides.push_back({id, ot});
          pos = semi + 1;
          continue;
        }
      }
    }

    // Parse @group(G) @binding(B) var... name: type;
    if (src.compare(pos, 7, "@group(") == 0) {
      size_t p = pos + 7;
      uint32_t g = 0, b = 0;
      if (read_u32(p, g)) {
        size_t bpos = src.find("@binding(", p);
        size_t semi = src.find(';', p);
        if (bpos != std::string_view::npos && semi != std::string_view::npos && bpos < semi) {
          size_t bp = bpos + 9;
          if (read_u32(bp, b)) {
            std::string_view decl = src.substr(bp, semi - bp);
            size_t colon = decl.find(':');
            if (colon != std::string_view::npos) {
              std::string_view lhs = decl.substr(0, colon);
              std::string_view rhs = decl.substr(colon + 1);
              WgslVarKind kind = WgslVarKind::kUniform;
              if (lhs.find("var<uniform>") != std::string_view::npos) {
                kind = WgslVarKind::kUniform;
              } else if (lhs.find("var<storage") != std::string_view::npos) {
                kind = WgslVarKind::kReadOnlyStorage;
              } else if (rhs.find("texture_depth_2d") != std::string_view::npos) {
                kind = WgslVarKind::kTexDepth2D;
              } else if (rhs.find("texture_cube") != std::string_view::npos) {
                kind = WgslVarKind::kTexCube;
              } else if (rhs.find("texture_3d") != std::string_view::npos) {
                kind = WgslVarKind::kTex3D;
              } else if (rhs.find("texture_2d") != std::string_view::npos) {
                const bool is_inspector = src.find("InspectorPush") != std::string_view::npos;
                const bool unfilt = is_unfilterable_depth_name(lhs) ||
                                    (is_inspector && lhs.find("src_tex") != std::string_view::npos);
                kind = unfilt ? WgslVarKind::kTex2DUnfilterable : WgslVarKind::kTex2D;
              } else if (rhs.find("sampler_comparison") != std::string_view::npos) {
                kind = WgslVarKind::kSamplerComparison;
              } else if (rhs.find("sampler") != std::string_view::npos) {
                const bool is_inspector = src.find("InspectorPush") != std::string_view::npos;
                const bool unfilt = is_unfilterable_depth_name(lhs) ||
                                    (is_inspector && lhs.find("src_tex") != std::string_view::npos);
                kind = unfilt ? WgslVarKind::kSamplerNonFiltering : WgslVarKind::kSamplerFiltering;
              }
              out_bindings.push_back({g, b, kind});
              pos = semi + 1;
              continue;
            }
          }
        }
      }
    }
    ++pos;
  }
}

// ---------------------------------------------------------------------------
// Internal Shim Handle Structs
// ---------------------------------------------------------------------------

struct WgpuInstanceObj {
  WGPUInstance instance = nullptr;
  WGPUAdapter adapter = nullptr;
  WGPUSurface surface = nullptr;
  WGPUDevice device = nullptr;
  WGPUQueue queue = nullptr;
  WGPUTextureFormat preferred_surface_format = WGPUTextureFormat_BGRA8Unorm;
  WGPULimits limits{};
  std::string adapter_name = "WebGPU";
  bool bc_supported = false;
  bool depth_clip_supported = false;
  bool float32_filterable = false;
  bool rg11b10_renderable = false;
  bool timestamp_supported = false;
};

struct WgpuDeviceObj;

struct WgpuBufferObj {
  WgpuDeviceObj* dev = nullptr;
  WGPUBuffer buffer = nullptr;
  VkDeviceSize size = 0;
  VkBufferUsageFlags usage = 0;
  bool host_visible = false;
  bool mapped = false;
  bool dirty = false;
  std::vector<uint8_t> cpu_data;
  std::vector<uint8_t> last_uploaded;
};

struct WgpuImageObj {
  WgpuDeviceObj* dev = nullptr;
  WGPUTexture texture = nullptr;
  WGPUTextureView default_view = nullptr;
  uint32_t width = 1, height = 1, depth = 1;
  uint32_t mip_levels = 1, array_layers = 1, samples = 1;
  VkImageType image_type = VK_IMAGE_TYPE_2D;
  VkFormat vk_format = VK_FORMAT_R8G8B8A8_UNORM;
  WGPUTextureFormat wgpu_format = WGPUTextureFormat_RGBA8Unorm;
  WGPUTextureUsage wgpu_usage = WGPUTextureUsage_None;
  VkComponentMapping swizzle = {VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY,
                                VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY};
  bool has_custom_swizzle = false;
  bool uploaded = false;
  bool is_swapchain = false;
  bool is_cube = false;
  bool sw_bc_fallback = false;
  uint64_t est_bytes = 0;
};

bool is_non_identity_swizzle(const VkComponentMapping& m) {
  auto is_id = [](VkComponentSwizzle s, VkComponentSwizzle expected) {
    return s == VK_COMPONENT_SWIZZLE_IDENTITY || s == expected;
  };
  return !is_id(m.r, VK_COMPONENT_SWIZZLE_R) || !is_id(m.g, VK_COMPONENT_SWIZZLE_G) ||
         !is_id(m.b, VK_COMPONENT_SWIZZLE_B) || !is_id(m.a, VK_COMPONENT_SWIZZLE_A);
}

void apply_swizzle_rgba8(std::vector<uint8_t>& rgba, const VkComponentMapping& m) {
  auto pick = [](const uint8_t* p, VkComponentSwizzle s, uint8_t id_ch) -> uint8_t {
    switch (s) {
      case VK_COMPONENT_SWIZZLE_ZERO: return 0;
      case VK_COMPONENT_SWIZZLE_ONE: return 255;
      case VK_COMPONENT_SWIZZLE_R: return p[0];
      case VK_COMPONENT_SWIZZLE_G: return p[1];
      case VK_COMPONENT_SWIZZLE_B: return p[2];
      case VK_COMPONENT_SWIZZLE_A: return p[3];
      case VK_COMPONENT_SWIZZLE_IDENTITY:
      default: return p[id_ch];
    }
  };
  const size_t n = rgba.size() / 4u;
  for (size_t i = 0; i < n; ++i) {
    uint8_t* p = rgba.data() + i * 4u;
    const uint8_t orig[4] = {p[0], p[1], p[2], p[3]};
    p[0] = pick(orig, m.r, 0);
    p[1] = pick(orig, m.g, 1);
    p[2] = pick(orig, m.b, 2);
    p[3] = pick(orig, m.a, 3);
  }
}

struct WgpuImageViewObj {
  WgpuImageObj* image = nullptr;
  WGPUTextureView view = nullptr;
  VkImageViewType view_type = VK_IMAGE_VIEW_TYPE_2D;
  VkFormat vk_format = VK_FORMAT_UNDEFINED;
  uint32_t base_mip = 0, mip_count = 1;
  uint32_t base_layer = 0, layer_count = 1;
};

struct WgpuSamplerObj {
  WGPUSampler sampler = nullptr;
  WGPUSampler nearest_fallback = nullptr;
  bool is_comparison = false;
  bool is_filtering = true;
};

struct WgpuShaderModuleObj {
  WGPUShaderModule module = nullptr;
  std::string wgsl;
  std::vector<WgslBindingInfo> bindings;
  std::vector<WgslOverrideInfo> overrides;
};

struct WgpuDescBindingSpec {
  uint32_t binding = 0;
  VkDescriptorType type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
  uint32_t count = 1;
  VkShaderStageFlags stages = VK_SHADER_STAGE_ALL;
};

struct WgpuDescriptorSetLayoutObj {
  std::vector<WgpuDescBindingSpec> bindings;
};

struct WgpuPipelineLayoutObj {
  std::vector<WgpuDescriptorSetLayoutObj*> set_layouts;
  uint32_t push_constant_size = 0;
};

struct WgpuBoundResource {
  VkDescriptorType type = VK_DESCRIPTOR_TYPE_MAX_ENUM;
  WgpuBufferObj* buffer = nullptr;
  uint64_t offset = 0;
  uint64_t range = 0;
  std::vector<WgpuImageViewObj*> views;
  std::vector<WgpuSamplerObj*> samplers;
};

struct WgpuDescriptorSetObj {
  WgpuDeviceObj* dev = nullptr;
  WgpuDescriptorSetLayoutObj* layout = nullptr;
  std::unordered_map<uint32_t, WgpuBoundResource> bindings;
  uint64_t version = 1;
  std::unordered_map<WGPUBindGroupLayout, std::pair<uint64_t, WGPUBindGroup>> cache;
  // Inline 1-entry fast path to avoid hash lookup on 99.9% of draws.
  WGPUBindGroupLayout last_bgl = nullptr;
  uint64_t last_version = 0;
  WGPUBindGroup last_bg = nullptr;
  ~WgpuDescriptorSetObj() {
    for (auto& [bgl, entry] : cache) {
      if (entry.second) wgpuBindGroupRelease(entry.second);
    }
  }
};

struct WgpuBglSignatureEntry {
  uint32_t binding = 0;
  WgslVarKind kind = WgslVarKind::kUniform;
  bool dynamic_ubo = false;
  WGPUShaderStage visibility = WGPUShaderStage_Vertex | WGPUShaderStage_Fragment;
  bool operator==(const WgpuBglSignatureEntry& o) const {
    return binding == o.binding && kind == o.kind && dynamic_ubo == o.dynamic_ubo && visibility == o.visibility;
  }
};

struct WgpuBglRecord {
  std::vector<WgpuBglSignatureEntry> entries;
  WGPUBindGroupLayout bgl = nullptr;
};

struct WgpuPipelineObj {
  WgpuDeviceObj* dev = nullptr;
  WgpuPipelineLayoutObj* vk_layout = nullptr;
  WGPUPipelineLayout wgpu_layout = nullptr;
  std::array<WGPUBindGroupLayout, 2> group_bgls = {nullptr, nullptr};
  std::array<std::vector<WgpuBglSignatureEntry>, 2> group_entries;
  WGPURenderPipeline pipeline = nullptr;
  bool uses_push_constants = false;
  bool dynamic_depth_bias = false;

  // Stored creation state for lazy dynamic depth-bias variants (world decals / shadows / skids).
  // Hold ref-counted WGPUShaderModule handles directly because callers destroy VkShaderModule right after creation.
  WGPUShaderModule vs_mod = nullptr;
  WGPUShaderModule fs_mod = nullptr;
  std::vector<std::pair<std::string, double>> vs_consts;
  std::vector<std::pair<std::string, double>> fs_consts;
  std::vector<VkVertexInputBindingDescription> vb_bindings;
  std::vector<VkVertexInputAttributeDescription> vb_attribs;
  std::vector<WGPUTextureFormat> color_formats;
  std::vector<VkPipelineColorBlendAttachmentState> blend_states;
  WGPUTextureFormat depth_format = WGPUTextureFormat_Undefined;
  bool depth_test = false;
  bool depth_write = false;
  WGPUCompareFunction depth_compare = WGPUCompareFunction_Always;
  bool depth_clamp = false;
  WGPUCullMode cull_mode = WGPUCullMode_None;
  WGPUFrontFace front_face = WGPUFrontFace_CCW;
  uint32_t sample_count = 1;
  bool alpha_to_coverage = false;

  struct BiasVariant {
    int32_t constant = 0;
    float slope = 0.0f;
    WGPURenderPipeline pipeline = nullptr;
  };
  std::vector<BiasVariant> bias_variants;
};

struct WgpuSwapchainObj {
  WgpuDeviceObj* dev = nullptr;
  WGPUSurface surface = nullptr;
  uint32_t width = 1280, height = 720;
  VkFormat vk_format = VK_FORMAT_B8G8R8A8_UNORM;
  WGPUTextureFormat wgpu_format = WGPUTextureFormat_BGRA8Unorm;
  WgpuImageObj frame_image{};
  bool acquired = false;
};

struct WgpuDeviceObj {
  WgpuInstanceObj* inst = nullptr;
  WGPUDevice device = nullptr;
  WGPUQueue queue = nullptr;
  std::mutex mutex;

  // Global empty BGL (for unused @group(1) when @group(2) holds push constants)
  // and global push-constant BGL + ring buffer.
  WGPUBindGroupLayout empty_bgl = nullptr;
  WGPUBindGroup empty_bg = nullptr;
  WGPUBindGroupLayout push_bgl = nullptr;
  WGPUBuffer push_buf = nullptr;
  WGPUBindGroup push_bg = nullptr;
  std::vector<uint8_t> push_cpu;
  uint32_t push_cursor = 0;
  uint32_t push_high_water = 0;
  bool push_overflow_warned = false;

  // Fallback 1x1 dummy resources so incomplete Vulkan descriptor sets stay valid in WebGPU.
  WGPUTexture dummy_2d_tex = nullptr;
  WGPUTextureView dummy_2d_view = nullptr;
  WGPUTexture dummy_cube_tex = nullptr;
  WGPUTextureView dummy_cube_view = nullptr;
  WGPUTexture dummy_3d_tex = nullptr;
  WGPUTextureView dummy_3d_view = nullptr;
  WGPUTexture dummy_depth_tex = nullptr;
  WGPUTextureView dummy_depth_view = nullptr;
  WGPUSampler dummy_linear_sampler = nullptr;
  WGPUSampler dummy_nearest_sampler = nullptr;
  WGPUSampler dummy_cmp_sampler = nullptr;
  WGPUBuffer dummy_ubo = nullptr;

  // Built-in fullscreen blit resources for vkCmdBlitImage.
  WGPUShaderModule blit_shader = nullptr;
  WGPUBindGroupLayout blit_bgl = nullptr;
  WGPUPipelineLayout blit_pl = nullptr;
  std::unordered_map<uint32_t, WGPURenderPipeline> blit_pipelines;  // keyed by WGPUTextureFormat

  // Built-in fullscreen sample-0 MSAA depth resolve pass (emulates VK_RESOLVE_MODE_SAMPLE_ZERO_BIT).
  WGPUShaderModule depth_resolve_shader = nullptr;
  WGPUBindGroupLayout depth_resolve_bgl = nullptr;
  WGPUPipelineLayout depth_resolve_pl = nullptr;
  std::unordered_map<uint32_t, WGPURenderPipeline> depth_resolve_pipelines;  // keyed by WGPUTextureFormat

  // Cached BGLs + active host-visible mapped buffers for pre-submit flushing.
  std::vector<WgpuBglRecord> bgl_cache;
  std::vector<WgpuBufferObj*> host_buffers;

  // Live allocation stats for VMA telemetry (updated across streaming & render threads).
  std::atomic<uint64_t> total_alloc_bytes{0};
  std::atomic<uint32_t> total_alloc_count{0};
};

struct WgpuCommandBufferObj {
  WgpuDeviceObj* dev = nullptr;
  WGPUCommandEncoder encoder = nullptr;
  WGPURenderPassEncoder pass = nullptr;
  bool in_pass = false;
  bool has_rendered_yet = false;
  bool has_gpu_copies = false;

  // Current render pass state (deduplicated to minimize WASM->JS WebGPU crossings)
  WgpuPipelineObj* bound_pipe = nullptr;
  WGPURenderPipeline active_wgpu_pipe = nullptr;
  std::array<WgpuDescriptorSetObj*, 4> bound_sets = {nullptr, nullptr, nullptr, nullptr};
  std::array<std::array<uint32_t, 8>, 4> bound_dyn_offsets = {};
  std::array<uint8_t, 4> bound_dyn_count = {};
  uint8_t sets_dirty_mask = 0x3;
  std::array<WGPUBindGroup, 2> active_bg = {nullptr, nullptr};
  std::array<std::array<uint32_t, 8>, 2> active_dyn = {};
  std::array<uint8_t, 2> active_dyn_count = {};

  bool push_dirty = false;
  bool push_bound = false;
  alignas(16) uint8_t push_staging[256] = {};
  uint32_t push_size = 0;

  std::array<WGPUBuffer, 4> active_vb = {nullptr, nullptr, nullptr, nullptr};
  std::array<uint64_t, 4> active_vb_off = {};
  WGPUBuffer active_ib = nullptr;
  WGPUIndexFormat active_ib_fmt = WGPUIndexFormat_Undefined;
  uint64_t active_ib_off = 0;

  bool vp_valid = false;
  float vp_x = 0, vp_y = 0, vp_w = 0, vp_h = 0, vp_min_d = 0, vp_max_d = 1;
  bool sc_valid = false;
  uint32_t sc_x = 0, sc_y = 0, sc_w = 0, sc_h = 0;

  float depth_bias_const = 0.0f;
  float depth_bias_slope = 0.0f;
  bool depth_bias_dirty = false;

  uint32_t pass_w = 1, pass_h = 1;
  std::vector<WGPUTextureFormat> pass_color_formats;
  WGPUTextureFormat pass_depth_format = WGPUTextureFormat_Undefined;
  WgpuImageViewObj* pending_depth_resolve_src = nullptr;
  WgpuImageViewObj* pending_depth_resolve_dst = nullptr;

  std::vector<WGPUCommandBuffer> finished_cmds;
  std::vector<WGPUBuffer> temp_staging_buffers;
};

// Global singleton instance & canvas size (updated from JS resize events)
std::atomic<uint32_t> g_canvas_w{1280};
std::atomic<uint32_t> g_canvas_h{720};
std::atomic<int> g_tab_hidden{0};
std::atomic<int> g_quit_requested{0};
std::mutex g_download_mutex;
std::string g_pending_download_name;
WgpuInstanceObj* g_active_instance = nullptr;
WgpuDeviceObj* g_active_device = nullptr;

// ---------------------------------------------------------------------------
// Built-in Fullscreen Blit WGSL (for vkCmdBlitImage / Map Screen scaled overlay)
// ---------------------------------------------------------------------------

constexpr const char* kBlitWgsl = R"WGSL(
struct BlitParams {
  uv_min_max: vec4<f32>,
}
@group(0) @binding(0) var src_tex: texture_2d<f32>;
@group(0) @binding(1) var src_smp: sampler;
@group(0) @binding(2) var<uniform> bp: BlitParams;

struct VsOut {
  @builtin(position) pos: vec4<f32>,
  @location(0) uv: vec2<f32>,
}

@vertex
fn vs_main(@builtin(vertex_index) vid: u32) -> VsOut {
  let px = f32((vid << 1u) & 2u);
  let py = f32(vid & 2u);
  var o: VsOut;
  // WebGPU clip Y is up; py=0 -> top (+1), py=2 -> bottom (-3)
  o.pos = vec4<f32>(px * 2.0 - 1.0, 1.0 - py * 2.0, 0.0, 1.0);
  o.uv = mix(bp.uv_min_max.xy, bp.uv_min_max.zw, vec2<f32>(px, py));
  return o;
}

@fragment
fn fs_main(i: VsOut) -> @location(0) vec4<f32> {
  return textureSample(src_tex, src_smp, i.uv);
}
)WGSL";

constexpr const char* kDepthResolveWgsl = R"WGSL(
@group(0) @binding(0) var src_depth: texture_depth_multisampled_2d;

@vertex
fn vs_main(@builtin(vertex_index) vid: u32) -> @builtin(position) vec4<f32> {
  let px = f32((vid << 1u) & 2u);
  let py = f32(vid & 2u);
  return vec4<f32>(px * 2.0 - 1.0, 1.0 - py * 2.0, 0.0, 1.0);
}

@fragment
fn fs_main(@builtin(position) pos: vec4<f32>) -> @builtin(frag_depth) f32 {
  return textureLoad(src_depth, vec2<i32>(pos.xy), 0);
}
)WGSL";

// WebGPU only supports 1x and 4x MSAA (2x/8x are invalid in WebGPU).
// Clamp unsupported sample counts cleanly so image creation and pipelines
// stay consistent with VkPhysicalDeviceLimits (1 | 4).
uint32_t clamp_wgpu_sample_count(VkSampleCountFlagBits samples) {
  const uint32_t s = uint32_t(samples);
  if (s >= 4u) return 4u;
  if (s == 2u) {
    static bool warned = false;
    if (!warned) {
      warned = true;
      std::fprintf(stderr, "[webgpu] 2x MSAA is unsupported by WebGPU; clamping to 1x\n");
    }
  }
  return 1u;
}

// ---------------------------------------------------------------------------
// Device Initialization Helpers
// ---------------------------------------------------------------------------

bool ensure_wgpu_adapter_and_device(WgpuInstanceObj* inst) {
  if (inst->device) return true;

  if (!inst->instance) {
    WGPUInstanceDescriptor desc = WGPU_INSTANCE_DESCRIPTOR_INIT;
    inst->instance = wgpuCreateInstance(&desc);
    if (!inst->instance) return false;
  }

  if (!inst->adapter) {
    struct AdapterResult {
      WGPUAdapter adapter = nullptr;
      bool done = false;
    } res;
    WGPURequestAdapterOptions opts = WGPU_REQUEST_ADAPTER_OPTIONS_INIT;
    opts.powerPreference = WGPUPowerPreference_HighPerformance;
    opts.compatibleSurface = inst->surface;

    WGPURequestAdapterCallbackInfo cb = WGPU_REQUEST_ADAPTER_CALLBACK_INFO_INIT;
    cb.mode = WGPUCallbackMode_WaitAnyOnly;
    cb.userdata1 = &res;
    cb.callback = [](WGPURequestAdapterStatus status, WGPUAdapter adapter, WGPUStringView msg, void* ud1, void*) {
      auto* r = static_cast<AdapterResult*>(ud1);
      if (status == WGPURequestAdapterStatus_Success) {
        r->adapter = adapter;
      } else {
        std::fprintf(stderr, "webgpu: requestAdapter failed (%d): %.*s\n", int(status), int(msg.length),
                     msg.data ? msg.data : "");
      }
      r->done = true;
    };
    WGPUFuture fut = wgpuInstanceRequestAdapter(inst->instance, &opts, cb);
    WGPUFutureWaitInfo wi = WGPU_FUTURE_WAIT_INFO_INIT;
    wi.future = fut;
    const WGPUWaitStatus wst = wgpuInstanceWaitAny(inst->instance, 1, &wi, UINT64_MAX);
    if (wst != WGPUWaitStatus_Success || !res.adapter) {
      std::fprintf(stderr, "webgpu: requestAdapter wait status=%d adapter=%p\n", int(wst), (void*)res.adapter);
      return false;
    }
    inst->adapter = res.adapter;

    WGPUAdapterInfo info = WGPU_ADAPTER_INFO_INIT;
    if (wgpuAdapterGetInfo(inst->adapter, &info) == WGPUStatus_Success) {
      std::string name;
      if (info.device.data && info.device.length > 0) name.assign(info.device.data, info.device.length);
      else if (info.description.data && info.description.length > 0)
        name.assign(info.description.data, info.description.length);
      else if (info.vendor.data && info.vendor.length > 0) name.assign(info.vendor.data, info.vendor.length);
      inst->adapter_name = name.empty() ? "WebGPU Adapter" : ("WebGPU (" + name + ")");
      wgpuAdapterInfoFreeMembers(info);
    }

    inst->limits = WGPU_LIMITS_INIT;
    wgpuAdapterGetLimits(inst->adapter, &inst->limits);
    inst->bc_supported = wgpuAdapterHasFeature(inst->adapter, WGPUFeatureName_TextureCompressionBC) != 0;
    inst->depth_clip_supported = wgpuAdapterHasFeature(inst->adapter, WGPUFeatureName_DepthClipControl) != 0;
    inst->float32_filterable = wgpuAdapterHasFeature(inst->adapter, WGPUFeatureName_Float32Filterable) != 0;
    inst->rg11b10_renderable = wgpuAdapterHasFeature(inst->adapter, WGPUFeatureName_RG11B10UfloatRenderable) != 0;
    inst->timestamp_supported = wgpuAdapterHasFeature(inst->adapter, WGPUFeatureName_TimestampQuery) != 0;

    std::printf("webgpu: adapter='%s' bc=%d depth_clip=%d f32_filter=%d rg11b10=%d maxTex2D=%u\n",
                inst->adapter_name.c_str(), int(inst->bc_supported), int(inst->depth_clip_supported),
                int(inst->float32_filterable), int(inst->rg11b10_renderable), inst->limits.maxTextureDimension2D);
  }

  if (!inst->device) {
    std::vector<WGPUFeatureName> features;
    if (inst->bc_supported) features.push_back(WGPUFeatureName_TextureCompressionBC);
    if (inst->depth_clip_supported) features.push_back(WGPUFeatureName_DepthClipControl);
    if (inst->float32_filterable) features.push_back(WGPUFeatureName_Float32Filterable);
    if (inst->rg11b10_renderable) features.push_back(WGPUFeatureName_RG11B10UfloatRenderable);

    WGPULimits req_limits = WGPU_LIMITS_INIT;
    req_limits.maxTextureDimension2D = std::min<uint32_t>(inst->limits.maxTextureDimension2D, 8192u);
    req_limits.maxTextureArrayLayers = std::min<uint32_t>(inst->limits.maxTextureArrayLayers, 256u);
    req_limits.maxBindGroups = 4u;
    req_limits.maxBindingsPerBindGroup = std::min<uint32_t>(inst->limits.maxBindingsPerBindGroup, 1000u);
    req_limits.maxDynamicUniformBuffersPerPipelineLayout =
        std::min<uint32_t>(inst->limits.maxDynamicUniformBuffersPerPipelineLayout, 8u);
    req_limits.maxSampledTexturesPerShaderStage =
        std::min<uint32_t>(inst->limits.maxSampledTexturesPerShaderStage, 16u);
    req_limits.maxSamplersPerShaderStage = std::min<uint32_t>(inst->limits.maxSamplersPerShaderStage, 16u);
    req_limits.maxBufferSize = std::min<uint64_t>(inst->limits.maxBufferSize, 512ull * 1024ull * 1024ull);
    req_limits.maxStorageBufferBindingSize =
        uint32_t(std::min<uint64_t>(inst->limits.maxStorageBufferBindingSize, 128ull * 1024ull * 1024ull));

    WGPUDeviceDescriptor ddesc = WGPU_DEVICE_DESCRIPTOR_INIT;
    ddesc.label = wgpu_sv("ShiftEngineWebGPU");
    ddesc.requiredFeatureCount = features.size();
    ddesc.requiredFeatures = features.empty() ? nullptr : features.data();
    ddesc.requiredLimits = &req_limits;
    ddesc.uncapturedErrorCallbackInfo.callback = [](WGPUDevice const*, WGPUErrorType type, WGPUStringView msg, void*,
                                                    void*) {
      static std::atomic<uint32_t> err_count{0};
      const uint32_t n = err_count.fetch_add(1, std::memory_order_relaxed);
      if (n < 32) {
        std::fprintf(stderr, "webgpu error [%d]: %.*s\n", int(type), int(msg.length), msg.data ? msg.data : "");
      }
    };

    struct DevResult {
      WGPUDevice device = nullptr;
      bool done = false;
    } dres;
    WGPURequestDeviceCallbackInfo dcb = WGPU_REQUEST_DEVICE_CALLBACK_INFO_INIT;
    dcb.mode = WGPUCallbackMode_WaitAnyOnly;
    dcb.userdata1 = &dres;
    dcb.callback = [](WGPURequestDeviceStatus status, WGPUDevice device, WGPUStringView msg, void* ud1, void*) {
      auto* r = static_cast<DevResult*>(ud1);
      if (status == WGPURequestDeviceStatus_Success) {
        r->device = device;
      } else {
        std::fprintf(stderr, "webgpu: requestDevice failed (%d): %.*s\n", int(status), int(msg.length),
                     msg.data ? msg.data : "");
      }
      r->done = true;
    };
    WGPUFuture dfut = wgpuAdapterRequestDevice(inst->adapter, &ddesc, dcb);
    WGPUFutureWaitInfo dwi = WGPU_FUTURE_WAIT_INFO_INIT;
    dwi.future = dfut;
    const WGPUWaitStatus dwst = wgpuInstanceWaitAny(inst->instance, 1, &dwi, UINT64_MAX);
    if (dwst != WGPUWaitStatus_Success || !dres.device) {
      std::fprintf(stderr, "webgpu: requestDevice wait status=%d device=%p\n", int(dwst), (void*)dres.device);
      return false;
    }
    inst->device = dres.device;
    inst->queue = wgpuDeviceGetQueue(inst->device);
  }

  if (inst->surface && inst->adapter) {
    WGPUSurfaceCapabilities caps = WGPU_SURFACE_CAPABILITIES_INIT;
    if (wgpuSurfaceGetCapabilities(inst->surface, inst->adapter, &caps) == WGPUStatus_Success) {
      if (caps.formatCount > 0 && caps.formats) {
        inst->preferred_surface_format = caps.formats[0];
      }
      wgpuSurfaceCapabilitiesFreeMembers(caps);
    }
  }
  return true;
}

void init_device_globals(WgpuDeviceObj* d) {
  // Empty bind group layout + bind group (for unused @group(1) when @group(2) holds push constants).
  WGPUBindGroupLayoutDescriptor ebgl_d = WGPU_BIND_GROUP_LAYOUT_DESCRIPTOR_INIT;
  ebgl_d.entryCount = 0;
  d->empty_bgl = wgpuDeviceCreateBindGroupLayout(d->device, &ebgl_d);
  WGPUBindGroupDescriptor ebg_d = WGPU_BIND_GROUP_DESCRIPTOR_INIT;
  ebg_d.layout = d->empty_bgl;
  ebg_d.entryCount = 0;
  d->empty_bg = wgpuDeviceCreateBindGroup(d->device, &ebg_d);

  // Global push-constant dynamic uniform buffer ring (@group(2) @binding(0)).
  WGPUBindGroupLayoutEntry pe = WGPU_BIND_GROUP_LAYOUT_ENTRY_INIT;
  pe.binding = 0;
  pe.visibility = WGPUShaderStage_Vertex | WGPUShaderStage_Fragment;
  pe.buffer.type = WGPUBufferBindingType_Uniform;
  pe.buffer.hasDynamicOffset = WGPU_TRUE;
  pe.buffer.minBindingSize = 0;
  WGPUBindGroupLayoutDescriptor pbgl_d = WGPU_BIND_GROUP_LAYOUT_DESCRIPTOR_INIT;
  pbgl_d.entryCount = 1;
  pbgl_d.entries = &pe;
  d->push_bgl = wgpuDeviceCreateBindGroupLayout(d->device, &pbgl_d);

  WGPUBufferDescriptor pbuf_d = WGPU_BUFFER_DESCRIPTOR_INIT;
  pbuf_d.size = kPushRingCapacity;
  pbuf_d.usage = WGPUBufferUsage_Uniform | WGPUBufferUsage_CopyDst;
  d->push_buf = wgpuDeviceCreateBuffer(d->device, &pbuf_d);
  d->push_cpu.resize(kPushRingCapacity, 0);

  WGPUBindGroupEntry pge = WGPU_BIND_GROUP_ENTRY_INIT;
  pge.binding = 0;
  pge.buffer = d->push_buf;
  pge.offset = 0;
  pge.size = kPushAlign;
  WGPUBindGroupDescriptor pbg_d = WGPU_BIND_GROUP_DESCRIPTOR_INIT;
  pbg_d.layout = d->push_bgl;
  pbg_d.entryCount = 1;
  pbg_d.entries = &pge;
  d->push_bg = wgpuDeviceCreateBindGroup(d->device, &pbg_d);

  // Dummy 1x1 fallback textures & samplers so unbound slots never trigger validation errors.
  auto make_dummy_tex = [&](WGPUTextureDimension dim, WGPUTextureFormat fmt, uint32_t layers,
                            WGPUTextureViewDimension vdim, WGPUTexture& out_tex, WGPUTextureView& out_view) {
    WGPUTextureDescriptor td = WGPU_TEXTURE_DESCRIPTOR_INIT;
    td.dimension = dim;
    td.size = {1, 1, layers};
    td.mipLevelCount = 1;
    td.sampleCount = 1;
    td.format = fmt;
    td.usage = WGPUTextureUsage_TextureBinding | WGPUTextureUsage_CopyDst;
    out_tex = wgpuDeviceCreateTexture(d->device, &td);
    WGPUTextureViewDescriptor vd = WGPU_TEXTURE_VIEW_DESCRIPTOR_INIT;
    vd.format = fmt;
    vd.dimension = vdim;
    vd.mipLevelCount = 1;
    vd.arrayLayerCount = layers;
    vd.aspect = (fmt == WGPUTextureFormat_Depth32Float) ? WGPUTextureAspect_DepthOnly : WGPUTextureAspect_All;
    out_view = wgpuTextureCreateView(out_tex, &vd);
  };
  make_dummy_tex(WGPUTextureDimension_2D, WGPUTextureFormat_RGBA8Unorm, 1, WGPUTextureViewDimension_2D,
                 d->dummy_2d_tex, d->dummy_2d_view);
  make_dummy_tex(WGPUTextureDimension_2D, WGPUTextureFormat_RGBA8Unorm, 6, WGPUTextureViewDimension_Cube,
                 d->dummy_cube_tex, d->dummy_cube_view);
  make_dummy_tex(WGPUTextureDimension_3D, WGPUTextureFormat_RGBA8Unorm, 1, WGPUTextureViewDimension_3D,
                 d->dummy_3d_tex, d->dummy_3d_view);
  make_dummy_tex(WGPUTextureDimension_2D, WGPUTextureFormat_Depth32Float, 1, WGPUTextureViewDimension_2D,
                 d->dummy_depth_tex, d->dummy_depth_view);

  WGPUSamplerDescriptor sd = WGPU_SAMPLER_DESCRIPTOR_INIT;
  sd.minFilter = WGPUFilterMode_Linear;
  sd.magFilter = WGPUFilterMode_Linear;
  sd.mipmapFilter = WGPUMipmapFilterMode_Linear;
  sd.maxAnisotropy = 1;
  d->dummy_linear_sampler = wgpuDeviceCreateSampler(d->device, &sd);
  sd.minFilter = WGPUFilterMode_Nearest;
  sd.magFilter = WGPUFilterMode_Nearest;
  sd.mipmapFilter = WGPUMipmapFilterMode_Nearest;
  d->dummy_nearest_sampler = wgpuDeviceCreateSampler(d->device, &sd);
  sd.minFilter = WGPUFilterMode_Linear;
  sd.magFilter = WGPUFilterMode_Linear;
  sd.compare = WGPUCompareFunction_LessEqual;
  d->dummy_cmp_sampler = wgpuDeviceCreateSampler(d->device, &sd);

  WGPUBufferDescriptor ubo_d = WGPU_BUFFER_DESCRIPTOR_INIT;
  ubo_d.size = 4096;
  ubo_d.usage = WGPUBufferUsage_Uniform | WGPUBufferUsage_Storage | WGPUBufferUsage_CopyDst;
  d->dummy_ubo = wgpuDeviceCreateBuffer(d->device, &ubo_d);

  // Built-in fullscreen blit pipeline layout.
  WGPUShaderSourceWGSL bsrc = WGPU_SHADER_SOURCE_WGSL_INIT;
  bsrc.code = wgpu_sv(kBlitWgsl);
  WGPUShaderModuleDescriptor bsmd = WGPU_SHADER_MODULE_DESCRIPTOR_INIT;
  bsmd.nextInChain = &bsrc.chain;
  d->blit_shader = wgpuDeviceCreateShaderModule(d->device, &bsmd);

  WGPUBindGroupLayoutEntry be[3] = {
      WGPU_BIND_GROUP_LAYOUT_ENTRY_INIT,
      WGPU_BIND_GROUP_LAYOUT_ENTRY_INIT,
      WGPU_BIND_GROUP_LAYOUT_ENTRY_INIT,
  };
  be[0].binding = 0;
  be[0].visibility = WGPUShaderStage_Fragment;
  be[0].texture.sampleType = WGPUTextureSampleType_Float;
  be[0].texture.viewDimension = WGPUTextureViewDimension_2D;
  be[1].binding = 1;
  be[1].visibility = WGPUShaderStage_Fragment;
  be[1].sampler.type = WGPUSamplerBindingType_Filtering;
  be[2].binding = 2;
  be[2].visibility = WGPUShaderStage_Vertex;
  be[2].buffer.type = WGPUBufferBindingType_Uniform;
  WGPUBindGroupLayoutDescriptor bbgl = WGPU_BIND_GROUP_LAYOUT_DESCRIPTOR_INIT;
  bbgl.entryCount = 3;
  bbgl.entries = be;
  d->blit_bgl = wgpuDeviceCreateBindGroupLayout(d->device, &bbgl);
  WGPUPipelineLayoutDescriptor bpld = WGPU_PIPELINE_LAYOUT_DESCRIPTOR_INIT;
  bpld.bindGroupLayoutCount = 1;
  bpld.bindGroupLayouts = &d->blit_bgl;
  d->blit_pl = wgpuDeviceCreatePipelineLayout(d->device, &bpld);

  // Built-in fullscreen MSAA sample-0 depth resolve layout (emulates VK_RESOLVE_MODE_SAMPLE_ZERO_BIT).
  WGPUShaderSourceWGSL drsrc = WGPU_SHADER_SOURCE_WGSL_INIT;
  drsrc.code = wgpu_sv(kDepthResolveWgsl);
  WGPUShaderModuleDescriptor drsmd = WGPU_SHADER_MODULE_DESCRIPTOR_INIT;
  drsmd.nextInChain = &drsrc.chain;
  d->depth_resolve_shader = wgpuDeviceCreateShaderModule(d->device, &drsmd);

  WGPUBindGroupLayoutEntry dre = WGPU_BIND_GROUP_LAYOUT_ENTRY_INIT;
  dre.binding = 0;
  dre.visibility = WGPUShaderStage_Fragment;
  dre.texture.sampleType = WGPUTextureSampleType_Depth;
  dre.texture.viewDimension = WGPUTextureViewDimension_2D;
  dre.texture.multisampled = WGPU_TRUE;
  WGPUBindGroupLayoutDescriptor drbgl = WGPU_BIND_GROUP_LAYOUT_DESCRIPTOR_INIT;
  drbgl.entryCount = 1;
  drbgl.entries = &dre;
  d->depth_resolve_bgl = wgpuDeviceCreateBindGroupLayout(d->device, &drbgl);
  WGPUPipelineLayoutDescriptor drpld = WGPU_PIPELINE_LAYOUT_DESCRIPTOR_INIT;
  drpld.bindGroupLayoutCount = 1;
  drpld.bindGroupLayouts = &d->depth_resolve_bgl;
  d->depth_resolve_pl = wgpuDeviceCreatePipelineLayout(d->device, &drpld);
}

WGPURenderPipeline get_blit_pipeline(WgpuDeviceObj* d, WGPUTextureFormat dst_fmt) {
  auto it = d->blit_pipelines.find(uint32_t(dst_fmt));
  if (it != d->blit_pipelines.end()) return it->second;

  WGPUColorTargetState ct = WGPU_COLOR_TARGET_STATE_INIT;
  ct.format = dst_fmt;
  ct.writeMask = WGPUColorWriteMask_All;

  WGPUFragmentState fs = WGPU_FRAGMENT_STATE_INIT;
  fs.module = d->blit_shader;
  fs.entryPoint = wgpu_sv("fs_main");
  fs.targetCount = 1;
  fs.targets = &ct;

  WGPURenderPipelineDescriptor pd = WGPU_RENDER_PIPELINE_DESCRIPTOR_INIT;
  pd.layout = d->blit_pl;
  pd.vertex.module = d->blit_shader;
  pd.vertex.entryPoint = wgpu_sv("vs_main");
  pd.primitive.topology = WGPUPrimitiveTopology_TriangleList;
  pd.multisample.count = 1;
  pd.multisample.mask = 0xFFFFFFFFu;
  pd.fragment = &fs;

  WGPURenderPipeline p = wgpuDeviceCreateRenderPipeline(d->device, &pd);
  d->blit_pipelines[uint32_t(dst_fmt)] = p;
  return p;
}

WGPURenderPipeline get_depth_resolve_pipeline(WgpuDeviceObj* d, WGPUTextureFormat dst_fmt) {
  auto it = d->depth_resolve_pipelines.find(uint32_t(dst_fmt));
  if (it != d->depth_resolve_pipelines.end()) return it->second;

  WGPUDepthStencilState dss = WGPU_DEPTH_STENCIL_STATE_INIT;
  dss.format = dst_fmt;
  dss.depthWriteEnabled = WGPUOptionalBool_True;
  dss.depthCompare = WGPUCompareFunction_Always;

  WGPUFragmentState fs = WGPU_FRAGMENT_STATE_INIT;
  fs.module = d->depth_resolve_shader;
  fs.entryPoint = wgpu_sv("fs_main");
  fs.targetCount = 0;
  fs.targets = nullptr;

  WGPURenderPipelineDescriptor pd = WGPU_RENDER_PIPELINE_DESCRIPTOR_INIT;
  pd.layout = d->depth_resolve_pl;
  pd.vertex.module = d->depth_resolve_shader;
  pd.vertex.entryPoint = wgpu_sv("vs_main");
  pd.primitive.topology = WGPUPrimitiveTopology_TriangleList;
  pd.primitive.cullMode = WGPUCullMode_None;
  pd.depthStencil = &dss;
  pd.multisample.count = 1;
  pd.multisample.mask = 0xFFFFFFFFu;
  pd.fragment = &fs;

  WGPURenderPipeline p = wgpuDeviceCreateRenderPipeline(d->device, &pd);
  d->depth_resolve_pipelines[uint32_t(dst_fmt)] = p;
  return p;
}

WGPUBindGroupLayout get_or_create_bgl(WgpuDeviceObj* d, const std::vector<WgpuBglSignatureEntry>& entries) {
  if (entries.empty()) return d->empty_bgl;
  for (const auto& rec : d->bgl_cache) {
    if (rec.entries == entries) return rec.bgl;
  }
  std::vector<WGPUBindGroupLayoutEntry> wgpu_entries;
  wgpu_entries.reserve(entries.size());
  for (const auto& e : entries) {
    WGPUBindGroupLayoutEntry we = WGPU_BIND_GROUP_LAYOUT_ENTRY_INIT;
    we.binding = e.binding;
    we.visibility = e.visibility;
    switch (e.kind) {
      case WgslVarKind::kUniform:
        we.buffer.type = WGPUBufferBindingType_Uniform;
        we.buffer.hasDynamicOffset = e.dynamic_ubo ? WGPU_TRUE : WGPU_FALSE;
        break;
      case WgslVarKind::kReadOnlyStorage:
        we.buffer.type = WGPUBufferBindingType_ReadOnlyStorage;
        we.buffer.hasDynamicOffset = e.dynamic_ubo ? WGPU_TRUE : WGPU_FALSE;
        break;
      case WgslVarKind::kTex2D:
        we.texture.sampleType = WGPUTextureSampleType_Float;
        we.texture.viewDimension = WGPUTextureViewDimension_2D;
        break;
      case WgslVarKind::kTex2DUnfilterable:
        we.texture.sampleType = WGPUTextureSampleType_UnfilterableFloat;
        we.texture.viewDimension = WGPUTextureViewDimension_2D;
        break;
      case WgslVarKind::kTexCube:
        we.texture.sampleType = WGPUTextureSampleType_Float;
        we.texture.viewDimension = WGPUTextureViewDimension_Cube;
        break;
      case WgslVarKind::kTex3D:
        we.texture.sampleType = WGPUTextureSampleType_Float;
        we.texture.viewDimension = WGPUTextureViewDimension_3D;
        break;
      case WgslVarKind::kTexDepth2D:
        we.texture.sampleType = WGPUTextureSampleType_Depth;
        we.texture.viewDimension = WGPUTextureViewDimension_2D;
        break;
      case WgslVarKind::kSamplerFiltering:
        we.sampler.type = WGPUSamplerBindingType_Filtering;
        break;
      case WgslVarKind::kSamplerNonFiltering:
        we.sampler.type = WGPUSamplerBindingType_NonFiltering;
        break;
      case WgslVarKind::kSamplerComparison:
        we.sampler.type = WGPUSamplerBindingType_Comparison;
        break;
    }
    wgpu_entries.push_back(we);
  }
  WGPUBindGroupLayoutDescriptor desc = WGPU_BIND_GROUP_LAYOUT_DESCRIPTOR_INIT;
  desc.entryCount = wgpu_entries.size();
  desc.entries = wgpu_entries.data();
  WGPUBindGroupLayout bgl = wgpuDeviceCreateBindGroupLayout(d->device, &desc);
  d->bgl_cache.push_back({entries, bgl});
  return bgl;
}

WGPURenderPipeline build_wgpu_render_pipeline(WgpuPipelineObj* po, int32_t bias_const, float bias_slope) {
  WgpuDeviceObj* d = po->dev;

  std::vector<WGPUConstantEntry> vs_ce, fs_ce;
  vs_ce.reserve(po->vs_consts.size());
  for (const auto& [k, v] : po->vs_consts) {
    WGPUConstantEntry ce = WGPU_CONSTANT_ENTRY_INIT;
    ce.key = wgpu_sv(k);
    ce.value = v;
    vs_ce.push_back(ce);
  }
  fs_ce.reserve(po->fs_consts.size());
  for (const auto& [k, v] : po->fs_consts) {
    WGPUConstantEntry ce = WGPU_CONSTANT_ENTRY_INIT;
    ce.key = wgpu_sv(k);
    ce.value = v;
    fs_ce.push_back(ce);
  }

  // Group vertex attributes per binding slot.
  uint32_t max_slot = 0;
  for (const auto& b : po->vb_bindings) max_slot = std::max(max_slot, b.binding + 1u);
  std::vector<WGPUVertexBufferLayout> vbl(max_slot, WGPU_VERTEX_BUFFER_LAYOUT_INIT);
  std::vector<std::vector<WGPUVertexAttribute>> vattrs(max_slot);
  for (uint32_t s = 0; s < max_slot; ++s) {
    vbl[s].stepMode = WGPUVertexStepMode_Undefined;
  }
  for (const auto& b : po->vb_bindings) {
    vbl[b.binding].arrayStride = b.stride;
    vbl[b.binding].stepMode =
        (b.inputRate == VK_VERTEX_INPUT_RATE_INSTANCE) ? WGPUVertexStepMode_Instance : WGPUVertexStepMode_Vertex;
  }
  for (const auto& a : po->vb_attribs) {
    if (a.binding >= max_slot) continue;
    WGPUVertexAttribute wa = WGPU_VERTEX_ATTRIBUTE_INIT;
    wa.format = vk_to_wgpu_vertex_format(a.format);
    wa.offset = a.offset;
    wa.shaderLocation = a.location;
    vattrs[a.binding].push_back(wa);
  }
  for (uint32_t s = 0; s < max_slot; ++s) {
    vbl[s].attributeCount = vattrs[s].size();
    vbl[s].attributes = vattrs[s].empty() ? nullptr : vattrs[s].data();
  }

  WGPURenderPipelineDescriptor rpd = WGPU_RENDER_PIPELINE_DESCRIPTOR_INIT;
  rpd.layout = po->wgpu_layout;
  rpd.vertex.module = po->vs_mod;
  rpd.vertex.entryPoint = wgpu_sv("main");
  rpd.vertex.constantCount = vs_ce.size();
  rpd.vertex.constants = vs_ce.empty() ? nullptr : vs_ce.data();
  rpd.vertex.bufferCount = vbl.size();
  rpd.vertex.buffers = vbl.empty() ? nullptr : vbl.data();

  rpd.primitive.topology = WGPUPrimitiveTopology_TriangleList;
  rpd.primitive.frontFace = po->front_face;
  rpd.primitive.cullMode = po->cull_mode;
  rpd.primitive.unclippedDepth = (po->depth_clamp && d->inst->depth_clip_supported) ? WGPU_TRUE : WGPU_FALSE;

  rpd.multisample.count = po->sample_count;
  rpd.multisample.mask = 0xFFFFFFFFu;
  rpd.multisample.alphaToCoverageEnabled = po->alpha_to_coverage ? WGPU_TRUE : WGPU_FALSE;

  WGPUDepthStencilState dss = WGPU_DEPTH_STENCIL_STATE_INIT;
  if (po->depth_format != WGPUTextureFormat_Undefined) {
    dss.format = po->depth_format;
    dss.depthWriteEnabled = po->depth_write ? WGPUOptionalBool_True : WGPUOptionalBool_False;
    dss.depthCompare = po->depth_test ? po->depth_compare : WGPUCompareFunction_Always;
    dss.depthBias = bias_const;
    dss.depthBiasSlopeScale = bias_slope;
    dss.depthBiasClamp = 0.0f;
    rpd.depthStencil = &dss;
  }

  std::vector<WGPUColorTargetState> cts(po->color_formats.size(), WGPU_COLOR_TARGET_STATE_INIT);
  std::vector<WGPUBlendState> bs(po->color_formats.size(), WGPU_BLEND_STATE_INIT);
  for (size_t i = 0; i < po->color_formats.size(); ++i) {
    cts[i].format = po->color_formats[i];
    if (i < po->blend_states.size()) {
      const auto& ab = po->blend_states[i];
      cts[i].writeMask =
          ((ab.colorWriteMask & VK_COLOR_COMPONENT_R_BIT) ? WGPUColorWriteMask_Red : 0) |
          ((ab.colorWriteMask & VK_COLOR_COMPONENT_G_BIT) ? WGPUColorWriteMask_Green : 0) |
          ((ab.colorWriteMask & VK_COLOR_COMPONENT_B_BIT) ? WGPUColorWriteMask_Blue : 0) |
          ((ab.colorWriteMask & VK_COLOR_COMPONENT_A_BIT) ? WGPUColorWriteMask_Alpha : 0);
      if (ab.blendEnable) {
        bs[i].color.operation = vk_to_wgpu_blend_op(ab.colorBlendOp);
        bs[i].color.srcFactor = vk_to_wgpu_blend_factor(ab.srcColorBlendFactor);
        bs[i].color.dstFactor = vk_to_wgpu_blend_factor(ab.dstColorBlendFactor);
        bs[i].alpha.operation = vk_to_wgpu_blend_op(ab.alphaBlendOp);
        bs[i].alpha.srcFactor = vk_to_wgpu_blend_factor(ab.srcAlphaBlendFactor);
        bs[i].alpha.dstFactor = vk_to_wgpu_blend_factor(ab.dstAlphaBlendFactor);
        cts[i].blend = &bs[i];
      }
    } else {
      cts[i].writeMask = WGPUColorWriteMask_All;
    }
  }

  WGPUFragmentState fs = WGPU_FRAGMENT_STATE_INIT;
  if (po->fs_mod) {
    fs.module = po->fs_mod;
    fs.entryPoint = wgpu_sv("main");
    fs.constantCount = fs_ce.size();
    fs.constants = fs_ce.empty() ? nullptr : fs_ce.data();
    fs.targetCount = cts.size();
    fs.targets = cts.empty() ? nullptr : cts.data();
    rpd.fragment = &fs;
  }

  return wgpuDeviceCreateRenderPipeline(d->device, &rpd);
}

WGPUBindGroup materialize_bind_group(WgpuDescriptorSetObj* ds, WGPUBindGroupLayout bgl,
                                     const std::vector<WgpuBglSignatureEntry>& sig) {
  if (!bgl || sig.empty()) return ds->dev->empty_bg;
  if (ds->last_bgl == bgl && ds->last_version == ds->version && ds->last_bg) {
    return ds->last_bg;
  }
  auto it = ds->cache.find(bgl);
  if (it != ds->cache.end() && it->second.first == ds->version && it->second.second) {
    ds->last_bgl = bgl;
    ds->last_version = ds->version;
    ds->last_bg = it->second.second;
    return it->second.second;
  }
  WgpuDeviceObj* d = ds->dev;
  std::vector<WGPUBindGroupEntry> entries;
  entries.reserve(sig.size());

  for (const auto& se : sig) {
    WGPUBindGroupEntry ge = WGPU_BIND_GROUP_ENTRY_INIT;
    ge.binding = se.binding;

    if (se.kind == WgslVarKind::kUniform || se.kind == WgslVarKind::kReadOnlyStorage) {
      auto bit = ds->bindings.find(se.binding);
      if (bit != ds->bindings.end() && bit->second.buffer && bit->second.buffer->buffer) {
        ge.buffer = bit->second.buffer->buffer;
        ge.offset = bit->second.offset;
        const uint64_t avail =
            bit->second.buffer->size > bit->second.offset ? (bit->second.buffer->size - bit->second.offset) : 0;
        ge.size = (bit->second.range == VK_WHOLE_SIZE || bit->second.range == 0) ? avail : bit->second.range;
      } else {
        ge.buffer = d->dummy_ubo;
        ge.offset = 0;
        ge.size = 4096;
      }
    } else if (se.kind == WgslVarKind::kSamplerFiltering || se.kind == WgslVarKind::kSamplerNonFiltering ||
               se.kind == WgslVarKind::kSamplerComparison) {
      // Sampler lives at Vulkan binding = se.binding - 16.
      const uint32_t vk_b = se.binding >= 16u ? (se.binding - 16u) : se.binding;
      WGPUSampler smp = nullptr;
      auto bit = ds->bindings.find(vk_b);
      if (bit != ds->bindings.end() && !bit->second.samplers.empty() && bit->second.samplers[0]) {
        auto* so = bit->second.samplers[0];
        if (se.kind == WgslVarKind::kSamplerNonFiltering && so->is_filtering && so->nearest_fallback) {
          smp = so->nearest_fallback;
        } else if (se.kind == WgslVarKind::kSamplerComparison && !so->is_comparison) {
          smp = d->dummy_cmp_sampler;
        } else {
          smp = so->sampler;
        }
      }
      if (!smp) {
        if (se.kind == WgslVarKind::kSamplerComparison) smp = d->dummy_cmp_sampler;
        else if (se.kind == WgslVarKind::kSamplerNonFiltering) smp = d->dummy_nearest_sampler;
        else smp = d->dummy_linear_sampler;
      }
      ge.sampler = smp;
    } else {
      // Texture binding (may be element of fixed array like glow_tex[0..6] from vk binding 0).
      WGPUTextureView tv = nullptr;
      auto bit = ds->bindings.find(se.binding);
      if (bit != ds->bindings.end() && !bit->second.views.empty() && bit->second.views[0]) {
        tv = bit->second.views[0]->view;
      } else {
        // Check array binding at binding 0 (glow_tex[7]).
        auto bit0 = ds->bindings.find(0u);
        if (bit0 != ds->bindings.end() && se.binding < bit0->second.views.size() && bit0->second.views[se.binding]) {
          tv = bit0->second.views[se.binding]->view;
        }
      }
      if (!tv) {
        if (se.kind == WgslVarKind::kTexCube) tv = d->dummy_cube_view;
        else if (se.kind == WgslVarKind::kTex3D) tv = d->dummy_3d_view;
        else if (se.kind == WgslVarKind::kTexDepth2D || se.kind == WgslVarKind::kTex2DUnfilterable)
          tv = d->dummy_depth_view;
        else tv = d->dummy_2d_view;
      }
      ge.textureView = tv;
    }
    entries.push_back(ge);
  }

  WGPUBindGroupDescriptor bgd = WGPU_BIND_GROUP_DESCRIPTOR_INIT;
  bgd.layout = bgl;
  bgd.entryCount = entries.size();
  bgd.entries = entries.data();
  WGPUBindGroup bg = wgpuDeviceCreateBindGroup(d->device, &bgd);

  if (it != ds->cache.end() && it->second.second) wgpuBindGroupRelease(it->second.second);
  ds->cache[bgl] = {ds->version, bg};
  ds->last_bgl = bgl;
  ds->last_version = ds->version;
  ds->last_bg = bg;
  return bg;
}

void prepare_draw_state(WgpuCommandBufferObj* cb) {
  if (!cb->pass || !cb->bound_pipe) return;
  WgpuPipelineObj* po = cb->bound_pipe;
  WgpuDeviceObj* d = cb->dev;

  // Lazy dynamic depth-bias pipeline selection.
  if (po->dynamic_depth_bias && cb->depth_bias_dirty) {
    const int32_t bc = int32_t(std::lround(cb->depth_bias_const));
    const float bs = cb->depth_bias_slope;
    WGPURenderPipeline matched = nullptr;
    for (const auto& v : po->bias_variants) {
      if (v.constant == bc && std::fabs(v.slope - bs) < 1e-4f) {
        matched = v.pipeline;
        break;
      }
    }
    if (!matched) {
      matched = build_wgpu_render_pipeline(po, bc, bs);
      po->bias_variants.push_back({bc, bs, matched});
    }
    if (matched && matched != cb->active_wgpu_pipe) {
      wgpuRenderPassEncoderSetPipeline(cb->pass, matched);
      cb->active_wgpu_pipe = matched;
    }
    cb->depth_bias_dirty = false;
  }

  if (cb->sets_dirty_mask) {
    for (uint32_t g = 0; g < 2; ++g) {
      if (!(cb->sets_dirty_mask & (1u << g))) continue;
      if (!po->group_bgls[g]) continue;
      if (po->group_entries[g].empty()) {
        if (cb->active_bg[g] != d->empty_bg || cb->active_dyn_count[g] != 0) {
          wgpuRenderPassEncoderSetBindGroup(cb->pass, g, d->empty_bg, 0, nullptr);
          cb->active_bg[g] = d->empty_bg;
          cb->active_dyn_count[g] = 0;
        }
      } else if (cb->bound_sets[g]) {
        WGPUBindGroup bg = materialize_bind_group(cb->bound_sets[g], po->group_bgls[g], po->group_entries[g]);
        const uint8_t dcnt = cb->bound_dyn_count[g];
        const auto& dyn = cb->bound_dyn_offsets[g];
        // Map Vulkan dynamic offsets strictly onto the dynamic bindings present in this pipeline's BGL.
        uint32_t filtered_dyn[8];
        uint8_t filtered_count = 0;
        const auto* dsl = cb->bound_sets[g]->layout;
        for (const auto& se : po->group_entries[g]) {
          if (!se.dynamic_ubo) continue;
          uint32_t off = 0;
          if (dsl && dcnt > 0) {
            uint32_t dyn_idx = 0;
            for (const auto& spec : dsl->bindings) {
              if (spec.type == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC ||
                  spec.type == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC) {
                if (spec.binding == se.binding) {
                  if (dyn_idx < dcnt) off = dyn[dyn_idx];
                  break;
                }
                ++dyn_idx;
              }
            }
          } else if (filtered_count < dcnt) {
            off = dyn[filtered_count];
          }
          if (filtered_count < 8) filtered_dyn[filtered_count++] = off;
        }
        bool same = (cb->active_bg[g] == bg && cb->active_dyn_count[g] == filtered_count);
        if (same && filtered_count > 0) {
          for (uint8_t k = 0; k < filtered_count; ++k) {
            if (cb->active_dyn[g][k] != filtered_dyn[k]) {
              same = false;
              break;
            }
          }
        }
        if (!same) {
          wgpuRenderPassEncoderSetBindGroup(cb->pass, g, bg, filtered_count,
                                            filtered_count > 0 ? filtered_dyn : nullptr);
          cb->active_bg[g] = bg;
          cb->active_dyn_count[g] = filtered_count;
          for (uint8_t k = 0; k < filtered_count; ++k) cb->active_dyn[g][k] = filtered_dyn[k];
        }
      }
    }
    cb->sets_dirty_mask = 0;
  }

  if (po->uses_push_constants && (cb->push_dirty || !cb->push_bound)) {
    uint32_t off = d->push_cursor;
    if (off + kPushAlign > kPushRingCapacity) {
      if (!d->push_overflow_warned) {
        d->push_overflow_warned = true;
        std::fprintf(stderr,
                     "[webgpu] push-constant ring overflow (%u / %u bytes); clamping trailing draws to last slot\n",
                     off + kPushAlign, kPushRingCapacity);
      }
      // Clamp to the final slot rather than wrapping to 0 and corrupting earlier draws in this submit.
      off = kPushRingCapacity - kPushAlign;
      d->push_cursor = kPushRingCapacity;
    } else {
      d->push_cursor = off + kPushAlign;
    }
    const uint32_t copy_n = std::min<uint32_t>(cb->push_size, kPushAlign);
    if (copy_n > 0) std::memcpy(d->push_cpu.data() + off, cb->push_staging, copy_n);
    d->push_high_water = std::max(d->push_high_water, d->push_cursor);
    wgpuRenderPassEncoderSetBindGroup(cb->pass, 2, d->push_bg, 1, &off);
    cb->push_dirty = false;
    cb->push_bound = true;
  }
}

void flush_host_buffers(WgpuDeviceObj* d) {
  constexpr size_t kPageBytes = 4096u;
  constexpr size_t kDiffThreshold = 65536u;
  std::lock_guard<std::mutex> lk(d->mutex);
  for (WgpuBufferObj* b : d->host_buffers) {
    if (!b || !b->buffer || b->cpu_data.empty()) continue;
    // Flush any persistently mapped or modified host-visible GPU buffer cleanly before submit.
    if (b->mapped || b->dirty) {
      const size_t total = std::min<size_t>((b->cpu_data.size() + 3u) & ~size_t(3u), size_t(b->size));
      if (b->mapped && total > kDiffThreshold) {
        if (b->last_uploaded.size() != total) {
          b->last_uploaded.assign(b->cpu_data.data(), b->cpu_data.data() + total);
          wgpuQueueWriteBuffer(d->queue, b->buffer, 0, b->cpu_data.data(), total);
        } else {
          // Page-diff in 4 KiB chunks so static/partially-filled mapped buffers upload only changed pages.
          size_t off = 0;
          while (off < total) {
            const size_t n = std::min(kPageBytes, total - off);
            if (std::memcmp(b->cpu_data.data() + off, b->last_uploaded.data() + off, n) != 0) {
              const size_t run_start = off;
              off += n;
              while (off < total) {
                const size_t m = std::min(kPageBytes, total - off);
                if (std::memcmp(b->cpu_data.data() + off, b->last_uploaded.data() + off, m) == 0) break;
                off += m;
              }
              const size_t run_len = off - run_start;
              std::memcpy(b->last_uploaded.data() + run_start, b->cpu_data.data() + run_start, run_len);
              wgpuQueueWriteBuffer(d->queue, b->buffer, run_start, b->cpu_data.data() + run_start, run_len);
            } else {
              off += n;
            }
          }
        }
      } else {
        wgpuQueueWriteBuffer(d->queue, b->buffer, 0, b->cpu_data.data(), total);
      }
      b->dirty = false;
    }
  }
  if (d->push_high_water > 0 && d->push_buf) {
    wgpuQueueWriteBuffer(d->queue, d->push_buf, 0, d->push_cpu.data(), d->push_high_water);
    d->push_cursor = 0;
    d->push_high_water = 0;
    d->push_overflow_warned = false;
  }
}

}  // namespace

// ---------------------------------------------------------------------------
// Public Helper Entry Points
// ---------------------------------------------------------------------------

extern "C" {

void shift_wgpu_set_canvas_size(uint32_t width, uint32_t height) {
  if (width > 0 && height > 0) {
    g_canvas_w.store(width, std::memory_order_relaxed);
    g_canvas_h.store(height, std::memory_order_relaxed);
  }
}

void shift_wgpu_get_canvas_size(uint32_t* out_width, uint32_t* out_height) {
  uint32_t cw = g_canvas_w.load(std::memory_order_relaxed);
  uint32_t ch = g_canvas_h.load(std::memory_order_relaxed);
  if (cw == 0 || ch == 0) {
    js_query_canvas_size(&cw, &ch);
    g_canvas_w.store(cw, std::memory_order_relaxed);
    g_canvas_h.store(ch, std::memory_order_relaxed);
  }
  if (out_width) *out_width = cw;
  if (out_height) *out_height = ch;
}

void shift_wgpu_set_tab_hidden(int hidden) {
  g_tab_hidden.store(hidden ? 1 : 0, std::memory_order_relaxed);
}

int shift_wgpu_is_tab_hidden(void) {
  return g_tab_hidden.load(std::memory_order_relaxed);
}

void shift_wgpu_request_quit(void) {
  g_quit_requested.store(1, std::memory_order_relaxed);
}

int shift_wgpu_poll_quit_requested(void) {
  return g_quit_requested.exchange(0, std::memory_order_relaxed);
}

void shift_wgpu_request_canvas_download(const char* filename) {
  std::lock_guard<std::mutex> lk(g_download_mutex);
  g_pending_download_name = (filename && *filename) ? filename : "shift-engine-photo.png";
}

void shift_wgpu_wait_frame_pacing(void) { js_raf_yield(); }

VkResult shift_wgpu_create_surface(void* /*sdl_window*/, VkSurfaceKHR* out_surface) {
  if (!out_surface || !g_active_instance) return VK_ERROR_INITIALIZATION_FAILED;
  if (!g_active_instance->surface) {
    WGPUEmscriptenSurfaceSourceCanvasHTMLSelector sel = WGPU_EMSCRIPTEN_SURFACE_SOURCE_CANVAS_HTML_SELECTOR_INIT;
    sel.selector = wgpu_sv("#canvas");
    WGPUSurfaceDescriptor sdesc = WGPU_SURFACE_DESCRIPTOR_INIT;
    sdesc.nextInChain = &sel.chain;
    g_active_instance->surface = wgpuInstanceCreateSurface(g_active_instance->instance, &sdesc);
    if (!g_active_instance->surface) return VK_ERROR_SURFACE_LOST_KHR;
  }
  *out_surface = reinterpret_cast<VkSurfaceKHR>(g_active_instance->surface);
  return VK_SUCCESS;
}

// ---------------------------------------------------------------------------
// Vulkan Instance / PhysicalDevice / Device / Queue
// ---------------------------------------------------------------------------

VKAPI_ATTR VkResult VKAPI_CALL vkEnumerateInstanceLayerProperties(uint32_t* pPropertyCount, VkLayerProperties*) {
  if (pPropertyCount) *pPropertyCount = 0;
  return VK_SUCCESS;
}

VKAPI_ATTR VkResult VKAPI_CALL vkEnumerateInstanceExtensionProperties(const char*, uint32_t* pPropertyCount,
                                                                      VkExtensionProperties*) {
  if (pPropertyCount) *pPropertyCount = 0;
  return VK_SUCCESS;
}

VKAPI_ATTR VkResult VKAPI_CALL vkCreateInstance(const VkInstanceCreateInfo*, const VkAllocationCallbacks*,
                                                VkInstance* pInstance) {
  auto* inst = new WgpuInstanceObj();
  WGPUInstanceFeatureName inst_features[] = {WGPUInstanceFeatureName_TimedWaitAny};
  WGPUInstanceLimits inst_limits = WGPU_INSTANCE_LIMITS_INIT;
  inst_limits.timedWaitAnyMaxCount = 64;
  WGPUInstanceDescriptor desc = WGPU_INSTANCE_DESCRIPTOR_INIT;
  desc.requiredFeatureCount = 1;
  desc.requiredFeatures = inst_features;
  desc.requiredLimits = &inst_limits;
  inst->instance = wgpuCreateInstance(&desc);
  if (!inst->instance) {
    delete inst;
    return VK_ERROR_INITIALIZATION_FAILED;
  }
  g_active_instance = inst;
  *pInstance = reinterpret_cast<VkInstance>(inst);
  return VK_SUCCESS;
}

VKAPI_ATTR void VKAPI_CALL vkDestroyInstance(VkInstance instance, const VkAllocationCallbacks*) {
  auto* inst = reinterpret_cast<WgpuInstanceObj*>(instance);
  if (!inst) return;
  if (inst->queue) wgpuQueueRelease(inst->queue);
  if (inst->device) wgpuDeviceRelease(inst->device);
  if (inst->adapter) wgpuAdapterRelease(inst->adapter);
  if (inst->surface) wgpuSurfaceRelease(inst->surface);
  if (inst->instance) wgpuInstanceRelease(inst->instance);
  if (g_active_instance == inst) g_active_instance = nullptr;
  delete inst;
}

VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL vkGetInstanceProcAddr(VkInstance, const char*) { return nullptr; }
VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL vkGetDeviceProcAddr(VkDevice, const char*) { return nullptr; }

VKAPI_ATTR VkResult VKAPI_CALL vkEnumeratePhysicalDevices(VkInstance instance, uint32_t* pCount,
                                                          VkPhysicalDevice* pDevices) {
  auto* inst = reinterpret_cast<WgpuInstanceObj*>(instance);
  if (!inst || !ensure_wgpu_adapter_and_device(inst)) {
    if (pCount) *pCount = 0;
    return VK_ERROR_INITIALIZATION_FAILED;
  }
  if (!pDevices) {
    *pCount = 1;
    return VK_SUCCESS;
  }
  if (*pCount >= 1) {
    pDevices[0] = reinterpret_cast<VkPhysicalDevice>(inst);
    *pCount = 1;
  }
  return VK_SUCCESS;
}

VKAPI_ATTR void VKAPI_CALL vkGetPhysicalDeviceProperties(VkPhysicalDevice pd, VkPhysicalDeviceProperties* pProps) {
  auto* inst = reinterpret_cast<WgpuInstanceObj*>(pd);
  std::memset(pProps, 0, sizeof(*pProps));
  pProps->apiVersion = VK_API_VERSION_1_3;
  pProps->driverVersion = 1;
  pProps->vendorID = 0x10DE;
  pProps->deviceID = 1;
  pProps->deviceType = VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU;
  if (inst) {
    std::snprintf(pProps->deviceName, VK_MAX_PHYSICAL_DEVICE_NAME_SIZE, "%s", inst->adapter_name.c_str());
  } else {
    std::snprintf(pProps->deviceName, VK_MAX_PHYSICAL_DEVICE_NAME_SIZE, "WebGPU");
  }
  pProps->limits.maxImageDimension2D = inst ? std::max(4096u, inst->limits.maxTextureDimension2D) : 4096u;
  pProps->limits.maxImageDimension3D = 256u;
  pProps->limits.maxImageDimensionCube = 4096u;
  pProps->limits.maxImageArrayLayers = 256u;
  pProps->limits.maxUniformBufferRange = 65536u;
  pProps->limits.maxStorageBufferRange = 128u * 1024u * 1024u;
  pProps->limits.maxPushConstantsSize = 128u;
  pProps->limits.maxBoundDescriptorSets = 4u;
  pProps->limits.maxSamplerAnisotropy = 16.0f;
  pProps->limits.maxFramebufferWidth = 8192u;
  pProps->limits.maxFramebufferHeight = 8192u;
  pProps->limits.framebufferColorSampleCounts = VK_SAMPLE_COUNT_1_BIT | VK_SAMPLE_COUNT_4_BIT;
  pProps->limits.framebufferDepthSampleCounts = VK_SAMPLE_COUNT_1_BIT | VK_SAMPLE_COUNT_4_BIT;
  pProps->limits.sampledImageColorSampleCounts = VK_SAMPLE_COUNT_1_BIT | VK_SAMPLE_COUNT_4_BIT;
  pProps->limits.sampledImageDepthSampleCounts = VK_SAMPLE_COUNT_1_BIT | VK_SAMPLE_COUNT_4_BIT;
  pProps->limits.minUniformBufferOffsetAlignment = 256u;
  pProps->limits.minStorageBufferOffsetAlignment = 256u;
  pProps->limits.timestampPeriod = 1.0f;
  pProps->limits.timestampComputeAndGraphics = VK_FALSE;
}

VKAPI_ATTR void VKAPI_CALL vkGetPhysicalDeviceProperties2(VkPhysicalDevice pd, VkPhysicalDeviceProperties2* pProps) {
  vkGetPhysicalDeviceProperties(pd, &pProps->properties);
  auto* inst = reinterpret_cast<WgpuInstanceObj*>(pd);
  for (auto* next = static_cast<VkBaseOutStructure*>(pProps->pNext); next; next = next->pNext) {
    if (next->sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEPTH_STENCIL_RESOLVE_PROPERTIES) {
      auto* dsr = reinterpret_cast<VkPhysicalDeviceDepthStencilResolveProperties*>(next);
      // Emulated via a fullscreen sample-0 MSAA depth resolve pass in vkCmdEndRendering
      // so 4x MSAA post-FX (GTAO, SSCS, SSR, DoF, soft particles) receive valid depth.
      dsr->supportedDepthResolveModes = VK_RESOLVE_MODE_SAMPLE_ZERO_BIT;
      dsr->supportedStencilResolveModes = 0;
      dsr->independentResolveNone = VK_FALSE;
      dsr->independentResolve = VK_FALSE;
    } else if (next->sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DRIVER_PROPERTIES) {
      auto* dp = reinterpret_cast<VkPhysicalDeviceDriverProperties*>(next);
      std::snprintf(dp->driverName, VK_MAX_DRIVER_NAME_SIZE, "WebGPU");
      std::snprintf(dp->driverInfo, VK_MAX_DRIVER_INFO_SIZE, "%s",
                    inst ? inst->adapter_name.c_str() : "Browser WebGPU");
    }
  }
}

VKAPI_ATTR void VKAPI_CALL vkGetPhysicalDeviceFeatures(VkPhysicalDevice pd, VkPhysicalDeviceFeatures* pFeatures) {
  auto* inst = reinterpret_cast<WgpuInstanceObj*>(pd);
  std::memset(pFeatures, 0, sizeof(*pFeatures));
  pFeatures->samplerAnisotropy = VK_TRUE;
  pFeatures->textureCompressionBC = (inst && inst->bc_supported) ? VK_TRUE : VK_FALSE;
  pFeatures->depthClamp = (inst && inst->depth_clip_supported) ? VK_TRUE : VK_FALSE;
  pFeatures->independentBlend = VK_TRUE;
  pFeatures->fillModeNonSolid = VK_FALSE;
}

VKAPI_ATTR void VKAPI_CALL vkGetPhysicalDeviceFeatures2(VkPhysicalDevice pd, VkPhysicalDeviceFeatures2* pFeatures) {
  vkGetPhysicalDeviceFeatures(pd, &pFeatures->features);
  for (auto* next = static_cast<VkBaseOutStructure*>(pFeatures->pNext); next; next = next->pNext) {
    if (next->sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES) {
      auto* f13 = reinterpret_cast<VkPhysicalDeviceVulkan13Features*>(next);
      f13->dynamicRendering = VK_TRUE;
      f13->synchronization2 = VK_TRUE;
    } else if (next->sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES) {
      auto* f12 = reinterpret_cast<VkPhysicalDeviceVulkan12Features*>(next);
      // Disable bindless / drawIndirectCount so Showroom uses the crisp CPU-driven world path.
      f12->descriptorIndexing = VK_FALSE;
      f12->drawIndirectCount = VK_FALSE;
      f12->bufferDeviceAddress = VK_FALSE;
      f12->scalarBlockLayout = VK_TRUE;
    }
  }
}

VKAPI_ATTR void VKAPI_CALL vkGetPhysicalDeviceFormatProperties(VkPhysicalDevice pd, VkFormat format,
                                                               VkFormatProperties* pProps) {
  auto* inst = reinterpret_cast<WgpuInstanceObj*>(pd);
  std::memset(pProps, 0, sizeof(*pProps));
  if (is_bc_vk_format(format)) {
    if (inst && inst->bc_supported) {
      pProps->optimalTilingFeatures =
          VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT | VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT |
          VK_FORMAT_FEATURE_TRANSFER_DST_BIT;
    }
    return;
  }
  if (format == VK_FORMAT_B10G11R11_UFLOAT_PACK32) {
    if (inst && inst->rg11b10_renderable) {
      pProps->optimalTilingFeatures =
          VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT | VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BLEND_BIT |
          VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT | VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT |
          VK_FORMAT_FEATURE_TRANSFER_SRC_BIT | VK_FORMAT_FEATURE_TRANSFER_DST_BIT |
          VK_FORMAT_FEATURE_BLIT_SRC_BIT | VK_FORMAT_FEATURE_BLIT_DST_BIT;
    }
    return;
  }
  if (is_depth_vk_format(format)) {
    pProps->optimalTilingFeatures =
        VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT |
        VK_FORMAT_FEATURE_TRANSFER_SRC_BIT | VK_FORMAT_FEATURE_TRANSFER_DST_BIT;
    return;
  }
  pProps->optimalTilingFeatures =
      VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT | VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BLEND_BIT |
      VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT | VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT |
      VK_FORMAT_FEATURE_TRANSFER_SRC_BIT | VK_FORMAT_FEATURE_TRANSFER_DST_BIT |
      VK_FORMAT_FEATURE_BLIT_SRC_BIT | VK_FORMAT_FEATURE_BLIT_DST_BIT;
}

VKAPI_ATTR void VKAPI_CALL vkGetPhysicalDeviceMemoryProperties(VkPhysicalDevice,
                                                               VkPhysicalDeviceMemoryProperties* pProps) {
  std::memset(pProps, 0, sizeof(*pProps));
  pProps->memoryHeapCount = 1;
  pProps->memoryHeaps[0].size = 2ull * 1024ull * 1024ull * 1024ull;
  pProps->memoryHeaps[0].flags = VK_MEMORY_HEAP_DEVICE_LOCAL_BIT;
  pProps->memoryTypeCount = 2;
  pProps->memoryTypes[0] = {VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, 0};
  pProps->memoryTypes[1] = {VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, 0};
}

VKAPI_ATTR void VKAPI_CALL vkGetPhysicalDeviceQueueFamilyProperties(VkPhysicalDevice, uint32_t* pCount,
                                                                    VkQueueFamilyProperties* pProps) {
  if (!pProps) {
    *pCount = 1;
    return;
  }
  if (*pCount >= 1) {
    std::memset(&pProps[0], 0, sizeof(pProps[0]));
    pProps[0].queueFlags = VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT | VK_QUEUE_TRANSFER_BIT;
    pProps[0].queueCount = 1;
    pProps[0].timestampValidBits = 0;
    pProps[0].minImageTransferGranularity = {1, 1, 1};
    *pCount = 1;
  }
}

VKAPI_ATTR VkResult VKAPI_CALL vkEnumerateDeviceExtensionProperties(VkPhysicalDevice, const char*, uint32_t* pCount,
                                                                    VkExtensionProperties* pProps) {
  static const VkExtensionProperties kExts[] = {
      {VK_KHR_SWAPCHAIN_EXTENSION_NAME, 1},
  };
  if (!pProps) {
    *pCount = 1;
    return VK_SUCCESS;
  }
  if (*pCount >= 1) {
    pProps[0] = kExts[0];
    *pCount = 1;
  }
  return VK_SUCCESS;
}

VKAPI_ATTR VkResult VKAPI_CALL vkCreateDevice(VkPhysicalDevice pd, const VkDeviceCreateInfo*,
                                              const VkAllocationCallbacks*, VkDevice* pDevice) {
  auto* inst = reinterpret_cast<WgpuInstanceObj*>(pd);
  if (!inst || !ensure_wgpu_adapter_and_device(inst)) return VK_ERROR_INITIALIZATION_FAILED;
  auto* d = new WgpuDeviceObj();
  d->inst = inst;
  d->device = inst->device;
  d->queue = inst->queue;
  init_device_globals(d);
  g_active_device = d;
  *pDevice = reinterpret_cast<VkDevice>(d);
  return VK_SUCCESS;
}

VKAPI_ATTR void VKAPI_CALL vkDestroyDevice(VkDevice device, const VkAllocationCallbacks*) {
  auto* d = reinterpret_cast<WgpuDeviceObj*>(device);
  if (!d) return;
  for (auto& [k, p] : d->depth_resolve_pipelines) {
    if (p) wgpuRenderPipelineRelease(p);
  }
  if (d->depth_resolve_pl) wgpuPipelineLayoutRelease(d->depth_resolve_pl);
  if (d->depth_resolve_bgl) wgpuBindGroupLayoutRelease(d->depth_resolve_bgl);
  if (d->depth_resolve_shader) wgpuShaderModuleRelease(d->depth_resolve_shader);
  for (auto& [k, p] : d->blit_pipelines) {
    if (p) wgpuRenderPipelineRelease(p);
  }
  if (d->blit_pl) wgpuPipelineLayoutRelease(d->blit_pl);
  if (d->blit_bgl) wgpuBindGroupLayoutRelease(d->blit_bgl);
  if (d->blit_shader) wgpuShaderModuleRelease(d->blit_shader);
  for (auto& rec : d->bgl_cache) {
    if (rec.bgl) wgpuBindGroupLayoutRelease(rec.bgl);
  }
  if (d->push_bg) wgpuBindGroupRelease(d->push_bg);
  if (d->push_buf) wgpuBufferRelease(d->push_buf);
  if (d->push_bgl) wgpuBindGroupLayoutRelease(d->push_bgl);
  if (d->empty_bg) wgpuBindGroupRelease(d->empty_bg);
  if (d->empty_bgl) wgpuBindGroupLayoutRelease(d->empty_bgl);
  if (d->dummy_ubo) wgpuBufferRelease(d->dummy_ubo);
  if (d->dummy_linear_sampler) wgpuSamplerRelease(d->dummy_linear_sampler);
  if (d->dummy_nearest_sampler) wgpuSamplerRelease(d->dummy_nearest_sampler);
  if (d->dummy_cmp_sampler) wgpuSamplerRelease(d->dummy_cmp_sampler);
  if (d->dummy_2d_view) wgpuTextureViewRelease(d->dummy_2d_view);
  if (d->dummy_2d_tex) wgpuTextureRelease(d->dummy_2d_tex);
  if (d->dummy_cube_view) wgpuTextureViewRelease(d->dummy_cube_view);
  if (d->dummy_cube_tex) wgpuTextureRelease(d->dummy_cube_tex);
  if (d->dummy_3d_view) wgpuTextureViewRelease(d->dummy_3d_view);
  if (d->dummy_3d_tex) wgpuTextureRelease(d->dummy_3d_tex);
  if (d->dummy_depth_view) wgpuTextureViewRelease(d->dummy_depth_view);
  if (d->dummy_depth_tex) wgpuTextureRelease(d->dummy_depth_tex);
  if (g_active_device == d) g_active_device = nullptr;
  delete d;
}

VKAPI_ATTR void VKAPI_CALL vkGetDeviceQueue(VkDevice device, uint32_t, uint32_t, VkQueue* pQueue) {
  *pQueue = reinterpret_cast<VkQueue>(device);
}

VKAPI_ATTR VkResult VKAPI_CALL vkDeviceWaitIdle(VkDevice) { return VK_SUCCESS; }

// ---------------------------------------------------------------------------
// Surface & Swapchain
// ---------------------------------------------------------------------------

VKAPI_ATTR void VKAPI_CALL vkDestroySurfaceKHR(VkInstance instance, VkSurfaceKHR surface,
                                               const VkAllocationCallbacks*) {
  auto* inst = reinterpret_cast<WgpuInstanceObj*>(instance);
  auto* surf = reinterpret_cast<WGPUSurface>(surface);
  if (!surf) return;
  wgpuSurfaceUnconfigure(surf);
  wgpuSurfaceRelease(surf);
  if (inst && inst->surface == surf) inst->surface = nullptr;
  if (g_active_instance && g_active_instance->surface == surf) g_active_instance->surface = nullptr;
}

VKAPI_ATTR VkResult VKAPI_CALL vkGetPhysicalDeviceSurfaceSupportKHR(VkPhysicalDevice, uint32_t, VkSurfaceKHR,
                                                                    VkBool32* pSupported) {
  if (pSupported) *pSupported = VK_TRUE;
  return VK_SUCCESS;
}

VKAPI_ATTR VkResult VKAPI_CALL vkGetPhysicalDeviceSurfaceCapabilitiesKHR(VkPhysicalDevice, VkSurfaceKHR,
                                                                         VkSurfaceCapabilitiesKHR* pCaps) {
  uint32_t cw = 0, ch = 0;
  if (g_tab_hidden.load(std::memory_order_relaxed) == 0) {
    shift_wgpu_get_canvas_size(&cw, &ch);
  }
  std::memset(pCaps, 0, sizeof(*pCaps));
  pCaps->minImageCount = 2;
  pCaps->maxImageCount = 3;
  pCaps->currentExtent = {cw, ch};
  pCaps->minImageExtent = {cw > 0 ? 1u : 0u, ch > 0 ? 1u : 0u};
  pCaps->maxImageExtent = {8192, 8192};
  pCaps->maxImageArrayLayers = 1;
  pCaps->supportedTransforms = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR;
  pCaps->currentTransform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR;
  pCaps->supportedCompositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
  // Do not advertise TRANSFER_SRC_BIT on the WebGPU swapchain (browser screenshots use OffscreenCanvas.convertToBlob).
  pCaps->supportedUsageFlags = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
  return VK_SUCCESS;
}

VKAPI_ATTR VkResult VKAPI_CALL vkGetPhysicalDeviceSurfaceFormatsKHR(VkPhysicalDevice pd, VkSurfaceKHR,
                                                                    uint32_t* pCount, VkSurfaceFormatKHR* pFormats) {
  auto* inst = reinterpret_cast<WgpuInstanceObj*>(pd);
  const VkFormat pref = inst ? wgpu_to_vk_format(inst->preferred_surface_format) : VK_FORMAT_B8G8R8A8_UNORM;
  if (!pFormats) {
    *pCount = 1;
    return VK_SUCCESS;
  }
  if (*pCount >= 1) {
    pFormats[0] = {pref, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR};
    *pCount = 1;
  }
  return VK_SUCCESS;
}

VKAPI_ATTR VkResult VKAPI_CALL vkGetPhysicalDeviceSurfacePresentModesKHR(VkPhysicalDevice, VkSurfaceKHR,
                                                                         uint32_t* pCount,
                                                                         VkPresentModeKHR* pModes) {
  if (!pModes) {
    *pCount = 1;
    return VK_SUCCESS;
  }
  if (*pCount >= 1) {
    pModes[0] = VK_PRESENT_MODE_FIFO_KHR;
    *pCount = 1;
  }
  return VK_SUCCESS;
}

VKAPI_ATTR VkResult VKAPI_CALL vkCreateSwapchainKHR(VkDevice device, const VkSwapchainCreateInfoKHR* pCreateInfo,
                                                    const VkAllocationCallbacks*, VkSwapchainKHR* pSwapchain) {
  auto* d = reinterpret_cast<WgpuDeviceObj*>(device);
  auto* sc = new WgpuSwapchainObj();
  sc->dev = d;
  sc->surface = reinterpret_cast<WGPUSurface>(pCreateInfo->surface);
  sc->width = std::max(1u, pCreateInfo->imageExtent.width);
  sc->height = std::max(1u, pCreateInfo->imageExtent.height);
  sc->vk_format = pCreateInfo->imageFormat;
  sc->wgpu_format = vk_to_wgpu_format(sc->vk_format);

  // Resize the OffscreenCanvas backing store on the owning render pthread before
  // wgpuSurfaceConfigure so surface texture dimensions match the new browser viewport.
  emscripten_set_canvas_element_size("#canvas", int(sc->width), int(sc->height));

  WGPUSurfaceConfiguration cfg = WGPU_SURFACE_CONFIGURATION_INIT;
  cfg.device = d->device;
  cfg.format = sc->wgpu_format;
  cfg.usage = WGPUTextureUsage_RenderAttachment | WGPUTextureUsage_CopyDst;
  cfg.width = sc->width;
  cfg.height = sc->height;
  cfg.alphaMode = WGPUCompositeAlphaMode_Opaque;
  cfg.presentMode = WGPUPresentMode_Fifo;
  wgpuSurfaceConfigure(sc->surface, &cfg);

  sc->frame_image.dev = d;
  sc->frame_image.width = sc->width;
  sc->frame_image.height = sc->height;
  sc->frame_image.vk_format = sc->vk_format;
  sc->frame_image.wgpu_format = sc->wgpu_format;
  sc->frame_image.is_swapchain = true;

  *pSwapchain = reinterpret_cast<VkSwapchainKHR>(sc);
  return VK_SUCCESS;
}

VKAPI_ATTR void VKAPI_CALL vkDestroySwapchainKHR(VkDevice, VkSwapchainKHR swapchain, const VkAllocationCallbacks*) {
  auto* sc = reinterpret_cast<WgpuSwapchainObj*>(swapchain);
  if (!sc) return;
  if (sc->frame_image.default_view) wgpuTextureViewRelease(sc->frame_image.default_view);
  if (sc->frame_image.texture) wgpuTextureRelease(sc->frame_image.texture);
  delete sc;
}

VKAPI_ATTR VkResult VKAPI_CALL vkGetSwapchainImagesKHR(VkDevice, VkSwapchainKHR swapchain, uint32_t* pCount,
                                                       VkImage* pImages) {
  auto* sc = reinterpret_cast<WgpuSwapchainObj*>(swapchain);
  if (!pImages) {
    *pCount = 1;
    return VK_SUCCESS;
  }
  if (*pCount >= 1) {
    pImages[0] = reinterpret_cast<VkImage>(&sc->frame_image);
    *pCount = 1;
  }
  return VK_SUCCESS;
}

VKAPI_ATTR VkResult VKAPI_CALL vkAcquireNextImageKHR(VkDevice, VkSwapchainKHR swapchain, uint64_t, VkSemaphore,
                                                     VkFence, uint32_t* pImageIndex) {
  auto* sc = reinterpret_cast<WgpuSwapchainObj*>(swapchain);
  if (g_tab_hidden.load(std::memory_order_relaxed) != 0) {
    return VK_TIMEOUT;
  }
  const uint32_t cw = g_canvas_w.load(std::memory_order_relaxed);
  const uint32_t ch = g_canvas_h.load(std::memory_order_relaxed);
  if (cw > 0 && ch > 0 && (cw != sc->width || ch != sc->height)) {
    return VK_ERROR_OUT_OF_DATE_KHR;
  }
  if (sc->frame_image.default_view) {
    wgpuTextureViewRelease(sc->frame_image.default_view);
    sc->frame_image.default_view = nullptr;
  }
  if (sc->frame_image.texture) {
    wgpuTextureRelease(sc->frame_image.texture);
    sc->frame_image.texture = nullptr;
  }

  WGPUSurfaceTexture st = WGPU_SURFACE_TEXTURE_INIT;
  wgpuSurfaceGetCurrentTexture(sc->surface, &st);
  if (st.status == WGPUSurfaceGetCurrentTextureStatus_Timeout) {
    if (st.texture) wgpuTextureRelease(st.texture);
    return VK_TIMEOUT;
  }
  if (st.status == WGPUSurfaceGetCurrentTextureStatus_Lost) {
    if (st.texture) wgpuTextureRelease(st.texture);
    return VK_ERROR_SURFACE_LOST_KHR;
  }
  if (st.status == WGPUSurfaceGetCurrentTextureStatus_Outdated || !st.texture) {
    if (st.texture) wgpuTextureRelease(st.texture);
    return VK_ERROR_OUT_OF_DATE_KHR;
  }
  const uint32_t tex_w = wgpuTextureGetWidth(st.texture);
  const uint32_t tex_h = wgpuTextureGetHeight(st.texture);
  if (tex_w != sc->width || tex_h != sc->height) {
    wgpuTextureRelease(st.texture);
    return VK_ERROR_OUT_OF_DATE_KHR;
  }
  sc->frame_image.texture = st.texture;
  sc->frame_image.default_view = wgpuTextureCreateView(st.texture, nullptr);
  sc->acquired = true;
  if (pImageIndex) *pImageIndex = 0;
  return (st.status == WGPUSurfaceGetCurrentTextureStatus_SuccessSuboptimal) ? VK_SUBOPTIMAL_KHR : VK_SUCCESS;
}

VKAPI_ATTR VkResult VKAPI_CALL vkQueuePresentKHR(VkQueue, const VkPresentInfoKHR* pPresentInfo) {
  if (pPresentInfo && pPresentInfo->swapchainCount > 0 && pPresentInfo->pSwapchains) {
    auto* sc = reinterpret_cast<WgpuSwapchainObj*>(pPresentInfo->pSwapchains[0]);
    if (sc && sc->acquired) {
      // On browser WebGPU (emdawnwebgpu), the canvas automatically presents when returning
      // to requestAnimationFrame; wgpuSurfacePresent is explicitly unsupported and aborts.
      if (sc->frame_image.default_view) {
        wgpuTextureViewRelease(sc->frame_image.default_view);
        sc->frame_image.default_view = nullptr;
      }
      if (sc->frame_image.texture) {
        wgpuTextureRelease(sc->frame_image.texture);
        sc->frame_image.texture = nullptr;
      }
      sc->acquired = false;
    }
  }
  {
    std::string dl_name;
    {
      std::lock_guard<std::mutex> lk(g_download_mutex);
      if (!g_pending_download_name.empty()) {
        dl_name = std::move(g_pending_download_name);
        g_pending_download_name.clear();
      }
    }
    if (!dl_name.empty()) {
      js_export_canvas_png(dl_name.c_str());
    }
  }
  // Yield cleanly to browser requestAnimationFrame so OffscreenCanvas presents every vsync.
  js_raf_yield();
  return VK_SUCCESS;
}

// ---------------------------------------------------------------------------
// VMA Buffer & Image Allocation
// ---------------------------------------------------------------------------

VkResult vmaCreateAllocator(const VmaAllocatorCreateInfo* pCreateInfo, VmaAllocator* pAllocator) {
  *pAllocator = reinterpret_cast<VmaAllocator>(pCreateInfo->device);
  return VK_SUCCESS;
}

void vmaDestroyAllocator(VmaAllocator) {}

VkResult vmaCreateBuffer(VmaAllocator allocator, const VkBufferCreateInfo* pBufferCreateInfo,
                         const VmaAllocationCreateInfo* pAllocInfo, VkBuffer* pBuffer, VmaAllocation* pAllocation,
                         VmaAllocationInfo* pAllocationInfo) {
  auto* d = reinterpret_cast<WgpuDeviceObj*>(allocator);
  auto* b = new WgpuBufferObj();
  b->dev = d;
  b->size = std::max<VkDeviceSize>(4, (pBufferCreateInfo->size + 3u) & ~VkDeviceSize(3u));
  b->usage = pBufferCreateInfo->usage;

  const bool host_access =
      pAllocInfo && ((pAllocInfo->flags & (VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT |
                                           VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT |
                                           VMA_ALLOCATION_CREATE_MAPPED_BIT)) != 0 ||
                     (pAllocInfo->requiredFlags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) != 0);
  b->host_visible = host_access;
  if (host_access && pAllocInfo && (pAllocInfo->flags & VMA_ALLOCATION_CREATE_MAPPED_BIT)) {
    b->mapped = true;
  }

  WGPUBufferUsage wusage = WGPUBufferUsage_CopyDst | WGPUBufferUsage_CopySrc;
  if (b->usage & VK_BUFFER_USAGE_VERTEX_BUFFER_BIT) wusage |= WGPUBufferUsage_Vertex;
  if (b->usage & VK_BUFFER_USAGE_INDEX_BUFFER_BIT) wusage |= WGPUBufferUsage_Index;
  if (b->usage & VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT) wusage |= WGPUBufferUsage_Uniform;
  if (b->usage & VK_BUFFER_USAGE_STORAGE_BUFFER_BIT) wusage |= WGPUBufferUsage_Storage;

  const bool is_gpu_buffer =
      (b->usage & (VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT |
                   VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT)) != 0;

  if (is_gpu_buffer || !host_access) {
    WGPUBufferDescriptor desc = WGPU_BUFFER_DESCRIPTOR_INIT;
    desc.size = b->size;
    desc.usage = wusage;
    b->buffer = wgpuDeviceCreateBuffer(d->device, &desc);
  }
  if (host_access) {
    b->cpu_data.resize(size_t(b->size), 0);
    // Only register GPU-readable host buffers for pre-submit flushing; pure staging buffers
    // are read directly by vkCmdCopyBuffer/ToImage and may be created/destroyed off-thread.
    if (is_gpu_buffer) {
      std::lock_guard<std::mutex> lk(d->mutex);
      d->host_buffers.push_back(b);
    }
  }

  d->total_alloc_bytes.fetch_add(b->size, std::memory_order_relaxed);
  d->total_alloc_count.fetch_add(1u, std::memory_order_relaxed);
  *pBuffer = reinterpret_cast<VkBuffer>(b);
  *pAllocation = reinterpret_cast<VmaAllocation>(b);
  if (pAllocationInfo) {
    std::memset(pAllocationInfo, 0, sizeof(*pAllocationInfo));
    pAllocationInfo->size = b->size;
    pAllocationInfo->pMappedData = host_access ? b->cpu_data.data() : nullptr;
  }
  return VK_SUCCESS;
}

void vmaDestroyBuffer(VmaAllocator allocator, VkBuffer buffer, VmaAllocation) {
  auto* d = reinterpret_cast<WgpuDeviceObj*>(allocator);
  auto* b = reinterpret_cast<WgpuBufferObj*>(buffer);
  if (!b) return;
  if (b->host_visible && b->buffer && d) {
    std::lock_guard<std::mutex> lk(d->mutex);
    auto it = std::find(d->host_buffers.begin(), d->host_buffers.end(), b);
    if (it != d->host_buffers.end()) d->host_buffers.erase(it);
  }
  if (b->buffer) wgpuBufferRelease(b->buffer);
  if (d) {
    uint64_t cur = d->total_alloc_bytes.load(std::memory_order_relaxed);
    while (!d->total_alloc_bytes.compare_exchange_weak(cur, cur > b->size ? (cur - b->size) : 0ull,
                                                       std::memory_order_relaxed)) {}
    uint32_t cnt = d->total_alloc_count.load(std::memory_order_relaxed);
    while (cnt > 0 && !d->total_alloc_count.compare_exchange_weak(cnt, cnt - 1u, std::memory_order_relaxed)) {}
  }
  delete b;
}

VkResult vmaCreateImage(VmaAllocator allocator, const VkImageCreateInfo* pImgInfo, const VmaAllocationCreateInfo*,
                        VkImage* pImage, VmaAllocation* pAllocation, VmaAllocationInfo* pAllocationInfo) {
  auto* d = reinterpret_cast<WgpuDeviceObj*>(allocator);
  auto* img = new WgpuImageObj();
  img->dev = d;
  img->width = std::max(1u, pImgInfo->extent.width);
  img->height = std::max(1u, pImgInfo->extent.height);
  img->depth = std::max(1u, pImgInfo->extent.depth);
  img->mip_levels = std::max(1u, pImgInfo->mipLevels);
  img->array_layers = std::max(1u, pImgInfo->arrayLayers);
  img->samples = clamp_wgpu_sample_count(pImgInfo->samples);
  img->image_type = pImgInfo->imageType;
  img->vk_format = pImgInfo->format;
  const bool bc_fmt = is_bc_vk_format(img->vk_format);
  const bool bc_missing = bc_fmt && d && d->inst && !d->inst->bc_supported;
  // WebGPU strictly requires block-compressed textures to have base dimensions
  // divisible by 4x4 (unlike Vulkan, which allows e.g. 4x1 BC1 strip textures).
  // Route non-block-aligned BC textures through the software RGBA8 decoder so
  // UVs, mip chains, and WebGPU validation stay exact.
  // WebGPU has no VkImageView component swizzle, so native BC4 samples as
  // (R, 0, 0, 1) instead of (R, R, R, 1) — breaking world AO (.rgb average)
  // and hub interior AO (.g). Routing BC4 through sw_bc_fallback expands to
  // (R, R, R, 1) RGBA8 identically to Vulkan/Metal/DX12.
  const bool bc4_swizzle =
      (img->vk_format == VK_FORMAT_BC4_UNORM_BLOCK || img->vk_format == VK_FORMAT_BC4_SNORM_BLOCK);
  const bool bc_unaligned = bc_fmt && (((img->width & 3u) != 0u) || ((img->height & 3u) != 0u));
  if (bc_missing || bc_unaligned || bc4_swizzle) {
    img->sw_bc_fallback = true;
    img->wgpu_format = is_srgb_bc_vk_format(img->vk_format) ? WGPUTextureFormat_RGBA8UnormSrgb
                                                            : WGPUTextureFormat_RGBA8Unorm;
  } else {
    img->wgpu_format = vk_to_wgpu_format(pImgInfo->format);
  }
  img->is_cube = (pImgInfo->flags & VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT) != 0;

  WGPUTextureUsage wusage = WGPUTextureUsage_CopyDst | WGPUTextureUsage_CopySrc;
  if (pImgInfo->usage & (VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)) {
    wusage |= WGPUTextureUsage_TextureBinding;
  }
  if (pImgInfo->usage & (VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT)) {
    wusage |= WGPUTextureUsage_RenderAttachment;
  }
  // MSAA depth attachments need TextureBinding so vkCmdEndRendering can resolve sample 0 via texture_depth_multisampled_2d.
  if (img->samples > 1u && is_depth_vk_format(img->vk_format)) {
    wusage |= WGPUTextureUsage_TextureBinding;
  }
  // Only add RenderAttachment for blit/clear destinations when the WebGPU format is actually renderable.
  const bool rg11b10_ok = d && d->inst && d->inst->rg11b10_renderable;
  if (img->image_type == VK_IMAGE_TYPE_2D && (pImgInfo->usage & VK_IMAGE_USAGE_TRANSFER_DST_BIT) &&
      is_wgpu_renderable_format(img->wgpu_format, rg11b10_ok)) {
    wusage |= WGPUTextureUsage_RenderAttachment;
  }

  WGPUTextureDescriptor td = WGPU_TEXTURE_DESCRIPTOR_INIT;
  td.dimension = (img->image_type == VK_IMAGE_TYPE_3D) ? WGPUTextureDimension_3D : WGPUTextureDimension_2D;
  td.size = {img->width, img->height, (img->image_type == VK_IMAGE_TYPE_3D) ? img->depth : img->array_layers};
  td.mipLevelCount = img->mip_levels;
  td.sampleCount = img->samples;
  td.format = img->wgpu_format;
  td.usage = wusage;
  img->wgpu_usage = wusage;
  img->texture = wgpuDeviceCreateTexture(d->device, &td);

  uint32_t bw = 1, bh = 1, bpb = 4;
  format_block_metrics(img->vk_format, bw, bh, bpb);
  const uint64_t est_bytes = uint64_t((img->width + bw - 1) / bw) * uint64_t((img->height + bh - 1) / bh) * bpb *
                             img->depth * img->array_layers * img->samples;
  img->est_bytes = est_bytes;
  d->total_alloc_bytes.fetch_add(est_bytes, std::memory_order_relaxed);
  d->total_alloc_count.fetch_add(1u, std::memory_order_relaxed);

  *pImage = reinterpret_cast<VkImage>(img);
  *pAllocation = reinterpret_cast<VmaAllocation>(img);
  if (pAllocationInfo) {
    std::memset(pAllocationInfo, 0, sizeof(*pAllocationInfo));
    pAllocationInfo->size = est_bytes;
  }
  return VK_SUCCESS;
}

void vmaDestroyImage(VmaAllocator allocator, VkImage image, VmaAllocation) {
  auto* d = reinterpret_cast<WgpuDeviceObj*>(allocator);
  auto* img = reinterpret_cast<WgpuImageObj*>(image);
  if (!img || img->is_swapchain) return;
  if (img->default_view) wgpuTextureViewRelease(img->default_view);
  if (img->texture) wgpuTextureRelease(img->texture);
  if (d) {
    uint64_t cur = d->total_alloc_bytes.load(std::memory_order_relaxed);
    while (!d->total_alloc_bytes.compare_exchange_weak(
        cur, cur > img->est_bytes ? (cur - img->est_bytes) : 0ull, std::memory_order_relaxed)) {}
    uint32_t cnt = d->total_alloc_count.load(std::memory_order_relaxed);
    while (cnt > 0 && !d->total_alloc_count.compare_exchange_weak(cnt, cnt - 1u, std::memory_order_relaxed)) {}
  }
  delete img;
}

VkResult vmaMapMemory(VmaAllocator, VmaAllocation allocation, void** ppData) {
  auto* b = reinterpret_cast<WgpuBufferObj*>(allocation);
  if (!b || b->cpu_data.empty()) return VK_ERROR_MEMORY_MAP_FAILED;
  b->mapped = true;
  b->dirty = true;
  *ppData = b->cpu_data.data();
  return VK_SUCCESS;
}

void vmaUnmapMemory(VmaAllocator, VmaAllocation allocation) {
  auto* b = reinterpret_cast<WgpuBufferObj*>(allocation);
  if (!b) return;
  b->mapped = false;
  b->dirty = true;
  if (b->buffer && !b->cpu_data.empty() && b->dev) {
    const bool is_gpu_readable =
        (b->usage & (VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT |
                     VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT)) != 0;
    if (is_gpu_readable) {
      wgpuQueueWriteBuffer(b->dev->queue, b->buffer, 0, b->cpu_data.data(), size_t(b->size));
      b->dirty = false;
    }
  }
}

void vmaCalculateStatistics(VmaAllocator allocator, VmaTotalStatistics* pStats) {
  std::memset(pStats, 0, sizeof(*pStats));
  auto* d = reinterpret_cast<WgpuDeviceObj*>(allocator);
  if (!d) return;
  const uint64_t bytes = d->total_alloc_bytes.load(std::memory_order_relaxed);
  const uint32_t count = d->total_alloc_count.load(std::memory_order_relaxed);
  pStats->total.statistics.blockCount = 1;
  pStats->total.statistics.allocationCount = count;
  pStats->total.statistics.blockBytes = bytes;
  pStats->total.statistics.allocationBytes = bytes;
}

void vmaGetHeapBudgets(VmaAllocator allocator, VmaBudget* pBudgets) {
  std::memset(pBudgets, 0, sizeof(VmaBudget));
  auto* d = reinterpret_cast<WgpuDeviceObj*>(allocator);
  if (!d) return;
  pBudgets[0].usage = d->total_alloc_bytes.load(std::memory_order_relaxed);
  pBudgets[0].budget = 2ull * 1024ull * 1024ull * 1024ull;
}

// ---------------------------------------------------------------------------
// ImageViews, Samplers, Shaders, Descriptors, Pipelines
// ---------------------------------------------------------------------------

VKAPI_ATTR VkResult VKAPI_CALL vkCreateImageView(VkDevice, const VkImageViewCreateInfo* pCreateInfo,
                                                 const VkAllocationCallbacks*, VkImageView* pView) {
  auto* img = reinterpret_cast<WgpuImageObj*>(pCreateInfo->image);
  auto* iv = new WgpuImageViewObj();
  iv->image = img;
  iv->view_type = pCreateInfo->viewType;
  iv->vk_format = pCreateInfo->format != VK_FORMAT_UNDEFINED ? pCreateInfo->format : img->vk_format;
  iv->base_mip = pCreateInfo->subresourceRange.baseMipLevel;
  iv->mip_count = (pCreateInfo->subresourceRange.levelCount == VK_REMAINING_MIP_LEVELS)
                      ? (img->mip_levels - iv->base_mip)
                      : pCreateInfo->subresourceRange.levelCount;
  iv->base_layer = pCreateInfo->subresourceRange.baseArrayLayer;
  iv->layer_count = (pCreateInfo->subresourceRange.layerCount == VK_REMAINING_ARRAY_LAYERS)
                        ? (img->array_layers - iv->base_layer)
                        : pCreateInfo->subresourceRange.layerCount;

  if (!img->is_swapchain && img->texture) {
    // WebGPU lacks native VkImageView component swizzles: record non-identity
    // mappings before texture upload and upgrade BC/R8/RG8 targets to RGBA8
    // so vkCmdCopyBufferToImage applies exact channel swizzles (BC4/R8 AO,
    // swizzled Xbox 360 .xds liveries, dirt masks).
    if (!img->uploaded && is_non_identity_swizzle(pCreateInfo->components)) {
      img->swizzle = pCreateInfo->components;
      img->has_custom_swizzle = true;
      const bool need_rgba_recreate =
          (!img->sw_bc_fallback && is_bc_vk_format(img->vk_format)) ||
          img->vk_format == VK_FORMAT_R8_UNORM || img->vk_format == VK_FORMAT_R8_SNORM ||
          img->vk_format == VK_FORMAT_R8G8_UNORM || img->vk_format == VK_FORMAT_R8G8_SNORM;
      if (need_rgba_recreate && img->dev && img->dev->device) {
        if (is_bc_vk_format(img->vk_format)) img->sw_bc_fallback = true;
        img->wgpu_format = is_srgb_bc_vk_format(img->vk_format) ? WGPUTextureFormat_RGBA8UnormSrgb
                                                                : WGPUTextureFormat_RGBA8Unorm;
        wgpuTextureRelease(img->texture);
        WGPUTextureDescriptor td = WGPU_TEXTURE_DESCRIPTOR_INIT;
        td.dimension = (img->image_type == VK_IMAGE_TYPE_3D) ? WGPUTextureDimension_3D : WGPUTextureDimension_2D;
        td.size = {img->width, img->height, (img->image_type == VK_IMAGE_TYPE_3D) ? img->depth : img->array_layers};
        td.mipLevelCount = img->mip_levels;
        td.sampleCount = img->samples;
        td.format = img->wgpu_format;
        td.usage = img->wgpu_usage ? img->wgpu_usage
                                   : (WGPUTextureUsage_CopyDst | WGPUTextureUsage_CopySrc |
                                      WGPUTextureUsage_TextureBinding);
        img->texture = wgpuDeviceCreateTexture(img->dev->device, &td);
      }
    }
    WGPUTextureViewDescriptor vd = WGPU_TEXTURE_VIEW_DESCRIPTOR_INIT;
    vd.format = (img->sw_bc_fallback || img->has_custom_swizzle) ? img->wgpu_format : vk_to_wgpu_format(iv->vk_format);
    if (iv->view_type == VK_IMAGE_VIEW_TYPE_CUBE) vd.dimension = WGPUTextureViewDimension_Cube;
    else if (iv->view_type == VK_IMAGE_VIEW_TYPE_3D) vd.dimension = WGPUTextureViewDimension_3D;
    else if (iv->view_type == VK_IMAGE_VIEW_TYPE_2D_ARRAY) vd.dimension = WGPUTextureViewDimension_2DArray;
    else vd.dimension = WGPUTextureViewDimension_2D;
    vd.baseMipLevel = iv->base_mip;
    vd.mipLevelCount = iv->mip_count;
    vd.baseArrayLayer = iv->base_layer;
    vd.arrayLayerCount = iv->layer_count;
    vd.aspect = is_depth_vk_format(iv->vk_format) ? WGPUTextureAspect_DepthOnly : WGPUTextureAspect_All;
    iv->view = wgpuTextureCreateView(img->texture, &vd);
  }
  *pView = reinterpret_cast<VkImageView>(iv);
  return VK_SUCCESS;
}

VKAPI_ATTR void VKAPI_CALL vkDestroyImageView(VkDevice, VkImageView imageView, const VkAllocationCallbacks*) {
  auto* iv = reinterpret_cast<WgpuImageViewObj*>(imageView);
  if (!iv) return;
  if (iv->view) wgpuTextureViewRelease(iv->view);
  delete iv;
}

VKAPI_ATTR VkResult VKAPI_CALL vkCreateSampler(VkDevice device, const VkSamplerCreateInfo* pInfo,
                                               const VkAllocationCallbacks*, VkSampler* pSampler) {
  auto* d = reinterpret_cast<WgpuDeviceObj*>(device);
  auto* s = new WgpuSamplerObj();
  WGPUSamplerDescriptor sd = WGPU_SAMPLER_DESCRIPTOR_INIT;
  sd.addressModeU = vk_to_wgpu_address(pInfo->addressModeU);
  sd.addressModeV = vk_to_wgpu_address(pInfo->addressModeV);
  sd.addressModeW = vk_to_wgpu_address(pInfo->addressModeW);
  sd.magFilter = (pInfo->magFilter == VK_FILTER_NEAREST) ? WGPUFilterMode_Nearest : WGPUFilterMode_Linear;
  sd.minFilter = (pInfo->minFilter == VK_FILTER_NEAREST) ? WGPUFilterMode_Nearest : WGPUFilterMode_Linear;
  sd.mipmapFilter = (pInfo->mipmapMode == VK_SAMPLER_MIPMAP_MODE_NEAREST) ? WGPUMipmapFilterMode_Nearest
                                                                          : WGPUMipmapFilterMode_Linear;
  sd.lodMinClamp = std::max(0.0f, pInfo->minLod);
  sd.lodMaxClamp = std::max(sd.lodMinClamp, std::min(32.0f, pInfo->maxLod));
  const bool linear_all = (sd.magFilter == WGPUFilterMode_Linear && sd.minFilter == WGPUFilterMode_Linear &&
                           sd.mipmapFilter == WGPUMipmapFilterMode_Linear);
  sd.maxAnisotropy = (pInfo->anisotropyEnable && linear_all)
                         ? uint16_t(std::clamp(pInfo->maxAnisotropy, 1.0f, 16.0f))
                         : uint16_t(1);
  if (pInfo->compareEnable) {
    sd.compare = vk_to_wgpu_compare(pInfo->compareOp);
    s->is_comparison = true;
  }
  s->is_filtering = (sd.magFilter == WGPUFilterMode_Linear || sd.minFilter == WGPUFilterMode_Linear ||
                     sd.mipmapFilter == WGPUMipmapFilterMode_Linear);
  s->sampler = wgpuDeviceCreateSampler(d->device, &sd);

  // Also create a nearest fallback for UnfilterableFloat depth-as-2D bindings if this sampler is linear.
  if (s->is_filtering && !s->is_comparison) {
    WGPUSamplerDescriptor nsd = sd;
    nsd.magFilter = WGPUFilterMode_Nearest;
    nsd.minFilter = WGPUFilterMode_Nearest;
    nsd.mipmapFilter = WGPUMipmapFilterMode_Nearest;
    nsd.maxAnisotropy = 1;
    s->nearest_fallback = wgpuDeviceCreateSampler(d->device, &nsd);
  }
  *pSampler = reinterpret_cast<VkSampler>(s);
  return VK_SUCCESS;
}

VKAPI_ATTR void VKAPI_CALL vkDestroySampler(VkDevice, VkSampler sampler, const VkAllocationCallbacks*) {
  auto* s = reinterpret_cast<WgpuSamplerObj*>(sampler);
  if (!s) return;
  if (s->sampler) wgpuSamplerRelease(s->sampler);
  if (s->nearest_fallback) wgpuSamplerRelease(s->nearest_fallback);
  delete s;
}

VKAPI_ATTR VkResult VKAPI_CALL vkCreateShaderModule(VkDevice device, const VkShaderModuleCreateInfo* pCreateInfo,
                                                    const VkAllocationCallbacks*, VkShaderModule* pShaderModule) {
  auto* d = reinterpret_cast<WgpuDeviceObj*>(device);
  auto* sm = new WgpuShaderModuleObj();
  if (pCreateInfo && pCreateInfo->pCode && pCreateInfo->codeSize >= 8 && pCreateInfo->pCode[0] == kWgslMagic) {
    const uint32_t byte_len = pCreateInfo->pCode[1];
    if (byte_len > 0 && size_t(byte_len) + 8 <= pCreateInfo->codeSize) {
      sm->wgsl.assign(reinterpret_cast<const char*>(pCreateInfo->pCode + 2), byte_len);
      parse_wgsl_reflection(sm->wgsl, sm->bindings, sm->overrides);
      WGPUShaderSourceWGSL src = WGPU_SHADER_SOURCE_WGSL_INIT;
      src.code = wgpu_sv(sm->wgsl);
      WGPUShaderModuleDescriptor md = WGPU_SHADER_MODULE_DESCRIPTOR_INIT;
      md.nextInChain = &src.chain;
      sm->module = wgpuDeviceCreateShaderModule(d->device, &md);
    }
  }
  *pShaderModule = reinterpret_cast<VkShaderModule>(sm);
  return VK_SUCCESS;
}

VKAPI_ATTR void VKAPI_CALL vkDestroyShaderModule(VkDevice, VkShaderModule shaderModule, const VkAllocationCallbacks*) {
  auto* sm = reinterpret_cast<WgpuShaderModuleObj*>(shaderModule);
  if (!sm) return;
  if (sm->module) wgpuShaderModuleRelease(sm->module);
  delete sm;
}

VKAPI_ATTR VkResult VKAPI_CALL vkCreateDescriptorSetLayout(VkDevice, const VkDescriptorSetLayoutCreateInfo* pInfo,
                                                           const VkAllocationCallbacks*,
                                                           VkDescriptorSetLayout* pSetLayout) {
  auto* dsl = new WgpuDescriptorSetLayoutObj();
  for (uint32_t i = 0; i < pInfo->bindingCount; ++i) {
    const auto& b = pInfo->pBindings[i];
    dsl->bindings.push_back({b.binding, b.descriptorType, b.descriptorCount, b.stageFlags});
  }
  *pSetLayout = reinterpret_cast<VkDescriptorSetLayout>(dsl);
  return VK_SUCCESS;
}

VKAPI_ATTR void VKAPI_CALL vkDestroyDescriptorSetLayout(VkDevice, VkDescriptorSetLayout setLayout,
                                                        const VkAllocationCallbacks*) {
  delete reinterpret_cast<WgpuDescriptorSetLayoutObj*>(setLayout);
}

VKAPI_ATTR VkResult VKAPI_CALL vkCreatePipelineLayout(VkDevice, const VkPipelineLayoutCreateInfo* pInfo,
                                                      const VkAllocationCallbacks*, VkPipelineLayout* pLayout) {
  auto* pl = new WgpuPipelineLayoutObj();
  for (uint32_t i = 0; i < pInfo->setLayoutCount; ++i) {
    pl->set_layouts.push_back(reinterpret_cast<WgpuDescriptorSetLayoutObj*>(pInfo->pSetLayouts[i]));
  }
  for (uint32_t i = 0; i < pInfo->pushConstantRangeCount; ++i) {
    pl->push_constant_size =
        std::max(pl->push_constant_size, pInfo->pPushConstantRanges[i].offset + pInfo->pPushConstantRanges[i].size);
  }
  *pLayout = reinterpret_cast<VkPipelineLayout>(pl);
  return VK_SUCCESS;
}

VKAPI_ATTR void VKAPI_CALL vkDestroyPipelineLayout(VkDevice, VkPipelineLayout layout, const VkAllocationCallbacks*) {
  delete reinterpret_cast<WgpuPipelineLayoutObj*>(layout);
}

VKAPI_ATTR VkResult VKAPI_CALL vkCreateDescriptorPool(VkDevice, const VkDescriptorPoolCreateInfo*,
                                                      const VkAllocationCallbacks*, VkDescriptorPool* pPool) {
  *pPool = reinterpret_cast<VkDescriptorPool>(new std::vector<WgpuDescriptorSetObj*>());
  return VK_SUCCESS;
}

VKAPI_ATTR void VKAPI_CALL vkDestroyDescriptorPool(VkDevice, VkDescriptorPool pool, const VkAllocationCallbacks*) {
  auto* vec = reinterpret_cast<std::vector<WgpuDescriptorSetObj*>*>(pool);
  if (!vec) return;
  for (auto* ds : *vec) delete ds;
  delete vec;
}

VKAPI_ATTR VkResult VKAPI_CALL vkAllocateDescriptorSets(VkDevice device, const VkDescriptorSetAllocateInfo* pInfo,
                                                        VkDescriptorSet* pSets) {
  auto* d = reinterpret_cast<WgpuDeviceObj*>(device);
  auto* pool = reinterpret_cast<std::vector<WgpuDescriptorSetObj*>*>(pInfo->descriptorPool);
  for (uint32_t i = 0; i < pInfo->descriptorSetCount; ++i) {
    auto* ds = new WgpuDescriptorSetObj();
    ds->dev = d;
    ds->layout = reinterpret_cast<WgpuDescriptorSetLayoutObj*>(pInfo->pSetLayouts[i]);
    if (pool) pool->push_back(ds);
    pSets[i] = reinterpret_cast<VkDescriptorSet>(ds);
  }
  return VK_SUCCESS;
}

VKAPI_ATTR VkResult VKAPI_CALL vkFreeDescriptorSets(VkDevice, VkDescriptorPool descriptorPool, uint32_t descriptorSetCount,
                                                    const VkDescriptorSet* pDescriptorSets) {
  auto* pool = reinterpret_cast<std::vector<WgpuDescriptorSetObj*>*>(descriptorPool);
  for (uint32_t i = 0; i < descriptorSetCount; ++i) {
    auto* ds = reinterpret_cast<WgpuDescriptorSetObj*>(pDescriptorSets[i]);
    if (!ds) continue;
    if (pool) {
      pool->erase(std::remove(pool->begin(), pool->end(), ds), pool->end());
    }
    delete ds;
  }
  return VK_SUCCESS;
}

VKAPI_ATTR void VKAPI_CALL vkUpdateDescriptorSets(VkDevice, uint32_t writeCount, const VkWriteDescriptorSet* pWrites,
                                                  uint32_t, const VkCopyDescriptorSet*) {
  for (uint32_t i = 0; i < writeCount; ++i) {
    const auto& w = pWrites[i];
    auto* ds = reinterpret_cast<WgpuDescriptorSetObj*>(w.dstSet);
    if (!ds) continue;
    auto& br = ds->bindings[w.dstBinding];
    br.type = w.descriptorType;
    if (w.descriptorType == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER ||
        w.descriptorType == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC ||
        w.descriptorType == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER) {
      if (w.pBufferInfo && w.descriptorCount > 0) {
        br.buffer = reinterpret_cast<WgpuBufferObj*>(w.pBufferInfo[0].buffer);
        br.offset = w.pBufferInfo[0].offset;
        br.range = w.pBufferInfo[0].range;
      }
    } else if (w.pImageInfo && w.descriptorCount > 0) {
      const size_t need = size_t(w.dstArrayElement) + size_t(w.descriptorCount);
      if (br.views.size() < need) br.views.resize(need, nullptr);
      if (br.samplers.size() < need) br.samplers.resize(need, nullptr);
      for (uint32_t j = 0; j < w.descriptorCount; ++j) {
        br.views[w.dstArrayElement + j] = reinterpret_cast<WgpuImageViewObj*>(w.pImageInfo[j].imageView);
        br.samplers[w.dstArrayElement + j] = reinterpret_cast<WgpuSamplerObj*>(w.pImageInfo[j].sampler);
      }
    }
    ++ds->version;
  }
}

VKAPI_ATTR VkResult VKAPI_CALL vkCreateGraphicsPipelines(VkDevice device, VkPipelineCache, uint32_t createInfoCount,
                                                         const VkGraphicsPipelineCreateInfo* pCreateInfos,
                                                         const VkAllocationCallbacks*, VkPipeline* pPipelines) {
  auto* d = reinterpret_cast<WgpuDeviceObj*>(device);
  for (uint32_t i = 0; i < createInfoCount; ++i) {
    const auto& ci = pCreateInfos[i];
    auto* po = new WgpuPipelineObj();
    po->dev = d;
    po->vk_layout = reinterpret_cast<WgpuPipelineLayoutObj*>(ci.layout);

    // Extract vertex & fragment shader modules and specialization constants.
    auto extract_consts = [](WgpuShaderModuleObj* sm, const VkSpecializationInfo* si,
                             std::vector<std::pair<std::string, double>>& out) {
      if (!sm || !si || !si->pData) return;
      for (uint32_t k = 0; k < si->mapEntryCount; ++k) {
        const auto& me = si->pMapEntries[k];
        const auto* ptr = static_cast<const uint8_t*>(si->pData) + me.offset;
        WgslOverrideType ot = WgslOverrideType::kBool;
        bool found = false;
        for (const auto& ov : sm->overrides) {
          if (ov.id == me.constantID) {
            ot = ov.type;
            found = true;
            break;
          }
        }
        if (!found) continue;
        double val = 0.0;
        if (ot == WgslOverrideType::kBool) {
          uint32_t b = 0;
          if (me.size >= 4) std::memcpy(&b, ptr, 4);
          else if (me.size >= 1) b = *ptr;
          val = (b != 0) ? 1.0 : 0.0;
        } else if (ot == WgslOverrideType::kI32) {
          int32_t v = 0;
          if (me.size >= 4) std::memcpy(&v, ptr, 4);
          val = double(v);
        } else if (ot == WgslOverrideType::kU32) {
          uint32_t v = 0;
          if (me.size >= 4) std::memcpy(&v, ptr, 4);
          val = double(v);
        } else {
          float v = 0.0f;
          if (me.size >= 4) std::memcpy(&v, ptr, 4);
          val = double(v);
        }
        out.push_back({std::to_string(me.constantID), val});
      }
    };

    WgpuShaderModuleObj* vs_obj = nullptr;
    WgpuShaderModuleObj* fs_obj = nullptr;
    for (uint32_t s = 0; s < ci.stageCount; ++s) {
      const auto& st = ci.pStages[s];
      auto* sm = reinterpret_cast<WgpuShaderModuleObj*>(st.module);
      if (st.stage == VK_SHADER_STAGE_VERTEX_BIT) {
        vs_obj = sm;
        if (sm && sm->module) {
          po->vs_mod = sm->module;
          wgpuShaderModuleAddRef(po->vs_mod);
        }
        extract_consts(sm, st.pSpecializationInfo, po->vs_consts);
      } else if (st.stage == VK_SHADER_STAGE_FRAGMENT_BIT) {
        fs_obj = sm;
        if (sm && sm->module) {
          po->fs_mod = sm->module;
          wgpuShaderModuleAddRef(po->fs_mod);
        }
        extract_consts(sm, st.pSpecializationInfo, po->fs_consts);
      }
    }

    // Build exact WebGPU BindGroupLayouts from reflected WGSL bindings + VkDescriptorSetLayout dynamic flags.
    std::array<std::unordered_map<uint32_t, WgpuBglSignatureEntry>, 2> merged;
    auto add_shader_bindings = [&](WgpuShaderModuleObj* sm, WGPUShaderStage stage_bit) {
      if (!sm) return;
      for (const auto& b : sm->bindings) {
        if (b.group == 2u) {
          po->uses_push_constants = true;
          continue;
        }
        if (b.group >= 2u) continue;
        auto& map = merged[b.group];
        auto it = map.find(b.binding);
        if (it == map.end()) {
          bool is_dyn = false;
          if (po->vk_layout && b.group < po->vk_layout->set_layouts.size() && po->vk_layout->set_layouts[b.group]) {
            for (const auto& spec : po->vk_layout->set_layouts[b.group]->bindings) {
              if (spec.binding == b.binding &&
                  (spec.type == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC ||
                   spec.type == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC)) {
                is_dyn = true;
              }
            }
          }
          map[b.binding] = {b.binding, b.kind, is_dyn, stage_bit};
        } else {
          it->second.visibility |= stage_bit;
        }
      }
    };
    add_shader_bindings(vs_obj, WGPUShaderStage_Vertex);
    add_shader_bindings(fs_obj, WGPUShaderStage_Fragment);

    WGPUBindGroupLayout bgls[3] = {d->empty_bgl, d->empty_bgl, d->push_bgl};
    uint32_t bgl_count = 0;
    for (uint32_t g = 0; g < 2; ++g) {
      auto& vec = po->group_entries[g];
      vec.reserve(merged[g].size());
      for (const auto& [bind, entry] : merged[g]) vec.push_back(entry);
      std::sort(vec.begin(), vec.end(),
                [](const WgpuBglSignatureEntry& a, const WgpuBglSignatureEntry& b) { return a.binding < b.binding; });
      po->group_bgls[g] = get_or_create_bgl(d, vec);
      bgls[g] = po->group_bgls[g];
      if (!vec.empty()) bgl_count = g + 1;
    }
    if (po->uses_push_constants) bgl_count = 3;

    WGPUPipelineLayoutDescriptor pld = WGPU_PIPELINE_LAYOUT_DESCRIPTOR_INIT;
    pld.bindGroupLayoutCount = bgl_count;
    pld.bindGroupLayouts = bgl_count > 0 ? bgls : nullptr;
    po->wgpu_layout = wgpuDeviceCreatePipelineLayout(d->device, &pld);

    // Vertex input state
    if (ci.pVertexInputState) {
      po->vb_bindings.assign(ci.pVertexInputState->pVertexBindingDescriptions,
                             ci.pVertexInputState->pVertexBindingDescriptions +
                                 ci.pVertexInputState->vertexBindingDescriptionCount);
      po->vb_attribs.assign(ci.pVertexInputState->pVertexAttributeDescriptions,
                            ci.pVertexInputState->pVertexAttributeDescriptions +
                                ci.pVertexInputState->vertexAttributeDescriptionCount);
    }

    // Dynamic rendering attachment formats from pNext
    for (const auto* next = static_cast<const VkBaseInStructure*>(ci.pNext); next; next = next->pNext) {
      if (next->sType == VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO) {
        const auto* pri = reinterpret_cast<const VkPipelineRenderingCreateInfo*>(next);
        for (uint32_t c = 0; c < pri->colorAttachmentCount; ++c) {
          po->color_formats.push_back(vk_to_wgpu_format(pri->pColorAttachmentFormats[c]));
        }
        if (pri->depthAttachmentFormat != VK_FORMAT_UNDEFINED) {
          po->depth_format = vk_to_wgpu_format(pri->depthAttachmentFormat);
        }
      }
    }

    if (ci.pColorBlendState && ci.pColorBlendState->pAttachments) {
      po->blend_states.assign(ci.pColorBlendState->pAttachments,
                              ci.pColorBlendState->pAttachments + ci.pColorBlendState->attachmentCount);
    }
    if (ci.pDepthStencilState) {
      po->depth_test = ci.pDepthStencilState->depthTestEnable != VK_FALSE;
      po->depth_write = ci.pDepthStencilState->depthWriteEnable != VK_FALSE;
      po->depth_compare = vk_to_wgpu_compare(ci.pDepthStencilState->depthCompareOp);
    }
    int32_t init_bias_c = 0;
    float init_bias_s = 0.0f;
    if (ci.pRasterizationState) {
      po->depth_clamp = ci.pRasterizationState->depthClampEnable != VK_FALSE;
      if (ci.pRasterizationState->cullMode == VK_CULL_MODE_BACK_BIT) po->cull_mode = WGPUCullMode_Back;
      else if (ci.pRasterizationState->cullMode == VK_CULL_MODE_FRONT_BIT) po->cull_mode = WGPUCullMode_Front;
      else po->cull_mode = WGPUCullMode_None;
      po->front_face = (ci.pRasterizationState->frontFace == VK_FRONT_FACE_CLOCKWISE) ? WGPUFrontFace_CW
                                                                                      : WGPUFrontFace_CCW;
      if (ci.pRasterizationState->depthBiasEnable) {
        init_bias_c = int32_t(std::lround(ci.pRasterizationState->depthBiasConstantFactor));
        init_bias_s = ci.pRasterizationState->depthBiasSlopeFactor;
        po->dynamic_depth_bias = true;
      }
    }
    if (ci.pDynamicState && ci.pDynamicState->pDynamicStates) {
      for (uint32_t ds = 0; ds < ci.pDynamicState->dynamicStateCount; ++ds) {
        if (ci.pDynamicState->pDynamicStates[ds] == VK_DYNAMIC_STATE_DEPTH_BIAS) po->dynamic_depth_bias = true;
      }
    }
    if (ci.pMultisampleState) {
      po->sample_count = clamp_wgpu_sample_count(ci.pMultisampleState->rasterizationSamples);
      po->alpha_to_coverage = ci.pMultisampleState->alphaToCoverageEnable != VK_FALSE;
    }

    if (po->vs_mod) {
      po->pipeline = build_wgpu_render_pipeline(po, init_bias_c, init_bias_s);
      if (po->dynamic_depth_bias) {
        po->bias_variants.push_back({init_bias_c, init_bias_s, po->pipeline});
      }
    }
    pPipelines[i] = reinterpret_cast<VkPipeline>(po);
  }
  return VK_SUCCESS;
}

VKAPI_ATTR void VKAPI_CALL vkDestroyPipeline(VkDevice, VkPipeline pipeline, const VkAllocationCallbacks*) {
  auto* po = reinterpret_cast<WgpuPipelineObj*>(pipeline);
  if (!po) return;
  for (auto& v : po->bias_variants) {
    if (v.pipeline && v.pipeline != po->pipeline) wgpuRenderPipelineRelease(v.pipeline);
  }
  if (po->pipeline) wgpuRenderPipelineRelease(po->pipeline);
  if (po->wgpu_layout) wgpuPipelineLayoutRelease(po->wgpu_layout);
  if (po->vs_mod) wgpuShaderModuleRelease(po->vs_mod);
  if (po->fs_mod) wgpuShaderModuleRelease(po->fs_mod);
  delete po;
}

// ---------------------------------------------------------------------------
// Command Recording & Submission
// ---------------------------------------------------------------------------

VKAPI_ATTR VkResult VKAPI_CALL vkCreateCommandPool(VkDevice, const VkCommandPoolCreateInfo*,
                                                   const VkAllocationCallbacks*, VkCommandPool* pPool) {
  *pPool = static_cast<VkCommandPool>(1);
  return VK_SUCCESS;
}

VKAPI_ATTR void VKAPI_CALL vkDestroyCommandPool(VkDevice, VkCommandPool, const VkAllocationCallbacks*) {}

VKAPI_ATTR VkResult VKAPI_CALL vkAllocateCommandBuffers(VkDevice device, const VkCommandBufferAllocateInfo* pInfo,
                                                        VkCommandBuffer* pCmds) {
  auto* d = reinterpret_cast<WgpuDeviceObj*>(device);
  for (uint32_t i = 0; i < pInfo->commandBufferCount; ++i) {
    auto* cb = new WgpuCommandBufferObj();
    cb->dev = d;
    pCmds[i] = reinterpret_cast<VkCommandBuffer>(cb);
  }
  return VK_SUCCESS;
}

VKAPI_ATTR void VKAPI_CALL vkFreeCommandBuffers(VkDevice, VkCommandPool, uint32_t count, const VkCommandBuffer* pCmds) {
  for (uint32_t i = 0; i < count; ++i) {
    auto* cb = reinterpret_cast<WgpuCommandBufferObj*>(pCmds[i]);
    if (!cb) continue;
    if (cb->pass) {
      wgpuRenderPassEncoderEnd(cb->pass);
      wgpuRenderPassEncoderRelease(cb->pass);
      cb->pass = nullptr;
    }
    for (auto* b : cb->temp_staging_buffers) wgpuBufferRelease(b);
    for (auto* c : cb->finished_cmds) wgpuCommandBufferRelease(c);
    if (cb->encoder) wgpuCommandEncoderRelease(cb->encoder);
    delete cb;
  }
}

VKAPI_ATTR VkResult VKAPI_CALL vkResetCommandBuffer(VkCommandBuffer cmd, VkCommandBufferResetFlags) {
  auto* cb = reinterpret_cast<WgpuCommandBufferObj*>(cmd);
  if (!cb) return VK_SUCCESS;
  if (cb->pass) {
    wgpuRenderPassEncoderEnd(cb->pass);
    wgpuRenderPassEncoderRelease(cb->pass);
    cb->pass = nullptr;
  }
  for (auto* b : cb->temp_staging_buffers) wgpuBufferRelease(b);
  cb->temp_staging_buffers.clear();
  for (auto* c : cb->finished_cmds) wgpuCommandBufferRelease(c);
  cb->finished_cmds.clear();
  if (cb->encoder) {
    wgpuCommandEncoderRelease(cb->encoder);
    cb->encoder = nullptr;
  }
  cb->in_pass = false;
  cb->has_rendered_yet = false;
  cb->has_gpu_copies = false;
  cb->bound_pipe = nullptr;
  cb->active_wgpu_pipe = nullptr;
  cb->bound_sets = {nullptr, nullptr, nullptr, nullptr};
  cb->bound_dyn_count = {};
  cb->sets_dirty_mask = 0x3;
  cb->active_bg = {nullptr, nullptr};
  cb->active_dyn_count = {0, 0};
  cb->push_dirty = false;
  cb->push_bound = false;
  cb->push_size = 0;
  cb->depth_bias_const = 0.0f;
  cb->depth_bias_slope = 0.0f;
  cb->depth_bias_dirty = false;
  cb->active_vb = {nullptr, nullptr, nullptr, nullptr};
  cb->active_ib = nullptr;
  cb->vp_valid = false;
  cb->sc_valid = false;
  cb->pending_depth_resolve_src = nullptr;
  cb->pending_depth_resolve_dst = nullptr;
  return VK_SUCCESS;
}

VKAPI_ATTR VkResult VKAPI_CALL vkBeginCommandBuffer(VkCommandBuffer cmd, const VkCommandBufferBeginInfo*) {
  vkResetCommandBuffer(cmd, 0);
  auto* cb = reinterpret_cast<WgpuCommandBufferObj*>(cmd);
  WGPUCommandEncoderDescriptor ed = WGPU_COMMAND_ENCODER_DESCRIPTOR_INIT;
  cb->encoder = wgpuDeviceCreateCommandEncoder(cb->dev->device, &ed);
  return VK_SUCCESS;
}

VKAPI_ATTR VkResult VKAPI_CALL vkEndCommandBuffer(VkCommandBuffer cmd) {
  auto* cb = reinterpret_cast<WgpuCommandBufferObj*>(cmd);
  if (cb->pass) {
    wgpuRenderPassEncoderEnd(cb->pass);
    wgpuRenderPassEncoderRelease(cb->pass);
    cb->pass = nullptr;
    cb->in_pass = false;
  }
  if (cb->encoder) {
    WGPUCommandBufferDescriptor cbd = WGPU_COMMAND_BUFFER_DESCRIPTOR_INIT;
    cb->finished_cmds.push_back(wgpuCommandEncoderFinish(cb->encoder, &cbd));
    wgpuCommandEncoderRelease(cb->encoder);
    cb->encoder = nullptr;
  }
  return VK_SUCCESS;
}

VKAPI_ATTR VkResult VKAPI_CALL vkQueueSubmit(VkQueue queue, uint32_t submitCount, const VkSubmitInfo* pSubmits,
                                             VkFence) {
  auto* d = reinterpret_cast<WgpuDeviceObj*>(queue);
  if (!d) return VK_SUCCESS;
  flush_host_buffers(d);
  std::vector<WGPUCommandBuffer> batch;
  for (uint32_t i = 0; i < submitCount; ++i) {
    for (uint32_t j = 0; j < pSubmits[i].commandBufferCount; ++j) {
      auto* cb = reinterpret_cast<WgpuCommandBufferObj*>(pSubmits[i].pCommandBuffers[j]);
      if (!cb) continue;
      for (WGPUCommandBuffer wcb : cb->finished_cmds) batch.push_back(wcb);
    }
  }
  if (!batch.empty()) {
    wgpuQueueSubmit(d->queue, batch.size(), batch.data());
  }
  for (uint32_t i = 0; i < submitCount; ++i) {
    for (uint32_t j = 0; j < pSubmits[i].commandBufferCount; ++j) {
      auto* cb = reinterpret_cast<WgpuCommandBufferObj*>(pSubmits[i].pCommandBuffers[j]);
      if (!cb) continue;
      for (WGPUCommandBuffer wcb : cb->finished_cmds) wgpuCommandBufferRelease(wcb);
      cb->finished_cmds.clear();
      for (auto* b : cb->temp_staging_buffers) wgpuBufferRelease(b);
      cb->temp_staging_buffers.clear();
    }
  }
  return VK_SUCCESS;
}

VKAPI_ATTR void VKAPI_CALL vkCmdBeginRendering(VkCommandBuffer cmd, const VkRenderingInfo* pInfo) {
  auto* cb = reinterpret_cast<WgpuCommandBufferObj*>(cmd);
  if (!cb || !cb->encoder) return;

  std::vector<WGPURenderPassColorAttachment> colors;
  cb->pass_color_formats.clear();
  // Track full attachment mip dimensions so offset renderAreas (e.g. shadow atlas cascades)
  // never clip valid viewports or scissors against renderArea.extent.
  uint32_t att_w = 0, att_h = 0;
  for (uint32_t i = 0; i < pInfo->colorAttachmentCount; ++i) {
    const auto& ca = pInfo->pColorAttachments[i];
    auto* iv = reinterpret_cast<WgpuImageViewObj*>(ca.imageView);
    if (!iv) continue;
    if (att_w == 0 && iv->image) {
      att_w = std::max(1u, iv->image->width >> iv->base_mip);
      att_h = std::max(1u, iv->image->height >> iv->base_mip);
    }
    WGPUTextureView view = iv->image->is_swapchain ? iv->image->default_view : iv->view;
    WGPURenderPassColorAttachment wca = WGPU_RENDER_PASS_COLOR_ATTACHMENT_INIT;
    wca.view = view;
    if (ca.resolveImageView) {
      auto* riv = reinterpret_cast<WgpuImageViewObj*>(ca.resolveImageView);
      wca.resolveTarget = riv->image->is_swapchain ? riv->image->default_view : riv->view;
    }
    wca.loadOp = (ca.loadOp == VK_ATTACHMENT_LOAD_OP_CLEAR) ? WGPULoadOp_Clear : WGPULoadOp_Load;
    wca.storeOp = (ca.storeOp == VK_ATTACHMENT_STORE_OP_DONT_CARE) ? WGPUStoreOp_Discard : WGPUStoreOp_Store;
    wca.clearValue = {ca.clearValue.color.float32[0], ca.clearValue.color.float32[1],
                      ca.clearValue.color.float32[2], ca.clearValue.color.float32[3]};
    colors.push_back(wca);
    cb->pass_color_formats.push_back(iv->image->wgpu_format);
  }

  WGPURenderPassDepthStencilAttachment depth = WGPU_RENDER_PASS_DEPTH_STENCIL_ATTACHMENT_INIT;
  bool has_depth = false;
  cb->pass_depth_format = WGPUTextureFormat_Undefined;
  cb->pending_depth_resolve_src = nullptr;
  cb->pending_depth_resolve_dst = nullptr;
  if (pInfo->pDepthAttachment && pInfo->pDepthAttachment->imageView) {
    const auto& da = *pInfo->pDepthAttachment;
    auto* div = reinterpret_cast<WgpuImageViewObj*>(da.imageView);
    depth.view = div->view;
    const bool depth_ro = (da.imageLayout == VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL ||
                           da.imageLayout == VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_OPTIMAL ||
                           da.imageLayout == VK_IMAGE_LAYOUT_READ_ONLY_OPTIMAL);
    const bool want_depth_resolve =
        !depth_ro && (da.resolveMode == VK_RESOLVE_MODE_SAMPLE_ZERO_BIT) && da.resolveImageView != VK_NULL_HANDLE &&
        div->image && div->image->samples > 1u;
    if (depth_ro) {
      depth.depthReadOnly = WGPU_TRUE;
      depth.depthLoadOp = WGPULoadOp_Undefined;
      depth.depthStoreOp = WGPUStoreOp_Undefined;
      depth.depthClearValue = 0.0f;
    } else {
      depth.depthReadOnly = WGPU_FALSE;
      depth.depthLoadOp = (da.loadOp == VK_ATTACHMENT_LOAD_OP_CLEAR) ? WGPULoadOp_Clear : WGPULoadOp_Load;
      // Preserve MSAA depth samples when emulating VK_RESOLVE_MODE_SAMPLE_ZERO_BIT in vkCmdEndRendering.
      depth.depthStoreOp =
          (!want_depth_resolve && da.storeOp == VK_ATTACHMENT_STORE_OP_DONT_CARE) ? WGPUStoreOp_Discard : WGPUStoreOp_Store;
      depth.depthClearValue =
          std::isfinite(da.clearValue.depthStencil.depth) ? da.clearValue.depthStencil.depth : 0.0f;
    }
    if (want_depth_resolve) {
      cb->pending_depth_resolve_src = div;
      cb->pending_depth_resolve_dst = reinterpret_cast<WgpuImageViewObj*>(da.resolveImageView);
    }
    has_depth = true;
    cb->pass_depth_format = div->image->wgpu_format;
    if (att_w == 0 && div->image) {
      att_w = std::max(1u, div->image->width >> div->base_mip);
      att_h = std::max(1u, div->image->height >> div->base_mip);
    }
  }

  WGPURenderPassDescriptor rpd = WGPU_RENDER_PASS_DESCRIPTOR_INIT;
  rpd.colorAttachmentCount = colors.size();
  rpd.colorAttachments = colors.empty() ? nullptr : colors.data();
  rpd.depthStencilAttachment = has_depth ? &depth : nullptr;

  cb->pass = wgpuCommandEncoderBeginRenderPass(cb->encoder, &rpd);
  cb->in_pass = true;
  cb->has_rendered_yet = true;
  cb->bound_pipe = nullptr;
  cb->active_wgpu_pipe = nullptr;
  cb->sets_dirty_mask = 0x3;
  cb->active_bg = {nullptr, nullptr};
  cb->active_dyn_count = {0, 0};
  cb->push_bound = false;
  cb->depth_bias_dirty = false;
  cb->active_vb = {nullptr, nullptr, nullptr, nullptr};
  cb->active_ib = nullptr;
  cb->vp_valid = false;
  cb->sc_valid = false;
  cb->pass_w = att_w > 0 ? att_w : std::max(1u, pInfo->renderArea.extent.width);
  cb->pass_h = att_h > 0 ? att_h : std::max(1u, pInfo->renderArea.extent.height);
}

VKAPI_ATTR void VKAPI_CALL vkCmdEndRendering(VkCommandBuffer cmd) {
  auto* cb = reinterpret_cast<WgpuCommandBufferObj*>(cmd);
  if (cb && cb->pass) {
    wgpuRenderPassEncoderEnd(cb->pass);
    wgpuRenderPassEncoderRelease(cb->pass);
    cb->pass = nullptr;
    cb->in_pass = false;
  }
  if (cb && cb->pending_depth_resolve_src && cb->pending_depth_resolve_dst && cb->encoder && cb->dev &&
      cb->dev->depth_resolve_bgl && cb->dev->depth_resolve_shader) {
    auto* src = cb->pending_depth_resolve_src;
    auto* dst = cb->pending_depth_resolve_dst;
    cb->pending_depth_resolve_src = nullptr;
    cb->pending_depth_resolve_dst = nullptr;
    if (src->view && dst->view && dst->image) {
      WGPURenderPipeline pipe = get_depth_resolve_pipeline(cb->dev, dst->image->wgpu_format);
      if (pipe) {
        WGPUBindGroupEntry bge = WGPU_BIND_GROUP_ENTRY_INIT;
        bge.binding = 0;
        bge.textureView = src->view;
        WGPUBindGroupDescriptor bgd = WGPU_BIND_GROUP_DESCRIPTOR_INIT;
        bgd.layout = cb->dev->depth_resolve_bgl;
        bgd.entryCount = 1;
        bgd.entries = &bge;
        WGPUBindGroup bg = wgpuDeviceCreateBindGroup(cb->dev->device, &bgd);

        WGPURenderPassDepthStencilAttachment dsa = WGPU_RENDER_PASS_DEPTH_STENCIL_ATTACHMENT_INIT;
        dsa.view = dst->view;
        dsa.depthReadOnly = WGPU_FALSE;
        dsa.depthLoadOp = WGPULoadOp_Clear;
        dsa.depthStoreOp = WGPUStoreOp_Store;
        dsa.depthClearValue = 0.0f;

        WGPURenderPassDescriptor rpd = WGPU_RENDER_PASS_DESCRIPTOR_INIT;
        rpd.colorAttachmentCount = 0;
        rpd.colorAttachments = nullptr;
        rpd.depthStencilAttachment = &dsa;

        WGPURenderPassEncoder rpe = wgpuCommandEncoderBeginRenderPass(cb->encoder, &rpd);
        wgpuRenderPassEncoderSetPipeline(rpe, pipe);
        wgpuRenderPassEncoderSetBindGroup(rpe, 0, bg, 0, nullptr);
        wgpuRenderPassEncoderDraw(rpe, 3, 1, 0, 0);
        wgpuRenderPassEncoderEnd(rpe);
        wgpuRenderPassEncoderRelease(rpe);
        wgpuBindGroupRelease(bg);
      }
    }
  } else if (cb) {
    cb->pending_depth_resolve_src = nullptr;
    cb->pending_depth_resolve_dst = nullptr;
  }
}

VKAPI_ATTR void VKAPI_CALL vkCmdBindPipeline(VkCommandBuffer cmd, VkPipelineBindPoint, VkPipeline pipeline) {
  auto* cb = reinterpret_cast<WgpuCommandBufferObj*>(cmd);
  auto* po = reinterpret_cast<WgpuPipelineObj*>(pipeline);
  if (!cb || !cb->pass || !po) return;
  auto* prev = cb->bound_pipe;
  if (prev == po) return;
  cb->bound_pipe = po;
  if (po->pipeline && po->pipeline != cb->active_wgpu_pipe) {
    wgpuRenderPassEncoderSetPipeline(cb->pass, po->pipeline);
    cb->active_wgpu_pipe = po->pipeline;
  }
  if (!prev || prev->group_bgls[0] != po->group_bgls[0]) {
    cb->sets_dirty_mask |= 0x3;
    cb->active_bg = {nullptr, nullptr};
    cb->push_bound = false;
  } else if (prev->group_bgls[1] != po->group_bgls[1]) {
    cb->sets_dirty_mask |= 0x2;
    cb->active_bg[1] = nullptr;
    cb->push_bound = false;
  } else if (!prev->uses_push_constants && po->uses_push_constants) {
    cb->push_bound = false;
  }
  if (po->dynamic_depth_bias) cb->depth_bias_dirty = true;
}

VKAPI_ATTR void VKAPI_CALL vkCmdBindDescriptorSets(VkCommandBuffer cmd, VkPipelineBindPoint, VkPipelineLayout,
                                                   uint32_t firstSet, uint32_t descriptorSetCount,
                                                   const VkDescriptorSet* pDescriptorSets, uint32_t dynamicOffsetCount,
                                                   const uint32_t* pDynamicOffsets) {
  auto* cb = reinterpret_cast<WgpuCommandBufferObj*>(cmd);
  if (!cb) return;
  uint32_t dyn_idx = 0;
  for (uint32_t i = 0; i < descriptorSetCount; ++i) {
    const uint32_t s = firstSet + i;
    if (s >= 4) continue;
    auto* ds = reinterpret_cast<WgpuDescriptorSetObj*>(pDescriptorSets[i]);
    uint8_t new_cnt = 0;
    uint32_t new_dyn[8];
    if (ds && ds->layout) {
      for (const auto& b : ds->layout->bindings) {
        if ((b.type == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC ||
             b.type == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC) &&
            dyn_idx < dynamicOffsetCount) {
          if (new_cnt < 8) new_dyn[new_cnt++] = pDynamicOffsets[dyn_idx];
          ++dyn_idx;
        }
      }
    }
    bool changed = (cb->bound_sets[s] != ds || cb->bound_dyn_count[s] != new_cnt);
    if (!changed && new_cnt > 0) {
      for (uint8_t k = 0; k < new_cnt; ++k) {
        if (cb->bound_dyn_offsets[s][k] != new_dyn[k]) {
          changed = true;
          break;
        }
      }
    }
    if (changed) {
      cb->bound_sets[s] = ds;
      cb->bound_dyn_count[s] = new_cnt;
      for (uint8_t k = 0; k < new_cnt; ++k) cb->bound_dyn_offsets[s][k] = new_dyn[k];
      if (s < 2) cb->sets_dirty_mask |= uint8_t(1u << s);
    }
  }
}

VKAPI_ATTR void VKAPI_CALL vkCmdPushConstants(VkCommandBuffer cmd, VkPipelineLayout, VkShaderStageFlags,
                                              uint32_t offset, uint32_t size, const void* pValues) {
  auto* cb = reinterpret_cast<WgpuCommandBufferObj*>(cmd);
  if (!cb || !pValues || offset + size > sizeof(cb->push_staging)) return;
  if (cb->push_bound && offset + size <= cb->push_size &&
      std::memcmp(cb->push_staging + offset, pValues, size) == 0) {
    return;
  }
  std::memcpy(cb->push_staging + offset, pValues, size);
  cb->push_size = std::max(cb->push_size, offset + size);
  cb->push_dirty = true;
}

VKAPI_ATTR void VKAPI_CALL vkCmdBindVertexBuffers(VkCommandBuffer cmd, uint32_t firstBinding, uint32_t bindingCount,
                                                  const VkBuffer* pBuffers, const VkDeviceSize* pOffsets) {
  auto* cb = reinterpret_cast<WgpuCommandBufferObj*>(cmd);
  if (!cb || !cb->pass) return;
  for (uint32_t i = 0; i < bindingCount; ++i) {
    auto* b = reinterpret_cast<WgpuBufferObj*>(pBuffers[i]);
    if (!b || !b->buffer) continue;
    const uint32_t slot = firstBinding + i;
    const uint64_t off = pOffsets ? pOffsets[i] : 0;
    if (slot < 4 && cb->active_vb[slot] == b->buffer && cb->active_vb_off[slot] == off) continue;
    wgpuRenderPassEncoderSetVertexBuffer(cb->pass, slot, b->buffer, off, WGPU_WHOLE_SIZE);
    if (slot < 4) {
      cb->active_vb[slot] = b->buffer;
      cb->active_vb_off[slot] = off;
    }
  }
}

VKAPI_ATTR void VKAPI_CALL vkCmdBindIndexBuffer(VkCommandBuffer cmd, VkBuffer buffer, VkDeviceSize offset,
                                                VkIndexType indexType) {
  auto* cb = reinterpret_cast<WgpuCommandBufferObj*>(cmd);
  auto* b = reinterpret_cast<WgpuBufferObj*>(buffer);
  if (!cb || !cb->pass || !b || !b->buffer) return;
  const WGPUIndexFormat fmt = (indexType == VK_INDEX_TYPE_UINT16) ? WGPUIndexFormat_Uint16 : WGPUIndexFormat_Uint32;
  if (cb->active_ib == b->buffer && cb->active_ib_fmt == fmt && cb->active_ib_off == offset) return;
  wgpuRenderPassEncoderSetIndexBuffer(cb->pass, b->buffer, fmt, offset, WGPU_WHOLE_SIZE);
  cb->active_ib = b->buffer;
  cb->active_ib_fmt = fmt;
  cb->active_ib_off = offset;
}

VKAPI_ATTR void VKAPI_CALL vkCmdSetViewport(VkCommandBuffer cmd, uint32_t, uint32_t count,
                                            const VkViewport* pViewports) {
  auto* cb = reinterpret_cast<WgpuCommandBufferObj*>(cmd);
  if (!cb || !cb->pass || count == 0) return;
  const auto& vp = pViewports[0];
  const float max_w = float(cb->pass_w);
  const float max_h = float(cb->pass_h);
  const float x = std::clamp(vp.x, 0.0f, std::max(0.0f, max_w - 1.0f));
  const float y = std::clamp(vp.y, 0.0f, std::max(0.0f, max_h - 1.0f));
  const float w = std::clamp(std::fabs(vp.width), 1.0f, std::max(1.0f, max_w - x));
  const float h = std::clamp(std::fabs(vp.height), 1.0f, std::max(1.0f, max_h - y));
  const float md = std::clamp(vp.minDepth, 0.0f, 1.0f);
  const float xd = std::clamp(vp.maxDepth, 0.0f, 1.0f);
  if (cb->vp_valid && cb->vp_x == x && cb->vp_y == y && cb->vp_w == w && cb->vp_h == h && cb->vp_min_d == md &&
      cb->vp_max_d == xd) {
    return;
  }
  wgpuRenderPassEncoderSetViewport(cb->pass, x, y, w, h, md, xd);
  cb->vp_valid = true;
  cb->vp_x = x;
  cb->vp_y = y;
  cb->vp_w = w;
  cb->vp_h = h;
  cb->vp_min_d = md;
  cb->vp_max_d = xd;
}

VKAPI_ATTR void VKAPI_CALL vkCmdSetScissor(VkCommandBuffer cmd, uint32_t, uint32_t count, const VkRect2D* pScissors) {
  auto* cb = reinterpret_cast<WgpuCommandBufferObj*>(cmd);
  if (!cb || !cb->pass || count == 0) return;
  const auto& sc = pScissors[0];
  const uint32_t x = sc.offset.x > 0 ? uint32_t(sc.offset.x) : 0u;
  const uint32_t y = sc.offset.y > 0 ? uint32_t(sc.offset.y) : 0u;
  const uint32_t w = std::min(sc.extent.width, cb->pass_w > x ? (cb->pass_w - x) : 0u);
  const uint32_t h = std::min(sc.extent.height, cb->pass_h > y ? (cb->pass_h - y) : 0u);
  if (cb->sc_valid && cb->sc_x == x && cb->sc_y == y && cb->sc_w == w && cb->sc_h == h) return;
  wgpuRenderPassEncoderSetScissorRect(cb->pass, x, y, w, h);
  cb->sc_valid = true;
  cb->sc_x = x;
  cb->sc_y = y;
  cb->sc_w = w;
  cb->sc_h = h;
}

VKAPI_ATTR void VKAPI_CALL vkCmdSetDepthBias(VkCommandBuffer cmd, float depthBiasConstantFactor, float,
                                             float depthBiasSlopeFactor) {
  auto* cb = reinterpret_cast<WgpuCommandBufferObj*>(cmd);
  if (!cb) return;
  if (cb->depth_bias_const != depthBiasConstantFactor || cb->depth_bias_slope != depthBiasSlopeFactor) {
    cb->depth_bias_const = depthBiasConstantFactor;
    cb->depth_bias_slope = depthBiasSlopeFactor;
    cb->depth_bias_dirty = true;
  }
}

VKAPI_ATTR void VKAPI_CALL vkCmdSetBlendConstants(VkCommandBuffer cmd, const float blendConstants[4]) {
  auto* cb = reinterpret_cast<WgpuCommandBufferObj*>(cmd);
  if (!cb || !cb->pass || !blendConstants) return;
  WGPUColor c{blendConstants[0], blendConstants[1], blendConstants[2], blendConstants[3]};
  wgpuRenderPassEncoderSetBlendConstant(cb->pass, &c);
}

VKAPI_ATTR void VKAPI_CALL vkCmdDraw(VkCommandBuffer cmd, uint32_t vertexCount, uint32_t instanceCount,
                                     uint32_t firstVertex, uint32_t firstInstance) {
  auto* cb = reinterpret_cast<WgpuCommandBufferObj*>(cmd);
  if (!cb || !cb->pass) return;
  prepare_draw_state(cb);
  wgpuRenderPassEncoderDraw(cb->pass, vertexCount, instanceCount, firstVertex, firstInstance);
}

VKAPI_ATTR void VKAPI_CALL vkCmdDrawIndexed(VkCommandBuffer cmd, uint32_t indexCount, uint32_t instanceCount,
                                            uint32_t firstIndex, int32_t vertexOffset, uint32_t firstInstance) {
  auto* cb = reinterpret_cast<WgpuCommandBufferObj*>(cmd);
  if (!cb || !cb->pass) return;
  prepare_draw_state(cb);
  wgpuRenderPassEncoderDrawIndexed(cb->pass, indexCount, instanceCount, firstIndex, vertexOffset, firstInstance);
}

// ---------------------------------------------------------------------------
// Copies, Blits, and Clears
// ---------------------------------------------------------------------------

VKAPI_ATTR void VKAPI_CALL vkCmdCopyBuffer(VkCommandBuffer cmd, VkBuffer srcBuffer, VkBuffer dstBuffer,
                                           uint32_t regionCount, const VkBufferCopy* pRegions) {
  auto* cb = reinterpret_cast<WgpuCommandBufferObj*>(cmd);
  auto* src = reinterpret_cast<WgpuBufferObj*>(srcBuffer);
  auto* dst = reinterpret_cast<WgpuBufferObj*>(dstBuffer);
  if (!cb || !src || !dst) return;
  for (uint32_t i = 0; i < regionCount; ++i) {
    const auto& r = pRegions[i];
    if (r.size == 0) continue;
    if (!src->cpu_data.empty() && dst->buffer && r.srcOffset < src->cpu_data.size()) {
      const size_t aligned = (size_t(r.size) + 3u) & ~size_t(3u);
      const size_t safe_len = std::min(aligned, src->cpu_data.size() - size_t(r.srcOffset)) & ~size_t(3u);
      if (safe_len == 0) continue;
      if (!cb->has_rendered_yet && !cb->has_gpu_copies) {
        wgpuQueueWriteBuffer(cb->dev->queue, dst->buffer, r.dstOffset, src->cpu_data.data() + r.srcOffset, safe_len);
      } else if (cb->encoder) {
        WGPUBufferDescriptor bd = WGPU_BUFFER_DESCRIPTOR_INIT;
        bd.size = safe_len;
        bd.usage = WGPUBufferUsage_CopySrc | WGPUBufferUsage_CopyDst;
        WGPUBuffer stg = wgpuDeviceCreateBuffer(cb->dev->device, &bd);
        wgpuQueueWriteBuffer(cb->dev->queue, stg, 0, src->cpu_data.data() + r.srcOffset, safe_len);
        cb->temp_staging_buffers.push_back(stg);
        wgpuCommandEncoderCopyBufferToBuffer(cb->encoder, stg, 0, dst->buffer, r.dstOffset, safe_len);
        cb->has_gpu_copies = true;
      }
    } else if (src->buffer && dst->buffer && cb->encoder) {
      const uint64_t aligned = (r.size + 3u) & ~uint64_t(3u);
      wgpuCommandEncoderCopyBufferToBuffer(cb->encoder, src->buffer, r.srcOffset, dst->buffer, r.dstOffset, aligned);
      cb->has_gpu_copies = true;
    } else if (!src->cpu_data.empty() && !dst->cpu_data.empty() && r.srcOffset + r.size <= src->cpu_data.size() &&
               r.dstOffset + r.size <= dst->cpu_data.size()) {
      std::memcpy(dst->cpu_data.data() + r.dstOffset, src->cpu_data.data() + r.srcOffset, size_t(r.size));
    }
  }
}

VKAPI_ATTR void VKAPI_CALL vkCmdCopyBufferToImage(VkCommandBuffer cmd, VkBuffer srcBuffer, VkImage dstImage,
                                                  VkImageLayout, uint32_t regionCount,
                                                  const VkBufferImageCopy* pRegions) {
  auto* cb = reinterpret_cast<WgpuCommandBufferObj*>(cmd);
  auto* src = reinterpret_cast<WgpuBufferObj*>(srcBuffer);
  auto* dst = reinterpret_cast<WgpuImageObj*>(dstImage);
  if (!cb || !src || !dst || !dst->texture) return;
  dst->uploaded = true;

  uint32_t bw = 1, bh = 1, bpb = 4;
  format_block_metrics(dst->vk_format, bw, bh, bpb);

  for (uint32_t i = 0; i < regionCount; ++i) {
    const auto& r = pRegions[i];
    const uint32_t w = std::max(1u, r.imageExtent.width);
    const uint32_t h = std::max(1u, r.imageExtent.height);
    const uint32_t d = std::max(1u, r.imageExtent.depth);
    const uint32_t layers = std::max(1u, r.imageSubresource.layerCount);
    const uint32_t row_texels = r.bufferRowLength ? r.bufferRowLength : w;
    const uint32_t img_rows = r.bufferImageHeight ? r.bufferImageHeight : h;
    const uint32_t blocks_x = (row_texels + bw - 1u) / bw;
    const uint32_t blocks_y = (img_rows + bh - 1u) / bh;
    const uint32_t bytes_per_row = blocks_x * bpb;
    const uint32_t copy_w = ((w + bw - 1u) / bw) * bw;
    const uint32_t copy_h = ((h + bh - 1u) / bh) * bh;
    const uint32_t z_slices = (dst->image_type == VK_IMAGE_TYPE_3D) ? d : layers;

    WGPUTexelCopyTextureInfo tex_dst = WGPU_TEXEL_COPY_TEXTURE_INFO_INIT;
    tex_dst.texture = dst->texture;
    tex_dst.mipLevel = r.imageSubresource.mipLevel;
    tex_dst.origin = {uint32_t(std::max(0, r.imageOffset.x)), uint32_t(std::max(0, r.imageOffset.y)),
                      (dst->image_type == VK_IMAGE_TYPE_3D) ? uint32_t(std::max(0, r.imageOffset.z))
                                                            : r.imageSubresource.baseArrayLayer};
    tex_dst.aspect = is_depth_vk_format(dst->vk_format) ? WGPUTextureAspect_DepthOnly : WGPUTextureAspect_All;

    WGPUExtent3D ext = {copy_w, copy_h, z_slices};

    if (dst->sw_bc_fallback && !src->cpu_data.empty()) {
      if (r.bufferOffset >= src->cpu_data.size()) continue;
      // Software-decode BC1/BC2/BC3/BC4/BC5 into RGBA8 for non-BC WebGPU adapters.
      const size_t slice_src_bytes = size_t(bytes_per_row) * size_t(blocks_y);
      std::vector<uint8_t> rgba_slice;
      for (uint32_t z = 0; z < z_slices; ++z) {
        const size_t soff = size_t(r.bufferOffset) + size_t(z) * slice_src_bytes;
        if (soff >= src->cpu_data.size()) break;
        const size_t avail = src->cpu_data.size() - soff;
        decode_bc_slice_to_rgba8(dst->vk_format, src->cpu_data.data() + soff, avail, w, h, blocks_x, blocks_y, bpb,
                                 rgba_slice);
        if (dst->has_custom_swizzle) apply_swizzle_rgba8(rgba_slice, dst->swizzle);
        WGPUTexelCopyTextureInfo z_dst = tex_dst;
        z_dst.origin.z = tex_dst.origin.z + z;
        WGPUTexelCopyBufferLayout z_layout = WGPU_TEXEL_COPY_BUFFER_LAYOUT_INIT;
        z_layout.offset = 0;
        z_layout.bytesPerRow = w * 4u;
        z_layout.rowsPerImage = h;
        WGPUExtent3D z_ext = {w, h, 1u};
        wgpuQueueWriteTexture(cb->dev->queue, &z_dst, rgba_slice.data(), rgba_slice.size(), &z_layout, &z_ext);
      }
      continue;
    }

    if (dst->has_custom_swizzle && !src->cpu_data.empty() &&
        (dst->vk_format == VK_FORMAT_R8_UNORM || dst->vk_format == VK_FORMAT_R8G8_UNORM ||
         dst->vk_format == VK_FORMAT_R8G8B8A8_UNORM || dst->vk_format == VK_FORMAT_R8G8B8A8_SRGB)) {
      if (r.bufferOffset >= src->cpu_data.size()) continue;
      const uint32_t src_ch = (dst->vk_format == VK_FORMAT_R8_UNORM) ? 1u
                              : (dst->vk_format == VK_FORMAT_R8G8_UNORM) ? 2u
                                                                         : 4u;
      const size_t slice_src_bytes = size_t(bytes_per_row) * size_t(blocks_y);
      std::vector<uint8_t> rgba_slice(size_t(w) * size_t(h) * 4u, 0);
      for (uint32_t z = 0; z < z_slices; ++z) {
        const size_t soff = size_t(r.bufferOffset) + size_t(z) * slice_src_bytes;
        if (soff >= src->cpu_data.size()) break;
        for (uint32_t y = 0; y < h; ++y) {
          const size_t row_off = soff + size_t(y) * size_t(bytes_per_row);
          for (uint32_t x = 0; x < w; ++x) {
            const size_t pix_off = row_off + size_t(x) * src_ch;
            uint8_t* dp = rgba_slice.data() + (size_t(y) * w + x) * 4u;
            if (pix_off + src_ch <= src->cpu_data.size()) {
              dp[0] = src->cpu_data[pix_off + 0];
              dp[1] = src_ch >= 2u ? src->cpu_data[pix_off + 1] : 0;
              dp[2] = src_ch >= 4u ? src->cpu_data[pix_off + 2] : 0;
              dp[3] = src_ch >= 4u ? src->cpu_data[pix_off + 3] : 255;
            }
          }
        }
        apply_swizzle_rgba8(rgba_slice, dst->swizzle);
        WGPUTexelCopyTextureInfo z_dst = tex_dst;
        z_dst.origin.z = tex_dst.origin.z + z;
        WGPUTexelCopyBufferLayout z_layout = WGPU_TEXEL_COPY_BUFFER_LAYOUT_INIT;
        z_layout.offset = 0;
        z_layout.bytesPerRow = w * 4u;
        z_layout.rowsPerImage = h;
        WGPUExtent3D z_ext = {w, h, 1u};
        wgpuQueueWriteTexture(cb->dev->queue, &z_dst, rgba_slice.data(), rgba_slice.size(), &z_layout, &z_ext);
      }
      continue;
    }

    if (!src->cpu_data.empty() && !cb->has_rendered_yet && !cb->has_gpu_copies) {
      if (r.bufferOffset >= src->cpu_data.size()) continue;
      // Queue.writeTexture has NO 256-byte bytesPerRow alignment restriction!
      WGPUTexelCopyBufferLayout layout = WGPU_TEXEL_COPY_BUFFER_LAYOUT_INIT;
      layout.offset = 0;
      layout.bytesPerRow = bytes_per_row;
      layout.rowsPerImage = blocks_y;
      const size_t slice_bytes = size_t(bytes_per_row) * size_t(blocks_y);
      const size_t total_bytes = std::min(slice_bytes * size_t(z_slices), src->cpu_data.size() - size_t(r.bufferOffset));
      wgpuQueueWriteTexture(cb->dev->queue, &tex_dst, src->cpu_data.data() + r.bufferOffset, total_bytes, &layout,
                            &ext);
    } else if (!src->cpu_data.empty() && cb->encoder) {
      if (r.bufferOffset >= src->cpu_data.size()) continue;
      // Mid-command-buffer copy: align bytesPerRow to 256 for copyBufferToTexture to preserve exact ordering.
      const uint32_t aligned_bpr = (bytes_per_row + 255u) & ~255u;
      const uint32_t copy_blocks_y = (copy_h + bh - 1u) / bh;
      const size_t padded_size = size_t(aligned_bpr) * size_t(copy_blocks_y) * size_t(z_slices);
      std::vector<uint8_t> padded(padded_size, 0);
      const uint8_t* sptr = src->cpu_data.data() + r.bufferOffset;
      const size_t src_row_copy = std::min<size_t>(bytes_per_row, size_t((copy_w / bw) * bpb));
      for (uint32_t z = 0; z < z_slices; ++z) {
        for (uint32_t y = 0; y < copy_blocks_y; ++y) {
          const size_t soff = (size_t(z) * blocks_y + y) * bytes_per_row;
          const size_t doff = (size_t(z) * copy_blocks_y + y) * aligned_bpr;
          if (r.bufferOffset + soff + src_row_copy <= src->cpu_data.size()) {
            std::memcpy(padded.data() + doff, sptr + soff, src_row_copy);
          }
        }
      }
      WGPUBufferDescriptor bd = WGPU_BUFFER_DESCRIPTOR_INIT;
      bd.size = (padded_size + 3u) & ~size_t(3u);
      bd.usage = WGPUBufferUsage_CopySrc | WGPUBufferUsage_CopyDst;
      WGPUBuffer stg = wgpuDeviceCreateBuffer(cb->dev->device, &bd);
      wgpuQueueWriteBuffer(cb->dev->queue, stg, 0, padded.data(), padded.size());
      cb->temp_staging_buffers.push_back(stg);

      WGPUTexelCopyBufferInfo buf_src = WGPU_TEXEL_COPY_BUFFER_INFO_INIT;
      buf_src.buffer = stg;
      buf_src.layout.offset = 0;
      buf_src.layout.bytesPerRow = aligned_bpr;
      buf_src.layout.rowsPerImage = copy_blocks_y;
      wgpuCommandEncoderCopyBufferToTexture(cb->encoder, &buf_src, &tex_dst, &ext);
      cb->has_gpu_copies = true;
    }
  }
}

VKAPI_ATTR void VKAPI_CALL vkCmdCopyImage(VkCommandBuffer cmd, VkImage srcImage, VkImageLayout, VkImage dstImage,
                                          VkImageLayout, uint32_t regionCount, const VkImageCopy* pRegions) {
  auto* cb = reinterpret_cast<WgpuCommandBufferObj*>(cmd);
  auto* src = reinterpret_cast<WgpuImageObj*>(srcImage);
  auto* dst = reinterpret_cast<WgpuImageObj*>(dstImage);
  if (!cb || !cb->encoder || !src || !dst || !src->texture || !dst->texture) return;
  for (uint32_t i = 0; i < regionCount; ++i) {
    const auto& r = pRegions[i];
    WGPUTexelCopyTextureInfo s = WGPU_TEXEL_COPY_TEXTURE_INFO_INIT;
    s.texture = src->texture;
    s.mipLevel = r.srcSubresource.mipLevel;
    s.origin = {uint32_t(std::max(0, r.srcOffset.x)), uint32_t(std::max(0, r.srcOffset.y)),
                r.srcSubresource.baseArrayLayer};
    WGPUTexelCopyTextureInfo d = WGPU_TEXEL_COPY_TEXTURE_INFO_INIT;
    d.texture = dst->texture;
    d.mipLevel = r.dstSubresource.mipLevel;
    d.origin = {uint32_t(std::max(0, r.dstOffset.x)), uint32_t(std::max(0, r.dstOffset.y)),
                r.dstSubresource.baseArrayLayer};
    WGPUExtent3D ext = {r.extent.width, r.extent.height, std::max(1u, r.srcSubresource.layerCount)};
    wgpuCommandEncoderCopyTextureToTexture(cb->encoder, &s, &d, &ext);
    cb->has_gpu_copies = true;
  }
}

VKAPI_ATTR void VKAPI_CALL vkCmdCopyImageToBuffer(VkCommandBuffer, VkImage, VkImageLayout, VkBuffer, uint32_t,
                                                  const VkBufferImageCopy*) {
  // Optional readback (screenshots / headless dumps): no-op for live interactive web frames.
}

VKAPI_ATTR void VKAPI_CALL vkCmdBlitImage(VkCommandBuffer cmd, VkImage srcImage, VkImageLayout, VkImage dstImage,
                                          VkImageLayout, uint32_t regionCount, const VkImageBlit* pRegions,
                                          VkFilter filter) {
  auto* cb = reinterpret_cast<WgpuCommandBufferObj*>(cmd);
  auto* src = reinterpret_cast<WgpuImageObj*>(srcImage);
  auto* dst = reinterpret_cast<WgpuImageObj*>(dstImage);
  if (!cb || !cb->encoder || !src || !dst || !src->texture || !dst->texture) return;
  WgpuDeviceObj* d = cb->dev;

  for (uint32_t i = 0; i < regionCount; ++i) {
    const auto& r = pRegions[i];
    const uint32_t sw = std::max(1u, src->width >> r.srcSubresource.mipLevel);
    const uint32_t sh = std::max(1u, src->height >> r.srcSubresource.mipLevel);
    const uint32_t dw = std::max(1u, dst->width >> r.dstSubresource.mipLevel);
    const uint32_t dh = std::max(1u, dst->height >> r.dstSubresource.mipLevel);

    float u0 = float(r.srcOffsets[0].x) / float(sw);
    float v0 = float(r.srcOffsets[0].y) / float(sh);
    float u1 = float(r.srcOffsets[1].x) / float(sw);
    float v1 = float(r.srcOffsets[1].y) / float(sh);

    // Honor negative-extent destination flips (Vulkan vkCmdBlitImage spec).
    if (r.dstOffsets[0].x > r.dstOffsets[1].x) std::swap(u0, u1);
    if (r.dstOffsets[0].y > r.dstOffsets[1].y) std::swap(v0, v1);

    const int32_t dx0 = std::min(r.dstOffsets[0].x, r.dstOffsets[1].x);
    const int32_t dy0 = std::min(r.dstOffsets[0].y, r.dstOffsets[1].y);
    const int32_t dx1 = std::max(r.dstOffsets[0].x, r.dstOffsets[1].x);
    const int32_t dy1 = std::max(r.dstOffsets[0].y, r.dstOffsets[1].y);
    if (dx1 <= dx0 || dy1 <= dy0) continue;

    WGPUTextureViewDescriptor svd = WGPU_TEXTURE_VIEW_DESCRIPTOR_INIT;
    svd.format = src->wgpu_format;
    svd.dimension = WGPUTextureViewDimension_2D;
    svd.baseMipLevel = r.srcSubresource.mipLevel;
    svd.mipLevelCount = 1;
    svd.baseArrayLayer = r.srcSubresource.baseArrayLayer;
    svd.arrayLayerCount = 1;
    WGPUTextureView sview = wgpuTextureCreateView(src->texture, &svd);

    WGPUTextureView dview = dst->is_swapchain ? dst->default_view : nullptr;
    bool own_dview = false;
    if (!dview) {
      WGPUTextureViewDescriptor dvd = WGPU_TEXTURE_VIEW_DESCRIPTOR_INIT;
      dvd.format = dst->wgpu_format;
      dvd.dimension = WGPUTextureViewDimension_2D;
      dvd.baseMipLevel = r.dstSubresource.mipLevel;
      dvd.mipLevelCount = 1;
      dvd.baseArrayLayer = r.dstSubresource.baseArrayLayer;
      dvd.arrayLayerCount = 1;
      dview = wgpuTextureCreateView(dst->texture, &dvd);
      own_dview = true;
    }

    float uv_data[4] = {u0, v0, u1, v1};
    WGPUBufferDescriptor ubd = WGPU_BUFFER_DESCRIPTOR_INIT;
    ubd.size = 16;
    ubd.usage = WGPUBufferUsage_Uniform | WGPUBufferUsage_CopyDst;
    WGPUBuffer ubo = wgpuDeviceCreateBuffer(d->device, &ubd);
    wgpuQueueWriteBuffer(d->queue, ubo, 0, uv_data, sizeof(uv_data));
    cb->temp_staging_buffers.push_back(ubo);

    WGPUBindGroupEntry bge[3] = {WGPU_BIND_GROUP_ENTRY_INIT, WGPU_BIND_GROUP_ENTRY_INIT, WGPU_BIND_GROUP_ENTRY_INIT};
    bge[0].binding = 0;
    bge[0].textureView = sview;
    bge[1].binding = 1;
    bge[1].sampler = (filter == VK_FILTER_NEAREST) ? d->dummy_nearest_sampler : d->dummy_linear_sampler;
    bge[2].binding = 2;
    bge[2].buffer = ubo;
    bge[2].size = 16;
    WGPUBindGroupDescriptor bgd = WGPU_BIND_GROUP_DESCRIPTOR_INIT;
    bgd.layout = d->blit_bgl;
    bgd.entryCount = 3;
    bgd.entries = bge;
    WGPUBindGroup bg = wgpuDeviceCreateBindGroup(d->device, &bgd);

    WGPURenderPassColorAttachment ca = WGPU_RENDER_PASS_COLOR_ATTACHMENT_INIT;
    ca.view = dview;
    ca.loadOp = WGPULoadOp_Load;
    ca.storeOp = WGPUStoreOp_Store;
    WGPURenderPassDescriptor rpd = WGPU_RENDER_PASS_DESCRIPTOR_INIT;
    rpd.colorAttachmentCount = 1;
    rpd.colorAttachments = &ca;

    const uint32_t vx = uint32_t(std::clamp<int32_t>(dx0, 0, int32_t(dw > 0 ? dw - 1u : 0u)));
    const uint32_t vy = uint32_t(std::clamp<int32_t>(dy0, 0, int32_t(dh > 0 ? dh - 1u : 0u)));
    const uint32_t vw = std::min<uint32_t>(uint32_t(std::max<int32_t>(1, dx1 - int32_t(vx))), dw > vx ? (dw - vx) : 1u);
    const uint32_t vh = std::min<uint32_t>(uint32_t(std::max<int32_t>(1, dy1 - int32_t(vy))), dh > vy ? (dh - vy) : 1u);
    WGPURenderPassEncoder p = wgpuCommandEncoderBeginRenderPass(cb->encoder, &rpd);
    wgpuRenderPassEncoderSetPipeline(p, get_blit_pipeline(d, dst->wgpu_format));
    wgpuRenderPassEncoderSetBindGroup(p, 0, bg, 0, nullptr);
    wgpuRenderPassEncoderSetViewport(p, float(vx), float(vy), float(vw), float(vh), 0.0f, 1.0f);
    wgpuRenderPassEncoderSetScissorRect(p, vx, vy, vw, vh);
    wgpuRenderPassEncoderDraw(p, 3, 1, 0, 0);
    wgpuRenderPassEncoderEnd(p);
    wgpuRenderPassEncoderRelease(p);
    cb->has_rendered_yet = true;

    wgpuBindGroupRelease(bg);
    wgpuTextureViewRelease(sview);
    if (own_dview) wgpuTextureViewRelease(dview);
  }
}

VKAPI_ATTR void VKAPI_CALL vkCmdClearColorImage(VkCommandBuffer cmd, VkImage image, VkImageLayout,
                                                const VkClearColorValue* pColor, uint32_t rangeCount,
                                                const VkImageSubresourceRange* pRanges) {
  auto* cb = reinterpret_cast<WgpuCommandBufferObj*>(cmd);
  auto* img = reinterpret_cast<WgpuImageObj*>(image);
  if (!cb || !cb->encoder || !img || !img->texture || !pColor) return;
  for (uint32_t i = 0; i < rangeCount; ++i) {
    const auto& r = pRanges[i];
    const uint32_t mips =
        (r.levelCount == VK_REMAINING_MIP_LEVELS) ? (img->mip_levels - r.baseMipLevel) : r.levelCount;
    const uint32_t layers =
        (r.layerCount == VK_REMAINING_ARRAY_LAYERS) ? (img->array_layers - r.baseArrayLayer) : r.layerCount;
    for (uint32_t l = 0; l < layers; ++l) {
      for (uint32_t m = 0; m < mips; ++m) {
        WGPUTextureViewDescriptor vd = WGPU_TEXTURE_VIEW_DESCRIPTOR_INIT;
        vd.format = img->wgpu_format;
        vd.dimension = WGPUTextureViewDimension_2D;
        vd.baseMipLevel = r.baseMipLevel + m;
        vd.mipLevelCount = 1;
        vd.baseArrayLayer = r.baseArrayLayer + l;
        vd.arrayLayerCount = 1;
        WGPUTextureView tv = wgpuTextureCreateView(img->texture, &vd);
        WGPURenderPassColorAttachment ca = WGPU_RENDER_PASS_COLOR_ATTACHMENT_INIT;
        ca.view = tv;
        ca.loadOp = WGPULoadOp_Clear;
        ca.storeOp = WGPUStoreOp_Store;
        ca.clearValue = {pColor->float32[0], pColor->float32[1], pColor->float32[2], pColor->float32[3]};
        WGPURenderPassDescriptor rpd = WGPU_RENDER_PASS_DESCRIPTOR_INIT;
        rpd.colorAttachmentCount = 1;
        rpd.colorAttachments = &ca;
        WGPURenderPassEncoder p = wgpuCommandEncoderBeginRenderPass(cb->encoder, &rpd);
        wgpuRenderPassEncoderEnd(p);
        wgpuRenderPassEncoderRelease(p);
        wgpuTextureViewRelease(tv);
        cb->has_rendered_yet = true;
      }
    }
  }
}

VKAPI_ATTR void VKAPI_CALL vkCmdClearDepthStencilImage(VkCommandBuffer cmd, VkImage image, VkImageLayout,
                                                       const VkClearDepthStencilValue* pDepthStencil,
                                                       uint32_t rangeCount, const VkImageSubresourceRange* pRanges) {
  auto* cb = reinterpret_cast<WgpuCommandBufferObj*>(cmd);
  auto* img = reinterpret_cast<WgpuImageObj*>(image);
  if (!cb || !cb->encoder || !img || !img->texture || !pDepthStencil) return;
  for (uint32_t i = 0; i < rangeCount; ++i) {
    const auto& r = pRanges[i];
    WGPUTextureViewDescriptor vd = WGPU_TEXTURE_VIEW_DESCRIPTOR_INIT;
    vd.format = img->wgpu_format;
    vd.dimension = WGPUTextureViewDimension_2D;
    vd.baseMipLevel = r.baseMipLevel;
    vd.mipLevelCount = 1;
    vd.baseArrayLayer = r.baseArrayLayer;
    vd.arrayLayerCount = 1;
    vd.aspect = WGPUTextureAspect_DepthOnly;
    WGPUTextureView tv = wgpuTextureCreateView(img->texture, &vd);
    WGPURenderPassDepthStencilAttachment da = WGPU_RENDER_PASS_DEPTH_STENCIL_ATTACHMENT_INIT;
    da.view = tv;
    da.depthLoadOp = WGPULoadOp_Clear;
    da.depthStoreOp = WGPUStoreOp_Store;
    da.depthClearValue = pDepthStencil->depth;
    WGPURenderPassDescriptor rpd = WGPU_RENDER_PASS_DESCRIPTOR_INIT;
    rpd.depthStencilAttachment = &da;
    WGPURenderPassEncoder p = wgpuCommandEncoderBeginRenderPass(cb->encoder, &rpd);
    wgpuRenderPassEncoderEnd(p);
    wgpuRenderPassEncoderRelease(p);
    wgpuTextureViewRelease(tv);
    cb->has_rendered_yet = true;
  }
}

VKAPI_ATTR void VKAPI_CALL vkCmdClearAttachments(VkCommandBuffer, uint32_t, const VkClearAttachment*, uint32_t,
                                                 const VkClearRect*) {}

// ---------------------------------------------------------------------------
// Sync, Barriers, Pipeline Caches, Queries (Handled Natively by WebGPU)
// ---------------------------------------------------------------------------

VKAPI_ATTR void VKAPI_CALL vkCmdPipelineBarrier2(VkCommandBuffer, const VkDependencyInfo*) {}
VKAPI_ATTR VkResult VKAPI_CALL vkCreateSemaphore(VkDevice, const VkSemaphoreCreateInfo*, const VkAllocationCallbacks*,
                                                 VkSemaphore* pSem) {
  *pSem = static_cast<VkSemaphore>(1);
  return VK_SUCCESS;
}
VKAPI_ATTR void VKAPI_CALL vkDestroySemaphore(VkDevice, VkSemaphore, const VkAllocationCallbacks*) {}
VKAPI_ATTR VkResult VKAPI_CALL vkCreateFence(VkDevice, const VkFenceCreateInfo*, const VkAllocationCallbacks*,
                                             VkFence* pFence) {
  *pFence = static_cast<VkFence>(1);
  return VK_SUCCESS;
}
VKAPI_ATTR void VKAPI_CALL vkDestroyFence(VkDevice, VkFence, const VkAllocationCallbacks*) {}
VKAPI_ATTR VkResult VKAPI_CALL vkResetFences(VkDevice, uint32_t, const VkFence*) { return VK_SUCCESS; }
VKAPI_ATTR VkResult VKAPI_CALL vkWaitForFences(VkDevice, uint32_t, const VkFence*, VkBool32, uint64_t) {
  return VK_SUCCESS;
}
VKAPI_ATTR VkResult VKAPI_CALL vkGetFenceStatus(VkDevice, VkFence) { return VK_SUCCESS; }

VKAPI_ATTR VkResult VKAPI_CALL vkCreatePipelineCache(VkDevice, const VkPipelineCacheCreateInfo*,
                                                     const VkAllocationCallbacks*, VkPipelineCache* pCache) {
  *pCache = static_cast<VkPipelineCache>(1);
  return VK_SUCCESS;
}
VKAPI_ATTR void VKAPI_CALL vkDestroyPipelineCache(VkDevice, VkPipelineCache, const VkAllocationCallbacks*) {}
VKAPI_ATTR VkResult VKAPI_CALL vkGetPipelineCacheData(VkDevice, VkPipelineCache, size_t* pDataSize, void*) {
  if (pDataSize) *pDataSize = 0;
  return VK_SUCCESS;
}
VKAPI_ATTR VkResult VKAPI_CALL vkMergePipelineCaches(VkDevice, VkPipelineCache, uint32_t, const VkPipelineCache*) {
  return VK_SUCCESS;
}

VKAPI_ATTR VkResult VKAPI_CALL vkCreateQueryPool(VkDevice, const VkQueryPoolCreateInfo*, const VkAllocationCallbacks*,
                                                 VkQueryPool* pPool) {
  *pPool = static_cast<VkQueryPool>(1);
  return VK_SUCCESS;
}
VKAPI_ATTR void VKAPI_CALL vkDestroyQueryPool(VkDevice, VkQueryPool, const VkAllocationCallbacks*) {}
VKAPI_ATTR void VKAPI_CALL vkCmdResetQueryPool(VkCommandBuffer, VkQueryPool, uint32_t, uint32_t) {}
VKAPI_ATTR void VKAPI_CALL vkCmdWriteTimestamp2(VkCommandBuffer, VkPipelineStageFlags2, VkQueryPool, uint32_t) {}
VKAPI_ATTR VkResult VKAPI_CALL vkGetQueryPoolResults(VkDevice, VkQueryPool, uint32_t, uint32_t, size_t dataSize,
                                                     void* pData, VkDeviceSize, VkQueryResultFlags) {
  if (pData && dataSize > 0) std::memset(pData, 0, dataSize);
  return VK_SUCCESS;
}
VKAPI_ATTR VkDeviceAddress VKAPI_CALL vkGetBufferDeviceAddress(VkDevice, const VkBufferDeviceAddressInfo*) {
  return 0;
}

// Compute / GPU-driven indirect stubs (never invoked when gpu_driven_ == false on WebGPU).
VKAPI_ATTR VkResult VKAPI_CALL vkCreateComputePipelines(VkDevice, VkPipelineCache, uint32_t createInfoCount,
                                                        const VkComputePipelineCreateInfo*,
                                                        const VkAllocationCallbacks*, VkPipeline* pPipelines) {
  for (uint32_t i = 0; i < createInfoCount; ++i) pPipelines[i] = VK_NULL_HANDLE;
  return VK_ERROR_FEATURE_NOT_PRESENT;
}
VKAPI_ATTR void VKAPI_CALL vkCmdFillBuffer(VkCommandBuffer, VkBuffer, VkDeviceSize, VkDeviceSize, uint32_t) {}
VKAPI_ATTR void VKAPI_CALL vkCmdUpdateBuffer(VkCommandBuffer, VkBuffer, VkDeviceSize, VkDeviceSize, const void*) {}
VKAPI_ATTR void VKAPI_CALL vkCmdDispatch(VkCommandBuffer, uint32_t, uint32_t, uint32_t) {}
VKAPI_ATTR void VKAPI_CALL vkCmdDrawIndirect(VkCommandBuffer, VkBuffer, VkDeviceSize, uint32_t, uint32_t) {}
VKAPI_ATTR void VKAPI_CALL vkCmdDrawIndexedIndirect(VkCommandBuffer, VkBuffer, VkDeviceSize, uint32_t, uint32_t) {}
VKAPI_ATTR void VKAPI_CALL vkCmdDrawIndexedIndirectCount(VkCommandBuffer, VkBuffer, VkDeviceSize, VkBuffer,
                                                         VkDeviceSize, uint32_t, uint32_t) {}

}  // extern "C"
