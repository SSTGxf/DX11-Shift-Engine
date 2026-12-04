// Core racing-game module contracts (ARCH-01, ARCH-02).
//
// Shift Engine is strictly scoped to racing games. IGameModule is a coarse-
// grained cartridge boundary queried at boot, content mount, mode switch, and
// save resolution — never on per-substep physics or per-draw render hot loops.
// Compiled with RTTI disabled (/GR- on MSVC, -fno-rtti on Android).
#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace shift {

enum class FormatFamilyKind : uint8_t {
  kForzaTech360 = 0,
  kForzaTechXb1 = 1,
  kThirdParty = 2,
};

enum class WorldMode : uint8_t {
  kOpenWorld = 0,
  kCircuit = 1,
  kPointToPoint = 2,
};

enum class LightingModel : uint8_t {
  kBakedTrack = 0,
  kIblMultiTod = 1,
  kDynamic24hSky = 2,
  kDynamicWeather = 3,
};

enum class UiRuntimeKind : uint8_t {
  kAnarkUi4 = 0,
  kScaleform = 1,
  kHtmlUi = 2,
  kCustomRetained = 3,
};

enum class AudioBackendKind : uint8_t {
  kFmodEx = 0,
  kFmodStudio = 1,
  kWwise = 2,
  kXact = 3,
  kCustomPcm = 4,
};

enum class VideoCodecKind : uint8_t {
  kWmv9 = 0,
  kBink1 = 1,
  kBink2 = 2,
  kGenericFfmpeg = 3,
};

enum class PhysicsProfileKind : uint8_t {
  kForzaHorizon = 0,
  kForzaMotorsport3 = 1,
  kForzaMotorsport4 = 2,
  kForzaXb1 = 3,
  kArcadeSimcade = 4,
};

struct GameCapabilities {
  bool has_open_world = false;
  bool has_circuit_tracks = false;
  bool has_point_to_point = false;
  bool has_pit_stops = false;
  bool has_digital_gauges = false;
  bool has_autovista = false;
  bool has_tuning_menu = false;
  bool has_livery_editor = false;
  bool has_radio_stations = false;
  bool has_multi_disc = false;
  bool has_boost_nitrous = false;
  bool has_drift_scoring = false;
  bool has_dynamic_weather = false;
  uint32_t max_grid_cars = 8;
  uint32_t physics_substep_hz = 360;
};

struct GameContentPaths {
  std::string media_dir = "media";
  std::string db_rel_path = "media/db/gamedb.slt";
  std::string ui_archive = "media/UI.zip";
  std::string fonts_archive = "media/ui/Fonts.zip";
  std::string textures_archive = "media/ui/Textures.zip";
  std::string stringtables_dir = "media/stringtables";
  std::string tracks_dir = "media/tracks";
  std::string default_world;
  std::string cars_dir = "media/cars";
  std::string wheels_dir = "media/wheels";
  std::string brakes_dir = "media/brakes";
  std::string audio_dir = "media/audio";
  std::string digital_gauges_dir;
  std::string ai_tracks_dir;
};

struct GameDescriptor {
  std::string id;             // canonical slug: "fh1", "fh2", "fm3", "fm4", ...
  std::string display_name;   // human-readable title
  std::string short_name;     // concise badge label: "FH1", "FH2", "FM3", "FM4"
  std::string platform_era;   // "xbox360", "xboxone", "thirdparty"
  uint32_t title_id = 0;      // Xbox 360 Title ID when applicable (0 if non-Xbox)
  std::vector<std::string> aliases;

  FormatFamilyKind format_family = FormatFamilyKind::kForzaTech360;
  WorldMode world_mode = WorldMode::kOpenWorld;
  LightingModel lighting_model = LightingModel::kDynamic24hSky;
  UiRuntimeKind ui_runtime = UiRuntimeKind::kAnarkUi4;
  AudioBackendKind audio_backend = AudioBackendKind::kFmodEx;
  VideoCodecKind video_codec = VideoCodecKind::kWmv9;
  PhysicsProfileKind physics_profile = PhysicsProfileKind::kForzaHorizon;
  GameCapabilities capabilities{};
  GameContentPaths content{};
};

struct WorldSpawn {
  std::string id;
  std::string label;
  double x = 0.0;
  double y = 0.0;
  double z = 0.0;
  double heading_deg = 0.0;
  int ribbon_id = 0;
};

struct GameStatePaths {
  std::filesystem::path root;
  std::filesystem::path config_dir;
  std::filesystem::path cache_dir;
  std::filesystem::path saves_dir;
  std::filesystem::path mods_dir;
  std::filesystem::path dlc_dir;
  std::filesystem::path updates_dir;
  bool using_legacy_fh1_layout = false;
};

// Coarse-grained racing game cartridge interface.
class IGameModule {
 public:
  virtual ~IGameModule() = default;

  virtual const GameDescriptor& descriptor() const = 0;
  virtual WorldSpawn default_spawn() const = 0;
  virtual std::vector<WorldSpawn> named_spawns() const { return {default_spawn()}; }
  virtual std::string default_car_media_name() const = 0;
  virtual std::string default_world_name() const = 0;

  // Returns true if `game_root` (disc root or media/ folder) looks like this game.
  virtual bool matches_directory(const std::filesystem::path& game_root) const = 0;

  // True when full gameplay implementation is wired (false for descriptor-only stubs).
  virtual bool playable_runtime_ready() const { return false; }
};

// Well-known Xbox 360 Forza Title IDs.
inline constexpr uint32_t kTitleIdFh1 = 0x4D5309C9u;
inline constexpr uint32_t kTitleIdFh2 = 0x4D530AA4u;
inline constexpr uint32_t kTitleIdFh2FastFurious = 0x4D530ABEu;
inline constexpr uint32_t kTitleIdFm3 = 0x4D53084Du;
inline constexpr uint32_t kTitleIdFm4 = 0x4D530910u;

// Resolves title-scoped state directories under `<base_state_root>/games/<id>/`.
// When `game_id` is "fh1" and `prefer_legacy_fh1` is true, preserves existing
// pre-multi-game FH1 layouts (`<base>/user` or `<base>/saves` without
// `<base>/games/fh1`) so existing player saves keep working seamlessly.
GameStatePaths resolve_game_state_paths(const std::filesystem::path& base_state_root, std::string_view game_id,
                                        bool prefer_legacy_fh1 = true);

// Built-in canonical descriptors for the supported 360 Forza targets.
GameDescriptor make_fh1_descriptor();
GameDescriptor make_fh2_descriptor();
GameDescriptor make_fm3_descriptor();
GameDescriptor make_fm4_descriptor();

const char* to_string(FormatFamilyKind k);
const char* to_string(WorldMode m);
const char* to_string(LightingModel l);
const char* to_string(UiRuntimeKind u);
const char* to_string(AudioBackendKind a);
const char* to_string(VideoCodecKind v);
const char* to_string(PhysicsProfileKind p);

}  // namespace shift
