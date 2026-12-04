#include "shift/catalog/racing_catalog.h"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <fstream>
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
          c.performance_index = static_cast<int32_t>(col_i64(st, c_pi));
          c.drive_type_id = static_cast<int32_t>(col_i64(st, c_drive));
          c.region_id = static_cast<int32_t>(col_i64(st, c_region));
          c.country_id = static_cast<int32_t>(col_i64(st, c_country));
          c.stock_wheel_id = col_i64(st, c_wheel);
          c.gauge_id = col_i64(st, c_gauge);
          c.curb_weight = col_f64(st, c_weight);
          c.selectable = col_i64(st, c_sel, 1) != 0;
          c.drivable = col_i64(st, c_drv, 1) != 0;
          c.unicorn = col_i64(st, c_uni, 0) != 0;
          c.has_livery = col_i64(st, c_liv, 0) != 0;
          c.race_livery = col_i64(st, c_rliv, 0) != 0;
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

}  // namespace shift::catalog
