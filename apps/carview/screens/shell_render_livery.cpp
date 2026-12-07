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

namespace {

void draw_livery_paint_footer(ui::List& out_ui, const LiveryEditorLayout& L,
                              const std::vector<std::string>& disc_shapes) {
  const float foot_y0 = 556.0f;
  const float foot_y1 = L.ry1 - 12.0f;
  out_ui.rect(L.inner_x0, foot_y0, L.inner_x0 + L.inner_w, foot_y1, ui::rgba(20, 28, 42, 228), 5.0f);
  out_ui.frame(L.inner_x0, foot_y0, L.inner_x0 + L.inner_w, foot_y1, ui::rgba(255, 255, 255, 28), 1.0f, 5.0f);
  if (!disc_shapes.empty()) {
    char dbuf[64];
    std::snprintf(dbuf, sizeof(dbuf), "DISC LIVERY.ZIP: %zu SHAPES", disc_shapes.size());
    ui::TextStyle dst{};
    dst.size = 10.0f;
    dst.color = ui::rgba(116, 236, 158, 255);
    dst.font = ui::Font::kD;
    draw_fitted_text(out_ui, L.inner_x0 + 12.0f, foot_y0 + 16.0f, dbuf, dst, L.inner_w - 24.0f, 7.8f);

    std::string sample;
    for (size_t i = 0; i < disc_shapes.size() && i < 3; ++i) {
      if (i > 0) sample += ", ";
      sample += upper_ascii(disc_shapes[i]);
    }
    ui::TextStyle sst{};
    sst.size = 8.5f;
    sst.color = ui::rgba(164, 184, 206, 232);
    sst.font = ui::Font::kB;
    draw_fitted_text(out_ui, L.inner_x0 + 12.0f, foot_y0 + 38.0f, sample, sst, L.inner_w - 24.0f, 7.2f);
    return;
  }

  ui::TextStyle dst{};
  dst.size = 9.5f;
  dst.color = ui::rgba(186, 204, 224, 240);
  dst.font = ui::Font::kB;
  draw_fitted_text(out_ui, L.inner_x0 + 12.0f, foot_y0 + 18.0f, "VECTOR STUDIO - 1000 LAYERS PER SIDE", dst,
                   L.inner_w - 24.0f, 7.5f);
  ui::TextStyle sst{};
  sst.size = 8.5f;
  sst.color = ui::rgba(146, 166, 188, 220);
  sst.font = ui::Font::kB;
  draw_fitted_text(out_ui, L.inner_x0 + 12.0f, foot_y0 + 40.0f, "SWITCH TO VINYLS TAB TO STAMP & MIRROR", sst,
                   L.inner_w - 24.0f, 7.2f);
}

void draw_livery_vinyl_actions(ui::List& out_ui, const LiveryEditorLayout& L, uint32_t accent, size_t vinyl_row) {
  const auto draw_btn = [&](float x0, float y0, float w, float h, const char* lbl, bool primary, bool focus) {
    const uint32_t bg = primary ? accent : (focus ? ui::fade(accent, 0.34) : ui::rgba(32, 42, 58, 235));
    out_ui.rect(x0, y0, x0 + w, y0 + h, bg, 5.0f);
    out_ui.frame(x0, y0, x0 + w, y0 + h,
                 focus ? ui::rgba(255, 255, 255, 215) : ui::rgba(255, 255, 255, primary ? 110 : 38),
                 focus ? 1.5f : 1.0f, 5.0f);
    ui::TextStyle bst{};
    bst.size = primary ? 10.5f : 9.0f;
    bst.color = ui::rgba(255, 255, 255, 255);
    bst.align = ui::Align::kCenter;
    bst.font = primary ? ui::Font::kE : ui::Font::kB;
    draw_fitted_text(out_ui, x0 + 0.5f * w, y0 + 0.5f * (h - bst.size), lbl, bst, w - 12.0f, 7.2f);
  };
  draw_btn(L.inner_x0, L.vbtn_stamp_y0, L.inner_w, L.vbtn_stamp_h, "STAMP NEW LAYER", true, vinyl_row == 6);
  const float hb = 0.5f * (L.inner_w - L.vbtn_gap);
  draw_btn(L.inner_x0, L.vbtn_row2_y0, hb, L.vbtn_row2_h, "MIRROR L <-> R", false, vinyl_row == 7);
  draw_btn(L.inner_x0 + hb + L.vbtn_gap, L.vbtn_row2_y0, hb, L.vbtn_row2_h, "DELETE LAYER", false, vinyl_row == 8);
  draw_btn(L.inner_x0, L.vbtn_row3_y0, hb, L.vbtn_row3_h, "SAVE DESIGN", false, vinyl_row == 9);
  draw_btn(L.inner_x0 + hb + L.vbtn_gap, L.vbtn_row3_y0, hb, L.vbtn_row3_h, "LOAD DESIGN", false, vinyl_row == 10);
}

void draw_livery_summary_ctas(ui::List& out_ui, const LiveryEditorLayout& L, uint32_t accent) {
  out_ui.rect(L.cx0 + 18.0f, L.rcta_apply_y0, L.cx0 + L.cw - 18.0f, L.rcta_apply_y0 + L.rcta_apply_h, accent, 5.0f);
  out_ui.frame(L.cx0 + 18.0f, L.rcta_apply_y0, L.cx0 + L.cw - 18.0f, L.rcta_apply_y0 + L.rcta_apply_h,
               ui::rgba(255, 255, 255, 165), 1.5f, 5.0f);
  ui::TextStyle rcta_st{};
  rcta_st.size = 10.5f;
  rcta_st.color = ui::rgba(255, 255, 255, 255);
  rcta_st.align = ui::Align::kCenter;
  rcta_st.font = ui::Font::kE;
  draw_fitted_text(out_ui, L.cx0 + 0.5f * L.cw, L.rcta_apply_y0 + 14.5f, "APPLY & REBAKE LIVERY", rcta_st, L.cw - 44.0f,
                   8.0f);

  const float sub_w = 0.5f * (L.cw - 36.0f - 8.0f);
  ui::TextStyle sub_btn{};
  sub_btn.size = 8.5f;
  sub_btn.color = ui::rgba(246, 250, 255, 255);
  sub_btn.align = ui::Align::kCenter;
  sub_btn.font = ui::Font::kB;
  out_ui.rect(L.cx0 + 18.0f, L.rcta_sub_y0, L.cx0 + 18.0f + sub_w, L.rcta_sub_y0 + L.rcta_sub_h,
              ui::rgba(32, 42, 58, 235), 4.0f);
  out_ui.frame(L.cx0 + 18.0f, L.rcta_sub_y0, L.cx0 + 18.0f + sub_w, L.rcta_sub_y0 + L.rcta_sub_h,
               ui::rgba(255, 255, 255, 42), 1.0f, 4.0f);
  draw_fitted_text(out_ui, L.cx0 + 18.0f + 0.5f * sub_w, L.rcta_sub_y0 + 14.5f, "MIRROR L <-> R", sub_btn, sub_w - 8.0f,
                   7.0f);

  const float save_x0 = L.cx0 + 18.0f + sub_w + 8.0f;
  out_ui.rect(save_x0, L.rcta_sub_y0, L.cx0 + L.cw - 18.0f, L.rcta_sub_y0 + L.rcta_sub_h, ui::rgba(32, 42, 58, 235),
              4.0f);
  out_ui.frame(save_x0, L.rcta_sub_y0, L.cx0 + L.cw - 18.0f, L.rcta_sub_y0 + L.rcta_sub_h, ui::rgba(255, 255, 255, 42),
               1.0f, 4.0f);
  draw_fitted_text(out_ui, save_x0 + 0.5f * sub_w, L.rcta_sub_y0 + 14.5f, "SAVE DESIGN", sub_btn, sub_w - 8.0f, 7.0f);
}

}  // namespace

