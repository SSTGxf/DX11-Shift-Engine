#include "fh1data/db_world_livery_catalog.h"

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

bool table_exists(sqlite3* db, const char* name, std::string* error) {
  static constexpr const char* kSql = "SELECT 1 FROM sqlite_master WHERE type = 'table' AND name = ?1 LIMIT 1";
  sqlite3_stmt* raw = nullptr;
  if (sqlite3_prepare_v2(db, kSql, -1, &raw, nullptr) != SQLITE_OK) return fail(error, sqlite3_errmsg(db));
  UniqueStmt stmt(raw);
  sqlite3_bind_text(stmt.get(), 1, name, -1, SQLITE_STATIC);
  return sqlite3_step(stmt.get()) == SQLITE_ROW;
}

bool prepare(sqlite3* db, const char* sql, UniqueStmt& out, std::string* error) {
  sqlite3_stmt* raw = nullptr;
  if (sqlite3_prepare_v2(db, sql, -1, &raw, nullptr) != SQLITE_OK) return fail(error, sqlite3_errmsg(db));
  out.reset(raw);
  return true;
}

std::string text_col(sqlite3_stmt* stmt, int idx) {
  const unsigned char* raw = sqlite3_column_text(stmt, idx);
  return raw ? reinterpret_cast<const char*>(raw) : std::string{};
}

bool load_livery_tables(sqlite3* db, DbWorldLiveryCatalog& out, std::string* error) {
  if (table_exists(db, "Livery_DecalsSortOrder", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT ID, MakeID, Sequence, Livery_DecalID FROM Livery_DecalsSortOrder ORDER BY ID", s, error))
      return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.decal_sort_order.push_back({sqlite3_column_int(s.get(), 0), sqlite3_column_int(s.get(), 1),
                                      sqlite3_column_int(s.get(), 2), sqlite3_column_int(s.get(), 3)});
    }
  }
  if (table_exists(db, "Livery_VinylsDecals", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT ID, Category, Name, Path FROM Livery_VinylsDecals ORDER BY ID", s, error)) return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.vinyl_decals.push_back(
          {sqlite3_column_int(s.get(), 0), sqlite3_column_int(s.get(), 1), text_col(s.get(), 2), text_col(s.get(), 3)});
    }
  }
  if (table_exists(db, "Livery_Decals", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT ID, Filename, DisplayName, AlphaSort FROM Livery_Decals ORDER BY ID", s, error))
      return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.decals.push_back(
          {sqlite3_column_int(s.get(), 0), text_col(s.get(), 1), text_col(s.get(), 2), text_col(s.get(), 3)});
    }
  }
  if (table_exists(db, "StripeColors", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT Ordinal, Sequence, ColorStripe, MetallicAmount FROM StripeColors ORDER BY Ordinal", s,
                 error)) {
      return false;
    }
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.stripe_colors.push_back({sqlite3_column_int(s.get(), 0), sqlite3_column_int(s.get(), 1),
                                   sqlite3_column_int(s.get(), 2),
                                   static_cast<float>(sqlite3_column_double(s.get(), 3))});
    }
  }
  if (table_exists(db, "List_SpecialColors", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT ID, DisplayName, Finish, PriColorRGB, SecColorRGB FROM List_SpecialColors ORDER BY ID", s,
                 error)) {
      return false;
    }
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.special_colors.push_back({sqlite3_column_int(s.get(), 0), text_col(s.get(), 1),
                                    sqlite3_column_int(s.get(), 2), sqlite3_column_int(s.get(), 3),
                                    sqlite3_column_int(s.get(), 4)});
    }
  }
  if (table_exists(db, "Livery_VinylNames", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT ID, SequenceText, UpperAlphaText, LowerAlphaText FROM Livery_VinylNames ORDER BY ID", s,
                 error)) {
      return false;
    }
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.vinyl_names.push_back(
          {sqlite3_column_int(s.get(), 0), text_col(s.get(), 1), text_col(s.get(), 2), text_col(s.get(), 3)});
    }
  }
  if (table_exists(db, "Livery_Categories", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT ID, livtype, name, vinyllocfield, sortOrder FROM Livery_Categories ORDER BY sortOrder", s,
                 error)) {
      return false;
    }
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.livery_categories.push_back({sqlite3_column_int(s.get(), 0), sqlite3_column_int(s.get(), 1),
                                       text_col(s.get(), 2), text_col(s.get(), 3), sqlite3_column_int(s.get(), 4)});
    }
  }
  return true;
}

