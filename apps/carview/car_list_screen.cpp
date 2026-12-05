#include "car_list_screen.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>

#include "fh1data/ui_scene.h"
#include "game_hud.h"
#include "pause_screen.h"
#include "race_screens.h"
#include "ui4_chrome.h"

namespace carview {
namespace {

constexpr uint32_t kWhite = ui::rgba(255, 255, 255);
constexpr uint32_t kInk = ui::rgba(20, 20, 22);
// Unselected tiles read dimmer than the cursor's (19_autoshow_orig.png).
constexpr uint32_t kTileDim = ui::rgba(206, 206, 206);
// Measured on 19_autoshow_orig.png (canvas px): the bars' length, the info
// bar's, where the drivetrain icon sits, the player bar's class after the
// car's name and its pill past the class.
constexpr float kBarLength = 144.0f;
constexpr float kPhoto[4] = {832.0f, 100.0f, 1197.0f, 277.0f};  // the panel's photo, unturned
constexpr float kDrivetrainAt[2] = {1097.0f, 75.0f};
constexpr float kDrivetrainHalf[2] = {12.5f, 25.0f};  // the icon's half size before it is laid down
constexpr float kClassGap = 12.0f;
constexpr float kPillTail = 10.0f;

std::string upper(std::string s) {
  for (char& c : s) c = char(std::toupper(static_cast<unsigned char>(c)));
  return s;
}

int child(const SceneDraw& sd, int parent, std::string_view name) {
  if (parent < 0) return -1;
  for (int c : sd.children_of(parent))
    if (sd.object_name(c) == name) return c;
  return -1;
}

// A tile's car (its upright 288x160 right-facing strip tile, 1.80:1), turned with
// the strip (the scene's 0.052 rad); the tile's studio sweep is InfinityCurve.
void draw_tile(ui::List& l, const SceneFrame& f, float cx, float cy, float hw, float hh, float angle, int64_t car_id,
               bool selected) {
  const uint32_t tint = selected ? kWhite : kTileDim;
  l.turn(f.x(cx), f.y(cy), angle);
  const float x0 = f.x(cx - hw), y0 = f.y(cy - hh), x1 = f.x(cx + hw), y1 = f.y(cy + hh);
  if (car_id > 0) {
    // Fit the 288x160 (1.80:1) right-facing strip tile inside the card with tires & shadow intact.
    const float box_w = x1 - x0;
    const float box_h = y1 - y0;
    float tw = box_w * 0.96f;
    float th = tw * (160.0f / 288.0f);
    if (th > box_h * 0.96f) {
      th = box_h * 0.96f;
      tw = th * (288.0f / 160.0f);
    }
    const float mx = 0.5f * (x0 + x1);
    const float by = y0 + box_h * 0.96f;
    ui4::car_thumbnail(l, mx - 0.5f * tw, by - th, mx + 0.5f * tw, by, car_id, tint, ui4::CarThumbKind::kTile);
  }
  l.unturn();
}

// The engine's notice (a sort or a filter changed) over the help bar's right.
void draw_notice(ui::List& l, const std::string& notice, float w, float h) {
  if (notice.empty()) return;
  const float s = std::max(0.25f, h / 720.0f);
  ui4::brush(l, w - 420.0f * s, h - 68.0f * s, w - 56.0f * s, h - 38.0f * s, ui4::kPink);
  ui::TextStyle ns = ui4::style(ui::Font::kB, 13.0f * s, ui4::kWhite, ui::Align::kRight);
  std::string text = notice;
  ui4::fit_text(text, ns, 340.0f * s, 9.0f * s);
  l.text(w - 68.0f * s, h - 60.0f * s, text, ns);
}

// 115's profile text: its box is wider than the info panel, so it wraps at
// the panel's width and stops at the panel's foot.
constexpr float kInfoTextWidth = 440.0f;
constexpr int kInfoTextLines = 7;

// Widens TitleTape's Crisp/Smudge tapes to cover `title` text with clean right margin.
void fit_title_tape(SceneScreen& sc, int title_node, const std::string& title) {
  if (title_node < 0 || title.empty()) return;
  const SceneDraw& sd = sc.scene();
  const int grp = sc.node("TitleTape/Group");
  if (grp < 0) return;
  const float tw = sd.measure(title_node, title);
  const float want_right = sd.at(title_node)[0] + tw + 36.0f;
  for (const char* name : {"Crisp_Tape", "Smudge_Tape"}) {
    if (const int t = child(sd, grp, name); t >= 0) {
      const auto rr = sd.rect(t);
      sc.at(t).visible_width = std::clamp(want_right - rr[0], 120.0f, rr[2] - rr[0]);
    }
  }
  sc.hide(child(sd, grp, "Clipon"));
}

// The player bar's class follows the car's name (19_autoshow_orig.png,
// outpost-a1.png), its dark pill cut after it: the garage, the autoshow's
// lists and its makes.
void place_bar_class(SceneScreen& sc, const DriveHud& st) {
  const SceneDraw& sd = sc.scene();
  const int bar = sc.node("PlayerBar");
  const int car = sc.node("MiddleRow/TEXT_CAR", bar), cls = sc.node("MiddleRow/CLASS_SM", bar);
  const int pill = sc.node("MiddleRow/pill_middle", bar);
  if (pill >= 0) sc.at(pill).tint = ui::rgba(14, 14, 16, 244);
  if (car < 0) return;
  const float name_end = sd.at(car)[0] + sd.measure(car, st.car_name);
  if (cls < 0 || st.car_class.empty()) {
    if (pill >= 0) {
      const auto pr = sd.rect(pill);
      sc.at(pill).visible_width = std::max(80.0f, name_end + kPillTail - pr[0]);
    }
    return;
  }
  const float cls_left = sd.rect(sc.node("Group/CLASS_A", cls))[0];
  sc.at(cls).dx = name_end + kClassGap - cls_left;
  if (pill >= 0) {
    const auto pr = sd.rect(pill);
    const float cls_right = sd.rect(sc.node("Group/CLASS_A", cls))[2] + sc.at(cls).dx;
    sc.at(pill).visible_width = cls_right + kPillTail - pr[0];
  }
}

}  // namespace

const std::vector<const char*>& car_list_nodes() {
  static const std::vector<const char*> nodes = {
      "TitleTape/Group/TitleTapeText",
      "CAR_LIST/Group/CAR_LIST_ITEM_0/IMAGE/CAR_IMAGE_NEW",
      "CAR_LIST/Group/CAR_LIST_ITEM_6/Icons/Ready_Icon",
      "CAR_LIST/Group/CAR_LIST_ITEM_3/Icons/Not_Ready_Icon",
      "CAR_LIST/Group/CAR_LIST_ITEM_3/Icons/Undiscovered_Icon",
      "CAR_LIST/Group/CAR_LIST_ITEM_3/Icons/Car_Lock_LG",
      "CAR_LIST/HIGHLIGHT/TEXT_CURSOR",
      "CAR_LIST/HIGHLIGHT/CursorBig",
      "CAR_STATS/TitleBar/TEXT_CAR_NAME",
      "CAR_STATS/INFO/TEXT_MANUFACTURER",
      "CAR_STATS/INFO/FLAG",
      "CAR_STATS/INFO/CLASS_SM/Group/TEXT_PI",
      "CAR_STATS/INFO/CLASS_SM/Group/CLASS_A",
      "CAR_STATS/INFO/DRIVETRAIN",
      "CAR_STATS/CAR/Car_Thumb_",
      "CAR_STATS/STATS/CAR_STATS_PERFORMANCE_BARS/Group/TEXT_NAME",
      "CAR_STATS/STATS/CAR_STATS_PERFORMANCE_BARS5/Group/TEXT_VALUE",
      "PlayerBar/MiddleRow/TEXT_CAR",
      "PlayerBar/BottomRow/TEXT_CR",
      "Back_Pane",
      "ButtonBar",
  };
  return nodes;
}

std::string car_list_credits(int64_t cr) { return format1(text_of(car_list_text::kCredits), thousands(cr)); }

std::string drivetrain_texture(int drive_type, int engine_placement) {
  const char* drive = drive_type == 1 ? "FWD" : drive_type == 2 ? "RWD" : drive_type == 3 ? "AWD" : nullptr;
  if (!drive) return {};
  // The icons UI4/Common ships: FWD front only; RWD and AWD front, mid, rear.
  const char* where = engine_placement == 2 ? "Mid" : engine_placement == 3 ? "Rear" : "Front";
  if (drive_type == 1) where = "Front";
  return std::string("T:UI4/Common/Drivetrain_") + drive + "_" + where;
}

const char* drivetrain_code(int drive_type, int engine_placement) {
  if (drive_type == 3) return "AWD";
  if (drive_type == 1) return "FF";
  if (drive_type == 2) {
    if (engine_placement == 2) return "MR";
    if (engine_placement == 3) return "RR";
    return "FR";
  }
  return "";
}

std::string ui_texture_key(const std::string& game_path) {
  if (game_path.empty()) return {};
  bool horizon = false;
  std::string m = fh1::ui_texture_member(game_path, horizon);
  if (m.size() > 4 && m[m.size() - 4] == '.') m.resize(m.size() - 4);
  for (char& ch : m)
    if (ch == '\\') ch = '/';
  return horizon ? m : "T:" + m;
}

bool draw_car_list(ui::List& l, const DriveHud& st, const CarListHud& c, float w, float h) {
  SceneScreen sc(kCarListScene);
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  const SceneFrame f = SceneScreen::frame(w, h);
  sc.bindings().fit_text = false;
  sc.hide(sc.node("ButtonBar"));
  sc.hide(sc.node("Timer"));
  // Retire the measured dark-band interim behind the 7-slot strip whenever
  // the disc scene supplies valid BigPaneQuadCrop backdrop nodes.
  const int back_pane = sc.node("Back_Pane");
  const int hi_pane = sc.node("CAR_LIST/HIGHLIGHT/BigPane01");
  std::array<float, 4> bp_rect{};
  bool bp_cropped = false;
  const bool has_bp = back_pane >= 0 && scene_node_cropped_rect(sd, back_pane, bp_rect, &bp_cropped) &&
                      (bp_rect[2] - bp_rect[0]) >= 400.0f && (bp_rect[3] - bp_rect[1]) >= 80.0f;
  std::array<float, 4> hp_rect{};
  bool hp_cropped = false;
  const bool has_hp = hi_pane >= 0 && scene_node_cropped_rect(sd, hi_pane, hp_rect, &hp_cropped) &&
                      (hp_rect[2] - hp_rect[0]) >= 100.0f && (hp_rect[3] - hp_rect[1]) >= 60.0f;
  if (!bp_cropped || !has_bp) sc.hide(back_pane);
  if (!hp_cropped || !has_hp) sc.hide(hi_pane);

  // Title.
  const int title = sc.node("TitleTape/Group/TitleTapeText");
  sc.text(title, c.title);
  fit_title_tape(sc, title, c.title);

  // The strip: slot k holds tile selected + k - 3.
  const int n = int(c.tiles.size());
  const int strip = sc.node("CAR_LIST");
  if (!bp_cropped || !has_bp) {
    // Fallback tilted dark band behind the car strip when Back_Pane lacks crop bounds.
    const float band_y0 = (has_bp && bp_rect[1] >= 360.0f && bp_rect[1] <= 480.0f) ? bp_rect[1] : 424.0f;
    const float band_y1 = (has_bp && bp_rect[3] >= 540.0f && bp_rect[3] <= 660.0f) ? bp_rect[3] : 596.0f;
    l.turn(f.x(640), f.y(0.5f * (band_y0 + band_y1)), -0.052f);
    l.rect(-0.25f * w, f.y(band_y0), 1.25f * w, f.y(band_y1), ui::rgba(10, 12, 16, 130));
    l.unturn();
  }
  struct Shown {
    float cx, cy, hw, hh;
    int64_t car;
    bool selected;
    CarTileState state = CarTileState::kNormal;
    std::string label;
    std::string icon;  // the state's icon (a scene texture key), over the car
    float icon_half = 0.0f;
    bool is_current = false;
    int club_medals_earned = 0;
    int club_medals_total = 0;
  };
  std::vector<Shown> shown_tiles;
  for (int k = 0; k < kCarListSlots; ++k) {
    const int item = sc.node("Group/CAR_LIST_ITEM_" + std::to_string(k), strip);
    if (item < 0) continue;
    const int ti = c.selected + k - kCarListCursorSlot;
    if (ti < 0 || ti >= n) {
      sc.hide(item);
      continue;
    }
    const CarTile& t = c.tiles[size_t(ti)];
    const int image = child(sd, item, "IMAGE");
    const int car = child(sd, image, "CAR_IMAGE_NEW");
    sc.hide(child(sd, image, "CLUB_IMAGE"));
    sc.hide(car);
    const int icons = child(sd, item, "Icons");
    if (icons >= 0) sc.at(icons).alpha = 1.0f;
    for (const char* icon : {"Undiscovered_Icon", "Not_Ready_Icon", "Ready_Icon", "Icon_1", "Icon_2", "Icon_3",
                             "Car_Lock_LG", "COMMON_LOADING_ICON_B"})
      sc.hide(child(sd, icons, icon));
    // The state's icon: its material is clear until the list shows it, and
    // it sits under the car, so it is drawn after the thumbnails.
    const char* icon = nullptr;
    switch (t.state) {
      case CarTileState::kLocked: icon = "Car_Lock_LG"; break;
      case CarTileState::kUndiscovered: icon = "Undiscovered_Icon"; break;
      case CarTileState::kNotReady: icon = "Not_Ready_Icon"; break;
      case CarTileState::kReady: icon = "Ready_Icon"; break;
      case CarTileState::kBuyCar:
      case CarTileState::kNormal: break;
    }
    std::string icon_key;
    float icon_half = 0.0f;
    if (const int in = icon ? child(sd, icons, icon) : -1; in >= 0) {
      icon_key = sd.texture_key_of(in);
      const auto r = sd.rect(in);
      icon_half = 0.5f * std::fabs(r[2] - r[0]);
    }
    // The studio sweep behind the car, dimmer off the cursor.
    const int bg = child(sd, item, "BG");
    if (const int sweep = child(sd, bg, "InfinityCurve"); sweep >= 0) {
      sc.at(sweep).alpha = 1.0f;
      if (t.state == CarTileState::kBuyCar) {
        sc.at(sweep).tint = ti == c.selected ? ui::rgba(36, 38, 46) : ui::rgba(26, 28, 34);
      } else if (ti != c.selected) {
        sc.at(sweep).tint = kTileDim;
      }
    }
    sc.hide(child(sd, bg, "BigPane01"));
    if (car >= 0) {
      const auto r = sd.rect(car);  // x0, y0, x1, y1 (canvas)
      const float cx = 0.5f * (r[0] + r[2]), cy = 0.5f * (r[1] + r[3]);
      const float hw = 0.5f * std::fabs(r[2] - r[0]) - 4.0f, hh = 0.5f * std::fabs(r[3] - r[1]) - 4.0f;
      // Undiscovered barns and Buy Car action tiles draw no car thumbnail.
      const int64_t shown = (t.state == CarTileState::kUndiscovered || t.state == CarTileState::kBuyCar) ? 0 : t.car_id;
      shown_tiles.push_back({cx, cy, hw, hh, shown, ti == c.selected, t.state, t.label, icon_key, icon_half,
                             t.is_current, t.club_medals_earned, t.club_medals_total});
      l.add_hit(f.x(cx - hw), f.y(cy - hh), f.x(cx + hw), f.y(cy + hh), ui::kHitRow, ti);
    }
  }
  const int cursor = sc.node("CAR_LIST/HIGHLIGHT/TEXT_CURSOR");
  if (n > 0 && c.selected >= 0 && c.selected < n) {
    const std::string& line = c.tiles[size_t(c.selected)].cursor;
    sc.text(cursor, line);
    // No line (the garage's own cars): the frame alone.
    if (line.empty()) {
      sc.hide(cursor);
      sc.hide(sc.node("CAR_LIST/HIGHLIGHT/Pill01"));
    }
  } else {
    sc.hide(sc.node("CAR_LIST/HIGHLIGHT"));
  }

  // The selected car's panel.
  const int stats = sc.node("CarStatsGroup");
  if (!c.details.valid) {
    sc.hide(stats);
  } else {
    const CarListDetails& d = c.details;
    // Retail outpost-a1.png: dark ink car name on the white tilted TitleBar strip.
    const int car_name_nd = sc.node("CAR_STATS/TitleBar/TEXT_CAR_NAME", stats);
    sc.text(car_name_nd, d.model);
    if (car_name_nd >= 0) sc.at(car_name_nd).tint = kInk;
    sc.text(sc.node("CAR_STATS/INFO/TEXT_MANUFACTURER", stats), d.year_make);
    // The make's flag; without one the year and make move into its place.
    if (const int flag = sc.node("CAR_STATS/INFO/FLAG", stats); flag >= 0) {
      if (!d.flag.empty()) {
        sc.at(flag).texture = d.flag;
      } else {
        sc.hide(flag);
        const int mk = sc.node("CAR_STATS/INFO/TEXT_MANUFACTURER", stats);
        if (mk >= 0) sc.at(mk).dx = sd.rect(flag)[0] - sd.at(mk)[0];
      }
    }
    const int pi = sc.node("CAR_STATS/INFO/CLASS_SM/Group/TEXT_PI", stats);
    const int cls = sc.node("CAR_STATS/INFO/CLASS_SM/Group/CLASS_A", stats);
    if (!d.car_class.empty()) {
      sc.text(pi, std::to_string(d.pi));
      if (pi >= 0) sc.at(pi).tint = kInk;
      if (cls >= 0) sc.at(cls).texture = "PICLASS/CLASS_" + upper(d.car_class);
    } else {
      sc.hide(sc.node("CAR_STATS/INFO/CLASS_SM", stats));
    }
    // The year and make in ink on the photo's light frame.
    if (const int mk = sc.node("CAR_STATS/INFO/TEXT_MANUFACTURER", stats); mk >= 0) sc.at(mk).tint = kInk;
    // The drivetrain icon rests in the bars, turned and flipped; the capture
    // has it before the class, lying down (drawn below).
    sc.hide(sc.node("CAR_STATS/INFO/DRIVETRAIN", stats));
    static constexpr const StringRef* kNames[5] = {&car_list_text::kSpeed, &car_list_text::kHandling,
                                                   &car_list_text::kAcceleration, &car_list_text::kLaunch,
                                                   &car_list_text::kBraking};
    for (int i = 0; i < 5; ++i) {
      const std::string bars = i == 0 ? "CAR_STATS_PERFORMANCE_BARS" : "CAR_STATS_PERFORMANCE_BARS" + std::to_string(i + 1);
      const int group = sc.node("CAR_STATS/STATS/" + bars + "/Group", stats);
      if (group < 0) continue;
      const double v = std::clamp(d.stats[size_t(i)], 0.0, 10.0);
      sc.text(child(sd, group, "TEXT_NAME"), text_of(*kNames[i]));
      char buf[16];
      std::snprintf(buf, sizeof buf, "%.1f", v);
      sc.text(child(sd, group, "TEXT_VALUE"), buf);
      // The fill's crop width (canvas px) is its share of the empty bar's.
      const int bar = child(sd, group, "Bar");
      const int fill = child(sd, child(sd, child(sd, child(sd, bar, "C_BUY_PROGRESS_BAR"), "FILL"),
                                       "PROGRESS_BAR_STATIC_BKG"),
                             "StatBarFill");
      const int compare = child(sd, bar, "C_BUY_PROGRESS_BAR_BKG");
      const int empty = child(sd, child(sd, bar, "PROGRESS_BAR_STATIC_BKG"), "StatBarEmpty");
      sc.hide(compare);
      // The bars' crop is not decoded: their length as measured.
      if (empty >= 0) sc.at(empty).visible_width = kBarLength;
      if (fill >= 0) sc.at(fill).visible_width = float(kBarLength * v / 10.0);
    }
  }

  // Hide the raw Car_Thumb_ scene placeholder before drawing the scene so
  // our custom InfinityCurve + car thumbnail doesn't draw on top of it.
  const int thumb_node = sc.node("CAR_STATS/CAR/Car_Thumb_", stats);
  if (c.details.valid) sc.hide(thumb_node);

  bind_player_bar(sc, st);
  place_bar_class(sc, st);
  sc.draw(l, f);
  for (const Shown& s : shown_tiles) {
    if (s.state == CarTileState::kBuyCar) {
      const float x0 = f.x(s.cx - s.hw), y0 = f.y(s.cy - s.hh), x1 = f.x(s.cx + s.hw), y1 = f.y(s.cy + s.hh);
      const float mx = 0.5f * (x0 + x1), my = 0.5f * (y0 + y1);
      l.turn(f.x(s.cx), f.y(s.cy), -0.052f);
      l.rect(x0, y0, x1, y1, s.selected ? ui::rgba(28, 30, 38, 244) : ui::rgba(18, 20, 26, 224));
      l.rect(x0, y0, x1, y0 + 5.0f * f.s, s.selected ? ui4::kPink : ui::rgba(190, 42, 108, 220));
      // Bold "+" emblem + BUY NEW CAR / HORIZON RECOMMENDS labels.
      const float plus_y = y0 + (y1 - y0) * 0.34f;
      const float plus_r = 12.0f * f.s;
      const float plus_t = 3.2f * f.s;
      const uint32_t plus_col = s.selected ? ui4::kPink : kTileDim;
      l.rect(mx - plus_r, plus_y - 0.5f * plus_t, mx + plus_r, plus_y + 0.5f * plus_t, plus_col);
      l.rect(mx - 0.5f * plus_t, plus_y - plus_r, mx + 0.5f * plus_t, plus_y + plus_r, plus_col);
      const std::string title_lbl = s.label.empty() ? std::string("BUY NEW CAR") : s.label;
      ui::TextStyle ts = ui4::style(ui::Font::kE, 17.0f * f.s, s.selected ? kWhite : kTileDim, ui::Align::kCenter);
      ui4::fit_text(title_lbl, ts, (x1 - x0) - 14.0f * f.s, 11.0f * f.s);
      l.text(mx, my + 2.0f * f.s, title_lbl, ts);
      ui::TextStyle sub_ts = ui4::style(ui::Font::kB, 10.5f * f.s, s.selected ? ui4::kYellow : ui::rgba(170, 174, 184),
                                        ui::Align::kCenter);
      l.text(mx, my + 23.0f * f.s, text_of(car_list_text::kHorizonRecommends), sub_ts);
      l.unturn();
      continue;
    }
    draw_tile(l, f, s.cx, s.cy, s.hw, s.hh, -0.052f, s.car, s.selected);
    std::array<float, 4> uv{};
    if (!s.icon.empty() && ui4::texture(s.icon, uv))
      l.image_rotated(f.x(s.cx), f.y(s.cy), s.icon_half * f.s, s.icon_half * f.s, -0.052f, uv,
                      s.selected ? ui::rgba(255, 255, 255) : kTileDim);
    // Current-car badge & 1000 Club medal stamp on 108_C_BUY_CARSELECT car tiles.
    if (s.is_current || s.club_medals_total > 0) {
      const float x0 = f.x(s.cx - s.hw), y0 = f.y(s.cy - s.hh), x1 = f.x(s.cx + s.hw);
      l.turn(f.x(s.cx), f.y(s.cy), -0.052f);
      if (s.is_current) {
        const float bw = 54.0f * f.s, bh = 15.0f * f.s;
        l.rect(x0 + 4.0f * f.s, y0 + 4.0f * f.s, x0 + 4.0f * f.s + bw, y0 + 4.0f * f.s + bh, ui4::kGreen);
        l.text(x0 + 4.0f * f.s + 0.5f * bw, y0 + 6.5f * f.s, "CURRENT",
               ui4::style(ui::Font::kE, 9.0f * f.s, kInk, ui::Align::kCenter));
      }
      if (s.club_medals_total > 0) {
        const bool all_done = s.club_medals_earned >= s.club_medals_total;
        const std::string mtxt = std::to_string(s.club_medals_earned) + "/" + std::to_string(s.club_medals_total);
        const float mw = 46.0f * f.s, mh = 16.0f * f.s;
        const float mx0 = x1 - mw - 4.0f * f.s, my0 = y0 + 4.0f * f.s;
        l.rect(mx0, my0, mx0 + mw, my0 + mh, ui::rgba(14, 16, 22, 226));
        l.rect(mx0, my0, mx0 + mw, my0 + 2.0f * f.s, all_done ? ui4::kAmber : ui4::kYellow);
        ui4::badge_icon(l, mx0 + 3.0f * f.s, my0 + 2.5f * f.s, mx0 + 14.0f * f.s, my0 + 13.5f * f.s,
                        ui4::BadgeIconKind::kGoldMedal, all_done ? ui4::kAmber : kWhite);
        l.text(mx0 + mw - 4.0f * f.s, my0 + 3.5f * f.s, mtxt,
               ui4::style(ui::Font::kE, 9.5f * f.s, all_done ? ui4::kAmber : ui4::kYellow, ui::Align::kRight));
      }
      l.unturn();
    }
  }

  // The panel's hero photo: retail Common/CarStatsBackground.xds outdoor Colorado
  // road/tents/mountains backdrop with the upright 608x288 (2.11:1) left-facing Hero
  // cutout seated onto the road.
  if (c.details.valid) {
    const int thumb = thumb_node;
    if (thumb >= 0) {
      const float cx = 0.5f * (kPhoto[0] + kPhoto[2]), cy = 0.5f * (kPhoto[1] + kPhoto[3]);
      const float hw = 0.5f * (kPhoto[2] - kPhoto[0]), hh = 0.5f * (kPhoto[3] - kPhoto[1]);
      l.turn(f.x(cx), f.y(cy), -0.052f);
      std::array<float, 4> uv{};
      if (ui4::texture("COMMON/CARSTATSBACKGROUND", uv) || ui4::texture("KITPARTS/INFINITYCURVE", uv)) {
        l.image(f.x(cx - hw), f.y(cy - hh), f.x(cx + hw), f.y(cy + hh), uv);
      }
      const float tw = 2.0f * hw;
      const float th = std::min(2.0f * hh, tw * (288.0f / 608.0f));
      const float fw = th * (608.0f / 288.0f);
      const float by = cy + hh;
      ui4::car_hero_thumbnail(l, f.x(cx - 0.5f * fw), f.y(by - th), f.x(cx + 0.5f * fw), f.y(by), c.details.car_id);
      l.unturn();
    }
    // Drivetrain badge (FR / FF / AWD / MR / RR) beside the Class/PI chip (outpost-a1.png).
    const char* dt_code = drivetrain_code(c.details.drive_type, c.details.engine_placement);
    std::array<float, 4> uv{};
    const std::string dt_tex = drivetrain_texture(c.details.drive_type, c.details.engine_placement);
    const bool has_dt_icon = !dt_tex.empty() && ui4::texture(dt_tex, uv);
    if (dt_code && *dt_code) {
      const float bx = kDrivetrainAt[0];
      const float by = kDrivetrainAt[1];
      if (has_dt_icon) {
        // Place the car drivetrain diagram cleanly left of the drivetrain code chip.
        l.image_rotated(f.x(bx - 36.0f), f.y(by + 2.0f), kDrivetrainHalf[0] * 0.85f * f.s,
                        kDrivetrainHalf[1] * 0.85f * f.s, -1.5708f - 0.052f, uv);
      }
      l.turn(f.x(bx), f.y(by), -0.052f);
      const float hw = 18.0f * f.s, hh = 10.0f * f.s;
      l.rect(f.x(bx) - hw, f.y(by) - hh, f.x(bx) + hw, f.y(by) + hh, ui::rgba(22, 24, 28, 238));
      l.frame(f.x(bx) - hw, f.y(by) - hh, f.x(bx) + hw, f.y(by) + hh, ui::rgba(255, 255, 255, 110), 1.0f * f.s);
      l.text(f.x(bx), f.y(by) - 6.0f * f.s, dt_code,
             ui4::style(ui::Font::kE, 11.5f * f.s, kWhite, ui::Align::kCenter));
      l.unturn();
    } else if (has_dt_icon) {
      // The icon's car points up; the capture's lies nose left.
      l.image_rotated(f.x(kDrivetrainAt[0]), f.y(kDrivetrainAt[1]), kDrivetrainHalf[0] * f.s, kDrivetrainHalf[1] * f.s,
                      -1.5708f - 0.052f, uv);
    }
  }

  draw_notice(l, c.notice, w, h);
  std::vector<ui4::Prompt> prompts;
  bool has_sell = false;
  const std::string sell_txt = text_of(car_list_text::kSellCar);
  for (const auto& [b, label] : c.prompts) {
    if (label == sell_txt || upper(label) == "SELL CAR") has_sell = true;
    prompts.push_back({b.c_str(), label});
  }
  if (c.show_sell_prompt && !has_sell) {
    prompts.push_back({"X", sell_txt});
  }
  if (c.popup.open) {
    // Keep 108_C_BUY_CARSELECT active behind H_MESSAGE_POPUP; popup owns the help bar.
    std::vector<ui4::Prompt> pp;
    for (const auto& [b, label] : c.popup.prompts) pp.push_back({b.c_str(), label});
    const size_t hit_start = l.hits().size();
    draw_message_popup(l, c.popup.title, c.popup.message, pp, w, h);
    std::vector<ui::HitZone> mirrored;
    const auto hits = l.hits();
    for (size_t i = hit_start; i < hits.size(); ++i) {
      if (hits[i].group != ui4::kHitButton) continue;
      if (pp.size() >= 2 && hits[i].index == 0)
        mirrored.push_back({hits[i].x0, hits[i].y0, hits[i].x1, hits[i].y1, ui::kHitConfirm, 0});
      else if ((pp.size() >= 2 && hits[i].index == 1) || (pp.size() == 1 && hits[i].index == 0))
        mirrored.push_back({hits[i].x0, hits[i].y0, hits[i].x1, hits[i].y1, ui::kHitCancel, 0});
    }
    for (const auto& hz : mirrored) l.add_hit(hz.x0, hz.y0, hz.x1, hz.y1, hz.group, hz.index);
    return true;
  }
  ui4::button_bar(l, prompts, w, h);
  return true;
}

const std::vector<const char*>& make_list_nodes() {
  static const std::vector<const char*> nodes = {
      "TitleTape/Group/TitleTapeText",
      "MANUFACTURER_LIST/Group/CAR_LIST_ITEM_0/IMAGE/MANU_LOGO/MANU_IMAGE",
      "MANUFACTURER_LIST/Group/CAR_LIST_ITEM_6/IMAGE/MANU_LOGO/MANU_IMAGE",
      "MANUFACTURER_LIST/Group/CAR_LIST_ITEM_3/BG/Filler",
      "MANUFACTURER_LIST/HIGHLIGHT/CursorBig",
      "MANUFACTURER_LIST/HIGHLIGHT/TEXT_CURSOR",
      "MANUFACTURER_LIST/Available/Group_DISCOUNT/TEXT_CURSOR",
      "InfoPanelGroup/TEXT_DESCRIPTION",
      "InfoPanelGroup/TitleBar/TEXT_TITLE",
      "InfoPanelGroup/BG/HUDPanel01",
      "PlayerBar/MiddleRow/TEXT_CAR",
      "Back_Pane",
      "ButtonBar",
  };
  return nodes;
}

bool draw_make_list(ui::List& l, const DriveHud& st, const MakeListHud& m, float w, float h) {
  SceneScreen sc(kMakeListScene);
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  const SceneFrame f = SceneScreen::frame(w, h);
  sc.bindings().fit_text = false;
  sc.hide(sc.node("ButtonBar"));
  sc.hide(sc.node("Timer"));
  // Keep disc Back_Pane / BigPane01 backdrop nodes whenever BigPaneQuadCrop
  // (or valid strip bounds on Back_Pane's child models) supplies clean bounds.
  const int back_pane = sc.node("Back_Pane");
  const int hi_pane = sc.node("MANUFACTURER_LIST/HIGHLIGHT/BigPane01");
  std::array<float, 4> bp_rect{};
  bool bp_cropped = false;
  const bool has_bp = back_pane >= 0 && scene_node_cropped_rect(sd, back_pane, bp_rect, &bp_cropped) &&
                      (bp_rect[2] - bp_rect[0]) >= 400.0f && (bp_rect[3] - bp_rect[1]) >= 80.0f &&
                      (bp_cropped || (bp_rect[3] - bp_rect[1]) <= 420.0f);
  if (back_pane >= 0 && !has_bp) {
    sc.hide(back_pane);
  }
  std::array<float, 4> hp_rect{};
  bool hp_cropped = false;
  const bool has_hp = hi_pane >= 0 && scene_node_cropped_rect(sd, hi_pane, hp_rect, &hp_cropped) &&
                      (hp_rect[2] - hp_rect[0]) >= 100.0f && (hp_rect[3] - hp_rect[1]) >= 60.0f &&
                      (hp_cropped || (hp_rect[3] - hp_rect[1]) <= 360.0f);
  if (hi_pane >= 0 && !has_hp) {
    sc.hide(hi_pane);
  }
  if (!has_bp) {
    const float band_y0 = 424.0f;
    const float band_y1 = 596.0f;
    l.turn(f.x(640.0f), f.y(0.5f * (band_y0 + band_y1)), -0.052f);
    l.rect(-0.25f * w, f.y(band_y0), 1.25f * w, f.y(band_y1), ui::rgba(10, 12, 16, 130));
    l.unturn();
  }
  const int mtitle = sc.node("TitleTape/Group/TitleTapeText");
  sc.text(mtitle, m.title);
  fit_title_tape(sc, mtitle, m.title);

  // The strip: slot k holds tile selected + k - 3.
  const int n = int(m.tiles.size());
  const int strip = sc.node("MANUFACTURER_LIST");
  struct Label {
    float cx, cy;
    std::string text;
    bool selected;
  };
  std::vector<Label> labels;
  for (int k = 0; k < kCarListSlots; ++k) {
    const int item = sc.node("Group/CAR_LIST_ITEM_" + std::to_string(k), strip);
    if (item < 0) continue;
    const int ti = m.selected + k - kCarListCursorSlot;
    if (ti < 0 || ti >= n) {
      sc.hide(item);
      continue;
    }
    const MakeTile& t = m.tiles[size_t(ti)];
    const bool selected = ti == m.selected;
    // DLC, NEW, the lock and the spinner are the online store's.
    sc.hide(child(sd, item, "Icons"));
    const int bg = child(sd, item, "BG");
    sc.hide(child(sd, bg, "BigPane01"));
    const int image = child(sd, item, "IMAGE");
    const int logo = child(sd, image, "MANU_LOGO");
    const int pic = child(sd, logo, "MANU_IMAGE");
    // The logo is held clear until the list fills it.
    if (!t.logo.empty() && pic >= 0) {
      sc.at(image).alpha = 1.0f;
      sc.at(logo).alpha = 1.0f;
      NodeOverride& o = sc.at(pic);
      o.alpha = 1.0f;
      o.texture = t.logo;
      if (!selected) o.tint = kTileDim;
    } else {
      sc.hide(image);
    }
    if (const int filler = child(sd, bg, "Filler"); filler >= 0) {
      const auto r = sd.rect(filler);
      const float cx = 0.5f * (r[0] + r[2]), cy = 0.5f * (r[1] + r[3]);
      const float hw = 0.5f * std::fabs(r[2] - r[0]), hh = 0.5f * std::fabs(r[3] - r[1]);
      if (t.logo.empty()) labels.push_back({cx, cy, t.label, selected});
      l.add_hit(f.x(cx - hw), f.y(cy - hh), f.x(cx + hw), f.y(cy + hh), ui::kHitRow, t.id);
    }
  }
  const int cursor = sc.node("MANUFACTURER_LIST/HIGHLIGHT/TEXT_CURSOR");
  if (n > 0 && m.selected >= 0 && m.selected < n) {
    sc.text(cursor, m.cursor);
    if (m.cursor.empty()) {
      sc.hide(cursor);
      sc.hide(sc.node("MANUFACTURER_LIST/HIGHLIGHT/Pill01"));
    }
  } else {
    sc.hide(sc.node("MANUFACTURER_LIST/HIGHLIGHT"));
  }
  if (m.available.empty())
    sc.hide(sc.node("MANUFACTURER_LIST/Available"));
  else
    sc.text(sc.node("MANUFACTURER_LIST/Available/Group_DISCOUNT/TEXT_CURSOR"), m.available);

  // The make's profile; none (the disc's are all "N/A"): no panel.
  const int info = sc.node("InfoPanelGroup");
  if (m.info_text.empty()) {
    sc.hide(info);
  } else {
    const int title = sc.node("TitleBar/TEXT_TITLE", info);
    sc.text(title, m.info_title);
    if (title >= 0) sc.at(title).tint = kInk;  // on the title bar's light pill
    const int desc = sc.node("TEXT_DESCRIPTION", info);
    std::string text = sc.wrap(desc, m.info_text, kInfoTextWidth);
    // At most the panel's lines, the last cut with an ellipsis.
    int lines = 1;
    for (size_t i = 0; i < text.size(); ++i) {
      if (text[i] != '\n' || ++lines <= kInfoTextLines) continue;
      text.resize(i);
      while (!text.empty() && (text.back() == ' ' || text.back() == '.' || text.back() == ',')) text.pop_back();
      text += "...";
      break;
    }
    sc.text(desc, text);
  }

  bind_player_bar(sc, st);
  place_bar_class(sc, st);
  sc.draw(l, f);
  for (const Label& lb : labels) {
    l.turn(f.x(lb.cx), f.y(lb.cy), -0.052f);
    ui::TextStyle ts = ui4::style(ui::Font::kD, 18.0f * f.s, lb.selected ? kWhite : kTileDim, ui::Align::kCenter);
    std::string text = upper(lb.text);
    ui4::fit_text(text, ts, 210.0f * f.s, 11.0f * f.s);
    l.text(f.x(lb.cx), f.y(lb.cy) - 9.0f * f.s, text, ts);
    l.unturn();
  }
  draw_notice(l, m.notice, w, h);
  std::vector<ui4::Prompt> prompts;
  if (m.popup.open) {
    for (const auto& [b, label] : m.popup.prompts) prompts.push_back({b.c_str(), label});
    const size_t hit_start = l.hits().size();
    draw_message_popup(l, m.popup.title, m.popup.message, prompts, w, h);
    std::vector<ui::HitZone> mirrored;
    const auto hits = l.hits();
    for (size_t i = hit_start; i < hits.size(); ++i) {
      if (hits[i].group != ui4::kHitButton) continue;
      if (prompts.size() >= 2 && hits[i].index == 0)
        mirrored.push_back({hits[i].x0, hits[i].y0, hits[i].x1, hits[i].y1, ui::kHitConfirm, 0});
      else if ((prompts.size() >= 2 && hits[i].index == 1) || (prompts.size() == 1 && hits[i].index == 0))
        mirrored.push_back({hits[i].x0, hits[i].y0, hits[i].x1, hits[i].y1, ui::kHitCancel, 0});
    }
    for (const auto& hz : mirrored) l.add_hit(hz.x0, hz.y0, hz.x1, hz.y1, hz.group, hz.index);
    return true;
  }
  for (const auto& [b, label] : m.prompts) prompts.push_back({b.c_str(), label});
  ui4::button_bar(l, prompts, w, h);
  return true;
}

}  // namespace carview
