#include "multi_game_boot.h"

#include <SDL3/SDL.h>
#include <stb_image_write.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <limits>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "drive/vehicle.h"
#include "fh1data/carbin.h"
#include "games/fh2/fh2_module.h"
#include "games/fm3/fm3_module.h"
#include "race/racing_line_provider.h"
#include "shift/catalog/racing_catalog.h"
#include "shift/vfs/vfs.h"
#include "world/world_backend.h"

namespace carview {
namespace {

namespace fs = std::filesystem;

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

struct Vec3f {
  float x = 0.0f, y = 0.0f, z = 0.0f;
};

Vec3f operator+(Vec3f a, Vec3f b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
Vec3f operator-(Vec3f a, Vec3f b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
Vec3f operator*(Vec3f a, float s) { return {a.x * s, a.y * s, a.z * s}; }
float dot3(Vec3f a, Vec3f b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Vec3f cross3(Vec3f a, Vec3f b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
Vec3f normalize3(Vec3f v) {
  const float l = std::sqrt(dot3(v, v));
  return l > 1e-6f ? v * (1.0f / l) : Vec3f{0.0f, 1.0f, 0.0f};
}

struct RenderTri {
  Vec3f a{}, b{}, c{};
  Vec3f normal{0.0f, 1.0f, 0.0f};
  std::array<float, 3> color{0.7f, 0.7f, 0.7f};
  bool metallic = false;
};

struct DecodedCarMesh {
  std::string media_name;
  std::string carbin_member;
  uint32_t format_version = 0;
  size_t part_count = 0;
  std::vector<RenderTri> tris;
  Vec3f bounds_min{0.0f, 0.0f, 0.0f};
  Vec3f bounds_max{0.0f, 0.0f, 0.0f};
};

std::array<float, 3> classify_part_color(std::string_view part_name, const std::array<float, 3>& body_paint,
                                         bool& out_metallic) {
  const std::string lo = lower_ascii(part_name);
  out_metallic = false;
  if (lo.find("glass") != std::string::npos || lo.find("wind") != std::string::npos ||
      lo.find("window") != std::string::npos) {
    out_metallic = true;
    return {0.14f, 0.22f, 0.30f};
  }
  if (lo.find("tire") != std::string::npos || lo.find("tyre") != std::string::npos ||
      lo.find("under") != std::string::npos || lo.find("chassis") != std::string::npos ||
      lo.find("interior") != std::string::npos || lo.find("cockpit") != std::string::npos ||
      lo.find("grill") != std::string::npos) {
    return {0.12f, 0.13f, 0.14f};
  }
  if (lo.find("wheel") != std::string::npos || lo.find("rim") != std::string::npos ||
      lo.find("rotor") != std::string::npos || lo.find("exhaust") != std::string::npos ||
      lo.find("chrome") != std::string::npos) {
    out_metallic = true;
    return {0.72f, 0.74f, 0.78f};
  }
  if (lo.find("taillight") != std::string::npos || lo.find("brakelight") != std::string::npos) {
    return {0.85f, 0.12f, 0.10f};
  }
  if (lo.find("headlight") != std::string::npos || lo.find("lamp") != std::string::npos) {
    return {0.95f, 0.94f, 0.84f};
  }
  out_metallic = true;
  return body_paint;
}

bool load_car_from_vfs(const shift::vfs::VirtualFileSystem& vfs, const shift::catalog::ForzaSqliteCatalog& catalog,
                       std::string_view requested_car, std::string_view default_car,
                       const std::array<float, 3>& body_paint, DecodedCarMesh& out, std::string* error) {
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

  // If the default car isn't on this disc (e.g. Disc 2-only), fall back cleanly to the first present drivable car.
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
    if (error) *error = "car archive not found in VFS for '" + chosen_media + "'";
    return false;
  }

  std::vector<uint8_t> zip_bytes;
  if (!vfs.read_file(zip_vpath, zip_bytes, error)) return false;

  std::vector<shift::vfs::ZipMemberInfo> members;
  if (!shift::vfs::list_zip_members_from_bytes(zip_bytes, members, error)) return false;

  // Pick the primary exterior .carbin (preferring <car>.carbin or _lod0.carbin, avoiding cockpit/interior/engine).
  std::string best_member;
  int best_score = -10000;
  const std::string car_lo = lower_ascii(chosen_media);
  for (const auto& mi : members) {
    const std::string& m = mi.name;
    if (!ends_with_ci(m, ".carbin")) continue;
    const std::string lo = lower_ascii(m);
    int score = 0;
    if (lo.find("cockpit") != std::string::npos || lo.find("interior") != std::string::npos) score -= 50;
    if (lo.find("engine") != std::string::npos || lo.find("hood") != std::string::npos ||
        lo.find("bumper") != std::string::npos || lo.find("wing") != std::string::npos ||
        lo.find("skirt") != std::string::npos || lo.find("damage") != std::string::npos) {
      score -= 20;
    }
    if (lo == car_lo + ".carbin" || ends_with_ci(lo, "/" + car_lo + ".carbin")) score += 100;
    if (lo.find("_lod0.carbin") != std::string::npos) score += 80;
    if (lo.find("_lod1.carbin") != std::string::npos) score += 40;
    if (lo.find("_exterior") != std::string::npos) score += 60;
    if (score > best_score) {
      best_score = score;
      best_member = m;
    }
  }
  if (best_member.empty()) {
    if (error) *error = "no .carbin member found inside " + zip_vpath;
    return false;
  }

  std::vector<uint8_t> carbin_bytes;
  if (!shift::vfs::read_zip_member_from_bytes(zip_bytes, best_member, carbin_bytes, error)) return false;

  fh1::Carbin carbin;
  if (!fh1::parse_carbin(carbin_bytes, carbin, error)) return false;

  out = DecodedCarMesh{};
  out.media_name = chosen_media;
  out.carbin_member = best_member;
  out.format_version = carbin.format_version;
  out.part_count = carbin.parts.size();

  Vec3f bmin{1e9f, 1e9f, 1e9f};
  Vec3f bmax{-1e9f, -1e9f, -1e9f};
  bool any_pt = false;

  // Prefer LOD 1 (fast & crisp) if present, else LOD 0, else all subsections.
  for (const auto& part : carbin.parts) {
    if (part.empty_box()) continue;
    bool metallic = false;
    const auto pcol = classify_part_color(part.name, body_paint, metallic);

    // Choose lowest available LOD >= 1 (or 0 if only LOD0 exists) so software rasterization stays interactive.
    uint32_t chosen_lod = 0xFFFFFFFFu;
    for (const auto& sub : part.subsections) {
      if (sub.lod == 1) {
        chosen_lod = 1;
        break;
      }
      if (sub.lod == 0 && chosen_lod != 1) chosen_lod = 0;
      if (chosen_lod == 0xFFFFFFFFu) chosen_lod = sub.lod;
    }

    for (const auto& sub : part.subsections) {
      if (sub.lod != chosen_lod) continue;
      const fh1::CarbinPool& pool = (sub.lod == 0 && !part.lod0_pool.vertices.empty()) ? part.lod0_pool : part.lod_pool;
      if (pool.vertices.empty()) continue;
      const auto indices = fh1::carbin_triangle_list(sub);
      for (size_t i = 0; i + 2 < indices.size(); i += 3) {
        const uint32_t i0 = indices[i], i1 = indices[i + 1], i2 = indices[i + 2];
        if (i0 >= pool.vertices.size() || i1 >= pool.vertices.size() || i2 >= pool.vertices.size()) continue;
        const auto p0 = fh1::carbin_position(part, pool.vertices[i0]);
        const auto p1 = fh1::carbin_position(part, pool.vertices[i1]);
        const auto p2 = fh1::carbin_position(part, pool.vertices[i2]);
        // Mirror Z into drive::Vehicle body frame (+X right, +Y up, +Z forward).
        Vec3f a{p0[0], p0[1], -p0[2]};
        Vec3f b{p2[0], p2[1], -p2[2]};
        Vec3f c{p1[0], p1[1], -p1[2]};
        const Vec3f n = normalize3(cross3(b - a, c - a));
        out.tris.push_back(RenderTri{a, b, c, n, pcol, metallic});
        for (const Vec3f& v : {a, b, c}) {
          bmin.x = std::min(bmin.x, v.x);
          bmin.y = std::min(bmin.y, v.y);
          bmin.z = std::min(bmin.z, v.z);
          bmax.x = std::max(bmax.x, v.x);
          bmax.y = std::max(bmax.y, v.y);
          bmax.z = std::max(bmax.z, v.z);
          any_pt = true;
        }
      }
    }
  }

  if (any_pt) {
    // Shift mesh vertically so bottom sits slightly above road surface (tire contact at y=0).
    const float lift = (bmin.y < 0.0f) ? (-bmin.y + 0.05f) : 0.0f;
    if (lift > 0.0f) {
      for (auto& t : out.tris) {
        t.a.y += lift;
        t.b.y += lift;
        t.c.y += lift;
      }
      bmin.y += lift;
      bmax.y += lift;
    }
    out.bounds_min = bmin;
    out.bounds_max = bmax;
  }
  return !out.tris.empty();
}

// ---- Lightweight 3D Software Framebuffer + 5x7 Bitmap Telemetry HUD ----

struct Framebuffer {
  uint32_t w = 0, h = 0;
  std::vector<uint8_t> rgba;
  std::vector<float> zbuf;

  Framebuffer(uint32_t width, uint32_t height)
      : w(width), h(height), rgba(size_t(width) * size_t(height) * 4u, 0), zbuf(size_t(width) * size_t(height), 1e30f) {}

  void clear_sky(const std::array<float, 3>& top_rgb, const std::array<float, 3>& horizon_rgb) {
    std::fill(zbuf.begin(), zbuf.end(), 1e30f);
    for (uint32_t y = 0; y < h; ++y) {
      const float t = float(y) / float(std::max(1u, h - 1u));
      const float k = std::pow(std::clamp(t, 0.0f, 1.0f), 0.7f);
      const uint8_t r = uint8_t(std::clamp((top_rgb[0] * (1.0f - k) + horizon_rgb[0] * k) * 255.0f, 0.0f, 255.0f));
      const uint8_t g = uint8_t(std::clamp((top_rgb[1] * (1.0f - k) + horizon_rgb[1] * k) * 255.0f, 0.0f, 255.0f));
      const uint8_t b = uint8_t(std::clamp((top_rgb[2] * (1.0f - k) + horizon_rgb[2] * k) * 255.0f, 0.0f, 255.0f));
      uint8_t* row = rgba.data() + size_t(y) * size_t(w) * 4u;
      for (uint32_t x = 0; x < w; ++x) {
        row[x * 4u + 0u] = r;
        row[x * 4u + 1u] = g;
        row[x * 4u + 2u] = b;
        row[x * 4u + 3u] = 255u;
      }
    }
  }

  void blend_pixel(int x, int y, uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    if (x < 0 || y < 0 || x >= int(w) || y >= int(h)) return;
    uint8_t* p = rgba.data() + (size_t(y) * size_t(w) + size_t(x)) * 4u;
    const uint32_t alpha = a;
    const uint32_t inv = 255u - alpha;
    p[0] = uint8_t((uint32_t(r) * alpha + uint32_t(p[0]) * inv) / 255u);
    p[1] = uint8_t((uint32_t(g) * alpha + uint32_t(p[1]) * inv) / 255u);
    p[2] = uint8_t((uint32_t(b) * alpha + uint32_t(p[2]) * inv) / 255u);
    p[3] = 255u;
  }

  void fill_rect(int x0, int y0, int rw, int rh, uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    for (int y = std::max(0, y0); y < std::min(int(h), y0 + rh); ++y) {
      for (int x = std::max(0, x0); x < std::min(int(w), x0 + rw); ++x) {
        blend_pixel(x, y, r, g, b, a);
      }
    }
  }
};

// Minimal 5x7 uppercase ASCII bitmap font for headless telemetry bar.
std::array<uint8_t, 7> glyph5x7(char c) {
  c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
  switch (c) {
    case 'A': return {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11};
    case 'B': return {0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E};
    case 'C': return {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E};
    case 'D': return {0x1C, 0x12, 0x11, 0x11, 0x11, 0x12, 0x1C};
    case 'E': return {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F};
    case 'F': return {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10};
    case 'G': return {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0E};
    case 'H': return {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11};
    case 'I': return {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E};
    case 'J': return {0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C};
    case 'K': return {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11};
    case 'L': return {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F};
    case 'M': return {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11};
    case 'N': return {0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11};
    case 'O': return {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E};
    case 'P': return {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10};
    case 'Q': return {0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D};
    case 'R': return {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11};
    case 'S': return {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E};
    case 'T': return {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04};
    case 'U': return {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E};
    case 'V': return {0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04};
    case 'W': return {0x11, 0x11, 0x11, 0x15, 0x15, 0x1B, 0x11};
    case 'X': return {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11};
    case 'Y': return {0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04};
    case 'Z': return {0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F};
    case '0': return {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E};
    case '1': return {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E};
    case '2': return {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F};
    case '3': return {0x1E, 0x01, 0x01, 0x0E, 0x01, 0x01, 0x1E};
    case '4': return {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02};
    case '5': return {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E};
    case '6': return {0x0E, 0x10, 0x10, 0x1E, 0x11, 0x11, 0x0E};
    case '7': return {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08};
    case '8': return {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E};
    case '9': return {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x01, 0x0E};
    case '-': return {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00};
    case '_': return {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1F};
    case '.': return {0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C};
    case ':': return {0x00, 0x0C, 0x0C, 0x00, 0x0C, 0x0C, 0x00};
    case '/': return {0x01, 0x02, 0x02, 0x04, 0x08, 0x08, 0x10};
    case '|': return {0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04};
    default: return {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
  }
}

void draw_text(Framebuffer& fb, int x, int y, std::string_view text, uint8_t r, uint8_t g, uint8_t b, int scale = 2) {
  int cx = x;
  for (char ch : text) {
    const auto rows = glyph5x7(ch);
    for (int ry = 0; ry < 7; ++ry) {
      for (int rx = 0; rx < 5; ++rx) {
        if (rows[size_t(ry)] & (1u << (4 - rx))) {
          fb.fill_rect(cx + rx * scale, y + ry * scale, scale, scale, r, g, b, 255);
        }
      }
    }
    cx += 6 * scale;
  }
}

struct Camera3D {
  Vec3f eye{};
  Vec3f right{};
  Vec3f up{};
  Vec3f forward{};
  float focal_x = 1.0f;
  float focal_y = 1.0f;
  float cx = 0.0f;
  float cy = 0.0f;
  float near_z = 0.25f;

  static Camera3D look_at(Vec3f eye_pos, Vec3f target, uint32_t w, uint32_t h, float fov_deg = 54.0f) {
    Camera3D cam;
    cam.eye = eye_pos;
    cam.forward = normalize3(target - eye_pos);
    cam.right = normalize3(cross3(cam.forward, Vec3f{0.0f, 1.0f, 0.0f}));
    cam.up = cross3(cam.right, cam.forward);
    const float f = 1.0f / std::tan(fov_deg * 0.5f * kPi / 180.0f);
    cam.focal_y = 0.5f * float(h) * f;
    cam.focal_x = cam.focal_y;
    cam.cx = 0.5f * float(w);
    cam.cy = 0.5f * float(h);
    return cam;
  }

  Vec3f to_view(Vec3f p) const {
    const Vec3f d = p - eye;
    return {dot3(d, right), dot3(d, up), dot3(d, forward)};
  }
};

void rasterize_triangle(Framebuffer& fb, const Camera3D& cam, Vec3f wa, Vec3f wb, Vec3f wc,
                        const std::array<uint8_t, 3>& rgb) {
  const Vec3f va = cam.to_view(wa);
  const Vec3f vb = cam.to_view(wb);
  const Vec3f vc = cam.to_view(wc);
  if (va.z <= cam.near_z || vb.z <= cam.near_z || vc.z <= cam.near_z) return;
  if (va.z > 420.0f && vb.z > 420.0f && vc.z > 420.0f) return;

  const float sx0 = cam.cx + (va.x / va.z) * cam.focal_x;
  const float sy0 = cam.cy - (va.y / va.z) * cam.focal_y;
  const float sx1 = cam.cx + (vb.x / vb.z) * cam.focal_x;
  const float sy1 = cam.cy - (vb.y / vb.z) * cam.focal_y;
  const float sx2 = cam.cx + (vc.x / vc.z) * cam.focal_x;
  const float sy2 = cam.cy - (vc.y / vc.z) * cam.focal_y;

  const float area = (sx1 - sx0) * (sy2 - sy0) - (sy1 - sy0) * (sx2 - sx0);
  if (std::fabs(area) < 0.05f) return;
  const float inv_area = 1.0f / area;

  const int min_x = std::max(0, int(std::floor(std::min({sx0, sx1, sx2}))));
  const int max_x = std::min(int(fb.w) - 1, int(std::ceil(std::max({sx0, sx1, sx2}))));
  const int min_y = std::max(0, int(std::floor(std::min({sy0, sy1, sy2}))));
  const int max_y = std::min(int(fb.h) - 1, int(std::ceil(std::max({sy0, sy1, sy2}))));
  if (min_x > max_x || min_y > max_y) return;

  const float iz0 = 1.0f / va.z, iz1 = 1.0f / vb.z, iz2 = 1.0f / vc.z;
  for (int y = min_y; y <= max_y; ++y) {
    const float py = float(y) + 0.5f;
    for (int x = min_x; x <= max_x; ++x) {
      const float px = float(x) + 0.5f;
      const float w0 = ((sx1 - px) * (sy2 - py) - (sy1 - py) * (sx2 - px)) * inv_area;
      const float w1 = ((sx2 - px) * (sy0 - py) - (sy2 - py) * (sx0 - px)) * inv_area;
      const float w2 = 1.0f - w0 - w1;
      if (w0 < 0.0f || w1 < 0.0f || w2 < 0.0f) continue;
      const float iz = w0 * iz0 + w1 * iz1 + w2 * iz2;
      const float z = 1.0f / std::max(1e-6f, iz);
      const size_t idx = size_t(y) * size_t(fb.w) + size_t(x);
      if (z < fb.zbuf[idx]) {
        fb.zbuf[idx] = z;
        uint8_t* p = fb.rgba.data() + idx * 4u;
        p[0] = rgb[0];
        p[1] = rgb[1];
        p[2] = rgb[2];
        p[3] = 255u;
      }
    }
  }
}

std::array<uint8_t, 3> shade_color(const std::array<float, 3>& base, Vec3f normal, Vec3f sun_dir, Vec3f view_dir,
                                   const world::CircuitTrackLighting& light, bool metallic, float dist,
                                   const std::array<float, 3>& fog_rgb) {
  const float ndotl = std::max(0.0f, dot3(normal, sun_dir));
  const float hemi = 0.5f * (normal.y + 1.0f);
  float spec = 0.0f;
  if (metallic) {
    const Vec3f h = normalize3(sun_dir + view_dir);
    spec = std::pow(std::max(0.0f, dot3(normal, h)), 28.0f) * 0.55f;
  }
  const float fog = std::clamp((dist - 120.0f) / 260.0f, 0.0f, 0.72f);
  std::array<uint8_t, 3> out{};
  for (int k = 0; k < 3; ++k) {
    const float amb = light.ambient_rgb[size_t(k)] * 0.65f +
                      (light.sh_bottom_rgb[size_t(k)] * (1.0f - hemi) + light.sh_top_rgb[size_t(k)] * hemi) * 0.65f;
    const float diff = light.sh_dir_rgb[size_t(k)] * ndotl * 0.85f;
    float c = base[size_t(k)] * (amb + diff) + spec;
    c = c * (1.0f - fog) + fog_rgb[size_t(k)] * fog;
    // Filmic-ish gamma curve.
    c = std::pow(std::clamp(c, 0.0f, 1.0f), 0.88f);
    out[size_t(k)] = uint8_t(std::clamp(c * 255.0f, 0.0f, 255.0f));
  }
  return out;
}

Vec3f transform_body_pt(const drive::Vec3& pos, const drive::Quat& rot, Vec3f local) {
  const drive::Vec3 r = drive::rotate(rot, drive::Vec3{local.x, local.y, local.z});
  return {float(pos.x + r.x), float(pos.y + r.y), float(pos.z + r.z)};
}

Vec3f transform_body_dir(const drive::Quat& rot, Vec3f local) {
  const drive::Vec3 r = drive::rotate(rot, drive::Vec3{local.x, local.y, local.z});
  return normalize3({float(r.x), float(r.y), float(r.z)});
}

void render_frame(Framebuffer& fb, const world::IWorldBackend& world_backend, const DecodedCarMesh& car_mesh,
                  const drive::Vehicle& vehicle, const race::MlpCircuitData* mlp, std::string_view title_badge,
                  std::string_view track_label) {
  const bool is_fm3 = (title_badge == "FM3");
  world::CircuitTrackLighting light = world_backend.lighting();
  if (!light.parsed) {
    light.ambient_rgb = {0.28f, 0.30f, 0.34f};
    light.sh_top_rgb = is_fm3 ? std::array<float, 3>{0.42f, 0.50f, 0.65f} : std::array<float, 3>{0.45f, 0.56f, 0.72f};
    light.sh_bottom_rgb = {0.16f, 0.14f, 0.12f};
    light.sh_dir_rgb = {1.05f, 0.96f, 0.82f};
  }
  const std::array<float, 3> sky_top = is_fm3 ? std::array<float, 3>{0.22f, 0.42f, 0.72f}
                                              : std::array<float, 3>{0.16f, 0.46f, 0.78f};
  const std::array<float, 3> sky_hor = is_fm3 ? std::array<float, 3>{0.74f, 0.80f, 0.86f}
                                              : std::array<float, 3>{0.88f, 0.78f, 0.64f};
  fb.clear_sky(sky_top, sky_hor);

  const drive::Vec3 cpos = vehicle.position();
  const drive::Quat crot = vehicle.orientation();
  const Vec3f car_fwd = transform_body_dir(crot, {0.0f, 0.0f, 1.0f});
  const Vec3f car_right = transform_body_dir(crot, {1.0f, 0.0f, 0.0f});
  const Vec3f car_origin{float(cpos.x), float(cpos.y), float(cpos.z)};

  // Elevated rear three-quarter chase camera showing both the decoded car and the circuit/world ahead.
  const Vec3f eye = car_origin - car_fwd * 5.8f + car_right * 1.65f + Vec3f{0.0f, 2.35f, 0.0f};
  const Vec3f target = car_origin + car_fwd * 3.5f + Vec3f{0.0f, 0.85f, 0.0f};
  const Camera3D cam = Camera3D::look_at(eye, target, fb.w, fb.h, 54.0f);
  const Vec3f sun_dir = normalize3({0.42f, 0.78f, -0.45f});

  // 1. Render nearby world/track scenery triangles (culled around camera for speed).
  const auto world_tris = world_backend.scenery_triangles();
  for (const auto& wt : world_tris) {
    const float dx = wt.a[0] - eye.x;
    const float dz = wt.a[2] - eye.z;
    const float dist2 = dx * dx + dz * dz;
    if (dist2 > 340.0f * 340.0f) continue;
    const Vec3f a{wt.a[0], wt.a[1], wt.a[2]};
    const Vec3f b{wt.b[0], wt.b[1], wt.b[2]};
    const Vec3f c{wt.c[0], wt.c[1], wt.c[2]};
    const Vec3f n{wt.normal[0], wt.normal[1], wt.normal[2]};
    const auto rgb = shade_color(wt.color, n, sun_dir, normalize3(eye - a), light, false, std::sqrt(dist2), sky_hor);
    rasterize_triangle(fb, cam, a, b, c, rgb);
  }

  // 2. Render FM3 racing-line strip from MLPDataStart .geo slightly above track surface.
  if (mlp && mlp->line.points.size() >= 2) {
    const auto& pts = mlp->line.points;
    for (size_t i = 0; i + 1 < pts.size(); ++i) {
      const float dx = pts[i].x - eye.x;
      const float dz = pts[i].z - eye.z;
      if (dx * dx + dz * dz > 160.0f * 160.0f) continue;
      const Vec3f p0{pts[i].race_x(), pts[i].race_y() + 0.08f, pts[i].race_z()};
      const Vec3f p1{pts[i + 1].race_x(), pts[i + 1].race_y() + 0.08f, pts[i + 1].race_z()};
      const Vec3f seg = normalize3(p1 - p0);
      const Vec3f side = normalize3(cross3(Vec3f{0.0f, 1.0f, 0.0f}, seg)) * 0.28f;
      const std::array<uint8_t, 3> line_rgb{54, 224, 96};
      rasterize_triangle(fb, cam, p0 - side, p0 + side, p1 + side, line_rgb);
      rasterize_triangle(fb, cam, p0 - side, p1 + side, p1 - side, line_rgb);
    }
  }

  // 3. Soft dark contact shadow directly under the vehicle chassis.
  {
    const float sx = std::max(0.95f, 0.55f * (car_mesh.bounds_max.x - car_mesh.bounds_min.x));
    const float sz = std::max(2.0f, 0.52f * (car_mesh.bounds_max.z - car_mesh.bounds_min.z));
    const Vec3f s0 = transform_body_pt(cpos, crot, {-sx, 0.04f, -sz});
    const Vec3f s1 = transform_body_pt(cpos, crot, {sx, 0.04f, -sz});
    const Vec3f s2 = transform_body_pt(cpos, crot, {sx, 0.04f, sz});
    const Vec3f s3 = transform_body_pt(cpos, crot, {-sx, 0.04f, sz});
    const std::array<uint8_t, 3> sh{22, 24, 28};
    rasterize_triangle(fb, cam, s0, s1, s2, sh);
    rasterize_triangle(fb, cam, s0, s2, s3, sh);
  }

  // 4. Render decoded .carbin vehicle mesh at live physics pose.
  for (const auto& t : car_mesh.tris) {
    const Vec3f a = transform_body_pt(cpos, crot, t.a);
    const Vec3f b = transform_body_pt(cpos, crot, t.b);
    const Vec3f c = transform_body_pt(cpos, crot, t.c);
    const Vec3f n = transform_body_dir(crot, t.normal);
    const float dist = std::sqrt(dot3(a - eye, a - eye));
    const auto rgb = shade_color(t.color, n, sun_dir, normalize3(eye - a), light, t.metallic, dist, sky_hor);
    rasterize_triangle(fb, cam, a, b, c, rgb);
  }

  // 5. Crisp telemetry HUD bar at bottom of framebuffer.
  const int bar_h = std::max(28, int(fb.h / 11));
  const int bar_y = int(fb.h) - bar_h;
  fb.fill_rect(0, bar_y, int(fb.w), bar_h, 12, 16, 22, 215);
  const std::array<uint8_t, 3> accent = is_fm3 ? std::array<uint8_t, 3>{220, 44, 40}
                                               : std::array<uint8_t, 3>{246, 152, 24};
  fb.fill_rect(0, bar_y, int(fb.w), 3, accent[0], accent[1], accent[2], 255);

  int grounded = 0;
  for (const auto& w : vehicle.wheels()) {
    if (w.contact) ++grounded;
  }
  const double kmh = std::fabs(vehicle.speed()) * 3.6;
  char hud[192];
  std::snprintf(hud, sizeof(hud), "%.*s | %s | %.*s | %.0f KMH | %.0f RPM | G%d | W%d/4",
                int(title_badge.size()), title_badge.data(), car_mesh.media_name.c_str(), int(track_label.size()),
                track_label.data(), kmh, vehicle.rpm(), vehicle.gear(), grounded);
  const int scale = (fb.w >= 860) ? 2 : 1;
  draw_text(fb, 10, bar_y + (bar_h - 7 * scale) / 2, hud, 242, 244, 248, scale);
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

}  // namespace

int run_multi_game_drive(const DriveConfig& cfg) {
  const bool is_fh2 = (cfg.game_id == "fh2");
  const bool is_fm3 = (cfg.game_id == "fm3");
  if (!is_fh2 && !is_fm3) {
    std::fprintf(stderr, "carview: unsupported multi-game id '%s'\n", cfg.game_id.c_str());
    return 2;
  }

  fs::path game_root = cfg.game_root_given;
  if (game_root.empty()) {
    const char* env_primary = is_fh2 ? std::getenv("SHIFT_FH2_ISO") : std::getenv("SHIFT_FM3_ROOT");
    const char* env_alt = is_fh2 ? std::getenv("SHIFT_FH2_ROOT") : nullptr;
    if (env_primary && *env_primary) game_root = env_primary;
    else if (env_alt && *env_alt) game_root = env_alt;
  }
  if (game_root.empty()) {
    std::fprintf(stderr, "carview: --game %s requires --game-dir <disc-dir-or-iso>\n", cfg.game_id.c_str());
    return 2;
  }

  shift::vfs::VirtualFileSystem vfs;
  std::string err;
  ft360::Forza360Layout layout;
  std::string default_car;
  std::string badge = is_fm3 ? "FM3" : "FH2";
  std::array<float, 3> body_paint = is_fm3 ? std::array<float, 3>{0.78f, 0.10f, 0.12f}
                                           : std::array<float, 3>{0.94f, 0.56f, 0.08f};

  shift::games::fh2::Fh2GameModule fh2_mod;
  shift::games::fm3::Fm3GameModule fm3_mod;

  if (is_fh2) {
    layout = fh2_mod.layout();
    default_car = fh2_mod.default_car_media_name();
    if (!fh2_mod.mount_content(vfs, game_root, &cfg.resolved_state_paths.root, &err)) {
      std::fprintf(stderr, "carview(fh2): mount failed: %s\n", err.c_str());
      return 1;
    }
  } else {
    layout = fm3_mod.layout();
    default_car = fm3_mod.default_car_media_name();
    fs::path disc2_root;
    if (const char* env_d2 = std::getenv("SHIFT_FM3_DISC2"); env_d2 && *env_d2) disc2_root = env_d2;
    const fs::path* d2_ptr = disc2_root.empty() ? nullptr : &disc2_root;
    if (!fm3_mod.mount_content(vfs, game_root, d2_ptr, &cfg.resolved_state_paths.root, &err)) {
      std::fprintf(stderr, "carview(fm3): mount failed: %s\n", err.c_str());
      return 1;
    }
  }

  // 1. Open schema-adaptive SQLite catalog.
  shift::catalog::ForzaSqliteCatalog catalog;
  if (!catalog.load_from_vfs(vfs, layout, &err)) {
    std::fprintf(stderr, "carview(%s): catalog load failed: %s\n", cfg.game_id.c_str(), err.c_str());
    return 1;
  }
  std::printf("[%s] catalog: profile=%s tables=%zu cars=%zu tracks=%zu events=%zu\n", badge.c_str(),
              catalog.schema_info().detected_profile.c_str(), catalog.schema_info().table_count, catalog.cars().size(),
              catalog.tracks().size(), catalog.events().size());

  // 2. Decode real retail .carbin via multi-version ARCH-12 loader.
  DecodedCarMesh car_mesh;
  if (!load_car_from_vfs(vfs, catalog, cfg.car, default_car, body_paint, car_mesh, &err)) {
    std::fprintf(stderr, "carview(%s): carbin load failed: %s\n", cfg.game_id.c_str(), err.c_str());
    return 1;
  }
  std::printf("[%s] carbin: media=%s member=%s fmt=v%u parts=%zu tris=%zu\n", badge.c_str(),
              car_mesh.media_name.c_str(), car_mesh.carbin_member.c_str(), car_mesh.format_version, car_mesh.part_count,
              car_mesh.tris.size());

  // 3. Open OpenWorldBackend (FH2 Anthem) or CircuitTrackBackend (FM3 Circuit) + MLP racing line.
  std::unique_ptr<world::IWorldBackend> backend;
  race::MlpCircuitData mlp;
  bool has_mlp = false;
  std::string track_label;

  if (is_fh2) {
    auto ow = std::make_unique<world::OpenWorldBackend>();
    const auto manifest = fh2_mod.default_world_manifest();
    if (!ow->open_from_vfs(vfs, manifest, 0.0, 0.0, 450.0, &err)) {
      std::fprintf(stderr, "carview(fh2): Anthem world load failed: %s\n", err.c_str());
      return 1;
    }
    track_label = "Anthem";
    backend = std::move(ow);
  } else {
    std::string track_name = "LagunaSeca";
    if (!cfg.world_dir.empty()) {
      track_name = cfg.world_dir.filename().string();
      if (track_name.empty()) track_name = cfg.world_dir.string();
    }
    auto ct = std::make_unique<world::CircuitTrackBackend>();
    const auto manifest = fm3_mod.circuit_manifest(track_name, "ribbon_00");
    if (!ct->open_from_vfs(vfs, manifest, /*max_rmb_models=*/96, &err)) {
      std::fprintf(stderr, "carview(fm3): circuit '%s' load failed: %s\n", track_name.c_str(), err.c_str());
      return 1;
    }
    track_label = track_name;

    // Load MLPDataStart .geo/.seg/.pit from VFS if present.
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
      std::printf("[FM3] mlp: stem=%s pts=%zu sectors=%zu pit_in=%zu len=%.1fm\n", mlp.track_stem.c_str(),
                  mlp.line.points.size(), mlp.sectors.size(), mlp.pit_lane.pit_in.size(),
                  race::centre_length(mlp.line));
    }
    backend = std::move(ct);
  }
  std::printf("[%s] world: %s\n", badge.c_str(), backend->summary().c_str());

  // 4. Resolve spawn pose on the real BVH8 collision ground.
  double sx = 0.0, sy = 1.0, sz = 0.0, heading = 0.0;
  if (has_mlp && mlp.line.points.size() >= 6) {
    const auto& p0 = mlp.line.points[0];
    const auto& p1 = mlp.line.points[5];
    sx = double(p0.x);
    sz = double(p0.z);
    heading = std::atan2(double(p1.x - p0.x), double(p1.z - p0.z));
    double hit_y = 0.0;
    if (backend->collision().sample_height(sx, sz, hit_y)) {
      sy = hit_y;
    } else {
      sy = double(p0.y);
    }
  } else {
    const auto& m = backend->manifest();
    sx = double(m.default_spawn[0]);
    sz = double(m.default_spawn[2]);
    heading = double(m.default_heading_rad);
    double hit_y = 0.0;
    if (backend->collision().sample_height(sx, sz, hit_y)) {
      sy = hit_y;
    } else if (backend->bounds().valid) {
      sx = 0.5 * double(backend->bounds().min_pt[0] + backend->bounds().max_pt[0]);
      sz = 0.5 * double(backend->bounds().min_pt[2] + backend->bounds().max_pt[2]);
      if (backend->collision().sample_height(sx, sz, hit_y)) sy = hit_y;
    }
  }

  // 5. Instantiate deterministic drive::Vehicle physics on real ground.
  drive::CarParams params{};
  const double wr = 0.33;
  params.wheel_centres = {drive::Vec3{-0.80, wr, 1.32}, drive::Vec3{0.80, wr, 1.32}, drive::Vec3{-0.82, wr, -1.28},
                          drive::Vec3{0.82, wr, -1.28}};
  params.tyre_radius = {wr, wr, wr, wr};
  params.centre_of_mass = {0.0, 0.48, 0.04};
  if (const auto* cat_car = catalog.find_car_by_media(car_mesh.media_name)) {
    if (cat_car->curb_weight > 500.0 && cat_car->curb_weight < 5000.0) {
      params.mass = cat_car->curb_weight;
    }
  }
  drive::FlatGround fallback_ground(sy);
  const drive::Ground* ground = backend->collision().ground() ? backend->collision().ground() : &fallback_ground;

  drive::Vehicle vehicle(params);
  vehicle.reset(drive::Vec3{sx, sy + 0.18, sz}, heading);
  vehicle.settle_on_ground(*ground);

  const uint32_t fb_w = std::clamp(cfg.width, 160u, 1920u);
  const uint32_t fb_h = std::clamp(cfg.height, 90u, 1080u);
  Framebuffer fb(fb_w, fb_h);

  // Interactive SDL3 preview when not --headless.
  if (!cfg.headless) {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
      std::fprintf(stderr, "carview(%s): SDL_Init failed: %s\n", cfg.game_id.c_str(), SDL_GetError());
      return 1;
    }
    std::string title = "Shift Engine [" + badge + "] — " + car_mesh.media_name + " @ " + track_label;
    SDL_Window* win = SDL_CreateWindow(title.c_str(), int(fb_w), int(fb_h), 0);
    if (!win) {
      std::fprintf(stderr, "carview(%s): window creation failed: %s\n", cfg.game_id.c_str(), SDL_GetError());
      SDL_Quit();
      return 1;
    }
    bool running = true;
    uint32_t frames = 0;
    while (running) {
      SDL_Event ev;
      while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_EVENT_QUIT) running = false;
        if (ev.type == SDL_EVENT_KEY_DOWN && ev.key.scancode == SDL_SCANCODE_ESCAPE) running = false;
      }
      const bool* keys = SDL_GetKeyboardState(nullptr);
      drive::Input in{};
      if (keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP]) in.throttle = 1.0;
      if (keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN]) in.brake = 1.0;
      if (keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT]) in.steer -= 1.0;
      if (keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT]) in.steer += 1.0;
      if (keys[SDL_SCANCODE_SPACE]) in.handbrake = true;

