#include "games/fm4/fm4_module.h"

#include <sqlite3.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstring>
#include <fstream>
#include <initializer_list>
#include <set>
#include <unordered_set>
#include <utility>

#include "shift/catalog/string_table_resolver.h"

namespace shift::games::fm4 {
namespace fs = std::filesystem;

namespace {

constexpr int32_t kTitleUpdateBasePriority = 30;
constexpr int32_t kDlcBasePriority = 0;

uint32_t rd_u32_be(const uint8_t* p) {
  return (static_cast<uint32_t>(p[0]) << 24u) | (static_cast<uint32_t>(p[1]) << 16u) |
         (static_cast<uint32_t>(p[2]) << 8u) | static_cast<uint32_t>(p[3]);
}

std::string lower_ascii(std::string_view s) {
  std::string out(s);
  for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return out;
}

std::string upper_ascii(std::string_view s) {
  std::string out(s);
  for (char& c : out) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
  return out;
}

bool eq_ci(std::string_view a, std::string_view b) {
  if (a.size() != b.size()) return false;
  for (size_t i = 0; i < a.size(); ++i) {
    if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i]))) {
      return false;
    }
  }
  return true;
}

bool starts_with_ci(std::string_view s, std::string_view prefix) {
  return s.size() >= prefix.size() && eq_ci(s.substr(0, prefix.size()), prefix);
}

bool ends_with_ci(std::string_view s, std::string_view suffix) {
  return s.size() >= suffix.size() && eq_ci(s.substr(s.size() - suffix.size()), suffix);
}

bool starts_with_path_prefix(std::string_view key, std::string_view prefix) {
  if (prefix.empty()) return true;
  if (key.size() < prefix.size()) return false;
  if (key.compare(0, prefix.size(), prefix) != 0) return false;
  return key.size() == prefix.size() || key[prefix.size()] == '/';
}

bool is_stfs_magic_bytes(const uint8_t p[4]) {
  return std::memcmp(p, "CON ", 4) == 0 || std::memcmp(p, "LIVE", 4) == 0 || std::memcmp(p, "PIRS", 4) == 0;
}

bool is_zip_magic_bytes(const uint8_t p[4]) {
  return p[0] == 0x50u && p[1] == 0x4Bu && p[2] == 0x03u && p[3] == 0x04u;
}

bool read_file_magic(const fs::path& p, uint8_t out[4]) {
  std::ifstream f(p, std::ios::binary);
  return static_cast<bool>(f && f.read(reinterpret_cast<char*>(out), 4));
}

fs::path resolve_ci(const fs::path& root, std::initializer_list<std::string_view> parts) {
  std::error_code ec;
  fs::path cur = root;
  for (std::string_view part : parts) {
    if (!fs::is_directory(cur, ec)) return {};
    const fs::path direct = cur / part;
    if (fs::exists(direct, ec)) {
      cur = direct;
      continue;
    }
    fs::path matched;
    for (const auto& entry : fs::directory_iterator(cur, ec)) {
      if (eq_ci(entry.path().filename().string(), part)) {
        matched = entry.path();
        break;
      }
    }
    if (matched.empty()) return {};
    cur = std::move(matched);
  }
  return cur;
}

int32_t parse_pri_suffix(std::string_view name) {
  const std::string low = lower_ascii(name);
  const size_t pos = low.find("_pri_");
  if (pos == std::string::npos) return 0;
  size_t i = pos + 5;
  int32_t val = 0;
  bool any = false;
  while (i < low.size() && low[i] >= '0' && low[i] <= '9') {
    any = true;
    val = val * 10 + (low[i] - '0');
    if (val > 100000) return 100000;
    ++i;
  }
  return any ? val : 0;
}

bool needs_media_prefix(const shift::vfs::IMountSource& src) {
  if (!src.list_files("media").empty()) return false;
  return !src.list_files("cars").empty() || !src.list_files("tracks").empty() || !src.list_files("db").empty() ||
         !src.list_files("stringtables").empty() || !src.list_files("audio").empty() || !src.list_files("ui").empty() ||
         !src.list_files("livery").empty() || !src.list_files("wheels").empty() ||
         !src.list_files("gametunablesettings").empty();
}

// Exposes a subdirectory inside any IMountSource with `strip_prefix` removed.
class SubtreeMount final : public shift::vfs::IMountSource {
 public:
  SubtreeMount(std::shared_ptr<const shift::vfs::IMountSource> parent, std::string strip_prefix)
      : parent_(std::move(parent)), strip_prefix_(shift::vfs::normalize_vpath(strip_prefix)) {
    if (!parent_ || strip_prefix_.empty()) return;
    for (const auto& k : parent_->list_files(strip_prefix_)) {
      if (k.size() > strip_prefix_.size() + 1 && k[strip_prefix_.size()] == '/') {
        sorted_keys_.push_back(k.substr(strip_prefix_.size() + 1));
      }
    }
    std::sort(sorted_keys_.begin(), sorted_keys_.end());
  }

  std::string describe() const override {
    return parent_ ? ("subtree(" + strip_prefix_ + "):" + parent_->describe()) : "subtree:<null>";
  }

  bool exists(std::string_view normalized_rel) const override {
    return parent_ && !normalized_rel.empty() && parent_->exists(join(normalized_rel));
  }

  bool read_file(std::string_view normalized_rel, std::vector<uint8_t>& out, std::string* error) const override {
    if (!parent_) return false;
    return parent_->read_file(join(normalized_rel), out, error);
  }

  std::vector<std::string> list_files(std::string_view normalized_prefix) const override {
    std::vector<std::string> out;
    for (const auto& k : sorted_keys_) {
      if (starts_with_path_prefix(k, normalized_prefix)) out.push_back(k);
    }
    return out;
  }

  std::optional<uint64_t> file_size(std::string_view normalized_rel) const override {
    if (!parent_ || normalized_rel.empty()) return std::nullopt;
    return parent_->file_size(join(normalized_rel));
  }

  bool read_file_range(std::string_view normalized_rel, uint64_t offset, size_t length, std::vector<uint8_t>& out,
                       std::string* error) const override {
    if (!parent_) return false;
    return parent_->read_file_range(join(normalized_rel), offset, length, out, error);
  }

  size_t file_count() const { return sorted_keys_.size(); }

 private:
  std::string join(std::string_view rel) const {
    return strip_prefix_ + "/" + std::string(rel);
  }

  std::shared_ptr<const shift::vfs::IMountSource> parent_;
  std::string strip_prefix_;
  std::vector<std::string> sorted_keys_;
};

// Parses `<zip Name="..." Mount="game:\..."/>` and `<looseZip Name="..." Mount="game:\..."/>`
// from FM4 `zipmount.xml` and `tu_mount.xml`.
std::unordered_map<std::string, std::string> parse_mount_xml(std::string_view xml) {
  std::unordered_map<std::string, std::string> out;
  const std::string low = lower_ascii(xml);
  auto scan_tag = [&](std::string_view open_tok) {
    size_t pos = 0;
    while ((pos = low.find(open_tok, pos)) != std::string::npos) {
      const size_t after = pos + open_tok.size();
      if (after < low.size() && std::isalnum(static_cast<unsigned char>(low[after]))) {
        pos = after;
        continue;
      }
      const size_t end = xml.find('>', pos);
      if (end == std::string::npos) break;
      const std::string_view tag_orig = xml.substr(pos, end - pos);
      const std::string_view tag_low(low.data() + pos, end - pos);
      pos = end + 1;

      auto extract_attr = [&](std::string_view attr_low) -> std::string {
        size_t a = 0;
        while ((a = tag_low.find(attr_low, a)) != std::string::npos) {
          if (a > 0 && std::isalnum(static_cast<unsigned char>(tag_low[a - 1]))) {
            a += attr_low.size();
            continue;
          }
          size_t q = a + attr_low.size();
          while (q < tag_orig.size() && std::isspace(static_cast<unsigned char>(tag_orig[q]))) ++q;
          if (q >= tag_orig.size() || tag_orig[q] != '=') {
            a += attr_low.size();
            continue;
          }
          ++q;
          while (q < tag_orig.size() && std::isspace(static_cast<unsigned char>(tag_orig[q]))) ++q;
          if (q >= tag_orig.size() || (tag_orig[q] != '"' && tag_orig[q] != '\'')) {
            a += attr_low.size();
            continue;
          }
          const char quote = tag_orig[q++];
          const size_t qend = tag_orig.find(quote, q);
          if (qend == std::string::npos) return {};
          return std::string(tag_orig.substr(q, qend - q));
        }
        return {};
      };

      const std::string name = shift::vfs::normalize_vpath(extract_attr("name"));
      std::string mount = extract_attr("mount");
      if (name.empty() || mount.empty()) continue;
      if (mount.size() >= 6 && eq_ci(std::string_view(mount).substr(0, 5), "game:") &&
          (mount[5] == '\\' || mount[5] == '/')) {
        mount = mount.substr(6);
      } else if (mount.size() >= 5 && eq_ci(std::string_view(mount).substr(0, 5), "game:")) {
        mount = mount.substr(5);
      }
      out[name] = shift::vfs::normalize_vpath(mount);
    }
  };
  scan_tag("<zip");
  scan_tag("<loosezip");
  return out;
}

bool looks_like_stfs_zip_member(std::string_view rel, size_t total_members) {
  if (total_members <= 32u) return true;
  const size_t slash = rel.rfind('/');
  const std::string_view base = (slash == std::string_view::npos) ? rel : rel.substr(slash + 1);
  if (base.empty()) return false;
  if (base.find('.') == std::string_view::npos) return true;
  if (base.size() >= 2 && std::tolower(static_cast<unsigned char>(base[0])) == 't' &&
      std::tolower(static_cast<unsigned char>(base[1])) == 'u') {
    return true;
  }
  return ends_with_ci(base, ".stfs") || ends_with_ci(base, ".pkg") || ends_with_ci(base, ".bin");
}

bool is_fm4_title_update_stfs(const shift::vfs::StfsMount& stfs) {
  if (stfs.content_type() == Fm4GameModule::kStfsContentTypeTitleUpdate) return true;
  return stfs.exists("disc001/media.zip") || stfs.exists("disc001/default.xexp");
}