bool load_camera_and_car_meta(sqlite3* db, DbWorldLiveryCatalog& out, std::string* error) {
  if (table_exists(db, "CameraOverrides", error)) {
    static constexpr const char* kSql =
        "SELECT CarId, CamFollowLowHeightOffset, CamFollowLowRadiusOffset, CamFollowLowTargetYOffset, "
        "CamFollowHighHeightOffset, CamFollowHighRadiusOffset, CamFollowHighTargetYOffset "
        "FROM CameraOverrides ORDER BY CarId";
    UniqueStmt s;
    if (!prepare(db, kSql, s, error)) return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.camera_overrides.push_back(
          {sqlite3_column_int(s.get(), 0), static_cast<float>(sqlite3_column_double(s.get(), 1)),
           static_cast<float>(sqlite3_column_double(s.get(), 2)), static_cast<float>(sqlite3_column_double(s.get(), 3)),
           static_cast<float>(sqlite3_column_double(s.get(), 4)), static_cast<float>(sqlite3_column_double(s.get(), 5)),
           static_cast<float>(sqlite3_column_double(s.get(), 6))});
    }
  }
  if (table_exists(db, "CarDetails", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT Id, DisplayName, DisplayType, SortField, SortOrder FROM CarDetails ORDER BY SortOrder", s,
                 error)) {
      return false;
    }
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.car_details.push_back({sqlite3_column_int(s.get(), 0), text_col(s.get(), 1), text_col(s.get(), 2),
                                 text_col(s.get(), 3), sqlite3_column_int(s.get(), 4)});
    }
  }
  if (table_exists(db, "ThumbnailTypes", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT Id, TableName, ColumnName FROM ThumbnailTypes ORDER BY Id", s, error)) return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.thumbnail_types.push_back({sqlite3_column_int(s.get(), 0), text_col(s.get(), 1), text_col(s.get(), 2)});
    }
  }
  if (table_exists(db, "ArcadeCarList", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT CarId, Level FROM ArcadeCarList ORDER BY CarId", s, error)) return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.arcade_car_list.emplace_back(sqlite3_column_int(s.get(), 0), sqlite3_column_int(s.get(), 1));
    }
  }
  if (table_exists(db, "IECars", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT CarId, SortOrder FROM IECars ORDER BY SortOrder", s, error)) return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.ie_cars.emplace_back(sqlite3_column_int(s.get(), 0), sqlite3_column_int(s.get(), 1));
    }
  }
  if (table_exists(db, "HasCarExperience", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT CarId FROM HasCarExperience ORDER BY CarId", s, error)) return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) out.has_car_experience_ids.push_back(sqlite3_column_int(s.get(), 0));
  }
  if (table_exists(db, "VersionInfo", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT database_version FROM VersionInfo LIMIT 1", s, error)) return false;
    if (sqlite3_step(s.get()) == SQLITE_ROW) out.database_version = sqlite3_column_int(s.get(), 0);
  }
  return true;
}

bool load_track_and_race_tables(sqlite3* db, DbWorldLiveryCatalog& out, std::string* error) {
  if (table_exists(db, "GraffitiPoints", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT ID, TrackId, Split, DriftScalar FROM GraffitiPoints ORDER BY ID", s, error)) return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.graffiti_points.push_back({sqlite3_column_int(s.get(), 0), sqlite3_column_int(s.get(), 1),
                                     static_cast<float>(sqlite3_column_double(s.get(), 2)),
                                     static_cast<float>(sqlite3_column_double(s.get(), 3))});
    }
  }
  if (table_exists(db, "TurnSections", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT TrackId, Begin, End, Apex FROM TurnSections ORDER BY TrackId, Begin", s, error))
      return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.turn_sections.push_back({sqlite3_column_int(s.get(), 0),
                                   static_cast<float>(sqlite3_column_double(s.get(), 1)),
                                   static_cast<float>(sqlite3_column_double(s.get(), 2)),
                                   static_cast<float>(sqlite3_column_double(s.get(), 3))});
    }
  }
  if (table_exists(db, "StartGridPositions", error)) {
    static constexpr const char* kSql =
        "SELECT id, StartIndex, MetersBackFromStartLine, MetersRightOfCenterLine, Yaw "
        "FROM StartGridPositions ORDER BY id, StartIndex";
    UniqueStmt s;
    if (!prepare(db, kSql, s, error)) return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.start_grid_positions.push_back({sqlite3_column_int(s.get(), 0), sqlite3_column_int(s.get(), 1),
                                          static_cast<float>(sqlite3_column_double(s.get(), 2)),
                                          static_cast<float>(sqlite3_column_double(s.get(), 3)),
                                          static_cast<float>(sqlite3_column_double(s.get(), 4))});
    }
  }
  if (table_exists(db, "FlyingStartPositions", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT id, PosX, PosY, PosZ, Speed FROM FlyingStartPositions ORDER BY id", s, error))
      return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.flying_start_positions.push_back(
          {sqlite3_column_int(s.get(), 0), static_cast<float>(sqlite3_column_double(s.get(), 1)),
           static_cast<float>(sqlite3_column_double(s.get(), 2)), static_cast<float>(sqlite3_column_double(s.get(), 3)),
           static_cast<float>(sqlite3_column_double(s.get(), 4))});
    }
  }
  if (table_exists(db, "TrackStartingMerges", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT Tracks_id, WaypointsToFirstMerge FROM TrackStartingMerges ORDER BY Tracks_id", s, error))
      return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.track_starting_merges.emplace_back(sqlite3_column_int(s.get(), 0), sqlite3_column_int(s.get(), 1));
    }
  }
  if (table_exists(db, "TrackPittingZones", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT Tracks_id, SpeedLimit FROM TrackPittingZones ORDER BY Tracks_id", s, error)) return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.track_pitting_zones.emplace_back(sqlite3_column_int(s.get(), 0),
                                           static_cast<float>(sqlite3_column_double(s.get(), 1)));
    }
  }
  if (table_exists(db, "PittingProfiles", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT id, Name FROM PittingProfiles ORDER BY id", s, error)) return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.pitting_profiles.push_back({sqlite3_column_int(s.get(), 0), text_col(s.get(), 1), ""});
    }
  }
  if (table_exists(db, "EnvironmentTimeOfDay", error)) {
    static constexpr const char* kSql =
        "SELECT Id, EnvironmentId, TimeOfDayIndex, Temperature, Description, Icon "
        "FROM EnvironmentTimeOfDay ORDER BY Id";
    UniqueStmt s;
    if (!prepare(db, kSql, s, error)) return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.environment_tod.push_back({sqlite3_column_int(s.get(), 0), sqlite3_column_int(s.get(), 1),
                                     sqlite3_column_int(s.get(), 2), sqlite3_column_int(s.get(), 3),
                                     text_col(s.get(), 4), text_col(s.get(), 5)});
    }
  }
  if (table_exists(db, "TimeOfDayDescriptions", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT Id, Description FROM TimeOfDayDescriptions ORDER BY Id", s, error)) return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.tod_descriptions.push_back({sqlite3_column_int(s.get(), 0), text_col(s.get(), 1), ""});
    }
  }
  return true;
}

