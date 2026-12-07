#include "titles/fh2/fh2_road_director.h"

#include <algorithm>
#include <cmath>

namespace carview {
namespace {

bool is_finite_vec(const drive::Vec3& v) {
  return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

double vec_len(const drive::Vec3& v) {
  return std::sqrt(drive::dot(v, v));
}

drive::Quat yaw_quat(double heading_rad) {
  return {0.0, std::sin(heading_rad * 0.5), 0.0, std::cos(heading_rad * 0.5)};
}

struct Obb3D {
  drive::Vec3 c{};
  drive::Vec3 u[3]{};
  drive::Vec3 e{};
};

Obb3D obb_from_vehicle(const drive::Vehicle& v) {
  const auto& p = v.params();
  const drive::Vec3 local{0.0, p.sill_height + 0.5 * p.size.y, p.body_box_z};
  Obb3D b{};
  b.c = v.position() + drive::rotate(v.orientation(), local);
  b.u[0] = drive::rotate(v.orientation(), {1.0, 0.0, 0.0});
  b.u[1] = drive::rotate(v.orientation(), {0.0, 1.0, 0.0});
  b.u[2] = drive::rotate(v.orientation(), {0.0, 0.0, 1.0});
  b.e = {0.5 * p.size.x, 0.5 * p.size.y, 0.5 * p.size.z};
  return b;
}

drive::Quat effective_actor_orientation(const drive::Quat& ori, double heading) {
  const bool near_identity =
      std::fabs(ori.x) < 1e-7 && std::fabs(ori.y) < 1e-7 && std::fabs(ori.z) < 1e-7 && std::fabs(ori.w - 1.0) < 1e-7;
  if (near_identity && std::fabs(heading) > 1e-6) {
    return yaw_quat(heading);
  }
  const double len = std::sqrt(ori.x * ori.x + ori.y * ori.y + ori.z * ori.z + ori.w * ori.w);
  if (len < 1e-7) return yaw_quat(heading);
  return {ori.x / len, ori.y / len, ori.z / len, ori.w / len};
}

Obb3D obb_from_road_actor(const drive::Vec3& pos, const drive::Quat& ori, double heading,
                          const drive::Vec3& half_extents) {
  constexpr double kActorSillM = 0.25;
  const drive::Quat eff_ori = effective_actor_orientation(ori, heading);
  Obb3D b{};
  b.c = pos + drive::rotate(eff_ori, {0.0, kActorSillM + half_extents.y, 0.0});
  b.u[0] = drive::rotate(eff_ori, {1.0, 0.0, 0.0});
  b.u[1] = drive::rotate(eff_ori, {0.0, 1.0, 0.0});
  b.u[2] = drive::rotate(eff_ori, {0.0, 0.0, 1.0});
  b.e = half_extents;
  return b;
}

double obb_radius_on_axis(const Obb3D& b, const drive::Vec3& axis) {
  return b.e.x * std::fabs(drive::dot(b.u[0], axis)) + b.e.y * std::fabs(drive::dot(b.u[1], axis)) +
         b.e.z * std::fabs(drive::dot(b.u[2], axis));
}

bool obb_overlap_3d(const Obb3D& a, const Obb3D& b) {
  const drive::Vec3 d = b.c - a.c;
  const double max_reach = (a.e.x + a.e.y + a.e.z) + (b.e.x + b.e.y + b.e.z);
  if (drive::dot(d, d) > max_reach * max_reach) return false;

  auto separated = [&](const drive::Vec3& axis) -> bool {
    if (drive::dot(axis, axis) < 1e-10) return false;
    return std::fabs(drive::dot(d, axis)) >= obb_radius_on_axis(a, axis) + obb_radius_on_axis(b, axis);
  };

  for (int i = 0; i < 3; ++i) {
    if (separated(a.u[i]) || separated(b.u[i])) return false;
  }
  for (int i = 0; i < 3; ++i) {
    for (int j = 0; j < 3; ++j) {
      if (separated(drive::cross(a.u[i], b.u[j]))) return false;
    }
  }
  return true;
}

void obb_horiz_basis(const Obb3D& q, double& fx, double& fz, double& rx, double& rz) {
  const double fl = std::hypot(q.u[2].x, q.u[2].z);
  if (fl > 1e-4) {
    fx = q.u[2].x / fl;
    fz = q.u[2].z / fl;
  } else {
    fx = 0.0;
    fz = 1.0;
  }
  rx = fz;
  rz = -fx;
}

bool sat_obb_3d_contact(const Obb3D& a, const drive::Vec3& va, const Obb3D& b, const drive::Vec3& vb,
                        drive::Vec3& out_normal, double& out_depth) {
  if (!obb_overlap_3d(a, b)) return false;

  double afx = 0.0, afz = 1.0, arx = 1.0, arz = 0.0;
  double bfx = 0.0, bfz = 1.0, brx = 1.0, brz = 0.0;
  obb_horiz_basis(a, afx, afz, arx, arz);
  obb_horiz_basis(b, bfx, bfz, brx, brz);

  const double dx = b.c.x - a.c.x;
  const double dy = b.c.y - a.c.y;
  const double dz = b.c.z - a.c.z;
  const double px = dx - (vb.x - va.x) * drive::Vehicle::kStep;
  const double py = dy - (vb.y - va.y) * drive::Vehicle::kStep;
  const double pz = dz - (vb.z - va.z) * drive::Vehicle::kStep;

  const double axes[4][2] = {{afx, afz}, {arx, arz}, {bfx, bfz}, {brx, brz}};
  double best_prev = 1e30;
  double depth = 0.0;
  double nx = 0.0, ny = 0.0, nz = 0.0;

  for (const auto& ax : axes) {
    auto extent = [&](const Obb3D& q) {
      return q.e.x * std::fabs(q.u[0].x * ax[0] + q.u[0].z * ax[1]) +
             q.e.y * std::fabs(q.u[1].x * ax[0] + q.u[1].z * ax[1]) +
             q.e.z * std::fabs(q.u[2].x * ax[0] + q.u[2].z * ax[1]);
    };
    const double reach = extent(a) + extent(b);
    const double dist = dx * ax[0] + dz * ax[1];
    const double cur_overlap = reach - std::fabs(dist);
    if (cur_overlap <= 0.0) return false;
    const double prev = px * ax[0] + pz * ax[1];
    const double overlap_prev = reach - std::fabs(prev);
    if (overlap_prev < best_prev) {
      best_prev = overlap_prev;
      const double s = (std::fabs(dist) > 1e-6) ? (dist < 0.0 ? -1.0 : 1.0) : (prev < 0.0 ? -1.0 : 1.0);
      nx = ax[0] * s;
      nz = ax[1] * s;
      depth = cur_overlap;
    }
  }

  const double half_ha = std::fabs(a.u[0].y) * a.e.x + std::fabs(a.u[1].y) * a.e.y + std::fabs(a.u[2].y) * a.e.z;
  const double half_hb = std::fabs(b.u[0].y) * b.e.x + std::fabs(b.u[1].y) * b.e.y + std::fabs(b.u[2].y) * b.e.z;
  const double reach_y = half_ha + half_hb;
  const double overlap_prev_y = reach_y - std::fabs(py);
  if (overlap_prev_y < best_prev && overlap_prev_y <= 0.05) {
    const double sy = (std::fabs(dy) > 1e-6) ? (dy < 0.0 ? -1.0 : 1.0) : (py < 0.0 ? -1.0 : 1.0);
    nx = 0.0;
    ny = sy;
    nz = 0.0;
    depth = reach_y - std::fabs(dy);
  }

  out_normal = {nx, ny, nz};
  out_depth = depth;
  return depth > 0.0;
}

drive::Vec3 closest_point_on_obb(const Obb3D& b, const drive::Vec3& pt) {
  const drive::Vec3 rel = pt - b.c;
  const double q0 = std::clamp(drive::dot(rel, b.u[0]), -b.e.x, b.e.x);
  const double q1 = std::clamp(drive::dot(rel, b.u[1]), -b.e.y, b.e.y);
  const double q2 = std::clamp(drive::dot(rel, b.u[2]), -b.e.z, b.e.z);
  return b.c + b.u[0] * q0 + b.u[1] * q1 + b.u[2] * q2;
}

template <typename ActorT>
void separate_vehicle_and_actor(drive::Vehicle& veh, ActorT& actor, drive::Vec3& normal, double depth, double inv_ma,
                                double inv_mb) {
  const double push = std::clamp(depth - 0.005, 0.0, 2.0);
  if (std::fabs(normal.y) > 0.72) {
    if (normal.y > 0.0) {
      actor.position.y += push;
    } else {
      veh.translate({0.0, push, 0.0});
    }
    return;
  }
  drive::Vec3 horiz_n{normal.x, 0.0, normal.z};
  const double hlen = std::hypot(horiz_n.x, horiz_n.z);
  if (hlen > 1e-6) {
    normal = {horiz_n.x / hlen, 0.0, horiz_n.z / hlen};
  }
  veh.translate(normal * (-push * inv_ma / (inv_ma + inv_mb)));
  actor.position = actor.position + normal * (push * inv_mb / (inv_ma + inv_mb));
}

template <typename ActorT>
void apply_road_collision_impulse(drive::Vehicle& veh, bool involves_player, ActorT& actor,
                                  const drive::Vec3& contact_pt, const drive::Vec3& normal, double mass_b,
                                  double inv_mb, double sim_time_s, double& out_impulse, double& out_closing) {
  out_impulse = 0.0;
  out_closing = 0.0;

  const drive::Vec3 actor_com{actor.position.x, actor.position.y + 0.55, actor.position.z};
  const drive::Vec3 r_b = contact_pt - actor_com;
  const drive::Vec3 v_b = actor.velocity + drive::cross({0.0, actor.yaw_rate, 0.0}, r_b);
  const drive::Vec3 rel = v_b - veh.point_velocity(contact_pt);
  const double vn = drive::dot(rel, normal);

  const double w = 2.0 * actor.half_extents.x;
  const double l = 2.0 * actor.half_extents.z;
  const double inertia_yb = std::max(500.0, mass_b * (w * w + l * l) / 12.0);
  const double angular_scale_veh = involves_player ? 0.16 : 0.08;
  const double ia = veh.inverse_mass_along(contact_pt, normal, angular_scale_veh);
  const double r_cross_n_y = r_b.z * normal.x - r_b.x * normal.z;
  const double ib = inv_mb + (r_cross_n_y * r_cross_n_y) / inertia_yb;

  if (!std::isfinite(vn) || vn >= 0.0 || !std::isfinite(ia) || (ia + ib) <= 1e-12) return;

  constexpr double kRestitution = 0.28;
  constexpr double kFriction = 0.32;
  out_closing = -vn;
  out_impulse = -(1.0 + kRestitution) * vn / (ia + ib);
  if (!std::isfinite(out_impulse) || out_impulse <= 0.0) {
    out_impulse = 0.0;
    return;
  }

  veh.apply_impulse(contact_pt, normal * (-out_impulse), angular_scale_veh);
  actor.velocity.x += normal.x * (out_impulse * inv_mb);
  actor.velocity.z += normal.z * (out_impulse * inv_mb);
  actor.velocity.y = 0.0;
  double delta_yaw = (r_b.z * (normal.x * out_impulse) - r_b.x * (normal.z * out_impulse)) / inertia_yb;

  drive::Vec3 t = rel - normal * vn;
  if (std::fabs(normal.y) <= 0.72) t.y = 0.0;
  const double tl = vec_len(t);
  if (tl > 1e-5 && std::isfinite(tl)) {
    t = t * (1.0 / tl);
    const double r_cross_t_y = r_b.z * t.x - r_b.x * t.z;
    const double it =
        veh.inverse_mass_along(contact_pt, t, angular_scale_veh) + inv_mb + (r_cross_t_y * r_cross_t_y) / inertia_yb;
    if (std::isfinite(it) && it > 1e-12) {
      const double jt = std::min(kFriction * out_impulse, tl / it);
      if (std::isfinite(jt) && jt > 0.0) {
        veh.apply_impulse(contact_pt, t * jt, angular_scale_veh);
        actor.velocity.x -= t.x * (jt * inv_mb);
        actor.velocity.z -= t.z * (jt * inv_mb);
        delta_yaw -= (r_b.z * (t.x * jt) - r_b.x * (t.z * jt)) / inertia_yb;
      }
    }
  }

  if (out_impulse > 450.0 || out_closing > 1.5) {
    const double stun_dur =
        std::clamp(Fh2RoadAiSystem::kStunMinSec +
                       (out_closing / 25.0) * (Fh2RoadAiSystem::kStunMaxSec - Fh2RoadAiSystem::kStunMinSec),
                   Fh2RoadAiSystem::kStunMinSec, Fh2RoadAiSystem::kStunMaxSec);
    actor.stun_timer_s = std::max(actor.stun_timer_s, stun_dur);
    if (out_closing >= 6.0 && std::fabs(delta_yaw) < 0.65) {
      const double side_sign = (r_cross_n_y >= 0.0) ? ((actor.id % 2u == 0u) ? 1.0 : -1.0) : -1.0;
      delta_yaw += side_sign * std::clamp(out_closing * 0.09, 0.75, 2.2);
    }
    actor.yaw_rate = std::clamp(actor.yaw_rate + delta_yaw, -5.5, 5.5);
    actor.spin_yaw_rate = actor.yaw_rate;
    actor.speed = std::hypot(actor.velocity.x, actor.velocity.z);
    actor.braking = true;
    actor.last_hit_time_s = sim_time_s;
    actor.orientation = yaw_quat(actor.heading);
  }
}

template <typename ActorT>
bool resolve_vehicle_vs_road_actor(drive::Vehicle& veh, bool involves_player, size_t race_ai_index, ActorT& actor,
                                   bool is_drivatar, size_t actor_index, double sim_time_s,
                                   RoadCollisionEvent& out_ev) {
  if (!actor.active) return false;
  if (!is_finite_vec(veh.position()) || !is_finite_vec(veh.velocity()) || !is_finite_vec(actor.position)) {
    return false;
  }

  if (actor.stun_timer_s <= 0.0 && std::hypot(actor.velocity.x, actor.velocity.z) < 1e-6 && actor.speed > 1e-4) {
    actor.velocity = {std::sin(actor.heading) * actor.speed, 0.0, std::cos(actor.heading) * actor.speed};
  }

  const Obb3D box_a = obb_from_vehicle(veh);
  const Obb3D box_b = obb_from_road_actor(actor.position, actor.orientation, actor.heading, actor.half_extents);
  drive::Vec3 normal{};
  double depth = 0.0;
  if (!sat_obb_3d_contact(box_a, veh.velocity(), box_b, actor.velocity, normal, depth)) return false;

  const drive::Vec3 contact_pt = (closest_point_on_obb(box_a, box_b.c) + closest_point_on_obb(box_b, box_a.c)) * 0.5;
  const double mass_a = std::max(300.0, veh.params().mass);
  const double mass_b = std::max(300.0, actor.mass_kg);
  const double inv_ma = 1.0 / mass_a;
  const double inv_mb = 1.0 / mass_b;

  separate_vehicle_and_actor(veh, actor, normal, depth, inv_ma, inv_mb);

  double impulse_j = 0.0;
  double closing_speed = 0.0;
  apply_road_collision_impulse(veh, involves_player, actor, contact_pt, normal, mass_b, inv_mb, sim_time_s, impulse_j,
                               closing_speed);

  out_ev = RoadCollisionEvent{};
  out_ev.relative_speed_mps = closing_speed;
  out_ev.impulse_ns = impulse_j;
  out_ev.is_drivatar = is_drivatar;
  out_ev.actor_index = actor_index;
  out_ev.actor_id = actor.id;
  out_ev.involves_player = involves_player;
  out_ev.race_ai_index = race_ai_index;
  out_ev.contact_point = contact_pt;
  out_ev.contact_normal = normal;
  return (impulse_j > 0.0 || closing_speed > 0.0);
}

}  // namespace

drive::Quat quat_mul_norm(const drive::Quat& a, const drive::Quat& b) {
  drive::Quat q{
      a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
      a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
      a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
      a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z,
  };
  const double len = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
  if (len > 1e-9) {
    q.x /= len;
    q.y /= len;
    q.z /= len;
    q.w /= len;
  } else {
    q = {0.0, 0.0, 0.0, 1.0};
  }
  return q;
}

void ground_road_vehicle_4wheels(const world::ICollisionWorld& col, double x, double z, double fallback_y,
                                 double heading, double& out_y, drive::Quat& out_ori) {
  const double fx = std::sin(heading);
  const double fz = std::cos(heading);
  const double rx = fz;
  const double rz = -fx;
  constexpr double kHalfWb = 1.30;
  constexpr double kHalfTr = 0.80;

  double center_y = fallback_y;
  const bool have_center = col.sample_height(x, z, center_y);
  auto sample_wheel = [&](double lx, double lz) -> double {
    const double wx = x + rx * lx + fx * lz;
    const double wz = z + rz * lx + fz * lz;
    double wy = center_y;
    if (col.sample_height(wx, wz, wy) && std::fabs(wy - center_y) < 1.8) {
      return wy;
    }
    return center_y;
  };
  const double y_fl = sample_wheel(-kHalfTr, kHalfWb);
  const double y_fr = sample_wheel(kHalfTr, kHalfWb);
  const double y_rl = sample_wheel(-kHalfTr, -kHalfWb);
  const double y_rr = sample_wheel(kHalfTr, -kHalfWb);
  out_y = have_center ? (0.25 * (y_fl + y_fr + y_rl + y_rr)) : fallback_y;

  const double y_front = 0.5 * (y_fl + y_fr);
  const double y_rear = 0.5 * (y_rl + y_rr);
  const double y_right = 0.5 * (y_fr + y_rr);
  const double y_left = 0.5 * (y_fl + y_rl);
  const double slope_pitch = std::clamp(std::atan2(y_front - y_rear, 2.0 * kHalfWb), -0.26, 0.26);
  const double slope_roll = std::clamp(std::atan2(y_right - y_left, 2.0 * kHalfTr), -0.22, 0.22);

  const drive::Quat q_yaw{0.0, std::sin(heading * 0.5), 0.0, std::cos(heading * 0.5)};
  const drive::Quat q_pitch{std::sin(-slope_pitch * 0.5), 0.0, 0.0, std::cos(-slope_pitch * 0.5)};
  const drive::Quat q_roll{0.0, 0.0, std::sin(slope_roll * 0.5), std::cos(slope_roll * 0.5)};
  out_ori = quat_mul_norm(q_yaw, quat_mul_norm(q_pitch, q_roll));
}

void Fh2RoadAiSystem::resolve_player_and_ai_collisions(drive::Vehicle& player, std::span<drive::Vehicle*> race_ai,
                                                       double sim_time_s, std::vector<RoadCollisionEvent>& out_events) {
  auto check_vehicle = [&](drive::Vehicle& veh, bool is_player, size_t ai_idx) {
    for (size_t i = 0; i < traffic_.size(); ++i) {
      RoadCollisionEvent ev{};
      if (resolve_vehicle_vs_road_actor(veh, is_player, ai_idx, traffic_[i], false, i, sim_time_s, ev)) {
        out_events.push_back(ev);
      }
    }
    for (size_t i = 0; i < drivatars_.size(); ++i) {
      RoadCollisionEvent ev{};
      if (resolve_vehicle_vs_road_actor(veh, is_player, ai_idx, drivatars_[i], true, i, sim_time_s, ev)) {
        out_events.push_back(ev);
      }
    }
  };

  check_vehicle(player, true, 0u);
  for (size_t ai_idx = 0; ai_idx < race_ai.size(); ++ai_idx) {
    drive::Vehicle* ai_v = race_ai[ai_idx];
    if (!ai_v || ai_v == &player) continue;
    check_vehicle(*ai_v, false, ai_idx);
  }
}

}  // namespace carview
