// FH1 session director: dispatches FH1 through the unified run_game_session entry point
// without any game_id branch in showroom_main.cpp.
#pragma once

#include "runtime/game_session_director.h"

namespace carview {

class Fh1SessionDirector final : public ITitleSessionDirector {
 public:
  TitleSessionCaps caps() const override;
  bool try_run_standalone(DriveApp& app, const shift::IGameModule& mod, int& out_exit_code) override;
  bool mount_and_open_catalog(GameSession& s, int& out_exit_code) override;
  bool open_world_backend(GameSession& s, int& out_exit_code) override;
};

}  // namespace carview