// Mounts a verified FM4 (Title ID 0x4D530910) STFS package and all its nested
// ZIP / DLCZips / tu_mount.xml / zipmount.xml overlays into `vfs`.
bool mount_fm4_stfs_package(shift::vfs::VirtualFileSystem& vfs, std::shared_ptr<shift::vfs::StfsMount> stfs,
                            std::optional<shift::vfs::MountLayer> forced_layer, Fm4MountStats& stats) {
  if (!stfs) return false;
  if (stfs->title_id() != shift::kTitleIdFm4) return false;
  if (stfs->content_type() == Fm4GameModule::kStfsContentTypeAvatarAward) return false;

  const bool is_tu =
      (forced_layer && *forced_layer == shift::vfs::MountLayer::kTitleUpdate) || is_fm4_title_update_stfs(*stfs);
  const shift::vfs::MountLayer layer =
      forced_layer ? *forced_layer : (is_tu ? shift::vfs::MountLayer::kTitleUpdate : shift::vfs::MountLayer::kDlc);
  const int32_t base_pri = is_tu ? kTitleUpdateBasePriority : kDlcBasePriority;

  size_t mounted_files = stfs->file_count();
  std::string pack_name = stfs->display_name();
  if (pack_name.empty()) pack_name = stfs->describe();

  vfs.mount(stfs, layer, base_pri);

  // 1. Title Update nested `disc001/media.zip` (FM4 TU layout) or root `media.zip`.
  auto mount_nested_media_zip = [&](std::string_view zip_rel, int32_t pri) {
    if (!stfs->exists(zip_rel)) return;
    auto mzip = shift::vfs::NestedZipMount::open(stfs, std::string(zip_rel), nullptr);
    if (!mzip) return;

    // Parse optional `tu_mount.xml` inside media.zip for companion looseZip overlays
    // (e.g., `Media\tracks\LeMans\patch_bin.zip` under `disc001/`).
    std::vector<uint8_t> tu_xml;
    if (mzip->exists("tu_mount.xml") && mzip->read_file("tu_mount.xml", tu_xml, nullptr)) {
      const auto loose_map =
          parse_mount_xml(std::string_view(reinterpret_cast<const char*>(tu_xml.data()), tu_xml.size()));
      for (const auto& [src_rel, mount_target] : loose_map) {
        std::string resolved;
        if (stfs->exists(src_rel)) {
          resolved = src_rel;
        } else if (stfs->exists("disc001/" + src_rel)) {
          resolved = "disc001/" + src_rel;
        }
        if (!resolved.empty()) {
          if (auto lzip = shift::vfs::NestedZipMount::open(stfs, resolved, nullptr)) {
            mounted_files += lzip->member_count();
            vfs.mount(std::move(lzip), layer, pri + 1, mount_target);
          }
        }
      }
    }

    const std::string prefix = needs_media_prefix(*mzip) ? "media" : "";
    mounted_files += mzip->member_count();
    vfs.mount(std::move(mzip), layer, pri, prefix);
  };

  mount_nested_media_zip("disc001/media.zip", base_pri + 1);
  mount_nested_media_zip("media.zip", base_pri + 1);

  // 2. ForzaTech `media/dlczips/` overlays (primary `*_pri_65.zip`, `zipmount.xml`
  //    secondary ZIPs & loose directories, and `media/dlczips/<pack>/media/...`).
  const auto dlc_files = stfs->list_files("media/dlczips");
  if (!dlc_files.empty()) {
    std::unordered_map<std::string, std::string> zip_mount_map;
    std::vector<uint8_t> xml_bytes;
    if (stfs->exists("media/dlczips/zipmount.xml") &&
        stfs->read_file("media/dlczips/zipmount.xml", xml_bytes, nullptr)) {
      zip_mount_map =
          parse_mount_xml(std::string_view(reinterpret_cast<const char*>(xml_bytes.data()), xml_bytes.size()));
    }

    std::set<std::string> loose_dirs;
    constexpr std::string_view kDlcPrefix = "media/dlczips/";
    for (const auto& rel : dlc_files) {
      if (rel.size() <= kDlcPrefix.size() || rel.compare(0, kDlcPrefix.size(), kDlcPrefix) != 0) continue;
      const std::string_view tail = std::string_view(rel).substr(kDlcPrefix.size());
      const size_t slash = tail.find('/');
      if (slash == std::string_view::npos) {
        if (ends_with_ci(tail, ".zip")) {
          if (auto nzip = shift::vfs::NestedZipMount::open(stfs, rel, nullptr)) {
            const int32_t pri = base_pri + parse_pri_suffix(tail);
            auto mit = zip_mount_map.find(std::string(tail));
            std::string mount_prefix;
            if (mit != zip_mount_map.end()) {
              mount_prefix = mit->second;
            } else if (needs_media_prefix(*nzip)) {
              mount_prefix = "media";
            }
            mounted_files += nzip->member_count();
            vfs.mount(std::move(nzip), layer, pri, mount_prefix);
          }
        }
      } else {
        loose_dirs.emplace(tail.substr(0, slash));
      }
    }

    for (const auto& pack_dir : loose_dirs) {
      const std::string sub_root = std::string(kDlcPrefix) + pack_dir;
      auto mit = zip_mount_map.find(pack_dir);
      const bool mapped_in_xml = (mit != zip_mount_map.end());
      bool has_media_child = false;
      if (!mapped_in_xml) {
        const std::string media_probe = sub_root + "/media";
        has_media_child = !stfs->list_files(media_probe).empty();
      }
      if (mapped_in_xml || has_media_child) {
        auto sub = std::make_shared<SubtreeMount>(stfs, sub_root);
        if (sub->file_count() > 0) {
          const int32_t pri = base_pri + parse_pri_suffix(pack_dir);
          const std::string mount_prefix = mapped_in_xml ? mit->second : std::string{};
          mounted_files += sub->file_count();
          vfs.mount(std::move(sub), layer, pri, mount_prefix);
        }
      }
    }
  }

  if (layer == shift::vfs::MountLayer::kTitleUpdate) {
    stats.tu_mounted = true;
  } else if (layer == shift::vfs::MountLayer::kInstallDisc2) {
    stats.disc2_mounted = true;
  } else {
    ++stats.dlc_packages_mounted;
    stats.dlc_files_mounted += mounted_files;
    stats.mounted_pack_names.push_back(std::move(pack_name));
  }
  return true;
}

bool mount_fm4_zip_wrapper(shift::vfs::VirtualFileSystem& vfs, const fs::path& zip_path,
                           std::optional<shift::vfs::MountLayer> forced_layer, Fm4MountStats& stats,
                           bool allow_loose_fallback, std::string* error) {
  auto zip = shift::vfs::ZipArchiveMount::open(zip_path, error);
  if (!zip) return false;

  const auto members = zip->list_files("");
  size_t stfs_mounted = 0;
  for (const auto& rel : members) {
    if (!looks_like_stfs_zip_member(rel, members.size())) continue;
    std::vector<uint8_t> raw;
    if (!zip->read_file(rel, raw, nullptr)) continue;
    if (raw.size() < 0x03B0u || !is_stfs_magic_bytes(raw.data())) continue;
    auto buf = std::make_shared<std::vector<uint8_t>>(std::move(raw));
    if (auto stfs = shift::vfs::StfsMount::open_buffer(std::move(buf), rel, nullptr)) {
      if (mount_fm4_stfs_package(vfs, std::move(stfs), forced_layer, stats)) {
        ++stfs_mounted;
      }
    }
  }

  if (stfs_mounted > 0) return true;
  if (!allow_loose_fallback || zip->member_count() == 0) return false;

  const shift::vfs::MountLayer layer = forced_layer ? *forced_layer : shift::vfs::MountLayer::kDlc;
  const std::string prefix = needs_media_prefix(*zip) ? "media" : "";
  const size_t cnt = zip->member_count();
  const std::string label = zip_path.filename().string();
  vfs.mount(std::move(zip), layer, layer == shift::vfs::MountLayer::kTitleUpdate ? kTitleUpdateBasePriority : 0,
            prefix);
  if (layer == shift::vfs::MountLayer::kTitleUpdate) {
    stats.tu_mounted = true;
  } else {
    ++stats.dlc_packages_mounted;
    stats.dlc_files_mounted += cnt;
    stats.mounted_pack_names.push_back(label);
  }
  return true;
}

size_t scan_and_mount_stfs_tree(shift::vfs::VirtualFileSystem& vfs, const fs::path& root,
                                std::optional<shift::vfs::MountLayer> forced_layer, bool skip_media_subdir,
                                Fm4MountStats& stats) {
  std::error_code ec;
  if (root.empty() || !fs::exists(root, ec)) return 0;

  if (fs::is_regular_file(root, ec)) {
    uint8_t magic[4]{};
    if (!read_file_magic(root, magic)) return 0;
    if (is_stfs_magic_bytes(magic)) {
      if (auto stfs = shift::vfs::StfsMount::open(root, nullptr)) {
        return mount_fm4_stfs_package(vfs, std::move(stfs), forced_layer, stats) ? 1u : 0u;
      }
      return 0;
    }
    if (is_zip_magic_bytes(magic) || eq_ci(root.extension().string(), ".zip")) {
      return mount_fm4_zip_wrapper(vfs, root, forced_layer, stats, /*allow_loose_fallback=*/true, nullptr) ? 1u : 0u;
    }
    return 0;
  }

  if (!fs::is_directory(root, ec)) return 0;

  std::vector<fs::path> candidates;
  for (auto it = fs::recursive_directory_iterator(root, fs::directory_options::skip_permission_denied, ec);
       !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
    std::error_code fec;
    if (skip_media_subdir && it->is_directory(fec) && eq_ci(it->path().filename().string(), "media")) {
      it.disable_recursion_pending();
      continue;
    }
    if (!it->is_regular_file(fec)) continue;
    const uint64_t fsz = fs::file_size(it->path(), fec);
    if (fec || fsz < 22u) continue;
    candidates.push_back(it->path());
  }
  std::sort(candidates.begin(), candidates.end(),
            [](const fs::path& a, const fs::path& b) { return a.generic_string() < b.generic_string(); });

  size_t mounted = 0;
  for (const auto& p : candidates) {
    std::error_code fec;
    const uint64_t fsz = fs::file_size(p, fec);
    uint8_t magic[4]{};
    if (fec || !read_file_magic(p, magic)) continue;
    if (fsz >= 0x03B0u && is_stfs_magic_bytes(magic)) {
      if (auto stfs = shift::vfs::StfsMount::open(p, nullptr)) {
        if (mount_fm4_stfs_package(vfs, std::move(stfs), forced_layer, stats)) {
          ++mounted;
        }
      }
    } else if (eq_ci(p.extension().string(), ".zip") && is_zip_magic_bytes(magic)) {
      if (mount_fm4_zip_wrapper(vfs, p, forced_layer, stats, /*allow_loose_fallback=*/false, nullptr)) {
        ++mounted;
      }
    }
  }
  return mounted;
}

