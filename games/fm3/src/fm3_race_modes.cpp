#include "games/fm3/fm3_race_modes.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <locale>
#include <map>
#include <sstream>

namespace shift::games::fm3 {
namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr double kMsToMph = 2.2369362920544025;
constexpr double kGhostSampleIntervalS = 0.05;  // 20 Hz deterministic ghost sampling

drive::Quat nlerp_quat(const drive::Quat& a, const drive::Quat& b, double t) {
  double bx = b.x, by = b.y, bz = b.z, bw = b.w;
  const double dot = a.x * bx + a.y * by + a.z * bz + a.w * bw;
  if (dot < 0.0) {
    bx = -bx;
    by = -by;
    bz = -bz;
    bw = -bw;
  }
  const double inv = 1.0 - t;
  drive::Quat q{a.x * inv + bx * t, a.y * inv + by * t, a.z * inv + bz * t, a.w * inv + bw * t};
  const double len = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
  if (len > 1e-12) {
    q.x /= len;
    q.y /= len;
    q.z /= len;
    q.w /= len;
  } else {
    q = {0.0, 0.0, 0.0, 1.0};
  }
  return q;
}

double slip_angle_deg(const drive::Vehicle& v) {
  const drive::Vec3 vel = v.velocity();
  const double vlen = std::hypot(vel.x, vel.z);
  if (vlen < 0.5) return 0.0;
  const drive::Vec3 fwd = drive::rotate(v.orientation(), {0.0, 0.0, 1.0});
  const double flen = std::hypot(fwd.x, fwd.z);
  if (flen < 1e-6) return 0.0;
  const double cos_a = std::clamp((fwd.x * vel.x + fwd.z * vel.z) / (flen * vlen), -1.0, 1.0);
  return std::acos(cos_a) * (180.0 / kPi);
}

race::RaceModeKind to_director_mode(Fm3RaceMode mode) {
  switch (mode) {
    case Fm3RaceMode::kCircuitRace:
    case Fm3RaceMode::kMultiClass:
    case Fm3RaceMode::kFreePlay:
      return race::RaceModeKind::kCircuitRace;
    case Fm3RaceMode::kPointToPoint:
      return race::RaceModeKind::kPointToPoint;
    case Fm3RaceMode::kDrag:
      return race::RaceModeKind::kDrag;
    case Fm3RaceMode::kDrift:
      return race::RaceModeKind::kDrift;
    case Fm3RaceMode::kTimeTrial:
      return race::RaceModeKind::kTimeTrial;
  }
  return race::RaceModeKind::kCircuitRace;
}

}  // namespace

const char* to_string(Fm3RaceMode mode) {
  switch (mode) {
    case Fm3RaceMode::kCircuitRace:
      return "CircuitRace";
    case Fm3RaceMode::kPointToPoint:
      return "PointToPoint";
    case Fm3RaceMode::kMultiClass:
      return "MultiClass";
    case Fm3RaceMode::kDrag:
      return "Drag";
    case Fm3RaceMode::kDrift:
      return "Drift";
    case Fm3RaceMode::kTimeTrial:
      return "TimeTrial";
    case Fm3RaceMode::kFreePlay:
      return "FreePlay";
  }
  return "Unknown";
}

double drag_distance_meters(Fm3DragDistance preset) {
  switch (preset) {
    case Fm3DragDistance::kEighthMile:
      return 201.168;
    case Fm3DragDistance::kQuarterMile:
      return 402.336;
    case Fm3DragDistance::kHalfMile:
      return 804.672;
    case Fm3DragDistance::kOneMile:
      return 1609.344;
  }
  return 402.336;
}

const char* to_string(Fm3DragDistance preset) {
  switch (preset) {
    case Fm3DragDistance::kEighthMile:
      return "1/8 Mile";
    case Fm3DragDistance::kQuarterMile:
      return "1/4 Mile";
    case Fm3DragDistance::kHalfMile:
      return "1/2 Mile";
    case Fm3DragDistance::kOneMile:
      return "1 Mile";
  }
  return "1/4 Mile";
}

