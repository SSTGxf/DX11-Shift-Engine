#include "screens/shell_internal.h"

#include <algorithm>
#include <array>
#include <utility>
#include <vector>

namespace carview::shell_detail {
namespace {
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

constexpr std::array<PaintFinishSpec, MultiGameShell::kPaintFinishCount> kPaintFinishes = {{
    {"MANUFACTURER", cars::livery::VinylFinish::kGloss, 0.16f, 0.30f},
    {"METALLIC", cars::livery::VinylFinish::kMetallic, 0.24f, 0.85f},
    {"MATTE", cars::livery::VinylFinish::kMatte, 0.80f, 0.08f},
    {"PEARL", cars::livery::VinylFinish::kChrome, 0.12f, 0.72f},
    {"TWO-TONE", cars::livery::VinylFinish::kMetallic, 0.20f, 0.90f},
}};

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

constexpr std::array<LiveryPresetSpec, MultiGameShell::kLiveryPresetCount> kLiveryPresets = {{
    {"MOTORSPORT",
     "motorsport",
     {ui::rgba(194, 23, 28, 255), ui::rgba(247, 247, 250, 255), ui::rgba(235, 189, 46, 255)}},
    {"HORIZON", "horizon", {ui::rgba(23, 28, 48, 255), ui::rgba(240, 36, 122, 255), ui::rgba(15, 214, 235, 255)}},
    {"GULF", "gulf", {ui::rgba(107, 191, 235, 255), ui::rgba(245, 107, 15, 255), ui::rgba(15, 31, 66, 255)}},
    {"CLEAN STOCK", "clean", {ui::rgba(209, 28, 31, 255), ui::rgba(189, 199, 212, 255), ui::rgba(33, 36, 41, 255)}},
}};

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

}  // namespace

const std::array<UpgradeCategorySpec, MultiGameShell::kUpgradeCategoryCount>& upgrade_specs() {
  return kUpgradeSpecs;
}
const std::array<const char*, 4>& engine_swap_tier_names() {
  return kEngineSwapTierNames;
}
const std::array<const char*, 4>& drivetrain_swap_tier_names() {
  return kDrivetrainSwapTierNames;
}
const std::array<const char*, 4>& aspiration_swap_tier_names() {
  return kAspirationSwapTierNames;
}
const std::array<const char*, 4>& tier_names() {
  return kTierNames;
}
const std::array<const char*, 5>& stat_names() {
  return kStatNames;
}
const std::array<const char*, 4>& fm3_liveries() {
  return kFm3Liveries;
}
const std::array<const char*, 4>& fh2_liveries() {
  return kFh2Liveries;
}
const std::array<MenuItemSpec, 8>& fm3_main_menu() {
  return kFm3MainMenu;
}
const std::array<MenuItemSpec, 8>& fm4_main_menu() {
  return kFm4MainMenu;
}
const std::array<MenuItemSpec, 10>& fh2_main_menu() {
  return kFh2MainMenu;
}
const std::array<const char*, 6>& fh2_pause_tab_names() {
  return kFh2PauseTabNames;
}
const std::array<Fh2PerkSpec, MultiGameShell::kFh2PerkCount>& fh2_perk_specs() {
  return kFh2Perks;
}
const std::array<PaintFinishSpec, MultiGameShell::kPaintFinishCount>& paint_finishes() {
  return kPaintFinishes;
}
const std::array<PaintSwatchSpec, MultiGameShell::kPaintSwatchCount>& paint_swatches() {
  return kPaintSwatches;
}
const std::array<LiveryPresetSpec, MultiGameShell::kLiveryPresetCount>& livery_presets() {
  return kLiveryPresets;
}
const std::array<VinylShapeSpec, MultiGameShell::kVinylShapeCount>& vinyl_shapes() {
  return kVinylShapes;
}
const std::array<VinylInkSpec, MultiGameShell::kVinylInkCount>& vinyl_inks() {
  return kVinylInks;
}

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
        {"fh2_san_giovanni", "SAN GIOVANNI CLIFF CIRCUIT", "San Giovanni - 4 Laps - Class S2", "san_giovanni", 4, 28000,
         2100, false},
        {"fh2_montellino", "MONTELLINO HORIZON FINALE", "Montellino -> Castelletto - 5 Laps - Class S2", "montellino",
         5, 45000, 3200, false},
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
        {"fm4_benchmark", "BENCHMARK SPEED RING CUP", "PhysicsTrack - 4 Laps - Class A", "PhysicsTrack", 4, 18000, 1600,
         false},
        {"fm4_laguna", "LAGUNA SECA MANUFACTURER CUP", "Laguna Seca - 3 Laps - Class R3", "LagunaSeca", 3, 26000, 2150,
         false},
        {"fm4_lemans", "LE MANS WORLD CHAMPIONSHIP", "Le Mans Full - 3 Laps - Class R1", "LeMans", 3, 42000, 3400,
         false},
    };
  }
  return {
      {"fm3_laguna", "LAGUNA SECA LMP CUP", "Laguna Seca - 3 Laps - Class R3", "laguna_seca", 3, 18000, 1450, false},
      {"fm3_sebring", "SEBRING GT CHALLENGE", "Sebring Full - 4 Laps - Class R2", "sebring", 4, 24000, 1850, false},
      {"fm3_mugello", "MUGELLO CLUB SPRINT", "Mugello Full - 3 Laps - Class A", "mugello", 3, 15000, 1200, false},
      {"fm3_silverstone", "SILVERSTONE GRAND PRIX", "Silverstone GP - 5 Laps - Class R1", "silverstone", 5, 32000, 2400,
       false},
      {"fm3_suzuka", "SUZUKA TOURING MASTERS", "Suzuka Full - 4 Laps - Class S", "suzuka", 4, 21000, 1650, false},
  };
}

}  // namespace carview::shell_detail
