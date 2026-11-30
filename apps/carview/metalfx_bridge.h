#pragma once

#include <cstdint>
#include <memory>

namespace carview {

// Native Apple MetalFX bridge (MTLFXSpatialScaler, MTLFXTemporalScaler, and
// macOS 26+ MTLFXFrameInterpolator). Compiled with Objective-C++ ARC on Apple
// platforms when MetalFX.framework is present; safe no-op stub elsewhere.
class MetalFxBridge {
 public:
  MetalFxBridge();
  ~MetalFxBridge();
  MetalFxBridge(const MetalFxBridge&) = delete;
  MetalFxBridge& operator=(const MetalFxBridge&) = delete;

  // Initializes the bridge from MoltenVK-exported id<MTLDevice> and
  // id<MTLCommandQueue> pointers (VK_EXT_metal_objects). Safe to call with
  // nullptrs (leaves all capabilities false).
  bool init(void* mtl_device, void* mtl_queue);
  void shutdown();

  // Drops cached scaler/interpolator instances and history (call on resize,
  // target recreation, or scene cut).
  void reset_resources();
  void reset_history();

  bool initialized() const;
  bool supports_spatial() const;
  bool supports_temporal() const;
  bool supports_frame_gen() const;

  // Encodes MTLFXSpatialScaler on the shared MTLCommandQueue (RGBA8Unorm
  // perceptual sRGB input -> RGBA8Unorm output). Returns false if dimensions
  // are unsupported (e.g. output < input) so the caller can fall back cleanly.
  bool encode_spatial(void* mtl_color_in, void* mtl_color_out,
                      uint32_t in_w, uint32_t in_h,
                      uint32_t out_w, uint32_t out_h);

  // Encodes MTLFXTemporalScaler on the shared MTLCommandQueue (RGBA8Unorm
  // color, Depth32Float depth, RGBA16Float UV-delta motion -> RGBA8Unorm out).
  // `jitter_px_x/y` are in input-pixel units; motion vectors are assumed to be
  // (curr_uv - prev_uv) and scaled by (-in_w, -in_h) for MetalFX convention.
  bool encode_temporal(void* mtl_color_in, void* mtl_depth_in, void* mtl_motion_in, void* mtl_color_out,
                       uint32_t in_w, uint32_t in_h,
                       uint32_t out_w, uint32_t out_h,
                       float jitter_px_x, float jitter_px_y,
                       bool reverse_z, bool reset);

  // Encodes macOS 26+ MTLFXFrameInterpolator at render resolution (in_w x in_h)
  // between the cached previous frame and `mtl_color_in`, writing the
  // midpoint frame into `mtl_interp_out` and updating the internal previous
  // color history texture inside the same MTLCommandBuffer.
  // Returns true only when an interpolated frame was actually written (returns
  // false on the first frame after reset while seeding history).
  bool encode_interpolate(void* mtl_color_in, void* mtl_depth_in, void* mtl_motion_in, void* mtl_interp_out,
                          uint32_t in_w, uint32_t in_h,
                          float delta_time_s, float near_plane, float far_plane, float fov_deg,
                          float jitter_px_x, float jitter_px_y,
                          bool reverse_z, bool reset);

 private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};

#if !defined(__APPLE__) || !defined(SHIFT_HAS_METALFX)
struct MetalFxBridge::Impl {};
inline MetalFxBridge::MetalFxBridge() = default;
inline MetalFxBridge::~MetalFxBridge() = default;
inline bool MetalFxBridge::init(void*, void*) { return false; }
inline void MetalFxBridge::shutdown() {}
inline void MetalFxBridge::reset_resources() {}
inline void MetalFxBridge::reset_history() {}
inline bool MetalFxBridge::initialized() const { return false; }
inline bool MetalFxBridge::supports_spatial() const { return false; }
inline bool MetalFxBridge::supports_temporal() const { return false; }
inline bool MetalFxBridge::supports_frame_gen() const { return false; }
inline bool MetalFxBridge::encode_spatial(void*, void*, uint32_t, uint32_t, uint32_t, uint32_t) { return false; }
inline bool MetalFxBridge::encode_temporal(void*, void*, void*, void*, uint32_t, uint32_t, uint32_t, uint32_t,
                                           float, float, bool, bool) { return false; }
inline bool MetalFxBridge::encode_interpolate(void*, void*, void*, void*, uint32_t, uint32_t,
                                              float, float, float, float, float, float, bool, bool) { return false; }
#endif

}  // namespace carview
