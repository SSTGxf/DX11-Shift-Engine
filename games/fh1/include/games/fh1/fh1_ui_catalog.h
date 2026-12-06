// Forza Horizon 1 single-player UI4 scene catalog mapped by respack.xml package.
#pragma once

#include <span>
#include <string_view>
#include <vector>

namespace shift::games::fh1 {

struct Fh1UiSceneEntry {
  std::string_view scene_name;
  std::string_view respack_package;
  std::string_view role;
  bool has_bgf = true;
};

// Returns the complete table of single-player FH1 UI4 scenes (base disc + TU4).
std::span<const Fh1UiSceneEntry> fh1_sp_ui4_scene_catalog();

// Looks up a scene entry by case-insensitive stem name (e.g. "H_BARN_FIND_HUD").
const Fh1UiSceneEntry* find_fh1_sp_ui4_scene(std::string_view scene_name);

// Returns all cataloged scenes belonging to a respack.xml package (case-insensitive).
std::vector<Fh1UiSceneEntry> fh1_sp_ui4_scenes_in_package(std::string_view respack_package);

}  // namespace shift::games::fh1
