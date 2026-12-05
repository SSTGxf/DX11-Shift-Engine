#include "shift/catalog/string_table_resolver.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <utility>

namespace shift::catalog {
namespace {

constexpr uint64_t kMaxInMemoryZipBytes = 32ull * 1024ull * 1024ull;

std::string to_lower_ascii(std::string_view s) {
  std::string out;
  out.reserve(s.size());
  for (unsigned char c : s) out.push_back(static_cast<char>(std::tolower(c)));
  return out;
}

std::string to_upper_ascii(std::string_view s) {
  std::string out;
  out.reserve(s.size());
  for (unsigned char c : s) out.push_back(static_cast<char>(std::toupper(c)));
  return out;
}

std::string_view trim_ascii(std::string_view s) {
  while (!s.empty() && std::isspace(static_cast<unsigned char>(s.front()))) s.remove_prefix(1);
  while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) s.remove_suffix(1);
  return s;
}

bool starts_with_ci(std::string_view s, std::string_view prefix) {
  if (s.size() < prefix.size()) return false;
  for (size_t i = 0; i < prefix.size(); ++i) {
    if (std::tolower(static_cast<unsigned char>(s[i])) != std::tolower(static_cast<unsigned char>(prefix[i]))) {
      return false;
    }
  }
  return true;
}

bool ends_with_ci(std::string_view s, std::string_view suffix) {
  if (s.size() < suffix.size()) return false;
  const size_t off = s.size() - suffix.size();
  for (size_t i = 0; i < suffix.size(); ++i) {
    if (std::tolower(static_cast<unsigned char>(s[off + i])) !=
        std::tolower(static_cast<unsigned char>(suffix[i]))) {
      return false;
    }
  }
  return true;
}

std::string normalize_table_stem(std::string_view raw) {
  const size_t slash = raw.find_last_of("/\\");
  if (slash != std::string_view::npos) raw.remove_prefix(slash + 1);
  raw = trim_ascii(raw);
  if (raw.size() > 4 && ends_with_ci(raw, ".str")) raw.remove_suffix(4);
  return std::string(raw);
}

uint16_t le16(std::span<const uint8_t> b, size_t at) {
  return static_cast<uint16_t>(static_cast<uint16_t>(b[at]) | (static_cast<uint16_t>(b[at + 1]) << 8));
}

uint32_t le32(std::span<const uint8_t> b, size_t at) {
  return static_cast<uint32_t>(b[at]) | (static_cast<uint32_t>(b[at + 1]) << 8) |
         (static_cast<uint32_t>(b[at + 2]) << 16) | (static_cast<uint32_t>(b[at + 3]) << 24);
}

// Fallback parser for little-endian LSB2 / 2BSL string table variants (e.g. PC / XB1 tooling).
bool parse_string_table_le(std::span<const uint8_t> b, fh1::StringTable& out, std::string* error) {
  out = fh1::StringTable{};
  if (b.size() < 20) {
    if (error) *error = "string table too small";
    return false;
  }
  const bool magic_2bsl = (b[0] == '2' && b[1] == 'B' && b[2] == 'S' && b[3] == 'L');
  const bool magic_lsb2 = (b[0] == 'L' && b[1] == 'S' && b[2] == 'B' && b[3] == '2');
  if (!magic_2bsl && !magic_lsb2) {
    if (error) *error = "not LSB2/2BSL";
    return false;
  }
  const size_t s = le32(b, 12);
  if (s > b.size() || b.size() - s < 8) {
    if (error) *error = "LE strings chunk out of range";
    return false;
  }
  const size_t chunk_size = le32(b, s);
  size_t chunk_end = b.size();
  if (chunk_size > 0) {
    if (chunk_size < 8 || chunk_size > b.size() - s) {
      if (error) *error = "LE strings chunk size out of range";
      return false;
    }
    chunk_end = s + chunk_size;
  }
  const size_t count = le32(b, s + 4);
  if (count > 0x10000) {
    if (error) *error = "LE strings chunk count out of range";
    return false;
  }
  const size_t entries = s + 8;
  const size_t pool = entries + 6 * (count + 1);
  if (pool > chunk_end) {
    if (error) *error = "LE strings chunk entries out of range";
    return false;
  }
  if (le16(b, entries + 6 * count) != 0xFFFFu) {
    if (error) *error = "LE missing 0xFFFF sentinel";
    return false;
  }
  out.keys.reserve(count);
  out.text.reserve(count);
  for (size_t i = 0; i < count; ++i) {
    const uint16_t key = le16(b, entries + 6 * i);
    if (key == 0xFFFFu || (i > 0 && key <= out.keys.back())) {
      if (error) *error = "LE keys not strictly ascending";
      return false;
    }
    const size_t word_off = static_cast<size_t>(le32(b, entries + 6 * i + 2));
    if (word_off > (chunk_end - pool) / 2) {
      if (error) *error = "LE string offset past strings chunk";
      return false;
    }
    size_t at = pool + 2 * word_off;
    std::u16string t;
    for (;; at += 2) {
      if (at + 2 > chunk_end) {
        if (error) *error = "LE string runs past strings chunk";
        return false;
      }
      const uint16_t u = le16(b, at);
      if (u == 0) break;
      t.push_back(static_cast<char16_t>(u));
    }
    out.keys.push_back(key);
    out.text.push_back(std::move(t));
  }
  return true;
}

uint32_t parse_pri_number(std::string_view filename) {
  const std::string low = to_lower_ascii(filename);
  const size_t pos = low.rfind("_pri_");
  if (pos == std::string::npos) return 0;
  size_t i = pos + 5;
  uint32_t val = 0;
  bool any = false;
  while (i < low.size() && std::isdigit(static_cast<unsigned char>(low[i]))) {
    val = val * 10u + static_cast<uint32_t>(low[i] - '0');
    any = true;
    ++i;
  }
  return any ? val : 0;
}

bool is_direct_child_of(std::string_view path, std::string_view dir_with_slash) {
  if (path.size() <= dir_with_slash.size()) return false;
  if (path.compare(0, dir_with_slash.size(), dir_with_slash) != 0) return false;
  return path.find('/', dir_with_slash.size()) == std::string_view::npos;
}

std::string_view basename_of(std::string_view path) {
  const size_t slash = path.find_last_of('/');
  return slash == std::string_view::npos ? path : path.substr(slash + 1);
}

int catalog_table_priority(std::string_view lower_name) {
  static constexpr std::array<std::string_view, 8> kPriority = {
      "data_car",   "list_carmake", "tracks",       "events",
      "cardetails", "carclasses",   "environments", "disc2strings",
  };
  for (size_t i = 0; i < kPriority.size(); ++i) {
    if (lower_name == kPriority[i]) return static_cast<int>(i);
  }
  return static_cast<int>(kPriority.size());
}

std::string title_case_word(std::string_view word) {
  if (word.empty()) return {};
  static constexpr std::array<std::string_view, 32> kKeepUpper = {
      "GT",  "GTR", "GTA", "GTO", "GTX", "GTS", "RS",  "SS",   "SRT", "STI", "WRX",
      "AMG", "BMW", "TVR", "KTM", "MG",  "AMC", "GMC", "RUF",  "HSV", "GP",  "F1",
      "V6",  "V8",  "V10", "V12", "AWD", "RWD", "FWD", "LM",   "USA", "UK",
  };
  const std::string up = to_upper_ascii(word);
  for (std::string_view acr : kKeepUpper) {
    if (up == acr) return up;
  }

  // Keep alphanumeric model designations (like "M3", "Z06", "F40", "ARX01B", "350Z") uppercase.
  bool has_digit = false;
  bool has_alpha = false;
  for (unsigned char c : word) {
    if (std::isdigit(c)) has_digit = true;
    if (std::isalpha(c)) has_alpha = true;
  }
  if (has_digit && has_alpha) return up;
  if (word.size() <= 2 && has_alpha && !has_digit) return up;

  std::string out;
  out.reserve(word.size());
  bool cap_next = true;
  for (unsigned char c : word) {
    if (c == '-' || c == '/') {
      out.push_back(static_cast<char>(c));
      cap_next = true;
    } else if (cap_next) {
      out.push_back(static_cast<char>(std::toupper(c)));
      cap_next = false;
    } else {
      out.push_back(static_cast<char>(std::tolower(c)));
    }
  }
  return out;
}

std::string lookup_make_prefix(std::string_view code) {
  const std::string up = to_upper_ascii(code);
  static constexpr std::pair<std::string_view, std::string_view> kMakes[] = {
      {"ABA", "Abarth"},       {"ACU", "Acura"},       {"ALF", "Alfa Romeo"}, {"AMC", "AMC"},
      {"ARI", "Ariel"},        {"AST", "Aston Martin"},{"AUD", "Audi"},       {"BEN", "Bentley"},
      {"BMW", "BMW"},          {"BUC", "Buick"},       {"BUG", "Bugatti"},    {"BUI", "Buick"},
      {"CAD", "Cadillac"},     {"CAT", "Caterham"},    {"CHE", "Chevrolet"},  {"CHR", "Chrysler"},
      {"CIT", "Citroen"},      {"DAT", "Datsun"},      {"DEL", "DeLorean"},   {"DEV", "Devon"},
      {"DOD", "Dodge"},        {"EAG", "Eagle"},       {"FER", "Ferrari"},    {"FIA", "Fiat"},
      {"FOR", "Ford"},         {"GMC", "GMC"},         {"GUM", "Gumpert"},    {"HEN", "Hennessey"},
      {"HOL", "Holden"},       {"HON", "Honda"},       {"HSV", "HSV"},        {"HUM", "Hummer"},
      {"HYU", "Hyundai"},      {"INF", "Infiniti"},    {"JAG", "Jaguar"},     {"JEE", "Jeep"},
      {"KIA", "Kia"},          {"KOE", "Koenigsegg"},  {"KTM", "KTM"},        {"LAM", "Lamborghini"},
      {"LAN", "Lancia"},       {"LRV", "Land Rover"},  {"LEX", "Lexus"},      {"LIN", "Lincoln"},
      {"LOT", "Lotus"},        {"MAS", "Maserati"},    {"MAZ", "Mazda"},      {"MCL", "McLaren"},
      {"MER", "Mercedes-Benz"},{"MG", "MG"},          {"MIN", "MINI"},
      {"MIT", "Mitsubishi"},   {"MOR", "Morgan"},      {"MOS", "Mosler"},     {"NIS", "Nissan"},
      {"NOB", "Noble"},        {"OLD", "Oldsmobile"},  {"OPE", "Opel"},       {"PAG", "Pagani"},
      {"PAN", "Panoz"},        {"PEU", "Peugeot"},     {"PLY", "Plymouth"},   {"PON", "Pontiac"},
      {"POR", "Porsche"},      {"RAD", "Radical"},     {"RAM", "RAM"},        {"REN", "Renault"},
      {"ROS", "Rossion"},      {"RUF", "RUF"},         {"SAA", "Saab"},       {"SAL", "Saleen"},
      {"SAT", "Saturn"},       {"SCI", "Scion"},       {"SEA", "SEAT"},       {"SHE", "Shelby"},
      {"SPY", "Spyker"},       {"SRT", "SRT"},         {"SSC", "SSC"},        {"SUB", "Subaru"},
      {"SUZ", "Suzuki"},       {"TES", "Tesla"},       {"TOY", "Toyota"},     {"TVR", "TVR"},
      {"ULT", "Ultima"},       {"VAU", "Vauxhall"},    {"VIP", "Viper"},      {"VOL", "Volvo"},
      {"VW", "Volkswagen"},    {"WIE", "Wiesmann"},
  };
  for (const auto& [k, full] : kMakes) {
    if (up == k) return std::string(full);
  }
  return {};
}

std::vector<std::string_view> split_tokens(std::string_view s, char delim) {
  std::vector<std::string_view> parts;
  size_t pos = 0;
  while (pos < s.size()) {
    size_t next = s.find(delim, pos);
    if (next == std::string_view::npos) next = s.size();
    if (next > pos) parts.push_back(s.substr(pos, next - pos));
    pos = next + 1;
  }
  return parts;
}

bool is_two_digit_year(std::string_view tok) {
  return tok.size() == 2 && std::isdigit(static_cast<unsigned char>(tok[0])) &&
         std::isdigit(static_cast<unsigned char>(tok[1]));
}

bool starts_with_make_word(std::string_view model, std::string_view make) {
  if (model.size() < make.size() || make.empty()) return false;
  auto check_at = [&](size_t off) -> bool {
    if (off + make.size() > model.size()) return false;
    if (!starts_with_ci(model.substr(off), make)) return false;
    if (off + make.size() == model.size()) return true;
    const unsigned char next = static_cast<unsigned char>(model[off + make.size()]);
    return std::isspace(next) || next == '-' || next == '/';
  };
  if (check_at(0)) return true;
  // Also recognize leading 4-digit model year: "2005 Ford GT".
  if (model.size() >= 5 && std::isdigit(static_cast<unsigned char>(model[0])) &&
      std::isdigit(static_cast<unsigned char>(model[1])) && std::isdigit(static_cast<unsigned char>(model[2])) &&
      std::isdigit(static_cast<unsigned char>(model[3])) && std::isspace(static_cast<unsigned char>(model[4]))) {
    size_t p = 5;
    while (p < model.size() && std::isspace(static_cast<unsigned char>(model[p]))) ++p;
    if (check_at(p)) return true;
  }
  return false;
}

std::string format_slug_human(std::string_view slug) {
  std::string_view cleaned = trim_ascii(slug);
  if (starts_with_ci(cleaned, "IDS_")) cleaned.remove_prefix(4);
  const auto parts = split_tokens(cleaned, '_');
  if (parts.empty()) return {};
  std::string out;
  for (size_t i = 0; i < parts.size(); ++i) {
    const std::string word = title_case_word(parts[i]);
    if (word.empty()) continue;
    if (!out.empty()) out.push_back(' ');
    out += word;
  }
  return out;
}

}  // namespace

