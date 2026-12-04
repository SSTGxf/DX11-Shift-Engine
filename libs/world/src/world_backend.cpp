#include "world/world_backend.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "fh1data/archive.h"
#include "fh1data/bytes.h"

namespace world {
namespace {

std::string lower_ascii(std::string_view s) {
  std::string out(s);
  for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return out;
}

bool extract_xml_float_attr(std::string_view xml, std::string_view tag_name, std::string_view attr_name, float& out) {
  const size_t tag_pos = xml.find(tag_name);
  if (tag_pos == std::string_view::npos) return false;
  const size_t tag_end = xml.find('>', tag_pos);
  if (tag_end == std::string_view::npos) return false;
  const std::string_view tag = xml.substr(tag_pos, tag_end - tag_pos);
  const std::string needle = std::string(attr_name) + "=\"";
  const size_t ap = tag.find(needle);
  if (ap == std::string_view::npos) return false;
  const size_t vs = ap + needle.size();
  const size_t ve = tag.find('"', vs);
  if (ve == std::string_view::npos) return false;
  try {
    out = std::stof(std::string(tag.substr(vs, ve - vs)));
    return std::isfinite(out);
  } catch (...) {
    return false;
  }
}

std::array<float, 3> surface_debug_color(uint8_t surface) {
  switch (surface) {
    case 0:
    case 1: return {0.26f, 0.27f, 0.29f};  // asphalt
    case 2:
    case 3: return {0.65f, 0.18f, 0.16f};  // curb / rumble
    case 4:
    case 5: return {0.24f, 0.42f, 0.20f};  // grass
    case 6:
    case 7: return {0.58f, 0.50f, 0.36f};  // gravel / sand
    default: return {0.36f, 0.40f, 0.34f};
  }
}

std::array<float, 3> material_debug_color(std::string_view mat) {
  const std::string lo = lower_ascii(mat);
  if (lo.find("road") != std::string::npos || lo.find("asph") != std::string::npos ||
      lo.find("track") != std::string::npos) {
    return {0.24f, 0.25f, 0.27f};
  }
  if (lo.find("curb") != std::string::npos || lo.find("kerb") != std::string::npos) {
    return {0.72f, 0.20f, 0.18f};
  }
  if (lo.find("grass") != std::string::npos || lo.find("tree") != std::string::npos ||
      lo.find("foli") != std::string::npos) {
    return {0.24f, 0.44f, 0.20f};
  }
  if (lo.find("sand") != std::string::npos || lo.find("grav") != std::string::npos ||
      lo.find("dirt") != std::string::npos || lo.find("terr") != std::string::npos) {
    return {0.56f, 0.48f, 0.35f};
  }
  if (lo.find("wall") != std::string::npos || lo.find("barr") != std::string::npos ||
      lo.find("conc") != std::string::npos) {
    return {0.76f, 0.76f, 0.74f};
  }
  return {0.48f, 0.50f, 0.54f};
}

std::array<float, 3> tri_normal(const std::array<float, 3>& a, const std::array<float, 3>& b,
                                const std::array<float, 3>& c) {
  const float ux = b[0] - a[0], uy = b[1] - a[1], uz = b[2] - a[2];
  const float vx = c[0] - a[0], vy = c[1] - a[1], vz = c[2] - a[2];
  float nx = uy * vz - uz * vy;
  float ny = uz * vx - ux * vz;
  float nz = ux * vy - uy * vx;
  const float len = std::sqrt(nx * nx + ny * ny + nz * nz);
  if (len > 1e-6f) return {nx / len, ny / len, nz / len};
  return {0.0f, 1.0f, 0.0f};
}

void expand_bounds(WorldBounds& b, const std::array<float, 3>& p) {
  if (!b.valid) {
    b.min_pt = p;
    b.max_pt = p;
    b.valid = true;
    return;
  }
  for (int k = 0; k < 3; ++k) {
    b.min_pt[k] = std::min(b.min_pt[k], p[k]);
    b.max_pt[k] = std::max(b.max_pt[k], p[k]);
  }
}

uint32_t read_fpvs_version(std::span<const uint8_t> bytes) {
  if (bytes.size() >= 8 && std::memcmp(bytes.data(), "FPVS", 4) == 0) {
    return fh1::load_be32(bytes.data() + 4);
  }
  return 0;
}

void append_rmb_triangles(const fh1::RenderModel& rmb, bool negate_z, std::vector<WorldTriangle>& dst,
                          WorldBounds& bounds) {
  for (const auto& obj : rmb.objects) {
    if (obj.vertex_count == 0 || obj.stride < 12) continue;
    for (const auto& sub : obj.submeshes) {
      const auto col = material_debug_color(sub.material);
      const bool strip = sub.primitive == uint32_t(fh1::RmbPrimitive::kTriangleStrip);
      const uint32_t restart = sub.index_size == 2 ? 0xFFFFu : 0xFFFFFFFFu;
      auto emit = [&](uint32_t i0, uint32_t i1, uint32_t i2) {
        if (i0 >= obj.vertex_count || i1 >= obj.vertex_count || i2 >= obj.vertex_count) return;
        if (i0 == i1 || i1 == i2 || i0 == i2) return;
        auto a = obj.position(i0);
        auto b = obj.position(i1);
        auto c = obj.position(i2);
        if (negate_z) {
          a[2] = -a[2];
          b[2] = -b[2];
          c[2] = -c[2];
          std::swap(b, c);
        }
        WorldTriangle t;
        t.a = a;
        t.b = b;
        t.c = c;
        t.normal = tri_normal(a, b, c);
        t.color = col;
        dst.push_back(t);
        expand_bounds(bounds, a);
        expand_bounds(bounds, b);
        expand_bounds(bounds, c);
      };
      if (!strip) {
        for (size_t i = 0; i + 2 < sub.indices.size(); i += 3) {
          emit(sub.indices[i], sub.indices[i + 1], sub.indices[i + 2]);
        }
      } else {
        size_t run = 0;
        for (size_t i = 0; i < sub.indices.size(); ++i) {
          if (sub.indices[i] == restart) {
            run = i + 1;
            continue;
          }
          if (i - run < 2) continue;
          if ((i - run) % 2 == 0) emit(sub.indices[i - 2], sub.indices[i - 1], sub.indices[i]);
          else emit(sub.indices[i - 1], sub.indices[i - 2], sub.indices[i]);
        }
      }
    }
  }
}

}  // namespace

WorldManifest make_fh1_colorado_manifest() {
  WorldManifest m;
  m.game_id = "fh1";
  m.world_name = "colorado";
  m.ribbon_name = "ribbon_00";
  m.kind = WorldKind::kOpenWorld;
  m.bin_zip_vpath = "media/tracks/colorado/bin.zip";
  m.col_vpath = "media/tracks/colorado/ribbon_00/colorado_track_00.col";
  m.pvs_vpath = "media/tracks/colorado/ribbon_00/colorado_00.pvs";
  m.hex_vpath = "media/tracks/colorado/ribbon_00/colorado_00.hex";
  m.default_spawn = {2002.96f, 143.38f, 960.0f};
  m.default_heading_rad = 2.2007f;
  return m;
}

WorldManifest make_fh2_anthem_manifest() {
  WorldManifest m;
  m.game_id = "fh2";
  m.world_name = "anthem";
  m.ribbon_name = "ribbon_00";
  m.kind = WorldKind::kOpenWorld;
  m.bin_zip_vpath = "media/tracks/anthem/bin.zip";
  m.col_vpath = "media/tracks/anthem/ribbon_00/anthem_track_00.col";
  m.pvs_vpath = "media/tracks/anthem/ribbon_00/anthem_00.pvs";
  m.hex_vpath = "media/tracks/anthem/ribbon_00/anthem_00.hex";
  m.default_spawn = {0.0f, 40.0f, 0.0f};
  m.default_heading_rad = 0.0f;
  return m;
}

WorldManifest make_fm3_circuit_manifest(std::string_view track_name, std::string_view ribbon) {
  const std::string tlo = lower_ascii(track_name);
  const std::string rlo = lower_ascii(ribbon);
  std::string rib_num = "00";
  if (const size_t us = rlo.rfind('_'); us != std::string::npos && us + 1 < rlo.size()) {
    rib_num = rlo.substr(us + 1);
  }
  WorldManifest m;
  m.game_id = "fm3";
  m.world_name = tlo;
  m.ribbon_name = rlo;
  m.kind = WorldKind::kCircuit;
  m.bin_zip_vpath = "media/tracks/" + tlo + "/bin.zip";
  m.col_vpath = "media/tracks/" + tlo + "/" + rlo + "/" + tlo + "_track_" + rib_num + ".col";
  m.pvs_vpath = "media/tracks/" + tlo + "/" + rlo + "/" + tlo + "_" + rib_num + ".pvs";
  m.track_settings_vpath = "media/tracks/" + tlo + "/tracksettings.xml";
  m.mlp_stem = std::string(track_name) + "_" + rib_num;
  return m;
}

bool parse_track_settings_xml(std::string_view xml, CircuitTrackLighting& out) {
  out = CircuitTrackLighting{};
  bool any = false;
  any |= extract_xml_float_attr(xml, "<SkyboxHeightOffset", "value", out.skybox_height_offset);
  any |= extract_xml_float_attr(xml, "<LightAmbient", "r", out.ambient_rgb[0]);
  any |= extract_xml_float_attr(xml, "<LightAmbient", "g", out.ambient_rgb[1]);
  any |= extract_xml_float_attr(xml, "<LightAmbient", "b", out.ambient_rgb[2]);
  any |= extract_xml_float_attr(xml, "<SHLighting", "SHTopRed", out.sh_top_rgb[0]);
  any |= extract_xml_float_attr(xml, "<SHLighting", "SHTopGreen", out.sh_top_rgb[1]);
  any |= extract_xml_float_attr(xml, "<SHLighting", "SHTopBlue", out.sh_top_rgb[2]);
  any |= extract_xml_float_attr(xml, "<SHLighting", "SHBottomRed", out.sh_bottom_rgb[0]);
  any |= extract_xml_float_attr(xml, "<SHLighting", "SHBottomGreen", out.sh_bottom_rgb[1]);
  any |= extract_xml_float_attr(xml, "<SHLighting", "SHBottomBlue", out.sh_bottom_rgb[2]);
  any |= extract_xml_float_attr(xml, "<SHLighting", "SHDirRed", out.sh_dir_rgb[0]);
  any |= extract_xml_float_attr(xml, "<SHLighting", "SHDirGreen", out.sh_dir_rgb[1]);
  any |= extract_xml_float_attr(xml, "<SHLighting", "SHDirBlue", out.sh_dir_rgb[2]);
  out.parsed = any;
  return any;
}

// ---- MeshCollisionWorld ----

void MeshCollisionWorld::build_from_tiles(const std::vector<fh1::FizTile>& tiles) {
  std::vector<std::array<float, 3>> positions;
  std::vector<float> grip;
  std::vector<uint8_t> surface;
  size_t total_tris = 0;
  for (const auto& t : tiles) total_tris += t.triangles.size();
  positions.reserve(total_tris * 3);
  grip.reserve(total_tris);
  surface.reserve(total_tris);

  for (const auto& tile : tiles) {
    for (const auto& tri : tile.triangles) {
      if (tri.v[0] >= tile.vertices.size() || tri.v[1] >= tile.vertices.size() || tri.v[2] >= tile.vertices.size()) {
        continue;
      }
      positions.push_back(tile.vertices[tri.v[0]]);
      positions.push_back(tile.vertices[tri.v[1]]);
      positions.push_back(tile.vertices[tri.v[2]]);
      grip.push_back(1.0f);
      surface.push_back(tri.surface);
    }
  }
  if (!positions.empty()) {
    mesh_ = std::make_unique<drive::MeshGround>(std::move(positions), std::move(grip), std::move(surface));
  } else {
    mesh_.reset();
  }
}

void MeshCollisionWorld::build_flat_fallback(float half_extent, float y) {
  std::vector<std::array<float, 3>> pos = {
      {-half_extent, y, -half_extent}, {half_extent, y, -half_extent}, {half_extent, y, half_extent},
      {-half_extent, y, -half_extent}, {half_extent, y, half_extent},  {-half_extent, y, half_extent},
  };
  std::vector<float> grip = {1.0f, 1.0f};
  std::vector<uint8_t> surf = {0u, 0u};
  mesh_ = std::make_unique<drive::MeshGround>(std::move(pos), std::move(grip), std::move(surf));
}

bool MeshCollisionWorld::sample_height(double x, double z, double& out_y, int* out_surface) const {
  if (!mesh_) return false;
  drive::Hit hit{};
  const drive::Vec3 origin{x, 2000.0, z};
  const drive::Vec3 dir{0.0, -1.0, 0.0};
  if (!mesh_->raycast(origin, dir, 4000.0, hit)) return false;
  out_y = origin.y + dir.y * hit.distance;
  if (out_surface) *out_surface = hit.surface;
  return true;
}

// ---- OpenWorldBackend (ARCH-18: FH1 Colorado & FH2 Anthem) ----

bool OpenWorldBackend::open_from_vfs(const shift::vfs::VirtualFileSystem& vfs, const WorldManifest& manifest,
                                     double focus_x, double focus_z, double radius_m, std::string* error) {
  manifest_ = manifest;
  loaded_ = false;
  col_index_ = fh1::ColIndex{};
  hex_grid_ = fh1data::HexGrid{};
  fpvs_version_ = 0;
  loaded_tiles_ = 0;
  bounds_ = WorldBounds{};
  scenery_.clear();

  std::vector<uint8_t> col_bytes;
  if (!vfs.read_file(manifest_.col_vpath, col_bytes, error)) return false;
  if (!fh1::parse_col(col_bytes, col_index_, error)) return false;

  std::vector<uint8_t> hex_bytes;
  if (!manifest_.hex_vpath.empty() && vfs.read_file(manifest_.hex_vpath, hex_bytes, nullptr)) {
    (void)fh1data::HexGrid::parse(hex_bytes, hex_grid_, nullptr);
  }
  std::vector<uint8_t> pvs_bytes;
  if (!manifest_.pvs_vpath.empty() && vfs.read_file(manifest_.pvs_vpath, pvs_bytes, nullptr)) {
    fpvs_version_ = read_fpvs_version(pvs_bytes);
  }

  // Compute world bounds from the .col lattice.
  const float x0 = col_index_.x0;
  const float z0 = col_index_.z0;
  const float x1 = x0 + float(col_index_.width) * col_index_.cell_size;
  const float z1 = z0 + float(col_index_.height) * col_index_.cell_size;
  bounds_.min_pt = {x0, -50.0f, z0};
  bounds_.max_pt = {x1, 500.0f, z1};
  bounds_.valid = true;

  // Stream nearby .fiz collision tiles from bin.zip — works seamlessly for BOTH host-backed
  // folders (fh1::Archive) AND direct-from-ISO 3+ GB archives via StreamingZipArchive (FH2-10/FH2-13)!
  std::vector<fh1::FizTile> tiles;
  auto collect_nearby_tiles = [&](auto&& read_fn, double fx, double fz) {
    for (const auto& rec : col_index_.records) {
      const uint32_t ci = rec.cell % col_index_.width;
      const uint32_t cj = rec.cell / col_index_.width;
      const double cx = double(x0) + (double(ci) + 0.5) * double(col_index_.cell_size);
      const double cz = double(z0) + (double(cj) + 0.5) * double(col_index_.cell_size);
      if (std::hypot(cx - fx, cz - fz) > radius_m) continue;
      std::vector<uint8_t> bytes;
      if (!read_fn(std::to_string(rec.tile) + ".fiz", bytes)) continue;
      fh1::FizTile ft;
      if (fh1::parse_fiz(bytes, ft, nullptr)) {
        tiles.push_back(std::move(ft));
        if (tiles.size() >= 64) break;
      }
    }
  };

  auto pick_focus = [&](double& fx, double& fz) {
    // If default (0,0) has no .col records nearby, snap focus to the median populated .col cell so
    // Anthem / open-world ISO boots land directly on real road/terrain tiles!
    for (const auto& rec : col_index_.records) {
      const uint32_t ci = rec.cell % col_index_.width;
      const uint32_t cj = rec.cell / col_index_.width;
      const double cx = double(x0) + (double(ci) + 0.5) * double(col_index_.cell_size);
      const double cz = double(z0) + (double(cj) + 0.5) * double(col_index_.cell_size);
      if (std::hypot(cx - fx, cz - fz) <= radius_m) return;
    }
    if (!col_index_.records.empty()) {
      const auto& mid = col_index_.records[col_index_.records.size() / 2];
      const uint32_t ci = mid.cell % col_index_.width;
      const uint32_t cj = mid.cell / col_index_.width;
      fx = double(x0) + (double(ci) + 0.5) * double(col_index_.cell_size);
      fz = double(z0) + (double(cj) + 0.5) * double(col_index_.cell_size);
      manifest_.default_spawn[0] = float(fx);
      manifest_.default_spawn[2] = float(fz);
    }
  };

  double eff_fx = focus_x, eff_fz = focus_z;
  pick_focus(eff_fx, eff_fz);

  if (auto bin_hp = vfs.resolve_host_path(manifest_.bin_zip_vpath)) {
    std::string aerr;
    if (auto arc = fh1::Archive::open_shared(*bin_hp, &aerr)) {
      collect_nearby_tiles(
          [&](const std::string& name, std::vector<uint8_t>& out) {
            auto res = arc->read(name);
            if (!res.ok()) return false;
            out = std::move(res.data);
            return true;
          },
          eff_fx, eff_fz);
    }
  } else {
    shift::vfs::StreamingZipArchive szip;
    if (szip.open(vfs, manifest_.bin_zip_vpath, nullptr)) {
      collect_nearby_tiles(
          [&](const std::string& name, std::vector<uint8_t>& out) { return szip.read_member(name, out, nullptr); },
          eff_fx, eff_fz);
    }
  }
  loaded_tiles_ = tiles.size();
  if (!tiles.empty()) {
    collision_.build_from_tiles(tiles);
    // Pick a wide flat upward-facing road/terrain triangle centroid so open-world ISO spawns
    // land cleanly on flat tarmac rather than bridge edges or cliffs.
    bool found_flat = false;
    double best_score = -1.0;
    double spawn_x = eff_fx, spawn_z = eff_fz, spawn_y = 0.0;
    for (const auto& ft : tiles) {
      for (const auto& tri : ft.triangles) {
        if (tri.normal[1] < 0.94f) continue;
        if (tri.v[0] >= ft.vertices.size() || tri.v[1] >= ft.vertices.size() || tri.v[2] >= ft.vertices.size()) continue;
        const auto& a = ft.vertices[tri.v[0]];
        const auto& b = ft.vertices[tri.v[1]];
        const auto& c = ft.vertices[tri.v[2]];
        const double cx = (double(a[0]) + double(b[0]) + double(c[0])) / 3.0;
        const double cz = (double(a[2]) + double(b[2]) + double(c[2])) / 3.0;
        const double area = 0.5 * std::fabs((double(b[0]) - double(a[0])) * (double(c[2]) - double(a[2])) -
                                            (double(c[0]) - double(a[0])) * (double(b[2]) - double(a[2])));
        const double road_bonus = (tri.surface == 0u) ? 5.0 : 1.0;
        const double score = area * road_bonus;
        double gy = 0.0;
        if (score > best_score && collision_.sample_height(cx, cz, gy)) {
          best_score = score;
          spawn_x = cx;
          spawn_y = gy;
          spawn_z = cz;
          found_flat = true;
        }
      }
    }
    if (found_flat) {
      manifest_.default_spawn[0] = float(spawn_x);
      manifest_.default_spawn[1] = float(spawn_y + 0.35);
      manifest_.default_spawn[2] = float(spawn_z);
    } else {
      double ground_y = 0.0;
      if (collision_.sample_height(eff_fx, eff_fz, ground_y)) {
        manifest_.default_spawn[0] = float(eff_fx);
        manifest_.default_spawn[1] = float(ground_y + 0.35);
        manifest_.default_spawn[2] = float(eff_fz);
      }
    }
    for (const auto& ft : tiles) {
      for (const auto& tri : ft.triangles) {
        if (tri.v[0] >= ft.vertices.size() || tri.v[1] >= ft.vertices.size() || tri.v[2] >= ft.vertices.size()) {
          continue;
        }
        WorldTriangle wt;
        wt.a = ft.vertices[tri.v[0]];
        wt.b = ft.vertices[tri.v[1]];
        wt.c = ft.vertices[tri.v[2]];
        wt.normal = tri.normal;
        wt.color = surface_debug_color(tri.surface);
        wt.surface = tri.surface;
        scenery_.push_back(wt);
      }
    }
  } else {
    // ISO streaming fallback: flat navigable road deck centered at default spawn until tiled ISO streaming streams .fiz.
    collision_.build_flat_fallback(2000.0f, 0.0f);
    for (int gx = -10; gx < 10; ++gx) {
      for (int gz = -10; gz < 10; ++gz) {
        const float px = float(gx) * 20.0f;
        const float pz = float(gz) * 20.0f;
        const bool is_road = std::abs(gx) <= 1;
        const std::array<float, 3> col = is_road ? std::array<float, 3>{0.24f, 0.25f, 0.27f}
                                                 : ((gx + gz) & 1 ? std::array<float, 3>{0.28f, 0.44f, 0.24f}
                                                                  : std::array<float, 3>{0.25f, 0.40f, 0.22f});
        WorldTriangle t1{{px, 0.0f, pz}, {px + 20.0f, 0.0f, pz}, {px + 20.0f, 0.0f, pz + 20.0f}, {0, 1, 0}, col, 0};
        WorldTriangle t2{{px, 0.0f, pz}, {px + 20.0f, 0.0f, pz + 20.0f}, {px, 0.0f, pz + 20.0f}, {0, 1, 0}, col, 0};
        scenery_.push_back(t1);
        scenery_.push_back(t2);
      }
    }
  }
  loaded_ = true;
  return true;
}

std::string OpenWorldBackend::summary() const {
  char buf[256];
  std::snprintf(buf, sizeof(buf),
                "OpenWorld(%s/%s): col=%ux%u (%zu recs) hex=%ux%u (%u zones) fpvs=0x%X fiz_tiles=%zu tris=%zu",
                manifest_.game_id.c_str(), manifest_.world_name.c_str(), col_index_.width, col_index_.height,
                col_index_.records.size(), hex_grid_.grid_cols, hex_grid_.grid_rows, hex_grid_.num_zones, fpvs_version_,
                loaded_tiles_, collision_.triangle_count());
  return buf;
}

// ---- CircuitTrackBackend (ARCH-19 & ARCH-20: FM3 & FM4) ----

bool CircuitTrackBackend::open_from_vfs(const shift::vfs::VirtualFileSystem& vfs, const WorldManifest& manifest,
                                        size_t max_rmb_models, std::string* error) {
  manifest_ = manifest;
  loaded_ = false;
  col_index_ = fh1::ColIndex{};
  col_tiles_.clear();
  fpvs_version_ = 0;
  rmb_loaded_ = 0;
  bounds_ = WorldBounds{};
  lighting_ = CircuitTrackLighting{};
  scenery_.clear();

  // 1. Parse monolithic per-ribbon .col collision (ARCH-20).
  std::vector<uint8_t> col_bytes;
  if (!vfs.read_file(manifest_.col_vpath, col_bytes, error)) return false;
  if (!fh1::parse_monolithic_col(col_bytes, col_index_, col_tiles_, error)) return false;
  collision_.build_from_tiles(col_tiles_);

  // Populate track surface visualization from monolithic .col triangles so the drivable road,
  // curbs, grass, and gravel are always 100% present alongside .rmb.bin scenery.
  for (const auto& tile : col_tiles_) {
    for (const auto& tri : tile.triangles) {
      if (tri.v[0] >= tile.vertices.size() || tri.v[1] >= tile.vertices.size() || tri.v[2] >= tile.vertices.size()) {
        continue;
      }
      WorldTriangle wt;
      wt.a = tile.vertices[tri.v[0]];
      wt.b = tile.vertices[tri.v[1]];
      wt.c = tile.vertices[tri.v[2]];
      wt.normal = tri.normal;
      wt.color = surface_debug_color(tri.surface);
      wt.surface = tri.surface;
      expand_bounds(bounds_, wt.a);
      expand_bounds(bounds_, wt.b);
      expand_bounds(bounds_, wt.c);
      // Skip invisible sky-high boundary walls from visualization (still 100% active in BVH8 physics collision).
      const float min_y = std::min({wt.a[1], wt.b[1], wt.c[1]});
      const float max_y = std::max({wt.a[1], wt.b[1], wt.c[1]});
      if (std::fabs(wt.normal[1]) < 0.22f && (max_y - min_y) > 4.0f) continue;
      scenery_.push_back(wt);
    }
  }

  // 2. Parse TrackSettings.xml static SH lighting (ARCH-23).
  std::vector<uint8_t> ts_bytes;
  if (!manifest_.track_settings_vpath.empty() && vfs.read_file(manifest_.track_settings_vpath, ts_bytes, nullptr)) {
    parse_track_settings_xml(std::string_view(reinterpret_cast<const char*>(ts_bytes.data()), ts_bytes.size()),
                             lighting_);
  }

  // 3. Read FPVS header version (0x18 in FM3).
  std::vector<uint8_t> pvs_bytes;
  if (!manifest_.pvs_vpath.empty() && vfs.read_file(manifest_.pvs_vpath, pvs_bytes, nullptr)) {
    fpvs_version_ = read_fpvs_version(pvs_bytes);
  }

  // 4. Parse FM3 .rmb.bin circuit scenery meshes from bin.zip (ARCH-19).
  if (auto bin_hp = vfs.resolve_host_path(manifest_.bin_zip_vpath)) {
    std::string aerr;
    if (auto arc = fh1::Archive::open_shared(*bin_hp, &aerr)) {
      for (const auto& m : arc->members()) {
        const std::string lo = lower_ascii(m.name);
        if (lo.size() < 8 || lo.compare(lo.size() - 8, 8, ".rmb.bin") != 0) continue;
        if (lo.find(".sky.") != std::string::npos) continue;
        auto res = arc->read(m);
        if (!res.ok()) continue;
        fh1::RenderModel rmb;
        if (fh1::parse_render_model(res.data, rmb, nullptr)) {
          if (!fh1::rmb_is_world_space(rmb)) continue;
          // Skip giant sky-curtain/mountain dome backdrop shells (>55 m tall or >220 m span)
          // so our ISkyLightingModel sky dome stays unobstructed on circuit tracks.
          const float dx = std::fabs(rmb.box_max[0] - rmb.box_min[0]);
          const float dy = std::fabs(rmb.box_max[1] - rmb.box_min[1]);
          const float dz = std::fabs(rmb.box_max[2] - rmb.box_min[2]);
          if (dy > 55.0f || dx > 220.0f || dz > 220.0f) continue;
          append_rmb_triangles(rmb, /*negate_z=*/false, scenery_, bounds_);
          ++rmb_loaded_;
          if (max_rmb_models > 0 && rmb_loaded_ >= max_rmb_models) break;
        }
      }
    }
  }

  loaded_ = true;
  return true;
}

std::string CircuitTrackBackend::summary() const {
  char buf[256];
  std::snprintf(buf, sizeof(buf),
                "CircuitTrack(%s/%s): col=%ux%u (%zu tiles, %zu col_tris) fpvs=0x%X rmb=%zu total_tris=%zu lighting=%s",
                manifest_.game_id.c_str(), manifest_.world_name.c_str(), col_index_.width, col_index_.height,
                col_tiles_.size(), collision_.triangle_count(), fpvs_version_, rmb_loaded_, scenery_.size(),
                lighting_.parsed ? "TrackSettings.xml" : "default");
  return buf;
}

}  // namespace world