void MultiGameShell::render_livery_paint_tab(ui::List& out_ui, float vw, float vh) const {
  const uint32_t accent = accent_color();
  const LiveryEditorLayout L = compute_livery_layout(vw, vh);
  const size_t safe_fin = std::min(livery_finish_idx_, kPaintFinishCount - 1);
  const size_t safe_sw = std::min(livery_swatch_idx_, kPaintSwatchCount - 1);

  ui::TextStyle sec_st{};
  sec_st.size = 9.5f;
  sec_st.color = (livery_paint_row_ == 0) ? accent : ui::rgba(176, 194, 214, 235);
  sec_st.font = ui::Font::kE;
  draw_fitted_text(out_ui, L.inner_x0, 126.0f, "PAINT FINISH", sec_st, L.inner_w * 0.52f, 7.5f);

  char fmeta[48];
  std::snprintf(fmeta, sizeof(fmeta), "R %.2f  M %.2f", static_cast<double>(paint_finishes()[safe_fin].roughness),
                static_cast<double>(paint_finishes()[safe_fin].metallic));
  ui::TextStyle rmeta{};
  rmeta.size = 8.8f;
  rmeta.color = ui::rgba(162, 182, 206, 230);
  rmeta.align = ui::Align::kRight;
  rmeta.font = ui::Font::kD;
  draw_fitted_text(out_ui, L.inner_x0 + L.inner_w, 126.5f, fmeta, rmeta, L.inner_w * 0.44f, 7.2f);

  for (size_t i = 0; i < kPaintFinishCount; ++i) {
    const float fw = (i < 3) ? ((L.inner_w - 2.0f * L.finish_gap) / 3.0f) : ((L.inner_w - L.finish_gap) / 2.0f);
    const float fx0 = L.inner_x0 + static_cast<float>(i < 3 ? i : i - 3) * (fw + L.finish_gap);
    const float fy0 = (i < 3) ? L.finish_y0 : (L.finish_y0 + L.finish_h + L.finish_gap);
    const bool sel = (i == safe_fin);
    out_ui.rect(fx0, fy0, fx0 + fw, fy0 + L.finish_h, sel ? ui::fade(accent, 0.36) : ui::rgba(255, 255, 255, 12), 4.0f);
    if (sel || livery_paint_row_ == 0) {
      out_ui.frame(fx0, fy0, fx0 + fw, fy0 + L.finish_h, sel ? accent : ui::rgba(255, 255, 255, 34), sel ? 1.5f : 1.0f,
                   4.0f);
    }
    ui::TextStyle fst{};
    fst.size = (i < 3) ? 8.3f : 9.0f;
    fst.color = sel ? ui::rgba(255, 255, 255, 255) : ui::rgba(204, 216, 232, 235);
    fst.align = ui::Align::kCenter;
    fst.font = ui::Font::kB;
    draw_fitted_text(out_ui, fx0 + 0.5f * fw, fy0 + 10.5f, paint_finishes()[i].name, fst, fw - 8.0f, 7.0f);
  }

  sec_st.color = (livery_paint_row_ == 1) ? accent : ui::rgba(176, 194, 214, 235);
  draw_fitted_text(out_ui, L.inner_x0, 228.0f, "BASE PAINT COLOR", sec_st, L.inner_w * 0.48f, 7.5f);
  ui::TextStyle sw_hdr{};
  sw_hdr.size = 8.8f;
  sw_hdr.color = ui::rgba(242, 246, 252, 245);
  sw_hdr.align = ui::Align::kRight;
  sw_hdr.font = ui::Font::kB;
  draw_fitted_text(out_ui, L.inner_x0 + L.inner_w, 228.5f, paint_swatches()[safe_sw].full_name, sw_hdr, 172.0f, 7.2f);

  const float sw_w = (L.inner_w - 4.0f * L.swatch_gap) / 5.0f;
  for (size_t i = 0; i < kPaintSwatchCount; ++i) {
    const float sx0 = L.inner_x0 + static_cast<float>(i % 5) * (sw_w + L.swatch_gap);
    const float sy0 = L.swatch_y0 + static_cast<float>(i / 5) * (L.swatch_cell_h + L.swatch_gap);
    const bool sel = (i == safe_sw);
    out_ui.rect(sx0, sy0, sx0 + sw_w, sy0 + L.swatch_cell_h, sel ? ui::fade(accent, 0.28) : ui::rgba(24, 32, 46, 215),
                5.0f);
    out_ui.frame(sx0, sy0, sx0 + sw_w, sy0 + L.swatch_cell_h, sel ? accent : ui::rgba(255, 255, 255, 24),
                 sel ? 1.5f : 1.0f, 5.0f);
    out_ui.rect(sx0 + 5.0f, sy0 + 5.0f, sx0 + sw_w - 5.0f, sy0 + 44.0f, rgb_to_u32(paint_swatches()[i].rgb), 4.0f);
    out_ui.frame(sx0 + 5.0f, sy0 + 5.0f, sx0 + sw_w - 5.0f, sy0 + 44.0f, ui::rgba(255, 255, 255, 76), 1.0f, 4.0f);

    ui::TextStyle nst{};
    nst.size = 7.5f;
    nst.color = sel ? ui::rgba(255, 255, 255, 255) : ui::rgba(192, 206, 224, 232);
    nst.align = ui::Align::kCenter;
    nst.font = ui::Font::kB;
    draw_fitted_text(out_ui, sx0 + 0.5f * sw_w, sy0 + 51.0f, paint_swatches()[i].short_name, nst, sw_w - 6.0f, 6.8f);
  }

  sec_st.color = (livery_paint_row_ == 2) ? accent : ui::rgba(176, 194, 214, 235);
  draw_fitted_text(out_ui, L.inner_x0, 418.0f, "QUICK PRESET LOADER", sec_st, L.inner_w * 0.58f, 7.5f);
  ui::TextStyle rhint = rmeta;
  rhint.font = ui::Font::kB;
  draw_fitted_text(out_ui, L.inner_x0 + L.inner_w, 418.5f, "ENTER TO LOAD", rhint, L.inner_w * 0.38f, 7.2f);

  const float pw = (L.inner_w - L.preset_gap) / 2.0f;
  for (size_t i = 0; i < kLiveryPresetCount; ++i) {
    const float px0 = L.inner_x0 + static_cast<float>(i % 2) * (pw + L.preset_gap);
    const float py0 = L.preset_y0 + static_cast<float>(i / 2) * (L.preset_h + L.preset_gap);
    const bool sel = (i == livery_preset_idx_);
    const bool focus = (livery_paint_row_ == 2 && sel);
    out_ui.rect(px0, py0, px0 + pw, py0 + L.preset_h,
                focus ? ui::fade(accent, 0.34) : (sel ? ui::rgba(36, 46, 64, 230) : ui::rgba(255, 255, 255, 12)), 5.0f);
    out_ui.frame(px0, py0, px0 + pw, py0 + L.preset_h, focus ? accent : ui::rgba(255, 255, 255, sel ? 72 : 24),
                 focus ? 1.5f : 1.0f, 5.0f);

    ui::TextStyle pst{};
    pst.size = 9.8f;
    pst.color = sel ? ui::rgba(255, 255, 255, 255) : ui::rgba(212, 224, 238, 238);
    pst.font = ui::Font::kE;
    draw_fitted_text(out_ui, px0 + 10.0f, py0 + 9.0f, livery_presets()[i].label, pst, pw - 20.0f, 7.5f);
    for (size_t d = 0; d < 3; ++d) {
      const float dx0 = px0 + 10.0f + static_cast<float>(d) * 20.0f;
      out_ui.rect(dx0, py0 + 27.0f, dx0 + 15.0f, py0 + 37.0f, livery_presets()[i].dots[d], 2.0f);
      out_ui.frame(dx0, py0 + 27.0f, dx0 + 15.0f, py0 + 37.0f, ui::rgba(255, 255, 255, 72), 1.0f, 2.0f);
    }
  }
  draw_livery_paint_footer(out_ui, L, disc_vinyl_shapes_);
}

