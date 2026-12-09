#include "ui/ui4_rewind_overlay.h"

#include <algorithm>
#include <string_view>

#include "scene_screen.h"
#include "scene_timeline.h"

namespace carview {
namespace {

std::vector<ui4kit::ButtonPrompt> build_rewind_prompts(const Ui4RewindOverlayInput& in) {
  std::vector<ui4kit::ButtonPrompt> prompts;
  if (in.rewinding) return prompts;
  if (in.paused_at_keyframe) {
    prompts.push_back({"A", in.label_resume});
    if (!in.at_oldest_slot) prompts.push_back({"Y", in.label_rewind_further});
    prompts.push_back({"B", in.label_cancel});
    if (in.allow_view_replay) prompts.push_back({"X", in.label_view_replay});
  }
  return prompts;
}

std::string_view choose_rewind_root_slide(const fh1::UiBgfDocument& bgf, const Ui4RewindOverlayInput& in) {
  std::string_view want = "DEFAULT";
  if (in.rewinding) {
    want = (in.loop_rewind && bgf.find_slide(0u, "LOOP_REWIND") >= 0) ? "LOOP_REWIND" : "REWINDING";
  } else if (in.settling) {
    want = "OUTRO";
  } else if (in.paused_at_keyframe && bgf.find_slide(0u, "STOP_REWIND") >= 0) {
    want = "STOP_REWIND";
  }
  if (bgf.find_slide(0u, want) < 0) want = "DEFAULT";
  if (bgf.find_slide(0u, want) < 0) want = "REWINDING";
  return (bgf.find_slide(0u, want) >= 0) ? want : std::string_view{};
}

}  // namespace

bool draw_ui4_rewind_overlay(ui::List& out_ui, const Ui4RewindOverlayInput& in, uint32_t fb_w, uint32_t fb_h) {
  SceneScreen rsc("921_I_REWIND");
  if (!rsc.ok()) return false;

  const float fw = float(std::max<uint32_t>(1u, fb_w));
  const float fh = float(std::max<uint32_t>(1u, fb_h));
  const SceneFrame f = SceneScreen::frame(fw, fh);
  rsc.bindings().fit_text = false;

  // Hide raw BSG bottom_bar / inline ButtonBar so BUTTON_BAR_SCENE draws prompts reliably at bottom-left.
  for (const char* bn : {"bottom_bar", "Group_BUTTONS", "ButtonBar", "HELP_BUTTON_BAR", "HelpButtonBar"}) {
    rsc.hide(rsc.node(bn));
  }

  if (const fh1::UiScene* raw = rsc.scene().scene(); raw && raw->has_bgf && raw->bgf.has_timeline) {
    const auto& bgf = raw->bgf;
    SceneTimeline& tl = ui4_timeline_cache().acquire("shared:921_I_REWIND", raw, /*init_all_components=*/true);
    if (tl.ok() && scene_timelines_enabled()) {
      const std::string_view want = choose_rewind_root_slide(bgf, in);
      if (!want.empty() && tl.slide(0u) != want) (void)tl.go_to(0u, want);

      const int rc_item = tl.item_of_node(rsc.node("RewindComponent"));
      if (rc_item >= 0) {
        const std::string_view rc_want = in.rewinding ? "Playing" : "Stop";
        if (bgf.find_slide(uint32_t(rc_item), rc_want) >= 0 && tl.slide(uint32_t(rc_item)) != rc_want) {
          (void)tl.go_to(uint32_t(rc_item), rc_want);
        }
      }
      tl.advance(std::clamp(in.dt_sec, 0.0f, 0.1f));
      rsc.play(tl);
    }
  }

  const int gr = rsc.node("Group_REWINDING");
  const int rc = rsc.node("RewindComponent");
  const int txt = rsc.node("Text_REWINDING");
  if (in.rewinding) {
    if (gr >= 0) ui4kit::show_subtree_raised(rsc, gr, 1.0f);
    if (rc >= 0) ui4kit::show_subtree_raised(rsc, rc, 1.0f);
    if (txt >= 0 && !in.label_rewinding.empty()) {
      rsc.show(txt, 1.0f);
      rsc.text(txt, in.label_rewinding);
    }
  } else {
    rsc.hide(gr);
    rsc.hide(rc);
    rsc.hide(txt);
  }

  const std::vector<ui4kit::ButtonPrompt> prompts = build_rewind_prompts(in);
  const int drawn = rsc.draw(out_ui, f);
  bool drew_bar = false;
  if (!prompts.empty()) {
    drew_bar = ui4kit::draw_retail_button_bar_scene(out_ui, fw, fh, prompts, ui4::kHitButton, /*show_grad=*/false);
    if (!drew_bar) {
      std::vector<ui4::Prompt> legacy;
      legacy.reserve(prompts.size());
      for (const auto& p : prompts) legacy.push_back({p.button.c_str(), p.label});
      ui4::button_bar(out_ui, legacy, fw, fh);
    }
  }
  return drawn > 0 || drew_bar;
}

}  // namespace carview
