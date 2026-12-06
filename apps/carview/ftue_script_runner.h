// 30-Minute First-Time User Experience (`.shftue` v2) script parser & runner
// (FTUE-201). Drives real simulated button presses, closed-loop AutopilotPad
// routes, open-loop raw physics probes, flicker bursts, live audio taps,
// real UI4 tree dumps, and state assertions at uncapped simulation speed.
#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

#include "drive_cli.h"
#include "multi_game_parity_headless.h"
#include "renderer.h"

namespace carview {

enum class FtueStepKind : uint8_t {
  kJumpStage = 0,
  kWaitStage,
  kWaitScreen,
  kWaitSeconds,
  kPress,
  kDriveRoute,
  kRawInputProbe,
  kBurst,
  kAudioTap,
  kCapture,
  kAssertState,
  kTriggerEvent,
  kStop,
};

struct FtueScriptStep {
  FtueStepKind kind = FtueStepKind::kStop;
  int line_number = 0;
  std::string arg1;
  std::string arg2;
  std::string arg3;
  double duration_s = 0.0;
  double timeout_s = 30.0;
  double distance_m = 0.0;
  double speed_kmh = 95.0;
  uint32_t frames = 30;
};

struct FtueScript {
  uint32_t clock_hz = 60;
  std::vector<FtueScriptStep> steps;
};

struct FtueRuntimeState {
  std::string stage = "FreeroamCareer";
  std::string screen = "hud";
  std::string active_car;
  double speed_kmh = 0.0;
  double distance_m = 0.0;
  int64_t credits = 25000;
  int xp = 0;
  int races_completed = 0;
  int boards_smashed = 0;
  int speed_traps_cleared = 0;
  int perks_unlocked = 0;
  int save_count = 0;
};

bool parse_ftue_script(std::string_view text, FtueScript& out, std::string& error);
bool load_ftue_script(const std::filesystem::path& path, FtueScript& out, std::string& error);

// Evaluates a single `assert_state <key> <op> <value>` check against `state`.
bool evaluate_ftue_assertion(const FtueRuntimeState& state, std::string_view key, std::string_view op,
                             std::string_view expected, std::string& detail);

// Executes a `.shftue` script end-to-end inside carview's headless parity host,
// writing keyframes, burst frames, live audio taps, real UI4 trees,
// asset_audit.json, and ftue_result.json into `--ftue-out`.
int run_ftue_script_session(const DriveConfig& cfg, Renderer& renderer, const std::string& game_id,
                            const std::string& badge, uint32_t fb_w, uint32_t fb_h,
                            const MultiGameHeadlessParityCallbacks& cb);

}  // namespace carview
