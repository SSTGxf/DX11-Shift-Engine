// Sole game_id -> ITitleSessionDirector registry outside apps/carview/runtime/ (Q015-clean).
#include "runtime/game_session_director.h"
#include "runtime/replay_rewind.h"
#include "screens/shell_types.h"
#include "titles/demo_arcade/demo_arcade_director.h"
#include "titles/fh1/fh1_director.h"
#include "titles/fh2/fh2_director.h"
#include "titles/fm3/fm3_director.h"
#include "titles/fm4/fm4_director.h"

namespace carview {

std::vector<ShellEventEntry> ITitleSessionDirector::build_initial_shell_events(const GameSession& /*s*/) const {
  return {};
}

RewindAuxSnapshot ITitleSessionDirector::build_rewind_aux(const GameSession& /*s*/) const {
  return {};
}

std::unique_ptr<ITitleSessionDirector> create_title_session_director(std::string_view game_id,
                                                                     shift::FormatFamilyKind format_family) {
  if (game_id == "fh1") return std::make_unique<Fh1SessionDirector>();
  if (format_family == shift::FormatFamilyKind::kThirdParty) return std::make_unique<DemoArcadeSessionDirector>();
  if (game_id == "fh2") return std::make_unique<Fh2SessionDirector>();
  if (game_id == "fm3") return std::make_unique<Fm3SessionDirector>();
  if (game_id == "fm4") return std::make_unique<Fm4SessionDirector>();
  return nullptr;
}

}  // namespace carview
