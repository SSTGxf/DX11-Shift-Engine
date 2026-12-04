// VFS-backed Multi-Game Showroom Camera helper (ARCH-26, FH2-07, FM3-09).
// Loads animated camera sequences from `media/camera.zip` (HomeSpaceCams.xml,
// WorkshopCams.xml, carrevealcams.xml, ColorSelectCams.xml, homespacecams_small.xml)
// and camera presets from `media/uicartargetcamerapresets.xml`, driving an internal
// `carview::HubCamera` with smooth interactive orbit/zoom and graceful 3/4 hero
// turntable fallback when assets are absent.
#pragma once

#include <array>
#include <cstddef>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "cutscene/cutscene.h"
#include "hub_scene.h"
#include "shift/vfs/vfs.h"

namespace carview {

struct ShowroomCameraView {
  std::array<float, 3> eye{};
  std::array<float, 3> target{};
  float fovy_deg = 38.0f;
};

class MultiGameShowroomCamera {
 public:
  MultiGameShowroomCamera();
  MultiGameShowroomCamera(const MultiGameShowroomCamera&) = delete;
  MultiGameShowroomCamera& operator=(const MultiGameShowroomCamera&) = delete;
  MultiGameShowroomCamera(MultiGameShowroomCamera&&) noexcept = default;
  MultiGameShowroomCamera& operator=(MultiGameShowroomCamera&&) noexcept = default;

  // Loads showroom camera sequences (`media/camera.zip`) and presets
  // (`media/uicartargetcamerapresets.xml`) from `vfs`. Returns true when at least
  // one sequence or preset was loaded; otherwise falls back gracefully to a 3/4
  // hero turntable orbit centered on (0, floor_y, 0).
  bool load_from_vfs(const shift::vfs::VirtualFileSystem& vfs, std::string_view game_id,
                     std::string_view seq_xml_override = {}, std::string_view preset_override = {});

  void set_floor_y(float y);
  void set_anchor(float x, float y, float z);
  void advance(float dt);
  void drag_orbit(float dx_rad, float dy_rad);
  void zoom(float delta);
  void cycle_preset(int delta = 1);

  ShowroomCameraView current_view() const;
  std::string status_label() const;
  size_t sequence_count() const;
  size_t preset_count() const;

 private:
  enum class Mode {
    kTurntable,
    kSequence,
    kPreset,
    kOrbit,
  };

  struct NamedSequence {
    std::string member_name;
    std::string label;
    std::unique_ptr<cutscene::Cutscene> cutscene;
  };

  void reset_turntable(bool snap);
  void activate_sequence(size_t idx);
  void activate_preset(size_t idx, bool snap);

  std::string game_id_;
  float anchor_x_ = 0.0f;
  float floor_y_ = 0.0f;
  float anchor_z_ = 0.0f;
  Mode mode_ = Mode::kTurntable;
  size_t active_seq_idx_ = 0;
  size_t active_preset_idx_ = 0;
  size_t fallback_focus_idx_ = 0;

  std::vector<NamedSequence> sequences_;
  std::vector<CarCameraPreset> presets_;
  HubCamera cam_;
};

}  // namespace carview
