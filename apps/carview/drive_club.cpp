#include "drive_club.h"
#include "drive_session.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <limits>
#include <map>
#include <set>
#include <string>
#include <vector>

#include <sqlite3.h>

#include "cars/sources.h"

namespace carview {

ClubAutoshowReturnState& club_autoshow_return_state() {
  static ClubAutoshowReturnState s;
  return s;
}

bool& club_autoshow_return_to_club() {
  return club_autoshow_return_state().autoshow_return_to_club;
}

void set_club_autoshow_return(bool pending, int64_t car_id) {
  auto& st = club_autoshow_return_state();
  st.autoshow_return_to_club = pending;
  st.pending_car_id = pending ? car_id : 0;
}

bool club_handle_autoshow_exit(DriveSession& s) {
  auto& st = club_autoshow_return_state();
  if (!st.autoshow_return_to_club) return false;
  st.autoshow_return_to_club = false;
  st.pending_car_id = 0;
  s.club_open_menu();
  return true;
}

bool club_handle_autoshow_exit(DriveApp& app) {
  (void)app;
  auto& st = club_autoshow_return_state();
  if (!st.autoshow_return_to_club) return false;
  st.autoshow_return_to_club = false;
  st.pending_car_id = 0;
  return true;
}

namespace {

struct ClubBankedTracker {
  const DriveSession* owner = nullptr;
  double last_banked_at = -1e9;
  double last_sim_time = -1.0;
};

ClubBankedTracker g_club_banked_tracker;

struct ClubHudTracker {
  const DriveSession* owner = nullptr;
  int64_t car_id = -1;
  std::map<size_t, std::pair<double, int>> active_since;  // challenge index -> (start_t, failures)
  std::map<size_t, bool> was_a_to_b_started;
  std::map<size_t, bool> was_under_way;
  std::map<size_t, double> last_progress;
  double last_progress_cue_t = -1e9;
  double onboard_shown_at = -1e9;
};

ClubHudTracker g_club_hud_tracker;

std::string upper_ascii_club(std::string s) {
  for (char& ch : s) ch = char(std::toupper(static_cast<unsigned char>(ch)));
  return s;
}

std::string pretty_loc_name(std::string_view raw) {
  if (raw.empty()) return {};
  if (auto s = carview::lookup(StringRef{"carchallengetransforms", raw, 0, ""}); s && !s->empty()) return *s;
  const std::string with_ids = "IDS_" + std::string(raw);
  if (auto s = carview::lookup(StringRef{"carchallengetransforms", with_ids, 0, ""}); s && !s->empty()) return *s;
  std::string out;
  bool cap = true;
  for (char ch : raw) {
    if (ch == '_' || ch == '-') {
      if (!out.empty() && out.back() != ' ') out.push_back(' ');
      cap = true;
    } else {
      out.push_back(char(cap ? std::toupper(static_cast<unsigned char>(ch))
                             : std::tolower(static_cast<unsigned char>(ch))));
      cap = false;
    }
  }
  return out;
}

std::string combine_hints(const freeroam::club::Challenge& ch, const fh1::StringTables* stbls) {
  const std::string h0 = ch.format_hint(0, stbls);
  const std::string h1 = ch.format_hint(1, stbls);
  if (h0.empty()) return h1;
  if (h1.empty() || h1 == h0) return h0;
  return h0 + "\n" + h1;
}

bool resolve_challenge_location(const DriveSession& sess, const freeroam::club::Challenge& ch,
                                double& out_x, double& out_y, double& out_z, std::string& out_name,
                                const freeroam::club::Run* active_run = nullptr) {
  using namespace freeroam::club;
  auto lookup_named = [&](const std::string& loc_name) -> bool {
    if (loc_name.empty()) return false;
    const auto it = sess.app.club_data.locations.find(loc_name);
    if (it == sess.app.club_data.locations.end() || it->second.points.empty()) return false;
    out_x = it->second.points[0][0];
    out_y = it->second.points[0][1];
    out_z = it->second.points[0][2];
    out_name = pretty_loc_name(loc_name);
    return true;
  };
  if (active_run) {
    const std::string target_loc = active_run->active_target_location();
    if (!target_loc.empty() && lookup_named(target_loc)) return true;
  }
  std::vector<const Node*> stack{&ch.root};
  while (!stack.empty()) {
    const Node* n = stack.back();
    stack.pop_back();
    if (n->kind == Kind::kAToB) {
      if (lookup_named(n->start_loc)) return true;
      if (lookup_named(n->end_loc)) return true;
    }
    for (const auto& c : n->conditions) {
      if (c.kind == Cond::kLocation && lookup_named(c.name)) return true;
      if (c.kind == Cond::kSpeedCamera) {
        if (!c.camera_zone) {
          for (const auto& t : sess.app.speed_data.traps) {
            if ((c.camera_id > 0 && t.scoreboard_id == c.camera_id) ||
                (!c.name.empty() && lower_ascii(t.id) == c.name)) {
              out_x = t.gate.center[0];
              out_y = t.gate.center[1];
              out_z = t.gate.center[2];
              out_name = t.display_name.empty() ? pretty_loc_name(t.id) : carview::game_text(t.display_name);
              if (out_name.empty() || out_name.rfind("_&", 0) == 0) out_name = pretty_loc_name(t.id);
              return true;
            }
          }
        } else {
          for (const auto& z : sess.app.speed_data.zones) {
            if ((c.camera_id > 0 && z.scoreboard_id == c.camera_id) ||
                (!c.name.empty() && lower_ascii(z.id) == c.name)) {
              out_x = z.midpoint[0];
              out_y = z.midpoint[1];
              out_z = z.midpoint[2];
              out_name = z.display_name.empty() ? pretty_loc_name(z.id) : carview::game_text(z.display_name);
              if (out_name.empty() || out_name.rfind("_&", 0) == 0) out_name = pretty_loc_name(z.id);
              return true;
            }
          }
        }
      }
      if (c.kind == Cond::kEventId && sess.app.have_career_catalog) {
        const int64_t eid = int64_t(std::llround(c.value));
        for (const auto& ev : sess.app.career_catalog.events) {
          if (ev.event_id == eid && ev.has_trigger) {
            out_x = ev.trigger_pos[0];
            out_y = ev.trigger_pos[1];
            out_z = ev.trigger_pos[2];
            out_name = carview::game_text(ev.name_ref);
            if (out_name.empty() || out_name.rfind("_&", 0) == 0) out_name = ev.horizon_id;
            return true;
          }
        }
      }
      if (c.kind == Cond::kEventHub && sess.app.have_career_catalog) {
        // Retail EventHubs.str mapping: 1=carson, 2=redrock, 3=gladstone.
        const int want_hub = c.name == "carson" ? 1 : c.name == "redrock" ? 2 : c.name == "gladstone" ? 3 : 0;
        for (const auto& hub : sess.app.career_catalog.hubs) {
          if (want_hub > 0 && hub.id == want_hub && hub.has_trigger) {
            out_x = hub.trigger_pos[0];
            out_y = hub.trigger_pos[1];
            out_z = hub.trigger_pos[2];
            out_name = carview::game_text(hub.name_ref);
            if (out_name.empty() || out_name.rfind("_&", 0) == 0) out_name = pretty_loc_name(c.name);
            return true;
          }
        }
      }
    }
    for (auto it = n->children.rbegin(); it != n->children.rend(); ++it) stack.push_back(&(*it));
  }
  return false;
}

double challenge_time_limit_s(const freeroam::club::Node& root, bool& out_is_hold_timer) {
  using namespace freeroam::club;
  out_is_hold_timer = false;
  std::vector<const Node*> stack{&root};
  while (!stack.empty()) {
    const Node* n = stack.back();
    stack.pop_back();
    if (n->kind == Kind::kAToB) {
      for (const auto& ch : n->children) {
        if (ch.kind == Kind::kFail || ch.kind == Kind::kFailUnless) {
          for (const auto& c : ch.conditions)
            if (c.kind == Cond::kTimer && c.value > 0.0) return c.value;
        }
      }
    }
    if (n->pass_interval > 0.0) return n->pass_interval;
    if (n->kind == Kind::kPass) {
      for (const auto& c : n->conditions) {
        if (c.kind == Cond::kTimer && c.value > 0.0) {
          out_is_hold_timer = true;
          return c.value;
        }
      }
    }
    for (const auto& ch : n->children) stack.push_back(&ch);
  }
  return 0.0;
}

std::string format_countdown(double rem_s) {
  const double clamped = std::max(0.0, rem_s);
  char buf[32];
  if (clamped < 10.0) {
    std::snprintf(buf, sizeof buf, "0:%04.1f", clamped);
  } else {
    const int tot = int(std::ceil(clamped));
    std::snprintf(buf, sizeof buf, "%d:%02d", tot / 60, tot % 60);
  }
  return buf;
}

void publish_club_map_markers(DriveSession& sess) {
  std::vector<ClubMapPin> pins;
  if (sess.club_car >= 0 && sess.app.club_data.cars.count(sess.club_car) && sess.club_record()) {
    sess.club_ensure_meta();
    const fh1::StringTables* stbls = sess.app.car_names->strings();
    const auto& list = sess.app.club_data.cars.at(sess.club_car);
    const drive::SavedClubCar* rec = sess.club_record();
    for (size_t i = 0; i < list.size(); ++i) {
      double x = 0.0, y = 0.0, z = 0.0;
      std::string loc;
      const freeroam::club::Run* active_run = nullptr;
      for (const auto& cr : sess.club_runs) {
        if (cr.index == i) {
          active_run = &cr.run;
          break;
        }
      }
      if (!resolve_challenge_location(sess, list[i], x, y, z, loc, active_run)) continue;
      ClubMapPin p;
      p.active = true;
      p.title = list[i].format_title(stbls);
      p.location_name = std::move(loc);
      p.x = x;
      p.z = z;
      p.completed = (rec && i < rec->challenges.size() && rec->challenges[i].second);
      p.pinned = false;
      pins.push_back(std::move(p));
    }
  }
  set_club_map_markers(std::move(pins));
}

}  // namespace

void DriveSession::club_ensure_meta() {
        if (!*app.car_names_loaded) carview::car_name("");  // ensures v4 carchallenge* string tables are loaded
        if (club_meta_built || !app.have_career_catalog) return;
        club_meta_built = true;
        for (const auto& cev : app.career_catalog.events) {
          std::string nm = carview::game_text(cev.name_ref);
          if (nm.empty() || nm.rfind("_&", 0) == 0) nm = cev.horizon_id;
          club_event_names[cev.event_id] = std::move(nm);
        }
        std::map<uint8_t, std::string> country_names;
        if (app.shared_db) {
          app.shared_db->each(
              "SELECT CountryID, COALESCE(Country, ''), COALESCE(IconPath, '') FROM List_Country", {},
              [&](sqlite3_stmt* st) {
                const int64_t cid = sqlite3_column_int64(st, 0);
                if (cid <= 0 || cid > 255) return;
                const auto* cref = reinterpret_cast<const char*>(sqlite3_column_text(st, 1));
                const auto* ipath = reinterpret_cast<const char*>(sqlite3_column_text(st, 2));
                std::string nm = cref ? carview::game_text(cref) : std::string{};
                if ((nm.empty() || nm.rfind("_&", 0) == 0) && ipath && *ipath) nm = ipath;
                if (!nm.empty()) country_names[uint8_t(cid)] = std::move(nm);
              },
              nullptr);
        }
        for (const auto& [cid, spec] : app.career_catalog.cars) {
          freeroam::club::CarMeta m;
          m.car_id = cid;
          m.base_cost = spec.base_cost;
          m.make_id = int32_t(spec.props.make);
          m.country_id = int32_t(spec.props.country);
          if (auto mit = app.career_catalog.make_names.find(spec.props.make);
              mit != app.career_catalog.make_names.end() && !mit->second.empty()) {
            m.make = carview::game_text(mit->second);
          } else if (const CarListInfo* ci = car_list_info(cid); ci && !ci->make.empty()) {
            m.make = ci->make;
          }
          if (auto cit = country_names.find(spec.props.country); cit != country_names.end()) {
            m.country = cit->second;
          }
          club_car_meta[cid] = std::move(m);
        }
}

freeroam::club::ClubMedalStats DriveSession::club_medal_stats() {
        club_ensure_meta();
        std::vector<std::pair<int64_t, int>> per_car;
        per_car.reserve(app.saved.club.size());
        for (const auto& c : app.saved.club) {
          int n = 0;
          for (const auto& ch : c.challenges) n += ch.second ? 1 : 0;
          if (n > 0) per_car.emplace_back(c.car_id, n);
        }
        return freeroam::club::compute_medal_stats(per_car, club_car_meta);
}

drive::SavedClubCar* DriveSession::club_record() {
        for (auto& c : app.saved.club)
          if (c.car_id == club_car) return &c;
        return nullptr;
}

void DriveSession::club_check() {
        club_runs.clear();
        club_car = -1;
        club_gate_kind = ClubGate::kSystem;
        const std::filesystem::path state_path = !app.state_root.empty()
                                                     ? app.state_root
                                                     : (std::getenv("SHIFT_STATE_ROOT")
                                                            ? std::filesystem::path(std::getenv("SHIFT_STATE_ROOT"))
                                                            : std::filesystem::path{});
        if (!app.club_tried) {
          app.club_tried = true;
          app.club_loaded = freeroam::club::load_club(state_path.string(), app.club_data, &app.club_why);
          if (app.club_loaded)
            std::printf("1000 club: %zu cars, %zu challenges (%zu measured), %zu locations\n",
                        app.club_data.cars.size(), app.club_data.challenges(), app.club_data.measured(),
                        app.club_data.locations.size());
        }
        if (!app.club_loaded) return set_club_pack_installed(false), set_club_map_markers({}), club_gate = app.club_why, void();
        bool owned = false;
        for (const auto& p : cars::list_packs(state_path))
          if (p.id == app.club_data.package || p.puboffer == 2700) owned = owned || p.owned();
        set_club_pack_installed(owned);
        if (!app.colorado_world()) return set_club_map_markers({}), club_gate = "the 1000 Club is in Colorado", void();
        if (!owned) return set_club_map_markers({}), club_gate = "the 1000 Club package is not enabled", void();
        if (app.wristbands.levels.empty() && !app.world_dir.empty()) {
          std::string e;
          race::load_wristband_tables(app.game_root_of(), app.state_root, app.shared_db, app.wristbands, &e);
        }
        if (app.collected_wristband < 1 && !std::getenv("SHIFT_CLUB_ANY_BAND") && !app.demo_club)
          return club_gate_kind = ClubGate::kWristband, club_gate = "needs the green wristband", void();
        // The car driven: the selected garage row when it is this car, else
        // any garage row of this car (a --car pick).
        if (app.have_garage) {
          auto is_this = [&](const garage::Car& gc) {
            auto it = app.baked_ids.find(gc.car_id);
            return it != app.baked_ids.end() && lower_ascii(it->second) == lower_ascii(app.car);
          };
          if (const garage::Car* gc = app.career_garage.selected_car(); gc && is_this(*gc)) club_car = gc->car_id;
          for (const auto& gc : app.career_garage.cars)
            if (club_car < 0 && is_this(gc)) club_car = gc.car_id;
        }
        if (club_car < 0 && app.demo_club && app.have_career_catalog) {
          if (const auto* sp = app.career_catalog.find_car_by_media(app.car)) club_car = sp->car_id;
        }
        if (club_car < 0) return club_gate_kind = ClubGate::kCar, club_gate = "only in your own garage cars", void();
        if (!app.club_data.cars.count(club_car))
          return club_gate_kind = ClubGate::kNoChallenges, club_gate = "this car has no challenges", void();
        club_gate.clear();
        club_gate_kind = ClubGate::kNone;
        const auto& list = app.club_data.cars.at(club_car);
        drive::SavedClubCar* rec = club_record();
        if (!rec) return;  // not begun in this car
        if (rec->challenges.size() < list.size()) rec->challenges.resize(list.size(), {0u, false});
        if (rec->progress.size() < list.size()) rec->progress.resize(list.size());
        for (size_t i = 0; i < list.size(); ++i) {
          if (rec->challenges[i].first == 0u) rec->challenges[i].first = list[i].definition_hash;
          if (!rec->challenges[i].second) {
            freeroam::club::Run r(list[i], app.club_data.locations);
            if (!rec->progress[i].empty()) r.import_save_progress(rec->progress[i]);
            club_runs.push_back({i, std::move(r), 0});
          }
        }
        publish_club_map_markers(*this);
}

void DriveSession::club_step() {
        const double now_t = vehicle.time();
        if (g_club_banked_tracker.owner != this || now_t < g_club_banked_tracker.last_sim_time - 1e-6) {
          g_club_banked_tracker.owner = this;
          g_club_banked_tracker.last_banked_at =
              app.skill_tracker ? app.skill_tracker->hud().banked_at : -1e9;
        }
        g_club_banked_tracker.last_sim_time = now_t;
        if (club_runs.empty()) {
          if (app.skill_tracker) {
            g_club_banked_tracker.last_banked_at =
                std::max(g_club_banked_tracker.last_banked_at, app.skill_tracker->hud().banked_at);
          }
          club_pending.clear();
          return;
        }
        auto& s = club_signal;
        const drive::Vec3 at = vehicle.position();
        const drive::Vec3 vel = vehicle.velocity();
        const drive::Vec3 fwd = drive::rotate(vehicle.orientation(), {0, 0, 1});
        const drive::Vec3 right = drive::rotate(vehicle.orientation(), {1, 0, 0});
        const double v_fwd = vel.x * fwd.x + vel.y * fwd.y + vel.z * fwd.z;
        const double v_lat = std::fabs(vel.x * right.x + vel.y * right.y + vel.z * right.z);
        s.time = vehicle.time();
        s.speed_mph = std::fabs(vehicle.speed()) * 2.2369363;
        s.gear = vehicle.gear() < 0 ? 0 : vehicle.gear() == 0 ? -1 : vehicle.gear();
        bool air = true;
        for (const auto& w : vehicle.wheels()) air = air && !w.contact;
        air = air && vehicle.body_contact_force() <= 0;
        if (air && !club_was_air) club_takeoff = at;
        club_was_air = air;
        s.in_air = air;
        s.is_drifting = !air && s.speed_mph >= 12.0 && v_fwd > 2.0 && v_lat > 2.2 && (v_lat / std::max(1.0, v_fwd)) > 0.18;
        s.jump_m = air ? std::hypot(at.x - club_takeoff.x, at.z - club_takeoff.z) : 0;
        s.collided = vehicle.strongest_body_contact().force > 4 * vehicle.params().mass * 9.81 ||
                     (traffic && traffic->player_impulse() > 2.0 * vehicle.params().mass) ||
                     (app.race && app.race->player_impulse() > 2.0 * vehicle.params().mass);
        s.x = at.x, s.z = at.z;

        // Skills, smashables, speed cameras, events, and H2H pulses.
        s.skills_awarded = std::move(club_pending.skills);
        s.skill_chain_completed = club_pending.skill_chain_completed;
        if (app.skill_tracker) {
          const auto sh = app.skill_tracker->hud();
          s.skill_points = sh.active ? double(freeroam::banked_chain_points(sh.chain_points, sh.multiplier_f)) : 0.0;
          if (sh.banked_at > g_club_banked_tracker.last_banked_at && sh.banked_total > 0) {
            s.banked_skill_points_delta = double(sh.banked_total);
            g_club_banked_tracker.last_banked_at = sh.banked_at;
          } else {
            s.banked_skill_points_delta = 0.0;
          }
        } else {
          s.skill_points = 0.0;
          s.banked_skill_points_delta = 0.0;
        }
        s.smashables_broken = std::move(club_pending.smashables);
        s.speed_cameras = std::move(club_pending.cameras);
        s.event_started = club_pending.event_started;
        s.event_restarted = club_pending.event_restarted;
        s.event_completed = club_pending.event_completed;
        s.event_finish_place = club_pending.event_finish_place;
        s.encounter_started = club_pending.encounter_started;
        s.encounter_completed = club_pending.encounter_completed;
        s.encounter_finish_place = club_pending.encounter_finish_place;
        if (app.race) {
          const auto& ev = app.race->event();
          s.event_id = ev.event_id;
          if (ev.style == 2 || ev.career_type == 4) s.career_event_style = "street";
          else if (ev.style == 1) s.career_event_style = "festival";
          else if (ev.style == 3 || ev.career_type == 7 || ev.career_type == 8) s.career_event_style = "showcase";
          else if (ev.style == 5 || ev.career_type == 11) s.career_event_style = "showdown";
          else if (ev.style == 6 || ev.career_type == 12) s.career_event_style = "finale";
          else s.career_event_style = "none";
          s.event_hub.clear();
          if (app.have_career_catalog) {
            if (const auto* cev = app.career_catalog.find_event(ev.horizon_id); cev && cev->hub_id > 0) {
              // Retail EventHubs.str mapping: 1=carson, 2=redrock, 3=gladstone.
              switch (cev->hub_id) {
                case 1: s.event_hub = "carson"; break;
                case 2: s.event_hub = "redrock"; break;
                case 3: s.event_hub = "gladstone"; break;
                default: break;
              }
            }
          }
          const auto& pc = app.race->session().car(app.race->player_index());
          const double total_m = std::max(1.0, app.race->racing_line().length() * std::max(1, app.race->session().laps()));
          // Normalized [0..1] race progress; stays < 0 before rolling off start line so wait-at-start works.
          const double frac = std::clamp(pc.distance / total_m, 0.0, 1.0);
          const double raw_prog = app.race->session().started() ? (pc.distance > 0.5 ? frac : -0.01) : -0.01;
          s.race_progress = (raw_prog < 0.0 || (std::fabs(vehicle.speed()) < 1.5 && pc.distance < 1.0)) ? -0.01 : raw_prog;
        } else {
          s.event_id = 0;
          s.event_hub.clear();
          s.career_event_style = "none";
          s.race_progress = -1.0;
        }
        club_pending.clear();

        if (g_club_hud_tracker.owner != this || g_club_hud_tracker.car_id != club_car) {
          g_club_hud_tracker.owner = this;
          g_club_hud_tracker.car_id = club_car;
          g_club_hud_tracker.active_since.clear();
          g_club_hud_tracker.was_a_to_b_started.clear();
          g_club_hud_tracker.was_under_way.clear();
          g_club_hud_tracker.last_progress.clear();
          g_club_hud_tracker.last_progress_cue_t = -1e9;
          g_club_hud_tracker.onboard_shown_at = -1e9;
        }
        club_ensure_meta();
        const fh1::StringTables* stbls = app.car_names->strings();
        const auto& list = app.club_data.cars.at(club_car);
        drive::SavedClubCar* rec = club_record();
        for (size_t k = 0; k < club_runs.size();) {
          ClubRun& r = club_runs[k];
          const std::string title = list[r.index].format_title(stbls);
          const std::string desc = list[r.index].format_description(stbls, &club_event_names, app.metric_units);
          const bool prev_atob_started = g_club_hud_tracker.was_a_to_b_started[r.index];
          const bool prev_under_way = g_club_hud_tracker.was_under_way[r.index];
          const double prev_prog = g_club_hud_tracker.last_progress[r.index];
          const bool won = r.run.step(s);
          // Sync save_progress partial counts into the save record whenever they advance.
          if (rec && r.run.has_save_progress() && r.index < rec->progress.size()) {
            auto cur_prog = r.run.export_save_progress();
            if (cur_prog != rec->progress[r.index]) {
              rec->progress[r.index] = std::move(cur_prog);
              save_due = true;
            }
          }
          if (won) {
            if (rec) {
              rec->challenges[r.index].first =
                  rec->challenges[r.index].first ? rec->challenges[r.index].first : list[r.index].definition_hash;
              rec->challenges[r.index].second = true;
            }
            int done = 0;
            if (rec)
              for (const auto& c : rec->challenges) done += c.second;
            const auto mstats = club_medal_stats();
            std::printf("t %.2f s: 1000 club medal! %s (%d/%zu in this car, %d total)\n", s.time, title.c_str(), done,
                        list.size(), mstats.total_medals);
            club_ceremony = {};
            club_ceremony.active = true;
            club_ceremony.challenge_title = title;
            club_ceremony.challenge_desc = desc;
            club_ceremony.car_name = carview::car_name(app.car);
            club_ceremony.car_medals = done;
            club_ceremony.car_total = int(list.size());
            club_ceremony.total_medals = mstats.total_medals;
            club_ceremony.cars_with_medal = mstats.cars_with_medal;
            club_ceremony.age = 0.0;
            club_ceremony_at = s.time;
            club_results.push_back({r.index, true, s.time});
            // interim (SPEC_QUESTIONS Q144): ui4audio.xml names no medal
            // play; the HUD notification's cue stands in (not the
            // sign smash's). Fire an extra celebration sting when completing all medals on a car.
            app.audio_host.trigger_ui(audio::UiCue::kAchievementReward);
            if (!list.empty() && done >= int(list.size())) {
              app.audio_host.trigger_ui(audio::UiCue::kRankUp);
            }
            save_due = true;
            if (club_map_pin().active && club_map_pin().title == title) clear_club_map_pin();
            g_club_hud_tracker.was_a_to_b_started.erase(r.index);
            g_club_hud_tracker.was_under_way.erase(r.index);
            g_club_hud_tracker.last_progress.erase(r.index);
            club_runs.erase(club_runs.begin() + std::ptrdiff_t(k));
            publish_club_map_markers(*this);
            continue;
          }
          const bool now_atob_started = r.run.a_to_b_started();
          const bool now_under_way = r.run.under_way(s);
          const double now_prog = r.run.progress(s);
          if (r.run.failures() != r.failures_seen) {
            r.failures_seen = r.run.failures();
            club_results.push_back({r.index, false, s.time});
            app.audio_host.trigger_ui(audio::UiCue::kCancel);
            std::printf("t %.2f s: 1000 club: %s failed\n", s.time, title.c_str());
          } else if (!prev_atob_started && now_atob_started) {
            // Auto-route GPS to the a_to_b end location as soon as the player leaves start_loc.
            double tx = 0.0, ty = 0.0, tz = 0.0;
            std::string end_label;
            if (resolve_challenge_location(*this, list[r.index], tx, ty, tz, end_label, &r.run)) {
              fire_satnav_event(
                  app.gps_nav.set_destination(tx, tz, traffic::GpsDestKind::kGeneric, end_label, at.x, at.z));
              set_club_map_pin({true, title, end_label, tx, tz, false, true});
              notice = "ROAD TRIP STARTED: HEAD TO " + upper_ascii_club(end_label);
              notice_until = s.time + 3.5;
            }
            app.audio_host.trigger_ui(audio::UiCue::kCheckpoint);
          } else if (!prev_under_way && now_under_way) {
            app.audio_host.trigger_ui(audio::UiCue::kMove);
          } else if (now_prog > prev_prog + 0.04 && r.run.time_remaining_s(s.time) < 0.0 &&
                     s.time - g_club_hud_tracker.last_progress_cue_t >= 0.35) {
            g_club_hud_tracker.last_progress_cue_t = s.time;
            app.audio_host.trigger_ui(audio::UiCue::kSkillAward);
          }
          g_club_hud_tracker.was_a_to_b_started[r.index] = now_atob_started;
          g_club_hud_tracker.was_under_way[r.index] = now_under_way;
          g_club_hud_tracker.last_progress[r.index] = now_prog;
          ++k;
        }
}

ClubScreenState DriveSession::build_club_screen() {
        club_ensure_meta();
        const fh1::StringTables* stbls = app.car_names->strings();
        carview::ClubScreenState cs;
        cs.active = true;
        cs.car_name = carview::car_name(app.car);
        cs.stats = club_medal_stats();
        if (!club_gate.empty() || club_car < 0 || !app.club_data.cars.count(club_car)) {
          cs.gate_reason = club_gate.empty() ? "1000 Club is unavailable for this car" : club_gate;
          return cs;
        }
        const auto& list = app.club_data.cars.at(club_car);
        const drive::SavedClubCar* rec = club_record();
        cs.challenges_begun = (rec != nullptr);
        cs.show_intro = (rec == nullptr || cs.stats.total_medals == 0);
        cs.car_total = int(list.size());
        cs.selected = int(std::min(club_pick, list.empty() ? size_t(0) : list.size() - 1));
        for (size_t i = 0; i < list.size(); ++i) {
          carview::ClubChallengeRow row;
          row.title = list[i].format_title(stbls);
          row.description = list[i].format_description(stbls, &club_event_names, app.metric_units);
          row.hint = list[i].format_hint(0, stbls);
          row.completed = (rec && i < rec->challenges.size() && rec->challenges[i].second);
          if (row.completed) {
            ++cs.car_medals;
            row.progress = 1.0;
            row.status = "MEDAL EARNED";
          } else if (rec) {
            for (const auto& r : club_runs) {
              if (r.index == i) {
                row.status = r.run.status(club_signal, app.metric_units);
                row.progress = r.run.progress(club_signal);
                row.has_save_progress = r.run.has_save_progress();
                break;
              }
            }
          } else {
            row.status = "READY";
          }
          cs.rows.push_back(std::move(row));
        }
        return cs;
}

void DriveSession::club_page(std::string& title, std::vector<std::string>& lines) {
        lines.clear();
        const auto cs = build_club_screen();
        if (!cs.gate_reason.empty()) {
          title = "1000 club";
          lines.push_back(cs.gate_reason);
          return;
        }
        title = "1000 club: " + std::to_string(cs.car_medals) + "/" + std::to_string(cs.car_total) +
                " medals in this car";
        for (const auto& r : cs.rows) {
          lines.push_back(r.title + " - " + r.description + " [" + r.status + "]");
        }
        lines.push_back(cs.challenges_begun ? "challenges running in this car" : "begin challenges in this car");
}

ClubActiveStrip DriveSession::build_club_active_strip() {
        carview::ClubActiveStrip st;
        if (club_runs.empty()) return st;
        club_ensure_meta();
        const fh1::StringTables* stbls = app.car_names->strings();
        const auto& list = app.club_data.cars.at(club_car);
        for (const auto& r : club_runs) {
          if (r.run.under_way(club_signal)) {
            st.active = true;
            st.title = list[r.index].format_title(stbls);
            st.status = r.run.status(club_signal);
            st.progress = r.run.progress(club_signal);
            return st;
          }
        }
        return st;
}

std::string DriveSession::club_banner() {
        if (club_v4_hud_shown) return {};
        const auto s = build_club_active_strip();
        return s.active ? (text_of(club_text::kTitle) + ": " + s.title + " - " + s.status) : std::string();
}

ClubMenuData DriveSession::build_club_menu_data() {
        ClubMenuData d;
        club_ensure_meta();
        d.tutorial = app.saved.club_tutorial;
        d.stats = club_medal_stats();
        d.achievements = club_achievement_lines(d.stats);
        for (auto& a : d.achievements) {
          if (const AchievementEntry* ae = achievements.find(a.id)) {
            if (!ae->name.empty()) a.name = ae->name;
            if (ae->gamerscore > 0) a.gamerscore = int(ae->gamerscore);
          }
          if (a.name.empty()) {
            if (const char* n = achievement_fallback_name(a.id)) a.name = n;
          }
          if (a.gamerscore <= 0) a.gamerscore = int(achievement_fallback_gamerscore(a.id));
        }
        if (club_gate_kind == ClubGate::kWristband) {
          d.gate_title = club_text::kUnavailableTitle;
          d.gate_message = club_text::kUnavailableMsg;
          return d;
        }
        if (club_gate_kind == ClubGate::kSystem) {
          // No string table has the engine's reasons (no data, not in
          // Colorado, the package off).
          d.gate_title = club_text::kUnavailableTitle;
          d.gate_message = StringRef{{}, {}, 0, club_gate, true};
          return d;
        }
        const fh1::StringTables* stbls = app.car_names->strings();
        const auto& defs = freeroam::club::club_achievements();
        std::map<int64_t, const garage::Car*> owned_by_car;
        if (app.have_garage) {
          for (const auto& gc : app.career_garage.cars) {
            if (!owned_by_car.count(gc.car_id) || gc.id == app.career_garage.selected) owned_by_car[gc.car_id] = &gc;
          }
        }
        auto make_entry = [&](int64_t car_id, const garage::Car* gc, bool owned_flag) -> ClubCarEntry {
          ClubCarEntry e;
          e.car_id = car_id;
          e.garage_id = gc ? gc->id : 0;
          e.owned = owned_flag;
          e.is_barn_find = is_barn_car(car_id);
          const auto bit = app.baked_ids.find(car_id);
          std::string media = bit != app.baked_ids.end() ? bit->second : std::string();
          const race::CarSpec* spec = app.have_career_catalog ? app.career_catalog.find_car(car_id) : nullptr;
          if (media.empty() && spec) media = spec->media_name;
          if (spec) {
            e.make_id = int64_t(spec->props.make);
            e.base_cost = spec->base_cost;
          }
          const CarListInfo* ci = car_list_info(car_id);
          e.name = (ci && !ci->model.empty()) ? ci->model
                                              : (media.empty() ? std::to_string(car_id) : app.car_names->model_name(media));
          if (ci && ci->year > 0 && !ci->make.empty()) {
            e.year_make = std::to_string(ci->year) + " " + ci->make;
            e.make_name = ci->make;
          } else {
            e.year_make = media.empty() ? std::string() : app.car_names->year_make(media);
            if (auto mit = club_car_meta.find(car_id); mit != club_car_meta.end()) e.make_name = mit->second.make;
          }
          if (ci) {
            e.flag = country_flag(ci->country);
            e.drive_type = ci->drive_type;
            e.engine_placement = ci->placement;
            e.stats = ci->stats;
          }
          if (gc && gc->cached_stats.peak_power_kw > 0.0) {
            e.stats = {gc->cached_stats.speed_rating, gc->cached_stats.handling_rating, gc->cached_stats.accel_rating,
                       gc->cached_stats.launch_rating, gc->cached_stats.braking_rating};
          }
          if (!app.class_bands.empty()) {
            const double raw_pi = gc ? gc->performance_index : (ci ? ci->raw_pi : (spec ? spec->stock_pi : -1.0));
            if (raw_pi >= 0.0) {
              const int cl = garage::class_of(raw_pi, app.class_bands);
              if (cl >= 0 && cl < int(app.class_bands.size())) e.class_letter = app.class_bands[size_t(cl)].name;
              e.pi = garage::shown_index(raw_pi, app.class_bands);
            }
          }
          if (car_id == 1515 || car_id == 1682) {
            e.pack_name = "1000 CLUB BONUS";
            if (!owned_flag && club_pack_installed()) e.base_cost = 0;
          }
          const auto cit = app.club_data.cars.find(car_id);
          const drive::SavedClubCar* rec = nullptr;
          for (const auto& c : app.saved.club)
            if (c.car_id == car_id) rec = &c;
          if (cit != app.club_data.cars.end()) {
            for (size_t i = 0; i < cit->second.size(); ++i) {
              const auto& ch = cit->second[i];
              const bool done = rec && i < rec->challenges.size() && rec->challenges[i].second;
              e.challenge_titles.push_back(ch.format_title(stbls));
              e.completed.push_back(done);
              ClubChallengeLine line;
              line.title = e.challenge_titles.back();
              line.description = ch.format_description(stbls, &club_event_names, app.metric_units);
              line.hint = combine_hints(ch, stbls);
              line.completed = done;
              line.progress = done ? 1.0 : 0.0;
              line.status = done ? "MEDAL EARNED" : (rec ? "ACTIVE" : "READY");
              line.has_location = resolve_challenge_location(*this, ch, line.target_x, line.target_y,
                                                             line.target_z, line.location_name);
              e.challenges.push_back(std::move(line));
            }
            e.medals = freeroam::club::car_medals(app.club_data, car_id, rec ? &e.completed : nullptr);
          }
          if (auto mit = club_car_meta.find(car_id); mit != club_car_meta.end())
            for (size_t i = 0; i < defs.size(); ++i) e.counts[i] = freeroam::club::counts_for(defs[i].id, mit->second);
          e.current = (car_id == club_car);
          return e;
        };

        std::set<int64_t> seen_garage;
        if (app.have_garage) {
          for (const auto& gc : app.career_garage.cars) {
            if (!app.club_data.cars.count(gc.car_id)) continue;
            if (seen_garage.insert(gc.car_id).second) d.garage.push_back(make_entry(gc.car_id, &gc, true));
          }
        }
        if (club_car >= 0 && app.club_data.cars.count(club_car) && !seen_garage.count(club_car)) {
          d.garage.push_back(make_entry(club_car, nullptr, true));  // --demo-club's car
          seen_garage.insert(club_car);
        }
        for (size_t i = 0; i < d.garage.size(); ++i)
          if (d.garage[i].current) d.current = int(i);

        // Full 1000 Club catalog (owned + unowned) and per-manufacturer rollup for H_CAR_CHALLENGE_BUY_MFRSELECT.
        struct MakeAcc {
          int64_t make_id = 0;
          std::string name;
          std::string logo;
          int earned = 0, total = 0, cars_total = 0, cars_owned = 0;
        };
        std::map<int64_t, MakeAcc> by_make;
        int all_earned = 0, all_total = 0, all_cars_owned = 0;
        for (const auto& [cid, chs] : app.club_data.cars) {
          (void)chs;
          auto oit = owned_by_car.find(cid);
          const bool is_owned = (oit != owned_by_car.end()) || seen_garage.count(cid) != 0;
          ClubCarEntry entry = make_entry(cid, oit != owned_by_car.end() ? oit->second : nullptr, is_owned);
          all_earned += entry.medals.earned;
          all_total += entry.medals.available;
          if (is_owned) ++all_cars_owned;
          auto& ma = by_make[entry.make_id];
          ma.make_id = entry.make_id;
          if (ma.name.empty()) ma.name = entry.make_name.empty() ? "OTHER" : entry.make_name;
          if (ma.logo.empty() && entry.make_id > 0) {
            if (const MakeInfo* mi = make_info(entry.make_id)) ma.logo = mi->logo;
          }
          ma.earned += entry.medals.earned;
          ma.total += entry.medals.available;
          ++ma.cars_total;
          if (is_owned) ++ma.cars_owned;
          d.all_cars.push_back(std::move(entry));
        }
        if (!d.all_cars.empty()) {
          d.makes.push_back({-1, "ALL CARS", "", all_earned, all_total, int(d.all_cars.size()), all_cars_owned});
          std::vector<ClubMakeEntry> sorted_makes;
          sorted_makes.reserve(by_make.size());
          for (const auto& [mid, ma] : by_make) {
            sorted_makes.push_back({ma.make_id, ma.name, ma.logo, ma.earned, ma.total, ma.cars_total, ma.cars_owned});
          }
          std::sort(sorted_makes.begin(), sorted_makes.end(), [](const ClubMakeEntry& a, const ClubMakeEntry& b) {
            return lower_ascii(a.name) < lower_ascii(b.name);
          });
          d.makes.insert(d.makes.end(), sorted_makes.begin(), sorted_makes.end());
        }

        if (club_car >= 0 && club_record() && app.club_data.cars.count(club_car)) {
          d.current_begun = true;
          const auto& list = app.club_data.cars.at(club_car);
          auto rows = build_club_screen().rows;
          for (size_t i = 0; i < rows.size(); ++i) {
            auto& row = rows[i];
            ClubChallengeLine c;
            c.title = std::move(row.title);
            c.description = std::move(row.description);
            c.hint = i < list.size() ? combine_hints(list[i], stbls) : std::move(row.hint);
            c.status = std::move(row.status);
            c.completed = row.completed;
            c.progress = row.progress;
            if (i < list.size()) {
              const freeroam::club::Run* active_run = nullptr;
              for (const auto& cr : club_runs) {
                if (cr.index == i) {
                  active_run = &cr.run;
                  break;
                }
              }
              c.has_location = resolve_challenge_location(*this, list[i], c.target_x, c.target_y, c.target_z,
                                                          c.location_name, active_run);
            }
            d.challenges.push_back(std::move(c));
          }
        }

        // Populate 1000 Club Leaderboard with the player + Horizon Festival AI stars & rivals.
        d.leaderboard = {
            {"YOU", "YOUR PROFILE", d.stats.total_medals, std::clamp(app.collected_wristband, 0, 6), true, true},
            {"DARIUS FLYNT", "FESTIVAL CHAMPION", 485, 6, false, true},
            {"RAMONA CRAVACHE", "FESTIVAL STAR", 340, 5, false, true},
            {"ALI HOWARD", "FESTIVAL STAR", 275, 4, false, true},
            {"DUKE MAGUIRE", "FESTIVAL STAR", 210, 3, false, true},
            {"MARKO BARAN", "FESTIVAL STAR", 155, 2, false, true},
            {"DAK STEWART", "GARAGE BOSS", 112, 1, false, true},
            {"ALICE HART", "FESTIVAL DIRECTOR", 88, 1, false, true},
            {"ZAKI MALIK", "STREET RACER", 64, 0, false, false},
            {"HAYLEY BROOKS", "HORIZON DRIVER", 42, 0, false, false},
            {"TERRY ADAMS", "HORIZON DRIVER", 21, 0, false, false},
            {"MICHAEL ALLEN", "HORIZON DRIVER", 9, 0, false, false},
        };
        return d;
}

ClubHud DriveSession::build_club_hud() {
        ClubHud hud;
        const double now = vehicle.time();
        club_results.erase(
            std::remove_if(club_results.begin(), club_results.end(),
                           [&](const ClubResult& r) {
                             const double hold = r.passed ? kClubResultHold : kClubFailHold;
                             return now - r.at > hold || now < r.at;
                           }),
            club_results.end());
        if (g_club_hud_tracker.owner != this || g_club_hud_tracker.car_id != club_car) {
          g_club_hud_tracker.owner = this;
          g_club_hud_tracker.car_id = club_car;
          g_club_hud_tracker.active_since.clear();
          g_club_hud_tracker.onboard_shown_at = -1e9;
        }
        // First-run free-roam onboarding toast when 1000 Club is unlocked & installed
        // but the player has never opened 1000 Club yet.
        if (!app.race && app.club_loaded && club_gate_kind == ClubGate::kNone && !club_record() &&
            app.saved.club_tutorial == 0) {
          if (g_club_hud_tracker.onboard_shown_at < -1e8 || now < g_club_hud_tracker.onboard_shown_at) {
            g_club_hud_tracker.onboard_shown_at = now;
          }
          if (now - g_club_hud_tracker.onboard_shown_at <= 12.0) {
            hud.instruction = "1000 CLUB AVAILABLE — VISIT 1000 CLUB FROM THE PAUSE MENU";
          }
          return hud;
        }
        if (club_car < 0 || !app.club_data.cars.count(club_car) || !club_record()) return hud;
        club_ensure_meta();
        const fh1::StringTables* stbls = app.car_names->strings();
        const auto& list = app.club_data.cars.at(club_car);
        for (const auto& r : club_results) {
          if (hud.items.size() >= 6 || r.index >= list.size()) break;
          ClubHudItem it;
          it.number = int(r.index) + 1;
          it.text = list[r.index].format_title(stbls);
          it.result = r.passed ? ClubHudItem::Result::kPassed : ClubHudItem::Result::kFailed;
          it.result_age = now - r.at;
          hud.items.push_back(std::move(it));
        }
        std::set<size_t> active_now;
        for (const auto& r : club_runs) {
          if (hud.items.size() >= 6) break;
          const bool in_start = r.run.in_a_to_b_start();
          if (!r.run.under_way(club_signal) && !in_start) continue;
          active_now.insert(r.index);
          auto& slot = g_club_hud_tracker.active_since[r.index];
          if (slot.first <= 0.0 || now < slot.first || slot.second != r.failures_seen) {
            slot = {now, r.failures_seen};
          }
          const double active_age = std::max(0.0, now - slot.first);
          bool shown = false;
          for (const auto& it : hud.items) shown = shown || it.number == int(r.index) + 1;
          if (shown) continue;
          ClubHudItem it;
          it.number = int(r.index) + 1;
          if (in_start) {
            const std::string start_lbl = upper_ascii_club(pretty_loc_name(r.run.active_target_location()));
            it.text = list[r.index].format_title(stbls) + "  LEAVE " + start_lbl + " TO START";
          } else {
            const std::string status_txt = r.run.status(club_signal, app.metric_units);
            it.text = list[r.index].format_title(stbls) + "  " + status_txt;
          }
          it.progress = r.run.progress(club_signal);
          it.active_age = active_age;
          // Live countdown TimerText directly from Run::time_remaining_s() (no drifting estimate).
          const double rem = r.run.time_remaining_s(now);
          if (rem >= 0.0) {
            it.timer_text = format_countdown(rem);
          } else if (!in_start) {
            bool is_hold = false;
            const double limit_s = challenge_time_limit_s(list[r.index].root, is_hold);
            if (limit_s > 0.0 && is_hold) {
              it.timer_text = format_countdown(std::max(0.0, limit_s * (1.0 - std::clamp(it.progress, 0.0, 1.0))));
            }
          }
          hud.items.push_back(std::move(it));
        }
        for (auto it = g_club_hud_tracker.active_since.begin(); it != g_club_hud_tracker.active_since.end();) {
          if (!active_now.count(it->first)) it = g_club_hud_tracker.active_since.erase(it);
          else ++it;
        }
        // club_begin.png: the details prompt in free roam once challenges are
        // begun, and the tutorial's next step at the top left.
        hud.details_hint = !app.race;
        if (app.saved.club_tutorial == 2) hud.instruction = text_of(club_text::kTutorialGoToDetails);
        else if (app.saved.club_tutorial == 3 && club_medal_stats().total_medals > 0)
          hud.instruction = text_of(club_text::kTutorialGoToHome);
        return hud;
}

void DriveSession::club_open_menu() {
        club_check();
        club_open = true;
        club_pick = 0;
        club_menu_data = build_club_menu_data();
        // Without the title update's scenes the hand-drawn screen stays.
        if (!SceneScreen(kClubHomeScene).ok()) {
          club_menu.close();
          return;
        }
        // The tutorial's last step: back on the 1000 CLUB screen after the
        // first medal.
        if (app.saved.club_tutorial == 3 && club_menu_data.stats.total_medals > 0) {
          app.saved.club_tutorial = 4;
          club_menu_data.tutorial = 4;
          save_now("1000 club");
        }
        club_menu.show(club_menu_data);
        app.audio_host.trigger_ui(audio::UiCue::kMenuOpen);
        if (club_menu.screen == ClubMenu::Screen::kIntro) {
          club_menu.opened_at = vehicle.time();
          const auto mp = FmvPlayer::resolve_movie(app.game_root_of(), FmvMovieId::kClubIntro, app.state_root);
          if (!mp.empty() && app.fmv_player.open(mp, app.language)) {
            app.audio_host.set_fmv_audio(
                [](void* ctx, float* out, int fr) { return static_cast<FmvPlayer*>(ctx)->read_audio(out, fr); },
                &app.fmv_player);
          }
        }
}

namespace {

void apply_club_menu_action(DriveSession& s, ClubMenu::Action a) {
  switch (a) {
    case ClubMenu::Action::kNone: break;
    case ClubMenu::Action::kMove: s.app.audio_host.trigger_ui(audio::UiCue::kMove); break;
    case ClubMenu::Action::kAccept:
    case ClubMenu::Action::kTutorialStep: s.app.audio_host.trigger_ui(audio::UiCue::kAccept); break;
    case ClubMenu::Action::kBack:
    case ClubMenu::Action::kClose: s.app.audio_host.trigger_ui(audio::UiCue::kCancel); break;
    case ClubMenu::Action::kDeny: s.app.audio_host.trigger_ui(audio::UiCue::kError); break;
    case ClubMenu::Action::kBegin:
      s.app.audio_host.trigger_ui(audio::UiCue::kAccept);
      s.club_begin_in(s.club_menu.action_car);
      break;
    case ClubMenu::Action::kBuyCar: {
      const int64_t buy_id = s.club_menu.pending_buy_car;
      if (buy_id > 0 && s.is_barn_car(buy_id)) {
        // Uncollected Barn Find: show notice instead of opening Autoshow.
        s.app.audio_host.trigger_ui(audio::UiCue::kError);
        std::string msg;
        if (auto loc = carview::lookup(StringRef{"CarChallenges", "IDS_BarnFindNotCollected", 0, ""});
            loc && !loc->empty()) {
          msg = *loc;
        } else {
          msg = text_of(club_text::kBarnFindMsg);
        }
        s.notice = msg;
        s.notice_until = s.vehicle.time() + 4.5;
        s.club_menu.popup = ClubMenu::Popup::kTutorial;
        s.club_menu.tutorial_text = club_text::kBarnFindMsg;
        break;
      }
      s.app.audio_host.trigger_ui(audio::UiCue::kAccept);
      s.club_open = false;
      if (s.app.fmv_player.active()) s.app.fmv_player.close();
      set_club_autoshow_return(true, buy_id);
      s.open_shop_or_autoshow(true);
      if (s.autoshow.is_open() && buy_id > 0) {
        bool found = false;
        const auto& makes = s.autoshow.makes();
        for (size_t mi = 0; mi < makes.size() && !found; ++mi) {
          if (makes[mi].make_id == -4) {
            s.autoshow.select_make(mi, s.app.career.credits);
            const auto& vis = s.autoshow.visible_cars();
            for (size_t ci = 0; ci < vis.size(); ++ci) {
              if (vis[ci].dealer.id == buy_id) {
                s.autoshow.select_index(ci);
                s.autoshow.set_step(AutoshowStep::kCarSelect);
                found = true;
                break;
              }
            }
          }
        }
        if (!found) {
          for (size_t mi = 0; mi < makes.size() && !found; ++mi) {
            if (makes[mi].make_id < 0) continue;
            s.autoshow.select_make(mi, s.app.career.credits);
            const auto& vis = s.autoshow.visible_cars();
            for (size_t ci = 0; ci < vis.size(); ++ci) {
              if (vis[ci].dealer.id == buy_id) {
                s.autoshow.select_index(ci);
                s.autoshow.set_step(AutoshowStep::kCarSelect);
                found = true;
                break;
              }
            }
          }
        }
        if (!found) {
          s.notice = "CAR NOT AVAILABLE IN AUTOSHOW";
          s.notice_until = s.vehicle.time() + 3.0;
        }
      }
      return;
    }
    case ClubMenu::Action::kSetDestination: {
      const ClubChallengeLine* ch = s.club_menu.selected_detail(s.club_menu_data);
      if (ch && ch->has_location) {
        const std::string label = ch->location_name.empty() ? ch->title : ch->location_name;
        const drive::Vec3 at = s.vehicle.position();
        s.fire_satnav_event(s.app.gps_nav.set_destination(ch->target_x, ch->target_z,
                                                          traffic::GpsDestKind::kGeneric, label, at.x, at.z));
        set_club_map_pin({true, ch->title, ch->location_name, ch->target_x, ch->target_z, ch->completed, true});
        s.app.audio_host.trigger_ui(audio::UiCue::kAccept);
        s.notice = "GPS ROUTE SET: " + label;
        s.notice_until = s.vehicle.time() + 3.0;
        s.club_menu.close();
      } else {
        s.app.audio_host.trigger_ui(audio::UiCue::kError);
      }
      break;
    }
    case ClubMenu::Action::kFastTravel: {
      const ClubChallengeLine* ch = s.club_menu.selected_detail(s.club_menu_data);
      if (ch && ch->has_location) {
        const std::string label = ch->location_name.empty() ? ch->title : ch->location_name;
        set_club_map_pin({true, ch->title, ch->location_name, ch->target_x, ch->target_z, ch->completed, true});
        s.app.audio_host.trigger_ui(audio::UiCue::kAccept);
        s.club_menu.close();
        s.club_open = false;
        if (s.app.fmv_player.active()) s.app.fmv_player.close();
        double tx = ch->target_x;
        double tz = ch->target_z;
        double th = 0.0;
        double ty = std::fabs(ch->target_y) > 1e-3 ? ch->target_y : std::numeric_limits<double>::quiet_NaN();
        s.snap_fast_travel_target(tx, tz, th, ty, 500.0);
        s.map_travel_to(tx, tz, th, ty);
        s.notice = "FAST TRAVELLED TO " + label;
        s.notice_until = s.vehicle.time() + 3.0;
        return;
      }
      s.app.audio_host.trigger_ui(audio::UiCue::kError);
      break;
    }
  }
  if (s.club_menu.tutorial_to > s.app.saved.club_tutorial) {
    s.app.saved.club_tutorial = s.club_menu.tutorial_to;
    s.club_menu_data.tutorial = s.club_menu.tutorial_to;
    s.save_now("1000 club");
  }
  s.club_menu.tutorial_to = 0;
  if (!s.club_menu.open()) {
    s.club_open = false;
    if (s.app.fmv_player.active()) s.app.fmv_player.close();
  }
}

}  // namespace

void DriveSession::club_menu_press(ClubMenu::Button b) {
  apply_club_menu_action(*this, club_menu.press(b, club_menu_data));
}

bool club_menu_click(DriveSession& s, uint32_t hit_group, int hit_index) {
  if (!s.club_open || !s.club_menu.open()) return false;
  if (hit_group == ui::kHitRow) {
    apply_club_menu_action(s, s.club_menu.click_row(hit_index, s.club_menu_data));
    return true;
  }
  if (hit_group == ui4::kHitButton) {
    apply_club_menu_action(s, s.club_menu.click_button(hit_index, s.club_menu_data));
    return true;
  }
  return false;
}

bool club_menu_hover(DriveSession& s, uint32_t hit_group, int hit_index) {
  if (!s.club_open || !s.club_menu.open() || hit_group != ui::kHitRow || hit_index < 0) return false;
  auto& m = s.club_menu;
  if (m.popup == ClubMenu::Popup::kSelectAction) {
    if (hit_index <= 1 && m.popup_cursor != hit_index) {
      m.popup_cursor = hit_index;
      s.app.audio_host.trigger_ui(audio::UiCue::kMove);
      return true;
    }
    return false;
  }
  if (m.popup != ClubMenu::Popup::kNone) return false;
  bool moved = false;
  switch (m.screen) {
    case ClubMenu::Screen::kAchievements:
      if (hit_index < int(s.club_menu_data.achievements.size()) && m.achievement != hit_index) {
        m.achievement = hit_index;
        moved = true;
      }
      break;
    case ClubMenu::Screen::kDetails:
      if (hit_index < int(m.details_challenges(s.club_menu_data).size()) && m.detail != hit_index) {
        m.detail = hit_index;
        moved = true;
      }
      break;
    case ClubMenu::Screen::kLeaderboard:
      if (hit_index < int(m.leaderboard_rows(s.club_menu_data).size()) && m.leaderboard_row != hit_index) {
        m.leaderboard_row = hit_index;
        moved = true;
      }
      break;
    default:
      break;
  }
  if (moved) s.app.audio_host.trigger_ui(audio::UiCue::kMove);
  return moved;
}

void DriveSession::club_begin_in(int64_t car_id) {
        const auto cit = app.club_data.cars.find(car_id);
        if (cit == app.club_data.cars.end()) return;
        bool have = false;
        for (const auto& c : app.saved.club) have = have || c.car_id == car_id;
        if (!have) {
          drive::SavedClubCar rec;
          rec.car_id = car_id;
          for (const auto& ch : cit->second) {
            rec.challenges.emplace_back(ch.definition_hash, false);
            rec.progress.emplace_back();
          }
          app.saved.club.push_back(std::move(rec));
        }
        // Another garage car: into it (the garage's selection and the drive's
        // car), as the garage's GET IN CAR does.
        if (car_id != club_car && app.have_garage) {
          for (const auto& gc : app.career_garage.cars) {
            if (gc.car_id != car_id) continue;
            app.career_garage.selected = gc.id;
            app.write_career_garage();
            break;
          }
          if (auto bit = app.baked_ids.find(car_id); bit != app.baked_ids.end() && bit->second != app.car) {
            save_now("1000 club");
            app.next_car = bit->second;
            running = false;
            return;
          }
        }
        save_now("1000 club");
        club_check();
}


void DriveSession::rally_entry_press(bool accept) {
        const RallyEntryPopup p = rally_entry;
        rally_entry = RallyEntryPopup::kNone;
        if (p == RallyEntryPopup::kGate || !accept) {
          app.audio_host.trigger_ui(audio::UiCue::kCancel);
          return;
        }
        app.audio_host.trigger_ui(audio::UiCue::kAccept);
        if (p == RallyEntryPopup::kQuit) {
          // Returning to Colorado Free Roam from Horizon Rally (popup copy: rally_text::kQuitMsg).
          app.rally_hub_open = false;
          app.rally_hub_track_layout = false;
          app.rally_world_switch = -1;
          running = false;
          return;
        }
        // The first entry plays Forza_Tone_Rally before the switch; the
        // switch then runs the intro race, the first Autoshow and the hub's
        // tutorial (DriveSave::rally_flow; Q145).
        if (app.saved.rally_flow == 0) {
          app.saved.rally_flow = 1;
          save_now("horizon rally");
          const auto mp = FmvPlayer::resolve_movie(app.game_root_of(), FmvMovieId::kRallyForzaTone, app.state_root);
          if (!mp.empty() && app.fmv_player.open(mp, app.language)) {
            app.audio_host.set_fmv_audio(
                [](void* ctx, float* out, int fr) { return static_cast<FmvPlayer*>(ctx)->read_audio(out, fr); },
                &app.fmv_player);
            rally_enter_after_video = true;
            return;
          }
        }
        rally_enter();
}

void DriveSession::rally_enter() {
        const drive::Vec3 vp = vehicle.position();
        const drive::Vec3 vf = drive::rotate(vehicle.orientation(), {0, 0, 1});
        double gy = vp.y;
        const bool vp_finite = std::isfinite(vp.x) && std::isfinite(vp.y) && std::isfinite(vp.z);
        const bool vp_valid =
            app.colorado_world() && vp_finite &&
            (!host.ground || world::road_ground_height(*host.ground, vp.x, vp.z, vp.y, gy));
        if (vp_valid) {
          app.colorado_return_pos = {vp.x, gy, vp.z};
          app.colorado_return_heading = std::atan2(vf.x, vf.z);
        } else if (app.colorado_world() && std::isfinite(host.start.x) && std::isfinite(host.start.y) &&
                   std::isfinite(host.start.z) &&
                   (!host.ground ||
                    world::road_ground_height(*host.ground, host.start.x, host.start.z, host.start.y, gy))) {
          app.colorado_return_pos = {host.start.x, gy, host.start.z};
          app.colorado_return_heading = host.start_heading;
        } else if (app.have_saved) {
          app.colorado_return_pos = app.saved.position;
          app.colorado_return_heading = app.saved.heading;
        } else {
          app.colorado_return_pos = {world::kSpawnX, world::kSpawnY, world::kSpawnZ};
          app.colorado_return_heading = world::spawn_heading();
        }
        app.has_colorado_return = true;
        app.rally_world_switch = +1;
        running = false;
}

}  // namespace carview
