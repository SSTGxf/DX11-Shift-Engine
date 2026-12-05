#include "multi_game_boot.h"

#include <SDL3/SDL.h>
#include <stb_image_write.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "audio/multi_title_audio.h"
#include "audio/video_decoder.h"
#include "cars/livery_compositor.h"
#include "drive/motorsport_sim.h"
#include "drive/surface_types.h"
#include "drive/vehicle.h"
#include "games/demo_arcade/demo_arcade_module.h"
#include "games/fh2/fh2_module.h"
#include "games/fh2/fh2_session.h"
#include "games/fh2/fh2_showcases.h"
#include "games/fm3/fm3_module.h"
#include "games/fm3/fm3_session.h"
#include "fm4_autovista.h"
#include "games/fm4/fm4_career.h"
#include "games/fm4/fm4_module.h"
#include "minimap_hud.h"
#include "multi_game_audio_host.h"
#include "multi_game_cameras.h"
#include "multi_game_controls.h"
#include "multi_game_gpu.h"
#include "multi_game_photo_mode.h"
#include "multi_game_replay_rewind.h"
#include "multi_game_shell.h"
#include "multi_game_showroom.h"
#include "race/race_director.h"
#include "race/racing_line_provider.h"
#include "renderer.h"
#include "rhi/rhi.h"
#include "shift/catalog/racing_catalog.h"
#include "shift/catalog/string_table_resolver.h"
#include "shift/vfs/vfs.h"
#include "telemetry_hud.h"
#include "ui.h"
#include "ui4_gpu_bridge.h"
#include "world/material_profile.h"
#include "world/sky_lighting.h"
#include "world/tod.h"
#include "world/vfx.h"
#include "world/world_backend.h"

