// Forza Motorsport 4 (Xbox 360, Title ID 0x4D530910) game cartridge implementing
// shift::IGameModule (FM4-01, FM4-03, FM4-04).
//
// Supports both full Disc 1 (+ optional Disc 2, Title Update, DLC, user mods)
// mounts and standalone DLC/TU mode (e.g., Porsche Expansion Pack, Launch Track
// Pack, 2013 SRT Viper Pack, and TU v4 without a base Disc 1 image).
#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "data/event_restrictions.h"
#include "forzatech360/layout.h"
#include "shift/catalog/racing_catalog.h"
#include "shift/game_module.h"
#include "shift/title_registry.h"
#include "shift/vfs/vfs.h"
#include "world/sky_lighting.h"
#include "world/world_backend.h"

namespace shift::games::fm4 {

// Summary statistics produced by Fm4GameModule::mount_content (FM4-04).
struct Fm4MountStats {
  bool disc1_mounted = false;
  bool disc2_mounted = false;
  bool tu_mounted = false;
  size_t dlc_packages_mounted = 0;
  size_t dlc_files_mounted = 0;
  size_t cars_discovered = 0;
  size_t tracks_discovered = 0;
  std::vector<std::string> mounted_pack_names;
};

// Lightweight clean-room header/part probe for FM4 `.carbin` models
// (kind = 2 exterior/LOD0/cockpit/SLOD or kind = 1 rotors/calipers,
// part_marker = 5, part_version = 2, 32-byte vertex stride).
struct Fm4CarbinHeaderInfo {
  uint32_t kind = 0;
  uint32_t draw_list_lods = 0;
  uint32_t part_count = 0;
  uint32_t first_part_marker = 0;
  uint32_t first_part_version = 0;
  int32_t first_lod_vertex_count = 0;
  uint32_t first_lod_vertex_stride = 0;
  std::string first_part_name;
  bool valid_footer = false;
};

bool probe_fm4_carbin(std::span<const uint8_t> data, Fm4CarbinHeaderInfo& out, std::string* error = nullptr);

// Standalone DLC/TU racing catalog synthesized from mounted FM4 `*_merge.slt` /
// `*.sql` overlays, `LSB2` string tables, and discovered VFS cars/tracks when
// no base Disc 1 `media/db/gamedb.slt` is mounted (FM4-03).
class Fm4DlcCatalog final : public shift::catalog::IRacingCatalog {
 public:
  bool load_from_vfs(const shift::vfs::VirtualFileSystem& vfs, std::string* error = nullptr);

  const shift::catalog::CatalogSchemaInfo& schema_info() const override { return schema_; }
  const std::vector<shift::catalog::CatalogMake>& makes() const override { return makes_; }
  const std::vector<shift::catalog::CatalogCar>& cars() const override { return cars_; }
  const std::vector<shift::catalog::CatalogTrack>& tracks() const override { return tracks_; }
  const std::vector<shift::catalog::CatalogEvent>& events() const override { return events_; }

  const shift::catalog::CatalogCar* find_car(int64_t id) const override;
  const shift::catalog::CatalogCar* find_car_by_media(std::string_view media_name) const override;
  const shift::catalog::CatalogMake* find_make(int64_t id) const override;
  const shift::catalog::CatalogTrack* find_track(int64_t id) const override;

 private:
  void rebuild_indices();

  shift::catalog::CatalogSchemaInfo schema_;
  std::vector<shift::catalog::CatalogMake> makes_;
  std::vector<shift::catalog::CatalogCar> cars_;
  std::vector<shift::catalog::CatalogTrack> tracks_;
  std::vector<shift::catalog::CatalogEvent> events_;
  std::unordered_map<int64_t, size_t> car_by_id_;
  std::unordered_map<std::string, size_t> car_by_media_;
  std::unordered_map<int64_t, size_t> make_by_id_;
  std::unordered_map<int64_t, size_t> track_by_id_;
};

class Fm4GameModule final : public shift::IGameModule {
 public:
  // Xbox 360 STFS content types relevant to FM4 mounting.
  static constexpr uint32_t kStfsContentTypeDlc = 0x00000002u;
  static constexpr uint32_t kStfsContentTypeTitleUpdate = 0x000B0000u;
  static constexpr uint32_t kStfsContentTypeAvatarAward = 0x00009000u;

