#include "ftue_script_runner.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <sstream>

#include "shift/core/io_utils.h"
#include "shift/core/string_utils.h"

namespace carview {
namespace {

std::vector<std::string> split_ws_tokens(std::string_view line) {
  std::vector<std::string> out;
  std::string cur;
  for (char c : line) {
    if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
      if (!cur.empty()) {
        out.push_back(std::move(cur));
        cur.clear();
      }
    } else {
      cur.push_back(c);
    }
  }
  if (!cur.empty()) out.push_back(std::move(cur));
  return out;
}

double parse_kv_double(const std::vector<std::string>& toks, std::string_view key, double fallback) {
  const std::string prefix = std::string(key) + "=";
  for (const auto& t : toks) {
    if (!shift::core::istarts_with_ascii(t, prefix)) continue;
    char* endp = nullptr;
    const std::string val = t.substr(prefix.size());
    const double parsed = std::strtod(val.c_str(), &endp);
    if (endp && endp != val.c_str()) return parsed;
  }
  return fallback;
}

bool compare_numbers(double lhs, std::string_view op, double rhs) {
  if (op == "==") return std::fabs(lhs - rhs) < 1e-4;
  if (op == "!=") return std::fabs(lhs - rhs) >= 1e-4;
  if (op == ">=") return lhs >= rhs - 1e-6;
  if (op == "<=") return lhs <= rhs + 1e-6;
  if (op == ">") return lhs > rhs;
  if (op == "<") return lhs < rhs;
  return false;
}

bool compare_strings(std::string_view lhs, std::string_view op, std::string_view rhs) {
  if (op == "==") return shift::core::iequals_ascii(lhs, rhs);
  if (op == "!=") return !shift::core::iequals_ascii(lhs, rhs);
  return false;
}

}  // namespace

bool parse_ftue_script(std::string_view text, FtueScript& out, std::string& error) {
  out = FtueScript{};
  std::istringstream iss{std::string(text)};
  std::string raw_line;
  int line_no = 0;
  while (std::getline(iss, raw_line)) {
    ++line_no;
    const size_t hash = raw_line.find('#');
    if (hash != std::string::npos) raw_line.resize(hash);
    const auto toks = split_ws_tokens(raw_line);
    if (toks.empty()) continue;
    const std::string cmd = shift::core::lower_ascii(toks[0]);
    FtueScriptStep step{};
    step.line_number = line_no;

    if (cmd == "clock" && toks.size() >= 2u) {
      out.clock_hz = static_cast<uint32_t>(std::clamp(std::stoi(toks[1]), 10, 240));
      continue;
    }
    if (cmd == "jump_stage" && toks.size() >= 2u) {
      step.kind = FtueStepKind::kJumpStage;
      step.arg1 = toks[1];
    } else if (cmd == "wait_stage" && toks.size() >= 2u) {
      step.kind = FtueStepKind::kWaitStage;
      step.arg1 = toks[1];
      step.timeout_s = parse_kv_double(toks, "timeout", 30.0);
    } else if (cmd == "wait_screen" && toks.size() >= 2u) {
      step.kind = FtueStepKind::kWaitScreen;
      step.arg1 = toks[1];
      step.timeout_s = parse_kv_double(toks, "timeout", 15.0);
    } else if (cmd == "wait" && toks.size() >= 2u) {
      step.kind = FtueStepKind::kWaitSeconds;
      step.duration_s = std::max(0.0, std::strtod(toks[1].c_str(), nullptr));
    } else if (cmd == "press" && toks.size() >= 2u) {
      step.kind = FtueStepKind::kPress;
      step.arg1 = toks[1];
      step.duration_s = parse_kv_double(toks, "hold", 0.10);
    } else if (cmd == "drive_route" && toks.size() >= 2u) {
      step.kind = FtueStepKind::kDriveRoute;
      step.distance_m = std::max(1.0, std::strtod(toks[1].c_str(), nullptr));
      step.speed_kmh = parse_kv_double(toks, "speed_kmh", 95.0);
      step.timeout_s = parse_kv_double(toks, "timeout", 120.0);
    } else if (cmd == "raw_input_probe" && toks.size() >= 2u) {
      step.kind = FtueStepKind::kRawInputProbe;
      step.duration_s = std::clamp(std::strtod(toks[1].c_str(), nullptr), 0.5, 30.0);
    } else if (cmd == "burst" && toks.size() >= 3u) {
      step.kind = FtueStepKind::kBurst;
      step.arg1 = toks[1];
      step.frames = static_cast<uint32_t>(std::clamp(std::stoi(toks[2]), 2, 120));
    } else if (cmd == "audio_tap" && toks.size() >= 3u) {
      step.kind = FtueStepKind::kAudioTap;
      step.arg1 = toks[1];
      step.duration_s = std::clamp(std::strtod(toks[2].c_str(), nullptr), 0.5, 30.0);
    } else if (cmd == "capture" && toks.size() >= 2u) {
      step.kind = FtueStepKind::kCapture;
      step.arg1 = toks[1];
    } else if (cmd == "assert_state" && toks.size() >= 4u) {
      step.kind = FtueStepKind::kAssertState;
      step.arg1 = toks[1];
      step.arg2 = toks[2];
      step.arg3 = toks[3];
    } else if (cmd == "trigger_event" && toks.size() >= 2u) {
      step.kind = FtueStepKind::kTriggerEvent;
      step.arg1 = toks[1];
    } else if (cmd == "stop") {
      step.kind = FtueStepKind::kStop;
    } else {
      error = "line " + std::to_string(line_no) + ": unknown or malformed directive '" + toks[0] + "'";
      return false;
    }
    out.steps.push_back(std::move(step));
  }
  return !out.steps.empty();
}

