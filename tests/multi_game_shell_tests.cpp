// Pillar 5 unit tests: Interactive End-to-End Multi-Game Shell (FM3 & FH2).
// Verifies full career navigation, Showroom car purchase & swap, Upgrade PI/class
// deltas, live MotorsportTuning sliders, Pre-Race assists/CR bonus, Post-Race payout
// & save trigger, and HiDPI ui::List geometry invariants at 1280x720 & 2560x1440.
#include <array>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "drive/motorsport_sim.h"
#include "multi_game_shell.h"
#include "ui.h"

namespace {

int g_fail = 0;

void check(bool cond, const char* msg) {
  if (!cond) {
    std::fprintf(stderr, "FAIL: %s\n", msg);
    ++g_fail;
  }
}

std::vector<carview::ShellCarEntry> make_fm3_cars() {
  std::vector<carview::ShellCarEntry> cars;
  {
    carview::ShellCarEntry c{};
    c.ordinal = 1;
    c.media_name = "AUD_R8_08";
    c.display_name = "2008 Audi R8 4.2 FSI";
    c.make_name = "Audi";
    c.year = 2008;
    c.base_pi = 555;
    c.current_pi = 555;
    c.class_letter = "A";
    c.price_cr = 120000;
    c.owned = true;
    c.stats_0_10 = {7.1f, 6.8f, 7.2f, 7.6f, 6.7f};
    cars.push_back(c);
  }
  {
    carview::ShellCarEntry c{};
    c.ordinal = 2;
    c.media_name = "ACU_15_ARX01B_08";
    c.display_name = "2008 Acura #15 Lowe's Fernandez ARX-01b";
    c.make_name = "Acura";
    c.year = 2008;
    c.base_pi = 845;
    c.current_pi = 845;
    c.class_letter = "R2";
    c.price_cr = 45000;
    c.owned = false;
    c.stats_0_10 = {8.4f, 9.2f, 8.8f, 8.3f, 9.1f};
    cars.push_back(c);
  }
  {
    carview::ShellCarEntry c{};
    c.ordinal = 3;
    c.media_name = "PEU_908_09";
    c.display_name = "2009 Peugeot #9 Team Total 908 HDi FAP";
    c.make_name = "Peugeot";
    c.year = 2009;
    c.base_pi = 965;
    c.current_pi = 965;
    c.class_letter = "R1";
    c.price_cr = 1500000;
    c.owned = false;
    c.stats_0_10 = {9.4f, 9.6f, 9.3f, 8.9f, 9.5f};
    cars.push_back(c);
  }
  return cars;
}

std::vector<carview::ShellCarEntry> make_fh2_cars() {
  std::vector<carview::ShellCarEntry> cars;
  {
    carview::ShellCarEntry c{};
    c.ordinal = 101;
    c.media_name = "REN_MeganeRS250_10";
    c.display_name = "2010 Renault Megane RS 250";
    c.make_name = "Renault";
    c.year = 2010;
    c.base_pi = 640;
    c.current_pi = 640;
    c.class_letter = "B";
    c.price_cr = 28000;
    c.owned = true;
    c.stats_0_10 = {6.1f, 6.4f, 6.3f, 6.0f, 6.2f};
    cars.push_back(c);
  }
  {
    carview::ShellCarEntry c{};
    c.ordinal = 102;
    c.media_name = "LAM_Huracan_14";
    c.display_name = "2014 Lamborghini Huracan LP 610-4";
    c.make_name = "Lamborghini";
    c.year = 2014;
    c.base_pi = 880;
    c.current_pi = 880;
    c.class_letter = "S1";
    c.price_cr = 60000;
    c.owned = false;
    c.stats_0_10 = {8.6f, 8.2f, 9.0f, 9.2f, 8.3f};
    cars.push_back(c);
  }
  return cars;
}

bool instance_finite_and_in_bounds(const carview::ui::Instance& it, float fb_w, float fb_h) {
  for (int k = 0; k < 4; ++k) {
    if (!std::isfinite(it.rect[k]) || !std::isfinite(it.p[k]) || !std::isfinite(it.q[k]) ||
        !std::isfinite(it.r[k]) || !std::isfinite(it.m[k])) {
      return false;
    }
  }
  if (it.rect[0] > it.rect[2] || it.rect[1] > it.rect[3]) return false;
  if (it.rect[0] < -1.0f || it.rect[1] < -1.0f || it.rect[2] > fb_w + 1.0f || it.rect[3] > fb_h + 1.0f) {
    return false;
  }
  return true;
}

void verify_screen_render(const carview::MultiGameShell& shell, carview::ShellScreen screen, const char* tag,
                          bool expect_open_center) {
  carview::MultiGameShell copy = shell;
  copy.open(screen);

  carview::ui::List list_720;
  copy.render(list_720, 1280, 720, "LAGUNA SECA | FULL", "2008 Acura ARX-01b");

  carview::ui::List list_1440;
  copy.render(list_1440, 2560, 1440, "LAGUNA SECA | FULL", "2008 Acura ARX-01b");

  char buf[160];
  std::snprintf(buf, sizeof(buf), "%s: 1280x720 non-empty (%zu items)", tag, list_720.items().size());
  check(list_720.items().size() >= 30, buf);

  std::snprintf(buf, sizeof(buf), "%s: 2560x1440 exact item parity with 1280x720", tag);
  check(list_1440.items().size() == list_720.items().size(), buf);

  bool all_ok_720 = true;
  bool all_ok_1440 = true;
  bool scale_ok = true;
  bool center_clear = true;

  for (size_t i = 0; i < list_720.items().size(); ++i) {
    const auto& a = list_720.items()[i];
    if (!instance_finite_and_in_bounds(a, 1280.0f, 720.0f)) {
      all_ok_720 = false;
      std::fprintf(stderr, "  720p OOB/NaN in %s item %zu: [%.2f, %.2f, %.2f, %.2f] kind=%u\n", tag, i, a.rect[0],
                   a.rect[1], a.rect[2], a.rect[3], a.kind);
      break;
    }
    if (i < list_1440.items().size()) {
      const auto& b = list_1440.items()[i];
      if (!instance_finite_and_in_bounds(b, 2560.0f, 1440.0f)) {
        all_ok_1440 = false;
        std::fprintf(stderr, "  1440p OOB/NaN in %s item %zu: [%.2f, %.2f, %.2f, %.2f] kind=%u\n", tag, i, b.rect[0],
                     b.rect[1], b.rect[2], b.rect[3], b.kind);
        break;
      }
      for (int k = 0; k < 4; ++k) {
        if (std::fabs(b.rect[k] - a.rect[k] * 2.0f) > 1e-2f) {
          scale_ok = false;
        }
      }
    }
    // Confirm center 3D showroom window [440..940] x [76..660] is completely unobstructed on rail screens.
    if (expect_open_center && a.kind == carview::ui::kRoundRect) {
      const bool overlaps_center =
          (a.rect[2] > 440.0f) && (a.rect[0] < 940.0f) && (a.rect[3] > 76.0f) && (a.rect[1] < 660.0f);
      if (overlaps_center) {
        center_clear = false;
      }
    }
  }

  std::snprintf(buf, sizeof(buf), "%s: all 1280x720 instances finite and in-bounds", tag);
  check(all_ok_720, buf);
  std::snprintf(buf, sizeof(buf), "%s: all 2560x1440 instances finite and in-bounds", tag);
  check(all_ok_1440, buf);
  std::snprintf(buf, sizeof(buf), "%s: 2560x1440 geometry scales exactly 2.0x from 1280x720", tag);
  check(scale_ok, buf);
  if (expect_open_center) {
    std::snprintf(buf, sizeof(buf), "%s: center 3D showroom viewport remains unobstructed", tag);
    check(center_clear, buf);
  }
}

}  // namespace

