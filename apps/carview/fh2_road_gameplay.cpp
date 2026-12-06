#include "fh2_road_gameplay.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace carview {
namespace {

constexpr double kPi = 3.14159265358979323846;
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

// Full 15-axis 3D OBB SAT overlap test (prevents phantom mid-air collisions when jumping over cars).
bool obb_overlap_3d(const Obb3D& a, const Obb3D& b) {
  const drive::Vec3 d = b.c - a.c;
  const double max_reach = (a.e.x + a.e.y + a.e.z) + (b.e.x + b.e.y + b.e.z);
  if (drive::dot(d, d) > max_reach * max_reach) return false;

  auto separated = [&](const drive::Vec3& axis) -> bool {
    const double len2 = drive::dot(axis, axis);
    if (len2 < 1e-10) return false;
    const double reach = obb_radius_on_axis(a, axis) + obb_radius_on_axis(b, axis);
    return std::fabs(drive::dot(d, axis)) >= reach;
  };

  for (int i = 0; i < 3; ++i) {
    if (separated(a.u[i])) return false;
    if (separated(b.u[i])) return false;
  }
  for (int i = 0; i < 3; ++i) {
    for (int j = 0; j < 3; ++j) {
      if (separated(drive::cross(a.u[i], b.u[j]))) return false;
    }
  }
  return true;
}

// Resolves 3D OBB contact normal & penetration depth using previous-step relative position
// so deep high-speed overlaps resolve along the true horizontal approach axis rather than
// erroneously snapping vertically along the thinner car height axis.
bool sat_obb_3d_contact(const Obb3D& a, const drive::Vec3& va, const Obb3D& b, const drive::Vec3& vb,
                        drive::Vec3& out_normal, double& out_depth) {
  if (!obb_overlap_3d(a, b)) return false;

  auto horiz_basis = [](const Obb3D& q, double& fx, double& fz, double& rx, double& rz) {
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
  };

  double afx = 0.0, afz = 1.0, arx = 1.0, arz = 0.0;
  double bfx = 0.0, bfz = 1.0, brx = 1.0, brz = 0.0;
  horiz_basis(a, afx, afz, arx, arz);
  horiz_basis(b, bfx, bfz, brx, brz);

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

  // Only resolve vertically when boxes were vertically separated a step ago (roof landing).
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
bool resolve_vehicle_vs_road_actor(drive::Vehicle& veh, bool involves_player, size_t race_ai_index, ActorT& actor,
                                   bool is_drivatar, size_t actor_index, double sim_time_s,
                                   RoadCollisionEvent& out_ev) {
  if (!actor.active) return false;
  if (!is_finite_vec(veh.position()) || !is_finite_vec(veh.velocity()) || !is_finite_vec(actor.position)) {
    return false;
  }

  // Ensure actor linear velocity is populated from cruise speed if not yet initialized.
  if (actor.stun_timer_s <= 0.0 && std::hypot(actor.velocity.x, actor.velocity.z) < 1e-6 && actor.speed > 1e-4) {
    actor.velocity = {std::sin(actor.heading) * actor.speed, 0.0, std::cos(actor.heading) * actor.speed};
  }

  const Obb3D box_a = obb_from_vehicle(veh);
  const Obb3D box_b = obb_from_road_actor(actor.position, actor.orientation, actor.heading, actor.half_extents);
  drive::Vec3 normal{};
  double depth = 0.0;
  if (!sat_obb_3d_contact(box_a, veh.velocity(), box_b, actor.velocity, normal, depth)) return false;

  // Approximate contact point as midpoint of clamped mutual closest points.
  const drive::Vec3 pt_a = closest_point_on_obb(box_a, box_b.c);
  const drive::Vec3 pt_b = closest_point_on_obb(box_b, box_a.c);
  const drive::Vec3 contact_pt = (pt_a + pt_b) * 0.5;

  const double mass_a = std::max(300.0, veh.params().mass);
  const double mass_b = std::max(300.0, actor.mass_kg);
  const double inv_ma = 1.0 / mass_a;
  const double inv_mb = 1.0 / mass_b;

  // Positional separation weighted by inverse mass; never shove grounded cars downward through terrain.
  const double push = std::clamp(depth - 0.005, 0.0, 2.0);
  if (std::fabs(normal.y) > 0.72) {
    if (normal.y > 0.0) {
      actor.position.y += push;
    } else {
      veh.translate({0.0, push, 0.0});
    }
  } else {
    drive::Vec3 horiz_n{normal.x, 0.0, normal.z};
    const double hlen = std::hypot(horiz_n.x, horiz_n.z);
    if (hlen > 1e-6) {
      horiz_n = {horiz_n.x / hlen, 0.0, horiz_n.z / hlen};
      normal = horiz_n;
    }
    veh.translate(normal * (-push * inv_ma / (inv_ma + inv_mb)));
    actor.position = actor.position + normal * (push * inv_mb / (inv_ma + inv_mb));
  }

  const drive::Vec3 actor_com{actor.position.x, actor.position.y + 0.55, actor.position.z};
  const drive::Vec3 r_b = contact_pt - actor_com;
  const drive::Vec3 actor_ang{0.0, actor.yaw_rate, 0.0};
  const drive::Vec3 v_b = actor.velocity + drive::cross(actor_ang, r_b);
  const drive::Vec3 v_a = veh.point_velocity(contact_pt);
  const drive::Vec3 rel = v_b - v_a;
  const double vn = drive::dot(rel, normal);

  const double w = 2.0 * actor.half_extents.x;
  const double l = 2.0 * actor.half_extents.z;
  const double inertia_yb = std::max(500.0, mass_b * (w * w + l * l) / 12.0);

  const double angular_scale_veh = involves_player ? 0.16 : 0.08;
  const double ia = veh.inverse_mass_along(contact_pt, normal, angular_scale_veh);
  const double r_cross_n_y = r_b.z * normal.x - r_b.x * normal.z;
  const double ib = inv_mb + (r_cross_n_y * r_cross_n_y) / inertia_yb;

  double impulse_j = 0.0;
  double closing_speed = 0.0;
  if (std::isfinite(vn) && vn < 0.0 && std::isfinite(ia) && (ia + ib) > 1e-12) {
    constexpr double kRestitution = 0.28;
    constexpr double kFriction = 0.32;
    closing_speed = -vn;
    impulse_j = -(1.0 + kRestitution) * vn / (ia + ib);
    if (std::isfinite(impulse_j) && impulse_j > 0.0) {
      // Apply equal & opposite normal impulse to player/race vehicle and struck road actor.
      veh.apply_impulse(contact_pt, normal * (-impulse_j), angular_scale_veh);

      actor.velocity.x += normal.x * (impulse_j * inv_mb);
      actor.velocity.z += normal.z * (impulse_j * inv_mb);
      actor.velocity.y = 0.0;

      double delta_yaw = (r_b.z * (normal.x * impulse_j) - r_b.x * (normal.z * impulse_j)) / inertia_yb;

      // Tangential friction impulse for glancing side-swipes and spin-inducing PIT maneuvers.
      drive::Vec3 t = rel - normal * vn;
      if (std::fabs(normal.y) <= 0.72) t.y = 0.0;
      const double tl = vec_len(t);
      if (tl > 1e-5 && std::isfinite(tl)) {
        t = t * (1.0 / tl);
        const double r_cross_t_y = r_b.z * t.x - r_b.x * t.z;
        const double it = veh.inverse_mass_along(contact_pt, t, angular_scale_veh) + inv_mb +
                          (r_cross_t_y * r_cross_t_y) / inertia_yb;
        if (std::isfinite(it) && it > 1e-12) {
          const double jt = std::min(kFriction * impulse_j, tl / it);
          if (std::isfinite(jt) && jt > 0.0) {
            veh.apply_impulse(contact_pt, t * jt, angular_scale_veh);
            actor.velocity.x -= t.x * (jt * inv_mb);
            actor.velocity.z -= t.z * (jt * inv_mb);
            delta_yaw -= (r_b.z * (t.x * jt) - r_b.x * (t.z * jt)) / inertia_yb;
          }
        }
      }

      // Knock struck traffic/Drivatar into a damped skid & spinout stun (2.5-4.0 s) on real impacts.
      if (impulse_j > 450.0 || closing_speed > 1.5) {
        const double stun_dur =
            std::clamp(Fh2RoadAiSystem::kStunMinSec +
                           (closing_speed / 25.0) * (Fh2RoadAiSystem::kStunMaxSec - Fh2RoadAiSystem::kStunMinSec),
                       Fh2RoadAiSystem::kStunMinSec, Fh2RoadAiSystem::kStunMaxSec);
        actor.stun_timer_s = std::max(actor.stun_timer_s, stun_dur);

        // High-speed square impacts still induce a realistic destabilizing kick if geometric lever arm is tiny.
        if (closing_speed >= 6.0 && std::fabs(delta_yaw) < 0.65) {
          const double side_sign = (r_cross_n_y >= 0.0) ? ((actor.id % 2u == 0u) ? 1.0 : -1.0) : -1.0;
          delta_yaw += side_sign * std::clamp(closing_speed * 0.09, 0.75, 2.2);
        }

        actor.yaw_rate = std::clamp(actor.yaw_rate + delta_yaw, -5.5, 5.5);
        actor.spin_yaw_rate = actor.yaw_rate;
        actor.speed = std::hypot(actor.velocity.x, actor.velocity.z);
        actor.braking = true;
        actor.last_hit_time_s = sim_time_s;
        actor.orientation = yaw_quat(actor.heading);
      }
    }
  }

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

// ---------------------------------------------------------------------------
// 1. Fh2RoadAiSystem
// ---------------------------------------------------------------------------

void Fh2RoadAiSystem::reset() {
  traffic_.clear();
  drivatars_.clear();
  rng_ = 0x464832524F414453ULL;
  initialized_ = false;
}

double Fh2RoadAiSystem::wrap_angle(double a) {
  while (a > kPi) a -= 2.0 * kPi;
  while (a < -kPi) a += 2.0 * kPi;
  return a;
}

double Fh2RoadAiSystem::lerp_angle(double a, double b, double t) {
  return a + wrap_angle(b - a) * t;
}

uint32_t Fh2RoadAiSystem::next_rand_u32() {
  rng_ ^= rng_ << 13;
  rng_ ^= rng_ >> 7;
  rng_ ^= rng_ << 17;
  return static_cast<uint32_t>(rng_ & 0xFFFFFFFFULL);
}

void Fh2RoadAiSystem::populate_initial(const traffic::Roads* roads, const world::ICollisionWorld& col,
                                       const drive::Vec3& player_pos, double player_heading) {
  traffic_.clear();
  drivatars_.clear();
  rng_ = 0x464832524F414453ULL;

  static const std::array<std::array<float, 3>, 10> kTrafficPaints{{
      {0.90f, 0.91f, 0.93f},  // Alpine White
      {0.64f, 0.68f, 0.72f},  // Mediterranean Silver
      {0.24f, 0.27f, 0.31f},  // Slate Grey
      {0.10f, 0.22f, 0.44f},  // Midnight Navy
      {0.22f, 0.34f, 0.24f},  // Tuscan Olive
      {0.46f, 0.10f, 0.14f},  // Deep Burgundy
      {0.76f, 0.68f, 0.50f},  // Riviera Champagne
      {0.34f, 0.54f, 0.72f},  // Glacier Blue
      {0.16f, 0.18f, 0.21f},  // Graphite Metallic
      {0.74f, 0.16f, 0.14f},  // Classic Red
  }};

  struct DrivatarSeed {
    const char* name;
    const char* car_class;
    int pi;
    double cruise_mps;
    std::array<float, 3> paint;
  };
  static const std::array<DrivatarSeed, kDrivatarCount> kDrivatarRoster{{
      {"LUCA ROSSI", "A", 784, 29.0, {0.86f, 0.11f, 0.10f}},
      {"CAMILLE LAURENT", "S1", 845, 33.0, {0.10f, 0.42f, 0.90f}},
      {"MATTEO CONTI", "S1", 872, 35.0, {0.96f, 0.78f, 0.08f}},
      {"SOPHIE MOREAU", "A", 765, 27.5, {0.94f, 0.94f, 0.96f}},
      {"MARCO BIANCHI", "S2", 918, 38.0, {0.98f, 0.44f, 0.06f}},
      {"ELENA RICCI", "B", 695, 24.5, {0.18f, 0.76f, 0.24f}},
  }};

  const bool have_roads = (roads != nullptr && !roads->roads().empty());
  const double pfx = std::sin(player_heading);
  const double pfz = std::cos(player_heading);
  const double prx = pfz;
  const double prz = -pfx;

  traffic::RoadHit player_hit{};
  int player_road = -1;
  int player_dir = 1;
  double player_s = 0.0;
  if (have_roads) {
    player_hit = roads->nearest(player_pos.x, player_pos.z, false, 140.0);
    if (player_hit.road >= 0 && size_t(player_hit.road) < roads->roads().size()) {
      player_road = player_hit.road;
      player_s = player_hit.s;
      std::array<double, 2> rtan{0.0, 1.0};
      (void)roads->point_at(player_road, player_s, nullptr, &rtan);
      player_dir = (rtan[0] * pfx + rtan[1] * pfz >= 0.0) ? 1 : -1;
    }
  }

  auto has_clearance = [&](double x, double z, double min_player_d, double min_car_d) -> bool {
    if (std::hypot(x - player_pos.x, z - player_pos.z) < min_player_d) return false;
    for (const auto& t : traffic_) {
      if (t.active && std::hypot(x - t.position.x, z - t.position.z) < min_car_d) return false;
    }
    for (const auto& d : drivatars_) {
      if (d.active && std::hypot(x - d.position.x, z - d.position.z) < min_car_d) return false;
    }
    return true;
  };

  auto place_on_road = [&](int road_idx, double s, int dir, double lat, const world::ICollisionWorld& c,
                           drive::Vec3& out_pos, drive::Quat& out_ori, double& out_head) -> bool {
    if (!have_roads || road_idx < 0 || size_t(road_idx) >= roads->roads().size()) return false;
    std::array<double, 2> tan{0.0, 1.0};
    const traffic::P3 pt = roads->point_at(road_idx, s, nullptr, &tan);
    const double fx = tan[0] * double(dir);
    const double fz = tan[1] * double(dir);
    const auto rgt = traffic::right_of(fx, fz);
    const double wx = pt.x + rgt[0] * lat;
    const double wz = pt.z + rgt[1] * lat;
    double gy = pt.y;
    if (!c.sample_height(wx, wz, gy)) {
      if (std::hypot(wx - player_pos.x, wz - player_pos.z) < 220.0) return false;
    }
    out_head = std::atan2(fx, fz);
    double grounded_y = gy;
    ground_road_vehicle_4wheels(c, wx, wz, gy, out_head, grounded_y, out_ori);
    out_pos = {wx, grounded_y, wz};
    return true;
  };

  auto try_add_traffic_at_walk = [&](double dist_along, int walk_dir, int travel_dir, double speed_mps) -> bool {
    if (traffic_.size() >= kTrafficTargetCount) return false;
    if (player_road >= 0) {
      int r = player_road;
      double s = player_s;
      int d = walk_dir;
      if (walk_along(*roads, r, s, d, dist_along, uint32_t(traffic_.size() + 1u))) {
        const auto& rd = roads->roads()[size_t(r)];
        const int car_dir = (travel_dir == walk_dir) ? d : (rd.oneway ? d : -d);
        drive::Vec3 pos{};
        drive::Quat ori{};
        double head = 0.0;
        if (place_on_road(r, s, car_dir, kEuroRightLaneM, col, pos, ori, head) &&
            has_clearance(pos.x, pos.z, 28.0, 20.0)) {
          Fh2TrafficAgent a{};
          a.id = uint32_t(traffic_.size() + 1u);
          a.road = r;
          a.dir = car_dir;
          a.s = s;
          a.lateral = kEuroRightLaneM;
          a.base_speed = speed_mps;
          a.speed = speed_mps;
          a.position = pos;
          a.velocity = {std::sin(head) * speed_mps, 0.0, std::cos(head) * speed_mps};
          a.orientation = ori;
          a.heading = head;
          a.active = true;
          a.asset_slot = traffic_.size();
          a.paint = kTrafficPaints[traffic_.size() % kTrafficPaints.size()];
          traffic_.push_back(a);
          return true;
        }
      }
    }
    return false;
  };

  static constexpr std::array<double, 5> kAheadTrafficDist = {42.0, 74.0, 108.0, 144.0, 188.0};
  for (size_t i = 0; i < kAheadTrafficDist.size(); ++i) {
    const int travel_dir = (i % 2 == 0) ? -player_dir : player_dir;
    const double spd = 14.5 + double(i % 4) * 2.1;
    (void)try_add_traffic_at_walk(kAheadTrafficDist[i], player_dir, travel_dir, spd);
  }

  if (have_roads && traffic_.size() < kTrafficTargetCount) {
    const auto segs = roads->segments_within(player_pos.x, player_pos.z, 300.0);
    if (!segs.empty()) {
      const size_t stride = std::max<size_t>(1, segs.size() / 48u);
      for (size_t pass = 0; pass < 3 && traffic_.size() < kTrafficTargetCount; ++pass) {
        for (size_t idx = pass; idx < segs.size() && traffic_.size() < kTrafficTargetCount; idx += stride) {
          const int r = segs[idx].first;
          const int seg = segs[idx].second;
          if (r < 0 || size_t(r) >= roads->roads().size()) continue;
          const auto& rd = roads->roads()[size_t(r)];
          if (rd.disabled || rd.length < 18.0 || seg < 0 || size_t(seg) >= rd.s.size()) continue;
          const double s = std::clamp(rd.s[size_t(seg)] + 6.0, 2.0, std::max(2.0, rd.length - 2.0));
          const int car_dir = (!rd.oneway && ((traffic_.size() + pass) % 2 == 1)) ? -1 : 1;
          drive::Vec3 pos{};
          drive::Quat ori{};
          double head = 0.0;
          if (!place_on_road(r, s, car_dir, kEuroRightLaneM, col, pos, ori, head)) continue;
          const double pd = std::hypot(pos.x - player_pos.x, pos.z - player_pos.z);
          if (pd < 32.0 || pd > 295.0) continue;
          if (!has_clearance(pos.x, pos.z, 32.0, 22.0)) continue;

          Fh2TrafficAgent a{};
          a.id = uint32_t(traffic_.size() + 1u);
          a.road = r;
          a.dir = car_dir;
          a.s = s;
          a.lateral = kEuroRightLaneM;
          a.base_speed = 13.5 + double(next_rand_u32() % 9u);
          a.speed = a.base_speed;
          a.position = pos;
          a.velocity = {std::sin(head) * a.speed, 0.0, std::cos(head) * a.speed};
          a.orientation = ori;
          a.heading = head;
          a.active = true;
          a.asset_slot = traffic_.size();
          a.paint = kTrafficPaints[traffic_.size() % kTrafficPaints.size()];
          traffic_.push_back(a);
        }
      }
    }
    for (int b = 0; b < 16 && traffic_.size() < kTrafficTargetCount; ++b) {
      const double dist = 48.0 + double(b) * 26.0;
      const int wdir = (b % 2 == 0) ? -player_dir : player_dir;
      const int tdir = (b % 3 == 0) ? -wdir : wdir;
      (void)try_add_traffic_at_walk(dist, wdir, tdir, 14.0 + double(b % 6) * 1.5);
    }
  }

  while (traffic_.size() < kTrafficTargetCount) {
    const size_t idx = traffic_.size();
    const bool oncoming = (idx % 2 == 0);
    const double along =
        (idx < 5) ? (40.0 + double(idx) * 28.0) : ((idx % 3 == 0 ? -1.0 : 1.0) * (50.0 + double(idx) * 19.0));
    const double lat = oncoming ? -kEuroRightLaneM : kEuroRightLaneM;
    const double wx = player_pos.x + pfx * along + prx * lat;
    const double wz = player_pos.z + pfz * along + prz * lat;
    const double head = oncoming ? wrap_angle(player_heading + kPi) : player_heading;
    double gy = player_pos.y;
    drive::Quat ori{};
    ground_road_vehicle_4wheels(col, wx, wz, gy, head, gy, ori);
    Fh2TrafficAgent a{};
    a.id = uint32_t(idx + 1u);
    a.road = -1;
    a.dir = oncoming ? -1 : 1;
    a.lateral = kEuroRightLaneM;
    a.base_speed = 15.0 + double(idx % 5) * 1.6;
    a.speed = a.base_speed;
    a.position = {wx, gy, wz};
    a.velocity = {std::sin(head) * a.speed, 0.0, std::cos(head) * a.speed};
    a.orientation = ori;
    a.heading = head;
    a.active = true;
    a.asset_slot = idx;
    a.paint = kTrafficPaints[idx % kTrafficPaints.size()];
    traffic_.push_back(a);
  }

  static constexpr std::array<double, kDrivatarCount> kDrivatarInitDist = {58.0, 122.0, 186.0, 82.0, 154.0, 215.0};
  for (size_t di = 0; di < kDrivatarCount; ++di) {
    const auto& seed = kDrivatarRoster[di];
    Fh2DrivatarAgent dr{};
    dr.id = uint32_t(100u + di);
    dr.name = seed.name;
    dr.car_class = seed.car_class;
    dr.pi = seed.pi;
    dr.base_speed = seed.cruise_mps;
    dr.speed = seed.cruise_mps;
    dr.lateral = kEuroRightLaneM;
    dr.target_lateral = kEuroRightLaneM;
    dr.asset_slot = di;
    dr.paint = seed.paint;

    bool placed = false;
    if (player_road >= 0 && di < 3u) {
      int r = player_road;
      double s = player_s;
      int d = player_dir;
      if (walk_along(*roads, r, s, d, kDrivatarInitDist[di], dr.id)) {
        const auto& rd = roads->roads()[size_t(r)];
        const int car_dir = (di == 1u && !rd.oneway) ? -d : d;
        if (place_on_road(r, s, car_dir, kEuroRightLaneM, col, dr.position, dr.orientation, dr.heading) &&
            has_clearance(dr.position.x, dr.position.z, 38.0, 18.0)) {
          dr.road = r;
          dr.dir = car_dir;
          dr.s = s;
          dr.velocity = {std::sin(dr.heading) * dr.speed, 0.0, std::cos(dr.heading) * dr.speed};
          dr.active = true;
          placed = true;
        }
      }
    }
    if (!placed && have_roads) {
      const auto segs = roads->segments_within(player_pos.x, player_pos.z, 240.0);
      if (!segs.empty()) {
        const size_t stride = std::max<size_t>(1, segs.size() / 32u);
        for (size_t k = di; k < segs.size(); k += stride) {
          const int r = segs[k].first;
          const int seg = segs[k].second;
          if (r < 0 || size_t(r) >= roads->roads().size()) continue;
          const auto& rd = roads->roads()[size_t(r)];
          if (rd.disabled || rd.length < 24.0 || seg < 0 || size_t(seg) >= rd.s.size()) continue;
          const double s = std::clamp(rd.s[size_t(seg)] + 8.0, 2.0, std::max(2.0, rd.length - 2.0));
          const int car_dir = (!rd.oneway && (di % 2 == 1)) ? -1 : 1;
          if (!place_on_road(r, s, car_dir, kEuroRightLaneM, col, dr.position, dr.orientation, dr.heading)) continue;
          const double pd = std::hypot(dr.position.x - player_pos.x, dr.position.z - player_pos.z);
          if (pd < 42.0 || pd > 235.0) continue;
          if (!has_clearance(dr.position.x, dr.position.z, 42.0, 22.0)) continue;
          dr.road = r;
          dr.dir = car_dir;
          dr.s = s;
          dr.velocity = {std::sin(dr.heading) * dr.speed, 0.0, std::cos(dr.heading) * dr.speed};
          dr.active = true;
          placed = true;
          break;
        }
      }
    }
    if (!placed) {
      const bool ahead = (di < 4u);
      const double along = (ahead ? 1.0 : -1.0) * kDrivatarInitDist[di];
      const double lat = (di % 2 == 0) ? kEuroRightLaneM : -kEuroRightLaneM;
      const double wx = player_pos.x + pfx * along + prx * lat;
      const double wz = player_pos.z + pfz * along + prz * lat;
      const double head = (di % 2 == 0) ? player_heading : wrap_angle(player_heading + kPi);
      double gy = player_pos.y;
      ground_road_vehicle_4wheels(col, wx, wz, gy, head, gy, dr.orientation);
      dr.position = {wx, gy, wz};
      dr.heading = head;
      dr.velocity = {std::sin(head) * dr.speed, 0.0, std::cos(head) * dr.speed};
      dr.road = -1;
      dr.dir = (di % 2 == 0) ? 1 : -1;
      dr.active = true;
    }
    drivatars_.push_back(std::move(dr));
  }
  initialized_ = true;
}

void Fh2RoadAiSystem::step(double dt, const traffic::Roads* roads, const world::ICollisionWorld& col,
                           const drive::Vec3& player_pos, double player_heading, double player_speed) {
  if ((!initialized_ && traffic_.empty() && drivatars_.empty()) || dt <= 0.0) return;
  const bool have_roads = (roads != nullptr && !roads->roads().empty());
  const double pfx = std::sin(player_heading);
  const double pfz = std::cos(player_heading);

  auto nearest_obstacle_ahead = [&](uint32_t self_id, const drive::Vec3& pos, double heading, double& out_gap,
                                    double& out_speed) -> bool {
    const double fx = std::sin(heading);
    const double fz = std::cos(heading);
    const double rx = fz;
    const double rz = -fx;
    bool found = false;
    out_gap = 1e9;
    out_speed = 40.0;

    auto test_other = [&](const drive::Vec3& opos, double ospeed) {
      const double dx = opos.x - pos.x;
      const double dz = opos.z - pos.z;
      const double along = dx * fx + dz * fz;
      if (along <= 1.5 || along > 42.0) return;
      const double lat = std::fabs(dx * rx + dz * rz);
      if (lat > 2.8) return;
      if (along < out_gap) {
        out_gap = along;
        out_speed = ospeed;
        found = true;
      }
    };

    const double p_proj = pfx * fx + pfz * fz;
    test_other(player_pos, (p_proj > 0.25) ? std::max(0.0, player_speed) : 0.0);

    for (const auto& t : traffic_) {
      if (!t.active || t.id == self_id) continue;
      test_other(t.position, t.speed);
    }
    for (const auto& d : drivatars_) {
      if (!d.active || d.id == self_id) continue;
      test_other(d.position, d.speed);
    }
    return found;
  };

  auto recycle_agent = [&](uint32_t id, int& road_io, double& s_io, int& dir_io, drive::Vec3& pos_io,
                           drive::Vec3& vel_io, drive::Quat& ori_io, double& head_io, double& yaw_rate_io,
                           double& stun_io, double& spin_io, double cruise_spd, double min_r, double max_r) {
    stun_io = 0.0;
    spin_io = 0.0;
    yaw_rate_io = 0.0;
    if (have_roads) {
      const auto segs = roads->segments_within(player_pos.x, player_pos.z, max_r);
      if (!segs.empty()) {
        const size_t start = size_t(next_rand_u32()) % segs.size();
        for (size_t tries = 0; tries < std::min<size_t>(segs.size(), 40u); ++tries) {
          const auto [r, seg] = segs[(start + tries * 7u) % segs.size()];
          if (r < 0 || size_t(r) >= roads->roads().size()) continue;
          const auto& rd = roads->roads()[size_t(r)];
          if (rd.disabled || rd.length < 20.0 || seg < 0 || size_t(seg) >= rd.s.size()) continue;
          const double s = std::clamp(rd.s[size_t(seg)] + 4.0, 2.0, std::max(2.0, rd.length - 2.0));
          const int d = (!rd.oneway && ((id + next_rand_u32()) % 2u == 1u)) ? -1 : 1;
          std::array<double, 2> tan{0.0, 1.0};
          const traffic::P3 pt = roads->point_at(r, s, nullptr, &tan);
          const double fx = tan[0] * double(d);
          const double fz = tan[1] * double(d);
          const auto rgt = traffic::right_of(fx, fz);
          const double wx = pt.x + rgt[0] * kEuroRightLaneM;
          const double wz = pt.z + rgt[1] * kEuroRightLaneM;
          const double pd = std::hypot(wx - player_pos.x, wz - player_pos.z);
          if (pd < min_r || pd > max_r) continue;
          double gy = pt.y;
          if (!col.sample_height(wx, wz, gy)) continue;
          road_io = r;
          s_io = s;
          dir_io = d;
          head_io = std::atan2(fx, fz);
          ground_road_vehicle_4wheels(col, wx, wz, gy, head_io, gy, ori_io);
          pos_io = {wx, gy, wz};
          vel_io = {std::sin(head_io) * cruise_spd, 0.0, std::cos(head_io) * cruise_spd};
          return;
        }
      }
    }
    const double along = (next_rand_u32() % 2u == 0u ? 1.0 : -1.0) * (min_r + 40.0);
    const double lat = (dir_io > 0) ? kEuroRightLaneM : -kEuroRightLaneM;
    const double wx = player_pos.x + pfx * along + pfz * lat;
    const double wz = player_pos.z + pfz * along - pfx * lat;
    double gy = player_pos.y;
    head_io = (dir_io > 0) ? player_heading : wrap_angle(player_heading + kPi);
    ground_road_vehicle_4wheels(col, wx, wz, gy, head_io, gy, ori_io);
    pos_io = {wx, gy, wz};
    vel_io = {std::sin(head_io) * cruise_spd, 0.0, std::cos(head_io) * cruise_spd};
    road_io = -1;
  };

  auto step_stunned_actor = [&](auto& actor) -> bool {
    if (actor.stun_timer_s <= 0.0) return false;
    actor.stun_timer_s = std::max(0.0, actor.stun_timer_s - dt);
    const double lin_damp = std::exp(-2.15 * dt);
    const double yaw_damp = std::exp(-2.55 * dt);
    actor.velocity.x *= lin_damp;
    actor.velocity.z *= lin_damp;
    actor.velocity.y = 0.0;
    actor.spin_yaw_rate *= yaw_damp;
    actor.yaw_rate = actor.spin_yaw_rate;
    actor.position.x += actor.velocity.x * dt;
    actor.position.z += actor.velocity.z * dt;
    actor.heading = wrap_angle(actor.heading + actor.yaw_rate * dt);
    double gy = actor.position.y;
    ground_road_vehicle_4wheels(col, actor.position.x, actor.position.z, gy, actor.heading, gy, actor.orientation);
    actor.position.y = gy;
    actor.speed = std::hypot(actor.velocity.x, actor.velocity.z);
    actor.accel = 0.0;
    actor.braking = true;
    actor.steer_angle = std::clamp(-actor.yaw_rate * 0.22, -0.45, 0.45);
    actor.wheel_spin += actor.speed * dt * 0.45 / 0.33;

    // On stun completion, smoothly re-attach to the nearest road lane without snapping position.
    if (actor.stun_timer_s <= 0.0) {
      actor.spin_yaw_rate = 0.0;
      actor.yaw_rate = 0.0;
      if (have_roads) {
        const traffic::RoadHit hit = roads->nearest(actor.position.x, actor.position.z, false, 45.0);
        if (hit.road >= 0 && size_t(hit.road) < roads->roads().size()) {
          const auto& rd = roads->roads()[size_t(hit.road)];
          std::array<double, 2> tan{0.0, 1.0};
          (void)roads->point_at(hit.road, hit.s, nullptr, &tan);
          const double fx = std::sin(actor.heading);
          const double fz = std::cos(actor.heading);
          const int new_dir = (rd.oneway || (tan[0] * fx + tan[1] * fz >= 0.0)) ? 1 : -1;
          actor.road = hit.road;
          actor.s = hit.s;
          actor.dir = new_dir;
          actor.lateral = std::clamp(hit.lateral * double(new_dir), -6.0, 6.0);
        }
      }
    }
    return true;
  };

  // Update traffic vehicles.
  for (auto& t : traffic_) {
    if (!t.active) continue;
    if (step_stunned_actor(t)) {
      if (std::hypot(t.position.x - player_pos.x, t.position.z - player_pos.z) > 325.0) {
        recycle_agent(t.id, t.road, t.s, t.dir, t.position, t.velocity, t.orientation, t.heading, t.yaw_rate,
                      t.stun_timer_s, t.spin_yaw_rate, t.base_speed, 120.0, 290.0);
      }
      continue;
    }

    // Smoothly return to right lane after any post-stun lateral offset.
    t.lateral += (kEuroRightLaneM - t.lateral) * std::clamp(dt * 1.8, 0.0, 1.0);

    double target_spd = t.base_speed;
    if (have_roads && t.road >= 0 && size_t(t.road) < roads->roads().size()) {
      const auto& rd = roads->roads()[size_t(t.road)];
      int seg = 0;
      (void)roads->point_at(t.road, t.s, &seg, nullptr);
      if (seg >= 0 && size_t(seg) < rd.radius.size() && rd.radius[size_t(seg)] > 2.0 && rd.radius[size_t(seg)] < 80.0) {
        target_spd = std::min(target_spd, std::sqrt(5.5 * rd.radius[size_t(seg)]));
      }
    }
    double gap = 1e9, ahead_spd = 40.0;
    bool slowing_for_obstacle = false;
    if (nearest_obstacle_ahead(t.id, t.position, t.heading, gap, ahead_spd)) {
      if (gap < 9.5) {
        target_spd = 0.0;
        slowing_for_obstacle = true;
      } else if (gap < 34.0) {
        const double blend = std::clamp((gap - 9.5) / 24.5, 0.0, 1.0);
        const double desired = ahead_spd * 0.92 + (target_spd - ahead_spd * 0.92) * blend;
        if (desired < target_spd - 0.5) slowing_for_obstacle = true;
        target_spd = std::min(target_spd, desired);
      }
    }
    const double raw_accel = (target_spd - t.speed) * 2.4;
    t.accel = std::clamp(raw_accel, -8.5, 2.8);
    t.speed = std::clamp(t.speed + t.accel * dt, 0.0, 26.0);
    t.braking = slowing_for_obstacle || (t.accel < -0.55) || (t.speed < 1.0);
    t.wheel_spin += t.speed * dt / 0.33;

    const double prev_head = t.heading;
    if (have_roads && t.road >= 0 && size_t(t.road) < roads->roads().size()) {
      if (!walk_along(*roads, t.road, t.s, t.dir, t.speed * dt, t.id)) {
        recycle_agent(t.id, t.road, t.s, t.dir, t.position, t.velocity, t.orientation, t.heading, t.yaw_rate,
                      t.stun_timer_s, t.spin_yaw_rate, t.base_speed, 110.0, 290.0);
        continue;
      }
      std::array<double, 2> tan{0.0, 1.0};
      const traffic::P3 pt = roads->point_at(t.road, t.s, nullptr, &tan);
      const double fx = tan[0] * double(t.dir);
      const double fz = tan[1] * double(t.dir);
      const auto rgt = traffic::right_of(fx, fz);
      const double wx = pt.x + rgt[0] * t.lateral;
      const double wz = pt.z + rgt[1] * t.lateral;
      const double target_head = std::atan2(fx, fz);
      t.heading = lerp_angle(prev_head, target_head, std::clamp(dt * 8.0, 0.0, 1.0));
      t.yaw_rate = wrap_angle(t.heading - prev_head) / std::max(1e-6, dt);
      t.steer_angle = std::clamp(wrap_angle(target_head - prev_head) * 2.2, -0.42, 0.42);
      double gy = pt.y;
      ground_road_vehicle_4wheels(col, wx, wz, gy, t.heading, gy, t.orientation);
      t.position = {wx, gy, wz};
    } else {
      const double wx = t.position.x + std::sin(t.heading) * t.speed * dt;
      const double wz = t.position.z + std::cos(t.heading) * t.speed * dt;
      double gy = t.position.y;
      ground_road_vehicle_4wheels(col, wx, wz, gy, t.heading, gy, t.orientation);
      t.position = {wx, gy, wz};
      t.yaw_rate = 0.0;
      t.steer_angle = 0.0;
    }
    t.velocity = {std::sin(t.heading) * t.speed, 0.0, std::cos(t.heading) * t.speed};
    t.spin_yaw_rate = 0.0;

    if (std::hypot(t.position.x - player_pos.x, t.position.z - player_pos.z) > 325.0) {
      recycle_agent(t.id, t.road, t.s, t.dir, t.position, t.velocity, t.orientation, t.heading, t.yaw_rate,
                    t.stun_timer_s, t.spin_yaw_rate, t.base_speed, 120.0, 290.0);
    }
  }

  // Update roaming Horizon Drivatars.
  for (auto& dr : drivatars_) {
    if (!dr.active) continue;
    if (step_stunned_actor(dr)) {
      if (std::hypot(dr.position.x - player_pos.x, dr.position.z - player_pos.z) > 265.0) {
        recycle_agent(dr.id, dr.road, dr.s, dr.dir, dr.position, dr.velocity, dr.orientation, dr.heading, dr.yaw_rate,
                      dr.stun_timer_s, dr.spin_yaw_rate, dr.base_speed, 95.0, 235.0);
      }
      continue;
    }

    double target_spd = dr.base_speed;
    if (have_roads && dr.road >= 0 && size_t(dr.road) < roads->roads().size()) {
      const auto& rd = roads->roads()[size_t(dr.road)];
      int seg = 0;
      (void)roads->point_at(dr.road, dr.s, &seg, nullptr);
      if (seg >= 0 && size_t(seg) < rd.radius.size() && rd.radius[size_t(seg)] > 2.0 &&
          rd.radius[size_t(seg)] < 110.0) {
        target_spd = std::min(target_spd, std::sqrt(9.5 * rd.radius[size_t(seg)]));
      }
    }
    double gap = 1e9, ahead_spd = 45.0;
    dr.target_lateral = kEuroRightLaneM;
    bool slowing = false;
    if (nearest_obstacle_ahead(dr.id, dr.position, dr.heading, gap, ahead_spd)) {
      if (gap < 28.0 && ahead_spd < dr.base_speed - 3.0) {
        dr.target_lateral = -1.6;
      }
      if (gap < 10.0) {
        target_spd = std::min(target_spd, std::max(0.0, ahead_spd * 0.85));
        slowing = true;
      } else if (gap < 26.0) {
        const double blend = std::clamp((gap - 10.0) / 16.0, 0.0, 1.0);
        target_spd = std::min(target_spd, ahead_spd + (target_spd - ahead_spd) * blend);
        if (target_spd < dr.speed - 1.5) slowing = true;
      }
    }
    dr.lateral += (dr.target_lateral - dr.lateral) * std::clamp(dt * 3.5, 0.0, 1.0);
    const double raw_accel = (target_spd - dr.speed) * 2.8;
    dr.accel = std::clamp(raw_accel, -10.5, 5.8);
    dr.speed = std::clamp(dr.speed + dr.accel * dt, 0.0, 42.0);
    dr.braking = slowing || (dr.accel < -1.0);
    dr.wheel_spin += dr.speed * dt / 0.33;

    const double prev_head = dr.heading;
    if (have_roads && dr.road >= 0 && size_t(dr.road) < roads->roads().size()) {
      if (!walk_along(*roads, dr.road, dr.s, dr.dir, dr.speed * dt, dr.id)) {
        recycle_agent(dr.id, dr.road, dr.s, dr.dir, dr.position, dr.velocity, dr.orientation, dr.heading, dr.yaw_rate,
                      dr.stun_timer_s, dr.spin_yaw_rate, dr.base_speed, 95.0, 235.0);
        continue;
      }
      std::array<double, 2> tan{0.0, 1.0};
      const traffic::P3 pt = roads->point_at(dr.road, dr.s, nullptr, &tan);
      const double fx = tan[0] * double(dr.dir);
      const double fz = tan[1] * double(dr.dir);
      const auto rgt = traffic::right_of(fx, fz);
      const double wx = pt.x + rgt[0] * dr.lateral;
      const double wz = pt.z + rgt[1] * dr.lateral;
      const double target_head = std::atan2(fx, fz);
      dr.heading = lerp_angle(prev_head, target_head, std::clamp(dt * 9.5, 0.0, 1.0));
      dr.yaw_rate = wrap_angle(dr.heading - prev_head) / std::max(1e-6, dt);
      dr.steer_angle = std::clamp(wrap_angle(target_head - prev_head) * 2.4, -0.45, 0.45);
      double gy = pt.y;
      ground_road_vehicle_4wheels(col, wx, wz, gy, dr.heading, gy, dr.orientation);
      dr.position = {wx, gy, wz};
    } else {
      const double wx = dr.position.x + std::sin(dr.heading) * dr.speed * dt;
      const double wz = dr.position.z + std::cos(dr.heading) * dr.speed * dt;
      double gy = dr.position.y;
      ground_road_vehicle_4wheels(col, wx, wz, gy, dr.heading, gy, dr.orientation);
      dr.position = {wx, gy, wz};
      dr.yaw_rate = 0.0;
      dr.steer_angle = 0.0;
    }
    dr.velocity = {std::sin(dr.heading) * dr.speed, 0.0, std::cos(dr.heading) * dr.speed};
    dr.spin_yaw_rate = 0.0;

    if (std::hypot(dr.position.x - player_pos.x, dr.position.z - player_pos.z) > 265.0) {
      recycle_agent(dr.id, dr.road, dr.s, dr.dir, dr.position, dr.velocity, dr.orientation, dr.heading, dr.yaw_rate,
                    dr.stun_timer_s, dr.spin_yaw_rate, dr.base_speed, 95.0, 235.0);
    }
  }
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

bool Fh2RoadAiSystem::walk_along(const traffic::Roads& roads, int& road_idx, double& s, int& dir, double dist_m,
                                 uint32_t branch_salt) {
  if (road_idx < 0 || size_t(road_idx) >= roads.roads().size() || dist_m < 0.0) return false;
  double rem = dist_m;
  for (int hops = 0; hops < 12; ++hops) {
    const auto& rd = roads.roads()[size_t(road_idx)];
    if (rd.length <= 0.1 || rd.nodes.size() < 2u) return false;
    const double next_s = s + double(dir) * rem;
    if (next_s >= 0.0 && next_s <= rd.length) {
      s = next_s;
      return true;
    }
    const double consumed = (dir > 0) ? std::max(0.0, rd.length - s) : std::max(0.0, s);
    rem = std::max(0.0, rem - consumed);
    const uint32_t end_node = (dir > 0) ? rd.nodes.back() : rd.nodes.front();
    std::array<double, 2> end_tan{0.0, 1.0};
    (void)roads.point_at(road_idx, (dir > 0) ? rd.length : 0.0, nullptr, &end_tan);
    const double in_x = end_tan[0] * double(dir);
    const double in_z = end_tan[1] * double(dir);

    int best_road = -1;
    int best_dir = 1;
    double best_s = 0.0;
    double best_score = -1e9;
    if (end_node < roads.node_count()) {
      const auto& adj = roads.at_node(end_node);
      for (size_t ai = 0; ai < adj.size(); ++ai) {
        const int nr_idx = adj[ai].first;
        const int npos = adj[ai].second;
        if (nr_idx == road_idx || nr_idx < 0 || size_t(nr_idx) >= roads.roads().size()) continue;
        const auto& nr = roads.roads()[size_t(nr_idx)];
        if (nr.disabled || nr.nodes.size() < 2u || npos < 0 || size_t(npos) >= nr.s.size()) continue;

        auto consider = [&](int cand_dir) {
          const double cs = nr.s[size_t(npos)];
          std::array<double, 2> ctan{0.0, 1.0};
          (void)roads.point_at(nr_idx, cs, nullptr, &ctan);
          const double ox = ctan[0] * double(cand_dir);
          const double oz = ctan[1] * double(cand_dir);
          const double dot_v = in_x * ox + in_z * oz;
          if (dot_v < -0.35) return;
          const double jitter = double((branch_salt * 31u + uint32_t(nr_idx) * 17u) & 15u) * 0.012;
          const double score = dot_v + jitter;
          if (score > best_score) {
            best_score = score;
            best_road = nr_idx;
            best_dir = cand_dir;
            best_s = cs;
          }
        };
        if (size_t(npos + 1) < nr.nodes.size()) consider(1);
        if (npos > 0 && !nr.oneway) consider(-1);
      }
    }
    if (best_road < 0) {
      if (!rd.oneway) {
        dir = -dir;
        s = std::clamp(s, 0.0, rd.length);
        return true;
      }
      return false;
    }
    road_idx = best_road;
    dir = best_dir;
    s = best_s;
  }
  return true;
}

RoadAiSnapshot Fh2RoadAiSystem::capture_snapshot() const {
  RoadAiSnapshot snap{};
  snap.traffic = traffic_;
  snap.drivatars = drivatars_;
  snap.rng = rng_;
  snap.initialized = initialized_;
  return snap;
}

void Fh2RoadAiSystem::restore_snapshot(const RoadAiSnapshot& snap) {
  traffic_ = snap.traffic;
  drivatars_ = snap.drivatars;
  rng_ = snap.rng;
  initialized_ = snap.initialized;
}

// ---------------------------------------------------------------------------
// 2. Physical Fh2HeadToHeadDuel
// ---------------------------------------------------------------------------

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
  // Construct a densely sampled open point-to-point spline from start_pos through route_pts to finish_pos,
  // with a short run-out past finish_pos so UnifiedSplineAiBrain drives full throttle through the arch.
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

  // Compute route arc length and finish tangent.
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

  // Append 60 m straight run-out past finish arch so AI never slows before crossing finish_pos.
  control.push_back({finish_pos_.x + fin_tx * 60.0, finish_pos_.y, finish_pos_.z + fin_tz * 60.0});

  // Resample polyline uniformly at ~6 m spacing.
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
    // Left vector perpendicular to tangent (tx, tz) in (+X right, +Z forward) frame: (-tz, 0, tx).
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

// ---------------------------------------------------------------------------
// 3. Full Retail Fh2SkillChainTracker
// ---------------------------------------------------------------------------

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
  const char* label = "WRECKAGE";
  double mstep = is_landscaping ? 0.15 : 0.20;
  if (is_landscaping) {
    if (smash_combo_count_ >= 6) {
      label = "ULTIMATE LANDSCAPING";
      mstep = 0.30;
    } else if (smash_combo_count_ >= 3) {
      label = "AWESOME LANDSCAPING";
      mstep = 0.20;
    } else {
      label = "LANDSCAPING";
    }
  } else {
    if (smash_combo_count_ >= 6) {
      label = "ULTIMATE WRECKAGE";
      mstep = 0.35;
    } else if (smash_combo_count_ >= 3) {
      label = "AWESOME WRECKAGE";
      mstep = 0.25;
    } else {
      label = "WRECKAGE";
    }
  }
  award_skill(label, pts, mstep);
}

bool Fh2SkillChainTracker::on_hard_collision(double rel_speed_mps, bool has_extra_life_perk) {
  if (rel_speed_mps < kHardCollisionThresholdMps) return false;
  if (base_score <= 0) return false;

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
    if (!cev.involves_player) continue;
    if (cev.relative_speed_mps >= kHardCollisionThresholdMps) {
      hard_crash_this_step = true;
      (void)on_hard_collision(cev.relative_speed_mps, ctx.has_extra_life_perk);
    }
  }

  const drive::Vehicle* player = ctx.player;
  if (player != nullptr) {
    // Check world body impacts on the player vehicle.
    const auto& impact = player->last_body_impact();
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

    const drive::Vec3 ppos = player->position();
    const drive::Vec3 pvel = player->velocity();
    const drive::Vec3 pfwd = drive::rotate(player->orientation(), {0.0, 0.0, 1.0});
    const drive::Vec3 pright = drive::rotate(player->orientation(), {1.0, 0.0, 0.0});
    const double fwd_speed_mps = std::fabs(player->speed());
    const double horiz_speed_mps = std::hypot(pvel.x, pvel.z);
    const double speed_mps = std::max(fwd_speed_mps, horiz_speed_mps);
    const double speed_kmh = speed_mps * 3.6;

    int grounded_wheels = 0;
    double max_wheel_slip_ratio = 0.0;
    double max_wheel_slip_angle = 0.0;
    double max_wheelspin_excess = 0.0;
    const auto& wheels = player->wheels();
    for (int wi = 0; wi < drive::kWheels; ++wi) {
      if (wheels[size_t(wi)].contact) {
        ++grounded_wheels;
        max_wheel_slip_ratio = std::max(max_wheel_slip_ratio, std::fabs(wheels[size_t(wi)].slip_ratio));
        max_wheel_slip_angle = std::max(max_wheel_slip_angle, std::fabs(wheels[size_t(wi)].slip_angle));
        const double tr = std::max(0.25, player->params().tyre_radius[size_t(wi)]);
        const double surf_spd = std::fabs(wheels[size_t(wi)].omega) * tr;
        max_wheelspin_excess = std::max(max_wheelspin_excess, surf_spd - fwd_speed_mps);
      }
    }

    // 1. SPEED (> 160 / 225 / 290 km/h sustained)
    if (speed_kmh > 160.0 && grounded_wheels >= 2 && !hard_crash_this_step) {
      speed_sustain_s_ += dt_s;
      if (speed_sustain_s_ >= 0.50 && speed_cd_s_ <= 0.0) {
        if (speed_kmh > 290.0) {
          award_skill("ULTIMATE SPEED", 1000, 0.35);
        } else if (speed_kmh > 225.0) {
          award_skill("AWESOME SPEED", 500, 0.25);
        } else {
          award_skill("SPEED", 200, 0.15);
        }
        speed_cd_s_ = 1.50;
      }
    } else {
      speed_sustain_s_ = 0.0;
    }

    // 2. DRIFT / E-DRIFT (slip angle + speed)
    if (speed_kmh >= 35.0 && grounded_wheels >= 2 && !hard_crash_this_step) {
      const double lat_v = pvel.x * pright.x + pvel.z * pright.z;
      const double lon_v = std::max(1.0, std::fabs(pvel.x * pfwd.x + pvel.z * pfwd.z));
      const double body_slip_rad = std::atan2(std::fabs(lat_v), lon_v);
      const bool drifting = (body_slip_rad >= 0.20) || (max_wheel_slip_angle >= 1.25 && std::fabs(lat_v) >= 2.2);
      if (drifting) {
        drift_sustain_s_ += dt_s;
        step_drift_delta += speed_kmh * std::max(body_slip_rad, 0.20) * dt_s * 10.0;
        if (drift_sustain_s_ >= 0.25 && drift_cd_s_ <= 0.0) {
          const bool handbrake_drift = player->shaped_input().handbrake;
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
      } else {
        drift_sustain_s_ = std::max(0.0, drift_sustain_s_ - dt_s * 2.5);
      }
    } else {
      drift_sustain_s_ = 0.0;
    }

    // 3. AIR / KANGAROO (all 4 wheels airborne > 0.35 s, landing cleanly)
    if (grounded_wheels == 0) {
      airborne_s_ += dt_s;
    } else if (grounded_wheels >= 2) {
      if (airborne_s_ >= kAirMinDurationSec) {
        if (!player->is_rolled_over() && !hard_crash_this_step) {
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
      }
      airborne_s_ = 0.0;
    }

    // 4. BURNOUT & DONUT (high wheelspin at low speed / sustained yaw spin at low speed)
    if (grounded_wheels >= 2 && !hard_crash_this_step) {
      const bool high_wheelspin =
          (fwd_speed_mps < 12.0) && (max_wheelspin_excess >= 5.5 || max_wheel_slip_ratio >= 0.55);
      if (high_wheelspin) {
        burnout_sustain_s_ += dt_s;
        if (burnout_sustain_s_ >= 0.45 && burnout_cd_s_ <= 0.0) {
          if (burnout_sustain_s_ >= 1.50) {
            award_skill("AWESOME BURNOUT", 500, 0.25);
          } else {
            award_skill("BURNOUT", 300, 0.20);
          }
          burnout_cd_s_ = 1.50;
        }
      } else {
        burnout_sustain_s_ = 0.0;
      }

      const double yaw_rate_abs = std::fabs(player->angular_velocity().y);
      if (speed_kmh < 65.0 && yaw_rate_abs >= 1.2) {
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
    } else {
      burnout_sustain_s_ = 0.0;
    }

    // 5. NEAR MISS (passing traffic/Drivatar within 3.5 m at > 65 km/h without collision)
    if (ctx.road_ai != nullptr && speed_kmh > kNearMissMinSpeedKmh && !hard_crash_this_step) {
      const double player_hw = 0.5 * player->params().size.x;
      const double player_hl = 0.5 * player->params().size.z;
      auto was_hit_this_step = [&](bool is_driv, size_t idx) -> bool {
        for (const auto& cev : ctx.collisions) {
          if (cev.involves_player && cev.is_drivatar == is_driv && cev.actor_index == idx) return true;
        }
        return false;
      };
      auto check_near_miss_actor = [&](uint64_t key, bool is_driv, size_t idx, const drive::Vec3& apos,
                                       const drive::Vec3& ahalf, double last_hit_s) {
        if (!can_near_miss(key)) return;
        if (was_hit_this_step(is_driv, idx)) return;
        if (sim_time_s_ - last_hit_s < 0.75) return;
        if (std::fabs(apos.y - ppos.y) > 2.5) return;
        const drive::Vec3 d = apos - ppos;
        const double lat = std::fabs(d.x * pright.x + d.z * pright.z);
        const double lon = std::fabs(d.x * pfwd.x + d.z * pfwd.z);
        const double gap_lat = std::max(0.0, lat - (player_hw + ahalf.x));
        const double gap_lon = std::max(0.0, lon - (player_hl + ahalf.z));
        const double gap_m = std::hypot(gap_lat, gap_lon);
        if (gap_m > 0.01 && gap_m <= kNearMissMaxGapM) {
          if (speed_kmh >= 190.0) {
            award_skill("ULTIMATE NEAR MISS", 1000, 0.45);
          } else if (speed_kmh >= 130.0) {
            award_skill("AWESOME NEAR MISS", 750, 0.40);
          } else {
            award_skill("NEAR MISS", 500, 0.35);
          }
          mark_near_miss(key, 4.0);
          ++step_near_miss_delta;
        }
      };

      const auto& traffic = ctx.road_ai->traffic();
      for (size_t i = 0; i < traffic.size(); ++i) {
        if (!traffic[i].active) continue;
        check_near_miss_actor(uint64_t(traffic[i].id) | (1ULL << 32), false, i, traffic[i].position,
                              traffic[i].half_extents, traffic[i].last_hit_time_s);
      }
      const auto& drivs = ctx.road_ai->drivatars();
      for (size_t i = 0; i < drivs.size(); ++i) {
        if (!drivs[i].active) continue;
        check_near_miss_actor(uint64_t(drivs[i].id) | (2ULL << 32), true, i, drivs[i].position, drivs[i].half_extents,
                              drivs[i].last_hit_time_s);
      }
    }

    // 6. DRAFTING (trailing within 18 m behind another car at > 110 km/h)
    bool drafting_now = false;
    if (speed_kmh > kDraftMinSpeedKmh && grounded_wheels >= 2 && !hard_crash_this_step) {
      auto test_leader = [&](const drive::Vec3& lpos, double lfx, double lfz, double lspd) {
        if (lspd < 15.0) return;
        if (pfwd.x * lfx + pfwd.z * lfz < 0.65) return;
        const drive::Vec3 d = lpos - ppos;
        if (std::fabs(d.y) > 2.8) return;
        const double lon = d.x * pfwd.x + d.z * pfwd.z;
        const double lat = std::fabs(d.x * pright.x + d.z * pright.z);
        if (lon >= 2.5 && lon <= kDraftMaxDistM && lat <= 2.6) {
          drafting_now = true;
        }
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
        if (!opp || opp == player) continue;
        const drive::Vec3 ofwd = drive::rotate(opp->orientation(), {0.0, 0.0, 1.0});
        const double ospd = std::max(std::fabs(opp->speed()), std::hypot(opp->velocity().x, opp->velocity().z));
        test_leader(opp->position(), ofwd.x, ofwd.z, ospd);
      }
    }
    if (drafting_now) {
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
    } else {
      draft_sustain_s_ = 0.0;
    }

    // 7. CLEAN PASS / TRADING PAINT (overtaking an active race/H2H opponent)
    if (!ctx.opponents.empty()) {
      if (opponent_states_.size() < ctx.opponents.size()) {
        opponent_states_.resize(ctx.opponents.size());
      }
      for (size_t oi = 0; oi < ctx.opponents.size(); ++oi) {
        const drive::Vehicle* opp = ctx.opponents[oi];
        if (!opp || opp == player) continue;
        OpponentPassState& st = opponent_states_[oi];
        const drive::Vec3 d = opp->position() - ppos;
        const double lon = d.x * pfwd.x + d.z * pfwd.z;
        const double lat = d.x * pright.x + d.z * pright.z;

        // Detect light side-by-side paint brush (door-to-door within ~0.25 m clearance).
        if (std::fabs(lon) < 4.5 && std::fabs(lat) < 2.05 && std::fabs(d.y) < 1.8) {
          st.recent_brush_timer_s = 2.5;
        }

        if (lon > 0.5 && lon < 35.0 && std::fabs(lat) < 10.0) {
          st.was_ahead = true;
        } else if (lon > 45.0 || lon < -25.0 || std::fabs(lat) > 16.0) {
          st.was_ahead = false;
        }

        if (st.valid && st.was_ahead && st.pass_cooldown_s <= 0.0 && speed_kmh > 50.0 && !hard_crash_this_step) {
          if (lon < -0.5 && std::fabs(lat) < 9.0) {
            if (st.recent_brush_timer_s > 0.0) {
              award_skill("TRADING PAINT", 400, 0.25);
            } else if (speed_kmh >= 225.0) {
              award_skill("ULTIMATE PASS", 1000, 0.40);
            } else if (speed_kmh >= 160.0) {
              award_skill("AWESOME PASS", 750, 0.35);
            } else {
              award_skill("CLEAN PASS", 500, 0.30);
            }
            st.was_ahead = false;
            st.pass_cooldown_s = 4.0;
          }
        }
        st.last_lon_m = lon;
        st.valid = true;
      }
    }
  }

  // Advance idle timer & auto-bank cleanly after 5.0 s idle.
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
