#include "traffic/scripted.h"

#include <algorithm>
#include <cctype>
#include <cmath>

#include "drive/vehicle.h"
#include "traffic/population.h"

namespace traffic {
namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr double kWheelbase = 2.75;
constexpr double kHalfW = 0.96;
constexpr double kHalfL = 2.25;
constexpr double kCollisionRestitution = 0.32;

bool ieq(std::string_view a, std::string_view b) {
  if (a.size() != b.size()) return false;
  for (size_t i = 0; i < a.size(); ++i)
    if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i]))) return false;
  return true;
}

double wrap_angle(double a) {
  while (a > kPi) a -= 2.0 * kPi;
  while (a < -kPi) a += 2.0 * kPi;
  return a;
}

bool snap_y(const ScriptedCars::GroundFn& ground, double x, double y_hint, double z, bool force, double& out_y) {
  if (!ground) return false;
  double gy = y_hint;
  if (!ground(x, y_hint, z, gy)) return false;
  if (force || std::abs(y_hint) < 1e-3 || std::abs(gy - y_hint) <= 4.0) {
    out_y = gy;
    return true;
  }
  return false;
}

// Projects (x, z) onto road `rd` near `hint_s` to advance `s` smoothly without
// snapping to unrelated loops of the same polyline.
double project_onto_road(const Road& rd, double x, double z, double hint_s, double& out_lateral, int dir) {
  if (rd.points.size() < 2) {
    out_lateral = 0.0;
    return 0.0;
  }
  double best_d2 = 1e30;
  double best_s = std::clamp(hint_s, 0.0, rd.length);
  double best_lat = 0.0;
  for (size_t k = 0; k + 1 < rd.points.size(); ++k) {
    const double seg_mid = 0.5 * (rd.s[k] + rd.s[k + 1]);
    if (std::fabs(seg_mid - hint_s) > 45.0) continue;
    const P3& a = rd.points[k];
    const P3& b = rd.points[k + 1];
    const double dx = b.x - a.x, dz = b.z - a.z;
    const double len2 = dx * dx + dz * dz;
    const double t = len2 > 1e-8 ? std::clamp(((x - a.x) * dx + (z - a.z) * dz) / len2, 0.0, 1.0) : 0.0;
    const double px = a.x + dx * t;
    const double pz = a.z + dz * t;
    const double d2 = (x - px) * (x - px) + (z - pz) * (z - pz);
    if (d2 < best_d2) {
      best_d2 = d2;
      best_s = rd.s[k] + t * (rd.s[k + 1] - rd.s[k]);
      const double len = std::sqrt(std::max(len2, 1e-12));
      const std::array<double, 2> tdir{dir * dx / len, dir * dz / len};
      const auto rvec = right_of(tdir[0], tdir[1]);
      best_lat = (x - px) * rvec[0] + (z - pz) * rvec[1];
    }
  }
  out_lateral = best_lat;
  return best_s;
}

}  // namespace

std::string ScriptedCars::canonical_name(std::string_view name) {
  constexpr std::string_view kSuffix = "_release";
  if (name.size() > kSuffix.size()) {
    const std::string_view tail = name.substr(name.size() - kSuffix.size());
    if (ieq(tail, kSuffix)) return std::string(name.substr(0, name.size() - kSuffix.size()));
  }
  return std::string(name);
}

const ScriptedCar* ScriptedCars::find(std::string_view name) const {
  const std::string want = canonical_name(name);
  for (const auto& c : cars_)
    if (ieq(c.name, want)) return &c;
  return nullptr;
}

ScriptedCar* ScriptedCars::find_mut(std::string_view name) {
  const std::string want = canonical_name(name);
  for (auto& c : cars_)
    if (ieq(c.name, want)) return &c;
  return nullptr;
}

bool ScriptedCars::erase(std::string_view name) {
  const std::string want = canonical_name(name);
  const auto it = std::remove_if(cars_.begin(), cars_.end(), [&](const ScriptedCar& c) { return ieq(c.name, want); });
  if (it == cars_.end()) return false;
  cars_.erase(it, cars_.end());
  return true;
}

void ScriptedCars::clear() { cars_.clear(); }

void ScriptedCars::set_guidance_route(std::vector<P3> waypoints) { guidance_ = std::move(waypoints); }

uint32_t ScriptedCars::spawn(const SpawnParams& p, const GroundFn& ground) {
  const std::string cname = canonical_name(p.name);
  ScriptedCar* slot = find_mut(cname);
  if (!slot) {
    cars_.emplace_back();
    slot = &cars_.back();
    slot->id = next_id_++;
  }
  slot->name = cname;
  slot->car_id = p.car_id;
  slot->car_media = p.car_media;
  slot->paint_rgb = p.paint_rgb;
  slot->position = p.pos;
  slot->heading = wrap_angle(p.heading_rad);
  slot->pitch = 0.0;
  slot->roll = 0.0;
  slot->pitch_impulse = 0.0;
  slot->speed = 0.0;
  slot->target_speed = 0.0;
  slot->steer_angle = 0.0;
  slot->yaw_rate = 0.0;
  slot->vx = 0.0;
  slot->vz = 0.0;
  slot->knockback_vx = 0.0;
  slot->knockback_vz = 0.0;
  slot->spin_yaw_rate = 0.0;
  slot->ghost_timer = 0.0;
  slot->recovery_timer = 0.0;
  slot->released = false;
  slot->braking = true;
  slot->snap_to_ground = p.snap_to_ground;
  slot->ground_snapped = false;
  slot->pace_ahead = p.pace_ahead;
  slot->age = 0.0;
  slot->despawn_after = 0.0;
  slot->road = -1;
  slot->dir = 1;
  slot->s = 0.0;
  slot->lateral = 0.0;
  slot->target_lateral = 2.0;

  double gy = slot->position.y;
  if (snap_y(ground, slot->position.x, slot->position.y, slot->position.z, p.snap_to_ground, gy)) {
    slot->position.y = gy;
    slot->ground_snapped = true;
  }
  return slot->id;
}

