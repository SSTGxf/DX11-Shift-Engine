#include "titles/fh2/fh2_slice6_hud_scenes.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <initializer_list>
#include <string>
#include <string_view>

#include "games/fh2/fh2_session.h"
#include "hud_scene.h"
#include "hud_screen.h"
#include "scene_screen.h"
#include "scene_timeline.h"
#include "shift/catalog/string_table_resolver.h"
#include "shift/core/string_utils.h"
#include "titles/fh2/fh2_road_director.h"
#include "ui/ui4_scene_toolkit.h"

namespace carview {
namespace {

constexpr const char* kHudSceneName = "947_HUD";
constexpr const char* kEncounterIntroScene = "H_RACE_ENCOUNTER";
constexpr const char* kEncounterPostScene = "H_POST_RACE_ENCOUNTER";
constexpr float kSpeedCamPhase1DurationS = 1.5f;
constexpr float kSpeedCamUnitGap = 10.0f;
constexpr float kCreditIconGap = 8.0f;
constexpr float kNotifyCentreX = 640.0f;
constexpr float kNotifyPadL = 16.0f;
constexpr float kNotifyPadR = 22.0f;
constexpr float kNotifyIconW = 42.0f;
constexpr float kNotifyGap = 12.0f;

std::string loc_upper(const shift::catalog::StringTableResolver* loc, std::string_view table, std::string_view id,
                      std::string_view fallback) {
  if (loc) {
    if (auto res = loc->resolve_in_table(table, id); res && !res->empty()) {
      return shift::core::upper_ascii(*res);
    }
  }
  return shift::core::upper_ascii(fallback);
}

std::string format_credits_comma(int64_t cr) {
  const bool neg = cr < 0;
  std::string digits = std::to_string(neg ? -cr : cr);
  std::string out;
  out.reserve(digits.size() + digits.size() / 3u + 6u);
  if (neg) out.push_back('-');
  for (size_t i = 0; i < digits.size(); ++i) {
    if (i > 0u && ((digits.size() - i) % 3u) == 0u) out.push_back(',');
    out.push_back(digits[i]);
  }
  out += " CR";
  return out;
}

float left_align_dx(const SceneDraw& sd, int node, std::string_view text, float target_left) {
  if (node < 0) return 0.0f;
  const float w = sd.measure(node, text);
  const float ax = sd.at(node)[0];
  const auto align = sd.style(node, {}, 0).align;
  if (align == ui::Align::kCenter) return (target_left + 0.5f * w) - ax;
  if (align == ui::Align::kRight) return (target_left + w) - ax;
  return target_left - ax;
}

std::string_view pick_component_slide(SceneScreen& sc, std::string_view slot_key, int comp_node,
                                      std::initializer_list<std::string_view> candidates) {
  const fh1::UiScene* raw = sc.scene().scene();
  if (!raw || !raw->has_bgf || !raw->bgf.has_timeline || comp_node < 0) return {};
  SceneTimeline& tl = ui4_timeline_cache().acquire(slot_key, raw, /*init_all_components=*/false);
  if (!tl.ok()) return {};
  const int item = tl.item_of_node(comp_node);
  if (item < 0) return {};
  for (std::string_view cand : candidates) {
    if (!cand.empty() && raw->bgf.find_slide(uint32_t(item), cand) >= 0) return cand;
  }
  return {};
}

void bind_speed_camera_phase2(SceneScreen& sc, const SceneDraw& sd, int group, float center_x, float speed_y,
                              const Fh2Slice6HudState& st) {
  const int title = ui4kit::find_child(sd, group, "Title");
  const int title_txt = ui4kit::find_child(sd, title, "Text");
  const float raw_title_y = (title_txt >= 0) ? sd.at(title_txt)[1] : (speed_y - 34.0f);
  const float top_line_y = (std::fabs(raw_title_y - speed_y) < 18.0f) ? (speed_y - 34.0f) : raw_title_y;
  const int pb_group = ui4kit::find_child(sd, group, "SpeedPB");
  const int pb_icon = ui4kit::find_child(sd, group, "PBIcon");
  const int offline_cr = ui4kit::find_child(sd, group, "OfflineCredits");

  if (!st.speed_camera_new_pb && st.speed_camera_best_kmh > 0.5) {
    sc.hide(title);
    sc.hide(pb_icon);
    if (pb_group >= 0) {
      const double disp_pb = st.metric_units ? st.speed_camera_best_kmh : (st.speed_camera_best_kmh * 0.62137119);
      char pb_buf[48];
      std::snprintf(pb_buf, sizeof(pb_buf), "PB: %.2f", disp_pb);
      ui4kit::show_subtree_raised(sc, pb_group, 1.0f);
      sc.hide(ui4kit::find_child(sd, pb_group, "Bar"));
      const int pb_txt = ui4kit::find_child(sd, pb_group, "Text");
      sc.text(pb_txt, pb_buf);
      if (pb_txt >= 0) {
        const float tw = sd.measure(pb_txt, pb_buf);
        sc.at(pb_txt).dx = left_align_dx(sd, pb_txt, pb_buf, center_x - 0.5f * tw);
        sc.at(pb_txt).dy = top_line_y - sd.at(pb_txt)[1];
      }
    }
  } else if (st.speed_camera_new_pb) {
    sc.hide(title);
    sc.hide(pb_group);
    if (pb_icon >= 0) {
      const std::string new_pb_s = loc_upper(st.loc, "Activities", "IDS_NewPB", "NEW PB!");
      ui4kit::show_subtree_raised(sc, pb_icon, 1.0f);
      sc.hide(ui4kit::find_child(sd, pb_icon, "Rectangle"));
      sc.hide(ui4kit::find_child(sd, pb_icon, "Tape"));
      if (const int t = ui4kit::find_child(sd, pb_icon, "NEW_PB"); t >= 0) {
        sc.text(t, new_pb_s);
        const float tw = sd.measure(t, new_pb_s);
        sc.at(t).dx = left_align_dx(sd, t, new_pb_s, center_x - 0.5f * tw);
        sc.at(t).dy = top_line_y - sd.at(t)[1];
      }
    }
  } else {
    sc.hide(pb_group);
    sc.hide(pb_icon);
  }

  if (offline_cr >= 0) {
    if (st.speed_camera_reward_cr > 0) {
      ui4kit::show_subtree_raised(sc, offline_cr, 1.0f);
      const int cr_grp = ui4kit::find_child(sd, offline_cr, "Credits");
      const int cr_parent = (cr_grp >= 0) ? cr_grp : offline_cr;
      const int cr_txt = ui4kit::find_child(sd, cr_parent, "CreditsText");
      const int cr_icon = ui4kit::find_child(sd, cr_parent, "CreditIcon_38px");
      const std::string reward_s = "+ " + std::to_string(st.speed_camera_reward_cr);
      if (cr_txt >= 0) sc.text(cr_txt, reward_s);
      if (cr_txt >= 0 && cr_icon >= 0) {
        const float tw = sd.measure(cr_txt, reward_s);
        const auto ir = sd.rect(cr_icon);
        const float iw = std::clamp(ir[2] - ir[0], 14.0f, 38.0f);
        const float total_w = tw + kCreditIconGap + iw;
        const float left = center_x - 0.5f * total_w;
        const float raw_cy = sd.at(cr_txt)[1];
        const float cr_dy = (std::fabs(raw_cy - speed_y) < 20.0f) ? ((speed_y + 44.0f) - raw_cy) : 0.0f;
        sc.at(cr_txt).dx = left_align_dx(sd, cr_txt, reward_s, left);
        sc.at(cr_txt).dy = cr_dy;
        sc.at(cr_icon).dx = (left + tw + kCreditIconGap) - ir[0];
        sc.at(cr_icon).dy = cr_dy;
      }
    } else {
      sc.hide(offline_cr);
    }
  }
}

bool draw_slice6_speed_camera(const Fh2Slice6HudState& st, float fw, float fh, float sc_val, ui::List& out_ui) {
  if (!st.speed_camera_active || st.speed_camera_alpha <= 0.01f) return false;
  SceneScreen sc(kHudSceneName);
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  // Resolve the real SpeedCamera widget via its unique SpeedGroup child (947_HUD also has
  // an earlier ActivationPrompt/.../SpeedCamera icon node with the same name).
  const int group = sc.node("SpeedGroup");
  const fh1::UiScene* raw_sc = sd.scene();
  const int root = (group >= 0 && raw_sc && size_t(group) < raw_sc->nodes.size()) ? raw_sc->nodes[size_t(group)].parent
                                                                                  : sc.node("SpeedCamera");
  if (root < 0 || group < 0) return false;

  sc.bindings().fit_text = false;
  sc.bindings().opacity = std::clamp(st.speed_camera_alpha, 0.0f, 1.0f);
  const bool in_phase2 = !st.speed_camera_live_zone && (st.speed_camera_elapsed_s >= kSpeedCamPhase1DurationS);

  // Unconditionally raise SpeedCamera root & SpeedGroup so zero-alpha BSG rest states never hide the banner.
  sc.show(root, 1.0f);
  sc.show(group, 1.0f);

  const float raw_gx = sd.at(group)[0];
  const float center_x = (raw_gx > 120.0f && raw_gx < 1160.0f) ? raw_gx : 640.0f;

  const double disp_speed = st.metric_units ? st.speed_camera_kmh : (st.speed_camera_kmh * 0.62137119);
  char spd_buf[32];
  std::snprintf(spd_buf, sizeof(spd_buf), "%.2f", disp_speed);
  const std::string unit_s = st.metric_units ? loc_upper(st.loc, "Activities", "IDS_KmPerHour", "KM/H")
                                             : loc_upper(st.loc, "Activities", "IDS_Mph", "MPH");
  const std::string kind_title = st.speed_camera_is_zone
                                     ? loc_upper(st.loc, "Activities", "IDS_SpeedZone", "SPEED ZONE")
                                     : loc_upper(st.loc, "Activities", "IDS_Description_SpeedCamera", "SPEED TRAP");

  float speed_y = 602.0f;
  if (const int speed = ui4kit::find_child(sd, group, "Speed"); speed >= 0) {
    ui4kit::show_subtree_raised(sc, speed, 1.0f);
    sc.hide(ui4kit::find_child(sd, speed, "Tape"));
    const int num = ui4kit::find_child(sd, speed, "speed");
    const int unit = ui4kit::find_child(sd, speed, "mph");
    sc.text(num, spd_buf);
    sc.text(unit, unit_s);
    if (num >= 0) speed_y = sd.at(num)[1];
    if (num >= 0 && unit >= 0) {
      const float nw = sd.measure(num, spd_buf);
      const float uw = sd.measure(unit, unit_s);
      const float total = nw + kSpeedCamUnitGap + uw;
      const float left = center_x - 0.5f * total;
      sc.at(num).dx = left_align_dx(sd, num, spd_buf, left);
      sc.at(unit).dx = left_align_dx(sd, unit, unit_s, left + nw + kSpeedCamUnitGap);
    }
  }

  if (!in_phase2) {
    if (const int title = ui4kit::find_child(sd, group, "Title"); title >= 0) {
      ui4kit::show_subtree_raised(sc, title, 1.0f);
      sc.hide(ui4kit::find_child(sd, title, "Bar"));
      const int title_txt = ui4kit::find_child(sd, title, "Text");
      sc.text(title_txt, kind_title);
      if (title_txt >= 0) {
        const float tw = sd.measure(title_txt, kind_title);
        sc.at(title_txt).dx = left_align_dx(sd, title_txt, kind_title, center_x - 0.5f * tw);
        if (std::fabs(sd.at(title_txt)[1] - speed_y) < 18.0f) {
          sc.at(title_txt).dy = (speed_y - 34.0f) - sd.at(title_txt)[1];
        }
      }
    }
    sc.hide(ui4kit::find_child(sd, group, "SpeedPB"));
    sc.hide(ui4kit::find_child(sd, group, "PBIcon"));
    sc.hide(ui4kit::find_child(sd, group, "OfflineCredits"));
  } else {
    bind_speed_camera_phase2(sc, sd, group, center_x, speed_y, st);
  }

  sc.hide(ui4kit::find_child(sd, group, "Flash"));
  sc.hide(ui4kit::find_child(sd, root, "CompLines"));
  sc.hide(ui4kit::find_child(sd, root, "Summary"));
  sc.hide(ui4kit::find_child(sd, root, "LeaderboardText"));
  return sc.draw(out_ui, hud_frame(HudAnchor::kBottom, fw, fh, sc_val), root) > 0;
}

bool draw_slice6_board_notification(const Fh2Slice6HudState& st, float fw, float fh, float sc_val, ui::List& out_ui) {
  if (!st.board_toast_active || st.board_toast_title.empty() || st.board_toast_alpha <= 0.01f) return false;
  SceneScreen sc(kHudSceneName);
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  const int root = sc.node("CombinedNotification");
  const int state_node = ui4kit::find_child(sd, root, "State");
  const int dt = ui4kit::find_child(sd, state_node, "DoubleTape");
  if (root < 0 || dt < 0) return false;

  sc.bindings().fit_text = false;
  sc.bindings().opacity = std::clamp(st.board_toast_alpha, 0.0f, 1.0f);

  const int anim_target = (state_node >= 0) ? state_node : root;
  const std::string_view slide =
      st.board_toast_is_barn
          ? pick_component_slide(sc, "fh2:slice6:CombinedNotification", anim_target, {"BARNFIND", "SHOW", "DEFAULT"})
          : pick_component_slide(sc, "fh2:slice6:CombinedNotification", anim_target,
                                 {"CRASHBOARD", "SMASHBOARD", "SHOW", "DEFAULT"});
  if (!slide.empty()) {
    (void)ui4_timeline_cache().drive_node_slide(sc, "fh2:slice6:CombinedNotification", anim_target, slide, st.dt_sec,
                                                root);
  }
  (void)ui4_timeline_cache().fire_event(sc, "fh2:slice6:CombinedNotification",
                                        st.board_toast_is_barn ? "SET_MODE_BARN_FIND" : "SET_MODE_SMASHBOARDS", 0.0f,
                                        root, false, root);

  sc.show(root, 1.0f);
  if (state_node >= 0) sc.show(state_node, 1.0f);
  sc.show(dt, 1.0f);
  sc.hide(ui4kit::find_child(sd, dt, "RankIcon"));
  sc.hide(ui4kit::find_child(sd, dt, "Credits"));
  sc.hide(ui4kit::find_child(sd, dt, "TEXT3"));

  const int t2 = ui4kit::find_child(sd, dt, "TEXT2");
  const int t1 = ui4kit::find_child(sd, dt, "TEXT1");
  const bool one_line = st.board_toast_detail.empty();
  const float tw = std::max(t2 >= 0 ? sd.measure(t2, st.board_toast_title) : 0.0f,
                            (one_line || t1 < 0) ? 0.0f : sd.measure(t1, st.board_toast_detail));
  const float total = std::clamp(kNotifyPadL + kNotifyIconW + kNotifyGap + tw + kNotifyPadR, 280.0f, 680.0f);
  const float left = kNotifyCentreX - 0.5f * total;
  const float text_x = left + kNotifyPadL + kNotifyIconW + kNotifyGap;

  if (t2 >= 0) {
    sc.show(t2, 1.0f);
    sc.text(t2, st.board_toast_title);
    sc.at(t2).dx = left_align_dx(sd, t2, st.board_toast_title, text_x);
    if (one_line && t1 >= 0) sc.at(t2).dy = 0.5f * (sd.at(t1)[1] - sd.at(t2)[1]);
  }
  if (t1 >= 0) {
    if (one_line) {
      sc.hide(t1);
    } else {
      sc.show(t1, 1.0f);
      sc.text(t1, st.board_toast_detail);
      sc.at(t1).dx = left_align_dx(sd, t1, st.board_toast_detail, text_x);
    }
  }

  for (const char* bg_name : {"Panel", "Panel2", "Speed_cam_bg"}) {
    if (const int bg = ui4kit::find_child(sd, dt, bg_name); bg >= 0) {
      sc.show(bg, bg_name[0] == 'S' ? 0.88f : 1.0f);
      sc.at(bg).dx = left - sd.rect(bg)[0];
      sc.at(bg).visible_width = total;
    }
  }

  if (const int icons = ui4kit::find_child(sd, dt, "Icons"); icons >= 0) {
    const std::string_view want_icon = st.board_toast_is_barn ? "Icon_Barnfind" : "Icon_CrashBoard";
    const float icon_cx = left + kNotifyPadL + 0.5f * kNotifyIconW;
    int picked = ui4kit::find_child(sd, icons, want_icon);
    if (picked < 0) picked = ui4kit::find_child(sd, icons, "MiscIcon");
    for (int c : sd.children_of(icons)) {
      if (c == picked) {
        ui4kit::show_subtree_raised(sc, c, 1.0f);
        sc.at(c).dx = icon_cx - sd.at(c)[0];
      } else {
        sc.hide(c);
      }
    }
  }

  return sc.draw(out_ui, hud_frame(HudAnchor::kBottom, fw, fh, sc_val), root) > 0;
}

bool draw_slice6_h2h_intro(const Fh2Slice6HudState& st, float fw, float fh, ui::List& out_ui) {
  SceneScreen sc(kEncounterIntroScene);
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  sc.bindings().fit_text = false;
  (void)ui4_timeline_cache().drive_slide(sc, "fh2:slice6:H_RACE_ENCOUNTER", "ANIM_IN", st.dt_sec);

  if (const int g = sc.node("Name"); g >= 0) {
    ui4kit::show_subtree_raised(sc, g, 1.0f);
    sc.text(sc.node("TEXT_NAME"), st.h2h_rival_name);
  }
  if (const int g = sc.node("Manufacturer"); g >= 0 && !st.h2h_rival_make.empty()) {
    ui4kit::show_subtree_raised(sc, g, 1.0f);
    sc.text(sc.node("TEXT_CARMAKE"), shift::core::upper_ascii(st.h2h_rival_make));
  }
  if (const int car = sc.node("TEXT_CAR_NAME"); car >= 0 && !st.h2h_rival_car.empty()) {
    sc.show(car, 1.0f);
    sc.text(car, st.h2h_rival_car);
  }
  if (const int pi = sc.node("TEXT_PI"); pi >= 0) {
    sc.show(pi, 1.0f);
    sc.text(pi, std::to_string(st.h2h_rival_pi));
  }
  if (const int cr = sc.node("TEXT_CREDITS"); cr >= 0) {
    if (const int cg = sc.node("Credits"); cg >= 0) ui4kit::show_subtree_raised(sc, cg, 1.0f);
    sc.text(cr, format_credits_comma(st.h2h_stake_cr));
  }
  return sc.draw(out_ui, SceneScreen::frame(fw, fh)) > 0;
}

bool draw_slice6_h2h_hud(const Fh2Slice6HudState& st, float fw, float fh, float sc_val, ui::List& out_ui) {
  if (st.h2h_finished) {
    SceneScreen sc(kEncounterPostScene);
    if (!sc.ok()) return false;
    sc.bindings().fit_text = false;
    const std::string_view slide = st.h2h_player_won ? "SHOW_POSITION_TAPE_FIRST" : "SHOW_POSITION_TAPE_NON_FIRST";
    (void)ui4_timeline_cache().drive_slide(sc, "fh2:slice6:H_POST_RACE_ENCOUNTER", slide, st.dt_sec);
    sc.text(sc.node("TEXT_TITLE"), "HEAD-TO-HEAD");
    sc.text(sc.node("TEXT_POSITION"), st.h2h_player_won ? "1ST" : "2ND");
    sc.text(sc.node("TEXT_STATUS"),
            st.h2h_player_won ? ("+" + format_credits_comma(st.h2h_stake_cr)) : ("VS " + st.h2h_rival_name));
    char tbuf[32];
    std::snprintf(tbuf, sizeof(tbuf), "%.2fS", std::max(0.0, st.h2h_elapsed_s));
    sc.text(sc.node("TEXT_TIME"), tbuf);
    sc.hide(sc.node("ButtonBar"));
    return sc.draw(out_ui, SceneScreen::frame(fw, fh)) > 0;
  }

  if (!st.h2h_active) return false;
  bool drew = false;
  if (st.h2h_elapsed_s < 3.6) {
    drew = draw_slice6_h2h_intro(st, fw, fh, out_ui) || drew;
  }

  SceneScreen sc(kHudSceneName);
  if (!sc.ok()) return drew;
  const int root = sc.node("RaceEncounter");
  if (root < 0) return drew;
  sc.bindings().fit_text = false;
  const std::string_view slide =
      pick_component_slide(sc, "fh2:slice6:RaceEncounter", root,
                           {"SHOW_ENCOUNTER_INITIATED", "SHOW_ENCOUNTER_INITIATED_COMPLETE", "SHOW", "DEFAULT"});
  if (!slide.empty()) {
    (void)ui4_timeline_cache().drive_node_slide(sc, "fh2:slice6:RaceEncounter", root, slide, st.dt_sec, root);
  } else {
    ui4kit::show_subtree_raised(sc, root, 1.0f);
  }
  const SceneDraw& sd = sc.scene();
  char dist_buf[64];
  if (st.metric_units) {
    std::snprintf(dist_buf, sizeof(dist_buf), "%.0f M  |  %s", std::max(0.0, st.h2h_dist_remaining_m),
                  st.h2h_leading ? "1ST" : "2ND");
  } else {
    const double yd = std::max(0.0, st.h2h_dist_remaining_m) * 1.09361;
    std::snprintf(dist_buf, sizeof(dist_buf), "%.0f YD  |  %s", yd, st.h2h_leading ? "1ST" : "2ND");
  }
  if (const int tn = ui4kit::find_first_text(sd, root); tn >= 0) {
    sc.text(tn, "H2H VS " + shift::core::upper_ascii(st.h2h_rival_name) + "  " + dist_buf);
  }
  return (sc.draw(out_ui, hud_frame(HudAnchor::kBottom, fw, fh, sc_val), root) > 0) || drew;
}

}  // namespace

bool render_fh2_native_autosave_icon(double anim_time_s, float alpha, float dt_sec, uint32_t fb_w, uint32_t fb_h,
                                     ui::List& out_ui, const shift::catalog::StringTableResolver* loc) {
  const float a = std::clamp(alpha, 0.0f, 1.0f);
  if (a <= 0.01f) return false;
  SceneScreen sc(kHudSceneName);
  if (!sc.ok()) return false;
  const int root = sc.node("AutosaveIcon");
  if (root < 0) return false;

  const float fw = float(std::max<uint32_t>(1u, fb_w));
  const float fh = float(std::max<uint32_t>(1u, fb_h));
  const float sc_val = std::min(fw / 1280.0f, fh / 720.0f);
  sc.bindings().fit_text = false;
  sc.bindings().opacity = a;

  const std::string_view slide =
      pick_component_slide(sc, "fh2:slice6:AutosaveIcon", root, {"SHOW", "SAVING", "ACTIVE", "ON", "DEFAULT"});
  if (!slide.empty()) {
    (void)ui4_timeline_cache().drive_node_slide(sc, "fh2:slice6:AutosaveIcon", root, slide, dt_sec, root);
  }
  ui4kit::show_subtree_raised(sc, root, 1.0f);
  const SceneDraw& sd = sc.scene();
  std::string save_lbl = "Saving";
  if (loc) {
    if (auto res = loc->resolve_in_table("Main", "IDS_Saving_Short"); res && !res->empty()) save_lbl = *res;
  }
  if (const int txt = ui4kit::find_child(sd, root, "Text"); txt >= 0) sc.text(txt, save_lbl);

  const float spin = float(std::fmod(anim_time_s * 4.5, 6.2831853));
  if (const int anim = ui4kit::find_child(sd, root, "IconAnimation"); anim >= 0) {
    sc.at(anim).extra_angle = spin;
    if (const int icon = ui4kit::find_child(sd, anim, "Icon"); icon >= 0) sc.at(icon).extra_angle = spin;
  } else {
    for (int c : sd.children_of(root)) {
      const std::string nm = shift::core::lower_ascii(sd.object_name(c));
      if (nm.find("spin") != std::string::npos || nm.find("icon") != std::string::npos) {
        sc.at(c).extra_angle = spin;
      }
    }
  }
  return sc.draw(out_ui, hud_frame(HudAnchor::kBottomRight, fw, fh, sc_val), root) > 0;
}

bool render_fh2_slice6_hud_from_sources(const Fh2Slice6HudSources& src, uint32_t fb_w, uint32_t fb_h,
                                        ui::List& out_ui) {
  Fh2Slice6HudState s6{};
  s6.metric_units = src.metric_units;
  s6.dt_sec = src.dt_sec;
  s6.loc = src.loc;
  s6.saving_active = src.saving_active;
  s6.saving_alpha = src.saving_alpha;
  s6.saving_anim_time_s = src.saving_anim_time_s;
  if (src.allow_activity_hud) {
    if (src.speed_banner_timer_s > 0.0f) {
      const float total_dur = src.speed_banner_is_zone ? 4.5f : 4.0f;
      s6.speed_camera_active = true;
      s6.speed_camera_is_zone = src.speed_banner_is_zone;
      s6.speed_camera_live_zone = false;
      s6.speed_camera_new_pb = src.speed_banner_pb;
      s6.speed_camera_kmh = src.speed_banner_kmh;
      s6.speed_camera_best_kmh = src.speed_banner_best_kmh;
      s6.speed_camera_elapsed_s = std::max(0.0f, total_dur - src.speed_banner_timer_s);
      s6.speed_camera_alpha = std::clamp(std::min(src.speed_banner_timer_s / 0.45f, 1.0f), 0.0f, 1.0f);
      s6.speed_camera_reward_cr = src.speed_banner_is_zone ? 250 : 100;
      s6.speed_camera_name = std::string(src.speed_banner_name);
    } else if (src.session) {
      const auto hs = src.session->hud_summary();
      if (hs.speed_zone_active) {
        s6.speed_camera_active = true;
        s6.speed_camera_is_zone = true;
        s6.speed_camera_live_zone = true;
        s6.speed_camera_kmh = hs.active_speed_zone_avg_kmh;
        s6.speed_camera_alpha = 1.0f;
        s6.speed_camera_name = hs.active_speed_zone_name;
      }
    }
    if (src.allow_board_toast && src.board_toast_timer_s > 0.0f && !src.board_toast_title.empty()) {
      s6.board_toast_active = true;
      s6.board_toast_is_barn = shift::core::icontains_ascii(src.board_toast_title, "barn");
      s6.board_toast_alpha = std::clamp(std::min(src.board_toast_timer_s / 0.45f, 1.0f), 0.0f, 1.0f);
      s6.board_toast_title = std::string(src.board_toast_title);
      s6.board_toast_detail = std::string(src.board_toast_detail);
    }
    if (src.h2h && src.h2h->active()) {
      s6.h2h_active = true;
      s6.h2h_leading = (src.h2h->player_dist_to_finish_m() <= src.h2h->rival_dist_to_finish_m());
      s6.h2h_dist_remaining_m = src.h2h->player_dist_to_finish_m();
      s6.h2h_total_distance_m = src.h2h->total_distance_m();
      s6.h2h_elapsed_s = src.h2h->elapsed_s();
      s6.h2h_stake_cr = src.h2h->stake_cr();
      s6.h2h_rival_name = src.h2h->rival_name();
    }
  }
  return render_fh2_slice6_hud_scenes(s6, fb_w, fb_h, out_ui);
}

bool render_fh2_slice6_hud_scenes(const Fh2Slice6HudState& st, uint32_t fb_w, uint32_t fb_h, ui::List& out_ui) {
  const float fw = float(std::max<uint32_t>(1u, fb_w));
  const float fh = float(std::max<uint32_t>(1u, fb_h));
  const float sc_val = std::min(fw / 1280.0f, fh / 720.0f);
  bool drew = false;

  // Priority queue for bottom-center 947_HUD widgets: SpeedCamera > CombinedNotification > RaceEncounter.
  if (st.speed_camera_active) {
    drew = draw_slice6_speed_camera(st, fw, fh, sc_val, out_ui) || drew;
  } else if (st.board_toast_active) {
    drew = draw_slice6_board_notification(st, fw, fh, sc_val, out_ui) || drew;
  } else if (st.h2h_active || st.h2h_finished) {
    drew = draw_slice6_h2h_hud(st, fw, fh, sc_val, out_ui) || drew;
  }

  if (st.saving_active) {
    drew = render_fh2_native_autosave_icon(st.saving_anim_time_s, st.saving_alpha, st.dt_sec, fb_w, fb_h, out_ui,
                                           st.loc) ||
           drew;
  }
  return drew;
}

}  // namespace carview