void MultiGameShell::render_livery_vinyls_tab(ui::List& out_ui, float vw, float vh) const {
  const uint32_t accent = accent_color();
  const LiveryEditorLayout L = compute_livery_layout(vw, vh);
  const size_t safe_sh = std::min(livery_shape_idx_, kVinylShapeCount - 1);
  const size_t safe_ink = std::min(livery_ink_idx_, kVinylInkCount - 1);
  const cars::livery::VinylLayer* active_layer =
      livery_doc_.layers.empty() ? nullptr
                                 : &livery_doc_.layers[std::min(livery_layer_cursor_, livery_doc_.layers.size() - 1)];

  ui::TextStyle sec_st{};
  sec_st.size = 9.2f;
  sec_st.color = (livery_vinyl_row_ == 0) ? accent : ui::rgba(176, 194, 214, 235);
  sec_st.font = ui::Font::kE;
  draw_fitted_text(out_ui, L.inner_x0, 124.0f, "VINYL SHAPE", sec_st, L.inner_w * 0.42f, 7.5f);

  ui::TextStyle r_lbl{};
  r_lbl.size = 8.8f;
  r_lbl.color = ui::rgba(244, 248, 255, 245);
  r_lbl.align = ui::Align::kRight;
  r_lbl.font = ui::Font::kB;
  draw_fitted_text(out_ui, L.inner_x0 + L.inner_w, 124.5f, vinyl_shapes()[safe_sh].full_name, r_lbl, 190.0f, 7.2f);

  const float sh_w = (L.inner_w - 3.0f * L.shape_gap) / 4.0f;
  for (size_t i = 0; i < kVinylShapeCount; ++i) {
    const float sx0 = L.inner_x0 + static_cast<float>(i % 4) * (sh_w + L.shape_gap);
    const float sy0 = L.shape_y0 + static_cast<float>(i / 4) * (L.shape_h + L.shape_gap);
    const bool sel = (i == safe_sh);
    out_ui.rect(sx0, sy0, sx0 + sh_w, sy0 + L.shape_h, sel ? ui::fade(accent, 0.36) : ui::rgba(255, 255, 255, 12),
                4.0f);
    out_ui.frame(sx0, sy0, sx0 + sh_w, sy0 + L.shape_h, sel ? accent : ui::rgba(255, 255, 255, 26), sel ? 1.5f : 1.0f,
                 4.0f);
    ui::TextStyle sst{};
    sst.size = 8.0f;
    sst.color = sel ? ui::rgba(255, 255, 255, 255) : ui::rgba(204, 216, 232, 235);
    sst.align = ui::Align::kCenter;
    sst.font = ui::Font::kB;
    draw_fitted_text(out_ui, sx0 + 0.5f * sh_w, sy0 + 15.5f, vinyl_shapes()[i].short_name, sst, sh_w - 6.0f, 6.8f);
  }

  const float cur_x = active_layer ? (active_layer->x - 0.5f) : 0.0f;
  const float cur_y = active_layer ? (active_layer->y - 0.5f) : 0.0f;
  const float cur_sc =
      active_layer ? std::clamp(0.5f * (active_layer->scale_x + active_layer->scale_y), 0.05f, 0.95f) : 0.28f;
  const float cur_rot = active_layer ? wrap_deg_0_355(active_layer->rotation_deg) : 0.0f;

  struct TransformSlider {
    const char* label;
    float t01;
    std::string value_text;
  };
  char bx[24], by[24], bsc[24], brot[24];
  std::snprintf(bx, sizeof(bx), "%+.2f", static_cast<double>(cur_x));
  std::snprintf(by, sizeof(by), "%+.2f", static_cast<double>(cur_y));
  std::snprintf(bsc, sizeof(bsc), "%.2f", static_cast<double>(cur_sc));
  std::snprintf(brot, sizeof(brot), "%.0f DEG", static_cast<double>(cur_rot));

  const std::array<TransformSlider, 4> sliders = {{
      {"POS X", std::clamp(cur_x + 0.5f, 0.0f, 1.0f), bx},
      {"POS Y", std::clamp(cur_y + 0.5f, 0.0f, 1.0f), by},
      {"SCALE", std::clamp((cur_sc - 0.05f) / 0.90f, 0.0f, 1.0f), bsc},
      {"ROTATION", std::clamp(cur_rot / 355.0f, 0.0f, 1.0f), brot},
  }};

  for (size_t s = 0; s < sliders.size(); ++s) {
    const float sy0 = L.slider_y0 + static_cast<float>(s) * L.slider_step;
    const float sy1 = sy0 + L.slider_h;
    const bool sel = (livery_vinyl_row_ == 1 + s);
    out_ui.rect(L.inner_x0, sy0, L.inner_x0 + L.inner_w, sy1,
                sel ? ui::fade(accent, 0.26) : ui::rgba(255, 255, 255, 10), 4.0f);
    if (sel) {
      out_ui.rect(L.inner_x0, sy0, L.inner_x0 + 4.0f, sy1, accent, 2.0f);
      out_ui.frame(L.inner_x0, sy0, L.inner_x0 + L.inner_w, sy1, ui::fade(accent, 0.72), 1.0f, 4.0f);
    }

    ui::TextStyle nst{};
    nst.size = 9.2f;
    nst.color = sel ? ui::rgba(255, 255, 255, 255) : ui::rgba(206, 218, 234, 238);
    nst.font = ui::Font::kB;
    draw_fitted_text(out_ui, L.inner_x0 + 10.0f, sy0 + 7.0f, sliders[s].label, nst, L.inner_w * 0.44f, 7.5f);

    ui::TextStyle vst{};
    vst.size = 9.5f;
    vst.color = sel ? ui::rgba(252, 212, 86, 255) : ui::rgba(232, 240, 250, 245);
    vst.align = ui::Align::kRight;
    vst.font = ui::Font::kD;
    draw_fitted_text(out_ui, L.inner_x0 + L.inner_w - 10.0f, sy0 + 7.0f,
                     sel ? ("< " + sliders[s].value_text + " >") : sliders[s].value_text, vst, L.inner_w * 0.48f, 7.5f);

    const float track_y = sy0 + 29.0f;
    const float track_w = L.slider_track_x1 - L.slider_track_x0;
    out_ui.rect(L.slider_track_x0, track_y, L.slider_track_x1, track_y + 7.0f, ui::rgba(36, 46, 62, 230), 3.0f);
    if (sliders[s].t01 > 0.005f) {
      out_ui.rect(L.slider_track_x0, track_y, L.slider_track_x0 + track_w * sliders[s].t01, track_y + 7.0f, accent,
                  3.0f);
    }
    const float kx = L.slider_track_x0 + track_w * sliders[s].t01;
    out_ui.rect(kx - 3.0f, track_y - 2.5f, kx + 3.0f, track_y + 9.5f, ui::rgba(252, 253, 255, 255), 2.0f);
  }

  sec_st.color = (livery_vinyl_row_ == 5) ? accent : ui::rgba(176, 194, 214, 235);
  draw_fitted_text(out_ui, L.inner_x0, 450.0f, "VINYL INK", sec_st, L.inner_w * 0.38f, 7.5f);
  draw_fitted_text(out_ui, L.inner_x0 + L.inner_w, 450.5f, vinyl_inks()[safe_ink].name, r_lbl, 190.0f, 7.2f);

  const float iw = (L.inner_w - 7.0f * L.ink_gap) / 8.0f;
  for (size_t i = 0; i < kVinylInkCount; ++i) {
    const float ix0 = L.inner_x0 + static_cast<float>(i) * (iw + L.ink_gap);
    const bool sel = (i == safe_ink);
    out_ui.rect(ix0, L.ink_y0, ix0 + iw, L.ink_y0 + L.ink_h, rgba_to_u32(vinyl_inks()[i].rgba), 4.0f);
    out_ui.frame(ix0, L.ink_y0, ix0 + iw, L.ink_y0 + L.ink_h,
                 sel ? ui::rgba(255, 255, 255, 255) : ui::rgba(255, 255, 255, 64), sel ? 2.0f : 1.0f, 4.0f);
  }
  draw_livery_vinyl_actions(out_ui, L, accent, livery_vinyl_row_);
}