void ScriptedCars::attach_to_road(ScriptedCar& car, const Roads& roads) {
  car.road = -1;
  const RoadHit hit = roads.nearest(car.position.x, car.position.z, false, 60.0);
  if (hit.road < 0 || size_t(hit.road) >= roads.roads().size()) return;
  const Road& rd = roads.roads()[size_t(hit.road)];
  if (rd.length <= 1.0) return;

  std::array<double, 2> tan{0.0, 1.0};
  const P3 on_road = roads.point_at(hit.road, hit.s, nullptr, &tan);
  const double fx = std::sin(car.heading), fz = std::cos(car.heading);
  double align = fx * tan[0] + fz * tan[1];

  // When a car spawns off-road (e.g. Diner parking lot) and a guidance route is
  // set, prefer the road direction aligned with the guidance route rather than
  // an arbitrary perpendicular lot heading.
  if (!rd.oneway && !guidance_.empty() && hit.distance > 6.0) {
    size_t near_i = 0;
    double best_d2 = 1e30;
    for (size_t i = 0; i < guidance_.size(); ++i) {
      const double dx = guidance_[i].x - on_road.x, dz = guidance_[i].z - on_road.z;
      const double d2 = dx * dx + dz * dz;
      if (d2 < best_d2) {
        best_d2 = d2;
        near_i = i;
      }
    }
    size_t ahead_i = std::min(near_i + 1, guidance_.size() - 1);
    while (ahead_i + 1 < guidance_.size()) {
      const double dx = guidance_[ahead_i].x - on_road.x, dz = guidance_[ahead_i].z - on_road.z;
      if (dx * dx + dz * dz >= 40.0 * 40.0) break;
      ++ahead_i;
    }
    const double gx = guidance_[ahead_i].x - on_road.x;
    const double gz = guidance_[ahead_i].z - on_road.z;
    const double gn = std::hypot(gx, gz);
    if (gn > 5.0) align = (gx / gn) * tan[0] + (gz / gn) * tan[1];
  }

  car.road = hit.road;
  car.dir = rd.oneway ? 1 : (align >= 0.0 ? 1 : -1);
  car.s = hit.s;
  const std::array<double, 2> tdir{car.dir * tan[0], car.dir * tan[1]};
  const std::array<double, 2> rvec = right_of(tdir[0], tdir[1]);
  car.lateral = (car.position.x - on_road.x) * rvec[0] + (car.position.z - on_road.z) * rvec[1];
  car.target_lateral = 2.0;
}

bool ScriptedCars::release(const ReleaseParams& p, const Roads* roads, const GroundFn& ground) {
  ScriptedCar* car = find_mut(p.name);
  if (!car) return false;
  if (p.use_release_pose) {
    car->position = p.pos;
    car->heading = wrap_angle(p.heading_rad);
    double gy = car->position.y;
    if (snap_y(ground, car->position.x, car->position.y, car->position.z, p.snap_to_ground, gy)) {
      car->position.y = gy;
      car->ground_snapped = true;
    }
  }
  car->released = true;
  car->braking = false;
  car->age = 0.0;
  car->despawn_after = std::max(0.0, p.despawn_time_s);
  car->speed = std::max(0.0, p.initial_speed_mps);
  car->vx = std::sin(car->heading) * car->speed;
  car->vz = std::cos(car->heading) * car->speed;
  car->knockback_vx = 0.0;
  car->knockback_vz = 0.0;
  car->spin_yaw_rate = 0.0;
  car->steer_angle = 0.0;
  // Cars released from a standstill (e.g. Diner lot exits at 0-6 mph) accelerate
  // out onto the road at a spirited cruise speed (~26 m/s / ~58 mph).
  car->target_speed = (p.initial_speed_mps >= 12.0) ? p.initial_speed_mps : std::max(26.0, p.initial_speed_mps);
  if (roads) attach_to_road(*car, *roads);
  return true;
}

