// DriveSession's side of the first-time career: feeds race::FirstTimeCareer
// (through CampaignDirector) the frame's inputs and applies the commands it
// returns that CampaignAction does not carry (time of day and its lock,
// money, the achievement, the map, cutscene car placement and the cutscene
// areas to stream). Car swaps, teleports, sat-nav, event launches and the
// Autoshow go through apply_campaign_action like the rest of the campaign.
// While the career has the controls (the opening, the festival arrival) the
// engine's AI driver drives the player's car on the sat-nav route.
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>

#include "drive/ai_driver.h"
#include "drive_session.h"
#include "traffic/scripted.h"

namespace carview {

void prime_world_and_place_vehicle_as_authored(DriveSession& s, std::array<double, 3> target_pos,
                                               double target_heading);
void prime_world_at(DriveSession& s, double x, double z);
void preload_world_at_async(DriveSession& s, double x, double z);

namespace {

bool iequal(std::string_view a, std::string_view b) {
  return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [](char x, char y) {
           return std::tolower(static_cast<unsigned char>(x)) == std::tolower(static_cast<unsigned char>(y));
         });
}

// Known first-time-career achievement tokens -> FH1 SPA achievement IDs
// (so unlocking works regardless of SPA display title or language).
uint16_t ftc_achievement_spa_id(std::string_view id) {
  if (iequal(id, "ACHIEVEMENT_WELCOME_TO_HORIZON")) return 155;  // Welcome to Horizon
  if (iequal(id, "ACHIEVEMENT_HORIZON_ROOKIE")) return 175;      // A Wristed Development (Yellow Wristband)
  return 0;
}

// ACHIEVEMENT_HORIZON_ROOKIE -> "horizon rookie": fallback name match.
std::string achievement_name(std::string_view id) {
  constexpr std::string_view kPrefix = "ACHIEVEMENT_";
  if (id.substr(0, kPrefix.size()) == kPrefix) id.remove_prefix(kPrefix.size());
  std::string n(id);
  std::replace(n.begin(), n.end(), '_', ' ');
  return n;
}

bool query_cutscene_ground_snap(const drive::Ground* g, double x, double y_hint, double z, double& out_y) {
  if (!g) return false;
  // Probe tightly from +1.8 m above y_hint first so cars/nodes inside barns
  // (roof ~3.5-4.5 m up) or under the Diner canopy hit the floor instead of
  // snapping onto the roof. Fall back to higher probes when y_hint sits below
  // terrain (e.g. Rally finishline nodes authored below base ground).
  for (const auto [above, depth] :
       std::array<std::pair<double, double>, 3>{{{1.8, 20.0}, {8.0, 40.0}, {35.0, 200.0}}}) {
    drive::Hit h{};
    if (g->raycast({x, y_hint + above, z}, {0, -1, 0}, depth, h) && h.normal.y >= 0.5) {
      out_y = (y_hint + above) - h.distance;
      return true;
    }
  }
  double best_y = y_hint;
  double best_d = 1e30;
  bool best_flat = false;
  for (const double from : {y_hint + 35.0, y_hint + 1000.0}) {
    drive::Hit h{};
    if (!g->raycast({x, from, z}, {0, -1, 0}, 2000.0, h) || h.normal.y < 0.2) continue;
    const double y = from - h.distance;
    const bool flat = h.normal.y >= 0.5;
    const double d = std::abs(y - y_hint);
    if ((flat && !best_flat) || (flat == best_flat && d < best_d)) {
      best_flat = flat;
      best_d = d;
      best_y = y;
    }
  }
  if (best_d >= 1e29) return false;
  out_y = best_y;
  return true;
}

bool query_cutscene_eye_ground(const drive::Ground* g, double x, double eye_y, double z, double& out_y) {
  if (!g) return false;
  // Probe from +0.85 m above the eye first so cameras under barn rafters,
  // Diner canopies, or rock overhangs do not snap onto the ceiling above them.
  // Ignore hits above eye_y + 0.25 m on the close probe; fall back to +3.5 m
  // only when the eye genuinely dipped below ground (no hit downward from +0.85 m).
  drive::Hit close_hit{};
  if (g->raycast({x, eye_y + 0.85, z}, {0, -1, 0}, 4.0, close_hit) && close_hit.normal.y >= 0.5) {
    const double gy = (eye_y + 0.85) - close_hit.distance;
    if (gy <= eye_y + 0.25) {
      out_y = gy;
      return true;
    }
    // Hit was a ceiling/beam above the eye; probe directly below eye_y instead.
    drive::Hit below{};
    if (g->raycast({x, eye_y, z}, {0, -1, 0}, 4.0, below) && below.normal.y >= 0.5) {
      out_y = eye_y - below.distance;
      return true;
    }
    return false;
  }
  drive::Hit deep{};
  if (g->raycast({x, eye_y + 3.5, z}, {0, -1, 0}, 7.0, deep) && deep.normal.y >= 0.5) {
    const double gy = (eye_y + 3.5) - deep.distance;
    if (gy > eye_y && gy <= eye_y + 3.0) {
      out_y = gy;
      return true;
    }
  }
  return false;
}

constexpr double kFtcPi = 3.14159265358979323846;

struct ScriptedCarPreset {
  int64_t car_id;
  const char* media;
  int64_t paint_rgb;  // -1 = model default
};

constexpr ScriptedCarPreset kKnownScriptedCars[] = {
    {1171, "FER_599XX_10", 0xC81018},          // Darius Flynt's Ferrari 599XX
    {1544, "VIP_Viper_13", 0xF2B800},          // Opening Viper
    {1565, "VW_IECorrado_95", 0xDC001F},       // Diner Corrado (FestivalCar_4)
    {309, "VW_Corrado_95", 0xDC001F},          // Player Corrado
    {1399, "FOR_FocusST_12", 0xD89818},        // Diner Focus ST (FestivalCar_0)
    {461, "TOY_SupraRZ_98", 0xA81820},         // Diner Supra RZ (FestivalCar_1)
    {289, "CHE_CamaroSS_69", 0x26486E},        // Diner Camaro SS (FestivalCar_2)
    {375, "MIT_LancerEvoVIGSR_99", 0xEAEAEA},  // Diner Evo VI (FestivalCar_3)
};

constexpr const char* kFallbackScriptedMedia[] = {
    "FOR_FocusST_12",
    "TOY_SupraRZ_98",
    "CHE_CamaroSS_69",
    "MIT_LancerEvoVIGSR_99",
};

std::string resolve_scripted_car_media(const DriveApp& app, int64_t car_id, std::string_view trigger_name,
                                       int64_t& paint_rgb_out) {
  paint_rgb_out = -1;
  for (const auto& p : kKnownScriptedCars) {
    if (p.car_id == car_id) {
      paint_rgb_out = p.paint_rgb;
      // Prefer the exact media name if baked; for VW_IECorrado_95 fall back to VW_Corrado_95 if absent.
      if (car_id == 1565 && !app.baked_ids.count(1565)) {
        if (auto it = app.baked_ids.find(309); it != app.baked_ids.end()) return it->second;
      }
      return p.media;
    }
  }
  if (car_id > 0) {
    if (auto it = app.baked_ids.find(car_id); it != app.baked_ids.end() && !it->second.empty()) return it->second;
    if (app.have_career_catalog) {
      if (const auto* spec = app.career_catalog.find_car(car_id); spec && !spec->media_name.empty())
        return spec->media_name;
    }
  }
  // CarID == -1 placeholders (Skills_Unlock, StreetRaceHub_*): pick deterministically by trigger name.
  size_t h = 0;
  for (char ch : trigger_name) h = h * 31u + size_t(static_cast<unsigned char>(ch));
  return kFallbackScriptedMedia[h % std::size(kFallbackScriptedMedia)];
}

struct FtcScriptedSessionState {
  const DriveSession* owner = nullptr;
  race::FtcStage last_stage = race::FtcStage::kNotStarted;
  const cutscene::Cutscene* last_cutscene = nullptr;
  bool race_rivals_seeded = false;
  double guidance_route_len = -1.0;
  double guidance_dest_x = 0.0;
  double guidance_dest_z = 0.0;
  traffic::ScriptedCars cars;