void MultiGameShell::render_livery_layers_tab(ui::List& out_ui, float vw, float vh) const {
  const uint32_t accent = accent_color();
  const LiveryEditorLayout L = compute_livery_layout(vw, vh);

  ui::TextStyle sec_st{};
  sec_st.size = 10.5f;
  sec_st.color = ui::rgba(246, 250, 255, 255);
  sec_st.font = ui::Font::kE;
  draw_fitted_text(out_ui, L.inner_x0, 128.0f, "LAYER STACK", sec_st, L.inner_w - 144.0f, 8.0f);

  char cnt_buf[40];
  std::snprintf(cnt_buf, sizeof(cnt_buf), "%zu / %zu LAYERS", livery_doc_.layers.size(),
                cars::livery::kMaxLayersPerSide);
  const float badge_w = 136.0f;
  out_ui.rect(L.inner_x0 + L.inner_w - badge_w, 124.0f, L.inner_x0 + L.inner_w, 148.0f, ui::fade(accent, 0.30), 4.0f);
  out_ui.frame(L.inner_x0 + L.inner_w - badge_w, 124.0f, L.inner_x0 + L.inner_w, 148.0f, ui::fade(accent, 0.80), 1.0f,
               4.0f);
  ui::TextStyle bdg_st{};
  bdg_st.size = 8.8f;
  bdg_st.color = ui::rgba(255, 255, 255, 255);
  bdg_st.align = ui::Align::kCenter;
  bdg_st.font = ui::Font::kD;
  draw_fitted_text(out_ui, L.inner_x0 + L.inner_w - 0.5f * badge_w, 131.5f, cnt_buf, bdg_st, badge_w - 8.0f, 7.2f);

  if (livery_doc_.layers.empty()) {
    out_ui.rect(L.inner_x0, L.layer_list_y0, L.inner_x0 + L.inner_w, L.layer_list_y0 + 72.0f, ui::rgba(24, 32, 46, 210),
                5.0f);
    ui::TextStyle em{};
    em.size = 10.0f;
    em.color = ui::rgba(168, 186, 208, 235);
    em.align = ui::Align::kCenter;
    em.font = ui::Font::kB;
    draw_fitted_text(out_ui, L.inner_x0 + 0.5f * L.inner_w, L.layer_list_y0 + 22.0f, "NO VINYL LAYERS YET", em,
                     L.inner_w - 20.0f, 7.8f);
    em.size = 8.5f;
    em.color = ui::rgba(140, 160, 182, 220);
    draw_fitted_text(out_ui, L.inner_x0 + 0.5f * L.inner_w, L.layer_list_y0 + 44.0f, "USE VINYLS TAB TO STAMP SHAPES",
                     em, L.inner_w - 20.0f, 7.2f);
  } else {
    const size_t win_start =
        (livery_layer_cursor_ >= L.layer_max_vis) ? (livery_layer_cursor_ - L.layer_max_vis + 1) : 0;
    for (size_t i = 0; i < L.layer_max_vis && (win_start + i) < livery_doc_.layers.size(); ++i) {
      const size_t idx = win_start + i;
      const auto& lyr = livery_doc_.layers[idx];
      const float y0 = L.layer_list_y0 + static_cast<float>(i) * L.layer_row_step;
      const float y1 = y0 + L.layer_row_h;
      if (y1 > L.layer_bar_y0 - 6.0f) break;
      const bool sel = (idx == livery_layer_cursor_);

      out_ui.rect(L.inner_x0, y0, L.inner_x0 + L.inner_w, y1,
                  sel ? ui::fade(accent, 0.28) : ui::rgba(255, 255, 255, 10), 4.0f);
      if (sel) {
        out_ui.rect(L.inner_x0, y0, L.inner_x0 + 4.0f, y1, accent, 2.0f);
        out_ui.frame(L.inner_x0, y0, L.inner_x0 + L.inner_w, y1, ui::fade(accent, 0.72), 1.0f, 4.0f);
      }

      char idx_buf[16];
      std::snprintf(idx_buf, sizeof(idx_buf), "#%zu", idx + 1);
      ui::TextStyle ist{};
      ist.size = 9.0f;
      ist.color = sel ? ui::rgba(255, 255, 255, 255) : ui::rgba(154, 174, 196, 230);
      ist.font = ui::Font::kD;
      draw_fitted_text(out_ui, L.inner_x0 + 10.0f, y0 + 17.5f, idx_buf, ist, 28.0f, 7.2f);

      const float sw_x0 = L.inner_x0 + 40.0f;
      out_ui.rect(sw_x0, y0 + 11.0f, sw_x0 + 24.0f, y0 + 35.0f, rgba_to_u32(lyr.rgba), 3.0f);
      out_ui.frame(sw_x0, y0 + 11.0f, sw_x0 + 24.0f, y0 + 35.0f, ui::rgba(255, 255, 255, 92), 1.0f, 3.0f);

      ui::TextStyle nst{};
      nst.size = 9.8f;
      nst.color = sel ? ui::rgba(255, 255, 255, 255) : ui::rgba(222, 232, 244, 240);
      nst.font = ui::Font::kB;
      draw_fitted_text(out_ui, sw_x0 + 32.0f, y0 + 8.0f, vinyl_shape_label(lyr.shape), nst, L.inner_w - 138.0f, 7.5f);

      char sub_buf[64];
      std::snprintf(sub_buf, sizeof(sub_buf), "X %+.2f  Y %+.2f  %.0f DEG", static_cast<double>(lyr.x - 0.5f),
                    static_cast<double>(lyr.y - 0.5f), static_cast<double>(wrap_deg_0_355(lyr.rotation_deg)));
      ui::TextStyle sst{};
      sst.size = 8.0f;
      sst.color = ui::rgba(156, 176, 198, 225);
      sst.font = ui::Font::kD;
      draw_fitted_text(out_ui, sw_x0 + 32.0f, y0 + 27.0f, sub_buf, sst, L.inner_w - 138.0f, 7.0f);

      const float side_w = 50.0f;
      const float side_x0 = L.inner_x0 + L.inner_w - side_w - 8.0f;
      out_ui.rect(side_x0, y0 + 13.0f, side_x0 + side_w, y0 + 33.0f, ui::rgba(32, 42, 58, 235), 3.0f);
      ui::TextStyle sdst{};
      sdst.size = 8.0f;
      sdst.color = ui::rgba(224, 236, 250, 245);
      sdst.align = ui::Align::kCenter;
      sdst.font = ui::Font::kB;
      draw_fitted_text(out_ui, side_x0 + 0.5f * side_w, y0 + 19.0f, vinyl_side_label(lyr.side), sdst, side_w - 6.0f,
                       6.8f);
    }
  }

  static constexpr std::array<const char*, 4> kBarLabels = {"MOVE UP", "MOVE DN", "MIRROR", "DELETE"};
  const float bw = (L.inner_w - 3.0f * L.layer_bar_gap) / 4.0f;
  for (size_t b = 0; b < 4; ++b) {
    const float bx0 = L.inner_x0 + static_cast<float>(b) * (bw + L.layer_bar_gap);
    out_ui.rect(bx0, L.layer_bar_y0, bx0 + bw, L.layer_bar_y0 + L.layer_bar_h,
                (b == 3) ? ui::rgba(128, 38, 42, 230) : ui::rgba(32, 42, 58, 235), 4.0f);
    out_ui.frame(bx0, L.layer_bar_y0, bx0 + bw, L.layer_bar_y0 + L.layer_bar_h, ui::rgba(255, 255, 255, 38), 1.0f,
                 4.0f);
    ui::TextStyle bst{};
    bst.size = 8.2f;
    bst.color = ui::rgba(255, 255, 255, 255);
    bst.align = ui::Align::kCenter;
    bst.font = ui::Font::kB;
    draw_fitted_text(out_ui, bx0 + 0.5f * bw, L.layer_bar_y0 + 16.5f, kBarLabels[b], bst, bw - 6.0f, 6.8f);
  }
}

