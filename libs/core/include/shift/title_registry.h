// Multi-game title registry (ARCH-02).
#pragma once

#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "shift/game_module.h"

namespace shift {

class TitleRegistry {
 public:
  // Registers or replaces a game module keyed by its canonical descriptor id.
  // Returns false if `module` is null or its id is empty.
  bool register_module(std::unique_ptr<IGameModule> module);

  // Lookup by canonical id or alias (case-insensitive).
  const IGameModule* find(std::string_view id_or_alias) const;

  // Lookup by Xbox 360 Title ID (0 returns nullptr).
  const IGameModule* find_by_title_id(uint32_t title_id) const;

  // Inspects `game_root` against registered modules in registration order.
  const IGameModule* detect_from_directory(const std::filesystem::path& game_root) const;

  // All registered modules sorted by canonical id.
  std::vector<const IGameModule*> all() const;

  // Canonical ids of registered modules, sorted.
  std::vector<std::string> ids() const;

  size_t size() const { return modules_.size(); }
  bool empty() const { return modules_.empty(); }
  void clear() { modules_.clear(); }

 private:
  std::vector<std::unique_ptr<IGameModule>> modules_;
};

// Descriptor-only bootstrap module (used for FH2/FM3/FM4 before their full
// gameplay modules land, and for synthetic tests).
class DescriptorGameModule : public IGameModule {
 public:
  explicit DescriptorGameModule(GameDescriptor desc, std::string default_car = {}, WorldSpawn spawn = {});

  const GameDescriptor& descriptor() const override { return desc_; }
  WorldSpawn default_spawn() const override { return spawn_; }
  std::string default_car_media_name() const override { return default_car_; }
  std::string default_world_name() const override { return desc_.content.default_world; }
  bool matches_directory(const std::filesystem::path& game_root) const override;
  bool playable_runtime_ready() const override { return false; }

 private:
  GameDescriptor desc_;
  std::string default_car_;
  WorldSpawn spawn_;
};

// Process-wide registry (explicit instances are preferred in unit tests).
TitleRegistry& default_title_registry();

// Registers descriptor-backed modules for FH2, FM3, and FM4 (does not overwrite
// any already-registered full module for those ids).
void register_builtin_forza360_descriptors(TitleRegistry& registry);

// Helper: case-insensitive ASCII slug normalization (trim + lowercase).
std::string normalize_game_id(std::string_view raw);

}  // namespace shift
