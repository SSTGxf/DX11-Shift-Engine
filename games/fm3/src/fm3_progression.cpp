#include "games/fm3/fm3_progression.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace shift::games::fm3 {
namespace {

constexpr std::array<int64_t, 6> kDefaultAffinityXpThresholds{0, 1500, 5000, 15000, 30000, 45000};
constexpr std::array<int, 6> kDefaultDiscountPercent{0, 10, 20, 30, 50, 100};

int compute_affinity_tier(int64_t xp, const Fm3CareerCatalog& catalog, int64_t make_id) {
  int best_level = 0;
  bool used_catalog = false;
  for (const auto& row : catalog.part_discounts()) {
    if (row.make_id != 0 && row.make_id != make_id) continue;
    if (row.required_xp > 0 || row.level == 0) {
      used_catalog = true;
      if (xp >= row.required_xp && row.level > best_level) {
        best_level = std::clamp<int>(row.level, 0, Fm3ProgressionSystem::kMaxCarLevel);
      }
    }
  }
  if (used_catalog && (best_level > 0 || xp == 0)) {
    return best_level;
  }
  for (int lvl = 5; lvl >= 1; --lvl) {
    if (xp >= kDefaultAffinityXpThresholds[size_t(lvl)]) return lvl;
  }
  return 0;
}

int lookup_discount_for_tier(int tier, int64_t make_id, const Fm3CareerCatalog& catalog) {
  const int clamped = std::clamp(tier, 0, Fm3ProgressionSystem::kMaxCarLevel);
  // First check exact make_id match in Rewards_CarPartDiscounts.
  int best_make_disc = -1;
  int best_make_lvl = -1;
  int best_global_disc = -1;
  int best_global_lvl = -1;
  for (const auto& row : catalog.part_discounts()) {
    if (row.level > clamped) continue;
    if (row.make_id != 0 && row.make_id == make_id) {
      if (row.level >= best_make_lvl) {
        best_make_lvl = row.level;
        best_make_disc = row.discount_percent;
      }
    } else if (row.make_id == 0) {
      if (row.level >= best_global_lvl) {
        best_global_lvl = row.level;
        best_global_disc = row.discount_percent;
      }
    }
  }
  if (best_make_disc >= 0) return std::clamp(best_make_disc, 0, 100);
  if (best_global_disc >= 0) return std::clamp(best_global_disc, 0, 100);
  return kDefaultDiscountPercent[size_t(clamped)];
}

}  // namespace

int Fm3DifficultyConfig::difficulty_bonus_percent() const {
  int bonus = 0;
  if (!autobrake) bonus += 15;
  if (!abs) bonus += 10;
  if (!stm) bonus += 10;
  if (!tcs) bonus += 15;

  if (steering == Fm3SteeringAssist::kNormal) bonus += 10;

  if (shifting == Fm3ShiftingMode::kManual) {
    bonus += 5;
  } else if (shifting == Fm3ShiftingMode::kManualWithClutch) {
    bonus += 10;
  }

  if (suggested_line == Fm3SuggestedLine::kBrakingOnly) {
    bonus += 5;
  } else if (suggested_line == Fm3SuggestedLine::kOff) {
    bonus += 10;
  }

  if (damage == Fm3DamageMode::kLimited) {
    bonus += 5;
  } else if (damage == Fm3DamageMode::kSimulation) {
    bonus += 15;
  }

  if (ai_difficulty == Fm3AiDifficulty::kMedium) {
    bonus += 10;
  } else if (ai_difficulty == Fm3AiDifficulty::kHard) {
    bonus += 20;
  }

  return bonus;
}

drive::VehicleAssists Fm3DifficultyConfig::to_vehicle_assists() const {
  drive::VehicleAssists a;
  a.braking = autobrake ? 0 : (abs ? 1 : 2);
  a.steering = (steering == Fm3SteeringAssist::kAssisted) ? 0 : 1;
  a.traction_control = tcs;
  a.stability_control = stm;
  a.shifting = static_cast<int>(shifting);
  return a;
}