bool ScriptedCars::choose_next_road(const ScriptedCar& car, const Roads& roads, int cur_road, int cur_dir,
                                    int& next_road, int& next_dir, double& next_s) const {
  (void)car;
  const auto& all = roads.roads();
  if (cur_road < 0 || size_t(cur_road) >= all.size()) return false;
  const Road& cur = all[size_t(cur_road)];
  if (cur.nodes.empty()) return false;

  const uint32_t node = (cur_dir > 0) ? cur.nodes.back() : cur.nodes.front();
  std::array<double, 2> cur_tan{0.0, 1.0};
  const P3 jpos = roads.point_at(cur_road, cur_dir > 0 ? cur.length : 0.0, nullptr, &cur_tan);
  const std::array<double, 2> cur_dir_v{cur_dir * cur_tan[0], cur_dir * cur_tan[1]};

  // Find a lookahead target direction along the guidance route if set.
  bool have_goal = false;
  std::array<double, 2> goal_dir{0.0, 0.0};
  if (!guidance_.empty()) {
    size_t nearest_i = 0;
    double best_d2 = 1e30;
    for (size_t i = 0; i < guidance_.size(); ++i) {
      const double dx = guidance_[i].x - jpos.x, dz = guidance_[i].z - jpos.z;
      const double d2 = dx * dx + dz * dz;
      if (d2 < best_d2) {
        best_d2 = d2;
        nearest_i = i;
      }
    }
    size_t target_i = nearest_i;
    while (target_i + 1 < guidance_.size()) {
      const double dx = guidance_[target_i].x - jpos.x, dz = guidance_[target_i].z - jpos.z;
      if (dx * dx + dz * dz >= 60.0 * 60.0) break;
      ++target_i;
    }
    const double gx = guidance_[target_i].x - jpos.x;
    const double gz = guidance_[target_i].z - jpos.z;
    const double gn = std::hypot(gx, gz);
    if (gn > 5.0) {
      goal_dir = {gx / gn, gz / gn};
      have_goal = true;
    }
  }

  int best_road = -1;
  int best_dir = 1;
  double best_s = 0.0;
  double best_score = -1e9;

  for (const auto& [cand_r, cand_ni] : roads.at_node(node)) {
    if (cand_r == cur_road || cand_r < 0 || size_t(cand_r) >= all.size()) continue;
    const Road& rd = all[size_t(cand_r)];
    if (rd.length <= 1.0 || rd.nodes.size() < 2) continue;

    auto eval_dir = [&](int d) {
      if (d < 0 && rd.oneway) return;
      if (d > 0 && size_t(cand_ni) + 1 >= rd.nodes.size()) return;
      if (d < 0 && cand_ni <= 0) return;
      const double s0 = rd.s[size_t(cand_ni)];
      std::array<double, 2> tan{0.0, 1.0};
      roads.point_at(cand_r, std::clamp(s0 + d * 2.0, 0.0, rd.length), nullptr, &tan);
      const std::array<double, 2> cdir{d * tan[0], d * tan[1]};
      const double straight = cur_dir_v[0] * cdir[0] + cur_dir_v[1] * cdir[1];
      if (straight < -0.65) return;  // avoid hairpin U-turns, allow T-junctions
      double score = straight;
      if (have_goal) {
        const double g_align = goal_dir[0] * cdir[0] + goal_dir[1] * cdir[1];
        score = 0.65 * g_align + 0.35 * straight;
      }
      if (score > best_score) {
        best_score = score;
        best_road = cand_r;
        best_dir = d;
        best_s = s0;
      }
    };
    eval_dir(1);
    eval_dir(-1);
  }

  if (best_road < 0) return false;
  next_road = best_road;
  next_dir = best_dir;
  next_s = best_s;
  return true;
}

bool ScriptedCars::advance_junction(ScriptedCar& car, const Roads& roads, double overshoot) {
  int next_r = -1, next_d = 1;
  double next_s = 0.0;
  if (!choose_next_road(car, roads, car.road, car.dir, next_r, next_d, next_s)) return false;
  const Road& next_rd = roads.roads()[size_t(next_r)];
  car.road = next_r;
  car.dir = next_d;
  car.s = std::clamp(next_s + next_d * overshoot, 0.0, next_rd.length);
  return true;
}

void ScriptedCars::sample_lookahead(const ScriptedCar& car, const Roads& roads, double ahead_m, double lane_offset,
                                    P3& out_pos, std::array<double, 2>& out_dir, double& out_speed_limit) const {
  out_speed_limit = 1e9;
  const auto& all = roads.roads();
  if (car.road < 0 || size_t(car.road) >= all.size()) {
    out_pos = {car.position.x + std::sin(car.heading) * ahead_m, car.position.y,
               car.position.z + std::cos(car.heading) * ahead_m};
    out_dir = {std::sin(car.heading), std::cos(car.heading)};
    return;
  }

  // Scan ahead along the connected road chain both to locate the smooth
  // lookahead aim point at `ahead_m` AND to plan corner/junction braking.
  const double scan_max = std::max(ahead_m + 6.0, std::clamp(28.0 + (car.speed * car.speed) / 12.0, 28.0, 115.0));
  constexpr double kLatGrip = 8.5;   // m/s^2 comfortable cornering grip
  constexpr double kBrakeDecel = 6.5;  // m/s^2 smooth anticipatory braking

  int r = car.road;
  int d = car.dir;
  double s = car.s;
  double traveled = 0.0;
  bool got_aim = false;

  // Helper to evaluate a chord-smoothed point + tangent on road `r` at `s_at`.
  auto eval_lane_point = [&](int ri, int di, double s_at, P3& pt_out, std::array<double, 2>& dir_out) {
    const Road& rd = all[size_t(ri)];
    const double s_lo = std::clamp(s_at - 1.5, 0.0, rd.length);
    const double s_hi = std::clamp(s_at + 1.5, 0.0, rd.length);
    const P3 p_lo = roads.point_at(ri, s_lo);
    const P3 p_hi = roads.point_at(ri, s_hi);
    const P3 p_mid = roads.point_at(ri, std::clamp(s_at, 0.0, rd.length));
    double dx = (di > 0) ? (p_hi.x - p_lo.x) : (p_lo.x - p_hi.x);
    double dz = (di > 0) ? (p_hi.z - p_lo.z) : (p_lo.z - p_hi.z);
    const double len = std::hypot(dx, dz);
    if (len > 1e-4) {
      dir_out = {dx / len, dz / len};
    } else {
      std::array<double, 2> t0{0.0, 1.0};
      roads.point_at(ri, std::clamp(s_at, 0.0, rd.length), nullptr, &t0);
      dir_out = {di * t0[0], di * t0[1]};
    }
    const auto rv = right_of(dir_out[0], dir_out[1]);
    pt_out = {p_mid.x + rv[0] * lane_offset, p_mid.y, p_mid.z + rv[1] * lane_offset};
  };

  for (int hop = 0; hop < 4 && traveled < scan_max; ++hop) {
    const Road& rd = all[size_t(r)];
    const double rem_road = (d > 0) ? (rd.length - s) : s;
    const double seg_take = std::min(rem_road, scan_max - traveled);

    // 1) Scan curvature radii along this road span for anticipatory braking.
    for (size_t k = 1; k + 1 < rd.points.size(); ++k) {
      const double sk = rd.s[k];
      const double along = (d > 0) ? (sk - s) : (s - sk);
      if (along < -2.0 || along > seg_take) continue;
      const double rad = rd.radius[k];
      if (rad > 1.0 && rad < 1500.0) {
        const double v_c = std::max(9.0, std::sqrt(rad * kLatGrip));
        const double dist_to = std::max(0.0, traveled + along - 4.0);
        const double v_env = std::sqrt(v_c * v_c + 2.0 * kBrakeDecel * dist_to);
        out_speed_limit = std::min(out_speed_limit, v_env);
      }
    }

    // 2) Capture aim point if `ahead_m` falls on this road.
    if (!got_aim && traveled + rem_road >= ahead_m) {
      const double s_aim = std::clamp(s + d * (ahead_m - traveled), 0.0, rd.length);
      eval_lane_point(r, d, s_aim, out_pos, out_dir);
      got_aim = true;
    }

    traveled += rem_road;
    if (traveled >= scan_max) break;

    // 3) Cross into the next junction road and account for junction turn angle.
    std::array<double, 2> end_tan{0.0, 1.0};
    roads.point_at(r, d > 0 ? rd.length : 0.0, nullptr, &end_tan);
    const std::array<double, 2> cur_v{d * end_tan[0], d * end_tan[1]};

    int nr = -1, nd = 1;
    double ns = 0.0;
    if (!choose_next_road(car, roads, r, d, nr, nd, ns)) {
      if (!got_aim) {
        eval_lane_point(r, d, d > 0 ? rd.length : 0.0, out_pos, out_dir);
        const double extra = std::max(0.0, ahead_m - traveled);
        out_pos.x += out_dir[0] * extra;
        out_pos.z += out_dir[1] * extra;
        got_aim = true;
      }
      break;
    }

    const Road& nrd = all[size_t(nr)];
    std::array<double, 2> n_tan{0.0, 1.0};
    roads.point_at(nr, std::clamp(ns + nd * 2.0, 0.0, nrd.length), nullptr, &n_tan);
    const std::array<double, 2> next_v{nd * n_tan[0], nd * n_tan[1]};
    const double dot = std::clamp(cur_v[0] * next_v[0] + cur_v[1] * next_v[1], -1.0, 1.0);
    const double turn = std::acos(dot);
    if (turn > 0.12) {
      const double eq_rad = std::max(7.5, 11.0 / turn);
      const double v_c = std::max(8.5, std::sqrt(eq_rad * kLatGrip));
      const double dist_to = std::max(0.0, traveled - 4.0);
      const double v_env = std::sqrt(v_c * v_c + 2.0 * kBrakeDecel * dist_to);
      out_speed_limit = std::min(out_speed_limit, v_env);
    }

    r = nr;
    d = nd;
    s = ns;
  }

  if (!got_aim) {
    eval_lane_point(r, d, s, out_pos, out_dir);
  }
}

