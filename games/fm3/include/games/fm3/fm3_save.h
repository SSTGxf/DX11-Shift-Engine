// Forza Motorsport 3 Native Career Save Persistence (`fm3_career.txt`, `garage.txt`,
// `tunes/*.tune`, `ghosts/*.ghost`) and Read-Only Cobalt Shift / FM3-ReGPU / Xenia
// Plaintext Profile Importer (`Fm3ProfileImporter`) (FM3-32).
#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

#include "games/fm3/fm3_calendar.h"
#include "games/fm3/fm3_progression.h"
#include "games/fm3/fm3_race_modes.h"
#include "games/fm3/fm3_tuning_pi.h"
#include "garage/garage.h"
#include "profile/profile.h"
#include "profile/profile_importer.h"
#include "profile/profiles.h"

namespace shift::games::fm3 {

struct Fm3BestLapRecord {
  std::string track_id;
  int64_t car_id = 0;
  double lap_time_s = 0.0;
  bool clean = true;
  std::string ghost_file;  // relative under ghosts/ (e.g. "lagunaseca_ribbon_00.ghost")
};

struct Fm3CareerStats {
  int64_t num_races = 0;
  int64_t num_victories = 0;
  int64_t num_podiums = 0;
  double total_distance_m = 0.0;
  double top_speed_ms = 0.0;
};

struct Fm3CareerSave {
  static constexpr int kVersion = 1;

  // Season Play state (Year 1..6, calendar week/day, active Championship Cup).
  Fm3SeasonState season{};

  // Progression: Driver Level/XP, InitialCarId, Car Levels/XP, Manufacturer Affinity, credits.
  int64_t credits = 0;
  int64_t total_winnings = 0;
  int64_t driver_xp = 0;
  int driver_level = 1;
  int last_rewarded_level = 1;
  int64_t initial_car_id = 0;
  std::vector<int64_t> awarded_prize_cars;
  std::vector<Fm3CarProgress> car_progress;
  std::vector<Fm3ManufacturerAffinity> manufacturer_affinity;

  // Event List medals & best places.
  std::vector<Fm3EventProgress> event_results;
  std::vector<std::pair<int64_t, int>> race_results;  // (race_id, best_place)

  // Career counters & Difficulty/Assists.
  Fm3CareerStats stats{};
  Fm3DifficultyConfig difficulty{};

  // Owned garage, named tunes, best laps & ghosts.
  garage::Garage garage{};
  std::vector<Fm3NamedTune> saved_tunes;
  std::vector<Fm3BestLapRecord> best_laps;
  std::vector<Fm3GhostLap> ghosts;

  // Helpers to sync to/from live subsystems.
  void capture_from(const Fm3SeasonPlayDirector& season_dir, const Fm3EventList& event_list,
                    const Fm3ProgressionSystem& prog);
  void apply_to(Fm3SeasonPlayDirector& season_dir, Fm3EventList& event_list, Fm3ProgressionSystem& prog) const;
};

std::string fm3_career_to_text(const Fm3CareerSave& save);
bool fm3_career_from_text(std::string_view text, Fm3CareerSave& out, std::string* err = nullptr);

// Resolves FM3 save directory via profile::profiles::resolve_title_save_paths(state_root, "fm3").
std::filesystem::path fm3_save_directory(const std::filesystem::path& state_root);

// Atomically persists fm3_career.txt, garage.txt, tunes/*.tune, and ghosts/*.ghost.
bool save_fm3_career(const std::filesystem::path& state_root, const Fm3CareerSave& save, std::string* err = nullptr);

// Loads fm3_career.txt, garage.txt, tunes/*.tune, and ghosts/*.ghost.
// Returns false with empty `err` if no career save exists yet.
bool load_fm3_career(const std::filesystem::path& state_root, Fm3CareerSave& out, std::string* err = nullptr);

// Read-only importer for Cobalt Shift / FM3-ReGPU / Xenia plaintext exports
// (`ForzaProfile.body` + `PlayerDatabase.sqlite`).
class Fm3ProfileImporter final : public profile::IProfileImporter {
 public:
  std::string_view importer_id() const override { return "fm3_plaintext"; }
  std::string_view source_game_id() const override { return "fm3"; }
  bool can_import(const std::filesystem::path& export_dir) const override;
  profile::ProfileImportResult import_read_only(const std::filesystem::path& export_dir) const override;

  // Imports into both an Fm3CareerSave and (optionally) a generic ProfileImportResult without
  // writing to or modifying `export_dir`.
  bool import_fm3_career(const std::filesystem::path& export_dir, Fm3CareerSave& out_career,
                         profile::ProfileImportResult* out_generic = nullptr, std::string* err = nullptr) const;
};

}  // namespace shift::games::fm3
