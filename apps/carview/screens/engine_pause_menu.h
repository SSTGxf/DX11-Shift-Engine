// Shared title-agnostic Shift Engine Pause Menu styled per active game via
// overlay_ui::theme() (FH1, FH2, FM3, FM4, Demo Arcade).
// Zero Vulkan/SDL dependencies; 100% headless-testable.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "screens/shell_types.h"
#include "ui.h"

namespace carview {

enum class EnginePauseAction : uint8_t {
  kNone = 0,
  kResume,
  kRestartOrReset,
  kEngineSettings,
  kWorldMap,
  kFestivalHub,
  kPhotoMode,
  kControls,
  kExitToDesktop,
};

struct EnginePauseMenuConfig {
  std::string title_label = "PAUSED";
  std::string subtitle;
  bool in_race = false;
  bool showroom_mode = false;
  bool has_world_map = false;
  bool has_festival_hub = false;
  bool has_vehicle = true;
  bool perf_overlay_open = false;
};

class EnginePauseMenu {
 public:
  void open(const EnginePauseMenuConfig& cfg);
  void close();
  bool is_open() const { return open_; }

  void update_config(const EnginePauseMenuConfig& cfg);
  const EnginePauseMenuConfig& config() const { return cfg_; }

  EnginePauseAction handle_nav(ShellNavInput nav);
  EnginePauseAction handle_pointer(float mx_px, float my_px, uint32_t fb_w, uint32_t fb_h, bool clicked,
                                   const std::vector<ui::HitZone>& hits);

  void render(ui::List& out_ui, uint32_t fb_w, uint32_t fb_h) const;

  size_t row_count() const { return rows_.size(); }
  size_t selected_index() const { return selected_; }
  EnginePauseAction selected_action() const;
  const std::string& row_label(size_t idx) const;
  EnginePauseAction row_action(size_t idx) const;

 private:
  struct RowEntry {
    EnginePauseAction action = EnginePauseAction::kNone;
    std::string label;
    std::string subtitle;
    std::string badge_tag;
    bool destructive = false;
  };

  void rebuild_rows(EnginePauseAction preserve_action);
  EnginePauseAction activate_selected();

  bool open_ = false;
  EnginePauseMenuConfig cfg_{};
  std::vector<RowEntry> rows_;
  size_t selected_ = 0u;
};

}  // namespace carview
