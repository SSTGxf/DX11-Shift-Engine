// 3D in-cockpit DigitalGauge LCD screen quad renderer (shared across titles).
// Uploads dynamic RGBA8 RTT textures cleanly via Renderer and draws inside
// Showroom's scene render pass via Showroom::set_extra_scene_hooks.
#pragma once

#include <array>
#include <cstdint>
#include <span>

#include <volk.h>

#include "multi_game_cameras.h"
#include "render/scene_types.h"
#include "renderer.h"

namespace carview {

class CockpitGaugeQuad {
 public:
  explicit CockpitGaugeQuad(Renderer& renderer);
  ~CockpitGaugeQuad();
  CockpitGaugeQuad(const CockpitGaugeQuad&) = delete;
  CockpitGaugeQuad& operator=(const CockpitGaugeQuad&) = delete;

  bool update(const CockpitGaugeQuadPose& quad, std::span<const uint8_t> rgba, uint32_t w, uint32_t h);
  void clear();
  void set_frame_camera(const float view_proj[16], const std::array<float, 3>& eye);

  void record_before(VkCommandBuffer cmd);
  void record_draw(VkCommandBuffer cmd);
  void shutdown();

 private:
  bool ensure_resources(uint32_t w, uint32_t h);
  void destroy_image_and_staging();

  Renderer& r_;
  VkDescriptorPool pool_ = VK_NULL_HANDLE;
  VkSampler sampler_ = VK_NULL_HANDLE;
  VkDescriptorSet dset_ = VK_NULL_HANDLE;
  Renderer::Buffer vb_{};
  void* vb_mapped_ = nullptr;
  Renderer::Buffer ib_{};
  Renderer::Buffer staging_[Renderer::kFramesInFlight]{};
  void* staging_mapped_[Renderer::kFramesInFlight] = {};
  Renderer::Image tex_{};
  uint32_t width_ = 0;
  uint32_t height_ = 0;
  uint32_t staging_slot_ = 0;
  bool tex_initialized_ = false;
  bool dirty_ = false;
  bool visible_ = false;
  float view_proj_[16]{};
  std::array<float, 3> eye_{0.0f, 1.0f, 0.0f};
};

}  // namespace carview