void StringTableResolver::clear() {
  tables_ = fh1::StringTables{};
  table_names_by_hash_.clear();
  ordered_table_hashes_.clear();
  entry_count_ = 0;
}

bool StringTableResolver::has_table(std::string_view table_name) const {
  const std::string stem = normalize_table_stem(table_name);
  return !stem.empty() && tables_.has(stem);
}

size_t StringTableResolver::table_count() const { return tables_.size(); }

size_t StringTableResolver::entry_count() const { return entry_count_; }

bool StringTableResolver::is_unresolved_key(std::string_view text) {
  const std::string_view trimmed = trim_ascii(text);
  if (trimmed.empty()) return false;
  if (fh1::StringTables::is_reference(trimmed)) return true;
  if (starts_with_ci(trimmed, "IDS_")) return true;
  // Also catch qualified `Table:IDS_*`, `Table/IDS_*`, `Table.IDS_*`.
  const size_t sep = trimmed.find_first_of(":/.");
  if (sep != std::string_view::npos && sep > 0 && sep + 4 < trimmed.size() &&
      starts_with_ci(trimmed.substr(sep + 1), "IDS_")) {
    return true;
  }
  return false;
}

std::string StringTableResolver::sanitize_for_ui(std::string_view text) {
  std::string out;
  out.reserve(text.size());

  bool pending_space = false;
  auto emit_space = [&]() {
    if (!out.empty()) pending_space = true;
  };
  auto flush_space = [&]() {
    if (pending_space) {
      out.push_back(' ');
      pending_space = false;
    }
  };

  size_t i = 0;
  while (i < text.size()) {
    const uint8_t b0 = static_cast<uint8_t>(text[i]);

    // UTF-8 BOM (EF BB BF) or zero-width space (E2 80 8B): strip silently.
    if (i + 2 < text.size()) {
      const uint8_t b1 = static_cast<uint8_t>(text[i + 1]);
      const uint8_t b2 = static_cast<uint8_t>(text[i + 2]);
      if ((b0 == 0xEFu && b1 == 0xBBu && b2 == 0xBFu) || (b0 == 0xE2u && b1 == 0x80u && b2 == 0x8Bu)) {
        i += 3;
        continue;
      }
      // Smart single quotes U+2018 / U+2019 -> '\''
      if (b0 == 0xE2u && b1 == 0x80u && (b2 == 0x98u || b2 == 0x99u)) {
        flush_space();
        out.push_back('\'');
        i += 3;
        continue;
      }
      // Smart double quotes U+201C / U+201D -> '"'
      if (b0 == 0xE2u && b1 == 0x80u && (b2 == 0x9Cu || b2 == 0x9Du)) {
        flush_space();
        out.push_back('"');
        i += 3;
        continue;
      }
      // En-dash U+2013, em-dash U+2014, minus U+2212 -> '-'
      if ((b0 == 0xE2u && b1 == 0x80u && (b2 == 0x93u || b2 == 0x94u)) ||
          (b0 == 0xE2u && b1 == 0x88u && b2 == 0x92u)) {
        flush_space();
        out.push_back('-');
        i += 3;
        continue;
      }
      // Horizontal ellipsis U+2026 -> "..."
      if (b0 == 0xE2u && b1 == 0x80u && b2 == 0xA6u) {
        flush_space();
        out += "...";
        i += 3;
        continue;
      }
    }

    // UTF-8 non-breaking space U+00A0 (C2 A0) -> regular space.
    if (i + 1 < text.size() && b0 == 0xC2u && static_cast<uint8_t>(text[i + 1]) == 0xA0u) {
      emit_space();
      i += 2;
      continue;
    }

    // ASCII whitespace & newlines collapse to single space.
    if (b0 == ' ' || b0 == '\t' || b0 == '\r' || b0 == '\n' || b0 == '\v' || b0 == '\f') {
      emit_space();
      ++i;
      continue;
    }

    // Strip non-printable ASCII control bytes.
    if (b0 < 0x20u || b0 == 0x7Fu) {
      ++i;
      continue;
    }

    // Preserve multi-byte UTF-8 sequences intact (accented Latin, Polish, Cyrillic, CJK, etc.).
    if (b0 >= 0x80u) {
      size_t seq_len = 1;
      if ((b0 & 0xE0u) == 0xC0u && i + 1 < text.size() &&
          (static_cast<uint8_t>(text[i + 1]) & 0xC0u) == 0x80u) {
        seq_len = 2;
      } else if ((b0 & 0xF0u) == 0xE0u && i + 2 < text.size() &&
                 (static_cast<uint8_t>(text[i + 1]) & 0xC0u) == 0x80u &&
                 (static_cast<uint8_t>(text[i + 2]) & 0xC0u) == 0x80u) {
        seq_len = 3;
      } else if ((b0 & 0xF8u) == 0xF0u && i + 3 < text.size() &&
                 (static_cast<uint8_t>(text[i + 1]) & 0xC0u) == 0x80u &&
                 (static_cast<uint8_t>(text[i + 2]) & 0xC0u) == 0x80u &&
                 (static_cast<uint8_t>(text[i + 3]) & 0xC0u) == 0x80u) {
        seq_len = 4;
      }
      flush_space();
      out.append(text.data() + i, seq_len);
      i += seq_len;
      continue;
    }

    flush_space();
    out.push_back(static_cast<char>(b0));
    ++i;
  }

  return out;
}

