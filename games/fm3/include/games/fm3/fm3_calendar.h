// Forza Motorsport 3 Season Play Calendar (`calendar.cal`), Career Database Catalog,
// FM3 Car Eligibility Evaluator, Season Play Director, and Event List Grid (FM3-26).
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "data/event_restrictions.h"
#include "garage/garage.h"
#include "shift/vfs/vfs.h"

namespace shift::games::fm3 {

// Day types encoded in Media/ProfileSchema/calendar.cal.
enum class Fm3DayType : uint16_t {
  kStandardWeekday = 1,  // Standard weekday 3-event choice slot
  kIntroWeekday = 3,     // Intro weekday event slot
  kChampionshipCup = 8,  // Bi-weekly weekend Championship Cup
  kOffDay = 100,         // Off-day (no race scheduled)
};

const char* to_string(Fm3DayType type);

struct Fm3CalendarDate {
  uint16_t year = 2009;
  uint8_t month = 1;
  uint8_t day = 1;
  bool operator==(const Fm3CalendarDate&) const = default;
};

struct Fm3CalendarDay {
  uint16_t day_type = static_cast<uint16_t>(Fm3DayType::kOffDay);
  uint32_t reserved = 0;
  uint16_t week_index = 0;  // 0..63
  uint8_t day_of_week = 0;  // 0..6

  Fm3DayType kind() const { return static_cast<Fm3DayType>(day_type); }
  bool is_race_day() const {
    return day_type == static_cast<uint16_t>(Fm3DayType::kStandardWeekday) ||
           day_type == static_cast<uint16_t>(Fm3DayType::kIntroWeekday) ||
           day_type == static_cast<uint16_t>(Fm3DayType::kChampionshipCup);
  }
  bool is_championship_day() const { return day_type == static_cast<uint16_t>(Fm3DayType::kChampionshipCup); }
};

struct Fm3Calendar {
  static constexpr size_t kSeasonDateCount = 10;
  static constexpr size_t kHeaderBytes = kSeasonDateCount * 4;  // 40 B
  static constexpr size_t kWeeks = 64;
  static constexpr size_t kDaysPerWeek = 7;
  static constexpr size_t kTotalDays = kWeeks * kDaysPerWeek;  // 448 days
  static constexpr size_t kBodyBytes = kTotalDays * 6;         // 2,688 B
  static constexpr size_t kExpectedBytes = kHeaderBytes + kBodyBytes;  // 2,728 B

  std::array<Fm3CalendarDate, kSeasonDateCount> season_start_dates{};
  std::vector<Fm3CalendarDay> days;  // 448 entries when valid

  bool valid() const { return days.size() == kTotalDays; }
  const Fm3CalendarDay* day_at(size_t week, size_t day_of_week) const;
  size_t count_by_type(uint16_t day_type) const;

  static Fm3Calendar make_synthetic();
};

// Parses Media/ProfileSchema/calendar.cal (exact 2,728 bytes: 40B header + 448 x 6B body).
bool parse_calendar_cal(std::span<const uint8_t> bytes, Fm3Calendar& out, std::string* err = nullptr);

// Serializes an Fm3Calendar back to exact big-endian 2,728-byte calendar.cal binary layout.
std::vector<uint8_t> serialize_calendar_cal(const Fm3Calendar& cal);

// -----------------------------------------------------------------------------
// FM3 Career Database Catalog (`Media/DB/gamedb.slt` + Disc 2 merge overlays)
// -----------------------------------------------------------------------------

struct Fm3ChampSeries {
  int32_t season = 1;  // 1..6
  int64_t event_id = 0;
  int32_t target_class = 1;  // E(1), C(3), A(5), R3(7), R2(8), R1(9)
  std::string name;
};

struct Fm3CarClassBand {
  int32_t id = 0;  // 0..10 (F, E, D, C, B, A, S, R3, R2, R1, X/U)
  std::string name;
  double raw_min = 0.0;
  double raw_max = 1.0;
  int32_t shown_max = 999;
};

struct Fm3EventDef {
  int64_t id = 0;
  std::string name;
  int32_t level = 0;                    // minimum DriverLevel to unlock
  int32_t target_class = -1;            // -1 = unrestricted, else CarClasses.Id (0..10)
  int32_t career_min_eligible_pi = 0;   // CareerMinEligiblePI (shown PI floor, 0 = none)
  uint32_t group_mask = 0;
  uint32_t day_pattern = 0;
  int64_t cash_prize = 0;
  int64_t series_prize = 0;
  int32_t number_of_races = 1;
  int32_t number_of_drivers = 8;
  int32_t game_type_id = 0;
  int32_t scoring_id = 0;
  bool is_dlc = false;
  bool is_championship = false;
  shift::data::RestrictionSet restriction;
};

struct Fm3RaceDef {
  int64_t id = 0;
  int64_t event_id = 0;
  int64_t track_id = 0;
  int32_t ribbon_index = 0;
  int32_t laps = 3;
  int32_t race_index = 0;
  int32_t game_type_id = 0;
  double winnings_scalar = 1.0;
  double drift_score_scalar = 1.0;
  double distance_m = 0.0;
};

struct Fm3ScoringEntry {
  int32_t place = 1;         // 1-based finish position
  int32_t points = 0;        // championship points awarded
  double cash_share = 0.0;   // fraction of CashPrize (e.g. 1.0 for 1st, 0.65 for 2nd)
};

struct Fm3EventScoring {
  int32_t scoring_id = 0;
  std::vector<Fm3ScoringEntry> places;

