// Forza Motorsport 3 Progression System: Driver Level (1..50), Milestone Prize Cars
// (`Rewards_DriverLevelv3`), Car Level (1..5), Manufacturer Affinity Discounts
// (`Rewards_CarPartDiscounts`), Difficulty/Assist Bonus %, and Exact Race Payouts (FM3-27).
#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

#include "drive/vehicle.h"
#include "games/fm3/fm3_calendar.h"

namespace shift::games::fm3 {

enum class Fm3SteeringAssist : uint8_t {
  kAssisted = 0,  // 0%
  kNormal = 1,    // +10%
};

enum class Fm3ShiftingMode : uint8_t {
  kAutomatic = 0,        // 0%
  kManual = 1,           // +5%
  kManualWithClutch = 2, // +10%
};

enum class Fm3SuggestedLine : uint8_t {
  kFull = 0,         // 0%
  kBrakingOnly = 1,  // +5%
  kOff = 2,          // +10%
};

enum class Fm3DamageMode : uint8_t {
  kCosmetic = 0,    // 0%
  kLimited = 1,     // +5%
  kSimulation = 2,  // +15% (damage + fuel + tyre wear)
};

enum class Fm3AiDifficulty : uint8_t {
  kEasy = 0,    // 0%
  kMedium = 1,  // +10%
  kHard = 2,    // +20%
};

// Complete FM3 driving assist & difficulty settings matching FM3 bonus percentages.
struct Fm3DifficultyConfig {
  bool autobrake = false;                             // Off: +15%, On: 0%
  bool abs = true;                                    // Off: +10%, On: 0%
  bool stm = true;                                    // Off: +10%, On: 0%
  bool tcs = true;                                    // Off: +15%, On: 0%
  Fm3SteeringAssist steering = Fm3SteeringAssist::kNormal;
  Fm3ShiftingMode shifting = Fm3ShiftingMode::kAutomatic;
  Fm3SuggestedLine suggested_line = Fm3SuggestedLine::kBrakingOnly;
  Fm3DamageMode damage = Fm3DamageMode::kCosmetic;
  Fm3AiDifficulty ai_difficulty = Fm3AiDifficulty::kMedium;

  // Returns total FM3 difficulty bonus percentage (0..115%).
  int difficulty_bonus_percent() const;

  // Converts to shift_drive runtime VehicleAssists.
  drive::VehicleAssists to_vehicle_assists() const;

  bool operator==(const Fm3DifficultyConfig&) const = default;
};

struct Fm3RacePayoutInput {
  int64_t event_cash_prize = 0;
  double scoring_share = 1.0;        // from EventScoring by finish place
  double winnings_scalar = 1.0;      // from Races.WinningsScalar
  Fm3DifficultyConfig difficulty{};
  int car_level = 1;                 // 1..5
  bool clean_lap = false;            // true if player recorded at least one clean lap
  int64_t championship_series_prize = 0;
  int finish_place = 1;
};

struct Fm3RacePayoutBreakdown {
  int64_t base_cr = 0;
  int difficulty_bonus_pct = 0;
  int64_t difficulty_bonus_cr = 0;
  int car_level_bonus_pct = 0;
  int64_t car_level_bonus_cr = 0;
  int clean_lap_bonus_pct = 0;
  int64_t clean_lap_bonus_cr = 0;
  int64_t series_prize_cr = 0;
  int64_t total_cr = 0;
  int64_t driver_xp_earned = 0;
  int64_t car_xp_earned = 0;
};

// Pure FM3 race payout formula.
Fm3RacePayoutBreakdown compute_fm3_race_payout(const Fm3RacePayoutInput& input);

struct Fm3CarProgress {
  int64_t car_id = 0;
  int64_t make_id = 0;
  int64_t xp = 0;
  int level = 1;  // 1..5
};

struct Fm3ManufacturerAffinity {
  int64_t make_id = 0;
  int64_t xp = 0;
  int level = 0;  // 0..5 (tracks progressive brand upgrade discount tier)
};

struct Fm3PrizeCarAward {
  int driver_level = 0;
  int64_t car_id = 0;
  int64_t bonus_credits = 0;
};

struct Fm3RaceAwardResult {
  Fm3RacePayoutBreakdown payout;
  int old_driver_level = 1;
  int new_driver_level = 1;
  int old_car_level = 1;
  int new_car_level = 1;
  int old_discount_pct = 0;
  int new_discount_pct = 0;
  std::vector<Fm3PrizeCarAward> prize_cars;
};

class Fm3ProgressionSystem {
 public:
  static constexpr int kMaxDriverLevel = 50;
  static constexpr int64_t kMaxDriverXp = 2030000;
  static constexpr int kMaxCarLevel = 5;

