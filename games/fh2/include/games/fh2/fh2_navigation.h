// FH2-19: Anthem road network navigation, right-hand European traffic population,
// turn-by-turn GPS routing, and offline roaming Drivatars + Head-to-Head challenges.
#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "freeroam/festival_ai.h"
#include "shift/vfs/vfs.h"
#include "traffic/config.h"
#include "traffic/gps.h"
#include "traffic/nav.h"
#include "traffic/population.h"
#include "traffic/roads.h"

namespace shift::games::fh2 {

struct Fh2NavigationStepResult {
  traffic::GpsPromptEvent gps_prompt{};
  bool h2h_finished = false;
  freeroam::HeadToHeadResult h2h_result{};
  size_t active_traffic_cars = 0;
  size_t active_drivatars = 0;
};

class Fh2NavigationSystem {
 public:
  // Southern Europe (France & Italy) right-hand traffic lane offset (positive right of travel).
  static constexpr double kEuropeanRightLaneOffsetM = 2.2;

  Fh2NavigationSystem() = default;
  Fh2NavigationSystem(const Fh2NavigationSystem&) = delete;
  Fh2NavigationSystem& operator=(const Fh2NavigationSystem&) = delete;

  // Loads media/tracks/anthem/anthem.nav and media/gametunablesettings.zip
  // (AIOpenWorld.xml + GlobalRegistry.xml) from VFS and initializes all road/AI/GPS subsystems.
  bool load_from_vfs(const shift::vfs::VirtualFileSystem& vfs, uint64_t seed = 2014, std::string* error = nullptr);

  // Initializes directly from an already-parsed NavMap (used by synthetic CI tests or fallback).
  bool init_from_nav(traffic::NavMap nav, traffic::TrafficConfig cfg = {}, uint64_t seed = 2014);

  bool ready() const { return ready_; }
  bool loaded_tunables_from_vfs() const { return loaded_tunables_; }
  double lane_offset_m() const { return kEuropeanRightLaneOffsetM; }

  const traffic::NavMap& nav() const { return nav_; }
  const traffic::Roads& roads() const { return roads_; }
  const traffic::TrafficConfig& traffic_config() const { return config_; }
  traffic::Population* traffic_population() { return population_.get(); }
  const traffic::Population* traffic_population() const { return population_.get(); }
  const traffic::GpsSolver& gps_solver() const { return gps_solver_; }
  traffic::GpsNavigator& gps_navigator() { return gps_nav_; }
  const traffic::GpsNavigator& gps_navigator() const { return gps_nav_; }
  freeroam::FestivalManager* drivatars() { return drivatars_.get(); }
  const freeroam::FestivalManager* drivatars() const { return drivatars_.get(); }

  void set_hour(double hour);

  traffic::GpsPromptEvent set_gps_destination(double dest_x, double dest_z, traffic::GpsDestKind kind,
                                              const std::string& label, double car_x, double car_z);
  void clear_gps();

  uint32_t spawn_drivatar_ahead(const traffic::P3& player_pos, double player_heading, double distance_m = 20.0);
  bool start_head_to_head(const traffic::P3& player_pos, double player_heading, double time_s, uint32_t car_id = 0);
  void cancel_head_to_head();

  Fh2NavigationStepResult step(double dt, double time_s, const traffic::P3& player_pos, const traffic::P3& player_vel,
                               double player_heading, double player_speed, int player_pi = 550);

 private:
  void ensure_default_config();
  std::vector<freeroam::FestivalRacerSpec> make_european_drivatar_roster() const;

  bool ready_ = false;
  bool loaded_tunables_ = false;
  traffic::NavMap nav_;
  traffic::Roads roads_;
  traffic::TrafficConfig config_;
  traffic::GpsSolver gps_solver_;
  traffic::GpsNavigator gps_nav_;
  std::unique_ptr<traffic::Population> population_;
  std::unique_ptr<freeroam::FestivalManager> drivatars_;
};

}  // namespace shift::games::fh2