  int32_t points_for_place(int place) const;
  double cash_share_for_place(int place) const;
};

struct Fm3GridOrderingRule {
  int32_t id = 0;
  std::string name;
  int32_t method = 0;
  bool reverse = false;
};

struct Fm3PlayerLevelDef {
  int32_t level = 1;      // 1..50
  int64_t min_xp = 0;     // cumulative XP required to reach this level
  std::string title;
};

struct Fm3DriverLevelReward {
  int32_t driver_level = 1;
  int64_t initial_car_id = 0;  // 0 = wildcard / all starter cars
  int64_t reward_car_id = 0;
  int64_t bonus_credits = 0;
};

struct Fm3CarPartDiscount {
  int32_t level = 0;            // Car Level / Affinity Level (0..5)
  int32_t discount_percent = 0; // 0, 10, 20, 30, 50, 100
  int64_t required_xp = 0;
  int64_t make_id = 0;          // 0 = global curve across all makes
};

struct Fm3TuningOption {
  int32_t id = 0;
  std::string name;
  int32_t category = 0;
  double min_val = 0.0;
  double max_val = 1.0;
  double default_val = 0.5;
  double step = 0.05;
  std::string unit;
};

// Full FM3 vehicle descriptor for eligibility and restriction evaluation.
struct Fm3CarSpec {
  int64_t id = 0;
  int64_t make_id = 0;
  uint32_t year = 2009;
  uint32_t value = 0;
  int32_t class_id = 0;  // 0..10 (F..X/U)
  double raw_pi = 0.0;
  int32_t shown_pi = 200;
  std::string display_name;
  std::string media_name;
  uint8_t body_family = 0;
  uint8_t family_special = 0;   // restriction bit 13
  uint8_t region_id = 0;
  uint8_t country_id = 0;
  uint16_t model_family = 0;
  uint16_t car_model_id = 0;    // restriction bit 23 (falls back to id if 0)
  uint8_t drive_type_id = 0;    // 1=FWD, 2=RWD, 3=AWD
  uint8_t engine_config_id = 0; // restriction bit 27
  uint8_t engine_placement_id = 0;  // restriction bit 29
  uint8_t cylinders = 0;        // restriction bit 31
  uint8_t aspiration_id = 0;    // restriction bits 32 (min) & 33 (exact)
  uint8_t car_type_id = 0;      // restriction bit 36
  bool rally_upgraded = false;
  double curb_weight_kg = 1400.0;
};

struct Fm3CarEligibilityResult {
  bool eligible = true;
  std::vector<std::string> reasons;
};

// Evaluates TargetClass, CareerMinEligiblePI, base restrictions, and all FM3 extra_fields bits:
// 0=Class, 5=NumericLimit5, 13=FamilySpecial, 23=CarModel, 27=EngineConfig,
// 29=EnginePlacement, 31=Cylinders, 32=AspirationMin, 33=Aspiration, 36=CarType.
Fm3CarEligibilityResult evaluate_car_eligibility(const Fm3EventDef& ev, const Fm3CarSpec& car);

class Fm3CareerCatalog {
 public:
  bool load_from_vfs(const shift::vfs::VirtualFileSystem& vfs, std::string* err = nullptr);
  bool load_from_bytes(std::span<const uint8_t> db_bytes, std::string* err = nullptr);
  bool apply_merge_sqlite(std::span<const uint8_t> merge_bytes, std::string_view label, std::string* err = nullptr);
  bool apply_sql_patch(std::string_view sql_text, std::string_view label, std::string* err = nullptr);

