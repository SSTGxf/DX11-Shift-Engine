#pragma once

#include <string>
#include <string_view>

namespace carview {

// Formats the isolated browser OPFS virtual mount path for a supported title:
//   opfs_root_for_title("fh1") -> "/shift-opfs/games/fh1/"
//   opfs_root_for_title("fh2") -> "/shift-opfs/games/fh2/"
//   opfs_root_for_title("fm3") -> "/shift-opfs/games/fm3/"
//   opfs_root_for_title("fm4") -> "/shift-opfs/games/fm4/"
// Portable across desktop, Android, and Emscripten builds.
std::string opfs_root_for_title(std::string_view game_id);

// Enters the interactive browser launcher/importer shell on the Emscripten engine pthread:
// mounts OPFS at /shift-opfs, probes WebGPU, detects/selects multi-game titles (FH1/FH2/FM3/FM4),
// routes per-title OPFS storage (/shift-opfs/games/<game_id>/), handles .iso / STFS / save import
// via BroadcastChannel, and boots carview::run_drive() on demand.
int run_web_shell();

}  // namespace carview