void ScriptedCars::resolve_car_pairs(double dt) {
  if (cars_.size() < 2 || dt <= 0.0) return;
  for (size_t i = 0; i < cars_.size(); ++i) {
    for (size_t j = i + 1; j < cars_.size(); ++j) {
      ScriptedCar& a = cars_[i];
      ScriptedCar& b = cars_[j];
      if (a.ghosted() || b.ghosted()) continue;
      if (std::fabs(a.position.y - b.position.y) > 2.2) continue;
      const double dx = b.position.x - a.position.x;
      const double dz = b.position.z - a.position.z;
      const double dist = std::hypot(dx, dz);
      if (dist > 4.6 || dist < 1e-4) continue;

      const double fx = std::sin(a.heading), fz = std::cos(a.heading);
      const double rx = fz, rz = -fx;
      const double loc_f = dx * fx + dz * fz;
      const double loc_r = dx * rx + dz * rz;
      const double pen_f = (2.0 * kHalfL) - std::fabs(loc_f);
      const double pen_r = (2.0 * kHalfW) - std::fabs(loc_r);
      if (pen_f <= 0.0 || pen_r <= 0.0) continue;

      double nx = 0.0, nz = 0.0, pen = 0.0;
      if (pen_r < pen_f) {
        const double sg = loc_r >= 0.0 ? 1.0 : -1.0;
        nx = rx * sg;
        nz = rz * sg;
        pen = pen_r;
      } else {
        const double sg = loc_f >= 0.0 ? 1.0 : -1.0;
        nx = fx * sg;
        nz = fz * sg;
        pen = pen_f;
      }

      const double wa = a.released ? 0.5 : 0.0;
      const double wb = b.released ? 0.5 : 0.0;
      const double wsum = wa + wb;
      if (wsum > 1e-6) {
        const double sa = (wa / wsum) * pen;
        const double sb = (wb / wsum) * pen;
        a.position.x -= nx * sa;
        a.position.z -= nz * sa;
        b.position.x += nx * sb;
        b.position.z += nz * sb;
      }

      const double rvx = b.vx - a.vx;
      const double rvz = b.vz - a.vz;
      const double vn = rvx * nx + rvz * nz;
      if (vn < 0.0) {
        const double j_imp = -(1.0 + 0.25) * vn * 0.5;
        if (a.released) {
          a.knockback_vx -= nx * j_imp * 0.6;
          a.knockback_vz -= nz * j_imp * 0.6;
          const double fa = -(nx * fx + nz * fz) * j_imp;
          if (fa < 0.0) a.speed = std::max(0.0, a.speed + fa * 0.5);
        }
        if (b.released) {
          b.knockback_vx += nx * j_imp * 0.6;
          b.knockback_vz += nz * j_imp * 0.6;
          const double bfx = std::sin(b.heading), bfz = std::cos(b.heading);
          const double fb = (nx * bfx + nz * bfz) * j_imp;
          if (fb < 0.0) b.speed = std::max(0.0, b.speed + fb * 0.5);
        }
      }
    }
  }
}

