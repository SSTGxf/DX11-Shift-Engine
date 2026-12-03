// carview's reset (R, Start, and the headless driver's "stuck"): the car
// back on a road's centre line with room around it. Ours.
//
// The nav map's roads (SPEC-TRAFFIC; the same game frame as the drive) give
// the centre line. Candidates step along the nearest road from the point
// nearest the car, out to 60 m either way; the first whose ground lies
// within 2 m of the road's height, faces up, and has no wall within the
// car's clearance (a horizontal ray 0.7 m up, world::wall_between, towards
// eight points 3 m around it) wins. The car faces along the road, the way
// nearest its heading. A box centred past a thin wall is pushed out
// through it (the body contacts probe from the box centre), so a place
// with a wall inside the box is never taken.
#pragma once
#include <filesystem>
#include <memory>
#include <string>

#include "drive/vehicle.h"
#include "world/stream.h"

namespace world {
class Collision;
}

namespace traffic {
class Roads;
}

namespace carview {

class SafeReset {
 public:
  SafeReset();
  ~SafeReset();
  // Reads the active world's `.nav` (`colorado.nav` or `ColoradoDirt.nav` under
  // `world_dir`, falling back to `game_root/media/tracks/colorado/colorado.nav`).
  bool open(const std::filesystem::path& game_root, std::string* error,
            const std::filesystem::path& world_dir = {}, const world::Collision* collision = nullptr);
  // Registers a safe fallback spawn (e.g. host.start) used on void drops or when
  // no valid road candidate exists within the widened search radius.
  void set_fallback_spawn(const drive::Vec3& pos, double heading);
  // Places the car on the nearest clear road (progressive 60 -> 250 -> 600 m 3D
  // search, skipping none/water/HandOfGod surfaces, falling back to host.start
  // on void drops). `distance`: 3D distance from the car to the spot (m).
  bool place(const world::Streamer& streamer, drive::Vehicle& vehicle, double* distance = nullptr) const;

 private:
  std::unique_ptr<traffic::Roads> roads_;
  const world::Collision* collision_ = nullptr;
  drive::Vec3 fallback_pos_{};
  double fallback_heading_ = 0.0;
  bool has_fallback_ = false;
};

}  // namespace carview