void StringTableResolver::rebuild_lookup_order() {
  ordered_table_hashes_.clear();
  ordered_table_hashes_.reserve(table_names_by_hash_.size());
  for (const auto& kv : table_names_by_hash_) ordered_table_hashes_.push_back(kv.first);
  std::sort(ordered_table_hashes_.begin(), ordered_table_hashes_.end(), [&](uint16_t a, uint16_t b) {
    const std::string& na = table_names_by_hash_.at(a);
    const std::string& nb = table_names_by_hash_.at(b);
    const int pa = catalog_table_priority(na);
    const int pb = catalog_table_priority(nb);
    if (pa != pb) return pa < pb;
    if (na != nb) return na < nb;
    return a < b;
  });
}

bool StringTableResolver::add_table(std::string_view table_name, std::span<const uint8_t> bytes, std::string* error) {
  const std::string stem = normalize_table_stem(table_name);
  if (stem.empty()) {
    if (error) *error = "empty string table name";
    return false;
  }

  fh1::StringTable parsed;
  std::string be_err;
  if (!fh1::parse_string_table(bytes, parsed, &be_err)) {
    std::string le_err;
    if (!parse_string_table_le(bytes, parsed, &le_err)) {
      if (error) *error = be_err;
      return false;
    }
  }

  const uint16_t thash = fh1::string_hash(stem);
  fh1::StringTable& dst = tables_.table(stem);
  const size_t old_count = dst.keys.size();

  if (dst.keys.empty()) {
    dst = std::move(parsed);
  } else if (!parsed.keys.empty()) {
    fh1::StringTable merged;
    merged.keys.reserve(dst.keys.size() + parsed.keys.size());
    merged.text.reserve(dst.text.size() + parsed.text.size());
    size_t i = 0;
    size_t j = 0;
    while (i < dst.keys.size() && j < parsed.keys.size()) {
      if (dst.keys[i] < parsed.keys[j]) {
        merged.keys.push_back(dst.keys[i]);
        merged.text.push_back(std::move(dst.text[i]));
        ++i;
      } else if (parsed.keys[j] < dst.keys[i]) {
        merged.keys.push_back(parsed.keys[j]);
        merged.text.push_back(std::move(parsed.text[j]));
        ++j;
      } else {
        // Newer layer overrides matching key.
        merged.keys.push_back(parsed.keys[j]);
        merged.text.push_back(std::move(parsed.text[j]));
        ++i;
        ++j;
      }
    }
    while (i < dst.keys.size()) {
      merged.keys.push_back(dst.keys[i]);
      merged.text.push_back(std::move(dst.text[i]));
      ++i;
    }
    while (j < parsed.keys.size()) {
      merged.keys.push_back(parsed.keys[j]);
      merged.text.push_back(std::move(parsed.text[j]));
      ++j;
    }
    dst = std::move(merged);
  }

  entry_count_ = entry_count_ - old_count + dst.keys.size();

  const std::string low_stem = to_lower_ascii(stem);
  if (table_names_by_hash_.find(thash) == table_names_by_hash_.end()) {
    table_names_by_hash_.emplace(thash, low_stem);
    rebuild_lookup_order();
  }
  return true;
}

