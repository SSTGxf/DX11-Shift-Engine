#include "runtime/open_world_traffic_host.h"

#include <algorithm>
#include <cmath>

namespace carview {
namespace {

constexpr float kTwoPiF = 6.28318530717958647692f;

constexpr std::array<std::array<float, 3>, 8> kDefaultPaints{{
    {0.88f, 0.90f, 0.92f},
    {0.62f, 0.66f, 0.70f},
    {0.20f, 0.24f, 0.28f},
    {0.12f, 0.24f, 0.48f},
    {0.72f, 0.14f, 0.14f},
    {0.22f, 0.36f, 0.26f},
    {0.76f, 0.66f, 0.48f},
    {0.86f, 0.42f, 0.10f},
}};

drive::Quat quat_mul(const drive::Quat& a, const drive::Quat& b) {
  return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
          a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}

drive::Quat quat_norm(const drive::Quat& q) {
  const double n = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
  if (!std::isfinite(n) || n < 1e-6) return {0.0, 0.0, 0.0, 1.0};
  return {q.x / n, q.y / n, q.z / n, q.w / n};
}

std::array<float, 3> pick_paint(const TrafficModelSlot* slot, uint32_t car_id) {
  if (slot && !slot->oem_paints.empty()) return slot->oem_paints[size_t(car_id) % slot->oem_paints.size()];
  return kDefaultPaints[size_t(car_id) % kDefaultPaints.size()];
}

template <typename PoseT>
void apply_optional_pose_extras(PoseT& pose, float fade_alpha, const drive::CarLampState* lamp_state) {
  (void)pose;
  (void)fade_alpha;
  (void)lamp_state;
  if constexpr (requires { pose.fade_alpha; }) {
    pose.fade_alpha = fade_alpha;
  }
  if (lamp_state) {
    if constexpr (requires { pose.lamps; }) {
      pose.lamps = lamp_state->vectors();
    }
    if constexpr (requires { pose.has_lamps; }) {
      pose.has_lamps = true;
    }
  }
}

void fill_kinematic_wheels(const TrafficModelSlot* slot, float steer_rad, float spin_rad, float speed_mps,
                           GpuCarPose& out) {
  const auto& def_p = OpenWorldTrafficHost::default_sedan_params();
  const float radius = slot ? std::clamp(slot->wheel_radius, 0.22f, 0.75f) : float(def_p.tyre_radius[0]);
  const float omega = speed_mps / std::max(0.20f, radius);
  for (size_t wi = 0; wi < 4; ++wi) {
    if (slot && slot->has_wheel_centres) {
      out.wheels[wi].local_centre = slot->wheel_centres_body[wi];
    } else {
      out.wheels[wi].local_centre = {float(def_p.wheel_centres[wi].x), float(def_p.wheel_centres[wi].y),
                                     float(def_p.wheel_centres[wi].z)};
    }
    out.wheels[wi].steer_rad = (wi < 2) ? steer_rad : 0.0f;
    out.wheels[wi].spin_rad = spin_rad;
    out.wheels[wi].radius = radius;
    out.wheels[wi].right_side = (wi == 1 || wi == 3);
    out.wheels[wi].omega_rad_s = omega;
  }
  out.steer_wheel_rad = steer_rad * 2.2f;
}

void fill_physics_wheels(const drive::Vehicle& body, GpuCarPose& out) {
  for (size_t wi = 0; wi < 4; ++wi) {
    const auto& w = body.wheels()[wi];
    out.wheels[wi].local_centre = {float(w.centre.x), float(w.centre.y), float(w.centre.z)};
    out.wheels[wi].steer_rad = float(w.steer + w.toe);
    out.wheels[wi].spin_rad = float(w.spin);
    out.wheels[wi].radius = float(body.params().tyre_radius[wi]);
    out.wheels[wi].right_side = (wi == 1 || wi == 3);
    out.wheels[wi].omega_rad_s = float(w.omega);
  }
  out.steer_wheel_rad = float(body.wheels()[0].steer) * 2.2f;
}

}  // namespace

drive::Quat OpenWorldTrafficHost::lane_orientation(double heading, double pitch, double roll) {
  const drive::Quat y{0.0, std::sin(heading * 0.5), 0.0, std::cos(heading * 0.5)};
  const drive::Quat p{std::sin(-pitch * 0.5), 0.0, 0.0, std::cos(-pitch * 0.5)};
  const drive::Quat r{0.0, 0.0, std::sin(roll * 0.5), std::cos(roll * 0.5)};
  return quat_norm(quat_mul(quat_mul(y, p), r));
}

OpenWorldPoseSnap OpenWorldTrafficHost::blend_pose(const OpenWorldPoseSnap& a, const OpenWorldPoseSnap& b,
                                                   double alpha) {
  const double t = std::isfinite(alpha) ? std::clamp(alpha, 0.0, 1.0) : 1.0;
  const drive::Vec3 d = b.pos - a.pos;
  if (t >= 1.0 || drive::dot(d, d) > 62500.0) return b;
  OpenWorldPoseSnap out{};
  out.pos = a.pos + d * t;
  const double dot_q = a.rot.x * b.rot.x + a.rot.y * b.rot.y + a.rot.z * b.rot.z + a.rot.w * b.rot.w;
  const double s = dot_q < 0.0 ? -1.0 : 1.0;
  drive::Quat q{a.rot.x + (s * b.rot.x - a.rot.x) * t, a.rot.y + (s * b.rot.y - a.rot.y) * t,
                a.rot.z + (s * b.rot.z - a.rot.z) * t, a.rot.w + (s * b.rot.w - a.rot.w) * t};
  out.rot = quat_norm(q);
  return out;
}

bool OpenWorldTrafficHost::probe_tunnel_roof(const drive::Ground* ground, const drive::Vec3& pos) {
  if (!ground || !std::isfinite(pos.x) || !std::isfinite(pos.y) || !std::isfinite(pos.z)) return false;
  drive::Hit hit{};
  if (!ground->raycast({pos.x, pos.y + 1.6, pos.z}, {0.0, 1.0, 0.0}, 35.0, hit)) return false;
  return hit.distance >= 0.5 && std::fabs(hit.normal.y) > 0.40;
}

void OpenWorldTrafficHost::update_lamps_and_wheels(double dt, double tod_sec, const drive::Vec3& player_pos,
                                                   const drive::Ground& ground) {
  update_traffic_lamps_and_wheels(dt, tod_sec, player_pos, ground);
  update_drivatar_lamps_and_wheels(dt, tod_sec, player_pos, ground);
}

void OpenWorldTrafficHost::update_traffic_lamps_and_wheels(double dt, double tod_sec, const drive::Vec3& player_pos,
                                                           const drive::Ground& ground) {
  if (!population_) return;
  const float fdt = float(std::clamp(dt, 0.0, 0.25));
  const bool tod_lamps = drive::CarLampState::tod_requests_headlamps(tod_sec);
  for (const auto& c : population_->cars()) {
    const drive::Vehicle* body = bodies_ ? bodies_->body(c.id) : nullptr;
    const drive::Vec3 at = body ? body->position() : drive::Vec3{c.position.x, c.position.y, c.position.z};
    const double dx = at.x - player_pos.x, dy = at.y - player_pos.y, dz = at.z - player_pos.z;
    const double d2 = dx * dx + dy * dy + dz * dz;

    const bool is_new = !traffic_lamps_.count(c.id);
    drive::CarLampState& lstate = traffic_lamps_[c.id];
    if (is_new) {
      lstate.rng_state = uint32_t(0x9E3779B9u ^ (uint32_t(c.id) * 2654435761u));
      if (lstate.rng_state == 0u) lstate.rng_state = 0x517CC1B7u;
    }

    bool in_tunnel = false;
    if (!tod_lamps && d2 < 220.0 * 220.0) {
      auto tit = traffic_tunnel_cache_.find(c.id);
      const bool moved_far =
          (tit == traffic_tunnel_cache_.end()) ||
          ((at.x - tit->second.x) * (at.x - tit->second.x) + (at.y - tit->second.y) * (at.y - tit->second.y) +
               (at.z - tit->second.z) * (at.z - tit->second.z) >
           16.0);
      if (moved_far) {
        in_tunnel = probe_tunnel_roof(&ground, at);
        traffic_tunnel_cache_[c.id] = {at.x, at.y, at.z, in_tunnel};
      } else {
        in_tunnel = tit->second.under_roof;
      }
    }

    drive::LampInputs lin{};
    const bool decel_braking = (c.accel < -config_.brake_light_accel_threshold) || (c.speed > c.target + 1.0);
    const bool stopped_braking = body ? (body->speed() < 0.2) : (c.speed < 0.5 && c.target < 0.5);
    lin.brake_cmd = (decel_braking || stopped_braking) ? 1.0f : 0.0f;
    lin.brake_pedal = lin.brake_cmd;
    lin.gear = body ? (body->gear() == -1 ? 0 : std::max(1, body->gear())) : 1;
    lin.tod_sec = tod_sec;
    lin.dt = fdt;
    lin.indicator_mode = c.hazard_on ? 3 : (c.turn_left ? 1 : (c.turn_right ? 2 : 0));
    lin.light_override = c.flash_headlamps ? 2 : (in_tunnel ? 1 : 0);
    lin.is_ai = true;
    lin.snap_headlamps = is_new;
    lstate.update(lin);

    if (body) {
      traffic_wheel_spin_[c.id] = float(body->wheels()[0].spin);
    } else {
      const TrafficModelSlot* slot = resolve_traffic_slot(c.id, c.model);
      const float radius = slot ? std::clamp(slot->wheel_radius, 0.22f, 0.75f) : 0.33f;
      float& spin = traffic_wheel_spin_[c.id];
      spin = std::fmod(spin + float(c.speed) / radius * fdt, kTwoPiF);
      if (spin < 0.0f) spin += kTwoPiF;
    }
  }
}

void OpenWorldTrafficHost::update_drivatar_lamps_and_wheels(double dt, double tod_sec, const drive::Vec3& player_pos,
                                                            const drive::Ground& ground) {
  if (!festival_) return;
  const float fdt = float(std::clamp(dt, 0.0, 0.25));
  const bool tod_lamps = drive::CarLampState::tod_requests_headlamps(tod_sec);
  for (const auto& fc : festival_->cars()) {
    const drive::Vec3 at{fc.position.x, fc.position.y, fc.position.z};
    const double dx = at.x - player_pos.x, dz = at.z - player_pos.z;
    const double d2 = dx * dx + dz * dz;

    const bool is_new = !drivatar_lamps_.count(fc.id);
    drive::CarLampState& lstate = drivatar_lamps_[fc.id];
    if (is_new) {
      lstate.rng_state = uint32_t(0x9E3779B9u ^ (uint32_t(fc.id) * 2654435761u));
      if (lstate.rng_state == 0u) lstate.rng_state = 0x517CC1B7u;
    }

    bool in_tunnel = false;
    if (!tod_lamps && d2 < 220.0 * 220.0) {
      auto tit = drivatar_tunnel_cache_.find(fc.id);
      const bool moved_far =
          (tit == drivatar_tunnel_cache_.end()) || (std::fabs(at.y - tit->second.y) > 2.5) ||
          ((at.x - tit->second.x) * (at.x - tit->second.x) + (at.z - tit->second.z) * (at.z - tit->second.z) > 16.0);
      if (moved_far) {
        in_tunnel = probe_tunnel_roof(&ground, at);
        drivatar_tunnel_cache_[fc.id] = {at.x, at.y, at.z, in_tunnel};
      } else {
        in_tunnel = tit->second.under_roof;
      }
    }

    drive::LampInputs lin{};
    lin.brake_cmd = (fc.braking || fc.speed < 0.25) ? 1.0f : 0.0f;
    lin.brake_pedal = lin.brake_cmd;
    lin.gear = fc.reversing ? 0 : 1;
    lin.tod_sec = tod_sec;
    lin.dt = fdt;
    lin.indicator_mode = fc.turn_left ? 1 : (fc.turn_right ? 2 : 0);
    lin.light_override = in_tunnel ? 1 : 0;
    lin.is_ai = true;
    lin.snap_headlamps = is_new;
    lstate.update(lin);

    const TrafficModelSlot* slot = resolve_drivatar_slot(fc);
    const float radius = slot ? std::clamp(slot->wheel_radius, 0.22f, 0.75f) : 0.33f;
    float& spin = drivatar_wheel_spin_[fc.id];
    spin = std::fmod(spin + float(fc.speed) / radius * fdt, kTwoPiF);
    if (spin < 0.0f) spin += kTwoPiF;
  }
}

void OpenWorldTrafficHost::append_gpu_poses(const drive::Vec3& player_pos, double tod_sec, float blend_alpha,
                                            std::vector<GpuCarPose>& out_poses) const {
  const double alpha_blend = std::isfinite(blend_alpha) ? std::clamp(double(blend_alpha), 0.0, 1.0) : 1.0;
  const bool fallback_headlamps = drive::CarLampState::tod_requests_headlamps(tod_sec);

  if (population_) {
    for (const auto& c : population_->cars()) {
      const float base_alpha = std::clamp(c.alpha, 0.0f, 1.0f);
      if (base_alpha <= 0.001f) continue;
      const drive::Vehicle* body = bodies_ ? bodies_->body(c.id) : nullptr;
      OpenWorldPoseSnap pose{
          body ? body->position() : drive::Vec3{c.position.x, c.position.y, c.position.z},
          body ? body->orientation() : lane_orientation(c.heading, c.pitch, c.roll),
      };
      if (alpha_blend < 0.999 && !before_traffic_.empty()) {
        const auto bit = std::lower_bound(before_traffic_.begin(), before_traffic_.end(), c.id,
                                          [](const auto& e, uint32_t id) { return e.first < id; });
        if (bit != before_traffic_.end() && bit->first == c.id) pose = blend_pose(bit->second, pose, alpha_blend);
      }
      if (!std::isfinite(pose.pos.x) || !std::isfinite(pose.pos.y) || !std::isfinite(pose.pos.z)) continue;
      const double dist_m = std::hypot(pose.pos.x - player_pos.x, pose.pos.z - player_pos.z);
      float fade_alpha = base_alpha;
      if (c.age >= config_.fade_in_time) {
        fade_alpha = (dist_m <= 280.0) ? 1.0f : float(std::clamp((380.0 - dist_m) / 100.0, 0.0, 1.0));
      }
      if (fade_alpha <= 0.005f) continue;

      const TrafficModelSlot* slot = resolve_traffic_slot(c.id, c.model);
      GpuCarPose gp{};
      gp.position = pose.pos;
      gp.orientation = quat_norm(pose.rot);
      gp.asset_index = slot ? slot->scene_asset_idx : 0u;
      gp.paint = pick_paint(slot, c.id);
      if (body) {
        fill_physics_wheels(*body, gp);
      } else {
        const auto sit = traffic_wheel_spin_.find(c.id);
        const float spin = (sit != traffic_wheel_spin_.end()) ? sit->second : 0.0f;
        fill_kinematic_wheels(slot, float(c.steer_angle), spin, float(c.speed), gp);
      }
      const auto lit = traffic_lamps_.find(c.id);
      if (lit != traffic_lamps_.end()) {
        gp.headlights_on = lit->second.headlamps_on || lit->second.fullbeam_on;
        gp.brake_lights_on = lit->second.brake_on;
        gp.reverse_lights_on = lit->second.reverse_on;
        apply_optional_pose_extras(gp, fade_alpha, &lit->second);
      } else {
        gp.headlights_on = fallback_headlamps;
        apply_optional_pose_extras(gp, fade_alpha, nullptr);
      }
      gp.is_cockpit_view = false;
      out_poses.push_back(gp);
    }
  }

  if (festival_) {
    for (const auto& fc : festival_->cars()) {
      if (is_drivatar_hidden(fc.id)) continue;
      OpenWorldPoseSnap pose{{fc.position.x, fc.position.y, fc.position.z},
                             lane_orientation(fc.heading, fc.pitch, fc.roll)};
      if (alpha_blend < 0.999 && !before_drivatars_.empty()) {
        const auto bit = std::lower_bound(before_drivatars_.begin(), before_drivatars_.end(), fc.id,
                                          [](const auto& e, uint32_t id) { return e.first < id; });
        if (bit != before_drivatars_.end() && bit->first == fc.id) pose = blend_pose(bit->second, pose, alpha_blend);
      }
      if (!std::isfinite(pose.pos.x) || !std::isfinite(pose.pos.y) || !std::isfinite(pose.pos.z)) continue;
      const double dist_m = std::hypot(pose.pos.x - player_pos.x, pose.pos.z - player_pos.z);
      const float fade_alpha = float(std::clamp((420.0 - dist_m) / 80.0, 0.0, 1.0));
      if (fade_alpha <= 0.005f) continue;

      const TrafficModelSlot* slot = resolve_drivatar_slot(fc);
      GpuCarPose gp{};
      gp.position = pose.pos;
      gp.orientation = quat_norm(pose.rot);
      gp.asset_index = slot ? slot->scene_asset_idx : 0u;
      gp.paint = pick_paint(slot, fc.id + 3u);
      const auto sit = drivatar_wheel_spin_.find(fc.id);
      const float spin = (sit != drivatar_wheel_spin_.end()) ? sit->second : 0.0f;
      fill_kinematic_wheels(slot, float(fc.steer_angle), spin, float(fc.speed), gp);
      const auto lit = drivatar_lamps_.find(fc.id);
      if (lit != drivatar_lamps_.end()) {
        gp.headlights_on = lit->second.headlamps_on || lit->second.fullbeam_on;
        gp.brake_lights_on = lit->second.brake_on;
        gp.reverse_lights_on = lit->second.reverse_on;
        apply_optional_pose_extras(gp, fade_alpha, &lit->second);
      } else {
        gp.headlights_on = fallback_headlamps;
        gp.brake_lights_on = fc.braking;
        gp.reverse_lights_on = fc.reversing;
        apply_optional_pose_extras(gp, fade_alpha, nullptr);
      }
      gp.is_cockpit_view = false;
      out_poses.push_back(gp);
    }
  }
}

void OpenWorldTrafficHost::collect_minimap_markers(std::vector<OpenWorldMapMarker>& out) const {
  if (population_) {
    for (const auto& c : population_->cars()) {
      const drive::Vehicle* body = bodies_ ? bodies_->body(c.id) : nullptr;
      const double wx = body ? body->position().x : c.position.x;
      const double wz = body ? body->position().z : c.position.z;
      out.push_back(OpenWorldMapMarker{wx, wz, c.heading, false, false, c.id});
    }
  }
  if (festival_) {
    for (const auto& fc : festival_->cars()) {
      if (is_drivatar_hidden(fc.id)) continue;
      out.push_back(OpenWorldMapMarker{fc.position.x, fc.position.z, fc.heading, true, fc.in_h2h, fc.id});
    }
  }
}

void OpenWorldTrafficHost::collect_drivatar_tags(std::vector<OpenWorldDrivatarTag>& out) const {
  if (!festival_) return;
  for (const auto& fc : festival_->cars()) {
    if (is_drivatar_hidden(fc.id)) continue;
    OpenWorldDrivatarTag tag{};
    tag.id = fc.id;
    tag.position = {float(fc.position.x), float(fc.position.y), float(fc.position.z)};
    tag.name = fc.spec.driver_name;
    tag.car_class = fc.spec.car_class;
    tag.pi = fc.spec.pi;
    tag.in_h2h = fc.in_h2h;
    out.push_back(std::move(tag));
  }
}

void OpenWorldTrafficHost::collect_near_miss_actors(std::vector<OpenWorldNearMissActor>& out) const {
  if (population_) {
    for (const auto& c : population_->cars()) {
      const drive::Vehicle* body = bodies_ ? bodies_->body(c.id) : nullptr;
      OpenWorldNearMissActor a{};
      a.actor_key = uint64_t(c.id);
      a.is_drivatar = false;
      if (body) {
        a.position = body->position();
        a.velocity = body->velocity();
        const drive::Vec3 fwd = drive::rotate(body->orientation(), {0.0, 0.0, 1.0});
        a.heading_rad = std::atan2(fwd.x, fwd.z);
        a.speed_mps = std::fabs(body->speed());
        a.half_extents = {body->params().size.x * 0.5, body->params().size.y * 0.5, body->params().size.z * 0.5};
      } else {
        a.position = {c.position.x, c.position.y, c.position.z};
        a.velocity = {std::sin(c.heading) * c.speed, 0.0, std::cos(c.heading) * c.speed};
        a.heading_rad = c.heading;
        a.speed_mps = std::fabs(c.speed);
        const drive::CarParams* mp = lookup_model_params(c.model);
        if (mp) a.half_extents = {mp->size.x * 0.5, mp->size.y * 0.5, mp->size.z * 0.5};
      }
      out.push_back(a);
    }
  }
  if (festival_) {
    for (const auto& fc : festival_->cars()) {
      if (is_drivatar_hidden(fc.id)) continue;
      OpenWorldNearMissActor a{};
      a.actor_key = (1ULL << 32) | uint64_t(fc.id);
      a.is_drivatar = true;
      a.position = {fc.position.x, fc.position.y, fc.position.z};
      a.velocity = {fc.vx, fc.vy, fc.vz};
      a.heading_rad = fc.heading;
      a.speed_mps = std::fabs(fc.speed);
      a.half_extents = {0.98, 0.72, 2.25};
      out.push_back(a);
    }
  }
}

OpenWorldH2hCandidate OpenWorldTrafficHost::nearest_h2h_candidate(const drive::Vec3& player_pos, double player_heading,
                                                                  double max_dist_m, double sim_time) const {
  OpenWorldH2hCandidate best{};
  if (!festival_) return best;
  const auto hud = festival_->hud(sim_time);
  const double pfx = std::sin(player_heading), pfz = std::cos(player_heading);
  for (const auto& fc : festival_->cars()) {
    if (fc.in_h2h || is_drivatar_hidden(fc.id)) continue;
    const double dx = fc.position.x - player_pos.x;
    const double dz = fc.position.z - player_pos.z;
    const double dist = std::hypot(dx, dz);
    const bool in_box = hud.prompt_visible && hud.prompt_car_id == fc.id;
    if (!in_box && dist > max_dist_m) continue;
    const double ahead_dot = (dx * pfx + dz * pfz) / std::max(dist, 1.0);
    if (!in_box && ahead_dot < -0.25) continue;
    const bool prefer = !best.valid || (in_box && !best.in_activation_box) ||
                        ((in_box == best.in_activation_box) && dist < best.distance_m);
    if (prefer) {
      best.valid = true;
      best.drivatar_id = fc.id;
      best.driver_name = fc.spec.driver_name;
      best.car_class = fc.spec.car_class;
      best.car_media = fc.spec.car_media;
      best.pi = fc.spec.pi;
      best.wager_credits = freeroam::h2h_wager_credits(player_pi_, fc.spec.pi, difficulty_scale_);
      best.distance_m = dist;
      best.position = {fc.position.x, fc.position.y, fc.position.z};
      best.heading_rad = fc.heading;
      best.speed_mps = fc.speed;
      best.in_activation_box = in_box;
    }
  }
  return best;
}

OpenWorldDopplerSample OpenWorldTrafficHost::compute_doppler_passby(const drive::Vec3& player_pos,
                                                                    const drive::Vec3& player_vel) const {
  OpenWorldDopplerSample out{};
  constexpr double kMaxDistM = 28.0;
  double best_dist = kMaxDistM;
  auto eval = [&](const drive::Vec3& pos, const drive::Vec3& vel) {
    const double dx = pos.x - player_pos.x, dy = pos.y - player_pos.y, dz = pos.z - player_pos.z;
    const double dist = std::sqrt(dx * dx + dy * dy + dz * dz);
    if (dist >= best_dist || dist < 0.25) return;
    const double rvx = vel.x - player_vel.x, rvy = vel.y - player_vel.y, rvz = vel.z - player_vel.z;
    const double rel_speed = std::sqrt(rvx * rvx + rvy * rvy + rvz * rvz);
    if (rel_speed < 2.0) return;
    best_dist = dist;
    out.nearest_dist_m = dist;
    const double prox = std::clamp(1.0 - dist / kMaxDistM, 0.0, 1.0);
    const double spd_w = std::clamp(rel_speed / 36.0, 0.0, 1.0);
    out.passby_01 = float(std::clamp(prox * std::sqrt(prox) * (0.25 + 0.75 * spd_w), 0.0, 1.0));
    const double v_closing = -(dx * rvx + dy * rvy + dz * rvz) / std::max(dist, 0.5);
    out.closing_speed_mps = v_closing;
    out.doppler_shift = float(std::clamp(v_closing / 55.0, -1.0, 1.0));
  };
  if (population_) {
    for (const auto& c : population_->cars()) {
      if (const drive::Vehicle* b = bodies_ ? bodies_->body(c.id) : nullptr) {
        eval(b->position(), b->velocity());
      } else {
        eval({c.position.x, c.position.y, c.position.z},
             {std::sin(c.heading) * c.speed, 0.0, std::cos(c.heading) * c.speed});
      }
    }
  }
  if (festival_) {
    for (const auto& fc : festival_->cars()) {
      if (is_drivatar_hidden(fc.id)) continue;
      eval({fc.position.x, fc.position.y, fc.position.z}, {fc.vx, fc.vy, fc.vz});
    }
  }
  return out;
}

}  // namespace carview
