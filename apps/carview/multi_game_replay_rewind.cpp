#include "multi_game_replay_rewind.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <sstream>

namespace carview {
namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr double kTwoPi = 2.0 * kPi;
constexpr float kPiF = 3.14159265358979323846f;
constexpr float kTwoPiF = 2.0f * kPiF;

double lerp_d(double a, double b, double t) { return a + (b - a) * t; }
float lerp_f(float a, float b, float t) { return a + (b - a) * t; }

float smoothstep_f(float x) {
  const float t = std::clamp(x, 0.0f, 1.0f);
  return t * t * (3.0f - 2.0f * t);
}

std::string lower_ascii(std::string_view s) {
  std::string out(s);
  for (char& c : out) {
    c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  }
  return out;
}

std::array<float, 4> slerp_wxyz(const std::array<float, 4>& a, const std::array<float, 4>& b, float t) {
  t = std::clamp(t, 0.0f, 1.0f);
  float cos_theta = a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3];
  const float sign = (cos_theta < 0.0f) ? -1.0f : 1.0f;
  cos_theta = std::clamp(cos_theta * sign, 0.0f, 1.0f);

  float w0 = 1.0f - t;
  float w1 = t;
  if (cos_theta < 0.9995f) {
    const float theta = std::acos(cos_theta);
    const float sin_theta = std::sin(theta);
    if (sin_theta > 1e-5f) {
      w0 = std::sin((1.0f - t) * theta) / sin_theta;
      w1 = std::sin(t * theta) / sin_theta;
    }
  }

  std::array<float, 4> q{
      a[0] * w0 + sign * b[0] * w1,
      a[1] * w0 + sign * b[1] * w1,
      a[2] * w0 + sign * b[2] * w1,
      a[3] * w0 + sign * b[3] * w1,
  };
  const float len = std::sqrt(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
  if (len > 1e-6f && std::isfinite(len)) {
    const float inv = 1.0f / len;
    return {q[0] * inv, q[1] * inv, q[2] * inv, q[3] * inv};
  }
  return {1.0f, 0.0f, 0.0f, 0.0f};
}

drive::Quat to_drive_quat(const std::array<float, 4>& wxyz) {
  const double len = std::sqrt(double(wxyz[0]) * wxyz[0] + double(wxyz[1]) * wxyz[1] +
                               double(wxyz[2]) * wxyz[2] + double(wxyz[3]) * wxyz[3]);
  if (len <= 1e-9 || !std::isfinite(len)) return {0.0, 0.0, 0.0, 1.0};
  return {double(wxyz[1]) / len, double(wxyz[2]) / len, double(wxyz[3]) / len, double(wxyz[0]) / len};
}

float wrap_pi_f(float angle) {
  if (!std::isfinite(angle)) return 0.0f;
  angle = std::fmod(angle + kPiF, kTwoPiF);
  if (angle < 0.0f) angle += kTwoPiF;
  return angle - kPiF;
}

// Lightweight polyline representation of an `IRacingLineProvider` racing line
// for projection, arc-length evaluation, curvature estimation, and pit generation.
struct SampledPolyline {
  struct Pt {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    double cx = 0.0;
    double cy = 0.0;
    double cz = 0.0;
    double half_width = 6.0;
    double s = 0.0;
  };

  std::vector<Pt> pts;
  bool closed = false;
  double total_length = 0.0;

  static SampledPolyline build(const race::IRacingLineProvider& provider) {
    SampledPolyline out;
    const auto& ai = provider.ai_line();
    const size_t n = ai.points.size();
    if (n < 2) return out;

    out.closed = provider.is_closed_circuit() || ai.closed;
    out.pts.reserve(n);

    double s = 0.0;
    for (size_t i = 0; i < n; ++i) {
      const auto& p = ai.points[i];
      const double rx = double(p.race_x());
      const double ry = double(p.race_y());
      const double rz = double(p.race_z());
      if (!out.pts.empty()) {
        const double ds = std::hypot(rx - out.pts.back().x, rz - out.pts.back().z);
        if (ds < 1e-4) continue;
        s += ds;
      }
      Pt pt{};
      pt.x = rx;
      pt.y = ry;
      pt.z = rz;
      pt.cx = double(p.x);
      pt.cy = double(p.y);
      pt.cz = double(p.z);
      const float hw = p.half_width();
      pt.half_width = (std::isfinite(hw) && hw > 1.0f) ? double(hw) : 6.0;
      pt.s = s;
      out.pts.push_back(pt);
    }

    if (out.pts.size() < 2) {
      out.pts.clear();
      return out;
    }

    out.total_length = out.pts.back().s;
    if (out.closed) {
      const double close_ds =
          std::hypot(out.pts.front().x - out.pts.back().x, out.pts.front().z - out.pts.back().z);
      if (close_ds > 1e-4) {
        out.total_length += close_ds;
      }
    }
    return out;
  }

  bool empty() const { return pts.size() < 2 || total_length <= 1e-4; }

  double normalize_s(double s) const {
    if (total_length <= 1e-6) return 0.0;
    if (closed) {
      s = std::fmod(s, total_length);
      if (s < 0.0) s += total_length;
      return s;
    }
    return std::clamp(s, 0.0, total_length);
  }

  struct Eval {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    double cx = 0.0;
    double cy = 0.0;
    double cz = 0.0;
    double tx = 0.0;
    double tz = 1.0;
    double half_width = 6.0;
  };

  Eval evaluate(double raw_s) const {
    Eval e{};
    if (empty()) return e;
    const double s = normalize_s(raw_s);
    const size_t n = pts.size();

    size_t i0 = 0;
    size_t i1 = 1;
    double seg_t = 0.0;

    if (s >= pts.back().s) {
      if (closed && total_length > pts.back().s + 1e-6) {
        i0 = n - 1;
        i1 = 0;
        seg_t = std::clamp((s - pts.back().s) / (total_length - pts.back().s), 0.0, 1.0);
      } else {
        i0 = n - 2;
        i1 = n - 1;
        seg_t = 1.0;
      }
    } else {
      auto it = std::upper_bound(pts.begin(), pts.end(), s,
                                 [](double val, const Pt& pt) { return val < pt.s; });
      if (it == pts.begin()) {
        i0 = 0;
        i1 = 1;
        seg_t = 0.0;
      } else {
        i1 = static_cast<size_t>(it - pts.begin());
        i0 = i1 - 1;
        const double denom = pts[i1].s - pts[i0].s;
        seg_t = (denom > 1e-9) ? std::clamp((s - pts[i0].s) / denom, 0.0, 1.0) : 0.0;
      }
    }

    const Pt& a = pts[i0];
    const Pt& b = pts[i1];
    e.x = lerp_d(a.x, b.x, seg_t);
    e.y = lerp_d(a.y, b.y, seg_t);
    e.z = lerp_d(a.z, b.z, seg_t);
    e.cx = lerp_d(a.cx, b.cx, seg_t);
    e.cy = lerp_d(a.cy, b.cy, seg_t);
    e.cz = lerp_d(a.cz, b.cz, seg_t);
    e.half_width = lerp_d(a.half_width, b.half_width, seg_t);

    const double dx = b.x - a.x;
    const double dz = b.z - a.z;
    const double len = std::hypot(dx, dz);
    if (len > 1e-9) {
      e.tx = dx / len;
      e.tz = dz / len;
    } else {
      e.tx = 0.0;
      e.tz = 1.0;
    }
    return e;
  }