  void reset(const DriveSession* new_owner) {
    owner = new_owner;
    last_stage = race::FtcStage::kNotStarted;
    last_cutscene = nullptr;
    race_rivals_seeded = false;
    guidance_route_len = -1.0;
    guidance_dest_x = 0.0;
    guidance_dest_z = 0.0;
    cars.clear();
    cars.clear_guidance_route();
  }
};

FtcScriptedSessionState& scripted_state(const DriveSession& s) {
  static FtcScriptedSessionState st;
  if (st.owner != &s) st.reset(&s);
  return st;
}

const traffic::Roads* active_scripted_roads(const DriveSession& s) {
  if (s.app.gps_solver.ready()) return &s.app.gps_solver.roads();
  if (!s.festival_roads.roads().empty()) return &s.festival_roads;
  return nullptr;
}

bool stage_keeps_scripted_cars(race::FtcStage st) {
  return st == race::FtcStage::kControls || st == race::FtcStage::kOpeningCutscene ||
         st == race::FtcStage::kInitialDrive || st == race::FtcStage::kDinerCutscenes ||
         st == race::FtcStage::kRaceToFestival || st == race::FtcStage::kFestivalArrive;
}

void sync_scripted_guidance(FtcScriptedSessionState& st, const DriveSession& s) {
  const auto& route = s.app.gps_nav.route();
  if (!route.valid || route.points.size() < 2) return;
  if (st.guidance_route_len == route.total_length && st.guidance_dest_x == route.dest_x &&
      st.guidance_dest_z == route.dest_z)
    return;
  std::vector<traffic::P3> pts;
  pts.reserve(route.points.size());
  for (const auto& p : route.points) pts.push_back({p.x, p.y, p.z});
  st.cars.set_guidance_route(std::move(pts));
  st.guidance_route_len = route.total_length;
  st.guidance_dest_x = route.dest_x;
  st.guidance_dest_z = route.dest_z;
}

void seed_race_to_festival_rivals(FtcScriptedSessionState& st, DriveSession& s) {
  if (st.race_rivals_seeded) return;
  const traffic::Roads* roads = active_scripted_roads(s);
  const auto& route = s.app.gps_nav.route();
  if (!roads || !route.valid || route.points.size() < 4) return;

  DriveWorldHost* h = &s.host;
  auto gfn = [h](double x, double y_hint, double z, double& out_y) {
    return query_cutscene_ground_snap(h->ground, x, y_hint, z, out_y);
  };

  struct RivalDef {
    const char* name;
    int64_t car_id;
    double dist_ahead_m;
    double speed_mps;
  };
  constexpr RivalDef kRivals[] = {
      {"FestivalRival_0", 1399, 55.0, 35.0},   // Focus ST
      {"FestivalRival_1", 461, 105.0, 37.5},   // Supra RZ
      {"FestivalRival_2", 289, 160.0, 36.0},   // Camaro SS
      {"FestivalRival_3", 375, 220.0, 38.5},   // Lancer Evo VI
  };

  // Walk along the active GPS route to place each rival cleanly on the highway ahead.
  for (const auto& rv : kRivals) {
    double acc = 0.0;
    traffic::P3 pos{route.points[0].x, route.points[0].y, route.points[0].z};
    double heading = 0.0;
    for (size_t i = 0; i + 1 < route.points.size(); ++i) {
      const auto& a = route.points[i];
      const auto& b = route.points[i + 1];
      const double seg = std::hypot(b.x - a.x, b.z - a.z);
      if (acc + seg >= rv.dist_ahead_m && seg > 1e-3) {
        const double f = (rv.dist_ahead_m - acc) / seg;
        pos = {a.x + (b.x - a.x) * f, a.y + (b.y - a.y) * f, a.z + (b.z - a.z) * f};
        heading = std::atan2(b.x - a.x, b.z - a.z);
        break;
      }
      acc += seg;
    }
    int64_t paint_rgb = -1;
    traffic::ScriptedCars::SpawnParams sp{};
    sp.name = rv.name;
    sp.car_id = rv.car_id;
    sp.car_media = resolve_scripted_car_media(s.app, rv.car_id, rv.name, paint_rgb);
    sp.paint_rgb = paint_rgb;
    sp.pos = pos;
    sp.heading_rad = heading;
    sp.snap_to_ground = true;
    st.cars.spawn(sp, gfn);

    traffic::ScriptedCars::ReleaseParams rp{};
    rp.name = rv.name;
    rp.initial_speed_mps = rv.speed_mps;
    rp.despawn_time_s = 0.0;
    st.cars.release(rp, roads, gfn);
  }
  if (!st.cars.empty()) st.race_rivals_seeded = true;
}

}  // namespace

