#include "multi_game_gpu.h"
#include "contact_shadow_frag_spv.h"
#include "contact_shadow_vert_spv.h"
#include "particle_frag_spv.h"
#include "particle_vert_spv.h"
#include "renderer_internal.h"
#include "shadow_frag_spv.h"
#include "showroom.h"
#include "showroom_frag_spv.h"
#include "showroom_opaque_frag_spv.h"
#include "showroom_vert_spv.h"
#include "skid_frag_spv.h"
#include "skid_vert_spv.h"
#include "sky_frag_spv.h"
#include "sky_vert_spv.h"
#include "world_frag_spv.h"
#include "world_opaque_frag_spv.h"
#include "world_vert_spv.h"

#include <algorithm>
#include <cctype>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <unordered_map>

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

struct WorldPush {
  float model[16];
  float sun[4];
  float up[4];
  float tint[4];
  float params[4];
};
static_assert(sizeof(WorldPush) == 128);

struct MgShowroomPush {
  float model[16];
  float uv0[4];     // U offset, U scale, V offset, V scale
  float uv1[4];
  float tint[4];
  float params[4];  // x = material class, y = flags, z = submat, w = finish override
};
static_assert(sizeof(MgShowroomPush) == 128);

struct MgCarVertex {
  float pos[3];
  float frame_q[4];  // unit quaternion mapping (+1, 0, 0) -> vertex normal
  float uv0[2];
  float uv1[2];
  uint8_t light[4];  // baked AO / lighting
};
static_assert(sizeof(MgCarVertex) == 48);

struct MgCarInstanceGpu {
  float model[16];
  float stripe[4];
  float lamp_rgb[30][4];
  float pad[4];
};

struct MgSkidPush {
  float model[16];
  float sun_dir[4];
  float up_dir[4];
};
static_assert(sizeof(MgSkidPush) == 96);

struct MgContactShadowPush {
  float model[16];
  float params[4];
  float wheels_uv[4];
};
static_assert(sizeof(MgContactShadowPush) == 96);

struct MgSkidVertex {
  float pos[3];
  float normal[3];
  float uv[2];
  uint8_t rgba[4];
};
static_assert(sizeof(MgSkidVertex) == 36);

struct MgParticlePush {
  float viewport_near[4];
  float sun_dir[4];
  float up_dir[4];
};
static_assert(sizeof(MgParticlePush) == 48);

struct MgParticleGpu {
  float pos_sx[4];
  float vel_sy[4];
  float uv_rect[4];
  float color[4];
  float light[4];
  float extra[4];
};
static_assert(sizeof(MgParticleGpu) == 96);

constexpr uint32_t kMaxMgSkidVerts = 16384u;
constexpr uint32_t kMaxMgParticles = 4096u;

// Showroom material classes matching apps/carview/shaders/showroom_frag.glsl.
constexpr uint32_t kMatClassOpaque = 0u;
constexpr uint32_t kMatClassPaint = 1u;
constexpr uint32_t kMatClassGlass = 2u;
constexpr uint32_t kMatClassLamp = 3u;
constexpr uint32_t kMatClassInterior = 4u;
constexpr uint32_t kMatClassTyre = 6u;
constexpr uint32_t kMatClassRim = 7u;
constexpr uint32_t kMatClassCaliper = 8u;
constexpr uint32_t kMatClassChrome = 9u;
constexpr uint32_t kMatClassCarbon = 10u;

constexpr uint32_t kCarFlagMetallic = 2u;
constexpr uint32_t kCarFlagLivery = 8u;
constexpr uint32_t kCarFlagNoSlot0 = 16u;
constexpr uint32_t kCarFlagRaceLivery = 128u;
constexpr uint32_t kCarFlagLampEmissive = 2048u;

inline std::array<float, 4> normal_to_frame_quat(V3 n) {
  n = vnorm(n);
  if (n.x < -0.9995f) return {0.0f, 0.0f, 1.0f, 0.0f};
  // Quaternion rotating (+1, 0, 0) onto n: v = cross((1,0,0), n) = (0, -n.z, n.y), w = 1 + n.x.
  const float qx = 0.0f;
  const float qy = -n.z;
  const float qz = n.y;
  const float qw = 1.0f + n.x;
  const float inv = 1.0f / std::max(1e-6f, std::sqrt(qx * qx + qy * qy + qz * qz + qw * qw));
  return {qx * inv, qy * inv, qz * inv, qw * inv};
}

struct ClassifiedCarMat {
  uint32_t klass = kMatClassOpaque;
  uint32_t flags = 0u;
  uint8_t lamp_role = 0u;  // 0=none, 1=headlight, 2=taillight/brake, 3=reverse
  uint8_t tex_slot = 0u;   // 0=body, 1=lights, 2=interior
  uint8_t submat = 0u;     // showroom_frag.glsl submat (e.g. 19=satin carbon/aero)
};

bool contains_any(const std::string& s, std::initializer_list<const char*> needles) {
  for (const char* n : needles) {
    if (s.find(n) != std::string::npos) return true;
  }
  return false;
}

ClassifiedCarMat classify_car_pbr(std::string_view material, std::string_view part_name, bool is_wheel,
                                  bool has_lights_tex, bool has_interior_tex) {
  const std::string m = lower_ascii(material);
  const std::string p = lower_ascii(part_name);
  ClassifiedCarMat out{};
  if (is_wheel) {
    if (contains_any(m, {"tire", "tyre", "rubber", "tread"}) || contains_any(p, {"tire", "tyre"})) {
      out.klass = kMatClassTyre;
      return out;
    }
    out.klass = kMatClassRim;
    return out;
  }
  if (m == "body" || m.rfind("body_", 0) == 0 || m.find("paint") != std::string::npos) {
    out.klass = kMatClassPaint;
    out.flags = kCarFlagMetallic;
    return out;
  }
  if (contains_any(m, {"window", "glass"}) || contains_any(p, {"glass", "windshield"})) {
    out.klass = kMatClassGlass;
    return out;
  }
  if (contains_any(m, {"caliper", "rotor", "brakedisc", "brake_disc", "disc"}) ||
      contains_any(p, {"caliper", "rotor"})) {
    out.klass = kMatClassCaliper;
    return out;
  }
  if (contains_any(m, {"light", "lamp", "headlight", "taillight", "brake"}) ||
      contains_any(p, {"light", "lamp"})) {
    out.klass = kMatClassLamp;
    out.tex_slot = has_lights_tex ? 1u : 0u;
    if (m.find("rev") != std::string::npos || p.find("rev") != std::string::npos) {
      out.lamp_role = 3u;
    } else if (contains_any(m, {"tail", "brake", "rear"}) || contains_any(p, {"tail", "rear"})) {
      out.lamp_role = 2u;
    } else {
      out.lamp_role = 1u;
    }
    return out;
  }
  if (contains_any(m, {"chrome", "mirror", "exhaust", "badge", "emblem"})) {
    out.klass = kMatClassChrome;
    return out;
  }
  // Dark satin carbon / aero trim (showroom_frag.glsl kInterior submat=19 renders dark satin charcoal
  // instead of kCarbon+kFlagNoSlot0 which evaluates t0=(1,1,1) white).
  if (contains_any(m, {"carbon", "diffuser", "splitter"}) || contains_any(p, {"diffuser", "splitter"})) {
    out.klass = kMatClassInterior;
    out.flags = kCarFlagNoSlot0;
    out.submat = 19u;
    return out;
  }
  // Dark matte underbody, wheelwells, engine bay, intake/radiator, grille, plastic, rubber & dark trim.
  if (contains_any(m, {"underbody", "undercarriage", "undertray", "wheelwell", "wheel_well", "fender_inner",
                       "inner_fender", "chassis", "floor", "intake", "radiator", "mudguard", "mud_guard", "sill",
                       "trim", "molding", "moulding", "plastic", "rubber", "vent", "grill", "mesh", "engine", "black",
                       "matte", "wiper", "seal", "gasket", "suspension", "wishbone", "strut", "frame"}) ||
      contains_any(p, {"underbody", "undercarriage", "wheelwell", "wheel_well", "fender_inner", "inner_fender",
                       "chassis", "floor", "intake", "radiator", "mudguard", "mud_guard", "enginebay", "engine_bay"})) {
    out.klass = kMatClassInterior;
    out.flags = kCarFlagNoSlot0;
    out.submat = 0u;
    return out;
  }
  if (contains_any(m, {"interior", "cockpit", "seat", "dash", "steer", "carpet", "leather"}) ||
      contains_any(p, {"interior", "cockpit", "steer"})) {
    out.klass = kMatClassInterior;
    out.tex_slot = has_interior_tex ? 2u : 0u;
    if (!has_interior_tex) out.flags = kCarFlagNoSlot0;
    return out;
  }
  out.klass = kMatClassOpaque;
  return out;
}

bool is_steering_wheel_part(std::string_view part_name) {
  const std::string n = lower_ascii(part_name);
  return (n.find("steer") != std::string::npos && n.find("wheel") != std::string::npos) ||
         n.find("steeringwheel") != std::string::npos;
}

bool is_active_wing_part(std::string_view part_name) {
  const std::string n = lower_ascii(part_name);
  return n.find("wing") != std::string::npos || n.find("spoiler") != std::string::npos;
}

bool is_rear_side_door_part(const std::string& n) {
  return n.find("door_rl") != std::string::npos || n.find("doorrl") != std::string::npos ||
         n.find("door_rr") != std::string::npos || n.find("doorrr") != std::string::npos ||
         n.find("rearleft") != std::string::npos || n.find("rear_left") != std::string::npos ||
         n.find("rearright") != std::string::npos || n.find("rear_right") != std::string::npos ||
         n.find("door_rear") != std::string::npos || n.find("reardoor") != std::string::npos;
}

bool is_hood_part(std::string_view part_name) {
  const std::string n = lower_ascii(part_name);
  return n.find("hood") != std::string::npos || n.find("bonnet") != std::string::npos ||
         n.find("enginecover") != std::string::npos || n.find("engine_cover") != std::string::npos;
}

bool is_left_door_part(std::string_view part_name) {
  const std::string n = lower_ascii(part_name);
  if (is_rear_side_door_part(n)) return false;
  return n.find("door_l") != std::string::npos || n.find("doorl") != std::string::npos ||
         n.find("ldoor") != std::string::npos || n.find("left_door") != std::string::npos ||
         n.find("leftdoor") != std::string::npos || n.find("door_fl") != std::string::npos ||
         n.find("doorfl") != std::string::npos || n.find("frontleftdoor") != std::string::npos ||
         n.find("front_left_door") != std::string::npos;
}

bool is_right_door_part(std::string_view part_name) {
  const std::string n = lower_ascii(part_name);
  if (is_rear_side_door_part(n)) return false;
  return n.find("door_r") != std::string::npos || n.find("doorr") != std::string::npos ||
         n.find("rdoor") != std::string::npos || n.find("right_door") != std::string::npos ||
         n.find("rightdoor") != std::string::npos || n.find("door_fr") != std::string::npos ||
         n.find("doorfr") != std::string::npos || n.find("frontrightdoor") != std::string::npos ||
         n.find("front_right_door") != std::string::npos;
}

bool is_trunk_part(std::string_view part_name) {
  const std::string n = lower_ascii(part_name);
  if (n.find("shift") != std::string::npos || n.find("gear") != std::string::npos) return false;
  return n.find("trunk") != std::string::npos || n.find("boot") != std::string::npos ||
         n.find("rearhatch") != std::string::npos || n.find("rear_hatch") != std::string::npos ||
         n.find("hatch") != std::string::npos || n.find("decklid") != std::string::npos ||
         n.find("deck_lid") != std::string::npos || n.find("tailgate") != std::string::npos;
}

float hash2d(int x, int y) {
  uint32_t n = uint32_t(x * 374761393 + y * 668265263);
  n = (n ^ (n >> 13u)) * 1274126177u;
  return float((n ^ (n >> 16u)) & 0xFFFFu) / 65535.0f;
}

fh1::RgbaImage make_mg_skid_texture(uint32_t sz, bool is_rut) {
  fh1::RgbaImage img;
  img.width = sz;
  img.height = sz;
  img.rgba.assign(size_t(sz) * sz * 4u, 0);
  for (uint32_t y = 0; y < sz; ++y) {
    const float v = float(y) / float(sz);
    for (uint32_t x = 0; x < sz; ++x) {
      const float u = float(x) / float(sz);
      const float edge = std::sin(std::clamp(u, 0.0f, 1.0f) * kPi);
      const float n = hash2d(int(x / 2), int(y / 2)) * 0.35f + hash2d(int(x), int(y)) * 0.15f;
      uint8_t* o = img.rgba.data() + (size_t(y) * sz + x) * 4u;
      if (!is_rut) {
        const float ribs = 0.65f + 0.35f * std::pow(std::fabs(std::sin(u * 4.0f * kPi)), 0.45f);
        const float streak = 0.85f + 0.15f * std::sin(v * 12.566f + u * 25.0f);
        const float a = std::clamp(std::pow(edge, 0.45f) * ribs * streak * (0.85f + 0.2f * n), 0.0f, 1.0f);
        o[0] = 24;
        o[1] = 24;
        o[2] = 26;
        o[3] = uint8_t(a * 235.0f);
      } else {
        const float ridge = std::exp(-std::pow((std::fabs(u - 0.5f) - 0.38f) / 0.12f, 2.0f));
        const float shade = std::clamp(0.62f + 0.32f * ridge + 0.12f * n, 0.0f, 1.0f);
        const float a = std::clamp(std::pow(edge, 0.55f) * (0.78f + 0.22f * ridge), 0.0f, 1.0f);
        o[0] = uint8_t(shade * 220.0f);
        o[1] = uint8_t(shade * 198.0f);
        o[2] = uint8_t(shade * 168.0f);
        o[3] = uint8_t(a * 220.0f);
      }
    }
  }
  return img;
}

fh1::RgbaImage make_mg_particle_atlas(uint32_t sz) {
  fh1::RgbaImage img;
  img.width = sz;
  img.height = sz;
  img.rgba.assign(size_t(sz) * sz * 4u, 0);
  for (uint32_t y = 0; y < sz; ++y) {
    const float ny = (float(y) + 0.5f) / float(sz) * 2.0f - 1.0f;
    for (uint32_t x = 0; x < sz; ++x) {
      const float nx = (float(x) + 0.5f) / float(sz) * 2.0f - 1.0f;
      const float r = std::sqrt(nx * nx + ny * ny);
      const float ang = std::atan2(ny, nx);
      const float billow = 0.88f + 0.12f * std::sin(ang * 5.0f + r * 3.0f) * std::cos(ang * 3.0f - r * 2.0f);
      const float a = std::clamp(1.0f - r / billow, 0.0f, 1.0f);
      const float soft = a * a * (3.0f - 2.0f * a);
      const uint8_t shade = uint8_t(std::clamp(soft * 255.0f, 0.0f, 255.0f));
      uint8_t* o = img.rgba.data() + (size_t(y) * sz + x) * 4u;
      o[0] = shade;
      o[1] = shade;
      o[2] = shade;
      o[3] = uint8_t(std::clamp(soft * 245.0f, 0.0f, 255.0f));
    }
  }
  return img;
}

fh1::RgbaImage make_mg_headlight_cookie(uint32_t sz) {
  fh1::RgbaImage img;
  img.width = sz;
  img.height = sz;
  img.rgba.assign(size_t(sz) * sz * 4u, 0);
  auto smoothstep = [](float e0, float e1, float x) {
    const float t = std::clamp((x - e0) / std::max(e1 - e0, 1e-6f), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
  };
  for (uint32_t y = 0; y < sz; ++y) {
    const float v = (float(y) + 0.5f) / float(sz);
    for (uint32_t x = 0; x < sz; ++x) {
      const float u = (float(x) + 0.5f) / float(sz);
      // Soft radial low-beam pattern: wide horizontal throw, focused road hot-spot, smooth top cutoff,
      // and zero-clamped perimeter so REPEAT/CLAMP never shows box edges.
      const float nx = (u - 0.5f) * 2.0f;
      const float ny = (v - 0.54f) * 2.0f;
      const float r_wide = std::sqrt((nx * 0.96f) * (nx * 0.96f) + (ny * 1.18f) * (ny * 1.18f));
      const float r_core = std::sqrt((nx * 1.75f) * (nx * 1.75f) + ((v - 0.52f) * 2.45f) * ((v - 0.52f) * 2.45f));
      const float wide = std::exp(-r_wide * r_wide * 2.35f);
      const float core = std::exp(-r_core * r_core * 2.85f);
      // Subtle asymmetric right-side kerb kick-up in the low-beam top cutoff.
      const float cutoff_v = 0.34f - 0.055f * smoothstep(0.48f, 0.78f, u);
      const float top_cut = smoothstep(cutoff_v - 0.14f, cutoff_v + 0.14f, v);
      const float border = smoothstep(0.04f, 0.16f, u) * (1.0f - smoothstep(0.84f, 0.96f, u)) *
                           smoothstep(0.04f, 0.16f, v) * (1.0f - smoothstep(0.84f, 0.96f, v));
      const float intensity = std::clamp((0.62f * wide + 0.58f * core) * top_cut * border, 0.0f, 1.0f);
      const uint8_t b = uint8_t(std::clamp(intensity * 255.0f + 0.5f, 0.0f, 255.0f));
      uint8_t* o = img.rgba.data() + (size_t(y) * sz + x) * 4u;
      o[0] = b;
      o[1] = b;
      o[2] = b;
      o[3] = b;
    }
  }
  return img;
}

void build_festival_banner_mesh(bool cyan_style, std::vector<Vertex>& verts, std::vector<uint32_t>& indices,
                                std::vector<fh1::RgbaImage>& levels) {
  verts.clear();
  indices.clear();
  levels.clear();
  auto push_box = [&](float x0, float y0, float z0, float x1, float y1, float z1) {
    const uint32_t base = uint32_t(verts.size());
    auto quad = [&](std::array<float, 3> a, std::array<float, 3> b, std::array<float, 3> c, std::array<float, 3> d,
                    std::array<float, 3> n) {
      const uint32_t i0 = uint32_t(verts.size());
      verts.push_back(Vertex{{a[0], a[1], a[2]}, {n[0], n[1], n[2]}, {0.0f, 1.0f}, 1.0f, float(MaterialKind::kTextured)});
      verts.push_back(Vertex{{b[0], b[1], b[2]}, {n[0], n[1], n[2]}, {1.0f, 1.0f}, 1.0f, float(MaterialKind::kTextured)});
      verts.push_back(Vertex{{c[0], c[1], c[2]}, {n[0], n[1], n[2]}, {1.0f, 0.0f}, 1.0f, float(MaterialKind::kTextured)});
      verts.push_back(Vertex{{d[0], d[1], d[2]}, {n[0], n[1], n[2]}, {0.0f, 0.0f}, 1.0f, float(MaterialKind::kTextured)});
      indices.insert(indices.end(), {i0, i0 + 1, i0 + 2, i0, i0 + 2, i0 + 3});
    };
    (void)base;
    quad({x0, y0, z1}, {x1, y0, z1}, {x1, y1, z1}, {x0, y1, z1}, {0, 0, 1});
    quad({x1, y0, z0}, {x0, y0, z0}, {x0, y1, z0}, {x1, y1, z0}, {0, 0, -1});
    quad({x0, y0, z0}, {x0, y0, z1}, {x0, y1, z1}, {x0, y1, z0}, {-1, 0, 0});
    quad({x1, y0, z1}, {x1, y0, z0}, {x1, y1, z0}, {x1, y1, z1}, {1, 0, 0});
  };
  // Tall festival mast + vibrant vertical sail flag (0..4.5 m tall).
  push_box(-0.05f, 0.0f, -0.05f, 0.05f, 4.6f, 0.05f);
  push_box(0.05f, 1.15f, -0.02f, 1.20f, 4.45f, 0.02f);

  fh1::RgbaImage img;
  img.width = 64;
  img.height = 128;
  img.rgba.resize(64u * 128u * 4u, 255);
  for (uint32_t y = 0; y < 128; ++y) {
    const float v = float(y) / 127.0f;
    for (uint32_t x = 0; x < 64; ++x) {
      const float u = float(x) / 63.0f;
      uint8_t r = cyan_style ? uint8_t(28 + 30 * v) : uint8_t(244);
      uint8_t g = cyan_style ? uint8_t(178 + 40 * (1.0f - v)) : uint8_t(116 + 72 * (1.0f - v));
      uint8_t b = cyan_style ? uint8_t(236) : uint8_t(24 + 28 * v);
      // Crisp diagonal Horizon festival stripe across the banner.
      const float diag = std::fabs((u * 0.7f + v) - 0.85f);
      if (diag < 0.08f) {
        r = 250; g = 252; b = 255;
      } else if (x < 6 || y < 8 || y > 120) {
        r = 26; g = 30; b = 38;
      }
      const size_t o = (size_t(y) * 64u + x) * 4u;
      img.rgba[o + 0] = r; img.rgba[o + 1] = g; img.rgba[o + 2] = b; img.rgba[o + 3] = 255;
    }
  }
  levels.push_back(std::move(img));
}

void build_showcase_rival_mesh(std::vector<Vertex>& verts, std::vector<uint32_t>& indices,
                               std::vector<fh1::RgbaImage>& levels) {
  verts.clear();
  indices.clear();
  levels.clear();

  // Texture atlas (128x64):
  //   u in [0.00, 0.50]: Tricolore navy/white/green/red jet fuselage & wings
  //   u in [0.50, 0.66]: Green smoke ribbon
  //   u in [0.66, 0.83]: White smoke ribbon
  //   u in [0.83, 1.00]: Red smoke ribbon
  auto push_tri = [&](std::array<float, 3> a, std::array<float, 3> b, std::array<float, 3> c, float u0, float u1) {
    const float ux = b[0] - a[0], uy = b[1] - a[1], uz = b[2] - a[2];
    const float vx = c[0] - a[0], vy = c[1] - a[1], vz = c[2] - a[2];
    float nx = uy * vz - uz * vy;
    float ny = uz * vx - ux * vz;
    float nz = ux * vy - uy * vx;
    const float len = std::sqrt(nx * nx + ny * ny + nz * nz);
    if (len > 1e-6f) {
      nx /= len;
      ny /= len;
      nz /= len;
    } else {
      nx = 0.0f;
      ny = 1.0f;
      nz = 0.0f;
    }
    const uint32_t i0 = uint32_t(verts.size());
    verts.push_back(Vertex{{a[0], a[1], a[2]}, {nx, ny, nz}, {u0, 0.5f}, 1.0f, float(MaterialKind::kTextured)});
    verts.push_back(Vertex{{b[0], b[1], b[2]}, {nx, ny, nz}, {u1, 0.8f}, 1.0f, float(MaterialKind::kTextured)});
    verts.push_back(Vertex{{c[0], c[1], c[2]}, {nx, ny, nz}, {u1, 0.2f}, 1.0f, float(MaterialKind::kTextured)});
    indices.insert(indices.end(), {i0, i0 + 1, i0 + 2});
  };
  auto push_quad = [&](std::array<float, 3> a, std::array<float, 3> b, std::array<float, 3> c, std::array<float, 3> d,
                       float u0, float u1) {
    push_tri(a, b, c, u0, u1);
    push_tri(a, c, d, u0, u1);
  };

  auto add_jet = [&](float ox, float oy, float oz, float smoke_u0, float smoke_u1) {
    auto pt = [&](float x, float y, float z) -> std::array<float, 3> { return {ox + x, oy + y, oz + z}; };
    // Pointed fuselage (tapered nose pyramid + mid-body + tail cone).
    const auto nose = pt(0.0f, 0.0f, 5.4f);
    const auto f_tl = pt(-0.48f, 0.38f, 1.4f), f_tr = pt(0.48f, 0.38f, 1.4f);
    const auto f_bl = pt(-0.48f, -0.32f, 1.4f), f_br = pt(0.48f, -0.32f, 1.4f);
    const auto r_tl = pt(-0.42f, 0.34f, -4.4f), r_tr = pt(0.42f, 0.34f, -4.4f);
    const auto r_bl = pt(-0.42f, -0.28f, -4.4f), r_br = pt(0.42f, -0.28f, -4.4f);
    push_tri(nose, f_tr, f_tl, 0.05f, 0.45f);
    push_tri(nose, f_br, f_tr, 0.05f, 0.45f);
    push_tri(nose, f_bl, f_br, 0.05f, 0.45f);
    push_tri(nose, f_tl, f_bl, 0.05f, 0.45f);
    push_quad(f_tl, f_tr, r_tr, r_tl, 0.05f, 0.45f);
    push_quad(f_bl, r_bl, r_br, f_br, 0.05f, 0.45f);
    push_quad(f_tr, f_br, r_br, r_tr, 0.05f, 0.45f);
    push_quad(f_bl, f_tl, r_tl, r_bl, 0.05f, 0.45f);
    push_quad(r_tl, r_tr, r_br, r_bl, 0.05f, 0.45f);

    // Swept-back delta main wings (top & bottom faces).
    const auto wl_f = pt(-0.46f, 0.02f, 1.2f), wl_b = pt(-0.44f, 0.02f, -2.0f), wl_tip = pt(-5.20f, -0.06f, -2.6f);
    const auto wr_f = pt(0.46f, 0.02f, 1.2f), wr_b = pt(0.44f, 0.02f, -2.0f), wr_tip = pt(5.20f, -0.06f, -2.6f);
    push_tri(wl_f, wl_b, wl_tip, 0.05f, 0.45f);
    push_tri(wl_f, wl_tip, wl_b, 0.05f, 0.45f);
    push_tri(wr_f, wr_tip, wr_b, 0.05f, 0.45f);
    push_tri(wr_f, wr_b, wr_tip, 0.05f, 0.45f);

    // Swept horizontal stabilizers.
    const auto hl_f = pt(-0.36f, 0.08f, -3.1f), hl_b = pt(-0.36f, 0.08f, -4.4f), hl_tip = pt(-2.25f, 0.14f, -4.8f);
    const auto hr_f = pt(0.36f, 0.08f, -3.1f), hr_b = pt(0.36f, 0.08f, -4.4f), hr_tip = pt(2.25f, 0.14f, -4.8f);
    push_tri(hl_f, hl_b, hl_tip, 0.05f, 0.45f);
    push_tri(hl_f, hl_tip, hl_b, 0.05f, 0.45f);
    push_tri(hr_f, hr_tip, hr_b, 0.05f, 0.45f);
    push_tri(hr_f, hr_b, hr_tip, 0.05f, 0.45f);

    // Swept vertical tail fin.
    const auto tf_f = pt(0.0f, 0.34f, -2.3f), tf_b = pt(0.0f, 0.34f, -4.4f), tf_top = pt(0.0f, 2.25f, -4.6f);
    push_tri(tf_f, tf_top, tf_b, 0.05f, 0.45f);
    push_tri(tf_f, tf_b, tf_top, 0.05f, 0.45f);

    // Vivid Tricolori aerobatic smoke ribbon streaming behind each jet (crossed horizontal + vertical plumes).
    const auto s0l = pt(-0.32f, 0.0f, -4.6f), s0r = pt(0.32f, 0.0f, -4.6f);
    const auto s1l = pt(-1.15f, 0.0f, -28.0f), s1r = pt(1.15f, 0.0f, -28.0f);
    push_quad(s0l, s0r, s1r, s1l, smoke_u0, smoke_u1);
    push_quad(s0r, s0l, s1l, s1r, smoke_u0, smoke_u1);
    const auto v0b = pt(0.0f, -0.28f, -4.6f), v0t = pt(0.0f, 0.28f, -4.6f);
    const auto v1b = pt(0.0f, -0.95f, -28.0f), v1t = pt(0.0f, 0.95f, -28.0f);
    push_quad(v0b, v0t, v1t, v1b, smoke_u0, smoke_u1);
    push_quad(v0t, v0b, v1b, v1t, smoke_u0, smoke_u1);
  };

  // Classic 3-jet Frecce Tricolori V-formation (Green left wingman, White leader, Red right wingman).
  add_jet(0.0f, 0.6f, 0.0f, 0.69f, 0.80f);      // Center leader — bright white smoke
  add_jet(-8.2f, -0.5f, -5.8f, 0.53f, 0.64f);   // Left wingman — vivid Italian green smoke
  add_jet(8.2f, -0.5f, -5.8f, 0.86f, 0.97f);    // Right wingman — vivid Italian red smoke

  fh1::RgbaImage img;
  img.width = 128;
  img.height = 64;
  img.rgba.resize(128u * 64u * 4u, 255);
  for (uint32_t y = 0; y < 64; ++y) {
    for (uint32_t x = 0; x < 128; ++x) {
      uint8_t r = 24, g = 46, b = 104;
      if (x < 64) {
        // Tricolore aerobatic jet fuselage livery (deep navy, crisp white, Italian red/green bands).
        if (y > 26 && y < 34) { r = 244; g = 246; b = 250; }
        else if (y >= 34 && y < 40) { r = 220; g = 36; b = 36; }
        else if (y >= 20 && y <= 26) { r = 28; g = 172; b = 78; }
      } else if (x < 85) {
        r = 34; g = 196; b = 92;   // Green smoke plume
      } else if (x < 107) {
        r = 246; g = 248; b = 252; // White smoke plume
      } else {
        r = 232; g = 44; b = 46;   // Red smoke plume
      }
      const size_t o = (size_t(y) * 128u + x) * 4u;
      img.rgba[o + 0] = r; img.rgba[o + 1] = g; img.rgba[o + 2] = b; img.rgba[o + 3] = 255;
    }
  }
  levels.push_back(std::move(img));
}

void build_bonus_board_mesh(bool is_fast_travel, std::vector<Vertex>& verts, std::vector<uint32_t>& indices,
                            std::vector<fh1::RgbaImage>& levels) {
  verts.clear();
  indices.clear();
  auto add_box = [&](float x0, float y0, float z0, float x1, float y1, float z1, float u0, float v0, float u1, float v1,
                     float occ, MaterialKind kind) {
    auto quad = [&](V3 a, V3 b, V3 c, V3 d, V3 n) {
      const uint32_t base = uint32_t(verts.size());
      verts.push_back(Vertex{{a.x, a.y, a.z}, {n.x, n.y, n.z}, {u0, v1}, occ, float(kind)});
      verts.push_back(Vertex{{b.x, b.y, b.z}, {n.x, n.y, n.z}, {u1, v1}, occ, float(kind)});
      verts.push_back(Vertex{{c.x, c.y, c.z}, {n.x, n.y, n.z}, {u1, v0}, occ, float(kind)});
      verts.push_back(Vertex{{d.x, d.y, d.z}, {n.x, n.y, n.z}, {u0, v0}, occ, float(kind)});
      indices.insert(indices.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
    };
    quad({x0, y0, z1}, {x1, y0, z1}, {x1, y1, z1}, {x0, y1, z1}, {0, 0, 1});
    quad({x1, y0, z0}, {x0, y0, z0}, {x0, y1, z0}, {x1, y1, z0}, {0, 0, -1});
    quad({x0, y0, z0}, {x0, y0, z1}, {x0, y1, z1}, {x0, y1, z0}, {-1, 0, 0});
    quad({x1, y0, z1}, {x1, y0, z0}, {x1, y1, z0}, {x1, y1, z1}, {1, 0, 0});
    quad({x0, y1, z1}, {x1, y1, z1}, {x1, y1, z0}, {x0, y1, z0}, {0, 1, 0});
    quad({x0, y0, z0}, {x1, y0, z0}, {x1, y0, z1}, {x0, y0, z1}, {0, -1, 0});
  };
  auto add_face_quad = [&](V3 a, V3 b, V3 c, V3 d, V3 n, float u0, float v0, float u1, float v1, float occ,
                           MaterialKind kind) {
    const uint32_t base = uint32_t(verts.size());
    verts.push_back(Vertex{{a.x, a.y, a.z}, {n.x, n.y, n.z}, {u0, v1}, occ, float(kind)});
    verts.push_back(Vertex{{b.x, b.y, b.z}, {n.x, n.y, n.z}, {u1, v1}, occ, float(kind)});
    verts.push_back(Vertex{{c.x, c.y, c.z}, {n.x, n.y, n.z}, {u1, v0}, occ, float(kind)});
    verts.push_back(Vertex{{d.x, d.y, d.z}, {n.x, n.y, n.z}, {u0, v0}, occ, float(kind)});
    indices.insert(indices.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
  };

  // Atlas layout (128x128):
  //   u in [0.00, 0.16]: dark brushed metallic frame & slim steel legs (alpha = 255 -> metallic specular)
  //   u in [0.17, 0.24]: glowing border accent trim (alpha = 0 -> driven by pc.paint.rgb)
  //   u in [0.26, 0.99]: high-contrast FH2 XP (purple) or Fast Travel (orange-gold) signboard face
  // Dual slim steel ground footings + vertical legs cleanly seated at y = 0.
  add_box(-0.74f, 0.00f, -0.11f, -0.56f, 0.04f, 0.11f, 0.02f, 0.05f, 0.14f, 0.95f, 0.80f, MaterialKind::kPaint);
  add_box(0.56f, 0.00f, -0.11f, 0.74f, 0.04f, 0.11f, 0.02f, 0.05f, 0.14f, 0.95f, 0.80f, MaterialKind::kPaint);
  add_box(-0.68f, 0.04f, -0.028f, -0.62f, 1.56f, 0.028f, 0.02f, 0.05f, 0.14f, 0.95f, 0.92f, MaterialKind::kPaint);
  add_box(0.62f, 0.04f, -0.028f, 0.68f, 1.56f, 0.028f, 0.02f, 0.05f, 0.14f, 0.95f, 0.92f, MaterialKind::kPaint);

  // Slim metallic perimeter frame (top/bottom/left/right rails).
  add_box(-0.96f, 1.50f, -0.045f, 0.96f, 1.57f, 0.045f, 0.02f, 0.05f, 0.14f, 0.95f, 0.98f, MaterialKind::kPaint);
  add_box(-0.96f, 0.43f, -0.045f, 0.96f, 0.50f, 0.045f, 0.02f, 0.05f, 0.14f, 0.95f, 0.88f, MaterialKind::kPaint);
  add_box(-0.96f, 0.50f, -0.045f, -0.89f, 1.50f, 0.045f, 0.02f, 0.05f, 0.14f, 0.95f, 0.94f, MaterialKind::kPaint);
  add_box(0.89f, 0.50f, -0.045f, 0.96f, 1.50f, 0.045f, 0.02f, 0.05f, 0.14f, 0.95f, 0.94f, MaterialKind::kPaint);

  // Inner backing core panel.
  add_box(-0.89f, 0.50f, -0.026f, 0.89f, 1.50f, 0.026f, 0.02f, 0.05f, 0.14f, 0.95f, 0.95f, MaterialKind::kPaint);

  // Crisp glowing border accent rails on both front (+Z) and rear (-Z) faces.
  for (float s : {1.0f, -1.0f}) {
    const float z0 = s > 0.0f ? 0.026f : -0.049f;
    const float z1 = s > 0.0f ? 0.049f : -0.026f;
    add_box(-0.90f, 1.47f, z0, 0.90f, 1.505f, z1, 0.185f, 0.1f, 0.225f, 0.9f, 1.0f, MaterialKind::kPaint);
    add_box(-0.90f, 0.495f, z0, 0.90f, 0.53f, z1, 0.185f, 0.1f, 0.225f, 0.9f, 1.0f, MaterialKind::kPaint);
    add_box(-0.90f, 0.53f, z0, -0.865f, 1.47f, z1, 0.185f, 0.1f, 0.225f, 0.9f, 1.0f, MaterialKind::kPaint);
    add_box(0.865f, 0.53f, z0, 0.90f, 1.47f, z1, 0.185f, 0.1f, 0.225f, 0.9f, 1.0f, MaterialKind::kPaint);
  }

  // Front (+Z) and Back (-Z) signboard faces.
  add_face_quad({-0.87f, 0.52f, 0.034f}, {0.87f, 0.52f, 0.034f}, {0.87f, 1.48f, 0.034f}, {-0.87f, 1.48f, 0.034f},
                {0.0f, 0.0f, 1.0f}, 0.27f, 0.02f, 0.98f, 0.98f, 1.0f, MaterialKind::kTextured);
  add_face_quad({0.87f, 0.52f, -0.034f}, {-0.87f, 0.52f, -0.034f}, {-0.87f, 1.48f, -0.034f}, {0.87f, 1.48f, -0.034f},
                {0.0f, 0.0f, -1.0f}, 0.27f, 0.02f, 0.98f, 0.98f, 1.0f, MaterialKind::kTextured);

  fh1::RgbaImage img;
  img.width = 128;
  img.height = 128;
  img.rgba.assign(128u * 128u * 4u, 255);
  auto seg_dist = [](float px, float py, float ax, float ay, float bx, float by) -> float {
    const float vx = bx - ax, vy = by - ay;
    const float wx = px - ax, wy = py - ay;
    const float len2 = vx * vx + vy * vy;
    const float t = len2 > 1e-6f ? std::clamp((wx * vx + wy * vy) / len2, 0.0f, 1.0f) : 0.0f;
    const float dx = px - (ax + vx * t);
    const float dy = py - (ay + vy * t);
    return std::sqrt(dx * dx + dy * dy);
  };
  for (uint32_t y = 0; y < 128; ++y) {
    const float v = float(y) / 127.0f;
    for (uint32_t x = 0; x < 128; ++x) {
      uint8_t* p = img.rgba.data() + (size_t(y) * 128u + x) * 4u;
      if (x < 21) {
        // Dark brushed gunmetal frame & legs.
        const float grain = (hash2d(int(x), int(y / 2)) - 0.5f) * 14.0f;
        p[0] = uint8_t(std::clamp(44.0f + grain, 20.0f, 80.0f));
        p[1] = uint8_t(std::clamp(48.0f + grain, 22.0f, 84.0f));
        p[2] = uint8_t(std::clamp(56.0f + grain, 28.0f, 94.0f));
        p[3] = 255;
      } else if (x < 32) {
        // Glowing border accent strip (alpha=0 -> car.frag uses pc.paint.rgb).
        p[0] = 255;
        p[1] = 255;
        p[2] = 255;
        p[3] = 0;
      } else {
        // Signboard local coordinates sx, sy in [0..1].
        const float sx = float(x - 32) / 95.0f;
        const float sy = v;
        const bool inner_border = (sx < 0.045f || sx > 0.955f || sy < 0.06f || sy > 0.94f);
        const float diag = std::fabs((sx * 0.65f + sy) - 1.15f);
        const bool stripe = (diag < 0.075f) || (std::fabs((sx * 0.65f + sy) - 0.48f) < 0.045f);

        float r = 0.0f, g = 0.0f, b = 0.0f;
        if (is_fast_travel) {
          // Horizon Fast Travel orange-gold signboard gradient.
          r = 228.0f + 26.0f * (1.0f - sy);
          g = 112.0f + 78.0f * (1.0f - sy);
          b = 14.0f + 26.0f * (1.0f - sy);
        } else {
          // Horizon XP rich royal-purple signboard gradient.
          r = 116.0f + 64.0f * (1.0f - sy);
          g = 24.0f + 26.0f * (1.0f - sy);
          b = 178.0f + 46.0f * (1.0f - sy);
        }
        if (stripe) {
          r = std::min(255.0f, r * 1.16f + 18.0f);
          g = std::min(255.0f, g * 1.16f + 16.0f);
          b = std::min(255.0f, b * 1.16f + 14.0f);
        }

        // Bold crisp center emblem: lightning bolt (Fast Travel) or geometric "XP" monogram.
        bool emblem = false;
        if (is_fast_travel) {
          const float d1 = seg_dist(sx, sy, 0.56f, 0.16f, 0.37f, 0.52f);
          const float d2 = seg_dist(sx, sy, 0.37f, 0.52f, 0.54f, 0.52f);
          const float d3 = seg_dist(sx, sy, 0.54f, 0.52f, 0.42f, 0.84f);
          const float d4 = seg_dist(sx, sy, 0.42f, 0.84f, 0.64f, 0.46f);
          const float d5 = seg_dist(sx, sy, 0.64f, 0.46f, 0.48f, 0.46f);
          emblem = std::min({d1, d2, d3, d4, d5}) < 0.052f;
        } else {
          // Left 'X' + Right 'P'
          const float dx1 = seg_dist(sx, sy, 0.25f, 0.26f, 0.47f, 0.74f);
          const float dx2 = seg_dist(sx, sy, 0.47f, 0.26f, 0.25f, 0.74f);
          const float dp1 = seg_dist(sx, sy, 0.56f, 0.26f, 0.56f, 0.74f);
          const float dp2 = seg_dist(sx, sy, 0.56f, 0.26f, 0.73f, 0.26f);
          const float dp3 = seg_dist(sx, sy, 0.73f, 0.26f, 0.73f, 0.50f);
          const float dp4 = seg_dist(sx, sy, 0.56f, 0.50f, 0.73f, 0.50f);
          emblem = std::min({dx1, dx2, dp1, dp2, dp3, dp4}) < 0.044f;
        }
        if (inner_border || emblem) {
          r = is_fast_travel ? 255.0f : 250.0f;
          g = is_fast_travel ? 248.0f : 244.0f;
          b = is_fast_travel ? 228.0f : 255.0f;
        }
        p[0] = uint8_t(std::clamp(r, 0.0f, 255.0f));
        p[1] = uint8_t(std::clamp(g, 0.0f, 255.0f));
        p[2] = uint8_t(std::clamp(b, 0.0f, 255.0f));
        p[3] = 255;
      }
    }
  }
  levels = {std::move(img)};
}

void build_speed_trap_mesh(std::vector<Vertex>& verts, std::vector<uint32_t>& indices,
                           std::vector<fh1::RgbaImage>& levels) {
  verts.clear();
  indices.clear();
  levels.clear();

  auto add_box = [&](float x0, float y0, float z0, float x1, float y1, float z1, float u0, float u1, float occ,
                     MaterialKind kind) {
    auto quad = [&](V3 a, V3 b, V3 c, V3 d, V3 n) {
      const uint32_t base = uint32_t(verts.size());
      verts.push_back(Vertex{{a.x, a.y, a.z}, {n.x, n.y, n.z}, {u0, 0.92f}, occ, float(kind)});
      verts.push_back(Vertex{{b.x, b.y, b.z}, {n.x, n.y, n.z}, {u1, 0.92f}, occ, float(kind)});
      verts.push_back(Vertex{{c.x, c.y, c.z}, {n.x, n.y, n.z}, {u1, 0.08f}, occ, float(kind)});
      verts.push_back(Vertex{{d.x, d.y, d.z}, {n.x, n.y, n.z}, {u0, 0.08f}, occ, float(kind)});
      indices.insert(indices.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
    };
    quad({x0, y0, z1}, {x1, y0, z1}, {x1, y1, z1}, {x0, y1, z1}, {0, 0, 1});
    quad({x1, y0, z0}, {x0, y0, z0}, {x0, y1, z0}, {x1, y1, z0}, {0, 0, -1});
    quad({x0, y0, z0}, {x0, y0, z1}, {x0, y1, z1}, {x0, y1, z0}, {-1, 0, 0});
    quad({x1, y0, z1}, {x1, y0, z0}, {x1, y1, z0}, {x1, y1, z1}, {1, 0, 0});
    quad({x0, y1, z1}, {x1, y1, z1}, {x1, y1, z0}, {x0, y1, z0}, {0, 1, 0});
    quad({x0, y0, z0}, {x1, y0, z0}, {x1, y0, z1}, {x0, y0, z1}, {0, -1, 0});
  };
  auto add_cyl = [&](float cx, float cz, float y0, float y1, float rad, int segs, float u0, float u1, float occ,
                     MaterialKind kind) {
    for (int i = 0; i < segs; ++i) {
      const float a0 = float(i) / float(segs) * 2.0f * kPi;
      const float a1 = float(i + 1) / float(segs) * 2.0f * kPi;
      const float c0 = std::cos(a0), s0 = std::sin(a0);
      const float c1 = std::cos(a1), s1 = std::sin(a1);
      const uint32_t base = uint32_t(verts.size());
      verts.push_back(Vertex{{cx + rad * c0, y0, cz + rad * s0}, {c0, 0.0f, s0}, {u0, 0.9f}, occ, float(kind)});
      verts.push_back(Vertex{{cx + rad * c1, y0, cz + rad * s1}, {c1, 0.0f, s1}, {u1, 0.9f}, occ, float(kind)});
      verts.push_back(Vertex{{cx + rad * c1, y1, cz + rad * s1}, {c1, 0.0f, s1}, {u1, 0.1f}, occ, float(kind)});
      verts.push_back(Vertex{{cx + rad * c0, y1, cz + rad * s0}, {c0, 0.0f, s0}, {u0, 0.1f}, occ, float(kind)});
      indices.insert(indices.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
    }
  };

  // Atlas regions (128x64):
  //   u in [0.02, 0.32]: dark brushed gunmetal structure (kPaint, alpha=255 -> crisp metallic highlight)
  //   u in [0.37, 0.52]: satin anodized aluminum trim/bezel (kPaint, alpha=255)
  //   u in [0.57, 0.75]: dark recessed optical radar lens glass (kGlass, shine=0.9)
  //   u in [0.81, 0.97]: glowing Horizon LED beacon strip (kPaint, alpha=0 -> pc.paint.rgb cyan or white-gold)

  // 1. Anchored steel base footings seated cleanly at y = 0.
  add_box(-0.36f, 0.00f, -0.14f, -0.12f, 0.07f, 0.14f, 0.03f, 0.31f, 0.75f, MaterialKind::kPaint);
  add_box(0.12f, 0.00f, -0.14f, 0.36f, 0.07f, 0.14f, 0.03f, 0.31f, 0.75f, MaterialKind::kPaint);
  add_box(-0.30f, 0.07f, -0.09f, -0.18f, 0.13f, 0.09f, 0.38f, 0.51f, 0.85f, MaterialKind::kPaint);
  add_box(0.18f, 0.07f, -0.09f, 0.30f, 0.13f, 0.09f, 0.38f, 0.51f, 0.85f, MaterialKind::kPaint);

  // 2. Slim dark gunmetal twin vertical cylindrical pylons (height 3.36m).
  add_cyl(-0.24f, 0.0f, 0.12f, 3.36f, 0.048f, 10, 0.03f, 0.31f, 0.92f, MaterialKind::kPaint);
  add_cyl(0.24f, 0.0f, 0.12f, 3.36f, 0.048f, 10, 0.03f, 0.31f, 0.92f, MaterialKind::kPaint);

  // 3. Structural cross-braces & compact roadside radar control cabinet.
  add_box(-0.22f, 0.54f, -0.095f, 0.22f, 1.08f, 0.095f, 0.03f, 0.31f, 0.86f, MaterialKind::kPaint);
  add_box(-0.18f, 0.62f, 0.095f, 0.18f, 1.00f, 0.108f, 0.38f, 0.51f, 0.90f, MaterialKind::kPaint);
  add_box(-0.24f, 1.65f, -0.025f, 0.24f, 1.71f, 0.025f, 0.38f, 0.51f, 0.92f, MaterialKind::kPaint);
  add_box(-0.24f, 2.48f, -0.025f, 0.24f, 2.54f, 0.025f, 0.38f, 0.51f, 0.94f, MaterialKind::kPaint);
  add_box(-0.24f, 3.10f, -0.028f, 0.24f, 3.16f, 0.028f, 0.38f, 0.51f, 0.96f, MaterialKind::kPaint);

  // 4. Sleek overhead gantry header beam (y = 3.28..3.52m, width 1.04m).
  add_box(-0.52f, 3.28f, -0.14f, 0.52f, 3.52f, 0.14f, 0.03f, 0.31f, 0.98f, MaterialKind::kPaint);
  add_box(-0.54f, 3.50f, -0.15f, 0.54f, 3.54f, 0.15f, 0.38f, 0.51f, 1.00f, MaterialKind::kPaint);

  // 5. Dual speed-radar camera housings on top (y = 3.54..3.82m) with overhanging weather visors & recessed optics.
  for (float cx : {-0.26f, 0.26f}) {
    // Main gunmetal camera body.
    add_box(cx - 0.135f, 3.54f, -0.16f, cx + 0.135f, 3.79f, 0.16f, 0.03f, 0.31f, 0.98f, MaterialKind::kPaint);
    // Forward & rear projecting weather visors/sun hoods.
    add_box(cx - 0.145f, 3.78f, -0.23f, cx + 0.145f, 3.825f, 0.24f, 0.03f, 0.31f, 1.00f, MaterialKind::kPaint);
    // Satin silver optical lens bezel & dark recessed optical glass (both +Z and -Z faces).
    for (float s : {1.0f, -1.0f}) {
      const float bz0 = s > 0.0f ? 0.158f : -0.182f;
      const float bz1 = s > 0.0f ? 0.182f : -0.158f;
      add_box(cx - 0.095f, 3.585f, bz0, cx + 0.095f, 3.755f, bz1, 0.38f, 0.51f, 0.96f, MaterialKind::kPaint);
      const float gz0 = s > 0.0f ? 0.175f : -0.190f;
      const float gz1 = s > 0.0f ? 0.190f : -0.175f;
      add_box(cx - 0.072f, 3.608f, gz0, cx + 0.072f, 3.732f, gz1, 0.59f, 0.74f, 1.00f, MaterialKind::kGlass);
    }
  }

  // 6. Glowing Horizon LED beacon strips: horizontal gantry light bars (front & rear) + twin post accent strips.
  add_box(-0.48f, 3.36f, 0.140f, 0.48f, 3.44f, 0.162f, 0.83f, 0.96f, 1.0f, MaterialKind::kPaint);
  add_box(-0.48f, 3.36f, -0.162f, 0.48f, 3.44f, -0.140f, 0.83f, 0.96f, 1.0f, MaterialKind::kPaint);
  add_box(-0.305f, 1.35f, -0.022f, -0.280f, 3.24f, 0.022f, 0.83f, 0.96f, 1.0f, MaterialKind::kPaint);
  add_box(0.280f, 1.35f, -0.022f, 0.305f, 3.24f, 0.022f, 0.83f, 0.96f, 1.0f, MaterialKind::kPaint);

  fh1::RgbaImage img;
  img.width = 128;
  img.height = 64;
  img.rgba.assign(128u * 64u * 4u, 255);
  for (uint32_t y = 0; y < 64; ++y) {
    for (uint32_t x = 0; x < 128; ++x) {
      uint8_t* p = img.rgba.data() + (size_t(y) * 128u + x) * 4u;
      if (x < 45) {
        // Dark brushed gunmetal steel.
        const float n = (hash2d(int(x), int(y / 2)) - 0.5f) * 12.0f;
        const bool seam = (y == 8 || y == 55);
        const float base = seam ? 28.0f : 44.0f + n;
        p[0] = uint8_t(std::clamp(base, 18.0f, 76.0f));
        p[1] = uint8_t(std::clamp(base + 4.0f, 22.0f, 82.0f));
        p[2] = uint8_t(std::clamp(base + 11.0f, 28.0f, 92.0f));
        p[3] = 255;
      } else if (x < 70) {
        // Anodized satin silver-aluminum trim & louver ribs.
        const float n = (hash2d(int(x / 2), int(y)) - 0.5f) * 10.0f;
        const float rib = ((y % 6) == 0) ? -18.0f : 0.0f;
        p[0] = uint8_t(std::clamp(146.0f + n + rib, 90.0f, 190.0f));
        p[1] = uint8_t(std::clamp(154.0f + n + rib, 96.0f, 198.0f));
        p[2] = uint8_t(std::clamp(166.0f + n + rib, 108.0f, 212.0f));
        p[3] = 255;
      } else if (x < 99) {
        // Dark recessed optical camera lens with subtle sapphire anti-reflective coating ring.
        const float lx = (float(x - 70) / 28.0f) * 2.0f - 1.0f;
        const float ly = (float(y) / 63.0f) * 2.0f - 1.0f;
        const float rr = std::sqrt(lx * lx + ly * ly);
        const float glint = std::exp(-((lx + 0.25f) * (lx + 0.25f) + (ly + 0.25f) * (ly + 0.25f)) * 9.0f);
        const float ring = (rr > 0.55f && rr < 0.78f) ? 1.0f : 0.0f;
        p[0] = uint8_t(std::clamp(12.0f + 22.0f * ring + 60.0f * glint, 0.0f, 255.0f));
        p[1] = uint8_t(std::clamp(22.0f + 46.0f * ring + 95.0f * glint, 0.0f, 255.0f));
        p[2] = uint8_t(std::clamp(38.0f + 78.0f * ring + 135.0f * glint, 0.0f, 255.0f));
        p[3] = 255;
      } else {
        // Glowing Horizon LED beacon strip (alpha=0 -> car.frag paints via pc.paint.rgb).
        p[0] = 255;
        p[1] = 255;
        p[2] = 255;
        p[3] = 0;
      }
    }
  }
  levels.push_back(std::move(img));
}

void build_checkpoint_pylon_mesh(std::vector<Vertex>& verts, std::vector<uint32_t>& indices,
                                 std::vector<fh1::RgbaImage>& levels) {
  verts.clear();
  indices.clear();
  levels.clear();

  // Oriented for the LEFT side of the road at x = 0 (road center lies toward +X, cars travel along +Z).
  // The right-side pylon reuses this exact mesh rotated by +pi around Y so both pylons lean inward symmetrically.
  auto add_quad = [&](V3 a, V3 b, V3 c, V3 d, V3 n, float u0, float v0, float u1, float v1, float occ,
                      MaterialKind kind) {
    const uint32_t base = uint32_t(verts.size());
    verts.push_back(Vertex{{a.x, a.y, a.z}, {n.x, n.y, n.z}, {u0, v1}, occ, float(kind)});
    verts.push_back(Vertex{{b.x, b.y, b.z}, {n.x, n.y, n.z}, {u1, v1}, occ, float(kind)});
    verts.push_back(Vertex{{c.x, c.y, c.z}, {n.x, n.y, n.z}, {u1, v0}, occ, float(kind)});
    verts.push_back(Vertex{{d.x, d.y, d.z}, {n.x, n.y, n.z}, {u0, v0}, occ, float(kind)});
    indices.insert(indices.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
  };
  auto add_skew_box = [&](float x0_b, float x1_b, float x0_t, float x1_t, float y0, float y1, float z0, float z1,
                          float u0, float v0, float u1, float v1, float occ, MaterialKind kind) {
    const V3 blf{x0_b, y0, z1}, brf{x1_b, y0, z1}, trf{x1_t, y1, z1}, tlf{x0_t, y1, z1};
    const V3 blb{x0_b, y0, z0}, brb{x1_b, y0, z0}, trb{x1_t, y1, z0}, tlb{x0_t, y1, z0};
    const V3 n_left = vnorm({-(y1 - y0), x0_t - x0_b, 0.0f});
    const V3 n_right = vnorm({y1 - y0, -(x1_t - x1_b), 0.0f});
    add_quad(blf, brf, trf, tlf, {0.0f, 0.0f, 1.0f}, u0, v0, u1, v1, occ, kind);
    add_quad(brb, blb, tlb, trb, {0.0f, 0.0f, -1.0f}, u0, v0, u1, v1, occ, kind);
    add_quad(blb, blf, tlf, tlb, n_left, u0, v0, u1, v1, occ, kind);
    add_quad(brf, brb, trb, trf, n_right, u0, v0, u1, v1, occ, kind);
    add_quad(tlf, trf, trb, tlb, {0.0f, 1.0f, 0.0f}, u0, v0, u1, v1, occ, kind);
    add_quad(blb, brb, brf, blf, {0.0f, -1.0f, 0.0f}, u0, v0, u1, v1, occ, kind);
  };

  // Atlas regions (128x128):
  //   u in [0.02, 0.24]: dark brushed gunmetal steel truss & base plinth (kPaint, alpha=255)
  //   u in [0.27, 0.36]: glowing solid accent_rgb LED strip & top beacon (kPaint, alpha=0 -> pc.paint.rgb)
  //   u in [0.40, 0.98]: angled Horizon Festival banner sail (kPaint: alpha=0 accent_rgb + white racing chevrons)

  // 1. Anchored gunmetal base plinth seated cleanly at y = 0.
  add_skew_box(-0.44f, 0.44f, -0.38f, 0.38f, 0.00f, 0.26f, -0.44f, 0.44f, 0.03f, 0.05f, 0.22f, 0.95f, 0.78f,
               MaterialKind::kPaint);
  add_skew_box(-0.34f, 0.34f, -0.32f, 0.32f, 0.26f, 0.42f, -0.32f, 0.32f, 0.03f, 0.05f, 0.22f, 0.95f, 0.88f,
               MaterialKind::kPaint);

  // 2. Twin angled gunmetal vertical truss columns leaning inward (+X) toward the race corridor (y = 0.42..6.15m).
  const float lean_top = 0.42f;
  add_skew_box(-0.26f, -0.14f, -0.26f + lean_top, -0.14f + lean_top, 0.42f, 6.15f, -0.20f, -0.08f, 0.03f, 0.05f,
               0.22f, 0.95f, 0.92f, MaterialKind::kPaint);
  add_skew_box(-0.26f, -0.14f, -0.26f + lean_top, -0.14f + lean_top, 0.42f, 6.15f, 0.08f, 0.20f, 0.03f, 0.05f,
               0.22f, 0.95f, 0.92f, MaterialKind::kPaint);
  add_skew_box(0.14f, 0.26f, 0.14f + lean_top, 0.26f + lean_top, 0.42f, 6.15f, -0.20f, -0.08f, 0.03f, 0.05f,
               0.22f, 0.95f, 0.94f, MaterialKind::kPaint);
  add_skew_box(0.14f, 0.26f, 0.14f + lean_top, 0.26f + lean_top, 0.42f, 6.15f, 0.08f, 0.20f, 0.03f, 0.05f,
               0.22f, 0.95f, 0.94f, MaterialKind::kPaint);

  // Horizontal truss rungs every ~1.1m up the tower.
  for (int r = 0; r < 5; ++r) {
    const float ry0 = 1.15f + float(r) * 1.12f;
    const float ry1 = ry0 + 0.09f;
    const float tx = lean_top * ((ry0 - 0.42f) / (6.15f - 0.42f));
    add_skew_box(-0.24f + tx, 0.24f + tx, -0.24f + tx, 0.24f + tx, ry0, ry1, -0.18f, 0.18f, 0.03f, 0.05f, 0.22f,
                 0.95f, 0.90f, MaterialKind::kPaint);
  }

  // 3. Bright luminous accent_rgb vertical LED edge strips & top cap beacon.
  add_skew_box(0.24f, 0.31f, 0.24f + lean_top, 0.31f + lean_top, 0.55f, 6.08f, -0.12f, 0.12f, 0.28f, 0.08f, 0.35f,
               0.92f, 1.0f, MaterialKind::kPaint);
  add_skew_box(-0.30f + lean_top, 0.36f + lean_top, -0.34f + lean_top, 0.40f + lean_top, 6.15f, 6.38f, -0.24f, 0.24f,
               0.28f, 0.08f, 0.35f, 0.92f, 1.0f, MaterialKind::kPaint);

  // 4. Tall angled Horizon Festival checkpoint banner wing extending slightly inward (y = 1.15..5.95m).
  const float b_y0 = 1.15f, b_y1 = 5.95f;
  const float bx0_b = 0.28f + lean_top * ((b_y0 - 0.42f) / (6.15f - 0.42f));
  const float bx0_t = 0.28f + lean_top * ((b_y1 - 0.42f) / (6.15f - 0.42f));
  add_skew_box(bx0_b, bx0_b + 0.92f, bx0_t, bx0_t + 1.18f, b_y0, b_y1, -0.038f, 0.038f, 0.42f, 0.02f, 0.98f, 0.98f,
               1.0f, MaterialKind::kPaint);

  fh1::RgbaImage img;
  img.width = 128;
  img.height = 128;
  img.rgba.assign(128u * 128u * 4u, 255);
  for (uint32_t y = 0; y < 128; ++y) {
    const float v = float(y) / 127.0f;
    for (uint32_t x = 0; x < 128; ++x) {
      uint8_t* p = img.rgba.data() + (size_t(y) * 128u + x) * 4u;
      if (x < 32) {
        // Dark brushed gunmetal steel truss.
        const float grain = (hash2d(int(x), int(y / 2)) - 0.5f) * 14.0f;
        const float base = 36.0f + grain;
        p[0] = uint8_t(std::clamp(base, 16.0f, 68.0f));
        p[1] = uint8_t(std::clamp(base + 3.0f, 18.0f, 72.0f));
        p[2] = uint8_t(std::clamp(base + 9.0f, 22.0f, 80.0f));
        p[3] = 255;
      } else if (x < 48) {
        // Pure accent_rgb glowing beacon strip (alpha=0 -> car.frag uses pc.paint.rgb).
        p[0] = 255;
        p[1] = 255;
        p[2] = 255;
        p[3] = 0;
      } else {
        // Horizon Festival checkpoint banner sail: accent_rgb base (alpha=0) with crisp white diagonal chevrons
        // and dark carbon top/bottom border hems.
        const float sx = float(x - 48) / 79.0f;
        const float sy = v;
        if (sy < 0.055f || sy > 0.945f || sx < 0.05f || sx > 0.95f) {
          p[0] = 24;
          p[1] = 28;
          p[2] = 36;
          p[3] = 255;
        } else {
          // Bold crisp Horizon chevrons pointing upward/inward.
          const float chev = std::fmod(sy * 3.5f + std::fabs(sx - 0.5f) * 0.95f, 1.0f);
          if (chev > 0.72f && chev < 0.88f) {
            p[0] = 250;
            p[1] = 252;
            p[2] = 255;
            p[3] = 235;
          } else {
            p[0] = 255;
            p[1] = 255;
            p[2] = 255;
            p[3] = 0;
          }
        }
      }
    }
  }
  levels.push_back(std::move(img));
}

void build_checkpoint_finish_bar_mesh(std::vector<Vertex>& verts, std::vector<uint32_t>& indices,
                                      std::vector<fh1::RgbaImage>& levels) {
  verts.clear();
  indices.clear();
  levels.clear();

  // Unit-width (x in [-0.5, +0.5]) overhead finish gantry truss + checkered banner spanning y = 5.05..6.38m.
  auto add_box = [&](float x0, float y0, float z0, float x1, float y1, float z1, float u0, float v0, float u1, float v1,
                     float occ, MaterialKind kind) {
    auto quad = [&](V3 a, V3 b, V3 c, V3 d, V3 n) {
      const uint32_t base = uint32_t(verts.size());
      verts.push_back(Vertex{{a.x, a.y, a.z}, {n.x, n.y, n.z}, {u0, v1}, occ, float(kind)});
      verts.push_back(Vertex{{b.x, b.y, b.z}, {n.x, n.y, n.z}, {u1, v1}, occ, float(kind)});
      verts.push_back(Vertex{{c.x, c.y, c.z}, {n.x, n.y, n.z}, {u1, v0}, occ, float(kind)});
      verts.push_back(Vertex{{d.x, d.y, d.z}, {n.x, n.y, n.z}, {u0, v0}, occ, float(kind)});
      indices.insert(indices.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
    };
    quad({x0, y0, z1}, {x1, y0, z1}, {x1, y1, z1}, {x0, y1, z1}, {0.0f, 0.0f, 1.0f});
    quad({x1, y0, z0}, {x0, y0, z0}, {x0, y1, z0}, {x1, y1, z0}, {0.0f, 0.0f, -1.0f});
    quad({x0, y0, z0}, {x0, y0, z1}, {x0, y1, z1}, {x0, y1, z0}, {-1.0f, 0.0f, 0.0f});
    quad({x1, y0, z1}, {x1, y0, z0}, {x1, y1, z0}, {x1, y1, z1}, {1.0f, 0.0f, 0.0f});
    quad({x0, y1, z1}, {x1, y1, z1}, {x1, y1, z0}, {x0, y1, z0}, {0.0f, 1.0f, 0.0f});
    quad({x0, y0, z0}, {x1, y0, z0}, {x1, y0, z1}, {x0, y0, z1}, {0.0f, -1.0f, 0.0f});
  };

  // Upper & lower dark steel truss chords spanning [-0.5, +0.5].
  add_box(-0.50f, 6.24f, -0.22f, 0.50f, 6.40f, 0.22f, 0.02f, 0.04f, 0.22f, 0.96f, 0.95f, MaterialKind::kPaint);
  add_box(-0.50f, 4.96f, -0.22f, 0.50f, 5.12f, 0.22f, 0.02f, 0.04f, 0.22f, 0.96f, 0.88f, MaterialKind::kPaint);
  // Central finish banner core with checkered racing pattern & accent_rgb luminous header borders.
  add_box(-0.495f, 5.12f, -0.17f, 0.495f, 6.24f, 0.17f, 0.26f, 0.02f, 0.98f, 0.98f, 1.0f, MaterialKind::kPaint);

  fh1::RgbaImage img;
  img.width = 256;
  img.height = 64;
  img.rgba.assign(256u * 64u * 4u, 255);
  for (uint32_t y = 0; y < 64; ++y) {
    const float sy = float(y) / 63.0f;
    for (uint32_t x = 0; x < 256; ++x) {
      uint8_t* p = img.rgba.data() + (size_t(y) * 256u + x) * 4u;
      if (x < 60) {
        // Dark brushed gunmetal steel gantry chords.
        const float grain = (hash2d(int(x), int(y / 2)) - 0.5f) * 12.0f;
        const float base = 34.0f + grain;
        p[0] = uint8_t(std::clamp(base, 16.0f, 64.0f));
        p[1] = uint8_t(std::clamp(base + 3.0f, 18.0f, 68.0f));
        p[2] = uint8_t(std::clamp(base + 8.0f, 22.0f, 76.0f));
        p[3] = 255;
      } else if (sy < 0.22f || sy > 0.78f) {
        // Luminous accent_rgb top & bottom finish header bars (alpha=0 -> pc.paint.rgb).
        p[0] = 255;
        p[1] = 255;
        p[2] = 255;
        p[3] = 0;
      } else {
        // Crisp high-contrast black-and-white checkered finish flag band across the span.
        const uint32_t cx = (x - 60) / 14u;
        const uint32_t cy = (y - 14) / 12u;
        const bool white_sq = ((cx + cy) & 1u) == 0u;
        const uint8_t v = white_sq ? 248 : 22;
        p[0] = v;
        p[1] = v;
        p[2] = white_sq ? 252 : 28;
        p[3] = 255;
      }
    }
  }
  levels.push_back(std::move(img));
}

std::vector<fh1::RgbaImage> make_ocean_wave_normal_mipchain(uint32_t sz, int variant) {
  struct WaveTerm {
    float kx, kz, amp, phase;
  };
  // Strictly integer wave frequencies ensure C-infinity seamless tiling on [0, 1]^2.
  const WaveTerm waves_a[6] = {
      {1.0f, 0.0f, 0.19f, 0.4f},   {0.0f, 1.0f, 0.16f, 1.7f},   {1.0f, 2.0f, 0.12f, 2.9f},
      {-2.0f, 1.0f, 0.10f, 0.8f},  {3.0f, -2.0f, 0.065f, 4.1f}, {-4.0f, -3.0f, 0.042f, 5.2f},
  };
  const WaveTerm waves_b[6] = {
      {0.0f, 1.0f, 0.17f, 2.1f},   {1.0f, -1.0f, 0.15f, 0.6f},  {2.0f, 1.0f, 0.11f, 3.8f},
      {-1.0f, 3.0f, 0.085f, 1.3f}, {3.0f, 2.0f, 0.058f, 4.7f},  {-3.0f, 4.0f, 0.038f, 2.5f},
  };
  const WaveTerm* w = (variant == 0) ? waves_a : waves_b;

  std::vector<fh1::RgbaImage> levels;
  fh1::RgbaImage base{};
  base.width = sz;
  base.height = sz;
  base.rgba.resize(size_t(sz) * sz * 4u);
  const float two_pi = 2.0f * kPi;
  for (uint32_t y = 0; y < sz; ++y) {
    const float v = (float(y) + 0.5f) / float(sz);
    for (uint32_t x = 0; x < sz; ++x) {
      const float u = (float(x) + 0.5f) / float(sz);
      float dhdu = 0.0f, dhdv = 0.0f;
      for (int i = 0; i < 6; ++i) {
        const float th = two_pi * (w[i].kx * u + w[i].kz * v) + w[i].phase;
        const float c = std::cos(th) * w[i].amp;
        dhdu += c * w[i].kx;
        dhdv += c * w[i].kz;
      }
      // Tangent-space normal scaled to produce lively sunlit wave facets after world_frag's 0.10 mix.
      const float nx = -dhdu * 0.85f;
      const float ny = -dhdv * 0.85f;
      const float nz = 1.0f;
      const float inv = 1.0f / std::sqrt(nx * nx + ny * ny + nz * nz);
      const size_t o = (size_t(y) * sz + x) * 4u;
      base.rgba[o + 0] = uint8_t(std::clamp(int(std::lround((nx * inv * 0.5f + 0.5f) * 255.0f)), 0, 255));
      base.rgba[o + 1] = uint8_t(std::clamp(int(std::lround((ny * inv * 0.5f + 0.5f) * 255.0f)), 0, 255));
      base.rgba[o + 2] = uint8_t(std::clamp(int(std::lround((nz * inv * 0.5f + 0.5f) * 255.0f)), 0, 255));
      base.rgba[o + 3] = 255;
    }
  }
  levels.push_back(std::move(base));
  while (levels.back().width > 1u || levels.back().height > 1u) {
    const auto& src = levels.back();
    const uint32_t dw = std::max(1u, src.width / 2u);
    const uint32_t dh = std::max(1u, src.height / 2u);
    fh1::RgbaImage mip{};
    mip.width = dw;
    mip.height = dh;
    mip.rgba.resize(size_t(dw) * dh * 4u);
    for (uint32_t y = 0; y < dh; ++y) {
      for (uint32_t x = 0; x < dw; ++x) {
        float sx = 0.0f, sy = 0.0f, sz_n = 0.0f;
        for (uint32_t dy = 0; dy < 2u; ++dy) {
          for (uint32_t dx = 0; dx < 2u; ++dx) {
            const uint32_t px = std::min(x * 2u + dx, src.width - 1u);
            const uint32_t py = std::min(y * 2u + dy, src.height - 1u);
            const size_t so = (size_t(py) * src.width + px) * 4u;
            sx += float(src.rgba[so + 0]) * (2.0f / 255.0f) - 1.0f;
            sy += float(src.rgba[so + 1]) * (2.0f / 255.0f) - 1.0f;
            sz_n += float(src.rgba[so + 2]) * (2.0f / 255.0f) - 1.0f;
          }
        }
        const float len = std::max(1e-5f, std::sqrt(sx * sx + sy * sy + sz_n * sz_n));
        const size_t dst_o = (size_t(y) * dw + x) * 4u;
        mip.rgba[dst_o + 0] = uint8_t(std::clamp(int(std::lround((sx / len * 0.5f + 0.5f) * 255.0f)), 0, 255));
        mip.rgba[dst_o + 1] = uint8_t(std::clamp(int(std::lround((sy / len * 0.5f + 0.5f) * 255.0f)), 0, 255));
        mip.rgba[dst_o + 2] = uint8_t(std::clamp(int(std::lround((sz_n / len * 0.5f + 0.5f) * 255.0f)), 0, 255));
        mip.rgba[dst_o + 3] = 255;
      }
    }
    levels.push_back(std::move(mip));
  }
  return levels;
}

struct MgHeadlightBeam {
  float proj[16] = {};
  float origin_range[4] = {};
  float dir_power[4] = {};
  float color[4] = {};
};
struct MgHeadlightUbo {
  float count_night[4] = {0.0f, 0.0f, 0.0f, 0.0f};
  MgHeadlightBeam beams[24] = {};
};

struct MgSkyUniforms {
  float cam_fwd[4] = {0, 0, 1, 2};  // w = mode (2 = combined daytime single-pass)
  float cam_right[4] = {1, 0, 0, 0.5f};
  float cam_up[4] = {0, 1, 0, 0};
  float sun_dir[4] = {0.4f, 0.7f, -0.5f, 1.0f};
  float sun_obj_dir[4] = {0.4f, 0.7f, -0.5f, 0.045f};
  float haze_dir[4] = {0.4f, 0.7f, -0.5f, 0.0f};
  float atmo_top[4] = {0.10f, 0.30f, 0.72f, 0.75f};
  float atmo_bottom[4] = {0.55f, 0.70f, 0.88f, 0.02f};
  float atmo_haze[4] = {1.0f, 0.92f, 0.75f, 0.92f};
  float atmo_haze_p[4] = {6.0f, 0.65f, 1.4f, 0.85f};
  float sun_obj_col[4] = {1.0f, 0.96f, 0.84f, 1.0f};
  float far_dense[4] = {0.95f, 0.95f, 0.96f, 0.45f};
  float far_thin[4] = {0.92f, 0.94f, 0.98f, 1.2f};
  float far_params[4] = {0.55f, 0.35f, 0.45f, 0.35f};
  float far_back_dense[4] = {0.88f, 0.90f, 0.94f, 0.40f};
  float far_back_thin[4] = {0.85f, 0.88f, 0.94f, 0.28f};
  float far_scroll[4] = {0, 0, 0, 0};
  float close_top_col[4] = {0.98f, 0.97f, 0.95f, 1.0f};
  float close_bot_col[4] = {0.65f, 0.70f, 0.78f, 1.0f};
  float close_back_col[4] = {0.92f, 0.90f, 0.85f, 1.0f};
  float close_dense_col[4] = {0.92f, 0.93f, 0.95f, 0.55f};
  float close_thin_col[4] = {0.96f, 0.97f, 0.99f, 0.35f};
  float close_intens[4] = {0.4f, 0.6f, 0.4f, 1.0f};
  float close_masks[4] = {1.0f, 1.0f, 0.7f, 0.5f};
  float close_layers[4] = {0.45f, 0.35f, 0.0f, 0.25f};
  float close_back_dense_col[4] = {0.86f, 0.88f, 0.92f, 1.0f};
  float close_back_thin_col[4] = {0.88f, 0.90f, 0.94f, 0.35f};
  float close_back_bot_col[4] = {0.62f, 0.68f, 0.76f, 1.0f};
  float fog_color[4] = {0.62f, 0.74f, 0.86f, 0.02f};
  float fog_scatter[4] = {1.0f, 0.92f, 0.78f, 5.0f};
  float fog_sky[4] = {0.22f, 0.45f, 0.0f, 0.0f};
};
static_assert(sizeof(MgSkyUniforms) == 31 * 16);

// World shader flags matching apps/carview/shaders/world_frag.glsl.
constexpr uint32_t kWfTextured = 1u;
constexpr uint32_t kWfSky = 2u;
constexpr uint32_t kWfAlphaTest = 64u;
constexpr uint32_t kWfNormalMap = 4096u;
constexpr uint32_t kWfWater = 32768u;
constexpr uint32_t kWfAnimFlag = 131072u;
constexpr uint32_t kWfGrass = 262144u;
constexpr uint32_t kWfRoad = 1048576u;
constexpr uint32_t kWfWaterNormalB = 4194304u;
constexpr uint32_t kWfEmissiveMap = 8388608u;

inline int8_t pack_snorm8(float v) {
  return static_cast<int8_t>(std::clamp<long>(std::lround(std::clamp(v, -1.0f, 1.0f) * 127.0f), -127L, 127L));
}

inline WorldVertex pack_world_vertex(const world::WorldVisualVertex& v) {
  WorldVertex out{};
  out.position[0] = v.pos[0];
  out.position[1] = v.pos[1];
  out.position[2] = v.pos[2];
  const V3 n = vnorm({v.normal[0], v.normal[1], v.normal[2]});
  out.normal[0] = pack_snorm8(n.x);
  out.normal[1] = pack_snorm8(n.y);
  out.normal[2] = pack_snorm8(n.z);
  out.normal[3] = 0;
  out.uv0[0] = v.uv0[0];
  out.uv0[1] = v.uv0[1];
  out.uv1[0] = v.uv1[0];
  out.uv1[1] = v.uv1[1];
  out.colour[0] = uint8_t((v.rgba >> 0u) & 0xFFu);
  out.colour[1] = uint8_t((v.rgba >> 8u) & 0xFFu);
  out.colour[2] = uint8_t((v.rgba >> 16u) & 0xFFu);
  out.colour[3] = uint8_t((v.rgba >> 24u) & 0xFFu);
  return out;
}

struct FrustumPlanes {
  float p[6][4]{};  // ax + by + cz + d >= 0 inside
};

FrustumPlanes extract_frustum_planes(const float m[16]) {
  FrustumPlanes f{};
  // Column-major matrix m: row r is {m[0+r], m[4+r], m[8+r], m[12+r]}.
  auto set_plane = [&](int idx, float a, float b, float c, float d) {
    const float len = std::sqrt(a * a + b * b + c * c);
    if (len > 1e-6f) {
      f.p[idx][0] = a / len;
      f.p[idx][1] = b / len;
      f.p[idx][2] = c / len;
      f.p[idx][3] = d / len;
    } else {
      f.p[idx][0] = f.p[idx][1] = f.p[idx][2] = 0.0f;
      f.p[idx][3] = 1.0f;
    }
  };
  // Left: row3 + row0
  set_plane(0, m[3] + m[0], m[7] + m[4], m[11] + m[8], m[15] + m[12]);
  // Right: row3 - row0
  set_plane(1, m[3] - m[0], m[7] - m[4], m[11] - m[8], m[15] - m[12]);
  // Bottom: row3 + row1
  set_plane(2, m[3] + m[1], m[7] + m[5], m[11] + m[9], m[15] + m[13]);
  // Top: row3 - row1
  set_plane(3, m[3] - m[1], m[7] - m[5], m[11] - m[9], m[15] - m[13]);
  // Near (Vulkan [0..1] depth): row2
  set_plane(4, m[2], m[6], m[10], m[14]);
  // Far: row3 - row2
  set_plane(5, m[3] - m[2], m[7] - m[6], m[11] - m[10], m[15] - m[14]);
  return f;
}

bool frustum_intersects_aabb(const FrustumPlanes& f, const std::array<float, 3>& bmin,
                             const std::array<float, 3>& bmax) {
  for (int i = 0; i < 6; ++i) {
    const float px = f.p[i][0] >= 0.0f ? bmax[0] : bmin[0];
    const float py = f.p[i][1] >= 0.0f ? bmax[1] : bmin[1];
    const float pz = f.p[i][2] >= 0.0f ? bmax[2] : bmin[2];
    if (f.p[i][0] * px + f.p[i][1] * py + f.p[i][2] * pz + f.p[i][3] < 0.0f) return false;
  }
  return true;
}

VkFormat vk_format_for_world_tex(fh1::XdsBlockFormat fmt, bool srgb) {
  switch (fmt) {
    case fh1::XdsBlockFormat::kBc1:
      return srgb ? VK_FORMAT_BC1_RGBA_SRGB_BLOCK : VK_FORMAT_BC1_RGBA_UNORM_BLOCK;
    case fh1::XdsBlockFormat::kBc2:
      return srgb ? VK_FORMAT_BC2_SRGB_BLOCK : VK_FORMAT_BC2_UNORM_BLOCK;
    case fh1::XdsBlockFormat::kBc3:
      return srgb ? VK_FORMAT_BC3_SRGB_BLOCK : VK_FORMAT_BC3_UNORM_BLOCK;
    case fh1::XdsBlockFormat::kBc4:
      return VK_FORMAT_BC4_UNORM_BLOCK;
    case fh1::XdsBlockFormat::kBc5:
      return VK_FORMAT_BC5_UNORM_BLOCK;
    case fh1::XdsBlockFormat::kRgba8:
    default:
      return srgb ? VK_FORMAT_R8G8B8A8_SRGB : VK_FORMAT_R8G8B8A8_UNORM;
  }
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

  for (int i = 0; i < kSegs; ++i) {
    const float a0 = float(i) / float(kSegs) * 2.0f * kPi;
    const float a1 = float(i + 1) / float(kSegs) * 2.0f * kPi;
    const float c0 = std::cos(a0), s0 = std::sin(a0);
    const float c1 = std::cos(a1), s1 = std::sin(a1);
    const V3 n0{0.0f, c0, s0};
    const V3 n1{0.0f, c1, s1};
    const uint32_t t0 = push_v({-kHalfW, kOuterR * c0, kOuterR * s0}, n0, 0.1f, 0.2f, 0.85f, MaterialKind::kTextured);
    const uint32_t t1 = push_v({kHalfW, kOuterR * c0, kOuterR * s0}, n0, 0.35f, 0.2f, 0.85f, MaterialKind::kTextured);
    const uint32_t t2 = push_v({kHalfW, kOuterR * c1, kOuterR * s1}, n1, 0.35f, 0.8f, 0.85f, MaterialKind::kTextured);
    const uint32_t t3 = push_v({-kHalfW, kOuterR * c1, kOuterR * s1}, n1, 0.1f, 0.8f, 0.85f, MaterialKind::kTextured);
    indices.insert(indices.end(), {t0, t1, t2, t0, t2, t3});

    for (int side : {-1, 1}) {
      const float sx = float(side) * kHalfW;
      const V3 sn{float(side), 0.0f, 0.0f};
      const uint32_t o0 = push_v({sx, kOuterR * c0, kOuterR * s0}, sn, 0.2f, 0.5f, 0.85f, MaterialKind::kTextured);
      const uint32_t o1 = push_v({sx, kOuterR * c1, kOuterR * s1}, sn, 0.2f, 0.5f, 0.85f, MaterialKind::kTextured);
      const uint32_t i0 = push_v({sx * 0.92f, kRimR * c0, kRimR * s0}, sn, 0.25f, 0.5f, 0.9f, MaterialKind::kTextured);
      const uint32_t i1 = push_v({sx * 0.92f, kRimR * c1, kRimR * s1}, sn, 0.25f, 0.5f, 0.9f, MaterialKind::kTextured);
      indices.insert(indices.end(), {o0, o1, i1, o0, i1, i0});

      const float spoke_u = (i % 4 == 0) ? 0.82f : 0.62f;
      const uint32_t r0 = push_v({sx * 0.85f, kRimR * c0, kRimR * s0}, sn, spoke_u, 0.5f, 0.95f, MaterialKind::kTextured);
      const uint32_t r1 = push_v({sx * 0.85f, kRimR * c1, kRimR * s1}, sn, spoke_u, 0.5f, 0.95f, MaterialKind::kTextured);
      const uint32_t rc = push_v({sx * 0.65f, 0.0f, 0.0f}, sn, 0.85f, 0.5f, 1.0f, MaterialKind::kTextured);
      indices.insert(indices.end(), {r0, r1, rc});
    }
  }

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

void fill_procedural_tile(std::vector<uint8_t>& atlas, uint32_t atlas_w, uint32_t tx, uint32_t ty, uint32_t tile_sz,
                          const std::array<float, 3>& rgb, float noise_amp, int pattern) {
  for (uint32_t y = 0; y < tile_sz; ++y) {
    for (uint32_t x = 0; x < tile_sz; ++x) {
      float r = rgb[0], g = rgb[1], b = rgb[2];
      const float n = (hash2d(int(x), int(y)) - 0.5f) * 2.0f * noise_amp;
      if (pattern == 1) {
        if (((x / 16) % 2) == 1) {
          r = 0.88f; g = 0.88f; b = 0.86f;
        }
      } else if (pattern == 2) {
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

fh1::RgbaImage make_solid_rgba(uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
  fh1::RgbaImage img;
  img.width = 4;
  img.height = 4;
  img.rgba.resize(4u * 4u * 4u);
  for (size_t i = 0; i < 16; ++i) {
    img.rgba[i * 4u + 0] = r;
    img.rgba[i * 4u + 1] = g;
    img.rgba[i * 4u + 2] = b;
    img.rgba[i * 4u + 3] = a;
  }
  return img;
}

}  // namespace

void build_vulkan_camera_vp_with_up(const std::array<float, 3>& eye, const std::array<float, 3>& target,
                                    const std::array<float, 3>& up_vec, float fovy_deg, float aspect, float near_z,
                                    float far_z, float out_vp[16]) {
  const V3 e{eye[0], eye[1], eye[2]};
  const V3 t{target[0], target[1], target[2]};
  const V3 fwd = vnorm(t - e);
  V3 ref_up = vnorm({up_vec[0], up_vec[1], up_vec[2]});
  if (std::fabs(vdot(ref_up, fwd)) > 0.995f) ref_up = {0.0f, 0.0f, 1.0f};
  // Forza game-frame is left-handed (+X right, +Y up, +Z forward).
  const V3 right = vnorm(vcross(ref_up, fwd));
  const V3 up = vcross(fwd, right);

  float view[16]{};
  view[0] = right.x;  view[4] = right.y;  view[8] = right.z;   view[12] = -vdot(right, e);
  view[1] = up.x;     view[5] = up.y;     view[9] = up.z;      view[13] = -vdot(up, e);
  view[2] = -fwd.x;   view[6] = -fwd.y;   view[10] = -fwd.z;   view[14] = vdot(fwd, e);
  view[3] = 0.0f;     view[7] = 0.0f;     view[11] = 0.0f;     view[15] = 1.0f;

  const float f = 1.0f / std::tan(fovy_deg * (kPi / 180.0f) * 0.5f);
  float proj[16]{};
  proj[0] = f / std::max(aspect, 0.25f);
  proj[5] = -f;  // Vulkan Y-down NDC
  proj[10] = far_z / (near_z - far_z);
  proj[11] = -1.0f;
  proj[14] = (far_z * near_z) / (near_z - far_z);
  motion_math::mat4_mul(proj, view, out_vp);
}

void build_vulkan_camera_vp(const std::array<float, 3>& eye, const std::array<float, 3>& target, float fovy_deg,
                            float aspect, float near_z, float far_z, float out_vp[16]) {
  build_vulkan_camera_vp_with_up(eye, target, {0.0f, 1.0f, 0.0f}, fovy_deg, aspect, near_z, far_z, out_vp);
}

void build_rearview_mirror_camera(const drive::Vehicle& car, float aspect, float out_vp[16],
                                  std::array<float, 3>& out_eye) {
  const drive::Vec3 pos = car.position();
  const drive::Quat rot = car.orientation();
  // Mount at the top-rear roofline in Forza body frame (+X right, +Y up, +Z forward).
  const drive::Vec3 offset = drive::rotate(rot, {0.0, 1.38, -1.65});
  out_eye = {float(pos.x + offset.x), float(pos.y + offset.y), float(pos.z + offset.z)};
  const drive::Vec3 fwd_d = drive::rotate(rot, {0.0, 0.0, 1.0});
  const drive::Vec3 up_d = drive::rotate(rot, {0.0, 1.0, 0.0});
  const V3 fwd = vnorm({float(fwd_d.x), float(fwd_d.y), float(fwd_d.z)});
  const V3 car_up = vnorm({float(up_d.x), float(up_d.y), float(up_d.z)});
  // Look straight behind along -forward with a slight downward tilt (~2.6 deg) so trailing
  // rival cars and the road behind are clearly framed.
  const V3 rear_dir = vnorm({-fwd.x - car_up.x * 0.045f, -fwd.y - car_up.y * 0.045f, -fwd.z - car_up.z * 0.045f});
  const std::array<float, 3> target = {
      out_eye[0] + rear_dir.x * 40.0f,
      out_eye[1] + rear_dir.y * 40.0f,
      out_eye[2] + rear_dir.z * 40.0f,
  };
  const float safe_aspect = (std::isfinite(aspect) && aspect > 0.1f) ? aspect : 4.0f;
  build_vulkan_camera_vp(out_eye, target, 52.0f, safe_aspect, 0.35f, 900.0f, out_vp);
}

MultiGameGpuHost::MultiGameGpuHost(Renderer& renderer) : r_(renderer) {}

MultiGameGpuHost::~MultiGameGpuHost() { shutdown(); }

bool MultiGameGpuHost::init(std::string& error) {
  if (!r_.device_) {
    error = "Renderer is not initialized";
    return false;
  }
  VkSamplerCreateInfo si{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
  si.magFilter = VK_FILTER_LINEAR;
  si.minFilter = VK_FILTER_LINEAR;
  si.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
  si.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
  si.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
  si.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
  si.anisotropyEnable = r_.anisotropy_ > 1.0f ? VK_TRUE : VK_FALSE;
  si.maxAnisotropy = std::max(1.0f, r_.anisotropy_);
  si.maxLod = 12.0f;
  if (vkCreateSampler(r_.device_, &si, nullptr, &sampler_) != VK_SUCCESS) {
    error = "vkCreateSampler failed";
    return false;
  }

  const VkDescriptorPoolSize sizes[3] = {
      {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 16384},
      {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 256},
      {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 64},
  };
  VkDescriptorPoolCreateInfo pi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
  pi.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
  pi.maxSets = 2560;
  pi.poolSizeCount = 3;
  pi.pPoolSizes = sizes;
  if (vkCreateDescriptorPool(r_.device_, &pi, nullptr, &pool_) != VK_SUCCESS) {
    error = "vkCreateDescriptorPool failed";
    return false;
  }

  if (!init_world_and_sky_pipelines(error)) return false;
  if (!init_car_pbr_and_vfx_pipelines(error)) return false;
  if (!init_rearview_mirror(error)) return false;

  SceneHooks hooks{};
  hooks.before = [this](VkCommandBuffer cmd) {
    mirror_rendered_this_frame_ = false;
    update_world_and_sky_ubos();
    record_shadows(cmd);
    if (mirror_ready_ && mirror_enabled_) {
      record_rearview_mirror(cmd);
    }
  };
  hooks.draw = [this](VkCommandBuffer cmd) { draw_scene(cmd); };
  hooks.clear[0] = 0.36f;
  hooks.clear[1] = 0.56f;
  hooks.clear[2] = 0.80f;
  hooks.clear[3] = 1.0f;
  r_.set_scene(std::move(hooks));
  return true;
}

bool MultiGameGpuHost::init_world_and_sky_pipelines(std::string& error) {
  VkDevice d = r_.device_;
  if (!r_.shadow_map_.view && !r_.ensure_shadow_map(error)) return false;

  // 1. Dummy 4x4 white, black & flat-normal fallback images + 128x128 automotive headlight beam cookie.
  if (!upload_rgba_image({make_solid_rgba(255, 255, 255, 255)}, false, dummy_white_, error)) return false;
  if (!upload_rgba_image({make_solid_rgba(0, 0, 0, 0)}, false, dummy_black_, error)) return false;
  if (!upload_rgba_image({make_solid_rgba(128, 128, 255, 255)}, false, dummy_normal_, error)) return false;
  if (!upload_rgba_image({make_solid_rgba(255, 206, 132, 255)}, true, dummy_warm_emissive_, error)) return false;
  if (!upload_rgba_image({make_mg_headlight_cookie(128)}, false, headlight_cookie_, error)) return false;

  // 2. Unified set=0 frame descriptor layout shared by world, showroom PBR cars, skid, and particle pipelines.
  const VkDescriptorSetLayoutBinding frame_binds[12] = {
      {0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
      {1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
      {2, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
      {3, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
      {4, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
      {5, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
      {6, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
      {7, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
      {8, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
      {9, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
      {10, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
      {11, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
  };
  VkDescriptorSetLayoutCreateInfo fli{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
  fli.bindingCount = 12;
  fli.pBindings = frame_binds;
  if (vkCreateDescriptorSetLayout(d, &fli, nullptr, &world_frame_layout_) != VK_SUCCESS) {
    error = "vkCreateDescriptorSetLayout (world frame)";
    return false;
  }

  VkDescriptorSetLayoutBinding mat_binds[8]{};
  for (uint32_t i = 0; i < 8; ++i) {
    mat_binds[i] = {i, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr};
  }
  VkDescriptorSetLayoutCreateInfo mli{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
  mli.bindingCount = 8;
  mli.pBindings = mat_binds;
  if (vkCreateDescriptorSetLayout(d, &mli, nullptr, &world_mat_layout_) != VK_SUCCESS) {
    error = "vkCreateDescriptorSetLayout (world mat)";
    return false;
  }

  const VkDescriptorSetLayout world_sets[2] = {world_frame_layout_, world_mat_layout_};
  VkPushConstantRange pcr{VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(WorldPush)};
  VkPipelineLayoutCreateInfo wpli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
  wpli.setLayoutCount = 2;
  wpli.pSetLayouts = world_sets;
  wpli.pushConstantRangeCount = 1;
  wpli.pPushConstantRanges = &pcr;
  if (vkCreatePipelineLayout(d, &wpli, nullptr, &world_pipe_layout_) != VK_SUCCESS) {
    error = "vkCreatePipelineLayout (world)";
    return false;
  }

  // 3. Sky descriptor set layout & pipeline layout (sky.vert / sky.frag).
  VkDescriptorSetLayoutBinding sky_binds[12]{};
  sky_binds[0] = {0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr};
  for (uint32_t i = 0; i < 11; ++i) {
    sky_binds[i + 1] = {i + 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr};
  }
  VkDescriptorSetLayoutCreateInfo sli{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
  sli.bindingCount = 12;
  sli.pBindings = sky_binds;
  if (vkCreateDescriptorSetLayout(d, &sli, nullptr, &sky_layout_) != VK_SUCCESS) {
    error = "vkCreateDescriptorSetLayout (sky)";
    return false;
  }
  VkPipelineLayoutCreateInfo spli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
  spli.setLayoutCount = 1;
  spli.pSetLayouts = &sky_layout_;
  if (vkCreatePipelineLayout(d, &spli, nullptr, &sky_pipe_layout_) != VK_SUCCESS) {
    error = "vkCreatePipelineLayout (sky)";
    return false;
  }

  // 4. Host-visible UBOs (main world frame, 3 shadow cascades, headlights, sky).
  auto make_ubo = [&](VkDeviceSize bytes, Renderer::Buffer& buf, void** mapped) -> bool {
    if (!r_.create_buffer(bytes, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                          VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, buf)) {
      error = "create UBO failed";
      return false;
    }
    if (mapped) {
      if (vmaMapMemory(r_.allocator_, buf.allocation, mapped) != VK_SUCCESS) {
        error = "vmaMapMemory UBO failed";
        return false;
      }
      std::memset(*mapped, 0, size_t(bytes));
    } else {
      void* p = nullptr;
      if (vmaMapMemory(r_.allocator_, buf.allocation, &p) == VK_SUCCESS) {
        std::memset(p, 0, size_t(bytes));
        vmaUnmapMemory(r_.allocator_, buf.allocation);
      }
    }
    return true;
  };
  if (!make_ubo(sizeof(ShowroomFrame), world_frame_ubo_, &world_frame_mapped_)) return false;
  for (int c = 0; c < 3; ++c) {
    if (!make_ubo(sizeof(ShowroomFrame), shadow_frame_ubo_[c], &shadow_frame_mapped_[c])) return false;
  }
  if (!make_ubo(sizeof(MgHeadlightUbo), headlights_ubo_, &headlights_ubo_mapped_)) return false;
  if (!make_ubo(sizeof(MgSkyUniforms), sky_ubo_, &sky_ubo_mapped_)) return false;
  if (!make_ubo(sizeof(ShowroomFrame), mirror_frame_ubo_, &mirror_frame_mapped_)) return false;
  if (!make_ubo(sizeof(MgSkyUniforms), mirror_sky_ubo_, &mirror_sky_mapped_)) return false;
  if (!r_.create_buffer(sizeof(MgCarInstanceGpu), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                        car_instances_ssbo_)) {
    error = "create car_instances_ssbo failed";
    return false;
  }
  {
    void* p = nullptr;
    if (vmaMapMemory(r_.allocator_, car_instances_ssbo_.allocation, &p) == VK_SUCCESS) {
      std::memset(p, 0, sizeof(MgCarInstanceGpu));
      vmaUnmapMemory(r_.allocator_, car_instances_ssbo_.allocation);
    }
  }

  // 5. Allocate frame & sky descriptor sets.
  auto alloc_set = [&](VkDescriptorSetLayout layout, VkDescriptorSet& out) -> bool {
    VkDescriptorSetAllocateInfo ai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
    ai.descriptorPool = pool_;
    ai.descriptorSetCount = 1;
    ai.pSetLayouts = &layout;
    if (vkAllocateDescriptorSets(d, &ai, &out) != VK_SUCCESS) {
      error = "vkAllocateDescriptorSets failed";
      return false;
    }
    return true;
  };
  if (!alloc_set(world_frame_layout_, world_frame_set_)) return false;
  for (int c = 0; c < 3; ++c) {
    if (!alloc_set(world_frame_layout_, shadow_frame_sets_[c])) return false;
  }
  if (!alloc_set(sky_layout_, sky_set_)) return false;
  if (!alloc_set(world_frame_layout_, mirror_frame_set_)) return false;
  if (!alloc_set(sky_layout_, mirror_sky_set_)) return false;

  // Initialize default procedural environment cubemap & dummy sky textures so sets are valid immediately.
  world::SkyLightingSample init_sky{};
  shift::vfs::VirtualFileSystem empty_vfs;
  if (!upload_environment_cubemap(empty_vfs, {}, init_sky, error)) return false;
  if (!upload_sky_assets(nullptr, error)) return false;
  if (!upload_fallback_texture_entry(make_solid_rgba(220, 220, 220, 255), true, default_world_mat_, error)) {
    return false;
  }
  if (!init_ocean_resources(error)) {
    return false;
  }

  // 6. Compile world.vert / world_opaque.frag / world.frag / shadow.frag / sky.vert / sky.frag pipelines.
  auto make_mod = [&](const uint32_t* code, size_t bytes, VkShaderModule& m) -> bool {
    VkShaderModuleCreateInfo ci{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    ci.codeSize = bytes;
    ci.pCode = code;
    if (vkCreateShaderModule(d, &ci, nullptr, &m) != VK_SUCCESS) {
      error = "vkCreateShaderModule failed";
      return false;
    }
    return true;
  };
  VkShaderModule wv = VK_NULL_HANDLE, wf = VK_NULL_HANDLE, wof = VK_NULL_HANDLE, sf = VK_NULL_HANDLE;
  VkShaderModule skyv = VK_NULL_HANDLE, skyf = VK_NULL_HANDLE;
  if (!make_mod(kWorld_vert_spv, sizeof(kWorld_vert_spv), wv) ||
      !make_mod(kWorld_frag_spv, sizeof(kWorld_frag_spv), wf) ||
      !make_mod(kWorld_opaque_frag_spv, sizeof(kWorld_opaque_frag_spv), wof) ||
      !make_mod(kShadow_frag_spv, sizeof(kShadow_frag_spv), sf) ||
      !make_mod(kSky_vert_spv, sizeof(kSky_vert_spv), skyv) ||
      !make_mod(kSky_frag_spv, sizeof(kSky_frag_spv), skyf)) {
    for (VkShaderModule m : {wv, wf, wof, sf, skyv, skyf}) {
      if (m) vkDestroyShaderModule(d, m, nullptr);
    }
    return false;
  }

  struct MgSpec {
    VkBool32 linear_out;
    VkBool32 reverse_z;
    VkBool32 mobile_fast;
    VkBool32 enable_pcss;
    VkBool32 enable_hex;
    VkBool32 env_probe;
    int32_t world_pass_mode;
    VkBool32 three_cascades;
    VkBool32 enable_ssr;
    VkBool32 world_day_only;
  };
  const VkBool32 lin = r_.post() ? VK_TRUE : VK_FALSE;
  const VkBool32 revz = r_.reverse_z() ? VK_TRUE : VK_FALSE;
  const VkBool32 three_c = (r_.shadow_cascades_ >= 3u) ? VK_TRUE : VK_FALSE;
  auto mk_spec = [&](int32_t mode) -> MgSpec {
    return {lin, revz, VK_FALSE, VK_FALSE, VK_FALSE, VK_FALSE, mode, three_c, VK_FALSE, VK_FALSE};
  };
  const MgSpec sp_main_v = mk_spec(0);
  const MgSpec sp_shad_op_v = mk_spec(1);
  const MgSpec sp_shad_cut_v = mk_spec(2);
  const MgSpec sp_opaque_f = mk_spec(0);
  const MgSpec sp_cutout_f = mk_spec(2);
  const MgSpec sp_alpha_f = mk_spec(3);

  const VkSpecializationMapEntry v_entries[2] = {
      {1, offsetof(MgSpec, reverse_z), sizeof(VkBool32)},
      {7, offsetof(MgSpec, world_pass_mode), sizeof(int32_t)},
  };
  const VkSpecializationMapEntry f_entries[9] = {
      {0, offsetof(MgSpec, linear_out), sizeof(VkBool32)},
      {2, offsetof(MgSpec, mobile_fast), sizeof(VkBool32)},
      {3, offsetof(MgSpec, enable_pcss), sizeof(VkBool32)},
      {4, offsetof(MgSpec, enable_hex), sizeof(VkBool32)},
      {6, offsetof(MgSpec, env_probe), sizeof(VkBool32)},
      {7, offsetof(MgSpec, world_pass_mode), sizeof(int32_t)},
      {8, offsetof(MgSpec, three_cascades), sizeof(VkBool32)},
      {9, offsetof(MgSpec, enable_ssr), sizeof(VkBool32)},
      {12, offsetof(MgSpec, world_day_only), sizeof(VkBool32)},
  };
  const VkSpecializationInfo si_main_v{2, v_entries, sizeof(MgSpec), &sp_main_v};
  const VkSpecializationInfo si_shad_op_v{2, v_entries, sizeof(MgSpec), &sp_shad_op_v};
  const VkSpecializationInfo si_shad_cut_v{2, v_entries, sizeof(MgSpec), &sp_shad_cut_v};
  const VkSpecializationInfo si_opaque_f{9, f_entries, sizeof(MgSpec), &sp_opaque_f};
  const VkSpecializationInfo si_cutout_f{9, f_entries, sizeof(MgSpec), &sp_cutout_f};
  const VkSpecializationInfo si_alpha_f{9, f_entries, sizeof(MgSpec), &sp_alpha_f};

  VkVertexInputBindingDescription wbind{0, sizeof(WorldVertex), VK_VERTEX_INPUT_RATE_VERTEX};
  const VkVertexInputAttributeDescription wattr[7] = {
      {0, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(WorldVertex, position)},
      {1, 0, VK_FORMAT_R8G8B8A8_SNORM, offsetof(WorldVertex, normal)},
      {2, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(WorldVertex, uv0)},
      {3, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(WorldVertex, uv1)},
      {4, 0, VK_FORMAT_R8G8B8A8_UNORM, offsetof(WorldVertex, colour)},
      {5, 0, VK_FORMAT_R16G16B16A16_SINT, offsetof(WorldVertex, centre)},
      {6, 0, VK_FORMAT_R16G16_SFLOAT, offsetof(WorldVertex, uv2)},
  };
  VkPipelineVertexInputStateCreateInfo wvi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
  wvi.vertexBindingDescriptionCount = 1;
  wvi.pVertexBindingDescriptions = &wbind;
  wvi.vertexAttributeDescriptionCount = 7;
  wvi.pVertexAttributeDescriptions = wattr;

  VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
  ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
  VkPipelineViewportStateCreateInfo vp{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
  vp.viewportCount = vp.scissorCount = 1;
  VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
  rs.polygonMode = VK_POLYGON_MODE_FILL;
  rs.cullMode = VK_CULL_MODE_NONE;
  rs.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
  rs.lineWidth = 1.0f;
  const VkDynamicState dyn_states[2] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
  VkPipelineDynamicStateCreateInfo dyn{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
  dyn.dynamicStateCount = 2;
  dyn.pDynamicStates = dyn_states;

  const VkFormat scene_fmt = r_.scene_format();
  VkPipelineRenderingCreateInfo rend{VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
  rend.colorAttachmentCount = 1;
  rend.pColorAttachmentFormats = &scene_fmt;
  rend.depthAttachmentFormat = r_.depth_format_;

  auto build_world_pipe = [&](VkShaderModule frag, const VkSpecializationInfo* fspec, bool depth_write,
                              bool alpha_blend, bool alpha_to_cov, VkPipeline& out_pipe) -> bool {
    const VkPipelineShaderStageCreateInfo stages[2] = {
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_VERTEX_BIT, wv, "main",
         &si_main_v},
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_FRAGMENT_BIT, frag, "main",
         fspec},
    };
    VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    ms.rasterizationSamples = r_.samples_;
    ms.alphaToCoverageEnable = (alpha_to_cov && r_.samples_ != VK_SAMPLE_COUNT_1_BIT) ? VK_TRUE : VK_FALSE;
    VkPipelineDepthStencilStateCreateInfo ds{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
    ds.depthTestEnable = VK_TRUE;
    ds.depthWriteEnable = depth_write ? VK_TRUE : VK_FALSE;
    ds.depthCompareOp = r_.reverse_z() ? VK_COMPARE_OP_GREATER_OR_EQUAL : VK_COMPARE_OP_LESS_OR_EQUAL;
    VkPipelineRasterizationStateCreateInfo wrs = rs;
    if (alpha_blend && !depth_write) {
      // Subtle road-decal depth bias so pass=4 painted markings never z-fight with asphalt.
      wrs.depthBiasEnable = VK_TRUE;
      wrs.depthBiasConstantFactor = r_.reverse_z() ? 2.0f : -2.0f;
      wrs.depthBiasSlopeFactor = r_.reverse_z() ? 1.5f : -1.5f;
    }
    VkPipelineColorBlendAttachmentState att{};
    att.colorWriteMask =
        VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    if (alpha_blend) {
      // world_frag.glsl outputs premultiplied RGB (encoded * alpha, alpha) for kAlpha / kWater.
      att.blendEnable = VK_TRUE;
      att.srcColorBlendFactor = VK_BLEND_FACTOR_ONE;
      att.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
      att.colorBlendOp = VK_BLEND_OP_ADD;
      att.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
      att.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
      att.alphaBlendOp = VK_BLEND_OP_ADD;
    }
    VkPipelineColorBlendStateCreateInfo cb{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    cb.attachmentCount = 1;
    cb.pAttachments = &att;
    VkGraphicsPipelineCreateInfo gp{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
    gp.pNext = &rend;
    gp.stageCount = 2;
    gp.pStages = stages;
    gp.pVertexInputState = &wvi;
    gp.pInputAssemblyState = &ia;
    gp.pViewportState = &vp;
    gp.pRasterizationState = &wrs;
    gp.pMultisampleState = &ms;
    gp.pDepthStencilState = &ds;
    gp.pColorBlendState = &cb;
    gp.pDynamicState = &dyn;
    gp.layout = world_pipe_layout_;
    if (vkCreateGraphicsPipelines(d, r_.pipeline_cache(), 1, &gp, nullptr, &out_pipe) != VK_SUCCESS) {
      error = "vkCreateGraphicsPipelines (multi-game world)";
      return false;
    }
    return true;
  };

  bool ok = build_world_pipe(wof, &si_opaque_f, true, false, false, world_opaque_pipe_) &&
            build_world_pipe(wf, &si_cutout_f, true, false, true, world_cutout_pipe_) &&
            build_world_pipe(wf, &si_alpha_f, false, true, false, world_alpha_pipe_) &&
            build_world_pipe(wf, &si_alpha_f, true, true, false, world_water_pipe_);

  // Shadow pass pipelines (depth-only into Renderer::kShadowFormat).
  auto build_shadow_pipe = [&](VkShaderModule frag, const VkSpecializationInfo* vspec, VkPipeline& out_pipe) -> bool {
    const VkPipelineShaderStageCreateInfo stages[2] = {
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_VERTEX_BIT, wv, "main",
         vspec},
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_FRAGMENT_BIT, frag, "main",
         nullptr},
    };
    VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    VkPipelineDepthStencilStateCreateInfo ds{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
    ds.depthTestEnable = VK_TRUE;
    ds.depthWriteEnable = VK_TRUE;
    ds.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
    VkPipelineRasterizationStateCreateInfo srs = rs;
    srs.depthBiasEnable = VK_TRUE;
    srs.depthBiasConstantFactor = 1.8f;
    srs.depthBiasSlopeFactor = 2.0f;
    srs.depthClampEnable = r_.depth_clamp_supported() ? VK_TRUE : VK_FALSE;
    VkPipelineColorBlendStateCreateInfo cb{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    VkPipelineRenderingCreateInfo srend{VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
    srend.depthAttachmentFormat = Renderer::kShadowFormat;
    VkGraphicsPipelineCreateInfo gp{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
    gp.pNext = &srend;
    gp.stageCount = frag ? 2u : 1u;
    gp.pStages = stages;
    gp.pVertexInputState = &wvi;
    gp.pInputAssemblyState = &ia;
    gp.pViewportState = &vp;
    gp.pRasterizationState = &srs;
    gp.pMultisampleState = &ms;
    gp.pDepthStencilState = &ds;
    gp.pColorBlendState = &cb;
    gp.pDynamicState = &dyn;
    gp.layout = world_pipe_layout_;
    if (vkCreateGraphicsPipelines(d, r_.pipeline_cache(), 1, &gp, nullptr, &out_pipe) != VK_SUCCESS) {
      error = "vkCreateGraphicsPipelines (multi-game shadow)";
      return false;
    }
    return true;
  };
  if (ok) {
    ok = build_shadow_pipe(VK_NULL_HANDLE, &si_shad_op_v, shadow_world_pipe_) &&
         build_shadow_pipe(sf, &si_shad_cut_v, shadow_cutout_pipe_);
  }

  // Sky pipeline (sky.vert / sky.frag fullscreen far-depth dome).
  if (ok) {
    const VkSpecializationMapEntry se_v{1, 0, sizeof(VkBool32)};
    const VkSpecializationInfo ssi_v{1, &se_v, sizeof(VkBool32), &revz};
    const VkSpecializationMapEntry se_f{0, 0, sizeof(VkBool32)};
    const VkSpecializationInfo ssi_f{1, &se_f, sizeof(VkBool32), &lin};
    const VkPipelineShaderStageCreateInfo stages[2] = {
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_VERTEX_BIT, skyv, "main",
         &ssi_v},
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_FRAGMENT_BIT, skyf, "main",
         &ssi_f},
    };
    VkPipelineVertexInputStateCreateInfo empty_vi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    ms.rasterizationSamples = r_.samples_;
    VkPipelineDepthStencilStateCreateInfo ds{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
    ds.depthTestEnable = VK_TRUE;
    ds.depthWriteEnable = VK_FALSE;
    ds.depthCompareOp = r_.reverse_z() ? VK_COMPARE_OP_GREATER_OR_EQUAL : VK_COMPARE_OP_LESS_OR_EQUAL;
    VkPipelineColorBlendAttachmentState att{};
    att.colorWriteMask =
        VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    VkPipelineColorBlendStateCreateInfo cb{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    cb.attachmentCount = 1;
    cb.pAttachments = &att;
    VkGraphicsPipelineCreateInfo gp{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
    gp.pNext = &rend;
    gp.stageCount = 2;
    gp.pStages = stages;
    gp.pVertexInputState = &empty_vi;
    gp.pInputAssemblyState = &ia;
    gp.pViewportState = &vp;
    gp.pRasterizationState = &rs;
    gp.pMultisampleState = &ms;
    gp.pDepthStencilState = &ds;
    gp.pColorBlendState = &cb;
    gp.pDynamicState = &dyn;
    gp.layout = sky_pipe_layout_;
    if (vkCreateGraphicsPipelines(d, r_.pipeline_cache(), 1, &gp, nullptr, &sky_pipe_) != VK_SUCCESS) {
      error = "vkCreateGraphicsPipelines (multi-game sky)";
      ok = false;
    }
  }

  for (VkShaderModule m : {wv, wf, wof, sf, skyv, skyf}) {
    if (m) vkDestroyShaderModule(d, m, nullptr);
  }
  return ok;
}

bool MultiGameGpuHost::init_car_pbr_and_vfx_pipelines(std::string& error) {
  VkDevice d = r_.device_;
  const VkFormat scene_fmt = r_.scene_format();
  VkPipelineRenderingCreateInfo rend{VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
  rend.colorAttachmentCount = 1;
  rend.pColorAttachmentFormats = &scene_fmt;
  rend.depthAttachmentFormat = r_.depth_format_;

  auto make_mod = [&](const uint32_t* code, size_t bytes, VkShaderModule& m) -> bool {
    VkShaderModuleCreateInfo ci{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    ci.codeSize = bytes;
    ci.pCode = code;
    if (vkCreateShaderModule(d, &ci, nullptr, &m) != VK_SUCCESS) {
      error = "vkCreateShaderModule (car/vfx) failed";
      return false;
    }
    return true;
  };

  // 1. PBR Car descriptor set layout (set=1: slot0, slot1, livery, normal_map, damage_map) + pipeline layout.
  VkDescriptorSetLayoutBinding cmat_binds[5]{};
  for (uint32_t i = 0; i < 5; ++i) {
    cmat_binds[i] = {i, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr};
  }
  VkDescriptorSetLayoutCreateInfo cmli{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
  cmli.bindingCount = 5;
  cmli.pBindings = cmat_binds;
  if (vkCreateDescriptorSetLayout(d, &cmli, nullptr, &car_mat_layout_) != VK_SUCCESS) {
    error = "vkCreateDescriptorSetLayout (car_mat)";
    return false;
  }
  const VkDescriptorSetLayout car_sets[2] = {world_frame_layout_, car_mat_layout_};
  VkPushConstantRange cpcr{VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(MgShowroomPush)};
  VkPipelineLayoutCreateInfo cpli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
  cpli.setLayoutCount = 2;
  cpli.pSetLayouts = car_sets;
  cpli.pushConstantRangeCount = 1;
  cpli.pPushConstantRanges = &cpcr;
  if (vkCreatePipelineLayout(d, &cpli, nullptr, &car_pipe_layout_) != VK_SUCCESS) {
    error = "vkCreatePipelineLayout (car_pbr)";
    return false;
  }

  // 2. Skidmark descriptor set layout (set=1: binding 0 skid_tex) + pipeline layout.
  VkDescriptorSetLayoutBinding skid_bind{0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT,
                                         nullptr};
  VkDescriptorSetLayoutCreateInfo skli{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
  skli.bindingCount = 1;
  skli.pBindings = &skid_bind;
  if (vkCreateDescriptorSetLayout(d, &skli, nullptr, &skid_tex_layout_) != VK_SUCCESS) {
    error = "vkCreateDescriptorSetLayout (skid)";
    return false;
  }
  const VkDescriptorSetLayout skid_sets[2] = {world_frame_layout_, skid_tex_layout_};
  VkPushConstantRange skpcr{VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(MgSkidPush)};
  VkPipelineLayoutCreateInfo skpli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
  skpli.setLayoutCount = 2;
  skpli.pSetLayouts = skid_sets;
  skpli.pushConstantRangeCount = 1;
  skpli.pPushConstantRanges = &skpcr;
  if (vkCreatePipelineLayout(d, &skpli, nullptr, &skid_pipe_layout_) != VK_SUCCESS) {
    error = "vkCreatePipelineLayout (skid)";
    return false;
  }

  // 3. Particle descriptor set layout (set=1: binding 0 particle_atlas, binding 1 scene_depth) + pipeline layout.
  const VkDescriptorSetLayoutBinding part_binds[2] = {
      {0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
      {1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
  };
  VkDescriptorSetLayoutCreateInfo ptli{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
  ptli.bindingCount = 2;
  ptli.pBindings = part_binds;
  if (vkCreateDescriptorSetLayout(d, &ptli, nullptr, &particle_tex_layout_) != VK_SUCCESS) {
    error = "vkCreateDescriptorSetLayout (particle)";
    return false;
  }
  const VkDescriptorSetLayout part_sets[2] = {world_frame_layout_, particle_tex_layout_};
  VkPushConstantRange ptpcr{VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(MgParticlePush)};
  VkPipelineLayoutCreateInfo ptpli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
  ptpli.setLayoutCount = 2;
  ptpli.pSetLayouts = part_sets;
  ptpli.pushConstantRangeCount = 1;
  ptpli.pPushConstantRanges = &ptpcr;
  if (vkCreatePipelineLayout(d, &ptpli, nullptr, &particle_pipe_layout_) != VK_SUCCESS) {
    error = "vkCreatePipelineLayout (particle)";
    return false;
  }

  // 4. Create PBR Car, Skidmark, and Particle graphics pipelines.
  VkShaderModule sv = VK_NULL_HANDLE, sof = VK_NULL_HANDLE, sf = VK_NULL_HANDLE;
  VkShaderModule skv = VK_NULL_HANDLE, skf = VK_NULL_HANDLE;
  VkShaderModule ptv = VK_NULL_HANDLE, ptf = VK_NULL_HANDLE;
  if (!make_mod(kShowroom_vert_spv, sizeof(kShowroom_vert_spv), sv) ||
      !make_mod(kShowroom_opaque_frag_spv, sizeof(kShowroom_opaque_frag_spv), sof) ||
      !make_mod(kShowroom_frag_spv, sizeof(kShowroom_frag_spv), sf) ||
      !make_mod(kSkid_vert_spv, sizeof(kSkid_vert_spv), skv) ||
      !make_mod(kSkid_frag_spv, sizeof(kSkid_frag_spv), skf) ||
      !make_mod(kParticle_vert_spv, sizeof(kParticle_vert_spv), ptv) ||
      !make_mod(kParticle_frag_spv, sizeof(kParticle_frag_spv), ptf)) {
    for (VkShaderModule m : {sv, sof, sf, skv, skf, ptv, ptf}) {
      if (m) vkDestroyShaderModule(d, m, nullptr);
    }
    return false;
  }

  const VkBool32 lin = r_.post() ? VK_TRUE : VK_FALSE;
  const VkBool32 revz = r_.reverse_z() ? VK_TRUE : VK_FALSE;
  const VkBool32 three_c = (r_.shadow_cascades_ >= 3u) ? VK_TRUE : VK_FALSE;
  const VkCompareOp depth_op = r_.reverse_z() ? VK_COMPARE_OP_GREATER_OR_EQUAL : VK_COMPARE_OP_LESS_OR_EQUAL;

  VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
  ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
  VkPipelineViewportStateCreateInfo vp{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
  vp.viewportCount = vp.scissorCount = 1;
  const VkDynamicState dyn_states[2] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
  VkPipelineDynamicStateCreateInfo dyn{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
  dyn.dynamicStateCount = 2;
  dyn.pDynamicStates = dyn_states;

  bool ok = true;

  // 4a. Car PBR pipelines (opaque + glass).
  {
    struct CarSpec {
      VkBool32 linear_out;
      VkBool32 mobile_fast;
      VkBool32 car_clean;
      VkBool32 car_detail;
      VkBool32 env_probe;
      VkBool32 three_cascades;
      VkBool32 enable_ssr;
      int32_t pass_mode;
      VkBool32 drive_mode;
      VkBool32 day_only;
    };
    const int32_t vmode = 0;
    const VkSpecializationMapEntry ve{10, 0, sizeof(int32_t)};
    const VkSpecializationInfo vsi{1, &ve, sizeof(int32_t), &vmode};
    const VkSpecializationMapEntry fe[10] = {
        {0, offsetof(CarSpec, linear_out), sizeof(VkBool32)},
        {2, offsetof(CarSpec, mobile_fast), sizeof(VkBool32)},
        {3, offsetof(CarSpec, car_clean), sizeof(VkBool32)},
        {5, offsetof(CarSpec, car_detail), sizeof(VkBool32)},
        {6, offsetof(CarSpec, env_probe), sizeof(VkBool32)},
        {8, offsetof(CarSpec, three_cascades), sizeof(VkBool32)},
        {9, offsetof(CarSpec, enable_ssr), sizeof(VkBool32)},
        {10, offsetof(CarSpec, pass_mode), sizeof(int32_t)},
        {11, offsetof(CarSpec, drive_mode), sizeof(VkBool32)},
        {12, offsetof(CarSpec, day_only), sizeof(VkBool32)},
    };
    const CarSpec sp_op{lin, VK_FALSE, VK_TRUE, VK_TRUE, VK_FALSE, three_c, VK_FALSE, 0, VK_TRUE, VK_FALSE};
    const CarSpec sp_gl{lin, VK_FALSE, VK_TRUE, VK_TRUE, VK_FALSE, three_c, VK_FALSE, 4, VK_TRUE, VK_FALSE};
    const VkSpecializationInfo fsi_op{10, fe, sizeof(CarSpec), &sp_op};
    const VkSpecializationInfo fsi_gl{10, fe, sizeof(CarSpec), &sp_gl};

    VkVertexInputBindingDescription bind{0, sizeof(MgCarVertex), VK_VERTEX_INPUT_RATE_VERTEX};
    const VkVertexInputAttributeDescription attrs[5] = {
        {0, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(MgCarVertex, pos)},
        {1, 0, VK_FORMAT_R32G32B32A32_SFLOAT, offsetof(MgCarVertex, frame_q)},
        {2, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(MgCarVertex, uv0)},
        {3, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(MgCarVertex, uv1)},
        {4, 0, VK_FORMAT_R8G8B8A8_UNORM, offsetof(MgCarVertex, light)},
    };
    VkPipelineVertexInputStateCreateInfo vi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    vi.vertexBindingDescriptionCount = 1;
    vi.pVertexBindingDescriptions = &bind;
    vi.vertexAttributeDescriptionCount = 5;
    vi.pVertexAttributeDescriptions = attrs;

    VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    rs.polygonMode = VK_POLYGON_MODE_FILL;
    rs.cullMode = VK_CULL_MODE_NONE;
    rs.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    rs.lineWidth = 1.0f;
    VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    ms.rasterizationSamples = r_.samples_;

    auto build_car = [&](VkShaderModule frag, const VkSpecializationInfo* fsi, bool blend, VkPipeline& out_p) -> bool {
      const VkPipelineShaderStageCreateInfo st[2] = {
          {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_VERTEX_BIT, sv, "main",
           &vsi},
          {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_FRAGMENT_BIT, frag, "main",
           fsi},
      };
      VkPipelineDepthStencilStateCreateInfo ds{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
      ds.depthTestEnable = VK_TRUE;
      ds.depthWriteEnable = blend ? VK_FALSE : VK_TRUE;
      ds.depthCompareOp = depth_op;
      VkPipelineColorBlendAttachmentState att{};
      att.colorWriteMask =
          VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
      if (blend) {
        att.blendEnable = VK_TRUE;
        att.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
        att.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        att.colorBlendOp = VK_BLEND_OP_ADD;
        att.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
        att.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        att.alphaBlendOp = VK_BLEND_OP_ADD;
      }
      VkPipelineColorBlendStateCreateInfo cb{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
      cb.attachmentCount = 1;
      cb.pAttachments = &att;
      VkGraphicsPipelineCreateInfo gp{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
      gp.pNext = &rend;
      gp.stageCount = 2;
      gp.pStages = st;
      gp.pVertexInputState = &vi;
      gp.pInputAssemblyState = &ia;
      gp.pViewportState = &vp;
      gp.pRasterizationState = &rs;
      gp.pMultisampleState = &ms;
      gp.pDepthStencilState = &ds;
      gp.pColorBlendState = &cb;
      gp.pDynamicState = &dyn;
      gp.layout = car_pipe_layout_;
      if (vkCreateGraphicsPipelines(d, r_.pipeline_cache(), 1, &gp, nullptr, &out_p) != VK_SUCCESS) {
        error = "vkCreateGraphicsPipelines (car PBR)";
        return false;
      }
      return true;
    };
    ok = build_car(sof, &fsi_op, false, car_opaque_pipe_) && build_car(sf, &fsi_gl, true, car_glass_pipe_);
  }

  // 4b. Skidmark pipeline (alpha blend, depth write off, subtle depth bias).
  if (ok) {
    const VkSpecializationMapEntry se{0, 0, sizeof(VkBool32)};
    const VkSpecializationInfo ssi{1, &se, sizeof(VkBool32), &lin};
    const VkPipelineShaderStageCreateInfo st[2] = {
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_VERTEX_BIT, skv, "main",
         nullptr},
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_FRAGMENT_BIT, skf, "main",
         &ssi},
    };
    VkVertexInputBindingDescription bind{0, sizeof(MgSkidVertex), VK_VERTEX_INPUT_RATE_VERTEX};
    const VkVertexInputAttributeDescription attrs[4] = {
        {0, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(MgSkidVertex, pos)},
        {1, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(MgSkidVertex, normal)},
        {2, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(MgSkidVertex, uv)},
        {3, 0, VK_FORMAT_R8G8B8A8_UNORM, offsetof(MgSkidVertex, rgba)},
    };
    VkPipelineVertexInputStateCreateInfo vi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    vi.vertexBindingDescriptionCount = 1;
    vi.pVertexBindingDescriptions = &bind;
    vi.vertexAttributeDescriptionCount = 4;
    vi.pVertexAttributeDescriptions = attrs;
    VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    rs.polygonMode = VK_POLYGON_MODE_FILL;
    rs.cullMode = VK_CULL_MODE_NONE;
    rs.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    rs.depthBiasEnable = VK_TRUE;
    rs.depthBiasConstantFactor = r_.reverse_z() ? 1.5f : -1.5f;
    rs.depthBiasSlopeFactor = r_.reverse_z() ? 1.0f : -1.0f;
    rs.lineWidth = 1.0f;
    VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    ms.rasterizationSamples = r_.samples_;
    VkPipelineDepthStencilStateCreateInfo ds{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
    ds.depthTestEnable = VK_TRUE;
    ds.depthWriteEnable = VK_FALSE;
    ds.depthCompareOp = depth_op;
    VkPipelineColorBlendAttachmentState att{};
    att.colorWriteMask =
        VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    att.blendEnable = VK_TRUE;
    att.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
    att.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    att.colorBlendOp = VK_BLEND_OP_ADD;
    att.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    att.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    att.alphaBlendOp = VK_BLEND_OP_ADD;
    VkPipelineColorBlendStateCreateInfo cb{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    cb.attachmentCount = 1;
    cb.pAttachments = &att;
    VkGraphicsPipelineCreateInfo gp{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
    gp.pNext = &rend;
    gp.stageCount = 2;
    gp.pStages = st;
    gp.pVertexInputState = &vi;
    gp.pInputAssemblyState = &ia;
    gp.pViewportState = &vp;
    gp.pRasterizationState = &rs;
    gp.pMultisampleState = &ms;
    gp.pDepthStencilState = &ds;
    gp.pColorBlendState = &cb;
    gp.pDynamicState = &dyn;
    gp.layout = skid_pipe_layout_;
    if (vkCreateGraphicsPipelines(d, r_.pipeline_cache(), 1, &gp, nullptr, &skid_pipe_) != VK_SUCCESS) {
      error = "vkCreateGraphicsPipelines (skid)";
      ok = false;
    }
  }

  // 4c. Particle pipelines (instanced alpha-blended smoke/dust & additive sparks/backfire).
  if (ok) {
    struct PartSpec {
      VkBool32 linear_out;
      VkBool32 reverse_z;
    };
    const PartSpec pspec{lin, revz};
    const VkSpecializationMapEntry pe[2] = {
        {0, offsetof(PartSpec, linear_out), sizeof(VkBool32)},
        {1, offsetof(PartSpec, reverse_z), sizeof(VkBool32)},
    };
    const VkSpecializationInfo psi{2, pe, sizeof(PartSpec), &pspec};
    const VkPipelineShaderStageCreateInfo st[2] = {
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_VERTEX_BIT, ptv, "main",
         nullptr},
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_FRAGMENT_BIT, ptf, "main",
         &psi},
    };
    VkVertexInputBindingDescription bind{0, sizeof(MgParticleGpu), VK_VERTEX_INPUT_RATE_INSTANCE};
    const VkVertexInputAttributeDescription attrs[6] = {
        {0, 0, VK_FORMAT_R32G32B32A32_SFLOAT, offsetof(MgParticleGpu, pos_sx)},
        {1, 0, VK_FORMAT_R32G32B32A32_SFLOAT, offsetof(MgParticleGpu, vel_sy)},
        {2, 0, VK_FORMAT_R32G32B32A32_SFLOAT, offsetof(MgParticleGpu, uv_rect)},
        {3, 0, VK_FORMAT_R32G32B32A32_SFLOAT, offsetof(MgParticleGpu, color)},
        {4, 0, VK_FORMAT_R32G32B32A32_SFLOAT, offsetof(MgParticleGpu, light)},
        {5, 0, VK_FORMAT_R32G32B32A32_SFLOAT, offsetof(MgParticleGpu, extra)},
    };
    VkPipelineVertexInputStateCreateInfo vi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    vi.vertexBindingDescriptionCount = 1;
    vi.pVertexBindingDescriptions = &bind;
    vi.vertexAttributeDescriptionCount = 6;
    vi.pVertexAttributeDescriptions = attrs;
    VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    rs.polygonMode = VK_POLYGON_MODE_FILL;
    rs.cullMode = VK_CULL_MODE_NONE;
    rs.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    rs.lineWidth = 1.0f;
    VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    ms.rasterizationSamples = r_.samples_;
    VkPipelineDepthStencilStateCreateInfo ds{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
    ds.depthTestEnable = VK_TRUE;
    ds.depthWriteEnable = VK_FALSE;
    ds.depthCompareOp = depth_op;

    auto build_part = [&](bool additive, VkPipeline& out_p) -> bool {
      VkPipelineColorBlendAttachmentState att{};
      att.colorWriteMask =
          VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
      att.blendEnable = VK_TRUE;
      att.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
      att.dstColorBlendFactor = additive ? VK_BLEND_FACTOR_ONE : VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
      att.colorBlendOp = VK_BLEND_OP_ADD;
      att.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
      att.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
      att.alphaBlendOp = VK_BLEND_OP_ADD;
      VkPipelineColorBlendStateCreateInfo cb{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
      cb.attachmentCount = 1;
      cb.pAttachments = &att;
      VkGraphicsPipelineCreateInfo gp{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
      gp.pNext = &rend;
      gp.stageCount = 2;
      gp.pStages = st;
      gp.pVertexInputState = &vi;
      gp.pInputAssemblyState = &ia;
      gp.pViewportState = &vp;
      gp.pRasterizationState = &rs;
      gp.pMultisampleState = &ms;
      gp.pDepthStencilState = &ds;
      gp.pColorBlendState = &cb;
      gp.pDynamicState = &dyn;
      gp.layout = particle_pipe_layout_;
      if (vkCreateGraphicsPipelines(d, r_.pipeline_cache(), 1, &gp, nullptr, &out_p) != VK_SUCCESS) {
        error = "vkCreateGraphicsPipelines (particle)";
        return false;
      }
      return true;
    };
    ok = build_part(false, particle_alpha_pipe_) && build_part(true, particle_add_pipe_);
  }

  // 4d. Analytical under-car soft contact AO shadow pipeline (contact_shadow.vert / contact_shadow.frag).
  if (ok) {
    VkPushConstantRange cspcr{VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0,
                              sizeof(MgContactShadowPush)};
    VkPipelineLayoutCreateInfo cspli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    cspli.setLayoutCount = 1;
    cspli.pSetLayouts = &world_frame_layout_;
    cspli.pushConstantRangeCount = 1;
    cspli.pPushConstantRanges = &cspcr;
    if (vkCreatePipelineLayout(d, &cspli, nullptr, &contact_shadow_pipe_layout_) != VK_SUCCESS) {
      error = "vkCreatePipelineLayout (contact_shadow)";
      ok = false;
    }
  }
  if (ok) {
    VkShaderModule csv = VK_NULL_HANDLE, csf = VK_NULL_HANDLE;
    if (!make_mod(kContact_shadow_vert_spv, sizeof(kContact_shadow_vert_spv), csv) ||
        !make_mod(kContact_shadow_frag_spv, sizeof(kContact_shadow_frag_spv), csf)) {
      if (csv) vkDestroyShaderModule(d, csv, nullptr);
      if (csf) vkDestroyShaderModule(d, csf, nullptr);
      ok = false;
    } else {
      const VkPipelineShaderStageCreateInfo st[2] = {
          {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_VERTEX_BIT, csv, "main",
           nullptr},
          {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_FRAGMENT_BIT, csf, "main",
           nullptr},
      };
      VkPipelineVertexInputStateCreateInfo empty_vi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
      VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
      rs.polygonMode = VK_POLYGON_MODE_FILL;
      rs.cullMode = VK_CULL_MODE_NONE;
      rs.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
      rs.depthBiasEnable = VK_TRUE;
      rs.lineWidth = 1.0f;
      VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
      ms.rasterizationSamples = r_.samples_;
      VkPipelineDepthStencilStateCreateInfo ds{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
      ds.depthTestEnable = VK_TRUE;
      ds.depthWriteEnable = VK_FALSE;
      ds.depthCompareOp = depth_op;
      VkPipelineColorBlendAttachmentState att{};
      att.colorWriteMask =
          VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
      att.blendEnable = VK_TRUE;
      att.srcColorBlendFactor = VK_BLEND_FACTOR_ZERO;
      att.dstColorBlendFactor = VK_BLEND_FACTOR_SRC_COLOR;
      att.colorBlendOp = VK_BLEND_OP_ADD;
      att.srcAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
      att.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
      att.alphaBlendOp = VK_BLEND_OP_ADD;
      VkPipelineColorBlendStateCreateInfo cb{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
      cb.attachmentCount = 1;
      cb.pAttachments = &att;
      const VkDynamicState cs_dyn_states[3] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR,
                                               VK_DYNAMIC_STATE_DEPTH_BIAS};
      VkPipelineDynamicStateCreateInfo cs_dyn{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
      cs_dyn.dynamicStateCount = 3;
      cs_dyn.pDynamicStates = cs_dyn_states;
      VkGraphicsPipelineCreateInfo gp{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
      gp.pNext = &rend;
      gp.stageCount = 2;
      gp.pStages = st;
      gp.pVertexInputState = &empty_vi;
      gp.pInputAssemblyState = &ia;
      gp.pViewportState = &vp;
      gp.pRasterizationState = &rs;
      gp.pMultisampleState = &ms;
      gp.pDepthStencilState = &ds;
      gp.pColorBlendState = &cb;
      gp.pDynamicState = &cs_dyn;
      gp.layout = contact_shadow_pipe_layout_;
      if (vkCreateGraphicsPipelines(d, r_.pipeline_cache(), 1, &gp, nullptr, &contact_shadow_pipe_) != VK_SUCCESS) {
        error = "vkCreateGraphicsPipelines (contact_shadow)";
        ok = false;
      }
      vkDestroyShaderModule(d, csv, nullptr);
      vkDestroyShaderModule(d, csf, nullptr);
    }
  }

  for (VkShaderModule m : {sv, sof, sf, skv, skf, ptv, ptf}) {
    if (m) vkDestroyShaderModule(d, m, nullptr);
  }
  if (!ok) return false;

  // 5. Upload procedural skid & particle textures + descriptor sets + mapped dynamic vertex buffers.
  if (!upload_rgba_image({make_mg_skid_texture(64, false)}, true, skid_asphalt_tex_, error) ||
      !upload_rgba_image({make_mg_skid_texture(64, true)}, true, skid_rut_tex_, error) ||
      !upload_rgba_image({make_mg_particle_atlas(64)}, true, particle_atlas_tex_, error)) {
    return false;
  }

  auto alloc_and_bind_1 = [&](VkDescriptorSetLayout lay, VkImageView view, VkDescriptorSet& out) -> bool {
    VkDescriptorSetAllocateInfo ai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
    ai.descriptorPool = pool_;
    ai.descriptorSetCount = 1;
    ai.pSetLayouts = &lay;
    if (vkAllocateDescriptorSets(d, &ai, &out) != VK_SUCCESS) {
      error = "vkAllocateDescriptorSets (vfx)";
      return false;
    }
    VkDescriptorImageInfo ii{sampler_, view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, out, 0, 0, 1,
                           VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, &ii, nullptr, nullptr};
    vkUpdateDescriptorSets(d, 1, &w, 0, nullptr);
    return true;
  };
  if (!alloc_and_bind_1(skid_tex_layout_, skid_asphalt_tex_.view, skid_asphalt_set_) ||
      !alloc_and_bind_1(skid_tex_layout_, skid_rut_tex_.view, skid_rut_set_) ||
      !alloc_and_bind_1(skid_tex_layout_, dummy_white_.view, racing_line_set_)) {
    return false;
  }
  {
    VkDescriptorSetAllocateInfo ai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
    ai.descriptorPool = pool_;
    ai.descriptorSetCount = 1;
    ai.pSetLayouts = &particle_tex_layout_;
    if (vkAllocateDescriptorSets(d, &ai, &particle_tex_set_) != VK_SUCCESS) {
      error = "vkAllocateDescriptorSets (particle)";
      return false;
    }
    VkDescriptorImageInfo ii[2] = {
        {sampler_, particle_atlas_tex_.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL},
        {sampler_, dummy_white_.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL},
    };
    VkWriteDescriptorSet w[2] = {
        {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, particle_tex_set_, 0, 0, 1,
         VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, &ii[0], nullptr, nullptr},
        {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, particle_tex_set_, 1, 0, 1,
         VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, &ii[1], nullptr, nullptr},
    };
    vkUpdateDescriptorSets(d, 2, w, 0, nullptr);
  }

  auto make_dyn_vb = [&](VkDeviceSize bytes, Renderer::Buffer& buf, void** mapped) -> bool {
    if (!r_.create_buffer(bytes, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                          VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, buf)) {
      error = "create dynamic VFX VB failed";
      return false;
    }
    if (vmaMapMemory(r_.allocator_, buf.allocation, mapped) != VK_SUCCESS) {
      error = "vmaMapMemory VFX VB failed";
      return false;
    }
    return true;
  };
  if (!make_dyn_vb(VkDeviceSize(kMaxMgSkidVerts) * sizeof(MgSkidVertex), skid_asphalt_vb_, &skid_asphalt_mapped_) ||
      !make_dyn_vb(VkDeviceSize(kMaxMgSkidVerts) * sizeof(MgSkidVertex), skid_rut_vb_, &skid_rut_mapped_) ||
      !make_dyn_vb(VkDeviceSize(kMaxMgSkidVerts) * sizeof(MgSkidVertex), racing_line_vb_, &racing_line_mapped_) ||
      !make_dyn_vb(VkDeviceSize(kMaxMgSkidVerts) * sizeof(MgSkidVertex), gps_ribbon_vb_, &gps_ribbon_mapped_) ||
      !make_dyn_vb(VkDeviceSize(kMaxMgParticles) * sizeof(MgParticleGpu), particle_alpha_vb_, &particle_alpha_mapped_) ||
      !make_dyn_vb(VkDeviceSize(kMaxMgParticles) * sizeof(MgParticleGpu), particle_add_vb_, &particle_add_mapped_)) {
    return false;
  }

  // 6. Build reusable FH2 Bonus Board, Festival Banner, Showcase Rival, Speed Trap & Checkpoint Arch props.
  {
    std::vector<Vertex> bv;
    std::vector<uint32_t> bi;
    std::vector<fh1::RgbaImage> btex;
    build_bonus_board_mesh(false, bv, bi, btex);
    std::string berr;
    (void)upload_mesh(bv, bi, btex, board_xp_mesh_, berr);
    build_bonus_board_mesh(true, bv, bi, btex);
    (void)upload_mesh(bv, bi, btex, board_ft_mesh_, berr);
    build_festival_banner_mesh(false, bv, bi, btex);
    (void)upload_mesh(bv, bi, btex, banner_orange_mesh_, berr);
    build_festival_banner_mesh(true, bv, bi, btex);
    (void)upload_mesh(bv, bi, btex, banner_cyan_mesh_, berr);
    build_showcase_rival_mesh(bv, bi, btex);
    (void)upload_mesh(bv, bi, btex, showcase_rival_mesh_, berr);
    build_speed_trap_mesh(bv, bi, btex);
    (void)upload_mesh(bv, bi, btex, speed_trap_mesh_, berr);
    build_checkpoint_pylon_mesh(bv, bi, btex);
    (void)upload_mesh(bv, bi, btex, checkpoint_pylon_mesh_, berr);
    build_checkpoint_finish_bar_mesh(bv, bi, btex);
    (void)upload_mesh(bv, bi, btex, checkpoint_finish_bar_mesh_, berr);
  }
  return true;
}

bool MultiGameGpuHost::init_ocean_resources(std::string& error) {
  // 1. Build tileable dual-scroll wave normal maps (128x128 mipmapped UNORM) & bind world_mat_layout_ set.
  if (!upload_rgba_image(make_ocean_wave_normal_mipchain(128, 0), /*srgb=*/false, ocean_normal_a_, error)) {
    return false;
  }
  if (!upload_rgba_image(make_ocean_wave_normal_mipchain(128, 1), /*srgb=*/false, ocean_normal_b_, error)) {
    return false;
  }

  VkDescriptorSetAllocateInfo dsai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
  dsai.descriptorPool = pool_;
  dsai.descriptorSetCount = 1;
  dsai.pSetLayouts = &world_mat_layout_;
  if (vkAllocateDescriptorSets(r_.device_, &dsai, &ocean_mat_set_) != VK_SUCCESS) {
    error = "vkAllocateDescriptorSets (ocean mat)";
    return false;
  }
  VkDescriptorImageInfo imgs[8]{};
  VkWriteDescriptorSet writes[8]{};
  const VkImageView views[8] = {
      dummy_white_.view,      // 0: albedo
      ocean_normal_b_.view,   // 1: layer_b (secondary cross-swell water normal)
      dummy_black_.view,      // 2: splat_map
      dummy_black_.view,      // 3: light_map
      ocean_normal_a_.view,   // 4: normal_map (primary wave normal)
      dummy_white_.view,      // 5: ao_map
      dummy_black_.view,      // 6: layer_c
      dummy_white_.view,      // 7: spec_map
  };
  for (uint32_t b = 0; b < 8; ++b) {
    imgs[b] = {sampler_, views[b], VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    writes[b] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
    writes[b].dstSet = ocean_mat_set_;
    writes[b].dstBinding = b;
    writes[b].descriptorCount = 1;
    writes[b].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    writes[b].pImageInfo = &imgs[b];
  }
  vkUpdateDescriptorSets(r_.device_, 8, writes, 0, nullptr);

  // 2. Build 32x32 subdivided ocean plane spanning [-3500m..+3500m] in X and Z (local Y = 0).
  //    uv0 = (x/200, z/200) -> world_frag's 50x & 30x wave tilings repeat every 4.0m & 6.667m,
  //    making 200m camera-following snaps an exact integer number of periods (50 & 30) with zero swim.
  constexpr int kGrid = 32;
  constexpr float kHalfSpan = 3500.0f;
  constexpr float kStep = (2.0f * kHalfSpan) / float(kGrid);
  std::vector<WorldVertex> verts;
  std::vector<uint32_t> indices;
  verts.reserve(size_t(kGrid + 1) * size_t(kGrid + 1));
  indices.reserve(size_t(kGrid) * size_t(kGrid) * 6u);

  for (int iz = 0; iz <= kGrid; ++iz) {
    const float z = -kHalfSpan + float(iz) * kStep;
    for (int ix = 0; ix <= kGrid; ++ix) {
      const float x = -kHalfSpan + float(ix) * kStep;
      world::WorldVisualVertex wvv{};
      wvv.pos = {x, 0.0f, z};
      wvv.normal = {0.0f, 1.0f, 0.0f};
      wvv.uv0 = {x * 0.005f, z * 0.005f};
      wvv.uv1 = {x * 0.005f, z * 0.005f};
      // R=0 (flat horizon depth, no vertex lift), G=128 (~0.50 base alpha for Fresnel over deep body),
      // B=255, A=128 (non-fallback water attributes).
      wvv.rgba = 0x80FF8000u;
      verts.push_back(pack_world_vertex(wvv));
    }
  }
  const uint32_t row_stride = uint32_t(kGrid + 1);
  for (int iz = 0; iz < kGrid; ++iz) {
    for (int ix = 0; ix < kGrid; ++ix) {
      const uint32_t i0 = uint32_t(iz) * row_stride + uint32_t(ix);
      const uint32_t i1 = i0 + 1u;
      const uint32_t i2 = i0 + row_stride;
      const uint32_t i3 = i2 + 1u;
      indices.insert(indices.end(), {i0, i2, i1, i1, i2, i3});
    }
  }
  return upload_world_chunk(verts.data(), verts.size(), indices, ocean_mat_set_, {-kHalfSpan, -1.0f, -kHalfSpan},
                            {kHalfSpan, 1.0f, kHalfSpan}, {1.0f, 1.0f, 1.0f, 1.0f},
                            kWfWater | kWfNormalMap | kWfWaterNormalB, /*pass=*/2, /*cast_shadow=*/false, 0,
                            ocean_mesh_, error);
}

bool MultiGameGpuHost::init_rearview_mirror(std::string& error) {
  mirror_ready_ = false;
  if (!r_.device_ || !r_.set_layout_) {
    error = "Renderer not ready for rearview mirror RTT";
    return false;
  }

  // 1. Offscreen 512x128 color + optional MSAA color + depth targets matching scene_format()/samples_.
  if (!r_.create_image(kMirrorWidth, kMirrorHeight, 1, r_.scene_format(), VK_SAMPLE_COUNT_1_BIT,
                       VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_ASPECT_COLOR_BIT,
                       mirror_resolved_)) {
    error = "create rearview mirror resolved color image failed";
    return false;
  }
  if (r_.samples_ > VK_SAMPLE_COUNT_1_BIT) {
    if (!r_.create_image(kMirrorWidth, kMirrorHeight, 1, r_.scene_format(), r_.samples_,
                         VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, VK_IMAGE_ASPECT_COLOR_BIT, mirror_msaa_color_)) {
      error = "create rearview mirror MSAA color image failed";
      return false;
    }
  }
  if (!r_.create_image(kMirrorWidth, kMirrorHeight, 1, r_.depth_format_, r_.samples_,
                       VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_IMAGE_ASPECT_DEPTH_BIT, mirror_depth_)) {
    error = "create rearview mirror depth image failed";
    return false;
  }

  // 2. Clamp-to-edge linear sampler so mirror borders never bleed opposite edges at any resolution.
  VkSamplerCreateInfo msi{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
  msi.magFilter = VK_FILTER_LINEAR;
  msi.minFilter = VK_FILTER_LINEAR;
  msi.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
  msi.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
  msi.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
  msi.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
  msi.maxAnisotropy = 1.0f;
  msi.maxLod = 0.0f;
  if (vkCreateSampler(r_.device_, &msi, nullptr, &mirror_sampler_) != VK_SUCCESS) {
    error = "vkCreateSampler (rearview mirror) failed";
    return false;
  }

  // 3. Descriptor set bound to r_.set_layout_ (car.frag set=0 binding=0) sampling mirror_resolved_.
  VkDescriptorSetAllocateInfo dsai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
  dsai.descriptorPool = pool_;
  dsai.descriptorSetCount = 1;
  dsai.pSetLayouts = &r_.set_layout_;
  if (vkAllocateDescriptorSets(r_.device_, &dsai, &mirror_quad_dset_) != VK_SUCCESS) {
    error = "vkAllocateDescriptorSets (rearview mirror quad) failed";
    return false;
  }
  VkDescriptorImageInfo di{mirror_sampler_, mirror_resolved_.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
  VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
  w.dstSet = mirror_quad_dset_;
  w.dstBinding = 0;
  w.descriptorCount = 1;
  w.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
  w.pImageInfo = &di;
  vkUpdateDescriptorSets(r_.device_, 1, &w, 0, nullptr);

  // 4. Reusable NDC screen-space quad VB (persistently mapped for zero-stall rect updates) + IB.
  if (!r_.create_buffer(4 * sizeof(Vertex), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, mirror_quad_vb_)) {
    error = "create rearview mirror quad VB failed";
    return false;
  }
  if (vmaMapMemory(r_.allocator_, mirror_quad_vb_.allocation, &mirror_quad_vb_mapped_) != VK_SUCCESS) {
    error = "vmaMapMemory rearview mirror quad VB failed";
    return false;
  }
  update_mirror_quad_verts();

  if (!r_.create_buffer(6 * sizeof(uint32_t), VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
                        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, mirror_quad_ib_)) {
    error = "create rearview mirror quad IB failed";
    return false;
  }
  {
    // TL -> BL -> BR -> TR with {0,1,2, 0,2,3} is CCW front-facing in Vulkan Y-down NDC.
    const uint32_t indices[6] = {0u, 1u, 2u, 0u, 2u, 3u};
    void* ib_mapped = nullptr;
    if (vmaMapMemory(r_.allocator_, mirror_quad_ib_.allocation, &ib_mapped) != VK_SUCCESS) {
      error = "vmaMapMemory rearview mirror quad IB failed";
      return false;
    }
    std::memcpy(ib_mapped, indices, sizeof(indices));
    vmaUnmapMemory(r_.allocator_, mirror_quad_ib_.allocation);
  }

  mirror_ready_ = true;
  return true;
}

void MultiGameGpuHost::update_mirror_quad_verts() {
  if (!mirror_quad_vb_mapped_) return;
  const float x0 = mirror_ndc_rect_[0];  // left   (e.g. -0.28125)
  const float y0 = mirror_ndc_rect_[1];  // top    (e.g. -0.96111, Vulkan NDC Y-down)
  const float x1 = mirror_ndc_rect_[2];  // right  (e.g. +0.28125)
  const float y1 = mirror_ndc_rect_[3];  // bottom (e.g. -0.71111)
  const float z = r_.reverse_z() ? 0.9998f : 0.0002f;
  // Optical rearview mirror orientation: left edge u=1.0, right edge u=0.0, top v=0.0, bottom v=1.0.
  // v_normal=(0,1,0), v_extra=(0.875, kTextured) yields unlit ~1.0x passthrough in car.frag.
  const Vertex verts[4] = {
      {{x0, y0, z}, {0.0f, 1.0f, 0.0f}, {1.0f, 0.0f}, 0.875f, float(MaterialKind::kTextured)},  // 0: TL
      {{x0, y1, z}, {0.0f, 1.0f, 0.0f}, {1.0f, 1.0f}, 0.875f, float(MaterialKind::kTextured)},  // 1: BL
      {{x1, y1, z}, {0.0f, 1.0f, 0.0f}, {0.0f, 1.0f}, 0.875f, float(MaterialKind::kTextured)},  // 2: BR
      {{x1, y0, z}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f}, 0.875f, float(MaterialKind::kTextured)},  // 3: TR
  };
  std::memcpy(mirror_quad_vb_mapped_, verts, sizeof(verts));
}

void MultiGameGpuHost::set_rearview_mirror(bool enabled, const float mirror_vp[16],
                                           const std::array<float, 3>& mirror_eye,
                                           const std::array<float, 4>& ndc_rect) {
  mirror_enabled_ = enabled && (mirror_vp != nullptr);
  if (mirror_vp) {
    std::memcpy(mirror_vp_, mirror_vp, sizeof(mirror_vp_));
  }
  mirror_eye_ = mirror_eye;
  if (ndc_rect != mirror_ndc_rect_) {
    mirror_ndc_rect_ = ndc_rect;
    update_mirror_quad_verts();
  }
}

bool MultiGameGpuHost::allocate_car_mat_set(VkImageView slot0_view, VkDescriptorSet& out_set, std::string& error) {
  VkDescriptorSetAllocateInfo ai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
  ai.descriptorPool = pool_;
  ai.descriptorSetCount = 1;
  ai.pSetLayouts = &car_mat_layout_;
  if (vkAllocateDescriptorSets(r_.device_, &ai, &out_set) != VK_SUCCESS) {
    error = "vkAllocateDescriptorSets (car_mat)";
    return false;
  }
  VkImageView v0 = slot0_view ? slot0_view : dummy_white_.view;
  VkDescriptorImageInfo imgs[5] = {
      {sampler_, v0, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL},                // 0: slot0
      {sampler_, v0, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL},                // 1: slot1
      {sampler_, dummy_black_.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL}, // 2: livery
      {sampler_, dummy_normal_.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL},// 3: normal_map
      {sampler_, dummy_black_.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL}, // 4: damage_map
  };
  VkWriteDescriptorSet w[5]{};
  for (uint32_t b = 0; b < 5; ++b) {
    w[b] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, out_set, b, 0, 1,
            VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, &imgs[b], nullptr, nullptr};
  }
  vkUpdateDescriptorSets(r_.device_, 5, w, 0, nullptr);
  return true;
}

bool MultiGameGpuHost::upload_pbr_car_mesh(const void* car_verts, size_t vert_count,
                                           const std::vector<uint32_t>& indices,
                                           std::vector<CarSubDraw> opaque_draws, std::vector<CarSubDraw> glass_draws,
                                           const std::array<float, 3>& pivot, PbrCarMesh& out, std::string& error) {
  destroy_pbr_car_mesh(out);
  if (vert_count == 0 || indices.empty()) return true;
  const VkDeviceSize vb_bytes = vert_count * sizeof(MgCarVertex);
  const VkDeviceSize ib_bytes = indices.size() * sizeof(uint32_t);
  if (!r_.create_buffer(vb_bytes, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, out.vb) ||
      !r_.create_buffer(ib_bytes, VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, out.ib)) {
    destroy_pbr_car_mesh(out);
    error = "failed to allocate PBR car buffers";
    return false;
  }
  Renderer::Buffer staging;
  if (!r_.create_buffer(vb_bytes + ib_bytes, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, staging)) {
    destroy_pbr_car_mesh(out);
    error = "failed to allocate PBR car staging buffer";
    return false;
  }
  void* mapped = nullptr;
  vmaMapMemory(r_.allocator_, staging.allocation, &mapped);
  std::memcpy(mapped, car_verts, size_t(vb_bytes));
  std::memcpy(static_cast<uint8_t*>(mapped) + vb_bytes, indices.data(), size_t(ib_bytes));
  vmaUnmapMemory(r_.allocator_, staging.allocation);

  const bool copy_ok = r_.submit_once([&](VkCommandBuffer cmd) {
    VkBufferCopy vc{0, 0, vb_bytes};
    vkCmdCopyBuffer(cmd, staging.buffer, out.vb.buffer, 1, &vc);
    VkBufferCopy ic{vb_bytes, 0, ib_bytes};
    vkCmdCopyBuffer(cmd, staging.buffer, out.ib.buffer, 1, &ic);
  });
  r_.destroy_buffer(staging);
  if (!copy_ok) {
    destroy_pbr_car_mesh(out);
    error = "PBR car buffer copy failed";
    return false;
  }
  out.opaque_draws = std::move(opaque_draws);
  out.glass_draws = std::move(glass_draws);
  out.pivot = pivot;
  return true;
}

void MultiGameGpuHost::destroy_pbr_car_mesh(PbrCarMesh& m) {
  if (r_.device_) {
    r_.destroy_buffer(m.vb);
    r_.destroy_buffer(m.ib);
  }
  m.opaque_draws.clear();
  m.glass_draws.clear();
  m.pivot = {0.0f, 0.0f, 0.0f};
}

void MultiGameGpuHost::set_vfx(std::span<const world::SkidVertex> asphalt_skids,
                               std::span<const world::SkidVertex> rut_skids,
                               std::span<const world::ParticleSprite> alpha_particles,
                               std::span<const world::ParticleSprite> add_particles) {
  auto copy_skids = [](std::span<const world::SkidVertex> src, void* dst, uint32_t& count) {
    count = 0;
    if (!dst || src.empty()) return;
    const size_t n = std::min<size_t>(src.size(), kMaxMgSkidVerts);
    auto* out = static_cast<MgSkidVertex*>(dst);
    for (size_t i = 0; i < n; ++i) {
      out[i].pos[0] = src[i].pos[0];
      out[i].pos[1] = src[i].pos[1];
      out[i].pos[2] = src[i].pos[2];
      out[i].normal[0] = src[i].normal[0];
      out[i].normal[1] = src[i].normal[1];
      out[i].normal[2] = src[i].normal[2];
      out[i].uv[0] = src[i].uv[0];
      out[i].uv[1] = src[i].uv[1];
      out[i].rgba[0] = src[i].rgba[0];
      out[i].rgba[1] = src[i].rgba[1];
      out[i].rgba[2] = src[i].rgba[2];
      out[i].rgba[3] = src[i].rgba[3];
    }
    count = uint32_t(n);
  };
  copy_skids(asphalt_skids, skid_asphalt_mapped_, skid_asphalt_count_);
  copy_skids(rut_skids, skid_rut_mapped_, skid_rut_count_);

  auto copy_parts = [](std::span<const world::ParticleSprite> src, void* dst, uint32_t& count) {
    count = 0;
    if (!dst || src.empty()) return;
    const size_t n = std::min<size_t>(src.size(), kMaxMgParticles);
    auto* out = static_cast<MgParticleGpu*>(dst);
    for (size_t i = 0; i < n; ++i) {
      const auto& s = src[i];
      out[i].pos_sx[0] = s.pos[0];
      out[i].pos_sx[1] = s.pos[1];
      out[i].pos_sx[2] = s.pos[2];
      out[i].pos_sx[3] = s.size_x;
      out[i].vel_sy[0] = s.vel[0];
      out[i].vel_sy[1] = s.vel[1];
      out[i].vel_sy[2] = s.vel[2];
      out[i].vel_sy[3] = s.size_y;
      out[i].uv_rect[0] = 0.0f;
      out[i].uv_rect[1] = 0.0f;
      out[i].uv_rect[2] = 1.0f;
      out[i].uv_rect[3] = 1.0f;
      out[i].color[0] = s.rgba[0];
      out[i].color[1] = s.rgba[1];
      out[i].color[2] = s.rgba[2];
      out[i].color[3] = s.rgba[3];
      out[i].light[0] = s.light_influence[0];
      out[i].light[1] = s.light_influence[1];
      out[i].light[2] = s.light_influence[2];
      out[i].light[3] = s.light_influence[3];
      out[i].extra[0] = s.spin_rad;
      out[i].extra[1] = s.soft_depth_m;
      out[i].extra[2] = s.headlight_power;
      uint32_t fl = (s.velocity_aligned ? 1u : 0u) | (s.additive ? 2u : 0u) | (55u << 8u);
      out[i].extra[3] = float(fl);
    }
    count = uint32_t(n);
  };
  copy_parts(alpha_particles, particle_alpha_mapped_, particle_alpha_count_);
  copy_parts(add_particles, particle_add_mapped_, particle_add_count_);
}

void MultiGameGpuHost::set_racing_line(std::span<const world::SkidVertex> line_tris) {
  racing_line_count_ = 0;
  if (!racing_line_mapped_ || line_tris.empty()) return;
  const size_t n = std::min<size_t>(line_tris.size(), kMaxMgSkidVerts);
  auto* out = static_cast<MgSkidVertex*>(racing_line_mapped_);
  for (size_t i = 0; i < n; ++i) {
    out[i].pos[0] = line_tris[i].pos[0];
    out[i].pos[1] = line_tris[i].pos[1];
    out[i].pos[2] = line_tris[i].pos[2];
    out[i].normal[0] = line_tris[i].normal[0];
    out[i].normal[1] = line_tris[i].normal[1];
    out[i].normal[2] = line_tris[i].normal[2];
    out[i].uv[0] = line_tris[i].uv[0];
    out[i].uv[1] = line_tris[i].uv[1];
    out[i].rgba[0] = line_tris[i].rgba[0];
    out[i].rgba[1] = line_tris[i].rgba[1];
    out[i].rgba[2] = line_tris[i].rgba[2];
    out[i].rgba[3] = line_tris[i].rgba[3];
  }
  racing_line_count_ = uint32_t(n);
}

void MultiGameGpuHost::set_gps_ribbon(std::span<const world::SkidVertex> gps_tris) {
  gps_ribbon_count_ = 0;
  if (!gps_ribbon_mapped_ || gps_tris.empty()) return;
  const size_t n = std::min<size_t>(gps_tris.size(), kMaxMgSkidVerts);
  auto* out = static_cast<MgSkidVertex*>(gps_ribbon_mapped_);
  for (size_t i = 0; i < n; ++i) {
    out[i].pos[0] = gps_tris[i].pos[0];
    out[i].pos[1] = gps_tris[i].pos[1];
    out[i].pos[2] = gps_tris[i].pos[2];
    out[i].normal[0] = gps_tris[i].normal[0];
    out[i].normal[1] = gps_tris[i].normal[1];
    out[i].normal[2] = gps_tris[i].normal[2];
    out[i].uv[0] = gps_tris[i].uv[0];
    out[i].uv[1] = gps_tris[i].uv[1];
    out[i].rgba[0] = gps_tris[i].rgba[0];
    out[i].rgba[1] = gps_tris[i].rgba[1];
    out[i].rgba[2] = gps_tris[i].rgba[2];
    out[i].rgba[3] = gps_tris[i].rgba[3];
  }
  gps_ribbon_count_ = uint32_t(n);
}

void MultiGameGpuHost::set_checkpoints(std::span<const CheckpointArchGpuPose> checkpoints) {
  frame_checkpoints_.assign(checkpoints.begin(), checkpoints.end());
}

void MultiGameGpuHost::set_bonus_boards(std::span<const BonusBoardPose> boards) {
  frame_boards_.assign(boards.begin(), boards.end());
}

void MultiGameGpuHost::set_festival_banners(std::span<const FestivalBannerGpuPose> banners) {
  frame_banners_.assign(banners.begin(), banners.end());
}

void MultiGameGpuHost::set_showcase_rival(const ShowcaseRivalGpuPose& rival) {
  frame_showcase_rival_ = rival;
}

void MultiGameGpuHost::set_ocean_plane(bool enabled, float sea_level_y, std::array<float, 3> deep_color) {
  ocean_enabled_ = enabled;
  ocean_sea_level_y_ = std::isfinite(sea_level_y) ? sea_level_y : 0.0f;
  for (size_t i = 0; i < 3; ++i) {
    ocean_deep_color_[i] = std::isfinite(deep_color[i]) ? std::clamp(deep_color[i], 0.0f, 1.0f) : 0.0f;
  }
}

void MultiGameGpuHost::set_speed_traps(std::span<const SpeedTrapGpuPose> traps) {
  frame_speed_traps_.assign(traps.begin(), traps.end());
}

void MultiGameGpuHost::set_regional_grading(const RegionalGradingParams& grading) {
  regional_grading_ = grading;
  for (size_t i = 0; i < 3; ++i) {
    if (!std::isfinite(regional_grading_.tint_rgb[i])) regional_grading_.tint_rgb[i] = 1.0f;
    if (!std::isfinite(regional_grading_.fog_rgb[i])) regional_grading_.fog_rgb[i] = 0.8f;
  }
  if (!std::isfinite(regional_grading_.fog_density)) regional_grading_.fog_density = 1.0f;
  if (!std::isfinite(regional_grading_.warmth)) regional_grading_.warmth = 0.0f;
  if (!std::isfinite(regional_grading_.saturation)) regional_grading_.saturation = 1.0f;
}

void MultiGameGpuHost::set_disc_color_luts(std::span<const uint8_t> day_lut_16_rgba,
                                           std::span<const uint8_t> night_lut_16_rgba) {
  constexpr size_t kExpectedBytes = world::ColorLut16::kByteSize;
  if (day_lut_16_rgba.size() == kExpectedBytes) {
    disc_day_lut_.assign(day_lut_16_rgba.begin(), day_lut_16_rgba.end());
  } else {
    disc_day_lut_.clear();
  }
  if (night_lut_16_rgba.size() == kExpectedBytes) {
    disc_night_lut_.assign(night_lut_16_rgba.begin(), night_lut_16_rgba.end());
  } else {
    disc_night_lut_.clear();
  }
  disc_luts_dirty_ = true;
  last_lut_night_blend_ = -1.0f;
}

bool MultiGameGpuHost::set_car_livery_rgba(size_t asset_index, std::span<const uint8_t> rgba, uint32_t width,
                                           uint32_t height, std::string& error) {
  if (asset_index >= cars_.size() || width == 0 || height == 0 || rgba.size() < size_t(width) * size_t(height) * 4u) {
    error = "invalid car livery upload arguments";
    return false;
  }
  r_.wait_idle();
  auto& asset = cars_[asset_index];
  r_.destroy_image(asset.livery_tex);
  asset.has_custom_livery = false;

  // Build mip chain down to 1x1 so custom vinyl decals stay anti-aliased at distance.
  std::vector<fh1::RgbaImage> levels;
  fh1::RgbaImage base{};
  base.width = width;
  base.height = height;
  base.rgba.assign(rgba.begin(), rgba.begin() + ptrdiff_t(size_t(width) * size_t(height) * 4u));
  levels.push_back(std::move(base));
  while (levels.back().width > 1u || levels.back().height > 1u) {
    const auto& prev = levels.back();
    const uint32_t nw = std::max(1u, prev.width >> 1u);
    const uint32_t nh = std::max(1u, prev.height >> 1u);
    fh1::RgbaImage next{};
    next.width = nw;
    next.height = nh;
    next.rgba.resize(size_t(nw) * size_t(nh) * 4u);
    for (uint32_t y = 0; y < nh; ++y) {
      const uint32_t sy0 = std::min(y * 2u, prev.height - 1u);
      const uint32_t sy1 = std::min(y * 2u + 1u, prev.height - 1u);
      for (uint32_t x = 0; x < nw; ++x) {
        const uint32_t sx0 = std::min(x * 2u, prev.width - 1u);
        const uint32_t sx1 = std::min(x * 2u + 1u, prev.width - 1u);
        const uint8_t* p00 = &prev.rgba[(size_t(sy0) * prev.width + sx0) * 4u];
        const uint8_t* p10 = &prev.rgba[(size_t(sy0) * prev.width + sx1) * 4u];
        const uint8_t* p01 = &prev.rgba[(size_t(sy1) * prev.width + sx0) * 4u];
        const uint8_t* p11 = &prev.rgba[(size_t(sy1) * prev.width + sx1) * 4u];
        uint8_t* dst = &next.rgba[(size_t(y) * nw + x) * 4u];
        for (int c = 0; c < 4; ++c) {
          dst[c] = uint8_t((uint32_t(p00[c]) + p10[c] + p01[c] + p11[c] + 2u) >> 2u);
        }
      }
    }
    levels.push_back(std::move(next));
  }

  if (!upload_rgba_image(levels, /*srgb=*/true, asset.livery_tex, error)) return false;
  if (asset.body_mat_set) {
    VkDescriptorImageInfo di{sampler_, asset.livery_tex.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, asset.body_mat_set, 2, 0, 1,
                           VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, &di, nullptr, nullptr};
    vkUpdateDescriptorSets(r_.device_, 1, &w, 0, nullptr);
  }
  asset.has_custom_livery = true;
  return true;
}

void MultiGameGpuHost::clear_car_livery(size_t asset_index) {
  if (asset_index >= cars_.size()) return;
  r_.wait_idle();
  auto& asset = cars_[asset_index];
  if (asset.body_mat_set && dummy_black_.view) {
    VkDescriptorImageInfo di{sampler_, dummy_black_.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, asset.body_mat_set, 2, 0, 1,
                           VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, &di, nullptr, nullptr};
    vkUpdateDescriptorSets(r_.device_, 1, &w, 0, nullptr);
  }
  r_.destroy_image(asset.livery_tex);
  asset.has_custom_livery = false;
}

void MultiGameGpuHost::draw_pbr_car_part(VkCommandBuffer cmd, const GpuCarAsset& asset, const PbrCarMesh& part,
                                         const float model[16], const GpuCarPose& car, bool glass_pass,
                                         float rotor_glow) {
  const auto& draws = glass_pass ? part.glass_draws : part.opaque_draws;
  if (draws.empty() || !part.vb.buffer || !part.ib.buffer) return;
  const VkDeviceSize zero = 0;
  vkCmdBindVertexBuffers(cmd, 0, 1, &part.vb.buffer, &zero);
  vkCmdBindIndexBuffer(cmd, part.ib.buffer, 0, VK_INDEX_TYPE_UINT32);

  // Convert sRGB paint to linear for showroom_frag.glsl.
  auto srgb_to_lin = [](float c) { return std::pow(std::clamp(c, 0.0f, 1.0f), 2.2f); };
  const float lin_paint[3] = {srgb_to_lin(car.paint[0]), srgb_to_lin(car.paint[1]), srgb_to_lin(car.paint[2])};
  const float sky_top_sum = sky_sample_.sky_top_rgb[0] + sky_sample_.sky_top_rgb[1] + sky_sample_.sky_top_rgb[2];
  const float night_amt = has_tod_state_
                              ? std::clamp(tod_state_.switch_on_lights, 0.0f, 1.0f)
                              : ((sky_sample_.sun_direction[1] < 0.08f || sky_top_sum < 0.30f) ? 1.0f : 0.0f);
  const bool lights_active = car.headlights_on || (night_amt > 0.15f);
  const bool hdr_post = r_.options_.post.enabled;

  VkDescriptorSet bound_set = VK_NULL_HANDLE;
  for (const auto& sd : draws) {
    if (sd.index_count == 0) continue;
    VkDescriptorSet dset = asset.body_mat_set;
    if (sd.tex_slot == 1 && asset.lights_mat_set) dset = asset.lights_mat_set;
    else if (sd.tex_slot == 2 && asset.interior_mat_set) dset = asset.interior_mat_set;
    if (!dset) continue;
    if (dset != bound_set) {
      vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, car_pipe_layout_, 1, 1, &dset, 0, nullptr);
      bound_set = dset;
    }

    MgShowroomPush pc{};
    std::memcpy(pc.model, model, 64);
    pc.uv0[0] = 0.0f; pc.uv0[1] = 1.0f; pc.uv0[2] = 0.0f; pc.uv0[3] = 1.0f;
    pc.uv1[0] = 0.0f; pc.uv1[1] = 1.0f; pc.uv1[2] = 0.0f; pc.uv1[3] = 1.0f;
    uint32_t flags = sd.shader_flags;
    float submat = float(sd.submat);
    if (sd.material_class == kMatClassPaint) {
      if (asset.has_custom_livery) flags |= kCarFlagLivery;
      pc.tint[0] = lin_paint[0];
      pc.tint[1] = lin_paint[1];
      pc.tint[2] = lin_paint[2];
      pc.tint[3] = 1.0f;
    } else if (sd.material_class == kMatClassLamp) {
      pc.tint[0] = pc.tint[1] = pc.tint[2] = 0.0f;
      pc.tint[3] = 1.0f;
      if (sd.lamp_role == 1 && lights_active) {
        flags |= kCarFlagLampEmissive;
        if (hdr_post) {
          pc.tint[0] = 3.80f; pc.tint[1] = 3.60f; pc.tint[2] = 3.15f;
        } else {
          pc.tint[0] = 1.65f; pc.tint[1] = 1.56f; pc.tint[2] = 1.38f;
        }
      } else if (sd.lamp_role == 2 && (car.brake_lights_on || lights_active)) {
        flags |= kCarFlagLampEmissive;
        if (hdr_post) {
          const float gain = car.brake_lights_on ? 4.50f : 2.45f;
          pc.tint[0] = gain; pc.tint[1] = 0.035f * gain; pc.tint[2] = 0.012f * gain;
        } else {
          const float gain = car.brake_lights_on ? 2.10f : 0.55f;
          pc.tint[0] = gain; pc.tint[1] = 0.06f * gain; pc.tint[2] = 0.02f * gain;
        }
      } else if (sd.lamp_role == 3 && car.reverse_lights_on) {
        flags |= kCarFlagLampEmissive;
        if (hdr_post) {
          pc.tint[0] = 2.80f; pc.tint[1] = 2.75f; pc.tint[2] = 2.60f;
        } else {
          pc.tint[0] = 1.35f; pc.tint[1] = 1.35f; pc.tint[2] = 1.28f;
        }
      }
    } else if (sd.material_class == kMatClassInterior && (flags & 1u) == 0u) {
      if (sd.submat == 19u) {
        pc.tint[0] = 1.15f; pc.tint[1] = 1.20f; pc.tint[2] = 1.30f; pc.tint[3] = 1.0f;
      } else {
        pc.tint[0] = 0.72f; pc.tint[1] = 0.72f; pc.tint[2] = 0.76f; pc.tint[3] = 1.0f;
      }
    } else if (sd.material_class == kMatClassCarbon) {
      pc.tint[0] = 0.06f; pc.tint[1] = 0.065f; pc.tint[2] = 0.072f; pc.tint[3] = 1.0f;
    } else if (sd.material_class == kMatClassCaliper) {
      const float g = std::clamp(rotor_glow, 0.0f, 1.0f);
      const float glow_boost = hdr_post ? 3.20f : 1.40f;
      pc.tint[0] = 0.34f + g * glow_boost;
      pc.tint[1] = 0.35f + g * (hdr_post ? 0.65f : 0.32f);
      pc.tint[2] = 0.38f * (1.0f - g * 0.75f);
      pc.tint[3] = 1.0f;
      if (g > 0.12f) {
        flags |= kCarFlagLampEmissive;
      }
    } else {
      pc.tint[0] = pc.tint[1] = pc.tint[2] = pc.tint[3] = 1.0f;
    }
    pc.params[0] = float(sd.material_class);
    pc.params[1] = float(flags);
    pc.params[2] = submat;
    pc.params[3] = 0.0f;
    vkCmdPushConstants(cmd, car_pipe_layout_, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(pc),
                       &pc);
    vkCmdDrawIndexed(cmd, sd.index_count, 1, sd.first_index, 0, 0);
  }
}

void MultiGameGpuHost::destroy_mesh(GpuMesh& m) {
  if (r_.device_) {
    r_.destroy_buffer(m.vb);
    r_.destroy_buffer(m.ib);
    r_.destroy_image(m.tex);
    if (m.dset && pool_) {
      vkFreeDescriptorSets(r_.device_, pool_, 1, &m.dset);
    }
  }
  m = GpuMesh{};
}

void MultiGameGpuHost::destroy_world_resources() {
  if (!r_.device_) return;
  for (auto& c : world_chunks_) {
    r_.destroy_buffer(c.vb);
    r_.destroy_buffer(c.ib);
  }
  world_chunks_.clear();
  r_.destroy_buffer(crowd_chunk_.vb);
  r_.destroy_buffer(crowd_chunk_.ib);
  crowd_chunk_ = WorldGpuChunk{};
  crowd_spectators_ = 0;

  for (auto& t : world_textures_) {
    r_.destroy_image(t.img);
    if (t.mat_set && pool_) vkFreeDescriptorSets(r_.device_, pool_, 1, &t.mat_set);
  }
  world_textures_.clear();
}

void MultiGameGpuHost::shutdown() {
  if (!r_.device_) return;
  r_.wait_idle();
  r_.set_scene({});
  destroy_world_resources();
  destroy_mesh(sky_);
  destroy_mesh(world_fallback_);
  destroy_mesh(cockpit_gauge_quad_);
  destroy_mesh(board_xp_mesh_);
  destroy_mesh(board_ft_mesh_);
  destroy_mesh(banner_orange_mesh_);
  destroy_mesh(banner_cyan_mesh_);
  destroy_mesh(showcase_rival_mesh_);
  destroy_mesh(speed_trap_mesh_);
  destroy_mesh(checkpoint_pylon_mesh_);
  destroy_mesh(checkpoint_finish_bar_mesh_);
  frame_checkpoints_.clear();
  disc_day_lut_.clear();
  disc_night_lut_.clear();
  disc_luts_dirty_ = false;
  last_lut_night_blend_ = -1.0f;
  r_.destroy_buffer(ocean_mesh_.vb);
  r_.destroy_buffer(ocean_mesh_.ib);
  ocean_mesh_ = WorldGpuChunk{};
  r_.destroy_image(ocean_normal_a_);
  r_.destroy_image(ocean_normal_b_);
  if (ocean_mat_set_ && pool_) {
    vkFreeDescriptorSets(r_.device_, pool_, 1, &ocean_mat_set_);
    ocean_mat_set_ = VK_NULL_HANDLE;
  }
  show_cockpit_gauge_ = false;
  for (auto& c : cars_) {
    destroy_pbr_car_mesh(c.pbr_body);
    destroy_pbr_car_mesh(c.pbr_wheel);
    destroy_pbr_car_mesh(c.pbr_brake);
    destroy_pbr_car_mesh(c.pbr_steering_wheel);
    destroy_pbr_car_mesh(c.pbr_active_wing);
    destroy_pbr_car_mesh(c.pbr_hood);
    destroy_pbr_car_mesh(c.pbr_door_left);
    destroy_pbr_car_mesh(c.pbr_door_right);
    destroy_pbr_car_mesh(c.pbr_trunk);
    r_.destroy_image(c.body_tex);
    r_.destroy_image(c.lights_tex);
    r_.destroy_image(c.interior_tex);
    r_.destroy_image(c.livery_tex);
    if (c.body_mat_set && pool_) vkFreeDescriptorSets(r_.device_, pool_, 1, &c.body_mat_set);
    if (c.lights_mat_set && pool_) vkFreeDescriptorSets(r_.device_, pool_, 1, &c.lights_mat_set);
    if (c.interior_mat_set && pool_) vkFreeDescriptorSets(r_.device_, pool_, 1, &c.interior_mat_set);
    destroy_mesh(c.body);
    destroy_mesh(c.wheel);
    destroy_mesh(c.brake);
    r_.destroy_buffer(c.shadow_vb);
    r_.destroy_buffer(c.shadow_ib);
  }
  cars_.clear();
  car_asset_cache_.clear();

  auto unmap_and_destroy = [&](Renderer::Buffer& b, void*& ptr) {
    if (ptr) {
      vmaUnmapMemory(r_.allocator_, b.allocation);
      ptr = nullptr;
    }
    r_.destroy_buffer(b);
  };
  unmap_and_destroy(skid_asphalt_vb_, skid_asphalt_mapped_);
  unmap_and_destroy(skid_rut_vb_, skid_rut_mapped_);
  unmap_and_destroy(racing_line_vb_, racing_line_mapped_);
  unmap_and_destroy(gps_ribbon_vb_, gps_ribbon_mapped_);
  gps_ribbon_count_ = 0;
  unmap_and_destroy(particle_alpha_vb_, particle_alpha_mapped_);
  unmap_and_destroy(particle_add_vb_, particle_add_mapped_);
  r_.destroy_image(skid_asphalt_tex_);
  r_.destroy_image(skid_rut_tex_);
  r_.destroy_image(particle_atlas_tex_);

  // Destroy rearview mirror RTT images, quad buffers, and dedicated UBOs.
  mirror_ready_ = false;
  mirror_enabled_ = false;
  mirror_rendered_this_frame_ = false;
  unmap_and_destroy(mirror_quad_vb_, mirror_quad_vb_mapped_);
  r_.destroy_buffer(mirror_quad_ib_);
  unmap_and_destroy(mirror_frame_ubo_, mirror_frame_mapped_);
  unmap_and_destroy(mirror_sky_ubo_, mirror_sky_mapped_);
  r_.destroy_image(mirror_resolved_);
  r_.destroy_image(mirror_msaa_color_);
  r_.destroy_image(mirror_depth_);
  mirror_frame_set_ = VK_NULL_HANDLE;
  mirror_sky_set_ = VK_NULL_HANDLE;
  mirror_quad_dset_ = VK_NULL_HANDLE;

  r_.destroy_image(default_world_mat_.img);
  if (default_world_mat_.mat_set && pool_) {
    vkFreeDescriptorSets(r_.device_, pool_, 1, &default_world_mat_.mat_set);
  }
  default_world_mat_ = WorldTexEntry{};

  for (auto& img : sky_tex_) r_.destroy_image(img);
  r_.destroy_image(env_cubemap_);
  r_.destroy_image(headlight_cookie_);
  r_.destroy_image(dummy_white_);
  r_.destroy_image(dummy_black_);
  r_.destroy_image(dummy_normal_);
  r_.destroy_image(dummy_warm_emissive_);

  if (world_frame_mapped_) {
    vmaUnmapMemory(r_.allocator_, world_frame_ubo_.allocation);
    world_frame_mapped_ = nullptr;
  }
  r_.destroy_buffer(world_frame_ubo_);
  for (int c = 0; c < 3; ++c) {
    if (shadow_frame_mapped_[c]) {
      vmaUnmapMemory(r_.allocator_, shadow_frame_ubo_[c].allocation);
      shadow_frame_mapped_[c] = nullptr;
    }
    r_.destroy_buffer(shadow_frame_ubo_[c]);
  }
  unmap_and_destroy(headlights_ubo_, headlights_ubo_mapped_);
  r_.destroy_buffer(car_instances_ssbo_);
  if (sky_ubo_mapped_) {
    vmaUnmapMemory(r_.allocator_, sky_ubo_.allocation);
    sky_ubo_mapped_ = nullptr;
  }
  r_.destroy_buffer(sky_ubo_);

  VkDevice d = r_.device_;
  for (VkPipeline* p : {&world_opaque_pipe_, &world_cutout_pipe_, &world_alpha_pipe_, &world_water_pipe_,
                        &shadow_world_pipe_, &shadow_cutout_pipe_, &sky_pipe_, &car_opaque_pipe_, &car_glass_pipe_,
                        &contact_shadow_pipe_, &skid_pipe_, &particle_alpha_pipe_, &particle_add_pipe_}) {
    if (*p) {
      vkDestroyPipeline(d, *p, nullptr);
      *p = VK_NULL_HANDLE;
    }
  }
  for (VkPipelineLayout* pl : {&world_pipe_layout_, &sky_pipe_layout_, &car_pipe_layout_, &contact_shadow_pipe_layout_,
                               &skid_pipe_layout_, &particle_pipe_layout_}) {
    if (*pl) {
      vkDestroyPipelineLayout(d, *pl, nullptr);
      *pl = VK_NULL_HANDLE;
    }
  }
  for (VkDescriptorSetLayout* dl : {&world_frame_layout_, &world_mat_layout_, &sky_layout_, &car_mat_layout_,
                                    &skid_tex_layout_, &particle_tex_layout_}) {
    if (*dl) {
      vkDestroyDescriptorSetLayout(d, *dl, nullptr);
      *dl = VK_NULL_HANDLE;
    }
  }
  if (pool_) { vkDestroyDescriptorPool(d, pool_, nullptr); pool_ = VK_NULL_HANDLE; }
  if (mirror_sampler_) { vkDestroySampler(d, mirror_sampler_, nullptr); mirror_sampler_ = VK_NULL_HANDLE; }
  if (sampler_) { vkDestroySampler(d, sampler_, nullptr); sampler_ = VK_NULL_HANDLE; }
}

bool MultiGameGpuHost::upload_rgba_image(const std::vector<fh1::RgbaImage>& levels, bool srgb, Renderer::Image& out,
                                         std::string& error) {
  if (levels.empty() || levels[0].width == 0 || levels[0].height == 0) {
    error = "empty RGBA image";
    return false;
  }
  const uint32_t mip_count = uint32_t(levels.size());
  const VkFormat fmt = srgb ? VK_FORMAT_R8G8B8A8_SRGB : VK_FORMAT_R8G8B8A8_UNORM;
  VkDeviceSize total_bytes = 0;
  for (const auto& lv : levels) total_bytes += lv.rgba.size();

  VkImageCreateInfo ii{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
  ii.imageType = VK_IMAGE_TYPE_2D;
  ii.format = fmt;
  ii.extent = {levels[0].width, levels[0].height, 1};
  ii.mipLevels = mip_count;
  ii.arrayLayers = 1;
  ii.samples = VK_SAMPLE_COUNT_1_BIT;
  ii.tiling = VK_IMAGE_TILING_OPTIMAL;
  ii.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
  VmaAllocationCreateInfo ai{};
  ai.usage = VMA_MEMORY_USAGE_AUTO;
  if (vmaCreateImage(r_.allocator_, &ii, &ai, &out.image, &out.allocation, nullptr) != VK_SUCCESS) {
    error = "vmaCreateImage failed";
    return false;
  }

  Renderer::Buffer staging;
  if (!r_.create_buffer(total_bytes, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, staging)) {
    r_.destroy_image(out);
    error = "image staging buffer failed";
    return false;
  }
  void* mapped = nullptr;
  vmaMapMemory(r_.allocator_, staging.allocation, &mapped);
  VkDeviceSize off = 0;
  std::vector<VkBufferImageCopy> copies;
  copies.reserve(mip_count);
  for (uint32_t m = 0; m < mip_count; ++m) {
    std::memcpy(static_cast<uint8_t*>(mapped) + off, levels[m].rgba.data(), levels[m].rgba.size());
    VkBufferImageCopy c{};
    c.bufferOffset = off;
    c.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, m, 0, 1};
    c.imageExtent = {levels[m].width, levels[m].height, 1};
    copies.push_back(c);
    off += levels[m].rgba.size();
  }
  vmaUnmapMemory(r_.allocator_, staging.allocation);

  const bool ok = r_.submit_once([&](VkCommandBuffer cmd) {
    VkImageMemoryBarrier2 pre{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
    pre.srcStageMask = VK_PIPELINE_STAGE_2_NONE;
    pre.dstStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
    pre.dstAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
    pre.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    pre.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    pre.image = out.image;
    pre.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, mip_count, 0, 1};
    VkDependencyInfo dep{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    dep.imageMemoryBarrierCount = 1;
    dep.pImageMemoryBarriers = &pre;
    vkCmdPipelineBarrier2(cmd, &dep);

    vkCmdCopyBufferToImage(cmd, staging.buffer, out.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                           uint32_t(copies.size()), copies.data());

    VkImageMemoryBarrier2 post = pre;
    post.srcStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
    post.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
    post.dstStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
    post.dstAccessMask = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT;
    post.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    post.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    vkCmdPipelineBarrier2(cmd, &dep);
  });
  r_.destroy_buffer(staging);
  if (!ok) {
    r_.destroy_image(out);
    error = "RGBA image upload failed";
    return false;
  }

  VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
  vi.image = out.image;
  vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
  vi.format = fmt;
  vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, mip_count, 0, 1};
  if (vkCreateImageView(r_.device_, &vi, nullptr, &out.view) != VK_SUCCESS) {
    r_.destroy_image(out);
    error = "vkCreateImageView failed";
    return false;
  }
  return true;
}

bool MultiGameGpuHost::upload_world_texture_entry(const fh1::WorldTexture& wtex, WorldTexEntry& out,
                                                  std::string& error) {
  const auto& blevels = wtex.blocks.levels;
  if (blevels.empty() || blevels[0].width == 0 || blevels[0].height == 0) {
    error = "empty WorldTexture";
    return false;
  }
  const bool is_bc = (wtex.blocks.format != fh1::XdsBlockFormat::kRgba8);
  if (is_bc && !r_.bc_compression_supported()) {
    return upload_fallback_texture_entry(make_solid_rgba(165, 165, 165, 255), true, out, error);
  }
  const bool srgb = wtex.format.gamma;
  const VkFormat fmt = vk_format_for_world_tex(wtex.blocks.format, srgb);
  const uint32_t mip_count = uint32_t(blevels.size());
  VkDeviceSize total_bytes = 0;
  for (const auto& lv : blevels) total_bytes += lv.blocks.size();
  if (total_bytes == 0) {
    error = "zero-byte WorldTexture";
    return false;
  }

  VkImageCreateInfo ii{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
  ii.imageType = VK_IMAGE_TYPE_2D;
  ii.format = fmt;
  ii.extent = {blevels[0].width, blevels[0].height, 1};
  ii.mipLevels = mip_count;
  ii.arrayLayers = 1;
  ii.samples = VK_SAMPLE_COUNT_1_BIT;
  ii.tiling = VK_IMAGE_TILING_OPTIMAL;
  ii.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
  VmaAllocationCreateInfo ai{};
  ai.usage = VMA_MEMORY_USAGE_AUTO;
  if (vmaCreateImage(r_.allocator_, &ii, &ai, &out.img.image, &out.img.allocation, nullptr) != VK_SUCCESS) {
    error = "vmaCreateImage (WorldTexture)";
    return false;
  }

  Renderer::Buffer staging;
  if (!r_.create_buffer(total_bytes, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, staging)) {
    r_.destroy_image(out.img);
    error = "staging buffer (WorldTexture)";
    return false;
  }
  void* mapped = nullptr;
  vmaMapMemory(r_.allocator_, staging.allocation, &mapped);
  VkDeviceSize off = 0;
  std::vector<VkBufferImageCopy> copies;
  copies.reserve(mip_count);
  for (uint32_t m = 0; m < mip_count; ++m) {
    std::memcpy(static_cast<uint8_t*>(mapped) + off, blevels[m].blocks.data(), blevels[m].blocks.size());
    VkBufferImageCopy c{};
    c.bufferOffset = off;
    c.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, m, 0, 1};
    c.imageExtent = {blevels[m].width, blevels[m].height, 1};
    copies.push_back(c);
    off += blevels[m].blocks.size();
  }
  vmaUnmapMemory(r_.allocator_, staging.allocation);

  const bool ok = r_.submit_once([&](VkCommandBuffer cmd) {
    VkImageMemoryBarrier2 pre{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
    pre.srcStageMask = VK_PIPELINE_STAGE_2_NONE;
    pre.dstStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
    pre.dstAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
    pre.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    pre.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    pre.image = out.img.image;
    pre.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, mip_count, 0, 1};
    VkDependencyInfo dep{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    dep.imageMemoryBarrierCount = 1;
    dep.pImageMemoryBarriers = &pre;
    vkCmdPipelineBarrier2(cmd, &dep);

    vkCmdCopyBufferToImage(cmd, staging.buffer, out.img.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                           uint32_t(copies.size()), copies.data());

    VkImageMemoryBarrier2 post = pre;
    post.srcStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
    post.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
    post.dstStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
    post.dstAccessMask = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT;
    post.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    post.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    vkCmdPipelineBarrier2(cmd, &dep);
  });
  r_.destroy_buffer(staging);
  if (!ok) {
    r_.destroy_image(out.img);
    error = "WorldTexture upload command failed";
    return false;
  }

  VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
  vi.image = out.img.image;
  vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
  vi.format = fmt;
  vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, mip_count, 0, 1};
  if (vkCreateImageView(r_.device_, &vi, nullptr, &out.img.view) != VK_SUCCESS) {
    r_.destroy_image(out.img);
    error = "vkCreateImageView (WorldTexture)";
    return false;
  }

  VkDescriptorSetAllocateInfo dsai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
  dsai.descriptorPool = pool_;
  dsai.descriptorSetCount = 1;
  dsai.pSetLayouts = &world_mat_layout_;
  if (vkAllocateDescriptorSets(r_.device_, &dsai, &out.mat_set) != VK_SUCCESS) {
    r_.destroy_image(out.img);
    error = "vkAllocateDescriptorSets (world mat)";
    return false;
  }

  VkDescriptorImageInfo imgs[8]{};
  VkWriteDescriptorSet writes[8]{};
  for (uint32_t b = 0; b < 8; ++b) {
    // Keep binding=3 (light_map) dark unless a dedicated emissive mask texture is bound,
    // so building facade diffuse textures never blow out whole stucco walls at night.
    VkImageView v = (b == 0) ? out.img.view : (b == 3 ? dummy_black_.view : (b == 4 ? dummy_normal_.view : dummy_white_.view));
    imgs[b] = {sampler_, v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    writes[b] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
    writes[b].dstSet = out.mat_set;
    writes[b].dstBinding = b;
    writes[b].descriptorCount = 1;
    writes[b].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    writes[b].pImageInfo = &imgs[b];
  }
  vkUpdateDescriptorSets(r_.device_, 8, writes, 0, nullptr);
  out.srgb = srgb;
  return true;
}

bool MultiGameGpuHost::upload_fallback_texture_entry(const fh1::RgbaImage& img, bool srgb, WorldTexEntry& out,
                                                     std::string& error) {
  if (!upload_rgba_image({img}, srgb, out.img, error)) return false;
  VkDescriptorSetAllocateInfo dsai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
  dsai.descriptorPool = pool_;
  dsai.descriptorSetCount = 1;
  dsai.pSetLayouts = &world_mat_layout_;
  if (vkAllocateDescriptorSets(r_.device_, &dsai, &out.mat_set) != VK_SUCCESS) {
    r_.destroy_image(out.img);
    error = "vkAllocateDescriptorSets (fallback world mat)";
    return false;
  }
  VkDescriptorImageInfo imgs[8]{};
  VkWriteDescriptorSet writes[8]{};
  for (uint32_t b = 0; b < 8; ++b) {
    VkImageView v = (b == 0) ? out.img.view
                             : (b == 3 ? (dummy_warm_emissive_.view ? dummy_warm_emissive_.view : dummy_white_.view)
                                       : (b == 4 ? dummy_normal_.view : dummy_white_.view));
    imgs[b] = {sampler_, v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    writes[b] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
    writes[b].dstSet = out.mat_set;
    writes[b].dstBinding = b;
    writes[b].descriptorCount = 1;
    writes[b].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    writes[b].pImageInfo = &imgs[b];
  }
  vkUpdateDescriptorSets(r_.device_, 8, writes, 0, nullptr);
  out.srgb = srgb;
  return true;
}

bool MultiGameGpuHost::upload_environment_cubemap(const shift::vfs::VirtualFileSystem& vfs,
                                                  std::string_view cubemap_vpath,
                                                  const world::SkyLightingSample& sky, std::string& error) {
  r_.wait_idle();
  r_.destroy_image(env_cubemap_);
  has_xpr_cubemap_ = false;

  uint32_t kSize = 64;
  uint32_t kLevels = 7;
  std::vector<std::vector<std::vector<std::array<float, 3>>>> faces;
  uint32_t decoded_mips = 0;

  if (!cubemap_vpath.empty()) {
    std::vector<uint8_t> raw;
    if (vfs.read_file(cubemap_vpath, raw, nullptr)) {
      fh1::XprCubemap xpr;
      if (fh1::decode_xpr_cubemap(raw, xpr, nullptr) && xpr.size > 0 && (xpr.size & (xpr.size - 1)) == 0) {
        kSize = xpr.size;
        kLevels = 1;
        for (uint32_t s = kSize; s > 1; s >>= 1) ++kLevels;
        faces.resize(kLevels);
        if (!xpr.mips.empty()) {
          const uint32_t avail = std::min<uint32_t>(kLevels, uint32_t(xpr.mips.size()));
          for (uint32_t lvl = 0; lvl < avail; ++lvl) {
            const uint32_t expect = kSize >> lvl;
            if (xpr.mips[lvl].size != expect || xpr.mips[lvl].faces[0].size() != size_t(expect) * expect) break;
            faces[lvl].resize(6);
            for (uint32_t f = 0; f < 6; ++f) faces[lvl][f] = std::move(xpr.mips[lvl].faces[f]);
            decoded_mips = lvl + 1;
          }
        }
        if (decoded_mips == 0) {
          faces[0].resize(6);
          for (uint32_t f = 0; f < 6; ++f) faces[0][f] = std::move(xpr.faces[f]);
          decoded_mips = 1;
        }
        for (uint32_t lvl = 0; lvl < decoded_mips; ++lvl) {
          for (uint32_t f = 0; f < 6; ++f) {
            for (auto& px : faces[lvl][f]) {
              // Soft-rolloff bright XPR HDR studio strips (exp_adjust +3/+4) so metallic clearcoat reflects smoothly.
              for (int k = 0; k < 3; ++k) {
                const float v = std::max(0.0f, px[size_t(k)]);
                px[size_t(k)] = v / (1.0f + v * 0.30f);
              }
            }
          }
        }
        has_xpr_cubemap_ = true;
      }
    }
  }

  if (!has_xpr_cubemap_) {
    faces.resize(kLevels);
    faces[0].resize(6);
    decoded_mips = 1;
    const V3 sun_dir = vnorm({sky.sun_direction[0], sky.sun_direction[1], sky.sun_direction[2]});
    auto smoothstep = [](float e0, float e1, float x) {
      const float t = std::clamp((x - e0) / std::max(e1 - e0, 1e-6f), 0.0f, 1.0f);
      return t * t * (3.0f - 2.0f * t);
    };
    const bool already_lin =
        (sky.kind == world::SkyLightingKind::kDynamic24h) &&
        (sky.sky_top_rgb[0] < 0.05f && sky.sky_top_rgb[2] > 0.12f);
    auto to_lin_env = [&](float c) {
      c = std::max(0.0f, c);
      return already_lin ? c : std::pow(c, 1.85f);
    };
    const std::array<float, 3> top_c = {to_lin_env(sky.sky_top_rgb[0]), to_lin_env(sky.sky_top_rgb[1]),
                                        to_lin_env(sky.sky_top_rgb[2])};
    const std::array<float, 3> hor_c = {to_lin_env(sky.sky_horizon_rgb[0]), to_lin_env(sky.sky_horizon_rgb[1]),
                                        to_lin_env(sky.sky_horizon_rgb[2])};
    const std::array<float, 3> sun_c = {std::max(0.05f, sky.sun_rgb[0]), std::max(0.05f, sky.sun_rgb[1]),
                                        std::max(0.05f, sky.sun_rgb[2])};
    const float day_luma = std::clamp(0.2126f * hor_c[0] + 0.7152f * hor_c[1] + 0.0722f * hor_c[2], 0.04f, 1.5f);
    const std::array<float, 3> gnd_c = {
        std::clamp(to_lin_env(sky.ground_bounce_rgb[0]) * 0.55f + 0.048f * day_luma, 0.012f, 0.22f),
        std::clamp(to_lin_env(sky.ground_bounce_rgb[1]) * 0.52f + 0.045f * day_luma, 0.012f, 0.20f),
        std::clamp(to_lin_env(sky.ground_bounce_rgb[2]) * 0.48f + 0.042f * day_luma, 0.014f, 0.18f),
    };
    const float sun_vis = smoothstep(-0.06f, 0.14f, sun_dir.y) * smoothstep(0.18f, 0.65f, sun_c[0] + sun_c[1]);

    for (uint32_t f = 0; f < 6; ++f) {
      faces[0][f].resize(size_t(kSize) * size_t(kSize));
      for (uint32_t y = 0; y < kSize; ++y) {
        for (uint32_t x = 0; x < kSize; ++x) {
          const float u = (float(x) + 0.5f) / float(kSize) * 2.0f - 1.0f;
          const float v = (float(y) + 0.5f) / float(kSize) * 2.0f - 1.0f;
          float d[3];
          switch (f) {
            case 0: d[0] = 1; d[1] = -v; d[2] = -u; break;
            case 1: d[0] = -1; d[1] = -v; d[2] = u; break;
            case 2: d[0] = u; d[1] = 1; d[2] = v; break;
            case 3: d[0] = u; d[1] = -1; d[2] = -v; break;
            case 4: d[0] = u; d[1] = -v; d[2] = 1; break;
            default: d[0] = -u; d[1] = -v; d[2] = -1; break;
          }
          const V3 dn = vnorm({d[0], d[1], d[2]});
          const float elev = std::clamp(dn.y, 0.0f, 1.0f);
          const float sky_grad = std::pow(elev, 0.55f);
          const float cloud_band =
              1.0f + 0.12f * std::sin(dn.x * 5.0f + dn.z * 3.5f) * smoothstep(0.08f, 0.35f, elev) *
                         (1.0f - smoothstep(0.45f, 0.85f, elev));
          std::array<float, 3> sky_col{};
          for (int k = 0; k < 3; ++k) {
            sky_col[size_t(k)] = (hor_c[size_t(k)] * (1.0f - sky_grad) + top_c[size_t(k)] * sky_grad) * cloud_band;
          }
          // Crisp HDR sun disc + warm Mie scattering corona aligned with sky.sun_direction.
          const float toward = std::max(0.0f, vdot(dn, sun_dir));
          const float mie = std::pow(toward, 7.0f) * 0.45f * (1.0f - 0.45f * elev) * sun_vis;
          const float corona = std::pow(toward, 64.0f) * 1.85f * sun_vis;
          const float disc = (dn.y > -0.02f) ? (std::pow(toward, 512.0f) * 12.0f * sun_vis) : 0.0f;
          for (int k = 0; k < 3; ++k) {
            sky_col[size_t(k)] += sun_c[size_t(k)] * (mie + corona + disc);
          }
          // Lower asphalt/road bounce hemisphere (dn.y < 0) with crisp horizon separation.
          const float nadir = std::clamp(-dn.y, 0.0f, 1.0f);
          const float gnd_shade = 0.65f + 0.35f * (1.0f - nadir);
          const float horizon_blend = smoothstep(-0.045f, 0.035f, dn.y);
          std::array<float, 3> c{};
          for (int k = 0; k < 3; ++k) {
            const float road_bounce = gnd_c[size_t(k)] * gnd_shade;
            c[size_t(k)] = std::clamp(road_bounce * (1.0f - horizon_blend) + sky_col[size_t(k)] * horizon_blend, 0.0f,
                                      18.0f);
          }
          faces[0][f][size_t(y) * size_t(kSize) + size_t(x)] = c;
        }
      }
    }
  }

  // Roughness-prefiltered mip chain: box downsample + 2-pass separable [1,4,6,4,1]/16 Gaussian blur
  // across mip levels 1..kLevels-1 so clearcoat reflects sharp highlights while alloy/satin blurs cleanly.
  static constexpr float kBlurW[5] = {0.0625f, 0.25f, 0.375f, 0.25f, 0.0625f};
  for (uint32_t lvl = std::max<uint32_t>(1u, decoded_mips); lvl < kLevels; ++lvl) {
    const uint32_t s = kSize >> lvl;
    const uint32_t p = s * 2;
    faces[lvl].resize(6);
    std::vector<std::array<float, 3>> tmp(size_t(s) * size_t(s));
    for (uint32_t f = 0; f < 6; ++f) {
      faces[lvl][f].resize(size_t(s) * size_t(s));
      const auto& prev = faces[lvl - 1][f];
      for (uint32_t y = 0; y < s; ++y) {
        for (uint32_t x = 0; x < s; ++x) {
          for (int k = 0; k < 3; ++k) {
            faces[lvl][f][size_t(y) * s + x][size_t(k)] =
                0.25f * (prev[(2 * y) * p + 2 * x][size_t(k)] + prev[(2 * y) * p + 2 * x + 1][size_t(k)] +
                         prev[(2 * y + 1) * p + 2 * x][size_t(k)] + prev[(2 * y + 1) * p + 2 * x + 1][size_t(k)]);
          }
        }
      }
      if (s >= 2u) {
        const int passes = (lvl >= 2u) ? 2 : 1;
        for (int pass = 0; pass < passes; ++pass) {
          // Horizontal pass: faces[lvl][f] -> tmp
          for (uint32_t y = 0; y < s; ++y) {
            for (uint32_t x = 0; x < s; ++x) {
              std::array<float, 3> acc{0.0f, 0.0f, 0.0f};
              for (int tap = -2; tap <= 2; ++tap) {
                const uint32_t sx = uint32_t(std::clamp(int(x) + tap, 0, int(s) - 1));
                const auto& src_px = faces[lvl][f][size_t(y) * s + sx];
                const float w = kBlurW[tap + 2];
                acc[0] += src_px[0] * w;
                acc[1] += src_px[1] * w;
                acc[2] += src_px[2] * w;
              }
              tmp[size_t(y) * s + x] = acc;
            }
          }
          // Vertical pass: tmp -> faces[lvl][f]
          for (uint32_t y = 0; y < s; ++y) {
            for (uint32_t x = 0; x < s; ++x) {
              std::array<float, 3> acc{0.0f, 0.0f, 0.0f};
              for (int tap = -2; tap <= 2; ++tap) {
                const uint32_t sy = uint32_t(std::clamp(int(y) + tap, 0, int(s) - 1));
                const auto& src_px = tmp[size_t(sy) * s + x];
                const float w = kBlurW[tap + 2];
                acc[0] += src_px[0] * w;
                acc[1] += src_px[1] * w;
                acc[2] += src_px[2] * w;
              }
              faces[lvl][f][size_t(y) * s + x] = acc;
            }
          }
        }
      }
    }
  }

  std::vector<uint16_t> halfs;
  std::vector<VkBufferImageCopy> copies;
  for (uint32_t lvl = 0; lvl < kLevels; ++lvl) {
    const uint32_t s = kSize >> lvl;
    for (uint32_t f = 0; f < 6; ++f) {
      VkBufferImageCopy c{};
      c.bufferOffset = halfs.size() * sizeof(uint16_t);
      c.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, lvl, f, 1};
      c.imageExtent = {s, s, 1};
      copies.push_back(c);
      for (const auto& t : faces[lvl][f]) {
        halfs.push_back(motion_math::float_to_half(t[0]));
        halfs.push_back(motion_math::float_to_half(t[1]));
        halfs.push_back(motion_math::float_to_half(t[2]));
        halfs.push_back(motion_math::float_to_half(1.0f));
      }
    }
  }

  const VkFormat fmt = VK_FORMAT_R16G16B16A16_SFLOAT;
  VkImageCreateInfo ii{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
  ii.flags = VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT;
  ii.imageType = VK_IMAGE_TYPE_2D;
  ii.format = fmt;
  ii.extent = {kSize, kSize, 1};
  ii.mipLevels = kLevels;
  ii.arrayLayers = 6;
  ii.samples = VK_SAMPLE_COUNT_1_BIT;
  ii.tiling = VK_IMAGE_TILING_OPTIMAL;
  ii.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
  VmaAllocationCreateInfo ai{};
  ai.usage = VMA_MEMORY_USAGE_AUTO;
  if (vmaCreateImage(r_.allocator_, &ii, &ai, &env_cubemap_.image, &env_cubemap_.allocation, nullptr) != VK_SUCCESS) {
    error = "vmaCreateImage (env cubemap)";
    return false;
  }

  Renderer::Buffer staging;
  const VkDeviceSize bytes = halfs.size() * sizeof(uint16_t);
  if (!r_.create_buffer(bytes, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, staging)) {
    r_.destroy_image(env_cubemap_);
    error = "staging buffer (env cubemap)";
    return false;
  }
  void* mapped = nullptr;
  vmaMapMemory(r_.allocator_, staging.allocation, &mapped);
  std::memcpy(mapped, halfs.data(), size_t(bytes));
  vmaUnmapMemory(r_.allocator_, staging.allocation);

  const bool ok = r_.submit_once([&](VkCommandBuffer cmd) {
    VkImageMemoryBarrier2 pre{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
    pre.srcStageMask = VK_PIPELINE_STAGE_2_NONE;
    pre.dstStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
    pre.dstAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
    pre.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    pre.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    pre.image = env_cubemap_.image;
    pre.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, kLevels, 0, 6};
    VkDependencyInfo dep{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    dep.imageMemoryBarrierCount = 1;
    dep.pImageMemoryBarriers = &pre;
    vkCmdPipelineBarrier2(cmd, &dep);

    vkCmdCopyBufferToImage(cmd, staging.buffer, env_cubemap_.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                           uint32_t(copies.size()), copies.data());

    VkImageMemoryBarrier2 post = pre;
    post.srcStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
    post.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
    post.dstStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
    post.dstAccessMask = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT;
    post.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    post.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    vkCmdPipelineBarrier2(cmd, &dep);
  });
  r_.destroy_buffer(staging);
  if (!ok) {
    r_.destroy_image(env_cubemap_);
    error = "env cubemap upload failed";
    return false;
  }

  VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
  vi.image = env_cubemap_.image;
  vi.viewType = VK_IMAGE_VIEW_TYPE_CUBE;
  vi.format = fmt;
  vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, kLevels, 0, 6};
  if (vkCreateImageView(r_.device_, &vi, nullptr, &env_cubemap_.view) != VK_SUCCESS) {
    r_.destroy_image(env_cubemap_);
    error = "vkCreateImageView (env cubemap)";
    return false;
  }

  // Bind frame descriptor sets (main + 3 shadow cascades) to all 12 unified bindings (world + PBR cars + VFX).
  auto bind_frame_set = [&](VkDescriptorSet dset, VkBuffer ubo_buf) {
    VkDescriptorBufferInfo b0{ubo_buf, 0, sizeof(ShowroomFrame)};
    VkDescriptorBufferInfo b4{headlights_ubo_.buffer, 0, sizeof(MgHeadlightUbo)};
    VkDescriptorBufferInfo b6{car_instances_ssbo_.buffer, 0, sizeof(MgCarInstanceGpu)};
    VkDescriptorImageInfo i1{sampler_, env_cubemap_.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    VkDescriptorImageInfo i2{r_.shadow_sampler_, r_.shadow_map_.view, VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL};
    VkDescriptorImageInfo i3{sampler_, headlight_cookie_.view ? headlight_cookie_.view : dummy_white_.view,
                             VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    VkDescriptorImageInfo i5{sampler_, dummy_black_.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    VkDescriptorImageInfo i7{sampler_, env_cubemap_.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    VkDescriptorImageInfo i8{sampler_, dummy_black_.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    VkDescriptorImageInfo i9{sampler_, dummy_black_.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    VkDescriptorImageInfo i10{sampler_, dummy_black_.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    VkDescriptorImageInfo i11{r_.shadow_raw_sampler_, r_.shadow_map_.view,
                              VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL};
    VkWriteDescriptorSet w[12]{};
    w[0] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, dset, 0, 0, 1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, nullptr, &b0, nullptr};
    w[1] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, dset, 1, 0, 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, &i1, nullptr, nullptr};
    w[2] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, dset, 2, 0, 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, &i2, nullptr, nullptr};
    w[3] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, dset, 3, 0, 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, &i3, nullptr, nullptr};
    w[4] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, dset, 4, 0, 1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, nullptr, &b4, nullptr};
    w[5] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, dset, 5, 0, 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, &i5, nullptr, nullptr};
    w[6] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, dset, 6, 0, 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, nullptr, &b6, nullptr};
    w[7] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, dset, 7, 0, 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, &i7, nullptr, nullptr};
    w[8] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, dset, 8, 0, 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, &i8, nullptr, nullptr};
    w[9] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, dset, 9, 0, 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, &i9, nullptr, nullptr};
    w[10] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, dset, 10, 0, 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, &i10, nullptr, nullptr};
    w[11] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, dset, 11, 0, 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, &i11, nullptr, nullptr};
    vkUpdateDescriptorSets(r_.device_, 12, w, 0, nullptr);
  };
  bind_frame_set(world_frame_set_, world_frame_ubo_.buffer);
  for (int c = 0; c < 3; ++c) bind_frame_set(shadow_frame_sets_[c], shadow_frame_ubo_[c].buffer);
  if (mirror_frame_set_ && mirror_frame_ubo_.buffer) {
    bind_frame_set(mirror_frame_set_, mirror_frame_ubo_.buffer);
  }
  return true;
}

bool MultiGameGpuHost::upload_sky_assets(const world::RealTimeSkyAssets* assets, std::string& error) {
  r_.wait_idle();
  for (auto& img : sky_tex_) r_.destroy_image(img);
  has_sky_assets_ = false;

  const fh1::RgbaImage* srcs[11] = {};
  if (assets && assets->loaded()) {
    srcs[0] = assets->sun.rgba.empty() ? nullptr : &assets->sun;
    srcs[1] = assets->dither.rgba.empty() ? nullptr : &assets->dither;
    srcs[2] = assets->far_cloud_front.rgba.empty() ? nullptr : &assets->far_cloud_front;
    srcs[3] = assets->far_cloud_back.rgba.empty() ? nullptr : &assets->far_cloud_back;
    srcs[4] = assets->far_cloud_mask.rgba.empty() ? nullptr : &assets->far_cloud_mask;
    srcs[5] = assets->close_alpha_front.rgba.empty() ? nullptr : &assets->close_alpha_front;
    srcs[6] = assets->close_alpha_back.rgba.empty() ? nullptr : &assets->close_alpha_back;
    srcs[7] = assets->close_ambient_front.rgba.empty() ? nullptr : &assets->close_ambient_front;
    srcs[8] = assets->close_ambient_back.rgba.empty() ? nullptr : &assets->close_ambient_back;
    srcs[9] = assets->close_tb_front.rgba.empty() ? nullptr : &assets->close_tb_front;
    srcs[10] = assets->close_tb_back.rgba.empty() ? nullptr : &assets->close_tb_back;
    has_sky_assets_ = (srcs[0] != nullptr || srcs[2] != nullptr);
  }

  for (int i = 0; i < 11; ++i) {
    if (srcs[i] && srcs[i]->width > 0 && srcs[i]->height > 0) {
      if (!upload_rgba_image({*srcs[i]}, false, sky_tex_[i], error)) return false;
    } else {
      const fh1::RgbaImage fallback = (i == 0 || i == 4) ? make_solid_rgba(255, 255, 255, 0)
                                                         : make_solid_rgba(128, 128, 128, 0);
      if (!upload_rgba_image({fallback}, false, sky_tex_[i], error)) return false;
    }
  }

  auto bind_sky_set = [&](VkDescriptorSet dset, VkBuffer ubo_buf) {
    VkDescriptorBufferInfo b0{ubo_buf, 0, sizeof(MgSkyUniforms)};
    VkDescriptorImageInfo imgs[11]{};
    VkWriteDescriptorSet writes[12]{};
    writes[0] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, dset, 0, 0, 1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
                 nullptr, &b0, nullptr};
    for (uint32_t i = 0; i < 11; ++i) {
      imgs[i] = {sampler_, sky_tex_[i].view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
      writes[i + 1] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, dset, i + 1, 0, 1,
                       VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, &imgs[i], nullptr, nullptr};
    }
    vkUpdateDescriptorSets(r_.device_, 12, writes, 0, nullptr);
  };
  bind_sky_set(sky_set_, sky_ubo_.buffer);
  if (mirror_sky_set_ && mirror_sky_ubo_.buffer) {
    bind_sky_set(mirror_sky_set_, mirror_sky_ubo_.buffer);
  }
  return true;
}

bool MultiGameGpuHost::upload_mesh(const std::vector<Vertex>& verts, const std::vector<uint32_t>& indices,
                                   const std::vector<fh1::RgbaImage>& levels, GpuMesh& out, std::string& error) {
  destroy_mesh(out);
  if (verts.empty() || indices.empty() || levels.empty()) {
    error = "upload_mesh: empty geometry or texture";
    return false;
  }

  const VkDeviceSize vb_bytes = verts.size() * sizeof(Vertex);
  const VkDeviceSize ib_bytes = indices.size() * sizeof(uint32_t);
  if (!r_.create_buffer(vb_bytes, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, out.vb) ||
      !r_.create_buffer(ib_bytes, VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, out.ib)) {
    destroy_mesh(out);
    error = "failed to allocate GPU mesh buffers";
    return false;
  }

  Renderer::Buffer staging;
  if (!r_.create_buffer(vb_bytes + ib_bytes, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, staging)) {
    destroy_mesh(out);
    error = "failed to allocate staging buffer";
    return false;
  }
  void* mapped = nullptr;
  vmaMapMemory(r_.allocator_, staging.allocation, &mapped);
  std::memcpy(mapped, verts.data(), size_t(vb_bytes));
  std::memcpy(static_cast<uint8_t*>(mapped) + vb_bytes, indices.data(), size_t(ib_bytes));
  vmaUnmapMemory(r_.allocator_, staging.allocation);

  const bool copy_ok = r_.submit_once([&](VkCommandBuffer cmd) {
    VkBufferCopy vc{0, 0, vb_bytes};
    vkCmdCopyBuffer(cmd, staging.buffer, out.vb.buffer, 1, &vc);
    VkBufferCopy ic{vb_bytes, 0, ib_bytes};
    vkCmdCopyBuffer(cmd, staging.buffer, out.ib.buffer, 1, &ic);
  });
  r_.destroy_buffer(staging);
  if (!copy_ok) {
    destroy_mesh(out);
    error = "GPU buffer copy failed";
    return false;
  }

  if (!upload_rgba_image(levels, true, out.tex, error)) {
    destroy_mesh(out);
    return false;
  }

  VkDescriptorSetAllocateInfo dsai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
  dsai.descriptorPool = pool_;
  dsai.descriptorSetCount = 1;
  dsai.pSetLayouts = &r_.set_layout_;
  if (vkAllocateDescriptorSets(r_.device_, &dsai, &out.dset) != VK_SUCCESS) {
    destroy_mesh(out);
    error = "vkAllocateDescriptorSets failed";
    return false;
  }
  VkDescriptorImageInfo di{sampler_, out.tex.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
  VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
  w.dstSet = out.dset;
  w.dstBinding = 0;
  w.descriptorCount = 1;
  w.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
  w.pImageInfo = &di;
  vkUpdateDescriptorSets(r_.device_, 1, &w, 0, nullptr);

  out.index_count = uint32_t(indices.size());
  return true;
}

bool MultiGameGpuHost::upload_world_chunk(const void* world_verts, size_t vert_count,
                                          const std::vector<uint32_t>& indices, VkDescriptorSet mat_set,
                                          const std::array<float, 3>& bmin, const std::array<float, 3>& bmax,
                                          const std::array<float, 4>& tint, uint32_t shader_flags, uint8_t pass,
                                          bool cast_shadow, uint8_t lod_tier, WorldGpuChunk& out, std::string& error) {
  if (vert_count == 0 || indices.empty()) return true;
  const VkDeviceSize vb_bytes = vert_count * sizeof(WorldVertex);
  const VkDeviceSize ib_bytes = indices.size() * sizeof(uint32_t);
  if (!r_.create_buffer(vb_bytes, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, out.vb) ||
      !r_.create_buffer(ib_bytes, VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, out.ib)) {
    r_.destroy_buffer(out.vb);
    r_.destroy_buffer(out.ib);
    error = "failed to allocate world chunk GPU buffers";
    return false;
  }
  Renderer::Buffer staging;
  if (!r_.create_buffer(vb_bytes + ib_bytes, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, staging)) {
    r_.destroy_buffer(out.vb);
    r_.destroy_buffer(out.ib);
    error = "failed to allocate world chunk staging buffer";
    return false;
  }
  void* mapped = nullptr;
  vmaMapMemory(r_.allocator_, staging.allocation, &mapped);
  std::memcpy(mapped, world_verts, size_t(vb_bytes));
  std::memcpy(static_cast<uint8_t*>(mapped) + vb_bytes, indices.data(), size_t(ib_bytes));
  vmaUnmapMemory(r_.allocator_, staging.allocation);

  const bool copy_ok = r_.submit_once([&](VkCommandBuffer cmd) {
    VkBufferCopy vc{0, 0, vb_bytes};
    vkCmdCopyBuffer(cmd, staging.buffer, out.vb.buffer, 1, &vc);
    VkBufferCopy ic{vb_bytes, 0, ib_bytes};
    vkCmdCopyBuffer(cmd, staging.buffer, out.ib.buffer, 1, &ic);
  });
  r_.destroy_buffer(staging);
  if (!copy_ok) {
    r_.destroy_buffer(out.vb);
    r_.destroy_buffer(out.ib);
    error = "world chunk copy failed";
    return false;
  }
  out.index_count = uint32_t(indices.size());
  out.mat_set = mat_set;
  out.aabb_min = bmin;
  out.aabb_max = bmax;
  out.tint = tint;
  out.shader_flags = shader_flags;
  out.pass = pass;
  out.cast_shadow = cast_shadow;
  out.lod_tier = lod_tier;
  return true;
}

bool MultiGameGpuHost::upload_sky_dome(const world::SkyLightingSample& sky, std::string& error) {
  sky_sample_ = sky;
  // Keep lightweight procedural fallback dome in case sky_pipe_ is disabled.
  constexpr int kStacks = 14;
  constexpr int kSlices = 28;
  constexpr float kRadius = 1800.0f;
  std::vector<Vertex> verts;
  std::vector<uint32_t> indices;
  for (int i = 0; i <= kStacks; ++i) {
    const float v = float(i) / float(kStacks);
    const float phi = (v - 0.15f) * (kPi * 0.65f);
    const float y = std::sin(phi) * kRadius;
    const float r = std::cos(phi) * kRadius;
    for (int j = 0; j <= kSlices; ++j) {
      const float u = float(j) / float(kSlices);
      const float theta = u * 2.0f * kPi;
      const float x = std::cos(theta) * r;
      const float z = std::sin(theta) * r;
      verts.push_back(Vertex{{x, y, z}, {0.0f, 1.0f, 0.0f}, {u, 1.0f - v}, 1.0f, float(MaterialKind::kTextured)});
    }
  }
  for (int i = 0; i < kStacks; ++i) {
    for (int j = 0; j < kSlices; ++j) {
      const uint32_t a = uint32_t(i * (kSlices + 1) + j);
      const uint32_t b = a + uint32_t(kSlices + 1);
      indices.insert(indices.end(), {a, b, a + 1, b, b + 1, a + 1});
    }
  }

  fh1::RgbaImage img;
  img.width = 128;
  img.height = 64;
  img.rgba.resize(128u * 64u * 4u);
  for (uint32_t y = 0; y < img.height; ++y) {
    const float t = std::clamp(1.0f - float(y) / float(img.height - 1), 0.0f, 1.0f);
    const float g = std::pow(t, 0.65f);
    const float r_c = sky.sky_horizon_rgb[0] * (1.0f - g) + sky.sky_top_rgb[0] * g;
    const float g_c = sky.sky_horizon_rgb[1] * (1.0f - g) + sky.sky_top_rgb[1] * g;
    const float b_c = sky.sky_horizon_rgb[2] * (1.0f - g) + sky.sky_top_rgb[2] * g;
    for (uint32_t x = 0; x < img.width; ++x) {
      const size_t idx = (size_t(y) * img.width + x) * 4u;
      img.rgba[idx + 0] = uint8_t(std::clamp(r_c * 255.0f, 0.0f, 255.0f));
      img.rgba[idx + 1] = uint8_t(std::clamp(g_c * 255.0f, 0.0f, 255.0f));
      img.rgba[idx + 2] = uint8_t(std::clamp(b_c * 255.0f, 0.0f, 255.0f));
      img.rgba[idx + 3] = 255;
    }
  }
  return upload_mesh(verts, indices, {std::move(img)}, sky_, error);
}

bool MultiGameGpuHost::upload_world(const world::IWorldBackend& backend, const world::MaterialProfile& mat,
                                    const race::MlpCircuitData* mlp, const shift::vfs::VirtualFileSystem& /*vfs*/,
                                    size_t& out_world_tris, size_t& out_xds_textures_used, std::string& error) {
  r_.wait_idle();
  destroy_world_resources();
  destroy_mesh(world_fallback_);
  mat_profile_ = mat;
  out_world_tris = 0;
  out_xds_textures_used = 0;

  const auto batches = backend.visual_batches();
  if (!batches.empty() && world_opaque_pipe_) {
    // 1. Coalesce visual batches by (tex_key, pass, shader_flags_group) to keep draw counts crisp while preserving
    //    real per-material textures and tight spatial AABBs for CPU frustum culling.
    struct BucketKey {
      uint32_t tex_id = 0;
      std::string tex_hint;
      uint8_t pass = 0;
      uint32_t flags = 0;
      int32_t cell_x = 0;
      int32_t cell_z = 0;
      bool operator==(const BucketKey& o) const {
        return tex_id == o.tex_id && pass == o.pass && flags == o.flags && cell_x == o.cell_x && cell_z == o.cell_z &&
               tex_hint == o.tex_hint;
      }
    };
    struct BucketHash {
      size_t operator()(const BucketKey& k) const {
        size_t h = std::hash<uint32_t>{}(k.tex_id);
        h ^= std::hash<std::string>{}(k.tex_hint) + 0x9e3779b9u + (h << 6) + (h >> 2);
        h ^= std::hash<uint32_t>{}(k.flags ^ (uint32_t(k.pass) << 28u)) + 0x9e3779b9u + (h << 6) + (h >> 2);
        h ^= std::hash<int64_t>{}((int64_t(k.cell_x) << 32) ^ uint32_t(k.cell_z)) + 0x9e3779b9u;
        return h;
      }
    };
    struct CoalescedBucket {
      std::vector<WorldVertex> verts;
      std::vector<uint32_t> indices;
      std::array<float, 3> bmin{FLT_MAX, FLT_MAX, FLT_MAX};
      std::array<float, 3> bmax{-FLT_MAX, -FLT_MAX, -FLT_MAX};
      uint32_t tex_id = 0;
      std::string tex_hint;
      uint32_t shader_flags = 0;
      uint8_t pass = 0;
      bool cast_shadow = true;
      std::array<float, 4> tint{1.0f, 1.0f, 1.0f, 1.0f};
      uint8_t lod_tier = 0;
    };

    std::unordered_map<BucketKey, size_t, BucketHash> key_to_idx;
    std::vector<CoalescedBucket> buckets;
    constexpr float kCellSize = 256.0f;

    for (const auto& b : batches) {
      if (b.vertices.empty() || b.indices.empty()) continue;
      uint8_t pass = 0;  // opaque
      uint32_t sflags = 0;
      bool cast_shadow = true;
      if (b.material_flags & world::kMatSky) {
        pass = 3;
        sflags |= kWfSky;
        cast_shadow = false;
      } else if (b.material_flags & world::kMatWater) {
        pass = 2;
        sflags |= kWfWater;
        cast_shadow = false;
      } else if (b.material_flags & (world::kMatCutout | world::kMatFoliage)) {
        pass = 1;
        sflags |= kWfAlphaTest;
      } else if (b.material_flags & world::kMatDecal) {
        pass = 4;
        cast_shadow = false;
      }
      // Note: Do not set kWfRoad without FH1's multi-layer H_ROAD spec_map/splat_map/layer_b
      // bindings; otherwise world_frag.glsl's grazing road_env_col washes out dusk/noon asphalt.
      if (b.material_flags & world::kMatFoliage) {
        // Pair kWfGrass with kWfAnimFlag so world.frag applies two-sided foliage normals & sunlit
        // subsurface translucency while world.vert skips the 150m ground-grass clip cutoff.
        sflags |= kWfGrass | kWfAnimFlag;
      }
      if ((b.material_flags & world::kMatEmissive) && pass != 2 && pass != 3) {
        const float ex = b.aabb_max[0] - b.aabb_min[0];
        const float ey = b.aabb_max[1] - b.aabb_min[1];
        const float ez = b.aabb_max[2] - b.aabb_min[2];
        // Restrict fallback emissive boost to compact lamp/signage fixtures (< 12m), never whole building facades.
        if (std::max({ex, ey, ez}) < 12.0f) {
          sflags |= kWfEmissiveMap;
        }
      }

      const float cx = 0.5f * (b.aabb_min[0] + b.aabb_max[0]);
      const float cz = 0.5f * (b.aabb_min[2] + b.aabb_max[2]);
      BucketKey bk{};
      bk.tex_id = b.tex_record_id;
      bk.tex_hint = b.tex_member_hint;
      bk.pass = pass;
      bk.flags = sflags;
      bk.cell_x = (pass == 3) ? 0 : int32_t(std::floor(cx / kCellSize));
      bk.cell_z = (pass == 3) ? 0 : int32_t(std::floor(cz / kCellSize));

      auto [it, inserted] = key_to_idx.emplace(bk, buckets.size());
      if (inserted) {
        CoalescedBucket cb{};
        cb.tex_id = b.tex_record_id;
        cb.tex_hint = b.tex_member_hint;
        cb.shader_flags = sflags;
        cb.pass = pass;
        cb.cast_shadow = cast_shadow;
        cb.tint = b.tint_rgba;
        cb.lod_tier = b.lod_tier;
        buckets.push_back(std::move(cb));
      }
      auto& dst = buckets[it->second];
      const uint32_t base_v = uint32_t(dst.verts.size());
      dst.verts.reserve(dst.verts.size() + b.vertices.size());
      for (const auto& v : b.vertices) {
        WorldVertex wv = pack_world_vertex(v);
        wv.uv0[0] = v.uv0[0] * b.uv_scale_offset[0] + b.uv_scale_offset[2];
        wv.uv0[1] = v.uv0[1] * b.uv_scale_offset[1] + b.uv_scale_offset[3];
        dst.verts.push_back(wv);
        for (int k = 0; k < 3; ++k) {
          dst.bmin[size_t(k)] = std::min(dst.bmin[size_t(k)], v.pos[size_t(k)]);
          dst.bmax[size_t(k)] = std::max(dst.bmax[size_t(k)], v.pos[size_t(k)]);
        }
      }
      dst.indices.reserve(dst.indices.size() + b.indices.size());
      for (uint32_t idx : b.indices) dst.indices.push_back(base_v + idx);
    }

    // 2. Prioritize largest geometric surfaces first (road, curbs, terrain, buildings), then decode & cache
    //    real ForzaTech world textures (.bix + _B.bix, CAFF .bin, .xds) up to 768 unique textures.
    std::sort(buckets.begin(), buckets.end(),
              [](const CoalescedBucket& a, const CoalescedBucket& b) { return a.indices.size() > b.indices.size(); });
    std::unordered_map<std::string, VkDescriptorSet> tex_cache;
    constexpr size_t kMaxUniqueWorldTextures = 768;

    auto resolve_tex_set = [&](uint32_t tex_id, const std::string& hint, bool& out_has_tex) -> VkDescriptorSet {
      out_has_tex = false;
      if (tex_id == 0u && hint.empty()) return default_world_mat_.mat_set;
      const std::string key = std::to_string(tex_id) + "|" + hint;
      auto it = tex_cache.find(key);
      if (it != tex_cache.end()) {
        out_has_tex = (it->second != default_world_mat_.mat_set);
        return it->second;
      }
      if (world_textures_.size() < kMaxUniqueWorldTextures) {
        fh1::WorldTexture wtex;
        if (backend.read_world_texture(tex_id, hint, wtex, nullptr) && !wtex.blocks.levels.empty()) {
          WorldTexEntry entry{};
          std::string tex_err;
          if (upload_world_texture_entry(wtex, entry, tex_err)) {
            VkDescriptorSet ds = entry.mat_set;
            world_textures_.push_back(std::move(entry));
            tex_cache[key] = ds;
            out_has_tex = true;
            ++out_xds_textures_used;
            return ds;
          }
        }
      }
      tex_cache[key] = default_world_mat_.mat_set;
      return default_world_mat_.mat_set;
    };

    world_chunks_.reserve(buckets.size() + 2);
    for (auto& cb : buckets) {
      if (cb.verts.empty() || cb.indices.empty()) continue;
      bool has_tex = false;
      VkDescriptorSet mat_set = default_world_mat_.mat_set;
      uint32_t sflags = cb.shader_flags;
      std::array<float, 4> tint = cb.tint;
      if (cb.pass == 2 && (sflags & kWfWater) != 0u && ocean_mat_set_) {
        // Bind our mipmapped dual-scroll wave normal maps so real disc water surfaces render with
        // animated ripples, Fresnel sky reflections, and crisp sunlit glints.
        mat_set = ocean_mat_set_;
        sflags |= kWfNormalMap | kWfWaterNormalB;
        tint = {1.0f, 1.0f, 1.0f, 1.0f};
      } else {
        mat_set = resolve_tex_set(cb.tex_id, cb.tex_hint, has_tex);
        if (has_tex) {
          sflags |= kWfTextured;
          tint = {1.0f, 1.0f, 1.0f, 1.0f};  // world.frag multiplies uv0 * draw.tint.xy when kFlagTextured!
        } else {
          // Untextured fallback tint: clamp to sensible albedo so it never renders flat black.
          if (tint[0] + tint[1] + tint[2] < 0.05f) tint = {0.42f, 0.44f, 0.46f, 1.0f};
        }
      }
      WorldGpuChunk chunk{};
      if (!upload_world_chunk(cb.verts.data(), cb.verts.size(), cb.indices, mat_set, cb.bmin, cb.bmax, tint, sflags,
                              cb.pass, cb.cast_shadow, cb.lod_tier, chunk, error)) {
        return false;
      }
      out_world_tris += cb.indices.size() / 3;
      world_chunks_.push_back(std::move(chunk));
    }

    // 3. Optional FM3 MLP circuit racing-line ribbon overlay (subtle guide curb/asphalt strip when track has MLP).
    if (mlp && mlp->line.points.size() >= 3) {
      std::vector<WorldVertex> rverts;
      std::vector<uint32_t> ridx;
      std::array<float, 3> bmin{FLT_MAX, FLT_MAX, FLT_MAX}, bmax{-FLT_MAX, -FLT_MAX, -FLT_MAX};
      const auto& pts = mlp->line.points;
      const size_t n = pts.size();
      for (size_t i = 0; i < n; ++i) {
        const auto& p = pts[i];
        const auto& pnext = pts[(i + 1) % n];
        double gy = p.y;
        (void)backend.collision().sample_height(p.x, p.z, gy);
        const V3 t = vnorm({float(pnext.x - p.x), 0.0f, float(pnext.z - p.z)});
        const V3 right{t.z, 0.0f, -t.x};
        const float hw = std::clamp(0.45f, 0.2f, std::max(0.25f, p.half_width()));
        const float y = float(gy) + 0.07f;
        const std::array<float, 3> lp{float(p.x) - right.x * hw, y, float(p.z) - right.z * hw};
        const std::array<float, 3> rp{float(p.x) + right.x * hw, y, float(p.z) + right.z * hw};
        for (const auto& pp : {lp, rp}) {
          world::WorldVisualVertex wvv{};
          wvv.pos = pp;
          wvv.normal = {0.0f, 1.0f, 0.0f};
          wvv.rgba = 0x5544E566u;  // translucent green racing-line hint
          rverts.push_back(pack_world_vertex(wvv));
          for (int k = 0; k < 3; ++k) {
            bmin[size_t(k)] = std::min(bmin[size_t(k)], pp[size_t(k)]);
            bmax[size_t(k)] = std::max(bmax[size_t(k)], pp[size_t(k)]);
          }
        }
        const uint32_t i0 = uint32_t(i * 2);
        const uint32_t j0 = uint32_t(((i + 1) % n) * 2);
        ridx.insert(ridx.end(), {i0, i0 + 1, j0 + 1, i0, j0 + 1, j0});
      }
      WorldGpuChunk rc{};
      if (upload_world_chunk(rverts.data(), rverts.size(), ridx, default_world_mat_.mat_set, bmin, bmax,
                             {0.22f, 0.72f, 0.30f, 0.45f}, 0u, /*pass=*/4, /*cast_shadow=*/false, 0, rc, error)) {
        world_chunks_.push_back(std::move(rc));
      }
    }

    // 4. Instanced / batched FM3 `.crowd` grandstand spectators (FM3-15)!
    const auto crowds = backend.crowd_instances();
    if (!crowds.empty()) {
      constexpr size_t kMaxSpecs = 16000;
      const size_t nspec = std::min(crowds.size(), kMaxSpecs);
      std::vector<WorldVertex> cverts;
      std::vector<uint32_t> cidx;
      cverts.reserve(nspec * 8);
      cidx.reserve(nspec * 12);
      std::array<float, 3> bmin{FLT_MAX, FLT_MAX, FLT_MAX}, bmax{-FLT_MAX, -FLT_MAX, -FLT_MAX};

      static constexpr uint32_t kShirtPalette[12] = {
          0xFF3448D8u, 0xFF28A4E6u, 0xFFD8D8DCu, 0xFF2E3848u, 0xFF32B254u, 0xFFE2A826u,
          0xFFD84490u, 0xFF5A687Cu, 0xFFE86A2Cu, 0xFF4C80C8u, 0xFFB8C0C8u, 0xFF6A4C9Cu,
      };
      for (size_t i = 0; i < nspec; ++i) {
        const auto& sp = crowds[i];
        const float h = sp.seated ? 1.18f : 1.68f;
        const float hw = 0.27f;
        const float c = std::cos(sp.yaw_rad);
        const float s = std::sin(sp.yaw_rad);
        const uint32_t shirt = kShirtPalette[size_t(sp.variant_id) % 12u];
        const uint32_t pants = 0xFF343A46u;

        // Crossed 2-card billboard-free 3D spectator figure so it reads cleanly from every angle and casts shadows.
        const float axes[2][2] = {{c, -s}, {s, c}};
        for (int card = 0; card < 2; ++card) {
          const float ax = axes[card][0] * hw;
          const float az = axes[card][1] * hw;
          const float nx = -axes[card][1];
          const float nz = axes[card][0];
          const uint32_t base = uint32_t(cverts.size());
          const std::array<float, 3> pts[4] = {
              {sp.pos[0] - ax, sp.pos[1], sp.pos[2] - az},
              {sp.pos[0] + ax, sp.pos[1], sp.pos[2] + az},
              {sp.pos[0] + ax, sp.pos[1] + h, sp.pos[2] + az},
              {sp.pos[0] - ax, sp.pos[1] + h, sp.pos[2] - az},
          };
          for (int k = 0; k < 4; ++k) {
            world::WorldVisualVertex wvv{};
            wvv.pos = pts[k];
            wvv.normal = {nx, 0.25f, nz};
            wvv.rgba = (k < 2) ? pants : shirt;
            cverts.push_back(pack_world_vertex(wvv));
            for (int a = 0; a < 3; ++a) {
              bmin[size_t(a)] = std::min(bmin[size_t(a)], pts[k][size_t(a)]);
              bmax[size_t(a)] = std::max(bmax[size_t(a)], pts[k][size_t(a)]);
            }
          }
          cidx.insert(cidx.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
        }
      }
      if (upload_world_chunk(cverts.data(), cverts.size(), cidx, default_world_mat_.mat_set, bmin, bmax,
                             {0.92f, 0.90f, 0.88f, 1.0f}, 0u, /*pass=*/0, /*cast_shadow=*/true, 0, crowd_chunk_,
                             error)) {
        crowd_spectators_ = nspec;
        out_world_tris += cidx.size() / 3;
      }
    }
    return true;
  }

  // Fallback path when a backend has no visual_batches() (e.g. synthetic collision-only world):
  constexpr uint32_t kAtlasW = 512;
  constexpr uint32_t kTileSz = 128;
  fh1::RgbaImage atlas;
  atlas.width = kAtlasW;
  atlas.height = kAtlasW;
  atlas.rgba.assign(size_t(kAtlasW) * size_t(kAtlasW) * 4u, 255);
  fill_procedural_tile(atlas.rgba, kAtlasW, 0, 0, kTileSz, mat.asphalt_albedo, 0.05f, 2);
  fill_procedural_tile(atlas.rgba, kAtlasW, 1, 0, kTileSz, mat.curb_primary_rgb, 0.03f, 1);
  fill_procedural_tile(atlas.rgba, kAtlasW, 2, 0, kTileSz, mat.grass_albedo, 0.06f, 0);
  fill_procedural_tile(atlas.rgba, kAtlasW, 3, 0, kTileSz, mat.concrete_albedo, 0.04f, 0);

  std::vector<Vertex> verts;
  std::vector<uint32_t> indices;
  for (const auto& t : backend.scenery_triangles()) {
    const uint32_t base = uint32_t(verts.size());
    const float u_off = (t.surface == 1) ? 0.25f : (t.surface == 2 ? 0.50f : (t.surface == 3 ? 0.75f : 0.0f));
    for (const auto& p : {t.a, t.b, t.c}) {
      const float u = u_off + std::fmod(std::fabs(p[0] * 0.08f), 0.24f);
      const float v = std::fmod(std::fabs(p[2] * 0.08f), 0.24f);
      verts.push_back(Vertex{{p[0], p[1], p[2]}, {t.normal[0], t.normal[1], t.normal[2]}, {u, v}, 0.9f,
                             float(MaterialKind::kTextured)});
    }
    indices.insert(indices.end(), {base, base + 1, base + 2});
  }
  if (verts.empty()) {
    verts = {
        {{-400, 0, -400}, {0, 1, 0}, {0.0f, 0.0f}, 0.9f, float(MaterialKind::kTextured)},
        {{400, 0, -400}, {0, 1, 0}, {0.24f, 0.0f}, 0.9f, float(MaterialKind::kTextured)},
        {{400, 0, 400}, {0, 1, 0}, {0.24f, 0.24f}, 0.9f, float(MaterialKind::kTextured)},
        {{-400, 0, 400}, {0, 1, 0}, {0.0f, 0.24f}, 0.9f, float(MaterialKind::kTextured)},
    };
    indices = {0, 1, 2, 0, 2, 3};
  }
  out_world_tris = indices.size() / 3;
  return upload_mesh(verts, indices, {std::move(atlas)}, world_fallback_, error);
}

bool MultiGameGpuHost::load_and_upload_car(const shift::vfs::VirtualFileSystem& vfs,
                                           const shift::catalog::IRacingCatalog& catalog,
                                           std::string_view requested_car, std::string_view default_car,
                                           const world::MaterialProfile& mat, LoadedCarStats& out_stats,
                                           size_t& out_asset_index, std::string& error, bool prefer_slod) {
  const bool explicit_slod_request = ends_with_ci(requested_car, "_slod");
  const bool want_slod = prefer_slod || explicit_slod_request;

  std::string chosen_media = requested_car.empty() ? std::string(default_car) : std::string(requested_car);
  if (!explicit_slod_request) {
    if (const auto* found = catalog.find_car_by_media(chosen_media)) {
      chosen_media = found->media_name;
    }
  }

  std::string zip_vpath;
  std::string loose_dir_vpath;
  auto try_car_source = [&](std::string_view name) -> bool {
    if (name.empty()) return false;
    const std::string lo = lower_ascii(name);
    const std::string cand = "media/cars/" + lo + ".zip";
    if (vfs.exists(cand)) {
      zip_vpath = cand;
      return true;
    }
    const std::string dir_prefix = "media/cars/" + lo;
    const std::string dir_prefix_slash = dir_prefix + "/";
    const auto dir_files = vfs.list_files(dir_prefix);
    for (const auto& df : dir_files) {
      const std::string dfl = lower_ascii(df);
      if (dfl.size() > dir_prefix_slash.size() &&
          dfl.compare(0, dir_prefix_slash.size(), dir_prefix_slash) == 0 &&
          ends_with_ci(dfl, ".carbin")) {
        loose_dir_vpath = dir_prefix;
        return true;
      }
    }
    return false;
  };

  auto try_with_slod_preference = [&](std::string& media_name) -> bool {
    if (media_name.empty()) return false;
    if (ends_with_ci(media_name, "_slod")) {
      if (try_car_source(media_name)) return true;
      if (media_name.size() > 5) {
        std::string base = media_name.substr(0, media_name.size() - 5);
        if (const auto* found = catalog.find_car_by_media(base)) base = found->media_name;
        if (try_car_source(base)) {
          media_name = std::move(base);
          return true;
        }
      }
      return false;
    }
    if (prefer_slod) {
      const std::string slod_name = media_name + "_slod";
      if (try_car_source(slod_name)) {
        media_name = slod_name;
        return true;
      }
    }
    return try_car_source(media_name);
  };

  if (!try_with_slod_preference(chosen_media)) {
    std::string fallback_media(default_car);
    if (!ends_with_ci(fallback_media, "_slod")) {
      if (const auto* found = catalog.find_car_by_media(fallback_media)) {
        fallback_media = found->media_name;
      }
    }
    if (try_with_slod_preference(fallback_media)) {
      chosen_media = std::move(fallback_media);
    } else {
      for (const auto& f : vfs.list_files("media/cars")) {
        const std::string fl = lower_ascii(f);
        if (ends_with_ci(fl, ".zip") && fl.find("null") == std::string::npos) {
          zip_vpath = f;
          const auto slash = f.find_last_of('/');
          const auto dot = f.find_last_of('.');
          if (slash != std::string::npos && dot != std::string::npos && dot > slash + 1) {
            chosen_media = f.substr(slash + 1, dot - slash - 1);
          }
          break;
        }
        if (ends_with_ci(fl, ".carbin") && fl.find("null") == std::string::npos &&
            (want_slod || fl.find("_slod/") == std::string::npos)) {
          // Loose directory car (e.g. FM4 DLC `media/cars/<media>/<media>.carbin` or `*_slod/`).
          constexpr std::string_view kCarsPrefix = "media/cars/";
          if (fl.size() > kCarsPrefix.size() && fl.compare(0, kCarsPrefix.size(), kCarsPrefix) == 0) {
            const size_t slash = f.find('/', kCarsPrefix.size());
            if (slash != std::string::npos && slash > kCarsPrefix.size()) {
              chosen_media = f.substr(kCarsPrefix.size(), slash - kCarsPrefix.size());
              loose_dir_vpath = "media/cars/" + lower_ascii(chosen_media);
              break;
            }
          }
        }
      }
    }
  }
  if (zip_vpath.empty() && loose_dir_vpath.empty()) {
    error = "no playable car archive found in media/cars/";
    return false;
  }

  const bool using_loose_dir = !loose_dir_vpath.empty();
  const std::string cache_key = lower_ascii(using_loose_dir ? loose_dir_vpath : zip_vpath);
  if (auto it = car_asset_cache_.find(cache_key); it != car_asset_cache_.end() && it->second < cars_.size()) {
    out_asset_index = it->second;
    out_stats = cars_[it->second].stats;
    return true;
  }

  std::vector<uint8_t> zip_bytes;
  std::vector<std::string> member_names;
  if (using_loose_dir) {
    const std::string dir_prefix_slash = lower_ascii(loose_dir_vpath) + "/";
    for (const auto& f : vfs.list_files(loose_dir_vpath)) {
      const std::string fl = lower_ascii(f);
      if (fl.size() > dir_prefix_slash.size() &&
          fl.compare(0, dir_prefix_slash.size(), dir_prefix_slash) == 0) {
        member_names.push_back(f);
      }
    }
    if (member_names.empty()) {
      error = "empty loose car directory: " + loose_dir_vpath;
      return false;
    }
  } else {
    if (!vfs.read_file(zip_vpath, zip_bytes, &error)) return false;
    std::vector<shift::vfs::ZipMemberInfo> members;
    if (!shift::vfs::list_zip_members_from_bytes(zip_bytes, members, &error)) return false;
    member_names.reserve(members.size());
    for (const auto& mi : members) member_names.push_back(mi.name);
  }

  auto read_car_member = [&](const std::string& mem, std::vector<uint8_t>& out, std::string* err_out) -> bool {
    if (using_loose_dir) {
      return vfs.read_file(mem, out, err_out);
    }
    return shift::vfs::read_zip_member_from_bytes(zip_bytes, mem, out, err_out);
  };

  std::string best_carbin;
  std::string cockpit_carbin;
  std::string best_xds;
  std::string lights_xds;
  std::string interior_xds;
  int best_xds_score = -1;
  int lights_score = -1;
  int interior_score = -1;
  for (const auto& m : member_names) {
    const std::string ml = lower_ascii(m);
    if (ends_with_ci(ml, ".carbin")) {
      if (ml.find("cockpit") != std::string::npos && ml.find("damage") == std::string::npos) {
        if (cockpit_carbin.empty() || ml.size() < cockpit_carbin.size()) cockpit_carbin = m;
      } else if (ml.find("damage") == std::string::npos && ml.find("decal") == std::string::npos &&
                 ml.find("wheel") == std::string::npos && ml.find("rotor") == std::string::npos &&
                 ml.find("caliper") == std::string::npos && ml.find("brake") == std::string::npos) {
        if (best_carbin.empty() || ml.size() < best_carbin.size()) best_carbin = m;
      }
    }
    if (ends_with_ci(ml, ".xds")) {
      int score = 0;
      if (ml.find("nodamage_lod0") != std::string::npos) score = 100;
      else if (ml.find("nodamage") != std::string::npos) score = 90;
      else if (ml.find("exterior") != std::string::npos) score = 70;
      else if (ml.find("lod0") != std::string::npos && ml.find("interior") == std::string::npos &&
               ml.find("light") == std::string::npos) score = 60;
      else if (ml.find("damage") == std::string::npos && ml.find("interior") == std::string::npos &&
               ml.find("light") == std::string::npos) score = 40;
      if (score > best_xds_score) {
        best_xds_score = score;
        best_xds = m;
      }
      if (ml.find("light") != std::string::npos && ml.find("damage") == std::string::npos) {
        const int ls = (ml.find("lod0") != std::string::npos) ? 100 : 60;
        if (ls > lights_score) { lights_score = ls; lights_xds = m; }
      }
      if ((ml.find("interior") != std::string::npos || ml.find("cockpit") != std::string::npos) &&
          ml.find("damage") == std::string::npos && ml.find("gauge") == std::string::npos) {
        const int is = (ml.find("lod0") != std::string::npos) ? 100 : 60;
        if (is > interior_score) { interior_score = is; interior_xds = m; }
      }
    }
  }
  if (best_carbin.empty()) {
    for (const auto& m : member_names) {
      if (ends_with_ci(m, ".carbin")) {
        best_carbin = m;
        break;
      }
    }
  }
  if (best_carbin.empty()) {
    error = "no .carbin found inside " + (using_loose_dir ? loose_dir_vpath : zip_vpath);
    return false;
  }

  std::vector<uint8_t> carbin_bytes;
  if (!read_car_member(best_carbin, carbin_bytes, &error)) return false;

  fh1::Carbin carbin;
  if (!fh1::parse_carbin(carbin_bytes, carbin, &error)) return false;

  auto decode_member_xds = [&](const std::string& mem, std::vector<fh1::RgbaImage>& out_levels) -> bool {
    if (mem.empty()) return false;
    std::vector<uint8_t> xbytes;
    if (!read_car_member(mem, xbytes, nullptr)) return false;
    fh1::XdsResult dec = fh1::decode_xds(xbytes, /*base_only=*/false);
    if (dec.levels.empty()) return false;
    out_levels = std::move(dec.levels);
    return true;
  };

  std::vector<fh1::RgbaImage> car_tex_levels;
  const bool has_real_xds = decode_member_xds(best_xds, car_tex_levels);
  std::vector<fh1::RgbaImage> lights_tex_levels;
  const bool has_lights_tex = decode_member_xds(lights_xds, lights_tex_levels);
  std::vector<fh1::RgbaImage> interior_tex_levels;
  const bool has_interior_tex = decode_member_xds(interior_xds, interior_tex_levels);

  if (car_tex_levels.empty()) {
    fh1::RgbaImage fallback;
    fallback.width = 4;
    fallback.height = 4;
    fallback.rgba.assign(4u * 4u * 4u, 0);
    for (size_t i = 0; i < 16; ++i) {
      fallback.rgba[i * 4u + 0] = uint8_t(mat.default_hero_paint[0] * 255.0f);
      fallback.rgba[i * 4u + 1] = uint8_t(mat.default_hero_paint[1] * 255.0f);
      fallback.rgba[i * 4u + 2] = uint8_t(mat.default_hero_paint[2] * 255.0f);
      fallback.rgba[i * 4u + 3] = 0;
    }
    car_tex_levels.push_back(std::move(fallback));
  }

  struct PbrBucket {
    std::vector<MgCarVertex> verts;
    std::unordered_map<uint64_t, std::vector<uint32_t>> groups;
    void add_tri(const MgCarVertex& v0, const MgCarVertex& v1, const MgCarVertex& v2, const ClassifiedCarMat& cm) {
      const uint32_t base = uint32_t(verts.size());
      verts.push_back(v0);
      verts.push_back(v1);
      verts.push_back(v2);
      ClassifiedCarMat tri_cm = cm;
      if (tri_cm.klass == kMatClassLamp && tri_cm.lamp_role == 1u) {
        // Shared 'lights' materials contain both front headlights (+Z) and rear taillights (-Z);
        // route rear-half lamp triangles cleanly to ruby-red taillight/brake role (2).
        const float avg_z = (v0.pos[2] + v1.pos[2] + v2.pos[2]) * (1.0f / 3.0f);
        if (avg_z < -0.15f) tri_cm.lamp_role = 2u;
      }
      const uint64_t key = uint64_t(tri_cm.klass) | (uint64_t(tri_cm.flags) << 8u) |
                           (uint64_t(tri_cm.lamp_role) << 40u) | (uint64_t(tri_cm.tex_slot) << 48u) |
                           (uint64_t(tri_cm.submat) << 56u);
      auto& idx = groups[key];
      idx.push_back(base);
      idx.push_back(base + 1);
      idx.push_back(base + 2);
    }
    void finalize(std::vector<uint32_t>& out_indices, std::vector<CarSubDraw>& out_opaque,
                  std::vector<CarSubDraw>& out_glass) const {
      out_indices.clear();
      out_opaque.clear();
      out_glass.clear();
      for (const auto& [key, g] : groups) {
        if (g.empty()) continue;
        CarSubDraw sd{};
        sd.first_index = uint32_t(out_indices.size());
        sd.index_count = uint32_t(g.size());
        sd.material_class = uint32_t(key & 0xFFu);
        sd.shader_flags = uint32_t((key >> 8u) & 0xFFFFFFFFu);
        sd.lamp_role = uint8_t((key >> 40u) & 0xFFu);
        sd.tex_slot = uint8_t((key >> 48u) & 0xFFu);
        sd.submat = uint8_t((key >> 56u) & 0xFFu);
        out_indices.insert(out_indices.end(), g.begin(), g.end());
        if (sd.material_class == kMatClassGlass) out_glass.push_back(sd);
        else out_opaque.push_back(sd);
      }
    }
  };

  PbrBucket pbr_body_b, pbr_wheel_b, pbr_steer_b, pbr_wing_b;
  PbrBucket pbr_hood_b, pbr_door_left_b, pbr_door_right_b, pbr_trunk_b;
  std::vector<Vertex> body_verts, wheel_verts;
  std::vector<uint32_t> body_indices, wheel_indices;
  float body_min_y = FLT_MAX;
  bool got_wheel_part = false;

  auto should_skip_part = [](std::string_view name) {
    const std::string n = lower_ascii(name);
    return n.find("blur") != std::string::npos || n.find("shadow") != std::string::npos ||
           n.find("coll") != std::string::npos || n.find("proxy") != std::string::npos;
  };

  auto append_carbin_part = [&](const fh1::CarbinPart& part, bool force_steer) {
    if (part.empty_box() || is_upgrade_variant_part(part.name) || should_skip_part(part.name)) return;
    const bool is_wheel = !force_steer && is_wheel_part(part.name);
    if (is_wheel && got_wheel_part) return;
    const bool is_steer = force_steer || (!is_wheel && is_steering_wheel_part(part.name));
    const bool is_wing = !is_wheel && !is_steer && is_active_wing_part(part.name);
    const bool is_hood = !is_wheel && !is_steer && !is_wing && is_hood_part(part.name);
    const bool is_door_l = !is_wheel && !is_steer && !is_wing && !is_hood && is_left_door_part(part.name);
    const bool is_door_r = !is_wheel && !is_steer && !is_wing && !is_hood && !is_door_l && is_right_door_part(part.name);
    const bool is_trunk =
        !is_wheel && !is_steer && !is_wing && !is_hood && !is_door_l && !is_door_r && is_trunk_part(part.name);
    PbrBucket& pbr_dst = is_wheel   ? pbr_wheel_b
                         : is_steer ? pbr_steer_b
                         : is_wing  ? pbr_wing_b
                         : is_hood  ? pbr_hood_b
                         : is_door_l ? pbr_door_left_b
                         : is_door_r ? pbr_door_right_b
                         : is_trunk ? pbr_trunk_b
                                    : pbr_body_b;
    auto& dst_v = is_wheel ? wheel_verts : body_verts;
    auto& dst_i = is_wheel ? wheel_indices : body_indices;

    uint32_t chosen_lod = 0xFFFFFFFFu;
    for (const auto& sub : part.subsections) {
      if (sub.lod == 0) { chosen_lod = 0; break; }
      if (sub.lod == 1 && chosen_lod != 0) chosen_lod = 1;
      if (chosen_lod == 0xFFFFFFFFu) chosen_lod = sub.lod;
    }

    bool emitted_any = false;
    for (const auto& sub : part.subsections) {
      if (sub.lod != chosen_lod) continue;
      const std::string mat_lo = lower_ascii(sub.material);
      if (mat_lo.find("blur") != std::string::npos || mat_lo.find("shadow") != std::string::npos) continue;
      const fh1::CarbinPool& pool = (sub.lod == 0 && !part.lod0_pool.vertices.empty()) ? part.lod0_pool : part.lod_pool;
      if (pool.vertices.empty()) continue;
      const MaterialKind mkind = has_real_xds ? classify_car_material(sub.material, part.name) : MaterialKind::kPaint;
      ClassifiedCarMat cm = has_real_xds
                                ? classify_car_pbr(sub.material, part.name, is_wheel, has_lights_tex, has_interior_tex)
                                : ClassifiedCarMat{is_wheel ? kMatClassRim : kMatClassPaint, kCarFlagMetallic, 0, 0};
      if (cm.klass == kMatClassInterior && cm.tex_slot == 2u && has_interior_tex) cm.flags |= 1u;  // kFlagSlot1
      const auto tris = fh1::carbin_triangle_list(sub);

      // FM3 v2 carbin packed normals can carry tangent-frame bit layouts that facet under high-gloss IBL;
      // derive clean area-weighted smooth vertex normals directly from the mesh topology for v2 carbin parts.
      std::vector<V3> smooth_normals;
      if (carbin.format_version == 2) {
        smooth_normals.assign(pool.vertices.size(), V3{0.0f, 0.0f, 0.0f});
        for (size_t ti = 0; ti + 2 < tris.size(); ti += 3) {
          const uint32_t i0 = tris[ti], i1 = tris[ti + 2], i2 = tris[ti + 1];
          if (i0 >= pool.vertices.size() || i1 >= pool.vertices.size() || i2 >= pool.vertices.size()) continue;
          const auto a = fh1::carbin_position(part, pool.vertices[i0]);
          const auto b = fh1::carbin_position(part, pool.vertices[i1]);
          const auto c = fh1::carbin_position(part, pool.vertices[i2]);
          const V3 p0{a[0], a[1], -a[2]}, p1{b[0], b[1], -b[2]}, p2{c[0], c[1], -c[2]};
          const V3 fn = vcross(p1 - p0, p2 - p0);
          smooth_normals[i0] = smooth_normals[i0] + fn;
          smooth_normals[i1] = smooth_normals[i1] + fn;
          smooth_normals[i2] = smooth_normals[i2] + fn;
        }
        for (auto& sn : smooth_normals) sn = vnorm(sn);
      }

      std::vector<uint32_t> remap(pool.vertices.size(), UINT32_MAX);
      for (size_t ti = 0; ti + 2 < tris.size(); ti += 3) {
        const uint32_t ids[3] = {tris[ti], tris[ti + 2], tris[ti + 1]};
        if (ids[0] >= pool.vertices.size() || ids[1] >= pool.vertices.size() || ids[2] >= pool.vertices.size()) continue;
        emitted_any = true;
        MgCarVertex mv[3]{};
        for (int k = 0; k < 3; ++k) {
          const uint32_t vi = ids[k];
          const auto& cv = pool.vertices[vi];
          const auto p = fh1::carbin_position(part, cv);
          const auto uv0 = fh1::carbin_uv(sub, cv, 0);
          const auto uv1 = fh1::carbin_uv(sub, cv, 1);
          const float px = p[0], py = p[1], pz = -p[2];
          float nx, ny, nz;
          if (!smooth_normals.empty()) {
            nx = smooth_normals[vi].x;
            ny = smooth_normals[vi].y;
            nz = smooth_normals[vi].z;
          } else {
            const auto n = fh1::carbin_normal(cv);
            nx = n[0];
            ny = n[1];
            nz = -n[2];
          }
          const auto fq = normal_to_frame_quat({nx, ny, nz});
          mv[k].pos[0] = px; mv[k].pos[1] = py; mv[k].pos[2] = pz;
          mv[k].frame_q[0] = fq[0]; mv[k].frame_q[1] = fq[1]; mv[k].frame_q[2] = fq[2]; mv[k].frame_q[3] = fq[3];
          mv[k].uv0[0] = uv0[0]; mv[k].uv0[1] = uv0[1];
          mv[k].uv1[0] = uv1[0]; mv[k].uv1[1] = uv1[1];
          mv[k].light[0] = std::max<uint8_t>(cv.lighting[0], 40u);
          mv[k].light[1] = cv.lighting[1];
          mv[k].light[2] = cv.lighting[2];
          mv[k].light[3] = 0u;
          if (!is_wheel && !force_steer) body_min_y = std::min(body_min_y, py);

          if (!force_steer) {
            uint32_t& mapped = remap[vi];
            if (mapped == UINT32_MAX) {
              Vertex out_v{};
              out_v.position[0] = px; out_v.position[1] = py; out_v.position[2] = pz;
              out_v.normal[0] = nx; out_v.normal[1] = ny; out_v.normal[2] = nz;
              out_v.uv[0] = uv0[0]; out_v.uv[1] = uv0[1];
              out_v.occlusion = std::clamp(cv.lighting[0] / 100.0f, 0.35f, 1.0f);
              out_v.kind = float(mkind);
              mapped = uint32_t(dst_v.size());
              dst_v.push_back(out_v);
            }
            dst_i.push_back(mapped);
          }
        }
        pbr_dst.add_tri(mv[0], mv[1], mv[2], cm);
      }
    }
    if (is_wheel && emitted_any) got_wheel_part = true;
  };

  for (const auto& part : carbin.parts) append_carbin_part(part, /*force_steer=*/false);

  // If the exterior .carbin didn't include a steering wheel, pull it from *_cockpit.carbin when present!
  if (pbr_steer_b.verts.empty() && !cockpit_carbin.empty()) {
    std::vector<uint8_t> cbytes;
    fh1::Carbin ccb;
    if (read_car_member(cockpit_carbin, cbytes, nullptr) &&
        fh1::parse_carbin(cbytes, ccb, nullptr)) {
      for (const auto& part : ccb.parts) {
        if (is_steering_wheel_part(part.name)) append_carbin_part(part, /*force_steer=*/true);
      }
    }
  }

  GpuCarAsset asset{};
  if (body_min_y < 0.0f && body_min_y > -3.0f) {
    asset.body_lift_y = -body_min_y + 0.08f;
    asset.body.lift_y = asset.body_lift_y;
    for (auto& v : body_verts) v.position[1] += asset.body_lift_y;
    for (auto& v : pbr_body_b.verts) v.pos[1] += asset.body_lift_y;
    for (auto& v : pbr_steer_b.verts) v.pos[1] += asset.body_lift_y;
    for (auto& v : pbr_wing_b.verts) v.pos[1] += asset.body_lift_y;
    for (auto& v : pbr_hood_b.verts) v.pos[1] += asset.body_lift_y;
    for (auto& v : pbr_door_left_b.verts) v.pos[1] += asset.body_lift_y;
    for (auto& v : pbr_door_right_b.verts) v.pos[1] += asset.body_lift_y;
    for (auto& v : pbr_trunk_b.verts) v.pos[1] += asset.body_lift_y;
  }

  float body_half_w = 0.76f;
  if (!body_verts.empty()) {
    std::array<float, 3> bmin{FLT_MAX, FLT_MAX, FLT_MAX};
    std::array<float, 3> bmax{-FLT_MAX, -FLT_MAX, -FLT_MAX};
    // Measure fender width below side-mirror height so mirrors never push wheels outside the wheel arches.
    float max_x = 0.0f;
    for (const auto& v : body_verts) {
      if (v.position[1] < 0.72f) max_x = std::max(max_x, std::fabs(v.position[0]));
      for (int k = 0; k < 3; ++k) {
        bmin[size_t(k)] = std::min(bmin[size_t(k)], v.position[k]);
        bmax[size_t(k)] = std::max(bmax[size_t(k)], v.position[k]);
      }
    }
    if (bmax[0] > bmin[0] + 0.4f && bmax[2] > bmin[2] + 1.0f) {
      asset.bmin = bmin;
      asset.bmax = bmax;
    }
    if (max_x < 0.50f) {
      for (const auto& v : body_verts) max_x = std::max(max_x, std::fabs(v.position[0]));
    }
    if (max_x > 0.55f && max_x < 1.35f) body_half_w = std::clamp(max_x - 0.16f, 0.66f, 0.84f);
  }
  asset.half_track_x = body_half_w;
  asset.wheel.lift_y = body_half_w;

  // Upload PBR car textures + descriptor sets (body, optional lights, optional interior).
  if (!upload_rgba_image(car_tex_levels, true, asset.body_tex, error) ||
      !allocate_car_mat_set(asset.body_tex.view, asset.body_mat_set, error)) {
    return false;
  }
  if (has_lights_tex) {
    std::string lerr;
    if (upload_rgba_image(lights_tex_levels, true, asset.lights_tex, lerr)) {
      (void)allocate_car_mat_set(asset.lights_tex.view, asset.lights_mat_set, lerr);
    }
  }
  if (has_interior_tex) {
    std::string ierr;
    if (upload_rgba_image(interior_tex_levels, true, asset.interior_tex, ierr)) {
      (void)allocate_car_mat_set(asset.interior_tex.view, asset.interior_mat_set, ierr);
    }
  }

  auto compute_centroid = [](const std::vector<MgCarVertex>& vs) -> std::array<float, 3> {
    if (vs.empty()) return {0.0f, 0.0f, 0.0f};
    double sx = 0, sy = 0, sz = 0;
    for (const auto& v : vs) { sx += v.pos[0]; sy += v.pos[1]; sz += v.pos[2]; }
    const double inv = 1.0 / double(vs.size());
    return {float(sx * inv), float(sy * inv), float(sz * inv)};
  };

  auto compute_hood_pivot = [](const std::vector<MgCarVertex>& vs) -> std::array<float, 3> {
    if (vs.empty()) return {0.0f, 0.0f, 0.0f};
    float min_x = FLT_MAX, max_x = -FLT_MAX, max_y = -FLT_MAX, min_z = FLT_MAX, max_z = -FLT_MAX;
    for (const auto& v : vs) {
      min_x = std::min(min_x, v.pos[0]);
      max_x = std::max(max_x, v.pos[0]);
      max_y = std::max(max_y, v.pos[1]);
      min_z = std::min(min_z, v.pos[2]);
      max_z = std::max(max_z, v.pos[2]);
    }
    const float rear_band = min_z + std::max(0.08f, (max_z - min_z) * 0.18f);
    float hinge_y = -FLT_MAX;
    for (const auto& v : vs) {
      if (v.pos[2] <= rear_band) hinge_y = std::max(hinge_y, v.pos[1]);
    }
    if (hinge_y <= -1e10f) hinge_y = max_y;
    return {0.5f * (min_x + max_x), hinge_y, min_z};
  };

  auto compute_door_pivot = [](const std::vector<MgCarVertex>& vs, bool is_right) -> std::array<float, 3> {
    if (vs.empty()) return {0.0f, 0.0f, 0.0f};
    float min_x = FLT_MAX, max_x = -FLT_MAX, min_y = FLT_MAX, max_y = -FLT_MAX, max_z = -FLT_MAX;
    for (const auto& v : vs) {
      min_x = std::min(min_x, v.pos[0]);
      max_x = std::max(max_x, v.pos[0]);
      min_y = std::min(min_y, v.pos[1]);
      max_y = std::max(max_y, v.pos[1]);
      max_z = std::max(max_z, v.pos[2]);
    }
    return {is_right ? max_x : min_x, 0.5f * (min_y + max_y), max_z};
  };

  auto compute_trunk_pivot = [](const std::vector<MgCarVertex>& vs) -> std::array<float, 3> {
    if (vs.empty()) return {0.0f, 0.0f, 0.0f};
    float min_x = FLT_MAX, max_x = -FLT_MAX, max_y = -FLT_MAX, min_z = FLT_MAX, max_z = -FLT_MAX;
    for (const auto& v : vs) {
      min_x = std::min(min_x, v.pos[0]);
      max_x = std::max(max_x, v.pos[0]);
      max_y = std::max(max_y, v.pos[1]);
      min_z = std::min(min_z, v.pos[2]);
      max_z = std::max(max_z, v.pos[2]);
    }
    const float front_band = max_z - std::max(0.08f, (max_z - min_z) * 0.18f);
    float hinge_y = -FLT_MAX;
    for (const auto& v : vs) {
      if (v.pos[2] >= front_band) hinge_y = std::max(hinge_y, v.pos[1]);
    }
    if (hinge_y <= -1e10f) hinge_y = max_y;
    return {0.5f * (min_x + max_x), hinge_y, max_z};
  };

  {
    std::vector<uint32_t> pind;
    std::vector<CarSubDraw> op, gl;
    pbr_body_b.finalize(pind, op, gl);
    if (!upload_pbr_car_mesh(pbr_body_b.verts.data(), pbr_body_b.verts.size(), pind, std::move(op), std::move(gl),
                             {0.0f, 0.0f, 0.0f}, asset.pbr_body, error)) {
      return false;
    }
    if (!pbr_steer_b.verts.empty()) {
      pbr_steer_b.finalize(pind, op, gl);
      (void)upload_pbr_car_mesh(pbr_steer_b.verts.data(), pbr_steer_b.verts.size(), pind, std::move(op), std::move(gl),
                                compute_centroid(pbr_steer_b.verts), asset.pbr_steering_wheel, error);
    }
    if (!pbr_wing_b.verts.empty()) {
      pbr_wing_b.finalize(pind, op, gl);
      (void)upload_pbr_car_mesh(pbr_wing_b.verts.data(), pbr_wing_b.verts.size(), pind, std::move(op), std::move(gl),
                                compute_centroid(pbr_wing_b.verts), asset.pbr_active_wing, error);
    }
    if (!pbr_hood_b.verts.empty()) {
      pbr_hood_b.finalize(pind, op, gl);
      (void)upload_pbr_car_mesh(pbr_hood_b.verts.data(), pbr_hood_b.verts.size(), pind, std::move(op), std::move(gl),
                                compute_hood_pivot(pbr_hood_b.verts), asset.pbr_hood, error);
    }
    if (!pbr_door_left_b.verts.empty()) {
      pbr_door_left_b.finalize(pind, op, gl);
      (void)upload_pbr_car_mesh(pbr_door_left_b.verts.data(), pbr_door_left_b.verts.size(), pind, std::move(op),
                                std::move(gl), compute_door_pivot(pbr_door_left_b.verts, /*is_right=*/false),
                                asset.pbr_door_left, error);
    }
    if (!pbr_door_right_b.verts.empty()) {
      pbr_door_right_b.finalize(pind, op, gl);
      (void)upload_pbr_car_mesh(pbr_door_right_b.verts.data(), pbr_door_right_b.verts.size(), pind, std::move(op),
                                std::move(gl), compute_door_pivot(pbr_door_right_b.verts, /*is_right=*/true),
                                asset.pbr_door_right, error);
    }
    if (!pbr_trunk_b.verts.empty()) {
      pbr_trunk_b.finalize(pind, op, gl);
      (void)upload_pbr_car_mesh(pbr_trunk_b.verts.data(), pbr_trunk_b.verts.size(), pind, std::move(op), std::move(gl),
                                compute_trunk_pivot(pbr_trunk_b.verts), asset.pbr_trunk, error);
    }
  }

  if (!upload_mesh(body_verts, body_indices, car_tex_levels, asset.body, error)) return false;

  // Build WorldVertex shadow-caster copy of the car body so vehicles cast crisp real-time CSM shadows!
  if (!body_verts.empty() && !body_indices.empty()) {
    std::vector<WorldVertex> sv;
    sv.reserve(body_verts.size());
    for (const auto& v : body_verts) {
      WorldVertex wv{};
      wv.position[0] = v.position[0];
      wv.position[1] = v.position[1];
      wv.position[2] = v.position[2];
      wv.normal[0] = pack_snorm8(v.normal[0]);
      wv.normal[1] = pack_snorm8(v.normal[1]);
      wv.normal[2] = pack_snorm8(v.normal[2]);
      wv.colour[0] = wv.colour[1] = wv.colour[2] = wv.colour[3] = 255;
      sv.push_back(wv);
    }
    WorldGpuChunk tmp_s{};
    std::string serr;
    if (upload_world_chunk(sv.data(), sv.size(), body_indices, default_world_mat_.mat_set, {-2, -1, -3}, {2, 2, 3},
                           {1, 1, 1, 1}, 0u, 0, true, 0, tmp_s, serr)) {
      asset.shadow_vb = tmp_s.vb;
      asset.shadow_ib = tmp_s.ib;
      asset.shadow_index_count = tmp_s.index_count;
    }
  }

  bool real_wheel = !wheel_verts.empty() && !wheel_indices.empty();
  if (real_wheel && ends_with_ci(chosen_media, "_slod")) {
    bool has_tyre_mat = false;
    for (const auto& kv : pbr_wheel_b.groups) {
      if (uint32_t(kv.first & 0xFFu) == kMatClassTyre) {
        has_tyre_mat = true;
        break;
      }
    }
    if (!has_tyre_mat) {
      // Autovista *_SLOD separates outer tyre rubber from inner wheel barrels; pull the complete
      // real rim+tyre wheel mesh from the matching base `<media>.carbin` when present.
      wheel_verts.clear();
      wheel_indices.clear();
      pbr_wheel_b.verts.clear();
      pbr_wheel_b.groups.clear();
      real_wheel = false;
      const std::string base_lo = lower_ascii(chosen_media.substr(0, chosen_media.size() - 5u));
      const std::string base_cb_vpath = "media/cars/" + base_lo + "/" + base_lo + ".carbin";
      std::vector<uint8_t> bbytes;
      fh1::Carbin bcb;
      if (vfs.read_file(base_cb_vpath, bbytes, nullptr) && fh1::parse_carbin(bbytes, bcb, nullptr)) {
        got_wheel_part = false;
        for (const auto& bpart : bcb.parts) {
          if (is_wheel_part(bpart.name)) {
            append_carbin_part(bpart, /*force_steer=*/false);
            if (got_wheel_part) break;
          }
        }
        real_wheel = !wheel_verts.empty() && !wheel_indices.empty();
      }
    }
  }
  std::vector<fh1::RgbaImage> wheel_tex = car_tex_levels;
  if (!real_wheel) {
    build_procedural_wheel_mesh(wheel_verts, wheel_indices, wheel_tex);
    std::vector<MgCarVertex> wmv;
    wmv.reserve(wheel_verts.size());
    for (const auto& v : wheel_verts) {
      const auto fq = normal_to_frame_quat({v.normal[0], v.normal[1], v.normal[2]});
      wmv.push_back(MgCarVertex{{v.position[0], v.position[1], v.position[2]}, {fq[0], fq[1], fq[2], fq[3]},
                                {v.uv[0], v.uv[1]}, {0.0f, 0.0f}, {220, 220, 220, 0}});
    }
    std::vector<CarSubDraw> wop = {{0, uint32_t(wheel_indices.size()), kMatClassRim, kCarFlagNoSlot0, 0, 0}};
    (void)upload_pbr_car_mesh(wmv.data(), wmv.size(), wheel_indices, std::move(wop), {}, {0, 0, 0}, asset.pbr_wheel,
                              error);
  } else {
    float cx = 0, cy = 0, cz = 0;
    for (const auto& v : wheel_verts) {
      cx += v.position[0]; cy += v.position[1]; cz += v.position[2];
    }
    const float inv = 1.0f / float(wheel_verts.size());
    cx *= inv; cy *= inv; cz *= inv;
    for (auto& v : wheel_verts) { v.position[0] -= cx; v.position[1] -= cy; v.position[2] -= cz; }
    for (auto& v : pbr_wheel_b.verts) { v.pos[0] -= cx; v.pos[1] -= cy; v.pos[2] -= cz; }
    std::vector<uint32_t> wind;
    std::vector<CarSubDraw> wop, wgl;
    pbr_wheel_b.finalize(wind, wop, wgl);
    (void)upload_pbr_car_mesh(pbr_wheel_b.verts.data(), pbr_wheel_b.verts.size(), wind, std::move(wop), std::move(wgl),
                              {0, 0, 0}, asset.pbr_wheel, error);
  }
  if (!upload_mesh(wheel_verts, wheel_indices, wheel_tex, asset.wheel, error)) return false;

  if (!cached_brake_probed_) {
    cached_brake_probed_ = true;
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
                cached_brake_indices_.push_back(uint32_t(cached_brake_verts_.size()));
                cached_brake_verts_.push_back(Vertex{{p[0], p[1], -p[2]}, {n[0], n[1], -n[2]}, {0.25f, 0.5f}, 0.9f,
                                                     float(MaterialKind::kTextured)});
              }
            }
            break;
          }
        }
        if (!cached_brake_verts_.empty()) {
          cached_brake_real_ = true;
          break;
        }
      }
    }
  }
  std::vector<Vertex> brake_verts = cached_brake_verts_;
  std::vector<uint32_t> brake_indices = cached_brake_indices_;
  std::vector<fh1::RgbaImage> brake_tex;
  bool real_brake = cached_brake_real_;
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
  {
    std::vector<MgCarVertex> bmv;
    bmv.reserve(brake_verts.size());
    for (const auto& v : brake_verts) {
      const auto fq = normal_to_frame_quat({v.normal[0], v.normal[1], v.normal[2]});
      bmv.push_back(MgCarVertex{{v.position[0], v.position[1], v.position[2]}, {fq[0], fq[1], fq[2], fq[3]},
                                {v.uv[0], v.uv[1]}, {0.0f, 0.0f}, {220, 220, 220, 0}});
    }
    std::vector<CarSubDraw> bop = {{0, uint32_t(brake_indices.size()), kMatClassCaliper, kCarFlagNoSlot0, 0, 0}};
    (void)upload_pbr_car_mesh(bmv.data(), bmv.size(), brake_indices, std::move(bop), {}, {0, 0, 0}, asset.pbr_brake,
                              error);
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
  stats.is_slod = ends_with_ci(chosen_media, "_slod") ||
                  lower_ascii(using_loose_dir ? loose_dir_vpath : zip_vpath).find("_slod") != std::string::npos;
  stats.has_hood_mesh = !asset.pbr_hood.opaque_draws.empty() || !asset.pbr_hood.glass_draws.empty();
  stats.has_door_left_mesh = !asset.pbr_door_left.opaque_draws.empty() || !asset.pbr_door_left.glass_draws.empty();
  stats.has_door_right_mesh = !asset.pbr_door_right.opaque_draws.empty() || !asset.pbr_door_right.glass_draws.empty();
  stats.has_trunk_mesh = !asset.pbr_trunk.opaque_draws.empty() || !asset.pbr_trunk.glass_draws.empty();

  asset.stats = stats;
  out_stats = stats;
  out_asset_index = cars_.size();
  car_asset_cache_[cache_key] = out_asset_index;
  cars_.push_back(std::move(asset));
  return true;
}

bool MultiGameGpuHost::upload_procedural_car(std::string_view media_name, const std::array<float, 3>& paint_rgb,
                                             LoadedCarStats& out_stats, size_t& out_asset_idx, std::string& error) {
  std::vector<Vertex> body_verts;
  std::vector<uint32_t> body_indices;

  auto push_quad = [&](V3 p0, V3 p1, V3 p2, V3 p3, float u, float v, float occ, MaterialKind k) {
    const V3 n = vnorm(vcross(p1 - p0, p2 - p0));
    const uint32_t base = uint32_t(body_verts.size());
    for (const V3& p : {p0, p1, p2, p3}) {
      body_verts.push_back(Vertex{{p.x, p.y, p.z}, {n.x, n.y, n.z}, {u, v}, occ, float(k)});
    }
    body_indices.insert(body_indices.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
  };

  auto push_box = [&](float x0, float x1, float y0, float y1, float z0, float z1, float u, float v, float occ,
                      MaterialKind k) {
    // +Y top, -Y bottom, +Z front, -Z rear, +X right, -X left
    push_quad({x0, y1, z0}, {x0, y1, z1}, {x1, y1, z1}, {x1, y1, z0}, u, v, occ, k);
    push_quad({x0, y0, z1}, {x0, y0, z0}, {x1, y0, z0}, {x1, y0, z1}, u, v, occ * 0.65f, k);
    push_quad({x0, y0, z1}, {x1, y0, z1}, {x1, y1, z1}, {x0, y1, z1}, u, v, occ * 0.92f, k);
    push_quad({x1, y0, z0}, {x0, y0, z0}, {x0, y1, z0}, {x1, y1, z0}, u, v, occ * 0.88f, k);
    push_quad({x1, y0, z1}, {x1, y0, z0}, {x1, y1, z0}, {x1, y1, z1}, u, v, occ * 0.90f, k);
    push_quad({x0, y0, z0}, {x0, y0, z1}, {x0, y1, z1}, {x0, y1, z0}, u, v, occ * 0.90f, k);
  };

  // UV layout in the 64x64 procedural atlas:
  //   (0.25, 0.25): car paint (alpha = 0 so car.frag uses per-car pc.paint.rgb)
  //   (0.75, 0.25): dark carbon weave (splitter, skirts, diffuser, rear GT wing)
  //   (0.25, 0.75): tinted cyan-blue glass (windshield & greenhouse)
  //   (0.625, 0.75): xenon headlight white
  //   (0.875, 0.75): crimson LED taillight bar
  constexpr float kPaintU = 0.25f, kPaintV = 0.25f;
  constexpr float kCarbonU = 0.75f, kCarbonV = 0.25f;
  constexpr float kGlassU = 0.25f, kGlassV = 0.75f;
  constexpr float kHeadU = 0.625f, kHeadV = 0.75f;
  constexpr float kTailU = 0.875f, kTailV = 0.75f;

  // 1. Sculpted GT main tub, tapered nose hood, rear deck & flared fenders.
  push_box(-0.88f, 0.88f, 0.24f, 0.74f, -1.96f, 1.38f, kPaintU, kPaintV, 0.95f, MaterialKind::kPaint);
  // Sloped front nose section (z: 1.38 -> 2.24, tapering y: 0.74 -> 0.46, x: +-0.86 -> +-0.76).
  {
    const V3 bl0{-0.86f, 0.24f, 1.38f}, br0{0.86f, 0.24f, 1.38f};
    const V3 tl0{-0.86f, 0.74f, 1.38f}, tr0{0.86f, 0.74f, 1.38f};
    const V3 bl1{-0.76f, 0.23f, 2.24f}, br1{0.76f, 0.23f, 2.24f};
    const V3 tl1{-0.74f, 0.48f, 2.24f}, tr1{0.74f, 0.48f, 2.24f};
    push_quad(tl0, tl1, tr1, tr0, kPaintU, kPaintV, 0.98f, MaterialKind::kPaint);  // hood
    push_quad(bl1, br1, tr1, tl1, kPaintU, kPaintV, 0.90f, MaterialKind::kPaint);  // front bumper
    push_quad(br0, br1, tr1, tr0, kPaintU, kPaintV, 0.92f, MaterialKind::kPaint);  // right front fender
    push_quad(bl1, bl0, tl0, tl1, kPaintU, kPaintV, 0.92f, MaterialKind::kPaint);  // left front fender
    push_quad(bl1, bl0, br0, br1, kCarbonU, kCarbonV, 0.60f, MaterialKind::kTextured);
  }
  // Sculpted rear deck & tail (z: -2.18 -> -0.82).
  push_box(-0.90f, 0.90f, 0.28f, 0.80f, -2.16f, -0.86f, kPaintU, kPaintV, 0.94f, MaterialKind::kPaint);
  // Widebody fender flares over front and rear axles.
  push_box(-0.94f, -0.86f, 0.40f, 0.74f, 0.88f, 1.74f, kPaintU, kPaintV, 0.92f, MaterialKind::kPaint);
  push_box(0.86f, 0.94f, 0.40f, 0.74f, 0.88f, 1.74f, kPaintU, kPaintV, 0.92f, MaterialKind::kPaint);
  push_box(-0.95f, -0.87f, 0.40f, 0.78f, -1.72f, -0.84f, kPaintU, kPaintV, 0.92f, MaterialKind::kPaint);
  push_box(0.87f, 0.95f, 0.40f, 0.78f, -1.72f, -0.84f, kPaintU, kPaintV, 0.92f, MaterialKind::kPaint);

  // 2. Aerodynamic cockpit greenhouse (glass windshield/windows + painted roof).
  {
    const V3 flb{-0.70f, 0.74f, 0.92f}, frb{0.70f, 0.74f, 0.92f};
    const V3 rlb{-0.72f, 0.78f, -0.96f}, rrb{0.72f, 0.78f, -0.96f};
    const V3 flt{-0.54f, 1.18f, 0.22f}, frt{0.54f, 1.18f, 0.22f};
    const V3 rlt{-0.54f, 1.18f, -0.44f}, rrt{0.54f, 1.18f, -0.44f};
    push_quad(rlt, flt, frt, rrt, kPaintU, kPaintV, 1.0f, MaterialKind::kPaint);   // roof
    push_quad(flb, frb, frt, flt, kGlassU, kGlassV, 0.98f, MaterialKind::kGlass);  // windshield
    push_quad(rrb, rlb, rlt, rrt, kGlassU, kGlassV, 0.95f, MaterialKind::kGlass);  // rear glass
    push_quad(frb, rrb, rrt, frt, kGlassU, kGlassV, 0.92f, MaterialKind::kGlass);  // right side glass
    push_quad(rlb, flb, flt, rlt, kGlassU, kGlassV, 0.92f, MaterialKind::kGlass);  // left side glass
  }

  // 3. Carbon front splitter, side skirts, and rear diffuser.
  push_box(-0.92f, 0.92f, 0.16f, 0.23f, 1.90f, 2.34f, kCarbonU, kCarbonV, 0.85f, MaterialKind::kTextured);
  push_box(-0.92f, -0.84f, 0.17f, 0.25f, -0.88f, 0.92f, kCarbonU, kCarbonV, 0.82f, MaterialKind::kTextured);
  push_box(0.84f, 0.92f, 0.17f, 0.25f, -0.88f, 0.92f, kCarbonU, kCarbonV, 0.82f, MaterialKind::kTextured);
  push_box(-0.84f, 0.84f, 0.18f, 0.36f, -2.22f, -2.02f, kCarbonU, kCarbonV, 0.80f, MaterialKind::kTextured);

  // 4. Rear GT wing (twin pylons + aero mainplane + endplates).
  push_box(-0.50f, -0.44f, 0.78f, 1.15f, -2.02f, -1.86f, kCarbonU, kCarbonV, 0.88f, MaterialKind::kTextured);
  push_box(0.44f, 0.50f, 0.78f, 1.15f, -2.02f, -1.86f, kCarbonU, kCarbonV, 0.88f, MaterialKind::kTextured);
  push_box(-0.90f, 0.90f, 1.13f, 1.19f, -2.18f, -1.84f, kCarbonU, kCarbonV, 0.95f, MaterialKind::kTextured);
  push_box(-0.92f, -0.89f, 1.05f, 1.25f, -2.20f, -1.82f, kPaintU, kPaintV, 0.95f, MaterialKind::kPaint);
  push_box(0.89f, 0.92f, 1.05f, 1.25f, -2.20f, -1.82f, kPaintU, kPaintV, 0.95f, MaterialKind::kPaint);

  // 5. Xenon headlights & full-width crimson LED taillight bar.
  push_box(-0.72f, -0.44f, 0.44f, 0.54f, 2.16f, 2.26f, kHeadU, kHeadV, 1.0f, MaterialKind::kTextured);
  push_box(0.44f, 0.72f, 0.44f, 0.54f, 2.16f, 2.26f, kHeadU, kHeadV, 1.0f, MaterialKind::kTextured);
  push_box(-0.82f, 0.82f, 0.60f, 0.69f, -2.19f, -2.14f, kTailU, kTailV, 1.0f, MaterialKind::kTextured);

  // Build 64x64 procedural car detail atlas.
  fh1::RgbaImage atlas;
  atlas.width = 64;
  atlas.height = 64;
  atlas.rgba.resize(64u * 64u * 4u, 255);
  const uint8_t pr = uint8_t(std::clamp(paint_rgb[0] * 255.0f, 0.0f, 255.0f));
  const uint8_t pg = uint8_t(std::clamp(paint_rgb[1] * 255.0f, 0.0f, 255.0f));
  const uint8_t pb = uint8_t(std::clamp(paint_rgb[2] * 255.0f, 0.0f, 255.0f));
  for (uint32_t y = 0; y < 64; ++y) {
    for (uint32_t x = 0; x < 64; ++x) {
      const size_t idx = (size_t(y) * 64u + size_t(x)) * 4u;
      if (y < 32 && x < 32) {
        // Paint quadrant: alpha=0 lets car.frag render per-car pc.paint.rgb cleanly.
        atlas.rgba[idx + 0] = pr;
        atlas.rgba[idx + 1] = pg;
        atlas.rgba[idx + 2] = pb;
        atlas.rgba[idx + 3] = 0;
      } else if (y < 32 && x >= 32) {
        // Carbon weave.
        const uint8_t v = uint8_t(((x + y) % 4 < 2) ? 32 : 46);
        atlas.rgba[idx + 0] = v;
        atlas.rgba[idx + 1] = uint8_t(v + 2);
        atlas.rgba[idx + 2] = uint8_t(v + 6);
        atlas.rgba[idx + 3] = 255;
      } else if (y >= 32 && x < 32) {
        // Tinted cockpit glass.
        atlas.rgba[idx + 0] = 108;
        atlas.rgba[idx + 1] = 152;
        atlas.rgba[idx + 2] = 198;
        atlas.rgba[idx + 3] = 255;
      } else if (x < 48) {
        // Xenon headlight.
        atlas.rgba[idx + 0] = 245;
        atlas.rgba[idx + 1] = 250;
        atlas.rgba[idx + 2] = 255;
        atlas.rgba[idx + 3] = 255;
      } else {
        // Crimson LED taillight.
        atlas.rgba[idx + 0] = 238;
        atlas.rgba[idx + 1] = 32;
        atlas.rgba[idx + 2] = 30;
        atlas.rgba[idx + 3] = 255;
      }
    }
  }
  const std::vector<fh1::RgbaImage> car_tex_levels = {std::move(atlas)};

  GpuCarAsset asset{};
  asset.body_lift_y = 0.0f;
  asset.half_track_x = 0.80f;
  if (!body_verts.empty()) {
    std::array<float, 3> bmin{FLT_MAX, FLT_MAX, FLT_MAX};
    std::array<float, 3> bmax{-FLT_MAX, -FLT_MAX, -FLT_MAX};
    for (const auto& v : body_verts) {
      for (int k = 0; k < 3; ++k) {
        bmin[size_t(k)] = std::min(bmin[size_t(k)], v.position[k]);
        bmax[size_t(k)] = std::max(bmax[size_t(k)], v.position[k]);
      }
    }
    if (bmax[0] > bmin[0] + 0.4f && bmax[2] > bmin[2] + 1.0f) {
      asset.bmin = bmin;
      asset.bmax = bmax;
    }
  }
  asset.body.lift_y = 0.0f;
  asset.wheel.lift_y = 0.80f;
  if (!upload_rgba_image(car_tex_levels, true, asset.body_tex, error) ||
      !allocate_car_mat_set(asset.body_tex.view, asset.body_mat_set, error)) {
    return false;
  }
  {
    std::vector<MgCarVertex> pmv;
    pmv.reserve(body_verts.size());
    for (const auto& v : body_verts) {
      const auto fq = normal_to_frame_quat({v.normal[0], v.normal[1], v.normal[2]});
      pmv.push_back(MgCarVertex{{v.position[0], v.position[1], v.position[2]}, {fq[0], fq[1], fq[2], fq[3]},
                                {v.uv[0], v.uv[1]}, {0.0f, 0.0f}, {uint8_t(v.occlusion * 100.0f), 0, 0, 0}});
    }
    std::vector<uint32_t> op_idx, gl_idx;
    for (size_t i = 0; i + 2 < body_indices.size(); i += 3) {
      const bool is_g = (body_verts[body_indices[i]].kind == float(MaterialKind::kGlass));
      auto& dst = is_g ? gl_idx : op_idx;
      dst.push_back(body_indices[i]); dst.push_back(body_indices[i + 1]); dst.push_back(body_indices[i + 2]);
    }
    std::vector<uint32_t> comb = op_idx;
    comb.insert(comb.end(), gl_idx.begin(), gl_idx.end());
    std::vector<CarSubDraw> op_d, gl_d;
    if (!op_idx.empty()) op_d.push_back({0, uint32_t(op_idx.size()), kMatClassPaint, kCarFlagMetallic, 0, 0});
    if (!gl_idx.empty()) gl_d.push_back({uint32_t(op_idx.size()), uint32_t(gl_idx.size()), kMatClassGlass, 0, 0, 0});
    if (!upload_pbr_car_mesh(pmv.data(), pmv.size(), comb, std::move(op_d), std::move(gl_d), {0, 0, 0}, asset.pbr_body,
                             error)) {
      return false;
    }
  }
  if (!upload_mesh(body_verts, body_indices, car_tex_levels, asset.body, error)) return false;

  // Build shadow-caster copy so procedural vehicles cast real-time CSM shadows when active.
  if (!body_verts.empty() && !body_indices.empty()) {
    std::vector<WorldVertex> sv;
    sv.reserve(body_verts.size());
    for (const auto& v : body_verts) {
      WorldVertex wv{};
      wv.position[0] = v.position[0];
      wv.position[1] = v.position[1];
      wv.position[2] = v.position[2];
      wv.normal[0] = pack_snorm8(v.normal[0]);
      wv.normal[1] = pack_snorm8(v.normal[1]);
      wv.normal[2] = pack_snorm8(v.normal[2]);
      wv.colour[0] = wv.colour[1] = wv.colour[2] = wv.colour[3] = 255;
      sv.push_back(wv);
    }
    WorldGpuChunk tmp_s{};
    std::string serr;
    if (upload_world_chunk(sv.data(), sv.size(), body_indices, default_world_mat_.mat_set, {-2, -1, -3}, {2, 2, 3},
                           {1, 1, 1, 1}, 0u, 0, true, 0, tmp_s, serr)) {
      asset.shadow_vb = tmp_s.vb;
      asset.shadow_ib = tmp_s.ib;
      asset.shadow_index_count = tmp_s.index_count;
    }
  }

  std::vector<Vertex> wheel_verts;
  std::vector<uint32_t> wheel_indices;
  std::vector<fh1::RgbaImage> wheel_tex;
  build_procedural_wheel_mesh(wheel_verts, wheel_indices, wheel_tex);
  {
    std::vector<MgCarVertex> wmv;
    wmv.reserve(wheel_verts.size());
    for (const auto& v : wheel_verts) {
      const auto fq = normal_to_frame_quat({v.normal[0], v.normal[1], v.normal[2]});
      wmv.push_back(MgCarVertex{{v.position[0], v.position[1], v.position[2]}, {fq[0], fq[1], fq[2], fq[3]},
                                {v.uv[0], v.uv[1]}, {0.0f, 0.0f}, {220, 220, 220, 0}});
    }
    std::vector<CarSubDraw> wop = {{0, uint32_t(wheel_indices.size()), kMatClassRim, kCarFlagNoSlot0, 0, 0}};
    (void)upload_pbr_car_mesh(wmv.data(), wmv.size(), wheel_indices, std::move(wop), {}, {0, 0, 0}, asset.pbr_wheel,
                              error);
  }
  if (!upload_mesh(wheel_verts, wheel_indices, wheel_tex, asset.wheel, error)) return false;

  std::vector<Vertex> brake_verts;
  std::vector<uint32_t> brake_indices;
  std::vector<fh1::RgbaImage> brake_tex;
  build_procedural_brake_mesh(brake_verts, brake_indices, brake_tex);
  {
    std::vector<MgCarVertex> bmv;
    bmv.reserve(brake_verts.size());
    for (const auto& v : brake_verts) {
      const auto fq = normal_to_frame_quat({v.normal[0], v.normal[1], v.normal[2]});
      bmv.push_back(MgCarVertex{{v.position[0], v.position[1], v.position[2]}, {fq[0], fq[1], fq[2], fq[3]},
                                {v.uv[0], v.uv[1]}, {0.0f, 0.0f}, {220, 220, 220, 0}});
    }
    std::vector<CarSubDraw> bop = {{0, uint32_t(brake_indices.size()), kMatClassCaliper, kCarFlagNoSlot0, 0, 0}};
    (void)upload_pbr_car_mesh(bmv.data(), bmv.size(), brake_indices, std::move(bop), {}, {0, 0, 0}, asset.pbr_brake,
                              error);
  }
  if (!upload_mesh(brake_verts, brake_indices, brake_tex, asset.brake, error)) return false;

  LoadedCarStats stats{};
  stats.media_name = media_name.empty() ? std::string("procedural_gt") : std::string(media_name);
  stats.carbin_member = "procedural_gt";
  stats.texture_member = "procedural_atlas";
  stats.format_version = 0;
  stats.tex_width = car_tex_levels[0].width;
  stats.tex_height = car_tex_levels[0].height;
  stats.part_count = 6;
  stats.body_triangles = body_indices.size() / 3;
  stats.wheel_triangles = wheel_indices.size() / 3;
  stats.brake_triangles = brake_indices.size() / 3;
  stats.has_real_xds_texture = false;
  stats.has_real_wheel_mesh = false;
  stats.has_real_brake_mesh = false;

  asset.stats = stats;
  out_stats = stats;
  out_asset_idx = cars_.size();
  cars_.push_back(std::move(asset));
  return true;
}

void MultiGameGpuHost::set_frame_state(const float view_proj[16], const std::array<float, 3>& eye,
                                       const world::SkyLightingSample& sky, std::span<const GpuCarPose> cars,
                                       const world::TodState* tod_state, float real_time_sec) {
  std::memcpy(view_proj_, view_proj, sizeof(view_proj_));
  eye_ = eye;
  sky_sample_ = sky;
  frame_cars_.assign(cars.begin(), cars.end());
  if (tod_state) {
    tod_state_ = *tod_state;
    has_tod_state_ = true;
  } else {
    has_tod_state_ = false;
  }
  real_time_sec_ = real_time_sec;
  r_.scene_.clear[0] = sky.sky_horizon_rgb[0];
  r_.scene_.clear[1] = sky.sky_horizon_rgb[1];
  r_.scene_.clear[2] = sky.sky_horizon_rgb[2];
  r_.scene_.clear[3] = 1.0f;
}

void MultiGameGpuHost::update_regional_grading(float dt_sec) {
  const float target_w = regional_grading_.active ? 1.0f : 0.0f;
  if (!smooth_grading_init_ || dt_sec <= 1e-5f) {
    smooth_grading_ = regional_grading_;
    regional_blend_weight_ = target_w;
    smooth_grading_init_ = true;
  } else {
    const float alpha = 1.0f - std::exp(-std::clamp(dt_sec, 0.0f, 0.25f) / 1.25f);
    auto lerp_f = [alpha](float a, float b) { return a + (b - a) * alpha; };
    regional_blend_weight_ = lerp_f(regional_blend_weight_, target_w);
    if (regional_grading_.active) {
      for (size_t k = 0; k < 3; ++k) {
        smooth_grading_.tint_rgb[k] = lerp_f(smooth_grading_.tint_rgb[k], regional_grading_.tint_rgb[k]);
        smooth_grading_.fog_rgb[k] = lerp_f(smooth_grading_.fog_rgb[k], regional_grading_.fog_rgb[k]);
      }
      smooth_grading_.fog_density = lerp_f(smooth_grading_.fog_density, regional_grading_.fog_density);
      smooth_grading_.warmth = lerp_f(smooth_grading_.warmth, regional_grading_.warmth);
      smooth_grading_.saturation = lerp_f(smooth_grading_.saturation, regional_grading_.saturation);
      smooth_grading_.active = true;
    } else if (regional_blend_weight_ < 0.002f) {
      regional_blend_weight_ = 0.0f;
      smooth_grading_.active = false;
    }
  }

  if (!r_.options_.post.enabled) return;

  const bool has_disc_day = (disc_day_lut_.size() == world::ColorLut16::kByteSize);
  const bool has_disc_night = (disc_night_lut_.size() == world::ColorLut16::kByteSize);
  const bool has_disc_lut = has_disc_day || has_disc_night;

  const float sky_top_sum = sky_sample_.sky_top_rgb[0] + sky_sample_.sky_top_rgb[1] + sky_sample_.sky_top_rgb[2];
  const float night_amount = has_tod_state_
                                 ? std::clamp(tod_state_.switch_on_lights, 0.0f, 1.0f)
                                 : ((sky_sample_.sun_direction[1] < 0.08f || sky_top_sum < 0.30f) ? 1.0f : 0.0f);
  const float nu = std::clamp((night_amount - 0.25f) / (0.78f - 0.25f), 0.0f, 1.0f);
  const float night_blend = nu * nu * (3.0f - 2.0f * nu);

  // Capture any externally uploaded 16^3 base LUT when disc LUTs are not supplied, without double-modulating
  // our own previously uploaded regional LUT.
  bool base_lut_changed = false;
  if (!has_disc_lut && r_.lut_pending_size_ == world::ColorLut16::kSize &&
      r_.lut_pending_.size() == world::ColorLut16::kByteSize &&
      r_.lut_pending_ != last_regional_lut_rgba_) {
    std::memcpy(regional_base_lut_.rgba.data(), r_.lut_pending_.data(), world::ColorLut16::kByteSize);
    has_regional_base_lut_ = true;
    base_lut_changed = true;
  }
  if (!has_regional_base_lut_) {
    regional_base_lut_ = world::ColorLut16::identity();
    has_regional_base_lut_ = true;
  }

  const float w = std::clamp(regional_blend_weight_, 0.0f, 1.0f);
  if (w > 0.005f || has_disc_lut) {
    r_.options_.post.lut_enabled = true;
  }
  const bool night_lut_changed =
      has_disc_lut &&
      (last_lut_night_blend_ < 0.0f || (has_disc_night && std::fabs(night_blend - last_lut_night_blend_) > 0.003f));
  const bool params_changed =
      disc_luts_dirty_ || night_lut_changed || base_lut_changed || (last_lut_weight_ < 0.0f && w > 0.005f) ||
      std::fabs(w - last_lut_weight_) > 0.003f ||
      (w > 0.005f &&
       (std::fabs(smooth_grading_.tint_rgb[0] - last_lut_grading_.tint_rgb[0]) > 0.002f ||
        std::fabs(smooth_grading_.tint_rgb[1] - last_lut_grading_.tint_rgb[1]) > 0.002f ||
        std::fabs(smooth_grading_.tint_rgb[2] - last_lut_grading_.tint_rgb[2]) > 0.002f ||
        std::fabs(smooth_grading_.warmth - last_lut_grading_.warmth) > 0.002f ||
        std::fabs(smooth_grading_.saturation - last_lut_grading_.saturation) > 0.002f));
  if (!params_changed) return;
  if (!has_disc_lut && !disc_luts_dirty_ && !base_lut_changed && w <= 0.005f && last_lut_weight_ <= 0.005f) return;

  constexpr size_t kVoxels = size_t(world::ColorLut16::kSize) * world::ColorLut16::kSize * world::ColorLut16::kSize;
  world::ColorLut16 modulated = regional_base_lut_;
  const world::ColorLut16 identity_lut = world::ColorLut16::identity();
  const float rw = has_disc_lut ? (w * 0.55f) : w;
  const bool apply_regional = (rw > 0.005f);
  const float sat = apply_regional ? std::clamp(1.0f + (smooth_grading_.saturation - 1.0f) * rw, 0.72f, 1.32f) : 1.0f;
  const float warm = apply_regional ? (std::clamp(smooth_grading_.warmth, -0.5f, 0.5f) * rw) : 0.0f;
  const float tr = apply_regional ? (1.0f + (std::clamp(smooth_grading_.tint_rgb[0], 0.75f, 1.25f) - 1.0f) * 0.45f * rw) : 1.0f;
  const float tg = apply_regional ? (1.0f + (std::clamp(smooth_grading_.tint_rgb[1], 0.75f, 1.25f) - 1.0f) * 0.45f * rw) : 1.0f;
  const float tb = apply_regional ? (1.0f + (std::clamp(smooth_grading_.tint_rgb[2], 0.75f, 1.25f) - 1.0f) * 0.45f * rw) : 1.0f;

  if (has_disc_lut || apply_regional) {
    const uint8_t* day_src = has_disc_day ? disc_day_lut_.data() : identity_lut.rgba.data();
    const uint8_t* night_src = has_disc_night ? disc_night_lut_.data() : day_src;
    for (size_t i = 0; i < kVoxels; ++i) {
      const size_t o = i * 4u;
      float r = 0.0f, g = 0.0f, b = 0.0f;
      if (has_disc_lut) {
        const float dr = float(day_src[o + 0]) * (1.0f / 255.0f);
        const float dg = float(day_src[o + 1]) * (1.0f / 255.0f);
        const float db = float(day_src[o + 2]) * (1.0f / 255.0f);
        const float nr = float(night_src[o + 0]) * (1.0f / 255.0f);
        const float ng = float(night_src[o + 1]) * (1.0f / 255.0f);
        const float nb = float(night_src[o + 2]) * (1.0f / 255.0f);
        r = dr + (nr - dr) * night_blend;
        g = dg + (ng - dg) * night_blend;
        b = db + (nb - db) * night_blend;
      } else {
        r = float(regional_base_lut_.rgba[o + 0]) * (1.0f / 255.0f);
        g = float(regional_base_lut_.rgba[o + 1]) * (1.0f / 255.0f);
        b = float(regional_base_lut_.rgba[o + 2]) * (1.0f / 255.0f);
      }
      if (apply_regional) {
        const float luma = 0.2126f * r + 0.7152f * g + 0.0722f * b;
        r = luma + (r - luma) * sat;
        g = luma + (g - luma) * sat;
        b = luma + (b - luma) * sat;
        const float mid_bell = 4.0f * luma * (1.0f - luma);
        r = r * tr + warm * 0.085f * mid_bell;
        g = g * tg + warm * 0.022f * mid_bell;
        b = b * tb - warm * 0.090f * mid_bell;
      }
      modulated.rgba[o + 0] = uint8_t(std::clamp(int(std::lround(std::clamp(r, 0.0f, 1.0f) * 255.0f)), 0, 255));
      modulated.rgba[o + 1] = uint8_t(std::clamp(int(std::lround(std::clamp(g, 0.0f, 1.0f) * 255.0f)), 0, 255));
      modulated.rgba[o + 2] = uint8_t(std::clamp(int(std::lround(std::clamp(b, 0.0f, 1.0f) * 255.0f)), 0, 255));
      modulated.rgba[o + 3] = 255;
    }
  }
  r_.set_post_lut(modulated.rgba, world::ColorLut16::kSize);
  last_regional_lut_rgba_.assign(modulated.rgba.begin(), modulated.rgba.end());
  last_lut_grading_ = smooth_grading_;
  last_lut_weight_ = w;
  last_lut_night_blend_ = night_blend;
  disc_luts_dirty_ = false;
}

void MultiGameGpuHost::update_world_and_sky_ubos() {
  if (!world_frame_mapped_) return;

  const float grading_dt =
      (last_grading_time_sec_ >= 0.0f && real_time_sec_ > last_grading_time_sec_)
          ? std::clamp(real_time_sec_ - last_grading_time_sec_, 0.0f, 0.25f)
          : 0.0f;
  last_grading_time_sec_ = real_time_sec_;
  update_regional_grading(grading_dt);

  const V3 raw_sun = has_tod_state_
                         ? vnorm({tod_state_.sun_dir[0], tod_state_.sun_dir[1], tod_state_.sun_dir[2]})
                         : vnorm({sky_sample_.sun_direction[0], sky_sample_.sun_direction[1],
                                  sky_sample_.sun_direction[2]});
  const V3 shadow_sun = vnorm({raw_sun.x, std::max(0.18f, raw_sun.y), raw_sun.z});
  const V3 up{0.0f, 1.0f, 0.0f};
  V3 fwd = {-shadow_sun.x, -shadow_sun.y, -shadow_sun.z};
  V3 right = vnorm(vcross(fwd, up));
  if (vdot(right, right) < 0.01f) right = {1.0f, 0.0f, 0.0f};
  const V3 across = vcross(right, fwd);

  // Camera forward along XZ for cascade centering.
  V3 cam_ahead = vnorm({view_proj_[3], 0.0f, view_proj_[11]});
  const uint32_t cascades = (r_.shadow_size_ > 1 && shadow_world_pipe_) ? std::clamp(r_.shadow_cascades_, 1u, 3u) : 0u;
  active_cascades_ = cascades;

  const float radii[3] = {28.0f, 95.0f, 260.0f};
  const float bias_ahead[3] = {0.35f, 0.45f, 0.50f};
  float texels[3] = {0.05f, 0.15f, 0.40f};
  for (uint32_t c = 0; c < cascades; ++c) {
    const float radius = radii[c];
    const float kDepth = std::max(320.0f, radius * 1.4f);
    const V3 centre = {eye_[0] + cam_ahead.x * radius * bias_ahead[c], eye_[1],
                       eye_[2] + cam_ahead.z * radius * bias_ahead[c]};
    const float texel = 2.0f * radius / float(std::max(r_.shadow_size_, 1u));
    texels[c] = texel;
    const float cx = std::round(vdot(centre, right) / texel) * texel;
    const float cy = std::round(vdot(centre, across) / texel) * texel;
    const float cz = vdot(centre, shadow_sun);
    float* m = shadow_matrices_[c];
    std::memset(m, 0, 16 * sizeof(float));
    m[0] = right.x / radius;   m[4] = right.y / radius;   m[8] = right.z / radius;    m[12] = -cx / radius;
    m[1] = across.x / radius;  m[5] = across.y / radius;  m[9] = across.z / radius;   m[13] = -cy / radius;
    m[2] = -shadow_sun.x / (2.0f * kDepth);
    m[6] = -shadow_sun.y / (2.0f * kDepth);
    m[10] = -shadow_sun.z / (2.0f * kDepth);
    m[14] = 0.5f + cz / (2.0f * kDepth);
    m[15] = 1.0f;
  }

  const bool hdr_post = r_.options_.post.enabled;
  const float sky_top_sum = sky_sample_.sky_top_rgb[0] + sky_sample_.sky_top_rgb[1] + sky_sample_.sky_top_rgb[2];
  const float night_amt = has_tod_state_
                              ? std::clamp(tod_state_.switch_on_lights, 0.0f, 1.0f)
                              : ((sky_sample_.sun_direction[1] < 0.08f || sky_top_sum < 0.30f) ? 1.0f : 0.0f);
  const float non_tod_sky_gain = std::clamp(sky_sample_.exposure * (1.25f - 0.55f * night_amt), 0.35f, 1.80f);
  auto srgb_to_lin = [](float c) { return std::pow(std::clamp(c, 0.0f, 4.0f), 2.2f); };

  ShowroomFrame f{};
  std::memcpy(f.view_projection, view_proj_, sizeof(view_proj_));
  std::memcpy(f.transparent_view_projection, view_proj_, sizeof(view_proj_));
  f.eye[0] = eye_[0]; f.eye[1] = eye_[1]; f.eye[2] = eye_[2]; f.eye[3] = 1.0f;
  f.key_light[0] = raw_sun.x; f.key_light[1] = raw_sun.y; f.key_light[2] = raw_sun.z; f.key_light[3] = 1.0f;
  f.fill_light[0] = -raw_sun.x; f.fill_light[1] = 0.4f; f.fill_light[2] = -raw_sun.z; f.fill_light[3] = 0.45f;
  f.options[0] = 1.0f;
  f.options[1] = has_xpr_cubemap_ ? 1.0f : 0.85f;
  f.options[2] = 2.0f;  // enable custom 1024^2 RGBA vinyl livery compositing when kCarFlagLivery is set
  f.tint[0] = f.tint[1] = f.tint[2] = f.tint[3] = 1.0f;
  f.reflect_tint[0] = f.reflect_tint[1] = f.reflect_tint[2] = f.reflect_tint[3] = 1.0f;
  f.drive[0] = 0.0f; f.drive[1] = 1.0f; f.drive[2] = 0.0f; f.drive[3] = 1.0f;

  if (has_tod_state_) {
    // Authentic linear TodState lighting matching Showroom::apply_tod_to_frame() for Hable tone mapping.
    const auto& t = tod_state_;
    const float elev_u = std::clamp((t.sun_dir[1] - 0.015f) / 0.125f, 0.0f, 1.0f);
    const float elev_smooth = elev_u * elev_u * (3.0f - 2.0f * elev_u);
    const float raw_sw = std::clamp(t.shadow_intensity, 0.0f, 1.0f);
    const float shadow_w = t.is_moon ? 0.0f : (raw_sw * elev_smooth);
    f.sun_color[0] = t.sun_color[0];
    f.sun_color[1] = t.sun_color[1];
    f.sun_color[2] = t.sun_color[2];
    f.sun_color[3] = (cascades > 0) ? shadow_w : 0.0f;

    f.sky_color[0] = t.hl_top[0];
    f.sky_color[1] = t.hl_top[1];
    f.sky_color[2] = t.hl_top[2];
    f.sky_color[3] = night_amt;

    f.ground_color[0] = t.hl_bottom[0];
    f.ground_color[1] = t.hl_bottom[1];
    f.ground_color[2] = t.hl_bottom[2];
    f.ground_color[3] = std::clamp(t.day_night_post, 0.0f, 1.0f);

    f.ambient_color[0] = t.ambient_color[0];
    f.ambient_color[1] = t.ambient_color[1];
    f.ambient_color[2] = t.ambient_color[2];
    f.ambient_color[3] = std::max(0.05f, t.ibl_ambient_scale);

    f.car_light_top[0] = t.car_hl_top[0];
    f.car_light_top[1] = t.car_hl_top[1];
    f.car_light_top[2] = t.car_hl_top[2];
    f.car_light_top[3] = std::max(0.05f, t.ibl_ambient_scale);

    f.car_light_bot[0] = t.car_hl_bottom[0];
    f.car_light_bot[1] = t.car_hl_bottom[1];
    f.car_light_bot[2] = t.car_hl_bottom[2];
    f.car_light_bot[3] = eye_[1];

    f.car_sun_color[0] = t.car_sun_color[0];
    f.car_sun_color[1] = t.car_sun_color[1];
    f.car_sun_color[2] = t.car_sun_color[2];
    f.car_sun_color[3] = t.ibl_direct_car;

    f.fog_color[0] = t.fog_color[0];
    f.fog_color[1] = t.fog_color[1];
    f.fog_color[2] = t.fog_color[2];
    f.fog_color[3] = t.fog_start;

    f.fog_scatter[0] = t.fog_sun_scatter_color[0];
    f.fog_scatter[1] = t.fog_sun_scatter_color[1];
    f.fog_scatter[2] = t.fog_sun_scatter_color[2];
    f.fog_scatter[3] = t.fog_sun_scatter_power;

    f.fog_params[0] = std::max(t.fog_density, 0.0f) * 0.01f;
    f.fog_params[1] = t.fog_height_fade_start;
    f.fog_params[2] = t.fog_height_fade_end;
    f.fog_params[3] = t.fog_height_fade_amount;
  } else if (hdr_post) {
    // Linear HDR calibration for FM3/FM4 under Hable filmic tone mapping (sun ~2.35x linear,
    // crisp shadows, warm sky hemisphere, linear distance fog matching sky horizon).
    const float sun_scale = (1.0f - night_amt) * 2.35f + night_amt * 1.35f;
    const float sky_scale = (1.0f - night_amt) * 0.90f + night_amt * 0.65f;
    const float gnd_scale = (1.0f - night_amt) * 0.78f + night_amt * 0.55f;
    const float car_sun_scale = (1.0f - night_amt) * 1.45f + night_amt * 0.85f;
    const float car_sky_scale = (1.0f - night_amt) * 0.85f + night_amt * 0.55f;
    const float car_gnd_scale = (1.0f - night_amt) * 0.70f + night_amt * 0.45f;

    f.sun_color[0] = sky_sample_.sun_rgb[0] * sun_scale;
    f.sun_color[1] = sky_sample_.sun_rgb[1] * sun_scale;
    f.sun_color[2] = sky_sample_.sun_rgb[2] * sun_scale;
    f.sun_color[3] = (cascades > 0) ? (night_amt > 0.7f ? 0.35f : 0.88f) : 0.0f;

    f.sky_color[0] = sky_sample_.sh_top_rgb[0] * sky_scale;
    f.sky_color[1] = sky_sample_.sh_top_rgb[1] * sky_scale;
    f.sky_color[2] = sky_sample_.sh_top_rgb[2] * sky_scale;
    f.sky_color[3] = night_amt;

    f.ground_color[0] = sky_sample_.sh_bottom_rgb[0] * gnd_scale;
    f.ground_color[1] = sky_sample_.sh_bottom_rgb[1] * gnd_scale;
    f.ground_color[2] = sky_sample_.sh_bottom_rgb[2] * gnd_scale;
    f.ground_color[3] = night_amt;

    f.ambient_color[0] = sky_sample_.ambient_rgb[0] * sky_scale;
    f.ambient_color[1] = sky_sample_.ambient_rgb[1] * sky_scale;
    f.ambient_color[2] = sky_sample_.ambient_rgb[2] * sky_scale;
    f.ambient_color[3] = 1.0f;

    f.car_light_top[0] = sky_sample_.sh_top_rgb[0] * car_sky_scale;
    f.car_light_top[1] = sky_sample_.sh_top_rgb[1] * car_sky_scale;
    f.car_light_top[2] = sky_sample_.sh_top_rgb[2] * car_sky_scale;
    f.car_light_top[3] = has_xpr_cubemap_ ? 1.0f : 0.90f;

    f.car_light_bot[0] = std::max(0.06f, sky_sample_.sh_bottom_rgb[0] * car_gnd_scale);
    f.car_light_bot[1] = std::max(0.06f, sky_sample_.sh_bottom_rgb[1] * car_gnd_scale);
    f.car_light_bot[2] = std::max(0.06f, sky_sample_.sh_bottom_rgb[2] * car_gnd_scale);
    f.car_light_bot[3] = eye_[1];

    f.car_sun_color[0] = sky_sample_.sun_rgb[0] * car_sun_scale;
    f.car_sun_color[1] = sky_sample_.sun_rgb[1] * car_sun_scale;
    f.car_sun_color[2] = sky_sample_.sun_rgb[2] * car_sun_scale;
    f.car_sun_color[3] = 0.62f;

    f.fog_color[0] = srgb_to_lin(sky_sample_.fog_rgb[0]) * non_tod_sky_gain * 0.82f;
    f.fog_color[1] = srgb_to_lin(sky_sample_.fog_rgb[1]) * non_tod_sky_gain * 0.82f;
    f.fog_color[2] = srgb_to_lin(sky_sample_.fog_rgb[2]) * non_tod_sky_gain * 0.82f;
    f.fog_color[3] = 220.0f;

    f.fog_scatter[0] = srgb_to_lin(sky_sample_.sun_rgb[0]) * 1.15f;
    f.fog_scatter[1] = srgb_to_lin(sky_sample_.sun_rgb[1]) * 1.15f;
    f.fog_scatter[2] = srgb_to_lin(sky_sample_.sun_rgb[2]) * 1.15f;
    f.fog_scatter[3] = 5.0f;

    f.fog_params[0] = std::clamp(sky_sample_.fog_density * 0.45f, 0.00012f, 0.0012f);
    f.fog_params[1] = 180.0f;
    f.fog_params[2] = 3500.0f;
    f.fog_params[3] = 0.85f;
  } else {
    // SDR UNORM fallback lighting.
    f.sun_color[0] = sky_sample_.sun_rgb[0];
    f.sun_color[1] = sky_sample_.sun_rgb[1];
    f.sun_color[2] = sky_sample_.sun_rgb[2];
    f.sun_color[3] = (cascades > 0) ? (night_amt > 0.7f ? 0.35f : 0.85f) : 0.0f;
    f.sky_color[0] = sky_sample_.sh_top_rgb[0];
    f.sky_color[1] = sky_sample_.sh_top_rgb[1];
    f.sky_color[2] = sky_sample_.sh_top_rgb[2];
    f.sky_color[3] = night_amt;
    f.ground_color[0] = sky_sample_.sh_bottom_rgb[0];
    f.ground_color[1] = sky_sample_.sh_bottom_rgb[1];
    f.ground_color[2] = sky_sample_.sh_bottom_rgb[2];
    f.ground_color[3] = night_amt;
    f.ambient_color[0] = sky_sample_.ambient_rgb[0];
    f.ambient_color[1] = sky_sample_.ambient_rgb[1];
    f.ambient_color[2] = sky_sample_.ambient_rgb[2];
    f.ambient_color[3] = 1.0f;

    f.car_light_top[0] = sky_sample_.sh_top_rgb[0];
    f.car_light_top[1] = sky_sample_.sh_top_rgb[1];
    f.car_light_top[2] = sky_sample_.sh_top_rgb[2];
    f.car_light_top[3] = has_xpr_cubemap_ ? 1.0f : 0.85f;
    f.car_light_bot[0] = std::max(0.08f, sky_sample_.sh_bottom_rgb[0] * 0.75f);
    f.car_light_bot[1] = std::max(0.08f, sky_sample_.sh_bottom_rgb[1] * 0.75f);
    f.car_light_bot[2] = std::max(0.08f, sky_sample_.sh_bottom_rgb[2] * 0.75f);
    f.car_light_bot[3] = eye_[1];
    f.car_sun_color[0] = sky_sample_.sun_rgb[0] * 0.68f;
    f.car_sun_color[1] = sky_sample_.sun_rgb[1] * 0.68f;
    f.car_sun_color[2] = sky_sample_.sun_rgb[2] * 0.68f;
    f.car_sun_color[3] = 0.68f;

    f.fog_color[0] = sky_sample_.fog_rgb[0];
    f.fog_color[1] = sky_sample_.fog_rgb[1];
    f.fog_color[2] = sky_sample_.fog_rgb[2];
    f.fog_color[3] = 280.0f;
    f.fog_scatter[0] = sky_sample_.sun_rgb[0];
    f.fog_scatter[1] = sky_sample_.sun_rgb[1];
    f.fog_scatter[2] = sky_sample_.sun_rgb[2];
    f.fog_scatter[3] = 5.0f;
    f.fog_params[0] = std::max(0.00018f, sky_sample_.fog_density * 0.65f);
    f.fog_params[1] = 200.0f;
    f.fog_params[2] = 4000.0f;
    f.fog_params[3] = 0.85f;
  }

  // Smooth open-world horizon fade & atmospheric coastal haze (FH2-13):
  //   - world_fade sets gentle prop/distant fade bands so distant open-world geometry dissolves smoothly.
  //   - When regional PostProcessingZones grading or the Mediterranean ocean plane is active, calibrate
  //     distance fog density and luminance-matched regional fog tint so far mountains (800-1500m+) melt
  //     cleanly into the sunlit horizon sky instead of hard geometry cutoffs.
  f.world_fade[0] = 220.0f;
  f.world_fade[1] = 80.0f;
  f.world_fade[2] = 1100.0f;
  f.world_fade[3] = 1650.0f;

  if (ocean_enabled_ || regional_blend_weight_ > 0.005f) {
    const float w = std::clamp(regional_blend_weight_, 0.0f, 1.0f);
    // Guarantee smooth horizon dissolution over ~800-2500m while keeping foreground (<200m) crystal clear.
    const float base_start = std::clamp(f.fog_color[3], 120.0f, 260.0f);
    f.fog_color[3] = base_start;
    const float dens_mul = 1.0f + (std::clamp(smooth_grading_.fog_density, 0.35f, 2.4f) - 1.0f) * w;
    const float min_coastal_dens = ocean_enabled_ ? 0.00058f : 0.00042f;
    f.fog_params[0] = std::clamp(std::max(f.fog_params[0], min_coastal_dens) * dens_mul, 0.00025f, 0.0022f);
    // Keep high coastal/alpine ridges enveloped in natural atmospheric perspective rather than clearing to 0% fog.
    f.fog_params[1] = std::max(f.fog_params[1], 240.0f);
    f.fog_params[2] = std::max(f.fog_params[2], 2800.0f);
    f.fog_params[3] = std::min(f.fog_params[3], 0.58f);

    if (w > 0.005f) {
      const float reg_c[3] = {
          (has_tod_state_ || hdr_post) ? srgb_to_lin(smooth_grading_.fog_rgb[0]) : smooth_grading_.fog_rgb[0],
          (has_tod_state_ || hdr_post) ? srgb_to_lin(smooth_grading_.fog_rgb[1]) : smooth_grading_.fog_rgb[1],
          (has_tod_state_ || hdr_post) ? srgb_to_lin(smooth_grading_.fog_rgb[2]) : smooth_grading_.fog_rgb[2],
      };
      const float base_luma =
          std::max(0.015f, 0.2126f * f.fog_color[0] + 0.7152f * f.fog_color[1] + 0.0722f * f.fog_color[2]);
      const float reg_luma = std::max(0.015f, 0.2126f * reg_c[0] + 0.7152f * reg_c[1] + 0.0722f * reg_c[2]);
      // Match TOD brightness (preserving dark nights & dusk) while infusing regional Mediterranean/Alpine/Tuscan hue.
      const float target_luma =
          has_tod_state_
              ? (base_luma * (0.88f + 0.12f * std::clamp(reg_luma / std::max(base_luma, 0.12f), 0.65f, 1.45f)))
              : (hdr_post ? reg_luma * non_tod_sky_gain * 0.82f : reg_luma);
      const float luma_scale = (has_tod_state_ || hdr_post) ? std::clamp(target_luma / reg_luma, 0.02f, 2.0f) : 1.0f;
      const float fog_mix = 0.55f * w;
      for (int k = 0; k < 3; ++k) {
        f.fog_color[k] = f.fog_color[k] * (1.0f - fog_mix) + (reg_c[k] * luma_scale) * fog_mix;
      }
    }
  }

  f.paint_finish[0] = 1.0f;  // metallic clearcoat default
  f.paint_finish[3] = 0.15f;
  f.phase_b_params[0] = 1.0f;
  f.stripe[0] = f.stripe[1] = f.stripe[2] = f.stripe[3] = 1.0f;
  f.cockpit_mfd_ext[3] = night_amt;
  if (!frame_cars_.empty()) {
    f.shadow_bias[1] = frame_cars_[0].is_cockpit_view ? 1.0f : 0.0f;
    f.dyn_light_meta[1] = frame_cars_[0].brake_glow_front;
    f.dyn_light_meta[2] = frame_cars_[0].brake_glow_rear;
  }

  // Bind CSM shadow cascades + enable uploaded XPR / prefiltered sky cubemap IBL reflections.
  f.shadow_far_bias[2] = env_cubemap_.view ? 1.0f : 0.0f;
  if (cascades > 0) {
    std::memcpy(f.shadow_matrix, shadow_matrices_[0], 64);
    f.shadow[0] = 1.0f;
    f.shadow[1] = 1.0f / float(r_.shadow_size_);
    f.shadow[2] = 0.72f;
    f.shadow[3] = 4.0f;
    f.shadow_bias[0] = texels[0] * 1.4f;
    if (cascades >= 2) {
      std::memcpy(f.shadow_matrix_far, shadow_matrices_[cascades - 1], 64);
      f.shadow_far_bias[0] = texels[cascades - 1] * 1.6f;
      f.shadow_far_bias[1] = 1.0f;
    }
    if (cascades >= 3) {
      std::memcpy(f.shadow_matrix_mid, shadow_matrices_[1], 64);
      f.shadow_mid_bias[0] = texels[1] * 1.5f;
      f.shadow_mid_bias[1] = 1.0f;
      f.shadow_mid_bias[3] = 3.0f;
    }
  }
  f.env_basis_x[0] = 1.0f; f.env_basis_x[3] = real_time_sec_;
  f.env_basis_y[1] = 1.0f; f.env_basis_y[3] = 0.8f;
  f.env_basis_z[2] = 1.0f; f.env_basis_z[3] = 0.6f;

  std::memcpy(world_frame_mapped_, &f, sizeof(f));

  // Populate live projected night/dusk headlights UBO (up to 24 twin left/right spotlight cones).
  if (headlights_ubo_mapped_) {
    MgHeadlightUbo hl{};
    constexpr int kMaxBeams = 24;
    struct BeamCarCand {
      size_t index = 0;
      float dist2 = 0.0f;
      bool explicit_on = false;
    };
    std::vector<BeamCarCand> cands;
    cands.reserve(frame_cars_.size());
    bool any_explicit = false;
    for (size_t ci = 0; ci < frame_cars_.size(); ++ci) {
      const auto& car = frame_cars_[ci];
      if (car.asset_index >= cars_.size()) continue;
      if (!car.headlights_on && night_amt <= 0.15f) continue;
      if (car.headlights_on) any_explicit = true;
      const float dx = float(car.position.x) - eye_[0];
      const float dy = float(car.position.y) - eye_[1];
      const float dz = float(car.position.z) - eye_[2];
      const float d2 = dx * dx + dy * dy + dz * dz;
      if (ci > 0 && d2 > 240.0f * 240.0f) continue;
      cands.push_back({ci, ci == 0 ? -1.0f : d2, car.headlights_on});
    }
    std::sort(cands.begin(), cands.end(), [](const BeamCarCand& a, const BeamCarCand& b) { return a.dist2 < b.dist2; });

    const float tan_x = std::tan(38.0f * (kPi / 180.0f));
    const float tan_y = std::tan(18.5f * (kPi / 180.0f));
    const float pitch_rad = -5.5f * (kPi / 180.0f);
    const float cp = std::cos(pitch_rad), sp = std::sin(pitch_rad);

    int beam_count = 0;
    for (const auto& cand : cands) {
      if (beam_count >= kMaxBeams) break;
      const auto& car = frame_cars_[cand.index];
      const auto& asset = cars_[car.asset_index];
      const float lamp_x = std::clamp(0.40f * (asset.bmax[0] - asset.bmin[0]), 0.52f, 0.82f);
      const float lamp_y = std::clamp(asset.bmin[1] + 0.52f, 0.55f, 0.85f);
      const float lamp_z = std::clamp(asset.bmax[2] + 0.04f, 1.45f, 2.65f);
      const float range_m = (cand.index == 0) ? 68.0f : 58.0f;
      const float power = (cand.index == 0) ? (hdr_post ? 4.4f : 3.2f) : (hdr_post ? 3.2f : 2.4f);

      for (int side : {-1, 1}) {
        if (beam_count >= kMaxBeams) break;
        const drive::Vec3 off_w = drive::rotate(car.orientation, {double(side) * lamp_x, double(lamp_y), double(lamp_z)});
        const V3 origin{float(car.position.x + off_w.x), float(car.position.y + off_w.y),
                        float(car.position.z + off_w.z)};
        const float yaw_rad = (side < 0 ? -1.5f : 1.5f) * (kPi / 180.0f);
        const float cy = std::cos(yaw_rad), sy = std::sin(yaw_rad);
        const drive::Vec3 fwd_w = drive::rotate(car.orientation, {double(sy * cp), double(sp), double(cy * cp)});
        const drive::Vec3 right_w = drive::rotate(car.orientation, {double(cy), 0.0, double(-sy)});
        const drive::Vec3 up_w = drive::rotate(car.orientation, {double(-sy * sp), double(cp), double(-cy * sp)});
        const V3 b_fwd = vnorm({float(fwd_w.x), float(fwd_w.y), float(fwd_w.z)});
        const V3 b_right = vnorm({float(right_w.x), float(right_w.y), float(right_w.z)});
        const V3 b_up = vnorm({float(up_w.x), float(up_w.y), float(up_w.z)});
        const float dx = -vdot(b_right, origin);
        const float dy = -vdot(b_up, origin);
        const float dz = -vdot(b_fwd, origin);

        MgHeadlightBeam& b = hl.beams[beam_count++];
        b.proj[0] = b_right.x / tan_x; b.proj[4] = b_right.y / tan_x; b.proj[8] = b_right.z / tan_x;  b.proj[12] = dx / tan_x;
        b.proj[1] = -b_up.x / tan_y;   b.proj[5] = -b_up.y / tan_y;   b.proj[9] = -b_up.z / tan_y;    b.proj[13] = -dy / tan_y;
        b.proj[2] = b_fwd.x;           b.proj[6] = b_fwd.y;           b.proj[10] = b_fwd.z;           b.proj[14] = dz;
        b.proj[3] = b_fwd.x;           b.proj[7] = b_fwd.y;           b.proj[11] = b_fwd.z;           b.proj[15] = dz;
        b.origin_range[0] = origin.x; b.origin_range[1] = origin.y; b.origin_range[2] = origin.z; b.origin_range[3] = range_m;
        b.dir_power[0] = b_fwd.x;     b.dir_power[1] = b_fwd.y;     b.dir_power[2] = b_fwd.z;     b.dir_power[3] = power;
        b.color[0] = 1.0f; b.color[1] = 0.96f; b.color[2] = 0.88f; b.color[3] = 1.0f;
      }
    }
    const float beam_gate = (night_amt > 0.01f) ? std::clamp(std::max(night_amt, any_explicit ? 0.85f : 0.0f), 0.0f, 1.0f)
                                                : (any_explicit ? 0.55f : 0.0f);
    hl.count_night[0] = float(beam_count);
    hl.count_night[1] = beam_gate;
    hl.count_night[2] = real_time_sec_;
    hl.count_night[3] = 0.0f;
    std::memcpy(headlights_ubo_mapped_, &hl, sizeof(hl));
  }

  if (mirror_enabled_ && mirror_frame_mapped_) {
    ShowroomFrame mf = f;
    std::memcpy(mf.view_projection, mirror_vp_, sizeof(mirror_vp_));
    std::memcpy(mf.transparent_view_projection, mirror_vp_, sizeof(mirror_vp_));
    mf.eye[0] = mirror_eye_[0];
    mf.eye[1] = mirror_eye_[1];
    mf.eye[2] = mirror_eye_[2];
    mf.eye[3] = 1.0f;
    mf.car_light_bot[3] = mirror_eye_[1];
    mf.shadow_bias[1] = 0.0f;  // mirror camera is exterior (never cockpit interior)
    std::memcpy(mirror_frame_mapped_, &mf, sizeof(mf));
  }

  for (uint32_t c = 0; c < cascades; ++c) {
    ShowroomFrame sf = f;
    std::memcpy(sf.view_projection, shadow_matrices_[c], 64);
    std::memcpy(shadow_frame_mapped_[c], &sf, sizeof(sf));
  }

  // Update sky.frag uniforms from camera VP inverse + TOD/SkyLightingSample (main + mirror).
  auto fill_sky_ubo = [&](const float vp[16], void* dst_mapped) {
    if (!dst_mapped) return;
    MgSkyUniforms su{};
    const double a00 = vp[0], a01 = vp[4], a02 = vp[8];
    const double a10 = vp[1], a11 = vp[5], a12 = vp[9];
    const double a20 = vp[3], a21 = vp[7], a22 = vp[11];
    const double c00 = a11 * a22 - a12 * a21;
    const double c01 = -(a10 * a22 - a12 * a20);
    const double c02 = a10 * a21 - a11 * a20;
    const double det = a00 * c00 + a01 * c01 + a02 * c02;
    double inv[3][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
    if (std::fabs(det) > 1e-12) {
      const double id = 1.0 / det;
      inv[0][0] = c00 * id;
      inv[1][0] = c01 * id;
      inv[2][0] = c02 * id;
      inv[0][1] = -(a01 * a22 - a02 * a21) * id;
      inv[1][1] = (a00 * a22 - a02 * a20) * id;
      inv[2][1] = -(a00 * a21 - a01 * a20) * id;
      inv[0][2] = (a01 * a12 - a02 * a11) * id;
      inv[1][2] = -(a00 * a12 - a02 * a10) * id;
      inv[2][2] = (a00 * a11 - a01 * a10) * id;
    }
    // sky.frag computes V = normalize(cam_fwd + ndc.x * cam_right - ndc.y * cam_up).
    su.cam_fwd[0] = float(inv[0][2]);
    su.cam_fwd[1] = float(inv[1][2]);
    su.cam_fwd[2] = float(inv[2][2]);
    su.cam_fwd[3] = 2.0f;  // combined daytime single-pass
    su.cam_right[0] = float(inv[0][0]);
    su.cam_right[1] = float(inv[1][0]);
    su.cam_right[2] = float(inv[2][0]);
    su.cam_right[3] = has_tod_state_ ? (tod_state_.tod_sec / 86400.0f) : 0.5f;
    su.cam_up[0] = -float(inv[0][1]);
    su.cam_up[1] = -float(inv[1][1]);
    su.cam_up[2] = -float(inv[2][1]);
    su.cam_up[3] = real_time_sec_;

    if (has_tod_state_) {
      const auto& t = tod_state_;
      su.sun_dir[0] = t.sun_dir[0]; su.sun_dir[1] = t.sun_dir[1]; su.sun_dir[2] = t.sun_dir[2];
      su.sun_dir[3] = std::clamp(t.sky_gain, 0.0f, 4.0f);
      const float disc_rad = std::clamp(t.sun_object_size * 0.0032f, 0.025f, 0.11f);
      su.sun_obj_dir[0] = t.sun_object_dir[0]; su.sun_obj_dir[1] = t.sun_object_dir[1];
      su.sun_obj_dir[2] = t.sun_object_dir[2]; su.sun_obj_dir[3] = disc_rad;
      su.haze_dir[0] = t.haze_dir[0]; su.haze_dir[1] = t.haze_dir[1]; su.haze_dir[2] = t.haze_dir[2];
      su.haze_dir[3] = t.is_moon ? 1.0f : 0.0f;

      for (int k = 0; k < 3; ++k) {
        su.atmo_top[k] = t.atmo_top[size_t(k)];
        su.atmo_bottom[k] = t.atmo_bottom[size_t(k)];
        su.atmo_haze[k] = t.atmo_haze_color[size_t(k)];
        su.sun_obj_col[k] = t.sun_object_color[size_t(k)];
        su.far_dense[k] = t.far_dense[size_t(k)];
        su.far_thin[k] = t.far_thin[size_t(k)];
        su.far_back_dense[k] = t.far_back_dense[size_t(k)];
        su.far_back_thin[k] = t.far_back_thin[size_t(k)];
        su.close_top_col[k] = t.close_top_color[size_t(k)];
        su.close_bot_col[k] = t.close_bottom_color[size_t(k)];
        su.close_back_col[k] = t.close_back_color[size_t(k)];
        su.close_dense_col[k] = t.close_dense_color[size_t(k)];
        su.close_thin_col[k] = t.close_thin_color[size_t(k)];
        su.close_back_dense_col[k] = t.close_back_dense_color[size_t(k)];
        su.close_back_thin_col[k] = t.close_back_thin_color[size_t(k)];
        su.close_back_bot_col[k] = t.close_back_bottom_color[size_t(k)];
        su.fog_color[k] = f.fog_color[k];
        su.fog_scatter[k] = f.fog_scatter[k];
      }
      su.atmo_top[3] = t.atmo_color_power;
      su.atmo_bottom[3] = t.atmo_clamp_lo;
      su.atmo_haze[3] = t.atmo_clamp_hi;
      su.atmo_haze_p[0] = t.atmo_haze_power;
      su.atmo_haze_p[1] = t.atmo_haze_intensity;
      su.atmo_haze_p[2] = t.atmo_haze_elliptical;
      su.atmo_haze_p[3] = t.atmo_haze_alpha;
      su.sun_obj_col[3] = t.sun_object_alpha;
      su.far_dense[3] = t.far_thin_intensity;
      su.far_thin[3] = t.far_alpha_power;
      su.far_params[0] = t.far_centre_alpha;
      su.far_params[1] = t.far_edge_alpha;
      su.far_params[2] = t.far_coverage;
      su.far_params[3] = t.far_back_coverage;
      su.far_back_dense[3] = t.far_back_centre_alpha;
      su.far_back_thin[3] = t.far_back_edge_alpha;
      su.close_top_col[3] = t.close_top_power;
      su.close_bot_col[3] = t.close_bottom_power;
      su.close_back_col[3] = t.close_back_power;
      su.close_dense_col[3] = t.close_dense_intensity;
      su.close_thin_col[3] = t.close_thin_intensity;
      su.close_intens[0] = t.close_back_intensity;
      su.close_intens[1] = t.close_top_intensity;
      su.close_intens[2] = t.close_bottom_intensity;
      su.close_intens[3] = t.close_alpha_curve;
      su.close_masks[0] = t.close_top_mask_power;
      su.close_masks[1] = t.close_bottom_mask_power;
      su.close_masks[2] = t.close_top_alpha;
      su.close_masks[3] = t.close_bottom_alpha;
      su.close_layers[0] = t.close_front_alpha;
      su.close_layers[1] = t.close_back_alpha;
      su.close_back_dense_col[3] = 1.0f;
      su.close_back_thin_col[3] = t.close_back_bottom_intensity;
      su.close_back_bot_col[3] = t.close_back_bottom_power;

      constexpr float kHorizonRefDist = 10000.0f;
      const float sky_fog_start = std::clamp(t.fog_sky_height_fade_start / kHorizonRefDist, 0.0f, 0.20f);
      const float sky_fog_end = std::clamp(t.fog_sky_height_fade_end / kHorizonRefDist, sky_fog_start + 0.08f, 0.40f);
      const float fog_dens_rate = std::max(f.fog_params[0], 0.0f);
      const float sky_fog_dens =
          std::clamp(1.0f - std::exp2(-std::max(kHorizonRefDist - f.fog_color[3], 0.0f) * fog_dens_rate), 0.0f, 1.0f);
      su.fog_color[3] = sky_fog_start;
      su.fog_scatter[3] = t.fog_sun_scatter_power;
      su.fog_sky[0] = sky_fog_end;
      su.fog_sky[1] = sky_fog_dens;
      su.fog_sky[3] = t.star_fade;
    } else {
      su.sun_dir[0] = raw_sun.x; su.sun_dir[1] = raw_sun.y; su.sun_dir[2] = raw_sun.z;
      su.sun_obj_dir[0] = raw_sun.x; su.sun_obj_dir[1] = raw_sun.y; su.sun_obj_dir[2] = raw_sun.z;
      su.sun_obj_dir[3] = 0.045f;
      su.haze_dir[0] = raw_sun.x; su.haze_dir[1] = raw_sun.y; su.haze_dir[2] = raw_sun.z;
      su.haze_dir[3] = night_amt > 0.7f ? 1.0f : 0.0f;
      for (int k = 0; k < 3; ++k) {
        if (hdr_post) {
          su.atmo_top[k] = srgb_to_lin(sky_sample_.sky_top_rgb[size_t(k)]);
          su.atmo_bottom[k] = srgb_to_lin(sky_sample_.sky_horizon_rgb[size_t(k)]);
          su.atmo_haze[k] = srgb_to_lin(sky_sample_.sun_rgb[size_t(k)]);
          su.sun_obj_col[k] = srgb_to_lin(sky_sample_.sun_rgb[size_t(k)]) * 1.4f;
          su.fog_color[k] = f.fog_color[k];
          su.fog_scatter[k] = f.fog_scatter[k];
        } else {
          su.atmo_top[k] = sky_sample_.sky_top_rgb[size_t(k)];
          su.atmo_bottom[k] = sky_sample_.sky_horizon_rgb[size_t(k)];
          su.atmo_haze[k] = sky_sample_.sun_rgb[size_t(k)];
          su.sun_obj_col[k] = sky_sample_.sun_rgb[size_t(k)];
          su.fog_color[k] = f.fog_color[k];
        }
      }
      su.atmo_top[3] = 0.65f;
      su.atmo_bottom[3] = 0.0f;
      su.atmo_haze[3] = 1.0f;
      su.sun_dir[3] = hdr_post ? non_tod_sky_gain : std::clamp(sky_sample_.exposure, 0.55f, 1.35f);
    }
    su.fog_sky[2] = has_sky_assets_ ? 1.0f : 0.0f;
    su.far_scroll[0] = std::fmod(real_time_sec_ * 0.0025f, 1.0f);
    su.far_scroll[2] = std::fmod(real_time_sec_ * 0.0014f, 1.0f);
    std::memcpy(dst_mapped, &su, sizeof(su));
  };
  fill_sky_ubo(view_proj_, sky_ubo_mapped_);
  if (mirror_enabled_) {
    fill_sky_ubo(mirror_vp_, mirror_sky_mapped_);
  }
}

void MultiGameGpuHost::record_shadows(VkCommandBuffer cmd) {
  if (active_cascades_ == 0 || !shadow_world_pipe_ || !r_.shadow_map_.image) return;

  const uint32_t sz = r_.shadow_size_;
  VkImageMemoryBarrier2 to_depth{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
  to_depth.srcStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
  to_depth.srcAccessMask = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT;
  to_depth.dstStageMask = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT;
  to_depth.dstAccessMask = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
  to_depth.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  to_depth.newLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
  to_depth.image = r_.shadow_map_.image;
  to_depth.subresourceRange = {VK_IMAGE_ASPECT_DEPTH_BIT, 0, 1, 0, active_cascades_};
  VkDependencyInfo dep{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
  dep.imageMemoryBarrierCount = 1;
  dep.pImageMemoryBarriers = &to_depth;
  vkCmdPipelineBarrier2(cmd, &dep);

  const VkViewport vp{0.0f, 0.0f, float(sz), float(sz), 0.0f, 1.0f};
  const VkRect2D sc{{0, 0}, {sz, sz}};

  WorldPush pc{};
  motion_math::mat4_identity(pc.model);
  pc.sun[0] = sky_sample_.sun_direction[0];
  pc.sun[1] = sky_sample_.sun_direction[1];
  pc.sun[2] = sky_sample_.sun_direction[2];
  pc.up[1] = 1.0f;
  pc.up[3] = 1.0f;
  pc.tint[0] = pc.tint[1] = pc.tint[2] = pc.tint[3] = 1.0f;

  for (uint32_t c = 0; c < active_cascades_; ++c) {
    if (!r_.shadow_cascade_views_[c]) continue;
    VkRenderingAttachmentInfo da{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    da.imageView = r_.shadow_cascade_views_[c];
    da.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
    da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    da.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    da.clearValue.depthStencil = {1.0f, 0};

    VkRenderingInfo ri{VK_STRUCTURE_TYPE_RENDERING_INFO};
    ri.renderArea = sc;
    ri.layerCount = 1;
    ri.pDepthAttachment = &da;
    vkCmdBeginRendering(cmd, &ri);
    vkCmdSetViewport(cmd, 0, 1, &vp);
    vkCmdSetScissor(cmd, 0, 1, &sc);

    const FrustumPlanes cfrust = extract_frustum_planes(shadow_matrices_[c]);
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, shadow_world_pipe_);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, world_pipe_layout_, 0, 1, &shadow_frame_sets_[c], 0,
                            nullptr);
    const VkDeviceSize zero = 0;

    // Opaque world chunks.
    motion_math::mat4_identity(pc.model);
    pc.params[1] = 0.0f;
    vkCmdPushConstants(cmd, world_pipe_layout_, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0,
                       sizeof(pc), &pc);
    for (const auto& ch : world_chunks_) {
      if (!ch.cast_shadow || ch.pass != 0 || ch.index_count == 0) continue;
      if (!frustum_intersects_aabb(cfrust, ch.aabb_min, ch.aabb_max)) continue;
      vkCmdBindVertexBuffers(cmd, 0, 1, &ch.vb.buffer, &zero);
      vkCmdBindIndexBuffer(cmd, ch.ib.buffer, 0, VK_INDEX_TYPE_UINT32);
      vkCmdDrawIndexed(cmd, ch.index_count, 1, 0, 0, 0);
    }

    // Crowd spectators cast shadows too.
    if (crowd_chunk_.index_count > 0 && frustum_intersects_aabb(cfrust, crowd_chunk_.aabb_min, crowd_chunk_.aabb_max)) {
      vkCmdBindVertexBuffers(cmd, 0, 1, &crowd_chunk_.vb.buffer, &zero);
      vkCmdBindIndexBuffer(cmd, crowd_chunk_.ib.buffer, 0, VK_INDEX_TYPE_UINT32);
      vkCmdDrawIndexed(cmd, crowd_chunk_.index_count, 1, 0, 0, 0);
    }

    // Active vehicles cast shadows onto track/roads!
    for (const auto& car : frame_cars_) {
      if (car.asset_index >= cars_.size()) continue;
      const auto& asset = cars_[car.asset_index];
      if (asset.shadow_index_count == 0 || !asset.shadow_vb.buffer) continue;
      mat4_from_pose(car.position, car.orientation, pc.model);
      vkCmdPushConstants(cmd, world_pipe_layout_, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0,
                         sizeof(pc), &pc);
      vkCmdBindVertexBuffers(cmd, 0, 1, &asset.shadow_vb.buffer, &zero);
      vkCmdBindIndexBuffer(cmd, asset.shadow_ib.buffer, 0, VK_INDEX_TYPE_UINT32);
      vkCmdDrawIndexed(cmd, asset.shadow_index_count, 1, 0, 0, 0);
    }

    // Cutout world chunks (fences/foliage).
    if (shadow_cutout_pipe_) {
      vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, shadow_cutout_pipe_);
      motion_math::mat4_identity(pc.model);
      pc.params[1] = 1.0f;
      vkCmdPushConstants(cmd, world_pipe_layout_, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0,
                         sizeof(pc), &pc);
      for (const auto& ch : world_chunks_) {
        if (!ch.cast_shadow || ch.pass != 1 || ch.index_count == 0) continue;
        if (!frustum_intersects_aabb(cfrust, ch.aabb_min, ch.aabb_max)) continue;
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, world_pipe_layout_, 1, 1, &ch.mat_set, 0,
                                nullptr);
        vkCmdBindVertexBuffers(cmd, 0, 1, &ch.vb.buffer, &zero);
        vkCmdBindIndexBuffer(cmd, ch.ib.buffer, 0, VK_INDEX_TYPE_UINT32);
        vkCmdDrawIndexed(cmd, ch.index_count, 1, 0, 0, 0);
      }
    }
    vkCmdEndRendering(cmd);
  }

  VkImageMemoryBarrier2 to_read{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
  to_read.srcStageMask = VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
  to_read.srcAccessMask = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
  to_read.dstStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
  to_read.dstAccessMask = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT;
  to_read.oldLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
  to_read.newLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL;
  to_read.image = r_.shadow_map_.image;
  to_read.subresourceRange = {VK_IMAGE_ASPECT_DEPTH_BIT, 0, 1, 0, active_cascades_};
  dep.pImageMemoryBarriers = &to_read;
  vkCmdPipelineBarrier2(cmd, &dep);
}

void MultiGameGpuHost::record_contact_shadows(VkCommandBuffer cmd) {
  if (!contact_shadow_pipe_ || !contact_shadow_pipe_layout_ || !world_frame_set_ || frame_cars_.empty()) return;
  vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, contact_shadow_pipe_);
  vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, contact_shadow_pipe_layout_, 0, 1, &world_frame_set_, 0,
                          nullptr);
  const float sign = r_.reverse_z() ? 1.0f : -1.0f;
  vkCmdSetDepthBias(cmd, sign * 120.0f, 0.0f, sign * 2.0f);

  const float sky_top_sum = sky_sample_.sky_top_rgb[0] + sky_sample_.sky_top_rgb[1] + sky_sample_.sky_top_rgb[2];
  const float night_amt = has_tod_state_
                              ? std::clamp(tod_state_.switch_on_lights, 0.0f, 1.0f)
                              : ((sky_sample_.sun_direction[1] < 0.08f || sky_top_sum < 0.30f) ? 1.0f : 0.0f);
  const float min_dark = 0.22f + 0.10f * night_amt;

  for (size_t ci = 0; ci < frame_cars_.size(); ++ci) {
    const auto& car = frame_cars_[ci];
    if (ci == 0 && car.is_cockpit_view) continue;
    if (car.asset_index >= cars_.size()) continue;
    const auto& asset = cars_[car.asset_index];
    const float hx = std::clamp(0.5f * (asset.bmax[0] - asset.bmin[0]), 0.72f, 1.25f) * 1.18f;
    const float hz = std::clamp(0.5f * (asset.bmax[2] - asset.bmin[2]), 1.60f, 3.10f) * 1.10f;
    const float cx = 0.5f * (asset.bmin[0] + asset.bmax[0]);
    const float cz = 0.5f * (asset.bmin[2] + asset.bmax[2]);

    float cy = 0.032f;
    float tilt_x = 0.0f;
    float tilt_z = 0.0f;
    float f_u = 0.58f;
    float f_v = 0.54f;
    float r_u = 0.58f;
    float r_v = -0.54f;
    float clearance = 0.25f;

    const float half_track = asset.half_track_x > 0.4f ? asset.half_track_x : 0.78f;
    const float wheelbase_span = std::fabs(car.wheels[0].local_centre[2] - car.wheels[2].local_centre[2]);
    if (wheelbase_span > 0.4f) {
      float wx[4]{};
      float wy[4]{};
      float wz[4]{};
      for (int w = 0; w < 4; ++w) {
        const auto& wp = car.wheels[size_t(w)];
        const float tr = std::max(0.22f, wp.radius);
        wx[w] = wp.right_side ? half_track : -half_track;
        wy[w] = wp.local_centre[1] - tr;
        wz[w] = wp.local_centre[2];
      }
      const float avg_y = 0.25f * (wy[0] + wy[1] + wy[2] + wy[3]);
      cy = avg_y + 0.032f;
      const float dx_lr = 0.5f * ((wx[1] - wx[0]) + (wx[3] - wx[2]));
      const float dz_rf = 0.5f * ((wz[2] - wz[0]) + (wz[3] - wz[1]));
      if (std::fabs(dx_lr) > 0.3f) {
        tilt_x = std::clamp(0.5f * ((wy[1] - wy[0]) + (wy[3] - wy[2])) / dx_lr, -0.25f, 0.25f);
      }
      if (std::fabs(dz_rf) > 0.5f) {
        tilt_z = std::clamp(0.5f * ((wy[2] - wy[0]) + (wy[3] - wy[1])) / dz_rf, -0.25f, 0.25f);
      }
      f_u = std::clamp(half_track / hx, 0.35f, 0.84f);
      r_u = f_u;
      const float fz = 0.5f * (wz[0] + wz[1]);
      const float rz = 0.5f * (wz[2] + wz[3]);
      f_v = std::clamp((fz - cz) / hz, -0.82f, 0.82f);
      r_v = std::clamp((rz - cz) / hz, -0.82f, 0.82f);
      clearance = std::clamp(0.25f + (-avg_y) * 2.4f, 0.0f, 1.0f);
    }

    float car_model[16];
    mat4_from_pose(car.position, car.orientation, car_model);
    const float local[16] = {
        hx, hx * tilt_x, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f, 0.0f,
        0.0f, hz * tilt_z, hz, 0.0f,
        cx, cy, cz, 1.0f,
    };
    MgContactShadowPush push{};
    motion_math::mat4_mul(car_model, local, push.model);
    push.params[0] = (ci == 0) ? 0.92f : 0.88f;
    push.params[1] = min_dark;
    push.params[2] = 0.24f;
    push.params[3] = clearance;
    push.wheels_uv[0] = f_u;
    push.wheels_uv[1] = f_v;
    push.wheels_uv[2] = r_u;
    push.wheels_uv[3] = r_v;
    vkCmdPushConstants(cmd, contact_shadow_pipe_layout_,
                       VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(push), &push);
    vkCmdDraw(cmd, 6, 1, 0, 0);
  }
  vkCmdSetDepthBias(cmd, 0.0f, 0.0f, 0.0f);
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

bool MultiGameGpuHost::update_cockpit_gauge_3d(const CockpitGaugeQuadPose& quad, std::span<const uint8_t> rgba,
                                               uint32_t w, uint32_t h) {
  if (w == 0 || h == 0 || rgba.size() < size_t(w) * size_t(h) * 4u) {
    show_cockpit_gauge_ = false;
    return false;
  }
  r_.wait_idle();
  std::vector<Vertex> verts(4);
  const std::array<std::array<float, 3>, 4> pts = {quad.bl, quad.br, quad.tr, quad.tl};
  // Quad faces the driver (-forward) in left-handed (+X right) game-frame: bl->(0,1), br->(1,1), tr->(1,0), tl->(0,0).
  const std::array<std::array<float, 2>, 4> uvs = {{{0.0f, 1.0f}, {1.0f, 1.0f}, {1.0f, 0.0f}, {0.0f, 0.0f}}};
  for (int i = 0; i < 4; ++i) {
    verts[size_t(i)] = Vertex{{pts[size_t(i)][0], pts[size_t(i)][1], pts[size_t(i)][2]},
                              {quad.normal[0], quad.normal[1], quad.normal[2]},
                              {uvs[size_t(i)][0], uvs[size_t(i)][1]},
                              1.0f,
                              float(MaterialKind::kTextured)};
  }
  const std::vector<uint32_t> indices = {0, 1, 2, 0, 2, 3};
  fh1::RgbaImage img;
  img.width = w;
  img.height = h;
  img.rgba.assign(rgba.begin(), rgba.begin() + ptrdiff_t(size_t(w) * size_t(h) * 4u));
  std::string err;
  show_cockpit_gauge_ = upload_mesh(verts, indices, {std::move(img)}, cockpit_gauge_quad_, err);
  return show_cockpit_gauge_;
}

void MultiGameGpuHost::clear_cockpit_gauge_3d() { show_cockpit_gauge_ = false; }

void MultiGameGpuHost::draw_world_and_sky(VkCommandBuffer cmd, const float vp[16], const std::array<float, 3>& eye,
                                          VkDescriptorSet frame_set, VkDescriptorSet sky_set) {
  const VkDeviceSize zero = 0;
  const FrustumPlanes frust = extract_frustum_planes(vp);

  if ((!world_chunks_.empty() || (ocean_enabled_ && ocean_mesh_.index_count > 0)) && world_opaque_pipe_) {
    const V3 push_sun = has_tod_state_
                            ? vnorm({tod_state_.sun_dir[0], tod_state_.sun_dir[1], tod_state_.sun_dir[2]})
                            : vnorm({sky_sample_.sun_direction[0], sky_sample_.sun_direction[1],
                                     sky_sample_.sun_direction[2]});
    WorldPush pc{};
    motion_math::mat4_identity(pc.model);
    pc.sun[0] = push_sun.x;
    pc.sun[1] = push_sun.y;
    pc.sun[2] = push_sun.z;
    pc.up[1] = 1.0f;
    pc.up[3] = 1.0f;

    const float sky_top_sum = sky_sample_.sky_top_rgb[0] + sky_sample_.sky_top_rgb[1] + sky_sample_.sky_top_rgb[2];
    const float night_amount = has_tod_state_
                                   ? std::clamp(tod_state_.switch_on_lights, 0.0f, 1.0f)
                                   : ((sky_sample_.sun_direction[1] < 0.08f || sky_top_sum < 0.30f) ? 1.0f : 0.0f);
    const bool night_emissive_on = (night_amount > 0.20f);
    // Encoded in fractional draw.params.z (world_frag.glsl divides by 0.45) to give a smooth dusk
    // baseline glow across Nice/Castelletto windows & streetlights while staggered v_emissive_thresh pops full bright.
    const float night_emissive_force =
        night_emissive_on ? (std::clamp((night_amount - 0.20f) / 0.55f, 0.0f, 1.0f) * 0.28f) : 0.0f;

    auto draw_pass = [&](uint8_t pass, VkPipeline pipe, float blend_mode) {
      if (!pipe) return;
      vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe);
      vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, world_pipe_layout_, 0, 1, &frame_set, 0, nullptr);
      for (const auto& ch : world_chunks_) {
        if (ch.pass != pass || ch.index_count == 0) continue;
        if (pass != 3 && !frustum_intersects_aabb(frust, ch.aabb_min, ch.aabb_max)) continue;
        uint32_t draw_flags = ch.shader_flags;
        float em_param_z = 0.0f;
        if ((draw_flags & kWfEmissiveMap) != 0u) {
          if (night_emissive_on) {
            em_param_z = night_emissive_force;
          } else {
            draw_flags &= ~kWfEmissiveMap;
          }
        }
        pc.tint[0] = ch.tint[0];
        pc.tint[1] = ch.tint[1];
        pc.tint[2] = ch.tint[2];
        pc.tint[3] = ch.tint[3];
        pc.params[0] = blend_mode;
        pc.params[1] = float(draw_flags);
        pc.params[2] = em_param_z;
        pc.params[3] = 0.0f;
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, world_pipe_layout_, 1, 1, &ch.mat_set, 0,
                                nullptr);
        vkCmdPushConstants(cmd, world_pipe_layout_, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0,
                           sizeof(pc), &pc);
        vkCmdBindVertexBuffers(cmd, 0, 1, &ch.vb.buffer, &zero);
        vkCmdBindIndexBuffer(cmd, ch.ib.buffer, 0, VK_INDEX_TYPE_UINT32);
        vkCmdDrawIndexed(cmd, ch.index_count, 1, 0, 0, 0);
      }
    };

    draw_pass(0, world_opaque_pipe_, 0.0f);
    // Draw crowd spectators in the opaque pass.
    if (crowd_chunk_.index_count > 0 && frustum_intersects_aabb(frust, crowd_chunk_.aabb_min, crowd_chunk_.aabb_max)) {
      pc.tint[0] = crowd_chunk_.tint[0];
      pc.tint[1] = crowd_chunk_.tint[1];
      pc.tint[2] = crowd_chunk_.tint[2];
      pc.tint[3] = 1.0f;
      pc.params[0] = 0.0f;
      pc.params[1] = 0.0f;
      vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, world_pipe_layout_, 1, 1, &crowd_chunk_.mat_set, 0,
                              nullptr);
      vkCmdPushConstants(cmd, world_pipe_layout_, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0,
                         sizeof(pc), &pc);
      vkCmdBindVertexBuffers(cmd, 0, 1, &crowd_chunk_.vb.buffer, &zero);
      vkCmdBindIndexBuffer(cmd, crowd_chunk_.ib.buffer, 0, VK_INDEX_TYPE_UINT32);
      vkCmdDrawIndexed(cmd, crowd_chunk_.index_count, 1, 0, 0, 0);
    }

    // Mediterranean Ocean deep turquoise-azure body underlay (FH2-04, FH2-13):
    // 32x32 subdivided mesh spanning [-3500..+3500]m snapped in 200m steps around the camera.
    const float ocean_snap_x = std::floor(eye[0] / 200.0f) * 200.0f;
    const float ocean_snap_z = std::floor(eye[2] / 200.0f) * 200.0f;
    if (ocean_enabled_ && ocean_mesh_.index_count > 0 && default_world_mat_.mat_set) {
      auto to_ocean_lin = [](float c) {
        const float cl = std::clamp(c, 0.0f, 1.0f);
        return std::pow(cl, 2.2f) * 0.78f + cl * 0.22f;
      };
      vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, world_opaque_pipe_);
      vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, world_pipe_layout_, 0, 1, &frame_set, 0, nullptr);
      vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, world_pipe_layout_, 1, 1,
                              &default_world_mat_.mat_set, 0, nullptr);
      mat4_translate(ocean_snap_x, ocean_sea_level_y_ - 0.03f, ocean_snap_z, pc.model);
      pc.tint[0] = to_ocean_lin(ocean_deep_color_[0]);
      pc.tint[1] = to_ocean_lin(ocean_deep_color_[1]);
      pc.tint[2] = to_ocean_lin(ocean_deep_color_[2]);
      pc.tint[3] = 1.0f;
      pc.params[0] = 0.0f;
      pc.params[1] = 0.0f;
      pc.params[2] = 0.0f;
      pc.params[3] = 0.0f;
      vkCmdPushConstants(cmd, world_pipe_layout_, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0,
                         sizeof(pc), &pc);
      vkCmdBindVertexBuffers(cmd, 0, 1, &ocean_mesh_.vb.buffer, &zero);
      vkCmdBindIndexBuffer(cmd, ocean_mesh_.ib.buffer, 0, VK_INDEX_TYPE_UINT32);
      vkCmdDrawIndexed(cmd, ocean_mesh_.index_count, 1, 0, 0, 0);
      motion_math::mat4_identity(pc.model);
    }

    draw_pass(1, world_cutout_pipe_, 1.0f);
    // Full-screen real-time 24h atmospheric sky dome drawn at far depth (Hardware Early-Z skips occluded pixels).
    if (sky_pipe_ && sky_set) {
      vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, sky_pipe_);
      vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, sky_pipe_layout_, 0, 1, &sky_set, 0, nullptr);
      vkCmdDraw(cmd, 3, 1, 0, 0);
    }
    draw_pass(2, world_water_pipe_, 2.0f);

    // Mediterranean Ocean shimmering wave surface: dual-scroll normal-mapped ripples, Fresnel sky
    // reflections, sunlit wave glints, and seamless atmospheric horizon fog blend (kFlagWater).
    if (ocean_enabled_ && ocean_mesh_.index_count > 0 && world_water_pipe_ && ocean_mat_set_) {
      vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, world_water_pipe_);
      vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, world_pipe_layout_, 0, 1, &frame_set, 0, nullptr);
      vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, world_pipe_layout_, 1, 1, &ocean_mat_set_, 0,
                              nullptr);
      mat4_translate(ocean_snap_x, ocean_sea_level_y_, ocean_snap_z, pc.model);
      pc.tint[0] = 1.0f;
      pc.tint[1] = 1.0f;
      pc.tint[2] = 1.0f;
      pc.tint[3] = 1.0f;
      pc.params[0] = 2.0f;  // kAlpha: Fresnel-blends wave ripples over the deep turquoise body
      pc.params[1] = float(kWfWater | kWfNormalMap | kWfWaterNormalB);
      pc.params[2] = 0.0f;
      pc.params[3] = 0.0f;
      vkCmdPushConstants(cmd, world_pipe_layout_, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0,
                         sizeof(pc), &pc);
      vkCmdBindVertexBuffers(cmd, 0, 1, &ocean_mesh_.vb.buffer, &zero);
      vkCmdBindIndexBuffer(cmd, ocean_mesh_.ib.buffer, 0, VK_INDEX_TYPE_UINT32);
      vkCmdDrawIndexed(cmd, ocean_mesh_.index_count, 1, 0, 0, 0);
      motion_math::mat4_identity(pc.model);
    }

    draw_pass(4, world_alpha_pipe_, 2.0f);
  } else if (r_.pipeline_) {
    // Fallback path when no visual_batches() exist.
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, r_.pipeline_);
    if (sky_.index_count > 0) {
      float t_eye[16], mvp[16];
      mat4_translate(eye[0], eye[1], eye[2], t_eye);
      motion_math::mat4_mul(vp, t_eye, mvp);
      FrameConstants fc{};
      std::memcpy(fc.view_projection, mvp, sizeof(mvp));
      fc.light_direction[0] = sky_sample_.sun_direction[0];
      fc.light_direction[1] = sky_sample_.sun_direction[1];
      fc.light_direction[2] = sky_sample_.sun_direction[2];
      draw_mesh(cmd, sky_, fc);
    }
    if (world_fallback_.index_count > 0) {
      FrameConstants fc{};
      std::memcpy(fc.view_projection, vp, sizeof(fc.view_projection));
      fc.light_direction[0] = sky_sample_.sun_direction[0];
      fc.light_direction[1] = sky_sample_.sun_direction[1];
      fc.light_direction[2] = sky_sample_.sun_direction[2];
      fc.eye[0] = eye[0]; fc.eye[1] = eye[1]; fc.eye[2] = eye[2];
      draw_mesh(cmd, world_fallback_, fc);
    }
  }
}

void MultiGameGpuHost::draw_vehicles(VkCommandBuffer cmd, const float vp[16], const std::array<float, 3>& eye,
                                     VkDescriptorSet frame_set, size_t start_index) {
  if (start_index >= frame_cars_.size()) return;

  auto build_wheel_model = [&](const GpuCarAsset& asset, const float car_model[16], const GpuWheelPose& w,
                               bool include_spin, float out_model[16]) {
    const float half_track = asset.half_track_x > 0.4f ? asset.half_track_x : 0.78f;
    const float wx = w.right_side ? half_track : -half_track;
    float tw[16], ry[16], rx[16], flip[16], tmp1[16], tmp2[16], wlocal[16];
    mat4_translate(wx, w.local_centre[1], w.local_centre[2], tw);
    mat4_rot_y(-w.steer_rad, ry);
    mat4_scale(w.right_side ? 1.0f : -1.0f, 1.0f, 1.0f, flip);
    motion_math::mat4_mul(tw, ry, tmp1);
    if (include_spin) {
      mat4_rot_x(w.spin_rad, rx);
      motion_math::mat4_mul(tmp1, rx, tmp2);
      motion_math::mat4_mul(tmp2, flip, wlocal);
    } else {
      motion_math::mat4_mul(tmp1, flip, wlocal);
    }
    motion_math::mat4_mul(car_model, wlocal, out_model);
  };

  auto build_part_model = [&](const float car_model[16], const std::array<float, 3>& pivot, const float local_xf[16],
                              float out_model[16]) {
    float tp[16], tm[16], t1[16], t2[16];
    mat4_translate(pivot[0], pivot[1], pivot[2], tp);
    mat4_translate(-pivot[0], -pivot[1], -pivot[2], tm);
    motion_math::mat4_mul(tp, local_xf, t1);
    motion_math::mat4_mul(t1, tm, t2);
    motion_math::mat4_mul(car_model, t2, out_model);
  };

  auto draw_articulated_panels = [&](const GpuCarAsset& asset, const float car_model[16], const GpuCarPose& car,
                                     bool glass_pass) {
    constexpr float kDegToRad = kPi / 180.0f;
    auto draw_hinged = [&](const PbrCarMesh& mesh, float open_amount, float max_deg, bool rot_y_axis) {
      const auto& draws = glass_pass ? mesh.glass_draws : mesh.opaque_draws;
      if (draws.empty()) return;
      const float t = std::clamp(open_amount, 0.0f, 1.0f);
      if (t <= 1e-4f) {
        draw_pbr_car_part(cmd, asset, mesh, car_model, car, glass_pass, 0.0f);
        return;
      }
      float rot[16], pmod[16];
      const float angle_rad = max_deg * kDegToRad * t;
      if (rot_y_axis) mat4_rot_y(angle_rad, rot);
      else mat4_rot_x(angle_rad, rot);
      build_part_model(car_model, mesh.pivot, rot, pmod);
      draw_pbr_car_part(cmd, asset, mesh, pmod, car, glass_pass, 0.0f);
    };

    // Hood hinges at rear edge (min_z) -> -42 deg around local X lifts front nose upward.
    draw_hinged(asset.pbr_hood, car.hood_open, -42.0f, /*rot_y_axis=*/false);
    // Left door hinges at front-outer edge (min_x, max_z) -> +58 deg around Y swings rear edge outward (-X).
    draw_hinged(asset.pbr_door_left, car.door_left_open, 58.0f, /*rot_y_axis=*/true);
    // Right door hinges at front-outer edge (max_x, max_z) -> -58 deg around Y swings rear edge outward (+X).
    draw_hinged(asset.pbr_door_right, car.door_right_open, -58.0f, /*rot_y_axis=*/true);
    // Trunk hinges at front-top edge (max_z) -> +48 deg around local X lifts rear lip upward.
    draw_hinged(asset.pbr_trunk, car.trunk_open, 48.0f, /*rot_y_axis=*/false);
  };

  if (car_opaque_pipe_ && car_glass_pipe_) {
    // Opaque car pass (body, articulated hood/doors/trunk, active wing, steering wheel, 4 wheels, 4 brake rotors).
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, car_opaque_pipe_);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, car_pipe_layout_, 0, 1, &frame_set, 0, nullptr);
    for (size_t ci = start_index; ci < frame_cars_.size(); ++ci) {
      const auto& car = frame_cars_[ci];
      if (car.asset_index >= cars_.size()) continue;
      const auto& asset = cars_[car.asset_index];
      float model[16];
      mat4_from_pose(car.position, car.orientation, model);
      draw_pbr_car_part(cmd, asset, asset.pbr_body, model, car, /*glass_pass=*/false, 0.0f);
      draw_articulated_panels(asset, model, car, /*glass_pass=*/false);

      if (!asset.pbr_active_wing.opaque_draws.empty()) {
        const float dep = std::clamp(car.active_aero_deploy, 0.0f, 1.0f);
        float rx[16], tr[16], loc[16], wmod[16];
        mat4_rot_x(dep * 0.24f, rx);
        mat4_translate(0.0f, dep * 0.09f, 0.0f, tr);
        motion_math::mat4_mul(tr, rx, loc);
        build_part_model(model, asset.pbr_active_wing.pivot, loc, wmod);
        draw_pbr_car_part(cmd, asset, asset.pbr_active_wing, wmod, car, /*glass_pass=*/false, 0.0f);
      }

      if (!asset.pbr_steering_wheel.opaque_draws.empty()) {
        // Rotate steering wheel around its forward-tilted column axis (~18 deg tilt).
        const float a = car.steer_wheel_rad;
        const float c = std::cos(a), s = std::sin(a);
        float rz[16];
        motion_math::mat4_identity(rz);
        rz[0] = c;  rz[1] = s;
        rz[4] = -s; rz[5] = c;
        float swmod[16];
        build_part_model(model, asset.pbr_steering_wheel.pivot, rz, swmod);
        draw_pbr_car_part(cmd, asset, asset.pbr_steering_wheel, swmod, car, /*glass_pass=*/false, 0.0f);
      }

      for (int wi = 0; wi < 4; ++wi) {
        const auto& w = car.wheels[size_t(wi)];
        float wmod[16], bmod[16];
        build_wheel_model(asset, model, w, /*include_spin=*/true, wmod);
        draw_pbr_car_part(cmd, asset, asset.pbr_wheel, wmod, car, /*glass_pass=*/false, 0.0f);
        build_wheel_model(asset, model, w, /*include_spin=*/false, bmod);
        const float glow = (wi < 2) ? car.brake_glow_front : car.brake_glow_rear;
        draw_pbr_car_part(cmd, asset, asset.pbr_brake, bmod, car, /*glass_pass=*/false, glow);
      }
    }

    // Transparent glass pass (windshield, side windows on articulated doors, lamp lenses).
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, car_glass_pipe_);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, car_pipe_layout_, 0, 1, &frame_set, 0, nullptr);
    for (size_t ci = start_index; ci < frame_cars_.size(); ++ci) {
      const auto& car = frame_cars_[ci];
      if (car.asset_index >= cars_.size()) continue;
      const auto& asset = cars_[car.asset_index];
      const bool any_glass = !asset.pbr_body.glass_draws.empty() || !asset.pbr_hood.glass_draws.empty() ||
                             !asset.pbr_door_left.glass_draws.empty() || !asset.pbr_door_right.glass_draws.empty() ||
                             !asset.pbr_trunk.glass_draws.empty();
      if (!any_glass) continue;
      float model[16];
      mat4_from_pose(car.position, car.orientation, model);
      draw_pbr_car_part(cmd, asset, asset.pbr_body, model, car, /*glass_pass=*/true, 0.0f);
      draw_articulated_panels(asset, model, car, /*glass_pass=*/true);
    }
  } else if (r_.pipeline_) {
    // Legacy car.vert / car.frag fallback.
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, r_.pipeline_);
    for (size_t ci = start_index; ci < frame_cars_.size(); ++ci) {
      const auto& car = frame_cars_[ci];
      if (car.asset_index >= cars_.size()) continue;
      const auto& asset = cars_[car.asset_index];
      float model[16], mvp[16];
      mat4_from_pose(car.position, car.orientation, model);
      motion_math::mat4_mul(vp, model, mvp);
      const drive::Vec3 l_local = drive::rotate_inverse(
          car.orientation, {sky_sample_.sun_direction[0], sky_sample_.sun_direction[1], sky_sample_.sun_direction[2]});
      const drive::Vec3 eye_local = drive::rotate_inverse(
          car.orientation, {eye[0] - car.position.x, eye[1] - car.position.y, eye[2] - car.position.z});
      FrameConstants fc{};
      std::memcpy(fc.view_projection, mvp, sizeof(mvp));
      fc.light_direction[0] = float(l_local.x); fc.light_direction[1] = float(l_local.y); fc.light_direction[2] = float(l_local.z);
      fc.paint[0] = car.paint[0]; fc.paint[1] = car.paint[1]; fc.paint[2] = car.paint[2]; fc.paint[3] = 1.0f;
      fc.eye[0] = float(eye_local.x); fc.eye[1] = float(eye_local.y); fc.eye[2] = float(eye_local.z);
      draw_mesh(cmd, asset.body, fc);
      for (int wi = 0; wi < 4; ++wi) {
        float wmod[16], bmod[16], wmvp[16];
        build_wheel_model(asset, model, car.wheels[size_t(wi)], true, wmod);
        motion_math::mat4_mul(vp, wmod, wmvp);
        FrameConstants wfc = fc;
        std::memcpy(wfc.view_projection, wmvp, sizeof(wmvp));
        draw_mesh(cmd, asset.wheel, wfc);
        build_wheel_model(asset, model, car.wheels[size_t(wi)], false, bmod);
        motion_math::mat4_mul(vp, bmod, wmvp);
        std::memcpy(wfc.view_projection, wmvp, sizeof(wmvp));
        draw_mesh(cmd, asset.brake, wfc);
      }
    }
  }
}

void MultiGameGpuHost::record_rearview_mirror(VkCommandBuffer cmd) {
  if (!mirror_ready_ || !mirror_enabled_ || !mirror_resolved_.image || !mirror_depth_.image) return;
  const bool msaa = (r_.samples_ > VK_SAMPLE_COUNT_1_BIT) && (mirror_msaa_color_.image != VK_NULL_HANDLE) &&
                    (mirror_msaa_color_.view != VK_NULL_HANDLE);

  // 1. Transition offscreen mirror targets from UNDEFINED (LOAD_OP_CLEAR avoids stale layout bugs on any frame).
  VkImageMemoryBarrier2 pre[3]{};
  uint32_t pre_count = 0;

  pre[pre_count] = {VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
  pre[pre_count].srcStageMask =
      VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
  pre[pre_count].srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
  pre[pre_count].dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
  pre[pre_count].dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
  pre[pre_count].oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  pre[pre_count].newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
  pre[pre_count].image = mirror_resolved_.image;
  pre[pre_count].subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
  ++pre_count;

  if (msaa) {
    pre[pre_count] = {VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
    pre[pre_count].srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
    pre[pre_count].srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
    pre[pre_count].dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
    pre[pre_count].dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
    pre[pre_count].oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    pre[pre_count].newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    pre[pre_count].image = mirror_msaa_color_.image;
    pre[pre_count].subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    ++pre_count;
  }

  pre[pre_count] = {VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
  pre[pre_count].srcStageMask =
      VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
  pre[pre_count].srcAccessMask = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
  pre[pre_count].dstStageMask =
      VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
  pre[pre_count].dstAccessMask =
      VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
  pre[pre_count].oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  pre[pre_count].newLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
  pre[pre_count].image = mirror_depth_.image;
  pre[pre_count].subresourceRange = {VK_IMAGE_ASPECT_DEPTH_BIT, 0, 1, 0, 1};
  ++pre_count;

  VkDependencyInfo dep_in{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
  dep_in.imageMemoryBarrierCount = pre_count;
  dep_in.pImageMemoryBarriers = pre;
  vkCmdPipelineBarrier2(cmd, &dep_in);

  // 2. Render 512x128 rear-facing world + sky + trailing rival cars (skip player car index 0).
  VkRenderingAttachmentInfo color{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
  color.imageView = msaa ? mirror_msaa_color_.view : mirror_resolved_.view;
  color.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
  color.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
  color.storeOp = msaa ? VK_ATTACHMENT_STORE_OP_DONT_CARE : VK_ATTACHMENT_STORE_OP_STORE;
  color.clearValue.color = {{r_.scene_.clear[0], r_.scene_.clear[1], r_.scene_.clear[2], r_.scene_.clear[3]}};
  if (r_.post()) {
    for (int k = 0; k < 3; ++k) {
      const float c = r_.scene_.clear[k];
      color.clearValue.color.float32[k] = c <= 0.04045f ? c / 12.92f : std::pow((c + 0.055f) / 1.055f, 2.4f);
    }
    color.clearValue.color.float32[3] = 0.0f;
  }
  if (msaa) {
    color.resolveMode = VK_RESOLVE_MODE_AVERAGE_BIT;
    color.resolveImageView = mirror_resolved_.view;
    color.resolveImageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
  }

  VkRenderingAttachmentInfo depth{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
  depth.imageView = mirror_depth_.view;
  depth.imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
  depth.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
  depth.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
  depth.clearValue.depthStencil = {r_.reverse_z() ? 0.0f : 1.0f, 0};

  VkRenderingInfo ri{VK_STRUCTURE_TYPE_RENDERING_INFO};
  ri.renderArea = {{0, 0}, {kMirrorWidth, kMirrorHeight}};
  ri.layerCount = 1;
  ri.colorAttachmentCount = 1;
  ri.pColorAttachments = &color;
  ri.pDepthAttachment = &depth;
  vkCmdBeginRendering(cmd, &ri);

  const VkViewport vp{0.0f, 0.0f, float(kMirrorWidth), float(kMirrorHeight), 0.0f, 1.0f};
  const VkRect2D sc{{0, 0}, {kMirrorWidth, kMirrorHeight}};
  vkCmdSetViewport(cmd, 0, 1, &vp);
  vkCmdSetScissor(cmd, 0, 1, &sc);
  r_.reset_vrs(cmd);

  draw_world_and_sky(cmd, mirror_vp_, mirror_eye_, mirror_frame_set_, mirror_sky_set_);
  draw_vehicles(cmd, mirror_vp_, mirror_eye_, mirror_frame_set_, /*start_index=*/1);

  vkCmdEndRendering(cmd);

  // 3. Transition mirror_resolved_ to SHADER_READ_ONLY_OPTIMAL for sampling in draw_scene().
  VkImageMemoryBarrier2 to_read{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
  to_read.srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
  to_read.srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
  to_read.dstStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
  to_read.dstAccessMask = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT;
  to_read.oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
  to_read.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
  to_read.image = mirror_resolved_.image;
  to_read.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
  VkDependencyInfo dep_out{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
  dep_out.imageMemoryBarrierCount = 1;
  dep_out.pImageMemoryBarriers = &to_read;
  vkCmdPipelineBarrier2(cmd, &dep_out);
  mirror_rendered_this_frame_ = true;
}

void MultiGameGpuHost::draw_scene(VkCommandBuffer cmd) {
  const VkDeviceSize zero = 0;

  // 1. Multi-material textured world chunks (world.vert + world.frag with 3-cascade CSM + cubemap IBL + fog!).
  draw_world_and_sky(cmd, view_proj_, eye_, world_frame_set_, sky_set_);

  // 2. Skidmarks, off-road tyre ruts, 3D speed-colored racing/braking line & glowing 3D GPS road ribbon.
  if (skid_pipe_ &&
      (skid_asphalt_count_ > 0 || skid_rut_count_ > 0 || racing_line_count_ > 0 || gps_ribbon_count_ > 0)) {
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, skid_pipe_);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, skid_pipe_layout_, 0, 1, &world_frame_set_, 0,
                            nullptr);
    MgSkidPush spc{};
    motion_math::mat4_identity(spc.model);
    spc.sun_dir[0] = sky_sample_.sun_direction[0];
    spc.sun_dir[1] = std::max(0.18f, sky_sample_.sun_direction[1]);
    spc.sun_dir[2] = sky_sample_.sun_direction[2];
    spc.sun_dir[3] = 1.0f;
    spc.up_dir[1] = 1.0f;
    if (skid_asphalt_count_ > 0 && skid_asphalt_set_) {
      spc.up_dir[3] = 0.0f;
      vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, skid_pipe_layout_, 1, 1, &skid_asphalt_set_, 0,
                              nullptr);
      vkCmdPushConstants(cmd, skid_pipe_layout_, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0,
                         sizeof(spc), &spc);
      vkCmdBindVertexBuffers(cmd, 0, 1, &skid_asphalt_vb_.buffer, &zero);
      vkCmdDraw(cmd, skid_asphalt_count_, 1, 0, 0);
    }
    if (skid_rut_count_ > 0 && skid_rut_set_) {
      spc.up_dir[3] = 1.0f;
      vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, skid_pipe_layout_, 1, 1, &skid_rut_set_, 0,
                              nullptr);
      vkCmdPushConstants(cmd, skid_pipe_layout_, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0,
                         sizeof(spc), &spc);
      vkCmdBindVertexBuffers(cmd, 0, 1, &skid_rut_vb_.buffer, &zero);
      vkCmdDraw(cmd, skid_rut_count_, 1, 0, 0);
    }
    if (gps_ribbon_count_ > 0 && racing_line_set_) {
      const float sky_top_sum_gps =
          sky_sample_.sky_top_rgb[0] + sky_sample_.sky_top_rgb[1] + sky_sample_.sky_top_rgb[2];
      const float night_gps = has_tod_state_
                                  ? std::clamp(tod_state_.switch_on_lights, 0.0f, 1.0f)
                                  : ((sky_sample_.sun_direction[1] < 0.08f || sky_top_sum_gps < 0.30f) ? 1.0f : 0.0f);
      spc.sun_dir[3] = 2.35f + 2.40f * night_gps;  // glowing Horizon-cyan 3D GPS road ribbon day & night
      spc.up_dir[3] = 1.0f;
      vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, skid_pipe_layout_, 1, 1, &racing_line_set_, 0,
                              nullptr);
      vkCmdPushConstants(cmd, skid_pipe_layout_, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0,
                         sizeof(spc), &spc);
      vkCmdBindVertexBuffers(cmd, 0, 1, &gps_ribbon_vb_.buffer, &zero);
      vkCmdDraw(cmd, gps_ribbon_count_, 1, 0, 0);
    }
    if (racing_line_count_ > 0 && racing_line_set_) {
      spc.sun_dir[3] = 2.15f;  // crisp luminous driving line arrows on asphalt
      spc.up_dir[3] = 1.0f;
      vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, skid_pipe_layout_, 1, 1, &racing_line_set_, 0,
                              nullptr);
      vkCmdPushConstants(cmd, skid_pipe_layout_, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0,
                         sizeof(spc), &spc);
      vkCmdBindVertexBuffers(cmd, 0, 1, &racing_line_vb_.buffer, &zero);
      vkCmdDraw(cmd, racing_line_count_, 1, 0, 0);
    }
  }

  // 2b. Analytical under-car soft contact AO shadows (contact_shadow.vert / contact_shadow.frag).
  record_contact_shadows(cmd);

  // 3. FH2 Smashable Bonus Boards, Speed Trap Gantries, Animated Festival Banners, Race Checkpoint Arches & Showcase Rival.
  if ((!frame_boards_.empty() || !frame_speed_traps_.empty() || !frame_banners_.empty() ||
       !frame_checkpoints_.empty() || frame_showcase_rival_.active) &&
      r_.pipeline_) {
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, r_.pipeline_);
    const FrustumPlanes prop_frust = extract_frustum_planes(view_proj_);
    constexpr float kPropMaxDistSq = 350.0f * 350.0f;
    const V3 prop_sun = has_tod_state_
                            ? vnorm({tod_state_.sun_dir[0], std::max(0.25f, tod_state_.sun_dir[1]),
                                     tod_state_.sun_dir[2]})
                            : vnorm({sky_sample_.sun_direction[0], std::max(0.25f, sky_sample_.sun_direction[1]),
                                     sky_sample_.sun_direction[2]});
    auto prop_visible = [&](const std::array<float, 3>& pos, float rx, float h) -> bool {
      const float dx = pos[0] - eye_[0];
      const float dy = pos[1] - eye_[1];
      const float dz = pos[2] - eye_[2];
      if (dx * dx + dy * dy + dz * dz > kPropMaxDistSq) return false;
      return frustum_intersects_aabb(prop_frust, {pos[0] - rx, pos[1] - 0.25f, pos[2] - rx},
                                     {pos[0] + rx, pos[1] + h, pos[2] + rx});
    };
    auto set_local_light_and_eye = [&](FrameConstants& fc, const std::array<float, 3>& pos, float yaw_rad) {
      // Inverse of mat4_rot_y(yaw_rad): transforms world sun/eye vectors into prop local space for accurate specular.
      const float c = std::cos(yaw_rad);
      const float s = std::sin(yaw_rad);
      fc.light_direction[0] = c * prop_sun.x - s * prop_sun.z;
      fc.light_direction[1] = prop_sun.y;
      fc.light_direction[2] = s * prop_sun.x + c * prop_sun.z;
      const float ex = eye_[0] - pos[0];
      const float ey = eye_[1] - pos[1];
      const float ez = eye_[2] - pos[2];
      fc.eye[0] = c * ex - s * ez;
      fc.eye[1] = ey;
      fc.eye[2] = s * ex + c * ez;
    };

    for (const auto& b : frame_boards_) {
      const GpuMesh& bm = b.is_fast_travel ? board_ft_mesh_ : board_xp_mesh_;
      if (bm.index_count == 0 || !prop_visible(b.position, 1.15f, 1.85f)) continue;
      float t[16], ry[16], mod[16], mvp[16];
      mat4_translate(b.position[0], b.position[1], b.position[2], t);
      mat4_rot_y(b.yaw_rad, ry);
      motion_math::mat4_mul(t, ry, mod);
      motion_math::mat4_mul(view_proj_, mod, mvp);
      FrameConstants fc{};
      std::memcpy(fc.view_projection, mvp, sizeof(mvp));
      set_local_light_and_eye(fc, b.position, b.yaw_rad);
      if (b.is_fast_travel) {
        // Luminous orange-gold glowing border accent for FH2 Fast Travel boards.
        fc.paint[0] = 2.05f; fc.paint[1] = 1.32f; fc.paint[2] = 0.24f; fc.paint[3] = 1.0f;
      } else {
        // Luminous purple-violet glowing border accent for FH2 XP boards.
        fc.paint[0] = 1.45f; fc.paint[1] = 0.38f; fc.paint[2] = 1.95f; fc.paint[3] = 1.0f;
      }
      draw_mesh(cmd, bm, fc);
    }

    if (speed_trap_mesh_.index_count > 0) {
      for (const auto& st : frame_speed_traps_) {
        if (!prop_visible(st.position, 0.85f, 4.10f)) continue;
        float t[16], ry[16], mod[16], mvp[16];
        mat4_translate(st.position[0], st.position[1], st.position[2], t);
        mat4_rot_y(st.yaw_rad, ry);
        motion_math::mat4_mul(t, ry, mod);
        motion_math::mat4_mul(view_proj_, mod, mvp);
        FrameConstants fc{};
        std::memcpy(fc.view_projection, mvp, sizeof(mvp));
        set_local_light_and_eye(fc, st.position, st.yaw_rad);
        if (st.triggered) {
          // Bright white-gold Horizon flash beacon when the speed trap has been triggered.
          fc.paint[0] = 2.35f; fc.paint[1] = 2.05f; fc.paint[2] = 1.15f; fc.paint[3] = 1.0f;
        } else {
          // Crisp glowing Riviera cyan LED beacon strip on active roadside speed traps.
          fc.paint[0] = 0.18f; fc.paint[1] = 1.55f; fc.paint[2] = 2.05f; fc.paint[3] = 1.0f;
        }
        draw_mesh(cmd, speed_trap_mesh_, fc);
      }
    }

    for (const auto& bn : frame_banners_) {
      const GpuMesh& bm = (bn.style & 1u) ? banner_cyan_mesh_ : banner_orange_mesh_;
      if (bm.index_count == 0 || !prop_visible(bn.position, 2.0f, std::max(bn.height_m + 0.8f, 3.0f))) continue;
      float t[16], ry[16], rz[16], sc[16], m1[16], m2[16], mod[16], mvp[16];
      mat4_translate(bn.position[0], bn.position[1], bn.position[2], t);
      mat4_rot_y(bn.yaw_rad, ry);
      const float cs = std::cos(bn.sway_rad), sn = std::sin(bn.sway_rad);
      motion_math::mat4_identity(rz);
      rz[0] = cs; rz[1] = sn; rz[4] = -sn; rz[5] = cs;
      const float hs = std::clamp(bn.height_m / 4.5f, 0.5f, 2.5f);
      mat4_scale(hs, hs, hs, sc);
      motion_math::mat4_mul(t, ry, m1);
      motion_math::mat4_mul(m1, rz, m2);
      motion_math::mat4_mul(m2, sc, mod);
      motion_math::mat4_mul(view_proj_, mod, mvp);
      FrameConstants fc{};
      std::memcpy(fc.view_projection, mvp, sizeof(mvp));
      set_local_light_and_eye(fc, bn.position, bn.yaw_rad);
      fc.paint[0] = fc.paint[1] = fc.paint[2] = fc.paint[3] = 1.0f;
      draw_mesh(cmd, bm, fc);
    }

    if (checkpoint_pylon_mesh_.index_count > 0 && !frame_checkpoints_.empty()) {
      constexpr float kCheckpointMaxDistSq = 650.0f * 650.0f;
      for (const auto& cp : frame_checkpoints_) {
        const float width_m = std::isfinite(cp.width_m) ? std::clamp(cp.width_m, 4.0f, 40.0f) : 14.0f;
        const float half_w = width_m * 0.5f;
        const float dx = cp.center[0] - eye_[0];
        const float dy = cp.center[1] - eye_[1];
        const float dz = cp.center[2] - eye_[2];
        if (dx * dx + dy * dy + dz * dz > kCheckpointMaxDistSq) continue;
        const float bound_r = half_w + 2.0f;
        if (!frustum_intersects_aabb(prop_frust,
                                     {cp.center[0] - bound_r, cp.center[1] - 0.5f, cp.center[2] - bound_r},
                                     {cp.center[0] + bound_r, cp.center[1] + 7.2f, cp.center[2] + bound_r})) {
          continue;
        }
        const float heading = std::isfinite(cp.heading_rad) ? cp.heading_rad : 0.0f;
        // Under mat4_rot_y(heading): local +Z -> (sin(h), 0, cos(h)), local +X (right) -> (cos(h), 0, -sin(h)).
        const float rx = std::cos(heading);
        const float rz = -std::sin(heading);
        const std::array<float, 3> accent{
            std::isfinite(cp.accent_rgb[0]) ? std::clamp(cp.accent_rgb[0], 0.0f, 2.0f) * 1.45f : 1.45f,
            std::isfinite(cp.accent_rgb[1]) ? std::clamp(cp.accent_rgb[1], 0.0f, 2.0f) * 1.45f : 0.55f,
            std::isfinite(cp.accent_rgb[2]) ? std::clamp(cp.accent_rgb[2], 0.0f, 2.0f) * 1.45f : 0.09f,
        };

        // Left & right angled Horizon Festival pylons at center +- right * (width_m * 0.5f).
        for (int side = 0; side < 2; ++side) {
          const float sign = (side == 0) ? -1.0f : 1.0f;
          const std::array<float, 3> ppos{cp.center[0] + rx * (half_w * sign), cp.center[1],
                                          cp.center[2] + rz * (half_w * sign)};
          const float pyaw = (side == 0) ? heading : (heading + kPi);
          float t[16], ry[16], mod[16], mvp[16];
          mat4_translate(ppos[0], ppos[1], ppos[2], t);
          mat4_rot_y(pyaw, ry);
          motion_math::mat4_mul(t, ry, mod);
          motion_math::mat4_mul(view_proj_, mod, mvp);
          FrameConstants fc{};
          std::memcpy(fc.view_projection, mvp, sizeof(mvp));
          set_local_light_and_eye(fc, ppos, pyaw);
          fc.paint[0] = accent[0];
          fc.paint[1] = accent[1];
          fc.paint[2] = accent[2];
          fc.paint[3] = 1.0f;
          draw_mesh(cmd, checkpoint_pylon_mesh_, fc);
        }

        // Overhead checkered finish banner bar spanning across both pylons when is_finish == true.
        if (cp.is_finish && checkpoint_finish_bar_mesh_.index_count > 0) {
          float t[16], ry[16], sc[16], m1[16], mod[16], mvp[16];
          mat4_translate(cp.center[0], cp.center[1], cp.center[2], t);
          mat4_rot_y(heading, ry);
          mat4_scale(width_m + 0.6f, 1.0f, 1.0f, sc);
          motion_math::mat4_mul(t, ry, m1);
          motion_math::mat4_mul(m1, sc, mod);
          motion_math::mat4_mul(view_proj_, mod, mvp);
          FrameConstants fc{};
          std::memcpy(fc.view_projection, mvp, sizeof(mvp));
          set_local_light_and_eye(fc, cp.center, heading);
          fc.paint[0] = accent[0];
          fc.paint[1] = accent[1];
          fc.paint[2] = accent[2];
          fc.paint[3] = 1.0f;
          draw_mesh(cmd, checkpoint_finish_bar_mesh_, fc);
        }
      }
    }
    if (frame_showcase_rival_.active && showcase_rival_mesh_.index_count > 0) {
      const auto& rv = frame_showcase_rival_;
      float t[16], ry[16], rx[16], rz[16], sc[16], m1[16], m2[16], m3[16], mod[16], mvp[16];
      mat4_translate(rv.position[0], rv.position[1], rv.position[2], t);
      mat4_rot_y(rv.yaw_rad, ry);
      mat4_rot_x(rv.pitch_rad, rx);
      const float cr = std::cos(rv.roll_rad), sr = std::sin(rv.roll_rad);
      motion_math::mat4_identity(rz);
      rz[0] = cr; rz[1] = sr; rz[4] = -sr; rz[5] = cr;
      const float s = std::clamp(rv.scale, 0.4f, 4.0f);
      mat4_scale(s, s, s, sc);
      motion_math::mat4_mul(t, ry, m1);
      motion_math::mat4_mul(m1, rx, m2);
      motion_math::mat4_mul(m2, rz, m3);
      motion_math::mat4_mul(m3, sc, mod);
      motion_math::mat4_mul(view_proj_, mod, mvp);
      FrameConstants fc{};
      std::memcpy(fc.view_projection, mvp, sizeof(mvp));
      fc.light_direction[0] = sky_sample_.sun_direction[0];
      fc.light_direction[1] = std::max(0.25f, sky_sample_.sun_direction[1]);
      fc.light_direction[2] = sky_sample_.sun_direction[2];
      fc.paint[0] = fc.paint[1] = fc.paint[2] = fc.paint[3] = 1.0f;
      fc.eye[0] = eye_[0]; fc.eye[1] = eye_[1]; fc.eye[2] = eye_[2];
      draw_mesh(cmd, showcase_rival_mesh_, fc);
    }
  }

  // 4. Active vehicles: PBR showroom shader (clearcoat metallic paint, XPR cubemap IBL, CSM shadows,
  //    glass, chrome, carbon, emissive lamps, glowing brake rotors, animated steering wheel & active wing).
  draw_vehicles(cmd, view_proj_, eye_, world_frame_set_, /*start_index=*/0);

  // 5. Live 3D in-cockpit DigitalGauge RTT screen mounted on the dashboard in Cockpit view (FM3-10).
  if (show_cockpit_gauge_ && cockpit_gauge_quad_.index_count > 0 && r_.pipeline_) {
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, r_.pipeline_);
    FrameConstants gfc{};
    std::memcpy(gfc.view_projection, view_proj_, sizeof(view_proj_));
    gfc.light_direction[0] = 0.0f;
    gfc.light_direction[1] = 1.0f;
    gfc.light_direction[2] = 0.0f;
    gfc.paint[0] = gfc.paint[1] = gfc.paint[2] = gfc.paint[3] = 1.0f;
    gfc.eye[0] = eye_[0];
    gfc.eye[1] = eye_[1];
    gfc.eye[2] = eye_[2];
    draw_mesh(cmd, cockpit_gauge_quad_, gfc);
  }

  // 6. Slip-driven tyre smoke, dirt roost, sparks & smashable debris particles (particle.vert / particle.frag).
  if ((particle_alpha_count_ > 0 || particle_add_count_ > 0) && particle_tex_set_) {
    MgParticlePush ppc{};
    ppc.viewport_near[0] = 1.0f / float(std::max<uint32_t>(r_.target_width_, 1u));
    ppc.viewport_near[1] = 1.0f / float(std::max<uint32_t>(r_.target_height_, 1u));
    ppc.viewport_near[2] = 0.12f;
    ppc.viewport_near[3] = (!frame_cars_.empty() && frame_cars_[0].is_cockpit_view) ? 1.8f : 0.0f;
    ppc.sun_dir[0] = sky_sample_.sun_direction[0];
    ppc.sun_dir[1] = std::max(0.18f, sky_sample_.sun_direction[1]);
    ppc.sun_dir[2] = sky_sample_.sun_direction[2];
    ppc.sun_dir[3] = 1.0f;
    ppc.up_dir[1] = 1.0f;
    ppc.up_dir[3] = 0.0f;  // no scene_depth bound

    if (particle_alpha_count_ > 0 && particle_alpha_pipe_) {
      vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, particle_alpha_pipe_);
      vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, particle_pipe_layout_, 0, 1, &world_frame_set_, 0,
                              nullptr);
      vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, particle_pipe_layout_, 1, 1, &particle_tex_set_, 0,
                              nullptr);
      vkCmdPushConstants(cmd, particle_pipe_layout_, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0,
                         sizeof(ppc), &ppc);
      vkCmdBindVertexBuffers(cmd, 0, 1, &particle_alpha_vb_.buffer, &zero);
      vkCmdDraw(cmd, 6, particle_alpha_count_, 0, 0);
    }
    if (particle_add_count_ > 0 && particle_add_pipe_) {
      vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, particle_add_pipe_);
      vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, particle_pipe_layout_, 0, 1, &world_frame_set_, 0,
                              nullptr);
      vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, particle_pipe_layout_, 1, 1, &particle_tex_set_, 0,
                              nullptr);
      vkCmdPushConstants(cmd, particle_pipe_layout_, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0,
                         sizeof(ppc), &ppc);
      vkCmdBindVertexBuffers(cmd, 0, 1, &particle_add_vb_.buffer, &zero);
      vkCmdDraw(cmd, 6, particle_add_count_, 0, 0);
    }
  }

  // 7. Live GPU-resident Rearview Mirror HUD quad (FM3-16, ARCH-25).
  if (mirror_ready_ && mirror_enabled_ && mirror_rendered_this_frame_ && r_.pipeline_ && mirror_quad_vb_.buffer &&
      mirror_quad_ib_.buffer && mirror_quad_dset_) {
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, r_.pipeline_);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, r_.pipeline_layout_, 0, 1, &mirror_quad_dset_, 0,
                            nullptr);
    FrameConstants mfc{};
    motion_math::mat4_identity(mfc.view_projection);
    mfc.light_direction[0] = 0.0f;
    mfc.light_direction[1] = 1.0f;
    mfc.light_direction[2] = 0.0f;
    mfc.light_direction[3] = 0.0f;
    mfc.paint[0] = mfc.paint[1] = mfc.paint[2] = mfc.paint[3] = 1.0f;
    mfc.eye[0] = 0.0f;
    mfc.eye[1] = 1.15f;
    mfc.eye[2] = -20.0f;
    mfc.eye[3] = 0.0f;
    vkCmdPushConstants(cmd, r_.pipeline_layout_, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0,
                       sizeof(FrameConstants), &mfc);
    vkCmdBindVertexBuffers(cmd, 0, 1, &mirror_quad_vb_.buffer, &zero);
    vkCmdBindIndexBuffer(cmd, mirror_quad_ib_.buffer, 0, VK_INDEX_TYPE_UINT32);
    vkCmdDrawIndexed(cmd, 6, 1, 0, 0, 0);
  }
}

}  // namespace carview
