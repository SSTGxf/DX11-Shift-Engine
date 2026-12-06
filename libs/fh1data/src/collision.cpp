#include "fh1data/collision.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

#include "fh1data/bytes.h"

namespace fh1 {

namespace {

bool fail(std::string* error, const std::string& message) {
  if (error) *error = message;
  return false;
}

}  // namespace

std::array<float, 3> decode_hend3n(uint32_t packed) {
  // Xbox 360 D3DDECLTYPE_HEND3N: signed 11-11-10 packed normal.
  const int32_t sx = static_cast<int32_t>(packed << 21) >> 21;
  const int32_t sy = static_cast<int32_t>(packed << 10) >> 21;
  const int32_t sz = static_cast<int32_t>(packed) >> 22;
  return {
      std::clamp(static_cast<float>(sx) / 1023.0f, -1.0f, 1.0f),
      std::clamp(static_cast<float>(sy) / 1023.0f, -1.0f, 1.0f),
      std::clamp(static_cast<float>(sz) / 511.0f, -1.0f, 1.0f),
  };
}

bool parse_fiz(std::span<const uint8_t> data, FizTile& tile, std::string* error) {
  tile = FizTile{};
  try {
    BeReader h(data);
    const auto magic = h.raw(4);
    if (magic[0] != 'f' || magic[1] != 'i' || magic[2] != 'z' || magic[3] != ' ') return fail(error, "not a fiz tile");
    tile.version = h.u32();
    tile.block_a_size = h.u32();
    tile.block_b_size = h.u32();
    tile.block_b_records = h.u32();
    if (tile.version != 1) return fail(error, "fiz version " + std::to_string(tile.version));
    constexpr size_t kHeader = 32;
    if (kHeader + size_t(tile.block_a_size) + tile.block_b_size != data.size())
      return fail(error, "fiz block sizes do not add up to the file size");
    const auto a = data.subspan(kHeader, tile.block_a_size);
    BeReader r(a);
    const uint32_t vertex_count = r.u32();
    const uint32_t triangle_count = r.u32();
    const uint32_t vertex_offset = r.u32();
    const uint32_t triangle_offset = r.u32();
    tile.grid_x = r.u32();
    tile.grid_z = r.u32();
    for (auto& b : tile.box) b = r.f32();
    tile.cell[0] = r.f32();
    tile.cell[1] = r.f32();
    r.skip(8);  // the cell size's inverses
    const uint32_t grid_offset = r.u32();
    r.seek(122);
    const uint16_t route_count = r.u16();
    if (route_count > 15) return fail(error, "fiz route list longer than the mask");
    r.seek(60);
    tile.routes.resize(route_count);
    for (auto& route : tile.routes) route = r.u16();

    tile.vertices.resize(vertex_count);
    tile.vertex_normals.resize(vertex_count);
    r.seek(vertex_offset);
    for (uint32_t i = 0; i < vertex_count; ++i) {
      tile.vertices[i] = {r.f32(), r.f32(), r.f32()};
      tile.vertex_normals[i] = decode_hend3n(r.u32());
    }
    tile.triangles.resize(triangle_count);
    r.seek(triangle_offset);
    for (auto& t : tile.triangles) {
      t.flags = r.u8();
      t.surface = r.u8();
      t.word = r.u16();
      for (auto& v : t.v) {
        const uint32_t at = r.u32();
        if (at < vertex_offset || (at - vertex_offset) % 16 != 0 || (at - vertex_offset) / 16 >= vertex_count)
          return fail(error, "fiz triangle vertex reference out of range");
        v = (at - vertex_offset) / 16;
      }
      for (auto& n : t.normal) n = r.f32();
      t.edges = r.u32();
    }
    if (tile.grid_x > 256 || tile.grid_z > 256) return fail(error, "fiz grid too large");
    tile.grid.resize(size_t(tile.grid_x) * tile.grid_z);
    for (size_t c = 0; c < tile.grid.size(); ++c) {
      r.seek(grid_offset + 4 * c);
      const uint32_t at = r.u32();
      if (at == 0) continue;
      BeReader cell(a, at);
      auto& list = tile.grid[c];
      list.resize(cell.u16());
      for (auto& i : list) {
        i = cell.u16();
        if (i >= triangle_count) return fail(error, "fiz grid lists a triangle out of range");
      }
    }
  } catch (const FormatError& e) {
    return fail(error, std::string("fiz: ") + e.what());
  }
  return true;
}

bool parse_col(std::span<const uint8_t> data, ColIndex& index, std::string* error) {
  index = ColIndex{};
  try {
    BeReader r(data);
    index.width = r.u32();
    index.height = r.u32();
    if (index.width == 0 || index.height == 0) return fail(error, "col grid has zero dimension");
    index.x0 = r.f32();
    index.z0 = r.f32();
    r.seek(52);
    const float cs = r.f32();
    index.cell_size = (std::isfinite(cs) && cs > 0.0f && cs <= 100000.0f) ? cs : 100.0f;
    r.seek(76);
    const uint32_t count = r.u32();
    const uint32_t table = r.u32();
    r.seek(table);
    index.records.resize(count);
    const uint64_t grid_cells = uint64_t(index.width) * uint64_t(index.height);
    for (auto& rec : index.records) {
      rec.stream_offset = r.u32();
      rec.tile = r.u32();
      rec.cell = r.u32();
      r.skip(4);  // the stream offset again
      rec.block_size = r.u32();
      r.skip(4);
      if (uint64_t(rec.cell) >= grid_cells) return fail(error, "col record cell out of range");
    }
  } catch (const FormatError& e) {
    return fail(error, std::string("col: ") + e.what());
  }
  return true;
}

bool parse_monolithic_col(std::span<const uint8_t> data, ColIndex& index, std::vector<FizTile>& out_tiles,
                          std::string* error) {
  out_tiles.clear();
  if (!parse_col(data, index, error)) return false;
  out_tiles.reserve(index.records.size());
  for (const auto& rec : index.records) {
    if (rec.block_size < 64 || uint64_t(rec.stream_offset) + uint64_t(rec.block_size) > data.size()) {
      return fail(error, "monolithic col tile out of bounds");
    }
    const auto slice = data.subspan(rec.stream_offset, rec.block_size);
    try {
      BeReader r(slice);
      FizTile tile;
      tile.version = 1;
      tile.block_a_size = rec.block_size;
      const uint32_t vertex_count = r.u32();
      const uint32_t triangle_count = r.u32();
      const uint32_t vertex_offset = r.u32();
      const uint32_t triangle_offset = r.u32();
      tile.grid_x = r.u32();
      tile.grid_z = r.u32();
      for (auto& b : tile.box) b = r.f32();
      tile.cell[0] = r.f32();
      tile.cell[1] = r.f32();
      r.skip(8);  // inv cell sizes
      const uint32_t grid_offset = r.u32();
      (void)grid_offset;

      if (vertex_count > (1u << 20) || triangle_count > (1u << 20)) {
        return fail(error, "monolithic col tile counts out of range");
      }
      uint32_t vstride = 32;
      if (vertex_count > 0 && triangle_offset > vertex_offset) {
        const uint32_t inferred = (triangle_offset - vertex_offset) / vertex_count;
        if (inferred == 16 || inferred == 32) vstride = inferred;
      }
      if (uint64_t(vertex_offset) + uint64_t(vertex_count) * vstride > slice.size() ||
          uint64_t(triangle_offset) + uint64_t(triangle_count) * 32ull > slice.size()) {
        return fail(error, "monolithic col vertex/triangle table out of bounds");
      }
      tile.vertices.resize(vertex_count);
      if (vstride == 16) tile.vertex_normals.resize(vertex_count);
      r.seek(vertex_offset);
      for (uint32_t i = 0; i < vertex_count; ++i) {
        tile.vertices[i] = {r.f32(), r.f32(), r.f32()};
        if (vstride == 16) {
          tile.vertex_normals[i] = decode_hend3n(r.u32());
        } else {
          r.skip(vstride - 12);
        }
      }
      tile.triangles.resize(triangle_count);
      r.seek(triangle_offset);
      for (auto& t : tile.triangles) {
        t.flags = r.u8();
        t.surface = r.u8();
        t.word = r.u16();
        for (auto& vi : t.v) {
          const uint32_t at = r.u32();
          if (at < vertex_offset || (at - vertex_offset) % vstride != 0 ||
              (at - vertex_offset) / vstride >= vertex_count) {
            return fail(error, "monolithic col triangle vertex offset out of range");
          }
          vi = (at - vertex_offset) / vstride;
        }
        for (auto& n : t.normal) n = r.f32();
        t.edges = r.u32();
      }
      out_tiles.push_back(std::move(tile));
    } catch (const FormatError& e) {
      return fail(error, std::string("monolithic col tile: ") + e.what());
    }
  }
  return true;
}

namespace {

// Strips XML comments (`<!-- ... -->`) so commented-out tags never interfere
// with element or attribute scanning.
std::string strip_xml_comments(std::string_view xml) {
  std::string out;
  out.reserve(xml.size());
  size_t pos = 0;
  while (pos < xml.size()) {
    const size_t open = xml.find("<!--", pos);
    if (open == std::string_view::npos) {
      out.append(xml.substr(pos));
      break;
    }
    out.append(xml.substr(pos, open - pos));
    const size_t close = xml.find("-->", open + 4);
    if (close == std::string_view::npos) break;
    pos = close + 3;
  }
  return out;
}

// The value of attribute `name` in the tag starting at `at` (up to '>').
bool attribute(std::string_view xml, size_t at, std::string_view name, std::string& out) {
  const size_t end = xml.find('>', at);
  if (end == std::string_view::npos) return false;
  const std::string_view tag = xml.substr(at, end - at);
  for (size_t p = tag.find(name); p != std::string_view::npos; p = tag.find(name, p + 1)) {
    if (p == 0 || (tag[p - 1] != ' ' && tag[p - 1] != '\t' && tag[p - 1] != '\r' && tag[p - 1] != '\n')) continue;
    size_t q = p + name.size();
    while (q < tag.size() && (tag[q] == ' ' || tag[q] == '\t')) ++q;
    if (q >= tag.size() || tag[q] != '=') continue;
    ++q;
    while (q < tag.size() && (tag[q] == ' ' || tag[q] == '\t')) ++q;
    if (q >= tag.size() || (tag[q] != 0x22 && tag[q] != '\'')) continue;
    const size_t close = tag.find(tag[q], q + 1);
    if (close == std::string_view::npos) return false;
    out = std::string(tag.substr(q + 1, close - q - 1));
    return true;
  }
  return false;
}

// The position of the element `<name` (followed by space, '/' or '>') in
// [from, to), or npos.
size_t find_element(std::string_view xml, std::string_view name, size_t from, size_t to) {
  const std::string open = "<" + std::string(name);
  for (size_t p = xml.find(open, from); p != std::string_view::npos && p < to; p = xml.find(open, p + 1)) {
    const size_t q = p + open.size();
    if (q < xml.size() && (xml[q] == ' ' || xml[q] == '\t' || xml[q] == '/' || xml[q] == '>' || xml[q] == '\r' ||
                           xml[q] == '\n'))
      return p;
  }
  return std::string_view::npos;
}

void read_surface_definition(std::string_view xml, size_t defs, size_t defs_end, SurfaceType& s) {
  const size_t at = find_element(xml, s.name, defs + 1, defs_end);
  if (at == std::string_view::npos) return;
  const size_t end = xml.find("</" + s.name + ">", at);
  if (end == std::string_view::npos || end > defs_end) return;
  s.defined = true;
  attribute(xml, at, "Category", s.category);
  auto read_in = [&](size_t from, size_t to, const char* element, float& out_val) {
    const size_t f = find_element(xml, element, from, to);
    std::string v;
    if (f != std::string_view::npos && attribute(xml, f, "value", v)) out_val = float(std::atof(v.c_str()));
  };
  auto read_bool_in = [&](size_t from, size_t to, const char* element, bool& out_val) {
    const size_t f = find_element(xml, element, from, to);
    std::string v;
    if (f != std::string_view::npos && attribute(xml, f, "value", v)) {
      out_val = (v == "true" || v == "True" || v == "TRUE" || v == "1");
    }
  };
  auto sub_range = [&](const char* group, size_t& s_from, size_t& s_to) {
    const size_t g = find_element(xml, group, at, end);
    if (g == std::string_view::npos) return false;
    const size_t ge = xml.find(std::string("</") + group + ">", g);
    if (ge == std::string_view::npos || ge > end) return false;
    s_from = g;
    s_to = ge;
    return true;
  };
  read_in(at, end, "FrictionScale", s.friction_scale);
  read_in(at, end, "RearGripMultiplier", s.rear_grip);
  read_in(at, end, "OffRoadness", s.off_roadness);
  read_in(at, end, "OffRoadDryPeakSA", s.off_road_peak_sa);
  read_in(at, end, "HandbrakeGripMultiplier", s.handbrake_grip);
  read_in(at, end, "TCandStabilitySpeedMultiplier", s.tcs_speed_scale);
  read_in(at, end, "MaxSteeringLockCap", s.max_steering_lock_cap);
  read_in(at, end, "SteeringRateMultiplier", s.steering_rate_mult);
  read_in(at, end, "LinearDrag", s.linear_drag);
  read_in(at, end, "AngularDrag", s.angular_drag);
  read_in(at, end, "FrictionTorqueScale", s.friction_torque_scale);
  read_in(at, end, "SteerTorque", s.friction_torque_scale);
  if (s.max_steering_lock_cap <= 0.0f) s.max_steering_lock_cap = 1.0f;
  if (s.steering_rate_mult <= 0.0f) s.steering_rate_mult = 1.0f;
  read_bool_in(at, end, "IsPenaltySurface", s.is_penalty_surface);
  read_bool_in(at, end, "IsHandOfGodTriggerSurface", s.is_hand_of_god);
  read_bool_in(at, end, "ShouldSpark", s.should_spark);

  size_t g0 = 0, g1 = 0;
  if (sub_range("SkidData", g0, g1)) {
    float r = 0, g = 0, b = 0, a = 0, ti = 0;
    read_in(g0, g1, "ColorRed", r);
    read_in(g0, g1, "ColorGreen", g);
    read_in(g0, g1, "ColorBlue", b);
    read_in(g0, g1, "ColorAlpha", a);
    read_in(g0, g1, "TextureIndex", ti);
    read_in(g0, g1, "MinIntensity", s.skid_min_intensity);
    auto clamp_u8 = [](float x) -> uint8_t {
      if (x < 0.0f) return 0;
      if (x > 255.0f) return 255;
      return uint8_t(x + 0.5f);
    };
    s.skid_r = clamp_u8(r);
    s.skid_g = clamp_u8(g);
    s.skid_b = clamp_u8(b);
    s.skid_a = clamp_u8(a);
    s.skid_texture_index = int(ti + (ti >= 0.0f ? 0.5f : -0.5f));
    const size_t st = find_element(xml, "SmokeType", g0, g1);
    if (st != std::string_view::npos) {
      auto read_attr = [&](const char* attr, float& out_f) {
        std::string v;
        if (attribute(xml, st, attr, v)) out_f = float(std::atof(v.c_str()));
      };
      read_attr("Smoke", s.smoke_weight);
      float dust1 = 0.0f, dust2 = 0.0f, dust3 = 0.0f;
      read_attr("Dust", dust1);
      read_attr("Dust2", dust2);
      read_attr("Dust3", dust3);
      if (dust1 > 0.0f || dust2 > 0.0f || dust3 > 0.0f) {
        s.dust_weight = std::max({dust1, dust2, dust3});
        if (dust3 >= dust2 && dust3 >= dust1) s.dust_variant = 3;
        else if (dust2 >= dust1) s.dust_variant = 2;
        else s.dust_variant = 1;
      } else {
        s.dust_weight = 0.0f;
        s.dust_variant = 1;
      }
      float dirt1 = 0.0f, dirt2 = 0.0f, dirt3 = 0.0f;
      read_attr("Dirt", dirt1);
      read_attr("Dirt2", dirt2);
      read_attr("Dirt3", dirt3);
      if (dirt1 > 0.0f || dirt2 > 0.0f || dirt3 > 0.0f) {
        s.dirt_weight = std::max({dirt1, dirt2, dirt3});
        if (dirt3 >= dirt2 && dirt3 >= dirt1) s.dirt_variant = 3;
        else if (dirt2 >= dirt1) s.dirt_variant = 2;
        else s.dirt_variant = 1;
      } else {
        s.dirt_weight = 0.0f;
        s.dirt_variant = 1;
      }
      read_attr("Grass", s.grass_weight);
      read_attr("GravelBits", s.gravel_weight);
      read_attr("Litter", s.litter_weight);
      float leaf_sum = 0.0f;
      for (const char* lf : {"Leaf1", "Leaf2", "Leaf3", "Leaf4", "Leaf5"}) {
        float lv = 0.0f;
        read_attr(lf, lv);
        if (lv > leaf_sum) leaf_sum = lv;
      }
      s.leaf_weight = leaf_sum;
    }
  }
  if (sub_range("VelDepFriction", g0, g1)) {
    read_in(g0, g1, "VelPeak0", s.vel_peak0);
    read_in(g0, g1, "VelPeak", s.vel_peak);
    read_in(g0, g1, "LongCoeff0", s.vel_long0);
    read_in(g0, g1, "LongCoeff", s.vel_long);
    read_in(g0, g1, "LateralCoeff0", s.vel_lat0);
    read_in(g0, g1, "LateralCoeff", s.vel_lat);
  }
  if (sub_range("Bumpiness", g0, g1)) {
    const size_t nt = find_element(xml, "NoiseType", g0, g1);
    std::string v;
    if (nt != std::string_view::npos && attribute(xml, nt, "value", v)) {
      if (v == "None") s.bump_noise_type = 0;
      else if (v == "HeightGrid") s.bump_noise_type = 1;
      else if (v == "Simplex") s.bump_noise_type = 2;
      else if (v == "Ridges") s.bump_noise_type = 3;
      else if (v == "RidgesAndBumps") s.bump_noise_type = 4;
      else if (v == "Simplex4") s.bump_noise_type = 5;
      else if (v == "Simplex4Power") s.bump_noise_type = 6;
      else if (v == "Simplex4Abs") s.bump_noise_type = 7;
      else if (v == "Simplex3Multiplied") s.bump_noise_type = 8;
      else if (v == "SinWave") s.bump_noise_type = 9;
      else s.bump_noise_type = std::atoi(v.c_str());
    }
    read_in(g0, g1, "Frequency", s.bump_frequency);
    read_in(g0, g1, "ClampMin", s.bump_clamp_min);
    read_in(g0, g1, "ClampMax", s.bump_clamp_max);
    read_in(g0, g1, "Scale", s.bump_scale);
    read_in(g0, g1, "Offset", s.bump_offset);
    read_in(g0, g1, "Rumble", s.bump_rumble);
  }
  if (sub_range("Aerodynamics", g0, g1)) {
    float drag_s = 1.0f;
    read_in(g0, g1, "DragScale", drag_s);
    read_in(g0, g1, "DragMultiplier", drag_s);
    if (drag_s > 0.0f) s.aero_drag_scale = drag_s;
    read_in(g0, g1, "LinearDrag", s.linear_drag);
    read_in(g0, g1, "AngularDrag", s.angular_drag);
  }
  if (sub_range("Springiness", g0, g1)) {
    read_bool_in(g0, g1, "IsSpringy", s.is_springy);
    read_in(g0, g1, "SpringK", s.spring_k);
    read_in(g0, g1, "SpringCompD", s.spring_comp_d);
    read_in(g0, g1, "SpringRebD", s.spring_reb_d);
    read_in(g0, g1, "NormDepSpringNormYCutoff", s.spring_norm_y_cutoff);
    read_in(g0, g1, "NormDepSpringSpeedCutoff", s.spring_speed_cutoff);
  }
}

}  // namespace

bool parse_surface_types(std::string_view raw_xml, std::vector<SurfaceType>& out, std::string* error) {
  out.clear();
  const std::string clean = strip_xml_comments(raw_xml);
  const std::string_view xml = clean;
  const size_t list = find_element(xml, "SurfaceTypesList", 0, xml.size());
  if (list == std::string_view::npos) return fail(error, "no SurfaceTypesList");
  const size_t list_end = xml.find("</SurfaceTypesList>", list);
  if (list_end == std::string_view::npos) return fail(error, "SurfaceTypesList not closed");
  for (size_t p = find_element(xml, "SurfaceType", list + 1, list_end); p != std::string_view::npos;
       p = find_element(xml, "SurfaceType", p + 1, list_end)) {
    SurfaceType s;
    if (!attribute(xml, p, "value", s.name)) return fail(error, "SurfaceType without a value");
    out.push_back(s);
  }
  if (out.empty()) return fail(error, "empty SurfaceTypesList");

  const size_t defs = find_element(xml, "SurfaceTypes", list_end, xml.size());
  if (defs == std::string_view::npos) return fail(error, "no SurfaceTypes");
  const size_t defs_end = xml.find("</SurfaceTypes>", defs);
  if (defs_end == std::string_view::npos) return fail(error, "SurfaceTypes not closed");
  for (auto& s : out) read_surface_definition(xml, defs, defs_end, s);
  // An index without a definition takes Asphalt's values (index 0).
  for (auto& s : out) {
    if (s.defined) continue;
    const std::string saved_name = s.name;
    s = out[0];
    s.name = saved_name;
    s.defined = false;
  }
  return true;
}

bool overlay_surface_types(std::string_view raw_xml, std::vector<SurfaceType>& surfaces, std::string* error) {
  const std::string clean = strip_xml_comments(raw_xml);
  const std::string_view xml = clean;
  const size_t list = find_element(xml, "SurfaceTypesList", 0, xml.size());
  if (list != std::string_view::npos) {
    std::vector<SurfaceType> overlay;
    if (!parse_surface_types(xml, overlay, error)) return false;
    if (surfaces.empty()) {
      surfaces = std::move(overlay);
      return true;
    }
    for (size_t i = 0; i < overlay.size(); ++i) {
      if (i < surfaces.size()) {
        if (overlay[i].defined || overlay[i].name != surfaces[i].name) {
          surfaces[i] = overlay[i];
        }
      } else {
        surfaces.push_back(overlay[i]);
      }
    }
    return true;
  }
  // Partial overlay containing only <SurfaceTypes> definitions.
  const size_t defs = find_element(xml, "SurfaceTypes", 0, xml.size());
  if (defs == std::string_view::npos) return fail(error, "no SurfaceTypes in overlay");
  const size_t defs_end = xml.find("</SurfaceTypes>", defs);
  if (defs_end == std::string_view::npos) return fail(error, "SurfaceTypes not closed");
  for (auto& s : surfaces) {
    read_surface_definition(xml, defs, defs_end, s);
  }
  return true;
}

}  // namespace fh1
