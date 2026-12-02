#include "metalfx_bridge.h"

#if defined(__APPLE__) && defined(SHIFT_HAS_METALFX)

#import <Availability.h>
#import <Metal/Metal.h>
#import <MetalFX/MetalFX.h>

#include <algorithm>
#include <cstdio>

namespace carview {

struct MetalFxBridge::Impl {
  id<MTLDevice> device = nil;
  id<MTLCommandQueue> queue = nil;

  bool has_spatial = false;
  bool has_temporal = false;
  bool has_frame_gen = false;

  // Cached scalers stored as `id` to avoid Objective-C++ deployment-target
  // availability diagnostics on C++ struct fields; cast inside @available().
  id spatial_scaler = nil;
  uint32_t sp_in_w = 0, sp_in_h = 0, sp_out_w = 0, sp_out_h = 0;

  id temporal_scaler = nil;
  uint32_t tp_in_w = 0, tp_in_h = 0, tp_out_w = 0, tp_out_h = 0;
  bool tp_force_reset_ = false;

  // Private scratch output texture for spatial/temporal scaler when the exported
  // VkImage does not have MTLStorageModePrivate or required usage flags.
  id<MTLTexture> upscale_private_out = nil;
  uint32_t up_priv_w = 0, up_priv_h = 0;
  MTLTextureUsage up_priv_usage = 0;

#if defined(__MAC_26_0)
  id frame_interp = nil;
  uint32_t fg_in_w = 0, fg_in_h = 0, fg_out_w = 0, fg_out_h = 0;
  id<MTLTexture> fg_prev_color = nil;
  id<MTLTexture> fg_private_out = nil;
  MTLTextureUsage fg_priv_usage = 0;
  bool fg_prev_valid = false;
#endif

  id<MTLTexture> ensure_private_rgba8(__strong id<MTLTexture>& slot, uint32_t& cur_w, uint32_t& cur_h,
                                      MTLTextureUsage& cur_usage, uint32_t w, uint32_t h,
                                      MTLTextureUsage need_usage) {
    const MTLTextureUsage full_usage = need_usage | MTLTextureUsageShaderRead | MTLTextureUsageShaderWrite;
    if (slot != nil && cur_w == w && cur_h == h && (cur_usage & full_usage) == full_usage) {
      return slot;
    }
    MTLTextureDescriptor* desc = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm
                                                                                    width:w
                                                                                   height:h
                                                                                mipmapped:NO];
    desc.storageMode = MTLStorageModePrivate;
    desc.usage = full_usage;
    slot = [device newTextureWithDescriptor:desc];
    cur_w = slot ? w : 0;
    cur_h = slot ? h : 0;
    cur_usage = slot ? full_usage : 0;
    return slot;
  }

  void clear_cached() {
    if (@available(macOS 13.0, *)) {
      spatial_scaler = nil;
      temporal_scaler = nil;
    }
    sp_in_w = sp_in_h = sp_out_w = sp_out_h = 0;
    tp_in_w = tp_in_h = tp_out_w = tp_out_h = 0;
    tp_force_reset_ = true;
    upscale_private_out = nil;
    up_priv_w = up_priv_h = 0;
    up_priv_usage = 0;
#if defined(__MAC_26_0)
    if (@available(macOS 26.0, *)) {
      frame_interp = nil;
    }
    fg_in_w = fg_in_h = fg_out_w = fg_out_h = 0;
    fg_prev_color = nil;
    fg_private_out = nil;
    fg_priv_usage = 0;
    fg_prev_valid = false;
#endif
  }
};

MetalFxBridge::MetalFxBridge() : impl_(std::make_unique<Impl>()) {}
MetalFxBridge::~MetalFxBridge() { shutdown(); }

