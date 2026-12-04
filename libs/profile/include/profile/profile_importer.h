// Title-agnostic legacy profile importer plugin seam (ARCH-38).
// Enables read-only import plugins for Pinyon Shift (FH1), Lavender Shift (FH2),
// Cobalt Shift / FM3-ReGPU (FM3), FM4, and Xenia plaintext save exports.
#pragma once

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

#include "drive/save.h"
#include "garage/garage.h"

namespace profile {

struct ProfileImportResult {
  bool ok = false;
  std::string source_game_id;
  std::string target_game_id;
  drive::DriveSave save;
  garage::Garage garage;
  std::vector<std::string> notes;
  std::string error;
};

class IProfileImporter {
 public:
  virtual ~IProfileImporter() = default;

  virtual std::string_view importer_id() const = 0;
  virtual std::string_view source_game_id() const = 0;
  virtual bool can_import(const std::filesystem::path& export_dir) const = 0;
  virtual ProfileImportResult import_read_only(const std::filesystem::path& export_dir) const = 0;
};

}  // namespace profile
