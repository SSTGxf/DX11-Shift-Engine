#include "games/fh2/fh2_showcases.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <unordered_map>

#include "fh1data/car_recording.h"

namespace shift::games::fh2 {
namespace {

constexpr float kPi = 3.14159265358979323846f;
constexpr float kTwoPi = 6.28318530717958647692f;

std::string lower_ascii(std::string_view s) {
  std::string out(s);
  for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return out;
}

bool ends_with_ci(std::string_view s, std::string_view suffix) {
  if (s.size() < suffix.size()) return false;
  for (size_t i = 0; i < suffix.size(); ++i) {
    const unsigned char a = static_cast<unsigned char>(s[s.size() - suffix.size() + i]);
    const unsigned char b = static_cast<unsigned char>(suffix[i]);
    if (std::tolower(a) != std::tolower(b)) return false;
  }
  return true;
}

uint16_t rd_u16_be(const uint8_t* p) { return static_cast<uint16_t>((uint16_t(p[0]) << 8) | uint16_t(p[1])); }
int16_t rd_i16_be(const uint8_t* p) { return static_cast<int16_t>(rd_u16_be(p)); }
uint32_t rd_u32_be(const uint8_t* p) {
  return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | uint32_t(p[3]);
}
float rd_f32_be(const uint8_t* p) {
  const uint32_t u = rd_u32_be(p);
  float f = 0.0f;
  std::memcpy(&f, &u, sizeof(f));
  return f;
}

float wrap_angle(float rad) {
  while (rad > kPi) rad -= kTwoPi;
  while (rad < -kPi) rad += kTwoPi;
  return rad;
}

float lerp_angle(float a, float b, float t) {
  const float delta = wrap_angle(b - a);
  return wrap_angle(a + delta * t);
}

void populate_waypoint_kinematics(std::vector<Fh2ShowcaseWaypoint>& wps,
                                  const std::vector<std::array<int16_t, 3>>* ori_q) {
  const size_t n = wps.size();
  if (n == 0) return;
  for (size_t i = 0; i < n; ++i) {
    const size_t i0 = (i + 1 < n) ? i : (i > 0 ? i - 1 : 0);
    const size_t i1 = (i + 1 < n) ? (i + 1) : i;
    const double dt = std::max(1e-3, wps[i1].time_s - wps[i0].time_s);
    const float dx = wps[i1].pos[0] - wps[i0].pos[0];
    const float dy = wps[i1].pos[1] - wps[i0].pos[1];
    const float dz = wps[i1].pos[2] - wps[i0].pos[2];
    const float horiz = std::hypot(dx, dz);
    const float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
    wps[i].speed_mps = static_cast<float>(dist / dt);

    if (horiz > 1e-4f) {
      wps[i].yaw_rad = std::atan2(dx, dz);
      wps[i].pitch_rad = std::atan2(dy, horiz);
    } else if (ori_q && i < ori_q->size()) {
      wps[i].pitch_rad = static_cast<float>((*ori_q)[i][0]) * (kPi / 32768.0f);
      wps[i].yaw_rad = static_cast<float>((*ori_q)[i][1]) * (kPi / 32768.0f);
    }

    if (ori_q && i < ori_q->size()) {
      wps[i].roll_rad = std::clamp(static_cast<float>((*ori_q)[i][2]) * (kPi / 32768.0f), -1.25f, 1.25f);
    }
  }
}

// Parses FH2 v2 .fcx/.fcr frames including recordings with negative pre-roll timestamps
// (e.g. BarnFind_Intro_01.fcx / CarRollUp_01.fcx on retail FH2 discs).
bool parse_fcx_with_preroll(std::span<const uint8_t> bytes, std::vector<Fh2ShowcaseWaypoint>& out) {
  if (bytes.size() < 28u + 34u) return false;
  if (rd_u32_be(bytes.data()) != 2u) return false;

  struct RawFrame {
    float t = 0.0f;
    std::array<float, 3> pos{};
    std::array<int16_t, 3> q{};
  };
  std::vector<RawFrame> frames;
  frames.reserve((bytes.size() - 28u) / 34u);

  size_t off = 28u;
  while (off + 31u <= bytes.size()) {
    const uint8_t* p = bytes.data() + off;
    const float t = rd_f32_be(p + 6);
    const float x = rd_f32_be(p + 13);
    const float y = rd_f32_be(p + 17);
    const float z = rd_f32_be(p + 21);
    const int16_t q0 = rd_i16_be(p + 25);
    const int16_t q1 = rd_i16_be(p + 27);
    const int16_t q2 = rd_i16_be(p + 29);

    if (!std::isfinite(t) || t < -120.0f || t > 36000.0f) break;
    if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z)) break;