size_t StringTableResolver::load_zip_archive(const shift::vfs::VirtualFileSystem& vfs, std::string_view archive_vpath,
                                             std::string_view lang_lo, bool is_lang_specific_zip) {
  std::vector<std::string> member_names;
  std::vector<uint8_t> zip_bytes;
  shift::vfs::StreamingZipArchive streaming;
  bool use_streaming = false;

  const auto fsz = vfs.file_size(archive_vpath);
  if (fsz && *fsz > kMaxInMemoryZipBytes) {
    if (!streaming.open(vfs, archive_vpath)) return 0;
    use_streaming = true;
    member_names = streaming.list_members_with_suffix(".str");
  } else {
    if (!vfs.read_file(archive_vpath, zip_bytes)) return 0;
    std::vector<shift::vfs::ZipMemberInfo> infos;
    if (!shift::vfs::list_zip_members_from_bytes(zip_bytes, infos)) return 0;
    member_names.reserve(infos.size());
    for (const auto& info : infos) {
      if (ends_with_ci(info.name, ".str")) member_names.push_back(info.name);
    }
  }

  const std::string lang_prefix_0 = std::string(lang_lo) + "/";
  const std::string lang_prefix_1 = "stringtables/" + std::string(lang_lo) + "/";
  const std::string lang_prefix_2 = "media/stringtables/" + std::string(lang_lo) + "/";
  const std::string lang_prefix_3 = "media/ui/stringtables/" + std::string(lang_lo) + "/";

  std::vector<std::string> root_members;
  std::vector<std::string> lang_members;

  for (const auto& raw_name : member_names) {
    const std::string norm = shift::vfs::normalize_vpath(raw_name);
    if (!ends_with_ci(norm, ".str")) continue;

    if (is_direct_child_of(norm, lang_prefix_0) || is_direct_child_of(norm, lang_prefix_1) ||
        is_direct_child_of(norm, lang_prefix_2) || is_direct_child_of(norm, lang_prefix_3)) {
      lang_members.push_back(raw_name);
      continue;
    }

    if (norm.find('/') == std::string::npos || is_direct_child_of(norm, "stringtables/") ||
        is_direct_child_of(norm, "media/stringtables/") || is_direct_child_of(norm, "media/ui/stringtables/")) {
      root_members.push_back(raw_name);
      continue;
    }
  }

  std::sort(root_members.begin(), root_members.end());
  std::sort(lang_members.begin(), lang_members.end());

  std::vector<std::string> selected;
  if (is_lang_specific_zip || !root_members.empty()) {
    selected.insert(selected.end(), root_members.begin(), root_members.end());
  }
  selected.insert(selected.end(), lang_members.begin(), lang_members.end());

  size_t loaded = 0;
  std::vector<uint8_t> str_bytes;
  for (const auto& member : selected) {
    str_bytes.clear();
    const bool ok = use_streaming ? streaming.read_member(member, str_bytes)
                                  : shift::vfs::read_zip_member_from_bytes(zip_bytes, member, str_bytes);
    if (!ok) continue;
    if (add_table(member, str_bytes)) ++loaded;
  }
  return loaded;
}