ScriptedCollisionImpulse ScriptedCars::resolve_player_collision(const P3& player_pos,
                                                                const std::array<double, 3>& player_vel,
                                                                double player_mass_kg, double dt) {
  ScriptedCollisionImpulse out{};
  if (dt <= 0.0 || cars_.empty()) return out;
  const double m_player = std::max(500.0, player_mass_kg);

  for (auto& car : cars_) {
    if (car.ghosted()) continue;
    const double ai_mass = std::clamp(car.mass_kg > 100.0 ? car.mass_kg : 1520.0, 700.0, 3200.0);
    if (std::fabs(player_pos.y - car.position.y) > 2.2) continue;

    const double dx = player_pos.x - car.position.x;
    const double dz = player_pos.z - car.position.z;
    const double dist = std::hypot(dx, dz);
    if (dist > 4.8 || dist < 1e-4) continue;

    const double fx = std::sin(car.heading), fz = std::cos(car.heading);
    const double rx = fz, rz = -fx;
    const double loc_f = dx * fx + dz * fz;
    const double loc_r = dx * rx + dz * rz;
    const double pen_f = (2.0 * kHalfL) - std::fabs(loc_f);
    const double pen_r = (2.0 * kHalfW) - std::fabs(loc_r);
    if (pen_f <= 0.0 || pen_r <= 0.0) continue;

    double nx = 0.0, nz = 0.0, pen = 0.0;
    if (pen_r < pen_f) {
      const double sg = loc_r >= 0.0 ? 1.0 : -1.0;
      nx = rx * sg;
      nz = rz * sg;
      pen = pen_r;
    } else {
      const double sg = loc_f >= 0.0 ? 1.0 : -1.0;
      nx = fx * sg;
      nz = fz * sg;
      pen = pen_f;
    }

    const double rvx = player_vel[0] - car.vx;
    const double rvz = player_vel[2] - car.vz;
    const double vn = rvx * nx + rvz * nz;
    const double inv_m = 1.0 / m_player + 1.0 / ai_mass;

    // Separate cars immediately to prevent tunnelling.
    const double push_ai = pen * (car.released ? 0.55 : 0.25);
    car.position.x -= nx * push_ai;
    car.position.z -= nz * push_ai;

    double j_mag = 0.0;
    if (vn < 0.0) {
      j_mag = -(1.0 + kCollisionRestitution) * vn / inv_m;
    } else {
      j_mag = std::min(pen * 2.5, 4.0) / inv_m;
    }

    const double ai_dv_x = -(j_mag / ai_mass) * nx;
    const double ai_dv_z = -(j_mag / ai_mass) * nz;
    const double ai_dv_fwd = ai_dv_x * fx + ai_dv_z * fz;
    const double ai_dv_lat_x = ai_dv_x - ai_dv_fwd * fx;
    const double ai_dv_lat_z = ai_dv_z - ai_dv_fwd * fz;
    const double kb_scale = car.released ? 1.0 : 0.35;

    const double ai_lat_imp = -(j_mag * (nx * rx + nz * rz));
    const double ai_long_imp = -(j_mag * (nx * fx + nz * fz));
    const double torque =
        std::clamp(loc_f, -kHalfL, kHalfL) * ai_lat_imp - std::clamp(loc_r, -kHalfW, kHalfW) * ai_long_imp;
    const double ai_inertia = std::max(1200.0, ai_mass * 1.9);
    const double d_yaw = std::clamp((torque * 0.75 * kb_scale) / ai_inertia, -2.8, 2.8);
    car.spin_yaw_rate = std::clamp(car.spin_yaw_rate + d_yaw, -3.2, 3.2);
    car.roll = std::clamp(car.roll + std::clamp((ai_lat_imp / ai_mass) * 0.022, -0.16, 0.16), -0.20, 0.20);
    car.pitch_impulse =
        std::clamp(car.pitch_impulse + std::clamp((-ai_long_imp / ai_mass) * 0.014, -0.12, 0.12), -0.16, 0.16);

    const double dv_ai = j_mag / ai_mass;
    if (car.released && (std::fabs(car.spin_yaw_rate) > 0.3 || dv_ai > 2.5)) {
      // Transfer forward velocity + impact impulse into world-space slide momentum so
      // spinning cars skid along their momentum vector while braking instead of driving
      // forward along their spinning nose. Keep collision box active (no crash ghosting).
      car.knockback_vx = fx * car.speed + car.knockback_vx + ai_dv_x * 0.75;
      car.knockback_vz = fz * car.speed + car.knockback_vz + ai_dv_z * 0.75;
      const double kb_mag = std::hypot(car.knockback_vx, car.knockback_vz);
      if (kb_mag > 22.0) {
        car.knockback_vx *= 22.0 / kb_mag;
        car.knockback_vz *= 22.0 / kb_mag;
      }
      car.speed = 0.0;
    } else {
      car.knockback_vx += (ai_dv_lat_x + ai_dv_fwd * 0.45 * fx) * kb_scale;
      car.knockback_vz += (ai_dv_lat_z + ai_dv_fwd * 0.45 * fz) * kb_scale;
      const double kb_mag = std::hypot(car.knockback_vx, car.knockback_vz);
      if (kb_mag > 12.0) {
        car.knockback_vx *= 12.0 / kb_mag;
        car.knockback_vz *= 12.0 / kb_mag;
      }
      if (car.released) {
        if (ai_dv_fwd < 0.0) {
          car.speed = std::max(0.0, car.speed + ai_dv_fwd * 0.6);
        } else {
          car.speed = std::min(car.speed + std::min(ai_dv_fwd * 0.25, 4.5), 48.0);
        }
      }
    }

    if (car.released) {
      if (dv_ai > 1.8) car.recovery_timer = std::max(car.recovery_timer, std::clamp(0.7 + dv_ai * 0.15, 0.7, 3.0));
    }

    if (j_mag > out.impulse_magnitude) {
      out.hit = true;
      out.car_id = car.id;
      out.contact_point = {0.5 * (player_pos.x + car.position.x), 0.5 * (player_pos.y + car.position.y) + 0.5,
                           0.5 * (player_pos.z + car.position.z)};
      out.player_impulse = {j_mag * nx, 0.0, j_mag * nz};
      out.impulse_magnitude = j_mag;
      out.closing_speed_mps = std::max(0.0, -vn);
    }
  }
  return out;
}

