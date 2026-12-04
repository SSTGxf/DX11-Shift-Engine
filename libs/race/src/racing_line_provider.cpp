#include "race/racing_line_provider.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iterator>

namespace race {
namespace {

std::string lower_ascii(std::string_view s) {
  std::string out(s);
  for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return out;
}

std::string trim_ascii(std::string_view s) {
  size_t a = 0;
  while (a < s.size() && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
  size_t b = s.size();
  while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
  return std::string(s.substr(a, b - a));
}

uint32_t rd_u32(const uint8_t* p, bool be) {
  if (be) {
    return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | uint32_t(p[3]);
  }
  return uint32_t(p[0]) | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
}

float rd_f32(const uint8_t* p, bool be) {
  const uint32_t u = rd_u32(p, be);
  float f = 0.0f;
  std::memcpy(&f, &u, 4);
  return f;
}

bool read_file_bytes(const std::filesystem::path& p, std::vector<uint8_t>& out) {
  std::ifstream f(p, std::ios::binary);
  if (!f) return false;
  out.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
  return !out.empty();
}

std::vector<std::array<float, 3>> extract_3xN_spline(const MlpField* f) {
  std::vector<std::array<float, 3>> out;
  if (!f || f->rows != 3 || f->cols == 0 || f->f32.size() < size_t(f->rows) * size_t(f->cols)) return out;
  const size_t n = f->cols;
  out.resize(n);
  for (size_t c = 0; c < n; ++c) {
    out[c] = {f->f32[c], f->f32[n + c], f->f32[2 * n + c]};
  }
  return out;
}

}  // namespace

const MlpField* MlpDataFile::find(std::string_view name) const {
  auto it = by_name.find(lower_ascii(name));
  if (it == by_name.end() || it->second >= fields.size()) return nullptr;
  return &fields[it->second];
}

bool parse_mlp_data(std::span<const uint8_t> bytes, MlpDataFile& out, std::string* error) {
  out = MlpDataFile{};
  auto fail = [&](const std::string& msg) {
    if (error) *error = msg;
    return false;
  };
  constexpr std::string_view kMagic = "MLPDataStart:";
  if (bytes.size() < kMagic.size() || std::memcmp(bytes.data(), kMagic.data(), kMagic.size()) != 0) {
    return fail("missing MLPDataStart: header");
  }

  size_t pos = kMagic.size();
  while (pos < bytes.size() && bytes[pos] != '\n') ++pos;
  if (pos >= bytes.size()) return fail("truncated MLPDataStart header");
  ++pos;

  size_t min_offset = bytes.size();
  while (pos < min_offset) {
    size_t nl = pos;
    while (nl < min_offset && bytes[nl] != '\n') ++nl;
    if (nl >= min_offset) break;
    std::string line(reinterpret_cast<const char*>(bytes.data() + pos), nl - pos);
    pos = nl + 1;
    line = trim_ascii(line);
    if (line.empty()) continue;

    // Split on ':' into 5 tokens: name:type:rows:cols:offset
    std::string parts[5];
    size_t p = 0;
    bool split_ok = true;
    for (int k = 0; k < 5; ++k) {
      const size_t colon = (k < 4) ? line.find(':', p) : std::string::npos;
      if (k < 4 && colon == std::string::npos) {
        split_ok = false;
        break;
      }
      parts[k] = trim_ascii(k < 4 ? std::string_view(line).substr(p, colon - p) : std::string_view(line).substr(p));
      if (k < 4) p = colon + 1;
    }
    if (!split_ok) break;

    MlpField f;
    f.name = parts[0];
    f.type = lower_ascii(parts[1]);
    try {
      f.rows = static_cast<uint32_t>(std::stoul(parts[2]));
      f.cols = static_cast<uint32_t>(std::stoul(parts[3]));
      f.offset = static_cast<size_t>(std::stoull(parts[4]));
    } catch (...) {
      return fail("invalid MLPDataStart field numbers in line: " + line);
    }
    if (f.offset < min_offset) min_offset = f.offset;
    out.by_name[lower_ascii(f.name)] = out.fields.size();
    out.fields.push_back(std::move(f));
  }

  if (out.fields.empty()) return fail("MLPDataStart file contains zero fields");

  // Detect endianness via int/float sanity across declared fields.
  auto score_endian = [&](bool be) -> int {
    int score = 0;
    for (const auto& f : out.fields) {
      if (f.rows == 0 || f.cols == 0) continue;
      if (f.type == "int32" || f.type == "int" || f.type == "uint32" || f.type == "uint") {
        if (f.offset + 4 <= bytes.size()) {
          const int32_t v = static_cast<int32_t>(rd_u32(bytes.data() + f.offset, be));
          score += (v >= 0 && v <= 100000) ? 2 : (std::abs(v) > 1000000 ? -2 : 0);
        }
      } else if (f.type == "float") {
        if (f.offset + 4 <= bytes.size()) {
          const float v = rd_f32(bytes.data() + f.offset, be);
          score += (std::isfinite(v) && std::fabs(v) < 50000.0f) ? 1 : -3;
        }
      }
    }
    return score;
  };
  out.big_endian = score_endian(true) >= score_endian(false);

  for (auto& f : out.fields) {
    const uint64_t count64 = uint64_t(f.rows) * uint64_t(f.cols);
    if (count64 > (1ull << 24)) return fail("MLP field count too large: " + f.name);
    const size_t count = static_cast<size_t>(count64);
    if (f.type == "char") {
      if (f.offset + count > bytes.size()) return fail("MLP char field out of bounds: " + f.name);
      size_t n = 0;
      while (n < count && bytes[f.offset + n] != 0) ++n;
      f.text.assign(reinterpret_cast<const char*>(bytes.data() + f.offset), n);
    } else if (f.type == "int8" || f.type == "uint8") {
      if (f.offset + count > bytes.size()) return fail("MLP byte field out of bounds: " + f.name);
      f.i32.resize(count);
      for (size_t i = 0; i < count; ++i) {
        f.i32[i] = (f.type == "int8") ? static_cast<int8_t>(bytes[f.offset + i]) : int32_t(bytes[f.offset + i]);
      }
    } else if (f.type == "int32" || f.type == "int") {
      if (f.offset + count * 4 > bytes.size()) return fail("MLP int32 field out of bounds: " + f.name);
      f.i32.resize(count);
      for (size_t i = 0; i < count; ++i) {
        f.i32[i] = static_cast<int32_t>(rd_u32(bytes.data() + f.offset + i * 4, out.big_endian));
      }
    } else if (f.type == "uint32" || f.type == "uint") {
      if (f.offset + count * 4 > bytes.size()) return fail("MLP uint32 field out of bounds: " + f.name);
      f.u32.resize(count);
      for (size_t i = 0; i < count; ++i) {
        f.u32[i] = rd_u32(bytes.data() + f.offset + i * 4, out.big_endian);
      }
    } else if (f.type == "float") {
      if (f.offset + count * 4 > bytes.size()) return fail("MLP float field out of bounds: " + f.name);
      f.f32.resize(count);
      for (size_t i = 0; i < count; ++i) {
        f.f32[i] = rd_f32(bytes.data() + f.offset + i * 4, out.big_endian);
      }
    }
  }
  return true;
}

bool parse_mlp_geo(std::span<const uint8_t> geo_bytes, MlpCircuitData& out, std::string* error) {
  MlpDataFile mlp;
  if (!parse_mlp_data(geo_bytes, mlp, error)) return false;

  const auto* wx = mlp.find("fWaypointX");
  const auto* wy = mlp.find("fWaypointY");
  const auto* wz = mlp.find("fWaypointZ");
  if (!wx || !wy || !wz || wx->f32.empty() || wx->f32.size() != wy->f32.size() || wx->f32.size() != wz->f32.size()) {
    if (error) *error = "MLP .geo missing valid fWaypointX/Y/Z arrays";
    return false;
  }

  const size_t n = wx->f32.size();
  const auto* nx = mlp.find("fNormalX");
  const auto* ny = mlp.find("fNormalY");
  const auto* nz = mlp.find("fNormalZ");
  const auto* lw = mlp.find("fLeftWallChi");
  const auto* rw = mlp.find("fRightWallChi");
  const auto* opt = mlp.find("fChiOptimal");
  const auto* lc = mlp.find("fLeftCurbChi");
  const auto* rc = mlp.find("fRightCurbChi");

  out.line = AiLineFile{};
  out.line.version = 1;
  out.surface_normals.resize(n);
  out.left_curb_chi.assign(n, 0.0f);
  out.right_curb_chi.assign(n, 0.0f);

  // Determine closed circuit vs point-to-point from end-to-start distance (< 40 m).
  const float dx0 = wx->f32.front() - wx->f32.back();
  const float dy0 = wy->f32.front() - wy->f32.back();
  const float dz0 = wz->f32.front() - wz->f32.back();
  out.closed = (dx0 * dx0 + dy0 * dy0 + dz0 * dz0) < (40.0f * 40.0f);
  out.line.closed = out.closed;

  out.line.points.resize(n);
  for (size_t i = 0; i < n; ++i) {
    // Turn 10 MLPDataStart .geo uses Z-up coordinates:
    //   world_x = fWaypointX, world_y (elevation) = fWaypointZ, world_z = fWaypointY.
    const size_t prev = (i > 0) ? (i - 1) : (out.closed ? n - 1 : 0);
    const size_t next = (i + 1 < n) ? (i + 1) : (out.closed ? 0 : n - 1);
    float tx = wx->f32[next] - wx->f32[prev];
    float ty = wz->f32[next] - wz->f32[prev];
    float tz = wy->f32[next] - wy->f32[prev];
    const float tlen = std::sqrt(tx * tx + ty * ty + tz * tz);
    if (tlen > 1e-6f) {
      tx /= tlen;
      ty /= tlen;
      tz /= tlen;
    } else {
      tx = 0.0f;
      ty = 0.0f;
      tz = 1.0f;
    }

    // fNormalX/Y/Z stores the left lateral half-width vector in Z-up when present (|n| = road half-width).
    float lx = 0.0f, ly = 0.0f, lz = 0.0f;
    bool has_lateral = false;
    if (nx && ny && nz && i < nx->f32.size() && i < ny->f32.size() && i < nz->f32.size()) {
      lx = nx->f32[i];
      ly = nz->f32[i];
      lz = ny->f32[i];
      const float nlen = std::sqrt(lx * lx + ly * ly + lz * lz);
      has_lateral = (nlen > 0.5f);
    }

    float offset_norm = 0.0f;
    if (has_lateral) {
      // fChiOptimal is already expressed in half-width units along fNormal.
      const float chi_opt = (opt && i < opt->f32.size()) ? opt->f32[i] : 0.0f;
      offset_norm = std::clamp(chi_opt, -1.0f, 1.0f);
    } else {
      // Fallback when fNormal is absent: cross(Y-up, tangent) scaled by wall chi.
      lx = tz;
      ly = 0.0f;
      lz = -tx;
      const float llen = std::sqrt(lx * lx + lz * lz);
      if (llen > 1e-6f) {
        lx /= llen;
        lz /= llen;
      } else {
        lx = -1.0f;
        lz = 0.0f;
      }
      const float left_w = (lw && i < lw->f32.size()) ? std::fabs(lw->f32[i]) : 6.0f;
      const float right_w = (rw && i < rw->f32.size()) ? std::fabs(rw->f32[i]) : 6.0f;
      const float half_w = std::clamp(0.5f * (left_w + right_w), 2.5f, 40.0f);
      lx *= half_w;
      lz *= half_w;
      const float chi_opt = (opt && i < opt->f32.size()) ? opt->f32[i] : 0.0f;
      offset_norm = std::clamp(chi_opt / half_w, -1.0f, 1.0f);
    }

    // Surface up normal from tangent x lateral (pointing +Y).
    float upx = ty * lz - tz * ly;
    float upy = tz * lx - tx * lz;
    float upz = tx * ly - ty * lx;
    const float ulen = std::sqrt(upx * upx + upy * upy + upz * upz);
    if (ulen > 1e-6f) {
      upx /= ulen;
      upy /= ulen;
      upz /= ulen;
      if (upy < 0.0f) {
        upx = -upx;
        upy = -upy;
        upz = -upz;
      }
    } else {
      upx = 0.0f;
      upy = 1.0f;
      upz = 0.0f;
    }
    out.surface_normals[i] = {upx, upy, upz};

    AiLinePoint pt;
    pt.x = wx->f32[i];
    pt.y = wz->f32[i];
    pt.z = wy->f32[i];
    pt.lx = lx;
    pt.ly = ly;
    pt.lz = lz;
    pt.offset = offset_norm;
    out.line.points[i] = pt;

    if (lc && i < lc->f32.size()) out.left_curb_chi[i] = lc->f32[i];
    if (rc && i < rc->f32.size()) out.right_curb_chi[i] = rc->f32[i];
  }
  return true;
}

bool parse_mlp_seg(std::span<const uint8_t> seg_bytes, std::vector<TrackSector>& out, std::string* error) {
  out.clear();
  MlpDataFile mlp;
  if (!parse_mlp_data(seg_bytes, mlp, error)) return false;

  const auto* starts = mlp.find("iStart");
  const auto* apexes = mlp.find("iApex");
  const auto* ends = mlp.find("iEnd");
  const auto* lens = mlp.find("iLength");
  const auto* curv = mlp.find("fPeakCurvature");
  const auto* ttype = mlp.find("iTurnType");
  if (!starts || !ends) {
    if (error) *error = "MLP .seg missing iStart/iEnd";
    return false;
  }
  const size_t n = std::min(starts->i32.size(), ends->i32.size());
  out.resize(n);
  for (size_t i = 0; i < n; ++i) {
    out[i].start_index = starts->i32[i];
    out[i].end_index = ends->i32[i];
    if (apexes && i < apexes->i32.size()) out[i].apex_index = apexes->i32[i];
    if (lens && i < lens->i32.size()) out[i].length = lens->i32[i];
    if (curv && i < curv->f32.size()) out[i].peak_curvature = curv->f32[i];
    if (ttype && i < ttype->i32.size()) out[i].turn_type = ttype->i32[i];
  }
  return true;
}

bool parse_mlp_pit(std::span<const uint8_t> pit_bytes, PitLaneData& out, std::string* error) {
  out = PitLaneData{};
  MlpDataFile mlp;
  if (!parse_mlp_data(pit_bytes, mlp, error)) return false;

  if (const auto* tn = mlp.find("TrackName")) out.track_name = tn->text;
  out.entrance_spline = extract_3xN_spline(mlp.find("pitentrancespline"));
  out.exit_spline = extract_3xN_spline(mlp.find("pitexitspline"));
  out.pit_in = extract_3xN_spline(mlp.find("pitin"));
  out.pit_out = extract_3xN_spline(mlp.find("pitout"));
  out.pit_abort = extract_3xN_spline(mlp.find("pitabort"));
  for (int box = 1; box <= 12; ++box) {
    auto pin = extract_3xN_spline(mlp.find("pitparkin" + std::to_string(box)));
    if (!pin.empty()) out.park_in.push_back(std::move(pin));
    auto pout = extract_3xN_spline(mlp.find("pitparkout" + std::to_string(box)));
    if (!pout.empty()) out.park_out.push_back(std::move(pout));
  }
  return true;
}

bool parse_mlp_irt(std::span<const uint8_t> irt_bytes, uint32_t& out_columns, std::string* error) {
  out_columns = 0;
  MlpDataFile mlp;
  if (!parse_mlp_data(irt_bytes, mlp, error)) return false;
  if (const auto* cols = mlp.find("m_iColumns"); cols && !cols->i32.empty() && cols->i32[0] > 0) {
    out_columns = static_cast<uint32_t>(cols->i32[0]);
  }
  return true;
}

bool load_mlp_circuit_bundle(const std::filesystem::path& tracks_dir, std::string_view stem, MlpCircuitData& out,
                             std::string* error) {
  out = MlpCircuitData{};
  out.track_stem = std::string(stem);
  const std::string target_lo = lower_ascii(stem);
  std::filesystem::path geo_p, seg_p, pit_p, irt_p;

  std::error_code ec;
  if (!std::filesystem::is_directory(tracks_dir, ec)) {
    if (error) *error = "tracks directory does not exist: " + tracks_dir.string();
    return false;
  }
  for (const auto& entry : std::filesystem::directory_iterator(tracks_dir, ec)) {
    if (!entry.is_regular_file(ec)) continue;
    const auto p = entry.path();
    if (lower_ascii(p.stem().string()) != target_lo) continue;
    const std::string ext = lower_ascii(p.extension().string());
    if (ext == ".geo") geo_p = p;
    else if (ext == ".seg") seg_p = p;
    else if (ext == ".pit") pit_p = p;
    else if (ext == ".irt") irt_p = p;
  }
  if (geo_p.empty()) {
    if (error) *error = "no .geo file found for track stem '" + std::string(stem) + "'";
    return false;
  }
  std::vector<uint8_t> buf;
  if (!read_file_bytes(geo_p, buf) || !parse_mlp_geo(buf, out, error)) return false;
  if (!seg_p.empty() && read_file_bytes(seg_p, buf)) {
    parse_mlp_seg(buf, out.sectors, nullptr);
  }
  if (!pit_p.empty() && read_file_bytes(pit_p, buf)) {
    parse_mlp_pit(buf, out.pit_lane, nullptr);
  }
  if (!irt_p.empty() && read_file_bytes(irt_p, buf)) {
    parse_mlp_irt(buf, out.irt_columns, nullptr);
  }
  return true;
}

}  // namespace race
