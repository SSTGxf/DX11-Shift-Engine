// Surface physics table & XML loader for FM3 (`Media/Physics/surfaceTypes.xml`)
// and FH2 off-road terrain materials (FM3-14).
// Maps ground material IDs / surface names to tyre grip, rolling resistance,
// aero drag, rumble feedback, and dust/smoke particle weights, and adapts them
// cleanly onto `drive::Vehicle::DamageMods` for the 360 Hz vehicle step.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "drive/vehicle.h"

namespace drive {

using DamageMods = Vehicle::DamageMods;

enum class SurfaceCategory : uint8_t {
  kAsphalt = 0,
  kRumbleCurb,
  kConcrete,
  kGrass,
  kGravelTrap,
  kDirt,
  kSand,
  kCobble,
  kVineyard,
  kWall,
  kWater,
};

const char* surface_category_name(SurfaceCategory category);

struct SurfacePhysicsEntry {
  uint32_t id = 0;
  std::string name;
  SurfaceCategory category = SurfaceCategory::kAsphalt;
  double grip_mult = 1.0;
  double rolling_resistance = 0.015;
  double aero_drag_mult = 1.0;
  double rumble_amp = 0.0;
  double rumble_hz = 0.0;
  float dust_weight = 0.0f;
  float smoke_weight = 1.0f;
};

class SurfacePhysicsTable {
 public:
  static SurfacePhysicsTable make_fm3_defaults();
  static SurfacePhysicsTable make_fh2_offroad_defaults();

  const SurfacePhysicsEntry& lookup(uint32_t surface_id) const;
  const SurfacePhysicsEntry& lookup_by_name(std::string_view name) const;
  SurfacePhysicsEntry classify_from_ground_material(uint8_t ground_surface_id,
                                                    bool is_fh2_offroad = false) const;

  size_t size() const { return entries_.size(); }
  bool empty() const { return entries_.empty(); }
  const std::vector<SurfacePhysicsEntry>& entries() const { return entries_; }

  void clear() { entries_.clear(); }
  void add_entry(SurfacePhysicsEntry entry);

 private:
  std::vector<SurfacePhysicsEntry> entries_;
};

// Parses Forza `surfaceTypes.xml` (both FM3 `<SurfaceTypes>` direct-child layout
// and FH1/FH2/FM4 `<SurfaceTypesList>` + `<SurfaceTypes>` layout).
bool parse_surface_types_xml(std::string_view xml_text, SurfacePhysicsTable& out,
                             std::string* error = nullptr);

// Scales tyre grip and adds rolling-resistance drag onto `base` so 360 Hz
// vehicle physics immediately reflects gravel traps, grass, rumble curbs, dirt,
// cobble, and vineyards without perturbing baseline asphalt behavior.
DamageMods surface_to_vehicle_mods(const SurfacePhysicsEntry& s, const DamageMods& base = {});

}  // namespace drive