size_t StringTableResolver::load_language_layer(const shift::vfs::VirtualFileSystem& vfs,
                                                const std::vector<std::string>& all_files, std::string_view lang_lo) {
  struct ZipCandidate {
    int tier = 0;  // 0 = base lang/stringtables zip, 1 = stringtables_pri_* zip
    uint32_t priority = 0;
    bool is_lang_specific = false;
    std::string vpath;
  };

  const std::string want_lang_zip = std::string(lang_lo) + ".zip";
  const std::string dir_media_st = "media/stringtables/";
  const std::string dir_media_ui_st = "media/ui/stringtables/";
  const std::string dir_root_st = "stringtables/";
  const std::string dir_media_st_lang = dir_media_st + std::string(lang_lo) + "/";
  const std::string dir_media_ui_st_lang = dir_media_ui_st + std::string(lang_lo) + "/";
  const std::string dir_root_st_lang = dir_root_st + std::string(lang_lo) + "/";

  std::vector<ZipCandidate> zips;
  std::vector<std::string> loose_neutral;
  std::vector<std::string> loose_lang;

  for (const auto& vpath : all_files) {
    if (ends_with_ci(vpath, ".zip")) {
      const std::string_view base = basename_of(vpath);
      const bool in_st_dir = is_direct_child_of(vpath, dir_media_st) || is_direct_child_of(vpath, dir_media_ui_st) ||
                             is_direct_child_of(vpath, dir_root_st);
      if (in_st_dir && base == want_lang_zip) {
        zips.push_back({0, 0, true, vpath});
      } else if (in_st_dir && base == "stringtables.zip") {
        zips.push_back({0, 0, false, vpath});
      } else if (starts_with_ci(base, "stringtables_pri_")) {
        zips.push_back({1, parse_pri_number(base), false, vpath});
      }
      continue;
    }

    if (ends_with_ci(vpath, ".str")) {
      if (is_direct_child_of(vpath, dir_media_st_lang) || is_direct_child_of(vpath, dir_media_ui_st_lang) ||
          is_direct_child_of(vpath, dir_root_st_lang)) {
        loose_lang.push_back(vpath);
      } else if (is_direct_child_of(vpath, dir_media_st) || is_direct_child_of(vpath, dir_media_ui_st) ||
                 is_direct_child_of(vpath, dir_root_st)) {
        loose_neutral.push_back(vpath);
      }
    }
  }

  std::sort(zips.begin(), zips.end(), [](const ZipCandidate& a, const ZipCandidate& b) {
    if (a.tier != b.tier) return a.tier < b.tier;
    if (a.priority != b.priority) return a.priority < b.priority;
    if (a.is_lang_specific != b.is_lang_specific) return !a.is_lang_specific && b.is_lang_specific;
    return a.vpath < b.vpath;
  });
  std::sort(loose_neutral.begin(), loose_neutral.end());
  std::sort(loose_lang.begin(), loose_lang.end());

  size_t loaded = 0;
  for (const auto& z : zips) {
    loaded += load_zip_archive(vfs, z.vpath, lang_lo, z.is_lang_specific);
  }

  std::vector<uint8_t> str_bytes;
  for (const auto& p : loose_neutral) {
    str_bytes.clear();
    if (vfs.read_file(p, str_bytes) && add_table(p, str_bytes)) ++loaded;
  }
  for (const auto& p : loose_lang) {
    str_bytes.clear();
    if (vfs.read_file(p, str_bytes) && add_table(p, str_bytes)) ++loaded;
  }
  return loaded;
}

