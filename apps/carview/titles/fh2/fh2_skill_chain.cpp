#include "titles/fh2/fh2_skill_chain.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "titles/fh2/fh2_road_director.h"

namespace carview {

void Fh2SkillChainTracker::reset_chain() {
  base_score = 0;
  multiplier = 1.0;
  combo_timer_s = 0.0;
  last_skill_label.clear();
  last_skill_pts = 0;
  extra_life_used = false;
}

void Fh2SkillChainTracker::reset_all() {
  reset_chain();
  skill_song_active = false;
  chain_broken_event = false;
  step_skill_delta = 0.0;
  step_drift_delta = 0.0;
  step_near_miss_delta = 0;
  banked_toast_timer = 0.0f;
  banked_toast_title.clear();
  banked_toast_detail.clear();

  perk_max_mult_bonus_ = 0.0;
  sim_time_s_ = 0.0;
  speed_sustain_s_ = 0.0;
  speed_cd_s_ = 0.0;
  drift_sustain_s_ = 0.0;
  drift_cd_s_ = 0.0;
  airborne_s_ = 0.0;
  kangaroo_cd_s_ = 0.0;
  air_landing_times_.clear();
  smash_combo_count_ = 0;
  smash_combo_timer_s_ = 0.0;
  burnout_sustain_s_ = 0.0;
  burnout_cd_s_ = 0.0;
  donut_accum_rad_ = 0.0;
  donut_cd_s_ = 0.0;
  donut_tier_ = 0;
  draft_sustain_s_ = 0.0;
  draft_cd_s_ = 0.0;
  near_miss_cooldowns_.clear();
  opponent_states_.clear();
  impact_count_init_ = false;
  last_body_impact_count_ = 0;
}

void Fh2SkillChainTracker::set_perk_max_mult_bonus(double bonus) {
  perk_max_mult_bonus_ = std::max(0.0, bonus);
  multiplier = std::clamp(multiplier, 1.0, max_base_multiplier());
}

float Fh2SkillChainTracker::combo_timer_remaining_01() const {
  if (base_score <= 0) return 0.0f;
  return static_cast<float>(std::clamp(1.0 - combo_timer_s / kBankIdleSec, 0.0, 1.0));
}

void Fh2SkillChainTracker::award_skill(std::string_view label, int pts, double mult_step) {
  if (pts <= 0) return;
  base_score += int64_t(pts);
  multiplier = std::clamp(multiplier + mult_step, 1.0, max_base_multiplier());
  combo_timer_s = 0.0;
  last_skill_label = std::string(label);
  last_skill_pts = pts;
  step_skill_delta += double(pts);
}

void Fh2SkillChainTracker::on_smashable_broken(int points, bool is_landscaping) {
  ++smash_combo_count_;
  smash_combo_timer_s_ = 3.0;
  const int pts = (points > 0) ? points : (is_landscaping ? 100 : 200);
  const char* label = is_landscaping ? "LANDSCAPING" : "WRECKAGE";
  double mstep = is_landscaping ? 0.15 : 0.20;
  if (is_landscaping) {
    if (smash_combo_count_ >= 6) {
      label = "ULTIMATE LANDSCAPING";
      mstep = 0.30;
    } else if (smash_combo_count_ >= 3) {
      label = "AWESOME LANDSCAPING";
      mstep = 0.20;
    }
  } else {
    if (smash_combo_count_ >= 6) {
      label = "ULTIMATE WRECKAGE";
      mstep = 0.35;
    } else if (smash_combo_count_ >= 3) {
      label = "AWESOME WRECKAGE";
      mstep = 0.25;
    }
  }
  award_skill(label, pts, mstep);
}

bool Fh2SkillChainTracker::on_hard_collision(double rel_speed_mps, bool has_extra_life_perk) {
  if (rel_speed_mps < kHardCollisionThresholdMps || base_score <= 0) return false;

  if (has_extra_life_perk && !extra_life_used) {
    extra_life_used = true;
    chain_broken_event = false;
    last_skill_label = "EXTRA LIFE SAVED CHAIN!";
    last_skill_pts = 0;
    banked_toast_timer = 2.4f;
    banked_toast_title = "EXTRA LIFE";
    banked_toast_detail = "SKILL CHAIN PROTECTED FROM CRASH";
    return false;
  }

  base_score = 0;
  multiplier = 1.0;
  combo_timer_s = 0.0;
  extra_life_used = false;
  chain_broken_event = true;
  last_skill_label = "SKILL CHAIN BROKEN";
  last_skill_pts = 0;
  banked_toast_timer = 2.6f;
  banked_toast_title = "SKILL CHAIN BROKEN";
  banked_toast_detail = "HARD COLLISION LOST ACTIVE CHAIN";
  return true;
}

void Fh2SkillChainTracker::on_opponent_paint_brush(size_t opponent_index, double rel_speed_mps) {
  if (rel_speed_mps >= kHardCollisionThresholdMps) return;
  if (opponent_index >= opponent_states_.size()) {
    opponent_states_.resize(opponent_index + 1u);
  }
  opponent_states_[opponent_index].recent_brush_timer_s = 2.5;
}

SkillChainBankEvent Fh2SkillChainTracker::bank_now() {
  SkillChainBankEvent ev{};
  if (base_score <= 0) return ev;

  ev.banked = true;
  ev.base_score = base_score;
  ev.base_multiplier = multiplier;
  ev.skill_song_active = skill_song_active;
  ev.effective_multiplier = effective_multiplier();
  ev.total_banked_score = static_cast<int64_t>(std::llround(double(base_score) * ev.effective_multiplier));

  char detail_buf[96];
  std::snprintf(detail_buf, sizeof(detail_buf), "%lld x %.1f = %lld SKILL PTS", static_cast<long long>(ev.base_score),
                ev.effective_multiplier, static_cast<long long>(ev.total_banked_score));
  banked_toast_timer = 2.6f;
  banked_toast_title = "SKILL CHAIN BANKED!";
  banked_toast_detail = detail_buf;

  reset_chain();
  return ev;
}

bool Fh2SkillChainTracker::can_near_miss(uint64_t key) const {
  for (const auto& kv : near_miss_cooldowns_) {
    if (kv.first == key && kv.second > 0.0) return false;
  }
  return true;
}

void Fh2SkillChainTracker::mark_near_miss(uint64_t key, double cooldown_s) {
  for (auto& kv : near_miss_cooldowns_) {
    if (kv.first == key) {
      kv.second = cooldown_s;
      return;
    }
  }
  near_miss_cooldowns_.emplace_back(key, cooldown_s);
}

void Fh2SkillChainTracker::tick_internal_timers(double dt_s) {
  auto dec = [&](double& t) {
    if (t > 0.0) t = std::max(0.0, t - dt_s);
  };
  dec(speed_cd_s_);
  dec(drift_cd_s_);
  dec(kangaroo_cd_s_);
  dec(burnout_cd_s_);
  dec(donut_cd_s_);
  dec(draft_cd_s_);

  if (smash_combo_timer_s_ > 0.0) {
    smash_combo_timer_s_ = std::max(0.0, smash_combo_timer_s_ - dt_s);
    if (smash_combo_timer_s_ <= 0.0) smash_combo_count_ = 0;
  }
  if (banked_toast_timer > 0.0f) {
    banked_toast_timer = std::max(0.0f, banked_toast_timer - static_cast<float>(dt_s));
  }

  size_t w = 0;
  for (size_t i = 0; i < near_miss_cooldowns_.size(); ++i) {
    near_miss_cooldowns_[i].second -= dt_s;
    if (near_miss_cooldowns_[i].second > 0.0) {
      near_miss_cooldowns_[w++] = near_miss_cooldowns_[i];
    }
  }
  near_miss_cooldowns_.resize(w);

  for (auto& st : opponent_states_) {
    dec(st.pass_cooldown_s);
    dec(st.recent_brush_timer_s);
  }
}

Fh2SkillChainTracker::PlayerMotion Fh2SkillChainTracker::sample_player_motion(const drive::Vehicle& player) {
  PlayerMotion m{};
  m.pos = player.position();
  m.vel = player.velocity();
  m.fwd = drive::rotate(player.orientation(), {0.0, 0.0, 1.0});
  m.right = drive::rotate(player.orientation(), {1.0, 0.0, 0.0});
  m.fwd_speed_mps = std::fabs(player.speed());
  const double horiz_speed_mps = std::hypot(m.vel.x, m.vel.z);
  m.speed_kmh = std::max(m.fwd_speed_mps, horiz_speed_mps) * 3.6;

  const auto& wheels = player.wheels();
  for (int wi = 0; wi < drive::kWheels; ++wi) {
    if (!wheels[size_t(wi)].contact) continue;
    ++m.grounded_wheels;
    m.max_wheel_slip_ratio = std::max(m.max_wheel_slip_ratio, std::fabs(wheels[size_t(wi)].slip_ratio));
    m.max_wheel_slip_angle = std::max(m.max_wheel_slip_angle, std::fabs(wheels[size_t(wi)].slip_angle));
    const double tr = std::max(0.25, player.params().tyre_radius[size_t(wi)]);
    const double surf_spd = std::fabs(wheels[size_t(wi)].omega) * tr;
    m.max_wheelspin_excess = std::max(m.max_wheelspin_excess, surf_spd - m.fwd_speed_mps);
  }
  return m;
}

void Fh2SkillChainTracker::eval_speed_and_drift(double dt_s, const drive::Vehicle& player, const PlayerMotion& m,
                                                bool hard_crash) {
  if (m.speed_kmh > 160.0 && m.grounded_wheels >= 2 && !hard_crash) {
    speed_sustain_s_ += dt_s;
    if (speed_sustain_s_ >= 0.50 && speed_cd_s_ <= 0.0) {
      if (m.speed_kmh > 290.0) {
        award_skill("ULTIMATE SPEED", 1000, 0.35);
      } else if (m.speed_kmh > 225.0) {
        award_skill("AWESOME SPEED", 500, 0.25);
      } else {
        award_skill("SPEED", 200, 0.15);
      }
      speed_cd_s_ = 1.50;
    }
  } else {
    speed_sustain_s_ = 0.0;
  }

  if (m.speed_kmh < 35.0 || m.grounded_wheels < 2 || hard_crash) {
    drift_sustain_s_ = 0.0;
    return;
  }
  const double lat_v = m.vel.x * m.right.x + m.vel.z * m.right.z;
  const double lon_v = std::max(1.0, std::fabs(m.vel.x * m.fwd.x + m.vel.z * m.fwd.z));
  const double body_slip_rad = std::atan2(std::fabs(lat_v), lon_v);
  const bool drifting = (body_slip_rad >= 0.20) || (m.max_wheel_slip_angle >= 1.25 && std::fabs(lat_v) >= 2.2);
  if (!drifting) {
    drift_sustain_s_ = std::max(0.0, drift_sustain_s_ - dt_s * 2.5);
    return;
  }
  drift_sustain_s_ += dt_s;
  step_drift_delta += m.speed_kmh * std::max(body_slip_rad, 0.20) * dt_s * 10.0;
  if (drift_sustain_s_ < 0.25 || drift_cd_s_ > 0.0) return;

  const bool handbrake_drift = player.shaped_input().handbrake;
  int pts = handbrake_drift ? 350 : 250;
  double mstep = handbrake_drift ? 0.25 : 0.20;
  const char* lbl = handbrake_drift ? "E-DRIFT" : "DRIFT";
  if (drift_sustain_s_ >= 3.0) {
    pts = handbrake_drift ? 1100 : 1000;
    mstep = handbrake_drift ? 0.35 : 0.30;
    lbl = handbrake_drift ? "ULTIMATE E-DRIFT" : "ULTIMATE DRIFT";
  } else if (drift_sustain_s_ >= 1.5) {
    pts = handbrake_drift ? 600 : 500;
    mstep = 0.25;
    lbl = handbrake_drift ? "AWESOME E-DRIFT" : "AWESOME DRIFT";
  }
  award_skill(lbl, pts, mstep);
  step_drift_delta += double(pts);
  drift_cd_s_ = 0.90;
}

void Fh2SkillChainTracker::eval_air_and_stunts(double dt_s, const drive::Vehicle& player, const PlayerMotion& m,
                                               bool hard_crash) {
  if (m.grounded_wheels == 0) {
    airborne_s_ += dt_s;
  } else if (m.grounded_wheels >= 2) {
    if (airborne_s_ >= kAirMinDurationSec && !player.is_rolled_over() && !hard_crash) {
      if (airborne_s_ >= 1.50) {
        award_skill("ULTIMATE AIR", 1000, 0.40);
      } else if (airborne_s_ >= 0.85) {
        award_skill("AWESOME AIR", 500, 0.30);
      } else {
        award_skill("AIR", 250, 0.20);
      }
      air_landing_times_.push_back(sim_time_s_);
      air_landing_times_.erase(std::remove_if(air_landing_times_.begin(), air_landing_times_.end(),
                                              [&](double t) { return (sim_time_s_ - t) > 6.0; }),
                               air_landing_times_.end());
      if (air_landing_times_.size() >= 3u && kangaroo_cd_s_ <= 0.0) {
        award_skill("KANGAROO", 1000, 0.50);
        kangaroo_cd_s_ = 4.0;
        air_landing_times_.clear();
      }
    }
    airborne_s_ = 0.0;
  }

  if (m.grounded_wheels < 2 || hard_crash) {
    burnout_sustain_s_ = 0.0;
    return;
  }

  const bool high_wheelspin =
      (m.fwd_speed_mps < 12.0) && (m.max_wheelspin_excess >= 5.5 || m.max_wheel_slip_ratio >= 0.55);
  if (high_wheelspin) {
    burnout_sustain_s_ += dt_s;
    if (burnout_sustain_s_ >= 0.45 && burnout_cd_s_ <= 0.0) {
      award_skill(burnout_sustain_s_ >= 1.50 ? "AWESOME BURNOUT" : "BURNOUT", burnout_sustain_s_ >= 1.50 ? 500 : 300,
                  burnout_sustain_s_ >= 1.50 ? 0.25 : 0.20);
      burnout_cd_s_ = 1.50;
    }
  } else {
    burnout_sustain_s_ = 0.0;
  }

  const double yaw_rate_abs = std::fabs(player.angular_velocity().y);
  if (m.speed_kmh < 65.0 && yaw_rate_abs >= 1.2) {
    donut_accum_rad_ += yaw_rate_abs * dt_s;
    if (donut_accum_rad_ >= 4.5 && donut_cd_s_ <= 0.0) {
      ++donut_tier_;
      if (donut_tier_ >= 3) {
        award_skill("ULTIMATE DONUT", 1200, 0.40);
      } else if (donut_tier_ == 2) {
        award_skill("AWESOME DONUT", 800, 0.35);
      } else {
        award_skill("DONUT", 500, 0.30);
      }
      donut_accum_rad_ = std::max(0.0, donut_accum_rad_ - 4.5);
      donut_cd_s_ = 1.60;
    }
  } else {
    donut_accum_rad_ = std::max(0.0, donut_accum_rad_ - dt_s * 3.0);
    if (donut_accum_rad_ <= 0.0) donut_tier_ = 0;
  }
}

void Fh2SkillChainTracker::eval_near_miss(const SkillChainStepContext& ctx, const drive::Vehicle& player,
                                          const PlayerMotion& m, bool hard_crash) {
  if (ctx.road_ai == nullptr || m.speed_kmh <= kNearMissMinSpeedKmh || hard_crash) return;
  const double player_hw = 0.5 * player.params().size.x;
  const double player_hl = 0.5 * player.params().size.z;

  auto check_actor = [&](uint64_t key, bool is_driv, size_t idx, const drive::Vec3& apos, const drive::Vec3& ahalf,
                         double last_hit_s) {
    if (!can_near_miss(key) || (sim_time_s_ - last_hit_s) < 0.75 || std::fabs(apos.y - m.pos.y) > 2.5) return;
    for (const auto& cev : ctx.collisions) {
      if (cev.involves_player && cev.is_drivatar == is_driv && cev.actor_index == idx) return;
    }
    const drive::Vec3 d = apos - m.pos;
    const double gap_lat = std::max(0.0, std::fabs(d.x * m.right.x + d.z * m.right.z) - (player_hw + ahalf.x));
    const double gap_lon = std::max(0.0, std::fabs(d.x * m.fwd.x + d.z * m.fwd.z) - (player_hl + ahalf.z));
    const double gap_m = std::hypot(gap_lat, gap_lon);
    if (gap_m <= 0.01 || gap_m > kNearMissMaxGapM) return;
    if (m.speed_kmh >= 190.0) {
      award_skill("ULTIMATE NEAR MISS", 1000, 0.45);
    } else if (m.speed_kmh >= 130.0) {
      award_skill("AWESOME NEAR MISS", 750, 0.40);
    } else {
      award_skill("NEAR MISS", 500, 0.35);
    }
    mark_near_miss(key, 4.0);
    ++step_near_miss_delta;
  };

  const auto& traffic = ctx.road_ai->traffic();
  for (size_t i = 0; i < traffic.size(); ++i) {
    if (traffic[i].active) {
      check_actor(uint64_t(traffic[i].id) | (1ULL << 32), false, i, traffic[i].position, traffic[i].half_extents,
                  traffic[i].last_hit_time_s);
    }
  }
  const auto& drivs = ctx.road_ai->drivatars();
  for (size_t i = 0; i < drivs.size(); ++i) {
    if (drivs[i].active) {
      check_actor(uint64_t(drivs[i].id) | (2ULL << 32), true, i, drivs[i].position, drivs[i].half_extents,
                  drivs[i].last_hit_time_s);
    }
  }
}

void Fh2SkillChainTracker::eval_drafting(double dt_s, const SkillChainStepContext& ctx, const drive::Vehicle& player,
                                         const PlayerMotion& m, bool hard_crash) {
  bool drafting_now = false;
  if (m.speed_kmh > kDraftMinSpeedKmh && m.grounded_wheels >= 2 && !hard_crash) {
    auto test_leader = [&](const drive::Vec3& lpos, double lfx, double lfz, double lspd) {
      if (lspd < 15.0 || (m.fwd.x * lfx + m.fwd.z * lfz) < 0.65) return;
      const drive::Vec3 d = lpos - m.pos;
      if (std::fabs(d.y) > 2.8) return;
      const double lon = d.x * m.fwd.x + d.z * m.fwd.z;
      const double lat = std::fabs(d.x * m.right.x + d.z * m.right.z);
      if (lon >= 2.5 && lon <= kDraftMaxDistM && lat <= 2.6) drafting_now = true;
    };
    if (ctx.road_ai != nullptr) {
      for (const auto& t : ctx.road_ai->traffic()) {
        if (t.active) test_leader(t.position, std::sin(t.heading), std::cos(t.heading), t.speed);
      }
      for (const auto& dr : ctx.road_ai->drivatars()) {
        if (dr.active) test_leader(dr.position, std::sin(dr.heading), std::cos(dr.heading), dr.speed);
      }
    }
    for (const drive::Vehicle* opp : ctx.opponents) {
      if (!opp || opp == &player) continue;
      const drive::Vec3 ofwd = drive::rotate(opp->orientation(), {0.0, 0.0, 1.0});
      const double ospd = std::max(std::fabs(opp->speed()), std::hypot(opp->velocity().x, opp->velocity().z));
      test_leader(opp->position(), ofwd.x, ofwd.z, ospd);
    }
  }

  if (!drafting_now) {
    draft_sustain_s_ = 0.0;
    return;
  }
  draft_sustain_s_ += dt_s;
  if (draft_sustain_s_ >= 0.50 && draft_cd_s_ <= 0.0) {
    if (draft_sustain_s_ >= 2.50) {
      award_skill("ULTIMATE DRAFTING", 750, 0.35);
    } else if (draft_sustain_s_ >= 1.50) {
      award_skill("AWESOME DRAFTING", 500, 0.25);
    } else {
      award_skill("DRAFTING", 300, 0.20);
    }
    draft_cd_s_ = 1.50;
  }
}

void Fh2SkillChainTracker::eval_opponent_passes(const SkillChainStepContext& ctx, const drive::Vehicle& player,
                                                const PlayerMotion& m, bool hard_crash) {
  if (ctx.opponents.empty()) return;
  if (opponent_states_.size() < ctx.opponents.size()) {
    opponent_states_.resize(ctx.opponents.size());
  }
  for (size_t oi = 0; oi < ctx.opponents.size(); ++oi) {
    const drive::Vehicle* opp = ctx.opponents[oi];
    if (!opp || opp == &player) continue;
    OpponentPassState& st = opponent_states_[oi];
    const drive::Vec3 d = opp->position() - m.pos;
    const double lon = d.x * m.fwd.x + d.z * m.fwd.z;
    const double lat = d.x * m.right.x + d.z * m.right.z;

    if (std::fabs(lon) < 4.5 && std::fabs(lat) < 2.05 && std::fabs(d.y) < 1.8) {
      st.recent_brush_timer_s = 2.5;
    }
    if (lon > 0.5 && lon < 35.0 && std::fabs(lat) < 10.0) {
      st.was_ahead = true;
    } else if (lon > 45.0 || lon < -25.0 || std::fabs(lat) > 16.0) {
      st.was_ahead = false;
    }

    const bool pass_triggered = st.valid && st.was_ahead && st.pass_cooldown_s <= 0.0 && m.speed_kmh > 50.0 &&
                                !hard_crash && lon < -0.5 && std::fabs(lat) < 9.0;
    if (pass_triggered) {
      if (st.recent_brush_timer_s > 0.0) {
        award_skill("TRADING PAINT", 400, 0.25);
      } else if (m.speed_kmh >= 225.0) {
        award_skill("ULTIMATE PASS", 1000, 0.40);
      } else if (m.speed_kmh >= 160.0) {
        award_skill("AWESOME PASS", 750, 0.35);
      } else {
        award_skill("CLEAN PASS", 500, 0.30);
      }
      st.was_ahead = false;
      st.pass_cooldown_s = 4.0;
    }
    st.last_lon_m = lon;
    st.valid = true;
  }
}

SkillChainBankEvent Fh2SkillChainTracker::step(double dt_s, const SkillChainStepContext& ctx) {
  SkillChainBankEvent bank_ev{};
  step_skill_delta = 0.0;
  step_drift_delta = 0.0;
  step_near_miss_delta = 0;
  chain_broken_event = false;
  if (dt_s <= 0.0) return bank_ev;

  sim_time_s_ = (ctx.sim_time_s > 0.0) ? ctx.sim_time_s : (sim_time_s_ + dt_s);
  set_perk_max_mult_bonus(ctx.perk_max_mult_bonus);
  skill_song_active = ctx.skill_song_active;
  tick_internal_timers(dt_s);

  bool hard_crash_this_step = false;
  for (const auto& cev : ctx.collisions) {
    if (cev.involves_player && cev.relative_speed_mps >= kHardCollisionThresholdMps) {
      hard_crash_this_step = true;
      (void)on_hard_collision(cev.relative_speed_mps, ctx.has_extra_life_perk);
    }
  }

  if (ctx.player != nullptr) {
    const auto& impact = ctx.player->last_body_impact();
    if (!impact_count_init_) {
      last_body_impact_count_ = impact.count;
      impact_count_init_ = true;
    } else if (impact.count != last_body_impact_count_) {
      last_body_impact_count_ = impact.count;
      if (impact.speed >= kHardCollisionThresholdMps) {
        hard_crash_this_step = true;
        (void)on_hard_collision(impact.speed, ctx.has_extra_life_perk);
      }
    }

    const PlayerMotion m = sample_player_motion(*ctx.player);
    eval_speed_and_drift(dt_s, *ctx.player, m, hard_crash_this_step);
    eval_air_and_stunts(dt_s, *ctx.player, m, hard_crash_this_step);
    eval_near_miss(ctx, *ctx.player, m, hard_crash_this_step);
    eval_drafting(dt_s, ctx, *ctx.player, m, hard_crash_this_step);
    eval_opponent_passes(ctx, *ctx.player, m, hard_crash_this_step);
  }

  if (base_score > 0 && step_skill_delta <= 0.0) {
    combo_timer_s += dt_s;
    if (ctx.auto_bank_on_idle && combo_timer_s >= kBankIdleSec) {
      bank_ev = bank_now();
    }
  }
  return bank_ev;
}

SkillChainSnapshot Fh2SkillChainTracker::capture_snapshot() const {
  SkillChainSnapshot snap{};
  snap.base_score = base_score;
  snap.multiplier = multiplier;
  snap.combo_timer_s = combo_timer_s;
  snap.skill_song_active = skill_song_active;
  snap.perk_max_mult_bonus = perk_max_mult_bonus_;
  snap.last_skill_label = last_skill_label;
  snap.last_skill_pts = last_skill_pts;
  snap.chain_broken_event = chain_broken_event;
  snap.extra_life_used = extra_life_used;
  snap.step_skill_delta = step_skill_delta;
  snap.step_drift_delta = step_drift_delta;
  snap.step_near_miss_delta = step_near_miss_delta;
  snap.banked_toast_timer = banked_toast_timer;
  snap.banked_toast_title = banked_toast_title;
  snap.banked_toast_detail = banked_toast_detail;
  snap.sim_time_s = sim_time_s_;
  snap.speed_sustain_s = speed_sustain_s_;
  snap.speed_cd_s = speed_cd_s_;
  snap.drift_sustain_s = drift_sustain_s_;
  snap.drift_cd_s = drift_cd_s_;
  snap.airborne_s = airborne_s_;
  snap.kangaroo_cd_s = kangaroo_cd_s_;
  snap.air_landing_times = air_landing_times_;
  snap.smash_combo_count = smash_combo_count_;
  snap.smash_combo_timer_s = smash_combo_timer_s_;
  snap.burnout_sustain_s = burnout_sustain_s_;
  snap.burnout_cd_s = burnout_cd_s_;
  snap.donut_accum_rad = donut_accum_rad_;
  snap.donut_cd_s = donut_cd_s_;
  snap.donut_tier = donut_tier_;
  snap.draft_sustain_s = draft_sustain_s_;
  snap.draft_cd_s = draft_cd_s_;
  snap.near_miss_cooldowns = near_miss_cooldowns_;
  snap.opponent_states = opponent_states_;
  snap.impact_count_init = impact_count_init_;
  snap.last_body_impact_count = last_body_impact_count_;
  return snap;
}

void Fh2SkillChainTracker::restore_snapshot(const SkillChainSnapshot& snap) {
  base_score = snap.base_score;
  multiplier = snap.multiplier;
  combo_timer_s = snap.combo_timer_s;
  skill_song_active = snap.skill_song_active;
  perk_max_mult_bonus_ = snap.perk_max_mult_bonus;
  last_skill_label = snap.last_skill_label;
  last_skill_pts = snap.last_skill_pts;
  chain_broken_event = snap.chain_broken_event;
  extra_life_used = snap.extra_life_used;
  step_skill_delta = snap.step_skill_delta;
  step_drift_delta = snap.step_drift_delta;
  step_near_miss_delta = snap.step_near_miss_delta;
  banked_toast_timer = snap.banked_toast_timer;
  banked_toast_title = snap.banked_toast_title;
  banked_toast_detail = snap.banked_toast_detail;
  sim_time_s_ = snap.sim_time_s;
  speed_sustain_s_ = snap.speed_sustain_s;
  speed_cd_s_ = snap.speed_cd_s;
  drift_sustain_s_ = snap.drift_sustain_s;
  drift_cd_s_ = snap.drift_cd_s;
  airborne_s_ = snap.airborne_s;
  kangaroo_cd_s_ = snap.kangaroo_cd_s;
  air_landing_times_ = snap.air_landing_times;
  smash_combo_count_ = snap.smash_combo_count;
  smash_combo_timer_s_ = snap.smash_combo_timer_s;
  burnout_sustain_s_ = snap.burnout_sustain_s;
  burnout_cd_s_ = snap.burnout_cd_s;
  donut_accum_rad_ = snap.donut_accum_rad;
  donut_cd_s_ = snap.donut_cd_s;
  donut_tier_ = snap.donut_tier;
  draft_sustain_s_ = snap.draft_sustain_s;
  draft_cd_s_ = snap.draft_cd_s;
  near_miss_cooldowns_ = snap.near_miss_cooldowns;
  opponent_states_ = snap.opponent_states;
  impact_count_init_ = snap.impact_count_init;
  last_body_impact_count_ = snap.last_body_impact_count;
}

}  // namespace carview
