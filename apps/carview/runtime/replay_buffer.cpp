#include "runtime/replay_rewind.h"

#include <algorithm>
#include <cmath>

#include "runtime/replay_internal.h"

namespace carview {
using namespace replay_detail;
namespace {

drive::ConsumablesState blend_consumables(const drive::ConsumablesState& a, const drive::ConsumablesState& b,
                                          double alpha) {
  drive::ConsumablesState out = (alpha < 0.5) ? a : b;
  out.fuel_liters = lerp_d(a.fuel_liters, b.fuel_liters, alpha);
  out.fuel_consumed_liters = lerp_d(a.fuel_consumed_liters, b.fuel_consumed_liters, alpha);
  out.current_mass_kg = lerp_d(a.current_mass_kg, b.current_mass_kg, alpha);
  out.total_distance_m = lerp_d(a.total_distance_m, b.total_distance_m, alpha);
  for (size_t i = 0; i < drive::kWheels; ++i) {
    out.tyres[i].temp_inner_c = lerp_d(a.tyres[i].temp_inner_c, b.tyres[i].temp_inner_c, alpha);
    out.tyres[i].temp_mid_c = lerp_d(a.tyres[i].temp_mid_c, b.tyres[i].temp_mid_c, alpha);
    out.tyres[i].temp_outer_c = lerp_d(a.tyres[i].temp_outer_c, b.tyres[i].temp_outer_c, alpha);
    out.tyres[i].pressure_psi = lerp_d(a.tyres[i].pressure_psi, b.tyres[i].pressure_psi, alpha);
    out.tyres[i].wear = lerp_d(a.tyres[i].wear, b.tyres[i].wear, alpha);
    out.tyres[i].brake_temp_c = lerp_d(a.tyres[i].brake_temp_c, b.tyres[i].brake_temp_c, alpha);
    out.tyres[i].brake_glow = lerp_d(a.tyres[i].brake_glow, b.tyres[i].brake_glow, alpha);
    out.tyres[i].grip_multiplier = lerp_d(a.tyres[i].grip_multiplier, b.tyres[i].grip_multiplier, alpha);
  }
  return out;
}

RewindAuxSnapshot blend_aux_snapshot(const RewindAuxSnapshot& a, const RewindAuxSnapshot& b, double alpha) {
  RewindAuxSnapshot out = (alpha < 0.5) ? a : b;
  out.race_timer_s = lerp_d(a.race_timer_s, b.race_timer_s, alpha);
  out.skill_chain_points = lerp_d(a.skill_chain_points, b.skill_chain_points, alpha);
  out.skill_chain_multiplier = lerp_d(a.skill_chain_multiplier, b.skill_chain_multiplier, alpha);
  out.skill_chain_timer_s = lerp_d(a.skill_chain_timer_s, b.skill_chain_timer_s, alpha);
  if (a.h2h_active && b.h2h_active) {
    out.h2h_elapsed_s = lerp_d(a.h2h_elapsed_s, b.h2h_elapsed_s, alpha);
    out.h2h_distance_remaining_m = lerp_d(a.h2h_distance_remaining_m, b.h2h_distance_remaining_m, alpha);
  }
  if (a.showcase_active && b.showcase_active) {
    out.showcase_elapsed_s = lerp_d(a.showcase_elapsed_s, b.showcase_elapsed_s, alpha);
  }
  return out;
}

}  // namespace

// ===========================================================================
// 1. Multi-Car Rewind Ring Buffer & Forza Step-Back Rewind State Machine
// ===========================================================================

MultiCarRewindBuffer::MultiCarRewindBuffer(size_t max_frames)
    : max_frames_(std::clamp<size_t>(max_frames, 2u, kMaxHistoryFrames * 2u)) {}

void MultiCarRewindBuffer::set_max_frames(size_t max_frames) {
  max_frames_ = std::clamp<size_t>(max_frames, 2u, kMaxHistoryFrames * 2u);
  while (frames_.size() > max_frames_) {
    frames_.pop_front();
  }
}

void MultiCarRewindBuffer::reset() {
  frames_.clear();
  rewinding_ = false;
  flow_state_ = RewindFlowState::kInactive;
  scrub_time_s_ = 0.0;
  step_start_time_s_ = 0.0;
  step_target_time_s_ = 0.0;
  step_anim_elapsed_s_ = 0.0;
  step_anim_duration_s_ = kStepAnimDurationS;
  step_seq_ = 0u;
  settle_timer_s_ = 0.0;
  has_pre_rewind_snapshot_ = false;
  pre_rewind_snapshot_ = RewindWorldFrame{};
  preview_vehicles_.clear();
  preview_consumables_.clear();
  preview_pits_.clear();
  preview_aux_ = RewindAuxSnapshot{};
}

void MultiCarRewindBuffer::record(double sim_time_s, const std::vector<drive::Vehicle>& vehicles,
                                  const std::vector<drive::ConsumablesState>& consumables,
                                  const std::vector<drive::PitStopController>& pits, const RewindAuxSnapshot& aux) {
  if (is_rewinding_or_preview() || !std::isfinite(sim_time_s)) return;
  if (!frames_.empty() && (sim_time_s - frames_.back().sim_time_s) < (kSampleIntervalS - 1e-6)) {
    return;
  }

  RewindWorldFrame frame{};
  frame.sim_time_s = sim_time_s;
  frame.vehicles = vehicles;
  frame.consumables = consumables;
  frame.pit_controllers = pits;
  frame.aux = aux;

  if (frames_.size() >= max_frames_) {
    frames_.pop_front();
  }
  frames_.push_back(std::move(frame));
  scrub_time_s_ = sim_time_s;
}

void MultiCarRewindBuffer::evaluate_preview_at(double t_s) {
  if (frames_.empty()) return;
  const double clamped_t = std::clamp(t_s, frames_.front().sim_time_s, frames_.back().sim_time_s);

  auto it = std::lower_bound(frames_.begin(), frames_.end(), clamped_t,
                             [](const RewindWorldFrame& f, double t) { return f.sim_time_s < t; });

  size_t idx_b = static_cast<size_t>(it - frames_.begin());
  if (idx_b >= frames_.size()) idx_b = frames_.size() - 1;
  const size_t idx_a = (idx_b > 0) ? (idx_b - 1) : 0;

  const RewindWorldFrame& fa = frames_[idx_a];
  const RewindWorldFrame& fb = frames_[idx_b];
  const double seg_dt = fb.sim_time_s - fa.sim_time_s;
  const double alpha = (seg_dt > 1e-9) ? std::clamp((clamped_t - fa.sim_time_s) / seg_dt, 0.0, 1.0) : 0.0;

  preview_vehicles_ = (alpha < 0.5) ? fa.vehicles : fb.vehicles;
  const size_t shared_cars = std::min({preview_vehicles_.size(), fa.vehicles.size(), fb.vehicles.size()});
  for (size_t i = 0; i < shared_cars; ++i) {
    const drive::Vehicle::Pose blended = drive::Vehicle::blend(fa.vehicles[i].pose(), fb.vehicles[i].pose(), alpha);
    preview_vehicles_[i].set_pose(blended);
  }

  preview_consumables_ = (alpha < 0.5) ? fa.consumables : fb.consumables;
  const size_t shared_cons = std::min({preview_consumables_.size(), fa.consumables.size(), fb.consumables.size()});
  for (size_t i = 0; i < shared_cons; ++i) {
    preview_consumables_[i] = blend_consumables(fa.consumables[i], fb.consumables[i], alpha);
  }

  preview_pits_ = (alpha < 0.5) ? fa.pit_controllers : fb.pit_controllers;
  preview_aux_ = blend_aux_snapshot(fa.aux, fb.aux, alpha);
}

bool MultiCarRewindBuffer::begin_rewind() {
  if (!can_rewind()) return false;
  rewinding_ = true;
  flow_state_ = RewindFlowState::kInactive;
  scrub_time_s_ = frames_.back().sim_time_s;
  pre_rewind_snapshot_ = frames_.back();
  has_pre_rewind_snapshot_ = true;
  evaluate_preview_at(scrub_time_s_);
  return true;
}

bool MultiCarRewindBuffer::begin_rewind_step(double step_s, double anim_duration_s) {
  if (!can_rewind()) return false;
  const double step_len = (std::isfinite(step_s) && step_s > 0.05) ? step_s : kDefaultStepBackS;
  const double anim_dur =
      (std::isfinite(anim_duration_s) && anim_duration_s > 0.01) ? anim_duration_s : kStepAnimDurationS;

  if (flow_state_ == RewindFlowState::kRewindingStep) {
    return false;
  }

  if (flow_state_ == RewindFlowState::kInactive) {
    pre_rewind_snapshot_ = frames_.back();
    has_pre_rewind_snapshot_ = true;
    scrub_time_s_ = frames_.back().sim_time_s;
  } else if (scrub_time_s_ <= frames_.front().sim_time_s + 1e-6) {
    // Already rewound to the oldest frame in history.
    return false;
  }

  step_start_time_s_ = scrub_time_s_;
  step_target_time_s_ = std::max(frames_.front().sim_time_s, scrub_time_s_ - step_len);
  step_anim_elapsed_s_ = 0.0;
  step_anim_duration_s_ = anim_dur;
  rewinding_ = true;
  flow_state_ = RewindFlowState::kRewindingStep;
  ++step_seq_;
  settle_timer_s_ = 0.0;
  evaluate_preview_at(scrub_time_s_);
  return true;
}

bool MultiCarRewindBuffer::step_rewind_flow(double dt_s, std::vector<drive::Vehicle>* out_vehicles,
                                            std::vector<drive::ConsumablesState>* out_consumables,
                                            std::vector<drive::PitStopController>* out_pits,
                                            RewindAuxSnapshot* out_aux) {
  if (flow_state_ == RewindFlowState::kInactive || frames_.size() < 2) return false;

  const double clamped_dt = (std::isfinite(dt_s) && dt_s > 0.0) ? dt_s : 0.0;
  if (flow_state_ == RewindFlowState::kRewindingStep) {
    step_anim_elapsed_s_ += clamped_dt;
    const double raw_u = std::clamp(step_anim_elapsed_s_ / std::max(1e-4, step_anim_duration_s_), 0.0, 1.0);
    const double eased_u = raw_u * raw_u * (3.0 - 2.0 * raw_u);
    scrub_time_s_ = lerp_d(step_start_time_s_, step_target_time_s_, eased_u);
    if (step_anim_elapsed_s_ >= step_anim_duration_s_ - 1e-9) {
      scrub_time_s_ = step_target_time_s_;
      flow_state_ = RewindFlowState::kPausedPreview;
    }
    evaluate_preview_at(scrub_time_s_);
  }

  if (out_vehicles != nullptr) *out_vehicles = preview_vehicles_;
  if (out_consumables != nullptr) *out_consumables = preview_consumables_;
  if (out_pits != nullptr) *out_pits = preview_pits_;
  if (out_aux != nullptr) *out_aux = preview_aux_;
  return true;
}

bool MultiCarRewindBuffer::step_rewind(double dt_s, std::vector<drive::Vehicle>& vehicles,
                                       std::vector<drive::ConsumablesState>& consumables,
                                       std::vector<drive::PitStopController>& pits) {
  if (flow_state_ != RewindFlowState::kInactive) {
    return step_rewind_flow(dt_s, &vehicles, &consumables, &pits, nullptr);
  }
  if (!rewinding_ || frames_.size() < 2) return false;

  const double clamped_dt = (std::isfinite(dt_s) && dt_s > 0.0) ? dt_s : 0.0;
  scrub_time_s_ = std::max(frames_.front().sim_time_s, scrub_time_s_ - 2.0 * clamped_dt);
  evaluate_preview_at(scrub_time_s_);

  vehicles = preview_vehicles_;
  consumables = preview_consumables_;
  pits = preview_pits_;
  return rewinding_;
}

void MultiCarRewindBuffer::resume_from_rewind(std::vector<drive::Vehicle>& vehicles,
                                              std::vector<drive::ConsumablesState>& consumables,
                                              std::vector<drive::PitStopController>& pits, double& out_sim_time_s,
                                              RewindAuxSnapshot* out_aux) {
  rewinding_ = false;
  flow_state_ = RewindFlowState::kInactive;
  has_pre_rewind_snapshot_ = false;
  settle_timer_s_ = 0.35;
  if (frames_.empty()) return;

  // Pick exact snapshot at or immediately before scrub_time_s_.
  size_t idx = 0;
  for (size_t i = 0; i < frames_.size(); ++i) {
    if (frames_[i].sim_time_s <= scrub_time_s_ + 1e-6) {
      idx = i;
    } else {
      break;
    }
  }

  const RewindWorldFrame& snap = frames_[idx];
  vehicles = snap.vehicles;
  consumables = snap.consumables;
  pits = snap.pit_controllers;
  out_sim_time_s = snap.sim_time_s;
  scrub_time_s_ = snap.sim_time_s;
  if (out_aux != nullptr) *out_aux = snap.aux;

  preview_vehicles_ = snap.vehicles;
  preview_consumables_ = snap.consumables;
  preview_pits_ = snap.pit_controllers;
  preview_aux_ = snap.aux;

  // Truncate future frames after the resume point.
  if (idx + 1 < frames_.size()) {
    frames_.erase(frames_.begin() + static_cast<std::ptrdiff_t>(idx + 1), frames_.end());
  }
}

bool MultiCarRewindBuffer::confirm_resume(std::vector<drive::Vehicle>& vehicles,
                                          std::vector<drive::ConsumablesState>& consumables,
                                          std::vector<drive::PitStopController>& pits, double& out_sim_time_s,
                                          RewindAuxSnapshot* out_aux) {
  if (!is_rewinding_or_preview() || frames_.empty()) return false;
  resume_from_rewind(vehicles, consumables, pits, out_sim_time_s, out_aux);
  return true;
}

bool MultiCarRewindBuffer::confirm_resume() {
  if (!is_rewinding_or_preview() || frames_.empty()) return false;
  std::vector<drive::Vehicle> v;
  std::vector<drive::ConsumablesState> c;
  std::vector<drive::PitStopController> p;
  double t = 0.0;
  RewindAuxSnapshot aux{};
  resume_from_rewind(v, c, p, t, &aux);
  return true;
}

void MultiCarRewindBuffer::cancel_rewind(std::vector<drive::Vehicle>& vehicles,
                                         std::vector<drive::ConsumablesState>& consumables,
                                         std::vector<drive::PitStopController>& pits, double& out_sim_time_s,
                                         RewindAuxSnapshot* out_aux) {
  rewinding_ = false;
  flow_state_ = RewindFlowState::kInactive;
  settle_timer_s_ = 0.35;
  if (frames_.empty() && !has_pre_rewind_snapshot_) return;

  const RewindWorldFrame& latest = has_pre_rewind_snapshot_ ? pre_rewind_snapshot_ : frames_.back();
  vehicles = latest.vehicles;
  consumables = latest.consumables;
  pits = latest.pit_controllers;
  out_sim_time_s = latest.sim_time_s;
  scrub_time_s_ = latest.sim_time_s;
  if (out_aux != nullptr) *out_aux = latest.aux;

  preview_vehicles_ = latest.vehicles;
  preview_consumables_ = latest.consumables;
  preview_pits_ = latest.pit_controllers;
  preview_aux_ = latest.aux;
  has_pre_rewind_snapshot_ = false;
}

bool MultiCarRewindBuffer::cancel_rewind() {
  if (!is_rewinding_or_preview() || (frames_.empty() && !has_pre_rewind_snapshot_)) return false;
  std::vector<drive::Vehicle> v;
  std::vector<drive::ConsumablesState> c;
  std::vector<drive::PitStopController> p;
  double t = 0.0;
  RewindAuxSnapshot aux{};
  cancel_rewind(v, c, p, t, &aux);
  return true;
}

float MultiCarRewindBuffer::scrub_progress_01() const {
  if (frames_.empty()) return 0.0f;
  const double span = frames_.back().sim_time_s - frames_.front().sim_time_s;
  if (span <= 1e-6) return 1.0f;
  return static_cast<float>(std::clamp((scrub_time_s_ - frames_.front().sim_time_s) / span, 0.0, 1.0));
}

float MultiCarRewindBuffer::step_anim_progress_01() const {
  if (flow_state_ == RewindFlowState::kInactive) return 0.0f;
  if (flow_state_ == RewindFlowState::kPausedPreview) return 1.0f;
  return static_cast<float>(std::clamp(step_anim_elapsed_s_ / std::max(1e-4, step_anim_duration_s_), 0.0, 1.0));
}

void MultiCarRewindBuffer::tick_settle(double dt_s) {
  if (settle_timer_s_ <= 0.0 || !std::isfinite(dt_s) || dt_s <= 0.0) return;
  settle_timer_s_ = std::max(0.0, settle_timer_s_ - dt_s);
}

}  // namespace carview