bool MetalFxBridge::init(void* mtl_device, void* mtl_queue) {
  shutdown();
  if (!mtl_device || !mtl_queue) return false;
  @autoreleasepool {
    impl_->device = (__bridge id<MTLDevice>)mtl_device;
    impl_->queue = (__bridge id<MTLCommandQueue>)mtl_queue;
    if (@available(macOS 13.0, *)) {
      impl_->has_spatial = [MTLFXSpatialScalerDescriptor supportsDevice:impl_->device] == YES;
      impl_->has_temporal = [MTLFXTemporalScalerDescriptor supportsDevice:impl_->device] == YES;
    }
#if defined(__MAC_26_0)
    if (@available(macOS 26.0, *)) {
      impl_->has_frame_gen = [MTLFXFrameInterpolatorDescriptor supportsDevice:impl_->device] == YES;
    }
#endif
    std::fprintf(stderr, "[metalfx] initialized on %s: spatial=%d temporal=%d frame_gen=%d\n",
                 impl_->device.name ? [impl_->device.name UTF8String] : "Metal GPU",
                 impl_->has_spatial ? 1 : 0, impl_->has_temporal ? 1 : 0, impl_->has_frame_gen ? 1 : 0);
  }
  return impl_->has_spatial || impl_->has_temporal || impl_->has_frame_gen;
}

void MetalFxBridge::shutdown() {
  if (!impl_) return;
  @autoreleasepool {
    impl_->clear_cached();
    impl_->device = nil;
    impl_->queue = nil;
    impl_->has_spatial = false;
    impl_->has_temporal = false;
    impl_->has_frame_gen = false;
  }
}

void MetalFxBridge::reset_resources() {
  if (!impl_) return;
  @autoreleasepool {
    impl_->clear_cached();
  }
}

void MetalFxBridge::reset_history() {
  if (!impl_) return;
  impl_->tp_force_reset_ = true;
#if defined(__MAC_26_0)
  impl_->fg_prev_valid = false;
#endif
}

bool MetalFxBridge::initialized() const { return impl_ && impl_->device != nil && impl_->queue != nil; }
bool MetalFxBridge::supports_spatial() const { return impl_ && impl_->has_spatial; }
bool MetalFxBridge::supports_temporal() const { return impl_ && impl_->has_temporal; }
bool MetalFxBridge::supports_frame_gen() const { return impl_ && impl_->has_frame_gen; }

bool MetalFxBridge::encode_spatial(void* mtl_color_in, void* mtl_color_out,
                                   uint32_t in_w, uint32_t in_h,
                                   uint32_t out_w, uint32_t out_h) {
  if (!supports_spatial() || !impl_->queue || !mtl_color_in || !mtl_color_out) return false;
  if (in_w == 0 || in_h == 0 || out_w < in_w || out_h < in_h) return false;
  if (@available(macOS 13.0, *)) {
    @autoreleasepool {
      id<MTLTexture> src = (__bridge id<MTLTexture>)mtl_color_in;
      id<MTLTexture> dst = (__bridge id<MTLTexture>)mtl_color_out;
      if (!src || !dst) return false;
      if (!impl_->spatial_scaler || impl_->sp_in_w != in_w || impl_->sp_in_h != in_h ||
          impl_->sp_out_w != out_w || impl_->sp_out_h != out_h) {
        MTLFXSpatialScalerDescriptor* desc = [[MTLFXSpatialScalerDescriptor alloc] init];
        desc.colorTextureFormat = MTLPixelFormatRGBA8Unorm;
        desc.outputTextureFormat = MTLPixelFormatRGBA8Unorm;
        desc.inputWidth = in_w;
        desc.inputHeight = in_h;
        desc.outputWidth = out_w;
        desc.outputHeight = out_h;
        desc.colorProcessingMode = MTLFXSpatialScalerColorProcessingModePerceptual;
        impl_->spatial_scaler = [desc newSpatialScalerWithDevice:impl_->device];
        impl_->sp_in_w = in_w;
        impl_->sp_in_h = in_h;
        impl_->sp_out_w = out_w;
        impl_->sp_out_h = out_h;
      }
      id<MTLFXSpatialScaler> scaler = (id<MTLFXSpatialScaler>)impl_->spatial_scaler;
      if (!scaler) return false;
      const MTLTextureUsage need_out = scaler.outputTextureUsage;
      const bool direct_out = (dst.storageMode == MTLStorageModePrivate) && ((dst.usage & need_out) == need_out);
      id<MTLTexture> target = direct_out
                                  ? dst
                                  : impl_->ensure_private_rgba8(impl_->upscale_private_out, impl_->up_priv_w,
                                                                impl_->up_priv_h, impl_->up_priv_usage, out_w, out_h,
                                                                need_out);
      if (!target) return false;

      id<MTLCommandBuffer> cb = [impl_->queue commandBuffer];
      if (!cb) return false;
      scaler.colorTexture = src;
      scaler.outputTexture = target;
      scaler.inputContentWidth = in_w;
      scaler.inputContentHeight = in_h;
      [scaler encodeToCommandBuffer:cb];
      if (!direct_out) {
        id<MTLBlitCommandEncoder> blit = [cb blitCommandEncoder];
        [blit copyFromTexture:target
                  sourceSlice:0
                  sourceLevel:0
                 sourceOrigin:MTLOriginMake(0, 0, 0)
                   sourceSize:MTLSizeMake(out_w, out_h, 1)
                    toTexture:dst
             destinationSlice:0
             destinationLevel:0
            destinationOrigin:MTLOriginMake(0, 0, 0)];
        [blit endEncoding];
      }
      [cb commit];
      return true;
    }
  }
  return false;
}

