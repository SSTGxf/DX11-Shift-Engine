#include "shift/ui/anark_runtime.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>

namespace shift::ui {
namespace {

constexpr float kPi = 3.14159265358979323846f;
constexpr uint32_t kEventMask = 0x07FFFFFFu;
constexpr uint32_t kHandlerRareHide = 0x6444A519u;
constexpr uint32_t kHandlerRareShow = 0x06875030u;

std::string lower_ascii(std::string_view s) {
  std::string out(s);
  for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return out;
}

bool contains_ci(std::string_view hay, std::string_view needle) {
  return lower_ascii(hay).find(lower_ascii(needle)) != std::string::npos;
}

}  // namespace

// ---- Mat4 & 3D/Perspective Projection (UI-03) ----

Mat4 Mat4::identity() { return Mat4{}; }

Mat4 Mat4::translate(float x, float y, float z) {
  Mat4 r = identity();
  r.m[12] = x;
  r.m[13] = y;
  r.m[14] = z;
  return r;
}

Mat4 Mat4::scale(float x, float y, float z) {
  Mat4 r = identity();
  r.m[0] = x;
  r.m[5] = y;
  r.m[10] = z;
  return r;
}

Mat4 Mat4::rotate_xyz(float rx, float ry, float rz) {
  const float cx = std::cos(rx), sx = std::sin(rx);
  const float cy = std::cos(ry), sy = std::sin(ry);
  const float cz = std::cos(rz), sz = std::sin(rz);

  Mat4 mx = identity();
  mx.m[5] = cx;
  mx.m[6] = sx;
  mx.m[9] = -sx;
  mx.m[10] = cx;

  Mat4 my = identity();
  my.m[0] = cy;
  my.m[2] = -sy;
  my.m[8] = sy;
  my.m[10] = cy;

  Mat4 mz = identity();
  mz.m[0] = cz;
  mz.m[1] = sz;
  mz.m[4] = -sz;
  mz.m[5] = cz;

  return multiply(multiply(mz, my), mx);
}

Mat4 Mat4::multiply(const Mat4& a, const Mat4& b) {
  Mat4 r{};
  r.m.fill(0.0f);
  for (int col = 0; col < 4; ++col) {
    for (int row = 0; row < 4; ++row) {
      float sum = 0.0f;
      for (int k = 0; k < 4; ++k) sum += a.m[k * 4 + row] * b.m[col * 4 + k];
      r.m[col * 4 + row] = sum;
    }
  }
  return r;
}

std::array<float, 4> Mat4::transform_point(float x, float y, float z) const {
  return {
      m[0] * x + m[4] * y + m[8] * z + m[12],
      m[1] * x + m[5] * y + m[9] * z + m[13],
      m[2] * x + m[6] * y + m[10] * z + m[14],
      m[3] * x + m[7] * y + m[11] * z + m[15],
  };
}

std::array<float, 2> project_scene_point(float sx, float sy, float sz, const ft360::UiCameraProjection& cam,
                                         const UiCanvasFrame& frame) {
  // Base 1280x720 design canvas scaled cleanly with safe-zone & aspect preservation (UI-13).
  const float inset_w = frame.width * std::clamp(frame.safe_zone, 0.0f, 0.15f);
  const float inset_h = frame.height * std::clamp(frame.safe_zone, 0.0f, 0.15f);
  const float usable_w = std::max(1.0f, frame.width - 2.0f * inset_w);
  const float usable_h = std::max(1.0f, frame.height - 2.0f * inset_h);
  const float scale = std::min(usable_w / 1280.0f, usable_h / 720.0f) * std::clamp(frame.hud_scale, 0.5f, 2.0f);
  const float cx = 0.5f * frame.width;
  const float cy = 0.5f * frame.height;

  float px = sx;
  float py = sy;
  if (!cam.orthographic) {
    // Perspective projection centered on 1280x720 at camera_z.
    const float fov_rad = std::clamp(cam.fov_deg, 10.0f, 150.0f) * (kPi / 180.0f);
    const float focal_y = 360.0f / std::tan(0.5f * fov_rad);
    const float cam_z = cam.camera_z > 1.0f ? cam.camera_z : focal_y;
    const float depth = std::max(cam.clip_near, cam_z - sz);
    const float persp = focal_y / depth;
    px = sx * persp;
    py = sy * persp;
  }
  return {cx + px * scale, cy - py * scale};
}

// ---- SuperStacker & Linkage (UI-08) ----

void SuperStacker::measure_deltas() {
  const int n = std::min<int>(int(elements.size()), kMaxElements);
  cumulative_delta.fill(0.0f);
  float accum = 0.0f;
  for (int i = 0; i < n; ++i) {
    cumulative_delta[size_t(i)] = accum;
    const auto& e = elements[size_t(i)];
    const float cur_w = e.measured_width * e.scale_x;
    const float delta = cur_w - e.initial_width;
    accum += delta;
  }
  cumulative_delta[size_t(n)] = accum;
  total_delta = accum;
}

void SuperStacker::apply_layout() {
  const int n = std::min<int>(int(elements.size()), kMaxElements);
  const float align_shift = (alignment == 0) ? (-0.5f * total_delta) : (alignment == 2 ? -total_delta : 0.0f);

  for (int i = 0; i < n; ++i) {
    auto& e = elements[size_t(i)];
    const float elem_delta = cumulative_delta[size_t(i + 1)] - cumulative_delta[size_t(i)];
    float self_shift = 0.0f;
    if (e.horz_align == 1) self_shift = 0.5f * elem_delta;
    else if (e.horz_align == 2) self_shift = elem_delta;
    e.resolved_x = e.initial_x + cumulative_delta[size_t(i)] + self_shift + align_shift;
  }

  for (auto& sc : scalers) {
    const int first = std::clamp(sc.first_element, 0, n);
    const int last = (sc.last_element < 0 || sc.last_element > n) ? n : sc.last_element;
    const float span_delta = cumulative_delta[size_t(last)] - cumulative_delta[size_t(first)];
    const float start_shift = cumulative_delta[size_t(first)] + align_shift;
    const float base_w = std::max(1.0f, sc.size * sc.initial_scale_x);
    const float new_w = std::max(1.0f, base_w + span_delta);

    sc.resolved_x = sc.initial_x + start_shift + 0.5f * span_delta;
    sc.resolved_scale_x = sc.initial_scale_x;
    sc.resolved_u_scale = sc.initial_u_scale;
    sc.resolved_u_offset = sc.initial_u_offset;

    if (sc.mode == StackerScalerMode::kGeometryScale) {
      sc.resolved_scale_x = sc.initial_scale_x * (new_w / base_w);
    } else if (sc.mode == StackerScalerMode::kUvMagic) {
      sc.resolved_x = sc.initial_x + start_shift;
      sc.resolved_u_offset = sc.initial_u_offset - (span_delta / std::max(1.0f, sc.size));
    } else if (sc.mode == StackerScalerMode::kProportionalScaleU) {
      const float ratio = new_w / base_w;
      sc.resolved_scale_x = sc.initial_scale_x * ratio;
      sc.resolved_u_scale = sc.initial_u_scale * ratio;
    }
  }
}

void SuperStacker::update() {
  if (linked) return;
  measure_deltas();
  apply_layout();
}

int SuperStackerLinkage::add_stacker(SuperStacker* s) {
  if (!s || int(stackers_.size()) >= kMaxStackers) return -1;
  s->linked = true;
  stackers_.push_back(s);
  return int(stackers_.size()) - 1;
}

void SuperStackerLinkage::update_all() {
  if (stackers_.empty()) return;
  float shared_delta = 0.0f;
  for (auto* s : stackers_) {
    s->measure_deltas();
    if (std::fabs(s->total_delta) > std::fabs(shared_delta)) shared_delta = s->total_delta;
  }
  for (auto* s : stackers_) {
    s->total_delta = shared_delta;
    s->apply_layout();
  }
}

// ---- ContractRegistry (UI-07) ----

void ContractRegistry::register_handler(std::string contract_type, ContractHandler handler) {
  handlers_[lower_ascii(contract_type)] = std::move(handler);
}

bool ContractRegistry::has_handler(std::string_view contract_type) const {
  return handlers_.find(lower_ascii(contract_type)) != handlers_.end();
}

const ContractHandler* ContractRegistry::find(std::string_view contract_type) const {
  auto it = handlers_.find(lower_ascii(contract_type));
  return it != handlers_.end() ? &it->second : nullptr;
}

// ---- AnarkUiRuntime ----

AnarkUiRuntime::AnarkUiRuntime() {
  // Register built-in Anark UI4 behavior handlers (UI-07): Localizable, DataBoundText, EventFire.
  contracts_.register_handler("Localizable", [](const ft360::UiContract& c, const UiViewModel& vm,
                                                std::string& out_text, std::string&) {
    for (const auto& b : c.bindings) {
      if (auto it = vm.strings.find(b); it != vm.strings.end()) {
        out_text = it->second;
        return;
      }
    }
  });
  contracts_.register_handler("DataBoundText", [](const ft360::UiContract& c, const UiViewModel& vm,
                                                  std::string& out_text, std::string&) {
    for (const auto& b : c.bindings) {
      if (auto it = vm.strings.find(b); it != vm.strings.end()) {
        out_text = it->second;
        return;
      }
      if (auto nt = vm.numbers.find(b); nt != vm.numbers.end()) {
        char buf[64];
        std::snprintf(buf, sizeof(buf), "%.0f", double(nt->second));
        out_text = buf;
        return;
      }
    }
  });
  contracts_.register_handler("EventFire", [](const ft360::UiContract& c, const UiViewModel& vm, std::string&,
                                              std::string& out_event) {
    for (const auto& ev : c.events) {
      if (auto it = vm.states.find(ev); it != vm.states.end()) {
        out_event = it->second;
        return;
      }
    }
  });
}

bool AnarkUiRuntime::load_scene_bytes(std::string scene_name, std::span<const uint8_t> fbf,
                                      std::span<const uint8_t> bsg, std::span<const uint8_t> bgf, std::string* error) {
  loaded_ = false;
  scene_name_ = std::move(scene_name);
  scene_ = ft360::UiScene{};
  text_overrides_.clear();
  visibility_overrides_.clear();
  clip_overrides_.clear();
  emitted_events_.clear();

  if (!ft360::parse_ui_fbf(fbf, scene_, error)) return false;
  if (!ft360::parse_ui_bsg(bsg, scene_, error)) return false;
  if (!bgf.empty()) {
    if (!ft360::parse_ui_bgf(bgf, scene_.bgf, error)) return false;
    scene_.has_bgf = true;
    ft360::apply_ui_bgf_defaults(scene_);
  }
  camera_ = ft360::ui_scene_camera_projection(scene_);
  init_timeline();
  loaded_ = true;
  return true;
}

bool AnarkUiRuntime::load_scene_from_vfs(const shift::vfs::VirtualFileSystem& vfs, std::string_view archive_vpath,
                                         std::string_view scene_stem, std::string* error) {
  std::vector<uint8_t> fbf, bsg, bgf;
  const std::string stem(scene_stem);
  if (!vfs.read_nested_member(archive_vpath, stem + ".fbf", fbf, error)) return false;
  if (!vfs.read_nested_member(archive_vpath, stem + ".bsg", bsg, error)) return false;
  std::string bgf_err;
  (void)vfs.read_nested_member(archive_vpath, stem + ".bgf", bgf, &bgf_err);
  return load_scene_bytes(stem, fbf, bsg, bgf, error);
}

void AnarkUiRuntime::init_timeline() {
  comps_.clear();
  set_vals_.clear();
  active_curves_.clear();
  curve_owner_comp_.clear();
  slide_active_.clear();
  member_of_.clear();
  item_to_node_.clear();
  node_to_item_.assign(scene_.nodes.size(), -1);
  node_material_item_.assign(scene_.nodes.size(), -1);
  node_tex0_item_.assign(scene_.nodes.size(), -1);
  action_slides_.clear();

  if (!scene_.has_bgf || !scene_.bgf.has_timeline) return;
  const auto& d = scene_.bgf;
  slide_active_.assign(d.items.size(), 1u);
  member_of_.assign(d.items.size(), -1);
  item_to_node_.assign(d.items.size(), -1);

  std::unordered_map<uint32_t, int> obj_to_item;
  obj_to_item.reserve(d.items.size());
  for (size_t i = 0; i < d.items.size(); ++i) {
    if (d.items[i].kind >= 1 && d.items[i].kind <= 7) obj_to_item.emplace(d.items[i].value, int(i));
  }
  for (size_t n = 0; n < scene_.nodes.size(); ++n) {
    const auto& node = scene_.nodes[n];
    if (auto it = obj_to_item.find(node.object); it != obj_to_item.end()) {
      node_to_item_[n] = it->second;
      if (item_to_node_[size_t(it->second)] < 0) item_to_node_[size_t(it->second)] = int(n);
    }
    const int oi = node.object_index;
    if (oi >= 0 && size_t(oi) + 1 < scene_.objects.size() &&
        scene_.objects[size_t(oi)].kind == ft360::UiObjectKind::kModel &&
        scene_.objects[size_t(oi) + 1].kind == ft360::UiObjectKind::kMaterial) {
      const uint32_t mat_id = scene_.objects[size_t(oi) + 1].id;
      if (auto it = obj_to_item.find(mat_id); it != obj_to_item.end()) node_material_item_[n] = it->second;
      if (size_t(oi) + 2 < scene_.objects.size() &&
          scene_.objects[size_t(oi) + 2].kind == ft360::UiObjectKind::kTexture &&
          scene_.objects[size_t(oi) + 2].owner == mat_id) {
        if (auto it = obj_to_item.find(scene_.objects[size_t(oi) + 2].id); it != obj_to_item.end()) {
          node_tex0_item_[n] = it->second;
        }
      }
    }
  }

  action_slides_.resize(d.actions.size());
  std::vector<uint32_t> components;
  for (size_t s = 0; s < d.slides.size(); ++s) {
    const auto& sl = d.slides[s];
    if (std::find(components.begin(), components.end(), sl.component) == components.end()) {
      components.push_back(sl.component);
    }
    for (const auto& tr : sl.tracks) {
      if (sl.master() && tr.item != sl.component && tr.item < d.items.size() && member_of_[tr.item] < 0) {
        member_of_[tr.item] = int32_t(sl.component);
      }
      for (const auto& ref : tr.refs) {
        if (ref.action && ref.enabled && ref.index < action_slides_.size()) {
          action_slides_[ref.index].push_back(int(s));
        }
      }
    }
  }

  for (uint32_t comp : components) {
    const auto list = d.slides_of(comp);
    if (list.size() >= 2u) {
      enter_slide(comp, list[1], 0);
    } else if (!list.empty()) {
      enter_slide(comp, list[0], 0);
    }
  }
}

void AnarkUiRuntime::bake_component_curves(uint32_t component) {
  const float t = component_time_ms(component);
  for (auto it = active_curves_.begin(); it != active_curves_.end();) {
    const auto ct = curve_owner_comp_.find(it->first);
    if (ct != curve_owner_comp_.end() && ct->second == component) {
      set_vals_[it->first] = ft360::evaluate_bgf_curve(it->second, t);
      curve_owner_comp_.erase(ct);
      it = active_curves_.erase(it);
    } else {
      ++it;
    }
  }
}

bool AnarkUiRuntime::enter_slide(uint32_t component, int slide_idx, int depth) {
  if (!scene_.has_bgf || !scene_.bgf.has_timeline || depth > 8 || slide_idx < 0 ||
      size_t(slide_idx) >= scene_.bgf.slides.size()) {
    return false;
  }
  const auto& d = scene_.bgf;
  const auto& sl = d.slides[size_t(slide_idx)];
  if (sl.component != component) return false;

  bake_component_curves(component);

  std::vector<std::pair<uint64_t, ft360::UiBgfCurve>> pending_curves;
  for (const auto& tr : sl.tracks) {
    for (const auto& ref : tr.refs) {
      if (ref.action || !ref.enabled || ref.index >= d.curves.size()) continue;
      ft360::UiBgfCurve c = d.curves[ref.index];
      if (c.dynamic) ft360::restart_bgf_curve(c, eval_attr(c.item, c.attr, 0.0f));
      pending_curves.emplace_back(attr_key(c.item, c.attr), std::move(c));
    }
  }

  auto apply_tracks = [&](const ft360::UiBgfSlide& s) {
    for (const auto& tr : s.tracks) {
      if (tr.item < slide_active_.size()) slide_active_[tr.item] = tr.active ? 1u : 0u;
      for (const auto& v : tr.values) set_vals_[attr_key(tr.item, v.attr)] = v.number();
    }
  };
  const auto list = d.slides_of(component);
  if (!list.empty() && d.slides[size_t(list.front())].master() && list.front() != slide_idx) {
    apply_tracks(d.slides[size_t(list.front())]);
  }
  apply_tracks(sl);

  for (auto& [k, c] : pending_curves) {
    curve_owner_comp_[k] = component;
    active_curves_[k] = std::move(c);
  }

  CompState& st = comps_[component];
  st.slide = slide_idx;
  st.raw_ms = 0.0f;
  st.t_ms = float(sl.start_ms);
  st.playing = !sl.paused();
  st.done = false;
  return true;
}

bool AnarkUiRuntime::goto_slide(uint32_t component, std::string_view slide_name) {
  if (!scene_.has_bgf || !scene_.bgf.has_timeline) return false;
  const int s = scene_.bgf.find_slide(component, slide_name);
  if (s < 0 || scene_.bgf.slides[size_t(s)].master()) return false;
  return enter_slide(component, s);
}

bool AnarkUiRuntime::goto_slide_index(uint32_t component, int slide_idx) {
  if (!scene_.has_bgf || !scene_.bgf.has_timeline || slide_idx < 1) return false;
  const auto list = scene_.bgf.slides_of(component);
  if (size_t(slide_idx) >= list.size()) return false;
  return enter_slide(component, list[size_t(slide_idx)]);
}

void AnarkUiRuntime::set_component_time(uint32_t component, float ms) {
  auto it = comps_.find(component);
  if (it == comps_.end() || !scene_.has_bgf || it->second.slide < 0) return;
  const auto& sl = scene_.bgf.slides[size_t(it->second.slide)];
  const float clamped = std::clamp(ms, float(sl.start_ms), float(std::max(sl.start_ms, sl.end_ms)));
  it->second.t_ms = clamped;
  it->second.raw_ms = clamped - float(sl.start_ms);
  it->second.done = false;
}

std::string_view AnarkUiRuntime::current_slide(uint32_t component) const {
  auto it = comps_.find(component);
  if (it == comps_.end() || !scene_.has_bgf || it->second.slide < 0) return {};
  return scene_.bgf.slides[size_t(it->second.slide)].name;
}

float AnarkUiRuntime::component_time_ms(uint32_t component) const {
  auto it = comps_.find(component);
  return it != comps_.end() ? it->second.t_ms : 0.0f;
}

void AnarkUiRuntime::execute_action(const ft360::UiBgfAction& a) {
  const auto& d = scene_.bgf;
  if (a.handler == ft360::ui_handler::kGotoSlide) {
    for (int s : d.slides_of(a.target)) {
      if (ft360::ui_name_hash(d.slides[size_t(s)].name) == a.arg_tag) {
        enter_slide(a.target, s);
        return;
      }
    }
  } else if (a.handler == ft360::ui_handler::kSetProperty) {
    const uint32_t attr_id = a.arg_tag & 0x07FFFFFFu;
    if (((a.arg_tag >> 27) & 7u) == 5u) {
      // String property SET: update node text directly when target maps to a text node.
      if (a.target < item_to_node_.size() && item_to_node_[a.target] >= 0 && a.arg < d.identities.size()) {
        text_overrides_[item_to_node_[a.target]] = d.identities[a.arg];
      }
      return;
    }
    const uint64_t k = attr_key(a.target, attr_id);
    active_curves_.erase(k);
    curve_owner_comp_.erase(k);
    set_vals_[k] = ft360::ui_bgf_number(a.arg_tag, a.arg);
  } else if (a.handler == ft360::ui_handler::kGotoTime) {
    set_component_time(a.target, float(a.arg_tag));
  } else if (a.handler == ft360::ui_handler::kPause) {
    if (auto it = comps_.find(a.target); it != comps_.end()) it->second.playing = false;
  } else if (a.handler == ft360::ui_handler::kPlay) {
    if (auto it = comps_.find(a.target); it != comps_.end()) it->second.playing = true;
  } else if (a.handler == kHandlerRareHide) {
    // Rare handler 0x6444A519 (observed on H_MAP HIDE / deactivate): deactivate target item cleanly.
    if (a.target < slide_active_.size()) slide_active_[a.target] = 0u;
    emitted_events_.push_back("HANDLER_6444A519");
  } else if (a.handler == kHandlerRareShow) {
    // Rare handler 0x06875030: re-activate target item and emit trace event.
    if (a.target < slide_active_.size()) slide_active_[a.target] = 1u;
    emitted_events_.push_back("HANDLER_06875030");
  }
}

int AnarkUiRuntime::fire_event(std::string_view event_name, int owner) {
  if (!scene_.has_bgf || !scene_.bgf.has_timeline) return 0;
  const auto& d = scene_.bgf;
  const uint32_t h = ft360::ui_name_hash(event_name) & kEventMask;
  std::vector<size_t> to_run;
  for (size_t i = 0; i < d.actions.size(); ++i) {
    const auto& a = d.actions[i];
    if ((a.event & kEventMask) != h) continue;
    if (owner >= 0 && a.owner != uint32_t(owner)) continue;
    bool enabled = action_slides_[i].empty();  // synthetic actions without slide refs still fire
    for (int s : action_slides_[i]) {
      const auto it = comps_.find(d.slides[size_t(s)].component);
      if (it != comps_.end() && it->second.slide == s) {
        enabled = true;
        break;
      }
    }
    if (enabled) to_run.push_back(i);
  }
  for (size_t idx : to_run) execute_action(d.actions[idx]);
  return int(to_run.size());
}

void AnarkUiRuntime::set_node_text(int node_index, std::string text) {
  if (node_index >= 0 && size_t(node_index) < scene_.nodes.size()) text_overrides_[node_index] = std::move(text);
}

void AnarkUiRuntime::set_node_visible(int node_index, bool visible) {
  if (node_index >= 0 && size_t(node_index) < scene_.nodes.size()) visibility_overrides_[node_index] = visible;
}

void AnarkUiRuntime::set_node_clip_rect(int node_index, std::array<float, 4> clip_bounds) {
  if (node_index >= 0 && size_t(node_index) < scene_.nodes.size()) clip_overrides_[node_index] = clip_bounds;
}

int AnarkUiRuntime::find_node(std::string_view name) const {
  for (size_t i = 0; i < scene_.nodes.size(); ++i) {
    const int oi = scene_.nodes[i].object_index;
    if (oi >= 0 && size_t(oi) < scene_.objects.size() && scene_.objects[size_t(oi)].name == name) {
      return int(i);
    }
  }
  return -1;
}

void AnarkUiRuntime::bind_digital_gauge(const DigitalGaugeTelemetry& tel) {
  if (!loaded_) return;
  const float speed_disp = tel.metric_units ? tel.speed_kmh : (tel.speed_kmh * 0.621371f);
  const float rpm_norm = (tel.redline_rpm > 1.0f) ? std::clamp(tel.rpm / tel.redline_rpm, 0.0f, 1.0f) : 0.0f;

  char speed_buf[32], rpm_buf[32], gear_buf[8], lap_buf[32];
  std::snprintf(speed_buf, sizeof(speed_buf), "%03d", std::max(0, int(std::lround(speed_disp))));
  std::snprintf(rpm_buf, sizeof(rpm_buf), "%d", std::max(0, int(std::lround(tel.rpm))));
  if (tel.gear < 0) std::snprintf(gear_buf, sizeof(gear_buf), "R");
  else if (tel.gear == 0) std::snprintf(gear_buf, sizeof(gear_buf), "N");
  else std::snprintf(gear_buf, sizeof(gear_buf), "%d", tel.gear);
  std::snprintf(lap_buf, sizeof(lap_buf), "%d/%d", tel.lap, tel.total_laps);

  for (size_t i = 0; i < scene_.nodes.size(); ++i) {
    const int oi = scene_.nodes[i].object_index;
    if (oi < 0 || size_t(oi) >= scene_.objects.size()) continue;
    const auto& obj = scene_.objects[size_t(oi)];
    if (obj.kind != ft360::UiObjectKind::kText) continue;
    if (contains_ci(obj.name, "speed") || contains_ci(obj.name, "mph") || contains_ci(obj.name, "kmh")) {
      text_overrides_[int(i)] = speed_buf;
    } else if (contains_ci(obj.name, "gear")) {
      text_overrides_[int(i)] = gear_buf;
    } else if (contains_ci(obj.name, "rpm") || contains_ci(obj.name, "tach")) {
      text_overrides_[int(i)] = rpm_buf;
    } else if (contains_ci(obj.name, "lap")) {
      text_overrides_[int(i)] = lap_buf;
    }
  }

  // Scrub root or tach component timeline proportionally to RPM when a finite slide exists.
  if (scene_.has_bgf && scene_.bgf.has_timeline) {
    for (auto& [comp, st] : comps_) {
      if (st.slide >= 0 && size_t(st.slide) < scene_.bgf.slides.size()) {
        const auto& sl = scene_.bgf.slides[size_t(st.slide)];
        if (sl.end_ms > sl.start_ms) {
          set_component_time(comp, float(sl.start_ms) + rpm_norm * float(sl.end_ms - sl.start_ms));
        }
      }
    }
  }
}

void AnarkUiRuntime::bind_view_model(const UiViewModel& vm) {
  if (!loaded_ || !scene_.has_bgf) return;
  for (const auto& c : scene_.bgf.contracts) {
    if (const auto* h = contracts_.find(c.type)) {
      std::string out_text, out_event;
      (*h)(c, vm, out_text, out_event);
      if (!out_text.empty() && c.item_index >= 0) {
        // Resolve owning node via owner_hash or contract bindings.
        for (size_t i = 0; i < scene_.bgf.items.size(); ++i) {
          if (scene_.bgf.items[i].name_hash == c.owner_hash && i < item_to_node_.size() && item_to_node_[i] >= 0) {
            text_overrides_[item_to_node_[i]] = out_text;
            break;
          }
        }
      }
      if (!out_event.empty()) {
        fire_event(out_event, c.item_index);
      }
    }
  }
  // Direct node-name string bindings for convenience.
  for (const auto& [key, val] : vm.strings) {
    const int n = find_node(key);
    if (n >= 0) text_overrides_[n] = val;
  }
}

int AnarkUiRuntime::dispatch_input(const UiInputEvent& ev) {
  if (!loaded_) return 0;
  std::string_view name = ev.custom_event;
  if (ev.action != UiInputAction::kCustom) {
    switch (ev.action) {
      case UiInputAction::kUp: name = "UP"; break;
      case UiInputAction::kDown: name = "DOWN"; break;
      case UiInputAction::kLeft: name = "LEFT"; break;
      case UiInputAction::kRight: name = "RIGHT"; break;
      case UiInputAction::kAccept: name = "ACCEPT"; break;
      case UiInputAction::kBack: name = "BACK"; break;
      case UiInputAction::kTabPrev: name = "TAB_PREV"; break;
      case UiInputAction::kTabNext: name = "TAB_NEXT"; break;
      case UiInputAction::kCustom: break;
    }
  }
  return fire_event(name, ev.target_owner);
}

void AnarkUiRuntime::step(float dt_seconds) {
  if (!loaded_ || !scene_.has_bgf || !scene_.bgf.has_timeline || dt_seconds <= 0.0f) return;
  const auto& d = scene_.bgf;
  std::vector<std::pair<uint32_t, int>> play_throughs;
  for (auto& [comp, st] : comps_) {
    if (!st.playing || st.done || st.slide < 0 || size_t(st.slide) >= d.slides.size()) continue;
    const auto& sl = d.slides[size_t(st.slide)];
    st.raw_ms += dt_seconds * 1000.0f;
    const auto ev = ft360::evaluate_bgf_slide_time(sl, st.raw_ms);
    st.t_ms = ev.eval_ms;
    st.done = ev.halted;
    if (ev.should_play_through) {
      const auto list = d.slides_of(comp);
      const auto it = std::find(list.begin(), list.end(), st.slide);
      if (it != list.end() && it + 1 != list.end()) play_throughs.emplace_back(comp, *(it + 1));
    }
  }
  for (const auto& [comp, next_s] : play_throughs) enter_slide(comp, next_s);
}

float AnarkUiRuntime::eval_attr(uint32_t item, uint32_t attr, float fallback) const {
  const uint64_t k = attr_key(item, attr);
  if (auto ci = active_curves_.find(k); ci != active_curves_.end()) {
    const auto co = curve_owner_comp_.find(k);
    const float t = (co != curve_owner_comp_.end()) ? component_time_ms(co->second) : 0.0f;
    return ft360::evaluate_bgf_curve(ci->second, t);
  }
  if (auto si = set_vals_.find(k); si != set_vals_.end()) return si->second;
  return fallback;
}

bool AnarkUiRuntime::item_is_active(uint32_t item, int depth) const {
  if (depth > 8 || item >= slide_active_.size()) return true;
  if (!slide_active_[item]) return false;
  if (item < member_of_.size() && member_of_[item] >= 0) {
    return item_is_active(uint32_t(member_of_[item]), depth + 1);
  }
  return true;
}

void AnarkUiRuntime::emit_draw_list(const UiCanvasFrame& frame, std::vector<UiDrawCommand>& out) const {
  out.clear();
  if (!loaded_ || scene_.nodes.empty()) return;

  const size_t ncount = scene_.nodes.size();
  std::vector<Mat4> world_mats(ncount, Mat4::identity());
  std::vector<float> world_alpha(ncount, 1.0f);
  std::vector<uint8_t> world_vis(ncount, 1u);

  for (size_t i = 0; i < ncount; ++i) {
    const auto& n = scene_.nodes[i];
    const int item = (i < node_to_item_.size()) ? node_to_item_[i] : -1;
    bool vis = true;
    if (n.parent >= 0 && size_t(n.parent) < i && !world_vis[size_t(n.parent)]) vis = false;
    if (vis && item >= 0 && !item_is_active(uint32_t(item))) vis = false;
    if (auto ov = visibility_overrides_.find(int(i)); ov != visibility_overrides_.end()) vis = ov->second;
    world_vis[i] = vis ? 1u : 0u;

    float px = n.position[0], py = n.position[1], pz = n.position[2];
    float rx = n.rotation[0], ry = n.rotation[1], rz = n.rotation[2];
    float sx = n.scale[0], sy = n.scale[1], sz = n.scale[2];
    float op = n.opacity;
    if (item >= 0) {
      const uint32_t u = uint32_t(item);
      px = eval_attr(u, ft360::ui_attr::kPositionX, px);
      py = eval_attr(u, ft360::ui_attr::kPositionY, py);
      pz = eval_attr(u, ft360::ui_attr::kPositionZ, pz);
      rx = eval_attr(u, ft360::ui_attr::kRotationX, rx);
      ry = eval_attr(u, ft360::ui_attr::kRotationY, ry);
      rz = eval_attr(u, ft360::ui_attr::kRotationZ, rz);
      sx = eval_attr(u, ft360::ui_attr::kScaleX, sx);
      sy = eval_attr(u, ft360::ui_attr::kScaleY, sy);
      sz = eval_attr(u, ft360::ui_attr::kScaleZ, sz);
      op = std::clamp(eval_attr(u, ft360::ui_attr::kOpacity, op * 100.0f) * 0.01f, 0.0f, 1.0f);
    }

    // Pivot-centered 4x4 local transform: T(pos) * T(pivot) * R(rx,ry,rz) * S(sx,sy,sz) * T(-pivot).
    const Mat4 local = Mat4::multiply(
        Mat4::translate(px + n.pivot[0], py + n.pivot[1], pz + n.pivot[2]),
        Mat4::multiply(Mat4::rotate_xyz(rx, ry, rz),
                       Mat4::multiply(Mat4::scale(sx, sy, sz),
                                      Mat4::translate(-n.pivot[0], -n.pivot[1], -n.pivot[2]))));
    world_mats[i] = (n.parent >= 0 && size_t(n.parent) < i) ? Mat4::multiply(world_mats[size_t(n.parent)], local)
                                                            : local;
    world_alpha[i] =
        (n.parent >= 0 && size_t(n.parent) < i) ? (world_alpha[size_t(n.parent)] * op) : op;
  }

  for (size_t i = 0; i < ncount; ++i) {
    if (!world_vis[i] || world_alpha[i] <= 0.001f) continue;
    const auto& n = scene_.nodes[i];
    if (n.object_index < 0 || size_t(n.object_index) >= scene_.objects.size()) continue;
    const auto& obj = scene_.objects[size_t(n.object_index)];

    if (auto clip_it = clip_overrides_.find(int(i)); clip_it != clip_overrides_.end()) {
      UiDrawCommand clip_cmd;
      clip_cmd.kind = UiDrawKind::kClipPush;
      clip_cmd.node_index = int(i);
      clip_cmd.node_name = obj.name;
      clip_cmd.bounds = clip_it->second;
      out.push_back(std::move(clip_cmd));
    }

    if (obj.kind == ft360::UiObjectKind::kModel) {
      UiDrawCommand cmd;
      cmd.node_index = int(i);
      cmd.node_name = obj.name;
      const auto center = world_mats[i].transform_point(0.0f, 0.0f, 0.0f);
      cmd.depth_z = center[2];

      // Material + primary & optional secondary mask texture (UI-05).
      const int oi = n.object_index;
      if (size_t(oi) + 1 < scene_.objects.size() &&
          scene_.objects[size_t(oi) + 1].kind == ft360::UiObjectKind::kMaterial) {
        const auto& mat = scene_.objects[size_t(oi) + 1];
        cmd.color = mat.colour;
        cmd.blend = mat.additive ? UiBlendMode::kAdditive : UiBlendMode::kAlpha;
        if (i < node_material_item_.size() && node_material_item_[i] >= 0) {
          const uint32_t mi = uint32_t(node_material_item_[i]);
          cmd.color[0] = std::clamp(eval_attr(mi, ft360::ui_attr::kDiffuseR, cmd.color[0] * 255.0f) / 255.0f, 0.0f, 1.0f);
          cmd.color[1] = std::clamp(eval_attr(mi, ft360::ui_attr::kDiffuseG, cmd.color[1] * 255.0f) / 255.0f, 0.0f, 1.0f);
          cmd.color[2] = std::clamp(eval_attr(mi, ft360::ui_attr::kDiffuseB, cmd.color[2] * 255.0f) / 255.0f, 0.0f, 1.0f);
          cmd.color[3] = std::clamp(eval_attr(mi, ft360::ui_attr::kDiffuseA, cmd.color[3] * 255.0f) / 255.0f, 0.0f, 1.0f);
        }
        int tex_slot = 0;
        for (size_t k = size_t(oi) + 2; k < scene_.objects.size() && scene_.objects[k].kind == ft360::UiObjectKind::kTexture;
             ++k) {
          const auto& tex = scene_.objects[k];
          if (tex.owner != mat.id) break;
          if (tex_slot == 0) {
            cmd.tex0_path = tex.path;
            cmd.uv_offset = {tex.tex_u_offset, tex.tex_v_offset};
            cmd.uv_scale = {tex.tex_u_scale, tex.tex_v_scale};
            cmd.uv_rotation = tex.tex_rotation;
            cmd.border_transparent = (tex.tex_address_mode == 4u);
            cmd.repeat_uv = (tex.tex_address_mode == 1u || tex.tex_address_mode == 3u);
            if (i < node_tex0_item_.size() && node_tex0_item_[i] >= 0) {
              const uint32_t ti = uint32_t(node_tex0_item_[i]);
              cmd.uv_offset[0] = eval_attr(ti, ft360::ui_attr::kPositionU, cmd.uv_offset[0]);
              cmd.uv_offset[1] = eval_attr(ti, ft360::ui_attr::kPositionV, cmd.uv_offset[1]);
              cmd.uv_scale[0] = eval_attr(ti, ft360::ui_attr::kScaleU, cmd.uv_scale[0]);
              cmd.uv_scale[1] = eval_attr(ti, ft360::ui_attr::kScaleV, cmd.uv_scale[1]);
              cmd.uv_rotation = eval_attr(ti, ft360::ui_attr::kRotationUV, cmd.uv_rotation);
            }
          } else if (tex_slot == 1) {
            cmd.mask_path = tex.path;
          }
          ++tex_slot;
        }
      }
      cmd.color[3] *= world_alpha[i];

      const ft360::UiGeometry* geom = scene_.geometry_of(int(i));
      if (geom && !geom->is_unit_quad && geom->vertices.size() >= 3) {
        // UI-04: emit non-quad mesh vertices projected through full 4x4 transform + camera.
        cmd.kind = UiDrawKind::kPolygon;
        cmd.polygon_points.reserve(geom->vertices.size());
        float min_x = 1e9f, min_y = 1e9f, max_x = -1e9f, max_y = -1e9f;
        for (const auto& lv : geom->vertices) {
          const auto wp = world_mats[i].transform_point(lv[0], lv[1], 0.0f);
          const auto sp = project_scene_point(wp[0], wp[1], wp[2], camera_, frame);
          cmd.polygon_points.push_back(sp);
          min_x = std::min(min_x, sp[0]);
          min_y = std::min(min_y, sp[1]);
          max_x = std::max(max_x, sp[0]);
          max_y = std::max(max_y, sp[1]);
        }
        cmd.bounds = {min_x, min_y, max_x, max_y};
      } else {
        // Unit quad [-50..+50] projected through 4x4 matrix + orthographic/perspective camera (UI-03).
        cmd.kind = UiDrawKind::kQuad;
        constexpr std::array<std::array<float, 2>, 4> kLocalQuad{{{-50.0f, 50.0f}, {50.0f, 50.0f}, {50.0f, -50.0f}, {-50.0f, -50.0f}}};
        float min_x = 1e9f, min_y = 1e9f, max_x = -1e9f, max_y = -1e9f;
        for (size_t c = 0; c < 4; ++c) {
          const auto wp = world_mats[i].transform_point(kLocalQuad[c][0], kLocalQuad[c][1], 0.0f);
          cmd.quad_corners[c] = project_scene_point(wp[0], wp[1], wp[2], camera_, frame);
          min_x = std::min(min_x, cmd.quad_corners[c][0]);
          min_y = std::min(min_y, cmd.quad_corners[c][1]);
          max_x = std::max(max_x, cmd.quad_corners[c][0]);
          max_y = std::max(max_y, cmd.quad_corners[c][1]);
        }
        cmd.bounds = {min_x, min_y, max_x, max_y};
      }
      out.push_back(std::move(cmd));
    } else if (obj.kind == ft360::UiObjectKind::kText) {
      UiDrawCommand cmd;
      cmd.kind = UiDrawKind::kText;
      cmd.node_index = int(i);
      cmd.node_name = obj.name;
      const auto wp = world_mats[i].transform_point(0.0f, 0.0f, 0.0f);
      cmd.depth_z = wp[2];
      const auto pos = project_scene_point(wp[0], wp[1], wp[2], camera_, frame);
      const float bw = float(std::max(1, obj.text_box_width_px(frame.width)));
      const float bh = float(std::max(1, obj.text_box_height_px(frame.height)));
      cmd.bounds = {pos[0] - 0.5f * bw, pos[1] - 0.5f * bh, pos[0] + 0.5f * bw, pos[1] + 0.5f * bh};

      auto tov = text_overrides_.find(int(i));
      cmd.text = (tov != text_overrides_.end()) ? tov->second : obj.text_default;
      cmd.font_name = obj.font;
      cmd.font_size = obj.text_size > 0 ? float(obj.text_size) : 24.0f;
      cmd.horz_align = static_cast<uint8_t>(obj.text_align);
      cmd.vert_align = static_cast<uint8_t>(obj.text_valign);
      cmd.word_wrap = obj.text_word_wrap();
      cmd.wrap_width_px = obj.text_width;
      cmd.has_shadow = obj.text_has_shadow;
      cmd.shadow_color = obj.text_shadow_colour;
      cmd.shadow_offset = obj.text_shadow_offset;
      cmd.color = obj.has_text_colour ? obj.text_colour : std::array<float, 4>{1.0f, 1.0f, 1.0f, 1.0f};
      cmd.color[3] *= world_alpha[i];
      out.push_back(std::move(cmd));
    }

    if (clip_overrides_.find(int(i)) != clip_overrides_.end()) {
      UiDrawCommand pop_cmd;
      pop_cmd.kind = UiDrawKind::kClipPop;
      pop_cmd.node_index = int(i);
      out.push_back(std::move(pop_cmd));
    }
  }
}

}  // namespace shift::ui
