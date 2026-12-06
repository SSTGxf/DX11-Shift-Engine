#include "race_screens.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>

#include "frontend_screens.h"
#include "game_hud.h"
#include "pause_screen.h"
#include "scene_timeline.h"
#include "ui4_chrome.h"

namespace carview {
namespace {

using race_flow::Screen;

constexpr uint32_t kWhite = ui::rgba(255, 255, 255);
constexpr uint32_t kInk = ui::rgba(20, 20, 22);
constexpr uint32_t kTapeBlack = ui::rgba(12, 12, 12);
constexpr uint32_t kTapePink = ui4::kPink;
constexpr uint32_t kPanelGrey = ui::rgba(214, 214, 214);
constexpr uint32_t kTicketGreen = ui::rgba(4, 221, 125);
constexpr uint32_t kTicketYellow = ui::rgba(232, 238, 22);
constexpr uint32_t kTicketInk = ui::rgba(46, 46, 46);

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

std::string credits_text(int64_t v) { return format1(text_of(race_text::kCredits), thousands(v)); }

std::string ordinal(int place) { return std::to_string(place) + upper(place_suffix(place)); }

// Moves `node` (and its subtree) so its anchor lands at (x, y).
void place_at(SceneScreen& sc, int node, float x, float y) {
  if (node < 0) return;
  const auto a = sc.scene().at(node);
  sc.at(node).dx = x - a[0];
  sc.at(node).dy = y - a[1];
}

// Crops a tape group's crisp/smudge tapes to `width` past the text and tints
// them.
void fit_tapes(SceneScreen& sc, int group, float width, uint32_t tint) {
  const SceneDraw& sd = sc.scene();
  if (group < 0) return;
  for (int c : sd.children_of(group)) {
    const std::string name(sd.object_name(c));
    std::string low = name;
    for (char& ch : low) ch = char(std::tolower(static_cast<unsigned char>(ch)));
    const bool tape = low.find("crisp") != std::string::npos || low.find("smudge") != std::string::npos;
    const bool dirt = low.find("dirt") != std::string::npos;
    if (tape) {
      sc.at(c).tint = tint;
      if (width > 0) sc.at(c).visible_width = width;
    } else if (dirt) {
      sc.at(c).tint = tint;
    }
  }
}

// Shows a node and every node under it (a scene resting at alpha 0).
void show_tree(SceneScreen& sc, int node) {
  if (node < 0) return;
  sc.show(node);
  for (int c : sc.scene().children_of(node)) show_tree(sc, c);
}

// A scene text's anchor sits about a quarter of its size below its middle
// (FINISHED's E42 box in 16b_finish_banner_orig.png).
constexpr float kTextMidAbove = 0.25f;

float ease(double t, double over) { return over <= 0 ? 1.0f : float(std::clamp(t / over, 0.0, 1.0)); }

// --- PRE_AND_POST_RACE / H_GENERIC_TITLE: the event titles --------------

// The tapes run a little past their text (12_race_intro_card_orig.png: the
// pink tape ends ~30 px past TRAILBLAZERS; the black one ~25 px past RACE).
constexpr float kTitleTapePad = 64.0f;
constexpr float kTitleTapeEnd = 30.0f;

void bind_titles(SceneScreen& sc, const RaceHud& r) {
  const SceneDraw& sd = sc.scene();
  const int mini = sc.node("MiniTape"), main = sc.node("TitleTapeText");
  const std::string type = r.event_type.empty() ? text_of(race_text::kFestivalRace) : upper(r.event_type);
  const std::string title = upper(r.title.empty() ? r.event : r.title);
  sc.text(mini, type);
  sc.text(main, title);
  if (mini >= 0) {
    // MiniTape rests 5 px below MiniTitle/Crisp's tilted centerline in the BSG;
    // lift it to center the category label cleanly inside the black tape.
    sc.at(mini).dy = -5.0f;
    fit_tapes(sc, sc.node("MiniTitle"), sd.measure(mini, type) + kTitleTapePad, kTapeBlack);
  }
  if (main >= 0) {
    float tw = sd.measure(main, title);
    const float max_main_w = std::max(240.0f, 1216.0f - sd.at(main)[0] - kTitleTapeEnd);
    if (tw > max_main_w && tw > 1.0f) {
      const float fit_s = std::clamp(max_main_w / tw, 0.55f, 1.0f);
      sc.at(main).scale = fit_s;
      tw *= fit_s;
    }
    fit_tapes(sc, sc.node("MainTitle"), tw + kTitleTapePad, kTapePink);
    // The tape's right end follows the text (it ends ~30 px past it): slide it
    // along the tape's +3 deg tilt so it stays flush with MainTitle/Crisp.
    if (const int right = sc.node("MainTitle/Crisp_right"); right >= 0) {
      const auto rr = sd.rect(right);
      const float shown = std::min(tw + kTitleTapePad, rr[2] - rr[0]);
      const float rdx = sd.at(main)[0] + tw + kTitleTapeEnd - (rr[0] + shown);
      sc.at(right).dx = rdx;
      sc.at(right).dy = -rdx * std::tan(sd.angle(right));
    }
    // interim (SPEC_QUESTIONS Q99): the crisp tape's sheen draws as a dark gloss over the pink
    // (and, one texture, is not cropped with the tape); the capture shows a
    // flat pink tape, so it is hidden.
    sc.hide(sc.node("MainTitle/Crisp/specular"));
  }
}

bool draw_title_card(ui::List& l, const RaceHud& r, float w, float h) {
  SceneScreen sc(kRaceTitleScene);
  if (!sc.ok()) return false;
  sc.bindings().fit_text = false;
  for (const char* n : {"Winnings", "ButtonBar", "NemesisGroup", "FreeRoam", "Layer2"}) sc.hide(sc.node(n));
  bind_titles(sc, r);
  // The card is gone within 4 frames of START.
  sc.bindings().opacity = 1.0f;
  sc.draw(l, SceneScreen::frame(w, h));
  return true;
}

bool draw_grid_menu(ui::List& l, const RaceHud& r, float w, float h, bool with_back = false) {
  SceneScreen sc(kGridMenuScene);
  if (!sc.ok()) return false;
  const SceneFrame f = SceneScreen::frame(w, h);
  sc.bindings().fit_text = false;
  sc.hide(sc.node("ButtonBar"));
  bind_titles(sc, r);
  // The menu grows in over ~10 frames (UI_LAYOUTS b1 States).
  const float grow = ease(r.screen_t, race_flow::timing::kMenuGrow);
  const int menu = sc.node("Menu");
  if (menu >= 0) {
    sc.at(menu).scale = 0.8f + 0.2f * grow;
    sc.at(menu).alpha = grow;
  }
  bind_menu_rows(sc, l, f, r.grid_menu, r.grid_selected);
  sc.draw(l, f);
  // The original's grid help bar is SELECT alone (13_prerace_menu_orig.png).
  if (with_back)
    ui4::button_bar(l, {{"A", text_of(race_text::kSelect)}, {"B", text_of(race_text::kBack)}}, w, h);
  else
    ui4::button_bar(l, {{"A", text_of(race_text::kSelect)}}, w, h);
  return true;
}

}  // namespace

void bind_menu_rows(SceneScreen& sc, ui::List& l, const SceneFrame& f, const std::vector<std::string>& rows,
                    int selected, float extra_dy) {
  const SceneDraw& sd = sc.scene();
  const int list = sc.node("Option_List");
  if (list >= 0) sc.at(list).dx = race_layout::kMenuDx, sc.at(list).dy = race_layout::kMenuDy + extra_dy;
  const int n = int(rows.size());
  for (int slot = 0; slot < 7; ++slot) {
    const int btn = sc.node("Button" + std::to_string(slot));
    if (btn < 0) continue;
    if (slot >= n) {
      sc.hide(btn);
      continue;
    }
    const int body = child(sd, btn, "Button");
    const int text = child(sd, body, "Text");
    const std::string& label = rows[size_t(slot)];
    sc.text(text, label);
    const bool sel = slot == selected;
    const float tw = sd.measure(text, label);
    for (const char* name : {"Dirt_Tile", "Crisp_Tape", "Smudge_Tape"}) {
      const int t = child(sd, body, name);
      if (t < 0) continue;
      sc.at(t).tint = sel ? kTapePink : kTapeBlack;
      if (std::string_view(name) != "Dirt_Tile") sc.at(t).visible_width = tw + 64.0f;
    }
    if (const int clip = child(sd, body, "Clipon"); clip >= 0 && sel) sc.show(clip);
    sc.hide(child(sd, body, "New"));
    if (sel) {
      sc.at(btn).scale = race_layout::kMenuFocusScale;
      sc.at(btn).dy = race_layout::kMenuFocusDy;
    }
    const auto c = sd.at(text);
    const float k = sel ? race_layout::kMenuFocusScale : 1.0f;
    const float x0 = c[0] + race_layout::kMenuDx - 30.0f, x1 = c[0] + race_layout::kMenuDx + k * tw + 30.0f;
    const float yc = c[1] + race_layout::kMenuDy + extra_dy + (sel ? race_layout::kMenuFocusDy : 0.0f);
    l.add_hit(f.x(x0), f.y(yc - 24.0f * k), f.x(x1), f.y(yc + 24.0f * k), ui::kHitRow, slot);
  }
}

namespace {

// --- H_POST_RACE_FINISHED ----------------------------------------------

// 16b_finish_banner_orig.png: the place's text from x 95 (its node rests at
// its intro start, x -895); the black tape behind the pink is the intro's.
// Measured on the same capture: FINISHED sits 45 px lower than its rest,
// the place 20 px lower and turned ~0.9 degrees less.
constexpr float kPlaceDx = 990.0f, kPlaceDy = -16.0f, kPlaceTurn = -0.016f, kFinishedDy = 18.0f;

// Plays a root component (component 0) intro slide at `t_s` seconds, clamped cleanly
// at the slide's end. Returns true if the scene has the slide and timelines are enabled.
bool play_root_intro_slide(SceneScreen& sc, SceneTimeline& tl, std::string_view slide, double t_s) {
  const SceneDraw& sd = sc.scene();
  if (!sd.ok() || !scene_timelines_enabled() || t_s < 0.0) return false;
  tl.bind(sd.scene(), /*init_all_components=*/false);
  if (!tl.ok() || sd.scene()->bgf.find_slide(0u, slide) < 0) return false;
  if (tl.slide(0u) != slide) tl.go_to(0u, slide);
  tl.set_time(0u, float(std::clamp(t_s * 1000.0, 0.0, 10000.0)));
  tl.apply(sc.bindings());
  return true;
}

bool draw_finished(ui::List& l, const RaceHud& r, float w, float h, float opacity, bool rally = false,
                   bool rally_between_stages = false) {
  SceneScreen sc(kFinishedScene);
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  sc.bindings().fit_text = false;
  sc.bindings().opacity = opacity;
  static SceneTimeline s_fin_tl;
  const std::string_view intro_slide = (r.place == 1) ? std::string_view("1ST_IN") : std::string_view("2ND_IN");
  const bool played_intro = play_root_intro_slide(sc, s_fin_tl, intro_slide, r.screen_t);
  for (const char* n : {"ButtonBar", "Timer", "OnlineText", "OfflineText", "Tape"}) sc.hide(sc.node(n));
  const int title = sc.node("TEXT_TITLE"), pos = sc.node("TEXT_POSITION");
  const std::string fin = text_of(race_text::kFinished);
  sc.text(title, fin);
  if (title >= 0) {
    sc.at(title).dy = 7.0f;
    fit_tapes(sc, sc.node("ScreenTitle"), sd.measure(title, fin) + kTitleTapePad, kTapeBlack);
  }
  if (!played_intro) {
    if (const int st = sc.node("ScreenTitle"); st >= 0) sc.at(st).dy = kFinishedDy;
  }
  const std::string place =
      r.place <= 0 ? std::string("DNF") : upper(format1(text_of(race_text::kPlace), ordinal(r.place)));
  sc.text(pos, place);
  float pos_anim_dx = 0.0f;
  bool slide_moved_pos = false;
  if (played_intro && pos >= 0) {
    if (auto it = sc.bindings().anim.find(pos); it != sc.bindings().anim.end()) {
      pos_anim_dx = it->second.dx;
      slide_moved_pos = std::fabs(pos_anim_dx) > 1.0f || (sd.at(pos)[0] + pos_anim_dx >= 0.0f);
    }
  }
  if (pos >= 0) {
    if (!slide_moved_pos) {
      sc.at(pos).dx = kPlaceDx, sc.at(pos).dy = kPlaceDy;
      sc.at(pos).extra_angle = kPlaceTurn;
      sc.at(pos).alpha = 1.0f;
    } else if (r.screen_t >= 0.35) {
      sc.at(pos).alpha = 1.0f;
    }
  }
  const int tape2 = sc.node("Tape2");
  if (tape2 >= 0) {
    const float text_left = pos >= 0 ? (sd.at(pos)[0] + (slide_moved_pos ? pos_anim_dx : kPlaceDx)) : 85.0f;
    const float place_w = pos >= 0 ? sd.measure(pos, place) : 360.0f;
    const float tape_end = std::max(text_left + 320.0f, text_left + place_w + 56.0f);
    for (int c : sd.children_of(tape2)) {
      std::string low(sd.object_name(c));
      for (char& ch : low) ch = char(std::tolower(static_cast<unsigned char>(ch)));
      const bool tape = low.find("crisp") != std::string::npos || low.find("smudge") != std::string::npos;
      const bool dirt = low.find("dirt") != std::string::npos;
      if (tape) {
        const auto rr = sd.rect(c);
        if (tape_end <= rr[0]) {
          sc.hide(c);
        } else {
          sc.at(c).tint = kTapePink;
          sc.at(c).visible_width = std::clamp(tape_end - rr[0], 1.0f, rr[2] - rr[0]);
        }
      } else if (dirt) {
        sc.at(c).tint = kTapePink;
      }
    }
  }
  sc.draw(l, SceneScreen::frame(w, h));
  // A head-to-head's win (race_encounters.xml PlayWinCutScene): no restart,
  // results or replay in free roam.
  // interim (SPEC_QUESTIONS Q171): its help bar is not captured.
  // A Rally stage's banner (CPostRaceFinishPosition): CONTINUE,
  // RESTART only once the first Rally is completed (inferred), RACE RESULTS
  // offline, VIEW REPLAY with a replay. The engine shows A CONTINUE and
  // X RACE RESULTS (interim, Q251).
  if (opacity >= 1.0f && rally) {
    if (rally_between_stages) {
      static constexpr StringRef kStageResults{"rally", "IDS_ResultsStageTitle", 0, "STAGE RESULTS"};
      ui4::button_bar(l,
                      {{"A", text_of(race_text::kContinue)},
                       {"Y", text_of(race_text::kRestart)},
                       {"X", text_of(kStageResults)}},
                      w, h);
    } else {
      ui4::button_bar(l, {{"A", text_of(race_text::kContinue)}, {"X", text_of(race_text::kRaceResults)}}, w, h);
    }
  } else if (opacity >= 1.0f && r.head_to_head) {
    ui4::button_bar(l, {{"A", text_of(race_text::kContinue)}}, w, h);
  } else if (opacity >= 1.0f) {
    ui4::button_bar(l,
                    {{"A", text_of(race_text::kContinue)},
                     {"Y", text_of(race_text::kRestart)},
                     {"X", text_of(race_text::kRaceResults)},
                     {"B", text_of(race_text::kViewReplay)}},
                    w, h);
  }
  return true;
}

// --- H_POST_RACE_CREDITS_BREAKDOWN ----------------------------------------

// 17_results_cash_reward_orig.png (UI_LAYOUTS c): CASH REWARD's box at
// 108,151; the lines from x 148 at y 243 / 271 / 299; TOTAL at 140,390; its
// value on the pink brush from x 515, centred ~30 px above TOTAL's middle; BALANCE: in its panel at 165,492. The
// scene's groups rest at their intro starts (the stackers are not run).
constexpr float kCashTitleX = 112.0f, kCashTitleY = 192.0f, kCashTitlePad = 24.0f;
constexpr float kCashLineX = 148.0f, kCashLineY = 262.0f, kCashLinePitch = 28.0f, kCashLinePad = 12.0f;
// Each breakdown label sits on its tilted dark brushstroke tape (r10_h00303 / r10_h00306).
// Breakdown item tapes use a 0.65 vertical UV crop inside their 68 px quad, so
// lifting the tape by kCashLineTapeDy centres the brushstroke behind each line.
constexpr uint32_t kCashLabelTape = kTapeBlack;
constexpr float kCashLineTapeDy = -30.0f;
constexpr float kCashValuePad = 18.0f;
constexpr float kCashValueGap = 14.0f;
// The values sit ~7 px above their labels' middles (0 Cr against FINISHED 5TH).
constexpr float kCashValueDy = -7.0f;
constexpr float kTotalX = 140.0f, kTotalY = 414.0f, kTotalPad = 28.0f;
constexpr float kTotalValueX = 515.0f, kTotalValueY = 382.0f;
constexpr float kBalanceX = 165.0f, kBalanceY = 516.0f, kBalancePad = 8.0f;

// Puts a tape model (cropped from its left) behind a text whose anchor is at
// (x, y), `tw` wide at font size `size`: the tapes' rest positions belong to
// the screen's intro (its stackers are not run).
void tape_at(SceneScreen& sc, int tape, float x, float y, float tw, float size, float pad, uint32_t tint) {
  if (tape < 0) return;
  const auto r = sc.scene().rect(tape);
  sc.at(tape).dx = (x - pad) - r[0];
  sc.at(tape).dy = (y - kTextMidAbove * size) - 0.5f * (r[1] + r[3]);
  sc.at(tape).visible_width = tw + 2.0f * pad;
  sc.at(tape).tint = tint;
}

// Moves a text node's anchor to (x, y).
void text_at(SceneScreen& sc, int node, float x, float y) {
  if (node < 0) return;
  const auto a = sc.scene().at(node);
  sc.at(node).dx = x - a[0];
  sc.at(node).dy = y - a[1];
}

// A text with its tapes (the group's crisp/smudge models) behind it; the
// group's dirt is hidden (its place is the intro's).
// The texts go over their tapes (the scene draws a group's text first):
// each is drawn after the scene.
struct LateText {
  int node;
  std::string s;
  float dx, dy;
  uint32_t colour;
};

void tape_text(SceneScreen& sc, std::vector<LateText>& late, int group, int text, const std::string& s, float x, float y,
               float size, float pad, uint32_t tint, uint32_t colour = kWhite, float tape_dy = 0.0f) {
  const SceneDraw& sd = sc.scene();
  if (group < 0 || text < 0) return;
  const auto a = sd.at(text);
  late.push_back({text, s, x - a[0], y - a[1], colour});
  const float tw = sd.measure(text, s);
  for (int c : sd.children_of(group)) {
    std::string low(sd.object_name(c));
    for (char& ch : low) ch = char(std::tolower(static_cast<unsigned char>(ch)));
    if (low.find("crisp") != std::string::npos || low.find("smudge") != std::string::npos)
      tape_at(sc, c, x, y + tape_dy, tw, size, pad, tint);
    else if (low.find("dirt") != std::string::npos)
      sc.hide(c);
  }
}

bool draw_cash(ui::List& l, const RaceHud& r, float w, float h) {
  // The banner goes out first (~60 frames after A).
  if (r.screen_t < race_flow::timing::kBannerOut)
    return draw_finished(l, r, w, h, 1.0f - ease(r.screen_t, race_flow::timing::kBannerOut));
  const double t = r.screen_t - race_flow::timing::kBannerOut;
  SceneScreen sc(kCashScene);
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  sc.bindings().fit_text = false;
  sc.hide(sc.node("ButtonBar"));
  const int tg = sc.node("RotationHelper/ScreenTitle");
  std::vector<LateText> late;
  tape_text(sc, late, tg, child(sd, tg, "TEXT_TITLE"), text_of(race_text::kCashReward), kCashTitleX, kCashTitleY, 38.0f,
            kCashTitlePad, kTapeBlack);
  // The lines: the finish, the mileage, the difficulty and assists bonus.
  std::vector<std::pair<std::string, std::string>> lines;
  lines.push_back({format1(text_of(race_text::kFinishedPlace), ordinal(std::max(1, r.place))), credits_text(r.base_credits)});
  // The payout's order: FINISHED, BEAT THE STAR, MILEAGE BONUS, then the
  // DIFFICULTY & ASSISTS percentage. SKILLS is an XP-screen row, not cash.
  if (r.nemesis_bonus > 0) lines.push_back({text_of(race_text::kBeatTheStar), credits_text(r.nemesis_bonus)});
  if (r.mileage_bonus > 0) lines.push_back({text_of(race_text::kMileageBonus), credits_text(r.mileage_bonus)});
  if (r.difficulty_pct > 0)
    lines.push_back({text_of(race_text::kDifficultyBonus), "+" + std::to_string(r.difficulty_pct) + "%"});
  // Progressive row reveal: item 0 appears with the title, subsequent breakdown
  // lines stagger in sequentially, followed by TOTAL and BALANCE.
  constexpr double kCashLineStagger = 0.24;
  int shown = 1;
  for (int i = 1; i < int(lines.size()); ++i) {
    if (t >= double(i) * kCashLineStagger) shown = i + 1;
  }
  for (int i = 0; i < 5; ++i) {
    const int item = sc.node("Breakdown/Item" + std::to_string(i + 1));
    if (item < 0) continue;
    if (i >= int(lines.size()) || i >= shown) {
      sc.hide(item);
      continue;
    }
    show_tree(sc, item);
    const int tt = child(sd, item, "TitleTape"), vt = child(sd, item, "ValueTape");
    const int label = child(sd, tt, "TEXT_LABEL"), value = child(sd, vt, "TEXT_VALUE");
    const float y = kCashLineY + kCashLinePitch * float(i);
    const auto& [ls, vs] = lines[size_t(i)];
    tape_text(sc, late, tt, label, ls, kCashLineX, y, 20.0f, kCashLinePad, kCashLabelTape, kWhite, kCashLineTapeDy);
    const float lw = label >= 0 ? sd.measure(label, ls) : 0.0f;
    tape_text(sc, late, vt, value, vs, kCashLineX + lw + kCashValueGap, y + kCashValueDy, 22.0f, kCashValuePad, kTapePink,
              kWhite, kCashLineTapeDy);
  }
  // Total appears after the final breakdown line, then Balance shortly after.
  const double total_t = std::max(race_flow::timing::kCashLines, double(lines.size()) * kCashLineStagger + 0.14);
  const double balance_t = total_t + 0.20;
  const int total = sc.node("TotalAlign"), balance = sc.node("Balance");
  if (t < total_t) {
    sc.hide(total);
    sc.hide(balance);
  } else {
    const int ttl = sc.node("Total/Title"), vg = sc.node("Total/Value/Value");
    // Rolling credit count-up over 0.65 s so TOTAL and BALANCE count up smoothly.
    constexpr double kCashRollDuration = 0.65;
    const double roll_u = ease(t - total_t, kCashRollDuration);
    const int64_t shown_credits =
        r.credits > 0 ? std::clamp<int64_t>(std::llround(double(r.credits) * roll_u), 0, r.credits) : r.credits;
    // TEXT_WINNING is top-aligned (valign=0), so offset its tape down +38 px to center on the 66 px glyphs.
    tape_text(sc, late, ttl, child(sd, ttl, "TEXT_WINNING"), text_of(race_text::kTotal), kTotalX, kTotalY, 66.0f,
              kTotalPad, kTapeBlack, kWhite, 38.0f);
    tape_text(sc, late, vg, child(sd, vg, "TEXT_WINNING"), credits_text(shown_credits), kTotalValueX, kTotalValueY, 66.0f,
              kTotalPad, kTapePink, kWhite, 38.0f);
    const int bt = sc.node("TEXT_BALANCE_TITLE"), bv = sc.node("TEXT_BALANCE");
    if (t >= balance_t && r.balance >= 0 && bt >= 0 && bv >= 0) {
      const double bal_u = ease(t - balance_t, kCashRollDuration);
      const int64_t bal_before = std::max<int64_t>(0, r.balance - std::max<int64_t>(0, r.credits));
      const int64_t shown_balance =
          bal_before + std::llround(double(r.balance - bal_before) * bal_u);
      const std::string btxt = text_of(race_text::kBalance), bval = credits_text(shown_balance);
      sc.text(bt, btxt);
      sc.text(bv, bval);
      text_at(sc, bt, kBalanceX, kBalanceY);
      const float bw = sd.measure(bt, btxt);
      text_at(sc, bv, kBalanceX + bw + 6.0f, kBalanceY);
      sc.at(bt).tint = kInk;
      sc.at(bv).tint = kInk;
      for (int c : sd.children_of(balance)) {
        const std::string_view nm = sd.object_name(c);
        if (nm == "Pill")
          tape_at(sc, c, kBalanceX, kBalanceY, bw + 6.0f + sd.measure(bv, bval), 18.0f, kBalancePad, kPanelGrey);
        else if (nm != "TEXT_BALANCE" && nm != "TEXT_BALANCE_TITLE")
          sc.hide(c);
      }
    } else {
      sc.hide(balance);
    }
  }
  const SceneFrame f = SceneScreen::frame(w, h);
  sc.draw(l, f);
  for (const auto& lt : late) sd.text(l, f, lt.node, lt.s, lt.colour, lt.dx, lt.dy, false);
  return true;
}
// --- PRE_AND_POST_RACE: the rival callout ---------------------------------

// 14_rival_intro_orig.png: Beat <name> on the big black tape (NemesisTape)
// from x 80, its middle at y 517, the tape ending ~25 px past it; under it
// REWARD (NemesisName's title) from x 80 at y 587 and the reward on the pink
// tape (NemesisName/Group) after it. The groups rest at their intro starts
// (NemesisTape off-screen left), so they are placed here.
constexpr float kRivalX = 80.0f, kRivalNameMidY = 517.0f, kRivalRewardMidY = 587.0f;
constexpr float kRivalTapeEnd = 25.0f, kRivalRewardGap = 26.0f, kRivalRewardPad = 14.0f;

bool is_tape(const SceneDraw& sd, int node) {
  std::string low(sd.object_name(node));
  for (char& ch : low) ch = char(std::tolower(static_cast<unsigned char>(ch)));
  return low.find("crisp") != std::string::npos || low.find("smudge") != std::string::npos;
}

bool draw_rival_intro(ui::List& l, const RaceHud& r, float w, float h) {
  SceneScreen sc(kRaceTitleScene);
  if (!sc.ok()) return false;
  // nemesis_show's UI trigger: the callout from 0.8 s for 10 s.
  if (r.screen_t < race_flow::timing::kRivalUiAt ||
      r.screen_t >= race_flow::timing::kRivalUiAt + race_flow::timing::kRivalUiFor)
    return true;
  const SceneDraw& sd = sc.scene();
  sc.bindings().fit_text = false;
  for (const char* n : {"Winnings", "ButtonBar", "FreeRoam", "Layer2", "TitleGroup"}) sc.hide(sc.node(n));
  std::vector<LateText> late;
  // Beat <name>: the scene draws this tape over its text, so the text goes
  // after the scene.
  const int big = sc.node("NemesisTape"), name = sc.node("TEXT_NEMESIS_NAME");
  if (big >= 0 && name >= 0) {
    const std::string beat = format1(text_of(race_text::kBeat), r.rival_name);
    const auto a = sd.at(name);
    const float cap_h = sd.style(name, SceneFrame{}, kWhite).size;
    const float dx = kRivalX - a[0], dy = kRivalNameMidY - a[1];
    sc.at(big).dx = dx;
    sc.at(big).dy = dy;
    // TEXT_NEMESIS_NAME is top-aligned (text_valign == 0), so lift by -0.55 * cap_h
    // to center "Beat <Rival>" cleanly inside NemesisTape above the REWARD line.
    late.push_back({name, beat, dx, dy - 0.55f * cap_h, kWhite});
    const float end = kRivalX + sd.measure(name, beat) + kRivalTapeEnd;
    for (int c : sd.children_of(big)) {
      if (!is_tape(sd, c)) continue;
      const auto tc = sd.at(c);
      const float ang = sd.angle(c);
      // Compute the tape's centerline y at x = a[0] (the text start) so the tape
      // centers cleanly on kRivalNameMidY without any bottom-hugging drift.
      const float tape_y_at_text = tc[1] + (tc[0] - a[0]) * std::sin(ang);
      sc.at(c).tint = kTapeBlack;
      sc.at(c).visible_width = end - (sd.rect(c)[0] + dx);
      sc.at(c).dy = kRivalNameMidY - (tape_y_at_text + dy);
    }
  }
  // REWARD, then the reward on its pink tape.
  const int line = sc.node("NemesisName"), title = sc.node("TEXT_BONUS_TITLE"), bonus = sc.node("TEXT_BONUS");
  const int group = sc.node("NemesisName/Group");
  // No BEAT THE STAR (a headline race's star pays none): no REWARD line.
  if (r.rival_reward <= 0) sc.hide(line);
  if (line >= 0 && title >= 0 && r.rival_reward > 0) {
    const std::string rw = text_of(race_text::kReward);
    const auto a = sd.at(title);
    // TEXT_BONUS_TITLE (valign == 1) already sits on Crisp/Smudge's centerline in the BSG.
    const float dx = kRivalX - a[0], dy = kRivalRewardMidY - a[1];
    sc.at(line).dx = dx;
    sc.at(line).dy = dy;
    sc.text(title, rw);
    const float tw = sd.measure(title, rw);
    fit_tapes(sc, line, tw + kTitleTapePad, kTapeBlack);
    if (const int dirt = child(sd, line, "dirt"); dirt >= 0) sc.hide(dirt);
    // interim (SPEC_QUESTIONS Q99): the sheen, uncropped, runs past the tape.
    if (const int sp = sc.node("NemesisName/Crisp/specular"); sp >= 0) sc.hide(sp);
    if (group >= 0 && bonus >= 0) {
      const std::string reward = credits_text(r.rival_reward);
      const auto b = sd.at(bonus);
      const float x = kRivalX + tw + kRivalRewardGap;
      // Follow REWARD's +3 deg baseline so localized REWARD strings stay colinear.
      const float reward_val_y = kRivalRewardMidY - (x - kRivalX) * std::tan(sd.angle(title));
      // The group moves with the line; TEXT_BONUS (valign == 1) shares Crisp_2/Smudge_2's
      // centerline in the BSG, so moving the group and cropping the tapes keeps them dead-centered.
      const float gdx = x - (b[0] + dx), gdy = reward_val_y - (b[1] + dy);
      sc.at(group).dx = gdx;
      sc.at(group).dy = gdy;
      sc.text(bonus, reward);
      const float rw_val = sd.measure(bonus, reward);
      for (int c : sd.children_of(group)) {
        if (is_tape(sd, c)) {
          const auto rr = sd.rect(c);
          const float cdx = (b[0] - kRivalRewardPad) - rr[0];
          sc.at(c).dx = cdx;
          sc.at(c).dy = -cdx * std::tan(sd.angle(c));
          sc.at(c).visible_width = rw_val + 2.0f * kRivalRewardPad;
          sc.at(c).tint = kTapePink;
        } else if (std::string_view(sd.object_name(c)).find("dirt") != std::string_view::npos) {
          sc.hide(c);
        }
      }
    }
  }
  const SceneFrame f = SceneScreen::frame(w, h);
  sc.draw(l, f);
  for (const auto& lt : late) sd.text(l, f, lt.node, lt.s, lt.colour, lt.dx, lt.dy, false);
  return true;
}

// --- H_RACE_ENCOUNTER ------------------------------------------------------

// A head-to-head's intro (CShowRaceEncounterIntroScreen): the rival's name,
// the car's make, its name and class, then REWARD and the reward on pink.
// interim (SPEC_QUESTIONS Q171): no capture; the scene's own rects, the
// tapes cut to their texts, and the reward lines (alpha 0 at rest, brought
// in by the intro) shown at their rects.
bool draw_encounter_intro(ui::List& l, const RaceHud& r, float w, float h) {
  SceneScreen sc(kEncounterScene);
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  sc.bindings().fit_text = false;
  auto line = [&](const char* group, const char* text, const std::string& s, uint32_t tint) {
    const int g = sc.node(group), t = sc.node(text);
    if (s.empty() || g < 0 || t < 0) {
      sc.hide(g);
      return;
    }
    show_tree(sc, g);
    sc.text(t, s);
    fit_tapes(sc, g, sd.measure(t, s) + kTitleTapePad, tint);
  };
  line("Name", "TEXT_NAME", r.rival_name, kTapeBlack);
  line("Manufacturer", "TEXT_CARMAKE", upper(r.encounter_make), kTapeBlack);
  if (const int car = sc.node("TEXT_CAR_NAME"); car >= 0) sc.text(car, r.encounter_car);
  if (!r.encounter_class.empty()) {
    const int pi = sc.node("TEXT_PI");
    sc.text(pi, std::to_string(r.encounter_pi));
    if (pi >= 0) sc.at(pi).tint = kInk;
    if (const int cls = sc.node("CLASS_A"); cls >= 0) sc.at(cls).texture = "PICLASS/CLASS_" + upper(r.encounter_class);
  } else {
    sc.hide(sc.node("CLASS_SM"));
  }
  if (r.rival_reward > 0) {
    line("Reward", "TEXT_REWARD", text_of(race_text::kReward), kTapeBlack);
    line("Credits", "TEXT_CREDITS", credits_text(r.rival_reward), kTapePink);
  } else {
    sc.hide(sc.node("Reward"));
    sc.hide(sc.node("Credits"));
  }
  sc.draw(l, SceneScreen::frame(w, h));
  return true;
}

// --- H_POST_RACE_CAREER_POINTS ----------------------------------------------

// interim (SPEC_QUESTIONS Q96): the points screen's scene rests fully
// transparent (its intro is a state timeline). The engine shows its title,
// the main tape (the points earned) and the wristband bar at the measured
// rects of UI_LAYOUTS c (POINTS EARNED at 103,160; the bar under it); the
// wristband art and the COLLECT panel's packing are not reproduced.
constexpr float kPointsTitleY = 168.0f;

// A wristband reached (points_collect_first30d_orig.png, the recomp at
// rest): POINTS EARNED, the new band's large wristband on the dark tape
// (ink 95,222-454,361), COLLECT IT FROM RACE CENTRAL on the light pill
// under it (100,355-440,395), and PLEASE WAIT with the spinner bottom left
// (60,638-227,687) in place of the help bar; no points tape and no bar.
// The page moves on by itself (race_flow::timing::kPointsCollect).
constexpr float kCollectBandX = 274.5f, kCollectBandY = 291.5f;  // the ink's middle
constexpr float kCollectBandStretchY = 0.86f;                    // 230 tall in the scene, ~198 with margins
constexpr float kCollectPillX = 100.0f, kCollectPillY = 375.0f;  // the pill's left and middle

std::string band_xl_texture(const std::string& band_name) {
  std::string colour = upper(band_name.substr(0, band_name.find(' ')));
  if (colour.empty()) return {};
  return "WRISTBANDS/" + colour + (colour == "PLATINUM" ? "" : "XL");
}

std::string band_large_texture(const std::string& band_name) {
  std::string colour = upper(band_name.substr(0, band_name.find(' ')));
  if (colour.empty()) return {};
  return "WRISTBANDS/" + colour + (colour == "PLATINUM" ? "" : "LARGE");
}

// Retail POINTS_IN slide-in curve: slides in from off-left (-700 px) with a
// brief +20 px overshoot and settles smoothly to 0.
float points_slide_x(double t, double t0, double t1) {
  if (t <= t0) return -760.0f;
  if (t >= t1) return 0.0f;
  const double u = (t - t0) / std::max(1e-4, t1 - t0);
  if (u < 0.85) {
    const double s = u / 0.85;
    const double e = 1.0 - (1.0 - s) * (1.0 - s) * (1.0 - s);
    return float(-760.0 + 780.0 * e);
  }
  const double s = (u - 0.85) / 0.15;
  return float(20.0 * (1.0 - s));
}

bool draw_points_collect(ui::List& l, SceneScreen& sc, const RaceHud& r, float w, float h, double collect_t,
                         bool rally_mode = false, bool rally_champion = false,
                         const std::string& rally_unlocked_title = {}) {
  const SceneDraw& sd = sc.scene();
  sc.hide(sc.node("MainTape"));
  sc.hide(sc.node("LevelBar"));
  show_tree(sc, sc.node("LargeTape"));
  const int car = sc.node("CarName");
  show_tree(sc, car);
  for (const char* n : {"Next_Wrsitband", "CollectTape", "RaceIcon"}) sc.hide(child(sd, sc.node("CollectWristband"), n));
  const std::string& unlock_band = !r.band_unlocked_name.empty() ? r.band_unlocked_name : r.band_name;
  if (const int tgroup = sc.node("RotationHelper/Title"); tgroup >= 0) {
    sc.show(tgroup);
    const int title = child(sd, tgroup, "TEXT_TITLE");
    const std::string ul =
        rally_mode ? (rally_champion ? std::string("HORIZON RALLY CHAMPION!") : std::string("NEW EVENT UNLOCKED"))
                   : text_of(race_text::kWristbandUnlocked);
    sc.text(title, ul);
    if (title >= 0) {
      sc.at(title).dy = 21.0f;
      fit_tapes(sc, tgroup, sd.measure(title, ul) + kTitleTapePad, kTapeBlack);
    }
  }
  if (const int band = sc.node("WristbandLarge"); band >= 0) {
    place_at(sc, band, kCollectBandX, kCollectBandY);
    sc.at(band).stretch_y = kCollectBandStretchY;
    // Retail celebratory damped wobble (+2 -> -3 -> +3 -> 0 deg over 0.9s).
    if (collect_t < 0.95) {
      const float env = float(std::exp(-collect_t * 3.2));
      sc.at(band).extra_angle = 0.052f * env * std::sin(float(collect_t * 14.0));
    }
    if (rally_mode) {
      sc.at(band).texture = rally_champion ? "WRISTBANDS/RALLYCHAMPIONICON" : "WRISTBANDS/RALLYFINALEVENT";
    } else if (const std::string tex = band_xl_texture(unlock_band); !tex.empty()) {
      sc.at(band).texture = tex;
    }
  }
  const int xp = child(sd, car, "XPRemainingText");
  const int text = child(sd, xp, "TEXT_COLLECT"), pill = child(sd, xp, "Pill");
  const std::string collect =
      rally_mode ? (!rally_unlocked_title.empty()
                        ? upper(rally_unlocked_title)
                        : (rally_champion ? std::string("HORIZON RALLY CHAMPION") : std::string("HORIZON RALLY FINAL")))
                 : text_of(race_text::kCollectIt);
  sc.text(text, collect);
  if (xp >= 0 && pill >= 0 && text >= 0) {
    const auto pr = sd.rect(pill);
    sc.at(xp).dx = kCollectPillX - pr[0];
    sc.at(xp).dy = kCollectPillY - 0.5f * (pr[1] + pr[3]);
    const float theta = sd.angle(pill);
    const float ct = std::cos(theta), st = std::sin(theta);
    const float tw = sd.measure(text, collect);
    const float full_w = pr[2] - pr[0];
    const float vis_w = std::clamp(tw + 28.0f, 140.0f, full_w);
    sc.at(pill).visible_width = vis_w;
    // Place right-aligned TEXT_COLLECT along the pill's 3-degree slope (14 px inside left edge).
    const auto pa = sd.at(pill);
    const auto ta = sd.at(text);
    const float s = -0.5f * full_w + 14.0f + tw;
    sc.at(text).dx = (pa[0] + s * ct) - ta[0];
    sc.at(text).dy = (pa[1] - s * st) - ta[1];
  }
  for (const char* n : {"Crisp_Tape", "Smudge_Tape", "dirt"}) sc.hide(child(sd, xp, n));
  const SceneFrame f = SceneScreen::frame(w, h);
  // The wristband over the dark tape (the scene's order puts the tape on
  // top, which leaves the band dim; the capture shows it bright).
  const int band = sc.node("WristbandLarge");
  sc.hide(band);
  sc.draw(l, f);
  if (band >= 0) {
    sc.show(band);
    sc.draw(l, f, band);
  }
  // PLEASE WAIT bottom left, the spinner before it.
  std::array<float, 4> uv{};
  if (ui_texture("COMMON/LOADSPINNER", uv))
    l.image_rotated(f.x(82.0f), f.y(662.0f), 20.0f * f.s, 20.0f * f.s,
                    float(std::fmod(r.screen_t * 6.2831853, 6.2831853)), uv, ui4::kWhite);
  l.text(f.x(112.0f), f.y(653.0f), text_of(race_text::kPleaseWait), ui4::style(ui::Font::kE, 18.0f * f.s, ui4::kWhite));
  return true;
}

bool draw_points(ui::List& l, const RaceHud& r, float w, float h, std::string_view scene = kPointsScene,
                 const std::string* to_next = nullptr, bool rally_champion = false,
                 const std::string& rally_unlocked_title = {}) {
  SceneScreen sc(scene);
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  sc.bindings().fit_text = false;
  sc.hide(sc.node("ButtonBar"));
  // Show ONLY the 0-alpha top wrappers (not recursive show_tree) so every child
  // keeps its authored BSG opacity (FillBar2=0.75, Shadow=0.20, Glow=0.38, etc.).
  sc.show(sc.node("RotationHelper"));
  for (const char* n : {"LargeTape", "CarName"}) sc.hide(sc.node(n));

  // Retail POINTS_IN intro slide-in (Title 0.20..0.50s, MainTape 0.35..0.65s, LevelBar 0.65..0.95s)
  // followed by the smooth bar fill (0.95..2.20s).
  constexpr double kPointsFillDelay = 0.95;
  constexpr double kPointsFillDuration = 1.25;
  constexpr double kCollectAfterFill = kPointsFillDelay + kPointsFillDuration + 0.15;
  const bool is_rally_scene = (scene == kRallyPointsScene);
  const bool allow_collect = (!to_next || is_rally_scene);
  const bool freshly_crossed = (r.band_up && allow_collect && r.band_hi > 0 && r.band_before < r.band_hi &&
                                r.band_after >= r.band_hi);
  const bool already_pending = (r.band_up && allow_collect && !freshly_crossed);
  if (already_pending || (freshly_crossed && r.screen_t >= kCollectAfterFill)) {
    const double ct = freshly_crossed ? std::max(0.0, r.screen_t - kCollectAfterFill) : r.screen_t;
    return draw_points_collect(l, sc, r, w, h, ct, is_rally_scene, rally_champion, rally_unlocked_title);
  }

  // Title ("POINTS EARNED"): BSG TEXT_TITLE (size=42, valign=0) sits 21 px above Crisp_Tape
  // center; shift TEXT_TITLE down by +21 px so text sits dead-center inside its black tape.
  const int tgroup = sc.node("RotationHelper/Title");
  const int title = child(sd, tgroup, "TEXT_TITLE");
  const std::string pe = text_of(race_text::kPointsEarned);
  sc.text(title, pe);
  if (tgroup >= 0 && title >= 0) {
    sc.show(tgroup);
    sc.at(tgroup).dx = points_slide_x(r.screen_t, 0.20, 0.50);
    sc.at(tgroup).dy = 18.0f;
    sc.at(title).dy = 21.0f;
    fit_tapes(sc, tgroup, sd.measure(title, pe) + kTitleTapePad, kTapeBlack);
  }

  // Retail 2-tape MainTape: charcoal black left tape ("1ST PLACE") + hot pink
  // right tape ("100 POINTS") packed cleanly along MainTape's +3-degree slope.
  const int earned = std::max(0, r.band_after - std::max(0, r.band_before));
  const int main = sc.node("MainTape");
  const int main_title = child(sd, main, "TEXT_TITLE");
  const int main_pts = child(sd, main, "TEXT_MAIN");
  const std::string left_str =
      r.place > 0 ? upper(format1(text_of(race_text::kPlace), ordinal(r.place))) : pe;
  const std::string right_str =
      upper(format1(text_of(earned == 1 ? race_text::kPointN : race_text::kPointsN), std::to_string(earned)));
  sc.text(main_title, left_str);
  sc.text(main_pts, right_str);
  if (main >= 0) {
    sc.at(main).dx = points_slide_x(r.screen_t, 0.35, 0.65);
    const int c1 = child(sd, main, "CrispTapeBig01");
    const int s1 = child(sd, main, "SmudgeTapeBig01");
    const int d1 = child(sd, main, "dirt1");
    const int c2 = child(sd, main, "CrispTapeBig02");
    const int s2 = child(sd, main, "SmudgeTapeBig02");
    const int d2 = child(sd, main, "dirt2");
    const float theta = c1 >= 0 ? sd.angle(c1) : 0.05236f;
    const float ct = std::cos(theta), st = std::sin(theta);
    float left_end_x = 320.0f;
    if (main_title >= 0) {
      const float tw1 = sd.measure(main_title, left_str);
      left_end_x = sd.at(main_title)[0] + tw1 + 36.0f;
      for (int n : {c1, s1, d1}) {
        if (n < 0) continue;
        const auto rr = sd.rect(n);
        sc.at(n).tint = kTapeBlack;
        sc.at(n).visible_width = std::clamp(left_end_x - rr[0], 1.0f, rr[2] - rr[0]);
      }
    }
    if (main_pts >= 0 && c2 >= 0) {
      const float tw2 = sd.measure(main_pts, right_str);
      const float want_c2_left = left_end_x + 10.0f;
      const float shift_s = (want_c2_left - sd.rect(c2)[0]) / std::max(0.5f, ct);
      const float dx2 = shift_s * ct;
      const float dy2 = -shift_s * st;
      // TEXT_MAIN has size=66, valign=0 -> add +33 px vertical centering.
      sc.at(main_pts).dx = dx2;
      sc.at(main_pts).dy = dy2 + 33.0f;
      const float vis2 = tw2 + 64.0f;
      for (int n : {c2, s2, d2}) {
        if (n < 0) continue;
        const auto rr = sd.rect(n);
        sc.at(n).dx = dx2;
        sc.at(n).dy = dy2;
        sc.at(n).tint = kTapePink;
        sc.at(n).visible_width = std::clamp(vis2, 1.0f, rr[2] - rr[0]);
      }
    }
  }

  const int level_bar = sc.node("LevelBar");
  sc.show(level_bar);
  if (level_bar >= 0) sc.at(level_bar).dx = points_slide_x(r.screen_t, 0.65, 0.95);

  // Close the 73 px BGF pivot shift on BackgroundBar/Middle along its +3-deg axis,
  // and hide MiddleSHADOW (BSG baked Middle & MiddleSHADOW at equal Z=-5 so MiddleSHADOW
  // otherwise draws on top of Middle and creates a seam against Left/Right at Z=-6).
  if (const int bg_bar = sc.node("LevelBar/BackgroundBar"); bg_bar >= 0) {
    const int mid_bar = child(sd, bg_bar, "Middle");
    const int mid_sh = child(sd, bg_bar, "MiddleSHADOW");
    if (mid_bar >= 0) {
      const float ang = sd.angle(mid_bar);
      sc.at(mid_bar).dx = -73.0f * std::cos(ang);
      sc.at(mid_bar).dy = +73.0f * std::sin(ang);
    }
    sc.hide(mid_sh);
  }

  // Animate wristband FillBar smoothly from previous points to new points over r.screen_t.
  const double raw_u = std::clamp((r.screen_t - kPointsFillDelay) / kPointsFillDuration, 0.0, 1.0);
  const float fill_u = float(raw_u * raw_u * (3.0 - 2.0 * raw_u));
  const int target_pts = (freshly_crossed && r.band_hi > 0) ? r.band_hi : std::max(0, r.band_after);
  const double anim_pts =
      r.band_before >= 0 ? (double(r.band_before) + double(target_pts - r.band_before) * double(fill_u))
                         : double(target_pts);
  const bool is_headline_goal = (!to_next && ((r.band_hi < 0 && r.band_next.empty()) || r.band_next == "FINALE"));
  std::string rem_str =
      to_next ? *to_next
              : (r.band_hi < 0 && r.band_after >= 0 ? thousands(int64_t(std::llround(anim_pts))) + " PTS" : "");
  if (!to_next && r.band_hi > 0) {
    const int left = std::max(0, r.band_hi - int(std::lround(anim_pts)));
    rem_str = format1(text_of(left == 1 ? race_text::kPointToNext : race_text::kPointsToNext), std::to_string(left));
  }
  int xp_rem = sc.node("LevelBar/XPRemainingText");
  if (xp_rem < 0) xp_rem = sc.node("XPRemainingText");
  const int rem_txt = (xp_rem >= 0) ? child(sd, xp_rem, "TEXT_POINTS_TO_NEXT") : sc.node("TEXT_POINTS_TO_NEXT");
  const bool draw_rem_over_bar = (scene == kRallyPointsScene && !rem_str.empty() && xp_rem >= 0);
  if (!rem_str.empty()) {
    sc.text(rem_txt, rem_str);
    sc.show(rem_txt);
    // Retail BGF XPRemainingText offset under MainGroup (+187.8, +30.2 for clean
    // shadow clearance) + exact 3-degree slope alignment of Pill behind right-aligned text.
    if (xp_rem >= 0) {
      sc.show(xp_rem);
      sc.at(xp_rem).dx = 187.8f;
      sc.at(xp_rem).dy = 30.2f;
      // Ensure Rally points-to-final line always sits visibly below the progress bar.
      if (scene == kRallyPointsScene && rem_txt >= 0) {
        const int fb_ref = sc.node("FillBar");
        if (fb_ref >= 0) {
          const float bar_bottom = sd.rect(fb_ref)[3];
          const float cur_y = sd.at(rem_txt)[1] + sc.at(xp_rem).dy;
          if (cur_y < bar_bottom + 18.0f) {
            sc.at(xp_rem).dy += (bar_bottom + 24.0f - cur_y);
          }
        }
      }
      const int rem_pill = child(sd, xp_rem, "Pill");
      if (rem_pill >= 0) sc.show(rem_pill);
      if (rem_txt >= 0 && rem_pill >= 0) {
        const float theta = sd.angle(rem_pill);
        const float ct = std::cos(theta), st = std::sin(theta);
        const float tw = sd.measure(rem_txt, rem_str);
        constexpr float kPad = 14.0f;
        const float full_w = sd.rect(rem_pill)[2] - sd.rect(rem_pill)[0];
        const float vis_w = std::clamp(tw + 2.0f * kPad, 140.0f, full_w);
        const auto ta = sd.at(rem_txt);
        const auto pa = sd.at(rem_pill);
        const float s = 0.5f * full_w - tw - kPad;
        sc.at(rem_pill).dx = (ta[0] + s * ct) - pa[0];
        sc.at(rem_pill).dy = (ta[1] - s * st) - pa[1];
        sc.at(rem_pill).visible_width = vis_w;
      }
    } else if (scene == kRallyPointsScene && rem_txt >= 0) {
      const int fb_ref = sc.node("FillBar");
      if (fb_ref >= 0) {
        const float bar_bottom = sd.rect(fb_ref)[3];
        if (sd.at(rem_txt)[1] < bar_bottom + 18.0f) {
          sc.at(rem_txt).dy = (bar_bottom + 24.0f) - sd.at(rem_txt)[1];
        }
      }
    }
  } else {
    sc.hide(xp_rem);
    if (xp_rem < 0) sc.hide(rem_txt);
  }

  // Use 2:1 WRISTBANDS/<COLOR>LARGE textures matching the 179.2x89.6 quads (fixes 2x stretch & right gap).
  if (!r.band_name.empty())
    if (const int wc = sc.node("WristbandCurrent/Rectangle"); wc >= 0)
      sc.at(wc).texture = band_large_texture(r.band_name);
  if (is_rally_scene) {
    sc.hide(sc.node("NextReward/Wristband"));
    int hl = sc.node("NextReward/HeadlineEvent");
    if (hl < 0) hl = sc.node("HeadlineEvent");
    if (hl >= 0) {
      sc.show(hl);
      sc.at(hl).texture = rally_champion ? "WRISTBANDS/RALLYCHAMPIONICON" : "WRISTBANDS/RALLYFINALEVENT";
    }
  } else if (is_headline_goal) {
    sc.hide(sc.node("NextReward/Wristband"));
    sc.show(sc.node("HeadlineEvent"));
  } else {
    sc.hide(sc.node("HeadlineEvent"));
    if (!r.band_next.empty())
      if (const int wn = sc.node("NextReward/Wristband"); wn >= 0)
        sc.at(wn).texture = band_large_texture(r.band_next);
  }

  // Animated progress fill: FillBar is solid wristband color (non-additive);
  // FillBar2 is the untinted white additive SHORTGRADIENT leading-edge sheen.
  float frac = 0.0f;
  if (r.band_hi > r.band_lo) frac = float(anim_pts - double(r.band_lo)) / float(r.band_hi - r.band_lo);
  else if (is_headline_goal) frac = 1.0f;
  frac = std::clamp(frac, 0.0f, 1.0f);
  const uint32_t band_tint = r.band_name.empty() ? ui4::kYellow : ui4::wristband_colour(r.band_name);
  const int fb1 = sc.node("FillBar");
  const int fb2 = sc.node("FillBar2");
  if (fb1 >= 0) {
    sc.at(fb1).visible_width = std::max(1.0f, (sd.rect(fb1)[2] - sd.rect(fb1)[0]) * frac);
    sc.at(fb1).tint = band_tint;
  }
  if (fb2 >= 0) {
    sc.at(fb2).visible_width = std::max(1.0f, (sd.rect(fb2)[2] - sd.rect(fb2)[0]) * frac);
    // Keep authored white additive sheen (do NOT double-tint to band_tint).
    if (frac <= 0.01f) sc.hide(fb2);
  }

  // Leading-edge tip Shadow and GlowMover riding along the +3-deg progress bar.
  const float bar_ang = fb1 >= 0 ? sd.angle(fb1) : 0.05236f;
  const float bct = std::cos(bar_ang), bst = std::sin(bar_ang);
  const int prog_shadow = sc.node("ProgressBarGroup/Shadow");
  if (prog_shadow >= 0) {
    if (frac <= 0.01f) {
      sc.hide(prog_shadow);
    } else {
      sc.at(prog_shadow).dx = 653.0f * frac * bct;
      sc.at(prog_shadow).dy = -653.0f * frac * bst;
    }
  }
  const int glow_mover = sc.node("GlowMover");
  if (glow_mover >= 0) {
    const int glow_flash = child(sd, glow_mover, "GlowFlash");
    const double post_fill = r.screen_t - (kPointsFillDelay + kPointsFillDuration);
    const bool filling = (raw_u > 0.0 && raw_u < 1.0 && frac > 0.01f);
    const bool fading = (raw_u >= 1.0 && post_fill >= 0.0 && post_fill < 0.22 && frac > 0.01f);
    if (filling || fading) {
      const float galpha = fading ? float(1.0 - post_fill / 0.22)
                                  : (0.72f + 0.28f * std::sin(float(r.screen_t * 31.4159)));
      sc.show(glow_mover);
      if (glow_flash >= 0) sc.at(glow_flash).alpha = std::clamp(galpha, 0.0f, 1.0f);
      sc.at(glow_mover).dx = 654.0f * frac * bct;
      sc.at(glow_mover).dy = -654.0f * frac * bst;
    } else {
      sc.hide(glow_mover);
    }
  }

  const SceneFrame f = SceneScreen::frame(w, h);
  if (draw_rem_over_bar) {
    sc.hide(xp_rem);
    sc.draw(l, f);
    sc.show(xp_rem);
    // Propagate LevelBar's intro slide-in dx onto the separately-drawn remaining text group.
    const float bar_dx = (level_bar >= 0) ? sc.at(level_bar).dx : 0.0f;
    sc.at(xp_rem).dx += bar_dx;
    sc.draw(l, f, xp_rem);
  } else {
    sc.draw(l, f);
  }
  if (r.screen_t >= 1.0 && !freshly_crossed) ui4::button_bar(l, {{"A", text_of(race_text::kContinue)}}, w, h);
  return true;
}

// --- H_POST_RACE_WON_CAR -----------------------------------------------------

// interim (SPEC_QUESTIONS Q96): the won car's card rests at its intro start
// like the banner (TEXT_POSITION off-screen); the engine shows YOU WON A CAR!
// as the title and the car's name on the pink tape, the banner's offsets.
bool draw_won_car(ui::List& l, const RaceHud& r, float w, float h) {
  SceneScreen sc(kWonCarScene);
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  sc.bindings().fit_text = false;
  sc.hide(sc.node("ButtonBar"));
  const int title = sc.node("ScreenTitle/TEXT_TITLE"), pos = sc.node("TEXT_POSITION");
  const std::string won = text_of(race_text::kYouWonACar);
  sc.text(title, won);
  if (title >= 0) {
    sc.at(title).dy = 7.0f;
    fit_tapes(sc, sc.node("ScreenTitle"), sd.measure(title, won) + kTitleTapePad, kTapeBlack);
  }
  const std::string car_upper = upper(r.won_car_name);
  sc.text(pos, car_upper);
  float fitted_w = 0.0f;
  if (pos >= 0) {
    // Fit long car names (e.g. "FORD MUSTANG BOSS 429") inside the 1280px canvas
    // starting at x ~ 85 with a clean right margin, keeping vertical center on Tape2.
    constexpr float kWonCarMaxW = 1040.0f;
    constexpr float kWonCarBaseSize = 79.0f;
    const float raw_w = sd.measure(pos, car_upper);
    const float text_scale = raw_w > kWonCarMaxW ? std::clamp(kWonCarMaxW / raw_w, 0.35f, 1.0f) : 1.0f;
    fitted_w = raw_w * text_scale;
    sc.at(pos).dx = kPlaceDx;
    sc.at(pos).dy = kPlaceDy + 0.35f * kWonCarBaseSize * (1.0f - text_scale);
    sc.at(pos).scale = text_scale;
    sc.at(pos).extra_angle = kPlaceTurn;
    sc.at(pos).alpha = 1.0f;
  }
  const int tape2 = sc.node("Tape2");
  if (tape2 >= 0) {
    const float text_left = pos >= 0 ? (sd.at(pos)[0] + kPlaceDx) : 85.0f;
    const float tape_end = std::max(text_left + 360.0f, text_left + fitted_w + 56.0f);
    for (int c : sd.children_of(tape2)) {
      std::string low(sd.object_name(c));
      for (char& ch : low) ch = char(std::tolower(static_cast<unsigned char>(ch)));
      const bool tape = low.find("crisp") != std::string::npos || low.find("smudge") != std::string::npos;
      const bool dirt = low.find("dirt") != std::string::npos;
      if (tape) {
        const auto rr = sd.rect(c);
        if (tape_end <= rr[0]) {
          sc.hide(c);
        } else {
          sc.at(c).tint = kTapePink;
          sc.at(c).visible_width = std::clamp(tape_end - rr[0], 1.0f, rr[2] - rr[0]);
        }
      } else if (dirt) {
        sc.at(c).tint = kTapePink;
      }
    }
  }
  sc.hide(sc.node("CarName"));
  // Frame the unobstructed 3D won-car viewport cleanly between the top title tape
  // and lower car-name ribbon with subtle studio vignette bands (never obscuring the car).
  const SceneFrame f = SceneScreen::frame(w, h);
  l.fullscreen_band(0.0f, 0.0f, w, f.y(112.0f), ui::rgba(8, 10, 14, 155), ui::rgba(8, 10, 14, 0));
  l.fullscreen_band(0.0f, f.y(468.0f), w, h, ui::rgba(8, 10, 14, 0), ui::rgba(8, 10, 14, 175));
  sc.draw(l, f);
  ui4::button_bar(l, {{"A", text_of(race_text::kContinue)}}, w, h);
  return true;
}

// --- H_MESSAGE_POPUP: STAY IN CAR ----------------------------------------------

// 18_post_race_stay_in_car_orig.png: the title on its pill from x 446 (its
// middle at y 307), the message's lines under it 35 px apart (its first
// line's middle at y 338), the description panel behind them from y 318 to
// 428 (45 px under the second line), and the scene behind dimmed (its
// Background). The panel rests at its intro start (low on the screen) and
// at its full height, and the scene's text draws its lines closer than the
// capture's, so both are placed here; the panel is cut to the lines.
constexpr float kPopupDim = 0.45f;
constexpr float kPopupMessageWidth = 390.0f;
constexpr float kPopupTitleDy = 12.0f, kPopupMessageDy = 8.0f, kPopupLinePitch = 35.0f;
// The panel's mask shows the top 35% (179.2 px) of its 512 px quad at rest.
constexpr float kPopupPanelTop = 318.0f, kPopupPanelShownFrac = 0.35f;
constexpr float kPopupPanelTwoLines = 110.0f;

}  // namespace

bool draw_message_popup(ui::List& l, const std::string& title_text, const std::string& message,
                        const std::vector<ui4::Prompt>& prompts, float w, float h) {
  SceneScreen sc(kPopupScene);
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  sc.bindings().fit_text = false;
  sc.hide(sc.node("SpinnerBox"));
  sc.hide(sc.node("ButtonBar"));
  const int bg = sc.node("Background");
  if (bg >= 0) sc.hide(bg);
  // Fill the entire physical viewport (not just the 16:9 SceneFrame) so wider
  // or taller displays never show bright un-dimmed pillarbox/letterbox strips.
  l.fullscreen_backdrop(0.0f, 0.0f, w, h, ui::rgba(0, 0, 0, uint8_t(std::lround(255.0f * kPopupDim))));
  const int title = sc.node("Title"), msg = sc.node("Message");
  sc.text(title, title_text);
  if (title >= 0) {
    sc.at(title).tint = kInk;
    sc.at(title).dy = kPopupTitleDy;
  }
  // The message, a line at a time at the capture's pitch.
  std::vector<std::string> lines;
  if (msg >= 0) {
    const std::string wrapped = sc.wrap(msg, message, kPopupMessageWidth);
    size_t from = 0;
    for (size_t nl; (nl = wrapped.find('\n', from)) != std::string::npos; from = nl + 1)
      lines.push_back(wrapped.substr(from, nl - from));
    lines.push_back(wrapped.substr(from));
    sc.at(msg).dy = kPopupMessageDy;
  }
  // The panel's shown part (top 35% of the quad) squeezed about the
  // model's middle to the lines, its top at kPopupPanelTop.
  if (const int panel = sc.node("DescriptionBox/Panel"); panel >= 0) {
    const auto rc = sd.rect(panel);
    const float tall = rc[3] - rc[1], shown = tall * kPopupPanelShownFrac;
    const float want = kPopupPanelTwoLines + kPopupLinePitch * (float(std::max<size_t>(lines.size(), 1)) - 2.0f);
    const float s = shown > 1.0f ? std::clamp(want / shown, 0.1f, 1.0f) : 1.0f;
    sc.at(panel).stretch_y = s;
    sc.at(panel).dy = kPopupPanelTop - (0.5f * (rc[1] + rc[3]) - 0.5f * s * tall);
  }
  const SceneFrame f = SceneScreen::frame(w, h);
  sc.draw(l, f);
  for (size_t i = 0; i < lines.size(); ++i)
    sd.text(l, f, msg, lines[i], kWhite, 0.0f, kPopupMessageDy + kPopupLinePitch * float(i), false);
  ui4::button_bar(l, prompts, w, h);
  return true;
}

namespace {

bool draw_stay_in_car(ui::List& l, const RaceHud& r, float w, float h) {
  return draw_message_popup(l, text_of(race_text::kStayInCar), format1(text_of(race_text::kStayInCarQ), r.stay_car),
                            {{"A", text_of(race_text::kYes)}, {"B", text_of(race_text::kNo)}}, w, h);
}

// The black-out before the load: a darken, then black.
void draw_black_out(ui::List& l, const RaceHud& r, float w, float h) {
  // kDone holds the black the fade reached until free roam loads.
  const float a = r.screen == Screen::kDone ? 1.0f : ease(r.screen_t, race_flow::timing::kBlackFade);
  l.fullscreen_backdrop(0, 0, w, h, ui::rgba(0, 0, 0, uint8_t(std::lround(255.0f * a))));
}

// --- H_HORIZON_CHAMPION ------------------------------------------------------

std::string resolve_champion_gamertag(const std::string& player_name) {
  if (!player_name.empty()) return player_name;
  for (const char* v : {"SHIFT_PLAYER_NAME", "USERNAME", "USER"}) {
    if (const char* env = std::getenv(v); env && *env) return std::string(env);
  }
  return "HORIZON DRIVER";
}

// The champion's screen over Rally_Champion_Cutscene (game_rally_race_flow's
// RallyChampionSequence, CShowUIScreen_PostRaceHorizonChampion with
// doneOnCutsceneFinish). CHorizonChampion (82677D18) sets TEXT_TITLE to
// CareerEventUI IDS_HorizonRallyChampion in Rally mode and binds the player's
// gamertag to TEXT_POSITION on its pink tape.
bool draw_rally_champion_scene(ui::List& l, const std::string& player_name, float w, float h, double t = 4.0) {
  SceneScreen sc(kChampionScene);
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  sc.bindings().fit_text = false;
  static SceneTimeline s_champ_tl;
  const bool played_intro = play_root_intro_slide(sc, s_champ_tl, "1ST_IN", t);
  for (const char* n : {"ButtonBar", "Timer", "OnlineText", "OfflineText"}) sc.hide(sc.node(n));
  const int title = sc.node("TEXT_TITLE");
  const std::string t_str = upper(text_of(race_text::kRallyChampion));
  sc.text(title, t_str);
  if (title >= 0) fit_tapes(sc, sc.node("ScreenTitle"), sd.measure(title, t_str) + kTitleTapePad, kTapeBlack);

  const int pos = sc.node("TEXT_POSITION");
  const std::string gt = upper(resolve_champion_gamertag(player_name));
  float text_left = 95.0f;
  float fitted_w = 320.0f;
  if (pos >= 0) {
    sc.show(pos);
    constexpr float kChampNameMaxW = 980.0f;
    const float raw_w = sd.measure(pos, gt);
    const float text_scale = raw_w > kChampNameMaxW ? std::clamp(kChampNameMaxW / raw_w, 0.35f, 1.0f) : 1.0f;
    fitted_w = raw_w * text_scale;
    sc.text(pos, gt);
    sc.at(pos).scale = text_scale;
    sc.at(pos).alpha = 1.0f;
    float anim_dx = 0.0f;
    bool slide_moved = false;
    if (played_intro) {
      if (auto it = sc.bindings().anim.find(pos); it != sc.bindings().anim.end()) {
        anim_dx = it->second.dx;
        slide_moved = std::fabs(anim_dx) > 1.0f || (sd.at(pos)[0] + anim_dx >= 0.0f);
      }
    }
    text_left = sd.at(pos)[0] + anim_dx;
    if (!slide_moved && text_left < 0.0f) {
      sc.at(pos).dx = kPlaceDx;
      sc.at(pos).dy = kPlaceDy;
      sc.at(pos).extra_angle = kPlaceTurn;
      text_left = sd.at(pos)[0] + kPlaceDx;
    }
  }
  const int tape = sc.node("Tape");
  if (tape >= 0) {
    show_tree(sc, tape);
    const float tape_end = std::max(text_left + 320.0f, text_left + fitted_w + 56.0f);
    for (int c : sd.children_of(tape)) {
      std::string low(sd.object_name(c));
      for (char& ch : low) ch = char(std::tolower(static_cast<unsigned char>(ch)));
      const bool is_tp = low.find("crisp") != std::string::npos || low.find("smudge") != std::string::npos;
      const bool is_dirt = low.find("dirt") != std::string::npos;
      if (is_tp) {
        const auto rr = sd.rect(c);
        sc.at(c).tint = kTapePink;
        sc.at(c).visible_width = std::clamp(tape_end - rr[0], 1.0f, rr[2] - rr[0]);
      } else if (is_dirt) {
        sc.at(c).tint = kTapePink;
      }
    }
  }
  sc.draw(l, SceneScreen::frame(w, h));
  return true;
}

}  // namespace

std::string rally_points_to_final(const RallyPostHud& r) {
  if (r.champion || r.final_req <= 0) return {};
  const int left = r.final_req - std::max(0, r.xp_after);
  if (left <= 0) return text_of(race_text::kWinToBeChampion);
  return format1(text_of(left == 1 ? race_text::kPointToRallyFinal : race_text::kPointsToRallyFinal),
                 std::to_string(left));
}

bool draw_rally_finished(ui::List& l, int place, float w, float h, double t) {
  RaceHud r;
  r.place = place;
  r.screen_t = t;
  return draw_finished(l, r, w, h, 1.0f, true, false);
}

bool draw_rally_finished(ui::List& l, int place, float w, float h) {
  return draw_rally_finished(l, place, w, h, 4.0);
}

bool draw_rally_stage_finished(ui::List& l, int place, float w, float h, double t) {
  RaceHud r;
  r.place = place;
  r.screen_t = t;
  return draw_finished(l, r, w, h, 1.0f, true, true);
}

bool draw_rally_stage_finished(ui::List& l, int place, float w, float h) {
  return draw_rally_stage_finished(l, place, w, h, 4.0);
}

bool draw_rally_earnings(ui::List& l, const RallyEarningsHud& e, float w, float h) {
  RaceHud r;
  r.place = e.place;
  r.base_credits = e.base;
  r.difficulty_pct = e.difficulty_pct;
  r.credits = e.total;
  r.balance = e.balance;
  r.screen_t = e.t;
  if (!draw_cash(l, r, w, h)) return false;
  if (e.t >= race_flow::timing::kBannerOut) ui4::button_bar(l, {{"A", text_of(race_text::kContinue)}}, w, h);
  return true;
}

bool draw_rally_prize_car(ui::List& l, const std::string& car_name, float w, float h) {
  RaceHud r;
  r.won_car_name = car_name;
  return draw_won_car(l, r, w, h);
}

bool draw_rally_points(ui::List& l, const RallyPostHud& p, float w, float h) {
  RaceHud r;
  r.place = p.place;
  r.band_up = p.band_up;
  r.band_before = std::max(0, p.xp_before);
  r.band_after = std::max(r.band_before, p.xp_after);
  r.band_lo = std::max(0, p.band_lo);
  r.band_hi = (p.band_hi > r.band_lo) ? p.band_hi : std::max({p.final_req, r.band_after, r.band_lo + 1});
  r.band_name = p.band;
  r.band_next = p.band_next;
  r.screen_t = p.t;
  // Animate points-to-final line alongside the fill bar from previous points to new points.
  constexpr double kFillDelay = 0.95;
  constexpr double kFillDuration = 1.25;
  const double raw_u = std::clamp((p.t - kFillDelay) / kFillDuration, 0.0, 1.0);
  const double fill_u = raw_u * raw_u * (3.0 - 2.0 * raw_u);
  RallyPostHud anim_p = p;
  anim_p.xp_after = int(std::lround(double(r.band_before) + double(r.band_after - r.band_before) * fill_u));
  const std::string to_final = rally_points_to_final(anim_p);
  return draw_points(l, r, w, h, kRallyPointsScene, to_final.empty() ? nullptr : &to_final,
                     p.is_champion || p.champion, p.unlocked_title);
}

bool draw_rally_champion_named(ui::List& l, const std::string& player_name, float w, float h, double t) {
  return draw_rally_champion_scene(l, player_name, w, h, t);
}

bool draw_rally_champion_named(ui::List& l, const std::string& player_name, float w, float h) {
  return draw_rally_champion_scene(l, player_name, w, h, 4.0);
}

bool draw_rally_champion(ui::List& l, float w, float h) { return draw_rally_champion_scene(l, {}, w, h, 4.0); }

std::vector<StringRef> rally_champion_text_refs() { return {race_text::kRallyChampion}; }

const std::vector<std::pair<std::string_view, std::vector<const char*>>>& race_screen_nodes() {
  static const std::vector<std::pair<std::string_view, std::vector<const char*>>> k = {
      {kEventSummaryScene,
       {"TitleTapeText", "Ticket/bg", "Background_-_Restrictions", "TEXT_POINTS_AVAILABLE", "TEXT_RACE_INFO",
        "TEXT_TRACK_INFO", "CarClass/ClassIcon", "TEXT_CAR_RESTRICTIONS", "TEXT_ELIGIBILITY", "TEXT_POINTS",
        "TEXT_CREDITS", "CarInfo", "TEXT_TOPCAR", "TEXT_BOTTOMCAR", "RestrictionTitle", "TEXT_RESTRICTION_TITLE",
        "TEXT_RESTRICTION_VALUE", "Wristband", "ExtraInfo", "History", "TEXT_BEST_FINISH", "GROUP_TEST_TEXT",
        "PlayerBar", "ButtonBar", "Next_Level", "TEXT_CAR", "TEXT_CR"}},
      {kRaceTitleScene,
       {"Winnings", "ButtonBar", "NemesisGroup", "FreeRoam", "Layer2", "TitleGroup", "MiniTitle", "MainTitle",
        "MiniTape", "TitleTapeText", "NemesisTape", "TEXT_BONUS_TITLE", "TEXT_BONUS", "NemesisName/Group"}},
      {kGridMenuScene,
       {"ButtonBar", "Menu", "Option_List", "MiniTitle", "MainTitle", "MiniTape", "TitleTapeText", "Button0",
        "Button1", "Button2", "Button3"}},
      {kFinishedScene,
       {"ButtonBar", "Timer", "OnlineText", "OfflineText", "Tape", "Tape2", "ScreenTitle", "TEXT_TITLE",
        "TEXT_POSITION"}},
      {kCashScene,
       {"ButtonBar", "RotationHelper/ScreenTitle", "RotationHelper/ScreenTitle/TEXT_TITLE", "Breakdown/Item1",
        "Breakdown/Item2", "Breakdown/Item3", "Breakdown/Item4", "Breakdown/Item5", "TitleTape/TEXT_LABEL",
        "ValueTape/TEXT_VALUE", "TotalAlign", "Total/Title", "Total/Value/Value", "Balance", "TEXT_BALANCE",
        "TEXT_BALANCE_TITLE"}},
      {kPointsScene,
       {"ButtonBar", "RotationHelper", "RotationHelper/Title", "MainTape", "MainTape/TEXT_TITLE", "TEXT_MAIN",
        "LargeTape", "CarName", "LevelBar", "TEXT_POINTS_TO_NEXT", "FillBar", "FillBar2", "WristbandCurrent/Rectangle",
        "NextReward/Wristband", "HeadlineEvent", "GlowMover"}},
      {kWonCarScene, {"ButtonBar", "ScreenTitle/TEXT_TITLE", "TEXT_POSITION", "Tape2", "CarName", "ScreenTitle"}},
      {kRallyPointsScene,
       {"ButtonBar", "RotationHelper", "RotationHelper/Title", "MainTape", "MainTape/TEXT_TITLE", "TEXT_MAIN",
        "LargeTape", "CarName", "LevelBar", "TEXT_POINTS_TO_NEXT", "FillBar", "FillBar2", "HeadlineEvent",
        "GlowMover"}},
      {kChampionScene,
       {"ButtonBar", "Timer", "OnlineText", "OfflineText", "Tape", "ScreenTitle", "TEXT_TITLE", "TEXT_POSITION"}},
      {kPopupScene, {"SpinnerBox", "Background", "Title", "Message"}},
      {kEncounterScene,
       {"Name", "TEXT_NAME", "Manufacturer", "TEXT_CARMAKE", "TEXT_CAR_NAME", "CLASS_SM", "TEXT_PI", "CLASS_A", "Reward",
        "TEXT_REWARD", "Credits", "TEXT_CREDITS"}},
  };
  return k;
}

StringRef grid_row_text(GridRow r) {
  switch (r) {
    case GridRow::kStartRace: return race_text::kStartRace;
    case GridRow::kDifficulty: return race_text::kDifficulty;
    case GridRow::kOptions: return race_text::kOptions;
    case GridRow::kQuitRace: return race_text::kQuitRace;
  }
  return {};
}

std::string event_ticket_texture(int style, std::string_view ticket) {
  const char* folder = nullptr;
  switch (style) {
    case 1: folder = "FESTIVALRACES"; break;
    case 2: folder = "STREETRACES"; break;
    case 3: folder = "SHOWCASES"; break;
    case 5: folder = "NEMESISTICKETS"; break;
    case 6: folder = "HEADLINERACES"; break;
    default: break;
  }
  if (!folder || ticket.empty()) return "EVENTTICKETS/FESTIVALRACETEMPLATE";
  return std::string("EVENTTICKETS/") + folder + "/" + upper(std::string(ticket));
}

std::string event_track_info(int surface, bool circuit) {
  // interim (SPEC_QUESTIONS Q93): Tracks.SurfaceTypeRibbonConfiguration 0 is
  // asphalt (FR06, The Gauntlet: ASPHALT POINT-TO-POINT in
  // 10_event_card_prerace_orig.png); 1 mixed and 2 off road are assumed.
  const StringRef& s = surface == 2 ? race_text::kOffRoad : surface == 1 ? race_text::kMixedSurface : race_text::kAsphalt;
  std::string out = text_of(race_text::kTwoWords);
  const std::string a = text_of(s), b = text_of(circuit ? race_text::kCircuit : race_text::kPointToPoint);
  if (const size_t p = out.find("{0}"); p != std::string::npos) out.replace(p, 3, a);
  if (const size_t p = out.find("{1}"); p != std::string::npos) out.replace(p, 3, b);
  return out;
}

std::string event_type_text(int style) {
  switch (style) {
    case 2: return text_of(race_text::kStreetRace);
    case 3: return text_of(race_text::kShowcaseRace);
    case 5: return text_of(race_text::kStarShowdown);
    case 6: return text_of(race_text::kHeadlineRace);
    default: return text_of(race_text::kFestivalRace);
  }
}

// The fallback when 108_C_BUY_CARSELECT is missing: the garage's eligible
// cars on the grid menu's scene under a CAR SELECT title.
bool draw_car_select(ui::List& l, const EventSummaryHud& es, float w, float h) {
  RaceHud r;
  r.event_type = text_of(race_text::kCarSelectTitle);
  r.title = es.name;
  r.screen_t = 1.0;
  const int n = int(es.cars.size());
  const int sel = std::clamp(es.car_selected, 0, std::max(0, n - 1));
  const int first = window_first(sel, n, 7);
  for (int i = first; i < std::min(n, first + 7); ++i) r.grid_menu.push_back(upper(es.cars[size_t(i)]));
  r.grid_selected = sel - first;
  return draw_grid_menu(l, r, w, h, true);
}

void draw_fade(ui::List& l, double fade, float w, float h) {
  if (fade <= 0) return;
  l.fullscreen_backdrop(0, 0, w, h, ui::rgba(0, 0, 0, uint8_t(std::lround(255.0 * std::clamp(fade, 0.0, 1.0)))));
}

// The ticket's value lines rest at their stackers' intro start; measured on
// 10_event_card_prerace_orig.png, the points tape sits 17 px lower with 110
// PTS centred on it (y 357), the credits tape 6 px higher with 6,000 Cr on it
// (y 392), and the eligibility line starts right after OPEN (x 441).
constexpr float kTicketPointsDy = 17.0f, kTicketPointsTextDy = 15.5f;
constexpr float kTicketCreditsDy = -6.0f, kTicketCreditsTextDy = 10.0f;
constexpr float kTicketEligibilityDx = -80.0f;
constexpr const char* kTicketOpenText = "OPEN";  // the restriction kTicketEligibilityDx was measured after
constexpr float kTicketTapePad = 8.0f;

// Widens a ticket value tape (LeftEdge, Centre, RightEdge) leftwards to cover
// `text_w` canvas pixels right-aligned at `text` plus a pad.
void widen_ticket_tape_width(SceneScreen& sc, int tape, int text, float text_w) {
  const SceneDraw& sd = sc.scene();
  const int le = child(sd, tape, "LeftEdge"), ce = child(sd, tape, "Centre");
  if (le < 0 || ce < 0 || text < 0) return;
  const float left = sd.at(text)[0] - text_w - kTicketTapePad;
  const auto rl = sd.rect(le), rc = sd.rect(ce);
  if (left >= rl[0]) return;
  const float dx = left - rl[0];
  sc.at(le).dx += dx;
  const float from = rl[2] + dx, to = rc[2];
  sc.at(ce).stretch_x = (to - from) / std::max(1.0f, rc[2] - rc[0]);
  sc.at(ce).dx += 0.5f * (from + to) - 0.5f * (rc[0] + rc[2]);
}

// Widens a ticket value tape (LeftEdge, Centre, RightEdge) leftwards to its
// right-aligned text plus a pad (6,000 Cr runs past the scene's tape).
void widen_ticket_tape(SceneScreen& sc, int tape, int text, const std::string& s) {
  if (text < 0) return;
  widen_ticket_tape_width(sc, tape, text, sc.scene().measure(text, s));
}

// Widens a 3-part BARBASE26PX pill (PillLeftCap, PillCentre, PillRightCap)
// leftwards to cover right-aligned text `s` plus horizontal padding.
void widen_pill_left(SceneScreen& sc, int group, int text, const std::string& s) {
  const SceneDraw& sd = sc.scene();
  const int lc = child(sd, group, "PillLeftCap"), ce = child(sd, group, "PillCentre");
  if (lc < 0 || ce < 0 || text < 0 || s.empty()) return;
  const float left = sd.at(text)[0] - sd.measure(text, s) - 10.0f;
  const auto rl = sd.rect(lc), rc = sd.rect(ce);
  if (left >= rl[0]) return;
  const float dx = left - rl[0];
  sc.at(lc).dx += dx;
  const float from = rl[2] + dx, to = rc[2];
  sc.at(ce).stretch_x = (to - from) / std::max(1.0f, rc[2] - rc[0]);
  sc.at(ce).dx += 0.5f * (from + to) - 0.5f * (rc[0] + rc[2]);
}

// Widens a 3-part BARBASE26PX pill (PillLeftCap, PillCentre, PillRightCap)
// rightwards to cover left-aligned text `s` plus horizontal padding.
void widen_pill_right(SceneScreen& sc, int group, int text, const std::string& s) {
  const SceneDraw& sd = sc.scene();
  const int rc_cap = child(sd, group, "PillRightCap"), ce = child(sd, group, "PillCentre");
  if (rc_cap < 0 || ce < 0 || text < 0 || s.empty()) return;
  const float right = sd.at(text)[0] + sd.measure(text, s) + 12.0f;
  const auto rr = sd.rect(rc_cap), rc = sd.rect(ce);
  if (right <= rr[2]) return;
  const float dx = right - rr[2];
  sc.at(rc_cap).dx += dx;
  const float from = rc[0], to = rr[0] + dx;
  sc.at(ce).stretch_x = (to - from) / std::max(1.0f, rc[2] - rc[0]);
  sc.at(ce).dx += 0.5f * (from + to) - 0.5f * (rc[0] + rc[2]);
}

bool draw_event_ticket(ui::List& l, const DriveHud& st, const EventSummaryHud& es, float w, float h, bool player_bar) {
  SceneScreen sc(kEventSummaryScene);
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  sc.bindings().fit_text = false;
  for (const char* n : {"ButtonBar", "GROUP_TEST_TEXT"}) sc.hide(sc.node(n));
  const int title_txt = sc.node("TitleTapeText");
  const std::string title_str = upper(es.type);
  sc.text(title_txt, title_str);
  // TitleTape's Slide1 hides Clipon and crops the brushed tapes to the title text.
  const int title_grp = sc.node("TitleTape/Group");
  sc.hide(child(sd, title_grp, "Clipon"));
  if (title_grp >= 0 && title_txt >= 0) {
    const float title_right = sd.at(title_txt)[0] + sd.measure(title_txt, title_str) + 28.0f;
    for (const char* tape : {"Smudge_Tape", "Crisp_Tape"}) {
      if (const int tn = child(sd, title_grp, tape); tn >= 0)
        sc.at(tn).visible_width = std::max(0.0f, title_right - sd.rect(tn)[0]);
    }
    if (const int dt = child(sd, title_grp, "Dirt_Tile"); dt >= 0) {
      const auto r = sd.rect(dt);
      const float want = std::max(0.0f, title_right - r[0]);
      const float orig = std::max(1.0f, r[2] - r[0]);
      if (want <= 1.0f) {
        sc.hide(dt);
      } else if (want < orig) {
        sc.at(dt).stretch_x = want / orig;
        sc.at(dt).dx = 0.5f * (r[0] + title_right) - 0.5f * (r[0] + r[2]);
      }
    }
  }
  if (const int bg = sc.node("Ticket/bg"); bg >= 0 && !es.ticket.empty()) sc.at(bg).texture = es.ticket;
  const std::string race_info_str = upper(es.track);
  const std::string track_info_str = upper(es.track_info);
  sc.text(sc.node("TEXT_RACE_INFO"), race_info_str);
  sc.text(sc.node("TEXT_TRACK_INFO"), track_info_str);
  widen_pill_left(sc, sc.node("RaceInfo"), sc.node("TEXT_RACE_INFO"), race_info_str);
  widen_pill_left(sc, sc.node("TrackInfo"), sc.node("TEXT_TRACK_INFO"), track_info_str);

  const bool has_wb_prize = !es.prize_wristband.empty();
  const bool has_points = !has_wb_prize && es.points > 0;
  const bool credits_only = !has_wb_prize && !has_points;
  const int pa = sc.node("TEXT_POINTS_AVAILABLE");
  const std::string heading = !es.prize_heading.empty()
                                  ? upper(es.prize_heading)
                                  : (has_points ? text_of(race_text::kPointsAvailable) : std::string{});
  if (heading.empty()) sc.hide(pa);
  else sc.text(pa, heading);

  std::string wb_l1, wb_l2;
  if (has_wb_prize) {
    const std::string up = upper(es.prize_wristband);
    if (const size_t nl = up.find('\n'); nl != std::string::npos) {
      wb_l1 = up.substr(0, nl);
      wb_l2 = up.substr(nl + 1);
    } else {
      wb_l1 = up;
    }
  }

  const int pts_tape = sc.node("Points/Tape"), pts_txt = sc.node("TEXT_POINTS");
  const int cr_tape = sc.node("Credits/Tape"), cr_txt = sc.node("TEXT_CREDITS");
  if (has_wb_prize) {
    if (wb_l2.empty()) sc.text(pts_txt, wb_l1);
    else sc.hide(pts_txt);
  } else if (has_points) {
    sc.text(pts_txt, thousands(es.points) + " " + text_of(race_text::kPts));
  } else {
    sc.hide(sc.node("Points"));
  }
  if (es.credits > 0) sc.text(cr_txt, credits_text(es.credits));
  else sc.hide(sc.node("Credits"));

  // The value tapes take the ticket's colour scheme (set at run time by the
  // ColorScheme states, not decoded); interim (SPEC_QUESTIONS Q94): yellow for
  // the Horizon Heats wristband qualifier (r9_h00081.png), festival green for
  // festival point races (10_event_card_prerace_orig.png), and the scene's own
  // colours for the others.
  if (has_wb_prize || es.style == 1) {
    const uint32_t tape_col = has_wb_prize ? kTicketYellow : kTicketGreen;
    for (const char* tape : {"Points/Tape", "Credits/Tape"}) {
      const int tp = sc.node(tape);
      for (int c : sd.children_of(tp)) {
        if (sd.object_name(c).rfind("TEXT_", 0) == 0) sc.at(c).tint = kTicketInk;
        else sc.at(c).tint = tape_col;
      }
    }
    if (pa >= 0) sc.at(pa).tint = tape_col;
  }
  if (pts_tape >= 0 && !credits_only) {
    sc.at(pts_tape).dy = kTicketPointsDy;
    if (has_wb_prize && !wb_l2.empty()) sc.at(pts_tape).stretch_y = 1.18f;
  }
  if (pts_txt >= 0 && has_points) sc.at(pts_txt).dy = kTicketPointsTextDy;
  if (pts_txt >= 0 && has_wb_prize && wb_l2.empty()) sc.at(pts_txt).dy = kTicketPointsTextDy;
  // When no points/wristband box sits above credits (Showcases, Street, Showdown),
  // lift Credits/Tape into the main prize slot; TEXT_CREDITS is its child and
  // inherits cr_tape's dy automatically.
  const float credits_lift = credits_only ? -36.0f : 0.0f;
  if (cr_tape >= 0) sc.at(cr_tape).dy = kTicketCreditsDy + credits_lift;
  if (cr_txt >= 0) sc.at(cr_txt).dy = kTicketCreditsTextDy;

  // The eligibility line follows the restriction: measured after OPEN, and
  // pushed right by a longer restriction (MUST BE ...) so they never overlap.
  if (const int el = sc.node("TEXT_ELIGIBILITY"); el >= 0) {
    if (es.eligibility.empty()) {
      sc.hide(el);
    } else {
      float dx = kTicketEligibilityDx;
      if (const int cr = sc.node("TEXT_CAR_RESTRICTIONS"); cr >= 0 && !es.restriction.empty())
        dx += std::max(0.0f, sd.measure(cr, upper(es.restriction)) - sd.measure(cr, kTicketOpenText));
      sc.at(el).dx = dx;
      sc.text(el, upper(es.eligibility));
    }
  }
  if (has_wb_prize) {
    const float w1 = pts_txt >= 0 ? sd.measure(pts_txt, wb_l1) * (wb_l2.empty() ? 1.0f : 0.92f) : 0.0f;
    const float w2 = (pts_txt >= 0 && !wb_l2.empty()) ? sd.measure(pts_txt, wb_l2) * 0.72f : 0.0f;
    widen_ticket_tape_width(sc, pts_tape, pts_txt, std::max(w1, w2));
  } else if (has_points) {
    widen_ticket_tape(sc, pts_tape, pts_txt, thousands(es.points) + " " + text_of(race_text::kPts));
  }
  if (es.credits > 0) widen_ticket_tape(sc, cr_tape, cr_txt, credits_text(es.credits));
  if (const int icon = sc.node("CarClass/ClassIcon"); icon >= 0) {
    if (es.car_class.empty()) sc.hide(icon);
    else sc.at(icon).texture = "PICLASS/CLASS_" + upper(es.car_class) + "_SM";
  }
  sc.text(sc.node("TEXT_CAR_RESTRICTIONS"), upper(es.restriction));
  if (es.provided_car.empty()) {
    sc.hide(sc.node("CarInfo"));
  } else {
    const std::string top_car = text_of(race_text::kCarProvided);
    sc.text(sc.node("TEXT_TOPCAR"), top_car);
    sc.text(sc.node("TEXT_BOTTOMCAR"), es.provided_car);
    widen_pill_right(sc, sc.node("CarInfo/TopLine"), sc.node("TEXT_TOPCAR"), top_car);
    widen_pill_right(sc, sc.node("CarInfo/BottomLine"), sc.node("TEXT_BOTTOMCAR"), es.provided_car);
    sc.hide(sc.node("BottomLine/ClassIcon"));
  }
  if (es.best_finish.empty()) {
    sc.hide(sc.node("History"));
  } else {
    const std::string hist_str = format1(text_of(race_text::kBestFinish), es.best_finish);
    const int hist_txt = sc.node("TEXT_BEST_FINISH");
    sc.text(hist_txt, hist_str);
    if (const int hp = sc.node("History/Pill01"); hp >= 0 && hist_txt >= 0) {
      const float need = sd.measure(hist_txt, hist_str) + 26.0f;
      if (need > 140.0f) {
        const auto hr = sd.rect(hp);
        sc.at(hp).dx = (sd.at(hist_txt)[0] + 10.0f - need) - hr[0];
        sc.at(hp).visible_width = need;
      }
    }
  }
  if (es.restrictions_view) {
    // Y: the restrictions side of the ticket.
    const int info = sc.node("Ticket/Info");
    for (int c : sd.children_of(info))
      if (sd.object_name(c) != "RestrictionTitle") sc.hide(c);
    const int rt = sc.node("RestrictionTitle");
    sc.show(rt);
    for (int c : sd.children_of(rt)) sc.show(c);
    sc.text(sc.node("TEXT_RESTRICTION_TITLE"), text_of(race_text::kEntryRestrictions));
    const int rv = sc.node("TEXT_RESTRICTION_VALUE");
    sc.text(rv, sc.wrap(rv, es.restriction_detail.empty() ? text_of(race_text::kNoRestrictions) : es.restriction_detail));
    sc.hide(sc.node("Ticket/bg"));
    if (const int rb = sc.node("Background_-_Restrictions"); rb >= 0) {
      sc.show(rb);
      sc.at(rb).texture = es.type == text_of(race_text::kStreetRace) ? "EVENTTICKETS/STREETRACEFLYERRESTRICTIONS"
                                                                     : "EVENTTICKETS/EVENTTICKETRESTRICTIONS";
    }
  }
  if (player_bar) {
    // Hide the wristband row before any wristband is owned/pending (e.g. FTC
    // Heats & Showcase tickets, r9_h00081.png), so the scene's baked green
    // placeholder band never shows prematurely.
    const std::string bar_band =
        (st.band_name.empty() && !st.band_collect_ready) ? std::string(kNoPlayerBarTopRow) : std::string{};
    bind_player_bar(sc, st, bar_band);
  } else {
    sc.hide(sc.node("PlayerBar"));
  }
  const SceneFrame f = SceneScreen::frame(w, h);
  sc.draw(l, f);
  if (has_wb_prize && !wb_l2.empty() && !es.restrictions_view && pts_txt >= 0) {
    // Two-line wristband prize ("YELLOW" / "WRISTBAND") centred on Points/Tape (r9_h00081.png).
    sd.text(l, f, pts_txt, wb_l1, kTicketInk, 0.0f, kTicketPointsDy + kTicketPointsTextDy - 13.5f, false, 0.92f);
    sd.text(l, f, pts_txt, wb_l2, kTicketInk, 0.0f, kTicketPointsDy + kTicketPointsTextDy + 16.5f, false, 0.72f);
  }
  return true;
}

void draw_please_wait_corner(ui::List& l, float w, float h, double t) {
  // The spinner at (80, 664) and PLEASE WAIT from x 117 at 720p (r7 n0).
  const float s = h / 720.0f;
  const SceneFrame pf{0.5f * w - 640.0f * s, 0.5f * h - 360.0f * s, s};
  std::array<float, 4> uv{};
  if (ui_texture("COMMON/LOADSPINNER", uv))
    l.image_rotated(pf.x(80.0f), pf.y(664.0f), 14.0f * s, 14.0f * s,
                    float(std::fmod(t * loading_layout::kSpinnerRate, 6.2831853)), uv, ui4::kWhite);
  l.text(pf.x(117.0f), pf.y(664.0f) - 9.0f * s, text_of(race_text::kPleaseWait),
         ui4::style(ui::Font::kE, 16.0f * s, ui4::kWhite, ui::Align::kLeft));
}

bool draw_event_summary(ui::List& l, const DriveHud& st, const EventSummaryHud& es, float w, float h) {
  if (es.screen == Screen::kCarSelect)
    return (!es.car_list.tiles.empty() && draw_car_list(l, st, es.car_list, w, h)) || draw_car_select(l, es, w, h);
  if (!draw_event_ticket(l, st, es, w, h, true)) return false;
  if (es.screen == Screen::kEntryFade) {
    draw_fade(l, es.fade, w, h);
    return true;
  }
  if (es.please_wait) {
    draw_please_wait_corner(l, w, h, es.t);
    return true;
  }
  if (es.buy_car_popup) {
    draw_message_popup(l, text_of(race_text::kBuyCarTitle), text_of(race_text::kNoEligibleGoAutoshow),
                       {{"A", text_of(race_text::kYes)}, {"B", text_of(race_text::kNo)}}, w, h);
    return true;
  }
  ui4::button_bar(l,
                  {{"A", text_of(race_text::kEnterEvent)},
                   {"B", text_of(race_text::kBack)},
                   {"Y", text_of(race_text::kRestrictions)}},
                  w, h);
  return true;
}

bool draw_race_screen(ui::List& l, const DriveHud&, const RaceHud& r, float w, float h) {
  switch (r.screen) {
    case Screen::kTitleCard: return draw_title_card(l, r, w, h);
    case Screen::kGridMenu: return draw_grid_menu(l, r, w, h);
    case Screen::kRivalIntro: return draw_rival_intro(l, r, w, h);
    case Screen::kEncounterIntro: return draw_encounter_intro(l, r, w, h);
    case Screen::kFinishBanner: return draw_finished(l, r, w, h, 1.0f);
    case Screen::kCashReward: return draw_cash(l, r, w, h);
    case Screen::kPoints: return draw_points(l, r, w, h);
    case Screen::kRewardCar: return draw_won_car(l, r, w, h);
    case Screen::kStayInCar: return draw_stay_in_car(l, r, w, h);
    case Screen::kBlackOut:
    case Screen::kDone:
      draw_black_out(l, r, w, h);
      return true;
    default: return false;
  }
}

}  // namespace carview