bool looks_like_extracted_disc1(const fs::path& dir) {
  std::error_code ec;
  if (!fs::is_directory(dir, ec)) return false;
  return fs::is_regular_file(resolve_ci(dir, {"media", "db", "gamedb.slt"}), ec) ||
         fs::is_regular_file(resolve_ci(dir, {"db", "gamedb.slt"}), ec) ||
         fs::is_regular_file(resolve_ci(dir, {"default.xex"}), ec) ||
         fs::is_directory(resolve_ci(dir, {"media", "tracks"}), ec) ||
         fs::is_directory(resolve_ci(dir, {"media", "cars"}), ec) ||
         fs::is_directory(resolve_ci(dir, {"tracks"}), ec) || fs::is_directory(resolve_ci(dir, {"cars"}), ec);
}

bool directory_has_fm4_stfs(const fs::path& dir) {
  std::error_code ec;
  if (!fs::is_directory(dir, ec)) return false;
  size_t files_checked = 0;
  for (auto it = fs::recursive_directory_iterator(dir, fs::directory_options::skip_permission_denied, ec);
       !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
    if (it.depth() > 4) {
      it.disable_recursion_pending();
      continue;
    }
    std::error_code fec;
    if (!it->is_regular_file(fec)) continue;
    if (++files_checked > 512u) break;
    const uint64_t fsz = fs::file_size(it->path(), fec);
    if (fec || fsz < 0x03B0u) continue;
    uint8_t magic[4]{};
    if (!read_file_magic(it->path(), magic) || !is_stfs_magic_bytes(magic)) continue;
    if (auto stfs = shift::vfs::StfsMount::open(it->path(), nullptr)) {
      if (stfs->title_id() == shift::kTitleIdFm4 &&
          stfs->content_type() != Fm4GameModule::kStfsContentTypeAvatarAward) {
        return true;
      }
    }
  }
  return false;
}

// ---- SQLite helpers for DB overlay collection & standalone Fm4DlcCatalog ----

struct DbOverlayCandidate {
  std::string vpath;
  bool is_merge_sqlite = false;
  bool has_numeric_prefix = false;
  uint64_t numeric_prefix = 0;
};

std::vector<DbOverlayCandidate> collect_db_overlays(const shift::vfs::VirtualFileSystem& vfs) {
  std::set<std::string> seen;
  std::vector<DbOverlayCandidate> overlays;
  auto collect_from = [&](std::string_view prefix) {
    for (const auto& vpath : vfs.list_files(prefix)) {
      if (!seen.insert(vpath).second) continue;
      const size_t slash = vpath.rfind('/');
      const std::string_view base =
          (slash == std::string::npos) ? std::string_view(vpath) : std::string_view(vpath).substr(slash + 1);
      const bool is_merge = ends_with_ci(base, "_merge.slt") || ends_with_ci(base, "_patch.slt");
      const bool is_sql = ends_with_ci(base, ".sql");
      if (!is_merge && !is_sql) continue;

      DbOverlayCandidate c;
      c.vpath = vpath;
      c.is_merge_sqlite = is_merge;
      size_t idx = 0;
      uint64_t num = 0;
      while (idx < base.size() && base[idx] >= '0' && base[idx] <= '9') {
        c.has_numeric_prefix = true;
        num = num * 10u + static_cast<uint64_t>(base[idx] - '0');
        ++idx;
      }
      c.numeric_prefix = num;
      overlays.push_back(std::move(c));
    }
  };

  collect_from("media/db");
  collect_from("content");

  std::sort(overlays.begin(), overlays.end(), [](const DbOverlayCandidate& a, const DbOverlayCandidate& b) {
    if (a.is_merge_sqlite != b.is_merge_sqlite) return a.is_merge_sqlite;
    if (a.has_numeric_prefix != b.has_numeric_prefix) return a.has_numeric_prefix;
    if (a.has_numeric_prefix && a.numeric_prefix != b.numeric_prefix) return a.numeric_prefix < b.numeric_prefix;
    return a.vpath < b.vpath;
  });
  return overlays;
}

std::string quote_sql_id(std::string_view id) {
  std::string out = "\"";
  for (char c : id) {
    if (c == '"') {
      out += "\"\"";
    } else {
      out.push_back(c);
    }
  }
  out.push_back('"');
  return out;
}

bool deserialize_sqlite_schema(sqlite3* db, const char* schema, std::span<const uint8_t> bytes, std::string* error) {
  if (bytes.empty()) {
    if (error) *error = "empty SQLite buffer";
    return false;
  }
  auto* copy = static_cast<unsigned char*>(sqlite3_malloc64(bytes.size()));
  if (!copy) {
    if (error) *error = "sqlite3_malloc64 failed";
    return false;
  }
  std::memcpy(copy, bytes.data(), bytes.size());
  const int rc = sqlite3_deserialize(db, schema, copy, static_cast<sqlite3_int64>(bytes.size()),
                                     static_cast<sqlite3_int64>(bytes.size()),
                                     SQLITE_DESERIALIZE_FREEONCLOSE | SQLITE_DESERIALIZE_RESIZEABLE);
  if (rc != SQLITE_OK) {
    if (error) *error = std::string("sqlite3_deserialize: ") + sqlite3_errmsg(db);
    return false;
  }
  return true;
}

std::vector<std::string> sqlite_list_tables(sqlite3* db, std::string_view schema) {
  std::vector<std::string> out;
  sqlite3_stmt* st = nullptr;
  const std::string sql =
      "SELECT name FROM " + quote_sql_id(schema) + ".sqlite_master WHERE type='table' ORDER BY name";
  if (sqlite3_prepare_v2(db, sql.c_str(), -1, &st, nullptr) != SQLITE_OK) return out;
  while (sqlite3_step(st) == SQLITE_ROW) {
    const unsigned char* t = sqlite3_column_text(st, 0);
    if (t) out.emplace_back(reinterpret_cast<const char*>(t));
  }
  sqlite3_finalize(st);
  return out;
}

std::string sqlite_table_ddl(sqlite3* db, std::string_view schema, std::string_view table) {
  std::string ddl;
  sqlite3_stmt* st = nullptr;
  const std::string sql =
      "SELECT sql FROM " + quote_sql_id(schema) + ".sqlite_master WHERE type='table' AND name=?";
  if (sqlite3_prepare_v2(db, sql.c_str(), -1, &st, nullptr) == SQLITE_OK) {
    sqlite3_bind_text(st, 1, table.data(), static_cast<int>(table.size()), SQLITE_TRANSIENT);
    if (sqlite3_step(st) == SQLITE_ROW) {
      const unsigned char* t = sqlite3_column_text(st, 0);
      if (t) ddl = reinterpret_cast<const char*>(t);
    }
    sqlite3_finalize(st);
  }
  return ddl;
}

std::vector<std::string> sqlite_table_columns(sqlite3* db, std::string_view schema, std::string_view table) {
  std::vector<std::string> out;
  sqlite3_stmt* st = nullptr;
  const std::string sql = "PRAGMA " + quote_sql_id(schema) + ".table_info(" + quote_sql_id(table) + ")";
  if (sqlite3_prepare_v2(db, sql.c_str(), -1, &st, nullptr) != SQLITE_OK) return out;
  while (sqlite3_step(st) == SQLITE_ROW) {
    const unsigned char* t = sqlite3_column_text(st, 1);
    if (t) out.emplace_back(reinterpret_cast<const char*>(t));
  }
  sqlite3_finalize(st);
  return out;
}

std::string col_text(sqlite3_stmt* st, int idx) {
  if (idx < 0) return {};
  const unsigned char* t = sqlite3_column_text(st, idx);
  return t ? reinterpret_cast<const char*>(t) : std::string{};
}

int64_t col_i64(sqlite3_stmt* st, int idx, int64_t fallback = 0) {
  if (idx < 0 || sqlite3_column_type(st, idx) == SQLITE_NULL) return fallback;
  return sqlite3_column_int64(st, idx);
}

double col_f64(sqlite3_stmt* st, int idx, double fallback = 0.0) {
  if (idx < 0 || sqlite3_column_type(st, idx) == SQLITE_NULL) return fallback;
  return sqlite3_column_double(st, idx);
}

// Splits a SQL script into individual statements on top-level ';', respecting single quotes.
std::vector<std::string> split_sql_statements(std::string_view sql) {
  std::vector<std::string> out;
  std::string cur;
  bool in_quote = false;
  for (size_t i = 0; i < sql.size(); ++i) {
    const char c = sql[i];
    if (c == '\'') {
      cur.push_back(c);
      if (in_quote && i + 1 < sql.size() && sql[i + 1] == '\'') {
        cur.push_back(sql[++i]);
      } else {
        in_quote = !in_quote;
      }
      continue;
    }
    if (!in_quote && c == ';') {
      const size_t first = cur.find_first_not_of(" \t\r\n");
      if (first != std::string::npos) out.push_back(cur.substr(first));
      cur.clear();
      continue;
    }
    cur.push_back(c);
  }
  const size_t first = cur.find_first_not_of(" \t\r\n");
  if (first != std::string::npos) out.push_back(cur.substr(first));
  return out;
}