    // If frame 1 jumps to a negative pre-roll timestamp after a placeholder origin frame 0,
    // discard frame 0 and keep the continuous pre-roll sequence.
    if (frames.size() == 1u && frames[0].t == 0.0f && t < -0.01f) {
      frames.clear();
    } else if (!frames.empty() && t + 0.5f < frames.back().t) {
      break;
    }

    frames.push_back(RawFrame{t, {x, y, z}, {q0, q1, q2}});
    off += 34u;
  }

  if (frames.size() < 2u) return false;
  const double t0 = static_cast<double>(frames.front().t);
  out.clear();
  out.reserve(frames.size());
  std::vector<std::array<int16_t, 3>> ori;
  ori.reserve(frames.size());
  for (const auto& fr : frames) {
    Fh2ShowcaseWaypoint wp{};
    wp.time_s = std::max(0.0, static_cast<double>(fr.t) - t0);
    wp.pos = fr.pos;
    out.push_back(wp);
    ori.push_back(fr.q);
  }
  populate_waypoint_kinematics(out, &ori);
  return true;
}

float showcase_altitude_offset(std::string_view slug) {
  if (slug == "jets") return 34.0f;
  if (slug == "airship") return 58.0f;
  if (slug == "cargo_plane") return 42.0f;
  if (slug == "steam_boat") return 26.0f;
  return 0.0f;  // train runs on ground rails
}

std::vector<Fh2ShowcaseWaypoint> build_fallback_spline(const Fh2ShowcaseEventDef& ev, const std::array<float, 3>& anchor,
                                                       float heading_rad) {
  constexpr size_t kSteps = 64u;
  double duration = 50.0;
  float length_m = 1600.0f;
  float curve_amp = 95.0f;
  float base_alt = showcase_altitude_offset(ev.slug);
  float alt_amp = 0.0f;
  float bank_amp = 0.0f;

  if (ev.slug == "train") {
    duration = 52.0;
    length_m = 1650.0f;
    curve_amp = 75.0f;
    alt_amp = 4.0f;
    bank_amp = 0.04f;
  } else if (ev.slug == "jets") {
    duration = 44.0;
    length_m = 2200.0f;
    curve_amp = 160.0f;
    alt_amp = 22.0f;
    bank_amp = 0.65f;
  } else if (ev.slug == "airship") {
    duration = 60.0;
    length_m = 1400.0f;
    curve_amp = 140.0f;
    alt_amp = 12.0f;
    bank_amp = 0.12f;
  } else if (ev.slug == "cargo_plane") {
    duration = 54.0;
    length_m = 2050.0f;
    curve_amp = 110.0f;
    alt_amp = 24.0f;
    bank_amp = 0.35f;
  } else if (ev.slug == "steam_boat") {
    duration = 48.0;
    length_m = 1900.0f;
    curve_amp = 145.0f;
    alt_amp = 16.0f;
    bank_amp = 0.52f;
  }

  const float sin_h = std::sin(heading_rad);
  const float cos_h = std::cos(heading_rad);

  std::vector<Fh2ShowcaseWaypoint> track;
  track.reserve(kSteps + 1u);
  for (size_t i = 0; i <= kSteps; ++i) {
    const float u = static_cast<float>(i) / static_cast<float>(kSteps);
    const float local_z = u * length_m;
    const float local_x = std::sin(u * kTwoPi * 1.25f) * curve_amp * std::sin(u * kPi);
    float local_y = base_alt + std::sin(u * kTwoPi) * alt_amp;
    if (ev.slug == "cargo_plane") {
      // Descends cleanly toward the finish runway during the final third.
      local_y = base_alt * (1.0f - 0.62f * u) + std::sin(u * kPi) * alt_amp;
    }

    Fh2ShowcaseWaypoint wp{};
    wp.time_s = duration * static_cast<double>(u);
    wp.pos[0] = anchor[0] + local_x * cos_h + local_z * sin_h;
    wp.pos[1] = anchor[1] + local_y;
    wp.pos[2] = anchor[2] - local_x * sin_h + local_z * cos_h;
    wp.roll_rad = std::cos(u * kTwoPi * 1.25f) * bank_amp;
    track.push_back(wp);
  }
  populate_waypoint_kinematics(track, nullptr);
  return track;
}

