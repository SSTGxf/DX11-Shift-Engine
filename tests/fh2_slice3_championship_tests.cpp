// Wave 5 Slice 3: Sisteron Citadel Circuit Championship, TrackRoute411 8-car grid,
// RaceDirector Lap-1 pre-start monotonicity, 4-stage podium/CR/XP payouts, and save continuity.
#include <array>
#include <chrono>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "drive/from_physics.h"
#include "drive/vehicle.h"
#include "games/fh2/fh2_road_trip.h"
#include "games/fh2/fh2_save.h"
#include "games/fh2/fh2_session.h"
#include "race/owt.h"
#include "race/race_director.h"
#include "race/racing_line_provider.h"
#include "race/route.h"
#include "race/route_grid_builder.h"
#include "shift/vfs/vfs.h"

namespace {

namespace fh2 = shift::games::fh2;
namespace fs = std::filesystem;
int g_failures = 0;

void check(bool condition, const char* expression, int line) {
  if (condition) return;
  std::cerr << "FAIL line " << line << ": " << expression << '\n';
  ++g_failures;
}

#define CHECK(expression) check(static_cast<bool>(expression), #expression, __LINE__)

struct TempDir {
  fs::path path;
  explicit TempDir(const char* tag) {
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    path = fs::temp_directory_path() / ("shift_fh2_slice3_" + std::string(tag) + std::to_string(stamp));
    CHECK(fs::create_directory(path));
  }
  ~TempDir() {
    std::error_code error;
    fs::remove_all(path, error);
  }
};

void push_be32(std::vector<uint8_t>& buf, uint32_t v) {
  buf.push_back(uint8_t((v >> 24) & 0xFFu));
  buf.push_back(uint8_t((v >> 16) & 0xFFu));
  buf.push_back(uint8_t((v >> 8) & 0xFFu));
  buf.push_back(uint8_t(v & 0xFFu));
}

void push_bef(std::vector<uint8_t>& buf, float f) {
  uint32_t u = 0;
  std::memcpy(&u, &f, 4);
  push_be32(buf, u);
}

// Builds a valid OWTM v1 circular track centered at (0, 0) with radius R meters.
race::AiLineFile make_oval_ai_line(double radius_m, size_t npts) {
  race::AiLineFile line{};
  line.version = 1;
  line.closed = true;
  line.points.reserve(npts);
  constexpr double kTwoPi = 6.28318530717958647692;
  for (size_t i = 0; i < npts; ++i) {
    const double th = (kTwoPi * double(i)) / double(npts);
    const double x = radius_m * std::sin(th);
    const double z = radius_m * std::cos(th);
    // Outward radial left vector with 8m half-width.
    const double lx = -8.0 * std::sin(th);
    const double lz = -8.0 * std::cos(th);
    race::AiLinePoint pt{};
    pt.x = float(x);
    pt.y = 0.0f;
    pt.z = float(z);
    pt.lx = float(lx);
    pt.ly = 0.0f;
    pt.lz = float(lz);
    pt.offset = 0.0f;
    line.points.push_back(pt);
  }
  return line;
}

std::vector<uint8_t> serialize_owt_v1(const race::AiLineFile& line) {
  std::vector<uint8_t> b;
  b.reserve(32u + line.points.size() * 48u + 16u);
  b.insert(b.end(), {'O', 'W', 'T', 'M'});
  push_be32(b, 1u);
  push_be32(b, 0u);
  push_be32(b, 0u);
  push_be32(b, uint32_t(line.points.size()));
  push_be32(b, line.closed ? 1u : 0u);
  push_be32(b, 0u);
  push_be32(b, 0u);
  for (const auto& pt : line.points) {
    push_bef(b, pt.x);
    push_bef(b, pt.y);
    push_bef(b, pt.z);
    push_bef(b, 0.0f);
    push_bef(b, pt.lx);
    push_bef(b, pt.ly);
    push_bef(b, pt.lz);
    push_bef(b, 0.0f);
    push_bef(b, pt.offset);
    push_bef(b, 0.0f);
    push_bef(b, 0.0f);
    push_bef(b, 0.0f);
  }
  b.insert(b.end(), {'O', 'W', 'T', 'M'});
  push_be32(b, 1u);
  push_be32(b, 0u);
  push_be32(b, 0u);
  return b;
}

void test_citadel_championship_def_and_retail_owt_loading() {
  const fh2::Fh2Catalog cat = fh2::Fh2Catalog::make_canonical_fallback();
  const fh2::Fh2ChampionshipDef def = fh2::make_sisteron_citadel_championship_def(cat);
  CHECK(def.stages.size() == 4u);
  CHECK(def.stages[0].name == "Citadel Circuit");
  CHECK(def.stages[0].route_id == 411);
  CHECK(def.stages[0].laps == 3);
  CHECK(fh2::parse_race_type(def.stages[0].race_type) == fh2::Fh2RaceType::kCircuit);

  const auto line = make_oval_ai_line(260.0, 96u);
  const auto bytes = serialize_owt_v1(line);
  auto mem = std::make_shared<shift::vfs::MemoryMount>("slice3_test");
  mem->add_file("media/aiopenworld/anthem/ribbon_00/Route411.owt", bytes);
  shift::vfs::VirtualFileSystem vfs;
  vfs.mount(mem, shift::vfs::MountLayer::kBaseDisc);

  fh2::Fh2ChampionshipSession champ;
  fh2::Fh2CarEligibilityInput car{};
  car.pi = 956;
  car.class_id = 6;
  CHECK(champ.start(def, nullptr, car, &vfs, nullptr));
  CHECK(champ.has_owt_route());
  CHECK(champ.active_owt().closed);
  CHECK(champ.active_owt().points.size() == 96u);
}

void test_route_grid_builder_and_start_line() {
  constexpr const char* kRouteXml = R"(
<TrackRoute>
  <NamedTransforms>
    <NamedTransform name='start_location_00' width='4.0'>
      <Transform pos.x='-4170.19' pos.y='71.51' pos.z='-1742.39' facing.x='4.0' facing.y='0.0' facing.z='0.06'/>
    </NamedTransform>
    <NamedTransform name='start_location_01' width='4.0'>
      <Transform pos.x='-4180.27' pos.y='70.98' pos.z='-1737.53' facing.x='4.0' facing.y='0.0' facing.z='0.06'/>
    </NamedTransform>
    <NamedTransform name='start_location_02' width='4.0'>
      <Transform pos.x='-4190.19' pos.y='69.81' pos.z='-1742.70' facing.x='4.0' facing.y='0.0' facing.z='0.06'/>
    </NamedTransform>
    <NamedTransform name='start_location_03' width='4.0'>
      <Transform pos.x='-4200.27' pos.y='69.06' pos.z='-1737.84' facing.x='4.0' facing.y='0.0' facing.z='0.06'/>
    </NamedTransform>
    <NamedTransform name='start_location_04' width='4.0'>
      <Transform pos.x='-4209.36' pos.y='67.73' pos.z='-1743.58' facing.x='3.96' facing.y='0.0' facing.z='0.57'/>
    </NamedTransform>
    <NamedTransform name='start_location_05' width='4.0'>
      <Transform pos.x='-4219.97' pos.y='66.58' pos.z='-1740.03' facing.x='3.96' facing.y='0.0' facing.z='0.57'/>
    </NamedTransform>
    <NamedTransform name='start_location_06' width='4.0'>
      <Transform pos.x='-4228.81' pos.y='65.16' pos.z='-1747.18' facing.x='3.92' facing.y='0.0' facing.z='0.77'/>
    </NamedTransform>
    <NamedTransform name='start_location_07' width='4.0'>
      <Transform pos.x='-4239.59' pos.y='64.32' pos.z='-1744.19' facing.x='3.92' facing.y='0.0' facing.z='0.77'/>
    </NamedTransform>
    <NamedTransform name='finish_line' width='2.5'>
      <Transform pos.x='-4156.83' pos.y='72.80' pos.z='-1739.65' facing.x='3.99' facing.y='0.0' facing.z='-0.15'/>
    </NamedTransform>
  </NamedTransforms>
</TrackRoute>
)";
  race::Route route{};
  std::string err;
  CHECK(race::parse_route(kRouteXml, route, &err));
  CHECK(route.slots().size() == 8u);

