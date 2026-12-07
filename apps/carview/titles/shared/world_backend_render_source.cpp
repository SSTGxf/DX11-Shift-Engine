#include "titles/shared/world_backend_render_source.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <unordered_map>
#include <vector>

#include "render/texture_swizzle.h"
#include "render/world_lights.h"
#include "runtime/asset_audit.h"
#include "shift/core/string_utils.h"

namespace carview {
namespace {

struct SlotKey {
  uint32_t id = 0;
  std::string hint;
  bool srgb = true;
  bool operator==(const SlotKey& o) const { return id == o.id && srgb == o.srgb && hint == o.hint; }
};

struct SlotKeyHash {
  size_t operator()(const SlotKey& k) const {
    size_t h = std::hash<uint32_t>{}(k.id);
    h ^= (std::hash<std::string>{}(k.hint) + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2));
    h ^= k.srgb ? 0x517cc1b7ull : 0u;
    return h;
  }
};

cars::bake::Texture convert_world_texture_to_bake(const ft360::WorldTexture& wtex, const std::string& name, bool srgb) {
  cars::bake::Texture bt;
  bt.name = name;
  bt.format = cars::bake::TextureFormat(uint32_t(wtex.blocks.format));
  bt.swizzle = wtex.blocks.swizzle;
  bt.srgb = srgb;
  bt.levels.reserve(wtex.blocks.levels.size());
  for (const auto& lvl : wtex.blocks.levels) {
    bt.levels.push_back({lvl.width, lvl.height, lvl.blocks});
  }
  return bt;
}

std::mutex& world_texture_record_mutex() {
  static std::mutex mu;
  return mu;
}

std::unordered_map<SlotKey, uint32_t, SlotKeyHash>& world_texture_record_map() {
  static std::unordered_map<SlotKey, uint32_t, SlotKeyHash> global_records;
  return global_records;
}

uint32_t find_world_texture_record(const SlotKey& key) {
  std::lock_guard<std::mutex> lock(world_texture_record_mutex());
  const auto& map = world_texture_record_map();
  if (auto it = map.find(key); it != map.end()) return it->second;
  return kNoWorldTexture;
}

uint32_t stable_world_texture_record(const SlotKey& key) {
  static uint32_t next_rec = 1u;
  std::lock_guard<std::mutex> lock(world_texture_record_mutex());
  auto& map = world_texture_record_map();
  if (auto it = map.find(key); it != map.end()) return it->second;
  const uint32_t rec = next_rec++;
  map.emplace(key, rec);
  return rec;
}

class WorldTextureCollector {
 public:
  WorldTextureCollector(const world::IWorldBackend& backend, WorldTriangles& out, size_t& out_used,
                        const Showroom* resident_check)
      : backend_(backend), out_(out), out_used_(out_used), resident_check_(resident_check) {}

  uint32_t resolve(uint32_t id, const std::string& hint, bool srgb, bool is_cutout_hint) {
    if (id == 0u && hint.empty()) return kNoWorldTexture;
    const SlotKey key{id, shift::core::lower_ascii(hint), srgb};
    if (auto it = cache_.find(key); it != cache_.end()) return it->second;

    if (resident_check_) {
      const uint32_t existing = find_world_texture_record(key);
      if (existing != kNoWorldTexture && resident_check_->has_or_queued_world_texture(existing)) {
        cache_[key] = existing;
        return existing;
      }
    }

    constexpr size_t kMaxCollectorTextures = std::min<size_t>(kMultiGameMaxWorldTextures, 4090u);
    if (out_.textures.size() >= kMaxCollectorTextures) {
      ++dropped_by_cap_;
      cache_[key] = kNoWorldTexture;
      return kNoWorldTexture;
    }

    ft360::WorldTexture wtex;
    if (!backend_.read_world_texture(id, hint, wtex, nullptr) || wtex.blocks.levels.empty()) {
      cache_[key] = kNoWorldTexture;
      return kNoWorldTexture;
    }

    const uint32_t rec = stable_world_texture_record(key);
    auto td = std::make_shared<WorldTextureData>();
    td->record = rec;
    td->srgb = srgb;
    td->cutout_alpha = is_cutout_hint ? int8_t(1) : int8_t(-1);
    const std::string tname = !key.hint.empty() ? key.hint : ("wtex_" + std::to_string(id));
    td->texture = convert_world_texture_to_bake(wtex, tname, srgb);
    out_.textures.push_back(std::move(td));
    ++out_used_;
    ++loaded_;
    cache_[key] = rec;
    return rec;
  }

