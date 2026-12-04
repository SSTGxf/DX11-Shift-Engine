// Forza Horizon 2 (Xbox 360) game cartridge implementing shift::IGameModule.
#pragma once

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

#include "data/event_restrictions.h"
#include "forzatech360/layout.h"
#include "shift/game_module.h"
#include "shift/title_registry.h"
#include "shift/vfs/vfs.h"
#include "world/world_backend.h"

namespace shift::games::fh2 {

class Fh2GameModule final : public shift::IGameModule {
 public:
  Fh2GameModule();

  const GameDescriptor& descriptor() const override { return desc_; }
  WorldSpawn default_spawn() const override;
  std::vector<WorldSpawn> named_spawns() const override;
  std::string default_car_media_name() const override { return "LAM_Huracan_14"; }
  std::string default_world_name() const override { return "anthem"; }
  bool matches_directory(const std::filesystem::path& game_root) const override;
  bool playable_runtime_ready() const override { return true; }

  const ft360::Forza360Layout& layout() const { return layout_; }
  const shift::data::RestrictionRuleTable& restriction_rules() const { return rules_; }
  world::WorldManifest default_world_manifest() const { return world::make_fh2_anthem_manifest(); }
  world::WorldManifest showroom_manifest(std::string_view room = "uiautoshow") const;

  // Mounts FH2 from an extracted folder OR directly from an XISO/XGD3 ISO image.
  bool mount_content(shift::vfs::VirtualFileSystem& vfs, const std::filesystem::path& base_disc_or_iso,
                     const std::filesystem::path* state_root = nullptr, std::string* error = nullptr) const;

 private:
  GameDescriptor desc_;
  ft360::Forza360Layout layout_;
  shift::data::RestrictionRuleTable rules_;
};

void register_fh2_module(shift::TitleRegistry& registry);

}  // namespace shift::games::fh2
