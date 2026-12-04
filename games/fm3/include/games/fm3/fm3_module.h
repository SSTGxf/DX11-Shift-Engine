// Forza Motorsport 3 (Xbox 360) game cartridge implementing shift::IGameModule.
#pragma once

#include <filesystem>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "data/event_restrictions.h"
#include "forzatech360/layout.h"
#include "shift/catalog/racing_catalog.h"
#include "shift/game_module.h"
#include "shift/title_registry.h"
#include "shift/vfs/vfs.h"
#include "world/world_backend.h"

namespace shift::games::fm3 {

class Fm3GameModule final : public shift::IGameModule {
 public:
  Fm3GameModule();

  const GameDescriptor& descriptor() const override { return desc_; }
  WorldSpawn default_spawn() const override;
  std::vector<WorldSpawn> named_spawns() const override;
  std::string default_car_media_name() const override { return "AUD_R8_52_10"; }
  std::string default_world_name() const override { return "LagunaSeca"; }
  bool matches_directory(const std::filesystem::path& game_root) const override;
  bool playable_runtime_ready() const override { return true; }

  const ft360::Forza360Layout& layout() const { return layout_; }
  const shift::data::RestrictionRuleTable& restriction_rules() const { return rules_; }
  world::WorldManifest circuit_manifest(std::string_view track_name = "LagunaSeca",
                                        std::string_view ribbon = "ribbon_00") const {
    return world::make_fm3_circuit_manifest(track_name, ribbon);
  }
  world::WorldManifest showroom_manifest(std::string_view room = "UITrack") const;

  // Mounts FM3 Disc 1 (folder or ISO) plus optional Disc 2 installed content & mods.
  bool mount_content(shift::vfs::VirtualFileSystem& vfs, const std::filesystem::path& disc1_or_iso,
                     const std::filesystem::path* disc2_root = nullptr,
                     const std::filesystem::path* state_root = nullptr, std::string* error = nullptr) const;

  // Mounts FM3 Disc 2 (folder of STFS packages, standalone STFS, or Disc 2 XISO)
  // at MountPriority::kDisc2 (MountLayer::kInstallDisc2).
  static bool mount_disc2(shift::vfs::VirtualFileSystem& vfs, const std::filesystem::path& disc2_path,
                          size_t* out_packages = nullptr, std::string* error = nullptr);

  // Opens base FM3 gamedb.slt from `vfs` and automatically applies any Disc 2 / DLC
  // *_merge.slt, *_patch.slt, and *.sql overlays under media/db or content.
  std::unique_ptr<shift::catalog::ForzaSqliteCatalog> open_catalog(const shift::vfs::VirtualFileSystem& vfs,
                                                                   std::string* error = nullptr) const;

 private:
  GameDescriptor desc_;
  ft360::Forza360Layout layout_;
  shift::data::RestrictionRuleTable rules_;
};

void register_fm3_module(shift::TitleRegistry& registry);

}  // namespace shift::games::fm3