bool cutscene_ground_snap(const drive::Ground* g, double x, double y_hint, double z, double& out_y) {
  return query_cutscene_ground_snap(g, x, y_hint, z, out_y);
}

bool cutscene_eye_ground(const drive::Ground* g, double x, double eye_y, double z, double& out_y) {
  return query_cutscene_eye_ground(g, x, eye_y, z, out_y);
}

const traffic::ScriptedCars* ftc_scripted_cars(const DriveSession& s) {
  auto& st = scripted_state(s);
  if (st.cars.empty()) return nullptr;
  return &st.cars;
}

void publish_ftc_scripted_camera_obbs(const DriveSession& s) {
  const auto* sc = ftc_scripted_cars(s);
  if (!sc || sc->empty()) {
    drive::clear_camera_vehicle_obbs(drive::CameraObstacleSource::kScripted);
    return;
  }
  std::vector<drive::CameraVehicleObb> obbs;
  obbs.reserve(sc->cars().size());
  for (const auto& c : sc->cars()) {
    if (!std::isfinite(c.position.x) || !std::isfinite(c.position.y) || !std::isfinite(c.position.z)) continue;
    const double fx = std::sin(c.heading), fz = std::cos(c.heading);
    const double rx = fz, rz = -fx;
    drive::CameraVehicleObb obb{};
    obb.center = {c.position.x, c.position.y + 0.72, c.position.z};
    obb.axis_x = {rx, 0.0, rz};
    obb.axis_y = {0.0, 1.0, 0.0};
    obb.axis_z = {fx, 0.0, fz};
    obb.half_extents = {0.96, 0.72, 2.25};
    obbs.push_back(obb);
  }
  drive::set_camera_vehicle_obbs(drive::CameraObstacleSource::kScripted, std::move(obbs));
}

void resolve_ftc_scripted_player_collision(DriveSession& s, double dt, bool reset_ghost_active) {
  if (reset_ghost_active || dt <= 0.0) return;
  auto& st = scripted_state(s);
  if (st.cars.empty()) return;
  const drive::Vec3 fp = s.vehicle.position();
  const drive::Vec3 fv = s.vehicle.velocity();
  const auto scol = st.cars.resolve_player_collision({fp.x, fp.y, fp.z}, {fv.x, fv.y, fv.z}, s.vehicle.params().mass, dt);
  if (!scol.hit || scol.impulse_magnitude <= 1.0) return;
  constexpr double kScriptedAngularImpulseScale = 0.18;
  s.vehicle.apply_impulse({scol.contact_point[0], scol.contact_point[1], scol.contact_point[2]},
                          {scol.player_impulse[0], scol.player_impulse[1], scol.player_impulse[2]},
                          kScriptedAngularImpulseScale);
  s.step_car_impact_accum = std::max(s.step_car_impact_accum, scol.impulse_magnitude);
  const double dv_f = scol.impulse_magnitude / std::max(500.0, s.vehicle.params().mass);
  const double rel_f = std::max(scol.closing_speed_mps, dv_f * 2.0);
  if (rel_f > 1.2) {
    audio::CollisionHit hit{};
    hit.rel_speed_mps = float(rel_f);
    hit.pos = {float(scol.contact_point[0]), float(scol.contact_point[1]), float(scol.contact_point[2])};
    hit.is_car_on_car = true;
    hit.surface_hint = 1;
    std::memcpy(hit.surface_name, "Car", 4);
    hit.momentum_diff = float(scol.impulse_magnitude);
    s.app.audio_host.trigger_collision(hit);
    const drive::Vec3 rel{scol.contact_point[0] - fp.x, scol.contact_point[1] - fp.y, scol.contact_point[2] - fp.z};
    const drive::Quat q = s.vehicle.orientation();
    const drive::Quat qinv{-q.x, -q.y, -q.z, q.w};
    const drive::Vec3 loc = drive::rotate(qinv, rel);
    s.car_damage.record_impact(float(loc.x), float(loc.y), float(loc.z), float(dv_f));
    if ((!s.app.bench || s.app.bench_full_fx) && dv_f > 2.2 && s.vehicle.time() - s.host.last_impact_vfx_time > 0.2) {
      s.host.last_impact_vfx_time = s.vehicle.time();
      const double ilen = std::max(1e-4, scol.impulse_magnitude);
      const std::array<float, 3> cpos{float(scol.contact_point[0]), float(scol.contact_point[1]),
                                      float(scol.contact_point[2])};
      const std::array<float, 3> cnrm{float(scol.player_impulse[0] / ilen), 0.15f,
                                      float(scol.player_impulse[2] / ilen)};
      const std::array<float, 3> cvel{float(fv.x), float(fv.y), float(fv.z)};
      s.host.particle_sys.spawn_collision_impact(cpos, cnrm, cvel, float(dv_f), true);
    }
  }
}

