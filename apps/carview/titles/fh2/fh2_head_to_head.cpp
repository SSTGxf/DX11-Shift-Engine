#include "titles/fh2/fh2_road_director.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <utility>
#include <vector>

namespace carview {
namespace {

drive::CarParams sanitize_rival_params(const drive::CarParams& in) {
  drive::CarParams p = in;
  const bool missing_tyres =
      (p.tyre_radius[0] <= 0.05 || p.tyre_radius[1] <= 0.05 || p.tyre_radius[2] <= 0.05 || p.tyre_radius[3] <= 0.05);
  if (missing_tyres) {
    const double r = 0.32;
    p.wheel_centres = {drive::Vec3{-0.78, r, 1.30}, drive::Vec3{0.78, r, 1.30}, drive::Vec3{-0.79, r, -1.25},
                       drive::Vec3{0.79, r, -1.25}};
    p.tyre_radius = {r, r, r, r};
    p.centre_of_mass = {0.0, 0.50, 0.05};
  }
  return p;
}

double difficulty_to_ai_skill(uint8_t ai_difficulty) {
  if (ai_difficulty <= 10u) {
    return std::clamp(0.70 + 0.035 * double(ai_difficulty), 0.65, 1.05);
  }
  return std::clamp(0.65 + 0.40 * (double(std::min<uint8_t>(ai_difficulty, 100u)) / 100.0), 0.65, 1.05);
}

}  // namespace

void Fh2HeadToHeadDuel::reset() {
  active_ = false;
  finished_ = false;
  winner_ = H2hWinner::kNone;
  rival_settled_ = false;
  rival_name_.clear();
  stake_cr_ = 5000;
  ai_difficulty_ = 50;
  start_pos_ = {};
  start_heading_ = 0.0;
  finish_pos_ = {};
  finish_heading_rad_ = 0.0;
  route_pts_.clear();
  total_distance_m_ = 0.0;
  player_dist_to_finish_m_ = 0.0;
  rival_dist_to_finish_m_ = 0.0;
  player_lead_m_ = 0.0;
  elapsed_s_ = 0.0;
  step_accum_s_ = 0.0;
  rival_vehicle_.reset();
  line_provider_.reset();
  ai_brain_.reset();
}

void Fh2HeadToHeadDuel::cancel() {
  active_ = false;
  finished_ = false;
  winner_ = H2hWinner::kNone;
}

void Fh2HeadToHeadDuel::build_spline_and_brain() {
  std::vector<drive::Vec3> control;
  if (route_pts_.size() >= 2u) {
    control.reserve(route_pts_.size() + 2u);
    const double d0 =
        std::hypot(double(route_pts_.front()[0]) - start_pos_.x, double(route_pts_.front()[2]) - start_pos_.z);
    if (d0 > 8.0) control.push_back(start_pos_);
    for (const auto& p : route_pts_) {
      const drive::Vec3 v{double(p[0]), double(p[1]), double(p[2])};
      if (control.empty() || std::hypot(v.x - control.back().x, v.z - control.back().z) > 1.0) {
        control.push_back(v);
      }
    }
    const double df = std::hypot(finish_pos_.x - control.back().x, finish_pos_.z - control.back().z);
    if (df > 4.0) control.push_back(finish_pos_);
  } else {
    control.push_back(start_pos_);
    control.push_back(finish_pos_);
  }

  double route_len = 0.0;
  for (size_t i = 1; i < control.size(); ++i) {
    route_len += std::hypot(control[i].x - control[i - 1].x, control[i].z - control[i - 1].z);
  }
  total_distance_m_ = std::max(1.0, route_len);

  double fin_tx = std::sin(start_heading_);
  double fin_tz = std::cos(start_heading_);
  if (control.size() >= 2u) {
    const drive::Vec3& a = control[control.size() - 2u];
    const drive::Vec3& b = control.back();
    const double seg_len = std::hypot(b.x - a.x, b.z - a.z);
    if (seg_len > 1e-4) {
      fin_tx = (b.x - a.x) / seg_len;
      fin_tz = (b.z - a.z) / seg_len;
    }
  }
  finish_heading_rad_ = std::atan2(fin_tx, fin_tz);
  control.push_back({finish_pos_.x + fin_tx * 60.0, finish_pos_.y, finish_pos_.z + fin_tz * 60.0});

  constexpr double kStepM = 6.0;
  std::vector<drive::Vec3> dense;
  dense.reserve(size_t((route_len + 60.0) / kStepM) + 8u);
  dense.push_back(control.front());
  for (size_t i = 1; i < control.size(); ++i) {
    const drive::Vec3& a = control[i - 1];
    const drive::Vec3& b = control[i];
    const double seg_len = std::hypot(b.x - a.x, b.z - a.z);
    if (seg_len < 1e-4) continue;
    const int nsub = std::max(1, static_cast<int>(std::ceil(seg_len / kStepM)));
    for (int k = 1; k <= nsub; ++k) {
      const double t = double(k) / double(nsub);
      dense.push_back({a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t});
    }
  }

  race::AiLineFile line_file{};
  line_file.version = 1;
  line_file.closed = false;
  line_file.points.reserve(dense.size());
  constexpr double kHalfWidthM = 6.0;
  for (size_t i = 0; i < dense.size(); ++i) {
    const size_t i0 = (i > 0) ? (i - 1) : 0;
    const size_t i1 = (i + 1 < dense.size()) ? (i + 1) : (dense.size() - 1);
    double tx = dense[i1].x - dense[i0].x;
    double tz = dense[i1].z - dense[i0].z;
    const double tl = std::hypot(tx, tz);
    if (tl > 1e-6) {
      tx /= tl;
      tz /= tl;
    } else {
      tx = fin_tx;
      tz = fin_tz;
    }
    race::AiLinePoint pt{};
    pt.x = static_cast<float>(dense[i].x);
    pt.y = static_cast<float>(dense[i].y);
    pt.z = static_cast<float>(dense[i].z);
    pt.lx = static_cast<float>(-tz * kHalfWidthM);
    pt.ly = 0.0f;
    pt.lz = static_cast<float>(tx * kHalfWidthM);
    pt.offset = 0.0f;
    line_file.points.push_back(pt);
  }

  race::AiDriverProfile prof{};
  prof.skill = difficulty_to_ai_skill(ai_difficulty_);
  prof.aggression = 0.65;
  prof.preferred_lane = 0.0;
  prof.yield_under_blue_flag = false;

  line_provider_ = std::make_unique<race::OwtRacingLineProvider>(std::move(line_file));
  ai_brain_ = std::make_unique<race::UnifiedSplineAiBrain>(*line_provider_, prof);
}

void Fh2HeadToHeadDuel::start(const drive::CarParams& rival_params, const drive::Vec3& start_pos, double start_heading,
                              const drive::Vec3& finish_pos, const std::vector<std::array<float, 3>>& route_pts,
                              std::string rival_name, int64_t stake_cr, uint8_t ai_difficulty) {
  reset();
  rival_name_ = std::move(rival_name);
  stake_cr_ = stake_cr;
  ai_difficulty_ = ai_difficulty;
  start_pos_ = start_pos;
  start_heading_ = start_heading;
  finish_pos_ = finish_pos;
  route_pts_ = route_pts;

  const drive::CarParams clean_params = sanitize_rival_params(rival_params);
  rival_vehicle_ = std::make_unique<drive::Vehicle>(clean_params);
  rival_vehicle_->set_ai_controls(true);
  rival_vehicle_->reset(start_pos_, start_heading_);
  rival_settled_ = false;

  build_spline_and_brain();

  const double d_start = std::hypot(start_pos_.x - finish_pos_.x, start_pos_.z - finish_pos_.z);
  player_dist_to_finish_m_ = d_start;
  rival_dist_to_finish_m_ = d_start;
  player_lead_m_ = 0.0;
  elapsed_s_ = 0.0;
  step_accum_s_ = 0.0;
  active_ = true;
  finished_ = false;
  winner_ = H2hWinner::kNone;
}

void Fh2HeadToHeadDuel::update_distances_and_finish(const drive::Vehicle& player) {
  const drive::Vec3 pp = player.position();
  const drive::Vec3 rp = rival_vehicle_->position();
  player_dist_to_finish_m_ = std::hypot(pp.x - finish_pos_.x, pp.z - finish_pos_.z);
  rival_dist_to_finish_m_ = std::hypot(rp.x - finish_pos_.x, rp.z - finish_pos_.z);
  player_lead_m_ = rival_dist_to_finish_m_ - player_dist_to_finish_m_;

  const bool player_crossed = (player_dist_to_finish_m_ <= kFinishArchRadiusM);
  const bool rival_crossed = (rival_dist_to_finish_m_ <= kFinishArchRadiusM);
  if (player_crossed && rival_crossed) {
    winner_ = (player_dist_to_finish_m_ <= rival_dist_to_finish_m_) ? H2hWinner::kPlayer : H2hWinner::kRival;
    finished_ = true;
    active_ = false;
  } else if (player_crossed) {
    winner_ = H2hWinner::kPlayer;
    finished_ = true;
    active_ = false;
  } else if (rival_crossed) {
    winner_ = H2hWinner::kRival;
    finished_ = true;
    active_ = false;
  }
}

void Fh2HeadToHeadDuel::step(double dt_s, const drive::Ground& ground, const drive::Vehicle& player) {
  if (!active_ || finished_ || !rival_vehicle_ || !ai_brain_ || dt_s <= 0.0) return;

  if (!rival_settled_) {
    rival_vehicle_->settle_on_ground(ground);
    rival_settled_ = true;
  }

  constexpr double kStep = drive::Vehicle::kStep;
  step_accum_s_ += dt_s;
  int steps = 0;
  while (step_accum_s_ + 1e-9 >= kStep && steps < 64) {
    step_accum_s_ = std::max(0.0, step_accum_s_ - kStep);
    elapsed_s_ += kStep;
    const std::array<const drive::Vehicle*, 2> field{&player, rival_vehicle_.get()};
    const drive::Input ai_in = ai_brain_->compute_input(1u, *rival_vehicle_, field, nullptr, nullptr, kStep);
    rival_vehicle_->step(ai_in, ground);
    ++steps;
    update_distances_and_finish(player);
    if (finished_) break;
  }
}

H2hSnapshot Fh2HeadToHeadDuel::capture_snapshot() const {
  H2hSnapshot snap{};
  snap.active = active_;
  snap.finished = finished_;
  snap.winner = winner_;
  snap.rival_settled = rival_settled_;
  snap.rival_name = rival_name_;
  snap.stake_cr = stake_cr_;
  snap.ai_difficulty = ai_difficulty_;
  snap.start_pos = start_pos_;
  snap.start_heading = start_heading_;
  snap.finish_pos = finish_pos_;
  snap.finish_heading_rad = finish_heading_rad_;
  snap.route_pts = route_pts_;
  snap.total_distance_m = total_distance_m_;
  snap.player_dist_to_finish_m = player_dist_to_finish_m_;
  snap.rival_dist_to_finish_m = rival_dist_to_finish_m_;
  snap.player_lead_m = player_lead_m_;
  snap.elapsed_s = elapsed_s_;
  snap.step_accum_s = step_accum_s_;
  if (rival_vehicle_) {
    snap.rival_vehicle.emplace(*rival_vehicle_);
  }
  return snap;
}

void Fh2HeadToHeadDuel::restore_snapshot(const H2hSnapshot& snap) {
  reset();
  active_ = snap.active;
  finished_ = snap.finished;
  winner_ = snap.winner;
  rival_settled_ = snap.rival_settled;
  rival_name_ = snap.rival_name;
  stake_cr_ = snap.stake_cr;
  ai_difficulty_ = snap.ai_difficulty;
  start_pos_ = snap.start_pos;
  start_heading_ = snap.start_heading;
  finish_pos_ = snap.finish_pos;
  finish_heading_rad_ = snap.finish_heading_rad;
  route_pts_ = snap.route_pts;
  total_distance_m_ = snap.total_distance_m;
  player_dist_to_finish_m_ = snap.player_dist_to_finish_m;
  rival_dist_to_finish_m_ = snap.rival_dist_to_finish_m;
  player_lead_m_ = snap.player_lead_m;
  elapsed_s_ = snap.elapsed_s;
  step_accum_s_ = snap.step_accum_s;
  if (snap.rival_vehicle.has_value()) {
    rival_vehicle_ = std::make_unique<drive::Vehicle>(*snap.rival_vehicle);
    build_spline_and_brain();
  }
}

}  // namespace carview
