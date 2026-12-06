#include "fh1data/xml_gamemode_flow.h"

#include <array>

#include "fh1data/xml_scan.h"

namespace fh1 {
namespace {

constexpr std::string_view kBehaviourParamKeys[] = {
    "accessType",
    "achievement",
    "activate",
    "activity",
    "activityName",
    "all_cars",
    "all_players",
    "allowIntroFlow",
    "allow_failure",
    "ambientEvent",
    "bankDrivingFeats",
    "blendFrom",
    "blendTo",
    "block",
    "car",
    "check_wristband",
    "cleanUp",
    "clear_reload_flag",
    "compress",
    "confirmskip",
    "credits",
    "cutscene_looping",
    "cutscene_transition",
    "deSpawnExisting",
    "decompress",
    "destination",
    "destination_object",
    "disable",
    "disableAI",
    "discover",
    "doinitialspawn",
    "doneOnCutsceneFinish",
    "duck",
    "duration",
    "ease",
    "enable",
    "enableFestival",
    "enableTraffic",
    "enabled",
    "fadeTime",
    "fade_in",
    "final_nemesis_race",
    "finished_type",
    "first",
    "flag",
    "force_take_control",
    "fromGameOptions",
    "gameplayEvent",
    "homespace",
    "ignoreAudioSnapshot",
    "initialSpawn",
    "location_name",
    "lock",
    "money",
    "multistage",
    "musicTrack",
    "mute",
    "normalBehaviourAfterListPlayed",
    "numberFrames",
    "pause",
    "positionNode",
    "position_mode",
    "race_specific",
    "reset_all_player_cars",
    "restorePosition",
    "restore_car",
    "scoreboardView",
    "set",
    "show",
    "show_hud",
    "slowing_down",
    "snapshotDLC",
    "spawn",
    "startAtBeginningOfTrack",
    "startWithFirstTrack",
    "store",
    "storePosition",
    "teleport",
    "time",
    "timeDelay",
    "track1",
    "track2",
    "track3",
    "trigger",
    "trigger_type",
    "useCareerBuyCar",
    "volume",
    "wait",
    "waitForRequests",
};

GamemodeBehaviour parse_behaviour(const XmlTag& tok) {
  GamemodeBehaviour b;
  b.id = std::string(xml_attr(tok, "id"));
  b.name = std::string(xml_attr(tok, "name"));
  b.type = std::string(xml_attr(tok, "type"));
  b.value = std::string(xml_attr(tok, "value"));
  b.state = std::string(xml_attr(tok, "state"));
  b.cutscene = std::string(xml_attr(tok, "cutscene"));
  b.cutscene_file = std::string(xml_attr(tok, "cutsceneFile"));
  b.filename = std::string(xml_attr(tok, "filename"));
  b.snapshot = std::string(xml_attr(tok, "snapshot"));
  b.station = std::string(xml_attr(tok, "station"));
  b.delay = xml_attr_f32(tok, "delay");
  b.fade_duration = xml_attr_f32(tok, "fade_duration");
  b.speed_mph = xml_attr_f32(tok, "speedMPH");
  b.pos = {xml_attr_f32(tok, "x"), xml_attr_f32(tok, "y"), xml_attr_f32(tok, "z")};
  b.rotation = xml_attr_f32(tok, "rotation");
  for (std::string_view key : kBehaviourParamKeys) {
    if (xml_has_attr(tok, key)) b.params.emplace_back(std::string(key), std::string(xml_attr(tok, key)));
  }
  return b;
}

CutsceneFadeSpec parse_fade_spec(const XmlTag& tok) {
  CutsceneFadeSpec f;
  f.color = {xml_attr_f32(tok, "Color.x"), xml_attr_f32(tok, "Color.y"), xml_attr_f32(tok, "Color.z"),
             xml_attr_f32(tok, "Color.w", 1.0f)};
  f.curve_type = std::string(xml_attr(tok, "CurveType"));
  f.duration = xml_attr_f32(tok, "Duration");
  f.hold_duration = xml_attr_f32(tok, "HoldDuration");
  return f;
}

CutsceneCamSpec parse_cam_header(const XmlTag& tok) {
  CutsceneCamSpec c;
  c.version = xml_attr_i32(tok, "Version");
  c.type = std::string(xml_attr(tok, "Type"));
  c.group = std::string(xml_attr(tok, "Group"));
  c.target_name = std::string(xml_attr(tok, "TargetName"));
  c.start_cut = xml_attr_f32(tok, "StartCut");
  c.duration = xml_attr_f32(tok, "duration");
  c.auto_zoom_scale = xml_attr_f32(tok, "AutoZoomScale", 1.0f);
  c.allow_seamless = xml_attr_bool(tok, "AllowSeemlessTransition");
  c.apply_motion_blur = xml_attr_bool(tok, "ApplyMotionBlur");
  c.auto_zoom_on = xml_attr_bool(tok, "AutoZoomOn");
  c.shake_on = xml_attr_bool(tok, "CameraManShakeOn");
  c.shake_ang_vel_mod_on = xml_attr_bool(tok, "CameraManShakeAngVelModOn");
  c.disable_csm = xml_attr_bool(tok, "DisableCSM");
  c.disable_car_rendering = xml_attr_bool(tok, "DisableCarRendering");
  c.disable_cubemap = xml_attr_bool(tok, "DisableCubemap");
  c.mirror_rhd = xml_attr_bool(tok, "MirrorForRightHandDrive");
  c.override_shaky_params = xml_attr_bool(tok, "OverrideShakyCamParams");
  c.override_target_smoothing = xml_attr_bool(tok, "OverrideTargetSmoothingParams");
  c.target_smoothing_on = xml_attr_bool(tok, "TargetSmoothingOn");
  return c;
}

CutsceneKeySpec parse_key_spec(const XmlTag& tok) {
  CutsceneKeySpec k;
  k.time = xml_attr_f32(tok, "Time");
  k.time_c0 = xml_attr_f32(tok, "TimeC0");
  k.pos = {xml_attr_f32(tok, "PosX"), xml_attr_f32(tok, "PosY"), xml_attr_f32(tok, "PosZ")};
  k.yaw = xml_attr_f32(tok, "Yaw");
  k.pitch = xml_attr_f32(tok, "Pitch");
  k.roll = xml_attr_f32(tok, "Roll");
  k.fov = xml_attr_f32(tok, "FOV", 45.0f);
  k.car_part = std::string(xml_attr(tok, "CarPart"));
  k.blur = xml_attr_f32(tok, "Blur");
  k.brightness = xml_attr_f32(tok, "Brightness");
  k.contrast = xml_attr_f32(tok, "Contrast", 1.0f);
  k.exposure = xml_attr_f32(tok, "Exposure");
  k.saturation = xml_attr_f32(tok, "Saturation", 1.0f);
  k.sepia = xml_attr_f32(tok, "Sepia");
  k.focal_distance = xml_attr_f32(tok, "FocalDistance");
  k.focal_length = xml_attr_f32(tok, "FocalLength");
  k.focal_max_blur = xml_attr_f32(tok, "FocalMaxBlur");
  k.vignette_top_name = std::string(xml_attr(tok, "VignetteTopName"));
  k.vignette_bottom_name = std::string(xml_attr(tok, "VignetteBottomName"));
  return k;
}

CutsceneEventTriggerSpec parse_event_trigger(const XmlTag& tok, float event_time) {
  CutsceneEventTriggerSpec t;
  t.event_time = event_time;
  t.id = std::string(xml_attr(tok, "id"));
  t.name = std::string(xml_attr(tok, "name"));
  t.event = std::string(xml_attr(tok, "event"));
  t.event_alt = std::string(xml_attr(tok, "eventAlt"));
  t.alt_event_trigger = std::string(xml_attr(tok, "altEventTrigger"));
  t.anim_name = std::string(xml_attr(tok, "animname"));
  t.idle_anim_name = std::string(xml_attr(tok, "idle_animname"));
  t.emitter_name = std::string(xml_attr(tok, "emitterName"));
  t.filename = std::string(xml_attr(tok, "filename"));
  t.group = std::string(xml_attr(tok, "group"));
  t.parent = std::string(xml_attr(tok, "parent"));
  t.car_id = xml_attr_i32(tok, "CarID");
  t.all_drivers = xml_attr_bool(tok, "AllDrivers");
  t.hide = xml_attr_bool(tok, "Hide");
  t.loop = xml_attr_bool(tok, "loop");
  t.snap_to_ground = xml_attr_bool(tok, "snapToGround");
  t.exit_cutscene_on_finish = xml_attr_bool(tok, "exitCutsceneOnFinish");
  t.finish_immediately = xml_attr_bool(tok, "finishImmediately");
  t.idle_anim_start = xml_attr_f32(tok, "IdleAnimStart");
  t.draw_distance = xml_attr_f32(tok, "draw_distance");
  t.duration = xml_attr_f32(tok, "duration");
  t.initial_speed = xml_attr_f32(tok, "initialSpeed");
  t.rotation = xml_attr_f32(tok, "rotation");
  t.time_limit = xml_attr_f32(tok, "timeLimit");
  t.time_till_release = xml_attr_f32(tok, "timeTillRelease");
  t.time_to_wait_before_finishing = xml_attr_f32(tok, "time_to_wait_before_finishing");
  t.min_interval = xml_attr_f32(tok, "minInterval");
  t.max_interval = xml_attr_f32(tok, "maxInterval");
  t.pos = {xml_attr_f32(tok, "x"), xml_attr_f32(tok, "y"), xml_attr_f32(tok, "z")};
  return t;
}

void parse_state_child_tag(const XmlTag& tok, bool in_radio, GamemodeState& st) {
  if (in_radio && (tok.name == "Festival" || tok.name == "Immediate")) {
    GamemodeRadioDjRule r;
    r.is_festival = (tok.name == "Festival");
    r.enabled = xml_attr_bool(tok, "enabled");
    r.gameplay_event = std::string(xml_attr(tok, "gameplayEvent"));
    r.misc = std::string(xml_attr(tok, "misc"));
    r.count_val = xml_attr_i32(tok, "countVal");
    r.group = std::string(xml_attr(tok, "group"));
    r.music_duck_on_finish = xml_attr_bool(tok, "musicDuckOnFinish");
    r.time_delay = xml_attr_f32(tok, "timeDelay");
    r.trigger_id = std::string(xml_attr(tok, "triggerId"));
    st.radio_dj_rules.push_back(std::move(r));
    return;
  }
  if (tok.name == "Entry" || tok.name == "entry") {
    st.entries.push_back({std::string(xml_attr(tok, "id")), std::string(xml_attr(tok, "target"))});
  } else if (tok.name == "Exit" || tok.name == "exit") {
    st.exits.push_back({std::string(xml_attr(tok, "id")), std::string(xml_attr(tok, "target"))});
  } else if (tok.name == "Transition") {
    st.transitions.push_back({std::string(xml_attr(tok, "id")), std::string(xml_attr(tok, "target"))});
  } else if (tok.name == "EntryFlag") {
    st.entry_flags.push_back({std::string(xml_attr(tok, "id")), std::string(xml_attr(tok, "entry"))});
  } else if (tok.name == "Node" || tok.name == "node") {
    st.nodes.push_back({std::string(xml_attr(tok, "id")), std::string(xml_attr(tok, "state"))});
  } else if (tok.name == "StateSubstitute") {
    st.substitutes.push_back({std::string(xml_attr(tok, "state")), std::string(xml_attr(tok, "substitute"))});
  } else if (tok.name == "Attribute") {
    st.attributes.push_back({std::string(xml_attr(tok, "id")), std::string(xml_attr(tok, "value"))});
  } else if (tok.name == "Behaviour" || tok.name == "behaviour") {
    st.behaviours.push_back(parse_behaviour(tok));
  }
}

void parse_cam_child_tag(const XmlTag& tok, bool& in_post, CutsceneCamSpec& cam) {
  if (tok.name == "Anim" && !tok.closing) {
    cam.const_vel_cam_speed = xml_attr_f32(tok, "ConstVelCamSpeed");
    cam.ease_in = xml_attr_f32(tok, "EaseIn");
    cam.ease_out = xml_attr_f32(tok, "EaseOut");
    cam.is_in_cockpit = xml_attr_bool(tok, "IsInCockpit");
    cam.listener_position_type = std::string(xml_attr(tok, "ListenerPositionType"));
    cam.num_keys = xml_attr_i32(tok, "NumKeys");
    cam.pos_anim_type = std::string(xml_attr(tok, "PosAnimType"));
    cam.rot_anim_type = std::string(xml_attr(tok, "RotAnimType"));
    cam.time_anim_type = std::string(xml_attr(tok, "TimeAnimType"));
  } else if (tok.name == "PostEffectsAnim") {
    in_post = !tok.closing && !tok.self_closing;
    if (!tok.closing) {
      cam.dof_mode = std::string(xml_attr(tok, "DOFMode"));
      cam.motion_blur_amount = xml_attr_f32(tok, "MotionBlurAmount");
      cam.post_num_keys = xml_attr_i32(tok, "NumKeys");
    }
  } else if (tok.name == "Key" && !tok.closing) {
    auto& dst = in_post ? cam.post_keys : cam.keys;
    dst.push_back(parse_key_spec(tok));
  } else if (tok.name == "FadeOptions" && !tok.closing) {
    cam.fade_options = parse_fade_spec(tok);
  } else if (tok.name == "FadeInOptions" && !tok.closing) {
    cam.fade_in = parse_fade_spec(tok);
  } else if (tok.name == "FadeOutOptions" && !tok.closing) {
    cam.fade_out = parse_fade_spec(tok);
  }
}

}  // namespace

bool parse_gamemode_state_group_xml(std::string_view xml, GamemodeStateGroup& out) {
  out = GamemodeStateGroup{};
  bool in_group = false;
  bool in_radio = false;
  GamemodeState* cur = nullptr;

  size_t pos = 0;
  XmlTag tok;
  while (next_xml_tag(xml, pos, tok)) {
    if (tok.name == "StateGroup") {
      in_group = !tok.closing;
      if (!tok.closing) out.id = std::string(xml_attr(tok, "id"));
      continue;
    }
    if (!in_group) continue;
    if (tok.name == "State" || tok.name == "state") {
      if (tok.closing) {
        cur = nullptr;
        in_radio = false;
      } else {
        GamemodeState s;
        s.id = std::string(xml_attr(tok, "id"));
        out.states.push_back(std::move(s));
        cur = tok.self_closing ? nullptr : &out.states.back();
      }
      continue;
    }
    if (!cur) continue;
    if (tok.name == "RadioDJRequests") {
      in_radio = !tok.closing && !tok.self_closing;
      continue;
    }
    if (!tok.closing) parse_state_child_tag(tok, in_radio, *cur);
  }
  return !out.id.empty() || !out.states.empty();
}

bool parse_cutscene_manifest_xml(std::string_view xml, CutsceneManifest& out) {
  out = CutsceneManifest{};
  bool seen_manager = false;
  bool in_activities = false;
  bool in_events = false;
  bool in_post = false;
  float cur_event_time = 0.0f;
  CutsceneSpec* cs = nullptr;
  CutsceneCamSpec* cam = nullptr;

  size_t pos = 0;
  XmlTag tok;
  while (next_xml_tag(xml, pos, tok)) {
    if (tok.name == "CutsceneManager") {
      seen_manager = true;
      continue;
    }
    if (tok.name == "Cutscene") {
      if (tok.closing) {
        cs = nullptr;
        cam = nullptr;
      } else {
        CutsceneSpec s;
        s.name = std::string(xml_attr(tok, "name"));
        s.playback_mode = std::string(xml_attr(tok, "PlaybackMode"));
        s.duration = xml_attr_f32(tok, "Duration");
        s.loop_from = xml_attr_f32(tok, "LoopFrom");
        s.mirror_rhd = xml_attr_bool(tok, "MirrorForRightHandDrive");
        out.cutscenes.push_back(std::move(s));
        cs = tok.self_closing ? nullptr : &out.cutscenes.back();
      }
      continue;
    }
    if (!cs) continue;
    if (tok.name == "Cam") {
      if (tok.closing) {
        cam = nullptr;
        in_post = false;
      } else {
        cs->cams.push_back(parse_cam_header(tok));
        cam = tok.self_closing ? nullptr : &cs->cams.back();
      }
      continue;
    }
    if (cam) {
      parse_cam_child_tag(tok, in_post, *cam);
      continue;
    }
    if (tok.name == "ActivityManager") {
      in_activities = !tok.closing && !tok.self_closing;
    } else if (in_activities && tok.name == "Activity" && !tok.closing) {
      cs->activities.push_back({std::string(xml_attr(tok, "name")), std::string(xml_attr(tok, "type"))});
    } else if (tok.name == "CameraPhysics" && !tok.closing) {
      cs->camera_physics_layers = xml_attr_i32(tok, "NumLayers");
    } else if (tok.name == "Cams" && !tok.closing) {
      cs->cut_queue_type = std::string(xml_attr(tok, "CutQueueType"));
      cs->declared_num_cams = xml_attr_i32(tok, "NumCams");
    } else if (tok.name == "CarPositioning" && !tok.closing) {
      cs->car_position = {xml_attr_f32(tok, "CarPosition.x"), xml_attr_f32(tok, "CarPosition.y"),
                          xml_attr_f32(tok, "CarPosition.z"), xml_attr_f32(tok, "CarPosition.w")};
      cs->car_steer_angle = xml_attr_f32(tok, "CarSteerAngle");
      cs->car_yaw = xml_attr_f32(tok, "CarYaw");
    } else if (tok.name == "DynamicLimiting" && !tok.closing) {
      cs->dynamic_limit_current_fwd = xml_attr_f32(tok, "DynamicLimitCurrentZoneForward");
      cs->dynamic_limit_next_fwd = xml_attr_f32(tok, "DynamicLimitNextZoneForward");
      cs->jump_prediction_time = xml_attr_f32(tok, "JumpPredictionTime");
    } else if (tok.name == "Events") {
      in_events = !tok.closing && !tok.self_closing;
    } else if (in_events && tok.name == "Event" && !tok.closing) {
      cur_event_time = xml_attr_f32(tok, "time");
    } else if (tok.name == "EventTrigger" && !tok.closing) {
      cs->event_triggers.push_back(parse_event_trigger(tok, cur_event_time));
    }
  }
  return seen_manager || !out.cutscenes.empty();
}

}  // namespace fh1
