#include "safe_reset.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <map>
#include <vector>

#include "traffic/nav.h"
#include "traffic/roads.h"
#include "world/collision.h"
#include "world/road_follow.h"

namespace carview {
namespace {

std::filesystem::path find_nav_path(const std::filesystem::path& game_root, const std::filesystem::path& world_dir) {
  namespace fs = std::filesystem;
  std::error_code ec;
  if (!world_dir.empty() && fs::is_directory(world_dir, ec)) {
    const std::string stem = world_dir.filename().string();
    if (!stem.empty()) {
      const fs::path exact = world_dir / (stem + ".nav");
      if (fs::is_regular_file(exact, ec)) return exact;
    }
    for (const auto& entry : fs::directory_iterator(world_dir, ec)) {
      if (!entry.is_regular_file(ec)) continue;
      std::string ext = entry.path().extension().string();
      std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return char(std::tolower(c)); });
      if (ext == ".nav") return entry.path();
    }
  }
  return game_root / "media" / "tracks" / "colorado" / "colorado.nav";
}

bool is_unsafe_reset_surface(const world::Collision* collision, const drive::Hit& h) {
  if (h.tyre.is_hand_of_god) return true;
  if (h.surface == world::kSurfaceInvisible || h.surface == world::kSurfaceCameraCollision) return true;
  if (collision && h.surface >= 0) {
    std::string nm = collision->surface_name(h.surface);
    std::transform(nm.begin(), nm.end(), nm.begin(), [](unsigned char c) { return char(std::tolower(c)); });
    if (nm.empty() || nm == "none" || nm.find("water") != std::string::npos || nm.find("river") != std::string::npos ||
        nm.find("lake") != std::string::npos || nm.find("puddle") != std::string::npos ||
        nm.find("handofgod") != std::string::npos || nm.find("invisible") != std::string::npos ||
        nm.find("camera") != std::string::npos) {
      return true;
    }
  }
  return false;
}

}  // namespace

SafeReset::SafeReset() = default;
SafeReset::~SafeReset() = default;

bool SafeReset::open(const std::filesystem::path& game_root, std::string* error,
                     const std::filesystem::path& world_dir, const world::Collision* collision) {
  collision_ = collision;
  traffic::NavMap map;
  const std::filesystem::path nav_path = find_nav_path(game_root, world_dir);
  if (!traffic::read_nav(nav_path, map, error)) {
    roads_.reset();
    return false;
  }
  roads_ = std::make_unique<traffic::Roads>();
  roads_->build(map);
  return true;
}

void SafeReset::set_fallback_spawn(const drive::Vec3& pos, double heading) {
  fallback_pos_ = pos;
  fallback_heading_ = heading;
  has_fallback_ = std::isfinite(pos.x) && std::isfinite(pos.y) && std::isfinite(pos.z) && std::isfinite(heading);
}

