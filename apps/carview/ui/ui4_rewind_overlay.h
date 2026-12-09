// Shared title-agnostic native Anark UI4 921_I_REWIND overlay driver
// (extracted from FH1's proven game_hud_core.cpp implementation per AGENTS.md §5).
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "ui.h"
#include "ui/ui4_scene_toolkit.h"

namespace carview {

struct Ui4RewindOverlayInput {
  bool rewinding = false;
  bool loop_rewind = false;
  bool paused_at_keyframe = false;
  bool at_oldest_slot = false;
  bool settling = false;
  bool allow_view_replay = false;
  float dt_sec = 1.0f / 60.0f;
  std::string label_rewinding = "REWINDING";
  std::string label_resume = "RESUME";
  std::string label_rewind_further = "REWIND FURTHER";
  std::string label_view_replay = "VIEW REPLAY";
  std::string label_cancel = "CANCEL";
};

// Renders the retail disc 921_I_REWIND Anark UI4 scene with live BGF timeline
// slides (INTRO / REWINDING / LOOP_REWIND / DEFAULT / OUTRO + RewindComponent
// Playing/Stop) and native ButtonBar prompts. Returns false only if 921_I_REWIND
// is not mounted in VFS.
bool draw_ui4_rewind_overlay(ui::List& out_ui, const Ui4RewindOverlayInput& in, uint32_t fb_w, uint32_t fb_h);

}  // namespace carview