namespace carview {
namespace {

namespace fs = std::filesystem;

std::string lower_ascii(std::string_view s) {
  std::string out(s);
  for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return out;
}

bool ends_with_ci(std::string_view s, std::string_view suffix) {
  if (s.size() < suffix.size()) return false;
  return lower_ascii(s.substr(s.size() - suffix.size())) == lower_ascii(suffix);
}

std::string format_out_png(const std::string& out_prefix, int shot_index, bool multi_shot) {
  if (!multi_shot) {
    return ends_with_ci(out_prefix, ".png") ? out_prefix : (out_prefix + ".png");
  }
  std::string stem = out_prefix;
  if (ends_with_ci(stem, ".png")) stem.resize(stem.size() - 4);
  char buf[32];
  std::snprintf(buf, sizeof(buf), "_%03d.png", shot_index);
  return stem + buf;
}

void populate_procedural_vfx_library(world::ParticleLibrary& lib) {
  // Soft tyre smoke plume (asphalt slip / burnouts)
  {
    world::ParticleEffectDef d{};
    d.name = "smoke";
    d.budget = 160;
    d.off_axis_var_deg = 22.0f;
    d.off_plane_var_deg = 22.0f;
    d.quantity = 28.0f;
    d.velocity = 1.6f;
    d.velocity_var = 0.45f;
    d.life = 1.35f;
    d.life_var = 0.30f;
    d.shader_kind = world::ParticleShaderKind::kSoft;
    d.size_x = 0.34f;
    d.size_y = 0.34f;
    d.size_var_x = 0.25f;
    d.size_var_y = 0.25f;
    d.grow_for_x = 0.85f;
    d.grow_for_y = 0.85f;
    d.max_size_x = 1.65f;
    d.max_size_y = 1.65f;
    d.spin_time = 2.6f;
    d.spin_time_var = 0.40f;
    d.spin_phase_var = 3.14159f;
    d.spin_alternate = true;
    d.motion_influence = 30.0f;
    d.motion_multiplier = 0.25f;
    d.gravity_strength = -1.8f;
    d.friction_strength = 0.85f;
    d.texture_name.clear();
    d.additive = false;
    d.rgb_start = {0.88f, 0.88f, 0.90f, 0.48f};
    d.rgb_mid = {0.82f, 0.83f, 0.86f, 0.34f};
    d.rgb_end = {0.72f, 0.74f, 0.78f, 0.0f};
    d.fade_in_to = 0.12f;
    d.fade_out_from = 0.48f;
    d.near_fade = 2.0f;
    lib.add_effect(std::move(d));
  }

  // Dust & smashable debris cloud
  {
    world::ParticleEffectDef d{};
    d.name = "dust1";
    d.budget = 140;
    d.off_axis_var_deg = 35.0f;
    d.off_plane_var_deg = 35.0f;
    d.quantity = 24.0f;
    d.velocity = 2.4f;
    d.velocity_var = 0.50f;
    d.life = 1.15f;
    d.life_var = 0.30f;
    d.shader_kind = world::ParticleShaderKind::kSoft;
    d.size_x = 0.38f;
    d.size_y = 0.38f;
    d.size_var_x = 0.30f;
    d.size_var_y = 0.30f;
    d.grow_for_x = 0.80f;
    d.grow_for_y = 0.80f;
    d.max_size_x = 1.75f;
    d.max_size_y = 1.75f;
    d.spin_time = 2.2f;
    d.spin_time_var = 0.40f;
    d.spin_phase_var = 3.14159f;
    d.spin_alternate = true;
    d.motion_influence = 35.0f;
    d.motion_multiplier = 0.30f;
    d.gravity_strength = 18.0f;
    d.friction_strength = 0.90f;
    d.texture_name.clear();
    d.additive = false;
    d.rgb_start = {0.84f, 0.74f, 0.56f, 0.58f};
    d.rgb_mid = {0.76f, 0.66f, 0.50f, 0.40f};
    d.rgb_end = {0.62f, 0.54f, 0.42f, 0.0f};
    d.fade_in_to = 0.10f;
    d.fade_out_from = 0.50f;
    d.near_fade = 2.0f;
    lib.add_effect(std::move(d));
  }

  // Continuous scrape / contact sparks
  {
    world::ParticleEffectDef d{};
    d.name = "sparks1";
    d.budget = 140;
    d.off_axis_var_deg = 42.0f;
    d.off_plane_var_deg = 42.0f;
    d.quantity = 30.0f;
    d.velocity = 7.2f;
    d.velocity_var = 0.45f;
    d.life = 0.42f;
    d.life_var = 0.35f;
    d.shader_kind = world::ParticleShaderKind::kDefault;
    d.size_x = 0.045f;
    d.size_y = 0.24f;
    d.size_var_x = 0.30f;
    d.size_var_y = 0.35f;
    d.grow_for_x = 0.0f;
    d.grow_for_y = 0.0f;
    d.max_size_x = 0.055f;
    d.max_size_y = 0.28f;
    d.motion_influence = 50.0f;
    d.motion_multiplier = 0.45f;
    d.gravity_strength = 260.0f;
    d.friction_strength = 0.20f;
    d.velocity_quad = true;
    d.texture_name.clear();
    d.additive = true;
    d.rgb_start = {1.0f, 0.94f, 0.68f, 1.0f};
    d.rgb_mid = {1.0f, 0.62f, 0.16f, 0.85f};
    d.rgb_end = {0.90f, 0.22f, 0.04f, 0.0f};
    d.fade_in_to = 0.04f;
    d.fade_out_from = 0.45f;
    lib.add_effect(std::move(d));
  }

  // High-energy collision / smash sparks
  {
    world::ParticleEffectDef d{};
    d.name = "sparkscollision";
    d.budget = 160;
    d.off_axis_var_deg = 55.0f;
    d.off_plane_var_deg = 55.0f;
    d.quantity = 36.0f;
    d.velocity = 8.8f;
    d.velocity_var = 0.45f;
    d.life = 0.50f;
    d.life_var = 0.35f;
    d.shader_kind = world::ParticleShaderKind::kDefault;
    d.size_x = 0.055f;
    d.size_y = 0.30f;
    d.size_var_x = 0.30f;
    d.size_var_y = 0.35f;
    d.grow_for_x = 0.0f;
    d.grow_for_y = 0.0f;
    d.max_size_x = 0.065f;
    d.max_size_y = 0.34f;
    d.motion_influence = 45.0f;
    d.motion_multiplier = 0.40f;
    d.gravity_strength = 285.0f;
    d.friction_strength = 0.18f;
    d.velocity_quad = true;
    d.texture_name.clear();
    d.additive = true;
    d.rgb_start = {1.0f, 0.98f, 0.82f, 1.0f};
    d.rgb_mid = {1.0f, 0.68f, 0.22f, 0.90f};
    d.rgb_end = {0.92f, 0.25f, 0.05f, 0.0f};
    d.fade_in_to = 0.04f;
    d.fade_out_from = 0.42f;
    lib.add_effect(std::move(d));
  }

  // Collision impact smoke puff
  {
    world::ParticleEffectDef d{};
    d.name = "smokecollision";
    d.budget = 100;
    d.off_axis_var_deg = 38.0f;
    d.off_plane_var_deg = 38.0f;
    d.quantity = 18.0f;
    d.velocity = 2.6f;
    d.velocity_var = 0.45f;
    d.life = 1.05f;
    d.life_var = 0.28f;
    d.shader_kind = world::ParticleShaderKind::kSoft;
    d.size_x = 0.42f;
    d.size_y = 0.42f;
    d.size_var_x = 0.30f;
    d.size_var_y = 0.30f;
    d.grow_for_x = 0.75f;
    d.grow_for_y = 0.75f;
    d.max_size_x = 1.80f;
    d.max_size_y = 1.80f;
    d.spin_time = 2.4f;
    d.spin_time_var = 0.40f;
    d.spin_phase_var = 3.14159f;
    d.spin_alternate = true;
    d.motion_influence = 35.0f;
    d.motion_multiplier = 0.30f;
    d.gravity_strength = -1.2f;
    d.friction_strength = 0.95f;
    d.texture_name.clear();
    d.additive = false;
    d.rgb_start = {0.42f, 0.42f, 0.44f, 0.56f};
    d.rgb_mid = {0.36f, 0.36f, 0.38f, 0.36f};
    d.rgb_end = {0.28f, 0.28f, 0.30f, 0.0f};
    d.fade_in_to = 0.08f;
    d.fade_out_from = 0.45f;
    d.near_fade = 2.0f;
    lib.add_effect(std::move(d));
  }

  // Exhaust backfire flame pop
  {
    world::ParticleEffectDef d{};
    d.name = "backfire";
    d.budget = 64;
    d.off_axis_var_deg = 12.0f;
    d.off_plane_var_deg = 12.0f;
    d.quantity = 16.0f;
    d.velocity = 5.0f;
    d.velocity_var = 0.30f;
    d.life = 0.14f;
    d.life_var = 0.25f;
    d.shader_kind = world::ParticleShaderKind::kSoft;
    d.size_x = 0.14f;
    d.size_y = 0.32f;
    d.size_var_x = 0.20f;
    d.size_var_y = 0.25f;
    d.grow_for_x = 0.35f;
    d.grow_for_y = 0.35f;
    d.max_size_x = 0.22f;
    d.max_size_y = 0.44f;
    d.motion_influence = 85.0f;
    d.motion_multiplier = 0.85f;
    d.gravity_strength = 0.0f;
    d.friction_strength = 0.40f;
    d.velocity_quad = true;
    d.texture_name.clear();
    d.additive = true;
    d.rgb_start = {0.65f, 0.84f, 1.0f, 0.95f};
    d.rgb_mid = {1.0f, 0.56f, 0.12f, 0.85f};
    d.rgb_end = {0.85f, 0.18f, 0.02f, 0.0f};
    d.fade_in_to = 0.10f;
    d.fade_out_from = 0.40f;
    lib.add_effect(std::move(d));
  }
}

GpuCarPose make_gpu_car_pose(const drive::Vehicle& vehicle, const std::array<float, 3>& paint, size_t asset_index) {
  GpuCarPose pose{};
  pose.position = vehicle.position();
  pose.orientation = vehicle.orientation();
  pose.paint = paint;
  pose.asset_index = asset_index;
  const auto& wheels = vehicle.wheels();
  const auto& radii = vehicle.params().tyre_radius;
  for (size_t i = 0; i < 4; ++i) {
    pose.wheels[i].local_centre = {float(wheels[i].centre.x), float(wheels[i].centre.y), float(wheels[i].centre.z)};
    pose.wheels[i].steer_rad = float(wheels[i].steer);
    pose.wheels[i].spin_rad = float(wheels[i].spin);
    pose.wheels[i].radius = float(radii[i]);
    pose.wheels[i].right_side = (i == 1 || i == 3);
  }
  return pose;
}

void build_chase_camera(const drive::Vehicle& vehicle, uint32_t fb_w, uint32_t fb_h, float out_vp[16],
                        std::array<float, 3>& out_eye) {
  const drive::Vec3 pos = vehicle.position();
  const drive::Vec3 fwd = drive::rotate(vehicle.orientation(), {0.0, 0.0, 1.0});
  const drive::Vec3 right = drive::rotate(vehicle.orientation(), {1.0, 0.0, 0.0});
  out_eye = {
      float(pos.x - fwd.x * 6.2 + right.x * 1.45),
      float(pos.y + 2.35),
      float(pos.z - fwd.z * 6.2 + right.z * 1.45),
  };
  const std::array<float, 3> target{
      float(pos.x + fwd.x * 4.2),
      float(pos.y + 0.90),
      float(pos.z + fwd.z * 4.2),
  };
  const float aspect = fb_h > 0 ? float(fb_w) / float(fb_h) : (16.0f / 9.0f);
  build_vulkan_camera_vp(out_eye, target, 52.0f, aspect, 0.25f, 4500.0f, out_vp);
}

struct CameraProjParams {
  float near_z = 0.25f;
  float far_z = 4500.0f;
  float proj00 = 1.0f;
  float proj11 = -1.0f;
};

CameraProjParams compute_vulkan_proj_params(float fovy_deg, float aspect, float near_z, float far_z) {
  constexpr float kPi = 3.14159265358979323846f;
  const float safe_fov = std::clamp(fovy_deg, 10.0f, 150.0f);
  const float f = 1.0f / std::tan(safe_fov * (kPi / 180.0f) * 0.5f);
  CameraProjParams p{};
  p.near_z = std::max(near_z, 0.01f);
  p.far_z = std::max(far_z, p.near_z + 1.0f);
  p.proj00 = f / std::max(aspect, 0.25f);
  p.proj11 = -f;  // Vulkan Y-down NDC (matches build_vulkan_camera_vp_with_up)
  return p;
}

CameraProjParams extract_vulkan_proj_params(const float vp[16], float near_z, float far_z) {
  CameraProjParams p{};
  p.near_z = std::max(near_z, 0.01f);
  p.far_z = std::max(far_z, p.near_z + 1.0f);
  const float sx = std::sqrt(vp[0] * vp[0] + vp[4] * vp[4] + vp[8] * vp[8]);
  const float sy = std::sqrt(vp[1] * vp[1] + vp[5] * vp[5] + vp[9] * vp[9]);
  p.proj00 = (std::isfinite(sx) && sx > 1e-4f) ? sx : 1.0f;
  p.proj11 = (std::isfinite(sy) && sy > 1e-4f) ? -sy : -1.0f;
  return p;
}

const char* ssao_quality_label(modern::SsaoQuality q) {
  switch (q) {
    case modern::SsaoQuality::kLow: return "low";
    case modern::SsaoQuality::kMedium: return "medium";
    case modern::SsaoQuality::kHigh: return "high";
    case modern::SsaoQuality::kUltra: return "ultra";
    default: return "off";
  }
}

const char* aa_mode_label(modern::AaMode m) {
  switch (m) {
    case modern::AaMode::kFxaaWorld: return "fxaa-world";
    case modern::AaMode::kFxaaAll: return "fxaa-all";
    default: return "off";
  }
}

bool has_non_identity_lut(const world::ColorLut16& lut) {
  static const world::ColorLut16 kIdentity = world::ColorLut16::identity();
  return lut.rgba != kIdentity.rgba;
}

bool try_load_track_lut_from_vfs(const shift::vfs::VirtualFileSystem& vfs, const world::WorldManifest& manifest,
                                 world::ColorLut16& out_lut) {
  const std::string world_lo = lower_ascii(manifest.world_name);
  const std::string ribbon_lo = lower_ascii(manifest.ribbon_name);
  std::vector<std::string> candidates;
  if (!world_lo.empty()) {
    candidates.push_back("media/tracks/" + world_lo + "/colorgradinglookup.dds");
    if (!ribbon_lo.empty()) {
      candidates.push_back("media/tracks/" + world_lo + "/" + ribbon_lo + "/colorgradinglookup.dds");
    }
    if (ribbon_lo != "ribbon_00") {
      candidates.push_back("media/tracks/" + world_lo + "/ribbon_00/colorgradinglookup.dds");
    }
  }
  candidates.push_back("media/tracks/colorgradinglookup.dds");

  std::vector<uint8_t> dds_bytes;
  for (const std::string& vp : candidates) {
    if (vfs.read_file(vp, dds_bytes, nullptr)) {
      world::ColorLut16 parsed{};
      if (parsed.load_dds(dds_bytes, nullptr) && has_non_identity_lut(parsed)) {
        out_lut = parsed;
        return true;
      }
    }
  }
  return false;
}

void populate_sun_post_projection(PostSettings& ps, const std::array<float, 3>& sun_dir_raw, const float vp[16],
                                  const CameraProjParams& cam_proj, bool suppress_sun_body) {
  const float sx = sun_dir_raw[0], sy = sun_dir_raw[1], sz = sun_dir_raw[2];
  const float slen = std::sqrt(sx * sx + sy * sy + sz * sz);
  if (!(slen > 1e-4f)) {
    ps.sun_elev_vis = 0.0f;
    ps.sun_visibility = 0.0f;
    return;
  }
  const float dx = sx / slen, dy = sy / slen, dz = sz / slen;
  const float elev_fade = suppress_sun_body ? 0.0f : std::clamp((dy + 0.02f) / 0.10f, 0.0f, 1.0f);

  // Reconstruct unit view-space sun direction from clip = P * (V * dir) with w = 0.
  const float cdx = vp[0] * dx + vp[4] * dy + vp[8] * dz;
  const float cdy = vp[1] * dx + vp[5] * dy + vp[9] * dz;
  const float cdw = vp[3] * dx + vp[7] * dy + vp[11] * dz;
  const float p00 = std::fabs(cam_proj.proj00) > 1e-4f ? cam_proj.proj00 : 1.0f;
  const float p11 = std::fabs(cam_proj.proj11) > 1e-4f ? cam_proj.proj11 : -1.0f;
  const float svx = cdx / p00;
  const float svy = cdy / p11;
  const float svz = -cdw;
  const float svlen = std::sqrt(svx * svx + svy * svy + svz * svz);
  if (svlen > 1e-5f) {
    ps.sun_view_dir[0] = svx / svlen;
    ps.sun_view_dir[1] = svy / svlen;
    ps.sun_view_dir[2] = svz / svlen;
  }
  ps.sun_elev_vis = elev_fade;

  if (cdw > 1e-4f && elev_fade > 0.001f) {
    const float nx = cdx / cdw;
    const float ny = cdy / cdw;
    ps.sun_screen_uv[0] = nx * 0.5f + 0.5f;
    ps.sun_screen_uv[1] = ny * 0.5f + 0.5f;
    const float off = std::max(std::fabs(nx) - 0.85f, std::fabs(ny) - 0.85f);
    const float edge_fade = std::clamp(1.0f - std::max(off, 0.0f) / 0.70f, 0.0f, 1.0f);
    ps.sun_visibility = elev_fade * edge_fade;
  } else {
    ps.sun_visibility = 0.0f;
  }
}

PostSettings build_multi_game_post_settings(const DriveConfig& cfg, bool has_tod, const world::TodSystem& tod_system,
                                            const world::TodState& tod_state,
                                            const world::PostZoneBlender& zone_blender,
                                            const world::CircuitTrackLighting& track_lighting,
                                            const world::SkyLightingSample& sky_sample, bool is_night_preset,
                                            bool showroom_mode, bool has_lut, bool is_cockpit, const float vp[16],
                                            const CameraProjParams& cam_proj, float dt_sec, float elapsed_sec) {
  (void)track_lighting;
  PostSettings ps{};
  ps.enabled = cfg.post_on;
  ps.bloom = (cfg.bloom_flag != 0);
  ps.near_plane = cam_proj.near_z;
  ps.time_sec = elapsed_sec;
  ps.lut_enabled = has_lut;
  ps.lens_flare = false;
  ps.lens_flare_strength = 0.0f;

  if (has_tod) {
    const auto& pcfg = tod_system.post_config;
    const float dn = std::clamp(tod_state.day_night_post, 0.0f, 1.0f);
    for (int k = 0; k < 6; ++k) {
      ps.hable[k] = pcfg.hable_day[k] + dn * (pcfg.hable_night[k] - pcfg.hable_day[k]);
    }
    const float wd = std::max(pcfg.white_day, 0.1f);
    const float wn = std::max(pcfg.white_night, 0.1f);
    ps.white = wd + dn * (wn - wd);

    const auto& bt = zone_blender.bloom;
    const auto& cs = zone_blender.color;
    const auto& vt = zone_blender.vig_top;
    const auto& vb = zone_blender.vig_bottom;

    ps.desaturate = std::clamp(cs.desat_amount * tod_state.desat_amount_mult, 0.0f, 1.5f);
    for (int k = 0; k < 3; ++k) {
      ps.luminance[k] = cs.desat_luminosity[k] * tod_state.desat_luminosity_mult[k];
      ps.balance[k] = cs.desat_post_mod[k] * tod_state.desat_post_mod_mult[k];
    }
    ps.contrast = std::clamp((1.0f + cs.contrast) * tod_state.contrast_mult, 0.5f, 1.8f);
    ps.brightness = std::clamp(cs.brightness, -0.35f, 0.35f);

    ps.bloom_cutoff = std::max(0.05f, bt.cutoff * tod_state.bloom_cutoff_mult);
    ps.bloom_scale = std::max(0.0f, bt.scale * tod_state.bloom_scale_mult);
    ps.bloom_persist = std::clamp(bt.persist * tod_state.bloom_persist_mult, 0.0f, 0.35f);
    ps.bloom_lower_grad = std::max(0.0f, bt.lower_grad * tod_state.bloom_lower_grad_mult);
    ps.bloom_upper_grad = std::max(0.05f, bt.upper_grad * tod_state.bloom_upper_grad_mult);
    for (int k = 0; k < 5; ++k) ps.bloom_weights[k] = bt.weights[k];

    ps.vignette_amount = std::clamp(tod_state.vignette_amount, 0.0f, 1.0f);
    ps.paired_vignette = !tod_system.zones.vignette_templates.empty() && !cfg.low_preset;
    constexpr float kDegToRad = 3.14159265358979323846f / 180.0f;
    const float vt_span = std::clamp(vt.max_intensity - vt.min_intensity, 0.0f, 1.0f);
    const float vb_span = std::clamp(vb.max_intensity - vb.min_intensity, 0.0f, 1.0f);
    ps.vig_top_opacity = std::clamp(vt.color[3], 0.0f, 1.0f) * vt_span;
    ps.vig_top_center[0] = 0.5f + vt.pos_x * 0.5f;
    ps.vig_top_center[1] = 0.5f - vt.pos_y * 0.5f;
    ps.vig_top_radius[0] = std::max(vt.scale_x, 0.005f);
    ps.vig_top_radius[1] = std::max(vt.scale_y, 0.005f);
    ps.vig_top_rot = vt.angle_deg * kDegToRad;
    ps.vig_top_feather = std::clamp(vt.power, 0.25f, 8.0f);
    ps.vig_bot_opacity = std::clamp(vb.color[3], 0.0f, 1.0f) * vb_span;
    ps.vig_bot_center[0] = 0.5f + vb.pos_x * 0.5f;
    ps.vig_bot_center[1] = 0.5f - vb.pos_y * 0.5f;
    ps.vig_bot_radius[0] = std::max(vb.scale_x, 0.005f);
    ps.vig_bot_radius[1] = std::max(vb.scale_y, 0.005f);
    ps.vig_bot_rot = vb.angle_deg * kDegToRad;
    ps.vig_bot_feather = std::clamp(vb.power, 0.25f, 8.0f);

    const float lr_int = std::clamp(tod_state.light_rays_intensity, 0.0f, 1.5f);
    const float lr_w = std::clamp(lr_int, 0.0f, 1.0f);
    const float sc_dist_rays =
        std::clamp((3500.0f - tod_state.fog_sun_scatter_start) / std::max(tod_state.fog_sun_scatter_rampup, 1.0f),
                   0.15f, 1.0f);
    for (int k = 0; k < 3; ++k) {
      ps.vig_top_color[k] = vt.color[k];
      ps.vig_bot_color[k] = vb.color[k];
      const float fog_sc =
          tod_state.fog_color[k] + (tod_state.fog_sun_scatter_color[k] - tod_state.fog_color[k]) * sc_dist_rays;
      const float base_scatter = fog_sc * 1.45f + tod_state.sun_color[k] * 0.45f;
      ps.sun_scatter_color[k] =
          std::clamp(base_scatter * (1.0f - lr_w) + tod_state.light_rays_color[k] * lr_w, 0.05f, 2.0f);
    }

    populate_sun_post_projection(ps, tod_state.sun_dir, vp, cam_proj, tod_state.is_moon);
    ps.god_rays = !cfg.low_preset && (lr_int > 0.01f);
    ps.god_ray_strength = 0.48f * lr_int;

    if (cfg.exposure_given > 0.0) {
      ps.auto_exposure = false;
      ps.exposure = float(cfg.exposure_given);
    } else {
      ps.auto_exposure = true;
      const float* keys = is_cockpit ? pcfg.cockpit_keys : pcfg.exterior_keys;
      const float* evs = is_cockpit ? pcfg.cockpit_ev : pcfg.exterior_ev;
      const float ev_min = std::min(pcfg.exposure_min, pcfg.exposure_max);
      const float ev_max = std::max(pcfg.exposure_min, pcfg.exposure_max);
      ps.exposure = std::clamp(pcfg.filmic_exposure + cs.exposure_bias, ev_min, ev_max);
      for (int k = 0; k < 4; ++k) {
        ps.exp_keys[k] = keys[k];
        ps.exp_ev[k] = std::clamp(evs[k] + ps.exposure, ev_min, ev_max) - ps.exposure;
      }
      const float tau = std::max(pcfg.tonemap_delay * 10.0f, 0.05f);
      ps.adapt_alpha = cfg.headless
                           ? 1.0f
                           : (dt_sec <= 0.0f ? 0.0f : float(1.0 - std::exp(-double(dt_sec) / double(tau))));
    }
    return ps;
  }

  // Crisp Motorsport HDR calibration for FM3 / FM4 / Showroom / Third-Party tracks.
  ps.hable[0] = 0.700001f;
  ps.hable[1] = 0.038f;
  ps.hable[2] = 0.634f;
  ps.hable[3] = 0.220001f;
  ps.hable[4] = 0.003f;
  ps.hable[5] = 0.107f;
  ps.white = 1.0f;
  ps.auto_exposure = false;
  ps.exposure = (cfg.exposure_given > 0.0) ? float(cfg.exposure_given)
                                           : (0.42f * std::clamp(sky_sample.exposure, 0.75f, 1.35f));
  ps.bloom_cutoff = 1.15f;
  ps.bloom_scale = 0.55f;
  ps.bloom_persist = 0.001f;
  ps.bloom_lower_grad = 1.0f;
  ps.bloom_upper_grad = 1.0f;
  ps.bloom_weights[0] = 0.30f;
  ps.bloom_weights[1] = 0.40f;
  ps.bloom_weights[2] = 0.48f;
  ps.bloom_weights[3] = 0.60f;
  ps.bloom_weights[4] = 0.66f;
  ps.desaturate = 0.94f;
  ps.contrast = 1.04f;
  ps.brightness = 0.0f;
  ps.balance[0] = 1.0f;
  ps.balance[1] = 1.0f;
  ps.balance[2] = 1.0f;
  ps.vignette_amount = 0.08f;
  ps.paired_vignette = !cfg.low_preset;
  ps.vig_top_color[0] = ps.vig_top_color[1] = ps.vig_top_color[2] = 0.0f;
  ps.vig_top_opacity = 1.0f;
  ps.vig_top_center[0] = 0.5f;
  ps.vig_top_center[1] = 0.5f;
  ps.vig_top_radius[0] = 1.35f;
  ps.vig_top_radius[1] = 1.35f;
  ps.vig_top_rot = 0.0f;
  ps.vig_top_feather = 2.0f;
  ps.vig_bot_color[0] = ps.vig_bot_color[1] = ps.vig_bot_color[2] = 0.0f;
  ps.vig_bot_opacity = 1.0f;
  ps.vig_bot_center[0] = 0.5f;
  ps.vig_bot_center[1] = 0.5f;
  ps.vig_bot_radius[0] = 1.35f;
  ps.vig_bot_radius[1] = 1.35f;
  ps.vig_bot_rot = 0.0f;
  ps.vig_bot_feather = 2.0f;

  populate_sun_post_projection(ps, sky_sample.sun_direction, vp, cam_proj, is_night_preset);
  const bool low_sun = !showroom_mode && !cfg.low_preset && !is_night_preset &&
                       sky_sample.sun_direction[1] > 0.02f && sky_sample.sun_direction[1] < 0.38f;
  ps.god_rays = low_sun;
  ps.god_ray_strength = low_sun ? 0.26f : 0.0f;
  for (int k = 0; k < 3; ++k) {
    ps.sun_scatter_color[k] = std::clamp(sky_sample.sun_rgb[size_t(k)], 0.1f, 2.0f);
  }
  return ps;
}

DriveCameraMode parse_camera_mode_arg(std::string_view s) {
  const std::string lo = lower_ascii(s);
  if (lo == "far" || lo == "farchase" || lo == "far_chase") return DriveCameraMode::kFarChase;
  if (lo == "hood" || lo == "bonnet") return DriveCameraMode::kHood;
  if (lo == "bumper") return DriveCameraMode::kBumper;
  if (lo == "cockpit" || lo == "interior" || lo == "dash") return DriveCameraMode::kCockpit;
  if (lo == "orbit" || lo == "free") return DriveCameraMode::kOrbit;
  return DriveCameraMode::kChase;
}

struct HudModeOverlay {
  bool hide_all_hud = false;
  bool show_mirror = false;
  bool show_banner = false;
  bool banner_top_right = false;
  bool abs_active = false;
  bool tcs_active = false;
  std::string banner_title;
  std::string banner_detail;
  float banner_progress = -1.0f;  // [0..1] draws progress bar when >= 0
  uint32_t banner_accent = 0;
  std::string assist_badge;
};

// Computes the exact logical 720p rect & Vulkan NDC rect for the top-center 4:1 Rearview Mirror RTT.
// Guarantees pixel-accurate bezel alignment at both 1280x720 and 2560x1440 HiDPI on any aspect ratio.
void compute_mirror_layout(uint32_t fb_w, uint32_t fb_h, float& out_x0, float& out_y0, float& out_x1, float& out_y1,
                           std::array<float, 4>& out_ndc) {
  const float ui_scale = std::clamp(float(fb_h) / 720.0f, 1.0f, 3.0f);
  const float vw = float(std::max<uint32_t>(fb_w, 1u)) / ui_scale;
  const float vh = float(std::max<uint32_t>(fb_h, 1u)) / ui_scale;
  const float mw = std::clamp(vw * 0.265f, 280.0f, 352.0f);
  const float mh = mw * 0.25f;  // exact 4:1 aspect matching 512x128 RTT
  out_x0 = 0.5f * (vw - mw);
  out_y0 = 14.0f;
  out_x1 = out_x0 + mw;
  out_y1 = out_y0 + mh;
  out_ndc = {
      (out_x0 / vw) * 2.0f - 1.0f,
      (out_y0 / vh) * 2.0f - 1.0f,
      (out_x1 / vw) * 2.0f - 1.0f,
      (out_y1 / vh) * 2.0f - 1.0f,
  };
}

std::string fit_hud_text(std::string_view text, const ui::TextStyle& st, float max_w) {
  std::string s(text);
  if (s.empty() || max_w <= 12.0f || ui::List::measure(s, st) <= max_w) return s;
  while (s.size() > 3 && ui::List::measure(s + "...", st) > max_w) {
    s.pop_back();
  }
  return s + "...";
}

PhotoFilterPreset parse_photo_preset_arg(std::string_view s) {
  const std::string lo = lower_ascii(s);
  if (lo == "natural") return PhotoFilterPreset::kNatural;
  if (lo == "warm" || lo == "golden" || lo == "goldenwarm") return PhotoFilterPreset::kGoldenWarm;
  if (lo == "noir" || lo == "sepia" || lo == "noirsepia") return PhotoFilterPreset::kNoirSepia;
  if (lo == "contrast" || lo == "highcontrast") return PhotoFilterPreset::kHighContrast;
  return PhotoFilterPreset::kMotorsportEditorial;
}

SuggestedLineMode parse_braking_line_arg(std::string_view s) {
  const std::string lo = lower_ascii(s);
  if (lo == "full" || lo == "on" || lo == "all") return SuggestedLineMode::kFull;
  if (lo == "braking" || lo == "brake" || lo == "brakingonly") return SuggestedLineMode::kBrakingOnly;
  return SuggestedLineMode::kOff;
}

void build_gpu_hud(Renderer& renderer, Ui4GpuBridge& ui_bridge, DigitalGaugeRttHost& gauge_host,
                   MultiGameUi4Host* ui4_host, const shift::ui::UiViewModel& ui_vm, float dt_seconds,
                   const drive::Vehicle& vehicle, const drive::ConsumablesState& consumables,
                   const race::RacerProgress* player_prog, const race::IRacingLineProvider* minimap_line,
                   std::span<const MinimapCarMarker> minimap_cars, size_t total_cars, TelemetryPage tel_page,
                   bool is_fh2, std::string_view active_hub, std::string_view badge, std::string_view car_media,
                   std::string_view track_label, std::string_view gpu_label, std::string_view cam_label,
                   std::string_view radio_label, std::string_view vo_subtitle, std::string_view career_status,
                   const HudModeOverlay& mode_overlay, uint32_t fb_w, uint32_t fb_h, bool metric_units,
                   ui::List& out_ui) {
  out_ui.clear();
  if (mode_overlay.hide_all_hud) {
    return;
  }
  const MultiGameUiScreen active_screen = ui4_host ? ui4_host->active_screen() : MultiGameUiScreen::kHud;
  if (active_screen != MultiGameUiScreen::kHud && ui4_host != nullptr) {
    bool ui4_rendered = ui4_host->render_active(&renderer, ui_bridge, ui_vm, dt_seconds, fb_w, fb_h, out_ui);
    if (!ui4_rendered && is_fh2 && active_screen == MultiGameUiScreen::kMapOrSeason) {
      const drive::Vec3 p = vehicle.position();
      ui4_rendered = ui4_host->render_fh2_world_map(&renderer, ui_bridge, active_hub, float(p.x), float(p.z), ui_vm,
                                                    fb_w, fb_h, out_ui);
    }
    if (ui4_rendered) {
      return;
    }
  }

  const bool is_fm3 = (badge == "FM3");
  const bool is_fm4 = (badge == "FM4");
  const bool is_arcade = (badge == "ARC");
  const uint32_t accent = is_fm4      ? ui::rgba(198, 28, 42, 255)
                          : is_fm3    ? ui::rgba(220, 44, 40, 255)
                          : is_arcade ? ui::rgba(44, 206, 252, 255)
                                      : ui::rgba(246, 152, 24, 255);

  // Scale native HUD uniformly from logical 720p coordinates to physical pixels (clean on macOS 2x Retina & 4K).
  const float ui_scale = std::clamp(float(fb_h) / 720.0f, 1.0f, 3.0f);
  const float vw = float(fb_w) / ui_scale;
  const float vh = float(fb_h) / ui_scale;
  const size_t hud_start_idx = out_ui.items().size();

  // Top-left crisp title/track/GPU pill (dynamically sized and clamped away from top-center Rearview Mirror).
  const float pad = 14.0f;
  float mirror_x0 = 0.0f, mirror_y0 = 0.0f, mirror_x1 = 0.0f, mirror_y1 = 0.0f;
  std::array<float, 4> mirror_ndc{};
  if (mode_overlay.show_mirror) {
    compute_mirror_layout(fb_w, fb_h, mirror_x0, mirror_y0, mirror_x1, mirror_y1, mirror_ndc);
  }

  char line1_raw[192];
  if (mode_overlay.show_mirror) {
    std::snprintf(line1_raw, sizeof(line1_raw), "%.*s | %.*s | %.*s", int(badge.size()), badge.data(),
                  int(car_media.size()), car_media.data(), int(track_label.size()), track_label.data());
  } else {
    std::snprintf(line1_raw, sizeof(line1_raw), "%.*s  -  %.*s  -  %.*s", int(badge.size()), badge.data(),
                  int(car_media.size()), car_media.data(), int(track_label.size()), track_label.data());
  }
  ui::TextStyle st1{};
  st1.font = ui::Font::kE;
  st1.size = 13.0f;
  st1.color = ui::rgba(246, 248, 252, 255);

  int grounded = 0;
  for (const auto& w : vehicle.wheels()) {
    if (w.contact) ++grounded;
  }
  char line2_raw[200];
  if (mode_overlay.show_mirror) {
    std::snprintf(line2_raw, sizeof(line2_raw), "%.*s | %.*s | WHEELS %d/4", int(gpu_label.size()),
                  gpu_label.data(), int(cam_label.size()), cam_label.data(), grounded);
  } else {
    std::snprintf(line2_raw, sizeof(line2_raw), "GPU: %.*s  -  CAM: %.*s  -  WHEELS %d/4", int(gpu_label.size()),
                  gpu_label.data(), int(cam_label.size()), cam_label.data(), grounded);
  }
  ui::TextStyle st2{};
  st2.font = ui::Font::kB;
  st2.size = 10.0f;
  st2.color = ui::rgba(162, 180, 202, 235);

  float max_pill_w = std::max(300.0f, vw - 2.0f * pad - ((player_prog && total_cars > 1) ? 236.0f : 0.0f));
  if (mode_overlay.show_mirror) {
    max_pill_w = std::min(max_pill_w, std::max(280.0f, mirror_x0 - pad - 14.0f));
  }
  const float inner_w = max_pill_w - 24.0f;
  while (st1.size > 8.6f && ui::List::measure(line1_raw, st1) > inner_w) st1.size -= 0.7f;
  while (st2.size > 7.6f && ui::List::measure(line2_raw, st2) > inner_w) st2.size -= 0.5f;
  const std::string line1 = fit_hud_text(line1_raw, st1, inner_w);
  const std::string line2 = fit_hud_text(line2_raw, st2, inner_w);
  const float needed_w = std::max(ui::List::measure(line1, st1), ui::List::measure(line2, st2)) + 28.0f;
  const float pill_w = std::clamp(needed_w, std::min(360.0f, max_pill_w), max_pill_w);
  const float pill_h = 46.0f;
  out_ui.shadow(pad, pad, pad + pill_w, pad + pill_h, ui::rgba(0, 0, 0, 120), 6.0f, 10.0f);
  out_ui.rect(pad, pad, pad + pill_w, pad + pill_h, ui::rgba(14, 18, 25, 218), 6.0f);
  out_ui.rect(pad, pad, pad + 5.0f, pad + pill_h, accent, 2.0f);
  out_ui.text(pad + 14.0f, pad + 8.0f + 0.5f * (13.0f - st1.size), line1, st1);
  out_ui.text(pad + 14.0f, pad + 26.5f + 0.5f * (10.0f - st2.size), line2, st2);

  // Career strip under top-left pill when active (also clamped cleanly left of Rearview Mirror).
  if (!career_status.empty()) {
    float max_cw = std::min(740.0f, vw - 2.0f * pad - ((player_prog && total_cars > 1) ? 236.0f : 0.0f));
    if (mode_overlay.show_mirror) {
      max_cw = std::min(max_cw, std::max(280.0f, mirror_x0 - pad - 14.0f));
    }
    ui::TextStyle cst{};
    cst.font = ui::Font::kD;
    cst.size = 9.5f;
    cst.color = ui::rgba(226, 236, 248, 240);
    while (cst.size > 7.4f && ui::List::measure(career_status, cst) > max_cw - 20.0f) cst.size -= 0.4f;
    const std::string ctext = fit_hud_text(career_status, cst, max_cw - 20.0f);
    const float cw = std::clamp(ui::List::measure(ctext, cst) + 24.0f, std::min(260.0f, max_cw), max_cw);
    const float cy = pad + pill_h + 6.0f;
    const float ch = 24.0f;
    out_ui.rect(pad, cy, pad + cw, cy + ch, ui::rgba(14, 18, 25, 198), 5.0f);
    out_ui.rect(pad, cy, pad + 4.0f, cy + ch, accent, 2.0f);
    out_ui.text(pad + 12.0f, cy + 5.5f + 0.5f * (9.5f - cst.size), ctext, cst);
  }

  // Top-center Rearview Mirror chrome/carbon bezel frame around live GPU RTT strip (FM3-16 / ARCH-25).
  // Hollow frame only (never fills interior) so the live GPU-rendered rear scene shines through cleanly.
  if (mode_overlay.show_mirror) {
    out_ui.frame(mirror_x0 - 3.0f, mirror_y0 - 3.0f, mirror_x1 + 3.0f, mirror_y1 + 3.0f,
                 ui::rgba(14, 18, 24, 235), 4.0f, 6.0f);
    out_ui.frame(mirror_x0 - 1.0f, mirror_y0 - 1.0f, mirror_x1 + 1.0f, mirror_y1 + 1.0f,
                 ui::rgba(182, 194, 210, 210), 1.5f, 4.0f);
    // Subtle dark header pill along bottom-center rim for optical mirror grounding.
    const float tag_w = 72.0f;
    const float tag_h = 14.0f;
    const float tag_x = 0.5f * (mirror_x0 + mirror_x1 - tag_w);
    const float tag_y = mirror_y1 - 2.0f;
    out_ui.rect(tag_x, tag_y, tag_x + tag_w, tag_y + tag_h, ui::rgba(14, 18, 24, 224), 3.0f);
    ui::TextStyle mst{};
    mst.font = ui::Font::kB;
    mst.size = 8.0f;
    mst.color = ui::rgba(196, 210, 226, 230);
    mst.align = ui::Align::kCenter;
    out_ui.text(0.5f * (mirror_x0 + mirror_x1), tag_y + 3.0f, "MIRROR", mst);
  }

  // Compact bottom-left radio / soundtrack & VO subtitle strip when active.
  const float audio_bar_h = radio_label.empty() ? 0.0f : 28.0f;
  if (!radio_label.empty()) {
    const float rw = std::min(360.0f, vw * 0.42f);
    const float ry = vh - pad - audio_bar_h;
    out_ui.rect(pad, ry, pad + rw, ry + audio_bar_h, ui::rgba(14, 18, 25, 200), 5.0f);
    out_ui.rect(pad, ry, pad + 4.0f, ry + audio_bar_h, accent, 2.0f);
    ui::TextStyle rst{};
    rst.font = ui::Font::kB;
    rst.size = 10.5f;
    rst.color = ui::rgba(220, 230, 244, 240);
    out_ui.text(pad + 12.0f, ry + 7.0f, std::string("AUDIO: ") + std::string(radio_label), rst);
  }
  if (!vo_subtitle.empty()) {
    const float sw = std::min(680.0f, vw - 40.0f);
    const float sx = 0.5f * (vw - sw);
    const float sy = vh - 82.0f;
    out_ui.rect(sx, sy, sx + sw, sy + 30.0f, ui::rgba(8, 10, 14, 210), 6.0f);
    ui::TextStyle vst{};
    vst.font = ui::Font::kB;
    vst.size = 12.0f;
    vst.color = ui::rgba(250, 245, 224, 255);
    out_ui.text(sx + 14.0f, sy + 7.0f, std::string(vo_subtitle), vst);
  }

  // Top-right Race Standings badge when racing a multi-car grid (ARCH-34).
  if (player_prog && total_cars > 1) {
    const float rw = 224.0f;
    const float rh = 46.0f;
    const float rx = vw - pad - rw;
    out_ui.shadow(rx, pad, rx + rw, pad + rh, ui::rgba(0, 0, 0, 120), 6.0f, 10.0f);
    out_ui.rect(rx, pad, rx + rw, pad + rh, ui::rgba(14, 18, 25, 218), 6.0f);
    out_ui.rect(rx + rw - 5.0f, pad, rx + rw, pad + rh, accent, 2.0f);
    char pbuf[64];
    std::snprintf(pbuf, sizeof(pbuf), "POS %u/%zu  LAP %u/3", player_prog->position, total_cars, player_prog->lap);
    ui::TextStyle pst{};
    pst.font = ui::Font::kE;
    pst.size = 13.0f;
    pst.color = ui::rgba(250, 250, 252, 255);
    out_ui.text(rx + 12.0f, pad + 8.0f, pbuf, pst);

    char tbuf[64];
    std::snprintf(tbuf, sizeof(tbuf), "TIME %.2FS%s", player_prog->current_lap_s, player_prog->dirty_lap ? " [!]" : "");
    ui::TextStyle tst{};
    tst.font = ui::Font::kD;
    tst.size = 10.0f;
    tst.color = player_prog->dirty_lap ? ui::rgba(248, 178, 36, 245) : ui::rgba(130, 216, 152, 240);
    out_ui.text(rx + 12.0f, pad + 27.0f, tbuf, tst);
  }

  // Left-side Circuit Minimap HUD (UI-16) when racing on an MLP/OWTM track line.
  if (minimap_line && minimap_line->lap_length_m() > 10.0) {
    const float mw = std::clamp(vw * 0.16f, 132.0f, 168.0f);
    const float mh = mw * 0.85f;
    const float mx = pad;
    const float my = pad + pill_h + (career_status.empty() ? 10.0f : 38.0f);
    draw_circuit_minimap(*minimap_line, minimap_cars, track_label, mx, my, mw, mh, out_ui);
  }

  // Bottom-left Live Multi-Page Motorsport Telemetry HUD (UI-15), stacked cleanly above AUDIO bar.
  if (tel_page != TelemetryPage::kOff) {
    const float tw = std::clamp(vw * 0.30f, 236.0f, 290.0f);
    const float th = 164.0f;
    const float ty = vh - pad - (audio_bar_h > 0.0f ? (audio_bar_h + 8.0f) : 0.0f) - th;
    draw_motorsport_telemetry_hud(tel_page, vehicle, consumables, pad, ty, tw, th, out_ui);
  }

  // Mode banner for Rewind, Pit-Stop Service, Replay Director, Showcase, or interactive Photo Mode.
  // Showcase banners dock cleanly at top-right (leaving the center sky unobstructed for aerial flybys).
  if (mode_overlay.show_banner) {
    ui::TextStyle btitle{};
    btitle.font = ui::Font::kE;
    btitle.size = mode_overlay.banner_top_right ? 11.0f : 13.5f;
    btitle.color = ui::rgba(252, 253, 255, 255);
    ui::TextStyle bdet{};
    bdet.font = ui::Font::kB;
    bdet.size = mode_overlay.banner_top_right ? 8.8f : 10.0f;
    bdet.color = ui::rgba(186, 204, 224, 242);
    const float max_bw = mode_overlay.banner_top_right ? std::min(430.0f, vw * 0.35f) : (vw - 2.0f * pad);
    while (btitle.size > 8.8f && ui::List::measure(mode_overlay.banner_title, btitle) > max_bw - 32.0f) {
      btitle.size -= 0.5f;
    }
    while (bdet.size > 7.6f && ui::List::measure(mode_overlay.banner_detail, bdet) > max_bw - 32.0f) {
      bdet.size -= 0.4f;
    }
    const std::string bt_str = fit_hud_text(mode_overlay.banner_title, btitle, max_bw - 32.0f);
    const std::string bd_str = fit_hud_text(mode_overlay.banner_detail, bdet, max_bw - 32.0f);
    const float text_w = std::max(ui::List::measure(bt_str, btitle), ui::List::measure(bd_str, bdet));
    const float bw = std::clamp(text_w + 34.0f, mode_overlay.banner_top_right ? 310.0f : 380.0f, max_bw);
    const float bh = (mode_overlay.banner_progress >= 0.0f) ? 58.0f : 46.0f;
    const float bx = mode_overlay.banner_top_right ? (vw - pad - bw) : (0.5f * (vw - bw));
    const float by = mode_overlay.banner_top_right
                         ? ((player_prog && total_cars > 1) ? (pad + 54.0f) : pad)
                         : (pad + 96.0f);
    const uint32_t bacc = mode_overlay.banner_accent ? mode_overlay.banner_accent : accent;
    out_ui.shadow(bx, by, bx + bw, by + bh, ui::rgba(0, 0, 0, 145), 7.0f, 12.0f);
    out_ui.rect(bx, by, bx + bw, by + bh, ui::rgba(12, 16, 24, 228), 7.0f);
    if (mode_overlay.banner_top_right) {
      out_ui.rect(bx + bw - 5.0f, by, bx + bw, by + bh, bacc, 3.0f);
    } else {
      out_ui.rect(bx, by, bx + 6.0f, by + bh, bacc, 3.0f);
    }
    const float tx = bx + (mode_overlay.banner_top_right ? 12.0f : 16.0f);
    out_ui.text(tx, by + 8.0f, bt_str, btitle);
    out_ui.text(tx, by + 25.0f, bd_str, bdet);
    if (mode_overlay.banner_progress >= 0.0f) {
      const float p01 = std::clamp(mode_overlay.banner_progress, 0.0f, 1.0f);
      const float px0 = tx;
      const float px1 = bx + bw - 14.0f;
      const float py0 = by + 43.0f;
      const float py1 = by + 50.0f;
      out_ui.rect(px0, py0, px1, py1, ui::rgba(46, 56, 72, 220), 3.0f);
      out_ui.rect(px0, py0, px0 + (px1 - px0) * p01, py1, bacc, 3.0f);
    }
  }
  out_ui.scale_from(hud_start_idx, ui_scale);

  // Bottom-right Tachometer: authentic FH2 retail dial sprites (Hud/Dials/*) when available,
  // falling back to the generic DigitalGauge RTT card on non-FH2 titles or missing dial sprites.
  shift::ui::DigitalGaugeTelemetry tel{};
  tel.rpm = float(vehicle.rpm());
  tel.redline_rpm = float(vehicle.params().redline_rpm);
  tel.speed_kmh = float(std::fabs(vehicle.speed()) * 3.6);
  tel.metric_units = metric_units;
  tel.gear = vehicle.gear();
  tel.fuel_norm = float(consumables.fuel_fraction());
  tel.lap = player_prog ? int(player_prog->lap) : 1;
  tel.total_laps = (minimap_line != nullptr) ? 3 : 1;
  tel.lap_time_s = float(vehicle.time());

  const bool used_fh2_tach =
      is_fh2 && (ui4_host != nullptr) &&
      ui4_host->render_fh2_retail_tachometer(&renderer, ui_bridge, tel.rpm, tel.redline_rpm, tel.speed_kmh, tel.gear,
                                             mode_overlay.abs_active, mode_overlay.tcs_active, fb_w, fb_h, out_ui);

  const float gw = std::clamp(vw * 0.24f, 196.0f, 256.0f);
  const float gh = gw * 0.5f;
  if (!used_fh2_tach) {
    const size_t gauge_start_idx = out_ui.items().size();
    gauge_host.append_hud_widget(&renderer, ui_bridge, tel, vw - pad - gw, vh - pad - gh, gw, gh, out_ui);
    out_ui.scale_from(gauge_start_idx, ui_scale);
  }

  // Compact Assist & Braking-Line indicator strip right above the tachometer/gauge (auto-sized, never clips).
  if (!mode_overlay.assist_badge.empty()) {
    const size_t assist_start_idx = out_ui.items().size();
    ui::TextStyle ast{};
    ast.font = ui::Font::kD;
    ast.size = 9.0f;
    ast.color = ui::rgba(220, 236, 250, 240);
    const float aw = std::clamp(std::max(gw, ui::List::measure(mode_overlay.assist_badge, ast) + 24.0f), gw, vw * 0.45f);
    const float ah = 22.0f;
    const float ax = vw - pad - aw;
    const float tach_clear_h = used_fh2_tach ? 228.0f : gh;
    const float ay = vh - pad - tach_clear_h - ah - 6.0f;
    out_ui.rect(ax, ay, ax + aw, ay + ah, ui::rgba(14, 18, 25, 212), 4.0f);
    out_ui.rect(ax + aw - 4.0f, ay, ax + aw, ay + ah, accent, 2.0f);
    out_ui.text(ax + 10.0f, ay + 5.5f, mode_overlay.assist_badge, ast);
    out_ui.scale_from(assist_start_idx, ui_scale);
  }
}

}  // namespace

int run_multi_game_drive(const DriveConfig& cfg, const shift::IGameModule& game_module) {
  const shift::GameDescriptor& desc = game_module.descriptor();
  const std::string& game_id = desc.id;
  const shift::FormatFamilyKind format_family = desc.format_family;
  const bool is_third_party = (format_family == shift::FormatFamilyKind::kThirdParty);
  const bool is_fh2 = (game_id == "fh2");
  const bool is_fm3 = (game_id == "fm3");
  const bool is_fm4 = (game_id == "fm4");
  if (!is_fh2 && !is_fm3 && !is_fm4 && !is_third_party) {
    std::fprintf(stderr, "carview: unsupported multi-game id '%s'\n", game_id.c_str());
    return 2;
  }

  fs::path game_root = cfg.game_root_given;
  fs::path fm4_dlc_root = cfg.dlc_dir;
  if (is_fm4 && fm4_dlc_root.empty()) {
    if (const char* env_dlc = std::getenv("SHIFT_FM4_DLC_DIR"); env_dlc && *env_dlc) fm4_dlc_root = env_dlc;
  }
  if (!is_third_party && game_root.empty()) {
    const char* env_primary = is_fh2 ? std::getenv("SHIFT_FH2_ISO")
                                     : (is_fm4 ? std::getenv("SHIFT_FM4_ROOT") : std::getenv("SHIFT_FM3_ROOT"));
    const char* env_alt = is_fh2 ? std::getenv("SHIFT_FH2_ROOT") : (is_fm4 ? std::getenv("SHIFT_FM4_ISO") : nullptr);
    if (env_primary && *env_primary) game_root = env_primary;
    else if (env_alt && *env_alt) game_root = env_alt;
  }
  if (!is_third_party && game_root.empty() && !(is_fm4 && (!fm4_dlc_root.empty() || !cfg.tu_path.empty()))) {
    std::fprintf(stderr, "carview: --game %s requires --game-dir <disc-dir-or-iso>%s\n", game_id.c_str(),
                 is_fm4 ? " (or --dlc-dir <stfs-dir>)" : "");
    return 2;
  }

  shift::vfs::VirtualFileSystem vfs;
  std::string err;
  ft360::Forza360Layout layout;
  const std::string badge = desc.short_name.empty() ? game_id : desc.short_name;
  const std::string default_car = game_module.default_car_media_name();
  const std::string default_world = game_module.default_world_name();
  const world::MaterialProfile mat_profile = world::material_profile_for_game(game_id);
  drive::HandlingPolicyConfig handling_policy = drive::handling_policy_for_game(game_id);
  if (cfg.sim_steering) {
    handling_policy.simulation_steering = true;
  }
  drive::MotorsportTuning tuning{};

  shift::games::fh2::Fh2GameModule fh2_mod;
  shift::games::fm3::Fm3GameModule fm3_mod;
  shift::games::fm4::Fm4GameModule fm4_mod;

  if (is_fh2) {
    layout = fh2_mod.layout();
    fs::path tu_root = cfg.tu_path;
    if (tu_root.empty()) {
      if (const char* env_tu = std::getenv("SHIFT_FH2_TU"); env_tu && *env_tu) tu_root = env_tu;
    }
    const fs::path* tu_ptr = tu_root.empty() ? nullptr : &tu_root;
    shift::games::fh2::Fh2MountStats fh2_mstats{};
    if (!fh2_mod.mount_content(vfs, game_root, &cfg.resolved_state_paths.root, &err, tu_ptr, &fh2_mstats)) {
      std::fprintf(stderr, "carview(fh2): mount failed: %s\n", err.c_str());
      return 1;
    }
    if (fh2_mstats.tu_mounted) {
      std::printf("[FH2] tu2: mounted=1 pkgs=%zu files=%zu media_zip=%zu title='%s'\n", fh2_mstats.tu_packages_mounted,
                  fh2_mstats.tu_file_count, fh2_mstats.tu_media_zip_members, fh2_mstats.tu_display_name.c_str());
    }
  } else if (is_fm3) {
    layout = fm3_mod.layout();
    fs::path disc2_root = cfg.disc2_path;
    if (disc2_root.empty()) {
      if (const char* env_d2 = std::getenv("SHIFT_FM3_DISC2"); env_d2 && *env_d2) disc2_root = env_d2;
    }
    const fs::path* d2_ptr = disc2_root.empty() ? nullptr : &disc2_root;
    if (!fm3_mod.mount_content(vfs, game_root, d2_ptr, &cfg.resolved_state_paths.root, &err)) {
      std::fprintf(stderr, "carview(fm3): mount failed: %s\n", err.c_str());
      return 1;
    }
    if (d2_ptr) {
      std::printf("[FM3] disc2: mounted STFS overlay (%s)\n", disc2_root.filename().string().c_str());
    }
  } else if (is_fm4) {
    layout = fm4_mod.layout();
    fs::path disc2_root = cfg.disc2_path;
    if (disc2_root.empty()) {
      if (const char* env_d2 = std::getenv("SHIFT_FM4_DISC2"); env_d2 && *env_d2) disc2_root = env_d2;
    }
    fs::path tu_root = cfg.tu_path;
    if (tu_root.empty()) {
      if (const char* env_tu = std::getenv("SHIFT_FM4_TU"); env_tu && *env_tu) tu_root = env_tu;
    }
    const fs::path* d2_ptr = disc2_root.empty() ? nullptr : &disc2_root;
    const fs::path* tu_ptr = tu_root.empty() ? nullptr : &tu_root;
    const fs::path* dlc_ptr = fm4_dlc_root.empty() ? nullptr : &fm4_dlc_root;
    shift::games::fm4::Fm4MountStats fm4_mstats{};
    if (!fm4_mod.mount_content(vfs, game_root, d2_ptr, tu_ptr, dlc_ptr, &cfg.resolved_state_paths.root, &fm4_mstats,
                               &err)) {
      std::fprintf(stderr, "carview(fm4): mount failed: %s\n", err.c_str());
      return 1;
    }
    std::printf("[FM4] mount: disc1=%d disc2=%d tu=%d dlc_pkgs=%zu dlc_files=%zu cars=%zu tracks=%zu\n",
                fm4_mstats.disc1_mounted ? 1 : 0, fm4_mstats.disc2_mounted ? 1 : 0, fm4_mstats.tu_mounted ? 1 : 0,
                fm4_mstats.dlc_packages_mounted, fm4_mstats.dlc_files_mounted, fm4_mstats.cars_discovered,
                fm4_mstats.tracks_discovered);
  }

  // 1. Open polymorphic IRacingCatalog (JSON-backed for third-party cartridges, schema-adaptive SQLite for ForzaTech).
  std::unique_ptr<shift::catalog::IRacingCatalog> catalog;
  if (is_third_party) {
    auto arc_cat = std::make_unique<shift::games::demo_arcade::DemoArcadeJsonCatalog>();
    if (!arc_cat->load_builtin_defaults()) {
      std::fprintf(stderr, "carview(%s): builtin JSON catalog load failed\n", game_id.c_str());
      return 1;
    }
    catalog = std::move(arc_cat);
  } else if (is_fm3) {
    auto sql_cat = fm3_mod.open_catalog(vfs, &err);
    if (!sql_cat) {
      std::fprintf(stderr, "carview(fm3): catalog load failed: %s\n", err.c_str());
      return 1;
    }
    catalog = std::move(sql_cat);
  } else if (is_fm4) {
    auto fm4_cat = fm4_mod.open_catalog(vfs, &err);
    if (!fm4_cat) {
      std::fprintf(stderr, "carview(fm4): catalog load failed: %s\n", err.c_str());
      return 1;
    }
    catalog = std::move(fm4_cat);
  } else {
    auto sql_cat = std::make_unique<shift::catalog::ForzaSqliteCatalog>();
    if (!sql_cat->load_from_vfs(vfs, layout, &err)) {
      std::fprintf(stderr, "carview(%s): catalog load failed: %s\n", game_id.c_str(), err.c_str());
      return 1;
    }
    catalog = std::move(sql_cat);
  }
  std::printf("[%s] catalog: profile=%s tables=%zu cars=%zu tracks=%zu events=%zu\n", badge.c_str(),
              catalog->schema_info().detected_profile.c_str(), catalog->schema_info().table_count,
              catalog->cars().size(), catalog->tracks().size(), catalog->events().size());

  // 1b. Load real disc .str localization tables (Media/StringTables/EN.zip + loose Disc 2 overlays; FM3-37, FH2-33, UI-11).
  shift::catalog::StringTableResolver loc;
  if (!is_third_party) {
    (void)loc.load_from_vfs(vfs, "EN");
    std::printf("[%s] loc: tables=%zu entries=%zu\n", badge.c_str(), loc.table_count(), loc.entry_count());
    ui::set_text_lookup([&loc](const std::string& ref) -> std::string {
      if (auto resolved = loc.resolve(ref)) return *resolved;
      return ref;
    });
  }
  auto resolve_car_label = [&](std::string_view media_name) -> std::string {
    std::string lookup(media_name);
    if (lower_ascii(lookup).ends_with("_slod") && lookup.size() > 5u) {
      lookup.resize(lookup.size() - 5u);
    }
    if (catalog) {
      if (const auto* c = catalog->find_car_by_media(lookup)) {
        const auto* mk = catalog->find_make(c->make_id);
        return loc.resolve_car_name(c->display_name, c->media_name, mk ? mk->display_name : std::string_view{});
      }
    }
    return loc.resolve_car_name({}, lookup, {});
  };
  auto resolve_make_label = [&](int64_t make_id, std::string_view media_name) -> std::string {
    std::string raw_make;
    if (catalog) {
      if (const auto* mk = catalog->find_make(make_id)) raw_make = mk->display_name;
    }
    return loc.resolve_make_name(raw_make, media_name);
  };

  // 2. Open polymorphic IWorldBackend (DemoArcade procedural oval, FH2 Anthem/Showroom, or FM3 Circuit/Showroom).
  std::unique_ptr<world::IWorldBackend> backend;
  race::MlpCircuitData mlp;
  std::unique_ptr<race::MlpRacingLineProvider> mlp_provider;
  const race::IRacingLineProvider* racing_line = nullptr;
  bool has_mlp = false;
  std::string track_label;

  std::string requested_world_name;
  if (!cfg.world_dir.empty()) {
    requested_world_name = cfg.world_dir.filename().string();
    if (requested_world_name.empty()) requested_world_name = cfg.world_dir.string();
  }
  bool autovista_active = cfg.autovista;
  const bool showroom_mode =
      cfg.showroom || autovista_active || (!requested_world_name.empty() && is_showroom_world_name(requested_world_name));
  std::string showroom_room = cfg.showroom_room;
  if (showroom_room.empty() && !requested_world_name.empty() && is_showroom_world_name(requested_world_name)) {
    showroom_room = requested_world_name;
  }
  if (showroom_room.empty()) {
    showroom_room = is_fh2 ? "uiautoshow" : (is_fm4 ? "Homespace" : (is_fm3 ? "UITrack" : default_world));
  }

  auto build_fallback_circuit_mlp_from_collision = [&](const world::IWorldBackend& wb, std::string_view stem,
                                                       race::MlpCircuitData& out_mlp) -> bool {
    const auto b = wb.bounds();
    if (!b.valid) return false;
    // Sample a coarse grid across collision bounds to locate the flattest wide drivable asphalt pad.
    const double min_x = b.min_pt[0], max_x = b.max_pt[0];
    const double min_z = b.min_pt[2], max_z = b.max_pt[2];
    const double span_x = max_x - min_x;
    const double span_z = max_z - min_z;
    if (span_x < 40.0 || span_z < 40.0) return false;

    double best_cx = 0.5 * (min_x + max_x);
    double best_cz = 0.5 * (min_z + max_z);
    double best_rx = std::clamp(span_x * 0.24, 45.0, 220.0);
    double best_rz = std::clamp(span_z * 0.24, 35.0, 140.0);
    int best_score = -1;

    // Probe candidate oval centers & radii for maximum grounded drivable samples with gentle slope.
    for (int gy = 0; gy <= 4; ++gy) {
      for (int gx = 0; gx <= 4; ++gx) {
        const double cx = min_x + span_x * (0.25 + 0.125 * double(gx));
        const double cz = min_z + span_z * (0.25 + 0.125 * double(gy));
        for (double scale : {0.28, 0.20, 0.14}) {
          const double rx = std::clamp(span_x * scale, 40.0, 220.0);
          const double rz = std::clamp(span_z * scale, 30.0, 140.0);
          int hits = 0;
          double y_min = 1e9, y_max = -1e9;
          for (int k = 0; k < 24; ++k) {
            const double ang = double(k) * (2.0 * 3.14159265358979323846 / 24.0);
            const double px = cx + std::cos(ang) * rx;
            const double pz = cz + std::sin(ang) * rz;
            double hy = 0.0;
            if (wb.collision().sample_height(px, pz, hy)) {
              ++hits;
              y_min = std::min(y_min, hy);
              y_max = std::max(y_max, hy);
            }
          }
          if (hits >= 20) {
            const double elev_span = y_max - y_min;
            const int score = hits * 100 - int(std::min(elev_span, 20.0) * 10.0) + int(rx * 0.15);
            if (score > best_score) {
              best_score = score;
              best_cx = cx;
              best_cz = cz;
              best_rx = rx;
              best_rz = rz;
            }
          }
        }
      }
    }

    if (best_score < 0) return false;
    out_mlp = race::MlpCircuitData{};
    out_mlp.track_stem = std::string(stem);
    out_mlp.line.version = 1;
    out_mlp.line.closed = true;
    constexpr int kPts = 96;
    out_mlp.line.points.reserve(kPts);
    for (int i = 0; i < kPts; ++i) {
      const double ang = double(i) * (2.0 * 3.14159265358979323846 / double(kPts));
      const double px = best_cx + std::cos(ang) * best_rx;
      const double pz = best_cz + std::sin(ang) * best_rz;
      double hy = double(wb.floor_y());
      (void)wb.collision().sample_height(px, pz, hy);
      // Tangent along increasing angle: (-sin(ang)*rx, cos(ang)*rz); left lateral is (-tz, tx) normalized * half_width.
      const double tx = -std::sin(ang) * best_rx;
      const double tz = std::cos(ang) * best_rz;
      const double tlen = std::max(1e-6, std::hypot(tx, tz));
      const double half_w = 9.0;
      race::AiLinePoint cp{};
      cp.x = float(px);
      cp.y = float(hy);
      cp.z = float(pz);
      cp.lx = float((-tz / tlen) * half_w);
      cp.ly = 0.0f;
      cp.lz = float((tx / tlen) * half_w);
      cp.offset = 0.0f;
      out_mlp.line.points.push_back(cp);
    }
    return !out_mlp.line.points.empty();
  };

  if (is_third_party) {
    auto arc_world = std::make_unique<shift::games::demo_arcade::DemoArcadeWorldBackend>();
    if (!arc_world->build_procedural_oval()) {
      std::fprintf(stderr, "carview(%s): procedural oval build failed\n", game_id.c_str());
      return 1;
    }
    const auto* arc_ptr = arc_world.get();
    backend = std::move(arc_world);
    if (!showroom_mode) {
      racing_line = &arc_ptr->racing_line();
    }
    const std::string wname = requested_world_name.empty() ? default_world : requested_world_name;
    track_label = showroom_mode ? ("Showroom: " + showroom_room) : wname;
  } else if (is_fh2) {
    auto ow = std::make_unique<world::OpenWorldBackend>();
    auto manifest = showroom_mode ? fh2_mod.showroom_manifest(showroom_room) : fh2_mod.default_world_manifest();
    double fx = 0.0, fz = 0.0;
    if (!showroom_mode) {
      if (cfg.have_spawn) {
        fx = cfg.spawn[0];
        fz = cfg.spawn[2];
        manifest.default_spawn = {float(cfg.spawn[0]), float(cfg.spawn[1]), float(cfg.spawn[2])};
        manifest.default_heading_rad = float(cfg.spawn[3]);
      } else if (!cfg.hub_name.empty()) {
        std::array<float, 3> hpos{};
        float hhead = 0.0f;
        if (world::try_hub_spawn_for_name(cfg.hub_name, hpos, &hhead)) {
          fx = hpos[0];
          fz = hpos[2];
          manifest.default_spawn = hpos;
          manifest.default_heading_rad = hhead;
        }
      }
    }
    if (!ow->open_from_vfs(vfs, manifest, fx, fz, showroom_mode ? 200.0 : 500.0, &err)) {
      std::fprintf(stderr, "carview(fh2): world '%s' load failed: %s\n", manifest.world_name.c_str(), err.c_str());
      return 1;
    }
    track_label = showroom_mode ? ("Showroom: " + showroom_room)
                                : (cfg.hub_name.empty() ? default_world : (default_world + " (" + cfg.hub_name + ")"));
    backend = std::move(ow);
  } else if (is_fm4) {
    std::string track_name =
        showroom_mode ? showroom_room : (requested_world_name.empty() ? default_world : requested_world_name);
    const auto avail_fm4_tracks = fm4_mod.discover_tracks(vfs);
    auto fm4_track_exists = [&](std::string_view candidate) -> bool {
      const std::string clo = lower_ascii(candidate);
      for (const auto& t : avail_fm4_tracks) {
        if (lower_ascii(t) == clo) return true;
      }
      return false;
    };
    if (!fm4_track_exists(track_name) && !avail_fm4_tracks.empty()) {
      // In standalone DLC/TU mode (e.g. Launch Track Pack without Disc 1), prefer PhysicsTrack (Benchmark High Speed Ring).
      track_name = avail_fm4_tracks.front();
      for (const auto& t : avail_fm4_tracks) {
        if (lower_ascii(t) == "physicstrack") {
          track_name = t;
          break;
        }
      }
    }
    auto ct = std::make_unique<world::CircuitTrackBackend>();
    const auto manifest =
        showroom_mode ? fm4_mod.showroom_manifest(track_name) : fm4_mod.circuit_manifest(track_name, "ribbon_00");
    if (!ct->open_from_vfs(vfs, manifest, /*max_rmb_models=*/0, &err)) {
      std::fprintf(stderr, "carview(fm4): track '%s' load failed: %s\n", track_name.c_str(), err.c_str());
      return 1;
    }
    track_label = showroom_mode ? ("Showroom: " + track_name) : track_name;

    if (!showroom_mode) {
      std::vector<uint8_t> geo_bytes;
      const std::string geo_vp = "media/ai/tracks/" + lower_ascii(manifest.mlp_stem) + ".geo";
      if (vfs.read_file(geo_vp, geo_bytes, nullptr) && race::parse_mlp_geo(geo_bytes, mlp, nullptr)) {
        mlp.track_stem = manifest.mlp_stem;
        has_mlp = !mlp.line.points.empty();
        std::vector<uint8_t> seg_bytes, pit_bytes;
        if (vfs.read_file("media/ai/tracks/" + lower_ascii(manifest.mlp_stem) + ".seg", seg_bytes, nullptr)) {
          (void)race::parse_mlp_seg(seg_bytes, mlp.sectors, nullptr);
        }
        if (vfs.read_file("media/ai/tracks/" + lower_ascii(manifest.mlp_stem) + ".pit", pit_bytes, nullptr)) {
          (void)race::parse_mlp_pit(pit_bytes, mlp.pit_lane, nullptr);
        }
      } else if (build_fallback_circuit_mlp_from_collision(*ct, manifest.mlp_stem, mlp)) {
        has_mlp = !mlp.line.points.empty();
      }
      if (has_mlp) {
        mlp_provider = std::make_unique<race::MlpRacingLineProvider>(mlp);
        racing_line = mlp_provider.get();
        std::printf("[FM4] mlp: stem=%s pts=%zu len=%.1fm\n", mlp.track_stem.c_str(), mlp.line.points.size(),
                    race::centre_length(mlp.line));
      }
    }
    backend = std::move(ct);
  } else {
    std::string track_name = showroom_mode ? showroom_room : (requested_world_name.empty() ? default_world : requested_world_name);
    auto ct = std::make_unique<world::CircuitTrackBackend>();
    const auto manifest = showroom_mode ? fm3_mod.showroom_manifest(track_name) : fm3_mod.circuit_manifest(track_name, "ribbon_00");
    if (!ct->open_from_vfs(vfs, manifest, /*max_rmb_models=*/0, &err)) {
      std::fprintf(stderr, "carview(fm3): track '%s' load failed: %s\n", track_name.c_str(), err.c_str());
      return 1;
    }
    track_label = showroom_mode ? ("Showroom: " + track_name) : track_name;

    if (!showroom_mode) {
      std::vector<uint8_t> geo_bytes;
      const std::string geo_vp = "media/ai/tracks/" + lower_ascii(manifest.mlp_stem) + ".geo";
      if (vfs.read_file(geo_vp, geo_bytes, nullptr) && race::parse_mlp_geo(geo_bytes, mlp, nullptr)) {
        mlp.track_stem = manifest.mlp_stem;
        has_mlp = !mlp.line.points.empty();
        std::vector<uint8_t> seg_bytes, pit_bytes;
        if (vfs.read_file("media/ai/tracks/" + lower_ascii(manifest.mlp_stem) + ".seg", seg_bytes, nullptr)) {
          (void)race::parse_mlp_seg(seg_bytes, mlp.sectors, nullptr);
        }
        if (vfs.read_file("media/ai/tracks/" + lower_ascii(manifest.mlp_stem) + ".pit", pit_bytes, nullptr)) {
          (void)race::parse_mlp_pit(pit_bytes, mlp.pit_lane, nullptr);
        }
        if (has_mlp) {
          mlp_provider = std::make_unique<race::MlpRacingLineProvider>(mlp);
          racing_line = mlp_provider.get();
        }
        std::printf("[FM3] mlp: stem=%s pts=%zu sectors=%zu pit_in=%zu len=%.1fm\n", mlp.track_stem.c_str(),
                    mlp.line.points.size(), mlp.sectors.size(), mlp.pit_lane.pit_in.size(),
                    race::centre_length(mlp.line));
      }
    }
    backend = std::move(ct);
  }
  std::printf("[%s] world: %s\n", badge.c_str(), backend->summary().c_str());

  // 3. Load realtimesky.zip / TodSystem (FH2 open world) and instantiate pluggable ISkyLightingModel (ARCH-23).
  world::TodSystem tod_system;
  world::RealTimeSkyAssets sky_assets;
  world::TodState tod_state{};
  world::TodClock tod_clock{};
  tod_clock.set_hour(cfg.hour);
  tod_clock.speed_scale = cfg.day_length_scale;
  bool has_tod = false;
  if (is_fh2 && !showroom_mode) {
    if (tod_system.load_from_vfs(vfs, "media/tracks/anthem", nullptr)) {
      tod_state = tod_system.evaluate(tod_clock);
      has_tod = true;
    }
    (void)sky_assets.load_from_vfs(vfs, "media/realtimesky.zip", nullptr);
  }
  world::IblTodPreset tod_preset = world::parse_ibl_tod_preset(cfg.tod_preset);
  if (is_fm4 && cfg.tod_preset.empty() && cfg.hour_explicit) {
    double h = std::fmod(cfg.hour, 24.0);
    if (h < 0.0) h += 24.0;
    if (h < 5.5 || h >= 20.5) tod_preset = world::IblTodPreset::kNight;
    else if (h < 9.5) tod_preset = world::IblTodPreset::kMorning;
    else if (h < 15.0) tod_preset = world::IblTodPreset::kNoon;
    else if (h < 17.5) tod_preset = world::IblTodPreset::kAfternoon;
    else tod_preset = world::IblTodPreset::kDusk;
  }
  const auto sky_model = world::create_sky_lighting_model(
      backend->manifest(), &backend->lighting(), tod_preset, has_tod ? &tod_system : nullptr);
  world::SkyLightingSample sky_sample = sky_model->evaluate(float(tod_clock.hour()));
  std::printf("[%s] sky: %s (preset=%s, hour=%.1f, tod=%d, rtsky=%d)\n", badge.c_str(),
              std::string(sky_model->name()).c_str(), std::string(world::ibl_tod_preset_name(tod_preset)).c_str(),
              tod_clock.hour(), has_tod ? 1 : 0, sky_assets.loaded() ? 1 : 0);

  MultiGameShowroomCamera showroom_cam;
  if (showroom_mode) {
    const auto& sp = backend->manifest().default_spawn;
    showroom_cam.set_anchor(sp[0], backend->floor_y(), sp[2]);
    (void)showroom_cam.load_from_vfs(vfs, game_id, cfg.cam_seq, cfg.cam_preset);
    std::printf("[%s] showroom-cam: %s (seqs=%zu presets=%zu anchor=%.1f,%.2f,%.1f)\n", badge.c_str(),
                showroom_cam.status_label().c_str(), showroom_cam.sequence_count(), showroom_cam.preset_count(), sp[0],
                backend->floor_y(), sp[2]);
  }

  // 4. Initialize real hardware GPU Renderer (Vulkan 1.3 / DX12) + MultiGameGpuHost + UI4 DigitalGauge host.
  const uint32_t fb_w = std::clamp(cfg.width, 320u, 3840u);
  const uint32_t fb_h = std::clamp(cfg.height, 180u, 2160u);

  struct SdlWindowGuard {
    SDL_Window* win = nullptr;
    bool initialized = false;
    ~SdlWindowGuard() {
      if (win) SDL_DestroyWindow(win);
      if (initialized) SDL_Quit();
    }
  } sdl_guard;

  if (!cfg.headless) {
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD | SDL_INIT_JOYSTICK | SDL_INIT_AUDIO)) {
      std::fprintf(stderr, "carview(%s): SDL_Init failed: %s\n", game_id.c_str(), SDL_GetError());
      return 1;
    }
    sdl_guard.initialized = true;
    Renderer::preload_sdl_vulkan_library();
    const std::string title = "Shift Engine [" + badge + "] — " + track_label;
    sdl_guard.win = SDL_CreateWindow(title.c_str(), int(fb_w), int(fb_h),
                                     SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if (!sdl_guard.win) {
      std::fprintf(stderr, "carview(%s): SDL_CreateWindow failed: %s\n", game_id.c_str(), SDL_GetError());
      return 1;
    }
    SDL_ShowWindow(sdl_guard.win);
    SDL_PumpEvents();
  }
  SDL_Window* win = sdl_guard.win;