bool MetalFxBridge::encode_temporal(void* mtl_color_in, void* mtl_depth_in, void* mtl_motion_in, void* mtl_color_out,
                                    uint32_t in_w, uint32_t in_h,
                                    uint32_t out_w, uint32_t out_h,
                                    float jitter_px_x, float jitter_px_y,
                                    bool reverse_z, bool reset) {
  if (!supports_temporal() || !impl_->queue || !mtl_color_in || !mtl_depth_in || !mtl_motion_in || !mtl_color_out)
    return false;
  if (in_w == 0 || in_h == 0 || out_w < in_w || out_h < in_h) return false;
  if (@available(macOS 13.0, *)) {
    @autoreleasepool {
      id<MTLTexture> src = (__bridge id<MTLTexture>)mtl_color_in;
      id<MTLTexture> depth = (__bridge id<MTLTexture>)mtl_depth_in;
      id<MTLTexture> motion = (__bridge id<MTLTexture>)mtl_motion_in;
      id<MTLTexture> dst = (__bridge id<MTLTexture>)mtl_color_out;
      if (!src || !depth || !motion || !dst) return false;
      if (!impl_->temporal_scaler || impl_->tp_in_w != in_w || impl_->tp_in_h != in_h ||
          impl_->tp_out_w != out_w || impl_->tp_out_h != out_h) {
        MTLFXTemporalScalerDescriptor* desc = [[MTLFXTemporalScalerDescriptor alloc] init];
        desc.colorTextureFormat = MTLPixelFormatRGBA8Unorm;
        desc.depthTextureFormat = MTLPixelFormatDepth32Float;
        desc.motionTextureFormat = MTLPixelFormatRGBA16Float;
        desc.outputTextureFormat = MTLPixelFormatRGBA8Unorm;
        desc.inputWidth = in_w;
        desc.inputHeight = in_h;
        desc.outputWidth = out_w;
        desc.outputHeight = out_h;
        desc.autoExposureEnabled = NO;
        desc.inputContentPropertiesEnabled = NO;
        impl_->temporal_scaler = [desc newTemporalScalerWithDevice:impl_->device];
        impl_->tp_in_w = in_w;
        impl_->tp_in_h = in_h;
        impl_->tp_out_w = out_w;
        impl_->tp_out_h = out_h;
        reset = true;
      }
      id<MTLFXTemporalScaler> scaler = (id<MTLFXTemporalScaler>)impl_->temporal_scaler;
      if (!scaler) return false;
      const MTLTextureUsage need_out = scaler.outputTextureUsage;
      const bool direct_out = (dst.storageMode == MTLStorageModePrivate) && ((dst.usage & need_out) == need_out);
      id<MTLTexture> target = direct_out
                                  ? dst
                                  : impl_->ensure_private_rgba8(impl_->upscale_private_out, impl_->up_priv_w,
                                                                impl_->up_priv_h, impl_->up_priv_usage, out_w, out_h,
                                                                need_out);
      if (!target) return false;

      id<MTLCommandBuffer> cb = [impl_->queue commandBuffer];
      if (!cb) return false;
      scaler.colorTexture = src;
      scaler.depthTexture = depth;
      scaler.motionTexture = motion;
      scaler.outputTexture = target;
      scaler.inputContentWidth = in_w;
      scaler.inputContentHeight = in_h;
      scaler.jitterOffsetX = -jitter_px_x;
      scaler.jitterOffsetY = -jitter_px_y;
      // motion_vectors.frag writes (curr_uv - prev_uv) in [0,1]; MetalFX expects
      // (prev_px - curr_px) in pixel units, so scale by (-in_w, -in_h).
      scaler.motionVectorScaleX = -float(in_w);
      scaler.motionVectorScaleY = -float(in_h);
      const bool do_reset = reset || impl_->tp_force_reset_;
      scaler.depthReversed = reverse_z ? YES : NO;
      scaler.reset = do_reset ? YES : NO;
      [scaler encodeToCommandBuffer:cb];
      if (!direct_out) {
        id<MTLBlitCommandEncoder> blit = [cb blitCommandEncoder];
        [blit copyFromTexture:target
                  sourceSlice:0
                  sourceLevel:0
                 sourceOrigin:MTLOriginMake(0, 0, 0)
                   sourceSize:MTLSizeMake(out_w, out_h, 1)
                    toTexture:dst
             destinationSlice:0
             destinationLevel:0
            destinationOrigin:MTLOriginMake(0, 0, 0)];
        [blit endEncoding];
      }
      impl_->tp_force_reset_ = false;
      [cb commit];
      return true;
    }
  }
  return false;
}

