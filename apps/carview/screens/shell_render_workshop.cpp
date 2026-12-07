#include "screens/shell_host.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <utility>

#include "screens/shell_internal.h"
#include "shift/core/string_utils.h"

namespace carview {
using namespace shell_detail;
using shift::core::lower_ascii;
using shift::core::upper_ascii;

void MultiGameShell::render_upgrade_rows(ui::List& out_ui, float rx0, float list_y0, float rw, float ry1) const {
  const uint32_t accent = accent_color();
  constexpr size_t kVisibleUpgradeRows = 8;
  const size_t scroll_offset =
      (upgrade_cursor_ >= kVisibleUpgradeRows) ? (upgrade_cursor_ - kVisibleUpgradeRows + 1) : 0;
  const float row_step = 65.0f;
  const float row_h = 58.0f;

  for (size_t v = 0; v < kVisibleUpgradeRows && (scroll_offset + v) < kUpgradeCategoryCount; ++v) {
    const size_t c = scroll_offset + v;
    const float y0 = list_y0 + static_cast<float>(v) * row_step;
    const float y1 = y0 + row_h;
    if (y1 > ry1 - 8.0f) break;
    const bool sel = (c == upgrade_cursor_);
    const int tier = upgrade_tier(c);
    const int max_lv = max_upgrade_level(c);

    out_ui.rect(rx0 + 14.0f, y0, rx0 + rw - 14.0f, y1, sel ? ui::fade(accent, 0.28) : ui::rgba(255, 255, 255, 10),
                5.0f);
    if (sel) {
      out_ui.rect(rx0 + 14.0f, y0, rx0 + 19.0f, y1, accent, 2.0f);
      out_ui.frame(rx0 + 14.0f, y0, rx0 + rw - 14.0f, y1, ui::fade(accent, 0.72), 1.0f, 5.0f);
    }

    ui::TextStyle cst{};
    cst.size = 11.5f;
    cst.color = sel ? ui::rgba(255, 255, 255, 255) : ui::rgba(220, 228, 240, 240);
    cst.font = ui::Font::kE;
    draw_fitted_text(out_ui, rx0 + 26.0f, y0 + 9.0f, upgrade_specs()[c].name, cst, rw - 168.0f, 8.5f);

    const int pip_count = std::clamp(max_lv, 1, kMaxUpgradeTier);
    for (int p = 0; p < pip_count; ++p) {
      const float px0 = rx0 + 26.0f + static_cast<float>(p) * 28.0f;
      out_ui.rect(px0, y0 + 34.0f, px0 + 22.0f, y0 + 42.0f,
                  (p < tier) ? ui::rgba(92, 224, 142, 245) : ui::rgba(46, 56, 72, 220), 2.0f);
    }

    std::string tier_lbl;
    if (const ShellUpgradeOption* fitted_opt = find_catalog_option(c, tier); fitted_opt && !fitted_opt->label.empty()) {
      tier_lbl = upper_ascii(fitted_opt->label);
    } else if (c == static_cast<size_t>(UpgradeCategory::kEngineSwap)) {
      tier_lbl = engine_swap_tier_names()[static_cast<size_t>(std::clamp(tier, 0, 3))];
    } else if (c == static_cast<size_t>(UpgradeCategory::kDrivetrainSwap)) {
      tier_lbl = drivetrain_swap_tier_names()[static_cast<size_t>(std::clamp(tier, 0, 3))];
    } else if (c == static_cast<size_t>(UpgradeCategory::kAspirationSwap)) {
      tier_lbl = aspiration_swap_tier_names()[static_cast<size_t>(std::clamp(tier, 0, 3))];
    } else {
      tier_lbl = tier_names()[static_cast<size_t>(std::clamp(tier, 0, kMaxUpgradeTier))];
    }

    ui::TextStyle tr_st{};
    tr_st.size = 9.0f;
    tr_st.color = (tier >= max_lv) ? ui::rgba(116, 236, 158, 255) : ui::rgba(176, 194, 214, 235);
    tr_st.font = ui::Font::kB;
    draw_fitted_text(out_ui, rx0 + 116.0f, y0 + 33.5f, tier_lbl, tr_st, 110.0f, 7.2f);

    ui::TextStyle r1{};
    r1.size = 10.0f;
    r1.align = ui::Align::kRight;
    r1.font = ui::Font::kD;
    if (tier >= max_lv) {
      r1.color = ui::rgba(116, 236, 158, 255);
      draw_fitted_text(out_ui, rx0 + rw - 22.0f, y0 + 12.0f, "MAX TIER", r1, 118.0f, 7.8f);
      continue;
    }

    const uint64_t cost = next_upgrade_cost(c, tier);
    const int delta = next_upgrade_pi_delta(c, tier);
    if (cost == 0) {
      r1.color = ui::rgba(116, 236, 158, 255);
      draw_fitted_text(out_ui, rx0 + rw - 22.0f, y0 + 10.0f, "FREE (100%)", r1, 128.0f, 7.8f);
    } else {
      r1.color = (credits_ >= cost) ? ui::rgba(252, 212, 86, 255) : ui::rgba(236, 108, 102, 240);
      draw_fitted_text(out_ui, rx0 + rw - 22.0f, y0 + 10.0f, format_credits(cost), r1, 128.0f, 7.8f);
    }

    char dbuf[24];
    std::snprintf(dbuf, sizeof(dbuf), "+%d PI", delta);
    ui::TextStyle r2{};
    r2.size = 9.5f;
    r2.color = ui::rgba(116, 236, 158, 250);
    r2.align = ui::Align::kRight;
    r2.font = ui::Font::kD;
    draw_fitted_text(out_ui, rx0 + rw - 22.0f, y0 + 31.0f, dbuf, r2, 96.0f, 7.5f);
  }
}

void MultiGameShell::render_tuning_sliders(ui::List& out_ui, float rx0, float list_y0, float rw, float ry1) const {
  const uint32_t accent = accent_color();
  struct SliderRow {
    const char* name;
    double val;
    double min_v;
    double max_v;
    std::string formatted;
  };
  auto fmt = [](const char* pattern, double v) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), pattern, v);
    return std::string(buf);
  };
  const std::array<SliderRow, kTuningSliderCount> sliders = {{
      {"TYRE PSI FRONT", tuning_.tyre_psi_front, 15.0, 55.0, fmt("%.1f PSI", tuning_.tyre_psi_front)},
      {"TYRE PSI REAR", tuning_.tyre_psi_rear, 15.0, 55.0, fmt("%.1f PSI", tuning_.tyre_psi_rear)},
      {"FINAL DRIVE", tuning_.final_drive, 2.20, 6.10, fmt("%.2f :1", tuning_.final_drive)},
      {"DOWNFORCE FRONT", tuning_.downforce_front_n, 100.0, 1800.0, fmt("%.0f N", tuning_.downforce_front_n)},
      {"DOWNFORCE REAR", tuning_.downforce_rear_n, 150.0, 2400.0, fmt("%.0f N", tuning_.downforce_rear_n)},
      {"BRAKE BALANCE", tuning_.brake_balance_front, 0.30, 0.75, fmt("%.0f%% F", tuning_.brake_balance_front * 100.0)},
      {"DIFF ACCEL REAR", tuning_.diff_accel_rear, 0.00, 1.00, fmt("%.0f%%", tuning_.diff_accel_rear * 100.0)},
      {"CAMBER FRONT", tuning_.camber_front_deg, -5.0, 5.0, fmt("%.1f DEG", tuning_.camber_front_deg)},
      {"CAMBER REAR", tuning_.camber_rear_deg, -5.0, 5.0, fmt("%.1f DEG", tuning_.camber_rear_deg)},
      {"ARB FRONT", tuning_.arb_front, 1.0, 65.0, fmt("%.1f", tuning_.arb_front)},
      {"ARB REAR", tuning_.arb_rear, 1.0, 65.0, fmt("%.1f", tuning_.arb_rear)},
      {"SPRING FRONT", tuning_.spring_front_n_per_mm, 40.0, 260.0, fmt("%.0f N/MM", tuning_.spring_front_n_per_mm)},
      {"SPRING REAR", tuning_.spring_rear_n_per_mm, 40.0, 260.0, fmt("%.0f N/MM", tuning_.spring_rear_n_per_mm)},
      {"RIDE HEIGHT F", tuning_.ride_height_front_m, -0.06, 0.06,
       fmt("%+.0f MM", tuning_.ride_height_front_m * 1000.0)},
      {"DIFF DECEL REAR", tuning_.diff_decel_rear, 0.00, 1.00, fmt("%.0f%%", tuning_.diff_decel_rear * 100.0)},
      {"DIFF CENTER SPLIT", tuning_.diff_center_split, 0.00, 1.00, fmt("%.0f%% R", tuning_.diff_center_split * 100.0)},
  }};

  constexpr size_t kVisibleTuningRows = 7;
  const size_t scroll_offset = (tuning_cursor_ >= kVisibleTuningRows) ? (tuning_cursor_ - kVisibleTuningRows + 1) : 0;
  const float row_step = 73.0f;
  const float row_h = 65.0f;
  for (size_t v = 0; v < kVisibleTuningRows && (scroll_offset + v) < sliders.size(); ++v) {
    const size_t i = scroll_offset + v;
    const float y0 = list_y0 + static_cast<float>(v) * row_step;
    const float y1 = y0 + row_h;
    if (y1 > ry1 - 8.0f) break;
    const bool sel = (i == tuning_cursor_);

    out_ui.rect(rx0 + 14.0f, y0, rx0 + rw - 14.0f, y1, sel ? ui::fade(accent, 0.28) : ui::rgba(255, 255, 255, 10),
                5.0f);
    if (sel) {
      out_ui.rect(rx0 + 14.0f, y0, rx0 + 19.0f, y1, accent, 2.0f);
      out_ui.frame(rx0 + 14.0f, y0, rx0 + rw - 14.0f, y1, ui::fade(accent, 0.72), 1.0f, 5.0f);
    }

    ui::TextStyle nst{};
    nst.size = 10.5f;
    nst.color = sel ? ui::rgba(255, 255, 255, 255) : ui::rgba(210, 222, 236, 238);
    nst.font = ui::Font::kB;
    draw_fitted_text(out_ui, rx0 + 26.0f, y0 + 10.0f, sliders[i].name, nst, rw - 160.0f, 8.0f);

    ui::TextStyle vst{};
    vst.size = 11.0f;
    vst.color = sel ? ui::rgba(252, 212, 86, 255) : ui::rgba(232, 240, 250, 245);
    vst.align = ui::Align::kRight;
    vst.font = ui::Font::kD;
    draw_fitted_text(out_ui, rx0 + rw - 22.0f, y0 + 10.0f,
                     sel ? ("< " + sliders[i].formatted + " >") : sliders[i].formatted, vst, 128.0f, 8.0f);

    const float sx0 = rx0 + 26.0f;
    const float sx1 = rx0 + rw - 24.0f;
    const float sy = y0 + 38.0f;
    const float span = std::max(1e-6f, static_cast<float>(sliders[i].max_v - sliders[i].min_v));
    const float t = std::clamp(static_cast<float>(sliders[i].val - sliders[i].min_v) / span, 0.0f, 1.0f);
    out_ui.rect(sx0, sy, sx1, sy + 8.0f, ui::rgba(36, 46, 62, 230), 3.0f);
    out_ui.rect(sx0, sy, sx0 + (sx1 - sx0) * t, sy + 8.0f, accent, 3.0f);
    const float knob_x = sx0 + (sx1 - sx0) * t;
    out_ui.rect(knob_x - 3.0f, sy - 3.0f, knob_x + 3.0f, sy + 11.0f, ui::rgba(252, 253, 255, 255), 2.0f);
  }
}

