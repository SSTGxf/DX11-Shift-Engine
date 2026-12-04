// Full Hardware GPU (Vulkan 1.3 / DX12) Scene Host for Multi-Game Titles (FH2 & FM3).
// Renders textured cars (real .carbin + nodamage.xds), spinning/steering 4 wheels +
// Brakes/*.rmb.carbin, textured circuit/open-world scenery + MLP racing line, and
// ISkyLightingModel sky dome directly through carview::Renderer's MSAA GPU pipeline.
#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "car_model.h"
#include "drive/vehicle.h"
#include "fh1data/xds.h"
#include "race/racing_line_provider.h"
#include "renderer.h"
#include "shift/catalog/racing_catalog.h"
#include "shift/vfs/vfs.h"
#include "world/material_profile.h"
#include "world/sky_lighting.h"
#include "world/world_backend.h"

namespace carview {

struct GpuWheelPose {
  std::array<float, 3> local_centre{0.0f, 0.33f, 0.0f};
  float steer_rad = 0.0f;
  float spin_rad = 0.0f;
  float radius = 0.33f;
  bool right_side = false;
};

struct GpuCarPose {
  drive::Vec3 position{};
  drive::Quat orientation{};
  std::array<float, 3> paint{0.82f, 0.14f, 0.12f};
  std::array<GpuWheelPose, 4> wheels{};
  size_t asset_index = 0;  // index into uploaded car assets (0 = player car)
};

struct LoadedCarStats {
  std::string media_name;
  std::string carbin_member;
  std::string texture_member;
  uint32_t format_version = 0;
  uint32_t tex_width = 0;
  uint32_t tex_height = 0;
  size_t part_count = 0;
  size_t body_triangles = 0;
  size_t wheel_triangles = 0;
  size_t brake_triangles = 0;
  bool has_real_xds_texture = false;
  bool has_real_wheel_mesh = false;
  bool has_real_brake_mesh = false;
};

class MultiGameGpuHost {
 public:
  explicit MultiGameGpuHost(Renderer& renderer);
  ~MultiGameGpuHost();
  MultiGameGpuHost(const MultiGameGpuHost&) = delete;
  MultiGameGpuHost& operator=(const MultiGameGpuHost&) = delete;

  bool init(std::string& error);

  bool upload_sky_dome(const world::SkyLightingSample& sky, std::string& error);

  bool upload_world(const world::IWorldBackend& backend, const world::MaterialProfile& mat,
                    const race::MlpCircuitData* mlp, const shift::vfs::VirtualFileSystem& vfs,
                    size_t& out_world_tris, size_t& out_xds_textures_used, std::string& error);

  bool load_and_upload_car(const shift::vfs::VirtualFileSystem& vfs,
                           const shift::catalog::ForzaSqliteCatalog& catalog, std::string_view requested_car,
                           std::string_view default_car, const world::MaterialProfile& mat,
                           LoadedCarStats& out_stats, size_t& out_asset_index, std::string& error);

  // Updates per-frame camera, lighting, and active cars (1 player car or 8+ race cars).
  void set_frame_state(const float view_proj[16], const std::array<float, 3>& eye,
                       const world::SkyLightingSample& sky, std::span<const GpuCarPose> cars);

  void shutdown();

 private:
  struct GpuMesh {
    Renderer::Buffer vb;
    Renderer::Buffer ib;
    Renderer::Image tex;
    VkDescriptorSet dset = VK_NULL_HANDLE;
    uint32_t index_count = 0;
    float lift_y = 0.0f;
  };

  struct GpuCarAsset {
    GpuMesh body;
    GpuMesh wheel;
    GpuMesh brake;
    LoadedCarStats stats;
  };

  bool upload_mesh(const std::vector<Vertex>& verts, const std::vector<uint32_t>& indices,
                   const std::vector<fh1::RgbaImage>& levels, GpuMesh& out, std::string& error);
  void destroy_mesh(GpuMesh& m);
  void draw_scene(VkCommandBuffer cmd);
  void draw_mesh(VkCommandBuffer cmd, const GpuMesh& m, const FrameConstants& fc);

  Renderer& r_;
  VkSampler sampler_ = VK_NULL_HANDLE;
  VkDescriptorPool pool_ = VK_NULL_HANDLE;
  GpuMesh sky_;
  GpuMesh world_;
  std::vector<GpuCarAsset> cars_;

  // Per-frame state consumed inside draw_scene().
  float view_proj_[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
  std::array<float, 3> eye_{0.0f, 2.0f, -5.0f};
  world::SkyLightingSample sky_sample_{};
  std::vector<GpuCarPose> frame_cars_;
};

// Helper: builds column-major right-handed perspective * look_at matrices matching Renderer's Vulkan clip space.
void build_vulkan_camera_vp(const std::array<float, 3>& eye, const std::array<float, 3>& target, float fovy_deg,
                            float aspect, float near_z, float far_z, float out_vp[16]);

}  // namespace carview
