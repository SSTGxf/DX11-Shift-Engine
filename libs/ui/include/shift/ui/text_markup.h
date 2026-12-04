// Multi-title UI4 typography, rich .str text markup, FBF v1007 text effects,
// inline controller prompt icons, and CJK bitmap font (.abc/.sbm) support
// (UI-10, UI-11, UI-12).
#pragma once

#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace shift::ui {

enum class PromptGlyphFamily : uint8_t {
  kXbox360 = 0,
  kPlayStation,
  kSteamDeck,
  kKeyboard,
};

enum class VerticalAlign : uint8_t {
  kTop = 0,
  kMiddle,
  kBottom,
};

// FBF v1007+ text effect block (drop shadow RGBA + offset + outline/glow).
struct TextEffectStyle {
  bool enable_shadow = false;
  uint32_t shadow_rgba = 0x000000B0u;
  float shadow_offset_x = 1.5f;
  float shadow_offset_y = 1.5f;
  bool enable_outline = false;
  uint32_t outline_rgba = 0x000000FFu;
  float outline_px = 1.0f;
  float tracking_px = 0.0f;   // text_spacing[1]
  float leading_scale = 1.2f; // text_spacing[0]
};

struct RichTextSpan {
  std::string text;
  uint32_t color_rgba = 0xFFFFFFFFu;
  float size_scale = 1.0f;
  std::string font_name;
  bool is_prompt_glyph = false;
  std::string prompt_token;  // canonical button token (e.g. "BTN_A", "BTN_RT")
  std::string prompt_label;  // platform-mapped glyph/label (e.g. "[A]", "[CROSS]", "[ENTER]")
};

struct RichTextDocument {
  std::vector<RichTextSpan> spans;
  std::string plain_text;
  int unbalanced_tags = 0;
  int prompt_glyph_count = 0;
};

struct WrappedTextLine {
  std::string text;
  float width_px = 0.0f;
  float y_offset_px = 0.0f;
};

// Maps a Forza .str controller prompt token (e.g. "A", "B", "LB", "RT", "START", "DPAD")
// to a platform-specific display glyph/label for Xbox 360, PlayStation, Steam Deck, or Keyboard.
std::string map_prompt_glyph(std::string_view token, PromptGlyphFamily family);

// Parses Forza .str rich text markup:
// - Argument substitution: {0}..{9}
// - Colour tags: {colour=#RRGGBB} / {color=#RRGGBBAA} / <color=#RRGGBB> ... {/colour} / </color>
// - Font/size tags: {font=Name} / {size=1.2} ... {/font} / {/size}
// - Inline controller prompt glyphs: {A}, {B}, {X}, {Y}, {LB}, {RB}, {LT}, {RT}, {START}, {BACK}, {DPAD},
//   or <img src="btn_a"/> style tags.
RichTextDocument parse_rich_str_markup(std::string_view raw, std::span<const std::string> args = {},
                                       PromptGlyphFamily family = PromptGlyphFamily::kXbox360,
                                       uint32_t default_rgba = 0xFFFFFFFFu);

// Word-wraps text cleanly within `max_width_px`, honoring tracking/leading and vertical alignment
// inside `box_height_px` (using `advance_px_per_char` or UTF-8 glyph width estimation).
std::vector<WrappedTextLine> wrap_rich_text(std::string_view plain_utf8, float max_width_px, float box_height_px,
                                            float font_size_px, const TextEffectStyle& style = {},
                                            VerticalAlign valign = VerticalAlign::kTop);

// Decodes UTF-8 into Unicode codepoints (handling Latin, Cyrillic, Greek, Polish, and CJK).
std::vector<uint32_t> decode_utf8_codepoints(std::string_view utf8);

// Clean-room CJK / extended bitmap font descriptor (.abc / .sbm) metrics table (UI-12).
struct BitmapGlyphMetric {
  uint32_t codepoint = 0;
  uint16_t u0 = 0, v0 = 0, u1 = 0, v1 = 0;
  float advance_px = 16.0f;
  float bearing_x = 0.0f;
  float bearing_y = 0.0f;
  uint8_t page = 0;
};

class BitmapFontTable {
 public:
  void clear();
  void add_glyph(const BitmapGlyphMetric& g);
  const BitmapGlyphMetric* find(uint32_t codepoint) const;
  size_t glyph_count() const { return glyphs_.size(); }
  // Loads a compact binary glyph descriptor table ("SBM1" synthetic or raw .abc glyph records).
  bool load_from_bytes(std::span<const uint8_t> bytes, std::string* error = nullptr);
  // Measures pixel width of a UTF-8 string and returns missing-glyph count.
  float measure_utf8(std::string_view utf8, float tracking_px, int* missing_out = nullptr) const;

 private:
  std::unordered_map<uint32_t, BitmapGlyphMetric> glyphs_;
};

}  // namespace shift::ui
