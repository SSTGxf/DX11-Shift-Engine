#include "screens/shell_host.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <string>

#include "screens/shell_internal.h"
#include "shift/core/string_utils.h"

namespace carview {
using namespace shell_detail;

namespace {

void apply_tuning_slider_value(drive::MotorsportTuning& tuning, size_t idx, double t) {
  switch (idx) {
    case 0:
      tuning.tyre_psi_front = quantize_slider(15.0, 55.0, 0.5, t);
      break;
    case 1:
      tuning.tyre_psi_rear = quantize_slider(15.0, 55.0, 0.5, t);
      break;
    case 2:
      tuning.final_drive = quantize_slider(2.20, 6.10, 0.05, t);
      break;
    case 3:
      tuning.downforce_front_n = quantize_slider(100.0, 1800.0, 25.0, t);
      break;
    case 4:
      tuning.downforce_rear_n = quantize_slider(150.0, 2400.0, 25.0, t);
      break;
    case 5:
      tuning.brake_balance_front = quantize_slider(0.30, 0.75, 0.02, t);
      break;
    case 6:
      tuning.diff_accel_rear = quantize_slider(0.00, 1.00, 0.05, t);
      break;
    case 7:
      tuning.camber_front_deg = quantize_slider(-5.0, 5.0, 0.1, t);
      break;
    case 8:
      tuning.camber_rear_deg = quantize_slider(-5.0, 5.0, 0.1, t);
      break;
    case 9:
      tuning.arb_front = quantize_slider(1.0, 65.0, 1.0, t);
      break;
    case 10:
      tuning.arb_rear = quantize_slider(1.0, 65.0, 1.0, t);
      break;
    case 11:
      tuning.spring_front_n_per_mm = quantize_slider(40.0, 260.0, 5.0, t);
      break;
    case 12:
      tuning.spring_rear_n_per_mm = quantize_slider(40.0, 260.0, 5.0, t);
      break;
    case 13:
      tuning.ride_height_front_m = quantize_slider(-0.06, 0.06, 0.005, t);
      break;
    case 14:
      tuning.diff_decel_rear = quantize_slider(0.00, 1.00, 0.05, t);
      break;
    case 15:
      tuning.diff_center_split = quantize_slider(0.00, 1.00, 0.05, t);
      break;
    default:
      break;
  }
}

void apply_vinyl_slider_value(cars::livery::VinylLayer& layer, size_t s, double t) {
  if (s == 0)
    layer.x = static_cast<float>(quantize_slider(0.0, 1.0, 0.05, t));
  else if (s == 1)
    layer.y = static_cast<float>(quantize_slider(0.0, 1.0, 0.05, t));
  else if (s == 2) {
    const float sc = static_cast<float>(quantize_slider(0.05, 0.95, 0.05, t));
    layer.scale_x = sc;
    layer.scale_y = sc;
  } else if (s == 3) {
    layer.rotation_deg = static_cast<float>(quantize_slider(0.0, 355.0, 5.0, t));
  }
}

}  // namespace

ShellStepResult MultiGameShell::handle_pointer_upgrade_tuning(float lx, float ly, float vw, float vh, bool clicked) {
  ShellStepResult res{};
  const float rx0 = 20.0f, ry0 = 68.0f, rw = std::min(404.0f, vw * 0.34f), ry1 = vh - 48.0f;
  const float tab_y0 = ry0 + 14.0f, tab_h = 30.0f, tab_w = 0.5f * (rw - 36.0f);

  for (int t = 0; t < 2; ++t) {
    const float tx0 = rx0 + 14.0f + static_cast<float>(t) * (tab_w + 8.0f);
    if (point_in_rect(lx, ly, tx0, tab_y0, tx0 + tab_w, tab_y0 + tab_h)) {
      if (clicked) upgrade_tab_ = t;
      return res;
    }
  }

  const float list_y0 = tab_y0 + tab_h + 18.0f;
  if (upgrade_tab_ == 0) {
    constexpr size_t kVis = 8;
    const size_t off = (upgrade_cursor_ >= kVis) ? (upgrade_cursor_ - kVis + 1) : 0;
    for (size_t v = 0; v < kVis && (off + v) < kUpgradeCategoryCount; ++v) {
      const float y0 = list_y0 + static_cast<float>(v) * 65.0f;
      if (y0 + 58.0f > ry1 - 8.0f) break;
      if (point_in_rect(lx, ly, rx0 + 14.0f, y0, rx0 + rw - 14.0f, y0 + 58.0f)) {
        upgrade_cursor_ = off + v;
        if (clicked) return handle_input(ShellNavInput::kConfirm);
        return res;
      }
    }
  } else {
    constexpr size_t kVis = 7;
    const size_t off = (tuning_cursor_ >= kVis) ? (tuning_cursor_ - kVis + 1) : 0;
    const float sx0 = rx0 + 26.0f, sx1 = rx0 + rw - 24.0f;
    for (size_t v = 0; v < kVis && (off + v) < kTuningSliderCount; ++v) {
      const float y0 = list_y0 + static_cast<float>(v) * 73.0f;
      if (y0 + 65.0f > ry1 - 8.0f) break;
      if (point_in_rect(lx, ly, rx0 + 14.0f, y0, rx0 + rw - 14.0f, y0 + 65.0f)) {
        tuning_cursor_ = off + v;
        if (clicked) {
          const double t = static_cast<double>(std::clamp((lx - sx0) / std::max(1.0f, sx1 - sx0), 0.0f, 1.0f));
          apply_tuning_slider_value(tuning_, off + v, t);
          dirty_physics_rebuild_ = true;
          res.apply_tuning = true;
          res.dirty_physics_rebuild = true;
          status_banner_ = "LIVE TUNING UPDATED";
        }
        return res;
      }
    }
  }

  const float cw = std::min(300.0f, vw * 0.25f), cx0 = vw - 20.0f - cw, cy0 = 68.0f, ch = 472.0f;
  if (cx0 > rx0 + rw + 80.0f &&
      point_in_rect(lx, ly, cx0 + 18.0f, cy0 + ch - 58.0f, cx0 + cw - 18.0f, cy0 + ch - 18.0f)) {
    if (clicked) return handle_input(ShellNavInput::kConfirm);
  }
  return res;
}

bool MultiGameShell::handle_pointer_livery_paint(float lx, float ly, float vw, float vh, bool clicked,
                                                 ShellStepResult& res) {
  const LiveryEditorLayout L = compute_livery_layout(vw, vh);
  for (size_t i = 0; i < kPaintFinishCount; ++i) {
    const float fw = (i < 3) ? ((L.inner_w - 2.0f * L.finish_gap) / 3.0f) : ((L.inner_w - L.finish_gap) / 2.0f);
    const float fx0 = L.inner_x0 + static_cast<float>(i < 3 ? i : (i - 3)) * (fw + L.finish_gap);
    const float fy0 = (i < 3) ? L.finish_y0 : (L.finish_y0 + L.finish_h + L.finish_gap);
    if (point_in_rect(lx, ly, fx0, fy0, fx0 + fw, fy0 + L.finish_h)) {
      livery_paint_row_ = 0;
      if (clicked) {
        apply_livery_finish(i);
        res.apply_custom_livery = true;
      }
      return true;
    }
  }

  const float sw_w = (L.inner_w - 4.0f * L.swatch_gap) / 5.0f;
  for (size_t i = 0; i < kPaintSwatchCount; ++i) {
    const float sx0 = L.inner_x0 + static_cast<float>(i % 5) * (sw_w + L.swatch_gap);
    const float sy0 = L.swatch_y0 + static_cast<float>(i / 5) * (L.swatch_cell_h + L.swatch_gap);
    if (point_in_rect(lx, ly, sx0, sy0, sx0 + sw_w, sy0 + L.swatch_cell_h)) {
      livery_paint_row_ = 1;
      if (clicked) {
        apply_livery_swatch(i);
        res.apply_custom_livery = true;
      }
      return true;
    }
  }

  const float pw = (L.inner_w - L.preset_gap) / 2.0f;
  for (size_t i = 0; i < kLiveryPresetCount; ++i) {
    const float px0 = L.inner_x0 + static_cast<float>(i % 2) * (pw + L.preset_gap);
    const float py0 = L.preset_y0 + static_cast<float>(i / 2) * (L.preset_h + L.preset_gap);
    if (point_in_rect(lx, ly, px0, py0, px0 + pw, py0 + L.preset_h)) {
      livery_paint_row_ = 2;
      livery_preset_idx_ = i;
      if (clicked) {
        load_livery_preset(i);
        res.apply_custom_livery = true;
      }
      return true;
    }
  }
  return false;
}

bool MultiGameShell::handle_pointer_livery_vinyls(float lx, float ly, float vw, float vh, bool clicked,
                                                  ShellStepResult& res) {
  const LiveryEditorLayout L = compute_livery_layout(vw, vh);
  const float sh_w = (L.inner_w - 3.0f * L.shape_gap) / 4.0f;
  for (size_t i = 0; i < kVinylShapeCount; ++i) {
    const float sx0 = L.inner_x0 + static_cast<float>(i % 4) * (sh_w + L.shape_gap);
    const float sy0 = L.shape_y0 + static_cast<float>(i / 4) * (L.shape_h + L.shape_gap);
    if (point_in_rect(lx, ly, sx0, sy0, sx0 + sh_w, sy0 + L.shape_h)) {
      livery_vinyl_row_ = 0;
      if (clicked) {
        livery_shape_idx_ = i;
        status_banner_ = std::string("SHAPE: ") + vinyl_shapes()[i].full_name;
      }
      return true;
    }
  }
  for (size_t s = 0; s < 4; ++s) {
    const float sy0 = L.slider_y0 + static_cast<float>(s) * L.slider_step;
    if (!point_in_rect(lx, ly, L.inner_x0, sy0, L.inner_x0 + L.inner_w, sy0 + L.slider_h)) continue;
    livery_vinyl_row_ = 1 + s;
    if (clicked && !livery_doc_.layers.empty()) {
      const double t = static_cast<double>(
          std::clamp((lx - L.slider_track_x0) / std::max(1.0f, L.slider_track_x1 - L.slider_track_x0), 0.0f, 1.0f));
      apply_vinyl_slider_value(livery_doc_.layers[std::min(livery_layer_cursor_, livery_doc_.layers.size() - 1)], s, t);
      res.apply_custom_livery = true;
      status_banner_ = "TRANSFORM UPDATED - LIVE REBAKE";
    } else if (clicked) {
      status_banner_ = "STAMP A VINYL LAYER FIRST";
    }
    return true;
  }
  const float iw = (L.inner_w - 7.0f * L.ink_gap) / 8.0f;
  for (size_t i = 0; i < kVinylInkCount; ++i) {
    const float ix0 = L.inner_x0 + static_cast<float>(i) * (iw + L.ink_gap);
    if (!point_in_rect(lx, ly, ix0, L.ink_y0, ix0 + iw, L.ink_y0 + L.ink_h)) continue;
    livery_vinyl_row_ = 5;
    if (clicked) {
      livery_ink_idx_ = i;
      if (!livery_doc_.layers.empty()) {
        livery_doc_.layers[std::min(livery_layer_cursor_, livery_doc_.layers.size() - 1)].rgba = vinyl_inks()[i].rgba;
        res.apply_custom_livery = true;
      }
      status_banner_ = std::string("VINYL INK: ") + vinyl_inks()[i].name;
    }
    return true;
  }
  const float hb = 0.5f * (L.inner_w - L.vbtn_gap);
  if (point_in_rect(lx, ly, L.inner_x0, L.vbtn_stamp_y0, L.inner_x0 + L.inner_w, L.vbtn_stamp_y0 + L.vbtn_stamp_h)) {
    livery_vinyl_row_ = 6;
    if (clicked && stamp_new_vinyl_layer()) res.apply_custom_livery = true;
    return true;
  }
  if (point_in_rect(lx, ly, L.inner_x0, L.vbtn_row2_y0, L.inner_x0 + hb, L.vbtn_row2_y0 + L.vbtn_row2_h)) {
    livery_vinyl_row_ = 7;
    if (clicked && mirror_active_vinyl_layer()) res.apply_custom_livery = true;
    return true;
  }
  if (point_in_rect(lx, ly, L.inner_x0 + hb + L.vbtn_gap, L.vbtn_row2_y0, L.inner_x0 + L.inner_w,
                    L.vbtn_row2_y0 + L.vbtn_row2_h)) {
    livery_vinyl_row_ = 8;
    if (clicked && delete_active_vinyl_layer()) res.apply_custom_livery = true;
    return true;
  }
  if (point_in_rect(lx, ly, L.inner_x0, L.vbtn_row3_y0, L.inner_x0 + hb, L.vbtn_row3_y0 + L.vbtn_row3_h)) {
    livery_vinyl_row_ = 9;
    if (clicked) {
      saved_livery_snapshot_ = export_livery_text();
      res.save_livery_file = true;
      res.save_requested = true;
      status_banner_ = "LIVERY DESIGN SAVED";
    }
    return true;
  }
  if (point_in_rect(lx, ly, L.inner_x0 + hb + L.vbtn_gap, L.vbtn_row3_y0, L.inner_x0 + L.inner_w,
                    L.vbtn_row3_y0 + L.vbtn_row3_h)) {
    livery_vinyl_row_ = 10;
    if (clicked) {
      res.load_livery_file = true;
      if (!saved_livery_snapshot_.empty() && import_livery_text(saved_livery_snapshot_))
        res.apply_custom_livery = true;
      else
        status_banner_ = "LOAD LIVERY FILE REQUESTED";
    }
    return true;
  }
  return false;
}

bool MultiGameShell::handle_pointer_livery_layers(float lx, float ly, float vw, float vh, bool clicked,
                                                  ShellStepResult& res) {
  const LiveryEditorLayout L = compute_livery_layout(vw, vh);
  const size_t win_start = (livery_layer_cursor_ >= L.layer_max_vis) ? (livery_layer_cursor_ - L.layer_max_vis + 1) : 0;
  for (size_t i = 0; i < L.layer_max_vis && (win_start + i) < livery_doc_.layers.size(); ++i) {
    const float y0 = L.layer_list_y0 + static_cast<float>(i) * L.layer_row_step;
    if (y0 + L.layer_row_h > L.layer_bar_y0 - 6.0f) break;
    if (point_in_rect(lx, ly, L.inner_x0, y0, L.inner_x0 + L.inner_w, y0 + L.layer_row_h)) {
      livery_layer_cursor_ = win_start + i;
      if (clicked) {
        livery_tab_ = 1;
        livery_vinyl_row_ = 1;
      }
      return true;
    }
  }
  const float bw = (L.inner_w - 3.0f * L.layer_bar_gap) / 4.0f;
  for (int b = 0; b < 4; ++b) {
    const float bx0 = L.inner_x0 + static_cast<float>(b) * (bw + L.layer_bar_gap);
    if (!point_in_rect(lx, ly, bx0, L.layer_bar_y0, bx0 + bw, L.layer_bar_y0 + L.layer_bar_h)) continue;
    if (clicked) {
      if (b == 0 && reorder_active_vinyl_layer(-1))
        res.apply_custom_livery = true;
      else if (b == 1 && reorder_active_vinyl_layer(+1))
        res.apply_custom_livery = true;
      else if (b == 2 && mirror_active_vinyl_layer())
        res.apply_custom_livery = true;
      else if (b == 3 && delete_active_vinyl_layer())
        res.apply_custom_livery = true;
    }
    return true;
  }
  return false;
}

ShellStepResult MultiGameShell::handle_pointer_livery(float lx, float ly, float vw, float vh, bool clicked) {
  ShellStepResult res{};
  const LiveryEditorLayout L = compute_livery_layout(vw, vh);
  for (int t = 0; t < 3; ++t) {
    const float tx0 = L.inner_x0 + static_cast<float>(t) * (L.tab_w + L.tab_gap);
    if (point_in_rect(lx, ly, tx0, L.tab_y0, tx0 + L.tab_w, L.tab_y0 + L.tab_h)) {
      if (clicked) {
        livery_tab_ = t;
        clamp_cursors();
      }
      return res;
    }
  }

  if (livery_tab_ == 0 && handle_pointer_livery_paint(lx, ly, vw, vh, clicked, res)) return res;
  if (livery_tab_ == 1 && handle_pointer_livery_vinyls(lx, ly, vw, vh, clicked, res)) return res;
  if (livery_tab_ == 2 && handle_pointer_livery_layers(lx, ly, vw, vh, clicked, res)) return res;

  if (L.show_right_card) {
    if (point_in_rect(lx, ly, L.cx0 + 18.0f, L.rcta_apply_y0, L.cx0 + L.cw - 18.0f, L.rcta_apply_y0 + L.rcta_apply_h)) {
      if (clicked) {
        res.apply_custom_livery = true;
        status_banner_ = "CUSTOM LIVERY REBAKED";
      }
      return res;
    }
    const float sub_w = 0.5f * (L.cw - 36.0f - 8.0f);
    if (point_in_rect(lx, ly, L.cx0 + 18.0f, L.rcta_sub_y0, L.cx0 + 18.0f + sub_w, L.rcta_sub_y0 + L.rcta_sub_h)) {
      if (clicked && mirror_active_vinyl_layer()) res.apply_custom_livery = true;
      return res;
    }
    if (point_in_rect(lx, ly, L.cx0 + 18.0f + sub_w + 8.0f, L.rcta_sub_y0, L.cx0 + L.cw - 18.0f,
                      L.rcta_sub_y0 + L.rcta_sub_h)) {
      if (clicked) {
        saved_livery_snapshot_ = export_livery_text();
        res.save_livery_file = true;
        res.save_requested = true;
        status_banner_ = "LIVERY DESIGN SAVED";
      }
    }
  }
  return res;
}

}  // namespace carview
