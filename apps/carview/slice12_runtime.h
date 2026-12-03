// Modular runtime bridge for Slice 12 peripherals, camera tools, UDP
// telemetry, F10 Trainer, Festival Pacing, and Hidden Cars. Keeps
// showroom_main.cpp edits minimal and conflict-free.
#pragma once

#include <SDL3/SDL.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

#include "camera_editor.h"
#include "drive/cameras.h"
#include "drive/dualsense.h"
#include "drive/head_tracking.h"
#include "drive/telemetry_udp.h"
#include "drive/trainer.h"
#include "drive/vehicle.h"
#include "drive/wheel_ffb.h"
#include "gamepad_db.h"
#include "settings_page.h"
#include "trainer_overlay.h"
#include "ui4_chrome.h"

namespace carview {

struct Slice12Runtime {
  // Settings & models.
  drive::WheelShaping wheel_shaping;
  drive::SeparateWheelConfig separate_wheel_cfg;
  bool wheel_900_linear = false;
  bool prev_wheel_shift_up_ = false;
  bool prev_wheel_shift_down_ = false;
  bool prev_single_paddle_up_ = false;
  bool prev_single_paddle_down_ = false;
  bool wheel_gamepad_present_ = false;
  drive::WheelFfbConfig ffb_cfg;
  drive::WheelFfbSolver ffb_solver;
  drive::DirectInputFfbDevice ffb_device;
  drive::FfbTraceRecorder ffb_trace;

  drive::dualsense::Settings ds_cfg;
  drive::dualsense::TriggerModel ds_model;
  drive::dualsense::EffectChannel ds_channel;
  drive::dualsense::GyroTiltSteering gyro_steer;
  drive::dualsense::Rgb last_led_{0, 0, 0};
  bool led_set_ = false;
  bool window_focused_ = true;
  std::vector<SDL_JoystickID> last_pad_ids_;
  drive::KeyBindings cached_kb_bindings_ = drive::KeyBindings::defaults();

  drive::HeadTrackingConfig ht_cfg;
  drive::HeadTrackingReceiver ht_receiver;

  drive::CameraEditorConfig cam_editor_cfg;
  drive::ImmersiveCameraConfig imm_cam_cfg;
  CameraEditorOverlay cam_editor_overlay;

  drive::telemetry::Config tel_cfg;
  drive::telemetry::Sampler tel_sampler;
  drive::telemetry::UdpSender tel_sender;
  drive::telemetry::ProbeRecorder tel_probe;

  drive::TrainerState trainer;
  TrainerOverlay trainer_overlay;
  std::string save_tree_label = "user";
  void* native_hwnd_ = nullptr;
  std::vector<RawJoystickEntry> wheel_joysticks_;
  std::vector<RawJoystickEntry> raw_joysticks_;
  std::string ffb_device_match_;
  bool last_input_was_keyboard_ = false;

  static ui4::GlyphSet glyph_set_for_gamepad(uint16_t vendor_id, uint16_t product_id) {
    if (drive::dualsense::is_playstation_pad(vendor_id, product_id)) return ui4::GlyphSet::kPlayStation;
    if (vendor_id == drive::dualsense::kNintendoVendorId) return ui4::GlyphSet::kSwitch;
    return ui4::GlyphSet::kXbox;
  }

  static ui4::GlyphSet glyph_set_for_gamepad(SDL_Gamepad* pad) {
    if (!pad) return ui4::GlyphSet::kXbox;
    const SDL_GamepadType gtype = SDL_GetGamepadType(pad);
    if (gtype == SDL_GAMEPAD_TYPE_PS3 || gtype == SDL_GAMEPAD_TYPE_PS4 || gtype == SDL_GAMEPAD_TYPE_PS5) {
      return ui4::GlyphSet::kPlayStation;
    }
    if (gtype == SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO ||
        gtype == SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_LEFT ||
        gtype == SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT ||
        gtype == SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_PAIR) {
      return ui4::GlyphSet::kSwitch;
    }
    return glyph_set_for_gamepad(SDL_GetGamepadVendor(pad), SDL_GetGamepadProduct(pad));
  }

  void invalidate_dualsense_state() {
    ds_channel.invalidate();
    ds_model.reset();
    led_set_ = false;
  }

