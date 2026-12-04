#include "multi_game_gpu.h"
#include "renderer_internal.h"

#include <algorithm>
#include <cctype>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "fh1data/archive.h"
#include "fh1data/carbin.h"

namespace carview {
namespace {

constexpr float kPi = 3.14159265358979323846f;

std::string lower_ascii(std::string_view s) {
  std::string out(s);
  for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return out;
}

bool ends_with_ci(std::string_view s, std::string_view suffix) {
  if (s.size() < suffix.size()) return false;
  return lower_ascii(s.substr(s.size() - suffix.size())) == lower_ascii(suffix);
}

struct V3 {
  float x = 0.0f, y = 0.0f, z = 0.0f;
};
V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
V3 operator*(V3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
float vdot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
V3 vcross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
V3 vnorm(V3 a) {
  const float l = std::sqrt(vdot(a, a));
  return l > 1e-6f ? a * (1.0f / l) : V3{0.0f, 1.0f, 0.0f};
}

void mat4_translate(float x, float y, float z, float out[16]) {
  motion_math::mat4_identity(out);
  out[12] = x;
  out[13] = y;
  out[14] = z;
}

void mat4_scale(float sx, float sy, float sz, float out[16]) {
  motion_math::mat4_identity(out);
  out[0] = sx;
  out[5] = sy;
  out[10] = sz;
}

void mat4_rot_y(float rad, float out[16]) {
  motion_math::mat4_identity(out);
  const float c = std::cos(rad), s = std::sin(rad);
  out[0] = c;
  out[2] = -s;
  out[8] = s;
  out[10] = c;
}

void mat4_rot_x(float rad, float out[16]) {
  motion_math::mat4_identity(out);
  const float c = std::cos(rad), s = std::sin(rad);
  out[5] = c;
  out[6] = s;
  out[9] = -s;
  out[10] = c;
}

void mat4_from_pose(const drive::Vec3& pos, const drive::Quat& rot, float out[16]) {
  const drive::Vec3 c0 = drive::rotate(rot, {1.0, 0.0, 0.0});
  const drive::Vec3 c1 = drive::rotate(rot, {0.0, 1.0, 0.0});
  const drive::Vec3 c2 = drive::rotate(rot, {0.0, 0.0, 1.0});
  out[0] = float(c0.x);  out[1] = float(c0.y);  out[2] = float(c0.z);  out[3] = 0.0f;
  out[4] = float(c1.x);  out[5] = float(c1.y);  out[6] = float(c1.z);  out[7] = 0.0f;
  out[8] = float(c2.x);  out[9] = float(c2.y);  out[10] = float(c2.z); out[11] = 0.0f;
  out[12] = float(pos.x); out[13] = float(pos.y); out[14] = float(pos.z); out[15] = 1.0f;
}

MaterialKind classify_car_material(std::string_view material, std::string_view part_name) {
  const std::string m = lower_ascii(material);
  const std::string p = lower_ascii(part_name);
  if (m == "body" || m.rfind("body_", 0) == 0 || m.find("paint") != std::string::npos) return MaterialKind::kPaint;
  if (m.find("window") != std::string::npos || m.find("glass") != std::string::npos ||
      p.find("glass") != std::string::npos || p.find("wind") != std::string::npos) {
    return MaterialKind::kGlass;
  }
  return MaterialKind::kTextured;
}

bool is_wheel_part(std::string_view part_name) {
  const std::string n = lower_ascii(part_name);
  return n == "wheel" || n.find("wheel_") == 0 || n.find("tire") != std::string::npos ||
         n.find("tyre") != std::string::npos;
}

bool is_upgrade_variant_part(std::string_view part_name) {
  const std::string n = lower_ascii(part_name);
  return n.size() > 4 && n.compare(n.size() - 4, 4, "race") == 0;
}

// Deterministic hash noise for procedural surface detail when real .xds tiles aren't present.
float hash2d(int x, int y) {
  uint32_t n = uint32_t(x * 374761393 + y * 668265263);
  n = (n ^ (n >> 13u)) * 1274126177u;
  return float((n ^ (n >> 16u)) & 0xFFFFu) / 65535.0f;
}

void build_procedural_wheel_mesh(std::vector<Vertex>& verts, std::vector<uint32_t>& indices,
                                 std::vector<fh1::RgbaImage>& levels) {
  verts.clear();
  indices.clear();
  constexpr int kSegs = 24;
  constexpr float kOuterR = 0.33f;
  constexpr float kRimR = 0.21f;
  constexpr float kHalfW = 0.125f;

  auto push_v = [&](V3 p, V3 n, float u, float v, float occ, MaterialKind k) -> uint32_t {
    const uint32_t idx = uint32_t(verts.size());
    verts.push_back(Vertex{{p.x, p.y, p.z}, {n.x, n.y, n.z}, {u, v}, occ, float(k)});
    return idx;
  };

  // Tire tread band + outer/inner sidewalls (u in [0..0.45] dark rubber).
  for (int i = 0; i < kSegs; ++i) {
    const float a0 = float(i) / float(kSegs) * 2.0f * kPi;
    const float a1 = float(i + 1) / float(kSegs) * 2.0f * kPi;
    const float c0 = std::cos(a0), s0 = std::sin(a0);
    const float c1 = std::cos(a1), s1 = std::sin(a1);
    const V3 n0{0.0f, c0, s0};
    const V3 n1{0.0f, c1, s1};
    // Tread quad.
    const uint32_t t0 = push_v({-kHalfW, kOuterR * c0, kOuterR * s0}, n0, 0.1f, 0.2f, 0.85f, MaterialKind::kTextured);
    const uint32_t t1 = push_v({kHalfW, kOuterR * c0, kOuterR * s0}, n0, 0.35f, 0.2f, 0.85f, MaterialKind::kTextured);
    const uint32_t t2 = push_v({kHalfW, kOuterR * c1, kOuterR * s1}, n1, 0.35f, 0.8f, 0.85f, MaterialKind::kTextured);
    const uint32_t t3 = push_v({-kHalfW, kOuterR * c1, kOuterR * s1}, n1, 0.1f, 0.8f, 0.85f, MaterialKind::kTextured);
    indices.insert(indices.end(), {t0, t1, t2, t0, t2, t3});

    // Outer & inner sidewalls (tire ring -> alloy rim).
    for (int side : {-1, 1}) {
      const float sx = float(side) * kHalfW;
      const V3 sn{float(side), 0.0f, 0.0f};
      const uint32_t o0 = push_v({sx, kOuterR * c0, kOuterR * s0}, sn, 0.2f, 0.5f, 0.85f, MaterialKind::kTextured);
      const uint32_t o1 = push_v({sx, kOuterR * c1, kOuterR * s1}, sn, 0.2f, 0.5f, 0.85f, MaterialKind::kTextured);
      const uint32_t i0 = push_v({sx * 0.92f, kRimR * c0, kRimR * s0}, sn, 0.25f, 0.5f, 0.9f, MaterialKind::kTextured);
      const uint32_t i1 = push_v({sx * 0.92f, kRimR * c1, kRimR * s1}, sn, 0.25f, 0.5f, 0.9f, MaterialKind::kTextured);
      indices.insert(indices.end(), {o0, o1, i1, o0, i1, i0});

      // Alloy rim dish + 5 spokes (u in [0.55..0.95] metallic silver).
      const float spoke_u = (i % 4 == 0) ? 0.82f : 0.62f;
      const uint32_t r0 = push_v({sx * 0.85f, kRimR * c0, kRimR * s0}, sn, spoke_u, 0.5f, 0.95f, MaterialKind::kTextured);
      const uint32_t r1 = push_v({sx * 0.85f, kRimR * c1, kRimR * s1}, sn, spoke_u, 0.5f, 0.95f, MaterialKind::kTextured);
      const uint32_t rc = push_v({sx * 0.65f, 0.0f, 0.0f}, sn, 0.85f, 0.5f, 1.0f, MaterialKind::kTextured);
      indices.insert(indices.end(), {r0, r1, rc});
    }
  }

  // 64x64 texture: left half = dark rubber sidewall/tread, right half = metallic alloy rim.
  fh1::RgbaImage img;
  img.width = 64;
  img.height = 64;
  img.rgba.resize(64u * 64u * 4u);
  for (uint32_t y = 0; y < 64; ++y) {
    for (uint32_t x = 0; x < 64; ++x) {
      const size_t idx = (size_t(y) * 64u + size_t(x)) * 4u;
      if (x < 32) {
        const uint8_t v = uint8_t(28 + ((x + y) % 4 == 0 ? 8 : 0));
        img.rgba[idx + 0] = v;
        img.rgba[idx + 1] = v;
        img.rgba[idx + 2] = uint8_t(v + 3);
        img.rgba[idx + 3] = 255;
      } else {
        const uint8_t v = uint8_t(x < 46 ? 155 : 210);
        img.rgba[idx + 0] = v;
        img.rgba[idx + 1] = uint8_t(std::min(255, int(v) + 4));
        img.rgba[idx + 2] = uint8_t(std::min(255, int(v) + 10));
        img.rgba[idx + 3] = 255;
      }
    }
  }
  levels = {std::move(img)};
}

void build_procedural_brake_mesh(std::vector<Vertex>& verts, std::vector<uint32_t>& indices,
                                 std::vector<fh1::RgbaImage>& levels) {
  verts.clear();
  indices.clear();
  constexpr int kSegs = 16;
  constexpr float kRotorR = 0.17f;
  constexpr float kOffsetX = 0.03f;
  auto push_v = [&](V3 p, V3 n, float u, float v) -> uint32_t {
    const uint32_t idx = uint32_t(verts.size());
    verts.push_back(Vertex{{p.x, p.y, p.z}, {n.x, n.y, n.z}, {u, v}, 0.95f, float(MaterialKind::kTextured)});
    return idx;
  };
  for (int i = 0; i < kSegs; ++i) {
    const float a0 = float(i) / float(kSegs) * 2.0f * kPi;
    const float a1 = float(i + 1) / float(kSegs) * 2.0f * kPi;
    const uint32_t c = push_v({kOffsetX, 0.0f, 0.0f}, {1, 0, 0}, 0.25f, 0.5f);
    const uint32_t p0 = push_v({kOffsetX, kRotorR * std::cos(a0), kRotorR * std::sin(a0)}, {1, 0, 0}, 0.25f, 0.5f);
    const uint32_t p1 = push_v({kOffsetX, kRotorR * std::cos(a1), kRotorR * std::sin(a1)}, {1, 0, 0}, 0.25f, 0.5f);
    indices.insert(indices.end(), {c, p0, p1});
  }
  fh1::RgbaImage img;
  img.width = 16;
  img.height = 16;
  img.rgba.resize(16u * 16u * 4u);
  for (uint32_t y = 0; y < 16; ++y) {
    for (uint32_t x = 0; x < 16; ++x) {
      const size_t idx = (size_t(y) * 16u + size_t(x)) * 4u;
      if (x < 8) {
        img.rgba[idx + 0] = 178; img.rgba[idx + 1] = 180; img.rgba[idx + 2] = 186; img.rgba[idx + 3] = 255;
      } else {
        img.rgba[idx + 0] = 215; img.rgba[idx + 1] = 32; img.rgba[idx + 2] = 28; img.rgba[idx + 3] = 255;
      }
    }
  }
  levels = {std::move(img)};
}

// Blits a decoded .xds image (nearest-scaled) into one 128x128 tile of our 512x512 world atlas.
void blit_tile(std::vector<uint8_t>& atlas, uint32_t atlas_w, uint32_t tx, uint32_t ty, uint32_t tile_sz,
               const fh1::RgbaImage& src) {
  if (src.width == 0 || src.height == 0 || src.rgba.size() < size_t(src.width) * size_t(src.height) * 4u) return;
  for (uint32_t y = 0; y < tile_sz; ++y) {
    const uint32_t sy = (y * src.height) / tile_sz;
    for (uint32_t x = 0; x < tile_sz; ++x) {
      const uint32_t sx = (x * src.width) / tile_sz;
      const size_t si = (size_t(sy) * size_t(src.width) + size_t(sx)) * 4u;
      const size_t di = (size_t(ty * tile_sz + y) * size_t(atlas_w) + size_t(tx * tile_sz + x)) * 4u;
      atlas[di + 0] = src.rgba[si + 0];
      atlas[di + 1] = src.rgba[si + 1];
      atlas[di + 2] = src.rgba[si + 2];
      atlas[di + 3] = 255;
    }
  }
}

void fill_procedural_tile(std::vector<uint8_t>& atlas, uint32_t atlas_w, uint32_t tx, uint32_t ty, uint32_t tile_sz,
                          const std::array<float, 3>& rgb, float noise_amp, int pattern) {
  for (uint32_t y = 0; y < tile_sz; ++y) {
    for (uint32_t x = 0; x < tile_sz; ++x) {
      float r = rgb[0], g = rgb[1], b = rgb[2];
      const float n = (hash2d(int(x), int(y)) - 0.5f) * 2.0f * noise_amp;
      if (pattern == 1) {
        // Red/white rumble curb stripes.
        const bool white = ((x / 16) % 2) == 1;
        if (white) {
          r = 0.88f; g = 0.88f; b = 0.86f;
        }
      } else if (pattern == 2) {
        // Subtle lane seam / racing groove on asphalt.
        const float cx = std::fabs(float(x) / float(tile_sz) - 0.5f);
        if (cx < 0.03f) {
          r += 0.08f; g += 0.08f; b += 0.06f;
        }
      }
      const size_t di = (size_t(ty * tile_sz + y) * size_t(atlas_w) + size_t(tx * tile_sz + x)) * 4u;
      atlas[di + 0] = uint8_t(std::clamp((r + n) * 255.0f, 0.0f, 255.0f));
      atlas[di + 1] = uint8_t(std::clamp((g + n) * 255.0f, 0.0f, 255.0f));
      atlas[di + 2] = uint8_t(std::clamp((b + n) * 255.0f, 0.0f, 255.0f));
      atlas[di + 3] = 255;
    }
  }
}

int classify_world_tile(const world::WorldTriangle& wt) {
  if (wt.surface == 2 || wt.surface == 3) return 1;  // curb
  if (wt.surface == 4 || wt.surface == 5) return 2;  // grass
  if (wt.surface == 6 || wt.surface == 7) return 3;  // gravel/sand
  // Fall back to color classification for .rmb.bin scenery triangles.
  if (wt.color[0] > 0.60f && wt.color[1] < 0.30f) return 1;  // curb
  if (wt.color[1] > wt.color[0] + 0.08f && wt.color[1] > wt.color[2] + 0.08f) return 2;  // grass/foliage
  if (wt.color[0] > 0.50f && wt.color[1] > 0.44f && wt.color[2] < 0.42f) return 3;       // gravel/terrain
  if (wt.color[0] > 0.65f && wt.color[1] > 0.65f && wt.color[2] > 0.62f) return 4;       // concrete wall
  if (wt.color[0] < 0.32f && wt.color[1] < 0.32f && wt.color[2] < 0.34f) return 0;       // asphalt road
  return 7;                                                                               // trackside scenery
}

}  // namespace

void build_vulkan_camera_vp(const std::array<float, 3>& eye_a, const std::array<float, 3>& target_a, float fovy_deg,
                            float aspect, float near_z, float far_z, float out_vp[16]) {
  const V3 eye{eye_a[0], eye_a[1], eye_a[2]};
  const V3 target{target_a[0], target_a[1], target_a[2]};
  const V3 f = vnorm(target - eye);
  const V3 s = vnorm(vcross(f, V3{0.0f, 1.0f, 0.0f}));
  const V3 u = vcross(s, f);
  const float view[16] = {s.x, u.x, -f.x, 0.0f, s.y, u.y, -f.y, 0.0f, s.z, u.z, -f.z, 0.0f,
                          -vdot(s, eye), -vdot(u, eye), vdot(f, eye), 1.0f};
  float proj[16]{};
  const float fovy = fovy_deg * kPi / 180.0f;
  const float t = 1.0f / std::tan(fovy * 0.5f);
  proj[0] = t / std::max(0.1f, aspect);
  proj[5] = -t;  // Vulkan Y-flipped clip space
  proj[10] = far_z / (near_z - far_z);
  proj[11] = -1.0f;
  proj[14] = (near_z * far_z) / (near_z - far_z);
  motion_math::mat4_mul(proj, view, out_vp);
}

MultiGameGpuHost::MultiGameGpuHost(Renderer& renderer) : r_(renderer) {}

MultiGameGpuHost::~MultiGameGpuHost() { shutdown(); }

void MultiGameGpuHost::shutdown() {
  if (!r_.device_) return;
  r_.wait_idle();
  r_.set_scene(SceneHooks{});
  destroy_mesh(sky_);
  destroy_mesh(world_);
  for (auto& c : cars_) {
    destroy_mesh(c.body);
    destroy_mesh(c.wheel);
    destroy_mesh(c.brake);
  }
  cars_.clear();
  if (pool_) {
    vkDestroyDescriptorPool(r_.device_, pool_, nullptr);
    pool_ = VK_NULL_HANDLE;
  }
  if (sampler_) {
    vkDestroySampler(r_.device_, sampler_, nullptr);
    sampler_ = VK_NULL_HANDLE;
  }
}

void MultiGameGpuHost::destroy_mesh(GpuMesh& m) {
  r_.destroy_buffer(m.vb);
  r_.destroy_buffer(m.ib);
  r_.destroy_image(m.tex);
  m.dset = VK_NULL_HANDLE;
  m.index_count = 0;
}

bool MultiGameGpuHost::init(std::string& error) {
  if (!r_.device_ || !r_.pipeline_ || !r_.set_layout_ || !r_.pipeline_layout_) {
    error = "Renderer must be initialized before MultiGameGpuHost::init()";
    return false;
  }

  VkSamplerCreateInfo sinfo{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
  sinfo.magFilter = VK_FILTER_LINEAR;
  sinfo.minFilter = VK_FILTER_LINEAR;
  sinfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
  sinfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
  sinfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
  sinfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
  sinfo.anisotropyEnable = r_.anisotropy_ > 1.0f ? VK_TRUE : VK_FALSE;
  sinfo.maxAnisotropy = std::max(1.0f, r_.anisotropy_);
  sinfo.maxLod = VK_LOD_CLAMP_NONE;
  if (vkCreateSampler(r_.device_, &sinfo, nullptr, &sampler_) != VK_SUCCESS) {
    error = "MultiGameGpuHost: vkCreateSampler failed";
    return false;
  }

  VkDescriptorPoolSize psz{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 64};
  VkDescriptorPoolCreateInfo pinfo{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
  pinfo.maxSets = 64;
  pinfo.poolSizeCount = 1;
  pinfo.pPoolSizes = &psz;
  if (vkCreateDescriptorPool(r_.device_, &pinfo, nullptr, &pool_) != VK_SUCCESS) {
    error = "MultiGameGpuHost: vkCreateDescriptorPool failed";
    return false;
  }

  SceneHooks hooks{};
  hooks.clear[0] = 0.25f;
  hooks.clear[1] = 0.45f;
  hooks.clear[2] = 0.76f;
  hooks.clear[3] = 1.0f;
  hooks.draw = [this](VkCommandBuffer cmd) { draw_scene(cmd); };
  r_.set_scene(std::move(hooks));
  return true;
}

bool MultiGameGpuHost::upload_mesh(const std::vector<Vertex>& verts, const std::vector<uint32_t>& indices,
                                   const std::vector<fh1::RgbaImage>& levels, GpuMesh& out, std::string& error) {
  destroy_mesh(out);
  if (verts.empty() || indices.empty() || levels.empty()) {
    error = "MultiGameGpuHost::upload_mesh: empty geometry or texture";
    return false;
  }
  if (!r_.upload_buffer(verts.data(), VkDeviceSize(verts.size() * sizeof(Vertex)), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                        out.vb) ||
      !r_.upload_buffer(indices.data(), VkDeviceSize(indices.size() * sizeof(uint32_t)),
                        VK_BUFFER_USAGE_INDEX_BUFFER_BIT, out.ib)) {
    destroy_mesh(out);
    error = "MultiGameGpuHost: vertex/index buffer upload failed";
    return false;
  }
  out.index_count = uint32_t(indices.size());

  VkDeviceSize total = 0;
  for (const auto& lv : levels) total += lv.rgba.size();
  Renderer::Buffer staging;
  if (!r_.create_buffer(total, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, staging)) {
    destroy_mesh(out);
    error = "MultiGameGpuHost: texture staging buffer failed";
    return false;
  }
  uint8_t* mapped = nullptr;
  if (vmaMapMemory(r_.allocator_, staging.allocation, reinterpret_cast<void**>(&mapped)) != VK_SUCCESS) {
    r_.destroy_buffer(staging);
    destroy_mesh(out);
    error = "MultiGameGpuHost: vmaMapMemory failed";
    return false;
  }
  std::vector<VkBufferImageCopy> copies;
  copies.reserve(levels.size());
  VkDeviceSize off = 0;
  for (uint32_t i = 0; i < levels.size(); ++i) {
    std::memcpy(mapped + off, levels[i].rgba.data(), levels[i].rgba.size());
    VkBufferImageCopy c{};
    c.bufferOffset = off;
    c.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, i, 0, 1};
    c.imageExtent = {levels[i].width, levels[i].height, 1};
    copies.push_back(c);
    off += levels[i].rgba.size();
  }
  vmaUnmapMemory(r_.allocator_, staging.allocation);

  const uint32_t lv_count = uint32_t(levels.size());
  if (!r_.create_image(levels[0].width, levels[0].height, lv_count, VK_FORMAT_R8G8B8A8_UNORM, VK_SAMPLE_COUNT_1_BIT,
                       VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_IMAGE_ASPECT_COLOR_BIT,
                       out.tex)) {
    r_.destroy_buffer(staging);
    destroy_mesh(out);
    error = "MultiGameGpuHost: create_image failed";
    return false;
  }
  const bool ok = r_.submit_once([&](VkCommandBuffer cmd) {
    image_barrier(cmd, out.tex.image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                  VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE,
                  VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, lv_count);
    vkCmdCopyBufferToImage(cmd, staging.buffer, out.tex.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                           uint32_t(copies.size()), copies.data());
    image_barrier(cmd, out.tex.image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                  VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_PIPELINE_STAGE_2_COPY_BIT,
                  VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
                  VK_ACCESS_2_SHADER_SAMPLED_READ_BIT, lv_count);
  });
  r_.destroy_buffer(staging);
  if (!ok) {
    destroy_mesh(out);
    error = "MultiGameGpuHost: texture submit_once failed";
    return false;
  }

  VkDescriptorSetAllocateInfo alloc{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
  alloc.descriptorPool = pool_;
  alloc.descriptorSetCount = 1;
  alloc.pSetLayouts = &r_.set_layout_;
  if (vkAllocateDescriptorSets(r_.device_, &alloc, &out.dset) != VK_SUCCESS) {
    destroy_mesh(out);
    error = "MultiGameGpuHost: vkAllocateDescriptorSets failed";
    return false;
  }
  VkDescriptorImageInfo iinfo{sampler_, out.tex.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
  VkWriteDescriptorSet write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
  write.dstSet = out.dset;
  write.dstBinding = 0;
  write.descriptorCount = 1;
  write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
  write.pImageInfo = &iinfo;
  vkUpdateDescriptorSets(r_.device_, 1, &write, 0, nullptr);
  return true;
}

bool MultiGameGpuHost::upload_sky_dome(const world::SkyLightingSample& sky, std::string& error) {
  constexpr int kSlices = 28;
  constexpr int kStacks = 14;
  constexpr float kRadius = 460.0f;

  std::vector<Vertex> verts;
  std::vector<uint32_t> indices;
  for (int st = 0; st <= kStacks; ++st) {
    const float v = float(st) / float(kStacks);  // 0 = top (+Y), 1 = bottom (-Y)
    const float phi = v * kPi;
    const float y = std::cos(phi) * kRadius;
    const float r = std::sin(phi) * kRadius;
    for (int sl = 0; sl <= kSlices; ++sl) {
      const float u = float(sl) / float(kSlices);
      const float theta = u * 2.0f * kPi;
      const float x = std::cos(theta) * r;
      const float z = std::sin(theta) * r;
      // Normal points straight toward sun so car.frag diffuse term stays uniform 1.0 across the whole sky!
      verts.push_back(Vertex{{x, y, z},
                             {sky.sun_direction[0], sky.sun_direction[1], sky.sun_direction[2]},
                             {u, v},
                             1.0f,
                             float(MaterialKind::kTextured)});
    }
  }
  const int stride = kSlices + 1;
  for (int st = 0; st < kStacks; ++st) {
    for (int sl = 0; sl < kSlices; ++sl) {
      const uint32_t a = uint32_t(st * stride + sl);
      const uint32_t b = uint32_t((st + 1) * stride + sl);
      const uint32_t c = uint32_t((st + 1) * stride + sl + 1);
      const uint32_t d = uint32_t(st * stride + sl + 1);
      indices.insert(indices.end(), {a, b, c, a, c, d});
    }
  }

  fh1::RgbaImage img;
  img.width = 256;
  img.height = 128;
  img.rgba.resize(size_t(img.width) * size_t(img.height) * 4u);
  for (uint32_t y = 0; y < img.height; ++y) {
    const float vf = float(y) / float(img.height - 1);
    std::array<float, 3> col{};
    if (vf <= 0.52f) {
      const float k = std::pow(vf / 0.52f, 0.72f);
      for (int i = 0; i < 3; ++i) col[size_t(i)] = sky.sky_top_rgb[size_t(i)] * (1.0f - k) + sky.sky_horizon_rgb[size_t(i)] * k;
    } else {
      const float k = std::clamp((vf - 0.52f) / 0.48f, 0.0f, 1.0f);
      for (int i = 0; i < 3; ++i) col[size_t(i)] = sky.sky_horizon_rgb[size_t(i)] * (1.0f - k) + sky.ground_bounce_rgb[size_t(i)] * k;
    }
    for (uint32_t x = 0; x < img.width; ++x) {
      const size_t idx = (size_t(y) * size_t(img.width) + size_t(x)) * 4u;
      img.rgba[idx + 0] = uint8_t(std::clamp(col[0] * 255.0f, 0.0f, 255.0f));
      img.rgba[idx + 1] = uint8_t(std::clamp(col[1] * 255.0f, 0.0f, 255.0f));
      img.rgba[idx + 2] = uint8_t(std::clamp(col[2] * 255.0f, 0.0f, 255.0f));
      img.rgba[idx + 3] = 255;
    }
  }

  r_.scene_.clear[0] = sky.sky_horizon_rgb[0];
  r_.scene_.clear[1] = sky.sky_horizon_rgb[1];
  r_.scene_.clear[2] = sky.sky_horizon_rgb[2];
  r_.scene_.clear[3] = 1.0f;
  return upload_mesh(verts, indices, {img}, sky_, error);
}

bool MultiGameGpuHost::upload_world(const world::IWorldBackend& backend, const world::MaterialProfile& mat,
                                    const race::MlpCircuitData* mlp, const shift::vfs::VirtualFileSystem& vfs,
                                    size_t& out_world_tris, size_t& out_xds_textures_used, std::string& error) {
  out_world_tris = 0;
  out_xds_textures_used = 0;

  // Build 512x512 4x4 tile GPU texture atlas (128x128 per tile).
  constexpr uint32_t kAtlasW = 512;
  constexpr uint32_t kTileSz = 128;
  fh1::RgbaImage atlas;
  atlas.width = kAtlasW;
  atlas.height = kAtlasW;
  atlas.rgba.assign(size_t(kAtlasW) * size_t(kAtlasW) * 4u, 255);

  fill_procedural_tile(atlas.rgba, kAtlasW, 0, 0, kTileSz, mat.asphalt_albedo, mat.asphalt_detail_contrast * 0.45f, 2);
  fill_procedural_tile(atlas.rgba, kAtlasW, 1, 0, kTileSz, mat.curb_primary_rgb, 0.04f, 1);
  fill_procedural_tile(atlas.rgba, kAtlasW, 2, 0, kTileSz, mat.grass_albedo, 0.08f, 0);
  fill_procedural_tile(atlas.rgba, kAtlasW, 3, 0, kTileSz, mat.gravel_albedo, 0.09f, 0);
  fill_procedural_tile(atlas.rgba, kAtlasW, 0, 1, kTileSz, mat.concrete_albedo, 0.05f, 0);
  fill_procedural_tile(atlas.rgba, kAtlasW, 1, 1, kTileSz, {0.18f, 0.90f, 0.34f}, 0.02f, 0);  // racing line green
  fill_procedural_tile(atlas.rgba, kAtlasW, 2, 1, kTileSz, {0.16f, 0.17f, 0.19f}, 0.04f, 0);
  fill_procedural_tile(atlas.rgba, kAtlasW, 3, 1, kTileSz, {0.48f, 0.50f, 0.52f}, 0.06f, 0);

  // Decode real .xds track textures from the track's bin.zip when available!
  if (auto bin_hp = vfs.resolve_host_path(backend.manifest().bin_zip_vpath)) {
    std::string aerr;
    if (auto arc = fh1::Archive::open_shared(*bin_hp, &aerr)) {
      bool got_asph = false, got_grass = false, got_curb = false, got_scenery = false;
      for (const auto& m : arc->members()) {
        if (!ends_with_ci(m.name, ".xds")) continue;
        const std::string lo = lower_ascii(m.name);
        if (lo.find("norm") != std::string::npos || lo.find("spec") != std::string::npos ||
            lo.find("_n.") != std::string::npos || lo.find("sky") != std::string::npos ||
            lo.find("lm") != std::string::npos) {
          continue;
        }
        int target_tile = -1;
        if (!got_asph && (lo.find("asph") != std::string::npos || lo.find("road") != std::string::npos ||
                          lo.find("tarmac") != std::string::npos)) {
          target_tile = 0;
        } else if (!got_curb && (lo.find("curb") != std::string::npos || lo.find("kerb") != std::string::npos)) {
          target_tile = 1;
        } else if (!got_grass && (lo.find("grass") != std::string::npos || lo.find("terr") != std::string::npos)) {
          target_tile = 2;
        } else if (!got_scenery && (lo.find("wall") != std::string::npos || lo.find("conc") != std::string::npos ||
                                    lo.find("bldg") != std::string::npos)) {
          target_tile = 4;
        }
        if (target_tile < 0) continue;
        auto res = arc->read(m);
        if (!res.ok()) continue;
        fh1::XdsResult xds = fh1::decode_xds(res.data, true);
        if (xds.levels.empty()) continue;
        blit_tile(atlas.rgba, kAtlasW, uint32_t(target_tile % 4), uint32_t(target_tile / 4), kTileSz, xds.levels[0]);
        ++out_xds_textures_used;
        if (target_tile == 0) got_asph = true;
        if (target_tile == 1) got_curb = true;
        if (target_tile == 2) got_grass = true;
        if (target_tile == 4) got_scenery = true;
        if (got_asph && got_grass && got_curb && got_scenery) break;
      }
    }
  }

  const auto wtris = backend.scenery_triangles();
  std::vector<Vertex> verts;
  std::vector<uint32_t> indices;
  verts.reserve(wtris.size() * 3 + (mlp ? mlp->line.points.size() * 6 : 0));
  indices.reserve(wtris.size() * 3 + (mlp ? mlp->line.points.size() * 6 : 0));

  auto map_tile_uv = [](int tile_id, float u, float v) -> std::array<float, 2> {
    const float tx = float(tile_id % 4) * 0.25f;
    const float ty = float(tile_id / 4) * 0.25f;
    const float lu = std::clamp(u - std::floor(u), 0.04f, 0.96f);
    const float lv = std::clamp(v - std::floor(v), 0.04f, 0.96f);
    return {tx + lu * 0.25f, ty + lv * 0.25f};
  };

  for (const auto& wt : wtris) {
    const int tile = classify_world_tile(wt);
    const float uv_scale = (tile == 0) ? 0.08f : 0.12f;
    const uint32_t base_v = uint32_t(verts.size());
    for (const auto& p : {wt.a, wt.b, wt.c}) {
      const auto uv = map_tile_uv(tile, p[0] * uv_scale, p[2] * uv_scale);
      verts.push_back(Vertex{{p[0], p[1], p[2]},
                             {wt.normal[0], wt.normal[1], wt.normal[2]},
                             {uv[0], uv[1]},
                             0.95f,
                             float(MaterialKind::kTextured)});
    }
    indices.push_back(base_v + 0);
    indices.push_back(base_v + 1);
    indices.push_back(base_v + 2);
  }

  // Add bright green MLPDataStart optimal racing-line strip slightly above road surface.
  if (mlp && mlp->line.points.size() >= 2) {
    const auto& pts = mlp->line.points;
    const auto uv_line = map_tile_uv(5, 0.5f, 0.5f);
    for (size_t i = 0; i + 1 < pts.size(); ++i) {
      const V3 p0{pts[i].race_x(), pts[i].race_y() + 0.06f, pts[i].race_z()};
      const V3 p1{pts[i + 1].race_x(), pts[i + 1].race_y() + 0.06f, pts[i + 1].race_z()};
      const V3 seg = vnorm(p1 - p0);
      const V3 side = vnorm(vcross(V3{0.0f, 1.0f, 0.0f}, seg)) * 0.24f;
      const V3 q0 = p0 - side, q1 = p0 + side, q2 = p1 + side, q3 = p1 - side;
      const uint32_t b = uint32_t(verts.size());
      for (const V3& q : {q0, q1, q2, q3}) {
        verts.push_back(Vertex{{q.x, q.y, q.z}, {0.0f, 1.0f, 0.0f}, {uv_line[0], uv_line[1]}, 1.0f,
                               float(MaterialKind::kTextured)});
      }
      indices.insert(indices.end(), {b, b + 1, b + 2, b, b + 2, b + 3});
    }
  }

  out_world_tris = indices.size() / 3;
  return upload_mesh(verts, indices, {atlas}, world_, error);
}

bool MultiGameGpuHost::load_and_upload_car(const shift::vfs::VirtualFileSystem& vfs,
                                           const shift::catalog::ForzaSqliteCatalog& catalog,
                                           std::string_view requested_car, std::string_view default_car,
                                           const world::MaterialProfile& mat, LoadedCarStats& out_stats,
                                           size_t& out_asset_index, std::string& error) {
  auto find_car_zip = [&](std::string_view media) -> std::string {
    if (media.empty()) return {};
    const std::string m(media);
    const std::string p1 = "media/cars/" + m + "/" + m + ".zip";
    if (vfs.exists(p1)) return p1;
    const std::string p2 = "media/cars/" + m + ".zip";
    if (vfs.exists(p2)) return p2;
    return {};
  };

  std::string chosen_media = !requested_car.empty() ? std::string(requested_car) : std::string(default_car);
  std::string zip_vpath = find_car_zip(chosen_media);
  if (zip_vpath.empty() && requested_car.empty()) {
    for (const auto& c : catalog.cars()) {
      if (!c.drivable || c.media_name.empty()) continue;
      zip_vpath = find_car_zip(c.media_name);
      if (!zip_vpath.empty()) {
        chosen_media = c.media_name;
        break;
      }
    }
  }
  if (zip_vpath.empty() && requested_car.empty()) {
    for (const auto& fpath : vfs.list_files("media/cars")) {
      if (!ends_with_ci(fpath, ".zip")) continue;
      if (lower_ascii(fpath).find("_cockpit") != std::string::npos) continue;
      zip_vpath = fpath;
      const size_t slash = fpath.rfind('/');
      std::string stem = (slash == std::string::npos) ? fpath : fpath.substr(slash + 1);
      if (ends_with_ci(stem, ".zip")) stem.resize(stem.size() - 4);
      chosen_media = stem;
      break;
    }
  }
  if (zip_vpath.empty()) {
    error = "car archive not found in VFS for '" + chosen_media + "'";
    return false;
  }

  std::vector<uint8_t> zip_bytes;
  if (!vfs.read_file(zip_vpath, zip_bytes, &error)) return false;

  std::vector<shift::vfs::ZipMemberInfo> members;
  if (!shift::vfs::list_zip_members_from_bytes(zip_bytes, members, &error)) return false;

  std::string best_carbin;
  int best_score = -10000;
  std::string best_xds;
  int best_xds_score = -10000;
  const std::string car_lo = lower_ascii(chosen_media);
  for (const auto& mi : members) {
    const std::string lo = lower_ascii(mi.name);
    if (ends_with_ci(lo, ".carbin")) {
      int score = 0;
      if (lo.find("cockpit") != std::string::npos || lo.find("interior") != std::string::npos) score -= 50;
      if (lo.find("damage") != std::string::npos) score -= 40;
      if (lo == car_lo + ".carbin" || ends_with_ci(lo, "/" + car_lo + ".carbin")) score += 100;
      if (lo.find("_lod0.carbin") != std::string::npos) score += 80;
      if (lo.find("_lod1.carbin") != std::string::npos) score += 40;
      if (score > best_score) {
        best_score = score;
        best_carbin = mi.name;
      }
    } else if (ends_with_ci(lo, ".xds")) {
      int xscore = 0;
      if (lo.find("nodamage_lod0.xds") != std::string::npos) xscore = 100;
      else if (lo.find("nodamage.xds") != std::string::npos) xscore = 95;
      else if (lo.find("exterior") != std::string::npos) xscore = 60;
      else if (lo.find("damage") != std::string::npos) xscore = 10;
      else xscore = 30;
      if (xscore > best_xds_score) {
        best_xds_score = xscore;
        best_xds = mi.name;
      }
    }
  }
  if (best_carbin.empty()) {
    error = "no .carbin found inside " + zip_vpath;
    return false;
  }

  std::vector<uint8_t> carbin_bytes;
  if (!shift::vfs::read_zip_member_from_bytes(zip_bytes, best_carbin, carbin_bytes, &error)) return false;

  fh1::Carbin carbin;
  if (!fh1::parse_carbin(carbin_bytes, carbin, &error)) return false;

  // Decode real nodamage.xds / nodamage_LOD0.xds car texture atlas!
  std::vector<fh1::RgbaImage> car_tex_levels;
  bool has_real_xds = false;
  if (!best_xds.empty()) {
    std::vector<uint8_t> xds_bytes;
    if (shift::vfs::read_zip_member_from_bytes(zip_bytes, best_xds, xds_bytes, nullptr)) {
      fh1::XdsResult dec = fh1::decode_xds(xds_bytes, /*base_only=*/false);
      if (!dec.levels.empty()) {
        car_tex_levels = std::move(dec.levels);
        has_real_xds = true;
      }
    }
  }
  if (car_tex_levels.empty()) {
    fh1::RgbaImage fallback;
    fallback.width = 4;
    fallback.height = 4;
    fallback.rgba.assign(4u * 4u * 4u, 0);
    for (size_t i = 0; i < 16; ++i) {
      fallback.rgba[i * 4u + 0] = uint8_t(mat.default_hero_paint[0] * 255.0f);
      fallback.rgba[i * 4u + 1] = uint8_t(mat.default_hero_paint[1] * 255.0f);
      fallback.rgba[i * 4u + 2] = uint8_t(mat.default_hero_paint[2] * 255.0f);
      fallback.rgba[i * 4u + 3] = 0;  // alpha 0 -> body paint in car.frag
    }
    car_tex_levels.push_back(std::move(fallback));
  }

  std::vector<Vertex> body_verts, wheel_verts;
  std::vector<uint32_t> body_indices, wheel_indices;
  float body_min_y = FLT_MAX;

  for (const auto& part : carbin.parts) {
    if (part.empty_box() || is_upgrade_variant_part(part.name)) continue;
    const bool is_wheel = is_wheel_part(part.name);
    auto& dst_v = is_wheel ? wheel_verts : body_verts;
    auto& dst_i = is_wheel ? wheel_indices : body_indices;

    // Pick crisp LOD 0 or LOD 1 per part.
    uint32_t chosen_lod = 0xFFFFFFFFu;
    for (const auto& sub : part.subsections) {
      if (sub.lod == 0) {
        chosen_lod = 0;
        break;
      }
      if (sub.lod == 1 && chosen_lod != 0) chosen_lod = 1;
      if (chosen_lod == 0xFFFFFFFFu) chosen_lod = sub.lod;
    }

    for (const auto& sub : part.subsections) {
      if (sub.lod != chosen_lod) continue;
      const fh1::CarbinPool& pool = (sub.lod == 0 && !part.lod0_pool.vertices.empty()) ? part.lod0_pool : part.lod_pool;
      if (pool.vertices.empty()) continue;
      const MaterialKind mkind = has_real_xds ? classify_car_material(sub.material, part.name) : MaterialKind::kPaint;
      const auto tris = fh1::carbin_triangle_list(sub);
      std::vector<uint32_t> remap(pool.vertices.size(), UINT32_MAX);
      for (size_t ti = 0; ti + 2 < tris.size(); ti += 3) {
        const uint32_t ids[3] = {tris[ti], tris[ti + 2], tris[ti + 1]};  // Z-mirror preserves outward winding
        bool bad = false;
        for (uint32_t vi : ids) {
          if (vi >= pool.vertices.size()) bad = true;
        }
        if (bad) continue;
        for (uint32_t vi : ids) {
          uint32_t& mapped = remap[vi];
          if (mapped == UINT32_MAX) {
            const auto& cv = pool.vertices[vi];
            const auto p = fh1::carbin_position(part, cv);
            const auto n = fh1::carbin_normal(cv);
            const auto uv = fh1::carbin_uv(sub, cv, 0);
            Vertex out_v{};
            out_v.position[0] = p[0];
            out_v.position[1] = p[1];
            out_v.position[2] = -p[2];  // mirror Z into drive::Vehicle +Z forward frame
            out_v.normal[0] = n[0];
            out_v.normal[1] = n[1];
            out_v.normal[2] = -n[2];
            out_v.uv[0] = uv[0];
            out_v.uv[1] = uv[1];
            out_v.occlusion = std::clamp(cv.lighting[0] / 100.0f, 0.35f, 1.0f);
            out_v.kind = float(mkind);
            if (!is_wheel) body_min_y = std::min(body_min_y, out_v.position[1]);
            mapped = uint32_t(dst_v.size());
            dst_v.push_back(out_v);
          }
          dst_i.push_back(mapped);
        }
      }
    }
  }

  GpuCarAsset asset{};
  if (body_min_y < 0.0f && body_min_y > -3.0f) {
    asset.body.lift_y = -body_min_y + 0.08f;
    for (auto& v : body_verts) v.position[1] += asset.body.lift_y;
  }

  // Match wheel track width flush inside the body fenders.
  float body_half_w = 0.80f;
  if (!body_verts.empty()) {
    float max_x = 0.0f;
    for (const auto& v : body_verts) max_x = std::max(max_x, std::fabs(v.position[0]));
    if (max_x > 0.55f && max_x < 1.35f) body_half_w = max_x - 0.14f;
  }
  asset.wheel.lift_y = body_half_w;  // store fitted half-track for flush wheel placement
  if (!upload_mesh(body_verts, body_indices, car_tex_levels, asset.body, error)) return false;

  // Wheel mesh: use real .carbin wheel part if present, else detailed procedural 5-spoke alloy + tire.
  bool real_wheel = !wheel_verts.empty() && !wheel_indices.empty();
  std::vector<fh1::RgbaImage> wheel_tex = car_tex_levels;
  if (!real_wheel) {
    build_procedural_wheel_mesh(wheel_verts, wheel_indices, wheel_tex);
  } else {
    // Center the wheel mesh around (0,0,0) so it spins cleanly around its axle!
    float cx = 0, cy = 0, cz = 0;
    for (const auto& v : wheel_verts) {
      cx += v.position[0]; cy += v.position[1]; cz += v.position[2];
    }
    const float inv = 1.0f / float(wheel_verts.size());
    cx *= inv; cy *= inv; cz *= inv;
    for (auto& v : wheel_verts) {
      v.position[0] -= cx; v.position[1] -= cy; v.position[2] -= cz;
    }
  }
  if (!upload_mesh(wheel_verts, wheel_indices, wheel_tex, asset.wheel, error)) return false;

  // Brake rotor/caliper mesh: try loading a real Brakes/*.rmb.carbin from VFS, else procedural ventilated rotor.
  std::vector<Vertex> brake_verts;
  std::vector<uint32_t> brake_indices;
  std::vector<fh1::RgbaImage> brake_tex;
  bool real_brake = false;
  for (const auto& f : vfs.list_files("media/brakes")) {
    if (!ends_with_ci(f, ".carbin")) continue;
    std::vector<uint8_t> bbytes;
    fh1::Carbin bcb;
    if (vfs.read_file(f, bbytes, nullptr) && fh1::parse_carbin(bbytes, bcb, nullptr) && !bcb.parts.empty()) {
      for (const auto& part : bcb.parts) {
        if (part.empty_box()) continue;
        for (const auto& sub : part.subsections) {
          const fh1::CarbinPool& pool = !part.lod0_pool.vertices.empty() ? part.lod0_pool : part.lod_pool;
          if (pool.vertices.empty()) continue;
          const auto tris = fh1::carbin_triangle_list(sub);
          for (size_t ti = 0; ti + 2 < tris.size(); ti += 3) {
            if (tris[ti] >= pool.vertices.size() || tris[ti + 1] >= pool.vertices.size() ||
                tris[ti + 2] >= pool.vertices.size()) {
              continue;
            }
            for (uint32_t vi : {tris[ti], tris[ti + 2], tris[ti + 1]}) {
              const auto p = fh1::carbin_position(part, pool.vertices[vi]);
              const auto n = fh1::carbin_normal(pool.vertices[vi]);
              brake_indices.push_back(uint32_t(brake_verts.size()));
              brake_verts.push_back(Vertex{{p[0], p[1], -p[2]}, {n[0], n[1], -n[2]}, {0.25f, 0.5f}, 0.9f,
                                           float(MaterialKind::kTextured)});
            }
          }
          break;
        }
      }
      if (!brake_verts.empty()) {
        real_brake = true;
        break;
      }
    }
  }
  if (!real_brake) {
    build_procedural_brake_mesh(brake_verts, brake_indices, brake_tex);
  } else {
    fh1::RgbaImage img;
    img.width = 8;
    img.height = 8;
    img.rgba.assign(8u * 8u * 4u, 190);
    for (size_t i = 0; i < 64; ++i) img.rgba[i * 4u + 3] = 255;
    brake_tex = {std::move(img)};
  }
  if (!upload_mesh(brake_verts, brake_indices, brake_tex, asset.brake, error)) return false;

  LoadedCarStats stats{};
  stats.media_name = chosen_media;
  stats.carbin_member = best_carbin;
  stats.texture_member = best_xds;
  stats.format_version = carbin.format_version;
  stats.tex_width = car_tex_levels[0].width;
  stats.tex_height = car_tex_levels[0].height;
  stats.part_count = carbin.parts.size();
  stats.body_triangles = body_indices.size() / 3;
  stats.wheel_triangles = wheel_indices.size() / 3;
  stats.brake_triangles = brake_indices.size() / 3;
  stats.has_real_xds_texture = has_real_xds;
  stats.has_real_wheel_mesh = real_wheel;
  stats.has_real_brake_mesh = real_brake;

  asset.stats = stats;
  out_stats = stats;
  out_asset_index = cars_.size();
  cars_.push_back(std::move(asset));
  return true;
}

void MultiGameGpuHost::set_frame_state(const float view_proj[16], const std::array<float, 3>& eye,
                                       const world::SkyLightingSample& sky, std::span<const GpuCarPose> cars) {
  std::memcpy(view_proj_, view_proj, sizeof(view_proj_));
  eye_ = eye;
  sky_sample_ = sky;
  frame_cars_.assign(cars.begin(), cars.end());
  r_.scene_.clear[0] = sky.sky_horizon_rgb[0];
  r_.scene_.clear[1] = sky.sky_horizon_rgb[1];
  r_.scene_.clear[2] = sky.sky_horizon_rgb[2];
  r_.scene_.clear[3] = 1.0f;
}

void MultiGameGpuHost::draw_mesh(VkCommandBuffer cmd, const GpuMesh& m, const FrameConstants& fc) {
  if (m.index_count == 0 || !m.vb.buffer || !m.ib.buffer || !m.dset) return;
  vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, r_.pipeline_layout_, 0, 1, &m.dset, 0, nullptr);
  vkCmdPushConstants(cmd, r_.pipeline_layout_, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0,
                     sizeof(FrameConstants), &fc);
  const VkDeviceSize zero = 0;
  vkCmdBindVertexBuffers(cmd, 0, 1, &m.vb.buffer, &zero);
  vkCmdBindIndexBuffer(cmd, m.ib.buffer, 0, VK_INDEX_TYPE_UINT32);
  vkCmdDrawIndexed(cmd, m.index_count, 1, 0, 0, 0);
}

void MultiGameGpuHost::draw_scene(VkCommandBuffer cmd) {
  if (!r_.pipeline_) return;
  vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, r_.pipeline_);

  // 1. Sky dome centered on camera eye.
  if (sky_.index_count > 0) {
    float t_eye[16], mvp[16];
    mat4_translate(eye_[0], eye_[1], eye_[2], t_eye);
    motion_math::mat4_mul(view_proj_, t_eye, mvp);
    FrameConstants fc{};
    std::memcpy(fc.view_projection, mvp, sizeof(mvp));
    fc.light_direction[0] = sky_sample_.sun_direction[0];
    fc.light_direction[1] = sky_sample_.sun_direction[1];
    fc.light_direction[2] = sky_sample_.sun_direction[2];
    fc.eye[0] = 0.0f;
    fc.eye[1] = 0.0f;
    fc.eye[2] = 0.0f;
    draw_mesh(cmd, sky_, fc);
  }

  // 2. World / Circuit scenery + racing line.
  if (world_.index_count > 0) {
    FrameConstants fc{};
    std::memcpy(fc.view_projection, view_proj_, sizeof(view_proj_));
    fc.light_direction[0] = sky_sample_.sun_direction[0];
    fc.light_direction[1] = sky_sample_.sun_direction[1];
    fc.light_direction[2] = sky_sample_.sun_direction[2];
    fc.eye[0] = eye_[0];
    fc.eye[1] = eye_[1];
    fc.eye[2] = eye_[2];
    draw_mesh(cmd, world_, fc);
  }

  // 3. Active vehicles (body + 4 steering/spinning wheels + brake rotors).
  for (const auto& car : frame_cars_) {
    if (car.asset_index >= cars_.size()) continue;
    const auto& asset = cars_[car.asset_index];
    float model[16], mvp[16];
    mat4_from_pose(car.position, car.orientation, model);
    motion_math::mat4_mul(view_proj_, model, mvp);

    // Transform sun light and camera eye into car-local space so car.frag shading is exact!
    const drive::Vec3 l_local = drive::rotate_inverse(
        car.orientation, {sky_sample_.sun_direction[0], sky_sample_.sun_direction[1], sky_sample_.sun_direction[2]});
    const drive::Vec3 eye_local = drive::rotate_inverse(
        car.orientation, {eye_[0] - car.position.x, eye_[1] - car.position.y, eye_[2] - car.position.z});

    FrameConstants fc{};
    std::memcpy(fc.view_projection, mvp, sizeof(mvp));
    fc.light_direction[0] = float(l_local.x);
    fc.light_direction[1] = float(l_local.y);
    fc.light_direction[2] = float(l_local.z);
    fc.paint[0] = car.paint[0];
    fc.paint[1] = car.paint[1];
    fc.paint[2] = car.paint[2];
    fc.paint[3] = 1.0f;
    fc.eye[0] = float(eye_local.x);
    fc.eye[1] = float(eye_local.y);
    fc.eye[2] = float(eye_local.z);
    draw_mesh(cmd, asset.body, fc);

    // Draw 4 wheels + 4 brake rotors at live suspension/steer/spin poses.
    const float half_track = asset.wheel.lift_y > 0.4f ? asset.wheel.lift_y : 0.78f;
    for (int wi = 0; wi < 4; ++wi) {
      const auto& w = car.wheels[size_t(wi)];
      const float wx = w.right_side ? half_track : -half_track;
      float tw[16], ry[16], rx[16], flip[16], tmp1[16], tmp2[16], wlocal[16], wmodel[16], wmvp[16];
      mat4_translate(wx, w.local_centre[1], w.local_centre[2], tw);
      mat4_rot_y(-w.steer_rad, ry);
      mat4_rot_x(w.spin_rad, rx);
      mat4_scale(w.right_side ? 1.0f : -1.0f, 1.0f, 1.0f, flip);
      motion_math::mat4_mul(tw, ry, tmp1);
      motion_math::mat4_mul(tmp1, rx, tmp2);
      motion_math::mat4_mul(tmp2, flip, wlocal);
      motion_math::mat4_mul(model, wlocal, wmodel);
      motion_math::mat4_mul(view_proj_, wmodel, wmvp);

      FrameConstants wfc = fc;
      std::memcpy(wfc.view_projection, wmvp, sizeof(wmvp));
      draw_mesh(cmd, asset.wheel, wfc);

      // Non-spinning brake caliper/rotor mounted behind wheel hub.
      motion_math::mat4_mul(tmp1, flip, wlocal);
      motion_math::mat4_mul(model, wlocal, wmodel);
      motion_math::mat4_mul(view_proj_, wmodel, wmvp);
      std::memcpy(wfc.view_projection, wmvp, sizeof(wmvp));
      draw_mesh(cmd, asset.brake, wfc);
    }
  }
}

}  // namespace carview