  // Clean synthetic catalog with 6 ChampSeries, events, races, 11 CarClasses,
  // 50-level PlayerLevelDef (up to 2,030,000 XP), Rewards_DriverLevelv3,
  // Rewards_CarPartDiscounts (0..100%), and Tuning_Options.
  static Fm3CareerCatalog make_synthetic();

  const std::vector<Fm3ChampSeries>& champ_series() const { return champ_series_; }
  const std::vector<Fm3EventDef>& events() const { return events_; }
  const std::vector<Fm3RaceDef>& races() const { return races_; }
  const std::vector<Fm3CarClassBand>& car_classes() const { return car_classes_; }
  const std::vector<Fm3EventScoring>& event_scoring() const { return scoring_; }
  const std::vector<Fm3GridOrderingRule>& grid_ordering() const { return grid_ordering_; }
  const std::vector<Fm3PlayerLevelDef>& player_levels() const { return player_levels_; }
  const std::vector<Fm3DriverLevelReward>& driver_level_rewards() const { return driver_rewards_; }
  const std::vector<Fm3CarPartDiscount>& part_discounts() const { return part_discounts_; }
  const std::vector<Fm3TuningOption>& tuning_options() const { return tuning_options_; }
  const std::vector<Fm3CarSpec>& cars() const { return cars_; }
  const std::vector<std::string>& patches_applied() const { return patches_applied_; }

  size_t restriction_rows_total() const { return restriction_rows_total_; }
  size_t restriction_rows_decoded() const { return restriction_rows_decoded_; }

  const Fm3EventDef* find_event(int64_t event_id) const;
  const Fm3ChampSeries* find_champ_series_for_season(int season) const;
  const Fm3EventScoring* find_scoring(int32_t scoring_id) const;
  const Fm3CarSpec* find_car(int64_t car_id) const;
  std::vector<const Fm3RaceDef*> races_for_event(int64_t event_id) const;
  std::vector<garage::ClassBand> to_garage_class_bands() const;

 private:
  struct SqliteHolder;
  bool reload_from_sqlite(void* sqlite_db, std::string* err);
  void rebuild_indices();

  std::vector<uint8_t> active_db_bytes_;
  std::vector<std::pair<std::string, std::vector<uint8_t>>> pending_merges_;
  std::vector<std::pair<std::string, std::string>> pending_sqls_;
  std::vector<std::string> patches_applied_;

  std::vector<Fm3ChampSeries> champ_series_;
  std::vector<Fm3EventDef> events_;
  std::vector<Fm3RaceDef> races_;
  std::vector<Fm3CarClassBand> car_classes_;
  std::vector<Fm3EventScoring> scoring_;
  std::vector<Fm3GridOrderingRule> grid_ordering_;
  std::vector<Fm3PlayerLevelDef> player_levels_;
  std::vector<Fm3DriverLevelReward> driver_rewards_;
  std::vector<Fm3CarPartDiscount> part_discounts_;
  std::vector<Fm3TuningOption> tuning_options_;
  std::vector<Fm3CarSpec> cars_;

  size_t restriction_rows_total_ = 0;
  size_t restriction_rows_decoded_ = 0;

  std::unordered_map<int64_t, size_t> event_by_id_;
  std::unordered_map<int32_t, size_t> scoring_by_id_;
  std::unordered_map<int64_t, size_t> car_by_id_;
};

// -----------------------------------------------------------------------------
// FM3 Season Play Director (6-Year Career: E -> C -> A -> R3 -> R2 -> R1)
// -----------------------------------------------------------------------------

struct Fm3ChampionshipStanding {
  int driver_index = 0;  // 0 = player, 1..N-1 = AI rivals
  std::string label;
  bool is_player = false;
  int32_t points = 0;
  int32_t wins = 0;
};

struct Fm3SeasonState {
  int year = 1;                  // 1..6
  int week = 0;                  // 0..63
  int day_of_week = 0;           // 0..6
  int current_target_class = 1;  // E(1) -> C(3) -> A(5) -> R3(7) -> R2(8) -> R1(9)
  int championships_won = 0;
  bool season_play_complete = false;