  void sync_keyboard_glyph_bindings(const drive::KeyBindings& kb) {
    cached_kb_bindings_ = kb;
    const drive::KeyBindings copy = kb;
    ui4::set_keyboard_bindings_resolver([copy](std::string_view token) -> std::string {
      auto key_of = [&](drive::ControlAction a, const char* fallback) -> std::string {
        const std::string& p = copy.map[size_t(a)].primary;
        if (p.empty()) return fallback;
        if (p == "LeftShift" || p == "RightShift") return "SHIFT";
        if (p == "Space") return "SPACE";
        if (p == "Comma") return ",";
        if (p == "Period") return ".";
        if (p == "Backspace") return "BKSP";
        return p;
      };
      if (token == "REWIND") return key_of(drive::ControlAction::kRewind, "Y");
      if (token == "RESET") return key_of(drive::ControlAction::kReset, "R");
      if (token == "ACTIVATE") return key_of(drive::ControlAction::kActivate, "E");
      if (token == "MAP" || token == "BACK") return key_of(drive::ControlAction::kMap, "M");
      if (token == "CAMERA") return key_of(drive::ControlAction::kSwitchCamera, "V");
      if (token == "HANDBRAKE") return key_of(drive::ControlAction::kHandbrake, "SPACE");
      if (token == "CLUTCH") return key_of(drive::ControlAction::kClutch, "SHIFT");
      if (token == "PHOTO") return key_of(drive::ControlAction::kPhotoMode, "P");
      if (token == "GAS" || token == "THROTTLE") return key_of(drive::ControlAction::kThrottle, "W");
      if (token == "BRAKE") return key_of(drive::ControlAction::kBrake, "S");
      if (token == "SHIFT UP") return key_of(drive::ControlAction::kShiftUp, "X");
      if (token == "SHIFT DN" || token == "SHIFT DOWN") return key_of(drive::ControlAction::kShiftDown, "Z");
      if (token == "STEER") {
        return key_of(drive::ControlAction::kSteerLeft, "A") + "/" + key_of(drive::ControlAction::kSteerRight, "D");
      }
      if (token == "RADIO") {
        return key_of(drive::ControlAction::kRadioPrev, ",") + "/" + key_of(drive::ControlAction::kRadioNext, ".");
      }
      if (token == "RB") {
        const std::string act = key_of(drive::ControlAction::kActivate, "E");
        return (act == "E" || act == "e") ? "TAB" : "E";
      }
      if (token == "START") return "ENTER";
      if (token == "MENU" || token == "PAUSE") return "ESC";
      return {};
    });
  }

  void notify_keyboard_or_mouse_input() {
    last_input_was_keyboard_ = true;
    ui4::set_glyph_set(ui4::GlyphSet::kKeyboard);
  }

  void notify_gamepad_input(SDL_JoystickID which, const std::vector<SDL_Gamepad*>& pads) {
    last_input_was_keyboard_ = false;
    SDL_Gamepad* matched = nullptr;
    if (which != 0) {
      for (SDL_Gamepad* pad : pads) {
        if (pad && SDL_GetGamepadID(pad) == which) {
          matched = pad;
          break;
        }
      }
    }
    if (!matched && !pads.empty()) matched = pads.front();
    if (matched) {
      ui4::set_glyph_set(glyph_set_for_gamepad(matched));
    } else {
      ui4::set_glyph_set(ui4::GlyphSet::kXbox);
    }
  }

  void set_window(SDL_Window* window) {
    native_hwnd_ = nullptr;
    if (!window) return;
#ifdef _WIN32
    native_hwnd_ =
        SDL_GetPointerProperty(SDL_GetWindowProperties(window), SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr);
#endif
  }

  void ensure_ffb_open() {
    const bool any_wheel = !wheel_joysticks_.empty() || wheel_gamepad_present_;
    if (ffb_cfg.mode == drive::WheelFfbMode::kOff || !any_wheel) {
      if (ffb_device.is_open()) {
        ffb_device.stop_all();
        ffb_device.close();
      }
      return;
    }
    if (!ffb_device.is_open() && native_hwnd_) {
      const std::string& match = !separate_wheel_cfg.ffb_device.empty() ? separate_wheel_cfg.ffb_device : ffb_device_match_;
      ffb_device.open(native_hwnd_, match);
    }
  }

