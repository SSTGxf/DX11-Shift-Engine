// Pillar 5: Clean-Room Interactive End-to-End Multi-Game Shell (FM3, FM4 & FH2).
// Career/showroom/garage/upgrade/tuning/pre-race/post-race menus into carview::ui::List.
// Zero Vulkan/SDL dependencies; zero guest symbols; 100% headless-testable.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "cars/livery_compositor.h"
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
  kUpgrades = 4,
  kPreRace = 5,
  kPostRace = 6,
  kLiveryEditor = 7,
  kPerks = 8,
  kStarterCar = 9,
  kWheelspin = 10,
};

enum class UpgradeCategory : uint8_t {
  kEngine = 0,
  kExhaust = 1,
  kTurboSupercharger = 2,
  kBrakes = 3,
  kSuspension = 4,
  kTyres = 5,
  kWeightReduction = 6,
  kAero = 7,
  kIntake = 8,
  kAntiRollBars = 9,
  kTransmission = 10,
  kDifferential = 11,
  kClutch = 12,
  kEngineSwap = 13,
  kDrivetrainSwap = 14,
  kAspirationSwap = 15,
  kCount = 16,
};

struct ShellUpgradeOption {
  UpgradeCategory category = UpgradeCategory::kEngine;
  int level = 1;        // 1=Street, 2=Sport, 3=Race (or conversion option 1..N)
  int32_t part_id = 0;  // optional gamedb.slt part/swap row ID
  std::string label;    // e.g. "RACE CAMSHAFT", "6.2L V8 SWAP", "AWD DRIVETRAIN"
  std::string description;
  uint64_t cost_cr = 4500;
  int pi_delta = 10;            // incremental PI gain when fitted over previous level
  double power_scale = 1.0;     // engine torque multiplier (>1.0 adds power)
  double mass_delta_kg = 0.0;   // negative = lighter
  double grip_scale = 1.0;      // tyre friction multiplier
  int swap_drivetrain = -1;     // -1=unchanged, 0=RWD, 1=FWD, 2=AWD
  int swap_aspiration = -1;     // -1=unchanged, 0=NA, 1=Turbo, 2=Supercharger
  int32_t swap_engine_id = -1;  // gamedb EngineID for Engine Swap
  bool is_conversion_swap = false;
};

struct CarFittedUpgrades {
  std::array<int, 16> levels{};
  std::array<int32_t, 16> part_ids{};
  int32_t fitted_engine_swap_id = -1;
  int fitted_drivetrain_swap = -1;  // -1=stock, 0=RWD, 1=FWD, 2=AWD
  int fitted_aspiration_swap = -1;  // -1=stock, 0=NA, 1=Turbo, 2=Supercharger
};

struct AssistSettingRow {
  std::string key;
  std::string label;
  std::string value_label;
  int bonus_pct = 0;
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
  std::array<float, 4> thumb_uv{0.0f, 0.0f, 0.0f, 0.0f};
  bool has_thumb = false;
  std::array<float, 4> make_logo_uv{0.0f, 0.0f, 0.0f, 0.0f};
  bool has_make_logo = false;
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

struct Fh2CareerEventRow {
  std::string mode;         // "championship", "roadtrip", "bucketlist", "showcase", "carmeet"
  int64_t id = 0;
  std::string category;     // "CHAMPIONSHIP", "ROAD TRIP", "BUCKET LIST", "SHOWCASE", "CAR MEET"
  std::string title;
  std::string subtitle;     // e.g. "NICE // 4 STAGES // MODERN SUPERCAR"
  std::string reward_text;  // e.g. "25,000 CR"
  bool completed = false;
};

struct Fh2StarterOption {
  std::string media_name;
  std::string display_name;
  std::string make_name;
  int year = 2000;
  int pi = 550;
  std::string class_letter = "B";
  std::string desc;
};

struct Fh2BarnFindRow {
  int index = 0;
  std::string name;
  std::string car_media;
  std::string hub_name;
  bool discovered = false;
  bool restored = false;
  bool claimed = false;
  float restore_pct = 0.0f;
};

struct ShellFh2PerkEntry {
  int id = 0;
  int row = 0;
  int col = 0;
  int cost_sp = 1;
  std::string title;
  std::string desc;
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
  kSecondary,  // Gamepad X / Keyboard X (Restart race, Showroom turntable, etc.)
  kFilter,     // Gamepad Y / Keyboard Y (Filter make, Wheelspin, etc.)
};

struct ShellContext {
  int fm4_world_tour_season = 1;
  int fm4_world_tour_max_seasons = 10;
  int fm4_affinity_level = 0;
  int fm4_affinity_discount_pct = 0;
  std::string fm4_affinity_make;
  bool fm4_loyalty_imported = false;
  std::string fm4_rivals_summary;

