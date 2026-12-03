#include "fh1data/ui_scene.h"

#include "fh1data/archive.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>
#include <unordered_map>

namespace fh1 {
namespace {

// A big-endian reader that fails (and stays failed) past the end.
struct Reader {
  std::span<const uint8_t> d;
  size_t p = 0;
  bool bad = false;
  bool need(size_t n) {
    if (bad || p + n > d.size()) return bad = true, false;
    return true;
  }
  uint32_t u32() {
    if (!need(4)) return 0;
    const uint32_t v = uint32_t(d[p]) << 24 | uint32_t(d[p + 1]) << 16 | uint32_t(d[p + 2]) << 8 | d[p + 3];
    p += 4;
    return v;
  }
  uint8_t u8() { return need(1) ? d[p++] : 0; }
  float f32() {
    const uint32_t v = u32();
    float f;
    std::memcpy(&f, &v, 4);
    return f;
  }
  std::string str() {
    const uint32_t n = u32();
    if (!need(n)) return {};
    std::string s(reinterpret_cast<const char*>(d.data() + p), n);
    p += n;
    return s;
  }
  void skip(size_t n) {
    if (need(n)) p += n;
  }
};

}  // namespace

int UiScene::find_object(uint32_t id) const {
  for (size_t i = 0; i < objects.size(); ++i)
    if (objects[i].id == id) return int(i);
  return -1;
}

const UiGeometry* UiScene::geometry_of(int node_index) const {
  if (node_index < 0 || size_t(node_index) >= nodes.size()) return nullptr;
  const int oi = nodes[size_t(node_index)].object_index;
  if (oi < 0 || size_t(oi) >= objects.size()) return nullptr;
  const UiObject& o = objects[size_t(oi)];
  if (o.kind != UiObjectKind::kModel || o.geometry >= geometries.size()) return nullptr;
  return &geometries[o.geometry];
}

bool UiBgfDocument::has_contract(std::string_view type) const {
  for (const auto& c : contracts)
    if (c.type == type) return true;
  return false;
}

std::vector<const UiContract*> UiBgfDocument::find_contracts(std::string_view type) const {
  std::vector<const UiContract*> out;
  for (const auto& c : contracts)
    if (c.type == type) out.push_back(&c);
  return out;
}

bool parse_ui_fbf(std::span<const uint8_t> data, UiScene& out, std::string* error) {
  Reader r{data};
  out.version = r.u32();
  const uint32_t n = r.u32();
  if (r.bad || out.version < 1006 || out.version > 1008 || n > 1000000) {
    if (error) *error = "not an FBF (version " + std::to_string(out.version) + ")";
    return false;
  }
  out.objects.clear();
  out.objects.reserve(n);
  for (uint32_t i = 0; i < n && !r.bad; ++i) {
    UiObject o;
    o.kind = UiObjectKind(r.u32());
    o.id = r.u32();
    o.name = r.str();
    switch (o.kind) {
      case UiObjectKind::kGroup: break;
      case UiObjectKind::kText: {
        o.text_flags = r.u32();
        o.text_default = r.str();
        o.text_style = r.str();
        o.text_scale[0] = r.f32();
        o.text_scale[1] = r.f32();
        o.font = r.str();
        uint32_t w[8];
        for (auto& v : w) v = r.u32();
        o.text_size = w[0], o.text_align = w[1];
        o.text_valign = w[2], o.text_mode = w[3];
        std::memcpy(&o.text_spacing[0], &w[4], 4);
        std::memcpy(&o.text_spacing[1], &w[5], 4);
        std::memcpy(&o.text_scroll[0], &w[6], 4);
        std::memcpy(&o.text_scroll[1], &w[7], 4);
        o.text_extra_words = {w[6], w[7]};
        o.text_wrap_flag = r.u8();
        o.text_width = (out.version == 1008) ? r.f32() : -1.0f;
        if (out.version >= 1007 && r.u8()) {
          o.text_has_effect = true;
          o.text_has_shadow = r.u8() != 0;
          for (auto& c : o.text_shadow_colour) c = r.f32();
          o.text_shadow_offset[0] = r.f32();
          o.text_shadow_offset[1] = r.f32();
          if (r.need(o.text_effect_tail.size())) {
            std::memcpy(o.text_effect_tail.data(), data.data() + r.p, o.text_effect_tail.size());
            r.p += o.text_effect_tail.size();
          }
        }
        break;
      }
      case UiObjectKind::kCamera:
        for (auto& m : o.camera_matrix) m = r.f32();
        break;
      case UiObjectKind::kLayer: r.skip(24); break;
      case UiObjectKind::kModel: o.geometry = r.u32(), r.f32(); break;
      case UiObjectKind::kMaterial: {
        for (auto& c : o.colour) c = r.f32();
        r.skip(76);
        const uint32_t blend_dst = r.u32();
        o.additive = (blend_dst == 1u);
        r.skip(8);
        break;
      }
      case UiObjectKind::kLight: r.skip(104); break;
      case UiObjectKind::kTexture:
        o.owner = r.u32();
        o.path = r.str();
        for (auto& m : o.matrix) m = r.f32();
        // 52-byte sampler tail: 7 floats + flag + addressing mode + 4 small enums.
        o.tex_rotation = r.f32();
        o.tex_u_offset = r.f32();
        o.tex_v_offset = r.f32();
        o.tex_u_scale = r.f32();
        o.tex_v_scale = r.f32();
        o.tex_pivot_u = r.f32();
        o.tex_pivot_v = r.f32();
        o.tex_flag = r.u32();
        o.tex_address_mode = r.u32();
        for (auto& e : o.tex_sampler_enums) e = r.u32();
        break;
      case UiObjectKind::kExtended11: {
        // Gracefully resynchronize past kind-11 objects without failing the scene.
        auto u32_at = [&](size_t off) -> uint32_t {
          return uint32_t(data[off]) << 24 | uint32_t(data[off + 1]) << 16 |
                 uint32_t(data[off + 2]) << 8 | data[off + 3];
        };
        auto looks_like_next = [&](size_t off) -> bool {
          if (i + 1 == n) {
            if (off + 12 > data.size()) return off == data.size();
            const uint32_t gc = u32_at(off);
            const uint32_t ex = u32_at(off + 4);
            const uint32_t gp = u32_at(off + 8);
            const uint64_t end = uint64_t(off) + 12ull + uint64_t(gc) * 96ull + uint64_t(ex) + uint64_t(gp);
            return gc <= 200000u && end <= data.size();
          }
          if (off + 12 > data.size()) return false;
          const uint32_t nk = u32_at(off);
          if (nk > 7u && nk != 11u) return false;
          const uint32_t nlen = u32_at(off + 8);
          if (nlen > 256u || off + 12 + nlen > data.size()) return false;
          for (uint32_t k = 0; k < nlen; ++k) {
            const uint8_t ch = data[off + 12 + k];
            if (ch != 0 && (ch < 32 || ch > 126)) return false;
          }
          return true;
        };
        size_t found_skip = 0;
        for (size_t skip = 0; skip <= 128 && r.p + skip <= data.size(); skip += 4) {
          if (looks_like_next(r.p + skip)) {
            found_skip = skip;
            break;
          }
        }
        r.skip(found_skip);
        break;
      }
      default:
        if (error) *error = "object kind " + std::to_string(uint32_t(o.kind)) + " at " + std::to_string(r.p);
        return false;
    }
    out.objects.push_back(std::move(o));
  }
  if (r.bad) {
    if (error) *error = "FBF ends inside its objects";
    return false;
  }
  out.geometries.clear();
  if (r.p + 12 <= data.size()) {
    const uint32_t gcount = r.u32();
    const uint32_t extra = r.u32();
    const uint32_t gpu = r.u32();
    const size_t gbase = r.p;
    const size_t extra_base = gbase + size_t(gcount) * 96;
    const size_t gpu_base = extra_base + size_t(extra);
    if (!r.bad && gcount <= 200000 && gpu_base <= data.size()) {
      out.geometries.reserve(gcount);
      for (uint32_t gi = 0; gi < gcount; ++gi) {
        Reader gr{data.subspan(gbase + size_t(gi) * 96, 96)};
        UiGeometry geo;
        geo.index = gi;
        gr.skip(16);  // 4 header words
        geo.bounds_min[0] = gr.f32();
        geo.bounds_min[1] = gr.f32();
        geo.bounds_min[2] = gr.f32();
        gr.f32();
        geo.bounds_max[0] = gr.f32();
        geo.bounds_max[1] = gr.f32();
        geo.bounds_max[2] = gr.f32();
        gr.f32();
        gr.skip(24);  // words 12..17
        const uint32_t fetch0 = gr.u32();
        const uint32_t fetch1 = gr.u32();
        geo.gpu_offset = fetch0 & ~3u;
        geo.gpu_fetch_word = fetch1;
        geo.extra_offset = gr.u32();
        auto close = [](float a, float b) { return std::fabs(a - b) < 1e-3f; };
        geo.is_unit_quad = close(geo.bounds_min[0], -50.0f) && close(geo.bounds_min[1], -50.0f) &&
                           close(geo.bounds_max[0], 50.0f) && close(geo.bounds_max[1], 50.0f);
        if (!geo.is_unit_quad && gpu > 0 && geo.gpu_offset < gpu && gpu_base + geo.gpu_offset + 12 <= data.size()) {
          // Derive vertex buffer span and vertex stride from `gpu_fetch_word`
          // (Xenos vertex fetch dword 1 carries size in dwords in bits 0..23;
          // upper byte or divisor matching selects the vertex stride without
          // hardcoding 36 bytes or capping at 48 vertices).
          const size_t max_gpu_avail = std::min<size_t>(size_t(gpu) - geo.gpu_offset, data.size() - (gpu_base + geo.gpu_offset));
          const uint32_t fetch_dwords = geo.gpu_fetch_word & 0xFFFFFFu;
          const size_t fetch_bytes = (fetch_dwords > 0 && size_t(fetch_dwords) * 4 <= max_gpu_avail)
                                         ? size_t(fetch_dwords) * 4
                                         : std::min<size_t>(max_gpu_avail, 65536u);
          auto try_stride = [&](uint32_t cand_stride, std::vector<std::array<float, 2>>& verts) -> bool {
            verts.clear();
            if (cand_stride < 12 || cand_stride > 128 || (cand_stride & 3u) != 0) return false;
            const uint32_t vmax = uint32_t(std::min<size_t>(fetch_bytes / cand_stride, 4096u));
            if (vmax == 0) return false;
            for (uint32_t vi = 0; vi < vmax; ++vi) {
              const size_t voff = gpu_base + geo.gpu_offset + size_t(vi) * cand_stride;
              if (voff + 12 > data.size()) break;
              Reader vr{data.subspan(voff, 12)};
              const float vx = vr.f32(), vy = vr.f32();
              if (!std::isfinite(vx) || !std::isfinite(vy)) break;
              if (vx < geo.bounds_min[0] - 2.0f || vx > geo.bounds_max[0] + 2.0f ||
                  vy < geo.bounds_min[1] - 2.0f || vy > geo.bounds_max[1] + 2.0f) {
                break;
              }
              verts.push_back({vx, vy});
            }
            return !verts.empty();
          };
          std::vector<uint32_t> candidates;
          const uint32_t hi_byte = (geo.gpu_fetch_word >> 24) & 0xFFu;
          if (hi_byte >= 12 && hi_byte <= 128 && (hi_byte & 3u) == 0) candidates.push_back(hi_byte);
          if (hi_byte >= 3 && hi_byte <= 32) candidates.push_back(hi_byte * 4u);
          for (uint32_t s : {36u, 32u, 28u, 24u, 20u, 16u, 12u}) {
            if (std::find(candidates.begin(), candidates.end(), s) == candidates.end()) candidates.push_back(s);
          }
          std::vector<std::array<float, 2>> best_verts;
          uint32_t best_stride = 0;
          bool best_exact_div = false;
          for (uint32_t s : candidates) {
            std::vector<std::array<float, 2>> verts;
            if (!try_stride(s, verts)) continue;
            const bool exact_div = (fetch_dwords > 0) && ((fetch_bytes % s) == 0) &&
                                   (verts.size() == fetch_bytes / s);
            if (exact_div && !best_exact_div) {
              best_verts = std::move(verts);
              best_stride = s;
              best_exact_div = true;
              break;
            }
            if (!best_exact_div && verts.size() > best_verts.size()) {
              best_verts = std::move(verts);
              best_stride = s;
            }
          }
          geo.vertex_stride = best_stride;
          geo.vertices = std::move(best_verts);
        }
        out.geometries.push_back(std::move(geo));
      }
    }
  }
  return true;
}

// A model laid flat in its own XZ plane and stood up on the canvas by its
// node's rotation about x or y (947_HUD's red zone, HalfRectangle: bounds
// x -50..50, y 0, z -50..0, turned -90 degrees about x) has no height in its
// stored XY bounds. Its canvas bounds are its scaled box turned by those
// two rotations, stored back unscaled so the node's x and y scales apply.
// Nodes with a real XY extent are left as stored.
static void stand_up_flat_bounds(UiNode& n) {
  const float rx = n.rotation[0], ry = n.rotation[1];
  if (std::fabs(rx) < 1e-3f && std::fabs(ry) < 1e-3f) return;
  const float ex = n.bounds_max[0] - n.bounds_min[0], ey = n.bounds_max[1] - n.bounds_min[1];
  const float ez = n.bounds_max[2] - n.bounds_min[2];
  if (!(ez > 1e-3f && (ex <= 1e-3f || ey <= 1e-3f))) return;
  const float s0 = std::fabs(n.scale[0]) > 1e-6f ? n.scale[0] : 1.0f;
  const float s1 = std::fabs(n.scale[1]) > 1e-6f ? n.scale[1] : 1.0f;
  const float s2 = std::fabs(n.scale[2]) > 1e-6f ? n.scale[2] : 1.0f;
  const float cx = std::cos(rx), sx = std::sin(rx), cy = std::cos(ry), sy = std::sin(ry);
  float lo[3] = {1e30f, 1e30f, 1e30f}, hi[3] = {-1e30f, -1e30f, -1e30f};
  for (int c = 0; c < 8; ++c) {
    const float x = ((c & 1) ? n.bounds_max[0] : n.bounds_min[0]) * s0;
    const float y = ((c & 2) ? n.bounds_max[1] : n.bounds_min[1]) * s1;
    const float z = ((c & 4) ? n.bounds_max[2] : n.bounds_min[2]) * s2;
    // About x, then about y.
    const float y1 = y * cx - z * sx, z1 = y * sx + z * cx;
    const float x2 = x * cy + z1 * sy, z2 = -x * sy + z1 * cy;
    const float p[3] = {x2, y1, z2};
    for (int k = 0; k < 3; ++k) lo[k] = std::min(lo[k], p[k]), hi[k] = std::max(hi[k], p[k]);
  }
  const float sc[3] = {s0, s1, s2};
  for (int k = 0; k < 3; ++k) {
    const float a = lo[k] / sc[k], b = hi[k] / sc[k];
    n.bounds_min[k] = std::min(a, b), n.bounds_max[k] = std::max(a, b);
  }
}

bool parse_ui_bsg(std::span<const uint8_t> data, UiScene& out, std::string* error) {
  Reader r{data};
  static const uint8_t kTag[8] = {'F', 'G', 'B', 'k', 'r', 'a', 'n', 'A'};
  if (data.size() < 48 || std::memcmp(data.data() + 8, kTag, 8) != 0) {
    if (error) *error = "not a BSG";
    return false;
  }
  r.p = 36;
  const uint32_t nodes = r.u32(), pool = r.u32(), node_bytes = r.u32();
  if (node_bytes != 96ull * nodes || 48ull + node_bytes > data.size()) {
    if (error) *error = "BSG node table does not fit";
    return false;
  }
  r.p = 48;
  out.nodes.assign(nodes, {});
  for (UiNode& n : out.nodes) {
    const uint32_t parent = r.u32();
    n.parent = parent == 0xFFFFFFFFu ? -1 : int(parent);
    n.object = r.u32();
    r.u32();
    for (auto& v : n.position) v = r.f32();
    for (auto& v : n.rotation) v = r.f32();
    for (auto& v : n.scale) v = r.f32();
    for (auto& v : n.pivot) v = r.f32();
    for (auto& v : n.bounds_min) v = r.f32();
    for (auto& v : n.bounds_max) v = r.f32();
    n.opacity = r.f32();
    r.u32();
    n.drawable = r.u32() != 0;
  }
  const uint32_t pool_bytes = r.u32();
  if (r.bad || pool_bytes != 5ull * pool) {
    if (error) *error = "BSG pool does not fit";
    return false;
  }
  out.pool.clear();
  for (uint32_t i = 0; i < pool && !r.bad; ++i) out.pool.push_back(r.u32()), r.u8();
  if (r.bad) {
    if (error) *error = "BSG ends inside its pool";
    return false;
  }
  // Link objects and resolve canvas transforms.
  std::unordered_map<uint32_t, int> index;
  for (size_t i = 0; i < out.objects.size(); ++i) index.emplace(out.objects[i].id, int(i));
  for (size_t i = 0; i < out.nodes.size(); ++i) {
    UiNode& n = out.nodes[i];
    stand_up_flat_bounds(n);
    if (auto it = index.find(n.object); it != index.end()) n.object_index = it->second;
  }
  resolve_ui_node_transforms(out);
  return true;
}

void resolve_ui_node_transforms(UiScene& out, bool apply_pivot) {
  for (size_t i = 0; i < out.nodes.size(); ++i) {
    UiNode& n = out.nodes[i];
    // Pivot-centered local transform: T(pos + pivot) * R_z(rot.z) * S(scale) * T(-pivot).
    // Applied only when `apply_pivot` is requested so BSG-calibrated scenes preserve exact BSG layout.
    float lx = n.position[0], ly = n.position[1], lz = n.position[2];
    if (apply_pivot) {
      const float px = n.pivot[0], py = n.pivot[1], pz = n.pivot[2];
      if (px != 0.0f || py != 0.0f || pz != 0.0f) {
        const float cz = std::cos(n.rotation[2]), sz = std::sin(n.rotation[2]);
        const float spx = px * n.scale[0], spy = py * n.scale[1];
        lx += px - (cz * spx - sz * spy);
        ly += py - (sz * spx + cz * spy);
        lz += pz * (1.0f - n.scale[2]);
      }
    }
    if (n.parent >= 0 && size_t(n.parent) < i) {
      const UiNode& p = out.nodes[size_t(n.parent)];
      const float c = std::cos(p.angle), s = std::sin(p.angle);
      const float ux = lx * p.sx, uy = ly * p.sy;
      n.x = p.x + c * ux - s * uy;
      n.y = p.y + s * ux + c * uy;
      n.z = p.z + lz * p.sz;
      n.angle = p.angle + n.rotation[2];
      n.sx = p.sx * n.scale[0], n.sy = p.sy * n.scale[1], n.sz = p.sz * n.scale[2];
      n.alpha = p.alpha * n.opacity;
    } else {
      n.x = lx, n.y = ly, n.z = lz, n.angle = n.rotation[2];
      n.sx = n.scale[0], n.sy = n.scale[1], n.sz = n.scale[2];
      n.alpha = n.opacity;
    }
  }
}

std::string ui_texture_member(const std::string& path, bool& horizon) {
  std::string p;
  for (char c : path) p += c == '/' ? '\\' : char(std::toupper(static_cast<unsigned char>(c)));
  for (const char* prefix : {"GAME:\\MEDIA\\UI\\TEXTURES\\", "MEDIA\\UI\\TEXTURES\\"})
    if (p.rfind(prefix, 0) == 0) {
      p = p.substr(std::strlen(prefix));
      break;
    }
  horizon = p.rfind("HORIZON\\", 0) == 0;
  if (horizon) p = p.substr(8);
  if (p.size() > 4 && p.compare(p.size() - 4, 4, ".TGA") == 0) p.resize(p.size() - 4);
  return p + ".xds";
}

void apply_ui_bgf_defaults(UiScene& out) {
  if (!out.has_bgf) return;
  std::unordered_map<uint32_t, size_t> obj_by_id;
  obj_by_id.reserve(out.objects.size());
  for (size_t i = 0; i < out.objects.size(); ++i) obj_by_id.emplace(out.objects[i].id, i);

  for (const auto& item : out.bgf.items) {
    if (item.value == 0) continue;
    // Camera projection properties (RE-05: orthographic, fov = 60 deg, clipnear = 10, clipfar = 5000).
    if (item.kind == 2) {
      if (auto it = obj_by_id.find(item.value); it != obj_by_id.end()) {
        UiObject& cam = out.objects[it->second];
        if (cam.kind == UiObjectKind::kCamera) {
          for (const auto& [tag, raw] : item.properties) {
            const uint32_t a = tag & 0x07FFFFFFu;
            if (a == ui_attr::kOrthographic) cam.camera_orthographic = ui_bgf_number(tag, raw) != 0.0f;
            else if (a == ui_attr::kFov) {
              const float fv = ui_bgf_number(tag, raw);
              if (fv > 1.0f && fv < 179.0f) cam.camera_fov_deg = fv;
            } else if (a == ui_attr::kClipNear) {
              const float cn = ui_bgf_number(tag, raw);
              if (cn > 0.0f) cam.camera_clip_near = cn;
            } else if (a == ui_attr::kClipFar) {
              const float cf = ui_bgf_number(tag, raw);
              if (cf > 0.0f) cam.camera_clip_far = cf;
            }
          }
        }
      }
      continue;
    }
    // Text default colour from companion BGF item.
    if (item.kind == 4) {
      if (auto it = obj_by_id.find(item.value); it != obj_by_id.end()) {
        UiObject& o = out.objects[it->second];
        if (o.kind == UiObjectKind::kText) {
          bool any = false;
          std::array<float, 4> col{1.0f, 1.0f, 1.0f, 1.0f};
          for (const auto& [tag, raw] : item.properties) {
            const uint32_t a = tag & 0x07FFFFFFu;
            if (a == ui_attr::kTextColorR) {
              col[0] = std::clamp(ui_bgf_number(tag, raw) / 255.0f, 0.0f, 1.0f);
              any = true;
            } else if (a == ui_attr::kTextColorG) {
              col[1] = std::clamp(ui_bgf_number(tag, raw) / 255.0f, 0.0f, 1.0f);
              any = true;
            } else if (a == ui_attr::kTextColorB) {
              col[2] = std::clamp(ui_bgf_number(tag, raw) / 255.0f, 0.0f, 1.0f);
              any = true;
            } else if (a == ui_attr::kTextColorA) {
              col[3] = std::clamp(ui_bgf_number(tag, raw) / 255.0f, 0.0f, 1.0f);
              any = true;
            }
          }
          if (any) {
            o.has_text_colour = true;
            o.text_colour = col;
          }
        }
      }
    }
  }
}

void apply_ui_bgf_node_transforms(UiScene& out) {
  if (!out.has_bgf) return;
  std::unordered_map<uint32_t, std::vector<size_t>> nodes_by_obj;
  nodes_by_obj.reserve(out.nodes.size());
  for (size_t i = 0; i < out.nodes.size(); ++i) nodes_by_obj[out.nodes[i].object].push_back(i);

  bool any_node_transform = false;
  for (const auto& item : out.bgf.items) {
    if (item.value == 0) continue;
    // RE-05 BGF node position & pivot overrides over stale BSG values (e.g. Sponsor_Back / Progress_Back).
    if (item.kind == 1 || item.kind == 4 || item.kind == 7) {
      auto nit = nodes_by_obj.find(item.value);
      if (nit == nodes_by_obj.end()) continue;
      bool has_pos_or_piv = false;
      for (const auto& [tag, raw] : item.properties) {
        const uint32_t a = tag & 0x07FFFFFFu;
        if (a == ui_attr::kPositionX || a == ui_attr::kPositionY || a == ui_attr::kPositionZ ||
            a == ui_attr::kPivotX || a == ui_attr::kPivotY || a == ui_attr::kPivotZ) {
          has_pos_or_piv = true;
          break;
        }
      }
      if (!has_pos_or_piv) continue;
      for (size_t nidx : nit->second) {
        UiNode& node = out.nodes[nidx];
        for (const auto& [tag, raw] : item.properties) {
          const uint32_t a = tag & 0x07FFFFFFu;
          const float v = ui_bgf_number(tag, raw);
          if (!std::isfinite(v)) continue;
          if (a == ui_attr::kPositionX) node.position[0] = v, node.has_bgf_transform = true, any_node_transform = true;
          else if (a == ui_attr::kPositionY) node.position[1] = v, node.has_bgf_transform = true, any_node_transform = true;
          else if (a == ui_attr::kPositionZ) node.position[2] = v, node.has_bgf_transform = true, any_node_transform = true;
          else if (a == ui_attr::kPivotX) node.pivot[0] = v, node.has_bgf_transform = true, any_node_transform = true;
          else if (a == ui_attr::kPivotY) node.pivot[1] = v, node.has_bgf_transform = true, any_node_transform = true;
          else if (a == ui_attr::kPivotZ) node.pivot[2] = v, node.has_bgf_transform = true, any_node_transform = true;
        }
      }
    }
  }
  if (any_node_transform) resolve_ui_node_transforms(out, /*apply_pivot=*/true);
}

UiCameraProjection ui_scene_camera_projection(const UiScene& scene) {
  UiCameraProjection p;
  for (const auto& o : scene.objects) {
    if (o.kind != UiObjectKind::kCamera) continue;
    p.orthographic = o.camera_orthographic;
    p.fov_deg = o.camera_fov_deg > 1.0f ? o.camera_fov_deg : 60.0f;
    p.clip_near = o.camera_clip_near > 0.0f ? o.camera_clip_near : 10.0f;
    p.clip_far = o.camera_clip_far > p.clip_near ? o.camera_clip_far : 5000.0f;
    const float cz = std::fabs(o.camera_matrix[14]) > 1e-3f ? std::fabs(o.camera_matrix[14])
                     : (std::fabs(o.camera_matrix[11]) > 1e-3f ? std::fabs(o.camera_matrix[11]) : 600.0f);
    p.camera_z = cz;
    break;
  }
  return p;
}

UiBgfSlideEval evaluate_bgf_slide_time(const UiBgfSlide& slide, float raw_elapsed_ms) {
  UiBgfSlideEval out;
  const float t0 = float(slide.start_ms);
  const float t1 = float(slide.end_ms);
  const float dur = t1 - t0;
  const float raw = std::max(0.0f, raw_elapsed_ms);
  const uint8_t loops = slide.loop_count();
  const bool pp = slide.ping_pong();
  if (dur <= 0.0f) {
    out.eval_ms = t0;
    out.halted = (loops > 0u);
    out.completed = (loops > 0u) && !pp;
    out.should_play_through = out.completed && slide.play_through();
    return out;
  }
  if (loops == 0u) {
    // Infinite repeat; ping_pong reverses odd cycles.
    const int cycle = int(std::floor(raw / dur));
    const float rem = std::clamp(raw - float(cycle) * dur, 0.0f, dur);
    out.eval_ms = (pp && (cycle & 1) != 0) ? (t0 + (dur - rem)) : (t0 + rem);
    out.halted = false;
    out.completed = false;
    out.should_play_through = false;
    return out;
  }
  const float total = float(loops) * dur;
  if (raw < total) {
    const int cycle = int(std::floor(raw / dur));
    const float rem = std::clamp(raw - float(cycle) * dur, 0.0f, dur);
    out.eval_ms = (pp && (cycle & 1) != 0) ? (t0 + (dur - rem)) : (t0 + rem);
    out.halted = false;
    out.completed = false;
    out.should_play_through = false;
    return out;
  }
  // Reached finite repeat limit `loop_count * duration`.
  out.halted = true;
  if (pp) {
    // Odd loop_count (e.g. flags = 9 -> loop_count=1, ping_pong=1) ends at dur (odd cycle 1: dur - 0 = dur),
    // holds at end frame, and suppresses completion / play-through.
    // Even loop_count (e.g. loop_count=2, ping_pong=1) completes a forward + reverse pass and holds at start_ms.
    out.eval_ms = ((loops & 1u) != 0u) ? t1 : t0;
    out.completed = false;
    out.should_play_through = false;
  } else {
    out.eval_ms = t1;
    out.completed = true;
    out.should_play_through = slide.play_through();
  }
  return out;
}

bool load_ui_scene(Archive& ui_zip, const std::string& name, UiScene& out, std::string* error) {
  const std::string base = "Scenes/ui4/" + name;
  auto fbf = ui_zip.read(base + ".fbf");
  auto bsg = ui_zip.read(base + ".bsg");
  if (!fbf.ok() || !bsg.ok()) {
    if (error) *error = "missing " + base + (fbf.ok() ? ".bsg" : ".fbf");
    return false;
  }
  if (!parse_ui_fbf(fbf.data, out, error) || !parse_ui_bsg(bsg.data, out, error)) return false;
  auto bgf = ui_zip.read(base + ".bgf");
  out.has_bgf = bgf.ok() && parse_ui_bgf(bgf.data, out.bgf, nullptr);
  apply_ui_bgf_defaults(out);
  return true;
}

namespace {
struct BgfCounts {
  uint32_t curves = 0, action_owners = 0, slides = 0;
};
bool parse_bgf_timeline(std::span<const uint8_t> data, size_t cursor, const BgfCounts& n, UiBgfDocument& out);
}  // namespace

bool parse_ui_bgf(std::span<const uint8_t> data, UiBgfDocument& out, std::string* error) {
  out = UiBgfDocument{};
  static constexpr char kMarker[8] = {'A', 'n', 'a', 'r', 'k', 'B', 'G', 'F'};
  if (data.size() < 0x8C || std::memcmp(data.data() + 6, kMarker, 8) != 0) {
    if (error) *error = "not an AnarkBGF document";
    return false;
  }
  auto u32_at = [&](size_t off) -> uint32_t {
    if (off + 4 > data.size()) return 0;
    return uint32_t(data[off]) << 24 | uint32_t(data[off + 1]) << 16 | uint32_t(data[off + 2]) << 8 | data[off + 3];
  };
  auto u16_at = [&](size_t off) -> uint16_t {
    if (off + 2 > data.size()) return 0;
    return uint16_t(uint16_t(data[off]) << 8 | data[off + 1]);
  };
  auto f32_at = [&](size_t off) -> float {
    const uint32_t v = u32_at(off);
    float f = 0.0f;
    std::memcpy(&f, &v, 4);
    return f;
  };

  out.element_count = u32_at(0x24);
  out.wrapper_count = u32_at(0x28);
  out.property_count = u32_at(0x2C);
  const uint32_t relation_count = u32_at(0x30);
  const uint32_t identity_count = u32_at(0x3C);
  BgfCounts header_counts;
  header_counts.curves = u32_at(0x44);
  header_counts.action_owners = u32_at(0x4C);
  header_counts.slides = u32_at(0x5C);

  // 1. Identity string pool at 0x88.
  const uint32_t id_declared = u32_at(0x88);
  const size_t id_end = size_t(0x8C) + size_t(id_declared);
  if (id_end > data.size()) {
    if (error) *error = "BGF identity section exceeds file";
    return false;
  }
  size_t cursor = 0x8C;
  out.identities.reserve(identity_count);
  for (uint32_t i = 0; i < identity_count; ++i) {
    if (cursor + 4 > id_end) {
      if (error) *error = "BGF identity string truncated";
      return false;
    }
    const uint32_t len = u32_at(cursor);
    cursor += 4;
    if (cursor + len > id_end) {
      if (error) *error = "BGF identity string body exceeds section";
      return false;
    }
    // Strip trailing NULs if present.
    size_t trim = len;
    while (trim > 0 && data[cursor + trim - 1] == 0) --trim;
    out.identities.emplace_back(reinterpret_cast<const char*>(data.data() + cursor), trim);
    cursor += len;
  }
  cursor = id_end;

  // 2. Item section.
  if (cursor + 4 > data.size()) {
    if (error) *error = "BGF missing item section";
    return false;
  }
  const uint32_t item_declared = u32_at(cursor);
  cursor += 4;
  const size_t item_end = cursor + size_t(item_declared);
  if (item_end > data.size()) {
    if (error) *error = "BGF item section exceeds file";
    return false;
  }
  const uint32_t total_items = out.element_count + out.wrapper_count;
  out.items.reserve(total_items);
  for (uint32_t i = 0; i < total_items; ++i) {
    if (cursor + 14 > item_end) {
      if (error) *error = "BGF item header truncated";
      return false;
    }
    UiBgfItem item;
    item.name_hash = u32_at(cursor);
    item.parent_hash = u32_at(cursor + 4);
    item.value = u32_at(cursor + 8);
    item.kind = data[cursor + 12];
    item.flags = data[cursor + 13];
    item.is_wrapper = (item.flags & 0x04) != 0;
    cursor += 14;
    if (item.is_wrapper) cursor += 5;
    if (cursor + 4 > item_end) {
      if (error) *error = "BGF item property count truncated";
      return false;
    }
    const uint32_t pcount = u32_at(cursor);
    cursor += 4;
    if (pcount > 1024 || cursor + size_t(pcount) * 8 > item_end) {
      if (error) *error = "BGF item properties exceed section";
      return false;
    }
    item.properties.reserve(pcount);
    for (uint32_t p = 0; p < pcount; ++p) {
      item.properties.emplace_back(u32_at(cursor), u32_at(cursor + 4));
      cursor += 8;
    }
    // Extract contracts from kind == 8 items using the real BGF property attribute hashes:
    //   0xACA9EC63 -> contract type (e.g. "SUPER_STACKER", "PAUSE_MENU_BUTTON")
    //   0x083BF5F8 -> initial state (e.g. "SHOWN", "HIDDEN")
    //   0xA73F25FB / 0xADE4DC33 -> data/node bindings
    //   0xAE4CB58A -> wrapper tag ("contract" / "UIContract")
    if (item.kind == 8) {
      constexpr uint32_t kAttrContractType = 0xACA9EC63u;
      constexpr uint32_t kAttrInitialState = 0x083BF5F8u;
      constexpr uint32_t kAttrBindingA = 0xA73F25FBu;
      constexpr uint32_t kAttrBindingB = 0xADE4DC33u;
      constexpr uint32_t kAttrContractTag = 0xAE4CB58Au;
      UiContract c;
      c.item_index = int(i);
      c.owner_hash = item.parent_hash;
      auto push_unique = [](std::vector<std::string>& dst, const std::string& val) {
        if (!val.empty() && std::find(dst.begin(), dst.end(), val) == dst.end()) dst.push_back(val);
      };
      for (const auto& [attr, val] : item.properties) {
        if (val >= out.identities.size()) continue;
        const std::string& s = out.identities[val];
        if (s.empty()) continue;
        if (attr == kAttrContractType) {
          c.type = s;
        } else if (attr == kAttrInitialState) {
          c.initial_state = s;
        } else if (attr == kAttrBindingA || attr == kAttrBindingB) {
          if (s != "UIContract" && s != "contract") push_unique(c.bindings, s);
        }
      }
      for (const auto& [attr, val] : item.properties) {
        if (attr == kAttrContractType || attr == kAttrInitialState || attr == kAttrBindingA ||
            attr == kAttrBindingB || attr == kAttrContractTag)
          continue;
        if (val >= out.identities.size()) continue;
        const std::string& s = out.identities[val];
        if (s.empty() || s == "UIContract" || s == "contract") continue;
        if (s.find('.') != std::string::npos) {
          push_unique(c.bindings, s);
        } else if (c.type.empty() && s != "SHOWN" && s != "HIDDEN") {
          c.type = s;
        } else {
          push_unique(c.events, s);
        }
      }
      if (!c.type.empty()) out.contracts.push_back(std::move(c));
    }
    out.items.push_back(std::move(item));
  }
  cursor = item_end;

  // 3. Relations section.
  if (cursor + 4 <= data.size()) {
    const uint32_t rel_declared = u32_at(cursor);
    cursor += 4;
    const size_t rel_end = cursor + size_t(rel_declared);
    if (rel_end <= data.size()) {
      out.relations.reserve(relation_count);
      for (uint32_t i = 0; i < relation_count && cursor + 8 <= rel_end; ++i) {
        UiBgfRelation rel;
        rel.parent = u32_at(cursor);
        const uint32_t cc = u32_at(cursor + 4);
        cursor += 8;
        if (cursor + size_t(cc) * 4 > rel_end) break;
        rel.children.reserve(cc);
        for (uint32_t k = 0; k < cc; ++k) {
          rel.children.push_back(u32_at(cursor));
          cursor += 4;
        }
        out.relations.push_back(std::move(rel));
      }
      cursor = rel_end;
    }
  }

  // 4..7. The timeline: curves, actions, companion table, slides. Preserve
  // valid timeline sections and filter out individual invalid track references
  // instead of wiping the entire timeline on a single track mismatch.
  out.has_timeline = parse_bgf_timeline(data, cursor, header_counts, out);
  if (!out.has_timeline && out.curves.empty() && out.actions.empty() && out.slides.empty()) {
    out.curves.clear();
    out.actions.clear();
    out.slides.clear();
  }
  return true;
}

namespace {
bool parse_bgf_timeline(std::span<const uint8_t> data, size_t cursor, const BgfCounts& n, UiBgfDocument& out) {
  Reader r{data, cursor};
  auto section = [&](size_t& end) {
    const uint32_t declared = r.u32();
    end = r.p + declared;
    return !r.bad && end <= data.size();
  };
  auto ftime = [](uint32_t v) { return float(v); };  // times are stored as integer milliseconds
  // Curves: item, attribute, two flag bytes, a key count, then keys of
  // (time ms int, value, c1 time int, c1 value, c2 time int, c2 value).
  size_t end = 0;
  if (!section(end)) return false;
  out.curves.reserve(n.curves);
  for (uint32_t i = 0; i < n.curves; ++i) {
    UiBgfCurve c;
    c.item = r.u32();
    c.attr = r.u32() & 0x07FFFFFFu;
    c.flag = r.u8() == 1;
    c.dynamic = r.u8() == 1;
    const uint16_t keys = uint16_t(r.u8() << 8 | r.u8());
    if (r.bad || r.p + size_t(keys) * 24 > end) return false;
    c.keys.reserve(keys);
    for (uint16_t k = 0; k < keys; ++k) {
      UiBgfCurveKey key;
      key.time_ms = ftime(r.u32());
      key.value = r.f32();
      key.c1_time = ftime(r.u32());
      key.c1_value = r.f32();
      key.c2_time = ftime(r.u32());
      key.c2_value = r.f32();
      c.keys.push_back(key);
    }
    out.curves.push_back(std::move(c));
  }
  if (r.bad || r.p != end) return false;
  // Actions: per owner item, events of (name hash, count) and their actions of
  // (source, target, handler, argument tag, argument).
  if (!section(end)) return false;
  for (uint32_t i = 0; i < n.action_owners; ++i) {
    const uint32_t owner = r.u32();
    const uint32_t events = r.u32();
    for (uint32_t e = 0; e < events && !r.bad; ++e) {
      const uint32_t event = r.u32();
      const uint32_t count = r.u32();
      if (r.bad || r.p + size_t(count) * 20 > end) return false;
      for (uint32_t a = 0; a < count; ++a) {
        UiBgfAction act;
        act.owner = owner;
        act.event = event;
        act.source = r.u32();
        act.target = r.u32();
        act.handler = r.u32();
        act.arg_tag = r.u32();
        act.arg = r.u32();
        out.actions.push_back(act);
      }
    }
  }
  if (r.bad || r.p != end) return false;
  // Companion table between actions and slides: skip cleanly to its end.
  if (!section(end)) return false;
  r.p = end;
  // Slides: a 16-byte name, the component's item, the flag byte, start and end
  // ms, then per element (item, active byte, values of (tag, value),
  // references of (kind byte: 0 curve, else action; enabled byte; u16 index)).
  if (!section(end)) return false;
  out.slides.reserve(n.slides);
  for (uint32_t i = 0; i < n.slides; ++i) {
    UiBgfSlide s;
    if (!r.need(16)) return false;
    const char* name = reinterpret_cast<const char*>(data.data() + r.p);
    s.name.assign(name, strnlen(name, 16));
    r.p += 16;
    s.component = r.u32();
    s.flags = r.u8();
    s.start_ms = r.u32();
    s.end_ms = r.u32();
    const uint32_t tracks = r.u32();
    if (r.bad || tracks > 65536) return false;
    s.tracks.reserve(tracks);
    for (uint32_t t = 0; t < tracks; ++t) {
      UiBgfSlideTrack tr;
      tr.item = r.u32();
      tr.active = r.u8() != 0;
      const uint32_t values = r.u32();
      if (r.bad || r.p + size_t(values) * 8 > end) return false;
      tr.values.reserve(values);
      for (uint32_t v = 0; v < values; ++v) {
        const uint32_t tag = r.u32();
        tr.values.push_back({tag & 0x07FFFFFFu, uint8_t(tag >> 27), r.u32()});
      }
      const uint32_t refs = r.u32();
      if (r.bad || r.p + size_t(refs) * 4 > end) return false;
      tr.refs.reserve(refs);
      for (uint32_t k = 0; k < refs; ++k) {
        UiBgfSlideRef ref;
        ref.action = r.u8() != 0;
        ref.enabled = r.u8() != 0;
        ref.index = uint16_t((r.u8() << 8 | r.u8()) & 0x3FFF);
        if (ref.index < (ref.action ? out.actions.size() : out.curves.size())) {
          tr.refs.push_back(ref);
        }
      }
      s.tracks.push_back(std::move(tr));
    }
    out.slides.push_back(std::move(s));
  }
  if (r.bad || r.p > end) return false;
  return true;
}
}  // namespace

float UiBgfValue::f() const {
  float v = 0;
  std::memcpy(&v, &raw, 4);
  return v;
}

float UiBgfValue::number() const { return ui_bgf_number(uint32_t(type) << 27, raw); }

float ui_bgf_number(uint32_t tag, uint32_t raw) {
  if (((tag >> 27) & 7u) == 1u) return float(int32_t(raw));
  float v = 0;
  std::memcpy(&v, &raw, 4);
  return v;
}

std::vector<int> UiBgfDocument::slides_of(uint32_t component) const {
  std::vector<int> out;
  for (size_t i = 0; i < slides.size(); ++i)
    if (slides[i].component == component) out.push_back(int(i));
  return out;
}

int UiBgfDocument::find_slide(uint32_t component, std::string_view name) const {
  for (size_t i = 0; i < slides.size(); ++i)
    if (slides[i].component == component && slides[i].name == name) return int(i);
  return -1;
}

int UiBgfDocument::item_of_object(uint32_t object) const {
  for (size_t i = 0; i < items.size(); ++i)
    if (items[i].kind >= 1 && items[i].kind <= 7 && items[i].value == object) return int(i);
  return -1;
}

float evaluate_bgf_curve(const UiBgfCurve& c, float t) {
  const auto& k = c.keys;
  if (k.empty()) return 0.0f;
  if (k.size() < 2) return k[0].value;
  size_t i = 0;
  while (i < k.size() && !(k[i].time_ms > t)) ++i;
  if (i == 0) return k[0].value;
  if (i == k.size()) return k.back().value;
  const UiBgfCurveKey& a = k[i - 1];
  const UiBgfCurveKey& b = k[i];
  const float dt = b.time_ms - a.time_ms;
  if (dt <= 0.0f) return b.value;
  float s = (t - a.time_ms) / dt;
  // When cubic Bezier time control points are authored, solve T(s) = t via
  // bracketed Newton-Raphson instead of linearizing time.
  if (a.c1_time != 0.0f || a.c2_time != 0.0f) {
    const float t0 = a.time_ms;
    const float t1 = b.time_ms;
    const float tc1 = std::clamp(a.c1_time, t0, t1);
    const float tc2 = std::clamp(a.c2_time, t0, t1);
    float lo = 0.0f, hi = 1.0f;
    s = std::clamp(s, 0.0f, 1.0f);
    for (int iter = 0; iter < 12; ++iter) {
      const float u = 1.0f - s;
      const float ts = u * u * u * t0 + 3.0f * u * u * s * tc1 + 3.0f * u * s * s * tc2 + s * s * s * t1;
      const float f = ts - t;
      if (std::fabs(f) <= 1e-4f * dt || (hi - lo) <= 1e-6f) break;
      if (f < 0.0f) {
        lo = s;
      } else {
        hi = s;
      }
      const float df = 3.0f * u * u * (tc1 - t0) + 6.0f * u * s * (tc2 - tc1) + 3.0f * s * s * (t1 - tc2);
      const float cand = (std::fabs(df) > 1e-7f) ? (s - f / df) : -1.0f;
      if (cand > lo && cand < hi) {
        s = cand;
      } else {
        s = 0.5f * (lo + hi);
      }
    }
  }
  const float u = 1.0f - s;
  return u * u * u * a.value + 3.0f * a.c1_value * s * u * u + 3.0f * a.c2_value * s * s * u + s * s * s * b.value;
}

void restart_bgf_curve(UiBgfCurve& c, float start) {
  if (c.keys.empty()) return;
  UiBgfCurveKey& a = c.keys[0];
  if (c.keys.size() < 2) {
    a.value = start;
    return;
  }
  const float v1 = c.keys[1].value;
  const float third = (v1 - a.value) * (1.0f / 3.0f);
  float k1 = 0.0f, k2 = 0.0f;
  if (third != 0.0f) {
    k2 = (v1 - a.c2_value) / third;
    k1 = (a.c1_value - a.value) / third;
  }
  const float nt = (v1 - start) * (1.0f / 3.0f);
  a.c1_value = nt * k1 + start;
  a.c2_value = v1 - nt * k2;
  a.value = start;
}

std::vector<float> reflow_stacker(float origin, float step, int count) {
  std::vector<float> out;
  if (count <= 0) return out;
  out.reserve(size_t(count));
  for (int i = 0; i < count; ++i) out.push_back(origin + float(i) * step);
  return out;
}

namespace {
std::string to_lower_ascii(std::string_view s) {
  std::string out;
  out.reserve(s.size());
  for (char c : s) out.push_back(char(std::tolower(static_cast<unsigned char>(c))));
  return out;
}

std::string to_upper_ascii(std::string_view s) {
  std::string out;
  out.reserve(s.size());
  for (char c : s) out.push_back(char(std::toupper(static_cast<unsigned char>(c))));
  return out;
}

void append_utf8_codepoint(std::string& out, uint32_t cp) {
  if (cp == 0 || cp > 0x10FFFFu) return;
  if (cp <= 0x7Fu) {
    out.push_back(char(cp));
  } else if (cp <= 0x7FFu) {
    out.push_back(char(0xC0u | (cp >> 6)));
    out.push_back(char(0x80u | (cp & 0x3Fu)));
  } else if (cp <= 0xFFFFu) {
    out.push_back(char(0xE0u | (cp >> 12)));
    out.push_back(char(0x80u | ((cp >> 6) & 0x3Fu)));
    out.push_back(char(0x80u | (cp & 0x3Fu)));
  } else {
    out.push_back(char(0xF0u | (cp >> 18)));
    out.push_back(char(0x80u | ((cp >> 12) & 0x3Fu)));
    out.push_back(char(0x80u | ((cp >> 6) & 0x3Fu)));
    out.push_back(char(0x80u | (cp & 0x3Fu)));
  }
}

std::string decode_xml_entities(std::string_view s) {
  if (s.find('&') == std::string_view::npos) return std::string(s);
  std::string out;
  out.reserve(s.size());
  for (size_t i = 0; i < s.size();) {
    if (s[i] != '&') {
      out.push_back(s[i++]);
      continue;
    }
    const size_t semi = s.find(';', i + 1);
    if (semi == std::string_view::npos || semi - i > 12) {
      out.push_back(s[i++]);
      continue;
    }
    const std::string_view ent = s.substr(i + 1, semi - i - 1);
    if (ent == "amp") {
      out.push_back('&');
      i = semi + 1;
    } else if (ent == "lt") {
      out.push_back('<');
      i = semi + 1;
    } else if (ent == "gt") {
      out.push_back('>');
      i = semi + 1;
    } else if (ent == "quot") {
      out.push_back('"');
      i = semi + 1;
    } else if (ent == "apos") {
      out.push_back('\'');
      i = semi + 1;
    } else if (ent.size() >= 2 && ent[0] == '#') {
      uint32_t cp = 0;
      bool ok = false;
      if (ent.size() >= 3 && (ent[1] == 'x' || ent[1] == 'X')) {
        ok = true;
        for (size_t k = 2; k < ent.size(); ++k) {
          const char ch = ent[k];
          uint32_t d = 0;
          if (ch >= '0' && ch <= '9') d = uint32_t(ch - '0');
          else if (ch >= 'a' && ch <= 'f') d = uint32_t(10 + ch - 'a');
          else if (ch >= 'A' && ch <= 'F') d = uint32_t(10 + ch - 'A');
          else {
            ok = false;
            break;
          }
          cp = (cp << 4) | d;
          if (cp > 0x10FFFFu) {
            ok = false;
            break;
          }
        }
      } else {
        ok = true;
        for (size_t k = 1; k < ent.size(); ++k) {
          const char ch = ent[k];
          if (ch < '0' || ch > '9') {
            ok = false;
            break;
          }
          cp = cp * 10u + uint32_t(ch - '0');
          if (cp > 0x10FFFFu) {
            ok = false;
            break;
          }
        }
      }
      if (ok && cp > 0) {
        append_utf8_codepoint(out, cp);
        i = semi + 1;
      } else {
        out.push_back(s[i++]);
      }
    } else {
      out.push_back(s[i++]);
    }
  }
  return out;
}

// Removes XML comments (`<!-- ... -->`) and unwraps CDATA sections while
// preserving markup outside comments/CDATA.
std::string sanitize_xml_for_tags(std::string_view xml) {
  std::string out;
  out.reserve(xml.size());
  size_t pos = 0;
  while (pos < xml.size()) {
    const size_t lt = xml.find('<', pos);
    if (lt == std::string_view::npos) {
      out.append(xml.substr(pos));
      break;
    }
    out.append(xml.substr(pos, lt - pos));
    if (xml.compare(lt, 4, "<!--") == 0) {
      const size_t cend = xml.find("-->", lt + 4);
      if (cend == std::string_view::npos) break;
      pos = cend + 3;
      continue;
    }
    if (xml.compare(lt, 9, "<![CDATA[") == 0) {
      const size_t cend = xml.find("]]>", lt + 9);
      if (cend == std::string_view::npos) break;
      // Drop CDATA markup wrapper (CDATA content is character data, not tags).
      pos = cend + 3;
      continue;
    }
    out.push_back('<');
    pos = lt + 1;
  }
  return out;
}

bool extract_xml_attr(std::string_view tag, std::string_view attr_name, std::string& out) {
  size_t pos = 0;
  while ((pos = tag.find(attr_name, pos)) != std::string_view::npos) {
    if (pos > 0 && std::isalnum(static_cast<unsigned char>(tag[pos - 1]))) {
      pos += attr_name.size();
      continue;
    }
    size_t i = pos + attr_name.size();
    while (i < tag.size() && (tag[i] == ' ' || tag[i] == '\t')) ++i;
    if (i >= tag.size() || tag[i] != '=') {
      pos = i;
      continue;
    }
    ++i;
    while (i < tag.size() && (tag[i] == ' ' || tag[i] == '\t')) ++i;
    if (i >= tag.size() || (tag[i] != '"' && tag[i] != '\'')) return false;
    const char q = tag[i++];
    const size_t end = tag.find(q, i);
    if (end == std::string_view::npos) return false;
    out = decode_xml_entities(tag.substr(i, end - i));
    return true;
  }
  return false;
}
}  // namespace

bool parse_fontmap_xml(std::string_view raw_xml, UiFontMap& out) {
  out.mappings.clear();
  const std::string clean = sanitize_xml_for_tags(raw_xml);
  const std::string_view xml = clean;
  size_t pos = 0;
  while ((pos = xml.find("<mapping", pos)) != std::string_view::npos) {
    const size_t end = xml.find('>', pos);
    if (end == std::string_view::npos) break;
    const std::string_view tag = xml.substr(pos, end - pos + 1);
    std::string fontname, target;
    if (extract_xml_attr(tag, "fontname", fontname) && extract_xml_attr(tag, "target", target)) {
      out.mappings[to_lower_ascii(fontname)] = to_upper_ascii(target);
    }
    pos = end + 1;
  }
  return !out.mappings.empty();
}

std::string UiFontMap::resolve(std::string_view font_name) const {
  if (font_name.empty()) return "B";
  // Strip any weight/style suffix after the first space (e.g. "d bold" -> "d",
  // "b_swiss_721_medium medium" -> "b_swiss_721_medium"), per FORMAT-UISCENES.
  const size_t sp = font_name.find(' ');
  const std::string base = to_lower_ascii(sp == std::string_view::npos ? font_name : font_name.substr(0, sp));
  const std::string full = to_lower_ascii(font_name);
  if (auto it = mappings.find(base); it != mappings.end()) return it->second;
  if (auto it = mappings.find(full); it != mappings.end()) return it->second;
  // Direct Horizon_* / target names.
  if (base == "a" || base == "horizon_a" || base == "horizon_c") return "A";
  if (base == "b" || base == "horizon_b") return "B";
  if (base == "c") return "C";
  if (base == "d" || base == "horizon_d" || base == "dbold") return "D";
  if (base == "e" || base == "horizon_e") return "E";
  if (base == "sym" || base == "horizon_sym") return "SYM";
  if (base == "arial") return "DG1";
  for (int i = 1; i <= 5; ++i) {
    const std::string dg = "dg" + std::to_string(i);
    if (base == dg || base == "horizon_" + dg || base.rfind(dg + "_", 0) == 0) return "DG" + std::to_string(i);
  }
  // Leading letter before '_' (e.g. "b_swiss_721_medium", "a_helvetica53-extended", "d_swiss_721_roman_condensed").
  if (base.size() >= 2 && base[1] == '_') {
    switch (base[0]) {
      case 'a': return "A";
      case 'b': return "B";
      case 'c': return "C";
      case 'd': return "D";
      case 'e': return "E";
      default: break;
    }
  }
  return "B";
}

bool parse_loading_defs_xml(std::string_view xml, std::vector<UiLoadingTip>& out) {
  out.clear();
  std::string cur_group = "freeroam";
  int cur_count = 1;
  bool cur_sequential = false;
  size_t pos = 0;
  while (pos < xml.size()) {
    const size_t lt = xml.find('<', pos);
    if (lt == std::string_view::npos) break;
    if (xml.compare(lt, 4, "<!--") == 0) {
      const size_t cend = xml.find("-->", lt + 4);
      if (cend == std::string_view::npos) break;
      pos = cend + 3;
      continue;
    }
    if (xml.compare(lt, 9, "<![CDATA[") == 0) {
      const size_t cend = xml.find("]]>", lt + 9);
      if (cend == std::string_view::npos) break;
      pos = cend + 3;
      continue;
    }
    const size_t gt = xml.find('>', lt + 1);
    if (gt == std::string_view::npos) break;
    const std::string_view tag = xml.substr(lt, gt - lt + 1);
    if (tag.rfind("<LoadingGroup", 0) == 0) {
      std::string nm;
      if (extract_xml_attr(tag, "name", nm) && !nm.empty()) cur_group = to_lower_ascii(nm);
      std::string count_s, order_s;
      cur_count = extract_xml_attr(tag, "tipcount", count_s) ? std::max(1, std::atoi(count_s.c_str())) : 1;
      cur_sequential = extract_xml_attr(tag, "order", order_s) && to_lower_ascii(order_s) == "sequential";
    } else if (tag.rfind("<Tip", 0) == 0 && (tag.size() == 4 || tag[4] == ' ' || tag[4] == '\t')) {
      UiLoadingTip tip;
      tip.group = cur_group;
      tip.group_tip_count = cur_count;
      tip.group_sequential = cur_sequential;
      extract_xml_attr(tag, "title", tip.title_key);
      extract_xml_attr(tag, "message", tip.message_key);
      std::string lay_s, dt_s;
      if (extract_xml_attr(tag, "layout", lay_s)) tip.layout = std::atoi(lay_s.c_str());
      if (extract_xml_attr(tag, "displaytime", dt_s)) tip.display_time = std::max(2.0f, float(std::atof(dt_s.c_str())));
      if (!tip.title_key.empty() || !tip.message_key.empty()) out.push_back(std::move(tip));
    }
    pos = gt + 1;
  }
  return !out.empty();
}

}  // namespace fh1