  const auto grid = race::build_grid_from_route_slots(route, 8u, 7u);
  CHECK(grid.size() == 8u);
  // Player (index 0) occupies P8 (start_location_07); AI 1 occupies P1 (start_location_00).
  CHECK(std::fabs(grid[0].x - (-4239.59)) < 0.05);
  CHECK(std::fabs(grid[0].z - (-1744.19)) < 0.05);
  CHECK(std::fabs(grid[1].x - (-4170.19)) < 0.05);
  CHECK(std::fabs(grid[7].x - (-4228.81)) < 0.05);

  std::array<double, 2> lpos{}, ldir{};
  CHECK(race::extract_route_start_line(route, lpos, ldir));
  CHECK(std::fabs(lpos[0] - (-4156.83)) < 0.05);
  CHECK(ldir[0] > 0.95);
  CHECK(race::crossed_start_line_forward(lpos, ldir, {-4160.0, -1739.5}, {-4153.0, -1739.5}, 24.0));
  CHECK(!race::crossed_start_line_forward(lpos, ldir, {-4170.0, -1739.5}, {-4160.0, -1739.5}, 24.0));
  CHECK(!race::crossed_start_line_forward(lpos, ldir, {-4153.0, -1739.5}, {-4160.0, -1739.5}, 24.0));
  CHECK(!race::crossed_start_line_forward(lpos, ldir, {-4160.0, -1700.0}, {-4153.0, -1700.0}, 24.0));
}