  std::string fh2_wristband_name = "Yellow Wristband";
  int fh2_skill_points = 3;
  int fh2_pending_wheelspins = 1;
  uint32_t fh2_perks_mask = (1u << 12);  // center (2,2) root perk unlocked
  int fh2_bucket_lists_done = 0;
  int fh2_bucket_lists_total = 30;
  int fh2_championships_done = 0;
  std::string fh2_last_wheelspin_label;
};

struct ShellStepResult {
  bool start_race = false;          // launch/resume live driving with selected event & assists
  bool swap_car = false;            // live 3D car hot-swap requested
  std::string selected_car_media;
  bool apply_tuning = false;        // live MotorsportTuning updated -> re-apply to physics
  bool dirty_physics_rebuild = false;  // upgrade/swap or tuning mutated -> rebuild CarParams + MotorsportTuning
  bool assists_changed = false;        // DrivingAssistsConfig updated -> re-apply VehicleAssists
  bool apply_livery = false;        // cycle livery preset (motorsport, horizon, gulf, none)
  std::string selected_livery;
  bool apply_custom_livery = false; // rebake livery_document() via LiveryCompositor & upload to GPU
  bool save_livery_file = false;    // serialize livery_document() to livery file on disk
  bool load_livery_file = false;    // load livery file from disk into livery_document()
  bool save_requested = false;      // persist career save immediately
  bool switch_hub_or_track = false;
  std::string selected_world_or_hub;
  bool launch_autovista = false;    // jump directly into FM4 Autovista showroom walkaround
  int unlock_fh2_perk_id = -1;      // >= 0 when user unlocks a perk tile in the 5x5 grid
  bool spin_fh2_wheelspin = false;  // true when user triggers a Horizon Wheelspin
  bool open_fh2_world_map = false;  // true when user selects WORLD MAP from Main Menu
  bool open_fh2_showroom = false;   // true when user launches uiautoshow turntable view
  std::string launch_fh2_mode;      // "championship", "roadtrip", "bucketlist", "showcase", "carmeet"
  int64_t launch_fh2_id = -1;       // championship id, hub index (0..5), or bucket list id (1..30)
  std::string starter_car_media;    // chosen starter car media_name from ShellScreen::kStarterCar
  int claim_barn_find_idx = -1;     // >= 0 when player claims a restored Barn Find in Garage/Events
  bool restart_race = false;        // true when user selects Restart from Post-Race
  bool open_photo_mode = false;     // true when user selects Photo Mode from FH2 Pause/Main Menu
  bool open_controls = false;       // true when user selects Controls from FH2 Pause/Main Menu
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
  // 0..7: Engine, Exhaust, Turbo/Supercharger, Brakes, Suspension, Tyres, Weight, Aero
  // 8..12: Intake, Anti-Roll Bars, Transmission, Differential, Clutch
  // 13..15: Conversion Swaps (Engine Swap, Drivetrain Swap, Aspiration Swap)
  static constexpr size_t kUpgradeCategoryCount = 16;
  static constexpr size_t kCoreUpgradeCategoryCount = 8;
  static constexpr size_t kConversionCategoryStart = 13;
  static constexpr int kMaxUpgradeTier = 3;           // 0=Stock, 1=Street, 2=Sport, 3=Race
  static constexpr size_t kTuningSliderCount =
      16;  // TyrePSI F/R, FinalDrive, Aero F/R, BrakeBal, DiffAccel + Camber/ARB/Springs/Height/Diff
  static constexpr size_t kPaintFinishCount = 5;      // Manufacturer, Metallic, Matte, Pearl, Two-Tone
  static constexpr size_t kPaintSwatchCount = 10;     // 10 curated paint color swatches
  static constexpr size_t kLiveryPresetCount = 4;     // Motorsport, Horizon, Gulf, Clean Stock
  static constexpr size_t kVinylShapeCount = 8;       // 8 stampable vinyl vector shapes
  static constexpr size_t kVinylInkCount = 8;         // 8 vivid vinyl ink color swatches
  static constexpr size_t kFh2PerkCount = 25;         // 5x5 FH2 Horizon Perks grid

