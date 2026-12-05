#include "fh2_retail_ui.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "fh1data/ui_scene.h"
#include "fh1data/xds.h"
#include "game_hud.h"
#include "hud_scene.h"
#include "scene_screen.h"
#include "scene_timeline.h"
#include "ui4_chrome.h"

namespace carview {

struct Fh2RetailUiBridge {
  shift::vfs::StreamingZipArchive ui_zip;
  shift::vfs::StreamingZipArchive tex_zip;
  shift::vfs::StreamingZipArchive horizon_zip;
  std::unordered_map<std::string, std::unique_ptr<fh1::UiScene>> scene_cache;
  std::unordered_set<std::string> failed_textures;
  const shift::vfs::VirtualFileSystem* vfs = nullptr;
  const shift::catalog::StringTableResolver* loc = nullptr;
};

namespace {

std::string lower_ascii(std::string_view s) {
  std::string out(s);
  for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return out;
}

std::string upper_ascii(std::string_view s) {
  std::string out(s);
  for (char& c : out) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
  return out;
}

bool ends_with_ci(std::string_view s, std::string_view suffix) {
  if (s.size() < suffix.size()) return false;
  return lower_ascii(s.substr(s.size() - suffix.size())) == lower_ascii(suffix);
}

int child(const SceneDraw& sd, int parent, std::string_view name) {
  if (parent < 0) return -1;
  for (int c : sd.children_of(parent)) {
    if (sd.object_name(c) == name) return c;
  }
  return -1;
}

int child_path(const SceneDraw& sd, int parent, std::string_view path) {
  int n = parent;
  while (n >= 0 && !path.empty()) {
    const size_t cut = path.find('/');
    n = child(sd, n, path.substr(0, cut));
    path = (cut == std::string_view::npos) ? std::string_view{} : path.substr(cut + 1);
  }
  return n;
}

void show_subtree_raised(SceneScreen& sc, int node, float root_alpha = 1.0f) {
  if (node < 0) return;
  sc.show(node, root_alpha);
  const fh1::UiScene* scene = sc.scene().scene();
  std::function<void(int)> walk = [&](int cur) {
    for (int c : sc.scene().children_of(cur)) {
      if (scene && scene->nodes[size_t(c)].opacity <= 1e-4f) {
        sc.at(c).alpha = 1.0f;
      }
      walk(c);
    }
  };
  walk(node);
}

std::string format_credits(int64_t cr) {
  std::string s = std::to_string(std::max<int64_t>(0, cr));
  std::string out;
  out.reserve(s.size() + s.size() / 3);
  for (size_t i = 0; i < s.size(); ++i) {
    if (i > 0 && (s.size() - i) % 3 == 0) out.push_back(',');
    out.push_back(s[i]);
  }
  return out;
}

std::string loc_or(const shift::catalog::StringTableResolver* loc, std::string_view key, std::string_view fallback) {
  if (loc && !key.empty()) {
    if (auto res = loc->resolve(key); res && !res->empty()) return *res;
  }
  return std::string(fallback);
}

std::string class_sm_texture(std::string_view cls) {
  const std::string c = upper_ascii(cls);
  if (c == "D") return "PICLASS/CLASS_D_SM";
  if (c == "C") return "PICLASS/CLASS_C_SM";
  if (c == "B") return "PICLASS/CLASS_B_SM";
  if (c == "A") return "PICLASS/CLASS_A_SM";
  if (c == "S1") return "PICLASS/CLASS_S1_SM";
  if (c == "S2") return "PICLASS/CLASS_S2_SM";
  if (c == "X" || c == "R1" || c == "R2" || c == "R3") return "PICLASS/CLASS_X_SM";
  return "PICLASS/CLASS_S1_SM";
}

std::string class_lg_texture(std::string_view cls) {
  const std::string c = upper_ascii(cls);
  if (c == "D") return "PICLASS/CLASS_D";
  if (c == "C") return "PICLASS/CLASS_C";
  if (c == "B") return "PICLASS/CLASS_B";
  if (c == "A") return "PICLASS/CLASS_A";
  if (c == "S1") return "PICLASS/CLASS_S1";
  if (c == "S2") return "PICLASS/CLASS_S2";
  if (c == "X") return "PICLASS/CLASS_X";
  return "PICLASS/CLASS_A";
}

// Truncates text cleanly with "..." so its measured width never exceeds `max_w` (canvas px).
std::string clamp_text_width(const SceneDraw& sd, int node, std::string_view raw, float max_w) {
  if (node < 0 || max_w <= 16.0f || sd.measure(node, raw) <= max_w) return std::string(raw);
  std::string s(raw);
  while (s.size() > 3u) {
    s.pop_back();
    while (!s.empty() && (static_cast<unsigned char>(s.back()) & 0xC0u) == 0x80u) s.pop_back();
    if (sd.measure(node, s + "...") <= max_w) return s + "...";
  }
  return s.empty() ? std::string(raw) : (s + "...");
}

// Binds FH2's shared Anthem PlayerBar (MiddleRow CarInfo + BottomRow PlayerInfo/CreditInfo,
// hiding TopRow SP/MP wristband clutter and reflowing PlayerInfo left of CreditInfo with zero overlap).
void bind_anthem_player_bar(SceneScreen& sc, int player_bar, const Fh2RetailMenuContext& ctx) {
  if (player_bar < 0) return;
  const SceneDraw& sd = sc.scene();
  sc.show(player_bar, 1.0f);
  sc.hide(child(sd, player_bar, "TopRow"));
  if (const int mid = child(sd, player_bar, "MiddleRow"); mid >= 0) {
    sc.show(mid, 1.0f);
    const int ci = child(sd, mid, "CarInfo");
    sc.show(ci, 1.0f);
    const int car_txt = child(sd, ci, "TEXT_CAR");
    sc.text(car_txt, clamp_text_width(sd, car_txt, ctx.car_name, 320.0f));
    if (const int cls_sm = child(sd, ci, "CLASS_SM"); cls_sm >= 0) {
      sc.show(cls_sm, 1.0f);
      const int grp = child(sd, cls_sm, "Group");
      const int pi_node = (grp >= 0) ? child(sd, grp, "TEXT_PI") : sd.find("TEXT_PI", cls_sm);
      sc.text(pi_node, std::to_string(ctx.car_pi));
      if (const int badge = sd.find("CLASS_A", cls_sm); badge >= 0) {
        sc.at(badge).texture = class_sm_texture(ctx.car_class);
      }
    }
  }
  if (const int bot = child(sd, player_bar, "BottomRow"); bot >= 0) {
    sc.show(bot, 1.0f);
    const std::string cr_str = format_credits(ctx.credits);
    float credit_left_x = 1140.0f;
    if (const int cr = child(sd, bot, "CreditInfo"); cr >= 0) {
      sc.show(cr, 1.0f);
      const int cr_txt = child(sd, cr, "TEXT_CR");
      const int cr_ico = child(sd, cr, "CreditIcon_38px");
      sc.text(cr_txt, cr_str);
      const float cr_w = (cr_txt >= 0) ? sd.measure(cr_txt, cr_str) : 64.0f;
      const float target_cr_x = 1234.0f - cr_w;
      const float orig_cr_x = (cr_txt >= 0) ? sd.at(cr_txt)[0] : 1205.0f;
      const float shift_cr = target_cr_x - orig_cr_x;
      sc.at(cr).dx = shift_cr;
      credit_left_x = (cr_ico >= 0) ? (sd.rect(cr_ico)[0] + shift_cr) : (target_cr_x - 32.0f);
    }
    const int sb1 = child(sd, bot, "SplitBar1");
    const float split_x = credit_left_x - 14.0f;
    if (sb1 >= 0) {
      sc.at(sb1).dx = split_x - sd.at(sb1)[0];
    }
    if (const int pi = child(sd, bot, "PlayerInfo"); pi >= 0) {
      sc.show(pi, 1.0f);
      const int ptxt = child(sd, pi, "TEXT_Player");
      sc.text(ptxt, ctx.player_name);
      const float pw = (ptxt >= 0) ? sd.measure(ptxt, ctx.player_name) : 96.0f;
      const float target_p_x = split_x - 16.0f - pw;
      const float orig_p_x = (ptxt >= 0) ? sd.at(ptxt)[0] : 1089.0f;
      sc.at(pi).dx = target_p_x - orig_p_x;
      if (const int wb = child(sd, pi, "Wristband"); wb >= 0) {
        sc.show(wb, 1.0f);
        if (const int lv = sd.find("Text", wb); lv >= 0) {
          sc.text(lv, std::to_string(std::max(1, ctx.driver_level)));
        }
      }
    }
    sc.hide(child(sd, bot, "TokenInfo"));
    sc.hide(child(sd, bot, "SplitBar2"));
  }
}

// Hides the inline scene ButtonBar placeholders (which have empty labels) and keeps its
// bottom ButtonGrad gradient so our FH2 BUTTON_BAR_SCENE help bar draws cleanly over it.
void prepare_inline_button_bar(SceneScreen& sc, int button_bar) {
  if (button_bar < 0) return;
  const SceneDraw& sd = sc.scene();
  sc.show(button_bar, 1.0f);
  sc.hide(child(sd, button_bar, "Buttons"));
}

// Draws FH2's real retail controller button glyphs + crisp Anthem help labels along the bottom edge.
void draw_fh2_help_bar(ui::List& out_ui, float fw, float fh,
                       std::initializer_list<std::pair<const char*, const char*>> prompts) {
  const float s = fh / 720.0f;
  const SceneFrame f = hud_frame(HudAnchor::kBottomLeft, fw, fh, s);
  const float cy = 668.0f;
  const float r = 11.0f;
  float x = 76.0f;

  ui::TextStyle st{};
  st.font = ui::Font::kE;
  st.size = 13.5f * s;
  st.color = ui::rgba(246, 248, 252, 248);

  for (const auto& [btn, label] : prompts) {
    if (!label || !label[0]) continue;
    const float hw = ui4::button_glyph_half_width(btn, r);
    const float gcx = x + hw;
    const float lbl_x = gcx + hw + 8.0f;
    const float tw_px = ui::List::measure(label, st);
    const float tw_c = tw_px / std::max(0.1f, s);

    // Subtle dark pill behind glyph + label for readability over bright daylight pavement.
    out_ui.rect(f.x(x - 6.0f), f.y(cy - 14.0f), f.x(lbl_x + tw_c + 12.0f), f.y(cy + 14.0f),
                ui::rgba(10, 14, 22, 165), 4.0f * s);
    ui4::button_glyph(out_ui, f.x(gcx), f.y(cy), r * s, btn);
    out_ui.text(f.x(lbl_x), f.y(cy - 6.5f), label, st);
    x = lbl_x + tw_c + 24.0f;
  }
}

// --- 947_HUD GAUGE_ANALOG (FH2 Anthem) ------------------------------------

constexpr float kFh2DialZero = 2.34f;
constexpr float kFh2BandInner = 59.0f;
constexpr float kFh2BandOuter = 84.0f;
constexpr int kFh2BandSteps = 8;
constexpr uint32_t kFh2Orange = ui::rgba(255, 138, 0, 255);
constexpr uint32_t kFh2RedZone = ui::rgba(255, 42, 42, 255);
constexpr uint32_t kFh2GearYellow = ui::rgba(255, 206, 20, 255);
constexpr uint32_t kFh2GearInk = ui::rgba(22, 22, 26, 255);
constexpr uint32_t kFh2LeadingZero = ui::rgba(215, 215, 220, 82);
constexpr uint32_t kFh2White = ui::rgba(255, 255, 255, 255);

float fh2_dial_angle(double v_krpm, const DialScale& ds) {
  const double t = std::clamp(v_krpm / double(ds.top), 0.0, 1.0);
  return kFh2DialZero - 2.0f * kFh2DialZero * float(t);
}

void fh2_place_slots(SceneScreen& sc, int group, const std::vector<float>& angles) {
  const SceneDraw& sd = sc.scene();
  const std::vector<int> slots = sd.children_of(group);
  for (size_t i = 0; i < slots.size(); ++i) {
    const int rot = child(sd, slots[i], "rotation");
    if (i >= angles.size() || rot < 0) {
      sc.hide(slots[i]);
      continue;
    }
    sc.at(rot).turn = angles[i] - sd.angle(rot);
  }
}

bool draw_fh2_gauge_analog(ui::List& l, const Fh2RetailHudInput& in, const SceneFrame& f) {
  SceneScreen sc(kHudScene);
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  const int gauge = sc.node("GAUGE_ANALOG");
  const int rpm_root = child(sd, gauge, "RPM_ANALOG");
  const int elements = child(sd, rpm_root, "Elements");
  if (gauge < 0 || elements < 0) return false;

  const DialScale ds = dial_scale(in.redline_rpm);
  const int marks = ds.top / ds.step;
  const int numerals = ds.last / ds.step;

  std::vector<float> large, mid, small;
  for (int i = 0; i <= marks; ++i) large.push_back(fh2_dial_angle(i * ds.step, ds));
  for (int i = 0; i < marks; ++i) {
    mid.push_back(fh2_dial_angle((i + 0.5) * ds.step, ds));
    small.push_back(fh2_dial_angle((i + 0.25) * ds.step, ds));
    small.push_back(fh2_dial_angle((i + 0.75) * ds.step, ds));
  }
  fh2_place_slots(sc, child(sd, elements, "Large_Hatches"), large);
  fh2_place_slots(sc, child(sd, elements, "Mid_Hatches"), mid);
  fh2_place_slots(sc, child(sd, elements, "Small_Hatches"), small);

  const int numbers = child(sd, elements, "Numbers");
  const std::vector<int> num_slots = sd.children_of(numbers);
  for (size_t i = 0; i < num_slots.size(); ++i) {
    const int rot = child(sd, num_slots[i], "rotation");
    const int txt = child(sd, rot, "Text");
    if (int(i) > numerals || rot < 0 || txt < 0) {
      sc.hide(num_slots[i]);
      continue;
    }
    const float turn = large[i] - sd.angle(rot);
    sc.at(rot).turn = turn;
    sc.text(txt, std::to_string(int(i) * ds.step));
    sc.at(txt).extra_angle = -(sd.angle(txt) + turn);
  }

  // CRITICAL FH2 FIX: Hide ALL THREE unclipped half-ring sprites under _P_Tach_Needle
  // (rotation, rotation2, Redline) plus any legacy RPM_and_MPH/Redline so nothing overhangs
  // below the dial! We render exact clipped arcs in MainBackRing's radius below.
  const int needle = child(sd, elements, "_P_Tach_Needle");
  if (needle >= 0) {
    sc.hide(child(sd, needle, "rotation"));
    sc.hide(child(sd, needle, "rotation2"));
    sc.hide(child(sd, needle, "Redline"));
    sc.at(needle).turn = fh2_dial_angle(in.rpm / 1000.0, ds);
    if (const int bar = child_path(sd, needle, "Group/Rectangle"); bar >= 0) {
      sc.at(bar).dy = -14.0f;
    }
    const int swooshes = child_path(sd, needle, "Group/Swooshes");
    const float rate = float(std::clamp(in.rpm_rate / 6000.0, -1.0, 1.0));
    if (const int up = child_path(sd, swooshes, "Up/Uptrail"); up >= 0) {
      sc.at(up).alpha = std::max(0.0f, rate);
      sc.at(up).dx = 18.0f;
      sc.at(up).dy = 1.0f;
    }
    if (const int dn = child_path(sd, swooshes, "Down/DownTrail"); dn >= 0) {
      sc.at(dn).alpha = std::max(0.0f, -rate);
      sc.at(dn).dx = -18.0f;
      sc.at(dn).dy = 1.0f;
    }
  }
  if (const int rpm_mph = child(sd, elements, "RPM_and_MPH"); rpm_mph >= 0) {
    sc.hide(child(sd, rpm_mph, "Redline"));
  }

  // Speed: 3 digits, dimmed leading zeros.
  const double shown = in.metric_units ? std::fabs(in.speed_kmh) : std::fabs(in.speed_kmh) * 0.62137119;
  const int v = std::min(999, int(std::lround(shown)));
  char digits[8];
  std::snprintf(digits, sizeof(digits), "%03d", v);
  const int lead = (v >= 100) ? 0 : (v >= 10) ? 1 : 2;
  const int speedo = child_path(sd, child(sd, gauge, "Speedo"), "Group");
  for (int i = 0; i < 3; ++i) {
    const int d = child(sd, speedo, "digit" + std::to_string(i));
    sc.text(d, std::string(1, digits[i]));
    if (d >= 0 && i < lead) sc.at(d).tint = kFh2LeadingZero;
  }
  sc.text(child(sd, gauge, "TEXT_SPEED_UNIT_ANALOG"), in.metric_units ? "KM/H" : "MPH");

  // Gear indicator: FH2 uses real pre-rendered yellow gear sprites
  // (HUD/DIALS/HUD_DIAL_DIGITAL_GEAR_1..8/N/R) inside GAUGE_ANALOG, so bind the live gear
  // sprite directly and keep legacy TEXT_GEAR_ANALOG hidden to prevent double gear badges!
  const int gear = child(sd, gauge, "TEXT_GEAR_ANALOG");
  sc.hide(gear);
  const int clamped_gear = std::clamp(in.gear, -1, 8);
  const std::string gear_str =
      (clamped_gear < 0) ? "R" : (clamped_gear == 0) ? "N" : std::to_string(clamped_gear);
  const std::string gear_tex = "HUD/DIALS/HUD_DIAL_DIGITAL_GEAR_" + gear_str;
  bool bound_gear_sprite = false;
  std::function<void(int)> bind_gear_sprites = [&](int n) {
    const std::string tk = lower_ascii(sd.texture_key_of(n));
    if (tk.find("hud_dial_digital_gear_") != std::string::npos) {
      sc.show(n, 1.0f);
      sc.at(n).texture = gear_tex;
      bound_gear_sprite = true;
    }
    for (int c : sd.children_of(n)) bind_gear_sprites(c);
  };
  bind_gear_sprites(gauge);
  if (!bound_gear_sprite && gear >= 0) {
    sc.show(gear, 1.0f);
    sc.text(gear, gear_str);
    sc.at(gear).tint = kFh2White;
  }

  // FH2 ASSIST_ICONS: hide all inactive assist sprites & glows cleanly so only active assists light up.
  const int assists = child(sd, gauge, "ASSIST_ICONS");
  auto bind_assist = [&](std::string_view name, std::string_view off_name, bool enabled, bool active) {
    const int a = child(sd, assists, name);
    if (a < 0) return;
    if (!enabled) {
      sc.hide(a);
      return;
    }
    sc.show(a, 1.0f);
    sc.hide(child(sd, a, off_name));
    sc.hide(child(sd, a, "Rectangle_OFF"));
    if (const int on = child(sd, a, "Rectangle_ON"); on >= 0) {
      sc.show(on, active ? 1.0f : 0.35f);
      sc.at(on).tint = active ? kFh2White : ui::rgba(136, 142, 152, 255);
    }
    if (const int glow = child(sd, a, "Glow"); glow >= 0) {
      if (active) sc.show(glow, 0.85f);
      else sc.hide(glow);
    }
  };
  bind_assist("HUD_ABS", "ABSOff", in.abs_enabled, in.abs_active);
  bind_assist("HUD_TCS", "TCS_OFF", in.tcs_enabled, in.tcs_active);
  bind_assist("HUD_STM", "Rectangle_OFF", in.stm_enabled, in.stm_active);
  sc.hide(child(sd, assists, "HUD_SHIFT_LIGHT"));
  sc.hide(child(sd, gauge, "FUEL_ANALOG"));

  // Pass 1: base rings, speedo, real gear sprite, assists (hide hatches/numbers/needle so arcs draw underneath them).
  const std::vector<int> over = {child(sd, elements, "Large_Hatches"), child(sd, elements, "Mid_Hatches"),
                                 child(sd, elements, "Small_Hatches"), numbers, needle};
  for (int n : over) {
    if (n >= 0) sc.at(n).visible = false;
  }
  const int drawn = sc.draw(l, f, gauge);

  // Clean clipped arcs inside MainBackRing's radius [59..84 px]:
  // 1) Live FH2 orange/white RPM sweep from 0 to current RPM (clamped to [-kFh2DialZero, +kFh2DialZero])
  // 2) Crisp redline zone from redline_rpm to max scale.
  const auto hub = sd.at(rpm_root);
  const float hx = f.x(hub[0]);
  const float hy = f.y(hub[1]);
  const float a_start = -kFh2DialZero;
  const float a_rpm = -fh2_dial_angle(in.rpm / 1000.0, ds);
  const float a_red0 = -fh2_dial_angle(in.redline_rpm / 1000.0, ds);
  const float a_end = kFh2DialZero;

  const float fill_end = std::clamp(a_rpm, a_start, a_end);
  if (fill_end > a_start + 0.02f) {
    for (int i = 0; i < kFh2BandSteps; ++i) {
      const float k = float(i) / float(kFh2BandSteps - 1);
      const float r = kFh2BandInner + (kFh2BandOuter - kFh2BandInner) * (float(i) + 0.5f) / float(kFh2BandSteps);
      const float a = 0.14f + 0.44f * k;
      l.arc(hx, hy, r * f.s, ((kFh2BandOuter - kFh2BandInner) / float(kFh2BandSteps)) * f.s + 0.5f, a_start, fill_end,
            ui::fade(kFh2Orange, a), true);
    }
    l.arc(hx, hy, (kFh2BandOuter + 1.25f) * f.s, 2.5f * f.s, a_start, fill_end, ui::fade(kFh2White, 0.92f), true);
  }
  if (a_end > a_red0 + 0.02f) {
    for (int i = 0; i < kFh2BandSteps; ++i) {
      const float k = float(i) / float(kFh2BandSteps - 1);
      const float r = kFh2BandInner + (kFh2BandOuter - kFh2BandInner) * (float(i) + 0.5f) / float(kFh2BandSteps);
      const float a = 0.28f + 0.56f * k;
      l.arc(hx, hy, r * f.s, ((kFh2BandOuter - kFh2BandInner) / float(kFh2BandSteps)) * f.s + 0.5f, a_red0, a_end,
            ui::fade(kFh2RedZone, a), true);
    }
    l.arc(hx, hy, (kFh2BandOuter + 1.25f) * f.s, 2.5f * f.s, a_red0, a_end, ui::fade(kFh2RedZone, 0.98f), true);
  }

  // Pass 2: hatches, numerals, and needle on top of the arcs.
  for (int n : over) {
    if (n < 0) continue;
    sc.at(n).visible.reset();
    sc.draw(l, f, n);
  }
  return drawn > 0;
}

// --- 947_HUD Race Blocks (EndConditionBlock, PlaceBlock, HUDTimes, PositionIndicators) ---

bool draw_fh2_race_blocks(ui::List& l, const Fh2RetailHudInput& in, float fw, float fh, float sc_val) {
  SceneScreen sc(kHudScene);
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  sc.bindings().fit_text = false;

  const SceneFrame tl = hud_frame(HudAnchor::kTopLeft, fw, fh, sc_val);
  const SceneFrame tr = hud_frame(HudAnchor::kTopRight, fw, fh, sc_val);

  // 1. EndConditionBlock (top-left): fix horizontal stacker spacing so "LAPS 1/3" never overlaps!
  if (const int ec = sc.node("EndConditionBlock"); ec >= 0) {
    sc.show(ec, 1.0f);
    const int units = child(sd, ec, "TEXT_ENDCON_UNITS");
    const int cur = child(sd, ec, "TEXT_ENDCON_CURRENT");
    const int slash = child(sd, ec, "TEXT_ENDCON_SLASH");
    const int fin = child(sd, ec, "TEXT_ENDCON_FINAL");
    if (in.circuit) {
      const std::string u_str = "LAPS";
      const std::string c_str = std::to_string(std::clamp(in.lap, 1, std::max(1, in.total_laps)));
      const std::string s_str = "/";
      const std::string f_str = std::to_string(std::max(1, in.total_laps));
      sc.text(units, u_str);
      sc.text(cur, c_str);
      sc.text(slash, s_str);
      sc.text(fin, f_str);
      if (units >= 0 && cur >= 0 && slash >= 0 && fin >= 0) {
        const float ux = sd.at(units)[0];
        const float uw = sd.measure(units, u_str);
        const float cw = sd.measure(cur, c_str);
        const float sw = sd.measure(slash, s_str);
        const float fw_txt = sd.measure(fin, f_str);
        // Remember cur/slash/fin are right-aligned (al=2), units is left-aligned (al=0).
        const float cur_right = ux + uw + 14.0f + cw;
        const float slash_right = cur_right + 4.0f + sw;
        const float fin_right = slash_right + 4.0f + fw_txt;
        sc.at(cur).dx = cur_right - sd.at(cur)[0];
        sc.at(slash).dx = slash_right - sd.at(slash)[0];
        sc.at(fin).dx = fin_right - sd.at(fin)[0];
      }
    } else {
      const std::string pct = std::to_string(int(std::lround(std::clamp(in.progress_01, 0.0, 1.0) * 100.0))) + "%";
      const std::string lbl = "PROGRESS";
      sc.text(units, pct);
      sc.text(cur, lbl);
      sc.hide(slash);
      sc.hide(fin);
      if (units >= 0 && cur >= 0) {
        const float ux = sd.at(units)[0];
        const float uw = sd.measure(units, pct);
        const float lw = sd.measure(cur, lbl);
        sc.at(cur).dx = (ux + uw + 14.0f + lw) - sd.at(cur)[0];
      }
    }
    sc.draw(l, tl, ec);
  }

  // 2. HUDTimes (top-left under EndConditionBlock): RACE / LAP / LAST / BEST on real PILLCURVEDCORNER01.
  if (const int lines = child_path(sd, sc.node("HUDTimes"), "HUDTimes"); lines >= 0) {
    struct Row {
      std::string title;
      std::string value;
    };
    std::vector<Row> rows;
    rows.push_back({"RACE", hud_clock(in.race_clock_s)});
    if (in.circuit) {
      rows.push_back({"LAP", hud_clock(in.current_lap_s)});
      if (in.last_lap_s > 0.01) rows.push_back({"LAST", hud_clock(in.last_lap_s)});
      if (in.best_lap_s > 0.01) rows.push_back({"BEST", hud_clock(in.best_lap_s)});
    }
    for (int i = 0; i < 5; ++i) {
      const std::string n = std::to_string(i + 1);
      const int line = child(sd, lines, "LINE" + n);
      if (line < 0) continue;
      if (i >= int(rows.size())) {
        sc.hide(line);
        continue;
      }
      sc.show(line, 1.0f);
      const int title = child(sd, line, "TEXT_TITLE_" + n);
      const int vg = child(sd, line, "value");
      const int val = child(sd, vg, "TEXT_VALUE_" + n);
      sc.show(title, 1.0f);
      sc.show(vg, 1.0f);
      sc.show(val, 1.0f);
      sc.text(title, rows[size_t(i)].title);
      sc.text(val, rows[size_t(i)].value);
      for (int c : sd.children_of(vg)) {
        if (c != val) sc.hide(c);
      }
      if (const int bar = child(sd, line, "Bar"); bar >= 0) {
        sc.show(bar, 0.55f);
        sc.at(bar).tint = ui::rgba(14, 18, 26, 255);
        sc.at(bar).visible_width = 172.0f;
      }
    }
    sc.draw(l, tl, lines);
  }

  // 3. PlaceBlock (top-right): authored at a=0 in FH2, so show explicitly with clean POS 2/8 spacing!
  if (const int pb = sc.node("PlaceBlock"); pb >= 0) {
    sc.show(pb, 1.0f);
    const int lbl = child(sd, pb, "TEXT_PLACE_LABEL");
    const int pos = child(sd, pb, "TEXT_PLACE");
    const int slash = child(sd, pb, "TEXT_PLACE_SLASH");
    const int maxn = child(sd, pb, "TEXT_PLACE_MAX");
    const std::string p_str = std::to_string(std::max(1, in.place));
    const std::string m_str = std::to_string(std::max(1, in.total_cars));
    sc.show(lbl, 1.0f);
    sc.show(pos, 1.0f);
    sc.show(slash, 1.0f);
    sc.show(maxn, 1.0f);
    sc.text(lbl, "POS");
    sc.text(pos, p_str);
    sc.text(slash, "/");
    sc.text(maxn, m_str);
    if (lbl >= 0 && pos >= 0) {
      const float pw = sd.measure(pos, p_str);
      // TEXT_PLACE is right-aligned at x=1159; put right-aligned TEXT_PLACE_LABEL 10px left of it.
      const float target_lbl_right = sd.at(pos)[0] - pw - 10.0f;
      sc.at(lbl).dx = target_lbl_right - sd.at(lbl)[0];
    }
    sc.draw(l, tr, pb);
  }

  // 4. PositionIndicators (top-right live 4-driver standings ribbon below PlaceBlock).
  if (!in.standings.empty()) {
    const int pi_root = sc.node("PositionIndicators");
    const int bars = child(sd, pi_root, "LeaderboardBars");
    if (pi_root >= 0 && bars >= 0) {
      sc.show(pi_root, 1.0f);
      // Push standings slightly below PlaceBlock so they sit cleanly underneath "POS 2/8".
      sc.at(pi_root).dy = 22.0f;
      const std::vector<int> slots = sd.children_of(bars);
      std::vector<size_t> pick;
      const size_t n = in.standings.size();
      size_t me = 0;
      for (size_t i = 0; i < n; ++i) {
        if (in.standings[i].player) me = i;
      }
      if (n <= 4 || me < 3) {
        for (size_t i = 0; i < std::min<size_t>(n, 4); ++i) pick.push_back(i);
      } else {
        const size_t last = std::min(n - 1, me + 1);
        pick = {0, last - 2, last - 1, last};
      }

      for (size_t k = 0; k < slots.size(); ++k) {
        if (k >= pick.size()) {
          sc.hide(slots[k]);
          continue;
        }
        sc.show(slots[k], 1.0f);
        sc.hide(child(sd, slots[k], "M_LOB_Mic"));
        sc.hide(child(sd, slots[k], "HUDPositionTime"));
        const RaceHudRow& row = in.standings[pick[k]];
        const int bar_grp = child_path(sd, slots[k], "HUDPositionBar/Bar");
        sc.show(bar_grp, 1.0f);
        sc.hide(child(sd, bar_grp, "icon"));
        std::string gname = row.name;
        if (gname.size() > 16) gname = gname.substr(0, 15) + ".";
        sc.text(child(sd, bar_grp, "TEXT_GAMERTAG"), gname);
        sc.text(child(sd, bar_grp, "TEXT_POSITION"), std::to_string(row.place));
        if (const int bg1 = child_path(sd, bar_grp, "Bar/Bar"); bg1 >= 0) {
          sc.show(bg1, row.player ? 0.90f : 0.62f);
          sc.at(bg1).tint = row.player ? ui::rgba(244, 132, 16, 255) : ui::rgba(14, 18, 26, 255);
          sc.at(bg1).visible_width = 216.0f;
          sc.at(bg1).dx = (1204.0f - 216.0f) - sd.rect(bg1)[0];
        }
        if (const int bg2 = child_path(sd, bar_grp, "Bar/Bar2"); bg2 >= 0) {
          sc.show(bg2, row.player ? 0.95f : 0.45f);
          sc.at(bg2).tint = row.player ? ui::rgba(255, 164, 32, 255) : ui::rgba(255, 255, 255, 255);
        }
      }
      sc.draw(l, tr, pi_root);
    }
  }
  return true;
}

// --- 947_HUD DrivingSkill (FH2 Anthem Top-Center Skill Chain) -------------

void draw_fh2_skill_chain(ui::List& l, const Fh2RetailHudInput& in, float fw, float fh, float sc_val) {
  if (!in.show_skill_chain || in.skill_points <= 0) return;
  SceneScreen sc(kHudScene);
  if (!sc.ok()) return;
  const SceneDraw& sd = sc.scene();
  const int root = sc.node("DrivingSkill");
  if (root < 0) return;
  const SceneFrame top = hud_frame(HudAnchor::kTop, fw, fh, sc_val);
  sc.bindings().fit_text = false;
  sc.show(root, 1.0f);

  const int comp = child(sd, root, "CompleteComponent");
  const int sg = child(sd, comp, "ScoreGroup");
  const int sg_anim = child(sd, sg, "anim_helper");
  if (sg_anim >= 0) {
    sc.show(sg_anim, 1.0f);
    const int tot = child_path(sd, sg_anim, "Total/anim_helper");
    sc.show(tot, 1.0f);
    const int t_tot = child(sd, tot, "TEXT_TOTAL");
    const std::string pts_str = format_credits(in.skill_points);
    sc.show(t_tot, 1.0f);
    sc.text(t_tot, pts_str);
    sc.at(t_tot).tint = ui::rgba(255, 212, 36, 255);

    const int mult = child_path(sd, sg_anim, "Multiplier/anim_helper");
    sc.show(mult, 1.0f);
    sc.hide(child_path(sd, sg_anim, "Multiplier/Flash"));
    sc.hide(child_path(sd, sg_anim, "Total/Flash"));
    const int tx = child(sd, mult, "TEXT_X");
    const int tm = child_path(sd, mult, "anim_helper/TEXT_MULTIPLIER");
    char mbuf[16];
    std::snprintf(mbuf, sizeof(mbuf), "%.1f", std::max(1.0f, in.skill_mult));
    sc.show(tx, 1.0f);
    sc.text(tx, "x");
    sc.show(tm, 1.0f);
    sc.text(tm, mbuf);
    if (const int bg = child(sd, mult, "Skill_Mutliply_BG"); bg >= 0) {
      sc.show(bg, 0.72f);
    }
    if (t_tot >= 0 && tx >= 0) {
      const float pw = sd.measure(t_tot, pts_str);
      sc.at(t_tot).dx = (sd.at(tx)[0] - 18.0f - pw) - sd.at(t_tot)[0];
    }
  }

  const int sk1 = child_path(sd, comp, "SkillGroup/Skill1");
  const int sk2 = child_path(sd, comp, "SkillGroup/Skill2");
  sc.hide(sk2);
  if (sk1 >= 0) {
    sc.hide(child(sd, sk1, "Flash"));
    const int a1 = child(sd, sk1, "anim_helper");
    sc.show(a1, 1.0f);
    const int sk = child(sd, a1, "Skill");
    sc.show(sk, 1.0f);
    sc.hide(child(sd, sk, "ComboIcon"));
    const std::string lbl = in.skill_label.empty() ? "DRIFT" : upper_ascii(in.skill_label);
    sc.text(child(sd, sk, "TEXT_POP_SKILLNAME"), lbl);
    sc.text(child(sd, sk, "SkillValue"), "");
    if (const int bg = child(sd, sk, "Skill_Combo_BG"); bg >= 0) {
      sc.show(bg, 0.65f);
      sc.at(bg).visible_width = 210.0f;
      sc.at(bg).dx = (640.0f - 105.0f) - sd.rect(bg)[0];
    }
  }
  sc.draw(l, top, root);
}

// --- 947_HUD CombinedNotification (Transient Speed Trap / Board / Radio Toast) ---

void draw_fh2_notification(ui::List& l, const Fh2RetailHudInput& in, float fw, float fh, float sc_val) {
  std::string title, detail;
  bool is_barn = false, is_board = false, is_speed = false;
  if (in.show_speed_trap) {
    is_speed = true;
    char spd[64];
    const double val = in.metric_units ? in.speed_trap_kmh : (in.speed_trap_kmh * 0.62137119);
    std::snprintf(spd, sizeof(spd), "%.1f %s%s", val, in.metric_units ? "KM/H" : "MPH",
                  in.speed_trap_pb ? "  NEW PB!" : "");
    title = in.speed_trap_name.empty() ? "SPEED TRAP" : upper_ascii(in.speed_trap_name);
    detail = spd;
  } else if (in.show_notification && !in.notify_title.empty()) {
    title = in.notify_title;
    detail = in.notify_detail;
    is_barn = in.notify_is_barn;
    is_board = in.notify_is_board;
  } else {
    return;
  }

  SceneScreen sc(kHudScene);
  if (!sc.ok()) return;
  const SceneDraw& sd = sc.scene();
  const int root = sc.node("CombinedNotification");
  if (root < 0) return;
  const int dt = child_path(sd, root, "State/DoubleTape");
  if (dt < 0) return;

  sc.show(root, 1.0f);
  sc.show(dt, 1.0f);
  sc.hide(child(sd, dt, "RankIcon"));
  sc.hide(child(sd, dt, "Credits"));
  sc.hide(child(sd, dt, "TEXT3"));
  if (const int icons = child(sd, dt, "Icons"); icons >= 0) {
    for (int c : sd.children_of(icons)) sc.hide(c);
    const char* pick = is_barn ? "Icon_Barnfind" : is_board ? "Icon_CrashBoard" : is_speed ? "SponsorIcon" : "MiscIcon";
    sc.show(child(sd, icons, pick), 1.0f);
  }
  sc.show(child(sd, dt, "TEXT2"), 1.0f);
  sc.text(child(sd, dt, "TEXT2"), title);
  sc.show(child(sd, dt, "TEXT1"), 1.0f);
  sc.text(child(sd, dt, "TEXT1"), detail);
  if (const int bg = child(sd, dt, "Speed_cam_bg"); bg >= 0) {
    sc.show(bg, 0.85f);
    sc.at(bg).visible_width = 410.0f;
  }
  sc.draw(l, hud_frame(HudAnchor::kBottom, fw, fh, sc_val), root);
}

// --- Clean Retail FH2 Bottom-Left Circular Radar Minimap (ZERO Dev Box Header!) ---

void draw_fh2_retail_minimap(ui::List& l, const Fh2RetailHudInput& in, float fw, float fh, float sc_val) {
  if (!in.minimap_line || in.minimap_line->lap_length_m() <= 10.0) return;
  const float rad = 74.0f * sc_val;
  const float cx = 42.0f * sc_val + rad;
  const float cy = fh - 34.0f * sc_val - rad;

  // Soft dark translucent circular radar disc + thin crisp white rim (matches FH2 360 radar).
  auto fill_disc = [&](float x, float y, float r, uint32_t col) {
    l.rect(x - r, y - r, x + r, y + r, col, r);
  };
  auto stroke_ring = [&](float x, float y, float r, float t, uint32_t col) {
    l.frame(x - r, y - r, x + r, y + r, col, t, r);
  };
  fill_disc(cx, cy, rad + 2.0f * sc_val, ui::rgba(8, 12, 18, 150));
  stroke_ring(cx, cy, rad + 1.0f * sc_val, 2.0f * sc_val, ui::rgba(255, 255, 255, 195));
  stroke_ring(cx, cy, rad - 1.5f * sc_val, 1.0f * sc_val, ui::rgba(20, 26, 36, 160));

  // Map local world around player (heading-up or north-up clamped inside disc radius).
  const double range_m = 210.0;
  const float scale_px = (rad - 10.0f * sc_val) / float(range_m);
  const double px = in.player_x;
  const double pz = in.player_z;
  const double cos_h = std::cos(-in.player_heading_rad);
  const double sin_h = std::sin(-in.player_heading_rad);

  auto project = [&](double wx, double wz, float& sx, float& sy) -> bool {
    const double dx = wx - px;
    const double dz = wz - pz;
    // Heading-up rotation: forward points UP on the radar.
    const double rx = dx * cos_h - dz * sin_h;
    const double rz = dx * sin_h + dz * cos_h;
    sx = cx + float(rx) * scale_px;
    sy = cy - float(rz) * scale_px;
    const float dist2 = (sx - cx) * (sx - cx) + (sy - cy) * (sy - cy);
    return dist2 <= (rad - 5.0f * sc_val) * (rad - 5.0f * sc_val);
  };

  // Draw route spline segments clipped cleanly inside the radar circle.
  const auto& raw_pts = in.minimap_line->ai_line().points;
  const size_t stride = std::max<size_t>(1u, raw_pts.size() / 220u);
  float prev_x = 0.0f, prev_y = 0.0f;
  bool prev_in = false;
  for (size_t i = 0; i < raw_pts.size(); i += stride) {
    float sx = 0.0f, sy = 0.0f;
    const bool inside = project(double(raw_pts[i].x), double(raw_pts[i].z), sx, sy);
    if (i > 0 && inside && prev_in) {
      l.line(prev_x, prev_y, sx, sy, 4.4f * sc_val, ui::rgba(22, 28, 38, 220));
      l.line(prev_x, prev_y, sx, sy, 2.6f * sc_val,
             in.in_race ? ui::rgba(74, 212, 255, 235) : ui::rgba(218, 224, 234, 210));
    }
    prev_x = sx;
    prev_y = sy;
    prev_in = inside;
  }

  // Rival car dots inside radar.
  for (const auto& car : in.minimap_cars) {
    if (car.is_player) continue;
    float sx = 0.0f, sy = 0.0f;
    if (project(car.x, car.z, sx, sy)) {
      fill_disc(sx, sy, 4.2f * sc_val, ui::rgba(10, 12, 16, 220));
      fill_disc(sx, sy, 3.0f * sc_val, car.color ? car.color : ui::rgba(255, 255, 255, 240));
    }
  }

  // Player directional chevron at radar center (pointing UP).
  const float a = 7.5f * sc_val;
  l.line(cx, cy - a, cx - a * 0.72f, cy + a * 0.75f, 2.6f * sc_val, ui::rgba(255, 162, 20, 255));
  l.line(cx, cy - a, cx + a * 0.72f, cy + a * 0.75f, 2.6f * sc_val, ui::rgba(255, 162, 20, 255));
  fill_disc(cx, cy, 3.2f * sc_val, ui::rgba(255, 224, 80, 255));
}

// --- Retail FH2 Overlay & Menu Scenes -------------------------------------

bool draw_fh2_title_scene(const Fh2RetailMenuContext& ctx, float fw, float fh, ui::List& out_ui) {
  const SceneFrame f = SceneScreen::frame(fw, fh);
  // Subtle cinematic top/bottom edge vignette so the live Mediterranean backdrop shines through.
  out_ui.fullscreen_band(0.0f, 0.0f, fw, 140.0f * f.s, ui::rgba(8, 12, 20, 145), ui::rgba(8, 12, 20, 0));
  out_ui.fullscreen_band(0.0f, fh - 160.0f * f.s, fw, fh, ui::rgba(8, 12, 20, 0), ui::rgba(8, 12, 20, 210));

  // Real retail E3_StartScreen with authentic FORZA HORIZON 2 logo (E3/E3LargeLogo) in upper sky
  // and real TitleTape2 ("PRESS START" on CRISPTAPE01 + SMUDGETAPE01) cleanly below the car!
  SceneScreen sc("E3_StartScreen");
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  sc.hide(sc.node("TitleTape"));

  if (const int e3logo = sc.node("Logo"); e3logo >= 0) {
    sc.show(e3logo, 1.0f);
    sc.at(e3logo).texture = "E3/E3LARGELOGO";
    sc.at(e3logo).scale = 1.18f;
    sc.at(e3logo).dx = 640.0f - sd.at(e3logo)[0];
    sc.at(e3logo).dy = 175.0f - sd.at(e3logo)[1];
  }
  if (const int tape2 = sc.node("TitleTape2"); tape2 >= 0) {
    const float pulse = 0.78f + 0.22f * float(0.5 + 0.5 * std::sin(ctx.anim_time * 3.0));
    show_subtree_raised(sc, tape2, pulse);
    sc.at(tape2).dx = 640.0f - sd.at(tape2)[0];
    sc.at(tape2).dy = 642.0f - sd.at(tape2)[1];
    const int tt = child_path(sd, tape2, "Group/TitleTapeText");
    const std::string prompt = loc_or(ctx.loc, "IDS_PressStart", "PRESS START");
    if (tt >= 0) {
      sc.text(tt, prompt);
      sc.at(tt).tint = ui::rgba(255, 255, 255, 255);
      const float tw = sd.measure(tt, prompt);
      sc.at(tt).dx = (sd.at(tape2)[0] - 0.5f * tw) - sd.at(tt)[0];
    }
    if (const int ct = child_path(sd, tape2, "Group/Crisp_Tape"); ct >= 0) {
      sc.at(ct).tint = ui::rgba(246, 134, 18, 255);
      sc.at(ct).visible_width = 340.0f;
      sc.at(ct).dx = (sd.at(tape2)[0] - 170.0f) - sd.rect(ct)[0];
    }
    if (const int st = child_path(sd, tape2, "Group/Smudge_Tape"); st >= 0) {
      sc.at(st).tint = ui::rgba(14, 18, 26, 215);
    }
  }
  return sc.draw(out_ui, f) > 0;
}

bool draw_fh2_loading_scene(const Fh2RetailMenuContext& ctx, float fw, float fh, ui::List& out_ui) {
  SceneScreen sc("2_C_INI_LOADING");
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  const SceneFrame f = SceneScreen::frame(fw, fh);
  sc.bindings().fit_text = false;

  // Bind real retail 1280x720 Southern Europe photograph from Horizon.zip onto BG!
  const int bg = sc.node("BG");
  if (bg >= 0) {
    sc.show(bg, 1.0f);
    sc.at(bg).texture = "LOADING/BGLOADINGIMAGES/IMAGE1";
  }
  sc.hide(sc.node("Fade"));
  sc.hide(sc.node("TipImage"));

  // Top-left loading destination & tip title/body from LoadingDefs.xml (localized).
  const int layout = sc.node("TipLayout");
  if (layout >= 0) {
    sc.show(layout, 1.0f);
    if (const int tt_grp = child(sd, layout, "Title_Text"); tt_grp >= 0) {
      sc.show(tt_grp, 1.0f);
      const int tt = child(sd, tt_grp, "TitleText");
      sc.show(tt, 1.0f);
      sc.text(tt, ctx.loading_title.empty() ? upper_ascii(ctx.hub_name) : upper_ascii(ctx.loading_title));
    }
    sc.hide(child(sd, layout, "Stat_Text"));
    if (const int body = child(sd, layout, "Body_Text"); body >= 0) {
      sc.show(body, 1.0f);
      const std::string tip =
          ctx.loading_tip.empty()
              ? "Explore Southern Europe across 6 Road Trip hubs, 150 Bonus Boards, and 10 Barn Finds."
              : ctx.loading_tip;
      const int l1_txt = child_path(sd, body, "Line_1/TipText");
      const std::string wrapped = (l1_txt >= 0) ? sc.wrap(l1_txt, tip, 760.0f) : tip;
      std::vector<std::string> lines;
      size_t p = 0;
      while (p < wrapped.size() && lines.size() < 8) {
        const size_t nl = wrapped.find('\n', p);
        lines.push_back(nl == std::string::npos ? wrapped.substr(p) : wrapped.substr(p, nl - p));
        p = (nl == std::string::npos) ? wrapped.size() : (nl + 1);
      }
      for (int i = 1; i <= 8; ++i) {
        const int ln = child(sd, body, "Line_" + std::to_string(i));
        if (ln < 0) continue;
        if (size_t(i - 1) < lines.size()) {
          sc.show(ln, 1.0f);
          const int t = child(sd, ln, "TipText");
          sc.show(t, 1.0f);
          sc.text(t, lines[size_t(i - 1)]);
        } else {
          sc.hide(ln);
        }
      }
    }
    if (const int ev = child(sd, layout, "Event_Info"); ev >= 0) {
      if (!ctx.loading_event.empty()) {
        sc.show(ev, 1.0f);
        sc.text(child(sd, ev, "Destination_Text"), upper_ascii(ctx.loading_event));
        sc.hide(child(sd, ev, "TRACK"));
        sc.hide(child(sd, ev, "EVENT"));
      } else {
        sc.hide(ev);
      }
    }
  }

  // Bottom-right spinning retail LoadSpinner + localized "LOADING" placed cleanly inside 1280x720!
  if (const int info = sc.node("Info"); info >= 0) {
    sc.show(info, 1.0f);
    const int tl = child(sd, info, "TEXT_LOADING");
    const int sp = child(sd, info, "Spinner");
    const int spin = child(sd, sp, "LoadSpinner");
    const float cur_spin_x = (spin >= 0) ? sd.at(spin)[0] : 758.0f;
    const float cur_spin_y = (spin >= 0) ? sd.at(spin)[1] : 361.0f;
    sc.at(info).dx = 1200.0f - cur_spin_x;
    sc.at(info).dy = 656.0f - cur_spin_y;
    if (tl >= 0) {
      sc.show(tl, 1.0f);
      sc.text(tl, loc_or(ctx.loc, "IDS_Loading", "LOADING"));
      sc.at(tl).dx = (cur_spin_x - 36.0f) - sd.at(tl)[0];
      sc.at(tl).dy = cur_spin_y - sd.at(tl)[1];
    }
    sc.show(sp, 1.0f);
    if (spin >= 0) {
      sc.show(spin, 1.0f);
      sc.at(spin).extra_angle = -float(ctx.anim_time * 3.8);
    }
  }

  const int drawn = sc.draw(out_ui, f);
  return drawn > 0;
}

bool draw_fh2_controls_scene(const Fh2RetailMenuContext& ctx, float fw, float fh, ui::List& out_ui) {
  SceneScreen sc("H_CONTROLLER_LOADING_SCREEN");
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  const SceneFrame f = SceneScreen::frame(fw, fh);
  sc.bindings().fit_text = false;

  // Hide steering wheel / speed wheel variants & unstyled options backer so the crisp Xbox 360 controller shows.
  sc.hide(sc.node("Group-360_WHEEL"));
  sc.hide(sc.node("Group_BRISTOL"));
  sc.hide(sc.node("OptionsBacker"));
  sc.hide(sc.node("Info"));
  sc.hide(sc.node("CONTROL_IMAGE"));
  sc.hide(sc.node("Line"));

  // Show real retail ControllerLoadingBackground + Xbox 360 Controller + Pointers + Pedals!
  sc.show(sc.node("BG"), 1.0f);
  sc.show(sc.node("Dimmer"), 0.28f);
  sc.show(sc.node("Group_CONTROL"), 1.0f);
  sc.show(sc.node("Group_PEDALS"), 1.0f);

  // Bind all real localized Xbox 360 control labels into Group_TEXT!
  if (const int gt = sc.node("Group_TEXT"); gt >= 0) {
    sc.show(gt, 1.0f);
    sc.text(child_path(sd, gt, "Group_RT/TEXT_RT"), "ACCELERATE");
    sc.text(child_path(sd, gt, "Group_LT/TEXT_LT"), "BRAKE / REVERSE");
    sc.text(child_path(sd, gt, "Group_Y/TEXT_Y"), "REWIND");
    sc.text(child_path(sd, gt, "Group_B/TEXT_B"), "E-BRAKE");
    sc.text(child_path(sd, gt, "Group_RTS/TEXT_RTS"), "LOOK AROUND");
    sc.text(child_path(sd, gt, "Group_LTS/TEXT_LTS"), "STEERING");
    sc.text(child_path(sd, gt, "Group_RB/TEXT_RB"), "CHANGE CAMERA");
    sc.hide(child(sd, gt, "Group_BACK"));
  }
  if (const int ta = sc.node("Text_Anim"); ta >= 0) {
    sc.show(ta, 1.0f);
    sc.text(child(sd, ta, "InfoText"), "PRESS B OR ESC TO RETURN");
    sc.hide(child(sd, ta, "InfoText2"));
    sc.hide(child(sd, ta, "InfoText3"));
  }

  const int drawn = sc.draw(out_ui, f);
  draw_fh2_help_bar(out_ui, fw, fh, {{"B", "BACK"}});
  return drawn > 0;
}

bool draw_fh2_pause_scene(const Fh2RetailMenuContext& ctx, float fw, float fh, ui::List& out_ui) {
  SceneScreen sc("Anth_925_PAUSE_MENU_FIRSTPASS");
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  const SceneFrame f = SceneScreen::frame(fw, fh);
  sc.bindings().fit_text = false;

  // Background dim + clean top/bottom bars.
  sc.show(sc.node("BG_Fade"), 0.55f);
  sc.hide(sc.node("Multiplayer_Timer"));
  sc.hide(sc.node("PopupTimeGroup"));
  sc.hide(sc.node("EndOfRaceCountdown"));
  sc.hide(sc.node("ScreenTitle"));

  // Real retail ANTH_TabControl_New (6 Anthem tabs: HOME / MAP / CARS / SOCIAL / PROGRESS / OPTIONS).
  static constexpr const char* kTabs[6] = {"HOME", "MAP", "CARS", "SOCIAL", "PROGRESS", "OPTIONS"};
  const int active_tab = std::clamp(ctx.pause_tab, 0, 5);
  if (const int tc = sc.node("ANTH_TabControl_New"); tc >= 0) {
    sc.show(tc, 1.0f);
    const int items = child(sd, tc, "GROUP_ITEMS");
    float cur_x = 180.0f;
    for (int i = 0; i < 6; ++i) {
      const int tab = child(sd, items, "Tab_" + std::to_string(i + 1));
      if (tab < 0) continue;
      sc.show(tab, 1.0f);
      sc.hide(child(sd, tab, "Notification"));
      const int txt = child(sd, tab, "Text_Tab");
      const int bg = child(sd, tab, "TabBg");
      const int div = child(sd, tab, "TabDivider");
      const bool sel = (i == active_tab);
      sc.text(txt, kTabs[i]);
      const float tw = (txt >= 0) ? sd.measure(txt, kTabs[i]) : 64.0f;
      const float tab_w = std::max(84.0f, tw + 34.0f);
      const float orig_bg_x0 = (bg >= 0) ? sd.rect(bg)[0] : 250.0f;
      sc.at(tab).dx = cur_x - orig_bg_x0;
      if (bg >= 0) {
        sc.at(bg).tint = sel ? ui::rgba(246, 134, 18, 255) : ui::rgba(28, 32, 42, 230);
        sc.at(bg).alpha = sel ? 0.98f : 0.85f;
        sc.at(bg).stretch_x = tab_w / 80.0f;
      }
      if (txt >= 0) {
        sc.at(txt).tint = sel ? ui::rgba(255, 255, 255, 255) : ui::rgba(210, 218, 228, 235);
      }
      if (div >= 0) sc.hide(div);
      cur_x += tab_w + 4.0f;
    }
    sc.hide(child(sd, tc, "GROUP_LB"));
    sc.hide(child(sd, tc, "Component_RB"));
  }

  // Real retail Grid_Menu_01 tiles (bind ALL 6 tiles Button_0..Button_5, hide Guides/Locked on all!).
  const int gm = child(sd, sc.node("Grid_Menu"), "Group");
  sc.hide(child(sd, gm, "Grid_Menu_02"));
  sc.hide(child(sd, gm, "Grid_Menu_03"));
  sc.hide(child(sd, gm, "Grid_Menu_04"));
  const int gm1 = child_path(sd, gm, "Grid_Menu_01/Group");
  if (gm1 >= 0) {
    struct TileSpec {
      const char* title;
      const char* desc;
      float max_title_w;
    };
    const TileSpec tiles[7] = {
        {"RESUME ROAD TRIP", ctx.hub_name.c_str(), 320.0f},
        {"WORLD MAP", "FAST TRAVEL & EVENTS", 320.0f},
        {"PERKS", "25 SKILLS", 156.0f},
        {"GARAGE", "216 CARS", 156.0f},
        {"HORIZON EVENTS", "CHAMPIONSHIPS & BUCKET LIST", 320.0f},
        {"PHOTO MODE", "FREE CAMERA", 156.0f},
        {"PROFILE", "DRIVER STATS", 156.0f},
    };
    const int sel_tile = std::clamp(ctx.pause_tile, 0, 6);
    const std::vector<int> btns = sd.children_of(gm1);
    for (size_t i = 0; i < btns.size(); ++i) {
      const int btn = btns[i];
      if (btn < 0) continue;
      sc.show(btn, 1.0f);
      // Hide all dev-guide pink squares, lock overlays, unread counters, and stacked infographic variants.
      std::function<void(int)> clean_tile_chrome = [&](int n) {
        const std::string_view nm = sd.object_name(n);
        if (nm == "Guides" || nm == "MessageCount" || nm == "JoinFriend" || nm == "Lock_USE_Small" ||
            nm.rfind("Locked_Tile", 0) == 0 || nm.rfind("Infographics_", 0) == 0) {
          sc.hide(n);
          return;
        }
        for (int c : sd.children_of(n)) clean_tile_chrome(c);
      };
      clean_tile_chrome(btn);

      const bool sel = (int(i) == sel_tile);
      if (const int hl = child(sd, btn, "Orange_HL"); hl >= 0) {
        if (sel) {
          sc.show(hl, 1.0f);
          sc.at(hl).tint = ui::rgba(255, 136, 14, 255);
          // Place highlight bar cleanly along the top edge of the tile (never through the title text!).
          sc.at(hl).dy = -40.0f;
        } else {
          sc.hide(hl);
        }
      }
      if (const int sh = child(sd, btn, "Shadow"); sh >= 0) {
        sc.show(sh, sel ? 0.90f : 0.45f);
      }
      const uint32_t card_bg = sel ? ui::rgba(255, 255, 255, 255) : ui::rgba(240, 242, 246, 236);
      const uint32_t title_ink = sel ? ui::rgba(20, 22, 28, 255) : ui::rgba(36, 40, 48, 255);
      const uint32_t desc_ink = ui::rgba(82, 88, 102, 255);
      const TileSpec& sp = tiles[std::min<size_t>(i, 6u)];

      // Bind White_BG, Button_Text, and Desc_Text wherever they live in this tile's subtree.
      std::function<void(int)> bind_tile_nodes = [&](int n) {
        const std::string_view nm = sd.object_name(n);
        if (nm == "Guides" || nm == "MessageCount" || nm == "JoinFriend" || nm == "Lock_USE_Small" ||
            nm.rfind("Locked_Tile", 0) == 0 || nm.rfind("Infographics_", 0) == 0) {
          return;
        }
        if (nm == "White_BG") {
          sc.show(n, 1.0f);
          sc.at(n).tint = card_bg;
        } else if (nm == "Button_Text") {
          sc.show(n, 1.0f);
          sc.text(n, clamp_text_width(sd, n, sp.title, sp.max_title_w));
          sc.at(n).tint = title_ink;
        } else if (nm == "Desc_Text") {
          sc.show(n, 1.0f);
          sc.text(n, clamp_text_width(sd, n, sp.desc, sp.max_title_w));
          sc.at(n).tint = desc_ink;
        }
        for (int c : sd.children_of(n)) bind_tile_nodes(c);
      };
      bind_tile_nodes(btn);
    }
  }

  // Real retail PlayerBar (top header: current car + class/PI, driver + wristband + credits).
  if (const int pb_wrap = sc.node("PlayerBar"); pb_wrap >= 0) {
    // Ensure parent Group (node 884, a=0) is visible too!
    const int p_parent = sc.scene().scene()->nodes[size_t(pb_wrap)].parent;
    if (p_parent >= 0) sc.show(p_parent, 1.0f);
    bind_anthem_player_bar(sc, pb_wrap, ctx);
  }
  prepare_inline_button_bar(sc, sc.node("ButtonBar"));

  const int drawn = sc.draw(out_ui, f);
  draw_fh2_help_bar(out_ui, fw, fh, {{"A", "SELECT"}, {"B", "RESUME"}, {"LB", "PREV TAB"}, {"RB", "NEXT TAB"}});
  return drawn > 0;
}

bool draw_fh2_map_scene(Renderer* renderer, Ui4GpuBridge& bridge, MultiGameUi4Host& ui4_host,
                        const shift::ui::UiViewModel& vm, const Fh2RetailMenuContext& ctx, float fw, float fh,
                        ui::List& out_ui) {
  (void)vm;
  const SceneFrame f = SceneScreen::frame(fw, fh);
  const float sc_val = f.s;
  bool drew_bg = false;

  // 1. Render FH2's real Southern Europe satellite map (Map/background/low-0-0.xds) full-bleed
  // with crisp interactive 6-hub pins & player chevron (no custom dark header/footer chrome!).
  out_ui.rect(0.0f, 0.0f, fw, fh, ui::rgba(14, 28, 44, 255));
  if (ctx.vfs) {
    const Ui4AtlasSlot map_slot =
        bridge.resolve_horizon_sprite(renderer, *ctx.vfs, "Map/background/low-0-0.xds", 1024u);
    if (map_slot.valid) {
      const float zoom = std::clamp(ui4_host.fh2_map_state().zoom, 1.0f, 2.6f);
      const float pan_u = std::clamp(ui4_host.fh2_map_state().pan_u, -0.35f, 0.35f);
      const float pan_v = std::clamp(ui4_host.fh2_map_state().pan_v, -0.35f, 0.35f);
      const float map_w = fw * zoom;
      const float map_h = fh * zoom;
      const float mx0 = 0.5f * (fw - map_w) - pan_u * fw;
      const float my0 = 0.5f * (fh - map_h) - pan_v * fh;
      out_ui.image(mx0, my0, mx0 + map_w, my0 + map_h, map_slot.uv, ui::rgba(255, 255, 255, 255));
      drew_bg = true;

      // Subtle top/bottom vignette so H_MAP's PlayerBar and ButtonBar pop crisply over the terrain.
      out_ui.fullscreen_band(0.0f, 0.0f, fw, 92.0f * sc_val, ui::rgba(8, 12, 20, 185), ui::rgba(8, 12, 20, 0));
      out_ui.fullscreen_band(0.0f, fh - 96.0f * sc_val, fw, fh, ui::rgba(8, 12, 20, 0), ui::rgba(8, 12, 20, 200));

      // Draw the 6 Southern Europe Road Trip hub markers at their real map UV positions.
      struct HubPin {
        const char* name;
        float u;
        float v;
      };
      // Draw the 6 Southern Europe Road Trip hub markers snapped onto their exact map cities.
      static constexpr HubPin kHubs[6] = {
          {"SISTERON", 0.145f, 0.275f},    {"SAINT-MARTIN", 0.435f, 0.235f}, {"NICE", 0.340f, 0.495f},
          {"CASTELLETTO", 0.780f, 0.685f}, {"SAN GIOVANNI", 0.560f, 0.385f}, {"MONTELLINO", 0.660f, 0.575f},
      };
      const int sel_idx = std::clamp(ui4_host.fh2_map_state().selected_hub_idx, 0, 5);
      ui::TextStyle pin_st{};
      pin_st.font = ui::Font::kE;
      pin_st.size = 11.5f * sc_val;
      pin_st.color = ui::rgba(255, 255, 255, 250);
      pin_st.align = ui::Align::kCenter;
      for (int i = 0; i < 6; ++i) {
        const float px = mx0 + kHubs[i].u * map_w;
        const float py = my0 + kHubs[i].v * map_h;
        const bool sel = (i == sel_idx);
        const float r = (sel ? 12.0f : 8.5f) * sc_val;
        const uint32_t col = sel ? ui::rgba(255, 136, 14, 255) : ui::rgba(244, 62, 98, 240);
        out_ui.rect(px - r - 2.5f * sc_val, py - r - 2.5f * sc_val, px + r + 2.5f * sc_val, py + r + 2.5f * sc_val,
                    ui::rgba(10, 14, 22, 220), r + 2.5f * sc_val);
        out_ui.rect(px - r, py - r, px + r, py + r, col, r);
        const float tw = ui::List::measure(kHubs[i].name, pin_st);
        out_ui.rect(px - 0.5f * tw - 7.0f * sc_val, py + r + 4.0f * sc_val, px + 0.5f * tw + 7.0f * sc_val,
                    py + r + 22.0f * sc_val, ui::rgba(12, 16, 24, 210), 3.0f * sc_val);
        out_ui.text(px, py + r + 7.0f * sc_val, kHubs[i].name, pin_st);
      }
    }
  }

  // 2. Composite the REAL retail H_MAP Anark UI4 scene right on top (hiding any solid full-screen
  // peach/placeholder quads inside H_MAP so the satellite map stays 100% clear!).
  SceneScreen sc("H_MAP");
  if (!sc.ok()) return drew_bg;
  const SceneDraw& sd = sc.scene();
  sc.bindings().fit_text = false;

  // Guard: hide any oversized non-ButtonGrad model quad inside H_MAP that would occlude the satellite map.
  const fh1::UiScene* raw_sc = sd.scene();
  if (raw_sc) {
    for (size_t ni = 0; ni < raw_sc->nodes.size(); ++ni) {
      const int oi = raw_sc->nodes[ni].object_index;
      if (oi < 0 || size_t(oi) >= raw_sc->objects.size()) continue;
      const auto& obj = raw_sc->objects[size_t(oi)];
      if (obj.kind != fh1::UiObjectKind::kModel) continue;
      if (obj.name == "ButtonGrad") continue;
      const auto r = sd.rect(int(ni));
      const float rw = std::fabs(r[2] - r[0]);
      const float rh = std::fabs(r[3] - r[1]);
      if (rw > 700.0f && rh > 380.0f) {
        sc.hide(int(ni));
      }
    }
  }

  if (const int ov = sc.node("MAP_OVERLAY"); ov >= 0) {
    sc.show(ov, 1.0f);
    sc.hide(child(sd, ov, "CURSOR_WINDOW"));
    if (const int cur = child(sd, ov, "CURSOR"); cur >= 0) {
      show_subtree_raised(sc, cur, 0.90f);
    }
    if (const int snap = child(sd, ov, "CURSOR_SNAP"); snap >= 0) {
      show_subtree_raised(sc, snap, 0.72f);
    }

    const std::string sel_hub = MultiGameUi4Host::fh2_map_hub_name(ui4_host.fh2_map_state().selected_hub_idx);
    if (const int cp = child(sd, ov, "CONTEXT_POPUP"); cp >= 0) {
      sc.show(cp, 1.0f);
      sc.hide(child(sd, cp, "InfoBoxClass"));
      if (const int ib = child(sd, cp, "InfoBox"); ib >= 0) {
        sc.show(ib, 1.0f);
        sc.text(child(sd, ib, "TEXT_INFO"), upper_ascii(sel_hub) + "  -  ROAD TRIP HUB");
        if (const int pill = child(sd, ib, "Pill"); pill >= 0) {
          sc.at(pill).tint = ui::rgba(14, 18, 26, 232);
          sc.at(pill).visible_width = 280.0f;
        }
      }
    }

    if (const int st = child(sd, ov, "STATISTICS"); st >= 0) {
      sc.show(st, 1.0f);
      const int grp = child(sd, st, "Group");
      sc.hide(child(sd, grp, "MapIcon"));
      sc.text(child(sd, grp, "TEXT_TITLE"), "HORIZON EUROPE");
      if (const int tbar = child(sd, grp, "MapEventTitleBar"); tbar >= 0) {
        for (int c : sd.children_of(tbar)) sc.at(c).tint = ui::rgba(246, 134, 18, 240);
      }
      struct StatRow {
        const char* name;
        std::string val;
      };
      const StatRow stats[6] = {
          {"ROAD TRIP HUBS", std::to_string(ctx.hubs_unlocked) + " / 6"},
          {"CHAMPIONSHIPS", std::to_string(ctx.championships_won) + " / 28"},
          {"BONUS BOARDS", std::to_string(ctx.boards_smashed) + " / 150"},
          {"BARN FINDS", std::to_string(ctx.barns_found) + " / 10"},
          {"SPEED TRAPS", std::to_string(ctx.speed_traps_cleared) + " / 28"},
          {"FAST TRAVEL", ctx.fast_travel_free ? "FREE" : (format_credits(ctx.fast_travel_cost_cr) + " CR")},
      };
      for (int i = 0; i < 6; ++i) {
        const int srow = child(sd, grp, "Stat" + std::to_string(i + 1));
        if (srow < 0) continue;
        sc.show(srow, 1.0f);
        sc.text(child_path(sd, srow, "NameGroup/TEXT_NAME"), stats[i].name);
        sc.text(child_path(sd, srow, "ValueGroup/TEXT_VALUE"), stats[i].val);
        if (const int bar = child(sd, srow, "MapEventBar"); bar >= 0) {
          for (int c : sd.children_of(bar)) sc.at(c).tint = ui::rgba(14, 18, 26, 224);
        }
      }
    }

    if (const int det = child(sd, ov, "DETAIL"); det >= 0) {
      for (int c : sd.children_of(det)) sc.hide(c);
    }
  }
  prepare_inline_button_bar(sc, sc.node("ButtonBar"));
  if (const int pb = sc.node("PlayerBar"); pb >= 0) bind_anthem_player_bar(sc, pb, ctx);
  sc.hide(sc.node("Tip"));

  const int drawn = sc.draw(out_ui, f);
  draw_fh2_help_bar(out_ui, fw, fh,
                    {{"A", "FAST TRAVEL"}, {"X", "SET GPS"}, {"Y", "FILTER"}, {"B", "CLOSE MAP"}});
  return drew_bg || (drawn > 0);
}

bool draw_fh2_starting_grid_scene(const Fh2RetailMenuContext& ctx, float fw, float fh, ui::List& out_ui) {
  SceneScreen sc("Anth_STARTING_GRID");
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  const SceneFrame f = SceneScreen::frame(fw, fh);
  sc.bindings().fit_text = false;

  sc.show(sc.node("BG_Fade"), 0.55f);
  sc.hide(sc.node("Timer"));

  const int rh = sc.node("RotationHelper");
  if (rh >= 0) {
    sc.show(rh, 1.0f);
    if (const int tt = child(sd, rh, "TitleTape"); tt >= 0) {
      sc.show(tt, 1.0f);
      const int g = child(sd, tt, "Group");
      sc.hide(child(sd, g, "TitleTapeText_Previous"));
      sc.text(child(sd, g, "TitleTapeText"), "STARTING GRID");
    }
    if (const int dl = child(sd, rh, "DRIVER_LIST"); dl >= 0) {
      sc.show(dl, 1.0f);
      sc.hide(child(sd, dl, "PLAYER"));
      sc.hide(child(sd, dl, "NAV_POSITION_INDICATOR"));
      if (const int hd = child(sd, dl, "Heading"); hd >= 0) {
        sc.show(hd, 1.0f);
        const int ht = child(sd, hd, "Text");
        sc.text(child(sd, ht, "TEXT_POSITION"), "POS");
        sc.text(child(sd, ht, "TEXT_PLAYER"), "DRIVER");
        sc.text(child(sd, ht, "TEXT_CAR"), "CAR");
        sc.text(child(sd, ht, "TEXT_CLASS"), "CLASS");
        if (const int hr = child(sd, hd, "Rectangle"); hr >= 0) {
          sc.at(hr).tint = ui::rgba(14, 18, 26, 232);
        }
      }
      const int grp = child(sd, dl, "Group");
      const size_t n = std::min<size_t>(8u, ctx.grid_rows.size());
      for (size_t i = 0; i < 8u; ++i) {
        const int item = child(sd, grp, "I_LIST_ITEM" + std::to_string(i + 1));
        if (item < 0) continue;
        if (i >= n) {
          sc.hide(item);
          continue;
        }
        sc.show(item, 1.0f);
        const int pill = child(sd, item, "Pill");
        sc.show(pill, 1.0f);
        const RaceHudRow& row = ctx.grid_rows[i];
        sc.text(child(sd, pill, "TEXT_POSITION"), std::to_string(row.place));
        sc.text(child(sd, pill, "TEXT_PLAYER"), row.name);
        sc.hide(child(sd, pill, "TEXT_CLUB"));
        sc.hide(child(sd, pill, "TeamColor"));
        sc.hide(child(sd, pill, "Wristband"));
        const int ci = child(sd, pill, "CarInfoGroup");
        const std::string car_s = (i < ctx.grid_cars.size()) ? ctx.grid_cars[i] : ctx.car_name;
        const std::string cls_s = (i < ctx.grid_classes.size()) ? ctx.grid_classes[i] : ctx.car_class;
        const int pi_val = (i < ctx.grid_pis.size()) ? ctx.grid_pis[i] : ctx.car_pi;
        const int car_n = child(sd, ci, "TEXT_CAR");
        sc.text(car_n, clamp_text_width(sd, car_n, car_s, 248.0f));
        if (const int csm = child(sd, ci, "CLASS_SM"); csm >= 0) {
          sc.show(csm, 1.0f);
          sc.text(child_path(sd, csm, "Group/TEXT_PI"), std::to_string(pi_val));
          if (const int badge = child_path(sd, csm, "Group/CLASS_A"); badge >= 0) {
            sc.at(badge).texture = class_sm_texture(cls_s);
          }
        }
        if (const int rect = child(sd, pill, "Rectangle"); rect >= 0) {
          sc.show(rect, row.player ? 0.92f : 0.72f);
          sc.at(rect).tint = row.player ? ui::rgba(246, 134, 18, 255) : ui::rgba(18, 22, 30, 255);
        }
      }
    }
  }
  if (const int pb = sc.node("PlayerBar"); pb >= 0) {
    const int p_parent = sc.scene().scene()->nodes[size_t(pb)].parent;
    if (p_parent >= 0) sc.show(p_parent, 1.0f);
    bind_anthem_player_bar(sc, pb, ctx);
  }
  prepare_inline_button_bar(sc, sc.node("ButtonBar"));
  const int drawn = sc.draw(out_ui, f);
  draw_fh2_help_bar(out_ui, fw, fh, {{"A", "START RACE"}, {"B", "BACK"}});
  return drawn > 0;
}

bool draw_fh2_post_race_scene(const Fh2RetailMenuContext& ctx, float fw, float fh, ui::List& out_ui) {
  SceneScreen sc("H_POST_RACE_RESULTS");
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  const SceneFrame f = SceneScreen::frame(fw, fh);
  sc.bindings().fit_text = false;

  sc.hide(sc.node("Timer"));
  const int rh = sc.node("RotationHelper");
  if (rh >= 0) {
    sc.show(rh, 1.0f);
    if (const int dl = child(sd, rh, "DRIVER_LIST"); dl >= 0) {
      sc.show(dl, 1.0f);
      sc.hide(child(sd, dl, "PLAYER"));
      sc.hide(child(sd, dl, "NAV_POSITION_INDICATOR"));
      if (const int st = child(sd, dl, "Screen_Titles"); st >= 0) {
        sc.show(st, 1.0f);
        if (const int tt = child(sd, st, "TitleTape"); tt >= 0) {
          sc.show(tt, 1.0f);
          const int g = child(sd, tt, "Group");
          sc.hide(child(sd, g, "TitleTapeText_Previous"));
          sc.text(child(sd, g, "TitleTapeText"), "RACE RESULTS");
        }
        if (const int et = child(sd, st, "EventTape"); et >= 0) {
          sc.show(et, 1.0f);
          const int g = child(sd, et, "Group");
          sc.text(child(sd, g, "Text_Event"), upper_ascii(ctx.hub_name));
          sc.text(child(sd, g, "Text_Event_Number"), std::to_string(std::max(1, ctx.post_race_place)));
          sc.text(child(sd, g, "Text_Slash"), "/");
          sc.text(child(sd, g, "Text_Event_Max_Number"),
                  std::to_string(std::max<size_t>(1u, ctx.grid_rows.size())));
        }
      }
      if (const int hd = child(sd, dl, "Heading"); hd >= 0) {
        sc.show(hd, 1.0f);
        const int ht = child(sd, hd, "Text");
        sc.text(child(sd, ht, "TEXT_POSITION"), "POS");
        sc.text(child(sd, ht, "TEXT_PLAYER"), "DRIVER");
        sc.text(child(sd, ht, "TEXT_CAR"), "CAR");
        sc.text(child(sd, ht, "TEXT_CLASS"), "CLASS");
        sc.text(child(sd, ht, "TEXT_HEADER1"), "TIME");
        sc.text(child(sd, ht, "TEXT_HEADER2"), "REWARD");
        sc.hide(child(sd, ht, "TEXT_HEADER3"));
        if (const int hr = child(sd, hd, "Rectangle"); hr >= 0) {
          sc.at(hr).tint = ui::rgba(14, 18, 26, 232);
        }
      }
      const int grp = child(sd, dl, "Group");
      const size_t n = std::min<size_t>(8u, ctx.grid_rows.size());
      for (size_t i = 0; i < 8u; ++i) {
        const std::string nm = (i == 0) ? "I_LIST_ITEM" : ("I_LIST_ITEM" + std::to_string(i + 1));
        const int item = child(sd, grp, nm);
        if (item < 0) continue;
        if (i >= n) {
          sc.hide(item);
          continue;
        }
        sc.show(item, 1.0f);
        const int pill = child(sd, item, "Pill");
        const int bar = child(sd, item, "BAR");
        sc.show(pill, 1.0f);
        sc.show(bar, 1.0f);
        sc.hide(child(sd, pill, "TEXT_CLUB"));
        sc.hide(child(sd, pill, "TeamColor"));
        sc.hide(child(sd, pill, "Online"));
        sc.hide(child(sd, pill, "Wristband_LB"));
        const RaceHudRow& row = ctx.grid_rows[i];
        sc.text(child(sd, pill, "TEXT_POSITION"), std::to_string(row.place));
        sc.text(child(sd, pill, "TEXT_PLAYER"), row.name);
        const std::string car_s = (i < ctx.grid_cars.size()) ? ctx.grid_cars[i] : ctx.car_name;
        const std::string cls_s = (i < ctx.grid_classes.size()) ? ctx.grid_classes[i] : ctx.car_class;
        const int pi_val = (i < ctx.grid_pis.size()) ? ctx.grid_pis[i] : ctx.car_pi;
        const int ci = child(sd, pill, "CarInfoGroup");
        const int car_n = child(sd, ci, "TEXT_CAR");
        sc.text(car_n, clamp_text_width(sd, car_n, car_s, 200.0f));
        if (const int csm = child(sd, ci, "CLASS_SM"); csm >= 0) {
          sc.show(csm, 1.0f);
          sc.text(child_path(sd, csm, "Group/TEXT_PI"), std::to_string(pi_val));
          if (const int badge = child_path(sd, csm, "Group/CLASS_A"); badge >= 0) {
            sc.at(badge).texture = class_sm_texture(cls_s);
          }
        }
        const double finish_s = (ctx.post_race_time_s > 1.0 ? ctx.post_race_time_s : 142.380) + double(i) * 1.425;
        sc.text(child(sd, pill, "TEXT_RESULT1"), hud_clock(finish_s));
        const int64_t cr_val = row.player ? std::max<int64_t>(12000, ctx.post_race_cr_award)
                                          : std::max<int64_t>(2500, 15000 - int64_t(i) * 1500);
        sc.text(child(sd, pill, "TEXT_RESULT2"), "+" + format_credits(cr_val) + " CR");
        sc.hide(child(sd, pill, "TEXT_RESULT3"));
        if (const int rect = child(sd, bar, "Rectangle"); rect >= 0) {
          sc.show(rect, row.player ? 0.92f : 0.74f);
          sc.at(rect).tint = row.player ? ui::rgba(246, 134, 18, 255) : ui::rgba(18, 22, 30, 255);
        }
      }
    }
  }
  prepare_inline_button_bar(sc, sc.node("ButtonBar"));
  const int drawn = sc.draw(out_ui, f);
  draw_fh2_help_bar(out_ui, fw, fh, {{"A", "CONTINUE"}, {"X", "RESTART"}});
  return drawn > 0;
}

bool draw_fh2_garage_scene(const MultiGameShell& shell, const Fh2RetailMenuContext& ctx, float fw, float fh,
                           ui::List& out_ui) {
  SceneScreen sc("Anth_Garage");
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  const SceneFrame f = SceneScreen::frame(fw, fh);
  sc.bindings().fit_text = false;

  sc.show(sc.node("BG_Fade"), 0.50f);
  sc.hide(sc.node("Multiplayer_Timer"));
  sc.hide(sc.node("PopupTimeGroup"));
  sc.hide(sc.node("EndOfRaceCountdown"));
  sc.hide(sc.node("ScreenTitle"));

  const bool is_starter = (shell.active_screen() == ShellScreen::kStarterCar);
  const bool buy_mode = shell.garage_buy_mode();
  const int gm1 = child_path(sd, sc.node("Grid_Menu"), "Group/Grid_Menu_01");
  if (gm1 >= 0) {
    if (const int tt = child_path(sd, gm1, "TitleTape/Group"); tt >= 0) {
      sc.text(child(sd, tt, "TitleTapeText_Previous"), is_starter ? "HORIZON" : "FESTIVAL");
      sc.text(child(sd, tt, "TitleTapeText"), is_starter ? "CHOOSE YOUR FIRST CAR"
                                              : buy_mode ? "AUTOSHOW"
                                                         : "MY CARS");
    }

    const int grp = child(sd, gm1, "Group");
    static constexpr const char* kIcons[5] = {"MenuIcon_Garage", "MenuIcon_Paint", "MenuIcon_ChangeCar",
                                              "MenuIcon_BarnFinds", "MenuIcon_BarnFinds"};
    const size_t total = is_starter ? shell.fh2_starter_options().size() : shell.catalog_car_count();
    const size_t cursor = is_starter ? shell.starter_cursor() : shell.garage_cursor();
    const size_t window_start = (total <= 5u) ? 0u : std::min(cursor > 2u ? cursor - 2u : 0u, total - 5u);

    // Draw the real Anth_Garage 5-card layout first, then composite live car .xds thumbnails onto each card!
    std::array<std::array<float, 4>, 5> card_thumb_rects{};
    std::array<const ShellCarEntry*, 5> card_cars{};
    for (size_t i = 0; i < 5u; ++i) {
      const int btn = child(sd, grp, "Button_" + std::to_string(i));
      if (btn < 0) continue;
      const size_t idx = window_start + i;
      if (idx >= total) {
        sc.hide(btn);
        continue;
      }
      sc.show(btn, 1.0f);
      sc.hide(child(sd, btn, "Guides"));
      sc.hide(child(sd, btn, "MessageCount"));
      const bool sel = (idx == cursor);
      if (const int hl = child(sd, btn, "Orange_HL"); hl >= 0) {
        if (sel) {
          sc.show(hl, 1.0f);
          sc.at(hl).tint = ui::rgba(255, 136, 14, 255);
        } else {
          sc.hide(hl);
        }
      }
      if (const int wb = child(sd, btn, "White_BG"); wb >= 0) {
        sc.at(wb).tint = sel ? ui::rgba(255, 255, 255, 255) : ui::rgba(238, 240, 244, 232);
      }
      const int icon_n = child(sd, btn, kIcons[i]);
      if (icon_n >= 0) {
        card_thumb_rects[i] = sd.rect(icon_n);
      }

      std::string title_s, desc_s;
      if (is_starter) {
        const auto& opt = shell.fh2_starter_options()[idx];
        title_s = opt.display_name;
        desc_s = opt.class_letter + " " + std::to_string(opt.pi) + "  -  FREE";
        if (icon_n >= 0) sc.show(icon_n, 0.90f);
      } else if (const ShellCarEntry* car = shell.catalog_car(idx)) {
        card_cars[i] = car;
        title_s = car->display_name;
        desc_s = car->class_letter + " " + std::to_string(car->current_pi) + "  -  " +
                 (car->owned ? "OWNED" : (format_credits(int64_t(car->price_cr)) + " CR"));
        if (icon_n >= 0) {
          if (car->has_thumb) sc.hide(icon_n);
          else sc.show(icon_n, 0.85f);
        }
      }
      const int bt = child(sd, btn, "Button_Text");
      const int dt = child(sd, btn, "Desc_Text");
      sc.show(bt, 1.0f);
      sc.show(dt, 1.0f);
      sc.text(bt, bt >= 0 ? sc.wrap(bt, title_s, 152.0f) : title_s);
      sc.text(dt, clamp_text_width(sd, dt, desc_s, 154.0f));
      if (bt >= 0) sc.at(bt).tint = ui::rgba(20, 22, 28, 255);
      if (dt >= 0) sc.at(dt).tint = ui::rgba(74, 80, 94, 255);
    }

    bind_anthem_player_bar(sc, sc.node("PlayerBar"), ctx);
    prepare_inline_button_bar(sc, sc.node("ButtonBar"));
    const int drawn = sc.draw(out_ui, f);

    // Overlay decoded disc car thumbnails (.xds) cleanly inside each Anth_Garage card's icon slot!
    for (size_t i = 0; i < 5u; ++i) {
      if (!card_cars[i] || !card_cars[i]->has_thumb) continue;
      const auto& r = card_thumb_rects[i];
      if (r[2] <= r[0] || r[3] <= r[1]) continue;
      const float x0 = f.x(r[0] - 10.0f);
      const float y0 = f.y(r[1] + 10.0f);
      const float x1 = f.x(r[2] + 10.0f);
      const float y1 = f.y(r[3] - 12.0f);
      out_ui.image(x0, y0, x1, y1, card_cars[i]->thumb_uv, ui::rgba(255, 255, 255, 255));
    }

    draw_fh2_help_bar(out_ui, fw, fh,
                      is_starter ? std::initializer_list<std::pair<const char*, const char*>>{{"A", "CHOOSE CAR"}}
                                 : std::initializer_list<std::pair<const char*, const char*>>{
                                       {"A", buy_mode ? "BUY / DRIVE" : "DRIVE"},
                                       {"Y", "FILTER MAKE"},
                                       {"B", "BACK"}});
    return drawn > 0;
  }
  return false;
}

bool draw_fh2_skill_tree_scene(const MultiGameShell& shell, const Fh2RetailMenuContext& ctx, float fw, float fh,
                               ui::List& out_ui) {
  SceneScreen sc("Anth_Skill_Tree");
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  const SceneFrame f = SceneScreen::frame(fw, fh);
  sc.bindings().fit_text = false;

  if (const int tt = child_path(sd, sc.node("TitleTape"), "Group"); tt >= 0) {
    sc.text(child(sd, tt, "TitleTapeText_Previous"), "HORIZON");
    sc.text(child(sd, tt, "TitleTapeText"), "PERKS");
  }

  static constexpr const char* kPerkNames[25] = {
      "FIRST STEP",      "DRIFT KING",       "CLEAN RACER",     "FAST TRAVEL ANYWHERE", "DISCOUNT SHOPPER",
      "AIRBORNE",        "NEAR MISS PRO",    "WRECKING BALL",   "SLIPSTREAMER",         "SKILL CHAINER",
      "LUCKY WHEELSPIN", "HORIZON PROMO",    "CREDIT BOOST",    "XP MULTIPLIER",        "QUICK SHIFT",
      "ROAD WARRIOR",    "RALLY MASTER",     "SHOWCASE STAR",   "BARN HUNTER",          "BOARD SMASHER",
      "SPEED DEMON",     "APEX PREDATOR",    "NIGHT RIDER",     "FESTIVAL VIP",         "HORIZON LEGEND",
  };
  static constexpr const char* kPerkDescs[25] = {
      "Earn 10% more Skill Points on every Horizon Road Trip.",
      "Drift and E-Drift skills build multiplier 25% faster.",
      "Clean Racing skills award bonus XP during Championships.",
      "Fast Travel to any road on the Southern Europe map.",
      "10% discount on all upgrades at the Horizon Festival.",
      "Jump and Kangaroo skills yield +20% bonus Skill Score.",
      "Near Miss combos chain twice as long in traffic.",
      "Wreckage skills stay active through walls and fences.",
      "Drafting behind rivals increases top-end slipstream.",
      "Skill Chains hold an extra 1.5 seconds before banking.",
      "Bonus credit prizes on every Horizon Wheelspin.",
      "Extra CR and XP for photographing new cars.",
      "+15% CR payout from all Horizon Championships.",
      "+15% XP from all Festival races and Showcases.",
      "Bonus Skill Score for perfect launch and shift chains.",
      "Discovering roads awards double exploration XP.",
      "Off-road cross-country grip and skill score bonus.",
      "Extra credits earned for completing Horizon Showcases.",
      "Reveals Barn Find rumors faster across Southern Europe.",
      "Extra XP when smashing Festival Bonus Boards.",
      "Speed Trap and Speed Zone personal bests pay double CR.",
      "Passing skills award +25% Skill Score in races.",
      "Nighttime driving skills earn +20% bonus multiplier.",
      "Extra perks progress from every Festival finale.",
      "Maximum 6x Skill Chain multiplier across Europe.",
  };

  const size_t sel = std::min<size_t>(24u, shell.perk_cursor());
  const auto& sctx = shell.context();
  // Look up SkillTree / Description / Progress directly (avoid sc.node("Group") which hits TitleTape/Group!).
  const int tree = sc.node("SkillTree");
  if (tree >= 0) {
    sc.show(tree, 1.0f);
    const int items = child(sd, tree, "Group");
    for (size_t i = 0; i < 25u; ++i) {
      const int item = child(sd, items, "SkillTree_Item_" + std::to_string(i + 1));
      if (item < 0) continue;
      sc.show(item, 1.0f);
      const bool unlocked = ((sctx.fh2_perks_mask & (1u << uint32_t(i))) != 0u);
      const bool focused = (i == sel);
      const int spin = child_path(sd, item, "Button/Group/SpinGroup");
      sc.show(child(sd, spin, "Icon"), unlocked ? 1.0f : (focused ? 0.92f : 0.45f));
      if (!unlocked && focused) sc.show(child(sd, spin, "Background_White"), 1.0f);
      else sc.hide(child(sd, spin, "Background_White"));
      if (unlocked) sc.show(child(sd, spin, "Background_Yellow"), 1.0f);
      else sc.hide(child(sd, spin, "Background_Yellow"));
      if (!unlocked && !focused) sc.show(child(sd, spin, "Background_Locked"), 0.92f);
      else sc.hide(child(sd, spin, "Background_Locked"));
      if (focused) {
        sc.show(child_path(sd, item, "Button/Group/Background_Flash"), 0.70f);
        sc.show(child(sd, item, "Outline"), 1.0f);
      } else {
        sc.hide(child_path(sd, item, "Button/Group/Background_Flash"));
        sc.hide(child(sd, item, "Outline"));
      }
    }
    if (const int db = child(sd, tree, "DescBacker"); db >= 0) {
      sc.hide(db);
    }
  }

  if (const int desc = sc.node("Description"); desc >= 0) {
    sc.show(desc, 1.0f);
    const int dg = child(sd, desc, "Group");
    const bool unlocked = ((sctx.fh2_perks_mask & (1u << uint32_t(sel))) != 0u);
    sc.text(child(sd, dg, "TEXT_TITLE"), kPerkNames[sel]);
    sc.text(child(sd, dg, "TEXT_HEADER_DESCRIPTION"), "SKILL PERK");
    const int dnode = child(sd, dg, "TEXT_DESCRIPTION");
    sc.text(dnode, dnode >= 0 ? sc.wrap(dnode, kPerkDescs[sel], 255.0f) : kPerkDescs[sel]);
    if (unlocked) {
      const int tp = child(sd, dg, "TEXT_PURCHASED");
      sc.text(tp, "UNLOCKED");
      if (tp >= 0) sc.at(tp).dx = 36.0f;
      sc.hide(child(sd, dg, "TEXT_LOCKED"));
      sc.hide(child(sd, dg, "Locked_Icon"));
    } else {
      const int tl = child(sd, dg, "TEXT_LOCKED");
      sc.text(tl, "1 SKILL POINT");
      if (tl >= 0) sc.at(tl).dx = 36.0f;
      sc.hide(child(sd, dg, "TEXT_PURCHASED"));
      sc.hide(child(sd, dg, "Locked_Icon"));
    }
    if (const int tb = child(sd, dg, "TitleBacker"); tb >= 0) {
      sc.show(tb, 0.94f);
      sc.at(tb).tint = ui::rgba(246, 134, 18, 255);
      // Shift TitleBacker cleanly behind TEXT_TITLE at top of right card.
      sc.at(tb).dy = -245.0f;
    }
    if (const int db = child(sd, dg, "DescBacker"); db >= 0) {
      sc.show(db, 0.85f);
      sc.at(db).tint = ui::rgba(16, 20, 28, 255);
      sc.at(db).dy = -100.0f;
    }
  }

  if (const int prog = sc.node("Progress"); prog >= 0) {
    sc.show(prog, 1.0f);
    const int pg = child(sd, prog, "Group2");
    sc.text(child(sd, pg, "TEXT_TITLE"),
            "SKILL POINTS AVAILABLE: " + std::to_string(std::max(0, sctx.fh2_skill_points)));
    if (const int tb = child(sd, pg, "TitleBacker"); tb >= 0) {
      sc.show(tb, 0.90f);
      sc.at(tb).tint = ui::rgba(24, 30, 42, 255);
      sc.at(tb).dy = 72.0f;
    }
    if (const int db = child(sd, pg, "DescBacker"); db >= 0) {
      sc.show(db, 0.82f);
      sc.at(db).tint = ui::rgba(14, 18, 26, 255);
      sc.at(db).dy = 128.0f;
    }
    sc.hide(child(sd, pg, "LineSeperator"));
  }

  // Bind PlayerBar + soft dark scrim behind the 5x5 grid.
  out_ui.rect(0.0f, 0.0f, fw, fh, ui::rgba(8, 12, 20, 130));
  if (const int pb = sc.node("PlayerBar"); pb >= 0) {
    const int p_parent = sc.scene().scene()->nodes[size_t(pb)].parent;
    if (p_parent >= 0) sc.show(p_parent, 1.0f);
    bind_anthem_player_bar(sc, pb, ctx);
  }
  prepare_inline_button_bar(sc, sc.node("ButtonBar"));
  const int drawn = sc.draw(out_ui, f);
  draw_fh2_help_bar(out_ui, fw, fh, {{"A", "UNLOCK PERK"}, {"B", "BACK"}});
  return drawn > 0;
}

bool draw_fh2_event_hub_scene(const MultiGameShell& shell, const Fh2RetailMenuContext& ctx, float fw, float fh,
                              ui::List& out_ui) {
  SceneScreen sc("Anth_EventHub");
  if (!sc.ok()) return false;
  const SceneDraw& sd = sc.scene();
  const SceneFrame f = SceneScreen::frame(fw, fh);
  sc.bindings().fit_text = false;

  sc.show(sc.node("BG_Fade"), 0.50f);
  sc.hide(sc.node("Multiplayer_Timer"));
  sc.hide(sc.node("PopupTimeGroup"));
  sc.hide(sc.node("EndOfRaceCountdown"));
  sc.hide(sc.node("ScreenTitle"));

  const int gm1 = child_path(sd, sc.node("Grid_Menu"), "Group/Grid_Menu_01");
  if (gm1 >= 0) {
    if (const int tt = child_path(sd, gm1, "TitleTape/Group"); tt >= 0) {
      sc.text(child(sd, tt, "TitleTapeText_Previous"), upper_ascii(ctx.hub_name));
      sc.text(child(sd, tt, "TitleTapeText"), "HORIZON EVENTS");
    }

    const auto& rows = shell.fh2_career_events();
    const size_t sel = rows.empty() ? 0u : std::min(shell.event_cursor(), rows.size() - 1u);
    const std::string hero_title = rows.empty() ? (upper_ascii(ctx.hub_name) + " CHAMPIONSHIP") : rows[sel].title;
    const std::string hero_sub = rows.empty() ? "4-EVENT HORIZON SERIES" : rows[sel].subtitle;

    const int grp = child(sd, gm1, "Group");
    // Button_0: hero Event Ticket with real retail Mediterranean photography (no "PLACEHOLDER" stamp!).
    if (const int b0 = child(sd, grp, "Button_0"); b0 >= 0) {
      sc.show(b0, 1.0f);
      sc.hide(child(sd, b0, "Guides"));
      sc.hide(child(sd, b0, "MessageCount"));
      sc.hide(child(sd, b0, "STATUS_LABEL_RIGHT"));
      sc.hide(child(sd, b0, "Orange_HL"));
      if (const int timg = child(sd, b0, "TicketImage"); timg >= 0) {
        sc.at(timg).texture = "LOADING/BGLOADINGIMAGES/IMAGE2";
      }
      sc.text(child(sd, b0, "Button_Text"), "CHAMPIONSHIP");
      if (const int rd = child(sd, b0, "RaceDetails"); rd >= 0) {
        sc.text(child(sd, rd, "Race_Title_01_Text"), hero_title);
        sc.text(child(sd, rd, "Race_Title_02_Text"), hero_sub);
        sc.text(child(sd, rd, "Race_Details_Text"), "8-CAR GRID  -  SOUTHERN EUROPE");
      }
      if (const int rc = child(sd, b0, "Races_Completed"); rc >= 0) {
        sc.text(child(sd, rc, "Races_Title_Text"), "COMPLETED");
        sc.text(child(sd, rc, "Races_Completed_Number_Text"), std::to_string(ctx.championships_won));
        sc.text(child(sd, rc, "Race_Slash_Text"), "/");
        sc.text(child(sd, rc, "Races_Max_Number_Text"), "28");
      }
    }
    // Button_1: Division / Car Class tile (CARBUCKET_01_183X183 + CLASS_LG).
    if (const int b1 = child(sd, grp, "Button_1"); b1 >= 0) {
      sc.show(b1, 1.0f);
      sc.hide(child(sd, b1, "Orange_HL"));
      sc.hide(child(sd, b1, "Division_Text"));
      sc.text(child(sd, b1, "Button_Text"), "CAR CLASS");
      const int d1 = child(sd, b1, "Desc_Text");
      sc.text(d1, clamp_text_width(sd, d1, ctx.car_name, 152.0f));
      if (const int clg = child(sd, b1, "CLASS_LG"); clg >= 0) {
        sc.show(clg, 1.0f);
        sc.text(child_path(sd, clg, "Group/TEXT_PI"), std::to_string(ctx.car_pi));
        if (const int cls_m = child_path(sd, clg, "Group/CLASS"); cls_m >= 0) {
          sc.at(cls_m).texture = class_lg_texture(ctx.car_class);
        }
      }
    }
    // Button_2: Bucket List / Showcase tile (CARSPONSOR_IMAGE_183X183).
    if (const int b2 = child(sd, grp, "Button_2"); b2 >= 0) {
      sc.show(b2, 1.0f);
      sc.hide(child(sd, b2, "Orange_HL"));
      sc.hide(child_path(sd, b2, "ButtonStates/STATUS_LABEL"));
      sc.text(child(sd, b2, "Button_Text"), "BUCKET LIST");
      sc.text(child_path(sd, b2, "ButtonStates/Desc_Text"), "30 CHALLENGES");
    }
  }

  bind_anthem_player_bar(sc, sc.node("PlayerBar"), ctx);
  prepare_inline_button_bar(sc, sc.node("ButtonBar"));
  const int drawn = sc.draw(out_ui, f);
  draw_fh2_help_bar(out_ui, fw, fh, {{"A", "START EVENT"}, {"B", "BACK"}});
  return drawn > 0;
}

}  // namespace

std::shared_ptr<Fh2RetailUiBridge> install_fh2_retail_ui_vfs(
    const shift::vfs::VirtualFileSystem& vfs, const shift::catalog::StringTableResolver& loc) {
  auto state = std::make_shared<Fh2RetailUiBridge>();
  state->vfs = &vfs;
  state->loc = &loc;
  (void)state->ui_zip.open(vfs, "media/ui.zip", nullptr);
  (void)state->tex_zip.open(vfs, "media/ui/textures.zip", nullptr);
  (void)state->horizon_zip.open(vfs, "media/ui/textures/horizon.zip", nullptr);

  carview::set_game_text([state](const std::string& raw) -> std::string {
    if (!state->loc) return raw;
    if (auto resolved = state->loc->resolve(raw)) return *resolved;
    return raw;
  });

  carview::set_ui_textures([state](const std::string& path, std::array<float, 4>& uv) -> bool {
    if (carview::ui::atlas_find(path, uv)) return true;
    if (state->failed_textures.count(path)) return false;

    std::string rel = path;
    bool prefer_tex_zip = false;
    if (rel.size() >= 2 && rel[0] == 'T' && rel[1] == ':') {
      prefer_tex_zip = true;
      rel.erase(0, 2);
    }
    for (char& ch : rel) {
      if (ch == '\\') ch = '/';
    }
    if (!ends_with_ci(rel, ".xds")) rel += ".xds";
    const std::string rel_lo = lower_ascii(rel);
    const size_t slash = rel_lo.find_last_of('/');
    const std::string base = (slash == std::string::npos) ? rel_lo : rel_lo.substr(slash + 1);

    auto try_read_zip = [&](shift::vfs::StreamingZipArchive& z, std::vector<uint8_t>& out) -> bool {
      if (!z.is_open()) return false;
      std::string resolved;
      if (z.has_member(rel_lo)) {
        resolved = rel_lo;
      } else if (!z.find_by_basename(base, resolved)) {
        return false;
      }
      return z.read_member(resolved, out, nullptr);
    };

    std::vector<uint8_t> raw;
    bool got = false;
    if (prefer_tex_zip) {
      got = try_read_zip(state->tex_zip, raw) || try_read_zip(state->horizon_zip, raw);
    } else {
      got = try_read_zip(state->horizon_zip, raw) || try_read_zip(state->tex_zip, raw);
    }
    if (!got && state->vfs) {
      got = state->vfs->read_file("media/ui/textures/" + rel_lo, raw, nullptr) ||
            state->vfs->read_file("media/ui/" + rel_lo, raw, nullptr);
    }
    if (!got || raw.empty()) {
      state->failed_textures.insert(path);
      return false;
    }

    fh1::XdsResult x = fh1::decode_xds(raw, false);
    if (x.levels.empty()) {
      state->failed_textures.insert(path);
      return false;
    }
    if (!x.header.gamma && x.header.format == 6u) {
      fh1::convert_linear_premul_to_srgb_straight(x.levels[0]);
    }

    // Keep full-screen loading backgrounds sharp (up to 1024px) while bounding icons/tiles to 512px
    // so carview::ui's 2048x2048 atlas stays roomy across all screens.
    const bool is_bg = (rel_lo.find("bgloading") != std::string::npos || rel_lo.find("openingtitles") != std::string::npos);
    const uint32_t max_dim = is_bg ? 1024u : 512u;
    fh1::RgbaImage img = std::move(x.levels[0]);
    while (img.width > max_dim || img.height > max_dim) {
      const uint32_t nw = std::max(1u, img.width >> 1u);
      const uint32_t nh = std::max(1u, img.height >> 1u);
      fh1::RgbaImage next{};
      next.width = nw;
      next.height = nh;
      next.rgba.resize(size_t(nw) * nh * 4u);
      for (uint32_t y = 0; y < nh; ++y) {
        const uint32_t sy0 = std::min(y * 2u, img.height - 1u);
        const uint32_t sy1 = std::min(y * 2u + 1u, img.height - 1u);
        for (uint32_t x0 = 0; x0 < nw; ++x0) {
          const uint32_t sx0 = std::min(x0 * 2u, img.width - 1u);
          const uint32_t sx1 = std::min(x0 * 2u + 1u, img.width - 1u);
          const uint8_t* p00 = &img.rgba[(size_t(sy0) * img.width + sx0) * 4u];
          const uint8_t* p10 = &img.rgba[(size_t(sy0) * img.width + sx1) * 4u];
          const uint8_t* p01 = &img.rgba[(size_t(sy1) * img.width + sx0) * 4u];
          const uint8_t* p11 = &img.rgba[(size_t(sy1) * img.width + sx1) * 4u];
          uint8_t* dst = &next.rgba[(size_t(y) * nw + x0) * 4u];
          for (int c = 0; c < 4; ++c) {
            dst[c] = uint8_t((uint32_t(p00[c]) + p10[c] + p01[c] + p11[c] + 2u) >> 2u);
          }
        }
      }
      img = std::move(next);
    }
    return carview::ui::atlas_image(path, img.width, img.height, img.rgba, uv);
  });

  carview::set_ui_scenes([state](const std::string& name) -> const fh1::UiScene* {
    const std::string key = lower_ascii(name);
    if (auto it = state->scene_cache.find(key); it != state->scene_cache.end()) {
      return it->second.get();
    }
    auto& slot = state->scene_cache[key];
    if (!state->ui_zip.is_open()) return nullptr;
    const std::string stem = "scenes/ui4/" + key;
    std::vector<uint8_t> fbf, bsg, bgf;
    if (!state->ui_zip.read_member(stem + ".fbf", fbf, nullptr) ||
        !state->ui_zip.read_member(stem + ".bsg", bsg, nullptr)) {
      return nullptr;
    }
    auto sc = std::make_unique<fh1::UiScene>();
    if (!fh1::parse_ui_fbf(fbf, *sc, nullptr) || !fh1::parse_ui_bsg(bsg, *sc, nullptr)) {
      return nullptr;
    }
    if (state->ui_zip.read_member(stem + ".bgf", bgf, nullptr) && fh1::parse_ui_bgf(bgf, sc->bgf, nullptr)) {
      sc->has_bgf = true;
      fh1::apply_ui_bgf_defaults(*sc);
    }
    slot = std::move(sc);
    return slot.get();
  });

  carview::install_scene_help_bar();
  return state;
}

bool draw_fh2_retail_hud(ui::List& out_ui, const Fh2RetailHudInput& in, uint32_t fb_w, uint32_t fb_h) {
  if (carview::ui_scene(std::string(kHudScene)) == nullptr) return false;
  const float fw = float(std::max<uint32_t>(1u, fb_w));
  const float fh = float(std::max<uint32_t>(1u, fb_h));
  const float sc = std::min(fw / 1280.0f, fh / 720.0f);

  // 1. Real 3D-to-2D Drivatar overhead nameplates (clean Horizon native nameplate style).
  if (in.has_view_proj && !in.drivatars.empty()) {
    std::vector<carview::NameTagHud> tags;
    tags.reserve(in.drivatars.size());
    const auto& vp = in.view_proj;
    const auto& eye = in.camera_eye;
    for (const auto& tag : in.drivatars) {
      const float wx = tag.position[0], wy = tag.position[1] + 2.15f, wz = tag.position[2];
      const float dist = std::sqrt((wx - eye[0]) * (wx - eye[0]) + (wy - eye[1]) * (wy - eye[1]) +
                                   (wz - eye[2]) * (wz - eye[2]));
      if (dist < 10.0f || dist > 140.0f) continue;
      const float cx = vp[0] * wx + vp[4] * wy + vp[8] * wz + vp[12];
      const float cy = vp[1] * wx + vp[5] * wy + vp[9] * wz + vp[13];
      const float cz = vp[2] * wx + vp[6] * wy + vp[10] * wz + vp[14];
      const float cw = vp[3] * wx + vp[7] * wy + vp[11] * wz + vp[15];
      if (cw <= 0.1f) continue;
      const float ndc_x = cx / cw, ndc_y = cy / cw, ndc_z = cz / cw;
      if (!std::isfinite(ndc_x) || !std::isfinite(ndc_y) || ndc_z < 0.0f || ndc_z > 1.0f) continue;
      if (ndc_x < -1.0f || ndc_x > 1.0f || ndc_y < -1.0f || ndc_y > 1.0f) continue;
      carview::NameTagHud nt{};
      nt.screen_x = (ndc_x * 0.5f + 0.5f) * fw;
      nt.screen_y = (ndc_y * 0.5f + 0.5f) * fh;
      nt.name = tag.name;
      nt.distance_m = dist;
      nt.car_class = tag.car_class;
      nt.pi = tag.pi;
      tags.push_back(std::move(nt));
    }
    if (!tags.empty()) {
      carview::render_world_labels_and_nameplates(out_ui, tags, nullptr, in.in_race, fw, fh, in.metric_units);
    }
  }

  // 2. Real 947_HUD Analog Tachometer / Speedo / Gear / Assist Icons (pixel-perfect arcs).
  const bool drew_dial = draw_fh2_gauge_analog(out_ui, in, hud_frame(HudAnchor::kBottomRight, fw, fh, sc));

  // 3. Real 947_HUD Race Blocks (EndConditionBlock, PlaceBlock, HUDTimes, PositionIndicators).
  if (in.in_race && in.total_cars > 1) {
    (void)draw_fh2_race_blocks(out_ui, in, fw, fh, sc);
  }

  // 4. Real 947_HUD Countdown (I_321_Go).
  if (in.in_countdown) {
    carview::RaceHud rh{};
    rh.phase = carview::RaceHud::kCountdown;
    rh.clock = -in.countdown_remaining_s;
    rh.digit = in.countdown_digit;
    (void)carview::draw_hud_countdown(out_ui, rh, fw, fh, sc);
  }

  // 5. Real 947_HUD Skill Chain (DrivingSkill).
  draw_fh2_skill_chain(out_ui, in, fw, fh, sc);

  // 6. Real 947_HUD Transient Notification (Speed Trap / Bonus Board / Radio Track Toast).
  draw_fh2_notification(out_ui, in, fw, fh, sc);

  // 7. Clean bottom-left circular radar minimap (zero dev header chrome).
  draw_fh2_retail_minimap(out_ui, in, fw, fh, sc);

  return drew_dial;
}

bool draw_fh2_retail_overlay_screen(MultiGameUiScreen screen, Renderer* renderer, Ui4GpuBridge& bridge,
                                    MultiGameUi4Host& ui4_host, const shift::ui::UiViewModel& vm,
                                    const Fh2RetailMenuContext& ctx, uint32_t fb_w, uint32_t fb_h, ui::List& out_ui) {
  const float fw = float(std::max<uint32_t>(1u, fb_w));
  const float fh = float(std::max<uint32_t>(1u, fb_h));
  switch (screen) {
    case MultiGameUiScreen::kTitle:
      return draw_fh2_title_scene(ctx, fw, fh, out_ui);
    case MultiGameUiScreen::kLoading:
      return draw_fh2_loading_scene(ctx, fw, fh, out_ui);
    case MultiGameUiScreen::kControls:
      return draw_fh2_controls_scene(ctx, fw, fh, out_ui);
    case MultiGameUiScreen::kPause:
      return draw_fh2_pause_scene(ctx, fw, fh, out_ui);
    case MultiGameUiScreen::kMapOrSeason:
      return draw_fh2_map_scene(renderer, bridge, ui4_host, vm, ctx, fw, fh, out_ui);
    case MultiGameUiScreen::kPreRace:
      return draw_fh2_starting_grid_scene(ctx, fw, fh, out_ui);
    case MultiGameUiScreen::kPostRace:
      return draw_fh2_post_race_scene(ctx, fw, fh, out_ui);
    case MultiGameUiScreen::kHud:
    default:
      return false;
  }
}

bool draw_fh2_retail_shell_screen(const MultiGameShell& shell, const Fh2RetailMenuContext& ctx, uint32_t fb_w,
                                  uint32_t fb_h, ui::List& out_ui) {
  const float fw = float(std::max<uint32_t>(1u, fb_w));
  const float fh = float(std::max<uint32_t>(1u, fb_h));
  switch (shell.active_screen()) {
    case ShellScreen::kMainMenu: {
      Fh2RetailMenuContext mctx = ctx;
      mctx.pause_tile = int(shell.main_cursor() % 4u);
      return draw_fh2_pause_scene(mctx, fw, fh, out_ui);
    }
    case ShellScreen::kGarage:
    case ShellScreen::kStarterCar:
      return draw_fh2_garage_scene(shell, ctx, fw, fh, out_ui);
    case ShellScreen::kPerks:
      return draw_fh2_skill_tree_scene(shell, ctx, fw, fh, out_ui);
    case ShellScreen::kEventPicker:
      return draw_fh2_event_hub_scene(shell, ctx, fw, fh, out_ui);
    case ShellScreen::kPreRace:
      return draw_fh2_starting_grid_scene(ctx, fw, fh, out_ui);
    case ShellScreen::kPostRace:
      return draw_fh2_post_race_scene(ctx, fw, fh, out_ui);
    default:
      return false;
  }
}

}  // namespace carview