  Renderer renderer;
  Renderer::Options ropts{};
  ropts.window = win;
  ropts.validation = cfg.validation;
  ropts.msaa = std::clamp(cfg.msaa, 1u, 4u);
  ropts.anisotropy = cfg.cli_aniso_explicit ? cfg.cli_graphics.anisotropy : 4.0f;
  ropts.backface_cull = false;
  ropts.reverse_z = false;  // MultiGameGpuHost uses standard [0..1] Vulkan clip Z
  ropts.post.enabled = cfg.post_on;
  ropts.post.bloom = (cfg.bloom_flag != 0);
  ropts.post.exposure = (cfg.exposure_given > 0.0) ? float(cfg.exposure_given) : 0.36f;
  ropts.graphics = cfg.cli_graphics;
  if (!cfg.cli_scale_explicit && ropts.graphics.render_height == 0u) {
    ropts.graphics.scale = 0;  // 1:1 native window / offscreen capture resolution
  }
  if (!cfg.cli_ssao_explicit) {
    ropts.graphics.ssao = modern::SsaoQuality::kHigh;
  }
  if (!cfg.cli_sscs_explicit) {
    ropts.graphics.contact_shadows = modern::ContactShadows::kHigh;
  }
  if (!cfg.cli_aa_explicit) {
    ropts.graphics.aa = modern::AaMode::kFxaaWorld;
  }
  if (lower_ascii(cfg.shadows_flag) != "off") {
    ropts.shadow.size = 2048;
    ropts.shadow.cascades = 3;
    ropts.shadow.taps = 4;
    ropts.shadow.radius = 40.0f;
  }
  shift::rhi::BackendKind parsed_backend = shift::rhi::BackendKind::Auto;
  if (shift::rhi::try_parse_backend_kind(cfg.graphics_backend, parsed_backend)) {
    ropts.requested_backend = parsed_backend;
  }
  if (!renderer.init(ropts, err)) {
    std::fprintf(stderr, "carview(%s): GPU Renderer init failed: %s\n", game_id.c_str(), err.c_str());
    return 1;
  }
  if (cfg.display_brightness_explicit) {
    renderer.set_display_brightness_offset(Renderer::brightness_offset_for(cfg.display_brightness));
  }

  ui::set_gpu_atlas_mode(true);
  ui::atlas_reset();
  const size_t loaded_vfonts = load_disc_vfonts_from_vfs(vfs, game_id);
  std::fprintf(stderr, "[%s] vfonts: loaded=%zu vector_fonts=%d\n", badge.c_str(), loaded_vfonts,
               ui::vector_fonts_loaded() ? 1 : 0);
  auto flush_ui_atlas_patches = [&]() {
    for (auto& patch : ui::atlas_take_dirty_patches()) {
      if (patch.w > 0 && patch.h > 0 && !patch.rgba.empty()) {
        renderer.ui_atlas_put(patch.x, patch.y, patch.w, patch.h, std::move(patch.rgba));
      }
    }
  };

  // Probe & upload initial 16^3 3D Color Grading LUT (FH2 dynamicpost.zip / FM3+FM4 ColorGradingLookup.dds).
  world::PostZoneBlender zone_blender{};
  world::ColorLutBlender lut_blender{};
  world::ColorLut16 track_lut = world::ColorLut16::identity();
  world::ColorLut16 target_post_lut = world::ColorLut16::identity();
  bool has_track_lut = false;
  bool has_fh2_lut = false;
  bool have_uploaded_fh2_lut = false;
  bool post_lut_blending = false;
  int last_lut_zone = -2;
  float last_lut_day = -1.0f;
  float last_lut_night = -1.0f;
  if (has_tod) {
    has_fh2_lut = !tod_system.zones.luts.empty() || has_non_identity_lut(tod_system.zones.fallback_day) ||
                  has_non_identity_lut(tod_system.zones.fallback_night);
    if (has_fh2_lut && renderer.post()) {
      const auto& sp0 = backend->manifest().default_spawn;
      const int z0 = tod_system.zones.find_zone(sp0[0], sp0[2]);
      target_post_lut = world::ColorLut16::blend(tod_system.zones.day_lut_for(z0), tod_system.zones.night_lut_for(z0),
                                                 tod_state.day_color_grade, tod_state.night_color_grade);
      lut_blender.snap(target_post_lut);
      renderer.set_post_lut(lut_blender.current.rgba);
      have_uploaded_fh2_lut = true;
      last_lut_zone = z0;
      last_lut_day = tod_state.day_color_grade;
      last_lut_night = tod_state.night_color_grade;
    }
  } else if (!is_third_party) {
    has_track_lut = try_load_track_lut_from_vfs(vfs, backend->manifest(), track_lut);
    if (has_track_lut && renderer.post()) {
      renderer.set_post_lut(track_lut.rgba);
    }
  }
  const auto& active_gfx = renderer.graphics_settings();
  std::printf("[%s] gpu: %s (%ux MSAA, backend=%s, csm=%ux%u, post=%d ssao=%s bloom=%d lut=%d, sscs=%s, aa=%s)\n",
              badge.c_str(), renderer.device_name().c_str(), renderer.samples(),
              renderer.active_backend_label().c_str(), ropts.shadow.size, ropts.shadow.cascades,
              renderer.post() ? 1 : 0, ssao_quality_label(active_gfx.ssao), ropts.post.bloom ? 1 : 0,
              (has_fh2_lut || has_track_lut) ? 1 : 0, modern::contact_shadows_name(active_gfx.contact_shadows),
              aa_mode_label(active_gfx.aa));

  MultiGameGpuHost gpu_host(renderer);
  if (!gpu_host.init(err) || !gpu_host.upload_sky_dome(sky_sample, err)) {
    std::fprintf(stderr, "carview(%s): MultiGameGpuHost init failed: %s\n", game_id.c_str(), err.c_str());
    return 1;
  }
  (void)gpu_host.upload_environment_cubemap(vfs, backend->manifest().cubemap_vpath, sky_sample, err);
  if (sky_assets.loaded()) (void)gpu_host.upload_sky_assets(&sky_assets, err);

  size_t world_tris = 0, world_xds_used = 0;
  if (!gpu_host.upload_world(*backend, mat_profile, has_mlp ? &mlp : nullptr, vfs, world_tris, world_xds_used, err)) {
    std::fprintf(stderr, "carview(%s): world GPU upload failed: %s\n", game_id.c_str(), err.c_str());
    return 1;
  }
  std::printf("[%s] world-gpu: chunks=%zu tris=%zu textures=%zu crowd=%zu xpr_cube=%d csm=%d\n", badge.c_str(),
              gpu_host.world_chunk_count(), world_tris, world_xds_used, gpu_host.crowd_spectator_count(),
              gpu_host.has_xpr_cubemap() ? 1 : 0, gpu_host.has_csm_shadows() ? 1 : 0);

  LoadedCarStats car_stats{};
  size_t player_asset_idx = 0;
  if (is_third_party) {
    std::string chosen_car = cfg.car.empty() ? default_car : cfg.car;
    if (const auto* found = catalog->find_car_by_media(chosen_car)) {
      chosen_car = found->media_name;
    }
    if (!gpu_host.upload_procedural_car(chosen_car, mat_profile.default_hero_paint, car_stats, player_asset_idx, err)) {
      std::fprintf(stderr, "carview(%s): procedural car GPU upload failed: %s\n", game_id.c_str(), err.c_str());
      return 1;
    }
  } else {
    if (!gpu_host.load_and_upload_car(vfs, *catalog, cfg.car, default_car, mat_profile, car_stats, player_asset_idx,
                                      err, /*prefer_slod=*/autovista_active)) {
      std::fprintf(stderr, "carview(%s): car GPU upload failed: %s\n", game_id.c_str(), err.c_str());
      return 1;
    }
  }
  std::printf("[%s] car-gpu: media=%s member=%s fmt=v%u tex=%s(%ux%u,xds=%d) body_tris=%zu wheel_tris=%zu(real=%d) "
              "brake_tris=%zu(real=%d) slod=%d panels=H:%d/DL:%d/DR:%d/T:%d\n",
              badge.c_str(), car_stats.media_name.c_str(), car_stats.carbin_member.c_str(), car_stats.format_version,
              car_stats.texture_member.empty() ? "fallback" : car_stats.texture_member.c_str(), car_stats.tex_width,
              car_stats.tex_height, car_stats.has_real_xds_texture ? 1 : 0, car_stats.body_triangles,
              car_stats.wheel_triangles, car_stats.has_real_wheel_mesh ? 1 : 0, car_stats.brake_triangles,
              car_stats.has_real_brake_mesh ? 1 : 0, car_stats.is_slod ? 1 : 0, car_stats.has_hood_mesh ? 1 : 0,
              car_stats.has_door_left_mesh ? 1 : 0, car_stats.has_door_right_mesh ? 1 : 0,
              car_stats.has_trunk_mesh ? 1 : 0);

  // Optional 1,000-layer vinyl livery compositor bake (--livery <motorsport|horizon|gulf|file>, ARCH-27 / FM3-30).
  bool has_livery_base_paint = false;
  std::array<float, 3> livery_base_paint = mat_profile.default_hero_paint;
  if (!cfg.livery_preset.empty()) {
    cars::livery::LiveryDocument ldoc;
    bool loaded_doc = false;
    if (fs::exists(cfg.livery_preset)) {
      std::ifstream lf(cfg.livery_preset);
      if (lf) {
        std::string txt((std::istreambuf_iterator<char>(lf)), std::istreambuf_iterator<char>());
        loaded_doc = cars::LiveryCompositor::parse_livery(txt, ldoc, nullptr);
      }
    }
    if (!loaded_doc) {
      ldoc = cars::LiveryCompositor::make_preset_livery(cfg.livery_preset);
      loaded_doc = true;
    }
    if (loaded_doc) {
      cars::LiveryCompositor comp;
      cars::LiveryCanvas canvas;
      if (comp.composite(ldoc, 1024u, canvas, /*apply_seam_bleed=*/true, /*full_uv_mode=*/true)) {
        std::string lerr;
        if (gpu_host.set_car_livery_rgba(player_asset_idx, canvas.rgba, canvas.width, canvas.height, lerr)) {
          has_livery_base_paint = true;
          livery_base_paint = ldoc.base_paint_rgb;
          std::printf("[%s] livery: %s layers=%u %ux%u (%.2fms)\n", badge.c_str(), ldoc.name.c_str(),
                      canvas.layers_composited, canvas.width, canvas.height, canvas.compose_ms);
        }
      }
    }
  }

  // Discover playable car media names up front for diverse multi-car grids, traffic/drivatars, and hot-swap ([ / ]).
  std::vector<std::string> swappable_cars;
  if (is_third_party) {
    for (const auto& c : catalog->cars()) {
      if (!c.media_name.empty() && lower_ascii(c.media_name) != "null") {
        swappable_cars.push_back(c.media_name);
      }
    }
  } else if (is_fm4) {
    swappable_cars = fm4_mod.discover_cars(vfs);
  } else {
    for (const auto& f : vfs.list_files("media/cars")) {
      const std::string fl = lower_ascii(f);
      if (ends_with_ci(fl, ".zip") && fl.find("null") == std::string::npos) {
        const auto slash = f.find_last_of('/');
        const auto dot = f.find_last_of('.');
        if (slash != std::string::npos && dot != std::string::npos && dot > slash + 1) {
          const std::string stem = f.substr(slash + 1, dot - slash - 1);
          if (!stem.empty() && lower_ascii(stem) != "null") {
            swappable_cars.push_back(stem);
          }
        }
      }
    }
  }
  size_t current_car_swap_idx = 0;
  for (size_t i = 0; i < swappable_cars.size(); ++i) {
    if (lower_ascii(swappable_cars[i]) == lower_ascii(car_stats.media_name)) {
      current_car_swap_idx = i;
      break;
    }
  }

  Ui4GpuBridge ui_bridge;
  DigitalGaugeRttHost gauge_host;
  if (gauge_host.load_from_vfs(vfs, {}, nullptr)) {
    std::printf("[%s] ui4-gauge: loaded %s (%s)\n", badge.c_str(), gauge_host.archive_vpath().c_str(),
                gauge_host.scene_stem().c_str());
  }