const char* to_string(Fm3DragLightState state) {
  switch (state) {
    case Fm3DragLightState::kPreStage:
      return "PreStage";
    case Fm3DragLightState::kStaged:
      return "Staged";
    case Fm3DragLightState::kAmber1:
      return "Amber1";
    case Fm3DragLightState::kAmber2:
      return "Amber2";
    case Fm3DragLightState::kAmber3:
      return "Amber3";
    case Fm3DragLightState::kGreen:
      return "Green";
    case Fm3DragLightState::kRedLightDq:
      return "RedLightDQ";
  }
  return "Unknown";
}

std::string serialize_ghost_lap(const Fm3GhostLap& ghost) {
  std::ostringstream os;
  os.imbue(std::locale::classic());
  os << std::fixed << std::setprecision(6);
  os << "shift-fm3-ghost 1\n";
  os << "track " << (ghost.track_id.empty() ? "unknown" : ghost.track_id) << "\n";
  os << "car_id " << ghost.car_id << "\n";
  os << "lap_time " << ghost.lap_time_s << "\n";
  os << "clean " << (ghost.clean ? 1 : 0) << "\n";
  os << "samples " << ghost.samples.size() << "\n";
  for (const auto& s : ghost.samples) {
    os << "s " << s.time_s << " " << s.pos.x << " " << s.pos.y << " " << s.pos.z << " " << s.rot.x << " " << s.rot.y
       << " " << s.rot.z << " " << s.rot.w << " " << s.speed_ms << " " << s.steer_rad << "\n";
  }
  return os.str();
}

bool parse_ghost_lap(std::string_view text, Fm3GhostLap& out, std::string* err) {
  out = Fm3GhostLap{};
  std::istringstream is{std::string(text)};
  is.imbue(std::locale::classic());
  std::string line;
  if (!std::getline(is, line)) {
    if (err) *err = "empty ghost file";
    return false;
  }
  {
    std::istringstream hdr(line);
    std::string magic;
    int version = 0;
    if (!(hdr >> magic >> version) || magic != "shift-fm3-ghost" || version != 1) {
      if (err) *err = "invalid ghost header";
      return false;
    }
  }
  while (std::getline(is, line)) {
    if (line.empty()) continue;
    std::istringstream ls(line);
    ls.imbue(std::locale::classic());
    std::string key;
    if (!(ls >> key)) continue;
    if (key == "track") {
      ls >> out.track_id;
    } else if (key == "car_id") {
      ls >> out.car_id;
    } else if (key == "lap_time") {
      ls >> out.lap_time_s;
    } else if (key == "clean") {
      int c = 1;
      ls >> c;
      out.clean = (c != 0);
    } else if (key == "samples") {
      size_t n = 0;
      ls >> n;
      out.samples.reserve(n);
    } else if (key == "s") {
      Fm3GhostSample s;
      if (ls >> s.time_s >> s.pos.x >> s.pos.y >> s.pos.z >> s.rot.x >> s.rot.y >> s.rot.z >> s.rot.w >> s.speed_ms >>
          s.steer_rad) {
        out.samples.push_back(s);
      }
    }
  }
  if (!out.valid()) {
    if (err) *err = "ghost lap missing valid lap_time or samples";
    return false;
  }
  return true;
}

