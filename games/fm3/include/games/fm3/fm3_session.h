// Unified Forza Motorsport 3 Motorsport Session Facade for multi_game_boot.cpp.
// Coordinates Season Play, Event List, Progression, All 7 Race Modes, PI/MLP/Tuning,
// Upgrade Shop, and Career Save Persistence.
#pragma once

#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <vector>

#include "drive/motorsport_sim.h"
#include "drive/vehicle.h"
#include "games/fm3/fm3_calendar.h"
#include "games/fm3/fm3_progression.h"
#include "games/fm3/fm3_race_modes.h"
#include "games/fm3/fm3_save.h"
#include "games/fm3/fm3_tuning_pi.h"
#include "garage/pi_calc.h"
#include "race/racing_line_provider.h"
#include "shift/vfs/vfs.h"

namespace shift::games::fm3 {

class Fm3MotorsportSession {
 public:
  // Loads FM3 calendar.cal, gamedb.slt (+ Disc 2 merge overlays), carperfpred.bin,
  // PI.xml from VFS (with clean synthetic fallbacks when absent) and restores any
  // existing career save from `state_root`.
  bool init(const shift::vfs::VirtualFileSystem& vfs, const std::filesystem::path& state_root,
            std::string* err = nullptr);

  // Starts any of the 7 FM3 single-player race modes on `line_provider`.
  bool start_mode(Fm3RaceMode mode, const race::IRacingLineProvider& line_provider, Fm3RaceConfig config = {});

  // Steps the active race mode, 360 Hz consumables, pit stops, and ghost playback.
  Fm3RaceStepOutput step(double dt_seconds, std::span<drive::Vehicle* const> vehicles,
                         std::span<drive::ConsumablesState> consumables = {});

  // Finalizes the current race: updates Event List medals, Championship Cup standings,
  // Driver/Car Level XP, Manufacturer Affinity, credits, and best-lap ghost cache.
  Fm3RaceAwardResult complete_current_race(int64_t event_id, int64_t car_id, int64_t make_id);

  // Synchronizes live subsystem state into Fm3CareerSave and atomically persists it.
  bool save(std::string* err = nullptr);

  // Concise formatted HUD status strip for multi_game_boot.cpp.
  std::string hud_summary() const;

  bool initialized() const { return initialized_; }
  const std::filesystem::path& state_root() const { return state_root_; }

  const Fm3Calendar& calendar() const { return calendar_; }
  const Fm3CareerCatalog& catalog() const { return catalog_; }
  const Fm3SeasonPlayDirector& season() const { return season_; }
  Fm3SeasonPlayDirector& mutable_season() { return season_; }
  const Fm3EventList& event_list() const { return event_list_; }
  Fm3EventList& mutable_event_list() { return event_list_; }
  const Fm3ProgressionSystem& progression() const { return progression_; }
  Fm3ProgressionSystem& mutable_progression() { return progression_; }
  const Fm3MotorsportRaceSession& race() const { return race_; }
  Fm3MotorsportRaceSession& mutable_race() { return race_; }
  const Fm3CarPerfPredModel& perf_model() const { return perf_model_; }
  const garage::PiConfig& pi_config() const { return pi_config_; }
  const Fm3UpgradeShop& upgrade_shop() const { return upgrade_shop_; }
  const Fm3TuningStore& tuning_store() const { return tuning_store_; }
  const Fm3CareerSave& career_save() const { return career_save_; }
  Fm3CareerSave& mutable_career_save() { return career_save_; }
  const drive::MotorsportTuning& active_tuning() const { return active_tuning_; }
  void set_active_tuning(const drive::MotorsportTuning& t) { active_tuning_ = t; }

 private:
  bool initialized_ = false;
  std::filesystem::path state_root_;

  Fm3Calendar calendar_{};
  Fm3CareerCatalog catalog_{};
  Fm3SeasonPlayDirector season_{};
  Fm3EventList event_list_{};
  Fm3ProgressionSystem progression_{};
  Fm3MotorsportRaceSession race_{};
  Fm3CarPerfPredModel perf_model_{};
  garage::PiConfig pi_config_{};
  Fm3UpgradeShop upgrade_shop_{};
  Fm3TuningStore tuning_store_{};
  Fm3CareerSave career_save_{};
  drive::MotorsportTuning active_tuning_{};
  Fm3RaceStepOutput last_step_{};
};

}  // namespace shift::games::fm3
