#include "shift/ui/prompt_glyphs.h"

#include <cctype>
#include <utility>

namespace shift::ui {
namespace {

std::string upper_ascii(std::string_view s) {
  std::string out(s);
  for (char& c : out) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
  return out;
}

std::string lower_ascii(std::string_view s) {
  std::string out(s);
  for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return out;
}

constexpr uint32_t argb(uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255u) {
  return (uint32_t(a) << 24) | (uint32_t(r) << 16) | (uint32_t(g) << 8) | uint32_t(b);
}

std::string_view default_label_for(PromptToken tok, PromptFamily family) {
  switch (family) {
    case PromptFamily::kXbox360:
      switch (tok) {
        case PromptToken::kA: return "A";
        case PromptToken::kB: return "B";
        case PromptToken::kX: return "X";
        case PromptToken::kY: return "Y";
        case PromptToken::kLB: return "LB";
        case PromptToken::kRB: return "RB";
        case PromptToken::kLT: return "LT";
        case PromptToken::kRT: return "RT";
        case PromptToken::kLS: return "LS";
        case PromptToken::kRS: return "RS";
        case PromptToken::kStart: return "START";
        case PromptToken::kBack: return "BACK";
        case PromptToken::kDpadUp: return "D-UP";
        case PromptToken::kDpadDown: return "D-DOWN";
        case PromptToken::kDpadLeft: return "D-LEFT";
        case PromptToken::kDpadRight: return "D-RIGHT";
        case PromptToken::kUnknown: break;
      }
      break;
    case PromptFamily::kPlayStation:
      switch (tok) {
        case PromptToken::kA: return "CROSS";
        case PromptToken::kB: return "CIRCLE";
        case PromptToken::kX: return "SQUARE";
        case PromptToken::kY: return "TRIANGLE";
        case PromptToken::kLB: return "L1";
        case PromptToken::kRB: return "R1";
        case PromptToken::kLT: return "L2";
        case PromptToken::kRT: return "R2";
        case PromptToken::kLS: return "L3";
        case PromptToken::kRS: return "R3";
        case PromptToken::kStart: return "OPTIONS";
        case PromptToken::kBack: return "SHARE";
        case PromptToken::kDpadUp: return "D-UP";
        case PromptToken::kDpadDown: return "D-DOWN";
        case PromptToken::kDpadLeft: return "D-LEFT";
        case PromptToken::kDpadRight: return "D-RIGHT";
        case PromptToken::kUnknown: break;
      }
      break;
    case PromptFamily::kSteamDeck:
      switch (tok) {
        case PromptToken::kA: return "A";
        case PromptToken::kB: return "B";
        case PromptToken::kX: return "X";
        case PromptToken::kY: return "Y";
        case PromptToken::kLB: return "L1";
        case PromptToken::kRB: return "R1";
        case PromptToken::kLT: return "L2";
        case PromptToken::kRT: return "R2";
        case PromptToken::kLS: return "L3";
        case PromptToken::kRS: return "R3";
        case PromptToken::kStart: return "MENU";
        case PromptToken::kBack: return "VIEW";
        case PromptToken::kDpadUp: return "D-UP";
        case PromptToken::kDpadDown: return "D-DOWN";
        case PromptToken::kDpadLeft: return "D-LEFT";
        case PromptToken::kDpadRight: return "D-RIGHT";
        case PromptToken::kUnknown: break;
      }
      break;
    case PromptFamily::kKeyboard:
      switch (tok) {
        case PromptToken::kA: return "ENTER";
        case PromptToken::kB: return "ESC";
        case PromptToken::kX: return "X";
        case PromptToken::kY: return "Y";
        case PromptToken::kLB: return "Q";
        case PromptToken::kRB: return "E";
        case PromptToken::kLT: return "S";
        case PromptToken::kRT: return "W";
        case PromptToken::kLS: return "LSHIFT";
        case PromptToken::kRS: return "C";
        case PromptToken::kStart: return "TAB";
        case PromptToken::kBack: return "M";
        case PromptToken::kDpadUp: return "UP";
        case PromptToken::kDpadDown: return "DOWN";
        case PromptToken::kDpadLeft: return "LEFT";
        case PromptToken::kDpadRight: return "RIGHT";
        case PromptToken::kUnknown: break;
      }
      break;
    case PromptFamily::kTouch:
      switch (tok) {
        case PromptToken::kA: return "TAP";
        case PromptToken::kB: return "BACK";
        case PromptToken::kX: return "ACT";
        case PromptToken::kY: return "ALT";
        case PromptToken::kLB: return "PREV";
        case PromptToken::kRB: return "NEXT";
        case PromptToken::kLT: return "BRK";
        case PromptToken::kRT: return "GAS";
        case PromptToken::kLS: return "STR";
        case PromptToken::kRS: return "CAM";
        case PromptToken::kStart: return "PAUSE";
        case PromptToken::kBack: return "MAP";
        case PromptToken::kDpadUp: return "UP";
        case PromptToken::kDpadDown: return "DOWN";
        case PromptToken::kDpadLeft: return "LEFT";
        case PromptToken::kDpadRight: return "RIGHT";
        case PromptToken::kUnknown: break;
      }
      break;
  }
  return "?";
}

uint32_t accent_for(PromptToken tok, PromptFamily family) {
  if (family == PromptFamily::kXbox360 || family == PromptFamily::kSteamDeck) {
    switch (tok) {
      case PromptToken::kA: return argb(0x46, 0xDC, 0x6E);
      case PromptToken::kB: return argb(0xEC, 0x34, 0x2C);
      case PromptToken::kX: return argb(0x2C, 0x8C, 0xE8);
      case PromptToken::kY: return argb(0xFF, 0xC8, 0x28);
      default: return argb(0xD8, 0xDC, 0xE4);
    }
  }
  if (family == PromptFamily::kPlayStation) {
    switch (tok) {
      case PromptToken::kA: return argb(0x6E, 0xA8, 0xFF);  // Cross (blue)
      case PromptToken::kB: return argb(0xF0, 0x56, 0x56);  // Circle (red/coral)
      case PromptToken::kX: return argb(0xE8, 0x7A, 0xC8);  // Square (pink)
      case PromptToken::kY: return argb(0x44, 0xD4, 0x9C);  // Triangle (teal-green)
      default: return argb(0xD8, 0xDC, 0xE4);
    }
  }
  if (family == PromptFamily::kTouch) {
    switch (tok) {
      case PromptToken::kA: return argb(0x36, 0xD2, 0xB8);
      case PromptToken::kB: return argb(0xF0, 0x64, 0x58);
      case PromptToken::kRT: return argb(0x46, 0xDC, 0x6E);
      case PromptToken::kLT: return argb(0xEC, 0x34, 0x2C);
      default: return argb(0xC8, 0xD8, 0xEC);
    }
  }
  // Keyboard keycap tint.
  return argb(0xE8, 0xEC, 0xF4);
}

std::string_view title_xbox_prefix(std::string_view title_lower) {
  if (title_lower == "fh1") return "CONTROLLER/BUTTON_";
  if (title_lower == "fh2") return "UI/CONTROLLER/FH2_";
  if (title_lower == "fm3") return "COMMON/BUTTONS/FM3_";
  if (title_lower == "fm4") return "COMMON/BUTTONS/FM4_";
  return "UI/PROMPTS/XBOX_";
}

std::string build_texture_key(PromptToken tok, PromptFamily family, std::string_view title_id) {
  const std::string title = lower_ascii(title_id);
  const std::string_view canon = PromptGlyphMapper::canonical_name(tok);
  if (family == PromptFamily::kXbox360) {
    if (title == "fh1") {
      if (tok == PromptToken::kDpadUp || tok == PromptToken::kDpadDown || tok == PromptToken::kDpadLeft ||
          tok == PromptToken::kDpadRight) {
        return std::string("CONTROLLER/") + std::string(canon);
      }
      return std::string("CONTROLLER/BUTTON_") + std::string(canon);
    }
    return std::string(title_xbox_prefix(title)) + std::string(canon);
  }
  const char* fam_tag = (family == PromptFamily::kPlayStation) ? "PS"
                        : (family == PromptFamily::kSteamDeck) ? "DECK"
                        : (family == PromptFamily::kKeyboard)  ? "KB"
                                                               : "TOUCH";
  const std::string tprefix = title.empty() ? std::string("generic") : title;
  return "PROMPTS/" + tprefix + "/" + fam_tag + "_" + std::string(canon);
}

}  // namespace

PromptToken PromptGlyphMapper::parse_token(std::string_view token) {
  std::string up = upper_ascii(token);
  if (up.rfind("BTN_", 0) == 0) up.erase(0, 4);
  if (up == "A" || up == "ACCEPT" || up == "CROSS") return PromptToken::kA;
  if (up == "B" || up == "CANCEL" || up == "CIRCLE") return PromptToken::kB;
  if (up == "X" || up == "SQUARE") return PromptToken::kX;
  if (up == "Y" || up == "TRIANGLE") return PromptToken::kY;
  if (up == "LB" || up == "L1") return PromptToken::kLB;
  if (up == "RB" || up == "R1") return PromptToken::kRB;
  if (up == "LT" || up == "L2") return PromptToken::kLT;
  if (up == "RT" || up == "R2") return PromptToken::kRT;
  if (up == "LS" || up == "L3" || up == "LSTICK") return PromptToken::kLS;
  if (up == "RS" || up == "R3" || up == "RSTICK") return PromptToken::kRS;
  if (up == "START" || up == "MENU" || up == "OPTIONS") return PromptToken::kStart;
  if (up == "BACK" || up == "VIEW" || up == "SELECT" || up == "SHARE") return PromptToken::kBack;
  if (up == "DPAD_UP" || up == "D_UP" || up == "UP") return PromptToken::kDpadUp;
  if (up == "DPAD_DOWN" || up == "D_DOWN" || up == "DOWN") return PromptToken::kDpadDown;
  if (up == "DPAD_LEFT" || up == "D_LEFT" || up == "LEFT" || up == "DPAD_LR") return PromptToken::kDpadLeft;
  if (up == "DPAD_RIGHT" || up == "D_RIGHT" || up == "RIGHT") return PromptToken::kDpadRight;
  return PromptToken::kUnknown;
}

std::string_view PromptGlyphMapper::canonical_name(PromptToken token) {
  switch (token) {
    case PromptToken::kA: return "A";
    case PromptToken::kB: return "B";
    case PromptToken::kX: return "X";
    case PromptToken::kY: return "Y";
    case PromptToken::kLB: return "LB";
    case PromptToken::kRB: return "RB";
    case PromptToken::kLT: return "LT";
    case PromptToken::kRT: return "RT";
    case PromptToken::kLS: return "LS";
    case PromptToken::kRS: return "RS";
    case PromptToken::kStart: return "START";
    case PromptToken::kBack: return "BACK";
    case PromptToken::kDpadUp: return "DPAD_UP";
    case PromptToken::kDpadDown: return "DPAD_DOWN";
    case PromptToken::kDpadLeft: return "DPAD_LEFT";
    case PromptToken::kDpadRight: return "DPAD_RIGHT";
    case PromptToken::kUnknown: break;
  }
  return "UNKNOWN";
}

const std::array<PromptToken, 16>& PromptGlyphMapper::all_tokens() {
  static constexpr std::array<PromptToken, 16> kTokens{
      PromptToken::kA,        PromptToken::kB,         PromptToken::kX,        PromptToken::kY,
      PromptToken::kLB,       PromptToken::kRB,        PromptToken::kLT,       PromptToken::kRT,
      PromptToken::kLS,       PromptToken::kRS,        PromptToken::kStart,    PromptToken::kBack,
      PromptToken::kDpadUp,   PromptToken::kDpadDown,  PromptToken::kDpadLeft, PromptToken::kDpadRight,
  };
  return kTokens;
}

std::array<std::string_view, 4> PromptGlyphMapper::supported_titles() {
  return {"fh1", "fh2", "fm3", "fm4"};
}

std::array<PromptFamily, 5> PromptGlyphMapper::all_families() {
  return {
      PromptFamily::kXbox360,
      PromptFamily::kPlayStation,
      PromptFamily::kSteamDeck,
      PromptFamily::kKeyboard,
      PromptFamily::kTouch,
  };
}

void PromptGlyphMapper::set_keyboard_binding(std::string_view token, std::string key_label) {
  set_keyboard_binding(parse_token(token), std::move(key_label));
}

void PromptGlyphMapper::set_keyboard_binding(PromptToken token, std::string key_label) {
  if (token == PromptToken::kUnknown) return;
  if (key_label.empty()) {
    kb_overrides_.erase(static_cast<uint8_t>(token));
  } else {
    kb_overrides_[static_cast<uint8_t>(token)] = upper_ascii(key_label);
  }
}

void PromptGlyphMapper::clear_keyboard_bindings() { kb_overrides_.clear(); }

bool PromptGlyphMapper::has_keyboard_binding(PromptToken token) const {
  return kb_overrides_.find(static_cast<uint8_t>(token)) != kb_overrides_.end();
}

PromptGlyph PromptGlyphMapper::resolve(std::string_view token, PromptFamily family, std::string_view title_id) const {
  const PromptToken tok = parse_token(token);
  if (tok == PromptToken::kUnknown) {
    PromptGlyph g{};
    g.token = PromptToken::kUnknown;
    g.canonical = upper_ascii(token);
    g.label = g.canonical.empty() ? "?" : g.canonical;
    g.bracketed = "[" + g.label + "]";
    g.accent_argb = argb(0xD8, 0xDC, 0xE4);
    g.is_wide = g.label.size() > 1;
    return g;
  }
  return resolve(tok, family, title_id);
}

PromptGlyph PromptGlyphMapper::resolve(PromptToken token, PromptFamily family, std::string_view title_id) const {
  PromptGlyph g{};
  g.token = token;
  g.canonical = std::string(canonical_name(token));

  if (family == PromptFamily::kKeyboard) {
    if (auto it = kb_overrides_.find(static_cast<uint8_t>(token)); it != kb_overrides_.end()) {
      g.label = it->second;
    } else {
      g.label = std::string(default_label_for(token, family));
    }
  } else {
    g.label = std::string(default_label_for(token, family));
  }

  g.bracketed = "[" + g.label + "]";
  g.texture_key = build_texture_key(token, family, title_id);
  g.accent_argb = accent_for(token, family);
  g.is_wide = (g.label.size() > 1) || (family == PromptFamily::kKeyboard) || (family == PromptFamily::kTouch);
  return g;
}

std::string PromptGlyphMapper::format_prompt(std::string_view token, std::string_view action_label,
                                             PromptFamily family, std::string_view title_id) const {
  const PromptGlyph g = resolve(token, family, title_id);
  if (action_label.empty()) return g.bracketed;
  return g.bracketed + " " + std::string(action_label);
}

}  // namespace shift::ui