Fm3RacePayoutBreakdown compute_fm3_race_payout(const Fm3RacePayoutInput& input) {
  Fm3RacePayoutBreakdown out;
  const double share = std::max(0.0, input.scoring_share);
  const double scalar = (input.winnings_scalar > 0.0) ? input.winnings_scalar : 1.0;
  const double raw_base = static_cast<double>(std::max<int64_t>(0, input.event_cash_prize)) * share * scalar;
  out.base_cr = std::max<int64_t>(0, static_cast<int64_t>(std::llround(raw_base)));

  out.difficulty_bonus_pct = input.difficulty.difficulty_bonus_percent();
  out.difficulty_bonus_cr =
      static_cast<int64_t>(std::llround(static_cast<double>(out.base_cr) * (double(out.difficulty_bonus_pct) / 100.0)));

  const int clamped_car_lvl = std::clamp(input.car_level, 1, Fm3ProgressionSystem::kMaxCarLevel);
  out.car_level_bonus_pct = (clamped_car_lvl - 1) * 5;  // L1=0%, L2=5%, L3=10%, L4=15%, L5=20%
  out.car_level_bonus_cr =
      static_cast<int64_t>(std::llround(static_cast<double>(out.base_cr) * (double(out.car_level_bonus_pct) / 100.0)));

  out.clean_lap_bonus_pct = input.clean_lap ? 10 : 0;
  out.clean_lap_bonus_cr =
      static_cast<int64_t>(std::llround(static_cast<double>(out.base_cr) * (double(out.clean_lap_bonus_pct) / 100.0)));

  out.series_prize_cr = std::max<int64_t>(0, input.championship_series_prize);
  out.total_cr = out.base_cr + out.difficulty_bonus_cr + out.car_level_bonus_cr + out.clean_lap_bonus_cr +
                 out.series_prize_cr;

  // In FM3, Driver XP and Car XP accumulate from base race winnings.
  out.driver_xp_earned = out.base_cr;
  out.car_xp_earned = out.base_cr;
  return out;
}

int Fm3ProgressionSystem::compute_driver_level(int64_t xp, const Fm3CareerCatalog& catalog) {
  const int64_t clamped_xp = std::max<int64_t>(0, xp);
  int level = 1;
  for (const auto& def : catalog.player_levels()) {
    if (clamped_xp >= def.min_xp && def.level > level) {
      level = def.level;
    }
  }
  return std::clamp(level, 1, kMaxDriverLevel);
}

int Fm3ProgressionSystem::compute_car_level(int64_t car_xp, const Fm3CareerCatalog& catalog) {
  const int tier = compute_affinity_tier(std::max<int64_t>(0, car_xp), catalog, 0);
  return std::clamp(std::max(1, tier), 1, kMaxCarLevel);
}

int Fm3ProgressionSystem::part_discount_percent(int64_t make_id, int64_t car_id,
                                                const Fm3CareerCatalog& catalog) const {
  int tier = 0;
  if (auto it = affinities_.find(make_id); it != affinities_.end()) {
    tier = std::max(tier, it->second.level);
  }
  if (car_id > 0) {
    if (auto cit = cars_.find(car_id); cit != cars_.end()) {
      // A car with earned XP or explicit imported Car Level >= 2 contributes its level tier directly.
      if (cit->second.level >= 2 || cit->second.xp >= kDefaultAffinityXpThresholds[1]) {
        tier = std::max(tier, cit->second.level);
      }
    }
  }
  return lookup_discount_for_tier(tier, make_id, catalog);
}

