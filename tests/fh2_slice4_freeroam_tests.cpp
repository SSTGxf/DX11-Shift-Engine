#include <cmath>
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

#include "fh2_audio_stingers.h"
#include "freeroam/board_smash.h"
#include "games/fh2/fh2_collectibles.h"
#include "games/fh2/fh2_live_audio_engine.h"
#include "games/fh2/fh2_save.h"
#include "games/fh2/fh2_session.h"
#include "shift/vfs/vfs.h"

namespace {

int g_fails = 0;

void check_impl(bool cond, const char* expr, int line) {
  if (!cond) {
    std::fprintf(stderr, "FAIL [line %d]: %s\n", line, expr);
    ++g_fails;
  }
}

#define CHECK(expr) check_impl(static_cast<bool>(expr), #expr, __LINE__)

std::filesystem::path make_temp_state_dir(const char* tag) {
  const auto dir = std::filesystem::temp_directory_path() / ("shift_fh2_slice4_" + std::string(tag));
  std::error_code ec;
  std::filesystem::remove_all(dir, ec);
  std::filesystem::create_directories(dir, ec);
  return dir;
}

void test_shared_board_smash_obb_and_impulse() {
  const freeroam::BoardHitBox board = freeroam::make_board_hitbox_from_yaw(100.0, 50.0, 200.0, 0.0);

  // Direct moving hit smashes cleanly.
  freeroam::SweptCarFootprint car_hit{100.0, 50.5, 199.0, 0.0, 1.0, 0.95, 2.25, 25.0, 0.4};
  CHECK(freeroam::test_board_obb_hit(car_hit, board));

  // Fast car that stepped past board center within the tick still hits via backward motion sweep.
  freeroam::SweptCarFootprint car_fast{100.0, 50.2, 203.2, 0.0, 1.0, 0.95, 2.25, 65.0, 4.5};
  CHECK(freeroam::test_board_obb_hit(car_fast, board));

  // Vertical terrace/overpass separation (5.9 m > 3.5 m tolerance, e.g. Sisteron y=73.7 vs road y=67.8) must NOT hit.
  freeroam::SweptCarFootprint car_below{100.0, 44.1, 200.0, 0.0, 1.0, 0.95, 2.25, 30.0, 0.5};
  CHECK(!freeroam::test_board_obb_hit(car_below, board));

  // Nearly stationary car below break speed threshold must NOT smash.
  freeroam::SweptCarFootprint car_idle{100.0, 50.0, 200.0, 0.0, 1.0, 0.95, 2.25, 0.05, 0.0};
  CHECK(!freeroam::test_board_obb_hit(car_idle, board));

  // Break deceleration impulse opposes velocity and scales with 20 kg board mass.
  const auto imp = freeroam::compute_board_break_impulse({20.0, 0.0, 10.0}, 1500.0);
  CHECK(imp[0] < -200.0 && imp[2] < -100.0 && std::fabs(imp[1]) < 1e-9);
  const auto zero_imp = freeroam::compute_board_break_impulse({0.1, 0.0, 0.1}, 1500.0);
  CHECK(std::fabs(zero_imp[0]) < 1e-9 && std::fabs(zero_imp[2]) < 1e-9);
}

void test_bonus_board_smash_discount_and_reload_continuity() {
  namespace fh2 = shift::games::fh2;
  const auto state_dir = make_temp_state_dir("boards");
  shift::vfs::VirtualFileSystem vfs;

  fh2::Fh2OpenWorldSession sess;
  std::string err;
  CHECK(sess.init(vfs, state_dir, &err));
  CHECK(sess.collectibles().total_boards() == 150);
  CHECK(sess.fast_travel_cost_cr() == 10000);

  // Smash 17 Fast Travel boards (matching Oracle freeroam seed: 10,000 - 17*200 = 6,600 CR).
  int ft_smashed = 0;
  int next_ft_board_idx = -1;
  int next_xp_board_idx = -1;
  const auto& boards = sess.collectibles().boards();
  for (size_t i = 0; i < boards.size(); ++i) {
    if (boards[i].kind == fh2::Fh2BonusBoardKind::kFastTravel) {
      if (ft_smashed < 17) {
        CHECK(sess.collectibles().smash_board(boards[i].id));
        ++ft_smashed;
      } else if (next_ft_board_idx < 0) {
        next_ft_board_idx = static_cast<int>(i);
      }
    } else if (next_xp_board_idx < 0) {
      next_xp_board_idx = static_cast<int>(i);
    }
  }
  CHECK(ft_smashed == 17);
  CHECK(sess.fast_travel_cost_cr() == 6600);
  CHECK(next_ft_board_idx >= 0 && next_xp_board_idx >= 0);

  // Passing 6 m below an XP board must NOT smash it.
  const auto& xp_bd = boards[static_cast<size_t>(next_xp_board_idx)];
  const int xp_before = sess.progression().driver_xp();
  fh2::Fh2VehicleInput in{};
  in.position = {xp_bd.position[0], xp_bd.position[1] - 6.0, xp_bd.position[2]};
  in.speed_mps = 35.0;
  in.heading_rad = 0.0;
  sess.step(0.05, in);
  CHECK(!sess.collectibles().is_board_smashed(xp_bd.id));
  CHECK(sess.progression().driver_xp() == xp_before);

  // Driving physically through the XP board smashes it and awards XP.
  in.position = {xp_bd.position[0], xp_bd.position[1], xp_bd.position[2]};
  sess.step(0.05, in);
  CHECK(sess.collectibles().is_board_smashed(xp_bd.id));
  CHECK(sess.progression().driver_xp() > xp_before);

  // Driving physically through the 18th FT board lowers Fast Travel cost from 6,600 -> 6,400 CR.
  const auto& ft_bd = boards[static_cast<size_t>(next_ft_board_idx)];
  in.position = {ft_bd.position[0], ft_bd.position[1], ft_bd.position[2]};
  sess.step(0.05, in);
  CHECK(sess.collectibles().is_board_smashed(ft_bd.id));
  CHECK(sess.fast_travel_cost_cr() == 6400);

  const int expected_boards = sess.collectibles().boards_smashed();
  const int expected_xp = sess.progression().driver_xp();
  CHECK(sess.save(&err));

  // Reload in a brand-new session and confirm smashed boards & FT discount persist.
  fh2::Fh2OpenWorldSession reloaded;
  CHECK(reloaded.init(vfs, state_dir, &err));
  CHECK(reloaded.collectibles().boards_smashed() == expected_boards);
  CHECK(reloaded.collectibles().is_board_smashed(xp_bd.id));
  CHECK(reloaded.collectibles().is_board_smashed(ft_bd.id));
  CHECK(reloaded.fast_travel_cost_cr() == 6400);
  CHECK(reloaded.progression().driver_xp() == expected_xp);
}

void test_speed_trap_pb_rewind_cancel_and_reload() {
  namespace fh2 = shift::games::fh2;
  const auto state_dir = make_temp_state_dir("speed");
  shift::vfs::VirtualFileSystem vfs;

  fh2::Fh2OpenWorldSession sess;
  std::string err;
  CHECK(sess.init(vfs, state_dir, &err));
  const auto& traps = sess.catalog().speed_activities.traps;
  CHECK(!traps.empty());
  const auto& trap = traps.front();
  const double gx = trap.gate.right[0] - trap.gate.left[0];
  const double gz = trap.gate.right[2] - trap.gate.left[2];
  const double gl = std::max(1.0, std::hypot(gx, gz));
  const double nx = -gz / gl;
  const double nz = gx / gl;

  // Cross gate at 35 m/s (~126 km/h) -> triggers PB.
  auto* st = sess.collectibles().speed_tracker();
  CHECK(st != nullptr);
  const double cx = trap.gate.center[0], cy = trap.gate.center[1], cz = trap.gate.center[2];
  auto ev1 = st->step(0.1, 1.0, cx - nx * 4.0, cz - nz * 4.0, cx + nx * 4.0, cz + nz * 4.0, 35.0, cy);
  CHECK(ev1.size() == 1u && ev1[0].kind == freeroam::SpeedActivityEvent::kTrapTriggered && ev1[0].is_new_pb);
  const double pb1 = st->best_trap_mph(trap.id);
  CHECK(pb1 > 70.0);

  // Slower crossing after cooldown does NOT overwrite PB.
  auto ev2 = st->step(0.1, 12.0, cx - nx * 4.0, cz - nz * 4.0, cx + nx * 4.0, cz + nz * 4.0, 25.0, cy);
  CHECK(ev2.size() == 1u && !ev2[0].is_new_pb);
  CHECK(std::fabs(st->best_trap_mph(trap.id) - pb1) < 1e-6);

  // Faster crossing at 55 m/s (~198 km/h) sets new PB.
  auto ev3 = st->step(0.1, 24.0, cx - nx * 4.0, cz - nz * 4.0, cx + nx * 4.0, cz + nz * 4.0, 55.0, cy);
  CHECK(ev3.size() == 1u && ev3[0].is_new_pb);
  const double pb2 = st->best_trap_mph(trap.id);
  CHECK(pb2 > pb1 + 30.0);

  // Cancel active zone helper (Rewind safety).
  st->cancel_active();
  CHECK(!st->zone_active());

  CHECK(sess.save(&err));
  fh2::Fh2OpenWorldSession reloaded;
  CHECK(reloaded.init(vfs, state_dir, &err));
  CHECK(reloaded.collectibles().speed_tracker() != nullptr);
  CHECK(std::fabs(reloaded.collectibles().speed_tracker()->best_trap_mph(trap.id) - pb2) < 1e-3);
}

void test_fast_travel_cost_deduction_and_hub_spawn_reload() {
  namespace fh2 = shift::games::fh2;
  const auto state_dir = make_temp_state_dir("fast_travel");
  shift::vfs::VirtualFileSystem vfs;

  fh2::Fh2OpenWorldSession sess;
  std::string err;
  CHECK(sess.init(vfs, state_dir, &err));

  // Smash 17 FT boards -> 6,600 CR fast travel fee.
  int smashed_ft = 0;
  for (const auto& b : sess.collectibles().boards()) {
    if (b.kind == fh2::Fh2BonusBoardKind::kFastTravel && smashed_ft < 17) {
      CHECK(sess.collectibles().smash_board(b.id));
      ++smashed_ft;
    }
  }
  CHECK(sess.fast_travel_cost_cr() == 6600);
  CHECK(sess.can_fast_travel(/*is_hub=*/true));
  CHECK(!sess.can_fast_travel(/*is_hub=*/false));

  // Insufficient funds rejected cleanly.
  sess.progression().set_credits(5000);
  CHECK(!sess.fast_travel_to({2500.0, 90.0, -3200.0}, /*is_hub=*/true, &err));
  CHECK(sess.progression().credits() == 5000);

  // Valid hub Fast Travel deducts exact 6,600 CR and updates position + hub.
  sess.progression().set_credits(518551);
  CHECK(sess.fast_travel_to({2500.0, 90.0, -3200.0}, /*is_hub=*/true, &err));
  CHECK(sess.progression().credits() == 518551 - 6600);
  sess.set_active_hub("montellino");
  CHECK(sess.save(&err));

  fh2::Fh2OpenWorldSession reloaded;
  CHECK(reloaded.init(vfs, state_dir, &err));
  CHECK(reloaded.progression().credits() == 518551 - 6600);
  const auto exported = reloaded.export_save_state();
  CHECK(exported.active_hub == "montellino");
  CHECK(std::fabs(exported.position[0] - 2500.0) < 1e-3);
  CHECK(std::fabs(exported.position[2] - (-3200.0)) < 1e-3);
}

void test_perk_unlock_garage_upgrades_paint_tune_reload() {
  namespace fh2 = shift::games::fh2;
  const auto state_dir = make_temp_state_dir("perks_garage");
  shift::vfs::VirtualFileSystem vfs;

  fh2::Fh2OpenWorldSession sess;
  std::string err;
  CHECK(sess.init(vfs, state_dir, &err));

  // Match Oracle freeroam seed: 7 SP, 4 unlocked perks: (2,2)=12, (3,2)=17, (2,3)=13, (1,3)=8.
  const uint32_t seed_mask = (1u << 12) | (1u << 17) | (1u << 13) | (1u << 8);
  sess.progression().perks().set_unlocked_mask(seed_mask);
  sess.progression().set_skill_points(7);
  CHECK(sess.progression().perks().unlocked_count() == 4);

  // Non-adjacent corner perk (0,0)=0 cannot be unlocked yet.
  CHECK(!sess.progression().unlock_perk(0));

  // Adjacent perk (1,2)=7 unlocks cleanly -> SP decremented by perk cost, 5/25 unlocked.
  const auto* p7 = sess.progression().perks().find_perk(7);
  CHECK(p7 != nullptr);
  const int expected_sp = 7 - (p7 ? p7->skill_point_cost : 1);
  CHECK(sess.progression().unlock_perk(7));
  CHECK(sess.progression().skill_points() == expected_sp);
  CHECK(sess.progression().perks().unlocked_count() == 5);
  CHECK(sess.progression().perks().is_unlocked(7));

  // Verify perk discount helpers apply correctly.
  CHECK(fh2::fh2_discounted_autoshow_price(30000, sess.progression().perks()) <= 30000);
  CHECK(fh2::fh2_discounted_upgrade_price(10000, sess.progression().perks()) <= 10000);

  // Purchase a car into garage, persist fitted upgrades + tune + paint + ToD.
  const std::map<std::string, int64_t> init_slots{{"ShellUpg_0", 2}, {"ShellUpg_3", 3}, {"ShellEngSwap", 1}};
  int64_t bought_gid = 0;
  CHECK(garage::award_prize_car(sess.garage(), 289, 0.72, 3, 0, init_slots, &bought_gid, true));
  sess.set_active_car_media("CHE_CamaroSS_69");
  sess.set_active_paint_rgb({0.12f, 0.48f, 0.92f});
  sess.set_tod_hour(16.5f);
  drive::MotorsportTuning tune{};
  tune.tyre_psi_front = 31.5;
  tune.final_drive = 3.85;
  sess.car_tunes()[bought_gid] = tune;
  CHECK(sess.save(&err));

  // Reload in a fresh session and confirm full continuity.
  fh2::Fh2OpenWorldSession reloaded;
  CHECK(reloaded.init(vfs, state_dir, &err));
  CHECK(reloaded.progression().skill_points() == expected_sp);
  CHECK(reloaded.progression().perks().unlocked_count() == 5);
  CHECK(reloaded.progression().perks().is_unlocked(7));
  CHECK(reloaded.active_car_media() == "CHE_CamaroSS_69");
  CHECK(std::fabs(reloaded.active_paint_rgb()[0] - 0.12f) < 1e-4f);
  CHECK(std::fabs(reloaded.active_paint_rgb()[1] - 0.48f) < 1e-4f);
  CHECK(std::fabs(reloaded.active_paint_rgb()[2] - 0.92f) < 1e-4f);
  CHECK(std::fabs(reloaded.saved_tod_hour() - 16.5f) < 1e-3f);
  const garage::Car* saved_car = reloaded.garage().find(bought_gid);
  CHECK(saved_car != nullptr);
  if (saved_car) {
    CHECK(saved_car->car_id == 289);
    CHECK(saved_car->slots.count("ShellUpg_0") == 1u && saved_car->slots.at("ShellUpg_0") == 2);
    CHECK(saved_car->slots.count("ShellUpg_3") == 1u && saved_car->slots.at("ShellUpg_3") == 3);
    CHECK(saved_car->slots.count("ShellEngSwap") == 1u && saved_car->slots.at("ShellEngSwap") == 1);
  }
  CHECK(reloaded.car_tunes().count(bought_gid) == 1u);
  if (reloaded.car_tunes().count(bought_gid) == 1u) {
    CHECK(std::fabs(reloaded.car_tunes().at(bought_gid).final_drive - 3.85) < 1e-3);
  }
}

void test_freeroam_audio_stingers() {
  namespace fh2 = shift::games::fh2;
  fh2::Fh2FreeroamStingerRtState st{};
  std::vector<float> buf(4800u * 2u, 0.0f);

  // Idle state adds zero samples (preserves bit-identical Slice 0-3 audio).
  fh2::mix_fh2_freeroam_stinger(buf.data(), 4800u, 48000, 0u, 0u, 1.0f, st);
  double idle_energy = 0.0;
  for (float s : buf) idle_energy += double(s) * double(s);
  CHECK(idle_energy == 0.0);

  // All 5 freeroam stinger kinds synthesize finite, bounded, non-silent stereo audio.
  for (uint8_t kind = 1u; kind <= 5u; ++kind) {
    std::fill(buf.begin(), buf.end(), 0.0f);
    fh2::mix_fh2_freeroam_stinger(buf.data(), 4800u, 48000, uint32_t(kind), kind, 1.0f, st);
    double energy = 0.0;
    bool all_ok = true;
    for (float s : buf) {
      if (!std::isfinite(s) || std::fabs(s) > 1.0f) all_ok = false;
      energy += double(s) * double(s);
    }
    CHECK(all_ok);
    CHECK(energy > 1e-4);
  }

  // Menu audio filter: mode 0 is bit-identical no-op, mode 1 adds warm menu sub-bass, mode 2 ducks heavily.
  fh2::Fh2MenuAudioRtState mst{};
  std::vector<float> ref(2400u * 2u, 0.25f);
  std::vector<float> m0 = ref;
  fh2::apply_fh2_menu_audio_filter(m0.data(), 2400u, 48000, 0, mst);
  CHECK(m0 == ref);
  std::vector<float> m1(4800u * 2u, 0.0f);
  fh2::apply_fh2_menu_audio_filter(m1.data(), 4800u, 48000, 1, mst);
  double m1_energy = 0.0;
  for (float s : m1) m1_energy += double(s) * double(s);
  CHECK(m1_energy > 1e-3);
  std::vector<float> m2 = ref;
  fh2::apply_fh2_menu_audio_filter(m2.data(), 2400u, 48000, 2, mst);
  CHECK(std::fabs(m2.back()) < 0.05f);
}

}  // namespace

int main() {
  test_shared_board_smash_obb_and_impulse();
  test_bonus_board_smash_discount_and_reload_continuity();
  test_speed_trap_pb_rewind_cancel_and_reload();
  test_fast_travel_cost_deduction_and_hub_spawn_reload();
  test_perk_unlock_garage_upgrades_paint_tune_reload();
  test_freeroam_audio_stingers();
  if (g_fails != 0) {
    std::fprintf(stderr, "fh2_slice4_freeroam_tests: %d failure(s)\n", g_fails);
    return 1;
  }
  std::printf("fh2_slice4_freeroam_tests: all 6 suites passed\n");
  return 0;
}
