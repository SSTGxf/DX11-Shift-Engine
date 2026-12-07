// Runtime lookup for FH2 List_UpgradeDrivetrainTransmission rows from gamedb.slt.
#pragma once

#include <cstddef>
#include <cstdint>
#include <map>

struct sqlite3;

namespace shift::games::fh2 {

struct Fh2TransmissionUpgradeRow {
  int64_t id = 0;
  int64_t drivetrain_id = 0;
  int level = 0;
  double gear_shift_time = 0.0;
  double final_drive_ratio = 0.0;
  int num_gears = 0;
  double ratios[9]{};
};

class Fh2TransmissionUpgradeTable {
 public:
  bool load(sqlite3* db);
  const Fh2TransmissionUpgradeRow* find(int64_t upgrade_id) const;
  size_t size() const { return rows_.size(); }
  void clear() { rows_.clear(); }

 private:
  std::map<int64_t, Fh2TransmissionUpgradeRow> rows_;
};

}  // namespace shift::games::fh2