void step_ftc_scripted_cars(DriveSession& s, double dt) {
  auto& st = scripted_state(s);
  if (!s.app.campaign.ftc_active() && !s.app.campaign.cutscenes().active()) {
    if (!st.cars.empty()) st.cars.clear();
    drive::clear_camera_vehicle_obbs(drive::CameraObstacleSource::kScripted);
    return;
  }
  if (st.cars.empty()) {
    drive::clear_camera_vehicle_obbs(drive::CameraObstacleSource::kScripted);
    return;
  }
  sync_scripted_guidance(st, s);
  DriveWorldHost* h = &s.host;
  auto gfn = [h](double x, double y_hint, double z, double& out_y) {
    return query_cutscene_ground_snap(h->ground, x, y_hint, z, out_y);
  };
  std::vector<traffic::ScriptedObstacle> obs;
  if (s.traffic) {
    if (const auto* tcars = s.traffic->cars()) {
      obs.reserve(tcars->size());
      for (const auto& tc : *tcars) {
        obs.push_back({tc.position.x, tc.position.z, tc.heading, tc.speed});
      }
    }
  }
  traffic::ScriptedCars::StepOptions opts{};
  const drive::Vec3 vp = s.vehicle.position();
  const drive::Vec3 vf = drive::rotate(s.vehicle.orientation(), {0, 0, 1});
  opts.has_player = true;
  opts.player_pos = {vp.x, vp.y, vp.z};
  opts.player_heading = std::atan2(vf.x, vf.z);
  opts.player_speed = std::abs(s.vehicle.speed());
  opts.obstacles = obs.empty() ? nullptr : obs.data();
  opts.obstacle_count = obs.size();
  st.cars.step(dt, active_scripted_roads(s), gfn, opts);
  publish_ftc_scripted_camera_obbs(s);
}

// The player car's parts a PartSpace cutscene cam can follow, in body axes
// (+X right, +Y up, +Z forward, origin on the ground).
cutscene::CarParts car_parts(const drive::Vehicle& v, const std::array<float, 3>& bmin,
                             const std::array<float, 3>& bmax,
                             const std::array<float, 3>* steering_part_model, float car_lift) {
  const auto& w = v.params().wheel_centres;
  cutscene::CarParts parts = {
      {"wheelLF", {w[0].x, w[0].y, w[0].z}},
      {"wheelRF", {w[1].x, w[1].y, w[1].z}},
      {"wheelLR", {w[2].x, w[2].y, w[2].z}},
      {"wheelRR", {w[3].x, w[3].y, w[3].z}},
  };
  const double front_z = 0.5 * (w[0].z + w[1].z), rear_z = 0.5 * (w[2].z + w[3].z);
  const double wheelbase = std::max(1.5, front_z - rear_z);
  double length = double(bmax[2]) - double(bmin[2]);
  if (!(length > wheelbase + 0.5 && length < 8.0)) length = wheelbase + 1.8;
  const double overhang = 0.5 * (length - wheelbase);
  const double half_track_f = std::max(0.5, 0.5 * std::abs(w[1].x - w[0].x));
  const double half_track_r = std::max(0.5, 0.5 * std::abs(w[3].x - w[2].x));
  const double left = w[0].x < w[1].x ? -1.0 : 1.0;  // the left wheels' side
  const double lamp_y = 0.7;
  parts.push_back({"headlightL", {left * half_track_f, lamp_y, front_z + overhang}});
  parts.push_back({"headlightR", {-left * half_track_f, lamp_y, front_z + overhang}});
  parts.push_back({"taillightL", {left * half_track_r, lamp_y + 0.1, rear_z - overhang}});
  parts.push_back({"taillightR", {-left * half_track_r, lamp_y + 0.1, rear_z - overhang}});
  // Steering wheel (CarPartPositions PartId 9, in model-origin body axes -> lift to ground-origin).
  if (steering_part_model) {
    const auto& sw = *steering_part_model;
    const double mag2 = double(sw[0]) * sw[0] + double(sw[1]) * sw[1] + double(sw[2]) * sw[2];
    if (mag2 > 1e-4) {
      parts.push_back({"steering", {double(sw[0]), double(sw[1]) + double(car_lift), double(sw[2])}});
    } else {
      parts.push_back({"steering", {left * 0.36, 0.88, 0.35}});
    }
  } else {
    parts.push_back({"steering", {left * 0.36, 0.88, 0.35}});
  }
  return parts;
}

cutscene::CarBodyBounds car_body_bounds(const drive::Vehicle& v, const std::array<float, 3>& bmin,
                                        const std::array<float, 3>& bmax, float car_lift) {
  cutscene::CarBodyBounds out{};
  const double bx_span = double(bmax[0]) - double(bmin[0]);
  const double by_span = double(bmax[1]) - double(bmin[1]);
  const double bz_span = double(bmax[2]) - double(bmin[2]);
  if (bx_span > 0.8 && bx_span < 3.5 && by_span > 0.5 && by_span < 3.5 && bz_span > 2.0 && bz_span < 8.0) {
    // Model frame has -Z = body +Z and model origin sits `car_lift` above ground.
    out.min = {double(bmin[0]), std::max(0.05, double(bmin[1]) + double(car_lift)), -double(bmax[2])};
    out.max = {double(bmax[0]), double(bmax[1]) + double(car_lift), -double(bmin[2])};
    out.valid = true;
    return out;
  }
  const auto& sz = v.params().size;
  if (sz.x > 0.8 && sz.y > 0.5 && sz.z > 2.0) {
    out.min = {-0.5 * sz.x, 0.10, -0.5 * sz.z};
    out.max = {0.5 * sz.x, sz.y, 0.5 * sz.z};
    out.valid = true;
  }
  return out;
}