  Fm4GameModule();

  const GameDescriptor& descriptor() const override { return desc_; }
  WorldSpawn default_spawn() const override;
  std::vector<WorldSpawn> named_spawns() const override;
  std::string default_car_media_name() const override { return "FER_458Italia_10"; }
  std::string default_world_name() const override { return "BerneseAlps"; }
  bool matches_directory(const std::filesystem::path& game_root) const override;
  bool playable_runtime_ready() const override { return true; }

  const ft360::Forza360Layout& layout() const { return layout_; }
  const shift::data::RestrictionRuleTable& restriction_rules() const { return rules_; }
  static constexpr world::SkyLightingKind sky_lighting_kind() { return world::SkyLightingKind::kMultiTodIbl; }

  // Mounts FM4 Disc 1 (folder or XISO) OR standalone DLC/TU packages from
  // `primary_root`, plus optional Disc 2, Title Update, DLC directory, and user
  // state_root overlays in strict VFS priority order:
  //   Base Disc (10) < Disc 2 (20) < Title Update (30) < DLC (40) < User Mod (50)
  //
  // Recursively discovers CON/LIVE/PIRS STFS packages (and `.zip` wrappers
  // containing STFS packages), filtering strictly by FM4 Title ID (0x4D530910)
  // and skipping non-game Avatar Award packages (0x00009000).
  bool mount_content(shift::vfs::VirtualFileSystem& vfs, const std::filesystem::path& primary_root,
                     const std::filesystem::path* disc2_path = nullptr,
                     const std::filesystem::path* tu_path = nullptr,
                     const std::filesystem::path* dlc_dir = nullptr,
                     const std::filesystem::path* state_root = nullptr,
                     Fm4MountStats* out_stats = nullptr, std::string* error = nullptr) const;

  // Opens `media/db/gamedb.slt` via ForzaSqliteCatalog + all mounted
  // `*_merge.slt`/`*_patch.slt`/`*.sql` overlays when a base disc DB is present,
  // or synthesizes a standalone Fm4DlcCatalog from mounted DLC/TU overlays and
  // discovered VFS cars/tracks when running in standalone DLC/TU mode.
  std::unique_ptr<shift::catalog::IRacingCatalog> open_catalog(const shift::vfs::VirtualFileSystem& vfs,
                                                               std::string* error = nullptr) const;

  // Builds a circuit WorldManifest with game_id="fm4" (selecting MultiTodIbl
  // lighting via world::create_sky_lighting_model) supporting both `bin.zip`
  // and loose mounted Launch Track Pack `media/tracks/<track>/bin/*` assets.
  world::WorldManifest circuit_manifest(std::string_view track_name = "BerneseAlps",
                                        std::string_view ribbon = "ribbon_00") const;

  // Builds a showroom/Homespace WorldManifest (uses FM4 Homespace assets when
  // present or CircuitTrackBackend's flat turntable fallback in standalone DLC mode).
  world::WorldManifest showroom_manifest(std::string_view room = "Homespace") const;

  // Discovers all playable FM4 cars mounted in `vfs` (both `media/cars/<car>.zip`
  // and DLC unpacked `media/cars/<car>/*.carbin` directories, excluding `shared`
  // and Autovista `*_slod` showroom-only models).
  std::vector<std::string> discover_cars(const shift::vfs::VirtualFileSystem& vfs) const;

  // Discovers all playable FM4 tracks mounted in `vfs` under `media/tracks/<track>/`
  // (those providing `bin.zip`, `.col`, or `.pvs` geometry/collision).
  std::vector<std::string> discover_tracks(const shift::vfs::VirtualFileSystem& vfs) const;

  // Discovers Autovista / Forzavista high-detail `*_slod` car directories in `vfs`.
  std::vector<std::string> discover_autovista_slods(const shift::vfs::VirtualFileSystem& vfs) const;

  const Fm4MountStats& last_mount_stats() const { return last_mount_stats_; }

 private:
  GameDescriptor desc_;
  ft360::Forza360Layout layout_;
  shift::data::RestrictionRuleTable rules_;
  mutable Fm4MountStats last_mount_stats_{};
};

void register_fm4_module(shift::TitleRegistry& registry);

}  // namespace shift::games::fm4
