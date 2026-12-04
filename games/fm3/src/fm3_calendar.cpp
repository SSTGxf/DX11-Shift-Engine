#include "games/fm3/fm3_calendar.h"

#include <sqlite3.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>
#include <set>
#include <unordered_set>

namespace shift::games::fm3 {
namespace {

uint16_t read_be16(std::span<const uint8_t> b, size_t off) {
  return static_cast<uint16_t>((uint16_t(b[off]) << 8) | uint16_t(b[off + 1]));
}

uint32_t read_be32(std::span<const uint8_t> b, size_t off) {
  return (uint32_t(b[off]) << 24) | (uint32_t(b[off + 1]) << 16) | (uint32_t(b[off + 2]) << 8) |
         uint32_t(b[off + 3]);
}

void push_be16(std::vector<uint8_t>& out, uint16_t v) {
  out.push_back(static_cast<uint8_t>((v >> 8) & 0xFFu));
  out.push_back(static_cast<uint8_t>(v & 0xFFu));
}

void push_be32(std::vector<uint8_t>& out, uint32_t v) {
  out.push_back(static_cast<uint8_t>((v >> 24) & 0xFFu));
  out.push_back(static_cast<uint8_t>((v >> 16) & 0xFFu));
  out.push_back(static_cast<uint8_t>((v >> 8) & 0xFFu));
  out.push_back(static_cast<uint8_t>(v & 0xFFu));
}

std::string to_lower_ascii(std::string_view s) {
  std::string out;
  out.reserve(s.size());
  for (unsigned char c : s) out.push_back(static_cast<char>(std::tolower(c)));
  return out;
}

bool ends_with_ci(std::string_view s, std::string_view suffix) {
  if (s.size() < suffix.size()) return false;
  return to_lower_ascii(s.substr(s.size() - suffix.size())) == to_lower_ascii(suffix);
}

std::string quote_id(std::string_view id) {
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

std::vector<std::string> list_schema_tables(sqlite3* db, std::string_view schema) {
  std::vector<std::string> out;
  sqlite3_stmt* st = nullptr;
  const std::string sql =
      "SELECT name FROM " + quote_id(schema) + ".sqlite_master WHERE type='table' ORDER BY name";
  if (sqlite3_prepare_v2(db, sql.c_str(), -1, &st, nullptr) != SQLITE_OK) return out;
  while (sqlite3_step(st) == SQLITE_ROW) {
    const unsigned char* t = sqlite3_column_text(st, 0);
    if (t) out.emplace_back(reinterpret_cast<const char*>(t));
  }
  sqlite3_finalize(st);
  return out;
}

std::vector<std::string> list_table_columns(sqlite3* db, std::string_view schema, std::string_view table) {
  std::vector<std::string> out;
  sqlite3_stmt* st = nullptr;
  const std::string sql = "PRAGMA " + quote_id(schema) + ".table_info(" + quote_id(table) + ")";
  if (sqlite3_prepare_v2(db, sql.c_str(), -1, &st, nullptr) != SQLITE_OK) return out;
  while (sqlite3_step(st) == SQLITE_ROW) {
    const unsigned char* t = sqlite3_column_text(st, 1);
    if (t) out.emplace_back(reinterpret_cast<const char*>(t));
  }
  sqlite3_finalize(st);
  return out;
}

bool deserialize_into(sqlite3* db, const char* schema, std::span<const uint8_t> bytes, std::string* error) {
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

bool merge_sqlite_into(sqlite3* db, std::span<const uint8_t> merge_bytes, std::string_view label,
                       std::string* error) {
  if (!db || merge_bytes.empty()) return false;
  if (sqlite3_exec(db, "ATTACH DATABASE ':memory:' AS overlay_merge", nullptr, nullptr, nullptr) != SQLITE_OK) {
    if (error) *error = "ATTACH overlay_merge failed for " + std::string(label);
    return false;
  }
  auto detach = [&]() { sqlite3_exec(db, "DETACH DATABASE overlay_merge", nullptr, nullptr, nullptr); };
  if (!deserialize_into(db, "overlay_merge", merge_bytes, error)) {
    detach();
    return false;
  }

  std::unordered_map<std::string, std::string> main_tables;
  for (const auto& t : list_schema_tables(db, "main")) main_tables[to_lower_ascii(t)] = t;

  const auto ov_tables = list_schema_tables(db, "overlay_merge");
  for (const auto& ov_t : ov_tables) {
    const std::string low = to_lower_ascii(ov_t);
    auto it = main_tables.find(low);
    if (it == main_tables.end()) {
      const std::string create_sql =
          "CREATE TABLE " + quote_id(ov_t) + " AS SELECT * FROM overlay_merge." + quote_id(ov_t);
      sqlite3_exec(db, create_sql.c_str(), nullptr, nullptr, nullptr);
      continue;
    }
    const auto main_cols = list_table_columns(db, "main", it->second);
    const auto ov_cols = list_table_columns(db, "overlay_merge", ov_t);
    std::unordered_set<std::string> main_col_set;
    for (const auto& c : main_cols) main_col_set.insert(to_lower_ascii(c));

    std::string col_list;
    for (const auto& c : ov_cols) {
      if (main_col_set.count(to_lower_ascii(c))) {
        if (!col_list.empty()) col_list += ", ";
        col_list += quote_id(c);
      }
    }
    if (col_list.empty()) continue;
    const std::string sql = "INSERT OR REPLACE INTO main." + quote_id(it->second) + " (" + col_list + ") SELECT " +
                            col_list + " FROM overlay_merge." + quote_id(ov_t);
    sqlite3_exec(db, sql.c_str(), nullptr, nullptr, nullptr);
  }
  detach();
  return true;
}

bool exec_sql_patch(sqlite3* db, std::string_view sql_text, std::string_view label, std::string* error) {
  if (!db) return false;
  char* errmsg = nullptr;
  sqlite3_exec(db, "BEGIN", nullptr, nullptr, nullptr);
  const std::string sql_copy(sql_text);
  if (sqlite3_exec(db, sql_copy.c_str(), nullptr, nullptr, &errmsg) != SQLITE_OK) {
    if (error) *error = "sql patch (" + std::string(label) + "): " + (errmsg ? errmsg : "error");
    sqlite3_free(errmsg);
    sqlite3_exec(db, "ROLLBACK", nullptr, nullptr, nullptr);
    return false;
  }
  sqlite3_exec(db, "COMMIT", nullptr, nullptr, nullptr);
  return true;
}

struct ColSelector {
  std::unordered_map<std::string, std::string> avail;
  std::vector<std::string> selected;
  std::unordered_map<std::string, int> index_by_lower;

  explicit ColSelector(const std::vector<std::string>& cols) {
    for (const auto& c : cols) avail[to_lower_ascii(c)] = c;
  }

  int pick(std::initializer_list<std::string_view> candidates) {
    for (std::string_view cand : candidates) {
      const std::string low = to_lower_ascii(cand);
      auto it = avail.find(low);
      if (it == avail.end()) continue;
      auto ex = index_by_lower.find(low);
      if (ex != index_by_lower.end()) return ex->second;
      const int idx = static_cast<int>(selected.size());
      selected.push_back(it->second);
      index_by_lower[low] = idx;
      return idx;
    }
    return -1;
  }

  std::string select_list() const {
    std::string out;
    for (size_t i = 0; i < selected.size(); ++i) {
      if (i) out += ", ";
      out += quote_id(selected[i]);
    }
    return out;
  }
};

std::vector<Fm3CarClassBand> builtin_fm3_classes() {
  return {
      {0, "F", 0.000, 0.200, 200},
      {1, "E", 0.200, 0.275, 275},
      {2, "D", 0.275, 0.350, 350},
      {3, "C", 0.350, 0.425, 425},
      {4, "B", 0.425, 0.500, 500},
      {5, "A", 0.500, 0.600, 600},
      {6, "S", 0.600, 0.700, 700},
      {7, "R3", 0.700, 0.800, 800},
      {8, "R2", 0.800, 0.875, 875},
      {9, "R1", 0.875, 0.998, 998},
      {10, "U", 0.998, 1.000, 999},
  };
}

Fm3EventScoring default_event_scoring(int32_t scoring_id) {
  Fm3EventScoring s;
  s.scoring_id = scoring_id;
  s.places = {
      {1, 20, 1.00},
      {2, 16, 0.65},
      {3, 12, 0.45},
      {4, 10, 0.30},
      {5, 8, 0.22},
      {6, 6, 0.16},
      {7, 4, 0.12},
      {8, 2, 0.10},
  };
  return s;
}

std::vector<Fm3PlayerLevelDef> builtin_player_levels() {
  // Smooth 50-level FM3 Driver Level XP ladder reaching 2,030,000 XP at Level 50.
  std::vector<Fm3PlayerLevelDef> levels;
  levels.reserve(50);
  for (int lvl = 1; lvl <= 50; ++lvl) {
    Fm3PlayerLevelDef d;
    d.level = lvl;
    if (lvl == 1) {
      d.min_xp = 0;
    } else if (lvl == 50) {
      d.min_xp = 2030000;
    } else {
      const double t = double(lvl - 1) / 49.0;
      d.min_xp = static_cast<int64_t>(std::llround(2030000.0 * t * t * (0.45 + 0.55 * t)));
      // Round to nearest 500 for clean thresholds.
      d.min_xp = ((d.min_xp + 250) / 500) * 500;
    }
    d.title = "Driver Level " + std::to_string(lvl);
    levels.push_back(std::move(d));
  }
  return levels;
}

std::vector<Fm3CarPartDiscount> builtin_part_discounts() {
  return {
      {0, 0, 0, 0},
      {1, 10, 1500, 0},
      {2, 20, 5000, 0},
      {3, 30, 15000, 0},
      {4, 50, 30000, 0},
      {5, 100, 45000, 0},
  };
}

}  // namespace

const char* to_string(Fm3DayType type) {
  switch (type) {
    case Fm3DayType::kStandardWeekday:
      return "StandardWeekday";
    case Fm3DayType::kIntroWeekday:
      return "IntroWeekday";
    case Fm3DayType::kChampionshipCup:
      return "ChampionshipCup";
    case Fm3DayType::kOffDay:
      return "OffDay";
  }
  return "Unknown";
}

const Fm3CalendarDay* Fm3Calendar::day_at(size_t week, size_t day_of_week) const {
  if (week >= kWeeks || day_of_week >= kDaysPerWeek) return nullptr;
  const size_t idx = week * kDaysPerWeek + day_of_week;
  if (idx >= days.size()) return nullptr;
  return &days[idx];
}

size_t Fm3Calendar::count_by_type(uint16_t day_type) const {
  size_t count = 0;
  for (const auto& d : days) {
    if (d.day_type == day_type) ++count;
  }
  return count;
}

Fm3Calendar Fm3Calendar::make_synthetic() {
  Fm3Calendar cal;
  for (size_t i = 0; i < kSeasonDateCount; ++i) {
    cal.season_start_dates[i] = Fm3CalendarDate{static_cast<uint16_t>(2009 + i), 3, 1};
  }
  cal.days.resize(kTotalDays);
  for (size_t w = 0; w < kWeeks; ++w) {
    for (size_t d = 0; d < kDaysPerWeek; ++d) {
      Fm3CalendarDay entry;
      entry.week_index = static_cast<uint16_t>(w);
      entry.day_of_week = static_cast<uint8_t>(d);
      entry.reserved = 0;
      if (w == 0 && d == 2) {
        entry.day_type = static_cast<uint16_t>(Fm3DayType::kIntroWeekday);
      } else if (d == 2) {
        entry.day_type = static_cast<uint16_t>(Fm3DayType::kStandardWeekday);
      } else if (d == 6 && (w % 2 == 1)) {
        entry.day_type = static_cast<uint16_t>(Fm3DayType::kChampionshipCup);
      } else {
        entry.day_type = static_cast<uint16_t>(Fm3DayType::kOffDay);
      }
      cal.days[w * kDaysPerWeek + d] = entry;
    }
  }
  return cal;
}

bool parse_calendar_cal(std::span<const uint8_t> bytes, Fm3Calendar& out, std::string* err) {
  out = Fm3Calendar{};
  if (bytes.size() != Fm3Calendar::kExpectedBytes) {
    if (err) {
      *err = "calendar.cal size mismatch: got " + std::to_string(bytes.size()) + " bytes, expected " +
             std::to_string(Fm3Calendar::kExpectedBytes);
    }
    return false;
  }

  size_t off = 0;
  for (size_t i = 0; i < Fm3Calendar::kSeasonDateCount; ++i) {
    Fm3CalendarDate d;
    d.year = read_be16(bytes, off);
    d.month = bytes[off + 2];
    d.day = bytes[off + 3];
    if (d.month < 1 || d.month > 12 || d.day < 1 || d.day > 31) {
      if (err) {
        *err = "calendar.cal invalid season date at slot " + std::to_string(i);
      }
      return false;
    }
    out.season_start_dates[i] = d;
    off += 4;
  }

  out.days.resize(Fm3Calendar::kTotalDays);
  for (size_t i = 0; i < Fm3Calendar::kTotalDays; ++i) {
    Fm3CalendarDay entry;
    entry.day_type = read_be16(bytes, off);
    entry.reserved = read_be32(bytes, off + 2);
    entry.week_index = static_cast<uint16_t>(i / Fm3Calendar::kDaysPerWeek);
    entry.day_of_week = static_cast<uint8_t>(i % Fm3Calendar::kDaysPerWeek);
    out.days[i] = entry;
    off += 6;
  }
  return true;
}

std::vector<uint8_t> serialize_calendar_cal(const Fm3Calendar& cal) {
  std::vector<uint8_t> out;
  out.reserve(Fm3Calendar::kExpectedBytes);
  for (size_t i = 0; i < Fm3Calendar::kSeasonDateCount; ++i) {
    const auto& d = cal.season_start_dates[i];
    push_be16(out, d.year);
    out.push_back(d.month);
    out.push_back(d.day);
  }
  for (size_t i = 0; i < Fm3Calendar::kTotalDays; ++i) {
    const uint16_t day_type =
        (i < cal.days.size()) ? cal.days[i].day_type : static_cast<uint16_t>(Fm3DayType::kOffDay);
    const uint32_t reserved = (i < cal.days.size()) ? cal.days[i].reserved : 0u;
    push_be16(out, day_type);
    push_be32(out, reserved);
  }
  return out;
}

int32_t Fm3EventScoring::points_for_place(int place) const {
  for (const auto& p : places) {
    if (p.place == place) return p.points;
  }
  if (place <= 0) return 0;
  return std::max(0, 22 - place * 2);
}

double Fm3EventScoring::cash_share_for_place(int place) const {
  for (const auto& p : places) {
    if (p.place == place) return p.cash_share;
  }
  static constexpr std::array<double, 8> kFallback{1.0, 0.65, 0.45, 0.30, 0.22, 0.16, 0.12, 0.10};
  if (place >= 1 && place <= 8) return kFallback[size_t(place - 1)];
  return 0.05;
}

Fm3CarEligibilityResult evaluate_car_eligibility(const Fm3EventDef& ev, const Fm3CarSpec& car) {
  Fm3CarEligibilityResult res;
  namespace b = shift::data::restriction_bit;

  // 1. Check TargetClass cap (unless an explicit kClass extra field overrides it).
  bool has_explicit_class_bit = false;
  for (const auto& [bit, val] : ev.restriction.extra_fields) {
    if (bit == b::kClass) {
      has_explicit_class_bit = true;
      if (static_cast<uint32_t>(car.class_id) != val) {
        res.reasons.push_back("class mismatch (required class " + std::to_string(val) + ")");
      }
    }
  }
  if (!has_explicit_class_bit && ev.target_class >= 0 && car.class_id > ev.target_class) {
    res.reasons.push_back("car class exceeds event TargetClass");
  }

  // 2. Check CareerMinEligiblePI floor.
  if (ev.career_min_eligible_pi > 0 && car.shown_pi < ev.career_min_eligible_pi) {
    res.reasons.push_back("PI below CareerMinEligiblePI (" + std::to_string(car.shown_pi) + " < " +
                          std::to_string(ev.career_min_eligible_pi) + ")");
  }

  // 3. Evaluate base ForzaTech restriction fields.
  shift::data::CarProperties base;
  base.year = car.year;
  base.value = car.value;
  base.body_family = car.body_family;
  base.region = car.region_id;
  base.country = car.country_id;
  base.make = static_cast<uint16_t>(car.make_id);
  base.model_family = car.model_family;
  base.drive_type = car.drive_type_id;
  base.rally_upgraded = car.rally_upgraded;
  if (!shift::data::car_passes(ev.restriction, base)) {
    res.reasons.push_back("failed base restriction filter");
  }

  // 4. Evaluate FM3-specific extra_fields bits.
  const uint32_t model_id = (car.car_model_id != 0) ? uint32_t(car.car_model_id) : static_cast<uint32_t>(car.id);
  for (const auto& [bit, val] : ev.restriction.extra_fields) {
    switch (bit) {
      case b::kClass:
        break;  // already verified above
      case b::kFlag1:
        break;  // 0-byte presence flag
      case b::kNumericLimit5:
        if (val > 0 && val <= 999 && static_cast<uint32_t>(car.shown_pi) > val) {
          res.reasons.push_back("PI exceeds numeric limit");
        }
        break;
      case b::kFamilySpecial:
        if (car.family_special != val) {
          res.reasons.push_back("FamilySpecial mismatch");
        }
        break;
      case b::kCarModel:
        if (model_id != val) {
          res.reasons.push_back("CarModel mismatch");
        }
        break;
      case b::kEngineConfig:
        if (car.engine_config_id != val) {
          res.reasons.push_back("EngineConfig mismatch");
        }
        break;
      case b::kEnginePlacement:
        if (car.engine_placement_id != val) {
          res.reasons.push_back("EnginePlacement mismatch");
        }
        break;
      case b::kCylinders:
        if (car.cylinders != val) {
          res.reasons.push_back("Cylinders mismatch");
        }
        break;
      case b::kAspirationMin:
        if (car.aspiration_id < val) {
          res.reasons.push_back("Aspiration below minimum");
        }
        break;
      case b::kAspiration:
        if (car.aspiration_id != val) {
          res.reasons.push_back("Aspiration mismatch");
        }
        break;
      case b::kCarType:
        if (car.car_type_id != val) {
          res.reasons.push_back("CarType mismatch");
        }
        break;
      default:
        break;
    }
  }

  res.eligible = res.reasons.empty();
  return res;
}

bool Fm3CareerCatalog::load_from_vfs(const shift::vfs::VirtualFileSystem& vfs, std::string* err) {
  std::vector<uint8_t> db_bytes;
  if (!vfs.read_file("Media/DB/gamedb.slt", db_bytes, err)) {
    if (!vfs.read_file("media/db/gamedb.slt", db_bytes, err)) {
      return false;
    }
  }
  active_db_bytes_ = db_bytes;
  pending_merges_.clear();
  pending_sqls_.clear();
  patches_applied_.clear();

  // Discover optional Disc 2 / DLC *_merge.slt and .sql overlays in deterministic sorted order.
  const auto files = vfs.list_files("media");
  for (const auto& f : files) {
    if (ends_with_ci(f, "_merge.slt")) {
      std::vector<uint8_t> buf;
      if (vfs.read_file(f, buf, nullptr) && !buf.empty()) {
        pending_merges_.emplace_back(f, std::move(buf));
      }
    } else if (ends_with_ci(f, ".sql") && f.find("db") != std::string::npos) {
      std::vector<uint8_t> buf;
      if (vfs.read_file(f, buf, nullptr) && !buf.empty()) {
        pending_sqls_.emplace_back(f, std::string(buf.begin(), buf.end()));
      }
    }
  }

  sqlite3* db = nullptr;
  if (sqlite3_open(":memory:", &db) != SQLITE_OK) {
    if (err) *err = "sqlite3_open(:memory:) failed";
    if (db) sqlite3_close(db);
    return false;
  }
  bool ok = deserialize_into(db, "main", active_db_bytes_, err);
  if (ok) {
    for (const auto& [label, buf] : pending_merges_) {
      if (merge_sqlite_into(db, buf, label, err)) {
        patches_applied_.push_back(label);
      }
    }
    for (const auto& [label, sql] : pending_sqls_) {
      if (exec_sql_patch(db, sql, label, err)) {
        patches_applied_.push_back(label);
      }
    }
    ok = reload_from_sqlite(db, err);
  }
  sqlite3_close(db);
  return ok;
}

bool Fm3CareerCatalog::load_from_bytes(std::span<const uint8_t> db_bytes, std::string* err) {
  active_db_bytes_.assign(db_bytes.begin(), db_bytes.end());
  pending_merges_.clear();
  pending_sqls_.clear();
  patches_applied_.clear();

  sqlite3* db = nullptr;
  if (sqlite3_open(":memory:", &db) != SQLITE_OK) {
    if (err) *err = "sqlite3_open(:memory:) failed";
    if (db) sqlite3_close(db);
    return false;
  }
  bool ok = deserialize_into(db, "main", active_db_bytes_, err);
  if (ok) ok = reload_from_sqlite(db, err);
  sqlite3_close(db);
  return ok;
}

bool Fm3CareerCatalog::apply_merge_sqlite(std::span<const uint8_t> merge_bytes, std::string_view label,
                                          std::string* err) {
  if (active_db_bytes_.empty()) {
    if (err) *err = "cannot merge overlay before loading base database";
    return false;
  }
  pending_merges_.emplace_back(std::string(label), std::vector<uint8_t>(merge_bytes.begin(), merge_bytes.end()));

  sqlite3* db = nullptr;
  if (sqlite3_open(":memory:", &db) != SQLITE_OK) {
    if (err) *err = "sqlite3_open(:memory:) failed";
    if (db) sqlite3_close(db);
    return false;
  }
  bool ok = deserialize_into(db, "main", active_db_bytes_, err);
  patches_applied_.clear();
  if (ok) {
    for (const auto& [l, buf] : pending_merges_) {
      if (!merge_sqlite_into(db, buf, l, err)) {
        ok = false;
        break;
      }
      patches_applied_.push_back(l);
    }
  }
  if (ok) {
    for (const auto& [l, sql] : pending_sqls_) {
      if (!exec_sql_patch(db, sql, l, err)) {
        ok = false;
        break;
      }
      patches_applied_.push_back(l);
    }
  }
  if (ok) ok = reload_from_sqlite(db, err);
  sqlite3_close(db);
  return ok;
}

bool Fm3CareerCatalog::apply_sql_patch(std::string_view sql_text, std::string_view label, std::string* err) {
  if (active_db_bytes_.empty()) {
    if (err) *err = "cannot apply SQL patch before loading base database";
    return false;
  }
  pending_sqls_.emplace_back(std::string(label), std::string(sql_text));

  sqlite3* db = nullptr;
  if (sqlite3_open(":memory:", &db) != SQLITE_OK) {
    if (err) *err = "sqlite3_open(:memory:) failed";
    if (db) sqlite3_close(db);
    return false;
  }
  bool ok = deserialize_into(db, "main", active_db_bytes_, err);
  patches_applied_.clear();
  if (ok) {
    for (const auto& [l, buf] : pending_merges_) {
      if (!merge_sqlite_into(db, buf, l, err)) {
        ok = false;
        break;
      }
      patches_applied_.push_back(l);
    }
  }
  if (ok) {
    for (const auto& [l, sql] : pending_sqls_) {
      if (!exec_sql_patch(db, sql, l, err)) {
        ok = false;
        break;
      }
      patches_applied_.push_back(l);
    }
  }
  if (ok) ok = reload_from_sqlite(db, err);
  sqlite3_close(db);
  return ok;
}

bool Fm3CareerCatalog::reload_from_sqlite(void* sqlite_db, std::string* err) {
  auto* db = static_cast<sqlite3*>(sqlite_db);
  if (!db) {
    if (err) *err = "null sqlite3 handle";
    return false;
  }

  std::unordered_map<std::string, std::string> table_exact;
  std::unordered_map<std::string, std::vector<std::string>> cols_by_table;
  for (const auto& t : list_schema_tables(db, "main")) {
    const std::string low = to_lower_ascii(t);
    table_exact[low] = t;
    cols_by_table[low] = list_table_columns(db, "main", t);
  }

  champ_series_.clear();
  events_.clear();
  races_.clear();
  car_classes_.clear();
  scoring_.clear();
  grid_ordering_.clear();
  player_levels_.clear();
  driver_rewards_.clear();
  part_discounts_.clear();
  tuning_options_.clear();
  cars_.clear();
  restriction_rows_total_ = 0;
  restriction_rows_decoded_ = 0;

  // 1. CarClasses
  if (auto it = table_exact.find("carclasses"); it != table_exact.end()) {
    ColSelector sel(cols_by_table["carclasses"]);
    const int c_id = sel.pick({"Id", "ID", "ClassID"});
    const int c_name = sel.pick({"DisplayName", "Name", "ClassName", "StringID"});
    const int c_raw_min = sel.pick({"MinPerformanceIndex", "RawMin", "MinPI"});
    const int c_raw_max = sel.pick({"MaxPerformanceIndex", "RawMax", "MaxPI"});
    const int c_shown = sel.pick({"DisplayMaxPI", "ShownMax", "MaxDisplayPI", "DisplayMaxPerformanceIndex",
                                  "DisplayMax", "MaxShownPI"});
    if (!sel.selected.empty()) {
      const std::string sql = "SELECT " + sel.select_list() + " FROM " + quote_id(it->second);
      sqlite3_stmt* st = nullptr;
      if (sqlite3_prepare_v2(db, sql.c_str(), -1, &st, nullptr) == SQLITE_OK) {
        while (sqlite3_step(st) == SQLITE_ROW) {
          Fm3CarClassBand b;
          b.id = static_cast<int32_t>(col_i64(st, c_id, static_cast<int64_t>(car_classes_.size())));
          b.name = col_text(st, c_name);
          b.raw_min = col_f64(st, c_raw_min, 0.0);
          b.raw_max = col_f64(st, c_raw_max, 1.0);
          b.shown_max = static_cast<int32_t>(col_i64(st, c_shown, 999));
          car_classes_.push_back(std::move(b));
        }
        sqlite3_finalize(st);
      }
    }
    std::sort(car_classes_.begin(), car_classes_.end(),
              [](const Fm3CarClassBand& a, const Fm3CarClassBand& b) { return a.id < b.id; });
  }
  if (car_classes_.empty()) car_classes_ = builtin_fm3_classes();

  // 2. ChampSeries
  std::unordered_set<int64_t> champ_event_ids;
  if (auto it = table_exact.find("champseries"); it != table_exact.end()) {
    ColSelector sel(cols_by_table["champseries"]);
    const int c_season = sel.pick({"Season", "SeasonID", "SeasonId", "Year", "ID", "Id", "SeriesID"});
    const int c_event = sel.pick({"EventID", "EventId", "ChampEventID", "ChampionshipEventID"});
    const int c_class = sel.pick({"TargetClass", "ClassID", "CarClassID"});
    const int c_name = sel.pick({"Name", "SeriesName", "DisplayName"});
    if (!sel.selected.empty()) {
      const std::string sql = "SELECT " + sel.select_list() + " FROM " + quote_id(it->second);
      sqlite3_stmt* st = nullptr;
      if (sqlite3_prepare_v2(db, sql.c_str(), -1, &st, nullptr) == SQLITE_OK) {
        int32_t idx = 1;
        while (sqlite3_step(st) == SQLITE_ROW) {
          Fm3ChampSeries cs;
          const int32_t raw_season = static_cast<int32_t>(col_i64(st, c_season, idx));
          cs.season = (raw_season >= 1 && raw_season <= 6) ? raw_season : idx;
          cs.event_id = col_i64(st, c_event, 0);
          cs.target_class = static_cast<int32_t>(
              col_i64(st, c_class, Fm3SeasonPlayDirector::season_target_class(cs.season)));
          cs.name = col_text(st, c_name);
          if (cs.name.empty()) {
            cs.name = "Season " + std::to_string(cs.season) + " World Championship";
          }
          if (cs.event_id > 0) champ_event_ids.insert(cs.event_id);
          champ_series_.push_back(std::move(cs));
          ++idx;
        }
        sqlite3_finalize(st);
      }
    }
    std::sort(champ_series_.begin(), champ_series_.end(),
              [](const Fm3ChampSeries& a, const Fm3ChampSeries& b) { return a.season < b.season; });
  }

  // 3. EventRestrictions (decoded with restriction_rules_fm3())
  std::unordered_map<int64_t, shift::data::RestrictionSet> restriction_by_event;
  if (auto it = table_exact.find("eventrestrictions"); it != table_exact.end()) {
    ColSelector sel(cols_by_table["eventrestrictions"]);
    const int c_ev = sel.pick({"EventID", "EventId", "ID", "Id"});
    const int c_val = sel.pick({"Value", "RestrictionValue"});
    const auto fm3_rules = shift::data::restriction_rules_fm3();
    if (c_ev >= 0 && c_val >= 0) {
      const std::string sql = "SELECT " + sel.select_list() + " FROM " + quote_id(it->second);
      sqlite3_stmt* st = nullptr;
      if (sqlite3_prepare_v2(db, sql.c_str(), -1, &st, nullptr) == SQLITE_OK) {
        while (sqlite3_step(st) == SQLITE_ROW) {
          const int64_t ev_id = col_i64(st, c_ev, 0);
          const std::string val = col_text(st, c_val);
          ++restriction_rows_total_;
          if (!val.empty()) {
            const auto dec = shift::data::decode_restriction_value(val, fm3_rules);
            if (dec.ok()) {
              ++restriction_rows_decoded_;
              restriction_by_event[ev_id] = dec.set;
            }
          }
        }
        sqlite3_finalize(st);
      }
    }
  }

  // 4. Events
  if (auto it = table_exact.find("events"); it != table_exact.end()) {
    ColSelector sel(cols_by_table["events"]);
    const int c_id = sel.pick({"EventID", "Id", "ID"});
    const int c_name = sel.pick({"Name", "DisplayName", "EventName"});
    const int c_lvl = sel.pick({"Level", "MinLevel", "DriverLevel"});
    const int c_cls = sel.pick({"TargetClass", "ClassID"});
    const int c_min_pi = sel.pick({"CareerMinEligiblePI", "MinEligiblePI", "MinPI"});
    const int c_gmask = sel.pick({"GroupMask"});
    const int c_dpat = sel.pick({"DayPattern"});
    const int c_cash = sel.pick({"CashPrize", "CashReward", "Prize"});
    const int c_series = sel.pick({"SeriesPrize", "ChampionshipPrize"});
    const int c_nraces = sel.pick({"NumberOfRaces", "NumRaces"});
    const int c_ndrv = sel.pick({"NumberOfDrivers", "NumDrivers", "MaxDrivers"});
    const int c_gt = sel.pick({"GameTypeId", "GameTypeID", "GamePlayTypeID", "CareerTypeID"});
    const int c_sc = sel.pick({"ScoringID", "ScoringId"});
    const int c_dlc = sel.pick({"IsDLC", "IsDlc"});
    if (!sel.selected.empty()) {
      const std::string sql = "SELECT " + sel.select_list() + " FROM " + quote_id(it->second);
      sqlite3_stmt* st = nullptr;
      if (sqlite3_prepare_v2(db, sql.c_str(), -1, &st, nullptr) == SQLITE_OK) {
        while (sqlite3_step(st) == SQLITE_ROW) {
          Fm3EventDef ev;
          ev.id = col_i64(st, c_id);
          ev.name = col_text(st, c_name);
          if (ev.name.empty()) ev.name = "Event " + std::to_string(ev.id);
          ev.level = static_cast<int32_t>(col_i64(st, c_lvl, 0));
          ev.target_class = static_cast<int32_t>(col_i64(st, c_cls, -1));
          ev.career_min_eligible_pi = static_cast<int32_t>(col_i64(st, c_min_pi, 0));
          ev.group_mask = static_cast<uint32_t>(col_i64(st, c_gmask, 0));
          ev.day_pattern = static_cast<uint32_t>(col_i64(st, c_dpat, 0));
          ev.cash_prize = col_i64(st, c_cash, 2500);
          ev.series_prize = col_i64(st, c_series, 0);
          ev.number_of_races = std::max<int32_t>(1, static_cast<int32_t>(col_i64(st, c_nraces, 1)));
          ev.number_of_drivers = std::max<int32_t>(1, static_cast<int32_t>(col_i64(st, c_ndrv, 8)));
          ev.game_type_id = static_cast<int32_t>(col_i64(st, c_gt, 0));
          ev.scoring_id = static_cast<int32_t>(col_i64(st, c_sc, 0));
          ev.is_dlc = col_i64(st, c_dlc, 0) != 0;
          ev.is_championship = (champ_event_ids.count(ev.id) > 0) || (ev.series_prize > 0);
          if (auto rit = restriction_by_event.find(ev.id); rit != restriction_by_event.end()) {
            ev.restriction = rit->second;
          }
          events_.push_back(std::move(ev));
        }
        sqlite3_finalize(st);
      }
    }
  }

  // 5. Races
  if (auto it = table_exact.find("races"); it != table_exact.end()) {
    ColSelector sel(cols_by_table["races"]);
    const int c_id = sel.pick({"RaceID", "Id", "ID"});
    const int c_ev = sel.pick({"EventID", "EventId"});
    const int c_trk = sel.pick({"TrackID", "TrackId"});
    const int c_rib = sel.pick({"RibbonIndex", "TrackRibbonID", "RibbonID"});
    const int c_laps = sel.pick({"Laps", "NumLaps", "NumberOfLaps"});
    const int c_seq = sel.pick({"RaceIndex", "OrderIndex", "Sequence", "RaceOrder"});
    const int c_gt = sel.pick({"GameTypeId", "GameTypeID", "GamePlayTypeID"});
    const int c_win = sel.pick({"WinningsScalar", "CashScalar", "WinningsMultiplier"});
    const int c_drift = sel.pick({"DriftScoreScalar", "DriftScalar"});
    const int c_dist = sel.pick({"DistanceMeters", "DragDistance", "Distance"});
    if (!sel.selected.empty()) {
      const std::string sql = "SELECT " + sel.select_list() + " FROM " + quote_id(it->second);
      sqlite3_stmt* st = nullptr;
      if (sqlite3_prepare_v2(db, sql.c_str(), -1, &st, nullptr) == SQLITE_OK) {
        while (sqlite3_step(st) == SQLITE_ROW) {
          Fm3RaceDef r;
          r.id = col_i64(st, c_id);
          r.event_id = col_i64(st, c_ev);
          r.track_id = col_i64(st, c_trk);
          r.ribbon_index = static_cast<int32_t>(col_i64(st, c_rib, 0));
          r.laps = std::max<int32_t>(1, static_cast<int32_t>(col_i64(st, c_laps, 3)));
          r.race_index = static_cast<int32_t>(col_i64(st, c_seq, 0));
          r.game_type_id = static_cast<int32_t>(col_i64(st, c_gt, 0));
          r.winnings_scalar = col_f64(st, c_win, 1.0);
          if (!(r.winnings_scalar > 0.0)) r.winnings_scalar = 1.0;
          r.drift_score_scalar = col_f64(st, c_drift, 1.0);
          if (!(r.drift_score_scalar > 0.0)) r.drift_score_scalar = 1.0;
          r.distance_m = col_f64(st, c_dist, 0.0);
          races_.push_back(std::move(r));
        }
        sqlite3_finalize(st);
      }
    }
  }

  // 6. EventScoring (handles both tall per-place rows and wide Place1..Place8 rows)
  if (auto it = table_exact.find("eventscoring"); it != table_exact.end()) {
    const auto& cols = cols_by_table["eventscoring"];
    ColSelector sel(cols);
    const int c_id = sel.pick({"ScoringID", "ScoringId", "Id", "ID"});
    const int c_place = sel.pick({"Place", "Position", "FinishPosition", "Rank"});
    const int c_pts = sel.pick({"Points", "Score", "ChampPoints"});
    const int c_share = sel.pick({"CashShare", "CashPercent", "PayoutShare", "WinningsScale", "PercentOfPrize"});
    std::array<int, 8> c_wide_pts{};
    std::array<int, 8> c_wide_cash{};
    c_wide_pts.fill(-1);
    c_wide_cash.fill(-1);
    static constexpr const char* kPlaceNames[8] = {"1", "2", "3", "4", "5", "6", "7", "8"};
    static constexpr const char* kOrdinals[8] = {"First", "Second", "Third", "Fourth",
                                                 "Fifth", "Sixth",  "Seventh", "Eighth"};
    for (int p = 0; p < 8; ++p) {
      const std::string pnum = kPlaceNames[p];
      const std::string ord = kOrdinals[p];
      const std::string pts_a = "Points" + pnum;
      const std::string pts_b = "Place" + pnum;
      const std::string pts_c = "Score" + pnum;
      const std::string pts_d = ord + "Place";
      const std::string cash_a = "Cash" + pnum;
      const std::string cash_b = "CashShare" + pnum;
      const std::string cash_c = "CashPercent" + pnum;
      const std::string cash_d = "Payout" + pnum;
      const std::string cash_e = ord + "Cash";
      c_wide_pts[size_t(p)] = sel.pick({pts_a, pts_b, pts_c, ord, pts_d});
      c_wide_cash[size_t(p)] = sel.pick({cash_a, cash_b, cash_c, cash_d, cash_e});
    }
    if (!sel.selected.empty()) {
      std::unordered_map<int32_t, Fm3EventScoring> by_id;
      const std::string sql = "SELECT " + sel.select_list() + " FROM " + quote_id(it->second);
      sqlite3_stmt* st = nullptr;
      if (sqlite3_prepare_v2(db, sql.c_str(), -1, &st, nullptr) == SQLITE_OK) {
        while (sqlite3_step(st) == SQLITE_ROW) {
          const int32_t sid = static_cast<int32_t>(col_i64(st, c_id, 0));
          auto& sc = by_id[sid];
          sc.scoring_id = sid;
          if (c_place >= 0) {
            Fm3ScoringEntry e;
            e.place = static_cast<int32_t>(col_i64(st, c_place, 1));
            e.points = static_cast<int32_t>(col_i64(st, c_pts, std::max(0, 22 - e.place * 2)));
            double sh = col_f64(st, c_share, -1.0);
            if (sh > 1.0) sh *= 0.01;  // normalize percentage [0..100] -> [0..1]
            if (sh < 0.0) sh = default_event_scoring(sid).cash_share_for_place(e.place);
            e.cash_share = sh;
            sc.places.push_back(e);
          } else {
            const auto fallback = default_event_scoring(sid);
            for (int p = 0; p < 8; ++p) {
              if (c_wide_pts[size_t(p)] < 0 && c_wide_cash[size_t(p)] < 0) continue;
              Fm3ScoringEntry e;
              e.place = p + 1;
              e.points = static_cast<int32_t>(
                  col_i64(st, c_wide_pts[size_t(p)], fallback.points_for_place(e.place)));
              double sh = col_f64(st, c_wide_cash[size_t(p)], -1.0);
              if (sh > 1.0) sh *= 0.01;
              if (sh < 0.0) sh = fallback.cash_share_for_place(e.place);
              e.cash_share = sh;
              sc.places.push_back(e);
            }
          }
        }
        sqlite3_finalize(st);
      }
      for (auto& [_, sc] : by_id) {
        std::sort(sc.places.begin(), sc.places.end(),
                  [](const Fm3ScoringEntry& a, const Fm3ScoringEntry& b) { return a.place < b.place; });
        scoring_.push_back(std::move(sc));
      }
    }
  }
  if (scoring_.empty()) scoring_.push_back(default_event_scoring(0));

  // 7. CareerGridOrdering
  if (auto it = table_exact.find("careergridordering"); it != table_exact.end()) {
    ColSelector sel(cols_by_table["careergridordering"]);
    const int c_id = sel.pick({"Id", "ID", "OrderingID"});
    const int c_name = sel.pick({"Name", "DisplayName"});
    const int c_method = sel.pick({"OrderBy", "Method", "GridOrderingType"});
    const int c_rev = sel.pick({"Reverse", "IsReversed", "Descending"});
    if (!sel.selected.empty()) {
      const std::string sql = "SELECT " + sel.select_list() + " FROM " + quote_id(it->second);
      sqlite3_stmt* st = nullptr;
      if (sqlite3_prepare_v2(db, sql.c_str(), -1, &st, nullptr) == SQLITE_OK) {
        while (sqlite3_step(st) == SQLITE_ROW) {
          Fm3GridOrderingRule g;
          g.id = static_cast<int32_t>(col_i64(st, c_id));
          g.name = col_text(st, c_name);
          g.method = static_cast<int32_t>(col_i64(st, c_method, 0));
          g.reverse = col_i64(st, c_rev, 0) != 0;
          grid_ordering_.push_back(std::move(g));
        }
        sqlite3_finalize(st);
      }
    }
  }

  // 8. PlayerLevelDef
  if (auto it = table_exact.find("playerleveldef"); it != table_exact.end()) {
    ColSelector sel(cols_by_table["playerleveldef"]);
    const int c_lvl = sel.pick({"Level", "PlayerLevel", "Id", "ID"});
    const int c_xp = sel.pick({"XP", "Xp", "RequiredXP", "MinXP", "PointsRequired", "TotalXP", "Points"});
    const int c_title = sel.pick({"Title", "Name", "DisplayName"});
    if (!sel.selected.empty()) {
      const std::string sql = "SELECT " + sel.select_list() + " FROM " + quote_id(it->second);
      sqlite3_stmt* st = nullptr;
      if (sqlite3_prepare_v2(db, sql.c_str(), -1, &st, nullptr) == SQLITE_OK) {
        int32_t seq = 1;
        while (sqlite3_step(st) == SQLITE_ROW) {
          Fm3PlayerLevelDef d;
          d.level = static_cast<int32_t>(col_i64(st, c_lvl, seq));
          d.min_xp = col_i64(st, c_xp, 0);
          d.title = col_text(st, c_title);
          player_levels_.push_back(std::move(d));
          ++seq;
        }
        sqlite3_finalize(st);
      }
    }
    // Normalize 0-based Id tables (0..49) to 1-based Driver Level (1..50).
    if (!player_levels_.empty()) {
      std::sort(player_levels_.begin(), player_levels_.end(),
                [](const Fm3PlayerLevelDef& a, const Fm3PlayerLevelDef& b) { return a.level < b.level; });
      if (player_levels_.front().level == 0) {
        for (auto& d : player_levels_) d.level += 1;
      }
    }
  }
  if (player_levels_.empty()) player_levels_ = builtin_player_levels();

  // 9. Rewards_DriverLevelv3 (fallback to Rewards_DriverLevel if present)
  {
    auto it = table_exact.find("rewards_driverlevelv3");
    if (it == table_exact.end()) it = table_exact.find("rewards_driverlevel");
    if (it != table_exact.end()) {
      ColSelector sel(cols_by_table[it->first]);
      const int c_lvl = sel.pick({"Level", "DriverLevel", "PlayerLevel", "Id", "ID"});
      const int c_init = sel.pick({"InitialCarID", "InitialCarId", "StarterCarID", "GroupID"});
      const int c_car = sel.pick({"CarID", "CarId", "RewardCarID", "CarOrdinal", "Ordinal"});
      const int c_cash = sel.pick({"Cash", "Credits", "BonusCash", "CashReward"});
      if (!sel.selected.empty()) {
        const std::string sql = "SELECT " + sel.select_list() + " FROM " + quote_id(it->second);
        sqlite3_stmt* st = nullptr;
        if (sqlite3_prepare_v2(db, sql.c_str(), -1, &st, nullptr) == SQLITE_OK) {
          while (sqlite3_step(st) == SQLITE_ROW) {
            Fm3DriverLevelReward r;
            r.driver_level = static_cast<int32_t>(col_i64(st, c_lvl, 0));
            r.initial_car_id = col_i64(st, c_init, 0);
            r.reward_car_id = col_i64(st, c_car, 0);
            r.bonus_credits = col_i64(st, c_cash, 0);
            if (r.driver_level > 0 && (r.reward_car_id > 0 || r.bonus_credits > 0)) {
              driver_rewards_.push_back(r);
            }
          }
          sqlite3_finalize(st);
        }
      }
    }
  }

  // 10. Rewards_CarPartDiscounts
  if (auto it = table_exact.find("rewards_carpartdiscounts"); it != table_exact.end()) {
    ColSelector sel(cols_by_table["rewards_carpartdiscounts"]);
    const int c_lvl = sel.pick({"Level", "CarLevel", "AffinityLevel", "Id", "ID"});
    const int c_disc = sel.pick({"Discount", "DiscountPercent", "PartDiscount", "PercentOff", "DiscountPercentage"});
    const int c_xp = sel.pick({"XP", "RequiredXP", "PointsRequired", "MinXP"});
    const int c_make = sel.pick({"MakeID", "CarMakeId", "MakeId"});
    if (!sel.selected.empty()) {
      const std::string sql = "SELECT " + sel.select_list() + " FROM " + quote_id(it->second);
      sqlite3_stmt* st = nullptr;
      if (sqlite3_prepare_v2(db, sql.c_str(), -1, &st, nullptr) == SQLITE_OK) {
        int32_t row_idx = 0;
        while (sqlite3_step(st) == SQLITE_ROW) {
          Fm3CarPartDiscount d;
          d.level = static_cast<int32_t>(col_i64(st, c_lvl, row_idx));
          double raw_disc = col_f64(st, c_disc, 0.0);
          if (raw_disc > 0.0 && raw_disc <= 1.0) raw_disc *= 100.0;
          d.discount_percent = static_cast<int32_t>(std::llround(raw_disc));
          d.required_xp = col_i64(st, c_xp, 0);
          d.make_id = col_i64(st, c_make, 0);
          part_discounts_.push_back(d);
          ++row_idx;
        }
        sqlite3_finalize(st);
      }
    }
    std::sort(part_discounts_.begin(), part_discounts_.end(),
              [](const Fm3CarPartDiscount& a, const Fm3CarPartDiscount& b) {
                if (a.make_id != b.make_id) return a.make_id < b.make_id;
                return a.level < b.level;
              });
  }
  if (part_discounts_.empty()) part_discounts_ = builtin_part_discounts();

  // 11. Tuning_Options
  if (auto it = table_exact.find("tuning_options"); it != table_exact.end()) {
    ColSelector sel(cols_by_table["tuning_options"]);
    const int c_id = sel.pick({"Id", "ID", "OptionID"});
    const int c_name = sel.pick({"Name", "OptionName", "Key", "DisplayName"});
    const int c_cat = sel.pick({"Category", "CategoryID", "GroupID"});
    const int c_min = sel.pick({"MinVal", "MinValue", "Min"});
    const int c_max = sel.pick({"MaxVal", "MaxValue", "Max"});
    const int c_def = sel.pick({"DefaultVal", "DefaultValue", "Default"});
    const int c_step = sel.pick({"Step", "Increment", "StepSize"});
    const int c_unit = sel.pick({"Units", "Unit"});
    if (!sel.selected.empty()) {
      const std::string sql = "SELECT " + sel.select_list() + " FROM " + quote_id(it->second);
      sqlite3_stmt* st = nullptr;
      if (sqlite3_prepare_v2(db, sql.c_str(), -1, &st, nullptr) == SQLITE_OK) {
        while (sqlite3_step(st) == SQLITE_ROW) {
          Fm3TuningOption opt;
          opt.id = static_cast<int32_t>(col_i64(st, c_id));
          opt.name = col_text(st, c_name);
          opt.category = static_cast<int32_t>(col_i64(st, c_cat, 0));
          opt.min_val = col_f64(st, c_min, 0.0);
          opt.max_val = col_f64(st, c_max, 1.0);
          opt.default_val = col_f64(st, c_def, 0.5);
          opt.step = col_f64(st, c_step, 0.05);
          opt.unit = col_text(st, c_unit);
          tuning_options_.push_back(std::move(opt));
        }
        sqlite3_finalize(st);
      }
    }
  }

  // 12. Data_Car (extended FM3 attributes for restriction checking)
  if (auto it = table_exact.find("data_car"); it != table_exact.end()) {
    ColSelector sel(cols_by_table["data_car"]);
    const int c_id = sel.pick({"Id", "ID"});
    const int c_make = sel.pick({"MakeID"});
    const int c_year = sel.pick({"Year"});
    const int c_cost = sel.pick({"BaseCost"});
    const int c_cls = sel.pick({"ClassID"});
    const int c_pi = sel.pick({"PerformanceIndex"});
    const int c_disp = sel.pick({"DisplayName"});
    const int c_media = sel.pick({"MediaName"});
    const int c_bf = sel.pick({"FamilyBodyID", "BodyFamilyID"});
    const int c_fs = sel.pick({"FamilySpecialID", "SpecialFamilyID"});
    const int c_reg = sel.pick({"RegionID"});
    const int c_ctry = sel.pick({"CountryID"});
    const int c_mf = sel.pick({"FamilyModelID", "ModelFamilyID"});
    const int c_drv = sel.pick({"DriveTypeID"});
    const int c_ecfg = sel.pick({"EngineConfigID", "EngineConfigurationID"});
    const int c_eplc = sel.pick({"EnginePlacementID"});
    const int c_cyl = sel.pick({"NumCylinders", "CylinderID", "Cylinders"});
    const int c_asp = sel.pick({"AspirationID", "StockAspirationID"});
    const int c_ctype = sel.pick({"CarTypeID"});
    const int c_w = sel.pick({"CurbWeight"});
    const auto gbands = to_garage_class_bands();
    if (!sel.selected.empty()) {
      const std::string sql = "SELECT " + sel.select_list() + " FROM " + quote_id(it->second);
      sqlite3_stmt* st = nullptr;
      if (sqlite3_prepare_v2(db, sql.c_str(), -1, &st, nullptr) == SQLITE_OK) {
        while (sqlite3_step(st) == SQLITE_ROW) {
          Fm3CarSpec c;
          c.id = col_i64(st, c_id);
          c.make_id = col_i64(st, c_make);
          c.year = static_cast<uint32_t>(col_i64(st, c_year, 2009));
          c.value = static_cast<uint32_t>(std::max<int64_t>(0, col_i64(st, c_cost, 0)));
          c.class_id = static_cast<int32_t>(col_i64(st, c_cls, 0));
          const double pi_raw = col_f64(st, c_pi, 0.25);
          if (pi_raw <= 1.5) {
            c.raw_pi = pi_raw;
            c.shown_pi = garage::shown_index(pi_raw, gbands);
          } else {
            c.shown_pi = static_cast<int32_t>(std::llround(pi_raw));
            c.raw_pi = std::clamp(pi_raw / 999.0, 0.0, 1.0);
          }
          c.display_name = col_text(st, c_disp);
          c.media_name = col_text(st, c_media);
          c.body_family = static_cast<uint8_t>(col_i64(st, c_bf, 0));
          c.family_special = static_cast<uint8_t>(col_i64(st, c_fs, 0));
          c.region_id = static_cast<uint8_t>(col_i64(st, c_reg, 0));
          c.country_id = static_cast<uint8_t>(col_i64(st, c_ctry, 0));
          c.model_family = static_cast<uint16_t>(col_i64(st, c_mf, 0));
          c.car_model_id = static_cast<uint16_t>(c.id & 0xFFFF);
          c.drive_type_id = static_cast<uint8_t>(col_i64(st, c_drv, 2));
          c.engine_config_id = static_cast<uint8_t>(col_i64(st, c_ecfg, 0));
          c.engine_placement_id = static_cast<uint8_t>(col_i64(st, c_eplc, 0));
          c.cylinders = static_cast<uint8_t>(col_i64(st, c_cyl, 4));
          c.aspiration_id = static_cast<uint8_t>(col_i64(st, c_asp, 1));
          c.car_type_id = static_cast<uint8_t>(col_i64(st, c_ctype, 1));
          c.curb_weight_kg = col_f64(st, c_w, 1400.0);
          cars_.push_back(std::move(c));
        }
        sqlite3_finalize(st);
      }
    }
  }

  rebuild_indices();
  return true;
}

void Fm3CareerCatalog::rebuild_indices() {
  event_by_id_.clear();
  for (size_t i = 0; i < events_.size(); ++i) event_by_id_[events_[i].id] = i;
  scoring_by_id_.clear();
  for (size_t i = 0; i < scoring_.size(); ++i) scoring_by_id_[scoring_[i].scoring_id] = i;
  car_by_id_.clear();
  for (size_t i = 0; i < cars_.size(); ++i) car_by_id_[cars_[i].id] = i;
}

Fm3CareerCatalog Fm3CareerCatalog::make_synthetic() {
  Fm3CareerCatalog cat;
  cat.car_classes_ = builtin_fm3_classes();
  cat.scoring_.push_back(default_event_scoring(1));
  cat.player_levels_ = builtin_player_levels();
  cat.part_discounts_ = builtin_part_discounts();
  cat.grid_ordering_ = {
      {1, "PI Ascending", 0, false},
      {2, "PI Descending", 0, true},
      {3, "Points Standing", 1, true},
  };
  cat.tuning_options_ = {
      {1, "TirePressureFront", 0, 15.0, 55.0, 30.0, 0.5, "PSI"},
      {2, "TirePressureRear", 0, 15.0, 55.0, 30.0, 0.5, "PSI"},
      {3, "FinalDrive", 1, 2.20, 6.10, 3.70, 0.05, ""},
      {4, "FrontCamber", 2, -5.0, 5.0, -1.2, 0.1, "deg"},
      {5, "RearDownforce", 6, 100.0, 1400.0, 680.0, 10.0, "N"},
  };

  // 6 retail-matching Season Play Championship Series -> Events 507, 57, 58, 502, 501, 59.
  static constexpr std::array<int64_t, 6> kChampEventIds{507, 57, 58, 502, 501, 59};
  static constexpr std::array<int32_t, 6> kChampClasses{1, 3, 5, 7, 8, 9};
  static constexpr std::array<int32_t, 6> kChampMinPi{150, 300, 450, 650, 750, 850};
  for (int s = 0; s < 6; ++s) {
    Fm3ChampSeries cs;
    cs.season = s + 1;
    cs.event_id = kChampEventIds[size_t(s)];
    cs.target_class = kChampClasses[size_t(s)];
    cs.name = "Season " + std::to_string(s + 1) + " Championship (" +
              Fm3SeasonPlayDirector::season_class_name(s + 1) + ")";
    cat.champ_series_.push_back(cs);

    Fm3EventDef ev;
    ev.id = cs.event_id;
    ev.name = cs.name;
    ev.level = s * 5;
    ev.target_class = cs.target_class;
    ev.career_min_eligible_pi = kChampMinPi[size_t(s)];
    ev.cash_prize = 5000LL * (s + 1);
    ev.series_prize = 20000LL * (s + 1);
    ev.number_of_races = 3;
    ev.number_of_drivers = 8;
    ev.scoring_id = 1;
    ev.is_championship = true;
    cat.events_.push_back(ev);

    for (int r = 0; r < 3; ++r) {
      Fm3RaceDef race;
      race.id = ev.id * 10 + r + 1;
      race.event_id = ev.id;
      race.track_id = 100 + r;
      race.ribbon_index = 0;
      race.laps = 3 + s;
      race.race_index = r;
      race.winnings_scalar = 1.0;
      race.drift_score_scalar = 1.0;
      cat.races_.push_back(race);
    }
  }

  // Add standard weekday & Event List events across classes F..R1.
  for (int cls = 0; cls <= 9; ++cls) {
    for (int k = 0; k < 4; ++k) {
      Fm3EventDef ev;
      ev.id = 1000 + cls * 10 + k;
      ev.name = "Class " + cat.car_classes_[size_t(cls)].name + " Series #" + std::to_string(k + 1);
      ev.level = std::max(0, cls * 3 - 2);
      ev.target_class = cls;
      ev.career_min_eligible_pi = std::max(100, (cls > 0 ? cat.car_classes_[size_t(cls - 1)].shown_max - 30 : 100));
      ev.cash_prize = 2000LL * (cls + 1) + 500LL * k;
      ev.series_prize = 0;
      ev.number_of_races = 1 + (k % 2);
      ev.number_of_drivers = 8;
      ev.scoring_id = 1;
      cat.events_.push_back(ev);

      Fm3RaceDef race;
      race.id = ev.id * 10 + 1;
      race.event_id = ev.id;
      race.track_id = 100 + k;
      race.laps = 3;
      race.winnings_scalar = 1.0;
      cat.races_.push_back(race);
    }
  }

  // Milestone prize cars keyed by (driver_level, initial_car_id).
  cat.driver_rewards_ = {
      {2, 101, 201, 5000},
      {2, 102, 202, 5000},
      {5, 0, 205, 10000},
      {10, 0, 210, 25000},
      {25, 0, 225, 75000},
      {50, 0, 250, 250000},
  };

  // Synthetic starter & class cars.
  cat.cars_ = {
      {101, 10, 2009, 15000, 1, 0.25, 250, "Synthetic Hatch E", "SYN_HATCH_E", 1, 0, 1, 1, 10, 101, 1, 1, 1, 4, 1, 1,
       false, 1180.0},
      {102, 20, 2009, 32000, 3, 0.40, 400, "Synthetic Coupe C", "SYN_COUPE_C", 2, 0, 2, 2, 20, 102, 2, 2, 1, 6, 1, 1,
       false, 1420.0},
      {103, 30, 2010, 95000, 5, 0.58, 580, "Synthetic GT A", "SYN_GT_A", 2, 1, 2, 3, 30, 103, 3, 3, 2, 10, 1, 1, false,
       1560.0},
      {104, 30, 2010, 350000, 7, 0.78, 780, "Synthetic GT2 R3", "SYN_GT2_R3", 3, 2, 2, 3, 31, 104, 2, 3, 2, 8, 2, 2,
       false, 1240.0},
      {105, 40, 2010, 650000, 8, 0.86, 860, "Synthetic GT1 R2", "SYN_GT1_R2", 3, 2, 3, 4, 40, 105, 2, 3, 2, 12, 2, 2,
       false, 1120.0},
      {106, 40, 2010, 1500000, 9, 0.96, 960, "Synthetic LMP1 R1", "SYN_LMP1_R1", 4, 3, 3, 4, 41, 106, 2, 4, 2, 10, 3,
       3, false, 925.0},
  };

  cat.rebuild_indices();
  return cat;
}

const Fm3EventDef* Fm3CareerCatalog::find_event(int64_t event_id) const {
  auto it = event_by_id_.find(event_id);
  return (it == event_by_id_.end()) ? nullptr : &events_[it->second];
}

const Fm3ChampSeries* Fm3CareerCatalog::find_champ_series_for_season(int season) const {
  for (const auto& cs : champ_series_) {
    if (cs.season == season) return &cs;
  }
  return nullptr;
}

const Fm3EventScoring* Fm3CareerCatalog::find_scoring(int32_t scoring_id) const {
  auto it = scoring_by_id_.find(scoring_id);
  if (it != scoring_by_id_.end()) return &scoring_[it->second];
  return scoring_.empty() ? nullptr : &scoring_.front();
}

const Fm3CarSpec* Fm3CareerCatalog::find_car(int64_t car_id) const {
  auto it = car_by_id_.find(car_id);
  return (it == car_by_id_.end()) ? nullptr : &cars_[it->second];
}

std::vector<const Fm3RaceDef*> Fm3CareerCatalog::races_for_event(int64_t event_id) const {
  std::vector<const Fm3RaceDef*> out;
  for (const auto& r : races_) {
    if (r.event_id == event_id) out.push_back(&r);
  }
  std::sort(out.begin(), out.end(), [](const Fm3RaceDef* a, const Fm3RaceDef* b) {
    if (a->race_index != b->race_index) return a->race_index < b->race_index;
    return a->id < b->id;
  });
  return out;
}

std::vector<garage::ClassBand> Fm3CareerCatalog::to_garage_class_bands() const {
  std::vector<garage::ClassBand> out;
  const auto& src = car_classes_.empty() ? builtin_fm3_classes() : car_classes_;
  out.reserve(src.size());
  for (const auto& b : src) {
    garage::ClassBand gb;
    gb.raw_max = b.raw_max;
    gb.shown_max = static_cast<double>(b.shown_max);
    gb.name = b.name;
    out.push_back(std::move(gb));
  }
  return out;
}

// -----------------------------------------------------------------------------
// Fm3SeasonPlayDirector
// -----------------------------------------------------------------------------

int Fm3SeasonPlayDirector::season_target_class(int year) {
  static constexpr std::array<int, 6> kSeasonClasses{1, 3, 5, 7, 8, 9};  // E, C, A, R3, R2, R1
  const int idx = std::clamp(year - 1, 0, 5);
  return kSeasonClasses[size_t(idx)];
}

const char* Fm3SeasonPlayDirector::season_class_name(int year) {
  static constexpr std::array<const char*, 6> kNames{"E", "C", "A", "R3", "R2", "R1"};
  const int idx = std::clamp(year - 1, 0, 5);
  return kNames[size_t(idx)];
}

void Fm3SeasonPlayDirector::configure(const Fm3Calendar* calendar, const Fm3CareerCatalog* catalog) {
  calendar_ = calendar;
  catalog_ = catalog;
  reset();
}

void Fm3SeasonPlayDirector::reset() {
  state_ = Fm3SeasonState{};
  state_.year = 1;
  state_.week = 0;
  state_.day_of_week = 0;
  state_.current_target_class = season_target_class(1);
  // Advance to the first scheduled race day if day 0 is an off-day.
  if (calendar_ && calendar_->valid()) {
    for (size_t idx = 0; idx < Fm3Calendar::kTotalDays; ++idx) {
      if (calendar_->days[idx].is_race_day()) {
        state_.week = static_cast<int>(idx / Fm3Calendar::kDaysPerWeek);
        state_.day_of_week = static_cast<int>(idx % Fm3Calendar::kDaysPerWeek);
        break;
      }
    }
  }
}

Fm3DayType Fm3SeasonPlayDirector::current_day_type() const {
  if (!calendar_ || !calendar_->valid()) return Fm3DayType::kStandardWeekday;
  const Fm3CalendarDay* d = calendar_->day_at(static_cast<size_t>(std::max(0, state_.week)),
                                              static_cast<size_t>(std::clamp(state_.day_of_week, 0, 6)));
  return d ? d->kind() : Fm3DayType::kOffDay;
}

const Fm3ChampSeries* Fm3SeasonPlayDirector::current_championship_series() const {
  if (!catalog_) return nullptr;
  return catalog_->find_champ_series_for_season(state_.year);
}

std::vector<const Fm3EventDef*> Fm3SeasonPlayDirector::generate_weekly_choices(const Fm3CarSpec& active_car,
                                                                               int driver_level,
                                                                               size_t max_choices) const {
  std::vector<const Fm3EventDef*> out;
  if (!catalog_ || max_choices == 0) return out;

  const Fm3DayType dt = current_day_type();
  if (dt == Fm3DayType::kChampionshipCup) {
    if (const Fm3ChampSeries* cs = current_championship_series()) {
      if (const Fm3EventDef* ev = catalog_->find_event(cs->event_id)) {
        out.push_back(ev);
        return out;
      }
    }
  }

  std::unordered_set<int64_t> done(state_.completed_season_events.begin(), state_.completed_season_events.end());
  struct Candidate {
    const Fm3EventDef* ev = nullptr;
    int score = 0;
  };
  std::vector<Candidate> cands;

  for (const auto& ev : catalog_->events()) {
    if (ev.is_championship) continue;
    if (driver_level < ev.level) continue;
    if (!evaluate_car_eligibility(ev, active_car).eligible) continue;

    int score = 0;
    if (!done.count(ev.id)) score += 100;
    if (ev.target_class == state_.current_target_class) {
      score += 50;
    } else if (ev.target_class >= 0) {
      score += std::max(0, 30 - std::abs(ev.target_class - state_.current_target_class) * 6);
    }
    if (ev.target_class == active_car.class_id) score += 25;
    cands.push_back(Candidate{&ev, score});
  }

  std::stable_sort(cands.begin(), cands.end(), [](const Candidate& a, const Candidate& b) {
    if (a.score != b.score) return a.score > b.score;
    return a.ev->id < b.ev->id;
  });

  // Deterministic rotation by (year, week) among equally scored events for fresh weekly variety.
  const size_t offset = cands.empty() ? 0 : (static_cast<size_t>(state_.year * 7 + state_.week) % cands.size());
  for (size_t i = 0; i < cands.size() && out.size() < max_choices; ++i) {
    out.push_back(cands[(i + offset) % cands.size()].ev);
  }
  return out;
}

bool Fm3SeasonPlayDirector::start_championship(int64_t event_id, int field_size) {
  if (!catalog_) return false;
  const Fm3EventDef* ev = catalog_->find_event(event_id);
  if (!ev) return false;

  const int drivers = std::clamp(field_size, 2, 12);
  state_.active_championship = true;
  state_.active_championship_event_id = event_id;
  state_.active_championship_race_index = 0;
  state_.active_championship_total_races = std::max(1, ev->number_of_races);
  state_.standings.clear();
  state_.standings.reserve(static_cast<size_t>(drivers));
  for (int i = 0; i < drivers; ++i) {
    Fm3ChampionshipStanding st;
    st.driver_index = i;
    st.is_player = (i == 0);
    st.label = (i == 0) ? "PLAYER" : ("AI_" + std::to_string(i));
    st.points = 0;
    st.wins = 0;
    state_.standings.push_back(std::move(st));
  }
  return true;
}

Fm3ChampionshipRaceOutcome Fm3SeasonPlayDirector::record_championship_race(int player_place,
                                                                           const std::vector<int>& field_places) {
  Fm3ChampionshipRaceOutcome out;
  if (!state_.active_championship || !catalog_) return out;

  const Fm3EventDef* ev = catalog_->find_event(state_.active_championship_event_id);
  const Fm3EventScoring* scoring = ev ? catalog_->find_scoring(ev->scoring_id) : nullptr;
  const Fm3EventScoring fallback = default_event_scoring(0);
  const Fm3EventScoring& sc = scoring ? *scoring : fallback;

  const int n = static_cast<int>(state_.standings.size());
  const int p_place = std::clamp(player_place, 1, std::max(1, n));

  // Assign finish places to every driver in the championship standings.
  std::vector<int> places(static_cast<size_t>(n), 0);
  if (field_places.size() == static_cast<size_t>(n)) {
    places = field_places;
  } else {
    places[0] = p_place;
    int next_place = 1;
    for (int i = 1; i < n; ++i) {
      if (next_place == p_place) ++next_place;
      places[size_t(i)] = next_place++;
    }
  }

  for (auto& st : state_.standings) {
    const int idx = st.driver_index;
    const int finish = (idx >= 0 && idx < n) ? places[size_t(idx)] : n;
    const int pts = sc.points_for_place(finish);
    st.points += pts;
    if (finish == 1) st.wins += 1;
    if (st.is_player) out.race_points_awarded = pts;
  }

  std::sort(state_.standings.begin(), state_.standings.end(),
            [](const Fm3ChampionshipStanding& a, const Fm3ChampionshipStanding& b) {
              if (a.points != b.points) return a.points > b.points;
              if (a.wins != b.wins) return a.wins > b.wins;
              if (a.is_player != b.is_player) return a.is_player;
              return a.driver_index < b.driver_index;
            });

  for (size_t i = 0; i < state_.standings.size(); ++i) {
    if (state_.standings[i].is_player) {
      out.overall_standing = static_cast<int>(i + 1);
      break;
    }
  }

  state_.active_championship_race_index += 1;
  if (state_.active_championship_race_index >= state_.active_championship_total_races) {
    out.championship_finished = true;
    state_.active_championship = false;
    mark_event_completed(state_.active_championship_event_id);
    if (ev && ev->series_prize > 0) {
      if (out.overall_standing == 1) {
        out.series_prize_awarded = ev->series_prize;
        out.won_championship = true;
        state_.championships_won += 1;
      } else if (out.overall_standing == 2) {
        out.series_prize_awarded = (ev->series_prize * 65) / 100;
      } else if (out.overall_standing == 3) {
        out.series_prize_awarded = (ev->series_prize * 40) / 100;
      }
    }
  }
  return out;
}

void Fm3SeasonPlayDirector::mark_event_completed(int64_t event_id) {
  if (std::find(state_.completed_season_events.begin(), state_.completed_season_events.end(), event_id) ==
      state_.completed_season_events.end()) {
    state_.completed_season_events.push_back(event_id);
  }
}

bool Fm3SeasonPlayDirector::advance_day() {
  if (!calendar_ || !calendar_->valid()) {
    state_.day_of_week = (state_.day_of_week + 1) % 7;
    if (state_.day_of_week == 0) state_.week += 1;
    if (state_.week >= static_cast<int>(Fm3Calendar::kWeeks)) return rollover_season();
    return true;
  }

  size_t cur = static_cast<size_t>(std::max(0, state_.week)) * Fm3Calendar::kDaysPerWeek +
               static_cast<size_t>(std::clamp(state_.day_of_week, 0, 6));
  for (size_t idx = cur + 1; idx < Fm3Calendar::kTotalDays; ++idx) {
    if (calendar_->days[idx].is_race_day()) {
      state_.week = static_cast<int>(idx / Fm3Calendar::kDaysPerWeek);
      state_.day_of_week = static_cast<int>(idx % Fm3Calendar::kDaysPerWeek);
      return true;
    }
  }
  return rollover_season();
}

bool Fm3SeasonPlayDirector::advance_week() {
  state_.week += 1;
  state_.day_of_week = 0;
  if (state_.week >= static_cast<int>(Fm3Calendar::kWeeks)) {
    return rollover_season();
  }
  if (calendar_ && calendar_->valid()) {
    const size_t base = static_cast<size_t>(state_.week) * Fm3Calendar::kDaysPerWeek;
    for (size_t d = 0; d < Fm3Calendar::kDaysPerWeek; ++d) {
      if (calendar_->days[base + d].is_race_day()) {
        state_.day_of_week = static_cast<int>(d);
        break;
      }
    }
  }
  return true;
}

bool Fm3SeasonPlayDirector::rollover_season() {
  if (state_.year >= kTotalSeasons) {
    state_.season_play_complete = true;
    return false;
  }
  state_.year += 1;
  state_.week = 0;
  state_.day_of_week = 0;
  state_.current_target_class = season_target_class(state_.year);
  state_.active_championship = false;
  state_.active_championship_event_id = 0;
  state_.active_championship_race_index = 0;
  state_.active_championship_total_races = 0;
  state_.standings.clear();
  if (calendar_ && calendar_->valid()) {
    for (size_t idx = 0; idx < Fm3Calendar::kTotalDays; ++idx) {
      if (calendar_->days[idx].is_race_day()) {
        state_.week = static_cast<int>(idx / Fm3Calendar::kDaysPerWeek);
        state_.day_of_week = static_cast<int>(idx % Fm3Calendar::kDaysPerWeek);
        break;
      }
    }
  }
  return true;
}

// -----------------------------------------------------------------------------
// Fm3EventList
// -----------------------------------------------------------------------------

const char* to_string(Fm3Trophy trophy) {
  switch (trophy) {
    case Fm3Trophy::kNone:
      return "None";
    case Fm3Trophy::kBronze:
      return "Bronze";
    case Fm3Trophy::kSilver:
      return "Silver";
    case Fm3Trophy::kGold:
      return "Gold";
  }
  return "None";
}

Fm3Trophy trophy_for_place(int finish_place) {
  if (finish_place == 1) return Fm3Trophy::kGold;
  if (finish_place == 2) return Fm3Trophy::kSilver;
  if (finish_place == 3) return Fm3Trophy::kBronze;
  return Fm3Trophy::kNone;
}

std::vector<const Fm3EventDef*> Fm3EventList::unlocked_events(int driver_level) const {
  std::vector<const Fm3EventDef*> out;
  if (!catalog_) return out;
  for (const auto& ev : catalog_->events()) {
    if (is_unlocked(ev, driver_level)) out.push_back(&ev);
  }
  return out;
}

std::vector<const Fm3EventDef*> Fm3EventList::eligible_events(const Fm3CarSpec& car, int driver_level) const {
  std::vector<const Fm3EventDef*> out;
  if (!catalog_) return out;
  for (const auto& ev : catalog_->events()) {
    if (!is_unlocked(ev, driver_level)) continue;
    if (evaluate_car_eligibility(ev, car).eligible) out.push_back(&ev);
  }
  return out;
}

Fm3Trophy Fm3EventList::record_event_result(int64_t event_id, int finish_place, int races_completed, int total_races) {
  auto& prog = progress_[event_id];
  prog.event_id = event_id;
  prog.total_races = std::max(prog.total_races, std::max(1, total_races));
  prog.races_completed = std::max(prog.races_completed, std::max(0, races_completed));
  if (finish_place > 0 && (prog.best_place == 0 || finish_place < prog.best_place)) {
    prog.best_place = finish_place;
  }
  const Fm3Trophy earned = trophy_for_place(finish_place);
  if (static_cast<uint8_t>(earned) > static_cast<uint8_t>(prog.trophy)) {
    prog.trophy = earned;
  }
  return prog.trophy;
}

Fm3Trophy Fm3EventList::trophy_for(int64_t event_id) const {
  auto it = progress_.find(event_id);
  return (it == progress_.end()) ? Fm3Trophy::kNone : it->second.trophy;
}

int Fm3EventList::best_place_for(int64_t event_id) const {
  auto it = progress_.find(event_id);
  return (it == progress_.end()) ? 0 : it->second.best_place;
}

const Fm3EventProgress* Fm3EventList::progress_for(int64_t event_id) const {
  auto it = progress_.find(event_id);
  return (it == progress_.end()) ? nullptr : &it->second;
}

void Fm3EventList::set_progress(const Fm3EventProgress& prog) {
  progress_[prog.event_id] = prog;
}

Fm3CompletionSummary Fm3EventList::completion_summary() const {
  Fm3CompletionSummary s;
  s.total_events = catalog_ ? catalog_->events().size() : progress_.size();
  for (const auto& [_, p] : progress_) {
    if (p.trophy != Fm3Trophy::kNone) {
      ++s.completed_events;
      if (p.trophy == Fm3Trophy::kGold) {
        ++s.gold_count;
      } else if (p.trophy == Fm3Trophy::kSilver) {
        ++s.silver_count;
      } else if (p.trophy == Fm3Trophy::kBronze) {
        ++s.bronze_count;
      }
    }
  }
  if (s.total_events > 0) {
    s.completion_pct = 100.0 * double(s.completed_events) / double(s.total_events);
    s.gold_pct = 100.0 * double(s.gold_count) / double(s.total_events);
  }
  return s;
}

}  // namespace shift::games::fm3
