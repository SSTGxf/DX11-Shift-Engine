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

ui::TextStyle make_text_style(float size, uint32_t color, ui::Align align, ui::Font font) {
  ui::TextStyle st{};
  st.size = size;
  st.color = color;
  st.align = align;
  st.font = font;
  return st;
}

void draw_perk_tile(ui::List& out_ui, const ResolvedFh2Perk& perk, size_t idx, bool unlocked, bool available,
                    bool focused, int skill_points, float tx0, float ty0, float tile_w, float tile_h) {
  const uint32_t gold = ui::rgba(248, 186, 42, 255);
  const uint32_t cyan = ui::rgba(36, 214, 244, 255);
  const float tx1 = tx0 + tile_w;
  const float ty1 = ty0 + tile_h;

  if (unlocked) {
    out_ui.rect(tx0, ty0, tx1, ty1, ui::rgba(208, 46, 118, 232), 6.0f, ui::rgba(232, 134, 24, 226));
    out_ui.frame(tx0, ty0, tx1, ty1, ui::fade(gold, 0.90), 1.4f, 6.0f);
  } else if (available) {
    out_ui.rect(tx0, ty0, tx1, ty1, ui::rgba(20, 34, 52, 238), 6.0f, ui::rgba(14, 24, 38, 244));
    out_ui.frame(tx0, ty0, tx1, ty1, ui::fade(cyan, 0.85), 1.5f, 6.0f);
    out_ui.rect(tx0 + 6.0f, ty0, tx1 - 6.0f, ty0 + 3.0f, cyan, 1.5f);
  } else {
    out_ui.rect(tx0, ty0, tx1, ty1, ui::rgba(18, 22, 32, 215), 6.0f, ui::rgba(13, 17, 25, 225));
    out_ui.frame(tx0, ty0, tx1, ty1, ui::rgba(255, 255, 255, 22), 1.0f, 6.0f);
  }
  if (focused) {
    out_ui.frame(tx0 - 1.5f, ty0 - 1.5f, tx1 + 1.5f, ty1 + 1.5f, ui::rgba(255, 248, 214, 255), 2.5f, 7.0f);
  }

  const float pill_h = 18.0f;
  const float pill_w = unlocked ? 62.0f : (available ? 44.0f : 52.0f);
  const float px0 = tx1 - 7.0f - pill_w;
  const float py0 = ty0 + 7.0f;
  if (unlocked) {
    out_ui.rect(px0, py0, px0 + pill_w, py0 + pill_h, ui::rgba(24, 18, 28, 175), 3.0f);
    draw_fitted_text(out_ui, px0 + 0.5f * pill_w, py0 + 5.0f, "UNLOCKED",
                     make_text_style(7.4f, ui::rgba(255, 236, 152, 255), ui::Align::kCenter, ui::Font::kD),
                     pill_w - 6.0f, 6.5f);
    draw_fitted_text(out_ui, tx0 + 9.0f, py0 + 4.0f, "[OK]",
                     make_text_style(9.0f, ui::rgba(255, 248, 214, 255), ui::Align::kLeft, ui::Font::kD), 34.0f, 7.0f);
  } else if (available) {
    const bool can_afford = (skill_points >= perk.cost_sp);
    out_ui.rect(px0, py0, px0 + pill_w, py0 + pill_h,
                can_afford ? ui::rgba(14, 72, 92, 235) : ui::rgba(86, 30, 38, 230), 3.0f);
    out_ui.frame(px0, py0, px0 + pill_w, py0 + pill_h, can_afford ? ui::fade(cyan, 0.85) : ui::rgba(232, 96, 96, 180),
                 1.0f, 3.0f);
    char cbuf[16];
    std::snprintf(cbuf, sizeof(cbuf), "%d SP", perk.cost_sp);
    draw_fitted_text(out_ui, px0 + 0.5f * pill_w, py0 + 4.5f, cbuf,
                     make_text_style(8.0f, can_afford ? ui::rgba(196, 248, 255, 255) : ui::rgba(252, 186, 186, 255),
                                     ui::Align::kCenter, ui::Font::kD),
                     pill_w - 6.0f, 6.8f);
    draw_fitted_text(out_ui, tx0 + 9.0f, py0 + 5.0f, "OPEN",
                     make_text_style(7.6f, cyan, ui::Align::kLeft, ui::Font::kD), 40.0f, 6.5f);
  } else {
    out_ui.rect(px0, py0, px0 + pill_w, py0 + pill_h, ui::rgba(28, 34, 46, 210), 3.0f);
    char cbuf[16];
    std::snprintf(cbuf, sizeof(cbuf), "%d SP", perk.cost_sp);
    draw_fitted_text(out_ui, px0 + 0.5f * pill_w, py0 + 4.8f, cbuf,
                     make_text_style(7.6f, ui::rgba(128, 144, 166, 200), ui::Align::kCenter, ui::Font::kD),
                     pill_w - 6.0f, 6.5f);
    draw_fitted_text(out_ui, tx0 + 9.0f, py0 + 5.0f, "LOCKED",
                     make_text_style(7.4f, ui::rgba(110, 126, 148, 180), ui::Align::kLeft, ui::Font::kB), 44.0f, 6.5f);
  }

  const uint32_t title_col = unlocked ? ui::rgba(255, 255, 255, 255)
                                      : (available ? ui::rgba(238, 248, 255, 250) : ui::rgba(136, 152, 174, 210));
  draw_wrapped_text(out_ui, tx0 + 0.5f * tile_w, ty0 + 36.0f, perk.title,
                    make_text_style(10.2f, title_col, ui::Align::kCenter, ui::Font::kE), tile_w - 14.0f, 15.0f, 2,
                    7.2f);

  const uint32_t bot_col = unlocked ? ui::rgba(255, 240, 205, 210)
                                    : (available ? ui::rgba(130, 224, 246, 210) : ui::rgba(96, 112, 134, 180));
  char coord_buf[24];
  if (idx == 12u) {
    std::snprintf(coord_buf, sizeof(coord_buf), "FESTIVAL ROOT");
  } else {
    std::snprintf(coord_buf, sizeof(coord_buf), "ROW %zu - COL %zu", (idx / 5u) + 1u, (idx % 5u) + 1u);
  }
  draw_fitted_text(out_ui, tx0 + 0.5f * tile_w, ty1 - 15.0f, coord_buf,
                   make_text_style(7.2f, bot_col, ui::Align::kCenter, ui::Font::kB), tile_w - 14.0f, 6.5f);
}

}  // namespace