std::vector<Fh2ShowcaseWaypoint> anchor_recording_track(const std::vector<Fh2ShowcaseWaypoint>& local_track,
                                                        const std::array<float, 3>& anchor, float heading_rad,
                                                        float extra_altitude_m) {
  const float sin_h = std::sin(heading_rad);
  const float cos_h = std::cos(heading_rad);
  std::vector<Fh2ShowcaseWaypoint> out;
  out.reserve(local_track.size());
  for (const auto& src : local_track) {
    Fh2ShowcaseWaypoint wp = src;
    const float lx = src.pos[0];
    const float lz = src.pos[2];
    wp.pos[0] = anchor[0] + lx * cos_h + lz * sin_h;
    wp.pos[1] = anchor[1] + src.pos[1] + extra_altitude_m;
    wp.pos[2] = anchor[2] - lx * sin_h + lz * cos_h;
    wp.yaw_rad = wrap_angle(src.yaw_rad + heading_rad);
    out.push_back(wp);
  }
  return out;
}

}  // namespace

const std::vector<Fh2ShowcaseEventDef>& canonical_fh2_showcases() {
  static const std::vector<Fh2ShowcaseEventDef> kEvents = {
      Fh2ShowcaseEventDef{
          0,
          "train",
          "Steam Train Showcase",
          "Flying Scotsman Steam Express",
          "Castelletto",
          "media/carrecordings/showcase_playercar.fcx",
          {680.0f, 10.0f, -1520.0f},
          0.35f,
          3.2f,
          35000u,
          3200u,
      },
      Fh2ShowcaseEventDef{
          1,
          "jets",
          "Aerobatic Jet Team Showcase",
          "Frecce Tricolori Jet Team",
          "Nice",
          "media/carrecordings/showcase_displayteam_playercar.fcx",
          {1450.0f, 5.0f, -900.0f},
          0.78f,
          2.6f,
          40000u,
          3600u,
      },
      Fh2ShowcaseEventDef{
          2,
          "airship",
          "Horizon Airship Showcase",
          "Horizon Blimp / Dirigible",
          "Sisteron",
          "media/carrecordings/roadtrip_destinationsisteron_playercar.fcx",
          {-1200.0f, 12.0f, 800.0f},
          3.14f,
          6.5f,
          42000u,
          3800u,
      },
      Fh2ShowcaseEventDef{
          3,
          "cargo_plane",
          "Cargo Plane Showcase",
          "C-130 Cargo Plane",
          "Montellino",
          "media/carrecordings/roadtrip_departure_02_car_01.fcx",
          {2100.0f, 18.0f, 1100.0f},
          -0.62f,
          5.5f,
          48000u,
          4200u,
      },
      Fh2ShowcaseEventDef{
          4,
          "steam_boat",
          "Jet-Fighter / Coastal Showcase",
          "Red Arrows / Coastal Finale",
          "San Giovanni",
          "media/carrecordings/jetty_drive_car_01.fcx",
          {-1850.0f, 8.0f, -1100.0f},
          1.25f,
          3.0f,
          60000u,
          5000u,
      },
  };
  return kEvents;
}

