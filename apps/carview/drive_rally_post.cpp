// The Horizon Rally's post sequence after a championship's last stage
// (game_rally_race_flow: postrace_results, CareerRewardsFlow and the
// RallyChampionSequence): stepping on A, the step clock and the champion's
// cutscene (Rally_Champion_Cutscene under H_HORIZON_CHAMPION).
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "drive_session.h"
#include "fh1data/db_parity_tables.h"
#include "race/rally_dialogue.h"
#include "world/collision.h"

namespace carview {

void prime_world_and_place_vehicle_as_authored(DriveSession& s, std::array<double, 3> target_pos,
                                               double target_heading);

namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr const char* kChampionCutscene = "Rally_Champion_Cutscene";
constexpr StringRef kRivalsEndGameMsg{"rally", "IDS_RivalsEndGame_Msg", 0,
                                      "YOU ARE THE HORIZON RALLY CHAMPION! CHALLENGE RIVALS ON EVERY STAGE."};

// The ui4audio player for a cutscene's CCutsceneAudioTrigger (its FEV path,
// else the play name; campaign_director.cpp's rule).
void play_cutscene_audio(AudioHost& audio, const std::string& group, const std::string& event) {
  if (!group.empty() && audio.play_ui_event(group + "/" + event)) return;
  (void)audio.play_ui(event);
}

std::string rally_champion_vo(const race::CareerCatalog& catalog, const std::map<int64_t, int>& event_places) {
  // CPlayRallyChampionDialogue: ChampionAgain once the Festival's headline
  // race (CareerEventStyle 6) is won, else HorizonRallyChampion.
  for (const auto& ev : catalog.events) {
    if (ev.style != 6) continue;
    const auto it = event_places.find(ev.event_id);
    if (it != event_places.end() && it->second == 1) return "ChampionAgain";
  }
  return "HorizonRallyChampion";
}

}  // namespace