void MultiGameShell::render_perks_grid(ui::List& out_ui, float vw, float vh) const {
  const uint32_t accent = accent_color();
  const PerksLayout L = compute_perks_layout(vw, vh);

  out_ui.shadow(L.gx0, L.gy0, L.gx0 + L.gw, L.gy1, ui::rgba(0, 0, 0, 140), 8.0f, 8.0f);
  out_ui.rect(L.gx0, L.gy0, L.gx0 + L.gw, L.gy1, card_bg_top(), 8.0f, card_bg_bottom());
  out_ui.frame(L.gx0, L.gy0, L.gx0 + L.gw, L.gy1, card_border_color(), 1.0f, 8.0f);
  out_ui.rect(L.gx0, L.gy0, L.gx0 + 4.0f, L.gy1, accent, 2.0f);

  draw_fitted_text(out_ui, L.gx0 + 18.0f, L.gy0 + 13.0f, "HORIZON PERKS GRID",
                   make_text_style(15.0f, ui::rgba(250, 252, 255, 255), ui::Align::kLeft, ui::Font::kE), L.gw * 0.48f,
                   10.0f);

  char gsub[96];
  std::snprintf(gsub, sizeof(gsub), "%zu / 25 UNLOCKED   -   %d SKILL POINTS AVAILABLE",
                fh2_perk_unlocked_count(context_.fh2_perks_mask), std::max(0, context_.fh2_skill_points));
  draw_fitted_text(out_ui, L.gx0 + L.gw - 18.0f, L.gy0 + 17.0f, gsub,
                   make_text_style(10.0f, ui::rgba(168, 192, 216, 240), ui::Align::kRight, ui::Font::kD), L.gw * 0.46f,
                   7.8f);

  draw_fitted_text(out_ui, L.gx0 + 18.0f, L.gy0 + 36.0f,
                   "UNLOCK PERKS ADJACENT TO ANY UNLOCKED TILE STARTING FROM CENTER (HORIZON ROOKIE)",
                   make_text_style(8.5f, ui::rgba(154, 174, 198, 225), ui::Align::kLeft, ui::Font::kB), L.gw - 36.0f,
                   7.0f);
  out_ui.rect(L.gx0 + 18.0f, L.gy0 + 54.0f, L.gx0 + L.gw - 18.0f, L.gy0 + 55.0f, ui::rgba(255, 255, 255, 30));

  const size_t focus_idx = std::min<size_t>(perk_cursor_, kFh2PerkCount - 1u);
  for (size_t idx = 0; idx < kFh2PerkCount; ++idx) {
    const float tx0 = L.grid_x0 + static_cast<float>(idx % 5u) * (L.tile_w + L.tile_gap);
    const float ty0 = L.grid_y0 + static_cast<float>(idx / 5u) * (L.tile_h + L.tile_gap);
    const ResolvedFh2Perk perk = resolve_fh2_perk_at(fh2_perks_, idx);
    const bool unlocked = fh2_perk_unlocked_id(context_.fh2_perks_mask, perk.id);
    const bool available = fh2_perk_adjacent_to_unlocked_grid(fh2_perks_, context_.fh2_perks_mask, idx);
    draw_perk_tile(out_ui, perk, idx, unlocked, available, idx == focus_idx, context_.fh2_skill_points, tx0, ty0,
                   L.tile_w, L.tile_h);
  }
}

