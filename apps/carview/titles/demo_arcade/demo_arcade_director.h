// Third-party procedural Demo Arcade cartridge session director.
#pragma once

#include "runtime/game_session_director.h"

namespace carview {

class DemoArcadeSessionDirector final : public ITitleSessionDirector {
 public:
  TitleSessionCaps caps() const override;
  bool mount_and_open_catalog(GameSession& s, int& out_exit_code) override;
  bool open_world_backend(GameSession& s, int& out_exit_code) override;
  bool discover_swappable_cars(const GameSession& s, std::vector<std::string>& out) const override;
};

}  // namespace carview
