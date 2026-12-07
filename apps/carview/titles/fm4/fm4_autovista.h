// FM4 Autovista Interactive Showroom Inspection Controller (FM4-08, FM4-09, FM4-32).
// Drives smooth hotspot camera transitions, articulated panel open states
// (hood, left/right doors, trunk), live engine-rev pulse for XMA2 audio,
// 3D-to-2D hotspot pin projection + pointer click hit-testing, and a HiDPI
// FM4 dark-slate + crimson glass HUD overlay.
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <string_view>

#include "drive/vehicle.h"
#include "render/scene_types.h"
#include "runtime/camera_rig.h"
#include "ui.h"

namespace carview {

struct AutovistaVehicleSpecs {
  std::string display_name;
  std::string make_name;
  int32_t year = 0;
  std::string car_class = "S";
  int32_t performance_index = 0;
  std::string power_label;
  std::string weight_label;
  std::string drivetrain = "RWD";
  std::string layout = "FRONT-MID ENGINE";
  bool is_slod = false;
  bool has_hood_panel = false;
  bool has_door_panels = false;
  bool has_trunk_panel = false;
};

enum class AutovistaHotspot : int {
  kExterior = 0,
  kEngineBay = 1,
  kCockpit = 2,
  kRearAero = 3,
  kHeritageSpecs = 4,
};

inline constexpr int kAutovistaHotspotCount = 5;

const char* autovista_hotspot_name(int index);
const char* autovista_hotspot_short_label(int index);
int parse_autovista_hotspot(std::string_view token);

class Fm4AutovistaController {
 public:
  static constexpr int kExterior = static_cast<int>(AutovistaHotspot::kExterior);
  static constexpr int kEngineBay = static_cast<int>(AutovistaHotspot::kEngineBay);
  static constexpr int kCockpit = static_cast<int>(AutovistaHotspot::kCockpit);
  static constexpr int kRearAero = static_cast<int>(AutovistaHotspot::kRearAero);
  static constexpr int kHeritageSpecs = static_cast<int>(AutovistaHotspot::kHeritageSpecs);
  static constexpr int kHotspotCount = kAutovistaHotspotCount;

  Fm4AutovistaController();

  void reset(const std::string& initial_hotspot = {});
  void select_hotspot(int index);
  void next_hotspot();
  void prev_hotspot();
  void toggle_all_panels();
  void trigger_engine_rev();
  void add_orbit_delta(float dyaw_rad, float dpitch_rad, float dzoom);
  bool handle_pointer_click(float px, float py, uint32_t fb_w, uint32_t fb_h);
  void step(float dt_seconds);

  void apply_to_car_pose(GpuCarPose& pose) const;
  void build_camera(const drive::Vec3& car_pos, const drive::Quat& car_rot, uint32_t fb_w, uint32_t fb_h,
                    float out_vp[16], std::array<float, 3>& out_eye) const;
  float engine_rev_rpm_norm() const;
  void build_hud(ui::List& out_ui, uint32_t fb_w, uint32_t fb_h, const float view_proj[16], const drive::Vec3& car_pos,
                 const drive::Quat& car_rot, const AutovistaVehicleSpecs& specs) const;

  int active_hotspot() const { return active_hotspot_; }
  const char* active_hotspot_title() const { return autovista_hotspot_name(active_hotspot_); }
  bool all_panels_open() const { return all_panels_open_; }
  float hood_open() const { return cur_hood_open_; }
  float door_left_open() const { return cur_door_left_open_; }
  float door_right_open() const { return cur_door_right_open_; }
  float trunk_open() const { return cur_trunk_open_; }
  float engine_rev_pulse() const { return engine_rev_pulse_; }

 private:
  struct ProjectedPin {
    float x_px = 0.0f;
    float y_px = 0.0f;
    float x_log = 0.0f;
    float y_log = 0.0f;
    bool visible = false;
  };

  struct RectF {
    float x0 = 0.0f;
    float y0 = 0.0f;
    float x1 = 0.0f;
    float y1 = 0.0f;
  };

  void apply_hotspot_targets(int index, bool snap);
  void project_pins(const float view_proj[16], const drive::Vec3& car_pos, const drive::Quat& car_rot, uint32_t fb_w,
                    uint32_t fb_h, const RectF& tl_rect, const RectF& bl_rect, const RectF& br_rect) const;
  void separate_projected_pins(float min_y, float max_y, float ui_scale, const RectF& bl_rect,
                               const RectF& br_rect) const;

  void build_hud_pins(ui::List& out_ui, float vw) const;
  void build_hud_header_card(ui::List& out_ui, const RectF& card, float ui_scale,
                             const AutovistaVehicleSpecs& specs) const;
  void build_hud_commentary_card(ui::List& out_ui, const RectF& card) const;
  void build_hud_specs_card(ui::List& out_ui, const RectF& card, const AutovistaVehicleSpecs& specs) const;

  int active_hotspot_ = kExterior;
  bool all_panels_open_ = false;
  float time_sec_ = 0.0f;

  // Smoothly interpolated spherical camera state (in car-local space).
  std::array<float, 3> cur_target_{0.0f, 0.62f, 0.05f};
  std::array<float, 3> dst_target_{0.0f, 0.62f, 0.05f};
  float cur_yaw_ = 0.64f;
  float dst_yaw_ = 0.64f;
  float cur_pitch_ = 0.20f;
  float dst_pitch_ = 0.20f;
  float cur_distance_ = 4.65f;
  float dst_distance_ = 4.65f;
  float cur_fov_deg_ = 38.0f;
  float dst_fov_deg_ = 38.0f;

  // User interactive orbit/zoom offsets relative to the active hotspot.
  float orbit_yaw_offset_ = 0.0f;
  float orbit_pitch_offset_ = 0.0f;
  float orbit_zoom_offset_ = 0.0f;

  // Smoothly interpolated articulated panel open states [0..1].
  float cur_hood_open_ = 0.0f;
  float target_hood_open_ = 0.0f;
  float cur_door_left_open_ = 0.0f;
  float target_door_left_open_ = 0.0f;
  float cur_door_right_open_ = 0.0f;
  float target_door_right_open_ = 0.0f;
  float cur_trunk_open_ = 0.0f;
  float target_trunk_open_ = 0.0f;

  // Engine rev pulse [0..1] for live XMA2 audio + HUD feedback.
  float engine_rev_pulse_ = 0.0f;
  float engine_rev_hold_ = 0.0f;

  // Cached screen-space hit-test targets updated on build_camera / build_hud.
  mutable std::array<ProjectedPin, kHotspotCount> cached_pins_{};
  mutable std::array<RectF, kHotspotCount> cached_pill_rects_px_{};
  mutable bool has_cached_pins_ = false;
  mutable bool has_cached_pills_ = false;
  mutable float cached_ui_scale_ = 1.0f;
};

}  // namespace carview