std::vector<Fm3PrizeCarAward> Fm3ProgressionSystem::add_driver_xp(int64_t xp_delta, const Fm3CareerCatalog& catalog) {
  std::vector<Fm3PrizeCarAward> awards;
  if (xp_delta > 0) {
    driver_xp_ = std::min<int64_t>(kMaxDriverXp, driver_xp_ + xp_delta);
  }
  driver_level_ = compute_driver_level(driver_xp_, catalog);

  if (driver_level_ <= last_rewarded_level_) return awards;

  for (int lvl = last_rewarded_level_ + 1; lvl <= driver_level_; ++lvl) {
    const Fm3DriverLevelReward* exact_match = nullptr;
    const Fm3DriverLevelReward* wildcard_match = nullptr;
    for (const auto& r : catalog.driver_level_rewards()) {
      if (r.driver_level != lvl) continue;
      if (initial_car_id_ > 0 && r.initial_car_id == initial_car_id_) {
        exact_match = &r;
        break;
      }
      if (r.initial_car_id == 0 && !wildcard_match) {
        wildcard_match = &r;
      } else if (!wildcard_match) {
        wildcard_match = &r;
      }
    }
    const Fm3DriverLevelReward* chosen = exact_match ? exact_match : wildcard_match;
    if (chosen) {
      Fm3PrizeCarAward aw;
      aw.driver_level = lvl;
      aw.car_id = chosen->reward_car_id;
      aw.bonus_credits = chosen->bonus_credits;
      if (aw.bonus_credits > 0) {
        credits_ += aw.bonus_credits;
        total_winnings_ += aw.bonus_credits;
      }
      if (aw.car_id > 0) {
        awarded_prize_cars_.push_back(aw.car_id);
      }
      awards.push_back(aw);
    }
  }
  last_rewarded_level_ = driver_level_;
  return awards;
}

int Fm3ProgressionSystem::add_car_xp(int64_t car_id, int64_t make_id, int64_t xp_delta,
                                     const Fm3CareerCatalog& catalog) {
  auto& cp = cars_[car_id];
  cp.car_id = car_id;
  if (make_id > 0) cp.make_id = make_id;
  if (xp_delta > 0) cp.xp += xp_delta;
  const int car_tier = compute_affinity_tier(cp.xp, catalog, cp.make_id);
  cp.level = std::clamp(std::max(1, car_tier), 1, kMaxCarLevel);

  if (cp.make_id > 0) {
    auto& aff = affinities_[cp.make_id];
    aff.make_id = cp.make_id;
    if (xp_delta > 0) aff.xp += xp_delta;
    const int aff_tier = compute_affinity_tier(aff.xp, catalog, cp.make_id);
    aff.level = std::clamp(std::max({aff.level, aff_tier, car_tier}), 0, kMaxCarLevel);
  }
  return cp.level;
}

Fm3RaceAwardResult Fm3ProgressionSystem::apply_race_completion(const Fm3RacePayoutInput& input, int64_t car_id,
                                                               int64_t make_id, const Fm3CareerCatalog& catalog) {
  Fm3RaceAwardResult res;
  res.old_driver_level = driver_level_;
  const auto* existing_car = car_progress(car_id);
  res.old_car_level = existing_car ? existing_car->level : 1;
  res.old_discount_pct = part_discount_percent(make_id, car_id, catalog);

  Fm3RacePayoutInput effective = input;
  if (effective.car_level <= 0) effective.car_level = res.old_car_level;
  res.payout = compute_fm3_race_payout(effective);

  credits_ += res.payout.total_cr;
  total_winnings_ += res.payout.total_cr;

  res.prize_cars = add_driver_xp(res.payout.driver_xp_earned, catalog);
  res.new_driver_level = driver_level_;

  res.new_car_level = add_car_xp(car_id, make_id, res.payout.car_xp_earned, catalog);
  res.new_discount_pct = part_discount_percent(make_id, car_id, catalog);
  return res;
}

const Fm3CarProgress* Fm3ProgressionSystem::car_progress(int64_t car_id) const {
  auto it = cars_.find(car_id);
  return (it == cars_.end()) ? nullptr : &it->second;
}

const Fm3ManufacturerAffinity* Fm3ProgressionSystem::manufacturer_affinity(int64_t make_id) const {
  auto it = affinities_.find(make_id);
  return (it == affinities_.end()) ? nullptr : &it->second;
}

void Fm3ProgressionSystem::set_car_progress(const Fm3CarProgress& cp) {
  cars_[cp.car_id] = cp;
}

void Fm3ProgressionSystem::set_manufacturer_affinity(const Fm3ManufacturerAffinity& aff) {
  affinities_[aff.make_id] = aff;
}

}  // namespace shift::games::fm3