  MultiGameUi4Host ui4_host;
  ui4_host.set_screen(parse_multi_game_ui_screen(cfg.ui_screen));
  if (!is_third_party) {
    std::string ui4_err;
    (void)ui4_host.init(vfs, game_id, &ui4_err);
    std::printf("[%s] ui4-scenes: loaded=%zu active=%s(%s) hud=%s pause=%s map_season=%s prerace=%s postrace=%s\n",
                badge.c_str(), ui4_host.loaded_scene_count(),
                multi_game_ui_screen_name(ui4_host.active_screen()),
                ui4_host.active_scene_name().empty() ? "none" : ui4_host.active_scene_name().c_str(),
                ui4_host.has_disc_scene(MultiGameUiScreen::kHud) ? ui4_host.scene_name(MultiGameUiScreen::kHud).c_str()
                                                                 : "-",
                ui4_host.has_disc_scene(MultiGameUiScreen::kPause)
                    ? ui4_host.scene_name(MultiGameUiScreen::kPause).c_str()
                    : "-",
                ui4_host.has_disc_scene(MultiGameUiScreen::kMapOrSeason)
                    ? ui4_host.scene_name(MultiGameUiScreen::kMapOrSeason).c_str()
                    : "-",
                ui4_host.has_disc_scene(MultiGameUiScreen::kPreRace)
                    ? ui4_host.scene_name(MultiGameUiScreen::kPreRace).c_str()
                    : "-",
                ui4_host.has_disc_scene(MultiGameUiScreen::kPostRace)
                    ? ui4_host.scene_name(MultiGameUiScreen::kPostRace).c_str()
                    : "-");
  }

  static const std::array<std::array<float, 3>, 8> kGridPaints{{
      {0.80f, 0.10f, 0.12f},  // Rosso Corsa (player)
      {0.10f, 0.36f, 0.86f},  // Cobalt Blue
      {0.94f, 0.72f, 0.08f},  // Racing Yellow
      {0.92f, 0.92f, 0.94f},  // Pearl White
      {0.14f, 0.64f, 0.28f},  // British Racing Green
      {0.95f, 0.42f, 0.08f},  // Papaya Orange
      {0.22f, 0.24f, 0.28f},  // Gunmetal Grey
      {0.58f, 0.14f, 0.76f},  // Motorsport Violet
  }};

  // 5. Build 1-car showroom or multi-car (up to 16) race grid with RaceDirector + UnifiedSplineAiBrain + Consumables!
  const size_t total_cars = showroom_mode ? 1u : (1u + size_t(std::clamp(cfg.ai_count, 0, 15)));
  std::vector<size_t> car_asset_indices(total_cars, player_asset_idx);
  if (!showroom_mode && total_cars > 1 && !swappable_cars.empty()) {
    const size_t max_rivals = std::min(total_cars - 1u, is_fm4 ? size_t(11) : size_t(7));
    const std::string player_media_lo = lower_ascii(car_stats.media_name);
    const auto* player_cat = catalog->find_car_by_media(car_stats.media_name);
    const int32_t player_class = player_cat ? player_cat->class_id : 0;

    std::vector<std::string> same_class_pool;
    std::vector<std::string> near_class_pool;
    std::vector<std::string> any_pool;
    for (const auto& cname : swappable_cars) {
      const std::string clo = lower_ascii(cname);
      if (clo.empty() || clo == "null" || clo == player_media_lo) continue;
      if (player_class > 0) {
        if (const auto* cc = catalog->find_car_by_media(cname); cc && cc->class_id > 0) {
          if (cc->class_id == player_class) {
            same_class_pool.push_back(cname);
            continue;
          }
          if (std::abs(cc->class_id - player_class) <= 1) {
            near_class_pool.push_back(cname);
            continue;
          }
        }
      }
      any_pool.push_back(cname);
    }

    std::vector<std::string> rival_candidates;
    const size_t cand_limit = max_rivals * 3u;
    auto append_spaced = [&](const std::vector<std::string>& pool) {
      if (pool.empty() || rival_candidates.size() >= cand_limit) return;
      const size_t want = std::min(pool.size(), cand_limit - rival_candidates.size());
      const size_t stride = std::max<size_t>(1, pool.size() / std::max<size_t>(1, want));
      for (size_t k = 0; k < pool.size() && rival_candidates.size() < cand_limit; k += stride) {
        rival_candidates.push_back(pool[k]);
      }
    };
    append_spaced(same_class_pool);
    append_spaced(near_class_pool);
    append_spaced(any_pool);

    std::vector<size_t> rival_assets;
    rival_assets.reserve(max_rivals);
    for (const auto& cname : rival_candidates) {
      if (rival_assets.size() >= max_rivals) break;
      LoadedCarStats rival_stats{};
      size_t rival_idx = player_asset_idx;
      std::string rival_err;
      const size_t paint_slot = rival_assets.size() + 1u;
      const bool ok = is_third_party
                          ? gpu_host.upload_procedural_car(cname, kGridPaints[paint_slot % kGridPaints.size()],
                                                           rival_stats, rival_idx, rival_err)
                          : gpu_host.load_and_upload_car(vfs, *catalog, cname, default_car, mat_profile, rival_stats,
                                                         rival_idx, rival_err);
      if (!ok || rival_idx == player_asset_idx) continue;
      if (std::find(rival_assets.begin(), rival_assets.end(), rival_idx) != rival_assets.end()) continue;
      rival_assets.push_back(rival_idx);
    }
    for (size_t i = 1; i < total_cars; ++i) {
      if (!rival_assets.empty()) {
        car_asset_indices[i] = rival_assets[(i - 1u) % rival_assets.size()];
      }
    }
    std::vector<size_t> unique_models;
    for (size_t idx : car_asset_indices) {
      if (std::find(unique_models.begin(), unique_models.end(), idx) == unique_models.end()) {
        unique_models.push_back(idx);
      }
    }
    std::printf("[%s] grid-cars: loaded=%zu distinct models\n", badge.c_str(), unique_models.size());
  }

  drive::CarParams base_params{};
  const double wr = 0.33;
  base_params.wheel_centres = {drive::Vec3{-0.80, wr, 1.32}, drive::Vec3{0.80, wr, 1.32},
                               drive::Vec3{-0.82, wr, -1.28}, drive::Vec3{0.82, wr, -1.28}};
  base_params.tyre_radius = {wr, wr, wr, wr};
  base_params.centre_of_mass = {0.0, 0.48, 0.04};
  base_params.physics_hz = handling_policy.substep_hz;
  if (const auto* cat_car = catalog->find_car_by_media(car_stats.media_name)) {
    if (cat_car->curb_weight > 500.0 && cat_car->curb_weight < 5000.0) {
      base_params.mass = cat_car->curb_weight;
    }
  }
  if (is_fm3 || is_fm4) drive::apply_tuning_to_car_params(tuning, base_params);

  race::RaceDirector director;
  std::vector<race::GridSlotPose> grid;
  if (showroom_mode) {
    race::GridSlotPose g{};
    const auto& m = backend->manifest();
    g.x = double(m.default_spawn[0]);
    g.y = double(backend->floor_y());
    g.z = double(m.default_spawn[2]);
    g.heading_rad = double(m.default_heading_rad);
    grid.assign(1, g);
  } else if (racing_line) {
    race::RaceRulesConfig rcfg{};
    rcfg.mode = race::RaceModeKind::kCircuitRace;
    rcfg.total_laps = 3;
    director.configure(*racing_line, rcfg, total_cars);
    grid = director.build_starting_grid(total_cars, /*row_spacing_m=*/7.5, /*lateral_offset_m=*/2.1);
    // Start player mid-pack so Chase camera frames rival cars ahead AND Cockpit/Hood/Bumper
    // Rearview Mirror RTT clearly frames trailing rival cars directly behind!
    if (total_cars > 2) {
      std::reverse(grid.begin(), grid.end());
      std::swap(grid[0], grid[total_cars / 2]);
    } else if (total_cars == 2) {
      std::reverse(grid.begin(), grid.end());
    }
  } else {
    race::GridSlotPose g{};
    const auto& m = backend->manifest();
    g.x = double(m.default_spawn[0]);
    g.z = double(m.default_spawn[2]);
    g.heading_rad = double(m.default_heading_rad);
    grid.assign(total_cars, g);
    if (total_cars > 1) {
      for (size_t i = 0; i < total_cars; ++i) {
        grid[i].x += (i % 2 == 0 ? -2.0 : 2.0);
        grid[i].z += double(i) * 6.5;
      }
    }
  }

  drive::FlatGround fallback_ground(0.0);
  const drive::Ground* ground = backend->collision().ground() ? backend->collision().ground() : &fallback_ground;

  std::vector<std::unique_ptr<drive::Vehicle>> vehicles;
  std::vector<drive::ConsumablesState> consumables(total_cars);
  std::vector<drive::PitStopController> pit_ctrls(total_cars);
  std::vector<std::unique_ptr<race::UnifiedSplineAiBrain>> brains;
  std::vector<std::array<float, 3>> car_paints(total_cars);

  // Load real FM3 Media/Physics/surfaceTypes.xml or FH2 off-road surface physics table (FM3-14, FH2-16).
  drive::SurfacePhysicsTable surface_table =
      is_fh2 ? drive::SurfacePhysicsTable::make_fh2_offroad_defaults() : drive::SurfacePhysicsTable::make_fm3_defaults();
  if (is_fm3 || is_fm4) {
    std::vector<uint8_t> surf_xml;
    if (vfs.read_file("media/physics/surfacetypes.xml", surf_xml, nullptr)) {
      drive::SurfacePhysicsTable parsed_surf;
      if (drive::parse_surface_types_xml(
              std::string_view(reinterpret_cast<const char*>(surf_xml.data()), surf_xml.size()), parsed_surf,
              nullptr) &&
          parsed_surf.size() > 0) {
        surface_table = std::move(parsed_surf);
        std::printf("[%s] surfaces: parsed Media/Physics/surfaceTypes.xml (%zu entries)\n", badge.c_str(),
                    surface_table.size());
      }
    }
  }

  const bool is_multiclass_mode = (lower_ascii(cfg.game_mode) == "multiclass");
  std::vector<int> grid_class_tiers(total_cars, 0);
  if (is_multiclass_mode && total_cars > 1) {
    for (size_t i = 0; i < total_cars; ++i) {
      // Split grid between faster LMP1 prototypes (tier 3) and GT2 sports cars (tier 1) for blue-flag passing.
      grid_class_tiers[i] = (i % 2 == 0) ? 3 : 1;
    }
  }

  uint64_t uploaded_world_gen = backend->visual_generation();
  for (size_t i = 0; i < total_cars; ++i) {
    car_paints[i] = (i == 0) ? (has_livery_base_paint ? livery_base_paint : mat_profile.default_hero_paint)
                             : kGridPaints[i % kGridPaints.size()];
    double gy = grid[i].y;
    double hit_y = 0.0;
    if (backend->collision().sample_height(grid[i].x, grid[i].z, hit_y)) gy = hit_y;

    auto veh = std::make_unique<drive::Vehicle>(base_params);
    veh->reset(drive::Vec3{grid[i].x, gy + 0.18, grid[i].z}, grid[i].heading_rad);
    veh->settle_on_ground(*ground);
    if (showroom_mode && i == 0) {
      const drive::Vec3 sp_settled = veh->position();
      showroom_cam.set_anchor(float(sp_settled.x), float(gy), float(sp_settled.z));
    }
    drive::init_consumables(consumables[i], base_params, tuning, 55.0);
    vehicles.push_back(std::move(veh));

    if (racing_line) {
      race::AiDriverProfile prof{};
      prof.skill = (i == 0) ? 0.96 : std::clamp(0.84 + double(i % 4) * 0.04, 0.78, 0.98);
      prof.preferred_lane = (i % 2 == 0) ? -0.22 : 0.22;
      if (is_multiclass_mode && total_cars > 1) {
        prof.race_class_tier = grid_class_tiers[i];
        prof.class_pace_scale = (prof.race_class_tier >= 3) ? 1.06 : 0.78;
        prof.yield_under_blue_flag = true;
      }
      auto brain = std::make_unique<race::UnifiedSplineAiBrain>(*racing_line, prof);
      if (is_multiclass_mode && total_cars > 1) {
        brain->set_field_class_tiers(grid_class_tiers);
      }
      brains.push_back(std::move(brain));
    }
  }
  if (is_multiclass_mode && total_cars > 1) {
    std::printf("[%s] multiclass-ai: enabled (LMP1 tier=3 vs GT2 tier=1, blue-flag passing active, cars=%zu)\n",
                badge.c_str(), total_cars);
  }

  TelemetryPage tel_page = static_cast<TelemetryPage>(cfg.telemetry_page);
  const std::string gpu_label = renderer.device_name();
  ui::List ui_list;

  // Live tyre skidmarks + particle VFX systems (ARCH-22).
  world::ParticleLibrary vfx_lib;
  populate_procedural_vfx_library(vfx_lib);
  world::ParticleSystem particle_sys;
  particle_sys.set_library(&vfx_lib);
  world::SkidMarkSystem skid_sys;
  double vfx_time = 0.0;
  std::vector<uint8_t> prev_board_smashed;
  std::vector<size_t> traffic_asset_indices;

  // Title-scoped career, showcase & race mode sessions (FH2 Open-World/Showcases, FM3 Motorsport, FM4 World Tour/Rivals).
  std::unique_ptr<shift::games::fh2::Fh2OpenWorldSession> fh2_session;
  std::unique_ptr<shift::games::fm3::Fm3MotorsportSession> fm3_session;
  std::unique_ptr<shift::games::fm4::Fm4CareerSession> fm4_career;
  fs::path fm4_save_path;
  shift::games::fh2::Fh2ShowcaseDirector showcase_dir;
  std::array<float, 3> festival_anchor{0.0f, 0.0f, 0.0f};
  float festival_anchor_heading = 0.0f;
  bool has_festival_anchor = false;
  const fs::path base_state_root = cfg.resolved_state_paths.root.has_parent_path()
                                       ? cfg.resolved_state_paths.root.parent_path().parent_path()
                                       : cfg.resolved_state_paths.root;
  const std::string mode_lo = lower_ascii(cfg.game_mode);
  if (!showroom_mode && is_fh2) {
    fh2_session = std::make_unique<shift::games::fh2::Fh2OpenWorldSession>();
    std::string serr;
    if (fh2_session->init(vfs, base_state_root, &serr)) {
      // Bind BVH collision ground-height sampler to Anthem.nav traffic & roaming drivatars.
      auto nav_ground_cb = [b = backend.get()](double x, double z, double /*y_hint*/, double& out_y) -> bool {
        return b->collision().sample_height(x, z, out_y);
      };
      if (auto* pop = fh2_session->navigation().traffic_population()) {
        pop->set_ground(nav_ground_cb);
      }
      if (auto* driv = fh2_session->navigation().drivatars()) {
        driv->set_ground(nav_ground_cb);
      }
      fh2_session->navigation().set_hour(cfg.hour);

      // Snap FH2 free-roam spawn onto a valid Anthem.nav road segment near the loaded world geometry
      // so the player starts on an open road with live AI traffic & roaming Drivatars immediately ahead.
      if (!cfg.have_spawn && !vehicles.empty() && !fh2_session->navigation().nav().ways.empty()) {
        const auto& nav = fh2_session->navigation().nav();
        const drive::Vec3 cur = vehicles[0]->position();
        double best_d2 = 1e18;
        double rx = cur.x, ry = cur.y, rz = cur.z, rhead = 0.0;
        bool found_road = false;
        for (size_t wi = 0; wi < nav.ways.size(); ++wi) {
          const auto& w = nav.ways[wi];
          if (w.node_count < 2) continue;
          for (uint32_t k = 0; k + 1 < w.node_count; ++k) {
            const uint32_t n0i = nav.way_node(uint32_t(wi), k);
            const uint32_t n1i = nav.way_node(uint32_t(wi), k + 1);
            if (n0i >= nav.nodes.size() || n1i >= nav.nodes.size()) continue;
            const auto& n0 = nav.nodes[n0i];
            const auto& n1 = nav.nodes[n1i];
            const double dx = double(n0.x) - cur.x;
            const double dz = double(n0.z) - cur.z;
            const double d2 = dx * dx + dz * dz;
            if (d2 >= best_d2 || d2 > 650.0 * 650.0) continue;
            double gy = double(n0.y);
            if (!backend->collision().sample_height(double(n0.x), double(n0.z), gy)) continue;
            const double sdx = double(n1.x - n0.x);
            const double sdz = double(n1.z - n0.z);
            if (sdx * sdx + sdz * sdz < 4.0) continue;
            best_d2 = d2;
            rx = double(n0.x);
            ry = gy;
            rz = double(n0.z);
            rhead = std::atan2(sdx, sdz);
            found_road = true;
          }
        }
        if (found_road) {
          vehicles[0]->reset(drive::Vec3{rx, ry + 0.18, rz}, rhead);
          vehicles[0]->settle_on_ground(*ground);
        }
        const drive::Vec3 p0 = vehicles[0]->position();
        const drive::Vec3 fwd0 = drive::rotate(vehicles[0]->orientation(), {0.0, 0.0, 1.0});
        const double h0 = std::atan2(fwd0.x, fwd0.z);
        const traffic::P3 tp0{float(p0.x), float(p0.y), float(p0.z)};
        (void)fh2_session->navigation().spawn_drivatar_ahead(tp0, h0, 16.0);
        (void)fh2_session->navigation().spawn_drivatar_ahead(tp0, h0, 34.0);
        for (int warm = 0; warm < 12; ++warm) {
          (void)fh2_session->navigation().step(0.1, double(warm) * 0.1, tp0, {0.0f, 0.0f, 0.0f}, h0, 0.0);
        }
      }

      // Pre-load up to 4 distinct traffic/drivatar car models from swappable_cars.
      if (!swappable_cars.empty()) {
        const size_t n = swappable_cars.size();
        const size_t stride = std::max<size_t>(1, n / 8u);
        const size_t start_off = (current_car_swap_idx + stride) % n;
        const std::string player_lo = lower_ascii(car_stats.media_name);
        size_t attempts = 0;
        for (size_t k = 0; k < n && traffic_asset_indices.size() < 4u && attempts < 16u; k += stride) {
          const std::string& tname = swappable_cars[(start_off + k) % n];
          const std::string tlo = lower_ascii(tname);
          if (tlo.empty() || tlo == "null" || tlo == player_lo) continue;
          ++attempts;
          LoadedCarStats tstats{};
          size_t tidx = player_asset_idx;
          std::string terr;
          if (!gpu_host.load_and_upload_car(vfs, *catalog, tname, default_car, mat_profile, tstats, tidx, terr)) {
            continue;
          }
          if (std::find(traffic_asset_indices.begin(), traffic_asset_indices.end(), tidx) !=
              traffic_asset_indices.end()) {
            continue;
          }
          traffic_asset_indices.push_back(tidx);
        }
        std::printf("[%s] traffic-cars: loaded=%zu distinct models\n", badge.c_str(), traffic_asset_indices.size());
      }
      prev_board_smashed = fh2_session->collectibles().board_smashed_flags();

      if (mode_lo == "roadtrip") (void)fh2_session->start_road_trip(0);
      else if (mode_lo == "bucketlist") (void)fh2_session->start_bucket_list(1);
      else if (mode_lo == "championship") (void)fh2_session->start_championship(1);

      const drive::Vec3 p_anch = vehicles[0]->position();
      const drive::Vec3 f_anch = drive::rotate(vehicles[0]->orientation(), {0.0, 0.0, 1.0});
      festival_anchor = {float(p_anch.x), float(p_anch.y), float(p_anch.z)};
      festival_anchor_heading = float(std::atan2(f_anch.x, f_anch.z));
      has_festival_anchor = true;

      const size_t sc_recs = showcase_dir.load_from_vfs(vfs);
      if (mode_lo == "showcase" || !cfg.showcase_name.empty()) {
        const std::string sc_target = cfg.showcase_name.empty() ? "jets" : cfg.showcase_name;
        if (!showcase_dir.start_showcase_by_name(sc_target, &festival_anchor, festival_anchor_heading)) {
          (void)showcase_dir.start_showcase(1, &festival_anchor, festival_anchor_heading);
        }
        std::printf("[FH2] showcase: started '%s' (vfs_recordings=%zu real_rec=%d)\n",
                    showcase_dir.hud_banner().c_str(), sc_recs, showcase_dir.using_real_recording() ? 1 : 0);
      }
      const auto hs = fh2_session->hud_summary();
      std::printf("[%s] career: hub=%s hubs=%d/%d boards=%d/%d barns=%d/%d cr=%lld xp=%d\n", badge.c_str(),
                  hs.active_hub_name.c_str(), hs.hubs_visited, hs.total_hubs, hs.bonus_boards_smashed,
                  hs.bonus_boards_total, hs.barns_collected, hs.barns_total, static_cast<long long>(hs.credits),
                  hs.driver_xp);
    } else {
      fh2_session.reset();
    }
  } else if (!showroom_mode && is_fm3) {
    fm3_session = std::make_unique<shift::games::fm3::Fm3MotorsportSession>();
    std::string serr;
    if (fm3_session->init(vfs, base_state_root, &serr)) {
      if (mlp_provider) {
        using Fm3Mode = shift::games::fm3::Fm3RaceMode;
        Fm3Mode fm3_mode = Fm3Mode::kCircuitRace;
        if (mode_lo == "drag") fm3_mode = Fm3Mode::kDrag;
        else if (mode_lo == "drift") fm3_mode = Fm3Mode::kDrift;
        else if (mode_lo == "timetrial" || mode_lo == "hotlap") fm3_mode = Fm3Mode::kTimeTrial;
        else if (mode_lo == "p2p" || mode_lo == "pointtopoint") fm3_mode = Fm3Mode::kPointToPoint;
        else if (mode_lo == "multiclass") fm3_mode = Fm3Mode::kMultiClass;
        else if (mode_lo == "freeplay") fm3_mode = Fm3Mode::kFreePlay;
        shift::games::fm3::Fm3RaceConfig rcfg{};
        rcfg.total_laps = 3;
        rcfg.grid_size = total_cars;
        (void)fm3_session->start_mode(fm3_mode, *mlp_provider, rcfg);
      }
      const std::string fm3_sum = fm3_session->hud_summary();
      std::printf("[%s] career: %s (events=%zu, calendar_days=%zu)\n", badge.c_str(), fm3_sum.c_str(),
                  fm3_session->catalog().events().size(), fm3_session->calendar().days.size());
    } else {
      fm3_session.reset();
    }
  } else if (is_fm4) {
    fm4_career = std::make_unique<shift::games::fm4::Fm4CareerSession>();
    fm4_save_path = shift::games::fm4::Fm4CareerSession::default_save_path(base_state_root);
    if (!cfg.no_save && fs::exists(fm4_save_path)) {
      (void)fm4_career->load(fm4_save_path, nullptr);
    }
    if (!fm4_career->loyalty_imported()) {
      const fs::path fm3_saves_dir = base_state_root / "games" / "fm3" / "saves";
      if (fs::exists(fm3_saves_dir)) {
        shift::games::fm4::Fm4LoyaltyImportResult lres{};
        if (fm4_career->import_fm3_loyalty(fm3_saves_dir, lres, nullptr) && !lres.already_imported) {
          std::printf("[FM4] loyalty-import: FM3 Lv %d -> +%lld CR, %zu gift cars\n", lres.fm3_driver_level,
                      static_cast<long long>(lres.bonus_cr_awarded), lres.gift_cars_awarded.size());
        }
      }
    }
    fm4_career->set_active_car_media(car_stats.media_name);
    const std::string active_mk = shift::games::fm4::Fm4CareerSession::infer_make_from_car_media(car_stats.media_name);
    std::printf("[FM4] career: World Tour S%d/%d (%s) - CR %lld - LVL %d - Affinity(%s)=Lv%d (%d%% off) - %s\n",
                fm4_career->world_tour_season(), shift::games::fm4::Fm4CareerSession::kMaxSeason,
                shift::games::fm4::Fm4CareerSession::season_name(fm4_career->world_tour_season()),
                static_cast<long long>(fm4_career->credits()), fm4_career->driver_level(), active_mk.c_str(),
                fm4_career->manufacturer_affinity(active_mk) ? fm4_career->manufacturer_affinity(active_mk)->level : 0,
                fm4_career->upgrade_discount_percent(active_mk), fm4_career->rivals_summary_text().c_str());
  }

  auto build_career_status = [&]() -> std::string {
    if (fh2_session) {
      const auto hs = fh2_session->hud_summary();
      char buf[192];
      std::snprintf(buf, sizeof(buf), "FH2 %s - CR %lld - LVL %d - BOARDS %d/%d - BARNS %d/%d",
                    hs.road_trip_active ? (std::string("ROAD TRIP: ") + hs.active_hub_name).c_str()
                                        : (hs.bucket_list_active ? hs.active_bucket_list_name.c_str() : hs.active_hub_name.c_str()),
                    static_cast<long long>(hs.credits), hs.driver_level, hs.bonus_boards_smashed, hs.bonus_boards_total,
                    hs.barns_collected, hs.barns_total);
      return buf;
    }
    if (fm3_session) {
      return fm3_session->hud_summary();
    }
    if (fm4_career) {
      const std::string mk = shift::games::fm4::Fm4CareerSession::infer_make_from_car_media(car_stats.media_name);
      const auto* aff = fm4_career->manufacturer_affinity(mk);
      const int aff_lv = aff ? aff->level : 0;
      const int disc = fm4_career->upgrade_discount_percent(mk);
      char buf[224];
      std::snprintf(buf, sizeof(buf), "FM4 WORLD TOUR S%d/%d (%s) - CR %lld - LVL %d - AFFINITY %s LV%d (%d%% OFF)",
                    fm4_career->world_tour_season(), shift::games::fm4::Fm4CareerSession::kMaxSeason,
                    shift::games::fm4::Fm4CareerSession::season_name(fm4_career->world_tour_season()),
                    static_cast<long long>(fm4_career->credits()), fm4_career->driver_level(), mk.c_str(), aff_lv, disc);
      return buf;
    }
    return {};
  };

  auto active_fh2_hub_name = [&]() -> std::string {
    if (fh2_session) {
      const auto hs = fh2_session->hud_summary();
      if (!hs.active_hub_name.empty()) return hs.active_hub_name;
    }
    return !cfg.hub_name.empty() ? cfg.hub_name : std::string("Nice");
  };

  auto build_ui_view_model = [&](const std::string& career_line,
                                 const std::string& radio_line) -> shift::ui::UiViewModel {
    shift::ui::UiViewModel vm{};
    const auto& veh = *vehicles[0];
    const drive::Vec3 vpos = veh.position();
    const float speed_kmh = float(std::fabs(veh.speed()) * 3.6);
    const float speed_mph = speed_kmh * 0.621371f;
    const float speed_disp = cfg.metric_units ? speed_kmh : speed_mph;
    const float rpm = float(veh.rpm());
    const int gear = veh.gear();
    const auto* prog = racing_line ? director.racer(0) : nullptr;
    const uint32_t lap = prog ? prog->lap : 1u;
    const uint32_t total_laps = (racing_line != nullptr) ? 3u : 1u;
    const uint32_t pos = prog ? prog->position : 1u;
    const bool dirty_lap = prog ? prog->dirty_lap : false;

    char buf[64];
    vm.set_number("player_x", float(vpos.x));
    vm.set_number("player_y", float(vpos.y));
    vm.set_number("player_z", float(vpos.z));
    vm.set_number("speed", speed_disp);
    vm.set_number("speed_kmh", speed_kmh);
    vm.set_number("speed_mph", speed_mph);
    std::snprintf(buf, sizeof(buf), "%.0f", double(speed_disp));
    vm.set_string("speed_text", buf);
    vm.set_string("speed_units", cfg.metric_units ? "KM/H" : "MPH");

    vm.set_number("rpm", rpm);
    vm.set_number("redline_rpm", float(veh.params().redline_rpm));
    std::snprintf(buf, sizeof(buf), "%.0f", double(rpm));
    vm.set_string("rpm_text", buf);

    vm.set_number("gear", float(gear));
    if (gear < 0) vm.set_string("gear_text", "R");
    else if (gear == 0) vm.set_string("gear_text", "N");
    else vm.set_string("gear_text", std::to_string(gear));

    vm.set_number("lap", float(lap));
    vm.set_number("total_laps", float(total_laps));
    std::snprintf(buf, sizeof(buf), "%u/%u", lap, total_laps);
    vm.set_string("lap_text", buf);

    vm.set_number("position", float(pos));
    vm.set_number("total_cars", float(total_cars));
    std::snprintf(buf, sizeof(buf), "%u/%zu", pos, total_cars);
    vm.set_string("position_text", buf);
    vm.set_flag("dirty_lap", dirty_lap);

    vm.set_string("car_name", resolve_car_label(car_stats.media_name));
    vm.set_string("track_name", track_label);
    vm.set_string("radio", radio_line);
    vm.set_string("soundtrack", radio_line);
    vm.set_string("career_status", career_line);
    vm.set_string("screen", multi_game_ui_screen_name(ui4_host.active_screen()));

    int64_t credits = 0;
    int64_t xp = 0;
    int level = 1;
    if (fh2_session) {
      const auto hs = fh2_session->hud_summary();
      credits = hs.credits;
      xp = hs.driver_xp;
      level = hs.driver_level;
      vm.set_string("active_hub", hs.active_hub_name);
      vm.set_string("hub", hs.active_hub_name);
      vm.set_number("hubs_visited", float(hs.hubs_visited));
      vm.set_number("total_hubs", float(hs.total_hubs));
      vm.set_number("boards_smashed", float(hs.bonus_boards_smashed));
      vm.set_number("boards_total", float(hs.bonus_boards_total));
      vm.set_number("barns_collected", float(hs.barns_collected));
      vm.set_number("barns_total", float(hs.barns_total));
    } else if (is_fh2) {
      const std::string fallback_hub = active_fh2_hub_name();
      vm.set_string("active_hub", fallback_hub);
      vm.set_string("hub", fallback_hub);
    } else if (fm3_session) {
      credits = fm3_session->progression().credits();
      xp = fm3_session->progression().driver_xp();
      level = fm3_session->progression().driver_level();
    } else if (fm4_career) {
      credits = fm4_career->credits();
      xp = fm4_career->driver_xp();
      level = fm4_career->driver_level();
    }
    vm.set_number("credits", float(credits));
    vm.set_string("credits_text", std::to_string(credits) + " CR");
    vm.set_number("xp", float(xp));
    vm.set_string("xp_text", std::to_string(xp) + " XP");
    vm.set_number("level", float(level));
    vm.set_string("level_text", "LVL " + std::to_string(level));
    return vm;
  };

