// FH2 Open-World Session Facade: integrates Catalog, Navigation/Drivatars, Road Trips,
// Multi-Stage Championships, Bucket Lists, Car Challenges, Perks/Wheelspins/Progression,
// Bonus Boards/Barn Finds/Speed Activities/Road Discovery, Car Meets, and Atomic Persistence.
#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <map>
#include <string>
#include <string_view>

#include "drive/motorsport_sim.h"
#include "drive/vehicle.h"
#include "games/fh2/fh2_catalog.h"
#include "games/fh2/fh2_challenges.h"
#include "games/fh2/fh2_collectibles.h"
#include "games/fh2/fh2_navigation.h"
#include "games/fh2/fh2_progression.h"
#include "games/fh2/fh2_road_trip.h"
#include "games/fh2/fh2_save.h"
#include "garage/garage.h"
#include "shift/vfs/vfs.h"

namespace shift::games::fh2 {

struct Fh2VehicleInput {
  std::array<double, 3> position{0.0, 0.0, 0.0};
  std::array<double, 3> velocity{0.0, 0.0, 0.0};
  double heading_rad = 0.0;
  double speed_mps = 0.0;
  int gear = 1;
  bool in_air = false;
  bool is_drifting = false;
  bool collided = false;
  bool off_road = false;
  int player_pi = 750;
  double skill_score_delta = 0.0;
  double drift_score_delta = 0.0;
  int near_miss_delta = 0;
};

struct Fh2HudSummary {
  int64_t credits = 0;
  int driver_xp = 0;
  int driver_level = 1;
  int wristband_tier = 0;
  std::string wristband_name;
  int skill_points = 0;
  int pending_wheelspins = 0;
  int perks_unlocked = 0;
  bool skill_song_active = false;

  std::string active_hub_name;
  bool road_trip_active = false;
  double road_trip_distance_m = 0.0;
  int hubs_visited = 0;
  int total_hubs = 6;
  int championships_completed = 0;
  bool finale_unlocked = false;
  bool finale_won = false;

  bool championship_active = false;
  std::string active_championship_name;
  int active_stage_index = 0;
  int total_stages = 0;

  bool bucket_list_active = false;
  std::string active_bucket_list_name;
  double bucket_list_time_remaining_s = 0.0;
  int bucket_lists_completed = 0;
  int bucket_lists_total = 30;

  int bonus_boards_smashed = 0;
  int bonus_boards_total = 150;
  int64_t fast_travel_cost_cr = 10000;
  bool fast_travel_anywhere = false;
  int barns_found = 0;
  int barns_collected = 0;
  int barns_total = 10;
  int roads_discovered = 0;
  int roads_total = 0;
  size_t speed_traps_completed = 0;
  size_t speed_zones_completed = 0;

  bool gps_active = false;
  double gps_distance_m = 0.0;
  std::string gps_destination;
  bool h2h_active = false;
  size_t active_traffic_count = 0;
  size_t active_drivatar_count = 0;

  bool in_car_meet = false;
  std::string car_meet_hub;
};

class Fh2OpenWorldSession {
 public:
  bool init(const shift::vfs::VirtualFileSystem& vfs, const std::filesystem::path& state_root,
            std::string* error = nullptr);

  void step(double dt, const drive::Vehicle& vehicle, bool skill_song_active = false);
  void step(double dt, const Fh2VehicleInput& input, bool skill_song_active = false);

  bool save(std::string* error = nullptr);
  Fh2SaveState export_save_state() const;
  Fh2HudSummary hud_summary() const;

  // Mode triggers
  bool start_road_trip(int hub_idx);
  bool start_bucket_list(int id);
  bool start_championship(int64_t id, const Fh2CarEligibilityInput& player_car = {}, std::string* error = nullptr);
  Fh2StagePayout complete_championship_stage(int player_place, const std::vector<int>& ai_places = {});
  Fh2ChampionshipOutcome finalize_championship();

  bool start_head_to_head(uint32_t car_id = 0);
  bool enter_car_meet(std::string_view hub_key);
  void leave_car_meet();
  bool fast_travel_to(const std::array<double, 3>& dest, bool is_hub = false, std::string* error = nullptr);

  // Subsystem accessors
  const Fh2Catalog& catalog() const { return catalog_; }
  Fh2NavigationSystem& navigation() { return navigation_; }
  const Fh2NavigationSystem& navigation() const { return navigation_; }
  Fh2RoadTripDirector& road_trip() { return road_trip_; }
  const Fh2RoadTripDirector& road_trip() const { return road_trip_; }
  Fh2ChampionshipSession& championship() { return championship_; }
  const Fh2ChampionshipSession& championship() const { return championship_; }
  Fh2BucketListSession& bucket_list() { return bucket_list_; }
  const Fh2BucketListSession& bucket_list() const { return bucket_list_; }
  Fh2CarChallengeRunner& car_challenges() { return car_challenges_; }
  const Fh2CarChallengeRunner& car_challenges() const { return car_challenges_; }
  Fh2ProgressionSystem& progression() { return progression_; }
  const Fh2ProgressionSystem& progression() const { return progression_; }
  Fh2CollectiblesSystem& collectibles() { return collectibles_; }
  const Fh2CollectiblesSystem& collectibles() const { return collectibles_; }
  Fh2CarMeetManager& car_meets() { return car_meets_; }
  const Fh2CarMeetManager& car_meets() const { return car_meets_; }
  garage::Garage& garage() { return garage_; }
  const garage::Garage& garage() const { return garage_; }
  std::map<int64_t, drive::MotorsportTuning>& car_tunes() { return car_tunes_; }
  const std::map<int64_t, drive::MotorsportTuning>& car_tunes() const { return car_tunes_; }

  bool initialized() const { return initialized_; }

 private:
  void apply_save_state(const Fh2SaveState& state);

  bool initialized_ = false;
  const shift::vfs::VirtualFileSystem* vfs_ = nullptr;
  std::filesystem::path state_root_;

  Fh2Catalog catalog_;
  Fh2NavigationSystem navigation_;
  Fh2RoadTripDirector road_trip_;
  Fh2ChampionshipSession championship_;
  Fh2BucketListSession bucket_list_;
  Fh2CarChallengeRunner car_challenges_;
  Fh2ProgressionSystem progression_;
  Fh2CollectiblesSystem collectibles_;
  Fh2CarMeetManager car_meets_;
  garage::Garage garage_;
  std::map<int64_t, drive::MotorsportTuning> car_tunes_;

  std::string active_car_media_ = "LAM_Huracan_14";
  std::array<double, 3> last_pos_{0.0, 2.0, 0.0};
  double last_heading_ = 0.0;
  bool has_last_pos_ = false;
  double session_time_s_ = 0.0;
  bool skill_song_active_ = false;
  int64_t active_skill_chain_pts_ = 0;
  double active_skill_chain_mult_ = 1.0;
  double skill_chain_idle_s_ = 0.0;
  size_t last_traffic_count_ = 0;
  size_t last_drivatar_count_ = 0;
};

}  // namespace shift::games::fh2