  void close_non_gamepad_joysticks() {
    for (auto& w : wheel_joysticks_) {
      if (w.joy) SDL_CloseJoystick(w.joy);
    }
    wheel_joysticks_.clear();
    for (auto& r : raw_joysticks_) {
      if (r.joy) SDL_CloseJoystick(r.joy);
    }
    raw_joysticks_.clear();
  }

  void sync_wheel_devices() {
    close_non_gamepad_joysticks();
    bool pad_wheel = false;
    int count = 0;
    SDL_JoystickID* ids = SDL_GetJoysticks(&count);
    if (ids) {
      SDL_UpdateJoysticks();
      for (int i = 0; i < count; ++i) {
        if (SDL_IsGamepad(ids[i])) {
          const uint16_t vid = SDL_GetJoystickVendorForID(ids[i]);
          const uint16_t pid = SDL_GetJoystickProductForID(ids[i]);
          const char* raw_name = SDL_GetJoystickNameForID(ids[i]);
          if (is_racing_wheel_device(vid, pid, raw_name ? std::string_view(raw_name) : std::string_view{})) {
            pad_wheel = true;
          }
          continue;
        }
        if (SDL_Joystick* j = SDL_OpenJoystick(ids[i])) {
          RawJoystickEntry entry;
          entry.joy = j;
          entry.id = ids[i];
          const int n_axes = std::max(0, SDL_GetNumJoystickAxes(j));
          entry.rest_axes.resize(size_t(n_axes));
          for (int a = 0; a < n_axes; ++a) entry.rest_axes[size_t(a)] = SDL_GetJoystickAxis(j, a);
          const int n_btns = std::max(0, SDL_GetNumJoystickButtons(j));
          entry.prev_buttons.assign(size_t(n_btns), 0u);
          if (SDL_GetNumJoystickHats(j) > 0) entry.prev_hat = SDL_GetJoystickHat(j, 0);
          const uint16_t vid = SDL_GetJoystickVendor(j);
          const uint16_t pid = SDL_GetJoystickProduct(j);
          const char* raw_name = SDL_GetJoystickName(j);
          const std::string_view jname = raw_name ? std::string_view(raw_name) : std::string_view{};
          entry.is_wheel = is_racing_wheel_device(vid, pid, jname);
          if (entry.is_wheel) {
            wheel_joysticks_.push_back(std::move(entry));
          } else {
            raw_joysticks_.push_back(std::move(entry));
            std::printf("joystick fallback: %s (vid=%04x pid=%04x, %d axes, %d buttons)\n",
                        raw_name ? raw_name : "(unnamed)", unsigned(vid), unsigned(pid), n_axes, n_btns);
          }
        }
      }
      SDL_free(ids);
    }
    wheel_gamepad_present_ = pad_wheel;
    ensure_ffb_open();
  }

  void load_separate_wheel_tokens(const std::vector<std::string>& toks) {
    drive::SeparateWheelConfig cfg;
    cfg.enabled = separate_wheel_cfg.enabled;
    cfg.linear_900_deg = wheel_900_linear;
    for (size_t i = 0; i < toks.size(); ++i) {
      const std::string& t = toks[i];
      auto next_v = [&]() -> std::string { return (i + 1 < toks.size()) ? toks[++i] : std::string{}; };
      if (t == "--wheel-separate") {
        cfg.enabled = true;
      } else if (t == "--wheel-900-linear") {
        cfg.linear_900_deg = true;
      } else if (t == "--wheel-steering") {
        if (auto b = drive::parse_wheel_axis_binding(next_v())) cfg.steering = *b;
      } else if (t == "--wheel-throttle") {
        if (auto b = drive::parse_wheel_axis_binding(next_v())) cfg.throttle = *b;
      } else if (t == "--wheel-brake") {
        if (auto b = drive::parse_wheel_axis_binding(next_v())) cfg.brake = *b;
      } else if (t == "--wheel-clutch") {
        if (auto b = drive::parse_wheel_axis_binding(next_v())) cfg.clutch = *b;
      } else if (t == "--wheel-handbrake") {
        if (auto b = drive::parse_wheel_axis_binding(next_v())) cfg.handbrake = *b;
      } else if (t == "--wheel-buttons") {
        cfg.buttons = drive::parse_wheel_button_bindings(next_v());
      } else if (t == "--wheel-ffb-device") {
        cfg.ffb_device = next_v();
      }
    }
    // Sensible auto-defaults when Separate Devices is enabled without explicit axis tokens.
    if (cfg.enabled && !cfg.steering.valid() && !cfg.throttle.valid() && !cfg.brake.valid()) {
      cfg.steering = {{}, 0, drive::AxisDirection::kAuto};
      cfg.throttle = {{}, 1, drive::AxisDirection::kAuto};
      cfg.brake = {{}, 2, drive::AxisDirection::kAuto};
      cfg.clutch = {{}, 3, drive::AxisDirection::kAuto};
    }
    wheel_900_linear = cfg.linear_900_deg;
    separate_wheel_cfg = std::move(cfg);
    ensure_ffb_open();
  }

