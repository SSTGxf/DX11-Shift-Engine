// SQLite loaders for FH1 single-player livery/paint, camera overrides,
// track/race/AI metadata, and game option/controller layout tables.
#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

struct sqlite3;

namespace fh1 {

struct LiveryDecalSortRow {
  int32_t id = 0;
  int32_t make_id = 0;
  int32_t sequence = 0;
  int32_t decal_id = 0;
};

struct LiveryVinylDecalRow {
  int32_t id = 0;
  int32_t category = 0;
  std::string name;
  std::string path;
};

struct LiveryDecalRow {
  int32_t id = 0;
  std::string filename;
  std::string display_name;
  std::string alpha_sort;
};

struct StripeColorRow {
  int32_t ordinal = 0;
  int32_t sequence = 0;
  int32_t color_stripe = 0;
  float metallic_amount = 0.0f;
};

struct SpecialColorRow {
  int32_t id = 0;
  std::string display_name;
  int32_t finish = 0;
  int32_t primary_rgb = 0;
  int32_t secondary_rgb = 0;
};

struct LiveryVinylNameRow {
  int32_t id = 0;
  std::string sequence_text;
  std::string upper_alpha_text;
  std::string lower_alpha_text;
};

struct LiveryCategoryRow {
  int32_t id = 0;
  int32_t liv_type = 0;
  std::string name;
  std::string vinyl_loc_field;
  int32_t sort_order = 0;
};

struct CameraOverrideRow {
  int32_t car_id = 0;
  float follow_low_height = 0.0f;
  float follow_low_radius = 0.0f;
  float follow_low_target_y = 0.0f;
  float follow_high_height = 0.0f;
  float follow_high_radius = 0.0f;
  float follow_high_target_y = 0.0f;
};

struct CarDetailFieldRow {
  int32_t id = 0;
  std::string display_name;
  std::string display_type;
  std::string sort_field;
  int32_t sort_order = 0;
};

struct GraffitiPointRow {
  int32_t id = 0;
  int32_t track_id = 0;
  float split = 0.0f;
  float drift_scalar = 1.0f;
};

struct TurnSectionRow {
  int32_t track_id = 0;
  float begin = 0.0f;
  float end = 0.0f;
  float apex = 0.0f;
};

struct StartGridPosRow {
  int32_t id = 0;
  int32_t start_index = 0;
  float meters_back = 0.0f;
  float meters_right = 0.0f;
  float yaw = 0.0f;
};

struct FlyingStartPosRow {
  int32_t id = 0;
  float pos_x = 0.0f;
  float pos_y = 0.0f;
  float pos_z = 0.0f;
  float speed = 0.0f;
};

struct EventRecommendedCarRow {
  int32_t event_id = 0;
  int32_t car_id = 0;
  bool first_choice = false;
};

struct EventMusicRow {
  int32_t event_id = 0;
  std::string track_name;
  float delay = 0.0f;
};

struct RaceSpecialRow {
  int32_t race_id = 0;
  int32_t coll_obj_layout_id = 0;
  float target_easy = 0.0f;
  float target_med = 0.0f;
  float target_hard = 0.0f;
  float target_pro = 0.0f;
};

struct EnvironmentTodRow {
  int32_t id = 0;
  int32_t environment_id = 0;
  int32_t tod_index = 0;
  int32_t temperature = 0;
  std::string description;
  std::string icon;
};

struct CareerEventTypeRow {
  int32_t id = 0;
  std::string name;
  int32_t banner_id = 0;
  int32_t race_mode_id = 0;
  std::string intro_vo;
  std::string poster_path;
};

struct FirstTimeDriverRow {
  int32_t id = 0;
  int32_t ai_player_id = 0;
  int32_t car_id = 0;
  int32_t livery_level = 0;
  int32_t tuning_level = 0;
};

struct TrackSpecificAiRow {
  int32_t id = 0;
  int32_t track_id = 0;
  int32_t ai_diff_id = 0;
  float dist_behind_boost = 0.0f;
  float start_rubberband_dist = 0.0f;
};

struct GameOptionDefRow {
  int32_t id = 0;
  std::string display_name;
  std::string token;
  int32_t num_min = 0;
  int32_t num_max = 0;
};

struct GameOptionValueRow {
  int32_t id = 0;
  std::string display_name;
  std::string token;
  int32_t value = 0;
};

struct ControlLayoutRow {
  int32_t layout_id = 0;
  std::string left_thumb_up;
  std::string right_thumb_up;
};

struct NamedMetaEntry {
  int32_t id = 0;
  std::string name;
  std::string detail;
};

struct DbWorldLiveryCatalog {
  int32_t database_version = 0;
  std::vector<LiveryDecalSortRow> decal_sort_order;
  std::vector<LiveryVinylDecalRow> vinyl_decals;
  std::vector<LiveryDecalRow> decals;
  std::vector<StripeColorRow> stripe_colors;
  std::vector<SpecialColorRow> special_colors;
  std::vector<LiveryVinylNameRow> vinyl_names;
  std::vector<LiveryCategoryRow> livery_categories;
  std::vector<CameraOverrideRow> camera_overrides;
  std::vector<CarDetailFieldRow> car_details;
  std::vector<NamedMetaEntry> thumbnail_types;
  std::vector<std::pair<int32_t, int32_t>> arcade_car_list;
  std::vector<std::pair<int32_t, int32_t>> ie_cars;
  std::vector<GraffitiPointRow> graffiti_points;
  std::vector<TurnSectionRow> turn_sections;
  std::vector<StartGridPosRow> start_grid_positions;
  std::vector<FlyingStartPosRow> flying_start_positions;
  std::vector<EventRecommendedCarRow> event_recommended_cars;
  std::vector<std::pair<int32_t, int32_t>> track_starting_merges;
  std::vector<EventMusicRow> event_music;
  std::vector<RaceSpecialRow> races_special;
  std::vector<std::pair<int32_t, float>> ai_line_choices;
  std::vector<std::pair<int32_t, int32_t>> event_random_bonuses;
  std::vector<std::pair<int32_t, float>> track_pitting_zones;
  std::vector<EnvironmentTodRow> environment_tod;
  std::vector<NamedMetaEntry> pitting_profiles;
  std::vector<NamedMetaEntry> event_groups;
  std::vector<CareerEventTypeRow> career_event_types;
  std::vector<FirstTimeDriverRow> first_time_career_drivers;
  std::vector<TrackSpecificAiRow> track_specific_ai;
  std::vector<NamedMetaEntry> tod_descriptions;
  std::vector<std::pair<int32_t, float>> prize_car_tombola;
  std::vector<std::pair<int32_t, int32_t>> loyalty_car_rewards;
  std::vector<NamedMetaEntry> ai_difficulties;
  std::vector<std::pair<int32_t, int32_t>> showroom_challenges;
  std::vector<std::pair<int32_t, int32_t>> showroom_unlocks;
  std::vector<int32_t> has_car_experience_ids;
  std::vector<std::pair<int32_t, int32_t>> game_option_category_map;
  std::vector<std::pair<int32_t, int32_t>> game_option_map;
  std::vector<GameOptionValueRow> game_option_values;
  std::vector<GameOptionDefRow> game_options;
  std::vector<NamedMetaEntry> game_option_categories;
  std::vector<NamedMetaEntry> game_option_groups;
  std::vector<ControlLayoutRow> controller_layouts;
  std::vector<ControlLayoutRow> wheel_layouts;
  std::vector<ControlLayoutRow> bristol_layouts;
  std::vector<NamedMetaEntry> team_colors;

  void merge_from(const DbWorldLiveryCatalog& overlay);
};

bool load_db_world_livery_catalog(sqlite3* db, DbWorldLiveryCatalog& out, std::string* error = nullptr);
const CameraOverrideRow* find_camera_override_by_car(const DbWorldLiveryCatalog& cat, int32_t car_id);

}  // namespace fh1