cutscene::Frame vehicle_cutscene_frame(const drive::Vehicle& v) {
  const drive::Vec3 p = v.position();
  const drive::Quat q = v.orientation();
  const drive::Vec3 r = drive::rotate(q, {1, 0, 0});
  const drive::Vec3 u = drive::rotate(q, {0, 1, 0});
  const drive::Vec3 f = drive::rotate(q, {0, 0, 1});
  return cutscene::Frame::from_basis({p.x, p.y, p.z}, {r.x, r.y, r.z}, {u.x, u.y, u.z}, {f.x, f.y, f.z});
}

struct DriveSession::FtcAutopilot {
  drive::RacingLine line;
  std::unique_ptr<drive::AiField> field;
  drive::AiYawGain yaw_gain{};
  drive::AiCapacity cap{};
  bool have_car_model = false;
  double route_length = -1.0, dest_x = 0.0, dest_z = 0.0;
  double last_steer = 0.0;
};

drive::Input DriveSession::ftc_autopilot_input() {
  // In the original flow (first_time_career.xml SetupFestivalDrive), AI player
  // control is disabled before New_Diner_Cutscene_2 and New_Diner_Cutscene_3 so
  // the Viper does not keep driving into the Diner lot while the camera pans.
  if (const auto* cs = app.campaign.cutscenes().current()) {
    if (iequal(cs->name, "New_Diner_Cutscene_2") || iequal(cs->name, "New_Diner_Cutscene_3")) {
      drive::Input stop{};
      stop.brake = 1.0;
      return stop;
    }
  }
  // Drive along the active sat-nav route with full predictive steering +
  // speed-planner braking so Opening_Cutscene, NEW_Diner_Cutscene_1, and
  // Festival_Race_Outro carve corners smoothly without harsh pure-pursuit jerks.
  const auto& route = app.gps_nav.route();
  if (!route.valid || route.points.size() < 2) return drive::Input{};
  if (!ftc_autopilot) ftc_autopilot = std::make_shared<FtcAutopilot>();
  auto& ap = *ftc_autopilot;
  if (!ap.have_car_model) {
    ap.yaw_gain = drive::ai_yaw_gain(vehicle.params());
    ap.cap = drive::ai_capacity(vehicle.params());
    ap.have_car_model = true;
  }
  if (!ap.field || ap.route_length != route.total_length || ap.dest_x != route.dest_x || ap.dest_z != route.dest_z) {
    std::vector<float> x, z;
    x.reserve(route.points.size());
    z.reserve(route.points.size());
    for (const auto& p : route.points) {
      x.push_back(float(p.x));
      z.push_back(float(p.z));
    }
    // Round the sat-nav polyline with 3 Chaikin corner-cutting passes so
    // curvature and planned corner speeds flow smoothly across bends.
    for (int pass = 0; pass < 3 && x.size() >= 3; ++pass) {
      std::vector<float> sx{x.front()}, sz{z.front()};
      sx.reserve(x.size() * 2);
      sz.reserve(z.size() * 2);
      for (size_t i = 0; i + 1 < x.size(); ++i) {
        sx.push_back(0.75f * x[i] + 0.25f * x[i + 1]);
        sz.push_back(0.75f * z[i] + 0.25f * z[i + 1]);
        sx.push_back(0.25f * x[i] + 0.75f * x[i + 1]);
        sz.push_back(0.25f * z[i] + 0.75f * z[i + 1]);
      }
      sx.push_back(x.back());
      sz.push_back(z.back());
      x = std::move(sx);
      z = std::move(sz);
    }
    ap.field.reset();
    const double max_v = 100.0 * cutscene::kMphToMps;
    ap.line = drive::RacingLine::from_points(x, z, 7.2, 4.5, 6.5, max_v);
    if (ap.line.size() < 2) return drive::Input{};
    ap.line.y.resize(ap.line.size(), float(vehicle.position().y));
    ap.line.room_left.assign(ap.line.size(), 4.2f);
    ap.line.room_right.assign(ap.line.size(), 4.2f);
    if (host.ground) {
      double prev_y = vehicle.position().y;
      for (size_t i = 0; i < ap.line.size(); ++i) {
        double gy = prev_y;
        if (query_cutscene_ground_snap(host.ground, double(ap.line.x[i]), prev_y, double(ap.line.z[i]), gy)) {
          ap.line.y[i] = float(gy);
          prev_y = gy;
        } else {
          ap.line.y[i] = float(prev_y);
        }
      }
    }
    ap.line.plan_geometry();
    drive::AiField::Options aopt{};
    aopt.controller = true;
    aopt.slip_rule = true;
    aopt.title_pedals = true;
    aopt.max_speed = float(max_v);
    ap.field = std::make_unique<drive::AiField>(ap.line, size_t(1), aopt);
    ap.field->set_yaw_gain(0, ap.yaw_gain);
    ap.field->set_planner(0, &ap.cap, 0.85f, 0.90f);
    const drive::Vec3 p = vehicle.position();
    ap.field->place_near(0, p.x, p.z, 0.0, ap.line.length());
    ap.route_length = route.total_length;
    ap.dest_x = route.dest_x;
    ap.dest_z = route.dest_z;
  }
  const drive::AiCarState st = drive::ai_state(vehicle);
  drive::Input in;
  ap.field->drive(std::span<const drive::AiCarState>(&st, 1), std::span<drive::Input>(&in, 1));
  // Smooth steering transitions across route-leg refreshes so the wheels never twitch.
  const double max_ds = 2.6 * drive::Vehicle::kStep;
  in.steer = std::clamp(ap.last_steer + std::clamp(in.steer - ap.last_steer, -max_ds, max_ds), -1.0, 1.0);
  ap.last_steer = in.steer;
  // Near the route's end the car slows cleanly to a stop.
  if (ap.field->progress(0) > ap.line.length() - 18.0) {
    in.throttle = 0.0;
    in.brake = std::max(in.brake, 0.65);
  }
  return in;
}