void MultiGameShell::render_perks_detail_card(ui::List& out_ui, float vw, float vh) const {
  const uint32_t accent = accent_color();
  const uint32_t gold = ui::rgba(248, 186, 42, 255);
  const uint32_t cyan = ui::rgba(36, 214, 244, 255);
  const PerksLayout L = compute_perks_layout(vw, vh);
  const size_t focus_idx = std::min<size_t>(perk_cursor_, kFh2PerkCount - 1u);
  const size_t unlocked_cnt = fh2_perk_unlocked_count(context_.fh2_perks_mask);

  out_ui.shadow(L.cx0, L.cy0, L.cx0 + L.cw, L.cy1, ui::rgba(0, 0, 0, 140), 8.0f, 8.0f);
  out_ui.rect(L.cx0, L.cy0, L.cx0 + L.cw, L.cy1, card_bg_top(), 8.0f, card_bg_bottom());
  out_ui.frame(L.cx0, L.cy0, L.cx0 + L.cw, L.cy1, card_border_color(), 1.0f, 8.0f);
  out_ui.rect(L.cx0 + L.cw - 4.0f, L.cy0, L.cx0 + L.cw, L.cy1, accent, 2.0f);

  const ResolvedFh2Perk sel_perk = resolve_fh2_perk_at(fh2_perks_, focus_idx);
  const bool sel_unlocked = fh2_perk_unlocked_id(context_.fh2_perks_mask, sel_perk.id);
  const bool sel_avail = fh2_perk_adjacent_to_unlocked_grid(fh2_perks_, context_.fh2_perks_mask, focus_idx);
  const bool sel_afford = (context_.fh2_skill_points >= sel_perk.cost_sp);

  draw_fitted_text(out_ui, L.cx0 + 18.0f, L.cy0 + 15.0f, "PERK DETAILS",
                   make_text_style(9.2f, accent, ui::Align::kLeft, ui::Font::kE), L.cw * 0.50f, 7.5f);

  char tile_pos[24];
  std::snprintf(tile_pos, sizeof(tile_pos), "TILE R%zu C%zu", (focus_idx / 5u) + 1u, (focus_idx % 5u) + 1u);
  draw_fitted_text(out_ui, L.cx0 + L.cw - 18.0f, L.cy0 + 15.5f, tile_pos,
                   make_text_style(8.8f, ui::rgba(156, 178, 202, 230), ui::Align::kRight, ui::Font::kD), L.cw * 0.40f,
                   7.2f);
  draw_fitted_text(out_ui, L.cx0 + 18.0f, L.cy0 + 36.0f, sel_perk.title,
                   make_text_style(15.0f, ui::rgba(252, 254, 255, 255), ui::Align::kLeft, ui::Font::kE), L.cw - 36.0f,
                   9.5f);

  const float st_y0 = L.cy0 + 64.0f;
  uint32_t st_bg = ui::rgba(30, 38, 52, 230);
  uint32_t st_border = ui::rgba(255, 255, 255, 42);
  uint32_t st_txt_col = ui::rgba(182, 198, 218, 240);
  std::string st_label = "LOCKED - UNLOCK AN ADJACENT TILE FIRST";
  if (sel_unlocked) {
    st_bg = ui::rgba(208, 46, 118, 195);
    st_border = gold;
    st_txt_col = ui::rgba(255, 244, 196, 255);
    st_label = "PERK UNLOCKED - ACTIVE";
  } else if (sel_avail) {
    st_bg = ui::rgba(14, 58, 76, 228);
    st_border = cyan;
    st_txt_col = ui::rgba(196, 248, 255, 255);
    st_label = "AVAILABLE TO UNLOCK - " + std::to_string(sel_perk.cost_sp) + " SP";
  }
  out_ui.rect(L.cx0 + 18.0f, st_y0, L.cx0 + L.cw - 18.0f, st_y0 + 24.0f, st_bg, 4.0f);
  out_ui.frame(L.cx0 + 18.0f, st_y0, L.cx0 + L.cw - 18.0f, st_y0 + 24.0f, st_border, 1.0f, 4.0f);
  draw_fitted_text(out_ui, L.cx0 + 0.5f * L.cw, st_y0 + 7.5f, st_label,
                   make_text_style(8.8f, st_txt_col, ui::Align::kCenter, ui::Font::kD), L.cw - 48.0f, 7.0f);

  draw_wrapped_text(out_ui, L.cx0 + 18.0f, L.cy0 + 102.0f, sel_perk.desc,
                    make_text_style(9.5f, ui::rgba(210, 224, 240, 242), ui::Align::kLeft, ui::Font::kB), L.cw - 36.0f,
                    16.0f, 3, 7.5f);
  out_ui.rect(L.cx0 + 18.0f, L.cy0 + 166.0f, L.cx0 + L.cw - 18.0f, L.cy0 + 167.0f, ui::rgba(255, 255, 255, 28));

  auto draw_kv = [&](float y, const char* k, const std::string& v, uint32_t vcol) {
    draw_fitted_text(out_ui, L.cx0 + 18.0f, y, k,
                     make_text_style(9.2f, ui::rgba(156, 176, 200, 232), ui::Align::kLeft, ui::Font::kB), L.cw * 0.48f,
                     7.5f);
    draw_fitted_text(out_ui, L.cx0 + L.cw - 18.0f, y - 0.5f, v,
                     make_text_style(10.5f, vcol, ui::Align::kRight, ui::Font::kD), L.cw * 0.44f, 7.8f);
  };
  draw_kv(L.cy0 + 182.0f, "SKILL POINTS", std::to_string(std::max(0, context_.fh2_skill_points)) + " SP", cyan);
  draw_kv(L.cy0 + 210.0f, "PERK COST", std::to_string(sel_perk.cost_sp) + " SP",
          sel_afford ? ui::rgba(252, 212, 86, 255) : ui::rgba(236, 108, 102, 250));
  draw_kv(L.cy0 + 238.0f, "PERKS OWNED", std::to_string(unlocked_cnt) + " / 25", ui::rgba(246, 250, 255, 255));

  uint32_t ubtn_top = ui::rgba(40, 48, 62, 230);
  uint32_t ubtn_bot = ui::rgba(30, 38, 52, 235);
  uint32_t ubtn_brd = ui::rgba(255, 255, 255, 42);
  std::string ubtn_lbl = "LOCKED - ADJACENT PERK REQUIRED";
  if (sel_unlocked) {
    ubtn_top = ui::rgba(42, 148, 92, 235);
    ubtn_bot = ui::rgba(32, 120, 74, 240);
    ubtn_brd = ui::rgba(140, 244, 182, 180);
    ubtn_lbl = "PERK UNLOCKED";
  } else if (sel_avail && sel_afford) {
    ubtn_top = ui::rgba(24, 168, 212, 245);
    ubtn_bot = ui::rgba(16, 124, 176, 245);
    ubtn_brd = ui::rgba(182, 244, 255, 215);
    ubtn_lbl = "[ENTER] UNLOCK PERK (" + std::to_string(sel_perk.cost_sp) + " SP)";
  } else if (sel_avail) {
    ubtn_top = ui::rgba(128, 38, 46, 230);
    ubtn_bot = ui::rgba(98, 28, 36, 235);
    ubtn_brd = ui::rgba(242, 126, 126, 170);
    ubtn_lbl = "NEED " + std::to_string(sel_perk.cost_sp) + " SP TO UNLOCK";
  }
  out_ui.rect(L.cx0 + 18.0f, L.unlock_btn_y0, L.cx0 + L.cw - 18.0f, L.unlock_btn_y0 + L.unlock_btn_h, ubtn_top, 6.0f,
              ubtn_bot);
  out_ui.frame(L.cx0 + 18.0f, L.unlock_btn_y0, L.cx0 + L.cw - 18.0f, L.unlock_btn_y0 + L.unlock_btn_h, ubtn_brd, 1.4f,
               6.0f);
  draw_fitted_text(out_ui, L.cx0 + 0.5f * L.cw, L.unlock_btn_y0 + 18.0f, ubtn_lbl,
                   make_text_style(10.8f, ui::rgba(255, 255, 255, 255), ui::Align::kCenter, ui::Font::kE), L.cw - 48.0f,
                   8.0f);
}

