// Single-player UI4 scene registry for Forza Horizon 2 (Xbox 360, 4D530AA4).
#include "games/fh2/fh2_ui4_registry.h"

#include <array>

#include "shift/core/string_utils.h"

namespace shift::games::fh2 {
namespace {

struct SceneSpec {
  const char* id;
  const char* role;
};

constexpr std::array<SceneSpec, 47> kSinglePlayerScenes{{
    {"032_D_POP_MESSAGE", "dialog_popup"},
    {"043_I_D_POP_UP", "dialog_confirm"},
    {"100_P_PRE_BACKGROUNDMAIN", "frontend_backdrop"},
    {"104_C_CAR_DETAILS", "car_details"},
    {"1_C_INI_IE_LOADING", "loading_initial"},
    {"204_C_RACE_INFO", "race_info"},
    {"242_C_CAL_GRID", "starting_grid"},
    {"245_C_CAL_GIFTCAR", "gift_car_reward"},
    {"4_C_INI_PRERACE", "loading_prerace"},
    {"507_C_LIV_POSITION", "livery_position"},
    {"508_C_LIV_VINYL_SELECT", "livery_vinyl_select"},
    {"509_C_LIV_SELECT", "livery_select"},
    {"510_C_LIV_ADVANCED_COLOR", "livery_color"},
    {"554_I_INSTALL_UPGRADES", "upgrade_install"},
    {"569_I_UPG_WIZ_RECOMMEND", "upgrade_wizard"},
    {"606_D_POP_FILTER", "list_filter_popup"},
    {"6_C_INI_UNLOADING", "unloading_screen"},
    {"834_CREDITS", "game_credits"},
    {"968_TELEMETRY", "live_telemetry_hud"},
    {"Anth_BucketList_Intro", "bucket_list_intro"},
    {"Anth_Event_ClassSelect", "championship_class_select"},
    {"Anth_EventHub_HorizonFinal", "horizon_finale_hub"},
    {"Anth_H_POST_EVENT_TROPHY", "post_event_trophy"},
    {"Anth_MESSAGE_OPTIONS_POPUP", "message_options_popup"},
    {"Anth_My_Profile_Menu", "my_profile_menu"},
    {"Anth_Race_Profile_Menu", "race_profile_menu"},
    {"Anth_Roadtrip_Dest_Select", "roadtrip_dest_select"},
    {"Anth_Roadtrip_Dest_Select_2Options", "roadtrip_dest_select_2opt"},
    {"Anth_Roadtrip_Event_Select", "roadtrip_event_select"},
    {"Anth_Roadtrip_Select", "roadtrip_select"},
    {"Anth_VS_Select", "head_to_head_select"},
    {"CAREER_EVENT_DESCRIPTION", "career_event_description"},
    {"H_BACKGROUND_MOVIE", "background_movie"},
    {"H_BARN_FIND_HUD", "barn_find_hud"},
    {"H_CAR_CHALLENGE_ACHIEVEMENTS", "car_challenge_achievements"},
    {"H_CAR_CHALLENGE_BUY_CARSELECT", "car_challenge_buy_car"},
    {"H_CAR_CHALLENGE_BUY_MFRSELECT", "car_challenge_buy_mfr"},
    {"H_CAR_CHALLENGE_DETAILS", "car_challenge_details"},
    {"H_CAR_CHALLENGE_HUB", "car_challenge_hub"},
    {"H_LOAD_SAVE", "load_save_indicator"},
    {"H_NEMESIS_SUMMARY", "rival_summary"},
    {"H_POPUP_MENU", "popup_menu"},
    {"H_POST_ENCOUNTER_CREDITS", "post_encounter_credits"},
    {"H_POST_MISSION", "post_mission_summary"},
    {"H_POST_RACE_CREDITS", "post_race_credits"},
    {"H_POST_RACE_ENCOUNTER", "post_race_encounter"},
    {"POST_RACE_FINISH", "post_race_finish"},
}};

}  // namespace

size_t Fh2Ui4SceneRegistry::index(const shift::vfs::VirtualFileSystem& vfs) {
  scenes_.clear();
  index_by_lower_.clear();
  present_count_ = 0;
  scenes_.reserve(kSinglePlayerScenes.size());

  for (const auto& sp : kSinglePlayerScenes) {
    Fh2Ui4SceneEntry e{};
    e.scene_id = sp.id;
    e.role = sp.role;
    const std::string lo = shift::core::lower_ascii(sp.id);
    const std::string p1 = "media/ui/scenes/" + lo + ".bsg";
    const std::string p2 = "scenes/ui4/" + lo + ".bsg";
    if (vfs.exists(p1)) {
      e.bsg_vpath = p1;
      e.present_on_vfs = true;
    } else if (vfs.exists(p2)) {
      e.bsg_vpath = p2;
      e.present_on_vfs = true;
    }
    if (e.present_on_vfs) ++present_count_;
    index_by_lower_[lo] = scenes_.size();
    scenes_.push_back(std::move(e));
  }
  return present_count_;
}

const Fh2Ui4SceneEntry* Fh2Ui4SceneRegistry::find(std::string_view scene_id) const {
  const auto it = index_by_lower_.find(shift::core::lower_ascii(scene_id));
  return it != index_by_lower_.end() ? &scenes_[it->second] : nullptr;
}

}  // namespace shift::games::fh2