bool load_event_ai_and_reward_tables(sqlite3* db, DbWorldLiveryCatalog& out, std::string* error) {
  if (table_exists(db, "EventRecommendedCars", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT EventID, CarID, FirstChoice FROM EventRecommendedCars ORDER BY EventID", s, error))
      return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.event_recommended_cars.push_back(
          {sqlite3_column_int(s.get(), 0), sqlite3_column_int(s.get(), 1), sqlite3_column_int(s.get(), 2) != 0});
    }
  }
  if (table_exists(db, "Event_Music", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT EventId, TrackName, Delay FROM Event_Music ORDER BY EventId", s, error)) return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.event_music.push_back({sqlite3_column_int(s.get(), 0), text_col(s.get(), 1),
                                 static_cast<float>(sqlite3_column_double(s.get(), 2))});
    }
  }
  if (table_exists(db, "RacesSpecial", error)) {
    static constexpr const char* kSql =
        "SELECT RaceId, CollObjLayoutId, TargetScore_Easy, TargetScore_Med, TargetScore_Hard, TargetScore_Pro "
        "FROM RacesSpecial ORDER BY RaceId";
    UniqueStmt s;
    if (!prepare(db, kSql, s, error)) return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.races_special.push_back({sqlite3_column_int(s.get(), 0), sqlite3_column_int(s.get(), 1),
                                   static_cast<float>(sqlite3_column_double(s.get(), 2)),
                                   static_cast<float>(sqlite3_column_double(s.get(), 3)),
                                   static_cast<float>(sqlite3_column_double(s.get(), 4)),
                                   static_cast<float>(sqlite3_column_double(s.get(), 5))});
    }
  }
  if (table_exists(db, "AILineChoices", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT AISkills_id, RelativeFrequency FROM AILineChoices", s, error)) return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.ai_line_choices.emplace_back(sqlite3_column_int(s.get(), 0),
                                       static_cast<float>(sqlite3_column_double(s.get(), 1)));
    }
  }
  if (table_exists(db, "EventRandomBonuses", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT BonusId, Weight FROM EventRandomBonuses", s, error)) return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.event_random_bonuses.emplace_back(sqlite3_column_int(s.get(), 0), sqlite3_column_int(s.get(), 1));
    }
  }
  if (table_exists(db, "EventGroups", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT Id, DisplayName FROM EventGroups ORDER BY Id", s, error)) return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.event_groups.push_back({sqlite3_column_int(s.get(), 0), text_col(s.get(), 1), ""});
    }
  }
  if (table_exists(db, "CareerEventTypes", error)) {
    static constexpr const char* kSql =
        "SELECT id, Name, BannerId, RaceModeId, IntroVO, PosterPath FROM CareerEventTypes ORDER BY id";
    UniqueStmt s;
    if (!prepare(db, kSql, s, error)) return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.career_event_types.push_back({sqlite3_column_int(s.get(), 0), text_col(s.get(), 1),
                                        sqlite3_column_int(s.get(), 2), sqlite3_column_int(s.get(), 3),
                                        text_col(s.get(), 4), text_col(s.get(), 5)});
    }
  }
  if (table_exists(db, "FirstTimeCareerDrivers", error)) {
    static constexpr const char* kSql =
        "SELECT Id, AIPlayerId, CarId, LiveryLevel, TuningLevel FROM FirstTimeCareerDrivers ORDER BY Id";
    UniqueStmt s;
    if (!prepare(db, kSql, s, error)) return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.first_time_career_drivers.push_back({sqlite3_column_int(s.get(), 0), sqlite3_column_int(s.get(), 1),
                                               sqlite3_column_int(s.get(), 2), sqlite3_column_int(s.get(), 3),
                                               sqlite3_column_int(s.get(), 4)});
    }
  }
  if (table_exists(db, "TrackSpecificAI", error)) {
    static constexpr const char* kSql =
        "SELECT ID, Tracks_id, AIDiff_id, DistBehindForTorqueBoost, StartRubberbandingDistance "
        "FROM TrackSpecificAI ORDER BY ID";
    UniqueStmt s;
    if (!prepare(db, kSql, s, error)) return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.track_specific_ai.push_back({sqlite3_column_int(s.get(), 0), sqlite3_column_int(s.get(), 1),
                                       sqlite3_column_int(s.get(), 2),
                                       static_cast<float>(sqlite3_column_double(s.get(), 3)),
                                       static_cast<float>(sqlite3_column_double(s.get(), 4))});
    }
  }
  return true;
}

