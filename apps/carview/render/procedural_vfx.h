// Procedural fallback VFX particle library definitions (smoke, dust, sparks, backfire, off-road roost).
#pragma once

#include "world/vfx.h"

namespace carview {

// Registers procedural fallback particle effect definitions into `lib` for any effect
// names not already supplied by game assets.
void populate_procedural_vfx_library(world::ParticleLibrary& lib);

}  // namespace carview
