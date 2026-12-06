#include "fh1data/db_new_profile_template.h"

#include <sqlite3.h>

#include <memory>
#include <string_view>

namespace fh1 {
namespace {

struct StmtDeleter {
  void operator()(sqlite3_stmt* s) const {
    if (s) sqlite3_finalize(s);
  }
};
using UniqueStmt = std::unique_ptr<sqlite3_stmt, StmtDeleter>;

bool fail(std::string* error, std::string_view msg) {
  if (error) *error = std::string(msg);
  return false;
}

bool table_exists(sqlite3* db, const char* name) {
  static constexpr const char* kSql = "SELECT 1 FROM sqlite_master WHERE type = 'table' AND name = ?1 LIMIT 1";
  sqlite3_stmt* raw = nullptr;
  if (sqlite3_prepare_v2(db, kSql, -1, &raw, nullptr) != SQLITE_OK) return false;
  UniqueStmt stmt(raw);
  sqlite3_bind_text(stmt.get(), 1, name, -1, SQLITE_STATIC);
  return sqlite3_step(stmt.get()) == SQLITE_ROW;
}

bool prepare_sql(sqlite3* db, const char* sql, UniqueStmt& out, std::string* error) {
  sqlite3_stmt* raw = nullptr;
  if (sqlite3_prepare_v2(db, sql, -1, &raw, nullptr) != SQLITE_OK) return fail(error, sqlite3_errmsg(db));
  out.reset(raw);
  return true;
}

std::string col_str(sqlite3_stmt* s, int idx) {
  const unsigned char* p = sqlite3_column_text(s, idx);
  return p ? reinterpret_cast<const char*>(p) : std::string{};
}

bool load_int_list(sqlite3* db, const char* table, const char* sql, std::vector<int32_t>& out, std::string* error) {
  out.clear();
  if (!table_exists(db, table)) return true;
  UniqueStmt stmt;
  if (!prepare_sql(db, sql, stmt, error)) return false;
  int rc = SQLITE_OK;
  while ((rc = sqlite3_step(stmt.get())) == SQLITE_ROW) out.push_back(sqlite3_column_int(stmt.get(), 0));
  return rc == SQLITE_DONE ? true : fail(error, sqlite3_errmsg(db));
}

bool load_pair_list(sqlite3* db, const char* table, const char* sql, std::vector<std::pair<int32_t, int32_t>>& out,
                    std::string* error) {
  out.clear();
  if (!table_exists(db, table)) return true;
  UniqueStmt stmt;
  if (!prepare_sql(db, sql, stmt, error)) return false;
  int rc = SQLITE_OK;
  while ((rc = sqlite3_step(stmt.get())) == SQLITE_ROW) {
    out.emplace_back(sqlite3_column_int(stmt.get(), 0), sqlite3_column_int(stmt.get(), 1));
  }
  return rc == SQLITE_DONE ? true : fail(error, sqlite3_errmsg(db));
}

bool load_career_detail_tables(sqlite3* db, DbNewProfileTemplate& out, std::string* error) {
  if (table_exists(db, "NewProfile_Career_AIHistory")) {
    UniqueStmt s;
    if (!prepare_sql(db,
                     "SELECT AIPlayerId, Lvl, TotalWinnings, DistanceDriven, TimeDriven, NumVictories, NumPodiums, "
                     "NumRaces, TotalRepairs FROM NewProfile_Career_AIHistory",
                     s, error))
      return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.ai_history.push_back({sqlite3_column_int(s.get(), 0), sqlite3_column_int(s.get(), 1),
                                sqlite3_column_int(s.get(), 2), static_cast<float>(sqlite3_column_double(s.get(), 3)),
                                static_cast<float>(sqlite3_column_double(s.get(), 4)), sqlite3_column_int(s.get(), 5),
                                sqlite3_column_int(s.get(), 6), sqlite3_column_int(s.get(), 7),
                                sqlite3_column_int(s.get(), 8)});
    }
  }
  if (table_exists(db, "NewProfile_Career_Affinity")) {
    UniqueStmt s;
    if (!prepare_sql(db, "SELECT GroupId, XP, TimeDriven, DistanceDriven FROM NewProfile_Career_Affinity", s, error))
      return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.affinity.push_back({sqlite3_column_int(s.get(), 0), sqlite3_column_int(s.get(), 1),
                              static_cast<float>(sqlite3_column_double(s.get(), 2)),
                              static_cast<float>(sqlite3_column_double(s.get(), 3))});
    }
  }
  if (table_exists(db, "NewProfile_Career_CarGroups")) {
    UniqueStmt s;
    if (!prepare_sql(db, "SELECT ID, SortOrder, DisplayName FROM NewProfile_Career_CarGroups", s, error)) return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.car_groups.push_back({sqlite3_column_int(s.get(), 0), sqlite3_column_int(s.get(), 1), col_str(s.get(), 2)});
    }
  }
  if (table_exists(db, "NewProfile_Career_EventResults")) {
    UniqueStmt s;
    if (!prepare_sql(db, "SELECT EventId, Place, RivalsBeaten FROM NewProfile_Career_EventResults", s, error))
      return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.event_results.push_back(
          {sqlite3_column_int(s.get(), 0), sqlite3_column_int(s.get(), 1), sqlite3_column_int(s.get(), 2)});
    }
  }
  if (table_exists(db, "NewProfile_Career_Garage")) {
    UniqueStmt s;
    if (!prepare_sql(db,
                     "SELECT Id, CarId, PerformanceIndex, ClassID, PartsValue, OriginalOwner "
                     "FROM NewProfile_Career_Garage",
                     s, error))
      return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.garage.push_back({sqlite3_column_int(s.get(), 0), sqlite3_column_int(s.get(), 1),
                            sqlite3_column_int(s.get(), 2), sqlite3_column_int(s.get(), 3),
                            sqlite3_column_int(s.get(), 4), col_str(s.get(), 5)});
    }
  }
  if (table_exists(db, "NewProfile_GameplayAggregate")) {
    UniqueStmt s;
    if (!prepare_sql(db, "SELECT EntryType, Count, Value FROM NewProfile_GameplayAggregate", s, error)) return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.gameplay_aggregate.push_back(
          {sqlite3_column_int(s.get(), 0), sqlite3_column_int(s.get(), 1), sqlite3_column_double(s.get(), 2)});
    }
  }
  return true;
}

}  // namespace

