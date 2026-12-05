// Pillar 5: Clean-Room Interactive End-to-End Multi-Game Shell (FM3 & FH2).
// Provides full career/showroom/garage/upgrade/tuning/pre-race/post-race menus
// rendered into carview::ui::List with logical 1280x720 -> HiDPI scaling.
// Zero Vulkan/SDL dependencies; zero guest symbols; 100% headless-testable.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "drive/motorsport_sim.h"
#include "multi_game_replay_rewind.h"
#include "ui.h"

namespace carview {

enum class ShellScreen : uint8_t {
  kHidden = 0,
  kMainMenu = 1,
  kEventPicker = 2,
  kGarage = 3,
  kUpgradeTuning = 4,
  kPreRace = 5,
  kPostRace = 6,
};

struct ShellCarEntry {
  int32_t ordinal = 0;
  std::string media_name;
  std::string display_name;
  std::string make_name;
  int year = 2008;
  int base_pi = 500;
  int current_pi = 500;
  std::string class_letter = "A";
  uint64_t price_cr = 45000;
  bool owned = false;
  std::array<float, 5> stats_0_10{6.5f, 6.2f, 6.8f, 6.4f, 6.0f};  // Speed, Handling, Accel, Launch, Braking
};

struct ShellEventEntry {
  std::string id;
  std::string title;
  std::string subtitle;  // e.g. "Laguna Seca | 3 Laps | Class R3" or "Nice -> Sisteron | Road Trip"
  std::string world_or_hub;
  uint32_t laps = 3;
  uint64_t reward_cr = 15000;
  uint32_t reward_xp = 1200;
  bool completed = false;
};

enum class ShellNavInput : uint8_t {
  kNone = 0,
  kUp,
  kDown,
  kLeft,
  kRight,
  kConfirm,
  kBack,
  kTabNext,
  kTabPrev,
};

struct ShellStepResult {
  bool start_race = false;          // launch/resume live driving with selected event & assists
  bool swap_car = false;            // live 3D car hot-swap requested
  std::string selected_car_media;
  bool apply_tuning = false;        // live MotorsportTuning updated -> re-apply to physics
  bool apply_livery = false;        // cycle livery preset (motorsport, horizon, gulf, none)
  std::string selected_livery;
  bool save_requested = false;      // persist career save immediately
  bool switch_hub_or_track = false;
  std::string selected_world_or_hub;
};

struct PostRaceSummary {
  std::string event_title;
  uint32_t finish_position = 1;
  uint32_t total_racers = 8;
  double best_lap_s = 82.45;
  bool clean_lap = true;
  uint64_t base_cr = 12000;
  uint64_t assist_bonus_cr = 3000;
  uint64_t clean_bonus_cr = 1500;
  uint32_t xp_earned = 1450;
  uint32_t driver_level = 2;
  float level_progress_01 = 0.62f;
  uint32_t car_level = 2;
  int affinity_discount_pct = 10;
  std::vector<std::string> standings_rows;  // e.g. "1. PLAYER (ACU_15_ARX01B_08) - 1:22.45"
};

enum class RaceFlowState : uint8_t {
  kIdle = 0,
  kCountdown = 1,
  kRacing = 2,
  kFinished = 3,
};

// Headless-testable controller for 3-2-1-GO grid countdown, lap completion detection,
// one-shot Post-Race trigger, and position/assist/clean-lap CR & XP reward calculation.
class RaceFlowController {
 public:
  static constexpr double kCountdownDurationSec = 3.0;
  static constexpr double kGoBannerDurationSec = 0.8;

  void start_race(std::string event_title, uint32_t total_laps, uint64_t base_cr, uint32_t base_xp,
                  bool countdown = true);
  void reset();
  void step(double dt_sec, uint32_t current_lap, bool race_finished, uint32_t position, uint32_t total_racers,
            double best_lap_s, bool clean_lap);

  RaceFlowState state() const { return state_; }
  bool controls_locked() const { return state_ == RaceFlowState::kCountdown; }
  bool should_open_post_race();
  std::string countdown_label() const;
  float countdown_progress_01() const;

  const std::string& event_title() const { return event_title_; }
  uint32_t total_laps() const { return total_laps_; }
  uint32_t current_lap() const { return current_lap_; }

  PostRaceSummary build_post_race_summary(const DrivingAssistsConfig& assists, uint32_t driver_level,
                                          uint64_t driver_xp, uint32_t car_level,
                                          const std::vector<std::string>& standings) const;

 private:
  RaceFlowState state_ = RaceFlowState::kIdle;
  std::string event_title_;
  uint32_t total_laps_ = 3;
  uint32_t current_lap_ = 1;
  uint64_t base_cr_ = 15000;
  uint32_t base_xp_ = 1200;
  double elapsed_countdown_s_ = 0.0;
  double go_banner_remaining_s_ = 0.0;
  bool post_race_pending_ = false;
  uint32_t finish_position_ = 1;
  uint32_t total_racers_ = 8;
  double best_lap_s_ = 0.0;
  bool clean_lap_ = true;
};

class MultiGameShell {
 public:
  static constexpr size_t kUpgradeCategoryCount = 8;  // Engine, Exhaust, Turbo, Brakes, Suspension, Tyres, Weight, Aero
  static constexpr int kMaxUpgradeTier = 3;           // 0=Stock, 1=Street, 2=Sport, 3=Race
  static constexpr size_t kTuningSliderCount = 7;     // TyrePSI F/R, FinalDrive, Aero F/R, BrakeBal, DiffAccel

