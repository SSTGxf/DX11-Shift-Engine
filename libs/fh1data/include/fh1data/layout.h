// Parameterized Xbox 360 ForzaTech disc & archive layout descriptors (ARCH-06).
//
// Removes hardcoded `media/tracks/colorado` and `media/db/gamedb.slt` literals
// across FH1, FH2 (360), FM3 (360), and FM4 (360), handling casing differences
// (e.g., FM3 `Media/DB/` vs FH1/FH2 `media/db/`).
#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>

namespace fh1 {

enum class Forza360Title : uint8_t {
  kFh1 = 0,
  kFh2 = 1,
  kFm3 = 2,
  kFm4 = 3,
};

struct Forza360Layout {
  Forza360Title title = Forza360Title::kFh1;
  std::string game_id = "fh1";
  uint32_t title_id = 0x4D5309C9u;

  std::string media_dir = "media";
  std::string db_rel_path = "media/db/gamedb.slt";
  std::string car_parts_list_rel_path = "media/db/CarPartsList.xml";
  std::string tracks_dir = "media/tracks";
  std::string default_track = "colorado";
  std::string cars_dir = "media/cars";
  std::string wheels_dir = "media/wheels";
  std::string brakes_dir = "media/brakes";
  std::string livery_archive = "media/Livery.zip";
  std::string ui_archive = "media/UI.zip";
  std::string ui_dir = "media/ui";
  std::string fonts_archive = "media/ui/Fonts.zip";
  std::string textures_archive = "media/ui/Textures.zip";
  std::string stringtables_dir = "media/stringtables";
  std::string audio_dir = "media/audio";
  std::string shaders_dir = "media/shaders";
  std::string profile_schema_dir = "media/profileschema";
  std::string digital_gauges_dir;  // FM3 / FM4: "Media/DigitalGauges"
  std::string ai_tracks_dir;       // FM3 / FM4: "Media/AI/Tracks"
  std::string perf_pred_path;      // FM3 / FM4: "Media/AI/PerfPrediction/carperfpred.bin"

  // Expected format versions on this title (informational & validation hints).
  uint32_t expected_carbin_minor = 0x11u;
  uint32_t expected_fpvs_version = 0x32u;
  uint32_t expected_fev_version = 0x4000u;
  bool uses_tiled_fiz_collision = true;
  bool uses_dynamic_24h_sky = true;

  std::string track_dir(std::string_view track_name) const;
  std::string track_bin_zip(std::string_view track_name) const;
  std::string car_zip(std::string_view car_media_name) const;
};

Forza360Layout forza360_layout_fh1();
Forza360Layout forza360_layout_fh2();
Forza360Layout forza360_layout_fm3();
Forza360Layout forza360_layout_fm4();
Forza360Layout forza360_layout_for_id(std::string_view game_id);

// Case-insensitive path resolution under `root` (handles both disc root
// containing `media/` and direct `media/` roots cleanly on Linux/macOS/Windows).
std::filesystem::path resolve_layout_path(const std::filesystem::path& game_root, std::string_view rel_path);

}  // namespace fh1

// Multi-game format-family namespace aliases (ARCH-06).
namespace ft360 = fh1;
namespace forzatech360 = fh1;
