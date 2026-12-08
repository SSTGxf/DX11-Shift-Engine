// Wave 4 Slice 2: festival arrival, starter previews, and opening-save continuity.
#include <array>
#include <chrono>
#include <filesystem>
#include <iostream>
#include <string>

#include "games/fh2/fh2_flow_controller.h"
#include "games/fh2/fh2_save.h"
#include "games/fh2/fh2_session.h"
#include "shift/vfs/vfs.h"

namespace {

namespace fh2 = shift::games::fh2;
namespace fs = std::filesystem;
int g_failures = 0;

void check(bool condition, const char* expression, int line) {
  if (condition) return;
  std::cerr << "FAIL line " << line << ": " << expression << '\n';
  ++g_failures;
}

#define CHECK(expression) check(static_cast<bool>(expression), #expression, __LINE__)

struct TempDir {
  fs::path path;
  explicit TempDir(const char* tag) {
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    path = fs::temp_directory_path() / ("shift_fh2_slice2_" + std::string(tag) + std::to_string(stamp));
    CHECK(fs::create_directory(path));
  }
  ~TempDir() {
    std::error_code error;
    fs::remove_all(path, error);
  }
};

fh2::Fh2FlowInput confirm_input() {
  fh2::Fh2FlowInput input;
  input.press_a = true;
  return input;
}

fh2::Fh2FlowActions finish_loading(fh2::Fh2FlowController& flow) {
  (void)flow.update(0.1, confirm_input(), false, true, 0.0);
  if (flow.stage() == fh2::Fh2FlowStage::kVideoCalibration) {
    (void)flow.update(0.1, confirm_input(), false, true, 0.0);
  }
  CHECK(flow.stage() == fh2::Fh2FlowStage::kLoading);
  return flow.update(10.0, {}, false, true, 0.0);
}

void drive_to_festival(fh2::Fh2FlowController& flow) {
  (void)flow.start(false, false, "LAM_Huracan_15", true);
  (void)finish_loading(flow);
  CHECK(flow.stage() == fh2::Fh2FlowStage::kToneVideo);
  (void)flow.update(0.1, {}, true, true, 0.0);
  CHECK(flow.stage() == fh2::Fh2FlowStage::kHuracanArrivalDrive);
}

void test_spatial_festival_arrival() {
  fh2::Fh2FlowController flow;
  drive_to_festival(flow);
  auto position = fh2::Fh2FlowController::kFestivalDestinationHub;
  position[0] += fh2::Fh2FlowController::kFestivalTriggerRadiusMeters + 1.0;
  auto action = flow.update(0.1, {}, false, true, 0.0, false, 1, &position);
  CHECK(flow.stage() == fh2::Fh2FlowStage::kHuracanArrivalDrive);
  CHECK(!action.request_arrived_save);
  position[0] -= 1.0;
  position[1] += 1000.0;  // The retail trigger measures ground-plane distance.
  action = flow.update(0.1, {}, false, true, 0.0, false, 1, &position);
  CHECK(flow.stage() == fh2::Fh2FlowStage::kFestivalArrive);
  CHECK(action.stage_changed);
  CHECK(action.request_arrived_save);
  CHECK(action.request_fmv_vpath.find("FestivalArrive.wmv") != std::string::npos);
  action = flow.update(0.1, {}, false, true, 0.0, false, 1, &position);
  CHECK(!action.request_arrived_save);
}

void test_festival_requires_two_start_presses() {
  fh2::Fh2FlowController flow;
  drive_to_festival(flow);
  (void)flow.update(0.1, {}, false, true, fh2::Fh2FlowController::kArrivalDistanceMeters);
  CHECK(flow.stage() == fh2::Fh2FlowStage::kFestivalArrive);
  auto action = flow.update(0.1, confirm_input(), false, true, 0.0);
  CHECK(!action.stage_changed);
  CHECK(!flow.tone_skip_prompt_visible());
  fh2::Fh2FlowInput start;
  start.press_start = true;
  action = flow.update(0.1, start, false, true, 0.0);
  CHECK(!action.stage_changed);
  CHECK(flow.tone_skip_prompt_visible());
  (void)flow.update(fh2::Fh2FlowController::kToneSkipArmWindowSeconds + 0.1, {}, false, true, 0.0);
  CHECK(!flow.tone_skip_prompt_visible());
  action = flow.update(0.1, start, false, true, 0.0);
  CHECK(!action.stage_changed);
  CHECK(flow.tone_skip_prompt_visible());
  (void)flow.update(0.1, {}, false, true, 0.0);
  action = flow.update(0.1, start, false, true, 0.0);
  CHECK(action.stage_changed);
  CHECK(flow.stage() == fh2::Fh2FlowStage::kStarterCarPicker);
  CHECK(!flow.tone_skip_prompt_visible());
  CHECK(action.request_car_swap ==
        flow.starter_options()[static_cast<size_t>(flow.selected_starter_index())].media_name);
}

void test_two_step_starter_picker() {
  fh2::Fh2FlowController flow;
  flow.set_two_step_starter_picker(true);
  drive_to_festival(flow);
  (void)flow.update(0.1, {}, false, true, fh2::Fh2FlowController::kArrivalDistanceMeters);
  (void)flow.update(0.1, {}, true, true, 0.0);
  CHECK(flow.stage() == fh2::Fh2FlowStage::kStarterCarPicker);
  CHECK(flow.starter_picker_step() == 0);
  CHECK(flow.selected_paint_index() == 0);
  flow.set_selected_starter_index(0);
  fh2::Fh2FlowInput right;
  right.nav_right = true;
  auto action = flow.update(0.1, right, false, true, 0.0);
  CHECK(flow.selected_starter_index() == 1);
  CHECK(action.request_car_swap == "TOY_SupraRZ_98");
  CHECK(!action.request_starter_commit);
  action = flow.update(0.1, confirm_input(), false, true, 0.0);
  CHECK(flow.starter_picker_step() == 1);
  CHECK(!action.request_starter_commit);
  CHECK(!action.request_save_profile);
  action = flow.update(0.1, right, false, true, 0.0);
  CHECK(flow.selected_paint_index() == 1);
  CHECK(action.paint_preview_changed);
  CHECK(action.preview_paint_rgb == flow.selected_paint_rgb());
  CHECK(std::string(flow.selected_paint_name()) == "Rosso Corsa");
  const auto paint = action.preview_paint_rgb;
  fh2::Fh2FlowInput back;
  back.press_b = true;
  action = flow.update(0.1, back, false, true, 0.0);
  CHECK(flow.starter_picker_step() == 0);
  CHECK(!action.request_starter_commit);
  (void)flow.update(0.1, confirm_input(), false, true, 0.0);
  CHECK(flow.starter_picker_step() == 1);
  CHECK(flow.selected_paint_rgb() == paint);
  action = flow.update(0.1, confirm_input(), false, true, 0.0);
  CHECK(flow.stage() == fh2::Fh2FlowStage::kRoadTripConvoy);
  CHECK(action.request_car_swap == "TOY_SupraRZ_98");
  CHECK(action.request_starter_commit);
  CHECK(action.committed_starter_index == 1);
  CHECK(action.committed_paint_rgb == paint);
  CHECK(action.request_festival_spawn);
  CHECK(action.request_start_road_trip);
  CHECK(action.request_save_profile);
}

void test_arrived_save_resumes_festival_without_completing_opening() {
  TempDir directory("arrived");
  shift::vfs::VirtualFileSystem vfs;
  fh2::Fh2OpenWorldSession session;
  std::string error;
  CHECK(session.init(vfs, directory.path, &error));
  CHECK(!session.has_loaded_save());
  session.mark_arrived_at_festival();
  session.set_flow_stage(static_cast<uint8_t>(fh2::Fh2FlowStage::kFestivalArrive));
  CHECK(session.save(&error));
  fh2::Fh2SaveState saved;
  CHECK(fh2::load_fh2_state(directory.path, saved, &error));
  CHECK(saved.arrived_at_festival);
  CHECK(!saved.opening_completed);
  CHECK(saved.flow_stage == static_cast<uint8_t>(fh2::Fh2FlowStage::kFestivalArrive));
  fh2::Fh2OpenWorldSession loaded;
  CHECK(loaded.init(vfs, directory.path, &error));
  CHECK(loaded.has_loaded_save());
  CHECK(loaded.has_arrived_at_festival());
  CHECK(!loaded.opening().is_completed());
  fh2::Fh2FlowController flow;
  (void)flow.start(loaded.opening().is_completed(), false, loaded.active_car_media(), true,
                   loaded.has_arrived_at_festival());
  const auto action = finish_loading(flow);
  CHECK(flow.stage() == fh2::Fh2FlowStage::kFestivalArrive);
  CHECK(action.request_arrived_save);
  CHECK(!action.request_coastal_spawn);
}

void test_completed_zero_xp_save_preserves_starter_and_pose() {
  TempDir directory("starter");
  shift::vfs::VirtualFileSystem vfs;
  fh2::Fh2OpenWorldSession session;
  std::string error;
  CHECK(session.init(vfs, directory.path, &error));
  session.mark_arrived_at_festival();
  CHECK(session.select_starter_car(1, false));
  CHECK(session.garage().selected_car() != nullptr);
  if (session.garage().selected_car()) CHECK(session.garage().selected_car()->car_id == 461);
  const std::array<float, 3> paint{0.125f, 0.5f, 0.75f};
  session.set_active_paint_rgb(paint);
  session.set_active_hub("nice");
  session.set_flow_stage(static_cast<uint8_t>(fh2::Fh2FlowStage::kRoadTripConvoy));
  fh2::Fh2VehicleInput pose;
  pose.position = {6176.0, 120.0, -6024.0};
  pose.heading_rad = 1.25;
  session.step(0.0, pose);
  CHECK(session.save(&error));
  fh2::Fh2SaveState saved;
  CHECK(fh2::load_fh2_state(directory.path, saved, &error));
  CHECK(saved.opening_completed);
  CHECK(saved.driver_xp == 0);
  CHECK(saved.selected_starter_index == 1);
  CHECK(saved.active_car_media == "TOY_SupraRZ_98");
  CHECK(saved.active_hub == "nice");
  CHECK(saved.active_paint_rgb == paint);
  fh2::Fh2OpenWorldSession loaded;
  CHECK(loaded.init(vfs, directory.path, &error));
  CHECK(loaded.has_loaded_save());
  CHECK(loaded.opening().is_completed());
  CHECK(loaded.opening().selected_starter_index() == 1);
  CHECK(loaded.active_car_media() == "TOY_SupraRZ_98");
  CHECK(loaded.active_paint_rgb() == paint);
  CHECK(loaded.saved_position() == pose.position);
  CHECK(loaded.saved_heading_rad() == pose.heading_rad);
  CHECK(loaded.saved_flow_stage() == static_cast<uint8_t>(fh2::Fh2FlowStage::kRoadTripConvoy));
  CHECK(loaded.export_save_state().active_hub == "nice");
  CHECK(loaded.garage().selected_car() != nullptr);
  if (loaded.garage().selected_car()) CHECK(loaded.garage().selected_car()->car_id == 461);
  fh2::Fh2FlowController flow;
  (void)flow.start(loaded.opening().is_completed(), false, loaded.active_car_media(), true,
                   loaded.has_arrived_at_festival());
  const auto action = finish_loading(flow);
  CHECK(flow.stage() == fh2::Fh2FlowStage::kFreeroamCareer);
  CHECK(!action.request_save_profile);
  CHECK(!action.request_coastal_spawn);
  fh2::Fh2VehicleInput preview;
  preview.position = {0.0, 0.0, 0.0};
  preview.heading_rad = -2.0;
  loaded.step(0.1, preview, false, true);
  CHECK(loaded.saved_position() == pose.position);
  CHECK(loaded.saved_heading_rad() == pose.heading_rad);
  CHECK(loaded.save(&error));
  CHECK(fh2::load_fh2_state(directory.path, saved, &error));
  CHECK(saved.position == pose.position);
  CHECK(saved.heading_rad == pose.heading_rad);
  loaded.step(0.1, preview);
  CHECK(loaded.saved_position() == preview.position);
  CHECK(loaded.saved_heading_rad() == preview.heading_rad);
}

void test_legacy_opening_completion_inference() {
  fh2::Fh2SaveState state;
  CHECK(fh2::parse_fh2_save("shift-fh2-save 1\ncar LAM_Huracan_15\ndriver_xp 0\n", state));
  CHECK(!state.opening_completed);
  CHECK(fh2::parse_fh2_save("shift-fh2-save 1\ncar LAM_Huracan_15\ndriver_xp 1\n", state));
  CHECK(state.opening_completed);
  state.opening_completed = false;
  state.active_car_media = "TOY_SupraRZ_98";
  std::string text = fh2::serialize_fh2_save(state);
  CHECK(fh2::parse_fh2_save(text, state));
  CHECK(!state.opening_completed);
  const size_t field = text.find("opening_completed ");
  CHECK(field != std::string::npos);
  if (field != std::string::npos) text.erase(field, text.find('\n', field) - field + 1);
  CHECK(fh2::parse_fh2_save(text, state));
  CHECK(state.opening_completed);
}

}  // namespace

int main() {
  test_spatial_festival_arrival();
  test_festival_requires_two_start_presses();
  test_two_step_starter_picker();
  test_arrived_save_resumes_festival_without_completing_opening();
  test_completed_zero_xp_save_preserves_starter_and_pose();
  test_legacy_opening_completion_inference();
  if (g_failures != 0) return 1;
  std::cout << "fh2_slice2_save_flow_tests: all assertions passed.\n";
  return 0;
}
