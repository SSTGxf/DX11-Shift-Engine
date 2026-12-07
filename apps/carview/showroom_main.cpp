// Unified entry point for `carview --drive` across all Shift Engine titles.
// CLI parsing lives in drive_cli.{h,cpp}; standalone `--bake` showroom mode lives in
// showroom_mode.cpp; all titles dispatch through one run_game_session(app, *mod) host.
#include <cstdio>
#include <exception>

#include "drive_app.h"
#include "drive_cli.h"
#include "runtime/game_session.h"

namespace carview {

int run_drive(int argc, char** argv) {
  try {
    DriveApp app;
    int exit_code = 0;
    if (!app.parse(argc, argv, exit_code)) return exit_code;
    if (app.headless) std::setvbuf(stdout, nullptr, _IONBF, 0);
    const shift::IGameModule* mod = app.active_game;
    if (!mod) {
      std::fprintf(stderr, "carview: no active game module resolved for '%s'\n", app.game_id.c_str());
      return 2;
    }
    return run_game_session(app, *mod);
  } catch (const std::exception& ex) {
    std::fprintf(stderr, "carview: uncaught exception: %s\n", ex.what());
    std::fflush(stderr);
    return 1;
  }
}

}  // namespace carview