  // Resolves Driver Level (1..50) from cumulative XP against PlayerLevelDef.
  static int compute_driver_level(int64_t xp, const Fm3CareerCatalog& catalog);

  // Resolves Car Level (1..5) from per-car XP.
  static int compute_car_level(int64_t car_xp, const Fm3CareerCatalog& catalog);

  // Queries Rewards_CarPartDiscounts for progressive Manufacturer Upgrade Discounts:
  // 0% -> 10% -> 20% -> 30% -> 50% -> 100% at Car Level 5 / brand-unlock match.
  int part_discount_percent(int64_t make_id, int64_t car_id, const Fm3CareerCatalog& catalog) const;

  // Applies a completed race's payout, Driver XP/level-ups, milestone prize cars,
  // Car Level (1..5) XP, and Manufacturer Affinity progression.
  Fm3RaceAwardResult apply_race_completion(const Fm3RacePayoutInput& input, int64_t car_id, int64_t make_id,
                                           const Fm3CareerCatalog& catalog);

  // Adds Driver XP directly (e.g. bonus / test) and awards any newly crossed milestone prize cars.
  std::vector<Fm3PrizeCarAward> add_driver_xp(int64_t xp_delta, const Fm3CareerCatalog& catalog);

  // Adds Car XP directly and updates both Car Level (1..5) and Manufacturer Affinity for make_id.
  int add_car_xp(int64_t car_id, int64_t make_id, int64_t xp_delta, const Fm3CareerCatalog& catalog);

  // Accessors & persistence mutators.
  int64_t credits() const { return credits_; }
  void set_credits(int64_t c) { credits_ = c; }
  int64_t& mutable_credits() { return credits_; }

  int64_t total_winnings() const { return total_winnings_; }
  void set_total_winnings(int64_t w) { total_winnings_ = w; }

  int64_t driver_xp() const { return driver_xp_; }
  void set_driver_xp(int64_t xp) { driver_xp_ = xp; }

  int driver_level() const { return driver_level_; }
  void set_driver_level(int lvl) { driver_level_ = lvl; }

  int last_rewarded_level() const { return last_rewarded_level_; }
  void set_last_rewarded_level(int lvl) { last_rewarded_level_ = lvl; }

  int64_t initial_car_id() const { return initial_car_id_; }
  void set_initial_car_id(int64_t id) { initial_car_id_ = id; }

  const Fm3DifficultyConfig& difficulty() const { return difficulty_; }
  Fm3DifficultyConfig& mutable_difficulty() { return difficulty_; }

  const Fm3CarProgress* car_progress(int64_t car_id) const;
  const Fm3ManufacturerAffinity* manufacturer_affinity(int64_t make_id) const;
  const std::unordered_map<int64_t, Fm3CarProgress>& all_car_progress() const { return cars_; }
  const std::unordered_map<int64_t, Fm3ManufacturerAffinity>& all_affinities() const { return affinities_; }
  const std::vector<int64_t>& awarded_prize_cars() const { return awarded_prize_cars_; }

  void set_car_progress(const Fm3CarProgress& cp);
  void set_manufacturer_affinity(const Fm3ManufacturerAffinity& aff);
  void set_awarded_prize_cars(std::vector<int64_t> cars) { awarded_prize_cars_ = std::move(cars); }

 private:
  int64_t credits_ = 0;
  int64_t total_winnings_ = 0;
  int64_t driver_xp_ = 0;
  int driver_level_ = 1;
  int last_rewarded_level_ = 1;
  int64_t initial_car_id_ = 0;
  Fm3DifficultyConfig difficulty_{};

  std::unordered_map<int64_t, Fm3CarProgress> cars_;
  std::unordered_map<int64_t, Fm3ManufacturerAffinity> affinities_;
  std::vector<int64_t> awarded_prize_cars_;
};

}  // namespace shift::games::fm3