  std::vector<VehicleVisualEffectsState> field_fx(total_cars);
  auto update_field_fx = [&](float dt_sec) {
    for (size_t i = 0; i < total_cars; ++i) {
      const float front_brake_c =
          float(0.5 * (consumables[i].tyres[0].brake_temp_c + consumables[i].tyres[1].brake_temp_c));
      const float rear_brake_c =
          float(0.5 * (consumables[i].tyres[2].brake_temp_c + consumables[i].tyres[3].brake_temp_c));
      field_fx[i] = MultiGameCameraRig::update_vehicle_effects(field_fx[i], *vehicles[i], front_brake_c, rear_brake_c,
                                                               float(has_tod ? tod_clock.hour() : cfg.hour), dt_sec);
    }
  };
  update_field_fx(0.0f);

  // Pillar 4 subsystems: Driving Assists, 3D Dynamic Braking Line, Multi-Car Rewind (15 s @ 20 Hz),
  // Pit-Stop fallback splines, Replay Director with TV Trackside Cams, and Live Photo Mode.
  DrivingAssistsConfig assists_cfg = assists_preset(cfg.assists_preset);
  if (!cfg.braking_line_mode.empty()) {
    assists_cfg.suggested_line = parse_braking_line_arg(cfg.braking_line_mode);
  } else {
    assists_cfg.suggested_line = SuggestedLineMode::kOff;
  }
  AssistTelemetry last_assist_tel{};

  std::vector<std::array<float, 3>> pit_in_spline;
  std::vector<std::array<float, 3>> pit_out_spline;
  if (racing_line && !showroom_mode) {
    build_fallback_pit_splines(*racing_line, pit_in_spline, pit_out_spline);
  }
  if (cfg.pit_demo && !pit_ctrls.empty()) {
    // Seed minor tyre wear & fuel burn so pit service telemetry shows a real pit stop.
    consumables[0].fuel_liters = std::max(8.0, consumables[0].fuel_capacity_liters * 0.35);
    for (auto& t : consumables[0].tyres) t.wear = 0.62;
    pit_ctrls[0].request_pit_entry();
  }

  MultiCarRewindBuffer rewind_buf;
  MultiGameReplayDirector replay_dir;
  if (racing_line && !showroom_mode) {
    std::vector<TracksideCameraPod> pods;
    const std::string tlo = lower_ascii(backend->manifest().world_name);
    std::vector<uint8_t> cam_xml_bytes;
    for (const std::string& cand : {std::string("media/tracks/") + tlo + "/tracksegcams.xml",
                                    std::string("media/tracks/") + tlo + "/ribbon_00/tracksegcams.xml"}) {
      if (vfs.read_file(cand, cam_xml_bytes, nullptr)) {
        pods = MultiGameReplayDirector::parse_track_seg_cams_xml(
            std::string_view(reinterpret_cast<const char*>(cam_xml_bytes.data()), cam_xml_bytes.size()));
        if (!pods.empty()) break;
      }
    }
    if (pods.empty()) {
      pods = MultiGameReplayDirector::build_trackside_tv_cameras(*racing_line, 210.0f);
    }
    replay_dir.set_track_cameras(std::move(pods));
    replay_dir.set_lap_length(float(racing_line->lap_length_m()));
  }

  MultiGamePhotoMode photo_mode;
  photo_mode.apply_preset(parse_photo_preset_arg(cfg.photo_preset));

  Fm4AutovistaController autovista;
  if (autovista_active) {
    autovista.reset(cfg.autovista_hotspot);
    std::printf("[%s] autovista: active hotspot='%s' slod=%d panels=H:%d/DL:%d/DR:%d/T:%d\n", badge.c_str(),
                autovista.active_hotspot_title(), car_stats.is_slod ? 1 : 0, car_stats.has_hood_mesh ? 1 : 0,
                car_stats.has_door_left_mesh ? 1 : 0, car_stats.has_door_right_mesh ? 1 : 0,
                car_stats.has_trunk_mesh ? 1 : 0);
  }

  // Pillar 5 / Option A: Interactive End-to-End Multi-Game Shell + Real Disc .str Localization
  // (Main Menu -> Event/Hub Picker -> Buy Cars / My Cars Garage -> Upgrade & Tuning -> Pre-Race -> Post-Race).
  MultiGameShell game_shell;
  RaceFlowController race_flow;
  std::string active_car_label = resolve_car_label(car_stats.media_name);

  auto build_autovista_specs = [&]() -> AutovistaVehicleSpecs {
    AutovistaVehicleSpecs sp{};
    sp.display_name = active_car_label;
    sp.make_name = shift::games::fm4::Fm4CareerSession::infer_make_from_car_media(car_stats.media_name);
    sp.year = 2012;
    sp.performance_index = 685;
    if (catalog) {
      std::string lookup_media = car_stats.media_name;
      if (lower_ascii(lookup_media).ends_with("_slod") && lookup_media.size() > 5u) {
        lookup_media.resize(lookup_media.size() - 5u);
      }
      if (const auto* cc = catalog->find_car_by_media(lookup_media)) {
        const std::string mk = resolve_make_label(cc->make_id, cc->media_name);
        if (!mk.empty()) sp.make_name = mk;
        if (cc->year > 1900) sp.year = int32_t(cc->year);
        if (cc->performance_index > 0) sp.performance_index = int32_t(cc->performance_index);
        if (cc->curb_weight > 400.0 && cc->curb_weight < 5000.0) {
          char wbuf[32];
          std::snprintf(wbuf, sizeof(wbuf), "%.0f KG", cc->curb_weight);
          sp.weight_label = wbuf;
        }
      }
    }
    sp.car_class = MultiGameShell::class_letter_for_pi(game_id, uint32_t(std::max(100, sp.performance_index)));
    if (sp.weight_label.empty()) sp.weight_label = "1495 KG";
    if (sp.power_label.empty()) {
      const int est_hp = std::clamp(220 + (sp.performance_index - 300), 180, 920);
      sp.power_label = std::to_string(est_hp) + " HP";
    }
    sp.is_slod = car_stats.is_slod;
    sp.has_hood_panel = car_stats.has_hood_mesh;
    sp.has_door_panels = car_stats.has_door_left_mesh || car_stats.has_door_right_mesh;
    sp.has_trunk_panel = car_stats.has_trunk_mesh;
    return sp;
  };

  auto sync_fm4_shell_context = [&]() {
    if (!fm4_career) return;
    ShellContext ctx{};
    ctx.fm4_world_tour_season = fm4_career->world_tour_season();
    ctx.fm4_world_tour_max_seasons = shift::games::fm4::Fm4CareerSession::kMaxSeason;
    const std::string mk = shift::games::fm4::Fm4CareerSession::infer_make_from_car_media(car_stats.media_name);
    ctx.fm4_affinity_make = mk;
    if (const auto* aff = fm4_career->manufacturer_affinity(mk)) {
      ctx.fm4_affinity_level = aff->level;
    }
    ctx.fm4_affinity_discount_pct = fm4_career->upgrade_discount_percent(mk);
    ctx.fm4_loyalty_imported = fm4_career->loyalty_imported();
    ctx.fm4_rivals_summary = fm4_career->rivals_summary_text();
    game_shell.set_context(ctx);
  };
  {
    uint64_t start_cr = 150000;
    uint32_t start_lv = 1;
    uint64_t start_xp = 0;
    if (fm3_session) {
      start_cr = std::max<uint64_t>(start_cr, uint64_t(std::max<int64_t>(0, fm3_session->progression().credits())));
      start_lv = std::max<uint32_t>(1u, uint32_t(std::max(1, fm3_session->progression().driver_level())));
      start_xp = uint64_t(std::max<int64_t>(0, fm3_session->progression().driver_xp()));
    } else if (fh2_session) {
      const auto hs = fh2_session->hud_summary();
      start_cr = std::max<uint64_t>(start_cr, uint64_t(std::max<int64_t>(0, hs.credits)));
      start_lv = std::max<uint32_t>(1u, uint32_t(std::max(1, hs.driver_level)));
      start_xp = uint64_t(std::max<int64_t>(0, hs.driver_xp));
    } else if (fm4_career) {
      start_cr = std::max<uint64_t>(start_cr, uint64_t(std::max<int64_t>(0, fm4_career->credits())));
      start_lv = std::max<uint32_t>(1u, uint32_t(std::max(1, fm4_career->driver_level())));
      start_xp = uint64_t(std::max<int64_t>(0, fm4_career->driver_xp()));
    }
    game_shell.init(game_id, badge, start_cr, start_lv, start_xp);
    sync_fm4_shell_context();

    std::vector<ShellCarEntry> shell_cars;
    const std::string active_media_lo = lower_ascii(car_stats.media_name);
    if (catalog) {
      for (const auto& c : catalog->cars()) {
        if (c.media_name.empty()) continue;
        const bool is_active = (lower_ascii(c.media_name) == active_media_lo);
        if (!is_active && shell_cars.size() >= 32) continue;
        if (!is_third_party) {
          const std::string zp = "media/cars/" + lower_ascii(c.media_name) + ".zip";
          if (!vfs.exists(zp)) continue;
        }
        ShellCarEntry e{};
        e.ordinal = c.id;
        e.media_name = c.media_name;
        const auto* mk = catalog->find_make(c.make_id);
        const std::string_view raw_mk = mk ? std::string_view(mk->display_name) : std::string_view{};
        e.display_name = loc.resolve_car_name(c.display_name, c.media_name, raw_mk);
        e.make_name = resolve_make_label(c.make_id, c.media_name);
        e.year = c.year > 1900 ? c.year : 2008;
        e.base_pi = c.performance_index > 50 ? c.performance_index : (is_active ? 685 : 550);
        e.current_pi = e.base_pi;
        e.class_letter = MultiGameShell::class_letter_for_pi(game_id, e.current_pi);
        e.price_cr = c.base_cost > 0 ? uint64_t(c.base_cost) : uint64_t(std::max(12000, e.base_pi * 120));
        e.owned = is_active || shell_cars.size() < 4;
        const float norm_pi = std::clamp(float(e.base_pi) / 999.0f, 0.25f, 0.99f);
        e.stats_0_10 = {std::clamp(norm_pi * 9.8f, 3.0f, 10.0f), std::clamp(norm_pi * 9.3f + 0.3f, 3.2f, 10.0f),
                        std::clamp(norm_pi * 9.6f + 0.2f, 3.0f, 10.0f), std::clamp(norm_pi * 9.0f + 0.4f, 3.0f, 10.0f),
                        std::clamp(norm_pi * 9.1f + 0.5f, 3.2f, 10.0f)};
        if (is_active) {
          shell_cars.insert(shell_cars.begin(), std::move(e));
        } else {
          shell_cars.push_back(std::move(e));
        }
      }
    }
    if (shell_cars.empty()) {
      ShellCarEntry e{};
      e.media_name = car_stats.media_name;
      e.display_name = active_car_label;
      e.make_name = loc.resolve_make_name({}, car_stats.media_name);
      e.year = 2009;
      e.base_pi = 885;
      e.current_pi = 885;
      e.class_letter = MultiGameShell::class_letter_for_pi(game_id, e.current_pi);
      e.price_cr = 120000;
      e.owned = true;
      shell_cars.push_back(std::move(e));
    }
    game_shell.set_catalog_cars(std::move(shell_cars));

    auto resolve_track_title = [&](std::string_view media_stem, std::string_view fallback) -> std::string {
      if (catalog && loc.table_count() > 0) {
        const std::string slo = lower_ascii(media_stem);
        for (const auto& t : catalog->tracks()) {
          if (lower_ascii(t.media_name) == slo || lower_ascii(t.short_name) == slo) {
            return loc.resolve_track_or_event_name(t.display_name, fallback);
          }
        }
      }
      return std::string(fallback);
    };

    std::vector<ShellEventEntry> shell_events;
    if (is_fh2) {
      shell_events = {
          {"fh2_nice", "Cote d'Azur Coastal Road Trip", "Nice Massena - 6.4 km - Class A", "Nice", 1, 18000, 1850, false},
          {"fh2_sisteron", "Sisteron Alpine Championship", "Sisteron - 4 Stages - Class S1", "Sisteron", 3, 25000, 2400, false},
          {"fh2_montellino", "Montellino Vineyard Sprint", "Montellino - Cross Country - Class A", "Montellino", 1, 20000, 2100, false},
          {"fh2_castelletto", "Castelletto Harbour Circuit", "Castelletto - 3 Laps - Class S1", "Castelletto", 3, 22000, 2200, false},
          {"fh2_sangiovanni", "San Giovanni Hillclimb", "San Giovanni - Point to Point - Class S2", "SanGiovanni", 1, 28000, 2750, false},
          {"fh2_saintmartin", "Saint-Martin Bucket List #1", "Saint-Martin - Speed Challenge", "SaintMartin", 1, 15000, 1600, false},
      };
    } else if (is_fm4 && fm4_career) {
      const std::string mk = shift::games::fm4::Fm4CareerSession::infer_make_from_car_media(car_stats.media_name);
      int32_t cls = 5;
      if (const auto* cc = catalog->find_car_by_media(car_stats.media_name); cc && cc->class_id > 0) {
        cls = cc->class_id;
      }
      const auto wt_cards = fm4_career->build_adaptive_event_cards(cls, mk);
      for (const auto& card : wt_cards) {
        ShellEventEntry se{};
        se.id = card.event_id;
        se.title = card.title;
        char sub[128];
        std::snprintf(sub, sizeof(sub), "%s - %s - %u Laps - +%lld Affinity XP", card.category.c_str(),
                      card.track_display.c_str(), card.laps, static_cast<long long>(card.affinity_xp_reward));
        se.subtitle = sub;
        se.world_or_hub = card.track_media;
        se.laps = card.laps;
        se.reward_cr = uint64_t(std::max<int64_t>(1000, card.base_cr_payout));
        se.reward_xp = uint32_t(std::max<int64_t>(250, card.driver_xp_reward));
        se.completed = (fm4_career->event_medal(card.event_id) != shift::games::fm4::Fm4EventMedal::kNone);
        shell_events.push_back(std::move(se));
      }
      for (const auto& rv : fm4_career->rivals_events()) {
        if (shell_events.size() >= 6u) break;
        const auto* ar = fm4_career->active_rival(rv.event_id);
        ShellEventEntry se{};
        se.id = rv.event_id;
        se.title = "RIVALS: " + rv.title;
        char sub[128];
        if (ar) {
          std::snprintf(sub, sizeof(sub), "Beat %s (%.2fs Clean) - Bounty %lld CR", ar->driver_tag.c_str(),
                        ar->lap_time_s, static_cast<long long>(ar->bounty_cr));
        } else {
          std::snprintf(sub, sizeof(sub), "Rivals Ladder Cleared (%d beaten)", rv.rivals_beaten);
        }
        se.subtitle = sub;
        se.world_or_hub = rv.track_media;
        se.laps = 2u;
        se.reward_cr = ar ? uint64_t(std::max<int64_t>(1000, ar->bounty_cr)) : 12000u;
        se.reward_xp = 1500u;
        se.completed = (rv.rivals_beaten > 0);
        shell_events.push_back(std::move(se));
      }
    } else {
      const std::string t_laguna = resolve_track_title("LagunaSeca", "Laguna Seca");
      const std::string t_maple = resolve_track_title("MapleValley", "Maple Valley");
      const std::string t_lemans = resolve_track_title("LeMans", "Le Mans");
      const std::string t_tsukuba = resolve_track_title("Tsukuba", "Tsukuba");
      const std::string t_fujimi = resolve_track_title("FujimiKaido", "Fujimi Kaido");
      shell_events = {
          {"fm3_laguna", t_laguna + " Endurance Cup", t_laguna + " - 3 Laps - Class R2", "LagunaSeca", 3, 18500, 1650, false},
          {"fm3_maple", t_maple + " GT Championship", t_maple + " - 3 Laps - Class A", "MapleValley", 3, 14500, 1350, false},
          {"fm3_lemans", t_lemans + " Prototype Cup", t_lemans + " - 2 Laps - Class R1", "LeMans", 2, 32000, 2800, false},
          {"fm3_tsukuba", t_tsukuba + " Clubman Sprint", t_tsukuba + " - 4 Laps - Class B", "Tsukuba", 4, 11000, 1150, false},
          {"fm3_fujimi", t_fujimi + " Mountain Touge", t_fujimi + " - Stage - Class S", "FujimiKaido", 1, 26000, 2400, false},
      };
    }
    game_shell.set_events(std::move(shell_events));
    game_shell.set_tuning(tuning);
    game_shell.set_assists(assists_cfg);

    const std::string init_title =
        is_fh2 ? "Cote d'Azur Championship - Stage 1" : (resolve_track_title(track_label, track_label) + " Grand Prix");
    race_flow.start_race(init_title, 3u, 18500u, 1850u, /*countdown=*/false);
    race_flow.step(0.0, 1u, false, 1u, uint32_t(std::max<size_t>(total_cars, 4u)), 82.47, true);
    const std::vector<std::string> init_standings = {
        "1. PLAYER  (" + active_car_label + ")  1:22.47",
        "2. M. ROSSI  (Porsche 962c)  +0.84s",
        "3. K. TAKAHASHI  (Audi R10 TDI)  +1.92s",
        "4. L. MULLER  (Peugeot 908)  +3.15s",
    };
    game_shell.set_post_race(
        race_flow.build_post_race_summary(assists_cfg, start_lv, start_xp, 2u, init_standings));
    race_flow.reset();

    // Probe real disc Livery.zip vinyl shape names for the interactive Livery Editor badge (UI-17 / FM3-30).
    if (!is_third_party) {
      std::vector<std::string> disc_shapes;
      for (const std::string& lv_path : {"media/livery.zip", "media/ui/livery.zip", "media/cars/livery.zip"}) {
        std::vector<uint8_t> lv_bytes;
        if (vfs.read_file(lv_path, lv_bytes, nullptr)) {
          std::vector<shift::vfs::ZipMemberInfo> members;
          if (shift::vfs::list_zip_members_from_bytes(lv_bytes, members, nullptr)) {
            for (const auto& m : members) {
              if (disc_shapes.size() >= 64) break;
              if (!m.name.empty() && m.name.back() != '/') disc_shapes.push_back(m.name);
            }
          }
          if (!disc_shapes.empty()) break;
        }
      }
      if (!disc_shapes.empty()) {
        game_shell.set_disc_vinyl_shapes(std::move(disc_shapes));
      }
    }

    if (!cfg.menu_screen.empty()) {
      game_shell.open_from_arg(cfg.menu_screen);
      std::printf("[%s] shell: opened %s (car='%s')\n", badge.c_str(),
                  MultiGameShell::screen_name(game_shell.active_screen()), active_car_label.c_str());
      if (game_shell.active_screen() == ShellScreen::kLiveryEditor) {
        cars::LiveryCompositor comp;
        cars::LiveryCanvas canvas;
        std::string lerr;
        if (comp.composite(game_shell.livery_document(), 1024u, canvas, /*apply_seam_bleed=*/true,
                           /*full_uv_mode=*/true)) {
          if (gpu_host.set_car_livery_rgba(player_asset_idx, canvas.rgba, canvas.width, canvas.height, lerr)) {
            car_paints[0] = game_shell.livery_document().base_paint_rgb;
            std::printf("[%s] livery-editor: initial rebake layers=%u %ux%u (%.2fms)\n", badge.c_str(),
                        canvas.layers_composited, canvas.width, canvas.height, canvas.compose_ms);
          }
        }
      }
    }
  }

  // Lazy + pre-warmed real disc .xds artwork (title logo, car thumbnails, manufacturer badges) for MultiGameShell.
  std::vector<bool> shell_art_loaded(game_shell.catalog_car_count(), false);
  auto ensure_shell_car_artwork = [&](size_t idx) {
    if (is_third_party || idx >= game_shell.catalog_car_count()) return;
    if (idx >= shell_art_loaded.size()) shell_art_loaded.resize(game_shell.catalog_car_count(), false);
    if (shell_art_loaded[idx]) return;
    shell_art_loaded[idx] = true;
    const ShellCarEntry* car = game_shell.catalog_car(idx);
    if (!car) return;
    const Ui4AtlasSlot thumb = ui_bridge.resolve_car_thumbnail(&renderer, vfs, car->ordinal, car->media_name, 256);
    const Ui4AtlasSlot make_logo = ui_bridge.resolve_manufacturer_logo(&renderer, vfs, car->make_name, 128);
    game_shell.set_car_artwork(idx, thumb.uv, thumb.valid, make_logo.uv, make_logo.valid);
  };
  auto ensure_shell_visible_artwork = [&]() {
    if (is_third_party) return;
    const size_t total = game_shell.catalog_car_count();
    if (total == 0) return;
    ensure_shell_car_artwork(0);
    if (const ShellCarEntry* active = game_shell.active_car()) {
      const std::string active_lo = lower_ascii(active->media_name);
      for (size_t i = 0; i < total; ++i) {
        if (const ShellCarEntry* c = game_shell.catalog_car(i); c && lower_ascii(c->media_name) == active_lo) {
          ensure_shell_car_artwork(i);
          break;
        }
      }
    }
    const ShellScreen scr = game_shell.active_screen();
    if (scr == ShellScreen::kGarage || scr == ShellScreen::kMainMenu) {
      const size_t cur = std::min(game_shell.garage_cursor(), total - 1u);
      const size_t lo = (cur > 6u) ? (cur - 6u) : 0u;
      const size_t hi = std::min(total, cur + 7u);
      for (size_t i = lo; i < hi; ++i) {
        ensure_shell_car_artwork(i);
      }
    }
  };
  if (is_fh2) {
    const Ui4AtlasSlot logo_slot = ui_bridge.resolve_horizon_sprite(&renderer, vfs, "E3/LogoMedium.xds", 256);
    if (logo_slot.valid && logo_slot.h > 0) {
      game_shell.set_title_logo(logo_slot.uv, float(logo_slot.w) / float(logo_slot.h));
    }
  }
  if (!is_third_party) {
    const size_t preload_count = std::min<size_t>(game_shell.catalog_car_count(), 14u);
    for (size_t i = 0; i < preload_count; ++i) {
      ensure_shell_car_artwork(i);
    }
    ensure_shell_visible_artwork();
  }

  auto snapshot_vehicles_vec = [&]() {
    std::vector<drive::Vehicle> out;
    out.reserve(total_cars);
    for (size_t i = 0; i < total_cars; ++i) out.push_back(*vehicles[i]);
    return out;
  };
  auto restore_vehicles_vec = [&](const std::vector<drive::Vehicle>& src) {
    const size_t n = std::min(total_cars, src.size());
    for (size_t i = 0; i < n; ++i) *vehicles[i] = src[i];
  };

  auto step_field = [&](bool interactive_player, const drive::Input& player_in) {
    std::vector<drive::Vehicle*> mut_ptrs(total_cars);
    std::vector<const drive::Vehicle*> const_ptrs(total_cars);
    for (size_t i = 0; i < total_cars; ++i) {
      mut_ptrs[i] = vehicles[i].get();
      const_ptrs[i] = vehicles[i].get();
    }

    for (size_t i = 0; i < total_cars; ++i) {
      drive::Input in{};
      if (i == 0 && interactive_player) {
        in = player_in;
        last_assist_tel = apply_driving_assists(assists_cfg, *vehicles[0], racing_line, in);
      } else if (i < brains.size() && brains[i]) {
        in = brains[i]->compute_input(i, *vehicles[i], const_ptrs, &consumables[i], &pit_ctrls[i],
                                      drive::Vehicle::kStep);
        if (i == 0) {
          last_assist_tel = apply_driving_assists(assists_cfg, *vehicles[0], racing_line, in);
        }
      } else {
        in.throttle = 0.85;
      }

      if (!pit_in_spline.empty() && pit_ctrls[i].state != drive::PitState::kOnTrack) {
        drive::Input pit_in{};
        if (pit_ctrls[i].step(*vehicles[i], consumables[i], tuning, pit_in_spline, pit_out_spline,
                              drive::Vehicle::kStep, pit_in)) {
          in = pit_in;
        }
      }

      if (handling_policy.enable_drafting && total_cars > 1) {
        vehicles[i]->set_draft(drive::compute_field_draft(i, const_ptrs));
      }
      {
        drive::DamageMods dmods = (handling_policy.enable_thermal_wear || handling_policy.enable_brake_fade)
                                      ? consumables[i].to_damage_mods()
                                      : drive::DamageMods{};
        uint8_t ground_surf_id = 0;
        for (const auto& w : vehicles[i]->wheels()) {
          if (w.contact && w.surface != 0) {
            ground_surf_id = w.surface;
            break;
          }
        }
        const drive::SurfacePhysicsEntry surf = surface_table.classify_from_ground_material(ground_surf_id, is_fh2);
        vehicles[i]->set_damage_mods(drive::surface_to_vehicle_mods(surf, dmods));
      }
      vehicles[i]->step(in, *ground);
      drive::step_consumables(consumables[i], *vehicles[i], tuning, handling_policy, drive::Vehicle::kStep);
    }

    vfx_time += drive::Vehicle::kStep;
    update_field_fx(float(drive::Vehicle::kStep));

    // Record 20 Hz multi-car Rewind & Replay snapshots (internally throttled to 0.05 s intervals).
    if (!showroom_mode) {
      const auto vcopy = snapshot_vehicles_vec();
      rewind_buf.record(vfx_time, vcopy, consumables, pit_ctrls);
      replay_dir.record_frame(vfx_time, vcopy);
    }

    // Live tyre skidmarks & smoke/exhaust VFX for player + up to 7 nearby AI cars (ARCH-22).
    const size_t vfx_car_count = std::min(total_cars, size_t(8));
    for (size_t i = 0; i < vfx_car_count; ++i) {
      const auto& veh = *vehicles[i];
      const drive::Vec3 cpos = veh.position();
      const drive::Quat crot = veh.orientation();
      const drive::Vec3 cvel = veh.velocity();
      const drive::Vec3 cfwd = drive::rotate(crot, drive::Vec3{0.0, 0.0, 1.0});
      const drive::Vec3 cright = drive::rotate(crot, drive::Vec3{1.0, 0.0, 0.0});
      const drive::Vec3 cup = drive::rotate(crot, drive::Vec3{0.0, 1.0, 0.0});

      world::VehicleVfxInput vfx_in{};
      vfx_in.vehicle_slot = uint32_t(i);
      vfx_in.car_pos = {float(cpos.x), float(cpos.y), float(cpos.z)};
      vfx_in.car_vel = {float(cvel.x), float(cvel.y), float(cvel.z)};
      vfx_in.car_forward = {float(cfwd.x), float(cfwd.y), float(cfwd.z)};
      vfx_in.car_right = {float(cright.x), float(cright.y), float(cright.z)};
      vfx_in.car_up = {float(cup.x), float(cup.y), float(cup.z)};
      vfx_in.norm_rpm = float(veh.rpm() / std::max(1000.0, veh.params().redline_rpm));
      vfx_in.throttle = float(veh.applied_throttle());
      const drive::Vec3 tip_l = cpos + drive::rotate(crot, drive::Vec3{-0.45, 0.32, -2.15});
      const drive::Vec3 tip_r = cpos + drive::rotate(crot, drive::Vec3{0.45, 0.32, -2.15});
      vfx_in.exhaust_tips[0] = {float(tip_l.x), float(tip_l.y), float(tip_l.z)};
      vfx_in.exhaust_tips[1] = {float(tip_r.x), float(tip_r.y), float(tip_r.z)};
      vfx_in.exhaust_tip_count = 2;

      const auto& wheels = veh.wheels();
      const auto& radii = veh.params().tyre_radius;
      const std::array<float, 3> surf_n =
          (cup.y >= 0.45) ? std::array<float, 3>{float(cup.x), float(cup.y), float(cup.z)}
                          : std::array<float, 3>{0.0f, 1.0f, 0.0f};
      for (size_t wi = 0; wi < 4; ++wi) {
        const auto& w = wheels[wi];
        const double wrad = radii[wi];
        const drive::Vec3 wcontact =
            cpos + drive::rotate(crot, drive::Vec3{w.centre.x, w.centre.y - wrad, w.centre.z});
        const double cs = std::cos(w.steer);
        const double sn = std::sin(w.steer);
        const drive::Vec3 wfwd = drive::rotate(crot, drive::Vec3{sn, 0.0, cs});
        const drive::Vec3 wright = drive::rotate(crot, drive::Vec3{cs, 0.0, -sn});

        world::WheelVfxInput wv{};
        wv.grounded = w.contact;
        wv.contact_pos = {float(wcontact.x), float(wcontact.y), float(wcontact.z)};
        wv.surface_normal = surf_n;
        wv.wheel_right = {float(wright.x), float(wright.y), float(wright.z)};
        wv.wheel_forward = {float(wfwd.x), float(wfwd.y), float(wfwd.z)};
        wv.tyre_width_m = (wi < 2) ? 0.24f : 0.28f;
        wv.slip_combined = float(std::hypot(w.slip_ratio, w.slip_angle));
        wv.wheel_speed_mps = float(std::fabs(w.omega * wrad));
        const drive::SurfacePhysicsEntry wsurf = surface_table.classify_from_ground_material(w.surface, is_fh2);
        wv.surface_index = w.surface;
        wv.surface.skid_r = (wsurf.dust_weight > 0.35f) ? 86u : 22u;
        wv.surface.skid_g = (wsurf.dust_weight > 0.35f) ? 72u : 22u;
        wv.surface.skid_b = (wsurf.dust_weight > 0.35f) ? 54u : 24u;
        wv.surface.skid_a = uint8_t(0.85f * 255.0f);
        wv.surface.skid_texture_index = (wsurf.dust_weight > 0.35f) ? 1 : 0;
        wv.surface.skid_min_intensity = 0.30f;
        wv.surface.smoke_weight = wsurf.smoke_weight;
        wv.surface.dust_weight = wsurf.dust_weight;

        vfx_in.wheels[wi] = wv;
        skid_sys.update_vehicle_wheel(i, wi, wv, float(vfx_time));
      }
      particle_sys.update_vehicle(vfx_in, float(drive::Vehicle::kStep));
    }

    if (total_cars > 1) {
      const auto contact_stats = drive::resolve_multi_car_contacts(mut_ptrs, consumables);
      if (contact_stats.contact_pairs > 0) {
        const float impact_speed = std::max(4.0f, float(contact_stats.max_closing_speed_ms));
        for (size_t a = 0; a < total_cars; ++a) {
          const drive::Vec3 pa = vehicles[a]->position();
          for (size_t b = a + 1; b < total_cars; ++b) {
            const drive::Vec3 pb = vehicles[b]->position();
            const double dx = pb.x - pa.x;
            const double dy = pb.y - pa.y;
            const double dz = pb.z - pa.z;
            const double dist2 = dx * dx + dy * dy + dz * dz;
            if (dist2 < 25.0) {
              const double dist = std::max(0.01, std::sqrt(dist2));
              const std::array<float, 3> mid{float(0.5 * (pa.x + pb.x)), float(0.5 * (pa.y + pb.y) + 0.65),
                                             float(0.5 * (pa.z + pb.z))};
              const std::array<float, 3> nrm{float(dx / dist), 0.35f, float(dz / dist)};
              const drive::Vec3 va = vehicles[a]->velocity();
              const drive::Vec3 vb = vehicles[b]->velocity();
              const std::array<float, 3> avg_vel{float(0.5 * (va.x + vb.x)), float(0.5 * (va.y + vb.y)),
                                                 float(0.5 * (va.z + vb.z))};
              particle_sys.spawn_collision_impact(mid, nrm, avg_vel, impact_speed, true);
            }
          }
        }
      }
    }
    if (racing_line) {
      director.step(const_ptrs, drive::Vehicle::kStep);
    }
    if (fh2_session) {
      fh2_session->step(drive::Vehicle::kStep, *vehicles[0], false);
      const drive::Vec3 p_now = vehicles[0]->position();
      if (showcase_dir.active()) {
        showcase_dir.step(drive::Vehicle::kStep, {float(p_now.x), float(p_now.y), float(p_now.z)});
      }
      if (backend->update_streaming(p_now.x, p_now.z, 450.0) &&
          backend->visual_generation() != uploaded_world_gen) {
        uploaded_world_gen = backend->visual_generation();
        ground = backend->collision().ground() ? backend->collision().ground() : &fallback_ground;
        size_t new_tris = 0, new_tex = 0;
        std::string st_err;
        if (gpu_host.upload_world(*backend, mat_profile, has_mlp ? &mlp : nullptr, vfs, new_tris, new_tex, st_err)) {
          std::printf("[%s] stream-world: gen=%llu chunks=%zu tris=%zu textures=%zu at (%.0f, %.0f)\n",
                      badge.c_str(), static_cast<unsigned long long>(uploaded_world_gen), gpu_host.world_chunk_count(),
                      new_tris, new_tex, p_now.x, p_now.z);
        }
      }
      const auto& now_smashed = fh2_session->collectibles().board_smashed_flags();
      const auto& boards = fh2_session->collectibles().boards();
      if (prev_board_smashed.size() != now_smashed.size()) {
        prev_board_smashed = now_smashed;
      } else {
        const drive::Vec3 pvel = vehicles[0]->velocity();
        const std::array<float, 3> pvel_f{float(pvel.x), float(pvel.y), float(pvel.z)};
        for (size_t bi = 0; bi < now_smashed.size() && bi < boards.size(); ++bi) {
          if (now_smashed[bi] != 0 && prev_board_smashed[bi] == 0) {
            double gy = boards[bi].position[1];
            double hit_y = 0.0;
            if (backend->collision().sample_height(boards[bi].position[0], boards[bi].position[2], hit_y)) {
              gy = hit_y;
            }
            const std::array<float, 3> bpos{float(boards[bi].position[0]), float(gy + 0.9),
                                            float(boards[bi].position[2])};
            particle_sys.spawn_burst("sparkscollision", bpos, {0.0f, 1.0f, 0.0f}, pvel_f, 18, 1.25f, float(gy));
            particle_sys.spawn_burst("dust1", bpos, {0.0f, 1.0f, 0.0f}, pvel_f, 14, 1.10f, float(gy));
            prev_board_smashed[bi] = now_smashed[bi];
          }
        }
      }
    } else if (fm3_session && mlp_provider) {
      (void)fm3_session->step(drive::Vehicle::kStep, mut_ptrs, consumables);
    }
    particle_sys.step(float(drive::Vehicle::kStep), {1.0f, 0.0f, 0.0f}, 1.5f);
  };