  uint32_t loaded_count() const { return loaded_; }
  uint32_t dropped_count() const { return dropped_by_cap_; }

 private:
  const world::IWorldBackend& backend_;
  WorldTriangles& out_;
  size_t& out_used_;
  const Showroom* resident_check_ = nullptr;
  uint32_t loaded_ = 0u;
  uint32_t dropped_by_cap_ = 0u;
  std::unordered_map<SlotKey, uint32_t, SlotKeyHash> cache_;
};

WorldTriangles::Material build_batch_material(const world::WorldVisualBatch& b, WorldTextureCollector& tex) {
  WorldTriangles::Material m{};
  const bool is_water = (b.material_flags & world::kMatWater) != 0u;
  const bool is_cutout = (b.blend_mode == 1u) || ((b.material_flags & (world::kMatCutout | world::kMatFoliage)) != 0u);
  const bool is_decal = ((b.material_flags & world::kMatDecal) != 0u) || (b.blend_mode == 2u && !is_water);

  m.texture = tex.resolve(b.tex_record_id, b.tex_member_hint, /*srgb=*/true, is_cutout);
  m.layer_b = tex.resolve(b.layer_b_tex_id, b.layer_b_tex_hint, /*srgb=*/!(is_water || b.has_water_normal_b), false);
  m.splat = tex.resolve(b.splat_tex_id, b.splat_tex_hint, /*srgb=*/false, false);
  m.light_map = tex.resolve(b.light_map_tex_id, b.light_map_tex_hint, /*srgb=*/true, false);
  m.normal_map = tex.resolve(b.normal_map_tex_id, b.normal_map_tex_hint, /*srgb=*/false, false);
  m.ao_map = tex.resolve(b.ao_map_tex_id, b.ao_map_tex_hint, /*srgb=*/false, false);
  m.layer_c = tex.resolve(b.layer_c_tex_id, b.layer_c_tex_hint, /*srgb=*/true, false);
  m.spec_map = tex.resolve(b.spec_map_tex_id, b.spec_map_tex_hint, /*srgb=*/false, false);

  if (is_water) {
    m.blend = 2u;  // kAlpha
    m.is_water = 1u;
  } else if (is_cutout) {
    m.blend = 1u;  // kCoverage
  } else if (b.blend_mode == 2u || b.blend_mode == 3u || is_decal) {
    m.blend = (b.blend_mode == 3u) ? 3u : 2u;
  } else {
    m.blend = 0u;
  }
  m.decal = is_decal ? 1u : 0u;
  m.layers = b.layers;
  m.tiling = {b.tiling[0], b.tiling[1], b.tiling[2], b.tiling[3]};
  m.tiling_c = {b.tiling_c[0], b.tiling_c[1]};
  m.decal_noise_c4 = {b.decal_noise_c4[0], b.decal_noise_c4[1]};
  m.emissive_force = b.emissive_force;
  m.is_emissive_map = b.is_emissive_map;
  if ((b.material_flags & world::kMatEmissive) != 0u && m.is_emissive_map == 0u && !is_water) {
    m.is_emissive_map = 1u;
  }
  m.is_grass = (b.is_grass || (b.material_flags & world::kMatFoliage) != 0u) ? 1u : 0u;
  if ((b.material_flags & world::kMatFoliage) != 0u) m.anim_flag = 1u;
  m.is_road = b.is_road;
  m.interior = b.is_interior ? 1u : 0u;
  return m;
}

void append_batch_triangles(const world::WorldVisualBatch& b, uint32_t mat_idx, double origin_x, double origin_z,
                            WorldTriangles& out, size_t& out_tris) {
  if (b.vertices.empty() || b.indices.size() < 3u) return;
  const size_t tri_count = b.indices.size() / 3u;
  const uint8_t grp = ((b.material_flags & world::kMatRoad) != 0u) ? 0u : 1u;

  for (size_t t = 0; t < tri_count; ++t) {
    const uint32_t i0 = b.indices[t * 3u + 0u];
    const uint32_t i1 = b.indices[t * 3u + 1u];
    const uint32_t i2 = b.indices[t * 3u + 2u];
    if (i0 >= b.vertices.size() || i1 >= b.vertices.size() || i2 >= b.vertices.size()) continue;
    const uint32_t idxs[3] = {i0, i1, i2};
    for (int k = 0; k < 3; ++k) {
      const auto& v = b.vertices[idxs[k]];
      out.positions.push_back({float(double(v.pos[0]) - origin_x), v.pos[1], float(double(v.pos[2]) - origin_z)});
      out.normals.push_back(v.normal);
      out.uv0.push_back({v.uv0[0] * b.uv_scale_offset[0] + b.uv_scale_offset[2],
                         v.uv0[1] * b.uv_scale_offset[1] + b.uv_scale_offset[3]});
      out.uv1.push_back(v.uv1);
      out.uv2.push_back({v.uv2[0], v.uv2[1]});
      const float r = float(v.rgba & 0xFFu) * b.tint_rgba[0];
      const float g = float((v.rgba >> 8u) & 0xFFu) * b.tint_rgba[1];
      const float bl = float((v.rgba >> 16u) & 0xFFu) * b.tint_rgba[2];
      const float a = float((v.rgba >> 24u) & 0xFFu) * b.tint_rgba[3];
      out.vertex_colours.push_back(
          {uint8_t(std::clamp(int(std::lround(r)), 0, 255)), uint8_t(std::clamp(int(std::lround(g)), 0, 255)),
           uint8_t(std::clamp(int(std::lround(bl)), 0, 255)), uint8_t(std::clamp(int(std::lround(a)), 0, 255))});
    }
    out.group.push_back(grp);
    out.material.push_back(mat_idx);
    out.instance.push_back({0.0f, 0.0f, 0.0f});
    ++out_tris;
  }
}

void build_fallback_collision_world(const world::IWorldBackend& backend, const world::MaterialProfile& mat,
                                    const race::MlpCircuitData* mlp, double origin_x, double origin_z,
                                    WorldTriangles& out, size_t& out_tris) {
  out.colours = {
      {mat.asphalt_albedo[0], mat.asphalt_albedo[1], mat.asphalt_albedo[2]},
      {mat.grass_albedo[0], mat.grass_albedo[1], mat.grass_albedo[2]},
      {0.78f, 0.22f, 0.18f},
      {0.55f, 0.52f, 0.45f},
  };
  const auto render_tris = backend.scenery_triangles();
  if (!render_tris.empty()) {
    out.positions.reserve(render_tris.size() * 3u);
    out.group.reserve(render_tris.size());
    for (const auto& tri : render_tris) {
      out.positions.push_back({float(double(tri.a[0]) - origin_x), tri.a[1], float(double(tri.a[2]) - origin_z)});
      out.positions.push_back({float(double(tri.b[0]) - origin_x), tri.b[1], float(double(tri.b[2]) - origin_z)});
      out.positions.push_back({float(double(tri.c[0]) - origin_x), tri.c[1], float(double(tri.c[2]) - origin_z)});
      out.group.push_back(tri.surface < out.colours.size() ? tri.surface : 1u);
      ++out_tris;
    }
    return;
  }
  if (!mlp || mlp->line.points.size() < 2u) return;
  const size_t n = mlp->line.points.size();
  for (size_t i = 0; i < n; ++i) {
    const auto& p0 = mlp->line.points[i];
    const auto& p1 = mlp->line.points[(i + 1u) % n];
    const float dx = p1.x - p0.x;
    const float dz = p1.z - p0.z;
    const float len = std::max(1e-3f, std::hypot(dx, dz));
    const float nx = -dz / len;
    const float nz = dx / len;
    const float hw = 6.5f;
    const std::array<float, 3> a{float(double(p0.x - nx * hw) - origin_x), p0.y,
                                 float(double(p0.z - nz * hw) - origin_z)};
    const std::array<float, 3> b{float(double(p0.x + nx * hw) - origin_x), p0.y,
                                 float(double(p0.z + nz * hw) - origin_z)};
    const std::array<float, 3> c{float(double(p1.x + nx * hw) - origin_x), p1.y,
                                 float(double(p1.z + nz * hw) - origin_z)};
    const std::array<float, 3> d{float(double(p1.x - nx * hw) - origin_x), p1.y,
                                 float(double(p1.z - nz * hw) - origin_z)};
    out.positions.push_back(a);
    out.positions.push_back(b);
    out.positions.push_back(c);
    out.group.push_back(0u);
    out.positions.push_back(a);
    out.positions.push_back(c);
    out.positions.push_back(d);
    out.group.push_back(0u);
    out_tris += 2u;
  }
}

uint32_t float_bits(float v) {
  if (v == 0.0f) v = 0.0f;
  uint32_t bits = 0;
  std::memcpy(&bits, &v, sizeof(bits));
  return bits;
}

struct MaterialKey {
  std::array<uint32_t, 8> tex{};
  std::array<uint8_t, 11> flags{};
  std::array<uint32_t, 9> fbits{};
  bool operator==(const MaterialKey&) const = default;
};

MaterialKey make_material_key(const WorldTriangles::Material& m) {
  MaterialKey k{};
  k.tex = {m.texture, m.layer_b, m.splat, m.light_map, m.normal_map, m.ao_map, m.layer_c, m.spec_map};
  k.flags = {m.blend,     m.far,      m.decal,   m.layers, m.is_emissive_map, m.is_water,
             m.anim_flag, m.is_grass, m.is_road, m.fade,   m.interior};
  k.fbits = {float_bits(m.tiling[0]),         float_bits(m.tiling[1]),         float_bits(m.tiling[2]),
             float_bits(m.tiling[3]),         float_bits(m.tiling_c[0]),       float_bits(m.tiling_c[1]),
             float_bits(m.decal_noise_c4[0]), float_bits(m.decal_noise_c4[1]), float_bits(m.emissive_force)};
  return k;
}

struct MaterialKeyHash {
  size_t operator()(const MaterialKey& k) const {
    uint64_t h = 0x9e3779b97f4a7c15ull;
    auto mix = [&](uint64_t v) { h ^= v + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2); };
    for (uint32_t v : k.tex) mix(v);
    uint64_t packed = 0;
    for (size_t i = 0; i < k.flags.size(); ++i) {
      packed ^= uint64_t(k.flags[i]) << ((i & 7u) * 8u);
    }
    mix(packed);
    for (uint32_t v : k.fbits) mix(v);
    return static_cast<size_t>(h);
  }
};

}  // namespace