  // Signed horizontal curvature (1/m): positive when turning right (+X when facing +Z).
  double curvature_at(double raw_s, double chord_m = 8.0) const {
    if (empty()) return 0.0;
    const double chord = std::min(chord_m, std::max(1.5, total_length * 0.15));
    const double s_mid = normalize_s(raw_s);
    const double s_prev = closed ? normalize_s(s_mid - chord) : std::max(0.0, s_mid - chord);
    const double s_next = closed ? normalize_s(s_mid + chord) : std::min(total_length, s_mid + chord);
    if (!closed && (s_mid - s_prev < 0.5 || s_next - s_mid < 0.5)) return 0.0;

    const Eval a = evaluate(s_prev);
    const Eval b = evaluate(s_mid);
    const Eval c = evaluate(s_next);

    const double ax = a.x - b.x;
    const double az = a.z - b.z;
    const double bx = c.x - b.x;
    const double bz = c.z - b.z;
    const double la = std::hypot(ax, az);
    const double lb = std::hypot(bx, bz);
    const double lc = std::hypot(c.x - a.x, c.z - a.z);
    const double denom = la * lb * lc;
    if (denom <= 1e-6) return 0.0;
    const double cross2 = ax * bz - az * bx;
    return (2.0 * cross2) / denom;
  }

  double project_xz(double x, double z) const {
    if (empty()) return 0.0;
    const size_t n = pts.size();
    const size_t seg_count = closed ? n : (n - 1);
    double best_d2 = std::numeric_limits<double>::max();
    double best_s = 0.0;

    for (size_t i = 0; i < seg_count; ++i) {
      const size_t j = (i + 1) % n;
      const double ax = pts[i].x;
      const double az = pts[i].z;
      const double dx = pts[j].x - ax;
      const double dz = pts[j].z - az;
      const double len2 = dx * dx + dz * dz;
      double t = 0.0;
      if (len2 > 1e-12) {
        t = std::clamp(((x - ax) * dx + (z - az) * dz) / len2, 0.0, 1.0);
      }
      const double px = ax + dx * t;
      const double pz = az + dz * t;
      const double ex = x - px;
      const double ez = z - pz;
      const double d2 = ex * ex + ez * ez;
      if (d2 < best_d2) {
        best_d2 = d2;
        const double seg_len = (j == 0) ? (total_length - pts[i].s) : (pts[j].s - pts[i].s);
        best_s = pts[i].s + seg_len * t;
      }
    }
    return normalize_s(best_s);
  }
};

drive::ConsumablesState blend_consumables(const drive::ConsumablesState& a,
                                          const drive::ConsumablesState& b, double alpha) {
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

bool parse_float_str(std::string_view s, float& out) {
  size_t i = 0;
  while (i < s.size() && std::isspace(static_cast<unsigned char>(s[i]))) ++i;
  if (i >= s.size()) return false;
  std::string tmp(s.substr(i));
  char* endp = nullptr;
  const float v = std::strtof(tmp.c_str(), &endp);
  if (endp == tmp.c_str() || !std::isfinite(v)) return false;
  out = v;
  return true;
}

bool parse_vec3_str(std::string_view s, std::array<float, 3>& out) {
  std::string cleaned(s);
  for (char& c : cleaned) {
    if (c == ',' || c == ';' || c == '(' || c == ')') c = ' ';
  }
  std::istringstream iss(cleaned);
  float x = 0.0f, y = 0.0f, z = 0.0f;
  if (!(iss >> x >> y >> z)) return false;
  if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z)) return false;
  out = {x, y, z};
  return true;
}

// Extracts attribute value (case-insensitive name) from an XML open tag string.
bool extract_xml_attr(std::string_view tag_text, std::string_view attr_lower, std::string& out_val) {
  const std::string low = lower_ascii(tag_text);
  size_t pos = 0;
  while (pos < low.size()) {
    const size_t found = low.find(attr_lower, pos);
    if (found == std::string::npos) return false;
    const bool left_ok = (found == 0) || std::isspace(static_cast<unsigned char>(low[found - 1])) ||
                         low[found - 1] == '<';
    size_t after = found + attr_lower.size();
    while (after < low.size() && std::isspace(static_cast<unsigned char>(low[after]))) ++after;
    if (left_ok && after < low.size() && low[after] == '=') {
      ++after;
      while (after < low.size() && std::isspace(static_cast<unsigned char>(low[after]))) ++after;
      if (after < tag_text.size() && (tag_text[after] == '"' || tag_text[after] == '\'')) {
        const char quote = tag_text[after++];
        const size_t endq = tag_text.find(quote, after);
        if (endq != std::string_view::npos) {
          out_val = std::string(tag_text.substr(after, endq - after));
          return true;
        }
      }
    }
    pos = found + attr_lower.size();
  }
  return false;
}