int32_t normalize_fm4_pi(double raw_pi, int32_t class_id) {
  if (raw_pi > 0.0 && raw_pi <= 1.0) {
    return std::clamp(static_cast<int32_t>(std::lround(raw_pi * 1000.0)), 100, 999);
  }
  if (raw_pi > 1.0) {
    return std::clamp(static_cast<int32_t>(std::lround(raw_pi)), 100, 999);
  }
  switch (class_id) {
    case 0: return 175;
    case 1: return 250;
    case 2: return 325;
    case 3: return 400;
    case 4: return 475;
    case 5: return 550;
    case 6: return 650;
    case 7: return 750;
    case 8: return 850;
    case 9: return 950;
    default: return 500;
  }
}

double normalize_fm4_weight_kg(double raw_weight) {
  if (raw_weight <= 0.0) return 1420.0;
  if (raw_weight < 50.0) return raw_weight * 100.0;
  return raw_weight;
}

std::string make_name_from_code(std::string_view code) {
  const std::string u = upper_ascii(code);
  static const std::array<std::pair<const char*, const char*>, 45> kMakes{{
      {"POR", "Porsche"},       {"VIP", "SRT"},           {"DOD", "Dodge"},          {"FER", "Ferrari"},
      {"LAM", "Lamborghini"},   {"BMW", "BMW"},           {"AUD", "Audi"},           {"MER", "Mercedes-Benz"},
      {"FOR", "Ford"},          {"CHE", "Chevrolet"},     {"AST", "Aston Martin"},   {"ALF", "Alfa Romeo"},
      {"PAG", "Pagani"},        {"MCL", "McLaren"},       {"KOE", "Koenigsegg"},     {"BUG", "Bugatti"},
      {"RUF", "RUF"},           {"MAZ", "Mazda"},         {"HON", "Honda"},          {"NIS", "Nissan"},
      {"TOY", "Toyota"},        {"SUB", "Subaru"},        {"MIT", "Mitsubishi"},     {"HYU", "Hyundai"},
      {"VW", "Volkswagen"},     {"JAG", "Jaguar"},        {"LOT", "Lotus"},          {"MAS", "Maserati"},
      {"LEX", "Lexus"},         {"SHE", "Shelby"},        {"PON", "Pontiac"},        {"BUI", "Buick"},
      {"CHR", "Chrysler"},      {"CAD", "Cadillac"},      {"GMC", "GMC"},            {"AMC", "AMC"},
      {"HOL", "Holden"},        {"HEN", "Hennessey"},     {"NOB", "Noble"},          {"TES", "Tesla"},
      {"VOL", "Volvo"},         {"PEU", "Peugeot"},       {"REN", "Renault"},        {"CIT", "Citroen"},
      {"SCI", "Scion"},
  }};
  for (const auto& [k, v] : kMakes) {
    if (u == k) return v;
  }
  return std::string(code);
}

std::string friendly_track_name(std::string_view media_name) {
  const std::string lo = lower_ascii(media_name);
  if (lo == "physicstrack") return "Benchmark High Speed Ring";
  if (lo == "soccer") return "Top Gear Soccer Field";
  if (lo == "bernesealps") return "Bernese Alps";
  if (lo == "topgear") return "Top Gear Test Track";
  if (lo == "hockenheim") return "Hockenheimring";
  if (lo == "lemans") return "Circuit de la Sarthe";
  if (lo == "indianapolis") return "Indianapolis Motor Speedway";
  if (lo == "infineon") return "Infineon Raceway";
  if (lo == "lagunaseca") return "Mazda Raceway Laguna Seca";
  if (lo == "homespace") return "Forza Motorsport 4 Homespace";
  return std::string(media_name);
}

struct ParsedMediaName {
  std::string make_code;
  std::string make_name;
  std::string model;
  int32_t year = 2012;
};

ParsedMediaName parse_car_media_name(std::string_view media_name) {
  ParsedMediaName out;
  const size_t first_us = media_name.find('_');
  if (first_us == std::string_view::npos) {
    out.make_code = upper_ascii(media_name.substr(0, std::min<size_t>(3u, media_name.size())));
    out.make_name = make_name_from_code(out.make_code);
    out.model = std::string(media_name);
    return out;
  }
  out.make_code = upper_ascii(media_name.substr(0, first_us));
  out.make_name = make_name_from_code(out.make_code);

  const size_t last_us = media_name.rfind('_');
  if (last_us > first_us && last_us + 1 < media_name.size()) {
    const std::string_view tail = media_name.substr(last_us + 1);
    if (tail.size() == 2 && std::isdigit(static_cast<unsigned char>(tail[0])) &&
        std::isdigit(static_cast<unsigned char>(tail[1]))) {
      const int yy = (tail[0] - '0') * 10 + (tail[1] - '0');
      out.year = (yy >= 30) ? (1900 + yy) : (2000 + yy);
      out.model = std::string(media_name.substr(first_us + 1, last_us - first_us - 1));
    } else {
      out.model = std::string(media_name.substr(first_us + 1));
    }
  } else {
    out.model = std::string(media_name.substr(first_us + 1));
  }
  std::replace(out.model.begin(), out.model.end(), '_', ' ');
  return out;
}

int32_t class_id_for_pi(int32_t pi) {
  if (pi <= 200) return 0;
  if (pi <= 275) return 1;
  if (pi <= 350) return 2;
  if (pi <= 425) return 3;
  if (pi <= 500) return 4;
  if (pi <= 600) return 5;
  if (pi <= 700) return 6;
  if (pi <= 800) return 7;
  if (pi <= 875) return 8;
  if (pi <= 998) return 9;
  return 10;
}

}  // namespace

// ---- FM4 `.carbin` header & part probe ----

bool probe_fm4_carbin(std::span<const uint8_t> data, Fm4CarbinHeaderInfo& out, std::string* error) {
  out = Fm4CarbinHeaderInfo{};
  if (data.size() < 64u) {
    if (error) *error = "FM4 carbin buffer too small";
    return false;
  }

  out.kind = rd_u32_be(data.data());

  // Validate canonical 24-byte ForzaTech carbin footer (1, 0, 1, 0, 1, 0).
  const uint8_t* f = data.data() + data.size() - 24u;
  out.valid_footer = (rd_u32_be(f + 0) == 1u && rd_u32_be(f + 4) == 0u && rd_u32_be(f + 8) == 1u &&
                      rd_u32_be(f + 12) == 0u && rd_u32_be(f + 16) == 1u && rd_u32_be(f + 20) == 0u);

  // Scan 4-byte aligned offsets for the canonical draw-list block (4, 4, lods, 2*lods lists, 1).
  size_t part_count_off = 0;
  bool found_dl = false;
  for (size_t off = 0; off + 20u <= data.size(); off += 4u) {
    if (rd_u32_be(data.data() + off) != 4u || rd_u32_be(data.data() + off + 4u) != 4u) continue;
    const uint32_t lods = rd_u32_be(data.data() + off + 8u);
    if (lods == 0u || lods > 8u) continue;
    size_t p = off + 12u;
    bool ok = true;
    for (uint32_t k = 0; k < lods * 2u; ++k) {
      if (p + 4u > data.size()) {
        ok = false;
        break;
      }
      const uint32_t cnt = rd_u32_be(data.data() + p);
      if (cnt > 4096u || p + 4u + static_cast<size_t>(cnt) * 4u > data.size()) {
        ok = false;
        break;
      }
      p += 4u + static_cast<size_t>(cnt) * 4u;
    }
    if (!ok || p + 8u > data.size()) continue;
    if (rd_u32_be(data.data() + p) != 1u) continue;
    const uint32_t pcnt = rd_u32_be(data.data() + p + 4u);
    if (pcnt > 512u) continue;
    out.draw_list_lods = lods;
    out.part_count = pcnt;
    part_count_off = p + 4u;
    found_dl = true;
    break;
  }

  if (!found_dl) {
    if (error) *error = "FM4 carbin draw-list block not found";
    return false;
  }

  if (out.part_count > 0u) {
    size_t q = part_count_off + 4u;
    if (q + 4u + 36u + 28u + 4u > data.size()) {
      if (error) *error = "FM4 carbin truncated inside part 0 header";
      return false;
    }
    out.first_part_marker = rd_u32_be(data.data() + q);
    q += 4u + 36u + 28u;  // marker + 9x f32 bounds + 28B unk1

    const uint32_t rec_cnt = rd_u32_be(data.data() + q);
    q += 4u;
    if (rec_cnt > 65536u || q + static_cast<size_t>(rec_cnt) * 16u + 8u > data.size()) {
      if (error) *error = "FM4 carbin part 0 records out of bounds";
      return false;
    }
    q += static_cast<size_t>(rec_cnt) * 16u + 4u;  // records + 4B unk2

    const uint32_t short_cnt = rd_u32_be(data.data() + q);
    q += 4u;
    if (short_cnt > 131072u || q + static_cast<size_t>(short_cnt) * 2u + 13u > data.size()) {
      if (error) *error = "FM4 carbin part 0 shorts out of bounds";
      return false;
    }
    q += static_cast<size_t>(short_cnt) * 2u;

    if (out.first_part_marker == 5u) {
      q += 12u;  // 12B unk3 (FM4 / FH1 / FH2)
      const uint8_t name_len = data[q++];
      if (q + name_len + 12u > data.size()) {
        if (error) *error = "FM4 carbin part 0 name/pool out of bounds";
        return false;
      }
      out.first_part_name.assign(reinterpret_cast<const char*>(data.data() + q), name_len);
      q += name_len;
      out.first_part_version = rd_u32_be(data.data() + q);
      q += 4u;
      out.first_lod_vertex_count = static_cast<int32_t>(rd_u32_be(data.data() + q));
      out.first_lod_vertex_stride = rd_u32_be(data.data() + q + 4u);
    }
  }

  return true;
}

// ---- Standalone Fm4DlcCatalog ----