bool load_reward_and_showroom_tables(sqlite3* db, DbWorldLiveryCatalog& out, std::string* error) {
  if (table_exists(db, "PrizeCarTombola", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT Id, Bucket1 FROM PrizeCarTombola ORDER BY Id", s, error)) return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.prize_car_tombola.emplace_back(sqlite3_column_int(s.get(), 0),
                                         static_cast<float>(sqlite3_column_double(s.get(), 1)));
    }
  }
  if (table_exists(db, "Rewards_LoyaltyCars", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT DriverLevel, RewardCarId FROM Rewards_LoyaltyCars ORDER BY Id", s, error)) return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.loyalty_car_rewards.emplace_back(sqlite3_column_int(s.get(), 0), sqlite3_column_int(s.get(), 1));
    }
  }
  if (table_exists(db, "AIDiff", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT id, DisplayName FROM AIDiff ORDER BY id", s, error)) return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.ai_difficulties.push_back({sqlite3_column_int(s.get(), 0), text_col(s.get(), 1), ""});
    }
  }
  if (table_exists(db, "EventShowroomChallenges", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT CarID, EventID FROM EventShowroomChallenges ORDER BY CarID", s, error)) return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.showroom_challenges.emplace_back(sqlite3_column_int(s.get(), 0), sqlite3_column_int(s.get(), 1));
    }
  }
  if (table_exists(db, "Rewards_ShowroomUnlocks", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT NumCompletedUnlocks, RewardCarId FROM Rewards_ShowroomUnlocks", s, error)) return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.showroom_unlocks.emplace_back(sqlite3_column_int(s.get(), 0), sqlite3_column_int(s.get(), 1));
    }
  }
  return true;
}