  bool has_any_raw_controller() const { return !raw_joysticks_.empty() || !wheel_joysticks_.empty(); }

  // Samples the first active unmapped (non-SDL_Gamepad) USB/BT controller.
  RawJoystickDriveOutput sample_raw_joystick_input(const drive::ControlDeadzones& dz) const {
    for (const auto& entry : raw_joysticks_) {
      if (!entry.joy) continue;
      const auto snap = snapshot_raw_joystick(entry);
      const auto sampled = sample_raw_joystick_pad(snap, dz);
      if (sampled.any_active) return sampled;
    }
    return {};
  }

  // Samples racing wheels (multi-USB Separate Devices with H-shifter/paddles or single-device wheel).
  RawJoystickDriveOutput sample_wheel_input(int current_gear = 1, const std::vector<SDL_Gamepad*>& pads = {}) {
    if (separate_wheel_cfg.enabled) {
      std::vector<drive::UsbDeviceSnapshot> devices;
      auto append_raw = [&](const RawJoystickEntry& entry) {
        if (!entry.joy) return;
        drive::UsbDeviceSnapshot d;
        const char* nm = SDL_GetJoystickName(entry.joy);
        const char* pt = SDL_GetJoystickPath(entry.joy);
        d.name = nm ? nm : "";
        d.path = pt ? pt : "";
        d.vendor = SDL_GetJoystickVendor(entry.joy);
        d.product = SDL_GetJoystickProduct(entry.joy);
        const int na = std::max(0, SDL_GetNumJoystickAxes(entry.joy));
        d.axes.resize(size_t(na));
        for (int a = 0; a < na; ++a) d.axes[size_t(a)] = SDL_GetJoystickAxis(entry.joy, a);
        d.rest_axes = entry.rest_axes;
        if (d.rest_axes.size() < d.axes.size()) d.rest_axes.resize(d.axes.size(), 0);
        const int nb = std::max(0, SDL_GetNumJoystickButtons(entry.joy));
        d.buttons.resize(size_t(nb));
        for (int b = 0; b < nb; ++b) d.buttons[size_t(b)] = SDL_GetJoystickButton(entry.joy, b) ? 1u : 0u;
        const int nh = std::max(0, SDL_GetNumJoystickHats(entry.joy));
        d.hats.resize(size_t(nh));
        for (int h = 0; h < nh; ++h) d.hats[size_t(h)] = SDL_GetJoystickHat(entry.joy, h);
        devices.push_back(std::move(d));
      };
      for (const auto& w : wheel_joysticks_) append_raw(w);
      for (const auto& r : raw_joysticks_) append_raw(r);
      for (SDL_Gamepad* pad : pads) {
        if (!pad) continue;
        SDL_Joystick* pj = SDL_GetGamepadJoystick(pad);
        if (!pj) continue;
        const uint16_t vid = SDL_GetGamepadVendor(pad);
        const uint16_t pid = SDL_GetGamepadProduct(pad);
        const char* nm = SDL_GetGamepadName(pad);
        if (!is_racing_wheel_device(vid, pid, nm ? std::string_view(nm) : std::string_view{})) continue;
        drive::UsbDeviceSnapshot d;
        d.name = nm ? nm : "";
        const char* pt = SDL_GetJoystickPath(pj);
        d.path = pt ? pt : "";
        d.vendor = vid;
        d.product = pid;
        const int na = std::max(0, SDL_GetNumJoystickAxes(pj));
        d.axes.resize(size_t(na));
        d.rest_axes.assign(size_t(na), 0);
        for (int a = 0; a < na; ++a) d.axes[size_t(a)] = SDL_GetJoystickAxis(pj, a);
        const int nb = std::max(0, SDL_GetNumJoystickButtons(pj));
        d.buttons.resize(size_t(nb));
        for (int b = 0; b < nb; ++b) d.buttons[size_t(b)] = SDL_GetJoystickButton(pj, b) ? 1u : 0u;
        const int nh = std::max(0, SDL_GetNumJoystickHats(pj));
        d.hats.resize(size_t(nh));
        for (int h = 0; h < nh; ++h) d.hats[size_t(h)] = SDL_GetJoystickHat(pj, h);
        devices.push_back(std::move(d));
      }
      const drive::SeparateWheelOutput sw = drive::evaluate_separate_wheel(separate_wheel_cfg, devices);
      if (sw.active) {
        RawJoystickDriveOutput out;
        out.input.steer = sw.steer;
        out.input.throttle = sw.throttle;
        out.input.brake = sw.brake;
        out.input.clutch = sw.clutch;
        out.input.handbrake = (sw.handbrake > 0.5);
        out.input.linear_steer = true;
        out.input.wheel_900 = sw.linear_900 || wheel_900_linear;
        out.input.shift =
            drive::resolve_wheel_shift(sw, current_gear, prev_wheel_shift_up_, prev_wheel_shift_down_);
        prev_wheel_shift_up_ = sw.shift_up;
        prev_wheel_shift_down_ = sw.shift_down;
        out.any_active = (std::fabs(out.input.steer) > 1e-3 || out.input.throttle > 1e-3 ||
                          out.input.brake > 1e-3 || out.input.clutch > 1e-3 || out.input.handbrake ||
                          out.input.shift != 0);
        return out;
      }
      prev_wheel_shift_up_ = false;
      prev_wheel_shift_down_ = false;
    }
    for (const auto& entry : wheel_joysticks_) {
      if (!entry.joy) continue;
      const auto snap = snapshot_raw_joystick(entry);
      auto sampled = sample_wheel_joystick(snap, wheel_shaping);
      sampled.input.wheel_900 = wheel_900_linear;
      // Single-device wheel shift paddles (standard HID buttons 4 = right/up, 5 = left/down).
      const bool pad_up = snap.buttons.size() >= 6 && snap.button(4);
      const bool pad_dn = snap.buttons.size() >= 6 && snap.button(5);
      if (pad_up && !prev_single_paddle_up_) sampled.input.shift = +1;
      else if (pad_dn && !prev_single_paddle_down_) sampled.input.shift = -1;
      prev_single_paddle_up_ = pad_up;
      prev_single_paddle_down_ = pad_dn;
      if (sampled.input.shift != 0) sampled.any_active = true;
      if (sampled.any_active) return sampled;
    }
    prev_single_paddle_up_ = false;
    prev_single_paddle_down_ = false;
    return {};
  }