bool Fm3MotorsportRaceSession::start(const race::IRacingLineProvider& line_provider, const Fm3RaceConfig& config) {
  config_ = config;
  const size_t car_count = std::clamp<size_t>(config.grid_size, 1, 16);
  handling_policy_ = drive::handling_policy_for_game("fm3");

  race::RaceRulesConfig rules;
  rules.mode = to_director_mode(config.mode);
  rules.total_laps = (config.mode == Fm3RaceMode::kTimeTrial) ? 999u : std::max<uint32_t>(1u, config.total_laps);
  rules.drag_distance_m = drag_distance_meters(config.drag_distance);
  rules.off_track_margin_m = config.off_track_margin_m;
  rules.wall_hit_dirty_force_n = config.wall_hit_dirty_force_n;

  director_.configure(line_provider, rules, car_count);
  starting_grid_ = director_.build_starting_grid(car_count);

  spline_points_ = line_provider.ai_line().points;
  lap_length_m_ = std::max(10.0, line_provider.lap_length_m());
  spline_cum_s_.assign(spline_points_.size(), 0.0);
  for (size_t i = 1; i < spline_points_.size(); ++i) {
    spline_cum_s_[i] = spline_cum_s_[i - 1] +
                       std::hypot(double(spline_points_[i].x - spline_points_[i - 1].x),
                                  double(spline_points_[i].z - spline_points_[i - 1].z));
  }

  has_pit_lane_ = (line_provider.pit_lane() != nullptr && line_provider.pit_lane()->valid());
  if (has_pit_lane_) {
    pit_lane_ = *line_provider.pit_lane();
  } else {
    pit_lane_ = race::PitLaneData{};
  }

  // Partition lap into sectors from .seg data (or 3 uniform sectors fallback).
  sector_end_indices_.clear();
  const auto segs = line_provider.sectors();
  const size_t npts = spline_points_.size();
  if (!segs.empty() && npts >= 4) {
    for (const auto& s : segs) {
      if (s.end_index > 0 && static_cast<size_t>(s.end_index) < npts) {
        if (sector_end_indices_.empty() || static_cast<size_t>(s.end_index) > sector_end_indices_.back()) {
          sector_end_indices_.push_back(static_cast<size_t>(s.end_index));
        }
      }
    }
  }
  if (sector_end_indices_.empty() && npts >= 3) {
    sector_end_indices_ = {npts / 3, (2 * npts) / 3, npts - 1};
  } else if (sector_end_indices_.empty()) {
    sector_end_indices_ = {1, 2, 3};
  }

  pit_controllers_.assign(car_count, drive::PitStopController{});

  // Multi-Class buckets.
  if (config_.car_classes.size() < car_count) {
    config_.car_classes.resize(car_count, 0);
  }
  recompute_multiclass_standings();

  // Drag state initialization.
  drag_tree_clock_s_ = 0.0;
  drag_green_time_s_ = std::max(0.1, config_.drag_tree_step_s) * 3.0;
  drag_light_ = (config_.mode == Fm3RaceMode::kDrag) ? Fm3DragLightState::kStaged : Fm3DragLightState::kGreen;
  drag_results_.assign(car_count, Fm3DragCarResult{});
  for (size_t i = 0; i < car_count; ++i) {
    drag_results_[i].car_index = i;
    drag_results_[i].light_state = drag_light_;
  }

  // Drift state initialization.
  drift_states_.assign(car_count, Fm3DriftCarState{});
  for (size_t i = 0; i < car_count; ++i) drift_states_[i].car_index = i;

  // Time Trial / Hot Lap initialization (preserves pre-loaded best_ghost_ if set for same track).
  time_trial_ = Fm3TimeTrialState{};
  time_trial_.current_sector_splits_s.assign(sector_end_indices_.size(), 0.0);
  time_trial_.sector_deltas_s.assign(sector_end_indices_.size(), 0.0);
  tt_prev_lap_ = 1;
  tt_last_lap_time_s_ = 0.0;
  tt_last_sample_t_ = -1.0;
  recording_ghost_ = Fm3GhostLap{};
  recording_ghost_.track_id = config_.track_name + "/" + config_.ribbon_name;
  recording_ghost_.car_id = config_.player_car_id;
  if (best_ghost_.track_id != recording_ghost_.track_id) {
    best_ghost_ = Fm3GhostLap{};
  }

  active_ = true;
  return true;
}

void Fm3MotorsportRaceSession::notify_wall_hit(size_t car_index) {
  if (!active_) return;
  director_.mark_dirty_lap(car_index);
  if (car_index == 0) time_trial_.current_lap_dirty = true;
  if (car_index < drift_states_.size()) {
    auto& d = drift_states_[car_index];
    if (d.current_combo_points > 0.0) {
      d.current_combo_points = 0.0;
      d.current_multiplier = 1.0;
      d.clean_straight_hold_s = 0.0;
      d.combos_cancelled += 1;
      d.last_combo_cancelled = true;
    }
  }
}