bool Fm4DlcCatalog::load_from_vfs(const shift::vfs::VirtualFileSystem& vfs, std::string* error) {
  schema_ = shift::catalog::CatalogSchemaInfo{};
  schema_.detected_profile = "fm4";
  schema_.has_digital_gauges = true;
  schema_.has_event_buckets = true;
  makes_.clear();
  cars_.clear();
  tracks_.clear();
  events_.clear();
  car_by_id_.clear();
  car_by_media_.clear();
  make_by_id_.clear();
  track_by_id_.clear();

  // 1. Load LSB2 localization tables (StringTables_pri_*.zip & loose .str) for clean names.
  shift::catalog::StringTableResolver strings;
  (void)strings.load_from_vfs(vfs, "EN");

  // 2. Consolidate all mounted `*_merge.slt`, `*_patch.slt`, and `*.sql` overlays into
  //    a private in-memory SQLite database.
  sqlite3* db = nullptr;
  if (sqlite3_open(":memory:", &db) != SQLITE_OK) {
    if (error) *error = db ? sqlite3_errmsg(db) : "sqlite3_open failed";
    if (db) sqlite3_close(db);
    return false;
  }

  std::unordered_map<std::string, std::string> main_tables;  // lower -> exact
  std::unordered_map<std::string, std::vector<std::string>> main_cols;
  auto refresh_main_schema = [&]() {
    main_tables.clear();
    main_cols.clear();
    for (const auto& t : sqlite_list_tables(db, "main")) {
      const std::string low = lower_ascii(t);
      main_tables[low] = t;
      main_cols[low] = sqlite_table_columns(db, "main", t);
    }
  };

  const auto overlays = collect_db_overlays(vfs);
  std::vector<uint8_t> bytes;
  for (const auto& ov : overlays) {
    bytes.clear();
    if (!vfs.read_file(ov.vpath, bytes, nullptr)) continue;

    if (ov.is_merge_sqlite) {
      if (sqlite3_exec(db, "ATTACH DATABASE ':memory:' AS dlc_ov", nullptr, nullptr, nullptr) != SQLITE_OK) continue;
      auto detach = [&]() { sqlite3_exec(db, "DETACH DATABASE dlc_ov", nullptr, nullptr, nullptr); };
      if (!deserialize_sqlite_schema(db, "dlc_ov", bytes, nullptr)) {
        detach();
        continue;
      }

      refresh_main_schema();
      const auto patch_tables = sqlite_list_tables(db, "dlc_ov");
      for (const auto& pt : patch_tables) {
        const std::string low = lower_ascii(pt);
        if (main_tables.find(low) == main_tables.end()) {
          const std::string ddl = sqlite_table_ddl(db, "dlc_ov", pt);
          if (ddl.empty()) continue;
          if (sqlite3_exec(db, ddl.c_str(), nullptr, nullptr, nullptr) != SQLITE_OK) continue;
          main_tables[low] = pt;
          main_cols[low] = sqlite_table_columns(db, "main", pt);
        }

        const auto patch_cols = sqlite_table_columns(db, "dlc_ov", pt);
        std::unordered_set<std::string> main_col_set;
        for (const auto& c : main_cols[low]) main_col_set.insert(lower_ascii(c));

        std::vector<std::string> common;
        for (const auto& c : patch_cols) {
          if (main_col_set.count(lower_ascii(c))) common.push_back(c);
        }
        if (common.empty()) continue;

        std::string col_list;
        for (size_t i = 0; i < common.size(); ++i) {
          if (i) col_list += ", ";
          col_list += quote_sql_id(common[i]);
        }
        const std::string copy_sql = "INSERT OR REPLACE INTO main." + quote_sql_id(main_tables[low]) + " (" +
                                     col_list + ") SELECT " + col_list + " FROM dlc_ov." + quote_sql_id(pt);
        (void)sqlite3_exec(db, copy_sql.c_str(), nullptr, nullptr, nullptr);
      }
      detach();
      schema_.patches_applied.push_back(ov.vpath);
    } else {
      size_t start = 0;
      if (bytes.size() >= 3 && bytes[0] == 0xEFu && bytes[1] == 0xBBu && bytes[2] == 0xBFu) start = 3;
      size_t len = bytes.size() - start;
      while (len > 0 && bytes[start + len - 1] == 0u) --len;
      const std::string_view sql_text(reinterpret_cast<const char*>(bytes.data() + start), len);
      // Execute statement-by-statement so TU patches targeting base-disc-only tables
      // (e.g. PlayerLevelDef) never abort standalone DLC catalog loading.
      bool any_ok = false;
      for (const auto& stmt : split_sql_statements(sql_text)) {
        if (sqlite3_exec(db, stmt.c_str(), nullptr, nullptr, nullptr) == SQLITE_OK) {
          any_ok = true;
        }
      }
      if (any_ok) schema_.patches_applied.push_back(ov.vpath);
    }
  }

  refresh_main_schema();
  schema_.table_count = main_tables.size();

  // Helper for column-adaptive queries on merged SQLite tables.
  struct ColPick {
    std::unordered_map<std::string, std::string> avail;
    std::vector<std::string> cols;
    std::unordered_map<std::string, int> idx_map;

    explicit ColPick(const std::vector<std::string>& available) {
      for (const auto& c : available) avail[lower_ascii(c)] = c;
    }

    int pick(std::initializer_list<std::string_view> names) {
      for (std::string_view n : names) {
        const std::string lo = lower_ascii(n);
        auto it = avail.find(lo);
        if (it == avail.end()) continue;
        if (auto ex = idx_map.find(lo); ex != idx_map.end()) return ex->second;
        const int idx = static_cast<int>(cols.size());
        cols.push_back(it->second);
        idx_map[lo] = idx;
        return idx;
      }
      return -1;
    }

    std::string select_list() const {
      std::string s;
      for (size_t i = 0; i < cols.size(); ++i) {
        if (i) s += ", ";
        s += quote_sql_id(cols[i]);
      }
      return s;
    }
  };

  // 3a. List_CarMake
  if (auto it = main_tables.find("list_carmake"); it != main_tables.end()) {
    ColPick cp(main_cols["list_carmake"]);
    const int c_id = cp.pick({"ID", "Id"});
    const int c_name = cp.pick({"DisplayName", "Name"});
    const int c_code = cp.pick({"ManufacturerCode"});
    const int c_country = cp.pick({"CountryID"});
    const int c_icon = cp.pick({"IconPath"});
    if (!cp.cols.empty()) {
      const std::string q = "SELECT " + cp.select_list() + " FROM " + quote_sql_id(it->second);
      sqlite3_stmt* st = nullptr;
      if (sqlite3_prepare_v2(db, q.c_str(), -1, &st, nullptr) == SQLITE_OK) {
        while (sqlite3_step(st) == SQLITE_ROW) {
          shift::catalog::CatalogMake m;
          m.id = col_i64(st, c_id);
          m.manufacturer_code = col_text(st, c_code);
          const std::string raw_name = col_text(st, c_name);
          const std::string fallback =
              m.manufacturer_code.empty() ? std::string("Make") : make_name_from_code(m.manufacturer_code);
          if (auto resolved = strings.resolve(raw_name); resolved && !resolved->empty()) {
            m.display_name = *resolved;
          } else if (!raw_name.empty() && !shift::catalog::StringTableResolver::is_unresolved_key(raw_name)) {
            m.display_name = raw_name;
          } else {
            m.display_name = fallback;
          }
          m.country_id = col_i64(st, c_country);
          m.icon_path = col_text(st, c_icon);
          make_by_id_[m.id] = makes_.size();
          makes_.push_back(std::move(m));
        }
        sqlite3_finalize(st);
      }
    }
  }

  // 3b. Data_Car
  if (auto it = main_tables.find("data_car"); it != main_tables.end()) {
    ColPick cp(main_cols["data_car"]);
    const int c_id = cp.pick({"Id", "ID"});
    const int c_make = cp.pick({"MakeID"});
    const int c_year = cp.pick({"Year"});
    const int c_disp = cp.pick({"DisplayName"});
    const int c_short = cp.pick({"ModelShort"});
    const int c_media = cp.pick({"MediaName"});
    const int c_cls = cp.pick({"ClassID"});
    const int c_cost = cp.pick({"BaseCost"});
    const int c_pi = cp.pick({"PerformanceIndex"});
    const int c_drive = cp.pick({"DriveTypeID"});
    const int c_region = cp.pick({"RegionID"});
    const int c_country = cp.pick({"CountryID"});
    const int c_wheel = cp.pick({"StockWheelID"});
    const int c_gauge = cp.pick({"GaugeID"});
    const int c_weight = cp.pick({"CurbWeight"});
    const int c_sel = cp.pick({"IsSelectable"});
    const int c_drv = cp.pick({"IsDrivable"});
    const int c_uni = cp.pick({"IsUnicorn"});
    const int c_liv = cp.pick({"HasLivery"});
    const int c_rliv = cp.pick({"HasRaceLivery"});
    if (!cp.cols.empty()) {
      const std::string q = "SELECT " + cp.select_list() + " FROM " + quote_sql_id(it->second);
      sqlite3_stmt* st = nullptr;
      if (sqlite3_prepare_v2(db, q.c_str(), -1, &st, nullptr) == SQLITE_OK) {
        while (sqlite3_step(st) == SQLITE_ROW) {
          shift::catalog::CatalogCar c;
          c.id = col_i64(st, c_id);
          c.make_id = col_i64(st, c_make);
          c.year = static_cast<int32_t>(col_i64(st, c_year));
          c.media_name = col_text(st, c_media);
          const std::string raw_disp = col_text(st, c_disp);
          const std::string raw_short = col_text(st, c_short);
          std::string make_disp;
          if (auto mit = make_by_id_.find(c.make_id); mit != make_by_id_.end()) {
            make_disp = makes_[mit->second].display_name;
          } else if (!c.media_name.empty()) {
            const auto parsed = parse_car_media_name(c.media_name);
            make_disp = parsed.make_name;
          }
          c.display_name = strings.resolve_car_name(raw_disp, c.media_name, make_disp);
          if (auto sh = strings.resolve(raw_short); sh && !sh->empty()) {
            c.model_short = *sh;
          } else if (!raw_short.empty() && !shift::catalog::StringTableResolver::is_unresolved_key(raw_short)) {
            c.model_short = raw_short;
          } else {
            c.model_short = parse_car_media_name(c.media_name).model;
          }
          c.class_id = static_cast<int32_t>(col_i64(st, c_cls));
          c.base_cost = static_cast<int32_t>(col_i64(st, c_cost));
          c.performance_index = normalize_fm4_pi(col_f64(st, c_pi), c.class_id);
          c.drive_type_id = static_cast<int32_t>(col_i64(st, c_drive, 2));
          c.region_id = static_cast<int32_t>(col_i64(st, c_region));
          c.country_id = static_cast<int32_t>(col_i64(st, c_country));
          c.stock_wheel_id = col_i64(st, c_wheel);
          c.gauge_id = col_i64(st, c_gauge);
          c.curb_weight = normalize_fm4_weight_kg(col_f64(st, c_weight));
          c.selectable = col_i64(st, c_sel, 1) != 0;
          c.drivable = col_i64(st, c_drv, 1) != 0;
          c.unicorn = col_i64(st, c_uni, 0) != 0;
          c.has_livery = col_i64(st, c_liv, 0) != 0;
          c.race_livery = col_i64(st, c_rliv, 0) != 0;
          cars_.push_back(std::move(c));
        }
        sqlite3_finalize(st);
      }
    }
  }

  // 3c. Tracks
  if (auto it = main_tables.find("tracks"); it != main_tables.end()) {
    ColPick cp(main_cols["tracks"]);
    const int c_id = cp.pick({"id", "Id", "ID"});
    const int c_disp = cp.pick({"DisplayName"});
    const int c_short = cp.pick({"ShortDisplayName"});
    const int c_media = cp.pick({"MediaName"});
    const int c_rib = cp.pick({"RibbonIndex"});
    const int c_rev = cp.pick({"ReverseIndex"});
    const int c_len = cp.pick({"Length"});
    const int c_act = cp.pick({"Active"});
    const int c_home = cp.pick({"IsHomespace"});
    const int c_isrev = cp.pick({"IsReverse"});
    if (!cp.cols.empty()) {
      const std::string q = "SELECT " + cp.select_list() + " FROM " + quote_sql_id(it->second);
      sqlite3_stmt* st = nullptr;
      if (sqlite3_prepare_v2(db, q.c_str(), -1, &st, nullptr) == SQLITE_OK) {
        while (sqlite3_step(st) == SQLITE_ROW) {
          shift::catalog::CatalogTrack t;
          t.id = col_i64(st, c_id);
          t.media_name = col_text(st, c_media);
          const std::string fallback = friendly_track_name(t.media_name);
          t.display_name = strings.resolve_track_or_event_name(col_text(st, c_disp), fallback);
          t.short_name = strings.resolve_track_or_event_name(col_text(st, c_short), fallback);
          t.ribbon_index = static_cast<int32_t>(col_i64(st, c_rib));
          t.reverse_index = static_cast<int32_t>(col_i64(st, c_rev, -1));
          t.length_meters = col_f64(st, c_len);
          t.active = col_i64(st, c_act, 1) != 0;
          t.is_homespace = col_i64(st, c_home, 0) != 0;
          t.is_reverse = col_i64(st, c_isrev, 0) != 0;
          tracks_.push_back(std::move(t));
        }
        sqlite3_finalize(st);
      }
    }
  }

  // 3d. Events + EventRestrictions
  std::unordered_map<int64_t, size_t> event_by_id;
  if (auto it = main_tables.find("events"); it != main_tables.end()) {
    ColPick cp(main_cols["events"]);
    const int c_id = cp.pick({"Id", "ID"});
    const int c_name = cp.pick({"Name", "ShortName"});
    const int c_lvl = cp.pick({"Level"});
    const int c_ct = cp.pick({"CareerTypeId"});
    const int c_nr = cp.pick({"NumberOfRaces"});
    const int c_nd = cp.pick({"NumberOfDrivers"});
    const int c_cash = cp.pick({"CashPrize"});
    const int c_tcls = cp.pick({"TargetClass"});
    const int c_dlc = cp.pick({"IsDLC"});
    if (!cp.cols.empty()) {
      const std::string q = "SELECT " + cp.select_list() + " FROM " + quote_sql_id(it->second);
      sqlite3_stmt* st = nullptr;
      if (sqlite3_prepare_v2(db, q.c_str(), -1, &st, nullptr) == SQLITE_OK) {
        while (sqlite3_step(st) == SQLITE_ROW) {
          shift::catalog::CatalogEvent e;
          e.id = col_i64(st, c_id);
          e.name = strings.resolve_track_or_event_name(col_text(st, c_name), "FM4 Event #" + std::to_string(e.id));
          e.level = static_cast<int32_t>(col_i64(st, c_lvl));
          e.career_type_id = static_cast<int32_t>(col_i64(st, c_ct));
          e.number_of_races = static_cast<int32_t>(col_i64(st, c_nr, 1));
          e.number_of_drivers = static_cast<int32_t>(col_i64(st, c_nd, 11));
          e.cash_prize = static_cast<int32_t>(col_i64(st, c_cash));
          e.target_class = static_cast<int32_t>(col_i64(st, c_tcls));
          e.is_dlc = col_i64(st, c_dlc, 1) != 0;
          event_by_id[e.id] = events_.size();
          events_.push_back(std::move(e));
        }
        sqlite3_finalize(st);
      }
    }
  }

  if (auto it = main_tables.find("eventrestrictions"); it != main_tables.end()) {
    ColPick cp(main_cols["eventrestrictions"]);
    const int c_eid = cp.pick({"EventID", "EventId"});
    const int c_bkt = cp.pick({"BucketId", "BucketID"});
    const int c_val = cp.pick({"Value"});
    const auto rules = shift::data::restriction_rules_fm4();
    if (c_eid >= 0 && c_val >= 0) {
      const std::string q = "SELECT " + cp.select_list() + " FROM " + quote_sql_id(it->second);
      sqlite3_stmt* st = nullptr;
      if (sqlite3_prepare_v2(db, q.c_str(), -1, &st, nullptr) == SQLITE_OK) {
        while (sqlite3_step(st) == SQLITE_ROW) {
          const int64_t eid = col_i64(st, c_eid);
          const int64_t bkt = (c_bkt >= 0) ? col_i64(st, c_bkt, 0) : 0;
          const std::string val = col_text(st, c_val);
          ++schema_.restriction_rows_total;
          const auto dec = shift::data::decode_restriction_value(val, rules);
          if (dec.ok()) {
            ++schema_.restriction_rows_decoded;
            if (auto eit = event_by_id.find(eid);
                eit != event_by_id.end() && bkt >= 0 && bkt < shift::data::kRestrictionBuckets) {
              events_[eit->second].restrictions.buckets[static_cast<size_t>(bkt)] = dec.set;
            }
          }
        }
        sqlite3_finalize(st);
      }
    }
  }

  sqlite3_close(db);

  // 4. Ensure every car make referenced by cars_ exists in makes_, and synthesize
  //    clean catalog entries for every VFS-discovered car & track not covered by SQLite.
  std::unordered_map<std::string, int64_t> make_id_by_code;
  int64_t next_make_id = 10000;
  for (const auto& m : makes_) {
    if (!m.manufacturer_code.empty()) make_id_by_code[upper_ascii(m.manufacturer_code)] = m.id;
    next_make_id = std::max(next_make_id, m.id + 1);
  }

  auto ensure_make = [&](std::string_view code, int64_t preferred_id = 0) -> int64_t {
    if (preferred_id > 0 && make_by_id_.count(preferred_id)) return preferred_id;
    const std::string ucode = upper_ascii(code);
    if (!ucode.empty()) {
      if (auto it = make_id_by_code.find(ucode); it != make_id_by_code.end()) return it->second;
    }
    shift::catalog::CatalogMake m;
    m.id = (preferred_id > 0) ? preferred_id : next_make_id++;
    m.manufacturer_code = ucode;
    m.display_name = ucode.empty() ? std::string("Forza") : make_name_from_code(ucode);
    make_by_id_[m.id] = makes_.size();
    if (!ucode.empty()) make_id_by_code[ucode] = m.id;
    makes_.push_back(std::move(m));
    return makes_.back().id;
  };

  for (auto& c : cars_) {
    if (c.make_id <= 0 || !make_by_id_.count(c.make_id)) {
      const auto parsed = parse_car_media_name(c.media_name);
      c.make_id = ensure_make(parsed.make_code, c.make_id);
    }
  }

  rebuild_indices();

  Fm4GameModule probe_mod;
  int64_t next_car_id = 50000;
  for (const auto& c : cars_) next_car_id = std::max(next_car_id, c.id + 1);

  for (const auto& car_media : probe_mod.discover_cars(vfs)) {
    if (car_by_media_.count(lower_ascii(car_media))) continue;
    const auto parsed = parse_car_media_name(car_media);
    shift::catalog::CatalogCar c;
    c.id = next_car_id++;
    c.make_id = ensure_make(parsed.make_code);
    c.year = parsed.year;
    c.media_name = car_media;
    c.model_short = parsed.model;
    c.display_name = parsed.make_name + " " + parsed.model;
    c.performance_index = 550;
    c.class_id = class_id_for_pi(c.performance_index);
    c.base_cost = 65000;
    c.drive_type_id = shift::data::kDriveRwd;
    c.curb_weight = 1420.0;
    c.selectable = true;
    c.drivable = true;
    cars_.push_back(std::move(c));
  }

  std::unordered_set<std::string> known_tracks;
  int64_t next_track_id = 50000;
  for (const auto& t : tracks_) {
    if (!t.media_name.empty()) known_tracks.insert(lower_ascii(t.media_name));
    next_track_id = std::max(next_track_id, t.id + 1);
  }

  for (const auto& track_media : probe_mod.discover_tracks(vfs)) {
    const std::string lo = lower_ascii(track_media);
    if (known_tracks.count(lo)) continue;
    shift::catalog::CatalogTrack t;
    t.id = next_track_id++;
    t.media_name = track_media;
    t.display_name = friendly_track_name(track_media);
    t.short_name = t.display_name;
    t.ribbon_index = 0;
    t.reverse_index = -1;
    t.length_meters = 3200.0;
    t.active = true;
    t.is_homespace = (lo == "homespace");
    tracks_.push_back(std::move(t));
    known_tracks.insert(lo);
  }

  rebuild_indices();
  return true;
}