void DriveSession::rally_post_enter_step() {
  auto& rs = app.rally_results_state;
  rs.step_t = 0.0;
  rs.show_table = false;
  if (rs.player_name.empty()) {
    std::string gt = app.save_session.gamertag();
    if (gt.empty()) {
      for (const char* v : {"SHIFT_PLAYER_NAME", "USERNAME", "USER"}) {
        if (const char* env = std::getenv(v); env && *env) {
          gt = env;
          break;
        }
      }
    }
    rs.player_name = gt.empty() ? "HORIZON DRIVER" : gt;
  }
  const auto steps = rally_post_steps(rs);
  if (rs.step < 0 || rs.step >= int(steps.size())) return;
  std::fprintf(stderr, "carview: rally post step %d of %zu (kind %d, place %d)\n", rs.step + 1, steps.size(),
               int(steps[size_t(rs.step)]), rs.final_place);
  if (steps[size_t(rs.step)] != RallyPostStep::kChampion) return;
  // RallyChampionSequence: black_out, CLoadCutscene Rally_Champion_Cutscene
  // (the last stage's track set), CPlayRallyChampionDialogue, the cutscene
  // under the champion's screen (with safe ColoradoDirt ground-snap & orbit hero cam fallback).
  app.audio_host.trigger_vo(rally_champion_vo(app.career_catalog, app.career.event_places), false);
  rs.champion_cutscene = false;
  rally_champion_cut = false;
  race_cut_name.clear();
  if (app.headless || !app.race) return;

  // Bind ColoradoDirt route scene nodes & ground-snap queries before starting Rally_Champion_Cutscene.
  DriveWorldHost* host_ptr = &host;
  auto rally_ground_snap = [host_ptr](double x, double y_hint, double z, double& out_y) -> bool {
    if (!host_ptr || !host_ptr->ground) return false;
    double gy = y_hint;
    if (world::road_ground_height(*host_ptr->ground, x, z, y_hint, gy)) {
      out_y = gy;
      return true;
    }
    if (world::ground_height(*host_ptr->ground, x, z, y_hint + 20.0, gy)) {
      out_y = gy;
      return true;
    }
    return false;
  };
  auto rally_eye_ground = [host_ptr](double x, double eye_y, double z, double& out_y) -> bool {
    if (!host_ptr || !host_ptr->ground) return false;
    for (const auto [above, depth] : std::array<std::pair<double, double>, 2>{{{2.5, 6.0}, {10.0, 16.0}}}) {
      drive::Hit h{};
      if (host_ptr->ground->raycast({x, eye_y + above, z}, {0.0, -1.0, 0.0}, depth, h) && h.normal.y >= 0.45) {
        out_y = (eye_y + above) - h.distance;
        return true;
      }
    }
    return false;
  };
  {
    std::vector<std::pair<std::string, cutscene::Frame>> nodes;
    for (const auto& t : app.race->route().transforms) {
      double ny = t.y;
      (void)rally_ground_snap(t.x, t.y, t.z, ny);
      nodes.push_back({t.name, {{t.x, ny, t.z}, std::atan2(t.fx, t.fz) * 180.0 / kPi}});
    }
    race_cuts.set_scene_nodes(std::move(nodes));
    race_cuts.set_ground_query(rally_ground_snap);
    race_cuts.set_eye_clearance_query([host_ptr](double x, double eye_y, double z, double& out_y) {
      return host_ptr ? cutscene_eye_ground(host_ptr->ground, x, eye_y, z, out_y) : false;
    });
    race_cuts.set_car_body_offset_y(host.showroom.car().lift);
    race_cuts.set_car_body_bounds(
        car_body_bounds(vehicle, host.showroom.bounds_min(), host.showroom.bounds_max(), info.lift));
    race_cuts.set_right_hand_drive(info.part_positions[9][0] > 0.05f);
    race_cuts.set_car_parts(car_parts(vehicle, host.showroom.bounds_min(), host.showroom.bounds_max(),
                                      &info.part_positions[9], info.lift));
  }

  // Ground-snap the player car cleanly in ColoradoDirt so both the authored cutscene
  // and the orbit hero-camera fallback frame the car on solid terrain.
  {
    double at[4]{};
    if (app.race->post_race_spawn(at)) {
      double gy = at[1];
      (void)rally_ground_snap(at[0], at[1], at[2], gy);
      vehicle.place({at[0], gy + 0.05, at[2]}, at[3]);
      vehicle.set_velocity({0.0, 0.0, 0.0}, {0.0, 0.0, 0.0});
      drawn_before = vehicle.pose();
    } else {
      const drive::Vec3 vp = vehicle.position();
      const drive::Vec3 vf = drive::rotate(vehicle.orientation(), {0.0, 0.0, 1.0});
      double gy = vp.y;
      if (rally_ground_snap(vp.x, vp.y, vp.z, gy)) {
        vehicle.place({vp.x, gy + 0.05, vp.z}, std::atan2(vf.x, vf.z));
        vehicle.set_velocity({0.0, 0.0, 0.0}, {0.0, 0.0, 0.0});
        drawn_before = vehicle.pose();
      }
    }
  }

  bool loaded_authored = false;
  if (!app.rally_catalog.package_dir.empty() && !rs.stage_dev_name.empty()) {
    const auto xml = app.rally_catalog.package_dir / "Media" / "DLCZips" / "1600_pri_65" / "Media" / "gamemodes" /
                     "ColoradoDirt" / "Cutscenes" / "Tracks" / ("cutscenes_" + rs.stage_dev_name + ".xml");
    if (race_cuts.library().find(kChampionCutscene) || race_cuts.add_file(xml)) {
      if (race_cuts.play(kChampionCutscene, false)) {
        race_cut_name = kChampionCutscene;
        loaded_authored = true;
        std::fprintf(stderr, "carview: rally champion: %s (%s)\n", kChampionCutscene, rs.stage_dev_name.c_str());
      }
    } else {
      std::fprintf(stderr, "carview: rally champion: no %s (using orbit hero camera)\n", xml.string().c_str());
    }
  }
  if (!loaded_authored && race_cuts.active()) race_cuts.stop();
  rally_champion_cut = true;
  rs.champion_cutscene = true;
}

void DriveSession::rally_post_next() {
  auto& rs = app.rally_results_state;
  const auto steps = rally_post_steps(rs);
  if (rs.step + 1 < int(steps.size())) {
    ++rs.step;
    rally_post_enter_step();
    return;
  }
  rally_post_finish();
}