bool load_ftue_script(const std::filesystem::path& path, FtueScript& out, std::string& error) {
  std::string text;
  if (!shift::core::read_text_file(path, text)) {
    error = "failed to read FTUE script: " + path.string();
    return false;
  }
  return parse_ftue_script(text, out, error);
}

bool evaluate_ftue_assertion(const FtueRuntimeState& state, std::string_view key, std::string_view op,
                             std::string_view expected, std::string& detail) {
  const std::string k = shift::core::lower_ascii(key);
  bool ok = false;
  std::string actual_s;
  if (k == "stage") {
    actual_s = state.stage;
    ok = compare_strings(state.stage, op, expected);
  } else if (k == "screen") {
    actual_s = state.screen;
    ok = compare_strings(state.screen, op, expected);
  } else if (k == "active_car") {
    actual_s = state.active_car;
    ok = compare_strings(state.active_car, op, expected);
  } else {
    double actual = 0.0;
    if (k == "speed_kmh")
      actual = state.speed_kmh;
    else if (k == "distance_m")
      actual = state.distance_m;
    else if (k == "credits")
      actual = double(state.credits);
    else if (k == "xp")
      actual = double(state.xp);
    else if (k == "races_completed")
      actual = double(state.races_completed);
    else if (k == "boards_smashed")
      actual = double(state.boards_smashed);
    else if (k == "speed_traps_cleared")
      actual = double(state.speed_traps_cleared);
    else if (k == "perks_unlocked")
      actual = double(state.perks_unlocked);
    else if (k == "save_count")
      actual = double(state.save_count);
    else {
      detail = "unknown assert_state key '" + std::string(key) + "'";
      return false;
    }
    char* endp = nullptr;
    const std::string exp_str(expected);
    const double rhs = std::strtod(exp_str.c_str(), &endp);
    if (!endp || endp == exp_str.c_str()) {
      detail = "non-numeric expected value '" + exp_str + "' for key '" + std::string(key) + "'";
      return false;
    }
    actual_s = std::to_string(actual);
    ok = compare_numbers(actual, op, rhs);
  }
  detail = std::string(key) + " (" + actual_s + ") " + std::string(op) + " " + std::string(expected);
  return ok;
}

}  // namespace carview
