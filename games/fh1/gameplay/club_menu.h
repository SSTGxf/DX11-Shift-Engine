// The 1000 Club's menus on the title update's own scenes
// (docs/UI_SCENE_SCREENS.md; car_challenge_menus.xml, _intro.xml and
// _tutorial.xml in v4's media.zip): the intro video on the first visit, the
// home screen of tickets (H_CAR_CHALLENGE_HUB), the achievements
// (H_CAR_CHALLENGE_ACHIEVEMENTS), the eligible garage cars of an achievement
// (H_CAR_CHALLENGE_BUY_CARSELECT) with its SELECT ACTION popup, the current
// car's challenges (H_CAR_CHALLENGE_DETAILS), the tutorial popups, and the
// driving HUD's challenge items (947_HUD's HUDCarChallengePrompt).
//
// ClubMenu is the screens' model, with no renderer: ui_tests and
// club_rally_tests check it. ClubMenuData is what the drive session fills
// from the save and the package's challenge files.
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "freeroam/club.h"
#include "scene_screen.h"
#include "ui4_chrome.h"

namespace carview {

struct DriveHud;
struct DriveSession;

inline constexpr std::string_view kClubHomeScene = "H_CAR_CHALLENGE_HUB";
inline constexpr std::string_view kClubAchievementsScene = "H_CAR_CHALLENGE_ACHIEVEMENTS";
inline constexpr std::string_view kClubMfrSelectScene = "H_CAR_CHALLENGE_BUY_MFRSELECT";
inline constexpr std::string_view kClubCarListScene = "H_CAR_CHALLENGE_BUY_CARSELECT";
inline constexpr std::string_view kClubDetailsScene = "H_CAR_CHALLENGE_DETAILS";
inline constexpr std::string_view kClubLeaderboardScene = "H_CAR_CHALLENGE_LEADERBOARD";
inline constexpr std::string_view kClubPopupScene = "H_MESSAGE_POPUP";
// The intro video (car_challenge_intro.xml's IntroVideo) in the 1000 Club
// package's Media/UI/Videos/Splash_Intros.
inline constexpr std::string_view kClubIntroVideo = "car_challenges_intro";

// Every string the 1000 Club binds; the corpus test resolves each one.
namespace club_text {
inline constexpr StringRef kTitle{"CarChallenges", "IDS_PauseMenu_CarChallenges", 0, "1000 CLUB"};
inline constexpr StringRef kCurrentChallenges{"CarChallenges", "IDS_CurrentChallenges", 0, "CURRENT CAR CHALLENGES"};
inline constexpr StringRef kAchievements{"CarChallenges", "IDS_Achievements", 0, "1000 CLUB ACHIEVEMENTS"};
inline constexpr StringRef kAchievementProgress{"CarChallenges", "IDS_AchievementProgress", 0, "ACHIEVEMENT PROGRESS"};
inline constexpr StringRef kAllChallenges{"CarChallenges", "IDS_AllChallenges", 0, "VIEW ALL CHALLENGES"};
inline constexpr StringRef kChallenges{"CarChallenges", "IDS_Challenges", 0, "CHALLENGES"};
inline constexpr StringRef kMedals{"CarChallenges", "IDS_Progress", 0, "Medals"};
inline constexpr StringRef kMedalsRequired{"CarChallenges", "IDS_MedalsRequired", 0,
                                           "{0 - medal count} MEDALS REQUIRED"};
inline constexpr StringRef kMedalRequired{"CarChallenges", "IDS_MedalRequired", 0, "1 MEDAL REQUIRED"};
inline constexpr StringRef kCarsRequired{"CarChallenges", "IDS_CarsRequired", 0, "{0 - car count} NEW CARS REQUIRED"};
inline constexpr StringRef kCarRequired{"CarChallenges", "IDS_CarRequired", 0, "1 NEW CAR REQUIRED"};
inline constexpr StringRef kMedalsAvailable{"CarChallenges", "IDS_Recommendation_MedalsNeeded", 0,
                                            "{0} MEDALS AVAILABLE"};
inline constexpr StringRef kMedalAvailable{"CarChallenges", "IDS_Recommendation_MedalNeeded", 0, "{0} MEDAL AVAILABLE"};
inline constexpr StringRef kOwned{"CarChallenges", "IDS_CarSelect_Owned_Single", 0, "OWNED"};
inline constexpr StringRef kBegin{"CarChallenges", "IDS_Option_BeginChallenges", 0, "BEGIN CHALLENGES IN THIS CAR"};
inline constexpr StringRef kViewChallenges{"CarChallenges", "IDS_Option_ViewChallenges", 0, "VIEW CHALLENGES"};
inline constexpr StringRef kSelectAction{"CarChallenges", "IDS_Popup_Title_SelectAction", 0, "SELECT ACTION"};
inline constexpr StringRef kSelectCar{"CarChallenges", "IDS_HelpButton_SelectGarageCar", 0, "SELECT CAR"};
inline constexpr StringRef kTutorial{"CarChallenges", "IDS_Tutorial_PopupHeader", 0, "TUTORIAL"};
inline constexpr StringRef kTutorialHome{"CarChallenges", "IDS_Tutorial_CarChallengesHomeWelcome", 0,
                                         "Welcome to the 1000 CLUB Screen!"};
inline constexpr StringRef kTutorialCarList{"CarChallenges", "IDS_Tutorial_CarListWelcome", 0,
                                            "This is a list of cars in your garage that are eligible for this "
                                            "achievement."};
inline constexpr StringRef kTutorialChallengeList{"CarChallenges", "IDS_Tutorial_ChallengeListWelcome", 0,
                                                  "On this screen you can view a detailed description of how to "
                                                  "complete every challenge for your current car."};
inline constexpr StringRef kTutorialGoToDetails{"CarChallenges", "IDS_Tutorial_Prompt_GoToDetailsScreen", 0,
                                                "Enter the CURRENT CAR CHALLENGES screen to view all challenges for "
                                                "your car."};
inline constexpr StringRef kTutorialGoToHome{"CarChallenges", "IDS_Tutorial_Prompt_GoToHomeScreen", 0,
                                             "Visit the 1000 CLUB screen from the Pause Menu."};
inline constexpr StringRef kUnavailableTitle{"CarChallenges", "IDS_PauseMenu_Challenges_Unavailable_Title", 0,
                                             "1000 CLUB UNAVAILABLE"};
inline constexpr StringRef kUnavailableMsg{"CarChallenges", "IDS_PauseMenu_Challenges_Unavailable_Msg", 0,
                                           "You must earn a green wristband in Horizon Single Player before you can "
                                           "start competing in the 1000 CLUB."};
inline constexpr StringRef kClubCarTitle{"CarChallenges", "IDS_CannotUseClubCar_Title", 0, "FEATURE UNAVAILABLE"};
inline constexpr StringRef kClubCarMsg{"CarChallenges", "IDS_CannotUseClubCar_Body", 0,
                                       "Challenges cannot be completed using this car. To complete challenges, "
                                       "please use a car from your own garage."};
inline constexpr StringRef kNotEligibleTitle{"CarChallenges", "IDS_NotEligibleForChallengeTitle", 0, "NOT ELIGIBLE"};
inline constexpr StringRef kNotEligibleMsg{"CarChallenges", "IDS_NotEligibleForChallengeDesc", 0,
                                           "You haven't unlocked everything you need to complete this challenge yet"};
inline constexpr StringRef kGetInCarRestrictedTitle{"CarChallenges", "IDS_GetInCar_Restricted_Title", 0,
                                                    "CHANGE CAR NOT ALLOWED"};
inline constexpr StringRef kGetInCarRestrictedMsg{"CarChallenges", "IDS_GetInCar_Restricted_Msg", 0,
                                                  "Please return to single-player free roam to change your current "
                                                  "car."};
inline constexpr StringRef kBarnFindTitle{"CarChallenges", "IDS_CarSelect_BarnFindReady_Title", 0, "BARN FIND READY"};
inline constexpr StringRef kBarnFindMsg{"CarChallenges", "IDS_CarSelect_BarnFindReady_Msg", 0,
                                        "You must collect this car from Dak's Garage before you can use it."};
// The driving HUD.
inline constexpr StringRef kMedalEarned{"CarChallenges", "IDS_Hud_CompletedChallenge", 0, "MEDAL EARNED!"};
inline constexpr StringRef kFailed{"CarChallenges", "IDS_Hud_FailedChallenge", 0, "FAILED"};
inline constexpr StringRef kHudMoreInfo{"CarChallenges", "IDS_HudPrompt_MoreInfo", 0, "1000 Club Info"};
inline constexpr StringRef kDetailsHintL{"HelpButtons", "IDS_InputHint_CarChallengeDetails_L", 0, "PRESS"};
inline constexpr StringRef kDetailsHintR{"HelpButtons", "IDS_InputHint_CarChallengeDetails_R", 0,
                                         "TO VIEW CAR CHALLENGE DETAILS"};
// Help bars & manufacturer select.
inline constexpr StringRef kMfrSelect{"ScreenTitles", "IDS_Manufacturer_Select", 0, "MANUFACTURER SELECT"};
inline constexpr StringRef kSelect{"HelpButtons", "IDS_Select", 0, "SELECT"};
inline constexpr StringRef kBack{"HelpButtons", "IDS_Back", 0, "BACK"};
inline constexpr StringRef kToggle{"HelpButtons", "IDS_Toggle", 0, "TOGGLE"};
inline constexpr StringRef kSetDestination{"HelpButtons", "IDS_SetDestination", 0, "SET DESTINATION"};
inline constexpr StringRef kFastTravel{"PauseMenu", "IDS_FastTravel", 0, "FAST TRAVEL"};
inline constexpr StringRef kOk{"HelpButtons", "IDS_OK", 0, "OK"};
inline constexpr StringRef kCancel{"HelpButtons", "IDS_Cancel", 0, "CANCEL"};
}  // namespace club_text

// The achievement description for `remaining` medals or cars left:
// IDS_Achievement_Desc_<desc>_single / _plural ("EARN A MEDAL IN ONE MORE
// FORD." / "EARN A MEDAL IN {0} DIFFERENT FORDS.").
StringRef club_achievement_desc_ref(int desc, bool single);
// Replaces the first "{0...}" slot (the tables write "{0 - medal count}").
std::string format_count(std::string_view fmt, int n);

// One row of the achievements screen.
struct ClubAchievementLine {
  uint16_t id = 0;
  int desc = 0;  // IDS_Achievement_Desc_<desc>
  int have = 0, target = 1;
  bool per_car = true;
  bool unlocked = false;
  std::string name;  // the spa name ("" when no spa)
  int gamerscore = 0;
};
// The ten rows (216..225) for `stats` with the package's targets.
std::vector<ClubAchievementLine> club_achievement_lines(const freeroam::club::ClubMedalStats& stats);
// "EARN A MEDAL IN 3 DIFFERENT FORDS." for the medals or cars still needed
// (the full target when none is earned yet).
std::string club_achievement_desc(const ClubAchievementLine& a);
// "2 MEDALS REQUIRED" / "5 NEW CARS REQUIRED"; empty once unlocked.
std::string club_required_text(const ClubAchievementLine& a);

// One challenge of a car.
struct ClubChallengeLine {
  std::string title, description, hint, status;
  bool completed = false;
  double progress = 0.0;
  // Optional world target (named_transforms.xml, speed camera, event, or hub)
  // used by H_CAR_CHALLENGE_DETAILS Set Destination / Fast Travel and map pins.
  bool has_location = false;
  double target_x = 0.0, target_y = 0.0, target_z = 0.0;
  std::string location_name;
};

// A car with 1000 Club challenges (garage car, or unowned catalog car in VIEW ALL).
struct ClubCarEntry {
  int64_t car_id = 0;
  int64_t garage_id = 0;
  std::string name;       // MX-5 Miata
  std::string year_make;  // 1994 Mazda
  std::string class_letter;
  int pi = 0;
  freeroam::club::CarMedals medals;
  std::vector<std::string> challenge_titles;
  std::vector<bool> completed;
  // Achievements (216..225) the car counts toward, by index in
  // club_achievements().
  std::array<bool, 10> counts{};
  bool current = false;  // the driven car
  // Manufacturer, stats, ownership & full challenges for H_CAR_CHALLENGE_BUY_*.
  int64_t make_id = 0;
  std::string make_name;
  std::string flag;               // List_Country.IconPath texture key
  int drive_type = 0;             // 1 FWD, 2 RWD, 3 AWD; 0 unknown
  int engine_placement = 1;       // 1 front, 2 mid, 3 rear
  std::array<double, 5> stats{};  // Speed, Handling, Accel, Launch, Braking (0..10)
  int64_t base_cost = 0;
  bool owned = true;              // false for unowned catalog cars in VIEW ALL / achievements
  bool is_barn_find = false;      // true for uncollected Barn Find cars (cannot buy in Autoshow)
  std::string pack_name;          // optional DLC pack label
  std::vector<ClubChallengeLine> challenges;
};

// One row on H_CAR_CHALLENGE_LEADERBOARD (player + Horizon Festival Stars & rivals).
struct ClubLeaderboardRow {
  std::string player;
  std::string date;
  int medals = 0;
  int wristband = 0;  // 0..6
  bool is_player = false;
  bool is_star = false;
};

// One manufacturer tile on H_CAR_CHALLENGE_BUY_MFRSELECT (make_id == -1: ALL CARS).
struct ClubMakeEntry {
  int64_t make_id = -1;
  std::string name;
  std::string logo;
  int medals_earned = 0;
  int medals_total = 0;
  int cars_total = 0;
  int cars_owned = 0;
};

struct ClubMenuData {
  freeroam::club::ClubMedalStats stats;
  std::vector<ClubAchievementLine> achievements;
  std::vector<ClubCarEntry> garage;
  int current = -1;                           // index in `garage` of the driven car; -1: not a club car
  std::vector<ClubChallengeLine> challenges;  // the current car's
  bool current_begun = false;
  // The pause row's gate (empty: open): the unavailable popup's title and
  // message.
  StringRef gate_title{}, gate_message{};
  bool gated() const { return !gate_message.fallback.empty(); }
  int tutorial = 0;  // drive::DriveSave::club_tutorial
  // Retail VIEW ALL CHALLENGES catalog: all 1000 Club cars (owned + unowned)
  // and the manufacturers that have them (index 0: ALL CARS).
  std::vector<ClubCarEntry> all_cars;
  std::vector<ClubMakeEntry> makes;
  // 1000 Club Leaderboard entries (player + Horizon Festival AI stars/rivals).
  std::vector<ClubLeaderboardRow> leaderboard;
};

// The screens, the popup over them, and the selections.
struct ClubMenu {
  enum class Screen : uint8_t { kClosed, kIntro, kHome, kAchievements, kMfrSelect, kCarList, kDetails, kLeaderboard };
  enum class Popup : uint8_t { kNone, kTutorial, kSelectAction, kUnavailable };
  enum class Ticket : uint8_t { kCurrentCar, kAchievement, kViewAll, kLeaderboard };
  struct HubTicket {
    Ticket kind = Ticket::kAchievement;
    int achievement_index = -1;
  };
  enum class CarFilter : uint8_t { kAll, kOwned, kNeedsMedal, kIncomplete };
  enum class LeaderboardFilter : uint8_t { kAll, kFestivalStars };
  enum class Button : uint8_t { kUp, kDown, kLeft, kRight, kAccept, kBack, kToggle, kSecondary, kFilter };
  // What the drive does after a press.
  enum class Action : uint8_t {
    kNone,
    kMove,            // a selection moved (Vscroll)
    kAccept,          // a screen opened (Accept)
    kBack,            // back a screen (Cancel)
    kClose,           // closed (UnPause)
    kDeny,            // nothing there (DenyAccess)
    kBegin,           // BEGIN CHALLENGES IN `action_car`
    kTutorialStep,    // tutorial advanced: save `ClubMenuData::tutorial` = `tutorial_to`
    kBuyCar,          // unowned car picked in VIEW ALL: open Autoshow on `pending_buy_car`
    kSetDestination,  // A / X on H_CAR_CHALLENGE_DETAILS: route GPS to selected challenge
    kFastTravel,      // Y on H_CAR_CHALLENGE_DETAILS: fast travel to selected challenge
  };

