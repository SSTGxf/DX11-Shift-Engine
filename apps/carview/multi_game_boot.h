// Multi-game playable vertical slice runner (FH2 360 Anthem, FM3 360 Circuits,
// and non-Forza third-party cartridges such as demo_arcade).
// Invoked polymorphically from carview::run_drive() for any non-FH1 IGameModule,
// keeping the existing FH1 drive pipeline untouched.
#pragma once

#include "drive_cli.h"
#include "shift/game_module.h"

namespace carview {

int run_multi_game_drive(const DriveConfig& cfg, const shift::IGameModule& game_module);

}  // namespace carview