void DriveSession::rally_post_finish() {
  auto& rs = app.rally_results_state;
  const auto steps = rally_post_steps(rs);
  const bool champion_shown =
      std::find(steps.begin(), steps.end(), RallyPostStep::kChampion) != steps.end();
  if (rally_champion_cut) {
    race_cuts.stop();
    rally_champion_cut = false;
    race_cut_name.clear();
  }
  // CSetHasSeenRallyEndSequence: the champion's sequence plays once.
  const bool first_champion = (champion_shown || rs.champion_unlocked) && !app.saved.rally_end_seen;
  if (champion_shown && !app.saved.rally_end_seen) app.saved.rally_end_seen = true;

  // Record championship & per-stage personal best times before retiring the session.
  if (app.rally_session.active()) {
    const auto& stages = app.rally_session.stages();
    for (const auto& row : app.rally_session.overall_standings()) {
      if (!row.is_player) continue;
      for (size_t s = 0; s < stages.size() && s < row.stage_times.size(); ++s) {
        const double st = row.stage_times[s];
        const int64_t tid = stages[s].track_id;
        if (tid > 0 && st > 0.0 && std::isfinite(st)) {
          auto it = app.saved.rally_stage_best_times.find(tid);
          if (it == app.saved.rally_stage_best_times.end() || st < it->second) {
            app.saved.rally_stage_best_times[tid] = st;
          }
        }
      }
      break;
    }
    if (!app.rally_session.is_heats() && app.rally_session.event_id() > 0 && rs.total_time > 0.0 &&
        std::isfinite(rs.total_time)) {
      const int64_t eid = app.rally_session.event_id();
      auto it = app.saved.rally_best_times.find(eid);
      if (it == app.saved.rally_best_times.end() || rs.total_time < it->second) {
        app.saved.rally_best_times[eid] = rs.total_time;
      }
    }
  }

  app.rally_results_open = false;
  // The intro race's end (game_rally_intro_flow): to the first Autoshow,
  // then the hub's first visit.
  const bool intro_heats = app.rally_session.is_heats() && app.saved.rally_flow == 1;
  app.rally_session.retire();
  app.active_loaner_car_id = 0;
  if (intro_heats) {
    app.audio_host.trigger_vo("PostraceHeatsQualification", false);
    app.rally_post_heats_vo_pending = true;
    app.rally_post_heats_vo_seen = false;
    app.rally_post_heats_vo_t = 0.0;
    app.saved.rally_flow = 2;
    app.rally_first_autoshow_pending = true;
    app.rally_hub_open = false;
  } else {
    // The flow loads into the Rally's free roam: the hub.
    app.rally_hub_open = true;
    if (first_champion) {
      app.rally_notice = text_of(kRivalsEndGameMsg);
    }
  }
  // The championship's results, Rally XP and flags reach the profile before
  // the load (the session's exit save is skipped when leaving a race).
  save_now("rally championship");
  app.leave_race = true;
  running = false;
}

void DriveSession::rally_pep_talk_tick() {
  if (rally_pep_talk_done || !app.race || !app.race->is_stage() || !app.rally_session.active()) return;
  // The race is held while the grid menu is open: the clock moving below 0
  // is the countdown (game_rally_race_flow's countdown state).
  const double clock = app.race->session().clock();
  const bool counting = rally_pep_have_clock && clock > rally_pep_prev_clock && clock < 0.0;
  rally_pep_prev_clock = clock;
  rally_pep_have_clock = true;
  if (!counting || grid_menu_open) return;
  rally_pep_talk_done = true;
  if (app.rally_session.is_heats()) {
    app.audio_host.trigger_vo("CoDriverOpeningLine", false);
    return;
  }
  const int stage = app.rally_session.current_stage_index() + 1;
  const auto* ch = app.rally_catalog.find_championship(app.rally_session.event_id());
  const auto& parity = carview::fh1_db_parity_tables();
  const auto* rally_env = fh1::find_environment_by_id(parity, 35);
  const auto parity_stages = ch ? fh1::stages_for_series_event(parity, int32_t(ch->series_id))
                                : std::vector<const fh1::MultiStageSeriesRaceRow*>{};
  if (rally_env && !parity_stages.empty()) {
    std::fprintf(stderr, "carview: rally env %s stage %d/%zu\n", rally_env->media_name.c_str(), stage,
                 parity_stages.size());
  }
  const auto& field = app.rally_session.overall_standings();
  // The leader so far (no standings before the first stage).
  const bool leads = !field.empty() && app.rally_session.player_overall_place() == 1;
  const auto line = race::rally_pep_talk(stage, ch && ch->series_id == race::kRallyFinalSeries, leads);
  if (!line.trigger.empty()) app.audio_host.trigger_vo(line.trigger, false, line.variant);
}