void test_race_director_pre_start_grid_ordering_and_3lap_finish() {
  const auto line = make_oval_ai_line(260.0, 120u);
  race::OwtRacingLineProvider provider(line);
  race::RaceDirector dir;
  race::RaceRulesConfig rules{};
  rules.mode = race::RaceModeKind::kCircuitRace;
  rules.total_laps = 3u;
  dir.configure(provider, rules, 8u);
  dir.set_checkpoint_gates(
      race::RaceDirector::build_checkpoint_gates_from_spline(provider.ai_line().points, 250.0, 16.0, true));

  // Place 8 cars behind start/finish: car 1 at pole (-10m), ..., car 0 (player) at P8 (-80m).
  drive::CarParams params{};
  std::vector<std::unique_ptr<drive::Vehicle>> vehs;
  std::vector<const drive::Vehicle*> ptrs;
  const auto raw_grid = dir.build_starting_grid(8u, 10.0, 2.0);
  CHECK(raw_grid.size() == 8u);
  for (size_t i = 0; i < 8u; ++i) {
    auto v = std::make_unique<drive::Vehicle>(params);
    const size_t slot = (i == 0) ? 7u : (i - 1u);
    v->reset({raw_grid[slot].x, 0.2, raw_grid[slot].z}, raw_grid[slot].heading_rad);
    ptrs.push_back(v.get());
    vehs.push_back(std::move(v));
  }

  // Initial grid step: player must be P8 and zero missed checkpoints.
  dir.step(ptrs, 0.01);
  CHECK(dir.racer(0) != nullptr);
  CHECK(dir.racer(0)->position == 8u);
  CHECK(!dir.racer(0)->missed_checkpoint);
  CHECK(dir.racer(1)->position == 1u);

  // Move P1 (car 1) past start/finish into Lap 1 positive s while P8 (player) is still behind s=0:
  // P1 must remain 1st and player must remain 8th (no start-line wraparound position inversion!).
  const auto& pts = provider.ai_line().points;
  vehs[1]->reset({double(pts[3].x), 0.2, double(pts[3].z)}, 0.0);
  dir.step(ptrs, 0.05);
  CHECK(dir.racer(1)->position == 1u);
  CHECK(dir.racer(0)->position == 8u);
  CHECK(!dir.racer(0)->missed_checkpoint);

  // Advance player through 3 full laps around all checkpoint gates and verify clean finish.
  for (int lap = 0; lap < 3; ++lap) {
    for (size_t idx = 0; idx < pts.size(); ++idx) {
      vehs[0]->reset({double(pts[idx].x), 0.2, double(pts[idx].z)}, 0.0);
      dir.step(ptrs, 0.05);
    }
    // Cross the closing start/finish gate cleanly at point 0.
    vehs[0]->reset({double(pts[0].x), 0.2, double(pts[0].z)}, 0.0);
    dir.step(ptrs, 0.05);
  }
  CHECK(dir.racer(0)->finished);
  CHECK(dir.racer(0)->lap_times_s.size() == 3u);
  CHECK(dir.racer(0)->finish_order == 1u);
}

