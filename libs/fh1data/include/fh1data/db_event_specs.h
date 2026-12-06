// Extended event, track, AI roster, rally, 1000 Club challenge, DLC offer,
// and progression reward SQLite metadata loaders for FH1 gamedb.slt / TU4 / DLC.
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

struct sqlite3;

namespace fh1 {

struct EventSpecRow {
  int32_t id = 0;
  std::string description;
  int32_t number_of_races = 0;
  int32_t pitting_profile_id = 0;
  float crowd_size = 0.0f;
  float crowd_excitement = 0.0f;
  int32_t number_of_drivers = 0;
  bool is_dlc = false;
  int32_t event_order = 0;
  int32_t group_mask = 0;
  int32_t target_class = 0;
  std::array<int32_t, 4> ai_skill{};        // Easy, Med, Hard, Pro
  std::array<int32_t, 4> ai_temperament{};  // Easy, Med, Hard, Pro
  std::array<int32_t, 4> ai_rubberband{};   // Easy, Med, Hard, Pro
  bool can_dup_player_car = false;
  int32_t player_car_target_class = 0;
  float credits_multiplier = 1.0f;
  int32_t tod_start = 0;
  int32_t tod_end = 0;
  int32_t tod_description_id = 0;
  std::string event_logo;
  int32_t hub_id = 0;
  int32_t player_grid_position = 0;
  int32_t nemesis_grid_position = 0;
  int32_t duration = 0;
  std::string sponsor;
  std::string restriction_description;
  std::string additional_audio_cue_project;
  bool upgrade_ai = false;
};

struct TrackSpecRow {
  int32_t id = 0;
  std::string short_display_name;
  std::string media_name;
  int32_t ribbon_index = 0;
  int32_t reverse_index = 0;
  int32_t default_start_grid_positions_id = 0;
  int32_t flying_start_pos_id = 0;
  std::string logo;
  std::string logo_small;
  bool is_real_world = false;
  bool is_reverse = false;
  bool is_homespace = false;
  bool active = true;
  std::string mini_ribbon_path;
  int32_t content_id = 0;
  bool is_purchased = false;
  int32_t mp_sort_order = 0;
  int32_t mp_pit_profile = 0;
  int32_t cars_per_universe = 0;
  bool renderable = true;
  float drift_score_scalar = 1.0f;
  bool x_mirror_321 = false;
  bool is_installed = false;
  float winnings_scalar = 1.0f;
  int32_t quick_race_lap_count_kinect = 0;
  int32_t quick_race_lap_count = 0;
  int32_t rich_presence = 0;
  std::string sat_image_name;
  int32_t min_recommended_car_class = 0;
  int32_t max_recommended_car_class = 0;
  int32_t num_split_points = 0;
  bool dev_only = false;
  bool visible_in_mp = false;
};

struct AiPlayerSpecRow {
  int32_t id = 0;
  int32_t country_id = 0;
  int32_t ui_skill = 0;
  int32_t fee = 0;
  int32_t hired_skill = 0;
  int32_t hired_aggro = 0;
  int32_t driver_type_id = 0;
  std::string bio;
  int32_t rank = 0;
  int32_t wristband_level = 0;
  bool is_free_roam = false;
  std::string driver_model_street;
  std::string driver_model_race;
  float shortcut_chance = 0.0f;
};

struct EventParticipantMetaRow {
  int32_t id = 0;
  int32_t priority = 0;
  int32_t bucket_id = 0;
  std::string horizon_event_id;
};

struct RaceMetaRow {
  int32_t id = 0;
  int32_t mode_race_number = 0;
  int32_t tod_index = 0;
  std::string horizon_event_id;
};

struct RallyScoringMetaRow {
  int32_t id = 0;
  int32_t wristband_level = 0;
  int32_t place = 0;
  int32_t points = 0;
};

struct RallyWristbandMetaRow {
  int32_t id = 0;
  float rival_score_multiplier = 1.0f;
  float rival_score_cap = 0.0f;
  int32_t nemesis_bonus = 0;
  int32_t color = 0;
};

struct CarChallengeCountRow {
  int32_t car_id = 0;
  int32_t total = 0;
};

struct CarChallengeTitleRow {
  int32_t car_id = 0;
  int32_t challenge_index = 0;
  int32_t loc_hash = 0;
};

struct ContentOfferRow {
  std::string id_key;
  int64_t offer_id = 0;
  std::string display_name;
  std::string description;
  int32_t license_level = 0;
  int32_t license_mask = 0;
  bool is_dlc = false;
  std::string image_path;
  std::string thumb_path;
  bool is_installed = false;
  bool is_purchased = false;
  bool is_vip = false;
  bool hidden = false;
  bool is_a_la_carte = false;
  int64_t season_pass_offer = 0;
};

struct ContentOfferMappingMetaRow {
  int32_t id = 0;
  int64_t offer_id = 0;
  int32_t content_id = 0;
  int32_t content_type = 0;
};

struct RewardMetaRow {
  int32_t id = 0;
  int32_t ref_id = 0;
  int32_t target_id = 0;
};

struct DbEventSpecs {
  std::vector<EventSpecRow> events;
  std::vector<TrackSpecRow> tracks;
  std::vector<AiPlayerSpecRow> ai_players;
  std::vector<EventParticipantMetaRow> event_participants;
  std::vector<RaceMetaRow> races;
  std::vector<RallyScoringMetaRow> rally_scoring;
  std::vector<RallyWristbandMetaRow> rally_wristbands;
  std::vector<CarChallengeCountRow> car_challenges;
  std::vector<CarChallengeTitleRow> car_challenge_titles;
  std::vector<ContentOfferRow> content_offers;
  std::vector<ContentOfferMappingMetaRow> content_offer_mappings;
  std::vector<RewardMetaRow> driver_level_rewards;
  std::vector<RewardMetaRow> event_unlock_rewards;

  void merge_from(const DbEventSpecs& overlay);
};

bool load_db_event_specs(sqlite3* db, DbEventSpecs& out, std::string* error = nullptr);
const EventSpecRow* find_event_spec_by_id(const DbEventSpecs& specs, int32_t event_id);
const TrackSpecRow* find_track_spec_by_id(const DbEventSpecs& specs, int32_t track_id);

}  // namespace fh1
