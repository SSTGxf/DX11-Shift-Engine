// VFS-backed ForzaTech .carbin + .xds -> cars::bake::Bake builder and procedural car fallback
// for loading any title's cars directly into the unified Showroom renderer.
#pragma once

#include <array>
#include <string>
#include <string_view>

#include "cars/bake_format.h"
#include "render/scene_types.h"
#include "shift/catalog/racing_catalog.h"
#include "shift/vfs/vfs.h"

namespace carview {

struct VfsCarBakeBundle {
  cars::bake::Bake car;
  cars::bake::Bake wheel;
  cars::bake::Bake tyre;
  cars::bake::Bake tyre_textures;
  cars::bake::Bake shared;
  LoadedCarStats stats;
  float body_lift_y = 0.0f;
  std::array<float, 3> half_extents{0.95f, 0.68f, 2.25f};
};

// Loads a ForzaTech car (.zip or loose directory under media/cars/) plus wheel, tyre,
// and Shared.zip textures directly from `vfs` into a Showroom-ready Bake bundle.
bool build_car_bake_from_vfs(const shift::vfs::VirtualFileSystem& vfs, const shift::catalog::IRacingCatalog& catalog,
                             std::string_view requested_car, std::string_view default_car, bool prefer_slod,
                             VfsCarBakeBundle& out, std::string& error);

// Builds a procedural GT race-car Bake bundle (body + 4 wheels + 4 brake rotors)
// for non-ForzaTech cartridges (e.g. demo_arcade) with zero external car archives.
bool build_procedural_car_bake(std::string_view media_name, const std::array<float, 3>& paint_rgb,
                               VfsCarBakeBundle& out, std::string& error);

}  // namespace carview
