#include "screens/shell_host.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "screens/shell_internal.h"

namespace carview {
using namespace shell_detail;

namespace {

double position_cr_multiplier(uint32_t pos) {
  switch (pos) {
    case 1:
      return 1.00;
    case 2:
      return 0.75;
    case 3:
      return 0.60;
    case 4:
      return 0.48;
    case 5:
      return 0.38;
    case 6:
      return 0.30;
    case 7:
      return 0.24;
    default:
      return 0.20;
  }
}

double position_xp_multiplier(uint32_t pos) {
  switch (pos) {
    case 1:
      return 1.00;
    case 2:
      return 0.85;
    case 3:
      return 0.72;
    case 4:
      return 0.60;
    case 5:
      return 0.50;
    case 6:
      return 0.42;
    case 7:
      return 0.36;
    default:
      return 0.30;
  }
}

uint64_t xp_span_for_level(uint32_t level) {
  const uint32_t lv = std::max<uint32_t>(1u, level);
  return 2000u + static_cast<uint64_t>(lv - 1u) * 500u;
}

}  // namespace

void RaceFlowController::start_race(std::string event_title, uint32_t total_laps, uint64_t base_cr, uint32_t base_xp,
                                    bool countdown) {
  event_title_ = std::move(event_title);
  total_laps_ = std::max<uint32_t>(1u, total_laps);
  current_lap_ = 1u;
  base_cr_ = base_cr;
  base_xp_ = base_xp;
  elapsed_countdown_s_ = 0.0;
  go_banner_remaining_s_ = 0.0;
  post_race_pending_ = false;
  finish_position_ = 1u;
  total_racers_ = 8u;
  best_lap_s_ = 0.0;
  clean_lap_ = true;
  state_ = countdown ? RaceFlowState::kCountdown : RaceFlowState::kRacing;
}

void RaceFlowController::reset() {
  state_ = RaceFlowState::kIdle;
  elapsed_countdown_s_ = 0.0;
  go_banner_remaining_s_ = 0.0;
  post_race_pending_ = false;
  current_lap_ = 1u;
}

void RaceFlowController::step(double dt_sec, uint32_t current_lap, bool race_finished, uint32_t position,
                              uint32_t total_racers, double best_lap_s, bool clean_lap) {
  if (state_ == RaceFlowState::kIdle || state_ == RaceFlowState::kFinished) return;

  const double dt = (std::isfinite(dt_sec) && dt_sec > 0.0) ? dt_sec : 0.0;
  current_lap_ = std::max<uint32_t>(1u, current_lap);
  total_racers_ = std::max<uint32_t>(1u, total_racers);
  finish_position_ = std::clamp<uint32_t>(position == 0u ? 1u : position, 1u, total_racers_);
  if (std::isfinite(best_lap_s) && best_lap_s > 0.0) {
    best_lap_s_ = best_lap_s;
  }
  clean_lap_ = clean_lap;

  if (state_ == RaceFlowState::kCountdown) {
    elapsed_countdown_s_ += dt;
    if (elapsed_countdown_s_ >= kCountdownDurationSec) {
      const double overflow = elapsed_countdown_s_ - kCountdownDurationSec;
      elapsed_countdown_s_ = kCountdownDurationSec;
      state_ = RaceFlowState::kRacing;
      go_banner_remaining_s_ = std::max(0.0, kGoBannerDurationSec - overflow);
    }
    return;
  }

  if (state_ == RaceFlowState::kRacing) {
    if (go_banner_remaining_s_ > 0.0) {
      go_banner_remaining_s_ = std::max(0.0, go_banner_remaining_s_ - dt);
    }
    if (race_finished || current_lap_ > total_laps_) {
      state_ = RaceFlowState::kFinished;
      go_banner_remaining_s_ = 0.0;
      post_race_pending_ = true;
    }
  }
}

bool RaceFlowController::should_open_post_race() {
  if (!post_race_pending_) return false;
  post_race_pending_ = false;
  return true;
}

std::string RaceFlowController::countdown_label() const {
  if (state_ == RaceFlowState::kCountdown) {
    if (elapsed_countdown_s_ < 1.0) return "3";
    if (elapsed_countdown_s_ < 2.0) return "2";
    return "1";
  }
  if (state_ == RaceFlowState::kRacing && go_banner_remaining_s_ > 0.0) {
    return "GO!";
  }
  return {};
}

float RaceFlowController::countdown_progress_01() const {
  if (state_ == RaceFlowState::kCountdown) {
    return static_cast<float>(std::clamp(elapsed_countdown_s_ / kCountdownDurationSec, 0.0, 1.0));
  }
  if (state_ == RaceFlowState::kRacing && go_banner_remaining_s_ > 0.0) {
    return 1.0f;
  }
  return 0.0f;
}

PostRaceSummary RaceFlowController::build_post_race_summary(const DrivingAssistsConfig& assists, uint32_t driver_level,
                                                            uint64_t driver_xp, uint32_t car_level,
                                                            const std::vector<std::string>& standings) const {
  PostRaceSummary summary{};
  summary.event_title = event_title_.empty() ? "EVENT COMPLETE" : event_title_;
  summary.total_racers = std::max<uint32_t>(1u, total_racers_);
  summary.finish_position = std::clamp<uint32_t>(finish_position_, 1u, summary.total_racers);
  summary.best_lap_s = best_lap_s_;
  summary.clean_lap = clean_lap_;

  const double cr_mult = position_cr_multiplier(summary.finish_position);
  summary.base_cr = static_cast<uint64_t>(std::llround(static_cast<double>(base_cr_) * cr_mult));

  const int assist_pct = std::max(0, compute_assists_bonus_pct(assists));
  summary.assist_bonus_cr = (summary.base_cr * static_cast<uint64_t>(assist_pct)) / 100u;

  if (clean_lap_ && base_cr_ > 0u) {
    summary.clean_bonus_cr = std::max<uint64_t>(500u, (summary.base_cr * 12u) / 100u);
  } else {
    summary.clean_bonus_cr = 0u;
  }

  const double xp_mult = position_xp_multiplier(summary.finish_position);
  const double clean_xp_mult = clean_lap_ ? 1.15 : 1.0;
  summary.xp_earned = static_cast<uint32_t>(
      std::max<long long>(0, std::llround(static_cast<double>(base_xp_) * xp_mult * clean_xp_mult)));

  const uint64_t total_xp = driver_xp + static_cast<uint64_t>(summary.xp_earned);
  uint32_t computed_level = 1u;
  uint64_t level_floor = 0u;
  uint64_t span = xp_span_for_level(computed_level);
  while (computed_level < 999u && total_xp >= level_floor + span) {
    level_floor += span;
    ++computed_level;
    span = xp_span_for_level(computed_level);
  }
  const uint32_t base_lv = std::max<uint32_t>(1u, driver_level);
  if (computed_level >= base_lv) {
    summary.driver_level = computed_level;
    summary.level_progress_01 =
        (span > 0u) ? std::clamp(static_cast<float>(total_xp - level_floor) / static_cast<float>(span), 0.0f, 1.0f)
                    : 1.0f;
  } else {
    summary.driver_level = base_lv;
    const uint64_t cur_span = xp_span_for_level(base_lv);
    summary.level_progress_01 =
        (cur_span > 0u) ? std::clamp(static_cast<float>(summary.xp_earned) / static_cast<float>(cur_span), 0.0f, 1.0f)
                        : 0.0f;
  }

  const uint32_t cur_car_lv = std::max<uint32_t>(1u, car_level);
  summary.car_level = std::min<uint32_t>(50u, cur_car_lv + (summary.finish_position <= 3u ? 1u : 0u));
  summary.affinity_discount_pct = std::min(50, static_cast<int>(summary.car_level) * 5);
  summary.standings_rows = standings;
  return summary;
}

MultiGameShell::MultiGameShell() {
  init_default_livery();
}

}  // namespace carview
