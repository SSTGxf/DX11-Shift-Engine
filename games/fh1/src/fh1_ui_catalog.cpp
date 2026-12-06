#include "games/fh1/fh1_ui_catalog.h"

#include <array>

#include "shift/core/string_utils.h"

namespace shift::games::fh1 {
namespace {

constexpr std::array<Fh1UiSceneEntry, 22> kSpUi4Scenes = {{
    {"EMPTY_SCENE", "Global", "blank_transition_scene", true},
    {"032_d_pop_message", "Global", "system_message_popup", false},
    {"H_MESSAGE_POPUP_MENU", "Global", "multi_option_message_popup", true},
    {"1_C_INI_IE_LOADING", "Global", "in_event_loading_screen", true},
    {"h_background_movie", "Global", "menu_background_movie", true},
    {"H_BARN_FIND_HUD", "HudScene", "barn_find_discovery_hud", true},
    {"968_TELEMETRY", "HudScene", "live_telemetry_overlay", true},
    {"PRE_CAREER_EVENT_TITLE", "PreEvent", "pre_race_event_title_card", true},
    {"H_POST_MISSION", "PostEvent", "post_mission_pr_stunt_summary", true},
    {"H_POST_RACE_CREDITS", "PostEvent", "post_race_credits_breakdown", true},
    {"h_nemesis_summary", "PostEvent", "star_showdown_rival_summary", true},
    {"100_p_pre_backgroundmain", "AutoshowInt", "showroom_presenter_backdrop", true},
    {"606_D_POP_FILTER", "Autoshow", "car_list_filter_dialog", true},
    {"104_C_CAR_DETAILS", "Workshop", "car_specifications_panel", true},
    {"554_i_install_upgrades", "WorkshopInt", "upgrade_install_confirm_dialog", true},
    {"569_I_UPG_WIZ_RECOMMEND", "WorkshopInt", "auto_upgrade_wizard_recommend", true},
    {"H_LOAD_SAVE", "WorkshopInt", "setup_and_design_load_save", true},
    {"043_I_D_POP_UP", "PaintshopInt", "paintshop_confirm_popup", true},
    {"507_C_LIV_POSITION", "PaintshopInt", "vinyl_layer_position_editor", true},
    {"508_C_LIV_VINYL_SELECT", "PaintshopInt", "vinyl_catalog_selector", true},
    {"509_c_liv_select", "PaintshopInt", "livery_mode_selector", true},
    {"510_C_LIV_ADVANCED_COLOR", "PaintshopInt", "advanced_hsb_color_picker", true},
}};

}  // namespace

std::span<const Fh1UiSceneEntry> fh1_sp_ui4_scene_catalog() {
  return kSpUi4Scenes;
}

const Fh1UiSceneEntry* find_fh1_sp_ui4_scene(std::string_view scene_name) {
  for (const auto& entry : kSpUi4Scenes) {
    if (shift::core::iequals_ascii(entry.scene_name, scene_name)) {
      return &entry;
    }
  }
  return nullptr;
}

std::vector<Fh1UiSceneEntry> fh1_sp_ui4_scenes_in_package(std::string_view respack_package) {
  std::vector<Fh1UiSceneEntry> out;
  for (const auto& entry : kSpUi4Scenes) {
    if (shift::core::iequals_ascii(entry.respack_package, respack_package)) {
      out.push_back(entry);
    }
  }
  return out;
}

}  // namespace shift::games::fh1