bool build_world_triangles_from_batches(const world::IWorldBackend& backend,
                                        std::span<const world::WorldVisualBatch> batches,
                                        const world::MaterialProfile& mat, const void* lights_host_key, double origin_x,
                                        double origin_z, WorldTriangles& out_triangles, size_t& out_world_tris,
                                        size_t& out_xds_textures_used, std::string& error,
                                        const Showroom* resident_check) {
  (void)error;
  out_triangles = WorldTriangles{};
  out_triangles.origin_x = origin_x;
  out_triangles.origin_z = origin_z;
  out_world_tris = 0;
  out_xds_textures_used = 0;
  if (batches.empty()) return true;

  if (lights_host_key) extract_world_light_fixtures(lights_host_key, batches);

  // Prioritize largest surfaces first so texture budget always favors roads, terrain, and buildings.
  std::vector<size_t> order;
  order.reserve(batches.size());
  size_t est_tris = 0;
  for (size_t i = 0; i < batches.size(); ++i) {
    if ((batches[i].material_flags & world::kMatSky) != 0u) continue;
    if (batches[i].vertices.empty() || batches[i].indices.size() < 3u) continue;
    order.push_back(i);
    est_tris += batches[i].indices.size() / 3u;
  }
  std::sort(order.begin(), order.end(),
            [&](size_t a, size_t b) { return batches[a].indices.size() > batches[b].indices.size(); });

  out_triangles.colours = {
      {mat.asphalt_albedo[0], mat.asphalt_albedo[1], mat.asphalt_albedo[2]},
      {mat.grass_albedo[0], mat.grass_albedo[1], mat.grass_albedo[2]},
  };
  out_triangles.positions.reserve(est_tris * 3u);
  out_triangles.normals.reserve(est_tris * 3u);
  out_triangles.uv0.reserve(est_tris * 3u);
  out_triangles.uv1.reserve(est_tris * 3u);
  out_triangles.uv2.reserve(est_tris * 3u);
  out_triangles.vertex_colours.reserve(est_tris * 3u);
  out_triangles.group.reserve(est_tris);
  out_triangles.material.reserve(est_tris);
  out_triangles.instance.reserve(est_tris);
  out_triangles.materials.reserve(std::min<size_t>(order.size(), 2048u));

  WorldTextureCollector tex_collector(backend, out_triangles, out_xds_textures_used, resident_check);
  std::unordered_map<MaterialKey, uint32_t, MaterialKeyHash> material_map;
  material_map.reserve(std::min<size_t>(order.size(), 2048u));
  for (size_t idx : order) {
    const auto& b = batches[idx];
    WorldTriangles::Material bm = build_batch_material(b, tex_collector);
    const MaterialKey mk = make_material_key(bm);
    uint32_t mat_idx = 0;
    if (auto it = material_map.find(mk); it != material_map.end()) {
      mat_idx = it->second;
    } else {
      mat_idx = uint32_t(out_triangles.materials.size());
      material_map.emplace(mk, mat_idx);
      out_triangles.materials.push_back(std::move(bm));
    }
    append_batch_triangles(b, mat_idx, origin_x, origin_z, out_triangles, out_world_tris);
  }
  active_multi_game_asset_audit().world_textures_loaded += tex_collector.loaded_count();
  active_multi_game_asset_audit().world_textures_dropped_by_cap += tex_collector.dropped_count();
  return true;
}

bool build_world_triangles_from_backend(const world::IWorldBackend& backend, const world::MaterialProfile& mat,
                                        const race::MlpCircuitData* mlp, const void* lights_host_key, double origin_x,
                                        double origin_z, WorldTriangles& out_triangles, size_t& out_world_tris,
                                        size_t& out_xds_textures_used, std::string& error,
                                        const Showroom* resident_check) {
  const auto batches = backend.visual_batches();
  if (batches.empty()) {
    out_triangles = WorldTriangles{};
    out_triangles.origin_x = origin_x;
    out_triangles.origin_z = origin_z;
    out_world_tris = 0;
    out_xds_textures_used = 0;
    build_fallback_collision_world(backend, mat, mlp, origin_x, origin_z, out_triangles, out_world_tris);
    return true;
  }
  return build_world_triangles_from_batches(backend, batches, mat, lights_host_key, origin_x, origin_z, out_triangles,
                                            out_world_tris, out_xds_textures_used, error, resident_check);
}

}  // namespace carview