  // Applies DualSense/DS4/SwitchPro gyro tilt steering into the live driving Input struct.
  // Returns true when gyro steering actively contributed to `in.steer`.
  bool apply_gyro_input(drive::Input& in) const {
    if (ds_cfg.gyro_steering && gyro_steer.valid()) {
      const double gsteer = double(gyro_steer.steering(ds_cfg.gyro_sensitivity_pct));
      if (std::fabs(gsteer) > 1e-4) {
        in.steer = std::clamp(in.steer + gsteer, -1.0, 1.0);
        return true;
      }
    }
    return false;
  }

  void apply_live_settings(const LiveSettings& ls, drive::DriveCamera& rig, const std::filesystem::path& log_dir) {
    wheel_shaping = ls.wheel_shaping;
    separate_wheel_cfg.enabled = ls.wheel_separate_devices;
    separate_wheel_cfg.linear_900_deg = ls.wheel_900_linear;
    wheel_900_linear = ls.wheel_900_linear;
    ffb_cfg = ls.wheel_ffb;
    ds_cfg = ls.dualsense;
    ht_cfg = ls.head_tracking;
    ht_receiver.configure(ht_cfg);
    sync_keyboard_glyph_bindings(ls.controls.keys);

    cam_editor_cfg = ls.camera_editor;
    imm_cam_cfg = ls.immersive_camera;
    rig.set_camera_editor(cam_editor_cfg);
    rig.set_immersive_camera(imm_cam_cfg);

    tel_cfg = ls.telemetry_udp;
    trainer.config.cheats_enabled = true;
    trainer.config.popularity_multiplier = ls.trainer_popularity_mult;
    if (ls.trainer_saved_road.has_value()) trainer.config.saved_map_road = ls.trainer_saved_road;
    trainer.pacing = ls.festival_pacing;
    trainer.hidden_cars = ls.hidden_cars;

    ensure_ffb_open();

    if ((trainer.config.debug_ffb_trace || ffb_cfg.record_trace) && !ffb_trace.is_recording()) {
      ffb_trace.start(log_dir);
    } else if (!trainer.config.debug_ffb_trace && !ffb_cfg.record_trace && ffb_trace.is_recording()) {
      ffb_trace.stop();
    }
    if (trainer.config.debug_telemetry_probe && !tel_probe.is_recording()) {
      tel_probe.start(log_dir / "telemetry-probe.csv");
    } else if (!trainer.config.debug_telemetry_probe && tel_probe.is_recording()) {
      tel_probe.stop();
    }
  }

