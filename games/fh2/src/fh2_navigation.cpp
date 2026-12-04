#include "games/fh2/fh2_navigation.h"

#include <array>
#include <cmath>
#include <string_view>

namespace shift::games::fh2 {
namespace {

std::string read_tunable_member(const shift::vfs::VirtualFileSystem& vfs,
                                const shift::vfs::StreamingZipArchive* zip, std::string_view basename) {
  std::vector<uint8_t> bytes;
  if (zip && zip->is_open()) {
    std::string member;
    if (zip->find_by_basename(basename, member) && zip->read_member(member, bytes)) {
      return std::string(bytes.begin(), bytes.end());
    }
  }
  const std::string loose = "media/gametunablesettings/" + std::string(basename);
  if (vfs.read_file(loose, bytes)) {
    return std::string(bytes.begin(), bytes.end());
  }
  return {};
}

}  // namespace

bool Fh2NavigationSystem::load_from_vfs(const shift::vfs::VirtualFileSystem& vfs, uint64_t seed, std::string* error) {
  static constexpr std::array<std::string_view, 6> kNavPaths = {
      "media/tracks/anthem/anthem.nav",
      "media/navigation/anthem.nav",
      "media/tracks/anthem/ribbon_00/anthem.nav",
      "tracks/anthem/anthem.nav",
      "navigation/anthem.nav",
      "anthem.nav",
  };
  std::vector<uint8_t> nav_bytes;
  bool found_nav = false;
  for (std::string_view p : kNavPaths) {
    if (vfs.read_file(p, nav_bytes) && !nav_bytes.empty()) {
      found_nav = true;
      break;
    }
  }
  if (!found_nav) {
    if (error) *error = "fh2_navigation: anthem.nav not found in VFS";
    return false;
  }

  traffic::NavMap parsed_nav;
  if (!traffic::parse_nav(nav_bytes, parsed_nav, error)) {
    return false;
  }

  traffic::TrafficConfig cfg;
  loaded_tunables_ = false;
  shift::vfs::StreamingZipArchive zip;
  const bool has_zip = zip.open(vfs, "media/gametunablesettings.zip", nullptr) ||
                       zip.open(vfs, "gametunablesettings.zip", nullptr);
  const std::string ai_xml = read_tunable_member(vfs, has_zip ? &zip : nullptr, "AIOpenWorld.xml");
  const std::string reg_xml = read_tunable_member(vfs, has_zip ? &zip : nullptr, "GlobalRegistry.xml");
  if (!ai_xml.empty() || !reg_xml.empty()) {
    if (traffic::parse_traffic_config(ai_xml, reg_xml, cfg, nullptr, false)) {
      loaded_tunables_ = true;
    }
  }

  return init_from_nav(std::move(parsed_nav), std::move(cfg), seed);
}

bool Fh2NavigationSystem::init_from_nav(traffic::NavMap nav, traffic::TrafficConfig cfg, uint64_t seed) {
  ready_ = false;
  population_.reset();
  drivatars_.reset();
  gps_nav_.clear();
  gps_nav_.set_solver(nullptr);

  nav_ = std::move(nav);
  config_ = std::move(cfg);
  ensure_default_config();

  roads_.build(nav_);
  gps_solver_.build(nav_);
  gps_nav_.set_solver(&gps_solver_);

  population_ = std::make_unique<traffic::Population>(roads_, config_, seed);
  population_->set_hour(14.0);

  drivatars_ = std::make_unique<freeroam::FestivalManager>(nav_, roads_, config_, seed ^ 0x9E3779B97F4A7C15ULL);
  drivatars_->set_roster(make_european_drivatar_roster());
  drivatars_->set_hour(14.0);
  drivatars_->set_challenges_enabled(true);

  ready_ = !roads_.roads().empty();
  return ready_;
}

void Fh2NavigationSystem::ensure_default_config() {
  if (config_.models.empty()) {
    config_.models = {
        {1001, 0, false, false},
        {1002, 0, false, false},
        {1003, 0, false, false},
        {1004, 0, false, false},
    };
  }
  if (config_.traffic.empty()) {
    for (int id = 1; id <= 5; ++id) {
      traffic::DensityEntry e;
      e.id = id;
      e.min = 0.6;
      e.max = 1.4;
      e.speed_mph = 40.0 + static_cast<double>(id * 5);
      e.away_chance = 0.55;
      config_.traffic[id] = e;
    }
  }
  if (config_.festival.empty()) {
    for (int id = 1; id <= 5; ++id) {
      traffic::DensityEntry e;
      e.id = id;
      e.min = 0.4;
      e.max = 1.0;
      e.speed_mph = 55.0 + static_cast<double>(id * 5);
      e.away_chance = 0.60;
      config_.festival[id] = e;
    }
  }
}

std::vector<freeroam::FestivalRacerSpec> Fh2NavigationSystem::make_european_drivatar_roster() const {
  return {
      {2001, "LAM_Huracan_14", "Luca Rossi", "S1", 865, 1422.0},
      {2002, "FER_458Italia_09", "Camille Laurent", "S1", 850, 1485.0},
      {2003, "AUD_R8V10Plus_13", "Matteo Conti", "S1", 840, 1595.0},
      {2004, "BMW_M4_14", "Sophie Moreau", "A", 760, 1572.0},
      {2005, "ALF_4C_14", "Marco Bianchi", "A", 745, 1050.0},
      {2006, "REN_MeganeRS250_10", "Julien Fabre", "B", 640, 1387.0},
  };
}

void Fh2NavigationSystem::set_hour(double hour) {
  if (population_) population_->set_hour(hour);
  if (drivatars_) drivatars_->set_hour(hour);
}

traffic::GpsPromptEvent Fh2NavigationSystem::set_gps_destination(double dest_x, double dest_z,
                                                                 traffic::GpsDestKind kind, const std::string& label,
                                                                 double car_x, double car_z) {
  if (!ready_) return {};
  return gps_nav_.set_destination(dest_x, dest_z, kind, label, car_x, car_z);
}

void Fh2NavigationSystem::clear_gps() { gps_nav_.clear(); }

uint32_t Fh2NavigationSystem::spawn_drivatar_ahead(const traffic::P3& player_pos, double player_heading,
                                                   double distance_m) {
  if (!drivatars_) return 0;
  return drivatars_->spawn_ahead(player_pos, player_heading, distance_m);
}

bool Fh2NavigationSystem::start_head_to_head(const traffic::P3& player_pos, double player_heading, double time_s,
                                             uint32_t car_id) {
  if (!drivatars_) return false;
  return drivatars_->start_head_to_head(player_pos, player_heading, time_s, car_id);
}

void Fh2NavigationSystem::cancel_head_to_head() {
  if (drivatars_) drivatars_->cancel_head_to_head();
}

Fh2NavigationStepResult Fh2NavigationSystem::step(double dt, double time_s, const traffic::P3& player_pos,
                                                  const traffic::P3& player_vel, double player_heading,
                                                  double player_speed, int player_pi) {
  Fh2NavigationStepResult res{};
  if (!ready_) return res;

  if (population_) {
    population_->step(dt, player_pos, player_vel, player_heading);
    // Keep European right-hand lane alignment (+2.2 m right of centreline on single-lane roads).
    for (auto& car : population_->cars()) {
      if (car.lane_index == 0 && car.target_lateral < 0.0) {
        car.target_lateral = kEuropeanRightLaneOffsetM;
      }
    }
    res.active_traffic_cars = population_->cars().size();
  }

  if (gps_nav_.active()) {
    res.gps_prompt = gps_nav_.update(player_pos.x, player_pos.z, player_heading, std::fabs(player_speed), dt);
  }

  if (drivatars_) {
    drivatars_->set_player_pi(player_pi);
    freeroam::HeadToHeadResult h2h_out{};
    const std::vector<traffic::Car>* traffic_ptr = population_ ? &population_->cars() : nullptr;
    if (drivatars_->step(dt, time_s, player_pos, player_heading, std::fabs(player_speed), &h2h_out, traffic_ptr)) {
      res.h2h_finished = true;
      res.h2h_result = std::move(h2h_out);
    }
    res.active_drivatars = drivatars_->cars().size();
  }

  return res;
}

}  // namespace shift::games::fh2
