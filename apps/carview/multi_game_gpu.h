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
#include "world/vfx.h"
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
  float steer_wheel_rad = 0.0f;
  float hood_open = 0.0f;        // [0..1] articulated hood/bonnet open amount
  float door_left_open = 0.0f;   // [0..1] articulated left door open amount
  float door_right_open = 0.0f;  // [0..1] articulated right door open amount
  float trunk_open = 0.0f;       // [0..1] articulated trunk/boot/rear deck open amount
  bool headlights_on = false;
  bool brake_lights_on = false;
  bool reverse_lights_on = false;
  bool is_cockpit_view = false;
};

struct BonusBoardPose {
  std::array<float, 3> position{};
  float yaw_rad = 0.0f;
  bool is_fast_travel = false;
};

struct FestivalBannerGpuPose {
  std::array<float, 3> position{};
  float yaw_rad = 0.0f;
  float sway_rad = 0.0f;
  float height_m = 4.5f;
  uint8_t style = 0;  // 0 = Horizon Orange, 1 = Riviera Cyan
};

struct ShowcaseRivalGpuPose {
  bool active = false;
  std::array<float, 3> position{};
  float yaw_rad = 0.0f;
  float pitch_rad = 0.0f;
  float roll_rad = 0.0f;
  float scale = 1.0f;
  uint8_t kind = 0;  // 0 = Jet, 1 = Train/Airship/Cargo
};

struct SpeedTrapGpuPose {
  std::array<float, 3> position{};
  float yaw_rad = 0.0f;
  bool triggered = false;
};

struct CheckpointArchGpuPose {
  std::array<float, 3> center{0.0f, 0.0f, 0.0f};
  float heading_rad = 0.0f;
  float width_m = 14.0f;
  std::array<float, 3> accent_rgb{1.0f, 0.38f, 0.06f};
  bool is_finish = false;
};

