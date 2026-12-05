#include "club_menu.h"

#include <algorithm>

namespace carview {

namespace {

// IDS_Achievement_Desc_60.._69, _single and _plural (carchallenges).
constexpr std::array<StringRef, 10> kDescSingle = {{
    {"CarChallenges", "IDS_Achievement_Desc_60_single", 0, "EARN YOUR FIRST MEDAL."},
    {"CarChallenges", "IDS_Achievement_Desc_61_single", 0, "EARN A MEDAL IN ONE MORE FERRARI."},
    {"CarChallenges", "IDS_Achievement_Desc_62_single", 0, "EARN A MEDAL IN ONE MORE CAR WORTH AT LEAST 1 MILLION Cr."},
    {"CarChallenges", "IDS_Achievement_Desc_63_single", 0, "EARN A MEDAL IN ONE MORE SHELBY."},
    {"CarChallenges", "IDS_Achievement_Desc_64_single", 0, "EARN A MEDAL IN ONE MORE LAMBORGHINI."},
    {"CarChallenges", "IDS_Achievement_Desc_65_single", 0, "EARN A MEDAL IN ONE MORE NISSAN."},
    {"CarChallenges", "IDS_Achievement_Desc_66_single", 0, "EARN A MEDAL IN ONE MORE BMW."},
    {"CarChallenges", "IDS_Achievement_Desc_67_single", 0, "EARN A MEDAL IN ONE MORE BRITISH CAR."},
    {"CarChallenges", "IDS_Achievement_Desc_68_single", 0, "EARN A MEDAL IN ONE MORE FORD."},
    {"CarChallenges", "IDS_Achievement_Desc_69_single", 0, "EARN A MEDAL IN ONE MORE CAR!"},
}};
// IDS_Achievement_Desc_60_plural does not exist (the first medal is one).
constexpr std::array<StringRef, 10> kDescPlural = {{
    {"CarChallenges", "IDS_Achievement_Desc_60_single", 0, "EARN YOUR FIRST MEDAL."},
    {"CarChallenges", "IDS_Achievement_Desc_61_plural", 0, "EARN A MEDAL IN {0} DIFFERENT FERRARIS."},
    {"CarChallenges", "IDS_Achievement_Desc_62_plural", 0,
     "EARN A MEDAL IN {0} DIFFERENT CARS WORTH AT LEAST 1 MILLION Cr."},
    {"CarChallenges", "IDS_Achievement_Desc_63_plural", 0, "EARN A MEDAL IN {0} DIFFERENT SHELBYS."},
    {"CarChallenges", "IDS_Achievement_Desc_64_plural", 0, "EARN A MEDAL IN {0} DIFFERENT LAMBORGHINIS."},
    {"CarChallenges", "IDS_Achievement_Desc_65_plural", 0, "EARN A MEDAL IN {0} DIFFERENT NISSANS."},
    {"CarChallenges", "IDS_Achievement_Desc_66_plural", 0, "EARN A MEDAL IN {0} DIFFERENT BMWS."},
    {"CarChallenges", "IDS_Achievement_Desc_67_plural", 0, "EARN A MEDAL IN {0} DIFFERENT BRITISH CARS."},
    {"CarChallenges", "IDS_Achievement_Desc_68_plural", 0, "EARN A MEDAL IN {0} DIFFERENT FORDS."},
    {"CarChallenges", "IDS_Achievement_Desc_69_plural", 0, "EARN A MEDAL IN {0} DIFFERENT CARS!"},
}};

int wrap(int v, int by, int n) {
  return n <= 0 ? 0 : ((v + by) % n + n) % n;
}

}  // namespace

StringRef club_achievement_desc_ref(int desc, bool single) {
  const int i = std::clamp(desc - 60, 0, 9);
  return single ? kDescSingle[size_t(i)] : kDescPlural[size_t(i)];
}

std::string format_count(std::string_view fmt, int n) {
  std::string s(fmt);
  const size_t a = s.find("{0");
  // IDS_MedalsRequired and IDS_CarsRequired leave the count to the code
  // (" MEDALS REQUIRED"): it goes in front.
  if (a == std::string::npos) return !s.empty() && s[0] == ' ' ? std::to_string(n) + s : s;
  const size_t b = s.find('}', a);
  if (b == std::string::npos) return s;
  s.replace(a, b - a + 1, std::to_string(n));
  return s;
}

std::vector<ClubAchievementLine> club_achievement_lines(const freeroam::club::ClubMedalStats& stats) {
  std::vector<ClubAchievementLine> out;
  for (const auto& def : freeroam::club::club_achievements()) {
    ClubAchievementLine a;
    a.id = def.id;
    a.desc = def.desc;
    a.target = def.target;
    a.per_car = def.per_car;
    a.have = std::min(freeroam::club::achievement_progress(def.id, stats), def.target);
    a.unlocked = a.have >= a.target;
    out.push_back(a);
  }
  return out;
}

std::string club_achievement_desc(const ClubAchievementLine& a) {
  const int left = std::max(1, a.target - a.have);
  return format_count(text_of(club_achievement_desc_ref(a.desc, left == 1)), left);
}

std::string club_required_text(const ClubAchievementLine& a) {
  if (a.unlocked) return {};
  const int left = std::max(1, a.target - a.have);
  if (a.per_car) return format_count(text_of(left == 1 ? club_text::kCarRequired : club_text::kCarsRequired), left);
  return format_count(text_of(left == 1 ? club_text::kMedalRequired : club_text::kMedalsRequired), left);
}

// --- the model ---------------------------------------------------------------

std::vector<ClubMenu::HubTicket> ClubMenu::hub_tickets(const ClubMenuData& d) {
  std::vector<HubTicket> t;
  const bool rich_catalog = !d.all_cars.empty() || !d.leaderboard.empty();
  const bool first_visit_tutorial = (d.tutorial <= 1 && d.stats.total_medals == 0);
  if (d.current_begun) t.push_back({Ticket::kCurrentCar, -1});
  if (!rich_catalog || first_visit_tutorial) {
    t.push_back({Ticket::kAchievement, next_achievement(d)});
    if (d.stats.total_medals > 0 || d.tutorial >= 4) t.push_back({Ticket::kViewAll, -1});
    return t;
  }
  // Multi-recommendation carousel: up to 3 next incomplete achievements, View All, and Leaderboard.
  int ach_added = 0;
  for (size_t i = 0; i < d.achievements.size() && ach_added < 3; ++i) {
    if (!d.achievements[i].unlocked) {
      t.push_back({Ticket::kAchievement, int(i)});
      ++ach_added;
    }
  }
  if (ach_added == 0 && !d.achievements.empty()) {
    t.push_back({Ticket::kAchievement, 0});
  }
  if (d.stats.total_medals > 0 || d.tutorial >= 4) {
    t.push_back({Ticket::kViewAll, -1});
    if (!d.leaderboard.empty()) t.push_back({Ticket::kLeaderboard, -1});
  }
  return t;
}

std::vector<ClubMenu::Ticket> ClubMenu::tickets(const ClubMenuData& d) {
  const auto ht = hub_tickets(d);
  std::vector<Ticket> out;
  out.reserve(ht.size());
  for (const auto& item : ht) out.push_back(item.kind);
  return out;
}

int ClubMenu::next_achievement(const ClubMenuData& d) {
  for (size_t i = 0; i < d.achievements.size(); ++i)
    if (!d.achievements[i].unlocked) return int(i);
  return 0;
}

std::vector<int> ClubMenu::cars_for(const ClubMenuData& d, uint16_t achievement) {
  std::vector<int> out;
  int ai = -1;
  const auto& defs = freeroam::club::club_achievements();
  for (size_t i = 0; i < defs.size(); ++i)
    if (defs[i].id == achievement) ai = int(i);
  for (size_t i = 0; i < d.garage.size(); ++i)
    if (ai < 0 || d.garage[i].counts[size_t(ai)]) out.push_back(int(i));
  // The driven car first (the capture's tutorial list starts on it).
  std::stable_partition(out.begin(), out.end(), [&](int i) { return d.garage[size_t(i)].current; });
  return out;
}

const char* ClubMenu::car_filter_label(CarFilter f) {
  switch (f) {
    case CarFilter::kAll: return "ALL";
    case CarFilter::kOwned: return "OWNED";
    case CarFilter::kNeedsMedal: return "NEEDS MEDAL";
    case CarFilter::kIncomplete: return "INCOMPLETE";
  }
  return "ALL";
}

const char* ClubMenu::leaderboard_filter_label(LeaderboardFilter f) {
  switch (f) {
    case LeaderboardFilter::kAll: return "ALL";
    case LeaderboardFilter::kFestivalStars: return "FESTIVAL STARS";
  }
  return "ALL";
}

std::vector<const ClubCarEntry*> ClubMenu::listed_cars(const ClubMenuData& d) const {
  std::vector<const ClubCarEntry*> out;
  if (from_mfr_select && !d.all_cars.empty()) {
    for (const auto& c : d.all_cars) {
      if (mfr_filter < 0 || c.make_id == mfr_filter) out.push_back(&c);
    }
  } else if (filter != 0 && d.tutorial > 1 && !d.all_cars.empty()) {
    // Retail parity: once past the first-visit tutorial, show ALL eligible cars
    // for the chosen achievement (owned + unowned so players can buy needed cars).
    int ai = -1;
    const auto& defs = freeroam::club::club_achievements();
    for (size_t i = 0; i < defs.size(); ++i)
      if (defs[i].id == filter) ai = int(i);
    for (const auto& c : d.all_cars) {
      if (ai < 0 || c.counts[size_t(ai)]) out.push_back(&c);
    }
  } else {
    const auto indices = cars_for(d, filter);
    out.reserve(indices.size());
    for (int idx : indices) out.push_back(&d.garage[size_t(idx)]);
  }
  // Driven car first, then owned garage cars, then unowned Autoshow/Barn Find cars.
  std::stable_partition(out.begin(), out.end(), [](const ClubCarEntry* c) { return c->owned; });
  std::stable_partition(out.begin(), out.end(), [](const ClubCarEntry* c) { return c->current; });
  if (car_filter != CarFilter::kAll) {
    std::vector<const ClubCarEntry*> filtered;
    filtered.reserve(out.size());
    for (const ClubCarEntry* c : out) {
      bool keep = true;
      switch (car_filter) {
        case CarFilter::kAll: break;
        case CarFilter::kOwned: keep = c->owned; break;
        case CarFilter::kNeedsMedal: keep = c->medals.earned == 0; break;
        case CarFilter::kIncomplete: keep = c->medals.available == 0 || c->medals.earned < c->medals.available; break;
      }
      if (keep) filtered.push_back(c);
    }
    out = std::move(filtered);
  }
  return out;
}

std::vector<const ClubLeaderboardRow*> ClubMenu::leaderboard_rows(const ClubMenuData& d) const {
  std::vector<const ClubLeaderboardRow*> out;
  out.reserve(d.leaderboard.size());
  for (const auto& row : d.leaderboard) {
    if (leaderboard_filter == LeaderboardFilter::kFestivalStars && !row.is_star && !row.is_player) continue;
    out.push_back(&row);
  }
  std::stable_sort(out.begin(), out.end(), [](const ClubLeaderboardRow* a, const ClubLeaderboardRow* b) {
    if (a->medals != b->medals) return a->medals > b->medals;
    if (a->is_player != b->is_player) return a->is_player;
    return a->player < b->player;
  });
  return out;
}

const ClubCarEntry* ClubMenu::details_car_entry(const ClubMenuData& d) const {
  if (details_car > 0) {
    for (const auto& c : d.garage)
      if (c.car_id == details_car) return &c;
    for (const auto& c : d.all_cars)
      if (c.car_id == details_car) return &c;
  }
  if (d.current >= 0 && size_t(d.current) < d.garage.size()) return &d.garage[size_t(d.current)];
  return nullptr;
}

const std::vector<ClubChallengeLine>& ClubMenu::details_challenges(const ClubMenuData& d) const {
  if (details_car > 0) {
    // If inspecting the current driven car and live status is populated in d.challenges, prefer it.
    if (d.current >= 0 && size_t(d.current) < d.garage.size() && d.garage[size_t(d.current)].car_id == details_car &&
        !d.challenges.empty()) {
      return d.challenges;
    }
    if (const ClubCarEntry* c = details_car_entry(d); c && !c->challenges.empty()) return c->challenges;
  }
  return d.challenges;
}

const ClubChallengeLine* ClubMenu::selected_detail(const ClubMenuData& d) const {
  const auto& list = details_challenges(d);
  if (list.empty()) return nullptr;
  return &list[size_t(std::clamp(detail, 0, int(list.size()) - 1))];
}

void ClubMenu::show(const ClubMenuData& d) {
  *this = ClubMenu{};
  if (d.gated()) {
    screen = Screen::kHome;
    popup = Popup::kUnavailable;
    return;
  }
  if (d.tutorial <= 0) {
    screen = Screen::kIntro;
    return;
  }
  screen = Screen::kHome;
  if (d.tutorial == 1) {
    popup = Popup::kTutorial;
    tutorial_text = club_text::kTutorialHome;
  }
}

void ClubMenu::show_details(const ClubMenuData& d, int64_t car_id, Screen return_to) {
  *this = ClubMenu{};
  if (d.gated()) {
    screen = Screen::kHome;
    popup = Popup::kUnavailable;
    return;
  }
  screen = Screen::kDetails;
  details_car = car_id;
  details_return = return_to;
  detail = 0;
  if (d.tutorial == 2) {
    popup = Popup::kTutorial;
    tutorial_text = club_text::kTutorialChallengeList;
    tutorial_to = 3;
  }
}

void ClubMenu::intro_done(const ClubMenuData& d) {
  screen = Screen::kHome;
  home = 0;
  if (d.tutorial <= 1) {
    popup = Popup::kTutorial;
    tutorial_text = club_text::kTutorialHome;
  }
}

ClubMenu::Action ClubMenu::press(Button b, ClubMenuData& d) {
  const bool accept = b == Button::kAccept, back = b == Button::kBack;
  switch (popup) {
    case Popup::kUnavailable:
      if (accept || back) {
        close();
        return Action::kClose;
      }
      return Action::kNone;
    case Popup::kTutorial:
      if (accept) {
        popup = Popup::kNone;
        return Action::kAccept;
      }
      return Action::kNone;
    case Popup::kSelectAction:
      if (b == Button::kUp || b == Button::kDown) {
        popup_cursor = 1 - std::clamp(popup_cursor, 0, 1);
        return Action::kMove;
      }
      if (accept) {
        const int choice = std::clamp(popup_cursor, 0, 1);
        const int64_t picked = action_car;
        popup = Popup::kNone;
        popup_cursor = 0;
        if (choice == 1) {
          // VIEW CHALLENGES for the selected car, returning to the car list on B.
          details_car = picked;
          details_return = Screen::kCarList;
          screen = Screen::kDetails;
          detail = 0;
          return Action::kAccept;
        }
        close();
        action_car = picked;
        if (d.tutorial < 2) tutorial_to = 2;
        return Action::kBegin;
      }
      if (back) {
        popup = Popup::kNone;
        popup_cursor = 0;
        return Action::kBack;
      }
      return Action::kNone;
    case Popup::kNone:
      break;
  }
  switch (screen) {
    case Screen::kClosed:
      return Action::kNone;
    case Screen::kIntro:
      if (accept || back) {
        intro_done(d);
        if (d.tutorial < 1) {
          tutorial_to = 1;
          return Action::kTutorialStep;
        }
        return Action::kAccept;
      }
      return Action::kNone;
    case Screen::kHome: {
      const auto t = hub_tickets(d);
      if (b == Button::kLeft || b == Button::kRight) {
        if (t.size() < 2) return Action::kNone;
        home = wrap(home, b == Button::kLeft ? -1 : 1, int(t.size()));
        return Action::kMove;
      }
      if (back) {
        close();
        return Action::kClose;
      }
      if (!accept || t.empty()) return Action::kNone;
      const HubTicket& ht = t[size_t(std::clamp(home, 0, int(t.size()) - 1))];
      switch (ht.kind) {
        case Ticket::kCurrentCar:
          screen = Screen::kDetails;
          details_car = 0;
          details_return = Screen::kHome;
          detail = 0;
          if (d.tutorial == 2) {
            popup = Popup::kTutorial;
            tutorial_text = club_text::kTutorialChallengeList;
            tutorial_to = 3;
            return Action::kTutorialStep;
          }
          return Action::kAccept;
        case Ticket::kAchievement:
          // The tutorial goes straight to the first medal's cars.
          if (d.tutorial <= 1 && d.stats.total_medals == 0) {
            filter = 216;
            from_mfr_select = false;
            car_list_show_stats = false;
            car_filter = CarFilter::kAll;
            screen = Screen::kCarList;
            car = 0;
            popup = Popup::kTutorial;
            tutorial_text = club_text::kTutorialCarList;
            return Action::kAccept;
          }
          screen = Screen::kAchievements;
          achievement = ht.achievement_index >= 0 ? ht.achievement_index : next_achievement(d);
          return Action::kAccept;
        case Ticket::kViewAll:
          filter = 0;
          car_list_show_stats = false;
          car_filter = CarFilter::kAll;
          if (!d.makes.empty()) {
            from_mfr_select = true;
            mfr = 0;
            screen = Screen::kMfrSelect;
          } else {
            from_mfr_select = false;
            screen = Screen::kCarList;
            car = 0;
          }
          return Action::kAccept;
        case Ticket::kLeaderboard:
          screen = Screen::kLeaderboard;
          leaderboard_row = 0;
          return Action::kAccept;
      }
      return Action::kNone;
    }
    case Screen::kAchievements: {
      const int n = int(d.achievements.size());
      if (b == Button::kUp || b == Button::kDown) {
        if (n < 2) return Action::kNone;
        achievement = wrap(achievement, b == Button::kUp ? -1 : 1, n);
        return Action::kMove;
      }
      if (back) {
        screen = Screen::kHome;
        return Action::kBack;
      }
      if (accept && n > 0) {
        filter = d.achievements[size_t(std::clamp(achievement, 0, n - 1))].id;
        from_mfr_select = false;
        car_list_show_stats = false;
        car_filter = CarFilter::kAll;
        screen = Screen::kCarList;
        car = 0;
        return Action::kAccept;
      }
      return Action::kNone;
    }
    case Screen::kMfrSelect: {
      const int n = int(d.makes.size());
      if (b == Button::kLeft || b == Button::kRight || b == Button::kUp || b == Button::kDown) {
        if (n < 2) return Action::kNone;
        const int dir = (b == Button::kLeft || b == Button::kUp) ? -1 : 1;
        mfr = wrap(mfr, dir, n);
        return Action::kMove;
      }
      if (back) {
        from_mfr_select = false;
        screen = Screen::kHome;
        return Action::kBack;
      }
      if (accept) {
        if (n == 0) return Action::kDeny;
        mfr_filter = d.makes[size_t(std::clamp(mfr, 0, n - 1))].make_id;
        filter = 0;
        from_mfr_select = true;
        car_list_show_stats = false;
        car_filter = CarFilter::kAll;
        screen = Screen::kCarList;
        car = 0;
        return Action::kAccept;
      }
      return Action::kNone;
    }
    case Screen::kCarList: {
      const auto cars = listed_cars(d);
      const int n = int(cars.size());
      if (b == Button::kLeft || b == Button::kRight) {
        if (n < 2) return Action::kNone;
        car = wrap(car, b == Button::kLeft ? -1 : 1, n);
        return Action::kMove;
      }
      if (b == Button::kToggle) {
        if (n == 0) return Action::kNone;
        car_list_show_stats = !car_list_show_stats;
        return Action::kMove;
      }
      if (b == Button::kSecondary || b == Button::kFilter) {
        car_filter = static_cast<CarFilter>((int(car_filter) + 1) % 4);
        car = 0;
        return Action::kMove;
      }
      if (back) {
        car_filter = CarFilter::kAll;
        if (from_mfr_select && !d.makes.empty()) {
          screen = Screen::kMfrSelect;
          return Action::kBack;
        }
        // The tutorial's list came from the home ticket.
        screen =
            (filter == 0 || (d.tutorial <= 1 && d.stats.total_medals == 0)) ? Screen::kHome : Screen::kAchievements;
        return Action::kBack;
      }
      if (accept) {
        if (n == 0) return Action::kDeny;
        const ClubCarEntry* chosen = cars[size_t(std::clamp(car, 0, n - 1))];
        if (!chosen->owned) {
          const int64_t buy_id = chosen->car_id;
          if (!chosen->is_barn_find) close();
          action_car = buy_id;
          pending_buy_car = buy_id;
          return Action::kBuyCar;
        }
        action_car = chosen->car_id;
        popup_cursor = 0;
        popup = Popup::kSelectAction;
        return Action::kAccept;
      }
      return Action::kNone;
    }
    case Screen::kDetails: {
      const auto& list = details_challenges(d);
      const int n = int(list.size());
      if (b == Button::kUp || b == Button::kDown) {
        if (n < 2) return Action::kNone;
        detail = wrap(detail, b == Button::kUp ? -1 : 1, n);
        return Action::kMove;
      }
      if (b == Button::kAccept || b == Button::kSecondary) {
        const ClubChallengeLine* sel = selected_detail(d);
        return (sel && sel->has_location) ? Action::kSetDestination : Action::kDeny;
      }
      if (b == Button::kToggle) {
        const ClubChallengeLine* sel = selected_detail(d);
        return (sel && sel->has_location) ? Action::kFastTravel : Action::kDeny;
      }
      if (back) {
        if (details_return == Screen::kClosed) {
          close();
          return Action::kClose;
        }
        screen = details_return;
        details_car = 0;
        return Action::kBack;
      }
      return Action::kNone;
    }
    case Screen::kLeaderboard: {
      const auto rows = leaderboard_rows(d);
      const int n = int(rows.size());
      if (b == Button::kUp || b == Button::kDown) {
        if (n < 2) return Action::kNone;
        leaderboard_row = wrap(leaderboard_row, b == Button::kUp ? -1 : 1, n);
        return Action::kMove;
      }
      if (b == Button::kToggle || b == Button::kSecondary || b == Button::kFilter ||
          b == Button::kLeft || b == Button::kRight) {
        leaderboard_filter = (leaderboard_filter == LeaderboardFilter::kAll)
                                 ? LeaderboardFilter::kFestivalStars
                                 : LeaderboardFilter::kAll;
        leaderboard_row = 0;
        return Action::kMove;
      }
      if (back) {
        screen = Screen::kHome;
        return Action::kBack;
      }
      return Action::kNone;
    }
  }
  return Action::kNone;
}

ClubMenu::Action ClubMenu::click_row(int idx, ClubMenuData& d) {
  if (idx < 0) return Action::kNone;
  if (popup == Popup::kSelectAction) {
    if (idx > 1) return Action::kNone;
    popup_cursor = idx;
    return press(Button::kAccept, d);
  }
  if (popup != Popup::kNone) return press(Button::kAccept, d);
  switch (screen) {
    case Screen::kHome: {
      const auto t = tickets(d);
      if (idx >= int(t.size())) return Action::kNone;
      if (home != idx) {
        home = idx;
        return Action::kMove;
      }
      return press(Button::kAccept, d);
    }
    case Screen::kAchievements: {
      if (idx >= int(d.achievements.size())) return Action::kNone;
      if (achievement != idx) {
        achievement = idx;
        return Action::kMove;
      }
      return press(Button::kAccept, d);
    }
    case Screen::kMfrSelect: {
      if (idx >= int(d.makes.size())) return Action::kNone;
      if (mfr != idx) {
        mfr = idx;
        return Action::kMove;
      }
      return press(Button::kAccept, d);
    }
    case Screen::kCarList: {
      const auto cars = listed_cars(d);
      if (idx >= int(cars.size())) return Action::kNone;
      if (car != idx) {
        car = idx;
        return Action::kMove;
      }
      return press(Button::kAccept, d);
    }
    case Screen::kDetails: {
      const auto& list = details_challenges(d);
      if (idx >= int(list.size())) return Action::kNone;
      if (detail != idx) {
        detail = idx;
        return Action::kMove;
      }
      return press(Button::kAccept, d);
    }
    case Screen::kLeaderboard: {
      const auto rows = leaderboard_rows(d);
      if (idx >= int(rows.size())) return Action::kNone;
      if (leaderboard_row != idx) {
        leaderboard_row = idx;
        return Action::kMove;
      }
      return Action::kNone;
    }
    case Screen::kIntro:
    case Screen::kClosed:
      return Action::kNone;
  }
  return Action::kNone;
}

ClubMenu::Action ClubMenu::click_button(int idx, ClubMenuData& d) {
  if (idx < 0) return Action::kNone;
  if (popup == Popup::kSelectAction) {
    return press(idx == 0 ? Button::kAccept : Button::kBack, d);
  }
  if (popup != Popup::kNone) {
    return press(idx == 0 ? Button::kAccept : Button::kBack, d);
  }
  switch (screen) {
    case Screen::kHome:
    case Screen::kAchievements:
    case Screen::kMfrSelect:
      return press(idx == 0 ? Button::kAccept : Button::kBack, d);
    case Screen::kCarList:
      if (idx == 0) return press(Button::kAccept, d);
      if (idx == 1) return press(Button::kToggle, d);
      if (idx == 2) return press(Button::kSecondary, d);
      return press(Button::kBack, d);
    case Screen::kDetails: {
      const ClubChallengeLine* sel = selected_detail(d);
      if (sel && sel->has_location) {
        if (idx == 0) return press(Button::kAccept, d);
        if (idx == 1) return press(Button::kToggle, d);
        return press(Button::kBack, d);
      }
      return press(Button::kBack, d);
    }
    case Screen::kLeaderboard:
      return press(idx == 0 ? Button::kToggle : Button::kBack, d);
    case Screen::kIntro:
      return press(Button::kAccept, d);
    case Screen::kClosed:
      return Action::kNone;
  }
  return Action::kNone;
}

std::vector<StringRef> rally_entry_text_refs() {
  return {rally_text::kGateTitle,    rally_text::kGateMsg,   rally_text::kConfirmTitle,
          rally_text::kConfirmMsg,  rally_text::kQuitTitle, rally_text::kQuitMsg};
}

std::vector<StringRef> club_text_refs() {
  using namespace club_text;
  std::vector<StringRef> v = {kTitle,
                              kCurrentChallenges,
                              kAchievements,
                              kAchievementProgress,
                              kAllChallenges,
                              kChallenges,
                              kMedals,
                              kMedalsRequired,
                              kMedalRequired,
                              kCarsRequired,
                              kCarRequired,
                              kMedalsAvailable,
                              kMedalAvailable,
                              kOwned,
                              kBegin,
                              kViewChallenges,
                              kSelectAction,
                              kSelectCar,
                              kTutorial,
                              kTutorialHome,
                              kTutorialCarList,
                              kTutorialChallengeList,
                              kTutorialGoToDetails,
                              kTutorialGoToHome,
                              kUnavailableTitle,
                              kUnavailableMsg,
                              kClubCarTitle,
                              kClubCarMsg,
                              kNotEligibleTitle,
                              kNotEligibleMsg,
                              kGetInCarRestrictedTitle,
                              kGetInCarRestrictedMsg,
                              kBarnFindTitle,
                              kBarnFindMsg,
                              kMedalEarned,
                              kFailed,
                              kHudMoreInfo,
                              kDetailsHintL,
                              kDetailsHintR,
                              kMfrSelect,
                              kSelect,
                              kBack,
                              kToggle,
                              kSetDestination,
                              kFastTravel,
                              kOk,
                              kCancel};
  for (int i = 60; i <= 69; ++i) {
    v.push_back(club_achievement_desc_ref(i, true));
    if (i > 60) v.push_back(club_achievement_desc_ref(i, false));
  }
  return v;
}

}  // namespace carview
