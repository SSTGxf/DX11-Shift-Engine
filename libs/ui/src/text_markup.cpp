#include "shift/ui/text_markup.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>

namespace shift::ui {
namespace {

std::string upper_ascii(std::string_view s) {
  std::string out(s);
  for (char& c : out) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
  return out;
}

bool parse_hex_color(std::string_view val, uint32_t& rgba_out) {
  if (!val.empty() && val.front() == '#') val.remove_prefix(1);
  if (val.size() >= 2 && val[0] == '0' && (val[1] == 'x' || val[1] == 'X')) val.remove_prefix(2);
  if (val.size() != 6 && val.size() != 8) return false;
  uint32_t v = 0;
  for (char c : val) {
    uint32_t nib = 0;
    if (c >= '0' && c <= '9') nib = static_cast<uint32_t>(c - '0');
    else if (c >= 'a' && c <= 'f') nib = static_cast<uint32_t>(10 + c - 'a');
    else if (c >= 'A' && c <= 'F') nib = static_cast<uint32_t>(10 + c - 'A');
    else return false;
    v = (v << 4) | nib;
  }
  rgba_out = (val.size() == 6) ? ((v << 8) | 0xFFu) : v;
  return true;
}

bool is_known_prompt_token(std::string_view up) {
  return up == "A" || up == "B" || up == "X" || up == "Y" || up == "LB" || up == "RB" || up == "LT" || up == "RT" ||
         up == "LS" || up == "RS" || up == "START" || up == "BACK" || up == "DPAD" || up == "BTN_A" || up == "BTN_B" ||
         up == "BTN_X" || up == "BTN_Y" || up == "BTN_LB" || up == "BTN_RB" || up == "BTN_LT" || up == "BTN_RT";
}

uint16_t read_u16_le(const uint8_t* p) { return static_cast<uint16_t>(uint16_t(p[0]) | (uint16_t(p[1]) << 8)); }
uint32_t read_u32_le(const uint8_t* p) {
  return uint32_t(p[0]) | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
}

bool is_cjk_codepoint(uint32_t cp) {
  return (cp >= 0x3000u && cp <= 0x9FFFu) || (cp >= 0xAC00u && cp <= 0xD7AFu) || (cp >= 0xFF00u && cp <= 0xFFEFu);
}

}  // namespace

std::string map_prompt_glyph(std::string_view token, PromptGlyphFamily family) {
  std::string up = upper_ascii(token);
  if (up.rfind("BTN_", 0) == 0) up.erase(0, 4);

  switch (family) {
    case PromptGlyphFamily::kPlayStation:
      if (up == "A") return "[CROSS]";
      if (up == "B") return "[CIRCLE]";
      if (up == "X") return "[SQUARE]";
      if (up == "Y") return "[TRIANGLE]";
      if (up == "LB") return "[L1]";
      if (up == "RB") return "[R1]";
      if (up == "LT") return "[L2]";
      if (up == "RT") return "[R2]";
      if (up == "START") return "[OPTIONS]";
      if (up == "BACK") return "[SHARE]";
      break;
    case PromptGlyphFamily::kKeyboard:
      if (up == "A") return "[ENTER]";
      if (up == "B") return "[ESC]";
      if (up == "X") return "[X]";
      if (up == "Y") return "[Y]";
      if (up == "LB") return "[Q]";
      if (up == "RB") return "[E]";
      if (up == "LT") return "[S]";
      if (up == "RT") return "[W]";
      if (up == "START") return "[TAB]";
      if (up == "BACK") return "[M]";
      break;
    case PromptGlyphFamily::kSteamDeck:
      if (up == "LB") return "[L1]";
      if (up == "RB") return "[R1]";
      if (up == "LT") return "[L2]";
      if (up == "RT") return "[R2]";
      if (up == "START") return "[MENU]";
      if (up == "BACK") return "[VIEW]";
      break;
    case PromptGlyphFamily::kXbox360:
    default:
      break;
  }
  return "[" + up + "]";
}

RichTextDocument parse_rich_str_markup(std::string_view raw, std::span<const std::string> args,
                                       PromptGlyphFamily family, uint32_t default_rgba) {
  RichTextDocument doc{};
  std::vector<uint32_t> color_stack{default_rgba};
  std::vector<float> size_stack{1.0f};
  std::vector<std::string> font_stack{""};

  std::string cur_text;
  auto flush_text = [&]() {
    if (cur_text.empty()) return;
    RichTextSpan sp{};
    sp.text = cur_text;
    sp.color_rgba = color_stack.back();
    sp.size_scale = size_stack.back();
    sp.font_name = font_stack.back();
    doc.spans.push_back(std::move(sp));
    doc.plain_text += cur_text;
    cur_text.clear();
  };

  size_t i = 0;
  while (i < raw.size()) {
    const char c = raw[i];
    if (c == '{' || c == '<') {
      const char close_ch = (c == '{') ? '}' : '>';
      const size_t end = raw.find(close_ch, i + 1);
      if (end != std::string_view::npos && end > i + 1) {
        const std::string_view inner = raw.substr(i + 1, end - i - 1);
        const std::string up = upper_ascii(inner);

        // 1. Positional argument {0}..{9}.
        if (c == '{' && inner.size() == 1 && inner[0] >= '0' && inner[0] <= '9') {
          const size_t idx = static_cast<size_t>(inner[0] - '0');
          if (idx < args.size()) cur_text += args[idx];
          i = end + 1;
          continue;
        }
        // 2. Colour open tag.
        if (up.rfind("COLOUR=", 0) == 0 || up.rfind("COLOR=", 0) == 0) {
          const size_t eq = inner.find('=');
          uint32_t col = color_stack.back();
          if (parse_hex_color(inner.substr(eq + 1), col)) {
            flush_text();
            color_stack.push_back(col);
            i = end + 1;
            continue;
          }
        }
        if (up == "/COLOUR" || up == "/COLOR") {
          flush_text();
          if (color_stack.size() > 1) color_stack.pop_back();
          else doc.unbalanced_tags++;
          i = end + 1;
          continue;
        }
        // 3. Font open/close tag.
        if (up.rfind("FONT=", 0) == 0) {
          flush_text();
          font_stack.push_back(std::string(inner.substr(5)));
          i = end + 1;
          continue;
        }
        if (up == "/FONT") {
          flush_text();
          if (font_stack.size() > 1) font_stack.pop_back();
          else doc.unbalanced_tags++;
          i = end + 1;
          continue;
        }
        // 4. Size open/close tag.
        if (up.rfind("SIZE=", 0) == 0) {
          flush_text();
          const float sc = std::clamp(std::strtof(std::string(inner.substr(5)).c_str(), nullptr), 0.35f, 4.0f);
          size_stack.push_back(sc > 0.0f ? sc : 1.0f);
          i = end + 1;
          continue;
        }
        if (up == "/SIZE") {
          flush_text();
          if (size_stack.size() > 1) size_stack.pop_back();
          else doc.unbalanced_tags++;
          i = end + 1;
          continue;
        }
        // 5. Inline controller prompt glyph {A}, {RT}, or <img src="btn_a"/>.
        std::string prompt_tok;
        if (c == '{' && is_known_prompt_token(up)) {
          prompt_tok = up;
        } else if (c == '<' && up.rfind("IMG ", 0) == 0) {
          const size_t pos = up.find("BTN_");
          if (pos != std::string::npos) {
            size_t e = pos;
            while (e < up.size() && (std::isalnum(static_cast<unsigned char>(up[e])) || up[e] == '_')) ++e;
            prompt_tok = up.substr(pos, e - pos);
          }
        }
        if (!prompt_tok.empty()) {
          flush_text();
          RichTextSpan gp{};
          gp.is_prompt_glyph = true;
          gp.prompt_token = prompt_tok;
          gp.prompt_label = map_prompt_glyph(prompt_tok, family);
          gp.text = gp.prompt_label;
          gp.color_rgba = color_stack.back();
          gp.size_scale = size_stack.back();
          gp.font_name = font_stack.back();
          doc.plain_text += gp.prompt_label;
          doc.spans.push_back(std::move(gp));
          doc.prompt_glyph_count++;
          i = end + 1;
          continue;
        }
      }
    }
    cur_text.push_back(c);
    ++i;
  }
  flush_text();
  if (color_stack.size() > 1) doc.unbalanced_tags += static_cast<int>(color_stack.size() - 1);
  if (font_stack.size() > 1) doc.unbalanced_tags += static_cast<int>(font_stack.size() - 1);
  if (size_stack.size() > 1) doc.unbalanced_tags += static_cast<int>(size_stack.size() - 1);
  return doc;
}

std::vector<uint32_t> decode_utf8_codepoints(std::string_view utf8) {
  std::vector<uint32_t> out;
  out.reserve(utf8.size());
  size_t i = 0;
  while (i < utf8.size()) {
    const uint8_t b0 = static_cast<uint8_t>(utf8[i]);
    if (b0 < 0x80u) {
      out.push_back(b0);
      ++i;
    } else if ((b0 & 0xE0u) == 0xC0u && i + 1 < utf8.size()) {
      const uint32_t cp = ((b0 & 0x1Fu) << 6) | (static_cast<uint8_t>(utf8[i + 1]) & 0x3Fu);
      out.push_back(cp);
      i += 2;
    } else if ((b0 & 0xF0u) == 0xE0u && i + 2 < utf8.size()) {
      const uint32_t cp = ((b0 & 0x0Fu) << 12) | ((static_cast<uint8_t>(utf8[i + 1]) & 0x3Fu) << 6) |
                          (static_cast<uint8_t>(utf8[i + 2]) & 0x3Fu);
      out.push_back(cp);
      i += 3;
    } else if ((b0 & 0xF8u) == 0xF0u && i + 3 < utf8.size()) {
      const uint32_t cp = ((b0 & 0x07u) << 18) | ((static_cast<uint8_t>(utf8[i + 1]) & 0x3Fu) << 12) |
                          ((static_cast<uint8_t>(utf8[i + 2]) & 0x3Fu) << 6) |
                          (static_cast<uint8_t>(utf8[i + 3]) & 0x3Fu);
      out.push_back(cp);
      i += 4;
    } else {
      out.push_back(0xFFFDu);
      ++i;
    }
  }
  return out;
}

std::vector<WrappedTextLine> wrap_rich_text(std::string_view plain_utf8, float max_width_px, float box_height_px,
                                            float font_size_px, const TextEffectStyle& style, VerticalAlign valign) {
  std::vector<WrappedTextLine> lines;
  const float char_w = std::max(4.0f, font_size_px * 0.56f);
  const float cjk_w = std::max(6.0f, font_size_px * 1.0f);
  const float line_h = std::max(8.0f, font_size_px * std::max(0.8f, style.leading_scale));
  const float limit = std::max(char_w * 2.0f, max_width_px);

  auto measure = [&](std::string_view s) {
    const auto cps = decode_utf8_codepoints(s);
    float w = 0.0f;
    for (size_t k = 0; k < cps.size(); ++k) {
      w += is_cjk_codepoint(cps[k]) ? cjk_w : char_w;
      if (k + 1 < cps.size()) w += style.tracking_px;
    }
    return w;
  };

  size_t pos = 0;
  while (pos <= plain_utf8.size()) {
    const size_t nl = plain_utf8.find('\n', pos);
    const std::string_view para = (nl == std::string_view::npos) ? plain_utf8.substr(pos) : plain_utf8.substr(pos, nl - pos);

    std::string cur;
    size_t wpos = 0;
    while (wpos < para.size()) {
      while (wpos < para.size() && para[wpos] == ' ') ++wpos;
      if (wpos >= para.size()) break;
      size_t wend = wpos;
      while (wend < para.size() && para[wend] != ' ') ++wend;
      const std::string_view word = para.substr(wpos, wend - wpos);
      const std::string cand = cur.empty() ? std::string(word) : (cur + " " + std::string(word));
      if (!cur.empty() && measure(cand) > limit) {
        lines.push_back(WrappedTextLine{cur, measure(cur), 0.0f});
        cur = std::string(word);
      } else {
        cur = cand;
      }
      wpos = wend;
    }
    if (!cur.empty() || para.empty()) {
      lines.push_back(WrappedTextLine{cur, measure(cur), 0.0f});
    }
    if (nl == std::string_view::npos) break;
    pos = nl + 1;
  }

  const float total_h = static_cast<float>(lines.size()) * line_h;
  float y0 = 0.0f;
  if (valign == VerticalAlign::kMiddle) y0 = std::max(0.0f, (box_height_px - total_h) * 0.5f);
  else if (valign == VerticalAlign::kBottom) y0 = std::max(0.0f, box_height_px - total_h);
  for (size_t k = 0; k < lines.size(); ++k) {
    lines[k].y_offset_px = y0 + static_cast<float>(k) * line_h;
  }
  return lines;
}

// ---------------------------------------------------------------------------
// BitmapFontTable (.abc / .sbm CJK font metrics)
// ---------------------------------------------------------------------------
void BitmapFontTable::clear() { glyphs_.clear(); }

void BitmapFontTable::add_glyph(const BitmapGlyphMetric& g) { glyphs_[g.codepoint] = g; }

const BitmapGlyphMetric* BitmapFontTable::find(uint32_t codepoint) const {
  auto it = glyphs_.find(codepoint);
  return (it != glyphs_.end()) ? &it->second : nullptr;
}

bool BitmapFontTable::load_from_bytes(std::span<const uint8_t> bytes, std::string* error) {
  glyphs_.clear();
  if (bytes.size() < 8) {
    if (error) *error = "bitmap font descriptor too small";
    return false;
  }
  if (std::memcmp(bytes.data(), "SBM1", 4) == 0) {
    const uint32_t count = read_u32_le(bytes.data() + 4);
    const size_t need = 8u + static_cast<size_t>(count) * 16u;
    if (bytes.size() < need) {
      if (error) *error = "truncated SBM1 table";
      return false;
    }
    for (uint32_t i = 0; i < count; ++i) {
      const uint8_t* p = bytes.data() + 8u + static_cast<size_t>(i) * 16u;
      BitmapGlyphMetric g{};
      g.codepoint = read_u32_le(p + 0);
      g.u0 = read_u16_le(p + 4);
      g.v0 = read_u16_le(p + 6);
      g.u1 = read_u16_le(p + 8);
      g.v1 = read_u16_le(p + 10);
      g.advance_px = static_cast<float>(read_u16_le(p + 12)) / 16.0f;
      g.page = p[14];
      glyphs_[g.codepoint] = g;
    }
    return true;
  }
  // Fallback raw .abc fixed-stride 12-byte glyph entries (codepoint u16, x/y/w/h u16, adv u16).
  if (bytes.size() >= 12 && (bytes.size() % 12u) == 0) {
    const size_t n = bytes.size() / 12u;
    for (size_t i = 0; i < n; ++i) {
      const uint8_t* p = bytes.data() + i * 12u;
      BitmapGlyphMetric g{};
      g.codepoint = read_u16_le(p + 0);
      g.u0 = read_u16_le(p + 2);
      g.v0 = read_u16_le(p + 4);
      g.u1 = static_cast<uint16_t>(g.u0 + read_u16_le(p + 6));
      g.v1 = static_cast<uint16_t>(g.v0 + read_u16_le(p + 8));
      g.advance_px = static_cast<float>(read_u16_le(p + 10));
      glyphs_[g.codepoint] = g;
    }
    return !glyphs_.empty();
  }
  if (error) *error = "unrecognized bitmap font descriptor";
  return false;
}

float BitmapFontTable::measure_utf8(std::string_view utf8, float tracking_px, int* missing_out) const {
  const auto cps = decode_utf8_codepoints(utf8);
  float w = 0.0f;
  int missing = 0;
  for (size_t i = 0; i < cps.size(); ++i) {
    if (const auto* g = find(cps[i])) {
      w += g->advance_px;
    } else {
      ++missing;
      w += is_cjk_codepoint(cps[i]) ? 16.0f : 8.0f;
    }
    if (i + 1 < cps.size()) w += tracking_px;
  }
  if (missing_out) *missing_out = missing;
  return w;
}

}  // namespace shift::ui