  MultiGameShell();

  void init(std::string game_id, std::string badge, uint64_t start_credits, uint32_t start_level,
            uint64_t start_xp);

  void set_catalog_cars(std::vector<ShellCarEntry> cars);
  void set_car_artwork(size_t car_idx, std::array<float, 4> thumb_uv, bool has_thumb,
                       std::array<float, 4> make_logo_uv, bool has_make_logo);
  void set_title_logo(std::array<float, 4> logo_uv, float aspect_w_over_h);
  size_t catalog_car_count() const { return cars_.size(); }
  const ShellCarEntry* catalog_car(size_t idx) const { return idx < cars_.size() ? &cars_[idx] : nullptr; }
  void set_events(std::vector<ShellEventEntry> events);
  void set_fh2_career_events(std::vector<Fh2CareerEventRow> rows);
  const std::vector<Fh2CareerEventRow>& fh2_career_events() const { return fh2_career_events_; }
  void set_fh2_starter_options(std::vector<Fh2StarterOption> opts);
  const std::vector<Fh2StarterOption>& fh2_starter_options() const { return fh2_starter_options_; }
  void set_fh2_barn_finds(std::vector<Fh2BarnFindRow> barns);
  const std::vector<Fh2BarnFindRow>& fh2_barn_finds() const { return fh2_barn_finds_; }
  void set_fh2_perks(std::vector<ShellFh2PerkEntry> perks);
  const std::vector<ShellFh2PerkEntry>& fh2_perks() const { return fh2_perks_; }
  void set_tuning(const drive::MotorsportTuning& tuning);
  void apply_tuning(const drive::MotorsportTuning& tuning);
  void set_assists(const DrivingAssistsConfig& assists);
  void set_available_upgrades(std::vector<ShellUpgradeOption> options);
  void set_available_upgrades_for_car(const std::string& car_media, std::vector<ShellUpgradeOption> options);
  const std::vector<ShellUpgradeOption>& available_upgrades() const;
  std::vector<ShellUpgradeOption> available_upgrades_for_category(UpgradeCategory cat) const;
  static const char* upgrade_category_name(UpgradeCategory cat);
  static bool is_conversion_category(UpgradeCategory cat);
  void set_post_race(const PostRaceSummary& summary);
  const PostRaceSummary& post_race() const { return post_race_; }
  void set_context(const ShellContext& ctx);
  const ShellContext& context() const { return context_; }
  bool is_fm4() const;
  uint32_t theme_accent_color() const { return accent_color(); }
  uint32_t theme_secondary_color() const { return secondary_color(); }
  std::string format_fm4_status_line() const;

  void open(ShellScreen screen);
  void open_starter_car_picker();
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
  size_t perk_cursor() const { return perk_cursor_; }
  size_t starter_cursor() const { return starter_cursor_; }
  void set_main_cursor(size_t idx);
  void set_event_cursor(size_t idx);
  void set_garage_cursor(size_t idx);
  void set_upgrade_cursor(size_t idx);
  void set_tuning_cursor(size_t idx);
  void set_prerace_cursor(size_t idx);
  void set_perk_cursor(size_t idx);
  void set_starter_cursor(size_t idx);
  int fh2_pause_tab() const { return fh2_pause_tab_; }
  void set_fh2_pause_tab(int tab);
  int garage_tab() const { return garage_tab_; }
  std::vector<size_t> visible_garage_indices() const;
  std::string garage_make_filter() const;
  void cycle_garage_make_filter(int delta = 1);

  uint64_t credits() const { return credits_; }
  uint32_t driver_level() const { return driver_level_; }
  uint64_t driver_xp() const { return driver_xp_; }
  const drive::MotorsportTuning& tuning() const { return tuning_; }
  const DrivingAssistsConfig& assists() const { return assists_; }
  int active_car_pi() const;
  std::string active_car_media() const;
  int upgrade_tier(size_t cat) const;
  int upgrade_tier(UpgradeCategory cat) const { return upgrade_tier(static_cast<size_t>(cat)); }
  bool buy_or_install_upgrade(size_t cat);
  bool buy_or_install_upgrade(UpgradeCategory cat) { return buy_or_install_upgrade(static_cast<size_t>(cat)); }
  bool install_conversion_swap(UpgradeCategory swap_cat, int option_level);
  CarFittedUpgrades fitted_upgrades() const;
  CarFittedUpgrades fitted_upgrades_for_car(size_t car_idx) const;

