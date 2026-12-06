#include "fh1data/db_event_specs.h"

#include <sqlite3.h>

#include <memory>
#include <string_view>
#include <unordered_map>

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

template <typename Row, typename KeyFn>
void merge_rows(std::vector<Row>& dst, const std::vector<Row>& src, KeyFn key_fn) {
  if (src.empty()) return;
  std::unordered_map<int64_t, size_t> index;
  index.reserve(dst.size() + src.size());
  for (size_t i = 0; i < dst.size(); ++i) index[key_fn(dst[i])] = i;
  for (const Row& r : src) {
    const int64_t k = key_fn(r);
    if (auto it = index.find(k); it != index.end()) {
      dst[it->second] = r;
    } else {
      index[k] = dst.size();
      dst.push_back(r);
    }
  }
}

bool load_events(sqlite3* db, std::vector<EventSpecRow>& out, std::string* error) {
  out.clear();
  if (!table_exists(db, "Events", error)) return true;
  static constexpr const char* kSql =
      "SELECT Id, Description, NumberOfRaces, PittingProfileID, CrowdSize, CrowdExcitement, "
      "NumberOfDrivers, IsDLC, EventOrder, GroupMask, TargetClass, "
      "AISkillEasy, AISkillMed, AISkillHard, AISkillPro, "
      "AITemperamentEasy, AITemperamentMed, AITemperamentHard, AITemperamentPro, "
      "AIRubberbandEasy, AIRubberbandMed, AIRubberbandHard, AIRubberbandPro, "
      "CanDupPlayerCar, PlayerCarTargetClass, CreditsMultiplier, "
      "TimeOfDayStart, TimeOfDayEnd, TimeOfDayDescriptionID, EventLogo, HubId, "
      "PlayerGridPosition, NemesisGridPosition, Duration, Sponsor, "
      "RestrictionDescription, AdditionalAudioCueProject, UpgradeAI "
      "FROM Events ORDER BY Id";
  UniqueStmt stmt;
  if (!prepare(db, kSql, stmt, error)) return false;
  int rc = SQLITE_OK;
  while ((rc = sqlite3_step(stmt.get())) == SQLITE_ROW) {
    sqlite3_stmt* s = stmt.get();
    EventSpecRow r;
    r.id = sqlite3_column_int(s, 0);
    r.description = text_col(s, 1);
    r.number_of_races = sqlite3_column_int(s, 2);
    r.pitting_profile_id = sqlite3_column_int(s, 3);
    r.crowd_size = static_cast<float>(sqlite3_column_double(s, 4));
    r.crowd_excitement = static_cast<float>(sqlite3_column_double(s, 5));
    r.number_of_drivers = sqlite3_column_int(s, 6);
    r.is_dlc = sqlite3_column_int(s, 7) != 0;
    r.event_order = sqlite3_column_int(s, 8);
    r.group_mask = sqlite3_column_int(s, 9);
    r.target_class = sqlite3_column_int(s, 10);
    for (int i = 0; i < 4; ++i) {
      r.ai_skill[static_cast<size_t>(i)] = sqlite3_column_int(s, 11 + i);
      r.ai_temperament[static_cast<size_t>(i)] = sqlite3_column_int(s, 15 + i);
      r.ai_rubberband[static_cast<size_t>(i)] = sqlite3_column_int(s, 19 + i);
    }
    r.can_dup_player_car = sqlite3_column_int(s, 23) != 0;
    r.player_car_target_class = sqlite3_column_int(s, 24);
    r.credits_multiplier = static_cast<float>(sqlite3_column_double(s, 25));
    r.tod_start = sqlite3_column_int(s, 26);
    r.tod_end = sqlite3_column_int(s, 27);
    r.tod_description_id = sqlite3_column_int(s, 28);
    r.event_logo = text_col(s, 29);
    r.hub_id = sqlite3_column_int(s, 30);
    r.player_grid_position = sqlite3_column_int(s, 31);
    r.nemesis_grid_position = sqlite3_column_int(s, 32);
    r.duration = sqlite3_column_int(s, 33);
    r.sponsor = text_col(s, 34);
    r.restriction_description = text_col(s, 35);
    r.additional_audio_cue_project = text_col(s, 36);
    r.upgrade_ai = sqlite3_column_int(s, 37) != 0;
    out.push_back(std::move(r));
  }
  return rc == SQLITE_DONE ? true : fail(error, sqlite3_errmsg(db));
}