void MultiGameShell::render_livery_summary_card(ui::List& out_ui, float vw, float vh) const {
  const LiveryEditorLayout L = compute_livery_layout(vw, vh);
  if (!L.show_right_card) return;

  const uint32_t accent = accent_color();
  const size_t safe_fin = std::min(livery_finish_idx_, kPaintFinishCount - 1);
  const cars::livery::VinylLayer* active_layer =
      livery_doc_.layers.empty() ? nullptr
                                 : &livery_doc_.layers[std::min(livery_layer_cursor_, livery_doc_.layers.size() - 1)];

  out_ui.shadow(L.cx0, L.cy0, L.cx0 + L.cw, L.cy0 + L.ch, ui::rgba(0, 0, 0, 120), 8.0f, 8.0f);
  out_ui.rect(L.cx0, L.cy0, L.cx0 + L.cw, L.cy0 + L.ch, ui::rgba(13, 18, 28, 226), 8.0f, ui::rgba(9, 13, 21, 238));
  out_ui.frame(L.cx0, L.cy0, L.cx0 + L.cw, L.cy0 + L.ch, ui::rgba(255, 255, 255, 30), 1.0f, 8.0f);
  out_ui.rect(L.cx0 + L.cw - 4.0f, L.cy0, L.cx0 + L.cw, L.cy0 + L.ch, accent, 2.0f);

  ui::TextStyle tag_st{};
  tag_st.size = 9.0f;
  tag_st.color = accent;
  tag_st.font = ui::Font::kE;
  draw_fitted_text(out_ui, L.cx0 + 18.0f, L.cy0 + 16.0f, "LIVERY STUDIO", tag_st, L.cw - 38.0f, 7.5f);

  const std::string doc_title = livery_doc_.name.empty() ? std::string("CUSTOM LIVERY") : upper_ascii(livery_doc_.name);
  ui::TextStyle tit_st{};
  tit_st.size = 13.5f;
  tit_st.color = ui::rgba(250, 252, 255, 255);
  tit_st.font = ui::Font::kE;
  draw_fitted_text(out_ui, L.cx0 + 18.0f, L.cy0 + 34.0f, doc_title, tit_st, L.cw - 38.0f, 9.0f);

  const float pv_y0 = L.cy0 + 62.0f;
  out_ui.rect(L.cx0 + 18.0f, pv_y0, L.cx0 + L.cw - 18.0f, pv_y0 + 48.0f, ui::rgba(22, 30, 44, 230), 5.0f);
  out_ui.rect(L.cx0 + 26.0f, pv_y0 + 8.0f, L.cx0 + 74.0f, pv_y0 + 40.0f, rgb_to_u32(livery_doc_.base_paint_rgb), 4.0f);
  out_ui.frame(L.cx0 + 26.0f, pv_y0 + 8.0f, L.cx0 + 74.0f, pv_y0 + 40.0f, ui::rgba(255, 255, 255, 86), 1.0f, 4.0f);

  ui::TextStyle fin_st{};
  fin_st.size = 10.5f;
  fin_st.color = ui::rgba(248, 250, 255, 255);
  fin_st.font = ui::Font::kE;
  draw_fitted_text(out_ui, L.cx0 + 84.0f, pv_y0 + 9.0f, paint_finishes()[safe_fin].name, fin_st, L.cw - 110.0f, 8.0f);

  char pmeta[48];
  std::snprintf(pmeta, sizeof(pmeta), "ROUGH %.2f  METAL %.2f",
                static_cast<double>(paint_finishes()[safe_fin].roughness),
                static_cast<double>(paint_finishes()[safe_fin].metallic));
  ui::TextStyle pm_st{};
  pm_st.size = 8.5f;
  pm_st.color = ui::rgba(164, 184, 206, 232);
  pm_st.font = ui::Font::kD;
  draw_fitted_text(out_ui, L.cx0 + 84.0f, pv_y0 + 27.0f, pmeta, pm_st, L.cw - 110.0f, 7.2f);

  float info_y = L.cy0 + 122.0f;
  if (!disc_vinyl_shapes_.empty()) {
    char dbuf[64];
    std::snprintf(dbuf, sizeof(dbuf), "DISC LIVERY.ZIP: %zu SHAPES", disc_vinyl_shapes_.size());
    out_ui.rect(L.cx0 + 18.0f, info_y, L.cx0 + L.cw - 18.0f, info_y + 26.0f, ui::rgba(26, 62, 48, 232), 4.0f);
    out_ui.frame(L.cx0 + 18.0f, info_y, L.cx0 + L.cw - 18.0f, info_y + 26.0f, ui::rgba(110, 232, 154, 160), 1.0f, 4.0f);
    ui::TextStyle dst{};
    dst.size = 9.0f;
    dst.color = ui::rgba(132, 244, 174, 255);
    dst.align = ui::Align::kCenter;
    dst.font = ui::Font::kD;
    draw_fitted_text(out_ui, L.cx0 + 0.5f * L.cw, info_y + 8.5f, dbuf, dst, L.cw - 44.0f, 7.2f);
    info_y += 36.0f;
  }

  out_ui.rect(L.cx0 + 18.0f, info_y, L.cx0 + L.cw - 18.0f, info_y + 1.0f, ui::rgba(255, 255, 255, 28));
  info_y += 14.0f;

  auto draw_kv = [&](float y, const char* k, const std::string& v, uint32_t vcol) {
    ui::TextStyle kst{};
    kst.size = 9.2f;
    kst.color = ui::rgba(156, 174, 196, 232);
    kst.font = ui::Font::kB;
    draw_fitted_text(out_ui, L.cx0 + 18.0f, y, k, kst, L.cw * 0.38f, 7.5f);
    ui::TextStyle vst{};
    vst.size = 10.2f;
    vst.color = vcol;
    vst.align = ui::Align::kRight;
    vst.font = ui::Font::kD;
    draw_fitted_text(out_ui, L.cx0 + L.cw - 18.0f, y - 0.5f, v, vst, L.cw * 0.54f, 7.5f);
  };

  char lcnt[40];
  std::snprintf(lcnt, sizeof(lcnt), "%zu / %zu", livery_doc_.layers.size(), cars::livery::kMaxLayersPerSide);
  draw_kv(info_y, "LAYERS", lcnt, ui::rgba(252, 212, 86, 255));

  if (active_layer) {
    char act_buf[48], pos_buf[48], xfm_buf[48];
    std::snprintf(act_buf, sizeof(act_buf), "#%zu %s", livery_layer_cursor_ + 1,
                  vinyl_shape_label(active_layer->shape));
    std::snprintf(pos_buf, sizeof(pos_buf), "%s  %+.2f %+.2f", vinyl_side_label(active_layer->side),
                  static_cast<double>(active_layer->x - 0.5f), static_cast<double>(active_layer->y - 0.5f));
    std::snprintf(xfm_buf, sizeof(xfm_buf), "%.2f  %.0f DEG",
                  static_cast<double>(0.5f * (active_layer->scale_x + active_layer->scale_y)),
                  static_cast<double>(wrap_deg_0_355(active_layer->rotation_deg)));
    draw_kv(info_y + 30.0f, "ACTIVE", act_buf, ui::rgba(244, 248, 255, 255));
    draw_kv(info_y + 60.0f, "SIDE / POS", pos_buf, ui::rgba(124, 216, 252, 255));
    draw_kv(info_y + 90.0f, "SCALE / ROT", xfm_buf, ui::rgba(232, 240, 250, 245));
  } else {
    draw_kv(info_y + 30.0f, "ACTIVE", "NONE", ui::rgba(156, 174, 196, 225));
    draw_kv(info_y + 60.0f, "SIDE / POS", "READY TO STAMP", ui::rgba(124, 216, 252, 240));
    draw_kv(info_y + 90.0f, "SCALE / ROT", "0.28  0 DEG", ui::rgba(182, 198, 218, 235));
  }

  char side_buf[48];
  std::snprintf(side_buf, sizeof(side_buf), "L %zu  R %zu  T %zu",
                livery_doc_.count_layers_on_side(cars::livery::VinylSide::kLeft),
                livery_doc_.count_layers_on_side(cars::livery::VinylSide::kRight),
                livery_doc_.count_layers_on_side(cars::livery::VinylSide::kTop));
  draw_kv(info_y + 120.0f, "SIDE COUNT", side_buf, ui::rgba(116, 236, 158, 250));
  draw_livery_summary_ctas(out_ui, L, accent);
}