bool parse_showcase_recording(std::span<const uint8_t> bytes, std::vector<Fh2ShowcaseWaypoint>& out,
                              std::string* error) {
  out.clear();
  if (bytes.size() < 28u) {
    if (error) *error = "showcase recording too small (<28 bytes)";
    return false;
  }

  fh1::CarRecording rec{};
  std::string fcx_err;
  if (fh1::parse_car_recording(bytes, rec, &fcx_err) && rec.frames.size() >= 2u) {
    out.reserve(rec.frames.size());
    std::vector<std::array<int16_t, 3>> ori;
    ori.reserve(rec.frames.size());
    const double t0 = static_cast<double>(rec.frames.front().time_s);
    for (const auto& fr : rec.frames) {
      Fh2ShowcaseWaypoint wp{};
      wp.time_s = std::max(0.0, static_cast<double>(fr.time_s) - t0);
      wp.pos = fr.position;
      out.push_back(wp);
      ori.push_back(fr.orientation_q);
    }
    populate_waypoint_kinematics(out, &ori);
    return true;
  }

  if (parse_fcx_with_preroll(bytes, out)) {
    return true;
  }

  if (error) {
    *error = fcx_err.empty() ? "showcase recording contains fewer than 2 valid keyframes" : fcx_err;
  }
  return false;
}

Fh2ShowcaseWaypoint sample_showcase_waypoints(std::span<const Fh2ShowcaseWaypoint> waypoints, double time_s) {
  if (waypoints.empty()) return Fh2ShowcaseWaypoint{};
  if (waypoints.size() == 1u || time_s <= waypoints.front().time_s) return waypoints.front();
  if (time_s >= waypoints.back().time_s) return waypoints.back();

  auto it = std::lower_bound(waypoints.begin(), waypoints.end(), time_s,
                             [](const Fh2ShowcaseWaypoint& wp, double t) { return wp.time_s < t; });
  const size_t i1 = static_cast<size_t>(it - waypoints.begin());
  const size_t i0 = (i1 > 0u) ? (i1 - 1u) : 0u;
  const auto& a = waypoints[i0];
  const auto& b = waypoints[i1];
  const double dt = std::max(1e-6, b.time_s - a.time_s);
  const float alpha = std::clamp(static_cast<float>((time_s - a.time_s) / dt), 0.0f, 1.0f);

  Fh2ShowcaseWaypoint out{};
  out.time_s = time_s;
  for (size_t k = 0; k < 3u; ++k) {
    out.pos[k] = a.pos[k] * (1.0f - alpha) + b.pos[k] * alpha;
  }
  out.yaw_rad = lerp_angle(a.yaw_rad, b.yaw_rad, alpha);
  out.pitch_rad = lerp_angle(a.pitch_rad, b.pitch_rad, alpha);
  out.roll_rad = lerp_angle(a.roll_rad, b.roll_rad, alpha);
  out.speed_mps = a.speed_mps * (1.0f - alpha) + b.speed_mps * alpha;
  return out;
}

Fh2ShowcaseDirector::Fh2ShowcaseDirector()
    : events_(canonical_fh2_showcases()),
      vfs_tracks_(events_.size()),
      paired_vpaths_(events_.size()) {}

const Fh2ShowcaseEventDef* Fh2ShowcaseDirector::active_event() const {
  if (active_index_ < 0 || static_cast<size_t>(active_index_) >= events_.size()) return nullptr;
  return &events_[static_cast<size_t>(active_index_)];
}

