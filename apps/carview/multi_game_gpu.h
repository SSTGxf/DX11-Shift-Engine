// Full Hardware GPU (Vulkan 1.3 / DX12 / MoltenVK) Scene Host for Multi-Game Titles (FH2 & FM3).
// Renders:
//   - Multi-material textured open-world (FH2 Anthem .pgeo/.pvsz/.rmb.bin + .bix/CAFF) and
//     full circuit-track (FM3 FPVS 0x18 + bin.zip + .crowd grandstands) via world.vert / world.frag
//     with CPU frustum culling, distance LOD, and staticCarCubemap.xpr IBL reflections;
//   - 2/3-cascade stabilized CSM sun shadows (world.vert + shadow.frag) via Renderer SceneHooks::before;
//   - Real-time 24-hour sky dome (sky.vert + sky.frag + realtimesky.zip Sun/Clouds/Fog);
//   - Textured cars (.carbin + nodamage.xds), spinning/steering 4 wheels + Brakes/*.rmb.carbin,
//     casting live shadows onto the track/road.
#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "car_model.h"
#include "drive/vehicle.h"
#include "fh1data/xds.h"
#include "multi_game_cameras.h"
#include "race/racing_line_provider.h"
#include "renderer.h"
#include "shift/catalog/racing_catalog.h"
#include "shift/vfs/vfs.h"
#include "world/material_profile.h"
#include "world/sky_lighting.h"
#include "world/tod.h"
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
  float brake_glow_front = 0.0f;
  float brake_glow_rear = 0.0f;
  float active_aero_deploy = 0.0f;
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

  // Uploads optional realtimesky.zip textures for sky.frag 24h atmospheric dome & clouds.
  bool upload_sky_assets(const world::RealTimeSkyAssets* assets, std::string& error);

  // Uploads staticCarCubemap.xpr (LogLuv HDR cubemap) or procedural studio/sky cubemap fallback.
  bool upload_environment_cubemap(const shift::vfs::VirtualFileSystem& vfs, std::string_view cubemap_vpath,
                                  const world::SkyLightingSample& sky, std::string& error);

  bool upload_world(const world::IWorldBackend& backend, const world::MaterialProfile& mat,
                    const race::MlpCircuitData* mlp, const shift::vfs::VirtualFileSystem& vfs,
                    size_t& out_world_tris, size_t& out_xds_textures_used, std::string& error);

  bool load_and_upload_car(const shift::vfs::VirtualFileSystem& vfs,
                           const shift::catalog::IRacingCatalog& catalog, std::string_view requested_car,
                           std::string_view default_car, const world::MaterialProfile& mat,
                           LoadedCarStats& out_stats, size_t& out_asset_index, std::string& error);

  // Creates & uploads a procedural GT race-car body mesh + 4 wheels + 4 brake rotors
  // via upload_mesh() so non-ForzaTech (FormatFamilyKind::kThirdParty) cartridges render
  // cleanly on Vulkan/DX12 without any .carbin files.
  bool upload_procedural_car(std::string_view media_name, const std::array<float, 3>& paint_rgb,
                             LoadedCarStats& out_stats, size_t& out_asset_idx, std::string& error);

  // Updates per-frame camera, lighting, optional full TOD state, and active cars.
  void set_frame_state(const float view_proj[16], const std::array<float, 3>& eye,
                       const world::SkyLightingSample& sky, std::span<const GpuCarPose> cars,
                       const world::TodState* tod_state = nullptr, float real_time_sec = 0.0f);

  // Updates optional 3D in-cockpit DigitalGauge LCD screen quad (rendered when camera is inside cockpit).
  bool update_cockpit_gauge_3d(const CockpitGaugeQuadPose& quad, std::span<const uint8_t> rgba, uint32_t w,
                               uint32_t h);
  void clear_cockpit_gauge_3d();

  float body_lift_y(size_t asset_index) const {
    return asset_index < cars_.size() ? cars_[asset_index].body.lift_y : 0.0f;
  }

  bool has_world_pipeline() const { return world_opaque_pipe_ != VK_NULL_HANDLE; }
  bool has_csm_shadows() const { return shadow_world_pipe_ != VK_NULL_HANDLE && r_.shadow_size_ > 1; }
  bool has_xpr_cubemap() const { return has_xpr_cubemap_; }
  size_t world_chunk_count() const { return world_chunks_.size(); }
  size_t crowd_spectator_count() const { return crowd_spectators_; }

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

  struct WorldTexEntry {
    Renderer::Image img;
    VkDescriptorSet mat_set = VK_NULL_HANDLE;
    bool srgb = true;
  };

  struct WorldGpuChunk {
    Renderer::Buffer vb;
    Renderer::Buffer ib;
    uint32_t index_count = 0;
    VkDescriptorSet mat_set = VK_NULL_HANDLE;
    std::array<float, 3> aabb_min{};
    std::array<float, 3> aabb_max{};
    std::array<float, 4> tint{1.0f, 1.0f, 1.0f, 1.0f};
    uint32_t shader_flags = 0;
    uint8_t pass = 0;  // 0=opaque, 1=cutout, 2=alpha/water, 3=sky
    bool cast_shadow = true;
    uint8_t lod_tier = 0;
  };

  struct GpuCarAsset {
    GpuMesh body;
    GpuMesh wheel;
    GpuMesh brake;
    Renderer::Buffer shadow_vb;  // WorldVertex copy of body for CSM shadow pass
    Renderer::Buffer shadow_ib;
    uint32_t shadow_index_count = 0;
    LoadedCarStats stats;
  };

  bool init_world_and_sky_pipelines(std::string& error);
  bool upload_rgba_image(const std::vector<fh1::RgbaImage>& levels, bool srgb, Renderer::Image& out,
                         std::string& error);
  bool upload_world_texture_entry(const fh1::WorldTexture& wtex, WorldTexEntry& out, std::string& error);
  bool upload_fallback_texture_entry(const fh1::RgbaImage& img, bool srgb, WorldTexEntry& out, std::string& error);
  bool upload_mesh(const std::vector<Vertex>& verts, const std::vector<uint32_t>& indices,
                   const std::vector<fh1::RgbaImage>& levels, GpuMesh& out, std::string& error);
  bool upload_world_chunk(const void* world_verts, size_t vert_count, const std::vector<uint32_t>& indices,
                          VkDescriptorSet mat_set, const std::array<float, 3>& bmin, const std::array<float, 3>& bmax,
                          const std::array<float, 4>& tint, uint32_t shader_flags, uint8_t pass, bool cast_shadow,
                          uint8_t lod_tier, WorldGpuChunk& out, std::string& error);
  void destroy_mesh(GpuMesh& m);
  void destroy_world_resources();

  void update_world_and_sky_ubos();
  void record_shadows(VkCommandBuffer cmd);
  void draw_scene(VkCommandBuffer cmd);
  void draw_mesh(VkCommandBuffer cmd, const GpuMesh& m, const FrameConstants& fc);

  Renderer& r_;
  VkSampler sampler_ = VK_NULL_HANDLE;
  VkDescriptorPool pool_ = VK_NULL_HANDLE;

  // Upgraded world.vert/world.frag + shadow.frag + sky.vert/sky.frag GPU state.
  VkDescriptorSetLayout world_frame_layout_ = VK_NULL_HANDLE;
  VkDescriptorSetLayout world_mat_layout_ = VK_NULL_HANDLE;
  VkPipelineLayout world_pipe_layout_ = VK_NULL_HANDLE;
  VkPipeline world_opaque_pipe_ = VK_NULL_HANDLE;
  VkPipeline world_cutout_pipe_ = VK_NULL_HANDLE;
  VkPipeline world_alpha_pipe_ = VK_NULL_HANDLE;
  VkPipeline world_water_pipe_ = VK_NULL_HANDLE;
  VkPipeline shadow_world_pipe_ = VK_NULL_HANDLE;
  VkPipeline shadow_cutout_pipe_ = VK_NULL_HANDLE;

  VkDescriptorSetLayout sky_layout_ = VK_NULL_HANDLE;
  VkPipelineLayout sky_pipe_layout_ = VK_NULL_HANDLE;
  VkPipeline sky_pipe_ = VK_NULL_HANDLE;

  Renderer::Buffer world_frame_ubo_;
  void* world_frame_mapped_ = nullptr;
  Renderer::Buffer shadow_frame_ubo_[3];
  void* shadow_frame_mapped_[3] = {nullptr, nullptr, nullptr};
  Renderer::Buffer headlights_ubo_;
  Renderer::Buffer sky_ubo_;
  void* sky_ubo_mapped_ = nullptr;

  VkDescriptorSet world_frame_set_ = VK_NULL_HANDLE;
  VkDescriptorSet shadow_frame_sets_[3] = {VK_NULL_HANDLE, VK_NULL_HANDLE, VK_NULL_HANDLE};
  VkDescriptorSet sky_set_ = VK_NULL_HANDLE;

  Renderer::Image dummy_white_;
  Renderer::Image dummy_normal_;
  Renderer::Image env_cubemap_;
  bool has_xpr_cubemap_ = false;
  Renderer::Image sky_tex_[11];
  bool has_sky_assets_ = false;

  std::vector<WorldTexEntry> world_textures_;
  WorldTexEntry default_world_mat_;
  std::vector<WorldGpuChunk> world_chunks_;
  WorldGpuChunk crowd_chunk_;
  size_t crowd_spectators_ = 0;

  // Legacy car.vert / car.frag fallback sky & world + vehicles + 3D cockpit DigitalGauge quad.
  GpuMesh sky_;
  GpuMesh world_fallback_;
  GpuMesh cockpit_gauge_quad_;
  bool show_cockpit_gauge_ = false;
  std::vector<GpuCarAsset> cars_;

  // Per-frame state consumed inside record_shadows() & draw_scene().
  float view_proj_[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
  std::array<float, 3> eye_{0.0f, 2.0f, -5.0f};
  world::SkyLightingSample sky_sample_{};
  world::MaterialProfile mat_profile_{};
  world::TodState tod_state_{};
  bool has_tod_state_ = false;
  float real_time_sec_ = 0.0f;
  std::vector<GpuCarPose> frame_cars_;
  float shadow_matrices_[3][16] = {};
  uint32_t active_cascades_ = 0;
};

// Helper: builds column-major right-handed perspective * look_at matrices matching Renderer's Vulkan clip space.
void build_vulkan_camera_vp(const std::array<float, 3>& eye, const std::array<float, 3>& target, float fovy_deg,
                            float aspect, float near_z, float far_z, float out_vp[16]);

}  // namespace carview