  auto build_minimap_markers = [&]() {
    std::vector<MinimapCarMarker> markers;
    markers.reserve(total_cars);
    for (size_t i = 0; i < total_cars; ++i) {
      const auto p = vehicles[i]->position();
      const auto fwd = drive::rotate(vehicles[i]->orientation(), drive::Vec3{0.0, 0.0, 1.0});
      MinimapCarMarker m{};
      m.world_x = p.x;
      m.world_z = p.z;
      m.heading_rad = std::atan2(fwd.x, fwd.z);
      m.is_player = (i == 0);
      m.color_rgba = ui::rgba(uint8_t(std::clamp(car_paints[i][0] * 255.0f, 0.0f, 255.0f)),
                              uint8_t(std::clamp(car_paints[i][1] * 255.0f, 0.0f, 255.0f)),
                              uint8_t(std::clamp(car_paints[i][2] * 255.0f, 0.0f, 255.0f)), 255);
      markers.push_back(m);
    }
    return markers;
  };

  MultiGameAudioHost audio_host;
  const bool start_muted = !cfg.sound;
  if (audio_host.init(vfs, game_id, start_muted, cfg.headless, nullptr)) {
    (void)audio_host.load_car_engine_bank(car_stats.media_name, vehicles[0]->params().redline_rpm);
    std::printf("[%s] audio-live: device=%d tracks=%zu muted=%d real_xma_engine=%d bank=%s loops=%zu now=%s\n",
                badge.c_str(), audio_host.device_active() ? 1 : 0, audio_host.discovered_track_count(),
                audio_host.muted() ? 1 : 0, audio_host.using_real_xma_engine() ? 1 : 0,
                audio_host.active_engine_bank_name().empty() ? "-" : audio_host.active_engine_bank_name().c_str(),
                audio_host.loaded_engine_loops(), audio_host.now_playing_label().c_str());
  }

  // Optional FMV intro playback (--play-intro [vpath], ARCH-33 / FM3-06):
  // Supports Bink 1 (.bik for FM3) and WMV9/ASF (.wmv for FH2/FH1), skippable interactively or
  // frame-captured to --out in headless mode.
  if (cfg.play_intro) {
    std::string intro_vpath;
    if (!cfg.intro_video_vpath.empty() && vfs.exists(cfg.intro_video_vpath)) {
      intro_vpath = cfg.intro_video_vpath;
    } else {
      for (std::string_view cand : audio::default_intro_video_candidates(game_id)) {
        if (vfs.exists(cand)) {
          intro_vpath = std::string(cand);
          break;
        }
      }
      if (intro_vpath.empty()) {
        uint64_t best_sz = 0;
        for (std::string_view dir : {"media/ui/videos", "media/videos", "videos"}) {
          for (const auto& f : vfs.list_files(dir)) {
            if (!ends_with_ci(f, ".bik") && !ends_with_ci(f, ".wmv")) continue;
            const std::string fl = lower_ascii(f);
            if (fl.find("loading") != std::string::npos) continue;
            const uint64_t sz = vfs.file_size(f).value_or(1ull);
            if (intro_vpath.empty() || sz > best_sz) {
              best_sz = sz;
              intro_vpath = f;
            }
          }
        }
      }
    }
    if (!intro_vpath.empty()) {
      std::vector<uint8_t> vid_bytes;
      const uint64_t fsz = vfs.file_size(intro_vpath).value_or(0ull);
      const uint64_t read_len = (fsz > 0) ? std::min<uint64_t>(fsz, 8ull * 1024ull * 1024ull) : 0ull;
      bool read_ok = false;
      if (read_len > 0) {
        read_ok = vfs.read_file_range(intro_vpath, 0, size_t(read_len), vid_bytes, nullptr);
      }
      if (!read_ok) read_ok = vfs.read_file(intro_vpath, vid_bytes, nullptr);
      std::string verr;
      auto decoder = read_ok ? audio::create_video_decoder_for_bytes(vid_bytes, &verr) : nullptr;
      if (decoder && decoder->is_open()) {
        const auto& vinfo = decoder->info();
        const uint32_t target_frame =
            vinfo.frame_count > 12u ? std::min<uint32_t>(12u, vinfo.frame_count / 4u) : 0u;
        (void)decoder->seek_frame(target_frame);
        std::vector<uint8_t> frame_rgba;
        double pts_s = 0.0;
        const bool decoded = decoder->decode_next_rgba(frame_rgba, &pts_s);
        std::printf("[%s] fmv-intro: path=%s codec=%s %ux%u fps=%.2f frames=%u audio=%u decoded=%d\n", badge.c_str(),
                    intro_vpath.c_str(), vinfo.codec_tag.c_str(), vinfo.width, vinfo.height, vinfo.fps,
                    vinfo.frame_count, vinfo.audio_tracks, decoded ? 1 : 0);
        if (cfg.headless && decoded && !cfg.out.empty() && vinfo.width > 0 && vinfo.height > 0 &&
            frame_rgba.size() >= size_t(vinfo.width) * size_t(vinfo.height) * 4u) {
          if (stbi_write_png(cfg.out.c_str(), int(vinfo.width), int(vinfo.height), 4, frame_rgba.data(),
                             int(vinfo.width * 4u))) {
            std::printf("[%s] fmv-wrote %s (%ux%u, frame=%u, pts=%.2fs)\n", badge.c_str(), cfg.out.c_str(),
                        vinfo.width, vinfo.height, target_frame, pts_s);
          }
          audio_host.shutdown();
          gpu_host.shutdown();
          return 0;
        }
      } else {
        std::printf("[%s] fmv-intro: skipped %s (%s)\n", badge.c_str(), intro_vpath.c_str(), verr.c_str());
      }
    } else {
      std::printf("[%s] fmv-intro: no .bik/.wmv intro video found in VFS\n", badge.c_str());
    }
  }

  MultiGameCameraRig cam_rig;
  cam_rig.set_mode(parse_camera_mode_arg(cfg.view));
  cam_rig.reset_smoothing(*vehicles[0]);

  auto build_poses_with_fx = [&](bool is_cockpit) {
    std::vector<GpuCarPose> poses;
    poses.reserve(total_cars + 16u);
    const std::vector<ReplayCarPose> replay_cars = replay_dir.is_active() ? replay_dir.evaluate_cars()
                                                                          : std::vector<ReplayCarPose>{};
    const double cur_hour = has_tod ? tod_clock.hour() : cfg.hour;
    double wrapped_hour = std::fmod(cur_hour, 24.0);
    if (wrapped_hour < 0.0) wrapped_hour += 24.0;
    const bool has_switch_curve = has_tod && (tod_system.active_preset(tod_clock).curves.count("SwitchOnLights") > 0);
    const bool dusk_or_night =
        has_switch_curve ? (tod_state.switch_on_lights > 0.15f)
                         : (has_tod ? (tod_state.switch_on_lights > 0.15f || tod_state.is_moon ||
                                       wrapped_hour < 6.5 || wrapped_hour > 18.0)
                                    : (wrapped_hour < 6.5 || wrapped_hour > 18.0 ||
                                       (is_fm4 && (tod_preset == world::IblTodPreset::kDusk ||
                                                   tod_preset == world::IblTodPreset::kNight))));

    for (size_t i = 0; i < total_cars; ++i) {
      auto p = make_gpu_car_pose(*vehicles[i], car_paints[i], car_asset_indices[i]);
      if (i < replay_cars.size()) {
        const auto& rc = replay_cars[i];
        p.position = {rc.pos[0], rc.pos[1], rc.pos[2]};
        p.orientation = drive::Quat{rc.ori_wxyz[1], rc.ori_wxyz[2], rc.ori_wxyz[3], rc.ori_wxyz[0]};
        for (size_t wi = 0; wi < 4; ++wi) {
          p.wheels[wi].steer_rad = (wi < 2) ? rc.steer_rad : 0.0f;
          p.wheels[wi].spin_rad = rc.wheel_spin_rad;
        }
        p.brake_lights_on = (rc.brake > 0.1f);
      } else {
        p.brake_lights_on = field_fx[i].brake_lights_on;
      }
      p.brake_glow_front = field_fx[i].brake_glow_front;
      p.brake_glow_rear = field_fx[i].brake_glow_rear;
      p.active_aero_deploy = field_fx[i].active_aero_deploy;
      p.headlights_on = dusk_or_night;
      p.reverse_lights_on = field_fx[i].reverse_lights_on;
      p.steer_wheel_rad = float(vehicles[i]->shaped_input().steer) * 2.2f;
      p.is_cockpit_view = (i == 0 && is_cockpit);
      if (i == 0 && autovista_active) {
        autovista.apply_to_car_pose(p);
      }
      poses.push_back(p);
    }

    if (fh2_session) {
      const drive::Vec3 ppos = vehicles[0]->position();

      if (fh2_session->navigation().ready()) {
        auto append_ambient_car = [&](uint32_t id, const traffic::P3& pos, double heading, double speed,
                                      double steer_angle, bool braking, bool reversing, bool flash_lamps,
                                      size_t asset_salt, size_t paint_salt) {
          const double dx = pos.x - ppos.x;
          const double dz = pos.z - ppos.z;
          if (dx * dx + dz * dz > 350.0 * 350.0) return;

          double py = pos.y;
          double gy = 0.0;
          if (backend->collision().sample_height(pos.x, pos.z, gy)) {
            py = gy;
          }

          GpuCarPose p{};
          p.position = drive::Vec3{pos.x, py, pos.z};
          const double half_h = heading * 0.5;
          p.orientation = drive::Quat{0.0, std::sin(half_h), 0.0, std::cos(half_h)};
          p.asset_index = traffic_asset_indices.empty()
                              ? player_asset_idx
                              : traffic_asset_indices[(size_t(id) + asset_salt) % traffic_asset_indices.size()];
          p.paint = kGridPaints[(size_t(id) + paint_salt) % kGridPaints.size()];
          const float spin = float(vfx_time * speed / 0.33);
          const float steer_f = float(steer_angle);
          for (size_t wi = 0; wi < 4; ++wi) {
            p.wheels[wi].local_centre = {float(base_params.wheel_centres[wi].x), float(base_params.wheel_centres[wi].y),
                                         float(base_params.wheel_centres[wi].z)};
            p.wheels[wi].steer_rad = (wi < 2) ? steer_f : 0.0f;
            p.wheels[wi].spin_rad = spin;
            p.wheels[wi].radius = float(base_params.tyre_radius[wi]);
            p.wheels[wi].right_side = (wi == 1 || wi == 3);
          }
          p.steer_wheel_rad = steer_f * 2.2f;
          p.headlights_on = dusk_or_night || flash_lamps;
          p.brake_lights_on = braking;
          p.reverse_lights_on = reversing;
          p.is_cockpit_view = false;
          poses.push_back(p);
        };

        if (const auto* pop = fh2_session->navigation().traffic_population()) {
          for (const auto& c : pop->cars()) {
            if (c.alpha <= 0.05f) continue;
            const bool braking = (c.accel < -1.0) || (c.speed < 0.5);
            append_ambient_car(c.id, c.position, c.heading, c.speed, c.steer_angle, braking, false, c.flash_headlamps,
                               0u, 1u);
          }
        }
        if (const auto* driv = fh2_session->navigation().drivatars()) {
          for (const auto& c : driv->cars()) {
            append_ambient_car(c.id, c.position, c.heading, c.speed, c.steer_angle, c.braking, c.reversing, false, 2u,
                               3u);
          }
        }
      }

      // Publish visible unsmashed FH2 bonus boards within 300 m of player.
      std::vector<BonusBoardPose> visible_boards;
      const auto& boards = fh2_session->collectibles().boards();
      const auto& smashed = fh2_session->collectibles().board_smashed_flags();
      for (size_t bi = 0; bi < boards.size(); ++bi) {
        if (bi < smashed.size() && smashed[bi] != 0) continue;
        const double bx = boards[bi].position[0];
        const double bz = boards[bi].position[2];
        const double dx = bx - ppos.x;
        const double dz = bz - ppos.z;
        if (dx * dx + dz * dz > 300.0 * 300.0) continue;
        double gy = boards[bi].position[1];
        double hit_y = 0.0;
        if (backend->collision().sample_height(bx, bz, hit_y)) gy = hit_y;
        const float yaw = std::fmod(float(boards[bi].id) * 1.13f, 6.2831853f);
        visible_boards.push_back(BonusBoardPose{
            {float(bx), float(gy), float(bz)},
            yaw,
            boards[bi].kind == shift::games::fh2::Fh2BonusBoardKind::kFastTravel,
        });
      }
      gpu_host.set_bonus_boards(visible_boards);

      // Publish animated Horizon festival sail-banners & live Showcase rival prop (FH2-24).
      if (has_festival_anchor) {
        const auto banners = shift::games::fh2::build_festival_banners(
            festival_anchor, festival_anchor_heading, float(vfx_time), 8u);
        std::vector<FestivalBannerGpuPose> gpu_banners;
        gpu_banners.reserve(banners.size());
        for (const auto& bn : banners) {
          double bgy = bn.position[1];
          double hit_y = 0.0;
          if (backend->collision().sample_height(bn.position[0], bn.position[2], hit_y)) bgy = hit_y;
          gpu_banners.push_back(FestivalBannerGpuPose{
              {bn.position[0], float(bgy), bn.position[2]}, bn.yaw_rad, bn.sway_rad, bn.height_m, bn.style});
        }
        gpu_host.set_festival_banners(gpu_banners);
      }
      if (showcase_dir.active()) {
        const auto rpose = showcase_dir.rival_pose();
        const drive::Vec3 pfwd = drive::rotate(vehicles[0]->orientation(), {0.0, 0.0, 1.0});
        const float player_yaw = std::atan2(float(pfwd.x), float(pfwd.z));
        ShowcaseRivalGpuPose sr{};
        sr.active = true;
        // Frame the 3-jet Frecce Tricolori V-formation soaring cleanly in the center sky below the top HUD cards.
        sr.position = {float(ppos.x) + float(pfwd.x) * 76.0f,
                       float(ppos.y) + 10.8f + std::sin(float(vfx_time) * 0.9f) * 1.1f,
                       float(ppos.z) + float(pfwd.z) * 76.0f};
        sr.yaw_rad = player_yaw + 0.12f;
        sr.pitch_rad = -0.05f + rpose.pitch_rad * 0.20f;
        sr.roll_rad = 0.18f * std::sin(float(vfx_time) * 0.8f);
        sr.scale = 1.15f;
        gpu_host.set_showcase_rival(sr);
      } else {
        gpu_host.set_showcase_rival(ShowcaseRivalGpuPose{});
      }
    }

    return poses;
  };

  auto sync_post_and_lut = [&](const float vp[16], const CameraProjParams& cam_proj, bool is_cockpit, float dt_sec,
                               float elapsed_sec) {
    if (!renderer.post()) return;
    int zone_idx = -1;
    if (has_tod && !vehicles.empty()) {
      const drive::Vec3 vpos = vehicles[0]->position();
      zone_idx = tod_system.zones.find_zone(float(vpos.x), float(vpos.z));
      const bool reset_zones = !zone_blender.initialized || cfg.headless;
      if (reset_zones) {
        zone_blender.update(tod_system.zones, tod_system.post_config, float(vpos.x), float(vpos.z), 0.0f, true);
      } else if (dt_sec > 0.0f) {
        zone_blender.update(tod_system.zones, tod_system.post_config, float(vpos.x), float(vpos.z), dt_sec, false);
      }
    }

    const bool active_lut = has_tod ? has_fh2_lut : has_track_lut;
    const bool is_night_preset = is_fm4 && (tod_preset == world::IblTodPreset::kNight);
    const PostSettings ps = build_multi_game_post_settings(
        cfg, has_tod, tod_system, tod_state, zone_blender, backend->lighting(), sky_sample, is_night_preset,
        showroom_mode, active_lut, is_cockpit, vp, cam_proj, dt_sec, elapsed_sec);
    renderer.set_post_settings(ps);

    if (has_tod && has_fh2_lut) {
      const bool reset_lut = !have_uploaded_fh2_lut || cfg.headless;
      if (!have_uploaded_fh2_lut || zone_idx != last_lut_zone ||
          std::fabs(tod_state.day_color_grade - last_lut_day) > 0.005f ||
          std::fabs(tod_state.night_color_grade - last_lut_night) > 0.005f) {
        last_lut_zone = zone_idx;
        last_lut_day = tod_state.day_color_grade;
        last_lut_night = tod_state.night_color_grade;
        target_post_lut = world::ColorLut16::blend(tod_system.zones.day_lut_for(zone_idx),
                                                   tod_system.zones.night_lut_for(zone_idx),
                                                   tod_state.day_color_grade, tod_state.night_color_grade);
        if (reset_lut) {
          lut_blender.snap(target_post_lut);
          have_uploaded_fh2_lut = true;
          post_lut_blending = false;
          renderer.set_post_lut(lut_blender.current.rgba);
        } else {
          post_lut_blending = true;
        }
      }
      if (post_lut_blending && have_uploaded_fh2_lut && dt_sec > 0.0f) {
        const float zone_lerp_s =
            (zone_idx >= 0 && size_t(zone_idx) < tod_system.zones.zones.size())
                ? std::max(tod_system.zones.zones[size_t(zone_idx)].lerp_time, 1.0f)
                : 15.0f;
        const float lut_tau = std::clamp(zone_lerp_s * 0.20f, 2.0f, 4.0f);
        const float lut_dt = std::clamp(dt_sec, 0.0f, 0.25f);
        if (lut_blender.update(target_post_lut, lut_dt, lut_tau, false)) {
          renderer.set_post_lut(lut_blender.current.rgba);
        }
        if (lut_blender.settled(target_post_lut, 0.25f)) {
          lut_blender.snap(target_post_lut);
          renderer.set_post_lut(target_post_lut.rgba);
          post_lut_blending = false;
        }
      }
    }
  };

  std::vector<world::SkidVertex> asphalt_skids;
  std::vector<world::SkidVertex> rut_skids;
  std::vector<world::SkidVertex> racing_line_verts;
  std::vector<world::ParticleSprite> alpha_sprites;
  std::vector<world::ParticleSprite> add_sprites;
  auto push_frame_vfx = [&](const std::array<float, 3>& cam_eye) {
    skid_sys.build_geometry(asphalt_skids, rut_skids);
    particle_sys.build_sprites(cam_eye, alpha_sprites, add_sprites);
    gpu_host.set_vfx(asphalt_skids, rut_skids, alpha_sprites, add_sprites);

    racing_line_verts.clear();
    if (!showroom_mode && !photo_mode.active() && racing_line && assists_cfg.suggested_line != SuggestedLineMode::kOff) {
      const drive::Vec3 p = vehicles[0]->position();
      const auto sampler = [&](double x, double z, double& out_y) -> bool {
        return backend->collision().sample_height(x, z, out_y);
      };
      const double line_speed = std::max(std::fabs(vehicles[0]->speed()), 34.0);
      const RacingLineMesh rl = build_3d_racing_line_ribbon(
          *racing_line, {float(p.x), float(p.y), float(p.z)}, line_speed, assists_cfg.suggested_line, sampler, 260.0,
          3.0);
      racing_line_verts.reserve(rl.indices.size());
      for (uint32_t idx : rl.indices) {
        if (idx >= rl.vertices.size()) continue;
        const auto& rv = rl.vertices[idx];
        world::SkidVertex sv{};
        sv.pos = rv.pos;
        sv.normal = {0.0f, 1.0f, 0.0f};
        sv.uv = {0.5f, 0.5f};
        sv.rgba[0] = uint8_t(std::clamp(rv.rgba[0] * 255.0f, 0.0f, 255.0f));
        sv.rgba[1] = uint8_t(std::clamp(rv.rgba[1] * 255.0f, 0.0f, 255.0f));
        sv.rgba[2] = uint8_t(std::clamp(rv.rgba[2] * 255.0f, 0.0f, 255.0f));
        sv.rgba[3] = uint8_t(std::clamp(rv.rgba[3] * 255.0f, 0.0f, 255.0f));
        racing_line_verts.push_back(sv);
      }
    }
    gpu_host.set_racing_line(racing_line_verts);
  };

  auto build_mode_overlay = [&](bool capture_clean_photo) -> HudModeOverlay {
    HudModeOverlay ov{};
    if (capture_clean_photo) {
      ov.hide_all_hud = true;
      return ov;
    }
    if (!showroom_mode) {
      ov.abs_active = assists_cfg.abs && last_assist_tel.abs_active;
      ov.tcs_active = assists_cfg.tcs && last_assist_tel.tcs_active;
      char abuf[96];
      const char* lstr = (assists_cfg.suggested_line == SuggestedLineMode::kFull)          ? "FULL"
                         : (assists_cfg.suggested_line == SuggestedLineMode::kBrakingOnly) ? "BRAKE"
                                                                                           : "OFF";
      std::snprintf(abuf, sizeof(abuf), "ABS:%s TCS:%s STM:%s LINE:%s +%d%%CR",
                    assists_cfg.abs ? (last_assist_tel.abs_active ? "ACT" : "ON") : "OFF",
                    assists_cfg.tcs ? (last_assist_tel.tcs_active ? "ACT" : "ON") : "OFF",
                    assists_cfg.stm ? (last_assist_tel.stm_active ? "ACT" : "ON") : "OFF", lstr,
                    difficulty_cr_bonus_pct(assists_cfg));
      ov.assist_badge = abuf;
    }
    if (photo_mode.active()) {
      ov.show_banner = true;
      ov.banner_title = photo_mode.status_summary();
      ov.banner_detail = "MOUSE/WASD: ORBIT/DOLLY  -  F: PRESET  -  ENTER: SAVE PNG  -  F6: EXIT";
      ov.banner_accent = ui::rgba(72, 188, 252, 255);
    } else if (rewind_buf.is_rewinding()) {
      ov.show_banner = true;
      ov.banner_title = "REWIND ACTIVE (-2.0X)";
      char rbuf[128];
      std::snprintf(rbuf, sizeof(rbuf), "SCRUBBING TO T=%.2FS  (WINDOW %.2FS..%.2FS - %zu FRAMES)",
                    rewind_buf.current_scrub_time_s(), rewind_buf.oldest_time_s(), rewind_buf.newest_time_s(),
                    rewind_buf.frame_count());
      ov.banner_detail = rbuf;
      ov.banner_progress = rewind_buf.scrub_progress_01();
      ov.banner_accent = ui::rgba(246, 178, 36, 255);
    } else if (replay_dir.is_active()) {
      ov.show_banner = true;
      char rtitle[96];
      std::snprintf(rtitle, sizeof(rtitle), "REPLAY DIRECTOR - %s (%.2fX)",
                    replay_camera_mode_name(replay_dir.camera_mode()), replay_dir.speed());
      ov.banner_title = rtitle;
      char rdet[128];
      std::snprintf(rdet, sizeof(rdet), "T=%.2FS / %.2FS  -  TV PODS: %zu  -  C: CAMERA  -  F7: EXIT",
                    replay_dir.playback_time_s(), replay_dir.end_time_s(), replay_dir.track_cameras().size());
      ov.banner_detail = rdet;
      ov.banner_progress = replay_dir.normalized_time_01();
      ov.banner_accent = ui::rgba(56, 206, 134, 255);
    } else if (showcase_dir.active()) {
      ov.show_banner = true;
      ov.banner_top_right = true;
      const auto* sev = showcase_dir.active_event();
      if (sev) {
        char stitle[128];
        const int pct = std::clamp(int(std::round(showcase_dir.progress_01() * 100.0f)), 0, 100);
        std::snprintf(stitle, sizeof(stitle), "SHOWCASE: %s [%s] %d%%", sev->rival_vehicle.c_str(),
                      sev->hub.c_str(), pct);
        ov.banner_title = stitle;
      } else {
        ov.banner_title = showcase_dir.hud_banner();
      }
      ov.banner_detail = showcase_dir.using_real_recording()
                             ? "HORIZON SHOWCASE - .FCX FLYBY ACTIVE - BEAT THE RIVAL"
                             : "HORIZON SHOWCASE - FESTIVAL EVENT - BEAT THE RIVAL";
      ov.banner_progress = showcase_dir.progress_01();
      ov.banner_accent = ui::rgba(246, 152, 24, 255);
    } else if (!pit_ctrls.empty()) {
      const PitBannerInfo pb = format_pit_banner(pit_ctrls[0], consumables[0]);
      if (pb.visible) {
        ov.show_banner = true;
        ov.banner_title = pb.title;
        ov.banner_detail = pb.detail;
        ov.banner_progress = pb.progress_01;
        ov.banner_accent = ui::rgba(232, 64, 48, 255);
      }
    }
    return ov;
  };

  auto update_cockpit_gauge_overlay = [&](bool is_cockpit) {
    if (is_cockpit && gauge_host.loaded() && !gauge_host.rtt_rgba().empty()) {
      const auto q = MultiGameCameraRig::compute_cockpit_gauge_quad(*vehicles[0], gpu_host.body_lift_y(player_asset_idx));
      (void)gpu_host.update_cockpit_gauge_3d(q, gauge_host.rtt_rgba(), DigitalGaugeRttHost::kRttWidth,
                                             DigitalGaugeRttHost::kRttHeight);
    } else {
      gpu_host.clear_cockpit_gauge_3d();
    }
  };

  auto should_show_rearview_mirror = [&](bool is_cockpit_cam) -> bool {
    if (showroom_mode || photo_mode.active() || game_shell.is_open() || replay_dir.is_active()) return false;
    if (ui4_host.active_screen() != MultiGameUiScreen::kHud) return false;
    const auto cm = cam_rig.mode();
    return is_cockpit_cam || cm == DriveCameraMode::kCockpit || cm == DriveCameraMode::kHood ||
           cm == DriveCameraMode::kBumper;
  };

  auto update_rearview_mirror = [&](uint32_t w, uint32_t h, bool want_mirror) {
    if (!want_mirror || !gpu_host.has_rearview_mirror() || vehicles.empty()) {
      gpu_host.set_rearview_mirror(false, nullptr, {0.0f, 0.0f, 0.0f});
      return;
    }
    float mx0 = 0.0f, my0 = 0.0f, mx1 = 0.0f, my1 = 0.0f;
    std::array<float, 4> ndc{};
    compute_mirror_layout(w, h, mx0, my0, mx1, my1, ndc);
    float mirror_vp[16];
    std::array<float, 3> mirror_eye{};
    build_rearview_mirror_camera(*vehicles[0], 4.0f, mirror_vp, mirror_eye);
    gpu_host.set_rearview_mirror(true, mirror_vp, mirror_eye, ndc);
  };