int main() {
  using namespace carview;

  // 1. Screen argument parsing & screen names.
  check(MultiGameShell::parse_screen_arg("main") == ShellScreen::kMainMenu, "parse main");
  check(MultiGameShell::parse_screen_arg("EVENTS") == ShellScreen::kEventPicker, "parse EVENTS");
  check(MultiGameShell::parse_screen_arg("garage") == ShellScreen::kGarage, "parse garage");
  check(MultiGameShell::parse_screen_arg("buy") == ShellScreen::kGarage, "parse buy -> kGarage");
  check(MultiGameShell::parse_screen_arg("upgrade") == ShellScreen::kUpgradeTuning, "parse upgrade");
  check(MultiGameShell::parse_screen_arg("tuning") == ShellScreen::kUpgradeTuning, "parse tuning");
  check(MultiGameShell::parse_screen_arg("prerace") == ShellScreen::kPreRace, "parse prerace");
  check(MultiGameShell::parse_screen_arg("postrace") == ShellScreen::kPostRace, "parse postrace");
  check(MultiGameShell::parse_screen_arg("none") == ShellScreen::kHidden, "parse none");
  check(std::string(MultiGameShell::screen_name(ShellScreen::kMainMenu)) == "MAIN MENU", "screen_name main");

  // 2. PI -> Class mapping across FM3 (F..R1) and FH2 (D..X).
  check(MultiGameShell::class_letter_for_pi("fm3", 150) == "F", "FM3 PI 150 -> F");
  check(MultiGameShell::class_letter_for_pi("fm3", 250) == "E", "FM3 PI 250 -> E");
  check(MultiGameShell::class_letter_for_pi("fm3", 340) == "D", "FM3 PI 340 -> D");
  check(MultiGameShell::class_letter_for_pi("fm3", 410) == "C", "FM3 PI 410 -> C");
  check(MultiGameShell::class_letter_for_pi("fm3", 495) == "B", "FM3 PI 495 -> B");
  check(MultiGameShell::class_letter_for_pi("fm3", 580) == "A", "FM3 PI 580 -> A");
  check(MultiGameShell::class_letter_for_pi("fm3", 680) == "S", "FM3 PI 680 -> S");
  check(MultiGameShell::class_letter_for_pi("fm3", 790) == "R3", "FM3 PI 790 -> R3");
  check(MultiGameShell::class_letter_for_pi("fm3", 860) == "R2", "FM3 PI 860 -> R2");
  check(MultiGameShell::class_letter_for_pi("fm3", 950) == "R1", "FM3 PI 950 -> R1");

  check(MultiGameShell::class_letter_for_pi("fh2", 450) == "D", "FH2 PI 450 -> D");
  check(MultiGameShell::class_letter_for_pi("fh2", 560) == "C", "FH2 PI 560 -> C");
  check(MultiGameShell::class_letter_for_pi("fh2", 670) == "B", "FH2 PI 670 -> B");
  check(MultiGameShell::class_letter_for_pi("fh2", 780) == "A", "FH2 PI 780 -> A");
  check(MultiGameShell::class_letter_for_pi("fh2", 880) == "S1", "FH2 PI 880 -> S1");
  check(MultiGameShell::class_letter_for_pi("fh2", 950) == "S2", "FH2 PI 950 -> S2");
  check(MultiGameShell::class_letter_for_pi("fh2", 999) == "X", "FH2 PI 999 -> X");

  // 3. FM3 End-to-End Interactive Shell Workflow:
  //    kMainMenu -> kGarage -> Buy Car -> Select Car -> kUpgradeTuning -> Buy Upgrade (+PI delta)
  //    -> Adjust Tuning Sliders -> kEventPicker -> kPreRace -> Start Race -> kPostRace -> Save & Continue.
  MultiGameShell fm3;
  fm3.init("fm3", "FM3", /*start_credits=*/100000, /*start_level=*/2, /*start_xp=*/3200);
  fm3.set_catalog_cars(make_fm3_cars());
  fm3.set_tuning(drive::MotorsportTuning{});
  DrivingAssistsConfig fm3_assists{};
  fm3_assists.abs = true;
  fm3_assists.tcs = true;
  fm3_assists.stm = true;
  fm3_assists.autobrake = false;
  fm3_assists.suggested_line = SuggestedLineMode::kFull;
  fm3.set_assists(fm3_assists);

  check(!fm3.is_open(), "shell starts hidden");
  {
    ui::List hidden_list;
    fm3.render(hidden_list, 1280, 720, "Laguna Seca", "Audi R8");
    check(hidden_list.empty(), "kHidden emits zero UI instances");
  }

  // Open Main Menu -> navigate down twice to index 2 ("BUY CARS") -> Confirm -> kGarage.
  fm3.open(ShellScreen::kMainMenu);
  check(fm3.is_open() && fm3.active_screen() == ShellScreen::kMainMenu, "opened main menu");
  (void)fm3.handle_input(ShellNavInput::kDown);  // 1: Event List
  (void)fm3.handle_input(ShellNavInput::kDown);  // 2: Buy Cars
  (void)fm3.handle_input(ShellNavInput::kConfirm);
  check(fm3.active_screen() == ShellScreen::kGarage, "MainMenu -> Buy Cars opens kGarage");
  check(fm3.garage_buy_mode(), "Buy Cars opens showroom buy tab");

  // Try buying car index 2 (Peugeot 908, 1,500,000 CR) -> must fail cleanly.
  (void)fm3.handle_input(ShellNavInput::kDown);  // idx 1: Acura ARX-01b (45,000 CR)
  (void)fm3.handle_input(ShellNavInput::kDown);  // idx 2: Peugeot 908 (1,500,000 CR)
  const ShellStepResult fail_buy = fm3.handle_input(ShellNavInput::kConfirm);
  check(!fail_buy.swap_car && !fail_buy.save_requested, "insufficient CR blocks purchase");
  check(fm3.credits() == 100000, "credits unchanged on rejected purchase");

  // Move up to Acura ARX-01b (45,000 CR) -> Confirm buys & equips it!
  (void)fm3.handle_input(ShellNavInput::kUp);  // idx 1
  const ShellStepResult buy_res = fm3.handle_input(ShellNavInput::kConfirm);
  check(buy_res.swap_car && buy_res.selected_car_media == "ACU_15_ARX01B_08", "buy car emits swap_car");
  check(buy_res.save_requested, "buy car requests career save");
  check(fm3.credits() == 55000, "buy car deducts 45,000 CR (100000 -> 55000)");
  check(fm3.active_car_media() == "ACU_15_ARX01B_08", "active car updated to Acura ARX-01b");
  check(fm3.active_car_pi() == 845, "Acura ARX-01b base PI = 845");

  // Switch to MY CARS tab and select owned car -> emits swap_car again.
  (void)fm3.handle_input(ShellNavInput::kTabNext);
  check(!fm3.garage_buy_mode(), "TabNext switches to MY CARS tab");
  const ShellStepResult sel_owned = fm3.handle_input(ShellNavInput::kConfirm);
  check(sel_owned.swap_car && sel_owned.selected_car_media == "AUD_R8_08", "select owned Audi R8 emits swap_car");
  (void)fm3.handle_input(ShellNavInput::kDown);
  const ShellStepResult sel_acura = fm3.handle_input(ShellNavInput::kConfirm);
  check(sel_acura.swap_car && sel_acura.selected_car_media == "ACU_15_ARX01B_08", "re-select Acura emits swap_car");

  // Back -> MainMenu -> Paint & Livery cycles livery preset -> Upgrade & Tuning.
  (void)fm3.handle_input(ShellNavInput::kBack);
  check(fm3.active_screen() == ShellScreen::kMainMenu, "Back from Garage returns to Main Menu");
  (void)fm3.handle_input(ShellNavInput::kDown);  // 3: My Cars
  (void)fm3.handle_input(ShellNavInput::kDown);  // 4: Upgrade & Tuning
  (void)fm3.handle_input(ShellNavInput::kDown);  // 5: Paint & Livery
  const ShellStepResult liv_res = fm3.handle_input(ShellNavInput::kConfirm);
  check(liv_res.apply_livery && !liv_res.selected_livery.empty(), "Paint & Livery cycles livery preset");
  (void)fm3.handle_input(ShellNavInput::kUp);  // 4: Upgrade & Tuning
  (void)fm3.handle_input(ShellNavInput::kConfirm);
  check(fm3.active_screen() == ShellScreen::kUpgradeTuning, "entered Upgrade & Tuning");
  check(fm3.upgrade_tab() == 0, "Upgrade & Tuning starts on Upgrades tab");

  // Buy Street Engine (+14 PI, 4,500 CR) and Sport Engine (+12 PI, 9,000 CR) -> PI crosses R2 -> R1 (>= 876)!
  const int pi_before = fm3.active_car_pi();
  const uint64_t cr_before_upg = fm3.credits();
  const ShellStepResult upg1 = fm3.handle_input(ShellNavInput::kConfirm);
  check(upg1.apply_tuning && upg1.save_requested, "Engine Street upgrade triggers apply_tuning & save");
  check(fm3.upgrade_tier(0) == 1, "Engine tier advanced to 1 (Street)");
  check(fm3.active_car_pi() == pi_before + 14, "Engine Street adds +14 PI");
  check(fm3.credits() == cr_before_upg - 4500, "Engine Street deducted 4,500 CR");

  check(fm3.buy_or_install_upgrade(0), "Engine Sport install succeeds");
  check(fm3.buy_or_install_upgrade(0), "Engine Race install succeeds");
  check(fm3.upgrade_tier(0) == 3, "Engine at Race tier 3");
  check(!fm3.buy_or_install_upgrade(0), "cannot upgrade past Race tier 3");
  check(fm3.active_car_pi() == 885, "845 + 40 Engine Race = 885 PI");
  check(fm3.active_car() && fm3.active_car()->class_letter == "R1", "PI 885 promotes R2 -> R1 class");

  // Install Aero upgrade (cat 7) and verify live MotorsportTuning downforce increases!
  const double df_before = fm3.tuning().downforce_front_n;
  check(fm3.buy_or_install_upgrade(7), "Aero Street install succeeds");
  check(fm3.tuning().downforce_front_n > df_before, "Aero upgrade increases MotorsportTuning downforce_front_n");

  // Switch to Tuning tab (kTabNext) and adjust all 7 MotorsportTuning sliders!
  (void)fm3.handle_input(ShellNavInput::kTabNext);
  check(fm3.upgrade_tab() == 1, "TabNext switches to Tuning tab");
  const double psi_f0 = fm3.tuning().tyre_psi_front;
  const ShellStepResult t_psi = fm3.handle_input(ShellNavInput::kRight);
  check(t_psi.apply_tuning && fm3.tuning().tyre_psi_front > psi_f0, "slider 0 adjusts tyre_psi_front");

  (void)fm3.handle_input(ShellNavInput::kDown);  // 1: Tyre PSI Rear
  const double psi_r0 = fm3.tuning().tyre_psi_rear;
  (void)fm3.handle_input(ShellNavInput::kLeft);
  check(fm3.tuning().tyre_psi_rear < psi_r0, "slider 1 adjusts tyre_psi_rear");

  (void)fm3.handle_input(ShellNavInput::kDown);  // 2: Final Drive
  const double fd0 = fm3.tuning().final_drive;
  (void)fm3.handle_input(ShellNavInput::kRight);
  check(fm3.tuning().final_drive > fd0, "slider 2 adjusts final_drive");

  (void)fm3.handle_input(ShellNavInput::kDown);  // 3: Downforce Front
  const double dff0 = fm3.tuning().downforce_front_n;
  (void)fm3.handle_input(ShellNavInput::kRight);
  check(fm3.tuning().downforce_front_n > dff0, "slider 3 adjusts downforce_front_n");

  (void)fm3.handle_input(ShellNavInput::kDown);  // 4: Downforce Rear
  const double dfr0 = fm3.tuning().downforce_rear_n;
  (void)fm3.handle_input(ShellNavInput::kRight);
  check(fm3.tuning().downforce_rear_n > dfr0, "slider 4 adjusts downforce_rear_n");

  (void)fm3.handle_input(ShellNavInput::kDown);  // 5: Brake Balance
  const double bb0 = fm3.tuning().brake_balance_front;
  (void)fm3.handle_input(ShellNavInput::kRight);
  check(fm3.tuning().brake_balance_front > bb0, "slider 5 adjusts brake_balance_front");

  (void)fm3.handle_input(ShellNavInput::kDown);  // 6: Diff Accel Rear
  const double da0 = fm3.tuning().diff_accel_rear;
  (void)fm3.handle_input(ShellNavInput::kRight);
  check(fm3.tuning().diff_accel_rear > da0, "slider 6 adjusts diff_accel_rear");

  // Back -> MainMenu -> Event Picker -> Pre-Race -> Toggle Assists -> Start Race.
  (void)fm3.handle_input(ShellNavInput::kBack);
  check(fm3.active_screen() == ShellScreen::kMainMenu, "Back from Upgrade/Tuning -> Main Menu");
  fm3.open(ShellScreen::kEventPicker);
  (void)fm3.handle_input(ShellNavInput::kDown);  // Sebring
  const ShellStepResult ev_res = fm3.handle_input(ShellNavInput::kConfirm);
  check(ev_res.switch_hub_or_track && ev_res.selected_world_or_hub == "sebring", "EventPicker emits selected track");
  check(fm3.active_screen() == ShellScreen::kPreRace, "EventPicker Confirm opens kPreRace");

  // Toggle assists on Pre-Race and verify live CR bonus climbs!
  const int bonus_initial = fm3.assist_cr_bonus_pct();
  (void)fm3.handle_input(ShellNavInput::kUp);  // row 3: Braking Line
  (void)fm3.handle_input(ShellNavInput::kRight);
  (void)fm3.handle_input(ShellNavInput::kUp);  // row 2: STM
  (void)fm3.handle_input(ShellNavInput::kConfirm);
  (void)fm3.handle_input(ShellNavInput::kUp);  // row 1: TCS
  (void)fm3.handle_input(ShellNavInput::kConfirm);
  (void)fm3.handle_input(ShellNavInput::kUp);  // row 0: ABS
  (void)fm3.handle_input(ShellNavInput::kConfirm);
  check(!fm3.assists().abs && !fm3.assists().tcs && !fm3.assists().stm, "PreRace toggles ABS/TCS/STM off");
  check(fm3.assist_cr_bonus_pct() > bonus_initial + 25, "toggling assists off increases CR bonus live");

  // Move to row 4 (START RACE) and Confirm -> closes shell & emits start_race.
  (void)fm3.handle_input(ShellNavInput::kUp);  // wraps from 0 -> 4 (START RACE)
  const ShellStepResult start_res = fm3.handle_input(ShellNavInput::kConfirm);
  check(start_res.start_race, "PreRace START RACE emits start_race");
  check(!fm3.is_open() && fm3.active_screen() == ShellScreen::kHidden, "START RACE hides shell for live driving");

  // Post-Race -> Save & Continue claims payout once and saves.
  PostRaceSummary summary{};
  summary.event_title = "SEBRING GT CHALLENGE";
  summary.finish_position = 1;
  summary.total_racers = 8;
  summary.best_lap_s = 82.45;
  summary.clean_lap = true;
  summary.base_cr = 12000;
  summary.assist_bonus_cr = 4200;
  summary.clean_bonus_cr = 1500;
  summary.xp_earned = 1850;
  summary.driver_level = 3;
  summary.level_progress_01 = 0.74f;
  summary.car_level = 4;
  summary.affinity_discount_pct = 20;
  summary.standings_rows = {
      "1. PLAYER (ACU_15_ARX01B_08) - 1:22.45",
      "2. M. ROSSI (PEU_908_09) - 1:23.18",
      "3. A. TAKAHASHI (AUD_R15_09) - 1:23.92",
      "4. L. LAURENT (AST_DBR1_09) - 1:24.60",
  };
  fm3.set_post_race(summary);
  fm3.open(ShellScreen::kPostRace);
  const uint64_t cr_before_post = fm3.credits();
  const ShellStepResult post_res = fm3.handle_input(ShellNavInput::kConfirm);
  check(post_res.save_requested, "PostRace SAVE & CONTINUE requests save");
  check(fm3.active_screen() == ShellScreen::kMainMenu, "PostRace transitions to Main Menu");
  check(fm3.credits() == cr_before_post + 17700, "PostRace credits payout applied accurately");
  check(fm3.driver_level() == 3, "PostRace updates driver level");
  check(fm3.selected_event() && fm3.selected_event()->completed, "PostRace marks event completed");

  // Double-confirming PostRace without new set_post_race must not double-pay.
  fm3.open(ShellScreen::kPostRace);
  const uint64_t cr_after_claim = fm3.credits();
  (void)fm3.handle_input(ShellNavInput::kConfirm);
  check(fm3.credits() == cr_after_claim, "PostRace payout is idempotent per summary");

  // 4. Verify all 6 screens render cleanly at 1280x720 AND 2560x1440 for FM3!
  verify_screen_render(fm3, ShellScreen::kMainMenu, "FM3/MainMenu", /*expect_open_center=*/true);
  verify_screen_render(fm3, ShellScreen::kEventPicker, "FM3/EventPicker", /*expect_open_center=*/true);
  verify_screen_render(fm3, ShellScreen::kGarage, "FM3/Garage", /*expect_open_center=*/true);
  fm3.set_upgrade_tab(0);
  verify_screen_render(fm3, ShellScreen::kUpgradeTuning, "FM3/Upgrades", /*expect_open_center=*/true);
  fm3.set_upgrade_tab(1);
  verify_screen_render(fm3, ShellScreen::kUpgradeTuning, "FM3/Tuning", /*expect_open_center=*/true);
  verify_screen_render(fm3, ShellScreen::kPreRace, "FM3/PreRace", /*expect_open_center=*/false);
  verify_screen_render(fm3, ShellScreen::kPostRace, "FM3/PostRace", /*expect_open_center=*/false);

  // 5. FH2 Verification (Horizon amber theme, 6 hubs, Autoshow -> S1 -> S2 upgrade, all 6 screens).
  MultiGameShell fh2;
  fh2.init("fh2", "FH2", 120000, 4, 9500);
  fh2.set_catalog_cars(make_fh2_cars());
  fh2.set_post_race(summary);
  fh2.open_from_arg("buy");
  check(fh2.active_screen() == ShellScreen::kGarage && fh2.garage_buy_mode(), "FH2 open_from_arg(buy)");
  (void)fh2.handle_input(ShellNavInput::kDown);  // Lamborghini Huracan LP 610-4 (60,000 CR, S1 880)
  const ShellStepResult fh2_buy = fh2.handle_input(ShellNavInput::kConfirm);
  check(fh2_buy.swap_car && fh2_buy.selected_car_media == "LAM_Huracan_14", "FH2 buys & swaps Huracan");
  check(fh2.credits() == 60000, "FH2 Huracan deducts 60,000 CR");
  check(fh2.active_car() && fh2.active_car()->class_letter == "S1", "FH2 Huracan starts in S1");
  check(fh2.buy_or_install_upgrade(2), "FH2 Turbo Street (+18 PI -> 898)");
  check(fh2.buy_or_install_upgrade(2), "FH2 Turbo Sport (+16 PI -> 914 -> S2)");
  check(fh2.active_car_pi() == 914 && fh2.active_car()->class_letter == "S2", "FH2 upgrades Huracan S1 -> S2");

  verify_screen_render(fh2, ShellScreen::kMainMenu, "FH2/MainMenu", /*expect_open_center=*/true);
  verify_screen_render(fh2, ShellScreen::kEventPicker, "FH2/EventPicker", /*expect_open_center=*/true);
  verify_screen_render(fh2, ShellScreen::kGarage, "FH2/Garage", /*expect_open_center=*/true);
  fh2.set_upgrade_tab(0);
  verify_screen_render(fh2, ShellScreen::kUpgradeTuning, "FH2/Upgrades", /*expect_open_center=*/true);
  fh2.set_upgrade_tab(1);
  verify_screen_render(fh2, ShellScreen::kUpgradeTuning, "FH2/Tuning", /*expect_open_center=*/true);
  verify_screen_render(fh2, ShellScreen::kPreRace, "FH2/PreRace", /*expect_open_center=*/false);
  verify_screen_render(fh2, ShellScreen::kPostRace, "FH2/PostRace", /*expect_open_center=*/false);

  // 6. CPU Rasterization sanity check (proves every glyph & shape rasterizes cleanly).
  {
    ui::List list;
    fm3.open(ShellScreen::kPreRace);
    fm3.render(list, 1280, 720, "SEBRING", "ACURA ARX-01B");
    std::vector<uint8_t> fb(1280u * 720u * 4u, 0u);
    ui::rasterize(list.items(), fb, 1280, 720);
    size_t lit_pixels = 0;
    for (size_t i = 3; i < fb.size(); i += 4) {
      if (fb[i] > 0) ++lit_pixels;
    }
    check(lit_pixels > 100000, "CPU rasterize produces crisp non-empty shell framebuffer");
  }

  if (g_fail == 0) {
    std::printf("PASS: multi_game_shell_tests (FM3 + FH2 full workflow & HiDPI 720p/1440p geometry)\n");
    return 0;
  }
  std::fprintf(stderr, "FAILED: %d check(s) failed\n", g_fail);
  return 1;
}
