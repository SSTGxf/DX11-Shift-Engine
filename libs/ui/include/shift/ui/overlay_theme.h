// Per-game engine overlay theme palettes & typography roles (UI-26).
// Headless C++20 with zero Vulkan, SDL, or game-specific runtime dependencies.
// Colours are packed sRGB 0xAARRGGBB matching carview::ui::rgba.
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <string_view>

#include "shift/ui/backdrop_calibration.h"
#include "shift/ui/text_markup.h"

namespace shift::ui {

enum class OverlayFontRole : uint8_t {
  kTitle = 0,
  kHeading = 1,
  kBody = 2,
  kMono = 3,
  kCaption = 4,
};

struct OverlayTypographyRole {
  OverlayFontRole role = OverlayFontRole::kBody;
  float size_720p = 13.0f;
  float weight = 0.11f;
  float slant = 0.0f;
  bool uppercase = false;
};

struct EngineOverlayTheme {
  std::string game_id;
  std::string display_name;

  // Packed 0xAARRGGBB sRGB palette.
  uint32_t accent = 0xFFF90064u;
  uint32_t accent_secondary = 0xFFDAFF00u;
  uint32_t surface = 0xEB212121u;
  uint32_t surface_alt = 0xE026282Eu;
  uint32_t surface_header = 0xF00E0E0Eu;
  uint32_t border = 0x2EFFFFFFu;
  uint32_t text_primary = 0xFFF8F9FCu;
  uint32_t text_secondary = 0xFFAEB4C0u;
  uint32_t text_on_accent = 0xFFF8F9FCu;
  uint32_t status_ok = 0xFF46DC6Eu;
  uint32_t status_warn = 0xFFFFB81Cu;
  uint32_t status_err = 0xFFEC342Cu;
  uint32_t status_info = 0xFF2C8CE8u;

  // Visual chrome traits.
  float corner_radius_720p = 2.0f;
  float panel_tilt_rad = 0.0f;
  bool frosted_glass = false;
  bool use_fh1_dirt_masks = false;

  // Typography hierarchy.
  OverlayTypographyRole title_font{OverlayFontRole::kTitle, 26.0f, 0.13f, 0.0f, true};
  OverlayTypographyRole heading_font{OverlayFontRole::kHeading, 13.0f, 0.12f, 0.0f, true};
  OverlayTypographyRole body_font{OverlayFontRole::kBody, 11.5f, 0.11f, 0.0f, false};
  OverlayTypographyRole mono_font{OverlayFontRole::kMono, 10.5f, 0.11f, 0.0f, false};
  OverlayTypographyRole caption_font{OverlayFontRole::kCaption, 9.5f, 0.10f, 0.0f, false};
};

// Returns the curated overlay theme for "fh1", "fh2", "fm3", "fm4", or "demo_arcade"
// (case-insensitive). Unknown identifiers fall back to the neutral "demo_arcade" theme.
EngineOverlayTheme engine_overlay_theme(std::string_view game_id);

// Lists all 5 canonical game identifiers with dedicated overlay themes.
std::array<std::string_view, 5> supported_overlay_theme_games();

// Resolves the per-title backdrop blur profile for an overlay kind.
BackdropBlurProfile engine_overlay_backdrop(std::string_view game_id, BackdropOverlayKind kind);

// Computes the linear scRGB scale factor for UI paper-white calibration.
float engine_overlay_hdr_scale(float paper_white_nits);

// Parses Forza rich .str markup (color/font/size tags and controller prompts)
// for rendering inside an overlay panel.
RichTextDocument format_overlay_rich_text(std::string_view raw, PromptGlyphFamily family = PromptGlyphFamily::kXbox360,
                                          uint32_t default_rgba = 0xFFFFFFFFu);

}  // namespace shift::ui