  // Continuous in-session live track / hub hot-reload (FM3 circuits & FH2 6 hubs without restarting carview).
  auto reload_world_or_hub = [&](std::string_view target_name, uint32_t target_laps) -> bool {
    if (target_name.empty() || is_third_party) return false;
    std::string rerr;
    if (is_fh2) {
      std::array<float, 3> hpos{};
      float hhead = 0.0f;
      if (!world::try_hub_spawn_for_name(target_name, hpos, &hhead)) return false;
      auto ow = std::make_unique<world::OpenWorldBackend>();
      auto manifest = fh2_mod.default_world_manifest();
      manifest.default_spawn = hpos;
      manifest.default_heading_rad = hhead;
      if (!ow->open_from_vfs(vfs, manifest, hpos[0], hpos[2], 500.0, &rerr)) {
        std::fprintf(stderr, "[%s] hot-reload hub '%.*s' failed: %s\n", badge.c_str(), int(target_name.size()),
                     target_name.data(), rerr.c_str());
        return false;
      }
      renderer.wait_idle();
      backend = std::move(ow);
      uploaded_world_gen = backend->visual_generation();
      ground = backend->collision().ground() ? backend->collision().ground() : &fallback_ground;
      size_t ntris = 0, ntex = 0;
      (void)gpu_host.upload_world(*backend, mat_profile, nullptr, vfs, ntris, ntex, rerr);
      track_label = default_world + " (" + std::string(target_name) + ")";

      double gy = hpos[1];
      (void)backend->collision().sample_height(hpos[0], hpos[2], gy);
      vehicles[0]->reset(drive::Vec3{hpos[0], gy + 0.18, hpos[2]}, double(hhead));
      vehicles[0]->settle_on_ground(*ground);
      if (fh2_session) {
        auto nav_ground_cb = [b = backend.get()](double x, double z, double /*y_hint*/, double& out_y) -> bool {
          return b->collision().sample_height(x, z, out_y);
        };
        if (auto* pop = fh2_session->navigation().traffic_population()) pop->set_ground(nav_ground_cb);
        if (auto* driv = fh2_session->navigation().drivatars()) driv->set_ground(nav_ground_cb);
        const drive::Vec3 p0 = vehicles[0]->position();
        const traffic::P3 tp0{float(p0.x), float(p0.y), float(p0.z)};
        (void)fh2_session->navigation().spawn_drivatar_ahead(tp0, double(hhead), 18.0);
        (void)fh2_session->navigation().spawn_drivatar_ahead(tp0, double(hhead), 36.0);
      }
      skid_sys.clear();
      rewind_buf.reset();
      zone_blender.initialized = false;
      have_uploaded_fh2_lut = false;
      if (win) {
        const std::string wt = "Shift Engine [" + badge + "] — " + track_label;
        SDL_SetWindowTitle(win, wt.c_str());
      }
      std::printf("[%s] hot-reload hub -> %s (chunks=%zu tris=%zu)\n", badge.c_str(), track_label.c_str(),
                  gpu_host.world_chunk_count(), ntris);
      return true;
    }

    // FM3 / FM4 circuit hot-reload.
    auto ct = std::make_unique<world::CircuitTrackBackend>();
    const auto manifest = is_fm4 ? fm4_mod.circuit_manifest(std::string(target_name), "ribbon_00")
                                 : fm3_mod.circuit_manifest(std::string(target_name), "ribbon_00");
    if (!ct->open_from_vfs(vfs, manifest, /*max_rmb_models=*/0, &rerr)) {
      std::fprintf(stderr, "[%s] hot-reload track '%.*s' failed: %s\n", badge.c_str(), int(target_name.size()),
                   target_name.data(), rerr.c_str());
      return false;
    }
    renderer.wait_idle();
    backend = std::move(ct);
    uploaded_world_gen = backend->visual_generation();
    ground = backend->collision().ground() ? backend->collision().ground() : &fallback_ground;
    mlp = race::MlpCircuitData{};
    has_mlp = false;
    mlp_provider.reset();
    racing_line = nullptr;

    std::vector<uint8_t> geo_bytes;
    const std::string geo_vp = "media/ai/tracks/" + lower_ascii(manifest.mlp_stem) + ".geo";
    if (vfs.read_file(geo_vp, geo_bytes, nullptr) && race::parse_mlp_geo(geo_bytes, mlp, nullptr)) {
      mlp.track_stem = manifest.mlp_stem;
      has_mlp = !mlp.line.points.empty();
      std::vector<uint8_t> seg_bytes, pit_bytes;
      if (vfs.read_file("media/ai/tracks/" + lower_ascii(manifest.mlp_stem) + ".seg", seg_bytes, nullptr)) {
        (void)race::parse_mlp_seg(seg_bytes, mlp.sectors, nullptr);
      }
      if (vfs.read_file("media/ai/tracks/" + lower_ascii(manifest.mlp_stem) + ".pit", pit_bytes, nullptr)) {
        (void)race::parse_mlp_pit(pit_bytes, mlp.pit_lane, nullptr);
      }
      if (has_mlp) {
        mlp_provider = std::make_unique<race::MlpRacingLineProvider>(mlp);
        racing_line = mlp_provider.get();
      }
    } else if (is_fm4 && build_fallback_circuit_mlp_from_collision(*backend, manifest.mlp_stem, mlp)) {
      has_mlp = !mlp.line.points.empty();
      if (has_mlp) {
        mlp_provider = std::make_unique<race::MlpRacingLineProvider>(mlp);
        racing_line = mlp_provider.get();
      }
    }
    (void)gpu_host.upload_environment_cubemap(vfs, manifest.cubemap_vpath, sky_sample, rerr);
    size_t ntris = 0, ntex = 0;
    (void)gpu_host.upload_world(*backend, mat_profile, has_mlp ? &mlp : nullptr, vfs, ntris, ntex, rerr);
    if (!has_tod && !is_third_party) {
      has_track_lut = try_load_track_lut_from_vfs(vfs, manifest, track_lut);
      if (has_track_lut && renderer.post()) {
        renderer.set_post_lut(track_lut.rgba);
      }
    }

    track_label = std::string(target_name);
    if (racing_line) {
      race::RaceRulesConfig rcfg{};
      rcfg.mode = race::RaceModeKind::kCircuitRace;
      rcfg.total_laps = std::max<uint32_t>(1u, target_laps);
      director.configure(*racing_line, rcfg, total_cars);
      grid = director.build_starting_grid(total_cars, 7.5, 2.1);
      if (total_cars > 2) {
        std::reverse(grid.begin(), grid.end());
        std::swap(grid[0], grid[total_cars / 2]);
      } else if (total_cars == 2) {
        std::reverse(grid.begin(), grid.end());
      }
      brains.clear();
      for (size_t i = 0; i < total_cars; ++i) {
        double gy = grid[i].y;
        double hit_y = 0.0;
        if (backend->collision().sample_height(grid[i].x, grid[i].z, hit_y)) gy = hit_y;
        vehicles[i]->reset(drive::Vec3{grid[i].x, gy + 0.18, grid[i].z}, grid[i].heading_rad);
        vehicles[i]->settle_on_ground(*ground);
        drive::init_consumables(consumables[i], base_params, tuning, 55.0);
        pit_ctrls[i] = drive::PitStopController{};
        race::AiDriverProfile prof{};
        prof.skill = (i == 0) ? 0.96 : std::clamp(0.84 + double(i % 4) * 0.04, 0.78, 0.98);
        prof.preferred_lane = (i % 2 == 0) ? -0.22 : 0.22;
        brains.push_back(std::make_unique<race::UnifiedSplineAiBrain>(*racing_line, prof));
      }
      build_fallback_pit_splines(*racing_line, pit_in_spline, pit_out_spline);
      replay_dir.set_track_cameras(MultiGameReplayDirector::build_trackside_tv_cameras(*racing_line, 210.0f));
      replay_dir.set_lap_length(float(racing_line->lap_length_m()));
      if (fm3_session) {
        shift::games::fm3::Fm3RaceConfig fm3_rcfg{};
        fm3_rcfg.total_laps = std::max<uint32_t>(1u, target_laps);
        fm3_rcfg.grid_size = total_cars;
        (void)fm3_session->start_mode(shift::games::fm3::Fm3RaceMode::kCircuitRace, *mlp_provider, fm3_rcfg);
      }
    }
    skid_sys.clear();
    rewind_buf.reset();
    if (win) {
      const std::string wt = "Shift Engine [" + badge + "] — " + track_label;
      SDL_SetWindowTitle(win, wt.c_str());
    }
    std::printf("[%s] hot-reload track -> %s (chunks=%zu tris=%zu laps=%u)\n", badge.c_str(), track_label.c_str(),
                gpu_host.world_chunk_count(), ntris, target_laps);
    return true;
  };

  const std::vector<std::string> hot_swap_tracks =
      is_fh2 ? std::vector<std::string>{"Nice", "Sisteron", "Montellino", "Castelletto", "SanGiovanni", "SaintMartin"}
             : (is_fm4 ? fm4_mod.discover_tracks(vfs)
                       : std::vector<std::string>{"LagunaSeca", "MapleValley", "LeMans", "Tsukuba", "FujimiKaido"});
  size_t hot_swap_track_idx = 0;
  for (size_t i = 0; i < hot_swap_tracks.size(); ++i) {
    if (lower_ascii(track_label).find(lower_ascii(hot_swap_tracks[i])) != std::string::npos) {
      hot_swap_track_idx = i;
      break;
    }
  }

  auto handle_shell_result = [&](const ShellStepResult& sres) {
    if (sres.swap_car && !sres.selected_car_media.empty()) {
      LoadedCarStats new_stats{};
      size_t new_idx = player_asset_idx;
      std::string swap_err;
      const bool swapped =
          is_third_party
              ? gpu_host.upload_procedural_car(sres.selected_car_media, car_paints[0], new_stats, new_idx, swap_err)
              : gpu_host.load_and_upload_car(vfs, *catalog, sres.selected_car_media, default_car, mat_profile,
                                             new_stats, new_idx, swap_err);
      if (swapped) {
        car_stats = new_stats;
        active_car_label = resolve_car_label(car_stats.media_name);
        player_asset_idx = new_idx;
        if (!car_asset_indices.empty()) car_asset_indices[0] = player_asset_idx;
        if (fm4_career) {
          fm4_career->set_active_car_media(car_stats.media_name);
          sync_fm4_shell_context();
        }
        (void)audio_host.load_car_engine_bank(car_stats.media_name, vehicles[0]->params().redline_rpm);
      }
    }
    if (sres.launch_autovista) {
      game_shell.close();
      autovista_active = true;
      autovista.reset(cfg.autovista_hotspot);
      if (!is_third_party) {
        LoadedCarStats slod_stats{};
        size_t slod_idx = player_asset_idx;
        std::string slod_err;
        if (gpu_host.load_and_upload_car(vfs, *catalog, car_stats.media_name, default_car, mat_profile, slod_stats,
                                         slod_idx, slod_err, /*prefer_slod=*/true)) {
          car_stats = slod_stats;
          active_car_label = resolve_car_label(car_stats.media_name);
          player_asset_idx = slod_idx;
          if (!car_asset_indices.empty()) car_asset_indices[0] = player_asset_idx;
        }
      }
      std::printf("[%s] autovista: launched from shell (slod=%d)\n", badge.c_str(), car_stats.is_slod ? 1 : 0);
    }
    if (sres.apply_tuning) {
      tuning = game_shell.tuning();
      drive::apply_tuning_to_car_params(tuning, base_params);
    }
    if (sres.apply_custom_livery) {
      cars::LiveryCompositor comp;
      cars::LiveryCanvas canvas;
      std::string lerr;
      if (comp.composite(game_shell.livery_document(), 1024u, canvas, /*apply_seam_bleed=*/true,
                         /*full_uv_mode=*/true)) {
        if (gpu_host.set_car_livery_rgba(player_asset_idx, canvas.rgba, canvas.width, canvas.height, lerr)) {
          car_paints[0] = game_shell.livery_document().base_paint_rgb;
        }
      }
    }
    if (sres.save_livery_file && !cfg.no_save) {
      std::error_code ec;
      const fs::path ldir = base_state_root / "liveries";
      fs::create_directories(ldir, ec);
      const fs::path lpath = ldir / (lower_ascii(car_stats.media_name) + ".shiftlivery");
      std::ofstream outf(lpath, std::ios::binary | std::ios::trunc);
      if (outf) {
        const std::string txt = game_shell.export_livery_text();
        outf.write(txt.data(), std::streamsize(txt.size()));
      }
    }
    if (sres.load_livery_file) {
      const fs::path lpath = base_state_root / "liveries" / (lower_ascii(car_stats.media_name) + ".shiftlivery");
      std::ifstream inf(lpath, std::ios::binary);
      if (inf) {
        std::string txt((std::istreambuf_iterator<char>(inf)), std::istreambuf_iterator<char>());
        if (game_shell.import_livery_text(txt)) {
          cars::LiveryCompositor comp;
          cars::LiveryCanvas canvas;
          std::string lerr;
          if (comp.composite(game_shell.livery_document(), 1024u, canvas, /*apply_seam_bleed=*/true,
                             /*full_uv_mode=*/true)) {
            if (gpu_host.set_car_livery_rgba(player_asset_idx, canvas.rgba, canvas.width, canvas.height, lerr)) {
              car_paints[0] = game_shell.livery_document().base_paint_rgb;
            }
          }
        }
      }
    }
    if (sres.apply_livery) {
      if (sres.selected_livery == "none" || sres.selected_livery.empty()) {
        gpu_host.clear_car_livery(player_asset_idx);
      } else {
        const auto ldoc = cars::LiveryCompositor::make_preset_livery(sres.selected_livery);
        cars::LiveryCompositor comp;
        cars::LiveryCanvas canvas;
        std::string lerr;
        if (comp.composite(ldoc, 1024u, canvas, /*apply_seam_bleed=*/true, /*full_uv_mode=*/true)) {
          if (gpu_host.set_car_livery_rgba(player_asset_idx, canvas.rgba, canvas.width, canvas.height, lerr)) {
            car_paints[0] = ldoc.base_paint_rgb;
          }
        }
      }
    }
    if (sres.switch_hub_or_track && !sres.selected_world_or_hub.empty()) {
      const auto* ev = game_shell.selected_event();
      const uint32_t laps = ev ? ev->laps : 3u;
      (void)reload_world_or_hub(sres.selected_world_or_hub, laps);
    }
    if (sres.start_race) {
      assists_cfg = game_shell.assists();
      const auto* ev = game_shell.selected_event();
      const std::string ev_title = ev ? ev->title : (track_label + " Grand Prix");
      const uint32_t ev_laps = ev ? std::max<uint32_t>(1u, ev->laps) : 3u;
      const uint64_t ev_cr = ev ? ev->reward_cr : 18500u;
      const uint32_t ev_xp = ev ? ev->reward_xp : 1650u;
      if (racing_line && !showroom_mode) {
        race::RaceRulesConfig rcfg{};
        rcfg.mode = race::RaceModeKind::kCircuitRace;
        rcfg.total_laps = ev_laps;
        director.configure(*racing_line, rcfg, total_cars);
      }
      race_flow.start_race(ev_title, ev_laps, ev_cr, ev_xp, /*countdown=*/!showroom_mode);
      std::printf("[%s] race-start: '%s' (%u laps, base=%llu CR, countdown=3-2-1-GO)\n", badge.c_str(),
                  ev_title.c_str(), ev_laps, static_cast<unsigned long long>(ev_cr));
    }
    if (sres.save_requested && !cfg.no_save) {
      if (fh2_session) {
        fh2_session->progression().set_credits(int64_t(game_shell.credits()));
        (void)fh2_session->save(nullptr);
      }
      if (fm3_session) {
        fm3_session->mutable_progression().set_credits(int64_t(game_shell.credits()));
        (void)fm3_session->save(nullptr);
      }
      if (fm4_career && !fm4_save_path.empty()) {
        fm4_career->set_credits(int64_t(game_shell.credits()));
        (void)fm4_career->save(fm4_save_path, nullptr);
        sync_fm4_shell_context();
      }
    }
  };

  // Interactive Vulkan/DX12 GPU window loop.
  if (!cfg.headless) {
    MultiGameInputHost input_host;
    input_host.init();
    if (input_host.has_gamepad()) {
      std::printf("[%s] input: gamepad connected (%s)\n", badge.c_str(), input_host.gamepad_name().c_str());
    }
    bool running = true;
    uint32_t frames = 0;
    uint32_t photo_seq = 0;
    int prev_gear = vehicles[0]->gear();
    auto prev_clock = std::chrono::steady_clock::now();
    double sim_accum = 0.0;
    float elapsed_sec = 0.0f;
    while (running) {
      MultiGameControlActions actions{};
      SDL_Event ev;
      while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_EVENT_WINDOW_FOCUS_GAINED) renderer.set_window_focused(true);
        if (ev.type == SDL_EVENT_WINDOW_FOCUS_LOST) renderer.set_window_focused(false);
        if (ev.type == SDL_EVENT_KEY_DOWN && !ev.key.repeat) {
          if (ev.key.key == SDLK_F8) {
            autovista_active = !autovista_active;
            if (autovista_active) {
              game_shell.close();
              autovista.reset(cfg.autovista_hotspot);
            }
            std::printf("[%s] autovista: %s\n", badge.c_str(), autovista_active ? "ON" : "OFF");
          } else if (autovista_active && !game_shell.is_open()) {
            if (ev.key.key >= SDLK_1 && ev.key.key <= SDLK_5) {
              autovista.select_hotspot(int(ev.key.key - SDLK_1));
            } else if (ev.key.key == SDLK_TAB) {
              autovista.next_hotspot();
            } else if (ev.key.key == SDLK_O) {
              autovista.toggle_all_panels();
            } else if (ev.key.key == SDLK_SPACE || ev.key.key == SDLK_R) {
              autovista.trigger_engine_rev();
            } else if (ev.key.key == SDLK_LEFT) {
              autovista.add_orbit_delta(-0.18f, 0.0f, 0.0f);
            } else if (ev.key.key == SDLK_RIGHT) {
              autovista.add_orbit_delta(0.18f, 0.0f, 0.0f);
            } else if (ev.key.key == SDLK_UP) {
              autovista.add_orbit_delta(0.0f, 0.08f, 0.0f);
            } else if (ev.key.key == SDLK_DOWN) {
              autovista.add_orbit_delta(0.0f, -0.08f, 0.0f);
            }
          }
        }
        if (autovista_active && !game_shell.is_open() && ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
            ev.button.button == SDL_BUTTON_LEFT) {
          int cur_px_w = int(fb_w), cur_px_h = int(fb_h);
          SDL_GetWindowSizeInPixels(win, &cur_px_w, &cur_px_h);
          int cur_log_w = int(fb_w), cur_log_h = int(fb_h);
          SDL_GetWindowSize(win, &cur_log_w, &cur_log_h);
          const float sx = cur_log_w > 0 ? float(cur_px_w) / float(cur_log_w) : 1.0f;
          const float sy = cur_log_h > 0 ? float(cur_px_h) / float(cur_log_h) : 1.0f;
          (void)autovista.handle_pointer_click(ev.button.x * sx, ev.button.y * sy, uint32_t(std::max(1, cur_px_w)),
                                               uint32_t(std::max(1, cur_px_h)));
        }
        input_host.handle_event(ev, actions, game_shell.is_open());
      }
      input_host.sample_continuous(std::fabs(vehicles[0]->speed()), actions);
      if (actions.quit) running = false;
      if (actions.cycle_telemetry) {
        int next_p = int(tel_page) + 1;
        if (next_p > 4) next_p = -1;
        tel_page = static_cast<TelemetryPage>(next_p);
      }
      if (actions.next_radio) audio_host.next_station();
      if (actions.prev_radio) audio_host.prev_station();
      if (actions.toggle_mute && !actions.toggle_map_season) audio_host.toggle_mute();
      if (actions.cycle_braking_line && !showroom_mode) {
        const uint8_t next_mode = (static_cast<uint8_t>(assists_cfg.suggested_line) + 1u) % 3u;
        assists_cfg.suggested_line = static_cast<SuggestedLineMode>(next_mode);
      }
      if (actions.request_pit && !showroom_mode && !pit_ctrls.empty() && !pit_in_spline.empty()) {
        pit_ctrls[0].request_pit_entry();
        std::printf("[%s] pit: entry requested\n", badge.c_str());
      }
      if (actions.toggle_photo_mode) {
        if (photo_mode.active()) {
          photo_mode.exit();
        } else {
          const drive::Vec3 p = vehicles[0]->position();
          const drive::Vec3 fwd = drive::rotate(vehicles[0]->orientation(), {0.0, 0.0, 1.0});
          photo_mode.set_ground_floor_y(float(p.y));
          photo_mode.enter({float(p.x), float(p.y), float(p.z)}, float(std::atan2(fwd.x, fwd.z)));
        }
      }
      if (actions.toggle_replay && !showroom_mode && !photo_mode.active()) {
        if (replay_dir.is_active()) {
          replay_dir.exit_replay();
        } else if (replay_dir.enter_replay()) {
          std::printf("[%s] replay: entered (%zu frames, %zu TV pods)\n", badge.c_str(), replay_dir.frame_count(),
                      replay_dir.track_cameras().size());
        }
      }
      if (actions.toggle_shell) {
        if (game_shell.is_open()) game_shell.close();
        else game_shell.open(ShellScreen::kMainMenu);
      }
      int cur_win_w = int(fb_w), cur_win_h = int(fb_h);
      SDL_GetWindowSize(win, &cur_win_w, &cur_win_h);
      if (game_shell.is_open()) {
        if (actions.shell_nav != 0) {
          handle_shell_result(game_shell.handle_input(static_cast<ShellNavInput>(actions.shell_nav)));
        }
        if (actions.mouse_moved || actions.mouse_clicked) {
          handle_shell_result(game_shell.handle_pointer(actions.mouse_x, actions.mouse_y,
                                                        uint32_t(std::max(1, cur_win_w)),
                                                        uint32_t(std::max(1, cur_win_h)), actions.mouse_clicked));
        }
      }
      if (!game_shell.is_open() && actions.hot_swap_track_delta != 0 && !showroom_mode && !hot_swap_tracks.empty()) {
        const size_t n = hot_swap_tracks.size();
        hot_swap_track_idx = (hot_swap_track_idx + n + size_t(actions.hot_swap_track_delta > 0 ? 1 : n - 1)) % n;
        (void)reload_world_or_hub(hot_swap_tracks[hot_swap_track_idx], 3u);
      }
      if (actions.toggle_pause) {
        ui4_host.set_screen(ui4_host.active_screen() == MultiGameUiScreen::kPause ? MultiGameUiScreen::kHud
                                                                                  : MultiGameUiScreen::kPause);
        std::printf("[%s] ui4-screen -> %s (%s)\n", badge.c_str(),
                    multi_game_ui_screen_name(ui4_host.active_screen()),
                    ui4_host.active_scene_name().empty() ? "fallback" : ui4_host.active_scene_name().c_str());
      }
      if (actions.toggle_map_season) {
        ui4_host.set_screen(ui4_host.active_screen() == MultiGameUiScreen::kMapOrSeason
                                ? MultiGameUiScreen::kHud
                                : MultiGameUiScreen::kMapOrSeason);
        std::printf("[%s] ui4-screen -> %s (%s)\n", badge.c_str(),
                    multi_game_ui_screen_name(ui4_host.active_screen()),
                    ui4_host.active_scene_name().empty() ? "fallback" : ui4_host.active_scene_name().c_str());
      }
      if (actions.cycle_ui_screen) {
        ui4_host.cycle_screen();
        std::printf("[%s] ui4-screen -> %s (%s)\n", badge.c_str(),
                    multi_game_ui_screen_name(ui4_host.active_screen()),
                    ui4_host.active_scene_name().empty() ? "fallback" : ui4_host.active_scene_name().c_str());
      }
      if (photo_mode.active()) {
        if (actions.photo_cycle_preset) photo_mode.cycle_preset(1);
        if (std::fabs(actions.orbit_yaw_delta) > 1e-4f || std::fabs(actions.orbit_pitch_delta) > 1e-4f) {
          photo_mode.orbit(actions.orbit_yaw_delta, actions.orbit_pitch_delta);
        }
        if (std::fabs(actions.zoom_delta) > 1e-4f) photo_mode.dolly(actions.zoom_delta);
        if (actions.drive_input.throttle > 0.1 || actions.drive_input.brake > 0.1 ||
            std::fabs(actions.drive_input.steer) > 0.1) {
          photo_mode.pan_local(float(actions.drive_input.steer) * 0.08f,
                               float(actions.drive_input.throttle - actions.drive_input.brake) * 0.08f, 0.0f);
        }
      } else if (replay_dir.is_active()) {
        if (actions.cycle_camera) replay_dir.cycle_camera(1);
        if (std::fabs(actions.orbit_yaw_delta) > 1e-4f || std::fabs(actions.orbit_pitch_delta) > 1e-4f ||
            std::fabs(actions.zoom_delta) > 1e-4f) {
          replay_dir.add_orbit(actions.orbit_yaw_delta, actions.orbit_pitch_delta, actions.zoom_delta);
        }
      } else if (showroom_mode) {
        if (actions.cycle_camera) showroom_cam.cycle_preset(1);
        if (std::fabs(actions.orbit_yaw_delta) > 1e-4f || std::fabs(actions.orbit_pitch_delta) > 1e-4f) {
          showroom_cam.drag_orbit(actions.orbit_yaw_delta, actions.orbit_pitch_delta);
        }
        if (std::fabs(actions.zoom_delta) > 1e-4f) showroom_cam.zoom(actions.zoom_delta);
      } else {
        if (actions.cycle_camera) cam_rig.cycle_mode(1);
        if (actions.direct_camera >= 0 && actions.direct_camera < 6) {
          cam_rig.set_mode(static_cast<DriveCameraMode>(actions.direct_camera));
        }
        cam_rig.set_look_back(actions.look_back);
        if (std::fabs(actions.orbit_yaw_delta) > 1e-4f || std::fabs(actions.orbit_pitch_delta) > 1e-4f ||
            std::fabs(actions.zoom_delta) > 1e-4f) {
          cam_rig.add_orbit(actions.orbit_yaw_delta, actions.orbit_pitch_delta, actions.zoom_delta);
        }
      }
      if (actions.hot_swap_car_delta != 0 && !swappable_cars.empty()) {
        const size_t n = swappable_cars.size();
        current_car_swap_idx = (current_car_swap_idx + n + size_t(actions.hot_swap_car_delta > 0 ? 1 : n - 1)) % n;
        LoadedCarStats new_stats{};
        size_t new_idx = player_asset_idx;
        std::string swap_err;
        const bool swapped =
            is_third_party
                ? gpu_host.upload_procedural_car(swappable_cars[current_car_swap_idx],
                                                 kGridPaints[current_car_swap_idx % kGridPaints.size()], new_stats,
                                                 new_idx, swap_err)
                : gpu_host.load_and_upload_car(vfs, *catalog, swappable_cars[current_car_swap_idx], default_car,
                                               mat_profile, new_stats, new_idx, swap_err);
        if (swapped) {
          car_stats = new_stats;
          active_car_label = resolve_car_label(car_stats.media_name);
          player_asset_idx = new_idx;
          if (!car_asset_indices.empty()) car_asset_indices[0] = player_asset_idx;
          if (is_third_party) car_paints[0] = kGridPaints[current_car_swap_idx % kGridPaints.size()];
          (void)audio_host.load_car_engine_bank(car_stats.media_name, vehicles[0]->params().redline_rpm);
          std::printf("[%s] hot-swap car -> %s (real_xma_engine=%d bank=%s)\n", badge.c_str(),
                      car_stats.media_name.c_str(), audio_host.using_real_xma_engine() ? 1 : 0,
                      audio_host.active_engine_bank_name().empty() ? "-" : audio_host.active_engine_bank_name().c_str());
        }
      }

      const auto now_clock = std::chrono::steady_clock::now();
      const double dt = std::clamp(std::chrono::duration<double>(now_clock - prev_clock).count(), 0.0, 0.05);
      prev_clock = now_clock;
      elapsed_sec += float(dt);
      const bool sim_paused =
          (ui4_host.active_screen() == MultiGameUiScreen::kPause) || photo_mode.active() || game_shell.is_open();
      if (!sim_paused && has_tod && tod_clock.speed_scale > 0.0 && dt > 0.0) {
        tod_clock.advance(dt, tod_state.time_speed);
        tod_state = tod_system.evaluate(tod_clock);
        sky_sample = sky_model->evaluate(float(tod_clock.hour()));
        if (fh2_session) {
          fh2_session->navigation().set_hour(tod_clock.hour());
        }
      }
      if (showroom_mode) {
        if (!sim_paused) {
          showroom_cam.advance(float(dt));
          update_field_fx(float(dt));
        }
      } else if (replay_dir.is_active()) {
        if (!sim_paused) replay_dir.step(dt);
      } else if (!sim_paused) {
        if (actions.rewind_hold && rewind_buf.can_rewind()) {
          if (!rewind_buf.is_rewinding()) (void)rewind_buf.begin_rewind();
          auto vcopy = snapshot_vehicles_vec();
          (void)rewind_buf.step_rewind(dt, vcopy, consumables, pit_ctrls);
          restore_vehicles_vec(vcopy);
          update_field_fx(float(dt));
        } else {
          if (rewind_buf.is_rewinding()) {
            auto vcopy = snapshot_vehicles_vec();
            double resumed_t = vfx_time;
            rewind_buf.resume_from_rewind(vcopy, consumables, pit_ctrls, resumed_t);
            restore_vehicles_vec(vcopy);
            vfx_time = resumed_t;
          }
          sim_accum += dt;
          int steps_this_frame = 0;
          drive::Input effective_in = actions.drive_input;
          if (is_fm4 || handling_policy.simulation_steering) {
            effective_in.steer = drive::shape_simulation_steering(
                effective_in.steer, vehicles[0]->speed(), vehicles[0]->angular_velocity().y,
                handling_policy.simulation_steering);
          }
          if (race_flow.controls_locked()) {
            effective_in.brake = 1.0;
            effective_in.handbrake = 1.0;
            effective_in.steer = 0.0;
          }
          while (sim_accum >= drive::Vehicle::kStep && steps_this_frame < 8) {
            step_field(true, effective_in);
            sim_accum -= drive::Vehicle::kStep;
            ++steps_this_frame;
          }
          if (race_flow.state() != RaceFlowState::kIdle) {
            const auto* rp0 = racing_line ? director.racer(0) : nullptr;
            const uint32_t cur_lap = rp0 ? rp0->lap : 1u;
            const bool fin = rp0 ? rp0->finished : false;
            const uint32_t cur_pos = rp0 ? rp0->position : 1u;
            const double best_s = (rp0 && rp0->best_lap_s > 1.0) ? rp0->best_lap_s
                                                                 : (rp0 ? std::max(1.0, rp0->current_lap_s) : 82.45);
            const bool clean = rp0 ? !rp0->dirty_lap : true;
            race_flow.step(dt, cur_lap, fin, cur_pos, uint32_t(total_cars), best_s, clean);
            if (race_flow.should_open_post_race()) {
              std::vector<std::string> rows;
              rows.push_back("1. PLAYER (" + active_car_label + ")");
              for (size_t ri = 1; ri < std::min<size_t>(total_cars, 4u); ++ri) {
                char rbuf[96];
                std::snprintf(rbuf, sizeof(rbuf), "%zu. RIVAL #%zu (+%.2fs)", ri + 1u, ri, 0.75 * double(ri));
                rows.push_back(rbuf);
              }
              const PostRaceSummary sum = race_flow.build_post_race_summary(
                  assists_cfg, game_shell.driver_level(), game_shell.driver_xp(), 2u, rows);
              const uint64_t total_award_cr = sum.base_cr + sum.assist_bonus_cr + sum.clean_bonus_cr;
              if (fm3_session) {
                fm3_session->mutable_progression().set_credits(
                    fm3_session->progression().credits() + int64_t(total_award_cr));
                (void)fm3_session->mutable_progression().add_driver_xp(int64_t(sum.xp_earned), fm3_session->catalog());
                if (!cfg.no_save) (void)fm3_session->save(nullptr);
              } else if (fh2_session) {
                fh2_session->progression().add_credits(int64_t(total_award_cr), false);
                (void)fh2_session->progression().add_xp(int(sum.xp_earned), false);
                if (!cfg.no_save) (void)fh2_session->save(nullptr);
              } else if (fm4_career) {
                shift::games::fm4::Fm4RaceResultInput fm4_in{};
                fm4_in.event_id = track_label;
                fm4_in.finish_position = int(cur_pos);
                fm4_in.total_racers = int(total_cars);
                fm4_in.car_make = shift::games::fm4::Fm4CareerSession::infer_make_from_car_media(car_stats.media_name);
                fm4_in.base_cr_payout = int64_t(sum.base_cr);
                fm4_in.base_driver_xp = int64_t(sum.xp_earned);
                fm4_in.base_affinity_xp = 1600;
                fm4_in.difficulty_bonus_pct = difficulty_cr_bonus_pct(assists_cfg);
                fm4_in.clean_lap = clean;
                (void)fm4_career->record_world_tour_race_result(fm4_in);
                sync_fm4_shell_context();
                if (!cfg.no_save && !fm4_save_path.empty()) (void)fm4_career->save(fm4_save_path, nullptr);
              }
              game_shell.set_post_race(sum);
              game_shell.open(ShellScreen::kPostRace);
            }
          }
        }
      }

