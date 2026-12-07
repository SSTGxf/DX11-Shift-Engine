#include "titles/shared/vfs_carbin_bake.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace carview {
namespace {

cars::bake::Vertex make_proc_vertex(float x, float y, float z, float nx, float ny, float nz) {
  const float len = std::max(1e-5f, std::sqrt(nx * nx + ny * ny + nz * nz));
  nx /= len;
  ny /= len;
  nz /= len;
  // Pack unit normal into quaternion tangent frame rotating +Z -> (nx, ny, nz).
  float qx = -ny, qy = nx, qz = 0.0f, qw = 1.0f + nz;
  if (qw < 1e-4f) {
    qx = 1.0f;
    qy = 0.0f;
    qz = 0.0f;
    qw = 0.0f;
  }
  const float ql = std::max(1e-5f, std::sqrt(qx * qx + qy * qy + qz * qz + qw * qw));
  auto s16 = [&](float c) -> int16_t {
    return int16_t(std::clamp(int(std::lround(c / ql * 32767.0f)), -32767, 32767));
  };
  cars::bake::Vertex v{};
  v.position = {x, y, z};
  v.frame = {s16(qx), s16(qy), s16(qz), s16(qw)};
  v.uv0 = {32768u, 32768u};
  v.uv1 = {32768u, 32768u};
  v.lighting = {255u, 255u, 255u, 255u};
  return v;
}

void append_box(std::vector<cars::bake::Vertex>& verts, std::vector<uint32_t>& indices, float x0, float y0, float z0,
                float x1, float y1, float z1) {
  auto quad = [&](std::array<float, 3> a, std::array<float, 3> b, std::array<float, 3> c, std::array<float, 3> d,
                  float nx, float ny, float nz) {
    const uint32_t base = uint32_t(verts.size());
    verts.push_back(make_proc_vertex(a[0], a[1], a[2], nx, ny, nz));
    verts.push_back(make_proc_vertex(b[0], b[1], b[2], nx, ny, nz));
    verts.push_back(make_proc_vertex(c[0], c[1], c[2], nx, ny, nz));
    verts.push_back(make_proc_vertex(d[0], d[1], d[2], nx, ny, nz));
    indices.insert(indices.end(), {base, base + 1u, base + 2u, base, base + 2u, base + 3u});
  };
  quad({x0, y1, z0}, {x1, y1, z0}, {x1, y1, z1}, {x0, y1, z1}, 0, 1, 0);
  quad({x0, y0, z1}, {x1, y0, z1}, {x1, y0, z0}, {x0, y0, z0}, 0, -1, 0);
  quad({x0, y0, z0}, {x1, y0, z0}, {x1, y1, z0}, {x0, y1, z0}, 0, 0, -1);
  quad({x1, y0, z1}, {x0, y0, z1}, {x0, y1, z1}, {x1, y1, z1}, 0, 0, 1);
  quad({x0, y0, z1}, {x0, y0, z0}, {x0, y1, z0}, {x0, y1, z1}, -1, 0, 0);
  quad({x1, y0, z0}, {x1, y0, z1}, {x1, y1, z1}, {x1, y1, z0}, 1, 0, 0);
}

void append_wheel_cylinder(std::vector<cars::bake::Vertex>& verts, std::vector<uint32_t>& indices, float radius,
                           float half_w) {
  constexpr int kSegs = 20;
  constexpr float kTwoPi = 6.28318530718f;
  const uint32_t base = uint32_t(verts.size());
  for (int i = 0; i < kSegs; ++i) {
    const float a = kTwoPi * float(i) / float(kSegs);
    const float cy = std::cos(a);
    const float sz = std::sin(a);
    verts.push_back(make_proc_vertex(-half_w, cy * radius, sz * radius, 0, cy, sz));
    verts.push_back(make_proc_vertex(half_w, cy * radius, sz * radius, 0, cy, sz));
  }
  for (int i = 0; i < kSegs; ++i) {
    const uint32_t n = uint32_t((i + 1) % kSegs);
    const uint32_t i0 = base + uint32_t(i) * 2u;
    const uint32_t i1 = base + n * 2u;
    indices.insert(indices.end(), {i0, i0 + 1u, i1 + 1u, i0, i1 + 1u, i1});
  }
}

cars::bake::Texture make_solid_tex(const std::string& name, uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
  cars::bake::Texture t;
  t.name = name;
  t.format = cars::bake::TextureFormat::kRgba8;
  t.srgb = true;
  t.levels.push_back({1u, 1u, {r, g, b, a}});
  return t;
}

}  // namespace

