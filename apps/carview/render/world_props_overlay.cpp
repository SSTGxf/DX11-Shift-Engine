// Dynamic world-space overlay geometry builder for Showroom::set_world_overlay.
#include "render/world_props_overlay.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>

namespace carview {
namespace {

using V3 = std::array<float, 3>;

uint8_t f_to_u8(float v) {
  return uint8_t(std::clamp(int(std::lround(v * 255.0f)), 0, 255));
}

int8_t pack_n8(float v) {
  return int8_t(std::clamp(int(std::lround(std::clamp(v, -1.0f, 1.0f) * 127.0f)), -127, 127));
}

WorldVertex make_wv(const V3& p, const V3& n, std::array<uint8_t, 4> rgba, float u = 0.0f, float v = 0.0f) {
  WorldVertex wv{};
  wv.position[0] = p[0];
  wv.position[1] = p[1];
  wv.position[2] = p[2];
  wv.normal[0] = pack_n8(n[0]);
  wv.normal[1] = pack_n8(n[1]);
  wv.normal[2] = pack_n8(n[2]);
  wv.normal[3] = 0;
  wv.uv0[0] = u;
  wv.uv0[1] = v;
  wv.uv1[0] = u;
  wv.uv1[1] = v;
  wv.colour[0] = rgba[0];
  wv.colour[1] = rgba[1];
  wv.colour[2] = rgba[2];
  wv.colour[3] = rgba[3];
  return wv;
}

void push_quad(std::vector<WorldVertex>& out, const V3& a, const V3& b, const V3& c, const V3& d, const V3& n,
               std::array<uint8_t, 4> rgba) {
  out.push_back(make_wv(a, n, rgba, 0.0f, 0.0f));
  out.push_back(make_wv(b, n, rgba, 1.0f, 0.0f));
  out.push_back(make_wv(c, n, rgba, 1.0f, 1.0f));
  out.push_back(make_wv(a, n, rgba, 0.0f, 0.0f));
  out.push_back(make_wv(c, n, rgba, 1.0f, 1.0f));
  out.push_back(make_wv(d, n, rgba, 0.0f, 1.0f));
}

void push_box(std::vector<WorldVertex>& out, const V3& center, float yaw_rad, const V3& half_ext,
              std::array<uint8_t, 4> rgba) {
  const float cy = std::cos(yaw_rad), sy = std::sin(yaw_rad);
  auto xform = [&](float lx, float ly, float lz) -> V3 {
    return {center[0] + cy * lx + sy * lz, center[1] + ly, center[2] - sy * lx + cy * lz};
  };
  const float hx = half_ext[0], hy = half_ext[1], hz = half_ext[2];
  const V3 p000 = xform(-hx, -hy, -hz), p100 = xform(hx, -hy, -hz);
  const V3 p110 = xform(hx, hy, -hz), p010 = xform(-hx, hy, -hz);
  const V3 p001 = xform(-hx, -hy, hz), p101 = xform(hx, -hy, hz);
  const V3 p111 = xform(hx, hy, hz), p011 = xform(-hx, hy, hz);
  push_quad(out, p001, p101, p111, p011, {sy, 0.0f, cy}, rgba);
  push_quad(out, p100, p000, p010, p110, {-sy, 0.0f, -cy}, rgba);
  push_quad(out, p101, p100, p110, p111, {cy, 0.0f, -sy}, rgba);
  push_quad(out, p000, p001, p011, p010, {-cy, 0.0f, sy}, rgba);
  push_quad(out, p011, p111, p110, p010, {0.0f, 1.0f, 0.0f}, rgba);
}

void append_skid_ribbon(std::span<const world::SkidVertex> src, double origin_x, double origin_z, float y_lift,
                        std::vector<WorldVertex>& out) {
  const size_t n = (src.size() / 3u) * 3u;
  for (size_t i = 0; i < n; ++i) {
    const auto& s = src[i];
    out.push_back(make_wv({float(double(s.pos[0]) - origin_x), s.pos[1] + y_lift, float(double(s.pos[2]) - origin_z)},
                          s.normal, s.rgba, s.uv[0], s.uv[1]));
  }
}

float smoothstep_f(float edge0, float edge1, float x) {
  const float t = std::clamp((x - edge0) / std::max(edge1 - edge0, 1e-4f), 0.0f, 1.0f);
  return t * t * (3.0f - 2.0f * t);
}

std::array<uint8_t, 4> ocean_vertex_rgba(float vx, float vz, float cx, float cz, const std::array<float, 3>& deep_rgb) {
  const float dist = std::hypot(vx - cx, vz - cz);
  // Keep near shoreline clear for real animated coastal water, and dissolve alpha to 0 before the
  // horizon so kFlagUnlitVertexColor never renders a dark fogless band against the sky dome.
  const float near_in = smoothstep_f(180.0f, 440.0f, dist);
  const float far_out = 1.0f - smoothstep_f(900.0f, 2350.0f, dist);
  const float alpha = 0.55f * near_in * far_out;
  const float haze_t = smoothstep_f(320.0f, 2100.0f, dist);
  // Compensate for world_frag.glsl pow(v_colour.rgb, 2.2) so ocean stays luminous azure -> sky haze.
  const std::array<float, 3> sea_srgb{
      std::max(deep_rgb[0], 0.26f),
      std::max(deep_rgb[1], 0.54f),
      std::max(deep_rgb[2], 0.72f),
  };
  constexpr std::array<float, 3> kHorizonHaze{0.66f, 0.78f, 0.88f};
  return {
      f_to_u8(sea_srgb[0] + (kHorizonHaze[0] - sea_srgb[0]) * haze_t),
      f_to_u8(sea_srgb[1] + (kHorizonHaze[1] - sea_srgb[1]) * haze_t),
      f_to_u8(sea_srgb[2] + (kHorizonHaze[2] - sea_srgb[2]) * haze_t),
      f_to_u8(alpha),
  };
}

void append_ocean_grid(float sea_y, const std::array<float, 3>& deep_rgb, double origin_x, double origin_z,
                       const V3& eye_world, std::vector<WorldVertex>& out) {
  constexpr int kGrid = 8;
  constexpr float kHalfSpan = 2600.0f;
  const float cx = float(double(eye_world[0]) - origin_x);
  const float cz = float(double(eye_world[2]) - origin_z);
  const float step = (2.0f * kHalfSpan) / float(kGrid);
  const V3 up{0.0f, 1.0f, 0.0f};
  for (int ix = 0; ix < kGrid; ++ix) {
    const float x0 = cx - kHalfSpan + step * float(ix);
    const float x1 = x0 + step;
    for (int iz = 0; iz < kGrid; ++iz) {
      const float z0 = cz - kHalfSpan + step * float(iz);
      const float z1 = z0 + step;
      const auto c00 = ocean_vertex_rgba(x0, z0, cx, cz, deep_rgb);
      const auto c10 = ocean_vertex_rgba(x1, z0, cx, cz, deep_rgb);
      const auto c11 = ocean_vertex_rgba(x1, z1, cx, cz, deep_rgb);
      const auto c01 = ocean_vertex_rgba(x0, z1, cx, cz, deep_rgb);
      if (c00[3] == 0u && c10[3] == 0u && c11[3] == 0u && c01[3] == 0u) continue;
      out.push_back(make_wv({x0, sea_y, z0}, up, c00, 0.0f, 0.0f));
      out.push_back(make_wv({x1, sea_y, z0}, up, c10, 1.0f, 0.0f));
      out.push_back(make_wv({x1, sea_y, z1}, up, c11, 1.0f, 1.0f));
      out.push_back(make_wv({x0, sea_y, z0}, up, c00, 0.0f, 0.0f));
      out.push_back(make_wv({x1, sea_y, z1}, up, c11, 1.0f, 1.0f));
      out.push_back(make_wv({x0, sea_y, z1}, up, c01, 0.0f, 1.0f));
    }
  }
}

void append_checkpoints(const std::vector<CheckpointArchGpuPose>& cps, double origin_x, double origin_z,
                        std::vector<WorldVertex>& out) {
  for (const auto& cp : cps) {
    const float cx = float(double(cp.center[0]) - origin_x);
    const float cy = cp.center[1];
    const float cz = float(double(cp.center[2]) - origin_z);
    const float hw = std::clamp(cp.width_m * 0.5f, 3.0f, 22.0f);
    const float h = cp.is_finish ? 7.2f : 5.4f;
    const float cyaw = std::cos(cp.heading_rad), syaw = std::sin(cp.heading_rad);
    const std::array<uint8_t, 4> pillar_col =
        cp.is_finish ? std::array<uint8_t, 4>{245, 210, 48, 240}
                     : std::array<uint8_t, 4>{f_to_u8(cp.accent_rgb[0]), f_to_u8(cp.accent_rgb[1]),
                                              f_to_u8(cp.accent_rgb[2]), 235};
    const V3 left_p{cx - cyaw * hw, cy + h * 0.5f, cz + syaw * hw};
    const V3 right_p{cx + cyaw * hw, cy + h * 0.5f, cz - syaw * hw};
    push_box(out, left_p, cp.heading_rad, {0.35f, h * 0.5f, 0.35f}, pillar_col);
    push_box(out, right_p, cp.heading_rad, {0.35f, h * 0.5f, 0.35f}, pillar_col);
    push_box(out, {cx, cy + h - 0.55f, cz}, cp.heading_rad, {hw + 0.35f, 0.55f, 0.25f}, pillar_col);
  }
}

void append_bonus_boards(const std::vector<BonusBoardPose>& boards, double origin_x, double origin_z,
                         std::vector<WorldVertex>& out) {
  for (const auto& b : boards) {
    const float cx = float(double(b.position[0]) - origin_x);
    const float cy = b.position[1];
    const float cz = float(double(b.position[2]) - origin_z);
    const std::array<uint8_t, 4> board_col =
        b.is_fast_travel ? std::array<uint8_t, 4>{250, 196, 36, 245} : std::array<uint8_t, 4>{224, 52, 180, 245};
    push_box(out, {cx, cy + 1.05f, cz}, b.yaw_rad, {0.95f, 0.65f, 0.12f}, board_col);
    push_box(out, {cx, cy + 0.35f, cz}, b.yaw_rad, {0.10f, 0.35f, 0.10f}, {90, 90, 96, 240});
  }
}

void append_festival_banners(const std::vector<FestivalBannerGpuPose>& banners, double origin_x, double origin_z,
                             float real_time_sec, std::vector<WorldVertex>& out) {
  for (const auto& bn : banners) {
    const float cx = float(double(bn.position[0]) - origin_x);
    const float cy = bn.position[1];
    const float cz = float(double(bn.position[2]) - origin_z);
    const float h = std::clamp(bn.height_m, 2.5f, 16.0f);
    const float flutter = std::sin(real_time_sec * 3.8f + bn.sway_rad) * 0.22f;
    const std::array<uint8_t, 4> col =
        bn.style == 0 ? std::array<uint8_t, 4>{255, 68, 128, 235} : std::array<uint8_t, 4>{38, 214, 245, 235};
    push_box(out, {cx, cy + h * 0.5f, cz}, bn.yaw_rad, {0.09f, h * 0.5f, 0.09f}, {225, 225, 230, 240});
    push_box(out, {cx + flutter * 0.35f, cy + h * 0.72f, cz}, bn.yaw_rad + flutter * 0.25f, {0.90f, h * 0.26f, 0.06f},
             col);
  }
}

void append_speed_traps(const std::vector<SpeedTrapGpuPose>& traps, double origin_x, double origin_z,
                        std::vector<WorldVertex>& out) {
  for (const auto& tr : traps) {
    const float cx = float(double(tr.position[0]) - origin_x);
    const float cy = tr.position[1];
    const float cz = float(double(tr.position[2]) - origin_z);
    const float hw = 5.5f;
    const float cyaw = std::cos(tr.yaw_rad), syaw = std::sin(tr.yaw_rad);
    const std::array<uint8_t, 4> accent =
        tr.triggered ? std::array<uint8_t, 4>{42, 240, 145, 235} : std::array<uint8_t, 4>{255, 76, 52, 235};
    push_box(out, {cx - cyaw * hw, cy + 2.4f, cz + syaw * hw}, tr.yaw_rad, {0.22f, 2.4f, 0.22f}, accent);
    push_box(out, {cx + cyaw * hw, cy + 2.4f, cz - syaw * hw}, tr.yaw_rad, {0.22f, 2.4f, 0.22f}, accent);
    push_box(out, {cx, cy + 4.7f, cz}, tr.yaw_rad, {hw + 0.2f, 0.32f, 0.22f}, {32, 34, 40, 240});
  }
}

void append_fallback_showcase_rival(const ShowcaseRivalGpuPose& rv, double origin_x, double origin_z,
                                    std::vector<WorldVertex>& out) {
  if (!rv.active) return;
  const float cx = float(double(rv.position[0]) - origin_x);
  const float cy = rv.position[1];
  const float cz = float(double(rv.position[2]) - origin_z);
  const float s = std::clamp(rv.scale, 0.3f, 8.0f);
  const std::array<uint8_t, 4> col =
      rv.kind == 0 ? std::array<uint8_t, 4>{224, 38, 34, 245} : std::array<uint8_t, 4>{210, 214, 224, 245};
  push_box(out, {cx, cy, cz}, rv.yaw_rad, {1.2f * s, 1.1f * s, 6.2f * s}, col);
  if (rv.kind == 0) {
    push_box(out, {cx, cy + 0.2f * s, cz}, rv.yaw_rad, {6.5f * s, 0.22f * s, 1.5f * s}, col);
  }
}

}  // namespace

void WorldPropsOverlay::set_ocean_plane(bool enabled, float sea_level_y, std::array<float, 3> deep_color) {
  ocean_enabled_ = enabled;
  ocean_sea_level_y_ = std::isfinite(sea_level_y) ? sea_level_y : 0.0f;
  for (size_t i = 0; i < 3; ++i) {
    ocean_deep_color_[i] = std::isfinite(deep_color[i]) ? std::clamp(deep_color[i], 0.0f, 1.0f) : 0.0f;
  }
}

void WorldPropsOverlay::set_checkpoints(std::span<const CheckpointArchGpuPose> checkpoints) {
  checkpoints_.assign(checkpoints.begin(), checkpoints.end());
}

void WorldPropsOverlay::set_bonus_boards(std::span<const BonusBoardPose> boards) {
  boards_.assign(boards.begin(), boards.end());
}

void WorldPropsOverlay::set_festival_banners(std::span<const FestivalBannerGpuPose> banners) {
  banners_.assign(banners.begin(), banners.end());
}

void WorldPropsOverlay::set_speed_traps(std::span<const SpeedTrapGpuPose> traps) {
  speed_traps_.assign(traps.begin(), traps.end());
}

void WorldPropsOverlay::set_showcase_rival(const ShowcaseRivalGpuPose& rival) {
  showcase_rival_ = rival;
}

void WorldPropsOverlay::set_racing_line(std::span<const world::SkidVertex> line_tris) {
  racing_line_.assign(line_tris.begin(), line_tris.end());
}

void WorldPropsOverlay::set_gps_ribbon(std::span<const world::SkidVertex> gps_tris) {
  gps_ribbon_.assign(gps_tris.begin(), gps_tris.end());
}

void WorldPropsOverlay::clear() {
  ocean_enabled_ = false;
  checkpoints_.clear();
  boards_.clear();
  banners_.clear();
  speed_traps_.clear();
  showcase_rival_ = {};
  racing_line_.clear();
  gps_ribbon_.clear();
}

void WorldPropsOverlay::build_overlay(double origin_x, double origin_z, const std::array<float, 3>& eye_world,
                                      float real_time_sec, bool has_pgeo_showcase,
                                      std::vector<WorldVertex>& out_verts) const {
  out_verts.clear();
  if (ocean_enabled_)
    append_ocean_grid(ocean_sea_level_y_, ocean_deep_color_, origin_x, origin_z, eye_world, out_verts);
  if (!racing_line_.empty()) append_skid_ribbon(racing_line_, origin_x, origin_z, 0.045f, out_verts);
  if (!gps_ribbon_.empty()) append_skid_ribbon(gps_ribbon_, origin_x, origin_z, 0.065f, out_verts);
  if (!checkpoints_.empty()) append_checkpoints(checkpoints_, origin_x, origin_z, out_verts);
  if (!boards_.empty()) append_bonus_boards(boards_, origin_x, origin_z, out_verts);
  if (!banners_.empty()) append_festival_banners(banners_, origin_x, origin_z, real_time_sec, out_verts);
  if (!speed_traps_.empty()) append_speed_traps(speed_traps_, origin_x, origin_z, out_verts);
  if (showcase_rival_.active && !has_pgeo_showcase) {
    append_fallback_showcase_rival(showcase_rival_, origin_x, origin_z, out_verts);
  }
}

}  // namespace carview
