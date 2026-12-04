// Multi-version Anark Gameface UI4 runtime (UI-02..UI-08, UI-14).
// Supports FH1, FH2 (360), FM3 (360 + 151 DigitalGauges), and FM4 UI4 scenes
// headlessly with full 4x4 BSG transforms, orthographic & perspective camera
// projection, non-quad geometry meshes, multi-texture mask/crop/clip state,
// cubic Bezier timelines + all 7 BGF action handlers, declarative contracts,
// linked SuperStacker reflow, and DigitalGauge telemetry binding.
#pragma once

#include <array>
#include <cstdint>
#include <functional>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "forzatech360/ui_scene.h"
#include "shift/ui/ui_runtime.h"
#include "shift/vfs/vfs.h"

namespace shift::ui {

// 4x4 column-major matrix for hierarchical 3D BSG transforms & perspective projection (UI-03).
struct Mat4 {
  std::array<float, 16> m{1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};

  static Mat4 identity();
  static Mat4 translate(float x, float y, float z);
  static Mat4 scale(float x, float y, float z);
  static Mat4 rotate_xyz(float rx, float ry, float rz);
  static Mat4 multiply(const Mat4& a, const Mat4& b);
  std::array<float, 4> transform_point(float x, float y, float z) const;
};

// Projects a 3D scene point onto 2D canvas pixels (y down, origin top-left)
// honoring both orthographic and perspective kCamera projections (UI-03).
std::array<float, 2> project_scene_point(float sx, float sy, float sz, const ft360::UiCameraProjection& cam,
                                         const UiCanvasFrame& frame);

// Headless SuperStacker & Linkage controller (UI-08, Modes 0/1/2, up to 8 linked stackers).
enum class StackerScalerMode : uint8_t { kGeometryScale = 0, kUvMagic = 1, kProportionalScaleU = 2 };

struct StackerElement {
  int node = -1;
  float initial_x = 0.0f;
  float initial_width = 0.0f;
  float measured_width = 0.0f;
  float scale_x = 1.0f;
  uint8_t horz_align = 0;
  float resolved_x = 0.0f;
};

struct StackerScaler {
  int node = -1;
  int first_element = 0;
  int last_element = -1;
  StackerScalerMode mode = StackerScalerMode::kGeometryScale;
  float initial_x = 0.0f;
  float initial_scale_x = 1.0f;
  float size = 100.0f;
  float initial_u_scale = 1.0f;
  float initial_u_offset = 0.0f;
  float resolved_x = 0.0f;
  float resolved_scale_x = 1.0f;
  float resolved_u_scale = 1.0f;
  float resolved_u_offset = 0.0f;
};

class SuperStacker {
 public:
  static constexpr int kMaxElements = 20;
  static constexpr int kMaxScalers = 10;

  int alignment = 1;  // 0=center, 1=left, 2=right
  bool linked = false;
  std::vector<StackerElement> elements;
  std::vector<StackerScaler> scalers;
  std::array<float, kMaxElements + 1> cumulative_delta{};
  float total_delta = 0.0f;

  void measure_deltas();
  void apply_layout();
  void update();
};

class SuperStackerLinkage {
 public:
  static constexpr int kMaxStackers = 8;

  int add_stacker(SuperStacker* s);
  void update_all();

 private:
  std::vector<SuperStacker*> stackers_;
};

// Declarative contract binding handler (UI-07).
using ContractHandler = std::function<void(const ft360::UiContract&, const UiViewModel&, std::string& out_text,
                                           std::string& out_event)>;

class ContractRegistry {
 public:
  void register_handler(std::string contract_type, ContractHandler handler);
  bool has_handler(std::string_view contract_type) const;
  const ContractHandler* find(std::string_view contract_type) const;