  Screen screen = Screen::kClosed;
  Popup popup = Popup::kNone;
  StringRef tutorial_text{};
  int home = 0, achievement = 0, mfr = 0, car = 0, detail = 0, leaderboard_row = 0;
  uint16_t filter = 216;  // the car list's achievement (0: VIEW ALL / mfr_filter)
  int64_t mfr_filter = -1;
  bool from_mfr_select = false;
  bool car_list_show_stats = false;
  CarFilter car_filter = CarFilter::kAll;
  LeaderboardFilter leaderboard_filter = LeaderboardFilter::kAll;
  int popup_cursor = 0;   // Popup::kSelectAction: 0 = BEGIN, 1 = VIEW CHALLENGES
  int64_t action_car = 0;
  int64_t details_car = 0;
  Screen details_return = Screen::kHome;
  int64_t pending_buy_car = 0;
  int tutorial_to = 0;
  double opened_at = 0;  // the intro's start (drive time)

  bool open() const { return screen != Screen::kClosed; }
  // Opens from the pause row: the unavailable popup when gated, the intro
  // video on the first visit, else the home screen (with the tutorial's
  // welcome until a car is picked).
  void show(const ClubMenuData& d);
  // Opens directly on H_CAR_CHALLENGE_DETAILS (free-roam D-pad shortcut or VIEW CHALLENGES).
  void show_details(const ClubMenuData& d, int64_t car_id = 0, Screen return_to = Screen::kClosed);
  // The intro video ended (or was skipped).
  void intro_done(const ClubMenuData& d);
  void close() { *this = ClubMenu{}; }
  Action press(Button b, ClubMenuData& d);
  // Mouse hit-zone helpers (kHitRow / ui4::kHitButton).
  Action click_row(int idx, ClubMenuData& d);
  Action click_button(int idx, ClubMenuData& d);
  // True when the active screen's primary carousel moves Left/Right (for mouse wheel).
  bool is_horizontal() const {
    return popup == Popup::kNone &&
           (screen == Screen::kHome || screen == Screen::kMfrSelect || screen == Screen::kCarList);
  }

