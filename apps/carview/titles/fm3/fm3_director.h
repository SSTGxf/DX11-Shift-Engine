// Forza Motorsport 3 session director: disc mounting, circuit tracks, motorsport career, and hot-swap.
#pragma once

#include <memory>

#include "games/fm3/fm3_module.h"
#include "games/fm3/fm3_session.h"
#include "runtime/game_session_director.h"

namespace carview {

class Fm3SessionDirector final : public ITitleSessionDirector {
 public:
  TitleSessionCaps caps() const override;
  bool mount_and_open_catalog(GameSession& s, int& out_exit_code) override;
  bool open_world_backend(GameSession& s, int& out_exit_code) override;
  std::vector<std::string> discover_hot_swap_tracks(const GameSession& s) const override;
  void on_world_and_grid_ready(GameSession& s) override;
  void get_initial_shell_progression(const GameSession& s, uint64_t& start_cr, uint32_t& start_lv,
                                     uint64_t& start_xp) const override;
  std::vector<ShellEventEntry> build_initial_shell_events(const GameSession& s) const override;
  bool reload_world_or_hub(GameSession& s, std::string_view target_name, uint32_t target_laps,
                           bool& out_success) override;
  void post_step_field(GameSession& s, bool interactive_player, const drive::Input& player_in, float dt_sec,
                       const std::vector<drive::CarContactEvent>& car_contacts) override;
  std::string build_career_status(const GameSession& s) const override;
  void get_ui_progression(const GameSession& s, int64_t& credits, int64_t& xp, int& level) const override;
  void on_post_race_award(GameSession& s, uint32_t finish_pos, uint32_t total_racers, uint64_t base_cr,
                          uint64_t total_award_cr, uint32_t xp_earned, bool clean_lap) override;
  void on_shell_credits_mutated(GameSession& s, const ShellStepResult& sres) override;
  void save_session(GameSession& s) override;

 private:
  shift::games::fm3::Fm3GameModule fm3_mod_;
  std::unique_ptr<shift::games::fm3::Fm3MotorsportSession> fm3_session_;
};

}  // namespace carview