void DriveSession::rally_post_tick(double dt, const std::vector<const cutscene::Event*>& events) {
  if (app.rally_post_heats_vo_pending) {
    const bool vo_playing = app.audio_host.telemetry().vo_playing;
    if (vo_playing) app.rally_post_heats_vo_seen = true;
    app.rally_post_heats_vo_t += dt;
    const bool vo_done = app.rally_post_heats_vo_seen ? !vo_playing : (app.rally_post_heats_vo_t >= 2.0);
    if (vo_done) {
      app.rally_post_heats_vo_pending = false;
      app.audio_host.trigger_vo("ToTheAutoshow", false);
    }
  }
  if (!app.rally_results_open) return;
  auto& rs = app.rally_results_state;
  rs.step_t += dt;
  const auto steps = rally_post_steps(rs);
  const RallyPostStep step = steps[size_t(std::clamp(rs.step, 0, int(steps.size()) - 1))];
  if (step != RallyPostStep::kChampion) return;
  if (rally_champion_cut && race_cuts.active()) {
    for (const auto* e : events) {
      switch (e->type) {
        case cutscene::EventType::kPlacePlayerCar:
          // PlacePlayerCar_0: the car where the cutscene authors it.
          prime_world_and_place_vehicle_as_authored(*this, e->position(), e->rotation_deg() * kPi / 180.0);
          vehicle.set_velocity({0, 0, 0}, {0, 0, 0});
          break;
        case cutscene::EventType::kAudio:
          if (!e->attr("event").empty()) play_cutscene_audio(app.audio_host, e->attr("group"), e->attr("event"));
          break;
        case cutscene::EventType::kVoiceOver:
          if (!e->attr("event").empty()) app.audio_host.trigger_vo(e->attr("event"), false);
          break;
        case cutscene::EventType::kMixSnapshot:
          if (!e->attr("snapshot").empty()) app.audio_host.activate_mix_snapshot(e->attr("snapshot"));
          break;
        case cutscene::EventType::kMusic: {
          const std::string playlist = e->attr("playlist", e->attr("Playlist"));
          const std::string ev_name = e->attr("event", e->attr("Event", e->attr("track")));
          const std::string grp = e->attr("group", e->attr("Group"));
          if (!playlist.empty()) app.audio_host.radio_set_playlist({playlist}, true);
          else if (!ev_name.empty()) play_cutscene_audio(app.audio_host, grp, ev_name);
          break;
        }
        case cutscene::EventType::kAnimation:
          app.audio_host.set_crowd_excitement(1.0f);
          break;
        case cutscene::EventType::kShowDriver:
          race_cutscene_hide_driver = e->has("Hide") ? (e->number("Hide") != 0.0) : false;
          host.showroom.set_driver_visible(!race_cutscene_hide_driver);
          break;
        case cutscene::EventType::kOther: {
          std::string id_low = e->id;
          std::transform(id_low.begin(), id_low.end(), id_low.begin(),
                         [](unsigned char ch) { return char(std::tolower(ch)); });
          if (id_low.find("hideallcars") != std::string::npos && app.race) {
            app.race->set_rivals_solo(true);
          }
          break;
        }
        default:
          break;
      }
    }
  }
  // doneOnCutsceneFinish: closes when the authored cutscene ends (or after 9.2 s
  // when running on the orbit hero-camera fallback / headless).
  const bool authored_running = rally_champion_cut && !race_cut_name.empty();
  const bool done = authored_running ? (!race_cuts.active() || rs.step_t >= 30.0) : (rs.step_t >= kRallyChampionSeconds);
  if (done) rally_post_next();
}

}  // namespace carview