void DriveSession::feed_first_time_career() {
  auto& c = app.campaign;
  if (!c.ftc_active() && !c.tutor().active()) return;
  if (app.have_career_catalog) c.set_career_catalog(&app.career_catalog);
  // The sign-up ticket's time up: the career launches the event.
  if (ftc_ticket_at >= 0.0) {
    const double shown = vehicle.time() - ftc_ticket_at;
    if (!ftc_ticket_signed && shown >= kFtcTicketSeconds) {
      c.ftc_sign_up();
      ftc_ticket_signed = true;
    } else if (ftc_ticket_signed && shown >= kFtcTicketSeconds + 10.0) {
      ftc_ticket_at = -1.0;  // the launch did not happen: drop the ticket
    }
  }
  CampaignDirector::FtcFrameInput in;
  const drive::Vec3 vp = vehicle.position();
  in.player_pos = {vp.x, vp.y, vp.z};
  in.throttle = ftc_throttle;
  in.screen_open = map_open || ftc_open_map_pending || autoshow.is_open() || app.pending_autoshow_open;
  in.loading = loading_screen.active() || host.showroom.has_pending_world();
  in.racing = app.race != nullptr;
  // The driving tutor's inputs.
  in.speed_mps = std::abs(vehicle.speed());
  in.impact = host.last_impact_vfx_time > ftc_last_impact_seen + 1e-9;
  ftc_last_impact_seen = host.last_impact_vfx_time;
  in.rewind_available = rewind_buf.can_trigger();
  in.rewind_pressed = rewind_buf.active();
  in.ebrake_pressed = ftc_handbrake;
  ftc_handbrake = false;
  const auto& g = app.gps_nav.guidance();
  using traffic::GpsTurnKind;
  in.turn_ahead = g.active && (g.next_turn == GpsTurnKind::kLeft || g.next_turn == GpsTurnKind::kSharpLeft ||
                               g.next_turn == GpsTurnKind::kRight || g.next_turn == GpsTurnKind::kSharpRight);
  in.turn_distance_m = g.dist_to_turn_m;
  c.set_ftc_frame_input(in);
}