bool load_layout_table(sqlite3* db, const char* table, const char* sql, std::vector<ControlLayoutRow>& out,
                       std::string* error) {
  if (!table_exists(db, table, error)) return true;
  UniqueStmt s;
  if (!prepare(db, sql, s, error)) return false;
  while (sqlite3_step(s.get()) == SQLITE_ROW) {
    out.push_back({sqlite3_column_int(s.get(), 0), text_col(s.get(), 1), text_col(s.get(), 2)});
  }
  return true;
}

bool load_game_options_and_controls(sqlite3* db, DbWorldLiveryCatalog& out, std::string* error) {
  if (table_exists(db, "GameOptionCategoryMap", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT CatId, OptionId FROM GameOptionCategoryMap", s, error)) return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.game_option_category_map.emplace_back(sqlite3_column_int(s.get(), 0), sqlite3_column_int(s.get(), 1));
    }
  }
  if (table_exists(db, "GameOptionMap", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT OptionId, ValueId FROM GameOptionMap", s, error)) return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.game_option_map.emplace_back(sqlite3_column_int(s.get(), 0), sqlite3_column_int(s.get(), 1));
    }
  }
  if (table_exists(db, "GameOptionValues", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT Id, DisplayName, Token, Value FROM GameOptionValues ORDER BY Id", s, error)) return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.game_option_values.push_back(
          {sqlite3_column_int(s.get(), 0), text_col(s.get(), 1), text_col(s.get(), 2), sqlite3_column_int(s.get(), 3)});
    }
  }
  if (table_exists(db, "GameOptions", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT Id, DisplayName, Token, NumMin, NumMax FROM GameOptions ORDER BY Id", s, error))
      return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.game_options.push_back({sqlite3_column_int(s.get(), 0), text_col(s.get(), 1), text_col(s.get(), 2),
                                  sqlite3_column_int(s.get(), 3), sqlite3_column_int(s.get(), 4)});
    }
  }
  if (table_exists(db, "GameOptionCategories", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT Id, CategoryName, DisplayName FROM GameOptionCategories ORDER BY Id", s, error))
      return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.game_option_categories.push_back(
          {sqlite3_column_int(s.get(), 0), text_col(s.get(), 1), text_col(s.get(), 2)});
    }
  }
  if (table_exists(db, "GameOptionGroups", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT Id, GroupName FROM GameOptionGroups ORDER BY Id", s, error)) return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.game_option_groups.push_back({sqlite3_column_int(s.get(), 0), text_col(s.get(), 1), ""});
    }
  }
  if (table_exists(db, "TeamColors", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT id, DisplayName FROM TeamColors ORDER BY id", s, error)) return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.team_colors.push_back({sqlite3_column_int(s.get(), 0), text_col(s.get(), 1), ""});
    }
  }
  return load_layout_table(db, "ControllerLayouts",
                           "SELECT LayoutId, LeftThumbUp, RightThumbUp FROM ControllerLayouts ORDER BY LayoutId",
                           out.controller_layouts, error) &&
         load_layout_table(db, "WheelLayouts",
                           "SELECT LayoutId, LeftThumbUp, RightThumbUp FROM WheelLayouts ORDER BY LayoutId",
                           out.wheel_layouts, error) &&
         load_layout_table(db, "BristolLayouts",
                           "SELECT LayoutId, LeftThumbUp, RightThumbUp FROM BristolLayouts ORDER BY LayoutId",
                           out.bristol_layouts, error);
}

