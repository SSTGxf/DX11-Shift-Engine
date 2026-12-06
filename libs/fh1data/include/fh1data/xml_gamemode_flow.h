// FH1 `gamemodes/*.xml` state-machine flow graphs (`<StateGroup>`, `<State>`,
// `<Behaviour>`, `<Transition>`, `<RadioDJRequests>`) and cutscene camera /
// event scripts (`<CutsceneManager>`, `<Cutscene>`, `<Cam>`, `<Anim>`, `<Key>`,
// `<PostEffectsAnim>`, `<EventTrigger>`).
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace fh1 {

struct GamemodeLink {
  std::string id;
  std::string target;
};

struct GamemodeNodeRef {
  std::string id;
  std::string state;
};

struct GamemodeEntryFlag {
  std::string id;
  std::string entry;
};

struct GamemodeStateSubstitute {
  std::string state;
  std::string substitute;
};

struct GamemodeAttribute {
  std::string id;
  std::string value;
};

struct GamemodeBehaviour {
  std::string id;
  std::string name;
  std::string type;
  std::string value;
  std::string state;
  std::string cutscene;
  std::string cutscene_file;
  std::string filename;
  std::string snapshot;
  std::string station;
  float delay = 0.0f;
  float fade_duration = 0.0f;
  float speed_mph = 0.0f;
  std::array<float, 3> pos{0.0f, 0.0f, 0.0f};
  float rotation = 0.0f;
  std::vector<std::pair<std::string, std::string>> params;
};

struct GamemodeRadioDjRule {
  bool is_festival = false;
  bool enabled = false;
  bool music_duck_on_finish = false;
  int32_t count_val = 0;
  float time_delay = 0.0f;
  std::string gameplay_event;
  std::string group;
  std::string misc;
  std::string trigger_id;
};

struct GamemodeState {
  std::string id;
  std::vector<GamemodeLink> entries;
  std::vector<GamemodeLink> exits;
  std::vector<GamemodeLink> transitions;
  std::vector<GamemodeEntryFlag> entry_flags;
  std::vector<GamemodeNodeRef> nodes;
  std::vector<GamemodeStateSubstitute> substitutes;
  std::vector<GamemodeAttribute> attributes;
  std::vector<GamemodeBehaviour> behaviours;
  std::vector<GamemodeRadioDjRule> radio_dj_rules;
};

struct GamemodeStateGroup {
  std::string id;
  std::vector<GamemodeState> states;
};

struct CutsceneFadeSpec {
  std::array<float, 4> color{0.0f, 0.0f, 0.0f, 1.0f};
  std::string curve_type;
  float duration = 0.0f;
  float hold_duration = 0.0f;
};

struct CutsceneKeySpec {
  float time = 0.0f;
  float time_c0 = 0.0f;
  std::array<float, 3> pos{0.0f, 0.0f, 0.0f};
  float yaw = 0.0f;
  float pitch = 0.0f;
  float roll = 0.0f;
  float fov = 45.0f;
  std::string car_part;
  // Post-effects keyframe channels.
  float blur = 0.0f;
  float brightness = 0.0f;
  float contrast = 1.0f;
  float exposure = 0.0f;
  float saturation = 1.0f;
  float sepia = 0.0f;
  float focal_distance = 0.0f;
  float focal_length = 0.0f;
  float focal_max_blur = 0.0f;
  std::string vignette_top_name;
  std::string vignette_bottom_name;
};

struct CutsceneCamSpec {
  int32_t version = 0;
  std::string type;
  std::string group;
  std::string target_name;
  float start_cut = 0.0f;
  float duration = 0.0f;
  float auto_zoom_scale = 1.0f;
  bool allow_seamless = false;
  bool apply_motion_blur = false;
  bool auto_zoom_on = false;
  bool shake_on = false;
  bool shake_ang_vel_mod_on = false;
  bool disable_csm = false;
  bool disable_car_rendering = false;
  bool disable_cubemap = false;
  bool mirror_rhd = false;
  bool override_shaky_params = false;
  bool override_target_smoothing = false;
  bool target_smoothing_on = false;

  // Anim header.
  int32_t num_keys = 0;
  float const_vel_cam_speed = 0.0f;
  float ease_in = 0.0f;
  float ease_out = 0.0f;
  bool is_in_cockpit = false;
  std::string listener_position_type;
  std::string pos_anim_type;
  std::string rot_anim_type;
  std::string time_anim_type;

  // PostEffectsAnim header.
  std::string dof_mode;
  float motion_blur_amount = 0.0f;
  int32_t post_num_keys = 0;

  CutsceneFadeSpec fade_options;
  CutsceneFadeSpec fade_in;
  CutsceneFadeSpec fade_out;
  std::vector<CutsceneKeySpec> keys;
  std::vector<CutsceneKeySpec> post_keys;
};

struct CutsceneEventTriggerSpec {
  float event_time = 0.0f;
  std::string id;
  std::string name;
  std::string event;
  std::string event_alt;
  std::string alt_event_trigger;
  std::string anim_name;
  std::string idle_anim_name;
  std::string emitter_name;
  std::string filename;
  std::string group;
  std::string parent;
  int32_t car_id = 0;
  bool all_drivers = false;
  bool hide = false;
  bool loop = false;
  bool snap_to_ground = false;
  bool exit_cutscene_on_finish = false;
  bool finish_immediately = false;
  float idle_anim_start = 0.0f;
  float draw_distance = 0.0f;
  float duration = 0.0f;
  float initial_speed = 0.0f;
  float rotation = 0.0f;
  float time_limit = 0.0f;
  float time_till_release = 0.0f;
  float time_to_wait_before_finishing = 0.0f;
  float min_interval = 0.0f;
  float max_interval = 0.0f;
  std::array<float, 3> pos{0.0f, 0.0f, 0.0f};
};

struct CutsceneActivitySpec {
  std::string name;
  std::string type;
};

struct CutsceneSpec {
  std::string name;
  std::string playback_mode;
  float duration = 0.0f;
  float loop_from = 0.0f;
  bool mirror_rhd = false;
  int32_t camera_physics_layers = 0;
  std::string cut_queue_type;
  int32_t declared_num_cams = 0;
  std::array<float, 4> car_position{0.0f, 0.0f, 0.0f, 0.0f};
  float car_steer_angle = 0.0f;
  float car_yaw = 0.0f;
  float dynamic_limit_current_fwd = 0.0f;
  float dynamic_limit_next_fwd = 0.0f;
  float jump_prediction_time = 0.0f;
  std::vector<CutsceneActivitySpec> activities;
  std::vector<CutsceneCamSpec> cams;
  std::vector<CutsceneEventTriggerSpec> event_triggers;
};

struct CutsceneManifest {
  std::vector<CutsceneSpec> cutscenes;
};

bool parse_gamemode_state_group_xml(std::string_view xml, GamemodeStateGroup& out);
bool parse_cutscene_manifest_xml(std::string_view xml, CutsceneManifest& out);

}  // namespace fh1