bool MetalFxBridge::encode_interpolate(void* mtl_color_in, void* mtl_depth_in, void* mtl_motion_in,
                                       void* mtl_interp_out, uint32_t in_w, uint32_t in_h,
                                       float delta_time_s, float near_plane, float far_plane, float fov_deg,
                                       float jitter_px_x, float jitter_px_y, bool reverse_z, bool reset) {
#if defined(__MAC_26_0)
  if (!supports_frame_gen() || !impl_->queue || !mtl_color_in || !mtl_depth_in || !mtl_motion_in || !mtl_interp_out)
    return false;
  if (in_w == 0 || in_h == 0) return false;
  if (@available(macOS 26.0, *)) {
    @autoreleasepool {
      id<MTLTexture> cur = (__bridge id<MTLTexture>)mtl_color_in;
      id<MTLTexture> depth = (__bridge id<MTLTexture>)mtl_depth_in;
      id<MTLTexture> motion = (__bridge id<MTLTexture>)mtl_motion_in;
      id<MTLTexture> dst = (__bridge id<MTLTexture>)mtl_interp_out;
      if (!cur || !depth || !motion || !dst) return false;
      const uint32_t depth_w = uint32_t(depth.width);
      const uint32_t depth_h = uint32_t(depth.height);
      const uint32_t col_w = uint32_t(cur.width);
      const uint32_t col_h = uint32_t(cur.height);
      const uint32_t out_w = uint32_t(dst.width);
      const uint32_t out_h = uint32_t(dst.height);
      if (depth_w == 0 || depth_h == 0 || col_w == 0 || col_h == 0 || col_w != out_w || col_h != out_h) return false;
      if (!impl_->frame_interp || impl_->fg_in_w != depth_w || impl_->fg_in_h != depth_h ||
          impl_->fg_out_w != out_w || impl_->fg_out_h != out_h) {
        MTLFXFrameInterpolatorDescriptor* desc = [[MTLFXFrameInterpolatorDescriptor alloc] init];
        desc.colorTextureFormat = MTLPixelFormatRGBA8Unorm;
        desc.outputTextureFormat = MTLPixelFormatRGBA8Unorm;
        desc.depthTextureFormat = MTLPixelFormatDepth32Float;
        desc.motionTextureFormat = MTLPixelFormatRGBA16Float;
        desc.inputWidth = depth_w;
        desc.inputHeight = depth_h;
        desc.outputWidth = out_w;
        desc.outputHeight = out_h;
        impl_->frame_interp = [desc newFrameInterpolatorWithDevice:impl_->device];
        impl_->fg_in_w = depth_w;
        impl_->fg_in_h = depth_h;
        impl_->fg_out_w = out_w;
        impl_->fg_out_h = out_h;
        impl_->fg_prev_color = nil;
        impl_->fg_private_out = nil;
        impl_->fg_priv_usage = 0;
        impl_->fg_prev_valid = false;
      }
      id<MTLFXFrameInterpolator> interp = (id<MTLFXFrameInterpolator>)impl_->frame_interp;
      if (!interp) return false;

      const MTLTextureUsage need_col = interp.colorTextureUsage | MTLTextureUsageShaderRead;
      if (!impl_->fg_prev_color) {
        MTLTextureDescriptor* pdesc = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm
                                                                                         width:out_w
                                                                                        height:out_h
                                                                                     mipmapped:NO];
        pdesc.storageMode = MTLStorageModePrivate;
        pdesc.usage = need_col;
        impl_->fg_prev_color = [impl_->device newTextureWithDescriptor:pdesc];
        impl_->fg_prev_valid = false;
      }
      if (!impl_->fg_prev_color) return false;

      id<MTLCommandBuffer> cb = [impl_->queue commandBuffer];
      if (!cb) return false;

      const bool produced = impl_->fg_prev_valid && !reset;
      if (produced) {
        const MTLTextureUsage need_out = interp.outputTextureUsage;
        const bool direct_out = (dst.storageMode == MTLStorageModePrivate) && ((dst.usage & need_out) == need_out);
        uint32_t tmp_w = impl_->fg_private_out ? uint32_t(impl_->fg_private_out.width) : 0;
        uint32_t tmp_h = impl_->fg_private_out ? uint32_t(impl_->fg_private_out.height) : 0;
        id<MTLTexture> target =
            direct_out ? dst
                       : impl_->ensure_private_rgba8(impl_->fg_private_out, tmp_w, tmp_h, impl_->fg_priv_usage,
                                                     out_w, out_h, need_out);
        if (!target) return false;

        interp.prevColorTexture = impl_->fg_prev_color;
        interp.colorTexture = cur;
        interp.depthTexture = depth;
        interp.motionTexture = motion;
        interp.outputTexture = target;
        interp.motionVectorScaleX = -float(depth_w);
        interp.motionVectorScaleY = -float(depth_h);
        interp.deltaTime = std::clamp(delta_time_s, 0.001f, 0.25f);
        interp.nearPlane = std::max(near_plane, 0.01f);
        interp.farPlane = std::max(far_plane, near_plane + 1.0f);
        interp.fieldOfView = std::clamp(fov_deg, 15.0f, 130.0f);
        interp.aspectRatio = float(out_w) / float(std::max(1u, out_h));
        interp.jitterOffsetX = -jitter_px_x;
        interp.jitterOffsetY = -jitter_px_y;
        interp.depthReversed = reverse_z ? YES : NO;
        interp.shouldResetHistory = NO;
        interp.uiTexture = nil;
        interp.uiTextureComposited = NO;
        [interp encodeToCommandBuffer:cb];

        if (!direct_out) {
          id<MTLBlitCommandEncoder> blit_out = [cb blitCommandEncoder];
          [blit_out copyFromTexture:target
                        sourceSlice:0
                        sourceLevel:0
                       sourceOrigin:MTLOriginMake(0, 0, 0)
                         sourceSize:MTLSizeMake(out_w, out_h, 1)
                          toTexture:dst
                   destinationSlice:0
                   destinationLevel:0
                  destinationOrigin:MTLOriginMake(0, 0, 0)];
          [blit_out endEncoding];
        }
      }

      // Copy current color frame into private prevColorTexture for next frame's interpolation.
      id<MTLBlitCommandEncoder> blit_prev = [cb blitCommandEncoder];
      [blit_prev copyFromTexture:cur
                     sourceSlice:0
                     sourceLevel:0
                    sourceOrigin:MTLOriginMake(0, 0, 0)
                      sourceSize:MTLSizeMake(out_w, out_h, 1)
                       toTexture:impl_->fg_prev_color
                destinationSlice:0
                destinationLevel:0
               destinationOrigin:MTLOriginMake(0, 0, 0)];
      [blit_prev endEncoding];
      [cb commit];
      impl_->fg_prev_valid = true;
      return produced;
    }
  }
#else
  (void)mtl_color_in;
  (void)mtl_depth_in;
  (void)mtl_motion_in;
  (void)mtl_interp_out;
  (void)in_w;
  (void)in_h;
  (void)delta_time_s;
  (void)near_plane;
  (void)far_plane;
  (void)fov_deg;
  (void)jitter_px_x;
  (void)jitter_px_y;
  (void)reverse_z;
  (void)reset;
#endif
  return false;
}

}  // namespace carview

#endif  // defined(__APPLE__) && defined(SHIFT_HAS_METALFX)
