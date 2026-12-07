#include "shift/game_module.h"

#include <algorithm>
#include <cctype>

#include "shift/core/string_utils.h"

namespace shift {
namespace fs = std::filesystem;

namespace {

std::string normalize_game_id(std::string_view s) {
  std::string out;
  out.reserve(s.size());
  for (char c : s) {
    if (!shift::core::ascii_is_space(c)) out.push_back(shift::core::ascii_to_lower(c));
  }
  return out;
}

}  // namespace

GameStatePaths resolve_game_state_paths(const fs::path& base_state_root, std::string_view game_id,
                                        bool prefer_legacy_fh1) {
  const std::string id = normalize_game_id(game_id.empty() ? std::string_view("fh1") : game_id);
  GameStatePaths out;

  const fs::path scoped_root = base_state_root / "games" / id;
  if (id == "fh1" && prefer_legacy_fh1) {
    std::error_code ec;
    const bool has_scoped = fs::exists(scoped_root, ec);
    const bool has_legacy = fs::exists(base_state_root / "user", ec) || fs::exists(base_state_root / "saves", ec) ||
                            fs::exists(base_state_root / "config", ec) ||
                            fs::exists(base_state_root / "title-update-v4", ec);
    if (!has_scoped && has_legacy) {
      out.root = base_state_root;
      out.config_dir = base_state_root / "config";
      out.cache_dir = base_state_root / "cache";
      out.saves_dir = base_state_root / "saves";
      out.mods_dir = base_state_root / "mods";
      out.dlc_dir = base_state_root / "user";
      out.updates_dir = base_state_root / "title-update-v4";
      out.using_legacy_fh1_layout = true;
      return out;
    }
  }

  out.root = scoped_root;
  out.config_dir = scoped_root / "config";
  out.cache_dir = scoped_root / "cache";
  out.saves_dir = scoped_root / "saves";
  out.mods_dir = scoped_root / "mods";
  out.dlc_dir = scoped_root / "dlc";
  out.updates_dir = scoped_root / "updates";
  out.using_legacy_fh1_layout = false;
  return out;
}

GameDescriptor make_fh1_descriptor() {
  GameDescriptor d;
  d.id = "fh1";
  d.display_name = "Forza Horizon (Xbox 360)";
  d.short_name = "FH1";
  d.platform_era = "xbox360";
  d.title_id = kTitleIdFh1;
  d.aliases = {"horizon1", "forza-horizon", "forza-horizon-1", "colorado"};
  d.format_family = FormatFamilyKind::kForzaTech360;
  d.world_mode = WorldMode::kOpenWorld;
  d.lighting_model = LightingModel::kDynamic24hSky;
  d.ui_runtime = UiRuntimeKind::kAnarkUi4;
  d.audio_backend = AudioBackendKind::kFmodEx;
  d.video_codec = VideoCodecKind::kWmv9;
  d.physics_profile = PhysicsProfileKind::kForzaHorizon;
  d.capabilities.has_open_world = true;
  d.capabilities.has_point_to_point = true;
  d.capabilities.has_livery_editor = true;
  d.capabilities.has_radio_stations = true;
  d.capabilities.max_grid_cars = 8;
  d.capabilities.physics_substep_hz = 360;
  d.content.media_dir = "media";
  d.content.db_rel_path = "media/db/gamedb.slt";
  d.content.ui_archive = "media/UI.zip";
  d.content.fonts_archive = "media/ui/Fonts.zip";
  d.content.textures_archive = "media/ui/Textures.zip";
  d.content.stringtables_dir = "media/stringtables";
  d.content.tracks_dir = "media/tracks";
  d.content.default_world = "colorado";
  d.content.cars_dir = "media/cars";
  d.content.wheels_dir = "media/wheels";
  d.content.brakes_dir = "media/brakes";
  d.content.audio_dir = "media/audio";
  return d;
}

GameDescriptor make_fh2_descriptor() {
  GameDescriptor d;
  d.id = "fh2";
  d.display_name = "Forza Horizon 2 (Xbox 360)";
  d.short_name = "FH2";
  d.platform_era = "xbox360";
  d.title_id = kTitleIdFh2;
  d.aliases = {"horizon2", "forza-horizon-2", "anthem"};
  d.format_family = FormatFamilyKind::kForzaTech360;
  d.world_mode = WorldMode::kOpenWorld;
  d.lighting_model = LightingModel::kDynamic24hSky;
  d.ui_runtime = UiRuntimeKind::kAnarkUi4;
  d.audio_backend = AudioBackendKind::kFmodEx;
  d.video_codec = VideoCodecKind::kWmv9;
  d.physics_profile = PhysicsProfileKind::kForzaHorizon;
  d.capabilities.has_open_world = true;
  d.capabilities.has_point_to_point = true;
  d.capabilities.has_tuning_menu = true;
  d.capabilities.has_livery_editor = true;
  d.capabilities.has_radio_stations = true;
  d.capabilities.max_grid_cars = 8;
  d.capabilities.physics_substep_hz = 360;
  d.content.media_dir = "media";
  d.content.db_rel_path = "media/db/gamedb.slt";
  d.content.ui_archive = "media/UI.zip";
  d.content.fonts_archive = "media/ui/Fonts.zip";
  d.content.textures_archive = "media/ui/Textures.zip";
  d.content.stringtables_dir = "media/stringtables";
  d.content.tracks_dir = "media/tracks";
  d.content.default_world = "Anthem";
  d.content.cars_dir = "media/cars";
  d.content.wheels_dir = "media/wheels";
  d.content.brakes_dir = "media/brakes";
  d.content.audio_dir = "media/audio";
  return d;
}

GameDescriptor make_fm3_descriptor() {
  GameDescriptor d;
  d.id = "fm3";
  d.display_name = "Forza Motorsport 3 (Xbox 360)";
  d.short_name = "FM3";
  d.platform_era = "xbox360";
  d.title_id = kTitleIdFm3;
  d.aliases = {"motorsport3", "forza-motorsport-3", "forza3"};
  d.format_family = FormatFamilyKind::kForzaTech360;
  d.world_mode = WorldMode::kCircuit;
  d.lighting_model = LightingModel::kBakedTrack;
  d.ui_runtime = UiRuntimeKind::kAnarkUi4;
  d.audio_backend = AudioBackendKind::kFmodEx;
  d.video_codec = VideoCodecKind::kBink1;
  d.physics_profile = PhysicsProfileKind::kForzaMotorsport3;
  d.capabilities.has_circuit_tracks = true;
  d.capabilities.has_point_to_point = true;
  d.capabilities.has_pit_stops = true;
  d.capabilities.has_digital_gauges = true;
  d.capabilities.has_tuning_menu = true;
  d.capabilities.has_livery_editor = true;
  d.capabilities.has_multi_disc = true;
  d.capabilities.has_drift_scoring = true;
  d.capabilities.max_grid_cars = 8;
  d.capabilities.physics_substep_hz = 360;
  d.content.media_dir = "Media";
  d.content.db_rel_path = "Media/DB/gamedb.slt";
  d.content.ui_archive = "Media/UI.zip";
  d.content.fonts_archive = "Media/UI/Fonts.zip";
  d.content.textures_archive = "Media/UI/Textures.zip";
  d.content.stringtables_dir = "Media/StringTables";
  d.content.tracks_dir = "Media/Tracks";
  d.content.default_world = "LagunaSeca";
  d.content.cars_dir = "Media/Cars";
  d.content.wheels_dir = "Media/Wheels";
  d.content.brakes_dir = "Media/Brakes";
  d.content.audio_dir = "Media/Audio";
  d.content.digital_gauges_dir = "Media/DigitalGauges";
  d.content.ai_tracks_dir = "Media/AI/Tracks";
  return d;
}

GameDescriptor make_fm4_descriptor() {
  GameDescriptor d;
  d.id = "fm4";
  d.display_name = "Forza Motorsport 4 (Xbox 360)";
  d.short_name = "FM4";
  d.platform_era = "xbox360";
  d.title_id = kTitleIdFm4;
  d.aliases = {"motorsport4", "forza-motorsport-4", "forza4"};
  d.format_family = FormatFamilyKind::kForzaTech360;
  d.world_mode = WorldMode::kCircuit;
  d.lighting_model = LightingModel::kIblMultiTod;
  d.ui_runtime = UiRuntimeKind::kAnarkUi4;
  d.audio_backend = AudioBackendKind::kFmodEx;
  d.video_codec = VideoCodecKind::kBink1;
  d.physics_profile = PhysicsProfileKind::kForzaMotorsport4;
  d.capabilities.has_circuit_tracks = true;
  d.capabilities.has_point_to_point = true;
  d.capabilities.has_pit_stops = true;
  d.capabilities.has_digital_gauges = true;
  d.capabilities.has_autovista = true;
  d.capabilities.has_tuning_menu = true;
  d.capabilities.has_livery_editor = true;
  d.capabilities.has_multi_disc = true;
  d.capabilities.has_drift_scoring = true;
  d.capabilities.max_grid_cars = 12;
  d.capabilities.physics_substep_hz = 360;
  d.content.media_dir = "Media";
  d.content.db_rel_path = "Media/DB/gamedb.slt";
  d.content.ui_archive = "Media/UI.zip";
  d.content.fonts_archive = "Media/UI/Fonts.zip";
  d.content.textures_archive = "Media/UI/Textures.zip";
  d.content.stringtables_dir = "Media/StringTables";
  d.content.tracks_dir = "Media/Tracks";
  d.content.default_world = "BerneseAlps";
  d.content.cars_dir = "Media/Cars";
  d.content.wheels_dir = "Media/Wheels";
  d.content.brakes_dir = "Media/Brakes";
  d.content.audio_dir = "Media/Audio";
  d.content.digital_gauges_dir = "Media/DigitalGauges";
  d.content.ai_tracks_dir = "Media/AI/Tracks";
  return d;
}

const char* to_string(FormatFamilyKind k) {
  switch (k) {
    case FormatFamilyKind::kForzaTech360: return "forzatech360";
    case FormatFamilyKind::kForzaTechXb1: return "forzatech_xb1";
    case FormatFamilyKind::kThirdParty: return "thirdparty";
  }
  return "unknown";
}

const char* to_string(WorldMode m) {
  switch (m) {
    case WorldMode::kOpenWorld: return "open_world";
    case WorldMode::kCircuit: return "circuit";
    case WorldMode::kPointToPoint: return "point_to_point";
  }
  return "unknown";
}

const char* to_string(LightingModel l) {
  switch (l) {
    case LightingModel::kBakedTrack: return "baked_track";
    case LightingModel::kIblMultiTod: return "ibl_multi_tod";
    case LightingModel::kDynamic24hSky: return "dynamic_24h_sky";
    case LightingModel::kDynamicWeather: return "dynamic_weather";
  }
  return "unknown";
}

const char* to_string(UiRuntimeKind u) {
  switch (u) {
    case UiRuntimeKind::kAnarkUi4: return "anark_ui4";
    case UiRuntimeKind::kScaleform: return "scaleform";
    case UiRuntimeKind::kHtmlUi: return "html_ui";
    case UiRuntimeKind::kCustomRetained: return "custom_retained";
  }
  return "unknown";
}

const char* to_string(AudioBackendKind a) {
  switch (a) {
    case AudioBackendKind::kFmodEx: return "fmod_ex";
    case AudioBackendKind::kFmodStudio: return "fmod_studio";
    case AudioBackendKind::kWwise: return "wwise";
    case AudioBackendKind::kXact: return "xact";
    case AudioBackendKind::kCustomPcm: return "custom_pcm";
  }
  return "unknown";
}

const char* to_string(VideoCodecKind v) {
  switch (v) {
    case VideoCodecKind::kWmv9: return "wmv9";
    case VideoCodecKind::kBink1: return "bink1";
    case VideoCodecKind::kBink2: return "bink2";
    case VideoCodecKind::kGenericFfmpeg: return "ffmpeg";
  }
  return "unknown";
}

const char* to_string(PhysicsProfileKind p) {
  switch (p) {
    case PhysicsProfileKind::kForzaHorizon: return "forza_horizon";
    case PhysicsProfileKind::kForzaMotorsport3: return "forza_motorsport_3";
    case PhysicsProfileKind::kForzaMotorsport4: return "forza_motorsport_4";
    case PhysicsProfileKind::kForzaXb1: return "forza_xb1";
    case PhysicsProfileKind::kArcadeSimcade: return "arcade_simcade";
  }
  return "unknown";
}

}  // namespace shift