void MultiGameShell::render_perks_wheelspin_panel(ui::List& out_ui, float vw, float vh) const {
  const uint32_t magenta = ui::rgba(232, 48, 128, 255);
  const uint32_t gold = ui::rgba(248, 186, 42, 255);
  const PerksLayout L = compute_perks_layout(vw, vh);

  const float div_y = L.cy0 + 340.0f;
  out_ui.rect(L.cx0 + 18.0f, div_y, L.cx0 + L.cw - 18.0f, div_y + 2.0f, ui::fade(magenta, 0.72));

  const float ws_y0 = div_y + 14.0f;
  draw_fitted_text(out_ui, L.cx0 + 18.0f, ws_y0, "HORIZON WHEELSPIN",
                   make_text_style(12.0f, gold, ui::Align::kLeft, ui::Font::kE), L.cw * 0.56f, 8.5f);

  const int pending_ws = std::max(0, context_.fh2_pending_wheelspins);
  char pws_buf[32];
  std::snprintf(pws_buf, sizeof(pws_buf), "PENDING: %d", pending_ws);
  const float pws_w = 108.0f;
  const float pws_x0 = L.cx0 + L.cw - 18.0f - pws_w;
  out_ui.rect(pws_x0, ws_y0 - 3.0f, pws_x0 + pws_w, ws_y0 + 19.0f,
              pending_ws > 0 ? ui::rgba(232, 48, 128, 225) : ui::rgba(32, 40, 56, 230), 4.0f);
  draw_fitted_text(out_ui, pws_x0 + 0.5f * pws_w, ws_y0 + 3.0f, pws_buf,
                   make_text_style(8.8f, pending_ws > 0 ? ui::rgba(255, 255, 255, 255) : ui::rgba(156, 174, 198, 225),
                                   ui::Align::kCenter, ui::Font::kD),
                   pws_w - 10.0f, 7.0f);

  const float slot_y0 = ws_y0 + 30.0f;
  const float slot_h = 50.0f;
  const float slot_gap = 8.0f;
  const float slot_w = (L.cw - 36.0f - 2.0f * slot_gap) / 3.0f;
  static constexpr std::array<const char*, 3> kSlotTitles = {"50,000 CR", "SUPERCAR", "100,000 CR"};
  static constexpr std::array<const char*, 3> kSlotTags = {"CREDITS", "HORIZON PRIZE", "JACKPOT"};
  const std::array<uint32_t, 3> slot_cols = {ui::rgba(36, 180, 224, 210), ui::rgba(232, 48, 128, 225),
                                             ui::rgba(246, 152, 24, 225)};
  for (size_t s = 0; s < 3u; ++s) {
    const float sx0 = L.cx0 + 18.0f + static_cast<float>(s) * (slot_w + slot_gap);
    out_ui.rect(sx0, slot_y0, sx0 + slot_w, slot_y0 + slot_h, ui::rgba(20, 28, 42, 236), 5.0f);
    out_ui.rect(sx0, slot_y0, sx0 + slot_w, slot_y0 + 4.0f, slot_cols[s], 2.0f);
    out_ui.frame(sx0, slot_y0, sx0 + slot_w, slot_y0 + slot_h, ui::fade(slot_cols[s], 0.72), 1.0f, 5.0f);
    draw_fitted_text(out_ui, sx0 + 0.5f * slot_w, slot_y0 + 14.0f, kSlotTitles[s],
                     make_text_style(9.2f, ui::rgba(252, 254, 255, 255), ui::Align::kCenter, ui::Font::kD),
                     slot_w - 8.0f, 7.0f);
    draw_fitted_text(out_ui, sx0 + 0.5f * slot_w, slot_y0 + 32.0f, kSlotTags[s],
                     make_text_style(7.2f, ui::rgba(176, 196, 218, 230), ui::Align::kCenter, ui::Font::kB),
                     slot_w - 8.0f, 6.5f);
  }

  const float last_y0 = slot_y0 + slot_h + 12.0f;
  const float last_y1 = L.spin_btn_y0 - 14.0f;
  if (last_y1 - last_y0 >= 42.0f) {
    out_ui.rect(L.cx0 + 18.0f, last_y0, L.cx0 + L.cw - 18.0f, last_y1, ui::rgba(20, 27, 40, 232), 5.0f);
    out_ui.frame(L.cx0 + 18.0f, last_y0, L.cx0 + L.cw - 18.0f, last_y1, ui::rgba(255, 255, 255, 32), 1.0f, 5.0f);
    draw_fitted_text(out_ui, L.cx0 + 28.0f, last_y0 + 10.0f, "LAST WHEELSPIN PRIZE",
                     make_text_style(8.2f, ui::rgba(156, 178, 202, 230), ui::Align::kLeft, ui::Font::kB), L.cw - 56.0f,
                     7.0f);
    const std::string last_prize = context_.fh2_last_wheelspin_label.empty()
                                       ? std::string("READY TO SPIN FOR CARS & CREDITS")
                                       : upper_ascii(context_.fh2_last_wheelspin_label);
    draw_fitted_text(
        out_ui, L.cx0 + 28.0f, last_y0 + 28.0f, last_prize,
        make_text_style(10.5f, context_.fh2_last_wheelspin_label.empty() ? ui::rgba(196, 212, 230, 235) : gold,
                        ui::Align::kLeft, ui::Font::kE),
        L.cw - 56.0f, 7.8f);
  }

  out_ui.rect(L.cx0 + 18.0f, L.spin_btn_y0, L.cx0 + L.cw - 18.0f, L.spin_btn_y0 + L.spin_btn_h,
              pending_ws > 0 ? magenta : ui::rgba(36, 44, 58, 230), 6.0f,
              pending_ws > 0 ? gold : ui::rgba(36, 44, 58, 230));
  out_ui.frame(L.cx0 + 18.0f, L.spin_btn_y0, L.cx0 + L.cw - 18.0f, L.spin_btn_y0 + L.spin_btn_h,
               pending_ws > 0 ? ui::rgba(255, 246, 214, 230) : ui::rgba(255, 255, 255, 36),
               pending_ws > 0 ? 1.8f : 1.0f, 6.0f);
  draw_fitted_text(out_ui, L.cx0 + 0.5f * L.cw, L.spin_btn_y0 + 11.0f,
                   pending_ws > 0 ? "SPIN WHEELSPIN" : "NO WHEELSPINS PENDING",
                   make_text_style(12.5f, pending_ws > 0 ? ui::rgba(255, 255, 255, 255) : ui::rgba(156, 174, 198, 230),
                                   ui::Align::kCenter, ui::Font::kE),
                   L.cw - 48.0f, 9.0f);
  draw_fitted_text(out_ui, L.cx0 + 0.5f * L.cw, L.spin_btn_y0 + 31.0f,
                   pending_ws > 0 ? "PRESS TAB OR CLICK TO SPIN" : "LEVEL UP TO EARN HORIZON WHEELSPINS",
                   make_text_style(8.4f, pending_ws > 0 ? ui::rgba(255, 244, 224, 242) : ui::rgba(130, 148, 172, 215),
                                   ui::Align::kCenter, ui::Font::kB),
                   L.cw - 48.0f, 7.0f);
}

