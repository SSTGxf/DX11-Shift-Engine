#include "setup/title_fingerprint.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <set>
#include <sstream>

#include "setup/xiso.h"
#include "shift/game_module.h"

namespace setup {
namespace fs = std::filesystem;

namespace {

uint32_t rd_u32_be(const uint8_t* p) {
  return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | uint32_t(p[3]);
}

std::string to_lower_ascii(std::string_view s) {
  std::string out;
  out.reserve(s.size());
  for (unsigned char c : s) out.push_back(static_cast<char>(std::tolower(c)));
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

bool ends_with_ci(std::string_view s, std::string_view suffix) {
  if (s.size() < suffix.size()) return false;
  return eq_ci(s.substr(s.size() - suffix.size()), suffix);
}

struct LayoutSignals {
  bool has_gamedb = false;
  bool has_colorado = false;
  bool has_anthem = false;
  bool has_digital_gauges = false;
  bool has_amalfi_gp = false;
  bool has_laguna_seca = false;
  bool has_bernese_alps = false;
  bool has_top_gear = false;
  bool has_autovista = false;
  bool has_content_dir = false;
  bool has_fm3_content_tid = false;
  bool has_fm4_content_tid = false;
  size_t car_zips = 0;
  std::set<std::string> tracks;
  size_t stfs_packages = 0;
};

std::string json_escape(std::string_view s) {
  std::string out;
  out.reserve(s.size() + 8);
  for (char c : s) {
    switch (c) {
      case '"': out += "\\\""; break;
      case '\\': out += "\\\\"; break;
      case '\n': out += "\\n"; break;
      case '\r': out += "\\r"; break;
      case '\t': out += "\\t"; break;
      default:
        if (static_cast<unsigned char>(c) >= 0x20u) out.push_back(c);
        break;
    }
  }
  return out;
}

std::vector<std::string> tokenize_alnum_lower(std::string_view text) {
  std::vector<std::string> tokens;
  std::string cur;
  for (unsigned char ch : text) {
    if (std::isalnum(ch)) {
      cur.push_back(static_cast<char>(std::tolower(ch)));
    } else if (!cur.empty()) {
      tokens.push_back(std::move(cur));
      cur.clear();
    }
  }
  if (!cur.empty()) tokens.push_back(std::move(cur));
  return tokens;
}

bool has_token(const std::vector<std::string>& toks, std::string_view tok) {
  return std::find(toks.begin(), toks.end(), tok) != toks.end();
}

bool has_token_seq(const std::vector<std::string>& toks, std::string_view a, std::string_view b) {
  for (size_t i = 0; i + 1 < toks.size(); ++i) {
    if (toks[i] == a && toks[i + 1] == b) return true;
  }
  return false;
}

bool has_token_seq3(const std::vector<std::string>& toks, std::string_view a, std::string_view b, std::string_view c) {
  for (size_t i = 0; i + 2 < toks.size(); ++i) {
    if (toks[i] == a && toks[i + 1] == b && toks[i + 2] == c) return true;
  }
  return false;
}

void classify_signals(const LayoutSignals& sig, const Xex2ExecutionId* xex, std::string_view hint_game_id,
                      TitleFingerprint& fp) {
  fp.has_gamedb = sig.has_gamedb;
  fp.has_digital_gauges = sig.has_digital_gauges;
  fp.car_zip_count = sig.car_zips;
  fp.track_count = sig.tracks.size();
  fp.stfs_package_count = sig.stfs_packages;

  if (xex && xex->title_id != 0) {
    fp.title_id = xex->title_id;
    fp.media_id = xex->media_id;
    if (xex->disc_number > 0) fp.disc_number = xex->disc_number;
    if (xex->disc_count > 0) fp.disc_count = xex->disc_count;
  }

  // Primary classification by Title ID + content signals.
  if (fp.title_id == shift::kTitleIdFh1 || (!fp.title_id && sig.has_colorado)) {
    fp.title = DetectedTitle::kFh1;
    fp.game_id = "fh1";
    fp.display_name = "Forza Horizon (Xbox 360)";
    fp.title_id = shift::kTitleIdFh1;
    fp.valid = sig.has_gamedb && (sig.has_colorado || sig.car_zips > 0);
  } else if (fp.title_id == shift::kTitleIdFh2 || (!fp.title_id && sig.has_anthem)) {
    fp.title = DetectedTitle::kFh2;
    fp.game_id = "fh2";
    fp.display_name = "Forza Horizon 2 (Xbox 360)";
    fp.title_id = shift::kTitleIdFh2;
    fp.valid = sig.has_gamedb && (sig.has_anthem || sig.car_zips > 0);
  } else if (fp.title_id == shift::kTitleIdFh2FastFurious) {
    fp.title = DetectedTitle::kFh2FastFurious;
    fp.game_id = "fh2";
    fp.display_name = "Forza Horizon 2 Presents Fast & Furious (Xbox 360)";
    fp.valid = sig.has_gamedb || sig.car_zips > 0;
  } else if (fp.title_id == shift::kTitleIdFm4 || sig.has_fm4_content_tid || sig.has_bernese_alps ||
             sig.has_top_gear || sig.has_autovista) {
    fp.game_id = "fm4";
    fp.title_id = shift::kTitleIdFm4;
    if (sig.has_fm4_content_tid || (fp.disc_number == 2 && !sig.has_gamedb) ||
        (sig.has_content_dir && !sig.has_gamedb && sig.stfs_packages > 0)) {
      fp.title = DetectedTitle::kFm4Disc2;
      fp.display_name = "Forza Motorsport 4 (Disc 2 Content Install)";
      fp.disc_number = 2;
      fp.disc_count = 2;
      fp.is_content_install_disc = true;
      fp.valid = sig.stfs_packages > 0 || sig.has_fm4_content_tid;
    } else {
      fp.title = DetectedTitle::kFm4Disc1;
      fp.display_name = "Forza Motorsport 4 (Disc 1 Play Disc)";
      fp.disc_number = 1;
      fp.disc_count = 2;
      fp.valid = sig.has_gamedb && (sig.car_zips > 0 || !sig.tracks.empty() || sig.has_autovista);
    }
  } else if (fp.title_id == shift::kTitleIdFm3 || sig.has_fm3_content_tid ||
             sig.has_amalfi_gp || sig.has_laguna_seca) {
    fp.game_id = "fm3";
    fp.title_id = shift::kTitleIdFm3;
    if (sig.has_fm3_content_tid || (fp.disc_number == 2 && !sig.has_gamedb) ||
        (sig.has_content_dir && !sig.has_gamedb && sig.stfs_packages > 0)) {
      fp.title = DetectedTitle::kFm3Disc2;
      fp.display_name = "Forza Motorsport 3 (Disc 2 Content Install)";
      fp.disc_number = 2;
      fp.disc_count = 2;
      fp.is_content_install_disc = true;
      fp.valid = sig.stfs_packages > 0 || sig.has_fm3_content_tid;
    } else {
      fp.title = DetectedTitle::kFm3Disc1;
      fp.display_name = "Forza Motorsport 3 (Disc 1 Play Disc)";
      fp.disc_number = 1;
      fp.disc_count = 2;
      fp.valid = sig.has_gamedb && (sig.car_zips > 0 || !sig.tracks.empty());
    }
  } else if (!hint_game_id.empty() && sig.has_gamedb && (sig.car_zips > 0 || !sig.tracks.empty())) {
    // Fallback to filename/folder hint only when real game disc content exists
    // (gamedb.slt + cars or tracks) and neither XEX2 nor track layout identified it.
    if (hint_game_id == "fh1") {
      fp.title = DetectedTitle::kFh1;
      fp.game_id = "fh1";
      fp.display_name = "Forza Horizon (Xbox 360)";
      fp.title_id = shift::kTitleIdFh1;
      fp.valid = true;
    } else if (hint_game_id == "fh2") {
      fp.title = DetectedTitle::kFh2;
      fp.game_id = "fh2";
      fp.display_name = "Forza Horizon 2 (Xbox 360)";
      fp.title_id = shift::kTitleIdFh2;
      fp.valid = true;
    } else if (hint_game_id == "fm3") {
      fp.title = DetectedTitle::kFm3Disc1;
      fp.game_id = "fm3";
      fp.display_name = "Forza Motorsport 3 (Disc 1 Play Disc)";
      fp.title_id = shift::kTitleIdFm3;
      fp.disc_number = 1;
      fp.disc_count = 2;
      fp.valid = true;
    } else if (hint_game_id == "fm4") {
      fp.title = DetectedTitle::kFm4Disc1;
      fp.game_id = "fm4";
      fp.display_name = "Forza Motorsport 4 (Disc 1 Play Disc)";
      fp.title_id = shift::kTitleIdFm4;
      fp.disc_number = 1;
      fp.disc_count = 2;
      fp.valid = true;
    }
  }

  char tid_hex[16]{};
  std::snprintf(tid_hex, sizeof(tid_hex), "%08X", fp.title_id);
  if (fp.valid) {
    fp.summary = fp.display_name + " [" + tid_hex + ", " + fp.format_label + "]";
    if (fp.is_content_install_disc) {
      fp.summary += " — " + std::to_string(fp.stfs_package_count) + " content packages";
    } else {
      fp.summary += " — " + std::to_string(fp.car_zip_count) + " cars, " + std::to_string(fp.track_count) + " tracks";
    }
  } else {
    fp.summary = "Unrecognized or incomplete racing disc (" + fp.format_label + ")";
  }
}

void observe_rel_path(std::string_view rel_raw, bool is_dir, LayoutSignals& sig) {
  std::string p = to_lower_ascii(rel_raw);
  for (char& c : p) {
    if (c == '\\') c = '/';
  }
  while (!p.empty() && p.front() == '/') p.erase(p.begin());

  if (p == "media/db/gamedb.slt" || p == "db/gamedb.slt") sig.has_gamedb = true;
  if (p == "media/tracks/colorado" || p.rfind("media/tracks/colorado/", 0) == 0 ||
      p == "tracks/colorado" || p.rfind("tracks/colorado/", 0) == 0) {
    sig.has_colorado = true;
  }
  if (p == "media/tracks/anthem" || p.rfind("media/tracks/anthem/", 0) == 0 ||
      p == "tracks/anthem" || p.rfind("tracks/anthem/", 0) == 0) {
    sig.has_anthem = true;
  }
  if (p.rfind("media/digitalgauges/", 0) == 0 || p.rfind("digitalgauges/", 0) == 0) sig.has_digital_gauges = true;
  if (p == "media/tracks/amalfigp" || p.find("tracks/amalfigp/") != std::string::npos) sig.has_amalfi_gp = true;
  if (p == "media/tracks/lagunaseca" || p.find("tracks/lagunaseca/") != std::string::npos) sig.has_laguna_seca = true;
  if (p == "media/tracks/bernesealps" || p.find("tracks/bernesealps/") != std::string::npos) sig.has_bernese_alps = true;
  if (p == "media/tracks/topgear" || p.find("tracks/topgear/") != std::string::npos) sig.has_top_gear = true;
  if (p == "media/tracks/autovista" || p.find("tracks/autovista/") != std::string::npos ||
      p == "media/autovista" || p.rfind("media/autovista/", 0) == 0 ||
      p == "autovista" || p.rfind("autovista/", 0) == 0) {
    sig.has_autovista = true;
  }

  if (p.rfind("content/0000000000000000/", 0) == 0) {
    sig.has_content_dir = true;
    if (p.find("/4d53084d/00000002/") != std::string::npos) {
      sig.has_fm3_content_tid = true;
      if (!is_dir) ++sig.stfs_packages;
    } else if (p.find("/4d530910/00000002/") != std::string::npos) {
      sig.has_fm4_content_tid = true;
      if (!is_dir) ++sig.stfs_packages;
    }
  }

  if (!is_dir) {
    // Count media/cars/*.zip
    const bool in_cars = (p.rfind("media/cars/", 0) == 0 && p.find('/', 11) == std::string::npos) ||
                         (p.rfind("cars/", 0) == 0 && p.find('/', 5) == std::string::npos);
    if (in_cars && ends_with_ci(p, ".zip") && p.find("preset") == std::string::npos) {
      ++sig.car_zips;
    }
    // Track directory names under media/tracks/<name>/...
    size_t tpos = std::string::npos;
    if (p.rfind("media/tracks/", 0) == 0) {
      tpos = 13;
    } else if (p.rfind("tracks/", 0) == 0) {
      tpos = 7;
    }
    if (tpos != std::string::npos) {
      const size_t slash = p.find('/', tpos);
      if (slash != std::string::npos && slash > tpos) {
        const std::string tname = p.substr(tpos, slash - tpos);
        if (tname.rfind("ui", 0) != 0) sig.tracks.insert(tname);
      }
    }
  }
}

}  // namespace

const char* to_string(DetectedTitle t) {
  switch (t) {
    case DetectedTitle::kUnknown: return "unknown";
    case DetectedTitle::kFh1: return "fh1";
    case DetectedTitle::kFh2: return "fh2";
    case DetectedTitle::kFh2FastFurious: return "fh2_ff";
    case DetectedTitle::kFm3Disc1: return "fm3_disc1";
    case DetectedTitle::kFm3Disc2: return "fm3_disc2";
    case DetectedTitle::kFm4Disc1: return "fm4_disc1";
    case DetectedTitle::kFm4Disc2: return "fm4_disc2";
  }
  return "unknown";
}

bool parse_xex2_execution_id(std::span<const uint8_t> xex_bytes, Xex2ExecutionId& out) {
  out = Xex2ExecutionId{};
  if (xex_bytes.size() < 24) return false;
  if (std::memcmp(xex_bytes.data(), "XEX2", 4) != 0) return false;

  const uint32_t header_count = rd_u32_be(xex_bytes.data() + 20);
  if (header_count > 1024u) return false;
  const size_t table_end = 24u + size_t(header_count) * 8u;
  if (table_end > xex_bytes.size()) return false;

  constexpr uint32_t kOptHeaderExecutionId = 0x00040006u;
  for (uint32_t i = 0; i < header_count; ++i) {
    const size_t off = 24u + size_t(i) * 8u;
    const uint32_t key = rd_u32_be(xex_bytes.data() + off);
    const uint32_t val = rd_u32_be(xex_bytes.data() + off + 4);
    if (key != kOptHeaderExecutionId) continue;
    if (size_t(val) + 24u > xex_bytes.size()) return false;
    const uint8_t* p = xex_bytes.data() + val;
    out.media_id = rd_u32_be(p + 0);
    out.version = rd_u32_be(p + 4);
    out.base_version = rd_u32_be(p + 8);
    out.title_id = rd_u32_be(p + 12);
    out.platform = p[16];
    out.executable_table = p[17];
    out.disc_number = p[18];
    out.disc_count = p[19];
    return true;
  }
  return false;
}

TitleFingerprint fingerprint_directory(const fs::path& game_root) {
  TitleFingerprint fp;
  fp.format_label = "Folder";
  std::error_code ec;
  if (game_root.empty() || !fs::is_directory(game_root, ec)) {
    fp.summary = "Directory not found";
    return fp;
  }

  Xex2ExecutionId xex{};
  bool have_xex = false;
  for (const auto& entry : fs::directory_iterator(game_root, ec)) {
    if (entry.is_regular_file(ec) && eq_ci(entry.path().filename().string(), "default.xex")) {
      std::ifstream f(entry.path(), std::ios::binary);
      if (f) {
        std::vector<uint8_t> hdr(64u * 1024u);
        f.read(reinterpret_cast<char*>(hdr.data()), static_cast<std::streamsize>(hdr.size()));
        hdr.resize(static_cast<size_t>(f.gcount()));
        have_xex = parse_xex2_execution_id(hdr, xex);
      }
      break;
    }
  }

  LayoutSignals sig;
  for (auto it = fs::recursive_directory_iterator(game_root, fs::directory_options::skip_permission_denied, ec);
       !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
    if (it.depth() > 5) {
      it.disable_recursion_pending();
      continue;
    }
    std::error_code fec;
    const fs::path rel = fs::relative(it->path(), game_root, fec);
    if (fec) continue;
    observe_rel_path(rel.generic_string(), it->is_directory(fec), sig);
  }

  const std::string hint = detect_title_from_path_hint(game_root);
  classify_signals(sig, have_xex ? &xex : nullptr, hint, fp);
  return fp;
}

TitleFingerprint fingerprint_iso(const StreamReader& reader, std::string_view hint_name) {
  TitleFingerprint fp;
  xiso::PartitionInfo part;
  std::string err;
  if (!xiso::detect_partition(reader, part, &err)) {
    fp.format_label = "Unknown";
    fp.summary = err.empty() ? "Not a valid GDFX/XISO image" : err;
    return fp;
  }
  fp.format_label = part.format_label;

  std::vector<xiso::Entry> entries;
  if (!xiso::list_entries(reader, part, entries, &err)) {
    fp.summary = err.empty() ? "Failed reading XISO directory tree" : err;
    return fp;
  }

  Xex2ExecutionId xex{};
  bool have_xex = false;
  LayoutSignals sig;
  for (const auto& e : entries) {
    observe_rel_path(e.path, e.is_directory, sig);
    if (!have_xex && !e.is_directory && eq_ci(e.path, "default.xex")) {
      const size_t read_len = static_cast<size_t>(std::min<uint64_t>(e.size, 64u * 1024u));
      std::vector<uint8_t> hdr;
      if (reader.read_at(e.data_offset, read_len, hdr, nullptr)) {
        have_xex = parse_xex2_execution_id(hdr, xex);
      }
    }
  }

  const std::string hint = hint_name.empty() ? std::string{} : detect_title_from_path_hint(fs::path(hint_name));
  classify_signals(sig, have_xex ? &xex : nullptr, hint, fp);
  return fp;
}

TitleFingerprint fingerprint_iso_path(const fs::path& iso_path) {
  std::string err;
  auto reader = StreamReader::open_path(iso_path, &err);
  if (!reader) {
    TitleFingerprint fp;
    fp.format_label = "ISO";
    fp.summary = err.empty() ? ("Cannot open " + iso_path.string()) : err;
    return fp;
  }
  return fingerprint_iso(*reader, iso_path.filename().string());
}

TitleFingerprint fingerprint_iso_fd(int fd, bool take_ownership, std::string_view hint_name) {
  std::string err;
  auto reader = StreamReader::from_fd(fd, take_ownership, &err);
  if (!reader) {
    TitleFingerprint fp;
    fp.format_label = "ISO";
    fp.summary = err.empty() ? "Cannot open ISO file descriptor" : err;
    return fp;
  }
  return fingerprint_iso(*reader, hint_name);
}

std::string normalize_game_id(std::string_view raw) {
  std::string s;
  s.reserve(raw.size());
  for (unsigned char c : raw) {
    if (std::isspace(c)) continue;
    s.push_back(static_cast<char>(std::tolower(c)));
  }
  if (s.empty()) return {};
  if (s == "fh1" || s == "horizon1" || s == "forza-horizon" || s == "forza_horizon" ||
      s == "forza-horizon-1" || s == "forza_horizon_1" || s == "colorado" || s == "4d5309c9") {
    return "fh1";
  }
  if (s == "fh2" || s == "fh2_ff" || s == "horizon2" || s == "forza-horizon-2" || s == "forza_horizon_2" ||
      s == "anthem" || s == "4d530aa4" || s == "4d530abe") {
    return "fh2";
  }
  if (s == "fm3" || s == "fm3_disc1" || s == "fm3_disc2" || s == "motorsport3" ||
      s == "forza-motorsport-3" || s == "forza_motorsport_3" || s == "4d53084d") {
    return "fm3";
  }
  if (s == "fm4" || s == "fm4_disc1" || s == "fm4_disc2" || s == "motorsport4" ||
      s == "forza-motorsport-4" || s == "forza_motorsport_4" || s == "4d530910") {
    return "fm4";
  }
  return {};
}

bool is_supported_game_id(std::string_view game_id) {
  return !normalize_game_id(game_id).empty();
}

std::string game_id_from_title_id(uint32_t title_id) {
  switch (title_id) {
    case shift::kTitleIdFh1: return "fh1";
    case shift::kTitleIdFh2:
    case shift::kTitleIdFh2FastFurious: return "fh2";
    case shift::kTitleIdFm3: return "fm3";
    case shift::kTitleIdFm4: return "fm4";
    default: return {};
  }
}

uint32_t title_id_for_game_id(std::string_view game_id) {
  const std::string id = normalize_game_id(game_id);
  if (id == "fh1") return shift::kTitleIdFh1;
  if (id == "fh2") return shift::kTitleIdFh2;
  if (id == "fm3") return shift::kTitleIdFm3;
  if (id == "fm4") return shift::kTitleIdFm4;
  return 0u;
}

const char* title_display_name(std::string_view game_id) {
  const std::string id = normalize_game_id(game_id);
  if (id == "fh1") return "Forza Horizon";
  if (id == "fh2") return "Forza Horizon 2";
  if (id == "fm3") return "Forza Motorsport 3";
  if (id == "fm4") return "Forza Motorsport 4";
  return "Unknown Title";
}

const char* title_default_world(std::string_view game_id) {
  const std::string id = normalize_game_id(game_id);
  if (id == "fh1") return "colorado";
  if (id == "fh2") return "anthem";
  if (id == "fm3") return "lagunaseca";
  if (id == "fm4") return "bernesealps";
  return "";
}

std::string detect_title_from_path_hint(const fs::path& path) {
  if (path.empty()) return {};
  std::string norm = to_lower_ascii(path.generic_string());
  for (char& c : norm) {
    if (c == '\\') c = '/';
  }

  // 1. Public Xbox 360 Title IDs embedded in path or filename.
  if (norm.find("4d5309c9") != std::string::npos) return "fh1";
  if (norm.find("4d530aa4") != std::string::npos || norm.find("4d530abe") != std::string::npos) return "fh2";
  if (norm.find("4d530910") != std::string::npos) return "fm4";
  if (norm.find("4d53084d") != std::string::npos) return "fm3";

  // 2. Canonical track/feature directory paths (FM4 checked before FM3 because FM4 also contains Laguna Seca).
  if (norm.find("tracks/colorado") != std::string::npos) return "fh1";
  if (norm.find("tracks/anthem") != std::string::npos) return "fh2";
  if (norm.find("tracks/autovista") != std::string::npos || norm.find("tracks/bernesealps") != std::string::npos ||
      norm.find("tracks/topgear") != std::string::npos) {
    return "fm4";
  }
  if (norm.find("tracks/lagunaseca") != std::string::npos || norm.find("tracks/amalfigp") != std::string::npos) {
    return "fm3";
  }

  // 3. Tokenized filename / parent directory probes (order matters: check FH2 before generic "Forza Horizon").
  const auto toks = tokenize_alnum_lower(norm);
  if (has_token(toks, "fh2") || has_token(toks, "horizon2") ||
      has_token_seq3(toks, "forza", "horizon", "2") || has_token_seq(toks, "horizon", "2")) {
    return "fh2";
  }
  if (has_token(toks, "fm4") || has_token(toks, "motorsport4") ||
      has_token_seq3(toks, "forza", "motorsport", "4") || has_token_seq(toks, "motorsport", "4")) {
    return "fm4";
  }
  if (has_token(toks, "fm3") || has_token(toks, "motorsport3") ||
      has_token_seq3(toks, "forza", "motorsport", "3") || has_token_seq(toks, "motorsport", "3")) {
    return "fm3";
  }
  if (has_token(toks, "fh1") || has_token(toks, "horizon1") ||
      has_token_seq3(toks, "forza", "horizon", "1") || has_token_seq(toks, "horizon", "1") ||
      has_token_seq(toks, "forza", "horizon")) {
    return "fh1";
  }
  return {};
}

std::string title_fingerprint_to_json(const TitleFingerprint& fp) {
  char tid_hex[16]{};
  std::snprintf(tid_hex, sizeof(tid_hex), "%08X", fp.title_id);
  std::ostringstream ss;
  ss << "{"
     << "\"valid\":" << (fp.valid ? "true" : "false") << ","
     << "\"title\":\"" << to_string(fp.title) << "\","
     << "\"game_id\":\"" << json_escape(fp.game_id) << "\","
     << "\"display_name\":\"" << json_escape(fp.display_name) << "\","
     << "\"format_label\":\"" << json_escape(fp.format_label) << "\","
     << "\"title_id\":\"" << tid_hex << "\","
     << "\"title_id_u32\":" << fp.title_id << ","
     << "\"disc_number\":" << static_cast<unsigned>(fp.disc_number) << ","
     << "\"disc_count\":" << static_cast<unsigned>(fp.disc_count) << ","
     << "\"is_content_install_disc\":" << (fp.is_content_install_disc ? "true" : "false") << ","
     << "\"has_gamedb\":" << (fp.has_gamedb ? "true" : "false") << ","
     << "\"car_zip_count\":" << fp.car_zip_count << ","
     << "\"track_count\":" << fp.track_count << ","
     << "\"stfs_package_count\":" << fp.stfs_package_count << ","
     << "\"summary\":\"" << json_escape(fp.summary) << "\""
     << "}";
  return ss.str();
}

Disc2InstallReport install_disc2_directory(const fs::path& disc2_root, const stfs::InstallTargets& targets,
                                           const stfs::ProgressCallback& progress, const std::atomic<bool>* cancel) {
  Disc2InstallReport out;
  std::error_code ec;
  if (!fs::is_directory(disc2_root, ec)) {
    out.error = "Disc 2 folder not found: " + disc2_root.string();
    return out;
  }

  std::vector<fs::path> pkgs;
  for (auto it = fs::recursive_directory_iterator(disc2_root, fs::directory_options::skip_permission_denied, ec);
       !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
    std::error_code fec;
    if (!it->is_regular_file(fec)) continue;
    const std::string rel = to_lower_ascii(fs::relative(it->path(), disc2_root, fec).generic_string());
    if (rel.find("content/0000000000000000/") == std::string::npos || rel.find("/00000002/") == std::string::npos) {
      continue;
    }
    std::ifstream f(it->path(), std::ios::binary);
    uint8_t magic[4]{};
    if (f && f.read(reinterpret_cast<char*>(magic), 4) && stfs::is_stfs_magic(magic)) {
      pkgs.push_back(it->path());
    }
  }
  std::sort(pkgs.begin(), pkgs.end());
  out.packages_found = pkgs.size();
  if (pkgs.empty()) {
    out.error = "No STFS content packages found under Content/0000000000000000/*/00000002/";
    return out;
  }

  for (const auto& pkg : pkgs) {
    if (cancel && cancel->load(std::memory_order_relaxed)) {
      out.error = "Disc 2 install cancelled";
      return out;
    }
    stfs::InstallTargets pkg_targets = targets;
    pkg_targets.suggested_name = pkg.filename().string();
    stfs::InstallReport r;
    if (stfs::install_package_path(pkg, pkg_targets, progress, cancel, r)) {
      ++out.packages_installed;
    } else if (out.error.empty()) {
      out.error = r.error;
    }
    out.reports.push_back(std::move(r));
  }

  out.ok = (out.packages_installed == out.packages_found);
  return out;
}

}  // namespace setup
