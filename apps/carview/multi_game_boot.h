// Multi-game playable vertical slice runner (FH2 360 Anthem & FM3 360 Circuits).
// Invoked from carview::run_drive() whenever `--game fh2` or `--game fm3` is
// selected, keeping the existing FH1 drive pipeline untouched.
#pragma once

#include "drive_cli.h"

namespace carview {

int run_multi_game_drive(const DriveConfig& cfg);

}  // namespace carview