void MultiGameShell::render_workshop_benchmark_card(ui::List& out_ui, float cx0, float cy0, float cw, float ch) const {
  const uint32_t accent = accent_color();
  const ShellCarEntry* car = active_car();

  out_ui.shadow(cx0, cy0, cx0 + cw, cy0 + ch, ui::rgba(0, 0, 0, 120), 8.0f, 8.0f);
  out_ui.rect(cx0, cy0, cx0 + cw, cy0 + ch, card_bg_top(), 8.0f, card_bg_bottom());
  out_ui.frame(cx0, cy0, cx0 + cw, cy0 + ch, card_border_color(), 1.0f, 8.0f);
  out_ui.rect(cx0 + cw - 4.0f, cy0, cx0 + cw, cy0 + ch, accent, 2.0f);

  ui::TextStyle tag_st{};
  tag_st.size = 9.0f;
  tag_st.color = accent;
  tag_st.font = ui::Font::kE;
  draw_fitted_text(out_ui, cx0 + 18.0f, cy0 + 16.0f, (upgrade_tab_ == 0) ? "UPGRADE PREVIEW" : "LIVE BENCHMARKS",
                   tag_st, cw - 38.0f, 7.5f);

  float name_x = cx0 + 18.0f;
  float name_max_w = cw - 38.0f;
  if (car != nullptr && car->has_make_logo) {
    draw_make_logo_icon(out_ui, cx0 + 18.0f, cy0 + 31.0f, 28.0f, 22.0f, car->make_logo_uv);
    name_x = cx0 + 52.0f;
    name_max_w = cw - 72.0f;
  }
  ui::TextStyle nm_st{};
  nm_st.size = 13.0f;
  nm_st.color = ui::rgba(250, 252, 255, 255);
  nm_st.font = ui::Font::kE;
  draw_fitted_text(out_ui, name_x, cy0 + 35.0f, car ? car->display_name : std::string("ACTIVE VEHICLE"), nm_st,
                   name_max_w, 8.5f);

  const int cur_pi = active_car_pi();
  draw_class_pi_badge(out_ui, cx0 + 18.0f, cy0 + 60.0f, 22.0f, class_letter_for_pi(game_id_, cur_pi), cur_pi);

  std::array<float, 5> cur_stats = car ? car->stats_0_10 : std::array<float, 5>{6.5f, 6.2f, 6.8f, 6.4f, 6.0f};
  std::array<float, 5> next_stats = cur_stats;
  bool have_preview = false;

  if (upgrade_tab_ == 0) {
    const int tier = upgrade_tier(upgrade_cursor_);
    const int max_lv = max_upgrade_level(upgrade_cursor_);
    if (tier < max_lv) {
      const int delta = next_upgrade_pi_delta(upgrade_cursor_, tier);
      const int proj_pi = std::clamp(cur_pi + delta, 100, 999);
      ui::TextStyle arr_st{};
      arr_st.size = 12.0f;
      arr_st.color = ui::rgba(116, 238, 158, 255);
      arr_st.font = ui::Font::kD;
      draw_fitted_text(out_ui, cx0 + 100.0f, cy0 + 64.0f, "->", arr_st, 22.0f, 8.5f);
      draw_class_pi_badge(out_ui, cx0 + 124.0f, cy0 + 60.0f, 22.0f, class_letter_for_pi(game_id_, proj_pi), proj_pi);

      char dtxt[32];
      std::snprintf(dtxt, sizeof(dtxt), "+%d PI", delta);
      ui::TextStyle dst{};
      dst.size = 11.0f;
      dst.color = ui::rgba(116, 238, 158, 255);
      dst.align = ui::Align::kRight;
      dst.font = ui::Font::kD;
      draw_fitted_text(out_ui, cx0 + cw - 18.0f, cy0 + 65.0f, dtxt, dst, 64.0f, 8.0f);

      const float step_frac = 1.0f / static_cast<float>(std::max(1, max_lv));
      for (size_t s = 0; s < 5; ++s) {
        next_stats[s] =
            std::clamp(cur_stats[s] + upgrade_specs()[upgrade_cursor_].max_stat_bonus[s] * step_frac, 1.0f, 10.0f);
      }
      have_preview = true;
    }

    const ShellUpgradeOption* next_opt = find_catalog_option(upgrade_cursor_, tier + 1);
    const std::string desc_str = (next_opt && !next_opt->description.empty())
                                     ? upper_ascii(next_opt->description)
                                     : std::string(upgrade_specs()[upgrade_cursor_].short_desc);
    ui::TextStyle desc_st{};
    desc_st.size = 8.8f;
    desc_st.color = ui::rgba(164, 184, 206, 235);
    desc_st.font = ui::Font::kB;
    draw_fitted_text(out_ui, cx0 + 18.0f, cy0 + 94.0f, desc_str, desc_st, cw - 36.0f, 7.2f);
  }

  out_ui.rect(cx0 + 18.0f, cy0 + 114.0f, cx0 + cw - 18.0f, cy0 + 115.0f, ui::rgba(255, 255, 255, 28));
  render_stat_bars(out_ui, cx0 + 18.0f, cy0 + 128.0f, cw - 36.0f, cur_stats, have_preview ? &next_stats : nullptr);
  out_ui.rect(cx0 + 18.0f, cy0 + 266.0f, cx0 + cw - 18.0f, cy0 + 267.0f, ui::rgba(255, 255, 255, 28));

  const BenchmarkReadout bm = compute_live_benchmarks(car);
  auto draw_bm = [&](float y, const char* k, const std::string& v, uint32_t vcol) {
    ui::TextStyle kst{};
    kst.size = 9.5f;
    kst.color = ui::rgba(156, 174, 196, 232);
    kst.font = ui::Font::kB;
    draw_fitted_text(out_ui, cx0 + 18.0f, y, k, kst, cw * 0.44f, 7.5f);
    ui::TextStyle vst{};
    vst.size = 11.5f;
    vst.color = vcol;
    vst.align = ui::Align::kRight;
    vst.font = ui::Font::kD;
    draw_fitted_text(out_ui, cx0 + cw - 18.0f, y - 1.0f, v, vst, cw * 0.48f, 8.0f);
  };
  char b0[32], b1[32], b2[32], b3[32];
  std::snprintf(b0, sizeof(b0), "%.2f S", bm.zero_to_100_s);
  std::snprintf(b1, sizeof(b1), "%.0f KM/H", bm.top_speed_kmh);
  std::snprintf(b2, sizeof(b2), "%.2f G", bm.lat_g_120);
  std::snprintf(b3, sizeof(b3), "%s %d", bm.class_letter.c_str(), bm.pi);

  draw_bm(cy0 + 282.0f, "0-100 KM/H", b0, ui::rgba(248, 250, 255, 255));
  draw_bm(cy0 + 312.0f, "TOP SPEED", b1, ui::rgba(248, 250, 255, 255));
  draw_bm(cy0 + 342.0f, "LATERAL G", b2, ui::rgba(124, 216, 252, 255));
  draw_bm(cy0 + 372.0f, "CLASS / PI", b3, ui::rgba(252, 212, 86, 255));

  const float by0 = cy0 + ch - 58.0f;
  out_ui.rect(cx0 + 18.0f, by0, cx0 + cw - 18.0f, cy0 + ch - 18.0f, accent, 5.0f);
  ui::TextStyle bst{};
  bst.size = 10.5f;
  bst.color = ui::rgba(255, 255, 255, 255);
  bst.align = ui::Align::kCenter;
  bst.font = ui::Font::kE;
  draw_fitted_text(out_ui, cx0 + 0.5f * cw, by0 + 14.0f,
                   (upgrade_tab_ == 0) ? "ENTER - BUY & INSTALL" : "ENTER - SAVE & APPLY", bst, cw - 44.0f, 8.0f);
}

