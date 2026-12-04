#include "games/fh2/fh2_session.h"

#include <algorithm>
#include <cmath>

namespace shift::games::fh2 {
namespace {

constexpr double kMpsToMph = 2.2369362920544;

}  // namespace

bool Fh2OpenWorldSession::init(const shift::vfs::VirtualFileSystem& vfs, const std::filesystem::path& state_root,
                               std::string* error) {
  initialized_ = false;
  vfs_ = &vfs;
  state_root_ = state_root;
  session_time_s_ = 0.0;
  skill_song_active_ = false;
  active_skill_chain_pts_ = 0;
  active_skill_chain_mult_ = 1.0;
  skill_chain_idle_s_ = 0.0;
  has_last_pos_ = false;

  if (!catalog_.load_from_vfs(vfs, error)) {
    return false;
  }

  // Navigation is optional if a purely synthetic VFS has no anthem.nav; load cleanly when present.
  std::string nav_err;
  (void)navigation_.load_from_vfs(vfs, 2014, &nav_err);

  road_trip_.init(catalog_.hubs, 6);
  bucket_list_.init(catalog_.bucket_lists);
  car_challenges_.init(catalog_.car_challenges, catalog_.named_locations);
  progression_.init(catalog_, 0x464832575350494EULL);
  collectibles_.init(catalog_, navigation_.ready() ? &navigation_.nav() : nullptr);
  car_meets_.init(catalog_.hubs, &vfs);

  garage_ = garage::Garage{};
  car_tunes_.clear();
  active_car_media_ = "LAM_Huracan_14";
  if (!catalog_.hubs.empty()) {
    last_pos_ = catalog_.hubs.front().position;
  }

  // Restore existing isolated FH2 save if present.
  if (!state_root_.empty()) {
    Fh2SaveState loaded;
    std::string load_err;
    if (load_fh2_state(state_root_, loaded, &load_err)) {
      apply_save_state(loaded);
    } else if (!load_err.empty()) {
      if (error) *error = load_err;
      return false;
    }
  }

  // Ensure starter car in garage if brand-new profile.
  if (garage_.cars.empty()) {
    const std::map<std::string, int64_t> stock;
    int64_t gid = 0;
    (void)garage::award_prize_car(garage_, 2001, 0.86, 5, 0, stock, &gid, true);
  }

  initialized_ = true;
  return true;
}

void Fh2OpenWorldSession::apply_save_state(const Fh2SaveState& s) {
  active_car_media_ = s.active_car_media;
  last_pos_ = s.position;
  last_heading_ = s.heading_rad;
  has_last_pos_ = true;

  progression_.restore_state(s.credits, s.driver_xp, s.driver_level, s.wristband_tier, s.skill_points,
                             s.skill_point_progress, s.perks_mask, s.pending_wheelspins, s.wheelspin_rng_state,
                             s.wheelspins_spun, s.sponsor_progress, s.sponsor_claimed);
  road_trip_.restore_state(s.road_trip, s.hubs, s.completed_championships, s.won_championships);
  bucket_list_.set_completed_ids(s.completed_bucket_lists);
  car_challenges_.set_completed_map(s.completed_car_challenges);

  if (!s.bonus_boards_smashed.empty()) {
    collectibles_.set_board_smashed_flags(s.bonus_boards_smashed);
  }
  collectibles_.set_barn_states(s.barns, s.total_distance_m);
  if (collectibles_.speed_tracker()) {
    collectibles_.speed_tracker()->load_records(s.speed_traps, s.speed_zones);
  }
  if (s.road_discovery_nodes > 0 && !s.road_discovery_words.empty()) {
    collectibles_.road_discovery().load_words(s.road_discovery_nodes, s.road_discovery_words);
  }
  garage_ = s.garage;
  car_tunes_ = s.car_tunes;
}

void Fh2OpenWorldSession::step(double dt, const drive::Vehicle& vehicle, bool skill_song_active) {
  Fh2VehicleInput in{};
  const drive::Vec3 pos = vehicle.position();
  const drive::Vec3 vel = vehicle.velocity();
  const drive::Vec3 fwd = drive::rotate(vehicle.orientation(), {0.0, 0.0, 1.0});
  in.position = {pos.x, pos.y, pos.z};
  in.velocity = {vel.x, vel.y, vel.z};
  in.heading_rad = std::atan2(fwd.x, fwd.z);
  in.speed_mps = std::fabs(vehicle.speed());
  in.gear = vehicle.gear();
  int wheels_touching = 0;
  double max_slip = 0.0;
  for (const auto& w : vehicle.wheels()) {
    if (w.contact) ++wheels_touching;
    max_slip = std::max(max_slip, std::fabs(w.slip_angle));
  }
  in.in_air = (wheels_touching == 0);
  in.is_drifting = (in.speed_mps > 8.0 && max_slip > 1.2);
  in.collided = (vehicle.body_contact_force() > 25000.0);
  step(dt, in, skill_song_active);
}

void Fh2OpenWorldSession::step(double dt, const Fh2VehicleInput& in, bool skill_song_active) {
  if (!initialized_ || dt < 0.0) return;

  const double prev_x = has_last_pos_ ? last_pos_[0] : in.position[0];
  const double prev_z = has_last_pos_ ? last_pos_[2] : in.position[2];
  const double dist_delta = has_last_pos_ ? std::hypot(in.position[0] - prev_x, in.position[2] - prev_z) : 0.0;

  session_time_s_ += dt;
  skill_song_active_ = skill_song_active;
  last_pos_ = in.position;
  last_heading_ = in.heading_rad;
  has_last_pos_ = true;

  // 1. Navigation, right-hand European traffic, GPS & Drivatars / Head-to-Head.
  if (navigation_.ready()) {
    const traffic::P3 p{in.position[0], in.position[1], in.position[2]};
    const traffic::P3 v{in.velocity[0], in.velocity[1], in.velocity[2]};
    const auto nav_res =
        navigation_.step(dt, session_time_s_, p, v, in.heading_rad, in.speed_mps, in.player_pi);
    last_traffic_count_ = nav_res.active_traffic_cars;
    last_drivatar_count_ = nav_res.active_drivatars;
    if (nav_res.h2h_finished) {
      if (nav_res.h2h_result.won) {
        progression_.add_credits(nav_res.h2h_result.payout_credits, true);
        (void)progression_.add_xp(nav_res.h2h_result.driver_xp, true);
        (void)progression_.record_sponsor_action("h2h", 1);
      }
    }
  }

  // 2. Road Trip convoy arrival check.
  if (road_trip_.state().active) {
    const traffic::P3 p{in.position[0], in.position[1], in.position[2]};
    if (road_trip_.update_convoy(p, navigation_.ready() ? &navigation_ : nullptr)) {
      (void)progression_.add_xp(1500, true);
    }
  }

  // 3. Collectibles (Bonus Boards, Barn Finds, Speed Traps/Zones, Road Discovery).
  const auto col_res = collectibles_.step(dt, session_time_s_, prev_x, prev_z, in.position, in.speed_mps, dist_delta,
                                          in.off_road);
  if (col_res.xp_awarded > 0) {
    (void)progression_.add_xp(col_res.xp_awarded, true);
  }
  if (!col_res.boards_smashed.empty()) {
    (void)progression_.record_sponsor_action("boards", static_cast<int>(col_res.boards_smashed.size()));
  }

  // 4. Skill chain accumulation & Skill Song 2x banking.
  if (in.collided) {
    active_skill_chain_pts_ = 0;
    active_skill_chain_mult_ = 1.0;
    skill_chain_idle_s_ = 0.0;
  } else if (in.skill_score_delta > 0.0) {
    active_skill_chain_pts_ += static_cast<int64_t>(std::llround(in.skill_score_delta));
    active_skill_chain_mult_ = std::min(5.0 + progression_.perks().skill_chain_multiplier_bonus(),
                                        active_skill_chain_mult_ + 0.25);
    skill_chain_idle_s_ = 0.0;
  } else if (active_skill_chain_pts_ > 0) {
    skill_chain_idle_s_ += dt;
    if (skill_chain_idle_s_ >= 4.0) {
      (void)progression_.bank_skill_chain(active_skill_chain_pts_, active_skill_chain_mult_, skill_song_active_);
      (void)progression_.record_sponsor_action("skills", 1);
      active_skill_chain_pts_ = 0;
      active_skill_chain_mult_ = 1.0;
      skill_chain_idle_s_ = 0.0;
    }
  }

  // 5. Bucket List step.
  if (bucket_list_.is_active()) {
    Fh2BucketListSample sample{};
    sample.dt = dt;
    sample.position = in.position;
    sample.speed_mph = in.speed_mps * kMpsToMph;
    sample.skill_score_delta = in.skill_score_delta;
    sample.drift_score_delta = in.drift_score_delta;
    sample.near_miss_delta = in.near_miss_delta;
    Fh2BucketListOutcome out{};
    const auto status = bucket_list_.step(sample, &out);
    if (status == Fh2BucketListStatus::kPassed) {
      progression_.add_credits(out.credits_awarded, true);
      (void)progression_.add_xp(out.xp_awarded, true);
      if (out.newly_completed) {
        (void)progression_.record_sponsor_action("bucket_lists", 1);
      }
    }
  }

  // 6. Car Challenges step.
  if (car_challenges_.active_challenge_count() > 0) {
    freeroam::club::Signal sig{};
    sig.time = session_time_s_;
    sig.speed_mph = in.speed_mps * kMpsToMph;
    sig.gear = in.gear;
    sig.in_air = in.in_air;
    sig.is_drifting = in.is_drifting;
    sig.collided = in.collided;
    sig.x = in.position[0];
    sig.z = in.position[2];
    sig.skill_points = static_cast<double>(active_skill_chain_pts_) * active_skill_chain_mult_;
    for (const auto& ev : col_res.speed_events) {
      if (ev.kind == freeroam::SpeedActivityEvent::kTrapTriggered ||
          ev.kind == freeroam::SpeedActivityEvent::kZoneCompleted) {
        freeroam::club::SpeedCameraHit hit{};
        hit.is_zone = (ev.kind == freeroam::SpeedActivityEvent::kZoneCompleted);
        hit.name = ev.id;
        hit.speed_mph = ev.speed_mph;
        sig.speed_cameras.push_back(std::move(hit));
      }
    }
    const auto passed = car_challenges_.step(sig);
    if (!passed.empty()) {
      (void)progression_.add_xp(static_cast<int>(passed.size()) * 1500, true);
    }
  }
}

bool Fh2OpenWorldSession::save(std::string* error) {
  if (state_root_.empty()) {
    if (error) *error = "state_root is empty";
    return false;
  }
  return save_fh2_state(state_root_, export_save_state(), error);
}

Fh2SaveState Fh2OpenWorldSession::export_save_state() const {
  Fh2SaveState s{};
  s.active_car_media = active_car_media_;
  s.position = last_pos_;
  s.heading_rad = last_heading_;
  s.total_distance_m = collectibles_.total_distance_m();

  s.credits = progression_.credits();
  s.driver_xp = progression_.driver_xp();
  s.driver_level = progression_.driver_level();
  s.wristband_tier = progression_.wristband_tier();
  s.skill_points = progression_.skill_points();
  s.skill_point_progress = progression_.skill_point_progress();
  s.perks_mask = progression_.perks().unlocked_mask();
  s.pending_wheelspins = progression_.pending_wheelspins();
  s.wheelspin_rng_state = progression_.wheelspin_rng_state();
  s.wheelspins_spun = progression_.wheelspins_spun();

  s.road_trip = road_trip_.state();
  s.hubs = road_trip_.hub_progress();
  s.completed_championships = road_trip_.completed_championship_ids();
  s.won_championships = road_trip_.won_championship_ids();

  s.completed_bucket_lists = bucket_list_.completed_ids();
  s.completed_car_challenges = car_challenges_.completed_map();
  s.sponsor_progress = progression_.sponsor_progress();
  s.sponsor_claimed = progression_.sponsor_claimed();

  s.bonus_boards_smashed = collectibles_.board_smashed_flags();
  s.barns = collectibles_.barn_states();
  if (collectibles_.speed_tracker()) {
    s.speed_traps = collectibles_.speed_tracker()->save_traps();
    s.speed_zones = collectibles_.speed_tracker()->save_zones();
  }
  s.road_discovery_nodes = collectibles_.road_discovery().node_count();
  s.road_discovery_words = collectibles_.road_discovery().words();
  s.garage = garage_;
  s.car_tunes = car_tunes_;
  return s;
}

Fh2HudSummary Fh2OpenWorldSession::hud_summary() const {
  Fh2HudSummary hud{};
  hud.credits = progression_.credits();
  hud.driver_xp = progression_.driver_xp();
  hud.driver_level = progression_.driver_level();
  hud.wristband_tier = progression_.wristband_tier();
  hud.wristband_name = progression_.wristband_name();
  hud.skill_points = progression_.skill_points();
  hud.pending_wheelspins = progression_.pending_wheelspins();
  hud.perks_unlocked = progression_.perks().unlocked_count();
  hud.skill_song_active = skill_song_active_;

  if (const auto* hub = road_trip_.active_hub()) hud.active_hub_name = hub->display_name;
  hud.road_trip_active = road_trip_.state().active;
  hud.road_trip_distance_m = road_trip_.state().distance_remaining_m;
  hud.hubs_visited = road_trip_.visited_hub_count();
  hud.total_hubs = static_cast<int>(road_trip_.hubs().size());
  hud.championships_completed = road_trip_.total_championships_completed();
  hud.finale_unlocked = road_trip_.state().finale_unlocked;
  hud.finale_won = road_trip_.state().finale_won;

  hud.championship_active = championship_.is_active();
  if (championship_.is_active()) {
    hud.active_championship_name = championship_.definition().name;
    hud.active_stage_index = static_cast<int>(championship_.current_stage_index());
    hud.total_stages = static_cast<int>(championship_.total_stages());
  }

  hud.bucket_list_active = bucket_list_.is_active();
  if (const auto* bl = bucket_list_.active_def()) {
    hud.active_bucket_list_name = bl->name;
    hud.bucket_list_time_remaining_s = bucket_list_.time_remaining_s();
  }
  hud.bucket_lists_completed = static_cast<int>(bucket_list_.completed_count());
  hud.bucket_lists_total = static_cast<int>(bucket_list_.total_count());

  hud.bonus_boards_smashed = collectibles_.boards_smashed();
  hud.bonus_boards_total = collectibles_.total_boards();
  hud.fast_travel_cost_cr = collectibles_.fast_travel_cost();
  hud.fast_travel_anywhere = progression_.perks().fast_travel_anywhere();
  hud.barns_found = collectibles_.barns_found_count();
  hud.barns_collected = collectibles_.barns_collected_count();
  hud.barns_total = collectibles_.total_barns();
  hud.roads_discovered = collectibles_.road_discovery().discovered_count();
  hud.roads_total = collectibles_.road_discovery().total_roads();
  if (collectibles_.speed_tracker()) {
    hud.speed_traps_completed = collectibles_.speed_tracker()->traps_completed();
    hud.speed_zones_completed = collectibles_.speed_tracker()->zones_completed();
  }

  if (navigation_.ready()) {
    hud.gps_active = navigation_.gps_navigator().active();
    hud.gps_distance_m = navigation_.gps_navigator().guidance().dist_to_dest_m;
    hud.gps_destination = navigation_.gps_navigator().guidance().dest_label;
    hud.h2h_active = navigation_.drivatars() && navigation_.drivatars()->h2h_active();
    hud.active_traffic_count = last_traffic_count_;
    hud.active_drivatar_count = last_drivatar_count_;
  }

  hud.in_car_meet = car_meets_.in_car_meet();
  hud.car_meet_hub = car_meets_.active_hub_key();
  return hud;
}

bool Fh2OpenWorldSession::start_road_trip(int hub_idx) {
  const traffic::P3 p{last_pos_[0], last_pos_[1], last_pos_[2]};
  return road_trip_.start_road_trip(hub_idx, p, navigation_.ready() ? &navigation_ : nullptr);
}

bool Fh2OpenWorldSession::start_bucket_list(int id) { return bucket_list_.start(id); }

bool Fh2OpenWorldSession::start_championship(int64_t id, const Fh2CarEligibilityInput& player_car,
                                             std::string* error) {
  const Fh2ChampionshipDef* def = catalog_.find_championship(id);
  if (!def) {
    if (error) *error = "Championship id not found: " + std::to_string(id);
    return false;
  }
  if (def->is_finale && !road_trip_.state().finale_unlocked) {
    if (error) *error = "Horizon Finale is locked until required championships are completed";
    return false;
  }
  const Fh2CarBucketDef* bucket = catalog_.find_bucket(def->car_bucket_id);
  return championship_.start(*def, bucket, player_car, vfs_, error);
}

Fh2StagePayout Fh2OpenWorldSession::complete_championship_stage(int player_place, const std::vector<int>& ai_places) {
  const auto payout = championship_.complete_current_stage(player_place, ai_places,
                                                           progression_.perks().credits_multiplier(),
                                                           progression_.perks().xp_multiplier(), vfs_);
  if (payout.credits > 0) progression_.add_credits(payout.credits, false);
  if (payout.xp > 0) (void)progression_.add_xp(payout.xp, false);
  return payout;
}

Fh2ChampionshipOutcome Fh2OpenWorldSession::finalize_championship() {
  const auto out =
      championship_.finalize(progression_.perks().credits_multiplier(), progression_.perks().xp_multiplier());
  if (out.finished) {
    if (out.bonus_credits > 0) progression_.add_credits(out.bonus_credits, false);
    if (out.bonus_xp > 0) (void)progression_.add_xp(out.bonus_xp, false);
    road_trip_.record_championship_result(out);
    (void)progression_.refresh_wristband(road_trip_.total_championships_completed());
    (void)progression_.record_sponsor_action("championships", 1);
  }
  return out;
}

bool Fh2OpenWorldSession::start_head_to_head(uint32_t car_id) {
  if (!navigation_.ready()) return false;
  const traffic::P3 p{last_pos_[0], last_pos_[1], last_pos_[2]};
  return navigation_.start_head_to_head(p, last_heading_, session_time_s_, car_id);
}

bool Fh2OpenWorldSession::enter_car_meet(std::string_view hub_key) { return car_meets_.enter_car_meet(hub_key, vfs_); }

void Fh2OpenWorldSession::leave_car_meet() { car_meets_.leave_car_meet(); }

bool Fh2OpenWorldSession::fast_travel_to(const std::array<double, 3>& dest, bool is_hub, std::string* error) {
  if (!is_hub && !progression_.perks().fast_travel_anywhere()) {
    if (error) *error = "Fast Travel Anywhere perk required for non-hub destinations";
    return false;
  }
  const int64_t cost = collectibles_.fast_travel_cost();
  if (!progression_.spend_credits(cost)) {
    if (error) *error = "Insufficient credits for Fast Travel";
    return false;
  }
  last_pos_ = dest;
  has_last_pos_ = true;
  return true;
}

}  // namespace shift::games::fh2