  void init(std::string game_id, std::string badge, uint64_t start_credits, uint32_t start_level,
            uint64_t start_xp);

  void set_catalog_cars(std::vector<ShellCarEntry> cars);
  void set_events(std::vector<ShellEventEntry> events);
  void set_tuning(const drive::MotorsportTuning& tuning);
  void set_assists(const DrivingAssistsConfig& assists);
  void set_post_race(const PostRaceSummary& summary);

  void open(ShellScreen screen);
  void open_from_arg(std::string_view arg);
  void close();
  bool is_open() const { return screen_ != ShellScreen::kHidden; }
  ShellScreen active_screen() const { return screen_; }

  static ShellScreen parse_screen_arg(std::string_view s);
  static const char* screen_name(ShellScreen s);
  static std::string class_letter_for_pi(std::string_view game_id, int pi);

  ShellStepResult handle_input(ShellNavInput nav);
  ShellStepResult handle_pointer(float px, float py, uint32_t fb_w, uint32_t fb_h, bool clicked);

  size_t main_cursor() const { return main_cursor_; }
  size_t event_cursor() const { return event_cursor_; }
  size_t garage_cursor() const { return garage_cursor_; }
  size_t upgrade_cursor() const { return upgrade_cursor_; }
  size_t tuning_cursor() const { return tuning_cursor_; }
  size_t prerace_cursor() const { return prerace_cursor_; }

  uint64_t credits() const { return credits_; }
  uint32_t driver_level() const { return driver_level_; }
  uint64_t driver_xp() const { return driver_xp_; }
  const drive::MotorsportTuning& tuning() const { return tuning_; }
  const DrivingAssistsConfig& assists() const { return assists_; }
  int active_car_pi() const;
  std::string active_car_media() const;
  int upgrade_tier(size_t cat) const;
  bool buy_or_install_upgrade(size_t cat);

  int upgrade_tab() const { return upgrade_tab_; }
  void set_upgrade_tab(int tab);
  bool garage_buy_mode() const { return garage_tab_ == 0; }
  void set_garage_buy_mode(bool buy_mode);
  int assist_cr_bonus_pct() const;
  std::string active_livery() const;
  std::string status_banner() const { return status_banner_; }
  const ShellEventEntry* selected_event() const;
  const ShellCarEntry* active_car() const;

  void render(ui::List& out_ui, uint32_t fb_w, uint32_t fb_h, std::string_view track_label,
              std::string_view active_car_label) const;
  void render_countdown_overlay(ui::List& out_ui, uint32_t fb_w, uint32_t fb_h, std::string_view label,
                                float progress_01, uint32_t accent) const;

 private:
  struct BenchmarkReadout {
    double zero_to_100_s = 3.8;
    double top_speed_kmh = 285.0;
    double lat_g_120 = 1.15;
    int pi = 500;
    std::string class_letter = "A";
  };

  bool is_fh2() const;
  uint32_t accent_color() const;
  std::vector<size_t> visible_garage_indices() const;
  void clamp_cursors();
  void recompute_car_performance(size_t car_idx);
  void apply_upgrades_to_tuning(size_t car_idx);
  uint64_t next_upgrade_cost(size_t cat, int current_tier) const;
  int next_upgrade_pi_delta(size_t cat, int current_tier) const;
  BenchmarkReadout compute_live_benchmarks(const ShellCarEntry* car) const;

  void render_header_and_footer(ui::List& out_ui, float vw, float vh, std::string_view track_label,
                                std::string_view active_car_label) const;
  void render_main_menu(ui::List& out_ui, float vw, float vh, std::string_view active_car_label) const;
  void render_event_picker(ui::List& out_ui, float vw, float vh) const;
  void render_garage(ui::List& out_ui, float vw, float vh) const;
  void render_upgrade_tuning(ui::List& out_ui, float vw, float vh) const;
  void render_pre_race(ui::List& out_ui, float vw, float vh, std::string_view track_label) const;
  void render_post_race(ui::List& out_ui, float vw, float vh) const;
  void render_stat_bars(ui::List& out_ui, float x, float y, float width, const std::array<float, 5>& stats,
                        const std::array<float, 5>* preview_stats = nullptr) const;

  std::string game_id_ = "fm3";
  std::string badge_ = "FM3";
  uint64_t credits_ = 50000;
  uint32_t driver_level_ = 1;
  uint64_t driver_xp_ = 0;

  ShellScreen screen_ = ShellScreen::kHidden;

  std::vector<ShellCarEntry> cars_;
  std::vector<std::array<float, 5>> base_car_stats_;
  std::vector<std::array<int, kUpgradeCategoryCount>> car_upgrades_;
  size_t active_car_idx_ = 0;

  std::vector<ShellEventEntry> events_;
  size_t selected_event_idx_ = 0;

  drive::MotorsportTuning tuning_{};
  DrivingAssistsConfig assists_{};
  PostRaceSummary post_race_{};
  bool post_race_claimed_ = false;

  size_t main_cursor_ = 0;
  size_t event_cursor_ = 0;
  int garage_tab_ = 0;  // 0 = Buy Cars / Autoshow (all), 1 = My Cars / Garage (owned)
  size_t garage_cursor_ = 0;
  int upgrade_tab_ = 0;  // 0 = Upgrades, 1 = Tuning
  size_t upgrade_cursor_ = 0;
  size_t tuning_cursor_ = 0;
  size_t prerace_cursor_ = 4;  // default focus on START RACE button

  size_t livery_idx_ = 0;
  std::string status_banner_;
};

}  // namespace carview