std::string StringTableResolver::canonical_locale_code(std::string_view lang) {
  std::string norm = to_lower_ascii(trim_ascii(lang));
  for (char& c : norm) {
    if (c == '_') c = '-';
  }

  if (norm.empty() || norm == "en" || norm == "en-us" || norm == "us") return "en";
  if (norm == "en-gb" || norm == "gb" || norm == "uk") return "gb";
  if (norm == "ja" || norm == "ja-jp" || norm == "jp") return "jp";
  if (norm == "fr" || norm == "fr-fr" || norm == "fr-ca") return "fr";
  if (norm == "de" || norm == "de-de") return "de";
  if (norm == "es" || norm == "es-es") return "es";
  if (norm == "es-mx" || norm == "mx") return "mx";
  if (norm == "it" || norm == "it-it") return "it";
  if (norm == "pt" || norm == "pt-br" || norm == "pt-pt" || norm == "br") return "br";
  if (norm == "zh" || norm == "zh-tw" || norm == "zh-hant" || norm == "zh-hk" || norm == "cht" || norm == "tc") {
    return "cht";
  }
  if (norm == "pl" || norm == "pl-pl") return "pl";
  if (norm == "ru" || norm == "ru-ru") return "ru";
  return norm;
}

size_t StringTableResolver::load_from_vfs(const shift::vfs::VirtualFileSystem& vfs, std::string_view lang) {
  const std::string lang_lo = canonical_locale_code(lang);

  const std::vector<std::string> all_files = vfs.list_files();
  size_t loaded = 0;
  if (lang_lo != "en") {
    loaded += load_language_layer(vfs, all_files, "en");
  }
  loaded += load_language_layer(vfs, all_files, lang_lo);
  return loaded;
}

