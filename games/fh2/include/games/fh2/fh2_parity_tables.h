// Runtime loader for Forza Horizon 2 single-player SQLite metadata tables,
// localized `.str` string tables, Southern Europe `.fev` audio banks, and
// car-challenge / gamemode XML attributes.
#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <vector>

#include "shift/vfs/vfs.h"

struct sqlite3;

namespace shift::games::fh2 {

struct Fh2KeyCarRecord {
  int64_t id = 0;
  int year = 0;
  int64_t make_id = 0;
  std::string display_name;
  std::string media_name;
  int class_id = 0;
  double curb_weight = 0.0;
  double performance_index = 0.0;
  double sim_peak_power = 0.0;
  double sim_peak_torque = 0.0;
  double sim_redline_ang_vel = 0.0;
  double game_torque_scale = 1.0;
  double game_drag_scale = 1.0;
  double offroad_power_scale = 1.0;
  double offroad_front_grip_scale = 1.0;
  double offroad_rear_grip_scale = 1.0;
};

struct Fh2TransmissionUpgradeRow {
  int64_t id = 0;
  int64_t drivetrain_id = 0;
  int level = 0;
  double gear_shift_time = 0.0;
  double final_drive_ratio = 0.0;
  int num_gears = 0;
  double ratios[9]{};
};

struct Fh2ParityTablesSummary {
  size_t db_tables_queried = 0;
  size_t db_rows_total = 0;
  size_t key_cars_loaded = 0;
  size_t transmission_upgrades_loaded = 0;
  size_t string_tables_indexed = 0;
  size_t audio_fev_banks_indexed = 0;
  std::string active_locale = "EN";
};

class Fh2ParityTables {
 public:
  bool load(const shift::vfs::VirtualFileSystem& vfs, sqlite3* db, std::string_view locale_code = "EN");

  const Fh2ParityTablesSummary& summary() const { return summary_; }
  const std::map<std::string, int64_t>& table_row_counts() const { return table_row_counts_; }
  const std::vector<Fh2KeyCarRecord>& cars() const { return cars_; }
  const Fh2TransmissionUpgradeRow* find_transmission_upgrade(int64_t upgrade_id) const;

  // Resolves localized FH2 voice-over / SatNav FMOD `.fev` virtual paths.
  static std::string resolve_localized_vo_fev(std::string_view family_prefix, std::string_view locale_code);
  static const std::vector<std::string>& single_player_string_tables();
  static const std::vector<std::string>& single_player_ambient_fev_banks();

 private:
  void query_key_tables(sqlite3* db);
  void query_key_core_tables(sqlite3* db);
  void query_car_and_upgrade_tables(sqlite3* db);
  void query_world_event_tables(sqlite3* db);
  void query_profile_and_reward_tables(sqlite3* db);
  void index_string_tables(const shift::vfs::VirtualFileSystem& vfs, std::string_view locale_code);
  void index_audio_banks(const shift::vfs::VirtualFileSystem& vfs, std::string_view locale_code);

  Fh2ParityTablesSummary summary_{};
  std::map<std::string, int64_t> table_row_counts_;
  std::vector<Fh2KeyCarRecord> cars_;
  std::map<int64_t, Fh2TransmissionUpgradeRow> trans_upgrades_;
  std::vector<std::string> indexed_str_tables_;
  std::vector<std::string> indexed_fev_banks_;
};

}  // namespace shift::games::fh2
