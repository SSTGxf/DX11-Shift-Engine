// SQLite loader for FH1 `NewProfile_*` initial save-profile template tables
// embedded in `gamedb.slt` (default unlocked car experience IDs, initial
// last-used garage slot, and career/garage/event/aggregate seed schemas).
#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

struct sqlite3;

namespace fh1 {

struct NewProfileAiHistoryRow {
  int32_t ai_player_id = 0;
  int32_t lvl = 0;
  int32_t total_winnings = 0;
  float distance_driven = 0.0f;
  float time_driven = 0.0f;
  int32_t num_victories = 0;
  int32_t num_podiums = 0;
  int32_t num_races = 0;
  int32_t total_repairs = 0;
};

struct NewProfileAffinityRow {
  int32_t group_id = 0;
  int32_t xp = 0;
  float time_driven = 0.0f;
  float distance_driven = 0.0f;
};

struct NewProfileCarGroupRow {
  int32_t id = 0;
  int32_t sort_order = 0;
  std::string display_name;
};

struct NewProfileGarageRow {
  int32_t id = 0;
  int32_t car_id = 0;
  int32_t performance_index = 0;
  int32_t class_id = 0;
  int32_t parts_value = 0;
  std::string original_owner;
};

struct NewProfileEventResultRow {
  int32_t event_id = 0;
  int32_t place = 0;
  int32_t rivals_beaten = 0;
};

struct NewProfileAggregateRow {
  int32_t entry_type = 0;
  int32_t count = 0;
  double value = 0.0;
};

struct DbNewProfileTemplate {
  int32_t last_used_garage_id = 0;
  bool has_last_used_garage_id = false;
  std::vector<int32_t> car_experience_unlocks;
  std::vector<int32_t> car_experience_reveals_seen;
  std::vector<int32_t> career_event_unlocks;
  std::vector<int32_t> career_hub_unlocks;
  std::vector<int32_t> content_seen;
  std::vector<std::pair<int32_t, int32_t>> badge_title_progress;
  std::vector<int32_t> badge_title_unlocks;
  std::vector<std::pair<int32_t, int32_t>> car_poi_progress;
  std::vector<NewProfileAiHistoryRow> ai_history;
  std::vector<NewProfileAffinityRow> affinity;
  std::vector<NewProfileCarGroupRow> car_groups;
  std::vector<NewProfileEventResultRow> event_results;
  std::vector<NewProfileGarageRow> garage;
  std::vector<std::pair<int32_t, int32_t>> purchased_parts;
  std::vector<std::pair<int32_t, int32_t>> race_results;
  std::vector<std::pair<int32_t, int32_t>> track_usage;
  std::vector<std::pair<int32_t, int32_t>> change_tracking;
  std::vector<NewProfileAggregateRow> gameplay_aggregate;

  void merge_from(const DbNewProfileTemplate& overlay);
};

bool load_db_new_profile_template(sqlite3* db, DbNewProfileTemplate& out, std::string* error = nullptr);

}  // namespace fh1
