// Multi-title offline format inspection & decompression helper (`shift-re-tool`).
// Supports directories and direct Xbox 360 XISO/XGD3 ISOs via shift_vfs (including
// XMem LZX method 21 decompression), carbin/FEV/UI4/track corpus audits, and hex dumps.
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "audio/fev.h"
#include "fh1data/archive.h"
#include "fh1data/carbin.h"
#include "fh1data/collision.h"
#include "fh1data/hex_pvs.h"
#include "fh1data/rmb.h"
#include "fh1data/ui_scene.h"
#include "setup/title_fingerprint.h"
#include "shift/vfs/vfs.h"

namespace fs = std::filesystem;

namespace {

std::string lower_copy(std::string_view s) {
  std::string out(s);
  for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return out;
}

bool ends_with_ci(std::string_view s, std::string_view suf) {
  if (suf.size() > s.size()) return false;
  return lower_copy(s.substr(s.size() - suf.size())) == lower_copy(suf);
}

bool mount_source(shift::vfs::VirtualFileSystem& vfs, const fs::path& src, std::string& err) {
  std::error_code ec;
  if (fs::is_directory(src, ec)) {
    auto m = shift::vfs::DirectoryMount::open(src, &err);
    if (!m) return false;
    vfs.mount(std::move(m), shift::vfs::MountLayer::kBaseDisc);
    return true;
  }
  auto m = shift::vfs::XisoMount::open(src, &err);
  if (!m) return false;
  vfs.mount(std::move(m), shift::vfs::MountLayer::kBaseDisc);
  return true;
}

bool write_bytes(const fs::path& p, const std::vector<uint8_t>& data) {
  if (p.has_parent_path()) {
    std::error_code ec;
    fs::create_directories(p.parent_path(), ec);
  }
  std::ofstream out(p, std::ios::binary);
  if (!out) return false;
  out.write(reinterpret_cast<const char*>(data.data()), std::streamsize(data.size()));
  return out.good();
}

void dump_hex(const std::vector<uint8_t>& data, size_t max_bytes) {
  const size_t n = std::min(data.size(), max_bytes);
  for (size_t i = 0; i < n; i += 16) {
    std::printf("%06zx: ", i);
    for (size_t j = 0; j < 16; ++j) {
      if (i + j < n) std::printf("%02X ", data[i + j]);
      else std::printf("   ");
    }
    std::printf(" ");
    for (size_t j = 0; j < 16 && i + j < n; ++j) {
      const uint8_t b = data[i + j];
      std::printf("%c", (b >= 32 && b < 127) ? char(b) : '.');
    }
    std::printf("\n");
  }
}

int cmd_extract(const fs::path& src, const std::string& vfs_path, const std::string& member, const fs::path& out_path,
                size_t hex_bytes) {
  shift::vfs::VirtualFileSystem vfs;
  std::string err;
  if (!mount_source(vfs, src, err)) {
    std::fprintf(stderr, "mount failed: %s\n", err.c_str());
    return 1;
  }
  std::vector<uint8_t> bytes;
  const bool ok = member.empty() ? vfs.read_file(vfs_path, bytes, &err)
                                 : vfs.read_nested_member(vfs_path, member, bytes, &err);
  if (!ok) {
    std::fprintf(stderr, "read failed: %s\n", err.c_str());
    return 1;
  }
  if (!out_path.empty()) {
    if (!write_bytes(out_path, bytes)) {
      std::fprintf(stderr, "write failed: %s\n", out_path.string().c_str());
      return 1;
    }
    std::printf("extracted %zu bytes -> %s\n", bytes.size(), out_path.string().c_str());
  }
  if (hex_bytes > 0) {
    std::printf("size=%zu bytes\n", bytes.size());
    dump_hex(bytes, hex_bytes);
  }
  return 0;
}

int cmd_list(const fs::path& src, const std::string& prefix, size_t limit) {
  shift::vfs::VirtualFileSystem vfs;
  std::string err;
  if (!mount_source(vfs, src, err)) {
    std::fprintf(stderr, "mount failed: %s\n", err.c_str());
    return 1;
  }
  auto files = vfs.list_files(prefix);
  std::printf("total=%zu\n", files.size());
  const size_t n = limit > 0 ? std::min(files.size(), limit) : files.size();
  for (size_t i = 0; i < n; ++i) std::printf("%s\n", files[i].c_str());
  return 0;
}

int cmd_list_zip(const fs::path& src, const std::string& zip_path, size_t limit) {
  shift::vfs::VirtualFileSystem vfs;
  std::string err;
  if (!mount_source(vfs, src, err)) {
    std::fprintf(stderr, "mount failed: %s\n", err.c_str());
    return 1;
  }
  std::vector<uint8_t> zbytes;
  if (!vfs.read_file(zip_path, zbytes, &err)) {
    std::fprintf(stderr, "read zip failed: %s\n", err.c_str());
    return 1;
  }
  std::vector<shift::vfs::ZipMemberInfo> members;
  if (!shift::vfs::list_zip_members_from_bytes(zbytes, members, &err)) {
    std::fprintf(stderr, "list_zip failed: %s\n", err.c_str());
    return 1;
  }
  std::printf("entries=%zu\n", members.size());
  const size_t n = limit > 0 ? std::min(members.size(), limit) : members.size();
  for (size_t i = 0; i < n; ++i) {
    const auto& e = members[i];
    std::printf("%s\tmethod=%u\tcsize=%u\tusize=%u\n", e.name.c_str(), e.method, e.compressed_size,
                e.uncompressed_size);
  }
  return 0;
}

int cmd_census_fev(const fs::path& src) {
  shift::vfs::VirtualFileSystem vfs;
  std::string err;
  if (!mount_source(vfs, src, err)) {
    std::fprintf(stderr, "mount failed: %s\n", err.c_str());
    return 1;
  }
  auto files = vfs.list_files("media/audio");
  size_t total = 0, ok = 0, fail = 0;
  for (const auto& f : files) {
    if (!ends_with_ci(f, ".fev")) continue;
    ++total;
    std::vector<uint8_t> bytes;
    if (!vfs.read_file(f, bytes, &err)) {
      std::printf("READ_FAIL %s: %s\n", f.c_str(), err.c_str());
      ++fail;
      continue;
    }
    audio::FevProject proj;
    std::string perr;
    if (audio::parse_fev(bytes, proj, &perr)) {
      ++ok;
    } else {
      ++fail;
      uint32_t ver = 0;
      if (bytes.size() >= 8) {
        ver = uint32_t(bytes[4]) | (uint32_t(bytes[5]) << 8) | (uint32_t(bytes[6]) << 16) |
              (uint32_t(bytes[7]) << 24);
      }
      std::printf("PARSE_FAIL %s (ver=0x%08X, len=%zu): %s\n", f.c_str(), ver, bytes.size(), perr.c_str());
    }
  }
  std::printf("fev_summary: total=%zu ok=%zu fail=%zu\n", total, ok, fail);
  return fail == 0 ? 0 : 1;
}

int cmd_census_ui4(const fs::path& src, bool include_gauges, bool as_json) {
  shift::vfs::VirtualFileSystem vfs;
  std::string err;
  if (!mount_source(vfs, src, err)) {
    std::fprintf(stderr, "mount failed: %s\n", err.c_str());
    return 1;
  }

  std::unordered_map<std::string, size_t> contract_counts;
  std::unordered_map<uint32_t, size_t> handler_counts;
  std::unordered_map<std::string, size_t> font_counts;
  size_t non_quad_geoms = 0;
  size_t persp_cameras = 0;
  size_t total_nodes = 0;
  size_t total_textures = 0;
  std::vector<std::string> scene_names;

  auto audit_zip = [&](const std::string& zip_vfs_path, const char* tag, size_t& ok_out, size_t& fail_out) {
    std::vector<uint8_t> zbytes;
    if (!vfs.read_file(zip_vfs_path, zbytes, &err)) {
      if (!as_json) std::printf("[%s] read failed %s: %s\n", tag, zip_vfs_path.c_str(), err.c_str());
      return;
    }
    std::vector<shift::vfs::ZipMemberInfo> entries;
    if (!shift::vfs::list_zip_members_from_bytes(zbytes, entries, &err)) {
      if (!as_json) std::printf("[%s] list_zip failed %s: %s\n", tag, zip_vfs_path.c_str(), err.c_str());
      return;
    }
    std::unordered_map<std::string, std::array<int, 3>> scenes;  // stem -> {fbf, bsg, bgf}
    for (size_t i = 0; i < entries.size(); ++i) {
      const std::string lo = lower_copy(entries[i].name);
      int slot = -1;
      if (ends_with_ci(lo, ".fbf")) slot = 0;
      else if (ends_with_ci(lo, ".bsg")) slot = 1;
      else if (ends_with_ci(lo, ".bgf")) slot = 2;
      if (slot < 0) continue;
      const std::string stem = lo.substr(0, lo.size() - 4);
      auto it = scenes.find(stem);
      if (it == scenes.end()) it = scenes.emplace(stem, std::array<int, 3>{-1, -1, -1}).first;
      it->second[slot] = int(i);
    }
    size_t shown_fails = 0;
    for (const auto& [stem, idx] : scenes) {
      if (idx[0] < 0 || idx[1] < 0) continue;
      std::vector<uint8_t> fbf, bsg, bgf;
      std::string derr;
      if (!shift::vfs::read_zip_member_from_bytes(zbytes, entries[idx[0]].name, fbf, &derr) ||
          !shift::vfs::read_zip_member_from_bytes(zbytes, entries[idx[1]].name, bsg, &derr)) {
        ++fail_out;
        if (!as_json && shown_fails++ < 15) std::printf("[%s] DECOMP_FAIL %s: %s\n", tag, stem.c_str(), derr.c_str());
        continue;
      }
      if (idx[2] >= 0) shift::vfs::read_zip_member_from_bytes(zbytes, entries[idx[2]].name, bgf, &derr);
      fh1::UiScene sc;
      std::string perr;
      const bool ok = fh1::parse_ui_fbf(fbf, sc, &perr) && fh1::parse_ui_bsg(bsg, sc, &perr) &&
                      (bgf.empty() || fh1::parse_ui_bgf(bgf, sc.bgf, &perr));
      if (ok) {
        ++ok_out;
        scene_names.push_back(std::string(tag) + ":" + stem);
        total_nodes += sc.nodes.size();
        for (const auto& g : sc.geometries) {
          if (!g.is_unit_quad) ++non_quad_geoms;
        }
        for (const auto& o : sc.objects) {
          if (o.kind == fh1::UiObjectKind::kCamera && !o.camera_orthographic) ++persp_cameras;
          if (o.kind == fh1::UiObjectKind::kText && !o.font.empty()) ++font_counts[o.font];
          if (o.kind == fh1::UiObjectKind::kTexture) ++total_textures;
        }
        for (const auto& c : sc.bgf.contracts) {
          if (!c.type.empty()) ++contract_counts[c.type];
        }
        for (const auto& a : sc.bgf.actions) {
          ++handler_counts[a.handler];
        }
      } else {
        ++fail_out;
        if (!as_json && shown_fails++ < 20) {
          uint32_t fbf_ver = fbf.size() >= 8 ? (uint32_t(fbf[4]) << 24 | uint32_t(fbf[5]) << 16 |
                                                uint32_t(fbf[6]) << 8 | uint32_t(fbf[7]))
                                             : 0;
          std::printf("[%s] PARSE_FAIL %s (fbf_len=%zu ver=%u bsg=%zu bgf=%zu): %s\n", tag, stem.c_str(), fbf.size(),
                      fbf_ver, bsg.size(), bgf.size(), perr.c_str());
        }
      }
    }
  };

  size_t ui_ok = 0, ui_fail = 0;
  audit_zip("media/ui.zip", "UI", ui_ok, ui_fail);
  size_t dg_ok = 0, dg_fail = 0;
  if (include_gauges) {
    auto dg_files = vfs.list_files("media/digitalgauges");
    for (const auto& f : dg_files) {
      if (!ends_with_ci(f, ".zip")) continue;
      audit_zip(f, "DG", dg_ok, dg_fail);
    }
  }
  if (as_json) {
    std::printf("{\n");
    std::printf("  \"ui_ok\": %zu, \"ui_fail\": %zu,\n", ui_ok, ui_fail);
    std::printf("  \"digital_gauges_ok\": %zu, \"digital_gauges_fail\": %zu,\n", dg_ok, dg_fail);
    std::printf("  \"total_nodes\": %zu, \"non_quad_geoms\": %zu, \"persp_cameras\": %zu, \"textures\": %zu,\n",
                total_nodes, non_quad_geoms, persp_cameras, total_textures);
    std::printf("  \"unique_contracts\": %zu, \"unique_handlers\": %zu, \"unique_fonts\": %zu,\n",
                contract_counts.size(), handler_counts.size(), font_counts.size());
    std::printf("  \"handlers\": {");
    bool first = true;
    for (const auto& [h, cnt] : handler_counts) {
      std::printf("%s\"0x%08X\": %zu", first ? "" : ", ", h, cnt);
      first = false;
    }
    std::printf("},\n  \"top_contracts\": {");
    std::vector<std::pair<std::string, size_t>> cv(contract_counts.begin(), contract_counts.end());
    std::sort(cv.begin(), cv.end(), [](const auto& a, const auto& b) { return a.second > b.second; });
    for (size_t i = 0; i < std::min<size_t>(cv.size(), 40); ++i) {
      std::printf("%s\"%s\": %zu", i == 0 ? "" : ", ", cv[i].first.c_str(), cv[i].second);
    }
    std::printf("}\n}\n");
  } else {
    std::printf("ui_zip_summary: ok=%zu fail=%zu\n", ui_ok, ui_fail);
    if (include_gauges) std::printf("digital_gauges_summary: ok=%zu fail=%zu\n", dg_ok, dg_fail);
    std::printf("metrics: nodes=%zu non_quad=%zu persp_cam=%zu textures=%zu contracts=%zu handlers=%zu fonts=%zu\n",
                total_nodes, non_quad_geoms, persp_cameras, total_textures, contract_counts.size(),
                handler_counts.size(), font_counts.size());
  }
  return (ui_fail == 0 && dg_fail == 0) ? 0 : 1;
}

int cmd_census_carbins(const fs::path& src, size_t max_zips) {
  shift::vfs::VirtualFileSystem vfs;
  std::string err;
  if (!mount_source(vfs, src, err)) {
    std::fprintf(stderr, "mount failed: %s\n", err.c_str());
    return 1;
  }
  auto files = vfs.list_files("media/cars");
  size_t zips = 0, total = 0, ok = 0, fail = 0, shown = 0;
  for (const auto& f : files) {
    if (!ends_with_ci(f, ".zip")) continue;
    if (max_zips > 0 && zips >= max_zips) break;
    ++zips;
    std::vector<uint8_t> zbytes;
    if (!vfs.read_file(f, zbytes, &err)) continue;
    std::vector<shift::vfs::ZipMemberInfo> entries;
    if (!shift::vfs::list_zip_members_from_bytes(zbytes, entries, &err)) continue;
    for (const auto& e : entries) {
      const std::string lo = lower_copy(e.name);
      if (!ends_with_ci(lo, ".carbin")) continue;
      if (lo.find("stripped_") != std::string::npos) continue;
      ++total;
      std::vector<uint8_t> cb;
      std::string derr;
      if (!shift::vfs::read_zip_member_from_bytes(zbytes, e.name, cb, &derr)) {
        ++fail;
        continue;
      }
      fh1::Carbin model;
      std::string perr;
      if (fh1::parse_carbin(cb, model, &perr)) {
        ++ok;
      } else {
        ++fail;
        if (shown++ < 15) {
          uint32_t w0 = cb.size() >= 4 ? (uint32_t(cb[0]) << 24 | uint32_t(cb[1]) << 16 | uint32_t(cb[2]) << 8 | cb[3])
                                       : 0;
          uint32_t w1 = cb.size() >= 8 ? (uint32_t(cb[4]) << 24 | uint32_t(cb[5]) << 16 | uint32_t(cb[6]) << 8 | cb[7])
                                       : 0;
          std::printf("CARBIN_FAIL %s:%s (len=%zu w0=%u w1=0x%08X): %s\n", f.c_str(), e.name.c_str(), cb.size(), w0,
                      w1, perr.c_str());
        }
      }
    }
  }
  std::printf("carbin_summary: zips=%zu total=%zu ok=%zu fail=%zu\n", zips, total, ok, fail);
  return fail == 0 ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
  if (argc < 3) {
    std::fprintf(stderr,
                 "usage:\n"
                 "  shift-re-tool list <root|iso> [prefix] [--limit N]\n"
                 "  shift-re-tool list-zip <root|iso> <zip_vfs_path> [--limit N]\n"
                 "  shift-re-tool extract <root|iso> <vfs_path> [--member <inner>] [--out <file>] [--hex N]\n"
                 "  shift-re-tool census-fev <root|iso>\n"
                 "  shift-re-tool census-ui4 <root|iso> [--gauges]\n"
                 "  shift-re-tool census-carbins <root|iso> [--max-zips N]\n");
    return 2;
  }
  const std::string cmd = argv[1];
  const fs::path src = argv[2];
  if (cmd == "list") {
    std::string prefix;
    size_t limit = 0;
    for (int i = 3; i < argc; ++i) {
      if (std::string_view(argv[i]) == "--limit" && i + 1 < argc) limit = std::stoull(argv[++i]);
      else prefix = argv[i];
    }
    return cmd_list(src, prefix, limit);
  }
  if (cmd == "list-zip" && argc >= 4) {
    size_t limit = 0;
    for (int i = 4; i < argc; ++i) {
      if (std::string_view(argv[i]) == "--limit" && i + 1 < argc) limit = std::stoull(argv[++i]);
    }
    return cmd_list_zip(src, argv[3], limit);
  }
  if (cmd == "extract" && argc >= 4) {
    std::string member;
    fs::path out_path;
    size_t hex_bytes = 0;
    for (int i = 4; i < argc; ++i) {
      const std::string_view a = argv[i];
      if (a == "--member" && i + 1 < argc) member = argv[++i];
      else if (a == "--out" && i + 1 < argc) out_path = argv[++i];
      else if (a == "--hex" && i + 1 < argc) hex_bytes = std::stoull(argv[++i]);
    }
    return cmd_extract(src, argv[3], member, out_path, hex_bytes);
  }
  if (cmd == "census-fev") return cmd_census_fev(src);
  if (cmd == "census-ui4") {
    bool gauges = false;
    bool as_json = false;
    for (int i = 3; i < argc; ++i) {
      if (std::string_view(argv[i]) == "--gauges") gauges = true;
      if (std::string_view(argv[i]) == "--json") as_json = true;
    }
    return cmd_census_ui4(src, gauges, as_json);
  }
  if (cmd == "census-carbins") {
    size_t max_zips = 0;
    for (int i = 3; i < argc; ++i) {
      if (std::string_view(argv[i]) == "--max-zips" && i + 1 < argc) max_zips = std::stoull(argv[++i]);
    }
    return cmd_census_carbins(src, max_zips);
  }
  std::fprintf(stderr, "unknown command: %s\n", cmd.c_str());
  return 2;
}
