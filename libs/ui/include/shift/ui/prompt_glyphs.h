// Unified cross-title controller/keyboard/touch prompt glyph mapper (UI-27).
// Resolves canonical button tokens across 5 device families (Xbox 360, PlayStation,
// Steam Deck, Keyboard, Touch) and 4 Forza titles (FH1, FH2, FM3, FM4), with
// dynamic user keyboard rebind overrides.
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>

namespace shift::ui {

enum class PromptFamily : uint8_t {
  kXbox360 = 0,
  kPlayStation = 1,
  kSteamDeck = 2,
  kKeyboard = 3,
  kTouch = 4,
};

enum class PromptToken : uint8_t {
  kA = 0,
  kB = 1,
  kX = 2,
  kY = 3,
  kLB = 4,
  kRB = 5,
  kLT = 6,
  kRT = 7,
  kLS = 8,
  kRS = 9,
  kStart = 10,
  kBack = 11,
  kDpadUp = 12,
  kDpadDown = 13,
  kDpadLeft = 14,
  kDpadRight = 15,
  kUnknown = 16,
};

struct PromptGlyph {
  PromptToken token = PromptToken::kUnknown;
  std::string canonical;       // canonical token name, e.g. "A", "LB", "DPAD_UP"
  std::string label;           // display glyph/keycap text, e.g. "A", "CROSS", "ENTER", "TAP"
  std::string bracketed;       // inline prompt form, e.g. "[A]", "[CROSS]", "[ENTER]"
  std::string texture_key;     // title & family-resolved icon atlas key
  uint32_t accent_argb = 0xFFFFFFFFu;  // 0xAARRGGBB face/badge tint
  bool is_wide = false;        // true for bumpers, triggers, keycaps, or multi-char touch badges
};

class PromptGlyphMapper {
 public:
  static PromptToken parse_token(std::string_view token);
  static std::string_view canonical_name(PromptToken token);
  static const std::array<PromptToken, 16>& all_tokens();
  static std::array<std::string_view, 4> supported_titles();
  static std::array<PromptFamily, 5> all_families();

  // Installs or replaces a user keyboard binding override for a canonical token
  // (e.g. set_keyboard_binding("A", "SPACE") or set_keyboard_binding("RT", "UP")).
  void set_keyboard_binding(std::string_view token, std::string key_label);
  void set_keyboard_binding(PromptToken token, std::string key_label);
  void clear_keyboard_bindings();
  bool has_keyboard_binding(PromptToken token) const;

  // Resolves a canonical prompt token into its display label, texture key, and badge tint
  // for the given device family and title ("fh1", "fh2", "fm3", "fm4").
  PromptGlyph resolve(std::string_view token, PromptFamily family, std::string_view title_id = "fh1") const;
  PromptGlyph resolve(PromptToken token, PromptFamily family, std::string_view title_id = "fh1") const;

  // Convenience formatter: e.g. "[CROSS] SELECT" or "[SPACE] SELECT".
  std::string format_prompt(std::string_view token, std::string_view action_label, PromptFamily family,
                            std::string_view title_id = "fh1") const;

 private:
  std::unordered_map<uint8_t, std::string> kb_overrides_;
};

}  // namespace shift::ui