void Fm3MotorsportRaceSession::notify_off_track(size_t car_index) {
  if (!active_) return;
  director_.mark_dirty_lap(car_index);
  if (car_index == 0) time_trial_.current_lap_dirty = true;
}

void Fm3MotorsportRaceSession::request_pit_stop(size_t car_index) {
  if (car_index < pit_controllers_.size()) {
    pit_controllers_[car_index].request_pit_entry();
  }
}

void Fm3MotorsportRaceSession::set_best_ghost(Fm3GhostLap ghost) {
  best_ghost_ = std::move(ghost);
}

bool Fm3MotorsportRaceSession::sample_ghost(double lap_time_s, Fm3GhostSample& out) const {
  if (!best_ghost_.valid()) return false;
  const auto& samples = best_ghost_.samples;
  if (lap_time_s <= samples.front().time_s) {
    out = samples.front();
    return true;
  }
  if (lap_time_s >= samples.back().time_s) {
    out = samples.back();
    return true;
  }
  auto it = std::lower_bound(samples.begin(), samples.end(), lap_time_s,
                             [](const Fm3GhostSample& s, double t) { return s.time_s < t; });
  if (it == samples.begin()) {
    out = *it;
    return true;
  }
  if (it == samples.end()) {
    out = samples.back();
    return true;
  }
  const auto& b = *it;
  const auto& a = *(it - 1);
  const double span = std::max(1e-9, b.time_s - a.time_s);
  const double alpha = std::clamp((lap_time_s - a.time_s) / span, 0.0, 1.0);
  out.time_s = lap_time_s;
  out.pos = a.pos * (1.0 - alpha) + b.pos * alpha;
  out.rot = nlerp_quat(a.rot, b.rot, alpha);
  out.speed_ms = a.speed_ms + (b.speed_ms - a.speed_ms) * alpha;
  out.steer_rad = a.steer_rad + (b.steer_rad - a.steer_rad) * alpha;
  return true;
}

double Fm3MotorsportRaceSession::distance_to_racing_line(const drive::Vec3& pos) const {
  if (spline_points_.empty()) return 0.0;
  double best_d2 = 1e30;
  for (const auto& pt : spline_points_) {
    const double dx = double(pt.race_x()) - pos.x;
    const double dz = double(pt.race_z()) - pos.z;
    const double d2 = dx * dx + dz * dz;
    if (d2 < best_d2) best_d2 = d2;
  }
  return std::sqrt(best_d2);
}

void Fm3MotorsportRaceSession::recompute_multiclass_standings() {
  class_standings_.clear();
  std::map<int, std::vector<const race::RacerProgress*>> by_class;
  for (const auto& r : director_.standings()) {
    const int cls = (r.car_index < config_.car_classes.size()) ? config_.car_classes[r.car_index] : 0;
    by_class[cls].push_back(&r);
  }
  for (auto& [cls, list] : by_class) {
    std::sort(list.begin(), list.end(), [](const race::RacerProgress* a, const race::RacerProgress* b) {
      return a->position < b->position;
    });
    for (size_t i = 0; i < list.size(); ++i) {
      Fm3ClassStanding cs;
      cs.class_id = cls;
      cs.car_index = list[i]->car_index;
      cs.class_position = static_cast<uint32_t>(i + 1);
      cs.overall_position = list[i]->position;
      cs.total_distance_m = list[i]->total_distance_m;
      cs.total_race_s = list[i]->total_race_s;
      cs.finished = list[i]->finished;
      class_standings_.push_back(cs);
    }
  }
}

std::vector<Fm3ClassStanding> Fm3MotorsportRaceSession::standings_for_class(int class_id) const {
  std::vector<Fm3ClassStanding> out;
  for (const auto& cs : class_standings_) {
    if (cs.class_id == class_id) out.push_back(cs);
  }
  return out;
}