bool load_tracks(sqlite3* db, std::vector<TrackSpecRow>& out, std::string* error) {
  out.clear();
  if (!table_exists(db, "Tracks", error)) return true;
  static constexpr const char* kSql =
      "SELECT id, ShortDisplayName, MediaName, RibbonIndex, ReverseIndex, "
      "DefaultStartGridPositionsId, FlyingStartPosId, Logo, LogoSmall, "
      "IsRealWorld, IsReverse, IsHomespace, Active, MiniRibbonPath, ContentId, "
      "IsPurchased, MPSortOrder, MPPitProfile, CarsPerUniverse, Renderable, "
      "DriftScoreScalar, XMirror321, IsInstalled, WinningsScalar, "
      "QuickRaceLapCountKinect, QuickRaceLapCount, RichPresence, SatImageName, "
      "MinRecommendedCarClass, MaxRecommendedCarClass, NumSplitPoints, DevOnly, VisibleInMP "
      "FROM Tracks ORDER BY id";
  UniqueStmt stmt;
  if (!prepare(db, kSql, stmt, error)) return false;
  int rc = SQLITE_OK;
  while ((rc = sqlite3_step(stmt.get())) == SQLITE_ROW) {
    sqlite3_stmt* s = stmt.get();
    TrackSpecRow r;
    r.id = sqlite3_column_int(s, 0);
    r.short_display_name = text_col(s, 1);
    r.media_name = text_col(s, 2);
    r.ribbon_index = sqlite3_column_int(s, 3);
    r.reverse_index = sqlite3_column_int(s, 4);
    r.default_start_grid_positions_id = sqlite3_column_int(s, 5);
    r.flying_start_pos_id = sqlite3_column_int(s, 6);
    r.logo = text_col(s, 7);
    r.logo_small = text_col(s, 8);
    r.is_real_world = sqlite3_column_int(s, 9) != 0;
    r.is_reverse = sqlite3_column_int(s, 10) != 0;
    r.is_homespace = sqlite3_column_int(s, 11) != 0;
    r.active = sqlite3_column_int(s, 12) != 0;
    r.mini_ribbon_path = text_col(s, 13);
    r.content_id = sqlite3_column_int(s, 14);
    r.is_purchased = sqlite3_column_int(s, 15) != 0;
    r.mp_sort_order = sqlite3_column_int(s, 16);
    r.mp_pit_profile = sqlite3_column_int(s, 17);
    r.cars_per_universe = sqlite3_column_int(s, 18);
    r.renderable = sqlite3_column_int(s, 19) != 0;
    r.drift_score_scalar = static_cast<float>(sqlite3_column_double(s, 20));
    r.x_mirror_321 = sqlite3_column_int(s, 21) != 0;
    r.is_installed = sqlite3_column_int(s, 22) != 0;
    r.winnings_scalar = static_cast<float>(sqlite3_column_double(s, 23));
    r.quick_race_lap_count_kinect = sqlite3_column_int(s, 24);
    r.quick_race_lap_count = sqlite3_column_int(s, 25);
    r.rich_presence = sqlite3_column_int(s, 26);
    r.sat_image_name = text_col(s, 27);
    r.min_recommended_car_class = sqlite3_column_int(s, 28);
    r.max_recommended_car_class = sqlite3_column_int(s, 29);
    r.num_split_points = sqlite3_column_int(s, 30);
    r.dev_only = sqlite3_column_int(s, 31) != 0;
    r.visible_in_mp = sqlite3_column_int(s, 32) != 0;
    out.push_back(std::move(r));
  }
  return rc == SQLITE_DONE ? true : fail(error, sqlite3_errmsg(db));
}