struct RegionalGradingParams {
  bool active = false;
  std::array<float, 3> tint_rgb{1.0f, 1.0f, 1.0f};
  std::array<float, 3> fog_rgb{0.72f, 0.84f, 0.95f};
  float fog_density = 1.0f;
  float warmth = 0.0f;
  float saturation = 1.0f;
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
  bool is_slod = false;
  bool has_hood_mesh = false;
  bool has_door_left_mesh = false;
  bool has_door_right_mesh = false;
  bool has_trunk_mesh = false;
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
                           LoadedCarStats& out_stats, size_t& out_asset_index, std::string& error,
                           bool prefer_slod = false);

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

  // Configures the live GPU-resident Rearview Mirror RTT pass (FM3-16, ARCH-25).
  void set_rearview_mirror(bool enabled, const float mirror_vp[16], const std::array<float, 3>& mirror_eye,
                           const std::array<float, 4>& ndc_rect = {-0.28125f, -0.96111f, 0.28125f, -0.71111f});
  bool has_rearview_mirror() const { return mirror_ready_; }
  bool rearview_mirror_active() const { return mirror_ready_ && mirror_enabled_; }

  // Updates per-frame skidmark ribbons and tyre smoke / spark / smashable particle sprites.
  void set_vfx(std::span<const world::SkidVertex> asphalt_skids, std::span<const world::SkidVertex> rut_skids,
               std::span<const world::ParticleSprite> alpha_particles,
               std::span<const world::ParticleSprite> add_particles);

  // Updates 3D dynamic speed-colored racing/braking line ribbon triangles (world-space pos + RGBA8).
  void set_racing_line(std::span<const world::SkidVertex> line_tris);

  // Updates 3D glowing Horizon-cyan GPS road ribbon triangles (world-space pos + RGBA8).
  void set_gps_ribbon(std::span<const world::SkidVertex> gps_tris);

  // Updates active 3D Horizon race checkpoint arches / finish gantries.
  void set_checkpoints(std::span<const CheckpointArchGpuPose> checkpoints);

  // Updates visible unsmashed FH2 bonus boards near the player.
  void set_bonus_boards(std::span<const BonusBoardPose> boards);

  // Updates animated FH2 festival banners / stage props and active Showcase rival prop (FH2-24).
  void set_festival_banners(std::span<const FestivalBannerGpuPose> banners);
  void set_showcase_rival(const ShowcaseRivalGpuPose& rival);

  // Configures the infinite-horizon Mediterranean ocean water plane (FH2-04, FH2-13).
  void set_ocean_plane(bool enabled, float sea_level_y,
                       std::array<float, 3> deep_color = {0.03f, 0.24f, 0.40f});

  // Updates visible FH2 Speed Trap camera gantries near the player (FH2-24).
  void set_speed_traps(std::span<const SpeedTrapGpuPose> traps);

  // Sets smooth regional PostProcessingZones atmosphere & 3D LUT color grading (FH2-13).
  void set_regional_grading(const RegionalGradingParams& grading);

  // Sets real disc 16x16x16 RGBA8 day/night 3D color-grading LUTs blended by time-of-day.
  void set_disc_color_luts(std::span<const uint8_t> day_lut_16_rgba,
                           std::span<const uint8_t> night_lut_16_rgba);

  // Uploads a mipmapped baked RGBA8 custom vinyl livery (ARCH-27 / FM3-30) onto `asset_index`,
  // binding it to showroom_frag.glsl `set=1 binding=2` (`livery`) with clearcoat compositing.
  bool set_car_livery_rgba(size_t asset_index, std::span<const uint8_t> rgba, uint32_t width, uint32_t height,
                           std::string& error);
  void clear_car_livery(size_t asset_index);
  bool has_car_livery(size_t asset_index) const {
    return asset_index < cars_.size() && cars_[asset_index].has_custom_livery;
  }

  float body_lift_y(size_t asset_index) const {
    return asset_index < cars_.size() ? cars_[asset_index].body_lift_y : 0.0f;
  }

  bool has_world_pipeline() const { return world_opaque_pipe_ != VK_NULL_HANDLE; }
  bool has_car_pbr_pipeline() const { return car_opaque_pipe_ != VK_NULL_HANDLE; }
  bool has_vfx_pipeline() const { return skid_pipe_ != VK_NULL_HANDLE && particle_alpha_pipe_ != VK_NULL_HANDLE; }
  bool has_csm_shadows() const { return shadow_world_pipe_ != VK_NULL_HANDLE && r_.shadow_size_ > 1; }
  bool has_xpr_cubemap() const { return has_xpr_cubemap_; }
  size_t loaded_car_asset_count() const { return cars_.size(); }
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
    uint8_t pass = 0;  // 0=opaque, 1=cutout, 2=water, 3=sky, 4=decal
    bool cast_shadow = true;
    uint8_t lod_tier = 0;
  };

  struct CarSubDraw {
    uint32_t first_index = 0;
    uint32_t index_count = 0;
    uint32_t material_class = 0;  // showroom_frag.glsl: 0=opaque,1=paint,2=glass,3=lamp,4=interior,6=tyre,7=rim,8=caliper,9=chrome,10=carbon
    uint32_t shader_flags = 0;
    uint8_t lamp_role = 0;  // 0=none, 1=headlight, 2=taillight/brake, 3=reverse
    uint8_t tex_slot = 0;   // 0=body, 1=lights, 2=interior
    uint8_t submat = 0;     // showroom_frag.glsl submat override (e.g. 19=satin carbon/trim)
  };

  struct PbrCarMesh {
    Renderer::Buffer vb;
    Renderer::Buffer ib;
    std::vector<CarSubDraw> opaque_draws;
    std::vector<CarSubDraw> glass_draws;
    std::array<float, 3> pivot{0.0f, 0.0f, 0.0f};
  };

  struct GpuCarAsset {
    PbrCarMesh pbr_body;
    PbrCarMesh pbr_wheel;
    PbrCarMesh pbr_brake;
    PbrCarMesh pbr_steering_wheel;
    PbrCarMesh pbr_active_wing;
    PbrCarMesh pbr_hood;
    PbrCarMesh pbr_door_left;
    PbrCarMesh pbr_door_right;
    PbrCarMesh pbr_trunk;
    Renderer::Image body_tex;
    Renderer::Image lights_tex;
    Renderer::Image interior_tex;
    Renderer::Image livery_tex;
    VkDescriptorSet body_mat_set = VK_NULL_HANDLE;
    VkDescriptorSet lights_mat_set = VK_NULL_HANDLE;
    VkDescriptorSet interior_mat_set = VK_NULL_HANDLE;
    float body_lift_y = 0.0f;
    float half_track_x = 0.78f;
    std::array<float, 3> bmin{-0.95f, 0.0f, -2.2f};
    std::array<float, 3> bmax{0.95f, 1.35f, 2.2f};
    bool has_race_livery = false;
    bool has_custom_livery = false;
    GpuMesh body;   // fallback legacy mesh if PBR pipeline unavailable
    GpuMesh wheel;
    GpuMesh brake;
    Renderer::Buffer shadow_vb;  // WorldVertex copy of body for CSM shadow pass
    Renderer::Buffer shadow_ib;
    uint32_t shadow_index_count = 0;
    LoadedCarStats stats;
  };

  bool init_world_and_sky_pipelines(std::string& error);
  bool init_car_pbr_and_vfx_pipelines(std::string& error);
  bool allocate_car_mat_set(VkImageView slot0_view, VkDescriptorSet& out_set, std::string& error);
  bool upload_pbr_car_mesh(const void* car_verts, size_t vert_count, const std::vector<uint32_t>& indices,
                           std::vector<CarSubDraw> opaque_draws, std::vector<CarSubDraw> glass_draws,
                           const std::array<float, 3>& pivot, PbrCarMesh& out, std::string& error);
  void destroy_pbr_car_mesh(PbrCarMesh& m);
  void draw_pbr_car_part(VkCommandBuffer cmd, const GpuCarAsset& asset, const PbrCarMesh& part, const float model[16],
                         const GpuCarPose& car, bool glass_pass, float rotor_glow);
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

  bool init_ocean_resources(std::string& error);
  bool init_rearview_mirror(std::string& error);
  void update_mirror_quad_verts();
  void update_regional_grading(float dt_sec);
  void update_world_and_sky_ubos();
  void record_shadows(VkCommandBuffer cmd);
  void record_contact_shadows(VkCommandBuffer cmd);
  void record_rearview_mirror(VkCommandBuffer cmd);
  void draw_world_and_sky(VkCommandBuffer cmd, const float vp[16], const std::array<float, 3>& eye,
                          VkDescriptorSet frame_set, VkDescriptorSet sky_set);
  void draw_vehicles(VkCommandBuffer cmd, const float vp[16], const std::array<float, 3>& eye,
                     VkDescriptorSet frame_set, size_t start_index);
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

  // PBR car rendering (showroom.vert + showroom_opaque.frag + showroom.frag) & VFX (skid + particle + contact AO).
  VkDescriptorSetLayout car_mat_layout_ = VK_NULL_HANDLE;
  VkPipelineLayout car_pipe_layout_ = VK_NULL_HANDLE;
  VkPipeline car_opaque_pipe_ = VK_NULL_HANDLE;
  VkPipeline car_glass_pipe_ = VK_NULL_HANDLE;
  VkPipelineLayout contact_shadow_pipe_layout_ = VK_NULL_HANDLE;
  VkPipeline contact_shadow_pipe_ = VK_NULL_HANDLE;

  VkDescriptorSetLayout skid_tex_layout_ = VK_NULL_HANDLE;
  VkPipelineLayout skid_pipe_layout_ = VK_NULL_HANDLE;
  VkPipeline skid_pipe_ = VK_NULL_HANDLE;
  Renderer::Image skid_asphalt_tex_;
  Renderer::Image skid_rut_tex_;
  VkDescriptorSet skid_asphalt_set_ = VK_NULL_HANDLE;
  VkDescriptorSet skid_rut_set_ = VK_NULL_HANDLE;
  Renderer::Buffer skid_asphalt_vb_;
  void* skid_asphalt_mapped_ = nullptr;
  uint32_t skid_asphalt_count_ = 0;
  Renderer::Buffer skid_rut_vb_;
  void* skid_rut_mapped_ = nullptr;
  uint32_t skid_rut_count_ = 0;
  VkDescriptorSet racing_line_set_ = VK_NULL_HANDLE;
  Renderer::Buffer racing_line_vb_;
  void* racing_line_mapped_ = nullptr;
  uint32_t racing_line_count_ = 0;
  Renderer::Buffer gps_ribbon_vb_;
  void* gps_ribbon_mapped_ = nullptr;
  uint32_t gps_ribbon_count_ = 0;

  VkDescriptorSetLayout particle_tex_layout_ = VK_NULL_HANDLE;
  VkPipelineLayout particle_pipe_layout_ = VK_NULL_HANDLE;
  VkPipeline particle_alpha_pipe_ = VK_NULL_HANDLE;
  VkPipeline particle_add_pipe_ = VK_NULL_HANDLE;
  Renderer::Image particle_atlas_tex_;
  VkDescriptorSet particle_tex_set_ = VK_NULL_HANDLE;
  Renderer::Buffer particle_alpha_vb_;
  void* particle_alpha_mapped_ = nullptr;
  uint32_t particle_alpha_count_ = 0;
  Renderer::Buffer particle_add_vb_;
  void* particle_add_mapped_ = nullptr;
  uint32_t particle_add_count_ = 0;

  Renderer::Buffer world_frame_ubo_;
  void* world_frame_mapped_ = nullptr;
  Renderer::Buffer shadow_frame_ubo_[3];
  void* shadow_frame_mapped_[3] = {nullptr, nullptr, nullptr};
  Renderer::Buffer headlights_ubo_;
  void* headlights_ubo_mapped_ = nullptr;
  Renderer::Buffer car_instances_ssbo_;
  Renderer::Buffer sky_ubo_;
  void* sky_ubo_mapped_ = nullptr;

  VkDescriptorSet world_frame_set_ = VK_NULL_HANDLE;
  VkDescriptorSet shadow_frame_sets_[3] = {VK_NULL_HANDLE, VK_NULL_HANDLE, VK_NULL_HANDLE};
  VkDescriptorSet sky_set_ = VK_NULL_HANDLE;

  Renderer::Image dummy_white_;
  Renderer::Image dummy_black_;
  Renderer::Image dummy_normal_;
  Renderer::Image dummy_warm_emissive_;
  Renderer::Image headlight_cookie_;
  Renderer::Image env_cubemap_;
  bool has_xpr_cubemap_ = false;
  Renderer::Image sky_tex_[11];
  bool has_sky_assets_ = false;

  std::vector<WorldTexEntry> world_textures_;
  WorldTexEntry default_world_mat_;
  std::vector<WorldGpuChunk> world_chunks_;
  WorldGpuChunk crowd_chunk_;
  size_t crowd_spectators_ = 0;

  // Mediterranean Ocean water plane (32x32 grid spanning [-3500..+3500]m, FH2-04, FH2-13).
  WorldGpuChunk ocean_mesh_;
  Renderer::Image ocean_normal_a_;
  Renderer::Image ocean_normal_b_;
  VkDescriptorSet ocean_mat_set_ = VK_NULL_HANDLE;
  bool ocean_enabled_ = false;
  float ocean_sea_level_y_ = 0.0f;
  std::array<float, 3> ocean_deep_color_{0.03f, 0.24f, 0.40f};

  // Legacy car.vert / car.frag fallback sky & world + vehicles + 3D cockpit DigitalGauge quad + roadside props.
  GpuMesh sky_;
  GpuMesh world_fallback_;
  GpuMesh cockpit_gauge_quad_;
  GpuMesh board_xp_mesh_;
  GpuMesh board_ft_mesh_;
  GpuMesh banner_orange_mesh_;
  GpuMesh banner_cyan_mesh_;
  GpuMesh showcase_rival_mesh_;
  GpuMesh speed_trap_mesh_;
  GpuMesh checkpoint_pylon_mesh_;
  GpuMesh checkpoint_finish_bar_mesh_;
  bool show_cockpit_gauge_ = false;
  std::vector<GpuCarAsset> cars_;
  std::unordered_map<std::string, size_t> car_asset_cache_;
  std::vector<Vertex> cached_brake_verts_;
  std::vector<uint32_t> cached_brake_indices_;
  bool cached_brake_probed_ = false;
  bool cached_brake_real_ = false;

  // Per-frame state consumed inside record_shadows() & draw_scene().
  float view_proj_[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
  std::array<float, 3> eye_{0.0f, 2.0f, -5.0f};
  world::SkyLightingSample sky_sample_{};
  world::MaterialProfile mat_profile_{};
  world::TodState tod_state_{};
  bool has_tod_state_ = false;
  float real_time_sec_ = 0.0f;
  std::vector<GpuCarPose> frame_cars_;
  std::vector<BonusBoardPose> frame_boards_;
  std::vector<FestivalBannerGpuPose> frame_banners_;
  std::vector<SpeedTrapGpuPose> frame_speed_traps_;
  std::vector<CheckpointArchGpuPose> frame_checkpoints_;
  ShowcaseRivalGpuPose frame_showcase_rival_{};
  RegionalGradingParams regional_grading_{};
  RegionalGradingParams smooth_grading_{};
  float regional_blend_weight_ = 0.0f;
  bool smooth_grading_init_ = false;
  float last_grading_time_sec_ = -1.0f;
  world::ColorLut16 regional_base_lut_ = world::ColorLut16::identity();
  bool has_regional_base_lut_ = false;
  std::vector<uint8_t> disc_day_lut_;
  std::vector<uint8_t> disc_night_lut_;
  bool disc_luts_dirty_ = false;
  float last_lut_night_blend_ = -1.0f;
  std::vector<uint8_t> last_regional_lut_rgba_;
  RegionalGradingParams last_lut_grading_{};
  float last_lut_weight_ = -1.0f;
  float shadow_matrices_[3][16] = {};
  uint32_t active_cascades_ = 0;

  // Live GPU-resident Rearview Mirror RTT (FM3-16, ARCH-25): 512x128 offscreen pass -> NDC HUD quad.
  static constexpr uint32_t kMirrorWidth = 512;
  static constexpr uint32_t kMirrorHeight = 128;
  Renderer::Image mirror_resolved_;
  Renderer::Image mirror_msaa_color_;
  Renderer::Image mirror_depth_;
  VkSampler mirror_sampler_ = VK_NULL_HANDLE;
  Renderer::Buffer mirror_frame_ubo_;
  void* mirror_frame_mapped_ = nullptr;
  VkDescriptorSet mirror_frame_set_ = VK_NULL_HANDLE;
  Renderer::Buffer mirror_sky_ubo_;
  void* mirror_sky_mapped_ = nullptr;
  VkDescriptorSet mirror_sky_set_ = VK_NULL_HANDLE;
  Renderer::Buffer mirror_quad_vb_;
  void* mirror_quad_vb_mapped_ = nullptr;
  Renderer::Buffer mirror_quad_ib_;
  VkDescriptorSet mirror_quad_dset_ = VK_NULL_HANDLE;
  bool mirror_ready_ = false;
  bool mirror_enabled_ = false;
  bool mirror_rendered_this_frame_ = false;
  float mirror_vp_[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
  std::array<float, 3> mirror_eye_{0.0f, 1.5f, -2.0f};
  std::array<float, 4> mirror_ndc_rect_{-0.28125f, -0.96111f, 0.28125f, -0.71111f};
};

// Helper: builds column-major perspective * look_at matrices matching Renderer's Vulkan clip space.
void build_vulkan_camera_vp(const std::array<float, 3>& eye, const std::array<float, 3>& target, float fovy_deg,
                            float aspect, float near_z, float far_z, float out_vp[16]);
void build_vulkan_camera_vp_with_up(const std::array<float, 3>& eye, const std::array<float, 3>& target,
                                    const std::array<float, 3>& up_vec, float fovy_deg, float aspect, float near_z,
                                    float far_z, float out_vp[16]);
void build_rearview_mirror_camera(const drive::Vehicle& car, float aspect, float out_vp[16],
                                  std::array<float, 3>& out_eye);

}  // namespace carview