  void sync_pad_capabilities(const std::vector<SDL_Gamepad*>& pads, bool force_gamepad = false) {
    ui4::GlyphSet pad_glyph = ui4::GlyphSet::kXbox;
    bool any_pad = false;
    bool pad_wheel = false;
    std::vector<SDL_JoystickID> cur_ids;
    cur_ids.reserve(pads.size());
    for (SDL_Gamepad* pad : pads) {
      if (!pad) continue;
      cur_ids.push_back(SDL_GetGamepadID(pad));
      if (!any_pad) pad_glyph = glyph_set_for_gamepad(pad);
      any_pad = true;
      const uint16_t vid = SDL_GetGamepadVendor(pad);
      const uint16_t pid = SDL_GetGamepadProduct(pad);
      const char* pname = SDL_GetGamepadName(pad);
      if (is_racing_wheel_device(vid, pid, pname ? std::string_view(pname) : std::string_view{})) {
        pad_wheel = true;
      }
      if (drive::dualsense::supports_gyro_tilt(vid, pid)) {
        const bool want_gyro = ds_cfg.gyro_steering;
        if (SDL_GamepadHasSensor(pad, SDL_SENSOR_GYRO) && SDL_GamepadHasSensor(pad, SDL_SENSOR_ACCEL)) {
          SDL_SetGamepadSensorEnabled(pad, SDL_SENSOR_ACCEL, want_gyro);
          SDL_SetGamepadSensorEnabled(pad, SDL_SENSOR_GYRO, want_gyro);
        }
      }
    }
    if (cur_ids != last_pad_ids_) {
      last_pad_ids_ = std::move(cur_ids);
      invalidate_dualsense_state();
    }
    if (pad_wheel != wheel_gamepad_present_) {
      wheel_gamepad_present_ = pad_wheel;
      ensure_ffb_open();
    }
    if (!any_pad && !has_any_raw_controller()) {
      last_input_was_keyboard_ = true;
      ui4::set_glyph_set(ui4::GlyphSet::kKeyboard);
    } else if (force_gamepad || !last_input_was_keyboard_) {
      last_input_was_keyboard_ = false;
      ui4::set_glyph_set(pad_glyph);
    }
  }

  void on_sdl_event(const SDL_Event& e, const std::vector<SDL_Gamepad*>& pads) {
    if (e.type == SDL_EVENT_WINDOW_FOCUS_LOST) {
      window_focused_ = false;
      release_all(pads);
    } else if (e.type == SDL_EVENT_WINDOW_FOCUS_GAINED) {
      window_focused_ = true;
    } else if (e.type == SDL_EVENT_GAMEPAD_SENSOR_UPDATE && ds_cfg.gyro_steering) {
      if (e.gsensor.sensor == SDL_SENSOR_ACCEL) {
        gyro_steer.on_accel(e.gsensor.data[0], e.gsensor.data[1], e.gsensor.data[2]);
      } else if (e.gsensor.sensor == SDL_SENSOR_GYRO) {
        gyro_steer.on_gyro(e.gsensor.data[0], e.gsensor.data[1], e.gsensor.data[2], e.gsensor.sensor_timestamp);
      }
    } else if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && ds_cfg.gyro_steering) {
      if (e.gbutton.button == SDL_GAMEPAD_BUTTON_TOUCHPAD || e.gbutton.button == SDL_GAMEPAD_BUTTON_MISC1) {
        gyro_steer.recenter();
      }
    }
  }

