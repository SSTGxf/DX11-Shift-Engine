#include "cars/strings.h"

#include <algorithm>
#include <fstream>
#include <iterator>
#include <set>
#include <utility>
#include <vector>

#include "cars/mod_merge.h"
#include "fh1data/archive.h"

namespace cars {
namespace fs = std::filesystem;
namespace {

uint32_t priority_of(const std::string& stem) {
  const auto at = lower(stem).rfind("_pri_");
  if (at == std::string::npos) return 0;
  try {
    return uint32_t(std::stoul(stem.substr(at + 5)));
  } catch (...) {
    return 0;
  }
}

// Puts every member under `prefix` (lower case, ending in '/') that is a
// `.str` file directly in it; returns the count put.
size_t put_members(fh1::Archive& archive, const std::string& prefix, fh1::StringTables& out, size_t& rejected) {
  size_t n = 0;
  for (const auto& m : archive.members()) {
    std::string name = lower(m.name);
    std::replace(name.begin(), name.end(), '\\', '/');
    if (name.size() <= prefix.size() + 4 || name.compare(0, prefix.size(), prefix) != 0) continue;
    const std::string rest = name.substr(prefix.size());
    if (rest.find('/') != std::string::npos || rest.compare(rest.size() - 4, 4, ".str") != 0) continue;
    auto r = archive.read(m);
    fh1::StringTable t;
    if (!r.ok() || !fh1::parse_string_table(r.data, t, nullptr)) {
      ++rejected;
      continue;
    }
    out.put(rest, std::move(t));
    ++n;
  }
  return n;
}

// Reads every `.str` file directly inside `dir/<lang>/` (case-insensitive
// `<lang>` subdirectory) and puts them into `out`.
size_t put_dir_members(const fs::path& dir, const std::string& lang, fh1::StringTables& out, size_t& rejected) {
  std::error_code ec;
  fs::path lang_dir;
  for (const auto& e : fs::directory_iterator(dir, ec)) {
    if (e.is_directory(ec) && lower(e.path().filename().string()) == lang) {
      lang_dir = e.path();
      break;
    }
  }
  if (lang_dir.empty()) {
    // Also check nested media/stringtables/<lang>/ or stringtables/<lang>/ inside loose offer folders.
    for (const fs::path& sub : {dir / "Media" / "StringTables", dir / "media" / "stringtables",
                                dir / "StringTables", dir / "stringtables"}) {
      if (!fs::is_directory(sub, ec)) continue;
      for (const auto& e : fs::directory_iterator(sub, ec)) {
        if (e.is_directory(ec) && lower(e.path().filename().string()) == lang) {
          lang_dir = e.path();
          break;
        }
      }
      if (!lang_dir.empty()) break;
    }
  }
  if (lang_dir.empty()) return 0;
  std::vector<fs::path> files;
  for (const auto& e : fs::directory_iterator(lang_dir, ec)) {
    if (!e.is_regular_file(ec)) continue;
    const std::string fname = lower(e.path().filename().string());
    if (fname.size() > 4 && fname.compare(fname.size() - 4, 4, ".str") == 0) files.push_back(e.path());
  }
  std::sort(files.begin(), files.end());
  size_t n = 0;
  for (const auto& fpath : files) {
    std::ifstream f(fpath, std::ios::binary);
    if (!f) {
      ++rejected;
      continue;
    }
    const std::vector<uint8_t> data((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    fh1::StringTable t;
    if (!fh1::parse_string_table(data, t, nullptr)) {
      ++rejected;
      continue;
    }
    out.put(lower(fpath.filename().string()), std::move(t));
    ++n;
  }
  return n;
}

}  // namespace

bool load_string_tables(const Install& install, fh1::StringTables& out, std::string* error,
                        const std::string& language, StringTableLoad* counts) {
  out = fh1::StringTables{};
  StringTableLoad c;
  const std::string lang = lower(language);
  auto load_lang_layer = [&](const std::string& l, bool count_stats) -> bool {
    const fs::path st_dir = install.media / "stringtables";
    const std::string want = l + ".zip";
    fs::path archive_path = st_dir / (l + ".zip");
    std::error_code ec;
    for (const auto& e : fs::directory_iterator(st_dir, ec)) {
      if (e.is_regular_file() && lower(e.path().filename().string()) == want) {
        archive_path = e.path();
        break;
      }
    }
    size_t rej = 0;
    auto disc = fh1::Archive::open(archive_path, count_stats ? error : nullptr);
    if (!disc) return false;
    const size_t n_disc = put_members(*disc, "", out, rej);
    size_t n_v4 = 0, n_pkg = 0;
    if (!install.v4_media_zip.empty()) {
      std::string why;
      if (auto v4 = fh1::Archive::open(install.v4_media_zip, &why))
        n_v4 = put_members(*v4, "stringtables/" + l + "/", out, rej);
    }
    struct StSource {
      uint32_t priority = 0;
      bool is_dir = false;
      fs::path path;
    };
    std::vector<StSource> sources;
    std::set<std::string> seen_paths;
    auto add_source = [&](uint32_t pri, bool is_dir, const fs::path& p) {
      std::string key = lower(p.lexically_normal().generic_string());
      if (seen_paths.insert(key).second) sources.push_back({pri, is_dir, p});
    };
    std::set<fs::path> folders;
    for (const auto& p : install.packages) {
      for (const auto& a : p.archives) {
        folders.insert(a.parent_path());
        if (fs::is_directory(a, ec)) {
          // Loose content folder may contain Media/StringTables/<L>/*.str directly.
          add_source(priority_of(a.filename().string()), true, a);
        }
      }
      for (const auto& mt : p.mounts) {
        if (mt.target == "media/stringtables" || mt.target == "stringtables") {
          add_source(mt.priority, mt.is_directory, mt.source);
        }
      }
    }
    for (const auto& folder : folders) {
      for (const auto& e : fs::directory_iterator(folder, ec)) {
        const std::string fname = lower(e.path().filename().string());
        if (fname.rfind("stringtables_pri_", 0) != 0) continue;
        if (e.is_regular_file(ec) && lower(e.path().extension().string()) == ".zip") {
          add_source(priority_of(e.path().stem().string()), false, e.path());
        } else if (e.is_directory(ec)) {
          add_source(priority_of(e.path().filename().string()), true, e.path());
        }
      }
    }
    std::sort(sources.begin(), sources.end(), [](const StSource& a, const StSource& b) {
      if (a.priority != b.priority) return a.priority < b.priority;
      if (a.is_dir != b.is_dir) return !a.is_dir && b.is_dir;  // loose overrides zip at equal priority
      return a.path < b.path;
    });
    for (const auto& src : sources) {
      if (src.is_dir) {
        n_pkg += put_dir_members(src.path, l, out, rej);
      } else {
        std::string why;
        if (auto a = fh1::Archive::open(src.path, &why)) {
          const size_t direct = put_members(*a, l + "/", out, rej);
          n_pkg += direct ? direct : put_members(*a, "stringtables/" + l + "/", out, rej);
        }
      }
    }
    if (count_stats) {
      c.disc = n_disc;
      c.v4 = n_v4;
      c.packages = n_pkg;
      c.rejected = rej;
    }
    return true;
  };
  // Load EN first as a per-table fallback when requesting a non-English language.
  if (lang != "en") load_lang_layer("en", false);
  if (!load_lang_layer(lang, true)) return false;
  // The enabled mods' string table patches (mod_merge.h), over everything.
  mod_merge::apply_string_patches(out, lang);
  if (counts) *counts = c;
  return true;
}

}  // namespace cars
