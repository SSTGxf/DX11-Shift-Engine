// Multi-title Xbox 360 disc, ISO, and Disc 2 Content Install fingerprinting (ARCH-07, ARCH-41).
#pragma once

#include <atomic>
#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "setup/stfs.h"
#include "setup/stream_reader.h"

namespace setup {

enum class DetectedTitle : uint8_t {
  kUnknown = 0,
  kFh1 = 1,
  kFh2 = 2,
  kFh2FastFurious = 3,
  kFm3Disc1 = 4,
  kFm3Disc2 = 5,
  kFm4Disc1 = 6,
  kFm4Disc2 = 7,
};

struct Xex2ExecutionId {
  uint32_t media_id = 0;
  uint32_t version = 0;
  uint32_t base_version = 0;
  uint32_t title_id = 0;
  uint8_t platform = 0;
  uint8_t executable_table = 0;
  uint8_t disc_number = 0;
  uint8_t disc_count = 0;
};

struct TitleFingerprint {
  bool valid = false;
  DetectedTitle title = DetectedTitle::kUnknown;
  std::string game_id;        // "fh1", "fh2", "fm3", "fm4", or ""
  std::string display_name;
  std::string format_label;   // "Folder", "XISO", "XGD3", "XGD2", "XGD1"
  uint32_t title_id = 0;
  uint32_t media_id = 0;
  uint8_t disc_number = 1;
  uint8_t disc_count = 1;
  bool is_content_install_disc = false;
  bool has_gamedb = false;
  bool has_digital_gauges = false;
  size_t car_zip_count = 0;
  size_t track_count = 0;
  size_t stfs_package_count = 0;
  std::string summary;
};

struct Disc2InstallReport {
  bool ok = false;
  size_t packages_found = 0;
  size_t packages_installed = 0;
  std::vector<stfs::InstallReport> reports;
  std::string error;
};

// Clean-room metadata parser for the XEX2 Execution ID optional header (0x00040006).
bool parse_xex2_execution_id(std::span<const uint8_t> xex_bytes, Xex2ExecutionId& out);

// Fingerprints an extracted disc folder (disc root or media/ subdir).
TitleFingerprint fingerprint_directory(const std::filesystem::path& game_root);

// Fingerprints an Xbox 360 .iso image directly without extracting.
// Optional `hint_name` (e.g. browser/SAF filename) is used only as a fallback when
// neither XEX2 Execution ID nor track layout signatures identify the title.
TitleFingerprint fingerprint_iso(const StreamReader& reader, std::string_view hint_name = {});
TitleFingerprint fingerprint_iso_path(const std::filesystem::path& iso_path);
TitleFingerprint fingerprint_iso_fd(int fd, bool take_ownership, std::string_view hint_name = {});

// Clean-room multi-game title helpers (FH1, FH2, FM3, FM4).
std::string normalize_game_id(std::string_view raw);
bool is_supported_game_id(std::string_view game_id);
std::string game_id_from_title_id(uint32_t title_id);
uint32_t title_id_for_game_id(std::string_view game_id);
const char* title_display_name(std::string_view game_id);
const char* title_default_world(std::string_view game_id);

// Probes a file/folder path or filename for public Title IDs (`4D5309C9`, `4D530AA4`,
// `4D53084D`, `4D530910`), known track directories (`media/tracks/colorado`, `anthem`,
// `lagunaseca`, `autovista`), or title name tokens. Returns canonical slug or "".
std::string detect_title_from_path_hint(const std::filesystem::path& path);

// Serializes a TitleFingerprint to a compact JSON object for JNI / WebGPU bridges.
std::string title_fingerprint_to_json(const TitleFingerprint& fp);

// Installs all STFS packages under an extracted Disc 2 Content Install Disc folder.
Disc2InstallReport install_disc2_directory(const std::filesystem::path& disc2_root,
                                           const stfs::InstallTargets& targets,
                                           const stfs::ProgressCallback& progress = {},
                                           const std::atomic<bool>* cancel = nullptr);

const char* to_string(DetectedTitle t);

}  // namespace setup