void test_road_trip_championship_podium_payout_and_save_continuity() {
  TempDir dir("champ_save");
  shift::vfs::VirtualFileSystem vfs;
  fh2::Fh2OpenWorldSession session;
  std::string err;
  CHECK(session.init(vfs, dir.path, &err));
  session.opening().mark_completed();
  session.set_active_car_media("AUD_R8Plus_13");
  session.set_active_hub("sisteron");
  session.set_tod_hour(23.5f);

  // 1. Road Trip convoy to Sisteron (hub index 1).
  CHECK(session.start_road_trip(1));
  CHECK(session.hud_summary().road_trip_active);
  const auto* sisteron = session.catalog().find_hub_by_key("sisteron");
  CHECK(sisteron != nullptr);
  const int xp_before_rt = session.progression().driver_xp();
  fh2::Fh2VehicleInput vin{};
  vin.position = sisteron ? sisteron->position : std::array<double, 3>{-4150.0, 67.8, -1727.4};
  session.step(0.1, vin);
  CHECK(!session.hud_summary().road_trip_active);
  CHECK(session.road_trip().state().convoy_arrived);
  CHECK(session.road_trip().state().road_trips_completed == 1);
  CHECK(session.progression().driver_xp() >= xp_before_rt + 1500);

  // 2. Run all 4 stages of Sisteron Citadel Circuit Championship -> Podium/Victory payout.
  const auto def = fh2::make_sisteron_citadel_championship_def(session.catalog());
  fh2::Fh2CarEligibilityInput elig{};
  elig.pi = 956;
  elig.class_id = 6;
  CHECK(session.championship().start(def, nullptr, elig, &vfs, &err));
  const int64_t cr_before = session.progression().credits();
  const int xp_before = session.progression().driver_xp();

  const std::array<int, 4> places = {2, 1, 1, 1};
  int total_stage_pts = 0;
  for (size_t s = 0; s < 4u; ++s) {
    const auto pay = session.complete_championship_stage(places[s]);
    CHECK(pay.place == places[s]);
    CHECK(pay.credits > 0);
    CHECK(pay.xp > 0);
    total_stage_pts += pay.points_awarded;
    const bool has_next = session.advance_championship_stage();
    CHECK(has_next == (s < 3u));
  }
  CHECK(total_stage_pts == 16 + 20 + 20 + 20);
  const auto outcome = session.finalize_championship();
  CHECK(outcome.finished);
  CHECK(outcome.podium);
  CHECK(outcome.won);
  CHECK(outcome.trophy_awarded);
  CHECK(outcome.player_points == 76);
  CHECK(outcome.bonus_credits > 0);
  CHECK(outcome.bonus_xp > 0);
  CHECK(session.progression().credits() > cr_before + outcome.bonus_credits);
  CHECK(session.progression().driver_xp() > xp_before + outcome.bonus_xp);
  CHECK(session.road_trip().completed_championship_ids().count(def.id) == 1u);
  CHECK(session.road_trip().won_championship_ids().count(def.id) == 1u);

  // 3. Save & reload continuity.
  const int64_t saved_cr = session.progression().credits();
  const int saved_xp = session.progression().driver_xp();
  const int saved_lvl = session.progression().driver_level();
  CHECK(session.save(&err));

  fh2::Fh2OpenWorldSession reloaded;
  CHECK(reloaded.init(vfs, dir.path, &err));
  CHECK(reloaded.has_loaded_save());
  CHECK(reloaded.progression().credits() == saved_cr);
  CHECK(reloaded.progression().driver_xp() == saved_xp);
  CHECK(reloaded.progression().driver_level() == saved_lvl);
  CHECK(reloaded.road_trip().completed_championship_ids().count(def.id) == 1u);
  CHECK(reloaded.road_trip().won_championship_ids().count(def.id) == 1u);
  CHECK(reloaded.road_trip().state().road_trips_completed == 1);
  CHECK(std::fabs(reloaded.saved_tod_hour() - 23.5f) < 0.01f);
}