void Fm3MotorsportRaceSession::step_drag(double dt, std::span<drive::Vehicle* const> vehicles) {
  drag_tree_clock_s_ += dt;
  const double step_s = std::max(0.1, config_.drag_tree_step_s);
  if (drag_tree_clock_s_ < step_s) {
    drag_light_ = Fm3DragLightState::kAmber1;
  } else if (drag_tree_clock_s_ < 2.0 * step_s) {
    drag_light_ = Fm3DragLightState::kAmber2;
  } else if (drag_tree_clock_s_ < 3.0 * step_s) {
    drag_light_ = Fm3DragLightState::kAmber3;
  } else {
    drag_light_ = Fm3DragLightState::kGreen;
  }

  const double target_m = drag_distance_meters(config_.drag_distance);
  for (size_t i = 0; i < drag_results_.size() && i < vehicles.size(); ++i) {
    if (!vehicles[i]) continue;
    auto& dr = drag_results_[i];
    if (dr.finished || dr.red_light_dq) continue;

    const double spd = std::fabs(vehicles[i]->speed());
    if (drag_light_ != Fm3DragLightState::kGreen) {
      dr.light_state = drag_light_;
      // False start before green light triggers immediate Red-Light DQ.
      if (spd > 0.25) {
        dr.red_light_dq = true;
        dr.light_state = Fm3DragLightState::kRedLightDq;
        dr.finished = true;
      }
      continue;
    }

    dr.light_state = Fm3DragLightState::kGreen;
    const double post_green_s = std::max(0.0, drag_tree_clock_s_ - drag_green_time_s_);
    if (!dr.launched && spd > 0.25) {
      dr.launched = true;
      dr.reaction_time_s = post_green_s;
    }
    dr.distance_m += spd * dt;
    dr.elapsed_time_s = post_green_s;
    if (dr.distance_m >= target_m) {
      dr.finished = true;
      dr.trap_speed_ms = spd;
      dr.trap_speed_mph = spd * kMsToMph;
    }
  }
}

void Fm3MotorsportRaceSession::step_drift(double dt, std::span<drive::Vehicle* const> vehicles) {
  const double scalar = (config_.drift_score_scalar > 0.0) ? config_.drift_score_scalar : 1.0;
  for (size_t i = 0; i < drift_states_.size() && i < vehicles.size(); ++i) {
    if (!vehicles[i]) continue;
    const auto& v = *vehicles[i];
    auto& d = drift_states_[i];
    d.last_combo_cancelled = false;

    const double spd = std::fabs(v.speed());
    const double slip = slip_angle_deg(v);
    d.current_slip_deg = slip;

    // Wall impact or spin-out cancels active drift combo without banking.
    const bool wall_hit = v.strongest_body_contact().force > config_.wall_hit_dirty_force_n;
    const bool spin_out = (slip > 85.0 && spd > 2.0);
    if (wall_hit || spin_out) {
      if (d.current_combo_points > 0.0) {
        d.current_combo_points = 0.0;
        d.current_multiplier = 1.0;
        d.clean_straight_hold_s = 0.0;
        d.combos_cancelled += 1;
        d.last_combo_cancelled = true;
      }
      continue;
    }

    if (spd > 6.0 && slip >= 10.0 && slip <= 82.0) {
      d.clean_straight_hold_s = 0.0;
      // Racing-line proximity bonus: 1.5x on the line, scaling down to 1.0x beyond 6 m.
      const double dist_line = distance_to_racing_line(v.position());
      const double line_mult = 1.0 + 0.5 * std::clamp(1.0 - dist_line / 6.0, 0.0, 1.0);
      d.current_multiplier = line_mult * scalar;
      d.current_combo_points += spd * slip * 0.45 * d.current_multiplier * dt;
    } else if (d.current_combo_points > 0.0) {
      d.clean_straight_hold_s += dt;
      if (d.clean_straight_hold_s >= 0.5) {
        d.banked_points += d.current_combo_points;
        d.current_combo_points = 0.0;
        d.current_multiplier = 1.0;
        d.clean_straight_hold_s = 0.0;
        d.combos_banked += 1;
      }
    }

    // Bank remaining combo automatically upon finishing the race.
    if (const auto* rp = director_.racer(i); rp && rp->finished && d.current_combo_points > 0.0) {
      d.banked_points += d.current_combo_points;
      d.current_combo_points = 0.0;
      d.combos_banked += 1;
    }
  }
}