void Fm4DlcCatalog::rebuild_indices() {
  car_by_id_.clear();
  car_by_media_.clear();
  make_by_id_.clear();
  track_by_id_.clear();

  for (size_t i = 0; i < makes_.size(); ++i) make_by_id_[makes_[i].id] = i;
  for (size_t i = 0; i < cars_.size(); ++i) {
    car_by_id_[cars_[i].id] = i;
    if (!cars_[i].media_name.empty()) car_by_media_[lower_ascii(cars_[i].media_name)] = i;
  }
  for (size_t i = 0; i < tracks_.size(); ++i) track_by_id_[tracks_[i].id] = i;
}

const shift::catalog::CatalogCar* Fm4DlcCatalog::find_car(int64_t id) const {
  auto it = car_by_id_.find(id);
  return it == car_by_id_.end() ? nullptr : &cars_[it->second];
}

const shift::catalog::CatalogCar* Fm4DlcCatalog::find_car_by_media(std::string_view media_name) const {
  auto it = car_by_media_.find(lower_ascii(media_name));
  return it == car_by_media_.end() ? nullptr : &cars_[it->second];
}

const shift::catalog::CatalogMake* Fm4DlcCatalog::find_make(int64_t id) const {
  auto it = make_by_id_.find(id);
  return it == make_by_id_.end() ? nullptr : &makes_[it->second];
}

