// Thin entry point for `carview --drive`.
// CLI parsing lives in drive_cli.{h,cpp}; standalone `--bake` showroom mode
// lives in showroom_mode.cpp; app/world/session lifecycles live in
// drive_app.{h,cpp}, drive_world_host.{h,cpp}, and drive_session.{h,cpp}.
#include <cstdio>
#include <exception>

#include "drive_app.h"
#include "drive_cli.h"
#include "drive_world_host.h"
#include "multi_game_boot.h"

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
    if (mod->descriptor().id != "fh1") {
      return run_multi_game_drive(app, *mod);
    }
    if (!app.menu_png.empty()) return run_headless_menu_dumps(app, app.font_cache);
    if (!app.init(exit_code)) return exit_code;

    for (app.again = true; app.again;) {
      app.again = false;
      if (app.skill_tracker) app.skill_tracker->reset_session_clock();
      if (app.speed_tracker) app.speed_tracker->reset_session_clock();
      {
        DriveWorldHost host(app);
        host.run();
      }
      if (app.handle_rally_world_switch()) app.again = true;
    }

    app.shutdown();
    return app.status;
  } catch (const std::exception& ex) {
    std::fprintf(stderr, "carview: uncaught exception: %s\n", ex.what());
    std::fflush(stderr);
    return 1;
  }
}

}  // namespace carview
