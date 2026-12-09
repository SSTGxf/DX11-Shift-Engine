#include "ui/ui4_gpu_bridge.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <initializer_list>
#include <string>
#include <utility>
#include <vector>

#include "shift/core/string_utils.h"
#include "ui4_chrome.h"

namespace carview {
namespace {

using shift::core::upper_ascii;

std::string basename_of(std::string_view p) {
  const size_t pos = p.find_last_of("/\\");
  return std::string(pos == std::string_view::npos ? p : p.substr(pos + 1));
}

std::string vm_string(const shift::ui::UiViewModel& vm, std::initializer_list<const char*> keys,
                      std::string_view fallback) {
  for (const char* k : keys) {
    if (auto it = vm.strings.find(k); it != vm.strings.end() && !it->second.empty()) {
      return it->second;
    }
  }
  return std::string(fallback);
}

float vm_number(const shift::ui::UiViewModel& vm, std::initializer_list<const char*> keys, float fallback) {
  for (const char* k : keys) {
    if (auto it = vm.numbers.find(k); it != vm.numbers.end() && std::isfinite(it->second)) {
      return it->second;
    }
  }
  return fallback;
}

size_t utf8_next_char(std::string_view s, size_t i) {
  if (i >= s.size()) return s.size();
  const unsigned char b = static_cast<unsigned char>(s[i]);
  size_t len = 1;
  if ((b & 0xE0u) == 0xC0u)
    len = 2;
  else if ((b & 0xF0u) == 0xE0u)
    len = 3;
  else if ((b & 0xF8u) == 0xF0u)
    len = 4;
  return std::min(s.size(), i + len);
}

void hard_wrap_word(std::string_view word, const ui::TextStyle& style, float limit, size_t max_lines,
                    std::vector<std::string>& lines, std::string& out_remainder) {
  std::string chunk;
  size_t ci = 0;
  while (ci < word.size() && lines.size() < max_lines) {
    const size_t nxt = utf8_next_char(word, ci);
    const std::string piece(word.substr(ci, nxt - ci));
    const std::string next_chunk = chunk + piece;
    if (!chunk.empty() && ui::List::measure(next_chunk, style) > limit) {
      lines.push_back(std::move(chunk));
      chunk = piece;
    } else {
      chunk = next_chunk;
    }
    ci = nxt;
  }
  out_remainder = std::move(chunk);
}

std::vector<std::string> wrap_text_lines(std::string_view text, const ui::TextStyle& style, float max_width_px,
                                         size_t max_lines) {
  std::vector<std::string> lines;
  if (text.empty() || max_lines == 0u) return lines;
  const float limit = std::max(24.0f, max_width_px);

  size_t pos = 0;
  while (pos < text.size() && lines.size() < max_lines) {
    const size_t nl = text.find('\n', pos);
    const std::string_view para = (nl == std::string_view::npos) ? text.substr(pos) : text.substr(pos, nl - pos);
    pos = (nl == std::string_view::npos) ? text.size() : (nl + 1u);

    std::string current;
    size_t wpos = 0;
    while (wpos < para.size() && lines.size() < max_lines) {
      while (wpos < para.size() && (para[wpos] == ' ' || para[wpos] == '\t' || para[wpos] == '\r')) ++wpos;
      if (wpos >= para.size()) break;
      size_t wend = wpos;
      while (wend < para.size() && para[wend] != ' ' && para[wend] != '\t' && para[wend] != '\r') ++wend;
      const std::string_view word = para.substr(wpos, wend - wpos);
      wpos = wend;

      std::string cand = current.empty() ? std::string(word) : (current + " " + std::string(word));
      if (ui::List::measure(cand, style) <= limit) {
        current = std::move(cand);
        continue;
      }
      if (!current.empty()) {
        lines.push_back(std::move(current));
        current.clear();
        if (lines.size() >= max_lines) break;
      }
      if (ui::List::measure(word, style) <= limit) {
        current = std::string(word);
      } else {
        hard_wrap_word(word, style, limit, max_lines, lines, current);
      }
    }
    if (!current.empty() && lines.size() < max_lines) lines.push_back(std::move(current));
  }
  return lines;
}

Ui4AtlasSlot resolve_overlay_logo(Renderer* renderer, Ui4GpuBridge& bridge, const shift::vfs::VirtualFileSystem* vfs,
                                  const shift::ui::UiViewModel& vm) {
  if (!vfs) return {};
  const std::string logo_key = vm_string(vm, {"logo_tex_id", "title_logo"}, "");
  if (!logo_key.empty()) {
    Ui4AtlasSlot slot = bridge.resolve_horizon_sprite(renderer, *vfs, logo_key, 512u);
    if (slot.valid) return slot;
    slot = bridge.resolve_texture(renderer, *vfs, "media/ui/textures/horizon.zip", logo_key, 512u);
    if (slot.valid) return slot;
  }
  return bridge.resolve_horizon_sprite(renderer, *vfs, "E3/LogoMedium.xds", 512u);
}

void draw_glass_panel(ui::List& out_ui, float x0, float y0, float x1, float y1, float sc, std::string_view title,
                      uint32_t accent) {
  out_ui.shadow(x0, y0, x1, y1, ui::rgba(0, 0, 0, 175), 8.0f * sc, 14.0f * sc);
  out_ui.rect(x0, y0, x1, y1, ui::rgba(13, 18, 28, 228), 8.0f * sc, ui::rgba(18, 24, 38, 238));
  out_ui.rect(x0 + 2.0f * sc, y0, x1 - 2.0f * sc, y0 + 3.0f * sc, accent, 2.0f * sc);
  out_ui.frame(x0, y0, x1, y1, ui::rgba(255, 255, 255, 62), 1.2f * sc, 8.0f * sc);

  ui::TextStyle pst{};
  pst.font = ui::Font::kE;
  pst.size = 16.5f * sc;
  pst.color = ui::rgba(255, 255, 255, 255);
  out_ui.text(x0 + 20.0f * sc, y0 + 18.0f * sc, title, pst);
  out_ui.rect(x0 + 20.0f * sc, y0 + 46.0f * sc, x1 - 20.0f * sc, y0 + 47.2f * sc, ui::rgba(255, 255, 255, 42));
}

void draw_controls_bindings_panel(ui::List& out_ui, float lx0, float py0, float lx1, float py1, float sc) {
  draw_glass_panel(out_ui, lx0, py0, lx1, py1, sc, "CONTROLLER / KEYBOARD LAYOUT", ui::rgba(255, 122, 36, 245));

  const float key_pill_w = 114.0f * sc;
  const float pad_pill_w = 104.0f * sc;
  const float key_x1 = lx1 - 18.0f * sc;
  const float key_x0 = key_x1 - key_pill_w;
  const float pad_x1 = key_x0 - 14.0f * sc;
  const float pad_x0 = pad_x1 - pad_pill_w;

  ui::TextStyle col_st{};
  col_st.font = ui::Font::kD;
  col_st.size = 11.0f * sc;
  col_st.color = ui::rgba(255, 198, 96, 235);
  out_ui.text(lx0 + 22.0f * sc, py0 + 56.0f * sc, "ACTION", col_st);
  col_st.align = ui::Align::kCenter;
  out_ui.text(0.5f * (pad_x0 + pad_x1), py0 + 56.0f * sc, "GAMEPAD", col_st);
  out_ui.text(0.5f * (key_x0 + key_x1), py0 + 56.0f * sc, "KEYBOARD", col_st);

  struct ControlRow {
    const char* action;
    const char* gamepad;
    const char* keyboard;
  };
  static constexpr std::array<ControlRow, 10> kBindings = {{
      {"ACCELERATE", "RT", "W / UP"},
      {"BRAKE / REVERSE", "LT", "S / DOWN"},
      {"STEER", "LS", "A / D"},
      {"HANDBRAKE", "A", "SPACE"},
      {"REWIND", "Y", "R"},
      {"HEAD-TO-HEAD", "X", "H"},
      {"WORLD MAP", "BACK", "M"},
      {"PHOTO MODE", "D-PAD UP", "P"},
      {"CAMERA", "RB", "C"},
      {"HORIZON MENU", "START", "ESC"},
  }};

  const float list_y0 = py0 + 78.0f * sc;
  const float list_h = std::max(100.0f * sc, (py1 - 16.0f * sc) - list_y0);
  const float row_step = list_h / float(kBindings.size());
  const float row_h = std::max(24.0f * sc, row_step - 6.0f * sc);
  const float pill_h = std::min(25.0f * sc, row_h - 6.0f * sc);

  ui::TextStyle act_st{};
  act_st.font = ui::Font::kB;
  act_st.size = 13.0f * sc;
  act_st.color = ui::rgba(238, 244, 252, 248);

  ui::TextStyle pad_st{};
  pad_st.font = ui::Font::kD;
  pad_st.size = 11.0f * sc;
  pad_st.align = ui::Align::kCenter;
  pad_st.color = ui::rgba(255, 224, 168, 255);

  ui::TextStyle key_st = pad_st;
  key_st.color = ui::rgba(218, 236, 255, 255);

  for (size_t i = 0; i < kBindings.size(); ++i) {
    const float ry0 = list_y0 + float(i) * row_step;
    const float ry1 = ry0 + row_h;
    const uint32_t row_bg = (i % 2u == 0u) ? ui::rgba(255, 255, 255, 14) : ui::rgba(255, 255, 255, 6);
    out_ui.rect(lx0 + 16.0f * sc, ry0, lx1 - 16.0f * sc, ry1, row_bg, 5.0f * sc);
    out_ui.text(lx0 + 24.0f * sc, ry0 + 0.5f * (row_h - act_st.size), kBindings[i].action, act_st);

    const float py_top = ry0 + 0.5f * (row_h - pill_h);
    const float py_bot = py_top + pill_h;
    const float cap_ty = py_top + 0.5f * (pill_h - pad_st.size);

    out_ui.rect(pad_x0, py_top, pad_x1, py_bot, ui::rgba(44, 28, 20, 236), 5.0f * sc);
    out_ui.frame(pad_x0, py_top, pad_x1, py_bot, ui::rgba(255, 138, 52, 215), 1.1f * sc, 5.0f * sc);
    out_ui.text(0.5f * (pad_x0 + pad_x1), cap_ty, kBindings[i].gamepad, pad_st);

    out_ui.rect(key_x0, py_top, key_x1, py_bot, ui::rgba(22, 32, 48, 236), 5.0f * sc);
    out_ui.frame(key_x0, py_top, key_x1, py_bot, ui::rgba(116, 178, 236, 195), 1.1f * sc, 5.0f * sc);
    out_ui.text(0.5f * (key_x0 + key_x1), cap_ty, kBindings[i].keyboard, key_st);
  }
}

void draw_gamma_swatches_and_ramp(ui::List& out_ui, float gx0, float gx1, float py0, float sc, float& out_next_y) {
  const float gw = gx1 - gx0;
  ui::TextStyle sec_st{};
  sec_st.font = ui::Font::kD;
  sec_st.size = 12.0f * sc;
  sec_st.color = ui::rgba(255, 206, 112, 245);
  out_ui.text(gx0, py0 + 60.0f * sc, "3-BAND GAMMA REFERENCE BAR", sec_st);

  const float band_y0 = py0 + 84.0f * sc;
  const float band_h = 114.0f * sc;
  const float band_gap = 12.0f * sc;
  const float sw_w = (gw - 2.0f * band_gap) / 3.0f;

  struct GammaSwatch {
    const char* label;
    const char* level;
    uint32_t bg;
    uint32_t emblem_bg;
    uint32_t emblem_fg;
    uint32_t label_col;
  };
  static constexpr std::array<GammaSwatch, 3> kSwatches = {{
      {"DARK / SHADOW", "BARELY VISIBLE", ui::rgba(14, 15, 18, 255), ui::rgba(26, 28, 34, 255),
       ui::rgba(42, 46, 54, 255), ui::rgba(182, 194, 212, 235)},
      {"MIDTONE / 50%", "BALANCED", ui::rgba(116, 120, 128, 255), ui::rgba(148, 152, 160, 255),
       ui::rgba(214, 218, 226, 255), ui::rgba(244, 248, 255, 248)},
      {"BRIGHT / PEAK", "CRISP DETAIL", ui::rgba(232, 236, 242, 255), ui::rgba(210, 214, 222, 255),
       ui::rgba(176, 182, 194, 255), ui::rgba(24, 30, 42, 248)},
  }};

  for (size_t i = 0; i < kSwatches.size(); ++i) {
    const float sx0 = gx0 + float(i) * (sw_w + band_gap);
    const float sx1 = sx0 + sw_w;
    const float scx = 0.5f * (sx0 + sx1);
    const float scy = band_y0 + 46.0f * sc;
    out_ui.rect(sx0, band_y0, sx1, band_y0 + band_h, kSwatches[i].bg, 6.0f * sc);
    out_ui.frame(sx0, band_y0, sx1, band_y0 + band_h, ui::rgba(255, 255, 255, 72), 1.1f * sc, 6.0f * sc);
    out_ui.circle(scx, scy, 22.0f * sc, kSwatches[i].emblem_bg);

    ui::TextStyle h_st{};
    h_st.font = ui::Font::kE;
    h_st.size = 20.0f * sc;
    h_st.align = ui::Align::kCenter;
    h_st.color = kSwatches[i].emblem_fg;
    out_ui.text(scx, scy - 10.0f * sc, "H", h_st);

    ui::TextStyle sl_st{};
    sl_st.font = ui::Font::kD;
    sl_st.size = 10.0f * sc;
    sl_st.align = ui::Align::kCenter;
    sl_st.color = kSwatches[i].label_col;
    out_ui.text(scx, band_y0 + band_h - 32.0f * sc, kSwatches[i].label, sl_st);

    ui::TextStyle lv_st = sl_st;
    lv_st.font = ui::Font::kB;
    lv_st.size = 9.5f * sc;
    out_ui.text(scx, band_y0 + band_h - 18.0f * sc, kSwatches[i].level, lv_st);
  }

  const float ramp_y0 = band_y0 + band_h + 14.0f * sc;
  const float ramp_h = 14.0f * sc;
  constexpr int kSteps = 8;
  const float step_w = gw / float(kSteps);
  for (int i = 0; i < kSteps; ++i) {
    const uint8_t v = uint8_t(16 + i * 33);
    out_ui.rect(gx0 + float(i) * step_w, ramp_y0, gx0 + float(i + 1) * step_w, ramp_y0 + ramp_h,
                ui::rgba(v, v, v, 255));
  }
  out_ui.frame(gx0, ramp_y0, gx1, ramp_y0 + ramp_h, ui::rgba(255, 255, 255, 62), 1.0f * sc);

  ui::TextStyle note_st{};
  note_st.font = ui::Font::kB;
  note_st.size = 12.0f * sc;
  note_st.color = ui::rgba(196, 210, 228, 232);
  const auto note_lines = wrap_text_lines(
      "ADJUST DISPLAY BRIGHTNESS UNTIL THE DARK EMBLEM IS BARELY VISIBLE AND THE BRIGHT EMBLEM REMAINS DISTINCT.",
      note_st, gw, 3u);
  float ny = ramp_y0 + ramp_h + 14.0f * sc;
  for (const auto& ln : note_lines) {
    out_ui.text(gx0, ny, ln, note_st);
    ny += 17.5f * sc;
  }
  out_next_y = ny;
}

void draw_display_telemetry_card(ui::List& out_ui, const shift::ui::UiViewModel& vm, std::string_view scene_label,
                                 uint32_t fb_w, uint32_t fb_h, float fw, float fh, float sc, float gx0, float gx1,
                                 float ny, float py1) {
  const float tel_y0 = std::max(ny + 12.0f * sc, py1 - 216.0f * sc);
  const float tel_y1 = py1 - 18.0f * sc;
  out_ui.rect(gx0, tel_y0, gx1, tel_y1, ui::rgba(10, 14, 22, 224), 6.0f * sc);
  out_ui.frame(gx0, tel_y0, gx1, tel_y1, ui::rgba(66, 186, 255, 118), 1.1f * sc, 6.0f * sc);

  ui::TextStyle th_st{};
  th_st.font = ui::Font::kD;
  th_st.size = 12.0f * sc;
  th_st.color = ui::rgba(132, 214, 255, 248);
  out_ui.text(gx0 + 16.0f * sc, tel_y0 + 14.0f * sc, "LIVE DISPLAY TELEMETRY", th_st);
  out_ui.rect(gx0 + 16.0f * sc, tel_y0 + 34.0f * sc, gx1 - 16.0f * sc, tel_y0 + 35.0f * sc,
              ui::rgba(255, 255, 255, 36));

  char res_buf[48];
  std::snprintf(res_buf, sizeof(res_buf), "%u x %u", fb_w, fb_h);
  char scale_buf[48];
  std::snprintf(scale_buf, sizeof(scale_buf), "%.2fx (%s)", double(sc), sc >= 1.5f ? "HiDPI" : "STANDARD");
  char aspect_buf[48];
  std::snprintf(aspect_buf, sizeof(aspect_buf), "%.2f:1", double(fw / fh));
  char gamma_buf[48];
  const float gamma_val = std::clamp(vm_number(vm, {"gamma", "display_gamma"}, 2.2f), 1.4f, 3.0f);
  std::snprintf(gamma_buf, sizeof(gamma_buf), "%.2f sRGB", double(gamma_val));

  const std::array<std::pair<const char*, std::string>, 5> rows = {{
      {"RESOLUTION", res_buf},
      {"UI SCALE", scale_buf},
      {"ASPECT RATIO", aspect_buf},
      {"TARGET GAMMA", gamma_buf},
      {"UI4 SCENE", std::string(scene_label)},
  }};

  const float r_start = tel_y0 + 44.0f * sc;
  const float r_step = std::min(29.0f * sc, std::max(18.0f * sc, (tel_y1 - 10.0f * sc - r_start) / float(rows.size())));
  ui::TextStyle rk_st{};
  rk_st.font = ui::Font::kB;
  rk_st.size = 12.0f * sc;
  rk_st.color = ui::rgba(176, 192, 212, 232);
  ui::TextStyle rv_st{};
  rv_st.font = ui::Font::kD;
  rv_st.size = 12.5f * sc;
  rv_st.align = ui::Align::kRight;
  rv_st.color = ui::rgba(250, 252, 255, 255);

  for (size_t i = 0; i < rows.size(); ++i) {
    const float y = r_start + float(i) * r_step;
    out_ui.text(gx0 + 16.0f * sc, y, rows[i].first, rk_st);
    out_ui.text(gx1 - 16.0f * sc, y, rows[i].second, rv_st);
  }
}

void draw_loading_progress_panel(ui::List& out_ui, const shift::ui::UiViewModel& vm, float anim_time, size_t tip_count,
                                 float fw, float fh, float sc, float pad, float card_x1) {
  const float max_pw = std::max(220.0f * sc, fw - (card_x1 + 32.0f * sc) - pad);
  const float prog_w = std::min(430.0f * sc, max_pw);
  const float px1 = fw - pad;
  const float px0 = px1 - prog_w;
  const float py0 = (fh - pad) - 96.0f * sc;

  float progress = vm_number(vm, {"loading_progress", "progress"}, -1.0f);
  if (progress < 0.0f) progress = 0.15f + 0.83f * std::fmod(anim_time * 0.14f, 1.0f);
  progress = std::clamp(progress, 0.0f, 1.0f);
  const int pct = std::clamp(int(std::lround(progress * 100.0f)), 0, 100);

  const float spin_a0 = std::fmod(anim_time * 4.5f, 6.2831853f);
  out_ui.arc(px0 + 11.0f * sc, py0 + 22.0f * sc, 8.5f * sc, 2.2f * sc, 0.0f, 6.2831853f, ui::rgba(255, 255, 255, 42),
             false);
  out_ui.arc(px0 + 11.0f * sc, py0 + 22.0f * sc, 8.5f * sc, 2.6f * sc, spin_a0, spin_a0 + 2.3f,
             ui::rgba(255, 134, 42, 250), true);

  ui::TextStyle lbl_st{};
  lbl_st.font = ui::Font::kD;
  lbl_st.size = 13.0f * sc;
  lbl_st.color = ui::rgba(220, 230, 244, 240);
  out_ui.text(px0 + 28.0f * sc, py0 + 16.0f * sc, "STREAMING WORLD", lbl_st);

  char pbuf[16];
  std::snprintf(pbuf, sizeof(pbuf), "%d%%", pct);
  ui::TextStyle pct_st{};
  pct_st.font = ui::Font::kE;
  pct_st.size = 28.0f * sc;
  pct_st.align = ui::Align::kRight;
  pct_st.color = ui::rgba(255, 255, 255, 255);
  out_ui.text(px1, py0 + 4.0f * sc, pbuf, pct_st);

  const float bar_y0 = py0 + 44.0f * sc;
  const float bar_h = 11.0f * sc;
  const float bar_r = bar_h * 0.5f;
  out_ui.rect(px0, bar_y0, px1, bar_y0 + bar_h, ui::rgba(16, 22, 34, 230), bar_r);
  out_ui.frame(px0, bar_y0, px1, bar_y0 + bar_h, ui::rgba(255, 255, 255, 58), 1.0f * sc, bar_r);
  const float fill_w = std::max(bar_h, prog_w * progress);
  out_ui.rect(px0, bar_y0, px0 + fill_w, bar_y0 + bar_h, ui::rgba(255, 148, 42, 252), bar_r,
              ui::rgba(244, 62, 74, 252));
  if (fill_w > 18.0f * sc) {
    out_ui.rect(px0 + fill_w - 14.0f * sc, bar_y0 + 1.5f * sc, px0 + fill_w - 2.0f * sc, bar_y0 + bar_h - 1.5f * sc,
                ui::rgba(255, 242, 212, 225), 3.0f * sc);
  }

  ui::TextStyle foot_st{};
  foot_st.font = ui::Font::kB;
  foot_st.size = 11.5f * sc;
  foot_st.align = ui::Align::kRight;
  foot_st.color = ui::rgba(176, 192, 212, 220);
  const std::string tip_meta =
      tip_count == 0u ? "PRESS [F2] TO CYCLE SCREENS" : ("LOADING DEFS: " + std::to_string(tip_count) + " TIPS READY");
  out_ui.text(px1, bar_y0 + 22.0f * sc, tip_meta, foot_st);
}

}  // namespace

void MultiGameUi4Host::render_title_screen(Renderer* renderer, Ui4GpuBridge& bridge, const shift::ui::UiViewModel& vm,
                                           uint32_t fb_w, uint32_t fb_h, ui::List& out_ui) {
  if (ui4::suppress_retail_fallback("120_P_PRE_SPLASH")) return;
  ui4::record_retail_fallback_draw("120_P_PRE_SPLASH");
  const float fw = float(std::max<uint32_t>(1u, fb_w));
  const float fh = float(std::max<uint32_t>(1u, fb_h));
  const float sc = std::min(fw / 1280.0f, fh / 720.0f);
  const float cx = fw * 0.5f;
  const float pulse = 0.5f + 0.5f * std::sin(map_anim_time_ * 3.2f);

  out_ui.fullscreen_band(0.0f, 0.0f, fw, 148.0f * sc, ui::rgba(8, 12, 20, 214), ui::rgba(8, 12, 20, 0));
  out_ui.fullscreen_band(0.0f, fh - 236.0f * sc, fw, fh, ui::rgba(8, 12, 20, 0), ui::rgba(8, 12, 20, 232));
  out_ui.fullscreen_band(0.0f, fh * 0.20f, fw, fh * 0.42f, ui::rgba(10, 14, 24, 18), ui::rgba(10, 14, 24, 88));
  out_ui.fullscreen_band(0.0f, fh * 0.42f, fw, fh * 0.62f, ui::rgba(10, 14, 24, 88), ui::rgba(10, 14, 24, 14));

  const Ui4AtlasSlot logo_slot = resolve_overlay_logo(renderer, bridge, vfs_, vm);
  float below_logo_y = fh * 0.43f;
  if (logo_slot.valid) {
    const float aspect = (logo_slot.h > 0u) ? (float(logo_slot.w) / float(logo_slot.h)) : 2.6f;
    float lh = 132.0f * sc;
    float lw = lh * aspect;
    const float max_lw = std::max(160.0f * sc, fw - 120.0f * sc);
    if (lw > max_lw) {
      lw = max_lw;
      lh = lw / std::max(0.25f, aspect);
    }
    const float ly0 = std::clamp(fh * 0.24f, 52.0f * sc, fh - 280.0f * sc);
    out_ui.image(cx - lw * 0.5f, ly0, cx + lw * 0.5f, ly0 + lh, logo_slot.uv, ui::rgba(255, 255, 255, 255));
    below_logo_y = ly0 + lh + 20.0f * sc;
  } else {
    const float title_y = std::clamp(fh * 0.28f, 76.0f * sc, fh - 280.0f * sc);
    ui::TextStyle over_st{};
    over_st.font = ui::Font::kD;
    over_st.size = 16.0f * sc;
    over_st.tracking = 0.22f;
    over_st.align = ui::Align::kCenter;
    over_st.color = ui::rgba(255, 198, 118, 240);
    out_ui.text(cx, title_y - 26.0f * sc, vm_string(vm, {"title_overline"}, "SHIFT ENGINE  //  RACING"), over_st);

    const std::string hero_title = vm_string(vm, {"title_heading"}, "FORZA HORIZON 2");
    ui::TextStyle title_st{};
    title_st.font = ui::Font::kE;
    title_st.size = 52.0f * sc;
    title_st.align = ui::Align::kCenter;
    title_st.color = ui::rgba(255, 255, 255, 255);
    ui::TextStyle title_sh = title_st;
    title_sh.color = ui::rgba(0, 0, 0, 195);
    out_ui.text(cx + 2.5f * sc, title_y + 3.0f * sc, hero_title, title_sh);
    out_ui.text(cx, title_y, hero_title, title_st);

    const float rule_hw = std::min(210.0f * sc, fw * 0.32f);
    const float rule_y = title_y + 62.0f * sc;
    out_ui.rect(cx - rule_hw, rule_y, cx + rule_hw, rule_y + 3.0f * sc, ui::rgba(255, 122, 34, 245), 1.5f * sc,
                ui::rgba(244, 58, 98, 245));
    below_logo_y = rule_y + 18.0f * sc;
  }

  const std::string subtitle = vm_string(vm, {"title_subtitle"}, "SOUTHERN EUROPE FESTIVAL");
  ui::TextStyle sub_st{};
  sub_st.font = ui::Font::kD;
  sub_st.size = 17.0f * sc;
  sub_st.tracking = 0.08f;
  sub_st.align = ui::Align::kCenter;
  sub_st.color = ui::rgba(255, 228, 178, 248);
  ui::TextStyle sub_sh = sub_st;
  sub_sh.color = ui::rgba(0, 0, 0, 175);
  out_ui.text(cx + 1.5f * sc, below_logo_y + 1.5f * sc, subtitle, sub_sh);
  out_ui.text(cx, below_logo_y, subtitle, sub_st);

  const float sub_w = ui::List::measure(subtitle, sub_st);
  const float line_len = 56.0f * sc;
  const float gap = 16.0f * sc;
  const float ly = below_logo_y + 8.5f * sc;
  if (cx - sub_w * 0.5f - gap - line_len >= 40.0f * sc) {
    out_ui.rect(cx - sub_w * 0.5f - gap - line_len, ly, cx - sub_w * 0.5f - gap, ly + 1.8f * sc,
                ui::rgba(255, 144, 56, 195));
    out_ui.rect(cx + sub_w * 0.5f + gap, ly, cx + sub_w * 0.5f + gap + line_len, ly + 1.8f * sc,
                ui::rgba(255, 144, 56, 195));
  }

  const std::string cta_label = vm_string(vm, {"cta_text"}, "[PRESS ENTER / A TO START]");
  ui::TextStyle cta_st{};
  cta_st.font = ui::Font::kE;
  cta_st.size = 16.5f * sc;
  cta_st.align = ui::Align::kCenter;
  cta_st.color = ui::rgba(255, 255, 255, 255);
  const float cta_h = 46.0f * sc;
  const float cta_w = std::clamp(ui::List::measure(cta_label, cta_st) + 64.0f * sc, 320.0f * sc, fw - 96.0f * sc);
  const float cta_x0 = cx - cta_w * 0.5f;
  const float cta_x1 = cx + cta_w * 0.5f;
  const float cta_y0 = fh - 166.0f * sc;
  const float cta_y1 = cta_y0 + cta_h;
  const float rad = cta_h * 0.5f;
  out_ui.shadow(cta_x0, cta_y0, cta_x1, cta_y1, ui::rgba(255, 104, 28, uint8_t(110 + 70 * pulse)), rad, 14.0f * sc);
  out_ui.rect(cta_x0, cta_y0, cta_x1, cta_y1, ui::rgba(255, 132, 34, 248), rad, ui::rgba(232, 62, 42, 248));
  out_ui.frame(cta_x0, cta_y0, cta_x1, cta_y1, ui::rgba(255, 234, 192, uint8_t(188 + 64 * pulse)), 1.6f * sc, rad);
  ui::TextStyle cta_sh = cta_st;
  cta_sh.color = ui::rgba(0, 0, 0, 175);
  const float text_y = cta_y0 + 0.5f * (cta_h - cta_st.size);
  out_ui.text(cx + 1.2f * sc, text_y + 1.2f * sc, cta_label, cta_sh);
  out_ui.text(cx, text_y, cta_label, cta_st);

  const float bar_h = 48.0f * sc;
  const float bar_y0 = fh - bar_h;
  out_ui.fullscreen_band(0.0f, bar_y0, fw, fh, ui::rgba(10, 14, 22, 224), ui::rgba(8, 11, 18, 242));
  out_ui.rect(0.0f, bar_y0, fw, bar_y0 + 1.5f * sc, ui::rgba(255, 134, 52, 185));
  const std::string edition =
      vm_string(vm, {"edition_bar"}, "TITLE UPDATE V2  -  10 LOCALES  -  PRESS [ESC] FOR FESTIVAL MENU");
  ui::TextStyle ed_st{};
  ed_st.font = ui::Font::kB;
  ed_st.size = 12.5f * sc;
  ed_st.align = ui::Align::kCenter;
  ed_st.color = ui::rgba(214, 224, 238, 235);
  out_ui.text(cx, bar_y0 + 0.5f * (bar_h - ed_st.size), edition, ed_st);
}

void MultiGameUi4Host::render_loading_screen(Renderer* renderer, Ui4GpuBridge& bridge, const shift::ui::UiViewModel& vm,
                                             uint32_t fb_w, uint32_t fb_h, ui::List& out_ui) {
  if (ui4::suppress_retail_fallback("2_C_INI_LOADING")) return;
  ui4::record_retail_fallback_draw("2_C_INI_LOADING");
  const float fw = float(std::max<uint32_t>(1u, fb_w));
  const float fh = float(std::max<uint32_t>(1u, fb_h));
  const float sc = std::min(fw / 1280.0f, fh / 720.0f);
  const float pad = 38.0f * sc;

  out_ui.fullscreen_backdrop(0.0f, 0.0f, fw, fh, ui::rgba(8, 12, 20, 152));
  out_ui.fullscreen_band(0.0f, 0.0f, fw, 128.0f * sc, ui::rgba(7, 10, 18, 225), ui::rgba(7, 10, 18, 0));
  out_ui.fullscreen_band(0.0f, fh - 252.0f * sc, fw, fh, ui::rgba(7, 10, 18, 0), ui::rgba(7, 10, 18, 242));

  const Ui4AtlasSlot logo_slot = resolve_overlay_logo(renderer, bridge, vfs_, vm);
  if (logo_slot.valid) {
    const float aspect = (logo_slot.h > 0u) ? (float(logo_slot.w) / float(logo_slot.h)) : 2.6f;
    float lh = 44.0f * sc;
    float lw = std::min(256.0f * sc, lh * aspect);
    lh = lw / std::max(0.25f, aspect);
    out_ui.image(pad, 30.0f * sc, pad + lw, 30.0f * sc + lh, logo_slot.uv, ui::rgba(255, 255, 255, 255));
  } else {
    const float by0 = 30.0f * sc;
    const float bw = 252.0f * sc;
    const float bh = 42.0f * sc;
    out_ui.rect(pad, by0, pad + bw, by0 + bh, ui::rgba(14, 19, 30, 226), 6.0f * sc);
    out_ui.rect(pad, by0 + 2.0f * sc, pad + 4.5f * sc, by0 + bh - 2.0f * sc, ui::rgba(255, 118, 36, 250), 2.0f * sc);
    out_ui.frame(pad, by0, pad + bw, by0 + bh, ui::rgba(255, 255, 255, 58), 1.2f * sc, 6.0f * sc);
    ui::TextStyle bst{};
    bst.font = ui::Font::kE;
    bst.size = 18.0f * sc;
    bst.color = ui::rgba(255, 255, 255, 255);
    out_ui.text(pad + 16.0f * sc, by0 + 12.0f * sc, vm_string(vm, {"title_heading"}, "FORZA HORIZON 2"), bst);
  }

  std::string dest = vm_string(vm, {"loading_destination", "destination"}, "");
  if (dest.empty()) {
    dest = "LOADING " + upper_ascii(vm_string(vm, {"track_name", "location"}, "ANTHEM")) + " // SOUTHERN EUROPE";
  }
  ui::TextStyle dst_st{};
  dst_st.font = ui::Font::kE;
  dst_st.size = 17.5f * sc;
  dst_st.align = ui::Align::kRight;
  dst_st.color = ui::rgba(255, 255, 255, 255);
  ui::TextStyle dst_sh = dst_st;
  dst_sh.color = ui::rgba(0, 0, 0, 185);
  out_ui.text(fw - pad + 1.5f * sc, 35.5f * sc, dest, dst_sh);
  out_ui.text(fw - pad, 34.0f * sc, dest, dst_st);
  const float dw = std::min(380.0f * sc, ui::List::measure(dest, dst_st));
  out_ui.rect(fw - pad - dw, 58.0f * sc, fw - pad, 60.5f * sc, ui::rgba(255, 122, 36, 238), 1.2f * sc);

  ui::TextStyle sub_st{};
  sub_st.font = ui::Font::kB;
  sub_st.size = 11.5f * sc;
  sub_st.align = ui::Align::kRight;
  sub_st.color = ui::rgba(190, 206, 226, 225);
  out_ui.text(fw - pad, 67.0f * sc,
              vm_string(vm, {"loading_subtitle"}, "HORIZON FESTIVAL ROAD TRIP  |  SOUTHERN EUROPE"), sub_st);

  const float card_w = std::min(620.0f * sc, fw * 0.52f);
  const float card_h = 152.0f * sc;
  const float card_x1 = pad + card_w;
  const float card_y1 = fh - pad;
  const float card_y0 = card_y1 - card_h;
  out_ui.shadow(pad, card_y0, card_x1, card_y1, ui::rgba(0, 0, 0, 175), 7.0f * sc, 14.0f * sc);
  out_ui.rect(pad, card_y0, card_x1, card_y1, ui::rgba(11, 16, 26, 226), 7.0f * sc, ui::rgba(16, 22, 34, 238));
  out_ui.rect(pad, card_y0 + 3.0f * sc, pad + 4.5f * sc, card_y1 - 3.0f * sc, ui::rgba(255, 122, 36, 250), 2.0f * sc,
              ui::rgba(244, 58, 98, 250));
  out_ui.frame(pad, card_y0, card_x1, card_y1, ui::rgba(255, 255, 255, 62), 1.2f * sc, 7.0f * sc);

  ui::TextStyle tt_st{};
  tt_st.font = ui::Font::kE;
  tt_st.size = 16.0f * sc;
  tt_st.color = ui::rgba(255, 192, 78, 255);
  out_ui.text(pad + 20.0f * sc, card_y0 + 18.0f * sc, vm_string(vm, {"loading_tip_title"}, "HORIZON FESTIVAL TIP"),
              tt_st);
  out_ui.rect(pad + 20.0f * sc, card_y0 + 44.0f * sc, card_x1 - 20.0f * sc, card_y0 + 45.2f * sc,
              ui::rgba(255, 255, 255, 38));

  ui::TextStyle tb_st{};
  tb_st.font = ui::Font::kB;
  tb_st.size = 13.5f * sc;
  tb_st.color = ui::rgba(234, 240, 248, 245);
  const std::string tip_body =
      vm_string(vm, {"loading_tip_body"}, "DRIFT, JUMP, AND WEAVE THROUGH TRAFFIC TO BUILD YOUR SKILL CHAIN.");
  float ty = card_y0 + 56.0f * sc;
  for (const auto& ln : wrap_text_lines(tip_body, tb_st, card_w - 42.0f * sc, 4u)) {
    out_ui.text(pad + 20.0f * sc, ty, ln, tb_st);
    ty += 20.5f * sc;
  }

  draw_loading_progress_panel(out_ui, vm, map_anim_time_, loading_tips_.size(), fw, fh, sc, pad, card_x1);
}

void MultiGameUi4Host::render_controls_screen(Renderer* renderer, Ui4GpuBridge& bridge,
                                              const shift::ui::UiViewModel& vm, uint32_t fb_w, uint32_t fb_h,
                                              ui::List& out_ui) {
  if (ui4::suppress_retail_fallback("H_CONTROLLER_LOADING_SCREEN")) return;
  ui4::record_retail_fallback_draw("H_CONTROLLER_LOADING_SCREEN");
  const float fw = float(std::max<uint32_t>(1u, fb_w));
  const float fh = float(std::max<uint32_t>(1u, fb_h));
  const float sc = std::min(fw / 1280.0f, fh / 720.0f);

  out_ui.fullscreen_backdrop(0.0f, 0.0f, fw, fh, ui::rgba(8, 12, 20, 216));

  const float header_h = 66.0f * sc;
  const float footer_h = 48.0f * sc;
  out_ui.fullscreen_band(0.0f, 0.0f, fw, header_h, ui::rgba(14, 19, 30, 238), ui::rgba(10, 14, 22, 220));
  out_ui.rect(0.0f, header_h - 2.5f * sc, fw, header_h, ui::rgba(255, 118, 36, 240), 0.0f, ui::rgba(244, 58, 98, 240));

  float hdr_x = 38.0f * sc;
  const Ui4AtlasSlot logo_slot = resolve_overlay_logo(renderer, bridge, vfs_, vm);
  if (logo_slot.valid) {
    const float lh = 34.0f * sc;
    const float lw =
        std::min(150.0f * sc, lh * ((logo_slot.h > 0u) ? (float(logo_slot.w) / float(logo_slot.h)) : 2.6f));
    out_ui.image(hdr_x, 0.5f * (header_h - lh), hdr_x + lw, 0.5f * (header_h + lh), logo_slot.uv,
                 ui::rgba(255, 255, 255, 255));
    hdr_x += lw + 18.0f * sc;
  }
  ui::TextStyle hst{};
  hst.font = ui::Font::kE;
  hst.size = 20.0f * sc;
  hst.color = ui::rgba(255, 255, 255, 255);
  out_ui.text(hdr_x, 22.0f * sc, "CONTROLS & DISPLAY CALIBRATION", hst);

  ui::TextStyle rst{};
  rst.font = ui::Font::kD;
  rst.size = 13.0f * sc;
  rst.align = ui::Align::kRight;
  rst.color = ui::rgba(255, 208, 112, 245);
  out_ui.text(fw - 38.0f * sc, 25.5f * sc, "CONTROLLER LAYOUT  //  GAMMA", rst);

  const float py0 = header_h + 24.0f * sc;
  const float py1 = fh - footer_h - 24.0f * sc;
  const float outer_m = 38.0f * sc;
  const float panel_gap = 26.0f * sc;
  const float inner_w = std::min(fw - 2.0f * outer_m, 1204.0f * sc);
  const float start_x = 0.5f * (fw - inner_w);
  const float left_w = inner_w * 0.54f;
  const float rx0 = start_x + left_w + panel_gap;
  const float rx1 = start_x + inner_w;

  draw_controls_bindings_panel(out_ui, start_x, py0, start_x + left_w, py1, sc);
  draw_glass_panel(out_ui, rx0, py0, rx1, py1, sc, "DISPLAY & GAMMA CALIBRATION", ui::rgba(66, 186, 255, 245));

  float ny = py0;
  draw_gamma_swatches_and_ramp(out_ui, rx0 + 20.0f * sc, rx1 - 20.0f * sc, py0, sc, ny);

  const std::string scene_label =
      slots_[size_t(MultiGameUiScreen::kControls)].loaded
          ? upper_ascii(basename_of(slots_[size_t(MultiGameUiScreen::kControls)].scene_stem))
          : "GPU OVERLAY";
  draw_display_telemetry_card(out_ui, vm, scene_label, fb_w, fb_h, fw, fh, sc, rx0 + 20.0f * sc, rx1 - 20.0f * sc, ny,
                              py1);

  const float fy0 = fh - footer_h;
  out_ui.fullscreen_band(0.0f, fy0, fw, fh, ui::rgba(12, 16, 24, 236), ui::rgba(8, 12, 18, 244));
  out_ui.rect(0.0f, fy0, fw, fy0 + 1.5f * sc, ui::rgba(255, 255, 255, 56));
  ui::TextStyle fl_st{};
  fl_st.font = ui::Font::kB;
  fl_st.size = 12.0f * sc;
  fl_st.color = ui::rgba(208, 220, 236, 238);
  out_ui.text(38.0f * sc, fy0 + 17.5f * sc, "INPUT PROFILE: STANDARD  |  GAMEPAD + KEYBOARD ACTIVE", fl_st);
  ui::TextStyle fr_st = fl_st;
  fr_st.align = ui::Align::kRight;
  fr_st.color = ui::rgba(176, 192, 214, 228);
  out_ui.text(fw - 38.0f * sc, fy0 + 17.5f * sc, "[ESC] PAUSE   [M] WORLD MAP   [F2] CYCLE SCREEN", fr_st);
}

}  // namespace carview