void DriveSession::apply_first_time_career() {
  auto& c = app.campaign;
  // The cutscene areas to stream before they play. Not while the player
  // drives: recentring the world away from the car would drop the road under
  // it (the cutscene's own placement primes its area as it starts). Advisory
  // preloads run asynchronously so movies, loading screens, and lead-in cuts
  // never stall the main thread.
  for (const auto& at : c.take_cutscene_preloads()) {
    if (c.ftc_active() && c.ftc().controls_enabled()) continue;
    preload_world_at_async(*this, at[0], at[2]);
  }
  if (!c.cutscenes().active() && c.ftc_active() && c.ftc().controls_enabled() && host.streamer) {
    host.streamer->clear_preload();
  }
  if (c.cutscenes().active()) {
    DriveWorldHost* h = &host;
    c.cutscenes().set_ground_query([h](double x, double y_hint, double z, double& out_y) {
      return query_cutscene_ground_snap(h->ground, x, y_hint, z, out_y);
    });
    c.cutscenes().set_eye_clearance_query([h](double x, double eye_y, double z, double& out_y) {
      return query_cutscene_eye_ground(h->ground, x, eye_y, z, out_y);
    });
    c.cutscenes().set_car_body_offset_y(double(info.lift));
    c.cutscenes().set_car_parts(car_parts(vehicle, host.showroom.bounds_min(), host.showroom.bounds_max(),
                                          &info.part_positions[9], info.lift));
    c.cutscenes().set_car_body_bounds(
        car_body_bounds(vehicle, host.showroom.bounds_min(), host.showroom.bounds_max(), info.lift));
    c.cutscenes().set_right_hand_drive(info.part_positions[9][0] > 0.05f);
    // New_Diner_Cutscene_2 has TargetName="" cams (Cam[2], Cam[3]) intended to
    // frame the Corrado (FestivalCar_4) at the Diner before the player's
    // Viper is swapped to the Corrado. Track its live scripted pose when spawned.
    if (const auto* cs = c.cutscenes().current(); cs && iequal(cs->name, "New_Diner_Cutscene_2")) {
      std::optional<cutscene::Frame> hero_frame;
      if (const auto* live_corrado = scripted_state(*this).cars.find("FestivalCar_4")) {
        hero_frame = cutscene::Frame{{live_corrado->position.x, live_corrado->position.y, live_corrado->position.z},
                                     live_corrado->heading * 180.0 / kFtcPi};
      } else {
        for (const auto& ev : cs->events) {
          if (ev.type == cutscene::EventType::kCar && iequal(ev.name, "FestivalCar_4")) {
            cutscene::Frame f{ev.position(), ev.rotation_deg()};
            double gy = f.origin[1];
            if (query_cutscene_ground_snap(host.ground, f.origin[0], f.origin[1], f.origin[2], gy)) f.origin[1] = gy;
            hero_frame = f;
            break;
          }
        }
      }
      c.cutscenes().set_car_frame_override(hero_frame);
    } else {
      c.cutscenes().set_car_frame_override(std::nullopt);
    }
  }
  // Handle barn discovery world swaps, HUD banner trigger, and post-outro exit
  // here (runs every frame even while sim_paused during the cutscene).
  if (c.take_barn_reveal_done() && host.free_roam) {
    host.free_roam->set_barn_cutscene_reveal(-1);
    if (host.free_roam->hidden() != host.hidden_sent) {
      host.hidden_sent = host.free_roam->hidden();
      host.world_gather_options.hidden = host.hidden_sent;
      if (host.streamer) host.streamer->set_hidden(host.hidden_sent);
    }
  }
  if (c.take_barn_find_hud_trigger()) {
    const double now_s = double(SDL_GetTicksNS()) * 1e-9;
    barn_hud_banner_start_s = now_s;
    barn_hud_banner_until_s = now_s + 10.0;
  }
  if (c.take_barn_discovery_finished()) {
    if (barn_traffic_suppressed) {
      if (traffic) traffic->set_civilian(true);
      barn_traffic_suppressed = false;
    }
    rewind_buf.reset_history(vehicle.time());
    if (have_rig) rig.restart();
    achievements.unlock(192);  // Barn This Way
    save_due = true;
  }
  std::array<double, 3> pos{};
  double heading = 0.0, speed = 0.0;
  if (c.take_place_car(pos, heading, speed)) {
    // A cutscene's PlacePlayerCar: the car where the cutscene authors it
    // (x/z and heading kept, dropped onto the surface there), moving at its
    // initial speed along its heading.
    prime_world_and_place_vehicle_as_authored(*this, pos, heading);
    if (speed > 0.0) {
      const drive::Vec3 f = drive::rotate(vehicle.orientation(), {0, 0, 1});
      vehicle.set_velocity({f.x * speed, f.y * speed, f.z * speed}, {0, 0, 0});
    }
    ftc_autopilot.reset();
  }
  {
    const drive::Vec3 vp = vehicle.position();
    const drive::Vec3 vf = drive::rotate(vehicle.orientation(), {0, 0, 1});
    if (c.take_stream_anchor({vp.x, vp.y, vp.z}, std::atan2(vf.x, vf.z), pos, heading))
      prime_world_at(*this, pos[0], pos[2]);
  }
  {
    auto& st = scripted_state(*this);
    const cutscene::Cutscene* cur_cs = c.cutscenes().current();
    const bool ftc_on = c.ftc_active();
    const race::FtcStage cur_stage = ftc_on ? c.ftc().stage() : race::FtcStage::kNotStarted;

    // Lifecycle cleanup: never leak scripted cutscene cars into normal free roam
    // or past the opening / diner / Race to Festival sequence.
    if (!ftc_on && !cur_cs) {
      if (!st.cars.empty()) st.cars.clear();
    } else if (ftc_on && cur_stage != st.last_stage) {
      if (!stage_keeps_scripted_cars(cur_stage) && !cur_cs) {
        st.cars.clear();
      } else if (cur_stage == race::FtcStage::kRaceToFestival) {
        // Player is now in the Corrado at the Diner: drop the parked prop Corrado.
        st.cars.erase("FestivalCar_4");
      }
      st.last_stage = cur_stage;
    }

    if (cur_cs != st.last_cutscene) {
      if (cur_cs) {
        if (iequal(cur_cs->name, "NEW_Diner_Cutscene_1")) {
          st.cars.clear();
          // Q279: asynchronously prime New_Diner_Cutscene_2 (422 m down the highway,
          // still well inside the 750 m collision radius of NEW_Diner_Cutscene_1)
          // while the 6.7 s approach shot plays so the cut lands without a stall.
          if (const auto* next_cs = c.cutscenes().library().find("New_Diner_Cutscene_2")) {
            for (const auto& ev : next_cs->events) {
              if (ev.type == cutscene::EventType::kPlacePlayerCar || ev.type == cutscene::EventType::kCameraNode) {
                const auto at = ev.position();
                preload_world_at_async(*this, at[0], at[2]);
                break;
              }
            }
          }
        } else if (iequal(cur_cs->name, "New_Diner_Cutscene_2")) {
          st.cars.clear();
        } else if (iequal(cur_cs->name, "New_Diner_Cutscene_3")) {
          // PlacePlayerCar_0 puts the player at FestivalCar_4's exact Diner spot.
          st.cars.erase("FestivalCar_4");
        }
      }
      st.last_cutscene = cur_cs;
    }

    sync_scripted_guidance(st, *this);
    DriveWorldHost* h = &host;
    auto gfn = [h](double x, double y_hint, double z, double& out_y) {
      return query_cutscene_ground_snap(h->ground, x, y_hint, z, out_y);
    };
    const traffic::Roads* roads = active_scripted_roads(*this);

    for (const auto& car : c.take_cutscene_cars()) {
      // Look up the triggering XML event for snapToGround / samePositionAsPlace / despawnTime.
      const cutscene::Event* src_ev = nullptr;
      if (cur_cs) {
        for (const auto& ev : cur_cs->events) {
          if (car.release && ev.type == cutscene::EventType::kReleaseCar &&
              (iequal(ev.attr("carName", ev.name), car.name) || iequal(ev.name, car.name))) {
            src_ev = &ev;
            break;
          }
          if (!car.release && ev.type == cutscene::EventType::kCar && iequal(ev.name, car.name)) {
            src_ev = &ev;
            break;
          }
        }
      }
      if (car.release) {
        traffic::ScriptedCars::ReleaseParams rp{};
        rp.name = car.name;
        rp.initial_speed_mps = car.speed_mps;
        rp.use_release_pose = car.use_release_pose;
        rp.pos = {car.pos[0], car.pos[1], car.pos[2]};
        rp.heading_rad = car.heading_rad;
        rp.snap_to_ground = car.snap_to_ground;
        rp.despawn_time_s = car.despawn_time_s;
        if (src_ev && !rp.use_release_pose) {
          rp.use_release_pose = src_ev->number("samePositionAsPlace", 1.0) == 0.0 && src_ev->has("x");
          if (rp.use_release_pose) {
            const auto ep = src_ev->position();
            rp.pos = {ep[0], ep[1], ep[2]};
            rp.heading_rad = src_ev->rotation_deg() * kFtcPi / 180.0;
            rp.snap_to_ground = src_ev->number("snapToGround") != 0.0;
          }
          if (rp.despawn_time_s <= 0.0) rp.despawn_time_s = src_ev->number("despawnTime");
        }
        const bool ok = st.cars.release(rp, roads, gfn);
        std::printf("cutscene: release %s -> %s at %.1f m/s%s\n", car.name.c_str(),
                    traffic::ScriptedCars::canonical_name(car.name).c_str(), car.speed_mps,
                    ok ? "" : " (not spawned)");
      } else {
        // NEW_Diner_Cutscene_1 places the player's own yellow Viper via
        // PlacePlayerCar; skip spawning a duplicate scripted Viper alongside it.
        if (cur_cs && iequal(cur_cs->name, "NEW_Diner_Cutscene_1") &&
            car.car_id == race::FirstTimeCareer::kViperCarId &&
            iequal(app.car, race::FirstTimeCareer::kViperMedia)) {
          continue;
        }
        int64_t paint_rgb = -1;
        traffic::ScriptedCars::SpawnParams sp{};
        sp.name = car.name;
        sp.car_id = car.car_id;
        sp.car_media = resolve_scripted_car_media(app, car.car_id, car.name, paint_rgb);
        sp.paint_rgb = paint_rgb;
        sp.pos = {car.pos[0], car.pos[1], car.pos[2]};
        sp.heading_rad = car.heading_rad;
        sp.snap_to_ground = car.snap_to_ground || (src_ev && src_ev->number("snapToGround") != 0.0);
        // Darius Flynt's 599XX in Opening_Cutscene leads the player all the way to the Diner.
        sp.pace_ahead = cur_cs && iequal(cur_cs->name, "Opening_Cutscene") && car.car_id == 1171;
        st.cars.spawn(sp, gfn);
        std::printf("cutscene: spawned %s (%s, CarID %lld) at (%.1f, %.1f, %.1f)\n", sp.name.c_str(),
                    sp.car_media.c_str(), (long long)car.car_id, car.pos[0], car.pos[1], car.pos[2]);
      }
    }

    if (ftc_on && cur_stage == race::FtcStage::kRaceToFestival && !cur_cs && st.cars.cars().size() < 2) {
      seed_race_to_festival_rivals(st, *this);
    }
  }
  for (const auto& cmd : c.take_ftc_commands()) {
    if (cmd.set_time_of_day) {
      // A set time ends any request still running toward another.
      app.tod_clock.transition = false;
      app.tod_clock.rate_override = false;
      app.tod_clock.tod_sec = std::fmod(std::max(0.0, cmd.time_of_day_s), 86400.0);
      if (traffic) traffic->set_hour(app.tod_clock.hour());
    }
    if (cmd.set_time_locked) app.tod_clock.paused = cmd.time_locked;
    if (cmd.request_time_of_day) {
      // A time-of-day zone: the clock runs on to the zone's time and holds.
      const race::FtcTodRequest r =
          race::ftc_tod_request(app.tod_clock.tod_sec, cmd.tod_request_target_s, cmd.tod_request_duration_s);
      if (r.rate > 0.0) app.tod_clock.request(r.target_s, r.rate);
    }
    if (cmd.set_civilian_traffic && traffic) traffic->set_civilian(cmd.civilian_traffic);
    if (cmd.give_money) app.career.credits += cmd.give_money;
    if (!cmd.achievement.empty()) {
      // Resolve known FTC tokens by SPA ID first, then fall back to name match.
      bool found = false;
      if (const uint16_t spa_id = ftc_achievement_spa_id(cmd.achievement); spa_id != 0 && achievements.find(spa_id)) {
        achievements.unlock(spa_id);
        found = true;
      }
      if (!found) {
        const std::string want = achievement_name(cmd.achievement);
        for (uint16_t id = 1; id < 512 && !found; ++id) {
          const auto* e = achievements.find(id);
          if (e && iequal(e->name, want)) {
            achievements.unlock(id);
            found = true;
          }
        }
        if (!found) std::fprintf(stderr, "carview: first-time career: no achievement \"%s\"\n", want.c_str());
      }
    }
    if (cmd.show_loading && !app.headless && host.showroom.has_pending_world()) {
      loading_screen.load_definitions(app.game_root_of(), "freeroam", app.state_root);
      loading_screen.start({});
      loading_min_until = 0.0;
    }
    if (cmd.open_map) ftc_open_map_pending = true;
    if (cmd.place_car || cmd.swap_car) ftc_autopilot.reset();
    // show_map_hint: drawn by FirstTimeCareerUi from the career's state.
  }
  // The career's map opens once nothing is over it: after the heats the
  // stage moves on at the award, under the race's reward pages, and the
  // original shows the rewards, a loading tip, then the map (first30e r10).
  // The race's way back to free roam restarts the session, so the
  // showcase's map is also opened whenever its lock is on and it is not up
  // (that covers a resume at the showcase too).
  if (ftc_open_map_pending && (!c.ftc_active() || !c.ftc().map_locked())) {
    ftc_open_map_pending = false;
  }
  const bool showcase_map = c.ftc_active() && c.ftc().stage() == race::FtcStage::kShowcase && c.ftc().map_locked();
  if ((ftc_open_map_pending || showcase_map) && c.ftc_active() && c.ftc().map_locked() && !app.race &&
      !app.fmv_player.active() && !loading_screen.active() && !host.showroom.has_pending_world() && !app.show_title) {
    ftc_open_map_pending = false;
    if (!map_open) open_map();
  }
  // If FTC enters a cutscene (Radio_Unlock, Skills_Unlock, Wristband_Intro, etc.)
  // while the map is somehow still open, close the map cleanly so it never
  // locks over the cutscene or subsequent free roam.
  if (c.ftc_active() && c.cutscenes().active() && map_open) {
    close_map();
  }
}

}  // namespace carview