      if (autovista_active) {
        autovista.step(float(dt));
      }

      // Push live telemetry to the lock-free SDL3 real-time audio mixer.
      {
        audio::LiveAudioTelemetry atel{};
        atel.rpm = vehicles[0]->rpm();
        atel.redline_rpm = vehicles[0]->params().redline_rpm;
        atel.throttle = vehicles[0]->applied_throttle();
        if (autovista_active) {
          const float rev = autovista.engine_rev_rpm_norm();
          atel.rpm = 950.0 + double(rev) * std::max(1000.0, atel.redline_rpm - 1150.0);
          atel.throttle = double(rev);
        }
        atel.brake = vehicles[0]->shaped_input().brake;
        atel.speed_mps = std::fabs(vehicles[0]->speed());
        atel.gear = vehicles[0]->gear();
        atel.handbrake = actions.drive_input.handbrake;
        atel.active_aero = field_fx[0].active_aero_deploy;
        double max_slip = 0.0;
        for (const auto& w : vehicles[0]->wheels()) {
          max_slip = std::max(max_slip, std::hypot(w.slip_ratio, w.slip_angle));
        }
        atel.slip_mag = std::min(2.5, max_slip);
        if (atel.gear != prev_gear) {
          audio_host.mixer().trigger_gearshift_pop();
          prev_gear = atel.gear;
        }
        audio_host.update(atel, float(dt));
      }

      int ww = int(fb_w), wh = int(fb_h);
      SDL_GetWindowSizeInPixels(win, &ww, &wh);
      const uint32_t rw = uint32_t(std::max(1, ww));
      const uint32_t rh = uint32_t(std::max(1, wh));

      float vp[16];
      std::array<float, 3> eye{};
      bool is_cockpit = false;
      std::string cam_name;
      const float aspect = rh > 0 ? float(rw) / float(rh) : (16.0f / 9.0f);
      CameraProjParams cam_proj = compute_vulkan_proj_params(52.0f, aspect, 0.25f, 4500.0f);
      if (photo_mode.active()) {
        const auto ppose = photo_mode.evaluate_pose();
        eye = ppose.eye;
        cam_name = "PHOTO MODE";
        build_vulkan_camera_vp_with_up(ppose.eye, ppose.target, ppose.up, ppose.fovy_deg, aspect, ppose.near_z,
                                       ppose.far_z, vp);
        cam_proj = compute_vulkan_proj_params(ppose.fovy_deg, aspect, ppose.near_z, ppose.far_z);
      } else if (autovista_active) {
        autovista.build_camera(vehicles[0]->position(), vehicles[0]->orientation(), rw, rh, vp, eye);
        cam_name = std::string("AUTOVISTA: ") + autovista.active_hotspot_title();
        const float av_near = (autovista.active_hotspot() == Fm4AutovistaController::kCockpit) ? 0.08f : 0.14f;
        cam_proj = extract_vulkan_proj_params(vp, av_near, 2500.0f);
      } else if (replay_dir.is_active()) {
        const auto rcars = replay_dir.evaluate_cars();
        const ReplayCarPose focus = !rcars.empty() ? rcars[0] : capture_replay_car_pose(*vehicles[0]);
        float track_s = 0.0f;
        if (racing_line && !racing_line->ai_line().points.empty()) {
          const auto& pts = racing_line->ai_line().points;
          double best_d2 = 1e30;
          double accum = 0.0;
          for (size_t k = 0; k < pts.size(); ++k) {
            if (k > 0) {
              accum += std::hypot(double(pts[k].x) - double(pts[k - 1].x), double(pts[k].z) - double(pts[k - 1].z));
            }
            const double dx = double(pts[k].x) - double(focus.pos[0]);
            const double dz = double(pts[k].z) - double(focus.pos[2]);
            const double d2 = dx * dx + dz * dz;
            if (d2 < best_d2) {
              best_d2 = d2;
              track_s = float(accum);
            }
          }
        }
        const auto rview = replay_dir.evaluate_camera(focus, track_s);
        eye = rview.eye;
        is_cockpit = rview.is_cockpit;
        cam_name = replay_camera_mode_name(replay_dir.camera_mode());
        build_vulkan_camera_vp(rview.eye, rview.target, rview.fovy_deg, aspect, rview.near_z, rview.far_z, vp);
        cam_proj = compute_vulkan_proj_params(rview.fovy_deg, aspect, rview.near_z, rview.far_z);
      } else if (showroom_mode) {
        const auto view = showroom_cam.current_view();
        cam_name = showroom_cam.status_label();
        const float gx = float(vehicles[0]->position().x);
        const float gy = float(vehicles[0]->position().y) + 0.55f;
        const float gz = float(vehicles[0]->position().z);
        if (game_shell.is_open()) {
          const float ang = 0.62f;
          eye = {gx + std::sin(ang) * 7.0f, gy + 1.35f, gz + std::cos(ang) * 7.0f};
          build_vulkan_camera_vp(eye, {gx, gy, gz}, 38.0f, aspect, 0.15f, 1200.0f, vp);
          cam_proj = compute_vulkan_proj_params(38.0f, aspect, 0.15f, 1200.0f);
        } else {
          eye = view.eye;
          const float sr_fov = std::clamp(view.fovy_deg, 32.0f, 52.0f);
          build_vulkan_camera_vp(view.eye, {gx, gy, gz}, sr_fov, aspect, 0.15f, 1200.0f, vp);
          cam_proj = compute_vulkan_proj_params(sr_fov, aspect, 0.15f, 1200.0f);
        }
      } else {
        auto cview = cam_rig.update_and_evaluate(*vehicles[0], float(dt));
        if (!cview.is_cockpit) {
          double cam_gy = 0.0;
          if (backend->collision().sample_height(cview.eye[0], cview.eye[2], cam_gy)) {
            cview.eye[1] = std::max(cview.eye[1], float(cam_gy) + 1.15f);
          }
        }
        eye = cview.eye;
        is_cockpit = cview.is_cockpit;
        cam_name = drive_camera_mode_name(cam_rig.mode());
        build_vulkan_camera_vp(cview.eye, cview.target, cview.fovy_deg, aspect, cview.near_z, cview.far_z, vp);
        cam_proj = compute_vulkan_proj_params(cview.fovy_deg, aspect, cview.near_z, cview.far_z);
      }

      const bool want_mirror =
          !autovista_active && should_show_rearview_mirror(is_cockpit) && gpu_host.has_rearview_mirror();
      if (game_shell.is_open()) {
        ensure_shell_visible_artwork();
        ui_list.clear();
        game_shell.render(ui_list, rw, rh, track_label, active_car_label);
      } else if (autovista_active) {
        ui_list.clear();
        const auto av_specs = build_autovista_specs();
        autovista.build_hud(ui_list, rw, rh, vp, vehicles[0]->position(), vehicles[0]->orientation(), av_specs);
      } else {
        const auto mm_cars = build_minimap_markers();
        const std::string career_line = build_career_status();
        const std::string radio_line = audio_host.now_playing_label();
        const auto ui_vm = build_ui_view_model(career_line, radio_line);
        const std::string active_hub = active_fh2_hub_name();
        HudModeOverlay mode_ov = build_mode_overlay(false);
        mode_ov.show_mirror = want_mirror;
        build_gpu_hud(renderer, ui_bridge, gauge_host, &ui4_host, ui_vm, float(dt), *vehicles[0], consumables[0],
                      racing_line ? director.racer(0) : nullptr, racing_line, mm_cars, total_cars, tel_page, is_fh2,
                      active_hub, badge, active_car_label, track_label, gpu_label, cam_name, radio_line,
                      audio_host.active_vo_subtitle(), career_line, mode_ov, rw, rh, cfg.metric_units, ui_list);
        const std::string cd_label = race_flow.countdown_label();
        if (!cd_label.empty() && ui4_host.active_screen() == MultiGameUiScreen::kHud) {
          const uint32_t cd_acc = is_fm4 ? ui::rgba(198, 28, 42, 255)
                                         : (is_fm3 ? ui::rgba(220, 44, 40, 255) : ui::rgba(246, 152, 24, 255));
          game_shell.render_countdown_overlay(ui_list, rw, rh, cd_label, race_flow.countdown_progress_01(), cd_acc);
        }
      }
      flush_ui_atlas_patches();
      renderer.set_ui(ui_list.items());
      update_cockpit_gauge_overlay(is_cockpit);
      update_rearview_mirror(rw, rh, want_mirror);

      const auto poses = build_poses_with_fx(is_cockpit);
      gpu_host.set_frame_state(vp, eye, sky_sample, poses, has_tod ? &tod_state : nullptr, elapsed_sec);
      push_frame_vfx(eye);
      renderer.set_camera_projection(cam_proj.near_z, cam_proj.far_z, cam_proj.proj00, cam_proj.proj11);
      renderer.set_camera_vp(vp);
      sync_post_and_lut(vp, cam_proj, is_cockpit, sim_paused ? 0.0f : float(dt), elapsed_sec);

      if (photo_mode.active() && actions.photo_capture) {
        ui_list.clear();
        flush_ui_atlas_patches();
        renderer.set_ui(ui_list.items());
        FrameConstants pfc{};
        std::vector<uint8_t> prgba;
        std::string perr;
        if (renderer.render_offscreen(pfc, rw, rh, prgba, perr)) {
          for (size_t pi = 3; pi < prgba.size(); pi += 4) prgba[pi] = 255;
          MultiGamePhotoMode::apply_photo_grade_rgba(prgba.data(), rw, rh, photo_mode.settings());
          char fname[128];
          std::snprintf(fname, sizeof(fname), "shift_photo_%03u.png", ++photo_seq);
          if (stbi_write_png(fname, int(rw), int(rh), 4, prgba.data(), int(rw * 4u))) {
            std::printf("[%s] photo-wrote %s (%ux%u, preset=%s)\n", badge.c_str(), fname, rw, rh,
                        photo_filter_preset_name(photo_mode.settings().preset));
          }
        }
      }

      FrameConstants dummy_fc{};
      if (!renderer.draw_frame(dummy_fc, err)) {
        std::fprintf(stderr, "carview(%s): draw_frame failed: %s\n", game_id.c_str(), err.c_str());
        break;
      }
      ++frames;
      if (cfg.window_frames_limit > 0 && frames >= cfg.window_frames_limit) running = false;
    }
    if (!cfg.no_save) {
      if (fh2_session) (void)fh2_session->save(nullptr);
      if (fm3_session) (void)fm3_session->save(nullptr);
      if (fm4_career && !fm4_save_path.empty()) (void)fm4_career->save(fm4_save_path, nullptr);
    }
    audio_host.shutdown();
    input_host.shutdown();
    renderer.wait_idle();
    gpu_host.shutdown();
    return 0;
  }

  // Headless deterministic drive/race/showroom + GPU render_offscreen PNG captures.
  const double total_sec = std::clamp(cfg.seconds > 0.0 ? cfg.seconds : 1.5, 0.05, 60.0);
  const int total_steps = std::max(1, int(std::round(total_sec / drive::Vehicle::kStep)));
  const int rewind_start_step = cfg.rewind_demo ? std::max(12, int(total_steps * 0.65)) : total_steps + 1;
  const int replay_start_step = cfg.replay_demo ? std::max(12, int(total_steps * 0.65)) : total_steps + 1;
  const std::string effective_out = !cfg.photo_out.empty() ? cfg.photo_out.string() : cfg.out;
  const double shot_every = (cfg.every > 0.0) ? cfg.every : total_sec;
  const bool multi_shot = !effective_out.empty() && !cfg.photo_mode && (total_sec / shot_every > 1.5);
  int next_shot_step = (cfg.rewind_demo || cfg.pit_demo || cfg.replay_demo || cfg.photo_mode)
                           ? total_steps
                           : std::max(1, int(std::round(shot_every / drive::Vehicle::kStep)));
  int shots_written = 0;

  const drive::Vec3 start_pos = vehicles[0]->position();
  double peak_kmh = 0.0;
  std::vector<audio::DrivingAudioFrame> audio_frames;
  if (!cfg.audio_out.empty()) audio_frames.reserve(size_t(total_steps));

  for (int step = 1; step <= total_steps; ++step) {
    if (autovista_active) {
      if (step == std::max(1, total_steps / 2)) {
        autovista.trigger_engine_rev();
      }
      autovista.step(float(drive::Vehicle::kStep));
      update_field_fx(float(drive::Vehicle::kStep));
    } else if (showroom_mode) {
      showroom_cam.advance(float(drive::Vehicle::kStep));
      update_field_fx(float(drive::Vehicle::kStep));
    } else if (cfg.rewind_demo && step >= rewind_start_step && rewind_buf.can_rewind()) {
      if (!rewind_buf.is_rewinding()) (void)rewind_buf.begin_rewind();
      auto vcopy = snapshot_vehicles_vec();
      (void)rewind_buf.step_rewind(drive::Vehicle::kStep, vcopy, consumables, pit_ctrls);
      restore_vehicles_vec(vcopy);
      update_field_fx(float(drive::Vehicle::kStep));
      (void)cam_rig.update_and_evaluate(*vehicles[0], float(drive::Vehicle::kStep));
    } else if (cfg.replay_demo && step >= replay_start_step) {
      if (!replay_dir.is_active()) (void)replay_dir.enter_replay();
      replay_dir.step(drive::Vehicle::kStep);
    } else {
      step_field(false, drive::Input{});
      if (cfg.pit_demo && !pit_ctrls.empty() && pit_ctrls[0].state == drive::PitState::kPitEntry &&
          step >= std::max(1, total_steps / 2)) {
        // Transition smoothly into pit-box servicing for deterministic headless pit verification.
        pit_ctrls[0].state = drive::PitState::kPitServicing;
        pit_ctrls[0].service_timer_s = 1.8;
      }
      (void)cam_rig.update_and_evaluate(*vehicles[0], float(drive::Vehicle::kStep));
    }
    peak_kmh = std::max(peak_kmh, std::fabs(vehicles[0]->speed()) * 3.6);
    if (!cfg.audio_out.empty()) {
      audio::DrivingAudioFrame af{};
      af.rpm = vehicles[0]->rpm();
      af.redline_rpm = vehicles[0]->params().redline_rpm;
      af.throttle = vehicles[0]->applied_throttle();
      af.speed_mps = std::fabs(vehicles[0]->speed());
      af.gear = vehicles[0]->gear();
      double max_slip = 0.0;
      for (const auto& w : vehicles[0]->wheels()) {
        max_slip = std::max(max_slip, std::hypot(w.slip_ratio, w.slip_angle));
      }
      af.slip_mag = std::min(2.5, max_slip);
      audio_frames.push_back(af);
    }

    if (!effective_out.empty() && (step == next_shot_step || (step == total_steps && shots_written == 0))) {
      float vp[16];
      std::array<float, 3> eye{};
      bool is_cockpit = false;
      std::string cam_name;
      const float aspect = fb_h > 0 ? float(fb_w) / float(fb_h) : (16.0f / 9.0f);
      CameraProjParams cam_proj = compute_vulkan_proj_params(52.0f, aspect, 0.25f, 4500.0f);
      if (cfg.photo_mode) {
        const drive::Vec3 p = vehicles[0]->position();
        const drive::Vec3 fwd = drive::rotate(vehicles[0]->orientation(), {0.0, 0.0, 1.0});
        photo_mode.set_ground_floor_y(float(p.y));
        photo_mode.enter({float(p.x), float(p.y), float(p.z)}, float(std::atan2(fwd.x, fwd.z)), 0.72f, 5.4f, 1.35f);
        photo_mode.adjust_roll(-4.5f);
        const auto ppose = photo_mode.evaluate_pose();
        eye = ppose.eye;
        cam_name = "PHOTO MODE";
        build_vulkan_camera_vp_with_up(ppose.eye, ppose.target, ppose.up, ppose.fovy_deg, aspect, ppose.near_z,
                                       ppose.far_z, vp);
        cam_proj = compute_vulkan_proj_params(ppose.fovy_deg, aspect, ppose.near_z, ppose.far_z);
      } else if (autovista_active) {
        autovista.build_camera(vehicles[0]->position(), vehicles[0]->orientation(), fb_w, fb_h, vp, eye);
        cam_name = std::string("AUTOVISTA: ") + autovista.active_hotspot_title();
        const float av_near = (autovista.active_hotspot() == Fm4AutovistaController::kCockpit) ? 0.08f : 0.14f;
        cam_proj = extract_vulkan_proj_params(vp, av_near, 2500.0f);
      } else if (replay_dir.is_active()) {
        const auto rcars = replay_dir.evaluate_cars();
        const ReplayCarPose focus = !rcars.empty() ? rcars[0] : capture_replay_car_pose(*vehicles[0]);
        float track_s = 0.0f;
        if (racing_line && !racing_line->ai_line().points.empty()) {
          const auto& pts = racing_line->ai_line().points;
          double best_d2 = 1e30;
          double accum = 0.0;
          for (size_t k = 0; k < pts.size(); ++k) {
            if (k > 0) {
              accum += std::hypot(double(pts[k].x) - double(pts[k - 1].x), double(pts[k].z) - double(pts[k - 1].z));
            }
            const double dx = double(pts[k].x) - double(focus.pos[0]);
            const double dz = double(pts[k].z) - double(focus.pos[2]);
            const double d2 = dx * dx + dz * dz;
            if (d2 < best_d2) {
              best_d2 = d2;
              track_s = float(accum);
            }
          }
        }
        const auto rview = replay_dir.evaluate_camera(focus, track_s);
        eye = rview.eye;
        is_cockpit = rview.is_cockpit;
        cam_name = replay_camera_mode_name(replay_dir.camera_mode());
        build_vulkan_camera_vp(rview.eye, rview.target, rview.fovy_deg, aspect, rview.near_z, rview.far_z, vp);
        cam_proj = compute_vulkan_proj_params(rview.fovy_deg, aspect, rview.near_z, rview.far_z);
      } else if (showroom_mode) {
        const auto view = showroom_cam.current_view();
        cam_name = showroom_cam.status_label();
        const float gx = float(vehicles[0]->position().x);
        const float gy = float(vehicles[0]->position().y) + 0.55f;
        const float gz = float(vehicles[0]->position().z);
        const float dx = view.eye[0] - gx, dy = view.eye[1] - gy, dz = view.eye[2] - gz;
        const float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
        if (game_shell.is_open()) {
          const float ang = 0.62f;
          eye = {gx + std::sin(ang) * 7.0f, gy + 1.35f, gz + std::cos(ang) * 7.0f};
          build_vulkan_camera_vp(eye, {gx, gy, gz}, 38.0f, aspect, 0.15f, 1200.0f, vp);
          cam_proj = compute_vulkan_proj_params(38.0f, aspect, 0.15f, 1200.0f);
        } else if (dist < 3.6f || dist > 18.0f) {
          const float ang = 0.65f + float(double(step) * drive::Vehicle::kStep) * 0.25f;
          eye = {gx + std::sin(ang) * 5.6f, gy + 1.25f, gz + std::cos(ang) * 5.6f};
          const std::array<float, 3> tgt{gx, gy, gz};
          build_vulkan_camera_vp(eye, tgt, 38.0f, aspect, 0.15f, 1200.0f, vp);
          cam_proj = compute_vulkan_proj_params(38.0f, aspect, 0.15f, 1200.0f);
        } else {
          eye = view.eye;
          const float sr_fov = std::clamp(view.fovy_deg, 32.0f, 52.0f);
          build_vulkan_camera_vp(view.eye, {gx, gy, gz}, sr_fov, aspect, 0.15f, 1200.0f, vp);
          cam_proj = compute_vulkan_proj_params(sr_fov, aspect, 0.15f, 1200.0f);
        }
      } else {
        auto cview = cam_rig.update_and_evaluate(*vehicles[0], 0.0f);
        if (!cview.is_cockpit) {
          double cam_gy = 0.0;
          if (backend->collision().sample_height(cview.eye[0], cview.eye[2], cam_gy)) {
            cview.eye[1] = std::max(cview.eye[1], float(cam_gy) + 1.15f);
          }
        }
        eye = cview.eye;
        is_cockpit = cview.is_cockpit;
        cam_name = drive_camera_mode_name(cam_rig.mode());
        build_vulkan_camera_vp(cview.eye, cview.target, cview.fovy_deg, aspect, cview.near_z, cview.far_z, vp);
        cam_proj = compute_vulkan_proj_params(cview.fovy_deg, aspect, cview.near_z, cview.far_z);
      }

      const bool want_mirror = !cfg.photo_mode && !autovista_active && should_show_rearview_mirror(is_cockpit) &&
                               gpu_host.has_rearview_mirror();
      if (game_shell.is_open() && !cfg.photo_mode) {
        ensure_shell_visible_artwork();
        ui_list.clear();
        game_shell.render(ui_list, fb_w, fb_h, track_label, active_car_label);
      } else if (autovista_active && !cfg.photo_mode) {
        ui_list.clear();
        const auto av_specs = build_autovista_specs();
        autovista.build_hud(ui_list, fb_w, fb_h, vp, vehicles[0]->position(), vehicles[0]->orientation(), av_specs);
      } else {
        const auto mm_cars = build_minimap_markers();
        const std::string career_line = build_career_status();
        const std::string radio_line = audio_host.now_playing_label();
        const auto ui_vm = build_ui_view_model(career_line, radio_line);
        const std::string active_hub = active_fh2_hub_name();
        MultiGameUi4Host* active_ui4 = !cfg.photo_mode ? &ui4_host : nullptr;
        HudModeOverlay mode_ov = build_mode_overlay(cfg.photo_mode);
        mode_ov.show_mirror = want_mirror;
        build_gpu_hud(renderer, ui_bridge, gauge_host, active_ui4, ui_vm, float(drive::Vehicle::kStep), *vehicles[0],
                      consumables[0], racing_line ? director.racer(0) : nullptr, racing_line, mm_cars, total_cars,
                      tel_page, is_fh2, active_hub, badge, active_car_label, track_label, gpu_label, cam_name,
                      radio_line, audio_host.active_vo_subtitle(), career_line, mode_ov, fb_w, fb_h, cfg.metric_units,
                      ui_list);
      }
      flush_ui_atlas_patches();
      renderer.set_ui(ui_list.items());
      update_cockpit_gauge_overlay(is_cockpit);
      update_rearview_mirror(fb_w, fb_h, want_mirror);

      const auto poses = build_poses_with_fx(is_cockpit);
      const float shot_time_sec = float(double(step) * drive::Vehicle::kStep);
      gpu_host.set_frame_state(vp, eye, sky_sample, poses, has_tod ? &tod_state : nullptr, shot_time_sec);
      push_frame_vfx(eye);
      renderer.set_camera_projection(cam_proj.near_z, cam_proj.far_z, cam_proj.proj00, cam_proj.proj11);
      renderer.set_camera_vp(vp);
      sync_post_and_lut(vp, cam_proj, is_cockpit, 0.0f, shot_time_sec);

      FrameConstants dummy_fc{};
      std::vector<uint8_t> rgba;
      if (!renderer.render_offscreen(dummy_fc, fb_w, fb_h, rgba, err)) {
        std::fprintf(stderr, "carview(%s): GPU render_offscreen failed: %s\n", game_id.c_str(), err.c_str());
        gpu_host.shutdown();
        return 1;
      }
      // Modern HDR/FXAA post chain encodes UI mask in alpha (0 on 3D pixels); force opaque alpha for PNG output.
      for (size_t pi = 3; pi < rgba.size(); pi += 4) rgba[pi] = 255;
      if (cfg.photo_mode) {
        MultiGamePhotoMode::apply_photo_grade_rgba(rgba.data(), fb_w, fb_h, photo_mode.settings());
      }
      const std::string png_path = format_out_png(effective_out, shots_written, multi_shot);
      if (!stbi_write_png(png_path.c_str(), int(fb_w), int(fb_h), 4, rgba.data(), int(fb_w * 4u))) {
        std::fprintf(stderr, "carview(%s): failed to write PNG %s\n", game_id.c_str(), png_path.c_str());
        gpu_host.shutdown();
        return 1;
      }
      std::printf("[%s] gpu-wrote %s (%ux%u, t=%.2fs, cars=%zu, ui_shapes=%u, vfonts=%zu, ui4_cmds=%zu, ui4_tex=%zu, "
                  "gauge_cmds=%zu, rline_verts=%zu, photo=%d)\n",
                  badge.c_str(), png_path.c_str(), fb_w, fb_h, double(step) * drive::Vehicle::kStep, total_cars,
                  renderer.last_ui_shape_count(), loaded_vfonts, ui4_host.last_cmd_count(),
                  ui_bridge.cached_texture_count(), gauge_host.last_draw_cmd_count(), racing_line_verts.size(),
                  cfg.photo_mode ? 1 : 0);
      ++shots_written;
      next_shot_step += std::max(1, int(std::round(shot_every / drive::Vehicle::kStep)));
    }
  }

  const drive::Vec3 end_pos = vehicles[0]->position();
  const double dist_m = std::hypot(end_pos.x - start_pos.x, end_pos.z - start_pos.z);
  int grounded = 0;
  for (const auto& w : vehicles[0]->wheels()) {
    if (w.contact) ++grounded;
  }
  const auto* rp = racing_line ? director.racer(0) : nullptr;
  std::printf("[%s] drive complete: cars=%zu t=%.2fs dist=%.2fm speed=%.1fkm/h (peak=%.1fkm/h) rpm=%.0f gear=%d "
              "grounded=%d/4 pos_rank=%u fuel=%.2fL tyre_fl=%.1fC/%.1fPSI vfonts=%zu ui4_cmds=%zu ui4_tex=%zu\n",
              badge.c_str(), total_cars, double(total_steps) * drive::Vehicle::kStep, dist_m,
              std::fabs(vehicles[0]->speed()) * 3.6, peak_kmh, vehicles[0]->rpm(), vehicles[0]->gear(), grounded,
              rp ? rp->position : 1u, consumables[0].fuel_liters, consumables[0].tyres[0].mean_temp_c(),
              consumables[0].tyres[0].pressure_psi, loaded_vfonts, ui4_host.last_cmd_count(),
              ui_bridge.cached_texture_count());

  // Multi-title WAV audio stem capture (ARCH-30 & ARCH-31), rendering real FSB4/XMA2 per-car engine
  // loops + tyre/wind + FM3 loose .xma / FH2 MP3 soundtrack through LiveMultiTitleMixer.
  if (!cfg.audio_out.empty() && !audio_frames.empty()) {
    std::vector<audio::LiveAudioTelemetry> live_frames;
    live_frames.reserve(audio_frames.size());
    for (const auto& af : audio_frames) {
      audio::LiveAudioTelemetry lt{};
      lt.rpm = af.rpm;
      lt.redline_rpm = af.redline_rpm;
      lt.throttle = af.throttle;
      lt.speed_mps = af.speed_mps;
      lt.slip_mag = af.slip_mag;
      lt.gear = af.gear;
      live_frames.push_back(lt);
    }
    audio::MultiTitleAudioStats astats{};
    std::string aerr;
    if (audio_host.render_wav_capture(cfg.audio_out, live_frames, drive::Vehicle::kStep, &astats, &aerr)) {
      std::printf("[%s] audio-wrote %s (%zu frames @ %dHz, rms=%.4f/%.4f, peak=%.4f, music=%d, real_xma_engine=%d, "
                  "bank=%s, loops=%zu)\n",
                  badge.c_str(), cfg.audio_out.string().c_str(), astats.total_frames, astats.sample_rate,
                  astats.rms_left, astats.rms_right, astats.peak_abs, astats.music_mixed ? 1 : 0,
                  audio_host.using_real_xma_engine() ? 1 : 0,
                  audio_host.active_engine_bank_name().empty() ? "-" : audio_host.active_engine_bank_name().c_str(),
                  audio_host.loaded_engine_loops());
    } else {
      std::fprintf(stderr, "[%s] audio-out failed: %s\n", badge.c_str(), aerr.c_str());
    }
  }

  gpu_host.shutdown();
  return 0;
}

}  // namespace carview
