#include "ui4_tree_export.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

namespace carview {
namespace {

bool is_fullscreen_scrim(const ui::Instance& it, uint32_t fb_w, uint32_t fb_h) {
  const float rw = std::fabs(it.rect[2] - it.rect[0]);
  const float rh = std::fabs(it.rect[3] - it.rect[1]);
  const uint8_t alpha = static_cast<uint8_t>((it.color >> 24) & 0xFFu);
  return it.kind == ui::kRoundRect && rw >= float(fb_w) * 0.94f && rh >= float(fb_h) * 0.94f && alpha < 220u;
}

std::string classify_region_prefix(const ui::Instance& it, uint32_t fb_w, uint32_t fb_h) {
  const float cx = 0.5f * (it.rect[0] + it.rect[2]) / std::max(1.0f, float(fb_w));
  const float cy = 0.5f * (it.rect[1] + it.rect[3]) / std::max(1.0f, float(fb_h));
  if (cy < 0.14f) return "top_bar";
  if (cy > 0.88f) return "footer";
  if (cx < 0.30f && cy > 0.62f) return "bottom_left";
  if (cx > 0.70f && cy > 0.62f) return "bottom_right";
  return "body";
}

}  // namespace

void export_real_ui4_nodes(std::span<const ui::Instance> items, std::string_view scene_name, uint32_t fb_w,
                           uint32_t fb_h, std::vector<Fh1UiTextNode>& out_nodes) {
  if (items.empty()) return;
  const std::string scene = scene_name.empty() ? std::string("runtime_ui4") : std::string(scene_name);

  // Merge adjacent glyphs / primitives into real screen-space region bounds
  // directly measured from the actual rendered `ui::List` draw instances.
  struct RegionAccum {
    std::string id;
    float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
    uint32_t count = 0;
  };
  std::vector<RegionAccum> regions;
  auto add_to_region = [&](const std::string& rid, const ui::Instance& it) {
    RegionAccum* slot = nullptr;
    for (auto& r : regions) {
      if (r.id == rid) {
        slot = &r;
        break;
      }
    }
    if (!slot) {
      regions.push_back(RegionAccum{rid});
      slot = &regions.back();
    }
    const float ax0 = std::min(it.rect[0], it.rect[2]);
    const float ay0 = std::min(it.rect[1], it.rect[3]);
    const float ax1 = std::max(it.rect[0], it.rect[2]);
    const float ay1 = std::max(it.rect[1], it.rect[3]);
    slot->x0 = std::min(slot->x0, ax0);
    slot->y0 = std::min(slot->y0, ay0);
    slot->x1 = std::max(slot->x1, ax1);
    slot->y1 = std::max(slot->y1, ay1);
    ++slot->count;
  };

  for (const auto& it : items) {
    const uint8_t alpha = static_cast<uint8_t>((it.color >> 24) & 0xFFu);
    if (alpha == 0u || is_fullscreen_scrim(it, fb_w, fb_h)) continue;
    const float rw = std::fabs(it.rect[2] - it.rect[0]);
    const float rh = std::fabs(it.rect[3] - it.rect[1]);
    if (rw < 1.0f || rh < 1.0f) continue;
    const std::string reg = classify_region_prefix(it, fb_w, fb_h);
    add_to_region(scene + "/" + reg, it);
  }

  for (const auto& r : regions) {
    if (r.count == 0u) continue;
    char label[48];
    std::snprintf(label, sizeof(label), "measured_draws:%u", r.count);
    out_nodes.push_back(Fh1UiTextNode{r.id, label, {r.x0, r.y0, r.x1, r.y1}, true, scene});
  }
}

}  // namespace carview
