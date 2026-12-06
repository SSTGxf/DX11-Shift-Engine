#include "fh1test_profile_export.h"

#include <cstdio>
#include <string>

#include "drive_app.h"
#include "drive_session.h"
#include "fh1test_runner.h"
#include "profile/drive_save.h"

namespace carview {

void export_fh1test_profile(DriveSession& session, const std::filesystem::path& out_dir) {
  auto& app = session.app;
  if (!app.save_path.empty()) {
    session.save_now("end");
    session.flush_async_saves();
  }

  drive::DriveSave snap = app.saved;
  snap.car = !app.pre_loaner_car.empty() ? app.pre_loaner_car : app.car;
  snap.credits = app.career.credits;
  snap.total_winnings = app.career.total_winnings;
  snap.wristband_points = app.career.wristband_points;
  snap.num_races = app.career.num_races;
  snap.num_victories = app.career.num_victories;
  snap.num_podiums = app.career.num_podiums;
  snap.top_speed = app.career.top_speed;
  snap.total_distance = app.progress.total_distance;
  snap.signs_found.assign(app.progress.signs_found.begin(), app.progress.signs_found.end());

  profile::ExportOptions opts;
  if (!app.import_dir.empty()) {
    opts.template_folder = app.import_dir;
  }

  std::string err;
  if (!profile::export_forza_profile(snap, app.career_garage, out_dir, &err, opts)) {
    std::fprintf(stderr, "carview: --export-profile-out binary export warning: %s\n", err.c_str());
  }

  write_fh1test_profile_json(out_dir, app.game_id, app.car, app.career.credits, app.career.num_races,
                             app.career.num_victories, app.career_garage.cars.size(), session.vehicle.position());
}

}  // namespace carview
