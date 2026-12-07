#include "render/showroom_camera.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <unordered_set>

#include "shift/core/string_utils.h"

namespace carview {
namespace {

constexpr float kDefaultFovyDeg = 38.0f;

std::string_view basename_of(std::string_view path) {
  while (!path.empty() && (path.back() == '/' || path.back() == '\\')) path.remove_suffix(1);
  const size_t slash = path.find_last_of("/\\");
  return slash == std::string_view::npos ? path : path.substr(slash + 1);
}

std::string stem_of(std::string_view name) {
  const std::string_view base = basename_of(name);
  const size_t dot = base.find_last_of('.');
  return std::string(dot == std::string_view::npos ? base : base.substr(0, dot));
}

bool has_valid_face(const CarCameraPreset& p) {
  const float len2 = p.face[0] * p.face[0] + p.face[1] * p.face[1] + p.face[2] * p.face[2];
  return std::isfinite(len2) && len2 > 1e-8f;
}

bool all_finite(const std::array<float, 3>& v) {
  return std::isfinite(v[0]) && std::isfinite(v[1]) && std::isfinite(v[2]);
}

std::string resolve_zip_member(const std::vector<shift::vfs::ZipMemberInfo>& members, std::string_view wanted) {
  const std::string norm_wanted = shift::vfs::normalize_vpath(wanted);
  if (norm_wanted.empty()) return {};
  for (const auto& m : members) {
    if (shift::vfs::normalize_vpath(m.name) == norm_wanted) return m.name;
  }
  const std::string base_wanted = shift::core::lower_ascii(basename_of(wanted));
  for (const auto& m : members) {
    if (shift::core::lower_ascii(basename_of(m.name)) == base_wanted) return m.name;
  }
  return {};
}

void normalize_sequence_duration(cutscene::Cutscene& cs) {
  if (cs.duration > 0.0 || cs.cams.empty()) return;
  double max_t = 0.0;
  for (auto& cam : cs.cams) {
    double cam_len = cam.duration;
    if (cam_len <= 0.0 && !cam.keys.empty()) {
      for (const auto& k : cam.keys) {
        if (k.time > cam_len) cam_len = k.time;
      }
      if (cam_len > 0.0) cam.duration = cam_len;
    }
    max_t = std::max(max_t, cam.start + std::max(0.0, cam.duration));
  }
  cs.duration = max_t > 0.0 ? max_t : 1.0;
}

constexpr std::array<HubCameraFocus, 4> kFallbackFocuses = {
    HubCameraFocus::kTurntable,
    HubCameraFocus::kFront,
    HubCameraFocus::kSide,
    HubCameraFocus::kRearThreeQuarter,
};

constexpr std::array<const char*, 4> kFallbackLabels = {
    "Turntable 3/4",
    "Front 3/4",
    "Side Profile",
    "Rear 3/4",
};

}  // namespace

ShowroomCamera::ShowroomCamera() {
  reset_turntable(/*snap=*/true);
}

void ShowroomCamera::reset_turntable(bool snap) {
  cam_ = HubCamera{};
  cam_.ground_y = floor_y_;
  cam_.set_focus(HubCameraFocus::kTurntable);
  cam_.target_yaw = 0.62f;
  cam_.target_pitch = 0.22f;
  cam_.target_dist = 5.75f;
  if (snap) {
    cam_.yaw = cam_.target_yaw;
    cam_.pitch = cam_.target_pitch;
    cam_.distance = cam_.target_dist;
    std::copy_n(cam_.target_pos, 3, cam_.target);
    cam_.fov_deg = cam_.target_fov_deg = kDefaultFovyDeg;
  }
  mode_ = Mode::kTurntable;
  fallback_focus_idx_ = 0;
}

void ShowroomCamera::activate_sequence(size_t idx) {
  if (idx >= sequences_.size() || !sequences_[idx].cutscene) return;
  active_seq_idx_ = idx;
  mode_ = Mode::kSequence;
  cam_.play(sequences_[idx].cutscene.get());
}

void ShowroomCamera::activate_preset(size_t idx, bool snap) {
  if (idx >= presets_.size()) return;
  active_preset_idx_ = idx;
  mode_ = Mode::kPreset;
  cam_.set_preset(presets_[idx], snap);
  if (cam_.target_dist < 4.8f) {
    cam_.target_dist = 4.8f;
    if (snap) cam_.distance = 4.8f;
  }
}

bool ShowroomCamera::load_from_vfs(const shift::vfs::VirtualFileSystem& vfs, std::string_view game_id,
                                   std::string_view seq_xml_override, std::string_view preset_override) {
  game_id_ = shift::core::lower_ascii(game_id);
  sequences_.clear();
  presets_.clear();
  active_seq_idx_ = 0;
  active_preset_idx_ = 0;
  reset_turntable(/*snap=*/true);

  std::vector<uint8_t> zip_bytes;
  bool have_zip = vfs.read_file("media/camera.zip", zip_bytes, nullptr);
  if (!have_zip) have_zip = vfs.read_file("camera.zip", zip_bytes, nullptr);

  std::vector<shift::vfs::ZipMemberInfo> zip_members;
  if (have_zip && !zip_bytes.empty()) {
    (void)shift::vfs::list_zip_members_from_bytes(zip_bytes, zip_members, nullptr);
    std::unordered_set<std::string> seen_members;
    auto try_extract_xml = [&](std::string_view candidate) {
      if (candidate.empty()) return;
      std::string resolved = resolve_zip_member(zip_members, candidate);
      if (resolved.empty() && zip_members.empty()) resolved = std::string(candidate);
      if (resolved.empty() || !seen_members.insert(shift::vfs::normalize_vpath(resolved)).second) return;
      std::vector<uint8_t> xml_bytes;
      if (!shift::vfs::read_zip_member_from_bytes(zip_bytes, resolved, xml_bytes, nullptr) || xml_bytes.empty()) return;
      const std::string_view xml_sv(reinterpret_cast<const char*>(xml_bytes.data()), xml_bytes.size());
      cutscene::Library lib;
      if (!cutscene::parse_camera_sequences(xml_sv, lib, nullptr)) return;
      const std::string member_base(basename_of(resolved));
      const std::string member_stem = stem_of(member_base);
      for (auto& cs : lib.cutscenes) {
        if (cs.cams.empty()) continue;
        normalize_sequence_duration(cs);
        sequences_.push_back({member_base, cs.name.empty() ? member_stem : cs.name,
                              std::make_unique<cutscene::Cutscene>(std::move(cs))});
      }
    };

    if (!seq_xml_override.empty()) {
      try_extract_xml(seq_xml_override);
      if (!shift::core::iends_with_ascii(seq_xml_override, ".xml")) {
        try_extract_xml(std::string(seq_xml_override) + ".xml");
      }
    }
    static constexpr std::array<std::string_view, 5> kStandardMembers = {
        "HomeSpaceCams.xml", "WorkshopCams.xml", "carrevealcams.xml", "ColorSelectCams.xml", "homespacecams_small.xml",
    };
    for (std::string_view m : kStandardMembers) try_extract_xml(m);
    if (sequences_.empty() && !zip_members.empty()) {
      size_t scanned = 0;
      for (const auto& info : zip_members) {
        if (scanned >= 16u) break;
        if (!shift::core::iends_with_ascii(info.name, ".xml")) continue;
        if (shift::core::iequals_ascii(basename_of(info.name), "uicartargetcamerapresets.xml")) continue;
        try_extract_xml(info.name);
        ++scanned;
      }
    }
  }

  std::vector<uint8_t> preset_bytes;
  bool have_presets = vfs.read_file("media/uicartargetcamerapresets.xml", preset_bytes, nullptr);
  if (!have_presets && have_zip && !zip_bytes.empty()) {
    const std::string embedded = resolve_zip_member(zip_members, "uicartargetcamerapresets.xml");
    if (!embedded.empty()) {
      have_presets = shift::vfs::read_zip_member_from_bytes(zip_bytes, embedded, preset_bytes, nullptr);
    }
  }
  if (have_presets && !preset_bytes.empty()) {
    const std::string_view xml_sv(reinterpret_cast<const char*>(preset_bytes.data()), preset_bytes.size());
    const std::vector<CarCameraPreset> parsed = parse_car_camera_presets(xml_sv);
    auto append_unique = [&](bool global_only) {
      std::unordered_set<std::string> seen_names;
      for (const auto& p : parsed) {
        if ((global_only && p.ordinal != -1) || p.name.empty() || !has_valid_face(p)) continue;
        if (seen_names.insert(shift::core::lower_ascii(p.name)).second) presets_.push_back(p);
      }
    };
    append_unique(/*global_only=*/true);
    if (presets_.empty()) append_unique(/*global_only=*/false);
  }

  bool selected = false;
  if (!preset_override.empty() && !presets_.empty()) {
    for (size_t i = 0; i < presets_.size(); ++i) {
      if (shift::core::iequals_ascii(presets_[i].name, preset_override)) {
        activate_preset(i, /*snap=*/true);
        selected = true;
        break;
      }
    }
  }
  if (!selected && !seq_xml_override.empty() && !sequences_.empty()) {
    const std::string want_base = shift::core::lower_ascii(basename_of(seq_xml_override));
    const std::string want_stem = shift::core::lower_ascii(stem_of(seq_xml_override));
    for (size_t i = 0; i < sequences_.size(); ++i) {
      const auto& s = sequences_[i];
      if (shift::core::iequals_ascii(s.member_name, want_base) ||
          shift::core::iequals_ascii(stem_of(s.member_name), want_stem) ||
          shift::core::iequals_ascii(s.label, seq_xml_override) ||
          (s.cutscene && shift::core::iequals_ascii(s.cutscene->name, seq_xml_override))) {
        activate_sequence(i);
        selected = true;
        break;
      }
    }
  }
  if (!selected) {
    if (!sequences_.empty())
      activate_sequence(0);
    else
      reset_turntable(/*snap=*/true);
  }
  return !sequences_.empty() || !presets_.empty();
}

void ShowroomCamera::set_floor_y(float y) {
  if (!std::isfinite(y)) return;
  const float dy = y - floor_y_;
  floor_y_ = y;
  cam_.ground_y = y;
  cam_.target[1] += dy;
  cam_.target_pos[1] += dy;
  cam_.from_pos[1] += dy;
}

void ShowroomCamera::set_anchor(float x, float y, float z) {
  if (std::isfinite(x)) anchor_x_ = x;
  if (std::isfinite(z)) anchor_z_ = z;
  set_floor_y(y);
}

void ShowroomCamera::advance(float dt) {
  if (!std::isfinite(dt) || dt <= 0.0f) return;
  cam_.step(dt);
  if (mode_ == Mode::kOrbit && cam_.sequence == nullptr && cam_.auto_orbit) mode_ = Mode::kTurntable;
}

void ShowroomCamera::drag_orbit(float dx_rad, float dy_rad) {
  if (!std::isfinite(dx_rad)) dx_rad = 0.0f;
  if (!std::isfinite(dy_rad)) dy_rad = 0.0f;
  cam_.nudge_orbit(dx_rad, dy_rad, 0.0f);
  mode_ = Mode::kOrbit;
}

void ShowroomCamera::zoom(float delta) {
  if (!std::isfinite(delta)) return;
  cam_.nudge_orbit(0.0f, 0.0f, delta);
  if (mode_ == Mode::kSequence) mode_ = Mode::kOrbit;
}

void ShowroomCamera::cycle_preset(int delta) {
  if (delta == 0) return;
  if (sequences_.empty() && presets_.empty()) {
    const ptrdiff_t n = static_cast<ptrdiff_t>(kFallbackFocuses.size());
    fallback_focus_idx_ = static_cast<size_t>(((static_cast<ptrdiff_t>(fallback_focus_idx_) + delta) % n + n) % n);
    cam_.play(nullptr);
    cam_.set_focus(kFallbackFocuses[fallback_focus_idx_]);
    cam_.target_pos[1] = floor_y_ + (fallback_focus_idx_ == 0 ? 0.65f : 0.55f);
    mode_ = Mode::kTurntable;
    return;
  }
  const size_t total = sequences_.size() + presets_.size() + 1u;
  size_t cur_slot = total - 1u;
  if (mode_ == Mode::kSequence && active_seq_idx_ < sequences_.size()) {
    cur_slot = active_seq_idx_;
  } else if (mode_ == Mode::kPreset && active_preset_idx_ < presets_.size()) {
    cur_slot = sequences_.size() + active_preset_idx_;
  }
  const ptrdiff_t n = static_cast<ptrdiff_t>(total);
  const size_t slot = static_cast<size_t>(((static_cast<ptrdiff_t>(cur_slot) + delta) % n + n) % n);
  if (slot < sequences_.size()) {
    activate_sequence(slot);
  } else if (slot < sequences_.size() + presets_.size()) {
    activate_preset(slot - sequences_.size(), /*snap=*/false);
  } else {
    cam_.play(nullptr);
    cam_.set_focus(HubCameraFocus::kTurntable);
    mode_ = Mode::kTurntable;
  }
}

ShowroomCameraView ShowroomCamera::current_view() const {
  const HubCamera::View cv = cam_.view();
  ShowroomCameraView out{};
  out.eye = {cv.eye[0], cv.eye[1], -cv.eye[2]};
  if (cam_.sequence != nullptr) {
    const float dx = cv.eye[0];
    const float dy = cv.eye[1] - (floor_y_ + 0.65f);
    const float dz = cv.eye[2];
    const float look_dist = std::clamp(std::sqrt(dx * dx + dy * dy + dz * dz), 1.0f, 20.0f);
    out.target = {
        cv.eye[0] + cv.forward[0] * look_dist,
        cv.eye[1] + cv.forward[1] * look_dist,
        -(cv.eye[2] + cv.forward[2] * look_dist),
    };
  } else {
    out.target = {cam_.target[0], cam_.target[1], -cam_.target[2]};
  }
  out.fovy_deg = (std::isfinite(cv.fov_deg) && cv.fov_deg > 1.0f && cv.fov_deg < 175.0f) ? cv.fov_deg : kDefaultFovyDeg;
  if (!all_finite(out.eye) || !all_finite(out.target)) {
    out.eye = {-3.65f, floor_y_ + 1.54f, 5.12f};
    out.target = {0.0f, floor_y_ + 0.65f, 0.0f};
    out.fovy_deg = kDefaultFovyDeg;
  }
  out.eye[0] += anchor_x_;
  out.eye[2] += anchor_z_;
  out.target[0] += anchor_x_;
  out.target[2] += anchor_z_;
  if (mode_ == Mode::kTurntable) out.eye[1] = std::max(out.eye[1], floor_y_ + 1.55f);
  return out;
}

std::string ShowroomCamera::status_label() const {
  if (mode_ == Mode::kSequence && active_seq_idx_ < sequences_.size()) {
    return sequences_[active_seq_idx_].label + " [seq " + std::to_string(active_seq_idx_ + 1u) + "/" +
           std::to_string(sequences_.size()) + "]";
  }
  if (mode_ == Mode::kPreset && active_preset_idx_ < presets_.size()) {
    return presets_[active_preset_idx_].name + " [preset " + std::to_string(active_preset_idx_ + 1u) + "/" +
           std::to_string(presets_.size()) + "]";
  }
  if (mode_ == Mode::kOrbit) {
    if (!sequences_.empty() || !presets_.empty()) {
      return "Orbit (" + std::to_string(sequences_.size()) + " seq, " + std::to_string(presets_.size()) + " presets)";
    }
    return "Orbit";
  }
  if (sequences_.empty() && presets_.empty()) {
    return kFallbackLabels[fallback_focus_idx_ % kFallbackLabels.size()];
  }
  return "Turntable 3/4 (" + std::to_string(sequences_.size()) + " seq, " + std::to_string(presets_.size()) +
         " presets)";
}

size_t ShowroomCamera::sequence_count() const {
  return sequences_.size();
}
size_t ShowroomCamera::preset_count() const {
  return presets_.size();
}

}  // namespace carview