bool load_ai_players(sqlite3* db, std::vector<AiPlayerSpecRow>& out, std::string* error) {
  out.clear();
  if (!table_exists(db, "AIPlayers", error)) return true;
  static constexpr const char* kSql =
      "SELECT Id, CountryId, UISkill, Fee, HiredSkill, HiredAggro, DriverTypeID, "
      "Bio, Rank, WristbandLevel, IsFreeRoam, DriverModelStreet, DriverModelRace, ShortCutChance "
      "FROM AIPlayers ORDER BY Id";
  UniqueStmt stmt;
  if (!prepare(db, kSql, stmt, error)) return false;
  int rc = SQLITE_OK;
  while ((rc = sqlite3_step(stmt.get())) == SQLITE_ROW) {
    sqlite3_stmt* s = stmt.get();
    out.push_back({sqlite3_column_int(s, 0), sqlite3_column_int(s, 1), sqlite3_column_int(s, 2),
                   sqlite3_column_int(s, 3), sqlite3_column_int(s, 4), sqlite3_column_int(s, 5),
                   sqlite3_column_int(s, 6), text_col(s, 7), sqlite3_column_int(s, 8), sqlite3_column_int(s, 9),
                   sqlite3_column_int(s, 10) != 0, text_col(s, 11), text_col(s, 12),
                   static_cast<float>(sqlite3_column_double(s, 13))});
  }
  return rc == SQLITE_DONE ? true : fail(error, sqlite3_errmsg(db));
}

bool load_races_rally_challenges(sqlite3* db, DbEventSpecs& out, std::string* error) {
  if (table_exists(db, "EventParticipants", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT ID, Priority, BucketId, HorizonEventID FROM EventParticipants ORDER BY ID", s, error))
      return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.event_participants.push_back({sqlite3_column_int(s.get(), 0), sqlite3_column_int(s.get(), 1),
                                        sqlite3_column_int(s.get(), 2), text_col(s.get(), 3)});
    }
  }
  if (table_exists(db, "Races", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT Id, ModeRaceNumber, TimeOfDayIndex, HorizonEventID FROM Races ORDER BY Id", s, error))
      return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.races.push_back({sqlite3_column_int(s.get(), 0), sqlite3_column_int(s.get(), 1),
                           sqlite3_column_int(s.get(), 2), text_col(s.get(), 3)});
    }
  }
  if (table_exists(db, "RallyScoring", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT Id, WristbandLevel, Place, Points FROM RallyScoring ORDER BY Id", s, error)) return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.rally_scoring.push_back({sqlite3_column_int(s.get(), 0), sqlite3_column_int(s.get(), 1),
                                   sqlite3_column_int(s.get(), 2), sqlite3_column_int(s.get(), 3)});
    }
  }
  if (table_exists(db, "RallyWristbandLevels", error)) {
    static constexpr const char* kSql =
        "SELECT Id, RivalScoreMultiplier, RivalScoreCap, NemesisBonus, Color "
        "FROM RallyWristbandLevels ORDER BY Id";
    UniqueStmt s;
    if (!prepare(db, kSql, s, error)) return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.rally_wristbands.push_back({sqlite3_column_int(s.get(), 0),
                                      static_cast<float>(sqlite3_column_double(s.get(), 1)),
                                      static_cast<float>(sqlite3_column_double(s.get(), 2)),
                                      sqlite3_column_int(s.get(), 3), sqlite3_column_int(s.get(), 4)});
    }
  }
  if (table_exists(db, "CarChallenges", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT CarId, Total FROM CarChallenges ORDER BY CarId", s, error)) return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.car_challenges.push_back({sqlite3_column_int(s.get(), 0), sqlite3_column_int(s.get(), 1)});
    }
  }
  if (table_exists(db, "CarChallengeTitles", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT CarId, ChallengeIndex, LocHash FROM CarChallengeTitles ORDER BY CarId, ChallengeIndex", s,
                 error)) {
      return false;
    }
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.car_challenge_titles.push_back(
          {sqlite3_column_int(s.get(), 0), sqlite3_column_int(s.get(), 1), sqlite3_column_int(s.get(), 2)});
    }
  }
  return true;
}

