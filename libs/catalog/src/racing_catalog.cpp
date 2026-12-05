#include "shift/catalog/racing_catalog.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <limits>
#include <set>
#include <unordered_set>

#include <sqlite3.h>

namespace shift::catalog {
namespace fs = std::filesystem;

namespace {

std::string to_lower_ascii(std::string_view s) {
  std::string out;
  out.reserve(s.size());
  for (unsigned char c : s) out.push_back(static_cast<char>(std::tolower(c)));
  return out;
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

bool col_has_value(sqlite3_stmt* st, int idx) {
  return idx >= 0 && sqlite3_column_type(st, idx) != SQLITE_NULL;
}

constexpr double kPi = 3.14159265358979323846;

int32_t normalize_performance_index(double raw) {
  if (!std::isfinite(raw) || raw <= 0.0) return 0;
  if (raw <= 1.5) {
    return std::clamp(static_cast<int32_t>(std::lround(raw * 999.0)), 100, 999);
  }
  return static_cast<int32_t>(std::lround(raw));
}

double normalize_curb_weight_kg(double raw) {
  if (!std::isfinite(raw) || raw <= 0.0) return 0.0;
  return (raw > 1.0 && raw < 100.0) ? (raw * 100.0) : raw;
}

struct CylinderInfo {
  int32_t count = 0;
  bool is_rotary = false;
};

CylinderInfo fallback_cylinder_info(int64_t id) {
  switch (id) {
    case 1:
      return {4, false};
    case 2:
      return {5, false};
    case 3:
      return {6, false};
    case 4:
      return {8, false};
    case 5:
      return {10, false};
    case 6:
      return {12, false};
    case 7:
      return {16, false};
    case 8:
      return {2, true};
    case 9:
      return {3, true};
    case 10:
      return {0, false};
    case 11:
      return {3, false};
    case 12:
      return {4, true};
    default:
      return {0, false};
  }
}

char fallback_aspiration_code(int64_t id) {
  switch (id) {
    case 2:
    case 3:
    case 4:
    case 7:
      return 'T';
    case 5:
    case 6:
      return 'S';
    case 1:
    case 8:
    default:
      return 'N';
  }
}

char decode_aspiration_name(std::string_view name, int64_t id) {
  const std::string low = to_lower_ascii(name);
  if (low.find("turbo") != std::string::npos) return 'T';
  if (low.find("supercharg") != std::string::npos || low.find("dsc") != std::string::npos ||
      low.find("csc") != std::string::npos || low.find("blower") != std::string::npos || low == "sc" ||
      low.find(" sc") != std::string::npos || low.find("/sc") != std::string::npos) {
    return 'S';
  }
  if (low.find("natural") != std::string::npos || low == "na" || low.find("none") != std::string::npos ||
      low.find("electric") != std::string::npos) {
    return 'N';
  }
  return fallback_aspiration_code(id);
}

bool decode_packed_rgb(sqlite3_stmt* st, int idx, std::array<float, 3>& out_rgb) {
  if (!col_has_value(st, idx)) return false;
  uint32_t packed = 0;
  const int col_type = sqlite3_column_type(st, idx);
  if (col_type == SQLITE_INTEGER || col_type == SQLITE_FLOAT) {
    const int64_t raw = sqlite3_column_int64(st, idx);
    if (raw < 0) return false;
    packed = static_cast<uint32_t>(raw) & 0x00FFFFFFu;
  } else if (col_type == SQLITE_TEXT) {
    const std::string text = col_text(st, idx);
    if (text.empty()) return false;
    std::string_view sv = text;
    if (sv.starts_with("#")) {
      sv.remove_prefix(1);
    } else if (sv.starts_with("0x") || sv.starts_with("0X")) {
      sv.remove_prefix(2);
    }
    if (sv.empty()) return false;
    char* end = nullptr;
    const unsigned long val = std::strtoul(std::string(sv).c_str(), &end, 16);
    if (!end || *end != '\0') return false;
    packed = static_cast<uint32_t>(val) & 0x00FFFFFFu;
  } else {
    return false;
  }
  const uint32_t r = (packed >> 16) & 0xFFu;
  const uint32_t g = (packed >> 8) & 0xFFu;
  const uint32_t b = packed & 0xFFu;
  out_rgb = {
      static_cast<float>(r) / 255.0f,
      static_cast<float>(g) / 255.0f,
      static_cast<float>(b) / 255.0f,
  };
  return true;
}

std::vector<double> synthesize_gear_ratios(int32_t num_gears) {
  switch (std::clamp(num_gears, 4, 8)) {
    case 4:
      return {3.25, 1.98, 1.34, 0.96};
    case 5:
      return {3.35, 2.05, 1.42, 1.05, 0.82};
    case 7:
      return {3.68, 2.42, 1.76, 1.36, 1.08, 0.88, 0.72};
    case 8:
      return {4.20, 2.78, 2.00, 1.52, 1.21, 0.98, 0.81, 0.67};
    case 6:
    default:
      return {3.42, 2.18, 1.54, 1.18, 0.94, 0.76};
  }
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

// Helper to build a SELECT statement using only columns that actually exist in `table`.
struct ColSelector {
  std::unordered_map<std::string, std::string> avail;  // lower -> exact spelling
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

}  // namespace

struct ForzaSqliteCatalog::SqliteState {
  sqlite3* db = nullptr;
  std::unordered_map<std::string, std::string> table_exact;  // lower -> exact name
  std::unordered_map<std::string, std::vector<std::string>> cols_by_table_lower;

  ~SqliteState() { close(); }
  void close() {
    if (db) {
      sqlite3_close(db);
      db = nullptr;
    }
    table_exact.clear();
    cols_by_table_lower.clear();
  }

  void index_schema() {
    table_exact.clear();
    cols_by_table_lower.clear();
    if (!db) return;
    for (const auto& t : list_schema_tables(db, "main")) {
      const std::string low = to_lower_ascii(t);
      table_exact[low] = t;
      cols_by_table_lower[low] = list_table_columns(db, "main", t);
    }
  }
};

ForzaSqliteCatalog::ForzaSqliteCatalog() : state_(std::make_unique<SqliteState>()) {}
ForzaSqliteCatalog::~ForzaSqliteCatalog() = default;

bool ForzaSqliteCatalog::open_bytes(std::span<const uint8_t> db_bytes, std::string_view profile_hint,
                                    std::string* error) {
  state_->close();
  schema_ = CatalogSchemaInfo{};
  profile_hint_ = to_lower_ascii(profile_hint);

  if (sqlite3_open(":memory:", &state_->db) != SQLITE_OK) {
    if (error) *error = state_->db ? sqlite3_errmsg(state_->db) : "sqlite3_open failed";
    state_->close();
    return false;
  }
  if (!deserialize_into(state_->db, "main", db_bytes, error)) {
    state_->close();
    return false;
  }
  return refresh(error);
}

bool ForzaSqliteCatalog::open_file(const fs::path& db_path, std::string_view profile_hint, std::string* error) {
  std::ifstream f(db_path, std::ios::binary | std::ios::ate);
  if (!f) {
    if (error) *error = "cannot open database file: " + db_path.string();
    return false;
  }
  const std::streamoff sz = f.tellg();
  if (sz <= 0) {
    if (error) *error = "empty database file: " + db_path.string();
    return false;
  }
  std::vector<uint8_t> bytes(static_cast<size_t>(sz));
  f.seekg(0, std::ios::beg);
  if (!f.read(reinterpret_cast<char*>(bytes.data()), sz)) {
    if (error) *error = "read failed: " + db_path.string();
    return false;
  }
  return open_bytes(bytes, profile_hint, error);
}

bool ForzaSqliteCatalog::load_from_vfs(const shift::vfs::VirtualFileSystem& vfs, const ft360::Forza360Layout& layout,
                                       std::string* error) {
  std::vector<uint8_t> db_bytes;
  if (!vfs.read_file(layout.db_rel_path, db_bytes, error)) return false;
  return open_bytes(db_bytes, layout.game_id, error);
}

bool ForzaSqliteCatalog::apply_merge_sqlite(std::span<const uint8_t> merge_bytes, std::string_view origin_label,
                                            std::string* error, bool auto_refresh) {
  if (!state_->db) {
    if (error) *error = "catalog database not open";
    return false;
  }
  char* errmsg = nullptr;
  if (sqlite3_exec(state_->db, "ATTACH DATABASE ':memory:' AS patch_overlay", nullptr, nullptr, &errmsg) !=
      SQLITE_OK) {
    if (error) *error = errmsg ? errmsg : "ATTACH failed";
    sqlite3_free(errmsg);
    return false;
  }
  auto detach = [&]() { sqlite3_exec(state_->db, "DETACH DATABASE patch_overlay", nullptr, nullptr, nullptr); };

  if (!deserialize_into(state_->db, "patch_overlay", merge_bytes, error)) {
    detach();
    return false;
  }

  state_->index_schema();
  const auto patch_tables = list_schema_tables(state_->db, "patch_overlay");
  if (sqlite3_exec(state_->db, "BEGIN", nullptr, nullptr, &errmsg) != SQLITE_OK) {
    if (error) *error = errmsg ? errmsg : "BEGIN failed";
    sqlite3_free(errmsg);
    detach();
    return false;
  }

  for (const auto& pt : patch_tables) {
    const std::string low = to_lower_ascii(pt);
    auto mit = state_->table_exact.find(low);
    if (mit == state_->table_exact.end()) continue;

    const auto& main_cols = state_->cols_by_table_lower[low];
    const auto patch_cols = list_table_columns(state_->db, "patch_overlay", pt);
    std::unordered_set<std::string> main_set;
    for (const auto& c : main_cols) main_set.insert(to_lower_ascii(c));

    std::vector<std::string> common;
    for (const auto& c : patch_cols) {
      if (main_set.count(to_lower_ascii(c))) common.push_back(c);
    }
    if (common.empty()) continue;

    std::string col_list;
    for (size_t i = 0; i < common.size(); ++i) {
      if (i) col_list += ", ";
      col_list += quote_id(common[i]);
    }
    const std::string sql = "INSERT OR REPLACE INTO main." + quote_id(mit->second) + " (" + col_list + ") SELECT " +
                            col_list + " FROM patch_overlay." + quote_id(pt);
    if (sqlite3_exec(state_->db, sql.c_str(), nullptr, nullptr, &errmsg) != SQLITE_OK) {
      if (error) *error = "merge table " + pt + ": " + (errmsg ? errmsg : "error");
      sqlite3_free(errmsg);
      sqlite3_exec(state_->db, "ROLLBACK", nullptr, nullptr, nullptr);
      detach();
      return false;
    }
  }

  if (sqlite3_exec(state_->db, "COMMIT", nullptr, nullptr, &errmsg) != SQLITE_OK) {
    if (error) *error = errmsg ? errmsg : "COMMIT failed";
    sqlite3_free(errmsg);
    sqlite3_exec(state_->db, "ROLLBACK", nullptr, nullptr, nullptr);
    detach();
    return false;
  }
  detach();
  schema_.patches_applied.emplace_back(origin_label);
  return auto_refresh ? refresh(error) : true;
}

bool ForzaSqliteCatalog::apply_sql_patch(std::string_view sql_text, std::string_view origin_label, std::string* error,
                                         bool auto_refresh) {
  if (!state_->db) {
    if (error) *error = "catalog database not open";
    return false;
  }
  char* errmsg = nullptr;
  if (sqlite3_exec(state_->db, "BEGIN", nullptr, nullptr, &errmsg) != SQLITE_OK) {
    if (error) *error = errmsg ? errmsg : "BEGIN failed";
    sqlite3_free(errmsg);
    return false;
  }
  const std::string sql_copy(sql_text);
  if (sqlite3_exec(state_->db, sql_copy.c_str(), nullptr, nullptr, &errmsg) != SQLITE_OK) {
    if (error) *error = "sql patch (" + std::string(origin_label) + "): " + (errmsg ? errmsg : "error");
    sqlite3_free(errmsg);
    sqlite3_exec(state_->db, "ROLLBACK", nullptr, nullptr, nullptr);
    return false;
  }
  if (sqlite3_exec(state_->db, "COMMIT", nullptr, nullptr, &errmsg) != SQLITE_OK) {
    if (error) *error = errmsg ? errmsg : "COMMIT failed";
    sqlite3_free(errmsg);
    sqlite3_exec(state_->db, "ROLLBACK", nullptr, nullptr, nullptr);
    return false;
  }
  schema_.patches_applied.emplace_back(origin_label);
  return auto_refresh ? refresh(error) : true;
}

bool ForzaSqliteCatalog::has_table(std::string_view table_name) const {
  return state_->table_exact.count(to_lower_ascii(table_name)) > 0;
}

bool ForzaSqliteCatalog::has_column(std::string_view table_name, std::string_view column_name) const {
  auto it = state_->cols_by_table_lower.find(to_lower_ascii(table_name));
  if (it == state_->cols_by_table_lower.end()) return false;
  const std::string col_low = to_lower_ascii(column_name);
  for (const auto& c : it->second) {
    if (to_lower_ascii(c) == col_low) return true;
  }
  return false;
}

std::vector<std::string> ForzaSqliteCatalog::table_names() const {
  std::vector<std::string> out;
  out.reserve(state_->table_exact.size());
  for (const auto& [_, exact] : state_->table_exact) out.push_back(exact);
  std::sort(out.begin(), out.end());
  return out;
}

bool ForzaSqliteCatalog::refresh(std::string* error) {
  if (!state_->db) {
    if (error) *error = "catalog database not open";
    return false;
  }

  state_->index_schema();
  const auto kept_patches = schema_.patches_applied;
  schema_ = CatalogSchemaInfo{};
  schema_.patches_applied = kept_patches;
  schema_.table_count = state_->table_exact.size();
  schema_.has_road_trips = has_table("RoadTrips");
  schema_.has_perks = has_table("Perks");
  schema_.has_digital_gauges = has_table("List_DigitalGauges");
  schema_.has_champ_series = has_table("ChampSeries");
  schema_.has_event_buckets = has_column("EventRestrictions", "BucketId");

  if (!profile_hint_.empty()) {
    schema_.detected_profile = profile_hint_;
  } else if (schema_.has_road_trips && schema_.has_perks) {
    schema_.detected_profile = "fh2";
  } else if (has_table("CareerWristbandLevels") || has_table("FirstTimeCareerDrivers")) {
    schema_.detected_profile = "fh1";
  } else if (schema_.has_digital_gauges || schema_.has_champ_series) {
    schema_.detected_profile = has_table("Autovista") ? "fm4" : "fm3";
  } else {
    schema_.detected_profile = "generic";
  }

  makes_.clear();
  cars_.clear();
  tracks_.clear();
  events_.clear();
  car_by_id_.clear();
  car_by_media_.clear();
  make_by_id_.clear();
  track_by_id_.clear();

  // 1. List_CarMake
  if (auto it = state_->table_exact.find("list_carmake"); it != state_->table_exact.end()) {
    ColSelector sel(state_->cols_by_table_lower["list_carmake"]);
    const int c_id = sel.pick({"ID", "Id"});
    const int c_name = sel.pick({"DisplayName", "Name"});
    const int c_code = sel.pick({"ManufacturerCode"});
    const int c_country = sel.pick({"CountryID"});
    const int c_icon = sel.pick({"IconPath"});
    if (!sel.selected.empty()) {
      const std::string sql = "SELECT " + sel.select_list() + " FROM " + quote_id(it->second);
      sqlite3_stmt* st = nullptr;
      if (sqlite3_prepare_v2(state_->db, sql.c_str(), -1, &st, nullptr) == SQLITE_OK) {
        while (sqlite3_step(st) == SQLITE_ROW) {
          CatalogMake m;
          m.id = col_i64(st, c_id);
          m.display_name = col_text(st, c_name);
          m.manufacturer_code = col_text(st, c_code);
          m.country_id = col_i64(st, c_country);
          m.icon_path = col_text(st, c_icon);
          make_by_id_[m.id] = makes_.size();
          makes_.push_back(std::move(m));
        }
        sqlite3_finalize(st);
      }
    }
  }

  // 1b. Optional List_Cylinders, List_Aspiration, and Combo_Colors lookup maps for Data_Car.
  std::unordered_map<int64_t, CylinderInfo> cylinders_by_id;
  if (has_table("List_Cylinders")) {
    auto it = state_->table_exact.find("list_cylinders");
    auto cit = state_->cols_by_table_lower.find("list_cylinders");
    if (it != state_->table_exact.end() && cit != state_->cols_by_table_lower.end()) {
      ColSelector sel(cit->second);
      const int c_id = sel.pick({"Id", "ID"});
      const int c_num = sel.pick({"NumCylinders", "Cylinders"});
      const int c_rot = sel.pick({"IsRotary", "Rotary"});
      const int c_disp = sel.pick({"DisplayName", "Name"});
      if (c_id >= 0 && c_num >= 0) {
        const std::string sql = "SELECT " + sel.select_list() + " FROM " + quote_id(it->second);
        sqlite3_stmt* st = nullptr;
        if (sqlite3_prepare_v2(state_->db, sql.c_str(), -1, &st, nullptr) == SQLITE_OK) {
          while (sqlite3_step(st) == SQLITE_ROW) {
            if (!col_has_value(st, c_id)) continue;
            const int64_t id = col_i64(st, c_id);
            CylinderInfo info;
            info.count = static_cast<int32_t>(col_i64(st, c_num, 0));
            if (c_rot >= 0 && col_has_value(st, c_rot)) {
              info.is_rotary = col_i64(st, c_rot, 0) != 0;
            } else if (c_disp >= 0) {
              const std::string low = to_lower_ascii(col_text(st, c_disp));
              info.is_rotary =
                  (low.find("rotary") != std::string::npos || low.find("wankel") != std::string::npos);
            }
            cylinders_by_id[id] = info;
          }
          sqlite3_finalize(st);
        }
      }
    }
  }

  std::unordered_map<int64_t, char> aspiration_by_id;
  if (has_table("List_Aspiration")) {
    auto it = state_->table_exact.find("list_aspiration");
    auto cit = state_->cols_by_table_lower.find("list_aspiration");
    if (it != state_->table_exact.end() && cit != state_->cols_by_table_lower.end()) {
      ColSelector sel(cit->second);
      const int c_id = sel.pick({"Id", "ID"});
      const int c_name = sel.pick({"Name"});
      const int c_disp = sel.pick({"DisplayName"});
      if (c_id >= 0) {
        const std::string sql = "SELECT " + sel.select_list() + " FROM " + quote_id(it->second);
        sqlite3_stmt* st = nullptr;
        if (sqlite3_prepare_v2(state_->db, sql.c_str(), -1, &st, nullptr) == SQLITE_OK) {
          while (sqlite3_step(st) == SQLITE_ROW) {
            if (!col_has_value(st, c_id)) continue;
            const int64_t id = col_i64(st, c_id);
            std::string label = col_text(st, c_name);
            if (label.empty()) label = col_text(st, c_disp);
            aspiration_by_id[id] = decode_aspiration_name(label, id);
          }
          sqlite3_finalize(st);
        }
      }
    }
  }

  struct HeroPaintInfo {
    std::array<float, 3> rgb{0.82f, 0.14f, 0.12f};
    bool metallic = true;
    int64_t sequence = std::numeric_limits<int64_t>::max();
  };
  std::unordered_map<int64_t, HeroPaintInfo> hero_paint_by_car;
  if (has_table("Combo_Colors")) {
    auto it = state_->table_exact.find("combo_colors");
    auto cit = state_->cols_by_table_lower.find("combo_colors");
    if (it != state_->table_exact.end() && cit != state_->cols_by_table_lower.end()) {
      ColSelector sel(cit->second);
      const int c_ord = sel.pick({"Ordinal", "CarID", "CarId"});
      const int c_seq = sel.pick({"Sequence"});
      const int c_met = sel.pick({"Metallic"});
      const int c_rgb = sel.pick({"RGB"});
      if (c_ord >= 0 && c_rgb >= 0) {
        std::string sql = "SELECT " + sel.select_list() + " FROM " + quote_id(it->second) + " WHERE " +
                          quote_id(sel.selected[static_cast<size_t>(c_rgb)]) + " IS NOT NULL";
        if (c_seq >= 0) {
          sql += " ORDER BY COALESCE(" + quote_id(sel.selected[static_cast<size_t>(c_seq)]) + ", 2147483647) ASC";
        }
        sqlite3_stmt* st = nullptr;
        if (sqlite3_prepare_v2(state_->db, sql.c_str(), -1, &st, nullptr) == SQLITE_OK) {
          while (sqlite3_step(st) == SQLITE_ROW) {
            if (!col_has_value(st, c_ord)) continue;
            std::array<float, 3> rgb{};
            if (!decode_packed_rgb(st, c_rgb, rgb)) continue;
            const int64_t ordinal = col_i64(st, c_ord);
            const int64_t seq = (c_seq >= 0 && col_has_value(st, c_seq))
                                    ? col_i64(st, c_seq)
                                    : std::numeric_limits<int64_t>::max();
            auto existing = hero_paint_by_car.find(ordinal);
            if (existing == hero_paint_by_car.end() || seq < existing->second.sequence) {
              HeroPaintInfo info;
              info.rgb = rgb;
              info.metallic = (c_met >= 0) ? (col_has_value(st, c_met) && col_f64(st, c_met, 0.0) != 0.0) : true;
              info.sequence = seq;
              hero_paint_by_car[ordinal] = info;
            }
          }
          sqlite3_finalize(st);
        }
      }
    }
  }

  // 2. Data_Car
  if (auto it = state_->table_exact.find("data_car"); it != state_->table_exact.end()) {
    ColSelector sel(state_->cols_by_table_lower["data_car"]);
    const int c_id = sel.pick({"Id", "ID"});
    const int c_make = sel.pick({"MakeID"});
    const int c_year = sel.pick({"Year"});
    const int c_disp = sel.pick({"DisplayName"});
    const int c_short = sel.pick({"ModelShort"});
    const int c_media = sel.pick({"MediaName"});
    const int c_cls = sel.pick({"ClassID"});
    const int c_cost = sel.pick({"BaseCost"});
    const int c_pi = sel.pick({"PerformanceIndex"});
    const int c_drive = sel.pick({"DriveTypeID"});
    const int c_region = sel.pick({"RegionID"});
    const int c_country = sel.pick({"CountryID"});
    const int c_wheel = sel.pick({"StockWheelID"});
    const int c_gauge = sel.pick({"GaugeID"});
    const int c_weight = sel.pick({"CurbWeight"});
    const int c_sel = sel.pick({"IsSelectable"});
    const int c_drv = sel.pick({"IsDrivable"});
    const int c_uni = sel.pick({"IsUnicorn"});
    const int c_liv = sel.pick({"HasLivery"});
    const int c_rliv = sel.pick({"HasRaceLivery"});
    const int c_r_spd = sel.pick({"SpeedRating"});
    const int c_r_hnd = sel.pick({"HandlingRating"});
    const int c_r_acc = sel.pick({"AccelerationRating"});
    const int c_r_lnc = sel.pick({"LaunchRating"});
    const int c_r_brk = sel.pick({"BrakingRating"});
    const int c_cyl = has_column(it->second, "CylinderID") ? sel.pick({"CylinderID"}) : -1;
    const int c_asp = has_column(it->second, "AspirationTypeId")
                          ? sel.pick({"AspirationTypeId"})
                          : (has_column(it->second, "AspirationID") ? sel.pick({"AspirationID"}) : -1);
    if (!sel.selected.empty()) {
      const std::string sql = "SELECT " + sel.select_list() + " FROM " + quote_id(it->second);
      sqlite3_stmt* st = nullptr;
      if (sqlite3_prepare_v2(state_->db, sql.c_str(), -1, &st, nullptr) == SQLITE_OK) {
        while (sqlite3_step(st) == SQLITE_ROW) {
          CatalogCar c;
          c.id = col_i64(st, c_id);
          c.make_id = col_i64(st, c_make);
          c.year = static_cast<int32_t>(col_i64(st, c_year));
          c.display_name = col_text(st, c_disp);
          c.model_short = col_text(st, c_short);
          c.media_name = col_text(st, c_media);
          c.class_id = static_cast<int32_t>(col_i64(st, c_cls));
          c.base_cost = static_cast<int32_t>(col_i64(st, c_cost));
          c.performance_index = col_has_value(st, c_pi) ? normalize_performance_index(col_f64(st, c_pi)) : 0;
          c.drive_type_id = static_cast<int32_t>(col_i64(st, c_drive));
          c.region_id = static_cast<int32_t>(col_i64(st, c_region));
          c.country_id = static_cast<int32_t>(col_i64(st, c_country));
          c.stock_wheel_id = col_i64(st, c_wheel);
          c.gauge_id = col_i64(st, c_gauge);
          c.curb_weight = normalize_curb_weight_kg(col_f64(st, c_weight));
          c.selectable = col_i64(st, c_sel, 1) != 0;
          c.drivable = col_i64(st, c_drv, 1) != 0;
          c.unicorn = col_i64(st, c_uni, 0) != 0;
          c.has_livery = col_i64(st, c_liv, 0) != 0;
          c.race_livery = col_i64(st, c_rliv, 0) != 0;
          auto read_rating = [&](int idx, bool& any_valid) -> float {
            if (!col_has_value(st, idx)) return 0.0f;
            const double v = col_f64(st, idx);
            if (!std::isfinite(v)) return 0.0f;
            any_valid = true;
            return static_cast<float>(std::clamp(v, 0.0, 10.0));
          };
          bool any_rating = false;
          c.ratings_0_10[0] = read_rating(c_r_spd, any_rating);
          c.ratings_0_10[1] = read_rating(c_r_hnd, any_rating);
          c.ratings_0_10[2] = read_rating(c_r_acc, any_rating);
          c.ratings_0_10[3] = read_rating(c_r_lnc, any_rating);
          c.ratings_0_10[4] = read_rating(c_r_brk, any_rating);
          c.has_ratings = any_rating;
          if (col_has_value(st, c_cyl)) {
            const int64_t cyl_id = col_i64(st, c_cyl);
            if (auto cyl_it = cylinders_by_id.find(cyl_id); cyl_it != cylinders_by_id.end()) {
              c.cylinder_count = cyl_it->second.count;
              c.is_rotary = cyl_it->second.is_rotary;
            } else {
              const CylinderInfo fb = fallback_cylinder_info(cyl_id);
              c.cylinder_count = fb.count;
              c.is_rotary = fb.is_rotary;
            }
          }
          if (col_has_value(st, c_asp)) {
            const int64_t asp_id = col_i64(st, c_asp);
            if (auto asp_it = aspiration_by_id.find(asp_id); asp_it != aspiration_by_id.end()) {
              c.aspiration_code = asp_it->second;
            } else {
              c.aspiration_code = fallback_aspiration_code(asp_id);
            }
          }
          if (auto pit = hero_paint_by_car.find(c.id); pit != hero_paint_by_car.end()) {
            c.oem_paint_rgb = pit->second.rgb;
            c.has_oem_paint = true;
            c.oem_paint_metallic = pit->second.metallic;
          }
          car_by_id_[c.id] = cars_.size();
          if (!c.media_name.empty()) car_by_media_[to_lower_ascii(c.media_name)] = cars_.size();
          cars_.push_back(std::move(c));
        }
        sqlite3_finalize(st);
      }
    }
  }

  // 3. Tracks
  if (auto it = state_->table_exact.find("tracks"); it != state_->table_exact.end()) {
    ColSelector sel(state_->cols_by_table_lower["tracks"]);
    const int c_id = sel.pick({"id", "Id", "ID"});
    const int c_disp = sel.pick({"DisplayName"});
    const int c_short = sel.pick({"ShortDisplayName"});
    const int c_media = sel.pick({"MediaName"});
    const int c_rib = sel.pick({"RibbonIndex"});
    const int c_rev_idx = sel.pick({"ReverseIndex"});
    const int c_len = sel.pick({"Length"});
    const int c_act = sel.pick({"Active"});
    const int c_home = sel.pick({"IsHomespace"});
    const int c_isrev = sel.pick({"IsReverse"});
    if (!sel.selected.empty()) {
      const std::string sql = "SELECT " + sel.select_list() + " FROM " + quote_id(it->second);
      sqlite3_stmt* st = nullptr;
      if (sqlite3_prepare_v2(state_->db, sql.c_str(), -1, &st, nullptr) == SQLITE_OK) {
        while (sqlite3_step(st) == SQLITE_ROW) {
          CatalogTrack t;
          t.id = col_i64(st, c_id);
          t.display_name = col_text(st, c_disp);
          t.short_name = col_text(st, c_short);
          t.media_name = col_text(st, c_media);
          t.ribbon_index = static_cast<int32_t>(col_i64(st, c_rib));
          t.reverse_index = static_cast<int32_t>(col_i64(st, c_rev_idx, -1));
          t.length_meters = col_f64(st, c_len);
          t.active = col_i64(st, c_act, 1) != 0;
          t.is_homespace = col_i64(st, c_home, 0) != 0;
          t.is_reverse = col_i64(st, c_isrev, 0) != 0;
          track_by_id_[t.id] = tracks_.size();
          tracks_.push_back(std::move(t));
        }
        sqlite3_finalize(st);
      }
    }
  }

  // 4. Events + EventRestrictions
  std::unordered_map<int64_t, size_t> event_by_id;
  if (auto it = state_->table_exact.find("events"); it != state_->table_exact.end()) {
    ColSelector sel(state_->cols_by_table_lower["events"]);
    const int c_id = sel.pick({"Id", "ID"});
    const int c_name = sel.pick({"Name", "ShortName"});
    const int c_lvl = sel.pick({"Level"});
    const int c_ct = sel.pick({"CareerTypeId"});
    const int c_nr = sel.pick({"NumberOfRaces"});
    const int c_nd = sel.pick({"NumberOfDrivers"});
    const int c_cash = sel.pick({"CashPrize"});
    const int c_tcls = sel.pick({"TargetClass"});
    const int c_dlc = sel.pick({"IsDLC"});
    if (!sel.selected.empty()) {
      const std::string sql = "SELECT " + sel.select_list() + " FROM " + quote_id(it->second);
      sqlite3_stmt* st = nullptr;
      if (sqlite3_prepare_v2(state_->db, sql.c_str(), -1, &st, nullptr) == SQLITE_OK) {
        while (sqlite3_step(st) == SQLITE_ROW) {
          CatalogEvent e;
          e.id = col_i64(st, c_id);
          e.name = col_text(st, c_name);
          e.level = static_cast<int32_t>(col_i64(st, c_lvl));
          e.career_type_id = static_cast<int32_t>(col_i64(st, c_ct));
          e.number_of_races = static_cast<int32_t>(col_i64(st, c_nr, 1));
          e.number_of_drivers = static_cast<int32_t>(col_i64(st, c_nd, 8));
          e.cash_prize = static_cast<int32_t>(col_i64(st, c_cash));
          e.target_class = static_cast<int32_t>(col_i64(st, c_tcls));
          e.is_dlc = col_i64(st, c_dlc, 0) != 0;
          event_by_id[e.id] = events_.size();
          events_.push_back(std::move(e));
        }
        sqlite3_finalize(st);
      }
    }
  }

  if (auto it = state_->table_exact.find("eventrestrictions"); it != state_->table_exact.end()) {
    ColSelector sel(state_->cols_by_table_lower["eventrestrictions"]);
    const int c_eid = sel.pick({"EventID", "EventId"});
    const int c_bkt = sel.pick({"BucketId", "BucketID"});
    const int c_val = sel.pick({"Value"});
    const auto rules = shift::data::restriction_rules_for_id(schema_.detected_profile);
    if (c_eid >= 0 && c_val >= 0) {
      const std::string sql = "SELECT " + sel.select_list() + " FROM " + quote_id(it->second);
      sqlite3_stmt* st = nullptr;
      if (sqlite3_prepare_v2(state_->db, sql.c_str(), -1, &st, nullptr) == SQLITE_OK) {
        while (sqlite3_step(st) == SQLITE_ROW) {
          const int64_t eid = col_i64(st, c_eid);
          const int64_t bkt = (c_bkt >= 0) ? col_i64(st, c_bkt, 0) : 0;
          const std::string val = col_text(st, c_val);
          ++schema_.restriction_rows_total;
          const auto dec = shift::data::decode_restriction_value(val, rules);
          if (dec.ok()) {
            ++schema_.restriction_rows_decoded;
            auto eit = event_by_id.find(eid);
            if (eit != event_by_id.end() && bkt >= 0 && bkt < shift::data::kRestrictionBuckets) {
              events_[eit->second].restrictions.buckets[size_t(bkt)] = dec.set;
            }
          }
        }
        sqlite3_finalize(st);
      }
    }
  }

  return true;
}

const CatalogCar* ForzaSqliteCatalog::find_car(int64_t id) const {
  auto it = car_by_id_.find(id);
  return it == car_by_id_.end() ? nullptr : &cars_[it->second];
}

const CatalogCar* ForzaSqliteCatalog::find_car_by_media(std::string_view media_name) const {
  auto it = car_by_media_.find(to_lower_ascii(media_name));
  return it == car_by_media_.end() ? nullptr : &cars_[it->second];
}

const CatalogMake* ForzaSqliteCatalog::find_make(int64_t id) const {
  auto it = make_by_id_.find(id);
  return it == make_by_id_.end() ? nullptr : &makes_[it->second];
}

const CatalogTrack* ForzaSqliteCatalog::find_track(int64_t id) const {
  auto it = track_by_id_.find(id);
  return it == track_by_id_.end() ? nullptr : &tracks_[it->second];
}

CatalogCarPhysics ForzaSqliteCatalog::query_car_physics(int64_t car_id) const {
  CatalogCarPhysics out;
  if (!state_->db) return out;

  auto table_it = state_->table_exact.find("data_car");
  auto cols_it = state_->cols_by_table_lower.find("data_car");
  if (table_it == state_->table_exact.end() || cols_it == state_->cols_by_table_lower.end()) {
    return out;
  }

  ColSelector sel(cols_it->second);
  const int c_id = sel.pick({"Id", "ID"});
  if (c_id < 0) return out;
  const std::string id_col = sel.selected[static_cast<size_t>(c_id)];

  const int c_weight = sel.pick({"CurbWeight"});
  const int c_wdist = sel.pick({"WeightDistribution"});
  const int c_gears = sel.pick({"NumGears"});
  const int c_drive = sel.pick({"DriveTypeID"});
  const int c_power = sel.pick({"SimPeakPower"});
  const int c_torque = sel.pick({"SimPeakTorque"});
  const int c_redline = sel.pick({"SimRedlineAngVel"});
  const int c_peak_ang = sel.pick({"SimPeakAngVel"});
  const int c_drag = sel.pick({"BodyAeroLongitudinalDrag"});
  const int c_df_front = sel.pick({"BodyAeroForwardDownforceFront"});
  const int c_df_rear = sel.pick({"BodyAeroForwardDownforceRear"});
  const int c_off_pow = sel.pick({"OffRoadEnginePowerScale"});
  const int c_off_fgrip = sel.pick({"OffRoadFrontWheelGripScale"});
  const int c_off_rgrip = sel.pick({"OffRoadRearWheelGripScale"});
  const int c_lat_g = sel.pick({"SimLatGees120MPH"});
  const int c_top_spd = sel.pick({"SimTopSpeed"});
  const int c_pi = sel.pick({"PerformanceIndex"});

  const std::string sql =
      "SELECT " + sel.select_list() + " FROM " + quote_id(table_it->second) + " WHERE " + quote_id(id_col) +
      " = ? LIMIT 1";
  sqlite3_stmt* st = nullptr;
  if (sqlite3_prepare_v2(state_->db, sql.c_str(), -1, &st, nullptr) != SQLITE_OK) return out;
  sqlite3_bind_int64(st, 1, car_id);
  if (sqlite3_step(st) != SQLITE_ROW) {
    sqlite3_finalize(st);
    return out;
  }

  out.car_id = car_id;
  bool got_core_physics = false;

  if (col_has_value(st, c_weight)) {
    const double w = col_f64(st, c_weight);
    if (std::isfinite(w)) {
      if (w > 1.0 && w < 100.0) {
        out.mass_kg = w * 100.0;
        got_core_physics = true;
      } else if (w >= 300.0) {
        out.mass_kg = w;
        got_core_physics = true;
      }
    }
  }

  if (col_has_value(st, c_wdist)) {
    const double wd = col_f64(st, c_wdist);
    if (std::isfinite(wd)) {
      if (wd > 0.20 && wd < 0.85) {
        out.weight_dist_front = wd;
      } else if (wd > 20.0 && wd < 85.0) {
        out.weight_dist_front = wd * 0.01;
      }
    }
  }

  if (col_has_value(st, c_gears)) {
    const int64_t g = col_i64(st, c_gears);
    if (g >= 4 && g <= 8) out.num_gears = static_cast<int32_t>(g);
  }

  if (col_has_value(st, c_drive)) {
    const int64_t dt = col_i64(st, c_drive);
    out.drive_type = (dt == 1) ? 0 : ((dt == 3) ? 2 : 1);
  }

  if (col_has_value(st, c_power)) {
    const double raw_p = col_f64(st, c_power);
    if (std::isfinite(raw_p) && raw_p > 0.0) {
      double kw = raw_p;
      if (raw_p > 25000.0) {
        kw = raw_p * 0.001;
      } else if (raw_p > 20.0) {
        kw = raw_p * 0.1;
      }
      out.peak_power_kw = std::clamp(kw, 45.0, 1200.0);
      got_core_physics = true;
    }
  }

  if (col_has_value(st, c_torque)) {
    const double raw_t = col_f64(st, c_torque);
    if (std::isfinite(raw_t) && raw_t > 0.0) {
      const double nm = (raw_t < 30.0) ? (raw_t * 100.0) : raw_t;
      out.peak_torque_nm = std::clamp(nm, 80.0, 1800.0);
    }
  }

  if (col_has_value(st, c_redline)) {
    const double raw_r = col_f64(st, c_redline);
    if (std::isfinite(raw_r) && raw_r > 100.0) {
      const double rpm = (raw_r < 2000.0) ? (raw_r * 60.0 / (2.0 * kPi)) : raw_r;
      out.redline_rpm = std::clamp(rpm, 4500.0, 11500.0);
      out.rev_limit_rpm = out.redline_rpm + 350.0;
      got_core_physics = true;
    }
  } else if (col_has_value(st, c_peak_ang)) {
    const double raw_p = col_f64(st, c_peak_ang);
    if (std::isfinite(raw_p) && raw_p > 100.0) {
      const double peak_rpm = (raw_p < 2000.0) ? (raw_p * 60.0 / (2.0 * kPi)) : raw_p;
      out.redline_rpm = std::clamp(peak_rpm * 1.12, 4500.0, 11500.0);
      out.rev_limit_rpm = out.redline_rpm + 350.0;
      got_core_physics = true;
    }
  }

  if (col_has_value(st, c_drag)) {
    const double raw_drag = col_f64(st, c_drag);
    if (std::isfinite(raw_drag) && raw_drag > 0.0) {
      if (raw_drag > 5.0) {
        // ForzaTech BodyAeroLongitudinalDrag is in kgf at 150 mph (67.056 m/s).
        constexpr double kAero = 9.80665 / (67.056 * 67.056);
        const double drag_quad = raw_drag * kAero;
        const double cd = drag_quad / (0.5 * 1.225 * out.frontal_area_m2);
        out.drag_coeff = std::clamp(cd, 0.20, 0.75);
      } else if (raw_drag > 0.10 && raw_drag <= 1.5) {
        out.drag_coeff = std::clamp(raw_drag, 0.20, 0.75);
      }
    }
  }

  if (col_has_value(st, c_df_front)) {
    const double raw_df = col_f64(st, c_df_front);
    if (std::isfinite(raw_df)) {
      out.front_downforce_n = std::clamp(raw_df * 9.80665, 0.0, 10000.0);
    }
  }

  if (col_has_value(st, c_df_rear)) {
    const double raw_df = col_f64(st, c_df_rear);
    if (std::isfinite(raw_df)) {
      out.rear_downforce_n = std::clamp(raw_df * 9.80665, 0.0, 10000.0);
    }
  }

  if (col_has_value(st, c_off_pow)) {
    const double v = col_f64(st, c_off_pow);
    if (std::isfinite(v) && v > 0.05) out.offroad_power_scale = std::clamp(v, 0.35, 1.50);
  }
  if (col_has_value(st, c_off_fgrip)) {
    const double v = col_f64(st, c_off_fgrip);
    if (std::isfinite(v) && v > 0.05) out.offroad_front_grip_scale = std::clamp(v, 0.35, 1.50);
  }
  if (col_has_value(st, c_off_rgrip)) {
    const double v = col_f64(st, c_off_rgrip);
    if (std::isfinite(v) && v > 0.05) out.offroad_rear_grip_scale = std::clamp(v, 0.35, 1.50);
  }

  const double lat_g = col_has_value(st, c_lat_g) ? col_f64(st, c_lat_g) : 0.0;
  const int32_t pi = col_has_value(st, c_pi) ? normalize_performance_index(col_f64(st, c_pi)) : 0;
  if (std::isfinite(lat_g) && lat_g > 0.40 && lat_g < 3.0) {
    out.tyre_grip_scale = std::clamp(0.94 + (lat_g - 0.75) * 0.40, 0.94, 1.28);
  } else if (pi > 0) {
    const double t = std::clamp((static_cast<double>(pi) - 200.0) / 799.0, 0.0, 1.0);
    out.tyre_grip_scale = std::clamp(0.94 + t * 0.34, 0.94, 1.28);
  }

  const double raw_top_spd = col_has_value(st, c_top_spd) ? col_f64(st, c_top_spd) : 0.0;
  sqlite3_finalize(st);

  // Query stock gear ratios and final drive from List_UpgradeDrivetrainTransmission when present.
  bool loaded_final_drive = false;
  auto tr_tbl = state_->table_exact.find("list_upgradedrivetraintransmission");
  auto tr_cols = state_->cols_by_table_lower.find("list_upgradedrivetraintransmission");
  if (tr_tbl != state_->table_exact.end() && tr_cols != state_->cols_by_table_lower.end()) {
    int64_t lookup_key = car_id;
    std::string key_col;

    // Resolve DrivetrainID via List_UpgradeDrivetrain if present.
    auto dt_tbl = state_->table_exact.find("list_upgradedrivetrain");
    auto dt_cols = state_->cols_by_table_lower.find("list_upgradedrivetrain");
    if (dt_tbl != state_->table_exact.end() && dt_cols != state_->cols_by_table_lower.end() &&
        has_column(tr_tbl->second, "DrivetrainID")) {
      ColSelector dt_sel(dt_cols->second);
      const int dt_ord = dt_sel.pick({"Ordinal", "CarID"});
      const int dt_id = dt_sel.pick({"DrivetrainID"});
      const int dt_stock = dt_sel.pick({"IsStock"});
      if (dt_ord >= 0 && dt_id >= 0) {
        std::string dt_sql = "SELECT " + quote_id(dt_sel.selected[static_cast<size_t>(dt_id)]) + " FROM " +
                             quote_id(dt_tbl->second) + " WHERE " +
                             quote_id(dt_sel.selected[static_cast<size_t>(dt_ord)]) + " = ?";
        if (dt_stock >= 0) {
          dt_sql += " AND " + quote_id(dt_sel.selected[static_cast<size_t>(dt_stock)]) + " = 1";
        }
        dt_sql += " LIMIT 1";
        sqlite3_stmt* dt_st = nullptr;
        if (sqlite3_prepare_v2(state_->db, dt_sql.c_str(), -1, &dt_st, nullptr) == SQLITE_OK) {
          sqlite3_bind_int64(dt_st, 1, car_id);
          if (sqlite3_step(dt_st) == SQLITE_ROW && sqlite3_column_type(dt_st, 0) != SQLITE_NULL) {
            lookup_key = sqlite3_column_int64(dt_st, 0);
            key_col = "DrivetrainID";
          }
          sqlite3_finalize(dt_st);
        }
      }
    }
    if (key_col.empty()) {
      if (has_column(tr_tbl->second, "Ordinal")) {
        key_col = "Ordinal";
      } else if (has_column(tr_tbl->second, "CarID")) {
        key_col = "CarID";
      }
    }

    if (!key_col.empty()) {
      ColSelector tr_sel(tr_cols->second);
      const int t_key = tr_sel.pick({key_col});
      const int t_stock = tr_sel.pick({"IsStock"});
      const int t_fd = tr_sel.pick({"FinalDriveRatio"});
      const int t_ng = tr_sel.pick({"NumGears"});
      const int t_g0 = tr_sel.pick({"GearRatio0"});
      int t_g[8];
      for (int i = 0; i < 8; ++i) {
        const std::string gname = "GearRatio" + std::to_string(i + 1);
        t_g[i] = tr_sel.pick({gname});
      }
      if (t_key >= 0 && !tr_sel.selected.empty()) {
        std::string tr_sql = "SELECT " + tr_sel.select_list() + " FROM " + quote_id(tr_tbl->second) + " WHERE " +
                             quote_id(tr_sel.selected[static_cast<size_t>(t_key)]) + " = ?";
        if (t_stock >= 0) {
          tr_sql += " AND " + quote_id(tr_sel.selected[static_cast<size_t>(t_stock)]) + " = 1";
        }
        tr_sql += " LIMIT 1";
        sqlite3_stmt* tr_st = nullptr;
        if (sqlite3_prepare_v2(state_->db, tr_sql.c_str(), -1, &tr_st, nullptr) == SQLITE_OK) {
          sqlite3_bind_int64(tr_st, 1, lookup_key);
          if (sqlite3_step(tr_st) == SQLITE_ROW) {
            if (col_has_value(tr_st, t_fd)) {
              const double fd = col_f64(tr_st, t_fd);
              if (std::isfinite(fd) && fd > 1.5 && fd < 7.0) {
                out.final_drive = fd;
                loaded_final_drive = true;
              }
            }
            const bool ng_includes_rev = col_has_value(tr_st, t_g0) && col_f64(tr_st, t_g0) < 0.0;
            const int max_gears = col_has_value(tr_st, t_ng)
                                      ? std::clamp(static_cast<int>(col_i64(tr_st, t_ng)) - (ng_includes_rev ? 1 : 0),
                                                   4, 8)
                                      : 8;
            std::vector<double> ratios;
            for (int i = 0; i < max_gears && i < 8; ++i) {
              if (!col_has_value(tr_st, t_g[i])) continue;
              const double r = col_f64(tr_st, t_g[i]);
              if (std::isfinite(r) && r > 0.3 && r < 7.0) ratios.push_back(r);
            }
            if (ratios.size() >= 4) {
              out.gear_ratios = std::move(ratios);
              out.num_gears = static_cast<int32_t>(out.gear_ratios.size());
            }
          }
          sqlite3_finalize(tr_st);
        }
      }
    }
  }

  if (out.gear_ratios.empty()) {
    out.num_gears = std::clamp(out.num_gears, 4, 8);
    out.gear_ratios = synthesize_gear_ratios(out.num_gears);
  }

  if (!loaded_final_drive && std::isfinite(raw_top_spd) && raw_top_spd > 25.0 && !out.gear_ratios.empty()) {
    const double v_top_mps = (raw_top_spd > 140.0) ? (raw_top_spd * 0.44704) : raw_top_spd;
    const double omega_eng = out.redline_rpm * (2.0 * kPi / 60.0);
    const double omega_wheel = v_top_mps / 0.33;
    if (omega_wheel > 1.0 && out.gear_ratios.back() > 0.2) {
      out.final_drive = std::clamp((omega_eng / omega_wheel) / out.gear_ratios.back(), 2.50, 4.80);
    }
  }

  out.loaded_from_db = got_core_physics;
  return out;
}

std::vector<CatalogPaintSwatch> ForzaSqliteCatalog::query_car_oem_paints(int64_t car_id) const {
  std::vector<CatalogPaintSwatch> out;
  if (!state_->db || !has_table("Combo_Colors")) return out;

  auto table_it = state_->table_exact.find("combo_colors");
  auto cols_it = state_->cols_by_table_lower.find("combo_colors");
  if (table_it == state_->table_exact.end() || cols_it == state_->cols_by_table_lower.end()) {
    return out;
  }

  ColSelector sel(cols_it->second);
  const int c_ord = sel.pick({"Ordinal", "CarID", "CarId"});
  const int c_seq = sel.pick({"Sequence"});
  const int c_met = sel.pick({"Metallic"});
  const int c_rgb = sel.pick({"RGB"});
  if (c_ord < 0 || c_rgb < 0) return out;

  std::string sql = "SELECT " + sel.select_list() + " FROM " + quote_id(table_it->second) + " WHERE " +
                    quote_id(sel.selected[static_cast<size_t>(c_ord)]) + " = ? AND " +
                    quote_id(sel.selected[static_cast<size_t>(c_rgb)]) + " IS NOT NULL";
  if (c_seq >= 0) {
    sql += " ORDER BY COALESCE(" + quote_id(sel.selected[static_cast<size_t>(c_seq)]) + ", 2147483647) ASC";
  }

  sqlite3_stmt* st = nullptr;
  if (sqlite3_prepare_v2(state_->db, sql.c_str(), -1, &st, nullptr) != SQLITE_OK) return out;
  sqlite3_bind_int64(st, 1, car_id);
  while (sqlite3_step(st) == SQLITE_ROW) {
    CatalogPaintSwatch swatch;
    if (!decode_packed_rgb(st, c_rgb, swatch.rgb)) continue;
    swatch.metallic = (c_met >= 0) ? (col_has_value(st, c_met) && col_f64(st, c_met, 0.0) != 0.0) : true;
    swatch.sequence = (c_seq >= 0) ? static_cast<int32_t>(col_i64(st, c_seq, 0)) : 0;
    out.push_back(swatch);
  }
  sqlite3_finalize(st);
  return out;
}

}  // namespace shift::catalog