template <typename T>
void append_if_present(std::vector<T>& dst, const std::vector<T>& src) {
  if (!src.empty()) dst.insert(dst.end(), src.begin(), src.end());
}

}  // namespace

void DbWorldLiveryCatalog::merge_from(const DbWorldLiveryCatalog& o) {
  if (o.database_version != 0) database_version = o.database_version;
  append_if_present(decal_sort_order, o.decal_sort_order);
  append_if_present(vinyl_decals, o.vinyl_decals);
  append_if_present(decals, o.decals);
  append_if_present(stripe_colors, o.stripe_colors);
  append_if_present(special_colors, o.special_colors);
  append_if_present(vinyl_names, o.vinyl_names);
  append_if_present(livery_categories, o.livery_categories);
  append_if_present(camera_overrides, o.camera_overrides);
  append_if_present(car_details, o.car_details);
  append_if_present(thumbnail_types, o.thumbnail_types);
  append_if_present(arcade_car_list, o.arcade_car_list);
  append_if_present(ie_cars, o.ie_cars);
  append_if_present(graffiti_points, o.graffiti_points);
  append_if_present(turn_sections, o.turn_sections);
  append_if_present(start_grid_positions, o.start_grid_positions);
  append_if_present(flying_start_positions, o.flying_start_positions);
  append_if_present(event_recommended_cars, o.event_recommended_cars);
  append_if_present(track_starting_merges, o.track_starting_merges);
  append_if_present(event_music, o.event_music);
  append_if_present(races_special, o.races_special);
  append_if_present(ai_line_choices, o.ai_line_choices);
  append_if_present(event_random_bonuses, o.event_random_bonuses);
  append_if_present(track_pitting_zones, o.track_pitting_zones);
  append_if_present(environment_tod, o.environment_tod);
  append_if_present(pitting_profiles, o.pitting_profiles);
  append_if_present(event_groups, o.event_groups);
  append_if_present(career_event_types, o.career_event_types);
  append_if_present(first_time_career_drivers, o.first_time_career_drivers);
  append_if_present(track_specific_ai, o.track_specific_ai);
  append_if_present(tod_descriptions, o.tod_descriptions);
  append_if_present(prize_car_tombola, o.prize_car_tombola);
  append_if_present(loyalty_car_rewards, o.loyalty_car_rewards);
  append_if_present(ai_difficulties, o.ai_difficulties);
  append_if_present(showroom_challenges, o.showroom_challenges);
  append_if_present(showroom_unlocks, o.showroom_unlocks);
  append_if_present(has_car_experience_ids, o.has_car_experience_ids);
  append_if_present(game_option_category_map, o.game_option_category_map);
  append_if_present(game_option_map, o.game_option_map);
  append_if_present(game_option_values, o.game_option_values);
  append_if_present(game_options, o.game_options);
  append_if_present(game_option_categories, o.game_option_categories);
  append_if_present(game_option_groups, o.game_option_groups);
  append_if_present(controller_layouts, o.controller_layouts);
  append_if_present(wheel_layouts, o.wheel_layouts);
  append_if_present(bristol_layouts, o.bristol_layouts);
  append_if_present(team_colors, o.team_colors);
}

bool load_db_world_livery_catalog(sqlite3* db, DbWorldLiveryCatalog& out, std::string* error) {
  out = DbWorldLiveryCatalog{};
  if (!db) return fail(error, "null sqlite3 handle");
  if (!load_livery_tables(db, out, error)) return false;
  if (!load_camera_and_car_meta(db, out, error)) return false;
  if (!load_track_and_race_tables(db, out, error)) return false;
  if (!load_event_ai_and_reward_tables(db, out, error)) return false;
  if (!load_reward_and_showroom_tables(db, out, error)) return false;
  if (!load_game_options_and_controls(db, out, error)) return false;
  return true;
}

const CameraOverrideRow* find_camera_override_by_car(const DbWorldLiveryCatalog& cat, int32_t car_id) {
  for (const auto& r : cat.camera_overrides) {
    if (r.car_id == car_id) return &r;
  }
  return nullptr;
}

}  // namespace fh1
