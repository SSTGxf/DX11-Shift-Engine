// The 1000 Club's screens drawn on the title update's scenes (club_menu.h).
// Calibrated against the original's captures where they exist: the home
// ticket (club_home), the car list (club_carlist), the tutorial popup
// (club_tutorial), SELECT ACTION (club_select_action) and the free roam
// prompts (club_begin). The achievements and details screens have no
// capture: they draw at the scenes' rest (SPEC_QUESTIONS Q143).
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>

#include "car_list_screen.h"
#include "club_menu.h"
#include "game_hud.h"
#include "pause_screen.h"
#include "scene_timeline.h"
#include "ui4_chrome.h"

namespace carview {
namespace {

constexpr uint32_t kWhite = ui::rgba(255, 255, 255);
constexpr uint32_t kInk = ui::rgba(20, 20, 22);
constexpr uint32_t kGold = ui::rgba(255, 210, 0);
constexpr uint32_t kTapeDark = ui::rgba(22, 22, 24);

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

void show_tree(SceneScreen& sc, int node, float alpha = 1.0f) {
  if (node < 0) return;
  sc.show(node, alpha);
  for (int c : sc.scene().children_of(node)) show_tree(sc, c, alpha);
}

// A bar's fill cut to `frac` from its left end.
void fill_bar(SceneScreen& sc, int node, double frac) {
  if (node < 0) return;
  const auto r = sc.scene().rect(node);
  const float s = float(std::clamp(frac, 0.0, 1.0));
  if (s <= 0.0f) {
    sc.hide(node);
    return;
  }
  sc.at(node).stretch_x = s;
  sc.at(node).dx = -(1.0f - s) * 0.5f * (r[2] - r[0]);
}

// Slides a SCROLL_BAR / NAV_POSITION_INDICATOR pointer thumb along its WINDOW_SIZE track
// proportionally to `sel / max(1, count - 1)`.
void animate_nav_indicator(SceneScreen& sc, int nav, int sel, int count) {
  if (nav < 0) return;
  sc.show(nav);
  const int track = sc.node("Group/WINDOW_SIZE", nav);
  const int ptr = sc.node("Group/POINTER", nav);
  if (track < 0 || ptr < 0) return;
  const auto tr = sc.scene().rect(track);
  const auto pr = sc.scene().rect(ptr);
  const float track_h = tr[3] - tr[1];
  const float ptr_h = pr[3] - pr[1];
  const float travel = std::max(0.0f, track_h - ptr_h);
  const float frac = (count > 1) ? float(std::clamp(sel, 0, count - 1)) / float(count - 1) : 0.0f;
  sc.at(ptr).dy = (tr[1] + travel * frac) - pr[1];
}

std::vector<std::string> split_lines(const std::string& s) {
  std::vector<std::string> out;
  size_t from = 0;
  for (size_t nl; (nl = s.find('\n', from)) != std::string::npos; from = nl + 1)
    out.push_back(s.substr(from, nl - from));
  out.push_back(s.substr(from));
  return out;
}

void hide_scene_button_bar(SceneScreen& sc) {
  sc.hide(sc.node("ButtonBar"));
}

void player_bar(SceneScreen& sc, const DriveHud* hud) {
  const int bar = sc.node("PlayerBar");
  if (bar < 0) return;
  if (hud)
    bind_player_bar(sc, *hud);
  else
    sc.hide(bar);
}

void draw_club_backdrop(ui::List& l, float w, float h) {
  // Clean dark frosted scrim over the blurred 3D world so white text and cards
  // never float naked over bright Colorado roads.
  l.fullscreen_backdrop(0.0f, 0.0f, w, h, ui::rgba(14, 15, 19, 200));
  std::array<float, 4> wp_uv{};
  if (ui4::texture("CarChallenges/MedalWallpaper", wp_uv) || ui4::texture("CARCHALLENGES/MEDALWALLPAPER", wp_uv)) {
    l.fullscreen_cover_image(0.0f, 0.0f, w, h, wp_uv, wp_uv, 16.0f / 9.0f, ui::rgba(255, 255, 255, 42));
  }
  l.fullscreen_band(0.0f, 0.0f, w, h * 0.18f, ui::rgba(8, 9, 12, 110), ui::rgba(8, 9, 12, 0));
  l.fullscreen_band(0.0f, h * 0.84f, w, h, ui::rgba(8, 9, 12, 0), ui::rgba(8, 9, 12, 130));
}

std::array<float, 2> anim_offset(const SceneBindings& b, const SceneDraw& sd, int node, int stop_at) {
  float ax = 0.0f, ay = 0.0f;
  const fh1::UiScene* raw = sd.scene();
  if (!raw) return {0.0f, 0.0f};
  for (int cur = node; cur >= 0 && size_t(cur) < raw->nodes.size(); cur = raw->nodes[size_t(cur)].parent) {
    if (auto it = b.anim.find(cur); it != b.anim.end()) {
      ax += it->second.dx;
      ay += it->second.dy;
    }
    if (cur == stop_at) break;
  }
  return {ax, ay};
}

// --- H_MESSAGE_POPUP: the tutorial and the unavailable notice ---------------

// club_tutorial.png: TUTORIAL's middle at y 268 over six lines (one blank),
// the lines 26 px apart from y 299, the panel from y 280 to 40 px under the
// last line; the stay-in-car popup (two lines) has its title at y 307. The
// title rises ~9.75 px a line past two.
constexpr float kMsgDim = 0.45f;
constexpr float kMsgWidth = 400.0f;
constexpr float kMsgTitleRest = 295.6f, kMsgMessageRest = 337.1f;
constexpr float kMsgTitleMidTwoLines = 307.0f, kMsgRisePerLine = 9.75f;
constexpr float kMsgTitleMidAbove = 11.4f;  // a title's middle sits this far under its anchor
constexpr float kMsgFirstLineBelowTitle = 31.0f, kMsgLinePitch = 26.0f;
constexpr float kMsgLineMidBelowAnchor = 1.0f;
constexpr float kMsgPanelBelowTitle = 12.0f, kMsgPanelUnderLast = 40.0f;
// The panel's mask shows the top 35% of its 512 px quad at rest (matches race_screens.cpp).
constexpr float kMsgPanelShownFrac = 0.35f;
// The popups' titles sit lower on their pills than the scenes' text anchors
// draw them (club_select_action.png, rally_confirm.png).
constexpr float kPopupTitleDy = 12.0f;

bool draw_message(ui::List& l, const std::string& title, const std::string& message,
                  const std::vector<ui4::Prompt>& buttons, float w, float h) {
  SceneScreen sc(kClubPopupScene);
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  sc.bindings().fit_text = false;
  sc.hide(sc.node("SpinnerBox"));
  hide_scene_button_bar(sc);
  if (const int bg = sc.node("Background"); bg >= 0) sc.hide(bg);
  l.fullscreen_backdrop(0.0f, 0.0f, w, h, ui::rgba(0, 0, 0, uint8_t(255 * kMsgDim)));
  const int tn = sc.node("Title"), mn = sc.node("Message");
  std::vector<std::string> lines;
  if (mn >= 0) lines = split_lines(sc.wrap(mn, message, kMsgWidth));
  const float n = float(std::max<size_t>(lines.size(), 1));
  const float title_mid = std::min(kMsgTitleMidTwoLines, kMsgTitleMidTwoLines - kMsgRisePerLine * (n - 2.0f));
  sc.text(tn, upper(title));
  if (tn >= 0) {
    sc.at(tn).tint = kInk;
    sc.at(tn).dy = kPopupTitleDy;  // rally_confirm.png: the title sits mid-pill
  }
  // The title box (the title on its pill) moves as one.
  if (const int box = sc.node("TitleBox"); box >= 0) sc.at(box).dy = title_mid - kMsgTitleMidAbove - kMsgTitleRest;
  const float first_mid = title_mid + kMsgFirstLineBelowTitle;
  const float msg_dy = first_mid - kMsgLineMidBelowAnchor - kMsgMessageRest;
  if (const int panel = sc.node("DescriptionBox/Panel"); panel >= 0) {
    const auto rc = sd.rect(panel);
    const float tall = rc[3] - rc[1], shown = tall * kMsgPanelShownFrac;
    const float top = title_mid + kMsgPanelBelowTitle;
    const float want = first_mid + kMsgLinePitch * (n - 1.0f) + kMsgPanelUnderLast - top;
    const float s = shown > 1.0f ? std::clamp(want / shown, 0.1f, 1.0f) : 1.0f;
    sc.at(panel).stretch_y = s;
    sc.at(panel).dy = top - (0.5f * (rc[1] + rc[3]) - 0.5f * s * tall);
  }
  if (mn >= 0) sc.at(mn).visible = false;
  const SceneFrame f = SceneScreen::frame(w, h);
  sc.draw(l, f);
  for (size_t i = 0; i < lines.size(); ++i)
    sd.text(l, f, mn, lines[i], kWhite, 0.0f, msg_dy + kMsgLinePitch * float(i), false);
  ui4::button_bar(l, buttons, w, h);
  return true;
}

// --- H_POPUP_MENU: SELECT ACTION ---------------------------------------------

// club_select_action.png: the title on its pill at the scene's rest, two rows
// (BEGIN CHALLENGES IN THIS CAR on the focused pink pill and VIEW CHALLENGES
// below it), the dark panel spanning under the rows with the grey backing just
// below it.
constexpr std::string_view kPopupMenuScene = "H_POPUP_MENU";
struct PopupPanel {
  const char* path;
  float shown_frac;  // fraction of the model's height shown from its top
  float top, bottom;
};
constexpr PopupPanel kPopupPanels[] = {{"ContentBox/Panel", 0.53f, 230.0f, 486.0f},
                                       {"PanelGrey", 0.45f, 238.0f, 498.0f}};

bool draw_select_action(ui::List& l, int cursor, float w, float h) {
  SceneScreen sc(kPopupMenuScene);
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  const int b0 = sc.node("Button0");
  const int b1 = sc.node("Button1");
  const float b1_bot = (b1 >= 0) ? sd.rect(b1)[3] : 0.0f;
  for (const PopupPanel& p : kPopupPanels) {
    const int panel = sc.node(p.path);
    if (panel < 0) continue;
    const auto rc = sd.rect(panel);
    const float tall = rc[3] - rc[1], shown = tall * p.shown_frac;
    const float bot = (b1_bot > 0.0f) ? std::max(p.bottom, b1_bot + (p.bottom - 486.0f) + 28.0f) : p.bottom;
    const float s = shown > 1.0f ? std::clamp((bot - p.top) / shown, 0.1f, 1.0f) : 1.0f;
    sc.at(panel).stretch_y = s;
    sc.at(panel).dy = p.top - (0.5f * (rc[1] + rc[3]) - 0.5f * s * tall);
  }
  sc.bindings().fit_text = false;
  hide_scene_button_bar(sc);
  sc.text(sc.node("Title"), upper(text_of(club_text::kSelectAction)));
  if (const int t = sc.node("Title"); t >= 0) {
    sc.at(t).tint = kInk;
    sc.at(t).dy = kPopupTitleDy;
  }
  for (int i = 2; i <= 5; ++i) sc.hide(sc.node("Button" + std::to_string(i)));
  sc.hide(sc.node("ScrollBar"));
  const int sel = std::clamp(cursor, 0, 1);
  sc.text(sc.node("TEXT_BUTTON", b0), text_of(club_text::kBegin));
  if (const int pill = sc.node("Pill", b0); pill >= 0) sc.at(pill).tint = (sel == 0) ? ui4::kPink : kTapeDark;
  if (b1 >= 0) {
    sc.show(b1);
    sc.text(sc.node("TEXT_BUTTON", b1), text_of(club_text::kViewChallenges));
    if (const int pill1 = sc.node("Pill", b1); pill1 >= 0) sc.at(pill1).tint = (sel == 1) ? ui4::kPink : kTapeDark;
  }
  const SceneFrame f = SceneScreen::frame(w, h);
  l.fullscreen_backdrop(0.0f, 0.0f, w, h, ui::rgba(0, 0, 0, uint8_t(255 * kMsgDim)));
  sc.draw(l, f);
  if (b0 >= 0) {
    const auto r0 = sd.rect(b0);
    l.add_hit(f.x(r0[0]), f.y(r0[1]), f.x(r0[2]), f.y(r0[3]), ui::kHitRow, 0);
  }
  if (b1 >= 0) {
    const auto r1 = sd.rect(b1);
    l.add_hit(f.x(r1[0]), f.y(r1[1]), f.x(r1[2]), f.y(r1[3]), ui::kHitRow, 1);
  }
  ui4::button_bar(l, {{"A", text_of(club_text::kSelect)}, {"B", text_of(club_text::kCancel)}}, w, h);
  return true;
}

// --- H_CAR_CHALLENGE_HUB: the home tickets -------------------------------------

// The scene's carousel: Ticket4 is the focused slot (full size at the
// screen's middle, club_home.png's card), Ticket1..3 and 5..7 its
// neighbours at 0.7.
constexpr int kTicketSlots = 7, kFocusSlot = 3;
constexpr float kTicketDescWidth = 310.0f;

std::string club_achievement_icon_key(int desc) {
  return "CarChallenges/Achievements Icons/" + std::to_string(std::clamp(desc, 60, 69));
}

std::string club_recommendation_key(int64_t car_id) {
  return car_id > 0 ? ("CarChallenges/Recommendations/" + std::to_string(car_id)) : std::string{};
}

// Picks a representative car ID for an achievement recommendation card, preferring
// one that ships a retail 2700_pri_65 recommendation photo.
int64_t achievement_recommend_car_id(const ClubMenuData& d, uint16_t ach_id) {
  int ai = -1;
  const auto& defs = freeroam::club::club_achievements();
  for (size_t i = 0; i < defs.size(); ++i)
    if (defs[i].id == ach_id) ai = int(i);
  int64_t fallback = 0;
  std::array<float, 4> uv{};
  auto check_list = [&](const std::vector<ClubCarEntry>& cars) -> int64_t {
    for (const auto& c : cars) {
      if (ai >= 0 && !c.counts[size_t(ai)]) continue;
      if (fallback <= 0) fallback = c.car_id;
      if (ui4::texture(club_recommendation_key(c.car_id), uv)) return c.car_id;
    }
    return 0;
  };
  // Prefer the driven car when it counts toward this achievement.
  if (d.current >= 0 && size_t(d.current) < d.garage.size()) {
    const auto& cur = d.garage[size_t(d.current)];
    if (ai < 0 || cur.counts[size_t(ai)]) {
      fallback = cur.car_id;
      if (ui4::texture(club_recommendation_key(cur.car_id), uv)) return cur.car_id;
    }
  }
  if (const int64_t id = check_list(d.garage); id > 0) return id;
  if (const int64_t id = check_list(d.all_cars); id > 0) return id;
  return fallback;
}

// The ticket's medal icon in its achievement window, the progress text's
// colours (club_home.png: the count gold, "/1" white).
void bind_achievement_ticket(SceneScreen& sc, int ticket, const ClubAchievementLine& a) {
  const SceneDraw& sd = sc.scene();
  const int ach = sc.node("Achievement", ticket);
  sc.hide(sc.node("TicketSingleCarBase", ach));
  sc.hide(sc.node("TicketSingleCarOverlay", ach));
  sc.hide(sc.node("ChallengeList", ach));
  const int prog = sc.node("AchievementProgress", ach);
  const int tape = child(sd, prog, "Tape");
  sc.text(child(sd, tape, "AchievementProgress"), upper(text_of(club_text::kAchievementProgress)));
  sc.text(child(sd, tape, "MedalProgress"),
          "{colour='255 210 0 255'}" + std::to_string(a.have) + "{colour='255 255 255 255'}/" +
              std::to_string(a.target));
  if (const int bar = child(sd, tape, "ProgressBar"); bar >= 0) {
    const double frac = a.target > 0 ? double(a.have) / double(a.target) : 0.0;
    const int fill = sc.node("Group/middle", bar);
    fill_bar(sc, fill >= 0 ? fill : child(sd, bar, "middle"), frac);
  }
  sc.text(sc.node("Gamerscore", ticket), std::to_string(a.gamerscore > 0 ? a.gamerscore : 0));
  if (const int icon = sc.node("AchievementIcon", ticket); icon >= 0) {
    sc.show(icon);
    const std::string key = club_achievement_icon_key(a.desc);
    std::array<float, 4> uv{};
    if (ui4::texture(key, uv)) sc.at(icon).texture = key;
  }
  if (const int name = sc.node("AchievementName", ticket); name >= 0) {
    sc.show(name);
    sc.text(name, a.name.empty() ? upper(text_of(club_text::kTitle)) : upper(a.name));
  }
  if (const int desc = sc.node("Description", ticket); desc >= 0) {
    sc.show(desc);
    sc.text(desc, sc.wrap(desc, club_achievement_desc(a), kTicketDescWidth));
  }
  sc.hide(sc.node("SocialChallengeInfo", ticket));
  sc.hide(sc.node("ViewAll", ticket));
}

void bind_current_car_ticket(SceneScreen& sc, int ticket, const ClubMenuData& d) {
  const SceneDraw& sd = sc.scene();
  const int ach = sc.node("Achievement", ticket);
  sc.hide(sc.node("CarChallengeTicketBase", ach));
  sc.hide(sc.node("CarChallengeTicketMiddle", ach));
  sc.hide(sc.node("AchievementProgress", ach));
  sc.show(sc.node("TicketSingleCarBase", ach));
  sc.show(sc.node("TicketSingleCarOverlay", ach));
  const int list = sc.node("ChallengeList", ach);
  sc.show(list);
  for (int i = 0; i < 6; ++i) {
    const int row = child(sd, list, "Challenge" + std::to_string(i + 1));
    if (row < 0) continue;
    if (size_t(i) >= d.challenges.size()) {
      sc.hide(row);
      continue;
    }
    const auto& c = d.challenges[size_t(i)];
    show_tree(sc, row);
    const int medal = child(sd, row, "Medal");
    sc.text(child(sd, medal, "TEXT_CHALLENGE_NUMBER"), std::to_string(i + 1));
    if (c.completed)
      sc.hide(child(sd, medal, "MedalGrey"));
    else
      sc.hide(child(sd, medal, "Medal"));
    sc.text(child(sd, row, "YourGamertag"), upper(c.title));
  }
  const ClubCarEntry* car =
      d.current >= 0 && size_t(d.current) < d.garage.size() ? &d.garage[size_t(d.current)] : nullptr;
  if (const int name = sc.node("AchievementName", ticket); name >= 0) {
    sc.show(name);
    sc.text(name, upper(text_of(club_text::kCurrentChallenges)));
  }
  sc.text(sc.node("Gamerscore", ticket),
          car ? std::to_string(car->medals.earned) + "/" + std::to_string(car->medals.available) : std::string());
  sc.hide(sc.node("Gicon", ticket));
  sc.hide(sc.node("Description", ticket));
  sc.hide(sc.node("SocialChallengeInfo", ticket));
  sc.hide(sc.node("ViewAll", ticket));
  sc.hide(sc.node("AchievementIcon", ticket));
}

void bind_view_all_ticket(SceneScreen& sc, int ticket, const ClubMenuData& d) {
  sc.hide(sc.node("Achievement", ticket));
  sc.hide(sc.node("SocialChallengeInfo", ticket));
  sc.hide(sc.node("Gamerscore", ticket));
  sc.hide(sc.node("Gicon", ticket));
  sc.hide(sc.node("AchievementIcon", ticket));
  sc.hide(sc.node("Description", ticket));
  const int all = sc.node("ViewAll", ticket);
  sc.show(all);
  sc.text(sc.node("Gamertag", all), upper(text_of(club_text::kAllChallenges)));
  sc.text(sc.node("MedalValue", all), std::to_string(d.stats.total_medals));
  if (const int name = sc.node("AchievementName", ticket); name >= 0) sc.hide(name);
}

void bind_leaderboard_ticket(SceneScreen& sc, int ticket, const ClubMenuData& d) {
  sc.hide(sc.node("Achievement", ticket));
  sc.hide(sc.node("ViewAll", ticket));
  sc.hide(sc.node("Gamerscore", ticket));
  sc.hide(sc.node("Gicon", ticket));
  sc.hide(sc.node("AchievementIcon", ticket));
  sc.hide(sc.node("Description", ticket));
  const int social = sc.node("SocialChallengeInfo", ticket);
  if (social >= 0) {
    show_tree(sc, social);
    // Find player rank and top rival from leaderboard snapshot.
    std::vector<const ClubLeaderboardRow*> sorted;
    sorted.reserve(d.leaderboard.size());
    for (const auto& r : d.leaderboard) sorted.push_back(&r);
    std::stable_sort(sorted.begin(), sorted.end(), [](const ClubLeaderboardRow* a, const ClubLeaderboardRow* b) {
      if (a->medals != b->medals) return a->medals > b->medals;
      return a->is_player && !b->is_player;
    });
    int player_rank = 1;
    std::string rival_line = "FESTIVAL STARS";
    for (size_t i = 0; i < sorted.size(); ++i) {
      if (sorted[i]->is_player) player_rank = int(i) + 1;
      else if (rival_line == "FESTIVAL STARS")
        rival_line = upper(sorted[i]->player) + "  " + std::to_string(sorted[i]->medals);
    }
    sc.text(sc.node("RivalGamertag", social), rival_line);
    sc.text(sc.node("YourGamertag", social),
            "YOU  #" + std::to_string(player_rank) + "  (" + std::to_string(d.stats.total_medals) + ")");
    sc.text(sc.node("MedalsRequired/Tape/medalsavailable", social), "1000 CLUB LEADERBOARD");
  }
  if (const int name = sc.node("AchievementName", ticket); name >= 0) {
    sc.show(name);
    sc.text(name, "1000 CLUB LEADERBOARD");
  }
}

// The ticket picture's window in its CarImage model (club_home.png: the
// render runs from under the card's top band down to the gold edge, inside
// the card's sides).
constexpr float kPictureTop = 0.13f, kPictureBottom = 0.75f, kPictureInset = 0.02f;

int64_t ticket_car_id(const ClubMenuData& d) {
  if (d.current >= 0 && size_t(d.current) < d.garage.size()) return d.garage[size_t(d.current)].car_id;
  return 0;
}

bool draw_home(ui::List& l, const ClubMenu& m, const ClubMenuData& d, float w, float h, const DriveHud* hud) {
  SceneScreen sc(kClubHomeScene);
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  sc.bindings().fit_text = false;
  hide_scene_button_bar(sc);
  player_bar(sc, hud);
  sc.text(sc.node("TitleTape/Group/TitleTapeText"), upper(text_of(club_text::kTitle)));
  const auto tickets = ClubMenu::hub_tickets(d);
  const int sel = std::clamp(m.home, 0, std::max(0, int(tickets.size()) - 1));
  const SceneFrame f = SceneScreen::frame(w, h);
  struct Picture {
    int img = -1;
    int64_t id = 0;
    std::vector<int> over;  // the ticket's nodes drawn again over it
  };
  struct TicketHit {
    int img = -1;
    int idx = 0;
  };
  std::vector<Picture> pictures;
  std::vector<TicketHit> ticket_hits;
  for (int s = 0; s < kTicketSlots; ++s) {
    const int slot = sc.node("Ticket" + std::to_string(s + 1));
    if (slot < 0) continue;
    const int i = sel + (s - kFocusSlot);
    if (i < 0 || i >= int(tickets.size())) {
      sc.hide(slot);
      continue;
    }
    const int ticket = sc.node("VisibilityGroup/Ticket", slot);
    if (s != kFocusSlot) sc.at(slot).alpha = 0.58f;
    sc.hide(sc.node("TicketLoading", ticket));
    sc.hide(sc.node("WAIT_SPINNER", ticket));
    int64_t card_car_id = 0;
    const auto& ht = tickets[size_t(i)];
    switch (ht.kind) {
      case ClubMenu::Ticket::kAchievement: {
        const int a = ht.achievement_index >= 0 ? ht.achievement_index : ClubMenu::next_achievement(d);
        if (a >= 0 && size_t(a) < d.achievements.size()) {
          bind_achievement_ticket(sc, ticket, d.achievements[size_t(a)]);
          card_car_id = achievement_recommend_car_id(d, d.achievements[size_t(a)].id);
        }
        break;
      }
      case ClubMenu::Ticket::kCurrentCar:
        bind_current_car_ticket(sc, ticket, d);
        card_car_id = ticket_car_id(d);
        break;
      case ClubMenu::Ticket::kViewAll:
        bind_view_all_ticket(sc, ticket, d);
        break;
      case ClubMenu::Ticket::kLeaderboard:
        bind_leaderboard_ticket(sc, ticket, d);
        break;
    }
    const int img = sc.node("CarImage", ticket);
    if (img >= 0) {
      ticket_hits.push_back({img, i});
      if (ht.kind == ClubMenu::Ticket::kCurrentCar || ht.kind == ClubMenu::Ticket::kAchievement) {
        const std::string rec_key = club_recommendation_key(card_car_id);
        std::array<float, 4> rec_uv{};
        if (!rec_key.empty() && ui4::texture(rec_key, rec_uv)) {
          // Retail 2700_pri_65 recommendation photo bound directly onto CarImage.
          sc.show(img);
          sc.at(img).texture = rec_key;
          if (ht.kind == ClubMenu::Ticket::kCurrentCar) sc.hide(child(sd, ticket, "bg"));
        } else if (card_car_id > 0 && ht.kind == ClubMenu::Ticket::kCurrentCar) {
          Picture p{img, card_car_id, {}};
          for (const char* over : {"AchievementName", "Gamerscore", "Gicon"}) {
            const int n = sc.node(over, ticket);
            if (n < 0) continue;
            const auto it = sc.bindings().by_node.find(n);
            if (it != sc.bindings().by_node.end() && it->second.visible == false) continue;
            p.over.push_back(n);
          }
          pictures.push_back(std::move(p));
          sc.hide(img);
          sc.hide(child(sd, ticket, "bg"));
        } else {
          sc.hide(img);
        }
      } else {
        sc.hide(img);
      }
    }
  }
  draw_club_backdrop(l, w, h);
  sc.draw(l, f);
  for (const auto& p : pictures) {
    const auto r = sd.rect(p.img);
    const float top = r[1] + kPictureTop * (r[3] - r[1]), bottom = r[1] + kPictureBottom * (r[3] - r[1]);
    const float inset = kPictureInset * (r[2] - r[0]);
    const float x0 = f.x(r[0] + inset), y0 = f.y(top), x1 = f.x(r[2] - inset), y1 = f.y(bottom);
    const float bw = x1 - x0, bh = y1 - y0;
    float tw = bw;
    float th = tw * (160.0f / 288.0f);
    if (th > bh) {
      th = bh;
      tw = th * (288.0f / 160.0f);
    }
    const float mx = 0.5f * (x0 + x1), my = 0.5f * (y0 + y1);
    ui4::car_thumbnail(l, mx - 0.5f * tw, my - 0.5f * th, mx + 0.5f * tw, my + 0.5f * th, p.id);
    for (int n : p.over) sc.draw(l, f, n);
  }
  if (m.popup == ClubMenu::Popup::kNone) {
    for (const auto& th : ticket_hits) {
      const auto r = sd.rect(th.img);
      l.add_hit(f.x(r[0]), f.y(r[1]), f.x(r[2]), f.y(r[3]), ui::kHitRow, th.idx);
    }
    ui4::button_bar(l, {{"A", text_of(club_text::kSelect)}, {"B", text_of(club_text::kBack)}}, w, h);
  }
  return true;
}

// --- H_CAR_CHALLENGE_ACHIEVEMENTS ----------------------------------------------

constexpr int kAchievementRows = 6;
constexpr float kRowFocused = 1.0f, kRowIdle = 0.78f;
constexpr float kDescriptionWidth = 360.0f;

bool draw_achievements(ui::List& l, const ClubMenu& m, const ClubMenuData& d, float w, float h, const DriveHud* hud) {
  SceneScreen sc(kClubAchievementsScene);
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  sc.bindings().fit_text = false;
  hide_scene_button_bar(sc);
  player_bar(sc, hud);
  sc.text(sc.node("TitleTape/Group/TitleTapeText"), upper(text_of(club_text::kAchievements)));
  const int n = int(d.achievements.size());
  const int sel = std::clamp(m.achievement, 0, std::max(0, n - 1));
  const int first = window_first(sel, n, kAchievementRows);
  const int bars = sc.node("MenuBars");
  const SceneFrame f = SceneScreen::frame(w, h);
  struct RowHit {
    std::array<float, 4> rect{};
    int idx = 0;
  };
  struct FallbackRowCard {
    float y0 = 0.0f, y1 = 0.0f;
    bool focused = false;
  };
  std::vector<RowHit> row_hits;
  std::vector<FallbackRowCard> fallback_cards;
  for (int r = 0; r < kAchievementRows; ++r) {
    const int bar = sc.node(r == 0 ? std::string("AchievementBar") : "AchievementBar" + std::to_string(r + 1), bars);
    if (bar < 0) continue;
    const int i = first + r;
    if (i >= n) {
      sc.hide(bar);
      continue;
    }
    const auto& a = d.achievements[size_t(i)];
    const bool focused = (i == sel);
    const float row_alpha = focused ? kRowFocused : kRowIdle;
    const int det = child(sd, bar, "AchievementDetail");
    show_tree(sc, det, row_alpha);
    const int icon = child(sd, bar, "AchievementIcon");
    const auto ir = (icon >= 0) ? sd.rect(icon) : sd.rect(bar);
    const float row_cy = 0.5f * (ir[1] + ir[3]);
    const float row_h = std::max(44.0f, ir[3] - ir[1]);
    // Align Sponsor_Back/BigPane01 cleanly behind each row (x = 152..786, centered
    // vertically on the row), tinting focused rows Horizon pink and unfocused rows
    // dark charcoal; fall back to FH1 tilted brush cards if Sponsor_Back lacks row bounds.
    const int sb = child(sd, bar, "Sponsor_Back");
    const int sb_pane = (sb >= 0) ? child(sd, sb, "BigPane01") : -1;
    const int sb_target = (sb_pane >= 0) ? sb_pane : sb;
    std::array<float, 4> sbr{};
    bool sb_cropped = false;
    const bool has_sb = sb_target >= 0 && scene_node_cropped_rect(sd, sb_target, sbr, &sb_cropped) &&
                        (sbr[2] - sbr[0]) >= 300.0f && (sbr[2] - sbr[0]) <= 760.0f &&
                        (sbr[3] - sbr[1]) >= 36.0f && (sbr[3] - sbr[1]) <= 120.0f;
    const uint32_t row_bg_col = focused ? ui4::kPink : ui::rgba(28, 30, 34, 225);
    if (has_sb) {
      sc.show(sb, 1.0f);
      sc.at(sb).dx = 0.5f * (152.0f + 786.0f) - 0.5f * (sbr[0] + sbr[2]);
      sc.at(sb).dy = row_cy - 0.5f * (sbr[1] + sbr[3]);
      sc.show(sb_target, 1.0f);
      sc.at(sb_target).tint = row_bg_col;
    } else {
      if (sb >= 0) sc.hide(sb);
      const float card_h = std::max(58.0f, row_h + 14.0f);
      fallback_cards.push_back({row_cy - 0.5f * card_h, row_cy + 0.5f * card_h, focused});
    }
    if (icon >= 0) {
      sc.show(icon, row_alpha);
      const std::string key = club_achievement_icon_key(a.desc);
      std::array<float, 4> uv{};
      if (ui4::texture(key, uv)) sc.at(icon).texture = key;
    }
    sc.text(child(sd, det, "TEXT_ACH_TITLE"), a.name.empty() ? club_achievement_desc(a) : upper(a.name));
    sc.text(child(sd, det, "TEXT_REQUIRED"), a.unlocked ? std::string() : club_required_text(a));
    sc.text(child(sd, det, "TEXT_GAMERPOINTS"), std::to_string(a.gamerscore));
    const int pb = child(sd, det, "ProgressBar");
    if (pb >= 0) {
      const int fill = child(sd, pb, "ProgressBar");
      const double frac = a.target > 0 ? std::clamp(double(a.have) / double(a.target), 0.0, 1.0) : 0.0;
      if (fill >= 0) {
        if (frac <= 1e-4) {
          sc.hide(fill);
        } else {
          // Drive ProgressBar via UV shift (tex0_u from 0.638 at 0% to 0.0 at 100%
          // per BGF PROGRESS slide) instead of X-stretching a m[12]=1.0 quad.
          sc.show(fill, row_alpha);
          sc.bindings().anim[fill].tex0_u = 0.638f * (1.0f - float(frac));
        }
      }
    }
    // Row hitbox spanning from the achievement icon to the right edge of the progress bar.
    if (icon >= 0) {
      float x1 = std::max(786.0f, ir[2] + 570.0f);
      if (const int pbg = child(sd, pb, "ProgressBarBG"); pbg >= 0) x1 = std::max(x1, sd.rect(pbg)[2]);
      row_hits.push_back({{std::min(152.0f, ir[0]), ir[1], x1, ir[3]}, i});
    }
  }
  if (n > 0) {
    const auto& a = d.achievements[size_t(sel)];
    const int box = sc.node("DescriptionBox");
    sc.text(sc.node("TEXT_ACH_TITLE", box), a.name.empty() ? upper(text_of(club_text::kTitle)) : upper(a.name));
    const int desc = sc.node("TEXT_ACH_DESCRIPTION", box);
    sc.text(desc, sc.wrap(desc, club_achievement_desc(a), kDescriptionWidth));
  }
  animate_nav_indicator(sc, sc.node("NAV_POSITION_INDICATOR"), sel, n);
  draw_club_backdrop(l, w, h);
  for (const auto& card : fallback_cards) {
    const float cx = f.x(0.5f * (152.0f + 786.0f));
    const float cy = f.y(0.5f * (card.y0 + card.y1));
    l.turn(cx, cy, ui4::kTiltRad);
    ui4::brush(l, f.x(152.0f), f.y(card.y0), f.x(786.0f), f.y(card.y1),
               card.focused ? ui4::kPink : ui::rgba(28, 30, 34, 225), true);
    l.unturn();
  }
  sc.draw(l, f);
  if (m.popup == ClubMenu::Popup::kNone) {
    for (const auto& rh : row_hits) {
      l.add_hit(f.x(rh.rect[0]), f.y(rh.rect[1]), f.x(rh.rect[2]), f.y(rh.rect[3]), ui::kHitRow, rh.idx);
    }
    ui4::button_bar(l, {{"A", text_of(club_text::kSelect)}, {"B", text_of(club_text::kBack)}}, w, h);
  }
  return true;
}

// --- H_CAR_CHALLENGE_BUY_MFRSELECT: VIEW ALL manufacturers ---------------------

constexpr float kMfrStatBarLen = 220.0f;
constexpr uint32_t kTileDim = ui::rgba(206, 206, 206);

bool draw_mfr_select(ui::List& l, const ClubMenu& m, const ClubMenuData& d, float w, float h, const DriveHud* hud) {
  SceneScreen sc(kClubMfrSelectScene);
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  const SceneFrame f = SceneScreen::frame(w, h);
  sc.bindings().fit_text = false;
  hide_scene_button_bar(sc);
  player_bar(sc, hud);

  const int back_pane = sc.node("Back_Pane");
  const int hi_pane = sc.node("H_CAR_CHALLENGE_MANUFACTURER_LIST/HIGHLIGHT/BigPane01");
  std::array<float, 4> bp_rect{};
  bool bp_cropped = false;
  const bool has_bp = back_pane >= 0 && scene_node_cropped_rect(sd, back_pane, bp_rect, &bp_cropped) &&
                      (bp_rect[2] - bp_rect[0]) >= 400.0f && (bp_rect[3] - bp_rect[1]) >= 80.0f &&
                      (bp_cropped || (bp_rect[3] - bp_rect[1]) <= 420.0f);
  if (back_pane >= 0 && !has_bp) sc.hide(back_pane);
  std::array<float, 4> hp_rect{};
  bool hp_cropped = false;
  const bool has_hp = hi_pane >= 0 && scene_node_cropped_rect(sd, hi_pane, hp_rect, &hp_cropped) &&
                      (hp_rect[2] - hp_rect[0]) >= 100.0f && (hp_rect[3] - hp_rect[1]) >= 60.0f &&
                      (hp_cropped || (hp_rect[3] - hp_rect[1]) <= 360.0f);
  if (hi_pane >= 0 && !has_hp) sc.hide(hi_pane);

  sc.text(sc.node("TitleTape/Group/TitleTapeText"), upper(text_of(club_text::kMfrSelect)));

  const int n = int(d.makes.size());
  const int sel = std::clamp(m.mfr, 0, std::max(0, n - 1));
  const int strip = sc.node("H_CAR_CHALLENGE_MANUFACTURER_LIST");
  struct MfrLabel {
    float cx = 0.0f, cy = 0.0f;
    std::string text;
    bool selected = false;
  };
  struct MfrHit {
    std::array<float, 4> rect{};
    int idx = 0;
  };
  struct MfrCardFallback {
    std::array<float, 4> rect{};
    bool selected = false;
    bool draw_bg = false;
    bool draw_hi = false;
  };
  std::vector<MfrLabel> labels;
  std::vector<MfrHit> hits;
  std::vector<MfrCardFallback> card_fallbacks;

  for (int k = 0; k < kCarListSlots; ++k) {
    const int item = sc.node("Group/CAR_LIST_ITEM_" + std::to_string(k), strip);
    if (item < 0) continue;
    const int ti = sel + k - kCarListCursorSlot;
    if (ti < 0 || ti >= n) {
      sc.hide(item);
      continue;
    }
    const ClubMakeEntry& mk = d.makes[size_t(ti)];
    const bool selected = (ti == sel);
    const int icons = child(sd, item, "Icons");
    if (icons >= 0) {
      sc.show(icons);
      for (const char* hide_ic : {"DLC_ICON", "NEW_ICON", "Car_Lock_LG", "COMMON_LOADING_ICON_B"}) {
        sc.hide(child(sd, icons, hide_ic));
      }
      const int mc = child(sd, icons, "MedalCount");
      if (mc >= 0) {
        sc.show(mc);
        const int ctr = child(sd, mc, "MedalCounter");
        show_tree(sc, ctr);
        sc.text(child(sd, ctr, "TEXT_CURSOR2"),
                std::to_string(mk.medals_earned) + "/" + std::to_string(mk.medals_total));
        const int done_ic = child(sd, mc, "MedalComplete");
        if (mk.medals_total > 0 && mk.medals_earned >= mk.medals_total)
          sc.show(done_ic);
        else
          sc.hide(done_ic);
      }
    }
    const int bg = child(sd, item, "BG");
    const int tile_bp = child(sd, bg, "BigPane01");
    std::array<float, 4> tbp_rect{};
    bool tbp_cropped = false;
    const bool has_tile_bp = tile_bp >= 0 && scene_node_cropped_rect(sd, tile_bp, tbp_rect, &tbp_cropped) &&
                             (tbp_rect[2] - tbp_rect[0]) >= 60.0f && (tbp_rect[2] - tbp_rect[0]) <= 360.0f &&
                             (tbp_rect[3] - tbp_rect[1]) >= 50.0f && (tbp_rect[3] - tbp_rect[1]) <= 320.0f &&
                             (tbp_cropped || (tbp_rect[3] - tbp_rect[1]) <= 280.0f);
    if (tile_bp >= 0 && !has_tile_bp) sc.hide(tile_bp);
    const int image = child(sd, item, "IMAGE");
    const int logo = child(sd, image, "MANU_LOGO");
    const int pic = child(sd, logo, "MANU_IMAGE");
    std::array<float, 4> logo_uv{};
    const bool has_logo = !mk.logo.empty() && pic >= 0 && ui4::texture(mk.logo, logo_uv);
    if (has_logo) {
      sc.at(image).alpha = 1.0f;
      sc.at(logo).alpha = 1.0f;
      NodeOverride& o = sc.at(pic);
      o.alpha = 1.0f;
      o.texture = mk.logo;
      if (!selected) o.tint = kTileDim;
    } else {
      sc.hide(image);
    }
    if (const int filler = child(sd, bg, "Filler"); filler >= 0) {
      const auto r = sd.rect(filler);
      const float cx = 0.5f * (r[0] + r[2]), cy = 0.5f * (r[1] + r[3]);
      if (!has_logo) labels.push_back({cx, cy, mk.name, selected});
      hits.push_back({r, ti});
      if (!has_tile_bp || (selected && !has_hp)) {
        card_fallbacks.push_back({r, selected, !has_tile_bp, selected && !has_hp});
      }
    }
  }

  const int hl = sc.node("H_CAR_CHALLENGE_MANUFACTURER_LIST/HIGHLIGHT");
  bool need_panel_fallback = false;
  std::array<float, 4> panel_fb_rect{};
  if (n > 0) {
    const ClubMakeEntry& mk = d.makes[size_t(sel)];
    sc.text(child(sd, hl, "TEXT_CURSOR"), upper(mk.name));
    const int panel = sc.node("MedalProgressPanel/MedalProgressPanel");
    if (panel >= 0) {
      sc.show(panel);
      const int panel_bp = sc.node("BG/BigPane01", panel);
      std::array<float, 4> pbp_rect{};
      bool pbp_cropped = false;
      const bool has_panel_bp = panel_bp >= 0 && scene_node_cropped_rect(sd, panel_bp, pbp_rect, &pbp_cropped) &&
                                (pbp_rect[2] - pbp_rect[0]) >= 120.0f && (pbp_rect[2] - pbp_rect[0]) <= 760.0f &&
                                (pbp_rect[3] - pbp_rect[1]) >= 60.0f && (pbp_rect[3] - pbp_rect[1]) <= 420.0f &&
                                (pbp_cropped || (pbp_rect[3] - pbp_rect[1]) <= 360.0f);
      if (panel_bp >= 0 && !has_panel_bp) {
        sc.hide(panel_bp);
        need_panel_fallback = true;
        const int ttl_n = sc.node("TitleBar", panel);
        const auto tr = (ttl_n >= 0) ? sd.rect(ttl_n) : sd.rect(panel);
        panel_fb_rect = {tr[0] - 12.0f, tr[1] - 8.0f, std::max(tr[2] + 12.0f, tr[0] + 340.0f), tr[1] + 146.0f};
      }
      const int ttl = sc.node("TitleBar/TEXT_TITLE", panel);
      sc.text(ttl, upper(mk.name));
      if (ttl >= 0) sc.at(ttl).tint = kInk;
      const double frac = mk.medals_total > 0 ? std::clamp(double(mk.medals_earned) / double(mk.medals_total), 0.0, 1.0)
                                              : 0.0;
      sc.text(child(sd, panel, "Progress"),
              std::to_string(mk.cars_owned) + "/" + std::to_string(mk.cars_total) + " OWNED");
      sc.text(child(sd, panel, "MedalTotal"),
              std::to_string(mk.medals_earned) + "/" + std::to_string(mk.medals_total) + " " +
                  upper(text_of(club_text::kMedals)));
      const int pb = child(sd, panel, "ProgressBar");
      if (pb >= 0) {
        const int fill = sc.node("C_BUY_PROGRESS_BAR/FILL/PROGRESS_BAR_STATIC_BKG/StatBarFill", pb);
        const int empty = sc.node("PROGRESS_BAR_STATIC_BKG/StatBarEmpty", pb);
        if (empty >= 0) sc.at(empty).visible_width = kMfrStatBarLen;
        if (fill >= 0) sc.at(fill).visible_width = float(kMfrStatBarLen * frac);
      }
      const int ribbon = child(sd, panel, "CompleteRibbon");
      if (mk.medals_total > 0 && mk.medals_earned >= mk.medals_total)
        show_tree(sc, ribbon);
      else
        sc.hide(ribbon);
    }
  } else {
    sc.hide(hl);
    sc.hide(sc.node("MedalProgressPanel"));
  }

  draw_club_backdrop(l, w, h);
  if (!has_bp) {
    l.turn(f.x(640.0f), f.y(510.0f), ui4::kTiltRad);
    l.rect(-0.25f * w, f.y(424.0f), 1.25f * w, f.y(596.0f), ui::rgba(10, 12, 16, 150));
    l.unturn();
  }
  for (const auto& cf : card_fallbacks) {
    const float cx = f.x(0.5f * (cf.rect[0] + cf.rect[2]));
    const float cy = f.y(0.5f * (cf.rect[1] + cf.rect[3]));
    l.turn(cx, cy, ui4::kTiltRad);
    if (cf.draw_bg) {
      l.rect(f.x(cf.rect[0]), f.y(cf.rect[1]), f.x(cf.rect[2]), f.y(cf.rect[3]),
             cf.selected ? ui::rgba(36, 38, 44, 232) : ui::rgba(22, 24, 28, 215));
    }
    if (cf.draw_hi) {
      l.frame(f.x(cf.rect[0] - 2.0f), f.y(cf.rect[1] - 2.0f), f.x(cf.rect[2] + 2.0f), f.y(cf.rect[3] + 2.0f),
              ui4::kPink, 2.5f * f.s);
    }
    l.unturn();
  }
  if (need_panel_fallback) {
    const float cx = f.x(0.5f * (panel_fb_rect[0] + panel_fb_rect[2]));
    const float cy = f.y(0.5f * (panel_fb_rect[1] + panel_fb_rect[3]));
    l.turn(cx, cy, ui4::kTiltRad);
    ui4::panel(l, f.x(panel_fb_rect[0]), f.y(panel_fb_rect[1]), f.x(panel_fb_rect[2]), f.y(panel_fb_rect[3]), f.s,
               ui::rgba(22, 24, 28, 230), ui4::kPink);
    l.unturn();
  }
  sc.draw(l, f);
  for (const MfrLabel& lb : labels) {
    l.turn(f.x(lb.cx), f.y(lb.cy), -0.052f);
    ui::TextStyle ts = ui4::style(ui::Font::kD, 18.0f * f.s, lb.selected ? kWhite : kTileDim, ui::Align::kCenter);
    std::string text = upper(lb.text);
    ui4::fit_text(text, ts, 210.0f * f.s, 11.0f * f.s);
    l.text(f.x(lb.cx), f.y(lb.cy) - 9.0f * f.s, text, ts);
    l.unturn();
  }
  if (m.popup == ClubMenu::Popup::kNone) {
    for (const auto& h_it : hits) {
      l.add_hit(f.x(h_it.rect[0]), f.y(h_it.rect[1]), f.x(h_it.rect[2]), f.y(h_it.rect[3]), ui::kHitRow, h_it.idx);
    }
    ui4::button_bar(l, {{"A", text_of(club_text::kSelect)}, {"B", text_of(club_text::kBack)}}, w, h);
  }
  return true;
}

// --- H_CAR_CHALLENGE_BUY_CARSELECT: an achievement's or make's cars -------------

// club_carlist.png: the list's focused tile is CAR_LIST_ITEM_3 (its pink
// cursor and OWNED pill at rest), the cars after it to the right; the
// details panel (name, year and make, class and PI, picture, challenges)
// at the scene's rest; the achievement's text on the title tape.
constexpr int kCarSlots = 7, kCarFocus = 3;
// club_carlist.png's challenge rows are 27.5 px apart (the scene's rest:
// 22.3), and the dark HUDPanel01 behind them runs from under the photo to
// kRowPanelUnder below the last row. The panel's HUDPANEL01 shows only its
// model's top kHudPanelShown (the material's V translate, 0.36 of 512).
constexpr float kRowExtraPitch = 5.2f;
constexpr float kRowPanelTop = 20.0f, kRowPanelUnder = 24.0f;
constexpr float kHudPanelShown = 184.0f;
constexpr float kCarStatBarLen = 144.0f;
constexpr float kClubDrivetrainAt[2] = {1097.0f, 75.0f};
constexpr float kClubDrivetrainHalf[2] = {12.5f, 25.0f};

bool draw_car_list(ui::List& l, const ClubMenu& m, const ClubMenuData& d, float w, float h, const DriveHud* hud) {
  SceneScreen sc(kClubCarListScene);
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  sc.bindings().fit_text = false;
  hide_scene_button_bar(sc);
  player_bar(sc, hud);
  const auto cars = m.listed_cars(d);
  const int n = int(cars.size());
  const int sel = std::clamp(m.car, 0, std::max(0, n - 1));
  const ClubCarEntry* sel_car = (n > 0) ? cars[size_t(sel)] : nullptr;

  // Title tape & subtitle tape.
  const ClubAchievementLine* ach = nullptr;
  if (!m.from_mfr_select && m.filter != 0) {
    for (const auto& a : d.achievements)
      if (a.id == m.filter) ach = &a;
  }
  std::string mfr_title;
  if (m.from_mfr_select) {
    for (const auto& mk : d.makes)
      if (mk.make_id == m.mfr_filter) mfr_title = mk.name;
  }
  const std::string filter_tag =
      (m.car_filter != ClubMenu::CarFilter::kAll) ? std::string(ClubMenu::car_filter_label(m.car_filter)) : std::string();
  const int title_root = sc.node("TitleTape");
  const int title = sc.node("TitleTape/TitleTape");
  if (ach) {
    sc.text(sc.node("TitleTapeText", title), club_achievement_desc(*ach));
    const int sub_txt = sc.node("SubTitle/Group/SubTitleTapeText", title_root);
    std::string sub = !ach->name.empty() ? upper(ach->name) : std::string();
    if (!filter_tag.empty()) sub = sub.empty() ? ("FILTER: " + filter_tag) : (sub + "  [" + filter_tag + "]");
    if (!sub.empty() && sub_txt >= 0) {
      sc.show(sc.node("SubTitle", title_root));
      sc.text(sub_txt, sub);
    } else {
      sc.hide(sub_txt);
    }
    if (const int sub_ic = sc.node("SubTitle/AchievementIcon", title_root); sub_ic >= 0) {
      const std::string key = club_achievement_icon_key(ach->desc);
      std::array<float, 4> uv{};
      if (ui4::texture(key, uv)) {
        sc.show(sub_ic);
        sc.at(sub_ic).texture = key;
      }
    }
  } else if (m.from_mfr_select && !mfr_title.empty()) {
    sc.text(sc.node("TitleTapeText", title), upper(mfr_title));
    const int sub_txt = sc.node("SubTitle/Group/SubTitleTapeText", title_root);
    if (sub_txt >= 0) {
      sc.show(sc.node("SubTitle", title_root));
      std::string sub = std::to_string(n) + (n == 1 ? " CAR" : " CARS");
      if (!filter_tag.empty()) sub = filter_tag + "  -  " + sub;
      sc.text(sub_txt, sub);
    }
    sc.hide(sc.node("SubTitle/AchievementIcon", title_root));
  } else {
    sc.text(sc.node("TitleTapeText", title), upper(text_of(club_text::kAllChallenges)));
    const int sub_txt = sc.node("SubTitle/Group/SubTitleTapeText", title_root);
    if (!filter_tag.empty() && sub_txt >= 0) {
      sc.show(sc.node("SubTitle", title_root));
      sc.text(sub_txt, "FILTER: " + filter_tag + " (" + std::to_string(n) + ")");
    } else {
      sc.hide(sub_txt);
    }
    sc.hide(sc.node("SubTitle/AchievementIcon", title_root));
  }

  // PURCHASED badge & PACK_NAME badge.
  const int purchased = sc.node("PURCHASED");
  if (sel_car && sel_car->owned && purchased >= 0) {
    show_tree(sc, purchased);
    sc.text(child(sd, purchased, "TEXT_PACKNAME"), upper(text_of(club_text::kOwned)));
  } else {
    sc.hide(purchased);
  }
  const int pack_node = sc.node("PACK_NAME");
  if (sel_car && !sel_car->pack_name.empty() && pack_node >= 0) {
    show_tree(sc, pack_node);
    sc.text(child(sd, pack_node, "TEXT_PACKNAME"), upper(sel_car->pack_name));
    sc.hide(child(sd, pack_node, "TEXT_PACK"));
  } else {
    sc.hide(pack_node);
  }

  const SceneFrame f = SceneScreen::frame(w, h);
  const int back_pane = sc.node("Back_Pane");
  std::array<float, 4> bp_rect{};
  bool bp_cropped = false;
  const bool has_bp = back_pane >= 0 && scene_node_cropped_rect(sd, back_pane, bp_rect, &bp_cropped) &&
                      (bp_rect[2] - bp_rect[0]) >= 400.0f && (bp_rect[3] - bp_rect[1]) >= 80.0f &&
                      (bp_cropped || (bp_rect[3] - bp_rect[1]) <= 420.0f);
  if (back_pane >= 0 && !has_bp) sc.hide(back_pane);

  const int hl = sc.node("HIGHLIGHT");
  const int hi_pane = child(sd, hl, "BigPane01");
  std::array<float, 4> hp_rect{};
  bool hp_cropped = false;
  const bool has_hp = hi_pane >= 0 && scene_node_cropped_rect(sd, hi_pane, hp_rect, &hp_cropped) &&
                      (hp_rect[2] - hp_rect[0]) >= 100.0f && (hp_rect[2] - hp_rect[0]) <= 380.0f &&
                      (hp_rect[3] - hp_rect[1]) >= 60.0f && (hp_rect[3] - hp_rect[1]) <= 360.0f &&
                      (hp_cropped || (hp_rect[3] - hp_rect[1]) <= 340.0f);
  if (hi_pane >= 0 && !has_hp) sc.hide(hi_pane);

  const int group = sc.node("H_CAR_CHALLENGE_CAR_LIST/Group");
  struct ClubTileDraw {
    int img = -1;
    int icons = -1;
    int64_t id = 0;
    int list_index = 0;
    bool owned = true;
  };
  struct ClubTileFallback {
    std::array<float, 4> rect{};
    bool focused = false;
    bool draw_bg = false;
    bool draw_hi = false;
  };
  std::vector<ClubTileDraw> tiles;
  std::vector<ClubTileFallback> tile_fallbacks;
  for (int s = 0; s < kCarSlots; ++s) {
    const int item = child(sd, group, "CAR_LIST_ITEM_" + std::to_string(s));
    if (item < 0) continue;
    const int i = sel + (s - kCarFocus);
    const int bg = child(sd, item, "BG");
    const int tile_bp = child(sd, bg, "BigPane01");
    std::array<float, 4> tbp_rect{};
    bool tbp_cropped = false;
    const bool has_tile_bp = tile_bp >= 0 && scene_node_cropped_rect(sd, tile_bp, tbp_rect, &tbp_cropped) &&
                             (tbp_rect[2] - tbp_rect[0]) >= 60.0f && (tbp_rect[2] - tbp_rect[0]) <= 360.0f &&
                             (tbp_rect[3] - tbp_rect[1]) >= 50.0f && (tbp_rect[3] - tbp_rect[1]) <= 320.0f &&
                             (tbp_cropped || (tbp_rect[3] - tbp_rect[1]) <= 280.0f);
    if (tile_bp >= 0 && !has_tile_bp) sc.hide(tile_bp);
    const int icons = child(sd, item, "Icons"), image = child(sd, item, "IMAGE");
    if (i < 0 || i >= n) {
      sc.hide(icons);
      continue;  // an empty tile (club_carlist.png's left panes)
    }
    const bool focused = (s == kCarFocus);
    const int img_new = child(sd, image, "CAR_IMAGE_NEW");
    if ((!has_tile_bp || (focused && !has_hp)) && img_new >= 0) {
      tile_fallbacks.push_back({sd.rect(img_new), focused, !has_tile_bp, focused && !has_hp});
    }
    const ClubCarEntry& c = *cars[size_t(i)];
    sc.show(icons);
    for (int ic : sd.children_of(icons)) sc.hide(ic);
    if (c.current) {
      sc.show(child(sd, icons, "Ready_Icon"));
    } else if (c.owned) {
      sc.show(child(sd, icons, "Not_Ready_Icon"));
    } else {
      const int lock_ic = child(sd, icons, "Car_Lock_LG");
      sc.show(lock_ic >= 0 ? lock_ic : child(sd, icons, "Undiscovered_Icon"));
    }
    const int small = child(sd, icons, "SmallMedal");
    show_tree(sc, small);
    sc.text(child(sd, small, "TEXT_MEDAL_COUNT"), std::to_string(c.medals.earned));
    sc.text(child(sd, small, "TEXT_MEDAL_TOTAL"), "/" + std::to_string(c.medals.available));
    if (c.medals.available > 0 && c.medals.earned >= c.medals.available) sc.show(child(sd, icons, "MedalComplete"));
    sc.show(image);
    sc.hide(img_new);
    sc.hide(child(sd, image, "CLUB_IMAGE"));
    tiles.push_back({img_new, icons, c.car_id, i, c.owned});
  }

  // The cursor's pill: OWNED for garage cars, BARN FIND for uncollected barn finds, else price / FREE.
  if (sel_car) {
    std::string cursor_txt;
    if (sel_car->owned) {
      cursor_txt = upper(text_of(club_text::kOwned));
    } else if (sel_car->is_barn_find) {
      cursor_txt = "BARN FIND";
    } else if (sel_car->base_cost <= 0) {
      cursor_txt = "FREE";
    } else {
      cursor_txt = car_list_credits(sel_car->base_cost);
    }
    sc.text(child(sd, hl, "TEXT_CURSOR"), cursor_txt);
  } else {
    sc.hide(hl);
  }

  // The details panel (toggles between CHALLENGE_LIST and 5-bar STATS on Y).
  const int stat = sc.node("CarStatsGroup/H_CAR_CHALLENGE_STAT");
  const int clist = sc.node("CHALLENGE_LIST/Group");
  const int stats_node = sc.node("STATS", stat);
  int64_t photo_id = 0;
  if (sel_car) {
    const ClubCarEntry& c = *sel_car;
    photo_id = c.car_id;
    sc.text(sc.node("TitleBar/TEXT_CAR_NAME", stat), c.name);
    const int info = sc.node("INFO", stat);
    sc.text(sc.node("TEXT_MANUFACTURER", info), c.year_make);
    if (const int flag = sc.node("FLAG", info); flag >= 0) {
      std::array<float, 4> fuv{};
      if (!c.flag.empty() && ui4::texture(c.flag, fuv)) {
        sc.show(flag);
        sc.at(flag).texture = c.flag;
      } else {
        sc.hide(flag);
      }
    }
    if (!c.class_letter.empty()) {
      const int pi = sc.node("CLASS_SM/Group/TEXT_PI", info);
      sc.text(pi, std::to_string(c.pi));
      if (pi >= 0) sc.at(pi).tint = kInk;
      if (const int cls = sc.node("CLASS_SM/Group/CLASS_A", info); cls >= 0)
        sc.at(cls).texture = "PICLASS/CLASS_" + upper(c.class_letter);
    } else {
      sc.hide(sc.node("CLASS_SM", info));
    }
    // Scene's DRIVETRAIN rests rotated/flipped in the bars; drawn cleanly below beside CLASS_SM.
    sc.hide(sc.node("DRIVETRAIN", info));

    if (m.car_list_show_stats) {
      sc.hide(sc.node("CHALLENGE_LIST"));
      if (stats_node >= 0) {
        show_tree(sc, stats_node);
        static constexpr const StringRef* kStatNames[5] = {
            &car_list_text::kSpeed, &car_list_text::kHandling, &car_list_text::kAcceleration,
            &car_list_text::kLaunch, &car_list_text::kBraking};
        for (int i = 0; i < 5; ++i) {
          const std::string bars =
              i == 0 ? "CAR_STATS_PERFORMANCE_BARS" : "CAR_STATS_PERFORMANCE_BARS" + std::to_string(i + 1);
          const int grp = sc.node(bars + "/Group", stats_node);
          if (grp < 0) continue;
          const double v = std::clamp(c.stats[size_t(i)], 0.0, 10.0);
          sc.text(child(sd, grp, "TEXT_NAME"), text_of(*kStatNames[i]));
          char buf[16];
          std::snprintf(buf, sizeof buf, "%.1f", v);
          sc.text(child(sd, grp, "TEXT_VALUE"), buf);
          const int bar = child(sd, grp, "Bar");
          const int fill = child(sd, child(sd, child(sd, child(sd, bar, "C_BUY_PROGRESS_BAR"), "FILL"),
                                           "PROGRESS_BAR_STATIC_BKG"),
                                 "StatBarFill");
          const int compare = child(sd, bar, "C_BUY_PROGRESS_BAR_BKG");
          const int empty = child(sd, child(sd, bar, "PROGRESS_BAR_STATIC_BKG"), "StatBarEmpty");
          sc.hide(compare);
          if (empty >= 0) sc.at(empty).visible_width = kCarStatBarLen;
          if (fill >= 0) sc.at(fill).visible_width = float(kCarStatBarLen * v / 10.0);
        }
      }
    } else {
      sc.hide(stats_node);
      float last_row_y = 0.0f;
      for (int r = 0; r < 6; ++r) {
        const int row = child(sd, clist, "H_CAR_CHALLENGE_STAT_BARS_" + std::to_string(r + 1));
        if (row < 0) continue;
        if (size_t(r) >= c.challenge_titles.size()) {
          sc.hide(row);
          continue;
        }
        sc.at(row).dy = kRowExtraPitch * float(r);
        last_row_y = sd.at(row)[1] + kRowExtraPitch * float(r);
        const bool done = size_t(r) < c.completed.size() && c.completed[size_t(r)];
        sc.text(child(sd, row, "TEXT_NAME"), upper(c.challenge_titles[size_t(r)]));
        sc.text(child(sd, row, "TEXT_NAME2"), std::to_string(r + 1));
        if (done) {
          sc.show(child(sd, row, "MedalSmall"));
          sc.hide(child(sd, row, "MedalMenuInactive"));
        } else {
          sc.hide(child(sd, row, "MedalSmall"));
          sc.show(child(sd, row, "MedalMenuInactive"));
        }
      }
      if (const int panel = sc.node("BG/HUDPanel01", stat); panel >= 0 && last_row_y > 0.0f) {
        const auto rc = sd.rect(panel);
        const float s = std::max(0.1f, (last_row_y + kRowPanelUnder - kRowPanelTop) / kHudPanelShown);
        sc.at(panel).stretch_y = s;
        sc.at(panel).dy = kRowPanelTop - (0.5f * (rc[1] + rc[3]) - 0.5f * s * (rc[3] - rc[1]));
      }
    }
  } else {
    sc.hide(sc.node("CarStatsGroup"));
    sc.hide(sc.node("CHALLENGE_LIST"));
    sc.hide(sc.node("CAR"));
  }
  if (const int thumb = sc.node("CAR/Car_Thumb_"); thumb >= 0 && photo_id > 0) sc.hide(thumb);
  draw_club_backdrop(l, w, h);
  if (!has_bp) {
    l.turn(f.x(640.0f), f.y(510.0f), ui4::kTiltRad);
    l.rect(-0.25f * w, f.y(424.0f), 1.25f * w, f.y(596.0f), ui::rgba(10, 12, 16, 150));
    l.unturn();
  }
  for (const auto& tf : tile_fallbacks) {
    const float cx = f.x(0.5f * (tf.rect[0] + tf.rect[2]));
    const float cy = f.y(0.5f * (tf.rect[1] + tf.rect[3]));
    l.turn(cx, cy, ui4::kTiltRad);
    if (tf.draw_bg) {
      l.rect(f.x(tf.rect[0]), f.y(tf.rect[1]), f.x(tf.rect[2]), f.y(tf.rect[3]),
             tf.focused ? ui::rgba(36, 38, 44, 232) : ui::rgba(22, 24, 28, 215));
    }
    if (tf.draw_hi) {
      l.frame(f.x(tf.rect[0] - 2.0f), f.y(tf.rect[1] - 2.0f), f.x(tf.rect[2] + 2.0f), f.y(tf.rect[3] + 2.0f),
              ui4::kPink, 2.5f * f.s);
    }
    l.unturn();
  }
  sc.draw(l, f);
  for (const auto& t : tiles) {
    const auto r = sd.rect(t.img);
    const float cx = 0.5f * (r[0] + r[2]), cy = 0.5f * (r[1] + r[3]);
    const float x0 = f.x(r[0]), y0 = f.y(r[1]), x1 = f.x(r[2]), y1 = f.y(r[3]);
    const float bw = x1 - x0, bh = y1 - y0;
    float tw = bw * 0.96f;
    float th = tw * (160.0f / 288.0f);
    if (th > bh * 0.96f) {
      th = bh * 0.96f;
      tw = th * (288.0f / 160.0f);
    }
    const float mx = 0.5f * (x0 + x1), by = y0 + bh * 0.96f;
    l.turn(f.x(cx), f.y(cy), -0.052f);
    ui4::car_thumbnail(l, mx - 0.5f * tw, by - th, mx + 0.5f * tw, by, t.id, t.owned ? kWhite : kTileDim);
    l.unturn();
    if (t.icons >= 0) sc.draw(l, f, t.icons);
    if (m.popup == ClubMenu::Popup::kNone) l.add_hit(x0, y0, x1, y1, ui::kHitRow, t.list_index);
  }
  if (photo_id > 0) {
    if (const int thumb = sc.node("CAR/Car_Thumb_"); thumb >= 0) {
      const auto r = sd.rect(thumb);
      const float cx = 0.5f * (r[0] + r[2]), cy = 0.5f * (r[1] + r[3]);
      const float x0 = f.x(r[0]), y0 = f.y(r[1]), x1 = f.x(r[2]), y1 = f.y(r[3]);
      const float bw = x1 - x0, bh = y1 - y0;
      l.turn(f.x(cx), f.y(cy), -0.052f);
      std::array<float, 4> bg_uv{};
      if (ui4::texture("COMMON/CARSTATSBACKGROUND", bg_uv) || ui4::texture("KITPARTS/INFINITYCURVE", bg_uv)) {
        l.image(x0, y0, x1, y1, bg_uv);
      }
      const float th = std::min(bh, bw * (288.0f / 608.0f));
      const float tw = th * (608.0f / 288.0f);
      const float mx = 0.5f * (x0 + x1);
      ui4::car_hero_thumbnail(l, mx - 0.5f * tw, y1 - th, mx + 0.5f * tw, y1, photo_id);
      l.unturn();
    }
    if (sel_car && sel_car->drive_type > 0) {
      const char* dt_code = drivetrain_code(sel_car->drive_type, sel_car->engine_placement);
      std::array<float, 4> uv{};
      const std::string dt_tex = drivetrain_texture(sel_car->drive_type, sel_car->engine_placement);
      const bool has_dt_icon = !dt_tex.empty() && ui4::texture(dt_tex, uv);
      if (dt_code && *dt_code) {
        const float bx = kClubDrivetrainAt[0], by = kClubDrivetrainAt[1];
        if (has_dt_icon) {
          l.image_rotated(f.x(bx - 36.0f), f.y(by + 2.0f), kClubDrivetrainHalf[0] * 0.85f * f.s,
                          kClubDrivetrainHalf[1] * 0.85f * f.s, -1.5708f - 0.052f, uv);
        }
        l.turn(f.x(bx), f.y(by), -0.052f);
        const float hw = 18.0f * f.s, hh = 10.0f * f.s;
        l.rect(f.x(bx) - hw, f.y(by) - hh, f.x(bx) + hw, f.y(by) + hh, ui::rgba(22, 24, 28, 238));
        l.frame(f.x(bx) - hw, f.y(by) - hh, f.x(bx) + hw, f.y(by) + hh, ui::rgba(255, 255, 255, 110), 1.0f * f.s);
        l.text(f.x(bx), f.y(by) - 6.0f * f.s, dt_code,
               ui4::style(ui::Font::kE, 11.5f * f.s, kWhite, ui::Align::kCenter));
        l.unturn();
      } else if (has_dt_icon) {
        l.image_rotated(f.x(kClubDrivetrainAt[0]), f.y(kClubDrivetrainAt[1]), kClubDrivetrainHalf[0] * f.s,
                        kClubDrivetrainHalf[1] * f.s, -1.5708f - 0.052f, uv);
      }
    }
  }
  if (m.popup == ClubMenu::Popup::kNone) {
    const std::string a_label = (sel_car && !sel_car->owned)
                                    ? (sel_car->is_barn_find ? std::string("BARN FIND") : std::string("BUY CAR"))
                                    : text_of(club_text::kSelectCar);
    const std::string f_label = std::string("FILTER: ") + ClubMenu::car_filter_label(m.car_filter);
    ui4::button_bar(l,
                    {{"A", a_label},
                     {"Y", text_of(club_text::kToggle)},
                     {"X", f_label},
                     {"B", text_of(club_text::kBack)}},
                    w, h);
  }
  return true;
}

// --- H_CAR_CHALLENGE_DETAILS: a car's challenges --------------------------------

constexpr int kDetailRows = 6;
constexpr float kDetailWidth = 420.0f;
constexpr float kSmallTapeLift = -28.0f;

bool draw_details(ui::List& l, const ClubMenu& m, const ClubMenuData& d, float w, float h, const DriveHud* hud) {
  SceneScreen sc(kClubDetailsScene);
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  const SceneFrame f = SceneScreen::frame(w, h);
  sc.bindings().fit_text = false;
  hide_scene_button_bar(sc);
  player_bar(sc, hud);
  const ClubCarEntry* car = m.details_car_entry(d);
  const auto& challenges = m.details_challenges(d);
  sc.text(sc.node("TitleTapeSmall/Group/TitleTapeText"), upper(text_of(club_text::kCurrentChallenges)));
  if (const int small = sc.node("TitleTapeSmall"); small >= 0) sc.at(small).dy = kSmallTapeLift;
  sc.text(sc.node("TitleTape/Group/TitleTapeText"), car ? upper(car->name) : std::string());
  const int list = sc.node("Challenge_List/ChallengeList");
  sc.text(sc.node("TEXT_CHALLENGE_TITLE"), upper(text_of(club_text::kChallenges)));
  sc.hide(sc.node("TEXT_CHALLENGE_DIFFICULTY"));
  const int n = int(challenges.size());
  const int sel = std::clamp(m.detail, 0, std::max(0, n - 1));
  struct DetailHit {
    std::array<float, 4> rect{};
    int idx = 0;
  };
  std::vector<DetailHit> hits;
  for (int r = 0; r < kDetailRows; ++r) {
    const int bar = child(sd, list, r == 0 ? std::string("ChallengeBar") : "ChallengeBar" + std::to_string(r + 1));
    if (bar < 0) continue;
    if (r >= n) {
      sc.hide(bar);
      continue;
    }
    const auto& c = challenges[size_t(r)];
    sc.text(child(sd, bar, "TEXT_CHALLENGE"), upper(c.title));
    sc.hide(child(sd, bar, "TEXT_DIFFICULTY"));
    const int medal = child(sd, bar, "Medal");
    sc.text(child(sd, medal, "TEXT_CHALLENGE_NUMBER"), std::to_string(r + 1));
    sc.hide(child(sd, medal, c.completed ? "MedalGrey" : "Medal"));
    const int hb = child(sd, bar, "HeaderBar");
    if (hb >= 0) {
      sc.show(hb, 1.0f);
      sc.at(hb).tint = (r == sel) ? ui4::kPink : ui::rgba(28, 30, 34, 232);
      hits.push_back({sd.rect(hb), r});
    }
  }
  const int box = sc.node("DetailsBox");
  bool has_loc = false;
  if (n > 0) {
    const auto& c = challenges[size_t(sel)];
    has_loc = c.has_location;
    const int title_n = sc.node("TEXT_INFO_TITLE", box);
    sc.text(title_n, upper(c.title));
    std::string info = c.description;
    if (c.has_location && !c.location_name.empty()) info += "\n\nLOCATION: " + upper(c.location_name);
    if (!c.hint.empty()) info += "\n\n" + c.hint;
    if (!c.status.empty()) info += "\n\n" + c.status;
    const int tn = sc.node("TEXT_INFO", box);
    const std::string wrapped = (tn >= 0) ? sc.wrap(tn, info, kDetailWidth) : info;
    sc.text(tn, wrapped);
    // Fit DetailsBox/HUDPanel01 cleanly behind the wrapped challenge details.
    if (const int panel = sc.node("HUDPanel01", box); panel >= 0) {
      const auto rc = sd.rect(panel);
      const float tall = rc[3] - rc[1];
      std::array<float, 4> pr{};
      bool cropped = false;
      const float shown = (scene_node_cropped_rect(sd, panel, pr, &cropped) && cropped && (pr[3] - pr[1]) > 10.0f)
                              ? (pr[3] - pr[1])
                              : (tall * 0.36f);
      const float top = (title_n >= 0) ? (sd.at(title_n)[1] - 26.0f) : rc[1];
      const size_t nlines = std::max<size_t>(1, split_lines(wrapped).size());
      const float info_top = (tn >= 0) ? sd.at(tn)[1] : (top + 48.0f);
      const float want_h = std::clamp((info_top + float(nlines) * 24.0f + 32.0f) - top, 156.0f, 420.0f);
      const float s = (shown > 1.0f) ? std::clamp(want_h / shown, 0.25f, 2.2f) : 1.0f;
      sc.at(panel).stretch_y = s;
      sc.at(panel).dy = top - (0.5f * (rc[1] + rc[3]) - 0.5f * s * tall);
    }
  } else {
    sc.hide(box);
  }
  draw_club_backdrop(l, w, h);
  sc.draw(l, f);
  if (m.popup == ClubMenu::Popup::kNone) {
    for (const auto& dh : hits) {
      l.add_hit(f.x(dh.rect[0]), f.y(dh.rect[1]), f.x(dh.rect[2]), f.y(dh.rect[3]), ui::kHitRow, dh.idx);
    }
    std::vector<ui4::Prompt> prompts;
    if (has_loc) {
      prompts.push_back({"A", text_of(club_text::kSetDestination)});
      prompts.push_back({"Y", text_of(club_text::kFastTravel)});
    }
    prompts.push_back({"B", text_of(club_text::kBack)});
    ui4::button_bar(l, prompts, w, h);
  }
  return true;
}

// --- H_CAR_CHALLENGE_LEADERBOARD: medal rankings vs Horizon Festival Stars ----

constexpr int kLeaderboardRows = 8;

bool draw_leaderboard(ui::List& l, const ClubMenu& m, const ClubMenuData& d, float w, float h, const DriveHud* hud) {
  SceneScreen sc(kClubLeaderboardScene);
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  const SceneFrame f = SceneScreen::frame(w, h);
  sc.bindings().fit_text = false;
  hide_scene_button_bar(sc);
  player_bar(sc, hud);

  sc.hide(sc.node("Group_DATA_LOADING"));
  sc.text(sc.node("TitleTapeBig/Group/TitleTapeText"), "1000 CLUB LEADERBOARD");
  const std::string flt_name = ClubMenu::leaderboard_filter_label(m.leaderboard_filter);
  sc.text(sc.node("TitleTape/Group/TitleTapeText"), flt_name);

  const auto rows = m.leaderboard_rows(d);
  const int n = int(rows.size());
  const int sel = std::clamp(m.leaderboard_row, 0, std::max(0, n - 1));
  const int first = window_first(sel, n, kLeaderboardRows);

  // Result summary bar (player's current rank & active filter).
  int player_rank = 0;
  for (int i = 0; i < n; ++i) {
    if (rows[size_t(i)]->is_player) {
      player_rank = i + 1;
      break;
    }
  }
  if (const int stats = sc.node("Group_RESULT_BAR/I_LIST_ITEM_STATS"); stats >= 0) {
    sc.show(stats);
    sc.text(sc.node("TEXT/TEXT_FILTER", stats), "FILTER: " + flt_name);
    const std::string rank_msg = player_rank > 0
                                     ? ("YOUR RANK: #" + std::to_string(player_rank) + " OF " + std::to_string(n) +
                                        "  -  " + std::to_string(d.stats.total_medals) + " MEDALS")
                                     : (std::to_string(d.stats.total_medals) + " MEDALS");
    sc.text(sc.node("TEXT/TEXT_MESSAGE_TITLE", stats), rank_msg);
  }

  static constexpr uint32_t kBandCol[7] = {
      ui::rgba(255, 222, 0),    // Yellow
      ui::rgba(90, 210, 40),    // Green
      ui::rgba(30, 150, 255),   // Blue
      ui::rgba(255, 40, 170),   // Pink
      ui::rgba(255, 110, 20),   // Orange
      ui::rgba(160, 82, 240),   // Purple
      ui::rgba(244, 194, 68),   // Gold
  };

  struct LbHit {
    std::array<float, 4> rect{};
    int idx = 0;
  };
  std::vector<LbHit> hits;
  const int list = sc.node("Group_HEADER_BAR/SCOREBOARDS_LIST");
  for (int r = 0; r < kLeaderboardRows; ++r) {
    const std::string slot_name =
        (r == 0) ? std::string("I_LIST_ITEM_CHALLENGE") : ("I_LIST_ITEM_CHALLENGE" + std::to_string(r + 1));
    int item = sc.node(slot_name, list);
    if (item < 0) item = sc.node(slot_name);
    if (item < 0) continue;
    const int i = first + r;
    if (i >= n) {
      sc.hide(item);
      continue;
    }
    const ClubLeaderboardRow& row = *rows[size_t(i)];
    const bool focused = (i == sel);
    show_tree(sc, item, focused ? 1.0f : 0.86f);
    const int pill = sc.node("Pill", item);
    if (pill >= 0) {
      sc.at(pill).tint = focused ? ui4::kPink : (row.is_player ? ui::rgba(58, 50, 22, 236) : ui::rgba(28, 30, 34, 228));
      hits.push_back({sd.rect(pill), i});
    }
    const int pos_n = sc.node("TEXT_POSITION", item);
    const int player_n = sc.node("TEXT_PLAYER", item);
    const int date_n = sc.node("TEXT_DATE", item);
    const int medals_n = sc.node("Medal/TEXT_MEDALS", item);
    sc.text(pos_n, std::to_string(i + 1));
    sc.text(player_n, upper(row.player));
    sc.text(date_n, upper(row.date));
    sc.text(medals_n, std::to_string(row.medals));
    if (row.is_player && !focused && player_n >= 0) sc.at(player_n).tint = kGold;
    if (const int wb = sc.node("Wristband/Group/Rectangle", item); wb >= 0) {
      sc.at(wb).tint = kBandCol[size_t(std::clamp(row.wristband, 0, 6))];
    }
  }

  animate_nav_indicator(sc, sc.node("Group_SCROLL_BAR/NAV_POSITION_INDICATOR"), sel, n);
  draw_club_backdrop(l, w, h);
  sc.draw(l, f);
  if (m.popup == ClubMenu::Popup::kNone) {
    for (const auto& h_it : hits) {
      l.add_hit(f.x(h_it.rect[0]), f.y(h_it.rect[1]), f.x(h_it.rect[2]), f.y(h_it.rect[3]), ui::kHitRow, h_it.idx);
    }
    ui4::button_bar(l, {{"Y", "FILTER: " + flt_name}, {"B", text_of(club_text::kBack)}}, w, h);
  }
  return true;
}

}  // namespace

bool draw_scene_message(ui::List& l, const std::string& title, const std::string& message,
                        const std::vector<ui4::Prompt>& buttons, float w, float h) {
  return draw_message(l, title, message, buttons, w, h);
}

bool draw_rally_entry_popup(ui::List& l, RallyEntryPopup p, float w, float h) {
  switch (p) {
    case RallyEntryPopup::kNone:
      return false;
    case RallyEntryPopup::kGate:
      return draw_message(l, text_of(rally_text::kGateTitle), text_of(rally_text::kGateMsg),
                          {{"A", text_of(club_text::kOk)}}, w, h);
    case RallyEntryPopup::kConfirm:
      return draw_message(l, text_of(rally_text::kConfirmTitle), text_of(rally_text::kConfirmMsg),
                          {{"A", text_of(club_text::kOk)}, {"B", text_of(club_text::kCancel)}}, w, h);
    case RallyEntryPopup::kQuit:
      return draw_message(l, text_of(rally_text::kQuitTitle), text_of(rally_text::kQuitMsg),
                          {{"A", text_of(club_text::kOk)}, {"B", text_of(club_text::kCancel)}}, w, h);
  }
  return false;
}

bool draw_club_menu(ui::List& l, const ClubMenu& m, const ClubMenuData& d, float w, float h, const DriveHud* hud) {
  bool ok = true;
  switch (m.screen) {
    case ClubMenu::Screen::kClosed:
      return false;
    case ClubMenu::Screen::kIntro:
      // The video plays over this (the drive's FMV player); black behind.
      l.fullscreen_backdrop(0.0f, 0.0f, w, h, ui::rgba(0, 0, 0));
      return true;
    case ClubMenu::Screen::kHome:
      // Gated: the unavailable popup over the world, no home behind.
      if (m.popup != ClubMenu::Popup::kUnavailable) ok = draw_home(l, m, d, w, h, hud);
      break;
    case ClubMenu::Screen::kAchievements:
      ok = draw_achievements(l, m, d, w, h, hud);
      break;
    case ClubMenu::Screen::kMfrSelect:
      ok = draw_mfr_select(l, m, d, w, h, hud);
      break;
    case ClubMenu::Screen::kCarList:
      ok = draw_car_list(l, m, d, w, h, hud);
      break;
    case ClubMenu::Screen::kDetails:
      ok = draw_details(l, m, d, w, h, hud);
      break;
    case ClubMenu::Screen::kLeaderboard:
      ok = draw_leaderboard(l, m, d, w, h, hud);
      break;
  }
  if (!ok) return false;
  switch (m.popup) {
    case ClubMenu::Popup::kNone:
      break;
    case ClubMenu::Popup::kTutorial:
      ok = draw_message(l, text_of(club_text::kTutorial), text_of(m.tutorial_text), {{"A", text_of(club_text::kOk)}}, w,
                        h);
      break;
    case ClubMenu::Popup::kUnavailable:
      ok = draw_message(l, text_of(d.gate_title), text_of(d.gate_message), {{"A", text_of(club_text::kOk)}}, w, h);
      break;
    case ClubMenu::Popup::kSelectAction:
      ok = draw_select_action(l, m.popup_cursor, w, h);
      break;
  }
  return ok;
}

// --- 947_HUD: the challenge items, the details prompt, the tutorial's line ----

// club_begin.png: the tutorial's instruction at the top left (its text from
// x 95 at y 45, the info icon left of it); retail TU4 PromptPosition/Prompt
// sits left-aligned at x 72 directly under the last visible challenge row
// (y = 267 + 26 * count).
constexpr float kInstructionX = 95.0f, kInstructionY = 45.0f;
constexpr float kInstructionBarPad = 24.0f;
constexpr float kClubPromptX = 72.0f;
constexpr float kClubPromptBaseY = 267.0f, kClubPromptRowPitch = 26.0f;
// The medal flash after a pass (Large_Medal): its first second.
constexpr double kLargeMedalSeconds = 1.0;

bool play_club_slide(SceneScreen& sc, SceneTimeline& tl, int node, std::string_view slide, double ms,
                     bool clamp_to_end = false) {
  const SceneDraw& sd = sc.scene();
  tl.bind(sd.scene(), /*init_all_components=*/false);
  if (!tl.ok() || !scene_timelines_enabled() || node < 0 || slide.empty()) return false;
  const int comp = tl.item_of_node(node);
  const int si = comp >= 0 ? sd.scene()->bgf.find_slide(uint32_t(comp), slide) : -1;
  if (si < 0) return false;
  if (tl.slide(uint32_t(comp)) != slide) tl.go_to(uint32_t(comp), slide);
  double t_ms = ms;
  if (clamp_to_end && size_t(si) < sd.scene()->bgf.slides.size()) {
    const double dur = double(sd.scene()->bgf.slides[size_t(si)].end_ms);
    if (dur > 0.0) t_ms = std::min(t_ms, dur);
  }
  tl.set_time(uint32_t(comp), float(t_ms));
  tl.apply_subtree(sc.bindings(), sd, node);
  return true;
}

bool draw_club_hud(ui::List& l, const ClubHud& hud, float w, float h) {
  if (hud.items.empty() && hud.instruction.empty() && !hud.details_hint) return false;
  SceneScreen sc("947_HUD");
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  sc.bindings().fit_text = false;
  const SceneFrame f = SceneScreen::frame(w, h);
  const int root = sc.node("HUDCarChallengePrompt");
  if (root < 0) return false;
  static SceneTimeline s_club_hud_tl;
  struct HudBacking {
    float x0 = 0.0f, y0 = 0.0f, x1 = 0.0f, y1 = 0.0f;
  };
  std::vector<HudBacking> backings;
  float max_item_y = 0.0f;
  const int items = sc.node("Items", root);
  for (int i = 0; i < 6; ++i) {
    const int item = child(sd, items, "HUDCarChallengeItem" + std::to_string(i + 1));
    if (item < 0) continue;
    if (size_t(i) >= hud.items.size()) {
      sc.hide(item);
      continue;
    }
    const ClubHudItem& it = hud.items[size_t(i)];
    const bool passed = it.result == ClubHudItem::Result::kPassed;
    const bool failed = it.result == ClubHudItem::Result::kFailed;
    const int vis = child(sd, item, "visibilityHelper");
    const int medal = child(sd, vis, "Medal");
    const int scale = sc.node("Medal/Scale_Helper", vis);
    const int large = child(sd, vis, "Large_Medal");

    // Drive real 947_HUD BGF timelines (COMPLETING / FAIL / ACTIVATING clamped to end,
    // and Medal ACTIVATING -> ACTIVE / DEACTIVATE / COMPLETE) so glow/shine FX animate authentically.
    const double item_ms = (passed || failed) ? (it.result_age * 1000.0) : (it.active_age * 1000.0);
    const std::string_view item_slide = passed ? "COMPLETING" : (failed ? "FAIL" : "ACTIVATING");
    bool bgf_item = play_club_slide(sc, s_club_hud_tl, item, item_slide, item_ms, !passed && !failed);
    if (!bgf_item && !passed && !failed) {
      bgf_item = play_club_slide(sc, s_club_hud_tl, item, "SHOWN", item_ms, true);
    }
    const std::string_view medal_slide = passed ? "COMPLETE" : (failed ? "DEACTIVATE" : "ACTIVATING");
    bool bgf_medal = play_club_slide(sc, s_club_hud_tl, medal, medal_slide, item_ms, !passed && !failed);
    if (!bgf_medal && !passed && !failed) {
      bgf_medal = play_club_slide(sc, s_club_hud_tl, medal, "ACTIVE", item_ms, true);
    }

    if (!bgf_item) show_tree(sc, vis);
    const int num_txt = child(sd, scale, "NumberText");
    sc.show(num_txt, 1.0f);
    sc.text(num_txt, std::to_string(it.number));
    if (num_txt >= 0) {
      const auto nb = sd.at(num_txt);
      const auto noff = anim_offset(sc.bindings(), sd, num_txt, root);
      max_item_y = std::max(max_item_y, nb[1] + noff[1]);
    }

    if (passed || failed) {
      if (!bgf_medal) {
        sc.hide(child(sd, scale, passed ? "MedalActive" : "MedalComplete"));
        if (!passed) {
          for (const char* fx : {"Circle_Glow", "MedalFlash", "Medal_Shine"}) sc.hide(child(sd, scale, fx));
        } else {
          const float fx_a = float(std::clamp(1.0 - it.result_age / 1.2, 0.0, 1.0));
          for (const char* fx : {"Circle_Glow", "MedalFlash", "Medal_Shine"}) {
            if (const int fn = child(sd, scale, fx); fn >= 0) {
              if (fx_a > 0.01f) sc.show(fn, fx_a);
              else sc.hide(fn);
            }
          }
        }
      }
      if (!bgf_item) {
        if (!passed || it.result_age > kLargeMedalSeconds) {
          sc.hide(large);
        } else {
          const float lm_a = float(std::clamp(1.0 - it.result_age / kLargeMedalSeconds, 0.0, 1.0));
          show_tree(sc, large, lm_a);
        }
      }
    } else {
      // Ensure MedalActive renders at full 100% visibility when active.
      if (const int ma = child(sd, scale, "MedalActive"); ma >= 0) sc.show(ma, 1.0f);
      if (const int mc = child(sd, scale, "MedalComplete"); mc >= 0) sc.hide(mc);
      if (!bgf_medal) {
        for (const char* fx : {"Circle_Glow", "MedalFlash", "Medal_Shine"}) sc.hide(child(sd, scale, fx));
      }
      if (!bgf_item) sc.hide(large);
    }

    const int mode = child(sd, vis, "DisplayMode");
    const int result = child(sd, vis, "ResultText");
    if (passed || failed) {
      sc.hide(mode);
      sc.show(result);
      sc.text(result, upper(text_of(passed ? club_text::kMedalEarned : club_text::kFailed)));
      if (result >= 0) sc.at(result).tint = passed ? kGold : kWhite;
    } else {
      sc.hide(result);
      sc.show(mode);
      const bool has_timer = !it.timer_text.empty();
      // Play DisplayMode's BGF slide (NOTIMER vs TIMER) so DescriptionText
      // slides right next to the medal when no timer is active.
      play_club_slide(sc, s_club_hud_tl, mode, has_timer ? "TIMER" : "NOTIMER", 0.0);
      const int desc = child(sd, mode, "DescriptionText");
      sc.show(desc, 1.0f);
      sc.text(desc, it.text);
      const int timer = child(sd, mode, "TimerText");
      float row_x0 = 1e9f, row_x1 = -1e9f, row_y = 0.0f;
      if (has_timer && timer >= 0) {
        show_tree(sc, timer);
        const int timer_txt = child(sd, timer, "Text");
        const int tn = timer_txt >= 0 ? timer_txt : timer;
        sc.text(tn, it.timer_text);
        const auto tb = sd.at(tn);
        const auto toff = anim_offset(sc.bindings(), sd, tn, root);
        const float tx = tb[0] + toff[0];
        const float ty = tb[1] + toff[1];
        const float ttw = sd.measure(tn, it.timer_text);
        row_x0 = std::min(row_x0, tx - 8.0f);
        row_x1 = std::max(row_x1, tx + ttw + 12.0f);
        row_y = ty;
      } else {
        sc.hide(timer);
      }
      if (desc >= 0 && !it.text.empty()) {
        const auto base = sd.at(desc);
        const auto off = anim_offset(sc.bindings(), sd, desc, root);
        const float dx = base[0] + off[0];
        const float dy = base[1] + off[1];
        const float tw = sd.measure(desc, it.text);
        row_x0 = std::min(row_x0, dx - 8.0f);
        row_x1 = std::max(row_x1, dx + tw + 12.0f);
        row_y = dy;
      }
      if (row_x1 > row_x0) {
        backings.push_back({row_x0, row_y - 11.0f, row_x1, row_y + 11.0f});
      }
    }
  }
  const int prompt_pos = child(sd, root, "PromptPosition");
  const int prompt = sc.node("PromptPosition/Prompt", root);
  if (hud.details_hint && prompt >= 0) {
    // Retail TU4 left-aligned prompt (x = 72, y = 267 + 26 * count) directly below
    // the last visible challenge row with D_PAD_UP icon + localized "1000 CLUB INFO".
    if (prompt_pos >= 0) {
      const std::string slide_n = "Slide" + std::to_string(std::clamp(int(hud.items.size()), 1, 6));
      if (!play_club_slide(sc, s_club_hud_tl, prompt_pos, slide_n, 0.0)) {
        play_club_slide(sc, s_club_hud_tl, prompt_pos, "Slide1", 0.0);
      }
    }
    const int vis = child(sd, prompt, "visibilityHelper");
    show_tree(sc, vis);
    sc.hide(sc.node("ButtonFlash", vis));
    const int prompt_text = child(sd, vis, "PromptText");
    const std::string label = upper(text_of(club_text::kHudMoreInfo));
    const float prompt_y = max_item_y > 0.0f ? (max_item_y + kClubPromptRowPitch + 4.0f) : kClubPromptBaseY;
    const auto p_base = sd.at(prompt);
    const auto p_off = anim_offset(sc.bindings(), sd, prompt, root);
    const float p_dy = prompt_y - (p_base[1] + p_off[1]);
    sc.at(prompt).dy = p_dy;
    if (const int icon = child(sd, vis, "ButtonIcon"); icon >= 0) {
      std::array<float, 4> uv{};
      sc.at(icon).texture = ui4::texture("CONTROLLER/D_PAD_UP", uv) ? "CONTROLLER/D_PAD_UP" : "CONTROLLER/D_PAD";
      const auto i_base = sd.at(icon);
      const auto i_off = anim_offset(sc.bindings(), sd, icon, root);
      sc.at(icon).dx = (kClubPromptX + 12.0f) - (i_base[0] + i_off[0]);
      sc.at(icon).dy = prompt_y - (i_base[1] + i_off[1]) - p_dy;
    }
    if (prompt_text >= 0) {
      const auto t_base = sd.at(prompt_text);
      const auto t_off = anim_offset(sc.bindings(), sd, prompt_text, root);
      sc.at(prompt_text).dx = (kClubPromptX + 30.0f) - (t_base[0] + t_off[0]);
      sc.at(prompt_text).dy = prompt_y - (t_base[1] + t_off[1]) - p_dy;
      sc.text(prompt_text, label);
      const float tw = sd.measure(prompt_text, label);
      backings.push_back({kClubPromptX - 8.0f, prompt_y - 12.0f, kClubPromptX + 30.0f + tw + 12.0f, prompt_y + 12.0f});
    }
  } else if (prompt >= 0) {
    sc.hide(prompt);
  }
  for (const auto& bk : backings) {
    l.rect(f.x(bk.x0), f.y(bk.y0), f.x(bk.x1), f.y(bk.y1), ui::rgba(10, 12, 16, 150));
  }
  sc.draw(l, f, root);
  // The tutorial's line (HUDInstruction), drawn from its own copy of the
  // scene (its root is outside HUDCarChallengePrompt).
  if (!hud.instruction.empty()) {
    SceneScreen is("947_HUD");
    is.bindings().fit_text = false;
    const int ins = is.node("HUDInstruction");
    const int line = is.node("InstructionText/Line1", ins);
    const int text = is.node("Bar/Text", line);
    if (ins >= 0 && line >= 0 && text >= 0) {
      is.hide(is.node("InstructionText/Line2", ins));
      is.hide(is.node("ObjectiveIcon", ins));
      const auto ta = is.scene().at(text);
      is.at(line).dx = kInstructionX - ta[0];
      is.at(line).dy = kInstructionY - ta[1];
      is.text(text, hud.instruction);
      if (const int bar = is.node("Bar/Bar", line); bar >= 0)
        is.at(bar).visible_width = is.scene().measure(text, hud.instruction) + kInstructionBarPad;
      is.draw(l, f, ins);
    }
  }
  return true;
}

const std::vector<std::pair<std::string_view, std::vector<const char*>>>& club_screen_nodes() {
  static const std::vector<std::pair<std::string_view, std::vector<const char*>>> k = {
      {kClubHomeScene,
       {"TitleTape/Group/TitleTapeText",
        "Ticket1",
        "Ticket4",
        "Ticket7",
        "VisibilityGroup/Ticket",
        "Achievement",
        "AchievementProgress",
        "MedalProgress",
        "ProgressBar",
        "Gamerscore",
        "Gicon",
        "AchievementName",
        "ChallengeList",
        "TicketSingleCarBase",
        "ViewAll",
        "MedalValue",
        "CarImage",
        "AchievementIcon",
        "PlayerBar",
        "ButtonBar"}},
      {kClubAchievementsScene,
       {"TitleTape/Group/TitleTapeText", "MenuBars", "AchievementBar", "AchievementBar6", "AchievementDetail",
        "AchievementIcon", "TEXT_ACH_TITLE", "TEXT_REQUIRED", "TEXT_GAMERPOINTS", "DescriptionBox",
        "TEXT_ACH_DESCRIPTION", "NAV_POSITION_INDICATOR", "PlayerBar", "ButtonBar"}},
      {kClubMfrSelectScene,
       {"TitleTape/Group/TitleTapeText",
        "H_CAR_CHALLENGE_MANUFACTURER_LIST/Group",
        "CAR_LIST_ITEM_0",
        "CAR_LIST_ITEM_3",
        "CAR_LIST_ITEM_6",
        "MANU_IMAGE",
        "MedalCount",
        "TEXT_CURSOR2",
        "HIGHLIGHT",
        "TEXT_CURSOR",
        "MedalProgressPanel",
        "PlayerBar",
        "ButtonBar"}},
      {kClubCarListScene,
       {"H_CAR_CHALLENGE_CAR_LIST/Group",
        "CAR_LIST_ITEM_0",
        "CAR_LIST_ITEM_3",
        "CAR_LIST_ITEM_6",
        "Icons",
        "SmallMedal",
        "TEXT_MEDAL_COUNT",
        "TEXT_MEDAL_TOTAL",
        "Ready_Icon",
        "Not_Ready_Icon",
        "MedalComplete",
        "CAR_IMAGE_NEW",
        "HIGHLIGHT",
        "TEXT_CURSOR",
        "CarStatsGroup/H_CAR_CHALLENGE_STAT",
        "TitleBar/TEXT_CAR_NAME",
        "TEXT_MANUFACTURER",
        "CLASS_SM/Group/TEXT_PI",
        "CHALLENGE_LIST/Group",
        "H_CAR_CHALLENGE_STAT_BARS_1",
        "H_CAR_CHALLENGE_STAT_BARS_6",
        "CAR/Car_Thumb_",
        "TitleTape/TitleTape",
        "TitleTapeText",
        "SubTitle/Group/SubTitleTapeText",
        "SubTitle/AchievementIcon",
        "STATS",
        "PlayerBar",
        "ButtonBar"}},
      {kClubDetailsScene,
       {"TitleTapeSmall/Group/TitleTapeText", "TitleTape/Group/TitleTapeText", "Challenge_List/ChallengeList",
        "ChallengeBar", "ChallengeBar6", "TEXT_CHALLENGE", "TEXT_CHALLENGE_NUMBER", "HeaderBar", "TEXT_CHALLENGE_TITLE",
        "DetailsBox", "TEXT_INFO_TITLE", "TEXT_INFO", "PlayerBar", "ButtonBar"}},
      {kClubLeaderboardScene,
       {"TitleTapeBig/Group/TitleTapeText", "TitleTape/Group/TitleTapeText", "Group_HEADER_BAR/SCOREBOARDS_LIST",
        "I_LIST_ITEM_CHALLENGE", "I_LIST_ITEM_CHALLENGE8", "TEXT_POSITION", "TEXT_PLAYER", "TEXT_DATE",
        "Medal/TEXT_MEDALS", "Group_RESULT_BAR/I_LIST_ITEM_STATS", "Group_SCROLL_BAR/NAV_POSITION_INDICATOR",
        "PlayerBar", "ButtonBar"}},
      {kClubPopupScene, {"SpinnerBox", "Background", "Title", "TitleBox", "Message", "DescriptionBox/Panel"}},
      {kPopupMenuScene,
       {"Title", "Button0", "Button5", "TEXT_BUTTON", "Pill", "ScrollBar", "ContentBox/Panel", "PanelGrey"}},
      {"947_HUD",
       {"HUDCarChallengePrompt", "Items", "HUDCarChallengeItem1", "HUDCarChallengeItem6", "visibilityHelper",
        "Medal/Scale_Helper", "NumberText", "MedalActive", "MedalComplete", "Large_Medal", "DisplayMode",
        "DescriptionText", "ResultText", "PromptPosition/Prompt", "ButtonIcon", "PromptText", "HUDInstruction",
        "InstructionText/Line1", "Bar/Text"}},
  };
  return k;
}

}  // namespace carview