      // 2 physics ticks per 60 Hz frame.
      vehicle.step(in, *ground);
      vehicle.step(in, *ground);

      render_frame(fb, *backend, car_mesh, vehicle, has_mlp ? &mlp : nullptr, badge, track_label);
      if (SDL_Surface* surf = SDL_GetWindowSurface(win)) {
        const int copy_w = std::min(int(fb_w), surf->w);
        const int copy_h = std::min(int(fb_h), surf->h);
        SDL_ConvertPixels(copy_w, copy_h, SDL_PIXELFORMAT_RGBA32, fb.rgba.data(), int(fb_w * 4u), surf->format,
                          surf->pixels, surf->pitch);
        SDL_UpdateWindowSurface(win);
      }
      SDL_Delay(16);
      ++frames;
      if (cfg.window_frames_limit > 0 && frames >= cfg.window_frames_limit) running = false;
    }
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
  }

  // Headless deterministic drive + optional PNG capture(s).
  const double total_sec = std::clamp(cfg.seconds > 0.0 ? cfg.seconds : 1.0, 0.05, 60.0);
  const int total_steps = std::max(1, int(std::round(total_sec / drive::Vehicle::kStep)));
  const double shot_every = (cfg.every > 0.0) ? cfg.every : total_sec;
  const bool multi_shot = !cfg.out.empty() && (total_sec / shot_every > 1.5);
  int next_shot_step = std::max(1, int(std::round(shot_every / drive::Vehicle::kStep)));
  int shots_written = 0;

  const drive::Vec3 start_pos = vehicle.position();
  double peak_kmh = 0.0;

  for (int step = 1; step <= total_steps; ++step) {
    drive::Input in{};
    in.throttle = 0.85;
    // Gentle lookahead steering along FM3 MLP centerline so the car stays on the circuit!
    if (has_mlp && mlp.line.points.size() >= 10) {
      const drive::Vec3 p = vehicle.position();
      size_t best_idx = 0;
      double best_d2 = 1e30;
      for (size_t i = 0; i < mlp.line.points.size(); ++i) {
        const double dx = double(mlp.line.points[i].x) - p.x;
        const double dz = double(mlp.line.points[i].z) - p.z;
        const double d2 = dx * dx + dz * dz;
        if (d2 < best_d2) {
          best_d2 = d2;
          best_idx = i;
        }
      }
      const auto& aim = mlp.line.points[(best_idx + 10) % mlp.line.points.size()];
      const drive::Vec3 fwd = drive::rotate(vehicle.orientation(), drive::Vec3{0.0, 0.0, 1.0});
      const drive::Vec3 right = drive::rotate(vehicle.orientation(), drive::Vec3{1.0, 0.0, 0.0});
      const double dx = double(aim.x) - p.x;
      const double dz = double(aim.z) - p.z;
      const double lat = dx * right.x + dz * right.z;
      const double lon = std::max(1.0, dx * fwd.x + dz * fwd.z);
      in.steer = std::clamp(std::atan2(lat, lon) * 1.4, -0.6, 0.6);
    }

    vehicle.step(in, *ground);
    peak_kmh = std::max(peak_kmh, std::fabs(vehicle.speed()) * 3.6);

    if (!cfg.out.empty() && (step == next_shot_step || (step == total_steps && shots_written == 0))) {
      render_frame(fb, *backend, car_mesh, vehicle, has_mlp ? &mlp : nullptr, badge, track_label);
      const std::string png_path = format_out_png(cfg.out, shots_written, multi_shot);
      if (!stbi_write_png(png_path.c_str(), int(fb_w), int(fb_h), 4, fb.rgba.data(), int(fb_w * 4u))) {
        std::fprintf(stderr, "carview(%s): failed to write PNG %s\n", cfg.game_id.c_str(), png_path.c_str());
        return 1;
      }
      std::printf("[%s] wrote %s (%ux%u, t=%.2fs)\n", badge.c_str(), png_path.c_str(), fb_w, fb_h,
                  double(step) * drive::Vehicle::kStep);
      ++shots_written;
      next_shot_step += std::max(1, int(std::round(shot_every / drive::Vehicle::kStep)));
    }
  }

  const drive::Vec3 end_pos = vehicle.position();
  const double dist_m = std::hypot(end_pos.x - start_pos.x, end_pos.z - start_pos.z);
  int grounded = 0;
  for (const auto& w : vehicle.wheels()) {
    if (w.contact) ++grounded;
  }
  std::printf("[%s] drive complete: t=%.2fs dist=%.2fm speed=%.1fkm/h (peak=%.1fkm/h) rpm=%.0f gear=%d grounded=%d/4 "
              "pos=(%.2f,%.2f,%.2f)\n",
              badge.c_str(), double(total_steps) * drive::Vehicle::kStep, dist_m, std::fabs(vehicle.speed()) * 3.6,
              peak_kmh, vehicle.rpm(), vehicle.gear(), grounded, end_pos.x, end_pos.y, end_pos.z);
  return 0;
}

}  // namespace carview