 private:
  std::unordered_map<std::string, ContractHandler> handlers_;
};

// Live telemetry snapshot for in-cockpit FM3/FM4 DigitalGauges (UI-14).
struct DigitalGaugeTelemetry {
  float rpm = 0.0f;
  float redline_rpm = 7000.0f;
  float speed_kmh = 0.0f;
  bool metric_units = false;
  int gear = 1;  // -1=R, 0=N, 1..8
  float fuel_norm = 1.0f;
  float boost_bar = 0.0f;
  float lap_time_s = 0.0f;
  int lap = 1;
  int total_laps = 3;
};

// Complete headless Anark Gameface UI4 runtime implementing IUiRuntime.
class AnarkUiRuntime final : public IUiRuntime {
 public:
  AnarkUiRuntime();

  std::string_view runtime_name() const override { return "anark_ui4"; }
  bool has_scene() const override { return loaded_; }
  std::string_view active_scene_name() const override { return scene_name_; }

  bool load_scene_bytes(std::string scene_name, std::span<const uint8_t> fbf, std::span<const uint8_t> bsg,
                        std::span<const uint8_t> bgf = {}, std::string* error = nullptr);
  bool load_scene_from_vfs(const shift::vfs::VirtualFileSystem& vfs, std::string_view archive_vpath,
                           std::string_view scene_stem, std::string* error = nullptr);

  // Explicit timeline control & queries.
  bool goto_slide(uint32_t component, std::string_view slide_name);
  bool goto_slide_index(uint32_t component, int slide_idx);
  void set_component_time(uint32_t component, float ms);
  std::string_view current_slide(uint32_t component) const;
  float component_time_ms(uint32_t component) const;
  int fire_event(std::string_view event_name, int owner = -1);

  // Node overrides for fine-grained screen control and testing.
  void set_node_text(int node_index, std::string text);
  void set_node_visible(int node_index, bool visible);
  void set_node_clip_rect(int node_index, std::array<float, 4> clip_bounds);
  int find_node(std::string_view name) const;

  // Bind live vehicle telemetry into an FM3/FM4 DigitalGauges scene (UI-14).
  void bind_digital_gauge(const DigitalGaugeTelemetry& tel);

  // IUiRuntime implementation.
  void bind_view_model(const UiViewModel& vm) override;
  int dispatch_input(const UiInputEvent& ev) override;
  void step(float dt_seconds) override;
  void emit_draw_list(const UiCanvasFrame& frame, std::vector<UiDrawCommand>& out) const override;

  const ft360::UiScene& scene() const { return scene_; }
  ContractRegistry& contracts() { return contracts_; }
  const std::vector<std::string>& emitted_events() const { return emitted_events_; }
  void clear_emitted_events() { emitted_events_.clear(); }

 private:
  struct CompState {
    int slide = -1;
    float t_ms = 0.0f;
    float raw_ms = 0.0f;
    bool playing = false;
    bool done = false;
  };

  static uint64_t attr_key(uint32_t item, uint32_t attr) { return (uint64_t(item) << 32) | attr; }
  void init_timeline();
  bool enter_slide(uint32_t component, int slide_idx, int depth = 0);
  void bake_component_curves(uint32_t component);
  void execute_action(const ft360::UiBgfAction& a);
  float eval_attr(uint32_t item, uint32_t attr, float fallback) const;
  bool item_is_active(uint32_t item, int depth = 0) const;

  bool loaded_ = false;
  std::string scene_name_;
  ft360::UiScene scene_;
  ft360::UiCameraProjection camera_{};
  ContractRegistry contracts_;

  std::unordered_map<uint32_t, CompState> comps_;
  std::unordered_map<uint64_t, float> set_vals_;
  std::unordered_map<uint64_t, ft360::UiBgfCurve> active_curves_;
  std::unordered_map<uint64_t, uint32_t> curve_owner_comp_;
  std::vector<uint8_t> slide_active_;
  std::vector<int32_t> member_of_;
  std::vector<int> item_to_node_;
  std::vector<int> node_to_item_;
  std::vector<int> node_material_item_;
  std::vector<int> node_tex0_item_;
  std::vector<std::vector<int>> action_slides_;

  std::unordered_map<int, std::string> text_overrides_;
  std::unordered_map<int, bool> visibility_overrides_;
  std::unordered_map<int, std::array<float, 4>> clip_overrides_;
  std::vector<std::string> emitted_events_;
};

}  // namespace shift::ui
