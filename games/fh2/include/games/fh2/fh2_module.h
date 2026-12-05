// Forza Horizon 2 (Xbox 360) game cartridge implementing shift::IGameModule.
#pragma once

#include <cstddef>
#include <cstdint>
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

// Forza Horizon 2 edition / standalone variant (FH2-36).
enum class Fh2EditionKind : uint8_t {
  kBase = 0,
  kFastAndFurious,
};

inline constexpr uint32_t kFh2BaseTitleId = 0x4D530AA4u;
inline constexpr uint32_t kFh2FastAndFuriousTitleId = 0x4D530AB5u;

// Detects whether the mounted VFS belongs to base Forza Horizon 2 (4D530AA4)
// or the standalone Forza Horizon 2 Presents Fast & Furious (4D530AB5).
Fh2EditionKind detect_fh2_edition(const shift::vfs::VirtualFileSystem& vfs);

// Summary statistics returned by Fh2GameModule::mount_content / mount_title_update (FH2-14).
struct Fh2MountStats {
  bool base_mounted = false;
  bool tu_mounted = false;
  size_t tu_packages_mounted = 0;
  size_t tu_file_count = 0;
  size_t tu_media_zip_members = 0;
  uint32_t tu_title_id = 0;
  std::string tu_display_name;
  std::string tu_source_label;
};

// FH2 cross-country & European off-road surface classes (FH2-16).
enum class Fh2SurfaceKind : uint8_t {
  kAsphalt = 0,
  kCobblestone,
  kDirt,
  kGravel,
  kGrass,
  kVineyardField,
  kMud,
  kSand,
  kShallowWater,
};

struct Fh2OffRoadSurfaceProfile {
  Fh2SurfaceKind kind = Fh2SurfaceKind::kAsphalt;
  std::string_view name;
  float grip_scale = 1.0f;      // tyre friction multiplier relative to dry asphalt
  float rolling_drag = 0.0f;    // extra linear damping rate (1/s)
  float bumpiness_m = 0.0f;     // vertical suspension roughness amplitude (m)
  float dust_intensity = 0.0f;  // 0..1 dust / mud / spray emission scalar
  bool off_road = false;
};

Fh2OffRoadSurfaceProfile fh2_surface_profile(Fh2SurfaceKind kind);
Fh2OffRoadSurfaceProfile classify_fh2_surface(std::string_view material_or_surface_name);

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

  // Mounts FH2 from an extracted folder OR directly from an XISO/XGD3 ISO image,
  // with optional state_root overlays and Title Update (zip / STFS / directory) mount at kTitleUpdate (priority 30).
  bool mount_content(shift::vfs::VirtualFileSystem& vfs, const std::filesystem::path& base_disc_or_iso,
                     const std::filesystem::path* state_root = nullptr, std::string* error = nullptr,
                     const std::filesystem::path* tu_path = nullptr,
                     Fh2MountStats* out_stats = nullptr) const;

  // Mounts an FH2 Title Update package (`.zip` wrapping an STFS container, raw STFS `CON`/`LIVE`/`PIRS`,
  // or directory containing STFS packages / loose overlay files) at MountLayer::kTitleUpdate (priority 30).
  bool mount_title_update(shift::vfs::VirtualFileSystem& vfs, const std::filesystem::path& tu_path,
                          Fh2MountStats* out_stats = nullptr, std::string* error = nullptr) const;

  bool tu_mounted() const { return last_mount_stats_.tu_mounted; }
  size_t tu_file_count() const { return last_mount_stats_.tu_file_count; }
  const Fh2MountStats& last_mount_stats() const { return last_mount_stats_; }

 private:
  GameDescriptor desc_;
  ft360::Forza360Layout layout_;
  shift::data::RestrictionRuleTable rules_;
  mutable Fh2MountStats last_mount_stats_{};
};

void register_fh2_module(shift::TitleRegistry& registry);

}  // namespace shift::games::fh2
