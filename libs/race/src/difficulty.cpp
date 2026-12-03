#include "race/difficulty.h"

#include <algorithm>
#include <cmath>

#include "drive/ai_driver.h"

namespace race {

DriverSetup assign_driver(int event_skill, int event_temperament, int event_rubberband, int skill_modifier,
                          int aggro_modifier, int rubberband_modifier, const EventData& rows) {
  DriverSetup s;
  s.skill = std::clamp(event_skill + skill_modifier, 1, 80);
  s.temperament = std::clamp(event_temperament + aggro_modifier, 1, 10);
  if (event_rubberband >= 1) {
    s.rubberband_id = (event_rubberband <= 10) ? (event_rubberband + rubberband_modifier) : event_rubberband;
  } else if (const SkillRow* r = rows.skill(s.skill)) {
    s.rubberband_id = r->rubberband_id;
  } else {
    s.rubberband_id = 0;
  }
  return s;
}

DriverSetup assign_driver_for_mode(int event_skill, int event_temperament, int event_rubberband, int skill_modifier,
                                   int aggro_modifier, int rubberband_modifier, Difficulty base_difficulty,
                                   AiMode ai_mode, const EventData& rows) {
  DriverSetup s = assign_driver(event_skill, event_temperament, event_rubberband, skill_modifier, aggro_modifier,
                                rubberband_modifier, rows);
  if (is_pinyon_hard(base_difficulty, ai_mode)) {
    // Pinyon Shift HARD (+1 tier): max aggression (AITemperaments row 1),
    // and at Pro / HardPlus base tier forces strongest AISkills row 1.
    s.temperament = 1;
    if (base_difficulty == Difficulty::kPro || base_difficulty == Difficulty::kHardPlus) s.skill = 1;
    s.rubberband_id = 0;
  }
  return s;
}

RaceBoostTunables RaceBoostTunables::from(const std::map<std::string, double>& registry) {
  RaceBoostTunables t;
  auto g = [&](const char* id, double& v) {
    const auto it = registry.find(std::string("AI/Racing/RaceBehavior/") + id);
    if (it != registry.end()) v = it->second;
  };
  g("RaceStartBoost/TorqueScaleBoostForFirstCar", t.start_torque_first);
  g("RaceStartBoost/TorqueScaleBoostForLastCar", t.start_torque_last);
  g("RaceStartBoost/KeepFullBoostDistanceFirst", t.keep_full_first);
  g("RaceStartBoost/KeepFullBoostDistanceLast", t.keep_full_last);
  g("RaceStartBoost/DecayBoostOverThisManyMeters", t.decay);
  g("RaceStartBoost/MaxSkillBoostFactor", t.max_skill);
  g("RaceStartBoost/GapPerCar", t.gap_per_car);
  g("RaceStartBoost/MinSpeedBoostBehindPlayer", t.min_speed_behind_player);
  g("RaceStartBoost/TorqueScaleBoostBehindPlayer", t.torque_behind_player);
  g("RaceStartBoost/TorqueScaleBoostMinimum", t.torque_minimum);
  g("NemesisBoost/SkillBoostFactor", t.nemesis_skill);
  g("NemesisBoost/TorqueBoost", t.nemesis_torque);
  g("NemesisBoost/PlayerCatchupTorqueBoost", t.catchup_torque);
  g("NemesisBoost/PlayerCatchupMinDist", t.catchup_min);
  g("NemesisBoost/PlayerCatchupMaxDist", t.catchup_max);
  g("NemesisBoost/PlayerCatchupEndDist", t.catchup_end);
  return t;
}

namespace {
// The title's ramp: a at x <= x0, b at x >= x1, linear between.
double ramp_between(double x, double x0, double x1, double a, double b) {
  if (x1 == x0) return x >= x1 ? b : a;
  const double u = std::clamp((x - x0) / (x1 - x0), 0.0, 1.0);
  return a + u * (b - a);
}
}  // namespace

RaceBoost race_boost(const RaceBoostTunables& t, double progress, double player_progress, double speed, int others,
                     int others_ahead, double to_finish, bool nemesis, bool one_on_one_catchup,
                     double nemesis_ramp_s) {
  RaceBoost r;
  // The start boost's level, set while the car is within the first car's
  // full-boost distance plus the decay.
  double level = 0, keep = t.keep_full_first;
  if (progress < t.keep_full_first + t.decay) {
    const double place = others > 0 ? double(others_ahead) / double(others) : 0.0;
    keep = ramp_between(place, 0.0, 1.0, t.keep_full_first, t.keep_full_last);
    const double ahead_of_player = progress - player_progress;
    const double allowed = others > 0 ? double(others - others_ahead) * t.gap_per_car : t.gap_per_car;
    if (ahead_of_player >= 0 || speed <= t.min_speed_behind_player) {
      level = ahead_of_player >= allowed ? t.torque_minimum
                                         : ramp_between(place, 0.0, 1.0, t.start_torque_first, t.start_torque_last);
    } else {
      level = t.torque_behind_player;
    }
  }
  if (level > 0) {
    r.torque = level * ramp_between(progress, keep, keep + t.decay, 1.0, 0.0);
    r.skill = ramp_between(progress, keep, keep + t.decay, t.max_skill, 1.0);
    r.kind = progress > keep ? "start_decay" : "start_full";
    return r;
  }
  if (!nemesis) return r;
  const double ramp = std::clamp(nemesis_ramp_s / 1.5, 0.0, 1.0);
  if (others_ahead > 0) {
    r.torque = t.nemesis_torque * ramp;
    r.skill = 1.0 + (t.nemesis_skill - 1.0) * ramp;
    r.kind = "nemesis";
    return r;
  }
  if (one_on_one_catchup && others == 0 && to_finish > t.catchup_end) {
    const double behind = player_progress - progress;
    if (behind > t.catchup_min) {
      r.torque = ramp_between(behind, std::min(t.catchup_min, t.catchup_max), std::max(t.catchup_min, t.catchup_max),
                              0.0, t.catchup_torque) *
                 ramp;
      r.kind = "nemesis";
    }
  }
  return r;
}

int lookup_skill_adjustment(int time_ratio_pct, const std::vector<std::pair<int, int>>& table) {
  static const std::pair<int, int> kBuiltIn[] = {
      {90, -9}, {91, -9}, {92, -9}, {93, -9}, {94, -7}, {95, -3}, {96, -2}, {97, -1}, {98, -1}, {99, 1}, {100, 2},
      {101, 4}, {102, 6}, {103, 8}, {104, 10}, {105, 11}, {106, 12}, {107, 13}, {108, 14}, {109, 15}, {110, 15}};
  const int r = std::clamp(time_ratio_pct, 90, 110);
  if (!table.empty()) {
    int best = table.front().second;
    int best_dist = std::abs(table.front().first - r);
    for (const auto& [ratio, adj] : table) {
      const int dist = std::abs(ratio - r);
      if (dist < best_dist) best_dist = dist, best = adj;
    }
    return best;
  }
  for (const auto& [ratio, adj] : kBuiltIn)
    if (ratio == r) return adj;
  return 0;
}

int update_dynamic_ai_skill(int current_skill, double player_time, double ref_ai_time, int num_races_completed,
                            AiMode mode, const std::vector<std::pair<int, int>>& table,
                            const DynamicDifficultyConfig& cfg) {
  const int clamped = std::clamp(current_skill, 1, std::max(1, cfg.easy_upper_bound));
  if (mode != AiMode::kStock || !(player_time > 0.0) || !(ref_ai_time > 0.0)) return clamped;
  const int ratio = std::clamp(int(std::lround(100.0 * player_time / ref_ai_time)), 90, 110);
  const int adj = lookup_skill_adjustment(ratio, table);
  const int div = std::clamp(num_races_completed, 1, std::max(1, cfg.max_num_races));
  const int delta = int(std::lround(double(adj) / double(div)));
  return std::clamp(clamped + delta, 1, std::max(1, cfg.easy_upper_bound));
}

Difficulty difficulty_from_dynamic_skill(int ai_skill, const DynamicDifficultyConfig& cfg) {
  if (ai_skill <= cfg.pro_upper_bound) return Difficulty::kPro;
  if (ai_skill <= cfg.hard_upper_bound) return Difficulty::kHard;
  if (ai_skill <= cfg.medium_upper_bound) return Difficulty::kMed;
  return Difficulty::kEasy;
}

double torque_cut(const RubberbandRow& row, double gap) {
  const double span = row.max_torque_cut - row.start_torque_cut;
  const double r = span > 0 ? std::clamp((gap - row.start_torque_cut) / span, 0.0, 1.0) : (gap >= row.start_torque_cut ? 1.0 : 0.0);
  return 1 - r * row.torque_cut_factor;
}

double DriverAi::uniform() {
  // splitmix64
  uint64_t z = (rng_ += 0x9E3779B97F4A7C15ull);
  z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
  z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
  z ^= z >> 31;
  return double(z >> 11) * (1.0 / 9007199254740992.0);
}

void DriverAi::roll() {
  base_braking_ = skill_.braking_min + uniform() * (skill_.braking_max - skill_.braking_min);
  base_cornering_ = skill_.cornering_min + uniform() * (skill_.cornering_max - skill_.cornering_min);
  ++rolls_;
}

void DriverAi::init(const SkillRow& skill, const RubberbandRow* row, uint64_t seed, bool enabled) {
  skill_ = skill;
  has_row_ = row != nullptr;
  row_ = row ? *row : RubberbandRow{};
  enabled_ = enabled;
  tuning_ = RubberbandTuning{};
  tuning_.enabled = enabled;
  rng_ = seed;
  rolls_ = 0;
  roll();
  braking_ = base_braking_, cornering_ = base_cornering_;
  torque_ = skill_.nominal_torque_scale;
  state_ = State::kNormal, mode_ = 0, catch_up_ = false, max_ = false;
  amount_ = 0, mistake_left_ = 0, have_last_ = false;
  pending_places_ = 0, places_hold_s_ = 0.0, have_pending_places_ = false;
}

void DriverAi::set_rubberband_tuning(const RubberbandTuning& t) {
  tuning_.enabled = t.enabled;
  tuning_.strength = std::clamp(t.strength, 0.0f, 1.5f);
  tuning_.catchup_scale = std::clamp(t.catchup_scale, 0.0f, 1.5f);
  tuning_.slowdown_scale = std::clamp(t.slowdown_scale, 0.0f, 1.5f);
  enabled_ = tuning_.enabled;
  if (!enabled_ || tuning_.strength <= 0.001f) {
    state_ = State::kNormal;
    mode_ = 0;
    catch_up_ = false;
    max_ = false;
    amount_ = 0.0;
    mistake_left_ = 0.0;
    braking_ = base_braking_;
    cornering_ = base_cornering_;
    torque_ = skill_.nominal_torque_scale;
  }
}

void DriverAi::draw_mode() {
  // SPEC-RACE-AI, The draw: the rows in Id order, a running total of their
  // RelativeFrequency, the first row whose total reaches u (u uniform in
  // [0, 1), not normalised); the last row if none. An id with no row: the
  // three built-in choices.
  static const RubberbandModeChoice kBuiltIn[] = {{2, 0.67, 0.45}, {1, 0.29, 0.35}, {3, 0.04, 1.0}};
  const RubberbandModeChoice* rows = row_.modes.empty() ? kBuiltIn : row_.modes.data();
  const size_t n = row_.modes.empty() ? 3 : row_.modes.size();
  const double u = uniform();
  double total = 0;
  size_t pick = n - 1;
  for (size_t i = 0; i < n; ++i) {
    total += rows[i].frequency;
    if (total >= u) {
      pick = i;
      break;
    }
  }
  mode_ = rows[pick].mode;
  amount_ = rows[pick].amount;
  mistake_left_ = 0.5 + 1.5 * uniform();  // SPEC-RACE-AI: randomized 0.5 to 2.0 s
}

void DriverAi::update(double gap, int places_behind, double dt, bool allow_mistakes) {
  State next = State::kNormal;
  double torque = 1;
  const bool rb_active = enabled_ && tuning_.enabled && tuning_.strength > 0.001f;
  const double catch_mul = rb_active ? double(tuning_.strength) * double(tuning_.catchup_scale) : 0.0;
  const double slow_mul = rb_active ? double(tuning_.strength) * double(tuning_.slowdown_scale) : 0.0;
  const bool allow_catch = catch_mul > 0.001;
  const bool allow_slow = slow_mul > 0.001;
  if (rb_active) {
    const double behind = -gap;
    const double per = row_.catch_up_gap_per_position * std::max(0, places_behind);
    // Behind the player: catch-up (with its hysteresis) over the far-behind
    // maxima; ahead: rubber-band mode (retail requires own_place <= player_place).
    if (allow_catch && has_row_ && gap < 0) {
      if (!catch_up_ && behind > row_.start_catch_up + per) catch_up_ = true;
      else if (catch_up_ && behind < row_.stop_catch_up + per) catch_up_ = false;
    } else {
      catch_up_ = false;
    }
    max_ = allow_catch && (behind > skill_.dist_behind_for_max);
    if (catch_up_) next = State::kCatchUp;
    else if (max_) next = State::kMaxPerformance;
    else if (allow_slow && gap >= 0 && places_behind <= 0 && gap >= row_.start_rubberbanding) {
      next = State::kRubberband;
      if (gap > row_.start_torque_cut) {
        const double base_cut = torque_cut(row_, gap);
        torque = (std::fabs(slow_mul - 1.0) < 1e-6)
                     ? base_cut
                     : std::clamp(1.0 - (1.0 - base_cut) * slow_mul, 0.15, 1.0);
      }
    }
    // SoloLapping_FarBehindTorqueBoost: apply torque boost when an AI opponent
    // falls far behind the player in solo races (respecting the Rubber-Banding toggle).
    if (allow_catch && (max_ || catch_up_) && skill_.far_behind_torque_boost > 1.0) {
      const double boost = (std::fabs(catch_mul - 1.0) < 1e-6)
                               ? skill_.far_behind_torque_boost
                               : (1.0 + (skill_.far_behind_torque_boost - 1.0) * catch_mul);
      torque *= boost;
    }
  } else {
    catch_up_ = false;
    max_ = false;
  }
  // Require places_behind changes to persist for >= 0.25 s before re-rolling
  // rubberband modes so 120 Hz side-by-side place flickers do not thrash modes.
  bool places_changed = false;
  if (have_last_) {
    if (places_behind != last_places_) {
      if (!have_pending_places_ || pending_places_ != places_behind) {
        pending_places_ = places_behind;
        places_hold_s_ = dt;
        have_pending_places_ = true;
      } else {
        places_hold_s_ += dt;
      }
      if (places_hold_s_ >= 0.25) {
        places_changed = true;
        last_places_ = places_behind;
        have_pending_places_ = false;
        places_hold_s_ = 0.0;
      }
    } else {
      have_pending_places_ = false;
      places_hold_s_ = 0.0;
    }
  } else {
    last_places_ = places_behind;
  }
  const auto crossed = [&](double at) { return (last_gap_ < at) != (gap < at); };
  const bool threshold = have_last_ && (crossed(row_.start_rubberbanding) || crossed(row_.start_torque_cut) ||
                                        crossed(0) || places_changed);
  if (next != state_) {
    roll();  // a threshold crossed: roll again
    state_ = next;
    if (state_ == State::kRubberband) draw_mode();
    else mode_ = 0, amount_ = 0;
  } else if (state_ == State::kRubberband && threshold) {
    draw_mode();
  }
  last_gap_ = gap, have_last_ = true;
  braking_ = base_braking_, cornering_ = base_cornering_;
  if (max_ && allow_catch) {
    if (std::fabs(catch_mul - 1.0) < 1e-6) {
      braking_ = skill_.braking_max;
      cornering_ = skill_.cornering_max;
    } else {
      braking_ = std::clamp(base_braking_ + (skill_.braking_max - base_braking_) * catch_mul, 0.25, 1.25);
      cornering_ = std::clamp(base_cornering_ + (skill_.cornering_max - base_cornering_) * catch_mul, 0.25, 1.50);
    }
  }
  if (state_ == State::kCatchUp && allow_catch) {
    if (std::fabs(catch_mul - 1.0) < 1e-6) {
      braking_ += (1.0 - braking_) * row_.catch_up_factor;
      cornering_ += (1.25 - cornering_) * row_.catch_up_factor;
    } else {
      const double eff = std::clamp(row_.catch_up_factor * catch_mul, 0.0, 1.5);
      braking_ = std::clamp(braking_ + (1.0 - braking_) * eff, 0.25, 1.25);
      cornering_ = std::clamp(cornering_ + (1.25 - cornering_) * eff, 0.25, 1.50);
    }
  }
  if (state_ == State::kRubberband && allow_slow) {
    mistake_left_ -= dt;
    if (std::fabs(slow_mul - 1.0) < 1e-6) {
      if (gap > row_.start_torque_cut) {
        // Mode 8, the torque cut: braking and cornering at the row's minima.
        braking_ = skill_.braking_min, cornering_ = skill_.cornering_min;
      } else {
        // The mode table: under- modes take Amount off the row's minimum
        // (floor 0.25), over- modes put the scalar at 1 + Amount for the
        // mistake's hold (suppressed when !allow_mistakes, matching retail car +0x491).
        switch (mode_) {
          case 1: braking_ = std::max(skill_.braking_min - amount_, 0.25); break;
          case 2: cornering_ = std::max(skill_.cornering_min - amount_, 0.25); break;
          case 3:
            if (allow_mistakes && mistake_left_ > 0) braking_ = 1 + amount_;
            break;
          case 4:
            if (allow_mistakes && mistake_left_ > 0) cornering_ = 1 + amount_;
            break;
          default: break;
        }
      }
    } else {
      const double blend = std::min(slow_mul, 1.0);
      if (gap > row_.start_torque_cut) {
        braking_ = std::max(0.25, base_braking_ - (base_braking_ - skill_.braking_min) * slow_mul);
        cornering_ = std::max(0.25, base_cornering_ - (base_cornering_ - skill_.cornering_min) * slow_mul);
      } else {
        switch (mode_) {
          case 1: {
            const double target = std::max(skill_.braking_min - amount_ * slow_mul, 0.25);
            braking_ = std::max(0.25, base_braking_ + (target - base_braking_) * blend);
            break;
          }
          case 2: {
            const double target = std::max(skill_.cornering_min - amount_ * slow_mul, 0.25);
            cornering_ = std::max(0.25, base_cornering_ + (target - base_cornering_) * blend);
            break;
          }
          case 3:
            if (allow_mistakes && mistake_left_ > 0) braking_ = 1.0 + amount_ * slow_mul;
            break;
          case 4:
            if (allow_mistakes && mistake_left_ > 0) cornering_ = 1.0 + amount_ * slow_mul;
            break;
          default: break;
        }
      }
    }
  }
  torque_ = skill_.nominal_torque_scale * torque;
}

}  // namespace race