void MultiGameShell::render_livery_editor(ui::List& out_ui, float vw, float vh) const {
  const uint32_t accent = accent_color();
  const LiveryEditorLayout L = compute_livery_layout(vw, vh);

  out_ui.shadow(L.rx0, L.ry0, L.rx0 + L.rw, L.ry1, ui::rgba(0, 0, 0, 128), 8.0f, 8.0f);
  out_ui.rect(L.rx0, L.ry0, L.rx0 + L.rw, L.ry1, ui::rgba(13, 18, 28, 228), 8.0f, ui::rgba(9, 13, 21, 238));
  out_ui.frame(L.rx0, L.ry0, L.rx0 + L.rw, L.ry1, ui::rgba(255, 255, 255, 32), 1.0f, 8.0f);
  out_ui.rect(L.rx0, L.ry0, L.rx0 + 4.0f, L.ry1, accent, 2.0f);

  static constexpr std::array<const char*, 3> kTabLabels = {"PAINT", "VINYLS", "LAYERS"};
  for (int t = 0; t < 3; ++t) {
    const float tx0 = L.inner_x0 + static_cast<float>(t) * (L.tab_w + L.tab_gap);
    const bool active = (livery_tab_ == t);
    out_ui.rect(tx0, L.tab_y0, tx0 + L.tab_w, L.tab_y0 + L.tab_h, active ? accent : ui::rgba(28, 36, 50, 225), 4.0f);
    if (active) {
      out_ui.frame(tx0, L.tab_y0, tx0 + L.tab_w, L.tab_y0 + L.tab_h, ui::rgba(255, 255, 255, 130), 1.0f, 4.0f);
    }
    ui::TextStyle tst{};
    tst.size = 10.0f;
    tst.color = active ? ui::rgba(255, 255, 255, 255) : ui::rgba(176, 192, 212, 230);
    tst.align = ui::Align::kCenter;
    tst.font = ui::Font::kE;
    draw_fitted_text(out_ui, tx0 + 0.5f * L.tab_w, L.tab_y0 + 9.0f, kTabLabels[static_cast<size_t>(t)], tst,
                     L.tab_w - 8.0f, 7.8f);
  }
  out_ui.rect(L.inner_x0, L.tab_y0 + L.tab_h + 8.0f, L.inner_x0 + L.inner_w, L.tab_y0 + L.tab_h + 9.0f,
              ui::rgba(255, 255, 255, 28));

  if (livery_tab_ == 0) {
    render_livery_paint_tab(out_ui, vw, vh);
  } else if (livery_tab_ == 1) {
    render_livery_vinyls_tab(out_ui, vw, vh);
  } else {
    render_livery_layers_tab(out_ui, vw, vh);
  }
  render_livery_summary_card(out_ui, vw, vh);
}

}  // namespace carview