size_t Fh2ShowcaseDirector::load_from_vfs(const shift::vfs::VirtualFileSystem& vfs) {
  discovered_recordings_.clear();
  for (auto& t : vfs_tracks_) t.clear();
  for (auto& p : paired_vpaths_) p.clear();

  // Discover all .fcx and .fcr files anywhere in VFS (real disc: media/carrecordings/*.fcx/.fcr).
  std::vector<std::string> candidates;
  for (const auto& vpath : vfs.list_files("")) {
    if (ends_with_ci(vpath, ".fcx") || ends_with_ci(vpath, ".fcr")) {
      candidates.push_back(vpath);
    }
  }
  std::sort(candidates.begin(), candidates.end());

  std::unordered_map<std::string, std::vector<Fh2ShowcaseWaypoint>> parsed_cache;
  std::vector<uint8_t> raw;
  for (const auto& vpath : candidates) {
    raw.clear();
    if (!vfs.read_file(vpath, raw, nullptr)) continue;
    std::vector<Fh2ShowcaseWaypoint> wps;
    if (parse_showcase_recording(raw, wps, nullptr) && wps.size() >= 2u) {
      discovered_recordings_.push_back(vpath);
      parsed_cache.emplace(vpath, std::move(wps));
    }
  }

  if (discovered_recordings_.empty()) return 0u;

  auto try_match_keywords = [&](std::initializer_list<std::string_view> keywords) -> std::string {
    for (std::string_view kw : keywords) {
      for (const auto& vpath : discovered_recordings_) {
        if (vpath.find(kw) != std::string::npos) return vpath;
      }
    }
    return {};
  };

  const std::array<std::vector<std::string_view>, 5> kKeywordSets = {{
      {"showcase_playercar.fcx", "showcase_playercar.fcr", "train", "showcase", "festival_departure"},
      {"showcase_displayteam_playercar.fcx", "showcase_displayteam_playercar.fcr", "displayteam", "jet", "e3_looping"},
      {"destinationsisteron_playercar", "sisteron", "airship", "blimp", "roadtrip_arrival"},
      {"roadtrip_departure_02", "cargo", "plane", "destinationamalfi", "montellino"},
      {"jetty_drive", "ferry", "boat", "coastal", "sangimi"},
  }};

  size_t paired_count = 0u;
  for (size_t i = 0; i < events_.size(); ++i) {
    std::string chosen;
    const std::string preferred = lower_ascii(events_[i].recording_vpath);
    if (parsed_cache.find(preferred) != parsed_cache.end()) {
      chosen = preferred;
    } else if (i < kKeywordSets.size()) {
      for (std::string_view kw : kKeywordSets[i]) {
        chosen = try_match_keywords({kw});
        if (!chosen.empty()) break;
      }
    }
    if (chosen.empty()) {
      chosen = discovered_recordings_[i % discovered_recordings_.size()];
    }

    auto it = parsed_cache.find(chosen);
    if (it != parsed_cache.end() && it->second.size() >= 2u) {
      vfs_tracks_[i] = it->second;
      paired_vpaths_[i] = chosen;
      events_[i].recording_vpath = chosen;
      ++paired_count;
    }
  }

  return paired_count;
}

bool Fh2ShowcaseDirector::start_showcase(int index_or_id, const std::array<float, 3>* anchor_pos,
                                         float anchor_heading_rad) {
  int resolved = -1;
  if (index_or_id >= 0 && static_cast<size_t>(index_or_id) < events_.size()) {
    resolved = index_or_id;
  } else {
    for (size_t i = 0; i < events_.size(); ++i) {
      if (events_[i].id == index_or_id) {
        resolved = static_cast<int>(i);
        break;
      }
    }
  }
  if (resolved < 0) return false;

  const auto& ev = events_[static_cast<size_t>(resolved)];
  const std::array<float, 3> anchor = anchor_pos ? *anchor_pos : ev.start_pos;
  const float heading = anchor_pos ? anchor_heading_rad : ev.start_heading_rad;

  active_index_ = resolved;
  active_ = true;
  finished_ = false;
  player_won_ = false;
  elapsed_s_ = 0.0;

  if (static_cast<size_t>(resolved) < vfs_tracks_.size() && vfs_tracks_[static_cast<size_t>(resolved)].size() >= 2u) {
    using_real_recording_ = true;
    const float extra_alt = showcase_altitude_offset(ev.slug);
    active_track_ = anchor_recording_track(vfs_tracks_[static_cast<size_t>(resolved)], anchor, heading, extra_alt);
  } else {
    using_real_recording_ = false;
    active_track_ = build_fallback_spline(ev, anchor, heading);
  }

  duration_s_ = active_track_.empty() ? 0.0 : active_track_.back().time_s;
  if (active_track_.size() >= 2u) {
    const float track_len_xz = std::hypot(active_track_.back().pos[0] - active_track_.front().pos[0],
                                          active_track_.back().pos[2] - active_track_.front().pos[2]);
    finish_radius_m_ = std::clamp(track_len_xz * 0.15f, 3.0f, 35.0f);
  } else {
    finish_radius_m_ = 35.0f;
  }
  return !active_track_.empty();
}

