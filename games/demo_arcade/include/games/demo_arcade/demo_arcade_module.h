// Synthetic Non-Forza Racing Reference Cartridge (FUT-20):
// 100% original, zero-copyright, zero-ForzaTech, zero-SQLite arcade racing cartridge
// implementing Shift Core's IGameModule, IRacingCatalog (JSON-backed), IWorldBackend
// (procedural banked oval + SIMD BVH collision), HandlingPolicyKind::kArcadeSimcade
// boost/drift physics, and procedural WAV audio — continuously proving in CI that
// Shift Core has zero hidden ForzaTech dependencies.
#pragma once

#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "audio/multi_title_audio.h"
#include "drive/motorsport_sim.h"
#include "race/racing_line_provider.h"
#include "shift/catalog/racing_catalog.h"
#include "shift/game_module.h"
#include "shift/title_registry.h"
#include "world/world_backend.h"

namespace shift::games::demo_arcade {

// Pure JSON-backed IRacingCatalog (ZERO SQLite, ZERO gamedb.slt!).
class DemoArcadeJsonCatalog final : public shift::catalog::IRacingCatalog {
 public:
  bool load_from_json(std::string_view json_text, std::string* error = nullptr);
  bool load_builtin_defaults();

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
  shift::catalog::CatalogSchemaInfo schema_{};
  std::vector<shift::catalog::CatalogMake> makes_;
  std::vector<shift::catalog::CatalogCar> cars_;
  std::vector<shift::catalog::CatalogTrack> tracks_;
  std::vector<shift::catalog::CatalogEvent> events_;
};

// Procedural banked oval circuit world implementing IWorldBackend (ZERO .col/.fiz/FPVS!).
class DemoArcadeWorldBackend final : public world::IWorldBackend {
 public:
  bool build_procedural_oval(double radius_x_m = 160.0, double radius_z_m = 95.0, double track_width_m = 18.0,
                             int segments = 96);

  world::WorldKind kind() const override { return world::WorldKind::kCircuit; }
  const world::WorldManifest& manifest() const override { return manifest_; }
  bool loaded() const override { return loaded_; }
  const world::ICollisionWorld& collision() const override { return collision_; }
  const world::WorldBounds& bounds() const override { return bounds_; }
  const world::CircuitTrackLighting& lighting() const override { return lighting_; }
  std::span<const world::WorldTriangle> scenery_triangles() const override { return scenery_; }
  std::string summary() const override;

  const race::OwtRacingLineProvider& racing_line() const { return *line_provider_; }

 private:
  world::WorldManifest manifest_{};
  world::WorldBounds bounds_{};
  world::MeshCollisionWorld collision_;
  world::CircuitTrackLighting lighting_{};
  std::vector<world::WorldTriangle> scenery_;
  std::unique_ptr<race::OwtRacingLineProvider> line_provider_;
  bool loaded_ = false;
};

// Non-Forza Arcade Game Module cartridge (FUT-20).
class DemoArcadeGameModule final : public shift::IGameModule {
 public:
  DemoArcadeGameModule();

  const shift::GameDescriptor& descriptor() const override { return desc_; }
  shift::WorldSpawn default_spawn() const override;
  std::vector<shift::WorldSpawn> named_spawns() const override;
  std::string default_car_media_name() const override { return "apex_gt_turbo"; }
  std::string default_world_name() const override { return "neon_oval"; }
  bool matches_directory(const std::filesystem::path& /*game_root*/) const override { return false; }
  bool playable_runtime_ready() const override { return true; }

  drive::HandlingPolicyConfig handling_policy() const { return drive::handling_policy_for_game("demo_arcade"); }
  audio::AudioTitleProfile audio_profile() const { return audio::audio_profile_for_game("demo_arcade"); }

 private:
  shift::GameDescriptor desc_{};
};

// Registers the playable DemoArcadeGameModule cartridge into `registry`.
void register_demo_arcade_module(shift::TitleRegistry& registry);

}  // namespace shift::games::demo_arcade