bool SafeReset::place(const world::Streamer& streamer, drive::Vehicle& vehicle, double* distance) const {
  const drive::Vec3 at = vehicle.position();
  const auto& ground = streamer.ground();
  const bool pos_finite = std::isfinite(at.x) && std::isfinite(at.y) && std::isfinite(at.z);
  const bool void_drop = !pos_finite || at.y < -150.0;

  auto place_fallback = [&]() -> bool {
    if (!has_fallback_) return false;
    double fy = fallback_pos_.y;
    drive::Hit fh{};
    if (world::road_ground_height(ground, fallback_pos_.x, fallback_pos_.z, fallback_pos_.y, fy)) {
      // snapped to road height near host.start
    } else if (world::ground_height(ground, fallback_pos_.x, fallback_pos_.z, fallback_pos_.y + 10.0, fy, &fh) &&
               !is_unsafe_reset_surface(collision_, fh)) {
      // snapped to solid ground near host.start
    }
    vehicle.place({fallback_pos_.x, fy + 0.05, fallback_pos_.z}, fallback_heading_);
    if (distance) {
      if (pos_finite) {
        const double dx = fallback_pos_.x - at.x;
        const double dy = fy - at.y;
        const double dz = fallback_pos_.z - at.z;
        *distance = std::sqrt(dx * dx + dy * dy + dz * dz);
      } else {
        *distance = 0.0;
      }
    }
    return true;
  };

  if (void_drop) return place_fallback();
  if (!roads_) return place_fallback();

  constexpr double kStep = 4.0, kClearance = 3.0, kWalkReach = 60.0;
  constexpr std::array<double, 3> kRadii = {60.0, 250.0, 600.0};
  const drive::Vec3 fwd = drive::rotate(vehicle.orientation(), {0, 0, 1});
  const auto& all_roads = roads_->roads();

  for (const double radius : kRadii) {
    const auto segs = roads_->segments_within(at.x, at.z, radius);
    if (segs.empty()) continue;

    struct RoadCand {
      int road = -1;
      double s = 0.0;
      double d3_sq = 1e30;
    };
    std::map<int, RoadCand> best_per_road;
    const double max_r2 = radius * radius;
    for (const auto& [ri, si] : segs) {
      if (ri < 0 || size_t(ri) >= all_roads.size()) continue;
      const auto& road = all_roads[size_t(ri)];
      if (si < 0 || size_t(si + 1) >= road.points.size() || size_t(si) >= road.s.size()) continue;
      const auto& a = road.points[size_t(si)];
      const auto& b = road.points[size_t(si + 1)];
      const double vx = b.x - a.x;
      const double vz = b.z - a.z;
      const double len2 = vx * vx + vz * vz;
      const double t = len2 > 1e-9 ? std::clamp(((at.x - a.x) * vx + (at.z - a.z) * vz) / len2, 0.0, 1.0) : 0.0;
      const double px = a.x + t * vx;
      const double py = a.y + t * (b.y - a.y);
      const double pz = a.z + t * vz;
      const double dx = px - at.x;
      const double dy = py - at.y;
      const double dz = pz - at.z;
      const double d2 = dx * dx + dz * dz;
      if (d2 > max_r2) continue;
      const double d3_sq = d2 + dy * dy;
      const double s_at = road.s[size_t(si)] + t * std::sqrt(len2);
      auto& entry = best_per_road[ri];
      if (entry.road < 0 || d3_sq < entry.d3_sq) {
        entry = {ri, s_at, d3_sq};
      }
    }
    if (best_per_road.empty()) continue;

    std::vector<RoadCand> cands;
    cands.reserve(best_per_road.size());
    for (const auto& [_, rc] : best_per_road) cands.push_back(rc);
    std::sort(cands.begin(), cands.end(), [](const RoadCand& a, const RoadCand& b) { return a.d3_sq < b.d3_sq; });

    const size_t max_roads = std::min<size_t>(cands.size(), 12u);
    for (size_t ci = 0; ci < max_roads; ++ci) {
      const RoadCand& rc = cands[ci];
      const auto& road = all_roads[size_t(rc.road)];
      // Nearest first: 0, +4, -4, +8, -8 ... m along the road (no endpoint clamping duplicates).
      for (int k = 0; k <= 2 * int(kWalkReach / kStep); ++k) {
        const double ds = (k == 0) ? 0.0 : ((k % 2 ? 1.0 : -1.0) * double((k + 1) / 2) * kStep);
        const double s_cand = rc.s + ds;
        if (k > 0 && (s_cand < 0.0 || s_cand > road.length)) continue;
        const double s_clamped = std::clamp(s_cand, 0.0, road.length);
        std::array<double, 2> dir{};
        const traffic::P3 c = roads_->point_at(rc.road, s_clamped, nullptr, &dir);
        double y = 0.0;
        drive::Hit h{};
        if (!world::ground_height(ground, c.x, c.z, c.y + 2.0, y, &h)) continue;
        if (std::fabs(y - c.y) > 2.5 || h.normal.y < 0.85) continue;
        if (is_unsafe_reset_surface(collision_, h)) continue;
        const drive::Vec3 p{c.x, y, c.z};
        bool clear = true;
        for (int a = 0; a < 8 && clear; ++a) {
          const double t = a * 3.14159265358979323846 / 4.0;
          if (world::wall_between(ground, p, c.x + kClearance * std::sin(t), c.z + kClearance * std::cos(t)))
            clear = false;
        }
        if (!clear) continue;
        double hx = dir[0], hz = dir[1];
        if (!road.oneway && hx * fwd.x + hz * fwd.z < 0.0) hx = -hx, hz = -hz;
        vehicle.place({c.x, y + 0.05, c.z}, std::atan2(hx, hz));
        if (distance) {
          const double dx = c.x - at.x;
          const double dy = y - at.y;
          const double dz = c.z - at.z;
          *distance = std::sqrt(dx * dx + dy * dy + dz * dz);
        }
        return true;
      }
    }
  }
  return place_fallback();
}

}  // namespace carview
