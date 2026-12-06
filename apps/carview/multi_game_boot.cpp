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
#include <set>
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
#include "fh2_retail_ui.h"
#include "fh2_road_gameplay.h"
#include "fm4_autovista.h"
#include "games/demo_arcade/demo_arcade_module.h"
#include "games/fh2/fh2_module.h"
#include "games/fh2/fh2_session.h"
#include "games/fh2/fh2_showcases.h"
#include "games/fm3/fm3_module.h"
#include "games/fm3/fm3_session.h"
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
#include "wave_d_physics_bridge.h"
#include "world/material_profile.h"
#include "world/sky_lighting.h"
#include "world/smashables.h"
#include "world/tod.h"
#include "world/vfx.h"
#include "world/world_anim.h"
#include "world/world_backend.h"

namespace carview {
namespace {

namespace fs = std::filesystem;

std::string lower_ascii(std::string_view s) {
  std::string out(s);
  for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return out;
}

std::string upper_ascii(std::string_view s) {
  std::string out(s);
  for (char& c : out) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
  return out;
}

bool ends_with_ci(std::string_view s, std::string_view suffix) {
  if (s.size() < suffix.size()) return false;
  return lower_ascii(s.substr(s.size() - suffix.size())) == lower_ascii(suffix);
}

fs::path resolve_ci_dir(const fs::path& base, std::string_view child) {
  if (base.empty() || child.empty()) return {};
  std::error_code ec;
  if (!fs::is_directory(base, ec)) return {};
  const fs::path direct = base / child;
  if (fs::is_directory(direct, ec)) return direct;
  const std::string want = lower_ascii(child);
  for (const auto& ent : fs::directory_iterator(base, ec)) {
    if (ec) break;
    std::error_code iec;
    if (ent.is_directory(iec) && lower_ascii(ent.path().filename().string()) == want) {
      return ent.path();
    }
  }
  return {};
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
  auto add_if_missing = [&](world::ParticleEffectDef&& d) {
    if (!lib.find_effect(d.name)) {
      lib.add_effect(std::move(d));
    }
  };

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
    add_if_missing(std::move(d));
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
    add_if_missing(std::move(d));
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
    add_if_missing(std::move(d));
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
    add_if_missing(std::move(d));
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
    add_if_missing(std::move(d));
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
    add_if_missing(std::move(d));
  }

  // Warm Mediterranean off-road vineyard/dirt/gravel rear-tyre dust roost plume (FH2-07)
  {
    world::ParticleEffectDef d{};
    d.name = "fh2_offroad_dust";
    d.budget = 220;
    d.off_axis_var_deg = 26.0f;
    d.off_plane_var_deg = 28.0f;
    d.quantity = 34.0f;
    d.velocity = 3.2f;
    d.velocity_var = 0.45f;
    d.life = 1.45f;
    d.life_var = 0.32f;
    d.shader_kind = world::ParticleShaderKind::kSoft;
    d.size_x = 0.44f;
    d.size_y = 0.44f;
    d.size_var_x = 0.30f;
    d.size_var_y = 0.30f;
    d.grow_for_x = 0.90f;
    d.grow_for_y = 0.90f;
    d.max_size_x = 2.35f;
    d.max_size_y = 2.35f;
    d.spin_time = 2.4f;
    d.spin_time_var = 0.45f;
    d.spin_phase_var = 3.14159f;
    d.spin_alternate = true;
    d.motion_influence = 38.0f;
    d.motion_multiplier = 0.32f;
    d.gravity_strength = 6.5f;
    d.friction_strength = 0.92f;
    d.texture_name.clear();
    d.additive = false;
    d.rgb_start = {0.88f, 0.72f, 0.48f, 0.64f};
    d.rgb_mid = {0.80f, 0.63f, 0.42f, 0.44f};
    d.rgb_end = {0.68f, 0.54f, 0.36f, 0.0f};
    d.fade_in_to = 0.10f;
    d.fade_out_from = 0.46f;
    d.near_fade = 1.8f;
    add_if_missing(std::move(d));
  }
}

std::array<float, 3> resolve_oem_paint_for_car(const shift::catalog::IRacingCatalog* catalog,
                                               std::string_view media_name,
                                               std::array<float, 3> fallback) {
  if (!catalog || media_name.empty()) return fallback;
  std::string lookup(media_name);
  if (lower_ascii(lookup).ends_with("_slod") && lookup.size() > 5u) {
    lookup.resize(lookup.size() - 5u);
  }
  if (const auto* cc = catalog->find_car_by_media(lookup)) {
    if (cc->has_oem_paint) {
      return cc->oem_paint_rgb;
    }
  }
  return fallback;
}

void sync_tuning_defaults_from_car_params(const drive::CarParams& stock, drive::MotorsportTuning& t) {
  t.final_drive = std::clamp(stock.final_drive, 2.20, 6.10);
  const size_t n = std::min<size_t>(t.gears.size(), stock.gears.size());
  for (size_t i = 0; i < n; ++i) {
    t.gears[i] = std::clamp(stock.gears[i], 0.45, 5.5);
  }
  if (stock.layout == drive::CarParams::Layout::kAll) {
    t.diff_center_split = std::clamp(stock.rear_split, 0.1, 0.9);
  }
}

bool fh2_perks_has_extra_life(const shift::games::fh2::Fh2OpenWorldSession* session) {
  if (!session) return false;
  const auto& tree = session->progression().perks();
  for (const auto& p : tree.perks()) {
    if (!tree.is_unlocked(p.id)) continue;
    const std::string k = lower_ascii(p.key + " " + p.name + " " + p.description);
    if (k.find("extra_life") != std::string::npos || k.find("extra life") != std::string::npos ||
        k.find("second_chance") != std::string::npos || k.find("second chance") != std::string::npos) {
      return true;
    }
  }
  return false;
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

struct DrivatarHudTag {
  std::array<float, 3> position{};
  std::string name;
  std::string car_class;
  int pi = 800;
};

struct HudModeOverlay {
  bool hide_all_hud = false;
  bool is_showroom = false;
  bool show_mirror = false;
  bool show_banner = false;
  bool banner_top_right = false;
  bool abs_enabled = true;
  bool tcs_enabled = true;
  bool stm_enabled = false;
  bool abs_active = false;
  bool tcs_active = false;
  bool stm_active = false;
  double rpm_rate = 0.0;
  double last_lap_s = 0.0;
  bool in_countdown = false;
  double countdown_remaining_s = 0.0;
  int countdown_digit = 0;
  std::string banner_title;
  std::string banner_detail;
  float banner_progress = -1.0f;  // [0..1] draws progress bar when >= 0
  uint32_t banner_accent = 0;
  std::string assist_badge;

  // FH2 Pillar 3: 3D-to-2D projected Drivatar overhead tags, Speed Trap flash/banner, Bonus Board toast.
  bool has_view_proj = false;
  std::array<float, 16> view_proj{};
  std::array<float, 3> camera_eye{};
  std::vector<DrivatarHudTag> drivatar_tags;
  float speed_trap_flash_alpha = 0.0f;
  bool show_speed_trap_banner = false;
  double speed_trap_kmh = 0.0;
  bool speed_trap_pb = false;
  std::string speed_trap_title;
  std::string speed_trap_detail;
  float speed_trap_alpha = 1.0f;
  bool show_board_toast = false;
  std::string board_toast_title;
  std::string board_toast_detail;
  float board_toast_alpha = 1.0f;

  // FH2 Pillar 5: Live Skill Chain Counter Pill, Banked Toast, Fast Travel Arrival Banner, Radio Toast.
  bool show_skill_chain = false;
  std::string skill_chain_label;
  int64_t skill_chain_points = 0;
  float skill_chain_mult = 1.0f;
  float skill_chain_timer_01 = 1.0f;
  bool skill_chain_song_active = false;
  bool show_skill_banked_toast = false;
  std::string skill_banked_title;
  std::string skill_banked_detail;
  float skill_banked_alpha = 1.0f;
  bool show_fast_travel_banner = false;
  std::string fast_travel_title;
  std::string fast_travel_detail;
  float fast_travel_alpha = 1.0f;
  bool show_radio_toast = false;
  std::string radio_station;
  std::string radio_track;
  float radio_toast_alpha = 0.0f;
};

uint32_t fh2_class_badge_color(std::string_view cls, uint8_t alpha) {
  if (cls == "S2") return ui::rgba(36, 118, 246, alpha);
  if (cls == "S1") return ui::rgba(164, 62, 224, alpha);
  if (cls == "A") return ui::rgba(224, 44, 48, alpha);
  if (cls == "B") return ui::rgba(244, 126, 26, alpha);
  if (cls == "C") return ui::rgba(232, 186, 28, alpha);
  if (cls == "D") return ui::rgba(56, 164, 232, alpha);
  return ui::rgba(48, 206, 112, alpha);
}

std::string format_comma_int(int value) {
  const bool neg = value < 0;
  std::string digits = std::to_string(neg ? -value : value);
  std::string out;
  out.reserve(digits.size() + digits.size() / 3u + 1u);
  if (neg) out.push_back('-');
  for (size_t i = 0; i < digits.size(); ++i) {
    if (i > 0 && (digits.size() - i) % 3u == 0) out.push_back(',');
    out.push_back(digits[i]);
  }
  return out;
}

struct Fh2SpeedTrapInstance {
  std::string id;
  std::string name;
  std::array<double, 3> road_center{};
  std::array<float, 3> gantry_pos{};
  float yaw_rad = 0.0f;
  bool triggered = false;
  double best_kmh = 0.0;
};

struct BoardDebrisParticle {
  std::array<float, 3> pos{};
  std::array<float, 3> vel{};
  float spin = 0.0f;
  float spin_rate = 0.0f;
  float size_x = 0.14f;
  float size_y = 0.34f;
  float age = 0.0f;
  float life = 1.6f;
  float ground_y = 0.0f;
  bool is_gold = false;
};

void spawn_board_splinter_burst_impl(std::vector<BoardDebrisParticle>& board_debris, uint64_t& rng_state,
                                     const std::array<float, 3>& origin, const std::array<float, 3>& impact_vel,
                                     float ground_y) {
  auto next_u32 = [&rng_state]() -> uint32_t {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 7;
    rng_state ^= rng_state << 17;
    return static_cast<uint32_t>(rng_state & 0xFFFFFFFFULL);
  };
  auto rand01 = [&next_u32]() -> float { return float(next_u32() & 0xFFFFu) / 65535.0f; };
  constexpr float kTwoPi = 6.28318530718f;
  board_debris.reserve(board_debris.size() + 32u);
  for (int i = 0; i < 32; ++i) {
    const float ang = (float(i) / 32.0f) * kTwoPi + (rand01() - 0.5f) * 0.35f;
    const float horiz_spd = 3.2f + rand01() * 7.8f;
    const float up_spd = 4.2f + rand01() * 6.4f;
    BoardDebrisParticle bp{};
    bp.pos = {origin[0] + (rand01() - 0.5f) * 0.65f, origin[1] + (rand01() - 0.2f) * 0.70f,
              origin[2] + (rand01() - 0.5f) * 0.65f};
    bp.vel = {std::cos(ang) * horiz_spd + impact_vel[0] * 0.38f, up_spd + std::max(0.0f, impact_vel[1] * 0.25f),
              std::sin(ang) * horiz_spd + impact_vel[2] * 0.38f};
    bp.spin = rand01() * kTwoPi;
    bp.spin_rate = (rand01() < 0.5f ? -1.0f : 1.0f) * (6.0f + rand01() * 11.0f);
    bp.is_gold = (i % 2 == 0);
    bp.size_x = bp.is_gold ? (0.12f + rand01() * 0.08f) : (0.10f + rand01() * 0.09f);
    bp.size_y = bp.is_gold ? (0.24f + rand01() * 0.14f) : (0.28f + rand01() * 0.18f);
    bp.age = 0.0f;
    bp.life = 1.25f + rand01() * 0.95f;
    bp.ground_y = ground_y;
    board_debris.push_back(bp);
  }
  if (board_debris.size() > 256u) {
    const auto excess = static_cast<std::vector<BoardDebrisParticle>::difference_type>(board_debris.size() - 256u);
    board_debris.erase(board_debris.begin(), board_debris.begin() + excess);
  }
}

void advance_board_debris_impl(std::vector<BoardDebrisParticle>& board_debris, float step_dt_f) {
  size_t write_idx = 0;
  for (size_t i = 0; i < board_debris.size(); ++i) {
    BoardDebrisParticle& bp = board_debris[i];
    bp.age += step_dt_f;
    if (bp.age >= bp.life) continue;
    bp.vel[1] -= 13.5f * step_dt_f;
    const float drag = std::max(0.0f, 1.0f - 0.55f * step_dt_f);
    bp.vel[0] *= drag;
    bp.vel[2] *= drag;
    bp.pos[0] += bp.vel[0] * step_dt_f;
    bp.pos[1] += bp.vel[1] * step_dt_f;
    bp.pos[2] += bp.vel[2] * step_dt_f;
    bp.spin += bp.spin_rate * step_dt_f;
    if (bp.pos[1] < bp.ground_y + 0.06f) {
      bp.pos[1] = bp.ground_y + 0.06f;
      if (bp.vel[1] < -0.5f) {
        bp.vel[1] = -bp.vel[1] * 0.36f;
        bp.vel[0] *= 0.65f;
        bp.vel[2] *= 0.65f;
      } else {
        bp.vel[1] = 0.0f;
      }
    }
    board_debris[write_idx++] = bp;
  }
  board_debris.resize(write_idx);
}

RewindAuxSnapshot build_rewind_aux_impl(const race::IRacingLineProvider* racing_line,
                                        const race::RaceDirector& director, const Fh2SkillChainTracker& skill_chain,
                                        const Fh2HeadToHeadDuel& h2h,
                                        const shift::games::fh2::Fh2ShowcaseDirector& showcase_dir) {
  RewindAuxSnapshot aux{};
  if (const auto* rp0 = racing_line ? director.racer(0) : nullptr) {
    aux.race_timer_s = director.race_clock_s();
    aux.current_lap = rp0->lap;
    aux.current_checkpoint = rp0->next_checkpoint_index;
    aux.race_position = rp0->position;
    aux.clean_lap = !rp0->dirty_lap;
  }
  aux.skill_chain_points = double(skill_chain.base_score);
  aux.skill_chain_multiplier = skill_chain.multiplier;
  aux.skill_chain_timer_s = skill_chain.combo_timer_s;
  aux.h2h_active = h2h.active();
  aux.h2h_elapsed_s = h2h.elapsed_s();
  aux.h2h_distance_remaining_m = h2h.player_dist_to_finish_m();
  aux.showcase_active = showcase_dir.active();
  aux.showcase_elapsed_s = showcase_dir.elapsed_sec();
  return aux;
}

WaveDRewindSidecarEntry capture_rewind_sidecar_impl(
    double sim_time_s, const race::IRacingLineProvider* racing_line, const race::RaceDirector& director,
    const std::vector<std::unique_ptr<race::UnifiedSplineAiBrain>>& brains, const Fh2RoadAiSystem& road_ai,
    const Fh2HeadToHeadDuel& h2h, const Fh2SkillChainTracker& skill_chain, double showcase_elapsed_s) {
  WaveDRewindSidecarEntry se{};
  se.sim_time_s = sim_time_s;
  if (racing_line) {
    se.has_race_snapshot = true;
    se.race_snapshot = director.capture_snapshot();
    se.brain_snapshots.reserve(brains.size());
    for (const auto& b : brains) {
      se.brain_snapshots.push_back(b ? b->capture_snapshot() : race::AiBrainSnapshot{});
    }
  }
  se.road_ai = road_ai.capture_snapshot();
  se.h2h = h2h.capture_snapshot();
  se.skill_chain = skill_chain.capture_snapshot();
  se.showcase_elapsed_s = showcase_elapsed_s;
  return se;
}

void restore_rewind_sidecar_impl(const WaveDRewindSidecarEntry* se, const race::IRacingLineProvider* racing_line,
                                 race::RaceDirector& director,
                                 std::vector<std::unique_ptr<race::UnifiedSplineAiBrain>>& brains,
                                 Fh2RoadAiSystem& road_ai, Fh2HeadToHeadDuel& h2h, Fh2SkillChainTracker& skill_chain) {
  if (!se) return;
  if (se->has_race_snapshot && racing_line) {
    director.restore_snapshot(se->race_snapshot);
    for (size_t bi = 0; bi < brains.size() && bi < se->brain_snapshots.size(); ++bi) {
      if (brains[bi]) brains[bi]->restore_snapshot(se->brain_snapshots[bi]);
    }
  }
  road_ai.restore_snapshot(se->road_ai);
  h2h.restore_snapshot(se->h2h);
  skill_chain.restore_snapshot(se->skill_chain);
}

void resolve_obb_multi_car_contacts_impl(std::vector<std::unique_ptr<drive::Vehicle>>& vehicles, size_t total_cars,
                                         const std::vector<std::array<float, 3>>& car_half_extents,
                                         std::vector<drive::Vehicle::DamageMods>& car_sim_damage, bool is_fh2,
                                         Fh2HeadToHeadDuel& fh2_h2h, const std::array<float, 3>& h2h_rival_extents,
                                         drive::Vehicle::DamageMods& h2h_rival_sim_damage, bool sim_damage_enabled,
                                         world::ParticleSystem& particle_sys,
                                         std::vector<drive::CarContactEvent>& out_contacts) {
  std::vector<drive::Vehicle*> obb_ptrs;
  std::vector<std::array<float, 3>> obb_extents;
  obb_ptrs.reserve(total_cars + 1u);
  obb_extents.reserve(total_cars + 1u);
  for (size_t i = 0; i < total_cars; ++i) {
    if (sim_damage_enabled && i < car_sim_damage.size()) vehicles[i]->set_damage_mods(car_sim_damage[i]);
    obb_ptrs.push_back(vehicles[i].get());
    obb_extents.push_back((i < car_half_extents.size()) ? car_half_extents[i]
                                                        : std::array<float, 3>{0.92f, 0.65f, 2.20f});
  }
  drive::Vehicle* h2h_rival_veh = (is_fh2 && fh2_h2h.active()) ? fh2_h2h.rival_vehicle() : nullptr;
  if (h2h_rival_veh) {
    if (sim_damage_enabled) h2h_rival_veh->set_damage_mods(h2h_rival_sim_damage);
    obb_ptrs.push_back(h2h_rival_veh);
    obb_extents.push_back(h2h_rival_extents);
  }
  if (obb_ptrs.size() <= 1u) return;
  const size_t contact_pairs =
      drive::resolve_multi_car_contacts(obb_ptrs, obb_extents, sim_damage_enabled, &out_contacts);
  if (sim_damage_enabled) {
    for (size_t i = 0; i < total_cars && i < car_sim_damage.size(); ++i) {
      car_sim_damage[i] = vehicles[i]->damage_mods();
    }
    if (h2h_rival_veh) h2h_rival_sim_damage = h2h_rival_veh->damage_mods();
  }
  if (contact_pairs == 0u) return;
  for (const auto& ce : out_contacts) {
    const std::array<float, 3> pt{float(ce.world_point.x), float(ce.world_point.y), float(ce.world_point.z)};
    const std::array<float, 3> nrm{float(ce.world_normal.x), std::max(0.25f, float(ce.world_normal.y)),
                                   float(ce.world_normal.z)};
    const drive::Vec3 va = obb_ptrs[ce.vehicle_a]->velocity();
    const drive::Vec3 vb = obb_ptrs[ce.vehicle_b]->velocity();
    const std::array<float, 3> avg_vel{float(0.5 * (va.x + vb.x)), float(0.5 * (va.y + vb.y)),
                                       float(0.5 * (va.z + vb.z))};
    particle_sys.spawn_collision_impact(pt, nrm, avg_vel, std::max(4.0f, float(ce.relative_speed_ms)), true);
  }
}

SkillChainBankEvent step_fh2_road_and_skills_impl(
    std::vector<std::unique_ptr<drive::Vehicle>>& vehicles, size_t total_cars, Fh2RoadAiSystem& fh2_road_ai,
    Fh2HeadToHeadDuel& fh2_h2h, Fh2SkillChainTracker& fh2_skill_chain, const traffic::Roads* fh2_roads_ptr,
    const world::ICollisionWorld& col, double vfx_time, bool smash_world_loaded,
    const std::vector<world::SmashEvent>& smash_events, const std::vector<drive::CarContactEvent>& car_contacts,
    const shift::games::fh2::Fh2OpenWorldSession* fh2_session, bool skill_song_active,
    world::ParticleSystem& particle_sys) {
  const drive::Vec3 p_now = vehicles[0]->position();
  const drive::Vec3 pfwd = drive::rotate(vehicles[0]->orientation(), {0.0, 0.0, 1.0});
  fh2_road_ai.step(drive::Vehicle::kStep, fh2_roads_ptr, col, p_now, std::atan2(pfwd.x, pfwd.z),
                   std::fabs(vehicles[0]->speed()));

  std::vector<drive::Vehicle*> ai_ptrs;
  std::vector<const drive::Vehicle*> opp_const_ptrs;
  ai_ptrs.reserve(total_cars);
  opp_const_ptrs.reserve(total_cars);
  for (size_t i = 1; i < total_cars; ++i) {
    ai_ptrs.push_back(vehicles[i].get());
    opp_const_ptrs.push_back(vehicles[i].get());
  }
  if (fh2_h2h.active() && fh2_h2h.rival_vehicle()) {
    ai_ptrs.push_back(fh2_h2h.rival_vehicle());
    opp_const_ptrs.push_back(fh2_h2h.rival_vehicle());
  }
  std::vector<RoadCollisionEvent> road_collisions;
  fh2_road_ai.resolve_player_and_ai_collisions(*vehicles[0], ai_ptrs, vfx_time, road_collisions);
  for (const auto& rc : road_collisions) {
    if (rc.involves_player && rc.relative_speed_mps > 3.0) {
      const drive::Vec3 pv = vehicles[0]->velocity();
      particle_sys.spawn_collision_impact(
          {float(rc.contact_point.x), float(rc.contact_point.y), float(rc.contact_point.z)},
          {float(rc.contact_normal.x), 0.35f, float(rc.contact_normal.z)}, {float(pv.x), float(pv.y), float(pv.z)},
          float(std::max(4.0, rc.relative_speed_mps)), true);
    }
  }

  const bool has_extra_life = fh2_perks_has_extra_life(fh2_session);
  if (smash_world_loaded && !smash_events.empty()) {
    for (const auto& sev : smash_events) {
      const std::string stem_lo = lower_ascii(sev.prop_stem);
      const bool is_land = stem_lo.find("bush") != std::string::npos || stem_lo.find("tree") != std::string::npos ||
                           stem_lo.find("hedge") != std::string::npos || stem_lo.find("vine") != std::string::npos ||
                           stem_lo.find("plant") != std::string::npos;
      fh2_skill_chain.on_smashable_broken(100, is_land);
    }
  }
  for (const auto& ce : car_contacts) {
    if (ce.vehicle_a != 0u && ce.vehicle_b != 0u) continue;
    const size_t opp_slot = (ce.vehicle_a == 0u ? ce.vehicle_b : ce.vehicle_a);
    if (opp_slot >= 1u) fh2_skill_chain.on_opponent_paint_brush(opp_slot - 1u, ce.relative_speed_ms);
    (void)fh2_skill_chain.on_hard_collision(ce.relative_speed_ms, has_extra_life);
  }

  SkillChainStepContext sc_ctx{};
  sc_ctx.player = vehicles[0].get();
  sc_ctx.road_ai = &fh2_road_ai;
  sc_ctx.opponents = opp_const_ptrs;
  sc_ctx.collisions = road_collisions;
  sc_ctx.sim_time_s = vfx_time;
  sc_ctx.perk_max_mult_bonus = fh2_session ? fh2_session->progression().perks().skill_chain_multiplier_bonus() : 0.0;
  sc_ctx.skill_song_active = skill_song_active;
  sc_ctx.has_extra_life_perk = has_extra_life;
  sc_ctx.auto_bank_on_idle = true;
  return fh2_skill_chain.step(drive::Vehicle::kStep, sc_ctx);
}

struct Fh2GpsPathSample {
  double x = 0.0;
  double y = 0.0;
  double z = 0.0;
  double tx = 0.0;
  double tz = 1.0;
  double s_m = 0.0;  // arc length ahead of player (m)
};

// Projects a glowing Horizon-cyan 3D GPS road ribbon hugging terrain collision height along `samples`.
void build_fh2_gps_ribbon_mesh(const std::vector<Fh2GpsPathSample>& samples, const world::ICollisionWorld& col,
                               double near_m, double far_m, float time_sec,
                               std::vector<world::SkidVertex>& out_tris) {
  if (samples.size() < 2u || far_m <= near_m + 1.0) return;

  constexpr float kHalfWidthM = 1.10f;  // ~2.2 m wide glowing GPS ribbon
  constexpr double kLiftY = 0.14;
  constexpr float kBaseR = 0.14f;
  constexpr float kBaseG = 0.78f;
  constexpr float kBaseB = 1.00f;
  constexpr float kBaseA = 0.72f;

  auto smoothstep01 = [](float t) -> float {
    const float c = std::clamp(t, 0.0f, 1.0f);
    return c * c * (3.0f - 2.0f * c);
  };
  auto to_u8 = [](float v) -> uint8_t { return static_cast<uint8_t>(std::clamp(v * 255.0f, 0.0f, 255.0f)); };

  std::vector<std::array<world::SkidVertex, 2>> strip;
  strip.reserve(samples.size());

  const double eff_far = std::min(far_m, samples.back().s_m);
  if (eff_far <= near_m + 1.0) return;

  for (const auto& pt : samples) {
    if (pt.s_m < near_m - 0.5 || pt.s_m > eff_far + 0.5) continue;
    const double tlen = std::hypot(pt.tx, pt.tz);
    const double tx = (tlen > 1e-5) ? (pt.tx / tlen) : 0.0;
    const double tz = (tlen > 1e-5) ? (pt.tz / tlen) : 1.0;
    const auto rgt = traffic::right_of(tx, tz);
    const double rx = rgt[0] * double(kHalfWidthM);
    const double rz = rgt[1] * double(kHalfWidthM);

    double cy = pt.y;
    (void)col.sample_height(pt.x, pt.z, cy);
    if (!std::isfinite(cy)) cy = pt.y;

    const double lx = pt.x - rx;
    const double lz = pt.z - rz;
    double ly = cy;
    if (!col.sample_height(lx, lz, ly) || !std::isfinite(ly)) ly = cy;
    ly = std::clamp(ly, cy - 0.35, cy + 0.35);

    const double rx_pos = pt.x + rx;
    const double rz_pos = pt.z + rz;
    double ry = cy;
    if (!col.sample_height(rx_pos, rz_pos, ry) || !std::isfinite(ry)) ry = cy;
    ry = std::clamp(ry, cy - 0.35, cy + 0.35);

    const float fade_near = smoothstep01(float((pt.s_m - near_m) / 10.0));
    const float fade_far = smoothstep01(float((eff_far - pt.s_m) / 24.0));
    const float pulse = 0.90f + 0.10f * std::sin(float(pt.s_m) * 0.42f - time_sec * 5.2f);
    const float alpha = kBaseA * fade_near * fade_far;

    const std::array<uint8_t, 4> col_u8{
        to_u8(kBaseR * pulse),
        to_u8(kBaseG * pulse),
        to_u8(kBaseB * pulse),
        to_u8(alpha),
    };

    const float v_coord = float(pt.s_m / 6.0);
    world::SkidVertex vl{};
    vl.pos = {float(lx), float(ly + kLiftY), float(lz)};
    vl.normal = {0.0f, 1.0f, 0.0f};
    vl.uv = {0.0f, v_coord};
    vl.rgba = col_u8;

    world::SkidVertex vr{};
    vr.pos = {float(rx_pos), float(ry + kLiftY), float(rz_pos)};
    vr.normal = {0.0f, 1.0f, 0.0f};
    vr.uv = {1.0f, v_coord};
    vr.rgba = col_u8;

    strip.push_back({vl, vr});
  }

  if (strip.size() < 2u) return;
  out_tris.reserve(out_tris.size() + (strip.size() - 1u) * 6u);
  for (size_t i = 0; i + 1u < strip.size(); ++i) {
    out_tris.push_back(strip[i][0]);
    out_tris.push_back(strip[i][1]);
    out_tris.push_back(strip[i + 1u][0]);
    out_tris.push_back(strip[i][1]);
    out_tris.push_back(strip[i + 1u][1]);
    out_tris.push_back(strip[i + 1u][0]);
  }
}

// Appends rising colored smoke flare plumes and bright canister glow sprites at both pylon bases of each arch.
void append_fh2_checkpoint_smoke_flares(const std::vector<CheckpointArchGpuPose>& checkpoints,
                                        const world::ICollisionWorld& col, const std::array<float, 3>& player_pos,
                                        float time_sec, std::vector<world::ParticleSprite>& alpha_sprites,
                                        std::vector<world::ParticleSprite>& add_sprites) {
  if (checkpoints.empty()) return;
  constexpr float kMaxFlareRangeM = 420.0f;
  constexpr int kSmokePuffsPerPylon = 10;
  constexpr float kTwoPi = 6.28318530718f;

  alpha_sprites.reserve(alpha_sprites.size() + checkpoints.size() * 2u * size_t(kSmokePuffsPerPylon));
  add_sprites.reserve(add_sprites.size() + checkpoints.size() * 4u);

  for (size_t ci = 0; ci < checkpoints.size(); ++ci) {
    const auto& cp = checkpoints[ci];
    const float dist = std::hypot(cp.center[0] - player_pos[0], cp.center[2] - player_pos[2]);
    if (dist > kMaxFlareRangeM) continue;
    const float dist_fade = std::clamp((kMaxFlareRangeM - dist) / 85.0f, 0.0f, 1.0f);

    const float fx = std::sin(cp.heading_rad);
    const float fz = std::cos(cp.heading_rad);
    const float rx = fz;
    const float rz = -fx;
    const float half_w = std::max(4.0f, cp.width_m * 0.5f);

    const std::array<float, 3> flare_rgb =
        (cp.is_finish && cp.accent_rgb[2] < 0.45f)
            ? std::array<float, 3>{1.0f, 0.66f, 0.14f}
            : cp.accent_rgb;

    for (int side_idx = 0; side_idx < 2; ++side_idx) {
      const float side = (side_idx == 0) ? -1.0f : 1.0f;
      const float bx = cp.center[0] + rx * (side * half_w);
      const float bz = cp.center[2] + rz * (side * half_w);
      double by_d = double(cp.center[1]);
      if (col.sample_height(double(bx), double(bz), by_d) && std::isfinite(by_d)) {
        by_d = std::clamp(by_d, double(cp.center[1]) - 2.5, double(cp.center[1]) + 2.5);
      } else {
        by_d = double(cp.center[1]);
      }
      const float by = float(by_d);

      // Rising colored smoke plume billowing gently in the coastal breeze.
      for (int k = 0; k < kSmokePuffsPerPylon; ++k) {
        float phase = std::fmod(time_sec * 0.34f + float(k) / float(kSmokePuffsPerPylon) + float(ci) * 0.19f +
                                    float(side_idx) * 0.37f,
                                1.0f);
        if (phase < 0.0f) phase += 1.0f;

        const float rise_h = 0.45f + phase * 12.8f;
        const float drift_x = phase * phase * 2.35f +
                              std::sin(phase * kTwoPi + time_sec * 1.35f + float(k) * 0.9f) * 0.34f * phase;
        const float drift_z = phase * phase * 1.15f +
                              std::cos(phase * 5.2f + time_sec * 1.10f + float(k) * 1.1f) * 0.28f * phase;
        const float sz = 0.65f + phase * 2.45f;
        const float fade_in = std::clamp(phase / 0.11f, 0.0f, 1.0f);
        const float fade_out = std::clamp((1.0f - phase) / 0.52f, 0.0f, 1.0f);
        const float alpha = 0.56f * fade_in * fade_out * dist_fade;

        // Softly lighten smoke from saturated flare pigment toward sunlit warm haze as it rises.
        const float mix = phase * 0.42f;
        const float cr = std::clamp(flare_rgb[0] * (1.0f - mix) + 0.98f * mix, 0.0f, 1.0f);
        const float cg = std::clamp(flare_rgb[1] * (1.0f - mix) + 0.90f * mix, 0.0f, 1.0f);
        const float cb = std::clamp(flare_rgb[2] * (1.0f - mix) + 0.80f * mix, 0.0f, 1.0f);

        world::ParticleSprite sp{};
        sp.pos = {bx + drift_x, by + rise_h, bz + drift_z};
        sp.vel = {0.8f, 3.6f, 0.4f};
        sp.size_x = sz;
        sp.size_y = sz * 1.08f;
        sp.spin_rad = (side * 0.7f) * (time_sec * 0.65f + float(k) * 0.83f);
        sp.soft_depth_m = 0.95f;
        sp.rgba = {cr, cg, cb, alpha};
        sp.additive = false;
        sp.velocity_aligned = false;
        sp.dynamic_lighting = true;
        sp.render_in_mirror = true;
        alpha_sprites.push_back(sp);
      }

      // Additive glowing flare canister core at each pylon base.
      const float flicker = 0.88f + 0.12f * std::sin(time_sec * 17.0f + float(ci * 3 + side_idx) * 2.1f);
      for (int g = 0; g < 2; ++g) {
        const float gh = (g == 0) ? 0.36f : 1.05f;
        const float gsz = (g == 0) ? 1.15f : 1.55f;
        const float ga = ((g == 0) ? 0.88f : 0.46f) * flicker * dist_fade;
        world::ParticleSprite gl{};
        gl.pos = {bx, by + gh, bz};
        gl.vel = {0.0f, 2.2f, 0.0f};
        gl.size_x = gsz;
        gl.size_y = gsz * 1.15f;
        gl.spin_rad = time_sec * (g == 0 ? 1.2f : -0.9f);
        gl.soft_depth_m = 0.40f;
        gl.rgba = {
            std::clamp(flare_rgb[0] * 0.65f + 0.35f, 0.0f, 1.0f),
            std::clamp(flare_rgb[1] * 0.65f + 0.32f, 0.0f, 1.0f),
            std::clamp(flare_rgb[2] * 0.55f + 0.25f, 0.0f, 1.0f),
            ga,
        };
        gl.additive = true;
        gl.velocity_aligned = false;
        gl.dynamic_lighting = false;
        gl.render_in_mirror = true;
        add_sprites.push_back(gl);
      }
    }
  }
}

bool eval_fh2_path_at_s(const std::vector<Fh2GpsPathSample>& path, double target_s, Fh2GpsPathSample& out) {
  if (path.size() < 2u || target_s < path.front().s_m || target_s > path.back().s_m) return false;
  auto it = std::lower_bound(path.begin(), path.end(), target_s,
                             [](const Fh2GpsPathSample& p, double s) { return p.s_m < s; });
  if (it == path.begin()) {
    out = path.front();
    return true;
  }
  if (it == path.end()) {
    out = path.back();
    return true;
  }
  const auto& b = *it;
  const auto& a = *(it - 1);
  const double span = std::max(1e-5, b.s_m - a.s_m);
  const double u = std::clamp((target_s - a.s_m) / span, 0.0, 1.0);
  out.x = a.x + (b.x - a.x) * u;
  out.y = a.y + (b.y - a.y) * u;
  out.z = a.z + (b.z - a.z) * u;
  const double tx = a.tx + (b.tx - a.tx) * u;
  const double tz = a.tz + (b.tz - a.tz) * u;
  const double tl = std::hypot(tx, tz);
  out.tx = (tl > 1e-5) ? (tx / tl) : a.tx;
  out.tz = (tl > 1e-5) ? (tz / tl) : a.tz;
  out.s_m = target_s;
  return true;
}

bool resample_fh2_polyline_xz(const std::vector<std::array<double, 2>>& poly, double fallback_y, double max_dist_m,
                              double step_m, std::vector<Fh2GpsPathSample>& out) {
  out.clear();
  if (poly.size() < 2u) return false;
  std::vector<double> cum(poly.size(), 0.0);
  for (size_t i = 1; i < poly.size(); ++i) {
    cum[i] = cum[i - 1u] + std::hypot(poly[i][0] - poly[i - 1u][0], poly[i][1] - poly[i - 1u][1]);
  }
  const double total = cum.back();
  if (total < 12.0) return false;
  const double lim = std::min(total, max_dist_m);
  const double ds = std::max(1.0, step_m);
  size_t seg = 0;
  for (double s = 0.0; s <= lim + 1e-4; s += ds) {
    const double sc = std::min(s, lim);
    while (seg + 2u < poly.size() && cum[seg + 1u] < sc) ++seg;
    const double seg_len = std::max(1e-5, cum[seg + 1u] - cum[seg]);
    const double u = std::clamp((sc - cum[seg]) / seg_len, 0.0, 1.0);
    const double x = poly[seg][0] + (poly[seg + 1u][0] - poly[seg][0]) * u;
    const double z = poly[seg][1] + (poly[seg + 1u][1] - poly[seg][1]) * u;
    const double dx = poly[seg + 1u][0] - poly[seg][0];
    const double dz = poly[seg + 1u][1] - poly[seg][1];
    const double dl = std::hypot(dx, dz);
    Fh2GpsPathSample smp{};
    smp.x = x;
    smp.y = fallback_y;
    smp.z = z;
    smp.tx = (dl > 1e-5) ? (dx / dl) : 0.0;
    smp.tz = (dl > 1e-5) ? (dz / dl) : 1.0;
    smp.s_m = sc;
    out.push_back(smp);
    if (s >= lim) break;
  }
  return out.size() >= 2u;
}

// Walks forward along the Anthem.nav road network (biasing toward an optional destination hub at junctions),
// falling back gracefully to the vehicle's forward tangent when off-road or when no nav graph is loaded.
void sample_fh2_nav_forward_chain(const traffic::Roads* roads, const drive::Vec3& ppos, double pfx, double pfz,
                                  bool has_dest, double dest_x, double dest_z, double max_dist_m, double step_m,
                                  std::vector<Fh2GpsPathSample>& out, double& out_anchor_phase_m,
                                  bool& out_used_roads) {
  out.clear();
  out_anchor_phase_m = 0.0;
  out_used_roads = false;
  const double ds = std::max(1.0, step_m);

  auto walk_toward_dest = [&](int& r, double& s, int& d, double dist) -> bool {
    if (!roads || r < 0 || size_t(r) >= roads->roads().size()) return false;
    if (!has_dest) {
      return Fh2RoadAiSystem::walk_along(*roads, r, s, d, dist, 0u);
    }
    double rem = dist;
    for (int hops = 0; hops < 8; ++hops) {
      const auto& rd = roads->roads()[size_t(r)];
      if (rd.length <= 0.1 || rd.nodes.size() < 2u) return false;
      const double next_s = s + double(d) * rem;
      if (next_s >= 0.0 && next_s <= rd.length) {
        s = next_s;
        return true;
      }
      const double consumed = (d > 0) ? std::max(0.0, rd.length - s) : std::max(0.0, s);
      rem = std::max(0.0, rem - consumed);
      const uint32_t end_node = (d > 0) ? rd.nodes.back() : rd.nodes.front();
      std::array<double, 2> end_tan{0.0, 1.0};
      const traffic::P3 end_pt = roads->point_at(r, (d > 0) ? rd.length : 0.0, nullptr, &end_tan);
      const double in_x = end_tan[0] * double(d);
      const double in_z = end_tan[1] * double(d);
      double gx = dest_x - end_pt.x;
      double gz = dest_z - end_pt.z;
      const double gl = std::hypot(gx, gz);
      if (gl > 1e-4) {
        gx /= gl;
        gz /= gl;
      } else {
        gx = in_x;
        gz = in_z;
      }

      int best_r = -1;
      int best_d = 1;
      double best_s = 0.0;
      double best_score = -1e9;
      if (end_node < roads->node_count()) {
        for (const auto& nb : roads->at_node(end_node)) {
          const int nr_idx = nb.first;
          const int npos = nb.second;
          if (nr_idx == r || nr_idx < 0 || size_t(nr_idx) >= roads->roads().size()) continue;
          const auto& nr = roads->roads()[size_t(nr_idx)];
          if (nr.disabled || nr.nodes.size() < 2u || npos < 0 || size_t(npos) >= nr.s.size()) continue;
          auto consider = [&](int cand_dir) {
            const double cs = nr.s[size_t(npos)];
            std::array<double, 2> ctan{0.0, 1.0};
            (void)roads->point_at(nr_idx, cs, nullptr, &ctan);
            const double ox = ctan[0] * double(cand_dir);
            const double oz = ctan[1] * double(cand_dir);
            const double fwd_dot = in_x * ox + in_z * oz;
            if (fwd_dot < -0.45) return;
            const double goal_dot = gx * ox + gz * oz;
            const double score = fwd_dot * 0.45 + goal_dot * 0.55;
            if (score > best_score) {
              best_score = score;
              best_r = nr_idx;
              best_d = cand_dir;
              best_s = cs;
            }
          };
          if (size_t(npos + 1) < nr.nodes.size()) consider(1);
          if (npos > 0 && !nr.oneway) consider(-1);
        }
      }
      if (best_r < 0) return false;
      r = best_r;
      d = best_d;
      s = best_s;
    }
    return true;
  };

  if (roads && !roads->roads().empty()) {
    const auto hit = roads->nearest(ppos.x, ppos.z, false, 140.0);
    if (hit.road >= 0 && size_t(hit.road) < roads->roads().size()) {
      int r = hit.road;
      double s = hit.s;
      std::array<double, 2> rtan{pfx, pfz};
      const traffic::P3 pt0 = roads->point_at(r, s, nullptr, &rtan);
      int d = (rtan[0] * pfx + rtan[1] * pfz >= 0.0) ? 1 : -1;
      out_anchor_phase_m = (d > 0) ? s : std::max(0.0, roads->roads()[size_t(r)].length - s);
      out_used_roads = true;

      Fh2GpsPathSample smp0{};
      smp0.x = pt0.x;
      smp0.y = pt0.y;
      smp0.z = pt0.z;
      smp0.tx = rtan[0] * double(d);
      smp0.tz = rtan[1] * double(d);
      smp0.s_m = 0.0;
      out.push_back(smp0);

      for (double dist = ds; dist <= max_dist_m + 1e-4; dist += ds) {
        if (!walk_toward_dest(r, s, d, ds)) break;
        std::array<double, 2> tan{pfx, pfz};
        const traffic::P3 pt = roads->point_at(r, s, nullptr, &tan);
        Fh2GpsPathSample smp{};
        smp.x = pt.x;
        smp.y = pt.y;
        smp.z = pt.z;
        smp.tx = tan[0] * double(d);
        smp.tz = tan[1] * double(d);
        smp.s_m = dist;
        out.push_back(smp);
      }
    }
  }

  // Graceful forward-tangent fallback if off-road or road chain stopped early.
  if (out.size() < 4u) {
    out.clear();
    out_used_roads = false;
    out_anchor_phase_m = 0.0;
    double dir_x = pfx;
    double dir_z = pfz;
    if (has_dest) {
      const double dx = dest_x - ppos.x;
      const double dz = dest_z - ppos.z;
      const double dl = std::hypot(dx, dz);
      if (dl > 15.0) {
        dir_x = dx / dl;
        dir_z = dz / dl;
      }
    }
    for (double dist = 0.0; dist <= max_dist_m + 1e-4; dist += ds) {
      Fh2GpsPathSample smp{};
      smp.x = ppos.x + dir_x * dist;
      smp.y = ppos.y;
      smp.z = ppos.z + dir_z * dist;
      smp.tx = dir_x;
      smp.tz = dir_z;
      smp.s_m = dist;
      out.push_back(smp);
    }
  }
}

// Builds live FH2 3D Horizon checkpoint arches, glowing cyan GPS road ribbon, and rising colored smoke flares.
void build_fh2_checkpoints_and_gps(const drive::Vehicle& player, const world::ICollisionWorld& col,
                                   const race::IRacingLineProvider* racing_line,
                                   const shift::games::fh2::Fh2OpenWorldSession* fh2_session,
                                   bool active_event_mode, std::string_view mode_lo, bool has_map_waypoint,
                                   const std::array<double, 3>& map_waypoint_pos, bool suppress_ribbon,
                                   float time_sec, std::vector<CheckpointArchGpuPose>& out_checkpoints,
                                   std::vector<world::SkidVertex>& out_gps_tris,
                                   std::vector<world::ParticleSprite>& alpha_sprites,
                                   std::vector<world::ParticleSprite>& add_sprites,
                                   const CheckpointArchGpuPose* extra_finish_arch = nullptr) {
  out_checkpoints.clear();
  out_gps_tris.clear();

  const drive::Vec3 ppos = player.position();
  const drive::Vec3 pfwd = drive::rotate(player.orientation(), {0.0, 0.0, 1.0});
  double pfx = pfwd.x;
  double pfz = pfwd.z;
  const double pfl = std::hypot(pfx, pfz);
  if (pfl > 1e-5) {
    pfx /= pfl;
    pfz /= pfl;
  } else {
    pfx = 0.0;
    pfz = 1.0;
  }

  const traffic::Roads* roads_ptr =
      (fh2_session && fh2_session->navigation().ready() && !fh2_session->navigation().roads().roads().empty())
          ? &fh2_session->navigation().roads()
          : nullptr;

  auto sample_ground_y = [&](double x, double z, double fallback_y) -> float {
    double hy = fallback_y;
    if (col.sample_height(x, z, hy) && std::isfinite(hy)) return float(hy);
    return float(fallback_y);
  };

  const std::array<float, 3> event_accent =
      (mode_lo == "showcase")
          ? std::array<float, 3>{0.10f, 0.80f, 1.00f}
          : ((mode_lo == "bucketlist") ? std::array<float, 3>{1.00f, 0.72f, 0.12f}
                                       : std::array<float, 3>{1.00f, 0.38f, 0.06f});

  // Case (a): Active race / championship / showcase / road trip / bucketlist WITH a valid racing_line.
  if (active_event_mode && racing_line && racing_line->ai_line().points.size() >= 2u) {
    const auto& pts = racing_line->ai_line().points;
    const bool closed = racing_line->is_closed_circuit();
    const size_t n = pts.size();
    std::vector<double> cum_s(closed ? (n + 1u) : n, 0.0);
    for (size_t i = 1; i < n; ++i) {
      cum_s[i] = cum_s[i - 1u] + std::hypot(double(pts[i].x) - double(pts[i - 1u].x),
                                            double(pts[i].z) - double(pts[i - 1u].z));
    }
    if (closed) {
      cum_s[n] = cum_s[n - 1u] + std::hypot(double(pts[0].x) - double(pts[n - 1u].x),
                                            double(pts[0].z) - double(pts[n - 1u].z));
    }
    const double total_len = cum_s.back();
    if (total_len > 20.0) {
      size_t best_i = 0;
      double best_d2 = 1e30;
      for (size_t i = 0; i < n; ++i) {
        const double dx = double(pts[i].x) - ppos.x;
        const double dz = double(pts[i].z) - ppos.z;
        const double d2 = dx * dx + dz * dz;
        if (d2 < best_d2) {
          best_d2 = d2;
          best_i = i;
        }
      }
      const double s_player = cum_s[best_i];

      auto eval_line = [&](double s_raw, double& ox, double& oy, double& oz, double& tx, double& tz,
                           float& hw) -> bool {
        double s_q = s_raw;
        if (closed) {
          s_q = std::fmod(s_q, total_len);
          if (s_q < 0.0) s_q += total_len;
        } else {
          if (s_q < 0.0 || s_q > total_len) return false;
        }
        auto it = std::lower_bound(cum_s.begin(), cum_s.end(), s_q);
        size_t i1 = size_t(std::distance(cum_s.begin(), it));
        if (i1 == 0) i1 = 1;
        if (i1 >= cum_s.size()) i1 = cum_s.size() - 1u;
        const size_t i0 = i1 - 1u;
        const auto& a = pts[i0 % n];
        const auto& b = pts[i1 % n];
        const double seg_len = std::max(1e-5, cum_s[i1] - cum_s[i0]);
        const double u = std::clamp((s_q - cum_s[i0]) / seg_len, 0.0, 1.0);
        ox = double(a.x) + (double(b.x) - double(a.x)) * u;
        oy = double(a.y) + (double(b.y) - double(a.y)) * u;
        oz = double(a.z) + (double(b.z) - double(a.z)) * u;
        const double dx = double(b.x) - double(a.x);
        const double dz = double(b.z) - double(a.z);
        const double dl = std::hypot(dx, dz);
        tx = (dl > 1e-5) ? (dx / dl) : pfx;
        tz = (dl > 1e-5) ? (dz / dl) : pfz;
        const float hwa = std::hypot(a.lx, a.lz);
        const float hwb = std::hypot(b.lx, b.lz);
        hw = float(double(hwa) + (double(hwb) - double(hwa)) * u);
        return true;
      };

      // Place next 3 checkpoints every ~180 m ahead along the route (world-locked at 65m + k*180m) + Finish arch.
      constexpr double kCpStepM = 180.0;
      constexpr double kFirstAnchorM = 65.0;
      const double min_ahead_s = s_player + 30.0;
      double first_s = kFirstAnchorM;
      if (min_ahead_s > kFirstAnchorM) {
        first_s = kFirstAnchorM + std::ceil((min_ahead_s - kFirstAnchorM) / kCpStepM) * kCpStepM;
      }

      const double finish_s = total_len;
      const double rem_to_finish = closed ? (total_len - s_player) : std::max(0.0, total_len - s_player);
      const bool show_finish = rem_to_finish >= 20.0 && rem_to_finish <= 680.0;

      for (int k = 0; k < 3; ++k) {
        const double sc = first_s + double(k) * kCpStepM;
        if (!closed && sc > total_len - 40.0) break;
        if (show_finish && std::fabs(sc - finish_s) < 45.0) continue;
        double cx = 0.0, cy = 0.0, cz = 0.0, tx = 0.0, tz = 1.0;
        float hw = 6.0f;
        if (!eval_line(sc, cx, cy, cz, tx, tz, hw)) continue;
        CheckpointArchGpuPose cp{};
        cp.center = {float(cx), sample_ground_y(cx, cz, cy), float(cz)};
        cp.heading_rad = float(std::atan2(tx, tz));
        cp.width_m = std::clamp(hw > 1.0f ? (hw * 2.0f + 2.5f) : 14.0f, 12.0f, 18.0f);
        cp.accent_rgb = event_accent;
        cp.is_finish = false;
        out_checkpoints.push_back(cp);
      }

      if (show_finish) {
        double cx = 0.0, cy = 0.0, cz = 0.0, tx = 0.0, tz = 1.0;
        float hw = 7.0f;
        if (eval_line(closed ? 0.0 : total_len, cx, cy, cz, tx, tz, hw)) {
          CheckpointArchGpuPose fin{};
          fin.center = {float(cx), sample_ground_y(cx, cz, cy), float(cz)};
          fin.heading_rad = float(std::atan2(tx, tz));
          fin.width_m = std::clamp(hw > 1.0f ? (hw * 2.0f + 3.5f) : 16.0f, 14.0f, 20.0f);
          fin.accent_rgb = {1.00f, 0.82f, 0.14f};
          fin.is_finish = true;
          out_checkpoints.push_back(fin);
        }
      }

      // Project glowing Horizon-cyan 3D GPS road ribbon along 12m..160m ahead.
      if (!suppress_ribbon) {
        std::vector<Fh2GpsPathSample> ribbon_samples;
        ribbon_samples.reserve(44u);
        for (double rel = 12.0; rel <= 160.0 + 1e-4; rel += 4.0) {
          double cx = 0.0, cy = 0.0, cz = 0.0, tx = 0.0, tz = 1.0;
          float hw = 6.0f;
          if (!eval_line(s_player + rel, cx, cy, cz, tx, tz, hw)) break;
          Fh2GpsPathSample smp{};
          smp.x = cx;
          smp.y = cy;
          smp.z = cz;
          smp.tx = tx;
          smp.tz = tz;
          smp.s_m = rel;
          ribbon_samples.push_back(smp);
        }
        build_fh2_gps_ribbon_mesh(ribbon_samples, col, 12.0, 160.0, time_sec, out_gps_tris);
      }

      append_fh2_checkpoint_smoke_flares(out_checkpoints, col, {float(ppos.x), float(ppos.y), float(ppos.z)}, time_sec,
                                         alpha_sprites, add_sprites);
      return;
    }
  }

  // Resolve any active FH2 GPS / Road Trip hub / World Map destination for Cases (b) & (c).
  bool has_dest = false;
  double dest_x = 0.0, dest_y = ppos.y, dest_z = 0.0;
  bool has_gps_nav_route = false;
  double gps_route_progress_m = 0.0;
  std::vector<std::array<double, 2>> gps_nav_poly;

  if (fh2_session && fh2_session->navigation().gps_navigator().active()) {
    const auto& gnav = fh2_session->navigation().gps_navigator();
    dest_x = gnav.route().dest_x;
    dest_z = gnav.route().dest_z;
    dest_y = ppos.y;
    has_dest = true;
    gps_route_progress_m = gnav.guidance().route_progress_m;
    gnav.remaining_polyline(gps_nav_poly, 340.0);
    if (gps_nav_poly.size() >= 2u) has_gps_nav_route = true;
  } else if (fh2_session && fh2_session->road_trip().active_hub() != nullptr) {
    const auto* hub = fh2_session->road_trip().active_hub();
    dest_x = hub->position[0];
    dest_y = hub->position[1];
    dest_z = hub->position[2];
    has_dest = true;
  } else if (has_map_waypoint) {
    dest_x = map_waypoint_pos[0];
    dest_y = map_waypoint_pos[1];
    dest_z = map_waypoint_pos[2];
    has_dest = true;
  }

  // Case (c): Active race / roadtrip / showcase / championship / bucketlist WITHOUT racing_line.
  if (active_event_mode) {
    std::vector<Fh2GpsPathSample> path_samples;
    double anchor_phase_m = 0.0;
    bool world_locked_phase = false;
    if (has_gps_nav_route && resample_fh2_polyline_xz(gps_nav_poly, ppos.y, 320.0, 4.0, path_samples) &&
        path_samples.back().s_m >= 55.0) {
      anchor_phase_m = gps_route_progress_m;
      world_locked_phase = true;
    } else {
      sample_fh2_nav_forward_chain(roads_ptr, ppos, pfx, pfz, has_dest, dest_x, dest_z, 300.0, 4.0, path_samples,
                                   anchor_phase_m, world_locked_phase);
    }

    if (path_samples.size() >= 2u) {
      const double path_len = path_samples.back().s_m;
      constexpr double kChainStepM = 135.0;
      double d1 = 62.0;
      if (world_locked_phase) {
        const double mod_s = std::fmod(std::max(0.0, anchor_phase_m), kChainStepM);
        d1 = kChainStepM - mod_s;
        if (d1 < 38.0) d1 += kChainStepM;
        if (d1 > path_len - 25.0) d1 = std::min(62.0, path_len * 0.45);
      }
      const double d2 = d1 + kChainStepM;

      auto push_arch_at = [&](double dist_s, bool is_fin) {
        Fh2GpsPathSample smp{};
        if (!eval_fh2_path_at_s(path_samples, dist_s, smp)) return;
        CheckpointArchGpuPose cp{};
        cp.center = {float(smp.x), sample_ground_y(smp.x, smp.z, smp.y), float(smp.z)};
        cp.heading_rad = float(std::atan2(smp.tx, smp.tz));
        cp.width_m = is_fin ? 16.0f : 14.0f;
        cp.accent_rgb = is_fin ? std::array<float, 3>{1.00f, 0.78f, 0.14f} : event_accent;
        cp.is_finish = is_fin;
        out_checkpoints.push_back(cp);
      };

      push_arch_at(d1, false);
      if (d2 <= path_len) {
        push_arch_at(d2, false);
      } else if (path_len > d1 + 45.0) {
        push_arch_at(path_len - 8.0, false);
      }

      if (has_dest) {
        const double dest_dist = std::hypot(dest_x - ppos.x, dest_z - ppos.z);
        if (dest_dist <= 280.0 && dest_dist >= 16.0) {
          double fx = (dest_x - ppos.x) / dest_dist;
          double fz = (dest_z - ppos.z) / dest_dist;
          if (roads_ptr) {
            const auto dhit = roads_ptr->nearest(dest_x, dest_z, false, 65.0);
            if (dhit.road >= 0) {
              std::array<double, 2> dtan{fx, fz};
              (void)roads_ptr->point_at(dhit.road, dhit.s, nullptr, &dtan);
              const double sign = (dtan[0] * fx + dtan[1] * fz >= 0.0) ? 1.0 : -1.0;
              fx = dtan[0] * sign;
              fz = dtan[1] * sign;
            }
          }
          CheckpointArchGpuPose fin{};
          fin.center = {float(dest_x), sample_ground_y(dest_x, dest_z, dest_y), float(dest_z)};
          fin.heading_rad = float(std::atan2(fx, fz));
          fin.width_m = 16.0f;
          fin.accent_rgb = {1.00f, 0.66f, 0.10f};
          fin.is_finish = true;
          out_checkpoints.push_back(fin);
        }
      }

      if (!suppress_ribbon) {
        build_fh2_gps_ribbon_mesh(path_samples, col, 12.0, 160.0, time_sec, out_gps_tris);
      }
      append_fh2_checkpoint_smoke_flares(out_checkpoints, col, {float(ppos.x), float(ppos.y), float(ppos.z)}, time_sec,
                                         alpha_sprites, add_sprites);
    }
    if (extra_finish_arch) {
      const double fdist = std::hypot(double(extra_finish_arch->center[0]) - ppos.x,
                                      double(extra_finish_arch->center[2]) - ppos.z);
      if (fdist <= 750.0) {
        std::vector<CheckpointArchGpuPose> single_fin{*extra_finish_arch};
        out_checkpoints.push_back(*extra_finish_arch);
        append_fh2_checkpoint_smoke_flares(single_fin, col, {float(ppos.x), float(ppos.y), float(ppos.z)}, time_sec,
                                           alpha_sprites, add_sprites);
      }
    }
    return;
  }

  // Case (b): FH2 Free-Roam with an active destination hub / World Map waypoint.
  if (has_dest) {
    std::vector<Fh2GpsPathSample> path_samples;
    double unused_phase = 0.0;
    bool unused_used = false;
    if (!has_gps_nav_route || !resample_fh2_polyline_xz(gps_nav_poly, ppos.y, 165.0, 4.0, path_samples)) {
      sample_fh2_nav_forward_chain(roads_ptr, ppos, pfx, pfz, true, dest_x, dest_z, 155.0, 4.0, path_samples,
                                   unused_phase, unused_used);
    }
    if (!suppress_ribbon && path_samples.size() >= 2u) {
      build_fh2_gps_ribbon_mesh(path_samples, col, 10.0, 140.0, time_sec, out_gps_tris);
    }

    const double dest_dist = std::hypot(dest_x - ppos.x, dest_z - ppos.z);
    if (dest_dist <= 280.0 && dest_dist >= 10.0) {
      double fx = (dest_x - ppos.x) / dest_dist;
      double fz = (dest_z - ppos.z) / dest_dist;
      if (roads_ptr) {
        const auto dhit = roads_ptr->nearest(dest_x, dest_z, false, 70.0);
        if (dhit.road >= 0) {
          std::array<double, 2> dtan{fx, fz};
          (void)roads_ptr->point_at(dhit.road, dhit.s, nullptr, &dtan);
          const double sign = (dtan[0] * fx + dtan[1] * fz >= 0.0) ? 1.0 : -1.0;
          fx = dtan[0] * sign;
          fz = dtan[1] * sign;
        }
      }
      CheckpointArchGpuPose hub_arch{};
      hub_arch.center = {float(dest_x), sample_ground_y(dest_x, dest_z, dest_y), float(dest_z)};
      hub_arch.heading_rad = float(std::atan2(fx, fz));
      hub_arch.width_m = 16.0f;
      hub_arch.accent_rgb = {1.00f, 0.62f, 0.08f};  // Glowing Horizon Festival Outpost orange/gold
      hub_arch.is_finish = true;
      out_checkpoints.push_back(hub_arch);

      append_fh2_checkpoint_smoke_flares(out_checkpoints, col, {float(ppos.x), float(ppos.y), float(ppos.z)}, time_sec,
                                         alpha_sprites, add_sprites);
    }
  }

  // Head-to-Head magenta Finish Checkpoint Arch (always visible along the duel route).
  if (extra_finish_arch) {
    const double fdist = std::hypot(double(extra_finish_arch->center[0]) - ppos.x,
                                    double(extra_finish_arch->center[2]) - ppos.z);
    if (fdist <= 750.0) {
      std::vector<CheckpointArchGpuPose> single_fin{*extra_finish_arch};
      out_checkpoints.push_back(*extra_finish_arch);
      append_fh2_checkpoint_smoke_flares(single_fin, col, {float(ppos.x), float(ppos.y), float(ppos.z)}, time_sec,
                                         alpha_sprites, add_sprites);
    }
  }
}

// Computes nearest oncoming/passing FH2 AI traffic or Drivatar whoosh intensity [0..1]
// and signed acoustic Doppler pitch shift [-1..+1] (approaching + -> receding -) within 28 m.
void compute_fh2_traffic_doppler(const Fh2RoadAiSystem& road_ai, const drive::Vec3& player_pos,
                                 const drive::Vec3& player_vel, float& out_passby_01, float& out_doppler_shift) {
  out_passby_01 = 0.0f;
  out_doppler_shift = 0.0f;
  constexpr double kMaxDistM = 28.0;
  double best_dist = kMaxDistM;

  auto evaluate_agent = [&](const drive::Vec3& pos, double heading, double speed) {
    const double dx = pos.x - player_pos.x;
    const double dy = pos.y - player_pos.y;
    const double dz = pos.z - player_pos.z;
    const double dist = std::sqrt(dx * dx + dy * dy + dz * dz);
    if (dist >= best_dist || dist < 0.25) return;

    const double avx = std::sin(heading) * speed;
    const double avz = std::cos(heading) * speed;
    const double rvx = avx - player_vel.x;
    const double rvy = -player_vel.y;
    const double rvz = avz - player_vel.z;
    const double rel_speed = std::sqrt(rvx * rvx + rvy * rvy + rvz * rvz);
    if (rel_speed < 2.0) return;

    best_dist = dist;
    const double prox = std::clamp(1.0 - dist / kMaxDistM, 0.0, 1.0);
    const double prox_curve = prox * std::sqrt(prox);
    const double spd_w = std::clamp(rel_speed / 36.0, 0.0, 1.0);
    out_passby_01 = static_cast<float>(std::clamp(prox_curve * (0.25 + 0.75 * spd_w), 0.0, 1.0));

    // Line-of-sight closing speed: positive approaching, negative receding.
    const double v_closing = -(dx * rvx + dy * rvy + dz * rvz) / std::max(dist, 0.5);
    out_doppler_shift = static_cast<float>(std::clamp(v_closing / 55.0, -1.0, 1.0));
  };

  for (const auto& t : road_ai.traffic()) {
    if (t.active) evaluate_agent(t.position, t.heading, t.speed);
  }
  for (const auto& dr : road_ai.drivatars()) {
    if (dr.active) evaluate_agent(dr.position, dr.heading, dr.speed);
  }
}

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
                   ui::List& out_ui, const Fh2RetailMenuContext* fh2_menu_ctx = nullptr,
                   bool* out_fh2_retail_hud_drawn = nullptr) {
  out_ui.clear();
  if (out_fh2_retail_hud_drawn) *out_fh2_retail_hud_drawn = false;
  if (mode_overlay.hide_all_hud) {
    return;
  }
  const MultiGameUiScreen active_screen = ui4_host ? ui4_host->active_screen() : MultiGameUiScreen::kHud;
  const bool fullscreen_overlay = is_fullscreen_overlay_screen(active_screen);

  // Real retail FH2 Anark UI4 overlay screens (Title, Loading, Controls, Pause, World Map, Pre-Race, Post-Race).
  if (is_fh2 && active_screen != MultiGameUiScreen::kHud && ui4_host != nullptr && fh2_menu_ctx != nullptr) {
    if (draw_fh2_retail_overlay_screen(active_screen, &renderer, ui_bridge, *ui4_host, ui_vm, *fh2_menu_ctx, fb_w,
                                       fb_h, out_ui)) {
      return;
    }
  }
  if (active_screen != MultiGameUiScreen::kHud && ui4_host != nullptr) {
    bool ui4_rendered = ui4_host->render_active(&renderer, ui_bridge, ui_vm, dt_seconds, fb_w, fb_h, out_ui);
    if (!ui4_rendered && is_fh2 && active_screen == MultiGameUiScreen::kMapOrSeason) {
      const drive::Vec3 p = vehicle.position();
      ui4_rendered = ui4_host->render_fh2_world_map(&renderer, ui_bridge, active_hub, float(p.x), float(p.z), ui_vm,
                                                    fb_w, fb_h, out_ui);
    }
    if (ui4_rendered || fullscreen_overlay) {
      return;
    }
  }
  if (fullscreen_overlay) {
    return;
  }

  // Real retail FH2 947_HUD SceneScreen path (zero invented dev boxes: GPU/WHEELS/ABS/permanent AUDIO stripped).
  if (is_fh2 && !mode_overlay.is_showroom && active_screen == MultiGameUiScreen::kHud) {
    Fh2RetailHudInput hin{};
    hin.speed_kmh = std::fabs(vehicle.speed()) * 3.6;
    hin.rpm = vehicle.rpm();
    hin.rpm_rate = mode_overlay.rpm_rate;
    hin.redline_rpm = vehicle.params().redline_rpm;
    hin.gear = vehicle.gear();
    hin.metric_units = metric_units;
    hin.abs_enabled = mode_overlay.abs_enabled;
    hin.tcs_enabled = mode_overlay.tcs_enabled;
    hin.stm_enabled = mode_overlay.stm_enabled;
    hin.abs_active = mode_overlay.abs_active;
    hin.tcs_active = mode_overlay.tcs_active;
    hin.stm_active = mode_overlay.stm_active;
    hin.sim_time = vehicle.time();

    if (player_prog && total_cars > 1u) {
      hin.in_race = true;
      hin.circuit = (minimap_line != nullptr && minimap_line->is_closed_circuit());
      hin.place = int(player_prog->position);
      hin.total_cars = int(total_cars);
      hin.lap = int(player_prog->lap);
      hin.total_laps = hin.circuit ? 3 : 1;
      hin.progress_01 = (minimap_line && minimap_line->lap_length_m() > 1.0)
                            ? std::clamp(player_prog->lap_distance_m / minimap_line->lap_length_m(), 0.0, 1.0)
                            : 0.0;
      hin.race_clock_s = vehicle.time();
      hin.current_lap_s = player_prog->current_lap_s;
      hin.last_lap_s = mode_overlay.last_lap_s;
      hin.best_lap_s = player_prog->best_lap_s;
      if (fh2_menu_ctx) {
        hin.standings = fh2_menu_ctx->grid_rows;
      }
    }

    hin.in_countdown = mode_overlay.in_countdown;
    hin.countdown_remaining_s = mode_overlay.countdown_remaining_s;
    hin.countdown_digit = mode_overlay.countdown_digit;

    hin.show_skill_chain = mode_overlay.show_skill_chain;
    hin.skill_points = int(mode_overlay.skill_chain_points);
    hin.skill_mult = mode_overlay.skill_chain_mult;
    hin.skill_timer_01 = mode_overlay.skill_chain_timer_01;
    hin.skill_label = mode_overlay.skill_chain_label;
    hin.skill_song_active = mode_overlay.skill_chain_song_active;

    hin.speed_trap_flash_alpha = mode_overlay.speed_trap_flash_alpha;
    if (mode_overlay.show_speed_trap_banner) {
      hin.show_speed_trap = true;
      hin.speed_trap_kmh = mode_overlay.speed_trap_kmh;
      hin.speed_trap_pb = mode_overlay.speed_trap_pb;
      hin.speed_trap_name = mode_overlay.speed_trap_detail;
    }
    if (mode_overlay.show_board_toast && !mode_overlay.board_toast_title.empty()) {
      hin.show_notification = true;
      hin.notify_title = mode_overlay.board_toast_title;
      hin.notify_detail = mode_overlay.board_toast_detail;
      hin.notify_is_board = (mode_overlay.board_toast_title.find("BOARD") != std::string::npos);
      hin.notify_is_barn = (mode_overlay.board_toast_title.find("BARN") != std::string::npos);
    }

    hin.show_skill_banked = mode_overlay.show_skill_banked_toast;
    hin.skill_banked_title = mode_overlay.skill_banked_title;
    hin.skill_banked_detail = mode_overlay.skill_banked_detail;
    hin.skill_banked_alpha = mode_overlay.skill_banked_alpha;

    hin.show_fast_travel = mode_overlay.show_fast_travel_banner;
    hin.fast_travel_title = mode_overlay.fast_travel_title;
    hin.fast_travel_detail = mode_overlay.fast_travel_detail;
    hin.fast_travel_alpha = mode_overlay.fast_travel_alpha;

    hin.show_radio_toast = mode_overlay.show_radio_toast;
    hin.radio_station = mode_overlay.radio_station;
    hin.radio_track = mode_overlay.radio_track;
    hin.radio_toast_alpha = mode_overlay.radio_toast_alpha;

    hin.vo_subtitle = std::string(vo_subtitle);

    hin.show_mode_banner = mode_overlay.show_banner;
    hin.mode_banner_top_right = mode_overlay.banner_top_right;
    hin.mode_banner_title = mode_overlay.banner_title;
    hin.mode_banner_detail = mode_overlay.banner_detail;
    hin.mode_banner_progress = mode_overlay.banner_progress;
    hin.mode_banner_accent = mode_overlay.banner_accent;
    hin.show_mirror_bezel = mode_overlay.show_mirror;

    hin.has_view_proj = mode_overlay.has_view_proj;
    hin.view_proj = mode_overlay.view_proj;
    hin.camera_eye = mode_overlay.camera_eye;
    hin.drivatars.reserve(mode_overlay.drivatar_tags.size());
    for (const auto& t : mode_overlay.drivatar_tags) {
      hin.drivatars.push_back(Fh2RetailNameTag{t.position, t.name, t.car_class, t.pi});
    }

    hin.minimap_line = minimap_line;
    if (fh2_menu_ctx) {
      hin.loc = fh2_menu_ctx->loc;
      hin.vfs = fh2_menu_ctx->vfs;
      hin.lang = fh2_menu_ctx->lang;
      hin.nav_roads = fh2_menu_ctx->nav_roads;
      hin.gps_route = fh2_menu_ctx->gps_route;
    }
    hin.minimap_cars.reserve(minimap_cars.size());
    for (const auto& mc : minimap_cars) {
      hin.minimap_cars.push_back(Fh2RetailMinimapCar{mc.world_x, mc.world_z, mc.heading_rad, mc.is_player,
                                                     mc.color_rgba});
    }
    const drive::Vec3 vp = vehicle.position();
    hin.player_x = vp.x;
    hin.player_z = vp.z;
    hin.player_heading_rad = minimap_cars.empty() ? 0.0 : minimap_cars[0].heading_rad;

    if (draw_fh2_retail_hud(out_ui, hin, fb_w, fb_h)) {
      if (out_fh2_retail_hud_drawn) *out_fh2_retail_hud_drawn = true;
      if (tel_page != TelemetryPage::kOff) {
        const float ui_scale = std::clamp(float(fb_h) / 720.0f, 1.0f, 3.0f);
        const float vw = float(fb_w) / ui_scale;
        const float vh = float(fb_h) / ui_scale;
        const float pad = 14.0f;
        const size_t tel_start = out_ui.items().size();
        const float tw = std::clamp(vw * 0.30f, 236.0f, 290.0f);
        const float th = 164.0f;
        const float ty = std::max(pad + 64.0f, vh - pad - 180.0f - th);
        draw_motorsport_telemetry_hud(tel_page, vehicle, consumables, pad, ty, tw, th, out_ui);
        out_ui.scale_from(tel_start, ui_scale);
      }
      return;
    }
  }
  if (is_fh2 && mode_overlay.is_showroom) {
    // Retail FH2 showrooms are clean studio views — zero developer GPU/cam/radio overlay bars.
    return;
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

  // FH2 3D-to-2D Projected Overhead Horizon Drivatar Gamertag Pills (drawn behind foreground HUD panels).
  if (is_fh2 && !mode_overlay.is_showroom && active_screen == MultiGameUiScreen::kHud &&
      mode_overlay.has_view_proj && !mode_overlay.drivatar_tags.empty()) {
    struct ProjectedDrivatarPill {
      float sx = 0.0f;
      float sy = 0.0f;
      float dist = 0.0f;
      float alpha = 1.0f;
      const DrivatarHudTag* tag = nullptr;
    };
    std::vector<ProjectedDrivatarPill> pills;
    pills.reserve(mode_overlay.drivatar_tags.size());
    const auto& vp = mode_overlay.view_proj;
    const auto& eye = mode_overlay.camera_eye;

    for (const auto& tag : mode_overlay.drivatar_tags) {
      const float wx = tag.position[0];
      const float wy = tag.position[1] + 2.15f;
      const float wz = tag.position[2];
      const float dx = wx - eye[0];
      const float dy = wy - eye[1];
      const float dz = wz - eye[2];
      const float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
      if (dist < 12.0f || dist > 175.0f) continue;

      const float cx = vp[0] * wx + vp[4] * wy + vp[8] * wz + vp[12];
      const float cy = vp[1] * wx + vp[5] * wy + vp[9] * wz + vp[13];
      const float cz = vp[2] * wx + vp[6] * wy + vp[10] * wz + vp[14];
      const float cw = vp[3] * wx + vp[7] * wy + vp[11] * wz + vp[15];
      if (cw <= 0.1f) continue;

      const float ndc_x = cx / cw;
      const float ndc_y = cy / cw;
      const float ndc_z = cz / cw;
      if (!std::isfinite(ndc_x) || !std::isfinite(ndc_y) || !std::isfinite(ndc_z)) continue;
      if (ndc_z < 0.0f || ndc_z > 1.0f) continue;
      if (ndc_x < -1.02f || ndc_x > 1.02f || ndc_y < -1.02f || ndc_y > 1.02f) continue;

      const float sx = (ndc_x * 0.5f + 0.5f) * vw;
      const float sy = (ndc_y * 0.5f + 0.5f) * vh;
      if (sx < 32.0f || sx > vw - 32.0f || sy < 72.0f || sy > vh - 32.0f) continue;

      const float alpha = (dist <= 110.0f) ? 1.0f : std::clamp((175.0f - dist) / (175.0f - 110.0f), 0.0f, 1.0f);
      if (alpha <= 0.03f) continue;
      pills.push_back(ProjectedDrivatarPill{sx, sy, dist, alpha, &tag});
    }

    // Sort far-to-near so closer Drivatars cleanly overlap distant ones.
    std::sort(pills.begin(), pills.end(),
              [](const ProjectedDrivatarPill& a, const ProjectedDrivatarPill& b) { return a.dist > b.dist; });

    for (const auto& pill : pills) {
      const auto& tag = *pill.tag;
      const uint8_t bg_a = uint8_t(std::clamp(pill.alpha * 204.0f, 0.0f, 255.0f));
      const uint8_t bd_a = uint8_t(std::clamp(pill.alpha * 54.0f, 0.0f, 255.0f));
      const uint8_t tx_a = uint8_t(std::clamp(pill.alpha * 248.0f, 0.0f, 255.0f));
      const uint8_t pi_a = uint8_t(std::clamp(pill.alpha * 198.0f, 0.0f, 255.0f));
      const uint8_t sq_a = uint8_t(std::clamp(pill.alpha * 242.0f, 0.0f, 255.0f));

      ui::TextStyle name_st{};
      name_st.font = ui::Font::kB;
      name_st.size = 9.2f;
      name_st.color = ui::rgba(246, 248, 252, tx_a);

      ui::TextStyle cls_st{};
      cls_st.font = ui::Font::kE;
      cls_st.size = 8.0f;
      cls_st.color = ui::rgba(255, 255, 255, tx_a);
      cls_st.align = ui::Align::kCenter;

      char pi_buf[16];
      std::snprintf(pi_buf, sizeof(pi_buf), "%d", tag.pi);
      ui::TextStyle pi_st{};
      pi_st.font = ui::Font::kB;
      pi_st.size = 8.2f;
      pi_st.color = ui::rgba(196, 208, 224, pi_a);

      const float cls_w = (tag.car_class.size() > 1u) ? 20.0f : 16.0f;
      const float name_w = ui::List::measure(tag.name, name_st);
      const float pi_w = ui::List::measure(pi_buf, pi_st);
      const float pill_w = 5.0f + cls_w + 6.0f + name_w + 6.0f + pi_w + 7.0f;
      const float pill_h = 20.0f;
      const float x0 = std::clamp(pill.sx - 0.5f * pill_w, 8.0f, vw - pill_w - 8.0f);
      const float y1 = pill.sy - 6.0f;
      const float y0 = y1 - pill_h;
      const float tip_x = std::clamp(pill.sx, x0 + 8.0f, x0 + pill_w - 8.0f);

      // Subtle dark glass backing + border.
      out_ui.shadow(x0, y0, x0 + pill_w, y1, ui::rgba(0, 0, 0, uint8_t(pill.alpha * 110.0f)), 4.0f, 6.0f);
      out_ui.rect(x0, y0, x0 + pill_w, y1, ui::rgba(12, 16, 24, bg_a), 4.0f);
      out_ui.frame(x0, y0, x0 + pill_w, y1, ui::rgba(255, 255, 255, bd_a), 1.0f, 4.0f);

      // Colored class badge square on the left (A / S1 / S2 / B).
      const uint32_t cls_col = fh2_class_badge_color(tag.car_class, sq_a);
      const float sq_x0 = x0 + 3.0f;
      const float sq_y0 = y0 + 2.5f;
      const float sq_y1 = y1 - 2.5f;
      out_ui.rect(sq_x0, sq_y0, sq_x0 + cls_w, sq_y1, cls_col, 2.5f);
      out_ui.text(sq_x0 + 0.5f * cls_w, sq_y0 + 3.5f, tag.car_class, cls_st);

      // Crisp Drivatar gamertag + PI number.
      const float tx = sq_x0 + cls_w + 6.0f;
      out_ui.text(tx, y0 + 5.2f, tag.name, name_st);
      out_ui.text(tx + name_w + 6.0f, y0 + 5.8f, pi_buf, pi_st);

      // Subtle downward pointer tick.
      const uint32_t tick_col = ui::rgba(246, 152, 24, uint8_t(pill.alpha * 220.0f));
      out_ui.line(tip_x - 4.0f, y1 + 0.5f, tip_x, y1 + 5.0f, 1.5f, tick_col);
      out_ui.line(tip_x + 4.0f, y1 + 0.5f, tip_x, y1 + 5.0f, 1.5f, tick_col);
    }
  }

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

  const float right_reserve = (mode_overlay.show_banner && mode_overlay.banner_top_right)
                                  ? std::min(448.0f, vw * 0.36f + 16.0f)
                                  : ((player_prog && total_cars > 1) ? 236.0f : 0.0f);
  float max_pill_w = std::max(300.0f, vw - 2.0f * pad - right_reserve);
  if (mode_overlay.show_mirror) {
    max_pill_w = std::min(max_pill_w, std::max(280.0f, mirror_x0 - pad - 14.0f));
  } else if (mode_overlay.show_skill_chain) {
    max_pill_w = std::min(max_pill_w, std::max(280.0f, 0.5f * vw - 156.0f - pad));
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

  // Career strip under top-left pill when active (also clamped cleanly left of Rearview Mirror / Skill Chain).
  if (!career_status.empty()) {
    float max_cw = std::min(740.0f, vw - 2.0f * pad - right_reserve);
    if (mode_overlay.show_mirror) {
      max_cw = std::min(max_cw, std::max(280.0f, mirror_x0 - pad - 14.0f));
    } else if (mode_overlay.show_skill_chain) {
      max_cw = std::min(max_cw, std::max(280.0f, 0.5f * vw - 156.0f - pad));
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
    const std::string full_radio = std::string("AUDIO: ") + std::string(radio_label);
    ui::TextStyle rst{};
    rst.font = ui::Font::kB;
    rst.size = 10.5f;
    rst.color = ui::rgba(220, 230, 244, 240);
    const float measured_w = ui::List::measure(full_radio, rst);
    const float rw = std::clamp(measured_w + 26.0f, 260.0f, vw * 0.56f);
    const float ry = vh - pad - audio_bar_h;
    out_ui.rect(pad, ry, pad + rw, ry + audio_bar_h, ui::rgba(14, 18, 25, 200), 5.0f);
    out_ui.rect(pad, ry, pad + 4.0f, ry + audio_bar_h, accent, 2.0f);
    out_ui.text(pad + 12.0f, ry + 7.0f, full_radio, rst);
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
    if (minimap_line && !minimap_line->is_closed_circuit()) {
      std::snprintf(pbuf, sizeof(pbuf), "POS %u/%zu  SPRINT", player_prog->position, total_cars);
    } else {
      std::snprintf(pbuf, sizeof(pbuf), "POS %u/%zu  LAP %u/3", player_prog->position, total_cars, player_prog->lap);
    }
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

  // Top-right docked mode banner (Showcase / Championship HUD: never overlaps top-left, center sky, or standings).
  auto draw_mode_banner = [&](float forced_y, float max_bw_override) -> float {
    ui::TextStyle btitle{};
    btitle.font = ui::Font::kE;
    btitle.size = mode_overlay.banner_top_right ? 11.0f : 13.0f;
    btitle.color = ui::rgba(252, 253, 255, 255);
    ui::TextStyle bdet{};
    bdet.font = ui::Font::kB;
    bdet.size = mode_overlay.banner_top_right ? 8.8f : 9.8f;
    bdet.color = ui::rgba(186, 204, 224, 242);
    const float max_bw = max_bw_override;
    while (btitle.size > 8.6f && ui::List::measure(mode_overlay.banner_title, btitle) > max_bw - 32.0f) {
      btitle.size -= 0.5f;
    }
    while (bdet.size > 7.4f && ui::List::measure(mode_overlay.banner_detail, bdet) > max_bw - 32.0f) {
      bdet.size -= 0.4f;
    }
    const std::string bt_str = fit_hud_text(mode_overlay.banner_title, btitle, max_bw - 32.0f);
    const std::string bd_str = fit_hud_text(mode_overlay.banner_detail, bdet, max_bw - 32.0f);
    const float text_w = std::max(ui::List::measure(bt_str, btitle), ui::List::measure(bd_str, bdet));
    const float bw = std::clamp(text_w + 34.0f, mode_overlay.banner_top_right ? 310.0f : 380.0f, max_bw);
    const float bh = (mode_overlay.banner_progress >= 0.0f) ? 58.0f : 46.0f;
    const float bx = mode_overlay.banner_top_right ? (vw - pad - bw) : (0.5f * (vw - bw));
    const float by = forced_y;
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
    return by + bh;
  };
  if (mode_overlay.show_banner && mode_overlay.banner_top_right) {
    const float tr_y = (player_prog && total_cars > 1) ? (pad + 54.0f) : pad;
    (void)draw_mode_banner(tr_y, std::min(430.0f, vw * 0.35f));
  }

  // FH2 Speed Trap crisp white camera-flash edge pulse (0.45s decay).
  if (mode_overlay.speed_trap_flash_alpha > 0.005f) {
    const float fa = std::clamp(mode_overlay.speed_trap_flash_alpha, 0.0f, 1.0f);
    const uint8_t veil_a = uint8_t(std::clamp(fa * fa * 64.0f, 0.0f, 255.0f));
    const uint8_t edge_a = uint8_t(std::clamp(fa * 224.0f, 0.0f, 255.0f));
    const uint8_t inner_a = uint8_t(std::clamp(fa * 116.0f, 0.0f, 255.0f));
    if (veil_a > 0) {
      out_ui.rect(0.0f, 0.0f, vw, vh, ui::rgba(255, 255, 255, veil_a), 0.0f);
    }
    const float border_w = 18.0f;
    out_ui.frame(0.0f, 0.0f, vw, vh, ui::rgba(255, 255, 255, edge_a), border_w, 0.0f);
    out_ui.frame(border_w, border_w, vw - border_w, vh - border_w, ui::rgba(255, 250, 236, inner_a), 12.0f, 0.0f);
  }

  // FH2 Top-Center Skill Chain Counter Pill (y = 14 center when no Mirror/Speed Trap overlaps,
  // or y = 92 below mirror in cockpit/hood/bumper).
  float next_toast_y = mode_overlay.show_mirror ? (mirror_y1 + 18.0f) : (pad + 64.0f);
  if (mode_overlay.show_skill_chain && mode_overlay.skill_chain_points > 0) {
    const std::string skill_tag =
        mode_overlay.skill_chain_label.empty() ? std::string("SKILL CHAIN") : mode_overlay.skill_chain_label;
    char mult_buf[24];
    std::snprintf(mult_buf, sizeof(mult_buf), "%.1f", double(std::max(1.0f, mode_overlay.skill_chain_mult)));
    const std::string counter_text = format_comma_int(int(mode_overlay.skill_chain_points)) + "  x  " + mult_buf;

    ui::TextStyle tag_st{};
    tag_st.font = ui::Font::kD;
    tag_st.size = 9.5f;
    tag_st.color = mode_overlay.skill_chain_song_active ? ui::rgba(255, 168, 224, 252)
                                                        : ui::rgba(255, 222, 128, 250);
    tag_st.align = ui::Align::kCenter;

    ui::TextStyle num_glow_st{};
    num_glow_st.font = ui::Font::kE;
    num_glow_st.size = 16.5f;
    num_glow_st.color = ui::rgba(250, 162, 22, 118);
    num_glow_st.align = ui::Align::kCenter;

    ui::TextStyle num_st = num_glow_st;
    num_st.color = ui::rgba(255, 252, 240, 255);

    const std::string top_label =
        mode_overlay.skill_chain_song_active ? (skill_tag + "  [SKILL SONG 2X]") : skill_tag;
    const float text_w = std::max(ui::List::measure(top_label, tag_st), ui::List::measure(counter_text, num_st));
    const float sw = std::clamp(text_w + 54.0f, 228.0f, std::min(360.0f, vw - 40.0f));
    const float sh = 54.0f;
    const float sx = 0.5f * (vw - sw);
    const float sy = mode_overlay.show_mirror
                         ? std::max(92.0f, mirror_y1 + 14.0f)
                         : (mode_overlay.show_speed_trap_banner ? next_toast_y : 14.0f);

    const uint32_t chain_acc = mode_overlay.skill_chain_song_active ? ui::rgba(255, 86, 178, 255)
                                                                    : ui::rgba(252, 186, 28, 255);
    out_ui.shadow(sx, sy, sx + sw, sy + sh, ui::rgba(0, 0, 0, 155), 6.0f, 12.0f);
    out_ui.rect(sx, sy, sx + sw, sy + sh, ui::rgba(14, 17, 24, 228), 6.0f);
    out_ui.frame(sx, sy, sx + sw, sy + sh, ui::rgba(252, 192, 42, 168), 1.25f, 6.0f);
    out_ui.rect(sx + 2.0f, sy, sx + sw - 2.0f, sy + 3.0f, chain_acc, 2.0f);

    out_ui.text(sx + 0.5f * sw, sy + 7.0f, top_label, tag_st);
    out_ui.text(sx + 0.5f * sw, sy + 21.5f, counter_text, num_glow_st);
    out_ui.text(sx + 0.5f * sw, sy + 20.5f, counter_text, num_st);

    // Gold combo timer bar along the bottom edge of the Skill Chain pill.
    const float bar_x0 = sx + 14.0f;
    const float bar_x1 = sx + sw - 14.0f;
    const float bar_y0 = sy + sh - 9.0f;
    const float bar_y1 = sy + sh - 4.0f;
    const float t01 = std::clamp(mode_overlay.skill_chain_timer_01, 0.0f, 1.0f);
    out_ui.rect(bar_x0, bar_y0, bar_x1, bar_y1, ui::rgba(44, 50, 64, 212), 2.0f);
    if (t01 > 0.01f) {
      out_ui.rect(bar_x0, bar_y0, bar_x0 + (bar_x1 - bar_x0) * t01, bar_y1, chain_acc, 2.0f);
    }
    next_toast_y = std::max(next_toast_y, sy + sh + 8.0f);
  }

  // Top-center mode banner (Intro / Bucket List / H2H / Car Meet / FnF / Road Trip / Rewind / Replay / Photo / Pit).
  // Stacked cleanly via next_toast_y and width-clamped away from left minimap and right HUD badges at 720p & 1440p.
  if (mode_overlay.show_banner && !mode_overlay.banner_top_right) {
    const float center_y = std::max(next_toast_y, pad + 84.0f);
    const float center_max_bw =
        std::min(720.0f, vw - 2.0f * pad - ((minimap_line && minimap_line->lap_length_m() > 10.0) ? 380.0f : 40.0f));
    const float bottom_y = draw_mode_banner(center_y, std::max(380.0f, center_max_bw));
    next_toast_y = std::max(next_toast_y, bottom_y + 8.0f);
  }

  // FH2 Top-Center Speed Trap Banner (SPEED TRAP // <speed> KM/H - NEW PERSONAL BEST, 4s).
  if (mode_overlay.show_speed_trap_banner && !mode_overlay.speed_trap_title.empty()) {
    const float a = std::clamp(mode_overlay.speed_trap_alpha, 0.0f, 1.0f);
    ui::TextStyle st_title{};
    st_title.font = ui::Font::kE;
    st_title.size = 13.0f;
    st_title.color = ui::rgba(255, 255, 255, uint8_t(a * 255.0f));
    st_title.align = ui::Align::kCenter;

    ui::TextStyle st_det{};
    st_det.font = ui::Font::kB;
    st_det.size = 9.5f;
    st_det.color = ui::rgba(255, 214, 128, uint8_t(a * 242.0f));
    st_det.align = ui::Align::kCenter;

    const float max_stw = std::min(620.0f, vw - 40.0f);
    while (st_title.size > 9.0f && ui::List::measure(mode_overlay.speed_trap_title, st_title) > max_stw - 36.0f) {
      st_title.size -= 0.5f;
    }
    const float text_w = std::max(ui::List::measure(mode_overlay.speed_trap_title, st_title),
                                  ui::List::measure(mode_overlay.speed_trap_detail, st_det));
    const float sw = std::clamp(text_w + 48.0f, 360.0f, max_stw);
    const float sh = mode_overlay.speed_trap_detail.empty() ? 34.0f : 48.0f;
    const float sx = 0.5f * (vw - sw);
    const float sy = next_toast_y;
    const uint32_t st_acc = ui::rgba(248, 162, 24, uint8_t(a * 255.0f));

    out_ui.shadow(sx, sy, sx + sw, sy + sh, ui::rgba(0, 0, 0, uint8_t(a * 145.0f)), 6.0f, 12.0f);
    out_ui.rect(sx, sy, sx + sw, sy + sh, ui::rgba(14, 18, 26, uint8_t(a * 232.0f)), 6.0f);
    out_ui.rect(sx, sy, sx + sw, sy + 3.0f, st_acc, 2.0f);
    out_ui.rect(sx, sy + sh - 3.0f, sx + sw, sy + sh, st_acc, 2.0f);
    out_ui.text(sx + 0.5f * sw, sy + 9.0f, mode_overlay.speed_trap_title, st_title);
    if (!mode_overlay.speed_trap_detail.empty()) {
      out_ui.text(sx + 0.5f * sw, sy + 27.5f, mode_overlay.speed_trap_detail, st_det);
    }
    next_toast_y = sy + sh + 8.0f;
  }

  // FH2 Bonus Board Smashed Horizon Toast (+1,000 XP - BONUS BOARD SMASHED).
  if (mode_overlay.show_board_toast && !mode_overlay.board_toast_title.empty()) {
    const float a = std::clamp(mode_overlay.board_toast_alpha, 0.0f, 1.0f);
    ui::TextStyle bt_title{};
    bt_title.font = ui::Font::kE;
    bt_title.size = 12.5f;
    bt_title.color = ui::rgba(255, 246, 214, uint8_t(a * 255.0f));
    bt_title.align = ui::Align::kCenter;

    ui::TextStyle bt_det{};
    bt_det.font = ui::Font::kB;
    bt_det.size = 9.2f;
    bt_det.color = ui::rgba(220, 232, 246, uint8_t(a * 236.0f));
    bt_det.align = ui::Align::kCenter;

    const float max_btw = std::min(540.0f, vw - 40.0f);
    const float text_w = std::max(ui::List::measure(mode_overlay.board_toast_title, bt_title),
                                  ui::List::measure(mode_overlay.board_toast_detail, bt_det));
    const float bw = std::clamp(text_w + 44.0f, 320.0f, max_btw);
    const float bh = mode_overlay.board_toast_detail.empty() ? 32.0f : 44.0f;
    const float bx = 0.5f * (vw - bw);
    const float by = next_toast_y;
    const uint32_t gold_acc = ui::rgba(250, 194, 34, uint8_t(a * 255.0f));

    out_ui.shadow(bx, by, bx + bw, by + bh, ui::rgba(0, 0, 0, uint8_t(a * 135.0f)), 6.0f, 10.0f);
    out_ui.rect(bx, by, bx + bw, by + bh, ui::rgba(16, 18, 24, uint8_t(a * 228.0f)), 6.0f);
    out_ui.rect(bx, by, bx + 5.0f, by + bh, gold_acc, 2.0f);
    out_ui.rect(bx + bw - 5.0f, by, bx + bw, by + bh, gold_acc, 2.0f);
    out_ui.text(bx + 0.5f * bw, by + 8.0f, mode_overlay.board_toast_title, bt_title);
    if (!mode_overlay.board_toast_detail.empty()) {
      out_ui.text(bx + 0.5f * bw, by + 25.0f, mode_overlay.board_toast_detail, bt_det);
    }
    next_toast_y = by + bh + 8.0f;
  }

  // FH2 Skill Chain Banked Toast (2.5 s).
  if (mode_overlay.show_skill_banked_toast && !mode_overlay.skill_banked_title.empty()) {
    const float a = std::clamp(mode_overlay.skill_banked_alpha, 0.0f, 1.0f);
    ui::TextStyle sb_title{};
    sb_title.font = ui::Font::kE;
    sb_title.size = 12.5f;
    sb_title.color = ui::rgba(255, 244, 200, uint8_t(a * 255.0f));
    sb_title.align = ui::Align::kCenter;

    ui::TextStyle sb_det{};
    sb_det.font = ui::Font::kB;
    sb_det.size = 9.0f;
    sb_det.color = ui::rgba(218, 232, 248, uint8_t(a * 238.0f));
    sb_det.align = ui::Align::kCenter;

    const float max_sbw = std::min(520.0f, vw - 40.0f);
    const float text_w = std::max(ui::List::measure(mode_overlay.skill_banked_title, sb_title),
                                  ui::List::measure(mode_overlay.skill_banked_detail, sb_det));
    const float bw = std::clamp(text_w + 46.0f, 300.0f, max_sbw);
    const float bh = mode_overlay.skill_banked_detail.empty() ? 32.0f : 44.0f;
    const float bx = 0.5f * (vw - bw);
    const float by = next_toast_y;
    const uint32_t bank_acc = ui::rgba(252, 188, 32, uint8_t(a * 255.0f));

    out_ui.shadow(bx, by, bx + bw, by + bh, ui::rgba(0, 0, 0, uint8_t(a * 140.0f)), 6.0f, 10.0f);
    out_ui.rect(bx, by, bx + bw, by + bh, ui::rgba(14, 18, 26, uint8_t(a * 232.0f)), 6.0f);
    out_ui.rect(bx, by, bx + bw, by + 3.0f, bank_acc, 2.0f);
    out_ui.rect(bx, by + bh - 3.0f, bx + bw, by + bh, bank_acc, 2.0f);
    out_ui.text(bx + 0.5f * bw, by + 8.0f, mode_overlay.skill_banked_title, sb_title);
    if (!mode_overlay.skill_banked_detail.empty()) {
      out_ui.text(bx + 0.5f * bw, by + 25.0f, mode_overlay.skill_banked_detail, sb_det);
    }
    next_toast_y = by + bh + 8.0f;
  }

  // FH2 Fast Travel Arrival Banner (FAST TRAVELED TO <HUB>).
  if (mode_overlay.show_fast_travel_banner && !mode_overlay.fast_travel_title.empty()) {
    const float a = std::clamp(mode_overlay.fast_travel_alpha, 0.0f, 1.0f);
    ui::TextStyle ft_title{};
    ft_title.font = ui::Font::kE;
    ft_title.size = 13.0f;
    ft_title.color = ui::rgba(255, 255, 255, uint8_t(a * 255.0f));
    ft_title.align = ui::Align::kCenter;

    ui::TextStyle ft_det{};
    ft_det.font = ui::Font::kD;
    ft_det.size = 9.2f;
    ft_det.color = ui::rgba(255, 208, 120, uint8_t(a * 244.0f));
    ft_det.align = ui::Align::kCenter;

    const float max_ftw = std::min(540.0f, vw - 40.0f);
    const float text_w = std::max(ui::List::measure(mode_overlay.fast_travel_title, ft_title),
                                  ui::List::measure(mode_overlay.fast_travel_detail, ft_det));
    const float bw = std::clamp(text_w + 48.0f, 320.0f, max_ftw);
    const float bh = mode_overlay.fast_travel_detail.empty() ? 34.0f : 46.0f;
    const float bx = 0.5f * (vw - bw);
    const float by = next_toast_y;
    const uint32_t ft_acc = ui::rgba(246, 152, 24, uint8_t(a * 255.0f));

    out_ui.shadow(bx, by, bx + bw, by + bh, ui::rgba(0, 0, 0, uint8_t(a * 145.0f)), 6.0f, 12.0f);
    out_ui.rect(bx, by, bx + bw, by + bh, ui::rgba(14, 18, 26, uint8_t(a * 234.0f)), 6.0f);
    out_ui.rect(bx, by, bx + 5.0f, by + bh, ft_acc, 2.0f);
    out_ui.rect(bx + bw - 5.0f, by, bx + bw, by + bh, ft_acc, 2.0f);
    out_ui.text(bx + 0.5f * bw, by + 8.5f, mode_overlay.fast_travel_title, ft_title);
    if (!mode_overlay.fast_travel_detail.empty()) {
      out_ui.text(bx + 0.5f * bw, by + 26.5f, mode_overlay.fast_travel_detail, ft_det);
    }
  }
  out_ui.scale_from(hud_start_idx, ui_scale);

  // Bottom-right Tachometer: authentic FH2 retail dial sprites (Hud/Dials/*) when available,
  // falling back to the generic DigitalGauge RTT card on non-FH2 titles or missing dial sprites.
  // Never draw the driving tachometer or assists strip in showroom mode.
  if (!mode_overlay.is_showroom) {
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
      const float aw =
          std::clamp(std::max(gw, ui::List::measure(mode_overlay.assist_badge, ast) + 24.0f), gw, vw * 0.45f);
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
    const auto fh2_detected_edition = shift::games::fh2::detect_fh2_edition(vfs);
    std::printf("[FH2] edition: %s\n",
                fh2_detected_edition == shift::games::fh2::Fh2EditionKind::kFastAndFurious
                    ? "Fast & Furious (4D530AB5)"
                    : "Base Southern Europe (4D530AA4)");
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
  std::string current_hub_name = cfg.hub_name;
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

  // 1b. Load real disc .str localization tables (Media/StringTables/<LANG>.zip + loose Disc 2 overlays; FM3-37, FH2-33, FH2-34, UI-11).
  shift::catalog::StringTableResolver loc;
  const std::string req_lang = cfg.language.empty() ? std::string("EN") : cfg.language;
  const std::string canonical_lang = shift::catalog::StringTableResolver::canonical_locale_code(req_lang);
  if (!is_third_party) {
    (void)loc.load_from_vfs(vfs, req_lang);
    std::printf("[%s] locale: requested=%s canonical=%s tables=%zu entries=%zu\n", badge.c_str(), req_lang.c_str(),
                canonical_lang.c_str(), loc.table_count(), loc.entry_count());
    ui::set_text_lookup([&loc](const std::string& ref) -> std::string {
      if (auto resolved = loc.resolve(ref)) return *resolved;
      return ref;
    });
  }
  auto resolve_localized_text = [&](std::string_view raw, std::string_view fallback) -> std::string {
    if (auto resolved = loc.resolve(raw)) return *resolved;
    if (!raw.empty() && !shift::catalog::StringTableResolver::is_unresolved_key(raw)) {
      return std::string(raw);
    }
    return std::string(fallback);
  };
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
  auto resolve_track_label = [&](std::string_view media_stem, std::string_view fallback) -> std::string {
    if (catalog && loc.table_count() > 0) {
      const std::string slo = lower_ascii(media_stem);
      for (const auto& t : catalog->tracks()) {
        if (lower_ascii(t.media_name) == slo || lower_ascii(t.short_name) == slo) {
          return loc.resolve_track_or_event_name(t.display_name, fallback);
        }
      }
    }
    if (auto resolved = loc.resolve(media_stem)) return *resolved;
    return std::string(fallback);
  };

  // 2. Open polymorphic IWorldBackend (DemoArcade procedural oval, FH2 Anthem/Showroom, or FM3 Circuit/Showroom).
  std::unique_ptr<world::IWorldBackend> backend;
  race::MlpCircuitData mlp;
  std::unique_ptr<race::MlpRacingLineProvider> mlp_provider;
  std::unique_ptr<race::OwtRacingLineProvider> owt_provider;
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

  // Resolve case-insensitive disc media/world directories when game_root is an extracted folder.
  fs::path media_dir;
  fs::path world_dir;
  if (!is_third_party && !game_root.empty()) {
    std::error_code ec;
    if (fs::is_directory(game_root, ec)) {
      media_dir = resolve_ci_dir(game_root, "media");
      if (media_dir.empty() && lower_ascii(game_root.filename().string()) == "media") {
        media_dir = game_root;
      }
      if (!media_dir.empty()) {
        const fs::path tracks_dir = resolve_ci_dir(media_dir, "tracks");
        if (!tracks_dir.empty()) {
          if (is_fh2) {
            world_dir = resolve_ci_dir(tracks_dir, "anthem");
          } else if (game_id == "fh1") {
            world_dir = resolve_ci_dir(tracks_dir, "colorado");
          } else if (!backend->manifest().world_name.empty()) {
            world_dir = resolve_ci_dir(tracks_dir, backend->manifest().world_name);
          }
        }
      }
    }
    if (world_dir.empty() && !cfg.world_dir.empty() && fs::is_directory(cfg.world_dir, ec)) {
      world_dir = cfg.world_dir;
    }
  }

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
  if (!cfg.tod_preset.empty() && !cfg.hour_explicit) {
    switch (tod_preset) {
      case world::IblTodPreset::kMorning: tod_clock.set_hour(8.0); break;
      case world::IblTodPreset::kNoon: tod_clock.set_hour(13.0); break;
      case world::IblTodPreset::kAfternoon: tod_clock.set_hour(15.5); break;
      case world::IblTodPreset::kDusk: tod_clock.set_hour(18.7); break;
      case world::IblTodPreset::kNight: tod_clock.set_hour(22.5); break;
    }
    if (has_tod) {
      tod_state = tod_system.evaluate(tod_clock);
    }
  }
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
    std::string room_cam_seq = cfg.cam_seq;
    if (room_cam_seq.empty() && is_fh2) {
      const std::string room_lo = lower_ascii(showroom_room);
      if (room_lo == "uiworkshop") room_cam_seq = "WorkshopCams.xml";
      else if (room_lo == "uipaintshop") room_cam_seq = "HomeSpaceCams";
    }
    (void)showroom_cam.load_from_vfs(vfs, game_id, room_cam_seq, cfg.cam_preset);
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
  if (showroom_mode) {
    const std::string room_lo = lower_ascii(showroom_room);
    const bool is_indoor_showroom = (room_lo == "uiautoshow" || room_lo == "uiworkshop" ||
                                     room_lo == "uipaintshop" || room_lo == "uiwhite" ||
                                     room_lo == "uilivery" || room_lo == "uiupgrades");
    if (is_indoor_showroom) {
      gpu_host.set_showroom_interior(true);
    }
  }
  if (renderer.post() && ((has_tod && has_fh2_lut) || (!has_tod && has_track_lut))) {
    gpu_host.set_external_post_lut_active(true);
  }
  if (has_tod) {
    gpu_host.set_moon_phase(tod_clock.moon_phase());
  }
  if (is_fh2 && !showroom_mode) {
    std::vector<uint8_t> day_dds, night_dds;
    std::vector<uint8_t> day_lut, night_lut;
    if (vfs.read_file("Media/Tracks/Anthem/ColorGradingLookup.dds", day_dds, nullptr) ||
        vfs.read_file("media/tracks/anthem/colorgradinglookup.dds", day_dds, nullptr)) {
      if (!world::parse_dds_3d_lut_rgba16(day_dds, day_lut)) day_lut.clear();
    }
    if (vfs.read_file("Media/Tracks/Anthem/ColorGradingLookup_Night.dds", night_dds, nullptr) ||
        vfs.read_file("media/tracks/anthem/colorgradinglookup_night.dds", night_dds, nullptr)) {
      if (!world::parse_dds_3d_lut_rgba16(night_dds, night_lut)) night_lut.clear();
    }
    if (!day_lut.empty() || !night_lut.empty()) {
      gpu_host.set_disc_color_luts(day_lut, night_lut);
      std::printf("[FH2] disc-lut: day=%d night=%d\n", day_lut.empty() ? 0 : 1, night_lut.empty() ? 0 : 1);
    }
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

  const std::string mode_lo = lower_ascii(cfg.game_mode);
  std::string requested_car = cfg.car;
  if (is_fh2 && requested_car.empty()) {
    if (mode_lo == "intro") {
      for (const char* cover_cand : {"LAM_Huracan_15", "LAM_Huracan_14"}) {
        if (vfs.exists("media/cars/" + lower_ascii(cover_cand) + ".zip")) {
          requested_car = cover_cand;
          break;
        }
      }
    } else if (mode_lo == "fnf") {
      for (const char* fnf_cand : {"DOD_ChargerRT_70_FnF", "TOY_Supra_98_FnF", "NIS_GTR_12_FnF",
                                   "PLY_RoadRunner_70_FnF", "LAM_Huracan_15", "LAM_Huracan_14"}) {
        if (vfs.exists("media/cars/" + lower_ascii(fnf_cand) + ".zip")) {
          requested_car = fnf_cand;
          break;
        }
      }
    }
  }

  LoadedCarStats car_stats{};
  size_t player_asset_idx = 0;
  if (is_third_party) {
    std::string chosen_car = requested_car.empty() ? default_car : requested_car;
    if (const auto* found = catalog->find_car_by_media(chosen_car)) {
      chosen_car = found->media_name;
    }
    const std::array<float, 3> init_proc_paint =
        resolve_oem_paint_for_car(catalog.get(), chosen_car, mat_profile.default_hero_paint);
    if (!gpu_host.upload_procedural_car(chosen_car, init_proc_paint, car_stats, player_asset_idx, err)) {
      std::fprintf(stderr, "carview(%s): procedural car GPU upload failed: %s\n", game_id.c_str(), err.c_str());
      return 1;
    }
  } else {
    if (!gpu_host.load_and_upload_car(vfs, *catalog, requested_car, default_car, mat_profile, car_stats,
                                      player_asset_idx, err, /*prefer_slod=*/autovista_active)) {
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
  std::array<float, 3> livery_base_paint =
      resolve_oem_paint_for_car(catalog.get(), car_stats.media_name, mat_profile.default_hero_paint);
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

  // Wire FH2's real retail Media/UI.zip + Media/ui/Textures.zip + Media/StringTables/ into
  // carview's SceneDraw / SceneScreen / SceneTimeline / HudScreen retail Anark UI4 runtime.
  std::shared_ptr<Fh2RetailUiBridge> fh2_retail_ui;
  if (is_fh2) {
    fh2_retail_ui = install_fh2_retail_ui_vfs(vfs, loc);
  }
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
  bool ai_count_explicit = false;
  for (const auto& a : cfg.args) {
    if (a == "--ai-count") {
      ai_count_explicit = true;
      break;
    }
  }
  int effective_ai_count = std::clamp(cfg.ai_count, 0, 15);
  if (is_fh2 && !showroom_mode && mode_lo == "championship" && !ai_count_explicit) {
    effective_ai_count = 7;  // Default 8-car Championship grid (player + 7 distinct multi-model AI rivals)
  }
  size_t total_cars = showroom_mode ? 1u : (1u + size_t(effective_ai_count));
  std::vector<size_t> car_asset_indices(total_cars, player_asset_idx);
  std::vector<std::string> car_media_names(total_cars, car_stats.media_name);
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
    std::vector<std::string> rival_media_names;
    rival_assets.reserve(max_rivals);
    rival_media_names.reserve(max_rivals);
    for (const auto& cname : rival_candidates) {
      if (rival_assets.size() >= max_rivals) break;
      LoadedCarStats rival_stats{};
      size_t rival_idx = player_asset_idx;
      std::string rival_err;
      const size_t paint_slot = rival_assets.size() + 1u;
      const std::array<float, 3> rival_paint =
          resolve_oem_paint_for_car(catalog.get(), cname, kGridPaints[paint_slot % kGridPaints.size()]);
      const bool ok = is_third_party
                          ? gpu_host.upload_procedural_car(cname, rival_paint, rival_stats, rival_idx, rival_err)
                          : gpu_host.load_and_upload_car(vfs, *catalog, cname, default_car, mat_profile, rival_stats,
                                                         rival_idx, rival_err);
      if (!ok || rival_idx == player_asset_idx) continue;
      if (std::find(rival_assets.begin(), rival_assets.end(), rival_idx) != rival_assets.end()) continue;
      rival_assets.push_back(rival_idx);
      rival_media_names.push_back(rival_stats.media_name.empty() ? cname : rival_stats.media_name);
    }
    for (size_t i = 1; i < total_cars; ++i) {
      if (!rival_assets.empty()) {
        const size_t slot = (i - 1u) % rival_assets.size();
        car_asset_indices[i] = rival_assets[slot];
        car_media_names[i] = rival_media_names[slot];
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

  WaveDVehicleBuildDetails player_build_det{};
  drive::CarParams base_params = build_vehicle_params_from_catalog_detailed(
      catalog.get(), vfs, car_stats.media_name, nullptr, nullptr, handling_policy.substep_hz, badge, &player_build_det);
  double player_offroad_power = player_build_det.offroad_power;
  double player_offroad_front_grip = player_build_det.offroad_front_grip;
  double player_offroad_rear_grip = player_build_det.offroad_rear_grip;
  drive::CarParams player_stock_params = base_params;
  sync_tuning_defaults_from_car_params(player_stock_params, tuning);
  if (is_fh2 || is_fm3 || is_fm4) {
    drive::apply_motorsport_tuning_to_params(tuning, base_params);
  }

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
    configure_race_director_checkpoints(director, *racing_line, /*is_cross_country=*/false);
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
  std::vector<std::array<float, 3>> car_half_extents(total_cars, player_build_det.half_extents);
  std::vector<double> car_offroad_front_grip(total_cars, 1.0);
  std::vector<double> car_offroad_rear_grip(total_cars, 1.0);
  std::vector<double> car_offroad_power(total_cars, 1.0);
  std::vector<drive::Vehicle::DamageMods> car_sim_damage(total_cars);
  std::vector<drive::ConsumablesState> consumables(total_cars);
  std::vector<drive::PitStopController> pit_ctrls(total_cars);
  std::vector<std::unique_ptr<race::UnifiedSplineAiBrain>> brains;
  std::vector<std::array<float, 3>> car_paints(total_cars);
  std::vector<VehicleVisualEffectsState> field_fx(total_cars);

  // Load real Media/Physics/surfaceTypes.xml or FH2 off-road surface physics table (FM3-14, FH2-16).
  drive::SurfacePhysicsTable surface_table =
      is_fh2 ? drive::SurfacePhysicsTable::make_fh2_offroad_defaults() : drive::SurfacePhysicsTable::make_fm3_defaults();
  if (is_fm3 || is_fm4 || is_fh2) {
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
  float player_offroad_intensity = 0.0f;
  uint8_t player_audio_surface = 0u;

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
    drive::CarParams veh_params = base_params;
    if (i == 0) {
      car_paints[i] = has_livery_base_paint
                          ? livery_base_paint
                          : resolve_oem_paint_for_car(catalog.get(), car_stats.media_name,
                                                      mat_profile.default_hero_paint);
      car_half_extents[i] = player_build_det.half_extents;
      car_offroad_front_grip[i] = player_offroad_front_grip;
      car_offroad_rear_grip[i] = player_offroad_rear_grip;
      car_offroad_power[i] = player_offroad_power;
    } else {
      car_paints[i] = resolve_oem_paint_for_car(catalog.get(), car_media_names[i],
                                                kGridPaints[i % kGridPaints.size()]);
      WaveDVehicleBuildDetails rdet{};
      veh_params = build_vehicle_params_from_catalog_detailed(catalog.get(), vfs, car_media_names[i], nullptr, nullptr,
                                                              handling_policy.substep_hz, badge, &rdet);
      car_half_extents[i] = rdet.half_extents;
      car_offroad_front_grip[i] = rdet.offroad_front_grip;
      car_offroad_rear_grip[i] = rdet.offroad_rear_grip;
      car_offroad_power[i] = rdet.offroad_power;
    }
    double gy = grid[i].y;
    double hit_y = 0.0;
    if (backend->collision().sample_height(grid[i].x, grid[i].z, hit_y)) gy = hit_y;

    auto veh = std::make_unique<drive::Vehicle>(veh_params);
    veh->reset(drive::Vec3{grid[i].x, gy + 0.18, grid[i].z}, grid[i].heading_rad);
    veh->settle_on_ground(*ground);
    if (showroom_mode && i == 0) {
      const drive::Vec3 sp_settled = veh->position();
      showroom_cam.set_anchor(float(sp_settled.x), float(gy), float(sp_settled.z));
      std::printf("[%s] showroom: room=%s car=%s paint=(%.2f,%.2f,%.2f)\n", badge.c_str(), showroom_room.c_str(),
                  car_stats.media_name.c_str(), car_paints[0][0], car_paints[0][1], car_paints[0][2]);
    }
    drive::init_consumables(consumables[i], veh_params, tuning, 55.0);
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
      brain->configure_for_vehicle(vehicles[i]->params());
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
  if (!media_dir.empty()) {
    std::string vfx_err;
    if (!vfx_lib.load(media_dir, world_dir, &vfx_err) && !vfx_err.empty()) {
      std::fprintf(stderr, "[%s] vfx-lib load warning: %s\n", badge.c_str(), vfx_err.c_str());
    }
  }
  populate_procedural_vfx_library(vfx_lib);
  world::ParticleSystem particle_sys;
  particle_sys.set_library(&vfx_lib);
  if (vfx_lib.xds_count() > 0) {
    std::string atlas_err;
    if (gpu_host.init_particle_atlas(&vfx_lib, atlas_err)) {
      std::printf("[%s] vfx-atlas: effects=%zu xds=%zu emitters=%zu smash_fx=%zu\n", badge.c_str(),
                  vfx_lib.effects().size(), vfx_lib.xds_count(), vfx_lib.world_emitters().size(),
                  vfx_lib.smashable_effects().size());
    } else if (!atlas_err.empty()) {
      std::fprintf(stderr, "[%s] vfx-atlas init warning: %s\n", badge.c_str(), atlas_err.c_str());
    }
  }
  world::SkidMarkSystem skid_sys;

  // Real SmashableWorld (CollObjs.xml, PhysicsDefinitions.bin, SmashableEffects.xml, smashableslookup.bin).
  world::SmashableWorld smash_world;
  bool smash_world_loaded = false;
  if ((is_fh2 || game_id == "fh1") && !showroom_mode && !media_dir.empty() && !world_dir.empty()) {
    std::string smash_err;
    smash_world.set_active_route(0);
    if (smash_world.load(media_dir, world_dir, &smash_err)) {
      smash_world_loaded = true;
      std::printf("[%s] smashables: defs=%zu placed=%zu unique=%zu barriers=%zu debris_models=%zu\n", badge.c_str(),
                  smash_world.definitions().definitions.size(), smash_world.placed_prop_count(),
                  smash_world.unique_prop_count(), smash_world.solid_barrier_count(),
                  smash_world.loaded_debris_model_count());
    } else if (!smash_err.empty()) {
      std::fprintf(stderr, "[%s] smashables load warning: %s\n", badge.c_str(), smash_err.c_str());
    }
  }

  // Real AnimatedWorldSystem (Spectators.zip 2048x2048 crowds + animatedobjects.zip).
  world::AnimatedWorldSystem anim_world;
  struct ClearAnimGroundGuard {
    ~ClearAnimGroundGuard() { world::AnimatedWorldSystem::clear_last_ground(nullptr); }
  } clear_anim_ground_guard;
  bool anim_world_loaded = false;
  bool spectator_atlas_ready = false;
  if (!showroom_mode && !media_dir.empty()) {
    std::string anim_err;
    const world::TrackPostConfig anim_post_cfg = has_tod ? tod_system.post_config : world::TrackPostConfig{};
    if (anim_world.init(media_dir, anim_post_cfg, &anim_err, world_dir)) {
      anim_world_loaded = true;
      if (anim_world.catalog().has_3d_spectators() && !anim_world.catalog().atlas_rgba.empty()) {
        std::string spec_err;
        spectator_atlas_ready = gpu_host.init_spectator_atlas(anim_world.catalog(), spec_err);
        if (!spectator_atlas_ready && !spec_err.empty()) {
          std::fprintf(stderr, "[%s] spectator-atlas init warning: %s\n", badge.c_str(), spec_err.c_str());
        }
      }
      std::printf("[%s] world-anim: spec_assets=%zu sit_assets=%zu anim_clips=%zu pgeos=%zu crowds=%zu atlas=%d\n",
                  badge.c_str(), anim_world.catalog().assets.size(), anim_world.catalog().sit_assets.size(),
                  anim_world.catalog().anim_clips.size(), anim_world.catalog().pgeo_objects.size(),
                  anim_world.crowds().size(), spectator_atlas_ready ? 1 : 0);
    }
  }

  double vfx_time = 0.0;
  std::array<double, 8> prev_vfx_throttle{};
  std::array<int, 8> prev_vfx_gear{1, 1, 1, 1, 1, 1, 1, 1};
  std::array<float, 8> vfx_backfire_cd{};
  float player_wall_spark_cd = 0.0f;
  std::vector<world::SmashEvent> smash_events;
  std::vector<uint8_t> prev_board_smashed;
  std::vector<size_t> traffic_asset_indices;
  std::vector<size_t> drivatar_asset_indices;
  std::vector<std::string> traffic_asset_media;
  std::vector<std::string> drivatar_asset_media;
  Fh2RoadAiSystem fh2_road_ai;
  std::vector<Fh2SpeedTrapInstance> fh2_speed_traps;
  std::vector<BoardDebrisParticle> board_debris;
  uint64_t debris_rng_state = 0x534D415348424F44ULL;
  float speed_trap_flash_timer = 0.0f;
  float speed_trap_banner_timer = 0.0f;
  double speed_trap_banner_kmh = 0.0;
  bool speed_trap_banner_pb = true;
  bool speed_trap_banner_is_zone = false;
  std::string speed_trap_banner_name;
  float board_toast_timer = 0.0f;
  std::string board_toast_title;
  std::string board_toast_detail;
  Fh2SkillChainTracker fh2_skill_chain;
  float fast_travel_banner_timer = 0.0f;
  std::string fast_travel_banner_title;
  std::string fast_travel_banner_detail;
  float radio_toast_timer = 0.0f;
  std::string last_radio_label;
  std::string radio_toast_station;
  std::string radio_toast_track;
  double prev_player_rpm = 0.0;
  bool have_prev_player_rpm = false;
  double player_rpm_rate = 0.0;
  uint32_t prev_player_lap = 1u;
  double prev_player_lap_s = 0.0;
  double player_last_lap_s = 0.0;
  bool controls_return_to_shell = false;

  // Title-scoped career, showcase & race mode sessions (FH2 Open-World/Showcases, FM3 Motorsport, FM4 World Tour/Rivals).
  std::unique_ptr<shift::games::fh2::Fh2OpenWorldSession> fh2_session;
  std::unique_ptr<shift::games::fm3::Fm3MotorsportSession> fm3_session;
  std::unique_ptr<shift::games::fm4::Fm4CareerSession> fm4_career;
  fs::path fm4_save_path;
  shift::games::fh2::Fh2ShowcaseDirector showcase_dir;
  std::set<int> fh2_completed_showcases;
  auto sync_showcase_pgeo_model = [&](std::string_view hint = {}) {
    if (!is_fh2 || showroom_mode) return;
    if (!showcase_dir.active()) {
      gpu_host.clear_showcase_pgeo_model();
      return;
    }
    const auto* ev = showcase_dir.active_event();
    const std::string slug = ev ? lower_ascii(ev->slug) : lower_ascii(hint);
    const std::string title = ev ? lower_ascii(ev->title) : std::string();
    const std::string rival = ev ? lower_ascii(ev->rival_vehicle) : std::string();
    const std::string h = lower_ascii(hint);
    auto has_kw = [&](std::string_view needle) {
      return slug.find(needle) != std::string::npos || title.find(needle) != std::string::npos ||
             rival.find(needle) != std::string::npos || h.find(needle) != std::string::npos;
    };
    std::vector<std::string> candidates;
    auto push_unique = [&](std::string_view stem) {
      if (stem.empty()) return;
      const std::string lo = lower_ascii(stem);
      for (const auto& existing : candidates) {
        if (lower_ascii(existing) == lo) return;
      }
      candidates.emplace_back(stem);
    };
    if (ev && !ev->pgeo_stem.empty()) {
      push_unique(ev->pgeo_stem);
    }
    if (has_kw("train") || has_kw("scotsman")) {
      for (const char* s : {"Anim_WBTrain", "CutScene_VintageTrain", "Red_Arrows"}) push_unique(s);
    } else if (has_kw("heli") || has_kw("chopper")) {
      for (const char* s : {"ANIM_Attack_Helicopter_Showcase", "ANIM_Showcase_Event_Helicopter_Race", "Red_Arrows"})
        push_unique(s);
    } else if (has_kw("cargo") || has_kw("c-130") || has_kw("c130") || has_kw("plane")) {
      for (const char* s :
           {"Anim_Cargo_Plane_Showcase", "ANIM_Exhib_PlaneFlyover_001", "ANIM_Showcase_Event_P51_Mustang_2", "Red_Arrows"})
        push_unique(s);
    } else if (has_kw("crop") || has_kw("duster") || has_kw("biplane")) {
      for (const char* s : {"ANIM_Crop_Duster_Showcase", "ANIM_Showcase_Event_Biplane_Race", "Red_Arrows"})
        push_unique(s);
    } else if (has_kw("balloon") || has_kw("airship") || has_kw("blimp") || has_kw("dirigible")) {
      for (const char* s : {"ANIM_Showcase_Event_Balloon_Race", "VEH_SC_AIRCRAFT_HotAirBalloon_A", "Red_Arrows"})
        push_unique(s);
    } else if (has_kw("boat") || has_kw("coastal")) {
      for (const char* s : {"ANIM_Attack_Helicopter_Showcase", "Red_Arrows"}) push_unique(s);
    } else {
      for (const char* s : {"Red_Arrows", "ANIM_Showcase_Event_P51_Mustang_2"}) push_unique(s);
    }
    std::string last_err;
    for (const auto& stem : candidates) {
      std::string sc_err;
      if (gpu_host.load_showcase_pgeo_model(vfs, stem, sc_err)) {
        std::printf("[FH2] showcase-pgeo: loaded '%s' for showcase '%s'\n", stem.c_str(),
                    ev ? ev->slug.c_str() : std::string(hint).c_str());
        return;
      }
      if (!sc_err.empty()) last_err = stem + ": " + sc_err;
    }
    if (!last_err.empty()) {
      std::fprintf(stderr, "[FH2] showcase-pgeo: all candidates failed (%s)\n", last_err.c_str());
    }
    gpu_host.clear_showcase_pgeo_model();
  };
  std::array<float, 3> festival_anchor{0.0f, 0.0f, 0.0f};
  float festival_anchor_heading = 0.0f;
  bool has_festival_anchor = false;
  bool fh2_map_waypoint_active = false;
  std::array<double, 3> fh2_map_waypoint_pos{0.0, 0.0, 0.0};

  // FH2 Wave 3 Live Playable Mode States (Opening Sequence, Championship, Bucket List, H2H, Car Meet, Barn Finds, FnF).
  bool fh2_intro_active = false;
  bool fh2_intro_picker_opened = false;
  double fh2_intro_driven_m = 0.0;
  drive::Vec3 fh2_intro_last_pos{};
  bool fh2_intro_has_last_pos = false;
  bool fh2_champ_stage_awarded = false;
  bool fh2_champ_next_stage_ready = false;
  int fh2_champ_last_completed_stage = 0;
  bool fh2_bl_was_active = false;
  int fh2_bl_active_id = 0;
  double fh2_bl_peak_kmh = 0.0;
  size_t prev_car_challenges_completed = 0u;
  std::vector<shift::games::fh2::Fh2BarnState> prev_barn_states;
  Fh2HeadToHeadDuel fh2_h2h;
  size_t fh2_h2h_rival_asset_idx = 0;
  std::array<float, 3> fh2_h2h_rival_paint{0.92f, 0.14f, 0.62f};
  std::array<float, 3> fh2_h2h_rival_extents{0.95f, 0.68f, 2.25f};
  drive::Vehicle::DamageMods fh2_h2h_rival_sim_damage{};
  struct Fh2LiveShowdownState {
    bool active = false;
    size_t opponent_idx = 0;
    std::string opponent_name;
    std::array<double, 3> start_pos{};
    std::array<double, 3> finish_pos{};
    float finish_heading_rad = 0.0f;
    double distance_m = 804.67;
    double elapsed_s = 0.0;
  } fh2_showdown;
  struct Fh2CarMeetShowcaseCar {
    drive::Vec3 position{};
    drive::Quat orientation{};
    size_t asset_index = 0;
    std::array<float, 3> paint{0.85f, 0.14f, 0.14f};
  };
  std::vector<Fh2CarMeetShowcaseCar> fh2_car_meet_cars;
  bool fh2_car_meet_active = false;
  bool fh2_fnf_active = false;
  int fh2_fnf_event_idx = 0;
  bool fh2_fnf_has_finish = false;
  std::array<double, 3> fh2_fnf_finish_pos{};

  auto populate_fh2_speed_traps = [&]() {
    fh2_speed_traps.clear();
    if (!is_fh2 || showroom_mode || !fh2_session) return;
    const traffic::Roads* roads_ptr =
        fh2_session->navigation().ready() ? &fh2_session->navigation().roads() : nullptr;
    const auto* st = fh2_session->collectibles().speed_tracker();

    for (const auto& t : fh2_session->catalog().speed_activities.traps) {
      Fh2SpeedTrapInstance inst{};
      inst.id = t.id;
      inst.name = t.display_name.empty() ? "SPEED TRAP" : t.display_name;
      inst.road_center = t.gate.center;
      double gdx = t.gate.right[0] - t.gate.left[0];
      double gdz = t.gate.right[2] - t.gate.left[2];
      double glen = std::hypot(gdx, gdz);
      double fx = 0.0, fz = 1.0;
      double rx = 1.0, rz = 0.0;
      if (glen > 0.5) {
        rx = gdx / glen;
        rz = gdz / glen;
        fx = -rz;
        fz = rx;
      } else if (roads_ptr && !roads_ptr->roads().empty()) {
        const auto hit = roads_ptr->nearest(t.gate.center[0], t.gate.center[2], false, 80.0);
        if (hit.road >= 0) {
          std::array<double, 2> tan{0.0, 1.0};
          (void)roads_ptr->point_at(hit.road, hit.s, nullptr, &tan);
          fx = tan[0];
          fz = tan[1];
          const auto rgt = traffic::right_of(fx, fz);
          rx = rgt[0];
          rz = rgt[1];
        }
      }
      const double gx = inst.road_center[0] + rx * 5.5;
      const double gz = inst.road_center[2] + rz * 5.5;
      double gy = inst.road_center[1];
      (void)backend->collision().sample_height(gx, gz, gy);
      inst.gantry_pos = {float(gx), float(gy), float(gz)};
      inst.yaw_rad = float(std::atan2(fx, fz));
      if (st) {
        const double best_mph = st->best_trap_mph(t.id);
        if (best_mph > 0.0) {
          inst.triggered = true;
          inst.best_kmh = best_mph * 1.609344;
        }
      }
      fh2_speed_traps.push_back(std::move(inst));
    }
  };

  auto sync_fh2_ocean_and_post_zone = [&](bool log_startup) {
    if (!is_fh2 || showroom_mode || vehicles.empty()) {
      gpu_host.set_regional_grading(RegionalGradingParams{});
      gpu_host.set_ocean_plane(false, -100.0f);
      return;
    }
    const drive::Vec3 ppos = vehicles[0]->position();
    const world::WorldPostGradingSample pz = backend->sample_post_zone(ppos.x, ppos.z);
    RegionalGradingParams rg{};
    rg.active = pz.matched;
    rg.tint_rgb = pz.tint_rgb;
    rg.fog_rgb = pz.fog_rgb;
    rg.fog_density = pz.fog_density;
    rg.warmth = pz.warmth;
    rg.saturation = pz.saturation;
    gpu_host.set_regional_grading(rg);

    // Calibrate the Mediterranean Sea cleanly near -0.6 m (safely below Nice Promenade des Anglais y≈4m,
    // Castelletto cliffs y≈15m, and Saint-Martin coastal hubs while staying clearly visible across the horizon).
    double player_gy = ppos.y;
    (void)backend->collision().sample_height(ppos.x, ppos.z, player_gy);
    double min_road_y = player_gy;
    for (const auto& t : fh2_road_ai.traffic()) {
      if (t.active) min_road_y = std::min(min_road_y, t.position.y);
    }
    for (const auto& dr : fh2_road_ai.drivatars()) {
      if (dr.active) min_road_y = std::min(min_road_y, dr.position.y);
    }
    const float sea_level_y = std::min(-0.6f, float(min_road_y) - 2.4f);
    gpu_host.set_ocean_plane(true, sea_level_y, {0.04f, 0.24f, 0.42f});

    if (log_startup) {
      std::printf("[FH2] post-zones: loaded=%zu active=%s\n", backend->post_zone_count(),
                  (pz.matched && !pz.zone_name.empty()) ? pz.zone_name.c_str() : "default");
      std::printf("[FH2] ocean-plane: enabled sea_level_y=%.2fm (player_ground_y=%.2fm)\n", sea_level_y,
                  float(player_gy));
    }
  };

  auto spawn_board_splinter_burst = [&](const std::array<float, 3>& origin, const std::array<float, 3>& impact_vel,
                                        float ground_y) {
    spawn_board_splinter_burst_impl(board_debris, debris_rng_state, origin, impact_vel, ground_y);
  };

  const fs::path base_state_root = cfg.resolved_state_paths.root.has_parent_path()
                                       ? cfg.resolved_state_paths.root.parent_path().parent_path()
                                       : cfg.resolved_state_paths.root;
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
            // Skip road nodes underneath an overpass/plaza deck where the topmost surface is far above n0.y.
            if (std::fabs(double(n0.y)) > 0.01 && std::fabs(gy - double(n0.y)) > 4.0) continue;
            const double sdx = double(n1.x - n0.x);
            const double sdz = double(n1.z - n0.z);
            if (sdx * sdx + sdz * sdz < 4.0) continue;
            // Confirm flat 4-wheel open-sky ground continuity around this road node.
            bool flat_road_node = true;
            static constexpr std::array<std::array<double, 2>, 4> kRoadFootprint{{
                {-1.2, -1.2}, {1.2, -1.2}, {-1.2, 1.2}, {1.2, 1.2},
            }};
            for (const auto& off : kRoadFootprint) {
              double wy = 0.0;
              if (!backend->collision().sample_height(double(n0.x) + off[0], double(n0.z) + off[1], wy) ||
                  std::fabs(wy - gy) > 0.85) {
                flat_road_node = false;
                break;
              }
            }
            if (!flat_road_node) continue;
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

      prev_board_smashed = fh2_session->collectibles().board_smashed_flags();
      prev_barn_states.clear();
      for (const auto& bs : fh2_session->collectibles().barn_states()) {
        prev_barn_states.push_back(bs.state);
      }
      if (!car_stats.media_name.empty()) {
        (void)fh2_session->car_challenges().select_car_by_media(car_stats.media_name);
      }
      prev_car_challenges_completed = fh2_session->car_challenges().total_completed();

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
        sync_showcase_pgeo_model(sc_target);
        std::printf("[FH2] showcase: started '%s' (vfs_recordings=%zu real_rec=%d pgeo=%d)\n",
                    showcase_dir.hud_banner().c_str(), sc_recs, showcase_dir.using_real_recording() ? 1 : 0,
                    gpu_host.has_showcase_pgeo_model() ? 1 : 0);
      }
      const auto hs = fh2_session->hud_summary();
      std::printf("[%s] career: hub=%s hubs=%d/%d boards=%d/%d barns=%d/%d cr=%lld xp=%d\n", badge.c_str(),
                  hs.active_hub_name.c_str(), hs.hubs_visited, hs.total_hubs, hs.bonus_boards_smashed,
                  hs.bonus_boards_total, hs.barns_collected, hs.barns_total, static_cast<long long>(hs.credits),
                  hs.driver_xp);
    } else {
      fh2_session.reset();
    }

    // Load up to 5 distinct real .carbin traffic/road cars + 5 distinct real .carbin Drivatar sports/supercars.
    if (!swappable_cars.empty()) {
      const std::string player_lo = lower_ascii(car_stats.media_name);
      auto is_supercar_media = [](const std::string& lo) {
        return lo.rfind("fer_", 0) == 0 || lo.rfind("lam_", 0) == 0 || lo.rfind("mcl_", 0) == 0 ||
               lo.rfind("por_", 0) == 0 || lo.rfind("ast_", 0) == 0 || lo.rfind("bug_", 0) == 0 ||
               lo.rfind("pag_", 0) == 0 || lo.rfind("koe_", 0) == 0 || lo.rfind("mas_", 0) == 0 ||
               lo.rfind("jag_", 0) == 0 || lo.find("r8") != std::string::npos ||
               lo.find("gtr") != std::string::npos || lo.find("corvette") != std::string::npos ||
               lo.find("viper") != std::string::npos || lo.find("sls") != std::string::npos ||
               lo.find("amg") != std::string::npos || lo.find("4c") != std::string::npos ||
               lo.find("m4") != std::string::npos || lo.find("m3") != std::string::npos;
      };
      auto is_road_traffic_media = [](const std::string& lo) {
        return lo.rfind("vw_", 0) == 0 || lo.rfind("fia_", 0) == 0 || lo.rfind("ren_", 0) == 0 ||
               lo.rfind("peu_", 0) == 0 || lo.rfind("cit_", 0) == 0 || lo.rfind("ope_", 0) == 0 ||
               lo.rfind("min_", 0) == 0 || lo.rfind("for_", 0) == 0 || lo.rfind("vol_", 0) == 0 ||
               lo.rfind("hon_", 0) == 0 || lo.rfind("toy_", 0) == 0 || lo.rfind("maz_", 0) == 0 ||
               lo.rfind("sub_", 0) == 0 || lo.rfind("jee_", 0) == 0 || lo.rfind("lan_", 0) == 0 ||
               lo.rfind("alf_", 0) == 0 || lo.rfind("aud_", 0) == 0 || lo.rfind("bmw_", 0) == 0 ||
               lo.rfind("mer_", 0) == 0;
      };

      std::vector<std::string> road_cands;
      std::vector<std::string> sport_cands;
      std::vector<std::string> general_cands;
      for (const auto& cname : swappable_cars) {
        const std::string lo = lower_ascii(cname);
        if (lo.empty() || lo == "null" || lo == player_lo) continue;
        const auto* cc = catalog->find_car_by_media(cname);
        if (is_supercar_media(lo) || (cc && cc->class_id >= 4)) {
          sport_cands.push_back(cname);
        } else if (is_road_traffic_media(lo) || (cc && cc->class_id > 0 && cc->class_id <= 3)) {
          road_cands.push_back(cname);
        } else {
          general_cands.push_back(cname);
        }
      }

      auto fill_pool = [&](std::vector<size_t>& dst, std::vector<std::string>& dst_media,
                           const std::vector<size_t>& avoid,
                           const std::vector<std::string>& primary, const std::vector<std::string>& secondary,
                           size_t target_count) {
        auto try_from = [&](const std::vector<std::string>& src) {
          if (src.empty() || dst.size() >= target_count) return;
          const size_t stride = std::max<size_t>(1, src.size() / std::max<size_t>(1, target_count * 3u));
          size_t attempts = 0;
          for (size_t k = 0; k < src.size() && dst.size() < target_count && attempts < 20u; k += stride) {
            ++attempts;
            LoadedCarStats tstats{};
            size_t tidx = player_asset_idx;
            std::string terr;
            if (!gpu_host.load_and_upload_car(vfs, *catalog, src[k], default_car, mat_profile, tstats, tidx, terr)) {
              continue;
            }
            if (tidx == player_asset_idx) continue;
            if (std::find(dst.begin(), dst.end(), tidx) != dst.end()) continue;
            if (std::find(avoid.begin(), avoid.end(), tidx) != avoid.end()) continue;
            dst.push_back(tidx);
            dst_media.push_back(tstats.media_name.empty() ? src[k] : tstats.media_name);
          }
        };
        try_from(primary);
        try_from(secondary);
        try_from(swappable_cars);
      };

      fill_pool(traffic_asset_indices, traffic_asset_media, {}, road_cands, general_cands, 5u);
      fill_pool(drivatar_asset_indices, drivatar_asset_media, traffic_asset_indices, sport_cands, general_cands, 5u);
      // Clean fallback if disc has a tiny car catalog so every slot still uses a real disc .carbin mesh.
      if (traffic_asset_indices.empty()) {
        traffic_asset_indices = drivatar_asset_indices;
        traffic_asset_media = drivatar_asset_media;
      }
      if (drivatar_asset_indices.empty()) {
        drivatar_asset_indices = traffic_asset_indices;
        drivatar_asset_media = traffic_asset_media;
      }
      if (traffic_asset_indices.empty()) {
        traffic_asset_indices.push_back(player_asset_idx);
        traffic_asset_media.push_back(car_stats.media_name);
      }
      if (drivatar_asset_indices.empty()) {
        drivatar_asset_indices.push_back(player_asset_idx);
        drivatar_asset_media.push_back(car_stats.media_name);
      }
      std::printf("[%s] traffic-cars: loaded=%zu traffic + %zu drivatar distinct models\n", badge.c_str(),
                  traffic_asset_indices.size(), drivatar_asset_indices.size());
    }

    // Populate 14 Anthem.nav AI traffic vehicles + 6 roaming Horizon Drivatars, roadside Speed Trap gantries,
    // live regional PostProcessingZones grading, and Mediterranean ocean plane!
    if (!vehicles.empty()) {
      const drive::Vec3 p0 = vehicles[0]->position();
      const drive::Vec3 fwd0 = drive::rotate(vehicles[0]->orientation(), {0.0, 0.0, 1.0});
      const double h0 = std::atan2(fwd0.x, fwd0.z);
      const traffic::Roads* roads_ptr =
          (fh2_session && fh2_session->navigation().ready()) ? &fh2_session->navigation().roads() : nullptr;
      fh2_road_ai.populate_initial(roads_ptr, backend->collision(), p0, h0);
      populate_fh2_speed_traps();
      sync_fh2_ocean_and_post_zone(/*log_startup=*/true);
      std::printf("[FH2] road-ai: traffic=%zu drivatars=%zu speed_traps=%zu\n", fh2_road_ai.traffic().size(),
                  fh2_road_ai.drivatars().size(), fh2_speed_traps.size());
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
      std::string display_hub = !current_hub_name.empty() ? current_hub_name : hs.active_hub_name;
      for (char& ch : display_hub) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
      std::snprintf(buf, sizeof(buf), "FH2 %s - CR %lld - LVL %d - BOARDS %d/%d - BARNS %d/%d",
                    hs.road_trip_active ? (std::string("ROAD TRIP: ") + display_hub).c_str()
                                        : (hs.bucket_list_active ? hs.active_bucket_list_name.c_str() : display_hub.c_str()),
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
    if (!current_hub_name.empty()) return current_hub_name;
    if (fh2_session) {
      const auto hs = fh2_session->hud_summary();
      if (!hs.active_hub_name.empty()) return hs.active_hub_name;
    }
    return std::string("Nice");
  };

  auto ensure_fh2_race_ai_grid = [&](size_t desired_total_cars) {
    if (!is_fh2 || showroom_mode || vehicles.empty()) return;
    const size_t target_cars = std::clamp<size_t>(desired_total_cars, vehicles.size(), 8u);
    if (vehicles.size() >= target_cars) {
      total_cars = vehicles.size();
      if (field_fx.size() < total_cars) field_fx.resize(total_cars);
      return;
    }

    // Build an already-loaded rival asset pool (drivatars first, then road traffic) for zero load hitch.
    std::vector<std::pair<size_t, std::string>> loaded_pool;
    auto add_pool_entry = [&](size_t aidx, std::string_view media) {
      for (const auto& existing : loaded_pool) {
        if (existing.first == aidx) return;
      }
      loaded_pool.emplace_back(aidx, media.empty() ? car_stats.media_name : std::string(media));
    };
    for (size_t di = 0; di < drivatar_asset_indices.size(); ++di) {
      const std::string_view m = (di < drivatar_asset_media.size()) ? std::string_view(drivatar_asset_media[di])
                                                                    : std::string_view(car_stats.media_name);
      add_pool_entry(drivatar_asset_indices[di], m);
    }
    for (size_t ti = 0; ti < traffic_asset_indices.size(); ++ti) {
      const std::string_view m = (ti < traffic_asset_media.size()) ? std::string_view(traffic_asset_media[ti])
                                                                   : std::string_view(car_stats.media_name);
      add_pool_entry(traffic_asset_indices[ti], m);
    }
    if (loaded_pool.empty()) {
      loaded_pool.emplace_back(player_asset_idx, car_stats.media_name);
    }

    const drive::Vec3 p0 = vehicles[0]->position();
    const drive::Vec3 f0 = drive::rotate(vehicles[0]->orientation(), {0.0, 0.0, 1.0});
    const double h0 = std::atan2(f0.x, f0.z);

    while (vehicles.size() < target_cars) {
      const size_t i = vehicles.size();
      const auto& entry = loaded_pool[(i - 1u) % loaded_pool.size()];
      car_asset_indices.push_back(entry.first);
      car_media_names.push_back(entry.second);
      car_paints.push_back(
          resolve_oem_paint_for_car(catalog.get(), entry.second, kGridPaints[i % kGridPaints.size()]));
      grid_class_tiers.push_back(0);

      WaveDVehicleBuildDetails rdet{};
      drive::CarParams rival_params = build_vehicle_params_from_catalog_detailed(
          catalog.get(), vfs, entry.second, nullptr, nullptr, handling_policy.substep_hz, badge, &rdet);
      car_half_extents.push_back(rdet.half_extents);
      car_offroad_front_grip.push_back(rdet.offroad_front_grip);
      car_offroad_rear_grip.push_back(rdet.offroad_rear_grip);
      car_offroad_power.push_back(rdet.offroad_power);
      car_sim_damage.push_back(drive::Vehicle::DamageMods{});

      auto veh = std::make_unique<drive::Vehicle>(rival_params);
      const double sx = p0.x + ((i % 2u == 0u) ? -2.0 : 2.0);
      const double sz = p0.z + double(i) * 6.5;
      double gy = p0.y;
      (void)backend->collision().sample_height(sx, sz, gy);
      veh->reset(drive::Vec3{sx, gy + 0.18, sz}, h0);
      veh->settle_on_ground(*ground);
      vehicles.push_back(std::move(veh));

      drive::ConsumablesState cs{};
      drive::init_consumables(cs, rival_params, tuning, 55.0);
      consumables.push_back(cs);
      pit_ctrls.push_back(drive::PitStopController{});
      field_fx.push_back(VehicleVisualEffectsState{});

      if (racing_line) {
        race::AiDriverProfile prof{};
        prof.skill = std::clamp(0.84 + double(i % 4) * 0.04, 0.78, 0.98);
        prof.preferred_lane = (i % 2 == 0) ? -0.22 : 0.22;
        auto brain = std::make_unique<race::UnifiedSplineAiBrain>(*racing_line, prof);
        brain->configure_for_vehicle(vehicles.back()->params());
        brains.push_back(std::move(brain));
      }
    }

    total_cars = vehicles.size();
    if (racing_line) {
      race::RaceRulesConfig rcfg{};
      rcfg.mode =
          racing_line->is_closed_circuit() ? race::RaceModeKind::kCircuitRace : race::RaceModeKind::kPointToPoint;
      rcfg.total_laps = racing_line->is_closed_circuit() ? 3u : 1u;
      director.configure(*racing_line, rcfg, total_cars);
      configure_race_director_checkpoints(director, *racing_line, /*is_cross_country=*/false);
    }
    std::printf("[FH2] dynamic-ai-grid: spawned championship field -> total_cars=%zu (pool=%zu loaded models)\n",
                total_cars, loaded_pool.size());
  };

  auto build_fh2_eligibility_for_car = [&](const shift::catalog::CatalogCar* cc) {
    shift::games::fh2::Fh2CarEligibilityInput elig{};
    if (cc) {
      elig.pi = (cc->performance_index > 0) ? cc->performance_index : 750;
      elig.class_id = (cc->class_id > 0) ? cc->class_id : 4;
      elig.props.year = (cc->year > 0) ? uint32_t(cc->year) : 0u;
      elig.props.value = (cc->base_cost > 0) ? uint32_t(cc->base_cost) : 0u;
      elig.props.make = (cc->make_id > 0) ? uint16_t(cc->make_id) : 0u;
      elig.props.drive_type = (cc->drive_type_id > 0) ? uint8_t(cc->drive_type_id) : 0u;
    } else {
      elig.pi = 750;
      elig.class_id = 4;
    }
    return elig;
  };

  auto setup_fh2_championship_route = [&]() -> bool {
    if (!is_fh2 || showroom_mode || vehicles.empty()) return false;
    const drive::Vec3 p0 = vehicles[0]->position();
    const drive::Vec3 f0 = drive::rotate(vehicles[0]->orientation(), {0.0, 0.0, 1.0});
    const double h0 = std::atan2(f0.x, f0.z);

    race::AiLineFile chosen_line{};
    std::string route_source;

    auto validate_and_ground_line = [&](race::AiLineFile& line, double max_start_dist_m) -> bool {
      if (line.points.size() < 16u) return false;
      if (race::centre_length(line) < 260.0) return false;
      const auto& pt0 = line.points.front();
      if (std::hypot(double(pt0.x) - p0.x, double(pt0.z) - p0.z) > max_start_dist_m) return false;
      double hy0 = double(pt0.y);
      if (!backend->collision().sample_height(double(pt0.x), double(pt0.z), hy0)) return false;
      int grounded_samples = 0;
      const size_t check_count = std::min<size_t>(line.points.size(), 16u);
      for (size_t i = 0; i < check_count; ++i) {
        double hy = double(line.points[i].y);
        if (backend->collision().sample_height(double(line.points[i].x), double(line.points[i].z), hy)) {
          ++grounded_samples;
        }
      }
      if (grounded_samples < int(check_count * 3u / 4u)) return false;
      for (auto& pt : line.points) {
        double hy = double(pt.y);
        if (backend->collision().sample_height(double(pt.x), double(pt.z), hy) && std::isfinite(hy)) {
          pt.y = float(hy);
        }
      }
      return true;
    };

    // 1. Prefer real .owt route already loaded by Fh2ChampionshipSession if grounded near active hub.
    if (fh2_session && fh2_session->championship().has_owt_route()) {
      race::AiLineFile cand = fh2_session->championship().active_owt();
      if (validate_and_ground_line(cand, 480.0)) {
        chosen_line = std::move(cand);
        route_source = "championship_owt";
      }
    }

    // 2. Probe Media/aiopenworld.zip for the closest grounded .owt route to the active hub.
    if (chosen_line.points.empty()) {
      shift::vfs::StreamingZipArchive owt_zip;
      if (owt_zip.open(vfs, "media/aiopenworld.zip", nullptr)) {
        const auto members = owt_zip.list_members_with_suffix(".owt");
        double best_dist = 1e30;
        std::string best_member;
        race::AiLineFile best_cand;
        const size_t scan_limit = std::min<size_t>(members.size(), 64u);
        const size_t stride = std::max<size_t>(1u, members.size() / std::max<size_t>(1u, scan_limit));
        std::vector<uint8_t> bytes;
        for (size_t mi = 0; mi < members.size(); mi += stride) {
          bytes.clear();
          if (!owt_zip.read_member(members[mi], bytes, nullptr)) continue;
          race::AiLineFile parsed{};
          if (!race::parse_owt(bytes, parsed, nullptr) || parsed.points.size() < 16u) continue;
          if (race::centre_length(parsed) < 260.0) continue;
          const auto& spt = parsed.points.front();
          const double d = std::hypot(double(spt.x) - p0.x, double(spt.z) - p0.z);
          if (d < best_dist && validate_and_ground_line(parsed, 480.0)) {
            best_dist = d;
            best_member = members[mi];
            best_cand = std::move(parsed);
          }
        }
        if (!best_cand.points.empty()) {
          chosen_line = std::move(best_cand);
          route_source = best_member;
        }
      }
    }

    // 3. Smooth grounded forward Anthem.nav race spline fallback so all 8 cars race cleanly on loaded terrain.
    if (chosen_line.points.empty()) {
      const traffic::Roads* roads_ptr =
          (fh2_session && fh2_session->navigation().ready() && !fh2_session->navigation().roads().roads().empty())
              ? &fh2_session->navigation().roads()
              : nullptr;
      std::vector<Fh2GpsPathSample> nav_samples;
      double unused_phase = 0.0;
      bool unused_roads = false;
      sample_fh2_nav_forward_chain(roads_ptr, p0, std::sin(h0), std::cos(h0), false, 0.0, 0.0, 1400.0, 10.0,
                                   nav_samples, unused_phase, unused_roads);
      chosen_line.version = 1;
      chosen_line.closed = false;
      chosen_line.points.reserve(nav_samples.size());
      for (const auto& s : nav_samples) {
        double hy = s.y;
        (void)backend->collision().sample_height(s.x, s.z, hy);
        const double tl = std::max(1e-5, std::hypot(s.tx, s.tz));
        const double tx = s.tx / tl;
        const double tz = s.tz / tl;
        constexpr float kHalfW = 6.5f;
        race::AiLinePoint pt{};
        pt.x = float(s.x);
        pt.y = float(hy);
        pt.z = float(s.z);
        pt.lx = float(-tz * double(kHalfW));
        pt.ly = 0.0f;
        pt.lz = float(tx * double(kHalfW));
        pt.offset = 0.0f;
        chosen_line.points.push_back(pt);
      }
      route_source = unused_roads ? "anthem_nav_spline" : "forward_spline";
    }

    if (chosen_line.points.size() < 4u) return false;
    owt_provider = std::make_unique<race::OwtRacingLineProvider>(std::move(chosen_line));
    racing_line = owt_provider.get();

    race::RaceRulesConfig rcfg{};
    rcfg.mode = racing_line->is_closed_circuit() ? race::RaceModeKind::kCircuitRace : race::RaceModeKind::kPointToPoint;
    rcfg.total_laps = racing_line->is_closed_circuit() ? 3u : 1u;
    director.configure(*racing_line, rcfg, total_cars);
    bool is_cc_route = false;
    if (fh2_session && fh2_session->championship().is_active()) {
      const auto& ch = fh2_session->championship();
      const std::string rname =
          lower_ascii(ch.definition().name + " " + (ch.current_stage() ? ch.current_stage()->name : std::string()));
      is_cc_route = (rname.find("cross") != std::string::npos || rname.find("country") != std::string::npos ||
                     rname.find("offroad") != std::string::npos || rname.find("rally") != std::string::npos);
    }
    configure_race_director_checkpoints(director, *racing_line, is_cc_route);
    grid = director.build_starting_grid(total_cars, /*row_spacing_m=*/7.5, /*lateral_offset_m=*/2.0);
    if (total_cars > 2u) {
      std::reverse(grid.begin(), grid.end());
      std::swap(grid[0], grid[total_cars / 2u]);
    } else if (total_cars == 2u) {
      std::reverse(grid.begin(), grid.end());
    }
    brains.clear();
    for (size_t i = 0; i < total_cars && i < grid.size(); ++i) {
      double gy = grid[i].y;
      double hit_y = 0.0;
      if (backend->collision().sample_height(grid[i].x, grid[i].z, hit_y)) gy = hit_y;
      vehicles[i]->reset(drive::Vec3{grid[i].x, gy + 0.18, grid[i].z}, grid[i].heading_rad);
      vehicles[i]->settle_on_ground(*ground);
      drive::init_consumables(consumables[i], vehicles[i]->params(), tuning, 55.0);
      pit_ctrls[i] = drive::PitStopController{};
      race::AiDriverProfile prof{};
      prof.skill = (i == 0) ? 0.96 : std::clamp(0.84 + double(i % 4) * 0.04, 0.78, 0.98);
      prof.preferred_lane = (i % 2 == 0) ? -0.22 : 0.22;
      auto brain = std::make_unique<race::UnifiedSplineAiBrain>(*racing_line, prof);
      brain->configure_for_vehicle(vehicles[i]->params());
      brains.push_back(std::move(brain));
    }
    std::printf("[FH2] championship-route: source=%s pts=%zu len=%.1fm closed=%d cars=%zu\n", route_source.c_str(),
                racing_line->ai_line().points.size(), racing_line->lap_length_m(),
                racing_line->is_closed_circuit() ? 1 : 0, total_cars);
    return true;
  };

  auto start_fh2_championship_live = [&](int64_t champ_id) -> bool {
    if (!fh2_session) return false;
    const auto* def = fh2_session->catalog().find_championship(champ_id);
    if (!def && !fh2_session->catalog().championships.empty()) {
      def = &fh2_session->catalog().championships.front();
    }
    if (!def) return false;

    const auto* active_cc = catalog ? catalog->find_car_by_media(car_stats.media_name) : nullptr;
    const shift::games::fh2::Fh2CarEligibilityInput elig = build_fh2_eligibility_for_car(active_cc);
    const auto* bucket = fh2_session->catalog().find_bucket(def->car_bucket_id);

    std::string elig_reason;
    bool bucket_fallback_used = false;
    bool started = false;
    if (!bucket || shift::games::fh2::check_car_bucket_eligibility(*bucket, elig, &elig_reason)) {
      std::string cerr;
      started = fh2_session->start_championship(def->id, elig, &cerr);
      if (!started && !cerr.empty()) {
        board_toast_timer = 4.2f;
        board_toast_title = "CHAMPIONSHIP UNAVAILABLE";
        board_toast_detail = upper_ascii(cerr);
        return false;
      }
    } else {
      // Check whether the player owns any eligible car in this CarBucket before allowing a fallback.
      std::string owned_elig_label;
      if (catalog) {
        for (const auto& gc : fh2_session->garage().cars) {
          for (const auto& cc : catalog->cars()) {
            if (int64_t(cc.id) != gc.car_id) continue;
            if (lower_ascii(cc.media_name) == lower_ascii(car_stats.media_name)) break;
            const auto cand_elig = build_fh2_eligibility_for_car(&cc);
            if (shift::games::fh2::check_car_bucket_eligibility(*bucket, cand_elig, nullptr)) {
              owned_elig_label = resolve_car_label(cc.media_name);
              if (owned_elig_label.empty()) owned_elig_label = cc.media_name;
              break;
            }
            break;
          }
          if (!owned_elig_label.empty()) break;
        }
      }
      if (!owned_elig_label.empty()) {
        board_toast_timer = 4.8f;
        board_toast_title = "INELIGIBLE CAR FOR " + upper_ascii(bucket->name);
        board_toast_detail = "SWITCH TO " + upper_ascii(owned_elig_label) + " IN GARAGE TO ENTER";
        std::printf("[FH2] championship blocked by CarBuckets (%s): %s (owned eligible: %s)\n",
                    bucket->name.c_str(), elig_reason.c_str(), owned_elig_label.c_str());
        return false;
      }
      // Player owns no eligible car in this division: allow open-class fallback with an explicit HUD toast.
      std::string cerr;
      started = fh2_session->championship().start(*def, nullptr, elig, &vfs, &cerr);
      bucket_fallback_used = started;
    }
    if (!started) return false;

    fh2_intro_active = false;
    fh2_h2h.cancel();
    fh2_showdown.active = false;
    fh2_car_meet_active = false;
    fh2_car_meet_cars.clear();
    fh2_fnf_active = false;
    fh2_fnf_has_finish = false;
    fh2_champ_stage_awarded = false;
    fh2_champ_next_stage_ready = false;
    fh2_champ_last_completed_stage = 0;
    if (showcase_dir.active()) {
      showcase_dir.reset();
      gpu_host.clear_showcase_pgeo_model();
    }
    if (smash_world_loaded) {
      smash_world.set_active_route(0);
    }
    ensure_fh2_race_ai_grid(8u);
    (void)setup_fh2_championship_route();
    if (bucket_fallback_used && bucket) {
      board_toast_timer = 4.6f;
      board_toast_title = "OPEN DIVISION FALLBACK  //  " + upper_ascii(bucket->name);
      board_toast_detail = "NO ELIGIBLE CAR OWNED (" + upper_ascii(elig_reason) + ") - ENTERING OPEN CLASS";
    }
    std::printf("[FH2] championship started: '%s' (stages=%zu, cars=%zu, fallback=%d)\n", def->name.c_str(),
                def->stages.size(), total_cars, bucket_fallback_used ? 1 : 0);
    return true;
  };

  auto launch_fh2_next_championship_stage = [&]() -> bool {
    if (!is_fh2 || !fh2_session || !fh2_session->championship().is_active() ||
        fh2_session->championship().is_championship_complete()) {
      fh2_champ_next_stage_ready = false;
      return false;
    }
    fh2_champ_next_stage_ready = false;
    fh2_champ_stage_awarded = false;
    ensure_fh2_race_ai_grid(8u);
    if (!setup_fh2_championship_route()) return false;
    skid_sys.clear();
    prev_player_lap = 1u;
    prev_player_lap_s = 0.0;
    player_last_lap_s = 0.0;
    const auto& ch = fh2_session->championship();
    const int stg_num = std::min(int(ch.current_stage_index()) + 1, std::max(1, int(ch.total_stages())));
    const int stg_tot = std::max(1, int(ch.total_stages()));
    board_toast_timer = 3.8f;
    board_toast_title = "CHAMPIONSHIP STAGE " + std::to_string(stg_num) + "/" + std::to_string(stg_tot) + " STARTED";
    board_toast_detail = upper_ascii(ch.current_stage() ? ch.current_stage()->name : ch.definition().name);
    std::printf("[FH2] championship next stage launched: %d/%d '%s' (cars=%zu)\n", stg_num, stg_tot,
                ch.current_stage() ? ch.current_stage()->name.c_str() : ch.definition().name.c_str(), total_cars);
    return true;
  };

  auto start_fh2_road_trip_live = [&](int hub_idx) -> bool {
    if (!fh2_session || vehicles.empty()) return false;
    const auto& hubs = fh2_session->catalog().hubs;
    if (hubs.empty()) return false;
    const int clamped_idx = std::clamp(hub_idx, 0, int(hubs.size()) - 1);
    (void)fh2_session->start_road_trip(clamped_idx);
    const auto& hub = hubs[size_t(clamped_idx)];
    fh2_map_waypoint_active = true;
    fh2_map_waypoint_pos = hub.position;
    const drive::Vec3 p0 = vehicles[0]->position();
    if (fh2_session->navigation().ready()) {
      (void)fh2_session->navigation().set_gps_destination(hub.position[0], hub.position[2],
                                                          traffic::GpsDestKind::kFestival, hub.display_name, p0.x,
                                                          p0.z);
    }
    std::string up_hub = hub.display_name;
    for (char& ch : up_hub) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    board_toast_timer = 4.0f;
    board_toast_title = "HORIZON ROAD TRIP  ->  " + up_hub;
    board_toast_detail = "FOLLOW CYAN GPS RIBBON TO " + up_hub + " FESTIVAL HUB";
    std::printf("[FH2] roadtrip started -> hub=%s (idx=%d)\n", hub.display_name.c_str(), clamped_idx);
    return true;
  };

  auto start_fh2_bucket_list_live_core = [&](int bl_id) -> bool {
    if (!fh2_session || vehicles.empty()) return false;
    if (!fh2_session->start_bucket_list(bl_id)) {
      if (!fh2_session->start_bucket_list(1)) return false;
    }
    fh2_intro_active = false;
    fh2_h2h.cancel();
    fh2_car_meet_active = false;
    fh2_car_meet_cars.clear();
    fh2_fnf_active = false;
    if (showcase_dir.active()) {
      showcase_dir.reset();
      gpu_host.clear_showcase_pgeo_model();
    }
    fh2_bl_was_active = fh2_session->bucket_list().is_active();
    fh2_bl_active_id = fh2_session->bucket_list().active_id();
    fh2_bl_peak_kmh = 0.0;
    if (const auto* def = fh2_session->bucket_list().active_def()) {
      if (def->objective == shift::games::fh2::Fh2BucketListObjective::kTimeToDestination) {
        fh2_map_waypoint_active = true;
        fh2_map_waypoint_pos = def->end_pos;
        const drive::Vec3 p0 = vehicles[0]->position();
        if (fh2_session->navigation().ready()) {
          (void)fh2_session->navigation().set_gps_destination(def->end_pos[0], def->end_pos[2],
                                                              traffic::GpsDestKind::kFestivalRace, def->name, p0.x, p0.z);
        }
      }
      std::printf("[FH2] bucket-list started: #%d '%s' (hero=%s, limit=%.0fs)\n", def->id, def->name.c_str(),
                  def->hero_car_media.c_str(), def->time_limit_s);
    }
    return true;
  };

  auto start_fh2_h2h_live = [&](uint8_t h2h_ai_diff = 3u) -> bool {
    if (!is_fh2 || showroom_mode || !fh2_session || vehicles.empty()) return false;
    const drive::Vec3 p0 = vehicles[0]->position();
    const drive::Vec3 f0 = drive::rotate(vehicles[0]->orientation(), {0.0, 0.0, 1.0});
    const double h0 = std::atan2(f0.x, f0.z);

    uint32_t chosen_id = 0;
    std::string chosen_name = "L. ROSSI";
    size_t chosen_slot = 0;
    std::array<float, 3> chosen_paint{0.92f, 0.14f, 0.62f};
    double chosen_dist = 1e30;
    for (const auto& dr : fh2_road_ai.drivatars()) {
      if (!dr.active) continue;
      const double d = std::hypot(dr.position.x - p0.x, dr.position.z - p0.z);
      if (d < chosen_dist) {
        chosen_dist = d;
        chosen_id = dr.id;
        chosen_name = dr.name;
        chosen_slot = dr.asset_slot;
        chosen_paint = dr.paint;
      }
    }
    (void)fh2_session->start_head_to_head(chosen_id);

    const traffic::Roads* roads_ptr =
        (fh2_session->navigation().ready() && !fh2_session->navigation().roads().roads().empty())
            ? &fh2_session->navigation().roads()
            : nullptr;
    std::vector<Fh2GpsPathSample> h2h_path;
    double unused_phase = 0.0;
    bool unused_used = false;
    sample_fh2_nav_forward_chain(roads_ptr, p0, std::sin(h0), std::cos(h0), false, 0.0, 0.0, 650.0, 10.0, h2h_path,
                                 unused_phase, unused_used);
    drive::Vec3 fin_pos{p0.x + std::sin(h0) * 650.0, p0.y, p0.z + std::cos(h0) * 650.0};
    std::vector<std::array<float, 3>> route_pts;
    route_pts.reserve(h2h_path.size());
    for (const auto& smp : h2h_path) {
      double hy = smp.y;
      (void)backend->collision().sample_height(smp.x, smp.z, hy);
      route_pts.push_back({float(smp.x), float(hy), float(smp.z)});
    }
    if (!route_pts.empty()) {
      fin_pos = {double(route_pts.back()[0]), double(route_pts.back()[1]), double(route_pts.back()[2])};
    }

    std::string rival_media = car_stats.media_name;
    fh2_h2h_rival_asset_idx = player_asset_idx;
    if (!drivatar_asset_indices.empty()) {
      const size_t slot = chosen_slot % drivatar_asset_indices.size();
      fh2_h2h_rival_asset_idx = drivatar_asset_indices[slot];
      if (slot < drivatar_asset_media.size()) rival_media = drivatar_asset_media[slot];
    } else if (!traffic_asset_indices.empty()) {
      const size_t slot = chosen_slot % traffic_asset_indices.size();
      fh2_h2h_rival_asset_idx = traffic_asset_indices[slot];
      if (slot < traffic_asset_media.size()) rival_media = traffic_asset_media[slot];
    }
    fh2_h2h_rival_paint = resolve_oem_paint_for_car(catalog.get(), rival_media, chosen_paint);
    WaveDVehicleBuildDetails hdet{};
    const drive::CarParams rival_params = build_vehicle_params_from_catalog_detailed(
        catalog.get(), vfs, rival_media, nullptr, nullptr, handling_policy.substep_hz, badge, &hdet);
    fh2_h2h_rival_extents = hdet.half_extents;
    fh2_h2h_rival_sim_damage = drive::Vehicle::DamageMods{};
    drive::Vec3 rival_start{p0.x + std::sin(h0) * 11.0 + std::cos(h0) * 3.2, p0.y,
                            p0.z + std::cos(h0) * 11.0 - std::sin(h0) * 3.2};
    if (double rgy = rival_start.y; backend->collision().sample_height(rival_start.x, rival_start.z, rgy))
      rival_start.y = rgy + 0.18;
    fh2_h2h.start(rival_params, rival_start, h0, fin_pos, route_pts, chosen_name, 5000, h2h_ai_diff);
    fh2_map_waypoint_active = true, fh2_map_waypoint_pos = {fin_pos.x, fin_pos.y, fin_pos.z};
    if (fh2_session->navigation().ready())
      (void)fh2_session->navigation().set_gps_destination(fin_pos.x, fin_pos.z, traffic::GpsDestKind::kFestivalRace,
                                                          "H2H Finish", p0.x, p0.z);
    board_toast_timer = 3.5f, board_toast_title = "HEAD-TO-HEAD VS " + chosen_name;
    board_toast_detail = "FIRST TO THE MAGENTA FINISH ARCH WINS +5,000 CR & +1,500 XP";
    std::printf("[FH2] head-to-head started vs %s (%s, dist=%.0fm)\n", chosen_name.c_str(), rival_media.c_str(),
                fh2_h2h.total_distance_m());
    return true;
  };

  auto enter_fh2_car_meet_live = [&](std::string_view hub_key) -> bool {
    if (!is_fh2 || showroom_mode || !fh2_session || vehicles.empty()) return false;
    std::string key_lo = lower_ascii(hub_key);
    if (key_lo.empty()) key_lo = "nice";
    if (!fh2_session->enter_car_meet(key_lo)) {
      (void)fh2_session->enter_car_meet("nice");
    }
    fh2_intro_active = false;
    fh2_h2h.cancel();
    if (showcase_dir.active()) {
      showcase_dir.reset();
      gpu_host.clear_showcase_pgeo_model();
    }
    fh2_car_meet_active = true;
    fh2_car_meet_cars.clear();

    const drive::Vec3 p0 = vehicles[0]->position();
    const drive::Vec3 f0 = drive::rotate(vehicles[0]->orientation(), {0.0, 0.0, 1.0});
    const double h0 = std::atan2(f0.x, f0.z);
    const double fx = std::sin(h0);
    const double fz = std::cos(h0);
    const double rx = fz;
    const double rz = -fx;

    // Park 5 distinct OEM-painted showcase cars in a neat roadside fan arc ahead of the player (+ player = 6 cars),
    // kept well inside the promenade carriageway clear of the right-hand HORIZON concrete barrier.
    const double arc_cx = p0.x + fx * 17.0 - rx * 1.2;
    const double arc_cz = p0.z + fz * 17.0 - rz * 1.2;
    constexpr double kArcRadius = 6.2;
    static constexpr std::array<double, 5> kFanAngles = {-0.74, -0.37, 0.0, 0.37, 0.74};
    static constexpr std::array<std::array<float, 3>, 5> kMeetFallbackPaints{{
        {0.86f, 0.12f, 0.10f},
        {0.10f, 0.44f, 0.88f},
        {0.96f, 0.72f, 0.08f},
        {0.92f, 0.93f, 0.96f},
        {0.94f, 0.40f, 0.08f},
    }};
    for (size_t ci = 0; ci < 5u; ++ci) {
      const double a = h0 + kFanAngles[ci];
      const double px = arc_cx + std::sin(a) * kArcRadius;
      const double pz = arc_cz + std::cos(a) * kArcRadius;
      const double face_h = std::atan2(p0.x - px, p0.z - pz);
      double py = p0.y;
      drive::Quat pori{};
      ground_road_vehicle_4wheels(backend->collision(), px, pz, py, face_h, py, pori);

      size_t asset_idx = player_asset_idx;
      std::string_view media;
      if (ci < drivatar_asset_indices.size()) {
        asset_idx = drivatar_asset_indices[ci];
        if (ci < drivatar_asset_media.size()) media = drivatar_asset_media[ci];
      } else if (!traffic_asset_indices.empty()) {
        const size_t ti = ci % traffic_asset_indices.size();
        asset_idx = traffic_asset_indices[ti];
        if (ti < traffic_asset_media.size()) media = traffic_asset_media[ti];
      } else if (!drivatar_asset_indices.empty()) {
        const size_t di = ci % drivatar_asset_indices.size();
        asset_idx = drivatar_asset_indices[di];
        if (di < drivatar_asset_media.size()) media = drivatar_asset_media[di];
      }
      Fh2CarMeetShowcaseCar sc{};
      sc.position = {px, py, pz};
      sc.orientation = pori;
      sc.asset_index = asset_idx;
      sc.paint = resolve_oem_paint_for_car(catalog.get(), media, kMeetFallbackPaints[ci]);
      fh2_car_meet_cars.push_back(sc);
    }
    std::printf("[FH2] car-meet entered: hub=%s showcase_cars=%zu (+player=6)\n", key_lo.c_str(),
                fh2_car_meet_cars.size());
    return true;
  };

  auto start_fh2_car_meet_showdown_live = [&]() -> bool {
    if (!is_fh2 || showroom_mode || !fh2_session || vehicles.empty()) return false;
    if (!fh2_session->car_meets().in_car_meet()) {
      (void)fh2_session->enter_car_meet(active_fh2_hub_name());
    }
    const auto& builds = fh2_session->car_meets().showcase_builds();
    const size_t opp_idx = builds.empty() ? 0u : (fh2_showdown.opponent_idx % builds.size());
    if (!fh2_session->car_meets().start_showdown(opp_idx, 804.67)) return false;

    const drive::Vec3 p0 = vehicles[0]->position();
    const drive::Vec3 f0 = drive::rotate(vehicles[0]->orientation(), {0.0, 0.0, 1.0});
    const double h0 = std::atan2(f0.x, f0.z);
    const traffic::Roads* roads_ptr =
        (fh2_session->navigation().ready() && !fh2_session->navigation().roads().roads().empty())
            ? &fh2_session->navigation().roads()
            : nullptr;
    std::vector<Fh2GpsPathSample> sd_path;
    double unused_phase = 0.0;
    bool unused_used = false;
    sample_fh2_nav_forward_chain(roads_ptr, p0, std::sin(h0), std::cos(h0), false, 0.0, 0.0, 804.67, 10.0, sd_path,
                                 unused_phase, unused_used);
    std::array<double, 3> fin_pos{p0.x + std::sin(h0) * 804.67, p0.y, p0.z + std::cos(h0) * 804.67};
    float fin_head = float(h0);
    if (!sd_path.empty()) {
      const auto& last = sd_path.back();
      double hy = last.y;
      (void)backend->collision().sample_height(last.x, last.z, hy);
      fin_pos = {last.x, hy, last.z};
      fin_head = float(std::atan2(last.tx, last.tz));
    }

    fh2_car_meet_active = false;
    fh2_car_meet_cars.clear();
    fh2_h2h.cancel();
    fh2_showdown = Fh2LiveShowdownState{};
    fh2_showdown.active = true;
    fh2_showdown.opponent_idx = opp_idx;
    fh2_showdown.opponent_name = (opp_idx < builds.size() && !builds[opp_idx].driver_name.empty())
                                     ? builds[opp_idx].driver_name
                                     : std::string("CAR MEET RIVAL");
    fh2_showdown.start_pos = {p0.x, p0.y, p0.z};
    fh2_showdown.finish_pos = fin_pos;
    fh2_showdown.finish_heading_rad = fin_head;
    fh2_showdown.distance_m = std::max(200.0, std::hypot(fin_pos[0] - p0.x, fin_pos[2] - p0.z));
    fh2_showdown.elapsed_s = 0.0;

    fh2_map_waypoint_active = true;
    fh2_map_waypoint_pos = fin_pos;
    if (fh2_session->navigation().ready()) {
      (void)fh2_session->navigation().set_gps_destination(fin_pos[0], fin_pos[2], traffic::GpsDestKind::kFestivalRace,
                                                          "Car Meet Showdown Finish", p0.x, p0.z);
    }
    board_toast_timer = 4.0f;
    board_toast_title = "CAR MEET SHOWDOWN VS " + upper_ascii(fh2_showdown.opponent_name);
    board_toast_detail = "HALF-MILE DRAG TO THE FINISH LINE  -  FLOOR IT!";
    std::printf("[FH2] car-meet showdown started vs %s (dist=%.0fm)\n", fh2_showdown.opponent_name.c_str(),
                fh2_showdown.distance_m);
    return true;
  };

  auto setup_fh2_fnf_finish_waypoint = [&]() {
    if (!is_fh2 || !fh2_session || vehicles.empty()) return;
    const drive::Vec3 p0 = vehicles[0]->position();
    const drive::Vec3 f0 = drive::rotate(vehicles[0]->orientation(), {0.0, 0.0, 1.0});
    const double h0 = std::atan2(f0.x, f0.z);
    const traffic::Roads* roads_ptr =
        (fh2_session->navigation().ready() && !fh2_session->navigation().roads().roads().empty())
            ? &fh2_session->navigation().roads()
            : nullptr;
    std::vector<Fh2GpsPathSample> fnf_path;
    double unused_phase = 0.0;
    bool unused_used = false;
    sample_fh2_nav_forward_chain(roads_ptr, p0, std::sin(h0), std::cos(h0), false, 0.0, 0.0, 700.0, 10.0, fnf_path,
                                 unused_phase, unused_used);
    fh2_fnf_finish_pos = {p0.x + std::sin(h0) * 700.0, p0.y, p0.z + std::cos(h0) * 700.0};
    if (!fnf_path.empty()) {
      const auto& last = fnf_path.back();
      double hy = last.y;
      (void)backend->collision().sample_height(last.x, last.z, hy);
      fh2_fnf_finish_pos = {last.x, hy, last.z};
    }
    fh2_fnf_has_finish = true;
    fh2_map_waypoint_active = true;
    fh2_map_waypoint_pos = fh2_fnf_finish_pos;
    if (fh2_session->navigation().ready()) {
      (void)fh2_session->navigation().set_gps_destination(fh2_fnf_finish_pos[0], fh2_fnf_finish_pos[2],
                                                          traffic::GpsDestKind::kFestivalRace, "F&F Objective", p0.x,
                                                          p0.z);
    }
  };

  // Boot-time FH2 live playable --mode triggers (intro, championship, bucketlist, roadtrip, carmeet, h2h, fnf).
  if (is_fh2 && !showroom_mode && fh2_session && !vehicles.empty()) {
    if (mode_lo == "intro") {
      fh2_session->start_opening_sequence();
      while (fh2_session->opening().stage() != shift::games::fh2::Fh2OpeningStage::kHuracanArrivalDrive &&
             fh2_session->opening().advance_stage()) {
      }
      fh2_intro_active = true;
      fh2_intro_picker_opened = false;
      fh2_intro_driven_m = 0.0;
      fh2_intro_last_pos = vehicles[0]->position();
      fh2_intro_has_last_pos = true;
      if (!fh2_session->catalog().hubs.empty()) {
        const auto& nice_hub = fh2_session->catalog().hubs.front();
        fh2_map_waypoint_active = true;
        fh2_map_waypoint_pos = nice_hub.position;
        if (fh2_session->navigation().ready()) {
          const drive::Vec3 p0 = vehicles[0]->position();
          (void)fh2_session->navigation().set_gps_destination(nice_hub.position[0], nice_hub.position[2],
                                                              traffic::GpsDestKind::kFestival, "Nice Festival", p0.x,
                                                              p0.z);
        }
      }
      std::printf("[FH2] intro-sequence started: car=%s stage=%s\n", car_stats.media_name.c_str(),
                  shift::games::fh2::to_string(fh2_session->opening().stage()));
    } else if (mode_lo == "championship") {
      (void)start_fh2_championship_live(1);
    } else if (mode_lo == "bucketlist") {
      (void)start_fh2_bucket_list_live_core(1);
    } else if (mode_lo == "roadtrip") {
      (void)start_fh2_road_trip_live(0);
    } else if (mode_lo == "carmeet") {
      (void)enter_fh2_car_meet_live(active_fh2_hub_name());
    } else if (mode_lo == "h2h" || mode_lo == "headtohead") {
      (void)start_fh2_h2h_live();
    } else if (mode_lo == "fnf") {
      fh2_fnf_active = true;
      fh2_fnf_event_idx = 0;
      const auto& fevs = fh2_session->fnf_events();
      for (size_t fi = 0; fi < fevs.size(); ++fi) {
        if (!fevs[fi].completed) {
          fh2_fnf_event_idx = int(fi);
          break;
        }
      }
      setup_fh2_fnf_finish_waypoint();
      std::printf("[FH2] fnf-mode started: event=%d/%zu\n", fh2_fnf_event_idx + 1, fevs.size());
    }
  }

  Ui4AtlasSlot fh2_logo_slot{};
  auto build_ui_view_model = [&](const std::string& career_line, const std::string& radio_line,
                                 double sim_time = 0.0) -> shift::ui::UiViewModel {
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

    const std::string display_track_label = resolve_track_label(track_label, track_label);
    vm.set_string("car_name", resolve_car_label(car_stats.media_name));
    vm.set_string("track_name", display_track_label);
    vm.set_string("radio", radio_line);
    vm.set_string("soundtrack", radio_line);
    vm.set_string("career_status", career_line);
    vm.set_string("screen", multi_game_ui_screen_name(ui4_host.active_screen()));
    vm.set_string("locale_code", upper_ascii(canonical_lang));
    const std::string display_hub =
        is_fh2 ? resolve_localized_text(active_fh2_hub_name(), active_fh2_hub_name()) : display_track_label;
    vm.set_string("hub_name", display_hub);

    const size_t tip_count = ui4_host.loading_tip_count();
    if (tip_count > 0u) {
      const size_t tip_idx = size_t(std::max(0.0, sim_time) / 8.0) % tip_count;
      const auto [tkey, bkey] = ui4_host.loading_tip_keys(tip_idx);
      auto resolve_tip = [&](std::string_view key) -> std::string {
        if (key.empty()) return {};
        if (auto resolved = loc.resolve(key); resolved && !resolved->empty()) return *resolved;
        if (!shift::catalog::StringTableResolver::is_unresolved_key(key)) return std::string(key);
        return {};
      };
      std::string tip_title = resolve_tip(tkey);
      std::string tip_body = resolve_tip(bkey);
      if (!tip_title.empty()) vm.set_string("loading_tip_title", std::move(tip_title));
      if (!tip_body.empty()) vm.set_string("loading_tip_body", std::move(tip_body));
    }
    if (fh2_logo_slot.valid) {
      vm.set_string("logo_tex_id", "E3/LogoMedium.xds");
    }

    int64_t credits = 0;
    int64_t xp = 0;
    int level = 1;
    if (fh2_session) {
      const auto hs = fh2_session->hud_summary();
      credits = hs.credits;
      xp = hs.driver_xp;
      level = hs.driver_level;
      const std::string eff_hub = !current_hub_name.empty() ? current_hub_name : hs.active_hub_name;
      vm.set_string("active_hub", eff_hub);
      vm.set_string("hub", eff_hub);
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

  auto update_field_fx = [&](float dt_sec) {
    if (field_fx.size() < total_cars) field_fx.resize(total_cars);
    for (size_t i = 0; i < total_cars && i < vehicles.size() && i < consumables.size(); ++i) {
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
  if (!vehicles.empty()) {
    vehicles[0]->set_assists(assists_cfg.to_vehicle_assists());
  }
  if (racing_line) {
    sync_race_director_and_brains(director, brains, assists_cfg.ai_difficulty, /*rubberbanding=*/true);
  }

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
  WaveDRewindSidecarRing rewind_sidecar;
  auto capture_rewind_sidecar_now = [&]() {
    return capture_rewind_sidecar_impl(vfx_time, racing_line, director, brains, fh2_road_ai, fh2_h2h, fh2_skill_chain,
                                       showcase_dir.elapsed_sec());
  };
  auto restore_rewind_sidecar = [&](const WaveDRewindSidecarEntry* se) {
    restore_rewind_sidecar_impl(se, racing_line, director, brains, fh2_road_ai, fh2_h2h, fh2_skill_chain);
  };
  auto reset_rewind_all = [&]() {
    rewind_buf.reset();
    rewind_sidecar.clear();
  };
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
    ShellContext ctx = game_shell.context();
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
  auto normalize_hub_key = [](std::string_view s) {
    std::string out;
    out.reserve(s.size());
    for (unsigned char c : s) {
      if (std::isalnum(c)) out.push_back(static_cast<char>(std::tolower(c)));
    }
    return out;
  };
  auto sync_fh2_map_selection_to_hub = [&](std::string_view hub_name) {
    if (!is_fh2 || hub_name.empty()) return;
    const std::string target_key = normalize_hub_key(hub_name);
    if (target_key.empty()) return;
    for (int hi = 0; hi < 6; ++hi) {
      const char* candidate = MultiGameUi4Host::fh2_map_hub_name(hi);
      if (candidate && normalize_hub_key(candidate) == target_key) {
        ui4_host.fh2_map_state().selected_hub_idx = hi;
        return;
      }
    }
  };
  auto sync_fh2_shell_and_map_state = [&](std::string_view wheelspin_label_override = {}) {
    if (!is_fh2) return;
    if (fh2_session) {
      const auto hs = fh2_session->hud_summary();
      const auto& prog = fh2_session->progression();
      const auto& col = fh2_session->collectibles();
      ShellContext ctx = game_shell.context();
      std::string raw_wb = !hs.wristband_name.empty() ? hs.wristband_name : prog.wristband_name();
      std::string resolved_wb = loc.resolve(raw_wb).value_or(raw_wb);
      if (resolved_wb.empty() || resolved_wb.rfind("_&", 0) == 0) {
        static constexpr std::array<const char*, 7> kWbNames = {
            "Yellow Wristband", "Green Wristband",  "Blue Wristband", "Pink Wristband",
            "Orange Wristband", "Purple Wristband", "Gold Wristband",
        };
        const size_t widx = size_t(std::clamp(prog.wristband_tier(), 0, int(kWbNames.size() - 1)));
        resolved_wb = kWbNames[widx];
      }
      ctx.fh2_wristband_name = resolved_wb;
      ctx.fh2_skill_points = prog.skill_points();
      ctx.fh2_pending_wheelspins = prog.pending_wheelspins();
      ctx.fh2_perks_mask = prog.perks().unlocked_mask();
      ctx.fh2_bucket_lists_done = hs.bucket_lists_completed;
      ctx.fh2_bucket_lists_total = hs.bucket_lists_total;
      ctx.fh2_championships_done = hs.championships_completed;
      if (!wheelspin_label_override.empty()) {
        ctx.fh2_last_wheelspin_label = std::string(wheelspin_label_override);
      }
      game_shell.set_context(ctx);

      auto& ms = ui4_host.fh2_map_state();
      const int64_t ft_cost = fh2_session->fast_travel_cost_cr();
      const bool ft_free = (ft_cost <= 0) || (hs.fast_travel_boards_smashed >= 50);
      ms.fast_travel_free = ft_free;
      ms.fast_travel_cost_cr = ft_free ? 0 : ft_cost;
    } else if (!wheelspin_label_override.empty()) {
      ShellContext ctx = game_shell.context();
      ctx.fh2_last_wheelspin_label = std::string(wheelspin_label_override);
      game_shell.set_context(ctx);
    }
  };
  auto populate_fh2_shell_career_events = [&]() {
    if (!is_fh2 || !fh2_session) return;
    const auto& cat = fh2_session->catalog();
    std::vector<Fh2CareerEventRow> rows;
    rows.reserve(cat.championships.size() + cat.hubs.size() + std::min<size_t>(cat.bucket_lists.size(), 30u) + 8u);

    // 1. 6 Hub Championships + Horizon Finale
    const auto& done_champs = fh2_session->road_trip().completed_championship_ids();
    for (const auto& ch : cat.championships) {
      Fh2CareerEventRow row{};
      row.mode = "championship";
      row.id = ch.id;
      row.category = "CHAMPIONSHIP";
      row.title = resolve_localized_text(ch.name, ch.name);
      std::string hub_label = "SOUTHERN EUROPE";
      if (const auto* hub = cat.find_hub_by_id(ch.hub_id)) {
        hub_label = upper_ascii(resolve_localized_text(hub->display_name, hub->display_name));
      }
      std::string bucket_label = "OPEN CLASS";
      if (const auto* b = cat.find_bucket(ch.car_bucket_id); b && !b->name.empty()) {
        bucket_label = upper_ascii(resolve_localized_text(b->name, b->name));
      }
      char sub[128];
      std::snprintf(sub, sizeof(sub), "%s // %zu STAGES // %s", hub_label.c_str(),
                    std::max<size_t>(1u, ch.stages.size()), bucket_label.c_str());
      row.subtitle = sub;
      row.reward_text = format_comma_int(int(ch.championship_bonus_credits)) + " CR";
      row.completed = (done_champs.count(ch.id) > 0);
      rows.push_back(std::move(row));
    }

    // 2. 6 Horizon Road Trips
    const auto& hub_prog = fh2_session->road_trip().hub_progress();
    for (size_t hi = 0; hi < cat.hubs.size(); ++hi) {
      const auto& hub = cat.hubs[hi];
      Fh2CareerEventRow row{};
      row.mode = "roadtrip";
      row.id = int64_t(hi);
      row.category = "ROAD TRIP";
      const std::string hub_disp = resolve_localized_text(hub.display_name, hub.display_name);
      row.title = "Road Trip: " + hub_disp;
      row.subtitle = upper_ascii(hub_disp) + " // CONVOY GPS // HORIZON HUB";
      row.reward_text = "1,500 XP";
      row.completed = (hi < hub_prog.size() && hub_prog[hi].visited);
      rows.push_back(std::move(row));
    }

    // 3. Top 30 Bucket Lists
    const size_t bl_limit = std::min<size_t>(cat.bucket_lists.size(), 30u);
    for (size_t bi = 0; bi < bl_limit; ++bi) {
      const auto& bl = cat.bucket_lists[bi];
      Fh2CareerEventRow row{};
      row.mode = "bucketlist";
      row.id = int64_t(bl.id);
      row.category = "BUCKET LIST";
      row.title = resolve_localized_text(bl.name, bl.name);
      const char* obj_tag = "SPEED";
      switch (bl.objective) {
        case shift::games::fh2::Fh2BucketListObjective::kSpeed: obj_tag = "SPEED TARGET"; break;
        case shift::games::fh2::Fh2BucketListObjective::kSkillScore: obj_tag = "SKILL SCORE"; break;
        case shift::games::fh2::Fh2BucketListObjective::kTimeToDestination: obj_tag = "TIME RUN"; break;
        case shift::games::fh2::Fh2BucketListObjective::kDrift: obj_tag = "DRIFT SCORE"; break;
        case shift::games::fh2::Fh2BucketListObjective::kNearMiss: obj_tag = "NEAR MISS"; break;
      }
      std::string car_lbl = resolve_car_label(bl.hero_car_media);
      if (car_lbl.empty()) car_lbl = bl.hero_car_media;
      car_lbl = upper_ascii(car_lbl);
      char sub[144];
      std::snprintf(sub, sizeof(sub), "%s // %s // %.0FS", car_lbl.c_str(), obj_tag, bl.time_limit_s);
      row.subtitle = sub;
      row.reward_text = format_comma_int(int(bl.reward_credits)) + " CR";
      row.completed = fh2_session->bucket_list().is_completed(bl.id);
      rows.push_back(std::move(row));
    }

    // 4. All 6 retail Horizon Showcases (from airborne_challenges.xml / Showcase Director)
    const auto& sc_events = showcase_dir.events();
    const size_t sc_limit = std::min<size_t>(sc_events.size(), 6u);
    for (size_t si = 0; si < sc_limit; ++si) {
      const auto& sc = sc_events[si];
      Fh2CareerEventRow row{};
      row.mode = "showcase";
      row.id = int64_t(sc.id);
      row.category = "SHOWCASE";
      row.title = resolve_localized_text(sc.title, sc.title);
      const std::string hub_u = upper_ascii(resolve_localized_text(sc.hub, sc.hub));
      const std::string riv_u = upper_ascii(resolve_localized_text(sc.rival_vehicle, sc.rival_vehicle));
      row.subtitle = hub_u + " // VS " + riv_u;
      row.reward_text = format_comma_int(int(sc.reward_cr)) + " CR";
      row.completed = (fh2_completed_showcases.count(sc.id) > 0) ||
                      (sc.event_id > 0 && fh2_completed_showcases.count(sc.event_id) > 0);
      rows.push_back(std::move(row));
    }

    // 5. Horizon Car Meet at active hub
    {
      Fh2CareerEventRow row{};
      row.mode = "carmeet";
      row.id = 0;
      row.category = "CAR MEET";
      row.title = "Horizon Car Meet (" + resolve_localized_text(active_fh2_hub_name(), active_fh2_hub_name()) + ")";
      row.subtitle = "6 SHOWCASE CARS // SHOWDOWN & DRAG";
      row.reward_text = "10,000 CR";
      row.completed = fh2_session->car_meets().in_car_meet();
      rows.push_back(std::move(row));
    }

    // 6. Fast & Furious standalone campaign events when mounted on F&F edition
    for (const auto& fev : fh2_session->fnf_events()) {
      Fh2CareerEventRow row{};
      row.mode = "fnf";
      row.id = int64_t(fev.index);
      row.category = "FAST & FURIOUS";
      row.title = fev.title;
      row.subtitle = upper_ascii(fev.objective);
      row.reward_text = format_comma_int(int(fev.reward_cr)) + " CR";
      row.completed = fev.completed;
      rows.push_back(std::move(row));
    }

    game_shell.set_fh2_career_events(std::move(rows));
  };

  auto populate_fh2_shell_starter_options = [&]() {
    if (!is_fh2 || !fh2_session) return;
    const auto& src = fh2_session->opening().starter_options();
    std::vector<Fh2StarterOption> opts;
    opts.reserve(src.size());
    for (size_t i = 0; i < src.size(); ++i) {
      Fh2StarterOption o{};
      o.media_name = src[i].media_name;
      o.display_name = resolve_car_label(src[i].media_name);
      if (o.display_name.empty()) o.display_name = src[i].display_name;
      if (catalog) {
        if (const auto* cc = catalog->find_car_by_media(src[i].media_name)) {
          o.make_name = resolve_make_label(cc->make_id, cc->media_name);
        }
      }
      if (o.make_name.empty()) o.make_name = resolve_localized_text(src[i].make_name, src[i].make_name);
      o.year = src[i].year;
      o.pi = src[i].pi;
      o.class_letter = src[i].class_letter;
      if (i == 0u) o.desc = "CLASSIC AMERICAN V8 MUSCLE - REAR-WHEEL DRIVE";
      else if (i == 1u) o.desc = "TWIN-TURBO GERMAN ROADSTER - BALANCED HANDLING";
      else o.desc = "LEGENDARY JDM GRAND TOURER - HIGH-RPM BOOST";
      opts.push_back(std::move(o));
    }
    game_shell.set_fh2_starter_options(std::move(opts));
  };

  auto populate_fh2_shell_barn_finds = [&]() {
    if (!is_fh2 || !fh2_session) return;
    const auto& defs = fh2_session->collectibles().barn_defs();
    const auto& states = fh2_session->collectibles().barn_states();
    const auto& hubs = fh2_session->catalog().hubs;
    std::vector<Fh2BarnFindRow> rows;
    rows.reserve(defs.size());
    for (size_t i = 0; i < defs.size(); ++i) {
      const auto& d = defs[i];
      const auto st = (i < states.size()) ? states[i].state : shift::games::fh2::Fh2BarnState::kNotSpawned;
      const double prog_m = (i < states.size()) ? states[i].restore_progress_m : 0.0;
      Fh2BarnFindRow r{};
      r.index = d.id;
      r.name = resolve_car_label(d.car_media);
      if (r.name.empty()) r.name = d.car_name;
      r.car_media = d.car_media;
      std::string nearest_hub = "Southern Europe";
      double best_d = 1e30;
      for (const auto& h : hubs) {
        const double hd = std::hypot(d.position[0] - h.position[0], d.position[2] - h.position[2]);
        if (hd < best_d) {
          best_d = hd;
          nearest_hub = resolve_localized_text(h.display_name, h.display_name);
        }
      }
      r.hub_name = nearest_hub;
      r.discovered = (static_cast<int>(st) >= static_cast<int>(shift::games::fh2::Fh2BarnState::kFound));
      r.restored = (st == shift::games::fh2::Fh2BarnState::kReady || st == shift::games::fh2::Fh2BarnState::kCollected);
      r.claimed = (st == shift::games::fh2::Fh2BarnState::kCollected);
      if (r.restored) {
        r.restore_pct = 100.0f;
      } else if (st == shift::games::fh2::Fh2BarnState::kRestoring || st == shift::games::fh2::Fh2BarnState::kFound) {
        r.restore_pct = float(std::clamp((prog_m / std::max(1.0, d.restore_distance_m)) * 100.0, 0.0, 99.0));
      } else {
        r.restore_pct = 0.0f;
      }
      rows.push_back(std::move(r));
    }
    game_shell.set_fh2_barn_finds(std::move(rows));
  };
  auto populate_fh2_shell_perks = [&]() {
    if (!is_fh2 || !fh2_session) return;
    const auto& src = fh2_session->progression().perks().perks();
    std::vector<ShellFh2PerkEntry> out;
    out.reserve(src.size());
    for (const auto& p : src) {
      ShellFh2PerkEntry e{};
      e.id = p.id;
      e.row = p.row;
      e.col = p.col;
      e.cost_sp = std::max(1, p.skill_point_cost);
      e.title = resolve_localized_text(p.name, p.name);
      e.desc = resolve_localized_text(p.description, p.description);
      out.push_back(std::move(e));
    }
    game_shell.set_fh2_perks(std::move(out));
  };
  auto sync_fh2_garage_ownership_to_shell = [&]() {
    if (!is_fh2 || !fh2_session) return;
    const size_t n = game_shell.catalog_car_count();
    if (n == 0u) return;
    const std::string cur_active_media = game_shell.active_car_media();
    bool any_change = false;
    std::vector<ShellCarEntry> updated;
    updated.reserve(n);
    for (size_t i = 0; i < n; ++i) {
      const ShellCarEntry* c = game_shell.catalog_car(i);
      if (!c) continue;
      ShellCarEntry copy = *c;
      if (!copy.owned) {
        for (const auto& gc : fh2_session->garage().cars) {
          if (gc.car_id == int64_t(copy.ordinal)) {
            copy.owned = true;
            any_change = true;
            break;
          }
        }
      }
      updated.push_back(std::move(copy));
    }
    if (!any_change) return;
    // Keep active car first so set_catalog_cars preserves active_car_idx_ cleanly.
    if (!cur_active_media.empty()) {
      for (size_t i = 1; i < updated.size(); ++i) {
        if (lower_ascii(updated[i].media_name) == lower_ascii(cur_active_media)) {
          std::swap(updated[0], updated[i]);
          break;
        }
      }
    }
    game_shell.set_catalog_cars(std::move(updated));
  };
  uint64_t last_fh2_shell_credits = 0;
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
      start_cr = uint64_t(std::max<int64_t>(0, hs.credits));
      start_lv = std::max<uint32_t>(1u, uint32_t(std::max(1, hs.driver_level)));
      start_xp = uint64_t(std::max<int64_t>(0, hs.driver_xp));
      last_fh2_shell_credits = start_cr;
    } else if (fm4_career) {
      start_cr = std::max<uint64_t>(start_cr, uint64_t(std::max<int64_t>(0, fm4_career->credits())));
      start_lv = std::max<uint32_t>(1u, uint32_t(std::max(1, fm4_career->driver_level())));
      start_xp = uint64_t(std::max<int64_t>(0, fm4_career->driver_xp()));
    }
    game_shell.init(game_id, badge, start_cr, start_lv, start_xp);
    sync_fm4_shell_context();
    sync_fh2_shell_and_map_state();
    sync_fh2_map_selection_to_hub(active_fh2_hub_name());

    constexpr size_t kMaxShellCars = 600u;
    std::vector<ShellCarEntry> shell_cars;
    const std::string active_media_lo = lower_ascii(car_stats.media_name);
    if (catalog) {
      shell_cars.reserve(std::min<size_t>(catalog->cars().size(), kMaxShellCars));
      for (const auto& c : catalog->cars()) {
        if (c.media_name.empty()) continue;
        const std::string media_lo = lower_ascii(c.media_name);
        if (media_lo == "null") continue;
        const bool is_active = (media_lo == active_media_lo);
        if (!is_active && (!c.selectable || !c.drivable)) continue;
        if (!is_active && shell_cars.size() >= kMaxShellCars) continue;
        if (!is_third_party) {
          const std::string zp = "media/cars/" + media_lo + ".zip";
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
        e.base_pi = c.performance_index >= 100
                        ? std::clamp(int(c.performance_index), 100, 999)
                        : (c.performance_index > 50 ? c.performance_index : (is_active ? 685 : 550));
        e.current_pi = e.base_pi;
        e.class_letter = MultiGameShell::class_letter_for_pi(game_id, e.current_pi);
        e.price_cr = c.base_cost > 0 ? uint64_t(c.base_cost) : uint64_t(std::max(12000, e.base_pi * 120));
        bool owned_in_fh2_garage = false;
        if (fh2_session) {
          for (const auto& gc : fh2_session->garage().cars) {
            if (gc.car_id == int64_t(c.id)) {
              owned_in_fh2_garage = true;
              break;
            }
          }
        }
        e.owned = is_active || owned_in_fh2_garage || shell_cars.size() < 4;
        if (c.has_ratings) {
          for (size_t ri = 0; ri < 5u; ++ri) {
            e.stats_0_10[ri] = std::clamp(c.ratings_0_10[ri], 0.5f, 10.0f);
          }
        } else {
          const float norm_pi = std::clamp(float(e.base_pi) / 999.0f, 0.25f, 0.99f);
          e.stats_0_10 = {std::clamp(norm_pi * 9.8f, 3.0f, 10.0f), std::clamp(norm_pi * 9.3f + 0.3f, 3.2f, 10.0f),
                          std::clamp(norm_pi * 9.6f + 0.2f, 3.0f, 10.0f), std::clamp(norm_pi * 9.0f + 0.4f, 3.0f, 10.0f),
                          std::clamp(norm_pi * 9.1f + 0.5f, 3.2f, 10.0f)};
        }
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
    if (is_fh2 && fh2_session) {
      populate_fh2_shell_career_events();
      populate_fh2_shell_starter_options();
      populate_fh2_shell_barn_finds();
      populate_fh2_shell_perks();
    }
    game_shell.set_tuning(tuning);
    game_shell.set_assists(assists_cfg);
    populate_shell_upgrades_for_car(catalog.get(), car_stats.media_name, game_shell);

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
      const std::string menu_lo = lower_ascii(cfg.menu_screen);
      if (menu_lo == "starter" || menu_lo == "startercar" || menu_lo == "starter_car") {
        game_shell.open_starter_car_picker();
      } else {
        game_shell.open_from_arg(cfg.menu_screen);
      }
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

  // Strictly lazy real disc .xds artwork (title logo, car thumbnails, manufacturer badges) for MultiGameShell.
  // Only resolves the active car and the visible garage/autoshow slice (respecting make & owned filters)
  // so 216+ car catalogs boot in <1 s and never overflow the 2048x2048 GPU UI atlas region.
  std::vector<bool> shell_art_loaded(game_shell.catalog_car_count(), false);
  size_t last_shell_atlas_count = 0;
  auto ensure_fh2_title_logo = [&]() {
    if (!is_fh2) return;
    const Ui4AtlasSlot logo_slot = ui_bridge.resolve_horizon_sprite(&renderer, vfs, "E3/LogoMedium.xds", 256);
    if (logo_slot.valid && logo_slot.h > 0) {
      fh2_logo_slot = logo_slot;
      game_shell.set_title_logo(logo_slot.uv, float(logo_slot.w) / float(logo_slot.h));
    }
  };
  auto ensure_shell_car_artwork = [&](size_t idx) -> bool {
    if (is_third_party || idx >= game_shell.catalog_car_count()) return false;
    if (idx >= shell_art_loaded.size()) shell_art_loaded.resize(game_shell.catalog_car_count(), false);
    if (shell_art_loaded[idx]) return false;
    const size_t before_count = ui_bridge.cached_texture_count();
    shell_art_loaded[idx] = true;
    const ShellCarEntry* car = game_shell.catalog_car(idx);
    if (!car) return false;
    const Ui4AtlasSlot thumb = ui_bridge.resolve_car_thumbnail(&renderer, vfs, car->ordinal, car->media_name, 256);
    const Ui4AtlasSlot make_logo = ui_bridge.resolve_manufacturer_logo(&renderer, vfs, car->make_name, 128);
    game_shell.set_car_artwork(idx, thumb.uv, thumb.valid, make_logo.uv, make_logo.valid);
    const size_t after_count = ui_bridge.cached_texture_count();
    const bool evicted = (after_count < before_count) || (after_count < last_shell_atlas_count);
    last_shell_atlas_count = after_count;
    return evicted;
  };
  auto ensure_shell_visible_artwork = [&]() {
    if (is_third_party) return;
    const size_t total = game_shell.catalog_car_count();
    if (total == 0) return;

    auto resolve_visible_pass = [&]() -> bool {
      bool evicted = false;
      if (ui_bridge.cached_texture_count() < last_shell_atlas_count) {
        std::fill(shell_art_loaded.begin(), shell_art_loaded.end(), false);
        ensure_fh2_title_logo();
        last_shell_atlas_count = ui_bridge.cached_texture_count();
      }

      if (const ShellCarEntry* active = game_shell.active_car()) {
        const std::string active_lo = lower_ascii(active->media_name);
        for (size_t i = 0; i < total; ++i) {
          if (const ShellCarEntry* c = game_shell.catalog_car(i); c && lower_ascii(c->media_name) == active_lo) {
            if (ensure_shell_car_artwork(i)) evicted = true;
            break;
          }
        }
      } else {
        if (ensure_shell_car_artwork(0)) evicted = true;
      }

      const ShellScreen scr = game_shell.active_screen();
      if (scr == ShellScreen::kGarage || scr == ShellScreen::kMainMenu) {
        auto norm_shell_make = [](std::string_view s) {
          std::string out;
          out.reserve(s.size());
          for (char ch : s) {
            const unsigned char uc = static_cast<unsigned char>(ch);
            if (ch == '|') {
              out.push_back('-');
            } else if (ch == '\t' || ch == '\r' || ch == '\n') {
              out.push_back(' ');
            } else if (uc >= 32u && uc <= 126u) {
              if (ch == '~' || ch == '^' || ch == '`') out.push_back('-');
              else if (ch == '{' || ch == '}') out.push_back(' ');
              else out.push_back(static_cast<char>(std::toupper(uc)));
            }
          }
          return out;
        };
        const std::string make_filter = game_shell.garage_make_filter();
        const bool filter_active = (!make_filter.empty() && make_filter != "ALL");
        const bool owned_only = !game_shell.garage_buy_mode();
        auto matches_make = [&](const ShellCarEntry& c) {
          if (!filter_active) return true;
          return norm_shell_make(c.make_name) == make_filter;
        };

        std::vector<size_t> vis;
        vis.reserve(total);
        if (owned_only) {
          for (size_t i = 0; i < total; ++i) {
            if (const ShellCarEntry* c = game_shell.catalog_car(i); c && c->owned && matches_make(*c)) {
              vis.push_back(i);
            }
          }
        }
        if (vis.empty() && (!owned_only || !filter_active)) {
          for (size_t i = 0; i < total; ++i) {
            if (const ShellCarEntry* c = game_shell.catalog_car(i); c && matches_make(*c)) {
              vis.push_back(i);
            }
          }
        }
        if (!vis.empty()) {
          const size_t cur = std::min(game_shell.garage_cursor(), vis.size() - 1u);
          const size_t lo = (cur > 4u) ? (cur - 4u) : 0u;
          const size_t hi = std::min(vis.size(), cur + 9u);
          for (size_t vi = lo; vi < hi; ++vi) {
            if (ensure_shell_car_artwork(vis[vi])) evicted = true;
          }
        }
      } else if (scr == ShellScreen::kStarterCar) {
        for (const auto& opt : game_shell.fh2_starter_options()) {
          const std::string opt_lo = lower_ascii(opt.media_name);
          for (size_t i = 0; i < total; ++i) {
            if (const ShellCarEntry* c = game_shell.catalog_car(i); c && lower_ascii(c->media_name) == opt_lo) {
              if (ensure_shell_car_artwork(i)) evicted = true;
              break;
            }
          }
        }
      }
      return evicted;
    };

    if (resolve_visible_pass()) {
      // Atlas shelf wrapped during this pass: invalidate cached flags and re-resolve only the visible slice.
      std::fill(shell_art_loaded.begin(), shell_art_loaded.end(), false);
      ensure_fh2_title_logo();
      last_shell_atlas_count = ui_bridge.cached_texture_count();
      (void)resolve_visible_pass();
    }
  };
  if (is_fh2) {
    ensure_fh2_title_logo();
  }
  if (!is_third_party) {
    last_shell_atlas_count = ui_bridge.cached_texture_count();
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
    const bool sim_damage_enabled = (assists_cfg.damage_mode == DamageMode::kSimulation);
    if (!sim_damage_enabled) {
      std::fill(car_sim_damage.begin(), car_sim_damage.end(), assists_cfg.to_damage_mods_baseline());
      fh2_h2h_rival_sim_damage = assists_cfg.to_damage_mods_baseline();
    }
    if (racing_line) sync_race_director_and_brains(director, brains, assists_cfg.ai_difficulty, true);
    const traffic::Roads* fh2_roads_ptr =
        (is_fh2 && fh2_session && fh2_session->navigation().ready()) ? &fh2_session->navigation().roads() : nullptr;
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
      if (i == 0) {
        vehicles[0]->set_assists(assists_cfg.to_vehicle_assists());
      }
      apply_offroad_surface_mods_to_vehicle(
          *vehicles[i], surface_table, consumables[i], handling_policy,
          (i < car_sim_damage.size()) ? car_sim_damage[i] : drive::Vehicle::DamageMods{}, sim_damage_enabled, is_fh2,
          fh2_roads_ptr, (i < car_offroad_front_grip.size()) ? car_offroad_front_grip[i] : 1.0,
          (i < car_offroad_rear_grip.size()) ? car_offroad_rear_grip[i] : 1.0,
          (i < car_offroad_power.size()) ? car_offroad_power[i] : 1.0, (i == 0) ? &player_offroad_intensity : nullptr,
          (i == 0) ? &player_audio_surface : nullptr);
      vehicles[i]->step(in, *ground);
      drive::step_consumables(consumables[i], *vehicles[i], tuning, handling_policy, drive::Vehicle::kStep);
    }

    if (is_fh2 && !showroom_mode && fh2_h2h.active() && !vehicles.empty()) {
      fh2_h2h.step(drive::Vehicle::kStep, *ground, *vehicles[0]);
    }

    vfx_time += drive::Vehicle::kStep;
    update_field_fx(float(drive::Vehicle::kStep));

    // Record 20 Hz multi-car Rewind & Replay snapshots + sidecar world state.
    if (!showroom_mode) {
      const auto vcopy = snapshot_vehicles_vec();
      const RewindAuxSnapshot aux =
          build_rewind_aux_impl(racing_line, director, fh2_skill_chain, fh2_h2h, showcase_dir);
      rewind_buf.record(vfx_time, vcopy, consumables, pit_ctrls, aux);
      rewind_sidecar.record(vfx_time, capture_rewind_sidecar_now());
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
      const double cur_throttle = veh.applied_throttle();
      const int cur_gear = veh.gear();
      const double cur_rpm = veh.rpm();
      const double redline_rpm = std::max(1000.0, veh.params().redline_rpm);
      vfx_in.norm_rpm = float(cur_rpm / redline_rpm);
      vfx_in.throttle = float(cur_throttle);
      vfx_backfire_cd[i] = std::max(0.0f, vfx_backfire_cd[i] - float(drive::Vehicle::kStep));
      const bool high_rpm_upshift =
          (cur_gear > prev_vfx_gear[i] && prev_vfx_gear[i] >= 1 && cur_rpm > redline_rpm * 0.58);
      const bool high_rpm_downshift =
          (cur_gear >= 1 && cur_gear < prev_vfx_gear[i] && cur_rpm > redline_rpm * 0.58);
      const bool sharp_throttle_lift =
          (prev_vfx_throttle[i] > 0.65 && cur_throttle < 0.15 && cur_rpm > redline_rpm * 0.58);
      vfx_in.upshift_event = high_rpm_upshift;
      vfx_in.backfire_level = (i == 0) ? 2 : 1;
      if ((high_rpm_upshift || high_rpm_downshift || sharp_throttle_lift) && vfx_backfire_cd[i] <= 0.0f) {
        vfx_in.audio_backfire_pulses = 1u;
        vfx_in.backfire_level = 3;
        vfx_backfire_cd[i] = 0.22f;
      }
      prev_vfx_throttle[i] = cur_throttle;
      prev_vfx_gear[i] = cur_gear;

      if (i == 0 && !showroom_mode && veh.body_contact_force() > 1800.0) {
        const auto& bc = veh.strongest_body_contact();
        if (bc.force > 0.0 && std::isfinite(bc.point.x) && std::isfinite(bc.point.y) && std::isfinite(bc.point.z)) {
          vfx_in.scrape_pos = {float(bc.point.x), float(bc.point.y), float(bc.point.z)};
          vfx_in.scrape_normal = {float(bc.normal.x), float(bc.normal.y), float(bc.normal.z)};
        } else {
          vfx_in.scrape_pos = {float(cpos.x + cfwd.x * 1.9), float(cpos.y + 0.55), float(cpos.z + cfwd.z * 1.9)};
          vfx_in.scrape_normal = {float(-cfwd.x), 0.35f, float(-cfwd.z)};
        }
        vfx_in.scraping = true;
        vfx_in.scrape_should_spark = true;
      }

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
      const float veh_speed_mps = float(std::fabs(veh.speed()));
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
        const uint8_t wsurf_id = (w.surface > 0) ? static_cast<uint8_t>(w.surface) : 0u;
        const drive::SurfacePhysicsEntry wsurf = surface_table.classify_from_ground_material(wsurf_id, is_fh2);
        const float wheel_dust_w =
            (i == 0) ? std::max(wsurf.dust_weight, player_offroad_intensity) : wsurf.dust_weight;
        wv.surface_index = w.surface;
        wv.surface.skid_r = (wheel_dust_w > 0.35f) ? 86u : 22u;
        wv.surface.skid_g = (wheel_dust_w > 0.35f) ? 72u : 22u;
        wv.surface.skid_b = (wheel_dust_w > 0.35f) ? 54u : 24u;
        wv.surface.skid_a = uint8_t(0.85f * 255.0f);
        wv.surface.skid_texture_index = (wheel_dust_w > 0.35f) ? 1 : 0;
        wv.surface.skid_min_intensity = 0.30f;
        wv.surface.smoke_weight = (wheel_dust_w > 0.35f) ? 0.0f : wsurf.smoke_weight;
        wv.surface.dust_weight = wheel_dust_w;

        vfx_in.wheels[wi] = wv;
        skid_sys.update_vehicle_wheel(i, wi, wv, float(vfx_time));

        // Emit warm Mediterranean off-road dust/dirt roost plumes from rear tyres (FH2-07).
        if (i == 0 && wi >= 2u && w.contact && player_offroad_intensity > 0.25f && veh_speed_mps > 4.0f) {
          const float side_sign = (wi == 2u) ? -1.0f : 1.0f;
          const std::array<float, 3> roost_pos{
              wv.contact_pos[0] - float(cfwd.x) * 0.24f,
              wv.contact_pos[1] + 0.14f,
              wv.contact_pos[2] - float(cfwd.z) * 0.24f,
          };
          const std::array<float, 3> roost_dir{
              -float(cfwd.x) * 0.72f + float(cup.x) * 0.65f + float(cright.x) * (0.20f * side_sign),
              -float(cfwd.y) * 0.72f + float(cup.y) * 0.65f + float(cright.y) * (0.20f * side_sign),
              -float(cfwd.z) * 0.72f + float(cup.z) * 0.65f + float(cright.z) * (0.20f * side_sign),
          };
          const float spd_scale = std::clamp((veh_speed_mps - 4.0f) / 26.0f, 0.25f, 1.45f);
          const float slip_boost = 1.0f + std::clamp(wv.slip_combined * 0.45f, 0.0f, 0.85f);
          const float roost_intensity = std::clamp(player_offroad_intensity * spd_scale * slip_boost, 0.20f, 1.85f);
          const uint64_t emitter_key = 0x4648324455535400ULL | uint64_t(wi);
          particle_sys.emit_continuous("fh2_offroad_dust", roost_pos, roost_dir, vfx_in.car_vel,
                                       float(drive::Vehicle::kStep), roost_intensity, emitter_key, wv.contact_pos[1]);
        }
      }
      particle_sys.update_vehicle(vfx_in, float(drive::Vehicle::kStep));
    }

    // Wall / barrier / terrain collision sparks even in solo free-roam / time-trial (total_cars == 1).
    player_wall_spark_cd = std::max(0.0f, player_wall_spark_cd - float(drive::Vehicle::kStep));
    if (!showroom_mode && !vehicles.empty() && vehicles[0]->body_contact_force() > 1800.0 &&
        player_wall_spark_cd <= 0.0f) {
      const auto& bc = vehicles[0]->strongest_body_contact();
      const drive::Vec3 cpos = vehicles[0]->position();
      const drive::Quat crot = vehicles[0]->orientation();
      const drive::Vec3 cvel = vehicles[0]->velocity();
      const drive::Vec3 cfwd = drive::rotate(crot, drive::Vec3{0.0, 0.0, 1.0});
      std::array<float, 3> hit_pos{};
      std::array<float, 3> hit_nrm{};
      if (bc.force > 0.0 && std::isfinite(bc.point.x) && std::isfinite(bc.point.y) && std::isfinite(bc.point.z)) {
        hit_pos = {float(bc.point.x), float(bc.point.y), float(bc.point.z)};
        hit_nrm = {float(bc.normal.x), float(bc.normal.y), float(bc.normal.z)};
      } else {
        hit_pos = {float(cpos.x + cfwd.x * 1.9), float(cpos.y + 0.55), float(cpos.z + cfwd.z * 1.9)};
        hit_nrm = {float(-cfwd.x), 0.35f, float(-cfwd.z)};
      }
      const float spd_mps = std::max(6.0f, float(std::hypot(cvel.x, cvel.z)));
      particle_sys.spawn_collision_impact(hit_pos, hit_nrm, {float(cvel.x), float(cvel.y), float(cvel.z)}, spd_mps,
                                          /*should_spark=*/true);
      player_wall_spark_cd = 0.08f;
    }

    // Step real SmashableWorld (player + AI vehicles) and emit SmashableEffects.xml bursts.
    if (smash_world_loaded && !showroom_mode && !vehicles.empty()) {
      smash_events.clear();
      const float step_dt_f = float(drive::Vehicle::kStep);
      smash_world.step(*vehicles[0], *ground, step_dt_f, smash_events);
      for (size_t i = 1; i < total_cars; ++i) {
        const auto& aiv = *vehicles[i];
        const drive::Vec3 ap = aiv.position();
        const drive::Vec3 av = aiv.velocity();
        const drive::Quat aq = aiv.orientation();
        const drive::Vec3 af = drive::rotate(aq, drive::Vec3{0.0, 0.0, 1.0});
        const drive::Vec3 ar = drive::rotate(aq, drive::Vec3{1.0, 0.0, 0.0});
        const drive::Vec3 au = drive::rotate(aq, drive::Vec3{0.0, 1.0, 0.0});
        world::SmashVehicleProxy proxy{};
        proxy.pos = {float(ap.x), float(ap.y), float(ap.z)};
        proxy.vel = {float(av.x), float(av.y), float(av.z)};
        proxy.fwd = {float(af.x), float(af.y), float(af.z)};
        proxy.right = {float(ar.x), float(ar.y), float(ar.z)};
        proxy.up = {float(au.x), float(au.y), float(au.z)};
        proxy.half_w = float(aiv.params().size.x * 0.5);
        proxy.half_h = float(aiv.params().size.y * 0.5);
        proxy.half_l = float(aiv.params().size.z * 0.5);
        proxy.mass_kg = float(aiv.params().mass);
        proxy.is_player = false;
        smash_world.collide_ai_vehicle(proxy, step_dt_f, smash_events);
      }
      for (const auto& ev : smash_events) {
        const std::array<float, 3>& fx_pos =
            (ev.impact_pos[0] != 0.0f || ev.impact_pos[1] != 0.0f || ev.impact_pos[2] != 0.0f) ? ev.impact_pos
                                                                                                : ev.pos;
        particle_sys.spawn_smashable_burst(ev.prop_stem, fx_pos, ev.impulse_vel, ev.surface_type_index,
                                           std::max(ev.closing_speed_mps, 6.0f));
      }
    }

    std::vector<drive::CarContactEvent> car_contacts;
    resolve_obb_multi_car_contacts_impl(vehicles, total_cars, car_half_extents, car_sim_damage, is_fh2, fh2_h2h,
                                        fh2_h2h_rival_extents, fh2_h2h_rival_sim_damage, sim_damage_enabled,
                                        particle_sys, car_contacts);
    if (racing_line) {
      director.step(const_ptrs, drive::Vehicle::kStep);
      if (!showroom_mode && !vehicles.empty() && director.needs_checkpoint_reset(0u)) {
        const race::GridSlotPose rp = director.reset_pose_for_missed_checkpoint(0u);
        double gy = rp.y;
        (void)backend->collision().sample_height(rp.x, rp.z, gy);
        vehicles[0]->reset(drive::Vec3{rp.x, gy + 0.18, rp.z}, rp.heading_rad);
        vehicles[0]->settle_on_ground(*ground);
        director.clear_missed_checkpoint(0u);
      }
    }
    double step_skill_delta = 0.0;
    double step_drift_delta = 0.0;
    int step_near_miss_delta = 0;
    const bool step_offroad = (player_offroad_intensity > 0.25f);
    const bool skill_song_active = fh2_session ? fh2_session->hud_summary().skill_song_active : false;
    SkillChainBankEvent pending_skill_bank{};

    if (is_fh2 && !showroom_mode && !vehicles.empty()) {
      pending_skill_bank = step_fh2_road_and_skills_impl(
          vehicles, total_cars, fh2_road_ai, fh2_h2h, fh2_skill_chain, fh2_roads_ptr, backend->collision(), vfx_time,
          smash_world_loaded, smash_events, car_contacts, fh2_session.get(), skill_song_active, particle_sys);
      step_skill_delta = fh2_skill_chain.step_skill_delta;
      step_drift_delta = fh2_skill_chain.step_drift_delta;
      step_near_miss_delta = fh2_skill_chain.step_near_miss_delta;
    }

    if (fh2_session) {
      fh2_session->step(drive::Vehicle::kStep, *vehicles[0], step_skill_delta, step_drift_delta, step_near_miss_delta,
                        step_offroad, skill_song_active);
      const drive::Vec3 p_now = vehicles[0]->position();
      if (showcase_dir.active()) {
        showcase_dir.step(drive::Vehicle::kStep, {float(p_now.x), float(p_now.y), float(p_now.z)});
      }
      if (showcase_dir.finished() && !showcase_dir.completion_claimed()) {
        int64_t sc_cr = 0;
        int sc_xp = 0;
        if (showcase_dir.claim_completion(sc_cr, sc_xp)) {
          const auto* sev = showcase_dir.active_event();
          if (sev) {
            fh2_completed_showcases.insert(sev->id);
            if (sev->event_id > 0) fh2_completed_showcases.insert(sev->event_id);
          }
          if (sc_cr > 0) fh2_session->progression().add_credits(sc_cr, true);
          if (sc_xp > 0) (void)fh2_session->progression().add_xp(sc_xp, true);
          board_toast_timer = 5.2f;
          const std::string sc_title = sev ? upper_ascii(sev->title) : std::string("HORIZON SHOWCASE");
          if (showcase_dir.player_won()) {
            board_toast_title = "SHOWCASE VICTORY!  //  " + sc_title;
          } else {
            board_toast_title = "SHOWCASE COMPLETE  //  " + sc_title;
          }
          board_toast_detail = "+" + format_comma_int(int(sc_cr)) + " CR  //  +" + format_comma_int(sc_xp) + " XP";

          PostRaceSummary sc_sum{};
          sc_sum.event_title = sev ? sev->title : std::string("Horizon Showcase");
          sc_sum.finish_position = showcase_dir.player_won() ? 1u : 2u;
          sc_sum.total_racers = 2u;
          sc_sum.best_lap_s = showcase_dir.elapsed_sec();
          sc_sum.clean_lap = true;
          sc_sum.base_cr = uint64_t(std::max<int64_t>(0, sc_cr));
          sc_sum.assist_bonus_cr = 0u;
          sc_sum.clean_bonus_cr = 0u;
          sc_sum.xp_earned = uint32_t(std::max(0, sc_xp));
          sc_sum.driver_level = uint32_t(std::max(1, fh2_session->progression().driver_level()));
          sc_sum.standings_rows = {
              showcase_dir.player_won() ? ("1. PLAYER (" + active_car_label + ")")
                                        : ("1. " + (sev ? sev->rival_vehicle : std::string("SHOWCASE RIVAL"))),
              showcase_dir.player_won() ? ("2. " + (sev ? sev->rival_vehicle : std::string("SHOWCASE RIVAL")))
                                        : ("2. PLAYER (" + active_car_label + ")"),
          };
          game_shell.set_post_race(sc_sum);
          populate_fh2_shell_career_events();
          sync_fh2_shell_and_map_state();
          if (!cfg.no_save) (void)fh2_session->save(nullptr);
          std::printf("[FH2] showcase finished: %s (won=%d, +%lld CR, +%d XP)\n",
                      sev ? sev->title.c_str() : "showcase", showcase_dir.player_won() ? 1 : 0,
                      static_cast<long long>(sc_cr), sc_xp);
        }
      }
      if (backend->update_streaming(p_now.x, p_now.z, 450.0) &&
          backend->visual_generation() != uploaded_world_gen) {
        uploaded_world_gen = backend->visual_generation();
        ground = backend->collision().ground() ? backend->collision().ground() : &fallback_ground;
        if (anim_world_loaded) {
          anim_world.invalidate_spectator_ground_cache();
          anim_world.invalidate_grass_ground_cache();
        }
        size_t new_tris = 0, new_tex = 0;
        std::string st_err;
        if (gpu_host.upload_world(*backend, mat_profile, has_mlp ? &mlp : nullptr, vfs, new_tris, new_tex, st_err)) {
          std::printf("[%s] stream-world: gen=%llu chunks=%zu tris=%zu textures=%zu at (%.0f, %.0f)\n",
                      badge.c_str(), static_cast<unsigned long long>(uploaded_world_gen), gpu_host.world_chunk_count(),
                      new_tris, new_tex, p_now.x, p_now.z);
        }
      }

      // Live Speed Trap & Speed Zone HUD banners driven directly from Fh2OpenWorldSession::last_speed_events()
      // (re-runnable for Personal Bests + Speed Zone completion/cancel events).
      if (!fh2_session->last_speed_events().empty()) {
        fh2_skill_chain.set_perk_max_mult_bonus(fh2_session->progression().perks().skill_chain_multiplier_bonus());
        bool speed_changed = false;
        for (const auto& sev : fh2_session->last_speed_events()) {
          if (sev.kind == freeroam::SpeedActivityEvent::kTrapTriggered) {
            const double kmh = sev.speed_mph * 1.609344;
            speed_trap_flash_timer = 0.45f;
            speed_trap_banner_timer = 4.0f;
            speed_trap_banner_kmh = kmh;
            speed_trap_banner_pb = sev.is_new_pb;
            speed_trap_banner_is_zone = false;
            speed_trap_banner_name = sev.label.empty() ? "SPEED TRAP" : sev.label;
            for (auto& trap : fh2_speed_traps) {
              if (trap.id == sev.id) {
                trap.triggered = true;
                trap.best_kmh = std::max(trap.best_kmh, kmh);
                particle_sys.trigger_speed_camera_flash(trap.gantry_pos);
                break;
              }
            }
            fh2_skill_chain.award_skill("SPEED TRAP", 1500, 0.50);
            speed_changed = true;
            std::printf("[FH2] speed-trap triggered: %s @ %.1f km/h%s\n", speed_trap_banner_name.c_str(), kmh,
                        sev.is_new_pb ? " (NEW PERSONAL BEST)" : "");
          } else if (sev.kind == freeroam::SpeedActivityEvent::kZoneCompleted) {
            const double kmh = sev.speed_mph * 1.609344;
            speed_trap_flash_timer = 0.45f;
            speed_trap_banner_timer = 4.5f;
            speed_trap_banner_kmh = kmh;
            speed_trap_banner_pb = sev.is_new_pb;
            speed_trap_banner_is_zone = true;
            speed_trap_banner_name = sev.label.empty() ? "SPEED ZONE" : sev.label;
            fh2_skill_chain.award_skill("SPEED ZONE", 2000, 0.60);
            speed_changed = true;
            std::printf("[FH2] speed-zone completed: %s @ %.1f km/h avg%s\n", speed_trap_banner_name.c_str(), kmh,
                        sev.is_new_pb ? " (NEW PERSONAL BEST)" : "");
          } else if (sev.kind == freeroam::SpeedActivityEvent::kZoneCancelled) {
            board_toast_timer = 3.0f;
            board_toast_title = "SPEED ZONE FAILED";
            board_toast_detail = sev.failed_off_road ? "OFF-ROAD FOR TOO LONG" : "LEFT SPEED ZONE CORRIDOR";
          }
        }
        if (speed_changed) {
          sync_fh2_shell_and_map_state();
          if (!cfg.no_save) (void)fh2_session->save(nullptr);
        }
      }

      // Live 315 Roads Discovered toast driven from Fh2OpenWorldSession::last_road_events().
      if (!fh2_session->last_road_events().empty()) {
        const auto hs = fh2_session->hud_summary();
        const auto& last_rev = fh2_session->last_road_events().back();
        board_toast_timer = 3.6f;
        board_toast_title = "ROAD DISCOVERED  (" + std::to_string(hs.roads_discovered) + " / " +
                            std::to_string(hs.roads_total) + ")";
        board_toast_detail =
            last_rev.road_name.empty() ? std::string("SOUTHERN EUROPE ROAD NETWORK") : upper_ascii(last_rev.road_name);
        std::printf("[FH2] road-discovered: %d/%d (%s)\n", hs.roads_discovered, hs.roads_total,
                    board_toast_detail.c_str());
      }

      // Live Car Challenges completion toast.
      {
        const size_t now_cc_done = fh2_session->car_challenges().total_completed();
        if (now_cc_done > prev_car_challenges_completed) {
          const size_t gained = now_cc_done - prev_car_challenges_completed;
          prev_car_challenges_completed = now_cc_done;
          board_toast_timer = 4.2f;
          board_toast_title = "CAR CHALLENGE COMPLETE!  +" + format_comma_int(int(gained * 1500u)) + " XP";
          board_toast_detail = upper_ascii(active_car_label) + "  //  " + std::to_string(now_cc_done) + " COMPLETED";
          sync_fh2_shell_and_map_state();
          if (!cfg.no_save) (void)fh2_session->save(nullptr);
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
            spawn_board_splinter_burst(bpos, pvel_f, float(gy));
            particle_sys.spawn_burst("sparkscollision", bpos, {0.0f, 1.0f, 0.0f}, pvel_f, 18, 1.25f, float(gy));
            particle_sys.spawn_burst("dust1", bpos, {0.0f, 1.0f, 0.0f}, pvel_f, 14, 1.10f, float(gy));
            prev_board_smashed[bi] = now_smashed[bi];

            board_toast_timer = 4.0f;
            if (boards[bi].kind == shift::games::fh2::Fh2BonusBoardKind::kFastTravel) {
              board_toast_title = "FAST TRAVEL DISCOUNT  -  BONUS BOARD SMASHED";
            } else {
              const int xp_val = (boards[bi].xp_value > 0) ? boards[bi].xp_value : 1000;
              board_toast_title = "+" + format_comma_int(xp_val) + " XP  -  BONUS BOARD SMASHED";
            }
            char bdet[96];
            std::snprintf(bdet, sizeof(bdet), "BOARDS SMASHED: %d / %d",
                          fh2_session->collectibles().boards_smashed(), fh2_session->collectibles().total_boards());
            board_toast_detail = bdet;

            fh2_skill_chain.set_perk_max_mult_bonus(fh2_session->progression().perks().skill_chain_multiplier_bonus());
            fh2_skill_chain.award_skill("BONUS BOARD", 1000, 0.50);
            sync_fh2_shell_and_map_state();
          }
        }
      }

      // Live Barn Find authentic 2-step proximity loop (FH2-27):
      // 1) First arrival within 180 m -> trigger Rumour ("BARN FIND RUMOUR IN AREA") without skipping straight to Found.
      // 2) Only once Rumour is active and player drives right up to real GameObjs.xml barn (< 30 m) -> Discover & Restore!
      {
        const auto& bdefs = fh2_session->collectibles().barn_defs();
        const auto& bstates = fh2_session->collectibles().barn_states();
        if (prev_barn_states.size() != bstates.size()) {
          prev_barn_states.clear();
          for (const auto& bs : bstates) prev_barn_states.push_back(bs.state);
        }
        bool barns_changed = false;
        for (size_t bi = 0; bi < bdefs.size() && bi < bstates.size(); ++bi) {
          const auto& bdef = bdefs[bi];
          auto cur_st = bstates[bi].state;
          const double bdist = std::hypot(p_now.x - bdef.position[0], p_now.z - bdef.position[2]);
          const double rdist = std::hypot(p_now.x - bdef.rumour_center[0], p_now.z - bdef.rumour_center[2]);
          if (cur_st == shift::games::fh2::Fh2BarnState::kNotSpawned ||
              cur_st == shift::games::fh2::Fh2BarnState::kPending) {
            if (std::min(bdist, rdist) < 180.0) {
              (void)fh2_session->collectibles().trigger_barn_rumour(bdef.id);
              cur_st = fh2_session->collectibles().barn_state(bdef.id);
            }
          } else if (cur_st == shift::games::fh2::Fh2BarnState::kRumour) {
            if (bdist < 30.0) {
              if (fh2_session->collectibles().discover_barn(bdef.id)) {
                (void)fh2_session->collectibles().begin_barn_restoration(bdef.id);
              }
              cur_st = fh2_session->collectibles().barn_state(bdef.id);
            }
          }
          if (bi < prev_barn_states.size() && cur_st != prev_barn_states[bi]) {
            const auto old_st = prev_barn_states[bi];
            prev_barn_states[bi] = cur_st;
            std::string car_lbl = resolve_car_label(bdef.car_media);
            if (car_lbl.empty()) car_lbl = bdef.car_name;
            if (static_cast<int>(old_st) < static_cast<int>(shift::games::fh2::Fh2BarnState::kRumour) &&
                cur_st == shift::games::fh2::Fh2BarnState::kRumour) {
              board_toast_timer = 4.5f;
              board_toast_title = "BARN FIND RUMOUR IN AREA";
              board_toast_detail = "SEARCH NEARBY BARNS TO DISCOVER A HIDDEN CLASSIC";
              barns_changed = true;
              std::printf("[FH2] barn-find rumour triggered: #%d\n", bdef.id);
            } else if (static_cast<int>(old_st) < static_cast<int>(shift::games::fh2::Fh2BarnState::kFound) &&
                       static_cast<int>(cur_st) >= static_cast<int>(shift::games::fh2::Fh2BarnState::kFound)) {
              board_toast_timer = 4.5f;
              board_toast_title = "BARN FIND DISCOVERED!";
              board_toast_detail = car_lbl + "  -  SENT TO HORIZON GARAGE FOR RESTORATION";
              barns_changed = true;
              std::printf("[FH2] barn-find discovered: #%d %s\n", bdef.id, car_lbl.c_str());
            } else if (old_st != shift::games::fh2::Fh2BarnState::kReady &&
                       cur_st == shift::games::fh2::Fh2BarnState::kReady) {
              board_toast_timer = 4.5f;
              board_toast_title = "BARN FIND RESTORED!";
              board_toast_detail = car_lbl + "  -  READY TO CLAIM IN GARAGE";
              barns_changed = true;
            }
          }
        }
        if (barns_changed) {
          populate_fh2_shell_barn_finds();
          sync_fh2_shell_and_map_state();
          if (!cfg.no_save) (void)fh2_session->save(nullptr);
        }
      }

      // Live FH2 Opening Sequence arrival check (FH2-21).
      if (fh2_intro_active && !fh2_session->opening().is_completed()) {
        if (fh2_intro_has_last_pos) {
          fh2_intro_driven_m += std::hypot(p_now.x - fh2_intro_last_pos.x, p_now.z - fh2_intro_last_pos.z);
        }
        fh2_intro_last_pos = p_now;
        fh2_intro_has_last_pos = true;
        bool arrived_festival = (fh2_intro_driven_m >= 280.0);
        if (!fh2_session->catalog().hubs.empty()) {
          const auto& nice_hub = fh2_session->catalog().hubs.front();
          if (std::hypot(p_now.x - nice_hub.position[0], p_now.z - nice_hub.position[2]) <= 65.0) {
            arrived_festival = true;
          }
        }
        if (arrived_festival && !fh2_intro_picker_opened && !cfg.headless && !game_shell.is_open()) {
          fh2_intro_picker_opened = true;
          populate_fh2_shell_starter_options();
          game_shell.open_starter_car_picker();
          std::printf("[FH2] intro-sequence: arrived at Nice Festival -> opening Starter Car picker\n");
        }
      }

      // Live FH2 4-Stage Championship progression & real points payout (20/16/14/12/10/8/6/4).
      if (fh2_session->championship().is_active() && !fh2_champ_stage_awarded && !fh2_champ_next_stage_ready &&
          racing_line) {
        const auto* rp0 = director.racer(0);
        bool stage_finished = (rp0 != nullptr && rp0->finished);
        if (!stage_finished && !racing_line->is_closed_circuit() && !racing_line->ai_line().points.empty()) {
          const auto& fin_pt = racing_line->ai_line().points.back();
          if (std::hypot(p_now.x - double(fin_pt.x), p_now.z - double(fin_pt.z)) <= 35.0) {
            stage_finished = true;
          }
        }
        if (stage_finished) {
          const int place = std::clamp(int(rp0 ? rp0->position : 1u), 1, 8);
          std::vector<int> ai_places;
          for (size_t ri = 1; ri < total_cars; ++ri) {
            if (const auto* rpi = director.racer(ri)) {
              ai_places.push_back(std::clamp(int(rpi->position), 1, 8));
            }
          }
          const int total_stages = std::max(1, int(fh2_session->championship().total_stages()));
          const auto payout = fh2_session->complete_championship_stage(place, ai_places);
          const bool has_next_stage = fh2_session->advance_championship_stage();
          char ctitle[160];
          char cdet[160];
          if (has_next_stage && !fh2_session->championship().is_championship_complete()) {
            fh2_champ_stage_awarded = false;
            fh2_champ_next_stage_ready = true;
            fh2_champ_last_completed_stage = payout.stage_index + 1;
            std::snprintf(ctitle, sizeof(ctitle), "STAGE %d/%d COMPLETE  //  NEXT STAGE READY",
                          fh2_champ_last_completed_stage, total_stages);
            std::snprintf(cdet, sizeof(cdet), "P%d (+%d PTS, +%s CR, +%s XP) - PRESS [X] OR [ENTER] FOR NEXT STAGE",
                          payout.place, payout.points_awarded, format_comma_int(int(payout.credits)).c_str(),
                          format_comma_int(payout.xp).c_str());
            board_toast_timer = 5.5f;
            board_toast_title = ctitle;
            board_toast_detail = cdet;
          } else {
            fh2_champ_stage_awarded = true;
            fh2_champ_next_stage_ready = false;
            const auto outcome = fh2_session->finalize_championship();
            if (outcome.finished) {
              if (outcome.trophy_awarded || outcome.won) {
                std::snprintf(ctitle, sizeof(ctitle), "CHAMPIONSHIP TROPHY WON!  //  P%d (%d PTS)",
                              outcome.final_position, outcome.player_points);
              } else {
                std::snprintf(ctitle, sizeof(ctitle), "CHAMPIONSHIP FINISHED P%d  (%d PTS)", outcome.final_position,
                              outcome.player_points);
              }
              std::snprintf(cdet, sizeof(cdet), "CHAMPIONSHIP BONUS +%s CR  //  +%s XP",
                            format_comma_int(int(outcome.bonus_credits)).c_str(),
                            format_comma_int(outcome.bonus_xp).c_str());
              board_toast_timer = 5.5f;
              board_toast_title = ctitle;
              board_toast_detail = cdet;
            }
          }
          populate_fh2_shell_career_events();
          sync_fh2_shell_and_map_state();
          if (!cfg.no_save) (void)fh2_session->save(nullptr);
          std::printf("[FH2] championship stage %d/%d completed: place=%d pts=+%d cr=+%lld xp=+%d next=%d\n",
                      payout.stage_index + 1, total_stages, payout.place, payout.points_awarded,
                      static_cast<long long>(payout.credits), payout.xp, fh2_champ_next_stage_ready ? 1 : 0);
        }
      }

      // Live FH2 Bucket List tracking & pass/fail toast (FH2-25).
      {
        const double bl_speed_kmh = std::fabs(vehicles[0]->speed()) * 3.6;
        if (fh2_session->bucket_list().is_active()) {
          fh2_bl_was_active = true;
          fh2_bl_active_id = fh2_session->bucket_list().active_id();
          fh2_bl_peak_kmh = std::max(fh2_bl_peak_kmh, bl_speed_kmh);
        } else if (fh2_bl_was_active) {
          fh2_bl_was_active = false;
          const auto bl_st = fh2_session->bucket_list().status();
          const auto* bdef = fh2_session->catalog().find_bucket_list(fh2_bl_active_id);
          if (bl_st == shift::games::fh2::Fh2BucketListStatus::kPassed) {
            board_toast_timer = 4.5f;
            board_toast_title = "BUCKET LIST COMPLETE!";
            if (bdef) {
              board_toast_detail = bdef->name + "  -  +" + format_comma_int(int(bdef->reward_credits)) + " CR  //  +" +
                                   format_comma_int(bdef->reward_xp) + " XP";
            } else {
              board_toast_detail = "CHALLENGE PASSED  -  CR & XP AWARDED";
            }
            populate_fh2_shell_career_events();
            sync_fh2_shell_and_map_state();
            if (!cfg.no_save) (void)fh2_session->save(nullptr);
          } else if (bl_st == shift::games::fh2::Fh2BucketListStatus::kFailed) {
            board_toast_timer = 4.0f;
            board_toast_title = "BUCKET LIST FAILED";
            board_toast_detail = "TIME EXPIRED  -  SELECT FROM HORIZON EVENTS TO RETRY";
          }
        }
      }

      // Live FH2 physical Head-to-Head duel completion & +5,000 CR / +1,500 XP payout (FH2-19).
      if (fh2_h2h.finished()) {
        const bool won = fh2_h2h.player_won();
        const std::string rival_nm = fh2_h2h.rival_name();
        const int64_t stake = fh2_h2h.stake_cr();
        fh2_h2h.reset();
        fh2_map_waypoint_active = false;
        fh2_session->navigation().clear_gps();
        if (won) {
          fh2_session->progression().add_credits(stake, true);
          (void)fh2_session->progression().add_xp(1500, true);
          (void)fh2_session->progression().record_sponsor_action("h2h", 1);
          sync_fh2_shell_and_map_state();
          if (!cfg.no_save) (void)fh2_session->save(nullptr);
          board_toast_timer = 4.5f;
          board_toast_title = "HEAD-TO-HEAD VICTORY!  +" + format_comma_int(int(stake)) + " CR  //  +1,500 XP";
          board_toast_detail = "DEFEATED " + rival_nm + " TO THE FINISH LINE";
          std::printf("[FH2] head-to-head WON vs %s (+%lld CR, +1500 XP)\n", rival_nm.c_str(),
                      static_cast<long long>(stake));
        } else {
          board_toast_timer = 4.0f;
          board_toast_title = "HEAD-TO-HEAD DEFEAT";
          board_toast_detail = rival_nm + " REACHED THE FINISH FIRST";
          std::printf("[FH2] head-to-head LOST vs %s\n", rival_nm.c_str());
        }
      }

      // Live FH2 Car Meet Showdown completion via Fh2CarMeetManager::complete_showdown().
      if (fh2_showdown.active) {
        fh2_showdown.elapsed_s += drive::Vehicle::kStep;
        const double sd_dist = std::hypot(p_now.x - fh2_showdown.finish_pos[0], p_now.z - fh2_showdown.finish_pos[2]);
        if (sd_dist <= 30.0) {
          fh2_showdown.active = false;
          fh2_map_waypoint_active = false;
          fh2_session->navigation().clear_gps();
          const auto sd_res = fh2_session->car_meets().complete_showdown(
              fh2_showdown.elapsed_s, fh2_session->progression().perks().credits_multiplier(),
              fh2_session->progression().perks().xp_multiplier(),
              fh2_session->progression().perks().car_meet_perk_active());
          if (sd_res.reward_credits > 0) fh2_session->progression().add_credits(sd_res.reward_credits, false);
          if (sd_res.reward_xp > 0) (void)fh2_session->progression().add_xp(sd_res.reward_xp, false);
          board_toast_timer = 4.5f;
          board_toast_title = sd_res.player_won ? "CAR MEET SHOWDOWN VICTORY!" : "CAR MEET SHOWDOWN FINISHED";
          char sdbuf[160];
          std::snprintf(sdbuf, sizeof(sdbuf), "TIME %.2FS VS %.2FS  //  +%s CR  //  +%s XP", sd_res.player_time_s,
                        sd_res.opponent_time_s, format_comma_int(int(sd_res.reward_credits)).c_str(),
                        format_comma_int(sd_res.reward_xp).c_str());
          board_toast_detail = sdbuf;
          sync_fh2_shell_and_map_state();
          if (!cfg.no_save) (void)fh2_session->save(nullptr);
          std::printf("[FH2] car-meet showdown finished: won=%d time=%.2fs (+%lld CR, +%d XP)\n",
                      sd_res.player_won ? 1 : 0, sd_res.player_time_s, static_cast<long long>(sd_res.reward_credits),
                      sd_res.reward_xp);
        }
      }

      // Live Fast & Furious standalone campaign event completion (FH2-36).
      if (fh2_fnf_active && !fh2_session->fnf_events().empty()) {
        const auto* rp0 = racing_line ? director.racer(0) : nullptr;
        bool fnf_done = (rp0 != nullptr && rp0->finished);
        if (!fnf_done && fh2_fnf_has_finish) {
          if (std::hypot(p_now.x - fh2_fnf_finish_pos[0], p_now.z - fh2_fnf_finish_pos[2]) <= 35.0) {
            fnf_done = true;
          }
        }
        if (fnf_done) {
          fh2_fnf_active = false;
          fh2_fnf_has_finish = false;
          fh2_map_waypoint_active = false;
          fh2_session->navigation().clear_gps();
          if (fh2_session->complete_fnf_event(fh2_fnf_event_idx)) {
            const size_t fi = size_t(std::clamp(fh2_fnf_event_idx, 0, int(fh2_session->fnf_events().size()) - 1));
            const auto& fev = fh2_session->fnf_events()[fi];
            board_toast_timer = 5.0f;
            board_toast_title = "FAST & FURIOUS EVENT COMPLETE!  +" + format_comma_int(int(fev.reward_cr)) + " CR";
            board_toast_detail = upper_ascii(fev.title) + "  -  HERO CAR AWARDED TO GARAGE";
            sync_fh2_garage_ownership_to_shell();
            populate_fh2_shell_career_events();
            sync_fh2_shell_and_map_state();
            if (!cfg.no_save) (void)fh2_session->save(nullptr);
            std::printf("[FH2] fnf event completed: #%d '%s' (+%lld CR)\n", fh2_fnf_event_idx + 1, fev.title.c_str(),
                        static_cast<long long>(fev.reward_cr));
          }
        }
      }
    } else if (fm3_session && mlp_provider) {
      (void)fm3_session->step(drive::Vehicle::kStep, mut_ptrs, consumables);
    }

    // Credit banked FH2 Skill Chain from Fh2SkillChainTracker, tick HUD timers, and advance splinter debris.
    if (is_fh2 && !showroom_mode && !vehicles.empty()) {
      const float step_dt_f = float(drive::Vehicle::kStep);
      if (pending_skill_bank.banked && pending_skill_bank.base_score > 0) {
        int xp_awarded = 0;
        int64_t banked_pts = pending_skill_bank.total_banked_score;
        int sp_earned = 0;
        if (fh2_session) {
          const auto bank_res = fh2_session->progression().bank_skill_chain(
              pending_skill_bank.base_score, pending_skill_bank.base_multiplier, pending_skill_bank.skill_song_active);
          (void)fh2_session->progression().record_sponsor_action("skills", 1);
          xp_awarded = bank_res.xp_awarded;
          banked_pts = bank_res.banked_points;
          sp_earned = bank_res.skill_points_earned;
          sync_fh2_shell_and_map_state();
          if (!cfg.no_save) (void)fh2_session->save(nullptr);
        } else {
          xp_awarded = std::max(50, int(banked_pts / 10));
        }
        fh2_skill_chain.banked_toast_timer = 2.5f;
        fh2_skill_chain.banked_toast_title = "SKILL CHAIN BANKED!  +" + format_comma_int(xp_awarded) + " XP";
        fh2_skill_chain.banked_toast_detail =
            format_comma_int(int(banked_pts)) + " SKILL PTS" +
            (sp_earned > 0 ? ("  -  +" + std::to_string(sp_earned) + " SKILL POINT") : "");
        std::printf("[FH2] skill-chain banked: %lld pts -> +%d XP (+%d SP)\n", static_cast<long long>(banked_pts),
                    xp_awarded, sp_earned);
      }

      if (speed_trap_flash_timer > 0.0f) speed_trap_flash_timer = std::max(0.0f, speed_trap_flash_timer - step_dt_f);
      if (speed_trap_banner_timer > 0.0f) speed_trap_banner_timer = std::max(0.0f, speed_trap_banner_timer - step_dt_f);
      if (board_toast_timer > 0.0f) board_toast_timer = std::max(0.0f, board_toast_timer - step_dt_f);
      if (fast_travel_banner_timer > 0.0f) {
        fast_travel_banner_timer = std::max(0.0f, fast_travel_banner_timer - step_dt_f);
      }

      advance_board_debris_impl(board_debris, step_dt_f);
    }

    if (!showroom_mode && !vehicles.empty()) {
      const drive::Vec3 p_emit = vehicles[0]->position();
      particle_sys.update_world_emitters({float(p_emit.x), float(p_emit.y), float(p_emit.z)},
                                         float(tod_clock.hour()), float(drive::Vehicle::kStep));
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
    if (is_fh2 && fh2_h2h.active() && fh2_h2h.rival_vehicle()) {
      const auto* rv = fh2_h2h.rival_vehicle();
      const auto p = rv->position();
      const auto fwd = drive::rotate(rv->orientation(), drive::Vec3{0.0, 0.0, 1.0});
      MinimapCarMarker rm{};
      rm.world_x = p.x;
      rm.world_z = p.z;
      rm.heading_rad = std::atan2(fwd.x, fwd.z);
      rm.is_player = false;
      rm.color_rgba = ui::rgba(236, 48, 192, 255);
      markers.push_back(rm);
    }
    return markers;
  };

  MultiGameAudioHost audio_host;
  auto load_engine_audio_for_car = [&](std::string_view media_name, double redline_rpm) -> bool {
    int cylinder_count = 0;
    char aspiration_code = 'N';
    bool is_rotary = false;
    if (catalog && !media_name.empty()) {
      std::string lookup(media_name);
      if (lower_ascii(lookup).ends_with("_slod") && lookup.size() > 5u) {
        lookup.resize(lookup.size() - 5u);
      }
      if (const auto* c = catalog->find_car_by_media(lookup)) {
        cylinder_count = static_cast<int>(c->cylinder_count);
        if (c->aspiration_code != '\0') {
          aspiration_code = c->aspiration_code;
        }
        is_rotary = c->is_rotary;
      }
    }
    return audio_host.load_car_engine_bank(media_name, redline_rpm, cylinder_count, aspiration_code, is_rotary);
  };
  const bool start_muted = !cfg.sound;
  if (audio_host.init(vfs, game_id, start_muted, cfg.headless, nullptr)) {
    (void)load_engine_audio_for_car(car_stats.media_name, vehicles[0]->params().redline_rpm);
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
    if (field_fx.size() < total_cars) field_fx.resize(total_cars);
    std::vector<GpuCarPose> poses;
    poses.reserve(total_cars + 24u);
    const std::vector<ReplayCarPose> replay_cars = replay_dir.is_active() ? replay_dir.evaluate_cars()
                                                                          : std::vector<ReplayCarPose>{};
    const double cur_hour = has_tod ? tod_clock.hour() : cfg.hour;
    double wrapped_hour = std::fmod(cur_hour, 24.0);
    if (wrapped_hour < 0.0) wrapped_hour += 24.0;
    const bool has_switch_curve = has_tod && (tod_system.active_preset(tod_clock).curves.count("SwitchOnLights") > 0);
    const bool dusk_or_night =
        has_switch_curve ? (tod_state.switch_on_lights > 0.15f)
                         : (has_tod ? (tod_state.switch_on_lights > 0.15f || tod_state.is_moon ||
                                       tod_state.night_color_grade > 0.25f || wrapped_hour < 6.5 || wrapped_hour > 18.0)
                                    : (wrapped_hour < 6.5 || wrapped_hour > 18.0 ||
                                       (is_fm4 && (tod_preset == world::IblTodPreset::kDusk ||
                                                   tod_preset == world::IblTodPreset::kNight))));
    const bool night_lights = dusk_or_night || (has_tod && tod_state.night_color_grade > 0.25f) ||
                              (sky_sample.sun_direction[1] < 0.08f);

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

    if (is_fh2 && !showroom_mode && !vehicles.empty()) {
      const drive::Vec3 ppos = vehicles[0]->position();

      auto append_fh2_road_car = [&](const drive::Vec3& pos, const drive::Quat& ori, double steer_angle,
                                     double wheel_spin, bool braking, size_t asset_idx,
                                     const std::array<float, 3>& paint) {
        const double dx = pos.x - ppos.x;
        const double dz = pos.z - ppos.z;
        if (dx * dx + dz * dz > 360.0 * 360.0) return;

        GpuCarPose p{};
        p.position = pos;
        p.orientation = ori;
        p.asset_index = asset_idx;
        p.paint = paint;
        const float spin_f = float(wheel_spin);
        const float steer_f = float(steer_angle);
        for (size_t wi = 0; wi < 4; ++wi) {
          p.wheels[wi].local_centre = {float(base_params.wheel_centres[wi].x), float(base_params.wheel_centres[wi].y),
                                       float(base_params.wheel_centres[wi].z)};
          p.wheels[wi].steer_rad = (wi < 2) ? steer_f : 0.0f;
          p.wheels[wi].spin_rad = spin_f;
          p.wheels[wi].radius = float(base_params.tyre_radius[wi]);
          p.wheels[wi].right_side = (wi == 1 || wi == 3);
        }
        p.steer_wheel_rad = steer_f * 2.2f;
        p.headlights_on = night_lights;
        p.brake_lights_on = braking;
        p.reverse_lights_on = false;
        p.is_cockpit_view = false;
        poses.push_back(p);
      };

      // 14 active Anthem.nav multi-model AI traffic vehicles (5 distinct real .carbin road cars + distinct paints).
      for (const auto& t : fh2_road_ai.traffic()) {
        if (!t.active) continue;
        const size_t aidx = traffic_asset_indices.empty()
                                ? player_asset_idx
                                : traffic_asset_indices[t.asset_slot % traffic_asset_indices.size()];
        append_fh2_road_car(t.position, t.orientation, t.steer_angle, t.wheel_spin, t.braking, aidx, t.paint);
      }

      // 6 roaming Horizon Drivatars (5 distinct real .carbin sports/supercars + authentic OEM paints).
      for (const auto& dr : fh2_road_ai.drivatars()) {
        if (!dr.active) continue;
        size_t aidx = player_asset_idx;
        std::string_view drivatar_media;
        if (!drivatar_asset_indices.empty()) {
          const size_t slot = dr.asset_slot % drivatar_asset_indices.size();
          aidx = drivatar_asset_indices[slot];
          if (slot < drivatar_asset_media.size()) drivatar_media = drivatar_asset_media[slot];
        } else if (!traffic_asset_indices.empty()) {
          const size_t slot = dr.asset_slot % traffic_asset_indices.size();
          aidx = traffic_asset_indices[slot];
          if (slot < traffic_asset_media.size()) drivatar_media = traffic_asset_media[slot];
        }
        const std::array<float, 3> drivatar_paint =
            resolve_oem_paint_for_car(catalog.get(), drivatar_media, dr.paint);
        append_fh2_road_car(dr.position, dr.orientation, dr.steer_angle, dr.wheel_spin, dr.braking, aidx,
                            drivatar_paint);
      }

      // Physical Head-to-Head duel rival car (real drive::Vehicle using a loaded Drivatar .carbin model).
      if (fh2_h2h.active() && fh2_h2h.rival_vehicle()) {
        auto hp = make_gpu_car_pose(*fh2_h2h.rival_vehicle(), fh2_h2h_rival_paint, fh2_h2h_rival_asset_idx);
        hp.headlights_on = night_lights;
        hp.brake_lights_on = (fh2_h2h.rival_vehicle()->shaped_input().brake > 0.15);
        hp.steer_wheel_rad = float(fh2_h2h.rival_vehicle()->shaped_input().steer) * 2.2f;
        hp.is_cockpit_view = false;
        poses.push_back(hp);
      }

      // Parked Horizon Car Meet showcase cars (5 distinct OEM-painted cars in a roadside fan arc).
      if (fh2_car_meet_active && !fh2_car_meet_cars.empty()) {
        for (const auto& sc : fh2_car_meet_cars) {
          append_fh2_road_car(sc.position, sc.orientation, 0.0, 0.0, false, sc.asset_index, sc.paint);
        }
      }

      // Publish visible FH2 roadside Speed Trap gantries within 500 m of player.
      std::vector<SpeedTrapGpuPose> visible_traps;
      visible_traps.reserve(fh2_speed_traps.size());
      for (const auto& trap : fh2_speed_traps) {
        const double dx = double(trap.gantry_pos[0]) - ppos.x;
        const double dz = double(trap.gantry_pos[2]) - ppos.z;
        if (dx * dx + dz * dz > 500.0 * 500.0) continue;
        visible_traps.push_back(SpeedTrapGpuPose{trap.gantry_pos, trap.yaw_rad, trap.triggered});
      }
      gpu_host.set_speed_traps(visible_traps);

      // Update live regional PostProcessingZones grading + Mediterranean ocean plane every frame.
      sync_fh2_ocean_and_post_zone(/*log_startup=*/false);

      if (fh2_session) {
        // Publish ALL visible unsmashed real GameObjs.xml FH2 bonus boards within 300 m of player.
        std::vector<BonusBoardPose> visible_boards;
        const auto& boards = fh2_session->catalog().bonus_boards;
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
          const float yaw =
              (std::fabs(boards[bi].yaw_rad) > 1e-4) ? float(boards[bi].yaw_rad) : std::fmod(float(boards[bi].id) * 1.13f, 6.2831853f);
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
          const auto* sev = showcase_dir.active_event();
          const drive::Vec3 pfwd = drive::rotate(vehicles[0]->orientation(), {0.0, 0.0, 1.0});
          const float player_yaw = std::atan2(float(pfwd.x), float(pfwd.z));
          ShowcaseRivalGpuPose sr{};
          sr.active = true;
          const bool rpose_valid = std::isfinite(rpose.pos[0]) && std::isfinite(rpose.pos[1]) &&
                                   std::isfinite(rpose.pos[2]) &&
                                   (std::fabs(rpose.pos[0]) > 1e-3f || std::fabs(rpose.pos[2]) > 1e-3f);
          const double rdist_xz = rpose_valid
                                      ? std::hypot(double(rpose.pos[0]) - ppos.x, double(rpose.pos[2]) - ppos.z)
                                      : 1e9;
          if (rpose_valid && rdist_xz <= 450.0) {
            // Keep the showcase rival framed ahead of the player on launch while following its .fcx motion.
            const float dx_r = rpose.pos[0] - float(ppos.x);
            const float dz_r = rpose.pos[2] - float(ppos.z);
            const float fwd_proj = dx_r * float(pfwd.x) + dz_r * float(pfwd.z);
            const float lead_boost = (fwd_proj < 48.0f) ? (48.0f - fwd_proj) : 0.0f;
            sr.position = {rpose.pos[0] + float(pfwd.x) * lead_boost, rpose.pos[1],
                           rpose.pos[2] + float(pfwd.z) * lead_boost};
            if (sev && sev->slug == "train") {
              const float rx_right = float(pfwd.z);
              const float rz_right = -float(pfwd.x);
              sr.position[0] += rx_right * 16.0f;
              sr.position[2] += rz_right * 16.0f;
              double gy = double(sr.position[1]);
              if (backend->collision().sample_height(double(sr.position[0]), double(sr.position[2]), gy)) {
                sr.position[1] = float(gy);
              }
            } else {
              sr.position[1] = std::min(sr.position[1], float(ppos.y) + 16.0f);
            }
            sr.yaw_rad = std::isfinite(rpose.yaw_rad) ? rpose.yaw_rad : player_yaw;
            sr.pitch_rad = std::isfinite(rpose.pitch_rad) ? rpose.pitch_rad : 0.0f;
            sr.roll_rad = std::isfinite(rpose.roll_rad) ? rpose.roll_rad : 0.0f;
          } else {
            // Smooth forward escort fallback when the .fcx world position is off-hub.
            const float alt_off = (sev && sev->slug == "train") ? 0.0f : 10.8f;
            sr.position = {float(ppos.x) + float(pfwd.x) * 76.0f,
                           float(ppos.y) + alt_off + ((alt_off > 0.0f) ? (std::sin(float(vfx_time) * 0.9f) * 1.1f) : 0.0f),
                           float(ppos.z) + float(pfwd.z) * 76.0f};
            sr.yaw_rad = player_yaw + 0.12f;
            sr.pitch_rad = -0.05f + rpose.pitch_rad * 0.20f;
            sr.roll_rad = (alt_off > 0.0f) ? (0.18f * std::sin(float(vfx_time) * 0.8f)) : 0.0f;
          }
          sr.scale = (sev && sev->rival_scale > 0.1f) ? std::clamp(sev->rival_scale * 0.45f, 1.0f, 3.0f) : 1.15f;
          gpu_host.set_showcase_rival(sr);
        } else {
          if (gpu_host.has_showcase_pgeo_model()) {
            gpu_host.clear_showcase_pgeo_model();
          }
          gpu_host.set_showcase_rival(ShowcaseRivalGpuPose{});
        }
      }
    } else {
      gpu_host.set_speed_traps({});
      gpu_host.set_regional_grading(RegionalGradingParams{});
      gpu_host.set_ocean_plane(false, -100.0f);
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

    if (has_tod) {
      gpu_host.set_moon_phase(tod_clock.moon_phase());
    }
    if (has_tod && has_fh2_lut) {
      gpu_host.set_external_post_lut_active(true);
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
  std::vector<CheckpointArchGpuPose> frame_checkpoints;
  std::vector<world::SkidVertex> gps_ribbon_tris;
  std::vector<world::ParticleSprite> alpha_sprites;
  std::vector<world::ParticleSprite> add_sprites;
  std::vector<world::DebrisVertex> debris_tris;
  std::vector<world::DebrisVertex> anim_debris;
  std::vector<world::SpectatorVertex> spec_verts;
  std::vector<std::array<float, 4>> spec_shadows;
  auto push_frame_vfx = [&](const std::array<float, 3>& cam_eye, float sim_time_s) {
    skid_sys.build_geometry(asphalt_skids, rut_skids);
    particle_sys.build_sprites(cam_eye, alpha_sprites, add_sprites);
    if (!board_debris.empty()) {
      alpha_sprites.reserve(alpha_sprites.size() + board_debris.size());
      add_sprites.reserve(add_sprites.size() + board_debris.size() / 2u + 1u);
      for (const auto& bp : board_debris) {
        const float t = std::clamp(bp.age / std::max(bp.life, 0.01f), 0.0f, 1.0f);
        const float fade = (t < 0.65f) ? 1.0f : std::clamp((1.0f - t) / 0.35f, 0.0f, 1.0f);
        world::ParticleSprite sp{};
        sp.pos = bp.pos;
        sp.vel = bp.vel;
        sp.size_x = bp.size_x;
        sp.size_y = bp.size_y;
        sp.spin_rad = bp.spin;
        sp.soft_depth_m = 0.0f;
        if (bp.is_gold) {
          sp.rgba = {1.0f, 0.80f, 0.16f, 0.96f * fade};
        } else {
          sp.rgba = {0.76f, 0.54f, 0.28f, 0.94f * fade};
        }
        sp.additive = false;
        sp.velocity_aligned = false;
        alpha_sprites.push_back(sp);

        if (bp.is_gold && t < 0.72f) {
          world::ParticleSprite gl = sp;
          gl.size_x = bp.size_x * 0.70f;
          gl.size_y = bp.size_y * 0.85f;
          gl.rgba = {1.0f, 0.92f, 0.48f, 0.72f * fade};
          gl.additive = true;
          add_sprites.push_back(gl);
        }
      }
    }

    frame_checkpoints.clear();
    gps_ribbon_tris.clear();
    if (is_fh2 && !showroom_mode && !vehicles.empty()) {
      if (fh2_map_waypoint_active && !fh2_h2h.active()) {
        const drive::Vec3 vp = vehicles[0]->position();
        if (std::hypot(vp.x - fh2_map_waypoint_pos[0], vp.z - fh2_map_waypoint_pos[2]) < 35.0) {
          fh2_map_waypoint_active = false;
        }
      }
      const bool active_event_mode =
          (total_cars > 1u) || (mode_lo == "race") || (mode_lo == "championship") || (mode_lo == "showcase") ||
          (mode_lo == "bucketlist") || showcase_dir.active() || fh2_intro_active ||
          (fh2_session && (fh2_session->championship().is_active() || fh2_session->bucket_list().is_active()));
      const bool suppress_free_roam_ribbon =
          photo_mode.active() || (!active_event_mode && !fh2_map_waypoint_active && !fh2_h2h.active());
      CheckpointArchGpuPose h2h_fin_arch{};
      const CheckpointArchGpuPose* h2h_arch_ptr = nullptr;
      if (fh2_h2h.active()) {
        const drive::Vec3 hfin = fh2_h2h.finish_pos();
        double fin_y = hfin.y;
        (void)backend->collision().sample_height(hfin.x, hfin.z, fin_y);
        h2h_fin_arch.center = {float(hfin.x), float(fin_y), float(hfin.z)};
        h2h_fin_arch.heading_rad = float(fh2_h2h.finish_heading_rad());
        h2h_fin_arch.width_m = 16.0f;
        h2h_fin_arch.accent_rgb = {0.96f, 0.16f, 0.78f};  // Vivid Horizon Head-to-Head Magenta
        h2h_fin_arch.is_finish = true;
        h2h_arch_ptr = &h2h_fin_arch;
      }
      build_fh2_checkpoints_and_gps(*vehicles[0], backend->collision(), racing_line, fh2_session.get(),
                                    active_event_mode, mode_lo, fh2_map_waypoint_active, fh2_map_waypoint_pos,
                                    suppress_free_roam_ribbon, float(vfx_time), frame_checkpoints, gps_ribbon_tris,
                                    alpha_sprites, add_sprites, h2h_arch_ptr);
    }

    gpu_host.set_vfx(asphalt_skids, rut_skids, alpha_sprites, add_sprites, particle_sys.used_textures());
    gpu_host.set_checkpoints(frame_checkpoints);
    gpu_host.set_gps_ribbon(gps_ribbon_tris);

    debris_tris.clear();
    if (smash_world_loaded && !showroom_mode) {
      smash_world.build_debris_mesh(debris_tris);
    }
    if (anim_world_loaded && !showroom_mode) {
      spec_verts.clear();
      spec_shadows.clear();
      anim_world.build_spectator_mesh(cam_eye[0], cam_eye[1], cam_eye[2], sim_time_s, ground, spec_verts,
                                      &spec_shadows);
      gpu_host.set_spectator_mesh(spec_verts, spec_shadows);

      anim_debris.clear();
      anim_world.build_mesh(cam_eye[0], cam_eye[1], cam_eye[2], sim_time_s, ground, anim_debris, true, false);
      if (!anim_debris.empty()) {
        debris_tris.insert(debris_tris.end(), anim_debris.begin(), anim_debris.end());
      }
    }
    gpu_host.set_debris_mesh(debris_tris);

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
      const size_t node_count = rl.vertices.size() / 2u;
      std::vector<float> node_arc_s(node_count, 0.0f);
      for (size_t k = 1; k < node_count; ++k) {
        const auto& l0 = rl.vertices[(k - 1u) * 2u + 0u].pos;
        const auto& r0 = rl.vertices[(k - 1u) * 2u + 1u].pos;
        const auto& l1 = rl.vertices[k * 2u + 0u].pos;
        const auto& r1 = rl.vertices[k * 2u + 1u].pos;
        const float dx = 0.5f * (l1[0] + r1[0]) - 0.5f * (l0[0] + r0[0]);
        const float dy = 0.5f * (l1[1] + r1[1]) - 0.5f * (l0[1] + r0[1]);
        const float dz = 0.5f * (l1[2] + r1[2]) - 0.5f * (l0[2] + r0[2]);
        node_arc_s[k] = node_arc_s[k - 1u] + std::sqrt(dx * dx + dy * dy + dz * dz);
      }
      racing_line_verts.reserve(rl.indices.size());
      for (uint32_t idx : rl.indices) {
        if (idx >= rl.vertices.size()) continue;
        const auto& rv = rl.vertices[idx];
        const size_t node_i = size_t(idx / 2u);
        const float lat_u = (idx & 1u) ? 1.0f : -1.0f;
        const float arc_s = (node_i < node_arc_s.size()) ? node_arc_s[node_i] : 0.0f;
        world::SkidVertex sv{};
        sv.pos = rv.pos;
        sv.normal = {0.0f, 1.0f, 0.0f};
        sv.uv = {lat_u, arc_s};
        sv.rgba[0] = uint8_t(std::clamp(rv.rgba[0] * 255.0f, 0.0f, 255.0f));
        sv.rgba[1] = uint8_t(std::clamp(rv.rgba[1] * 255.0f, 0.0f, 255.0f));
        sv.rgba[2] = uint8_t(std::clamp(rv.rgba[2] * 255.0f, 0.0f, 255.0f));
        sv.rgba[3] = uint8_t(std::clamp(rv.rgba[3] * 255.0f, 0.0f, 255.0f));
        racing_line_verts.push_back(sv);
      }
    }
    gpu_host.set_racing_line(racing_line_verts);
  };

  auto build_fh2_retail_menu_ctx = [&](double anim_time_sec) -> Fh2RetailMenuContext {
    Fh2RetailMenuContext mctx{};
    mctx.hub_name = active_fh2_hub_name();
    mctx.car_name = active_car_label;
    mctx.car_pi = game_shell.active_car_pi();
    mctx.car_class = MultiGameShell::class_letter_for_pi(game_id, mctx.car_pi);
    mctx.player_name = "HORIZON DRIVER";
    mctx.credits = fh2_session ? fh2_session->progression().credits() : int64_t(game_shell.credits());
    mctx.driver_level = fh2_session ? fh2_session->progression().driver_level() : int(game_shell.driver_level());
    mctx.anim_time = anim_time_sec;
    mctx.lang = canonical_lang;
    mctx.vfs = &vfs;
    mctx.loc = &loc;
    mctx.pause_tab = game_shell.fh2_pause_tab();
    mctx.pause_tile = int(game_shell.main_cursor());
    mctx.pending_wheelspins = game_shell.context().fh2_pending_wheelspins;
    mctx.last_wheelspin_label = game_shell.context().fh2_last_wheelspin_label;
    mctx.post_race = &game_shell.post_race();

    mctx.speed_traps_cleared = 0;
    mctx.speed_traps_total = int(fh2_speed_traps.size());

    if (!vehicles.empty()) {
      const drive::Vec3 vp = vehicles[0]->position();
      mctx.map_player_x = float(vp.x);
      mctx.map_player_z = float(vp.z);
    }
    if (fh2_session) {
      const auto hs = fh2_session->hud_summary();
      const auto& cat = fh2_session->catalog();
      const auto* st = fh2_session->collectibles().speed_tracker();
      mctx.wristband_tier = std::max(1, fh2_session->progression().wristband_tier() + 1);
      mctx.boards_smashed = hs.bonus_boards_smashed;
      mctx.boards_total = std::max(1, fh2_session->collectibles().total_boards());
      mctx.barns_found = hs.barns_collected;
      mctx.barns_total = std::max(1, fh2_session->collectibles().total_barns());
      mctx.speed_traps_cleared = int(hs.speed_traps_cleared);
      mctx.speed_traps_total = int(cat.speed_activities.traps.size());
      const int64_t ft_cost = fh2_session->fast_travel_cost_cr();
      mctx.fast_travel_free = (ft_cost <= 0) || (hs.fast_travel_boards_smashed >= 50);
      mctx.fast_travel_cost_cr = mctx.fast_travel_free ? 0 : ft_cost;
      if (fh2_session->navigation().ready() && !fh2_session->navigation().roads().roads().empty()) {
        mctx.nav_roads = &fh2_session->navigation().roads();
      }
      if (fh2_session->navigation().gps_navigator().active()) {
        fh2_session->navigation().gps_navigator().remaining_polyline(mctx.gps_route, 4000.0);
      }

      // Populate full map POI set: 6 hubs + Festival Hub, 27 speed traps, 12 speed zones,
      // 10 barn finds, 150 real GameObjs.xml bonus boards, and 30 bucket lists.
      const auto& hub_prog = fh2_session->road_trip().hub_progress();
      const auto& barn_defs = fh2_session->collectibles().barn_defs();
      const auto& barn_states = fh2_session->collectibles().barn_states();
      const auto& boards = cat.bonus_boards;
      const auto& smashed = fh2_session->collectibles().board_smashed_flags();
      mctx.map_pois.reserve(cat.hubs.size() + 1u + cat.speed_activities.traps.size() +
                            cat.speed_activities.zones.size() + barn_defs.size() + boards.size() +
                            cat.bucket_lists.size());
      bool has_festival_anchor_poi = false;
      for (size_t hi = 0; hi < cat.hubs.size(); ++hi) {
        const auto& hub = cat.hubs[hi];
        Fh2RetailMapPoi poi{};
        poi.x = hub.position[0];
        poi.z = hub.position[2];
        poi.kind = hub.is_festival_central ? 6u : 0u;
        poi.completed = (hi < hub_prog.size() && hub_prog[hi].visited);
        poi.label = resolve_localized_text(hub.display_name, hub.display_name);
        if (std::hypot(hub.position[0] - shift::games::fh2::Fh2Catalog::kFestivalHubAnchor[0],
                       hub.position[2] - shift::games::fh2::Fh2Catalog::kFestivalHubAnchor[2]) < 120.0) {
          has_festival_anchor_poi = true;
        }
        mctx.map_pois.push_back(std::move(poi));
      }
      if (!has_festival_anchor_poi) {
        Fh2RetailMapPoi fest{};
        fest.x = shift::games::fh2::Fh2Catalog::kFestivalHubAnchor[0];
        fest.z = shift::games::fh2::Fh2Catalog::kFestivalHubAnchor[2];
        fest.kind = 6u;
        fest.completed = false;
        fest.label = "Horizon Festival";
        mctx.map_pois.push_back(std::move(fest));
      }
      for (const auto& t : cat.speed_activities.traps) {
        Fh2RetailMapPoi poi{};
        poi.x = t.gate.center[0];
        poi.z = t.gate.center[2];
        poi.kind = 1u;
        poi.completed = (st != nullptr && st->best_trap_mph(t.id) > 0.0);
        poi.label = t.display_name.empty() ? "Speed Trap" : t.display_name;
        mctx.map_pois.push_back(std::move(poi));
      }
      for (const auto& z : cat.speed_activities.zones) {
        Fh2RetailMapPoi poi{};
        poi.x = z.midpoint[0];
        poi.z = z.midpoint[2];
        poi.kind = 1u;
        poi.completed = (st != nullptr && st->best_zone_mph(z.id) > 0.0);
        poi.label = z.display_name.empty() ? "Speed Zone" : z.display_name;
        mctx.map_pois.push_back(std::move(poi));
      }
      for (size_t bi = 0; bi < barn_defs.size(); ++bi) {
        const auto& b = barn_defs[bi];
        const auto bst = (bi < barn_states.size()) ? barn_states[bi].state : shift::games::fh2::Fh2BarnState::kNotSpawned;
        Fh2RetailMapPoi poi{};
        poi.x = b.position[0];
        poi.z = b.position[2];
        poi.kind = 2u;
        poi.completed = (bst == shift::games::fh2::Fh2BarnState::kCollected);
        poi.label = resolve_car_label(b.car_media);
        if (poi.label.empty()) poi.label = b.car_name;
        mctx.map_pois.push_back(std::move(poi));
      }
      for (size_t bi = 0; bi < boards.size(); ++bi) {
        const auto& bd = boards[bi];
        Fh2RetailMapPoi poi{};
        poi.x = bd.position[0];
        poi.z = bd.position[2];
        poi.kind = (bd.kind == shift::games::fh2::Fh2BonusBoardKind::kFastTravel) ? 4u : 3u;
        poi.completed = (bi < smashed.size() && smashed[bi] != 0);
        poi.label = (bd.kind == shift::games::fh2::Fh2BonusBoardKind::kFastTravel) ? "Fast Travel Board" : "XP Board";
        mctx.map_pois.push_back(std::move(poi));
      }
      for (const auto& bl : cat.bucket_lists) {
        Fh2RetailMapPoi poi{};
        poi.x = bl.start_pos[0];
        poi.z = bl.start_pos[2];
        poi.kind = 5u;
        poi.completed = fh2_session->bucket_list().is_completed(bl.id);
        poi.label = resolve_localized_text(bl.name, bl.name);
        mctx.map_pois.push_back(std::move(poi));
      }
    }
    mctx.hubs_unlocked = std::max(1, game_shell.context().fh2_championships_done + 1);
    mctx.championships_won = game_shell.context().fh2_championships_done;
    mctx.skill_points_avail = game_shell.context().fh2_skill_points;
    const size_t tip_cnt = ui4_host.loading_tip_count();
    mctx.loading_tip_index = (tip_cnt > 0u) ? int(size_t(std::max(0.0, anim_time_sec / 6.0)) % tip_cnt) : 0;
    mctx.loading_bg_index = int(size_t(std::max(0.0, anim_time_sec / 8.0)) % 8u);
    if (tip_cnt > 0u) {
      const auto [tk, bk] = ui4_host.loading_tip_keys(size_t(mctx.loading_tip_index));
      if (auto t = loc.resolve(tk); t && !t->empty()) mctx.loading_title = *t;
      if (auto b = loc.resolve(bk); b && !b->empty()) mctx.loading_tip = *b;
    }
    if (const auto* ev = game_shell.selected_event()) {
      mctx.loading_event = ev->title;
    }
    static constexpr const char* kRivalNames[8] = {"HORIZON DRIVER", "M. ROSSI",  "D. DARIUS",  "S. BENNETT",
                                                   "L. MOREAU",      "A. CONTI",  "K. TAKAHASHI", "E. VOGEL"};
    struct GridSortEntry {
      RaceHudRow row;
      std::string car;
      std::string cls;
      int pi = 700;
    };
    const size_t n_grid = std::max<size_t>(1u, total_cars);
    std::vector<GridSortEntry> sorted_grid;
    sorted_grid.reserve(n_grid);
    for (size_t i = 0; i < n_grid; ++i) {
      GridSortEntry e{};
      const auto* rp = (racing_line && i < total_cars) ? director.racer(i) : nullptr;
      e.row.place = rp ? int(rp->position) : int(i + 1);
      e.row.player = (i == 0);
      e.row.name = kRivalNames[i % 8u];
      const std::string cmedia = (i < car_media_names.size()) ? car_media_names[i] : active_car_label;
      e.car = (i == 0) ? active_car_label : resolve_car_label(cmedia);
      e.pi = (i == 0) ? mctx.car_pi : std::clamp(mctx.car_pi - int(i) * 8, 300, 999);
      e.cls = MultiGameShell::class_letter_for_pi(game_id, e.pi);
      sorted_grid.push_back(std::move(e));
    }
    std::sort(sorted_grid.begin(), sorted_grid.end(),
              [](const GridSortEntry& a, const GridSortEntry& b) { return a.row.place < b.row.place; });
    mctx.grid_rows.reserve(n_grid);
    mctx.grid_cars.reserve(n_grid);
    mctx.grid_classes.reserve(n_grid);
    mctx.grid_pis.reserve(n_grid);
    for (auto& e : sorted_grid) {
      mctx.grid_rows.push_back(std::move(e.row));
      mctx.grid_cars.push_back(std::move(e.car));
      mctx.grid_classes.push_back(std::move(e.cls));
      mctx.grid_pis.push_back(e.pi);
    }
    if (const auto* rp0 = racing_line ? director.racer(0) : nullptr) {
      mctx.post_race_place = std::max(1, int(rp0->position));
      mctx.post_race_time_s = vehicles.empty() ? 0.0 : vehicles[0]->time();
    }
    const auto& pr = game_shell.post_race();
    if (pr.base_cr > 0u || pr.xp_earned > 0u) {
      mctx.post_race_place = std::max(1, int(pr.finish_position));
      mctx.post_race_cr_award = int64_t(pr.base_cr + pr.assist_bonus_cr + pr.clean_bonus_cr);
      mctx.post_race_xp_award = int64_t(pr.xp_earned);
      if (pr.best_lap_s > 0.0) mctx.post_race_time_s = pr.best_lap_s;
    } else {
      mctx.post_race_cr_award = 18500;
      mctx.post_race_xp_award = 3200;
    }
    return mctx;
  };

  auto find_fh2_nearby_bucket_list = [&](double px, double pz) -> const shift::games::fh2::Fh2BucketListDef* {
    if (!is_fh2 || !fh2_session) return nullptr;
    const int direct_id = fh2_session->bucket_list().find_nearby_trigger({px, 0.0, pz});
    if (direct_id > 0) {
      return fh2_session->catalog().find_bucket_list(direct_id);
    }
    const shift::games::fh2::Fh2BucketListDef* best = nullptr;
    double best_d = 35.0;
    for (const auto& bl : fh2_session->bucket_list().definitions()) {
      const double d = std::hypot(px - bl.start_pos[0], pz - bl.start_pos[2]);
      if (d <= best_d) {
        best_d = d;
        best = &bl;
      }
    }
    return best;
  };

  auto find_fh2_nearby_festival_or_hub = [&](double px, double pz, std::string& out_label) -> bool {
    if (!is_fh2 || !fh2_session) return false;
    const auto& anchor = shift::games::fh2::Fh2Catalog::kFestivalHubAnchor;
    if (std::hypot(px - anchor[0], pz - anchor[2]) < 55.0) {
      out_label = "HORIZON FESTIVAL";
      return true;
    }
    for (const auto& hub : fh2_session->catalog().hubs) {
      if (std::hypot(px - hub.position[0], pz - hub.position[2]) < 55.0) {
        out_label = upper_ascii(resolve_localized_text(hub.display_name, hub.display_name));
        return true;
      }
    }
    return false;
  };

  auto build_mode_overlay = [&](bool capture_clean_photo) -> HudModeOverlay {
    HudModeOverlay ov{};
    ov.is_showroom = showroom_mode;
    if (capture_clean_photo) {
      ov.hide_all_hud = true;
      return ov;
    }
    if (!showroom_mode) {
      ov.abs_enabled = assists_cfg.abs;
      ov.tcs_enabled = assists_cfg.tcs;
      ov.stm_enabled = assists_cfg.stm;
      ov.abs_active = assists_cfg.abs && last_assist_tel.abs_active;
      ov.tcs_active = assists_cfg.tcs && last_assist_tel.tcs_active;
      ov.stm_active = assists_cfg.stm && last_assist_tel.stm_active;
      ov.rpm_rate = player_rpm_rate;
      ov.last_lap_s = player_last_lap_s;
      const std::string cd_lbl = race_flow.countdown_label();
      if (!cd_lbl.empty()) {
        ov.in_countdown = true;
        if (cd_lbl == "3") ov.countdown_digit = 3;
        else if (cd_lbl == "2") ov.countdown_digit = 2;
        else if (cd_lbl == "1") ov.countdown_digit = 1;
        else ov.countdown_digit = 0;
        ov.countdown_remaining_s =
            std::max(0.0, (1.0 - double(race_flow.countdown_progress_01())) * RaceFlowController::kCountdownDurationSec);
      }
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

      if (is_fh2) {
        if (speed_trap_flash_timer > 0.0f) {
          ov.speed_trap_flash_alpha = std::clamp(speed_trap_flash_timer / 0.45f, 0.0f, 1.0f);
        }
        if (speed_trap_banner_timer > 0.0f) {
          ov.show_speed_trap_banner = true;
          ov.speed_trap_kmh = speed_trap_banner_kmh;
          ov.speed_trap_pb = speed_trap_banner_pb;
          ov.speed_trap_alpha = std::clamp(std::min(speed_trap_banner_timer / 0.45f, 1.0f), 0.0f, 1.0f);
          const double disp_spd = cfg.metric_units ? speed_trap_banner_kmh : (speed_trap_banner_kmh * 0.621371);
          const char* unit_lbl = cfg.metric_units ? "KM/H" : "MPH";
          const char* kind_lbl = speed_trap_banner_is_zone ? "SPEED ZONE" : "SPEED TRAP";
          char stbuf[160];
          if (speed_trap_banner_pb) {
            std::snprintf(stbuf, sizeof(stbuf), "%s  //  %.1f %s  -  NEW PERSONAL BEST", kind_lbl, disp_spd,
                          unit_lbl);
          } else {
            std::snprintf(stbuf, sizeof(stbuf), "%s  //  %.1f %s", kind_lbl, disp_spd, unit_lbl);
          }
          ov.speed_trap_title = stbuf;
          ov.speed_trap_detail = speed_trap_banner_name;
        } else if (fh2_session) {
          const auto hs_sz = fh2_session->hud_summary();
          if (hs_sz.speed_zone_active) {
            ov.show_speed_trap_banner = true;
            ov.speed_trap_kmh = hs_sz.active_speed_zone_avg_kmh;
            ov.speed_trap_pb = false;
            ov.speed_trap_alpha = 1.0f;
            const double disp_avg =
                cfg.metric_units ? hs_sz.active_speed_zone_avg_kmh : (hs_sz.active_speed_zone_avg_kmh * 0.621371);
            const char* unit_lbl = cfg.metric_units ? "KM/H" : "MPH";
            char szbuf[160];
            std::snprintf(szbuf, sizeof(szbuf), "SPEED ZONE ACTIVE  //  AVG %.1f %s", disp_avg, unit_lbl);
            ov.speed_trap_title = szbuf;
            ov.speed_trap_detail = hs_sz.active_speed_zone_name.empty()
                                       ? std::string("STAY ON ROAD THROUGH EXIT GATE")
                                       : (upper_ascii(hs_sz.active_speed_zone_name) + "  -  STAY ON ROAD");
          }
        }
        if (board_toast_timer > 0.0f && !board_toast_title.empty()) {
          ov.show_board_toast = true;
          ov.board_toast_alpha = std::clamp(std::min(board_toast_timer / 0.45f, 1.0f), 0.0f, 1.0f);
          ov.board_toast_title = board_toast_title;
          ov.board_toast_detail = board_toast_detail;
        }
        if (fh2_skill_chain.base_score > 0) {
          const bool song_active = fh2_session ? fh2_session->hud_summary().skill_song_active : false;
          ov.show_skill_chain = true;
          ov.skill_chain_label = fh2_skill_chain.last_skill_label;
          ov.skill_chain_points = fh2_skill_chain.base_score;
          ov.skill_chain_mult = float(fh2_skill_chain.multiplier * (song_active ? 2.0 : 1.0));
          ov.skill_chain_timer_01 = fh2_skill_chain.combo_timer_remaining_01();
          ov.skill_chain_song_active = song_active;
        }
        if (fh2_skill_chain.banked_toast_timer > 0.0f && !fh2_skill_chain.banked_toast_title.empty()) {
          ov.show_skill_banked_toast = true;
          ov.skill_banked_alpha =
              std::clamp(std::min(fh2_skill_chain.banked_toast_timer / 0.40f, 1.0f), 0.0f, 1.0f);
          ov.skill_banked_title = fh2_skill_chain.banked_toast_title;
          ov.skill_banked_detail = fh2_skill_chain.banked_toast_detail;
        }
        if (fast_travel_banner_timer > 0.0f && !fast_travel_banner_title.empty()) {
          ov.show_fast_travel_banner = true;
          ov.fast_travel_alpha = std::clamp(std::min(fast_travel_banner_timer / 0.45f, 1.0f), 0.0f, 1.0f);
          ov.fast_travel_title = fast_travel_banner_title;
          ov.fast_travel_detail = fast_travel_banner_detail;
        }
        if (radio_toast_timer > 0.0f && !radio_toast_station.empty()) {
          ov.show_radio_toast = true;
          ov.radio_station = radio_toast_station;
          ov.radio_track = radio_toast_track;
          ov.radio_toast_alpha = std::clamp(std::min(radio_toast_timer / 0.45f, 1.0f), 0.0f, 1.0f);
        }
      }
    }
    if (photo_mode.active()) {
      ov.show_banner = true;
      ov.banner_title = photo_mode.status_summary();
      ov.banner_detail = "MOUSE/WASD: ORBIT/DOLLY  -  F: PRESET  -  ENTER: SAVE PNG  -  F6: EXIT";
      ov.banner_accent = ui::rgba(72, 188, 252, 255);
    } else if (rewind_buf.is_rewinding_or_preview()) {
      ov.show_banner = true;
      const bool paused_preview = (rewind_buf.rewind_flow_state() == RewindFlowState::kPausedPreview);
      ov.banner_title =
          paused_preview ? "REWIND PAUSED  //  [A] RESUME   [Y] REWIND MORE   [B] CANCEL" : "REWINDING...";
      char rbuf[128];
      std::snprintf(rbuf, sizeof(rbuf), "T=%.2FS  (WINDOW %.2FS..%.2FS - %zu FRAMES)",
                    rewind_buf.current_scrub_time_s(), rewind_buf.oldest_time_s(), rewind_buf.newest_time_s(),
                    rewind_buf.frame_count());
      ov.banner_detail = rbuf;
      ov.banner_progress = rewind_buf.scrub_progress_01();
      ov.banner_accent = ui::rgba(246, 178, 36, 255);
    } else if (racing_line && director.racer(0) && director.racer(0)->missed_checkpoint) {
      const double rem_s = std::max(
          0.0, race::RaceDirector::kMissedCheckpointResetDelayS - director.racer(0)->missed_checkpoint_timer_s);
      char mcbuf[128];
      std::snprintf(mcbuf, sizeof(mcbuf), "AUTO-RESET TO LAST CHECKPOINT IN %.1FS", rem_s);
      ov.show_banner = true;
      ov.banner_top_right = false;
      ov.banner_title = "MISSED CHECKPOINT - PRESS Y TO REWIND";
      ov.banner_detail = mcbuf;
      ov.banner_progress = std::clamp(float(rem_s / race::RaceDirector::kMissedCheckpointResetDelayS), 0.0f, 1.0f);
      ov.banner_accent = ui::rgba(236, 56, 48, 255);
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
                             ? "HORIZON SHOWCASE - FLYBY ACTIVE - BEAT THE RIVAL"
                             : "HORIZON SHOWCASE - FESTIVAL EVENT - BEAT THE RIVAL";
      ov.banner_progress = showcase_dir.progress_01();
      ov.banner_accent = ui::rgba(246, 152, 24, 255);
    } else if (is_fh2 && fh2_session && fh2_session->championship().is_active() && fh2_champ_next_stage_ready) {
      const auto& ch = fh2_session->championship();
      const int stg_tot = std::max(1, int(ch.total_stages()));
      const int done_stg = std::clamp(fh2_champ_last_completed_stage, 1, stg_tot);
      char ctitle[128];
      std::snprintf(ctitle, sizeof(ctitle), "STAGE %d/%d COMPLETE  //  NEXT STAGE READY", done_stg, stg_tot);
      ov.show_banner = true;
      ov.banner_top_right = false;
      ov.banner_title = ctitle;
      ov.banner_detail = "PRESS [X] OR [ENTER] TO LAUNCH NEXT CHAMPIONSHIP STAGE";
      ov.banner_progress = float(done_stg) / float(stg_tot);
      ov.banner_accent = ui::rgba(250, 184, 28, 255);
    } else if (is_fh2 && fh2_session && fh2_session->championship().is_active()) {
      const auto& ch = fh2_session->championship();
      const auto* rp0 = racing_line ? director.racer(0) : nullptr;
      const uint32_t pos = rp0 ? rp0->position : 1u;
      int player_pts = 0;
      for (const auto& st : ch.standings()) {
        if (st.is_player) {
          player_pts = st.total_points;
          break;
        }
      }
      if (player_pts == 0) {
        player_pts = shift::games::fh2::championship_points_for_place(int(pos));
      }
      const int stg_num = std::min(int(ch.current_stage_index()) + 1, std::max(1, int(ch.total_stages())));
      const int stg_tot = std::max(1, int(ch.total_stages()));
      char ctitle[128];
      std::snprintf(ctitle, sizeof(ctitle), "CHAMPIONSHIP STAGE %d/%d  //  POS %u/%zu  //  PTS %d", stg_num, stg_tot,
                    pos, total_cars, player_pts);
      std::string cdet = ch.definition().name;
      if (const auto* stg = ch.current_stage()) {
        cdet += "  -  " + stg->name;
      }
      for (char& c : cdet) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
      ov.show_banner = true;
      ov.banner_top_right = true;
      ov.banner_title = ctitle;
      ov.banner_detail = cdet;
      ov.banner_progress =
          (rp0 && racing_line && racing_line->lap_length_m() > 10.0)
              ? std::clamp(float(rp0->lap_distance_m / racing_line->lap_length_m()), 0.0f, 1.0f)
              : (float(stg_num) / float(stg_tot));
      ov.banner_accent = ui::rgba(246, 152, 24, 255);
    } else if (is_fh2 && fh2_h2h.active()) {
      const bool leading = (fh2_h2h.player_dist_to_finish_m() <= fh2_h2h.rival_dist_to_finish_m());
      char htitle[160];
      std::snprintf(htitle, sizeof(htitle), "HEAD-TO-HEAD VS %s  //  %.0fM TO FINISH  //  %s",
                    fh2_h2h.rival_name().c_str(), std::max(0.0, fh2_h2h.player_dist_to_finish_m()),
                    leading ? "LEADING" : "TRAILING");
      ov.show_banner = true;
      ov.banner_top_right = false;
      ov.banner_title = htitle;
      ov.banner_detail = "WIN +5,000 CR & +1,500 XP  -  FOLLOW CYAN GPS TO MAGENTA FINISH ARCH";
      ov.banner_progress = std::clamp(
          1.0f - float(fh2_h2h.player_dist_to_finish_m() / std::max(1.0, fh2_h2h.total_distance_m())), 0.0f, 1.0f);
      ov.banner_accent = ui::rgba(236, 48, 192, 255);
    } else if (is_fh2 && fh2_session && fh2_session->bucket_list().is_active()) {
      const auto& bl = fh2_session->bucket_list();
      const auto* bdef = bl.active_def();
      const double rem = std::max(0.0, bl.time_remaining_s());
      const int mins = int(rem) / 60;
      const double secs = rem - double(mins * 60);
      char tbuf[24];
      std::snprintf(tbuf, sizeof(tbuf), "%02d:%04.1f", mins, secs);
      char btitle[192];
      float prog = float(bl.progress_ratio());
      if (bdef) {
        switch (bdef->objective) {
          case shift::games::fh2::Fh2BucketListObjective::kSpeed: {
            const double tgt_kmh = bdef->target_value * 1.60934;
            const double pk_kmh = std::max(fh2_bl_peak_kmh, bl.current_value() * 1.60934);
            std::snprintf(btitle, sizeof(btitle), "BUCKET LIST #%d  //  SPEED TARGET %.0f KM/H  //  %s  //  PEAK %.0f KM/H",
                          bdef->id, tgt_kmh, tbuf, pk_kmh);
            prog = std::clamp(float(pk_kmh / std::max(1.0, tgt_kmh)), 0.0f, 1.0f);
            break;
          }
          case shift::games::fh2::Fh2BucketListObjective::kSkillScore:
            std::snprintf(btitle, sizeof(btitle), "BUCKET LIST #%d  //  BANK %s SKILL PTS  //  %s  //  %s PTS",
                          bdef->id, format_comma_int(int(bdef->target_value)).c_str(), tbuf,
                          format_comma_int(int(bl.current_value())).c_str());
            break;
          case shift::games::fh2::Fh2BucketListObjective::kDrift:
            std::snprintf(btitle, sizeof(btitle), "BUCKET LIST #%d  //  DRIFT %s PTS  //  %s  //  %s PTS", bdef->id,
                          format_comma_int(int(bdef->target_value)).c_str(), tbuf,
                          format_comma_int(int(bl.current_value())).c_str());
            break;
          case shift::games::fh2::Fh2BucketListObjective::kNearMiss:
            std::snprintf(btitle, sizeof(btitle), "BUCKET LIST #%d  //  NEAR MISS %.0f/%.0f  //  %s", bdef->id,
                          bl.current_value(), bdef->target_value, tbuf);
            break;
          case shift::games::fh2::Fh2BucketListObjective::kTimeToDestination:
            std::snprintf(btitle, sizeof(btitle), "BUCKET LIST #%d  //  REACH DESTINATION  //  %s  //  %.0f%%",
                          bdef->id, tbuf, prog * 100.0f);
            break;
        }
        std::string bdet = bdef->name;
        for (char& c : bdet) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        bdet += "  -  REWARD +" + format_comma_int(int(bdef->reward_credits)) + " CR // +" +
                format_comma_int(bdef->reward_xp) + " XP";
        ov.banner_detail = bdet;
      } else {
        std::snprintf(btitle, sizeof(btitle), "BUCKET LIST ACTIVE  //  %s", tbuf);
        ov.banner_detail = "COMPLETE THE HORIZON BUCKET LIST OBJECTIVE BEFORE TIME EXPIRES";
      }
      ov.show_banner = true;
      ov.banner_top_right = false;
      ov.banner_title = btitle;
      ov.banner_progress = std::clamp(prog, 0.0f, 1.0f);
      ov.banner_accent = ui::rgba(250, 184, 28, 255);
    } else if (is_fh2 && fh2_intro_active) {
      ov.show_banner = true;
      ov.banner_top_right = false;
      ov.banner_title = "HORIZON FESTIVAL ARRIVAL  //  LAMBORGHINI HURACAN LP 610-4  //  FOLLOW GPS TO NICE FESTIVAL";
      ov.banner_detail = "DRIVE TO NICE FESTIVAL OR PRESS [ENTER] TO PICK YOUR HORIZON STARTER CAR";
      ov.banner_progress = std::clamp(float(fh2_intro_driven_m / 280.0), 0.0f, 1.0f);
      ov.banner_accent = ui::rgba(252, 168, 26, 255);
    } else if (is_fh2 && fh2_showdown.active) {
      const double rem_m = vehicles.empty()
                               ? 0.0
                               : std::hypot(vehicles[0]->position().x - fh2_showdown.finish_pos[0],
                                            vehicles[0]->position().z - fh2_showdown.finish_pos[2]);
      char sdt[160];
      std::snprintf(sdt, sizeof(sdt), "CAR MEET SHOWDOWN VS %s  //  %.0fM  //  %.1FS",
                    upper_ascii(fh2_showdown.opponent_name).c_str(), std::max(0.0, rem_m), fh2_showdown.elapsed_s);
      ov.show_banner = true;
      ov.banner_top_right = false;
      ov.banner_title = sdt;
      ov.banner_detail = "HALF-MILE DRAG SHOWDOWN  -  FOLLOW CYAN GPS TO THE FINISH";
      ov.banner_progress =
          std::clamp(1.0f - float(rem_m / std::max(1.0, fh2_showdown.distance_m)), 0.0f, 1.0f);
      ov.banner_accent = ui::rgba(40, 198, 246, 255);
    } else if (is_fh2 && fh2_car_meet_active) {
      std::string up_hub = active_fh2_hub_name();
      for (char& c : up_hub) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
      ov.show_banner = true;
      ov.banner_top_right = false;
      ov.banner_title = "HORIZON CAR MEET  //  " + up_hub + "  //  6 SHOWCASE CARS";
      ov.banner_detail = "PRESS [X] FOR SHOWDOWN  -  [C] ORBIT CAMERA  -  [ESC] HORIZON FESTIVAL MENU";
      ov.banner_progress = -1.0f;
      ov.banner_accent = ui::rgba(40, 198, 246, 255);
    } else if (is_fh2 && fh2_fnf_active && fh2_session && !fh2_session->fnf_events().empty()) {
      const size_t fi = size_t(std::clamp(fh2_fnf_event_idx, 0, int(fh2_session->fnf_events().size()) - 1));
      const auto& fev = fh2_session->fnf_events()[fi];
      std::string ftitle = "FAST & FURIOUS  //  " + fev.title;
      std::string fdet = fev.objective + "  -  REWARD +" + format_comma_int(int(fev.reward_cr)) + " CR";
      for (char& c : ftitle) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
      for (char& c : fdet) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
      ov.show_banner = true;
      ov.banner_top_right = false;
      ov.banner_title = ftitle;
      ov.banner_detail = fdet;
      ov.banner_progress = -1.0f;
      ov.banner_accent = ui::rgba(244, 108, 28, 255);
    } else if (is_fh2 && fh2_session && fh2_session->road_trip().state().active) {
      std::string up_hub = active_fh2_hub_name();
      if (const auto* ahub = fh2_session->road_trip().active_hub()) {
        up_hub = ahub->display_name;
      }
      for (char& c : up_hub) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
      char rtitle[144];
      std::snprintf(rtitle, sizeof(rtitle), "HORIZON ROAD TRIP  //  DESTINATION: %s  //  %.0fM", up_hub.c_str(),
                    std::max(0.0, fh2_session->road_trip().state().distance_remaining_m));
      ov.show_banner = true;
      ov.banner_top_right = false;
      ov.banner_title = rtitle;
      ov.banner_detail = "FOLLOW THE GLOWING CYAN GPS RIBBON TO THE FESTIVAL HUB";
      ov.banner_progress = -1.0f;
      ov.banner_accent = ui::rgba(36, 198, 246, 255);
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
    // Free-roam interactive proximity prompts (Bucket List 3D triggers & Horizon Festival / Destination Hubs).
    if (!ov.show_banner && is_fh2 && !showroom_mode && fh2_session && !vehicles.empty() && !showcase_dir.active() &&
        !fh2_session->championship().is_active() && !fh2_session->bucket_list().is_active() && !fh2_h2h.active() &&
        !fh2_showdown.active) {
      const drive::Vec3 ppos = vehicles[0]->position();
      if (const auto* bl = find_fh2_nearby_bucket_list(ppos.x, ppos.z)) {
        ov.show_banner = true;
        ov.banner_top_right = false;
        ov.banner_title = "PRESS X TO START BUCKET LIST: " + upper_ascii(resolve_localized_text(bl->name, bl->name));
        std::string hero = resolve_car_label(bl->hero_car_media);
        if (hero.empty()) hero = bl->hero_car_media;
        ov.banner_detail = "HERO CAR: " + upper_ascii(hero) + "  -  REWARD +" +
                           format_comma_int(int(bl->reward_credits)) + " CR";
        ov.banner_progress = -1.0f;
        ov.banner_accent = ui::rgba(250, 184, 28, 255);
      } else {
        std::string hub_lbl;
        if (find_fh2_nearby_festival_or_hub(ppos.x, ppos.z, hub_lbl)) {
          ov.show_banner = true;
          ov.banner_top_right = false;
          ov.banner_title = "PRESS X TO ENTER HORIZON FESTIVAL";
          ov.banner_detail = hub_lbl + "  -  GARAGE, AUTOSHOW, UPGRADES & EVENTS";
          ov.banner_progress = -1.0f;
          ov.banner_accent = ui::rgba(246, 134, 18, 255);
        }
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
      world::AnimatedWorldSystem::clear_last_ground(nullptr);
      backend = std::move(ow);
      uploaded_world_gen = backend->visual_generation();
      ground = backend->collision().ground() ? backend->collision().ground() : &fallback_ground;
      if (anim_world_loaded) {
        anim_world.invalidate_spectator_ground_cache();
        anim_world.invalidate_grass_ground_cache();
      }
      if (smash_world_loaded) {
        smash_world.clear_debris();
      }
      if (showcase_dir.active()) {
        showcase_dir.reset();
        gpu_host.clear_showcase_pgeo_model();
      }
      size_t ntris = 0, ntex = 0;
      (void)gpu_host.upload_world(*backend, mat_profile, nullptr, vfs, ntris, ntex, rerr);
      current_hub_name = std::string(target_name);
      track_label = default_world + " (" + current_hub_name + ")";

      const auto sp = backend->manifest().default_spawn;
      double gy = double(sp[1]);
      if (backend->collision().sample_height(double(sp[0]), double(sp[2]), gy)) {
        vehicles[0]->reset(drive::Vec3{double(sp[0]), gy + 0.18, double(sp[2])}, double(hhead));
      } else {
        gy = double(hpos[1]);
        (void)backend->collision().sample_height(double(hpos[0]), double(hpos[2]), gy);
        vehicles[0]->reset(drive::Vec3{double(hpos[0]), gy + 0.18, double(hpos[2])}, double(hhead));
      }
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
      if (!showroom_mode && !vehicles.empty()) {
        const drive::Vec3 p0 = vehicles[0]->position();
        const drive::Vec3 f0 = drive::rotate(vehicles[0]->orientation(), {0.0, 0.0, 1.0});
        const double h0 = std::atan2(f0.x, f0.z);
        const traffic::Roads* roads_ptr =
            (fh2_session && fh2_session->navigation().ready()) ? &fh2_session->navigation().roads() : nullptr;
        fh2_road_ai.populate_initial(roads_ptr, backend->collision(), p0, h0);
        populate_fh2_speed_traps();
        board_debris.clear();
        sync_fh2_ocean_and_post_zone(/*log_startup=*/true);
      }
      fh2_skill_chain.reset_chain();
      fh2_car_meet_active = false;
      fh2_car_meet_cars.clear();
      fh2_h2h.cancel();
      if (fh2_session) {
        fh2_session->leave_car_meet();
        populate_fh2_shell_career_events();
      }
      sync_fh2_map_selection_to_hub(current_hub_name);
      sync_fh2_shell_and_map_state();
      skid_sys.clear();
      reset_rewind_all();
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
    world::AnimatedWorldSystem::clear_last_ground(nullptr);
    backend = std::move(ct);
    uploaded_world_gen = backend->visual_generation();
    ground = backend->collision().ground() ? backend->collision().ground() : &fallback_ground;
    if (anim_world_loaded) {
      anim_world.invalidate_spectator_ground_cache();
      anim_world.invalidate_grass_ground_cache();
    }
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
        gpu_host.set_external_post_lut_active(true);
      } else {
        gpu_host.set_external_post_lut_active(false);
      }
    }

    track_label = std::string(target_name);
    if (racing_line) {
      race::RaceRulesConfig rcfg{};
      rcfg.mode = race::RaceModeKind::kCircuitRace;
      rcfg.total_laps = std::max<uint32_t>(1u, target_laps);
      director.configure(*racing_line, rcfg, total_cars);
      configure_race_director_checkpoints(director, *racing_line, /*is_cross_country=*/false);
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
        drive::init_consumables(consumables[i], vehicles[i]->params(), tuning, 55.0);
        pit_ctrls[i] = drive::PitStopController{};
        race::AiDriverProfile prof{};
        prof.skill = (i == 0) ? 0.96 : std::clamp(0.84 + double(i % 4) * 0.04, 0.78, 0.98);
        prof.preferred_lane = (i % 2 == 0) ? -0.22 : 0.22;
        auto brain = std::make_unique<race::UnifiedSplineAiBrain>(*racing_line, prof);
        brain->configure_for_vehicle(vehicles[i]->params());
        brains.push_back(std::move(brain));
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
    reset_rewind_all();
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

  auto rebuild_player_vehicle_preserving_pose = [&]() {
    if (vehicles.empty()) return;
    const drive::Vec3 cur_pos = vehicles[0]->position();
    const drive::Quat cur_rot = vehicles[0]->orientation();
    const drive::Vec3 cur_fwd = drive::rotate(cur_rot, {0.0, 0.0, 1.0});
    const double cur_heading = std::atan2(cur_fwd.x, cur_fwd.z);
    const double cur_speed = vehicles[0]->speed();
    vehicles[0] = std::make_unique<drive::Vehicle>(base_params);
    vehicles[0]->set_assists(assists_cfg.to_vehicle_assists());
    if (!showroom_mode && std::fabs(cur_speed) > 1.0) {
      vehicles[0]->launch(cur_pos, cur_heading, cur_speed);
    } else {
      vehicles[0]->reset(drive::Vec3{cur_pos.x, cur_pos.y + 0.12, cur_pos.z}, cur_heading);
      vehicles[0]->settle_on_ground(*ground);
    }
    if (!consumables.empty()) {
      drive::init_consumables(consumables[0], base_params, tuning, 55.0);
    }
    if (!brains.empty() && brains[0]) {
      brains[0]->configure_for_vehicle(vehicles[0]->params());
    }
  };

  auto apply_swapped_car_physics = [&](bool apply_shell_upgrades) {
    populate_shell_upgrades_for_car(catalog.get(), car_stats.media_name, game_shell);
    WaveDVehicleBuildDetails pdet{};
    player_stock_params = build_vehicle_params_from_catalog_detailed(catalog.get(), vfs, car_stats.media_name, nullptr,
                                                                     nullptr, handling_policy.substep_hz, {}, &pdet);
    sync_tuning_defaults_from_car_params(player_stock_params, tuning);
    game_shell.set_tuning(tuning);
    const CarFittedUpgrades fitted = game_shell.fitted_upgrades();
    base_params = build_vehicle_params_from_catalog_detailed(
        catalog.get(), vfs, car_stats.media_name, apply_shell_upgrades ? &fitted : nullptr,
        (is_fh2 || is_fm3 || is_fm4) ? &tuning : nullptr, handling_policy.substep_hz, badge, &pdet);
    player_offroad_front_grip = pdet.offroad_front_grip;
    player_offroad_rear_grip = pdet.offroad_rear_grip;
    player_offroad_power = pdet.offroad_power;
    if (!car_half_extents.empty()) car_half_extents[0] = pdet.half_extents;
    if (!car_offroad_front_grip.empty()) car_offroad_front_grip[0] = pdet.offroad_front_grip;
    if (!car_offroad_rear_grip.empty()) car_offroad_rear_grip[0] = pdet.offroad_rear_grip;
    if (!car_offroad_power.empty()) car_offroad_power[0] = pdet.offroad_power;
    rebuild_player_vehicle_preserving_pose();
  };

  auto sync_assists_to_runtime = [&]() {
    if (!vehicles.empty()) {
      vehicles[0]->set_assists(assists_cfg.to_vehicle_assists());
    }
    if (assists_cfg.damage_mode != DamageMode::kSimulation) {
      const auto clean_dm = assists_cfg.to_damage_mods_baseline();
      for (auto& dm : car_sim_damage) dm = clean_dm;
      fh2_h2h_rival_sim_damage = clean_dm;
    }
    if (racing_line) {
      sync_race_director_and_brains(director, brains, assists_cfg.ai_difficulty, /*rubberbanding=*/true);
    }
  };

  auto build_live_audio_telemetry = [&](bool handbrake_override) -> audio::LiveAudioTelemetry {
    audio::LiveAudioTelemetry atel{};
    if (vehicles.empty()) return atel;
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
    atel.collision_impulse = vehicles[0]->body_contact_force();
    atel.gear = vehicles[0]->gear();
    atel.surface = player_audio_surface;
    atel.handbrake = handbrake_override || vehicles[0]->shaped_input().handbrake;
    atel.active_aero = !field_fx.empty() ? field_fx[0].active_aero_deploy : 0.0f;
    double max_slip = 0.0;
    for (const auto& w : vehicles[0]->wheels()) {
      max_slip = std::max(max_slip, std::hypot(w.slip_ratio, w.slip_angle));
    }
    atel.slip_mag = std::min(2.5, max_slip);
    atel.offroad_surface_01 = std::clamp(player_offroad_intensity, 0.0f, 1.0f);
    if (is_fh2 && !showroom_mode) {
      compute_fh2_traffic_doppler(fh2_road_ai, vehicles[0]->position(), vehicles[0]->velocity(),
                                  atel.traffic_passby_01, atel.traffic_doppler_shift);
    }
    return atel;
  };

  auto hot_swap_player_car = [&](std::string_view media_name, bool apply_shell_upgrades) -> bool {
    if (media_name.empty()) return false;
    const std::string target_media(media_name);
    const std::array<float, 3> swap_paint =
        resolve_oem_paint_for_car(catalog.get(), target_media, mat_profile.default_hero_paint);
    LoadedCarStats new_stats{};
    size_t new_idx = player_asset_idx;
    std::string swap_err;
    const bool swapped =
        is_third_party
            ? gpu_host.upload_procedural_car(target_media, swap_paint, new_stats, new_idx, swap_err)
            : gpu_host.load_and_upload_car(vfs, *catalog, target_media, default_car, mat_profile, new_stats, new_idx,
                                           swap_err);
    if (!swapped) return false;
    car_stats = new_stats;
    active_car_label = resolve_car_label(car_stats.media_name);
    player_asset_idx = new_idx;
    if (!car_asset_indices.empty()) car_asset_indices[0] = player_asset_idx;
    if (!car_media_names.empty()) car_media_names[0] = car_stats.media_name;
    if (!car_paints.empty()) {
      car_paints[0] = resolve_oem_paint_for_car(catalog.get(), car_stats.media_name, mat_profile.default_hero_paint);
    }
    if (fh2_session) {
      (void)fh2_session->car_challenges().select_car_by_media(car_stats.media_name);
    }
    if (fm4_career) {
      fm4_career->set_active_car_media(car_stats.media_name);
      sync_fm4_shell_context();
    }
    apply_swapped_car_physics(apply_shell_upgrades);
    (void)load_engine_audio_for_car(car_stats.media_name, vehicles[0]->params().redline_rpm);
    return true;
  };

  auto start_fh2_bucket_list_live = [&](int bl_id) -> bool {
    if (!start_fh2_bucket_list_live_core(bl_id)) return false;
    if (const auto* bdef = fh2_session ? fh2_session->bucket_list().active_def() : nullptr) {
      if (!bdef->hero_car_media.empty() && vfs.exists("media/cars/" + lower_ascii(bdef->hero_car_media) + ".zip")) {
        (void)hot_swap_player_car(bdef->hero_car_media, /*apply_shell_upgrades=*/false);
      }
      board_toast_timer = 3.6f;
      board_toast_title = "BUCKET LIST #" + std::to_string(bdef->id) + " STARTED";
      board_toast_detail = bdef->name + "  -  HERO CAR: " + active_car_label;
    }
    return true;
  };

  auto handle_shell_result = [&](const ShellStepResult& sres) {
    if (sres.swap_car && !sres.selected_car_media.empty()) {
      (void)hot_swap_player_car(sres.selected_car_media, /*apply_shell_upgrades=*/true);
      if (is_fh2 && fh2_session) {
        int64_t cid = 0;
        if (const auto* ac = game_shell.active_car(); ac && ac->ordinal > 0) {
          cid = int64_t(ac->ordinal);
        } else if (catalog) {
          if (const auto* cc = catalog->find_car_by_media(sres.selected_car_media)) {
            cid = int64_t(cc->id);
          }
        }
        if (cid > 0) {
          int64_t existing_gid = 0;
          for (const auto& gc : fh2_session->garage().cars) {
            if (gc.car_id == cid) {
              existing_gid = gc.id;
              break;
            }
          }
          if (existing_gid > 0) {
            fh2_session->garage().selected = existing_gid;
          } else {
            const std::map<std::string, int64_t> stock;
            int64_t gid = 0;
            const double pi_norm = std::clamp(double(game_shell.active_car_pi()) / 999.0, 0.1, 1.0);
            (void)garage::award_prize_car(fh2_session->garage(), cid, pi_norm, 5, 0, stock, &gid, true);
          }
        }
      }
    }
    if (!sres.starter_car_media.empty() && is_fh2) {
      if (fh2_session) {
        size_t starter_idx = 0;
        const auto& opts = fh2_session->opening().starter_options();
        const std::string target_lo = lower_ascii(sres.starter_car_media);
        for (size_t i = 0; i < opts.size(); ++i) {
          if (lower_ascii(opts[i].media_name) == target_lo) {
            starter_idx = i;
            break;
          }
        }
        if (fh2_session->opening().is_completed()) {
          fh2_session->start_opening_sequence();
        }
        (void)fh2_session->select_starter_car(starter_idx);
      }
      (void)hot_swap_player_car(sres.starter_car_media, /*apply_shell_upgrades=*/false);
      fh2_intro_active = false;
      game_shell.close();
      board_toast_timer = 4.5f;
      board_toast_title = "STARTER CAR SELECTED - WELCOME TO HORIZON!";
      board_toast_detail = active_car_label + " ADDED TO YOUR HORIZON GARAGE";
      if (fh2_session) {
        populate_fh2_shell_career_events();
        sync_fh2_shell_and_map_state();
        if (!cfg.no_save) (void)fh2_session->save(nullptr);
      }
      std::printf("[FH2] starter car selected: %s (%s)\n", sres.starter_car_media.c_str(), active_car_label.c_str());
    }
    if (sres.claim_barn_find_idx >= 0 && fh2_session) {
      int64_t awarded_gid = 0;
      const auto* bdef = fh2_session->catalog().find_barn_find(sres.claim_barn_find_idx);
      if (fh2_session->collectibles().collect_barn(sres.claim_barn_find_idx, &fh2_session->garage(), &awarded_gid)) {
        std::string bname = bdef ? resolve_car_label(bdef->car_media) : std::string("BARN FIND CLASSIC");
        if (bdef && !bdef->car_media.empty() && vfs.exists("media/cars/" + lower_ascii(bdef->car_media) + ".zip")) {
          (void)hot_swap_player_car(bdef->car_media, /*apply_shell_upgrades=*/false);
        }
        board_toast_timer = 4.5f;
        board_toast_title = "BARN FIND COLLECTED - ADDED TO GARAGE!";
        board_toast_detail = bname;
        populate_fh2_shell_barn_finds();
        sync_fh2_shell_and_map_state();
        if (!cfg.no_save) (void)fh2_session->save(nullptr);
        std::printf("[FH2] barn-find claimed: #%d %s (gid=%lld)\n", sres.claim_barn_find_idx, bname.c_str(),
                    static_cast<long long>(awarded_gid));
      }
    }
    if (!sres.launch_fh2_mode.empty() && is_fh2 && fh2_session) {
      const std::string lmode = lower_ascii(sres.launch_fh2_mode);
      game_shell.close();
      ui4_host.set_screen(MultiGameUiScreen::kHud);
      if (lmode == "championship") {
        const int64_t cid = (sres.launch_fh2_id > 0) ? sres.launch_fh2_id : 1;
        board_toast_timer = 0.0f;
        if (start_fh2_championship_live(cid)) {
          reset_rewind_all();
          if (racing_line) {
            replay_dir.set_track_cameras(MultiGameReplayDirector::build_trackside_tv_cameras(*racing_line, 210.0f));
            replay_dir.set_lap_length(float(racing_line->lap_length_m()));
          }
          if (board_toast_timer <= 0.0f) {
            board_toast_timer = 3.8f;
            board_toast_title = "HORIZON CHAMPIONSHIP STARTED";
            board_toast_detail = fh2_session->championship().definition().name;
          }
        }
      } else if (lmode == "roadtrip") {
        const int hub_idx = (sres.launch_fh2_id >= 0) ? int(sres.launch_fh2_id) : 0;
        (void)start_fh2_road_trip_live(hub_idx);
      } else if (lmode == "bucketlist") {
        const int bl_id = (sres.launch_fh2_id > 0) ? int(sres.launch_fh2_id) : 1;
        (void)start_fh2_bucket_list_live(bl_id);
      } else if (lmode == "showcase") {
        const int sc_id = (sres.launch_fh2_id >= 0) ? int(sres.launch_fh2_id) : 1;
        if (!showcase_dir.start_showcase(sc_id, &festival_anchor, festival_anchor_heading)) {
          (void)showcase_dir.start_showcase(1, &festival_anchor, festival_anchor_heading);
        }
        sync_showcase_pgeo_model();
        fh2_intro_active = false;
        fh2_car_meet_active = false;
        fh2_car_meet_cars.clear();
        std::printf("[FH2] showcase launched from shell: id=%d ('%s', pgeo=%d)\n", sc_id,
                    showcase_dir.hud_banner().c_str(), gpu_host.has_showcase_pgeo_model() ? 1 : 0);
      } else if (lmode == "carmeet") {
        (void)enter_fh2_car_meet_live(active_fh2_hub_name());
        board_toast_timer = 3.6f;
        board_toast_title = "ENTERED HORIZON CAR MEET";
        board_toast_detail = active_fh2_hub_name() + "  -  PRESS [X] FOR HALF-MILE SHOWDOWN";
      } else if (lmode == "fnf") {
        fh2_fnf_active = true;
        fh2_fnf_event_idx = (sres.launch_fh2_id >= 0) ? int(sres.launch_fh2_id) : 0;
        if (!fh2_session->fnf_events().empty()) {
          const size_t fi = size_t(std::clamp(fh2_fnf_event_idx, 0, int(fh2_session->fnf_events().size()) - 1));
          const auto& fev = fh2_session->fnf_events()[fi];
          if (!fev.hero_car_media.empty() && vfs.exists("media/cars/" + lower_ascii(fev.hero_car_media) + ".zip")) {
            (void)hot_swap_player_car(fev.hero_car_media, /*apply_shell_upgrades=*/false);
          }
        }
        setup_fh2_fnf_finish_waypoint();
      }
      sync_fh2_shell_and_map_state();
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
    if (sres.apply_tuning || sres.dirty_physics_rebuild || game_shell.consume_dirty_physics_rebuild()) {
      tuning = game_shell.tuning();
      const CarFittedUpgrades fitted = game_shell.fitted_upgrades();
      WaveDVehicleBuildDetails pdet{};
      base_params = build_vehicle_params_from_catalog_detailed(catalog.get(), vfs, car_stats.media_name, &fitted,
                                                               &tuning, handling_policy.substep_hz, badge, &pdet);
      player_offroad_front_grip = pdet.offroad_front_grip;
      player_offroad_rear_grip = pdet.offroad_rear_grip;
      player_offroad_power = pdet.offroad_power;
      if (!car_half_extents.empty()) car_half_extents[0] = pdet.half_extents;
      if (!car_offroad_front_grip.empty()) car_offroad_front_grip[0] = pdet.offroad_front_grip;
      if (!car_offroad_rear_grip.empty()) car_offroad_rear_grip[0] = pdet.offroad_rear_grip;
      if (!car_offroad_power.empty()) car_offroad_power[0] = pdet.offroad_power;
      rebuild_player_vehicle_preserving_pose();
    }
    if (sres.assists_changed) {
      assists_cfg = game_shell.assists();
      sync_assists_to_runtime();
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
        if (!car_paints.empty()) {
          car_paints[0] = resolve_oem_paint_for_car(catalog.get(), car_stats.media_name, mat_profile.default_hero_paint);
        }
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
      sync_assists_to_runtime();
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
        configure_race_director_checkpoints(director, *racing_line, /*is_cross_country=*/false);
      }
      race_flow.start_race(ev_title, ev_laps, ev_cr, ev_xp, /*countdown=*/!showroom_mode);
      std::printf("[%s] race-start: '%s' (%u laps, base=%llu CR, countdown=3-2-1-GO)\n", badge.c_str(),
                  ev_title.c_str(), ev_laps, static_cast<unsigned long long>(ev_cr));
    }
    if (sres.unlock_fh2_perk_id >= 0 && fh2_session) {
      const bool unlocked = fh2_session->progression().unlock_perk(sres.unlock_fh2_perk_id);
      sync_fh2_shell_and_map_state();
      if (unlocked) {
        if (!cfg.no_save) (void)fh2_session->save(nullptr);
        std::printf("[FH2] perk unlocked: id=%d (sp=%d mask=0x%X)\n", sres.unlock_fh2_perk_id,
                    fh2_session->progression().skill_points(), fh2_session->progression().perks().unlocked_mask());
      } else {
        std::printf("[FH2] perk unlock declined: id=%d (sp=%d mask=0x%X)\n", sres.unlock_fh2_perk_id,
                    fh2_session->progression().skill_points(), fh2_session->progression().perks().unlocked_mask());
      }
    }
    if (sres.spin_fh2_wheelspin && fh2_session) {
      shift::games::fh2::Fh2WheelspinPrize prize{};
      if (fh2_session->progression().spin_wheelspin(prize)) {
        if (prize.kind == shift::games::fh2::Fh2WheelspinPrize::Kind::kCar) {
          const std::map<std::string, int64_t> stock;
          int64_t gid = 0;
          (void)garage::award_prize_car(fh2_session->garage(), prize.car_id, 0.85, 5, 0, stock, &gid, true);
          sync_fh2_garage_ownership_to_shell();
        }
        sync_fh2_shell_and_map_state(prize.label);
        if (!cfg.no_save) (void)fh2_session->save(nullptr);
        std::printf("[FH2] wheelspin won: %s (cr=%lld spins_left=%d)\n", prize.label.c_str(),
                    static_cast<long long>(fh2_session->progression().credits()),
                    fh2_session->progression().pending_wheelspins());
      } else {
        sync_fh2_shell_and_map_state("NO WHEELSPINS AVAILABLE");
      }
    }
    if (sres.open_fh2_world_map && is_fh2) {
      game_shell.close();
      sync_fh2_shell_and_map_state();
      sync_fh2_map_selection_to_hub(active_fh2_hub_name());
      ui4_host.set_screen(MultiGameUiScreen::kMapOrSeason);
      std::printf("[FH2] world-map: opened from shell (hub=%s)\n", active_fh2_hub_name().c_str());
    }
    if (sres.open_fh2_showroom && is_fh2) {
      game_shell.close();
      ui4_host.set_screen(MultiGameUiScreen::kHud);
      if (!showroom_mode) {
        cam_rig.set_mode(DriveCameraMode::kOrbit);
      }
      std::printf("[FH2] showroom: launched from shell\n");
    }
    if (sres.restart_race) {
      game_shell.close();
      ui4_host.set_screen(MultiGameUiScreen::kHud);
      assists_cfg = game_shell.assists();
      sync_assists_to_runtime();
      if (is_fh2 && fh2_session && fh2_champ_next_stage_ready && launch_fh2_next_championship_stage()) {
        reset_rewind_all();
        const auto& ch = fh2_session->championship();
        const std::string stg_title = ch.current_stage() ? ch.current_stage()->name : ch.definition().name;
        const uint32_t stg_laps = (racing_line && racing_line->is_closed_circuit()) ? 3u : 1u;
        race_flow.start_race(stg_title, stg_laps, 15000u, 2500u, /*countdown=*/!showroom_mode);
      } else {
        const auto* ev = game_shell.selected_event();
        const std::string ev_title = ev ? ev->title : (track_label + " Grand Prix");
        const uint32_t ev_laps = ev ? std::max<uint32_t>(1u, ev->laps) : 3u;
        const uint64_t ev_cr = ev ? ev->reward_cr : 18500u;
        const uint32_t ev_xp = ev ? ev->reward_xp : 1650u;
        if (racing_line && !showroom_mode) {
          race::RaceRulesConfig rcfg{};
          rcfg.mode =
              racing_line->is_closed_circuit() ? race::RaceModeKind::kCircuitRace : race::RaceModeKind::kPointToPoint;
          rcfg.total_laps = ev_laps;
          director.configure(*racing_line, rcfg, total_cars);
          configure_race_director_checkpoints(director, *racing_line, /*is_cross_country=*/false);
          const auto rgrid = director.build_starting_grid(total_cars, 7.5, 2.1);
          for (size_t gi = 0; gi < total_cars && gi < rgrid.size(); ++gi) {
            double gy = rgrid[gi].y;
            double hit_y = 0.0;
            if (backend->collision().sample_height(rgrid[gi].x, rgrid[gi].z, hit_y)) gy = hit_y;
            vehicles[gi]->reset(drive::Vec3{rgrid[gi].x, gy + 0.18, rgrid[gi].z}, rgrid[gi].heading_rad);
            vehicles[gi]->settle_on_ground(*ground);
            drive::init_consumables(consumables[gi], vehicles[gi]->params(), tuning, 55.0);
            pit_ctrls[gi] = drive::PitStopController{};
          }
          skid_sys.clear();
          reset_rewind_all();
          prev_player_lap = 1u;
          prev_player_lap_s = 0.0;
          player_last_lap_s = 0.0;
        }
        race_flow.start_race(ev_title, ev_laps, ev_cr, ev_xp, /*countdown=*/!showroom_mode);
        std::printf("[%s] race-restart: '%s' (%u laps)\n", badge.c_str(), ev_title.c_str(), ev_laps);
      }
    }
    if (sres.open_photo_mode) {
      game_shell.close();
      ui4_host.set_screen(MultiGameUiScreen::kHud);
      if (!photo_mode.active() && !vehicles.empty()) {
        const drive::Vec3 p = vehicles[0]->position();
        const drive::Vec3 fwd = drive::rotate(vehicles[0]->orientation(), {0.0, 0.0, 1.0});
        photo_mode.set_ground_floor_y(float(p.y));
        photo_mode.enter({float(p.x), float(p.y), float(p.z)}, float(std::atan2(fwd.x, fwd.z)));
      }
      std::printf("[%s] photo-mode: opened from shell\n", badge.c_str());
    }
    if (sres.open_controls) {
      game_shell.close();
      controls_return_to_shell = true;
      ui4_host.set_screen(MultiGameUiScreen::kControls);
      std::printf("[%s] controls: opened from shell\n", badge.c_str());
    }
    if (sres.save_requested && !cfg.no_save) {
      if (fh2_session) {
        // Mirror only actual shell purchases (debit delta) into Fh2OpenWorldSession without overwriting real credits.
        if (!sres.spin_fh2_wheelspin && sres.unlock_fh2_perk_id < 0 && game_shell.credits() < last_fh2_shell_credits) {
          const uint64_t spent_delta = last_fh2_shell_credits - game_shell.credits();
          (void)fh2_session->progression().spend_credits(int64_t(spent_delta));
        }
        last_fh2_shell_credits = game_shell.credits();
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
    input_host.set_steering_mode(int(assists_cfg.steering_mode));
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
    std::vector<ui::HitZone> last_ui_hits;
    float fh2_map_stick_x = 0.0f;
    float fh2_map_stick_y = 0.0f;
    int fh2_map_waypoint_hub_idx = -1;
    last_radio_label = audio_host.now_playing_label();
    auto trigger_radio_toast = [&](std::string_view label) {
      if (label.empty()) return;
      std::string station(label);
      std::string track;
      size_t sep = label.find(" - ");
      size_t sep_len = 3u;
      if (sep == std::string_view::npos) {
        sep = label.find(" | ");
        sep_len = 3u;
      }
      if (sep == std::string_view::npos) {
        sep = label.find(": ");
        sep_len = 2u;
      }
      if (sep != std::string_view::npos) {
        station = std::string(label.substr(0, sep));
        track = std::string(label.substr(sep + sep_len));
      }
      radio_toast_station = std::move(station);
      radio_toast_track = std::move(track);
      radio_toast_timer = 3.5f;
    };
    auto fast_travel_fh2_to_world_pos = [&](double wx, double wz, std::string_view label, bool is_hub) -> bool {
      if (!is_fh2 || is_third_party || !fh2_session || vehicles.empty()) return false;
      if (!fh2_session->can_fast_travel(is_hub)) {
        fast_travel_banner_timer = 3.2f;
        fast_travel_banner_title = "FAST TRAVEL ANYWHERE LOCKED";
        fast_travel_banner_detail = "UNLOCK THE 'FAST TRAVEL ANYWHERE' PERK TO TRAVEL OFF-HUB";
        return false;
      }

      double tx = wx;
      double ty = 0.0;
      double tz = wz;
      double thead = 0.0;
      if (fh2_session->navigation().ready() && !fh2_session->navigation().roads().roads().empty()) {
        const auto& roads = fh2_session->navigation().roads();
        const auto hit = roads.nearest(wx, wz, /*drivable_only=*/false, /*max_dist=*/2500.0);
        if (hit.road >= 0) {
          std::array<double, 2> tan{0.0, 1.0};
          const traffic::P3 pt = roads.point_at(hit.road, hit.s, nullptr, &tan);
          tx = pt.x;
          ty = pt.y;
          tz = pt.z;
          thead = std::atan2(tan[0], tan[1]);
        }
      }

      const auto hs_before = fh2_session->hud_summary();
      const int64_t cost_cr = fh2_session->fast_travel_cost_cr();
      const bool is_free = (cost_cr <= 0) || (hs_before.fast_travel_boards_smashed >= 50);
      std::string ft_err;
      if (!fh2_session->fast_travel_to({tx, ty, tz}, is_hub, &ft_err)) {
        fast_travel_banner_timer = 3.0f;
        fast_travel_banner_title = "FAST TRAVEL UNAVAILABLE";
        fast_travel_banner_detail = "NEED " + format_comma_int(int(cost_cr)) + " CR (HAVE " +
                                    format_comma_int(int(fh2_session->progression().credits())) + " CR)";
        return false;
      }

      auto ow = std::make_unique<world::OpenWorldBackend>();
      auto manifest = fh2_mod.default_world_manifest();
      manifest.default_spawn = {float(tx), float(ty), float(tz)};
      manifest.default_heading_rad = float(thead);
      std::string rerr;
      if (!ow->open_from_vfs(vfs, manifest, tx, tz, 500.0, &rerr)) {
        if (!is_free && cost_cr > 0) fh2_session->progression().add_credits(cost_cr, false);
        return false;
      }

      renderer.wait_idle();
      world::AnimatedWorldSystem::clear_last_ground(nullptr);
      backend = std::move(ow);
      uploaded_world_gen = backend->visual_generation();
      ground = backend->collision().ground() ? backend->collision().ground() : &fallback_ground;
      if (anim_world_loaded) {
        anim_world.invalidate_spectator_ground_cache();
        anim_world.invalidate_grass_ground_cache();
      }
      if (smash_world_loaded) smash_world.clear_debris();
      if (showcase_dir.active()) {
        showcase_dir.reset();
        gpu_host.clear_showcase_pgeo_model();
      }
      size_t ntris = 0, ntex = 0;
      (void)gpu_host.upload_world(*backend, mat_profile, nullptr, vfs, ntris, ntex, rerr);

      double gy = ty;
      (void)backend->collision().sample_height(tx, tz, gy);
      vehicles[0]->reset(drive::Vec3{tx, gy + 0.18, tz}, thead);
      vehicles[0]->settle_on_ground(*ground);

      auto nav_ground_cb = [b = backend.get()](double x, double z, double /*y_hint*/, double& out_y) -> bool {
        return b->collision().sample_height(x, z, out_y);
      };
      if (auto* pop = fh2_session->navigation().traffic_population()) pop->set_ground(nav_ground_cb);
      if (auto* driv = fh2_session->navigation().drivatars()) driv->set_ground(nav_ground_cb);

      const drive::Vec3 p0 = vehicles[0]->position();
      const drive::Vec3 f0 = drive::rotate(vehicles[0]->orientation(), {0.0, 0.0, 1.0});
      const double h0 = std::atan2(f0.x, f0.z);
      const traffic::Roads* roads_ptr =
          fh2_session->navigation().ready() ? &fh2_session->navigation().roads() : nullptr;
      fh2_road_ai.populate_initial(roads_ptr, backend->collision(), p0, h0);
      populate_fh2_speed_traps();
      board_debris.clear();
      sync_fh2_ocean_and_post_zone(/*log_startup=*/false);
      fh2_skill_chain.reset_chain();
      fh2_car_meet_active = false;
      fh2_car_meet_cars.clear();
      fh2_h2h.cancel();
      fh2_showdown.active = false;
      fh2_session->leave_car_meet();
      fh2_map_waypoint_active = false;
      fh2_map_waypoint_hub_idx = -1;
      fh2_session->navigation().clear_gps();
      skid_sys.clear();
      reset_rewind_all();
      zone_blender.initialized = false;
      have_uploaded_fh2_lut = false;

      ui4_host.set_screen(MultiGameUiScreen::kHud);
      fast_travel_banner_timer = 3.8f;
      fast_travel_banner_title = "FAST TRAVELED TO " + upper_ascii(label);
      fast_travel_banner_detail = is_free ? "FREE FAST TRAVEL" : ("-" + format_comma_int(int(cost_cr)) + " CR");
      sync_fh2_shell_and_map_state();
      if (!cfg.no_save) (void)fh2_session->save(nullptr);
      std::printf("[FH2] fast-travel-anywhere -> (%.1f, %.1f) '%.*s' (%s)\n", tx, tz, int(label.size()), label.data(),
                  fast_travel_banner_detail.c_str());
      return true;
    };

    auto try_fh2_map_fast_travel = [&]() {
      if (!is_fh2) return;
      const auto& ms = ui4_host.fh2_map_state();

      // If the player unlocked Fast Travel Anywhere and panned the map cursor off-center, snap to nearest road!
      if (fh2_session && fh2_session->can_fast_travel(/*is_hub=*/false) && std::hypot(ms.pan_u, ms.pan_v) > 0.02f) {
        const float zoom = std::clamp(ms.zoom, 1.0f, 2.6f);
        const float half_u = 0.5f / zoom;
        const float half_v = 0.5f / zoom;
        float hu = 0.5f, hv = 0.5f;
        const char* sel_hub = MultiGameUi4Host::fh2_map_hub_name(ms.selected_hub_idx);
        std::array<float, 3> hpos{};
        if (sel_hub && world::try_hub_spawn_for_name(sel_hub, hpos)) {
          (void)fh2_map_world_to_uv(double(hpos[0]), double(hpos[2]), hu, hv);
        }
        const float cu = std::clamp(0.5f + ms.pan_u + (zoom > 1.05f ? (hu - 0.5f) * 0.65f : 0.0f), half_u, 1.0f - half_u);
        const float cv = std::clamp(0.5f + ms.pan_v + (zoom > 1.05f ? (hv - 0.5f) * 0.65f : 0.0f), half_v, 1.0f - half_v);
        double wx = 0.0, wz = 0.0;
        if (fh2_map_uv_to_world(cu, cv, wx, wz)) {
          (void)fast_travel_fh2_to_world_pos(wx, wz, "SOUTHERN EUROPE ROAD", /*is_hub=*/false);
          return;
        }
      }

      const char* hub_cstr = MultiGameUi4Host::fh2_map_hub_name(ms.selected_hub_idx);
      if (!hub_cstr || hub_cstr[0] == '\0') return;
      const std::string target_hub(hub_cstr);

      bool is_free = ms.fast_travel_free;
      int64_t cost_cr = ms.fast_travel_cost_cr;
      if (fh2_session) {
        const auto hs = fh2_session->hud_summary();
        cost_cr = fh2_session->fast_travel_cost_cr();
        is_free = (cost_cr <= 0) || (hs.fast_travel_boards_smashed >= 50);
        if (is_free) cost_cr = 0;
        if (!is_free) {
          if (!fh2_session->progression().spend_credits(cost_cr)) {
            fast_travel_banner_timer = 3.0f;
            fast_travel_banner_title = "FAST TRAVEL UNAVAILABLE";
            fast_travel_banner_detail = "NEED " + format_comma_int(int(cost_cr)) + " CR (HAVE " +
                                        format_comma_int(int(fh2_session->progression().credits())) + " CR)";
            std::printf("[FH2] fast-travel to '%s' blocked: need %lld CR (have %lld CR)\n", target_hub.c_str(),
                        static_cast<long long>(cost_cr), static_cast<long long>(fh2_session->progression().credits()));
            return;
          }
        }
      }

      if (reload_world_or_hub(target_hub, 1u)) {
        ui4_host.set_screen(MultiGameUiScreen::kHud);
        fh2_map_waypoint_active = false;
        fh2_map_waypoint_hub_idx = -1;
        if (fh2_session) fh2_session->navigation().clear_gps();
        std::string upper_hub = target_hub;
        for (char& ch : upper_hub) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        fast_travel_banner_timer = 3.8f;
        fast_travel_banner_title = "FAST TRAVELED TO " + upper_hub;
        fast_travel_banner_detail = is_free ? "FREE FAST TRAVEL" : ("-" + format_comma_int(int(cost_cr)) + " CR");
        if (fh2_session) {
          sync_fh2_shell_and_map_state();
          if (!cfg.no_save) (void)fh2_session->save(nullptr);
        }
        std::printf("[FH2] fast-travel -> %s (%s)\n", target_hub.c_str(), fast_travel_banner_detail.c_str());
      } else if (fh2_session && !is_free && cost_cr > 0) {
        fh2_session->progression().add_credits(cost_cr, false);
      }
    };
    auto sync_fh2_map_waypoint_from_selection = [&]() {
      if (!is_fh2 || vehicles.empty()) return;
      const int sel_idx = ui4_host.fh2_map_state().selected_hub_idx;
      const char* hub_cstr = MultiGameUi4Host::fh2_map_hub_name(sel_idx);
      if (!hub_cstr || hub_cstr[0] == '\0') return;
      std::array<float, 3> hub_pos{};
      if (!world::try_hub_spawn_for_name(hub_cstr, hub_pos)) return;
      fh2_map_waypoint_active = true;
      fh2_map_waypoint_hub_idx = sel_idx;
      fh2_map_waypoint_pos = {double(hub_pos[0]), double(hub_pos[1]), double(hub_pos[2])};
      if (fh2_session && fh2_session->navigation().ready()) {
        const drive::Vec3 vp = vehicles[0]->position();
        (void)fh2_session->navigation().set_gps_destination(
            double(hub_pos[0]), double(hub_pos[2]), traffic::GpsDestKind::kFestival, hub_cstr, vp.x, vp.z);
      }
    };
    auto toggle_fh2_map_waypoint_from_selection = [&]() {
      if (!is_fh2 || vehicles.empty()) return;
      const int sel_idx = ui4_host.fh2_map_state().selected_hub_idx;
      const char* hub_cstr = MultiGameUi4Host::fh2_map_hub_name(sel_idx);
      if (!hub_cstr || hub_cstr[0] == '\0') return;
      if (fh2_map_waypoint_active && fh2_map_waypoint_hub_idx == sel_idx) {
        fh2_map_waypoint_active = false;
        fh2_map_waypoint_hub_idx = -1;
        if (fh2_session) fh2_session->navigation().clear_gps();
        board_toast_timer = 2.8f;
        board_toast_title = "GPS WAYPOINT CLEARED";
        board_toast_detail = upper_ascii(hub_cstr);
      } else {
        sync_fh2_map_waypoint_from_selection();
        board_toast_timer = 3.2f;
        board_toast_title = "GPS ROUTE SET";
        board_toast_detail = "DESTINATION: " + upper_ascii(hub_cstr);
      }
    };

    while (running) {
      MultiGameControlActions actions{};
      bool post_race_restart_key = false;
      SDL_Event ev;
      while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_EVENT_WINDOW_FOCUS_GAINED) renderer.set_window_focused(true);
        if (ev.type == SDL_EVENT_WINDOW_FOCUS_LOST) renderer.set_window_focused(false);
        const bool overlay_open_ev = !game_shell.is_open() && ui4_host.active_screen() != MultiGameUiScreen::kHud;
        if (!game_shell.is_open() && ui4_host.active_screen() == MultiGameUiScreen::kTitle) {
          const bool dismiss_key =
              (ev.type == SDL_EVENT_KEY_DOWN && !ev.key.repeat &&
               (ev.key.key == SDLK_RETURN || ev.key.key == SDLK_KP_ENTER || ev.key.key == SDLK_SPACE));
          const bool dismiss_pad =
              (ev.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN &&
               (ev.gbutton.button == SDL_GAMEPAD_BUTTON_SOUTH || ev.gbutton.button == SDL_GAMEPAD_BUTTON_START));
          const bool dismiss_mouse =
              (ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN && ev.button.which != SDL_TOUCH_MOUSEID &&
               ev.button.button == SDL_BUTTON_LEFT);
          if (dismiss_key || dismiss_pad || dismiss_mouse) {
            ui4_host.set_screen(MultiGameUiScreen::kHud);
            std::printf("[%s] ui4-screen -> %s (%s)\n", badge.c_str(),
                        multi_game_ui_screen_name(ui4_host.active_screen()),
                        ui4_host.active_scene_name().empty() ? "fallback" : ui4_host.active_scene_name().c_str());
            continue;
          }
        }
        if (!game_shell.is_open() && ui4_host.active_screen() == MultiGameUiScreen::kPostRace &&
            ev.type == SDL_EVENT_KEY_DOWN && !ev.key.repeat && ev.key.scancode == SDL_SCANCODE_R) {
          post_race_restart_key = true;
          continue;
        }
        bool consumed_by_fh2_map = false;
        const bool fh2_map_active =
            is_fh2 && !game_shell.is_open() && ui4_host.active_screen() == MultiGameUiScreen::kMapOrSeason;
        if (fh2_map_active) {
          if (ev.type == SDL_EVENT_KEY_DOWN) {
            if (!ev.key.repeat && (ev.key.key == SDLK_LEFT || ev.key.key == SDLK_A)) {
              ui4_host.fh2_map_select_delta(-1);
              sync_fh2_map_waypoint_from_selection();
              consumed_by_fh2_map = true;
            } else if (!ev.key.repeat && (ev.key.key == SDLK_RIGHT || ev.key.key == SDLK_D)) {
              ui4_host.fh2_map_select_delta(+1);
              sync_fh2_map_waypoint_from_selection();
              consumed_by_fh2_map = true;
            } else if (ev.key.key == SDLK_UP || ev.key.key == SDLK_W) {
              ui4_host.fh2_map_pan_delta(0.0f, -0.05f);
              consumed_by_fh2_map = true;
            } else if (ev.key.key == SDLK_DOWN || ev.key.key == SDLK_S) {
              ui4_host.fh2_map_pan_delta(0.0f, +0.05f);
              consumed_by_fh2_map = true;
            } else if (ev.key.key == SDLK_EQUALS || ev.key.key == SDLK_KP_PLUS) {
              ui4_host.fh2_map_zoom_delta(+0.35f);
              consumed_by_fh2_map = true;
            } else if (ev.key.key == SDLK_MINUS || ev.key.key == SDLK_KP_MINUS) {
              ui4_host.fh2_map_zoom_delta(-0.35f);
              consumed_by_fh2_map = true;
            } else if (!ev.key.repeat && (ev.key.key == SDLK_TAB || ev.key.key == SDLK_F || ev.key.key == SDLK_Y)) {
              auto& ms = ui4_host.fh2_map_state();
              ms.filter_mode = (ms.filter_mode + 1) % 3;
              consumed_by_fh2_map = true;
            } else if (!ev.key.repeat && ev.key.key == SDLK_X) {
              toggle_fh2_map_waypoint_from_selection();
              consumed_by_fh2_map = true;
            } else if (!ev.key.repeat &&
                       (ev.key.key == SDLK_RETURN || ev.key.key == SDLK_KP_ENTER || ev.key.key == SDLK_SPACE)) {
              try_fh2_map_fast_travel();
              consumed_by_fh2_map = true;
            } else if (!ev.key.repeat && (ev.key.key == SDLK_ESCAPE || ev.key.key == SDLK_BACKSPACE)) {
              ui4_host.set_screen(MultiGameUiScreen::kHud);
              consumed_by_fh2_map = true;
            }
          } else if (ev.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
            switch (ev.gbutton.button) {
              case SDL_GAMEPAD_BUTTON_DPAD_LEFT:
                ui4_host.fh2_map_select_delta(-1);
                sync_fh2_map_waypoint_from_selection();
                consumed_by_fh2_map = true;
                break;
              case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:
                ui4_host.fh2_map_select_delta(+1);
                sync_fh2_map_waypoint_from_selection();
                consumed_by_fh2_map = true;
                break;
              case SDL_GAMEPAD_BUTTON_DPAD_UP:
                ui4_host.fh2_map_pan_delta(0.0f, -0.05f);
                consumed_by_fh2_map = true;
                break;
              case SDL_GAMEPAD_BUTTON_DPAD_DOWN:
                ui4_host.fh2_map_pan_delta(0.0f, +0.05f);
                consumed_by_fh2_map = true;
                break;
              case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER:
                ui4_host.fh2_map_zoom_delta(+0.35f);
                consumed_by_fh2_map = true;
                break;
              case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER:
                ui4_host.fh2_map_zoom_delta(-0.35f);
                consumed_by_fh2_map = true;
                break;
              case SDL_GAMEPAD_BUTTON_SOUTH:
                try_fh2_map_fast_travel();
                consumed_by_fh2_map = true;
                break;
              case SDL_GAMEPAD_BUTTON_EAST:
                ui4_host.set_screen(MultiGameUiScreen::kHud);
                consumed_by_fh2_map = true;
                break;
              case SDL_GAMEPAD_BUTTON_WEST:
                toggle_fh2_map_waypoint_from_selection();
                consumed_by_fh2_map = true;
                break;
              case SDL_GAMEPAD_BUTTON_NORTH: {
                auto& ms = ui4_host.fh2_map_state();
                ms.filter_mode = (ms.filter_mode + 1) % 3;
                consumed_by_fh2_map = true;
                break;
              }
              default:
                break;
            }
          } else if (ev.type == SDL_EVENT_GAMEPAD_AXIS_MOTION) {
            const float v = std::clamp(float(ev.gaxis.value) / 32767.0f, -1.0f, 1.0f);
            const float shaped = (std::fabs(v) <= 0.20f) ? 0.0f : v;
            if (ev.gaxis.axis == SDL_GAMEPAD_AXIS_LEFTX) {
              fh2_map_stick_x = shaped;
              consumed_by_fh2_map = true;
            } else if (ev.gaxis.axis == SDL_GAMEPAD_AXIS_LEFTY) {
              fh2_map_stick_y = shaped;
              consumed_by_fh2_map = true;
            }
          }
        } else {
          fh2_map_stick_x = 0.0f;
          fh2_map_stick_y = 0.0f;
        }
        if (consumed_by_fh2_map) {
          continue;
        }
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
          } else if (is_fh2 && !showroom_mode && !game_shell.is_open() && !overlay_open_ev && !photo_mode.active()) {
            if (ev.key.key == SDLK_H && !fh2_h2h.active() && fh2_session) {
              (void)start_fh2_h2h_live(assists_cfg.ai_difficulty);
            } else if ((ev.key.key == SDLK_RETURN || ev.key.key == SDLK_KP_ENTER) && fh2_champ_next_stage_ready &&
                       fh2_session && fh2_session->championship().is_active()) {
              if (launch_fh2_next_championship_stage()) {
                reset_rewind_all();
              }
            } else if ((ev.key.key == SDLK_RETURN || ev.key.key == SDLK_KP_ENTER) && fh2_intro_active && fh2_session &&
                       !fh2_session->opening().is_completed()) {
              populate_fh2_shell_starter_options();
              game_shell.open_starter_car_picker();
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
        input_host.handle_event(ev, actions, game_shell.is_open() || overlay_open_ev);
      }
      input_host.set_steering_mode(int(assists_cfg.steering_mode));
      input_host.sample_continuous(std::fabs(vehicles[0]->speed()), actions);
      if (actions.quit) running = false;
      if (actions.cycle_telemetry) {
        int next_p = int(tel_page) + 1;
        if (next_p > 4) next_p = -1;
        tel_page = static_cast<TelemetryPage>(next_p);
      }
      if (actions.next_radio) audio_host.next_station();
      if (actions.prev_radio) audio_host.prev_station();
      {
        const std::string cur_radio = audio_host.now_playing_label();
        if (actions.next_radio || actions.prev_radio || (!cur_radio.empty() && cur_radio != last_radio_label)) {
          last_radio_label = cur_radio;
          if (is_fh2) trigger_radio_toast(cur_radio);
        }
      }
      if (actions.toggle_mute) audio_host.toggle_mute();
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
        if (game_shell.is_open()) {
          game_shell.close();
        } else {
          ui4_host.set_screen(MultiGameUiScreen::kHud);
          game_shell.open(ShellScreen::kMainMenu);
        }
      }

      const bool overlay_open = !game_shell.is_open() && ui4_host.active_screen() != MultiGameUiScreen::kHud;
      if (is_fh2 && !showroom_mode && !game_shell.is_open() && !overlay_open && !photo_mode.active() &&
          actions.activate_or_h2h && fh2_session && !vehicles.empty()) {
        if (fh2_champ_next_stage_ready && fh2_session->championship().is_active()) {
          if (launch_fh2_next_championship_stage()) {
            reset_rewind_all();
          }
        } else if (fh2_car_meet_active) {
          (void)start_fh2_car_meet_showdown_live();
        } else if (!fh2_h2h.active() && !fh2_showdown.active && !showcase_dir.active() &&
                   !fh2_session->championship().is_active() && !fh2_session->bucket_list().is_active()) {
          const drive::Vec3 p0 = vehicles[0]->position();
          if (const auto* bl = find_fh2_nearby_bucket_list(p0.x, p0.z)) {
            (void)start_fh2_bucket_list_live(bl->id);
          } else {
            std::string hub_lbl;
            if (find_fh2_nearby_festival_or_hub(p0.x, p0.z, hub_lbl)) {
              ui4_host.set_screen(MultiGameUiScreen::kHud);
              game_shell.open(ShellScreen::kMainMenu);
            } else {
              bool near_drivatar = false;
              for (const auto& dr : fh2_road_ai.drivatars()) {
                if (!dr.active) continue;
                if (std::hypot(dr.position.x - p0.x, dr.position.z - p0.z) <= 120.0) {
                  near_drivatar = true;
                  break;
                }
              }
              if (near_drivatar) {
                (void)start_fh2_h2h_live(assists_cfg.ai_difficulty);
              }
            }
          }
        }
      }

      // Mouse-wheel zoom on FH2 World Map overlay.
      if (is_fh2 && !game_shell.is_open() && ui4_host.active_screen() == MultiGameUiScreen::kMapOrSeason &&
          std::fabs(actions.zoom_delta) > 1e-4f) {
        ui4_host.fh2_map_zoom_delta(-actions.zoom_delta * 0.55f);
      }

      int cur_win_w = int(fb_w), cur_win_h = int(fb_h);
      SDL_GetWindowSize(win, &cur_win_w, &cur_win_h);
      int cur_px_w = int(fb_w), cur_px_h = int(fb_h);
      SDL_GetWindowSizeInPixels(win, &cur_px_w, &cur_px_h);
      const float mouse_sx = cur_win_w > 0 ? float(cur_px_w) / float(cur_win_w) : 1.0f;
      const float mouse_sy = cur_win_h > 0 ? float(cur_px_h) / float(cur_win_h) : 1.0f;
      const float mx_px = actions.mouse_x * mouse_sx;
      const float my_px = actions.mouse_y * mouse_sy;

      auto dispatch_overlay_nav = [&](ShellNavInput nav) {
        const MultiGameUiScreen scr = ui4_host.active_screen();
        if (scr == MultiGameUiScreen::kPause) {
          if (nav == ShellNavInput::kBack) {
            ui4_host.set_screen(MultiGameUiScreen::kHud);
          } else if (is_fh2) {
            if (nav == ShellNavInput::kTabNext) {
              game_shell.set_fh2_pause_tab((game_shell.fh2_pause_tab() + 1) % 6);
            } else if (nav == ShellNavInput::kTabPrev) {
              game_shell.set_fh2_pause_tab((game_shell.fh2_pause_tab() + 5) % 6);
            } else if (nav == ShellNavInput::kUp || nav == ShellNavInput::kDown || nav == ShellNavInput::kLeft ||
                       nav == ShellNavInput::kRight) {
              game_shell.open(ShellScreen::kMainMenu);
              (void)game_shell.handle_input(nav);
              game_shell.close();
            } else if (nav == ShellNavInput::kConfirm) {
              game_shell.open(ShellScreen::kMainMenu);
              const ShellStepResult r = game_shell.handle_input(ShellNavInput::kConfirm);
              ui4_host.set_screen(MultiGameUiScreen::kHud);
              handle_shell_result(r);
            }
          }
        } else if (scr == MultiGameUiScreen::kControls) {
          if (nav == ShellNavInput::kBack) {
            ui4_host.set_screen(MultiGameUiScreen::kHud);
            if (controls_return_to_shell) {
              controls_return_to_shell = false;
              game_shell.open(ShellScreen::kMainMenu);
            }
          }
        } else if (scr == MultiGameUiScreen::kPreRace) {
          if (nav == ShellNavInput::kConfirm) {
            ui4_host.set_screen(MultiGameUiScreen::kHud);
            ShellStepResult r{};
            r.start_race = true;
            handle_shell_result(r);
          } else if (nav == ShellNavInput::kBack) {
            ui4_host.set_screen(MultiGameUiScreen::kHud);
          }
        } else if (scr == MultiGameUiScreen::kPostRace) {
          if (nav == ShellNavInput::kConfirm) {
            game_shell.open(ShellScreen::kPostRace);
            const ShellStepResult r = game_shell.handle_input(ShellNavInput::kConfirm);
            game_shell.close();
            ui4_host.set_screen(MultiGameUiScreen::kHud);
            handle_shell_result(r);
            if (is_fh2 && fh2_session && fh2_champ_next_stage_ready && launch_fh2_next_championship_stage()) {
              reset_rewind_all();
            }
          } else if (nav == ShellNavInput::kSecondary) {
            ShellStepResult r{};
            r.restart_race = true;
            handle_shell_result(r);
          } else if (nav == ShellNavInput::kBack) {
            ui4_host.set_screen(MultiGameUiScreen::kHud);
          }
        }
      };

      if (game_shell.is_open()) {
        if (actions.shell_nav != 0) {
          handle_shell_result(game_shell.handle_input(static_cast<ShellNavInput>(actions.shell_nav)));
        }
      } else if (overlay_open) {
        if (post_race_restart_key) {
          dispatch_overlay_nav(ShellNavInput::kSecondary);
        } else if (actions.shell_nav != 0) {
          dispatch_overlay_nav(static_cast<ShellNavInput>(actions.shell_nav));
        }
      }

      // Exact Anark UI4 mouse hit-testing (falls back to MultiGameShell::handle_pointer when no UI4 hit zones exist).
      if ((game_shell.is_open() || overlay_open) && (actions.mouse_moved || actions.mouse_clicked)) {
        if (is_fh2 && !last_ui_hits.empty()) {
          ui::HitZone hz{};
          if (ui::hit_test_zones(last_ui_hits, mx_px, my_px, hz)) {
            const bool clicked = actions.mouse_clicked;
            if (hz.group == ui::kHitTab) {
              if (clicked) {
                if (game_shell.is_open()) {
                  switch (game_shell.active_screen()) {
                    case ShellScreen::kMainMenu:
                      game_shell.set_fh2_pause_tab(hz.index);
                      break;
                    case ShellScreen::kGarage:
                      game_shell.set_garage_buy_mode(hz.index == 0);
                      break;
                    case ShellScreen::kUpgradeTuning:
                      game_shell.set_upgrade_tab(hz.index);
                      break;
                    case ShellScreen::kLiveryEditor:
                      game_shell.set_livery_tab(hz.index);
                      break;
                    default:
                      break;
                  }
                } else if (ui4_host.active_screen() == MultiGameUiScreen::kPause) {
                  game_shell.set_fh2_pause_tab(hz.index);
                }
              }
            } else if (hz.group == ui::kHitRow) {
              const size_t ridx = size_t(std::max(0, hz.index));
              if (game_shell.is_open()) {
                switch (game_shell.active_screen()) {
                  case ShellScreen::kMainMenu:
                    game_shell.set_main_cursor(ridx);
                    break;
                  case ShellScreen::kEventPicker:
                    game_shell.set_event_cursor(ridx);
                    break;
                  case ShellScreen::kGarage:
                    game_shell.set_garage_cursor(ridx);
                    break;
                  case ShellScreen::kUpgradeTuning:
                    if (game_shell.upgrade_tab() == 0) game_shell.set_upgrade_cursor(ridx);
                    else game_shell.set_tuning_cursor(ridx);
                    break;
                  case ShellScreen::kPerks:
                    game_shell.set_perk_cursor(ridx);
                    break;
                  case ShellScreen::kStarterCar:
                    game_shell.set_starter_cursor(ridx);
                    break;
                  case ShellScreen::kPreRace:
                    game_shell.set_prerace_cursor(ridx);
                    break;
                  default:
                    break;
                }
                if (clicked) {
                  handle_shell_result(game_shell.handle_input(ShellNavInput::kConfirm));
                }
              } else if (ui4_host.active_screen() == MultiGameUiScreen::kPause) {
                game_shell.set_main_cursor(ridx);
                if (clicked) dispatch_overlay_nav(ShellNavInput::kConfirm);
              }
            } else if (hz.group == ui::kHitConfirm) {
              if (clicked) {
                if (game_shell.is_open()) handle_shell_result(game_shell.handle_input(ShellNavInput::kConfirm));
                else dispatch_overlay_nav(ShellNavInput::kConfirm);
              }
            } else if (hz.group == ui::kHitCancel) {
              if (clicked) {
                if (game_shell.is_open()) handle_shell_result(game_shell.handle_input(ShellNavInput::kBack));
                else dispatch_overlay_nav(ShellNavInput::kBack);
              }
            } else if (hz.group == ui::kHitStepLeft || hz.group == ui::kHitStepRight) {
              if (clicked) {
                const ShellNavInput dir = (hz.group == ui::kHitStepLeft) ? ShellNavInput::kLeft : ShellNavInput::kRight;
                if (game_shell.is_open()) handle_shell_result(game_shell.handle_input(dir));
                else dispatch_overlay_nav(dir);
              }
            } else if (hz.group == kFh2HitFilter) {
              if (clicked) {
                if (game_shell.is_open()) {
                  if (game_shell.active_screen() == ShellScreen::kGarage) {
                    game_shell.cycle_garage_make_filter(+1);
                  } else {
                    handle_shell_result(game_shell.handle_input(ShellNavInput::kFilter));
                  }
                } else if (ui4_host.active_screen() == MultiGameUiScreen::kMapOrSeason) {
                  auto& ms = ui4_host.fh2_map_state();
                  ms.filter_mode = (ms.filter_mode + 1) % 3;
                }
              }
            } else if (hz.group == kFh2HitWheelspin) {
              if (clicked && game_shell.is_open()) {
                const ShellNavInput nav = (game_shell.active_screen() == ShellScreen::kWheelspin)
                                              ? ShellNavInput::kConfirm
                                              : ShellNavInput::kFilter;
                handle_shell_result(game_shell.handle_input(nav));
              }
            } else if (hz.group == kFh2HitMapHub) {
              if (!game_shell.is_open() && ui4_host.active_screen() == MultiGameUiScreen::kMapOrSeason) {
                ui4_host.fh2_map_state().selected_hub_idx = std::clamp(hz.index, 0, 5);
                if (clicked) {
                  try_fh2_map_fast_travel();
                } else {
                  sync_fh2_map_waypoint_from_selection();
                }
              }
            } else if (hz.group == kFh2HitHelpBtn) {
              if (clicked) {
                const ShellNavInput nav = (hz.index == 0)   ? ShellNavInput::kConfirm
                                          : (hz.index == 1) ? ShellNavInput::kBack
                                          : (hz.index == 2) ? ShellNavInput::kSecondary
                                                            : ShellNavInput::kFilter;
                if (game_shell.is_open()) {
                  handle_shell_result(game_shell.handle_input(nav));
                } else if (ui4_host.active_screen() == MultiGameUiScreen::kMapOrSeason) {
                  if (hz.index == 0) try_fh2_map_fast_travel();
                  else if (hz.index == 1) ui4_host.set_screen(MultiGameUiScreen::kHud);
                  else if (hz.index == 2) toggle_fh2_map_waypoint_from_selection();
                  else if (hz.index == 3) {
                    auto& ms = ui4_host.fh2_map_state();
                    ms.filter_mode = (ms.filter_mode + 1) % 3;
                  }
                } else {
                  dispatch_overlay_nav(nav);
                }
              }
            }
          } else if (actions.mouse_clicked && !game_shell.is_open() &&
                     ui4_host.active_screen() == MultiGameUiScreen::kMapOrSeason && fh2_session &&
                     fh2_session->can_fast_travel(/*is_hub=*/false) && cur_px_w > 0 && cur_px_h > 0) {
            // Fast Travel Anywhere: click any arbitrary map cursor spot and snap to nearest Anthem.nav road!
            const auto& ms = ui4_host.fh2_map_state();
            const float zoom = std::clamp(ms.zoom, 1.0f, 2.6f);
            const float half_u = 0.5f / zoom;
            const float half_v = 0.5f / zoom;
            float hu = 0.5f, hv = 0.5f;
            const char* sel_hub = MultiGameUi4Host::fh2_map_hub_name(ms.selected_hub_idx);
            std::array<float, 3> hpos{};
            if (sel_hub && world::try_hub_spawn_for_name(sel_hub, hpos)) {
              (void)fh2_map_world_to_uv(double(hpos[0]), double(hpos[2]), hu, hv);
            }
            const float cu =
                std::clamp(0.5f + ms.pan_u + (zoom > 1.05f ? (hu - 0.5f) * 0.65f : 0.0f), half_u, 1.0f - half_u);
            const float cv =
                std::clamp(0.5f + ms.pan_v + (zoom > 1.05f ? (hv - 0.5f) * 0.65f : 0.0f), half_v, 1.0f - half_v);
            const float vis_u0 = cu - half_u;
            const float vis_v0 = cv - half_v;
            const float nu = std::clamp(mx_px / float(cur_px_w), 0.0f, 1.0f);
            const float nv = std::clamp(my_px / float(cur_px_h), 0.0f, 1.0f);
            const float click_u = vis_u0 + nu * (2.0f * half_u);
            const float click_v = vis_v0 + nv * (2.0f * half_v);
            double wx = 0.0, wz = 0.0;
            if (fh2_map_uv_to_world(click_u, click_v, wx, wz)) {
              (void)fast_travel_fh2_to_world_pos(wx, wz, "SOUTHERN EUROPE ROAD", /*is_hub=*/false);
            }
          }
        } else if (game_shell.is_open()) {
          handle_shell_result(game_shell.handle_pointer(mx_px, my_px, uint32_t(std::max(1, cur_px_w)),
                                                        uint32_t(std::max(1, cur_px_h)), actions.mouse_clicked));
        }
      }

      if (!game_shell.is_open() && !overlay_open && actions.hot_swap_track_delta != 0 && !showroom_mode &&
          !hot_swap_tracks.empty()) {
        const size_t n = hot_swap_tracks.size();
        hot_swap_track_idx = (hot_swap_track_idx + n + size_t(actions.hot_swap_track_delta > 0 ? 1 : n - 1)) % n;
        (void)reload_world_or_hub(hot_swap_tracks[hot_swap_track_idx], 3u);
      }
      if (actions.toggle_pause && rewind_buf.is_rewinding_or_preview()) {
        actions.rewind_cancel = true;
        actions.toggle_pause = false;
      }
      if (actions.toggle_pause) {
        if (game_shell.is_open()) {
          handle_shell_result(game_shell.handle_input(ShellNavInput::kBack));
        } else if (ui4_host.active_screen() == MultiGameUiScreen::kControls) {
          dispatch_overlay_nav(ShellNavInput::kBack);
        } else if (ui4_host.active_screen() != MultiGameUiScreen::kHud) {
          ui4_host.set_screen(MultiGameUiScreen::kHud);
        } else if (is_fh2) {
          game_shell.open(ShellScreen::kMainMenu);
        } else {
          ui4_host.set_screen(MultiGameUiScreen::kPause);
        }
        std::printf("[%s] ui4-screen -> %s (%s)\n", badge.c_str(),
                    multi_game_ui_screen_name(ui4_host.active_screen()),
                    ui4_host.active_scene_name().empty() ? "fallback" : ui4_host.active_scene_name().c_str());
      }
      if (actions.toggle_map_season) {
        if (game_shell.is_open()) {
          game_shell.close();
        }
        const bool opening_map = (ui4_host.active_screen() != MultiGameUiScreen::kMapOrSeason);
        ui4_host.set_screen(opening_map ? MultiGameUiScreen::kMapOrSeason : MultiGameUiScreen::kHud);
        if (opening_map && is_fh2) {
          sync_fh2_shell_and_map_state();
          sync_fh2_map_selection_to_hub(active_fh2_hub_name());
        }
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
      const bool ui_blocking_camera = game_shell.is_open() || (ui4_host.active_screen() != MultiGameUiScreen::kHud);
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
      } else if (!ui_blocking_camera && replay_dir.is_active()) {
        if (actions.cycle_camera) replay_dir.cycle_camera(1);
        if (std::fabs(actions.orbit_yaw_delta) > 1e-4f || std::fabs(actions.orbit_pitch_delta) > 1e-4f ||
            std::fabs(actions.zoom_delta) > 1e-4f) {
          replay_dir.add_orbit(actions.orbit_yaw_delta, actions.orbit_pitch_delta, actions.zoom_delta);
        }
      } else if (!ui_blocking_camera && showroom_mode) {
        if (actions.cycle_camera) showroom_cam.cycle_preset(1);
        if (std::fabs(actions.orbit_yaw_delta) > 1e-4f || std::fabs(actions.orbit_pitch_delta) > 1e-4f) {
          showroom_cam.drag_orbit(actions.orbit_yaw_delta, actions.orbit_pitch_delta);
        }
        if (std::fabs(actions.zoom_delta) > 1e-4f) showroom_cam.zoom(actions.zoom_delta);
      } else if (!ui_blocking_camera) {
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
        const std::array<float, 3> fallback_paint =
            is_third_party ? kGridPaints[current_car_swap_idx % kGridPaints.size()] : mat_profile.default_hero_paint;
        const std::array<float, 3> swap_paint =
            resolve_oem_paint_for_car(catalog.get(), swappable_cars[current_car_swap_idx], fallback_paint);
        LoadedCarStats new_stats{};
        size_t new_idx = player_asset_idx;
        std::string swap_err;
        const bool swapped =
            is_third_party
                ? gpu_host.upload_procedural_car(swappable_cars[current_car_swap_idx], swap_paint, new_stats,
                                                 new_idx, swap_err)
                : gpu_host.load_and_upload_car(vfs, *catalog, swappable_cars[current_car_swap_idx], default_car,
                                               mat_profile, new_stats, new_idx, swap_err);
        if (swapped) {
          car_stats = new_stats;
          active_car_label = resolve_car_label(car_stats.media_name);
          player_asset_idx = new_idx;
          if (!car_asset_indices.empty()) car_asset_indices[0] = player_asset_idx;
          if (!car_media_names.empty()) car_media_names[0] = car_stats.media_name;
          if (!car_paints.empty()) {
            car_paints[0] = resolve_oem_paint_for_car(catalog.get(), car_stats.media_name, fallback_paint);
          }
          if (fh2_session) {
            (void)fh2_session->car_challenges().select_car_by_media(car_stats.media_name);
          }
          apply_swapped_car_physics(/*apply_shell_upgrades=*/false);
          (void)load_engine_audio_for_car(car_stats.media_name, vehicles[0]->params().redline_rpm);
          std::printf("[%s] hot-swap car -> %s (paint=(%.2f,%.2f,%.2f) real_xma_engine=%d bank=%s)\n", badge.c_str(),
                      car_stats.media_name.c_str(), car_paints[0][0], car_paints[0][1], car_paints[0][2],
                      audio_host.using_real_xma_engine() ? 1 : 0,
                      audio_host.active_engine_bank_name().empty() ? "-" : audio_host.active_engine_bank_name().c_str());
        }
      }

      const auto now_clock = std::chrono::steady_clock::now();
      const double dt = std::clamp(std::chrono::duration<double>(now_clock - prev_clock).count(), 0.0, 0.05);
      prev_clock = now_clock;
      elapsed_sec += float(dt);
      if (radio_toast_timer > 0.0f) {
        radio_toast_timer = std::max(0.0f, radio_toast_timer - float(dt));
      }
      if (is_fh2 && !game_shell.is_open() && ui4_host.active_screen() == MultiGameUiScreen::kMapOrSeason &&
          (std::fabs(fh2_map_stick_x) > 1e-3f || std::fabs(fh2_map_stick_y) > 1e-3f)) {
        ui4_host.fh2_map_pan_delta(fh2_map_stick_x * float(dt) * 0.55f, fh2_map_stick_y * float(dt) * 0.55f);
      }
      const bool sim_paused = (ui4_host.active_screen() == MultiGameUiScreen::kPause) ||
                              (ui4_host.active_screen() == MultiGameUiScreen::kControls) ||
                              (ui4_host.active_screen() == MultiGameUiScreen::kPreRace) ||
                              (ui4_host.active_screen() == MultiGameUiScreen::kPostRace) ||
                              (is_fh2 && ui4_host.active_screen() == MultiGameUiScreen::kMapOrSeason) ||
                              photo_mode.active() || game_shell.is_open();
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
        if (assists_cfg.rewind_enabled && actions.rewind_trigger && rewind_buf.can_rewind()) {
          if (!rewind_buf.is_rewinding_or_preview()) {
            rewind_sidecar.capture_pre_rewind(capture_rewind_sidecar_now());
          }
          (void)rewind_buf.begin_rewind_step(MultiCarRewindBuffer::kDefaultStepBackS);
        }
        if (rewind_buf.is_rewinding_or_preview()) {
          auto vcopy = snapshot_vehicles_vec();
          RewindAuxSnapshot aux{};
          if (actions.rewind_confirm) {
            double resumed_t = vfx_time;
            (void)rewind_buf.confirm_resume(vcopy, consumables, pit_ctrls, resumed_t, &aux);
            restore_vehicles_vec(vcopy);
            vfx_time = resumed_t;
            restore_rewind_sidecar(rewind_sidecar.find_nearest(resumed_t));
            rewind_sidecar.truncate_after(resumed_t);
            sim_accum = 0.0;
          } else if (actions.rewind_cancel) {
            double restored_t = vfx_time;
            rewind_buf.cancel_rewind(vcopy, consumables, pit_ctrls, restored_t, &aux);
            restore_vehicles_vec(vcopy);
            vfx_time = restored_t;
            restore_rewind_sidecar(rewind_sidecar.pre_rewind());
            sim_accum = 0.0;
          } else {
            (void)rewind_buf.step_rewind_flow(dt, &vcopy, &consumables, &pit_ctrls, &aux);
            restore_vehicles_vec(vcopy);
            restore_rewind_sidecar(rewind_sidecar.find_nearest(rewind_buf.current_scrub_time_s()));
            update_field_fx(float(dt));
          }
        } else {
          sim_accum += dt;
          int steps_this_frame = 0;
          drive::Input effective_in = actions.drive_input;
          if (actions.clutch_hold) {
            effective_in.clutch = std::max(effective_in.clutch, 1.0);
          }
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
                if (fh2_fnf_active && !fh2_session->fnf_events().empty()) {
                  fh2_fnf_active = false;
                  fh2_fnf_has_finish = false;
                  (void)fh2_session->complete_fnf_event(fh2_fnf_event_idx);
                  sync_fh2_garage_ownership_to_shell();
                  populate_fh2_shell_career_events();
                } else if (!fh2_session->championship().is_active() && !fh2_champ_next_stage_ready) {
                  fh2_session->progression().add_credits(int64_t(total_award_cr), false);
                  (void)fh2_session->progression().add_xp(int(sum.xp_earned), false);
                }
                sync_fh2_shell_and_map_state();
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
      if (!vehicles.empty()) {
        const double cur_rpm = vehicles[0]->rpm();
        if (have_prev_player_rpm && dt > 1e-4) {
          player_rpm_rate = std::clamp((cur_rpm - prev_player_rpm) / dt, -30000.0, 30000.0);
        } else {
          player_rpm_rate = 0.0;
        }
        prev_player_rpm = cur_rpm;
        have_prev_player_rpm = true;
      }
      if (const auto* rp0 = racing_line ? director.racer(0) : nullptr) {
        if (rp0->lap > prev_player_lap) {
          if (prev_player_lap_s > 0.5) {
            player_last_lap_s = prev_player_lap_s;
          } else if (rp0->best_lap_s > 0.5) {
            player_last_lap_s = rp0->best_lap_s;
          }
          prev_player_lap = rp0->lap;
        }
        prev_player_lap_s = rp0->current_lap_s;
      }

      // Push live telemetry to the lock-free SDL3 real-time audio mixer.
      {
        const audio::LiveAudioTelemetry atel = build_live_audio_telemetry(actions.drive_input.handbrake);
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
        const float dx = view.eye[0] - gx, dy = view.eye[1] - gy, dz = view.eye[2] - gz;
        const float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
        if (game_shell.is_open()) {
          const float ang = 0.62f;
          eye = {gx + std::sin(ang) * 7.0f, gy + 1.35f, gz + std::cos(ang) * 7.0f};
          build_vulkan_camera_vp(eye, {gx, gy, gz}, 38.0f, aspect, 0.15f, 1200.0f, vp);
          cam_proj = compute_vulkan_proj_params(38.0f, aspect, 0.15f, 1200.0f);
        } else if (dist < 3.6f || dist > 18.0f) {
          const float ang = 0.65f + elapsed_sec * 0.25f;
          eye = {gx + std::sin(ang) * 5.6f, gy + 1.25f, gz + std::cos(ang) * 5.6f};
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

      const bool fullscreen_overlay = !game_shell.is_open() && is_fullscreen_overlay_screen(ui4_host.active_screen());
      const bool want_mirror = !autovista_active && !fullscreen_overlay && should_show_rearview_mirror(is_cockpit) &&
                               gpu_host.has_rearview_mirror();
      const std::string display_track_label = resolve_track_label(track_label, track_label);
      if (game_shell.is_open()) {
        ensure_shell_visible_artwork();
        ui_list.clear();
        const Fh2RetailMenuContext fh2_mctx = is_fh2 ? build_fh2_retail_menu_ctx(double(elapsed_sec))
                                                     : Fh2RetailMenuContext{};
        if (!is_fh2 || !draw_fh2_retail_shell_screen(game_shell, fh2_mctx, rw, rh, ui_list)) {
          game_shell.render(ui_list, rw, rh, display_track_label, active_car_label);
        }
      } else if (autovista_active) {
        ui_list.clear();
        const auto av_specs = build_autovista_specs();
        autovista.build_hud(ui_list, rw, rh, vp, vehicles[0]->position(), vehicles[0]->orientation(), av_specs);
      } else {
        const auto mm_cars = build_minimap_markers();
        const std::string career_line = build_career_status();
        const std::string radio_line = audio_host.now_playing_label();
        const auto ui_vm = build_ui_view_model(career_line, radio_line, double(elapsed_sec));
        const std::string active_hub = active_fh2_hub_name();
        const Fh2RetailMenuContext fh2_mctx = is_fh2 ? build_fh2_retail_menu_ctx(double(elapsed_sec))
                                                     : Fh2RetailMenuContext{};
        HudModeOverlay mode_ov = build_mode_overlay(false);
        mode_ov.show_mirror = want_mirror;
        if (is_fh2 && !showroom_mode && !mode_ov.hide_all_hud && !fullscreen_overlay &&
            ui4_host.active_screen() == MultiGameUiScreen::kHud) {
          mode_ov.has_view_proj = true;
          std::copy(vp, vp + 16, mode_ov.view_proj.begin());
          mode_ov.camera_eye = eye;
          mode_ov.drivatar_tags.reserve(fh2_road_ai.drivatars().size());
          for (const auto& dr : fh2_road_ai.drivatars()) {
            if (!dr.active) continue;
            mode_ov.drivatar_tags.push_back(DrivatarHudTag{
                {float(dr.position.x), float(dr.position.y), float(dr.position.z)},
                dr.name,
                dr.car_class,
                dr.pi,
            });
          }
          if (fh2_h2h.active() && fh2_h2h.rival_vehicle()) {
            const drive::Vec3 hp = fh2_h2h.rival_vehicle()->position();
            mode_ov.drivatar_tags.push_back(DrivatarHudTag{
                {float(hp.x), float(hp.y), float(hp.z)},
                fh2_h2h.rival_name() + " [H2H]",
                "H2H",
                800,
            });
          }
        }
        bool fh2_retail_hud_drawn = false;
        build_gpu_hud(renderer, ui_bridge, gauge_host, &ui4_host, ui_vm, float(dt), *vehicles[0], consumables[0],
                      racing_line ? director.racer(0) : nullptr, racing_line, mm_cars, total_cars, tel_page, is_fh2,
                      active_hub, badge, active_car_label, display_track_label, gpu_label, cam_name, radio_line,
                      audio_host.active_vo_subtitle(), career_line, mode_ov, rw, rh, cfg.metric_units, ui_list,
                      is_fh2 ? &fh2_mctx : nullptr, &fh2_retail_hud_drawn);
        const std::string cd_label = race_flow.countdown_label();
        if (!cd_label.empty() && ui4_host.active_screen() == MultiGameUiScreen::kHud && !fh2_retail_hud_drawn) {
          const uint32_t cd_acc = is_fm4 ? ui::rgba(198, 28, 42, 255)
                                         : (is_fm3 ? ui::rgba(220, 44, 40, 255) : ui::rgba(246, 152, 24, 255));
          game_shell.render_countdown_overlay(ui_list, rw, rh, cd_label, race_flow.countdown_progress_01(), cd_acc);
        }
      }
      last_ui_hits.assign(ui_list.hits().begin(), ui_list.hits().end());
      flush_ui_atlas_patches();
      renderer.set_ui(ui_list.items());
      update_cockpit_gauge_overlay(is_cockpit);
      update_rearview_mirror(rw, rh, want_mirror);

      const auto poses = build_poses_with_fx(is_cockpit);
      gpu_host.set_frame_state(vp, eye, sky_sample, poses, has_tod ? &tod_state : nullptr, elapsed_sec);
      push_frame_vfx(eye, elapsed_sec);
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
  std::vector<audio::LiveAudioTelemetry> live_audio_frames;
  if (!cfg.audio_out.empty()) live_audio_frames.reserve(size_t(total_steps));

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
    if (!vehicles.empty()) {
      const double cur_rpm = vehicles[0]->rpm();
      if (have_prev_player_rpm) {
        player_rpm_rate = std::clamp((cur_rpm - prev_player_rpm) / drive::Vehicle::kStep, -30000.0, 30000.0);
      }
      prev_player_rpm = cur_rpm;
      have_prev_player_rpm = true;
    }
    if (const auto* rp0 = racing_line ? director.racer(0) : nullptr) {
      if (rp0->lap > prev_player_lap) {
        if (prev_player_lap_s > 0.5) player_last_lap_s = prev_player_lap_s;
        else if (rp0->best_lap_s > 0.5) player_last_lap_s = rp0->best_lap_s;
        prev_player_lap = rp0->lap;
      }
      prev_player_lap_s = rp0->current_lap_s;
    }
    if (!cfg.audio_out.empty()) {
      live_audio_frames.push_back(build_live_audio_telemetry(/*handbrake_override=*/false));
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

      const bool fullscreen_overlay =
          !cfg.photo_mode && !game_shell.is_open() && is_fullscreen_overlay_screen(ui4_host.active_screen());
      const bool want_mirror = !cfg.photo_mode && !autovista_active && !fullscreen_overlay &&
                               should_show_rearview_mirror(is_cockpit) && gpu_host.has_rearview_mirror();
      const std::string display_track_label = resolve_track_label(track_label, track_label);
      if (game_shell.is_open() && !cfg.photo_mode) {
        ensure_shell_visible_artwork();
        ui_list.clear();
        const Fh2RetailMenuContext fh2_mctx =
            is_fh2 ? build_fh2_retail_menu_ctx(double(step) * drive::Vehicle::kStep) : Fh2RetailMenuContext{};
        if (!is_fh2 || !draw_fh2_retail_shell_screen(game_shell, fh2_mctx, fb_w, fb_h, ui_list)) {
          game_shell.render(ui_list, fb_w, fb_h, display_track_label, active_car_label);
        }
      } else if (autovista_active && !cfg.photo_mode) {
        ui_list.clear();
        const auto av_specs = build_autovista_specs();
        autovista.build_hud(ui_list, fb_w, fb_h, vp, vehicles[0]->position(), vehicles[0]->orientation(), av_specs);
      } else {
        const auto mm_cars = build_minimap_markers();
        const std::string career_line = build_career_status();
        const std::string radio_line = audio_host.now_playing_label();
        const auto ui_vm = build_ui_view_model(career_line, radio_line, double(step) * drive::Vehicle::kStep);
        const std::string active_hub = active_fh2_hub_name();
        const Fh2RetailMenuContext fh2_mctx =
            is_fh2 ? build_fh2_retail_menu_ctx(double(step) * drive::Vehicle::kStep) : Fh2RetailMenuContext{};
        MultiGameUi4Host* active_ui4 = !cfg.photo_mode ? &ui4_host : nullptr;
        HudModeOverlay mode_ov = build_mode_overlay(cfg.photo_mode);
        mode_ov.show_mirror = want_mirror;
        if (is_fh2 && !showroom_mode && !mode_ov.hide_all_hud && !fullscreen_overlay &&
            (!active_ui4 || active_ui4->active_screen() == MultiGameUiScreen::kHud)) {
          mode_ov.has_view_proj = true;
          std::copy(vp, vp + 16, mode_ov.view_proj.begin());
          mode_ov.camera_eye = eye;
          mode_ov.drivatar_tags.reserve(fh2_road_ai.drivatars().size());
          for (const auto& dr : fh2_road_ai.drivatars()) {
            if (!dr.active) continue;
            mode_ov.drivatar_tags.push_back(DrivatarHudTag{
                {float(dr.position.x), float(dr.position.y), float(dr.position.z)},
                dr.name,
                dr.car_class,
                dr.pi,
            });
          }
          if (fh2_h2h.active() && fh2_h2h.rival_vehicle()) {
            const drive::Vec3 hp = fh2_h2h.rival_vehicle()->position();
            mode_ov.drivatar_tags.push_back(DrivatarHudTag{
                {float(hp.x), float(hp.y), float(hp.z)},
                fh2_h2h.rival_name() + " [H2H]",
                "H2H",
                800,
            });
          }
        }
        build_gpu_hud(renderer, ui_bridge, gauge_host, active_ui4, ui_vm, float(drive::Vehicle::kStep), *vehicles[0],
                      consumables[0], racing_line ? director.racer(0) : nullptr, racing_line, mm_cars, total_cars,
                      tel_page, is_fh2, active_hub, badge, active_car_label, display_track_label, gpu_label, cam_name,
                      radio_line, audio_host.active_vo_subtitle(), career_line, mode_ov, fb_w, fb_h, cfg.metric_units,
                      ui_list, is_fh2 ? &fh2_mctx : nullptr);
      }
      flush_ui_atlas_patches();
      renderer.set_ui(ui_list.items());
      update_cockpit_gauge_overlay(is_cockpit);
      update_rearview_mirror(fb_w, fb_h, want_mirror);

      const auto poses = build_poses_with_fx(is_cockpit);
      const float shot_time_sec = float(double(step) * drive::Vehicle::kStep);
      gpu_host.set_frame_state(vp, eye, sky_sample, poses, has_tod ? &tod_state : nullptr, shot_time_sec);
      push_frame_vfx(eye, shot_time_sec);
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
  // loops + tyre/wind/off-road gravel + traffic Doppler + FM3 loose .xma / FH2 MP3 soundtrack through LiveMultiTitleMixer.
  if (!cfg.audio_out.empty() && !live_audio_frames.empty()) {
    audio::MultiTitleAudioStats astats{};
    std::string aerr;
    if (audio_host.render_wav_capture(cfg.audio_out, live_audio_frames, drive::Vehicle::kStep, &astats, &aerr)) {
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