  void tick(const drive::Vehicle& v, drive::DriveCamera& rig, const std::vector<SDL_Gamepad*>& pads,
            bool driving_active, double dt_s, uint64_t now_ns, uint32_t timestamp_ms,
            double rumble_low = 0.0, double rumble_high = 0.0) {
    const bool active_drive = driving_active && window_focused_;

    // 1. OpenTrack head tracking -> DriveCamera cockpit/hood layer.
    if (ht_cfg.enabled) rig.set_head_pose(ht_receiver.current_pose());
    else rig.set_head_pose({});

    // 2. DirectInput FFB + CSV trace.
    const auto ffb_tel = drive::ffb_telemetry_from_vehicle(v, active_drive, v.lateral_g());
    const auto ffb_forces = ffb_solver.step(ffb_tel, ffb_cfg, dt_s);
    if (ffb_device.is_open()) ffb_device.apply(ffb_forces);
    if (ffb_trace.is_recording()) ffb_trace.record(v.time(), ffb_cfg.mode, ffb_tel, ffb_forces);

    // 3. DualSense adaptive triggers & RPM/Player lightbar.
    const bool pedal_swapped = v.pedal_swap_active();
    auto ds_tel = drive::dualsense::telemetry_from_vehicle(v);
    ds_tel.pedal_swap = pedal_swapped;
    ds_tel.has_pedal_swap = true;
    drive::dualsense::TriggerInputs ti;
    ti.driving = active_drive;
    // Vehicle::shape_input() already swaps shaped_input() when pedal_swap_active(),
    // whereas TriggerInputs expects physical L2 (brake) and R2 (throttle) deflections.
    ti.brake = static_cast<float>(pedal_swapped ? v.shaped_input().throttle : v.shaped_input().brake);
    ti.throttle = static_cast<float>(pedal_swapped ? v.shaped_input().brake : v.shaped_input().throttle);
    ti.motor_low = static_cast<float>(rumble_low);
    ti.motor_high = static_cast<float>(rumble_high);
    ti.telemetry = &ds_tel;
    const auto wanted_fx = ds_model.step(ti, ds_cfg, dt_s);
    drive::dualsense::EffectPayload payload{};
    const bool send_fx = ds_channel.update(wanted_fx, now_ns, &payload);
    const bool blink = ((now_ns / 80000000ULL) & 1ULL) == 0ULL;
    const auto led = drive::dualsense::lightbar_colour(ds_cfg.lightbar_mode, 0, ds_tel.rpm, ds_tel.redline_rpm,
                                                       active_drive, blink);
    const bool send_led = !led_set_ || led != last_led_;
    for (SDL_Gamepad* pad : pads) {
      if (!pad) continue;
      if (!drive::dualsense::is_dualsense(SDL_GetGamepadVendor(pad), SDL_GetGamepadProduct(pad))) continue;
      if (send_fx) SDL_SendGamepadEffect(pad, payload.data(), int(payload.size()));
      if (send_led) SDL_SetGamepadLED(pad, led.r, led.g, led.b);
    }
    if (send_led) {
      last_led_ = led;
      led_set_ = true;
    }

    // 4. UDP Telemetry Out (FM7 311B / FH4/5 324B) + probe CSV.
    if (tel_cfg.enabled || tel_probe.is_recording()) {
      const auto sample = tel_sampler.build(v, active_drive, dt_s, tel_cfg.moving_only);
      if (tel_cfg.enabled) tel_sender.send(tel_cfg, sample, timestamp_ms);
      if (tel_probe.is_recording()) tel_probe.record(timestamp_ms, sample);
    }
  }

  void release_all(const std::vector<SDL_Gamepad*>& pads) {
    ffb_device.stop_all();
    const auto slack = ds_channel.force_release(0);
    for (SDL_Gamepad* pad : pads) {
      if (!pad) continue;
      if (drive::dualsense::is_dualsense(SDL_GetGamepadVendor(pad), SDL_GetGamepadProduct(pad))) {
        SDL_SendGamepadEffect(pad, slack.data(), int(slack.size()));
        SDL_SetGamepadLED(pad, 0, 64, 255);
      }
    }
  }

  void shutdown(const std::vector<SDL_Gamepad*>& pads) {
    release_all(pads);
    ffb_device.close();
    close_non_gamepad_joysticks();
    ffb_trace.stop();
    ht_receiver.stop();
    tel_sender.close();
    tel_probe.stop();
  }
};

}  // namespace carview
