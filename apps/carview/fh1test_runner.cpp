#include "fh1test_runner.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>

#include "drive_helpers_runtime.h"
#include "drive_session.h"
#include "hud_screen.h"
#include "pause_screen.h"
#include "shift/core/io_utils.h"
#include "shift/core/string_utils.h"

namespace carview {
namespace {

constexpr double kRadToDeg = 180.0 / 3.14159265358979323846;

bool parse_u64(const std::string& s, int base, uint64_t& out) {
  if (s.empty() || s[0] == '-' || s[0] == '+') return false;
  char* end = nullptr;
  errno = 0;
  const unsigned long long v = std::strtoull(s.c_str(), &end, base);
  if (errno != 0 || !end || *end != '\0') return false;
  out = uint64_t(v);
  return true;
}

bool parse_i64(const std::string& s, int64_t& out) {
  if (s.empty()) return false;
  char* end = nullptr;
  errno = 0;
  const long long v = std::strtoll(s.c_str(), &end, 10);
  if (errno != 0 || !end || *end != '\0') return false;
  out = int64_t(v);
  return true;
}

bool valid_ident(std::string_view s) {
  return !s.empty() && std::all_of(s.begin(), s.end(), [](char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_';
  });
}

using shift::core::json_escape;

bool read_file_text(const std::filesystem::path& path, std::string& out, std::string& error) {
  if (shift::core::read_text_file(path, out)) return true;
  error = "cannot open file: " + path.string();
  return false;
}

bool open_output_file(const std::filesystem::path& path, std::ofstream& out, const char* what, std::string& error) {
  if (path.has_parent_path()) {
    std::error_code ec;
    std::filesystem::create_directories(path.parent_path(), ec);
  }
  out.open(path, std::ios::binary);
  if (!out) {
    error = std::string("cannot write ") + what + ": " + path.string();
    return false;
  }
  return true;
}

void skip_ws(std::string_view s, size_t& pos) {
  while (pos < s.size() && std::isspace(static_cast<unsigned char>(s[pos]))) ++pos;
}

bool find_json_key(std::string_view json, std::string_view key, size_t& val_pos) {
  const std::string needle = "\"" + std::string(key) + "\"";
  for (size_t pos = 0; (pos = json.find(needle, pos)) != std::string_view::npos;) {
    pos += needle.size();
    skip_ws(json, pos);
    if (pos < json.size() && json[pos] == ':') {
      ++pos;
      skip_ws(json, pos);
      val_pos = pos;
      return true;
    }
  }
  return false;
}

bool parse_json_number(std::string_view json, size_t& pos, double& out) {
  skip_ws(json, pos);
  if (pos >= json.size()) return false;
  char* end = nullptr;
  const double v = std::strtod(json.data() + pos, &end);
  if (!end || end == json.data() + pos || !std::isfinite(v)) return false;
  pos = size_t(end - json.data());
  out = v;
  return true;
}

bool parse_json_vec3(std::string_view json, std::string_view key, std::array<double, 3>& out) {
  size_t pos = 0;
  if (!find_json_key(json, key, pos) || pos >= json.size() || json[pos] != '[') return false;
  ++pos;
  for (int i = 0; i < 3; ++i) {
    if (!parse_json_number(json, pos, out[size_t(i)])) return false;
    skip_ws(json, pos);
    if (i < 2) {
      if (pos >= json.size() || json[pos] != ',') return false;
      ++pos;
    }
  }
  skip_ws(json, pos);
  return pos < json.size() && json[pos] == ']';
}

bool parse_json_scalar(std::string_view json, std::string_view key, double& out) {
  size_t pos = 0;
  return find_json_key(json, key, pos) && parse_json_number(json, pos, out);
}

const char* ui_kind_name(uint32_t kind) {
  static constexpr const char* kNames[] = {"round_rect", "line", "arc", "glyph", "image", "image_masked"};
  return kind < 6 ? kNames[kind] : "unknown";
}

uint16_t button_mask_for(drive::PadControl ctrl) {
  static constexpr uint16_t kMasks[size_t(drive::PadControl::kCount)] = {
      0u, kXInputA,    kXInputB,      kXInputX,        kXInputY,        kXInputLB,        kXInputRB,     0u,
      0u, kXInputBack, kXInputDPadUp, kXInputDPadDown, kXInputDPadLeft, kXInputDPadRight, kXInputLThumb, kXInputRThumb};
  const size_t i = size_t(ctrl);
  return i < size_t(drive::PadControl::kCount) ? kMasks[i] : 0u;
}

double pad_control_axis(const Fh1TestGamepad& pad, drive::PadControl ctrl, double dz_in, double dz_out) {
  if (ctrl == drive::PadControl::kLeftTrigger)
    return drive::apply_deadzone_unsigned(double(pad.left_trigger) / 255.0, dz_in, dz_out);
  if (ctrl == drive::PadControl::kRightTrigger)
    return drive::apply_deadzone_unsigned(double(pad.right_trigger) / 255.0, dz_in, dz_out);
  return (pad.buttons & button_mask_for(ctrl)) != 0 ? 1.0 : 0.0;
}

}  // namespace

const char* fh1test_wait_condition_name(Fh1TestWaitStep::Condition c) {
  static constexpr const char* kNames[] = {"vehicle", "freeroam", "vehicle-moved",
                                           "movie",   "file",     "rally-stage-saved"};
  const size_t idx = size_t(c);
  return idx < 6 ? kNames[idx] : "vehicle";
}

Fh1TestGamepad Fh1TestScript::sample_input(uint64_t frame) const {
  Fh1TestGamepad active{};
  for (const auto& step : inputs) {
    if (step.frame > frame) break;
    active = step.pad;
  }
  return active;
}

bool parse_fh1test_script(std::string_view text, Fh1TestScript& out, std::string& error) {
  out = Fh1TestScript{};
  std::istringstream in{std::string(text)};
  std::string line;
  if (!std::getline(in, line)) {
    error = "empty .fh1test script";
    return false;
  }
  if (!line.empty() && line.back() == '\r') line.pop_back();
  if (line != "pinyon-shift-fh1-render-test-v1") {
    error = "unsupported .fh1test header (expected pinyon-shift-fh1-render-test-v1)";
    return false;
  }

  bool seen_clock = false, seen_stop = false;
  size_t line_no = 1;
  auto fail = [&](const std::string& msg) {
    error = "line " + std::to_string(line_no) + ": " + msg;
    return false;
  };

  while (std::getline(in, line)) {
    ++line_no;
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (line.rfind("# clock-hz ", 0) == 0) {
      uint64_t hz = 0;
      if (seen_clock || !parse_u64(line.substr(11), 10, hz) || hz == 0 || hz > 240) return fail("invalid # clock-hz");
      out.clock_hz = uint32_t(hz);
      seen_clock = true;
      continue;
    }
    if (line.empty() || line[0] == '#') continue;

    std::istringstream row(line);
    std::string cmd;
    if (!(row >> cmd)) continue;

    if (cmd == "input") {
      std::string sf, sb, slt, srt, slx, sly, srx, sry, extra;
      if (!(row >> sf >> sb >> slt >> srt >> slx >> sly >> srx >> sry) || (row >> extra))
        return fail("input expects 8 arguments");
      uint64_t frame = 0, btn = 0, lt = 0, rt = 0;
      int64_t lx = 0, ly = 0, rx = 0, ry = 0;
      if (!parse_u64(sf, 10, frame) || !parse_u64(sb, 16, btn) || !parse_u64(slt, 10, lt) || !parse_u64(srt, 10, rt) ||
          !parse_i64(slx, lx) || !parse_i64(sly, ly) || !parse_i64(srx, rx) || !parse_i64(sry, ry))
        return fail("invalid input value");
      if ((!out.inputs.empty() && frame <= out.inputs.back().frame) || btn > 0xFFFFu || lt > 255u || rt > 255u ||
          lx < -32768 || lx > 32767 || ly < -32768 || ly > 32767 || rx < -32768 || rx > 32767 || ry < -32768 ||
          ry > 32767)
        return fail("input out of range or order");
      out.inputs.push_back(
          {frame, {uint16_t(btn), uint8_t(lt), uint8_t(rt), int16_t(lx), int16_t(ly), int16_t(rx), int16_t(ry)}});
    } else if (cmd == "wait") {
      std::string sf, smax, cond, arg, extra;
      Fh1TestWaitStep w;
      if (!(row >> sf >> smax >> cond) || !parse_u64(sf, 10, w.frame) || !parse_u64(smax, 10, w.max_frames) ||
          w.frame == 0 || w.max_frames == 0)
        return fail("invalid wait header");
      if (cond == "vehicle")
        w.condition = Fh1TestWaitStep::Condition::kVehicle;
      else if (cond == "freeroam")
        w.condition = Fh1TestWaitStep::Condition::kFreeRoam;
      else if (cond == "rally-stage-saved")
        w.condition = Fh1TestWaitStep::Condition::kRallyStageSaved;
      else if (cond == "vehicle-moved" && (row >> arg)) {
        uint64_t dist = 0;
        if (!parse_u64(arg, 10, dist) || dist == 0) return fail("invalid vehicle-moved distance");
        w.condition = Fh1TestWaitStep::Condition::kVehicleMoved;
        w.distance_m = double(dist);
        w.argument = arg;
      } else if (cond == "movie" && (row >> arg)) {
        w.condition = Fh1TestWaitStep::Condition::kMovie;
        w.argument = arg;
      } else if (cond == "file" && (row >> arg)) {
        w.condition = Fh1TestWaitStep::Condition::kFile;
        w.argument = arg;
      } else {
        return fail("unknown wait condition '" + cond + "'");
      }
      if ((row >> extra) || (!out.waits.empty() && w.frame <= out.waits.back().frame))
        return fail("wait trailing token or non-increasing frame");
      out.waits.push_back(std::move(w));
    } else if (cmd == "capture") {
      std::string sf, name, extra;
      uint64_t frame = 0;
      if (!(row >> sf >> name) || (row >> extra) || !parse_u64(sf, 10, frame) || frame == 0 || !valid_ident(name) ||
          (!out.captures.empty() && frame <= out.captures.back().frame))
        return fail("invalid capture command");
      out.captures.push_back({frame, std::move(name)});
    } else if (cmd == "audiocapture") {
      std::string sf, extra;
      uint64_t frame = 0;
      if (!(row >> sf) || (row >> extra) || !parse_u64(sf, 10, frame)) return fail("invalid audiocapture command");
      out.has_audio_capture = true;
      out.audio_capture_frame = frame;
    } else if (cmd == "stop") {
      std::string sf, extra;
      uint64_t frame = 0;
      if (seen_stop || !(row >> sf) || (row >> extra) || !parse_u64(sf, 10, frame) || frame == 0)
        return fail("invalid stop command");
      out.stop_frame = frame;
      seen_stop = true;
    } else if (cmd == "cvar" || cmd == "hostkey" || cmd == "hostclick" || cmd == "xamdialog" || cmd == "mark" ||
               cmd == "scanpoke" || cmd == "snapshot" || cmd == "poke") {
      continue;  // Valid horizon1-recomp host-only commands; safely ignored here.
    } else {
      return fail("unknown command '" + cmd + "'");
    }
  }

  if (out.inputs.empty() || out.inputs.front().frame != 0) {
    error = ".fh1test must start with input frame 0";
    return false;
  }
  if (!seen_stop || (!out.captures.empty() && out.stop_frame <= out.captures.back().frame)) {
    error = ".fh1test stop frame must follow every capture";
    return false;
  }
  return true;
}

bool load_fh1test_script(const std::filesystem::path& path, Fh1TestScript& out, std::string& error) {
  std::string text;
  return read_file_text(path, text, error) && parse_fh1test_script(text, out, error);
}

drive::CameraView Fh1CameraLock::to_camera_view() const {
  auto norm = [](std::array<double, 3> v, std::array<double, 3> fb) {
    const double n = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    return n > 1e-9 ? std::array<double, 3>{v[0] / n, v[1] / n, v[2] / n} : fb;
  };
  drive::CameraView cv{};
  cv.eye = eye;
  cv.forward = norm(forward, {0.0, 0.0, 1.0});
  cv.up = norm(up, {0.0, 1.0, 0.0});
  cv.fov_degrees = std::clamp(vfov_deg, 10.0, 140.0);
  cv.near_clip = std::max(0.01, near_z);
  return cv;
}

bool parse_camera_lock_json(std::string_view json, Fh1CameraLock& out, std::string& error) {
  out = Fh1CameraLock{};
  if (!parse_json_vec3(json, "eye", out.eye)) {
    error = "camera-lock JSON missing 'eye'";
    return false;
  }
  if (!parse_json_vec3(json, "forward", out.forward)) {
    error = "camera-lock JSON missing 'forward'";
    return false;
  }
  (void)parse_json_vec3(json, "up", out.up);
  (void)parse_json_scalar(json, "vfov_deg", out.vfov_deg);
  (void)parse_json_scalar(json, "near_z", out.near_z);
  (void)parse_json_scalar(json, "far_z", out.far_z);
  out.has_tod = parse_json_scalar(json, "tod_s", out.tod_s);
  return true;
}

bool load_camera_lock_json(const std::filesystem::path& path, Fh1CameraLock& out, std::string& error) {
  std::string text;
  return read_file_text(path, text, error) && parse_camera_lock_json(text, out, error);
}

void xinput_to_drive_input(const Fh1TestGamepad& pad, uint16_t prev_buttons, const drive::ControlSettings& controls,
                           drive::Input& out_input, double& out_look_yaw, bool& out_switch_camera_edge) {
  out_input = drive::Input{};
  const auto layout = drive::apply_handbrake_clutch_swap(drive::default_controller_layout(controls.layout_id),
                                                         controls.switch_handbrake_clutch);
  const auto& dz = controls.deadzones;

  out_input.steer = drive::apply_deadzone_signed(std::clamp(double(pad.thumb_lx) / 32767.0, -1.0, 1.0),
                                                 dz.steering_inside, dz.steering_outside);
  out_input.throttle = pad_control_axis(pad, layout.control_for("Gas"), dz.throttle_inside, dz.throttle_outside);
  out_input.brake = pad_control_axis(pad, layout.control_for("Brake"), dz.brake_inside, dz.brake_outside);
  out_input.handbrake =
      pad_control_axis(pad, layout.control_for("Handbrake"), dz.handbrake_inside, dz.handbrake_outside) > 0.5;
  out_input.clutch = pad_control_axis(pad, layout.control_for("Clutch"), dz.clutch_inside, dz.clutch_outside);

  const uint16_t rising = uint16_t(pad.buttons & ~prev_buttons);
  const bool up_edge = (rising & button_mask_for(layout.control_for("ShiftUp"))) != 0;
  const bool dn_edge = (rising & button_mask_for(layout.control_for("ShiftDown"))) != 0;
  out_input.shift = up_edge ? +1 : (dn_edge ? -1 : 0);
  out_switch_camera_edge = (rising & button_mask_for(layout.control_for("SwitchCamera"))) != 0;

  const double rx = std::clamp(double(pad.thumb_rx) / 32767.0, -1.0, 1.0);
  const double ry = std::clamp(double(pad.thumb_ry) / 32767.0, -1.0, 1.0);
  out_look_yaw = drive::right_stick_look_target(rx, -ry);  // XInput +Y up -> SDL +Y down
}

std::string format_physics_jsonl_line(const drive::Vehicle& vehicle, const drive::Input& input, uint64_t frame,
                                      double t_s) {
  const drive::Vec3 pos = vehicle.position(), vel = vehicle.velocity();
  const drive::Vec3 fwd = drive::rotate(vehicle.orientation(), {0.0, 0.0, 1.0});
  const drive::Vec3 up = drive::rotate(vehicle.orientation(), {0.0, 1.0, 0.0});
  const auto& w = vehicle.wheels();
  char buf[1024];
  std::snprintf(buf, sizeof(buf),
                "{\"t_s\":%.6f,\"frame\":%llu,\"x\":%.5f,\"y\":%.5f,\"z\":%.5f,"
                "\"vx\":%.5f,\"vy\":%.5f,\"vz\":%.5f,\"speed_mps\":%.5f,\"yaw_deg\":%.4f,"
                "\"forward\":[%.5f,%.5f,%.5f],\"up\":[%.5f,%.5f,%.5f],"
                "\"rpm\":%.2f,\"gear\":%d,\"gas\":%.4f,\"brake\":%.4f,\"steer\":%.4f,"
                "\"clutch\":%.4f,\"handbrake\":%.4f,"
                "\"wheel_susp\":[%.5f,%.5f,%.5f,%.5f],\"wheel_slip_ratio\":[%.5f,%.5f,%.5f,%.5f],"
                "\"wheel_slip_angle\":[%.5f,%.5f,%.5f,%.5f],\"wheel_load\":[%.2f,%.2f,%.2f,%.2f],"
                "\"surfaces\":[%d,%d,%d,%d],\"contact\":[%d,%d,%d,%d]}",
                t_s, static_cast<unsigned long long>(frame), pos.x, pos.y, pos.z, vel.x, vel.y, vel.z, vehicle.speed(),
                std::atan2(fwd.x, fwd.z) * kRadToDeg, fwd.x, fwd.y, fwd.z, up.x, up.y, up.z, vehicle.rpm(),
                vehicle.gear(), input.throttle, input.brake, input.steer, input.clutch, input.handbrake ? 1.0 : 0.0,
                w[0].compression, w[1].compression, w[2].compression, w[3].compression, w[0].slip_ratio,
                w[1].slip_ratio, w[2].slip_ratio, w[3].slip_ratio, w[0].slip_angle, w[1].slip_angle, w[2].slip_angle,
                w[3].slip_angle, w[0].load, w[1].load, w[2].load, w[3].load, w[0].surface, w[1].surface, w[2].surface,
                w[3].surface, w[0].contact ? 1 : 0, w[1].contact ? 1 : 0, w[2].contact ? 1 : 0, w[3].contact ? 1 : 0);
  return std::string(buf);
}

bool write_ui_tree_json(const std::filesystem::path& path, std::string_view capture_name, uint64_t frame,
                        uint32_t width, uint32_t height, std::span<const ui::Instance> items, std::string& error) {
  std::ofstream out;
  if (!open_output_file(path, out, "UI tree JSON", error)) return false;
  out << "{\n  \"schema\": \"shift-engine.ui-tree.v1\",\n  \"capture\": \"" << json_escape(capture_name)
      << "\",\n  \"frame\": " << frame << ",\n  \"width\": " << width << ",\n  \"height\": " << height
      << ",\n  \"item_count\": " << items.size() << ",\n  \"items\": [\n";
  for (size_t i = 0; i < items.size(); ++i) {
    const auto& it = items[i];
    char tex_id[96] = "", row[512];
    if (it.kind == ui::kImage || it.kind == ui::kImageMasked)
      std::snprintf(tex_id, sizeof(tex_id), "atlas:%.4f,%.4f,%.4f,%.4f", it.q[0], it.q[1], it.q[2], it.q[3]);
    std::snprintf(row, sizeof(row),
                  "    {\"index\":%zu,\"kind\":\"%s\",\"x0\":%.2f,\"y0\":%.2f,\"x1\":%.2f,\"y1\":%.2f,"
                  "\"screen_bbox\":[%.2f,%.2f,%.2f,%.2f],\"color\":\"0x%08X\",\"opacity\":%.4f,"
                  "\"text\":\"\",\"texture_id\":\"%s\"}%s\n",
                  i, ui_kind_name(it.kind), it.rect[0], it.rect[1], it.rect[2], it.rect[3], it.rect[0], it.rect[1],
                  it.rect[2], it.rect[3], it.color, double((it.color >> 24) & 0xFFu) / 255.0, tex_id,
                  (i + 1 < items.size()) ? "," : "");
    out << row;
  }
  out << "  ]\n}\n";
  return bool(out);
}

bool write_ui_alpha_mask_png(const std::filesystem::path& path, uint32_t width, uint32_t height,
                             std::span<const ui::Instance> items, std::string& error) {
  if (width == 0 || height == 0) {
    error = "invalid mask dimensions";
    return false;
  }
  if (path.has_parent_path()) {
    std::error_code ec;
    std::filesystem::create_directories(path.parent_path(), ec);
  }
  const size_t pixels = size_t(width) * size_t(height);
  std::vector<uint8_t> raster(pixels * 4, 0u), mask(pixels * 4, 0u);
  const bool no_cpu_atlas = ui::gpu_atlas_mode() || ui::atlas_cpu_bytes() == 0;
  if (!items.empty() && !no_cpu_atlas) ui::rasterize(items, raster, width, height);
  if (!items.empty() && no_cpu_atlas) {
    std::vector<ui::Instance> shapes;
    for (const ui::Instance& it : items) {
      if (it.kind != ui::kImage && it.kind != ui::kImageMasked) {
        shapes.push_back(it);
        continue;
      }
      if ((it.color >> 24) == 0u) continue;
      const int x0 = std::max(0, int(std::floor(it.rect[0]))), y0 = std::max(0, int(std::floor(it.rect[1])));
      const int x1 = std::min(int(width), int(std::ceil(it.rect[2]))),
                y1 = std::min(int(height), int(std::ceil(it.rect[3])));
      for (int y = y0; y < y1; ++y)
        for (int x = x0; x < x1; ++x) raster[(size_t(y) * width + size_t(x)) * 4 + 3] = 255u;
    }
    if (!shapes.empty()) ui::rasterize(shapes, raster, width, height);
  }
  for (size_t i = 0; i < pixels; ++i) {
    const uint8_t* s = &raster[i * 4];
    const uint8_t v = (s[3] > 0 || s[0] > 0 || s[1] > 0 || s[2] > 0) ? 255u : 0u;
    mask[i * 4 + 0] = mask[i * 4 + 1] = mask[i * 4 + 2] = v;
    mask[i * 4 + 3] = 255u;
  }
  if (!write_png(path.string(), width, height, 4, mask.data())) {
    error = "cannot write UI alpha mask PNG: " + path.string();
    return false;
  }
  return true;
}

bool write_fh1test_result_json(const std::filesystem::path& path, const Fh1TestResultSummary& s, std::string& error) {
  std::ofstream out;
  if (!open_output_file(path, out, "result JSON", error)) return false;
  out << "{\n  \"schema\": \"shift-engine.fh1test-result.v1\",\n  \"script\": \"" << json_escape(s.script_path)
      << "\",\n  \"game_id\": \"" << json_escape(s.game_id) << "\",\n  \"car\": \"" << json_escape(s.car)
      << "\",\n  \"parity_retail\": " << (s.parity_retail ? "true" : "false")
      << ",\n  \"camera_locked\": " << (s.camera_locked ? "true" : "false") << ",\n  \"clock_hz\": " << s.clock_hz
      << ",\n  \"width\": " << s.width << ",\n  \"height\": " << s.height << ",\n  \"fps_cap\": " << s.fps_cap
      << ",\n  \"stop_frame\": " << s.stop_frame << ",\n  \"total_ticks\": " << s.total_ticks
      << ",\n  \"physics_jsonl\": \"" << json_escape(s.physics_jsonl_path) << "\",\n  \"audio_wav\": \""
      << json_escape(s.audio_wav_path) << "\",\n  \"waits\": [\n";
  for (size_t i = 0; i < s.waits.size(); ++i) {
    const auto& w = s.waits[i];
    out << "    {\"frame\": " << w.frame << ", \"condition\": \"" << json_escape(w.condition)
        << "\", \"elapsed_frames\": " << w.elapsed_frames << ", \"timed_out\": " << (w.timed_out ? "true" : "false")
        << "}" << (i + 1 < s.waits.size() ? "," : "") << "\n";
  }
  out << "  ],\n  \"captures\": [\n";
  for (size_t i = 0; i < s.captures.size(); ++i) {
    const auto& c = s.captures[i];
    char pose_buf[256];
    std::snprintf(pose_buf, sizeof(pose_buf), "{\"x\":%.5f,\"y\":%.5f,\"z\":%.5f,\"yaw_deg\":%.4f,\"speed_mps\":%.5f}",
                  c.pos[0], c.pos[1], c.pos[2], c.yaw_deg, c.speed_mps);
    out << "    {\"frame\": " << c.frame << ", \"name\": \"" << json_escape(c.name) << "\", \"t_s\": " << c.t_s
        << ", \"png\": \"" << json_escape(c.png_path) << "\", \"ui_json\": \"" << json_escape(c.ui_json_path)
        << "\", \"mask_png\": \"" << json_escape(c.mask_png_path) << "\", \"vehicle_pose\": " << pose_buf << "}"
        << (i + 1 < s.captures.size() ? "," : "") << "\n";
  }
  out << "  ]\n}\n";
  return bool(out);
}

namespace {

void dispatch_fh1test_map_input(DriveSession& s, const Fh1TestGamepad& pad, uint16_t pressed, double dt) {
  if ((pressed & (kXInputB | kXInputBack | kXInputStart)) != 0u) return s.close_map();
  if ((pressed & kXInputA) != 0u) {
    s.map_route_to_selected();
    s.map_dirty = true;
    return;
  }
  if ((pressed & kXInputY) != 0u) {
    const drive::Vec3 at = s.vehicle.position();
    s.map_cam.pan_direct(at.x - s.map_cx, at.z - s.map_cz);
    s.map_cx = s.map_cam.cx(), s.map_cz = s.map_cam.cz(), s.map_dirty = true;
    return s.update_map_selection();
  }
  float cur_x = float(drive::apply_deadzone_signed(double(pad.thumb_lx) / 32767.0, 0.16, 0.96));
  float cur_y = float(drive::apply_deadzone_signed(-double(pad.thumb_ly) / 32767.0, 0.16, 0.96));
  float zoom = float(drive::apply_deadzone_signed(double(pad.thumb_ry) / 32767.0, 0.20, 0.96));
  if ((pad.buttons & kXInputDPadLeft) != 0u) cur_x -= 1.0f;
  if ((pad.buttons & kXInputDPadRight) != 0u) cur_x += 1.0f;
  if ((pad.buttons & kXInputDPadUp) != 0u) cur_y -= 1.0f;
  if ((pad.buttons & kXInputDPadDown) != 0u) cur_y += 1.0f;
  s.map_screen_step(dt, std::clamp(cur_x, -1.0f, 1.0f), std::clamp(cur_y, -1.0f, 1.0f), std::clamp(zoom, -1.0f, 1.0f));
}

void dispatch_fh1test_pause_input(DriveSession& s, uint16_t pressed) {
  using PScreen = PauseMenu::Screen;
  const bool on_rows = (s.menu.screen == PScreen::kList);
  const bool on_diff = on_rows && (s.menu.selected_action() == PauseMenu::kDifficulty);
  const int n_sp = s.app.have_skills_data ? int(s.app.skills_data.sponsor_challenges.size()) : 0;
  if ((pressed & kXInputStart) != 0u) {
    s.menu.open = false;
    s.menu.screen = PScreen::kList;
    s.app.audio_host.trigger_ui(audio::UiCue::kUnPause);
  } else if ((pressed & kXInputB) != 0u) {
    s.pause_back();
  } else if ((pressed & (kXInputDPadUp | kXInputDPadDown)) != 0u) {
    const int dir = (pressed & kXInputDPadUp) != 0u ? -1 : 1;
    if (on_rows)
      s.menu.move(dir);
    else if (s.menu.screen == PScreen::kSponsorChallenges && n_sp > 0)
      s.menu.sponsor_selected = wrap_row(s.menu.sponsor_selected, dir, n_sp);
  } else if (on_diff && (pressed & (kXInputDPadLeft | kXInputDPadRight)) != 0u) {
    s.cycle_difficulty((pressed & kXInputDPadLeft) != 0u ? -1 : 1);
  } else if ((pressed & kXInputA) != 0u) {
    if (s.menu.screen == PScreen::kConfirm)
      s.confirm_pause_popup();
    else if (s.menu.screen == PScreen::kOffline)
      s.pause_back();
    else if (on_rows)
      s.choose();
  }
}

void update_fh1test_world_marker(DriveSession& s, const ShowroomFrame& cam_frame) {
  s.world_marker = WorldMarkerHud{};
  if (!s.map_open) s.active_trigger = WorldTrigger{};
  if (s.app.race || s.app.show_title || s.menu.open || s.map_open ||
      (!s.app.have_career_catalog && !s.app.have_outposts) || s.app.width == 0 || s.app.height == 0)
    return;
  const drive::Vec3 at = s.vehicle.position();
  if (s.app.have_career_catalog)
    s.active_trigger = select_world_trigger(s.app.career_catalog, s.app.career, s.app.collected_wristband,
                                            s.app.current_pop_rank(), at.x, at.z);
  if (s.app.have_outposts) {
    for (const auto& op : s.app.outposts.outposts) {
      const double d = std::hypot(op.trigger.x - at.x, op.trigger.z - at.z);
      if (d > std::max(160.0, op.discovery_radius)) continue;
      const bool in_r = d <= op.trigger_radius;
      if (s.active_trigger.kind != WorldTrigger::kNone && !(in_r && !s.active_trigger.in_range) &&
          !(in_r == s.active_trigger.in_range && d < s.active_trigger.dist))
        continue;
      s.active_trigger = WorldTrigger{WorldTrigger::kOutpost, nullptr, nullptr, nullptr, in_r, d, &op};
    }
  }
  if (s.active_trigger.kind == WorldTrigger::kNone) return;
  std::array<double, 3> p{};
  if (s.active_trigger.kind == WorldTrigger::kOutpost && s.active_trigger.outpost) {
    const auto& op = *s.active_trigger.outpost;
    p = {op.trigger.x, op.trigger.y, op.trigger.z};
    int done_st = 0;
    for (const auto& mid : op.mission_ids) done_st += s.app.outpost_progress.is_stunt_completed(mid);
    s.world_marker.is_festival = true, s.world_marker.title = op.display_name;
    s.world_marker.subtitle = "HORIZON OUTPOST  \xE2\x80\xA2  PR STUNTS " + std::to_string(done_st) + "/" +
                              std::to_string(op.mission_ids.size());
    s.world_marker.prompt = "ENTER OUTPOST HUB";
    s.world_marker.badge = s.app.outpost_progress.is_outpost_discovered(op.id) ? "HUB" : "NEW";
  } else if (s.active_trigger.site) {
    p = s.active_trigger.site->pos;
    s.world_marker.is_festival = true, s.world_marker.title = s.active_trigger.site->name;
    s.world_marker.subtitle = "HORIZON FESTIVAL", s.world_marker.prompt = "ENTER NOW";
  } else if (s.active_trigger.hub) {
    p = s.active_trigger.hub->trigger_pos;
    s.world_marker.title = "STREET RACE HUB " + std::to_string(s.active_trigger.hub->id);
    s.world_marker.subtitle = "STREET RACING", s.world_marker.prompt = "ENTER HUB";
  } else if (s.active_trigger.event) {
    const auto& ev = *s.active_trigger.event;
    p = ev.trigger_pos;
    const std::string ename = game_text(ev.name_ref);
    s.world_marker.title = (!ename.empty() && ename.rfind("_&", 0) != 0) ? ename : ev.horizon_id;
    s.world_marker.eligible = true;
    s.world_marker.subtitle = std::string(race::CareerCatalog::event_style_label(ev)) + "  \xE2\x80\xA2  " +
                              thousands(int64_t(ev.cash_prize)) + " Cr";
    s.world_marker.prompt = text_of(hud_text::kEnterNow);
    s.world_marker.sponsor = event_sponsor(ev.event_id);
    if (!s.world_marker.sponsor.empty()) {
      s.world_marker.title = event_name_without_sponsor(s.world_marker.title, s.world_marker.sponsor);
      s.world_marker.prompt = text_of(hud_text::kSignMeUp);
    }
    s.world_marker.icon = std::string("ICONS/ACTIVATIONZONEICONS/") + (ev.laps > 1 ? "CIRCUIT" : "P2P") +
                          std::to_string(std::clamp(ev.level + 1, 0, 7));
  }
  const float fw = float(s.app.width), fh = float(s.app.height);
  float sx = 0.5f * fw, sy = 0.35f * fh;
  const bool on = project_world_point(cam_frame, s.info, s.vehicle, p[0], p[1] + 2.6, p[2], fw, fh, sx, sy);
  if (on || s.active_trigger.in_range) {
    s.world_marker.visible = true, s.world_marker.in_range = s.active_trigger.in_range;
    s.world_marker.screen_x = on ? sx : 0.5f * fw, s.world_marker.screen_y = on ? sy : 0.32f * fh;
    s.world_marker.distance_m = s.active_trigger.dist;
  }
}

void fill_fh1test_player_bar(DriveSession& s, DriveHud& d) {
  d.car_name = car_name(s.app.car);
  if (!s.app.wristbands.levels.empty() && !s.app.campaign.ftc_active()) {
    const int cur = std::clamp(s.app.collected_wristband, 0, int(s.app.wristbands.levels.size()) - 1);
    const int pend = s.app.have_career_catalog ? s.app.career_catalog.pending_wristband(s.app.career.wristband_points,
                                                                                        s.app.collected_wristband)
                                               : -1;
    d.band_points = s.app.career.wristband_points, d.band_lo = s.app.wristbands.levels[size_t(cur)].first;
    d.band_hi = size_t(cur + 1) < s.app.wristbands.levels.size() ? s.app.wristbands.levels[size_t(cur + 1)].first : -1;
    d.band_name = game_text(s.app.wristbands.levels[size_t(cur)].second) + " WRISTBAND";
    d.band_level = cur + 1, d.band_collect_ready = pend >= 0;
    const int nxt = pend >= 0 ? pend : (cur + 1);
    if (nxt >= 0 && size_t(nxt) < s.app.wristbands.levels.size())
      d.band_next = game_text(s.app.wristbands.levels[size_t(nxt)].second);
  }
  int64_t cid = 0;
  int clid = 2;
  s.current_car_info(cid, clid);
  if (!s.app.class_bands.empty() && size_t(clid) < s.app.class_bands.size())
    d.car_class = s.app.class_bands[size_t(clid)].name;
  if (const garage::Car* sc = s.app.career_garage.selected_car(); sc && !s.app.class_bands.empty())
    d.car_pi = garage::shown_index(sc->performance_index, s.app.class_bands);
  else if (const auto* sp = s.app.have_career_catalog ? s.app.career_catalog.find_car(cid) : nullptr;
           sp && !s.app.class_bands.empty())
    d.car_pi = garage::shown_index(sp->stock_pi, s.app.class_bands);
}

void build_fh1test_ui_dump_list(DriveSession& s, ui::List& out_ui) {
  if (!s.app.hud && !s.app.show_title && !s.menu.open && !s.map_open && !s.hub_menu.open()) return;
  const float w = float(s.app.width), h = float(s.app.height);
  if (s.hub_menu.open() && !s.menu.open) {
    HubMenuHud hm{};
    fill_hub_menu(s.hub_menu, hm);
    draw_hub_menu(out_ui, hm, w, h);
    return;
  }
  DriveHud d{};
  d.kmh = std::fabs(s.vehicle.speed()) * 3.6, d.rpm = s.vehicle.rpm(), d.redline_rpm = s.vehicle.params().redline_rpm;
  d.gear = s.vehicle.gear(), d.time = s.app.show_title ? s.title_orbit_time : s.vehicle.time();
  d.metric_units = s.app.metric_units, d.speedo_mode = s.live_hud_speedo_mode, d.hud = s.live_hud;
  d.credits = s.app.career.credits, d.popularity_rank = s.app.current_pop_rank();
  PauseScreenHud ps{};
  std::vector<SponsorChallengeRow> ps_sponsors;
  TitleScreenHud ts{};
  if (s.map_open && s.map_overlay.active) {
    s.map_screen_fill();
    s.map_overlay.screen = &s.map_screen_hud, d.map_overlay = &s.map_overlay, d.driving = false;
    fill_fh1test_player_bar(s, d);
  } else if (s.menu.open) {
    const double now_s = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
    fill_pause_screen(s.menu, now_s, ps);
    if (s.menu.screen == PauseMenu::Screen::kSponsorChallenges && s.app.have_skills_data)
      ps_sponsors = s.sponsor_rows(), ps.sponsors = &ps_sponsors;
    d.pause = true, d.driving = false, d.pause_screen = &ps;
    fill_fh1test_player_bar(s, d);
  } else if (s.app.show_title) {
    ts.active = true, ts.menu = s.app.title, d.title_screen = &ts, d.driving = false;
  } else {
    d.driving = true;
    if (s.mm_size > 0.0f) {
      out_ui.image(s.mm_x, s.mm_y, s.mm_x + s.mm_size, s.mm_y + s.mm_size, s.mm_uv);
      d.minimap_visible = true, d.minimap_x = s.mm_x, d.minimap_y = s.mm_y, d.minimap_size = s.mm_size;
    }
    if (s.world_marker.visible && !s.app.race) d.world_marker = &s.world_marker;
  }
  build_drive_hud(out_ui, d, w, h);
  if (d.driving && s.radio_popup_gpu.alpha > 0.005f) draw_radio_popup_gpu(out_ui, s.radio_popup_gpu, w, h);
}

}  // namespace

bool fh1test_is_sim_paused(const DriveSession& s) {
  return s.app.show_title || s.menu.open || s.map_open || s.hub_menu.open() || s.outpost_hub_open ||
         s.settings_page.is_open() || s.career_page.is_open() || s.events_page.is_open() || s.garage_open ||
         s.event_summary_open();
}

void dispatch_fh1test_ui_input(DriveSession& s, const Fh1TestGamepad& pad, uint16_t prev_buttons, bool switch_cam_edge,
                               double look_yaw, double logical_dt) {
  const uint16_t pressed = uint16_t(pad.buttons & ~prev_buttons);
  if (s.app.show_title) {
    if ((pressed & (kXInputStart | kXInputA)) != 0u) s.app.show_title = false;
    return;
  }
  if (s.map_open) return dispatch_fh1test_map_input(s, pad, pressed, logical_dt);
  if (s.menu.open) return dispatch_fh1test_pause_input(s, pressed);
  if (s.hub_menu.open()) {
    if ((pressed & kXInputStart) != 0u) {
      s.hub_menu.close();
      s.hub_menu_from_pause = false;
    } else if ((pressed & kXInputB) != 0u && !s.hub_menu.back() && s.hub_menu_from_pause) {
      s.menu.open = true, s.menu.screen = s.garage_pause_screen;
      s.menu.selected = s.garage_pause_selected, s.menu.shown_selected = -1, s.hub_menu_from_pause = false;
    } else if ((pressed & (kXInputDPadUp | kXInputDPadDown)) != 0u) {
      s.hub_menu.move((pressed & kXInputDPadUp) != 0u ? -1 : 1);
    } else if ((pressed & kXInputA) != 0u) {
      s.hub_menu_choose(false);
    }
    return;
  }
  if (s.outpost_hub_open) {
    if ((pressed & (kXInputStart | kXInputB)) != 0u)
      s.outpost_hub_open = false;
    else if (!s.outpost_hub_items.empty() && (pressed & (kXInputDPadUp | kXInputDPadDown)) != 0u)
      s.outpost_hub_pick = size_t(
          wrap_row(int(s.outpost_hub_pick), (pressed & kXInputDPadUp) ? -1 : 1, int(s.outpost_hub_items.size())));
    return;
  }
  if ((pressed & kXInputStart) != 0u) return s.open_menu();
  if ((pressed & kXInputBack) != 0u) return s.open_map();
  if ((pressed & kXInputX) != 0u && s.active_trigger.in_range) {
    (void)s.activate_world_trigger();
    return;
  }
  if (switch_cam_edge && s.have_rig) s.rig.cycle();
  if (s.have_rig) s.rig.set_look(look_yaw);
}

void prepare_fh1test_capture_ui(DriveSession& s, const ShowroomFrame& cam_frame, double logical_dt, ui::List& out_ui) {
  update_fh1test_world_marker(s, cam_frame);
  s.host.renderer.set_skip_scene(s.map_open);
  s.host.showroom.set_scene_frozen(s.menu.open || s.hub_menu.open() || s.settings_page.is_open() ||
                                   s.career_page.is_open() || s.events_page.is_open());
  if (s.map_open && s.app.map_view.ready()) {
    s.map_screen_step(logical_dt, 0.0f, 0.0f, 0.0f);
    MapScene ms = s.map_scene();
    s.cached_map_markers = ms.markers, ms.filter = s.map_filter;
    s.update_map_selection();
    ms.selected_marker = s.map_selected_marker;
    s.map_anim_fill(ms);
    HudImage img =
        s.app.map_view.pause_map(ms, int(s.app.width), int(s.app.height), s.map_zoom, s.map_cx, s.map_cz, true);
    s.host.renderer.set_overlay_scaled(std::move(img.rgba), img.width, img.height, 0, 0, s.app.width, s.app.height, 2);
    s.set_hud(int(s.app.width), int(s.app.height), "", nullptr);
  } else {
    const bool modal = fh1test_is_sim_paused(s);
    if (s.app.hud || modal) {
      if (s.app.hud && !modal) {
        s.set_minimap(int(s.app.height), true, int(s.app.width));
        s.set_radio_popup(int(s.app.height));
      }
      s.set_hud(int(s.app.width), int(s.app.height), "", &s.menu);
    } else {
      s.host.renderer.set_ui({});
    }
  }
  build_fh1test_ui_dump_list(s, out_ui);
}

}  // namespace carview