  bool dirty_physics_rebuild() const { return dirty_physics_rebuild_; }
  void clear_dirty_physics_rebuild() { dirty_physics_rebuild_ = false; }
  bool consume_dirty_physics_rebuild();
  void mark_dirty_physics_rebuild() { dirty_physics_rebuild_ = true; }

  int upgrade_tab() const { return upgrade_tab_; }
  void set_upgrade_tab(int tab);
  int prerace_tab() const { return prerace_tab_; }
  void set_prerace_tab(int tab);
  bool garage_buy_mode() const { return garage_tab_ == 0; }
  void set_garage_buy_mode(bool buy_mode);
  int assist_cr_bonus_pct() const;
  int difficulty_credit_bonus_pct() const;
  std::vector<AssistSettingRow> difficulty_assist_rows() const;
  bool step_assist_setting(std::string_view key, int delta = 1);
  std::string active_livery() const;
  std::string status_banner() const { return status_banner_; }
  const ShellEventEntry* selected_event() const;
  const ShellCarEntry* active_car() const;

  // Interactive Paint & Vinyl Livery Editor (UI-17, FM3-30).
  const cars::livery::LiveryDocument& livery_document() const { return livery_doc_; }
  void set_livery_document(const cars::livery::LiveryDocument& doc);
  int livery_tab() const { return livery_tab_; }
  void set_livery_tab(int tab);
  size_t livery_layer_count() const { return livery_doc_.layers.size(); }
  size_t livery_layer_cursor() const { return livery_layer_cursor_; }
  size_t livery_paint_row() const { return livery_paint_row_; }
  size_t livery_vinyl_row() const { return livery_vinyl_row_; }
  size_t livery_preset_idx() const { return livery_preset_idx_; }
  size_t livery_finish_style() const { return livery_finish_idx_; }
  size_t livery_paint_swatch() const { return livery_swatch_idx_; }
  size_t livery_shape_index() const { return livery_shape_idx_; }
  size_t livery_ink_index() const { return livery_ink_idx_; }
  std::string export_livery_text() const;
  bool import_livery_text(std::string_view text);
  void set_disc_vinyl_shapes(std::vector<std::string> shape_names);
  const std::vector<std::string>& disc_vinyl_shapes() const { return disc_vinyl_shapes_; }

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
  bool has_fh2_career_events() const;
  const std::vector<Fh2StarterOption>& effective_starter_options() const;
  int first_claimable_barn_find_slot() const;
  uint32_t accent_color() const;
  uint32_t secondary_color() const;
  uint32_t card_bg_top() const;
  uint32_t card_bg_bottom() const;
  uint32_t card_border_color() const;
  void rebuild_garage_makes();
  void clamp_cursors();
  void recompute_car_performance(size_t car_idx);
  void apply_upgrades_to_tuning(size_t car_idx);
  uint64_t next_upgrade_cost(size_t cat, int current_tier) const;
  int next_upgrade_pi_delta(size_t cat, int current_tier) const;
  int max_upgrade_level(size_t cat) const;
  const ShellUpgradeOption* find_catalog_option(size_t cat, int level) const;
  const std::vector<ShellUpgradeOption>* active_car_upgrade_catalog() const;
  BenchmarkReadout compute_live_benchmarks(const ShellCarEntry* car) const;

  void init_default_livery();
  void apply_livery_finish(size_t finish_idx);
  void apply_livery_swatch(size_t swatch_idx);
  void load_livery_preset(size_t preset_idx);
  bool stamp_new_vinyl_layer();
  bool mirror_active_vinyl_layer();
  bool delete_active_vinyl_layer();
  bool reorder_active_vinyl_layer(int delta);

