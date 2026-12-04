// Per-game skinned Shift Engine overlay UI primitives (UI-26).
// Backs engine-owned overlays (F3 Perf, F6 Mods, Saves & Sync, F10 Trainer,
// Camera Editor) with a consistent, crisp theme automatically skinned per active
// cartridge (FH1 hot-pink charcoal, FH2 coral/cyan frosted glass, FM3 crimson/silver,
// FM4 slate/red-orange, Demo Arcade neon cyan) via shift::ui::EngineOverlayTheme.
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "shift/ui/overlay_theme.h"
#include "shift/ui/prompt_glyphs.h"
#include "ui.h"

namespace carview::overlay_ui {

// Optional texture lookup callback (e.g. carview::ui4::texture) so FH1-skinned
// overlays can blend authentic dirt-mask chrome when loaded, without coupling
// engine_overlay_ui to ui4_chrome at link time.
using SurfaceTextureFn = bool (*)(const std::string& path, std::array<float, 4>& uv);

// Active game selection & theme query (defaults to "fh1").
void set_active_game(std::string_view game_id);
std::string_view active_game();
const shift::ui::EngineOverlayTheme& theme();

// Active prompt glyph device family & shared mapper (UI-27).
void set_prompt_family(shift::ui::PromptFamily family);
shift::ui::PromptFamily prompt_family();
shift::ui::PromptGlyphMapper& prompt_mapper();

// Typography helper converting an OverlayFontRole + scale into carview::ui::TextStyle.
ui::TextStyle text_style(shift::ui::OverlayFontRole role, float scale, uint32_t color_override = 0,
                         ui::Align align = ui::Align::kLeft, float size_override_720p = 0.0f);
void fit_text(std::string_view text, ui::TextStyle& ts, float max_width, float min_size);

// Core Shift Engine overlay primitives backed by carview::ui::List & EngineOverlayTheme.
void panel(ui::List& l, float x0, float y0, float x1, float y1, float s, uint32_t left_accent = 0,
           uint32_t top_accent = 0, uint32_t bg_override = 0, SurfaceTextureFn tex_fn = nullptr);

void header(ui::List& l, float x0, float y0, float x1, float y1, float s, std::string_view title,
            std::string_view right_label = {}, uint32_t accent_override = 0);

void tab_bar(ui::List& l, float x0, float y0, float x1, float s, const std::vector<std::string>& tabs, int active_idx,
             bool show_bumpers = true, shift::ui::PromptFamily family = prompt_family());

struct RowParams {
  std::string index_label;
  std::string label;
  std::string subtitle;
  std::string value;
  uint32_t value_color = 0;       // 0 = theme text_primary
  uint32_t row_accent = 0;        // 0 = theme accent when selected
  bool selected = false;
  bool arrows = false;
  bool has_checkbox = false;
  bool checked = false;
  uint32_t checkbox_color = 0;    // 0 = theme status_ok
  bool has_slider = false;
  float slider_norm = 0.0f;       // 0..1
  uint32_t slider_color = 0;      // 0 = theme accent_secondary / accent
  std::string badge_tag;
  uint32_t badge_color = 0;       // 0 = theme status_warn
};

void row(ui::List& l, float x0, float y0, float x1, float y1, float s, const RowParams& params, int hit_index = -1,
         SurfaceTextureFn tex_fn = nullptr);

void slider(ui::List& l, float x0, float y0, float x1, float y1, float norm, float s, bool focused = false,
            uint32_t fill_override = 0);

float badge(ui::List& l, float x0, float y0, float h, float s, std::string_view text, uint32_t bg_color,
            uint32_t fg_color = 0, bool align_right = false);

struct PromptItem {
  std::string button;  // canonical token: "A", "B", "X", "Y", "LB", "RB", "DPAD_LR", etc.
  std::string label;
};

void prompt_bar(ui::List& l, const std::vector<PromptItem>& items, float screen_w, float screen_h,
                float left_x_canvas = 56.0f, shift::ui::PromptFamily family = prompt_family());

// Unified two-column overlay blade specification (used by Mods, Saves & Sync, Trainer).
struct DetailKv {
  std::string key;
  std::string value;
  uint32_t value_color = 0;
};

struct BladeSpec {
  std::string title;
  std::string eyebrow;
  std::string status_kicker;
  std::string status_value;
  std::string status_tag;
  uint32_t status_color = 0;

  std::vector<std::string> tabs;
  int active_tab = 0;
  bool show_tab_bumpers = true;

  std::string list_header;
  std::string list_header_right;
  std::string empty_message;
  std::vector<RowParams> rows;
  int selected_index = 0;
  int max_visible = 9;

  std::string detail_header;
  std::string detail_title;
  uint32_t detail_title_color = 0;
  std::vector<std::string> detail_paragraphs;
  std::vector<DetailKv> detail_kvs;
  std::string detail_footer;
  std::string notice;

  std::vector<PromptItem> prompts;
  SurfaceTextureFn surface_texture = nullptr;
  shift::ui::PromptFamily prompt_family_override = shift::ui::PromptFamily::kXbox360;
  bool use_prompt_family_override = false;
};

void blade_screen(ui::List& l, float screen_w, float screen_h, const BladeSpec& spec);

}  // namespace carview::overlay_ui