void Fm3MotorsportRaceSession::step_time_trial(double /*dt*/, std::span<drive::Vehicle* const> vehicles) {
  if (vehicles.empty() || !vehicles[0]) return;
  const drive::Vehicle& v = *vehicles[0];
  const race::RacerProgress* rp = director_.racer(0);
  if (!rp) return;

  if (rp->dirty_lap) time_trial_.current_lap_dirty = true;

  // Track .seg sector crossings and emit deltas against best lap's sector splits.
  const size_t nsec = sector_end_indices_.size();
  while (time_trial_.current_sector < nsec && rp->spline_index >= sector_end_indices_[time_trial_.current_sector]) {
    const size_t sec = time_trial_.current_sector;
    time_trial_.current_sector_splits_s[sec] = rp->current_lap_s;
    if (sec < time_trial_.best_sector_splits_s.size() && time_trial_.best_sector_splits_s[sec] > 0.0) {
      time_trial_.sector_deltas_s[sec] = rp->current_lap_s - time_trial_.best_sector_splits_s[sec];
    } else {
      time_trial_.sector_deltas_s[sec] = 0.0;
    }
    time_trial_.current_sector += 1;
  }

  // Record deterministic ghost samples at 20 Hz.
  if (tt_last_sample_t_ < 0.0 || (rp->current_lap_s - tt_last_sample_t_) >= kGhostSampleIntervalS) {
    Fm3GhostSample s;
    s.time_s = rp->current_lap_s;
    s.pos = v.position();
    s.rot = v.orientation();
    s.speed_ms = v.speed();
    s.steer_rad = v.steer_angle();
    recording_ghost_.samples.push_back(s);
    tt_last_sample_t_ = rp->current_lap_s;
  }

  // Detect lap completion.
  if (rp->lap > tt_prev_lap_) {
    const double completed_lap_s = tt_last_lap_time_s_;
    const bool was_clean = !time_trial_.current_lap_dirty;
    if (completed_lap_s > 0.1) {
      if (was_clean) {
        time_trial_.certified_clean_laps += 1;
      } else {
        time_trial_.dirty_laps += 1;
      }
      const bool beats_any = (time_trial_.best_any_lap_s <= 0.0 || completed_lap_s < time_trial_.best_any_lap_s);
      if (beats_any) time_trial_.best_any_lap_s = completed_lap_s;

      const bool beats_clean =
          was_clean && (time_trial_.best_clean_lap_s <= 0.0 || completed_lap_s < time_trial_.best_clean_lap_s);
      if (beats_clean) {
        time_trial_.best_clean_lap_s = completed_lap_s;
      }

      // Promote recorded lap to best ghost if it's a new best clean lap, or best overall when no clean ghost exists.
      const bool should_promote_ghost =
          beats_clean || (!best_ghost_.valid() && beats_any) || (best_ghost_.valid() && !best_ghost_.clean && beats_any);
      if (should_promote_ghost && !recording_ghost_.samples.empty()) {
        // Ensure exact final sample at completed_lap_s.
        Fm3GhostSample end_s;
        end_s.time_s = completed_lap_s;
        end_s.pos = v.position();
        end_s.rot = v.orientation();
        end_s.speed_ms = v.speed();
        end_s.steer_rad = v.steer_angle();
        if (recording_ghost_.samples.back().time_s < completed_lap_s - 1e-6) {
          recording_ghost_.samples.push_back(end_s);
        }
        recording_ghost_.lap_time_s = completed_lap_s;
        recording_ghost_.clean = was_clean;
        best_ghost_ = recording_ghost_;
        time_trial_.best_sector_splits_s = time_trial_.current_sector_splits_s;
      }
    }

    // Reset per-lap Time Trial & ghost recorder state for the new lap.
    tt_prev_lap_ = rp->lap;
    time_trial_.current_sector = 0;
    time_trial_.current_sector_splits_s.assign(nsec, 0.0);
    time_trial_.current_lap_dirty = false;
    recording_ghost_.samples.clear();
    recording_ghost_.lap_time_s = 0.0;
    recording_ghost_.clean = true;
    tt_last_sample_t_ = -1.0;
  }
  tt_last_lap_time_s_ = rp->current_lap_s;
}