bool Fh2ShowcaseDirector::start_showcase_by_name(std::string_view name, const std::array<float, 3>* anchor_pos,
                                                 float anchor_heading_rad) {
  if (name.empty()) return false;
  const std::string lo = lower_ascii(name);

  // Numeric index ("0".."4" or 1-based "5" -> last showcase)
  bool all_digits = true;
  for (char ch : lo) {
    if (!std::isdigit(static_cast<unsigned char>(ch))) {
      all_digits = false;
      break;
    }
  }
  if (all_digits) {
    const int n = std::atoi(lo.c_str());
    if (n >= 0 && static_cast<size_t>(n) < events_.size()) {
      return start_showcase(n, anchor_pos, anchor_heading_rad);
    }
    if (n == static_cast<int>(events_.size())) {
      return start_showcase(n - 1, anchor_pos, anchor_heading_rad);
    }
    return false;
  }

  // Exact slug match first.
  for (size_t i = 0; i < events_.size(); ++i) {
    if (lower_ascii(events_[i].slug) == lo) {
      return start_showcase(static_cast<int>(i), anchor_pos, anchor_heading_rad);
    }
  }

  // Fuzzy substring match across slug, title, rival_vehicle, hub, and common aliases.
  auto match_alias = [](std::string_view token) -> int {
    if (token.find("train") != std::string_view::npos || token.find("scotsman") != std::string_view::npos) return 0;
    if (token.find("jet") != std::string_view::npos || token.find("frecce") != std::string_view::npos ||
        token.find("aerobatic") != std::string_view::npos) {
      if (token.find("coastal") != std::string_view::npos || token.find("boat") != std::string_view::npos ||
          token.find("arrows") != std::string_view::npos) {
        return 4;
      }
      return 1;
    }
    if (token.find("airship") != std::string_view::npos || token.find("blimp") != std::string_view::npos ||
        token.find("dirigible") != std::string_view::npos) {
      return 2;
    }
    if (token.find("cargo") != std::string_view::npos || token.find("c-130") != std::string_view::npos ||
        token.find("c130") != std::string_view::npos || token.find("plane") != std::string_view::npos) {
      return 3;
    }
    if (token.find("boat") != std::string_view::npos || token.find("coastal") != std::string_view::npos ||
        token.find("arrows") != std::string_view::npos) {
      return 4;
    }
    return -1;
  };

  for (size_t i = 0; i < events_.size(); ++i) {
    if (lower_ascii(events_[i].title).find(lo) != std::string::npos ||
        lower_ascii(events_[i].rival_vehicle).find(lo) != std::string::npos ||
        lower_ascii(events_[i].hub).find(lo) != std::string::npos) {
      return start_showcase(static_cast<int>(i), anchor_pos, anchor_heading_rad);
    }
  }

  const int alias_idx = match_alias(lo);
  if (alias_idx >= 0) {
    return start_showcase(alias_idx, anchor_pos, anchor_heading_rad);
  }
  return false;
}

void Fh2ShowcaseDirector::step(double dt_sec, const std::array<float, 3>& player_pos) {
  if (!active_ || finished_ || dt_sec <= 0.0 || active_track_.empty()) return;

  elapsed_s_ += dt_sec;
  const std::array<float, 3> fin = finish_pos();
  const float dx = player_pos[0] - fin[0];
  const float dz = player_pos[2] - fin[2];
  const float dist_xz = std::hypot(dx, dz);

  if (dist_xz <= finish_radius_m_ && elapsed_s_ < duration_s_) {
    finished_ = true;
    player_won_ = true;
    active_ = false;
    return;
  }

  if (elapsed_s_ >= duration_s_) {
    elapsed_s_ = duration_s_;
    finished_ = true;
    player_won_ = (dist_xz <= finish_radius_m_);
    active_ = false;
  }
}