// Extracts text body of a child element `<Name>body</Name>` (case-insensitive).
bool extract_xml_child_text(std::string_view block, std::string_view child_lower, std::string& out_body,
                            std::string& out_open_tag) {
  const std::string low = lower_ascii(block);
  const std::string open_prefix = "<" + std::string(child_lower);
  size_t pos = 0;
  while (pos < low.size()) {
    const size_t start = low.find(open_prefix, pos);
    if (start == std::string::npos) return false;
    const size_t after = start + open_prefix.size();
    if (after >= low.size()) return false;
    const char next_ch = low[after];
    if (next_ch != '>' && next_ch != '/' && !std::isspace(static_cast<unsigned char>(next_ch))) {
      pos = after;
      continue;
    }
    const size_t gt = low.find('>', after);
    if (gt == std::string::npos) return false;
    out_open_tag = std::string(block.substr(start, gt - start + 1));
    if (gt > start && low[gt - 1] == '/') {
      out_body.clear();
      return true;
    }
    const std::string close_tag = "</" + std::string(child_lower) + ">";
    const size_t close_pos = low.find(close_tag, gt + 1);
    if (close_pos == std::string::npos) {
      out_body.clear();
      return true;
    }
    out_body = std::string(block.substr(gt + 1, close_pos - (gt + 1)));
    return true;
  }
  return false;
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

// ===========================================================================
// 2. Replay Director & Trackside TV Broadcast Cameras
// ===========================================================================

const char* replay_camera_mode_name(ReplayCameraMode mode) {
  switch (mode) {
    case ReplayCameraMode::kTvBroadcast: return "TV Broadcast";
    case ReplayCameraMode::kChase: return "Chase";
    case ReplayCameraMode::kOrbit: return "Orbit";
    case ReplayCameraMode::kCockpit: return "Cockpit";
    case ReplayCameraMode::kBumper: return "Bumper";
  }
  return "TV Broadcast";
}

ReplayCarPose capture_replay_car_pose(const drive::Vehicle& vehicle) {
  ReplayCarPose p{};
  const drive::Vec3 pos = vehicle.position();
  const drive::Quat rot = vehicle.orientation();
  p.pos = {static_cast<float>(pos.x), static_cast<float>(pos.y), static_cast<float>(pos.z)};
  p.ori_wxyz = {static_cast<float>(rot.w), static_cast<float>(rot.x), static_cast<float>(rot.y),
                static_cast<float>(rot.z)};
  p.speed_mps = static_cast<float>(vehicle.speed());
  p.steer_rad = static_cast<float>(vehicle.steer_angle());
  p.wheel_spin_rad = static_cast<float>(vehicle.wheels()[0].spin);
  p.throttle = static_cast<float>(vehicle.applied_throttle());
  p.brake = static_cast<float>(vehicle.shaped_input().brake);
  p.gear = vehicle.gear();
  p.rpm = static_cast<float>(vehicle.rpm());
  return p;
}

std::vector<TracksideCameraPod> MultiGameReplayDirector::build_trackside_tv_cameras(
    const race::IRacingLineProvider& line, float interval_m) {
  std::vector<TracksideCameraPod> pods;
  const SampledPolyline poly = SampledPolyline::build(line);
  if (poly.empty()) return pods;

  const float clamped_interval = std::max(25.0f, interval_m);
  const float total_len = static_cast<float>(poly.total_length);
  const int count = std::max(1, static_cast<int>(std::floor(total_len / clamped_interval + 0.5f)));
  const float step = total_len / static_cast<float>(count);

  pods.reserve(static_cast<size_t>(count));
  int last_side = -1;

  for (int i = 0; i < count; ++i) {
    const float trigger_s = static_cast<float>(i) * step;
    const double pod_s = poly.normalize_s(double(trigger_s) + 0.35 * double(step));
    const auto ev = poly.evaluate(pod_s);
    const double kappa = poly.curvature_at(pod_s, 10.0);

    // Place on the outside of pronounced corners; otherwise alternate left/right along straights.
    int side_right = -last_side;
    if (std::fabs(kappa) > 0.0025) {
      side_right = (kappa > 0.0) ? -1 : 1;
    }
    last_side = side_right;

    // Horizontal right vector for tangent (tx, 0, tz) in (+X right, +Y up, +Z forward) frame.
    const float rx = static_cast<float>(ev.tz);
    const float rz = static_cast<float>(-ev.tx);
    const float lateral_offset =
        std::clamp(static_cast<float>(ev.half_width) + 6.5f, 12.0f, 18.0f);
    // Vary pod elevation naturally between +5.5 m and +9.0 m for broadcast variety.
    const float elev = 5.5f + 1.75f * static_cast<float>(i % 3);  // 5.5, 7.25, 9.0 m

    TracksideCameraPod pod{};
    pod.pos = {
        static_cast<float>(ev.x) + rx * (static_cast<float>(side_right) * lateral_offset),
        static_cast<float>(ev.y) + elev,
        static_cast<float>(ev.z) + rz * (static_cast<float>(side_right) * lateral_offset),
    };
    pod.trigger_s_m = trigger_s;
    pod.min_fov_deg = 22.0f;
    pod.max_fov_deg = 50.0f;
    pods.push_back(pod);
  }

  return pods;
}

std::vector<TracksideCameraPod> MultiGameReplayDirector::parse_track_seg_cams_xml(std::string_view xml) {
  std::vector<TracksideCameraPod> pods;
  if (xml.empty()) return pods;

  const std::string low = lower_ascii(xml);
  constexpr std::array<std::string_view, 5> kCamTags = {
      "tracksegcam", "trackcamera", "segcam", "camera", "cam",
  };

  size_t pos = 0;
  while (pos < low.size()) {
    const size_t lt = low.find('<', pos);
    if (lt == std::string::npos) break;
    if (lt + 1 >= low.size()) break;
    if (low[lt + 1] == '/' || low[lt + 1] == '!' || low[lt + 1] == '?') {
      pos = lt + 2;
      continue;
    }

    size_t name_end = lt + 1;
    while (name_end < low.size() &&
           (std::isalnum(static_cast<unsigned char>(low[name_end])) || low[name_end] == '_' ||
            low[name_end] == '-')) {
      ++name_end;
    }
    const std::string_view tag_name(low.data() + lt + 1, name_end - (lt + 1));

    bool is_cam_tag = false;
    for (const auto& candidate : kCamTags) {
      if (tag_name == candidate) {
        is_cam_tag = true;
        break;
      }
    }
    if (!is_cam_tag) {
      pos = name_end;
      continue;
    }

    const size_t gt = low.find('>', name_end);
    if (gt == std::string::npos) break;

    const bool self_closing = (gt > lt && low[gt - 1] == '/');
    const std::string_view open_tag = xml.substr(lt, gt - lt + 1);
    std::string_view body{};
    size_t next_pos = gt + 1;

    if (!self_closing) {
      const std::string close_seq = "</" + std::string(tag_name) + ">";
      const size_t close_idx = low.find(close_seq, gt + 1);
      if (close_idx != std::string::npos) {
        body = xml.substr(gt + 1, close_idx - (gt + 1));
        next_pos = close_idx + close_seq.size();
      }
    }

    TracksideCameraPod pod{};
    bool has_x = false, has_y = false, has_z = false;
    std::string val;

    // 1. Parse position from open tag attributes.
    if (extract_xml_attr(open_tag, "pos", val) || extract_xml_attr(open_tag, "position", val)) {
      if (parse_vec3_str(val, pod.pos)) {
        has_x = has_y = has_z = true;
      }
    }
    if (!has_x && (extract_xml_attr(open_tag, "x", val) || extract_xml_attr(open_tag, "posx", val))) {
      has_x = parse_float_str(val, pod.pos[0]);
    }
    if (!has_y && (extract_xml_attr(open_tag, "y", val) || extract_xml_attr(open_tag, "posy", val))) {
      has_y = parse_float_str(val, pod.pos[1]);
    }
    if (!has_z && (extract_xml_attr(open_tag, "z", val) || extract_xml_attr(open_tag, "posz", val))) {
      has_z = parse_float_str(val, pod.pos[2]);
    }

    // 2. Parse trigger_s and FOV from open tag attributes.
    for (const std::string_view k :
         {"trigger_s_m", "trigger_s", "triggerdist", "startdist", "segmentstart", "start_s", "s"}) {
      if (extract_xml_attr(open_tag, k, val)) {
        if (parse_float_str(val, pod.trigger_s_m)) break;
      }
    }
    for (const std::string_view k : {"min_fov_deg", "min_fov", "minfov", "fovmin", "fov_min"}) {
      if (extract_xml_attr(open_tag, k, val)) {
        if (parse_float_str(val, pod.min_fov_deg)) break;
      }
    }
    for (const std::string_view k : {"max_fov_deg", "max_fov", "maxfov", "fovmax", "fov_max"}) {
      if (extract_xml_attr(open_tag, k, val)) {
        if (parse_float_str(val, pod.max_fov_deg)) break;
      }
    }

    // 3. Parse child elements when present.
    if (!body.empty()) {
      std::string child_body, child_open;
      if (!(has_x && has_y && has_z)) {
        if (extract_xml_child_text(body, "position", child_body, child_open) ||
            extract_xml_child_text(body, "pos", child_body, child_open)) {
          if (!child_body.empty() && parse_vec3_str(child_body, pod.pos)) {
            has_x = has_y = has_z = true;
          } else {
            if (extract_xml_attr(child_open, "x", val)) has_x = parse_float_str(val, pod.pos[0]);
            if (extract_xml_attr(child_open, "y", val)) has_y = parse_float_str(val, pod.pos[1]);
            if (extract_xml_attr(child_open, "z", val)) has_z = parse_float_str(val, pod.pos[2]);
          }
        }
        if (!has_x && extract_xml_child_text(body, "x", child_body, child_open)) {
          has_x = parse_float_str(child_body, pod.pos[0]);
        }
        if (!has_y && extract_xml_child_text(body, "y", child_body, child_open)) {
          has_y = parse_float_str(child_body, pod.pos[1]);
        }
        if (!has_z && extract_xml_child_text(body, "z", child_body, child_open)) {
          has_z = parse_float_str(child_body, pod.pos[2]);
        }
      }

      for (const std::string_view k : {"trigger_s_m", "trigger_s", "triggerdist", "startdist", "segmentstart"}) {
        if (extract_xml_child_text(body, k, child_body, child_open)) {
          if (parse_float_str(child_body, pod.trigger_s_m)) break;
        }
      }
      for (const std::string_view k : {"min_fov_deg", "min_fov", "minfov", "fovmin"}) {
        if (extract_xml_child_text(body, k, child_body, child_open)) {
          if (parse_float_str(child_body, pod.min_fov_deg)) break;
        }
      }
      for (const std::string_view k : {"max_fov_deg", "max_fov", "maxfov", "fovmax"}) {
        if (extract_xml_child_text(body, k, child_body, child_open)) {
          if (parse_float_str(child_body, pod.max_fov_deg)) break;
        }
      }
    }

    if (has_x && has_y && has_z) {
      pod.min_fov_deg = std::clamp(pod.min_fov_deg, 10.0f, 85.0f);
      pod.max_fov_deg = std::clamp(pod.max_fov_deg, pod.min_fov_deg, 95.0f);
      if (!std::isfinite(pod.trigger_s_m)) pod.trigger_s_m = 0.0f;
      pods.push_back(pod);
    }

    pos = next_pos;
  }

  std::stable_sort(pods.begin(), pods.end(), [](const TracksideCameraPod& a, const TracksideCameraPod& b) {
    return a.trigger_s_m < b.trigger_s_m;
  });
  return pods;
}

void MultiGameReplayDirector::reset() {
  frames_.clear();
  active_ = false;
  paused_ = false;
  speed_ = 1.0f;
  playback_time_s_ = 0.0;
  camera_mode_ = ReplayCameraMode::kTvBroadcast;
  focus_car_ = 0;
}

void MultiGameReplayDirector::set_track_cameras(std::vector<TracksideCameraPod> pods) {
  tv_pods_ = std::move(pods);
  std::stable_sort(tv_pods_.begin(), tv_pods_.end(),
                   [](const TracksideCameraPod& a, const TracksideCameraPod& b) {
                     return a.trigger_s_m < b.trigger_s_m;
                   });
}

void MultiGameReplayDirector::set_lap_length(float lap_length_m) {
  lap_length_m_ = (std::isfinite(lap_length_m) && lap_length_m > 0.0f) ? lap_length_m : 0.0f;
}

void MultiGameReplayDirector::record_frame(double time_s, const std::vector<ReplayCarPose>& cars) {
  if (active_ || !std::isfinite(time_s)) return;
  if (!frames_.empty() && (time_s - frames_.back().time_s) < (kSampleIntervalS - 1e-6)) {
    return;
  }

  ReplayFrame f{};
  f.time_s = time_s;
  f.cars = cars;

  if (frames_.size() >= kMaxFrames) {
    frames_.pop_front();
  }
  frames_.push_back(std::move(f));
}

void MultiGameReplayDirector::record_frame(double time_s, const std::vector<drive::Vehicle>& vehicles) {
  if (active_ || !std::isfinite(time_s)) return;
  if (!frames_.empty() && (time_s - frames_.back().time_s) < (kSampleIntervalS - 1e-6)) {
    return;
  }

  std::vector<ReplayCarPose> poses;
  poses.reserve(vehicles.size());
  for (const auto& v : vehicles) {
    poses.push_back(capture_replay_car_pose(v));
  }
  record_frame(time_s, poses);
}

bool MultiGameReplayDirector::enter_replay() {
  if (frames_.empty()) return false;
  active_ = true;
  paused_ = false;
  speed_ = 1.0f;
  playback_time_s_ = frames_.front().time_s;
  return true;
}

void MultiGameReplayDirector::exit_replay() {
  active_ = false;
  paused_ = false;
}

void MultiGameReplayDirector::set_speed(float speed) {
  if (!std::isfinite(speed)) return;
  speed_ = std::clamp(speed, -2.0f, 2.0f);
}

void MultiGameReplayDirector::scrub_to_normalized(float t01) {
  if (frames_.empty()) return;
  const float u = std::isfinite(t01) ? std::clamp(t01, 0.0f, 1.0f) : 0.0f;
  const double start = frames_.front().time_s;
  const double end = frames_.back().time_s;
  playback_time_s_ = start + double(u) * (end - start);
}

float MultiGameReplayDirector::normalized_time_01() const {
  if (frames_.size() < 2) return 0.0f;
  const double span = frames_.back().time_s - frames_.front().time_s;
  if (span <= 1e-9) return 0.0f;
  return static_cast<float>(std::clamp((playback_time_s_ - frames_.front().time_s) / span, 0.0, 1.0));
}

void MultiGameReplayDirector::set_camera_mode(ReplayCameraMode mode) {
  const int raw = static_cast<int>(mode);
  if (raw >= 0 && raw <= 4) {
    camera_mode_ = mode;
  }
}

void MultiGameReplayDirector::cycle_camera(int delta) {
  constexpr int kCount = 5;
  int idx = (static_cast<int>(camera_mode_) + delta) % kCount;
  if (idx < 0) idx += kCount;
  camera_mode_ = static_cast<ReplayCameraMode>(idx);
}

void MultiGameReplayDirector::add_orbit(float dyaw, float dpitch, float dzoom) {
  if (std::isfinite(dyaw)) orbit_yaw_ = wrap_pi_f(orbit_yaw_ + dyaw);
  if (std::isfinite(dpitch)) orbit_pitch_ = std::clamp(orbit_pitch_ + dpitch, 0.05f, 1.25f);
  if (std::isfinite(dzoom)) orbit_distance_ = std::clamp(orbit_distance_ + dzoom, 2.8f, 18.0f);
}

void MultiGameReplayDirector::step(double dt_s) {
  if (!active_ || paused_ || frames_.size() < 2) return;
  if (!std::isfinite(dt_s) || dt_s <= 0.0) return;

  playback_time_s_ += dt_s * double(speed_);
  playback_time_s_ = std::clamp(playback_time_s_, frames_.front().time_s, frames_.back().time_s);
}

std::vector<ReplayCarPose> MultiGameReplayDirector::evaluate_cars() const {
  if (frames_.empty()) return {};
  if (frames_.size() == 1) return frames_.front().cars;

  const double t = std::clamp(playback_time_s_, frames_.front().time_s, frames_.back().time_s);
  auto it = std::lower_bound(frames_.begin(), frames_.end(), t,
                             [](const ReplayFrame& f, double val) { return f.time_s < val; });

  size_t idx_b = static_cast<size_t>(it - frames_.begin());
  if (idx_b >= frames_.size()) idx_b = frames_.size() - 1;
  const size_t idx_a = (idx_b > 0) ? (idx_b - 1) : 0;

  const ReplayFrame& fa = frames_[idx_a];
  const ReplayFrame& fb = frames_[idx_b];
  const double seg_dt = fb.time_s - fa.time_s;
  const float alpha =
      (seg_dt > 1e-9) ? static_cast<float>(std::clamp((t - fa.time_s) / seg_dt, 0.0, 1.0)) : 0.0f;

  const size_t n = std::min(fa.cars.size(), fb.cars.size());
  std::vector<ReplayCarPose> out;
  out.reserve(n);

  for (size_t i = 0; i < n; ++i) {
    const ReplayCarPose& ca = fa.cars[i];
    const ReplayCarPose& cb = fb.cars[i];

    const float dx = cb.pos[0] - ca.pos[0];
    const float dy = cb.pos[1] - ca.pos[1];
    const float dz = cb.pos[2] - ca.pos[2];
    const float dist2 = dx * dx + dy * dy + dz * dz;
    if (dist2 > 62500.0f) {
      out.push_back((alpha < 0.5f) ? ca : cb);
      continue;
    }

    ReplayCarPose p{};
    p.pos = {
        lerp_f(ca.pos[0], cb.pos[0], alpha),
        lerp_f(ca.pos[1], cb.pos[1], alpha),
        lerp_f(ca.pos[2], cb.pos[2], alpha),
    };
    p.ori_wxyz = slerp_wxyz(ca.ori_wxyz, cb.ori_wxyz, alpha);
    p.speed_mps = lerp_f(ca.speed_mps, cb.speed_mps, alpha);
    p.steer_rad = lerp_f(ca.steer_rad, cb.steer_rad, alpha);
    p.wheel_spin_rad = ca.wheel_spin_rad + std::remainder(cb.wheel_spin_rad - ca.wheel_spin_rad, kTwoPiF) * alpha;
    p.throttle = lerp_f(ca.throttle, cb.throttle, alpha);
    p.brake = lerp_f(ca.brake, cb.brake, alpha);
    p.gear = (alpha < 0.5f) ? ca.gear : cb.gear;
    p.rpm = lerp_f(ca.rpm, cb.rpm, alpha);
    out.push_back(p);
  }
  return out;
}

DriveCameraView MultiGameReplayDirector::evaluate_tv_camera(const ReplayCarPose& focus_car, float track_s_m) const {
  DriveCameraView view{};
  view.near_z = 0.25f;
  view.far_z = 4500.0f;
  view.is_cockpit = false;
  view.target = {focus_car.pos[0], focus_car.pos[1] + 0.85f, focus_car.pos[2]};

  TracksideCameraPod active_pod{};
  if (!tv_pods_.empty()) {
    float s = std::isfinite(track_s_m) ? track_s_m : 0.0f;
    if (lap_length_m_ > 1e-3f) {
      s = std::fmod(s, lap_length_m_);
      if (s < 0.0f) s += lap_length_m_;
    }

    // Select last pod with trigger_s_m <= s (wrapping to last pod if before first trigger).
    size_t chosen = tv_pods_.size() - 1;
    for (size_t i = 0; i < tv_pods_.size(); ++i) {
      if (tv_pods_[i].trigger_s_m <= s + 1e-3f) {
        chosen = i;
      } else {
        break;
      }
    }
    active_pod = tv_pods_[chosen];
  } else {
    // Fallback elevated trackside vantage if no pods have been configured.
    const drive::Quat rot = to_drive_quat(focus_car.ori_wxyz);
    const drive::Vec3 right = drive::rotate(rot, {1.0, 0.0, 0.0});
    const drive::Vec3 fwd = drive::rotate(rot, {0.0, 0.0, 1.0});
    active_pod.pos = {
        focus_car.pos[0] + static_cast<float>(right.x * 14.0 + fwd.x * 18.0),
        focus_car.pos[1] + 6.5f,
        focus_car.pos[2] + static_cast<float>(right.z * 14.0 + fwd.z * 18.0),
    };
    active_pod.min_fov_deg = 22.0f;
    active_pod.max_fov_deg = 50.0f;
  }

  view.eye = active_pod.pos;

  const float dx = view.target[0] - view.eye[0];
  const float dy = view.target[1] - view.eye[1];
  const float dz = view.target[2] - view.eye[2];
  const float dist = std::sqrt(dx * dx + dy * dy + dz * dz);

  // Smooth broadcast auto-zoom: wide FOV as car blasts past the pod, telephoto zoom at distance.
  const float zoom_t = smoothstep_f((dist - 15.0f) / 125.0f);
  const float min_fov = std::clamp(active_pod.min_fov_deg, 10.0f, 85.0f);
  const float max_fov = std::clamp(active_pod.max_fov_deg, min_fov, 95.0f);
  view.fovy_deg = max_fov - (max_fov - min_fov) * zoom_t;
  return view;
}

DriveCameraView MultiGameReplayDirector::evaluate_camera(const ReplayCarPose& focus_car, float track_s_m) const {
  if (camera_mode_ == ReplayCameraMode::kTvBroadcast) {
    return evaluate_tv_camera(focus_car, track_s_m);
  }

  const drive::Quat rot = to_drive_quat(focus_car.ori_wxyz);
  const drive::Vec3 fwd = drive::rotate(rot, {0.0, 0.0, 1.0});
  const drive::Vec3 right = drive::rotate(rot, {1.0, 0.0, 0.0});
  const drive::Vec3 up = drive::rotate(rot, {0.0, 1.0, 0.0});
  const float yaw = std::atan2(static_cast<float>(fwd.x), static_cast<float>(fwd.z));

  DriveCameraView view{};
  view.near_z = 0.20f;
  view.far_z = 4500.0f;
  view.is_cockpit = false;

  switch (camera_mode_) {
    case ReplayCameraMode::kChase: {
      const float sx = std::sin(yaw);
      const float cz = std::cos(yaw);
      view.eye = {focus_car.pos[0] - sx * 5.2f, focus_car.pos[1] + 1.85f, focus_car.pos[2] - cz * 5.2f};
      view.target = {focus_car.pos[0] + sx * 2.0f, focus_car.pos[1] + 0.85f, focus_car.pos[2] + cz * 2.0f};
      view.fovy_deg = 52.0f + std::clamp(std::fabs(focus_car.speed_mps) / 70.0f, 0.0f, 1.0f) * 6.0f;
      break;
    }
    case ReplayCameraMode::kOrbit: {
      const float az = wrap_pi_f(yaw + kPiF + orbit_yaw_);
      const float horiz = orbit_distance_ * std::cos(orbit_pitch_);
      const float vert = orbit_distance_ * std::sin(orbit_pitch_);
      view.target = {focus_car.pos[0], focus_car.pos[1] + 0.75f, focus_car.pos[2]};
      view.eye = {
          view.target[0] + std::sin(az) * horiz,
          std::max(focus_car.pos[1] + 0.30f, view.target[1] + vert),
          view.target[2] + std::cos(az) * horiz,
      };
      view.fovy_deg = 48.0f;
      break;
    }
    case ReplayCameraMode::kCockpit: {
      view.eye = {
          focus_car.pos[0] + static_cast<float>(-0.38 * right.x + 0.94 * up.x - 0.20 * fwd.x),
          focus_car.pos[1] + static_cast<float>(-0.38 * right.y + 0.94 * up.y - 0.20 * fwd.y),
          focus_car.pos[2] + static_cast<float>(-0.38 * right.z + 0.94 * up.z - 0.20 * fwd.z),
      };
      view.target = {
          view.eye[0] + static_cast<float>(fwd.x * 20.0),
          view.eye[1] + static_cast<float>(fwd.y * 20.0),
          view.eye[2] + static_cast<float>(fwd.z * 20.0),
      };
      view.fovy_deg = 55.0f;
      view.near_z = 0.08f;
      view.is_cockpit = true;
      break;
    }
    case ReplayCameraMode::kBumper: {
      view.eye = {
          focus_car.pos[0] + static_cast<float>(0.48 * up.x + 2.20 * fwd.x),
          focus_car.pos[1] + static_cast<float>(0.48 * up.y + 2.20 * fwd.y),
          focus_car.pos[2] + static_cast<float>(0.48 * up.z + 2.20 * fwd.z),
      };
      view.target = {
          view.eye[0] + static_cast<float>(fwd.x * 25.0),
          view.eye[1] + static_cast<float>(fwd.y * 25.0),
          view.eye[2] + static_cast<float>(fwd.z * 25.0),
      };
      view.fovy_deg = 62.0f;
      view.near_z = 0.10f;
      break;
    }
    case ReplayCameraMode::kTvBroadcast:
      return evaluate_tv_camera(focus_car, track_s_m);
  }
  return view;
}

// ===========================================================================
// 3. Driving Assists & Difficulty CR Bonus
// ===========================================================================

DrivingAssistsConfig DrivingAssistsConfig::assists_preset(std::string_view name) {
  const std::string key = lower_ascii(name);
  DrivingAssistsConfig cfg{};
  if (key == "sim" || key == "simulation" || key == "hard" || key == "expert") {
    cfg.abs = false;
    cfg.tcs = false;
    cfg.stm = false;
    cfg.autobrake = false;
    cfg.set_shifting_mode(ShiftingMode::kManualWithClutch);
    cfg.suggested_line = SuggestedLineMode::kOff;
    cfg.steering_mode = SteeringAssistMode::kSimulation;
    cfg.damage_mode = DamageMode::kSimulation;
    cfg.rewind_enabled = false;
    cfg.ai_difficulty = 6;  // Pro
    return cfg;
  }
  if (key == "easy" || key == "beginner" || key == "novice") {
    cfg.abs = true;
    cfg.tcs = true;
    cfg.stm = true;
    cfg.autobrake = true;
    cfg.set_shifting_mode(ShiftingMode::kAutomatic);
    cfg.suggested_line = SuggestedLineMode::kFull;
    cfg.steering_mode = SteeringAssistMode::kAssisted;
    cfg.damage_mode = DamageMode::kNone;
    cfg.rewind_enabled = true;
    cfg.ai_difficulty = 0;  // New Racer
    return cfg;
  }
  // "normal" / default preset: ABS + TCS + Normal steering + Full suggested line.
  cfg.abs = true;
  cfg.tcs = true;
  cfg.stm = false;
  cfg.autobrake = false;
  cfg.set_shifting_mode(ShiftingMode::kAutomatic);
  cfg.suggested_line = SuggestedLineMode::kFull;
  cfg.steering_mode = SteeringAssistMode::kNormal;
  cfg.damage_mode = DamageMode::kCosmetic;
  cfg.rewind_enabled = true;
  cfg.ai_difficulty = 3;  // Above Average
  return cfg;
}

DrivingAssistsConfig assists_preset(std::string_view name) {
  return DrivingAssistsConfig::assists_preset(name);
}

int difficulty_cr_bonus_pct(const DrivingAssistsConfig& cfg) {
  int bonus = 0;
  if (!cfg.abs) bonus += 10;
  if (!cfg.tcs) bonus += 10;
  if (!cfg.stm) bonus += 10;
  if (!cfg.autobrake) bonus += 15;
  if (cfg.suggested_line == SuggestedLineMode::kBrakingOnly) {
    bonus += 5;
  } else if (cfg.suggested_line == SuggestedLineMode::kOff) {
    bonus += 10;
  }
  return bonus;
}

AssistTelemetry apply_driving_assists(const DrivingAssistsConfig& cfg,
                                      const drive::Vehicle& vehicle,
                                      const race::IRacingLineProvider* line,
                                      drive::Input& io_input) {
  AssistTelemetry tel{};
  const double speed = vehicle.speed();
  const double abs_speed = std::fabs(speed);

  // 1. Input-level steering conditioning:
  //    - Simulation: raw 1:1 unattenuated steering.
  //    - Normal: smooth high-speed sensitivity taper (when not a linear racing wheel).
  //    - Assisted: stronger speed-sensitivity taper + optional racing-line lane guidance.
  if (!io_input.linear_steer && std::fabs(io_input.steer) > 1e-6) {
    if (cfg.steering_mode == SteeringAssistMode::kNormal) {
      const double t = std::clamp((abs_speed - 18.0) / 67.0, 0.0, 1.0);
      const double smooth = t * t * (3.0 - 2.0 * t);
      io_input.steer *= (1.0 - 0.25 * smooth);
    } else if (cfg.steering_mode == SteeringAssistMode::kAssisted) {
      const double t = std::clamp((abs_speed - 12.0) / 63.0, 0.0, 1.0);
      const double smooth = t * t * (3.0 - 2.0 * t);
      io_input.steer *= (1.0 - 0.42 * smooth);
    }
  }

  // 2. Clutch pedal gating for Manual + Clutch (and clearing spurious clutch in Auto/Manual).
  const ShiftingMode shift_mode = cfg.effective_shifting_mode();
  io_input.clutch = std::clamp(io_input.clutch, 0.0, 1.0);
  if (shift_mode == ShiftingMode::kManualWithClutch) {
    if (io_input.shift != 0 && io_input.clutch < 0.25) {
      io_input.shift = 0;
      tel.clutch_gated = true;
    }
  } else {
    io_input.clutch = 0.0;
  }

  // 3. Corner lookahead, Assisted steering lane guidance & Autobrake trigger modulation.
  if (line != nullptr) {
    const SampledPolyline poly = SampledPolyline::build(*line);
    if (!poly.empty()) {
      const drive::Vec3 pos = vehicle.position();
      const double s0 = poly.project_xz(pos.x, pos.z);
      const double horizon_m = std::clamp(abs_speed * abs_speed / 16.0 + 35.0, 50.0, 240.0);
      constexpr double kStepM = 5.0;
      constexpr double kBrakeDecel = 10.5;
      double min_allowed = 95.0;

      for (double d = 5.0; d <= horizon_m; d += kStepM) {
        const double s = s0 + d;
        if (!poly.closed && s > poly.total_length) break;
        const double kappa = std::fabs(poly.curvature_at(s, 9.0));
        const double v_corner = (kappa > 1e-4) ? std::clamp(std::sqrt(10.0 / kappa), 14.0, 95.0) : 95.0;
        const double v_entry = std::sqrt(v_corner * v_corner + 2.0 * kBrakeDecel * std::max(0.0, d - 6.0));
        min_allowed = std::min(min_allowed, v_entry);
      }

      tel.target_corner_speed_mps = std::clamp(min_allowed, 14.0, 95.0);
      if (cfg.autobrake && speed > tel.target_corner_speed_mps + 1.0) {
        const double overspeed = speed - tel.target_corner_speed_mps;
        const double demand = std::clamp(overspeed / 7.5, 0.15, 1.0);
        io_input.brake = std::max(io_input.brake, demand);
        io_input.throttle = std::min(io_input.throttle, std::clamp(1.0 - demand * 1.4, 0.0, 1.0));
        io_input.has_auto_brake_target = true;
        io_input.auto_brake_target_speed = tel.target_corner_speed_mps;
        tel.autobrake_active = true;
      }

      if (cfg.steering_mode == SteeringAssistMode::kAssisted) {
        const auto ev = poly.evaluate(s0);
        const drive::Vec3 fwd = drive::rotate(vehicle.orientation(), {0.0, 0.0, 1.0});
        const double car_yaw = std::atan2(fwd.x, fwd.z);
        const double road_yaw = std::atan2(ev.tx, ev.tz);
        double heading_err = road_yaw - car_yaw;
        while (heading_err > kPi) heading_err -= kTwoPi;
        while (heading_err < -kPi) heading_err += kTwoPi;
        const double rx = ev.tz;
        const double rz = -ev.tx;
        const double lat_off = (pos.x - ev.x) * rx + (pos.z - ev.z) * rz;
        io_input.has_assist_lane = true;
        io_input.assist_heading_error_rad = heading_err;
        io_input.assist_lateral_offset_m = lat_off;
      }
    }
  }

  // 4. Wheel-level ABS / TCS / STM belong exclusively to drive::Vehicle::set_assists(...).
  //    When the vehicle has been configured with cfg.to_vehicle_assists(), report real
  //    physics telemetry without applying duplicate fake brake/throttle/steer cuts.
  const drive::VehicleAssists expected_va = cfg.to_vehicle_assists();
  const drive::VehicleAssists& actual_va = vehicle.assists();
  const bool native_vehicle_assists_wired =
      (actual_va.braking == expected_va.braking && actual_va.traction_control == expected_va.traction_control &&
       actual_va.stability_control == expected_va.stability_control && actual_va.steering == expected_va.steering &&
       actual_va.shifting == expected_va.shifting);

  if (native_vehicle_assists_wired) {
    tel.abs_active = (cfg.abs || cfg.autobrake) && vehicle.abs_active();
    tel.tcs_active = cfg.tcs && vehicle.tcs_active();
    tel.stm_active = cfg.stm && vehicle.stm_active();
  } else {
    // Legacy compatibility fallback ONLY for callers that have not wired vehicle.set_assists(...).
    const auto& wheels = vehicle.wheels();
    const auto& params = vehicle.params();

    if (cfg.abs && io_input.brake > 0.05 && abs_speed > 2.5) {
      double max_lock_excess = 0.0;
      for (int i = 0; i < drive::kWheels; ++i) {
        const auto& w = wheels[size_t(i)];
        if (w.slip_ratio < -0.85) {
          max_lock_excess = std::max(max_lock_excess, (-w.slip_ratio) - 0.85);
        }
        const double radius = std::max(0.20, params.tyre_radius[size_t(i)]);
        if (w.contact && speed > 4.0) {
          const double wheel_v = w.omega * radius;
          const double lock_ratio = 1.0 - (wheel_v / std::max(1.0, speed));
          if (lock_ratio > 0.25) {
            max_lock_excess = std::max(max_lock_excess, (lock_ratio - 0.25) * 1.5);
          }
        }
      }
      if (vehicle.abs_active()) {
        max_lock_excess = std::max(max_lock_excess, 0.35);
      }
      if (max_lock_excess > 0.0) {
        const double scale = std::clamp(1.0 - 0.55 * max_lock_excess, 0.35, 0.92);
        io_input.brake *= scale;
        tel.abs_active = true;
      }
    }

    if (cfg.tcs && io_input.throttle > 0.05) {
      double max_spin_excess = 0.0;
      for (int i = 0; i < drive::kWheels; ++i) {
        const bool is_driven = (params.layout == drive::CarParams::Layout::kAll) ||
                               (params.layout == drive::CarParams::Layout::kFront && i < 2) ||
                               (params.layout == drive::CarParams::Layout::kRear && i >= 2);
        if (!is_driven) continue;
        const auto& w = wheels[size_t(i)];
        if (w.slip_ratio > 0.85) {
          max_spin_excess = std::max(max_spin_excess, w.slip_ratio - 0.85);
        }
        const double radius = std::max(0.20, params.tyre_radius[size_t(i)]);
        if (w.contact) {
          const double wheel_v = w.omega * radius;
          const double ref_v = std::max(2.5, abs_speed);
          if (wheel_v > ref_v * 1.20) {
            max_spin_excess = std::max(max_spin_excess, (wheel_v / ref_v) - 1.20);
          }
        }
      }
      if (vehicle.tcs_active()) {
        max_spin_excess = std::max(max_spin_excess, 0.35);
      }
      if (max_spin_excess > 0.0) {
        const double scale = std::clamp(1.0 - 0.65 * max_spin_excess, 0.15, 0.90);
        io_input.throttle *= scale;
        tel.tcs_active = true;
      }
    }

    if (cfg.stm && abs_speed > 5.0) {
      const drive::Vec3 v_local = drive::rotate_inverse(vehicle.orientation(), vehicle.velocity());
      const drive::Vec3 ang_local = drive::rotate_inverse(vehicle.orientation(), vehicle.angular_velocity());
      const double yaw_rate = ang_local.y;
      const double beta = std::atan2(v_local.x, std::max(1.5, std::fabs(v_local.z)));

      const double wheelbase = std::clamp(std::fabs(params.wheel_centres[0].z - params.wheel_centres[2].z), 1.8, 4.0);
      const double expected_yaw = (v_local.z / wheelbase) * std::tan(std::clamp(vehicle.steer_angle(), -0.7, 0.7));
      const double yaw_excess = std::fabs(yaw_rate - expected_yaw);
      const double abs_beta = std::fabs(beta);

      if (abs_beta > 0.14 || yaw_excess > 0.55 || vehicle.stm_active()) {
        const double severity = std::clamp(std::max((abs_beta - 0.14) / 0.35, (yaw_excess - 0.55) / 1.20), 0.15, 1.0);
        const double steer_nudge = std::clamp(-yaw_rate * 0.25 + beta * 0.65, -0.45, 0.45);
        io_input.steer = std::clamp(io_input.steer + steer_nudge, -1.0, 1.0);
        io_input.throttle *= std::clamp(1.0 - 0.55 * severity, 0.25, 1.0);
        if (abs_beta > 0.22 || yaw_excess > 1.10) {
          io_input.brake = std::max(io_input.brake, 0.25 * severity);
        }
        tel.stm_active = true;
      }
    }
  }

  io_input.throttle = std::clamp(io_input.throttle, 0.0, 1.0);
  io_input.brake = std::clamp(io_input.brake, 0.0, 1.0);
  io_input.steer = std::clamp(io_input.steer, -1.0, 1.0);
  return tel;
}

// ===========================================================================
// 4. 3D Dynamic Speed-Colored Racing/Braking Line Builder
// ===========================================================================

RacingLineMesh build_3d_racing_line_ribbon(
    const race::IRacingLineProvider& line,
    const std::array<float, 3>& car_pos,
    double car_speed_mps,
    SuggestedLineMode mode,
    const std::function<bool(double, double, double&)>& sample_ground_y,
    double lookahead_m,
    double step_m) {
  RacingLineMesh mesh{};
  if (mode == SuggestedLineMode::kOff) return mesh;

  const SampledPolyline poly = SampledPolyline::build(line);
  if (poly.empty()) return mesh;

  const double ds = std::max(0.5, std::isfinite(step_m) ? step_m : 3.0);
  const double lookahead = std::max(10.0, std::isfinite(lookahead_m) ? lookahead_m : 260.0);
  constexpr double kBehindM = 10.0;
  constexpr double kExtraBrakeLookaheadM = 160.0;
  constexpr double kBrakeDecel = 11.5;
  constexpr float kHalfWidthM = 0.55f;
  constexpr float kLiftY = 0.07f;

  const double s_car = poly.project_xz(double(car_pos[0]), double(car_pos[2]));

  struct SampleNode {
    double rel_s = 0.0;
    double abs_s = 0.0;
    SampledPolyline::Eval eval{};
    double target_v = 95.0;
    bool visible = false;
  };

  std::vector<SampleNode> nodes;
  const size_t est_count = static_cast<size_t>((kBehindM + lookahead + kExtraBrakeLookaheadM) / ds) + 4;
  nodes.reserve(est_count);

  const double max_rel_s = lookahead + kExtraBrakeLookaheadM;
  for (double rel_s = -kBehindM; rel_s <= max_rel_s + 1e-6; rel_s += ds) {
    const double raw_s = s_car + rel_s;
    if (!poly.closed) {
      if (raw_s < 0.0) continue;
      if (raw_s > poly.total_length) break;
    }
    const double wrapped_s = poly.normalize_s(raw_s);
    SampleNode node{};
    node.rel_s = rel_s;
    node.abs_s = raw_s;
    node.eval = poly.evaluate(wrapped_s);
    const double kappa = std::fabs(poly.curvature_at(wrapped_s, 10.0));
    const double v_corner = (kappa > 1e-4) ? std::sqrt(10.5 / kappa) : 95.0;
    node.target_v = std::clamp(v_corner, 14.0, 95.0);
    node.visible = (rel_s <= lookahead + 1e-6);
    nodes.push_back(node);
  }

  if (nodes.size() < 2) return mesh;

  // Backward braking deceleration pass (11.5 m/s^2) so red braking zones start accurately ahead of corners.
  for (size_t i = nodes.size() - 1; i-- > 0;) {
    const double seg_ds = std::max(0.1, nodes[i + 1].rel_s - nodes[i].rel_s);
    const double next_v = nodes[i + 1].target_v;
    const double brake_v = std::sqrt(next_v * next_v + 2.0 * kBrakeDecel * seg_ds);
    nodes[i].target_v = std::clamp(std::min(nodes[i].target_v, brake_v), 14.0, 95.0);
  }

  size_t visible_count = 0;
  while (visible_count < nodes.size() && nodes[visible_count].visible) {
    ++visible_count;
  }
  if (visible_count < 2) return mesh;

  mesh.vertices.reserve(visible_count * 2);
  mesh.indices.reserve((visible_count - 1) * 6);

  const double speed = std::max(0.0, std::isfinite(car_speed_mps) ? car_speed_mps : 0.0);
  std::vector<float> node_alpha(visible_count, 0.0f);

  for (size_t i = 0; i < visible_count; ++i) {
    const auto& n = nodes[i];
    double gy = n.eval.y;
    if (sample_ground_y) {
      double sampled = gy;
      if (sample_ground_y(n.eval.x, n.eval.z, sampled) && std::isfinite(sampled)) {
        gy = sampled;
      }
    }
    const float y = static_cast<float>(gy) + kLiftY;

    // Speed ratio coloring: Green (<= 0.88), Yellow (0.88..1.05), Red (>= 1.05).
    const double ratio = speed / std::max(1.0, n.target_v);
    float r = 0.10f, g = 0.88f, b = 0.22f;
    if (ratio <= 0.88) {
      r = 0.10f;
      g = 0.88f;
      b = 0.22f;
    } else if (ratio < 0.965) {
      const float t = static_cast<float>((ratio - 0.88) / (0.965 - 0.88));
      r = lerp_f(0.10f, 0.98f, t);
      g = lerp_f(0.88f, 0.84f, t);
      b = lerp_f(0.22f, 0.08f, t);
    } else if (ratio < 1.05) {
      const float t = static_cast<float>((ratio - 0.965) / (1.05 - 0.965));
      r = lerp_f(0.98f, 0.96f, t);
      g = lerp_f(0.84f, 0.14f, t);
      b = lerp_f(0.08f, 0.10f, t);
    } else {
      r = 0.96f;
      g = 0.14f;
      b = 0.10f;
    }

    // Subtle chevron stripe brightness modulation along s every 6 m.
    double mod_s = std::fmod(n.abs_s, 6.0);
    if (mod_s < 0.0) mod_s += 6.0;
    const float phase = static_cast<float>(mod_s / 6.0);
    const float chevron = 0.86f + 0.14f * (0.5f + 0.5f * std::cos(phase * kTwoPiF));
    r = std::clamp(r * chevron, 0.0f, 1.0f);
    g = std::clamp(g * chevron, 0.0f, 1.0f);
    b = std::clamp(b * chevron, 0.0f, 1.0f);

    // Tapered alpha fade at start & end of ribbon.
    const float fade_in = smoothstep_f(static_cast<float>((n.rel_s + kBehindM) / 12.0));
    const float fade_out = smoothstep_f(static_cast<float>((lookahead - n.rel_s) / 35.0));
    float alpha = 0.88f * fade_in * fade_out;

    if (mode == SuggestedLineMode::kBrakingOnly) {
      if (ratio <= 0.88) {
        alpha = 0.0f;
      } else {
        const float brake_fade = smoothstep_f(static_cast<float>((ratio - 0.88) / 0.04));
        alpha *= brake_fade;
      }
    }
    node_alpha[i] = alpha;

    // Horizontal right vector for tangent (tx, tz).
    const float rx = static_cast<float>(n.eval.tz) * kHalfWidthM;
    const float rz = static_cast<float>(-n.eval.tx) * kHalfWidthM;
    const float cx = static_cast<float>(n.eval.x);
    const float cz = static_cast<float>(n.eval.z);

    RacingLineVertex v_left{};
    v_left.pos = {cx - rx, y, cz - rz};
    v_left.rgba = {r, g, b, alpha};

    RacingLineVertex v_right{};
    v_right.pos = {cx + rx, y, cz + rz};
    v_right.rgba = {r, g, b, alpha};

    mesh.vertices.push_back(v_left);
    mesh.vertices.push_back(v_right);
  }

  for (size_t i = 0; i + 1 < visible_count; ++i) {
    if (mode == SuggestedLineMode::kBrakingOnly && node_alpha[i] <= 1e-4f && node_alpha[i + 1] <= 1e-4f) {
      continue;
    }
    const uint32_t base = static_cast<uint32_t>(i * 2);
    // Two triangles per quad segment.
    mesh.indices.push_back(base + 0);
    mesh.indices.push_back(base + 1);
    mesh.indices.push_back(base + 2);
    mesh.indices.push_back(base + 1);
    mesh.indices.push_back(base + 3);
    mesh.indices.push_back(base + 2);
  }

  return mesh;
}

// ===========================================================================
// 5. Pit-Stop Fallback Splines & HUD Banner Helper
// ===========================================================================

void build_fallback_pit_splines(const race::IRacingLineProvider& line,
                                std::vector<std::array<float, 3>>& out_pit_in,
                                std::vector<std::array<float, 3>>& out_pit_out) {
  out_pit_in.clear();
  out_pit_out.clear();

  if (const race::PitLaneData* pit = line.pit_lane(); pit && pit->valid()) {
    const auto& src_in = !pit->pit_in.empty() ? pit->pit_in : pit->entrance_spline;
    const auto& src_out = !pit->pit_out.empty() ? pit->pit_out : pit->exit_spline;
    if (!src_in.empty() && !src_out.empty()) {
      out_pit_in = src_in;
      out_pit_out = src_out;
      return;
    }
  }

  const SampledPolyline poly = SampledPolyline::build(line);
  if (poly.empty()) return;

  constexpr float kPitLateralOffsetM = 7.5f;
  const double half_span = std::min(120.0, std::max(30.0, poly.total_length * 0.22));
  const double box_s = poly.closed ? 0.0 : std::min(half_span, poly.total_length * 0.5);
  const int steps = 20;

  out_pit_in.reserve(static_cast<size_t>(steps + 1));
  out_pit_out.reserve(static_cast<size_t>(steps + 1));

  // Entry spline: merges smoothly from track centreline into parallel pit lane (+7.5 m right).
  for (int i = 0; i <= steps; ++i) {
    const float u = static_cast<float>(i) / static_cast<float>(steps);
    const double s = poly.normalize_s(box_s - half_span * (1.0 - double(u)));
    const auto ev = poly.evaluate(s);
    const float rx = static_cast<float>(ev.tz);
    const float rz = static_cast<float>(-ev.tx);
    const float lat = kPitLateralOffsetM * smoothstep_f(std::min(1.0f, u * 1.45f));
    out_pit_in.push_back({
        static_cast<float>(ev.cx) + rx * lat,
        static_cast<float>(ev.cy),
        static_cast<float>(ev.cz) + rz * lat,
    });
  }

  // Exit spline: leaves pit box at +7.5 m lateral offset and blends cleanly back onto the track.
  for (int i = 0; i <= steps; ++i) {
    const float u = static_cast<float>(i) / static_cast<float>(steps);
    const double s = poly.normalize_s(box_s + half_span * double(u));
    const auto ev = poly.evaluate(s);
    const float rx = static_cast<float>(ev.tz);
    const float rz = static_cast<float>(-ev.tx);
    const float blend_back = smoothstep_f(std::max(0.0f, (u - 0.35f) / 0.65f));
    const float lat = kPitLateralOffsetM * (1.0f - blend_back);
    out_pit_out.push_back({
        static_cast<float>(ev.cx) + rx * lat,
        static_cast<float>(ev.cy),
        static_cast<float>(ev.cz) + rz * lat,
    });
  }
}

PitBannerInfo format_pit_banner(const drive::PitStopController& pit,
                                const drive::ConsumablesState& cons) {
  PitBannerInfo info{};
  if (pit.state == drive::PitState::kOnTrack) {
    info.visible = false;
    return info;
  }

  info.visible = true;
  const int limit_kmh = static_cast<int>(std::lround(pit.pit_speed_limit_ms * 3.6));
  const int fuel_pct = static_cast<int>(std::lround(cons.fuel_fraction() * 100.0));
  const int tyre_life_pct = static_cast<int>(std::lround((1.0 - std::clamp(cons.max_tyre_wear(), 0.0, 1.0)) * 100.0));
  char buf[192];

  switch (pit.state) {
    case drive::PitState::kPitEntry: {
      info.title = "PIT LANE ENTRY";
      std::snprintf(buf, sizeof(buf), "LIMITER %d KM/H  |  FUEL %d%%  |  TYRES %d%%",
                    limit_kmh, fuel_pct, tyre_life_pct);
      info.detail = buf;
      info.progress_01 = 0.0f;
      break;
    }
    case drive::PitState::kPitServicing: {
      const double dur = std::max(0.1, pit.service_duration_s);
      const double rem = std::clamp(pit.service_timer_s, 0.0, dur);
      info.title = "PIT SERVICE IN PROGRESS";
      std::snprintf(buf, sizeof(buf), "TYRES + FUEL + REPAIRS  |  %.1fs REMAINING", rem);
      info.detail = buf;
      info.progress_01 = static_cast<float>(std::clamp(1.0 - rem / dur, 0.0, 1.0));
      break;
    }
    case drive::PitState::kPitExit: {
      info.title = "PIT LANE EXIT";
      std::snprintf(buf, sizeof(buf), "LIMITER %d KM/H  |  FUEL %d%%  |  STOPS %u",
                    limit_kmh, fuel_pct, pit.stops_completed);
      info.detail = buf;
      info.progress_01 = 1.0f;
      break;
    }
    case drive::PitState::kOnTrack:
      info.visible = false;
      break;
  }
  return info;
}

}  // namespace carview