void DbNewProfileTemplate::merge_from(const DbNewProfileTemplate& overlay) {
  if (overlay.has_last_used_garage_id) {
    last_used_garage_id = overlay.last_used_garage_id;
    has_last_used_garage_id = true;
  }
  if (!overlay.car_experience_unlocks.empty()) car_experience_unlocks = overlay.car_experience_unlocks;
  if (!overlay.car_experience_reveals_seen.empty()) car_experience_reveals_seen = overlay.car_experience_reveals_seen;
  if (!overlay.career_event_unlocks.empty()) career_event_unlocks = overlay.career_event_unlocks;
  if (!overlay.career_hub_unlocks.empty()) career_hub_unlocks = overlay.career_hub_unlocks;
  if (!overlay.content_seen.empty()) content_seen = overlay.content_seen;
  if (!overlay.garage.empty()) garage = overlay.garage;
}

bool load_db_new_profile_template(sqlite3* db, DbNewProfileTemplate& out, std::string* error) {
  out = DbNewProfileTemplate{};
  if (!db) return fail(error, "null sqlite3 handle");

  if (table_exists(db, "NewProfile_LastUsedGarageId")) {
    UniqueStmt s;
    if (!prepare_sql(db, "SELECT LastUsedGarageId FROM NewProfile_LastUsedGarageId LIMIT 1", s, error)) return false;
    if (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.last_used_garage_id = sqlite3_column_int(s.get(), 0);
      out.has_last_used_garage_id = true;
    }
  }

  if (!load_int_list(db, "NewProfile_CarExperienceUnlocks", "SELECT CarID FROM NewProfile_CarExperienceUnlocks",
                     out.car_experience_unlocks, error))
    return false;
  if (!load_int_list(db, "NewProfile_CarExperienceRevealsSeen", "SELECT CarID FROM NewProfile_CarExperienceRevealsSeen",
                     out.car_experience_reveals_seen, error))
    return false;
  if (!load_int_list(db, "NewProfile_CareerEventUnlocks", "SELECT EventId FROM NewProfile_CareerEventUnlocks",
                     out.career_event_unlocks, error))
    return false;
  if (!load_int_list(db, "NewProfile_CareerHubUnlocks", "SELECT HubId FROM NewProfile_CareerHubUnlocks",
                     out.career_hub_unlocks, error))
    return false;
  if (!load_int_list(db, "NewProfile_ContentSeen", "SELECT ContentType_ContentId FROM NewProfile_ContentSeen",
                     out.content_seen, error))
    return false;
  if (!load_int_list(db, "NewProfile_BadgeTitleUnlocks", "SELECT UnlockId FROM NewProfile_BadgeTitleUnlocks",
                     out.badge_title_unlocks, error))
    return false;

  if (!load_pair_list(db, "NewProfile_BadgeTitleProgress",
                      "SELECT RuleId, CurrentProgress FROM NewProfile_BadgeTitleProgress", out.badge_title_progress,
                      error))
    return false;
  if (!load_pair_list(db, "NewProfile_CarPointsOfInterestProgress",
                      "SELECT CarOrdinal, NumPOIActivations FROM NewProfile_CarPointsOfInterestProgress",
                      out.car_poi_progress, error))
    return false;
  if (!load_pair_list(db, "NewProfile_Career_PurchasedParts",
                      "SELECT GarageId, PartId FROM NewProfile_Career_PurchasedParts", out.purchased_parts, error))
    return false;
  if (!load_pair_list(db, "NewProfile_Career_RaceResults", "SELECT RaceId, Place FROM NewProfile_Career_RaceResults",
                      out.race_results, error))
    return false;
  if (!load_pair_list(db, "NewProfile_Career_TrackUsage",
                      "SELECT TrackId, NumCareerRaces FROM NewProfile_Career_TrackUsage", out.track_usage, error))
    return false;
  if (!load_pair_list(db, "NewProfile_ChangeTracking", "SELECT TableID, RowID FROM NewProfile_ChangeTracking",
                      out.change_tracking, error))
    return false;

  return load_career_detail_tables(db, out, error);
}

}  // namespace fh1