Fh2ShowcaseWaypoint Fh2ShowcaseDirector::rival_pose() const {
  return sample_showcase_waypoints(active_track_, elapsed_s_);
}

float Fh2ShowcaseDirector::progress_01() const {
  if (finished_) return 1.0f;
  if (!active_ || duration_s_ <= 0.0) return 0.0f;
  return std::clamp(static_cast<float>(elapsed_s_ / duration_s_), 0.0f, 1.0f);
}

std::array<float, 3> Fh2ShowcaseDirector::finish_pos() const {
  if (active_track_.empty()) return {0.0f, 0.0f, 0.0f};
  return active_track_.back().pos;
}

std::string Fh2ShowcaseDirector::hud_banner() const {
  const auto* ev = active_event();
  if (!ev || (!active_ && !finished_)) return {};

  char buf[256]{};
  if (finished_) {
    if (player_won_) {
      std::snprintf(buf, sizeof(buf), "SHOWCASE VICTORY: %s (+%llu CR, +%u XP)", ev->title.c_str(),
                    static_cast<unsigned long long>(ev->reward_cr), static_cast<unsigned>(ev->reward_xp));
    } else {
      std::snprintf(buf, sizeof(buf), "SHOWCASE FINISHED: %s - %s crossed first", ev->title.c_str(),
                    ev->rival_vehicle.c_str());
    }
    return buf;
  }

  const int pct = static_cast<int>(std::lround(progress_01() * 100.0f));
  const double rem = std::max(0.0, duration_s_ - elapsed_s_);
  std::snprintf(buf, sizeof(buf), "SHOWCASE: %s vs %s [%s] - %d%% (%.1fs) [%s]", ev->title.c_str(),
                ev->rival_vehicle.c_str(), ev->hub.c_str(), pct, rem, using_real_recording_ ? "FCX" : "SPLINE");
  return buf;
}

void Fh2ShowcaseDirector::reset() {
  active_index_ = -1;
  active_ = false;
  finished_ = false;
  player_won_ = false;
  using_real_recording_ = false;
  elapsed_s_ = 0.0;
  duration_s_ = 0.0;
  active_track_.clear();
}

std::vector<FestivalBannerPose> build_festival_banners(const std::array<float, 3>& hub_center, float heading_rad,
                                                       float time_sec, size_t count) {
  std::vector<FestivalBannerPose> out;
  out.reserve(count);
  if (count == 0u) return out;

  const float sin_h = std::sin(heading_rad);
  const float cos_h = std::cos(heading_rad);
  constexpr float kLateralOffsetM = 9.5f;
  constexpr float kForwardSpacingM = 14.0f;
  constexpr float kHeights[4] = {4.2f, 4.8f, 5.2f, 4.5f};

  const size_t pair_count = (count + 1u) / 2u;
  const float half_span = static_cast<float>(pair_count > 1u ? (pair_count - 1u) : 0u) * 0.5f;

  for (size_t i = 0; i < count; ++i) {
    const bool right_side = (i & 1u) != 0u;
    const size_t pair_idx = i / 2u;
    const float local_z = (static_cast<float>(pair_idx) - half_span) * kForwardSpacingM;
    const float local_x = right_side ? kLateralOffsetM : -kLateralOffsetM;
    const uint8_t style = static_cast<uint8_t>(i % 4u);
    const float phase = static_cast<float>(i) * 0.85f;

    FestivalBannerPose b{};
    b.position[0] = hub_center[0] + local_x * cos_h + local_z * sin_h;
    b.position[1] = hub_center[1];
    b.position[2] = hub_center[2] - local_x * sin_h + local_z * cos_h;
    b.yaw_rad = wrap_angle(heading_rad + (right_side ? -0.5f * kPi : 0.5f * kPi));
    b.sway_rad = std::sin(time_sec * (2.1f + 0.17f * static_cast<float>(style)) + phase) * 0.14f +
                 std::sin(time_sec * 4.7f + phase * 1.7f) * 0.035f;
    b.height_m = kHeights[style];
    b.style = style;
    out.push_back(b);
  }
  return out;
}

}  // namespace shift::games::fh2