const shift::catalog::CatalogTrack* Fm4DlcCatalog::find_track(int64_t id) const {
  auto it = track_by_id_.find(id);
  return it == track_by_id_.end() ? nullptr : &tracks_[it->second];
}

// ---- Fm4GameModule ----

Fm4GameModule::Fm4GameModule()
    : desc_(make_fm4_descriptor()),
      layout_(ft360::forza360_layout_fm4()),
      rules_(shift::data::restriction_rules_fm4()) {
  // Align layout fields with empirical Stage-0 census (FORMAT-FM4-CENSUS.md).
  layout_.db_rel_path = "media/db/gamedb.slt";
  layout_.cars_dir = "media/cars";
  layout_.tracks_dir = "media/tracks";
  layout_.expected_fpvs_version = 0x1Bu;
  layout_.expected_fev_version = 0x4000u;
}

WorldSpawn Fm4GameModule::default_spawn() const {
  return WorldSpawn{
      "bernese_grid", "Bernese Alps — Festival Circuit", 0.0, 1.0, 0.0, 0.0, 0,
  };
}

std::vector<WorldSpawn> Fm4GameModule::named_spawns() const {
  return {
      default_spawn(),
      WorldSpawn{"benchmark_grid", "Benchmark High Speed Ring — Layout A", 0.0, 1.0, 0.0, 0.0, 0},
      WorldSpawn{"topgear_grid", "Top Gear Test Track — Full Circuit", 0.0, 1.0, 0.0, 0.0, 0},
      WorldSpawn{"hockenheim_grid", "Hockenheimring — Full Circuit", 0.0, 1.0, 0.0, 0.0, 0},
  };
}

bool Fm4GameModule::matches_directory(const fs::path& game_root) const {
  std::error_code ec;
  if (fs::is_directory(game_root, ec)) {
    if (fs::is_directory(resolve_ci(game_root, {"media", "tracks", "bernesealps"}), ec) ||
        fs::is_directory(resolve_ci(game_root, {"media", "tracks", "topgear"}), ec) ||
        fs::is_directory(resolve_ci(game_root, {"media", "tracks", "hockenheim"}), ec) ||
        fs::is_directory(resolve_ci(game_root, {"media", "tracks", "physicstrack"}), ec) ||
        fs::is_directory(resolve_ci(game_root, {"tracks", "bernesealps"}), ec)) {
      return true;
    }
    return directory_has_fm4_stfs(game_root);
  }
  if (fs::is_regular_file(game_root, ec)) {
    uint8_t magic[4]{};
    if (read_file_magic(game_root, magic) && is_stfs_magic_bytes(magic)) {
      auto stfs = shift::vfs::StfsMount::open(game_root, nullptr);
      return stfs && stfs->title_id() == shift::kTitleIdFm4 &&
             stfs->content_type() != kStfsContentTypeAvatarAward;
    }
    if (eq_ci(game_root.extension().string(), ".iso")) {
      auto iso = shift::vfs::XisoMount::open(game_root, nullptr);
      return iso && (iso->exists("media/tracks/bernesealps/bin.zip") || iso->exists("media/tracks/topgear/bin.zip") ||
                     iso->exists("media/tracks/hockenheim/bin.zip"));
    }
  }
  return false;
}

bool Fm4GameModule::mount_content(shift::vfs::VirtualFileSystem& vfs, const fs::path& primary_root,
                                  const fs::path* disc2_path, const fs::path* tu_path, const fs::path* dlc_dir,
                                  const fs::path* state_root, Fm4MountStats* out_stats, std::string* error) const {
  Fm4MountStats stats{};
  std::error_code ec;

  // 1. Primary root: Disc 1 (XISO / extracted folder) OR standalone FM4 STFS / DLC / TU directory/file.
  if (!primary_root.empty()) {
    if (!fs::exists(primary_root, ec)) {
      if (error) *error = "FM4 primary_root does not exist: " + primary_root.string();
      return false;
    }

    if (fs::is_regular_file(primary_root, ec)) {
      uint8_t magic[4]{};
      if (!read_file_magic(primary_root, magic)) {
        if (error) *error = "cannot read FM4 primary file: " + primary_root.string();
        return false;
      }
      if (is_stfs_magic_bytes(magic)) {
        auto stfs = shift::vfs::StfsMount::open(primary_root, error);
        if (!stfs) return false;
        if (stfs->title_id() != shift::kTitleIdFm4) {
          if (error) *error = "STFS package Title ID does not match FM4 (0x4D530910)";
          return false;
        }
        if (!mount_fm4_stfs_package(vfs, std::move(stfs), std::nullopt, stats)) {
          if (error) *error = "FM4 STFS package contains no mountable game content";
          return false;
        }
      } else if (is_zip_magic_bytes(magic) || eq_ci(primary_root.extension().string(), ".zip")) {
        if (!mount_fm4_zip_wrapper(vfs, primary_root, std::nullopt, stats, /*allow_loose_fallback=*/true, error)) {
          return false;
        }
      } else {
        auto iso = shift::vfs::XisoMount::open(primary_root, error);
        if (!iso) return false;
        vfs.mount(std::move(iso), shift::vfs::MountLayer::kBaseDisc);
        stats.disc1_mounted = true;
      }
    } else if (fs::is_directory(primary_root, ec)) {
      const bool has_disc1 = looks_like_extracted_disc1(primary_root);
      if (has_disc1) {
        auto m = shift::vfs::DirectoryMount::open(primary_root, error);
        if (!m) return false;
        const std::string prefix = eq_ci(primary_root.filename().string(), "media") ? "media" : "";
        vfs.mount(std::move(m), shift::vfs::MountLayer::kBaseDisc, 0, prefix);
        stats.disc1_mounted = true;
      }
      // Also scan recursively for FM4 STFS DLC / TU packages (supporting standalone DLC/TU folders!).
      (void)scan_and_mount_stfs_tree(vfs, primary_root, std::nullopt, /*skip_media_subdir=*/has_disc1, stats);
    }
  }

  // 2. Optional Disc 2 (XISO / STFS folder / loose directory) at MountLayer::kInstallDisc2 (20).
  if (disc2_path && !disc2_path->empty() && fs::exists(*disc2_path, ec)) {
    size_t d2_pkgs = 0;
    if (fs::is_directory(*disc2_path, ec)) {
      const size_t fm4_stfs = scan_and_mount_stfs_tree(vfs, *disc2_path, shift::vfs::MountLayer::kInstallDisc2,
                                                       /*skip_media_subdir=*/false, stats);
      if (fm4_stfs > 0) {
        stats.disc2_mounted = true;
      } else if (shift::vfs::mount_disc2_stfs_directory_or_iso(vfs, *disc2_path, shift::vfs::MountPriority::kDisc2,
                                                               &d2_pkgs, nullptr)) {
        stats.disc2_mounted = true;
      }
    } else {
      if (shift::vfs::mount_disc2_stfs_directory_or_iso(vfs, *disc2_path, shift::vfs::MountPriority::kDisc2, &d2_pkgs,
                                                        nullptr)) {
        stats.disc2_mounted = true;
      }
    }
  }

  // 3. Optional Title Update (STFS / ZIP / directory) at MountLayer::kTitleUpdate (30).
  if (tu_path && !tu_path->empty() && fs::exists(*tu_path, ec)) {
    const size_t n = scan_and_mount_stfs_tree(vfs, *tu_path, shift::vfs::MountLayer::kTitleUpdate,
                                              /*skip_media_subdir=*/false, stats);
    if (n == 0 && fs::is_directory(*tu_path, ec)) {
      if (auto dir = shift::vfs::DirectoryMount::open(*tu_path, nullptr)) {
        const std::string prefix =
            (eq_ci(tu_path->filename().string(), "media") || needs_media_prefix(*dir)) ? "media" : "";
        if (dir->file_count() > 0) {
          vfs.mount(std::move(dir), shift::vfs::MountLayer::kTitleUpdate, kTitleUpdateBasePriority - 1, prefix);
          stats.tu_mounted = true;
        }
      }
    }
  }

  // 4. Optional DLC directory / package at MountLayer::kDlc (40).
  if (dlc_dir && !dlc_dir->empty() && fs::exists(*dlc_dir, ec)) {
    (void)scan_and_mount_stfs_tree(vfs, *dlc_dir, shift::vfs::MountLayer::kDlc, /*skip_media_subdir=*/false, stats);
  }

  // 5. Optional state_root overlays (`updates/`, `dlc/`, `mods/`).
  if (state_root && !state_root->empty() && fs::is_directory(*state_root, ec)) {
    const fs::path updates_dir = *state_root / "updates";
    if (fs::is_directory(updates_dir, ec)) {
      (void)scan_and_mount_stfs_tree(vfs, updates_dir, shift::vfs::MountLayer::kTitleUpdate,
                                     /*skip_media_subdir=*/false, stats);
    }
    const fs::path state_dlc_dir = *state_root / "dlc";
    if (fs::is_directory(state_dlc_dir, ec)) {
      (void)scan_and_mount_stfs_tree(vfs, state_dlc_dir, shift::vfs::MountLayer::kDlc, /*skip_media_subdir=*/false,
                                     stats);
    }
    const fs::path mods_dir = *state_root / "mods";
    if (fs::is_directory(mods_dir, ec)) {
      if (auto mods = shift::vfs::DirectoryMount::open(mods_dir, nullptr)) {
        vfs.mount(std::move(mods), shift::vfs::MountLayer::kUserMod);
      }
    }
  }

  if (!stats.disc1_mounted && !stats.disc2_mounted && !stats.tu_mounted && stats.dlc_packages_mounted == 0u) {
    if (error && error->empty()) {
      *error = "no FM4 disc, Title Update, or DLC packages (Title ID 0x4D530910) were found to mount";
    }
    return false;
  }

  stats.cars_discovered = discover_cars(vfs).size();
  stats.tracks_discovered = discover_tracks(vfs).size();
  last_mount_stats_ = stats;
  if (out_stats) *out_stats = stats;
  return true;
}