void MultiGameShell::render_perks(ui::List& out_ui, float vw, float vh) const {
  render_perks_grid(out_ui, vw, vh);
  render_perks_detail_card(out_ui, vw, vh);
  render_perks_wheelspin_panel(out_ui, vw, vh);
}

void MultiGameShell::render_starter_car_card(ui::List& out_ui, const Fh2StarterOption& opt, size_t opt_idx, bool sel,
                                             float cx0, float cy0, float card_w, float card_h) const {
  const uint32_t accent = ui::rgba(246, 152, 24, 255);
  const uint32_t magenta = ui::rgba(232, 48, 128, 255);
  const uint32_t cyan = ui::rgba(36, 214, 244, 255);
  const uint32_t gold = ui::rgba(250, 204, 58, 255);
  const float cx1 = cx0 + card_w;
  const float cy1 = cy0 + card_h;

  out_ui.shadow(cx0, cy0, cx1, cy1, sel ? ui::fade(accent, 0.34) : ui::rgba(0, 0, 0, 110), sel ? 8.0f : 6.0f,
                sel ? 8.0f : 6.0f);
  out_ui.rect(cx0, cy0, cx1, cy1, sel ? ui::rgba(24, 30, 46, 245) : ui::rgba(16, 22, 34, 232), 8.0f,
              sel ? ui::rgba(16, 20, 32, 248) : ui::rgba(11, 15, 24, 238));
  out_ui.frame(cx0, cy0, cx1, cy1, sel ? accent : ui::rgba(255, 255, 255, 34), sel ? 2.0f : 1.0f, 8.0f);
  if (sel) out_ui.rect(cx0 + 6.0f, cy0, cx1 - 6.0f, cy0 + 4.0f, accent, 2.0f, magenta);

  char slot_buf[24];
  if (sel) {
    std::snprintf(slot_buf, sizeof(slot_buf), "SELECTED");
  } else {
    std::snprintf(slot_buf, sizeof(slot_buf), "OPTION 0%zu", opt_idx + 1u);
  }
  const float tag_w = 78.0f;
  out_ui.rect(cx0 + 16.0f, cy0 + 14.0f, cx0 + 16.0f + tag_w, cy0 + 31.0f, sel ? accent : ui::rgba(32, 42, 60, 230),
              3.0f);
  draw_fitted_text(out_ui, cx0 + 16.0f + 0.5f * tag_w, cy0 + 18.0f, slot_buf,
                   make_text_style(8.0f, sel ? ui::rgba(255, 255, 255, 255) : ui::rgba(176, 194, 216, 232),
                                   ui::Align::kCenter, ui::Font::kD),
                   tag_w - 8.0f, 6.8f);
  draw_fitted_text(out_ui, cx1 - 16.0f, cy0 + 17.5f, std::to_string(opt.year),
                   make_text_style(10.5f, sel ? gold : ui::rgba(164, 184, 208, 230), ui::Align::kRight, ui::Font::kD),
                   64.0f, 8.0f);

  const float hero_x0 = cx0 + 16.0f;
  const float hero_y0 = cy0 + 40.0f;
  const float hero_w = card_w - 32.0f;
  const float hero_h = 88.0f;
  const ShellCarEntry* matched_car = nullptr;
  for (const auto& c : cars_) {
    if (!opt.media_name.empty() && lower_ascii(c.media_name) == lower_ascii(opt.media_name)) {
      matched_car = &c;
      break;
    }
  }
  if (matched_car != nullptr && matched_car->has_thumb) {
    draw_car_thumbnail_banner(out_ui, hero_x0, hero_y0, hero_w, hero_h, matched_car->thumb_uv,
                              matched_car->has_make_logo ? &matched_car->make_logo_uv : nullptr);
  } else {
    out_ui.rect(hero_x0, hero_y0, hero_x0 + hero_w, hero_y0 + hero_h,
                sel ? ui::rgba(32, 42, 64, 240) : ui::rgba(20, 28, 42, 232), 6.0f,
                sel ? ui::rgba(20, 24, 40, 245) : ui::rgba(13, 18, 29, 238));
    out_ui.frame(hero_x0, hero_y0, hero_x0 + hero_w, hero_y0 + hero_h,
                 sel ? ui::fade(accent, 0.55) : ui::rgba(255, 255, 255, 28), 1.0f, 6.0f);
    out_ui.rect(hero_x0 + 10.0f, hero_y0 + hero_h - 6.0f, hero_x0 + hero_w - 10.0f, hero_y0 + hero_h - 3.0f,
                sel ? accent : ui::rgba(80, 98, 124, 160), 1.5f);
    draw_fitted_text(out_ui, hero_x0 + 0.5f * hero_w, hero_y0 + 24.0f,
                     opt.make_name.empty() ? upper_ascii(opt.media_name) : upper_ascii(opt.make_name),
                     make_text_style(18.0f, sel ? ui::rgba(255, 255, 255, 255) : ui::rgba(204, 218, 236, 235),
                                     ui::Align::kCenter, ui::Font::kE),
                     hero_w - 24.0f, 11.0f);
    draw_fitted_text(out_ui, hero_x0 + 0.5f * hero_w, hero_y0 + 54.0f, "HORIZON FESTIVAL SHOWROOM",
                     make_text_style(8.4f, sel ? cyan : ui::rgba(136, 156, 180, 215), ui::Align::kCenter, ui::Font::kD),
                     hero_w - 24.0f, 7.0f);
  }

  draw_fitted_text(out_ui, cx0 + 16.0f, cy0 + 140.0f, std::to_string(opt.year) + " " + upper_ascii(opt.make_name),
                   make_text_style(9.2f, sel ? accent : ui::rgba(164, 184, 208, 232), ui::Align::kLeft, ui::Font::kB),
                   card_w - 32.0f, 7.4f);
  draw_wrapped_text(out_ui, cx0 + 16.0f, cy0 + 158.0f, opt.display_name.empty() ? opt.media_name : opt.display_name,
                    make_text_style(14.0f, ui::rgba(252, 254, 255, 255), ui::Align::kLeft, ui::Font::kE),
                    card_w - 32.0f, 18.0f, 2, 9.5f);

  const std::string cls = opt.class_letter.empty() ? class_letter_for_pi(game_id_, opt.pi) : opt.class_letter;
  draw_class_pi_badge(out_ui, cx0 + 16.0f, cy0 + 202.0f, 24.0f, cls, opt.pi);
  draw_fitted_text(out_ui, cx1 - 16.0f, cy0 + 209.0f, "FESTIVAL STARTER",
                   make_text_style(8.4f, sel ? cyan : ui::rgba(148, 168, 192, 220), ui::Align::kRight, ui::Font::kD),
                   card_w - 130.0f, 7.0f);
  out_ui.rect(cx0 + 16.0f, cy0 + 236.0f, cx1 - 16.0f, cy0 + 237.0f, ui::rgba(255, 255, 255, 28));

  draw_wrapped_text(out_ui, cx0 + 16.0f, cy0 + 248.0f,
                    opt.desc.empty() ? std::string("READY FOR SOUTHERN EUROPE CHAMPIONSHIPS & ROAD TRIPS") : opt.desc,
                    make_text_style(9.0f, sel ? ui::rgba(220, 232, 246, 244) : ui::rgba(164, 182, 204, 226),
                                    ui::Align::kLeft, ui::Font::kB),
                    card_w - 32.0f, 15.0f, 3, 7.4f);

  const float btn_y0 = cy1 - 52.0f;
  const float btn_y1 = cy1 - 14.0f;
  out_ui.rect(cx0 + 16.0f, btn_y0, cx1 - 16.0f, btn_y1, sel ? accent : ui::rgba(28, 36, 52, 230), 5.0f,
              sel ? magenta : ui::rgba(28, 36, 52, 230));
  out_ui.frame(cx0 + 16.0f, btn_y0, cx1 - 16.0f, btn_y1,
               sel ? ui::rgba(255, 244, 218, 220) : ui::rgba(255, 255, 255, 36), sel ? 1.4f : 1.0f, 5.0f);
  draw_fitted_text(
      out_ui, cx0 + 0.5f * card_w, btn_y0 + (sel ? 13.0f : 14.0f), sel ? "[ENTER] SELECT CAR" : "CLICK TO CHOOSE",
      make_text_style(sel ? 10.8f : 9.5f, sel ? ui::rgba(255, 255, 255, 255) : ui::rgba(182, 198, 218, 232),
                      ui::Align::kCenter, ui::Font::kE),
      card_w - 44.0f, 7.8f);
}