void MultiGameShell::render_upgrade_tuning(ui::List& out_ui, float vw, float vh) const {
  const uint32_t accent = accent_color();
  const float rx0 = 20.0f;
  const float ry0 = 68.0f;
  const float rw = std::min(404.0f, vw * 0.34f);
  const float ry1 = vh - 48.0f;
  out_ui.shadow(rx0, ry0, rx0 + rw, ry1, ui::rgba(0, 0, 0, 128), 8.0f, 8.0f);
  out_ui.rect(rx0, ry0, rx0 + rw, ry1, card_bg_top(), 8.0f, card_bg_bottom());
  out_ui.frame(rx0, ry0, rx0 + rw, ry1, card_border_color(), 1.0f, 8.0f);
  out_ui.rect(rx0, ry0, rx0 + 4.0f, ry1, accent, 2.0f);

  const float tab_y0 = ry0 + 14.0f;
  const float tab_h = 30.0f;
  const float tab_w = 0.5f * (rw - 36.0f);
  for (int t = 0; t < 2; ++t) {
    const float tx0 = rx0 + 14.0f + static_cast<float>(t) * (tab_w + 8.0f);
    const bool active = (upgrade_tab_ == t);
    out_ui.rect(tx0, tab_y0, tx0 + tab_w, tab_y0 + tab_h, active ? accent : ui::rgba(28, 36, 50, 225), 4.0f);
    ui::TextStyle tst{};
    tst.size = 11.0f;
    tst.color = active ? ui::rgba(255, 255, 255, 255) : ui::rgba(176, 192, 212, 230);
    tst.align = ui::Align::kCenter;
    tst.font = ui::Font::kE;
    draw_fitted_text(out_ui, tx0 + 0.5f * tab_w, tab_y0 + 9.5f, (t == 0) ? "UPGRADES" : "TUNING", tst, tab_w - 12.0f,
                     8.0f);
  }
  out_ui.rect(rx0 + 14.0f, tab_y0 + tab_h + 10.0f, rx0 + rw - 14.0f, tab_y0 + tab_h + 11.0f,
              ui::rgba(255, 255, 255, 28));

  const float list_y0 = tab_y0 + tab_h + 18.0f;
  if (upgrade_tab_ == 0) {
    render_upgrade_rows(out_ui, rx0, list_y0, rw, ry1);
  } else {
    render_tuning_sliders(out_ui, rx0, list_y0, rw, ry1);
  }

  const float cw = std::min(300.0f, vw * 0.25f);
  const float cx0 = vw - 20.0f - cw;
  if (cx0 > rx0 + rw + 80.0f) {
    render_workshop_benchmark_card(out_ui, cx0, 68.0f, cw, 472.0f);
  }
}

}  // namespace carview