Fm3RaceStepOutput Fm3MotorsportRaceSession::step(double dt_seconds, std::span<drive::Vehicle* const> vehicles,
                                                 std::span<drive::ConsumablesState> consumables,
                                                 const drive::MotorsportTuning* tuning) {
  Fm3RaceStepOutput out;
  if (!active_ || dt_seconds <= 0.0) return out;

  const drive::MotorsportTuning default_tuning{};
  const drive::MotorsportTuning& active_tuning = tuning ? *tuning : default_tuning;

  // 1. Step 360 Hz motorsport consumables & pit-stop controllers.
  out.pit_override_inputs.resize(vehicles.size());
  out.pit_override_active.assign(vehicles.size(), false);
  const std::span<const std::array<float, 3>> pit_in =
      has_pit_lane_ ? std::span<const std::array<float, 3>>(pit_lane_.pit_in) : std::span<const std::array<float, 3>>{};
  const std::span<const std::array<float, 3>> pit_out =
      has_pit_lane_ ? std::span<const std::array<float, 3>>(pit_lane_.pit_out)
                    : std::span<const std::array<float, 3>>{};
  for (size_t i = 0; i < vehicles.size(); ++i) {
    if (!vehicles[i]) continue;
    if (i < consumables.size()) {
      drive::step_consumables(consumables[i], *vehicles[i], active_tuning, handling_policy_, dt_seconds);
      if (i < pit_controllers_.size()) {
        drive::Input pit_in_cmd{};
        if (pit_controllers_[i].step(*vehicles[i], consumables[i], active_tuning, pit_in, pit_out, dt_seconds,
                                     pit_in_cmd)) {
          out.pit_override_active[i] = true;
          out.pit_override_inputs[i] = pit_in_cmd;
        }
      }
    }
  }

  // 2. Step mode-specific timing and RaceDirector.
  std::vector<const drive::Vehicle*> const_vehs;
  const_vehs.reserve(vehicles.size());
  for (auto* v : vehicles) const_vehs.push_back(v);

  if (config_.mode == Fm3RaceMode::kDrag) {
    step_drag(dt_seconds, vehicles);
    if (drag_light_ == Fm3DragLightState::kGreen) {
      director_.step(const_vehs, dt_seconds);
    }
  } else {
    director_.step(const_vehs, dt_seconds);
    if (config_.mode == Fm3RaceMode::kMultiClass) {
      recompute_multiclass_standings();
    } else if (config_.mode == Fm3RaceMode::kDrift) {
      step_drift(dt_seconds, vehicles);
    } else if (config_.mode == Fm3RaceMode::kTimeTrial) {
      step_time_trial(dt_seconds, vehicles);
    }
  }

  // 3. Populate step summary output.
  out.race_clock_s = (config_.mode == Fm3RaceMode::kDrag) ? drag_tree_clock_s_ : director_.race_clock_s();
  out.drag_light = drag_light_;
  if (const auto* p = director_.racer(0)) {
    out.player_position = p->position;
    out.player_lap = p->lap;
    out.player_dirty_lap = p->dirty_lap || time_trial_.current_lap_dirty;
    out.player_finished = p->finished;
    if (config_.mode == Fm3RaceMode::kTimeTrial && best_ghost_.valid()) {
      out.has_ghost_sample = sample_ghost(p->current_lap_s, out.ghost_pose);
    }
  }
  if (config_.mode == Fm3RaceMode::kDrag && !drag_results_.empty()) {
    out.player_finished = drag_results_[0].finished;
    bool all_drag_done = true;
    for (const auto& dr : drag_results_) {
      if (!dr.finished) {
        all_drag_done = false;
        break;
      }
    }
    out.all_finished = all_drag_done;
  } else {
    out.all_finished = director_.all_finished();
  }
  if (!drift_states_.empty()) {
    out.player_drift_total = drift_states_[0].total_points();
    out.player_drift_combo = drift_states_[0].current_combo_points;
  }
  return out;
}

}  // namespace shift::games::fm3