  bool active_championship = false;
  int64_t active_championship_event_id = 0;
  int active_championship_race_index = 0;
  int active_championship_total_races = 0;
  std::vector<Fm3ChampionshipStanding> standings;
  std::vector<int64_t> completed_season_events;
};

struct Fm3ChampionshipRaceOutcome {
  bool championship_finished = false;
  int race_points_awarded = 0;
  int overall_standing = 1;
  int64_t series_prize_awarded = 0;
  bool won_championship = false;
};

class Fm3SeasonPlayDirector {
 public:
  static constexpr int kTotalSeasons = 6;

  // Automatic FM3 Season Play class promotion: Year 1..6 -> E(1), C(3), A(5), R3(7), R2(8), R1(9).
  static int season_target_class(int year);
  static const char* season_class_name(int year);

  void configure(const Fm3Calendar* calendar, const Fm3CareerCatalog* catalog);
  void reset();

  const Fm3SeasonState& state() const { return state_; }
  Fm3SeasonState& mutable_state() { return state_; }

  Fm3DayType current_day_type() const;
  const Fm3ChampSeries* current_championship_series() const;

  // Generates up to `max_choices` (default 3) weekly event choices filtered by car eligibility
  // and driver level. On weekend Championship Cup days, returns the active season's ChampSeries event.
  std::vector<const Fm3EventDef*> generate_weekly_choices(const Fm3CarSpec& active_car, int driver_level,
                                                          size_t max_choices = 3) const;

  bool start_championship(int64_t event_id, int field_size = 8);
  Fm3ChampionshipRaceOutcome record_championship_race(int player_place, const std::vector<int>& field_places = {});
  void mark_event_completed(int64_t event_id);

  // Advances calendar to next scheduled race day or next week.
  bool advance_day();
  bool advance_week();
  bool rollover_season();

 private:
  const Fm3Calendar* calendar_ = nullptr;
  const Fm3CareerCatalog* catalog_ = nullptr;
  Fm3SeasonState state_{};
};

// -----------------------------------------------------------------------------
// FM3 Event List (221-Event Unlockable Grid + Gold/Silver/Bronze Trophies)
// -----------------------------------------------------------------------------

enum class Fm3Trophy : uint8_t {
  kNone = 0,
  kBronze = 1,  // 3rd place
  kSilver = 2,  // 2nd place
  kGold = 3,    // 1st place
};

const char* to_string(Fm3Trophy trophy);
Fm3Trophy trophy_for_place(int finish_place);

struct Fm3EventProgress {
  int64_t event_id = 0;
  int best_place = 0;  // 0 = uncompleted, else 1..N
  Fm3Trophy trophy = Fm3Trophy::kNone;
  int races_completed = 0;
  int total_races = 1;
};

struct Fm3CompletionSummary {
  size_t total_events = 0;
  size_t completed_events = 0;
  size_t gold_count = 0;
  size_t silver_count = 0;
  size_t bronze_count = 0;
  double completion_pct = 0.0;
  double gold_pct = 0.0;
};

class Fm3EventList {
 public:
  void bind_catalog(const Fm3CareerCatalog* catalog) { catalog_ = catalog; }

  bool is_unlocked(const Fm3EventDef& ev, int driver_level) const { return driver_level >= ev.level; }
  std::vector<const Fm3EventDef*> unlocked_events(int driver_level) const;
  std::vector<const Fm3EventDef*> eligible_events(const Fm3CarSpec& car, int driver_level) const;

  Fm3Trophy record_event_result(int64_t event_id, int finish_place, int races_completed = 1, int total_races = 1);
  Fm3Trophy trophy_for(int64_t event_id) const;
  int best_place_for(int64_t event_id) const;
  const Fm3EventProgress* progress_for(int64_t event_id) const;
  const std::unordered_map<int64_t, Fm3EventProgress>& all_progress() const { return progress_; }
  void set_progress(const Fm3EventProgress& prog);
  void clear() { progress_.clear(); }

  Fm3CompletionSummary completion_summary() const;

 private:
  const Fm3CareerCatalog* catalog_ = nullptr;
  std::unordered_map<int64_t, Fm3EventProgress> progress_;
};

}  // namespace shift::games::fm3
