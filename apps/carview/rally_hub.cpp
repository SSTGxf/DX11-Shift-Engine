#include "rally_hub.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>

#include "game_hud.h"
#include "hud_scene.h"
#include "hud_screen.h"
#include "pause_screen.h"
#include "scene_screen.h"
#include "ui4_chrome.h"

namespace carview {
namespace {

constexpr uint32_t kWhite = ui::rgba(248, 249, 252, 255);
constexpr uint32_t kMuted = ui::rgba(174, 180, 192, 255);
constexpr uint32_t kRallyGold = ui::rgba(255, 184, 28, 255);
constexpr uint32_t kRallyOrange = ui::rgba(242, 108, 30, 255);
constexpr uint32_t kRallyRed = ui::rgba(228, 48, 52, 255);
constexpr uint32_t kRallyGreen = ui::rgba(46, 204, 113, 255);
constexpr uint32_t kRallyYellow = ui::rgba(0xDA, 0xFF, 0x00, 255);
constexpr uint32_t kRallyCyan = ui::rgba(62, 198, 242, 255);

uint32_t icon_accent_color(race::PaceIconKind kind) {
  switch (kind) {
    case race::PaceIconKind::kEasyLeft:
    case race::PaceIconKind::kEasyRight: return kRallyGreen;
    case race::PaceIconKind::kMediumLeft:
    case race::PaceIconKind::kMediumRight: return kRallyYellow;
    case race::PaceIconKind::kHardLeft:
    case race::PaceIconKind::kHardRight: return kRallyOrange;
    case race::PaceIconKind::kSquareLeft:
    case race::PaceIconKind::kSquareRight:
    case race::PaceIconKind::kHairpinLeft:
    case race::PaceIconKind::kHairpinRight: return kRallyRed;
    case race::PaceIconKind::kCrest:
    case race::PaceIconKind::kJump: return kRallyGold;
    case race::PaceIconKind::kCaution: return kRallyRed;
    default: return kWhite;
  }
}

// Formats a car name cleanly through car_name(), falling back to readable title case
// if a raw internal car media ID (e.g. "SUB_IMPREZA22B_98") is passed without DB bound.
std::string resolve_rally_car_name(const std::string& raw) {
  if (raw.empty()) return "Rally Spec Car";
  const std::string mapped = car_name(raw);
  if (!mapped.empty() && mapped != raw) return mapped;
  // Detect raw MEDIA_ID_YY pattern (underscores + uppercase).
  if (raw.find('_') == std::string::npos) return raw;
  static const std::pair<const char*, const char*> kKnown[] = {
      {"SUB_IMPREZA22B_98", "1998 Subaru Impreza 22B STi"},
      {"SUB_IMPREZAWRX_05", "2005 Subaru Impreza WRX STi"},
      {"SUB_WRXSTI_11", "2011 Subaru WRX STI"},
      {"MIT_LANCEREVO6_99", "1999 Mitsubishi Lancer Evo VI GSR"},
      {"MIT_LANCEREVO10_08", "2008 Mitsubishi Lancer Evo X GSR"},
      {"FOR_ESCORTCOSWORTH_92", "1992 Ford Escort RS Cosworth"},
      {"FOR_SVTRAPTOR_11", "2011 Ford F-150 SVT Raptor"},
      {"LAN_037STRADALE_82", "1982 Lancia 037 Stradale"},
      {"LAN_DELTAS4_86", "1986 Lancia Delta S4"},
      {"AUD_SPORTQUATTRO_83", "1983 Audi Sport Quattro"},
      {"PEU_205TURBO16_84", "1984 Peugeot 205 Turbo 16"},
      {"TOY_CELICAGT4_94", "1994 Toyota Celica GT-Four ST205"},
  };
  for (const auto& [k, v] : kKnown) {
    if (raw == k) return v;
  }
  std::string out;
  for (char c : raw) out.push_back(c == '_' ? ' ' : c);
  return out;
}

// CoDriverIconSet.xds is a 512x64 (8x1 horizontal strip of 64x64) sprite atlas of
// turn & hazard pace-note glyphs (0..4 turns, 5=Crest, 6=Jump, 7=Caution).
// Left turns mirror the right-turn cell horizontally.
bool codriver_atlas_cell(race::PaceIconKind kind, int& col, bool& mirror_x) {
  mirror_x = false;
  switch (kind) {
    case race::PaceIconKind::kEasyLeft: mirror_x = true; [[fallthrough]];
    case race::PaceIconKind::kEasyRight: col = 0; return true;
    case race::PaceIconKind::kMediumLeft: mirror_x = true; [[fallthrough]];
    case race::PaceIconKind::kMediumRight: col = 1; return true;
    case race::PaceIconKind::kHardLeft: mirror_x = true; [[fallthrough]];
    case race::PaceIconKind::kHardRight: col = 2; return true;
    case race::PaceIconKind::kSquareLeft: mirror_x = true; [[fallthrough]];
    case race::PaceIconKind::kSquareRight: col = 3; return true;
    case race::PaceIconKind::kHairpinLeft: mirror_x = true; [[fallthrough]];
    case race::PaceIconKind::kHairpinRight: col = 4; return true;
    case race::PaceIconKind::kCrest: col = 5; return true;
    case race::PaceIconKind::kJump: col = 6; return true;
    case race::PaceIconKind::kCaution: col = 7; return true;
    default: return false;
  }
}

void draw_codriver_icon(ui::List& out, race::PaceIconKind kind, float x0, float y0, float x1, float y1, uint32_t col) {
  std::array<float, 4> sheet{};
  int cx = 0;
  bool mirror_x = false;
  if (codriver_atlas_cell(kind, cx, mirror_x) &&
      (ui_texture("HUD/RALLY/CODRIVERICONSET", sheet) || ui_texture("Hud/Rally/CoDriverIconSet", sheet))) {
    const float du = (sheet[2] - sheet[0]) * 0.125f;  // 8 cells across 512x64 strip
    float u0 = sheet[0] + float(cx) * du;
    float u1 = u0 + du;
    const float v0 = sheet[1];
    const float v1 = sheet[3];
    if (mirror_x) std::swap(u0, u1);
    out.image(x0, y0, x1, y1, {u0, v0, u1, v1}, col);
    return;
  }
  // Crisp sharp-edged fallback glyph when Rally DLC CoDriverIconSet.xds is absent (never stick-figure boxes).
  const char* sym = "!";
  switch (kind) {
    case race::PaceIconKind::kEasyLeft: sym = "6L"; break;
    case race::PaceIconKind::kEasyRight: sym = "6R"; break;
    case race::PaceIconKind::kMediumLeft: sym = "4L"; break;
    case race::PaceIconKind::kMediumRight: sym = "4R"; break;
    case race::PaceIconKind::kHardLeft: sym = "2L"; break;
    case race::PaceIconKind::kHardRight: sym = "2R"; break;
    case race::PaceIconKind::kSquareLeft: sym = "90L"; break;
    case race::PaceIconKind::kSquareRight: sym = "90R"; break;
    case race::PaceIconKind::kHairpinLeft: sym = "HP L"; break;
    case race::PaceIconKind::kHairpinRight: sym = "HP R"; break;
    case race::PaceIconKind::kCrest: sym = "^"; break;
    case race::PaceIconKind::kJump: sym = "^^"; break;
    case race::PaceIconKind::kCaution: sym = "!"; break;
    default: break;
  }
  const float h = y1 - y0;
  ui::TextStyle ts = ui4::style(ui::Font::kE, h * 0.56f, col, ui::Align::kCenter);
  ui4::fit_text(sym, ts, x1 - x0 - 4.0f, h * 0.28f);
  out.text(0.5f * (x0 + x1), 0.5f * (y0 + y1) - 0.5f * ts.size, sym, ts);
}

}  // namespace

std::string rally_time_str(double seconds) {
  if (seconds < 0.0) return "--:--.---";
  const int total_ms = int(std::llround(seconds * 1000.0));
  const int mins = total_ms / 60000;
  const int secs = (total_ms / 1000) % 60;
  const int ms = total_ms % 1000;
  char buf[32];
  std::snprintf(buf, sizeof buf, "%02d:%02d.%03d", mins, secs, ms);
  return buf;
}

std::string rally_gap_str(double seconds) {
  if (std::fabs(seconds) < 0.0005) return "LEADER";
  char buf[32];
  std::snprintf(buf, sizeof buf, "%+.2fs", seconds);
  return buf;
}

void build_rally_pace_notes_hud(ui::List& out, const RallyStageHud& st, float w, float h) {
  if (!st.active) return;
  const float u = h / 720.0f;

  // Prefer 947_HUD's native HUDCoDriver and RallySplitTime subtrees (stage clock
  // renders natively via HUDTimes in draw_hud_race). Fall back to hand-drawn
  // widgets only when 947_HUD is unavailable or lacks those subtrees.
  const bool native_codriver = draw_hud_rally_codriver(out, st, w, h, u);
  const bool native_split = draw_hud_rally_split_time(out, st, w, h, u);
  if (native_codriver && native_split) return;

  // 1. Fallback top-center Co-Driver Pace-Note Strip when 947_HUD lacks HUDCoDriver.
  if (!native_codriver && st.pace.active && (!st.pace.icons.empty() || !st.pace.modifiers.empty())) {
    const size_t n_icons = std::min<size_t>(st.pace.icons.size(), 4);
    const float card_w = 78.0f * u;
    const float card_h = 78.0f * u;
    const float gap = 8.0f * u;
    const float strip_w = n_icons > 0 ? (float(n_icons) * card_w + float(n_icons - 1) * gap) : 210.0f * u;
    const float x0 = 0.5f * (w - strip_w);
    const float y0 = 40.0f * u;

    // Gentle tilt keeps upper-right corner safely below y >= 34*u (zero top-edge clipping).
    ui4::TiltScope tilt(out, 0.5f * w, y0 + 0.5f * card_h, ui4::kTiltRad * 0.35f);
    for (size_t i = 0; i < n_icons; ++i) {
      const auto& ic = st.pace.icons[i];
      const float ix = x0 + float(i) * (card_w + gap);
      const uint32_t accent = icon_accent_color(ic.kind);
      const uint32_t bg = ic.active ? ui4::kBrushBlack : ui4::kPillGrey;
      out.rect(ix, y0, ix + card_w, y0 + card_h, bg);
      out.rect(ix, y0, ix + card_w, y0 + 4.0f * u, accent);
      if (ic.active) {
        out.rect(ix, y0 + card_h - 3.0f * u, ix + card_w, y0 + card_h, ui4::kPink);
      }
      draw_codriver_icon(out, ic.kind, ix + 11.0f * u, y0 + 7.0f * u, ix + card_w - 11.0f * u, y0 + card_h - 22.0f * u,
                         accent);

      ui::TextStyle ts = ui4::style(ui::Font::kE, 14.0f * u, kWhite, ui::Align::kCenter);
      ui4::fit_text(ic.label, ts, card_w - 8.0f * u, 9.0f * u);
      out.text(ix + card_w * 0.5f, y0 + card_h - 19.0f * u, ic.label, ts);
    }

    // Modifier pills ("50M", "DON'T CUT", "CREST", "CAUTION") on slim sharp HUDPILL01.
    if (!st.pace.modifiers.empty()) {
      const float my = y0 + card_h + 6.0f * u;
      std::string mod_line;
      for (const auto& m : st.pace.modifiers) {
        if (!mod_line.empty()) mod_line += "   •   ";
        mod_line += m;
      }
      ui::TextStyle ms = ui4::style(ui::Font::kE, 13.0f * u, ui4::kYellow, ui::Align::kCenter);
      const float max_mw = std::max(200.0f * u, w * 0.40f);
      ui4::fit_text(mod_line, ms, max_mw - 28.0f * u, 9.0f * u);
      const float mw = std::clamp(ui::List::measure(mod_line, ms) + 34.0f * u, 140.0f * u, max_mw);
      ui4::pill(out, 0.5f * w - 0.5f * mw, my, 0.5f * w + 0.5f * mw, my + 24.0f * u, ui4::kBrushBlack,
                ui4::PillKind::kHud01);
      out.text(w * 0.5f, my + 0.5f * (24.0f * u - ms.size), mod_line, ms);
    }
  }

  if (native_split) return;

  // 2. Fallback top-right Rally Stage Split Timer & Stage Progress when 947_HUD lacks RallySplitTime.
  const float rw = 286.0f * u;
  const float rx1 = w - 72.0f * u;
  const float rx0 = rx1 - rw;
  const float ry0 = 40.0f * u;

  // Stage header brush strip
  {
    ui4::TiltScope stilt(out, 0.5f * (rx0 + rx1), ry0 + 13.0f * u, ui4::kTiltRad * 0.35f);
    ui4::brush(out, rx0, ry0, rx1, ry0 + 26.0f * u, ui4::kBrushBlack, false);
    char hdr[96];
    std::snprintf(hdr, sizeof hdr, "STAGE %d/%d  %s", st.stage_number, st.total_stages,
                  st.championship_name.empty() ? "HORIZON RALLY" : st.championship_name.c_str());
    ui::TextStyle hs = ui4::style(ui::Font::kE, 12.0f * u, kRallyGold);
    ui4::fit_text(hdr, hs, rw - 24.0f * u, 8.5f * u);
    out.text(rx0 + 12.0f * u, ry0 + 0.5f * (26.0f * u - hs.size), hdr, hs);
  }

  // Live clock + percent pill with text-fit clamping so neither ever overflows or clips.
  const float cy0 = ry0 + 30.0f * u;
  ui4::pill(out, rx0, cy0, rx1, cy0 + 32.0f * u, ui4::kPillGrey, ui4::PillKind::kHud01);
  const std::string clk_str = rally_time_str(std::max(0.0, st.stage_clock));
  ui::TextStyle clk_ts = ui4::style(ui::Font::kE, 21.0f * u, kWhite);
  ui4::fit_text(clk_str, clk_ts, rw - 82.0f * u, 13.0f * u);
  out.text(rx0 + 12.0f * u, cy0 + 0.5f * (32.0f * u - clk_ts.size), clk_str, clk_ts);
  char pct[24];
  std::snprintf(pct, sizeof pct, "%d%%", int(std::lround(std::clamp(st.progress, 0.0, 1.0) * 100.0)));
  ui::TextStyle pct_ts = ui4::style(ui::Font::kB, 14.0f * u, ui4::kYellow, ui::Align::kRight);
  ui4::fit_text(pct, pct_ts, 58.0f * u, 10.0f * u);
  out.text(rx1 - 12.0f * u, cy0 + 0.5f * (32.0f * u - pct_ts.size), pct, pct_ts);

  // Sharp flat 4-split sector bar (ZERO corner radius).
  const int sectors = std::max(1, st.total_splits + 1);
  const float bar_y = cy0 + 36.0f * u;
  const float seg_gap = 3.0f * u;
  const float seg_w = (rw - seg_gap * float(sectors - 1)) / float(sectors);
  for (int i = 0; i < sectors; ++i) {
    const float sx0 = rx0 + float(i) * (seg_w + seg_gap);
    const float sec_lo = float(i) / float(sectors);
    const float sec_hi = float(i + 1) / float(sectors);
    const float fill = std::clamp((float(st.progress) - sec_lo) / std::max(1e-4f, sec_hi - sec_lo), 0.0f, 1.0f);
    out.rect(sx0, bar_y, sx0 + seg_w, bar_y + 7.0f * u, ui::rgba(33, 33, 33, 210));
    if (fill > 0.001f) {
      const uint32_t col = (i < st.splits_passed) ? kRallyGreen : ui4::kPink;
      out.rect(sx0, bar_y, sx0 + seg_w * fill, bar_y + 7.0f * u, col);
    }
  }

  // Live split delta callout strip with SplitTimeIcons.xds badge when available.
  if (st.last_split_age < 4.5 && st.splits_passed > 0) {
    const float dy = bar_y + 12.0f * u;
    const bool faster = st.last_split_delta <= 0.0;
    const uint32_t dcol = faster ? kRallyGreen : ui4::kPink;
    ui4::pill(out, rx0, dy, rx1, dy + 26.0f * u, dcol, ui4::PillKind::kHud02);
    float text_cx = rx0 + rw * 0.5f;
    float text_max_w = rw - 24.0f * u;
    std::array<float, 4> split_uv{};
    if (ui_texture("HUD/RALLY/SPLITTIMEICONS", split_uv) || ui_texture("Hud/Rally/SplitTimeIcons", split_uv)) {
      // SplitTimeIcons.xds is a 4-cell horizontal strip (0.25 U per cell).
      const float sdu = split_uv[2] - split_uv[0];
      const float cdu = sdu * 0.25f;
      const int cell = faster ? 0 : 1;
      const std::array<float, 4> cuv = {split_uv[0] + float(cell) * cdu, split_uv[1],
                                        split_uv[0] + float(cell + 1) * cdu, split_uv[3]};
      const float isz = 18.0f * u;
      out.image(rx0 + 10.0f * u, dy + 4.0f * u, rx0 + 10.0f * u + isz, dy + 4.0f * u + isz, cuv, kWhite);
      text_cx = rx0 + 16.0f * u + (rw - 16.0f * u) * 0.5f;
      text_max_w = rw - 42.0f * u;
    }
    char dbuf[64];
    std::snprintf(dbuf, sizeof dbuf, "SPLIT %d   %+.2fs", st.splits_passed, st.last_split_delta);
    ui::TextStyle ds = ui4::style(ui::Font::kE, 14.0f * u, faster ? ui4::kInk : kWhite, ui::Align::kCenter);
    ui4::fit_text(dbuf, ds, text_max_w, 9.5f * u);
    out.text(text_cx, dy + 0.5f * (26.0f * u - ds.size), dbuf, ds);
  }
}

// The hub (game_rally_free_roam_flow's rally_hub: CShowUIScreen_RallyHub on
// H_RALLY_HUB over BgLoop.wmv, the player car removed). The scene is the
// street race hub's: seven ticket slots, StreetRaceTicket4 the focused one,
// a title tape, the player bar and the help bar. interim (SPEC_QUESTIONS
// Q211; no capture of the original hub): the tickets are the unlocked
// championships in MultiStageSeries order, centred on the focused slot.
namespace {

constexpr std::string_view kRallyHubScene = "H_RALLY_HUB";
constexpr int kTicketSlots = 7, kFocusSlot = 4;

namespace hub_text {
constexpr StringRef kTitle{"rally", {}, 0x2794, "HORIZON RALLY"};
constexpr StringRef kBestTime{"rally", {}, 0x775B, "BEST TIME: {0}"};
constexpr StringRef kWinnerTakes{"CareerEventUI", {}, 0x4293, "WINNER TAKES"};
constexpr StringRef kNew{"CareerEventUI", "IDS_New", 0, "NEW"};
constexpr StringRef kTrackLayout{"rally", {}, 0x2E2A, "TRACK LAYOUT"};
constexpr StringRef kEntryRestrictions{"CareerEventUI", {}, 0x4953, "ENTRY RESTRICTIONS:"};
constexpr StringRef kNoRestrictions{"InGame", {}, 0x8C7F, "There are no restrictions for this event."};
constexpr StringRef kCurrentCarEligible{"Calendar", {}, 0x8FCA, "CURRENT CAR ELIGIBLE"};
constexpr StringRef kClassOrBelow{"CareerEventUI", {}, 0x7013, "Car Class must be {0} or below."};
constexpr StringRef kCredits{"UnitStrings", "IDS_Units_Credits", 0, "{0} Cr"};
constexpr StringRef kEnterEvent{"HelpButtons", {}, 0x494B, "ENTER EVENT"};
constexpr StringRef kBack{"HelpButtons", "IDS_Back", 0, "BACK"};
constexpr StringRef kSelect{"HelpButtons", "IDS_Select", 0, "SELECT"};
// The engine's own (no table has them).
constexpr StringRef kExtras{{}, {}, 0, "EXTRAS", true};
constexpr StringRef kReplayHeats{{}, {}, 0, "REPLAY HORIZON RALLY HEATS", true};
constexpr StringRef kFitKit{{}, {}, 0, "FIT RALLY KIT", true};
constexpr StringRef kKitFitted{{}, {}, 0, "RALLY KIT FITTED", true};
constexpr StringRef kSwitchCar{{}, {}, 0, "SWITCH CAR / GARAGE", true};
constexpr StringRef kWorkshop{{}, {}, 0, "DAK'S WORKSHOP", true};
constexpr StringRef kAutoshow{{}, {}, 0, "RALLY AUTOSHOW", true};
constexpr StringRef kFreeRoam{{}, {}, 0, "FREE ROAM COLORADO DIRT", true};
constexpr StringRef kReturn{{}, {}, 0, "RETURN TO COLORADO", true};
constexpr StringRef kRivals{{}, {}, 0, "RALLY RIVALS (TIME TRIAL)", true};
}  // namespace hub_text

std::string hub_upper(std::string s) {
  for (char& c : s) c = char(std::toupper(static_cast<unsigned char>(c)));
  return s;
}

int hub_child(const SceneDraw& sd, int parent, std::string_view name) {
  for (int c : sd.children_of(parent))
    if (sd.object_name(c) == name) return c;
  return -1;
}

void show_all(SceneScreen& sc, int node) {
  if (node < 0) return;
  sc.show(node);
  for (int c : sc.scene().children_of(node)) show_all(sc, c);
}

void tint_ticket_tape(SceneScreen& sc, int tape_node, uint32_t col) {
  if (tape_node < 0 || col == 0u) return;
  sc.at(tape_node).tint = col;
  for (int c : sc.scene().children_of(tape_node)) sc.at(c).tint = col;
}

uint32_t contrast_text_for(uint32_t bg_rgba) {
  const float r = float((bg_rgba >> 16) & 0xFFu);
  const float g = float((bg_rgba >> 8) & 0xFFu);
  const float b = float(bg_rgba & 0xFFu);
  const float lum = 0.299f * r + 0.587f * g + 0.114f * b;
  return lum > 152.0f ? ui4::kInk : kWhite;
}

void bind_rally_ticket(SceneScreen& sc, int slot, const RallyHubItem& it) {
  const int tk = sc.node("VisibilityGroup/Ticket", slot);
  if (tk < 0) return;
  const int bg = sc.node("bg", tk);
  if (bg >= 0 && !it.ticket.empty())
    sc.at(bg).texture = "EVENTTICKETS/RALLYTICKETS/" + hub_upper(it.ticket);

  auto ui_col = [&](size_t idx, uint32_t fallback) -> uint32_t {
    if (!it.has_ui_colors || idx >= it.ui_colors.size()) return fallback;
    const uint32_t v = it.ui_colors[idx];
    if ((v & 0x00FFFFFFu) == 0u && v == 0u) return fallback;
    return (v & 0xFF000000u) ? v : (0xFF000000u | v);
  };

  // Show retail H_RALLY_HUB Tape + TEXT_RACE_TIME (BEST TIME) and Points tape.
  const int time_tape = sc.node("Tape", tk);
  const int race_time = sc.node("TEXT_RACE_TIME", tk);
  const int points_grp = sc.node("Points", tk);
  const int points_txt = sc.node("TEXT_POINTS", tk);
  const int cash_txt = sc.node("TEXT_CASH_AVAILABLE", tk);
  const int credits = sc.node("TEXT_CREDITS", tk);
  if (!it.unlocked) {
    show_all(sc, time_tape);
    sc.show(race_time);
    sc.text(race_time, "LOCKED");
    if (race_time >= 0) sc.at(race_time).tint = kRallyRed;
  } else {
    show_all(sc, time_tape);
    sc.show(race_time);
    const std::string tval = it.best_time_s > 0.0 ? rally_time_str(it.best_time_s) : std::string("--:--.---");
    sc.text(race_time, format1(text_of(hub_text::kBestTime), tval));
  }
  if (it.points_reward > 0) {
    show_all(sc, points_grp);
    sc.text(points_txt, std::to_string(it.points_reward) + " PTS");
  } else {
    sc.hide(points_grp);
  }

  sc.text(cash_txt, text_of(hub_text::kWinnerTakes));
  sc.text(credits, format1(text_of(hub_text::kCredits), thousands(it.cash_prize)));
  // Apply EventUIColors palette to the unlocked championship ticket tapes with readable contrast.
  if (it.unlocked && it.has_ui_colors) {
    const uint32_t c0 = ui_col(0, 0u);
    const uint32_t c1 = ui_col(1, c0);
    const uint32_t c2 = ui_col(2, c0);
    const uint32_t c3 = ui_col(3, c1);
    if (c0 != 0u) {
      tint_ticket_tape(sc, time_tape, c0);
      if (race_time >= 0) sc.at(race_time).tint = contrast_text_for(c0);
    }
    if (c1 != 0u) {
      tint_ticket_tape(sc, sc.node("CashAvailable/Tape", tk), c1);
      if (cash_txt >= 0) sc.at(cash_txt).tint = contrast_text_for(c1);
    }
    if (c2 != 0u) {
      tint_ticket_tape(sc, sc.node("Credits/Tape", tk), c2);
      if (credits >= 0) sc.at(credits).tint = contrast_text_for(c2);
    }
    if (c3 != 0u && it.points_reward > 0) {
      tint_ticket_tape(sc, sc.node("Points/Tape", tk), c3);
      if (points_txt >= 0) sc.at(points_txt).tint = contrast_text_for(c3);
    }
  }
  // The stackers are not run: the prize sits on its own tape, under WINNER
  // TAKES (the scene rests it over the cash tape).
  const SceneDraw& sd = sc.scene();
  if (const int tape = sc.node("Credits/Tape", tk); tape >= 0 && credits >= 0)
    if (const int mid = hub_child(sd, tape, "Centre"); mid >= 0) {
      const auto r = sd.rect(mid);
      sc.at(credits).dy = 0.5f * (r[1] + r[3]) - sd.at(credits)[1];
    }
  if (const int icon = sc.node("CarClass/ClassIcon", tk); icon >= 0) {
    if (it.class_badge.empty()) sc.hide(icon);
    else sc.at(icon).texture = "PICLASS/CLASS_" + hub_upper(it.class_badge) + "_SM";
  }
  const int el = sc.node("TEXT_ELIGIBILITY", tk);
  if (!it.unlocked) {
    sc.show(el);
    sc.text(el, it.lock_reason.empty() ? "LOCKED" : it.lock_reason);
    if (el >= 0) sc.at(el).tint = kMuted;
    // Grey/dim locked championship ticket rather than hiding it.
    sc.at(tk).alpha = 0.62f;
    if (bg >= 0) sc.at(bg).tint = ui::rgba(128, 132, 142, 235);
    sc.hide(sc.node("CompleteSticker", tk));
    sc.hide(sc.node("NewSticker", tk));
    return;
  }
  if (it.eligible) {
    sc.show(el);
    sc.text(el, text_of(hub_text::kCurrentCarEligible));
  } else {
    sc.show(el);
    sc.text(el, !it.status_badge.empty() ? it.status_badge : "INELIGIBLE CAR");
    if (el >= 0) sc.at(el).tint = kRallyGold;
  }
  if (it.best_place > 0) {
    show_all(sc, sc.node("CompleteSticker", tk));
    if (const int st_ic = sc.node("CompleteSticker/StickerComplete", tk); st_ic >= 0) {
      if (it.best_place == 1) sc.at(st_ic).texture = "ICONS/TICKETSTICKERGOLD";
      else if (it.best_place == 2) sc.at(st_ic).texture = "ICONS/TICKETSTICKERSILVER";
      else if (it.best_place == 3) sc.at(st_ic).texture = "ICONS/TICKETSTICKERBRONZE";
      else sc.at(st_ic).texture = "ICONS/TICKETSTICKERSILVER";
    }
    sc.text(sc.node("CompleteSticker/TEXT_POS", tk), std::to_string(it.best_place) + place_suffix(it.best_place));
    sc.hide(sc.node("NewSticker", tk));
  } else {
    sc.hide(sc.node("CompleteSticker", tk));
    show_all(sc, sc.node("NewSticker", tk));
    sc.text(sc.node("NewSticker/TEXT_NEW", tk), text_of(hub_text::kNew));
  }
}

void bind_track_layout(SceneScreen& sc, int slot, const RallyHubItem& it) {
  const int rs = sc.node("Restrictions");
  if (rs < 0) return;
  show_all(sc, rs);
  sc.hide(sc.node("VisibilityGroup/Ticket", slot));
  sc.hide(sc.node("VisibilityGroup/Shadow", slot));
  const std::string t = hub_upper(it.ticket);
  if (const int bg = sc.node("bg", rs); bg >= 0) sc.at(bg).texture = "EVENTTICKETS/RALLYTICKETS/REVERSE/" + t;
  if (const int map = sc.node("Rectangle", rs); map >= 0) sc.at(map).texture = "EVENTTICKETS/RALLYTICKETS/TRACKS/" + t;
  sc.text(sc.node("TEXT_RESTRICTIONS_TITLE", rs), text_of(hub_text::kEntryRestrictions));
  const int rv = sc.node("TEXT_RESTRICTIONS_VALUE", rs);
  sc.text(rv, sc.wrap(rv, it.restriction.empty() ? text_of(hub_text::kNoRestrictions) : it.restriction));
  sc.text(sc.node("TEXT_RESTRICTIONS_TRACK", rs), text_of(hub_text::kTrackLayout));
}

// Retail-parity Rally Conversion Confirmation Modal (H_POPUP_MENU / FH1 style).
void draw_rally_kit_confirm_modal(ui::List& out, const RallyHubState& st, float w, float h) {
  const float u = std::max(0.25f, std::min(w / 1280.0f, h / 720.0f));
  out.fullscreen_backdrop(0.0f, 0.0f, w, h, ui::rgba(0, 0, 0, 188));

  const auto& plan = st.kit_plan;
  const bool has_aero = plan.optional_aero_count > 0;
  const bool can_install = plan.ok && !plan.already_complete && st.credits >= plan.total_cost;
  const bool cap_exceeded = plan.ok && plan.exceeds_class_cap(st.kit_target_max_class);

  const float pw = std::min(700.0f * u, w - 88.0f * u);
  const float ph = 476.0f * u;
  const float x0 = 0.5f * (w - pw);
  const float y0 = 0.5f * (h - ph) - 10.0f * u;
  const float x1 = x0 + pw;
  const float y1 = y0 + ph;

  {
    ui4::TiltScope tilt(out, 0.5f * w, 0.5f * (y0 + y1), ui4::kTiltRad * 0.35f);

    ui4::panel(out, x0, y0, x1, y1, u, ui4::kCharcoalDark, kRallyGold, 0, true);
    ui4::title_tape(out, u, x0 + 18.0f * u, y0 - 20.0f * u, "HORIZON RALLY CONVERSION", ui4::kPink, 30.0f,
                    std::max(320.0f, pw / u - 36.0f));

    float y = y0 + 26.0f * u;
    if (!st.kit_target_event.empty()) {
      std::string sub = "REQUIRED FOR: " + st.kit_target_event;
      if (st.kit_target_max_class >= 0) {
        sub += "  (CLASS " + std::string(race::rally_class_name(st.kit_target_max_class)) + " OR BELOW)";
      }
      ui::TextStyle ss = ui4::style(ui::Font::kB, 12.0f * u, kRallyGold);
      ui4::fit_text(sub, ss, pw - 36.0f * u, 9.0f * u);
      out.text(x0 + 18.0f * u, y, sub, ss);
      y += 20.0f * u;
    }

    // Car header + Before -> After Class/PI projection strip.
    ui4::pill(out, x0 + 16.0f * u, y, x1 - 16.0f * u, y + 40.0f * u, ui4::kPillGrey, ui4::PillKind::kHud01);
    const std::string cname = resolve_rally_car_name(st.car_name);
    ui::TextStyle cs = ui4::style(ui::Font::kE, 15.0f * u, kWhite);
    ui4::fit_text(cname, cs, pw - 330.0f * u, 10.0f * u);
    out.text(x0 + 28.0f * u, y + 0.5f * (40.0f * u - cs.size), cname, cs);

    const std::string cls_before =
        plan.class_before > 0 ? std::string(race::rally_class_name(plan.class_before)) : st.car_class;
    const std::string cls_after =
        plan.class_after > 0 ? std::string(race::rally_class_name(plan.class_after)) : cls_before;
    const int pi_before = plan.pi_before > 0 ? plan.pi_before : st.car_pi;
    const int pi_after = plan.pi_after > 0 ? plan.pi_after : pi_before;
    ui4::class_badge(out, x1 - 284.0f * u, y + 7.0f * u, 26.0f * u, cls_before, pi_before, plan.class_before);
    ui4::opt_arrow(out, x1 - 178.0f * u, y + 20.0f * u, 13.0f * u, +1, cap_exceeded ? kRallyRed : kRallyGreen);
    ui4::class_badge(out, x1 - 162.0f * u, y + 7.0f * u, 26.0f * u, cls_after, pi_after, plan.class_after);
    const int dpi = pi_after - pi_before;
    if (dpi != 0) {
      char dpbuf[24];
      std::snprintf(dpbuf, sizeof dpbuf, "%+d", dpi);
      out.text(x1 - 24.0f * u, y + 13.0f * u, dpbuf,
               ui4::style(ui::Font::kE, 13.0f * u, cap_exceeded ? kRallyRed : kRallyGreen, ui::Align::kRight));
    }
    y += 48.0f * u;

    // Parts breakdown list (Core 3 + Optional Rally Aero).
    out.text(x0 + 20.0f * u, y, "CONVERSION PARTS", ui4::style(ui::Font::kB, 11.5f * u, kMuted));
    y += 18.0f * u;

    const float row_x0 = x0 + 16.0f * u, row_x1 = x1 - 16.0f * u;
    const float part_row_h = 24.0f * u;
    int shown_parts = 0;
    for (const auto& step : plan.steps) {
      if (shown_parts >= 6) break;
      ui4::pill(out, row_x0, y, row_x1, y + part_row_h,
                (shown_parts % 2 == 0) ? ui4::kBrushBlack : ui4::kRowAlt, ui4::PillKind::kHud01);
      const float ic_sz = part_row_h - 4.0f * u;
      const bool drew_icon = ui4::upgrade_part_icon(out, row_x0 + 8.0f * u, y + 2.0f * u, row_x0 + 8.0f * u + ic_sz,
                                                    y + 2.0f * u + ic_sz, step.part.part_enum, step.part.level, false);
      const float lbl_x = row_x0 + (drew_icon ? (16.0f * u + ic_sz) : 12.0f * u);
      std::string plabel = step.label;
      if (step.optional_aero) plabel += "  [OPTIONAL AERO]";
      ui::TextStyle pls = ui4::style(ui::Font::kB, 12.5f * u, step.optional_aero ? kRallyCyan : kWhite);
      ui4::fit_text(plabel, pls, (row_x1 - lbl_x) - 118.0f * u, 9.5f * u);
      out.text(lbl_x, y + 0.5f * (part_row_h - pls.size), plabel, pls);

      std::string pcost;
      uint32_t pcol = ui4::kYellow;
      if (step.already_fitted) {
        pcost = "FITTED";
        pcol = kRallyGreen;
      } else if (step.already_owned || step.cost <= 0) {
        pcost = "OWNED";
        pcol = kRallyGold;
      } else {
        pcost = thousands(step.cost) + " Cr";
      }
      out.text(row_x1 - 12.0f * u, y + 5.5f * u, pcost,
               ui4::style(ui::Font::kE, 12.0f * u, pcol, ui::Align::kRight));
      y += part_row_h + 4.0f * u;
      ++shown_parts;
    }
    if (shown_parts == 0) {
      ui4::pill(out, row_x0, y, row_x1, y + 28.0f * u, ui4::kBrushBlack, ui4::PillKind::kHud01);
      out.text(row_x0 + 12.0f * u, y + 7.0f * u,
               plan.message.empty() ? "No Horizon Rally Conversion parts available for this car" : plan.message,
               ui4::style(ui::Font::kB, 12.5f * u, kRallyRed));
      y += 34.0f * u;
    } else if (has_aero && !st.kit_include_optional_aero) {
      ui4::pill(out, row_x0, y, row_x1, y + part_row_h, ui4::kRowAlt, ui4::PillKind::kHud01);
      char abuf[96];
      std::snprintf(abuf, sizeof abuf, "Optional Rally Aero (%d parts, +%s Cr) — SKIPPED", plan.optional_aero_count,
                    thousands(plan.optional_aero_cost).c_str());
      out.text(row_x0 + 12.0f * u, y + 5.5f * u, abuf, ui4::style(ui::Font::kB, 12.0f * u, kMuted));
      y += part_row_h + 4.0f * u;
    }

    // Prominent warning banner BEFORE spending credits (ineligible / class cap / credits).
    std::string warn_msg;
    uint32_t warn_col = kRallyRed;
    if (!plan.ok || !st.kit_status.can_convert) {
      warn_msg = "CANNOT CONVERT THIS CAR TO FULL RALLY SPEC — PRESS Y IN HUB TO SWITCH CAR";
      warn_col = kRallyRed;
    } else if (plan.already_complete) {
      warn_msg = "HORIZON RALLY KIT ALREADY FITTED ON THIS CAR";
      warn_col = kRallyGreen;
    } else if (cap_exceeded) {
      warn_msg = "WARNING: RALLY KIT RAISES CAR TO CLASS " + cls_after + " (EXCEEDS CLASS " +
                 std::string(race::rally_class_name(st.kit_target_max_class)) + " CAP FOR THIS CHAMPIONSHIP)";
      warn_col = kRallyOrange;
    } else if (st.credits < plan.total_cost) {
      warn_msg = "INSUFFICIENT CREDITS — NEED " + thousands(plan.total_cost) + " Cr (HAVE " +
                 thousands(st.credits) + " Cr)";
      warn_col = kRallyRed;
    }
    if (!warn_msg.empty()) {
      y += 4.0f * u;
      ui4::pill(out, row_x0, y, row_x1, y + 28.0f * u, warn_col, ui4::PillKind::kHud02);
      ui::TextStyle ws = ui4::style(ui::Font::kE, 12.0f * u, warn_col == kRallyGreen ? ui4::kInk : kWhite,
                                    ui::Align::kCenter);
      ui4::fit_text(warn_msg, ws, (row_x1 - row_x0) - 20.0f * u, 8.5f * u);
      out.text(0.5f * (row_x0 + row_x1), y + 0.5f * (28.0f * u - ws.size), warn_msg, ws);
      y += 34.0f * u;
    }

    // Total cost & player balance strip.
    const float footer_y = y1 - 154.0f * u;
    y = std::max(y + 4.0f * u, footer_y);
    ui4::offwhite_strip(out, row_x0, y, row_x1, y + 28.0f * u, u, false);
    const std::string total_lbl = "TOTAL: " + thousands(plan.total_cost) + " Cr";
    out.text(row_x0 + 14.0f * u, y + 6.5f * u, total_lbl, ui4::style(ui::Font::kE, 14.0f * u, ui4::kInk));
    const std::string bal_lbl = "BALANCE: " + thousands(st.credits) + " Cr";
    out.text(row_x1 - 14.0f * u, y + 6.5f * u, bal_lbl,
             ui4::style(ui::Font::kB, 13.0f * u, st.credits >= plan.total_cost ? ui4::kInk : kRallyRed,
                        ui::Align::kRight));
    y += 36.0f * u;

    // 3 interactive action buttons (kHitRow 0 = Confirm, 1 = Toggle Aero, 2 = Cancel).
    auto draw_modal_btn = [&](int idx, const std::string& label, const std::string& right_lbl, bool enabled) {
      const bool sel = (st.kit_confirm_cursor == idx);
      const float bh = 32.0f * u;
      out.add_hit(row_x0, y, row_x1, y + bh, ui::kHitRow, idx);
      const uint32_t bg_col = !enabled ? ui::rgba(36, 38, 44, 200)
                                       : (sel ? ui4::kPink : ui4::kPillGrey);
      ui4::pill(out, row_x0, y, row_x1, y + bh, bg_col, ui4::PillKind::kHud01);
      ui::TextStyle bs = ui4::style(sel ? ui::Font::kE : ui::Font::kB, 14.5f * u, enabled ? kWhite : kMuted);
      out.text(row_x0 + 14.0f * u, y + 0.5f * (bh - bs.size), label, bs);
      if (!right_lbl.empty()) {
        out.text(row_x1 - 14.0f * u, y + 8.0f * u, right_lbl,
                 ui4::style(ui::Font::kE, 12.5f * u, sel ? kWhite : (enabled ? ui4::kYellow : kMuted),
                            ui::Align::kRight));
      }
      y += bh + 6.0f * u;
    };

    const std::string confirm_lbl = cap_exceeded ? "FIT RALLY KIT ANYWAY" : "FIT RALLY KIT";
    const std::string confirm_right =
        plan.already_complete ? "FITTED" : (plan.ok ? (thousands(plan.total_cost) + " Cr") : "UNAVAILABLE");
    draw_modal_btn(0, confirm_lbl, confirm_right, can_install);
    if (has_aero) {
      char aero_r[48];
      std::snprintf(aero_r, sizeof aero_r, "%s (+%s Cr)", st.kit_include_optional_aero ? "ON" : "OFF",
                    thousands(plan.optional_aero_cost).c_str());
      draw_modal_btn(1, "OPTIONAL RALLY AERO", aero_r, true);
    }
    draw_modal_btn(2, "CANCEL", "", true);
  }

  std::vector<ui4::Prompt> bar;
  bar.push_back({"A", can_install ? "CONFIRM" : text_of(hub_text::kSelect)});
  if (has_aero) bar.push_back({"X", "TOGGLE AERO"});
  bar.push_back({"B", "CANCEL"});
  ui4::button_bar(out, bar, w, h);
}

// Retail-styled Rally Rivals Stage / Tier / Loaner Picker overlay.
void draw_rally_rivals_picker_modal(ui::List& out, const RallyHubState& st, float w, float h) {
  const float u = std::max(0.25f, std::min(w / 1280.0f, h / 720.0f));
  out.fullscreen_backdrop(0.0f, 0.0f, w, h, ui::rgba(0, 0, 0, 188));

  const float pw = std::min(760.0f * u, w - 88.0f * u);
  const float ph = 420.0f * u;
  const float x0 = 0.5f * (w - pw);
  const float y0 = 0.5f * (h - ph) - 10.0f * u;
  const float x1 = x0 + pw;
  const float y1 = y0 + ph;

  const int n_stages = int(st.rivals_stages.size());
  const int s_idx = n_stages > 0 ? std::clamp(st.rivals_stage_idx, 0, n_stages - 1) : 0;
  const race::RallyStageInfo* stg = n_stages > 0 ? &st.rivals_stages[size_t(s_idx)] : nullptr;

  const int tier_idx = std::clamp(st.rivals_tier_idx, 0, 3);
  const race::RivalTarget* tgt = (tier_idx >= 1 && tier_idx <= 3) ? &st.rivals_tiers[size_t(tier_idx - 1)] : nullptr;

  static constexpr const char* kLoanerNames[10] = {
      "2005 Subaru Impreza WRX STi (Loaner)",  "2004 Mitsubishi Lancer Evo VIII (Loaner)",
      "1992 Ford Escort RS Cosworth (Loaner)", "1982 Lancia 037 Stradale (Loaner)",
      "1994 Toyota Celica GT-Four (Loaner)",   "1983 Audi Sport Quattro (Loaner)",
      "1984 Peugeot 205 Turbo 16 (Loaner)",    "1986 Lancia Delta S4 (Loaner)",
      "1998 Subaru Impreza 22B STi (Loaner)",  "2011 Ford F-150 SVT Raptor (Loaner)",
  };
  const int loaner_idx = std::clamp(st.rivals_loaner_idx, 0, 9);
  const int64_t loaner_id = race::rally_rivals_loaner_ids()[size_t(loaner_idx)];

  {
    ui4::TiltScope tilt(out, 0.5f * w, 0.5f * (y0 + y1), ui4::kTiltRad * 0.35f);
    ui4::panel(out, x0, y0, x1, y1, u, ui4::kCharcoalDark, kRallyGold, 0, true);
    ui4::title_tape(out, u, x0 + 18.0f * u, y0 - 20.0f * u, "RALLY RIVALS", ui4::kPink, 30.0f,
                    std::max(280.0f, pw / u - 36.0f));

    // Optional retail Rivals/Events/Rally badge in the top-right corner of the modal.
    std::array<float, 4> badge_uv{};
    if (ui_texture("RIVALS/EVENTS/RALLY", badge_uv) || ui_texture("Rivals/Events/Rally", badge_uv)) {
      out.image(x1 - 122.0f * u, y0 + 12.0f * u, x1 - 18.0f * u, y0 + 64.0f * u, badge_uv, kWhite);
    }

    float y = y0 + 26.0f * u;
    if (!st.rivals_event_name.empty()) {
      ui::TextStyle es = ui4::style(ui::Font::kE, 14.0f * u, kRallyGold);
      ui4::fit_text(hub_upper(st.rivals_event_name), es, pw - 160.0f * u, 10.0f * u);
      out.text(x0 + 20.0f * u, y, hub_upper(st.rivals_event_name), es);
      y += 26.0f * u;
    }

    // Split modal body: left = interactive rows (Stage, Rival Tier, Vehicle, Start);
    // right = Stage route map (TRACKS/<logo_texture>) + target time / PB / bounty summary.
    const float left_x0 = x0 + 16.0f * u;
    const float right_w = 236.0f * u;
    const float right_x0 = x1 - 16.0f * u - right_w;
    const float right_x1 = x1 - 16.0f * u;
    const float left_x1 = right_x0 - 16.0f * u;
    const float card_top = y;

    // Right preview panel: TRACKS/<logo_texture> + target & PB readout.
    ui4::panel(out, right_x0, card_top, right_x1, y1 - 18.0f * u, u, ui4::kBrushBlack, ui4::kPillGrey, 0, true);
    {
      std::string track_tex;
      if (stg) {
        if (!stg->logo_texture.empty()) track_tex = "TRACKS/" + hub_upper(stg->logo_texture);
        else if (stg->track_id > 0) track_tex = "TRACKS/TRK_S_" + std::to_string(stg->track_id);
      }
      const float img_y0 = card_top + 12.0f * u;
      const float img_h = 118.0f * u;
      std::array<float, 4> trk_uv{};
      if (!track_tex.empty() && ui_texture(track_tex, trk_uv)) {
        out.image(right_x0 + 12.0f * u, img_y0, right_x1 - 12.0f * u, img_y0 + img_h, trk_uv, kWhite);
      } else {
        out.rect(right_x0 + 12.0f * u, img_y0, right_x1 - 12.0f * u, img_y0 + img_h, ui::rgba(28, 30, 36, 220));
        out.text(0.5f * (right_x0 + right_x1), img_y0 + 50.0f * u, "STAGE ROUTE",
                 ui4::style(ui::Font::kB, 12.0f * u, kMuted, ui::Align::kCenter));
      }
      float ry = img_y0 + img_h + 12.0f * u;
      const std::string tlabel = tier_idx == 0 ? "PERSONAL BEST" : (tgt ? tgt->tier_label : "BRONZE");
      const double ttime = tier_idx == 0 ? st.rivals_pb_time_s : (tgt ? tgt->target_time_s : 0.0);
      const std::string rname = tier_idx == 0 ? "YOUR GHOST" : (tgt ? tgt->rival_name : "RALLY RIVAL");
      const int64_t bounty = (tier_idx == 0 || !tgt) ? 0 : tgt->bounty_cr;

      out.text(right_x0 + 12.0f * u, ry, "TARGET: " + tlabel, ui4::style(ui::Font::kB, 11.5f * u, kRallyGold));
      ry += 18.0f * u;
      out.text(right_x0 + 12.0f * u, ry, race::format_rivals_time(ttime),
               ui4::style(ui::Font::kE, 20.0f * u, kWhite));
      ry += 26.0f * u;
      ui::TextStyle rns = ui4::style(ui::Font::kB, 12.0f * u, kMuted);
      ui4::fit_text(rname, rns, right_w - 24.0f * u, 9.0f * u);
      out.text(right_x0 + 12.0f * u, ry, rname, rns);
      ry += 22.0f * u;
      out.text(right_x0 + 12.0f * u, ry,
               "BOUNTY: " + (bounty > 0 ? (thousands(bounty) + " Cr") : std::string("PB GHOST")),
               ui4::style(ui::Font::kE, 12.5f * u, bounty > 0 ? ui4::kYellow : kRallyCyan));
      ry += 22.0f * u;
      std::string pb_str = "PB: " + race::format_rivals_time(st.rivals_pb_time_s);
      if (st.rivals_pb_time_s > 0.0) pb_str += st.rivals_pb_clean ? " [CLEAN]" : " [DIRTY]";
      out.text(right_x0 + 12.0f * u, ry, pb_str,
               ui4::style(ui::Font::kB, 11.5f * u, st.rivals_pb_clean ? kRallyGreen : kMuted));
    }

    // Left 4 interactive rows: 0=Stage, 1=Tier, 2=Car (Own/Loaner), 3=Start.
    auto draw_picker_row = [&](int idx, const std::string& caption, const std::string& value, bool arrows,
                               bool primary_btn = false) {
      const bool sel = (st.rivals_cursor == idx);
      const float rh = primary_btn ? 42.0f * u : 60.0f * u;
      out.add_hit(left_x0, y, left_x1, y + rh, ui::kHitRow, idx);
      const uint32_t bg = sel ? ui4::kPink : (primary_btn ? ui4::kBrushBlack : ui4::kPillGrey);
      ui4::pill(out, left_x0, y, left_x1, y + rh, bg, ui4::PillKind::kHud01);
      if (primary_btn) {
        ui::TextStyle bs = ui4::style(ui::Font::kE, 17.0f * u, kWhite, ui::Align::kCenter);
        out.text(0.5f * (left_x0 + left_x1), y + 0.5f * (rh - bs.size), caption, bs);
      } else {
        out.text(left_x0 + 14.0f * u, y + 8.0f * u, caption,
                 ui4::style(ui::Font::kB, 11.0f * u, sel ? ui4::kYellow : kMuted));
        std::string shown = arrows ? ("<  " + value + "  >") : value;
        ui::TextStyle vs = ui4::style(sel ? ui::Font::kE : ui::Font::kB, 14.5f * u, kWhite);
        ui4::fit_text(shown, vs, (left_x1 - left_x0) - 28.0f * u, 9.5f * u);
        out.text(left_x0 + 14.0f * u, y + 29.0f * u, shown, vs);
      }
      y += rh + 10.0f * u;
    };

    const std::string stage_val = stg
                                      ? ("STAGE " + std::to_string(s_idx + 1) + "/" + std::to_string(n_stages) +
                                         "  •  " + stg->name)
                                      : "NO STAGE";
    draw_picker_row(0, "STAGE", stage_val, n_stages > 1);

    std::string tier_val;
    if (tier_idx == 0) {
      tier_val = "PERSONAL BEST (" + race::format_rivals_time(st.rivals_pb_time_s) + ")";
    } else if (tgt) {
      tier_val = tgt->tier_label + "  •  " + race::format_rivals_time(tgt->target_time_s) + "  (" +
                 thousands(tgt->bounty_cr) + " Cr)";
    } else {
      tier_val = "BRONZE";
    }
    draw_picker_row(1, "RIVAL TIER", tier_val, true);

    std::string car_val;
    if (st.rivals_use_loaner) {
      car_val = std::string(kLoanerNames[loaner_idx]) + " [#" + std::to_string(loaner_id) + "]";
    } else {
      car_val = "OWN CAR: " + resolve_rally_car_name(st.car_name) + " [" + st.car_class + " " +
                std::to_string(st.car_pi) + "]";
    }
    draw_picker_row(2, "VEHICLE (OWN / LOANER TWIN)", car_val, true);

    y += 4.0f * u;
    draw_picker_row(3, "START RALLY RIVALS", "", false, true);
  }

  ui4::button_bar(out, {{"A", "START"}, {"B", "CANCEL"}}, w, h);
}

// The engine's EXTRAS: a plain list over the dimmed hub, outside the
// original's layout.
void draw_hub_extras(ui::List& out, const RallyHubState& st, float w, float h) {
  const float u = std::max(0.25f, std::min(w / 1280.0f, h / 720.0f));
  out.fullscreen_backdrop(0, 0, w, h, ui::rgba(0, 0, 0, 170));
  const int n = int(st.items.size()) - st.tickets;
  const float list_h = 60.0f * u + float(std::max(1, n)) * 38.0f * u + 28.0f * u;
  const float x0 = 0.5f * w - 275.0f * u, x1 = 0.5f * w + 275.0f * u;
  float y = std::max(64.0f * u, 0.5f * (h - list_h) - 18.0f * u);
  ui4::brush(out, x0, y, x0 + 240.0f * u, y + 42.0f * u, ui4::kPink, true);
  out.text(x0 + 16.0f * u, y + 8.0f * u, text_of(hub_text::kExtras), ui4::style(ui::Font::kE, 24.0f * u, kWhite));
  y += 54.0f * u;
  for (int i = 0; i < n; ++i) {
    const RallyHubItem& it = st.items[size_t(st.tickets + i)];
    const bool sel = i == st.extras_selected;
    out.add_hit(x0, y, x1, y + 32.0f * u, ui::kHitRow, st.tickets + i);
    ui4::pill(out, x0, y, x1, y + 32.0f * u, sel ? ui4::kPink : ui4::kPillGrey, ui4::PillKind::kHud01);
    ui::TextStyle ts = ui4::style(ui::Font::kB, 15.0f * u, kWhite);
    ui4::fit_text(rally_hub_extra_label(it), ts, (x1 - x0) - 150.0f * u, 10.0f * u);
    out.text(x0 + 14.0f * u, y + 0.5f * (32.0f * u - ts.size), rally_hub_extra_label(it), ts);
    if (!it.status_badge.empty())
      out.text(x1 - 14.0f * u, y + 8.5f * u, it.status_badge,
               ui4::style(ui::Font::kB, 12.5f * u, sel ? kWhite : ui4::kYellow, ui::Align::kRight));
    y += 37.0f * u;
  }
  if (!st.notice.empty()) {
    ui::TextStyle ns = ui4::style(ui::Font::kB, 13.0f * u, ui4::kYellow);
    ui4::fit_text(st.notice, ns, x1 - x0, 9.0f * u);
    out.text(x0, y + 8.0f * u, st.notice, ns);
  }
  ui4::button_bar(out, {{"A", text_of(hub_text::kSelect)}, {"B", text_of(hub_text::kBack)}}, w, h);
}

}  // namespace

void RallyHubState::open_kit_confirm(const garage::RallyKitPlan& plan, bool include_aero,
                                     const std::string& target_event, int target_max_class) {
  kit_plan = plan;
  kit_include_optional_aero = include_aero;
  kit_target_event = target_event;
  kit_target_max_class = target_max_class;
  kit_confirm_open = true;
  extras_open = false;
  // Default cursor to 0 (Confirm) if installable, else 2 (Cancel).
  kit_confirm_cursor = (plan.ok && !plan.already_complete && credits >= plan.total_cost) ? 0 : 2;
}

void RallyHubState::close_kit_confirm() {
  kit_confirm_open = false;
  kit_confirm_cursor = 0;
}

void RallyHubState::move_kit_confirm_cursor(int delta) {
  const bool has_aero = kit_plan.optional_aero_count > 0;
  std::vector<int> rows = has_aero ? std::vector<int>{0, 1, 2} : std::vector<int>{0, 2};
  int pos = 0;
  for (int i = 0; i < int(rows.size()); ++i)
    if (rows[size_t(i)] == kit_confirm_cursor) pos = i;
  const int n = int(rows.size());
  pos = ((pos + delta) % n + n) % n;
  kit_confirm_cursor = rows[size_t(pos)];
}

RallyKitConfirmAction RallyHubState::kit_confirm_activate() const {
  if (!kit_confirm_open) return RallyKitConfirmAction::kNone;
  if (kit_confirm_cursor == 2) return RallyKitConfirmAction::kCancel;
  if (kit_confirm_cursor == 1 && kit_plan.optional_aero_count > 0) return RallyKitConfirmAction::kToggleAero;
  if (kit_confirm_cursor == 0) {
    if (!kit_plan.ok || kit_plan.already_complete || credits < kit_plan.total_cost)
      return RallyKitConfirmAction::kNone;
    return RallyKitConfirmAction::kConfirmInstall;
  }
  return RallyKitConfirmAction::kNone;
}

void populate_rally_kit_confirm(RallyHubState& st, const garage::Garage& g, const cars::PartsDb& db,
                                int64_t garage_id, int discount_pct, bool include_optional_aero,
                                const std::string& target_event, int target_max_class,
                                const cars::PhysicsSettings* phys, const garage::PiConfig* pi_cfg,
                                const std::vector<garage::ClassBand>* bands) {
  const auto plan = garage::plan_rally_kit(g, db, garage_id, discount_pct, include_optional_aero, phys, pi_cfg, bands);
  st.open_kit_confirm(plan, include_optional_aero, target_event, target_max_class);
}

std::string rally_hub_extra_label(const RallyHubItem& it) {
  switch (it.kind) {
    case RallyHubItem::kHeats: return text_of(hub_text::kReplayHeats);
    case RallyHubItem::kRivals: return text_of(hub_text::kRivals);
    case RallyHubItem::kFitRallyKit:
      if (it.eligible) return text_of(hub_text::kFitKit);
      return it.status_badge == "INELIGIBLE" ? std::string("RALLY KIT UNAVAILABLE") : text_of(hub_text::kKitFitted);
    case RallyHubItem::kSwitchCar: return text_of(hub_text::kSwitchCar);
    case RallyHubItem::kWorkshop: return text_of(hub_text::kWorkshop);
    case RallyHubItem::kAutoshow: return text_of(hub_text::kAutoshow);
    case RallyHubItem::kFreeRoam: return text_of(hub_text::kFreeRoam);
    case RallyHubItem::kReturnColorado: return text_of(hub_text::kReturn);
    case RallyHubItem::kChampionship: return it.title;
  }
  return it.title;
}

const std::vector<const char*>& rally_hub_nodes() {
  static const std::vector<const char*> k = {
      "TitleTape/Group/TitleTapeText", "ScrollingList", "StreetRaceTicket1", "StreetRaceTicket4", "StreetRaceTicket7",
      "VisibilityGroup/Ticket/bg", "TEXT_RACE_TIME", "TEXT_CASH_AVAILABLE", "TEXT_CREDITS", "TEXT_POINTS",
      "CarClass/ClassIcon", "TEXT_ELIGIBILITY", "NewSticker/TEXT_NEW", "CompleteSticker/TEXT_POS", "Restrictions",
      "TEXT_RESTRICTIONS_TITLE", "TEXT_RESTRICTIONS_VALUE", "TEXT_RESTRICTIONS_TRACK", "PlayerBar", "TopRow/SP/Wristband",
      "TEXT_CAR", "TEXT_CR", "ButtonBar"};
  return k;
}

std::vector<StringRef> rally_hub_text_refs() {
  return {hub_text::kTitle,      hub_text::kWinnerTakes, hub_text::kNew,       hub_text::kTrackLayout,
          hub_text::kEntryRestrictions, hub_text::kNoRestrictions, hub_text::kCurrentCarEligible, hub_text::kEnterEvent,
          hub_text::kBack};
}

bool build_rally_hub_screen(ui::List& out, const DriveHud* hud, const RallyHubState& st, float w, float h) {
  if (!st.active) return false;
  SceneScreen sc(kRallyHubScene);
  if (!sc.ok()) return false;
  sc.bindings().fit_text = false;
  sc.hide(sc.node("ButtonBar"));
  sc.text(sc.node("TitleTape/Group/TitleTapeText"), text_of(hub_text::kTitle));
  const int sel = std::clamp(st.selected, 0, std::max(0, st.tickets - 1));
  int focus_slot = -1;
  struct TicketHit {
    int slot = -1;
    int idx = -1;
    bool focused = false;
  };
  std::vector<TicketHit> ticket_hits;
  for (int k = 1; k <= kTicketSlots; ++k) {
    const int slot = sc.node("StreetRaceTicket" + std::to_string(k));
    const int idx = sel + (k - kFocusSlot);
    if (slot < 0) continue;
    if (idx < 0 || idx >= st.tickets) {
      sc.hide(slot);
      continue;
    }
    bind_rally_ticket(sc, slot, st.items[size_t(idx)]);
    const bool is_focus = (k == kFocusSlot);
    if (is_focus) focus_slot = slot;
    ticket_hits.push_back({slot, idx, is_focus});
  }
  if (st.track_layout && focus_slot >= 0) bind_track_layout(sc, focus_slot, st.items[size_t(sel)]);
  if (hud) {
    // The player bar shows the rally wristband / RallyFinalEvent via its RALLY slide
    // (Next_Level / Points: the rally XP to the next one).
    DriveHud bar = *hud;
    bar.band_name = st.wristband_name;
    bar.band_next = st.band_next;
    bar.band_points = st.rally_xp;
    bar.band_hi = st.next_level_xp;
    bar.band_collect_ready = false;
    bar.credits = st.credits;
    bind_player_bar(sc, bar, st.band_texture, /*rally_mode=*/true, /*rally_champion=*/st.rally_level >= 1);
  } else {
    sc.hide(sc.node("PlayerBar"));
  }
  const SceneFrame f = SceneScreen::frame(w, h);
  sc.draw(out, f);

  // Add clickable mouse hit zones for visible Rally Hub tickets (non-focused first,
  // focused center ticket last so center wins any overlapping edge hit).
  if (!st.kit_confirm_open && !st.rivals_picker_open && !st.extras_open && !st.help_hidden) {
    const SceneDraw& sd = sc.scene();
    auto emit_ticket_hit = [&](const TicketHit& th) {
      int box = sc.node("VisibilityGroup/Ticket/bg", th.slot);
      if (box < 0) box = sc.node("VisibilityGroup/Ticket", th.slot);
      if (box < 0) box = th.slot;
      const auto r = sd.rect(box);
      if ((r[2] - r[0]) > 4.0f && (r[3] - r[1]) > 4.0f) {
        out.add_hit(f.x(r[0]), f.y(r[1]), f.x(r[2]), f.y(r[3]), ui::kHitRow, th.idx);
      }
    };
    for (const auto& th : ticket_hits)
      if (!th.focused) emit_ticket_hit(th);
    for (const auto& th : ticket_hits)
      if (th.focused) emit_ticket_hit(th);
  }

  if (st.kit_confirm_open) {
    draw_rally_kit_confirm_modal(out, st, w, h);
    return true;
  }
  if (st.rivals_picker_open) {
    draw_rally_rivals_picker_modal(out, st, w, h);
    return true;
  }
  if (st.extras_open) {
    draw_hub_extras(out, st, w, h);
    return true;
  }
  if (!st.help_hidden) {
    const RallyHubItem* focused_it = (sel >= 0 && sel < st.tickets) ? &st.items[size_t(sel)] : nullptr;
    std::string a_lbl = text_of(hub_text::kEnterEvent);
    if (focused_it) {
      if (!focused_it->unlocked) a_lbl = "LOCKED";
      else if (!focused_it->eligible && !st.kit_status.is_rally_upgraded && st.kit_status.can_convert)
        a_lbl = text_of(hub_text::kFitKit);
      else if (!focused_it->eligible) a_lbl = "SWITCH CAR";
    }
    // Retail-parity Hub actions (button_bar indices 0..6):
    // 0=A (Enter / Fit Rally Kit), 1=X (Rivals), 2=Y (Switch Car / Garage),
    // 3=LB (Track Layout), 4=RB (Workshop), 5=BACK (Extras/Autoshow), 6=B (Back).
    ui4::button_bar(out,
                    {{"A", a_lbl},
                     {"X", "RIVALS"},
                     {"Y", "SWITCH CAR"},
                     {"LB", text_of(hub_text::kTrackLayout)},
                     {"RB", "WORKSHOP"},
                     {"BACK", text_of(hub_text::kExtras)},
                     {"B", text_of(hub_text::kBack)}},
                    w, h);
    if (!st.notice.empty()) {
      const float u = h / 720.0f;
      ui::TextStyle ns = ui4::style(ui::Font::kB, 13.0f * u, ui4::kYellow, ui::Align::kCenter);
      ui4::fit_text(st.notice, ns, w - 140.0f * u, 9.5f * u);
      out.text(0.5f * w, h - 92.0f * u, st.notice, ns);
    }
  }
  return true;
}

// rally.str's STAGE RESULTS and the common CONTINUE.
constexpr StringRef kStageResultsTitle{"rally", "IDS_ResultsStageTitle", 0, "STAGE RESULTS"};
constexpr StringRef kContinue{"", "", 0, "CONTINUE", true};
// rally.str's results titles and headings (h_post_race_rally_finished).
constexpr StringRef kRallyResultsTitle{"rally", "IDS_ResultsRallyTitle", 0, "RALLY RESULTS"};
constexpr StringRef kRallyStandingsTitle{"rally", "IDS_ResultsRallyStandingsTitle", 0, "RALLY STANDINGS"};
constexpr StringRef kTotalTimeHeading{"rally", "IDS_ResultsHeading_TotalTime", 0, "TOTAL TIME"};

std::vector<StringRef> rally_results_text_refs() {
  return {kStageResultsTitle, kRallyResultsTitle, kRallyStandingsTitle, kTotalTimeHeading};
}

void build_rally_service_area_screen(ui::List& out, const RallyServiceAreaState& st, float w, float h) {
  if (!st.active) return;
  if (!st.show_table) {
    if (ui4::suppress_retail_fallback("H_POST_RACE_FINISHED")) return;
    ui4::record_retail_fallback_draw("H_POST_RACE_FINISHED");
  }
  const float u = std::max(0.25f, std::min(w / 1280.0f, h / 720.0f));
  const bool portrait = (w < h);
  const SceneFrame f{0.5f * w - 640.0f * u, 0.5f * h - 360.0f * u, u};
  ui4::subtle_vignette(out, w, h, 0.34f);

  // Between stages the race flow shows the stage's result and goes on to
  // the next (game_rally_race_flow: no service menu; every car is repaired
  // before each stage). interim (SPEC_QUESTIONS Q147): the layout is the
  // engine's; the game's single-player flow shows its finish-position screen.
  {
    char eyebrow[128];
    std::snprintf(eyebrow, sizeof eyebrow, "%s  •  STAGE %d OF %d COMPLETE", st.championship_name.c_str(),
                  st.completed_stage, st.total_stages);
    ui4::title_banner(out, u, f.x(84.0f), f.y(46.0f), text_of(kStageResultsTitle), eyebrow, true, 520.0f);

    // Top-right next-stage off-white distressed strip (tightened for safe tilt margin).
    ui4::TiltScope nt(out, f.x(996.0f), f.y(70.0f), ui4::kTiltRad * 0.5f);
    ui4::offwhite_strip(out, f.x(816.0f), f.y(52.0f), f.x(1176.0f), f.y(86.0f), u, true);
    ui::TextStyle ns = ui4::style(ui::Font::kE, 14.0f * u, ui4::kInk, ui::Align::kRight);
    ui4::fit_text("NEXT: " + st.next_stage_name, ns, 340.0f * u, 9.5f * u);
    out.text(f.x(1164.0f), f.y(62.0f), "NEXT: " + st.next_stage_name, ns);
  }

  ui4::TiltScope screen_tilt(out, f.x(640.0f), f.y(380.0f), ui4::kTiltRad);

  // Left side (or top in portrait): Stage summary pills.
  const float lx0 = portrait ? (48.0f * u) : f.x(84.0f);
  const float lw = portrait ? std::max(280.0f * u, w - 96.0f * u) : (440.0f * u);
  const float ly0 = portrait ? (146.0f * u) : f.y(160.0f);
  ui4::panel(out, lx0, ly0, lx0 + lw, ly0 + 124.0f * u, u, ui4::kCharcoalDark, kRallyGold, 0, true);
  {
    ui::TextStyle lb = ui4::style(ui::Font::kB, 11.5f * u, ui4::kDim);
    ui::TextStyle vl = ui4::style(ui::Font::kE, 19.0f * u, ui4::kWhite);

    out.text(lx0 + 16.0f * u, ly0 + 12.0f * u, "STAGE TIME", lb);
    out.text(lx0 + 16.0f * u, ly0 + 29.0f * u, rally_time_str(st.last_stage_time), vl);

    out.text(lx0 + lw * 0.54f, ly0 + 12.0f * u, "STAGE PLACE", lb);
    const int field = st.field_size > 0 ? st.field_size : (!st.standings.empty() ? int(st.standings.size()) : 50);
    char sp[32];
    std::snprintf(sp, sizeof sp, "%d%s / %d", st.stage_place, place_suffix(st.stage_place), field);
    vl.color = kRallyGold;
    out.text(lx0 + lw * 0.54f, ly0 + 29.0f * u, sp, vl);

    out.text(lx0 + 16.0f * u, ly0 + 66.0f * u, text_of(kTotalTimeHeading), lb);
    vl.color = ui4::kWhite;
    out.text(lx0 + 16.0f * u, ly0 + 83.0f * u, rally_time_str(st.total_time), vl);

    out.text(lx0 + lw * 0.54f, ly0 + 66.0f * u, "OVERALL", lb);
    char op[48];
    std::snprintf(op, sizeof op, "%d%s (%s)", st.overall_place, place_suffix(st.overall_place),
                  rally_gap_str(st.gap_to_leader).c_str());
    vl.color = st.overall_place <= 3 ? kRallyGreen : kRallyCyan;
    vl.size = 17.0f * u;
    ui4::fit_text(op, vl, lw * 0.44f, 10.0f * u);
    out.text(lx0 + lw * 0.54f, ly0 + 84.0f * u, op, vl);
  }

  // Stage Route Preview card (TRACKS/<logo_texture>) + Rally Event badge (RALLYS/<event_logo>).
  if (!portrait) {
    const float py0 = ly0 + 138.0f * u;
    const float ph = 248.0f * u;
    ui4::panel(out, lx0, py0, lx0 + lw, py0 + ph, u, ui4::kCharcoalDark, ui4::kPillGrey, 0, true);
    const std::string& route_logo = !st.next_stage_logo.empty() ? st.next_stage_logo : st.completed_stage_logo;
    const std::string route_caption = !st.next_stage_name.empty()
                                          ? ("NEXT STAGE ROUTE  •  " + st.next_stage_name)
                                          : ("STAGE ROUTE  •  " + st.completed_stage_name);
    ui::TextStyle rcs = ui4::style(ui::Font::kB, 11.5f * u, kRallyGold);
    ui4::fit_text(route_caption, rcs, lw - 32.0f * u, 9.0f * u);
    out.text(lx0 + 16.0f * u, py0 + 12.0f * u, route_caption, rcs);

    std::array<float, 4> trk_uv{};
    if (!route_logo.empty() && ui_texture("TRACKS/" + hub_upper(route_logo), trk_uv)) {
      out.image(lx0 + 16.0f * u, py0 + 34.0f * u, lx0 + lw - 16.0f * u, py0 + ph - 14.0f * u, trk_uv, kWhite);
    }
    std::array<float, 4> rly_uv{};
    if (!st.event_logo.empty() && ui_texture("RALLYS/" + hub_upper(st.event_logo), rly_uv)) {
      const float bsz = 56.0f * u;
      out.image(lx0 + lw - bsz - 14.0f * u, py0 + ph - bsz - 12.0f * u, lx0 + lw - 14.0f * u, py0 + ph - 12.0f * u,
                rly_uv, kWhite);
    }
  }

  // Right side (or stacked below in portrait): H_POST_RACE_RESULTS style floating tilted PILL03 standings table!
  // Tightened rx1 = f.x(1176) keeps -3.0 deg tilted header & rows cleanly inside the viewport.
  const float rx0 = portrait ? lx0 : (lx0 + lw + 24.0f * u);
  const float rx1 = portrait ? (lx0 + lw) : f.x(1176.0f);
  const float table_y0 = portrait ? (ly0 + 140.0f * u) : ly0;
  ui4::offwhite_strip(out, rx0, table_y0, rx1, table_y0 + 28.0f * u, u, false);
  ui::TextStyle ch = ui4::style(ui::Font::kD, 12.0f * u, ui4::kInk);
  out.text(rx0 + 14.0f * u, table_y0 + 8.0f * u, "POS", ch);
  out.text(rx0 + 58.0f * u, table_y0 + 8.0f * u, "DRIVER", ch);
  ch.align = ui::Align::kRight;
  out.text(rx1 - 210.0f * u, table_y0 + 8.0f * u, "STAGE", ch);
  out.text(rx1 - 104.0f * u, table_y0 + 8.0f * u, "TOTAL", ch);
  out.text(rx1 - 14.0f * u, table_y0 + 8.0f * u, "GAP", ch);

  const size_t max_rows = portrait ? 8u : 11u;
  std::vector<const race::RallyStandingRow*> rows;
  bool player_in_top = false;
  for (size_t i = 0; i < st.standings.size() && rows.size() < max_rows; ++i) {
    rows.push_back(&st.standings[i]);
    if (st.standings[i].is_player) player_in_top = true;
  }
  if (!player_in_top) {
    for (const auto& r : st.standings) {
      if (r.is_player) {
        if (rows.size() >= max_rows) rows.back() = &r;
        else rows.push_back(&r);
        break;
      }
    }
  }
  const float name_max_w = std::max(80.0f * u, (rx1 - 295.0f * u) - (rx0 + 58.0f * u));
  for (size_t i = 0; i < rows.size(); ++i) {
    const auto& r = *rows[i];
    const float y = table_y0 + 34.0f * u + float(i) * 34.0f * u;
    if (r.is_player) {
      ui4::brush(out, rx0 - 4.0f * u, y, rx1, y + 30.0f * u, ui4::kPink, false);
    } else {
      ui4::pill(out, rx0, y, rx1, y + 30.0f * u, (i % 2 == 1) ? ui4::kRowAlt : ui4::kPillGrey, ui4::PillKind::kHud01);
    }
    ui::TextStyle rs = ui4::style(r.is_player ? ui::Font::kE : ui::Font::kB, 13.0f * u, ui4::kWhite);
    out.text(rx0 + 16.0f * u, y + 8.0f * u, std::to_string(r.overall_place), rs);
    ui::TextStyle ns = rs;
    ui4::fit_text(r.name, ns, name_max_w, 8.5f * u);
    out.text(rx0 + 58.0f * u, y + 0.5f * (30.0f * u - ns.size), r.name, ns);
    ui::TextStyle ts = ui4::style(ui::Font::kB, 13.0f * u, r.is_player ? ui4::kYellow : ui4::kWhite, ui::Align::kRight);
    out.text(rx1 - 210.0f * u, y + 8.0f * u, rally_time_str(r.last_stage_time), ts);
    out.text(rx1 - 104.0f * u, y + 8.0f * u, rally_time_str(r.total_time), ts);
    ts.color = r.overall_place == 1 ? ui4::kGreen : (r.is_player ? ui4::kWhite : ui4::kDim);
    out.text(rx1 - 14.0f * u, y + 8.0f * u, rally_gap_str(r.gap_to_leader), ts);
  }

  out.unturn();
  if (st.show_table) {
    ui4::button_bar(out, {{"A", text_of(kContinue)}, {"Y", "RESTART"}, {"B", text_of(hub_text::kBack)}}, w, h);
  } else {
    ui4::button_bar(out, {{"A", text_of(kContinue)}, {"Y", "RESTART"}}, w, h);
  }
}

void build_rally_championship_results_screen(ui::List& out, const RallyChampResultsState& st, float w, float h) {
  if (!st.active) return;
  if (!st.show_table) {
    if (ui4::suppress_retail_fallback("H_POST_RACE_RALLY_POINTS")) return;
    ui4::record_retail_fallback_draw("H_POST_RACE_RALLY_POINTS");
  }
  const float u = std::max(0.25f, std::min(w / 1280.0f, h / 720.0f));
  const bool portrait = (w < h);
  const SceneFrame f{0.5f * w - 640.0f * u, 0.5f * h - 360.0f * u, u};
  ui4::subtle_vignette(out, w, h, 0.34f);

  // Authentic +3.0 deg tilted H_POST_RACE_RESULTS + H_POST_RACE_CREDITS_BREAKDOWN layout.
  ui4::title_banner(out, u, f.x(84.0f), f.y(46.0f), text_of(kRallyResultsTitle), st.title, true, 580.0f);
  if (!st.event_logo.empty()) {
    std::array<float, 4> logo_uv{};
    if (ui_texture("RALLYS/" + hub_upper(st.event_logo), logo_uv)) {
      out.image(f.x(1084.0f), f.y(40.0f), f.x(1176.0f), f.y(132.0f), logo_uv, kWhite);
    }
  }

  ui4::TiltScope tilt(out, f.x(640.0f), f.y(380.0f), ui4::kTiltRad);

  const float lx0 = portrait ? (48.0f * u) : f.x(84.0f);
  const float lw = portrait ? std::max(280.0f * u, w - 96.0f * u) : (456.0f * u);
  const float ly0 = portrait ? (146.0f * u) : f.y(162.0f);

  // Final Place + Time brush strip.
  char pbuf[48];
  std::snprintf(pbuf, sizeof pbuf, "%d%s PLACE  OF %d", st.final_place, place_suffix(st.final_place), st.field_size);
  ui4::brush(out, lx0 - 10.0f * u, ly0, lx0 + lw, ly0 + 62.0f * u, st.final_place == 1 ? ui4::kPink : ui4::kBrushBlack,
             true);
  ui::TextStyle pbs = ui4::style(ui::Font::kE, 32.0f * u, kWhite);
  ui4::fit_text(pbuf, pbs, lw - 28.0f * u, 16.0f * u);
  out.text(lx0 + 16.0f * u, ly0 + 0.5f * (62.0f * u - pbs.size), pbuf, pbs);

  ui4::pill(out, lx0, ly0 + 70.0f * u, lx0 + lw, ly0 + 102.0f * u, ui4::kPillGrey, ui4::PillKind::kHud01);
  out.text(lx0 + 14.0f * u, ly0 + 78.0f * u, text_of(kTotalTimeHeading) + "  " + rally_time_str(st.total_time),
           ui4::style(ui::Font::kB, 15.0f * u, kWhite));
  out.text(lx0 + lw - 14.0f * u, ly0 + 78.0f * u, rally_gap_str(st.gap_to_leader),
           ui4::style(ui::Font::kE, 14.0f * u, kRallyCyan, ui::Align::kRight));

  // Rally XP & Wristband strip (sharp flat progress bar).
  const float xpy = ly0 + 118.0f * u;
  ui4::panel(out, lx0, xpy, lx0 + lw, xpy + 88.0f * u, u, ui4::kCharcoalDark, kRallyGold, 0, true);
  {
    const std::string xbuf = "RALLY XP  +" + ui4::thousands_str(st.rally_xp_earned) + " XP  (" +
                             ui4::thousands_str(st.new_rally_xp) + " TOTAL)";
    ui::TextStyle xts = ui4::style(ui::Font::kE, 14.0f * u, ui4::kYellow);
    ui4::fit_text(xbuf, xts, lw - 28.0f * u, 9.5f * u);
    out.text(lx0 + 14.0f * u, xpy + 12.0f * u, xbuf, xts);
    out.text(lx0 + 14.0f * u, xpy + 36.0f * u,
             st.wristband_up ? ("PROMOTION: " + st.wristband_name) : st.wristband_name,
             ui4::style(ui::Font::kB, 13.0f * u, st.wristband_up ? kRallyGreen : kMuted));
    const float bx0 = lx0 + 14.0f * u, bx1 = lx0 + lw - 14.0f * u;
    out.rect(bx0, xpy + 62.0f * u, bx1, xpy + 72.0f * u, ui::rgba(46, 54, 66, 220));
    const float span = float(std::max(1, st.next_level_xp - st.band_lo));
    const float frac = st.next_level_xp > st.band_lo
                           ? std::clamp(float(st.new_rally_xp - st.band_lo) / span, 0.0f, 1.0f)
                           : 1.0f;
    out.rect(bx0, xpy + 62.0f * u, bx0 + (bx1 - bx0) * frac, xpy + 72.0f * u, kRallyGold);
  }

  // Credits Breakdown (H_POST_RACE_CREDITS_BREAKDOWN brush strips).
  const float cry = xpy + 104.0f * u;
  auto cr_row = [&](float y, const std::string& lbl, const std::string& val, bool total) {
    ui4::brush(out, lx0, y, lx0 + lw * 0.64f, y + (total ? 36.0f : 28.0f) * u, ui4::kBrushBlack, total);
    out.text(lx0 + 14.0f * u, y + (total ? 8.0f : 6.0f) * u, lbl,
             ui4::style(total ? ui::Font::kE : ui::Font::kB, (total ? 17.0f : 13.0f) * u, kWhite));
    ui4::brush(out, lx0 + lw * 0.66f, y, lx0 + lw, y + (total ? 36.0f : 28.0f) * u, ui4::kPink, total);
    out.text(lx0 + lw - 14.0f * u, y + (total ? 8.0f : 6.0f) * u, val,
             ui4::style(ui::Font::kE, (total ? 18.0f : 14.0f) * u, kWhite, ui::Align::kRight, true));
  };
  cr_row(cry, "CHAMPIONSHIP PRIZE", ui4::thousands_str(st.base_credits) + " Cr", false);
  cr_row(cry + 34.0f * u, "DIFFICULTY & ASSISTS BONUS", "+" + ui4::thousands_str(st.bonus_credits) + " Cr", false);
  cr_row(cry + 72.0f * u, "TOTAL EARNED", "+" + ui4::thousands_str(st.total_credits) + " Cr", true);
  if (!st.unlocked_text.empty()) {
    ui4::offwhite_strip(out, lx0, cry + 118.0f * u, lx0 + lw, cry + 146.0f * u, u, true);
    out.text(lx0 + 14.0f * u, cry + 125.0f * u, "UNLOCKED: " + st.unlocked_text,
             ui4::style(ui::Font::kD, 12.5f * u, ui4::kInk));
  }

  // Right (or stacked below in portrait): H_POST_RACE_RESULTS tilted standings table.
  // Tightened rx1 = f.x(1176) keeps -3.0 deg tilted header & rows cleanly inside the viewport.
  const float rx0 = portrait ? lx0 : (lx0 + lw + 24.0f * u);
  const float rx1 = portrait ? (lx0 + lw) : f.x(1176.0f);
  const float table_y0 = portrait ? (cry + 166.0f * u) : ly0;
  ui4::brush(out, rx0 - 4.0f * u, table_y0 - 34.0f * u, rx0 + 270.0f * u, table_y0 - 6.0f * u, ui4::kBrushBlack, false);
  out.text(rx0 + 8.0f * u, table_y0 - 29.0f * u, text_of(kRallyStandingsTitle), ui4::style(ui::Font::kE, 16.0f * u, kWhite));
  ui4::offwhite_strip(out, rx0, table_y0, rx1, table_y0 + 28.0f * u, u, false);
  {
    ui::TextStyle ch = ui4::style(ui::Font::kD, 12.5f * u, ui4::kInk);
    out.text(rx0 + 14.0f * u, table_y0 + 7.0f * u, "POS", ch);
    out.text(rx0 + 58.0f * u, table_y0 + 7.0f * u, "DRIVER", ch);
    ch.align = ui::Align::kRight;
    out.text(rx1 - 96.0f * u, table_y0 + 7.0f * u, "TOTAL", ch);
    out.text(rx1 - 14.0f * u, table_y0 + 7.0f * u, "GAP", ch);
  }
  const size_t max_rows = portrait ? 6u : 11u;
  std::vector<const race::RallyStandingRow*> rows;
  bool in_top = false;
  for (size_t i = 0; i < st.standings.size() && rows.size() < max_rows; ++i) {
    rows.push_back(&st.standings[i]);
    if (st.standings[i].is_player) in_top = true;
  }
  if (!in_top) {
    for (const auto& r : st.standings)
      if (r.is_player) {
        if (rows.size() >= max_rows) rows.back() = &r;
        else rows.push_back(&r);
        break;
      }
  }
  const float name_max_w = std::max(80.0f * u, (rx1 - 186.0f * u) - (rx0 + 58.0f * u));
  for (size_t i = 0; i < rows.size(); ++i) {
    const auto& r = *rows[i];
    const float y = table_y0 + 34.0f * u + float(i) * 34.0f * u;
    if (r.is_player) {
      ui4::brush(out, rx0 - 4.0f * u, y, rx1, y + 30.0f * u, ui4::kPink, false);
    } else {
      ui4::pill(out, rx0, y, rx1, y + 30.0f * u, (i % 2 == 1) ? ui4::kRowAlt : ui4::kPillGrey, ui4::PillKind::kHud01);
    }
    ui::TextStyle rs = ui4::style(r.is_player ? ui::Font::kE : ui::Font::kB, 13.0f * u, kWhite);
    out.text(rx0 + 16.0f * u, y + 8.0f * u, std::to_string(r.overall_place), rs);
    ui::TextStyle ns = rs;
    ui4::fit_text(r.name, ns, name_max_w, 8.5f * u);
    out.text(rx0 + 58.0f * u, y + 0.5f * (30.0f * u - ns.size), r.name, ns);
    ui::TextStyle ts = ui4::style(ui::Font::kB, 13.0f * u, r.is_player ? ui4::kYellow : kWhite, ui::Align::kRight);
    out.text(rx1 - 96.0f * u, y + 8.0f * u, rally_time_str(r.total_time), ts);
    ts.color = r.overall_place == 1 ? kRallyGreen : (r.is_player ? kWhite : kMuted);
    out.text(rx1 - 14.0f * u, y + 8.0f * u, rally_gap_str(r.gap_to_leader), ts);
  }

  // Dedicated celebratory Rally Champion ceremony banner when the player claims the Rally Crown.
  if (st.champion_unlocked) {
    const float cy0 = f.y(568.0f);
    const float cy1 = f.y(622.0f);
    ui4::brush(out, lx0 - 8.0f * u, cy0, rx1, cy1, ui4::kPink, true);
    out.rect(lx0 - 8.0f * u, cy0, rx1, cy0 + 4.0f * u, kRallyGold);
    out.rect(lx0 - 8.0f * u, cy1 - 4.0f * u, rx1, cy1, kRallyGold);
    out.text(f.x(640.0f), cy0 + 9.0f * u, "HORIZON RALLY CHAMPION!",
             ui4::style(ui::Font::kE, 22.0f * u, ui4::kYellow, ui::Align::kCenter, true));
    out.text(f.x(640.0f), cy0 + 34.0f * u, st.wristband_name,
             ui4::style(ui::Font::kB, 12.5f * u, kWhite, ui::Align::kCenter));
  }

  out.unturn();
  ui4::button_bar(out, {{"A", text_of(kContinue)}}, w, h);
}

RallyHubState make_rally_hub_state(const race::RallyCatalog& catalog, const drive::DriveSave& save,
                                   const garage::Garage* g, const cars::PartsDb* db,
                                   const std::vector<garage::ClassBand>& bands, const std::string& car_media,
                                   int car_class_id, int car_pi, int discount_pct, int selected,
                                   const std::string& notice, const std::filesystem::path& ghosts_dir,
                                   const cars::PhysicsSettings* phys, const garage::PiConfig* pi_cfg,
                                   bool any_car_bypass) {
  RallyHubState st;
  st.active = true;
  st.rally_level = save.rally_level;
  st.rally_xp = save.rally_xp;
  st.next_level_xp = catalog.next_wristband_xp(save.rally_level);
  st.wristband_name = catalog.wristband_name(save.rally_level);
  st.num_rallies = save.num_rallies;
  st.num_stages = save.num_rally_stages;
  st.num_victories = save.num_rally_victories;
  st.rally_winnings = save.rally_winnings;
  st.credits = save.credits;
  st.car_name = car_name(car_media);
  st.car_class = (!bands.empty() && car_class_id >= 0 && size_t(car_class_id) < bands.size())
                     ? bands[size_t(car_class_id)].name
                     : race::rally_class_name(car_class_id);
  st.car_pi = car_pi;
  st.notice = notice;

  if (g && db && db->is_open()) {
    if (const garage::Car* sc = g->selected_car()) {
      st.kit_status = garage::inspect_rally_kit(*sc, *db);
      const auto plan = garage::plan_rally_kit(*g, *db, sc->id, discount_pct, true, phys, pi_cfg,
                                               !bands.empty() ? &bands : nullptr);
      st.rally_kit_cost = plan.ok ? plan.total_cost : 0;
      st.kit_plan = plan;
    }
  }

  const bool heats_done = race::is_rally_heats_completed(save);
  auto best_place_of = [&](int64_t eid) -> int {
    for (const auto& [id, place] : save.event_results)
      if (id == eid) return place;
    return 0;
  };

  // The rally wristband in the player bar.
  for (const auto& wb : catalog.wristbands) {
    if (wb.level == save.rally_level && !wb.thumbnail.empty()) st.band_texture = "WRISTBANDS/" + hub_upper(wb.thumbnail);
    if (wb.level == save.rally_level + 1) st.band_next = wb.name;
  }

  // 1. The tickets: ALL championships in hub order (locked ones dimmed with lock indicator, never hidden).
  const int first_place_pts = catalog.points_for_place(1);
  for (const auto& ch : catalog.championships) {
    const bool unlocked = catalog.is_championship_unlocked(ch.event_id, save.rally_xp, heats_done, save.event_unlocks,
                                                           save.event_results);
    RallyHubItem it;
    it.kind = RallyHubItem::kChampionship;
    it.event_id = ch.event_id;
    it.title = ch.name;
    it.class_badge = race::rally_class_name(ch.target_class);
    it.target_class = ch.target_class;
    it.cash_prize = ch.cash_prize;
    it.points_reward = first_place_pts;
    it.unlock_points_req = ch.unlock_points_req;
    it.stages = int(ch.stages.size());
    for (const auto& s : ch.stages) it.stage_names.push_back(s.name);
    it.ticket = ch.event_ticket;
    it.event_logo = ch.event_logo;
    it.ui_colors = ch.ui_colors;
    it.has_ui_colors = ch.has_ui_colors;
    if (auto bt = save.rally_best_times.find(ch.event_id); bt != save.rally_best_times.end() && bt->second > 0.0) {
      it.best_time_s = bt->second;
    } else if (!ghosts_dir.empty() && !ch.stages.empty()) {
      double sum_s = 0.0;
      bool all_found = true;
      for (const auto& s : ch.stages) {
        race::GhostRun g;
        if (race::load_personal_best_ghost(ghosts_dir, "stage:" + std::to_string(s.route_id), g) &&
            g.total_time > 0.0) {
          sum_s += g.total_time;
        } else {
          all_found = false;
          break;
        }
      }
      if (all_found && sum_s > 0.0) it.best_time_s = sum_s;
    }
    // Retail RestrictionDescription fallback explicitly includes the Rally Upgrade requirement.
    it.restriction = !ch.restriction.empty()
                         ? ch.restriction
                         : ("RALLY UPGRADED  •  CLASS " + it.class_badge + " OR BELOW");
    it.unlocked = unlocked;
    it.best_place = best_place_of(ch.event_id);
    if (!unlocked) {
      it.eligible = false;
      it.status_badge = "LOCKED";
      if (ch.unlock_points_req > 0 && save.rally_xp < ch.unlock_points_req) {
        it.lock_reason = "NEED " + std::to_string(ch.unlock_points_req - save.rally_xp) + " MORE RALLY PTS";
      } else if (!heats_done) {
        it.lock_reason = "COMPLETE HORIZON RALLY HEATS TO UNLOCK";
      } else {
        std::string prev_name;
        for (const auto& prev : catalog.championships) {
          if (prev.unlocks_event_id == ch.event_id) {
            prev_name = prev.name;
            break;
          }
        }
        it.lock_reason = !prev_name.empty() ? ("COMPLETE " + hub_upper(prev_name) + " TO UNLOCK")
                                            : "COMPLETE PREVIOUS CHAMPIONSHIP TO UNLOCK";
      }
    } else {
      const bool class_ok = any_car_bypass || (car_class_id <= ch.target_class);
      const bool rally_ok = any_car_bypass || st.kit_status.is_rally_upgraded;
      it.eligible = class_ok && rally_ok;
      if (!rally_ok) {
        it.status_badge = st.kit_status.can_convert ? "NEEDS RALLY KIT" : "NOT CONVERTIBLE";
        it.lock_reason = st.kit_status.can_convert ? "FIT RALLY KIT (TIRES/SUSP/GEARBOX)"
                                                   : "SWITCH TO A RALLY-ELIGIBLE CAR";
      } else if (!class_ok) {
        it.status_badge = "CLASS > " + it.class_badge;
        it.lock_reason = "CAR EXCEEDS CLASS " + it.class_badge + " LIMIT";
      } else if (it.best_place > 0) {
        it.status_badge = std::to_string(it.best_place) + place_suffix(it.best_place);
      }
    }
    st.items.push_back(std::move(it));
  }
  st.tickets = int(st.items.size());

  // 2. Hub EXTRAS & Direct Services (Rivals, Rally Conversion, Garage, Workshop, Autoshow, Heats, Free Roam, Return).
  {
    RallyHubItem it;
    it.kind = RallyHubItem::kRivals;
    it.title = "RALLY RIVALS (TIME TRIAL)";
    it.class_badge = "RIVAL";
    if (!catalog.championships.empty() && !catalog.championships.front().stages.empty()) {
      it.route_id = catalog.championships.front().stages.front().route_id;
    }
    st.items.push_back(std::move(it));
  }
  {
    RallyHubItem it;
    it.kind = RallyHubItem::kFitRallyKit;
    it.title = "FIT RALLY KIT";
    it.class_badge = "KIT";
    if (st.kit_status.is_full_kit) {
      it.eligible = false;
      it.status_badge = "FITTED";
    } else if (!st.kit_status.can_convert) {
      it.eligible = false;
      it.status_badge = "INELIGIBLE";
      it.lock_reason = "FULL RALLY KIT UNAVAILABLE FOR THIS CAR";
    } else {
      it.eligible = true;
      it.status_badge = thousands(st.rally_kit_cost) + " CR";
    }
    st.items.push_back(std::move(it));
  }
  {
    RallyHubItem it;
    it.kind = RallyHubItem::kSwitchCar;
    it.title = "SWITCH CAR / GARAGE";
    st.items.push_back(std::move(it));
  }
  {
    RallyHubItem it;
    it.kind = RallyHubItem::kWorkshop;
    it.title = "DAK'S WORKSHOP";
    st.items.push_back(std::move(it));
  }
  {
    RallyHubItem it;
    it.kind = RallyHubItem::kAutoshow;
    it.title = "RALLY AUTOSHOW";
    st.items.push_back(std::move(it));
  }
  {
    RallyHubItem it;
    it.kind = RallyHubItem::kHeats;
    it.event_id = catalog.heats.event_id;
    it.title = catalog.heats.name;
    it.class_badge = "LOAN";
    it.cash_prize = catalog.heats.cash_prize;
    it.stages = 1;
    const int bp = best_place_of(catalog.heats.event_id);
    it.best_place = bp;
    it.status_badge = bp > 0 ? (std::to_string(bp) + place_suffix(bp)) : "";
    st.items.push_back(std::move(it));
  }
  {
    RallyHubItem it;
    it.kind = RallyHubItem::kFreeRoam;
    it.title = "FREE ROAM COLORADO DIRT";
    st.items.push_back(std::move(it));
  }
  {
    RallyHubItem it;
    it.kind = RallyHubItem::kReturnColorado;
    it.title = "RETURN TO COLORADO";
    st.items.push_back(std::move(it));
  }
  (void)ghosts_dir;

  st.selected = std::clamp(selected, 0, std::max(0, st.tickets - 1));
  return st;
}

int rally_hub_ticket_index(const race::RallyCatalog& catalog, const drive::DriveSave& save, int64_t event_id) {
  (void)save;
  for (int idx = 0; idx < int(catalog.championships.size()); ++idx) {
    if (catalog.championships[size_t(idx)].event_id == event_id) return idx;
  }
  return 0;
}

RallyServiceAreaState make_rally_service_state(const race::RallyChampionshipSession& session,
                                               const std::string& cname, const std::string& cclass, int cpi,
                                               double damage_pct, bool repaired, int selected,
                                               const std::string& notice) {
  RallyServiceAreaState st;
  st.active = true;
  st.selected = std::clamp(selected, 0, 3);
  st.championship_name = session.title();
  const auto& fin = session.last_stage_finish();
  st.completed_stage = fin.stage_index + 1;
  st.total_stages = fin.total_stages;
  if (fin.stage_index >= 0 && size_t(fin.stage_index) < session.stages().size()) {
    const auto& cs = session.stages()[size_t(fin.stage_index)];
    st.completed_stage_name = cs.name;
    st.completed_stage_logo = !cs.logo_texture.empty()
                                  ? cs.logo_texture
                                  : (cs.track_id > 0 ? ("TRK_S_" + std::to_string(cs.track_id)) : std::string{});
  }
  if (fin.stage_index + 1 < int(session.stages().size())) {
    const auto& ns = session.stages()[size_t(fin.stage_index + 1)];
    st.next_stage_name = ns.name;
    st.next_stage_logo = !ns.logo_texture.empty()
                             ? ns.logo_texture
                             : (ns.track_id > 0 ? ("TRK_S_" + std::to_string(ns.track_id)) : std::string{});
  }
  st.last_stage_time = fin.player_stage_time;
  st.stage_place = fin.stage_place;
  st.total_time = fin.player_total_time;
  st.overall_place = fin.overall_place;
  st.gap_to_leader = fin.overall_gap_to_leader;
  st.damage_pct = damage_pct;
  st.repaired = repaired;
  st.car_name = cname;
  st.car_class = cclass;
  st.car_pi = cpi;
  st.standings = session.overall_standings();
  st.field_size = st.standings.empty() ? 50 : int(st.standings.size());
  st.notice = notice;
  return st;
}

RallyChampResultsState make_rally_results_state(const race::RallyCatalog& catalog,
                                                const race::RallyChampionshipSession& session,
                                                const race::RallyChampionshipReward& reward, int64_t new_balance) {
  RallyChampResultsState st;
  st.active = true;
  st.is_heats = reward.is_heats;
  st.title = session.title();
  st.final_place = reward.final_place;
  st.field_size = int(session.overall_standings().size());
  st.total_time = reward.total_time;
  st.gap_to_leader = session.last_stage_finish().overall_gap_to_leader;
  st.rally_xp_earned = reward.rally_xp_earned;
  st.old_rally_xp = reward.old_rally_xp;
  st.new_rally_xp = reward.new_rally_xp;
  for (const auto& ch : catalog.championships) st.final_xp_req = std::max(st.final_xp_req, ch.unlock_points_req);
  // Span the progress bar across the wristband level the player started from so
  // the bar begins at previous points (`old_rally_xp`) and fills cleanly to `new_rally_xp`.
  st.band_lo = 0;
  for (const auto& wb : catalog.wristbands) {
    if (wb.level == reward.old_rally_level) {
      st.band_lo = wb.xp_required;
      st.band_thumb = wb.thumbnail;
    }
    if (wb.level == reward.old_rally_level + 1) st.band_next_thumb = wb.thumbnail;
  }
  st.next_level_xp = catalog.next_wristband_xp(reward.old_rally_level);
  if (st.next_level_xp <= st.band_lo) {
    st.next_level_xp = std::max({st.final_xp_req, st.new_rally_xp, st.band_lo + 1});
  }
  st.wristband_name = catalog.wristband_name(reward.new_rally_level);
  st.wristband_up = reward.wristband_up;
  st.champion_unlocked = reward.champion_unlocked;
  st.base_credits = reward.base_credits;
  st.bonus_credits = reward.bonus_credits;
  st.total_credits = reward.total_credits;
  st.new_balance = new_balance;
  st.standings = session.overall_standings();
  for (const auto& r : st.standings) {
    if (r.is_player && !r.name.empty() && r.name != "YOU") {
      st.player_name = r.name;
      break;
    }
  }
  if (!session.stages().empty()) st.stage_dev_name = session.stages().back().dev_name;
  if (reward.is_heats) {
    st.event_logo = "RLY_S_008";
  } else if (const auto* ch = catalog.find_championship(session.event_id())) {
    if (!ch->event_logo.empty()) st.event_logo = ch->event_logo;
    else if (ch->series_id >= 1 && ch->series_id <= 8) st.event_logo = "RLY_S_00" + std::to_string(ch->series_id);
  }
  if (reward.is_heats) {
    st.unlocked_text = "BEAUMONT RALLY CHAMPIONSHIP & ALL 28 STAGES";
  } else if (reward.champion_unlocked) {
    st.unlocked_text = "HORIZON RALLY CHAMPION!";
  } else if (!reward.unlocked_events.empty()) {
    if (const auto* next = catalog.find_championship(reward.unlocked_events.front()))
      st.unlocked_text = next->name + " (" + race::rally_class_name(next->target_class) + " CLASS)";
  }
  return st;
}

std::vector<RallyPostStep> rally_post_steps(const RallyChampResultsState& st) {
  if (st.is_heats) return {RallyPostStep::kTable};
  std::vector<RallyPostStep> s{RallyPostStep::kBanner};
  if (st.total_credits > 0) s.push_back(RallyPostStep::kEarnings);
  s.push_back(RallyPostStep::kPoints);
  if (st.prize_car_id > 0) s.push_back(RallyPostStep::kPrizeCar);
  if (st.champion_unlocked) s.push_back(RallyPostStep::kChampion);
  return s;
}

}  // namespace carview