void MultiGameShell::render_starter_car(ui::List& out_ui, float vw, float vh) const {
  const auto& opts = effective_starter_options();
  if (opts.empty()) return;

  const uint32_t accent = ui::rgba(246, 152, 24, 255);
  const uint32_t magenta = ui::rgba(232, 48, 128, 255);
  const StarterCarLayout L = compute_starter_car_layout(vw, vh, opts.size());
  const size_t focus_idx = std::min(starter_cursor_, opts.size() - 1u);
  const size_t win_start =
      (opts.size() > L.visible_cards && focus_idx >= L.visible_cards) ? (focus_idx - L.visible_cards + 1u) : 0u;

  out_ui.shadow(L.mx0, L.my0, L.mx0 + L.mw, L.my0 + L.mh, ui::rgba(0, 0, 0, 165), 10.0f, 10.0f);
  out_ui.rect(L.mx0, L.my0, L.mx0 + L.mw, L.my0 + L.mh, ui::rgba(11, 16, 26, 242), 10.0f, ui::rgba(7, 11, 19, 248));
  out_ui.frame(L.mx0, L.my0, L.mx0 + L.mw, L.my0 + L.mh, ui::rgba(255, 255, 255, 42), 1.2f, 10.0f);
  out_ui.rect(L.mx0 + 10.0f, L.my0, L.mx0 + L.mw - 10.0f, L.my0 + 4.0f, accent, 2.0f, magenta);

  const float modal_cx = L.mx0 + 0.5f * L.mw;
  draw_fitted_text(out_ui, modal_cx, L.my0 + 17.0f, "HORIZON EUROPE FESTIVAL - NEW DRIVER WELCOME",
                   make_text_style(9.5f, accent, ui::Align::kCenter, ui::Font::kD), L.mw - 64.0f, 7.5f);
  draw_fitted_text(out_ui, modal_cx, L.my0 + 37.0f, "CHOOSE YOUR FIRST HORIZON CAR",
                   make_text_style(21.5f, ui::rgba(252, 254, 255, 255), ui::Align::kCenter, ui::Font::kE), L.mw - 64.0f,
                   13.0f);
  draw_fitted_text(out_ui, modal_cx, L.my0 + 69.0f, "SELECT YOUR STARTING VEHICLE FOR THE SOUTHERN EUROPE ROAD TRIP",
                   make_text_style(9.8f, ui::rgba(176, 196, 218, 235), ui::Align::kCenter, ui::Font::kB), L.mw - 64.0f,
                   7.5f);
  out_ui.rect(L.mx0 + 28.0f, L.my0 + 95.0f, L.mx0 + L.mw - 28.0f, L.my0 + 96.0f, ui::rgba(255, 255, 255, 30));

  for (size_t i = 0; i < L.visible_cards && (win_start + i) < opts.size(); ++i) {
    const size_t opt_idx = win_start + i;
    const float cx0 = L.cards_x0 + static_cast<float>(i) * (L.card_w + L.card_gap);
    render_starter_car_card(out_ui, opts[opt_idx], opt_idx, opt_idx == focus_idx, cx0, L.cards_y0, L.card_w, L.card_h);
  }

  out_ui.rect(L.mx0 + 28.0f, L.prompt_y0, L.mx0 + L.mw - 28.0f, L.prompt_y0 + L.prompt_h, ui::rgba(20, 28, 42, 232),
              6.0f);
  out_ui.frame(L.mx0 + 28.0f, L.prompt_y0, L.mx0 + L.mw - 28.0f, L.prompt_y0 + L.prompt_h, ui::fade(accent, 0.55), 1.0f,
               6.0f);
  draw_fitted_text(out_ui, modal_cx, L.prompt_y0 + 14.5f, "[LEFT/RIGHT] CHOOSE   [ENTER] SELECT CAR",
                   make_text_style(10.5f, ui::rgba(252, 236, 186, 252), ui::Align::kCenter, ui::Font::kD), L.mw - 84.0f,
                   8.0f);
}

}  // namespace carview