  // The home screen's tickets (with per-ticket achievement recommendation index).
  static std::vector<HubTicket> hub_tickets(const ClubMenuData& d);
  // The home screen's tickets: until the first medal (the tutorial), only
  // the first achievement; then the current car's challenges when begun in
  // it, achievement recommendation(s), VIEW ALL CHALLENGES, and LEADERBOARD.
  static std::vector<Ticket> tickets(const ClubMenuData& d);
  // The achievement the home ticket shows: the first not unlocked (216 first).
  static int next_achievement(const ClubMenuData& d);
  // The car list of achievement `filter`: garage cars that count toward it.
  static std::vector<int> cars_for(const ClubMenuData& d, uint16_t achievement);
  static const char* car_filter_label(CarFilter f);
  static const char* leaderboard_filter_label(LeaderboardFilter f);
  // Active entries shown on Screen::kCarList (all_cars filtered by mfr_filter or
  // eligible achievement cars when past tutorial, else garage cars, plus car_filter).
  std::vector<const ClubCarEntry*> listed_cars(const ClubMenuData& d) const;
  // Active rows shown on Screen::kLeaderboard (filtered & sorted descending by medals).
  std::vector<const ClubLeaderboardRow*> leaderboard_rows(const ClubMenuData& d) const;
  // Car and challenge list shown on Screen::kDetails.
  const ClubCarEntry* details_car_entry(const ClubMenuData& d) const;
  const std::vector<ClubChallengeLine>& details_challenges(const ClubMenuData& d) const;
  const ClubChallengeLine* selected_detail(const ClubMenuData& d) const;
};

// Session-level mouse hit-zone dispatchers (defined in apps/carview/drive_club.cpp)
// so drive_input_hub_screens.cpp can forward kHitRow / ui4::kHitButton cleanly.
bool club_menu_click(DriveSession& s, uint32_t hit_group, int hit_index);
bool club_menu_hover(DriveSession& s, uint32_t hit_group, int hit_index);

// Draws the open screen and popup on their scenes; false when the screen's
// scene is missing (the caller keeps the hand-drawn club screen).
// `hud`: the PlayerBar's wristband, car and credits (null: hidden).
bool draw_club_menu(ui::List& l, const ClubMenu& m, const ClubMenuData& d, float w, float h,
                    const DriveHud* hud = nullptr);

// The driving HUD's challenge items (947_HUD's HUDCarChallengePrompt): up to
// six of the current car's running challenges, each with its medal number,
// its description and its result once passed or failed.
struct ClubHudItem {
  int number = 1;  // the challenge's number in the car's list
  std::string text;
  std::string timer_text;  // live countdown for timed challenges (a_to_b, pass_interval)
  double progress = 0.0;
  enum class Result : uint8_t { kRunning, kPassed, kFailed } result = Result::kRunning;
  double result_age = 0.0;  // s since passed or failed
  double active_age = 0.0;  // s since challenge became active (drives ACTIVATING -> ACTIVE)
};
struct ClubHud {
  std::vector<ClubHudItem> items;
  bool details_hint = false;  // PRESS <dpad> TO VIEW CAR CHALLENGE DETAILS
  std::string instruction;    // the tutorial's prompt or onboarding notice (top left)
};
// How long a passed or failed item stays (matches 947_HUD COMPLETING 4.62 s / FAIL 3.54 s).
inline constexpr double kClubResultHold = 4.6;
inline constexpr double kClubFailHold = 3.55;
bool draw_club_hud(ui::List& l, const ClubHud& hud, float w, float h);

// Runtime 1000 Club package ownership flag (puboffer 2700) shared with Autoshow bonus-car pricing.
inline bool& club_pack_installed_storage() {
  static bool installed = false;
  return installed;
}
inline void set_club_pack_installed(bool installed) { club_pack_installed_storage() = installed; }
inline bool club_pack_installed() { return club_pack_installed_storage(); }

// 1000 Club challenge location markers & active Set Destination pin rendered on H_MAP.
struct ClubMapPin {
  bool active = false;
  std::string title;
  std::string location_name;
  double x = 0.0, z = 0.0;
  bool completed = false;
  bool pinned = false;
};
inline std::vector<ClubMapPin>& club_map_markers_storage() {
  static std::vector<ClubMapPin> markers;
  return markers;
}
inline ClubMapPin& club_map_pin_storage() {
  static ClubMapPin pin;
  return pin;
}
inline void set_club_map_markers(std::vector<ClubMapPin> markers) { club_map_markers_storage() = std::move(markers); }
inline void set_club_map_pin(const ClubMapPin& pin) { club_map_pin_storage() = pin; }
inline void clear_club_map_pin() { club_map_pin_storage() = {}; }
inline const std::vector<ClubMapPin>& club_map_markers() { return club_map_markers_storage(); }
inline const ClubMapPin& club_map_pin() { return club_map_pin_storage(); }

// A message on H_MESSAGE_POPUP (title on its pill, the message wrapped to
// the panel, the world dimmed) with `buttons` in the help bar; false when
// the scene is missing. The club's tutorials and the Rally entry use it.
bool draw_scene_message(ui::List& l, const std::string& title, const std::string& message,
                        const std::vector<ui4::Prompt>& buttons, float w, float h);

// Horizon Rally's entry from the pause row (game_start_rally.xml's gate and
// confirmation, rally.str).
namespace rally_text {
inline constexpr StringRef kGateTitle{"rally", "IDS_FirstTimeCareerError_Title", 0, "HORIZON RALLY"};
inline constexpr StringRef kGateMsg{"rally", "IDS_FirstTimeCareerError_Msg", 0,
                                    "You must earn a yellow wristband in Horizon Single Player before you can "
                                    "enter Horizon Rally."};
inline constexpr StringRef kConfirmTitle{"rally", "IDS_QuitHorizonToRally_Title", 0, "HORIZON RALLY"};
inline constexpr StringRef kConfirmMsg{"rally", "IDS_QuitHorizonToRally_Msg", 0,
                                       "Are you sure you want to quit Horizon Single Player and enter Horizon "
                                       "Rally?"};
// The hub's B (rally_event_entry_flow's return to Colorado Free Roam).
inline constexpr StringRef kQuitTitle{"rally", {}, 0xBA8F, "QUIT HORIZON RALLY"};
inline constexpr StringRef kQuitMsg{
    "rally", {}, 0xAAF4,
    "Are you sure you want to quit Horizon Rally and return to Colorado Free Roam?", true};
}  // namespace rally_text
// The Rally entry's popups: the yellow-wristband gate (A OK) and the
// confirmation (A OK, B CANCEL; rally_confirm.png); the hub's QUIT HORIZON
// RALLY (A OK, B CANCEL).
enum class RallyEntryPopup : uint8_t { kNone, kGate, kConfirm, kQuit };
bool draw_rally_entry_popup(ui::List& l, RallyEntryPopup p, float w, float h);

// The nodes the club screens bind (checked by the corpus test).
const std::vector<std::pair<std::string_view, std::vector<const char*>>>& club_screen_nodes();
// Every StringRef the club screens bind (checked by the corpus test).
std::vector<StringRef> club_text_refs();
// The Rally entry's strings (checked by the corpus test).
std::vector<StringRef> rally_entry_text_refs();

}  // namespace carview
