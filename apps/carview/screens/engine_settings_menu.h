// Themeable Shared Shift Engine Settings Menu wrapping SettingsPage via
// overlay_ui::blade_screen() + overlay_ui::theme().
// Automatically adopts the active game's visual identity (FH1, FH2, FM3, FM4,
// Demo Arcade) without any per-title branching. Zero Vulkan/SDL dependencies.
#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "screens/shell_types.h"
#include "settings_page.h"
#include "ui.h"

namespace carview {

struct EngineSettingsStepResult {
  bool apply_live = false;
  bool persist = false;
  bool closed = false;
  bool toggle_perf_overlay = false;
};

class EngineSettingsMenu {
 public:
  void load_tokens(const std::vector<std::string>& tokens);
  void open(bool perf_overlay_open = false);
  void close();
  bool is_open() const;
  bool capturing_key() const;

  void set_perf_overlay_open(bool open);
  bool perf_overlay_open() const { return perf_overlay_open_; }
  void set_notice(std::string notice);
  const std::string& notice() const { return notice_; }

  const SettingsPage& page() const { return page_; }
  SettingsPage& page() { return page_; }

  EngineSettingsStepResult handle_nav(ShellNavInput nav);
  EngineSettingsStepResult handle_raw_key(int sdl_scancode, int sdl_keycode);
  EngineSettingsStepResult handle_pointer(float mx_px, float my_px, uint32_t fb_w, uint32_t fb_h, bool clicked,
                                          const std::vector<ui::HitZone>& hits);

  void render(ui::List& out_ui, uint32_t fb_w, uint32_t fb_h, std::string_view title_badge = {}) const;

 private:
  std::vector<SettingsPage::DisplayRow> active_tab_rows() const;
  EngineSettingsStepResult execute_confirm();
  EngineSettingsStepResult execute_close_and_save();
  EngineSettingsStepResult reset_selected_row();

  SettingsPage page_;
  bool perf_overlay_open_ = false;
  std::string notice_;
};

}  // namespace carview