  void render_header_and_footer(ui::List& out_ui, float vw, float vh, std::string_view track_label,
                                std::string_view active_car_label) const;
  void render_main_menu(ui::List& out_ui, float vw, float vh, std::string_view active_car_label) const;
  void render_event_picker(ui::List& out_ui, float vw, float vh) const;
  void render_garage(ui::List& out_ui, float vw, float vh) const;
  void render_upgrade_tuning(ui::List& out_ui, float vw, float vh) const;
  void render_pre_race(ui::List& out_ui, float vw, float vh, std::string_view track_label) const;
  void render_post_race(ui::List& out_ui, float vw, float vh) const;
  void render_livery_editor(ui::List& out_ui, float vw, float vh) const;
  void render_perks(ui::List& out_ui, float vw, float vh) const;
  void render_starter_car(ui::List& out_ui, float vw, float vh) const;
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
  std::vector<CarFittedUpgrades> car_upgrades_;
  std::vector<ShellUpgradeOption> default_available_upgrades_;
  std::unordered_map<std::string, std::vector<ShellUpgradeOption>> car_available_upgrades_;
  size_t active_car_idx_ = 0;
  bool dirty_physics_rebuild_ = false;

  std::vector<ShellEventEntry> events_;
  size_t selected_event_idx_ = 0;
  std::vector<Fh2CareerEventRow> fh2_career_events_;
  std::vector<Fh2StarterOption> fh2_starter_options_;
  std::vector<Fh2BarnFindRow> fh2_barn_finds_;
  std::vector<ShellFh2PerkEntry> fh2_perks_;
  int fh2_pause_tab_ = 0;  // 0=HOME, 1=MAP, 2=CARS, 3=SOCIAL, 4=PROGRESS, 5=OPTIONS

  drive::MotorsportTuning tuning_{};
  DrivingAssistsConfig assists_{};
  PostRaceSummary post_race_{};
  bool post_race_claimed_ = false;

  size_t main_cursor_ = 0;
  size_t event_cursor_ = 0;
  int garage_tab_ = 0;  // 0 = Buy Cars / Autoshow (all), 1 = My Cars / Garage (owned)
  size_t garage_cursor_ = 0;
  std::vector<std::string> garage_makes_{"ALL"};
  size_t garage_make_idx_ = 0;
  int upgrade_tab_ = 0;  // 0 = Upgrades, 1 = Tuning
  size_t upgrade_cursor_ = 0;
  size_t tuning_cursor_ = 0;
  int prerace_tab_ = 0;        // 0 = Assists (ABS/TCS/STM/Line), 1 = Difficulty (Steer/Shift/Damage/Rewind/AI)
  size_t prerace_cursor_ = 4;  // default focus on START RACE button
  size_t perk_cursor_ = 12;    // center (2,2) root perk tile in 5x5 FH2 grid
  size_t starter_cursor_ = 0;  // highlighted starter car in ShellScreen::kStarterCar

  size_t livery_idx_ = 0;
  cars::livery::LiveryDocument livery_doc_{};
  int livery_tab_ = 0;           // 0 = PAINT, 1 = VINYLS, 2 = LAYERS
  size_t livery_paint_row_ = 0;  // 0 = Finish, 1 = Swatch, 2 = Quick Preset
  size_t livery_finish_idx_ = 1; // 0 = Manufacturer, 1 = Metallic, 2 = Matte, 3 = Pearl, 4 = Two-Tone
  size_t livery_swatch_idx_ = 0; // 0..9 curated paint color swatches
  size_t livery_preset_idx_ = 0; // 0 = Motorsport, 1 = Horizon, 2 = Gulf, 3 = Clean Stock
  size_t livery_vinyl_row_ = 0;  // 0=Shape, 1=PosX, 2=PosY, 3=Scale, 4=Rot, 5=Color, 6..10=Actions
  size_t livery_shape_idx_ = 0;  // 0..7 stampable vinyl shapes
  size_t livery_ink_idx_ = 0;    // 0..7 vivid vinyl ink swatches
  size_t livery_layer_cursor_ = 0;
  std::string saved_livery_snapshot_;
  std::vector<std::string> disc_vinyl_shapes_;

  std::string status_banner_;
  ShellContext context_{};
  std::array<float, 4> title_logo_uv_{0.0f, 0.0f, 0.0f, 0.0f};
  float title_logo_aspect_ = 2.4f;
  bool has_title_logo_ = false;
};

}  // namespace carview
