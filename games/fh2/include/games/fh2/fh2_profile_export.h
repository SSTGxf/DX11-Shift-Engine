// Retail FH2 ForzaProfile.body + PlayerDatabase.sqlite round-trip importer and
// binary exporter for SPVA Pillar 3 Gameplay parity.
#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include "games/fh2/fh2_save.h"
#include "profile/profile.h"

namespace shift::games::fh2 {

struct Fh2RoadTripVisitRow {
  int64_t location_id = 0;
  int64_t visit_count = 0;
};

struct Fh2RoadTripEventRow {
  int64_t event_id = 0;
  int64_t car_bucket = 0;
  int64_t place = 0;
  int64_t rivals_beaten = 0;
  int64_t sponsor_complete = 0;
  int64_t reward_awarded = 0;
};

struct Fh2ActiveCarUpgrades {
  bool valid = false;
  int64_t garage_id = 0;
  int64_t car_id = 0;
  double performance_index = 0.0;
  int class_id = 0;
  int display_pi = 0;
  double curb_weight_kg = 0.0;
  double sim_peak_power_hp = 0.0;
  double sim_peak_torque_nm = 0.0;
  double sim_redline_rpm = 0.0;
  int tire_compound_level = 0;
  int transmission_level = 0;
  int clutch_level = 0;
  int intake_level = 0;
  int exhaust_level = 0;
  int camshaft_level = 0;
  int aspiration_type_id = 1;
  int64_t transmission_part_id = 0;
  int64_t tire_compound_part_id = 0;
};

struct Fh2RetailProfileMirror {
  Fh2SaveState save{};
  Fh2ActiveCarUpgrades active_car_upgrades{};
  int64_t total_winnings = 0;
  int64_t num_races = 0;
  int64_t num_podiums = 0;
  double top_speed_mps = 0.0;
  double current_car_distance_m = 0.0;
  int64_t time_driven_s = 0;
  int64_t current_car_time_driven_s = 0;
  int64_t career_car_garage_id = 0;
  int64_t last_used_garage_id = 0;
  int64_t fast_travel_discount = 0;
  int64_t upgrade_discount = 0;
  int64_t championships_completed = 0;
  int64_t championship_trophies_won = 0;
  int64_t current_road_trip_order = 0;
  int64_t current_road_trip_state = 0;
  int64_t last_discovered_location_id = 0;
  int display_driver_level = 1;
  int display_wristband_tier = 0;
  int overall_completion_pct = 0;
  std::string player_name;
  std::vector<int64_t> unlocked_perks;
  std::vector<Fh2RoadTripVisitRow> destination_visits;
  std::vector<int64_t> destination_event_set_unlocks;
  std::vector<Fh2RoadTripEventRow> road_trip_events;
  bool has_raw_body = false;
  profile::Body raw_body{};
  std::filesystem::path source_dir;
};

// Imports decrypted retail FH2 ForzaProfile.body + PlayerDatabase.sqlite into
// `out` without writing to `export_dir`.
bool import_fh2_retail_profile(const std::filesystem::path& export_dir, Fh2RetailProfileMirror& out,
                               std::string* error = nullptr);

// Exports retail-compatible binary ForzaProfile.body + PlayerDatabase.sqlite +
// profile_export.json to `out_dir`, preserving template schema/fields when
// `template_dir` (or `mirror.source_dir`) is present.
bool export_fh2_retail_profile(const Fh2RetailProfileMirror& mirror, const std::filesystem::path& out_dir,
                               const std::filesystem::path& template_dir = {}, std::string* error = nullptr);

}  // namespace shift::games::fh2
