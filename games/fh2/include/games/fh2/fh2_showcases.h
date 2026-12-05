// FH2-24: Forza Horizon 2's 5 iconic Showcase Events driven by real disc .fcx/.fcr
// recordings (with deterministic spline fallback) plus animated festival banner props.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "shift/vfs/vfs.h"

namespace shift::games::fh2 {

struct Fh2ShowcaseWaypoint {
  double time_s = 0.0;
  std::array<float, 3> pos{};
  float yaw_rad = 0.0f;
  float pitch_rad = 0.0f;
  float roll_rad = 0.0f;
  float speed_mps = 0.0f;
};

struct Fh2ShowcaseEventDef {
  int id = 0;
  std::string slug;
  std::string title;
  std::string rival_vehicle;
  std::string hub;
  std::string recording_vpath;
  std::array<float, 3> start_pos{};
  float start_heading_rad = 0.0f;
  float rival_scale = 1.0f;
  uint64_t reward_cr = 35000;
  uint32_t reward_xp = 3200;
};

// Returns the 5 canonical Forza Horizon 2 Showcase Events:
//   0: train        - Steam Train Showcase (Flying Scotsman / Steam Express, Castelletto)
//   1: jets         - Aerobatic Jet Team Showcase (Frecce Tricolori Jet Team, Nice / Airport)
//   2: airship      - Horizon Airship Showcase (Horizon Blimp / Dirigible, Sisteron)
//   3: cargo_plane  - Cargo Plane Showcase (C-130 Cargo Plane, Montellino)
//   4: steam_boat   - Jet-Fighter / Coastal Showcase (Red Arrows / Coastal Finale, San Giovanni)
const std::vector<Fh2ShowcaseEventDef>& canonical_fh2_showcases();

// Parses a real FH2 .fcx or .fcr showcase recording (big-endian v2 telemetry frames)
// into interpolated showcase waypoints with derived heading, pitch, roll, and speed.
bool parse_showcase_recording(std::span<const uint8_t> bytes, std::vector<Fh2ShowcaseWaypoint>& out,
                              std::string* error = nullptr);

// Smoothly samples a sorted waypoint sequence at `time_s` (clamped to [front, back]).
Fh2ShowcaseWaypoint sample_showcase_waypoints(std::span<const Fh2ShowcaseWaypoint> waypoints, double time_s);

class Fh2ShowcaseDirector {
 public:
  Fh2ShowcaseDirector();

  const std::vector<Fh2ShowcaseEventDef>& events() const { return events_; }
  const Fh2ShowcaseEventDef* active_event() const;

  // Discovers real .fcx/.fcr recordings from VFS and pairs them with the 5 showcase events.
  // Returns the number of showcase events paired with a parsed VFS recording (0..5).
  size_t load_from_vfs(const shift::vfs::VirtualFileSystem& vfs);

  // Starts a showcase by 0-based index / id (0..4). If `anchor_pos` is provided, the
  // showcase trajectory is anchored at `*anchor_pos` rotated by `anchor_heading_rad`.
  bool start_showcase(int index_or_id, const std::array<float, 3>* anchor_pos = nullptr,
                      float anchor_heading_rad = 0.0f);

  // Starts a showcase by slug ("train", "jets", "airship", "cargo_plane", "steam_boat"),
  // numeric string ("0".."4" or "1".."5"), hub name, or partial title/rival match.
  bool start_showcase_by_name(std::string_view name, const std::array<float, 3>* anchor_pos = nullptr,
                              float anchor_heading_rad = 0.0f);

  void step(double dt_sec, const std::array<float, 3>& player_pos);

  // Smooth interpolated live 3D pose of the showcase rival vehicle.
  Fh2ShowcaseWaypoint rival_pose() const;
  std::string hud_banner() const;

  bool active() const { return active_; }
  bool finished() const { return finished_; }
  bool player_won() const { return player_won_; }
  float progress_01() const;
  bool using_real_recording() const { return using_real_recording_; }

  double elapsed_sec() const { return elapsed_s_; }
  double duration_sec() const { return duration_s_; }
  std::array<float, 3> finish_pos() const;
  const std::vector<Fh2ShowcaseWaypoint>& active_waypoints() const { return active_track_; }
  size_t discovered_vfs_recordings() const { return discovered_recordings_.size(); }
  const std::vector<std::string>& discovered_recording_paths() const { return discovered_recordings_; }

  void reset();

 private:
  std::vector<Fh2ShowcaseEventDef> events_;
  std::vector<std::vector<Fh2ShowcaseWaypoint>> vfs_tracks_;
  std::vector<std::string> paired_vpaths_;
  std::vector<std::string> discovered_recordings_;

  int active_index_ = -1;
  bool active_ = false;
  bool finished_ = false;
  bool player_won_ = false;
  bool using_real_recording_ = false;
  double elapsed_s_ = 0.0;
  double duration_s_ = 0.0;
  float finish_radius_m_ = 35.0f;
  std::vector<Fh2ShowcaseWaypoint> active_track_;
};

// Animated festival banner / stage prop pose generator for Horizon hubs and showcase arenas.
struct FestivalBannerPose {
  std::array<float, 3> position{};
  float yaw_rad = 0.0f;
  float sway_rad = 0.0f;
  float height_m = 4.5f;
  uint8_t style = 0;
};

std::vector<FestivalBannerPose> build_festival_banners(const std::array<float, 3>& hub_center, float heading_rad,
                                                       float time_sec, size_t count = 8);

}  // namespace shift::games::fh2
