#include "titles/fh1/fh1_director.h"

#include "drive_app.h"
#include "drive_world_host.h"
#include "ui.h"

namespace carview {

TitleSessionCaps Fh1SessionDirector::caps() const {
  TitleSessionCaps c{};
  c.badge = "FH1";
  c.hud_accent_rgba = ui::rgba(246, 152, 24, 255);
  c.default_showroom_room = "Colorado";
  c.allow_open_world_hubs = true;
  c.load_world_smashables = true;
  c.load_world_tod = true;
  return c;
}

bool Fh1SessionDirector::try_run_standalone(DriveApp& app, const shift::IGameModule& /*mod*/, int& out_exit_code) {
  if (!app.menu_png.empty()) {
    out_exit_code = run_headless_menu_dumps(app, app.font_cache);
    return true;
  }
  if (!app.init(out_exit_code)) {
    return true;
  }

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
  out_exit_code = app.status;
  return true;
}

bool Fh1SessionDirector::mount_and_open_catalog(GameSession& /*s*/, int& out_exit_code) {
  out_exit_code = 2;
  return false;
}

bool Fh1SessionDirector::open_world_backend(GameSession& /*s*/, int& out_exit_code) {
  out_exit_code = 2;
  return false;
}

}  // namespace carview
