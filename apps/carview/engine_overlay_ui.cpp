#include "engine_overlay_ui.h"

#include <algorithm>
#include <cmath>
#include <mutex>

namespace carview::overlay_ui {
namespace {

struct OverlayUiState {
  std::string game_id = "fh1";
  shift::ui::EngineOverlayTheme theme = shift::ui::engine_overlay_theme("fh1");
  shift::ui::PromptFamily family = shift::ui::PromptFamily::kXbox360;
  shift::ui::PromptGlyphMapper mapper;
};

OverlayUiState& state() {
  static OverlayUiState s;
  return s;
}

uint32_t dark_ink() { return ui::rgba(18, 22, 28, 255); }

bool is_bright_color(uint32_t argb) {
  const float r = float((argb >> 16) & 0xFFu);
  const float g = float((argb >> 8) & 0xFFu);
  const float b = float(argb & 0xFFu);
  return (0.2126f * r + 0.7152f * g + 0.0722f * b) > 165.0f;
}

std::vector<std::string> wrap_lines(std::string_view text, const ui::TextStyle& ts, float max_w) {
  std::vector<std::string> out;
  if (text.empty()) return out;
  std::string para;
  auto flush = [&](const std::string& p) {
    std::string line;
    std::string word;
    auto push_word = [&]() {
      if (word.empty()) return;
      const std::string trial = line.empty() ? word : (line + " " + word);
      if (!line.empty() && ui::List::measure(trial, ts) > max_w) {
        out.push_back(line);
        line = word;
      } else {
        line = trial;
      }
      word.clear();
    };
    for (char c : p) {
      if (c == ' ') push_word();
      else word.push_back(c);
    }
    push_word();
    if (!line.empty()) out.push_back(line);
  };
  for (char c : text) {
    if (c == '\n') {
      flush(para);
      para.clear();
    } else {
      para.push_back(c);
    }
  }
  flush(para);
  return out;
}

}  // namespace

void set_active_game(std::string_view game_id) {
  auto& s = state();
  s.theme = shift::ui::engine_overlay_theme(game_id);
  s.game_id = s.theme.game_id;
}

std::string_view active_game() { return state().game_id; }

const shift::ui::EngineOverlayTheme& theme() { return state().theme; }

void set_prompt_family(shift::ui::PromptFamily family) { state().family = family; }

shift::ui::PromptFamily prompt_family() { return state().family; }

shift::ui::PromptGlyphMapper& prompt_mapper() { return state().mapper; }

ui::TextStyle text_style(shift::ui::OverlayFontRole role, float scale, uint32_t color_override, ui::Align align,
                         float size_override_720p) {
  const auto& t = theme();
  const shift::ui::OverlayTypographyRole* spec = &t.body_font;
  ui::Font font = ui::Font::kB;
  switch (role) {
    case shift::ui::OverlayFontRole::kTitle:
      spec = &t.title_font;
      font = ui::Font::kE;
      break;
    case shift::ui::OverlayFontRole::kHeading:
      spec = &t.heading_font;
      font = ui::Font::kE;
      break;
    case shift::ui::OverlayFontRole::kBody:
      spec = &t.body_font;
      font = ui::Font::kB;
      break;
    case shift::ui::OverlayFontRole::kMono:
      spec = &t.mono_font;
      font = ui::Font::kB;
      break;
    case shift::ui::OverlayFontRole::kCaption:
      spec = &t.caption_font;
      font = ui::Font::kA;
      break;
  }
  ui::TextStyle ts{};
  ts.size = (size_override_720p > 0.0f ? size_override_720p : spec->size_720p) * scale;
  ts.weight = spec->weight;
  ts.slant = spec->slant;
  ts.color = color_override ? color_override : t.text_primary;
  ts.align = align;
  ts.font = font;
  ts.keep_case = !spec->uppercase;
  return ts;
}

void fit_text(std::string_view text, ui::TextStyle& ts, float max_width, float min_size) {
  if (max_width <= 8.0f || text.empty()) return;
  while (ts.size > min_size && ui::List::measure(text, ts) > max_width) {
    ts.size *= 0.92f;
  }
}

void panel(ui::List& l, float x0, float y0, float x1, float y1, float s, uint32_t left_accent, uint32_t top_accent,
           uint32_t bg_override, SurfaceTextureFn tex_fn) {
  const auto& t = theme();
  const float rad = t.corner_radius_720p * s;
  const uint32_t bg = bg_override ? bg_override : t.surface;

  if (t.frosted_glass) {
    // Layered translucent frosted-glass backing with crisp luminous specular edge.
    l.shadow(x0, y0, x1, y1, ui::rgba(0, 0, 0, 120), rad, 8.0f * s);
    l.rect(x0, y0, x1, y1, bg, rad, ui::fade(t.surface_alt, 0.94));
    l.rect(x0, y0, x1, y0 + std::min(22.0f * s, (y1 - y0) * 0.25f), ui::rgba(255, 255, 255, 16), rad);
    l.frame(x0, y0, x1, y1, t.border, 1.25f * s, rad);
  } else if (t.use_fh1_dirt_masks && tex_fn) {
    std::array<float, 4> uv{};
    if (tex_fn("DIRTMASKS/PANEL01", uv)) {
      l.shadow(x0, y0, x1, y1, ui::rgba(0, 0, 0, 110), 2.0f * s, 5.0f * s);
      l.image(x0, y0, x1, y1, uv, bg);
    } else {
      l.rect(x0, y0, x1, y1, bg, rad);
      l.frame(x0, y0, x1, y1, t.border, 1.0f * s, rad);
    }
  } else {
    l.rect(x0, y0, x1, y1, bg, rad);
    l.frame(x0, y0, x1, y1, t.border, 1.0f * s, rad);
  }

  if (left_accent) {
    l.rect(x0, y0, x0 + 3.0f * s, y1, left_accent);
  }
  if (top_accent) {
    l.rect(x0, y0, x1, y0 + 2.5f * s, top_accent);
  }
}

void header(ui::List& l, float x0, float y0, float x1, float y1, float s, std::string_view title,
            std::string_view right_label, uint32_t accent_override) {
  const auto& t = theme();
  const float rad = t.corner_radius_720p * s;
  const uint32_t bar_bg = t.surface_header;
  const uint32_t fg = is_bright_color(bar_bg) ? dark_ink() : t.text_primary;
  const uint32_t fg_right = is_bright_color(bar_bg) ? ui::rgba(52, 58, 68, 255) : t.text_secondary;
  const uint32_t accent = accent_override ? accent_override : t.accent;

  l.rect(x0, y0, x1, y1, bar_bg, rad);
  l.rect(x0, y1 - 2.0f * s, x1, y1, accent);

  const float pad = 12.0f * s;
  const float h = y1 - y0;
  ui::TextStyle ts = text_style(shift::ui::OverlayFontRole::kHeading, s, fg);
  const float max_left = right_label.empty() ? (x1 - x0 - 2.0f * pad) : ((x1 - x0) * 0.62f);
  fit_text(title, ts, max_left, 8.0f * s);
  const float ty = y0 + std::max(2.0f * s, 0.5f * (h - ts.size));
  l.text(x0 + pad, ty, title, ts);

  if (!right_label.empty()) {
    ui::TextStyle rs = text_style(shift::ui::OverlayFontRole::kCaption, s, fg_right, ui::Align::kRight, 10.0f);
    fit_text(right_label, rs, (x1 - x0) * 0.34f, 7.5f * s);
    const float ry = y0 + std::max(2.0f * s, 0.5f * (h - rs.size));
    l.text(x1 - pad, ry, right_label, rs);
  }
}

void tab_bar(ui::List& l, float x0, float y0, float x1, float s, const std::vector<std::string>& tabs, int active_idx,
             bool show_bumpers, shift::ui::PromptFamily family) {
  if (tabs.empty()) return;
  const auto& t = theme();
  const float h = 28.0f * s;
  const float gap = 5.0f * s;
  const float rad = t.corner_radius_720p * s;
  float cur_x = x0;
  float avail_right = x1;

  if (show_bumpers) {
    const auto lb = prompt_mapper().resolve(shift::ui::PromptToken::kLB, family, t.game_id);
    const auto rb = prompt_mapper().resolve(shift::ui::PromptToken::kRB, family, t.game_id);
    const float bw = badge(l, cur_x, y0 + 3.0f * s, h - 6.0f * s, s, lb.label, t.surface_header, t.text_primary);
    cur_x += bw + 6.0f * s;
    const float rw = badge(l, avail_right, y0 + 3.0f * s, h - 6.0f * s, s, rb.label, t.surface_header, t.text_primary, true);
    avail_right -= (rw + 6.0f * s);
  }

  const float span_w = std::max(40.0f * s, avail_right - cur_x);
  const float tab_w = (span_w - gap * float(tabs.size() - 1u)) / float(tabs.size());

  for (size_t i = 0; i < tabs.size(); ++i) {
    const float tx0 = cur_x + float(i) * (tab_w + gap);
    const float tx1 = tx0 + tab_w;
    const bool active = (int(i) == active_idx);
    l.add_hit(tx0, y0, tx1, y0 + h, ui::kHitTab, int(i));
    const uint32_t bg = active ? t.accent : t.surface_alt;
    const uint32_t fg = active ? t.text_on_accent : t.text_secondary;
    l.rect(tx0, y0, tx1, y0 + h, bg, rad);
    if (!active) l.frame(tx0, y0, tx1, y0 + h, t.border, 1.0f * s, rad);
    else l.rect(tx0, y0 + h - 2.5f * s, tx1, y0 + h, t.accent_secondary);

    ui::TextStyle ts = text_style(shift::ui::OverlayFontRole::kHeading, s, fg, ui::Align::kCenter, 10.5f);
    fit_text(tabs[i], ts, tab_w - 10.0f * s, 7.5f * s);
    l.text(0.5f * (tx0 + tx1), y0 + 0.5f * (h - ts.size), tabs[i], ts);
  }
}

void row(ui::List& l, float x0, float y0, float x1, float y1, float s, const RowParams& params, int hit_index,
         SurfaceTextureFn tex_fn) {
  const auto& t = theme();
  const float rad = t.corner_radius_720p * s;
  const float h = y1 - y0;
  const float w = x1 - x0;
  const uint32_t sel_bg = params.row_accent ? params.row_accent : t.accent;
  const uint32_t bg = params.selected ? sel_bg : t.surface_alt;
  const uint32_t fg = params.selected ? (is_bright_color(sel_bg) ? dark_ink() : t.text_on_accent) : t.text_primary;
  const uint32_t sub_fg =
      params.selected ? (is_bright_color(sel_bg) ? ui::rgba(36, 40, 48, 235) : ui::fade(t.text_on_accent, 0.85))
                      : t.text_secondary;

  if (hit_index >= 0) {
    l.add_hit(x0, y0, x1, y1, ui::kHitRow, hit_index);
  }

  if (t.use_fh1_dirt_masks && tex_fn) {
    std::array<float, 4> uv{};
    if (tex_fn("DIRTMASKS/PILL02", uv)) {
      l.image(x0, y0, x1, y1, uv, bg);
    } else {
      l.rect(x0, y0, x1, y1, bg, rad);
      if (!params.selected) l.frame(x0, y0, x1, y1, t.border, 1.0f * s, rad);
    }
  } else {
    l.rect(x0, y0, x1, y1, bg, rad);
    if (!params.selected) l.frame(x0, y0, x1, y1, t.border, 1.0f * s, rad);
  }

  if (params.selected) {
    l.rect(x0, y0, x0 + 3.5f * s, y1, t.accent_secondary);
  }

  float left_x = x0 + 12.0f * s;
  if (!params.index_label.empty()) {
    ui::TextStyle is = text_style(shift::ui::OverlayFontRole::kMono, s, sub_fg, ui::Align::kLeft, 9.5f);
    l.text(left_x, y0 + 0.5f * (h - is.size), params.index_label, is);
    left_x += 26.0f * s;
  }

  if (params.has_checkbox) {
    const float box = 13.0f * s;
    const float bx = left_x;
    const float by = y0 + 0.5f * (h - box);
    const uint32_t ccol = params.checkbox_color ? params.checkbox_color : t.status_ok;
    l.frame(bx, by, bx + box, by + box, params.selected ? fg : t.border, 1.5f * s, 2.0f * s);
    if (params.checked) {
      l.rect(bx + 3.0f * s, by + 3.0f * s, bx + box - 3.0f * s, by + box - 3.0f * s, ccol, 1.0f * s);
    }
    left_x += box + 9.0f * s;
  }

  // Right-side value & optional badge.
  float right_x = x1 - 12.0f * s;
  const uint32_t val_col =
      params.selected ? (is_bright_color(sel_bg) ? dark_ink() : t.accent_secondary)
                      : (params.value_color ? params.value_color : t.text_primary);
  if (!params.value.empty()) {
    const std::string disp = (params.arrows && params.selected) ? ("< " + params.value + " >") : params.value;
    ui::TextStyle vs = text_style(shift::ui::OverlayFontRole::kHeading, s, val_col, ui::Align::kRight, 11.5f);
    fit_text(disp, vs, w * 0.34f, 8.0f * s);
    const float vy = params.has_slider ? (y0 + 7.0f * s) : (y0 + 0.5f * (h - vs.size));
    l.text(right_x, vy, disp, vs);
    const float vw = ui::List::measure(disp, vs);
    if (params.arrows && hit_index >= 0) {
      const float mid_v = right_x - 0.5f * vw;
      l.add_hit(right_x - vw - 10.0f * s, y0, mid_v, y1, ui::kHitStepLeft, hit_index);
      l.add_hit(mid_v, y0, right_x + 10.0f * s, y1, ui::kHitStepRight, hit_index);
    }
    right_x -= (vw + 10.0f * s);
  }

  if (!params.badge_tag.empty()) {
    const uint32_t bcol = params.badge_color ? params.badge_color : t.status_warn;
    const float bh = 16.0f * s;
    const float bw = badge(l, right_x, y0 + 0.5f * (h - bh), bh, s, params.badge_tag, bcol, 0, true);
    right_x -= (bw + 8.0f * s);
  }

  const float max_label_w = std::max(40.0f * s, right_x - left_x - 6.0f * s);
  const bool two_line = !params.subtitle.empty() || params.has_slider;
  ui::TextStyle ls =
      text_style(params.selected ? shift::ui::OverlayFontRole::kHeading : shift::ui::OverlayFontRole::kBody, s, fg,
                 ui::Align::kLeft, 12.0f);
  fit_text(params.label, ls, max_label_w, 8.5f * s);
  const float ly = two_line ? (y0 + 6.0f * s) : (y0 + 0.5f * (h - ls.size));
  l.text(left_x, ly, params.label, ls);

  if (params.has_slider) {
    const float sl_y0 = y0 + h - 16.0f * s;
    const float sl_y1 = y0 + h - 6.0f * s;
    const float sl_x0 = left_x;
    const float sl_x1 = x1 - 12.0f * s;
    if (hit_index >= 0) {
      const float mid = 0.5f * (sl_x0 + sl_x1);
      l.add_hit(sl_x0, sl_y0 - 4.0f * s, mid, y1, ui::kHitStepLeft, hit_index);
      l.add_hit(mid, sl_y0 - 4.0f * s, sl_x1, y1, ui::kHitStepRight, hit_index);
    }
    slider(l, sl_x0, sl_y0, sl_x1, sl_y1, params.slider_norm, s, params.selected, params.slider_color);
  } else if (!params.subtitle.empty()) {
    ui::TextStyle ss = text_style(shift::ui::OverlayFontRole::kCaption, s, sub_fg, ui::Align::kLeft, 9.0f);
    fit_text(params.subtitle, ss, max_label_w, 7.2f * s);
    l.text(left_x, y0 + h - ss.size - 6.0f * s, params.subtitle, ss);
  }
}

void slider(ui::List& l, float x0, float y0, float x1, float y1, float norm, float s, bool focused,
            uint32_t fill_override) {
  const auto& t = theme();
  const float clamped = std::clamp(norm, 0.0f, 1.0f);
  const float h = std::max(4.0f * s, y1 - y0);
  const float rad = std::min(t.corner_radius_720p * s, 0.45f * h);
  const uint32_t track_bg = focused ? ui::rgba(0, 0, 0, 128) : ui::rgba(255, 255, 255, 24);
  const uint32_t fill_col = fill_override ? fill_override : (focused ? t.accent_secondary : t.accent);

  l.rect(x0, y0, x1, y1, track_bg, rad);
  l.frame(x0, y0, x1, y1, focused ? ui::fade(t.text_primary, 0.65) : t.border, 1.0f * s, rad);

  const float fill_w = (x1 - x0) * clamped;
  if (fill_w > 1.0f) {
    l.rect(x0, y0, x0 + fill_w, y1, fill_col, rad);
  }
  // Crisp thumb marker at the current normalized value.
  const float thumb_w = 3.0f * s;
  const float tx = std::clamp(x0 + fill_w - 0.5f * thumb_w, x0, std::max(x0, x1 - thumb_w));
  l.rect(tx, y0 - 1.5f * s, tx + thumb_w, y1 + 1.5f * s, t.text_primary, 1.0f * s);
}

float badge(ui::List& l, float x0, float y0, float h, float s, std::string_view text, uint32_t bg_color,
            uint32_t fg_color, bool align_right) {
  const auto& t = theme();
  const uint32_t fg = fg_color ? fg_color : (is_bright_color(bg_color) ? dark_ink() : t.text_primary);
  ui::TextStyle ts = text_style(shift::ui::OverlayFontRole::kCaption, s, fg, ui::Align::kCenter, 9.2f);
  const float pad_x = 7.0f * s;
  const float w = std::max(h, ui::List::measure(text, ts) + 2.0f * pad_x);
  const float bx0 = align_right ? (x0 - w) : x0;
  const float bx1 = bx0 + w;
  const float rad = std::min(t.corner_radius_720p * s, 0.35f * h);

  l.rect(bx0, y0, bx1, y0 + h, bg_color, rad);
  l.frame(bx0, y0, bx1, y0 + h, ui::fade(t.border, 0.7), 0.75f * s, rad);
  l.text(0.5f * (bx0 + bx1), y0 + 0.5f * (h - ts.size), text, ts);
  return w;
}

void prompt_bar(ui::List& l, const std::vector<PromptItem>& items, float screen_w, float screen_h, float left_x_canvas,
                shift::ui::PromptFamily family) {
  if (items.empty() || screen_w <= 0.0f || screen_h <= 0.0f) return;
  const auto& t = theme();
  const float s = screen_h / 720.0f;
  const float bar_h = 34.0f * s;
  const float y0 = screen_h - bar_h - 14.0f * s;
  const float y1 = y0 + bar_h;
  const float x0 = left_x_canvas * s;
  const float x1 = screen_w - 36.0f * s;

  l.rect(x0, y0, x1, y1, ui::fade(t.surface_header, 0.90), t.corner_radius_720p * s);
  l.frame(x0, y0, x1, y1, t.border, 1.0f * s, t.corner_radius_720p * s);
  l.rect(x0, y0, x0 + 3.0f * s, y1, t.accent);

  float cur_x = x0 + 14.0f * s;
  const float pill_h = 20.0f * s;
  const float pill_y = y0 + 0.5f * (bar_h - pill_h);
  ui::TextStyle ls = text_style(shift::ui::OverlayFontRole::kCaption, s, t.text_primary, ui::Align::kLeft, 10.2f);

  for (const auto& item : items) {
    const auto glyph = prompt_mapper().resolve(item.button, family, t.game_id);
    const float bw = badge(l, cur_x, pill_y, pill_h, s, glyph.label, glyph.accent_argb);
    cur_x += bw + 7.0f * s;
    const float lw = l.text(cur_x, y0 + 0.5f * (bar_h - ls.size), item.label, ls);
    cur_x += lw + 18.0f * s;
    if (cur_x > x1 - 32.0f * s) break;
  }
}

void blade_screen(ui::List& l, float screen_w, float screen_h, const BladeSpec& spec) {
  if (screen_w <= 0.0f || screen_h <= 0.0f) return;
  const auto& t = theme();
  const float s = screen_h / 720.0f;
  const shift::ui::PromptFamily fam = spec.use_prompt_family_override ? spec.prompt_family_override : prompt_family();

  // Subtle top/bottom framing veil (keeps live 3D backdrop legible behind the cards).
  l.fullscreen_band(0.0f, 0.0f, screen_w, 120.0f * s, ui::rgba(0, 0, 0, 128), ui::rgba(0, 0, 0, 0));
  l.fullscreen_band(0.0f, screen_h - 90.0f * s, screen_w, screen_h, ui::rgba(0, 0, 0, 0), ui::rgba(0, 0, 0, 148));

  const float margin_x = 52.0f * s;
  const float top_y = 26.0f * s;
  const float content_w = screen_w - 2.0f * margin_x;

  // Top title banner + compact top-right status pill.
  {
    const float tx0 = margin_x;
    const float tw = std::min(540.0f * s, content_w * 0.56f);
    if (!spec.eyebrow.empty()) {
      const float eh = 20.0f * s;
      l.rect(tx0, top_y, tx0 + tw * 0.82f, top_y + eh, t.surface_header, t.corner_radius_720p * s);
      ui::TextStyle es = text_style(shift::ui::OverlayFontRole::kCaption, s, t.accent_secondary, ui::Align::kLeft, 9.8f);
      fit_text(spec.eyebrow, es, tw * 0.80f - 18.0f * s, 7.5f * s);
      l.text(tx0 + 10.0f * s, top_y + 0.5f * (eh - es.size), spec.eyebrow, es);
    }
    const float title_y0 = top_y + (spec.eyebrow.empty() ? 0.0f : 22.0f * s);
    const float title_h = 44.0f * s;
    l.rect(tx0, title_y0, tx0 + tw, title_y0 + title_h, t.accent, t.corner_radius_720p * s);
    ui::TextStyle ts = text_style(shift::ui::OverlayFontRole::kTitle, s, t.text_on_accent);
    fit_text(spec.title, ts, tw - 28.0f * s, 16.0f * s);
    l.text(tx0 + 14.0f * s, title_y0 + 0.5f * (title_h - ts.size), spec.title, ts);

    if (!spec.status_value.empty() || !spec.status_tag.empty()) {
      const float sw = std::min(340.0f * s, content_w * 0.36f);
      const float sx1 = screen_w - margin_x;
      const float sx0 = sx1 - sw;
      const float sy0 = top_y + 4.0f * s;
      const float sy1 = sy0 + 60.0f * s;
      const uint32_t scol = spec.status_color ? spec.status_color : t.status_ok;
      panel(l, sx0, sy0, sx1, sy1, s, scol, 0, 0, spec.surface_texture);
      if (!spec.status_kicker.empty()) {
        ui::TextStyle ks = text_style(shift::ui::OverlayFontRole::kCaption, s, t.text_secondary, ui::Align::kLeft, 9.2f);
        fit_text(spec.status_kicker, ks, sw - 24.0f * s, 7.2f * s);
        l.text(sx0 + 12.0f * s, sy0 + 8.0f * s, spec.status_kicker, ks);
      }
      if (!spec.status_value.empty()) {
        ui::TextStyle vs = text_style(shift::ui::OverlayFontRole::kHeading, s, t.text_primary, ui::Align::kLeft, 15.0f);
        fit_text(spec.status_value, vs, sw * 0.56f, 10.0f * s);
        l.text(sx0 + 12.0f * s, sy0 + 27.0f * s, spec.status_value, vs);
      }
      if (!spec.status_tag.empty()) {
        badge(l, sx1 - 10.0f * s, sy0 + 26.0f * s, 20.0f * s, s, spec.status_tag, scol, 0, true);
      }
    }
  }

  float body_y0 = top_y + 78.0f * s;
  if (!spec.tabs.empty()) {
    tab_bar(l, margin_x, body_y0, screen_w - margin_x, s, spec.tabs, spec.active_tab, spec.show_tab_bumpers, fam);
    body_y0 += 38.0f * s;
  }

  const float body_y1 = screen_h - 62.0f * s;
  const float gap_x = 18.0f * s;
  const float left_w = content_w * 0.54f;
  const float lx0 = margin_x;
  const float lx1 = lx0 + left_w;
  const float rx0 = lx1 + gap_x;
  const float rx1 = screen_w - margin_x;

  // Apply signature FH1 tilt only when active theme specifies non-zero panel_tilt_rad.
  const bool tilted = (std::fabs(t.panel_tilt_rad) > 1e-4f);
  if (tilted) l.turn(0.5f * screen_w, 0.5f * (body_y0 + body_y1), t.panel_tilt_rad);

  // Left column: header + scrollable row list.
  const float hdr_h = 28.0f * s;
  const float notice_h = spec.notice.empty() ? 0.0f : 30.0f * s;
  const float list_y1 = body_y1 - (notice_h > 0.0f ? (notice_h + 8.0f * s) : 0.0f);

  panel(l, lx0, body_y0, lx1, list_y1, s, 0, t.accent, 0, spec.surface_texture);
  header(l, lx0, body_y0, lx1, body_y0 + hdr_h, s, spec.list_header, spec.list_header_right);

  const float rows_y0 = body_y0 + hdr_h + 8.0f * s;
  const float rows_avail_h = std::max(40.0f * s, list_y1 - rows_y0 - 8.0f * s);
  if (spec.rows.empty()) {
    ui::TextStyle es = text_style(shift::ui::OverlayFontRole::kBody, s, t.text_secondary, ui::Align::kLeft, 12.0f);
    const auto lines = wrap_lines(spec.empty_message, es, left_w - 28.0f * s);
    float ey = rows_y0 + 14.0f * s;
    for (const auto& ln : lines) {
      l.text(lx0 + 14.0f * s, ey, ln, es);
      ey += es.size * 1.45f;
    }
  } else {
    const int total = int(spec.rows.size());
    const int vis = std::clamp(spec.max_visible, 1, total);
    const int sel = std::clamp(spec.selected_index, 0, total - 1);
    int first = 0;
    if (total > vis) {
      first = std::clamp(sel - vis / 2, 0, total - vis);
    }
    const float row_gap = 5.0f * s;
    const float ideal_h = 42.0f * s;
    const float row_h = std::min(ideal_h, (rows_avail_h - row_gap * float(vis - 1)) / float(vis));
    float ry = rows_y0;
    for (int i = first; i < first + vis; ++i) {
      row(l, lx0 + 8.0f * s, ry, lx1 - 8.0f * s, ry + row_h, s, spec.rows[size_t(i)], i, spec.surface_texture);
      ry += row_h + row_gap;
    }
    // Slim scroll bar when items exceed max_visible.
    if (total > vis) {
      const float sb_x0 = lx1 - 5.0f * s;
      const float sb_x1 = lx1 - 2.0f * s;
      const float track_h = rows_avail_h;
      const float thumb_h = std::max(18.0f * s, track_h * (float(vis) / float(total)));
      const float frac = float(first) / float(std::max(1, total - vis));
      const float ty0 = rows_y0 + frac * (track_h - thumb_h);
      l.rect(sb_x0, rows_y0, sb_x1, rows_y0 + track_h, ui::rgba(255, 255, 255, 22));
      l.rect(sb_x0, ty0, sb_x1, ty0 + thumb_h, t.accent);
    }
  }

  // Right column: detail card.
  panel(l, rx0, body_y0, rx1, list_y1, s, 0, t.accent_secondary, 0, spec.surface_texture);
  header(l, rx0, body_y0, rx1, body_y0 + hdr_h, s, spec.detail_header, {}, t.accent_secondary);

  float dy = body_y0 + hdr_h + 12.0f * s;
  const float dpad = 14.0f * s;
  const float dw = (rx1 - rx0) - 2.0f * dpad;

  if (!spec.detail_title.empty()) {
    const uint32_t dt_col = spec.detail_title_color ? spec.detail_title_color : t.accent;
    ui::TextStyle dts = text_style(shift::ui::OverlayFontRole::kHeading, s, dt_col, ui::Align::kLeft, 15.5f);
    fit_text(spec.detail_title, dts, dw, 10.5f * s);
    l.text(rx0 + dpad, dy, spec.detail_title, dts);
    dy += dts.size + 8.0f * s;
  }

  for (const auto& para : spec.detail_paragraphs) {
    if (dy > list_y1 - 44.0f * s) break;
    ui::TextStyle ps = text_style(shift::ui::OverlayFontRole::kBody, s, t.text_primary, ui::Align::kLeft, 10.5f);
    const auto lines = wrap_lines(para, ps, dw);
    for (const auto& ln : lines) {
      if (dy > list_y1 - 44.0f * s) break;
      l.text(rx0 + dpad, dy, ln, ps);
      dy += ps.size * 1.38f;
    }
    dy += 4.0f * s;
  }

  if (!spec.detail_kvs.empty()) {
    l.rect(rx0 + dpad, dy, rx1 - dpad, dy + 1.0f * s, t.border);
    dy += 8.0f * s;
    const float kv_h = 20.0f * s;
    for (const auto& kv : spec.detail_kvs) {
      if (dy + kv_h > list_y1 - 46.0f * s) break;
      ui::TextStyle ks = text_style(shift::ui::OverlayFontRole::kCaption, s, t.text_secondary, ui::Align::kLeft, 9.8f);
      fit_text(kv.key, ks, dw * 0.42f, 7.5f * s);
      l.text(rx0 + dpad, dy, kv.key, ks);

      ui::TextStyle vs =
          text_style(shift::ui::OverlayFontRole::kBody, s, kv.value_color ? kv.value_color : t.text_primary,
                     ui::Align::kRight, 10.2f);
      fit_text(kv.value, vs, dw * 0.56f, 7.5f * s);
      l.text(rx1 - dpad, dy, kv.value, vs);
      dy += kv_h;
    }
  }

  if (!spec.detail_footer.empty()) {
    ui::TextStyle fs = text_style(shift::ui::OverlayFontRole::kCaption, s, t.text_secondary, ui::Align::kLeft, 9.0f);
    const auto flines = wrap_lines(spec.detail_footer, fs, dw);
    const float foot_h = float(std::min<size_t>(flines.size(), 3u)) * fs.size * 1.35f;
    float fy = std::max(dy + 6.0f * s, list_y1 - foot_h - 10.0f * s);
    l.rect(rx0 + dpad, fy - 5.0f * s, rx1 - dpad, fy - 4.0f * s, t.border);
    for (size_t i = 0; i < std::min<size_t>(flines.size(), 3u); ++i) {
      l.text(rx0 + dpad, fy, flines[i], fs);
      fy += fs.size * 1.35f;
    }
  }

  // Optional bottom notice banner spanning both columns.
  if (!spec.notice.empty()) {
    const float ny0 = list_y1 + 8.0f * s;
    const float ny1 = ny0 + notice_h;
    l.rect(lx0, ny0, rx1, ny1, t.status_ok, t.corner_radius_720p * s);
    ui::TextStyle ns = text_style(shift::ui::OverlayFontRole::kHeading, s, dark_ink(), ui::Align::kLeft, 10.8f);
    fit_text(spec.notice, ns, (rx1 - lx0) - 24.0f * s, 8.0f * s);
    l.text(lx0 + 12.0f * s, ny0 + 0.5f * (notice_h - ns.size), spec.notice, ns);
  }

  if (tilted) l.unturn();

  prompt_bar(l, spec.prompts, screen_w, screen_h, 52.0f, fam);
}

}  // namespace carview::overlay_ui
