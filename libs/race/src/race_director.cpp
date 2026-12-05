#include "race/race_director.h"

#include <algorithm>
#include <cmath>
#include <numeric>

namespace race {
namespace {

double dist_xz(const AiLinePoint& a, const AiLinePoint& b) {
  return std::hypot(double(b.x - a.x), double(b.z - a.z));
}

}  // namespace

void RaceDirector::configure(const IRacingLineProvider& line_provider, const RaceRulesConfig& rules, size_t car_count) {
  rules_ = rules;
  points_ = line_provider.ai_line().points;
  closed_ = line_provider.is_closed_circuit();
  lap_length_m_ = std::max(10.0, line_provider.lap_length_m());
  race_clock_s_ = 0.0;

  cum_s_.assign(points_.size(), 0.0);
  for (size_t i = 1; i < points_.size(); ++i) {
    cum_s_[i] = cum_s_[i - 1] + dist_xz(points_[i - 1], points_[i]);
  }

  racers_.clear();
  racers_.resize(car_count);
  for (size_t i = 0; i < car_count; ++i) {
    racers_[i].car_index = i;
    racers_[i].is_player = (i == 0);
    racers_[i].label = (i == 0) ? "PLAYER" : ("AI_" + std::to_string(i));
    racers_[i].lap = 1;
    racers_[i].position = uint32_t(i + 1);
  }
}

std::vector<GridSlotPose> RaceDirector::build_starting_grid(size_t car_count, double row_spacing_m,
                                                            double lateral_offset_m) const {
  std::vector<GridSlotPose> slots;
  slots.reserve(car_count);
  if (points_.size() < 4) {
    for (size_t i = 0; i < car_count; ++i) {
      const double row = double(i / 2);
      const double side = (i % 2 == 0) ? -lateral_offset_m : lateral_offset_m;
      slots.push_back(GridSlotPose{side, 0.0, -row * row_spacing_m, 0.0, 0});
    }
    return slots;
  }

  const size_t n = points_.size();
  for (size_t i = 0; i < car_count; ++i) {
    // Place pole car ~20 m forward of index 0, subsequent cars staggered backward along spline.
    const double back_m = double(i) * (row_spacing_m * 0.65);
    size_t idx = 0;
    if (closed_) {
      double target_s = lap_length_m_ - std::fmod(back_m, lap_length_m_);
      if (target_s >= lap_length_m_ - 1e-3) target_s = 0.0;
      auto it = std::lower_bound(cum_s_.begin(), cum_s_.end(), target_s);
      idx = (it == cum_s_.end()) ? 0 : size_t(std::distance(cum_s_.begin(), it));
    } else {
      const double target_s = std::max(0.0, double(car_count - 1 - i) * (row_spacing_m * 0.65));
      auto it = std::lower_bound(cum_s_.begin(), cum_s_.end(), target_s);
      idx = (it == cum_s_.end()) ? (n - 1) : size_t(std::distance(cum_s_.begin(), it));
    }
    const size_t next_idx = (idx + 1 < n) ? (idx + 1) : (closed_ ? 0 : idx);
    const auto& p0 = points_[idx];
    const auto& p1 = points_[next_idx];
    const double tx = double(p1.x - p0.x);
    const double tz = double(p1.z - p0.z);
    const double tlen = std::max(1e-6, std::hypot(tx, tz));
    const double heading = std::atan2(tx, tz);
    // Left unit vector perpendicular to tangent in XZ.
    const double lx = tz / tlen;
    const double lz = -tx / tlen;
    const double side = (i % 2 == 0) ? -lateral_offset_m : lateral_offset_m;

    GridSlotPose g{};
    g.x = double(p0.x) + lx * side;
    g.y = double(p0.y);
    g.z = double(p0.z) + lz * side;
    g.heading_rad = heading;
    g.spline_index = idx;
    slots.push_back(g);
  }
  return slots;
}

void RaceDirector::mark_dirty_lap(size_t car_index) {
  for (auto& r : racers_) {
    if (r.car_index == car_index) {
      r.dirty_lap = true;
      break;
    }
  }
}

void RaceDirector::step(std::span<const drive::Vehicle* const> vehicles, double dt) {
  if (dt <= 0.0 || racers_.empty()) return;
  race_clock_s_ += dt;

  const size_t npts = points_.size();
  for (auto& r : racers_) {
    if (r.car_index >= vehicles.size() || !vehicles[r.car_index] || r.finished || r.eliminated) continue;
    const drive::Vehicle& v = *vehicles[r.car_index];
    r.current_lap_s += dt;
    r.total_race_s += dt;

    // Wall impact marks lap dirty (FM3/FM4 clean-lap rule).
    if (v.strongest_body_contact().force > rules_.wall_hit_dirty_force_n) {
      r.dirty_lap = true;
    }

    // Drift scoring: speed * slip angle while sliding cleanly on track.
    if (rules_.mode == RaceModeKind::kDrift) {
      const double spd = std::fabs(v.speed());
      const drive::Vec3 fwd = drive::rotate(v.orientation(), {0.0, 0.0, 1.0});
      const drive::Vec3 vel = v.velocity();
      const double vlen = std::hypot(vel.x, vel.z);
      if (spd > 6.0 && vlen > 6.0) {
        const double cos_a = std::clamp((fwd.x * vel.x + fwd.z * vel.z) / vlen, -1.0, 1.0);
        const double slip_deg = std::acos(cos_a) * (180.0 / 3.14159265358979323846);
        if (slip_deg > 10.0 && slip_deg < 78.0) {
          r.drift_points += spd * slip_deg * 0.45 * dt;
        }
      }
    }

    // Drag mode distance timing.
    if (rules_.mode == RaceModeKind::kDrag) {
      const double spd = std::fabs(v.speed());
      if (r.drag_reaction_s == 0.0 && spd > 0.3) r.drag_reaction_s = race_clock_s_;
      r.total_distance_m += spd * dt;
      if (r.total_distance_m >= rules_.drag_distance_m) r.finished = true;
      continue;
    }

    if (npts < 2) {
      r.total_distance_m += std::fabs(v.speed()) * dt;
      continue;
    }

    // Find closest spline point locally around previous cursor (falling back to global scan if needed).
    const drive::Vec3 pos = v.position();
    size_t best_i = r.spline_index % npts;
    double best_d2 = 1e30;
    const size_t window = std::min<size_t>(npts, 48);
    for (size_t k = 0; k < window; ++k) {
      const size_t idx = (r.spline_index + npts - window / 4 + k) % npts;
      const double dx = double(points_[idx].x) - pos.x;
      const double dz = double(points_[idx].z) - pos.z;
      const double d2 = dx * dx + dz * dz;
      if (d2 < best_d2) {
        best_d2 = d2;
        best_i = idx;
      }
    }
    if (best_d2 > 40.0 * 40.0) {
      for (size_t idx = 0; idx < npts; ++idx) {
        const double dx = double(points_[idx].x) - pos.x;
        const double dz = double(points_[idx].z) - pos.z;
        const double d2 = dx * dx + dz * dz;
        if (d2 < best_d2) {
          best_d2 = d2;
          best_i = idx;
        }
      }
    }

    // Check off-track dirty-lap excursion beyond road half-width + margin.
    const double hw = std::max(3.0, double(points_[best_i].half_width()));
    if (std::sqrt(best_d2) > hw + rules_.off_track_margin_m) {
      r.dirty_lap = true;
    }

    const double prev_s = r.lap_distance_m;
    const double new_s = cum_s_[best_i];
    if (closed_ && prev_s > lap_length_m_ * 0.72 && new_s < lap_length_m_ * 0.28) {
      // Completed a full lap!
      if (!r.dirty_lap && (r.best_lap_s <= 0.0 || r.current_lap_s < r.best_lap_s)) {
        r.best_lap_s = r.current_lap_s;
      }
      r.current_lap_s = 0.0;
      r.dirty_lap = false;
      ++r.lap;
      if (rules_.mode == RaceModeKind::kCircuitRace && r.lap > rules_.total_laps) {
        r.finished = true;
      }
    } else if (!closed_ && new_s >= lap_length_m_ - 15.0) {
      r.finished = true;
    }

    r.spline_index = best_i;
    r.lap_distance_m = new_s;
    r.total_distance_m = double(r.lap - 1) * lap_length_m_ + new_s;
  }

  // Sort standings descending by race progress (or drift points in Drift mode).
  std::vector<size_t> order(racers_.size());
  std::iota(order.begin(), order.end(), 0);
  std::sort(order.begin(), order.end(), [&](size_t a, size_t b) {
    if (rules_.mode == RaceModeKind::kDrift) return racers_[a].drift_points > racers_[b].drift_points;
    if (racers_[a].finished != racers_[b].finished) return racers_[a].finished;
    if (racers_[a].finished && racers_[b].finished) return racers_[a].total_race_s < racers_[b].total_race_s;
    return racers_[a].total_distance_m > racers_[b].total_distance_m;
  });
  for (size_t pos = 0; pos < order.size(); ++pos) {
    racers_[order[pos]].position = uint32_t(pos + 1);
  }
}

const RacerProgress* RaceDirector::racer(size_t car_index) const {
  for (const auto& r : racers_) {
    if (r.car_index == car_index) return &r;
  }
  return nullptr;
}

bool RaceDirector::all_finished() const {
  if (racers_.empty()) return false;
  for (const auto& r : racers_) {
    if (!r.finished && !r.eliminated) return false;
  }
  return true;
}

// ---- UnifiedSplineAiBrain (ARCH-35) ----

UnifiedSplineAiBrain::UnifiedSplineAiBrain(const IRacingLineProvider& line_provider, AiDriverProfile profile)
    : points_(line_provider.ai_line().points),
      closed_(line_provider.is_closed_circuit()),
      pit_lane_(line_provider.pit_lane()),
      profile_(profile) {
  const double pace_scale = std::clamp(profile_.class_pace_scale, 0.35, 1.50);
  const double eff_skill = profile_.skill * pace_scale;
  const size_t n = points_.size();
  target_speeds_.assign(n, 48.0 * eff_skill);
  if (n < 5) return;

  // Compute curvature-limited corner target speeds + backward braking propagation.
  constexpr double kMaxSpeed = 68.0;     // ~245 km/h cap
  constexpr double kLatGripG = 1.08 * 9.81;
  constexpr double kMaxBrakeG = 1.15 * 9.81;

  for (size_t i = 0; i < n; ++i) {
    const size_t i0 = (i + n - 3) % n;
    const size_t i2 = (i + 3) % n;
    const double ax = double(points_[i].race_x() - points_[i0].race_x());
    const double az = double(points_[i].race_z() - points_[i0].race_z());
    const double bx = double(points_[i2].race_x() - points_[i].race_x());
    const double bz = double(points_[i2].race_z() - points_[i].race_z());
    const double la = std::max(0.5, std::hypot(ax, az));
    const double lb = std::max(0.5, std::hypot(bx, bz));
    const double cross = std::fabs(ax * bz - az * bx);
    const double sin_th = std::clamp(cross / (la * lb), 0.0, 1.0);
    const double kappa = sin_th / std::max(1.0, 0.5 * (la + lb));
    const double v_corner = (kappa > 1e-4) ? std::sqrt(kLatGripG / kappa) : kMaxSpeed;
    const double min_v = 11.0 * std::min(1.0, pace_scale);
    target_speeds_[i] = std::clamp(v_corner * eff_skill, min_v, kMaxSpeed * eff_skill);
  }

  // Backward braking pass so AI brakes cleanly ahead of hairpins (e.g., Laguna Seca Corkscrew / Turn 2).
  for (int pass = 0; pass < 2; ++pass) {
    for (size_t k = n; k > 0; --k) {
      const size_t i = k - 1;
      const size_t nxt = (i + 1) % n;
      if (!closed_ && nxt == 0) continue;
      const double ds = dist_xz(points_[i], points_[nxt]);
      const double v_allow = std::sqrt(target_speeds_[nxt] * target_speeds_[nxt] + 2.0 * kMaxBrakeG * ds);
      target_speeds_[i] = std::min(target_speeds_[i], v_allow);
    }
  }
}

void UnifiedSplineAiBrain::set_field_class_tiers(std::vector<int> tiers) {
  field_class_tiers_ = std::move(tiers);
}

size_t UnifiedSplineAiBrain::find_nearest_index(const drive::Vec3& pos) const {
  const size_t n = points_.size();
  if (n == 0) return 0;
  size_t best = last_idx_ % n;
  double best_d2 = 1e30;
  const size_t win = std::min<size_t>(n, 48);
  for (size_t k = 0; k < win; ++k) {
    const size_t idx = (last_idx_ + n - win / 4 + k) % n;
    const double dx = double(points_[idx].x) - pos.x;
    const double dz = double(points_[idx].z) - pos.z;
    const double d2 = dx * dx + dz * dz;
    if (d2 < best_d2) {
      best_d2 = d2;
      best = idx;
    }
  }
  if (best_d2 > 35.0 * 35.0) {
    for (size_t idx = 0; idx < n; ++idx) {
      const double dx = double(points_[idx].x) - pos.x;
      const double dz = double(points_[idx].z) - pos.z;
      const double d2 = dx * dx + dz * dz;
      if (d2 < best_d2) {
        best_d2 = d2;
        best = idx;
      }
    }
  }
  return best;
}

drive::Input UnifiedSplineAiBrain::compute_input(size_t self_index, const drive::Vehicle& self,
                                                 std::span<const drive::Vehicle* const> field,
                                                 const drive::ConsumablesState* consumables,
                                                 drive::PitStopController* pit_ctrl, double dt) {
  drive::Input in{};
  if (points_.size() < 4) {
    in.throttle = 0.7;
    return in;
  }

  // Trigger pit stop request when tyres or fuel cross threshold and a pit lane exists.
  if (pit_ctrl && consumables && pit_lane_ && pit_lane_->valid()) {
    if (pit_ctrl->state == drive::PitState::kOnTrack &&
        (consumables->max_tyre_wear() >= profile_.pit_wear_threshold ||
         consumables->fuel_fraction() <= profile_.pit_fuel_threshold)) {
      pit_ctrl->request_pit_entry();
    }
  }

  const drive::Vec3 pos = self.position();
  const drive::Vec3 fwd = drive::rotate(self.orientation(), {0.0, 0.0, 1.0});
  const drive::Vec3 right = drive::rotate(self.orientation(), {1.0, 0.0, 0.0});
  const double spd = std::fabs(self.speed());

  last_idx_ = find_nearest_index(pos);
  last_blue_flag_ = {};

  // Multi-class awareness: faster-class cars pick an uncluttered passing lane (+2.4/-2.4 m)
  // within 45 m of slower-class traffic; slower-class cars under blue flag hold a predictable
  // yielding offset (+/-2.2 m) and gently ease throttle (~6%) when a faster class closes within 55 m.
  const int my_class_tier = (self_index < field_class_tiers_.size() && field_class_tiers_[self_index] > 0)
                                ? field_class_tiers_[self_index]
                                : profile_.race_class_tier;
  const bool multi_class_active = (my_class_tier > 0 && !field_class_tiers_.empty());

  double target_avoid = 0.0;
  double ahead_speed_cap = 1e9;
  bool blue_flag_yielding = false;
  double blue_flag_yield_m = 0.0;
  bool overtaking_slower = false;
  double overtake_lane_m = 0.0;
  double closest_slower_lon = 1e9;
  double closest_faster_dist = 1e9;

  auto is_lane_clear = [&](double cand_lat_m, size_t skip_idx) -> bool {
    for (size_t j = 0; j < field.size(); ++j) {
      if (j == self_index || j == skip_idx || !field[j]) continue;
      const drive::Vec3 dj = field[j]->position() - pos;
      const double lon_j = dj.x * fwd.x + dj.z * fwd.z;
      const double lat_j = dj.x * right.x + dj.z * right.z;
      if (lon_j > -6.0 && lon_j < 45.0 && std::fabs(lat_j - cand_lat_m) < 2.2) {
        return false;
      }
    }
    return true;
  };

  for (size_t i = 0; i < field.size(); ++i) {
    if (i == self_index || !field[i]) continue;
    const drive::Vec3 d = field[i]->position() - pos;
    const double lon = d.x * fwd.x + d.z * fwd.z;
    const double lat = d.x * right.x + d.z * right.z;

    const int peer_tier = (i < field_class_tiers_.size()) ? field_class_tiers_[i] : 0;
    bool handled_by_multiclass = false;

    if (multi_class_active && peer_tier > 0 && peer_tier != my_class_tier) {
      const double lat_window = 5.0 + 0.12 * std::fabs(lon);
      if (peer_tier < my_class_tier && lon > -4.0 && lon < 45.0 && std::fabs(lat) < lat_window) {
        // Faster class approaching slower-class traffic within 45 m.
        overtaking_slower = true;
        handled_by_multiclass = true;
        if (lon < closest_slower_lon) {
          closest_slower_lon = lon;
          // Prefer left (-2.4 m) when slower car is centered or right (matching GT2 right-hand yield),
          // otherwise pass opposite the slower car; swap sides if another car clutters the preferred lane.
          const double preferred = (lat < -0.35) ? 2.4 : -2.4;
          const double alternate = -preferred;
          if (is_lane_clear(preferred, i) || !is_lane_clear(alternate, i)) {
            overtake_lane_m = preferred;
          } else {
            overtake_lane_m = alternate;
          }
        }
        // Maintain emergency rear-end protection only if still directly nose-to-tail at close range.
        if (lon > 0.5 && lon < 7.5 && std::fabs(lat) < 2.2) {
          ahead_speed_cap = std::min(ahead_speed_cap, std::fabs(field[i]->speed()) + 1.5);
        }
      } else if (profile_.yield_under_blue_flag && peer_tier > my_class_tier && lon > -55.0 && lon < 4.0 &&
                 std::fabs(lat) < lat_window) {
        // Slower class with faster-class traffic closing within 55 m behind.
        const double peer_spd = std::fabs(field[i]->speed());
        const bool closing = (lon > -35.0) || (peer_spd > spd - 1.5);
        if (closing) {
          blue_flag_yielding = true;
          const double behind_dist = std::fabs(lon);
          if (behind_dist < closest_faster_dist) {
            closest_faster_dist = behind_dist;
            // Deterministically yield right (+2.2 m) when faster car is centered/left, or left (-2.2 m)
            // when the faster car has already committed to the right side.
            blue_flag_yield_m = (lat > 0.35) ? -2.2 : 2.2;
          }
        }
      }
    }

    if (!handled_by_multiclass && lon > 0.5 && lon < 16.0 && std::fabs(lat) < 3.4) {
      // Dynamic pack avoidance: smoothly shift lateral offset away from slower cars directly ahead.
      target_avoid += (lat >= 0.0 ? -2.6 : 2.6) * (1.0 - lon / 16.0);
      if (lon < 7.5 && std::fabs(lat) < 2.2) {
        ahead_speed_cap = std::min(ahead_speed_cap, std::fabs(field[i]->speed()) + 1.5);
      }
    }
  }

  if (blue_flag_yielding) {
    target_avoid = blue_flag_yield_m;
    last_blue_flag_.blue_flag_active = true;
    last_blue_flag_.lateral_yield_offset_m = blue_flag_yield_m;
  } else if (overtaking_slower) {
    target_avoid = overtake_lane_m;
    last_blue_flag_.overtaking_slower_class = true;
  }

  const double blend_rate = (blue_flag_yielding || overtaking_slower) ? 5.0 : 4.5;
  const double blend = std::clamp(dt * blend_rate, 0.0, 1.0);
  avoid_offset_m_ += (std::clamp(target_avoid, -3.5, 3.5) - avoid_offset_m_) * blend;

  // Lookahead point scaled with current speed (tightened slightly during active multi-class lane shifts).
  size_t look_steps = std::clamp<size_t>(size_t(5.0 + spd * 0.45), 5, 22);
  if (blue_flag_yielding || overtaking_slower) {
    look_steps = std::min<size_t>(look_steps, 12);
  }
  const size_t aim_idx =
      closed_ ? ((last_idx_ + look_steps) % points_.size()) : std::min(points_.size() - 1, last_idx_ + look_steps);
  const auto& ap = points_[aim_idx];
  const double lane_bias = std::clamp(double(ap.offset) + profile_.preferred_lane, -0.85, 0.85);
  const double tx = double(ap.x) + double(ap.lx) * lane_bias + right.x * avoid_offset_m_;
  const double tz = double(ap.z) + double(ap.lz) * lane_bias + right.z * avoid_offset_m_;

  const double dx = tx - pos.x;
  const double dz = tz - pos.z;
  const double lat_err = dx * right.x + dz * right.z;
  const double lon_err = std::max(1.0, dx * fwd.x + dz * fwd.z);
  in.steer = std::clamp(std::atan2(lat_err, lon_err) * 1.55, -0.95, 0.95);

  const double v_target = std::min(target_speeds_[aim_idx], ahead_speed_cap);
  if (spd < v_target - 1.2) {
    in.throttle = std::clamp((v_target - spd) * 0.18 + 0.35, 0.35, 1.0);
    in.brake = 0.0;
  } else if (spd > v_target + 1.5) {
    in.throttle = 0.0;
    in.brake = std::clamp((spd - v_target) * 0.14, 0.15, 0.95);
  } else {
    in.throttle = 0.30;
    in.brake = 0.0;
  }
  if (blue_flag_yielding && in.throttle > 0.0) {
    in.throttle *= 0.94;
  }
  return in;
}

}  // namespace race
