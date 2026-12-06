#include "multi_game_shell.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <utility>

namespace carview {
namespace {

struct UpgradeCategorySpec {
  const char* name;
  const char* short_desc;
  uint64_t base_cost;
  std::array<int, 3> pi_deltas;                    // cumulative PI delta at Street, Sport, Race
  std::array<float, 5> max_stat_bonus;             // Speed, Handling, Accel, Launch, Braking at Race tier
};

constexpr std::array<UpgradeCategorySpec, MultiGameShell::kUpgradeCategoryCount> kUpgradeSpecs = {{
    {"ENGINE", "CAMSHAFT, PISTONS & ECU TUNE", 4500, {14, 26, 40}, {0.95f, 0.05f, 0.90f, 0.55f, 0.00f}},
    {"EXHAUST", "HEADERS & TITANIUM SYSTEM", 2200, {6, 12, 18}, {0.45f, 0.00f, 0.45f, 0.25f, 0.00f}},
    {"TURBO / SC", "TWIN-SCROLL TURBO & SUPERCHARGER", 6000, {18, 34, 52}, {1.25f, 0.00f, 1.15f, 0.70f, 0.00f}},
    {"BRAKES", "CARBON-CERAMIC ROTORS & PADS", 2800, {5, 10, 16}, {0.00f, 0.30f, 0.00f, 0.00f, 1.35f}},
    {"SUSPENSION", "RACE COILOVERS & SPRINGS", 3200, {8, 16, 24}, {0.00f, 1.10f, 0.15f, 0.35f, 0.45f}},
    {"TYRES", "SEMI-SLICK & RACE COMPOUND", 4000, {12, 25, 40}, {0.10f, 1.30f, 0.55f, 0.95f, 0.95f}},
    {"WEIGHT", "CHASSIS STRIP & CARBON TUB", 3500, {10, 21, 34}, {0.30f, 0.85f, 0.85f, 0.65f, 0.65f}},
    {"AERO", "FRONT SPLITTER & GT REAR WING", 3000, {7, 14, 22}, {-0.15f, 1.15f, 0.10f, 0.20f, 0.55f}},
    {"INTAKE", "HIGH-FLOW CARBON AIRBOX", 1800, {5, 10, 15}, {0.35f, 0.00f, 0.35f, 0.20f, 0.00f}},
    {"ANTI-ROLL BARS", "ADJUSTABLE FRONT & REAR SWAY BARS", 1600, {4, 8, 12}, {0.00f, 0.75f, 0.05f, 0.10f, 0.20f}},
    {"TRANSMISSION", "CLOSE-RATIO RACE GEARBOX", 3400, {6, 12, 18}, {0.35f, 0.00f, 0.60f, 0.50f, 0.00f}},
    {"DIFFERENTIAL", "2-WAY ADJUSTABLE LIMITED-SLIP DIFF", 2400, {4, 9, 14}, {0.00f, 0.45f, 0.35f, 0.65f, 0.15f}},
    {"CLUTCH", "TWIN-PLATE CARBON CLUTCH & FLYWHEEL", 1900, {3, 7, 11}, {0.10f, 0.00f, 0.35f, 0.40f, 0.00f}},
    {"ENGINE SWAP", "CONVERSION: V8 / V10 / V12 RACE MOTOR", 18000, {35, 65, 95}, {1.80f, 0.00f, 1.70f, 1.10f, 0.00f}},
    {"DRIVETRAIN SWAP", "CONVERSION: RWD / AWD DRIVETRAIN", 12000, {14, 28, 42}, {0.15f, 0.65f, 0.75f, 1.45f, 0.20f}},
    {"ASPIRATION SWAP",
     "CONVERSION: TURBO / TWIN-TURBO / SC",
     14000,
     {22, 42, 62},
     {1.35f, 0.00f, 1.25f, 0.80f, 0.00f}},
}};

constexpr std::array<const char*, 4> kEngineSwapTierNames = {"STOCK", "V8 SWAP", "V10 SWAP", "V12 RACE"};
constexpr std::array<const char*, 4> kDrivetrainSwapTierNames = {"STOCK", "RWD SWAP", "AWD SWAP", "RACE AWD"};
constexpr std::array<const char*, 4> kAspirationSwapTierNames = {"STOCK", "SINGLE TURBO", "TWIN TURBO", "SUPERCHARGER"};

constexpr std::array<const char*, 4> kTierNames = {"STOCK", "STREET", "SPORT", "RACE"};
constexpr std::array<const char*, 5> kStatNames = {"SPEED", "HANDLING", "ACCEL", "LAUNCH", "BRAKING"};
constexpr std::array<const char*, 4> kFm3Liveries = {"motorsport", "horizon", "gulf", "none"};
constexpr std::array<const char*, 4> kFh2Liveries = {"horizon", "motorsport", "gulf", "none"};

struct MenuItemSpec {
  const char* title;
  const char* desc;
};

constexpr std::array<MenuItemSpec, 8> kFm3MainMenu = {{
    {"SEASON PLAY", "ADVANCE THROUGH MOTORSPORT WORLD TOUR"},
    {"EVENT LIST", "SELECT CIRCUITS, CLASSES & ENDURANCE"},
    {"BUY CARS", "DEALERSHIP SHOWROOM - BROWSE & PURCHASE"},
    {"MY CARS", "GARAGE TURNTABLE - EQUIP & INSPECT CARS"},
    {"UPGRADE & TUNING", "INSTALL RACE PARTS & LIVE TELEMETRY TUNE"},
    {"PAINT & LIVERY", "CUSTOM PAINT, VINYL SHAPES & LIVERIES"},
    {"FREE PLAY", "QUICK GRID SETUP & LIVE TRACK SESSIONS"},
    {"RESUME DRIVE", "RETURN DIRECTLY TO LIVE TRACK VIEW"},
}};

constexpr std::array<MenuItemSpec, 8> kFm4MainMenu = {{
    {"WORLD TOUR", "10-SEASON MOTORSPORT CHAMPIONSHIP"},
    {"EVENT LIST & RIVALS", "CIRCUITS, RIVALS GHOSTS & BOUNTY LADDERS"},
    {"BUY CARS", "DEALERSHIP SHOWROOM - BROWSE & PURCHASE"},
    {"MY CARS", "GARAGE TURNTABLE - EQUIP & INSPECT CARS"},
    {"UPGRADE & TUNING", "AFFINITY PARTS DISCOUNT & LIVE TELEMETRY"},
    {"PAINT & LIVERY", "CUSTOM PAINT, VINYL SHAPES & LIVERIES"},
    {"AUTOVISTA", "EXPLORE SHOWROOM DETAIL & WALKAROUND VIEW"},
    {"RESUME DRIVE", "RETURN DIRECTLY TO LIVE TRACK VIEW"},
}};

constexpr std::array<MenuItemSpec, 10> kFh2MainMenu = {{
    {"CAREER EVENTS", "CHAMPIONSHIPS, ROAD TRIPS, SHOWCASES & MEETS"},
    {"ROAD TRIP", "DRIVE ACROSS 6 SOUTHERN EUROPE HUBS"},
    {"BUCKET LISTS", "COMPLETE SIGNATURE OPEN-ROAD CHALLENGES"},
    {"PERKS & WHEELSPINS", "5X5 SKILL PERKS GRID & HORIZON WHEELSPINS"},
    {"WORLD MAP", "SOUTHERN EUROPE MAP, EVENTS & FAST TRAVEL"},
    {"AUTOSHOW", "FESTIVAL SHOWROOM - BROWSE & BUY NEW CARS"},
    {"GARAGE", "YOUR HORIZON COLLECTION - SWAP LIVE CAR"},
    {"UPGRADE & TUNING", "PERFORMANCE PARTS & LIVE HANDLING SETUP"},
    {"PAINT & LIVERY", "CUSTOM PAINT, VINYL SHAPES & LIVERIES"},
    {"RESUME DRIVE", "RETURN TO OPEN-WORLD ROAM & RACING"},
}};

constexpr std::array<const char*, 6> kFh2PauseTabNames = {
    "HOME", "MAP", "CARS", "SOCIAL", "PROGRESS", "OPTIONS",
};

constexpr std::array<MenuItemSpec, 6> kFh2PauseTabMap = {{
    {"WORLD MAP", "SOUTHERN EUROPE MAP, EVENTS & FAST TRAVEL"},
    {"ROAD TRIP", "DRIVE ACROSS 6 SOUTHERN EUROPE HUBS"},
    {"CAREER EVENTS", "CHAMPIONSHIPS, ROAD TRIPS & SHOWCASES"},
    {"BUCKET LISTS", "COMPLETE SIGNATURE OPEN-ROAD CHALLENGES"},
    {"SHOWCASES", "SPECIAL HORIZON SHOWCASE RIVAL EVENTS"},
    {"RESUME DRIVE", "RETURN TO OPEN-WORLD ROAM & RACING"},
}};

constexpr std::array<MenuItemSpec, 6> kFh2PauseTabCars = {{
    {"GARAGE", "YOUR HORIZON COLLECTION - SWAP LIVE CAR"},
    {"AUTOSHOW", "FESTIVAL SHOWROOM - BROWSE & BUY NEW CARS"},
    {"UPGRADE & TUNING", "PERFORMANCE PARTS & LIVE HANDLING SETUP"},
    {"PAINT & LIVERY", "CUSTOM PAINT, VINYL SHAPES & LIVERIES"},
    {"SHOWROOM TURNTABLE", "INSPECT YOUR CAR IN 360-DEGREE SHOWROOM VIEW"},
    {"RESUME DRIVE", "RETURN TO OPEN-WORLD ROAM & RACING"},
}};

constexpr std::array<MenuItemSpec, 5> kFh2PauseTabSocial = {{
    {"CAR MEET", "VISIT ROADSIDE SHOWCASE CAR MEET & SHOWDOWNS"},
    {"SHOWCASES", "SPECIAL HORIZON SHOWCASE RIVAL EVENTS"},
    {"PHOTO MODE", "FREE CAMERA & EDITORIAL COLOR GRADING"},
    {"CAREER EVENTS", "CHAMPIONSHIPS, ROAD TRIPS & SHOWCASES"},
    {"RESUME DRIVE", "RETURN TO OPEN-WORLD ROAM & RACING"},
}};

constexpr std::array<MenuItemSpec, 6> kFh2PauseTabProgress = {{
    {"PERKS", "5X5 SKILL PERKS GRID & FESTIVAL MODIFIERS"},
    {"HORIZON WHEELSPIN", "SPIN FOR CREDITS JACKPOTS & PRIZE CARS"},
    {"BUCKET LISTS", "COMPLETE SIGNATURE OPEN-ROAD CHALLENGES"},
    {"CAREER EVENTS", "CHAMPIONSHIPS, ROAD TRIPS & SHOWCASES"},
    {"SHOWCASES", "SPECIAL HORIZON SHOWCASE RIVAL EVENTS"},
    {"RESUME DRIVE", "RETURN TO OPEN-WORLD ROAM & RACING"},
}};

constexpr std::array<MenuItemSpec, 5> kFh2PauseTabOptions = {{
    {"CONTROLS", "GAMEPAD, STEERING WHEEL & KEYBOARD LAYOUT"},
    {"DIFFICULTY & ASSISTS", "CONFIGURE ABS, TCS, STM & BRAKING LINE"},
    {"PHOTO MODE", "FREE CAMERA & EDITORIAL COLOR GRADING"},
    {"TUNING SETUP", "FINE-TUNE TYRES, GEARING, AERO & DIFF"},
    {"RESUME DRIVE", "RETURN TO OPEN-WORLD ROAM & RACING"},
}};

std::pair<const MenuItemSpec*, size_t> fh2_pause_tab_items(int tab) {
  switch (std::clamp(tab, 0, 5)) {
    case 1:
      return {kFh2PauseTabMap.data(), kFh2PauseTabMap.size()};
    case 2:
      return {kFh2PauseTabCars.data(), kFh2PauseTabCars.size()};
    case 3:
      return {kFh2PauseTabSocial.data(), kFh2PauseTabSocial.size()};
    case 4:
      return {kFh2PauseTabProgress.data(), kFh2PauseTabProgress.size()};
    case 5:
      return {kFh2PauseTabOptions.data(), kFh2PauseTabOptions.size()};
    case 0:
    default:
      return {kFh2MainMenu.data(), kFh2MainMenu.size()};
  }
}

struct Fh2PerkSpec {
  const char* title;
  const char* effect_desc;
  int cost_sp;
};

constexpr std::array<Fh2PerkSpec, MultiGameShell::kFh2PerkCount> kFh2Perks = {{
    // Row 0
    {"HEAD-TO-HEAD PRO", "DOUBLE CREDIT & XP PAYOUTS FROM OPEN-WORLD HEAD-TO-HEAD DUELS", 3},
    {"BARN FIND RUMOURS", "REVEAL CLASSIC BARN FIND LOCATIONS SOONER ACROSS EUROPE", 2},
    {"FAST TRAVEL ANYWHERE", "FAST TRAVEL TO ANY ROAD ACROSS SOUTHERN EUROPE INSTANTLY", 2},
    {"AUTOSHOW 10% OFF", "SAVE 10% CREDITS ON EVERY NEW CAR PURCHASE AT THE AUTOSHOW", 2},
    {"FESTIVAL VIP", "UNLOCK VIP FESTIVAL BONUS MULTIPLIERS ON EVERY CHAMPIONSHIP", 3},
    // Row 1
    {"TRAFFIC WEAVER", "EARN BONUS THREADING THE NEEDLE POINTS IN DENSE TRAFFIC", 2},
    {"AIRTIME BONUS", "EARN +30% BONUS SKILL SCORE ON JUMPS & AIRBORNE STUNTS", 1},
    {"SKILL CHAIN 2X", "DOUBLE SKILL SCORE MULTIPLIER CAP ON EVERY CLEAN CHAIN", 1},
    {"NEAR MISS PRO", "EXTEND NEAR-MISS TRIGGER WINDOW & +25% TRAFFIC CHAIN SCORE", 1},
    {"RIVIERA LOCAL", "EARN +15% EXTRA SKILL POINTS ALONG COASTAL RIVIERA ROADS", 2},
    // Row 2 (index 12 center root)
    {"CLEAN RACING", "EARN +25% CLEAN RACING SKILL POINTS IN CHAMPIONSHIPS", 2},
    {"DRIFT KING", "EARN +25% EXTRA SKILL POINTS FROM DRIFT & E-DRIFT COMBOS", 1},
    {"HORIZON ROOKIE", "WELCOME TO HORIZON EUROPE - UNLOCKS ADJACENT FESTIVAL PERKS", 1},
    {"XP BOOST +20%", "GAIN +20% BONUS DRIVER XP FROM ALL RACES & ROAD TRIPS", 1},
    {"CAR MEET PRO", "UNLOCK SHOWDOWN BONUSES & FASTER REWARDS AT CAR MEETS", 2},
    // Row 3
    {"OFF-ROAD ACE", "BOOST CROSS-COUNTRY & VINEYARD OFF-ROAD SKILL CHAINS +25%", 2},
    {"WRECKAGE MASTER", "BOOST WRECKAGE & LANDSCAPING SKILL COMBOS BY +25%", 1},
    {"WHEELSPIN LUCK", "IMPROVE HORIZON WHEELSPIN ODDS FOR SUPERCAR & CR JACKPOTS", 1},
    {"SPEED TRAP BONUS", "EXTRA CREDITS & XP WHEN BEATING SPEED TRAP & ZONE TARGETS", 1},
    {"TURBO SKILL", "SKILL MULTIPLIER BUILDS 20% FASTER DURING HIGH-SPEED RUNS", 2},
    // Row 4
    {"SHOWCASE LEGEND", "EARN +50% BONUS XP & CREDITS ON ALL HORIZON SHOWCASE EVENTS", 3},
    {"UPGRADE 15% OFF", "SAVE 15% CREDITS ON ALL PERFORMANCE PARTS & GARAGE UPGRADES", 2},
    {"SPONSOR BOOST", "INCREASE EVENT PAYOUT CREDITS BY +10% FROM FESTIVAL SPONSORS", 2},
    {"INSTANT REWARDS", "RECEIVE AN IMMEDIATE 25,000 CR & BONUS XP FESTIVAL GRANT", 2},
    {"HORIZON FINALE", "MASTER HORIZON DRIVER STATUS - MAXIMUM FESTIVAL REWARDS", 3},
}};

struct ResolvedFh2Perk {
  int id = 0;
  int row = 0;
  int col = 0;
  int cost_sp = 1;
  std::string title;
  std::string desc;
};

ResolvedFh2Perk resolve_fh2_perk_at(const std::vector<ShellFh2PerkEntry>& perks, size_t idx) {
  const size_t clamped = std::min<size_t>(idx, MultiGameShell::kFh2PerkCount - 1u);
  const int target_r = static_cast<int>(clamped / 5u);
  const int target_c = static_cast<int>(clamped % 5u);
  if (!perks.empty()) {
    for (const auto& p : perks) {
      if (p.row == target_r && p.col == target_c) {
        return ResolvedFh2Perk{p.id, p.row, p.col, std::max(1, p.cost_sp), p.title, p.desc};
      }
    }
    if (clamped < perks.size()) {
      const auto& p = perks[clamped];
      return ResolvedFh2Perk{p.id, target_r, target_c, std::max(1, p.cost_sp), p.title, p.desc};
    }
  }
  const auto& fb = kFh2Perks[clamped];
  return ResolvedFh2Perk{static_cast<int>(clamped), target_r, target_c, fb.cost_sp, fb.title, fb.effect_desc};
}

int fh2_perk_id_at(const std::vector<ShellFh2PerkEntry>& perks, size_t idx) {
  const size_t clamped = std::min<size_t>(idx, MultiGameShell::kFh2PerkCount - 1u);
  const int target_r = static_cast<int>(clamped / 5u);
  const int target_c = static_cast<int>(clamped % 5u);
  if (!perks.empty()) {
    for (const auto& p : perks) {
      if (p.row == target_r && p.col == target_c) return p.id;
    }
    if (clamped < perks.size()) return perks[clamped].id;
  }
  return static_cast<int>(clamped);
}

bool fh2_perk_unlocked_id(uint32_t mask, int perk_id) {
  return perk_id >= 0 && perk_id < static_cast<int>(MultiGameShell::kFh2PerkCount) &&
         ((mask & (1u << static_cast<uint32_t>(perk_id))) != 0u);
}

bool fh2_perk_unlocked(uint32_t mask, size_t idx) {
  return idx < MultiGameShell::kFh2PerkCount && ((mask & (1u << idx)) != 0u);
}

bool fh2_perk_adjacent_to_unlocked_grid(const std::vector<ShellFh2PerkEntry>& perks, uint32_t mask, size_t idx) {
  if (idx >= MultiGameShell::kFh2PerkCount) return false;
  const int self_id = fh2_perk_id_at(perks, idx);
  if (fh2_perk_unlocked_id(mask, self_id)) return false;
  const size_t r = idx / 5u;
  const size_t c = idx % 5u;
  if (r > 0 && fh2_perk_unlocked_id(mask, fh2_perk_id_at(perks, (r - 1u) * 5u + c))) return true;
  if (r + 1u < 5u && fh2_perk_unlocked_id(mask, fh2_perk_id_at(perks, (r + 1u) * 5u + c))) return true;
  if (c > 0 && fh2_perk_unlocked_id(mask, fh2_perk_id_at(perks, r * 5u + (c - 1u)))) return true;
  if (c + 1u < 5u && fh2_perk_unlocked_id(mask, fh2_perk_id_at(perks, r * 5u + (c + 1u)))) return true;
  return false;
}

size_t fh2_perk_unlocked_count(uint32_t mask) {
  size_t count = 0;
  for (size_t i = 0; i < MultiGameShell::kFh2PerkCount; ++i) {
    if (fh2_perk_unlocked(mask, i)) ++count;
  }
  return count;
}

struct PerksLayout {
  float gx0 = 20.0f;
  float gy0 = 68.0f;
  float gw = 856.0f;
  float gy1 = 672.0f;

  float grid_x0 = 38.0f;
  float grid_y0 = 134.0f;
  float tile_gap = 10.0f;
  float tile_w = 156.0f;
  float tile_h = 96.0f;

  float cx0 = 892.0f;
  float cy0 = 68.0f;
  float cw = 368.0f;
  float cy1 = 672.0f;

  float unlock_btn_y0 = 344.0f;
  float unlock_btn_h = 48.0f;
  float spin_btn_y0 = 604.0f;
  float spin_btn_h = 52.0f;
};

PerksLayout compute_perks_layout(float vw, float vh) {
  PerksLayout L{};
  L.cy0 = 68.0f;
  L.cy1 = vh - 48.0f;
  L.cw = std::min(368.0f, vw * 0.30f);
  L.cx0 = vw - 20.0f - L.cw;

  L.gx0 = 20.0f;
  L.gy0 = 68.0f;
  L.gy1 = vh - 48.0f;
  L.gw = std::max(320.0f, L.cx0 - L.gx0 - 16.0f);

  L.grid_x0 = L.gx0 + 18.0f;
  L.grid_y0 = L.gy0 + 66.0f;
  L.tile_gap = 10.0f;
  const float grid_w = L.gw - 36.0f;
  const float grid_h = (L.gy1 - 18.0f) - L.grid_y0;
  L.tile_w = std::max(44.0f, (grid_w - 4.0f * L.tile_gap) / 5.0f);
  L.tile_h = std::max(44.0f, (grid_h - 4.0f * L.tile_gap) / 5.0f);

  L.unlock_btn_h = 48.0f;
  L.unlock_btn_y0 = L.cy0 + 276.0f;
  L.spin_btn_h = 52.0f;
  L.spin_btn_y0 = L.cy1 - 16.0f - L.spin_btn_h;
  return L;
}

struct StarterCarLayout {
  float mw = 1120.0f;
  float mh = 568.0f;
  float mx0 = 80.0f;
  float my0 = 86.0f;
  float cards_x0 = 108.0f;
  float cards_y0 = 198.0f;
  float card_gap = 22.0f;
  float card_w = 340.0f;
  float card_h = 376.0f;
  float prompt_y0 = 592.0f;
  float prompt_h = 42.0f;
  size_t visible_cards = 3;
};

StarterCarLayout compute_starter_car_layout(float vw, float vh, size_t total_opts) {
  StarterCarLayout L{};
  L.visible_cards = std::clamp<size_t>(total_opts, 1u, 3u);
  L.mw = std::min(1120.0f, std::max(360.0f, vw - 64.0f));
  L.mh = std::min(568.0f, std::max(380.0f, vh - 116.0f));
  L.mx0 = 0.5f * (vw - L.mw);
  const float avail_top = 54.0f;
  const float avail_bot = vh - 34.0f;
  L.my0 = avail_top + 0.5f * std::max(0.0f, (avail_bot - avail_top) - L.mh);

  const float pad_x = 28.0f;
  L.card_gap = 22.0f;
  const float inner_w = std::max(180.0f, L.mw - 2.0f * pad_x);
  L.card_w = (inner_w - static_cast<float>(L.visible_cards - 1u) * L.card_gap) / static_cast<float>(L.visible_cards);
  if (L.visible_cards == 1u) {
    L.card_w = std::min(L.card_w, 420.0f);
  } else if (L.visible_cards == 2u) {
    L.card_w = std::min(L.card_w, 400.0f);
  }
  const float total_cards_w =
      static_cast<float>(L.visible_cards) * L.card_w + static_cast<float>(L.visible_cards - 1u) * L.card_gap;
  L.cards_x0 = L.mx0 + 0.5f * (L.mw - total_cards_w);
  L.cards_y0 = L.my0 + 112.0f;
  L.prompt_h = 40.0f;
  L.prompt_y0 = L.my0 + L.mh - 16.0f - L.prompt_h;
  L.card_h = std::max(220.0f, (L.prompt_y0 - 16.0f) - L.cards_y0);
  return L;
}

struct BarnFindCounts {
  size_t found = 0;
  size_t ready = 0;
  size_t total = 10;
};

BarnFindCounts compute_barn_find_counts(const std::vector<Fh2BarnFindRow>& barns) {
  BarnFindCounts c{};
  c.total = barns.empty() ? 10u : barns.size();
  for (const auto& b : barns) {
    if (b.discovered || b.restored || b.claimed) ++c.found;
    if (b.restored && !b.claimed) ++c.ready;
  }
  return c;
}

const std::vector<Fh2StarterOption>& default_fh2_starter_options() {
  static const std::vector<Fh2StarterOption> kDefaults = {
      {"BMW_Z4sDrive35is_11", "2011 BMW Z4 sDrive35is", "BMW", 2011, 610, "B",
       "BALANCED TWIN-TURBO ROADSTER BUILT FOR RIVIERA COASTAL ROADS"},
      {"CHE_CamaroSS_10", "2010 Chevrolet Camaro SS Coupe", "Chevrolet", 2010, 622, "B",
       "V8 MUSCLE COUPE WITH STRONG STRAIGHT-LINE PUNCH ACROSS SOUTHERN EUROPE"},
      {"TOY_SupraRZ_98", "1998 Toyota Supra RZ", "Toyota", 1998, 598, "C",
       "ICONIC TWIN-TURBO GRAND TOURER READY FOR HORIZON FESTIVAL UPGRADES"},
  };
  return kDefaults;
}

struct PaintFinishSpec {
  const char* name;
  cars::livery::VinylFinish finish;
  float roughness;
  float metallic;
};

constexpr std::array<PaintFinishSpec, MultiGameShell::kPaintFinishCount> kPaintFinishes = {{
    {"MANUFACTURER", cars::livery::VinylFinish::kGloss, 0.16f, 0.30f},
    {"METALLIC", cars::livery::VinylFinish::kMetallic, 0.24f, 0.85f},
    {"MATTE", cars::livery::VinylFinish::kMatte, 0.80f, 0.08f},
    {"PEARL", cars::livery::VinylFinish::kChrome, 0.12f, 0.72f},
    {"TWO-TONE", cars::livery::VinylFinish::kMetallic, 0.20f, 0.90f},
}};

struct PaintSwatchSpec {
  const char* full_name;
  const char* short_name;
  std::array<float, 3> rgb;
};

constexpr std::array<PaintSwatchSpec, MultiGameShell::kPaintSwatchCount> kPaintSwatches = {{
    {"ROSSO CORSA", "ROSSO", {0.82f, 0.11f, 0.12f}},
    {"RACING BLUE", "BLUE", {0.08f, 0.30f, 0.78f}},
    {"PAPAYA ORANGE", "PAPAYA", {0.96f, 0.44f, 0.06f}},
    {"PEARL WHITE", "PEARL", {0.94f, 0.95f, 0.97f}},
    {"RACING YELLOW", "YELLOW", {0.95f, 0.78f, 0.08f}},
    {"BRITISH RACING GREEN", "GREEN", {0.06f, 0.32f, 0.18f}},
    {"CARBON MATTE", "CARBON", {0.13f, 0.14f, 0.16f}},
    {"GULF POWDER BLUE", "GULF", {0.42f, 0.75f, 0.92f}},
    {"LIQUID SILVER", "SILVER", {0.74f, 0.78f, 0.83f}},
    {"MIDNIGHT VIOLET", "VIOLET", {0.28f, 0.12f, 0.46f}},
}};

struct LiveryPresetSpec {
  const char* label;
  const char* key;
  std::array<uint32_t, 3> dots;
};

constexpr std::array<LiveryPresetSpec, MultiGameShell::kLiveryPresetCount> kLiveryPresets = {{
    {"MOTORSPORT", "motorsport", {ui::rgba(194, 23, 28, 255), ui::rgba(247, 247, 250, 255), ui::rgba(235, 189, 46, 255)}},
    {"HORIZON", "horizon", {ui::rgba(23, 28, 48, 255), ui::rgba(240, 36, 122, 255), ui::rgba(15, 214, 235, 255)}},
    {"GULF", "gulf", {ui::rgba(107, 191, 235, 255), ui::rgba(245, 107, 15, 255), ui::rgba(15, 31, 66, 255)}},
    {"CLEAN STOCK", "clean", {ui::rgba(209, 28, 31, 255), ui::rgba(189, 199, 212, 255), ui::rgba(33, 36, 41, 255)}},
}};

struct VinylShapeSpec {
  const char* full_name;
  const char* short_name;
  cars::livery::VinylShapeKind shape;
  float default_scale_x;
  float default_scale_y;
};

constexpr std::array<VinylShapeSpec, MultiGameShell::kVinylShapeCount> kVinylShapes = {{
    {"RACING STRIPE", "STRIPE", cars::livery::VinylShapeKind::kStripe, 0.22f, 0.68f},
    {"CHEVRON", "CHEVRON", cars::livery::VinylShapeKind::kChevron, 0.32f, 0.28f},
    {"NUMBER PLATE", "NO. PLATE", cars::livery::VinylShapeKind::kNumberPlate, 0.28f, 0.26f},
    {"STAR", "STAR", cars::livery::VinylShapeKind::kStar, 0.28f, 0.28f},
    {"FLAME SWOOSH", "FLAME", cars::livery::VinylShapeKind::kFlame, 0.36f, 0.24f},
    {"CIRCLE RING", "RING", cars::livery::VinylShapeKind::kRing, 0.30f, 0.30f},
    {"MOTORSPORT BAND", "BAND", cars::livery::VinylShapeKind::kRect, 0.64f, 0.16f},
    {"CHECKERED FLAG", "CHECKER", cars::livery::VinylShapeKind::kChecker, 0.34f, 0.28f},
}};

struct VinylInkSpec {
  const char* name;
  std::array<float, 4> rgba;
};

constexpr std::array<VinylInkSpec, MultiGameShell::kVinylInkCount> kVinylInks = {{
    {"GLOSS WHITE", {0.98f, 0.98f, 0.99f, 1.0f}},
    {"CARBON BLACK", {0.08f, 0.09f, 0.11f, 1.0f}},
    {"CRIMSON RED", {0.92f, 0.12f, 0.16f, 1.0f}},
    {"METALLIC GOLD", {0.95f, 0.76f, 0.14f, 1.0f}},
    {"ELECTRIC CYAN", {0.06f, 0.84f, 0.96f, 1.0f}},
    {"HORIZON MAGENTA", {0.94f, 0.14f, 0.54f, 1.0f}},
    {"ACID LIME", {0.54f, 0.92f, 0.14f, 1.0f}},
    {"PAPAYA ORANGE", {0.98f, 0.44f, 0.06f, 1.0f}},
}};

constexpr size_t kLiveryVinylRowCount = 11;  // 0=Shape, 1=PosX, 2=PosY, 3=Scale, 4=Rot, 5=Color, 6..10=Actions

const char* vinyl_shape_label(cars::livery::VinylShapeKind kind) {
  switch (kind) {
    case cars::livery::VinylShapeKind::kRect:
      return "MOTORSPORT BAND";
    case cars::livery::VinylShapeKind::kStripe:
      return "RACING STRIPE";
    case cars::livery::VinylShapeKind::kCircle:
      return "CIRCLE";
    case cars::livery::VinylShapeKind::kRing:
      return "CIRCLE RING";
    case cars::livery::VinylShapeKind::kTriangle:
      return "TRIANGLE";
    case cars::livery::VinylShapeKind::kChevron:
      return "CHEVRON";
    case cars::livery::VinylShapeKind::kStar:
      return "STAR";
    case cars::livery::VinylShapeKind::kChecker:
      return "CHECKERED FLAG";
    case cars::livery::VinylShapeKind::kFlame:
      return "FLAME SWOOSH";
    case cars::livery::VinylShapeKind::kSunburst:
      return "SUNBURST";
    case cars::livery::VinylShapeKind::kGradient:
      return "GRADIENT";
    case cars::livery::VinylShapeKind::kNumberPlate:
      return "NUMBER PLATE";
    case cars::livery::VinylShapeKind::kCustomStamp:
      return "CUSTOM STAMP";
  }
  return "VINYL SHAPE";
}

const char* vinyl_side_label(cars::livery::VinylSide side) {
  switch (side) {
    case cars::livery::VinylSide::kTop:
      return "TOP";
    case cars::livery::VinylSide::kLeft:
      return "LEFT";
    case cars::livery::VinylSide::kRight:
      return "RIGHT";
    case cars::livery::VinylSide::kFront:
      return "FRONT";
    case cars::livery::VinylSide::kRear:
      return "REAR";
    case cars::livery::VinylSide::kWing:
      return "WING";
  }
  return "TOP";
}

uint32_t rgb_to_u32(const std::array<float, 3>& rgb, uint8_t alpha = 255u) {
  const auto to_u8 = [](float v) -> uint8_t {
    return static_cast<uint8_t>(std::clamp(v, 0.0f, 1.0f) * 255.0f + 0.5f);
  };
  return ui::rgba(to_u8(rgb[0]), to_u8(rgb[1]), to_u8(rgb[2]), alpha);
}

uint32_t rgba_to_u32(const std::array<float, 4>& c) {
  const auto to_u8 = [](float v) -> uint8_t {
    return static_cast<uint8_t>(std::clamp(v, 0.0f, 1.0f) * 255.0f + 0.5f);
  };
  return ui::rgba(to_u8(c[0]), to_u8(c[1]), to_u8(c[2]), to_u8(c[3]));
}

float wrap_deg_0_355(float deg) {
  float r = std::fmod(deg, 360.0f);
  if (r < 0.0f) r += 360.0f;
  const float snapped = std::round(r / 5.0f) * 5.0f;
  if (snapped >= 360.0f || snapped < 0.0f) return 0.0f;
  return snapped;
}

struct LiveryEditorLayout {
  float rx0 = 20.0f;
  float ry0 = 68.0f;
  float rw = 360.0f;
  float ry1 = 672.0f;
  float inner_x0 = 34.0f;
  float inner_w = 332.0f;

  float tab_y0 = 80.0f;
  float tab_h = 28.0f;
  float tab_gap = 6.0f;
  float tab_w = 106.0f;

  float finish_y0 = 144.0f;
  float finish_h = 30.0f;
  float finish_gap = 6.0f;

  float swatch_y0 = 248.0f;
  float swatch_cell_h = 72.0f;
  float swatch_gap = 8.0f;

  float preset_y0 = 438.0f;
  float preset_h = 46.0f;
  float preset_gap = 8.0f;

  float shape_y0 = 142.0f;
  float shape_h = 40.0f;
  float shape_gap = 6.0f;

  float slider_y0 = 242.0f;
  float slider_step = 50.0f;
  float slider_h = 46.0f;
  float slider_track_x0 = 44.0f;
  float slider_track_x1 = 356.0f;

  float ink_y0 = 468.0f;
  float ink_h = 34.0f;
  float ink_gap = 6.0f;

  float vbtn_stamp_y0 = 518.0f;
  float vbtn_stamp_h = 38.0f;
  float vbtn_row2_y0 = 562.0f;
  float vbtn_row2_h = 36.0f;
  float vbtn_row3_y0 = 604.0f;
  float vbtn_row3_h = 36.0f;
  float vbtn_gap = 8.0f;

  float layer_list_y0 = 160.0f;
  float layer_row_step = 53.0f;
  float layer_row_h = 47.0f;
  size_t layer_max_vis = 8;
  float layer_bar_y0 = 598.0f;
  float layer_bar_h = 42.0f;
  float layer_bar_gap = 6.0f;

  float cw = 300.0f;
  float cx0 = 960.0f;
  float cy0 = 68.0f;
  float ch = 476.0f;
  bool show_right_card = true;
  float rcta_apply_y0 = 438.0f;
  float rcta_apply_h = 40.0f;
  float rcta_sub_y0 = 486.0f;
  float rcta_sub_h = 38.0f;
};

LiveryEditorLayout compute_livery_layout(float vw, float vh) {
  LiveryEditorLayout L{};
  L.rx0 = 20.0f;
  L.ry0 = 68.0f;
  L.rw = std::min(360.0f, vw * 0.30f);
  L.ry1 = vh - 48.0f;
  L.inner_x0 = L.rx0 + 14.0f;
  L.inner_w = L.rw - 28.0f;
  L.tab_y0 = L.ry0 + 12.0f;
  L.tab_h = 28.0f;
  L.tab_gap = 6.0f;
  L.tab_w = (L.inner_w - 2.0f * L.tab_gap) / 3.0f;
  L.slider_track_x0 = L.inner_x0 + 10.0f;
  L.slider_track_x1 = L.inner_x0 + L.inner_w - 10.0f;

  L.cw = std::min(300.0f, vw * 0.25f);
  L.cx0 = vw - 20.0f - L.cw;
  L.cy0 = 68.0f;
  L.ch = 476.0f;
  L.show_right_card = (L.cx0 > L.rx0 + L.rw + 80.0f);
  L.rcta_apply_y0 = L.cy0 + L.ch - 106.0f;
  L.rcta_apply_h = 40.0f;
  L.rcta_sub_y0 = L.cy0 + L.ch - 58.0f;
  L.rcta_sub_h = 38.0f;
  return L;
}

std::string lower_ascii(std::string_view s) {
  std::string out;
  out.reserve(s.size());
  for (char c : s) {
    out.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
  }
  return out;
}

std::string upper_ascii(std::string_view s) {
  std::string out;
  out.reserve(s.size());
  for (char c : s) {
    out.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(c))));
  }
  return out;
}

// Sanitizes text to characters cleanly rendered by both VFont and built-in stroke font (no '|').
std::string sanitize_ui_text(std::string_view s) {
  std::string out;
  out.reserve(s.size() + 4);
  for (char ch : s) {
    const unsigned char uc = static_cast<unsigned char>(ch);
    if (ch == '|') {
      out.push_back('-');
    } else if (ch == '\t' || ch == '\r' || ch == '\n') {
      out.push_back(' ');
    } else if (uc >= 32u && uc <= 126u) {
      if (ch == '~' || ch == '^' || ch == '`') {
        out.push_back('-');
      } else if (ch == '{' || ch == '}') {
        out.push_back(' ');  // avoid accidental ui::List style-tag parsing
      } else {
        out.push_back(ch);
      }
    }
  }
  return out;
}

std::string fit_text(std::string_view raw, const ui::TextStyle& style, float max_w) {
  std::string s = sanitize_ui_text(raw);
  if (max_w <= 4.0f || s.empty()) return {};
  if (ui::List::measure(s, style) <= max_w) return s;

  constexpr std::string_view kEllipsis = "...";
  const float ell_w = ui::List::measure(kEllipsis, style);
  if (ell_w >= max_w) return {};

  size_t lo = 0;
  size_t hi = s.size();
  while (lo < hi) {
    const size_t mid = lo + (hi - lo + 1) / 2;
    const std::string cand = s.substr(0, mid) + "...";
    if (ui::List::measure(cand, style) <= max_w) {
      lo = mid;
    } else {
      hi = mid - 1;
    }
  }
  while (lo > 0 && s[lo - 1] == ' ') --lo;
  return s.substr(0, lo) + "...";
}

// Draws sanitized text constrained to `max_w`, smoothly shrinking font size down
// to `min_size` for wider proportional .dt VFonts before eliding with "...".
// Preserves vertical centering relative to the original style.size.
float draw_fitted_text(ui::List& out_ui, float x, float y, std::string_view raw, const ui::TextStyle& base_style,
                       float max_w, float min_size = 0.0f) {
  std::string clean = sanitize_ui_text(raw);
  if (max_w <= 4.0f || clean.empty()) return 0.0f;

  ui::TextStyle st = base_style;
  const float floor_sz = (min_size > 0.0f) ? std::min(min_size, st.size) : std::max(7.0f, st.size * 0.72f);
  if (ui::List::measure(clean, st) > max_w) {
    while (st.size > floor_sz + 0.05f && ui::List::measure(clean, st) > max_w) {
      st.size = std::max(floor_sz, st.size - 0.5f);
    }
  }
  const float dy = 0.5f * (base_style.size - st.size);
  const std::string fitted = fit_text(clean, st, max_w);
  if (fitted.empty()) return 0.0f;
  return out_ui.text(x, y + dy, fitted, st);
}

void draw_wrapped_text(ui::List& out_ui, float x, float y, std::string_view raw, const ui::TextStyle& style,
                       float max_w, float line_step, int max_lines, float min_size = 7.0f) {
  const std::string clean = sanitize_ui_text(raw);
  if (clean.empty() || max_w <= 8.0f || max_lines <= 0) return;

  std::vector<std::string> words;
  size_t pos = 0;
  while (pos < clean.size()) {
    while (pos < clean.size() && clean[pos] == ' ') ++pos;
    if (pos >= clean.size()) break;
    size_t end = pos;
    while (end < clean.size() && clean[end] != ' ') ++end;
    words.push_back(clean.substr(pos, end - pos));
    pos = end;
  }

  std::vector<std::string> lines;
  std::string cur;
  for (size_t i = 0; i < words.size(); ++i) {
    const std::string cand = cur.empty() ? words[i] : (cur + " " + words[i]);
    if (static_cast<int>(lines.size()) + 1 == max_lines) {
      cur = cand;
    } else if (cur.empty() || ui::List::measure(cand, style) <= max_w) {
      cur = cand;
    } else {
      lines.push_back(cur);
      cur = words[i];
    }
  }
  if (!cur.empty()) lines.push_back(cur);

  for (size_t i = 0; i < lines.size(); ++i) {
    draw_fitted_text(out_ui, x, y + static_cast<float>(i) * line_step, lines[i], style, max_w, min_size);
  }
}

uint32_t fh2_wristband_color(std::string_view name) {
  const std::string low = lower_ascii(name);
  if (low.find("green") != std::string::npos) return ui::rgba(72, 214, 114, 255);
  if (low.find("blue") != std::string::npos) return ui::rgba(38, 196, 244, 255);
  if (low.find("pink") != std::string::npos || low.find("magenta") != std::string::npos)
    return ui::rgba(236, 56, 138, 255);
  if (low.find("purple") != std::string::npos) return ui::rgba(164, 86, 240, 255);
  if (low.find("orange") != std::string::npos) return ui::rgba(246, 146, 30, 255);
  if (low.find("gold") != std::string::npos) return ui::rgba(250, 204, 58, 255);
  return ui::rgba(248, 208, 48, 255);  // Yellow Wristband default
}

uint32_t fh2_career_category_color(std::string_view mode, std::string_view category) {
  const std::string m = lower_ascii(mode);
  const std::string c = lower_ascii(category);
  if (m == "championship" || c.find("champ") != std::string::npos) return ui::rgba(246, 152, 24, 245);
  if (m == "roadtrip" || c.find("road") != std::string::npos) return ui::rgba(28, 188, 236, 245);
  if (m == "bucketlist" || c.find("bucket") != std::string::npos) return ui::rgba(232, 48, 128, 245);
  if (m == "showcase" || c.find("showcase") != std::string::npos) return ui::rgba(236, 76, 52, 245);
  if (m == "carmeet" || c.find("meet") != std::string::npos) return ui::rgba(44, 196, 122, 245);
  return ui::rgba(246, 152, 24, 245);
}

std::string fh2_career_category_label(const Fh2CareerEventRow& row) {
  if (!row.category.empty()) return upper_ascii(row.category);
  const std::string m = lower_ascii(row.mode);
  if (m == "championship") return "CHAMPIONSHIP";
  if (m == "roadtrip") return "ROAD TRIP";
  if (m == "bucketlist") return "BUCKET LIST";
  if (m == "showcase") return "SHOWCASE";
  if (m == "carmeet") return "CAR MEET";
  return "HORIZON EVENT";
}

bool uv_rect_valid(const std::array<float, 4>& uv) {
  for (float v : uv) {
    if (!std::isfinite(v)) return false;
  }
  return (uv[2] > uv[0]) && (uv[3] > uv[1]);
}

void draw_make_logo_icon(ui::List& out_ui, float x0, float y0, float w, float h, std::array<float, 4> uv,
                         uint32_t bg = ui::rgba(20, 26, 38, 215)) {
  out_ui.rect(x0, y0, x0 + w, y0 + h, bg, 3.0f);
  out_ui.frame(x0, y0, x0 + w, y0 + h, ui::rgba(255, 255, 255, 42), 1.0f, 3.0f);
  out_ui.image(x0 + 2.0f, y0 + 1.0f, x0 + w - 2.0f, y0 + h - 1.0f, uv, ui::rgba(255, 255, 255, 255), 2.0f);
}

void draw_car_thumbnail_banner(ui::List& out_ui, float x0, float y0, float w, float h, std::array<float, 4> thumb_uv,
                               const std::array<float, 4>* make_logo_uv = nullptr) {
  out_ui.shadow(x0, y0, x0 + w, y0 + h, ui::rgba(0, 0, 0, 120), 5.0f, 5.0f);
  out_ui.rect(x0, y0, x0 + w, y0 + h, ui::rgba(10, 14, 22, 235), 5.0f);
  out_ui.image(x0 + 1.0f, y0 + 1.0f, x0 + w - 1.0f, y0 + h - 1.0f, thumb_uv, ui::rgba(255, 255, 255, 255), 4.0f);
  out_ui.frame(x0, y0, x0 + w, y0 + h, ui::rgba(255, 255, 255, 58), 1.0f, 5.0f);
  if (make_logo_uv != nullptr) {
    draw_make_logo_icon(out_ui, x0 + 6.0f, y0 + 6.0f, 32.0f, 24.0f, *make_logo_uv, ui::rgba(10, 14, 22, 210));
  }
}

float garage_detail_card_height(bool has_thumb, bool is_fm4) {
  if (!has_thumb) return 414.0f;
  return is_fm4 ? 556.0f : 494.0f;
}

std::string format_number_commas(uint64_t v) {
  std::string digits = std::to_string(v);
  std::string out;
  out.reserve(digits.size() + digits.size() / 3);
  const size_t n = digits.size();
  for (size_t i = 0; i < n; ++i) {
    if (i > 0 && ((n - i) % 3) == 0) out.push_back(',');
    out.push_back(digits[i]);
  }
  return out;
}

std::string format_credits(uint64_t cr) {
  return format_number_commas(cr) + " CR";
}

std::string format_lap_time(double sec) {
  if (!std::isfinite(sec) || sec <= 0.0) return "--:--.--";
  const int total_cs = static_cast<int>(std::llround(sec * 100.0));
  const int mins = total_cs / 6000;
  const int secs = (total_cs / 100) % 60;
  const int cs = total_cs % 100;
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%d:%02d.%02d", mins, secs, cs);
  return buf;
}

int compute_assists_bonus_pct(const DrivingAssistsConfig& cfg) {
  int bonus = 0;
  if (!cfg.abs) bonus += 10;
  if (!cfg.tcs) bonus += 10;
  if (!cfg.stm) bonus += 10;
  if (!cfg.autobrake) bonus += 15;
  if (cfg.suggested_line == SuggestedLineMode::kBrakingOnly) {
    bonus += 5;
  } else if (cfg.suggested_line == SuggestedLineMode::kOff) {
    bonus += 10;
  }
  return bonus;
}

const char* suggested_line_label(SuggestedLineMode m) {
  switch (m) {
    case SuggestedLineMode::kOff:
      return "OFF";
    case SuggestedLineMode::kBrakingOnly:
      return "BRAKING";
    case SuggestedLineMode::kFull:
      return "FULL";
  }
  return "FULL";
}

uint32_t class_badge_color(std::string_view cls) {
  if (cls == "F") return ui::rgba(116, 130, 148, 255);
  if (cls == "E") return ui::rgba(126, 184, 56, 255);
  if (cls == "D") return ui::rgba(56, 178, 224, 255);
  if (cls == "C") return ui::rgba(232, 186, 36, 255);
  if (cls == "B") return ui::rgba(242, 114, 32, 255);
  if (cls == "A") return ui::rgba(218, 42, 44, 255);
  if (cls == "S" || cls == "S1") return ui::rgba(154, 66, 212, 255);
  if (cls == "R3" || cls == "S2") return ui::rgba(42, 108, 232, 255);
  if (cls == "R2") return ui::rgba(216, 56, 146, 255);
  if (cls == "R1") return ui::rgba(232, 194, 48, 255);
  if (cls == "X") return ui::rgba(44, 218, 168, 255);
  return ui::rgba(128, 140, 160, 255);
}

void draw_class_pi_badge(ui::List& out_ui, float x, float y, float h, std::string_view cls, int pi) {
  const float cls_w = (cls.size() >= 2) ? 30.0f : 24.0f;
  const float pi_w = 48.0f;
  const uint32_t ccol = class_badge_color(cls);

  out_ui.rect(x, y, x + cls_w, y + h, ccol, 3.0f);
  out_ui.rect(x + cls_w + 1.0f, y, x + cls_w + 1.0f + pi_w, y + h, ui::rgba(244, 247, 252, 255), 3.0f);

  ui::TextStyle cst{};
  cst.size = std::clamp(h * 0.54f, 8.5f, 12.5f);
  cst.weight = 0.082f;
  cst.color = ui::rgba(255, 255, 255, 255);
  cst.align = ui::Align::kCenter;
  cst.font = ui::Font::kD;
  const float ty = y + 0.5f * (h - cst.size);
  draw_fitted_text(out_ui, x + 0.5f * cls_w, ty, cls, cst, cls_w - 3.0f, 7.2f);

  ui::TextStyle pst{};
  pst.size = std::clamp(h * 0.48f, 8.2f, 11.0f);
  pst.weight = 0.062f;
  pst.tracking = 0.06f;
  pst.color = ui::rgba(16, 20, 28, 255);
  pst.align = ui::Align::kCenter;
  pst.font = ui::Font::kD;
  const float pty = y + 0.5f * (h - pst.size);
  char pbuf[16];
  std::snprintf(pbuf, sizeof(pbuf), "%d", std::clamp(pi, 100, 999));
  draw_fitted_text(out_ui, x + cls_w + 1.0f + 0.5f * pi_w, pty, pbuf, pst, pi_w - 4.0f, 7.2f);
}

std::vector<ShellEventEntry> default_events_for_game(bool fh2, bool fm4) {
  if (fh2) {
    return {
        {"fh2_castelletto", "CASTELLETTO COASTAL SPRINT", "Castelletto -> Nice - 3 Laps - Class S1", "castelletto", 3,
         18000, 1400, false},
        {"fh2_nice", "NICE MASSENA PROMENADE", "Nice Massena - 3 Laps - Class A", "nice", 3, 20000, 1550, false},
        {"fh2_sisteron", "SISTERON ALPINE ROAD TRIP", "Nice -> Sisteron - 3 Laps - Class S1", "sisteron", 3, 24000,
         1800, false},
        {"fh2_saint_martin", "SAINT-MARTIN VINEYARD RUN", "Saint-Martin - 3 Laps - Class B", "saint_martin", 3, 16500,
         1300, false},
        {"fh2_san_giovanni", "SAN GIOVANNI CLIFF CIRCUIT", "San Giovanni - 4 Laps - Class S2", "san_giovanni", 4,
         28000, 2100, false},
        {"fh2_montellino", "MONTELLINO HORIZON FINALE", "Montellino -> Castelletto - 5 Laps - Class S2",
         "montellino", 5, 45000, 3200, false},
    };
  }
  if (fm4) {
    return {
        {"fm4_bernese_alps", "BERNESE ALPS WORLD TOUR", "Bernese Alps - 3 Laps - Class A", "BerneseAlps", 3, 16000,
         1500, false},
        {"fm4_hockenheim", "HOCKENHEIMRING GT SHOWCASE", "Hockenheimring - 3 Laps - Class S", "Hockenheimring", 3,
         22000, 1900, false},
        {"fm4_topgear", "TOP GEAR POWER LAP RIVALS", "Top Gear Test Track - 4 Laps - Class B", "TopGear", 4, 14500,
         1350, false},
        {"fm4_benchmark", "BENCHMARK SPEED RING CUP", "PhysicsTrack - 4 Laps - Class A", "PhysicsTrack", 4, 18000,
         1600, false},
        {"fm4_laguna", "LAGUNA SECA MANUFACTURER CUP", "Laguna Seca - 3 Laps - Class R3", "LagunaSeca", 3, 26000,
         2150, false},
        {"fm4_lemans", "LE MANS WORLD CHAMPIONSHIP", "Le Mans Full - 3 Laps - Class R1", "LeMans", 3, 42000, 3400,
         false},
    };
  }
  return {
      {"fm3_laguna", "LAGUNA SECA LMP CUP", "Laguna Seca - 3 Laps - Class R3", "laguna_seca", 3, 18000, 1450, false},
      {"fm3_sebring", "SEBRING GT CHALLENGE", "Sebring Full - 4 Laps - Class R2", "sebring", 4, 24000, 1850, false},
      {"fm3_mugello", "MUGELLO CLUB SPRINT", "Mugello Full - 3 Laps - Class A", "mugello", 3, 15000, 1200, false},
      {"fm3_silverstone", "SILVERSTONE GRAND PRIX", "Silverstone GP - 5 Laps - Class R1", "silverstone", 5, 32000,
       2400, false},
      {"fm3_suzuka", "SUZUKA TOURING MASTERS", "Suzuka Full - 4 Laps - Class S", "suzuka", 4, 21000, 1650, false},
  };
}

bool point_in_rect(float x, float y, float x0, float y0, float x1, float y1) {
  return x >= x0 && x <= x1 && y >= y0 && y <= y1;
}

double quantize_slider(double min_v, double max_v, double step, double t01) {
  const double clamped_t = std::clamp(t01, 0.0, 1.0);
  const double raw = min_v + (max_v - min_v) * clamped_t;
  if (step <= 0.0) return std::clamp(raw, min_v, max_v);
  const double snapped = min_v + std::round((raw - min_v) / step) * step;
  return std::clamp(snapped, min_v, max_v);
}

double position_cr_multiplier(uint32_t position) {
  switch (position) {
    case 1:
      return 1.00;
    case 2:
      return 0.75;
    case 3:
      return 0.60;
    case 4:
      return 0.48;
    case 5:
      return 0.38;
    case 6:
      return 0.30;
    case 7:
      return 0.24;
    default:
      return 0.20;
  }
}

double position_xp_multiplier(uint32_t position) {
  switch (position) {
    case 1:
      return 1.00;
    case 2:
      return 0.85;
    case 3:
      return 0.72;
    case 4:
      return 0.60;
    case 5:
      return 0.50;
    case 6:
      return 0.42;
    case 7:
      return 0.36;
    default:
      return 0.30;
  }
}

uint64_t xp_span_for_level(uint32_t level) {
  const uint32_t lv = std::max<uint32_t>(1u, level);
  return 2000u + static_cast<uint64_t>(lv - 1u) * 500u;
}

}  // namespace

// ===========================================================================
// RaceFlowController (3-2-1-GO Grid Countdown & Finish -> Post-Race Rewards)
// ===========================================================================

void RaceFlowController::start_race(std::string event_title, uint32_t total_laps, uint64_t base_cr, uint32_t base_xp,
                                    bool countdown) {
  event_title_ = std::move(event_title);
  total_laps_ = std::max<uint32_t>(1u, total_laps);
  current_lap_ = 1u;
  base_cr_ = base_cr;
  base_xp_ = base_xp;
  elapsed_countdown_s_ = 0.0;
  go_banner_remaining_s_ = 0.0;
  post_race_pending_ = false;
  finish_position_ = 1u;
  total_racers_ = 8u;
  best_lap_s_ = 0.0;
  clean_lap_ = true;
  state_ = countdown ? RaceFlowState::kCountdown : RaceFlowState::kRacing;
}

void RaceFlowController::reset() {
  state_ = RaceFlowState::kIdle;
  elapsed_countdown_s_ = 0.0;
  go_banner_remaining_s_ = 0.0;
  post_race_pending_ = false;
  current_lap_ = 1u;
}

void RaceFlowController::step(double dt_sec, uint32_t current_lap, bool race_finished, uint32_t position,
                              uint32_t total_racers, double best_lap_s, bool clean_lap) {
  if (state_ == RaceFlowState::kIdle || state_ == RaceFlowState::kFinished) return;

  const double dt = (std::isfinite(dt_sec) && dt_sec > 0.0) ? dt_sec : 0.0;
  current_lap_ = std::max<uint32_t>(1u, current_lap);
  total_racers_ = std::max<uint32_t>(1u, total_racers);
  finish_position_ = std::clamp<uint32_t>(position == 0u ? 1u : position, 1u, total_racers_);
  if (std::isfinite(best_lap_s) && best_lap_s > 0.0) {
    best_lap_s_ = best_lap_s;
  }
  clean_lap_ = clean_lap;

  if (state_ == RaceFlowState::kCountdown) {
    elapsed_countdown_s_ += dt;
    if (elapsed_countdown_s_ >= kCountdownDurationSec) {
      const double overflow = elapsed_countdown_s_ - kCountdownDurationSec;
      elapsed_countdown_s_ = kCountdownDurationSec;
      state_ = RaceFlowState::kRacing;
      go_banner_remaining_s_ = std::max(0.0, kGoBannerDurationSec - overflow);
    }
    return;
  }

  if (state_ == RaceFlowState::kRacing) {
    if (go_banner_remaining_s_ > 0.0) {
      go_banner_remaining_s_ = std::max(0.0, go_banner_remaining_s_ - dt);
    }
    if (race_finished || current_lap_ > total_laps_) {
      state_ = RaceFlowState::kFinished;
      go_banner_remaining_s_ = 0.0;
      post_race_pending_ = true;
    }
  }
}

bool RaceFlowController::should_open_post_race() {
  if (!post_race_pending_) return false;
  post_race_pending_ = false;
  return true;
}

std::string RaceFlowController::countdown_label() const {
  if (state_ == RaceFlowState::kCountdown) {
    if (elapsed_countdown_s_ < 1.0) return "3";
    if (elapsed_countdown_s_ < 2.0) return "2";
    return "1";
  }
  if (state_ == RaceFlowState::kRacing && go_banner_remaining_s_ > 0.0) {
    return "GO!";
  }
  return {};
}

float RaceFlowController::countdown_progress_01() const {
  if (state_ == RaceFlowState::kCountdown) {
    return static_cast<float>(std::clamp(elapsed_countdown_s_ / kCountdownDurationSec, 0.0, 1.0));
  }
  if (state_ == RaceFlowState::kRacing && go_banner_remaining_s_ > 0.0) {
    return 1.0f;
  }
  return 0.0f;
}

PostRaceSummary RaceFlowController::build_post_race_summary(const DrivingAssistsConfig& assists, uint32_t driver_level,
                                                            uint64_t driver_xp, uint32_t car_level,
                                                            const std::vector<std::string>& standings) const {
  PostRaceSummary summary{};
  summary.event_title = event_title_.empty() ? "EVENT COMPLETE" : event_title_;
  summary.total_racers = std::max<uint32_t>(1u, total_racers_);
  summary.finish_position = std::clamp<uint32_t>(finish_position_, 1u, summary.total_racers);
  summary.best_lap_s = best_lap_s_;
  summary.clean_lap = clean_lap_;

  const double cr_mult = position_cr_multiplier(summary.finish_position);
  summary.base_cr = static_cast<uint64_t>(std::llround(static_cast<double>(base_cr_) * cr_mult));

  const int assist_pct = std::max(0, compute_assists_bonus_pct(assists));
  summary.assist_bonus_cr = (summary.base_cr * static_cast<uint64_t>(assist_pct)) / 100u;

  if (clean_lap_ && base_cr_ > 0u) {
    summary.clean_bonus_cr = std::max<uint64_t>(500u, (summary.base_cr * 12u) / 100u);
  } else {
    summary.clean_bonus_cr = 0u;
  }

  const double xp_mult = position_xp_multiplier(summary.finish_position);
  const double clean_xp_mult = clean_lap_ ? 1.15 : 1.0;
  summary.xp_earned =
      static_cast<uint32_t>(std::max<long long>(0, std::llround(static_cast<double>(base_xp_) * xp_mult * clean_xp_mult)));

  const uint64_t total_xp = driver_xp + static_cast<uint64_t>(summary.xp_earned);
  uint32_t computed_level = 1u;
  uint64_t level_floor = 0u;
  uint64_t span = xp_span_for_level(computed_level);
  while (computed_level < 999u && total_xp >= level_floor + span) {
    level_floor += span;
    ++computed_level;
    span = xp_span_for_level(computed_level);
  }
  const uint32_t base_lv = std::max<uint32_t>(1u, driver_level);
  if (computed_level >= base_lv) {
    summary.driver_level = computed_level;
    summary.level_progress_01 =
        (span > 0u) ? std::clamp(static_cast<float>(total_xp - level_floor) / static_cast<float>(span), 0.0f, 1.0f)
                    : 1.0f;
  } else {
    summary.driver_level = base_lv;
    const uint64_t cur_span = xp_span_for_level(base_lv);
    summary.level_progress_01 =
        (cur_span > 0u) ? std::clamp(static_cast<float>(summary.xp_earned) / static_cast<float>(cur_span), 0.0f, 1.0f)
                        : 0.0f;
  }

  const uint32_t cur_car_lv = std::max<uint32_t>(1u, car_level);
  summary.car_level = std::min<uint32_t>(50u, cur_car_lv + (summary.finish_position <= 3u ? 1u : 0u));
  summary.affinity_discount_pct = std::min(50, static_cast<int>(summary.car_level) * 5);
  summary.standings_rows = standings;
  return summary;
}

MultiGameShell::MultiGameShell() {
  init_default_livery();
}

void MultiGameShell::init(std::string game_id, std::string badge, uint64_t start_credits, uint32_t start_level,
                          uint64_t start_xp) {
  game_id_ = lower_ascii(game_id.empty() ? std::string_view("fm3") : std::string_view(game_id));
  badge_ = upper_ascii(badge.empty() ? std::string_view(game_id_) : std::string_view(badge));
  credits_ = start_credits;
  driver_level_ = std::max<uint32_t>(1u, start_level);
  driver_xp_ = start_xp;
  screen_ = ShellScreen::kHidden;
  main_cursor_ = 0;
  event_cursor_ = 0;
  garage_tab_ = 0;
  garage_cursor_ = 0;
  upgrade_tab_ = 0;
  upgrade_cursor_ = 0;
  tuning_cursor_ = 0;
  prerace_tab_ = 0;
  prerace_cursor_ = 4;
  perk_cursor_ = 12;
  starter_cursor_ = 0;
  livery_idx_ = 0;
  dirty_physics_rebuild_ = false;
  default_available_upgrades_.clear();
  car_available_upgrades_.clear();
  post_race_claimed_ = false;
  status_banner_.clear();
  context_ = ShellContext{};
  fh2_career_events_.clear();
  fh2_starter_options_.clear();
  fh2_barn_finds_.clear();
  fh2_perks_.clear();
  fh2_pause_tab_ = 0;
  title_logo_uv_ = {0.0f, 0.0f, 0.0f, 0.0f};
  title_logo_aspect_ = 2.4f;
  has_title_logo_ = false;
  init_default_livery();

  if (events_.empty()) {
    events_ = default_events_for_game(is_fh2(), is_fm4());
    selected_event_idx_ = 0;
  }
  for (size_t i = 0; i < cars_.size(); ++i) {
    recompute_car_performance(i);
  }
  rebuild_garage_makes();
  clamp_cursors();
}

void MultiGameShell::set_catalog_cars(std::vector<ShellCarEntry> cars) {
  cars_ = std::move(cars);
  base_car_stats_.resize(cars_.size());
  car_upgrades_.assign(cars_.size(), CarFittedUpgrades{});

  size_t first_owned = cars_.size();
  for (size_t i = 0; i < cars_.size(); ++i) {
    cars_[i].base_pi = std::clamp(cars_[i].base_pi, 100, 999);
    cars_[i].current_pi = std::clamp(cars_[i].current_pi > 0 ? cars_[i].current_pi : cars_[i].base_pi, 100, 999);
    cars_[i].class_letter = class_letter_for_pi(game_id_, cars_[i].current_pi);
    for (float& st : cars_[i].stats_0_10) {
      st = std::isfinite(st) ? std::clamp(st, 1.0f, 10.0f) : 5.0f;
    }
    base_car_stats_[i] = cars_[i].stats_0_10;
    if (cars_[i].owned && first_owned == cars_.size()) {
      first_owned = i;
    }
  }
  active_car_idx_ = (first_owned < cars_.size()) ? first_owned : 0;
  rebuild_garage_makes();
  clamp_cursors();
}

void MultiGameShell::set_car_artwork(size_t car_idx, std::array<float, 4> thumb_uv, bool has_thumb,
                                     std::array<float, 4> make_logo_uv, bool has_make_logo) {
  if (car_idx >= cars_.size()) return;
  cars_[car_idx].thumb_uv = thumb_uv;
  cars_[car_idx].has_thumb = has_thumb && uv_rect_valid(thumb_uv);
  cars_[car_idx].make_logo_uv = make_logo_uv;
  cars_[car_idx].has_make_logo = has_make_logo && uv_rect_valid(make_logo_uv);
}

void MultiGameShell::set_title_logo(std::array<float, 4> logo_uv, float aspect_w_over_h) {
  if (!uv_rect_valid(logo_uv)) {
    title_logo_uv_ = {0.0f, 0.0f, 0.0f, 0.0f};
    has_title_logo_ = false;
    return;
  }
  title_logo_uv_ = logo_uv;
  title_logo_aspect_ =
      (std::isfinite(aspect_w_over_h) && aspect_w_over_h > 0.1f) ? std::clamp(aspect_w_over_h, 0.25f, 8.0f) : 2.4f;
  has_title_logo_ = true;
}

void MultiGameShell::set_events(std::vector<ShellEventEntry> events) {
  events_ = std::move(events);
  selected_event_idx_ = 0;
  event_cursor_ = 0;
  clamp_cursors();
}

void MultiGameShell::set_fh2_career_events(std::vector<Fh2CareerEventRow> rows) {
  fh2_career_events_ = std::move(rows);
  event_cursor_ = 0;
  clamp_cursors();
}

void MultiGameShell::set_fh2_starter_options(std::vector<Fh2StarterOption> opts) {
  fh2_starter_options_ = std::move(opts);
  for (auto& opt : fh2_starter_options_) {
    opt.pi = std::clamp(opt.pi, 100, 999);
    if (opt.class_letter.empty()) {
      opt.class_letter = class_letter_for_pi("fh2", opt.pi);
    }
  }
  starter_cursor_ = 0;
  clamp_cursors();
}

void MultiGameShell::set_fh2_barn_finds(std::vector<Fh2BarnFindRow> barns) {
  fh2_barn_finds_ = std::move(barns);
  for (auto& b : fh2_barn_finds_) {
    if (!std::isfinite(b.restore_pct)) b.restore_pct = 0.0f;
  }
}

void MultiGameShell::set_fh2_perks(std::vector<ShellFh2PerkEntry> perks) {
  fh2_perks_ = std::move(perks);
  for (auto& p : fh2_perks_) {
    p.cost_sp = std::max(1, p.cost_sp);
  }
}

void MultiGameShell::set_tuning(const drive::MotorsportTuning& tuning) {
  tuning_ = tuning;
}

void MultiGameShell::apply_tuning(const drive::MotorsportTuning& tuning) {
  tuning_ = tuning;
  dirty_physics_rebuild_ = true;
}

void MultiGameShell::set_assists(const DrivingAssistsConfig& assists) {
  assists_ = assists;
}

void MultiGameShell::set_available_upgrades(std::vector<ShellUpgradeOption> options) {
  default_available_upgrades_ = std::move(options);
}

void MultiGameShell::set_available_upgrades_for_car(const std::string& car_media,
                                                    std::vector<ShellUpgradeOption> options) {
  if (car_media.empty()) {
    default_available_upgrades_ = std::move(options);
    return;
  }
  car_available_upgrades_[car_media] = std::move(options);
}

const std::vector<ShellUpgradeOption>* MultiGameShell::active_car_upgrade_catalog() const {
  if (active_car_idx_ < cars_.size()) {
    const auto it = car_available_upgrades_.find(cars_[active_car_idx_].media_name);
    if (it != car_available_upgrades_.end() && !it->second.empty()) {
      return &it->second;
    }
  }
  return default_available_upgrades_.empty() ? nullptr : &default_available_upgrades_;
}

const std::vector<ShellUpgradeOption>& MultiGameShell::available_upgrades() const {
  if (const auto* active = active_car_upgrade_catalog()) return *active;
  return default_available_upgrades_;
}

std::vector<ShellUpgradeOption> MultiGameShell::available_upgrades_for_category(UpgradeCategory cat) const {
  std::vector<ShellUpgradeOption> out;
  if (const auto* catalog = active_car_upgrade_catalog()) {
    for (const auto& opt : *catalog) {
      if (opt.category == cat) {
        out.push_back(opt);
      }
    }
    std::stable_sort(out.begin(), out.end(),
                     [](const ShellUpgradeOption& a, const ShellUpgradeOption& b) { return a.level < b.level; });
  }
  return out;
}

const char* MultiGameShell::upgrade_category_name(UpgradeCategory cat) {
  const size_t idx = static_cast<size_t>(cat);
  return idx < kUpgradeCategoryCount ? kUpgradeSpecs[idx].name : "UPGRADE";
}

bool MultiGameShell::is_conversion_category(UpgradeCategory cat) {
  return static_cast<size_t>(cat) >= kConversionCategoryStart && static_cast<size_t>(cat) < kUpgradeCategoryCount;
}

void MultiGameShell::set_post_race(const PostRaceSummary& summary) {
  post_race_ = summary;
  post_race_.level_progress_01 =
      std::isfinite(post_race_.level_progress_01) ? std::clamp(post_race_.level_progress_01, 0.0f, 1.0f) : 0.0f;
  post_race_claimed_ = false;
}

void MultiGameShell::set_context(const ShellContext& ctx) {
  context_ = ctx;
  context_.fm4_world_tour_max_seasons = std::max(1, context_.fm4_world_tour_max_seasons);
  context_.fm4_world_tour_season =
      std::clamp(context_.fm4_world_tour_season, 1, context_.fm4_world_tour_max_seasons);
  context_.fm4_affinity_level = std::clamp(context_.fm4_affinity_level, 0, 50);
  context_.fm4_affinity_discount_pct = std::clamp(context_.fm4_affinity_discount_pct, 0, 100);
  context_.fh2_skill_points = std::max(0, context_.fh2_skill_points);
  context_.fh2_pending_wheelspins = std::max(0, context_.fh2_pending_wheelspins);
  context_.fh2_bucket_lists_total = std::max(1, context_.fh2_bucket_lists_total);
  context_.fh2_bucket_lists_done = std::clamp(context_.fh2_bucket_lists_done, 0, context_.fh2_bucket_lists_total);
  context_.fh2_championships_done = std::max(0, context_.fh2_championships_done);
}

std::string MultiGameShell::format_fm4_status_line() const {
  const int max_s = std::max(1, context_.fm4_world_tour_max_seasons);
  const int cur_s = std::clamp(context_.fm4_world_tour_season, 1, max_s);
  const int aff_lv = std::clamp(context_.fm4_affinity_level, 0, 50);
  const int disc = std::clamp(context_.fm4_affinity_discount_pct, 0, 100);

  std::string out = "WORLD TOUR SEASON " + std::to_string(cur_s) + "/" + std::to_string(max_s);
  out += " | ";
  if (!context_.fm4_affinity_make.empty()) {
    out += upper_ascii(context_.fm4_affinity_make) + " ";
  }
  out += "AFFINITY LV " + std::to_string(aff_lv);
  if (disc >= 100) {
    out += " (100% FREE PARTS)";
  } else if (disc > 0) {
    out += " (-" + std::to_string(disc) + "% PARTS)";
  }
  if (context_.fm4_loyalty_imported) {
    out += " | FM3 LOYALTY";
  }
  return out;
}

void MultiGameShell::open(ShellScreen screen) {
  screen_ = screen;
  if (screen == ShellScreen::kPreRace) {
    prerace_tab_ = 0;
    prerace_cursor_ = 4;  // focus START RACE by default for fast launch
  } else if (screen == ShellScreen::kStarterCar) {
    starter_cursor_ = 0;
  }
  clamp_cursors();
}

void MultiGameShell::open_starter_car_picker() {
  open(ShellScreen::kStarterCar);
}

void MultiGameShell::open_from_arg(std::string_view arg) {
  const std::string key = lower_ascii(arg);
  if (key == "buy" || key == "autoshow" || key == "dealer" || key == "buycars") {
    garage_tab_ = 0;
    open(ShellScreen::kGarage);
    return;
  }
  if (key == "garage" || key == "mycars") {
    garage_tab_ = 1;
    open(ShellScreen::kGarage);
    return;
  }
  if (key == "tuning" || key == "tune") {
    upgrade_tab_ = 1;
    open(ShellScreen::kUpgradeTuning);
    return;
  }
  if (key == "upgrade" || key == "upgrades") {
    upgrade_tab_ = 0;
    open(ShellScreen::kUpgradeTuning);
    return;
  }
  if (key == "vinyl") {
    livery_tab_ = 1;
    open(ShellScreen::kLiveryEditor);
    return;
  }
  if (key == "paint" || key == "livery" || key == "editor" || key == "liveryeditor") {
    livery_tab_ = 0;
    open(ShellScreen::kLiveryEditor);
    return;
  }
  open(parse_screen_arg(arg));
}

void MultiGameShell::close() {
  screen_ = ShellScreen::kHidden;
}

ShellScreen MultiGameShell::parse_screen_arg(std::string_view s) {
  const std::string key = lower_ascii(s);
  if (key == "main" || key == "menu" || key == "home" || key == "hub") return ShellScreen::kMainMenu;
  if (key == "events" || key == "event" || key == "career" || key == "roadtrip") return ShellScreen::kEventPicker;
  if (key == "garage" || key == "buy" || key == "autoshow" || key == "mycars" || key == "cars")
    return ShellScreen::kGarage;
  if (key == "upgrade" || key == "upgrades" || key == "tuning" || key == "tune") return ShellScreen::kUpgradeTuning;
  if (key == "prerace" || key == "pre-race" || key == "pre_race" || key == "grid") return ShellScreen::kPreRace;
  if (key == "postrace" || key == "post-race" || key == "post_race" || key == "results" || key == "podium")
    return ShellScreen::kPostRace;
  if (key == "livery" || key == "paint" || key == "vinyl" || key == "editor" || key == "liveryeditor")
    return ShellScreen::kLiveryEditor;
  if (key == "perks" || key == "perk" || key == "skills" || key == "skill") return ShellScreen::kPerks;
  if (key == "wheelspin" || key == "wheelspins" || key == "spin") return ShellScreen::kWheelspin;
  if (key == "starter" || key == "startercar" || key == "starter_car" || key == "starter-car" || key == "firstcar")
    return ShellScreen::kStarterCar;
  return ShellScreen::kHidden;
}

const char* MultiGameShell::screen_name(ShellScreen s) {
  switch (s) {
    case ShellScreen::kHidden:
      return "HIDDEN";
    case ShellScreen::kMainMenu:
      return "MAIN MENU";
    case ShellScreen::kEventPicker:
      return "EVENT PICKER";
    case ShellScreen::kGarage:
      return "GARAGE";
    case ShellScreen::kUpgradeTuning:
      return "UPGRADE & TUNING";
    case ShellScreen::kPreRace:
      return "PRE-RACE";
    case ShellScreen::kPostRace:
      return "POST-RACE";
    case ShellScreen::kLiveryEditor:
      return "LIVERY EDITOR";
    case ShellScreen::kPerks:
      return "PERKS";
    case ShellScreen::kStarterCar:
      return "STARTER CAR";
    case ShellScreen::kWheelspin:
      return "WHEELSPIN";
  }
  return "HIDDEN";
}

std::string MultiGameShell::class_letter_for_pi(std::string_view game_id, int pi) {
  const int p = std::clamp(pi, 100, 999);
  const std::string id = lower_ascii(game_id);
  if (id == "fh2" || id == "fh1") {
    if (p <= 500) return "D";
    if (p <= 600) return "C";
    if (p <= 700) return "B";
    if (p <= 800) return "A";
    if (p <= 900) return "S1";
    if (p <= 998) return "S2";
    return "X";
  }
  // FM3 canonical 10-tier motorsport classes (F..R1).
  if (p <= 200) return "F";
  if (p <= 275) return "E";
  if (p <= 350) return "D";
  if (p <= 425) return "C";
  if (p <= 500) return "B";
  if (p <= 600) return "A";
  if (p <= 700) return "S";
  if (p <= 800) return "R3";
  if (p <= 875) return "R2";
  return "R1";
}

bool MultiGameShell::is_fh2() const {
  return game_id_ == "fh2" || badge_ == "FH2";
}

bool MultiGameShell::has_fh2_career_events() const {
  return is_fh2() && !fh2_career_events_.empty();
}

const std::vector<Fh2StarterOption>& MultiGameShell::effective_starter_options() const {
  return fh2_starter_options_.empty() ? default_fh2_starter_options() : fh2_starter_options_;
}

int MultiGameShell::first_claimable_barn_find_slot() const {
  for (size_t i = 0; i < fh2_barn_finds_.size(); ++i) {
    if (fh2_barn_finds_[i].restored && !fh2_barn_finds_[i].claimed) {
      return static_cast<int>(i);
    }
  }
  return -1;
}

bool MultiGameShell::is_fm4() const {
  return game_id_ == "fm4" || badge_ == "FM4";
}

uint32_t MultiGameShell::accent_color() const {
  if (is_fh2()) return ui::rgba(246, 152, 24, 255);      // Horizon Festival amber #F69818
  if (is_fm4()) return ui::rgba(198, 28, 42, 255);       // FM4 motorsport crimson #C61C2A
  if (game_id_ == "fm3" || badge_ == "FM3") return ui::rgba(220, 44, 40, 255);  // Motorsport crimson #DC2C28
  return ui::rgba(44, 206, 252, 255);
}

uint32_t MultiGameShell::secondary_color() const {
  if (is_fm4()) return ui::rgba(166, 184, 206, 255);     // FM4 cool steel-silver highlight
  return ui::rgba(164, 182, 204, 235);
}

uint32_t MultiGameShell::card_bg_top() const {
  if (is_fm4()) return ui::rgba(16, 21, 30, 232);        // FM4 dark slate glass
  return ui::rgba(13, 18, 28, 224);
}

uint32_t MultiGameShell::card_bg_bottom() const {
  if (is_fm4()) return ui::rgba(11, 15, 23, 242);        // FM4 deep slate glass
  return ui::rgba(9, 13, 21, 236);
}

uint32_t MultiGameShell::card_border_color() const {
  if (is_fm4()) return ui::fade(secondary_color(), 0.30);
  return ui::rgba(255, 255, 255, 32);
}

int MultiGameShell::active_car_pi() const {
  if (active_car_idx_ < cars_.size()) return cars_[active_car_idx_].current_pi;
  return 500;
}

std::string MultiGameShell::active_car_media() const {
  if (active_car_idx_ < cars_.size()) return cars_[active_car_idx_].media_name;
  return {};
}

const ShellCarEntry* MultiGameShell::active_car() const {
  return active_car_idx_ < cars_.size() ? &cars_[active_car_idx_] : nullptr;
}

const ShellEventEntry* MultiGameShell::selected_event() const {
  return selected_event_idx_ < events_.size() ? &events_[selected_event_idx_] : nullptr;
}

int MultiGameShell::upgrade_tier(size_t cat) const {
  if (cat >= kUpgradeCategoryCount || active_car_idx_ >= car_upgrades_.size()) return 0;
  return car_upgrades_[active_car_idx_].levels[cat];
}

CarFittedUpgrades MultiGameShell::fitted_upgrades() const {
  return fitted_upgrades_for_car(active_car_idx_);
}

CarFittedUpgrades MultiGameShell::fitted_upgrades_for_car(size_t car_idx) const {
  if (car_idx >= car_upgrades_.size()) return CarFittedUpgrades{};
  return car_upgrades_[car_idx];
}

bool MultiGameShell::consume_dirty_physics_rebuild() {
  const bool was = dirty_physics_rebuild_;
  dirty_physics_rebuild_ = false;
  return was;
}

void MultiGameShell::set_upgrade_tab(int tab) {
  upgrade_tab_ = (tab == 1) ? 1 : 0;
}

void MultiGameShell::set_prerace_tab(int tab) {
  const int clamped = (tab == 1) ? 1 : 0;
  if (prerace_tab_ != clamped) {
    prerace_tab_ = clamped;
    prerace_cursor_ = (prerace_tab_ == 0) ? 4u : 5u;
  }
  clamp_cursors();
}

void MultiGameShell::set_garage_buy_mode(bool buy_mode) {
  garage_tab_ = buy_mode ? 0 : 1;
  clamp_cursors();
}

void MultiGameShell::set_main_cursor(size_t idx) {
  main_cursor_ = idx;
  clamp_cursors();
}

void MultiGameShell::set_event_cursor(size_t idx) {
  event_cursor_ = idx;
  clamp_cursors();
}

void MultiGameShell::set_garage_cursor(size_t idx) {
  garage_cursor_ = idx;
  clamp_cursors();
}

void MultiGameShell::set_upgrade_cursor(size_t idx) {
  upgrade_cursor_ = idx;
  clamp_cursors();
}

void MultiGameShell::set_tuning_cursor(size_t idx) {
  tuning_cursor_ = idx;
  clamp_cursors();
}

void MultiGameShell::set_prerace_cursor(size_t idx) {
  prerace_cursor_ = idx;
  clamp_cursors();
}

void MultiGameShell::set_perk_cursor(size_t idx) {
  perk_cursor_ = std::min<size_t>(idx, kFh2PerkCount - 1u);
}

void MultiGameShell::set_starter_cursor(size_t idx) {
  starter_cursor_ = idx;
  clamp_cursors();
}

void MultiGameShell::set_fh2_pause_tab(int tab) {
  const int clamped = std::clamp(tab, 0, 5);
  if (fh2_pause_tab_ != clamped) {
    fh2_pause_tab_ = clamped;
    main_cursor_ = 0;
  }
  clamp_cursors();
}

std::string MultiGameShell::garage_make_filter() const {
  if (garage_makes_.empty()) return "ALL";
  return garage_makes_[std::min(garage_make_idx_, garage_makes_.size() - 1u)];
}

void MultiGameShell::cycle_garage_make_filter(int delta) {
  if (garage_makes_.size() <= 1u) {
    garage_make_idx_ = 0;
    return;
  }
  const int n = static_cast<int>(garage_makes_.size());
  int next = (static_cast<int>(garage_make_idx_) + delta) % n;
  if (next < 0) next += n;
  garage_make_idx_ = static_cast<size_t>(next);
  garage_cursor_ = 0;
  clamp_cursors();
  status_banner_ = "MAKE FILTER: " + garage_make_filter();
}

void MultiGameShell::rebuild_garage_makes() {
  garage_makes_.clear();
  garage_makes_.push_back("ALL");
  std::vector<std::string> unique_makes;
  unique_makes.reserve(cars_.size());
  for (const auto& car : cars_) {
    const std::string mk = upper_ascii(sanitize_ui_text(car.make_name));
    if (!mk.empty()) {
      unique_makes.push_back(mk);
    }
  }
  std::sort(unique_makes.begin(), unique_makes.end());
  unique_makes.erase(std::unique(unique_makes.begin(), unique_makes.end()), unique_makes.end());
  garage_makes_.insert(garage_makes_.end(), unique_makes.begin(), unique_makes.end());
  garage_make_idx_ = 0;
}

int MultiGameShell::difficulty_credit_bonus_pct() const {
  return carview::difficulty_credit_bonus_pct(assists_);
}

int MultiGameShell::assist_cr_bonus_pct() const {
  return difficulty_credit_bonus_pct();
}

std::vector<AssistSettingRow> MultiGameShell::difficulty_assist_rows() const {
  const ShiftingMode sm = assists_.effective_shifting_mode();
  const int ai_tier = std::clamp(static_cast<int>(assists_.ai_difficulty), 0, 7);
  std::vector<AssistSettingRow> rows;
  rows.reserve(10);
  rows.push_back({"abs", "ABS BRAKING", assists_.abs ? "ON" : "OFF", (!assists_.autobrake && !assists_.abs) ? 10 : 0});
  rows.push_back({"tcs", "TRACTION CONTROL (TCS)", assists_.tcs ? "ON" : "OFF", assists_.tcs ? 0 : 10});
  rows.push_back({"stm", "STABILITY (STM)", assists_.stm ? "ON" : "OFF", assists_.stm ? 0 : 10});
  rows.push_back({"autobrake", "BRAKING ASSIST", assists_.autobrake ? "ASSISTED" : "OFF", assists_.autobrake ? 0 : 10});
  rows.push_back({"suggested_line", "BRAKING LINE", suggested_line_label(assists_.suggested_line),
                  assists_.suggested_line == SuggestedLineMode::kOff
                      ? 10
                      : (assists_.suggested_line == SuggestedLineMode::kBrakingOnly ? 5 : 0)});
  rows.push_back({"steering_mode", "STEERING", steering_assist_mode_name(assists_.steering_mode),
                  assists_.steering_mode == SteeringAssistMode::kSimulation
                      ? 10
                      : (assists_.steering_mode == SteeringAssistMode::kNormal ? 5 : 0)});
  rows.push_back({"shifting_mode", "SHIFTING", shifting_mode_name(sm),
                  sm == ShiftingMode::kManualWithClutch ? 10 : (sm == ShiftingMode::kManual ? 5 : 0)});
  rows.push_back(
      {"damage_mode", "DAMAGE & TIRE WEAR", damage_mode_name(assists_.damage_mode),
       assists_.damage_mode == DamageMode::kSimulation ? 10 : (assists_.damage_mode == DamageMode::kCosmetic ? 5 : 0)});
  rows.push_back(
      {"rewind_enabled", "REWIND", assists_.rewind_enabled ? "ON" : "OFF", assists_.rewind_enabled ? 0 : 15});
  rows.push_back(
      {"ai_difficulty", "DRIVATAR DIFFICULTY", ai_difficulty_name(static_cast<uint8_t>(ai_tier)), ai_tier * 5});
  return rows;
}

bool MultiGameShell::step_assist_setting(std::string_view key, int delta) {
  const int step = (delta < 0) ? -1 : 1;
  if (key == "abs") {
    assists_.abs = !assists_.abs;
    return true;
  }
  if (key == "tcs") {
    assists_.tcs = !assists_.tcs;
    return true;
  }
  if (key == "stm") {
    assists_.stm = !assists_.stm;
    return true;
  }
  if (key == "autobrake") {
    assists_.autobrake = !assists_.autobrake;
    return true;
  }
  if (key == "suggested_line") {
    const int cur = static_cast<int>(assists_.suggested_line);
    assists_.suggested_line = static_cast<SuggestedLineMode>((cur + (step > 0 ? 1 : 2)) % 3);
    return true;
  }
  if (key == "steering_mode") {
    const int cur = static_cast<int>(assists_.steering_mode);
    assists_.steering_mode = static_cast<SteeringAssistMode>((cur + (step > 0 ? 1 : 2)) % 3);
    return true;
  }
  if (key == "shifting_mode") {
    const int cur = static_cast<int>(assists_.effective_shifting_mode());
    assists_.set_shifting_mode(static_cast<ShiftingMode>((cur + (step > 0 ? 1 : 2)) % 3));
    return true;
  }
  if (key == "damage_mode") {
    const int cur = static_cast<int>(assists_.damage_mode);
    assists_.damage_mode = static_cast<DamageMode>((cur + (step > 0 ? 1 : 2)) % 3);
    return true;
  }
  if (key == "rewind_enabled") {
    assists_.rewind_enabled = !assists_.rewind_enabled;
    return true;
  }
  if (key == "ai_difficulty") {
    const int cur = std::clamp(static_cast<int>(assists_.ai_difficulty), 0, 7);
    assists_.ai_difficulty = static_cast<uint8_t>((cur + (step > 0 ? 1 : 7)) % 8);
    return true;
  }
  return false;
}

std::string MultiGameShell::active_livery() const {
  const auto& list = is_fh2() ? kFh2Liveries : kFm3Liveries;
  return list[livery_idx_ % list.size()];
}

const ShellUpgradeOption* MultiGameShell::find_catalog_option(size_t cat, int level) const {
  if (cat >= kUpgradeCategoryCount || level <= 0) return nullptr;
  const auto* catalog = active_car_upgrade_catalog();
  if (!catalog) return nullptr;
  const UpgradeCategory target_cat = static_cast<UpgradeCategory>(cat);
  for (const auto& opt : *catalog) {
    if (opt.category == target_cat && opt.level == level) {
      return &opt;
    }
  }
  return nullptr;
}

int MultiGameShell::max_upgrade_level(size_t cat) const {
  if (cat >= kUpgradeCategoryCount) return 0;
  int max_lv = 0;
  if (const auto* catalog = active_car_upgrade_catalog()) {
    const UpgradeCategory target_cat = static_cast<UpgradeCategory>(cat);
    for (const auto& opt : *catalog) {
      if (opt.category == target_cat && opt.level > max_lv) {
        max_lv = opt.level;
      }
    }
  }
  return max_lv > 0 ? max_lv : kMaxUpgradeTier;
}

uint64_t MultiGameShell::next_upgrade_cost(size_t cat, int current_tier) const {
  const int max_lv = max_upgrade_level(cat);
  if (cat >= kUpgradeCategoryCount || current_tier < 0 || current_tier >= max_lv) return 0;
  uint64_t base = 0;
  if (const ShellUpgradeOption* opt = find_catalog_option(cat, current_tier + 1)) {
    base = opt->cost_cr;
  } else {
    const uint64_t mult = static_cast<uint64_t>(current_tier + 1);
    base = kUpgradeSpecs[cat].base_cost * mult;
  }
  if (is_fm4() && context_.fm4_affinity_discount_pct > 0) {
    bool make_matches = context_.fm4_affinity_make.empty();
    if (!make_matches) {
      if (const ShellCarEntry* car = active_car()) {
        make_matches = (lower_ascii(car->make_name) == lower_ascii(context_.fm4_affinity_make));
      }
    }
    if (make_matches) {
      const int disc = std::clamp(context_.fm4_affinity_discount_pct, 0, 100);
      if (disc >= 100) return 0;
      return (base * static_cast<uint64_t>(100 - disc)) / 100u;
    }
  }
  return base;
}

int MultiGameShell::next_upgrade_pi_delta(size_t cat, int current_tier) const {
  const int max_lv = max_upgrade_level(cat);
  if (cat >= kUpgradeCategoryCount || current_tier < 0 || current_tier >= max_lv) return 0;
  if (const ShellUpgradeOption* opt = find_catalog_option(cat, current_tier + 1)) {
    return opt->pi_delta;
  }
  const int prev_cum =
      (current_tier > 0) ? kUpgradeSpecs[cat].pi_deltas[static_cast<size_t>(std::min(current_tier - 1, 2))] : 0;
  const int next_cum = kUpgradeSpecs[cat].pi_deltas[static_cast<size_t>(std::min(current_tier, 2))];
  return next_cum - prev_cum;
}

void MultiGameShell::recompute_car_performance(size_t car_idx) {
  if (car_idx >= cars_.size()) return;
  auto& car = cars_[car_idx];
  const auto& base_stats =
      (car_idx < base_car_stats_.size()) ? base_car_stats_[car_idx] : car.stats_0_10;
  const auto& fitted = car_upgrades_[car_idx];

  int total_pi_delta = 0;
  std::array<float, 5> stats = base_stats;
  for (size_t c = 0; c < kUpgradeCategoryCount; ++c) {
    const int max_lv = max_upgrade_level(c);
    const int t = std::clamp(fitted.levels[c], 0, std::max(1, max_lv));
    if (t <= 0) continue;

    bool used_catalog = false;
    int cat_pi = 0;
    for (int lv = 1; lv <= t; ++lv) {
      if (const ShellUpgradeOption* opt = find_catalog_option(c, lv)) {
        cat_pi += opt->pi_delta;
        used_catalog = true;
      }
    }
    if (used_catalog) {
      total_pi_delta += cat_pi;
    } else {
      total_pi_delta += kUpgradeSpecs[c].pi_deltas[static_cast<size_t>(std::min(t - 1, 2))];
    }

    const float frac = static_cast<float>(std::min(t, kMaxUpgradeTier)) / static_cast<float>(kMaxUpgradeTier);
    for (size_t s = 0; s < 5; ++s) {
      stats[s] += kUpgradeSpecs[c].max_stat_bonus[s] * frac;
    }
  }
  for (float& st : stats) {
    st = std::clamp(st, 1.0f, 10.0f);
  }
  car.current_pi = std::clamp(car.base_pi + total_pi_delta, 100, 999);
  car.class_letter = class_letter_for_pi(game_id_, car.current_pi);
  car.stats_0_10 = stats;
}

void MultiGameShell::apply_upgrades_to_tuning(size_t car_idx) {
  if (car_idx >= car_upgrades_.size()) return;
  const auto& tiers = car_upgrades_[car_idx].levels;
  // Brakes (cat 3) -> brake pressure scale
  tuning_.brake_pressure_scale = std::clamp(1.0 + 0.12 * static_cast<double>(tiers[3]), 0.50, 2.00);
  // Suspension (cat 4) -> spring rates & ride height drop
  tuning_.spring_front_n_per_mm = std::clamp(95.0 + 18.0 * static_cast<double>(tiers[4]), 40.0, 260.0);
  tuning_.spring_rear_n_per_mm = std::clamp(82.0 + 16.0 * static_cast<double>(tiers[4]), 40.0, 260.0);
  tuning_.ride_height_front_m = std::clamp(-0.012 * static_cast<double>(tiers[4]), -0.06, 0.06);
  tuning_.ride_height_rear_m = std::clamp(-0.012 * static_cast<double>(tiers[4]), -0.06, 0.06);
  // Tyres (cat 5) -> optimize cold PSI slightly lower for wider contact patch
  if (tiers[5] > 0) {
    tuning_.tyre_psi_front = std::clamp(30.0 - 0.8 * static_cast<double>(tiers[5]), 15.0, 55.0);
    tuning_.tyre_psi_rear = std::clamp(29.5 - 0.8 * static_cast<double>(tiers[5]), 15.0, 55.0);
  }
  // Aero (cat 7) -> downforce front/rear
  tuning_.downforce_front_n = std::clamp(450.0 + 220.0 * static_cast<double>(tiers[7]), 100.0, 1800.0);
  tuning_.downforce_rear_n = std::clamp(680.0 + 320.0 * static_cast<double>(tiers[7]), 150.0, 2400.0);
  // Anti-Roll Bars (cat 9) -> stiffer ARB baseline
  if (tiers[9] > 0) {
    tuning_.arb_front = std::clamp(24.0 + 6.0 * static_cast<double>(tiers[9]), 1.0, 65.0);
    tuning_.arb_rear = std::clamp(18.0 + 5.0 * static_cast<double>(tiers[9]), 1.0, 65.0);
  }
  // Differential (cat 11) -> race lock baseline
  if (tiers[11] > 0) {
    tuning_.diff_accel_rear = std::clamp(0.45 + 0.10 * static_cast<double>(tiers[11]), 0.0, 1.0);
    tuning_.diff_decel_rear = std::clamp(0.25 + 0.08 * static_cast<double>(tiers[11]), 0.0, 1.0);
  }
  // Drivetrain swap (cat 14) -> AWD center torque split
  if (car_upgrades_[car_idx].fitted_drivetrain_swap == 2) {
    tuning_.diff_center_split = 0.65;
  }
}

bool MultiGameShell::buy_or_install_upgrade(size_t cat) {
  if (cat >= kUpgradeCategoryCount || active_car_idx_ >= cars_.size()) return false;
  auto& fitted = car_upgrades_[active_car_idx_];
  int& tier = fitted.levels[cat];
  const int max_lv = max_upgrade_level(cat);
  if (tier >= max_lv) {
    status_banner_ = std::string(kUpgradeSpecs[cat].name) + " ALREADY AT MAX TIER";
    return false;
  }
  const uint64_t cost = next_upgrade_cost(cat, tier);
  if (credits_ < cost) {
    status_banner_ = "INSUFFICIENT CREDITS FOR " + std::string(kUpgradeSpecs[cat].name);
    return false;
  }
  const int pi_before = cars_[active_car_idx_].current_pi;
  credits_ -= cost;
  ++tier;

  // Record DB part ID and conversion swap metadata when present (or fallback swap mapping).
  std::string installed_label;
  if (const ShellUpgradeOption* opt = find_catalog_option(cat, tier)) {
    fitted.part_ids[cat] = opt->part_id;
    installed_label = opt->label;
    if (cat == static_cast<size_t>(UpgradeCategory::kEngineSwap) && opt->swap_engine_id >= 0) {
      fitted.fitted_engine_swap_id = opt->swap_engine_id;
    }
    if (cat == static_cast<size_t>(UpgradeCategory::kDrivetrainSwap) && opt->swap_drivetrain >= 0) {
      fitted.fitted_drivetrain_swap = opt->swap_drivetrain;
    }
    if (cat == static_cast<size_t>(UpgradeCategory::kAspirationSwap) && opt->swap_aspiration >= 0) {
      fitted.fitted_aspiration_swap = opt->swap_aspiration;
    }
  } else {
    if (cat == static_cast<size_t>(UpgradeCategory::kEngineSwap)) {
      fitted.fitted_engine_swap_id = tier;
      installed_label = kEngineSwapTierNames[static_cast<size_t>(std::clamp(tier, 0, 3))];
    } else if (cat == static_cast<size_t>(UpgradeCategory::kDrivetrainSwap)) {
      fitted.fitted_drivetrain_swap = (tier == 1) ? 0 : 2;  // 1=RWD, 2+=AWD
      installed_label = kDrivetrainSwapTierNames[static_cast<size_t>(std::clamp(tier, 0, 3))];
    } else if (cat == static_cast<size_t>(UpgradeCategory::kAspirationSwap)) {
      fitted.fitted_aspiration_swap = (tier == 3) ? 2 : 1;  // 1/2=Turbo, 3=Supercharger
      installed_label = kAspirationSwapTierNames[static_cast<size_t>(std::clamp(tier, 0, 3))];
    } else {
      installed_label = kTierNames[static_cast<size_t>(std::clamp(tier, 0, 3))];
    }
  }

  recompute_car_performance(active_car_idx_);
  apply_upgrades_to_tuning(active_car_idx_);
  dirty_physics_rebuild_ = true;
  const int pi_gain = cars_[active_car_idx_].current_pi - pi_before;

  char buf[128];
  std::snprintf(buf, sizeof(buf), "INSTALLED %s %s (+%d PI)", installed_label.c_str(), kUpgradeSpecs[cat].name,
                pi_gain);
  status_banner_ = buf;
  return true;
}

bool MultiGameShell::install_conversion_swap(UpgradeCategory swap_cat, int option_level) {
  const size_t cat = static_cast<size_t>(swap_cat);
  if (!is_conversion_category(swap_cat) || active_car_idx_ >= cars_.size()) return false;
  const int max_lv = max_upgrade_level(cat);
  if (option_level < 0 || option_level > max_lv) return false;
  auto& fitted = car_upgrades_[active_car_idx_];
  if (fitted.levels[cat] == option_level) return false;

  uint64_t cost = 0;
  const ShellUpgradeOption* opt = (option_level > 0) ? find_catalog_option(cat, option_level) : nullptr;
  if (option_level > 0) {
    cost = opt ? opt->cost_cr : (kUpgradeSpecs[cat].base_cost * static_cast<uint64_t>(option_level));
    if (credits_ < cost) {
      status_banner_ = "INSUFFICIENT CREDITS FOR " + std::string(kUpgradeSpecs[cat].name);
      return false;
    }
    credits_ -= cost;
  }

  fitted.levels[cat] = option_level;
  fitted.part_ids[cat] = opt ? opt->part_id : 0;
  if (swap_cat == UpgradeCategory::kEngineSwap) {
    fitted.fitted_engine_swap_id =
        (option_level == 0) ? -1 : (opt && opt->swap_engine_id >= 0 ? opt->swap_engine_id : option_level);
  } else if (swap_cat == UpgradeCategory::kDrivetrainSwap) {
    fitted.fitted_drivetrain_swap =
        (option_level == 0) ? -1
                            : (opt && opt->swap_drivetrain >= 0 ? opt->swap_drivetrain : (option_level == 1 ? 0 : 2));
  } else if (swap_cat == UpgradeCategory::kAspirationSwap) {
    fitted.fitted_aspiration_swap =
        (option_level == 0) ? -1
                            : (opt && opt->swap_aspiration >= 0 ? opt->swap_aspiration : (option_level == 3 ? 2 : 1));
  }

  recompute_car_performance(active_car_idx_);
  apply_upgrades_to_tuning(active_car_idx_);
  dirty_physics_rebuild_ = true;
  status_banner_ = "FITTED " + std::string(opt && !opt->label.empty() ? opt->label : kUpgradeSpecs[cat].name);
  return true;
}

std::vector<size_t> MultiGameShell::visible_garage_indices() const {
  const std::string filter = garage_make_filter();
  const bool filter_active = (!filter.empty() && filter != "ALL");
  auto matches_make = [&](const ShellCarEntry& c) {
    if (!filter_active) return true;
    return upper_ascii(sanitize_ui_text(c.make_name)) == filter;
  };

  std::vector<size_t> out;
  out.reserve(cars_.size());
  if (garage_tab_ == 1) {
    for (size_t i = 0; i < cars_.size(); ++i) {
      if (cars_[i].owned && matches_make(cars_[i])) out.push_back(i);
    }
    if (!out.empty() || filter_active) return out;
  }
  for (size_t i = 0; i < cars_.size(); ++i) {
    if (matches_make(cars_[i])) out.push_back(i);
  }
  return out;
}

void MultiGameShell::clamp_cursors() {
  fh2_pause_tab_ = std::clamp(fh2_pause_tab_, 0, 5);
  const size_t menu_count = is_fh2() ? fh2_pause_tab_items(fh2_pause_tab_).second : 8u;
  main_cursor_ = std::min<size_t>(main_cursor_, menu_count - 1u);
  if (has_fh2_career_events()) {
    event_cursor_ = std::min(event_cursor_, fh2_career_events_.size() - 1);
  } else if (!events_.empty()) {
    event_cursor_ = std::min(event_cursor_, events_.size() - 1);
  } else {
    event_cursor_ = 0;
  }
  if (!events_.empty()) {
    selected_event_idx_ = std::min(selected_event_idx_, events_.size() - 1);
  } else {
    selected_event_idx_ = 0;
  }
  const auto& starter_opts = effective_starter_options();
  if (!starter_opts.empty()) {
    starter_cursor_ = std::min(starter_cursor_, starter_opts.size() - 1);
  } else {
    starter_cursor_ = 0;
  }
  if (garage_makes_.empty()) {
    garage_makes_.push_back("ALL");
  }
  garage_make_idx_ = std::min(garage_make_idx_, garage_makes_.size() - 1u);
  const auto vis = visible_garage_indices();
  if (!vis.empty()) {
    garage_cursor_ = std::min(garage_cursor_, vis.size() - 1);
  } else {
    garage_cursor_ = 0;
  }
  if (!cars_.empty()) {
    active_car_idx_ = std::min(active_car_idx_, cars_.size() - 1);
  } else {
    active_car_idx_ = 0;
  }
  upgrade_cursor_ = std::min(upgrade_cursor_, kUpgradeCategoryCount - 1);
  tuning_cursor_ = std::min(tuning_cursor_, kTuningSliderCount - 1);
  prerace_tab_ = (prerace_tab_ == 1) ? 1 : 0;
  prerace_cursor_ = std::min<size_t>(prerace_cursor_, prerace_tab_ == 0 ? 4u : 5u);
  perk_cursor_ = std::min<size_t>(perk_cursor_, kFh2PerkCount - 1u);

  livery_tab_ = std::clamp(livery_tab_, 0, 2);
  livery_paint_row_ = std::min<size_t>(livery_paint_row_, 2u);
  livery_finish_idx_ = std::min(livery_finish_idx_, kPaintFinishCount - 1);
  livery_swatch_idx_ = std::min(livery_swatch_idx_, kPaintSwatchCount - 1);
  livery_preset_idx_ = std::min(livery_preset_idx_, kLiveryPresetCount - 1);
  livery_vinyl_row_ = std::min(livery_vinyl_row_, kLiveryVinylRowCount - 1);
  livery_shape_idx_ = std::min(livery_shape_idx_, kVinylShapeCount - 1);
  livery_ink_idx_ = std::min(livery_ink_idx_, kVinylInkCount - 1);
  if (!livery_doc_.layers.empty()) {
    livery_layer_cursor_ = std::min(livery_layer_cursor_, livery_doc_.layers.size() - 1);
  } else {
    livery_layer_cursor_ = 0;
  }
}

void MultiGameShell::init_default_livery() {
  livery_doc_ = cars::livery::LiveryDocument{};
  livery_doc_.name = is_fh2() ? "Horizon Custom" : (is_fm4() ? "Motorsport 4 Custom" : "Motorsport Custom");
  livery_doc_.base_paint_rgb = kPaintSwatches[0].rgb;
  livery_doc_.base_finish = kPaintFinishes[1].finish;

  // Two clean starter racing stripes across the top centerline.
  cars::livery::VinylLayer stripe_l{};
  stripe_l.side = cars::livery::VinylSide::kTop;
  stripe_l.shape = cars::livery::VinylShapeKind::kStripe;
  stripe_l.blend = cars::livery::VinylBlendMode::kAlpha;
  stripe_l.finish = cars::livery::VinylFinish::kGloss;
  stripe_l.x = 0.44f;
  stripe_l.y = 0.50f;
  stripe_l.scale_x = 0.09f;
  stripe_l.scale_y = 0.90f;
  stripe_l.rotation_deg = 0.0f;
  stripe_l.rgba = kVinylInks[0].rgba;
  stripe_l.visible = true;
  (void)livery_doc_.add_layer(stripe_l);

  cars::livery::VinylLayer stripe_r = stripe_l;
  stripe_r.x = 0.56f;
  (void)livery_doc_.add_layer(stripe_r);

  livery_tab_ = 0;
  livery_paint_row_ = 0;
  livery_finish_idx_ = 1;  // METALLIC
  livery_swatch_idx_ = 0;  // ROSSO CORSA
  livery_preset_idx_ = 0;  // MOTORSPORT
  livery_vinyl_row_ = 0;
  livery_shape_idx_ = 0;   // RACING STRIPE
  livery_ink_idx_ = 0;     // GLOSS WHITE
  livery_layer_cursor_ = 0;
  saved_livery_snapshot_.clear();
}

void MultiGameShell::set_livery_document(const cars::livery::LiveryDocument& doc) {
  livery_doc_ = doc;
  switch (livery_doc_.base_finish) {
    case cars::livery::VinylFinish::kGloss:
      livery_finish_idx_ = 0;
      break;
    case cars::livery::VinylFinish::kMetallic:
      livery_finish_idx_ = 1;
      break;
    case cars::livery::VinylFinish::kMatte:
      livery_finish_idx_ = 2;
      break;
    case cars::livery::VinylFinish::kChrome:
      livery_finish_idx_ = 3;
      break;
  }
  clamp_cursors();
}

void MultiGameShell::set_livery_tab(int tab) {
  livery_tab_ = std::clamp(tab, 0, 2);
  clamp_cursors();
}

std::string MultiGameShell::export_livery_text() const {
  return cars::livery::LiveryCompositor::serialize_livery(livery_doc_);
}

bool MultiGameShell::import_livery_text(std::string_view text) {
  cars::livery::LiveryDocument parsed;
  std::string err;
  if (!cars::livery::LiveryCompositor::parse_livery(text, parsed, &err)) {
    status_banner_ = "LIVERY IMPORT FAILED";
    return false;
  }
  set_livery_document(parsed);
  status_banner_ =
      "LOADED LIVERY: " + (livery_doc_.name.empty() ? std::string("CUSTOM") : upper_ascii(livery_doc_.name));
  return true;
}

void MultiGameShell::set_disc_vinyl_shapes(std::vector<std::string> shape_names) {
  disc_vinyl_shapes_ = std::move(shape_names);
}

void MultiGameShell::apply_livery_finish(size_t finish_idx) {
  livery_finish_idx_ = std::min(finish_idx, kPaintFinishCount - 1);
  livery_doc_.base_finish = kPaintFinishes[livery_finish_idx_].finish;
  status_banner_ = std::string("PAINT FINISH: ") + kPaintFinishes[livery_finish_idx_].name;
}

void MultiGameShell::apply_livery_swatch(size_t swatch_idx) {
  livery_swatch_idx_ = std::min(swatch_idx, kPaintSwatchCount - 1);
  livery_doc_.base_paint_rgb = kPaintSwatches[livery_swatch_idx_].rgb;
  status_banner_ = std::string("BASE PAINT: ") + kPaintSwatches[livery_swatch_idx_].full_name;
}

void MultiGameShell::load_livery_preset(size_t preset_idx) {
  livery_preset_idx_ = std::min(preset_idx, kLiveryPresetCount - 1);
  const auto& spec = kLiveryPresets[livery_preset_idx_];
  if (std::string_view(spec.key) == "clean") {
    cars::livery::LiveryDocument clean_doc{};
    clean_doc.name = "Clean Stock";
    clean_doc.base_paint_rgb = kPaintSwatches[livery_swatch_idx_].rgb;
    clean_doc.base_finish = kPaintFinishes[livery_finish_idx_].finish;
    livery_doc_ = std::move(clean_doc);
    livery_layer_cursor_ = 0;
  } else {
    set_livery_document(cars::livery::LiveryCompositor::make_preset_livery(spec.key));
  }
  status_banner_ = std::string("LOADED PRESET: ") + spec.label;
}

bool MultiGameShell::stamp_new_vinyl_layer() {
  const auto& shape_spec = kVinylShapes[std::min(livery_shape_idx_, kVinylShapeCount - 1)];
  const auto& ink_spec = kVinylInks[std::min(livery_ink_idx_, kVinylInkCount - 1)];

  cars::livery::VinylLayer layer{};
  layer.side = cars::livery::VinylSide::kLeft;
  layer.shape = shape_spec.shape;
  layer.blend = cars::livery::VinylBlendMode::kAlpha;
  layer.finish = cars::livery::VinylFinish::kGloss;
  layer.x = 0.50f;
  layer.y = 0.50f;
  layer.scale_x = shape_spec.default_scale_x;
  layer.scale_y = shape_spec.default_scale_y;
  layer.rotation_deg = 0.0f;
  layer.rgba = ink_spec.rgba;
  layer.number_value = (shape_spec.shape == cars::livery::VinylShapeKind::kNumberPlate) ? 27 : 0;
  layer.visible = true;

  if (!livery_doc_.add_layer(layer)) {
    status_banner_ = "SIDE LAYER LIMIT REACHED (1000)";
    return false;
  }
  livery_layer_cursor_ = livery_doc_.layers.size() - 1;
  char buf[96];
  std::snprintf(buf, sizeof(buf), "STAMPED %s (LAYER %zu)", shape_spec.full_name, livery_doc_.layers.size());
  status_banner_ = buf;
  return true;
}

bool MultiGameShell::mirror_active_vinyl_layer() {
  if (livery_doc_.layers.empty()) {
    status_banner_ = "NO ACTIVE LAYER TO MIRROR";
    return false;
  }
  const size_t idx = std::min(livery_layer_cursor_, livery_doc_.layers.size() - 1);
  const cars::livery::VinylLayer src = livery_doc_.layers[idx];
  cars::livery::VinylLayer mirrored = src;
  if (src.side == cars::livery::VinylSide::kLeft) {
    mirrored.side = cars::livery::VinylSide::kRight;
  } else if (src.side == cars::livery::VinylSide::kRight) {
    mirrored.side = cars::livery::VinylSide::kLeft;
  }
  mirrored.x = std::clamp(1.0f - src.x, 0.0f, 1.0f);
  float neg_rot = std::fmod(-src.rotation_deg, 360.0f);
  if (neg_rot < 0.0f) neg_rot += 360.0f;
  if (neg_rot >= 359.5f) neg_rot = 0.0f;
  mirrored.rotation_deg = neg_rot;
  mirrored.skew_x = -src.skew_x;
  mirrored.mirror_x = !src.mirror_x;

  if (!livery_doc_.add_layer(mirrored)) {
    status_banner_ = "MIRROR FAILED - 1000 LAYER LIMIT";
    return false;
  }
  livery_layer_cursor_ = livery_doc_.layers.size() - 1;
  char buf[96];
  std::snprintf(buf, sizeof(buf), "MIRRORED LAYER TO %s (%zu TOTAL)", vinyl_side_label(mirrored.side),
                livery_doc_.layers.size());
  status_banner_ = buf;
  return true;
}

bool MultiGameShell::delete_active_vinyl_layer() {
  if (livery_doc_.layers.empty()) {
    status_banner_ = "NO LAYER TO DELETE";
    return false;
  }
  const size_t idx = std::min(livery_layer_cursor_, livery_doc_.layers.size() - 1);
  livery_doc_.layers.erase(livery_doc_.layers.begin() + static_cast<std::ptrdiff_t>(idx));
  clamp_cursors();
  char buf[96];
  std::snprintf(buf, sizeof(buf), "DELETED LAYER (%zu REMAINING)", livery_doc_.layers.size());
  status_banner_ = buf;
  return true;
}

bool MultiGameShell::reorder_active_vinyl_layer(int delta) {
  if (livery_doc_.layers.size() < 2 || delta == 0) return false;
  const size_t idx = std::min(livery_layer_cursor_, livery_doc_.layers.size() - 1);
  if (delta < 0 && idx == 0) return false;
  if (delta > 0 && idx + 1 >= livery_doc_.layers.size()) return false;
  const size_t target = (delta < 0) ? (idx - 1) : (idx + 1);
  std::swap(livery_doc_.layers[idx], livery_doc_.layers[target]);
  livery_layer_cursor_ = target;
  char buf[96];
  std::snprintf(buf, sizeof(buf), "MOVED LAYER TO SLOT #%zu", target + 1);
  status_banner_ = buf;
  return true;
}

MultiGameShell::BenchmarkReadout MultiGameShell::compute_live_benchmarks(const ShellCarEntry* car) const {
  BenchmarkReadout b{};
  const int pi = car ? car->current_pi : 500;
  const float spd_stat = car ? car->stats_0_10[0] : 6.5f;
  const float hdl_stat = car ? car->stats_0_10[1] : 6.2f;
  const float acc_stat = car ? car->stats_0_10[2] : 6.8f;
  const float lch_stat = car ? car->stats_0_10[3] : 6.4f;

  // Responsive physics-aligned benchmark estimates driven by PI, stats, and live MotorsportTuning.
  const double fd_norm = (tuning_.final_drive - 3.70) / 1.50;
  const double aero_total = (tuning_.downforce_front_n + tuning_.downforce_rear_n) / 1000.0;
  const double psi_opt =
      1.0 - 0.012 * (std::fabs(tuning_.tyre_psi_front - 28.5) + std::fabs(tuning_.tyre_psi_rear - 28.0));
  const double diff_launch = 0.08 * (tuning_.diff_accel_rear - 0.45);

  const double base_0_100 = 7.4 - 0.36 * static_cast<double>(acc_stat) - 0.14 * static_cast<double>(lch_stat) -
                            0.0012 * static_cast<double>(pi - 500);
  b.zero_to_100_s = std::clamp(base_0_100 - 0.24 * fd_norm - diff_launch + (1.0 - psi_opt) * 0.45, 1.85, 11.5);

  const double base_top = 188.0 + 18.5 * static_cast<double>(spd_stat) + 0.075 * static_cast<double>(pi - 500);
  b.top_speed_kmh = std::clamp(base_top - 22.0 * fd_norm - 9.5 * (aero_total - 1.13), 150.0, 445.0);

  const double base_latg = 0.72 + 0.085 * static_cast<double>(hdl_stat) + 0.00035 * static_cast<double>(pi - 500);
  b.lat_g_120 = std::clamp((base_latg + 0.14 * (aero_total - 1.13)) * std::clamp(psi_opt, 0.80, 1.05), 0.75, 2.85);

  b.pi = pi;
  b.class_letter = class_letter_for_pi(game_id_, pi);
  return b;
}

ShellStepResult MultiGameShell::handle_input(ShellNavInput nav) {
  ShellStepResult res{};
  if (screen_ == ShellScreen::kHidden || nav == ShellNavInput::kNone) return res;

  switch (screen_) {
    case ShellScreen::kMainMenu: {
      const size_t kMenuCount = is_fh2() ? fh2_pause_tab_items(fh2_pause_tab_).second : 8u;
      if (is_fh2() && nav == ShellNavInput::kTabNext) {
        set_fh2_pause_tab((fh2_pause_tab_ + 1) % 6);
        break;
      }
      if (is_fh2() && nav == ShellNavInput::kTabPrev) {
        set_fh2_pause_tab((fh2_pause_tab_ + 5) % 6);
        break;
      }
      if (nav == ShellNavInput::kUp || (is_fh2() && nav == ShellNavInput::kLeft)) {
        main_cursor_ = (main_cursor_ + kMenuCount - 1) % kMenuCount;
      } else if (nav == ShellNavInput::kDown || (is_fh2() && nav == ShellNavInput::kRight)) {
        main_cursor_ = (main_cursor_ + 1) % kMenuCount;
      } else if (nav == ShellNavInput::kBack) {
        close();
        res.start_race = true;
      } else if (nav == ShellNavInput::kConfirm) {
        if (is_fh2()) {
          auto focus_fh2_mode = [&](std::string_view want) {
            open(ShellScreen::kEventPicker);
            if (has_fh2_career_events()) {
              for (size_t idx = 0; idx < fh2_career_events_.size(); ++idx) {
                if (lower_ascii(fh2_career_events_[idx].mode) == want) {
                  event_cursor_ = idx;
                  break;
                }
              }
            }
          };
          switch (std::clamp(fh2_pause_tab_, 0, 5)) {
            case 0:  // HOME
              switch (main_cursor_) {
                case 0:
                  open(ShellScreen::kEventPicker);
                  break;
                case 1:
                  focus_fh2_mode("roadtrip");
                  break;
                case 2:
                  focus_fh2_mode("bucketlist");
                  break;
                case 3:
                  open(ShellScreen::kPerks);
                  break;
                case 4:
                  res.open_fh2_world_map = true;
                  status_banner_ = "OPENING HORIZON WORLD MAP";
                  close();
                  break;
                case 5:
                  garage_tab_ = 0;
                  open(ShellScreen::kGarage);
                  break;
                case 6:
                  garage_tab_ = 1;
                  open(ShellScreen::kGarage);
                  break;
                case 7:
                  upgrade_tab_ = 0;
                  open(ShellScreen::kUpgradeTuning);
                  break;
                case 8:
                  open(ShellScreen::kLiveryEditor);
                  break;
                case 9:
                  close();
                  res.start_race = true;
                  break;
                default:
                  break;
              }
              break;
            case 1:  // MAP
              switch (main_cursor_) {
                case 0:
                  res.open_fh2_world_map = true;
                  status_banner_ = "OPENING HORIZON WORLD MAP";
                  close();
                  break;
                case 1:
                  focus_fh2_mode("roadtrip");
                  break;
                case 2:
                  focus_fh2_mode("championship");
                  break;
                case 3:
                  focus_fh2_mode("bucketlist");
                  break;
                case 4:
                  focus_fh2_mode("showcase");
                  break;
                case 5:
                  close();
                  res.start_race = true;
                  break;
                default:
                  break;
              }
              break;
            case 2:  // CARS
              switch (main_cursor_) {
                case 0:
                  garage_tab_ = 1;
                  open(ShellScreen::kGarage);
                  break;
                case 1:
                  garage_tab_ = 0;
                  open(ShellScreen::kGarage);
                  break;
                case 2:
                  upgrade_tab_ = 0;
                  open(ShellScreen::kUpgradeTuning);
                  break;
                case 3:
                  open(ShellScreen::kLiveryEditor);
                  break;
                case 4:
                  res.open_fh2_showroom = true;
                  status_banner_ = "LAUNCHING HORIZON AUTOSHOW TURNTABLE";
                  close();
                  break;
                case 5:
                  close();
                  res.start_race = true;
                  break;
                default:
                  break;
              }
              break;
            case 3:  // SOCIAL
              switch (main_cursor_) {
                case 0:
                  if (has_fh2_career_events()) {
                    focus_fh2_mode("carmeet");
                  } else {
                    res.launch_fh2_mode = "carmeet";
                    res.launch_fh2_id = 0;
                    status_banner_ = "ENTERING HORIZON CAR MEET";
                    close();
                  }
                  break;
                case 1:
                  focus_fh2_mode("showcase");
                  break;
                case 2:
                  res.open_photo_mode = true;
                  status_banner_ = "LAUNCHING PHOTO MODE";
                  close();
                  break;
                case 3:
                  open(ShellScreen::kEventPicker);
                  break;
                case 4:
                  close();
                  res.start_race = true;
                  break;
                default:
                  break;
              }
              break;
            case 4:  // PROGRESS
              switch (main_cursor_) {
                case 0:
                  open(ShellScreen::kPerks);
                  break;
                case 1:
                  open(ShellScreen::kWheelspin);
                  break;
                case 2:
                  focus_fh2_mode("bucketlist");
                  break;
                case 3:
                  focus_fh2_mode("championship");
                  break;
                case 4:
                  focus_fh2_mode("showcase");
                  break;
                case 5:
                  close();
                  res.start_race = true;
                  break;
                default:
                  break;
              }
              break;
            case 5:  // OPTIONS
              switch (main_cursor_) {
                case 0:
                  res.open_controls = true;
                  status_banner_ = "OPENING CONTROLS LAYOUT";
                  close();
                  break;
                case 1:
                  open(ShellScreen::kPreRace);
                  break;
                case 2:
                  res.open_photo_mode = true;
                  status_banner_ = "LAUNCHING PHOTO MODE";
                  close();
                  break;
                case 3:
                  upgrade_tab_ = 1;
                  open(ShellScreen::kUpgradeTuning);
                  break;
                case 4:
                  close();
                  res.start_race = true;
                  break;
                default:
                  break;
              }
              break;
            default:
              break;
          }
        } else if (is_fm4()) {
          switch (main_cursor_) {
            case 0:
            case 1:
              open(ShellScreen::kEventPicker);
              break;
            case 2:
              garage_tab_ = 0;
              open(ShellScreen::kGarage);
              break;
            case 3:
              garage_tab_ = 1;
              open(ShellScreen::kGarage);
              break;
            case 4:
              upgrade_tab_ = 0;
              open(ShellScreen::kUpgradeTuning);
              break;
            case 5:
              open(ShellScreen::kLiveryEditor);
              break;
            case 6:
              res.launch_autovista = true;
              status_banner_ = "LAUNCHING AUTOVISTA SHOWROOM";
              close();
              break;
            case 7:
              close();
              res.start_race = true;
              break;
            default:
              break;
          }
        } else {
          switch (main_cursor_) {
            case 0:
            case 1:
              open(ShellScreen::kEventPicker);
              break;
            case 2:
              garage_tab_ = 0;
              open(ShellScreen::kGarage);
              break;
            case 3:
              garage_tab_ = 1;
              open(ShellScreen::kGarage);
              break;
            case 4:
              upgrade_tab_ = 0;
              open(ShellScreen::kUpgradeTuning);
              break;
            case 5:
              open(ShellScreen::kLiveryEditor);
              break;
            case 6:
              open(ShellScreen::kPreRace);
              break;
            case 7:
              close();
              res.start_race = true;
              break;
            default:
              break;
          }
        }
      }
      break;
    }

    case ShellScreen::kEventPicker: {
      if (nav == ShellNavInput::kBack) {
        open(ShellScreen::kMainMenu);
        break;
      }
      if (is_fh2() && nav == ShellNavInput::kTabNext) {
        const int slot = first_claimable_barn_find_slot();
        if (slot >= 0) {
          auto& barn = fh2_barn_finds_[static_cast<size_t>(slot)];
          barn.claimed = true;
          res.claim_barn_find_idx = barn.index;
          res.save_requested = true;
          status_banner_ = "CLAIMED BARN FIND: " + upper_ascii(barn.name);
        }
        break;
      }
      if (has_fh2_career_events()) {
        if (nav == ShellNavInput::kUp) {
          event_cursor_ = (event_cursor_ + fh2_career_events_.size() - 1) % fh2_career_events_.size();
        } else if (nav == ShellNavInput::kDown) {
          event_cursor_ = (event_cursor_ + 1) % fh2_career_events_.size();
        } else if (nav == ShellNavInput::kConfirm) {
          const auto& row = fh2_career_events_[std::min(event_cursor_, fh2_career_events_.size() - 1)];
          res.launch_fh2_mode = row.mode;
          res.launch_fh2_id = row.id;
          status_banner_ = "LAUNCHING " + fh2_career_category_label(row) + ": " + upper_ascii(row.title);
          close();
        }
        break;
      }
      if (events_.empty()) break;
      if (nav == ShellNavInput::kUp) {
        event_cursor_ = (event_cursor_ + events_.size() - 1) % events_.size();
      } else if (nav == ShellNavInput::kDown) {
        event_cursor_ = (event_cursor_ + 1) % events_.size();
      } else if (nav == ShellNavInput::kConfirm) {
        selected_event_idx_ = event_cursor_;
        const auto& ev = events_[selected_event_idx_];
        if (!ev.world_or_hub.empty()) {
          res.switch_hub_or_track = true;
          res.selected_world_or_hub = ev.world_or_hub;
        }
        status_banner_ = "SELECTED EVENT: " + ev.title;
        open(ShellScreen::kPreRace);
      }
      break;
    }

    case ShellScreen::kGarage: {
      if (nav == ShellNavInput::kBack) {
        open(ShellScreen::kMainMenu);
        break;
      }
      if (nav == ShellNavInput::kTabNext || nav == ShellNavInput::kTabPrev) {
        garage_tab_ = (garage_tab_ == 0) ? 1 : 0;
        garage_cursor_ = 0;
        clamp_cursors();
        break;
      }
      if (nav == ShellNavInput::kLeft) {
        cycle_garage_make_filter(-1);
        break;
      }
      if (nav == ShellNavInput::kRight || nav == ShellNavInput::kFilter) {
        cycle_garage_make_filter(+1);
        break;
      }
      if (is_fh2() && nav == ShellNavInput::kSecondary) {
        res.open_fh2_showroom = true;
        status_banner_ = "LAUNCHING HORIZON AUTOSHOW TURNTABLE";
        close();
        break;
      }
      const auto vis = visible_garage_indices();
      if (vis.empty()) break;
      if (nav == ShellNavInput::kUp) {
        garage_cursor_ = (garage_cursor_ + vis.size() - 1) % vis.size();
      } else if (nav == ShellNavInput::kDown) {
        garage_cursor_ = (garage_cursor_ + 1) % vis.size();
      } else if (nav == ShellNavInput::kConfirm) {
        const size_t idx = vis[garage_cursor_];
        auto& car = cars_[idx];
        if (!car.owned) {
          if (credits_ >= car.price_cr) {
            credits_ -= car.price_cr;
            car.owned = true;
            active_car_idx_ = idx;
            res.swap_car = true;
            res.selected_car_media = car.media_name;
            res.save_requested = true;
            status_banner_ = "PURCHASED " + car.display_name + " (" + format_credits(car.price_cr) + ")";
          } else {
            status_banner_ = "INSUFFICIENT CREDITS - NEED " + format_credits(car.price_cr - credits_);
          }
        } else {
          active_car_idx_ = idx;
          res.swap_car = true;
          res.selected_car_media = car.media_name;
          status_banner_ = "EQUIPPED " + car.display_name;
        }
      }
      break;
    }

    case ShellScreen::kUpgradeTuning: {
      if (nav == ShellNavInput::kBack) {
        open(ShellScreen::kMainMenu);
        break;
      }
      if (nav == ShellNavInput::kTabNext || nav == ShellNavInput::kTabPrev) {
        upgrade_tab_ = (upgrade_tab_ == 0) ? 1 : 0;
        break;
      }
      if (upgrade_tab_ == 0) {
        if (nav == ShellNavInput::kUp) {
          upgrade_cursor_ = (upgrade_cursor_ + kUpgradeCategoryCount - 1) % kUpgradeCategoryCount;
        } else if (nav == ShellNavInput::kDown) {
          upgrade_cursor_ = (upgrade_cursor_ + 1) % kUpgradeCategoryCount;
        } else if (nav == ShellNavInput::kConfirm) {
          if (buy_or_install_upgrade(upgrade_cursor_)) {
            res.apply_tuning = true;
            res.dirty_physics_rebuild = true;
            res.save_requested = true;
          }
        }
      } else {
        if (nav == ShellNavInput::kUp) {
          tuning_cursor_ = (tuning_cursor_ + kTuningSliderCount - 1) % kTuningSliderCount;
        } else if (nav == ShellNavInput::kDown) {
          tuning_cursor_ = (tuning_cursor_ + 1) % kTuningSliderCount;
        } else if (nav == ShellNavInput::kLeft || nav == ShellNavInput::kRight) {
          const double dir = (nav == ShellNavInput::kRight) ? 1.0 : -1.0;
          switch (tuning_cursor_) {
            case 0:
              tuning_.tyre_psi_front = std::clamp(tuning_.tyre_psi_front + dir * 0.5, 15.0, 55.0);
              break;
            case 1:
              tuning_.tyre_psi_rear = std::clamp(tuning_.tyre_psi_rear + dir * 0.5, 15.0, 55.0);
              break;
            case 2:
              tuning_.final_drive = std::clamp(tuning_.final_drive + dir * 0.05, 2.20, 6.10);
              break;
            case 3:
              tuning_.downforce_front_n = std::clamp(tuning_.downforce_front_n + dir * 25.0, 100.0, 1800.0);
              break;
            case 4:
              tuning_.downforce_rear_n = std::clamp(tuning_.downforce_rear_n + dir * 25.0, 150.0, 2400.0);
              break;
            case 5:
              tuning_.brake_balance_front = std::clamp(tuning_.brake_balance_front + dir * 0.02, 0.30, 0.75);
              break;
            case 6:
              tuning_.diff_accel_rear = std::clamp(tuning_.diff_accel_rear + dir * 0.05, 0.00, 1.00);
              break;
            case 7:
              tuning_.camber_front_deg = std::clamp(tuning_.camber_front_deg + dir * 0.1, -5.0, 5.0);
              break;
            case 8:
              tuning_.camber_rear_deg = std::clamp(tuning_.camber_rear_deg + dir * 0.1, -5.0, 5.0);
              break;
            case 9:
              tuning_.arb_front = std::clamp(tuning_.arb_front + dir * 1.0, 1.0, 65.0);
              break;
            case 10:
              tuning_.arb_rear = std::clamp(tuning_.arb_rear + dir * 1.0, 1.0, 65.0);
              break;
            case 11:
              tuning_.spring_front_n_per_mm = std::clamp(tuning_.spring_front_n_per_mm + dir * 5.0, 40.0, 260.0);
              break;
            case 12:
              tuning_.spring_rear_n_per_mm = std::clamp(tuning_.spring_rear_n_per_mm + dir * 5.0, 40.0, 260.0);
              break;
            case 13:
              tuning_.ride_height_front_m = std::clamp(tuning_.ride_height_front_m + dir * 0.005, -0.06, 0.06);
              break;
            case 14:
              tuning_.diff_decel_rear = std::clamp(tuning_.diff_decel_rear + dir * 0.05, 0.00, 1.00);
              break;
            case 15:
              tuning_.diff_center_split = std::clamp(tuning_.diff_center_split + dir * 0.05, 0.00, 1.00);
              break;
            default:
              break;
          }
          dirty_physics_rebuild_ = true;
          res.apply_tuning = true;
          res.dirty_physics_rebuild = true;
          status_banner_ = "LIVE TUNING UPDATED";
        } else if (nav == ShellNavInput::kConfirm) {
          dirty_physics_rebuild_ = true;
          res.apply_tuning = true;
          res.dirty_physics_rebuild = true;
          res.save_requested = true;
          status_banner_ = "TUNING SETUP SAVED & APPLIED";
        }
      }
      break;
    }

    case ShellScreen::kPreRace: {
      if (nav == ShellNavInput::kBack) {
        open(ShellScreen::kEventPicker);
        break;
      }
      if (nav == ShellNavInput::kTabNext || nav == ShellNavInput::kTabPrev) {
        set_prerace_tab(prerace_tab_ == 0 ? 1 : 0);
        break;
      }
      const size_t kPreRaceRows = (prerace_tab_ == 0) ? 5u : 6u;
      const size_t kStartRow = kPreRaceRows - 1u;
      if (nav == ShellNavInput::kUp) {
        prerace_cursor_ = (prerace_cursor_ + kPreRaceRows - 1) % kPreRaceRows;
      } else if (nav == ShellNavInput::kDown) {
        prerace_cursor_ = (prerace_cursor_ + 1) % kPreRaceRows;
      } else if (nav == ShellNavInput::kLeft || nav == ShellNavInput::kRight || nav == ShellNavInput::kConfirm) {
        const int delta = (nav == ShellNavInput::kLeft) ? -1 : 1;
        if (prerace_cursor_ == kStartRow && nav == ShellNavInput::kConfirm) {
          if (const auto* ev = selected_event(); ev && !ev->world_or_hub.empty()) {
            res.selected_world_or_hub = ev->world_or_hub;
          }
          res.start_race = true;
          close();
        } else if (prerace_tab_ == 0) {
          if (prerace_cursor_ == 0) {
            res.assists_changed = step_assist_setting("abs", delta);
          } else if (prerace_cursor_ == 1) {
            res.assists_changed = step_assist_setting("tcs", delta);
          } else if (prerace_cursor_ == 2) {
            res.assists_changed = step_assist_setting("stm", delta);
          } else if (prerace_cursor_ == 3) {
            res.assists_changed = step_assist_setting("suggested_line", delta);
          }
        } else {
          if (prerace_cursor_ == 0) {
            res.assists_changed = step_assist_setting("steering_mode", delta);
          } else if (prerace_cursor_ == 1) {
            res.assists_changed = step_assist_setting("shifting_mode", delta);
          } else if (prerace_cursor_ == 2) {
            res.assists_changed = step_assist_setting("damage_mode", delta);
          } else if (prerace_cursor_ == 3) {
            res.assists_changed = step_assist_setting("rewind_enabled", delta);
          } else if (prerace_cursor_ == 4) {
            res.assists_changed = step_assist_setting("ai_difficulty", delta);
          }
        }
      }
      break;
    }

    case ShellScreen::kPostRace: {
      if (nav == ShellNavInput::kConfirm) {
        if (!post_race_claimed_) {
          credits_ += post_race_.base_cr + post_race_.assist_bonus_cr + post_race_.clean_bonus_cr;
          driver_xp_ += post_race_.xp_earned;
          driver_level_ = std::max(driver_level_, post_race_.driver_level);
          if (selected_event_idx_ < events_.size()) {
            events_[selected_event_idx_].completed = true;
          }
          post_race_claimed_ = true;
        }
        res.save_requested = true;
        status_banner_ = "RESULTS SAVED - +" +
                         format_credits(post_race_.base_cr + post_race_.assist_bonus_cr + post_race_.clean_bonus_cr);
        open(ShellScreen::kMainMenu);
      } else if (nav == ShellNavInput::kSecondary) {
        res.restart_race = true;
        status_banner_ = "RESTARTING RACE";
        close();
      } else if (nav == ShellNavInput::kBack) {
        open(ShellScreen::kMainMenu);
      }
      break;
    }

    case ShellScreen::kLiveryEditor: {
      if (nav == ShellNavInput::kBack) {
        open(ShellScreen::kMainMenu);
        break;
      }
      if (nav == ShellNavInput::kTabNext) {
        livery_tab_ = (livery_tab_ + 1) % 3;
        clamp_cursors();
        break;
      }
      if (nav == ShellNavInput::kTabPrev) {
        livery_tab_ = (livery_tab_ + 2) % 3;
        clamp_cursors();
        break;
      }

      if (livery_tab_ == 0) {
        constexpr size_t kPaintRows = 3;
        if (nav == ShellNavInput::kUp) {
          livery_paint_row_ = (livery_paint_row_ + kPaintRows - 1) % kPaintRows;
        } else if (nav == ShellNavInput::kDown) {
          livery_paint_row_ = (livery_paint_row_ + 1) % kPaintRows;
        } else if (nav == ShellNavInput::kLeft || nav == ShellNavInput::kRight) {
          const bool right = (nav == ShellNavInput::kRight);
          if (livery_paint_row_ == 0) {
            const size_t next = right ? ((livery_finish_idx_ + 1) % kPaintFinishCount)
                                      : ((livery_finish_idx_ + kPaintFinishCount - 1) % kPaintFinishCount);
            apply_livery_finish(next);
            res.apply_custom_livery = true;
          } else if (livery_paint_row_ == 1) {
            const size_t next = right ? ((livery_swatch_idx_ + 1) % kPaintSwatchCount)
                                      : ((livery_swatch_idx_ + kPaintSwatchCount - 1) % kPaintSwatchCount);
            apply_livery_swatch(next);
            res.apply_custom_livery = true;
          } else {
            livery_preset_idx_ = right ? ((livery_preset_idx_ + 1) % kLiveryPresetCount)
                                       : ((livery_preset_idx_ + kLiveryPresetCount - 1) % kLiveryPresetCount);
          }
        } else if (nav == ShellNavInput::kConfirm) {
          if (livery_paint_row_ == 0) {
            apply_livery_finish((livery_finish_idx_ + 1) % kPaintFinishCount);
            res.apply_custom_livery = true;
          } else if (livery_paint_row_ == 1) {
            apply_livery_swatch(livery_swatch_idx_);
            res.apply_custom_livery = true;
          } else {
            load_livery_preset(livery_preset_idx_);
            res.apply_custom_livery = true;
          }
        }
      } else if (livery_tab_ == 1) {
        if (nav == ShellNavInput::kUp) {
          livery_vinyl_row_ = (livery_vinyl_row_ + kLiveryVinylRowCount - 1) % kLiveryVinylRowCount;
        } else if (nav == ShellNavInput::kDown) {
          livery_vinyl_row_ = (livery_vinyl_row_ + 1) % kLiveryVinylRowCount;
        } else if (nav == ShellNavInput::kLeft || nav == ShellNavInput::kRight) {
          const bool right = (nav == ShellNavInput::kRight);
          const float dir = right ? 1.0f : -1.0f;
          if (livery_vinyl_row_ == 0) {
            livery_shape_idx_ = right ? ((livery_shape_idx_ + 1) % kVinylShapeCount)
                                      : ((livery_shape_idx_ + kVinylShapeCount - 1) % kVinylShapeCount);
            status_banner_ = std::string("SHAPE: ") + kVinylShapes[livery_shape_idx_].full_name;
          } else if (livery_vinyl_row_ == 5) {
            livery_ink_idx_ = right ? ((livery_ink_idx_ + 1) % kVinylInkCount)
                                    : ((livery_ink_idx_ + kVinylInkCount - 1) % kVinylInkCount);
            if (!livery_doc_.layers.empty()) {
              const size_t idx = std::min(livery_layer_cursor_, livery_doc_.layers.size() - 1);
              livery_doc_.layers[idx].rgba = kVinylInks[livery_ink_idx_].rgba;
              res.apply_custom_livery = true;
            }
            status_banner_ = std::string("VINYL INK: ") + kVinylInks[livery_ink_idx_].name;
          } else if (livery_vinyl_row_ >= 1 && livery_vinyl_row_ <= 4) {
            if (!livery_doc_.layers.empty()) {
              auto& layer = livery_doc_.layers[std::min(livery_layer_cursor_, livery_doc_.layers.size() - 1)];
              if (livery_vinyl_row_ == 1) {
                layer.x = std::clamp(layer.x + dir * 0.05f, 0.0f, 1.0f);
              } else if (livery_vinyl_row_ == 2) {
                layer.y = std::clamp(layer.y + dir * 0.05f, 0.0f, 1.0f);
              } else if (livery_vinyl_row_ == 3) {
                layer.scale_x = std::clamp(layer.scale_x + dir * 0.05f, 0.05f, 0.95f);
                layer.scale_y = std::clamp(layer.scale_y + dir * 0.05f, 0.05f, 0.95f);
              } else if (livery_vinyl_row_ == 4) {
                layer.rotation_deg = wrap_deg_0_355(layer.rotation_deg + dir * 5.0f);
              }
              res.apply_custom_livery = true;
              status_banner_ = "TRANSFORM UPDATED - LIVE REBAKE";
            } else {
              status_banner_ = "STAMP A VINYL LAYER FIRST";
            }
          }
        } else if (nav == ShellNavInput::kConfirm) {
          if (livery_vinyl_row_ == 0 || livery_vinyl_row_ == 6) {
            if (stamp_new_vinyl_layer()) {
              res.apply_custom_livery = true;
            }
          } else if (livery_vinyl_row_ == 7) {
            if (mirror_active_vinyl_layer()) {
              res.apply_custom_livery = true;
            }
          } else if (livery_vinyl_row_ == 8) {
            if (delete_active_vinyl_layer()) {
              res.apply_custom_livery = true;
            }
          } else if (livery_vinyl_row_ == 9) {
            saved_livery_snapshot_ = export_livery_text();
            res.save_livery_file = true;
            res.save_requested = true;
            status_banner_ = "LIVERY DESIGN SAVED";
          } else if (livery_vinyl_row_ == 10) {
            res.load_livery_file = true;
            if (!saved_livery_snapshot_.empty() && import_livery_text(saved_livery_snapshot_)) {
              res.apply_custom_livery = true;
            } else {
              status_banner_ = "LOAD LIVERY FILE REQUESTED";
            }
          } else {
            res.apply_custom_livery = true;
            status_banner_ = "LIVERY REBAKED";
          }
        }
      } else {
        // Tab 2: LAYERS
        if (!livery_doc_.layers.empty()) {
          if (nav == ShellNavInput::kUp) {
            livery_layer_cursor_ =
                (livery_layer_cursor_ + livery_doc_.layers.size() - 1) % livery_doc_.layers.size();
          } else if (nav == ShellNavInput::kDown) {
            livery_layer_cursor_ = (livery_layer_cursor_ + 1) % livery_doc_.layers.size();
          } else if (nav == ShellNavInput::kLeft) {
            if (reorder_active_vinyl_layer(-1)) {
              res.apply_custom_livery = true;
            }
          } else if (nav == ShellNavInput::kRight) {
            if (reorder_active_vinyl_layer(+1)) {
              res.apply_custom_livery = true;
            }
          } else if (nav == ShellNavInput::kConfirm) {
            livery_tab_ = 1;
            livery_vinyl_row_ = 1;  // focus POS X transform on selected layer
          }
        }
      }
      break;
    }

    case ShellScreen::kPerks: {
      if (nav == ShellNavInput::kBack) {
        open(ShellScreen::kMainMenu);
        break;
      }
      const size_t idx = std::min<size_t>(perk_cursor_, kFh2PerkCount - 1u);
      size_t row = idx / 5u;
      size_t col = idx % 5u;
      if (nav == ShellNavInput::kUp) {
        row = (row + 4u) % 5u;
        perk_cursor_ = row * 5u + col;
      } else if (nav == ShellNavInput::kDown) {
        row = (row + 1u) % 5u;
        perk_cursor_ = row * 5u + col;
      } else if (nav == ShellNavInput::kLeft) {
        col = (col + 4u) % 5u;
        perk_cursor_ = row * 5u + col;
      } else if (nav == ShellNavInput::kRight) {
        col = (col + 1u) % 5u;
        perk_cursor_ = row * 5u + col;
      } else if (nav == ShellNavInput::kConfirm) {
        const ResolvedFh2Perk perk = resolve_fh2_perk_at(fh2_perks_, idx);
        if (fh2_perk_unlocked_id(context_.fh2_perks_mask, perk.id)) {
          status_banner_ = perk.title + " ALREADY UNLOCKED";
        } else if (!fh2_perk_adjacent_to_unlocked_grid(fh2_perks_, context_.fh2_perks_mask, idx)) {
          status_banner_ = "LOCKED - UNLOCK AN ADJACENT PERK FIRST";
        } else if (context_.fh2_skill_points < perk.cost_sp) {
          status_banner_ = "NEED " + std::to_string(perk.cost_sp) + " SP FOR " + perk.title;
        } else {
          if (perk.id >= 0 && perk.id < static_cast<int>(kFh2PerkCount)) {
            context_.fh2_perks_mask |= (1u << static_cast<uint32_t>(perk.id));
          }
          context_.fh2_skill_points -= perk.cost_sp;
          res.unlock_fh2_perk_id = perk.id;
          res.save_requested = true;
          status_banner_ = "UNLOCKED PERK: " + perk.title;
        }
      } else if (nav == ShellNavInput::kFilter || nav == ShellNavInput::kTabNext) {
        const bool open_wheelspin_screen = (nav == ShellNavInput::kFilter || !fh2_perks_.empty());
        if (context_.fh2_pending_wheelspins > 0) {
          --context_.fh2_pending_wheelspins;
          res.spin_fh2_wheelspin = true;
          res.save_requested = true;
          status_banner_ = "SPINNING HORIZON WHEELSPIN!";
          if (open_wheelspin_screen) {
            open(ShellScreen::kWheelspin);
          }
        } else {
          status_banner_ = "NO PENDING WHEELSPINS - LEVEL UP TO EARN SPINS";
        }
      }
      break;
    }

    case ShellScreen::kWheelspin: {
      if (nav == ShellNavInput::kBack) {
        open(ShellScreen::kPerks);
      } else if (nav == ShellNavInput::kConfirm) {
        if (context_.fh2_pending_wheelspins > 0) {
          --context_.fh2_pending_wheelspins;
          res.spin_fh2_wheelspin = true;
          res.save_requested = true;
          status_banner_ = "SPINNING HORIZON WHEELSPIN!";
        } else {
          open(ShellScreen::kPerks);
        }
      }
      break;
    }

    case ShellScreen::kStarterCar: {
      const auto& opts = effective_starter_options();
      if (nav == ShellNavInput::kBack) {
        open(ShellScreen::kMainMenu);
        break;
      }
      if (opts.empty()) break;
      if (nav == ShellNavInput::kLeft || nav == ShellNavInput::kUp || nav == ShellNavInput::kTabPrev) {
        starter_cursor_ = (starter_cursor_ + opts.size() - 1) % opts.size();
      } else if (nav == ShellNavInput::kRight || nav == ShellNavInput::kDown || nav == ShellNavInput::kTabNext) {
        starter_cursor_ = (starter_cursor_ + 1) % opts.size();
      } else if (nav == ShellNavInput::kConfirm) {
        const auto& opt = opts[std::min(starter_cursor_, opts.size() - 1)];
        res.starter_car_media = opt.media_name;
        status_banner_ = "STARTER CAR SELECTED: " + upper_ascii(opt.display_name);
        close();
      }
      break;
    }

    case ShellScreen::kHidden:
      break;
  }

  return res;
}

ShellStepResult MultiGameShell::handle_pointer(float px, float py, uint32_t fb_w, uint32_t fb_h, bool clicked) {
  ShellStepResult res{};
  if (screen_ == ShellScreen::kHidden || fb_w == 0 || fb_h == 0) return res;
  if (!std::isfinite(px) || !std::isfinite(py)) return res;

  // Match render(...) logical 1280x720 scaling identically.
  const float ui_scale = std::clamp(static_cast<float>(fb_h) / 720.0f, 1.0f, 3.0f);
  const float vw = static_cast<float>(fb_w) / ui_scale;
  const float vh = static_cast<float>(fb_h) / ui_scale;
  const float lx = px / ui_scale;
  const float ly = py / ui_scale;

  switch (screen_) {
    case ShellScreen::kMainMenu: {
      const size_t items_cnt = is_fh2() ? fh2_pause_tab_items(fh2_pause_tab_).second : 8u;
      const float rx0 = 20.0f;
      const float ry0 = 68.0f;
      const float rw = std::min(372.0f, vw * 0.31f);
      const float ry1 = vh - 48.0f;
      const float list_y0 = ry0 + 66.0f;
      const float avail_h = (ry1 - 44.0f) - list_y0;
      const float row_step = std::min(58.0f, avail_h / static_cast<float>(items_cnt));
      const float row_h = std::max(36.0f, row_step - 6.0f);

      for (size_t i = 0; i < items_cnt; ++i) {
        const float y0 = list_y0 + static_cast<float>(i) * row_step;
        const float y1 = y0 + row_h;
        if (point_in_rect(lx, ly, rx0 + 14.0f, y0, rx0 + rw - 14.0f, y1)) {
          main_cursor_ = i;
          if (clicked) return handle_input(ShellNavInput::kConfirm);
          return res;
        }
      }
      break;
    }

    case ShellScreen::kEventPicker: {
      const float rx0 = 20.0f;
      const float ry0 = 68.0f;
      const float rw = std::min(400.0f, vw * 0.33f);
      const float ry1 = vh - 48.0f;
      const size_t max_vis = 7;
      const float list_y0 = ry0 + 56.0f;
      const float row_step = 74.0f;
      const float row_h = 66.0f;
      const size_t total_rows = has_fh2_career_events() ? fh2_career_events_.size() : events_.size();
      const size_t win_start = (event_cursor_ >= max_vis) ? (event_cursor_ - max_vis + 1) : 0;

      for (size_t i = 0; i < max_vis && (win_start + i) < total_rows; ++i) {
        const float y0 = list_y0 + static_cast<float>(i) * row_step;
        const float y1 = y0 + row_h;
        if (y1 > ry1 - 12.0f) break;
        if (point_in_rect(lx, ly, rx0 + 14.0f, y0, rx0 + rw - 14.0f, y1)) {
          event_cursor_ = win_start + i;
          if (clicked) return handle_input(ShellNavInput::kConfirm);
          return res;
        }
      }

      // Right-hand Event Detail Card CTA button ("ENTER - PRE-RACE" / "[ENTER] LAUNCH EVENT").
      const float cw = std::min(290.0f, vw * 0.24f);
      const float cx0 = vw - 20.0f - cw;
      const float cy0 = 68.0f;
      const float ch = 338.0f;
      if (total_rows > 0 && cx0 > rx0 + rw + 80.0f &&
          point_in_rect(lx, ly, cx0 + 18.0f, cy0 + ch - 58.0f, cx0 + cw - 18.0f, cy0 + ch - 18.0f)) {
        if (clicked) return handle_input(ShellNavInput::kConfirm);
        return res;
      }

      // Optional FH2 Barn Find Claim CTA button beneath Event Detail Card.
      if (is_fh2() && !fh2_barn_finds_.empty() && cx0 > rx0 + rw + 80.0f) {
        const int claim_slot = first_claimable_barn_find_slot();
        if (claim_slot >= 0) {
          const float sy0 = cy0 + ch + 14.0f;
          const float sh = std::min(128.0f, std::max(96.0f, (vh - 48.0f) - sy0));
          if (sy0 + sh <= vh - 44.0f &&
              point_in_rect(lx, ly, cx0 + 18.0f, sy0 + sh - 42.0f, cx0 + cw - 18.0f, sy0 + sh - 12.0f)) {
            if (clicked) return handle_input(ShellNavInput::kTabNext);
            return res;
          }
        }
      }
      break;
    }

    case ShellScreen::kGarage: {
      const float rx0 = 20.0f;
      const float ry0 = 68.0f;
      const float rw = std::min(388.0f, vw * 0.32f);
      const float ry1 = vh - 48.0f;
      const float tab_y0 = ry0 + 14.0f;
      const float tab_h = 30.0f;
      const float tab_w = 0.5f * (rw - 36.0f);

      for (int t = 0; t < 2; ++t) {
        const float tx0 = rx0 + 14.0f + static_cast<float>(t) * (tab_w + 8.0f);
        if (point_in_rect(lx, ly, tx0, tab_y0, tx0 + tab_w, tab_y0 + tab_h)) {
          if (clicked && garage_tab_ != t) {
            garage_tab_ = t;
            garage_cursor_ = 0;
            clamp_cursors();
          }
          return res;
        }
      }

      // Manufacturer filter pill bar ("MAKE: ALL (< / >)") directly beneath tabs.
      const float filter_y0 = tab_y0 + tab_h + 6.0f;
      const float filter_h = 26.0f;
      if (point_in_rect(lx, ly, rx0 + 14.0f, filter_y0, rx0 + rw - 14.0f, filter_y0 + filter_h)) {
        if (clicked) {
          const float split_x = rx0 + 14.0f + 0.35f * (rw - 28.0f);
          cycle_garage_make_filter(lx < split_x ? -1 : +1);
        }
        return res;
      }

      const auto vis = visible_garage_indices();
      const float list_y0 = tab_y0 + tab_h + 40.0f;
      const size_t max_vis = 8;
      const float row_step = 60.0f;
      const float row_h = 54.0f;
      const size_t win_start = (garage_cursor_ >= max_vis) ? (garage_cursor_ - max_vis + 1) : 0;

      for (size_t i = 0; i < max_vis && (win_start + i) < vis.size(); ++i) {
        const float y0 = list_y0 + static_cast<float>(i) * row_step;
        const float y1 = y0 + row_h;
        if (y1 > ry1 - 10.0f) break;
        if (point_in_rect(lx, ly, rx0 + 14.0f, y0, rx0 + rw - 14.0f, y1)) {
          garage_cursor_ = win_start + i;
          if (clicked) return handle_input(ShellNavInput::kConfirm);
          return res;
        }
      }

      // Right-hand Car Spec Card Buy / Select CTA button.
      const float cw = std::min(292.0f, vw * 0.25f);
      const float cx0 = vw - 20.0f - cw;
      const float cy0 = 68.0f;
      const bool sel_has_thumb = !vis.empty() && cars_[vis[garage_cursor_]].has_thumb;
      const float ch = garage_detail_card_height(sel_has_thumb, is_fm4());
      const float by0 = cy0 + ch - 62.0f;
      const float by1 = cy0 + ch - 18.0f;
      if (!vis.empty() && cx0 > rx0 + rw + 100.0f &&
          point_in_rect(lx, ly, cx0 + 18.0f, by0, cx0 + cw - 18.0f, by1)) {
        if (clicked) return handle_input(ShellNavInput::kConfirm);
        return res;
      }
      if (is_fh2() && !vis.empty() && cx0 > rx0 + rw + 100.0f) {
        const float sh_y0 = cy0 + ch + 10.0f;
        const float sh_h = 34.0f;
        if (sh_y0 + sh_h <= vh - 46.0f && point_in_rect(lx, ly, cx0, sh_y0, cx0 + cw, sh_y0 + sh_h)) {
          if (clicked) {
            res.open_fh2_showroom = true;
            status_banner_ = "LAUNCHING HORIZON AUTOSHOW TURNTABLE";
            close();
          }
          return res;
        }
        const int claim_slot = first_claimable_barn_find_slot();
        if (claim_slot >= 0) {
          const float bf_y0 = sh_y0 + sh_h + 10.0f;
          const float bf_h = 54.0f;
          if (bf_y0 + bf_h <= vh - 46.0f && point_in_rect(lx, ly, cx0, bf_y0, cx0 + cw, bf_y0 + bf_h)) {
            if (clicked) {
              auto& barn = fh2_barn_finds_[static_cast<size_t>(claim_slot)];
              barn.claimed = true;
              res.claim_barn_find_idx = barn.index;
              res.save_requested = true;
              status_banner_ = "CLAIMED BARN FIND: " + upper_ascii(barn.name);
            }
            return res;
          }
        }
      }
      break;
    }

    case ShellScreen::kUpgradeTuning: {
      const float rx0 = 20.0f;
      const float ry0 = 68.0f;
      const float rw = std::min(404.0f, vw * 0.34f);
      const float ry1 = vh - 48.0f;
      const float tab_y0 = ry0 + 14.0f;
      const float tab_h = 30.0f;
      const float tab_w = 0.5f * (rw - 36.0f);

      for (int t = 0; t < 2; ++t) {
        const float tx0 = rx0 + 14.0f + static_cast<float>(t) * (tab_w + 8.0f);
        if (point_in_rect(lx, ly, tx0, tab_y0, tx0 + tab_w, tab_y0 + tab_h)) {
          if (clicked) {
            upgrade_tab_ = t;
          }
          return res;
        }
      }

      const float list_y0 = tab_y0 + tab_h + 18.0f;
      if (upgrade_tab_ == 0) {
        constexpr size_t kVisibleUpgradeRows = 8;
        const size_t scroll_offset =
            (upgrade_cursor_ >= kVisibleUpgradeRows) ? (upgrade_cursor_ - kVisibleUpgradeRows + 1) : 0;
        const float row_step = 65.0f;
        const float row_h = 58.0f;
        for (size_t v = 0; v < kVisibleUpgradeRows && (scroll_offset + v) < kUpgradeCategoryCount; ++v) {
          const size_t c = scroll_offset + v;
          const float y0 = list_y0 + static_cast<float>(v) * row_step;
          const float y1 = y0 + row_h;
          if (y1 > ry1 - 8.0f) break;
          if (point_in_rect(lx, ly, rx0 + 14.0f, y0, rx0 + rw - 14.0f, y1)) {
            upgrade_cursor_ = c;
            if (clicked) return handle_input(ShellNavInput::kConfirm);
            return res;
          }
        }
      } else {
        constexpr size_t kVisibleTuningRows = 7;
        const size_t scroll_offset =
            (tuning_cursor_ >= kVisibleTuningRows) ? (tuning_cursor_ - kVisibleTuningRows + 1) : 0;
        const float row_step = 73.0f;
        const float row_h = 65.0f;
        const float sx0 = rx0 + 26.0f;
        const float sx1 = rx0 + rw - 24.0f;
        for (size_t v = 0; v < kVisibleTuningRows && (scroll_offset + v) < kTuningSliderCount; ++v) {
          const size_t i = scroll_offset + v;
          const float y0 = list_y0 + static_cast<float>(v) * row_step;
          const float y1 = y0 + row_h;
          if (y1 > ry1 - 8.0f) break;
          if (point_in_rect(lx, ly, rx0 + 14.0f, y0, rx0 + rw - 14.0f, y1)) {
            tuning_cursor_ = i;
            if (clicked) {
              const double t = static_cast<double>(std::clamp((lx - sx0) / std::max(1.0f, sx1 - sx0), 0.0f, 1.0f));
              switch (i) {
                case 0:
                  tuning_.tyre_psi_front = quantize_slider(15.0, 55.0, 0.5, t);
                  break;
                case 1:
                  tuning_.tyre_psi_rear = quantize_slider(15.0, 55.0, 0.5, t);
                  break;
                case 2:
                  tuning_.final_drive = quantize_slider(2.20, 6.10, 0.05, t);
                  break;
                case 3:
                  tuning_.downforce_front_n = quantize_slider(100.0, 1800.0, 25.0, t);
                  break;
                case 4:
                  tuning_.downforce_rear_n = quantize_slider(150.0, 2400.0, 25.0, t);
                  break;
                case 5:
                  tuning_.brake_balance_front = quantize_slider(0.30, 0.75, 0.02, t);
                  break;
                case 6:
                  tuning_.diff_accel_rear = quantize_slider(0.00, 1.00, 0.05, t);
                  break;
                case 7:
                  tuning_.camber_front_deg = quantize_slider(-5.0, 5.0, 0.1, t);
                  break;
                case 8:
                  tuning_.camber_rear_deg = quantize_slider(-5.0, 5.0, 0.1, t);
                  break;
                case 9:
                  tuning_.arb_front = quantize_slider(1.0, 65.0, 1.0, t);
                  break;
                case 10:
                  tuning_.arb_rear = quantize_slider(1.0, 65.0, 1.0, t);
                  break;
                case 11:
                  tuning_.spring_front_n_per_mm = quantize_slider(40.0, 260.0, 5.0, t);
                  break;
                case 12:
                  tuning_.spring_rear_n_per_mm = quantize_slider(40.0, 260.0, 5.0, t);
                  break;
                case 13:
                  tuning_.ride_height_front_m = quantize_slider(-0.06, 0.06, 0.005, t);
                  break;
                case 14:
                  tuning_.diff_decel_rear = quantize_slider(0.00, 1.00, 0.05, t);
                  break;
                case 15:
                  tuning_.diff_center_split = quantize_slider(0.00, 1.00, 0.05, t);
                  break;
                default:
                  break;
              }
              dirty_physics_rebuild_ = true;
              res.apply_tuning = true;
              res.dirty_physics_rebuild = true;
              status_banner_ = "LIVE TUNING UPDATED";
            }
            return res;
          }
        }
      }

      // Right-hand Performance Card action CTA button ("ENTER - BUY & INSTALL" / "ENTER - SAVE & APPLY").
      const float cw = std::min(300.0f, vw * 0.25f);
      const float cx0 = vw - 20.0f - cw;
      const float cy0 = 68.0f;
      const float ch = 472.0f;
      const float by0 = cy0 + ch - 58.0f;
      const float by1 = cy0 + ch - 18.0f;
      if (cx0 > rx0 + rw + 80.0f && point_in_rect(lx, ly, cx0 + 18.0f, by0, cx0 + cw - 18.0f, by1)) {
        if (clicked) return handle_input(ShellNavInput::kConfirm);
        return res;
      }
      break;
    }

    case ShellScreen::kPreRace: {
      const float mw = std::min(808.0f, vw - 48.0f);
      const float mh = std::min(556.0f, vh - 120.0f);
      const float mx0 = 0.5f * (vw - mw);
      const float my0 = 0.5f * (vh - mh) + 10.0f;
      const float my1 = my0 + mh;
      const float hdr_h = 64.0f;
      const float body_y0 = my0 + hdr_h + 18.0f;
      const float body_y1 = my1 - 18.0f;
      const float col_gap = 28.0f;
      const float col_w = 0.5f * (mw - 44.0f - col_gap);
      const float lx0 = mx0 + 22.0f;
      const float rx0 = lx0 + col_w + col_gap;

      // Pre-Race right-column tabs: ASSISTS (0) | DIFFICULTY (1) at header line [body_y0 - 2 .. body_y0 + 20].
      const float ptab_w = 0.5f * (col_w - 6.0f);
      for (int pt = 0; pt < 2; ++pt) {
        const float tx0 = rx0 + static_cast<float>(pt) * (ptab_w + 6.0f);
        if (point_in_rect(lx, ly, tx0, body_y0 - 2.0f, tx0 + ptab_w, body_y0 + 20.0f)) {
          if (clicked) set_prerace_tab(pt);
          return res;
        }
      }

      const float a_y0 = body_y0 + 26.0f;
      if (prerace_tab_ == 0) {
        const float a_step = 56.0f;
        const float a_h = 48.0f;
        for (size_t i = 0; i < 4; ++i) {
          const float y0 = a_y0 + static_cast<float>(i) * a_step;
          if (point_in_rect(lx, ly, rx0, y0, rx0 + col_w, y0 + a_h)) {
            prerace_cursor_ = i;
            if (clicked) return handle_input(ShellNavInput::kConfirm);
            return res;
          }
        }
      } else {
        const float a_step = 48.0f;
        const float a_h = 42.0f;
        for (size_t i = 0; i < 5; ++i) {
          const float y0 = a_y0 + static_cast<float>(i) * a_step;
          if (point_in_rect(lx, ly, rx0, y0, rx0 + col_w, y0 + a_h)) {
            prerace_cursor_ = i;
            if (clicked) return handle_input(ShellNavInput::kConfirm);
            return res;
          }
        }
      }

      const float btn_h = 68.0f;
      const float btn_y0 = body_y1 - btn_h;
      if (point_in_rect(lx, ly, rx0, btn_y0, rx0 + col_w, body_y1)) {
        prerace_cursor_ = (prerace_tab_ == 0) ? 4u : 5u;
        if (clicked) return handle_input(ShellNavInput::kConfirm);
        return res;
      }
      break;
    }

    case ShellScreen::kPostRace: {
      const float mw = std::min(840.0f, vw - 48.0f);
      const float mh = std::min(568.0f, vh - 116.0f);
      const float mx0 = 0.5f * (vw - mw);
      const float my0 = 0.5f * (vh - mh) + 10.0f;
      const float my1 = my0 + mh;
      const float body_y1 = my1 - 18.0f;
      const float col_gap = 26.0f;
      const float left_w = (mw - 44.0f - col_gap) * 0.52f;
      const float right_w = (mw - 44.0f - col_gap) - left_w;
      const float lx0 = mx0 + 22.0f;
      const float rx0 = lx0 + left_w + col_gap;
      const float btn_h = 64.0f;
      const float btn_y0 = body_y1 - btn_h;

      if (point_in_rect(lx, ly, rx0, btn_y0, rx0 + right_w, body_y1)) {
        if (clicked) return handle_input(ShellNavInput::kConfirm);
        return res;
      }
      break;
    }

    case ShellScreen::kLiveryEditor: {
      const LiveryEditorLayout L = compute_livery_layout(vw, vh);

      // Top 3 tabs: PAINT (0), VINYLS (1), LAYERS (2).
      for (int t = 0; t < 3; ++t) {
        const float tx0 = L.inner_x0 + static_cast<float>(t) * (L.tab_w + L.tab_gap);
        if (point_in_rect(lx, ly, tx0, L.tab_y0, tx0 + L.tab_w, L.tab_y0 + L.tab_h)) {
          if (clicked) {
            livery_tab_ = t;
            clamp_cursors();
          }
          return res;
        }
      }

      if (livery_tab_ == 0) {
        // Tab 0: PAINT — 5 Finish buttons (3 top, 2 bottom).
        for (size_t i = 0; i < kPaintFinishCount; ++i) {
          float fx0 = 0.0f;
          float fy0 = 0.0f;
          float fw = 0.0f;
          if (i < 3) {
            fw = (L.inner_w - 2.0f * L.finish_gap) / 3.0f;
            fx0 = L.inner_x0 + static_cast<float>(i) * (fw + L.finish_gap);
            fy0 = L.finish_y0;
          } else {
            fw = (L.inner_w - L.finish_gap) / 2.0f;
            fx0 = L.inner_x0 + static_cast<float>(i - 3) * (fw + L.finish_gap);
            fy0 = L.finish_y0 + L.finish_h + L.finish_gap;
          }
          if (point_in_rect(lx, ly, fx0, fy0, fx0 + fw, fy0 + L.finish_h)) {
            livery_paint_row_ = 0;
            if (clicked) {
              apply_livery_finish(i);
              res.apply_custom_livery = true;
            }
            return res;
          }
        }

        // 10 Curated Paint Color Swatches (2 rows x 5 cols).
        const float sw_w = (L.inner_w - 4.0f * L.swatch_gap) / 5.0f;
        for (size_t i = 0; i < kPaintSwatchCount; ++i) {
          const size_t row = i / 5;
          const size_t col = i % 5;
          const float sx0 = L.inner_x0 + static_cast<float>(col) * (sw_w + L.swatch_gap);
          const float sy0 = L.swatch_y0 + static_cast<float>(row) * (L.swatch_cell_h + L.swatch_gap);
          if (point_in_rect(lx, ly, sx0, sy0, sx0 + sw_w, sy0 + L.swatch_cell_h)) {
            livery_paint_row_ = 1;
            if (clicked) {
              apply_livery_swatch(i);
              res.apply_custom_livery = true;
            }
            return res;
          }
        }

        // 4 Quick Preset Loader cards (2x2).
        const float pw = (L.inner_w - L.preset_gap) / 2.0f;
        for (size_t i = 0; i < kLiveryPresetCount; ++i) {
          const size_t row = i / 2;
          const size_t col = i % 2;
          const float px0 = L.inner_x0 + static_cast<float>(col) * (pw + L.preset_gap);
          const float py0 = L.preset_y0 + static_cast<float>(row) * (L.preset_h + L.preset_gap);
          if (point_in_rect(lx, ly, px0, py0, px0 + pw, py0 + L.preset_h)) {
            livery_paint_row_ = 2;
            livery_preset_idx_ = i;
            if (clicked) {
              load_livery_preset(i);
              res.apply_custom_livery = true;
            }
            return res;
          }
        }
      } else if (livery_tab_ == 1) {
        // Tab 1: VINYLS — 8 stampable shape buttons (2 rows x 4 cols).
        const float sh_w = (L.inner_w - 3.0f * L.shape_gap) / 4.0f;
        for (size_t i = 0; i < kVinylShapeCount; ++i) {
          const size_t row = i / 4;
          const size_t col = i % 4;
          const float sx0 = L.inner_x0 + static_cast<float>(col) * (sh_w + L.shape_gap);
          const float sy0 = L.shape_y0 + static_cast<float>(row) * (L.shape_h + L.shape_gap);
          if (point_in_rect(lx, ly, sx0, sy0, sx0 + sh_w, sy0 + L.shape_h)) {
            livery_vinyl_row_ = 0;
            if (clicked) {
              livery_shape_idx_ = i;
              status_banner_ = std::string("SHAPE: ") + kVinylShapes[i].full_name;
            }
            return res;
          }
        }

        // 4 Transform sliders: POS X, POS Y, SCALE, ROTATION.
        for (size_t s = 0; s < 4; ++s) {
          const float sy0 = L.slider_y0 + static_cast<float>(s) * L.slider_step;
          const float sy1 = sy0 + L.slider_h;
          if (point_in_rect(lx, ly, L.inner_x0, sy0, L.inner_x0 + L.inner_w, sy1)) {
            livery_vinyl_row_ = 1 + s;
            if (clicked) {
              const double t = static_cast<double>(
                  std::clamp((lx - L.slider_track_x0) / std::max(1.0f, L.slider_track_x1 - L.slider_track_x0), 0.0f,
                             1.0f));
              if (!livery_doc_.layers.empty()) {
                auto& layer = livery_doc_.layers[std::min(livery_layer_cursor_, livery_doc_.layers.size() - 1)];
                if (s == 0) {
                  layer.x = static_cast<float>(quantize_slider(0.0, 1.0, 0.05, t));
                } else if (s == 1) {
                  layer.y = static_cast<float>(quantize_slider(0.0, 1.0, 0.05, t));
                } else if (s == 2) {
                  const float sc = static_cast<float>(quantize_slider(0.05, 0.95, 0.05, t));
                  layer.scale_x = sc;
                  layer.scale_y = sc;
                } else if (s == 3) {
                  layer.rotation_deg = static_cast<float>(quantize_slider(0.0, 355.0, 5.0, t));
                }
                res.apply_custom_livery = true;
                status_banner_ = "TRANSFORM UPDATED - LIVE REBAKE";
              } else {
                status_banner_ = "STAMP A VINYL LAYER FIRST";
              }
            }
            return res;
          }
        }

        // 8 Vinyl ink swatches (1 row x 8 cols).
        const float iw = (L.inner_w - 7.0f * L.ink_gap) / 8.0f;
        for (size_t i = 0; i < kVinylInkCount; ++i) {
          const float ix0 = L.inner_x0 + static_cast<float>(i) * (iw + L.ink_gap);
          if (point_in_rect(lx, ly, ix0, L.ink_y0, ix0 + iw, L.ink_y0 + L.ink_h)) {
            livery_vinyl_row_ = 5;
            if (clicked) {
              livery_ink_idx_ = i;
              if (!livery_doc_.layers.empty()) {
                const size_t idx = std::min(livery_layer_cursor_, livery_doc_.layers.size() - 1);
                livery_doc_.layers[idx].rgba = kVinylInks[i].rgba;
                res.apply_custom_livery = true;
              }
              status_banner_ = std::string("VINYL INK: ") + kVinylInks[i].name;
            }
            return res;
          }
        }

        // Action buttons: STAMP NEW LAYER, MIRROR L <-> R, DELETE LAYER, SAVE DESIGN, LOAD DESIGN.
        if (point_in_rect(lx, ly, L.inner_x0, L.vbtn_stamp_y0, L.inner_x0 + L.inner_w,
                          L.vbtn_stamp_y0 + L.vbtn_stamp_h)) {
          livery_vinyl_row_ = 6;
          if (clicked && stamp_new_vinyl_layer()) {
            res.apply_custom_livery = true;
          }
          return res;
        }
        const float hb = 0.5f * (L.inner_w - L.vbtn_gap);
        if (point_in_rect(lx, ly, L.inner_x0, L.vbtn_row2_y0, L.inner_x0 + hb, L.vbtn_row2_y0 + L.vbtn_row2_h)) {
          livery_vinyl_row_ = 7;
          if (clicked && mirror_active_vinyl_layer()) {
            res.apply_custom_livery = true;
          }
          return res;
        }
        if (point_in_rect(lx, ly, L.inner_x0 + hb + L.vbtn_gap, L.vbtn_row2_y0, L.inner_x0 + L.inner_w,
                          L.vbtn_row2_y0 + L.vbtn_row2_h)) {
          livery_vinyl_row_ = 8;
          if (clicked && delete_active_vinyl_layer()) {
            res.apply_custom_livery = true;
          }
          return res;
        }
        if (point_in_rect(lx, ly, L.inner_x0, L.vbtn_row3_y0, L.inner_x0 + hb, L.vbtn_row3_y0 + L.vbtn_row3_h)) {
          livery_vinyl_row_ = 9;
          if (clicked) {
            saved_livery_snapshot_ = export_livery_text();
            res.save_livery_file = true;
            res.save_requested = true;
            status_banner_ = "LIVERY DESIGN SAVED";
          }
          return res;
        }
        if (point_in_rect(lx, ly, L.inner_x0 + hb + L.vbtn_gap, L.vbtn_row3_y0, L.inner_x0 + L.inner_w,
                          L.vbtn_row3_y0 + L.vbtn_row3_h)) {
          livery_vinyl_row_ = 10;
          if (clicked) {
            res.load_livery_file = true;
            if (!saved_livery_snapshot_.empty() && import_livery_text(saved_livery_snapshot_)) {
              res.apply_custom_livery = true;
            } else {
              status_banner_ = "LOAD LIVERY FILE REQUESTED";
            }
          }
          return res;
        }
      } else {
        // Tab 2: LAYERS — scrollable stack + 4 action bar buttons.
        const size_t win_start =
            (livery_layer_cursor_ >= L.layer_max_vis) ? (livery_layer_cursor_ - L.layer_max_vis + 1) : 0;
        for (size_t i = 0; i < L.layer_max_vis && (win_start + i) < livery_doc_.layers.size(); ++i) {
          const float y0 = L.layer_list_y0 + static_cast<float>(i) * L.layer_row_step;
          const float y1 = y0 + L.layer_row_h;
          if (y1 > L.layer_bar_y0 - 6.0f) break;
          if (point_in_rect(lx, ly, L.inner_x0, y0, L.inner_x0 + L.inner_w, y1)) {
            livery_layer_cursor_ = win_start + i;
            if (clicked) {
              livery_tab_ = 1;
              livery_vinyl_row_ = 1;
            }
            return res;
          }
        }

        const float bw = (L.inner_w - 3.0f * L.layer_bar_gap) / 4.0f;
        for (int b = 0; b < 4; ++b) {
          const float bx0 = L.inner_x0 + static_cast<float>(b) * (bw + L.layer_bar_gap);
          if (point_in_rect(lx, ly, bx0, L.layer_bar_y0, bx0 + bw, L.layer_bar_y0 + L.layer_bar_h)) {
            if (clicked) {
              if (b == 0 && reorder_active_vinyl_layer(-1)) {
                res.apply_custom_livery = true;
              } else if (b == 1 && reorder_active_vinyl_layer(+1)) {
                res.apply_custom_livery = true;
              } else if (b == 2 && mirror_active_vinyl_layer()) {
                res.apply_custom_livery = true;
              } else if (b == 3 && delete_active_vinyl_layer()) {
                res.apply_custom_livery = true;
              }
            }
            return res;
          }
        }
      }

      // Right-hand Live Finish & Layer Summary CTA buttons.
      if (L.show_right_card) {
        if (point_in_rect(lx, ly, L.cx0 + 18.0f, L.rcta_apply_y0, L.cx0 + L.cw - 18.0f,
                          L.rcta_apply_y0 + L.rcta_apply_h)) {
          if (clicked) {
            res.apply_custom_livery = true;
            status_banner_ = "CUSTOM LIVERY REBAKED";
          }
          return res;
        }
        const float sub_w = 0.5f * (L.cw - 36.0f - 8.0f);
        if (point_in_rect(lx, ly, L.cx0 + 18.0f, L.rcta_sub_y0, L.cx0 + 18.0f + sub_w,
                          L.rcta_sub_y0 + L.rcta_sub_h)) {
          if (clicked && mirror_active_vinyl_layer()) {
            res.apply_custom_livery = true;
          }
          return res;
        }
        if (point_in_rect(lx, ly, L.cx0 + 18.0f + sub_w + 8.0f, L.rcta_sub_y0, L.cx0 + L.cw - 18.0f,
                          L.rcta_sub_y0 + L.rcta_sub_h)) {
          if (clicked) {
            saved_livery_snapshot_ = export_livery_text();
            res.save_livery_file = true;
            res.save_requested = true;
            status_banner_ = "LIVERY DESIGN SAVED";
          }
          return res;
        }
      }
      break;
    }

    case ShellScreen::kPerks: {
      const PerksLayout L = compute_perks_layout(vw, vh);

      // Hit-test all 25 tiles in the 5x5 FH2 Perks grid.
      for (size_t idx = 0; idx < kFh2PerkCount; ++idx) {
        const size_t r = idx / 5u;
        const size_t c = idx % 5u;
        const float tx0 = L.grid_x0 + static_cast<float>(c) * (L.tile_w + L.tile_gap);
        const float ty0 = L.grid_y0 + static_cast<float>(r) * (L.tile_h + L.tile_gap);
        if (point_in_rect(lx, ly, tx0, ty0, tx0 + L.tile_w, ty0 + L.tile_h)) {
          perk_cursor_ = idx;
          if (clicked) return handle_input(ShellNavInput::kConfirm);
          return res;
        }
      }

      // Right-hand UNLOCK PERK CTA button.
      if (point_in_rect(lx, ly, L.cx0 + 18.0f, L.unlock_btn_y0, L.cx0 + L.cw - 18.0f,
                        L.unlock_btn_y0 + L.unlock_btn_h)) {
        if (clicked) return handle_input(ShellNavInput::kConfirm);
        return res;
      }

      // Right-hand SPIN WHEELSPIN CTA button.
      if (point_in_rect(lx, ly, L.cx0 + 18.0f, L.spin_btn_y0, L.cx0 + L.cw - 18.0f,
                        L.spin_btn_y0 + L.spin_btn_h)) {
        if (clicked) return handle_input(ShellNavInput::kTabNext);
        return res;
      }
      break;
    }

    case ShellScreen::kStarterCar: {
      const auto& opts = effective_starter_options();
      if (opts.empty()) break;
      const StarterCarLayout L = compute_starter_car_layout(vw, vh, opts.size());
      const size_t win_start =
          (opts.size() > L.visible_cards && starter_cursor_ >= L.visible_cards)
              ? (starter_cursor_ - L.visible_cards + 1u)
              : 0u;
      for (size_t i = 0; i < L.visible_cards && (win_start + i) < opts.size(); ++i) {
        const float cx0 = L.cards_x0 + static_cast<float>(i) * (L.card_w + L.card_gap);
        if (point_in_rect(lx, ly, cx0, L.cards_y0, cx0 + L.card_w, L.cards_y0 + L.card_h)) {
          starter_cursor_ = win_start + i;
          if (clicked) return handle_input(ShellNavInput::kConfirm);
          return res;
        }
      }
      break;
    }

    case ShellScreen::kWheelspin: {
      const float mw = std::min(680.0f, vw - 64.0f);
      const float mh = std::min(420.0f, vh - 128.0f);
      const float mx0 = 0.5f * (vw - mw);
      const float my0 = 0.5f * (vh - mh) + 8.0f;
      const float btn_h = 56.0f;
      const float btn_y0 = my0 + mh - 20.0f - btn_h;
      if (point_in_rect(lx, ly, mx0 + 40.0f, btn_y0, mx0 + mw - 40.0f, btn_y0 + btn_h)) {
        if (clicked) return handle_input(ShellNavInput::kConfirm);
        return res;
      }
      break;
    }

    case ShellScreen::kHidden:
      break;
  }

  return res;
}

// ===========================================================================
// Rendering (Logical 1280x720 scaled uniformly via ui::List::scale_from)
// ===========================================================================

void MultiGameShell::render(ui::List& out_ui, uint32_t fb_w, uint32_t fb_h, std::string_view track_label,
                            std::string_view active_car_label) const {
  if (screen_ == ShellScreen::kHidden || fb_w == 0 || fb_h == 0) return;

  const float ui_scale = std::clamp(static_cast<float>(fb_h) / 720.0f, 1.0f, 3.0f);
  const float vw = static_cast<float>(fb_w) / ui_scale;
  const float vh = static_cast<float>(fb_h) / ui_scale;
  const size_t start_idx = out_ui.items().size();

  render_header_and_footer(out_ui, vw, vh, track_label, active_car_label);

  switch (screen_) {
    case ShellScreen::kMainMenu:
      render_main_menu(out_ui, vw, vh, active_car_label);
      break;
    case ShellScreen::kEventPicker:
      render_event_picker(out_ui, vw, vh);
      break;
    case ShellScreen::kGarage:
      render_garage(out_ui, vw, vh);
      break;
    case ShellScreen::kUpgradeTuning:
      render_upgrade_tuning(out_ui, vw, vh);
      break;
    case ShellScreen::kPreRace:
      render_pre_race(out_ui, vw, vh, track_label);
      break;
    case ShellScreen::kPostRace:
      render_post_race(out_ui, vw, vh);
      break;
    case ShellScreen::kLiveryEditor:
      render_livery_editor(out_ui, vw, vh);
      break;
    case ShellScreen::kPerks:
      render_perks(out_ui, vw, vh);
      break;
    case ShellScreen::kStarterCar:
      render_starter_car(out_ui, vw, vh);
      break;
    case ShellScreen::kWheelspin: {
      const uint32_t accent = accent_color();
      const uint32_t magenta = ui::rgba(232, 48, 128, 255);
      const uint32_t gold = ui::rgba(248, 186, 42, 255);
      const float mw = std::min(680.0f, vw - 64.0f);
      const float mh = std::min(420.0f, vh - 128.0f);
      const float mx0 = 0.5f * (vw - mw);
      const float my0 = 0.5f * (vh - mh) + 8.0f;
      const float cx = mx0 + 0.5f * mw;

      out_ui.shadow(mx0, my0, mx0 + mw, my0 + mh, ui::rgba(0, 0, 0, 165), 10.0f, 10.0f);
      out_ui.rect(mx0, my0, mx0 + mw, my0 + mh, card_bg_top(), 10.0f, card_bg_bottom());
      out_ui.frame(mx0, my0, mx0 + mw, my0 + mh, card_border_color(), 1.2f, 10.0f);
      out_ui.rect(mx0 + 10.0f, my0, mx0 + mw - 10.0f, my0 + 4.0f, magenta, 2.0f, gold);

      ui::TextStyle hdr{};
      hdr.size = 20.0f;
      hdr.color = gold;
      hdr.align = ui::Align::kCenter;
      hdr.font = ui::Font::kE;
      draw_fitted_text(out_ui, cx, my0 + 24.0f, "HORIZON WHEELSPIN", hdr, mw - 48.0f, 12.0f);

      const int pending_ws = std::max(0, context_.fh2_pending_wheelspins);
      char pbuf[64];
      std::snprintf(pbuf, sizeof(pbuf), "PENDING SPINS: %d", pending_ws);
      ui::TextStyle pst{};
      pst.size = 11.0f;
      pst.color = ui::rgba(206, 222, 240, 240);
      pst.align = ui::Align::kCenter;
      pst.font = ui::Font::kD;
      draw_fitted_text(out_ui, cx, my0 + 58.0f, pbuf, pst, mw - 48.0f, 8.5f);

      // 3-slot prize reel preview.
      const float slot_y0 = my0 + 100.0f;
      const float slot_h = 104.0f;
      const float slot_gap = 14.0f;
      const float slot_w = (mw - 80.0f - 2.0f * slot_gap) / 3.0f;
      static constexpr std::array<const char*, 3> kWsTitles = {"50,000 CR", "HORIZON SUPERCAR", "100,000 CR"};
      static constexpr std::array<const char*, 3> kWsTags = {"CREDITS", "FEATURED PRIZE", "JACKPOT"};
      const std::array<uint32_t, 3> slot_cols = {ui::rgba(36, 180, 224, 220), magenta, accent};
      for (size_t s = 0; s < 3u; ++s) {
        const float sx0 = mx0 + 40.0f + static_cast<float>(s) * (slot_w + slot_gap);
        out_ui.rect(sx0, slot_y0, sx0 + slot_w, slot_y0 + slot_h, ui::rgba(20, 28, 42, 238), 6.0f);
        out_ui.rect(sx0, slot_y0, sx0 + slot_w, slot_y0 + 4.0f, slot_cols[s], 2.0f);
        out_ui.frame(sx0, slot_y0, sx0 + slot_w, slot_y0 + slot_h, ui::fade(slot_cols[s], 0.80), 1.2f, 6.0f);

        ui::TextStyle st1{};
        st1.size = 12.0f;
        st1.color = ui::rgba(252, 254, 255, 255);
        st1.align = ui::Align::kCenter;
        st1.font = ui::Font::kE;
        draw_fitted_text(out_ui, sx0 + 0.5f * slot_w, slot_y0 + 34.0f, kWsTitles[s], st1, slot_w - 16.0f, 8.5f);

        ui::TextStyle st2{};
        st2.size = 8.5f;
        st2.color = ui::rgba(176, 196, 218, 235);
        st2.align = ui::Align::kCenter;
        st2.font = ui::Font::kB;
        draw_fitted_text(out_ui, sx0 + 0.5f * slot_w, slot_y0 + 62.0f, kWsTags[s], st2, slot_w - 16.0f, 7.0f);
      }

      // Last prize banner.
      const float prize_y0 = slot_y0 + slot_h + 24.0f;
      const float prize_h = 68.0f;
      out_ui.rect(mx0 + 40.0f, prize_y0, mx0 + mw - 40.0f, prize_y0 + prize_h, ui::rgba(18, 24, 36, 238), 6.0f);
      out_ui.frame(mx0 + 40.0f, prize_y0, mx0 + mw - 40.0f, prize_y0 + prize_h, ui::fade(gold, 0.55), 1.0f, 6.0f);
      ui::TextStyle lhdr{};
      lhdr.size = 8.8f;
      lhdr.color = ui::rgba(162, 182, 206, 235);
      lhdr.align = ui::Align::kCenter;
      lhdr.font = ui::Font::kB;
      draw_fitted_text(out_ui, cx, prize_y0 + 12.0f, "LAST WHEELSPIN REWARD", lhdr, mw - 104.0f, 7.2f);
      const std::string last_prize = context_.fh2_last_wheelspin_label.empty()
                                         ? std::string("PRESS ENTER TO SPIN FOR CREDITS & CARS")
                                         : upper_ascii(context_.fh2_last_wheelspin_label);
      ui::TextStyle lval{};
      lval.size = 14.0f;
      lval.color = context_.fh2_last_wheelspin_label.empty() ? ui::rgba(220, 232, 246, 245) : gold;
      lval.align = ui::Align::kCenter;
      lval.font = ui::Font::kE;
      draw_fitted_text(out_ui, cx, prize_y0 + 34.0f, last_prize, lval, mw - 104.0f, 9.0f);

      // Action CTA button.
      const float btn_h = 56.0f;
      const float btn_y0 = my0 + mh - 20.0f - btn_h;
      if (pending_ws > 0) {
        out_ui.rect(mx0 + 40.0f, btn_y0, mx0 + mw - 40.0f, btn_y0 + btn_h, magenta, 6.0f, gold);
        out_ui.frame(mx0 + 40.0f, btn_y0, mx0 + mw - 40.0f, btn_y0 + btn_h, ui::rgba(255, 246, 214, 235), 1.6f, 6.0f);
      } else {
        out_ui.rect(mx0 + 40.0f, btn_y0, mx0 + mw - 40.0f, btn_y0 + btn_h, accent, 6.0f);
        out_ui.frame(mx0 + 40.0f, btn_y0, mx0 + mw - 40.0f, btn_y0 + btn_h, ui::rgba(255, 255, 255, 165), 1.2f, 6.0f);
      }
      ui::TextStyle bst{};
      bst.size = 13.5f;
      bst.color = ui::rgba(255, 255, 255, 255);
      bst.align = ui::Align::kCenter;
      bst.font = ui::Font::kE;
      draw_fitted_text(out_ui, cx, btn_y0 + 20.0f,
                       pending_ws > 0 ? "[ENTER] SPIN HORIZON WHEELSPIN" : "[ENTER] RETURN TO PERKS", bst,
                       mw - 104.0f, 9.5f);
      break;
    }
    case ShellScreen::kHidden:
      break;
  }

  out_ui.scale_from(start_idx, ui_scale);
}

void MultiGameShell::render_countdown_overlay(ui::List& out_ui, uint32_t fb_w, uint32_t fb_h, std::string_view label,
                                              float progress_01, uint32_t accent) const {
  if (label.empty() || fb_w == 0 || fb_h == 0) return;

  const float ui_scale = std::clamp(static_cast<float>(fb_h) / 720.0f, 1.0f, 3.0f);
  const float vw = static_cast<float>(fb_w) / ui_scale;
  const size_t start_idx = out_ui.items().size();

  const std::string clean_lbl = upper_ascii(sanitize_ui_text(label));
  if (clean_lbl.empty()) return;

  const bool is_go = (clean_lbl == "GO!" || clean_lbl == "GO");
  const uint32_t use_accent = (accent != 0u) ? accent : accent_color();
  const uint32_t green_col = ui::rgba(56, 228, 120, 255);
  const uint32_t red_col = ui::rgba(232, 44, 40, 255);
  const uint32_t bar_col = is_go ? green_col : use_accent;

  const float cx = 0.5f * vw;
  const float gw = 320.0f;
  const float gh = 148.0f;
  const float gx0 = cx - 0.5f * gw;
  const float gy0 = 116.0f;
  const float gx1 = gx0 + gw;
  const float gy1 = gy0 + gh;

  out_ui.shadow(gx0, gy0, gx1, gy1, ui::rgba(0, 0, 0, 150), 10.0f, 8.0f);
  out_ui.rect(gx0, gy0, gx1, gy1, ui::rgba(10, 14, 22, 232), 10.0f, ui::rgba(7, 10, 16, 242));
  out_ui.frame(gx0, gy0, gx1, gy1, ui::rgba(255, 255, 255, 42), 1.0f, 10.0f);
  out_ui.rect(gx0 + 10.0f, gy0, gx1 - 10.0f, gy0 + 4.0f, bar_col, 2.0f);

  // 5 Motorsport start gantry lights: "3" -> 2 red, "2" -> 4 red, "1" -> 5 red, "GO!" -> 5 green.
  int lit_count = 0;
  if (is_go) {
    lit_count = 5;
  } else if (clean_lbl == "1") {
    lit_count = 5;
  } else if (clean_lbl == "2") {
    lit_count = 4;
  } else if (clean_lbl == "3") {
    lit_count = 2;
  } else {
    lit_count = std::clamp(static_cast<int>(std::lround(std::clamp(progress_01, 0.0f, 1.0f) * 5.0f)), 1, 5);
  }

  const float ly = gy0 + 38.0f;
  const uint32_t light_col = is_go ? green_col : red_col;
  for (int i = 0; i < 5; ++i) {
    const float lx = cx + (static_cast<float>(i) - 2.0f) * 48.0f;
    out_ui.circle(lx, ly, 14.0f, ui::rgba(30, 38, 52, 240));
    if (i < lit_count) {
      out_ui.circle(lx, ly, 17.5f, ui::fade(light_col, 0.28));
      out_ui.circle(lx, ly, 12.5f, light_col);
      out_ui.circle(lx - 3.5f, ly - 3.5f, 3.5f, ui::rgba(255, 255, 255, 175));
    }
  }

  ui::TextStyle cst{};
  cst.size = 42.0f;
  cst.color = is_go ? ui::rgba(92, 244, 140, 255) : ui::rgba(252, 254, 255, 255);
  cst.align = ui::Align::kCenter;
  cst.font = ui::Font::kE;
  draw_fitted_text(out_ui, cx, gy0 + 70.0f, clean_lbl, cst, gw - 36.0f, 24.0f);

  const float px0 = gx0 + 24.0f;
  const float px1 = gx1 - 24.0f;
  const float py0 = gy1 - 18.0f;
  const float py1 = gy1 - 12.0f;
  const float p = std::isfinite(progress_01) ? std::clamp(progress_01, 0.0f, 1.0f) : 0.0f;
  out_ui.rect(px0, py0, px1, py1, ui::rgba(36, 46, 62, 230), 3.0f);
  if (p > 0.005f) {
    out_ui.rect(px0, py0, px0 + (px1 - px0) * p, py1, bar_col, 3.0f);
  }

  out_ui.scale_from(start_idx, ui_scale);
}

void MultiGameShell::render_header_and_footer(ui::List& out_ui, float vw, float vh, std::string_view track_label,
                                              std::string_view active_car_label) const {
  const uint32_t accent = accent_color();
  const float top_h = 54.0f;
  const float bot_h = 34.0f;

  // Top dark-glass header bar (edge-to-edge, no negative shadow bleed).
  out_ui.rect(0.0f, 0.0f, vw, top_h, is_fm4() ? ui::rgba(13, 18, 26, 240) : ui::rgba(10, 14, 22, 236), 0.0f,
              is_fm4() ? ui::rgba(18, 24, 35, 242) : ui::rgba(14, 20, 30, 236));
  if (is_fm4()) {
    out_ui.rect(0.0f, top_h - 3.0f, vw, top_h - 2.0f, ui::fade(secondary_color(), 0.45));
  }
  out_ui.rect(0.0f, top_h - 2.0f, vw, top_h, accent);

  // Top-left brand mark: real .xds disc Title Logo when supplied, else accent badge pill.
  float title_x = 98.0f;
  if (has_title_logo_) {
    const float logo_h = 34.0f;
    const float logo_w = std::clamp(logo_h * title_logo_aspect_, 44.0f, 168.0f);
    const float logo_x0 = 18.0f;
    const float logo_y0 = 0.5f * ((top_h - 2.0f) - logo_h);
    out_ui.image(logo_x0, logo_y0, logo_x0 + logo_w, logo_y0 + logo_h, title_logo_uv_, ui::rgba(255, 255, 255, 255));
    out_ui.rect(logo_x0 + logo_w + 10.0f, 12.0f, logo_x0 + logo_w + 11.0f, 40.0f, ui::rgba(255, 255, 255, 42));
    title_x = logo_x0 + logo_w + 20.0f;
  } else {
    out_ui.rect(20.0f, 11.0f, 84.0f, 41.0f, accent, 4.0f);
    ui::TextStyle badge_st{};
    badge_st.size = 14.5f;
    badge_st.color = ui::rgba(255, 255, 255, 255);
    badge_st.align = ui::Align::kCenter;
    badge_st.font = ui::Font::kE;
    draw_fitted_text(out_ui, 52.0f, 18.5f, badge_, badge_st, 56.0f, 9.5f);
  }

  // Right-side credits + PI + Driver Level cluster (measured right-to-left so zero collisions).
  const std::string cr_text = format_credits(credits_);
  ui::TextStyle cr_st{};
  cr_st.size = 14.0f;
  cr_st.color = ui::rgba(252, 212, 86, 255);
  cr_st.align = ui::Align::kRight;
  cr_st.font = ui::Font::kD;
  const float cr_max_w = 190.0f;
  const float cr_x = vw - 22.0f;
  const float cr_w = std::min(cr_max_w, ui::List::measure(cr_text, cr_st));
  draw_fitted_text(out_ui, cr_x, 19.0f, cr_text, cr_st, cr_max_w, 10.0f);

  // Active car class + PI badge to the left of credits.
  const std::string cls = class_letter_for_pi(game_id_, active_car_pi());
  const float pi_badge_w = (cls.size() >= 2 ? 30.0f : 24.0f) + 49.0f;
  const float pi_x = cr_x - cr_w - 18.0f - pi_badge_w;
  if (pi_x > title_x + 180.0f) {
    draw_class_pi_badge(out_ui, pi_x, 15.0f, 22.0f, cls, active_car_pi());
  }

  // Driver Level pill to the left of PI badge.
  char lv_buf[32];
  std::snprintf(lv_buf, sizeof(lv_buf), "LV %u", driver_level_);
  ui::TextStyle lv_st{};
  lv_st.size = 11.0f;
  lv_st.color = ui::rgba(220, 232, 246, 245);
  lv_st.align = ui::Align::kCenter;
  lv_st.font = ui::Font::kD;
  const float lv_w = std::clamp(ui::List::measure(lv_buf, lv_st) + 18.0f, 54.0f, 104.0f);
  const float lv_x = pi_x - 12.0f - lv_w;
  float left_cluster_x = pi_x;
  if (lv_x > title_x + 180.0f) {
    out_ui.rect(lv_x, 15.0f, lv_x + lv_w, 37.0f, ui::rgba(32, 42, 58, 235), 4.0f);
    out_ui.frame(lv_x, 15.0f, lv_x + lv_w, 37.0f, ui::rgba(255, 255, 255, 42), 1.0f, 4.0f);
    draw_fitted_text(out_ui, lv_x + 0.5f * lv_w, 20.5f, lv_buf, lv_st, lv_w - 10.0f, 8.0f);
    left_cluster_x = lv_x;
  }

  // FH2 Horizon Skill Points chip & color-coded Wristband pill to the left of LV pill.
  if (is_fh2()) {
    char sp_buf[32];
    std::snprintf(sp_buf, sizeof(sp_buf), "SP %d", std::max(0, context_.fh2_skill_points));
    ui::TextStyle sp_st{};
    sp_st.size = 10.5f;
    sp_st.color = ui::rgba(118, 238, 255, 255);
    sp_st.align = ui::Align::kCenter;
    sp_st.font = ui::Font::kD;
    const float sp_w = std::clamp(ui::List::measure(sp_buf, sp_st) + 18.0f, 52.0f, 84.0f);
    const float sp_x = left_cluster_x - 10.0f - sp_w;
    if (sp_x > title_x + 180.0f) {
      out_ui.rect(sp_x, 15.0f, sp_x + sp_w, 37.0f, ui::rgba(16, 38, 52, 238), 4.0f);
      out_ui.frame(sp_x, 15.0f, sp_x + sp_w, 37.0f, ui::rgba(36, 214, 244, 175), 1.0f, 4.0f);
      draw_fitted_text(out_ui, sp_x + 0.5f * sp_w, 20.5f, sp_buf, sp_st, sp_w - 10.0f, 7.8f);
      left_cluster_x = sp_x;
    }

    const std::string wb_raw =
        context_.fh2_wristband_name.empty() ? std::string("YELLOW WRISTBAND") : upper_ascii(context_.fh2_wristband_name);
    const uint32_t wb_col = fh2_wristband_color(wb_raw);
    ui::TextStyle wb_st{};
    wb_st.size = 9.5f;
    wb_st.color = ui::rgba(250, 252, 255, 255);
    wb_st.align = ui::Align::kCenter;
    wb_st.font = ui::Font::kE;
    const float wb_w = std::clamp(ui::List::measure(wb_raw, wb_st) + 26.0f, 100.0f, 172.0f);
    const float wb_x = left_cluster_x - 10.0f - wb_w;
    if (wb_x > title_x + 180.0f) {
      out_ui.rect(wb_x, 15.0f, wb_x + wb_w, 37.0f, ui::rgba(24, 28, 40, 238), 4.0f);
      out_ui.rect(wb_x, 15.0f, wb_x + 5.0f, 37.0f, wb_col, 2.0f);
      out_ui.frame(wb_x, 15.0f, wb_x + wb_w, 37.0f, ui::fade(wb_col, 0.78), 1.0f, 4.0f);
      draw_fitted_text(out_ui, wb_x + 3.0f + 0.5f * (wb_w - 5.0f), 21.0f, wb_raw, wb_st, wb_w - 16.0f, 7.2f);
      left_cluster_x = wb_x;
    }
  }

  // Screen title & subtitle in the remaining left/center header span.
  const float title_max_w = std::max(140.0f, left_cluster_x - title_x - 18.0f);
  ui::TextStyle title_st{};
  title_st.size = 14.5f;
  title_st.color = ui::rgba(248, 250, 254, 255);
  title_st.font = ui::Font::kE;
  draw_fitted_text(out_ui, title_x, 10.0f, screen_name(screen_), title_st, title_max_w, 10.0f);

  std::string ctx;
  if (!track_label.empty()) ctx = std::string(track_label);
  const std::string car_disp =
      active_car() ? active_car()->display_name : std::string(active_car_label);
  if (!car_disp.empty()) {
    if (!ctx.empty()) ctx += " - ";
    ctx += car_disp;
  }
  ui::TextStyle sub_st{};
  sub_st.size = 9.5f;
  sub_st.color = ui::rgba(164, 182, 204, 235);
  sub_st.font = ui::Font::kB;
  draw_fitted_text(out_ui, title_x, 31.0f, ctx, sub_st, title_max_w, 7.5f);

  // Bottom help / button legend strip.
  const float bot_y = vh - bot_h;
  out_ui.rect(0.0f, bot_y, vw, vh, ui::rgba(10, 14, 22, 234));
  out_ui.rect(0.0f, bot_y, vw, bot_y + 1.0f, ui::rgba(255, 255, 255, 36));

  const char* legend = "[UP/DOWN] NAVIGATE   [ENTER] SELECT   [ESC] RESUME";
  switch (screen_) {
    case ShellScreen::kMainMenu:
      legend = "[UP/DOWN] NAVIGATE   [ENTER] SELECT   [ESC] RESUME DRIVE";
      break;
    case ShellScreen::kEventPicker:
      if (has_fh2_career_events()) {
        legend = (first_claimable_barn_find_slot() >= 0)
                     ? "[UP/DOWN] EVENT   [ENTER] LAUNCH EVENT   [TAB] CLAIM BARN FIND   [ESC] MAIN MENU"
                     : "[UP/DOWN] EVENT   [ENTER] LAUNCH EVENT   [ESC] MAIN MENU";
      } else {
        legend = "[UP/DOWN] EVENT   [ENTER] PRE-RACE BRIEFING   [ESC] MAIN MENU";
      }
      break;
    case ShellScreen::kGarage:
      legend = "[UP/DOWN] BROWSE   [LEFT/RIGHT] MAKE FILTER   [TAB] SHOWROOM/GARAGE   [ENTER] BUY / EQUIP   [ESC] BACK";
      break;
    case ShellScreen::kUpgradeTuning:
      legend = "[TAB] UPGRADES/TUNING   [UP/DOWN] ROW   [LEFT/RIGHT] ADJUST   [ENTER] INSTALL/SAVE   [ESC] BACK";
      break;
    case ShellScreen::kPreRace:
      legend = "[UP/DOWN] SELECT   [LEFT/RIGHT/ENTER] TOGGLE ASSIST / START RACE   [ESC] EVENTS";
      break;
    case ShellScreen::kPostRace:
      legend = "[ENTER] SAVE & CONTINUE   [ESC] MAIN MENU";
      break;
    case ShellScreen::kLiveryEditor:
      legend = "[TAB] PAINT/VINYLS/LAYERS   [UP/DOWN] ROW   [LEFT/RIGHT] ADJUST   [ENTER] APPLY/STAMP   [ESC] BACK";
      break;
    case ShellScreen::kPerks:
      legend = "[ARROWS] MOVE 5X5 GRID   [ENTER] UNLOCK PERK   [TAB] SPIN WHEELSPIN   [ESC] MAIN MENU";
      break;
    case ShellScreen::kStarterCar:
      legend = "[LEFT/RIGHT] CHOOSE   [ENTER] SELECT CAR";
      break;
    case ShellScreen::kWheelspin:
      legend = "[ENTER] SPIN / CONTINUE   [ESC] BACK TO PERKS";
      break;
    case ShellScreen::kHidden:
      break;
  }

  ui::TextStyle leg_st{};
  leg_st.size = 9.5f;
  leg_st.color = ui::rgba(196, 210, 226, 238);
  leg_st.font = ui::Font::kB;
  const float toast_budget = status_banner_.empty() ? 0.0f : std::min(360.0f, vw * 0.30f);
  const float leg_max_w = std::max(240.0f, vw - 44.0f - (toast_budget > 0.0f ? (toast_budget + 18.0f) : 0.0f));
  draw_fitted_text(out_ui, 22.0f, bot_y + 12.0f, legend, leg_st, leg_max_w, 7.5f);

  if (!status_banner_.empty()) {
    ui::TextStyle toast_st{};
    toast_st.size = 9.5f;
    toast_st.color = ui::rgba(130, 232, 170, 250);
    toast_st.align = ui::Align::kRight;
    toast_st.font = ui::Font::kB;
    draw_fitted_text(out_ui, vw - 22.0f, bot_y + 12.0f, status_banner_, toast_st, toast_budget, 7.5f);
  }
}

void MultiGameShell::render_stat_bars(ui::List& out_ui, float x, float y, float width,
                                      const std::array<float, 5>& stats,
                                      const std::array<float, 5>* preview_stats) const {
  const uint32_t accent = accent_color();
  const float row_step = 26.0f;
  const float label_w = 72.0f;
  const float val_w = 34.0f;
  const float bar_x = x + label_w;
  const float bar_w = std::max(40.0f, width - label_w - val_w - 8.0f);
  const float bar_h = 8.0f;

  ui::TextStyle lbl_st{};
  lbl_st.size = 9.0f;
  lbl_st.color = ui::rgba(176, 192, 212, 240);
  lbl_st.font = ui::Font::kB;

  ui::TextStyle val_st{};
  val_st.size = 9.5f;
  val_st.color = ui::rgba(242, 246, 252, 250);
  val_st.align = ui::Align::kRight;
  val_st.font = ui::Font::kD;

  for (size_t i = 0; i < 5; ++i) {
    const float ry = y + static_cast<float>(i) * row_step;
    draw_fitted_text(out_ui, x, ry + 1.0f, kStatNames[i], lbl_st, label_w - 4.0f, 7.2f);

    const float cur_v = std::clamp(stats[i], 0.0f, 10.0f);
    const float cur_t = cur_v * 0.1f;
    out_ui.rect(bar_x, ry + 2.0f, bar_x + bar_w, ry + 2.0f + bar_h, ui::rgba(36, 46, 62, 230), 3.0f);

    if (preview_stats != nullptr) {
      const float next_v = std::clamp((*preview_stats)[i], 0.0f, 10.0f);
      const float next_t = next_v * 0.1f;
      if (next_t > cur_t + 0.002f) {
        out_ui.rect(bar_x, ry + 2.0f, bar_x + bar_w * next_t, ry + 2.0f + bar_h, ui::rgba(74, 218, 128, 245), 3.0f);
      } else if (next_t < cur_t - 0.002f) {
        out_ui.rect(bar_x, ry + 2.0f, bar_x + bar_w * cur_t, ry + 2.0f + bar_h, ui::rgba(235, 92, 86, 235), 3.0f);
      }
      const float base_fill = std::min(cur_t, next_t);
      if (base_fill > 0.002f) {
        out_ui.rect(bar_x, ry + 2.0f, bar_x + bar_w * base_fill, ry + 2.0f + bar_h, accent, 3.0f);
      }
      char vbuf[16];
      std::snprintf(vbuf, sizeof(vbuf), "%.1f", next_v);
      ui::TextStyle vst = val_st;
      if (next_v > cur_v + 0.04f) vst.color = ui::rgba(116, 238, 158, 255);
      draw_fitted_text(out_ui, x + width, ry + 1.0f, vbuf, vst, val_w, 7.5f);
    } else {
      if (cur_t > 0.002f) {
        out_ui.rect(bar_x, ry + 2.0f, bar_x + bar_w * cur_t, ry + 2.0f + bar_h, accent, 3.0f);
      }
      char vbuf[16];
      std::snprintf(vbuf, sizeof(vbuf), "%.1f", cur_v);
      draw_fitted_text(out_ui, x + width, ry + 1.0f, vbuf, val_st, val_w, 7.5f);
    }
  }
}

void MultiGameShell::render_main_menu(ui::List& out_ui, float vw, float vh, std::string_view active_car_label) const {
  const uint32_t accent = accent_color();
  const uint32_t secondary = secondary_color();
  const auto fh2_items = fh2_pause_tab_items(fh2_pause_tab_);
  const MenuItemSpec* items_ptr =
      is_fh2() ? fh2_items.first : (is_fm4() ? kFm4MainMenu.data() : kFm3MainMenu.data());
  const size_t items_cnt = is_fh2() ? fh2_items.second : (is_fm4() ? kFm4MainMenu.size() : kFm3MainMenu.size());

  // Left dark-glass vertical rail (keeps center 3D showroom/track wide open!).
  const float rx0 = 20.0f;
  const float ry0 = 68.0f;
  const float rw = std::min(372.0f, vw * 0.31f);
  const float ry1 = vh - 48.0f;
  out_ui.shadow(rx0, ry0, rx0 + rw, ry1, ui::rgba(0, 0, 0, 128), 8.0f, 8.0f);
  out_ui.rect(rx0, ry0, rx0 + rw, ry1, card_bg_top(), 8.0f, card_bg_bottom());
  out_ui.frame(rx0, ry0, rx0 + rw, ry1, card_border_color(), 1.0f, 8.0f);
  out_ui.rect(rx0, ry0, rx0 + 4.0f, ry1, accent, 2.0f);

  ui::TextStyle hdr_st{};
  hdr_st.size = 15.0f;
  hdr_st.color = ui::rgba(248, 250, 255, 255);
  hdr_st.font = ui::Font::kE;
  const char* main_title = is_fh2() ? "FORZA HORIZON 2" : (is_fm4() ? "FORZA MOTORSPORT 4" : "FORZA MOTORSPORT 3");
  draw_fitted_text(out_ui, rx0 + 18.0f, ry0 + 14.0f, main_title, hdr_st, rw - 32.0f, 10.5f);

  ui::TextStyle sub_st{};
  sub_st.size = 9.5f;
  sub_st.color = is_fm4() ? secondary : ui::rgba(164, 184, 206, 235);
  sub_st.font = ui::Font::kB;
  const std::string sub_line = is_fh2()
                                   ? (fh2_pause_tab_ == 0
                                          ? std::string("SOUTHERN EUROPE FESTIVAL HUB")
                                          : std::string("FESTIVAL PAUSE - ") +
                                                kFh2PauseTabNames[static_cast<size_t>(std::clamp(fh2_pause_tab_, 0, 5))])
                                   : (is_fm4() ? format_fm4_status_line() : std::string("WORLD TOUR CAREER HUB"));
  draw_fitted_text(out_ui, rx0 + 18.0f, ry0 + 35.0f, sub_line, sub_st, rw - 32.0f, 7.5f);
  out_ui.rect(rx0 + 16.0f, ry0 + 54.0f, rx0 + rw - 16.0f, ry0 + 55.0f,
              is_fm4() ? ui::fade(secondary, 0.34) : ui::rgba(255, 255, 255, 32));

  // Menu rows (8 for FM3/FM4, 10 for FH2 including PERKS & WHEELSPINS and WORLD MAP).
  const float list_y0 = ry0 + 66.0f;
  const float avail_h = (ry1 - 44.0f) - list_y0;
  const float row_step = std::min(58.0f, avail_h / static_cast<float>(items_cnt));
  const float row_h = std::max(36.0f, row_step - 6.0f);
  const bool compact = (items_cnt > 8u);

  for (size_t i = 0; i < items_cnt; ++i) {
    const float y0 = list_y0 + static_cast<float>(i) * row_step;
    const float y1 = y0 + row_h;
    const bool sel = (i == main_cursor_);

    const uint32_t bg = sel ? ui::fade(accent, 0.28) : ui::rgba(255, 255, 255, 10);
    out_ui.rect(rx0 + 14.0f, y0, rx0 + rw - 14.0f, y1, bg, 5.0f);
    if (sel) {
      out_ui.rect(rx0 + 14.0f, y0, rx0 + 19.0f, y1, accent, 2.0f);
      out_ui.frame(rx0 + 14.0f, y0, rx0 + rw - 14.0f, y1, ui::fade(accent, 0.72), 1.0f, 5.0f);
    }

    float title_max_w = rw - 52.0f;
    if (is_fh2() && i == 0u && has_fh2_career_events()) {
      char ebuf[32];
      std::snprintf(ebuf, sizeof(ebuf), "%zu EVENTS", fh2_career_events_.size());
      const float chip_w = 78.0f;
      const float chip_x0 = rx0 + rw - 22.0f - chip_w;
      out_ui.rect(chip_x0, y0 + 5.5f, chip_x0 + chip_w, y0 + 21.5f, ui::rgba(246, 152, 24, 215), 3.0f);
      ui::TextStyle cst{};
      cst.size = 7.8f;
      cst.color = ui::rgba(255, 255, 255, 255);
      cst.align = ui::Align::kCenter;
      cst.font = ui::Font::kD;
      draw_fitted_text(out_ui, chip_x0 + 0.5f * chip_w, y0 + 9.5f, ebuf, cst, chip_w - 8.0f, 6.8f);
      title_max_w = std::max(96.0f, chip_x0 - (rx0 + 26.0f) - 6.0f);
    } else if (is_fh2() && i == 3u && (context_.fh2_skill_points > 0 || context_.fh2_pending_wheelspins > 0)) {
      char pchip[40];
      if (context_.fh2_pending_wheelspins > 0) {
        std::snprintf(pchip, sizeof(pchip), "%d SP - %d SPIN", context_.fh2_skill_points,
                      context_.fh2_pending_wheelspins);
      } else {
        std::snprintf(pchip, sizeof(pchip), "%d SP", context_.fh2_skill_points);
      }
      const float chip_w = 88.0f;
      const float chip_x0 = rx0 + rw - 22.0f - chip_w;
      out_ui.rect(chip_x0, y0 + 5.5f, chip_x0 + chip_w, y0 + 21.5f, ui::rgba(232, 48, 128, 215), 3.0f,
                  ui::rgba(246, 152, 24, 215));
      ui::TextStyle cst{};
      cst.size = 7.8f;
      cst.color = ui::rgba(255, 255, 255, 255);
      cst.align = ui::Align::kCenter;
      cst.font = ui::Font::kD;
      draw_fitted_text(out_ui, chip_x0 + 0.5f * chip_w, y0 + 9.5f, pchip, cst, chip_w - 8.0f, 6.8f);
      title_max_w = std::max(96.0f, chip_x0 - (rx0 + 26.0f) - 6.0f);
    }

    ui::TextStyle mst{};
    mst.size = compact ? 11.8f : 13.0f;
    mst.color = sel ? ui::rgba(255, 255, 255, 255) : ui::rgba(214, 224, 238, 235);
    mst.font = ui::Font::kE;
    const std::string label = (sel ? "> " : "  ") + std::string(items_ptr[i].title);
    draw_fitted_text(out_ui, rx0 + 26.0f, y0 + (compact ? 6.5f : 8.0f), label, mst, title_max_w, 8.8f);

    ui::TextStyle dst{};
    dst.size = compact ? 7.8f : 8.5f;
    dst.color = sel ? ui::rgba(222, 234, 246, 240) : ui::rgba(142, 160, 182, 210);
    dst.font = ui::Font::kB;
    draw_fitted_text(out_ui, rx0 + 28.0f, y0 + (compact ? 24.5f : 27.0f), items_ptr[i].desc, dst, rw - 54.0f, 6.8f);
  }

  // Footer chip inside rail: FH2 Barn Finds + Career summary, or FM3/FM4 livery + events count.
  char fbuf[96];
  if (is_fh2()) {
    const BarnFindCounts bf = compute_barn_find_counts(fh2_barn_finds_);
    size_t done_cnt = 0;
    size_t total_cnt = 0;
    if (has_fh2_career_events()) {
      total_cnt = fh2_career_events_.size();
      for (const auto& ev : fh2_career_events_) {
        if (ev.completed) ++done_cnt;
      }
    } else {
      total_cnt = events_.size();
      for (const auto& ev : events_) {
        if (ev.completed) ++done_cnt;
      }
    }
    std::snprintf(fbuf, sizeof(fbuf), "BARN FINDS: %zu/%zu   CAREER: %zu/%zu", bf.found, bf.total, done_cnt, total_cnt);
  } else {
    size_t done_cnt = 0;
    for (const auto& ev : events_) {
      if (ev.completed) ++done_cnt;
    }
    std::snprintf(fbuf, sizeof(fbuf), "LIVERY: %s   EVENTS: %zu/%zu", upper_ascii(active_livery()).c_str(), done_cnt,
                  events_.size());
  }
  ui::TextStyle fst{};
  fst.size = 9.0f;
  fst.color = is_fh2() ? ui::rgba(246, 212, 118, 245) : ui::rgba(176, 194, 214, 235);
  fst.font = ui::Font::kB;
  out_ui.rect(rx0 + 14.0f, ry1 - 34.0f, rx0 + rw - 14.0f, ry1 - 10.0f, ui::rgba(24, 32, 46, 220), 4.0f);
  draw_fitted_text(out_ui, rx0 + 24.0f, ry1 - 26.0f, fbuf, fst, rw - 48.0f, 7.5f);

  // Compact right-hand Active Vehicle spec card (keeps center 3D car open!).
  const ShellCarEntry* car = active_car();
  const float cw = std::min(284.0f, vw * 0.24f);
  const float cx0 = vw - 20.0f - cw;
  const float cy0 = 68.0f;
  const bool has_thumb = (car != nullptr && car->has_thumb);
  const float thumb_w = std::min(240.0f, cw - 32.0f);
  const float thumb_h = std::round(thumb_w * 9.0f / 16.0f);
  const float y_off = has_thumb ? (thumb_h + 10.0f) : 0.0f;
  const float ch = 282.0f + y_off;
  if (cx0 > rx0 + rw + 120.0f) {
    out_ui.shadow(cx0, cy0, cx0 + cw, cy0 + ch, ui::rgba(0, 0, 0, 120), 8.0f, 8.0f);
    out_ui.rect(cx0, cy0, cx0 + cw, cy0 + ch, card_bg_top(), 8.0f, card_bg_bottom());
    out_ui.frame(cx0, cy0, cx0 + cw, cy0 + ch, card_border_color(), 1.0f, 8.0f);
    out_ui.rect(cx0 + cw - 4.0f, cy0, cx0 + cw, cy0 + ch, accent, 2.0f);

    ui::TextStyle tag_st{};
    tag_st.size = 9.0f;
    tag_st.color = accent;
    tag_st.font = ui::Font::kE;
    draw_fitted_text(out_ui, cx0 + 16.0f, cy0 + 14.0f, "ACTIVE VEHICLE", tag_st, cw - 34.0f, 7.5f);

    if (has_thumb) {
      const float tx0 = cx0 + 0.5f * (cw - thumb_w);
      const float ty0 = cy0 + 30.0f;
      draw_car_thumbnail_banner(out_ui, tx0, ty0, thumb_w, thumb_h, car->thumb_uv, nullptr);
    }

    const std::string cname = car ? car->display_name
                                  : (active_car_label.empty() ? std::string("SHOWROOM CAR")
                                                              : std::string(active_car_label));
    const std::string mk = car ? (std::to_string(car->year) + " " + car->make_name) : badge_;

    const bool has_logo = (car != nullptr && car->has_make_logo);
    float text_x = cx0 + 16.0f;
    float nm_max_w = cw - 34.0f;
    if (has_logo) {
      draw_make_logo_icon(out_ui, cx0 + 16.0f, cy0 + y_off + 33.0f, 28.0f, 22.0f, car->make_logo_uv);
      text_x = cx0 + 50.0f;
      nm_max_w = cw - 68.0f;
    }

    ui::TextStyle nm_st{};
    nm_st.size = 12.5f;
    nm_st.color = ui::rgba(250, 252, 255, 255);
    nm_st.font = ui::Font::kE;
    draw_fitted_text(out_ui, text_x, cy0 + y_off + 31.0f, cname, nm_st, nm_max_w, 8.0f);

    ui::TextStyle mk_st{};
    mk_st.size = 9.5f;
    mk_st.color = is_fm4() ? secondary : ui::rgba(162, 180, 202, 235);
    mk_st.font = ui::Font::kB;
    draw_fitted_text(out_ui, text_x, cy0 + y_off + 50.0f, mk, mk_st, nm_max_w, 7.5f);

    const int pi = car ? car->current_pi : 500;
    const std::string cls = class_letter_for_pi(game_id_, pi);
    draw_class_pi_badge(out_ui, cx0 + 16.0f, cy0 + y_off + 70.0f, 22.0f, cls, pi);

    out_ui.rect(cx0 + 16.0f, cy0 + y_off + 104.0f, cx0 + cw - 16.0f, cy0 + y_off + 105.0f,
                is_fm4() ? ui::fade(secondary, 0.30) : ui::rgba(255, 255, 255, 28));
    const std::array<float, 5> stats = car ? car->stats_0_10 : std::array<float, 5>{6.5f, 6.2f, 6.8f, 6.4f, 6.0f};
    render_stat_bars(out_ui, cx0 + 16.0f, cy0 + y_off + 118.0f, cw - 34.0f, stats);

    // FM4 Career Status Card (World Tour Season, Affinity, Rivals, FM3 Loyalty).
    if (is_fm4()) {
      const float sy0 = cy0 + ch + 14.0f;
      const float sh = std::min(176.0f, std::max(120.0f, (vh - 48.0f) - sy0));
      if (sy0 + sh <= vh - 44.0f) {
        out_ui.shadow(cx0, sy0, cx0 + cw, sy0 + sh, ui::rgba(0, 0, 0, 120), 8.0f, 8.0f);
        out_ui.rect(cx0, sy0, cx0 + cw, sy0 + sh, card_bg_top(), 8.0f, card_bg_bottom());
        out_ui.frame(cx0, sy0, cx0 + cw, sy0 + sh, card_border_color(), 1.0f, 8.0f);
        out_ui.rect(cx0 + cw - 4.0f, sy0, cx0 + cw, sy0 + sh, accent, 2.0f);

        ui::TextStyle stag{};
        stag.size = 9.0f;
        stag.color = secondary;
        stag.font = ui::Font::kE;
        draw_fitted_text(out_ui, cx0 + 16.0f, sy0 + 14.0f, "FM4 WORLD TOUR & AFFINITY", stag, cw - 34.0f, 7.2f);
        out_ui.rect(cx0 + 16.0f, sy0 + 32.0f, cx0 + cw - 16.0f, sy0 + 33.0f, ui::fade(secondary, 0.30));

        auto draw_fm4_kv = [&](float y, std::string_view k, const std::string& v, uint32_t vcol) {
          ui::TextStyle kst{};
          kst.size = 8.8f;
          kst.color = secondary;
          kst.font = ui::Font::kB;
          draw_fitted_text(out_ui, cx0 + 16.0f, y, k, kst, cw * 0.38f, 7.2f);
          ui::TextStyle vst{};
          vst.size = 9.5f;
          vst.color = vcol;
          vst.align = ui::Align::kRight;
          vst.font = ui::Font::kD;
          draw_fitted_text(out_ui, cx0 + cw - 16.0f, y - 0.5f, v, vst, cw * 0.54f, 7.5f);
        };

        const int max_s = std::max(1, context_.fm4_world_tour_max_seasons);
        const int cur_s = std::clamp(context_.fm4_world_tour_season, 1, max_s);
        draw_fm4_kv(sy0 + 44.0f, "WORLD TOUR", "SEASON " + std::to_string(cur_s) + "/" + std::to_string(max_s),
                    ui::rgba(248, 250, 255, 255));

        std::string aff_val = "LV " + std::to_string(context_.fm4_affinity_level);
        if (context_.fm4_affinity_discount_pct >= 100) {
          aff_val += " (100% FREE)";
        } else if (context_.fm4_affinity_discount_pct > 0) {
          aff_val += " (-" + std::to_string(context_.fm4_affinity_discount_pct) + "%)";
        }
        const std::string aff_lbl = context_.fm4_affinity_make.empty()
                                        ? std::string("AFFINITY")
                                        : upper_ascii(context_.fm4_affinity_make);
        draw_fm4_kv(sy0 + 70.0f, aff_lbl, aff_val,
                    context_.fm4_affinity_discount_pct >= 100 ? ui::rgba(116, 236, 158, 255)
                                                              : ui::rgba(252, 212, 86, 255));

        const std::string rivals_txt =
            context_.fm4_rivals_summary.empty() ? std::string("RIVALS READY") : upper_ascii(context_.fm4_rivals_summary);
        draw_fm4_kv(sy0 + 96.0f, "RIVALS", rivals_txt, ui::rgba(224, 234, 246, 245));

        // FM3 Loyalty badge strip at bottom of FM4 Career Card.
        const float loy_y0 = sy0 + sh - 40.0f;
        const float loy_y1 = sy0 + sh - 14.0f;
        out_ui.rect(cx0 + 16.0f, loy_y0, cx0 + cw - 16.0f, loy_y1,
                    context_.fm4_loyalty_imported ? ui::fade(accent, 0.34) : ui::rgba(28, 36, 50, 220), 4.0f);
        out_ui.frame(cx0 + 16.0f, loy_y0, cx0 + cw - 16.0f, loy_y1,
                     context_.fm4_loyalty_imported ? accent : ui::fade(secondary, 0.30), 1.0f, 4.0f);
        ui::TextStyle lst{};
        lst.size = 8.8f;
        lst.color = context_.fm4_loyalty_imported ? ui::rgba(255, 255, 255, 255) : secondary;
        lst.align = ui::Align::kCenter;
        lst.font = ui::Font::kB;
        draw_fitted_text(out_ui, cx0 + 0.5f * cw, loy_y0 + 8.5f,
                         context_.fm4_loyalty_imported ? "FM3 LOYALTY REWARDS ACTIVE" : "FM3 LOYALTY AVAILABLE",
                         lst, cw - 44.0f, 7.2f);
      }
    }

    // FH2 Festival Status Card (Wristband, Skill Points, Wheelspins, Bucket Lists & Barn Finds).
    if (is_fh2()) {
      const float sy0 = cy0 + ch + 14.0f;
      const float sh = std::min(162.0f, std::max(118.0f, (vh - 48.0f) - sy0));
      if (sy0 + sh <= vh - 44.0f) {
        const std::string wb_name = context_.fh2_wristband_name.empty() ? std::string("YELLOW WRISTBAND")
                                                                        : upper_ascii(context_.fh2_wristband_name);
        const uint32_t wb_col = fh2_wristband_color(wb_name);
        const BarnFindCounts bf = compute_barn_find_counts(fh2_barn_finds_);
        out_ui.shadow(cx0, sy0, cx0 + cw, sy0 + sh, ui::rgba(0, 0, 0, 120), 8.0f, 8.0f);
        out_ui.rect(cx0, sy0, cx0 + cw, sy0 + sh, card_bg_top(), 8.0f, card_bg_bottom());
        out_ui.frame(cx0, sy0, cx0 + cw, sy0 + sh, card_border_color(), 1.0f, 8.0f);
        out_ui.rect(cx0 + cw - 4.0f, sy0, cx0 + cw, sy0 + sh, accent, 2.0f);

        ui::TextStyle stag{};
        stag.size = 9.0f;
        stag.color = accent;
        stag.font = ui::Font::kE;
        draw_fitted_text(out_ui, cx0 + 16.0f, sy0 + 11.0f, "HORIZON FESTIVAL STATUS", stag, cw - 34.0f, 7.2f);
        out_ui.rect(cx0 + 16.0f, sy0 + 26.0f, cx0 + cw - 16.0f, sy0 + 27.0f, ui::rgba(255, 255, 255, 28));

        auto draw_fh2_kv = [&](float y, std::string_view k, const std::string& v, uint32_t vcol) {
          ui::TextStyle kst{};
          kst.size = 8.4f;
          kst.color = ui::rgba(164, 184, 206, 235);
          kst.font = ui::Font::kB;
          draw_fitted_text(out_ui, cx0 + 16.0f, y, k, kst, cw * 0.44f, 6.8f);
          ui::TextStyle vst{};
          vst.size = 9.0f;
          vst.color = vcol;
          vst.align = ui::Align::kRight;
          vst.font = ui::Font::kD;
          draw_fitted_text(out_ui, cx0 + cw - 16.0f, y - 0.5f, v, vst, cw * 0.48f, 7.0f);
        };

        draw_fh2_kv(sy0 + 34.0f, "WRISTBAND", wb_name, wb_col);
        char pk_buf[48];
        std::snprintf(pk_buf, sizeof(pk_buf), "%d SP  (%zu/25)", context_.fh2_skill_points,
                      fh2_perk_unlocked_count(context_.fh2_perks_mask));
        draw_fh2_kv(sy0 + 54.0f, "SKILL PERKS", pk_buf, ui::rgba(118, 238, 255, 255));
        char bl_buf[48];
        std::snprintf(bl_buf, sizeof(bl_buf), "%d/%d  -  %d CHAMPS", context_.fh2_bucket_lists_done,
                      context_.fh2_bucket_lists_total, context_.fh2_championships_done);
        draw_fh2_kv(sy0 + 74.0f, "BUCKET LISTS", bl_buf, ui::rgba(242, 246, 252, 248));

        char bf_buf[48];
        if (bf.ready > 0) {
          std::snprintf(bf_buf, sizeof(bf_buf), "%zu/%zu (%zu READY)", bf.found, bf.total, bf.ready);
        } else {
          std::snprintf(bf_buf, sizeof(bf_buf), "%zu/%zu", bf.found, bf.total);
        }
        draw_fh2_kv(sy0 + 94.0f, "BARN FINDS", bf_buf,
                    bf.ready > 0 ? ui::rgba(116, 238, 158, 255) : ui::rgba(252, 212, 86, 250));

        const float ws_y0 = sy0 + sh - 34.0f;
        const float ws_y1 = sy0 + sh - 10.0f;
        const bool has_ws = (context_.fh2_pending_wheelspins > 0);
        out_ui.rect(cx0 + 16.0f, ws_y0, cx0 + cw - 16.0f, ws_y1,
                    has_ws ? ui::rgba(232, 48, 128, 205) : ui::rgba(28, 36, 50, 220), 4.0f,
                    has_ws ? ui::rgba(246, 152, 24, 205) : ui::rgba(28, 36, 50, 220));
        ui::TextStyle wst{};
        wst.size = 8.6f;
        wst.color = has_ws ? ui::rgba(255, 255, 255, 255) : ui::rgba(164, 184, 206, 230);
        wst.align = ui::Align::kCenter;
        wst.font = ui::Font::kD;
        char ws_buf[64];
        if (has_ws) {
          std::snprintf(ws_buf, sizeof(ws_buf), "HORIZON WHEELSPINS READY: %d", context_.fh2_pending_wheelspins);
        } else {
          std::snprintf(ws_buf, sizeof(ws_buf), "NO PENDING WHEELSPINS");
        }
        draw_fitted_text(out_ui, cx0 + 0.5f * cw, ws_y0 + 7.5f, ws_buf, wst, cw - 44.0f, 7.0f);
      }
    }
  }
}

void MultiGameShell::render_event_picker(ui::List& out_ui, float vw, float vh) const {
  const uint32_t accent = accent_color();
  const bool fh2_career = has_fh2_career_events();
  const size_t total_rows = fh2_career ? fh2_career_events_.size() : events_.size();

  const float rx0 = 20.0f;
  const float ry0 = 68.0f;
  const float rw = std::min(400.0f, vw * 0.33f);
  const float ry1 = vh - 48.0f;
  out_ui.shadow(rx0, ry0, rx0 + rw, ry1, ui::rgba(0, 0, 0, 128), 8.0f, 8.0f);
  out_ui.rect(rx0, ry0, rx0 + rw, ry1, card_bg_top(), 8.0f, card_bg_bottom());
  out_ui.frame(rx0, ry0, rx0 + rw, ry1, card_border_color(), 1.0f, 8.0f);
  out_ui.rect(rx0, ry0, rx0 + 4.0f, ry1, accent, 2.0f);

  ui::TextStyle hdr_st{};
  hdr_st.size = 14.0f;
  hdr_st.color = ui::rgba(248, 250, 255, 255);
  hdr_st.font = ui::Font::kE;
  const char* ep_title =
      fh2_career ? "HORIZON CAREER EVENTS"
                 : (is_fh2() ? "HORIZON HUBS & ROAD TRIPS"
                             : (is_fm4() ? "WORLD TOUR & RIVALS" : "CAREER EVENT LIST"));
  draw_fitted_text(out_ui, rx0 + 18.0f, ry0 + 14.0f, ep_title, hdr_st, rw - 88.0f, 10.0f);

  char cbuf[32];
  std::snprintf(cbuf, sizeof(cbuf), "%zu/%zu", total_rows == 0u ? 0u : (event_cursor_ + 1u), total_rows);
  ui::TextStyle cnt_st{};
  cnt_st.size = 10.5f;
  cnt_st.color = ui::rgba(168, 188, 210, 235);
  cnt_st.align = ui::Align::kRight;
  cnt_st.font = ui::Font::kD;
  draw_fitted_text(out_ui, rx0 + rw - 16.0f, ry0 + 17.0f, cbuf, cnt_st, 60.0f, 8.0f);

  out_ui.rect(rx0 + 16.0f, ry0 + 44.0f, rx0 + rw - 16.0f, ry0 + 45.0f, ui::rgba(255, 255, 255, 32));

  const size_t max_vis = 7;
  const float list_y0 = ry0 + 56.0f;
  const float row_step = 74.0f;
  const float row_h = 66.0f;
  const size_t win_start = (event_cursor_ >= max_vis) ? (event_cursor_ - max_vis + 1) : 0;

  if (fh2_career) {
    for (size_t i = 0; i < max_vis && (win_start + i) < fh2_career_events_.size(); ++i) {
      const size_t idx = win_start + i;
      const auto& row = fh2_career_events_[idx];
      const float y0 = list_y0 + static_cast<float>(i) * row_step;
      const float y1 = y0 + row_h;
      if (y1 > ry1 - 12.0f) break;
      const bool sel = (idx == event_cursor_);
      const uint32_t cat_col = fh2_career_category_color(row.mode, row.category);
      const std::string cat_lbl = fh2_career_category_label(row);

      out_ui.rect(rx0 + 14.0f, y0, rx0 + rw - 14.0f, y1,
                  sel ? ui::fade(cat_col, 0.26) : ui::rgba(255, 255, 255, 10), 5.0f);
      if (sel) {
        out_ui.rect(rx0 + 14.0f, y0, rx0 + 19.0f, y1, cat_col, 2.0f);
        out_ui.frame(rx0 + 14.0f, y0, rx0 + rw - 14.0f, y1, ui::fade(cat_col, 0.80), 1.0f, 5.0f);
      }

      // Colored Horizon category pill on top-left of card.
      const float pill_x0 = rx0 + 24.0f;
      const float pill_w = 96.0f;
      out_ui.rect(pill_x0, y0 + 7.0f, pill_x0 + pill_w, y0 + 23.0f, cat_col, 3.0f);
      ui::TextStyle pst{};
      pst.size = 7.6f;
      pst.color = ui::rgba(255, 255, 255, 255);
      pst.align = ui::Align::kCenter;
      pst.font = ui::Font::kD;
      draw_fitted_text(out_ui, pill_x0 + 0.5f * pill_w, y0 + 11.0f, cat_lbl, pst, pill_w - 8.0f, 6.5f);

      // Completion badge and reward readout on top-right.
      float reward_rx = rx0 + rw - 22.0f;
      if (row.completed) {
        out_ui.rect(rx0 + rw - 74.0f, y0 + 7.0f, rx0 + rw - 22.0f, y0 + 23.0f, ui::rgba(44, 172, 98, 235), 3.0f);
        ui::TextStyle dst{};
        dst.size = 7.8f;
        dst.color = ui::rgba(255, 255, 255, 255);
        dst.align = ui::Align::kCenter;
        dst.font = ui::Font::kD;
        draw_fitted_text(out_ui, rx0 + rw - 48.0f, y0 + 11.0f, "DONE", dst, 44.0f, 6.5f);
        reward_rx = rx0 + rw - 82.0f;
      }
      if (!row.reward_text.empty()) {
        const float r_max_w = std::max(36.0f, reward_rx - (pill_x0 + pill_w + 8.0f));
        ui::TextStyle rst{};
        rst.size = 8.2f;
        rst.color = ui::rgba(252, 212, 86, 245);
        rst.align = ui::Align::kRight;
        rst.font = ui::Font::kD;
        draw_fitted_text(out_ui, reward_rx, y0 + 10.5f, upper_ascii(row.reward_text), rst, r_max_w, 6.8f);
      }

      ui::TextStyle tst{};
      tst.size = 11.5f;
      tst.color = sel ? ui::rgba(255, 255, 255, 255) : ui::rgba(222, 230, 242, 242);
      tst.font = ui::Font::kE;
      draw_fitted_text(out_ui, rx0 + 24.0f, y0 + 27.0f, row.title, tst, rw - 46.0f, 8.0f);

      ui::TextStyle sst{};
      sst.size = 8.5f;
      sst.color = ui::rgba(164, 184, 206, 232);
      sst.font = ui::Font::kB;
      draw_fitted_text(out_ui, rx0 + 24.0f, y0 + 46.5f, row.subtitle, sst, rw - 46.0f, 7.0f);
    }
  } else {
    for (size_t i = 0; i < max_vis && (win_start + i) < events_.size(); ++i) {
      const size_t idx = win_start + i;
      const auto& ev = events_[idx];
      const float y0 = list_y0 + static_cast<float>(i) * row_step;
      const float y1 = y0 + row_h;
      if (y1 > ry1 - 12.0f) break;
      const bool sel = (idx == event_cursor_);

      out_ui.rect(rx0 + 14.0f, y0, rx0 + rw - 14.0f, y1,
                  sel ? ui::fade(accent, 0.28) : ui::rgba(255, 255, 255, 10), 5.0f);
      if (sel) {
        out_ui.rect(rx0 + 14.0f, y0, rx0 + 19.0f, y1, accent, 2.0f);
        out_ui.frame(rx0 + 14.0f, y0, rx0 + rw - 14.0f, y1, ui::fade(accent, 0.72), 1.0f, 5.0f);
      }

      ui::TextStyle tst{};
      tst.size = 12.0f;
      tst.color = sel ? ui::rgba(255, 255, 255, 255) : ui::rgba(220, 228, 240, 240);
      tst.font = ui::Font::kE;
      draw_fitted_text(out_ui, rx0 + 26.0f, y0 + 9.0f, ev.title, tst, rw - (ev.completed ? 116.0f : 52.0f), 8.5f);

      if (ev.completed) {
        out_ui.rect(rx0 + rw - 78.0f, y0 + 8.0f, rx0 + rw - 24.0f, y0 + 25.0f, ui::rgba(44, 172, 98, 235), 3.0f);
        ui::TextStyle dst{};
        dst.size = 8.5f;
        dst.color = ui::rgba(255, 255, 255, 255);
        dst.align = ui::Align::kCenter;
        dst.font = ui::Font::kD;
        draw_fitted_text(out_ui, rx0 + rw - 51.0f, y0 + 12.5f, "DONE", dst, 48.0f, 7.0f);
      }

      ui::TextStyle sst{};
      sst.size = 9.0f;
      sst.color = ui::rgba(164, 184, 206, 230);
      sst.font = ui::Font::kB;
      draw_fitted_text(out_ui, rx0 + 26.0f, y0 + 29.0f, ev.subtitle, sst, rw - 48.0f, 7.2f);

      char rbuf[64];
      std::snprintf(rbuf, sizeof(rbuf), "REWARD: %s   +%u XP", format_credits(ev.reward_cr).c_str(), ev.reward_xp);
      ui::TextStyle rst{};
      rst.size = 8.8f;
      rst.color = ui::rgba(250, 212, 90, 240);
      rst.font = ui::Font::kD;
      draw_fitted_text(out_ui, rx0 + 26.0f, y0 + 46.0f, rbuf, rst, rw - 48.0f, 7.2f);
    }
  }

  // Right-hand Event Detail Card.
  const float cw = std::min(290.0f, vw * 0.24f);
  const float cx0 = vw - 20.0f - cw;
  const float cy0 = 68.0f;
  const float ch = 338.0f;
  if (total_rows > 0 && cx0 > rx0 + rw + 80.0f) {
    out_ui.shadow(cx0, cy0, cx0 + cw, cy0 + ch, ui::rgba(0, 0, 0, 120), 8.0f, 8.0f);
    out_ui.rect(cx0, cy0, cx0 + cw, cy0 + ch, card_bg_top(), 8.0f, card_bg_bottom());
    out_ui.frame(cx0, cy0, cx0 + cw, cy0 + ch, card_border_color(), 1.0f, 8.0f);

    auto draw_kv = [&](float y, const char* k, const std::string& v, uint32_t vcol) {
      ui::TextStyle kst{};
      kst.size = 9.5f;
      kst.color = ui::rgba(156, 174, 196, 230);
      kst.font = ui::Font::kB;
      draw_fitted_text(out_ui, cx0 + 18.0f, y, k, kst, cw * 0.42f, 7.5f);
      ui::TextStyle vst{};
      vst.size = 10.5f;
      vst.color = vcol;
      vst.align = ui::Align::kRight;
      vst.font = ui::Font::kD;
      draw_fitted_text(out_ui, cx0 + cw - 18.0f, y - 0.5f, v, vst, cw * 0.52f, 7.8f);
    };

    if (fh2_career) {
      const auto& row = fh2_career_events_[std::min(event_cursor_, fh2_career_events_.size() - 1)];
      const uint32_t cat_col = fh2_career_category_color(row.mode, row.category);
      const std::string cat_lbl = fh2_career_category_label(row);

      out_ui.rect(cx0 + cw - 4.0f, cy0, cx0 + cw, cy0 + ch, cat_col, 2.0f);

      const float pill_w = 128.0f;
      out_ui.rect(cx0 + 18.0f, cy0 + 14.0f, cx0 + 18.0f + pill_w, cy0 + 32.0f, cat_col, 3.0f);
      ui::TextStyle pst{};
      pst.size = 8.2f;
      pst.color = ui::rgba(255, 255, 255, 255);
      pst.align = ui::Align::kCenter;
      pst.font = ui::Font::kD;
      draw_fitted_text(out_ui, cx0 + 18.0f + 0.5f * pill_w, cy0 + 19.0f, cat_lbl, pst, pill_w - 10.0f, 6.8f);

      char id_buf[32];
      std::snprintf(id_buf, sizeof(id_buf), "ID #%lld", static_cast<long long>(row.id));
      ui::TextStyle id_st{};
      id_st.size = 8.6f;
      id_st.color = ui::rgba(164, 184, 208, 232);
      id_st.align = ui::Align::kRight;
      id_st.font = ui::Font::kD;
      draw_fitted_text(out_ui, cx0 + cw - 18.0f, cy0 + 18.5f, id_buf, id_st, cw - pill_w - 46.0f, 7.0f);

      ui::TextStyle tit_st{};
      tit_st.size = 13.5f;
      tit_st.color = ui::rgba(250, 252, 255, 255);
      tit_st.font = ui::Font::kE;
      draw_wrapped_text(out_ui, cx0 + 18.0f, cy0 + 40.0f, row.title, tit_st, cw - 36.0f, 18.0f, 2, 9.0f);

      ui::TextStyle sub_st{};
      sub_st.size = 9.0f;
      sub_st.color = ui::rgba(168, 186, 208, 235);
      sub_st.font = ui::Font::kB;
      draw_wrapped_text(out_ui, cx0 + 18.0f, cy0 + 80.0f, row.subtitle, sub_st, cw - 36.0f, 14.0f, 2, 7.2f);

      out_ui.rect(cx0 + 18.0f, cy0 + 114.0f, cx0 + cw - 18.0f, cy0 + 115.0f, ui::rgba(255, 255, 255, 28));

      draw_kv(cy0 + 128.0f, "CATEGORY", cat_lbl, cat_col);
      draw_kv(cy0 + 156.0f, "MODE", upper_ascii(row.mode.empty() ? std::string("EVENT") : row.mode),
              ui::rgba(236, 242, 250, 250));
      draw_kv(cy0 + 184.0f, "REWARD",
              row.reward_text.empty() ? std::string("FESTIVAL XP") : upper_ascii(row.reward_text),
              ui::rgba(252, 212, 86, 255));
      draw_kv(cy0 + 212.0f, "ASSIST BONUS", "+" + std::to_string(assist_cr_bonus_pct()) + "% CR",
              ui::rgba(116, 232, 154, 255));
      draw_kv(cy0 + 240.0f, "STATUS", row.completed ? "COMPLETED" : "OPEN",
              row.completed ? ui::rgba(116, 232, 154, 255) : ui::rgba(236, 240, 248, 245));

      out_ui.rect(cx0 + 18.0f, cy0 + ch - 58.0f, cx0 + cw - 18.0f, cy0 + ch - 18.0f, cat_col, 5.0f);
      out_ui.frame(cx0 + 18.0f, cy0 + ch - 58.0f, cx0 + cw - 18.0f, cy0 + ch - 18.0f, ui::rgba(255, 255, 255, 110),
                   1.0f, 5.0f);
      ui::TextStyle btn_st{};
      btn_st.size = 11.5f;
      btn_st.color = ui::rgba(255, 255, 255, 255);
      btn_st.align = ui::Align::kCenter;
      btn_st.font = ui::Font::kE;
      draw_fitted_text(out_ui, cx0 + 0.5f * cw, cy0 + ch - 43.5f, "[ENTER] LAUNCH EVENT", btn_st, cw - 46.0f, 8.2f);
    } else {
      const auto& ev = events_[event_cursor_];
      out_ui.rect(cx0 + cw - 4.0f, cy0, cx0 + cw, cy0 + ch, accent, 2.0f);

      ui::TextStyle tag_st{};
      tag_st.size = 9.0f;
      tag_st.color = accent;
      tag_st.font = ui::Font::kE;
      draw_fitted_text(out_ui, cx0 + 18.0f, cy0 + 16.0f, "EVENT BRIEFING", tag_st, cw - 38.0f, 7.5f);

      ui::TextStyle tit_st{};
      tit_st.size = 13.5f;
      tit_st.color = ui::rgba(250, 252, 255, 255);
      tit_st.font = ui::Font::kE;
      draw_fitted_text(out_ui, cx0 + 18.0f, cy0 + 34.0f, ev.title, tit_st, cw - 38.0f, 9.0f);

      ui::TextStyle sub_st{};
      sub_st.size = 9.5f;
      sub_st.color = ui::rgba(168, 186, 208, 235);
      sub_st.font = ui::Font::kB;
      draw_fitted_text(out_ui, cx0 + 18.0f, cy0 + 56.0f, ev.subtitle, sub_st, cw - 38.0f, 7.5f);

      out_ui.rect(cx0 + 18.0f, cy0 + 78.0f, cx0 + cw - 18.0f, cy0 + 79.0f, ui::rgba(255, 255, 255, 28));

      draw_kv(cy0 + 94.0f, "VENUE / HUB", ev.world_or_hub.empty() ? "CIRCUIT" : upper_ascii(ev.world_or_hub),
              ui::rgba(238, 244, 252, 250));
      draw_kv(cy0 + 122.0f, "LAPS", std::to_string(ev.laps), ui::rgba(238, 244, 252, 250));
      draw_kv(cy0 + 150.0f, "BASE PAYOUT", format_credits(ev.reward_cr), ui::rgba(252, 212, 86, 255));
      draw_kv(cy0 + 178.0f, "DRIVER XP", "+" + format_number_commas(ev.reward_xp) + " XP",
              ui::rgba(124, 216, 252, 255));
      draw_kv(cy0 + 206.0f, "ASSIST BONUS", "+" + std::to_string(assist_cr_bonus_pct()) + "% CR",
              ui::rgba(116, 232, 154, 255));
      draw_kv(cy0 + 234.0f, "STATUS", ev.completed ? "COMPLETED" : "OPEN",
              ev.completed ? ui::rgba(116, 232, 154, 255) : ui::rgba(236, 240, 248, 245));

      // Prominent Pre-Race action button at bottom of detail card.
      out_ui.rect(cx0 + 18.0f, cy0 + ch - 58.0f, cx0 + cw - 18.0f, cy0 + ch - 18.0f, accent, 5.0f);
      ui::TextStyle btn_st{};
      btn_st.size = 12.0f;
      btn_st.color = ui::rgba(255, 255, 255, 255);
      btn_st.align = ui::Align::kCenter;
      btn_st.font = ui::Font::kE;
      draw_fitted_text(out_ui, cx0 + 0.5f * cw, cy0 + ch - 44.0f, "ENTER - PRE-RACE", btn_st, cw - 46.0f, 8.5f);
    }

    // Compact FH2 Barn Finds summary / claim card beneath Event Briefing.
    if (is_fh2() && !fh2_barn_finds_.empty()) {
      const float sy0 = cy0 + ch + 14.0f;
      const float sh = std::min(128.0f, std::max(96.0f, (vh - 48.0f) - sy0));
      if (sy0 + sh <= vh - 44.0f) {
        const BarnFindCounts bf = compute_barn_find_counts(fh2_barn_finds_);
        const int claim_slot = first_claimable_barn_find_slot();
        const uint32_t gold = ui::rgba(250, 204, 58, 255);
        out_ui.shadow(cx0, sy0, cx0 + cw, sy0 + sh, ui::rgba(0, 0, 0, 120), 8.0f, 8.0f);
        out_ui.rect(cx0, sy0, cx0 + cw, sy0 + sh, card_bg_top(), 8.0f, card_bg_bottom());
        out_ui.frame(cx0, sy0, cx0 + cw, sy0 + sh,
                     claim_slot >= 0 ? ui::fade(gold, 0.75) : card_border_color(), 1.0f, 8.0f);
        out_ui.rect(cx0 + cw - 4.0f, sy0, cx0 + cw, sy0 + sh, gold, 2.0f);

        char bfhdr[48];
        std::snprintf(bfhdr, sizeof(bfhdr), "BARN FINDS: %zu/%zu", bf.found, bf.total);
        ui::TextStyle bht{};
        bht.size = 9.2f;
        bht.color = gold;
        bht.font = ui::Font::kE;
        draw_fitted_text(out_ui, cx0 + 18.0f, sy0 + 14.0f, bfhdr, bht, cw - 36.0f, 7.2f);

        if (claim_slot >= 0) {
          const auto& barn = fh2_barn_finds_[static_cast<size_t>(claim_slot)];
          ui::TextStyle bnm{};
          bnm.size = 11.0f;
          bnm.color = ui::rgba(250, 252, 255, 255);
          bnm.font = ui::Font::kE;
          draw_fitted_text(out_ui, cx0 + 18.0f, sy0 + 34.0f, barn.name, bnm, cw - 36.0f, 8.0f);

          ui::TextStyle bsub{};
          bsub.size = 8.4f;
          bsub.color = ui::rgba(130, 236, 168, 245);
          bsub.font = ui::Font::kB;
          draw_fitted_text(out_ui, cx0 + 18.0f, sy0 + 54.0f,
                           "RESTORED IN " + upper_ascii(barn.hub_name.empty() ? std::string("GARAGE") : barn.hub_name),
                           bsub, cw - 36.0f, 7.0f);

          out_ui.rect(cx0 + 18.0f, sy0 + sh - 42.0f, cx0 + cw - 18.0f, sy0 + sh - 12.0f,
                      ui::rgba(44, 174, 102, 240), 4.0f);
          ui::TextStyle cbt{};
          cbt.size = 9.5f;
          cbt.color = ui::rgba(255, 255, 255, 255);
          cbt.align = ui::Align::kCenter;
          cbt.font = ui::Font::kE;
          draw_fitted_text(out_ui, cx0 + 0.5f * cw, sy0 + sh - 32.0f, "[TAB] CLAIM BARN FIND", cbt, cw - 46.0f, 7.5f);
        } else {
          // Find first restoring barn find if any.
          const Fh2BarnFindRow* restoring = nullptr;
          for (const auto& b : fh2_barn_finds_) {
            if (b.discovered && !b.claimed) {
              restoring = &b;
              break;
            }
          }
          if (restoring != nullptr) {
            const float pct01 =
                std::clamp((restoring->restore_pct > 1.0f) ? (restoring->restore_pct * 0.01f) : restoring->restore_pct,
                           0.0f, 1.0f);
            ui::TextStyle bnm{};
            bnm.size = 10.5f;
            bnm.color = ui::rgba(242, 246, 252, 248);
            bnm.font = ui::Font::kE;
            draw_fitted_text(out_ui, cx0 + 18.0f, sy0 + 36.0f, restoring->name, bnm, cw - 36.0f, 8.0f);

            char pbuf[48];
            std::snprintf(pbuf, sizeof(pbuf), "RESTORING: %d%%", static_cast<int>(std::lround(pct01 * 100.0f)));
            ui::TextStyle pst{};
            pst.size = 8.4f;
            pst.color = ui::rgba(176, 196, 218, 235);
            pst.font = ui::Font::kD;
            draw_fitted_text(out_ui, cx0 + 18.0f, sy0 + 56.0f, pbuf, pst, cw - 36.0f, 7.0f);

            const float bx0 = cx0 + 18.0f;
            const float bx1 = cx0 + cw - 18.0f;
            const float by0 = sy0 + 78.0f;
            out_ui.rect(bx0, by0, bx1, by0 + 8.0f, ui::rgba(36, 46, 62, 230), 3.0f);
            if (pct01 > 0.005f) {
              out_ui.rect(bx0, by0, bx0 + (bx1 - bx0) * pct01, by0 + 8.0f, gold, 3.0f);
            }
          } else {
            ui::TextStyle binfo{};
            binfo.size = 8.8f;
            binfo.color = ui::rgba(176, 194, 214, 232);
            binfo.font = ui::Font::kB;
            draw_wrapped_text(out_ui, cx0 + 18.0f, sy0 + 38.0f,
                              "EXPLORE SOUTHERN EUROPE TO DISCOVER CLASSIC BARN FINDS", binfo, cw - 36.0f, 15.0f, 3,
                              7.2f);
          }
        }
      }
    }

    // Compact FM4 World Tour / Rivals / Loyalty status card beneath Event Briefing.
    if (is_fm4()) {
      const float sy0 = cy0 + ch + 14.0f;
      const float sh = std::min(132.0f, std::max(96.0f, (vh - 48.0f) - sy0));
      if (sy0 + sh <= vh - 44.0f) {
        const uint32_t secondary = secondary_color();
        out_ui.shadow(cx0, sy0, cx0 + cw, sy0 + sh, ui::rgba(0, 0, 0, 120), 8.0f, 8.0f);
        out_ui.rect(cx0, sy0, cx0 + cw, sy0 + sh, card_bg_top(), 8.0f, card_bg_bottom());
        out_ui.frame(cx0, sy0, cx0 + cw, sy0 + sh, card_border_color(), 1.0f, 8.0f);
        out_ui.rect(cx0 + cw - 4.0f, sy0, cx0 + cw, sy0 + sh, accent, 2.0f);

        ui::TextStyle stag{};
        stag.size = 8.8f;
        stag.color = secondary;
        stag.font = ui::Font::kE;
        draw_fitted_text(out_ui, cx0 + 18.0f, sy0 + 14.0f, "WORLD TOUR STATUS", stag, cw - 36.0f, 7.2f);

        ui::TextStyle s1{};
        s1.size = 9.5f;
        s1.color = ui::rgba(244, 248, 255, 250);
        s1.font = ui::Font::kB;
        draw_fitted_text(out_ui, cx0 + 18.0f, sy0 + 36.0f, format_fm4_status_line(), s1, cw - 36.0f, 7.5f);

        const std::string rline =
            context_.fm4_rivals_summary.empty() ? std::string("RIVALS LADDER ACTIVE") : upper_ascii(context_.fm4_rivals_summary);
        ui::TextStyle s2{};
        s2.size = 8.8f;
        s2.color = secondary;
        s2.font = ui::Font::kB;
        draw_fitted_text(out_ui, cx0 + 18.0f, sy0 + 60.0f, rline, s2, cw - 36.0f, 7.2f);
      }
    }
  }
}

void MultiGameShell::render_garage(ui::List& out_ui, float vw, float vh) const {
  const uint32_t accent = accent_color();
  const auto vis = visible_garage_indices();

  // Left Showroom Rail (center 3D turntable car stays 100% visible!).
  const float rx0 = 20.0f;
  const float ry0 = 68.0f;
  const float rw = std::min(388.0f, vw * 0.32f);
  const float ry1 = vh - 48.0f;
  out_ui.shadow(rx0, ry0, rx0 + rw, ry1, ui::rgba(0, 0, 0, 128), 8.0f, 8.0f);
  out_ui.rect(rx0, ry0, rx0 + rw, ry1, card_bg_top(), 8.0f, card_bg_bottom());
  out_ui.frame(rx0, ry0, rx0 + rw, ry1, card_border_color(), 1.0f, 8.0f);
  out_ui.rect(rx0, ry0, rx0 + 4.0f, ry1, accent, 2.0f);

  // Two filter tabs: BUY CARS / AUTOSHOW (0) and MY CARS / GARAGE (1).
  const float tab_y0 = ry0 + 14.0f;
  const float tab_h = 30.0f;
  const float tab_w = 0.5f * (rw - 36.0f);
  for (int t = 0; t < 2; ++t) {
    const float tx0 = rx0 + 14.0f + static_cast<float>(t) * (tab_w + 8.0f);
    const bool active = (garage_tab_ == t);
    out_ui.rect(tx0, tab_y0, tx0 + tab_w, tab_y0 + tab_h,
                active ? accent : ui::rgba(28, 36, 50, 225), 4.0f);
    ui::TextStyle tst{};
    tst.size = 10.5f;
    tst.color = active ? ui::rgba(255, 255, 255, 255) : ui::rgba(176, 192, 212, 230);
    tst.align = ui::Align::kCenter;
    tst.font = ui::Font::kE;
    const char* label = (t == 0) ? (is_fh2() ? "AUTOSHOW" : "BUY CARS") : (is_fh2() ? "MY GARAGE" : "MY CARS");
    draw_fitted_text(out_ui, tx0 + 0.5f * tab_w, tab_y0 + 10.0f, label, tst, tab_w - 12.0f, 8.0f);
  }

  // Sleek compact manufacturer filter pill bar ("MAKE: ALL  (< / >)").
  const float filter_y0 = tab_y0 + tab_h + 6.0f;
  const float filter_h = 26.0f;
  const std::string cur_make = garage_make_filter();
  const bool make_filtered = (!cur_make.empty() && cur_make != "ALL");
  out_ui.rect(rx0 + 14.0f, filter_y0, rx0 + rw - 14.0f, filter_y0 + filter_h,
              make_filtered ? ui::fade(accent, 0.24) : ui::rgba(22, 30, 44, 232), 4.0f);
  out_ui.frame(rx0 + 14.0f, filter_y0, rx0 + rw - 14.0f, filter_y0 + filter_h,
               make_filtered ? ui::fade(accent, 0.78) : ui::rgba(255, 255, 255, 36), 1.0f, 4.0f);

  ui::TextStyle fl_st{};
  fl_st.size = 8.8f;
  fl_st.color = make_filtered ? ui::rgba(255, 255, 255, 255) : ui::rgba(196, 212, 230, 240);
  fl_st.font = ui::Font::kD;
  draw_fitted_text(out_ui, rx0 + 24.0f, filter_y0 + 8.5f, "MAKE: " + cur_make, fl_st, rw - 134.0f, 7.2f);

  char fcnt[32];
  std::snprintf(fcnt, sizeof(fcnt), "< %zu CARS >", vis.size());
  ui::TextStyle fr_st{};
  fr_st.size = 8.5f;
  fr_st.color = make_filtered ? ui::rgba(252, 212, 86, 255) : ui::rgba(148, 170, 196, 230);
  fr_st.align = ui::Align::kRight;
  fr_st.font = ui::Font::kD;
  draw_fitted_text(out_ui, rx0 + rw - 24.0f, filter_y0 + 8.5f, fcnt, fr_st, 96.0f, 7.0f);

  out_ui.rect(rx0 + 14.0f, filter_y0 + filter_h + 4.0f, rx0 + rw - 14.0f, filter_y0 + filter_h + 5.0f,
              ui::rgba(255, 255, 255, 28));

  const float list_y0 = tab_y0 + tab_h + 40.0f;
  const size_t max_vis = 8;
  const float row_step = 60.0f;
  const float row_h = 54.0f;
  const size_t win_start = (garage_cursor_ >= max_vis) ? (garage_cursor_ - max_vis + 1) : 0;

  if (vis.empty()) {
    out_ui.rect(rx0 + 14.0f, list_y0, rx0 + rw - 14.0f, list_y0 + 76.0f, ui::rgba(24, 32, 46, 215), 5.0f);
    out_ui.frame(rx0 + 14.0f, list_y0, rx0 + rw - 14.0f, list_y0 + 76.0f, ui::rgba(255, 255, 255, 28), 1.0f, 5.0f);
    ui::TextStyle em{};
    em.size = 10.5f;
    em.color = ui::rgba(210, 224, 240, 240);
    em.align = ui::Align::kCenter;
    em.font = ui::Font::kE;
    draw_fitted_text(out_ui, rx0 + 0.5f * rw, list_y0 + 22.0f, "NO MATCHING CARS FOR " + cur_make, em, rw - 44.0f,
                     8.0f);
    em.size = 8.5f;
    em.color = ui::rgba(148, 168, 190, 225);
    em.font = ui::Font::kB;
    draw_fitted_text(out_ui, rx0 + 0.5f * rw, list_y0 + 46.0f, "PRESS LEFT / RIGHT TO CHANGE MAKE FILTER", em,
                     rw - 44.0f, 7.2f);
  }

  for (size_t i = 0; i < max_vis && (win_start + i) < vis.size(); ++i) {
    const size_t idx = vis[win_start + i];
    const auto& car = cars_[idx];
    const float y0 = list_y0 + static_cast<float>(i) * row_step;
    const float y1 = y0 + row_h;
    if (y1 > ry1 - 10.0f) break;
    const bool sel = ((win_start + i) == garage_cursor_);
    const bool eq = (idx == active_car_idx_ && car.owned);

    out_ui.rect(rx0 + 14.0f, y0, rx0 + rw - 14.0f, y1,
                sel ? ui::fade(accent, 0.28) : ui::rgba(255, 255, 255, 10), 5.0f);
    if (sel) {
      out_ui.rect(rx0 + 14.0f, y0, rx0 + 19.0f, y1, accent, 2.0f);
      out_ui.frame(rx0 + 14.0f, y0, rx0 + rw - 14.0f, y1, ui::fade(accent, 0.72), 1.0f, 5.0f);
    }

    float badge_x = rx0 + 24.0f;
    if (car.has_make_logo) {
      draw_make_logo_icon(out_ui, rx0 + 24.0f, y0 + 16.0f, 28.0f, 22.0f, car.make_logo_uv);
      badge_x = rx0 + 58.0f;
    }
    draw_class_pi_badge(out_ui, badge_x, y0 + 17.0f, 20.0f, car.class_letter, car.current_pi);

    const float badge_w = (car.class_letter.size() >= 2 ? 30.0f : 24.0f) + 49.0f;
    const float text_x = badge_x + badge_w + 8.0f;
    const float price_w = car.has_make_logo ? 76.0f : 86.0f;
    const float name_max_w = std::max(72.0f, (rx0 + rw - 22.0f) - text_x - price_w - 4.0f);

    ui::TextStyle nm_st{};
    nm_st.size = 11.0f;
    nm_st.color = sel ? ui::rgba(255, 255, 255, 255) : ui::rgba(222, 230, 242, 240);
    nm_st.font = ui::Font::kB;
    draw_fitted_text(out_ui, text_x, y0 + 9.0f, car.display_name, nm_st, name_max_w, 8.2f);

    ui::TextStyle mk_st{};
    mk_st.size = 8.5f;
    mk_st.color = ui::rgba(154, 174, 196, 225);
    mk_st.font = ui::Font::kB;
    const std::string sub = std::to_string(car.year) + " " + car.make_name;
    draw_fitted_text(out_ui, text_x, y0 + 29.0f, sub, mk_st, name_max_w, 7.2f);

    ui::TextStyle pr_st{};
    pr_st.size = 9.5f;
    pr_st.align = ui::Align::kRight;
    pr_st.font = ui::Font::kD;
    std::string tag;
    if (eq) {
      tag = "ACTIVE";
      pr_st.color = ui::rgba(110, 236, 152, 255);
    } else if (car.owned) {
      tag = "OWNED";
      pr_st.color = ui::rgba(140, 206, 252, 245);
    } else {
      tag = format_credits(car.price_cr);
      pr_st.color = (credits_ >= car.price_cr) ? ui::rgba(252, 212, 86, 255) : ui::rgba(236, 108, 102, 240);
    }
    draw_fitted_text(out_ui, rx0 + rw - 22.0f, y0 + 20.0f, tag, pr_st, price_w, 7.5f);
  }

  // Right-hand Car Spec & Stat Card for highlighted car.
  const float cw = std::min(292.0f, vw * 0.25f);
  const float cx0 = vw - 20.0f - cw;
  const float cy0 = 68.0f;
  if (!vis.empty() && cx0 > rx0 + rw + 100.0f) {
    const size_t idx = vis[garage_cursor_];
    const auto& car = cars_[idx];
    const float ch = garage_detail_card_height(car.has_thumb, is_fm4());

    out_ui.shadow(cx0, cy0, cx0 + cw, cy0 + ch, ui::rgba(0, 0, 0, 120), 8.0f, 8.0f);
    out_ui.rect(cx0, cy0, cx0 + cw, cy0 + ch, card_bg_top(), 8.0f, card_bg_bottom());
    out_ui.frame(cx0, cy0, cx0 + cw, cy0 + ch, card_border_color(), 1.0f, 8.0f);
    out_ui.rect(cx0 + cw - 4.0f, cy0, cx0 + cw, cy0 + ch, accent, 2.0f);

    float y_off = 0.0f;
    float title_x = cx0 + 18.0f;
    float title_max_w = cw - 38.0f;
    if (car.has_thumb) {
      const float thumb_w = std::min(240.0f, cw - 36.0f);
      const float thumb_h = std::round(thumb_w * 9.0f / 16.0f);
      const float tx0 = cx0 + 0.5f * (cw - thumb_w);
      const float ty0 = cy0 + 14.0f;
      draw_car_thumbnail_banner(out_ui, tx0, ty0, thumb_w, thumb_h, car.thumb_uv,
                                car.has_make_logo ? &car.make_logo_uv : nullptr);
      y_off = thumb_h + 10.0f;
    } else if (car.has_make_logo) {
      draw_make_logo_icon(out_ui, cx0 + 18.0f, cy0 + 22.0f, 28.0f, 22.0f, car.make_logo_uv);
      title_x = cx0 + 52.0f;
      title_max_w = cw - 72.0f;
    }

    ui::TextStyle mk_st{};
    mk_st.size = 9.5f;
    mk_st.color = accent;
    mk_st.font = ui::Font::kB;
    draw_fitted_text(out_ui, title_x, cy0 + y_off + 16.0f,
                     std::to_string(car.year) + " " + upper_ascii(car.make_name), mk_st, title_max_w, 7.5f);

    ui::TextStyle nm_st{};
    nm_st.size = 14.0f;
    nm_st.color = ui::rgba(252, 253, 255, 255);
    nm_st.font = ui::Font::kE;
    draw_fitted_text(out_ui, title_x, cy0 + y_off + 34.0f, car.display_name, nm_st, title_max_w, 9.0f);

    draw_class_pi_badge(out_ui, cx0 + 18.0f, cy0 + y_off + 62.0f, 24.0f, car.class_letter, car.current_pi);

    ui::TextStyle own_st{};
    own_st.size = 10.5f;
    own_st.align = ui::Align::kRight;
    own_st.font = ui::Font::kD;
    if (car.owned) {
      own_st.color = ui::rgba(116, 232, 154, 255);
      draw_fitted_text(out_ui, cx0 + cw - 18.0f, cy0 + y_off + 68.0f,
                       (idx == active_car_idx_) ? "EQUIPPED" : "OWNED", own_st, cw - 120.0f, 8.0f);
    } else {
      own_st.color = ui::rgba(252, 212, 86, 255);
      draw_fitted_text(out_ui, cx0 + cw - 18.0f, cy0 + y_off + 68.0f, format_credits(car.price_cr), own_st,
                       cw - 120.0f, 8.0f);
    }

    out_ui.rect(cx0 + 18.0f, cy0 + y_off + 100.0f, cx0 + cw - 18.0f, cy0 + y_off + 101.0f,
                ui::rgba(255, 255, 255, 28));
    render_stat_bars(out_ui, cx0 + 18.0f, cy0 + y_off + 114.0f, cw - 36.0f, car.stats_0_10);

    // Media code & base PI info line.
    char mline[96];
    std::snprintf(mline, sizeof(mline), "STOCK PI %d  -  %s", car.base_pi, car.media_name.c_str());
    ui::TextStyle mst{};
    mst.size = 8.5f;
    mst.color = ui::rgba(148, 166, 188, 220);
    mst.font = ui::Font::kB;
    draw_fitted_text(out_ui, cx0 + 18.0f, cy0 + y_off + 252.0f, mline, mst, cw - 36.0f, 7.2f);

    // FM4 Manufacturer Affinity & FM3 Loyalty readout inside Garage Spec Card.
    if (is_fm4()) {
      const uint32_t secondary = secondary_color();
      const float aff_y0 = cy0 + y_off + 276.0f;
      const float aff_y1 = aff_y0 + 54.0f;
      out_ui.rect(cx0 + 18.0f, aff_y0, cx0 + cw - 18.0f, aff_y1, ui::rgba(22, 29, 42, 228), 5.0f);
      out_ui.frame(cx0 + 18.0f, aff_y0, cx0 + cw - 18.0f, aff_y1, ui::fade(secondary, 0.34), 1.0f, 5.0f);

      ui::TextStyle ast{};
      ast.size = 8.5f;
      ast.color = secondary;
      ast.font = ui::Font::kB;
      draw_fitted_text(out_ui, cx0 + 26.0f, aff_y0 + 9.0f, format_fm4_status_line(), ast, cw - 52.0f, 7.2f);

      ui::TextStyle d2{};
      d2.size = 8.8f;
      d2.color = context_.fm4_affinity_discount_pct >= 100 ? ui::rgba(116, 236, 158, 255) : ui::rgba(252, 212, 86, 245);
      d2.font = ui::Font::kD;
      std::string disc_line = context_.fm4_affinity_discount_pct >= 100
                                  ? std::string("UPGRADE PARTS: 100% FREE (AFFINITY LV 4+)")
                                  : ("UPGRADE PARTS DISCOUNT: -" + std::to_string(context_.fm4_affinity_discount_pct) + "%");
      draw_fitted_text(out_ui, cx0 + 26.0f, aff_y0 + 30.0f, disc_line, d2, cw - 52.0f, 7.2f);
    }

    // Action CTA button at bottom of spec card.
    const float by0 = cy0 + ch - 62.0f;
    const float by1 = cy0 + ch - 18.0f;
    uint32_t btn_col = accent;
    std::string btn_txt;
    if (car.owned && idx == active_car_idx_) {
      btn_col = ui::rgba(46, 154, 92, 235);
      btn_txt = "ACTIVE SHOWROOM CAR";
    } else if (car.owned) {
      btn_col = accent;
      btn_txt = "ENTER - SELECT & DRIVE";
    } else if (credits_ >= car.price_cr) {
      btn_col = accent;
      btn_txt = "ENTER - BUY " + format_credits(car.price_cr);
    } else {
      btn_col = ui::rgba(124, 42, 46, 225);
      btn_txt = "INSUFFICIENT CREDITS";
    }
    out_ui.rect(cx0 + 18.0f, by0, cx0 + cw - 18.0f, by1, btn_col, 5.0f);
    ui::TextStyle bst{};
    bst.size = 10.5f;
    bst.color = ui::rgba(255, 255, 255, 255);
    bst.align = ui::Align::kCenter;
    bst.font = ui::Font::kE;
    draw_fitted_text(out_ui, cx0 + 0.5f * cw, by0 + 16.0f, btn_txt, bst, cw - 46.0f, 8.0f);

    // FH2 3D Autoshow Turntable launch button cleanly beneath right spec card.
    if (is_fh2()) {
      const float sh_y0 = cy0 + ch + 10.0f;
      const float sh_h = 34.0f;
      if (sh_y0 + sh_h <= vh - 46.0f) {
        out_ui.shadow(cx0, sh_y0, cx0 + cw, sh_y0 + sh_h, ui::rgba(0, 0, 0, 100), 5.0f, 5.0f);
        out_ui.rect(cx0, sh_y0, cx0 + cw, sh_y0 + sh_h, ui::rgba(18, 28, 44, 236), 5.0f, ui::rgba(12, 18, 30, 242));
        out_ui.frame(cx0, sh_y0, cx0 + cw, sh_y0 + sh_h, ui::rgba(36, 214, 244, 180), 1.2f, 5.0f);
        ui::TextStyle sh_st{};
        sh_st.size = 9.8f;
        sh_st.color = ui::rgba(232, 248, 255, 255);
        sh_st.align = ui::Align::kCenter;
        sh_st.font = ui::Font::kE;
        draw_fitted_text(out_ui, cx0 + 0.5f * cw, sh_y0 + 11.5f, "3D AUTOSHOW TURNTABLE", sh_st, cw - 24.0f, 7.5f);
      }

      // Optional FH2 Restored Barn Find Claim CTA cleanly beneath Turntable button.
      const int claim_slot = first_claimable_barn_find_slot();
      if (claim_slot >= 0) {
        const float bf_y0 = sh_y0 + sh_h + 10.0f;
        const float bf_h = 54.0f;
        if (bf_y0 + bf_h <= vh - 46.0f) {
          const auto& barn = fh2_barn_finds_[static_cast<size_t>(claim_slot)];
          const uint32_t gold = ui::rgba(250, 204, 58, 255);
          out_ui.shadow(cx0, bf_y0, cx0 + cw, bf_y0 + bf_h, ui::rgba(0, 0, 0, 100), 5.0f, 5.0f);
          out_ui.rect(cx0, bf_y0, cx0 + cw, bf_y0 + bf_h, ui::rgba(36, 98, 62, 238), 5.0f, ui::rgba(22, 68, 44, 242));
          out_ui.frame(cx0, bf_y0, cx0 + cw, bf_y0 + bf_h, gold, 1.4f, 5.0f);

          ui::TextStyle btag{};
          btag.size = 8.0f;
          btag.color = gold;
          btag.align = ui::Align::kCenter;
          btag.font = ui::Font::kD;
          draw_fitted_text(out_ui, cx0 + 0.5f * cw, bf_y0 + 9.0f, "BARN FIND RESTORED - CLICK TO CLAIM", btag,
                           cw - 24.0f, 6.8f);

          ui::TextStyle bnm{};
          bnm.size = 10.5f;
          bnm.color = ui::rgba(255, 255, 255, 255);
          bnm.align = ui::Align::kCenter;
          bnm.font = ui::Font::kE;
          draw_fitted_text(out_ui, cx0 + 0.5f * cw, bf_y0 + 27.0f, barn.name, bnm, cw - 24.0f, 7.8f);
        }
      }
    }
  }
}

void MultiGameShell::render_upgrade_tuning(ui::List& out_ui, float vw, float vh) const {
  const uint32_t accent = accent_color();
  const ShellCarEntry* car = active_car();

  const float rx0 = 20.0f;
  const float ry0 = 68.0f;
  const float rw = std::min(404.0f, vw * 0.34f);
  const float ry1 = vh - 48.0f;
  out_ui.shadow(rx0, ry0, rx0 + rw, ry1, ui::rgba(0, 0, 0, 128), 8.0f, 8.0f);
  out_ui.rect(rx0, ry0, rx0 + rw, ry1, card_bg_top(), 8.0f, card_bg_bottom());
  out_ui.frame(rx0, ry0, rx0 + rw, ry1, card_border_color(), 1.0f, 8.0f);
  out_ui.rect(rx0, ry0, rx0 + 4.0f, ry1, accent, 2.0f);

  // Tabs: UPGRADES (0) / TUNING (1).
  const float tab_y0 = ry0 + 14.0f;
  const float tab_h = 30.0f;
  const float tab_w = 0.5f * (rw - 36.0f);
  for (int t = 0; t < 2; ++t) {
    const float tx0 = rx0 + 14.0f + static_cast<float>(t) * (tab_w + 8.0f);
    const bool active = (upgrade_tab_ == t);
    out_ui.rect(tx0, tab_y0, tx0 + tab_w, tab_y0 + tab_h,
                active ? accent : ui::rgba(28, 36, 50, 225), 4.0f);
    ui::TextStyle tst{};
    tst.size = 11.0f;
    tst.color = active ? ui::rgba(255, 255, 255, 255) : ui::rgba(176, 192, 212, 230);
    tst.align = ui::Align::kCenter;
    tst.font = ui::Font::kE;
    draw_fitted_text(out_ui, tx0 + 0.5f * tab_w, tab_y0 + 9.5f, (t == 0) ? "UPGRADES" : "TUNING", tst, tab_w - 12.0f,
                     8.0f);
  }
  out_ui.rect(rx0 + 14.0f, tab_y0 + tab_h + 10.0f, rx0 + rw - 14.0f, tab_y0 + tab_h + 11.0f,
              ui::rgba(255, 255, 255, 28));

  const float list_y0 = tab_y0 + tab_h + 18.0f;

  if (upgrade_tab_ == 0) {
    constexpr size_t kVisibleUpgradeRows = 8;
    const size_t scroll_offset =
        (upgrade_cursor_ >= kVisibleUpgradeRows) ? (upgrade_cursor_ - kVisibleUpgradeRows + 1) : 0;
    const float row_step = 65.0f;
    const float row_h = 58.0f;
    for (size_t v = 0; v < kVisibleUpgradeRows && (scroll_offset + v) < kUpgradeCategoryCount; ++v) {
      const size_t c = scroll_offset + v;
      const float y0 = list_y0 + static_cast<float>(v) * row_step;
      const float y1 = y0 + row_h;
      if (y1 > ry1 - 8.0f) break;
      const bool sel = (c == upgrade_cursor_);
      const int tier = upgrade_tier(c);
      const int max_lv = max_upgrade_level(c);

      out_ui.rect(rx0 + 14.0f, y0, rx0 + rw - 14.0f, y1,
                  sel ? ui::fade(accent, 0.28) : ui::rgba(255, 255, 255, 10), 5.0f);
      if (sel) {
        out_ui.rect(rx0 + 14.0f, y0, rx0 + 19.0f, y1, accent, 2.0f);
        out_ui.frame(rx0 + 14.0f, y0, rx0 + rw - 14.0f, y1, ui::fade(accent, 0.72), 1.0f, 5.0f);
      }

      ui::TextStyle cst{};
      cst.size = 11.5f;
      cst.color = sel ? ui::rgba(255, 255, 255, 255) : ui::rgba(220, 228, 240, 240);
      cst.font = ui::Font::kE;
      draw_fitted_text(out_ui, rx0 + 26.0f, y0 + 9.0f, kUpgradeSpecs[c].name, cst, rw - 168.0f, 8.5f);

      // Tier pips (capped visually at 3 pips).
      const int pip_count = std::clamp(max_lv, 1, kMaxUpgradeTier);
      for (int p = 0; p < pip_count; ++p) {
        const float px0 = rx0 + 26.0f + static_cast<float>(p) * 28.0f;
        const bool installed = (p < tier);
        out_ui.rect(px0, y0 + 34.0f, px0 + 22.0f, y0 + 42.0f,
                    installed ? ui::rgba(92, 224, 142, 245) : ui::rgba(46, 56, 72, 220), 2.0f);
      }

      std::string tier_lbl;
      if (const ShellUpgradeOption* fitted_opt = find_catalog_option(c, tier);
          fitted_opt && !fitted_opt->label.empty()) {
        tier_lbl = upper_ascii(fitted_opt->label);
      } else if (c == static_cast<size_t>(UpgradeCategory::kEngineSwap)) {
        tier_lbl = kEngineSwapTierNames[static_cast<size_t>(std::clamp(tier, 0, 3))];
      } else if (c == static_cast<size_t>(UpgradeCategory::kDrivetrainSwap)) {
        tier_lbl = kDrivetrainSwapTierNames[static_cast<size_t>(std::clamp(tier, 0, 3))];
      } else if (c == static_cast<size_t>(UpgradeCategory::kAspirationSwap)) {
        tier_lbl = kAspirationSwapTierNames[static_cast<size_t>(std::clamp(tier, 0, 3))];
      } else {
        tier_lbl = kTierNames[static_cast<size_t>(std::clamp(tier, 0, kMaxUpgradeTier))];
      }

      ui::TextStyle tr_st{};
      tr_st.size = 9.0f;
      tr_st.color = (tier >= max_lv) ? ui::rgba(116, 236, 158, 255) : ui::rgba(176, 194, 214, 235);
      tr_st.font = ui::Font::kB;
      draw_fitted_text(out_ui, rx0 + 116.0f, y0 + 33.5f, tier_lbl, tr_st, 110.0f, 7.2f);

      // Right-aligned next tier cost + PI delta preview.
      ui::TextStyle r1{};
      r1.size = 10.0f;
      r1.align = ui::Align::kRight;
      r1.font = ui::Font::kD;
      if (tier >= max_lv) {
        r1.color = ui::rgba(116, 236, 158, 255);
        draw_fitted_text(out_ui, rx0 + rw - 22.0f, y0 + 12.0f, "MAX TIER", r1, 118.0f, 7.8f);
      } else {
        const uint64_t cost = next_upgrade_cost(c, tier);
        const int delta = next_upgrade_pi_delta(c, tier);
        if (cost == 0) {
          r1.color = ui::rgba(116, 236, 158, 255);
          draw_fitted_text(out_ui, rx0 + rw - 22.0f, y0 + 10.0f, "FREE (100%)", r1, 128.0f, 7.8f);
        } else {
          r1.color = (credits_ >= cost) ? ui::rgba(252, 212, 86, 255) : ui::rgba(236, 108, 102, 240);
          draw_fitted_text(out_ui, rx0 + rw - 22.0f, y0 + 10.0f, format_credits(cost), r1, 128.0f, 7.8f);
        }

        char dbuf[24];
        std::snprintf(dbuf, sizeof(dbuf), "+%d PI", delta);
        ui::TextStyle r2{};
        r2.size = 9.5f;
        r2.color = ui::rgba(116, 236, 158, 250);
        r2.align = ui::Align::kRight;
        r2.font = ui::Font::kD;
        draw_fitted_text(out_ui, rx0 + rw - 22.0f, y0 + 31.0f, dbuf, r2, 96.0f, 7.5f);
      }
    }
  } else {
    // Live Tuning Sliders (16 MotorsportTuning parameters, 7-row scrollable window).
    struct SliderRow {
      const char* name;
      double val;
      double min_v;
      double max_v;
      std::string formatted;
    };
    auto fmt = [](const char* pattern, double v) {
      char buf[32];
      std::snprintf(buf, sizeof(buf), pattern, v);
      return std::string(buf);
    };
    const std::array<SliderRow, kTuningSliderCount> sliders = {{
        {"TYRE PSI FRONT", tuning_.tyre_psi_front, 15.0, 55.0, fmt("%.1f PSI", tuning_.tyre_psi_front)},
        {"TYRE PSI REAR", tuning_.tyre_psi_rear, 15.0, 55.0, fmt("%.1f PSI", tuning_.tyre_psi_rear)},
        {"FINAL DRIVE", tuning_.final_drive, 2.20, 6.10, fmt("%.2f :1", tuning_.final_drive)},
        {"DOWNFORCE FRONT", tuning_.downforce_front_n, 100.0, 1800.0, fmt("%.0f N", tuning_.downforce_front_n)},
        {"DOWNFORCE REAR", tuning_.downforce_rear_n, 150.0, 2400.0, fmt("%.0f N", tuning_.downforce_rear_n)},
        {"BRAKE BALANCE", tuning_.brake_balance_front, 0.30, 0.75,
         fmt("%.0f%% F", tuning_.brake_balance_front * 100.0)},
        {"DIFF ACCEL REAR", tuning_.diff_accel_rear, 0.00, 1.00, fmt("%.0f%%", tuning_.diff_accel_rear * 100.0)},
        {"CAMBER FRONT", tuning_.camber_front_deg, -5.0, 5.0, fmt("%.1f DEG", tuning_.camber_front_deg)},
        {"CAMBER REAR", tuning_.camber_rear_deg, -5.0, 5.0, fmt("%.1f DEG", tuning_.camber_rear_deg)},
        {"ARB FRONT", tuning_.arb_front, 1.0, 65.0, fmt("%.1f", tuning_.arb_front)},
        {"ARB REAR", tuning_.arb_rear, 1.0, 65.0, fmt("%.1f", tuning_.arb_rear)},
        {"SPRING FRONT", tuning_.spring_front_n_per_mm, 40.0, 260.0, fmt("%.0f N/MM", tuning_.spring_front_n_per_mm)},
        {"SPRING REAR", tuning_.spring_rear_n_per_mm, 40.0, 260.0, fmt("%.0f N/MM", tuning_.spring_rear_n_per_mm)},
        {"RIDE HEIGHT F", tuning_.ride_height_front_m, -0.06, 0.06,
         fmt("%+.0f MM", tuning_.ride_height_front_m * 1000.0)},
        {"DIFF DECEL REAR", tuning_.diff_decel_rear, 0.00, 1.00, fmt("%.0f%%", tuning_.diff_decel_rear * 100.0)},
        {"DIFF CENTER SPLIT", tuning_.diff_center_split, 0.00, 1.00,
         fmt("%.0f%% R", tuning_.diff_center_split * 100.0)},
    }};

    constexpr size_t kVisibleTuningRows = 7;
    const size_t scroll_offset = (tuning_cursor_ >= kVisibleTuningRows) ? (tuning_cursor_ - kVisibleTuningRows + 1) : 0;
    const float row_step = 73.0f;
    const float row_h = 65.0f;
    for (size_t v = 0; v < kVisibleTuningRows && (scroll_offset + v) < sliders.size(); ++v) {
      const size_t i = scroll_offset + v;
      const float y0 = list_y0 + static_cast<float>(v) * row_step;
      const float y1 = y0 + row_h;
      if (y1 > ry1 - 8.0f) break;
      const bool sel = (i == tuning_cursor_);

      out_ui.rect(rx0 + 14.0f, y0, rx0 + rw - 14.0f, y1,
                  sel ? ui::fade(accent, 0.28) : ui::rgba(255, 255, 255, 10), 5.0f);
      if (sel) {
        out_ui.rect(rx0 + 14.0f, y0, rx0 + 19.0f, y1, accent, 2.0f);
        out_ui.frame(rx0 + 14.0f, y0, rx0 + rw - 14.0f, y1, ui::fade(accent, 0.72), 1.0f, 5.0f);
      }

      ui::TextStyle nst{};
      nst.size = 10.5f;
      nst.color = sel ? ui::rgba(255, 255, 255, 255) : ui::rgba(210, 222, 236, 238);
      nst.font = ui::Font::kB;
      draw_fitted_text(out_ui, rx0 + 26.0f, y0 + 10.0f, sliders[i].name, nst, rw - 160.0f, 8.0f);

      ui::TextStyle vst{};
      vst.size = 11.0f;
      vst.color = sel ? ui::rgba(252, 212, 86, 255) : ui::rgba(232, 240, 250, 245);
      vst.align = ui::Align::kRight;
      vst.font = ui::Font::kD;
      const std::string vstr = sel ? ("< " + sliders[i].formatted + " >") : sliders[i].formatted;
      draw_fitted_text(out_ui, rx0 + rw - 22.0f, y0 + 10.0f, vstr, vst, 128.0f, 8.0f);

      const float sx0 = rx0 + 26.0f;
      const float sx1 = rx0 + rw - 24.0f;
      const float sy = y0 + 38.0f;
      const float span = std::max(1e-6f, static_cast<float>(sliders[i].max_v - sliders[i].min_v));
      const float t = std::clamp(static_cast<float>(sliders[i].val - sliders[i].min_v) / span, 0.0f, 1.0f);
      out_ui.rect(sx0, sy, sx1, sy + 8.0f, ui::rgba(36, 46, 62, 230), 3.0f);
      out_ui.rect(sx0, sy, sx0 + (sx1 - sx0) * t, sy + 8.0f, accent, 3.0f);
      const float knob_x = sx0 + (sx1 - sx0) * t;
      out_ui.rect(knob_x - 3.0f, sy - 3.0f, knob_x + 3.0f, sy + 11.0f, ui::rgba(252, 253, 255, 255), 2.0f);
    }
  }

  // Right Performance & Live Benchmark Card.
  const float cw = std::min(300.0f, vw * 0.25f);
  const float cx0 = vw - 20.0f - cw;
  const float cy0 = 68.0f;
  const float ch = 472.0f;
  if (cx0 > rx0 + rw + 80.0f) {
    out_ui.shadow(cx0, cy0, cx0 + cw, cy0 + ch, ui::rgba(0, 0, 0, 120), 8.0f, 8.0f);
    out_ui.rect(cx0, cy0, cx0 + cw, cy0 + ch, card_bg_top(), 8.0f, card_bg_bottom());
    out_ui.frame(cx0, cy0, cx0 + cw, cy0 + ch, card_border_color(), 1.0f, 8.0f);
    out_ui.rect(cx0 + cw - 4.0f, cy0, cx0 + cw, cy0 + ch, accent, 2.0f);

    ui::TextStyle tag_st{};
    tag_st.size = 9.0f;
    tag_st.color = accent;
    tag_st.font = ui::Font::kE;
    draw_fitted_text(out_ui, cx0 + 18.0f, cy0 + 16.0f, (upgrade_tab_ == 0) ? "UPGRADE PREVIEW" : "LIVE BENCHMARKS",
                     tag_st, cw - 38.0f, 7.5f);

    const std::string cname = car ? car->display_name : std::string("ACTIVE VEHICLE");
    float name_x = cx0 + 18.0f;
    float name_max_w = cw - 38.0f;
    if (car != nullptr && car->has_make_logo) {
      draw_make_logo_icon(out_ui, cx0 + 18.0f, cy0 + 31.0f, 28.0f, 22.0f, car->make_logo_uv);
      name_x = cx0 + 52.0f;
      name_max_w = cw - 72.0f;
    }
    ui::TextStyle nm_st{};
    nm_st.size = 13.0f;
    nm_st.color = ui::rgba(250, 252, 255, 255);
    nm_st.font = ui::Font::kE;
    draw_fitted_text(out_ui, name_x, cy0 + 35.0f, cname, nm_st, name_max_w, 8.5f);

    const int cur_pi = active_car_pi();
    const std::string cur_cls = class_letter_for_pi(game_id_, cur_pi);
    draw_class_pi_badge(out_ui, cx0 + 18.0f, cy0 + 60.0f, 22.0f, cur_cls, cur_pi);

    std::array<float, 5> cur_stats = car ? car->stats_0_10 : std::array<float, 5>{6.5f, 6.2f, 6.8f, 6.4f, 6.0f};
    std::array<float, 5> next_stats = cur_stats;
    bool have_preview = false;

    if (upgrade_tab_ == 0) {
      const int tier = upgrade_tier(upgrade_cursor_);
      const int max_lv = max_upgrade_level(upgrade_cursor_);
      if (tier < max_lv) {
        const int delta = next_upgrade_pi_delta(upgrade_cursor_, tier);
        const int proj_pi = std::clamp(cur_pi + delta, 100, 999);
        const std::string proj_cls = class_letter_for_pi(game_id_, proj_pi);

        ui::TextStyle arr_st{};
        arr_st.size = 12.0f;
        arr_st.color = ui::rgba(116, 238, 158, 255);
        arr_st.font = ui::Font::kD;
        draw_fitted_text(out_ui, cx0 + 100.0f, cy0 + 64.0f, "->", arr_st, 22.0f, 8.5f);
        draw_class_pi_badge(out_ui, cx0 + 124.0f, cy0 + 60.0f, 22.0f, proj_cls, proj_pi);

        char dtxt[32];
        std::snprintf(dtxt, sizeof(dtxt), "+%d PI", delta);
        ui::TextStyle dst{};
        dst.size = 11.0f;
        dst.color = ui::rgba(116, 238, 158, 255);
        dst.align = ui::Align::kRight;
        dst.font = ui::Font::kD;
        draw_fitted_text(out_ui, cx0 + cw - 18.0f, cy0 + 65.0f, dtxt, dst, 64.0f, 8.0f);

        const float step_frac = 1.0f / static_cast<float>(std::max(1, max_lv));
        for (size_t s = 0; s < 5; ++s) {
          next_stats[s] = std::clamp(cur_stats[s] + kUpgradeSpecs[upgrade_cursor_].max_stat_bonus[s] * step_frac,
                                     1.0f, 10.0f);
        }
        have_preview = true;
      }

      const ShellUpgradeOption* next_opt = find_catalog_option(upgrade_cursor_, tier + 1);
      const std::string desc_str = (next_opt && !next_opt->description.empty())
                                       ? upper_ascii(next_opt->description)
                                       : std::string(kUpgradeSpecs[upgrade_cursor_].short_desc);
      ui::TextStyle desc_st{};
      desc_st.size = 8.8f;
      desc_st.color = ui::rgba(164, 184, 206, 235);
      desc_st.font = ui::Font::kB;
      draw_fitted_text(out_ui, cx0 + 18.0f, cy0 + 94.0f, desc_str, desc_st, cw - 36.0f, 7.2f);
    }

    out_ui.rect(cx0 + 18.0f, cy0 + 114.0f, cx0 + cw - 18.0f, cy0 + 115.0f, ui::rgba(255, 255, 255, 28));
    render_stat_bars(out_ui, cx0 + 18.0f, cy0 + 128.0f, cw - 36.0f, cur_stats,
                     have_preview ? &next_stats : nullptr);

    out_ui.rect(cx0 + 18.0f, cy0 + 266.0f, cx0 + cw - 18.0f, cy0 + 267.0f, ui::rgba(255, 255, 255, 28));

    // Live Telemetry Benchmarks section (0-100 km/h, Top Speed, Lat G, PI).
    const BenchmarkReadout bm = compute_live_benchmarks(car);
    auto draw_bm = [&](float y, const char* k, const std::string& v, uint32_t vcol) {
      ui::TextStyle kst{};
      kst.size = 9.5f;
      kst.color = ui::rgba(156, 174, 196, 232);
      kst.font = ui::Font::kB;
      draw_fitted_text(out_ui, cx0 + 18.0f, y, k, kst, cw * 0.44f, 7.5f);
      ui::TextStyle vst{};
      vst.size = 11.5f;
      vst.color = vcol;
      vst.align = ui::Align::kRight;
      vst.font = ui::Font::kD;
      draw_fitted_text(out_ui, cx0 + cw - 18.0f, y - 1.0f, v, vst, cw * 0.48f, 8.0f);
    };
    char b0[32], b1[32], b2[32], b3[32];
    std::snprintf(b0, sizeof(b0), "%.2f S", bm.zero_to_100_s);
    std::snprintf(b1, sizeof(b1), "%.0f KM/H", bm.top_speed_kmh);
    std::snprintf(b2, sizeof(b2), "%.2f G", bm.lat_g_120);
    std::snprintf(b3, sizeof(b3), "%s %d", bm.class_letter.c_str(), bm.pi);

    draw_bm(cy0 + 282.0f, "0-100 KM/H", b0, ui::rgba(248, 250, 255, 255));
    draw_bm(cy0 + 312.0f, "TOP SPEED", b1, ui::rgba(248, 250, 255, 255));
    draw_bm(cy0 + 342.0f, "LATERAL G", b2, ui::rgba(124, 216, 252, 255));
    draw_bm(cy0 + 372.0f, "CLASS / PI", b3, ui::rgba(252, 212, 86, 255));

    // Action prompt button.
    const float by0 = cy0 + ch - 58.0f;
    const float by1 = cy0 + ch - 18.0f;
    out_ui.rect(cx0 + 18.0f, by0, cx0 + cw - 18.0f, by1, accent, 5.0f);
    ui::TextStyle bst{};
    bst.size = 10.5f;
    bst.color = ui::rgba(255, 255, 255, 255);
    bst.align = ui::Align::kCenter;
    bst.font = ui::Font::kE;
    const char* action_lbl = (upgrade_tab_ == 0) ? "ENTER - BUY & INSTALL" : "ENTER - SAVE & APPLY";
    draw_fitted_text(out_ui, cx0 + 0.5f * cw, by0 + 14.0f, action_lbl, bst, cw - 44.0f, 8.0f);
  }
}

void MultiGameShell::render_pre_race(ui::List& out_ui, float vw, float vh, std::string_view track_label) const {
  const uint32_t accent = accent_color();
  const ShellEventEntry* ev = selected_event();
  const ShellCarEntry* car = active_car();

  const float mw = std::min(808.0f, vw - 48.0f);
  const float mh = std::min(556.0f, vh - 120.0f);
  const float mx0 = 0.5f * (vw - mw);
  const float my0 = 0.5f * (vh - mh) + 10.0f;
  const float mx1 = mx0 + mw;
  const float my1 = my0 + mh;

  out_ui.shadow(mx0, my0, mx1, my1, ui::rgba(0, 0, 0, 155), 10.0f, 8.0f);
  out_ui.rect(mx0, my0, mx1, my1, ui::rgba(12, 17, 27, 240), 10.0f, ui::rgba(9, 13, 21, 246));
  out_ui.frame(mx0, my0, mx1, my1, ui::rgba(255, 255, 255, 38), 1.0f, 10.0f);

  // Accent header band.
  const float hdr_h = 64.0f;
  out_ui.rect(mx0, my0, mx1, my0 + hdr_h, accent, 8.0f, ui::fade(accent, 0.80));
  out_ui.rect(mx0, my0 + hdr_h - 8.0f, mx1, my0 + hdr_h, ui::fade(accent, 0.85));

  const std::string ev_title = ev ? ev->title : (is_fh2() ? "HORIZON EXHIBITION" : "FREE PLAY RACE");
  const std::string ev_sub = ev ? ev->subtitle
                                : (std::string(track_label.empty() ? "CIRCUIT" : track_label) + " - 3 LAPS");

  ui::TextStyle h1{};
  h1.size = 15.5f;
  h1.color = ui::rgba(255, 255, 255, 255);
  h1.font = ui::Font::kE;
  draw_fitted_text(out_ui, mx0 + 22.0f, my0 + 12.0f, ev_title, h1, mw - 240.0f, 10.5f);

  ui::TextStyle h2{};
  h2.size = 10.0f;
  h2.color = ui::rgba(255, 244, 236, 235);
  h2.font = ui::Font::kB;
  draw_fitted_text(out_ui, mx0 + 22.0f, my0 + 36.0f, ev_sub, h2, mw - 240.0f, 7.8f);

  // Right header CR bonus badge.
  const int bonus_pct = assist_cr_bonus_pct();
  char bbuf[40];
  std::snprintf(bbuf, sizeof(bbuf), "ASSISTS +%d%% CR", bonus_pct);
  out_ui.rect(mx1 - 184.0f, my0 + 16.0f, mx1 - 20.0f, my0 + 48.0f, ui::rgba(12, 16, 24, 210), 5.0f);
  ui::TextStyle bst{};
  bst.size = 11.0f;
  bst.color = ui::rgba(252, 216, 92, 255);
  bst.align = ui::Align::kCenter;
  bst.font = ui::Font::kD;
  draw_fitted_text(out_ui, mx1 - 102.0f, my0 + 26.0f, bbuf, bst, 152.0f, 8.0f);

  // Two-column split.
  const float body_y0 = my0 + hdr_h + 18.0f;
  const float body_y1 = my1 - 18.0f;
  const float col_gap = 28.0f;
  const float col_w = 0.5f * (mw - 44.0f - col_gap);
  const float lx0 = mx0 + 22.0f;
  const float rx0 = lx0 + col_w + col_gap;
  const float div_x = lx0 + col_w + 0.5f * col_gap;
  out_ui.rect(div_x, body_y0, div_x + 1.0f, body_y1, ui::rgba(255, 255, 255, 28));

  // Left Column: Starting Grid Preview (P1..P8).
  ui::TextStyle sec_st{};
  sec_st.size = 10.5f;
  sec_st.color = accent;
  sec_st.font = ui::Font::kE;
  draw_fitted_text(out_ui, lx0, body_y0, "STARTING GRID (8 CARS)", sec_st, col_w, 8.0f);

  static constexpr std::array<const char*, 8> kRivalNames = {
      "M. ROSSI", "A. TAKAHASHI", "L. LAURENT", "D. VANCE",
      "K. WEBER", "S. MORETTI",   "PLAYER",     "R. SATO",
  };
  const int player_pi = active_car_pi();
  const float grid_y0 = body_y0 + 24.0f;
  const float grid_step = 46.0f;
  const float grid_h = 40.0f;
  for (size_t i = 0; i < 8; ++i) {
    const float y0 = grid_y0 + static_cast<float>(i) * grid_step;
    if (y0 + grid_h > body_y1 - 48.0f) break;
    const bool is_player = (i == 6);
    out_ui.rect(lx0, y0, lx0 + col_w, y0 + grid_h,
                is_player ? ui::fade(accent, 0.28) : ui::rgba(255, 255, 255, 10), 4.0f);
    if (is_player) {
      out_ui.rect(lx0, y0, lx0 + 4.0f, y0 + grid_h, accent, 2.0f);
    }

    char pstr[16];
    std::snprintf(pstr, sizeof(pstr), "P%zu", i + 1);
    ui::TextStyle pst{};
    pst.size = 11.0f;
    pst.color = is_player ? ui::rgba(255, 255, 255, 255) : ui::rgba(164, 182, 204, 235);
    pst.font = ui::Font::kD;
    draw_fitted_text(out_ui, lx0 + 12.0f, y0 + 13.0f, pstr, pst, 28.0f, 8.0f);

    float drv_x = lx0 + 44.0f;
    float drv_max_w = col_w - 134.0f;
    if (is_player && car != nullptr && car->has_make_logo) {
      draw_make_logo_icon(out_ui, lx0 + 42.0f, y0 + 10.0f, 24.0f, 20.0f, car->make_logo_uv);
      drv_x = lx0 + 72.0f;
      drv_max_w = col_w - 164.0f;
    }

    const std::string drv = is_player ? (std::string("PLAYER - ") + (car ? car->display_name : std::string("ACTIVE")))
                                      : std::string(kRivalNames[i]);
    ui::TextStyle dst{};
    dst.size = 10.0f;
    dst.color = is_player ? ui::rgba(255, 255, 255, 255) : ui::rgba(216, 226, 240, 235);
    dst.font = ui::Font::kB;
    draw_fitted_text(out_ui, drv_x, y0 + 13.5f, drv, dst, drv_max_w, 7.5f);

    const int rival_pi = std::clamp(player_pi + (6 - static_cast<int>(i)) * 4, 100, 999);
    const std::string rcls = class_letter_for_pi(game_id_, rival_pi);
    draw_class_pi_badge(out_ui, lx0 + col_w - 88.0f, y0 + 10.0f, 20.0f, rcls, rival_pi);
  }

  // Payout preview footer under starting grid.
  const uint64_t base_cr = ev ? ev->reward_cr : 15000u;
  const uint64_t est_cr = base_cr + (base_cr * static_cast<uint64_t>(bonus_pct)) / 100u;
  out_ui.rect(lx0, body_y1 - 40.0f, lx0 + col_w, body_y1, ui::rgba(22, 30, 44, 230), 4.0f);
  ui::TextStyle pay_k{};
  pay_k.size = 9.5f;
  pay_k.color = ui::rgba(170, 188, 210, 235);
  pay_k.font = ui::Font::kB;
  draw_fitted_text(out_ui, lx0 + 12.0f, body_y1 - 25.0f, "EST. 1ST PLACE PAYOUT", pay_k, col_w * 0.52f, 7.5f);
  ui::TextStyle pay_v{};
  pay_v.size = 11.5f;
  pay_v.color = ui::rgba(252, 212, 86, 255);
  pay_v.align = ui::Align::kRight;
  pay_v.font = ui::Font::kD;
  draw_fitted_text(out_ui, lx0 + col_w - 12.0f, body_y1 - 26.0f, format_credits(est_cr), pay_v, col_w * 0.44f, 8.0f);

  // Right Column: Assists & Difficulty Tabs + Toggles + START RACE button.
  const float ptab_w = 0.5f * (col_w - 6.0f);
  for (int pt = 0; pt < 2; ++pt) {
    const float tx0 = rx0 + static_cast<float>(pt) * (ptab_w + 6.0f);
    const bool active = (prerace_tab_ == pt);
    out_ui.rect(tx0, body_y0 - 2.0f, tx0 + ptab_w, body_y0 + 20.0f, active ? accent : ui::rgba(28, 36, 50, 220), 4.0f);
    ui::TextStyle ptst{};
    ptst.size = 9.5f;
    ptst.color = active ? ui::rgba(255, 255, 255, 255) : ui::rgba(176, 192, 212, 230);
    ptst.align = ui::Align::kCenter;
    ptst.font = ui::Font::kE;
    draw_fitted_text(out_ui, tx0 + 0.5f * ptab_w, body_y0 + 4.0f, pt == 0 ? "ASSISTS (TAB)" : "DIFFICULTY (TAB)", ptst,
                     ptab_w - 10.0f, 7.2f);
  }

  struct AssistRow {
    const char* name;
    std::string value;
    std::string bonus_hint;
    bool active_off_bonus;
  };
  const float a_y0 = body_y0 + 26.0f;
  const float btn_h = 68.0f;
  const float btn_y0 = body_y1 - btn_h;
  float sum_y0 = a_y0 + 4.0f * 56.0f + 8.0f;

  if (prerace_tab_ == 0) {
    const std::array<AssistRow, 4> rows = {{
        {"ABS BRAKING", assists_.abs ? "ON" : "OFF", assists_.abs ? "+0% CR" : "+10% CR", !assists_.abs},
        {"TRACTION CONTROL (TCS)", assists_.tcs ? "ON" : "OFF", assists_.tcs ? "+0% CR" : "+10% CR", !assists_.tcs},
        {"STABILITY (STM)", assists_.stm ? "ON" : "OFF", assists_.stm ? "+0% CR" : "+10% CR", !assists_.stm},
        {"BRAKING LINE", suggested_line_label(assists_.suggested_line),
         assists_.suggested_line == SuggestedLineMode::kOff
             ? "+10% CR"
             : (assists_.suggested_line == SuggestedLineMode::kBrakingOnly ? "+5% CR" : "+0% CR"),
         assists_.suggested_line != SuggestedLineMode::kFull},
    }};

    const float a_step = 56.0f;
    const float a_h = 48.0f;
    for (size_t i = 0; i < rows.size(); ++i) {
      const float y0 = a_y0 + static_cast<float>(i) * a_step;
      const bool sel = (prerace_cursor_ == i);
      out_ui.rect(rx0, y0, rx0 + col_w, y0 + a_h, sel ? ui::fade(accent, 0.28) : ui::rgba(255, 255, 255, 10), 5.0f);
      if (sel) {
        out_ui.rect(rx0, y0, rx0 + 4.0f, y0 + a_h, accent, 2.0f);
        out_ui.frame(rx0, y0, rx0 + col_w, y0 + a_h, ui::fade(accent, 0.72), 1.0f, 5.0f);
      }

      ui::TextStyle nst{};
      nst.size = 10.5f;
      nst.color = sel ? ui::rgba(255, 255, 255, 255) : ui::rgba(214, 224, 238, 240);
      nst.font = ui::Font::kE;
      draw_fitted_text(out_ui, rx0 + 14.0f, y0 + 10.0f, rows[i].name, nst, col_w - 122.0f, 8.0f);

      ui::TextStyle hst{};
      hst.size = 8.5f;
      hst.color = rows[i].active_off_bonus ? ui::rgba(116, 236, 158, 245) : ui::rgba(146, 166, 188, 220);
      hst.font = ui::Font::kD;
      draw_fitted_text(out_ui, rx0 + 14.0f, y0 + 29.0f, rows[i].bonus_hint, hst, col_w - 122.0f, 7.2f);

      ui::TextStyle vst{};
      vst.size = 11.0f;
      vst.color = sel ? ui::rgba(252, 212, 86, 255) : ui::rgba(236, 242, 250, 250);
      vst.align = ui::Align::kRight;
      vst.font = ui::Font::kD;
      const std::string val_disp = sel ? ("< " + rows[i].value + " >") : rows[i].value;
      draw_fitted_text(out_ui, rx0 + col_w - 14.0f, y0 + 17.5f, val_disp, vst, 102.0f, 8.0f);
    }
  } else {
    const ShiftingMode sm = assists_.effective_shifting_mode();
    const int ai_tier = std::clamp(static_cast<int>(assists_.ai_difficulty), 0, 7);
    const std::array<AssistRow, 5> rows = {{
        {"STEERING MODE", steering_assist_mode_name(assists_.steering_mode),
         assists_.steering_mode == SteeringAssistMode::kSimulation
             ? "+10% CR"
             : (assists_.steering_mode == SteeringAssistMode::kNormal ? "+5% CR" : "+0% CR"),
         assists_.steering_mode != SteeringAssistMode::kAssisted},
        {"SHIFTING MODE", shifting_mode_name(sm),
         sm == ShiftingMode::kManualWithClutch ? "+10% CR" : (sm == ShiftingMode::kManual ? "+5% CR" : "+0% CR"),
         sm != ShiftingMode::kAutomatic},
        {"DAMAGE & WEAR", damage_mode_name(assists_.damage_mode),
         assists_.damage_mode == DamageMode::kSimulation
             ? "+10% CR"
             : (assists_.damage_mode == DamageMode::kCosmetic ? "+5% CR" : "+0% CR"),
         assists_.damage_mode != DamageMode::kNone},
        {"REWIND", assists_.rewind_enabled ? "ON" : "OFF", assists_.rewind_enabled ? "+0% CR" : "+15% CR",
         !assists_.rewind_enabled},
        {"DRIVATAR AI", ai_difficulty_name(static_cast<uint8_t>(ai_tier)), "+" + std::to_string(ai_tier * 5) + "% CR",
         ai_tier > 0},
    }};

    const float a_step = 48.0f;
    const float a_h = 42.0f;
    sum_y0 = a_y0 + 5.0f * a_step + 6.0f;
    for (size_t i = 0; i < rows.size(); ++i) {
      const float y0 = a_y0 + static_cast<float>(i) * a_step;
      const bool sel = (prerace_cursor_ == i);
      out_ui.rect(rx0, y0, rx0 + col_w, y0 + a_h, sel ? ui::fade(accent, 0.28) : ui::rgba(255, 255, 255, 10), 5.0f);
      if (sel) {
        out_ui.rect(rx0, y0, rx0 + 4.0f, y0 + a_h, accent, 2.0f);
        out_ui.frame(rx0, y0, rx0 + col_w, y0 + a_h, ui::fade(accent, 0.72), 1.0f, 5.0f);
      }

      ui::TextStyle nst{};
      nst.size = 10.0f;
      nst.color = sel ? ui::rgba(255, 255, 255, 255) : ui::rgba(214, 224, 238, 240);
      nst.font = ui::Font::kE;
      draw_fitted_text(out_ui, rx0 + 14.0f, y0 + 7.0f, rows[i].name, nst, col_w - 148.0f, 7.8f);

      ui::TextStyle hst{};
      hst.size = 8.2f;
      hst.color = rows[i].active_off_bonus ? ui::rgba(116, 236, 158, 245) : ui::rgba(146, 166, 188, 220);
      hst.font = ui::Font::kD;
      draw_fitted_text(out_ui, rx0 + 14.0f, y0 + 24.0f, rows[i].bonus_hint, hst, col_w - 148.0f, 7.0f);

      ui::TextStyle vst{};
      vst.size = 10.0f;
      vst.color = sel ? ui::rgba(252, 212, 86, 255) : ui::rgba(236, 242, 250, 250);
      vst.align = ui::Align::kRight;
      vst.font = ui::Font::kD;
      const std::string val_disp = sel ? ("< " + rows[i].value + " >") : rows[i].value;
      draw_fitted_text(out_ui, rx0 + col_w - 14.0f, y0 + 15.0f, val_disp, vst, 134.0f, 7.2f);
    }
  }

  // Summary box above START RACE.
  if (btn_y0 - sum_y0 >= 44.0f) {
    out_ui.rect(rx0, sum_y0, rx0 + col_w, btn_y0 - 12.0f, ui::rgba(22, 30, 44, 225), 5.0f);
    char sbuf[64];
    std::snprintf(sbuf, sizeof(sbuf), "DIFFICULTY BONUS: +%d%% CR", bonus_pct);
    ui::TextStyle sst{};
    sst.size = 11.5f;
    sst.color = ui::rgba(116, 236, 158, 255);
    sst.font = ui::Font::kD;
    draw_fitted_text(out_ui, rx0 + 14.0f, sum_y0 + 12.0f, sbuf, sst, col_w - 28.0f, 8.5f);

    ui::TextStyle s2{};
    s2.size = 8.8f;
    s2.color = ui::rgba(168, 186, 208, 235);
    s2.font = ui::Font::kB;
    const std::string detail_line = std::string(steering_assist_mode_name(assists_.steering_mode)) + " - " +
                                    shifting_mode_name(assists_.effective_shifting_mode()) +
                                    " - AI: " + ai_difficulty_name(assists_.ai_difficulty);
    draw_fitted_text(out_ui, rx0 + 14.0f, sum_y0 + 31.0f, detail_line, s2, col_w - 28.0f, 7.2f);
  }

  // Prominent START RACE CTA button (last row on active tab).
  const size_t start_row = (prerace_tab_ == 0) ? 4u : 5u;
  const bool start_sel = (prerace_cursor_ == start_row);
  out_ui.rect(rx0, btn_y0, rx0 + col_w, body_y1, start_sel ? accent : ui::rgba(36, 46, 62, 235), 6.0f);
  if (start_sel) {
    out_ui.frame(rx0, btn_y0, rx0 + col_w, body_y1, ui::rgba(255, 255, 255, 190), 2.0f, 6.0f);
  }
  ui::TextStyle st_title{};
  st_title.size = 16.0f;
  st_title.color = ui::rgba(255, 255, 255, 255);
  st_title.align = ui::Align::kCenter;
  st_title.font = ui::Font::kE;
  draw_fitted_text(out_ui, rx0 + 0.5f * col_w, btn_y0 + 16.0f, "START RACE", st_title, col_w - 24.0f, 11.0f);

  ui::TextStyle st_sub{};
  st_sub.size = 9.5f;
  st_sub.color = ui::rgba(250, 242, 234, 235);
  st_sub.align = ui::Align::kCenter;
  st_sub.font = ui::Font::kB;
  draw_fitted_text(out_ui, rx0 + 0.5f * col_w, btn_y0 + 42.0f, "PRESS ENTER TO LAUNCH ON GRID", st_sub, col_w - 24.0f,
                   7.5f);
}

void MultiGameShell::render_post_race(ui::List& out_ui, float vw, float vh) const {
  const uint32_t accent = accent_color();

  const float mw = std::min(840.0f, vw - 48.0f);
  const float mh = std::min(568.0f, vh - 116.0f);
  const float mx0 = 0.5f * (vw - mw);
  const float my0 = 0.5f * (vh - mh) + 10.0f;
  const float mx1 = mx0 + mw;
  const float my1 = my0 + mh;

  out_ui.shadow(mx0, my0, mx1, my1, ui::rgba(0, 0, 0, 155), 10.0f, 8.0f);
  out_ui.rect(mx0, my0, mx1, my1, ui::rgba(12, 17, 27, 242), 10.0f, ui::rgba(9, 13, 21, 248));
  out_ui.frame(mx0, my0, mx1, my1, ui::rgba(255, 255, 255, 38), 1.0f, 10.0f);

  // Header band with podium position badge.
  const float hdr_h = 66.0f;
  out_ui.rect(mx0, my0, mx1, my0 + hdr_h, accent, 8.0f, ui::fade(accent, 0.80));
  out_ui.rect(mx0, my0 + hdr_h - 8.0f, mx1, my0 + hdr_h, ui::fade(accent, 0.85));

  ui::TextStyle h1{};
  h1.size = 16.0f;
  h1.color = ui::rgba(255, 255, 255, 255);
  h1.font = ui::Font::kE;
  draw_fitted_text(out_ui, mx0 + 22.0f, my0 + 12.0f, "RACE RESULTS", h1, mw - 210.0f, 11.0f);

  ui::TextStyle h2{};
  h2.size = 10.5f;
  h2.color = ui::rgba(255, 244, 236, 238);
  h2.font = ui::Font::kB;
  const std::string ev_name = post_race_.event_title.empty() ? "EVENT COMPLETE" : post_race_.event_title;
  draw_fitted_text(out_ui, mx0 + 22.0f, my0 + 37.0f, ev_name, h2, mw - 210.0f, 8.0f);

  // Podium pill (Gold P1, Silver P2, Bronze P3).
  uint32_t pod_col = ui::rgba(46, 56, 74, 235);
  if (post_race_.finish_position == 1) pod_col = ui::rgba(226, 182, 44, 255);
  else if (post_race_.finish_position == 2) pod_col = ui::rgba(176, 188, 204, 255);
  else if (post_race_.finish_position == 3) pod_col = ui::rgba(192, 124, 66, 255);
  out_ui.rect(mx1 - 154.0f, my0 + 14.0f, mx1 - 20.0f, my0 + 52.0f, pod_col, 6.0f);
  char pos_buf[32];
  std::snprintf(pos_buf, sizeof(pos_buf), "P%u / %u", post_race_.finish_position,
                std::max<uint32_t>(1u, post_race_.total_racers));
  ui::TextStyle pos_st{};
  pos_st.size = 15.0f;
  pos_st.color = (post_race_.finish_position <= 3) ? ui::rgba(16, 20, 28, 255) : ui::rgba(255, 255, 255, 255);
  pos_st.align = ui::Align::kCenter;
  pos_st.font = ui::Font::kD;
  draw_fitted_text(out_ui, mx1 - 87.0f, my0 + 24.5f, pos_buf, pos_st, 124.0f, 10.0f);

  // Two-column split.
  const float body_y0 = my0 + hdr_h + 18.0f;
  const float body_y1 = my1 - 18.0f;
  const float col_gap = 26.0f;
  const float left_w = (mw - 44.0f - col_gap) * 0.52f;
  const float right_w = (mw - 44.0f - col_gap) - left_w;
  const float lx0 = mx0 + 22.0f;
  const float rx0 = lx0 + left_w + col_gap;
  const float div_x = lx0 + left_w + 0.5f * col_gap;
  out_ui.rect(div_x, body_y0, div_x + 1.0f, body_y1, ui::rgba(255, 255, 255, 28));

  // Left Column: Standings P1..P8 + Best Lap / Clean Lap footer.
  ui::TextStyle sec_st{};
  sec_st.size = 10.5f;
  sec_st.color = accent;
  sec_st.font = ui::Font::kE;
  draw_fitted_text(out_ui, lx0, body_y0, "PODIUM STANDINGS", sec_st, left_w, 8.0f);

  std::vector<std::string> rows = post_race_.standings_rows;
  if (rows.empty()) {
    const uint32_t n = std::clamp(post_race_.total_racers, 1u, 8u);
    for (uint32_t i = 1; i <= n; ++i) {
      char rbuf[96];
      const double lap_t = post_race_.best_lap_s + static_cast<double>(i - 1) * 1.15;
      std::snprintf(rbuf, sizeof(rbuf), "%u. %s - %s", i,
                    (i == post_race_.finish_position) ? "PLAYER" : "RIVAL DRIVER",
                    format_lap_time(lap_t).c_str());
      rows.emplace_back(rbuf);
    }
  }

  const float st_y0 = body_y0 + 24.0f;
  const float st_step = 45.0f;
  const float st_h = 39.0f;
  for (size_t i = 0; i < rows.size() && i < 8; ++i) {
    const float y0 = st_y0 + static_cast<float>(i) * st_step;
    if (y0 + st_h > body_y1 - 54.0f) break;
    const std::string up = upper_ascii(rows[i]);
    const bool is_player = (up.find("PLAYER") != std::string::npos) || ((i + 1) == post_race_.finish_position);
    out_ui.rect(lx0, y0, lx0 + left_w, y0 + st_h,
                is_player ? ui::fade(accent, 0.28) : ui::rgba(255, 255, 255, 10), 4.0f);
    if (is_player) {
      out_ui.rect(lx0, y0, lx0 + 4.0f, y0 + st_h, accent, 2.0f);
    }
    ui::TextStyle rst{};
    rst.size = 10.0f;
    rst.color = is_player ? ui::rgba(255, 255, 255, 255) : ui::rgba(216, 226, 240, 238);
    rst.font = ui::Font::kB;
    draw_fitted_text(out_ui, lx0 + 12.0f, y0 + 13.5f, rows[i], rst, left_w - 24.0f, 7.8f);
  }

  // Best Lap & Clean Lap strip at bottom of left column.
  out_ui.rect(lx0, body_y1 - 44.0f, lx0 + left_w, body_y1, ui::rgba(22, 30, 44, 232), 5.0f);
  ui::TextStyle lap_st{};
  lap_st.size = 10.5f;
  lap_st.color = ui::rgba(242, 246, 252, 250);
  lap_st.font = ui::Font::kD;
  draw_fitted_text(out_ui, lx0 + 12.0f, body_y1 - 28.0f, "BEST LAP: " + format_lap_time(post_race_.best_lap_s), lap_st,
                   left_w * 0.62f, 8.0f);

  ui::TextStyle cln_st{};
  cln_st.size = 10.0f;
  cln_st.color = post_race_.clean_lap ? ui::rgba(110, 236, 152, 255) : ui::rgba(246, 184, 62, 250);
  cln_st.align = ui::Align::kRight;
  cln_st.font = ui::Font::kD;
  draw_fitted_text(out_ui, lx0 + left_w - 12.0f, body_y1 - 28.0f, post_race_.clean_lap ? "CLEAN LAP" : "DIRTY LAP",
                   cln_st, left_w * 0.32f, 7.8f);

  // Right Column: Credits breakdown, Driver XP bar, Car Affinity / Wristband, SAVE & CONTINUE.
  const float cr_card_y0 = body_y0;
  const float cr_card_h = 166.0f;
  out_ui.rect(rx0, cr_card_y0, rx0 + right_w, cr_card_y0 + cr_card_h, ui::rgba(20, 27, 40, 232), 6.0f);
  draw_fitted_text(out_ui, rx0 + 14.0f, cr_card_y0 + 12.0f, "CREDITS EARNED", sec_st, right_w - 28.0f, 8.0f);

  auto draw_cr_line = [&](float y, const char* lbl, uint64_t val, uint32_t col, float sz) {
    ui::TextStyle kst{};
    kst.size = sz;
    kst.color = ui::rgba(182, 198, 218, 240);
    kst.font = ui::Font::kB;
    draw_fitted_text(out_ui, rx0 + 14.0f, y, lbl, kst, right_w * 0.48f, 7.5f);
    ui::TextStyle vst{};
    vst.size = sz;
    vst.color = col;
    vst.align = ui::Align::kRight;
    vst.font = ui::Font::kD;
    draw_fitted_text(out_ui, rx0 + right_w - 14.0f, y, "+" + format_credits(val), vst, right_w * 0.44f, 8.0f);
  };
  const uint64_t total_cr = post_race_.base_cr + post_race_.assist_bonus_cr + post_race_.clean_bonus_cr;
  draw_cr_line(cr_card_y0 + 38.0f, "BASE PAYOUT", post_race_.base_cr, ui::rgba(240, 244, 252, 245), 10.0f);
  draw_cr_line(cr_card_y0 + 64.0f, "DIFFICULTY BONUS", post_race_.assist_bonus_cr, ui::rgba(116, 236, 158, 250),
               10.0f);
  draw_cr_line(cr_card_y0 + 90.0f, "CLEAN LAP BONUS", post_race_.clean_bonus_cr, ui::rgba(124, 216, 252, 250), 10.0f);
  out_ui.rect(rx0 + 14.0f, cr_card_y0 + 114.0f, rx0 + right_w - 14.0f, cr_card_y0 + 115.0f,
              ui::rgba(255, 255, 255, 36));
  draw_cr_line(cr_card_y0 + 128.0f, "TOTAL CREDITS", total_cr, ui::rgba(252, 212, 86, 255), 12.5f);

  // Driver XP + Level progress bar.
  const float xp_y0 = cr_card_y0 + cr_card_h + 14.0f;
  const float xp_h = 98.0f;
  out_ui.rect(rx0, xp_y0, rx0 + right_w, xp_y0 + xp_h, ui::rgba(20, 27, 40, 232), 6.0f);
  draw_fitted_text(out_ui, rx0 + 14.0f, xp_y0 + 12.0f, "DRIVER PROGRESSION", sec_st, right_w - 28.0f, 8.0f);

  char lv_txt[48], xp_txt[48];
  std::snprintf(lv_txt, sizeof(lv_txt), "DRIVER LEVEL %u", post_race_.driver_level);
  std::snprintf(xp_txt, sizeof(xp_txt), "+%s XP", format_number_commas(post_race_.xp_earned).c_str());
  ui::TextStyle lvs{};
  lvs.size = 11.5f;
  lvs.color = ui::rgba(248, 250, 255, 255);
  lvs.font = ui::Font::kD;
  draw_fitted_text(out_ui, rx0 + 14.0f, xp_y0 + 36.0f, lv_txt, lvs, right_w * 0.56f, 8.5f);
  ui::TextStyle xps{};
  xps.size = 11.0f;
  xps.color = ui::rgba(124, 216, 252, 255);
  xps.align = ui::Align::kRight;
  xps.font = ui::Font::kD;
  draw_fitted_text(out_ui, rx0 + right_w - 14.0f, xp_y0 + 36.0f, xp_txt, xps, right_w * 0.36f, 8.0f);

  const float bx0 = rx0 + 14.0f;
  const float bx1 = rx0 + right_w - 14.0f;
  const float by = xp_y0 + 66.0f;
  const float prog = std::clamp(post_race_.level_progress_01, 0.0f, 1.0f);
  out_ui.rect(bx0, by, bx1, by + 12.0f, ui::rgba(38, 48, 66, 235), 4.0f);
  if (prog > 0.005f) {
    out_ui.rect(bx0, by, bx0 + (bx1 - bx0) * prog, by + 12.0f, accent, 4.0f);
  }

  // Car Level / Affinity discount (FM3) or Horizon Wristband progress (FH2).
  const float af_y0 = xp_y0 + xp_h + 14.0f;
  const float btn_h = 64.0f;
  const float btn_y0 = body_y1 - btn_h;
  const float af_h = std::max(54.0f, btn_y0 - af_y0 - 14.0f);
  out_ui.rect(rx0, af_y0, rx0 + right_w, af_y0 + af_h, ui::rgba(20, 27, 40, 232), 6.0f);
  draw_fitted_text(out_ui, rx0 + 14.0f, af_y0 + 12.0f,
                   is_fh2() ? "HORIZON WRISTBAND" : (is_fm4() ? "MANUFACTURER AFFINITY" : "CAR LEVEL & AFFINITY"),
                   sec_st, right_w - 28.0f, 8.0f);
  char af_buf[96];
  if (is_fh2()) {
    std::snprintf(af_buf, sizeof(af_buf), "WRISTBAND TIER %u  -  FESTIVAL REPUTATION +%d%%", post_race_.car_level,
                  std::max(0, post_race_.affinity_discount_pct));
  } else if (is_fm4()) {
    if (post_race_.affinity_discount_pct >= 100) {
      std::snprintf(af_buf, sizeof(af_buf), "AFFINITY LV %u  -  100%% FREE UPGRADE PARTS", post_race_.car_level);
    } else {
      std::snprintf(af_buf, sizeof(af_buf), "AFFINITY LV %u  -  UPGRADE DISCOUNT -%d%%", post_race_.car_level,
                    std::max(0, post_race_.affinity_discount_pct));
    }
  } else {
    std::snprintf(af_buf, sizeof(af_buf), "CAR LEVEL %u  -  UPGRADE DISCOUNT -%d%%", post_race_.car_level,
                  std::max(0, post_race_.affinity_discount_pct));
  }
  ui::TextStyle af_st{};
  af_st.size = 10.0f;
  af_st.color = ui::rgba(232, 240, 250, 245);
  af_st.font = ui::Font::kB;
  draw_fitted_text(out_ui, rx0 + 14.0f, af_y0 + 36.0f, af_buf, af_st, right_w - 28.0f, 7.5f);

  // Prominent SAVE & CONTINUE button.
  out_ui.rect(rx0, btn_y0, rx0 + right_w, body_y1, accent, 6.0f);
  out_ui.frame(rx0, btn_y0, rx0 + right_w, body_y1, ui::rgba(255, 255, 255, 190), 2.0f, 6.0f);
  ui::TextStyle btit{};
  btit.size = 14.5f;
  btit.color = ui::rgba(255, 255, 255, 255);
  btit.align = ui::Align::kCenter;
  btit.font = ui::Font::kE;
  draw_fitted_text(out_ui, rx0 + 0.5f * right_w, btn_y0 + 16.0f, "SAVE & CONTINUE", btit, right_w - 24.0f, 10.0f);

  ui::TextStyle bsub{};
  bsub.size = 9.0f;
  bsub.color = ui::rgba(252, 244, 236, 235);
  bsub.align = ui::Align::kCenter;
  bsub.font = ui::Font::kB;
  draw_fitted_text(out_ui, rx0 + 0.5f * right_w, btn_y0 + 40.0f, "PRESS ENTER TO CLAIM REWARDS & SAVE", bsub,
                   right_w - 24.0f, 7.2f);
}

void MultiGameShell::render_livery_editor(ui::List& out_ui, float vw, float vh) const {
  const uint32_t accent = accent_color();
  const LiveryEditorLayout L = compute_livery_layout(vw, vh);

  // Left sleek 360px editor panel (keeps center 3D showroom car wide open!).
  out_ui.shadow(L.rx0, L.ry0, L.rx0 + L.rw, L.ry1, ui::rgba(0, 0, 0, 128), 8.0f, 8.0f);
  out_ui.rect(L.rx0, L.ry0, L.rx0 + L.rw, L.ry1, ui::rgba(13, 18, 28, 228), 8.0f, ui::rgba(9, 13, 21, 238));
  out_ui.frame(L.rx0, L.ry0, L.rx0 + L.rw, L.ry1, ui::rgba(255, 255, 255, 32), 1.0f, 8.0f);
  out_ui.rect(L.rx0, L.ry0, L.rx0 + 4.0f, L.ry1, accent, 2.0f);

  // Top 3 tabs: PAINT (0), VINYLS (1), LAYERS (2).
  static constexpr std::array<const char*, 3> kTabLabels = {"PAINT", "VINYLS", "LAYERS"};
  for (int t = 0; t < 3; ++t) {
    const float tx0 = L.inner_x0 + static_cast<float>(t) * (L.tab_w + L.tab_gap);
    const bool active = (livery_tab_ == t);
    out_ui.rect(tx0, L.tab_y0, tx0 + L.tab_w, L.tab_y0 + L.tab_h,
                active ? accent : ui::rgba(28, 36, 50, 225), 4.0f);
    if (active) {
      out_ui.frame(tx0, L.tab_y0, tx0 + L.tab_w, L.tab_y0 + L.tab_h, ui::rgba(255, 255, 255, 130), 1.0f, 4.0f);
    }
    ui::TextStyle tst{};
    tst.size = 10.0f;
    tst.color = active ? ui::rgba(255, 255, 255, 255) : ui::rgba(176, 192, 212, 230);
    tst.align = ui::Align::kCenter;
    tst.font = ui::Font::kE;
    draw_fitted_text(out_ui, tx0 + 0.5f * L.tab_w, L.tab_y0 + 9.0f, kTabLabels[static_cast<size_t>(t)], tst,
                     L.tab_w - 8.0f, 7.8f);
  }
  out_ui.rect(L.inner_x0, L.tab_y0 + L.tab_h + 8.0f, L.inner_x0 + L.inner_w, L.tab_y0 + L.tab_h + 9.0f,
              ui::rgba(255, 255, 255, 28));

  const size_t safe_fin = std::min(livery_finish_idx_, kPaintFinishCount - 1);
  const size_t safe_sw = std::min(livery_swatch_idx_, kPaintSwatchCount - 1);
  const size_t safe_sh = std::min(livery_shape_idx_, kVinylShapeCount - 1);
  const size_t safe_ink = std::min(livery_ink_idx_, kVinylInkCount - 1);
  const cars::livery::VinylLayer* active_layer =
      livery_doc_.layers.empty()
          ? nullptr
          : &livery_doc_.layers[std::min(livery_layer_cursor_, livery_doc_.layers.size() - 1)];

  if (livery_tab_ == 0) {
    // -----------------------------------------------------------------------
    // Tab 0: PAINT (5 Finishes, 10 Curated Swatches, 4 Quick Presets)
    // -----------------------------------------------------------------------
    ui::TextStyle sec_st{};
    sec_st.size = 9.5f;
    sec_st.color = (livery_paint_row_ == 0) ? accent : ui::rgba(176, 194, 214, 235);
    sec_st.font = ui::Font::kE;
    draw_fitted_text(out_ui, L.inner_x0, 126.0f, "PAINT FINISH", sec_st, L.inner_w * 0.52f, 7.5f);

    char fmeta[48];
    std::snprintf(fmeta, sizeof(fmeta), "R %.2f  M %.2f", static_cast<double>(kPaintFinishes[safe_fin].roughness),
                  static_cast<double>(kPaintFinishes[safe_fin].metallic));
    ui::TextStyle rmeta{};
    rmeta.size = 8.8f;
    rmeta.color = ui::rgba(162, 182, 206, 230);
    rmeta.align = ui::Align::kRight;
    rmeta.font = ui::Font::kD;
    draw_fitted_text(out_ui, L.inner_x0 + L.inner_w, 126.5f, fmeta, rmeta, L.inner_w * 0.44f, 7.2f);

    for (size_t i = 0; i < kPaintFinishCount; ++i) {
      float fx0 = 0.0f;
      float fy0 = 0.0f;
      float fw = 0.0f;
      if (i < 3) {
        fw = (L.inner_w - 2.0f * L.finish_gap) / 3.0f;
        fx0 = L.inner_x0 + static_cast<float>(i) * (fw + L.finish_gap);
        fy0 = L.finish_y0;
      } else {
        fw = (L.inner_w - L.finish_gap) / 2.0f;
        fx0 = L.inner_x0 + static_cast<float>(i - 3) * (fw + L.finish_gap);
        fy0 = L.finish_y0 + L.finish_h + L.finish_gap;
      }
      const bool sel = (i == safe_fin);
      const bool row_focus = (livery_paint_row_ == 0);
      out_ui.rect(fx0, fy0, fx0 + fw, fy0 + L.finish_h,
                  sel ? ui::fade(accent, 0.36) : ui::rgba(255, 255, 255, 12), 4.0f);
      if (sel || row_focus) {
        out_ui.frame(fx0, fy0, fx0 + fw, fy0 + L.finish_h,
                     sel ? accent : ui::rgba(255, 255, 255, 34), sel ? 1.5f : 1.0f, 4.0f);
      }
      ui::TextStyle fst{};
      fst.size = (i < 3) ? 8.3f : 9.0f;
      fst.color = sel ? ui::rgba(255, 255, 255, 255) : ui::rgba(204, 216, 232, 235);
      fst.align = ui::Align::kCenter;
      fst.font = ui::Font::kB;
      draw_fitted_text(out_ui, fx0 + 0.5f * fw, fy0 + 10.5f, kPaintFinishes[i].name, fst, fw - 8.0f, 7.0f);
    }

    // 10 Curated Paint Color Swatches (2 rows x 5 cols).
    sec_st.color = (livery_paint_row_ == 1) ? accent : ui::rgba(176, 194, 214, 235);
    draw_fitted_text(out_ui, L.inner_x0, 228.0f, "BASE PAINT COLOR", sec_st, L.inner_w * 0.48f, 7.5f);
    ui::TextStyle sw_hdr{};
    sw_hdr.size = 8.8f;
    sw_hdr.color = ui::rgba(242, 246, 252, 245);
    sw_hdr.align = ui::Align::kRight;
    sw_hdr.font = ui::Font::kB;
    draw_fitted_text(out_ui, L.inner_x0 + L.inner_w, 228.5f, kPaintSwatches[safe_sw].full_name, sw_hdr, 172.0f, 7.2f);

    const float sw_w = (L.inner_w - 4.0f * L.swatch_gap) / 5.0f;
    for (size_t i = 0; i < kPaintSwatchCount; ++i) {
      const size_t row = i / 5;
      const size_t col = i % 5;
      const float sx0 = L.inner_x0 + static_cast<float>(col) * (sw_w + L.swatch_gap);
      const float sy0 = L.swatch_y0 + static_cast<float>(row) * (L.swatch_cell_h + L.swatch_gap);
      const bool sel = (i == safe_sw);

      out_ui.rect(sx0, sy0, sx0 + sw_w, sy0 + L.swatch_cell_h,
                  sel ? ui::fade(accent, 0.28) : ui::rgba(24, 32, 46, 215), 5.0f);
      if (sel) {
        out_ui.frame(sx0, sy0, sx0 + sw_w, sy0 + L.swatch_cell_h, accent, 1.5f, 5.0f);
      } else {
        out_ui.frame(sx0, sy0, sx0 + sw_w, sy0 + L.swatch_cell_h, ui::rgba(255, 255, 255, 24), 1.0f, 5.0f);
      }

      const uint32_t chip_col = rgb_to_u32(kPaintSwatches[i].rgb);
      out_ui.rect(sx0 + 5.0f, sy0 + 5.0f, sx0 + sw_w - 5.0f, sy0 + 44.0f, chip_col, 4.0f);
      out_ui.frame(sx0 + 5.0f, sy0 + 5.0f, sx0 + sw_w - 5.0f, sy0 + 44.0f, ui::rgba(255, 255, 255, 76), 1.0f, 4.0f);

      ui::TextStyle nst{};
      nst.size = 7.5f;
      nst.color = sel ? ui::rgba(255, 255, 255, 255) : ui::rgba(192, 206, 224, 232);
      nst.align = ui::Align::kCenter;
      nst.font = ui::Font::kB;
      draw_fitted_text(out_ui, sx0 + 0.5f * sw_w, sy0 + 51.0f, kPaintSwatches[i].short_name, nst, sw_w - 6.0f, 6.8f);
    }

    // 4 Quick Preset Loaders (2x2).
    sec_st.color = (livery_paint_row_ == 2) ? accent : ui::rgba(176, 194, 214, 235);
    draw_fitted_text(out_ui, L.inner_x0, 418.0f, "QUICK PRESET LOADER", sec_st, L.inner_w * 0.58f, 7.5f);
    ui::TextStyle rhint = rmeta;
    rhint.font = ui::Font::kB;
    draw_fitted_text(out_ui, L.inner_x0 + L.inner_w, 418.5f, "ENTER TO LOAD", rhint, L.inner_w * 0.38f, 7.2f);

    const float pw = (L.inner_w - L.preset_gap) / 2.0f;
    for (size_t i = 0; i < kLiveryPresetCount; ++i) {
      const size_t row = i / 2;
      const size_t col = i % 2;
      const float px0 = L.inner_x0 + static_cast<float>(col) * (pw + L.preset_gap);
      const float py0 = L.preset_y0 + static_cast<float>(row) * (L.preset_h + L.preset_gap);
      const bool sel = (i == livery_preset_idx_);
      const bool focus = (livery_paint_row_ == 2 && sel);

      out_ui.rect(px0, py0, px0 + pw, py0 + L.preset_h,
                  focus ? ui::fade(accent, 0.34) : (sel ? ui::rgba(36, 46, 64, 230) : ui::rgba(255, 255, 255, 12)),
                  5.0f);
      out_ui.frame(px0, py0, px0 + pw, py0 + L.preset_h,
                   focus ? accent : ui::rgba(255, 255, 255, sel ? 72 : 24), focus ? 1.5f : 1.0f, 5.0f);

      ui::TextStyle pst{};
      pst.size = 9.8f;
      pst.color = sel ? ui::rgba(255, 255, 255, 255) : ui::rgba(212, 224, 238, 238);
      pst.font = ui::Font::kE;
      draw_fitted_text(out_ui, px0 + 10.0f, py0 + 9.0f, kLiveryPresets[i].label, pst, pw - 20.0f, 7.5f);

      for (size_t d = 0; d < 3; ++d) {
        const float dx0 = px0 + 10.0f + static_cast<float>(d) * 20.0f;
        out_ui.rect(dx0, py0 + 27.0f, dx0 + 15.0f, py0 + 37.0f, kLiveryPresets[i].dots[d], 2.0f);
        out_ui.frame(dx0, py0 + 27.0f, dx0 + 15.0f, py0 + 37.0f, ui::rgba(255, 255, 255, 72), 1.0f, 2.0f);
      }
    }

    // Bottom catalog badge (disc Livery.zip shape catalog count when loaded).
    const float foot_y0 = 556.0f;
    const float foot_y1 = L.ry1 - 12.0f;
    out_ui.rect(L.inner_x0, foot_y0, L.inner_x0 + L.inner_w, foot_y1, ui::rgba(20, 28, 42, 228), 5.0f);
    out_ui.frame(L.inner_x0, foot_y0, L.inner_x0 + L.inner_w, foot_y1, ui::rgba(255, 255, 255, 28), 1.0f, 5.0f);
    if (!disc_vinyl_shapes_.empty()) {
      char dbuf[64];
      std::snprintf(dbuf, sizeof(dbuf), "DISC LIVERY.ZIP: %zu SHAPES", disc_vinyl_shapes_.size());
      ui::TextStyle dst{};
      dst.size = 10.0f;
      dst.color = ui::rgba(116, 236, 158, 255);
      dst.font = ui::Font::kD;
      draw_fitted_text(out_ui, L.inner_x0 + 12.0f, foot_y0 + 16.0f, dbuf, dst, L.inner_w - 24.0f, 7.8f);

      std::string sample;
      for (size_t i = 0; i < disc_vinyl_shapes_.size() && i < 3; ++i) {
        if (i > 0) sample += ", ";
        sample += upper_ascii(disc_vinyl_shapes_[i]);
      }
      ui::TextStyle sst{};
      sst.size = 8.5f;
      sst.color = ui::rgba(164, 184, 206, 232);
      sst.font = ui::Font::kB;
      draw_fitted_text(out_ui, L.inner_x0 + 12.0f, foot_y0 + 38.0f, sample, sst, L.inner_w - 24.0f, 7.2f);
    } else {
      ui::TextStyle dst{};
      dst.size = 9.5f;
      dst.color = ui::rgba(186, 204, 224, 240);
      dst.font = ui::Font::kB;
      draw_fitted_text(out_ui, L.inner_x0 + 12.0f, foot_y0 + 18.0f, "VECTOR STUDIO - 1000 LAYERS PER SIDE", dst,
                       L.inner_w - 24.0f, 7.5f);
      ui::TextStyle sst{};
      sst.size = 8.5f;
      sst.color = ui::rgba(146, 166, 188, 220);
      sst.font = ui::Font::kB;
      draw_fitted_text(out_ui, L.inner_x0 + 12.0f, foot_y0 + 40.0f, "SWITCH TO VINYLS TAB TO STAMP & MIRROR", sst,
                       L.inner_w - 24.0f, 7.2f);
    }
  } else if (livery_tab_ == 1) {
    // -----------------------------------------------------------------------
    // Tab 1: VINYLS (8 Stampable Shapes, Transform Sliders, Ink, Actions)
    // -----------------------------------------------------------------------
    ui::TextStyle sec_st{};
    sec_st.size = 9.2f;
    sec_st.color = (livery_vinyl_row_ == 0) ? accent : ui::rgba(176, 194, 214, 235);
    sec_st.font = ui::Font::kE;
    draw_fitted_text(out_ui, L.inner_x0, 124.0f, "VINYL SHAPE", sec_st, L.inner_w * 0.42f, 7.5f);

    ui::TextStyle r_lbl{};
    r_lbl.size = 8.8f;
    r_lbl.color = ui::rgba(244, 248, 255, 245);
    r_lbl.align = ui::Align::kRight;
    r_lbl.font = ui::Font::kB;
    draw_fitted_text(out_ui, L.inner_x0 + L.inner_w, 124.5f, kVinylShapes[safe_sh].full_name, r_lbl, 190.0f, 7.2f);

    const float sh_w = (L.inner_w - 3.0f * L.shape_gap) / 4.0f;
    for (size_t i = 0; i < kVinylShapeCount; ++i) {
      const size_t row = i / 4;
      const size_t col = i % 4;
      const float sx0 = L.inner_x0 + static_cast<float>(col) * (sh_w + L.shape_gap);
      const float sy0 = L.shape_y0 + static_cast<float>(row) * (L.shape_h + L.shape_gap);
      const bool sel = (i == safe_sh);
      out_ui.rect(sx0, sy0, sx0 + sh_w, sy0 + L.shape_h,
                  sel ? ui::fade(accent, 0.36) : ui::rgba(255, 255, 255, 12), 4.0f);
      out_ui.frame(sx0, sy0, sx0 + sh_w, sy0 + L.shape_h,
                   sel ? accent : ui::rgba(255, 255, 255, 26), sel ? 1.5f : 1.0f, 4.0f);

      ui::TextStyle sst{};
      sst.size = 8.0f;
      sst.color = sel ? ui::rgba(255, 255, 255, 255) : ui::rgba(204, 216, 232, 235);
      sst.align = ui::Align::kCenter;
      sst.font = ui::Font::kB;
      draw_fitted_text(out_ui, sx0 + 0.5f * sh_w, sy0 + 15.5f, kVinylShapes[i].short_name, sst, sh_w - 6.0f, 6.8f);
    }

    // 4 Active Layer Transform Sliders: POS X, POS Y, SCALE, ROTATION.
    const float cur_x = active_layer ? (active_layer->x - 0.5f) : 0.0f;
    const float cur_y = active_layer ? (active_layer->y - 0.5f) : 0.0f;
    const float cur_sc = active_layer ? std::clamp(0.5f * (active_layer->scale_x + active_layer->scale_y), 0.05f, 0.95f)
                                      : 0.28f;
    const float cur_rot = active_layer ? wrap_deg_0_355(active_layer->rotation_deg) : 0.0f;

    struct TransformSlider {
      const char* label;
      float t01;
      std::string value_text;
    };
    char bx[24], by[24], bsc[24], brot[24];
    std::snprintf(bx, sizeof(bx), "%+.2f", static_cast<double>(cur_x));
    std::snprintf(by, sizeof(by), "%+.2f", static_cast<double>(cur_y));
    std::snprintf(bsc, sizeof(bsc), "%.2f", static_cast<double>(cur_sc));
    std::snprintf(brot, sizeof(brot), "%.0f DEG", static_cast<double>(cur_rot));

    const std::array<TransformSlider, 4> sliders = {{
        {"POS X", std::clamp(cur_x + 0.5f, 0.0f, 1.0f), bx},
        {"POS Y", std::clamp(cur_y + 0.5f, 0.0f, 1.0f), by},
        {"SCALE", std::clamp((cur_sc - 0.05f) / 0.90f, 0.0f, 1.0f), bsc},
        {"ROTATION", std::clamp(cur_rot / 355.0f, 0.0f, 1.0f), brot},
    }};

    for (size_t s = 0; s < sliders.size(); ++s) {
      const float sy0 = L.slider_y0 + static_cast<float>(s) * L.slider_step;
      const float sy1 = sy0 + L.slider_h;
      const bool sel = (livery_vinyl_row_ == 1 + s);

      out_ui.rect(L.inner_x0, sy0, L.inner_x0 + L.inner_w, sy1,
                  sel ? ui::fade(accent, 0.26) : ui::rgba(255, 255, 255, 10), 4.0f);
      if (sel) {
        out_ui.rect(L.inner_x0, sy0, L.inner_x0 + 4.0f, sy1, accent, 2.0f);
        out_ui.frame(L.inner_x0, sy0, L.inner_x0 + L.inner_w, sy1, ui::fade(accent, 0.72), 1.0f, 4.0f);
      }

      ui::TextStyle nst{};
      nst.size = 9.2f;
      nst.color = sel ? ui::rgba(255, 255, 255, 255) : ui::rgba(206, 218, 234, 238);
      nst.font = ui::Font::kB;
      draw_fitted_text(out_ui, L.inner_x0 + 10.0f, sy0 + 7.0f, sliders[s].label, nst, L.inner_w * 0.44f, 7.5f);

      ui::TextStyle vst{};
      vst.size = 9.5f;
      vst.color = sel ? ui::rgba(252, 212, 86, 255) : ui::rgba(232, 240, 250, 245);
      vst.align = ui::Align::kRight;
      vst.font = ui::Font::kD;
      const std::string vtxt = sel ? ("< " + sliders[s].value_text + " >") : sliders[s].value_text;
      draw_fitted_text(out_ui, L.inner_x0 + L.inner_w - 10.0f, sy0 + 7.0f, vtxt, vst, L.inner_w * 0.48f, 7.5f);

      const float track_y = sy0 + 29.0f;
      const float track_w = L.slider_track_x1 - L.slider_track_x0;
      out_ui.rect(L.slider_track_x0, track_y, L.slider_track_x1, track_y + 7.0f, ui::rgba(36, 46, 62, 230), 3.0f);
      if (sliders[s].t01 > 0.005f) {
        out_ui.rect(L.slider_track_x0, track_y, L.slider_track_x0 + track_w * sliders[s].t01, track_y + 7.0f, accent,
                    3.0f);
      }
      const float kx = L.slider_track_x0 + track_w * sliders[s].t01;
      out_ui.rect(kx - 3.0f, track_y - 2.5f, kx + 3.0f, track_y + 9.5f, ui::rgba(252, 253, 255, 255), 2.0f);
    }

    // 8 Vivid Vinyl Ink Color Swatches.
    sec_st.color = (livery_vinyl_row_ == 5) ? accent : ui::rgba(176, 194, 214, 235);
    draw_fitted_text(out_ui, L.inner_x0, 450.0f, "VINYL INK", sec_st, L.inner_w * 0.38f, 7.5f);
    draw_fitted_text(out_ui, L.inner_x0 + L.inner_w, 450.5f, kVinylInks[safe_ink].name, r_lbl, 190.0f, 7.2f);

    const float iw = (L.inner_w - 7.0f * L.ink_gap) / 8.0f;
    for (size_t i = 0; i < kVinylInkCount; ++i) {
      const float ix0 = L.inner_x0 + static_cast<float>(i) * (iw + L.ink_gap);
      const bool sel = (i == safe_ink);
      out_ui.rect(ix0, L.ink_y0, ix0 + iw, L.ink_y0 + L.ink_h, rgba_to_u32(kVinylInks[i].rgba), 4.0f);
      out_ui.frame(ix0, L.ink_y0, ix0 + iw, L.ink_y0 + L.ink_h,
                   sel ? ui::rgba(255, 255, 255, 255) : ui::rgba(255, 255, 255, 64), sel ? 2.0f : 1.0f, 4.0f);
    }

    // Action Buttons: STAMP NEW LAYER, MIRROR L <-> R, DELETE LAYER, SAVE DESIGN, LOAD DESIGN.
    const auto draw_action_btn = [&](float x0, float y0, float w, float h, const char* lbl, bool primary, bool focus) {
      const uint32_t bg = primary ? accent : (focus ? ui::fade(accent, 0.34) : ui::rgba(32, 42, 58, 235));
      out_ui.rect(x0, y0, x0 + w, y0 + h, bg, 5.0f);
      out_ui.frame(x0, y0, x0 + w, y0 + h,
                   focus ? ui::rgba(255, 255, 255, 215) : ui::rgba(255, 255, 255, primary ? 110 : 38),
                   focus ? 1.5f : 1.0f, 5.0f);
      ui::TextStyle bst{};
      bst.size = primary ? 10.5f : 9.0f;
      bst.color = ui::rgba(255, 255, 255, 255);
      bst.align = ui::Align::kCenter;
      bst.font = primary ? ui::Font::kE : ui::Font::kB;
      draw_fitted_text(out_ui, x0 + 0.5f * w, y0 + 0.5f * (h - bst.size), lbl, bst, w - 12.0f, 7.2f);
    };

    draw_action_btn(L.inner_x0, L.vbtn_stamp_y0, L.inner_w, L.vbtn_stamp_h, "STAMP NEW LAYER", /*primary=*/true,
                    livery_vinyl_row_ == 6);
    const float hb = 0.5f * (L.inner_w - L.vbtn_gap);
    draw_action_btn(L.inner_x0, L.vbtn_row2_y0, hb, L.vbtn_row2_h, "MIRROR L <-> R", false, livery_vinyl_row_ == 7);
    draw_action_btn(L.inner_x0 + hb + L.vbtn_gap, L.vbtn_row2_y0, hb, L.vbtn_row2_h, "DELETE LAYER", false,
                    livery_vinyl_row_ == 8);
    draw_action_btn(L.inner_x0, L.vbtn_row3_y0, hb, L.vbtn_row3_h, "SAVE DESIGN", false, livery_vinyl_row_ == 9);
    draw_action_btn(L.inner_x0 + hb + L.vbtn_gap, L.vbtn_row3_y0, hb, L.vbtn_row3_h, "LOAD DESIGN", false,
                    livery_vinyl_row_ == 10);
  } else {
    // -----------------------------------------------------------------------
    // Tab 2: LAYERS (Scrollable Layer Stack + N / 1000 LAYERS Badge)
    // -----------------------------------------------------------------------
    ui::TextStyle sec_st{};
    sec_st.size = 10.5f;
    sec_st.color = ui::rgba(246, 250, 255, 255);
    sec_st.font = ui::Font::kE;
    draw_fitted_text(out_ui, L.inner_x0, 128.0f, "LAYER STACK", sec_st, L.inner_w - 144.0f, 8.0f);

    char cnt_buf[40];
    std::snprintf(cnt_buf, sizeof(cnt_buf), "%zu / %zu LAYERS", livery_doc_.layers.size(),
                  cars::livery::kMaxLayersPerSide);
    const float badge_w = 136.0f;
    out_ui.rect(L.inner_x0 + L.inner_w - badge_w, 124.0f, L.inner_x0 + L.inner_w, 148.0f, ui::fade(accent, 0.30), 4.0f);
    out_ui.frame(L.inner_x0 + L.inner_w - badge_w, 124.0f, L.inner_x0 + L.inner_w, 148.0f, ui::fade(accent, 0.80), 1.0f,
                 4.0f);
    ui::TextStyle bdg_st{};
    bdg_st.size = 8.8f;
    bdg_st.color = ui::rgba(255, 255, 255, 255);
    bdg_st.align = ui::Align::kCenter;
    bdg_st.font = ui::Font::kD;
    draw_fitted_text(out_ui, L.inner_x0 + L.inner_w - 0.5f * badge_w, 131.5f, cnt_buf, bdg_st, badge_w - 8.0f, 7.2f);

    if (livery_doc_.layers.empty()) {
      out_ui.rect(L.inner_x0, L.layer_list_y0, L.inner_x0 + L.inner_w, L.layer_list_y0 + 72.0f,
                  ui::rgba(24, 32, 46, 210), 5.0f);
      ui::TextStyle em{};
      em.size = 10.0f;
      em.color = ui::rgba(168, 186, 208, 235);
      em.align = ui::Align::kCenter;
      em.font = ui::Font::kB;
      draw_fitted_text(out_ui, L.inner_x0 + 0.5f * L.inner_w, L.layer_list_y0 + 22.0f, "NO VINYL LAYERS YET", em,
                       L.inner_w - 20.0f, 7.8f);
      em.size = 8.5f;
      em.color = ui::rgba(140, 160, 182, 220);
      draw_fitted_text(out_ui, L.inner_x0 + 0.5f * L.inner_w, L.layer_list_y0 + 44.0f, "USE VINYLS TAB TO STAMP SHAPES",
                       em, L.inner_w - 20.0f, 7.2f);
    } else {
      const size_t win_start =
          (livery_layer_cursor_ >= L.layer_max_vis) ? (livery_layer_cursor_ - L.layer_max_vis + 1) : 0;
      for (size_t i = 0; i < L.layer_max_vis && (win_start + i) < livery_doc_.layers.size(); ++i) {
        const size_t idx = win_start + i;
        const auto& lyr = livery_doc_.layers[idx];
        const float y0 = L.layer_list_y0 + static_cast<float>(i) * L.layer_row_step;
        const float y1 = y0 + L.layer_row_h;
        if (y1 > L.layer_bar_y0 - 6.0f) break;
        const bool sel = (idx == livery_layer_cursor_);

        out_ui.rect(L.inner_x0, y0, L.inner_x0 + L.inner_w, y1,
                    sel ? ui::fade(accent, 0.28) : ui::rgba(255, 255, 255, 10), 4.0f);
        if (sel) {
          out_ui.rect(L.inner_x0, y0, L.inner_x0 + 4.0f, y1, accent, 2.0f);
          out_ui.frame(L.inner_x0, y0, L.inner_x0 + L.inner_w, y1, ui::fade(accent, 0.72), 1.0f, 4.0f);
        }

        char idx_buf[16];
        std::snprintf(idx_buf, sizeof(idx_buf), "#%zu", idx + 1);
        ui::TextStyle ist{};
        ist.size = 9.0f;
        ist.color = sel ? ui::rgba(255, 255, 255, 255) : ui::rgba(154, 174, 196, 230);
        ist.font = ui::Font::kD;
        draw_fitted_text(out_ui, L.inner_x0 + 10.0f, y0 + 17.5f, idx_buf, ist, 28.0f, 7.2f);

        // Color swatch preview.
        const float sw_x0 = L.inner_x0 + 40.0f;
        out_ui.rect(sw_x0, y0 + 11.0f, sw_x0 + 24.0f, y0 + 35.0f, rgba_to_u32(lyr.rgba), 3.0f);
        out_ui.frame(sw_x0, y0 + 11.0f, sw_x0 + 24.0f, y0 + 35.0f, ui::rgba(255, 255, 255, 92), 1.0f, 3.0f);

        ui::TextStyle nst{};
        nst.size = 9.8f;
        nst.color = sel ? ui::rgba(255, 255, 255, 255) : ui::rgba(222, 232, 244, 240);
        nst.font = ui::Font::kB;
        draw_fitted_text(out_ui, sw_x0 + 32.0f, y0 + 8.0f, vinyl_shape_label(lyr.shape), nst, L.inner_w - 138.0f, 7.5f);

        char sub_buf[64];
        std::snprintf(sub_buf, sizeof(sub_buf), "X %+.2f  Y %+.2f  %.0f DEG", static_cast<double>(lyr.x - 0.5f),
                      static_cast<double>(lyr.y - 0.5f), static_cast<double>(wrap_deg_0_355(lyr.rotation_deg)));
        ui::TextStyle sst{};
        sst.size = 8.0f;
        sst.color = ui::rgba(156, 176, 198, 225);
        sst.font = ui::Font::kD;
        draw_fitted_text(out_ui, sw_x0 + 32.0f, y0 + 27.0f, sub_buf, sst, L.inner_w - 138.0f, 7.0f);

        // Side pill on right of layer row.
        const float side_w = 50.0f;
        const float side_x0 = L.inner_x0 + L.inner_w - side_w - 8.0f;
        out_ui.rect(side_x0, y0 + 13.0f, side_x0 + side_w, y0 + 33.0f, ui::rgba(32, 42, 58, 235), 3.0f);
        ui::TextStyle sdst{};
        sdst.size = 8.0f;
        sdst.color = ui::rgba(224, 236, 250, 245);
        sdst.align = ui::Align::kCenter;
        sdst.font = ui::Font::kB;
        draw_fitted_text(out_ui, side_x0 + 0.5f * side_w, y0 + 19.0f, vinyl_side_label(lyr.side), sdst, side_w - 6.0f,
                         6.8f);
      }
    }

    // Bottom 4-button stack action bar: MOVE UP, MOVE DN, MIRROR, DELETE.
    static constexpr std::array<const char*, 4> kBarLabels = {"MOVE UP", "MOVE DN", "MIRROR", "DELETE"};
    const float bw = (L.inner_w - 3.0f * L.layer_bar_gap) / 4.0f;
    for (size_t b = 0; b < 4; ++b) {
      const float bx0 = L.inner_x0 + static_cast<float>(b) * (bw + L.layer_bar_gap);
      const bool danger = (b == 3);
      out_ui.rect(bx0, L.layer_bar_y0, bx0 + bw, L.layer_bar_y0 + L.layer_bar_h,
                  danger ? ui::rgba(128, 38, 42, 230) : ui::rgba(32, 42, 58, 235), 4.0f);
      out_ui.frame(bx0, L.layer_bar_y0, bx0 + bw, L.layer_bar_y0 + L.layer_bar_h, ui::rgba(255, 255, 255, 38), 1.0f,
                   4.0f);
      ui::TextStyle bst{};
      bst.size = 8.2f;
      bst.color = ui::rgba(255, 255, 255, 255);
      bst.align = ui::Align::kCenter;
      bst.font = ui::Font::kB;
      draw_fitted_text(out_ui, bx0 + 0.5f * bw, L.layer_bar_y0 + 16.5f, kBarLabels[b], bst, bw - 6.0f, 6.8f);
    }
  }

  // Right compact 300px live layer/finish summary + action CTA panel.
  if (L.show_right_card) {
    out_ui.shadow(L.cx0, L.cy0, L.cx0 + L.cw, L.cy0 + L.ch, ui::rgba(0, 0, 0, 120), 8.0f, 8.0f);
    out_ui.rect(L.cx0, L.cy0, L.cx0 + L.cw, L.cy0 + L.ch, ui::rgba(13, 18, 28, 226), 8.0f, ui::rgba(9, 13, 21, 238));
    out_ui.frame(L.cx0, L.cy0, L.cx0 + L.cw, L.cy0 + L.ch, ui::rgba(255, 255, 255, 30), 1.0f, 8.0f);
    out_ui.rect(L.cx0 + L.cw - 4.0f, L.cy0, L.cx0 + L.cw, L.cy0 + L.ch, accent, 2.0f);

    ui::TextStyle tag_st{};
    tag_st.size = 9.0f;
    tag_st.color = accent;
    tag_st.font = ui::Font::kE;
    draw_fitted_text(out_ui, L.cx0 + 18.0f, L.cy0 + 16.0f, "LIVERY STUDIO", tag_st, L.cw - 38.0f, 7.5f);

    const std::string doc_title = livery_doc_.name.empty() ? std::string("CUSTOM LIVERY") : upper_ascii(livery_doc_.name);
    ui::TextStyle tit_st{};
    tit_st.size = 13.5f;
    tit_st.color = ui::rgba(250, 252, 255, 255);
    tit_st.font = ui::Font::kE;
    draw_fitted_text(out_ui, L.cx0 + 18.0f, L.cy0 + 34.0f, doc_title, tit_st, L.cw - 38.0f, 9.0f);

    // Base paint preview strip.
    const float pv_y0 = L.cy0 + 62.0f;
    out_ui.rect(L.cx0 + 18.0f, pv_y0, L.cx0 + L.cw - 18.0f, pv_y0 + 48.0f, ui::rgba(22, 30, 44, 230), 5.0f);
    out_ui.rect(L.cx0 + 26.0f, pv_y0 + 8.0f, L.cx0 + 74.0f, pv_y0 + 40.0f, rgb_to_u32(livery_doc_.base_paint_rgb), 4.0f);
    out_ui.frame(L.cx0 + 26.0f, pv_y0 + 8.0f, L.cx0 + 74.0f, pv_y0 + 40.0f, ui::rgba(255, 255, 255, 86), 1.0f, 4.0f);

    ui::TextStyle fin_st{};
    fin_st.size = 10.5f;
    fin_st.color = ui::rgba(248, 250, 255, 255);
    fin_st.font = ui::Font::kE;
    draw_fitted_text(out_ui, L.cx0 + 84.0f, pv_y0 + 9.0f, kPaintFinishes[safe_fin].name, fin_st, L.cw - 110.0f, 8.0f);

    char pmeta[48];
    std::snprintf(pmeta, sizeof(pmeta), "ROUGH %.2f  METAL %.2f",
                  static_cast<double>(kPaintFinishes[safe_fin].roughness),
                  static_cast<double>(kPaintFinishes[safe_fin].metallic));
    ui::TextStyle pm_st{};
    pm_st.size = 8.5f;
    pm_st.color = ui::rgba(164, 184, 206, 232);
    pm_st.font = ui::Font::kD;
    draw_fitted_text(out_ui, L.cx0 + 84.0f, pv_y0 + 27.0f, pmeta, pm_st, L.cw - 110.0f, 7.2f);

    float info_y = L.cy0 + 122.0f;
    if (!disc_vinyl_shapes_.empty()) {
      char dbuf[64];
      std::snprintf(dbuf, sizeof(dbuf), "DISC LIVERY.ZIP: %zu SHAPES", disc_vinyl_shapes_.size());
      out_ui.rect(L.cx0 + 18.0f, info_y, L.cx0 + L.cw - 18.0f, info_y + 26.0f, ui::rgba(26, 62, 48, 232), 4.0f);
      out_ui.frame(L.cx0 + 18.0f, info_y, L.cx0 + L.cw - 18.0f, info_y + 26.0f, ui::rgba(110, 232, 154, 160), 1.0f,
                   4.0f);
      ui::TextStyle dst{};
      dst.size = 9.0f;
      dst.color = ui::rgba(132, 244, 174, 255);
      dst.align = ui::Align::kCenter;
      dst.font = ui::Font::kD;
      draw_fitted_text(out_ui, L.cx0 + 0.5f * L.cw, info_y + 8.5f, dbuf, dst, L.cw - 44.0f, 7.2f);
      info_y += 36.0f;
    }

    out_ui.rect(L.cx0 + 18.0f, info_y, L.cx0 + L.cw - 18.0f, info_y + 1.0f, ui::rgba(255, 255, 255, 28));
    info_y += 14.0f;

    auto draw_kv = [&](float y, const char* k, const std::string& v, uint32_t vcol) {
      ui::TextStyle kst{};
      kst.size = 9.2f;
      kst.color = ui::rgba(156, 174, 196, 232);
      kst.font = ui::Font::kB;
      draw_fitted_text(out_ui, L.cx0 + 18.0f, y, k, kst, L.cw * 0.38f, 7.5f);
      ui::TextStyle vst{};
      vst.size = 10.2f;
      vst.color = vcol;
      vst.align = ui::Align::kRight;
      vst.font = ui::Font::kD;
      draw_fitted_text(out_ui, L.cx0 + L.cw - 18.0f, y - 0.5f, v, vst, L.cw * 0.54f, 7.5f);
    };

    char lcnt[40];
    std::snprintf(lcnt, sizeof(lcnt), "%zu / %zu", livery_doc_.layers.size(), cars::livery::kMaxLayersPerSide);
    draw_kv(info_y, "LAYERS", lcnt, ui::rgba(252, 212, 86, 255));

    if (active_layer) {
      char act_buf[48];
      std::snprintf(act_buf, sizeof(act_buf), "#%zu %s", livery_layer_cursor_ + 1,
                    vinyl_shape_label(active_layer->shape));
      draw_kv(info_y + 30.0f, "ACTIVE", act_buf, ui::rgba(244, 248, 255, 255));

      char pos_buf[48];
      std::snprintf(pos_buf, sizeof(pos_buf), "%s  %+.2f %+.2f", vinyl_side_label(active_layer->side),
                    static_cast<double>(active_layer->x - 0.5f), static_cast<double>(active_layer->y - 0.5f));
      draw_kv(info_y + 60.0f, "SIDE / POS", pos_buf, ui::rgba(124, 216, 252, 255));

      char xfm_buf[48];
      std::snprintf(xfm_buf, sizeof(xfm_buf), "%.2f  %.0f DEG",
                    static_cast<double>(0.5f * (active_layer->scale_x + active_layer->scale_y)),
                    static_cast<double>(wrap_deg_0_355(active_layer->rotation_deg)));
      draw_kv(info_y + 90.0f, "SCALE / ROT", xfm_buf, ui::rgba(232, 240, 250, 245));
    } else {
      draw_kv(info_y + 30.0f, "ACTIVE", "NONE", ui::rgba(156, 174, 196, 225));
      draw_kv(info_y + 60.0f, "SIDE / POS", "READY TO STAMP", ui::rgba(124, 216, 252, 240));
      draw_kv(info_y + 90.0f, "SCALE / ROT", "0.28  0 DEG", ui::rgba(182, 198, 218, 235));
    }

    char side_buf[48];
    std::snprintf(side_buf, sizeof(side_buf), "L %zu  R %zu  T %zu",
                  livery_doc_.count_layers_on_side(cars::livery::VinylSide::kLeft),
                  livery_doc_.count_layers_on_side(cars::livery::VinylSide::kRight),
                  livery_doc_.count_layers_on_side(cars::livery::VinylSide::kTop));
    draw_kv(info_y + 120.0f, "SIDE COUNT", side_buf, ui::rgba(116, 236, 158, 250));

    // Primary CTA button: APPLY & REBAKE LIVERY.
    out_ui.rect(L.cx0 + 18.0f, L.rcta_apply_y0, L.cx0 + L.cw - 18.0f, L.rcta_apply_y0 + L.rcta_apply_h, accent, 5.0f);
    out_ui.frame(L.cx0 + 18.0f, L.rcta_apply_y0, L.cx0 + L.cw - 18.0f, L.rcta_apply_y0 + L.rcta_apply_h,
                 ui::rgba(255, 255, 255, 165), 1.5f, 5.0f);
    ui::TextStyle rcta_st{};
    rcta_st.size = 10.5f;
    rcta_st.color = ui::rgba(255, 255, 255, 255);
    rcta_st.align = ui::Align::kCenter;
    rcta_st.font = ui::Font::kE;
    draw_fitted_text(out_ui, L.cx0 + 0.5f * L.cw, L.rcta_apply_y0 + 14.5f, "APPLY & REBAKE LIVERY", rcta_st,
                     L.cw - 44.0f, 8.0f);

    // Secondary right CTAs: MIRROR L <-> R and SAVE DESIGN.
    const float sub_w = 0.5f * (L.cw - 36.0f - 8.0f);
    out_ui.rect(L.cx0 + 18.0f, L.rcta_sub_y0, L.cx0 + 18.0f + sub_w, L.rcta_sub_y0 + L.rcta_sub_h,
                ui::rgba(32, 42, 58, 235), 4.0f);
    out_ui.frame(L.cx0 + 18.0f, L.rcta_sub_y0, L.cx0 + 18.0f + sub_w, L.rcta_sub_y0 + L.rcta_sub_h,
                 ui::rgba(255, 255, 255, 42), 1.0f, 4.0f);
    ui::TextStyle sub_btn{};
    sub_btn.size = 8.5f;
    sub_btn.color = ui::rgba(246, 250, 255, 255);
    sub_btn.align = ui::Align::kCenter;
    sub_btn.font = ui::Font::kB;
    draw_fitted_text(out_ui, L.cx0 + 18.0f + 0.5f * sub_w, L.rcta_sub_y0 + 14.5f, "MIRROR L <-> R", sub_btn,
                     sub_w - 8.0f, 7.0f);

    const float save_x0 = L.cx0 + 18.0f + sub_w + 8.0f;
    out_ui.rect(save_x0, L.rcta_sub_y0, L.cx0 + L.cw - 18.0f, L.rcta_sub_y0 + L.rcta_sub_h,
                ui::rgba(32, 42, 58, 235), 4.0f);
    out_ui.frame(save_x0, L.rcta_sub_y0, L.cx0 + L.cw - 18.0f, L.rcta_sub_y0 + L.rcta_sub_h,
                 ui::rgba(255, 255, 255, 42), 1.0f, 4.0f);
    draw_fitted_text(out_ui, save_x0 + 0.5f * sub_w, L.rcta_sub_y0 + 14.5f, "SAVE DESIGN", sub_btn, sub_w - 8.0f,
                     7.0f);
  }
}

void MultiGameShell::render_perks(ui::List& out_ui, float vw, float vh) const {
  const uint32_t accent = accent_color();
  const uint32_t magenta = ui::rgba(232, 48, 128, 255);
  const uint32_t gold = ui::rgba(248, 186, 42, 255);
  const uint32_t cyan = ui::rgba(36, 214, 244, 255);
  const PerksLayout L = compute_perks_layout(vw, vh);

  // Left/Center 5x5 FH2 Horizon Perks Grid panel.
  out_ui.shadow(L.gx0, L.gy0, L.gx0 + L.gw, L.gy1, ui::rgba(0, 0, 0, 140), 8.0f, 8.0f);
  out_ui.rect(L.gx0, L.gy0, L.gx0 + L.gw, L.gy1, card_bg_top(), 8.0f, card_bg_bottom());
  out_ui.frame(L.gx0, L.gy0, L.gx0 + L.gw, L.gy1, card_border_color(), 1.0f, 8.0f);
  out_ui.rect(L.gx0, L.gy0, L.gx0 + 4.0f, L.gy1, accent, 2.0f);

  ui::TextStyle ghdr{};
  ghdr.size = 15.0f;
  ghdr.color = ui::rgba(250, 252, 255, 255);
  ghdr.font = ui::Font::kE;
  draw_fitted_text(out_ui, L.gx0 + 18.0f, L.gy0 + 13.0f, "HORIZON PERKS GRID", ghdr, L.gw * 0.48f, 10.0f);

  const size_t unlocked_cnt = fh2_perk_unlocked_count(context_.fh2_perks_mask);
  char gsub[96];
  std::snprintf(gsub, sizeof(gsub), "%zu / 25 UNLOCKED   -   %d SKILL POINTS AVAILABLE", unlocked_cnt,
                std::max(0, context_.fh2_skill_points));
  ui::TextStyle gmeta{};
  gmeta.size = 10.0f;
  gmeta.color = ui::rgba(168, 192, 216, 240);
  gmeta.align = ui::Align::kRight;
  gmeta.font = ui::Font::kD;
  draw_fitted_text(out_ui, L.gx0 + L.gw - 18.0f, L.gy0 + 17.0f, gsub, gmeta, L.gw * 0.46f, 7.8f);

  ui::TextStyle legend_st{};
  legend_st.size = 8.5f;
  legend_st.color = ui::rgba(154, 174, 198, 225);
  legend_st.font = ui::Font::kB;
  draw_fitted_text(out_ui, L.gx0 + 18.0f, L.gy0 + 36.0f,
                   "UNLOCK PERKS ADJACENT TO ANY UNLOCKED TILE STARTING FROM CENTER (HORIZON ROOKIE)", legend_st,
                   L.gw - 36.0f, 7.0f);

  out_ui.rect(L.gx0 + 18.0f, L.gy0 + 54.0f, L.gx0 + L.gw - 18.0f, L.gy0 + 55.0f, ui::rgba(255, 255, 255, 30));

  const size_t focus_idx = std::min<size_t>(perk_cursor_, kFh2PerkCount - 1u);

  for (size_t idx = 0; idx < kFh2PerkCount; ++idx) {
    const size_t r = idx / 5u;
    const size_t c = idx % 5u;
    const float tx0 = L.grid_x0 + static_cast<float>(c) * (L.tile_w + L.tile_gap);
    const float ty0 = L.grid_y0 + static_cast<float>(r) * (L.tile_h + L.tile_gap);
    const float tx1 = tx0 + L.tile_w;
    const float ty1 = ty0 + L.tile_h;

    const ResolvedFh2Perk perk = resolve_fh2_perk_at(fh2_perks_, idx);
    const bool unlocked = fh2_perk_unlocked_id(context_.fh2_perks_mask, perk.id);
    const bool available = fh2_perk_adjacent_to_unlocked_grid(fh2_perks_, context_.fh2_perks_mask, idx);
    const bool focused = (idx == focus_idx);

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

    // Top row: status / cost pill on top-right + tile badge on top-left.
    const float pill_h = 18.0f;
    const float pill_w = unlocked ? 62.0f : (available ? 44.0f : 52.0f);
    const float px0 = tx1 - 7.0f - pill_w;
    const float py0 = ty0 + 7.0f;
    if (unlocked) {
      out_ui.rect(px0, py0, px0 + pill_w, py0 + pill_h, ui::rgba(24, 18, 28, 175), 3.0f);
      ui::TextStyle ust{};
      ust.size = 7.4f;
      ust.color = ui::rgba(255, 236, 152, 255);
      ust.align = ui::Align::kCenter;
      ust.font = ui::Font::kD;
      draw_fitted_text(out_ui, px0 + 0.5f * pill_w, py0 + 5.0f, "UNLOCKED", ust, pill_w - 6.0f, 6.5f);

      ui::TextStyle ck{};
      ck.size = 9.0f;
      ck.color = ui::rgba(255, 248, 214, 255);
      ck.font = ui::Font::kD;
      draw_fitted_text(out_ui, tx0 + 9.0f, py0 + 4.0f, "[OK]", ck, 34.0f, 7.0f);
    } else if (available) {
      const bool can_afford = (context_.fh2_skill_points >= perk.cost_sp);
      out_ui.rect(px0, py0, px0 + pill_w, py0 + pill_h,
                  can_afford ? ui::rgba(14, 72, 92, 235) : ui::rgba(86, 30, 38, 230), 3.0f);
      out_ui.frame(px0, py0, px0 + pill_w, py0 + pill_h,
                   can_afford ? ui::fade(cyan, 0.85) : ui::rgba(232, 96, 96, 180), 1.0f, 3.0f);
      char cbuf[16];
      std::snprintf(cbuf, sizeof(cbuf), "%d SP", perk.cost_sp);
      ui::TextStyle cst{};
      cst.size = 8.0f;
      cst.color = can_afford ? ui::rgba(196, 248, 255, 255) : ui::rgba(252, 186, 186, 255);
      cst.align = ui::Align::kCenter;
      cst.font = ui::Font::kD;
      draw_fitted_text(out_ui, px0 + 0.5f * pill_w, py0 + 4.5f, cbuf, cst, pill_w - 6.0f, 6.8f);

      ui::TextStyle av{};
      av.size = 7.6f;
      av.color = cyan;
      av.font = ui::Font::kD;
      draw_fitted_text(out_ui, tx0 + 9.0f, py0 + 5.0f, "OPEN", av, 40.0f, 6.5f);
    } else {
      out_ui.rect(px0, py0, px0 + pill_w, py0 + pill_h, ui::rgba(28, 34, 46, 210), 3.0f);
      char cbuf[16];
      std::snprintf(cbuf, sizeof(cbuf), "%d SP", perk.cost_sp);
      ui::TextStyle lst{};
      lst.size = 7.6f;
      lst.color = ui::rgba(128, 144, 166, 200);
      lst.align = ui::Align::kCenter;
      lst.font = ui::Font::kD;
      draw_fitted_text(out_ui, px0 + 0.5f * pill_w, py0 + 4.8f, cbuf, lst, pill_w - 6.0f, 6.5f);

      ui::TextStyle lk{};
      lk.size = 7.4f;
      lk.color = ui::rgba(110, 126, 148, 180);
      lk.font = ui::Font::kB;
      draw_fitted_text(out_ui, tx0 + 9.0f, py0 + 5.0f, "LOCKED", lk, 44.0f, 6.5f);
    }

    // Center perk title (2-line wrapped + fitted, zero clipping).
    ui::TextStyle tst{};
    tst.size = 10.2f;
    tst.color = unlocked ? ui::rgba(255, 255, 255, 255)
                         : (available ? ui::rgba(238, 248, 255, 250) : ui::rgba(136, 152, 174, 210));
    tst.align = ui::Align::kCenter;
    tst.font = ui::Font::kE;
    draw_wrapped_text(out_ui, tx0 + 0.5f * L.tile_w, ty0 + 36.0f, perk.title, tst, L.tile_w - 14.0f, 15.0f, 2, 7.2f);

    // Subtle bottom coordinate / root tag.
    ui::TextStyle bot_st{};
    bot_st.size = 7.2f;
    bot_st.color = unlocked ? ui::rgba(255, 240, 205, 210)
                            : (available ? ui::rgba(130, 224, 246, 210) : ui::rgba(96, 112, 134, 180));
    bot_st.align = ui::Align::kCenter;
    bot_st.font = ui::Font::kB;
    char coord_buf[24];
    if (idx == 12u) {
      std::snprintf(coord_buf, sizeof(coord_buf), "FESTIVAL ROOT");
    } else {
      std::snprintf(coord_buf, sizeof(coord_buf), "ROW %zu - COL %zu", r + 1u, c + 1u);
    }
    draw_fitted_text(out_ui, tx0 + 0.5f * L.tile_w, ty1 - 15.0f, coord_buf, bot_st, L.tile_w - 14.0f, 6.5f);
  }

  // Right-hand Perk Detail & Horizon Wheelspin Card.
  out_ui.shadow(L.cx0, L.cy0, L.cx0 + L.cw, L.cy1, ui::rgba(0, 0, 0, 140), 8.0f, 8.0f);
  out_ui.rect(L.cx0, L.cy0, L.cx0 + L.cw, L.cy1, card_bg_top(), 8.0f, card_bg_bottom());
  out_ui.frame(L.cx0, L.cy0, L.cx0 + L.cw, L.cy1, card_border_color(), 1.0f, 8.0f);
  out_ui.rect(L.cx0 + L.cw - 4.0f, L.cy0, L.cx0 + L.cw, L.cy1, accent, 2.0f);

  const ResolvedFh2Perk sel_perk = resolve_fh2_perk_at(fh2_perks_, focus_idx);
  const bool sel_unlocked = fh2_perk_unlocked_id(context_.fh2_perks_mask, sel_perk.id);
  const bool sel_avail = fh2_perk_adjacent_to_unlocked_grid(fh2_perks_, context_.fh2_perks_mask, focus_idx);
  const bool sel_afford = (context_.fh2_skill_points >= sel_perk.cost_sp);

  ui::TextStyle tag_st{};
  tag_st.size = 9.2f;
  tag_st.color = accent;
  tag_st.font = ui::Font::kE;
  draw_fitted_text(out_ui, L.cx0 + 18.0f, L.cy0 + 15.0f, "PERK DETAILS", tag_st, L.cw * 0.50f, 7.5f);

  char tile_pos[24];
  std::snprintf(tile_pos, sizeof(tile_pos), "TILE R%zu C%zu", (focus_idx / 5u) + 1u, (focus_idx % 5u) + 1u);
  ui::TextStyle pos_st{};
  pos_st.size = 8.8f;
  pos_st.color = ui::rgba(156, 178, 202, 230);
  pos_st.align = ui::Align::kRight;
  pos_st.font = ui::Font::kD;
  draw_fitted_text(out_ui, L.cx0 + L.cw - 18.0f, L.cy0 + 15.5f, tile_pos, pos_st, L.cw * 0.40f, 7.2f);

  ui::TextStyle pt_st{};
  pt_st.size = 15.0f;
  pt_st.color = ui::rgba(252, 254, 255, 255);
  pt_st.font = ui::Font::kE;
  draw_fitted_text(out_ui, L.cx0 + 18.0f, L.cy0 + 36.0f, sel_perk.title, pt_st, L.cw - 36.0f, 9.5f);

  // Status banner pill for selected perk.
  const float st_y0 = L.cy0 + 64.0f;
  const float st_y1 = st_y0 + 24.0f;
  uint32_t st_bg = ui::rgba(30, 38, 52, 230);
  uint32_t st_border = ui::rgba(255, 255, 255, 42);
  uint32_t st_txt_col = ui::rgba(182, 198, 218, 240);
  std::string st_label;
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
  } else {
    st_label = "LOCKED - UNLOCK AN ADJACENT TILE FIRST";
  }
  out_ui.rect(L.cx0 + 18.0f, st_y0, L.cx0 + L.cw - 18.0f, st_y1, st_bg, 4.0f);
  out_ui.frame(L.cx0 + 18.0f, st_y0, L.cx0 + L.cw - 18.0f, st_y1, st_border, 1.0f, 4.0f);
  ui::TextStyle st_st{};
  st_st.size = 8.8f;
  st_st.color = st_txt_col;
  st_st.align = ui::Align::kCenter;
  st_st.font = ui::Font::kD;
  draw_fitted_text(out_ui, L.cx0 + 0.5f * L.cw, st_y0 + 7.5f, st_label, st_st, L.cw - 48.0f, 7.0f);

  // Wrapped gameplay effect description.
  ui::TextStyle desc_st{};
  desc_st.size = 9.5f;
  desc_st.color = ui::rgba(210, 224, 240, 242);
  desc_st.font = ui::Font::kB;
  draw_wrapped_text(out_ui, L.cx0 + 18.0f, L.cy0 + 102.0f, sel_perk.desc, desc_st, L.cw - 36.0f, 16.0f, 3, 7.5f);

  out_ui.rect(L.cx0 + 18.0f, L.cy0 + 166.0f, L.cx0 + L.cw - 18.0f, L.cy0 + 167.0f, ui::rgba(255, 255, 255, 28));

  auto draw_perk_kv = [&](float y, const char* k, const std::string& v, uint32_t vcol) {
    ui::TextStyle kst{};
    kst.size = 9.2f;
    kst.color = ui::rgba(156, 176, 200, 232);
    kst.font = ui::Font::kB;
    draw_fitted_text(out_ui, L.cx0 + 18.0f, y, k, kst, L.cw * 0.48f, 7.5f);
    ui::TextStyle vst{};
    vst.size = 10.5f;
    vst.color = vcol;
    vst.align = ui::Align::kRight;
    vst.font = ui::Font::kD;
    draw_fitted_text(out_ui, L.cx0 + L.cw - 18.0f, y - 0.5f, v, vst, L.cw * 0.44f, 7.8f);
  };

  draw_perk_kv(L.cy0 + 182.0f, "SKILL POINTS", std::to_string(std::max(0, context_.fh2_skill_points)) + " SP", cyan);
  draw_perk_kv(L.cy0 + 210.0f, "PERK COST", std::to_string(sel_perk.cost_sp) + " SP",
               sel_afford ? ui::rgba(252, 212, 86, 255) : ui::rgba(236, 108, 102, 250));
  draw_perk_kv(L.cy0 + 238.0f, "PERKS OWNED", std::to_string(unlocked_cnt) + " / 25", ui::rgba(246, 250, 255, 255));

  // Clickable / [ENTER] UNLOCK PERK CTA button.
  uint32_t ubtn_top = ui::rgba(40, 48, 62, 230);
  uint32_t ubtn_bot = ui::rgba(30, 38, 52, 235);
  uint32_t ubtn_brd = ui::rgba(255, 255, 255, 42);
  std::string ubtn_lbl;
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
  } else {
    ubtn_lbl = "LOCKED - ADJACENT PERK REQUIRED";
  }
  out_ui.rect(L.cx0 + 18.0f, L.unlock_btn_y0, L.cx0 + L.cw - 18.0f, L.unlock_btn_y0 + L.unlock_btn_h, ubtn_top, 6.0f,
              ubtn_bot);
  out_ui.frame(L.cx0 + 18.0f, L.unlock_btn_y0, L.cx0 + L.cw - 18.0f, L.unlock_btn_y0 + L.unlock_btn_h, ubtn_brd, 1.4f,
               6.0f);
  ui::TextStyle ub_st{};
  ub_st.size = 10.8f;
  ub_st.color = ui::rgba(255, 255, 255, 255);
  ub_st.align = ui::Align::kCenter;
  ub_st.font = ui::Font::kE;
  draw_fitted_text(out_ui, L.cx0 + 0.5f * L.cw, L.unlock_btn_y0 + 18.0f, ubtn_lbl, ub_st, L.cw - 48.0f, 8.0f);

  // Horizontal section divider between Perks & Horizon Wheelspin module.
  const float div_y = L.cy0 + 340.0f;
  out_ui.rect(L.cx0 + 18.0f, div_y, L.cx0 + L.cw - 18.0f, div_y + 2.0f, ui::fade(magenta, 0.72));

  // Bottom HORIZON WHEELSPIN module.
  const float ws_y0 = div_y + 14.0f;
  ui::TextStyle ws_hdr{};
  ws_hdr.size = 12.0f;
  ws_hdr.color = gold;
  ws_hdr.font = ui::Font::kE;
  draw_fitted_text(out_ui, L.cx0 + 18.0f, ws_y0, "HORIZON WHEELSPIN", ws_hdr, L.cw * 0.56f, 8.5f);

  const int pending_ws = std::max(0, context_.fh2_pending_wheelspins);
  char pws_buf[32];
  std::snprintf(pws_buf, sizeof(pws_buf), "PENDING: %d", pending_ws);
  const float pws_w = 108.0f;
  const float pws_x0 = L.cx0 + L.cw - 18.0f - pws_w;
  out_ui.rect(pws_x0, ws_y0 - 3.0f, pws_x0 + pws_w, ws_y0 + 19.0f,
              pending_ws > 0 ? ui::rgba(232, 48, 128, 225) : ui::rgba(32, 40, 56, 230), 4.0f);
  ui::TextStyle pws_st{};
  pws_st.size = 8.8f;
  pws_st.color = pending_ws > 0 ? ui::rgba(255, 255, 255, 255) : ui::rgba(156, 174, 198, 225);
  pws_st.align = ui::Align::kCenter;
  pws_st.font = ui::Font::kD;
  draw_fitted_text(out_ui, pws_x0 + 0.5f * pws_w, ws_y0 + 3.0f, pws_buf, pws_st, pws_w - 10.0f, 7.0f);

  // Decorative 3-slot prize preview strip.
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

    ui::TextStyle st1{};
    st1.size = 9.2f;
    st1.color = ui::rgba(252, 254, 255, 255);
    st1.align = ui::Align::kCenter;
    st1.font = ui::Font::kD;
    draw_fitted_text(out_ui, sx0 + 0.5f * slot_w, slot_y0 + 14.0f, kSlotTitles[s], st1, slot_w - 8.0f, 7.0f);

    ui::TextStyle st2{};
    st2.size = 7.2f;
    st2.color = ui::rgba(176, 196, 218, 230);
    st2.align = ui::Align::kCenter;
    st2.font = ui::Font::kB;
    draw_fitted_text(out_ui, sx0 + 0.5f * slot_w, slot_y0 + 32.0f, kSlotTags[s], st2, slot_w - 8.0f, 6.5f);
  }

  // Last Wheelspin prize readout box.
  const float last_y0 = slot_y0 + slot_h + 12.0f;
  const float last_y1 = L.spin_btn_y0 - 14.0f;
  if (last_y1 - last_y0 >= 42.0f) {
    out_ui.rect(L.cx0 + 18.0f, last_y0, L.cx0 + L.cw - 18.0f, last_y1, ui::rgba(20, 27, 40, 232), 5.0f);
    out_ui.frame(L.cx0 + 18.0f, last_y0, L.cx0 + L.cw - 18.0f, last_y1, ui::rgba(255, 255, 255, 32), 1.0f, 5.0f);

    ui::TextStyle lk{};
    lk.size = 8.2f;
    lk.color = ui::rgba(156, 178, 202, 230);
    lk.font = ui::Font::kB;
    draw_fitted_text(out_ui, L.cx0 + 28.0f, last_y0 + 10.0f, "LAST WHEELSPIN PRIZE", lk, L.cw - 56.0f, 7.0f);

    const std::string last_prize = context_.fh2_last_wheelspin_label.empty()
                                       ? std::string("READY TO SPIN FOR CARS & CREDITS")
                                       : upper_ascii(context_.fh2_last_wheelspin_label);
    ui::TextStyle lv{};
    lv.size = 10.5f;
    lv.color = context_.fh2_last_wheelspin_label.empty() ? ui::rgba(196, 212, 230, 235) : gold;
    lv.font = ui::Font::kE;
    draw_fitted_text(out_ui, L.cx0 + 28.0f, last_y0 + 28.0f, last_prize, lv, L.cw - 56.0f, 7.8f);
  }

  // Clickable / [TAB] SPIN WHEELSPIN gold-magenta gradient CTA button.
  if (pending_ws > 0) {
    out_ui.rect(L.cx0 + 18.0f, L.spin_btn_y0, L.cx0 + L.cw - 18.0f, L.spin_btn_y0 + L.spin_btn_h, magenta, 6.0f, gold);
    out_ui.frame(L.cx0 + 18.0f, L.spin_btn_y0, L.cx0 + L.cw - 18.0f, L.spin_btn_y0 + L.spin_btn_h,
                 ui::rgba(255, 246, 214, 230), 1.8f, 6.0f);
  } else {
    out_ui.rect(L.cx0 + 18.0f, L.spin_btn_y0, L.cx0 + L.cw - 18.0f, L.spin_btn_y0 + L.spin_btn_h,
                ui::rgba(36, 44, 58, 230), 6.0f);
    out_ui.frame(L.cx0 + 18.0f, L.spin_btn_y0, L.cx0 + L.cw - 18.0f, L.spin_btn_y0 + L.spin_btn_h,
                 ui::rgba(255, 255, 255, 36), 1.0f, 6.0f);
  }

  ui::TextStyle sbtn_t{};
  sbtn_t.size = 12.5f;
  sbtn_t.color = pending_ws > 0 ? ui::rgba(255, 255, 255, 255) : ui::rgba(156, 174, 198, 230);
  sbtn_t.align = ui::Align::kCenter;
  sbtn_t.font = ui::Font::kE;
  draw_fitted_text(out_ui, L.cx0 + 0.5f * L.cw, L.spin_btn_y0 + 11.0f,
                   pending_ws > 0 ? "SPIN WHEELSPIN" : "NO WHEELSPINS PENDING", sbtn_t, L.cw - 48.0f, 9.0f);

  ui::TextStyle sbtn_sub{};
  sbtn_sub.size = 8.4f;
  sbtn_sub.color = pending_ws > 0 ? ui::rgba(255, 244, 224, 242) : ui::rgba(130, 148, 172, 215);
  sbtn_sub.align = ui::Align::kCenter;
  sbtn_sub.font = ui::Font::kB;
  draw_fitted_text(out_ui, L.cx0 + 0.5f * L.cw, L.spin_btn_y0 + 31.0f,
                   pending_ws > 0 ? "PRESS TAB OR CLICK TO SPIN" : "LEVEL UP TO EARN HORIZON WHEELSPINS", sbtn_sub,
                   L.cw - 48.0f, 7.0f);
}

void MultiGameShell::render_starter_car(ui::List& out_ui, float vw, float vh) const {
  const auto& opts = effective_starter_options();
  if (opts.empty()) return;

  const uint32_t accent = ui::rgba(246, 152, 24, 255);     // Horizon Amber
  const uint32_t magenta = ui::rgba(232, 48, 128, 255);    // Horizon Magenta
  const uint32_t cyan = ui::rgba(36, 214, 244, 255);       // Horizon Cyan
  const uint32_t gold = ui::rgba(250, 204, 58, 255);       // Horizon Gold

  const StarterCarLayout L = compute_starter_car_layout(vw, vh, opts.size());
  const size_t focus_idx = std::min(starter_cursor_, opts.size() - 1u);
  const size_t win_start =
      (opts.size() > L.visible_cards && focus_idx >= L.visible_cards) ? (focus_idx - L.visible_cards + 1u) : 0u;

  // Centered dark-glass Horizon Festival Starter Car Choice modal.
  out_ui.shadow(L.mx0, L.my0, L.mx0 + L.mw, L.my0 + L.mh, ui::rgba(0, 0, 0, 165), 10.0f, 10.0f);
  out_ui.rect(L.mx0, L.my0, L.mx0 + L.mw, L.my0 + L.mh, ui::rgba(11, 16, 26, 242), 10.0f,
              ui::rgba(7, 11, 19, 248));
  out_ui.frame(L.mx0, L.my0, L.mx0 + L.mw, L.my0 + L.mh, ui::rgba(255, 255, 255, 42), 1.2f, 10.0f);
  out_ui.rect(L.mx0 + 10.0f, L.my0, L.mx0 + L.mw - 10.0f, L.my0 + 4.0f, accent, 2.0f, magenta);

  const float modal_cx = L.mx0 + 0.5f * L.mw;

  ui::TextStyle eye_st{};
  eye_st.size = 9.5f;
  eye_st.color = accent;
  eye_st.align = ui::Align::kCenter;
  eye_st.font = ui::Font::kD;
  draw_fitted_text(out_ui, modal_cx, L.my0 + 17.0f, "HORIZON EUROPE FESTIVAL - NEW DRIVER WELCOME", eye_st,
                   L.mw - 64.0f, 7.5f);

  ui::TextStyle hdr_st{};
  hdr_st.size = 21.5f;
  hdr_st.color = ui::rgba(252, 254, 255, 255);
  hdr_st.align = ui::Align::kCenter;
  hdr_st.font = ui::Font::kE;
  draw_fitted_text(out_ui, modal_cx, L.my0 + 37.0f, "CHOOSE YOUR FIRST HORIZON CAR", hdr_st, L.mw - 64.0f, 13.0f);

  ui::TextStyle sub_st{};
  sub_st.size = 9.8f;
  sub_st.color = ui::rgba(176, 196, 218, 235);
  sub_st.align = ui::Align::kCenter;
  sub_st.font = ui::Font::kB;
  draw_fitted_text(out_ui, modal_cx, L.my0 + 69.0f,
                   "SELECT YOUR STARTING VEHICLE FOR THE SOUTHERN EUROPE ROAD TRIP", sub_st, L.mw - 64.0f, 7.5f);

  out_ui.rect(L.mx0 + 28.0f, L.my0 + 95.0f, L.mx0 + L.mw - 28.0f, L.my0 + 96.0f, ui::rgba(255, 255, 255, 30));

  // Render up to 3 centered starter car cards.
  for (size_t i = 0; i < L.visible_cards && (win_start + i) < opts.size(); ++i) {
    const size_t opt_idx = win_start + i;
    const auto& opt = opts[opt_idx];
    const bool sel = (opt_idx == focus_idx);
    const float cx0 = L.cards_x0 + static_cast<float>(i) * (L.card_w + L.card_gap);
    const float cy0 = L.cards_y0;
    const float cx1 = cx0 + L.card_w;
    const float cy1 = cy0 + L.card_h;

    if (sel) {
      out_ui.shadow(cx0, cy0, cx1, cy1, ui::fade(accent, 0.34), 8.0f, 8.0f);
    } else {
      out_ui.shadow(cx0, cy0, cx1, cy1, ui::rgba(0, 0, 0, 110), 6.0f, 6.0f);
    }

    out_ui.rect(cx0, cy0, cx1, cy1, sel ? ui::rgba(24, 30, 46, 245) : ui::rgba(16, 22, 34, 232), 8.0f,
                sel ? ui::rgba(16, 20, 32, 248) : ui::rgba(11, 15, 24, 238));
    out_ui.frame(cx0, cy0, cx1, cy1, sel ? accent : ui::rgba(255, 255, 255, 34), sel ? 2.0f : 1.0f, 8.0f);
    if (sel) {
      out_ui.rect(cx0 + 6.0f, cy0, cx1 - 6.0f, cy0 + 4.0f, accent, 2.0f, magenta);
    }

    // Top metadata row: option tag / SELECTED pill + year.
    char slot_buf[24];
    if (sel) {
      std::snprintf(slot_buf, sizeof(slot_buf), "SELECTED");
    } else {
      std::snprintf(slot_buf, sizeof(slot_buf), "OPTION 0%zu", opt_idx + 1u);
    }
    const float tag_w = 78.0f;
    out_ui.rect(cx0 + 16.0f, cy0 + 14.0f, cx0 + 16.0f + tag_w, cy0 + 31.0f,
                sel ? accent : ui::rgba(32, 42, 60, 230), 3.0f);
    ui::TextStyle tag_st{};
    tag_st.size = 8.0f;
    tag_st.color = sel ? ui::rgba(255, 255, 255, 255) : ui::rgba(176, 194, 216, 232);
    tag_st.align = ui::Align::kCenter;
    tag_st.font = ui::Font::kD;
    draw_fitted_text(out_ui, cx0 + 16.0f + 0.5f * tag_w, cy0 + 18.0f, slot_buf, tag_st, tag_w - 8.0f, 6.8f);

    ui::TextStyle yr_st{};
    yr_st.size = 10.5f;
    yr_st.color = sel ? gold : ui::rgba(164, 184, 208, 230);
    yr_st.align = ui::Align::kRight;
    yr_st.font = ui::Font::kD;
    draw_fitted_text(out_ui, cx1 - 16.0f, cy0 + 17.5f, std::to_string(opt.year), yr_st, 64.0f, 8.0f);

    // Hero visual panel: use real .xds car thumbnail if present in catalog, else crisp Make showcase card.
    const float hero_x0 = cx0 + 16.0f;
    const float hero_y0 = cy0 + 40.0f;
    const float hero_w = L.card_w - 32.0f;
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

      ui::TextStyle mk_hero{};
      mk_hero.size = 18.0f;
      mk_hero.color = sel ? ui::rgba(255, 255, 255, 255) : ui::rgba(204, 218, 236, 235);
      mk_hero.align = ui::Align::kCenter;
      mk_hero.font = ui::Font::kE;
      const std::string hero_lbl =
          opt.make_name.empty() ? upper_ascii(opt.media_name) : upper_ascii(opt.make_name);
      draw_fitted_text(out_ui, hero_x0 + 0.5f * hero_w, hero_y0 + 24.0f, hero_lbl, mk_hero, hero_w - 24.0f, 11.0f);

      ui::TextStyle sub_hero{};
      sub_hero.size = 8.4f;
      sub_hero.color = sel ? cyan : ui::rgba(136, 156, 180, 215);
      sub_hero.align = ui::Align::kCenter;
      sub_hero.font = ui::Font::kD;
      draw_fitted_text(out_ui, hero_x0 + 0.5f * hero_w, hero_y0 + 54.0f, "HORIZON FESTIVAL SHOWROOM", sub_hero,
                       hero_w - 24.0f, 7.0f);
    }

    // Year + Make line.
    ui::TextStyle mk_st{};
    mk_st.size = 9.2f;
    mk_st.color = sel ? accent : ui::rgba(164, 184, 208, 232);
    mk_st.font = ui::Font::kB;
    const std::string yr_mk = std::to_string(opt.year) + " " + upper_ascii(opt.make_name);
    draw_fitted_text(out_ui, cx0 + 16.0f, cy0 + 140.0f, yr_mk, mk_st, L.card_w - 32.0f, 7.4f);

    // Model / Display Name (up to 2 lines).
    ui::TextStyle nm_st{};
    nm_st.size = 14.0f;
    nm_st.color = ui::rgba(252, 254, 255, 255);
    nm_st.font = ui::Font::kE;
    const std::string disp = opt.display_name.empty() ? opt.media_name : opt.display_name;
    draw_wrapped_text(out_ui, cx0 + 16.0f, cy0 + 158.0f, disp, nm_st, L.card_w - 32.0f, 18.0f, 2, 9.5f);

    // Class + PI Badge + Starter tag.
    const std::string cls = opt.class_letter.empty() ? class_letter_for_pi("fh2", opt.pi) : opt.class_letter;
    draw_class_pi_badge(out_ui, cx0 + 16.0f, cy0 + 202.0f, 24.0f, cls, opt.pi);

    ui::TextStyle cls_tag{};
    cls_tag.size = 8.4f;
    cls_tag.color = sel ? cyan : ui::rgba(148, 168, 192, 220);
    cls_tag.align = ui::Align::kRight;
    cls_tag.font = ui::Font::kD;
    draw_fitted_text(out_ui, cx1 - 16.0f, cy0 + 209.0f, "FESTIVAL STARTER", cls_tag, L.card_w - 130.0f, 7.0f);

    out_ui.rect(cx0 + 16.0f, cy0 + 236.0f, cx1 - 16.0f, cy0 + 237.0f, ui::rgba(255, 255, 255, 28));

    // Car description (wrapped up to 3 lines cleanly above CTA button).
    ui::TextStyle desc_st{};
    desc_st.size = 9.0f;
    desc_st.color = sel ? ui::rgba(220, 232, 246, 244) : ui::rgba(164, 182, 204, 226);
    desc_st.font = ui::Font::kB;
    const std::string desc =
        opt.desc.empty() ? std::string("READY FOR SOUTHERN EUROPE CHAMPIONSHIPS & ROAD TRIPS") : opt.desc;
    draw_wrapped_text(out_ui, cx0 + 16.0f, cy0 + 248.0f, desc, desc_st, L.card_w - 32.0f, 15.0f, 3, 7.4f);

    // Bottom CTA button inside card.
    const float btn_y0 = cy1 - 52.0f;
    const float btn_y1 = cy1 - 14.0f;
    if (sel) {
      out_ui.rect(cx0 + 16.0f, btn_y0, cx1 - 16.0f, btn_y1, accent, 5.0f, magenta);
      out_ui.frame(cx0 + 16.0f, btn_y0, cx1 - 16.0f, btn_y1, ui::rgba(255, 244, 218, 220), 1.4f, 5.0f);
    } else {
      out_ui.rect(cx0 + 16.0f, btn_y0, cx1 - 16.0f, btn_y1, ui::rgba(28, 36, 52, 230), 5.0f);
      out_ui.frame(cx0 + 16.0f, btn_y0, cx1 - 16.0f, btn_y1, ui::rgba(255, 255, 255, 36), 1.0f, 5.0f);
    }
    ui::TextStyle bst{};
    bst.size = sel ? 10.8f : 9.5f;
    bst.color = sel ? ui::rgba(255, 255, 255, 255) : ui::rgba(182, 198, 218, 232);
    bst.align = ui::Align::kCenter;
    bst.font = ui::Font::kE;
    draw_fitted_text(out_ui, cx0 + 0.5f * L.card_w, btn_y0 + (sel ? 13.0f : 14.0f),
                     sel ? "[ENTER] SELECT CAR" : "CLICK TO CHOOSE", bst, L.card_w - 44.0f, 7.8f);
  }

  // Bottom prompt strip inside modal.
  out_ui.rect(L.mx0 + 28.0f, L.prompt_y0, L.mx0 + L.mw - 28.0f, L.prompt_y0 + L.prompt_h,
              ui::rgba(20, 28, 42, 232), 6.0f);
  out_ui.frame(L.mx0 + 28.0f, L.prompt_y0, L.mx0 + L.mw - 28.0f, L.prompt_y0 + L.prompt_h,
               ui::fade(accent, 0.55), 1.0f, 6.0f);
  ui::TextStyle pr_st{};
  pr_st.size = 10.5f;
  pr_st.color = ui::rgba(252, 236, 186, 252);
  pr_st.align = ui::Align::kCenter;
  pr_st.font = ui::Font::kD;
  draw_fitted_text(out_ui, modal_cx, L.prompt_y0 + 14.5f, "[LEFT/RIGHT] CHOOSE   [ENTER] SELECT CAR", pr_st,
                   L.mw - 84.0f, 8.0f);
}

}  // namespace carview