std::optional<std::string> StringTableResolver::lookup_packed(uint16_t table_hash, uint16_t key_hash) const {
  const uint32_t packed = (static_cast<uint32_t>(table_hash) << 16) | static_cast<uint32_t>(key_hash);
  auto raw = tables_.resolve("_&" + std::to_string(packed));
  if (!raw) return std::nullopt;
  std::string clean = sanitize_for_ui(*raw);
  if (clean.empty()) return std::nullopt;
  return clean;
}

std::optional<std::string> StringTableResolver::resolve_in_table(std::string_view table_name,
                                                                 std::string_view string_id) const {
  const std::string stem = normalize_table_stem(table_name);
  const std::string_view id = trim_ascii(string_id);
  if (stem.empty() || id.empty()) return std::nullopt;
  return lookup_packed(fh1::string_hash(stem), fh1::string_hash(id));
}

std::optional<std::string> StringTableResolver::resolve(std::string_view raw) const {
  const std::string_view trimmed = trim_ascii(raw);
  if (trimmed.empty()) return std::nullopt;

  // 1. Packed `_&<N>` reference (FM3, FH2, FH1, FM4 gamedb.slt standard).
  if (fh1::StringTables::is_reference(trimmed)) {
    auto res = tables_.resolve(trimmed);
    if (!res) return std::nullopt;
    std::string clean = sanitize_for_ui(*res);
    if (clean.empty()) return std::nullopt;
    return clean;
  }

  // 2. Qualified `Table:IDS_*`, `Table/IDS_*`, or `Table.IDS_*` reference.
  const size_t sep = trimmed.find_first_of(":/.");
  if (sep != std::string_view::npos && sep > 0 && sep + 4 < trimmed.size() &&
      starts_with_ci(trimmed.substr(sep + 1), "IDS_")) {
    return resolve_in_table(trimmed.substr(0, sep), trimmed.substr(sep + 1));
  }

  // 3. Direct `IDS_*` lookup across loaded tables in deterministic catalog-priority order.
  if (starts_with_ci(trimmed, "IDS_")) {
    const uint16_t key_hash = fh1::string_hash(trimmed);
    for (uint16_t table_hash : ordered_table_hashes_) {
      if (auto hit = lookup_packed(table_hash, key_hash)) return hit;
    }
    return std::nullopt;
  }

  return std::nullopt;
}

