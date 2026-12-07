// Forza Motorsport 4 session director: disc/DLC/TU mounting, World Tour career,
// FM3 loyalty import, Autovista showroom mode, and circuit hot-reload.
#pragma once

#include <filesystem>
#include <memory>

#include "games/fm4/fm4_career.h"
#include "games/fm4/fm4_module.h"
#include "runtime/game_session_director.h"
#include "titles/fm4/fm4_autovista.h"

namespace carview {

class Fm4SessionDirector final : public ITitleSessionDirector {
 public:
  TitleSessionCaps caps() const override;
  bool mount_and_open_catalog(GameSession& s, int& out_exit_code) override;
  bool open_world_backend(GameSession& s, int& out_exit_code) override;
  bool wants_hour_to_ibl_preset_fallback() const override { return true; }
  bool discover_swappable_cars(const GameSession& s, std::vector<std::string>& out) const override;
  std::vector<std::string> discover_hot_swap_tracks(const GameSession& s) const override;
  void on_world_and_grid_ready(GameSession& s) override;
  void get_initial_shell_progression(const GameSession& s, uint64_t& start_cr, uint32_t& start_lv,
                                     uint64_t& start_xp) const override;
  std::vector<ShellEventEntry> build_initial_shell_events(const GameSession& s) const override;
  void on_shell_ready(GameSession& s) override;
  void on_after_car_swap(GameSession& s, std::string_view media_name) override;
  bool reload_world_or_hub(GameSession& s, std::string_view target_name, uint32_t target_laps,
                           bool& out_success) override;
  bool is_autovista_active(const GameSession& s) const override {
    (void)s;
    return autovista_active_;
  }
  void step_autovista(GameSession& s, float dt_sec, int headless_step, int headless_total) override;
  void on_sdl_event(GameSession& s, const SDL_Event& ev, bool overlay_open, int px_w, int px_h, bool& running,
                    bool& out_consumed) override;
  void handle_shell_result(GameSession& s, const ShellStepResult& sres) override;
  void augment_audio_telemetry(const GameSession& s, audio::LiveAudioTelemetry& tel) const override;
  std::string build_career_status(const GameSession& s) const override;
  void get_ui_progression(const GameSession& s, int64_t& credits, int64_t& xp, int& level) const override;
  void append_extra_poses(GameSession& s, bool dusk_or_night, bool night_lights,
                          std::vector<GpuCarPose>& poses) override;
  bool eval_title_camera(const GameSession& s, uint32_t fb_w, uint32_t fb_h, float out_vp[16],
                         std::array<float, 3>& out_eye, float& out_near_z, float& out_far_z,
                         std::string& out_cam_name) const override;
  bool render_title_hud_override(GameSession& s, double anim_time_s, uint32_t fb_w, uint32_t fb_h, const float vp[16],
                                 ui::List& out_ui) override;
  void on_post_race_award(GameSession& s, uint32_t finish_pos, uint32_t total_racers, uint64_t base_cr,
                          uint64_t total_award_cr, uint32_t xp_earned, bool clean_lap) override;
  void on_shell_credits_mutated(GameSession& s, const ShellStepResult& sres) override;
  void save_session(GameSession& s) override;

 private:
  AutovistaVehicleSpecs build_autovista_specs(const GameSession& s) const;
  void sync_shell_context(GameSession& s) const;

  shift::games::fm4::Fm4GameModule fm4_mod_;
  std::unique_ptr<shift::games::fm4::Fm4CareerSession> fm4_career_;
  std::filesystem::path fm4_save_path_;
  Fm4AutovistaController autovista_;
  bool autovista_active_ = false;
};

}  // namespace carview