void ScriptedCars::step(double dt, const Roads* roads, const GroundFn& ground, const StepOptions& opts) {
  if (dt <= 0.0) return;
  dt = std::min(dt, 0.25);

  const double kb_decay = std::exp(-5.5 * dt);
  const double spin_decay = std::exp(-6.0 * dt);
  const double imp_decay = std::exp(-7.5 * dt);

  for (size_t ci = 0; ci < cars_.size(); ++ci) {
    auto& car = cars_[ci];
    if (car.ghost_timer > 0.0) car.ghost_timer = std::max(0.0, car.ghost_timer - dt);
    if (car.recovery_timer > 0.0) car.recovery_timer = std::max(0.0, car.recovery_timer - dt);
    car.pitch_impulse *= imp_decay;

    if (!car.released) {
      // Allow parked cars to recoil and settle cleanly if bumped by the player,
      // clamped against .fiz walls so bumped parked cars cannot slide through barriers.
      if (std::hypot(car.knockback_vx, car.knockback_vz) > 0.01 || std::fabs(car.spin_yaw_rate) > 0.005) {
        const double old_x = car.position.x, old_z = car.position.z;
        double next_x = old_x + car.knockback_vx * dt;
        double next_z = old_z + car.knockback_vz * dt;
        const double step_dx = next_x - old_x, step_dz = next_z - old_z;
        const double step_len = std::hypot(step_dx, step_dz);
        if (step_len > 1e-5) {
          if (const drive::Ground* wg = active_wall_ground()) {
            const double ux = step_dx / step_len, uz = step_dz / step_len;
            constexpr double kCarRadius = 1.8;
            drive::Hit wh{};
            if (wg->raycast({old_x, car.position.y + 0.7, old_z}, {ux, 0.0, uz}, step_len + kCarRadius, wh) &&
                std::fabs(wh.normal.y) < 0.70) {
              const double allowed = std::max(0.0, wh.distance - kCarRadius);
              next_x = old_x + ux * allowed;
              next_z = old_z + uz * allowed;
              car.knockback_vx *= -0.25;
              car.knockback_vz *= -0.25;
              car.spin_yaw_rate *= 0.5;
            }
          }
        }
        car.position.x = next_x;
        car.position.z = next_z;
        car.heading = wrap_angle(car.heading + car.spin_yaw_rate * dt);
        car.vx = (car.position.x - old_x) / dt;
        car.vz = (car.position.z - old_z) / dt;
        car.knockback_vx *= std::exp(-8.0 * dt);
        car.knockback_vz *= std::exp(-8.0 * dt);
        car.spin_yaw_rate *= std::exp(-8.0 * dt);
      } else {
        car.vx = 0.0;
        car.vz = 0.0;
        car.knockback_vx = 0.0;
        car.knockback_vz = 0.0;
        car.spin_yaw_rate = 0.0;
      }
      car.roll *= imp_decay;
      // Lazily snap parked cars once world collision is streamed in.
      if (!car.ground_snapped && ground) {
        double gy = car.position.y;
        if (snap_y(ground, car.position.x, car.position.y, car.position.z, car.snap_to_ground, gy)) {
          car.position.y = gy;
          car.ground_snapped = true;
        }
      }
      continue;
    }

    car.age += dt;
    double desired = car.target_speed;

    // Gentle pacing for lead cars (e.g. Darius Flynt's 599XX during the opening
    // Viper drive) so they remain visible ahead of the player rather than vanishing
    // kilometres ahead or getting left behind.
    if (car.pace_ahead && opts.has_player) {
      const double pfx = std::sin(opts.player_heading), pfz = std::cos(opts.player_heading);
      const double ahead = (car.position.x - opts.player_pos.x) * pfx + (car.position.z - opts.player_pos.z) * pfz;
      if (ahead > 115.0) {
        desired = std::min(desired, std::max(18.0, opts.player_speed * 0.85));
      } else if (ahead < 40.0) {
        desired = std::max(desired, std::min(62.0, opts.player_speed + 10.0));
      }
    }

    if (roads && car.road < 0) attach_to_road(car, *roads);

    // Obstacle / traffic awareness ahead: slow gently or nudge lane left to pass.
    double lane_nudge = 0.0;
    const double cfx = std::sin(car.heading), cfz = std::cos(car.heading);
    const double crx = cfz, crz = -cfx;
    auto check_ahead_blocker = [&](double ox, double oz, double ospeed) {
      const double dx = ox - car.position.x, dz = oz - car.position.z;
      const double fwd = dx * cfx + dz * cfz;
      if (fwd <= 3.0 || fwd > 32.0) return;
      const double lat = dx * crx + dz * crz;
      if (std::fabs(lat) > 2.3) return;
      if (fwd < 14.0) {
        desired = std::min(desired, std::max(6.0, ospeed * 0.92));
      }
      // Shift cleanly toward the passing lane away from the blocker.
      lane_nudge = (lat >= 0.0) ? std::min(lane_nudge, -2.1) : std::max(lane_nudge, 1.4);
    };
    for (size_t oj = 0; oj < cars_.size(); ++oj) {
      if (oj == ci) continue;
      check_ahead_blocker(cars_[oj].position.x, cars_[oj].position.z, cars_[oj].speed);
    }
    if (opts.obstacles && opts.obstacle_count > 0) {
      for (size_t oi = 0; oi < opts.obstacle_count; ++oi) {
        check_ahead_blocker(opts.obstacles[oi].x, opts.obstacles[oi].z, opts.obstacles[oi].speed);
      }
    }

    const double prev_speed = car.speed;
    P3 aim_pos{car.position.x + cfx * 15.0, car.position.y, car.position.z + cfz * 15.0};
    std::array<double, 2> aim_dir{cfx, cfz};
    double curve_limit = 1e9;

    if (roads && car.road >= 0 && size_t(car.road) < roads->roads().size()) {
      // Smooth dynamic lookahead: stretches further when off-road (e.g. Diner lot
      // exits) so the car arcs forward naturally onto the highway instead of
      // crabbing sideways through walls/fences.
      double look_m = std::clamp(5.5 + 0.52 * car.speed, 5.5, 28.0);
      if (std::fabs(car.lateral) > 4.0) look_m = std::max(look_m, 12.0 + 1.8 * std::fabs(car.lateral));
      const double want_lane = std::clamp(car.target_lateral + lane_nudge, -2.5, 3.2);
      sample_lookahead(car, *roads, look_m, want_lane, aim_pos, aim_dir, curve_limit);
      desired = std::min(desired, curve_limit);
    }

    // Smooth longitudinal acceleration & braking; during post-impact spin or fast slide,
    // brake to a stop instead of accelerating along the spinning nose direction.
    const bool spinning = std::fabs(car.spin_yaw_rate) > 0.3;
    const bool crash_braking = spinning || std::hypot(car.knockback_vx, car.knockback_vz) > 2.5;
    if (crash_braking) desired = 0.0;
    else if (car.recovery_timer > 0.0) desired = std::min(desired, 14.0);
    const double dv = desired - car.speed;
    if (dv >= 0.0 && !crash_braking) {
      const double accel_cap = (car.recovery_timer > 0.0) ? 7.0 : 10.5;
      car.speed += std::min(dv, accel_cap * dt);
      car.braking = false;
    } else {
      const double decel_cap = crash_braking ? 14.0 : 11.0;
      car.speed += std::max(dv, -decel_cap * dt);
      car.braking = crash_braking || dv < -1.8;
    }
    car.speed = std::max(0.0, car.speed);
    const double long_accel = (car.speed - prev_speed) / std::max(dt, 1e-4);

    // Ackermann pure-pursuit steering toward the chord-smoothed lookahead point.
    const double ax = aim_pos.x - car.position.x;
    const double az = aim_pos.z - car.position.z;
    const double aim_dist = std::hypot(ax, az);
    double target_steer = 0.0;
    if (aim_dist > 0.5) {
      const double bearing = std::atan2(ax, az);
      const double alpha = wrap_angle(bearing - car.heading);
      const double raw_steer = std::atan2(2.0 * kWheelbase * std::sin(alpha), std::max(3.5, aim_dist));
      // Speed-sensitive lateral-G steer cap prevents sudden violent yanks at speed.
      const double v2 = car.speed * car.speed;
      const double lat_cap = (v2 > 16.0) ? std::atan((10.5 * kWheelbase) / v2) : 0.45;
      const double steer_lim = std::clamp(lat_cap, 0.07, 0.45);
      target_steer = std::clamp(raw_steer, -steer_lim, steer_lim);
    }

    // Rate-limited, smooth front wheel steering (eliminates wheel jitter).
    const double max_steer_step = 2.2 * dt;
    const double steer_blend = std::min(1.0, 9.0 * dt);
    const double steer_delta = std::clamp((target_steer - car.steer_angle) * steer_blend, -max_steer_step, max_steer_step);
    car.steer_angle = std::clamp(car.steer_angle + steer_delta, -0.45, 0.45);

    const double steer_yaw = (car.speed / kWheelbase) * std::tan(car.steer_angle);
    car.yaw_rate = steer_yaw + car.spin_yaw_rate;
    car.heading = wrap_angle(car.heading + car.yaw_rate * dt);

    const P3 old_pos = car.position;
    const double nfx = std::sin(car.heading), nfz = std::cos(car.heading);
    const double move_vx = spinning ? car.knockback_vx : (nfx * car.speed + car.knockback_vx);
    const double move_vz = spinning ? car.knockback_vz : (nfz * car.speed + car.knockback_vz);
    double next_x = old_pos.x + move_vx * dt;
    double next_z = old_pos.z + move_vz * dt;
    const double step_dx = next_x - old_pos.x;
    const double step_dz = next_z - old_pos.z;
    const double step_len = std::hypot(step_dx, step_dz);
    if (step_len > 1e-5) {
      // Clamp & bounce against .fiz vertical walls/barriers so crashed scripted cars
      // cannot spiral straight through guardrails, walls, or cliffs.
      if (const drive::Ground* wg = active_wall_ground()) {
        const double ux = step_dx / step_len, uz = step_dz / step_len;
        constexpr double kCarRadius = 1.8;
        drive::Hit wh{};
        if (wg->raycast({old_pos.x, old_pos.y + 0.7, old_pos.z}, {ux, 0.0, uz}, step_len + kCarRadius, wh) &&
            std::fabs(wh.normal.y) < 0.70) {
          const double allowed = std::max(0.0, wh.distance - kCarRadius);
          next_x = old_pos.x + ux * allowed;
          next_z = old_pos.z + uz * allowed;
          const double nlen = std::hypot(wh.normal.x, wh.normal.z);
          if (nlen > 1e-4) {
            const double wnx = wh.normal.x / nlen, wnz = wh.normal.z / nlen;
            const double vn = car.knockback_vx * wnx + car.knockback_vz * wnz;
            if (vn < 0.0) {
              car.knockback_vx = (car.knockback_vx - 1.35 * vn * wnx) * 0.65;
              car.knockback_vz = (car.knockback_vz - 1.35 * vn * wnz) * 0.65;
            }
            if (nfx * wnx + nfz * wnz < -0.2) car.speed *= 0.35;
            next_x += wnx * 0.05;
            next_z += wnz * 0.05;
          } else {
            car.knockback_vx *= -0.3;
            car.knockback_vz *= -0.3;
            car.speed *= 0.3;
          }
          car.spin_yaw_rate *= 0.5;
        }
      }
      if (ground && (spinning || car.recovery_timer > 0.0 || std::hypot(car.knockback_vx, car.knockback_vz) > 1.0)) {
        double probe_y = old_pos.y;
        const bool has_g = ground(next_x, old_pos.y, next_z, probe_y);
        if (!has_g || (probe_y - old_pos.y) > 0.85 || (old_pos.y - probe_y) > 2.2) {
          next_x = old_pos.x;
          next_z = old_pos.z;
          car.knockback_vx *= -0.35;
          car.knockback_vz *= -0.35;
          car.speed *= 0.25;
          car.spin_yaw_rate *= 0.5;
        }
      }
    }
    car.position.x = next_x;
    car.position.z = next_z;
    car.vx = (car.position.x - old_pos.x) / dt;
    car.vz = (car.position.z - old_pos.z) / dt;
    const double kb_spd0 = std::hypot(car.knockback_vx, car.knockback_vz);
    if (kb_spd0 > 0.05 && (spinning || car.recovery_timer > 0.0)) {
      const double kb_spd1 = std::max(0.0, kb_spd0 - 9.0 * dt) * std::exp(-1.4 * dt);
      const double sc = kb_spd1 / kb_spd0;
      car.knockback_vx *= sc;
      car.knockback_vz *= sc;
    } else {
      car.knockback_vx *= kb_decay;
      car.knockback_vz *= kb_decay;
    }
    car.spin_yaw_rate *= spin_decay;

    // Update road progress (s, lateral) by projecting the car's integrated
    // position onto the road — NEVER snapping position onto polyline vertices.
    if (roads && car.road >= 0 && size_t(car.road) < roads->roads().size()) {
      const Road& rd0 = roads->roads()[size_t(car.road)];
      const double expected_s = car.s + car.dir * car.speed * dt;
      double new_lat = car.lateral;
      const double proj_s = project_onto_road(rd0, car.position.x, car.position.z, expected_s, new_lat, car.dir);
      car.s = proj_s;
      car.lateral = new_lat;
      if (car.dir > 0 && car.s >= rd0.length - 0.35) {
        const double over = std::max(0.0, expected_s - rd0.length);
        if (!advance_junction(car, *roads, over)) {
          // Re-attach cleanly near current world position if road ends.
          attach_to_road(car, *roads);
        } else if (car.road >= 0 && size_t(car.road) < roads->roads().size()) {
          car.s = project_onto_road(roads->roads()[size_t(car.road)], car.position.x, car.position.z, car.s,
                                    car.lateral, car.dir);
        }
      } else if (car.dir < 0 && car.s <= 0.35) {
        const double over = std::max(0.0, -expected_s);
        if (!advance_junction(car, *roads, over)) {
          attach_to_road(car, *roads);
        } else if (car.road >= 0 && size_t(car.road) < roads->roads().size()) {
          car.s = project_onto_road(roads->roads()[size_t(car.road)], car.position.x, car.position.z, car.s,
                                    car.lateral, car.dir);
        }
      } else if (std::fabs(car.lateral) > 28.0) {
        // Knocked far onto another nearby road: re-attach cleanly.
        attach_to_road(car, *roads);
      }
      if (car.road >= 0 && size_t(car.road) < roads->roads().size()) {
        car.position.y = roads->point_at(car.road, car.s).y;
      }
    }

    double gy = car.position.y;
    if (snap_y(ground, car.position.x, car.position.y, car.position.z, false, gy)) {
      car.position.y = gy;
      car.ground_snapped = true;
    }

    // Smooth slope pitch + accel squat / brake dive + outward corner body roll.
    const double horiz = std::hypot(car.position.x - old_pos.x, car.position.z - old_pos.z);
    if (horiz > 0.02) {
      const double slope_pitch = std::clamp(std::atan2(car.position.y - old_pos.y, horiz), -0.35, 0.35);
      const double dyn_pitch = std::clamp(long_accel * 0.0045, -0.045, 0.045);
      const double target_pitch = std::clamp(slope_pitch + dyn_pitch + car.pitch_impulse, -0.38, 0.38);
      car.pitch += (target_pitch - car.pitch) * std::min(1.0, 9.0 * dt);
    }
    const double lat_accel = car.speed * steer_yaw;
    const double target_roll = std::clamp(-lat_accel * 0.010, -0.09, 0.09);
    car.roll += (target_roll - car.roll) * std::min(1.0, 7.5 * dt);
  }

  resolve_car_pairs(dt);

  cars_.erase(std::remove_if(cars_.begin(), cars_.end(),
                             [](const ScriptedCar& c) {
                               return c.released && c.despawn_after > 0.0 && c.age >= c.despawn_after;
                             }),
              cars_.end());
}

}  // namespace traffic