class UphillSlopeGround final : public drive::Ground {
 public:
  explicit UphillSlopeGround(double slope_dz) : slope_(slope_dz) {}
  bool raycast(const drive::Vec3& o, const drive::Vec3& d, double max_t, drive::Hit& h) const override {
    // Plane y = slope_ * z, normal = normalize(0, 1, -slope_).
    const double denom = d.y - slope_ * d.z;
    if (std::fabs(denom) < 1e-9) return false;
    const double t = (slope_ * o.z - o.y) / denom;
    if (t < 0.0 || t > max_t) return false;
    const double nlen = std::hypot(1.0, slope_);
    h.distance = t;
    h.normal = {0.0, 1.0 / nlen, -slope_ / nlen};
    h.grip = 1.0;
    h.surface = 0;
    return true;
  }

 private:
  double slope_ = 0.0;
};

void test_countdown_rev_and_uphill_launch_physics() {
  // 1. RaceDirector::start_countdown(10.0) must hold kCountdown and keep race_clock_s()==0.0
  //    for the full 4 s GET/READY window until start_countdown(0.0) releases GO!.
  race::AiLineFile owt = make_oval_ai_line(80.0, 64u);
  race::OwtRacingLineProvider line(std::move(owt));
  race::RaceDirector dir;
  race::RaceRulesConfig cfg{};
  cfg.mode = race::RaceModeKind::kCircuitRace;
  cfg.total_laps = 3u;
  dir.configure(line, cfg, 1u);
  dir.set_phase(race::RacePhase::kPreRace);

  drive::CarParams params = drive::build_car_params_from_rows({});
  params.layout = drive::CarParams::Layout::kAll;
  params.rear_split = 0.65;
  params.mass = 1670.0;
  params.torque_scale = 540.0;
  params.redline_rpm = 8500.0;
  params.launch_rpm = 5500.0;
  drive::Vehicle veh(params);
  UphillSlopeGround ground(0.114);  // Sisteron Citadel Circuit 11.4% uphill grid slope.
  veh.reset({0.0, 0.85, 0.0}, 0.0);
  veh.settle_on_ground(ground);
  std::vector<const drive::Vehicle*> ptrs{&veh};

  // Pre-race stationary hold (brake=0.25, throttle=0.0).
  for (int k = 0; k < 30; ++k) {
    drive::Input in{};
    in.brake = 0.25;
    veh.step(in, ground);
  }
  dir.start_countdown(10.0);
  double peak_countdown_rpm = 0.0;
  const int countdown_steps = int(std::lround(4.0 / drive::Vehicle::kStep));
  for (int k = 0; k < countdown_steps; ++k) {
    drive::Input in{};
    in.brake = 0.25;
    const double target_rpm = std::clamp(params.launch_rpm * 0.98, 3800.0, params.redline_rpm * 0.66);
    in.throttle = std::clamp((target_rpm - veh.rpm()) / 1200.0 + 0.22, 0.0, 0.85);
    veh.step(in, ground);
    dir.step(ptrs, drive::Vehicle::kStep);
    peak_countdown_rpm = std::max(peak_countdown_rpm, veh.rpm());
  }
  CHECK(dir.phase() == race::RacePhase::kCountdown);
  CHECK(dir.race_clock_s() == 0.0);
  CHECK(std::fabs(veh.speed()) < 0.08);
  CHECK(peak_countdown_rpm >= 4500.0);

  // GO! release -> immediate launch with RT=0.86, zero uphill rollback.
  dir.start_countdown(0.0);
  CHECK(dir.phase() == race::RacePhase::kRacing);
  double min_launch_speed = 1e9;
  const int launch_steps = int(std::lround(1.0 / drive::Vehicle::kStep));
  for (int k = 0; k < launch_steps; ++k) {
    drive::Input in{};
    in.throttle = 220.0 / 255.0;
    veh.step(in, ground);
    dir.step(ptrs, drive::Vehicle::kStep);
    min_launch_speed = std::min(min_launch_speed, veh.speed());
  }
  CHECK(min_launch_speed > -0.05);
  CHECK(veh.speed() * 3.6 >= 18.0);
  CHECK(dir.race_clock_s() > 0.8 && dir.race_clock_s() < 1.2);
}

}  // namespace

int main() {
  test_citadel_championship_def_and_retail_owt_loading();
  test_route_grid_builder_and_start_line();
  test_race_director_pre_start_grid_ordering_and_3lap_finish();
  test_road_trip_championship_podium_payout_and_save_continuity();
  test_countdown_rev_and_uphill_launch_physics();
  if (g_failures != 0) return 1;
  std::cout << "fh2_slice3_championship_tests: all assertions passed.\n";
  return 0;
}