std::unique_ptr<shift::catalog::IRacingCatalog> Fm4GameModule::open_catalog(const shift::vfs::VirtualFileSystem& vfs,
                                                                            std::string* error) const {
  // Base Disc 1 path: load `media/db/gamedb.slt` via ForzaSqliteCatalog and apply
  // all mounted FM4 DLC / TU `*_merge.slt`, `*_patch.slt`, and `*.sql` overlays.
  if (vfs.exists(layout_.db_rel_path)) {
    auto catalog = std::make_unique<shift::catalog::ForzaSqliteCatalog>();
    if (!catalog->load_from_vfs(vfs, layout_, error)) return nullptr;

    const auto overlays = collect_db_overlays(vfs);
    if (!overlays.empty()) {
      std::vector<uint8_t> bytes;
      for (const auto& ov : overlays) {
        bytes.clear();
        if (!vfs.read_file(ov.vpath, bytes, error)) return nullptr;
        if (ov.is_merge_sqlite) {
          if (!catalog->apply_merge_sqlite(bytes, ov.vpath, error, /*auto_refresh=*/false)) return nullptr;
        } else {
          size_t start = 0;
          if (bytes.size() >= 3 && bytes[0] == 0xEFu && bytes[1] == 0xBBu && bytes[2] == 0xBFu) start = 3;
          size_t len = bytes.size() - start;
          while (len > 0 && bytes[start + len - 1] == 0u) --len;
          const std::string_view sql_text(reinterpret_cast<const char*>(bytes.data() + start), len);
          if (!sql_text.empty() && !catalog->apply_sql_patch(sql_text, ov.vpath, error, /*auto_refresh=*/false)) {
            return nullptr;
          }
        }
      }
      if (!catalog->refresh(error)) return nullptr;
    }
    return catalog;
  }

  // Standalone DLC/TU path: synthesize Fm4DlcCatalog from mounted `*_merge.slt`,
  // `*.sql`, `LSB2` string tables, and VFS-discovered cars & tracks.
  auto dlc_cat = std::make_unique<Fm4DlcCatalog>();
  if (!dlc_cat->load_from_vfs(vfs, error)) return nullptr;
  return dlc_cat;
}

world::WorldManifest Fm4GameModule::circuit_manifest(std::string_view track_name, std::string_view ribbon) const {
  const std::string_view effective_track = track_name.empty() ? std::string_view("BerneseAlps") : track_name;
  const std::string_view effective_ribbon = ribbon.empty() ? std::string_view("ribbon_00") : ribbon;
  const std::string tlo = lower_ascii(effective_track);
  const std::string rlo = lower_ascii(effective_ribbon);

  std::string rib_num = "00";
  if (const size_t us = rlo.rfind('_'); us != std::string::npos && us + 1 < rlo.size()) {
    rib_num = rlo.substr(us + 1);
  }

  world::WorldManifest m;
  m.game_id = "fm4";  // selects world::SkyLightingKind::kMultiTodIbl in world::create_sky_lighting_model()
  m.world_name = tlo;
  m.ribbon_name = rlo;
  m.kind = world::WorldKind::kCircuit;
  // CircuitTrackBackend automatically falls back to loose `media/tracks/<tlo>/bin/*`
  // mounted from Launch Track Pack (`PhysicsTrack_pri_65.zip`, `Soccer_pri_65.zip`) when `bin.zip` is absent.
  m.bin_zip_vpath = "media/tracks/" + tlo + "/bin.zip";
  m.col_vpath = "media/tracks/" + tlo + "/" + rlo + "/" + tlo + "_track_" + rib_num + ".col";
  m.pvs_vpath = "media/tracks/" + tlo + "/" + rlo + "/" + tlo + "_" + rib_num + ".pvs";
  m.pvsz_lookup_vpath = "media/tracks/" + tlo + "/" + rlo + "/pvszlookup_" + rib_num + ".dat";
  m.filename_map_vpath = "media/tracks/" + tlo + "/" + rlo + "/filenamemap_" + rib_num + ".dat";
  m.track_settings_vpath = "media/tracks/" + tlo + "/tracksettings.xml";
  m.cubemap_vpath = "media/tracks/" + tlo + "/staticcarcubemap.xpr";
  m.crowd_vpath = "media/tracks/" + tlo + "/" + rlo + "/" + tlo + "_track_" + rib_num + ".crowd";
  m.mlp_stem = std::string(effective_track) + "_" + rib_num;
  return m;
}

world::WorldManifest Fm4GameModule::showroom_manifest(std::string_view room) const {
  const std::string_view target = room.empty() ? std::string_view("Homespace") : room;
  world::WorldManifest m = circuit_manifest(target, "ribbon_00");
  m.is_showroom = true;
  m.default_spawn = {0.0f, 0.2f, 0.0f};
  m.default_heading_rad = 0.0f;
  return m;
}

std::vector<std::string> Fm4GameModule::discover_cars(const shift::vfs::VirtualFileSystem& vfs) const {
  constexpr std::string_view kPrefix = "media/cars/";
  std::set<std::string> cars;

  for (const auto& vpath : vfs.list_files("media/cars")) {
    if (vpath.size() <= kPrefix.size() || !starts_with_ci(vpath, kPrefix)) continue;
    const std::string_view tail = std::string_view(vpath).substr(kPrefix.size());
    const size_t slash = tail.find('/');
    if (slash == std::string_view::npos) {
      // Disc-packed `media/cars/<car>.zip`
      if (ends_with_ci(tail, ".zip") && tail.size() > 4u) {
        const std::string name(tail.substr(0, tail.size() - 4u));
        if (!eq_ci(name, "shared") && !ends_with_ci(name, "_slod")) {
          cars.insert(name);
        }
      }
    } else {
      // DLC unpacked `media/cars/<car>/<file>`
      const std::string_view dir = tail.substr(0, slash);
      const std::string_view member = tail.substr(slash + 1);
      if (dir.empty() || eq_ci(dir, "shared") || ends_with_ci(dir, "_slod")) continue;
      if (ends_with_ci(member, ".carbin") || eq_ci(member, "carattribs.xml")) {
        cars.emplace(dir);
      }
    }
  }

  return {cars.begin(), cars.end()};
}

std::vector<std::string> Fm4GameModule::discover_tracks(const shift::vfs::VirtualFileSystem& vfs) const {
  constexpr std::string_view kPrefix = "media/tracks/";
  std::set<std::string> tracks;

  for (const auto& vpath : vfs.list_files("media/tracks")) {
    if (vpath.size() <= kPrefix.size() || !starts_with_ci(vpath, kPrefix)) continue;
    const std::string_view tail = std::string_view(vpath).substr(kPrefix.size());
    const size_t slash = tail.find('/');
    if (slash == std::string_view::npos) continue;
    const std::string_view track = tail.substr(0, slash);
    const std::string_view rest = tail.substr(slash + 1);
    if (track.empty()) continue;

    // Require full playable track artifacts (`bin.zip`, `.col`, or `.pvs`) so
    // Title Update partial patch directories (e.g. LeMans `.pvspatch` only) are
    // not mistaken for standalone playable tracks when Disc 1 is absent.
    if (eq_ci(rest, "bin.zip") || ends_with_ci(rest, ".col") || ends_with_ci(rest, ".pvs")) {
      tracks.emplace(track);
    }
  }

  return {tracks.begin(), tracks.end()};
}

std::vector<std::string> Fm4GameModule::discover_autovista_slods(const shift::vfs::VirtualFileSystem& vfs) const {
  constexpr std::string_view kPrefix = "media/cars/";
  std::set<std::string> slods;

  for (const auto& vpath : vfs.list_files("media/cars")) {
    if (vpath.size() <= kPrefix.size() || !starts_with_ci(vpath, kPrefix)) continue;
    const std::string_view tail = std::string_view(vpath).substr(kPrefix.size());
    const size_t slash = tail.find('/');
    if (slash == std::string_view::npos) continue;
    const std::string_view dir = tail.substr(0, slash);
    const std::string_view member = tail.substr(slash + 1);
    if (!ends_with_ci(dir, "_slod")) continue;
    if (ends_with_ci(member, ".carbin")) {
      slods.emplace(dir);
    }
  }

  return {slods.begin(), slods.end()};
}

void register_fm4_module(shift::TitleRegistry& registry) {
  registry.register_module(std::make_unique<Fm4GameModule>());
}

}  // namespace shift::games::fm4
