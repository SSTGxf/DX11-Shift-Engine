#include "titles/demo_arcade/demo_arcade_director.h"

#include <cstdio>
#include <memory>

#include "games/demo_arcade/demo_arcade_module.h"
#include "runtime/game_session.h"
#include "shift/core/string_utils.h"
#include "ui.h"

namespace carview {

TitleSessionCaps DemoArcadeSessionDirector::caps() const {
  TitleSessionCaps c{};
  c.badge = "ARC";
  c.hud_accent_rgba = ui::rgba(44, 206, 252, 255);
  c.uses_third_party_procedural = true;
  c.max_distinct_rivals = 7u;
  return c;
}

bool DemoArcadeSessionDirector::mount_and_open_catalog(GameSession& s, int& out_exit_code) {
  auto arc_cat = std::make_unique<shift::games::demo_arcade::DemoArcadeJsonCatalog>();
  if (!arc_cat->load_builtin_defaults()) {
    std::fprintf(stderr, "carview(%s): builtin JSON catalog load failed\n", s.game_id.c_str());
    out_exit_code = 1;
    return false;
  }
  s.catalog = std::move(arc_cat);
  return true;
}

bool DemoArcadeSessionDirector::open_world_backend(GameSession& s, int& out_exit_code) {
  auto arc_world = std::make_unique<shift::games::demo_arcade::DemoArcadeWorldBackend>();
  if (!arc_world->build_procedural_oval()) {
    std::fprintf(stderr, "carview(%s): procedural oval build failed\n", s.game_id.c_str());
    out_exit_code = 1;
    return false;
  }
  const auto* arc_ptr = arc_world.get();
  s.backend = std::move(arc_world);
  if (!s.showroom_mode) {
    s.sys.racing_line = &arc_ptr->racing_line();
  }
  std::string requested_world;
  if (!s.cfg->world_dir.empty()) {
    requested_world = s.cfg->world_dir.filename().string();
    if (requested_world.empty()) requested_world = s.cfg->world_dir.string();
  }
  const std::string wname = requested_world.empty() ? s.default_world : requested_world;
  s.track_label = s.showroom_mode ? ("Showroom: " + s.showroom_room) : wname;
  return true;
}

bool DemoArcadeSessionDirector::discover_swappable_cars(const GameSession& s, std::vector<std::string>& out) const {
  out.clear();
  if (!s.catalog) return true;
  for (const auto& c : s.catalog->cars()) {
    if (!c.media_name.empty() && shift::core::lower_ascii(c.media_name) != "null") {
      out.push_back(c.media_name);
    }
  }
  return true;
}

}  // namespace carview