std::string StringTableResolver::resolve_make_name(std::string_view raw_display, std::string_view media_name) const {
  const std::string_view trimmed = trim_ascii(raw_display);
  if (!trimmed.empty()) {
    if (is_unresolved_key(trimmed)) {
      if (auto loc = resolve(trimmed)) return *loc;
    } else {
      std::string clean = sanitize_for_ui(trimmed);
      if (!clean.empty()) return clean;
    }
  }

  // Fallback: derive manufacturer name from leading media_name token (e.g. "FOR_GT_05" -> "Ford").
  const std::string_view media_trimmed = trim_ascii(media_name);
  if (!media_trimmed.empty() && !is_unresolved_key(media_trimmed)) {
    const auto parts = split_tokens(media_trimmed, '_');
    if (!parts.empty()) {
      if (std::string mapped = lookup_make_prefix(parts[0]); !mapped.empty()) return mapped;
      std::string formatted = title_case_word(parts[0]);
      if (!formatted.empty()) return formatted;
    }
  }
  return "Unknown";
}

std::string StringTableResolver::resolve_car_name(std::string_view raw_display, std::string_view media_name,
                                                  std::string_view make_display) const {
  std::string resolved_model;
  const std::string_view disp_trimmed = trim_ascii(raw_display);
  if (!disp_trimmed.empty()) {
    if (is_unresolved_key(disp_trimmed)) {
      if (auto loc = resolve(disp_trimmed)) resolved_model = std::move(*loc);
    } else {
      resolved_model = sanitize_for_ui(disp_trimmed);
    }
  }

  std::string resolved_make;
  const std::string_view make_trimmed = trim_ascii(make_display);
  if (!make_trimmed.empty()) {
    if (is_unresolved_key(make_trimmed)) {
      if (auto loc = resolve(make_trimmed)) resolved_make = std::move(*loc);
    } else {
      resolved_make = sanitize_for_ui(make_trimmed);
    }
  }

  if (!resolved_model.empty()) {
    if (!resolved_make.empty() && !starts_with_make_word(resolved_model, resolved_make)) {
      return resolved_make + " " + resolved_model;
    }
    return resolved_model;
  }

  // Fallback: cleanly format media_name (e.g. "FOR_GT_05" -> "Ford GT '05").
  const std::string_view media_trimmed = trim_ascii(media_name);
  if (!media_trimmed.empty() && !is_unresolved_key(media_trimmed)) {
    const auto parts = split_tokens(media_trimmed, '_');
    if (!parts.empty()) {
      std::string mk = resolved_make;
      if (mk.empty()) {
        mk = lookup_make_prefix(parts[0]);
        if (mk.empty()) mk = title_case_word(parts[0]);
      }
      std::string out = mk;
      for (size_t i = 1; i < parts.size(); ++i) {
        if (i + 1 == parts.size() && is_two_digit_year(parts[i])) {
          out += " '";
          out.append(parts[i].data(), parts[i].size());
        } else {
          const std::string tok = title_case_word(parts[i]);
          if (!tok.empty()) {
            if (!out.empty()) out.push_back(' ');
            out += tok;
          }
        }
      }
      if (!out.empty()) return out;
    }
  }

  if (!resolved_make.empty()) return resolved_make;
  return "Unknown Vehicle";
}

std::string StringTableResolver::resolve_track_or_event_name(std::string_view raw_display,
                                                             std::string_view fallback) const {
  const std::string_view disp_trimmed = trim_ascii(raw_display);
  if (!disp_trimmed.empty()) {
    if (is_unresolved_key(disp_trimmed)) {
      if (auto loc = resolve(disp_trimmed)) return *loc;
    } else {
      std::string clean = sanitize_for_ui(disp_trimmed);
      if (!clean.empty()) return clean;
    }
  }

  const std::string_view fb_trimmed = trim_ascii(fallback);
  if (!fb_trimmed.empty()) {
    if (is_unresolved_key(fb_trimmed)) {
      if (auto loc = resolve(fb_trimmed)) return *loc;
      std::string_view ids_part = fb_trimmed;
      const size_t sep = ids_part.find_first_of(":/.");
      if (sep != std::string_view::npos && sep + 4 < ids_part.size() &&
          starts_with_ci(ids_part.substr(sep + 1), "IDS_")) {
        ids_part.remove_prefix(sep + 1);
      }
      if (starts_with_ci(ids_part, "IDS_")) {
        std::string human = format_slug_human(ids_part);
        if (!human.empty()) return human;
      }
      return "Unknown";
    }
    if (fb_trimmed.find('_') != std::string_view::npos) {
      std::string human = format_slug_human(fb_trimmed);
      if (!human.empty()) return human;
    }
    std::string clean = sanitize_for_ui(fb_trimmed);
    if (!clean.empty()) return clean;
  }

  return "Unknown";
}

}  // namespace shift::catalog