bool load_offers_and_rewards(sqlite3* db, DbEventSpecs& out, std::string* error) {
  if (table_exists(db, "ContentOffers", error)) {
    static constexpr const char* kSql =
        "SELECT ID, OfferId, DisplayName, Description, LicenseLevel, LicenseMask, IsDLC, "
        "ImagePath, ThumbPath, IsInstalled, IsPurchased, IsVIP, Hidden, IsALaCarte, SeasonPassOffer "
        "FROM ContentOffers ORDER BY OfferId";
    UniqueStmt s;
    if (!prepare(db, kSql, s, error)) return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      sqlite3_stmt* st = s.get();
      out.content_offers.push_back(
          {text_col(st, 0), sqlite3_column_int64(st, 1), text_col(st, 2), text_col(st, 3), sqlite3_column_int(st, 4),
           sqlite3_column_int(st, 5), sqlite3_column_int(st, 6) != 0, text_col(st, 7), text_col(st, 8),
           sqlite3_column_int(st, 9) != 0, sqlite3_column_int(st, 10) != 0, sqlite3_column_int(st, 11) != 0,
           sqlite3_column_int(st, 12) != 0, sqlite3_column_int(st, 13) != 0, sqlite3_column_int64(st, 14)});
    }
  }
  if (table_exists(db, "ContentOffersMapping", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT Id, OfferId, ContentId, ContentType FROM ContentOffersMapping ORDER BY Id", s, error))
      return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.content_offer_mappings.push_back({sqlite3_column_int(s.get(), 0), sqlite3_column_int64(s.get(), 1),
                                            sqlite3_column_int(s.get(), 2), sqlite3_column_int(s.get(), 3)});
    }
  }
  if (table_exists(db, "Rewards_DriverLevelv3", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT Id, DriverLevel, RewardCarId FROM Rewards_DriverLevelv3 ORDER BY Id", s, error))
      return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.driver_level_rewards.push_back(
          {sqlite3_column_int(s.get(), 0), sqlite3_column_int(s.get(), 1), sqlite3_column_int(s.get(), 2)});
    }
  }
  if (table_exists(db, "Rewards_EventUnlock", error)) {
    UniqueStmt s;
    if (!prepare(db, "SELECT Id, EventId, UnlockEventId FROM Rewards_EventUnlock ORDER BY Id", s, error)) return false;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
      out.event_unlock_rewards.push_back(
          {sqlite3_column_int(s.get(), 0), sqlite3_column_int(s.get(), 1), sqlite3_column_int(s.get(), 2)});
    }
  }
  return true;
}

}  // namespace

void DbEventSpecs::merge_from(const DbEventSpecs& o) {
  merge_rows(events, o.events, [](const EventSpecRow& r) { return int64_t(r.id); });
  merge_rows(tracks, o.tracks, [](const TrackSpecRow& r) { return int64_t(r.id); });
  merge_rows(ai_players, o.ai_players, [](const AiPlayerSpecRow& r) { return int64_t(r.id); });
  merge_rows(event_participants, o.event_participants, [](const EventParticipantMetaRow& r) { return int64_t(r.id); });
  merge_rows(races, o.races, [](const RaceMetaRow& r) { return int64_t(r.id); });
  merge_rows(rally_scoring, o.rally_scoring, [](const RallyScoringMetaRow& r) { return int64_t(r.id); });
  merge_rows(rally_wristbands, o.rally_wristbands, [](const RallyWristbandMetaRow& r) { return int64_t(r.id); });
  merge_rows(car_challenges, o.car_challenges, [](const CarChallengeCountRow& r) { return int64_t(r.car_id); });
  merge_rows(car_challenge_titles, o.car_challenge_titles,
             [](const CarChallengeTitleRow& r) { return (int64_t(r.car_id) << 16) | int64_t(r.challenge_index); });
  merge_rows(content_offers, o.content_offers, [](const ContentOfferRow& r) { return r.offer_id; });
  merge_rows(content_offer_mappings, o.content_offer_mappings,
             [](const ContentOfferMappingMetaRow& r) { return int64_t(r.id); });
  merge_rows(driver_level_rewards, o.driver_level_rewards, [](const RewardMetaRow& r) { return int64_t(r.id); });
  merge_rows(event_unlock_rewards, o.event_unlock_rewards, [](const RewardMetaRow& r) { return int64_t(r.id); });
}

bool load_db_event_specs(sqlite3* db, DbEventSpecs& out, std::string* error) {
  out = DbEventSpecs{};
  if (!db) return fail(error, "null sqlite3 handle");
  if (!load_events(db, out.events, error)) return false;
  if (!load_tracks(db, out.tracks, error)) return false;
  if (!load_ai_players(db, out.ai_players, error)) return false;
  if (!load_races_rally_challenges(db, out, error)) return false;
  if (!load_offers_and_rewards(db, out, error)) return false;
  return true;
}

const EventSpecRow* find_event_spec_by_id(const DbEventSpecs& specs, int32_t event_id) {
  for (const auto& r : specs.events) {
    if (r.id == event_id) return &r;
  }
  return nullptr;
}

const TrackSpecRow* find_track_spec_by_id(const DbEventSpecs& specs, int32_t track_id) {
  for (const auto& r : specs.tracks) {
    if (r.id == track_id) return &r;
  }
  return nullptr;
}

}  // namespace fh1
