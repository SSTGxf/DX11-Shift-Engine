// UI4 semantic tree dumper (`<name>.ui.json`), GPU pixel-tight UI alpha mask
// exporter (`<name>.mask.png`), deterministic simulated clock, and headless
// `.fh1test` audio decode / UI capture helpers.
#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "ui.h"

namespace carview {

struct DriveSession;
struct ShowroomFrame;
class Renderer;

// Semantic UI4 text/element node emitted into `<name>.ui.json` alongside draw
// instances so `tools/parity/diff-visual.py` can verify text strings and anchor
// bounding boxes.
struct Fh1UiTextNode {
  std::string path;
  std::string text;
  std::array<float, 4> screen_bbox{0.0f, 0.0f, 0.0f, 0.0f};
  bool visible = true;
  std::string active_bgf_slide;
};

// Deterministic simulated clock timestamp (seconds) derived strictly from
// lockstep simulated elapsed time (never host wall-clock `steady_clock::now()`).
double fh1test_sim_now_s(double sim_t_s);

// Writes `<name>.ui.json` with `"nodes": [...]` matching `tools/parity/diff-visual.py`
// (semantic text nodes + every `ui::Instance` with kind, path, visible, screen_bbox).
bool write_ui_tree_json(const std::filesystem::path& path, std::string_view capture_name, uint64_t frame,
                        uint32_t width, uint32_t height, std::span<const ui::Instance> items, std::string& error,
                        std::span<const Fh1UiTextNode> text_nodes = {});

// CPU fallback UI alpha mask writer (used when GPU offscreen mask capture is unavailable).
bool write_ui_alpha_mask_png(const std::filesystem::path& path, uint32_t width, uint32_t height,
                             std::span<const ui::Instance> items, std::string& error);

// GPU offscreen UI-only alpha mask writer: clears an offscreen color target to
// transparent (0,0,0,0), draws only the current UI draw list through the exact
// Vulkan UI pipelines, reads back RGBA, and thresholds coverage (`a >= 16` or
// additive RGB `>= 16`) to produce pixel-tight `<name>.mask.png`.
bool write_ui_alpha_mask_gpu(Renderer& renderer, const std::filesystem::path& path, uint32_t width, uint32_t height,
                             std::span<const ui::Instance> items, bool map_open, std::string& error);

// Ensures SFX/acoustics are initialized when needed and waits (bounded) for
// async SFX bank decoding to finish before lockstep frame 0.
void prepare_fh1test_audio_mix(DriveSession& session, bool script_has_audio_capture);

// Pre-warms offline audio rendering into a discarded scratch buffer for `frames`
// 60 Hz ticks (default 30 frames = 0.5 s) right before `audiocapture` begins so
// the granular engine synth and MasterRmsStage RMS follower are settled at t=0.
void prewarm_fh1test_audio(DriveSession& session, int frames = 30);

// Advances one 120 Hz offline audio capture substep when `audio_capture_remaining_s > 0`.
void step_fh1test_audio_capture(DriveSession& session, bool script_has_audio_capture,
                                double& audio_capture_remaining_s);

// Updates free-roam world trigger/marker projection, minimap, pause map overlay,
// and HUD on `session` before an offscreen capture using deterministic `sim_t_s`,
// and populates `out_ui` + `out_text_nodes` for `.ui.json` and `.mask.png` export.
void prepare_fh1test_capture_ui(DriveSession& session, const ShowroomFrame& cam_frame, double logical_dt,
                                double sim_t_s, ui::List& out_ui, std::vector<Fh1UiTextNode>& out_text_nodes);

// Writes both `<name>.ui.json` and GPU pixel-tight `<name>.mask.png` for a capture.
bool write_fh1test_capture_ui_outputs(DriveSession& session, std::string_view capture_name, uint64_t frame,
                                      const std::filesystem::path& ui_json_path,
                                      const std::filesystem::path& mask_png_path, const ui::List& capture_ui,
                                      std::span<const Fh1UiTextNode> text_nodes, std::string& error);

}  // namespace carview
