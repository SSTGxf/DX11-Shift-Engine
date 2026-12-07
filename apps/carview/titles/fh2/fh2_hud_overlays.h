// FH2 TitleHudHooks factory: retail 947_HUD, Anark overlay screens, Drivatar overhead tags,
// speed trap flash/banner, skill chain pill, bonus-board / banked / fast-travel toasts, and FH2 tachometer.
#pragma once

#include "runtime/session_hud.h"
#include "titles/fh2/fh2_retail_ui.h"

namespace carview {

TitleHudHooks make_fh2_hud_hooks(const Fh2RetailMenuContext* fh2_menu_ctx);

}  // namespace carview
