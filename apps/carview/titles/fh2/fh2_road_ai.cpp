#include "titles/fh2/fh2_road_director.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace carview {
namespace {

constexpr double kPi = 3.14159265358979323846;

constexpr std::array<std::array<float, 3>, 10> kTrafficPaints{{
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

constexpr std::array<DrivatarSeed, Fh2RoadAiSystem::kDrivatarCount> kDrivatarRoster{{
    {"LUCA ROSSI", "A", 784, 29.0, {0.86f, 0.11f, 0.10f}},
    {"CAMILLE LAURENT", "S1", 845, 33.0, {0.10f, 0.42f, 0.90f}},
    {"MATTEO CONTI", "S1", 872, 35.0, {0.96f, 0.78f, 0.08f}},
    {"SOPHIE MOREAU", "A", 765, 27.5, {0.94f, 0.94f, 0.96f}},
    {"MARCO BIANCHI", "S2", 918, 38.0, {0.98f, 0.44f, 0.06f}},
    {"ELENA RICCI", "B", 695, 24.5, {0.18f, 0.76f, 0.24f}},
}};

double wrap_angle_local(double a) {
  while (a > kPi) a -= 2.0 * kPi;
  while (a < -kPi) a += 2.0 * kPi;
  return a;
}

template <typename ActorT>
bool step_stunned_road_actor(ActorT& actor, double dt, const traffic::Roads* roads, const world::ICollisionWorld& col) {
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
  actor.heading = wrap_angle_local(actor.heading + actor.yaw_rate * dt);
  if (!actor.grounded_once ||
      std::hypot(actor.position.x - actor.ground_x, actor.position.z - actor.ground_z) >= 0.85) {
    double gy = actor.position.y;
    ground_road_vehicle_4wheels(col, actor.position.x, actor.position.z, gy, actor.heading, gy, actor.orientation);
    actor.position.y = gy;
    actor.ground_x = actor.position.x;
    actor.ground_z = actor.position.z;
    actor.grounded_once = true;
  }
  actor.speed = std::hypot(actor.velocity.x, actor.velocity.z);
  actor.accel = 0.0;
  actor.braking = true;
  actor.steer_angle = std::clamp(-actor.yaw_rate * 0.22, -0.45, 0.45);
  actor.wheel_spin += actor.speed * dt * 0.45 / 0.33;

  if (actor.stun_timer_s <= 0.0) {
    actor.spin_yaw_rate = 0.0;
    actor.yaw_rate = 0.0;
    const bool have_roads = (roads != nullptr && !roads->roads().empty());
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
}

template <typename ActorT>
void ground_agent_if_moved(ActorT& a, const world::ICollisionWorld& col, double wx, double wz, double fallback_y,
                           double& out_y) {
  if (!a.grounded_once || std::hypot(wx - a.ground_x, wz - a.ground_z) >= 0.85) {
    ground_road_vehicle_4wheels(col, wx, wz, fallback_y, a.heading, out_y, a.orientation);
    a.ground_x = wx;
    a.ground_z = wz;
    a.grounded_once = true;
  }
}

template <typename ActorT>
bool advance_agent_along_road(ActorT& a, double dt, const traffic::Roads* roads, const world::ICollisionWorld& col,
                              double turn_rate, double steer_gain, double max_steer) {
  const bool have_roads = (roads != nullptr && !roads->roads().empty());
  const double prev_head = a.heading;
  if (have_roads && a.road >= 0 && size_t(a.road) < roads->roads().size()) {
    if (!Fh2RoadAiSystem::walk_along(*roads, a.road, a.s, a.dir, a.speed * dt, a.id)) return false;
    std::array<double, 2> tan{0.0, 1.0};
    const traffic::P3 pt = roads->point_at(a.road, a.s, nullptr, &tan);
    const double fx = tan[0] * double(a.dir);
    const double fz = tan[1] * double(a.dir);
    const auto rgt = traffic::right_of(fx, fz);
    const double wx = pt.x + rgt[0] * a.lateral;
    const double wz = pt.z + rgt[1] * a.lateral;
    const double target_head = std::atan2(fx, fz);
    a.heading = prev_head + wrap_angle_local(target_head - prev_head) * std::clamp(dt * turn_rate, 0.0, 1.0);
    a.yaw_rate = wrap_angle_local(a.heading - prev_head) / std::max(1e-6, dt);
    a.steer_angle = std::clamp(wrap_angle_local(target_head - prev_head) * steer_gain, -max_steer, max_steer);
    double gy = a.grounded_once ? a.position.y : pt.y;
    ground_agent_if_moved(a, col, wx, wz, pt.y, gy);
    a.position = {wx, gy, wz};
  } else {
    const double wx = a.position.x + std::sin(a.heading) * a.speed * dt;
    const double wz = a.position.z + std::cos(a.heading) * a.speed * dt;
    double gy = a.position.y;
    ground_agent_if_moved(a, col, wx, wz, gy, gy);
    a.position = {wx, gy, wz};
    a.yaw_rate = 0.0;
    a.steer_angle = 0.0;
  }
  a.velocity = {std::sin(a.heading) * a.speed, 0.0, std::cos(a.heading) * a.speed};
  a.spin_yaw_rate = 0.0;
  return true;
}

}  // namespace

void Fh2RoadAiSystem::reset() {
  traffic_.clear();
  drivatars_.clear();
  rng_ = 0x464832524F414453ULL;
  initialized_ = false;
}

double Fh2RoadAiSystem::wrap_angle(double a) {
  return wrap_angle_local(a);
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

bool Fh2RoadAiSystem::has_spawn_clearance(const drive::Vec3& player_pos, double x, double z, double min_player_d,
                                          double min_car_d) const {
  if (std::hypot(x - player_pos.x, z - player_pos.z) < min_player_d) return false;
  for (const auto& t : traffic_) {
    if (t.active && std::hypot(x - t.position.x, z - t.position.z) < min_car_d) return false;
  }
  for (const auto& d : drivatars_) {
    if (d.active && std::hypot(x - d.position.x, z - d.position.z) < min_car_d) return false;
  }
  return true;
}

bool Fh2RoadAiSystem::place_agent_on_road(const traffic::Roads* roads, const world::ICollisionWorld& col,
                                          const drive::Vec3& player_pos, int road_idx, double s, int dir, double lat,
                                          drive::Vec3& out_pos, drive::Quat& out_ori, double& out_head) {
  if (roads == nullptr || road_idx < 0 || size_t(road_idx) >= roads->roads().size()) return false;
  std::array<double, 2> tan{0.0, 1.0};
  const traffic::P3 pt = roads->point_at(road_idx, s, nullptr, &tan);
  const double fx = tan[0] * double(dir);
  const double fz = tan[1] * double(dir);
  const auto rgt = traffic::right_of(fx, fz);
  const double wx = pt.x + rgt[0] * lat;
  const double wz = pt.z + rgt[1] * lat;
  double gy = pt.y;
  if (!col.sample_height(wx, wz, gy)) {
    if (std::hypot(wx - player_pos.x, wz - player_pos.z) < 220.0) return false;
  }
  out_head = std::atan2(fx, fz);
  double grounded_y = gy;
  ground_road_vehicle_4wheels(col, wx, wz, gy, out_head, grounded_y, out_ori);
  out_pos = {wx, grounded_y, wz};
  return true;
}

bool Fh2RoadAiSystem::try_add_traffic_at_walk(const traffic::Roads* roads, const world::ICollisionWorld& col,
                                              const drive::Vec3& player_pos, int player_road, double player_s,
                                              double dist_along, int walk_dir, int travel_dir, double speed_mps) {
  if (traffic_.size() >= kTrafficTargetCount || roads == nullptr || player_road < 0) return false;
  int r = player_road;
  double s = player_s;
  int d = walk_dir;
  if (!walk_along(*roads, r, s, d, dist_along, uint32_t(traffic_.size() + 1u))) return false;

  const auto& rd = roads->roads()[size_t(r)];
  const int car_dir = (travel_dir == walk_dir) ? d : (rd.oneway ? d : -d);
  drive::Vec3 pos{};
  drive::Quat ori{};
  double head = 0.0;
  if (!place_agent_on_road(roads, col, player_pos, r, s, car_dir, kEuroRightLaneM, pos, ori, head)) return false;
  if (!has_spawn_clearance(player_pos, pos.x, pos.z, 28.0, 20.0)) return false;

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

void Fh2RoadAiSystem::populate_traffic_from_segments(const traffic::Roads& roads, const world::ICollisionWorld& col,
                                                     const drive::Vec3& player_pos) {
  const auto segs = roads.segments_within(player_pos.x, player_pos.z, 300.0);
  if (segs.empty()) return;
  const size_t stride = std::max<size_t>(1, segs.size() / 48u);
  for (size_t pass = 0; pass < 3 && traffic_.size() < kTrafficTargetCount; ++pass) {
    for (size_t idx = pass; idx < segs.size() && traffic_.size() < kTrafficTargetCount; idx += stride) {
      const int r = segs[idx].first;
      const int seg = segs[idx].second;
      if (r < 0 || size_t(r) >= roads.roads().size()) continue;
      const auto& rd = roads.roads()[size_t(r)];
      if (rd.disabled || rd.length < 18.0 || seg < 0 || size_t(seg) >= rd.s.size()) continue;
      const double s = std::clamp(rd.s[size_t(seg)] + 6.0, 2.0, std::max(2.0, rd.length - 2.0));
      const int car_dir = (!rd.oneway && ((traffic_.size() + pass) % 2 == 1)) ? -1 : 1;
      drive::Vec3 pos{};
      drive::Quat ori{};
      double head = 0.0;
      if (!place_agent_on_road(&roads, col, player_pos, r, s, car_dir, kEuroRightLaneM, pos, ori, head)) continue;
      const double pd = std::hypot(pos.x - player_pos.x, pos.z - player_pos.z);
      if (pd < 32.0 || pd > 295.0 || !has_spawn_clearance(player_pos, pos.x, pos.z, 32.0, 22.0)) continue;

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

void Fh2RoadAiSystem::populate_traffic_fallback(const world::ICollisionWorld& col, const drive::Vec3& player_pos,
                                                double player_heading) {
  const double pfx = std::sin(player_heading);
  const double pfz = std::cos(player_heading);
  const double prx = pfz;
  const double prz = -pfx;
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
}

void Fh2RoadAiSystem::populate_drivatars(const traffic::Roads* roads, const world::ICollisionWorld& col,
                                         const drive::Vec3& player_pos, double player_heading, int player_road,
                                         double player_s, int player_dir) {
  const bool have_roads = (roads != nullptr && !roads->roads().empty());
  const double pfx = std::sin(player_heading);
  const double pfz = std::cos(player_heading);
  const double prx = pfz;
  const double prz = -pfx;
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
        if (place_agent_on_road(roads, col, player_pos, r, s, car_dir, kEuroRightLaneM, dr.position, dr.orientation,
                                dr.heading) &&
            has_spawn_clearance(player_pos, dr.position.x, dr.position.z, 38.0, 18.0)) {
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
      const size_t stride = std::max<size_t>(1, segs.size() / 32u);
      for (size_t k = di; k < segs.size(); k += stride) {
        const int r = segs[k].first;
        const int seg = segs[k].second;
        if (r < 0 || size_t(r) >= roads->roads().size()) continue;
        const auto& rd = roads->roads()[size_t(r)];
        if (rd.disabled || rd.length < 24.0 || seg < 0 || size_t(seg) >= rd.s.size()) continue;
        const double s = std::clamp(rd.s[size_t(seg)] + 8.0, 2.0, std::max(2.0, rd.length - 2.0));
        const int car_dir = (!rd.oneway && (di % 2 == 1)) ? -1 : 1;
        if (!place_agent_on_road(roads, col, player_pos, r, s, car_dir, kEuroRightLaneM, dr.position, dr.orientation,
                                 dr.heading)) {
          continue;
        }
        const double pd = std::hypot(dr.position.x - player_pos.x, dr.position.z - player_pos.z);
        if (pd < 42.0 || pd > 235.0 || !has_spawn_clearance(player_pos, dr.position.x, dr.position.z, 42.0, 22.0)) {
          continue;
        }
        dr.road = r;
        dr.dir = car_dir;
        dr.s = s;
        dr.velocity = {std::sin(dr.heading) * dr.speed, 0.0, std::cos(dr.heading) * dr.speed};
        dr.active = true;
        placed = true;
        break;
      }
    }
    if (!placed) {
      const double along = (di < 4u ? 1.0 : -1.0) * kDrivatarInitDist[di];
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
}

void Fh2RoadAiSystem::populate_initial(const traffic::Roads* roads, const world::ICollisionWorld& col,
                                       const drive::Vec3& player_pos, double player_heading) {
  traffic_.clear();
  drivatars_.clear();
  rng_ = 0x464832524F414453ULL;

  const bool have_roads = (roads != nullptr && !roads->roads().empty());
  const double pfx = std::sin(player_heading);
  const double pfz = std::cos(player_heading);

  int player_road = -1;
  int player_dir = 1;
  double player_s = 0.0;
  if (have_roads) {
    const traffic::RoadHit player_hit = roads->nearest(player_pos.x, player_pos.z, false, 140.0);
    if (player_hit.road >= 0 && size_t(player_hit.road) < roads->roads().size()) {
      player_road = player_hit.road;
      player_s = player_hit.s;
      std::array<double, 2> rtan{0.0, 1.0};
      (void)roads->point_at(player_road, player_s, nullptr, &rtan);
      player_dir = (rtan[0] * pfx + rtan[1] * pfz >= 0.0) ? 1 : -1;
    }
  }

  static constexpr std::array<double, 5> kAheadTrafficDist = {42.0, 74.0, 108.0, 144.0, 188.0};
  for (size_t i = 0; i < kAheadTrafficDist.size(); ++i) {
    const int travel_dir = (i % 2 == 0) ? -player_dir : player_dir;
    (void)try_add_traffic_at_walk(roads, col, player_pos, player_road, player_s, kAheadTrafficDist[i], player_dir,
                                  travel_dir, 14.5 + double(i % 4) * 2.1);
  }

  if (have_roads && traffic_.size() < kTrafficTargetCount) {
    populate_traffic_from_segments(*roads, col, player_pos);
    for (int b = 0; b < 16 && traffic_.size() < kTrafficTargetCount; ++b) {
      const int wdir = (b % 2 == 0) ? -player_dir : player_dir;
      const int tdir = (b % 3 == 0) ? -wdir : wdir;
      (void)try_add_traffic_at_walk(roads, col, player_pos, player_road, player_s, 48.0 + double(b) * 26.0, wdir, tdir,
                                    14.0 + double(b % 6) * 1.5);
    }
  }

  populate_traffic_fallback(col, player_pos, player_heading);
  populate_drivatars(roads, col, player_pos, player_heading, player_road, player_s, player_dir);
  initialized_ = true;
}

bool Fh2RoadAiSystem::nearest_obstacle_ahead(uint32_t self_id, const drive::Vec3& pos, double heading,
                                             const drive::Vec3& player_pos, double player_heading, double player_speed,
                                             double& out_gap, double& out_speed) const {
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
    if (std::fabs(dx * rx + dz * rz) > 2.8) return;
    if (along < out_gap) {
      out_gap = along;
      out_speed = ospeed;
      found = true;
    }
  };

  const double p_proj = std::sin(player_heading) * fx + std::cos(player_heading) * fz;
  test_other(player_pos, (p_proj > 0.25) ? std::max(0.0, player_speed) : 0.0);
  for (const auto& t : traffic_) {
    if (t.active && t.id != self_id) test_other(t.position, t.speed);
  }
  for (const auto& d : drivatars_) {
    if (d.active && d.id != self_id) test_other(d.position, d.speed);
  }
  return found;
}

void Fh2RoadAiSystem::recycle_agent(const traffic::Roads* roads, const world::ICollisionWorld& col,
                                    const drive::Vec3& player_pos, double player_heading, uint32_t id, int& road_io,
                                    double& s_io, int& dir_io, drive::Vec3& pos_io, drive::Vec3& vel_io,
                                    drive::Quat& ori_io, double& head_io, double& yaw_rate_io, double& stun_io,
                                    double& spin_io, double cruise_spd, double min_r, double max_r) {
  stun_io = 0.0;
  spin_io = 0.0;
  yaw_rate_io = 0.0;
  const bool have_roads = (roads != nullptr && !roads->roads().empty());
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
  const double pfx = std::sin(player_heading);
  const double pfz = std::cos(player_heading);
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
}

void Fh2RoadAiSystem::step_traffic_agent(double dt, const traffic::Roads* roads, const world::ICollisionWorld& col,
                                         const drive::Vec3& player_pos, double player_heading, double player_speed,
                                         Fh2TrafficAgent& t) {
  if (!t.active) return;
  if (step_stunned_road_actor(t, dt, roads, col)) {
    if (std::hypot(t.position.x - player_pos.x, t.position.z - player_pos.z) > 325.0) {
      recycle_agent(roads, col, player_pos, player_heading, t.id, t.road, t.s, t.dir, t.position, t.velocity,
                    t.orientation, t.heading, t.yaw_rate, t.stun_timer_s, t.spin_yaw_rate, t.base_speed, 120.0, 290.0);
    }
    return;
  }

  const bool have_roads = (roads != nullptr && !roads->roads().empty());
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
  bool slowing = false;
  if (nearest_obstacle_ahead(t.id, t.position, t.heading, player_pos, player_heading, player_speed, gap, ahead_spd)) {
    if (gap < 9.5) {
      target_spd = 0.0;
      slowing = true;
    } else if (gap < 34.0) {
      const double blend = std::clamp((gap - 9.5) / 24.5, 0.0, 1.0);
      const double desired = ahead_spd * 0.92 + (target_spd - ahead_spd * 0.92) * blend;
      if (desired < target_spd - 0.5) slowing = true;
      target_spd = std::min(target_spd, desired);
    }
  }
  t.accel = std::clamp((target_spd - t.speed) * 2.4, -8.5, 2.8);
  t.speed = std::clamp(t.speed + t.accel * dt, 0.0, 26.0);
  t.braking = slowing || (t.accel < -0.55) || (t.speed < 1.0);
  t.wheel_spin += t.speed * dt / 0.33;

  if (!advance_agent_along_road(t, dt, roads, col, 8.0, 2.2, 0.42)) {
    recycle_agent(roads, col, player_pos, player_heading, t.id, t.road, t.s, t.dir, t.position, t.velocity,
                  t.orientation, t.heading, t.yaw_rate, t.stun_timer_s, t.spin_yaw_rate, t.base_speed, 110.0, 290.0);
    return;
  }

  if (std::hypot(t.position.x - player_pos.x, t.position.z - player_pos.z) > 325.0) {
    recycle_agent(roads, col, player_pos, player_heading, t.id, t.road, t.s, t.dir, t.position, t.velocity,
                  t.orientation, t.heading, t.yaw_rate, t.stun_timer_s, t.spin_yaw_rate, t.base_speed, 120.0, 290.0);
  }
}

void Fh2RoadAiSystem::step_drivatar_agent(double dt, const traffic::Roads* roads, const world::ICollisionWorld& col,
                                          const drive::Vec3& player_pos, double player_heading, double player_speed,
                                          Fh2DrivatarAgent& dr) {
  if (!dr.active) return;
  if (step_stunned_road_actor(dr, dt, roads, col)) {
    if (std::hypot(dr.position.x - player_pos.x, dr.position.z - player_pos.z) > 265.0) {
      recycle_agent(roads, col, player_pos, player_heading, dr.id, dr.road, dr.s, dr.dir, dr.position, dr.velocity,
                    dr.orientation, dr.heading, dr.yaw_rate, dr.stun_timer_s, dr.spin_yaw_rate, dr.base_speed, 95.0,
                    235.0);
    }
    return;
  }

  const bool have_roads = (roads != nullptr && !roads->roads().empty());
  double target_spd = dr.base_speed;
  if (have_roads && dr.road >= 0 && size_t(dr.road) < roads->roads().size()) {
    const auto& rd = roads->roads()[size_t(dr.road)];
    int seg = 0;
    (void)roads->point_at(dr.road, dr.s, &seg, nullptr);
    if (seg >= 0 && size_t(seg) < rd.radius.size() && rd.radius[size_t(seg)] > 2.0 && rd.radius[size_t(seg)] < 110.0) {
      target_spd = std::min(target_spd, std::sqrt(9.5 * rd.radius[size_t(seg)]));
    }
  }
  double gap = 1e9, ahead_spd = 45.0;
  dr.target_lateral = kEuroRightLaneM;
  bool slowing = false;
  if (nearest_obstacle_ahead(dr.id, dr.position, dr.heading, player_pos, player_heading, player_speed, gap,
                             ahead_spd)) {
    if (gap < 28.0 && ahead_spd < dr.base_speed - 3.0) dr.target_lateral = -1.6;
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
  dr.accel = std::clamp((target_spd - dr.speed) * 2.8, -10.5, 5.8);
  dr.speed = std::clamp(dr.speed + dr.accel * dt, 0.0, 42.0);
  dr.braking = slowing || (dr.accel < -1.0);
  dr.wheel_spin += dr.speed * dt / 0.33;

  if (!advance_agent_along_road(dr, dt, roads, col, 9.5, 2.4, 0.45)) {
    recycle_agent(roads, col, player_pos, player_heading, dr.id, dr.road, dr.s, dr.dir, dr.position, dr.velocity,
                  dr.orientation, dr.heading, dr.yaw_rate, dr.stun_timer_s, dr.spin_yaw_rate, dr.base_speed, 95.0,
                  235.0);
    return;
  }

  if (std::hypot(dr.position.x - player_pos.x, dr.position.z - player_pos.z) > 265.0) {
    recycle_agent(roads, col, player_pos, player_heading, dr.id, dr.road, dr.s, dr.dir, dr.position, dr.velocity,
                  dr.orientation, dr.heading, dr.yaw_rate, dr.stun_timer_s, dr.spin_yaw_rate, dr.base_speed, 95.0,
                  235.0);
  }
}

void Fh2RoadAiSystem::step(double dt, const traffic::Roads* roads, const world::ICollisionWorld& col,
                           const drive::Vec3& player_pos, double player_heading, double player_speed) {
  if ((!initialized_ && traffic_.empty() && drivatars_.empty()) || dt <= 0.0) return;
  for (auto& t : traffic_) {
    step_traffic_agent(dt, roads, col, player_pos, player_heading, player_speed, t);
  }
  for (auto& dr : drivatars_) {
    step_drivatar_agent(dt, roads, col, player_pos, player_heading, player_speed, dr);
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
          const double dot_v = in_x * (ctan[0] * double(cand_dir)) + in_z * (ctan[1] * double(cand_dir));
          if (dot_v < -0.35) return;
          const double score = dot_v + double((branch_salt * 31u + uint32_t(nr_idx) * 17u) & 15u) * 0.012;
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

}  // namespace carview
