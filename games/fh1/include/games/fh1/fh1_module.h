// Forza Horizon 1 (Xbox 360) game module cartridge (ARCH-03, ARCH-04).
//
// Encapsulates FH1's GameDescriptor, Forza360Layout, Colorado spawns,
// EventRestrictions ruleset, campaign/expansion metadata, and VFS content
// mounting behind shift::IGameModule. Zero libraries under libs/ depend on
// games/fh1.
#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "data/event_restrictions.h"
#include "fh1data/layout.h"
#include "shift/game_module.h"
#include "shift/title_registry.h"
#include "shift/vfs/vfs.h"

namespace shift::games::fh1 {

struct Fh1CampaignConfig {
  std::string opening_car_media = "SRT_ViperGTS_13";
  std::string starter_career_car_media = "VW_Corrado_95";
  std::string default_free_roam_car_media = "NIS_SkylineGTRVSpecII_02";
  std::string main_world_name = "colorado";
  std::string rally_world_name = "ColoradoDirt";
  uint32_t wristband_levels = 7;
  uint32_t discount_sign_count = 100;
  uint32_t barn_find_count = 9;
  uint32_t festival_outpost_count = 8;
  bool supports_rally_expansion = true;
  bool supports_1000_club = true;
};

class Fh1GameModule final : public shift::IGameModule {
 public:
  Fh1GameModule();

  const shift::GameDescriptor& descriptor() const override { return desc_; }
  shift::WorldSpawn default_spawn() const override;
  std::vector<shift::WorldSpawn> named_spawns() const override;
  std::string default_car_media_name() const override { return campaign_.default_free_roam_car_media; }
  std::string default_world_name() const override { return campaign_.main_world_name; }
  bool matches_directory(const std::filesystem::path& game_root) const override;
  bool playable_runtime_ready() const override { return true; }

  const ::fh1::Forza360Layout& layout() const { return layout_; }
  const shift::data::RestrictionRuleTable& restriction_rules() const { return restriction_rules_; }
  const Fh1CampaignConfig& campaign_config() const { return campaign_; }

  // Mounts FH1 Base Disc (directory or XISO), optional Title Update v4 media.zip,
  // installed DLC folders, and user mods into `vfs` in priority order.
  bool mount_content(shift::vfs::VirtualFileSystem& vfs, const std::filesystem::path& game_root,
                     const shift::GameStatePaths* state_paths = nullptr, std::string* error = nullptr) const;

 private:
  shift::GameDescriptor desc_;
  ::fh1::Forza360Layout layout_;
  shift::data::RestrictionRuleTable restriction_rules_;
  Fh1CampaignConfig campaign_;
};

// Registers the playable FH1 cartridge into `registry`.
void register_fh1_module(shift::TitleRegistry& registry);

// Registers FH1 plus the built-in FH2/FM3/FM4 descriptor modules into `registry`.
void register_all_builtin_games(shift::TitleRegistry& registry);

}  // namespace shift::games::fh1
