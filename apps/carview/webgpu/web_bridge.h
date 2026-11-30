#pragma once

namespace carview {

// Enters the interactive browser launcher/importer shell on the Emscripten engine pthread:
// mounts OPFS at /opfs, probes WebGPU, handles .iso / STFS / save import via BroadcastChannel,
// and boots carview::run_drive() on demand.
int run_web_shell();

}  // namespace carview
