#include "screens/engine_pause_menu.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "engine_overlay_ui.h"

namespace carview {
namespace {

const std::string& empty_label() {
  static const std::string kEmpty;
  return kEmpty;
}

std::string format_row_index(size_t idx) {
  char buf[8];
  std::snprintf(buf, sizeof(buf), "%02zu", idx + 1u);
  return buf;
}

std::string mode_badge_label(const EnginePauseMenuConfig& cfg) {
  if (cfg.in_race) return "IN RACE";
  if (cfg.showroom_mode) return "SHOWROOM";
  return "FREEROAM";
}

}  // namespace

void EnginePauseMenu::open(const EnginePauseMenuConfig& cfg) {
  cfg_ = cfg;
  open_ = true;
  selected_ = 0u;
  rebuild_rows(EnginePauseAction::kResume);
}

void EnginePauseMenu::close() {
  open_ = false;
}

void EnginePauseMenu::update_config(const EnginePauseMenuConfig& cfg) {
  const EnginePauseAction prev = selected_action();
  cfg_ = cfg;
  rebuild_rows(prev);
}

void EnginePauseMenu::rebuild_rows(EnginePauseAction preserve_action) {
  rows_.clear();
  rows_.reserve(8u);

  rows_.push_back({EnginePauseAction::kResume, "Resume", "Return immediately to the active session", "ESC", false});

  if (cfg_.in_race) {
    rows_.push_back(
        {EnginePauseAction::kRestartOrReset, "Restart Race", "Reset the event and return to the grid", {}, false});
  } else if (!cfg_.showroom_mode && cfg_.has_vehicle) {
    rows_.push_back({EnginePauseAction::kRestartOrReset,
                     "Reset Car to Road",
                     "Recover vehicle upright onto the nearest road",
                     {},
                     false});
  }

  rows_.push_back({EnginePauseAction::kEngineSettings, "Engine Settings",
                   "Display, audio, gameplay, controls & live performance", cfg_.perf_overlay_open ? "F3 ON" : "F6",
                   false});

  if (cfg_.has_world_map) {
    rows_.push_back({EnginePauseAction::kWorldMap, "World Map", "Inspect events, landmarks & fast travel", "M", false});
  }

  if (cfg_.has_festival_hub) {
    rows_.push_back(
        {EnginePauseAction::kFestivalHub, "Festival Hub", "Garage, upgrades, events & tuning workshop", {}, false});
  }

  if (!cfg_.showroom_mode && cfg_.has_vehicle) {
    rows_.push_back(
        {EnginePauseAction::kPhotoMode, "Photo Mode", "Freeze action and compose a free-camera shot", {}, false});
  }

  rows_.push_back({EnginePauseAction::kControls, "Controls", "Inspect gamepad layout & keyboard bindings", {}, false});
  rows_.push_back({EnginePauseAction::kExitToDesktop, "Exit to Desktop", "Save current settings and close Shift Engine",
                   "QUIT", true});

  selected_ = 0u;
  if (preserve_action == EnginePauseAction::kNone) return;
  for (size_t i = 0; i < rows_.size(); ++i) {
    if (rows_[i].action == preserve_action) {
      selected_ = i;
      break;
    }
  }
}

EnginePauseAction EnginePauseMenu::activate_selected() {
  if (rows_.empty() || selected_ >= rows_.size()) return EnginePauseAction::kNone;
  const EnginePauseAction act = rows_[selected_].action;
  if (act == EnginePauseAction::kResume) close();
  return act;
}

EnginePauseAction EnginePauseMenu::handle_nav(ShellNavInput nav) {
  if (!open_ || rows_.empty()) return EnginePauseAction::kNone;
  const size_t count = rows_.size();
  switch (nav) {
    case ShellNavInput::kUp:
      selected_ = (selected_ + count - 1u) % count;
      return EnginePauseAction::kNone;
    case ShellNavInput::kDown:
      selected_ = (selected_ + 1u) % count;
      return EnginePauseAction::kNone;
    case ShellNavInput::kConfirm:
      return activate_selected();
    case ShellNavInput::kBack:
      close();
      return EnginePauseAction::kResume;
    default:
      return EnginePauseAction::kNone;
  }
}

EnginePauseAction EnginePauseMenu::handle_pointer(float mx_px, float my_px, uint32_t fb_w, uint32_t fb_h, bool clicked,
                                                  const std::vector<ui::HitZone>& hits) {
  if (!open_ || fb_w == 0u || fb_h == 0u || rows_.empty()) return EnginePauseAction::kNone;
  ui::HitZone hz{};
  if (!ui::hit_test_zones(hits, mx_px, my_px, hz)) return EnginePauseAction::kNone;
  if (hz.group == ui::kHitCancel && clicked) {
    close();
    return EnginePauseAction::kResume;
  }
  if (hz.group == ui::kHitRow && hz.index >= 0 && static_cast<size_t>(hz.index) < rows_.size()) {
    selected_ = static_cast<size_t>(hz.index);
    if (clicked) return activate_selected();
  }
  return EnginePauseAction::kNone;
}

EnginePauseAction EnginePauseMenu::selected_action() const {
  if (rows_.empty() || selected_ >= rows_.size()) return EnginePauseAction::kNone;
  return rows_[selected_].action;
}

const std::string& EnginePauseMenu::row_label(size_t idx) const {
  return idx < rows_.size() ? rows_[idx].label : empty_label();
}

EnginePauseAction EnginePauseMenu::row_action(size_t idx) const {
  return idx < rows_.size() ? rows_[idx].action : EnginePauseAction::kNone;
}

void EnginePauseMenu::render(ui::List& out_ui, uint32_t fb_w, uint32_t fb_h) const {
  if (!open_ || fb_w == 0u || fb_h == 0u) return;

  const auto& t = overlay_ui::theme();
  const float fw = static_cast<float>(fb_w);
  const float fh = static_cast<float>(fb_h);
  const float s = fh / 720.0f;

  // Fullscreen dimming veil & subtle vignette framing.
  out_ui.fullscreen_backdrop(0.0f, 0.0f, fw, fh, ui::rgba(0, 0, 0, 146));
  out_ui.fullscreen_band(0.0f, 0.0f, fw, 110.0f * s, ui::rgba(0, 0, 0, 130), ui::rgba(0, 0, 0, 0));
  out_ui.fullscreen_band(0.0f, fh - 96.0f * s, fw, fh, ui::rgba(0, 0, 0, 0), ui::rgba(0, 0, 0, 165));

  const float card_w = std::clamp(520.0f * s, 320.0f * s, fw - 72.0f * s);
  const float hdr_h = 36.0f * s;
  const float meta_h = 34.0f * s;
  const float row_gap = 6.0f * s;
  const float avail_h = std::max(180.0f * s, fh - 150.0f * s);
  const float ideal_row_h = 46.0f * s;
  const float n_rows = static_cast<float>(std::max<size_t>(1u, rows_.size()));
  const float max_rows_h = std::max(100.0f * s, avail_h - hdr_h - meta_h - 24.0f * s);
  const float row_h = std::min(ideal_row_h, (max_rows_h - row_gap * (n_rows - 1.0f)) / n_rows);
  const float card_h = hdr_h + meta_h + 22.0f * s + n_rows * row_h + std::max(0.0f, n_rows - 1.0f) * row_gap;

  const float x0 = 0.5f * (fw - card_w);
  const float y0 = std::max(36.0f * s, 0.5f * (fh - 46.0f * s - card_h));
  const float x1 = x0 + card_w;
  const float y1 = y0 + card_h;

  const bool tilted = std::fabs(t.panel_tilt_rad) > 1e-4f;
  if (tilted) out_ui.turn(0.5f * (x0 + x1), 0.5f * (y0 + y1), t.panel_tilt_rad);

  overlay_ui::panel(out_ui, x0, y0, x1, y1, s, t.accent, t.accent_secondary);
  const std::string title = cfg_.title_label.empty() ? std::string("PAUSED") : cfg_.title_label;
  overlay_ui::header(out_ui, x0, y0, x1, y0 + hdr_h, s, title, t.display_name, t.accent);

  // Subtitle & mode/perf badges strip.
  const float meta_y0 = y0 + hdr_h + 6.0f * s;
  const float badge_h = 18.0f * s;
  float right_x = x1 - 12.0f * s;
  if (cfg_.perf_overlay_open) {
    const float pw =
        overlay_ui::badge(out_ui, right_x, meta_y0 + 3.0f * s, badge_h, s, "PERF F3", t.status_ok, 0, true);
    right_x -= (pw + 6.0f * s);
  }
  const uint32_t mode_col = cfg_.in_race ? t.accent : (cfg_.showroom_mode ? t.status_info : t.accent_secondary);
  const float mw =
      overlay_ui::badge(out_ui, right_x, meta_y0 + 3.0f * s, badge_h, s, mode_badge_label(cfg_), mode_col, 0, true);
  right_x -= (mw + 10.0f * s);

  const std::string sub = cfg_.subtitle.empty() ? std::string("SHIFT ENGINE SESSION") : cfg_.subtitle;
  ui::TextStyle sub_ts = overlay_ui::text_style(shift::ui::OverlayFontRole::kCaption, s, t.text_secondary);
  overlay_ui::fit_text(sub, sub_ts, std::max(60.0f * s, right_x - (x0 + 14.0f * s)), 7.5f * s);
  out_ui.text(x0 + 14.0f * s, meta_y0 + 0.5f * (meta_h - 6.0f * s - sub_ts.size), sub, sub_ts);

  // Dynamic pause rows.
  float ry = y0 + hdr_h + meta_h + 6.0f * s;
  for (size_t i = 0; i < rows_.size(); ++i) {
    const auto& entry = rows_[i];
    overlay_ui::RowParams rp{};
    rp.index_label = format_row_index(i);
    rp.label = entry.label;
    rp.subtitle = entry.subtitle;
    rp.badge_tag = entry.badge_tag;
    rp.selected = (i == selected_);
    if (entry.destructive) {
      rp.badge_color = t.status_err;
      if (rp.selected) rp.row_accent = t.status_err;
    } else if (entry.action == EnginePauseAction::kEngineSettings && cfg_.perf_overlay_open) {
      rp.badge_color = t.status_ok;
    } else {
      rp.badge_color = t.surface_header;
    }
    overlay_ui::row(out_ui, x0 + 12.0f * s, ry, x1 - 12.0f * s, ry + row_h, s, rp, static_cast<int>(i));
    ry += row_h + row_gap;
  }

  if (tilted) out_ui.unturn();

  const std::vector<overlay_ui::PromptItem> prompts = {
      {"A", "Select"},
      {"DPAD_UD", "Navigate"},
      {"B", "Resume"},
  };
  overlay_ui::prompt_bar(out_ui, prompts, fw, fh, 52.0f);
}

}  // namespace carview