bool build_procedural_car_bake(std::string_view media_name, const std::array<float, 3>& paint_rgb,
                               VfsCarBakeBundle& out, std::string& error) {
  (void)error;
  out = {};
  out.stats.media_name = std::string(media_name);
  out.stats.carbin_member = "procedural_gt";
  out.car.kind = cars::bake::Kind::kCar;

  const uint8_t pr = uint8_t(std::clamp(int(std::lround(paint_rgb[0] * 255.0f)), 0, 255));
  const uint8_t pg = uint8_t(std::clamp(int(std::lround(paint_rgb[1] * 255.0f)), 0, 255));
  const uint8_t pb = uint8_t(std::clamp(int(std::lround(paint_rgb[2] * 255.0f)), 0, 255));

  // Paint alpha=0 tells showroom_frag.glsl to shade with the factory paint colour.
  out.car.textures.push_back(make_solid_tex("nodamage_lod0.xds", pr, pg, pb, 0u));
  out.car.textures.push_back(make_solid_tex("nodamage.xds", pr, pg, pb, 0u));

  cars::bake::Model body_mdl;
  body_mdl.name = "procedural_body_lod0.carbin";
  body_mdl.role = cars::bake::Role::kLod0;

  cars::bake::Part body_part;
  body_part.name = "body";
  cars::bake::Subsection body_sub;
  body_sub.technique = "body";
  body_sub.material = cars::bake::MaterialClass::kPaint;
  body_sub.slots[0] = "@atlas";
  body_sub.uv_transform = {0, 1, 0, 1, 0, 1, 0, 1};
  append_box(body_part.lod0_vertices, body_sub.indices, -0.94f, 0.22f, -2.22f, 0.94f, 0.80f, 2.22f);
  append_box(body_part.lod0_vertices, body_sub.indices, -0.78f, 0.78f, -0.90f, 0.78f, 1.24f, 0.95f);
  body_part.lod_vertices = body_part.lod0_vertices;
  out.stats.body_triangles = body_sub.indices.size() / 3u;
  body_part.subsections.push_back(std::move(body_sub));
  body_mdl.parts.push_back(std::move(body_part));
  out.car.models.push_back(std::move(body_mdl));

  auto& info = out.car.car;
  info.media_name = std::string(media_name);
  info.display_name = std::string(media_name);
  info.wheel_media = "procedural_wheel";
  info.tyre_media = "procedural_tyre";
  info.tyre_texture_media = "procedural_tyre";
  info.tyre_width_mm = {255, 295};
  info.tyre_aspect = {35, 30};
  info.rim_inches = {19, 19};
  info.wheel_centres_body = {
      {{-0.84f, 0.33f, 1.38f}, {0.84f, 0.33f, 1.38f}, {-0.84f, 0.33f, -1.32f}, {0.84f, 0.33f, -1.32f}}};
  for (size_t w = 0; w < 4u; ++w) {
    info.wheel_centres[w] = {info.wheel_centres_body[w][0], info.wheel_centres_body[w][1],
                             -info.wheel_centres_body[w][2]};
  }
  cars::bake::Colour col{};
  col.id = 1;
  col.sequence = 1;
  col.metallic = true;
  col.rgb = (uint32_t(pr) << 16u) | (uint32_t(pg) << 8u) | uint32_t(pb);
  col.atlas_lod0 = "nodamage_lod0.xds";
  col.atlas_lod = "nodamage.xds";
  info.colours.push_back(std::move(col));

  // Procedural wheel + tyre bakes.
  out.wheel.kind = cars::bake::Kind::kWheel;
  out.wheel.textures.push_back(make_solid_tex("wheel_lod0.xds", 190u, 194u, 200u, 255u));
  cars::bake::Model wmdl;
  wmdl.name = "procedural_wheel.carbin";
  wmdl.role = cars::bake::Role::kWheel;
  cars::bake::Part wpart;
  wpart.name = "rim";
  cars::bake::Subsection wsub;
  wsub.technique = "rim";
  wsub.material = cars::bake::MaterialClass::kRim;
  wsub.slots[0] = "wheel:wheel_lod0.xds";
  wsub.uv_transform = {0, 1, 0, 1, 0, 1, 0, 1};
  append_wheel_cylinder(wpart.lod0_vertices, wsub.indices, 0.24f, 0.11f);
  wpart.lod_vertices = wpart.lod0_vertices;
  out.stats.wheel_triangles = wsub.indices.size() / 3u;
  wpart.subsections.push_back(std::move(wsub));
  wmdl.parts.push_back(std::move(wpart));
  out.wheel.models.push_back(std::move(wmdl));

  out.tyre.kind = cars::bake::Kind::kWheel;
  out.tyre.textures.push_back(make_solid_tex("tread.xds", 34u, 34u, 38u, 255u));
  out.tyre.textures.push_back(make_solid_tex("sidewall.xds", 40u, 40u, 44u, 255u));
  cars::bake::Model tmdl;
  tmdl.name = "procedural_tyre.carbin";
  tmdl.role = cars::bake::Role::kTyre;
  cars::bake::Part tpart;
  tpart.name = "tyre";
  cars::bake::Subsection tsub;
  tsub.technique = "tread";
  tsub.material = cars::bake::MaterialClass::kTyre;
  tsub.slots[1] = "tyre:tread";
  tsub.uv_transform = {0, 1, 0, 1, 0, 1, 0, 1};
  append_wheel_cylinder(tpart.lod0_vertices, tsub.indices, 0.33f, 0.13f);
  tpart.lod_vertices = tpart.lod0_vertices;
  tpart.subsections.push_back(std::move(tsub));
  tmdl.parts.push_back(std::move(tpart));
  out.tyre.models.push_back(std::move(tmdl));
  out.tyre_textures = out.tyre;
  out.shared.kind = cars::bake::Kind::kShared;
  out.half_extents = {0.94f, 0.62f, 2.22f};
  return true;
}

}  // namespace carview
