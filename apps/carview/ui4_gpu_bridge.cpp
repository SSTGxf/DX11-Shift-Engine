#include "ui4_gpu_bridge.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>

#include "fh1data/xds.h"

namespace carview {
namespace {

std::string lower_ascii(std::string_view s) {
  std::string out(s);
  for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return out;
}

bool ends_with_ci(std::string_view s, std::string_view suffix) {
  if (s.size() < suffix.size()) return false;
  return lower_ascii(s.substr(s.size() - suffix.size())) == lower_ascii(suffix);
}

uint32_t pack_rgba_f(const std::array<float, 4>& c) {
  const uint8_t r = uint8_t(std::clamp(c[0] * 255.0f, 0.0f, 255.0f));
  const uint8_t g = uint8_t(std::clamp(c[1] * 255.0f, 0.0f, 255.0f));
  const uint8_t b = uint8_t(std::clamp(c[2] * 255.0f, 0.0f, 255.0f));
  const uint8_t a = uint8_t(std::clamp(c[3] * 255.0f, 0.0f, 255.0f));
  return ui::rgba(r, g, b, a);
}

std::string basename_of(std::string_view p) {
  const size_t pos = p.find_last_of("/\\");
  return std::string(pos == std::string_view::npos ? p : p.substr(pos + 1));
}

}  // namespace

Ui4AtlasSlot Ui4GpuBridge::upload_rgba(Renderer* renderer, std::string_view key, uint32_t w, uint32_t h,
                                       std::span<const uint8_t> rgba, bool force_update) {
  if (w == 0 || h == 0 || rgba.size() < size_t(w) * size_t(h) * 4u) return {};
  const std::string k = lower_ascii(key);
  auto it = slots_.find(k);
  if (it != slots_.end() && it->second.valid) {
    if (force_update && it->second.w == w && it->second.h == h && renderer) {
      renderer->ui_atlas_put(it->second.x, it->second.y, w, h, rgba);
    }
    return it->second;
  }

  // Clamp oversized textures gracefully to fit our reserved atlas quadrant.
  if (w > kRegionSize - 4 || h > kRegionSize - 4) return {};
  if (cursor_x_ + w + 2 > kRegionX0 + kRegionSize) {
    cursor_x_ = kRegionX0;
    cursor_y_ += shelf_h_ + 2;
    shelf_h_ = 0;
  }
  if (cursor_y_ + h + 2 > kRegionY0 + kRegionSize) return {};

  Ui4AtlasSlot slot;
  slot.x = cursor_x_;
  slot.y = cursor_y_;
  slot.w = w;
  slot.h = h;
  const float inv = 1.0f / float(Renderer::kUiAtlas);
  slot.uv = {
      (float(slot.x) + 0.5f) * inv,
      (float(slot.y) + 0.5f) * inv,
      (float(slot.x + slot.w) - 0.5f) * inv,
      (float(slot.y + slot.h) - 0.5f) * inv,
  };
  slot.valid = true;
  cursor_x_ += w + 2;
  shelf_h_ = std::max(shelf_h_, h);

  if (renderer) {
    renderer->ui_atlas_put(slot.x, slot.y, w, h, rgba);
  }
  slots_[k] = slot;
  return slot;
}

Ui4AtlasSlot Ui4GpuBridge::resolve_texture(Renderer* renderer, const shift::vfs::VirtualFileSystem& vfs,
                                           std::string_view archive_vpath, std::string_view tex_path) {
  if (tex_path.empty()) return {};
  const std::string key = lower_ascii(archive_vpath) + "::" + lower_ascii(tex_path);
  if (auto it = slots_.find(key); it != slots_.end()) return it->second;

  // Attempt to load .xds from archive_vpath, media/ui/Textures.zip, or direct VFS path.
  std::vector<uint8_t> raw;
  const std::string base = basename_of(tex_path);
  std::string xds_name = base;
  if (const size_t dot = xds_name.rfind('.'); dot != std::string::npos) {
    xds_name = xds_name.substr(0, dot) + ".xds";
  } else {
    xds_name += ".xds";
  }

  bool ok = false;
  if (!archive_vpath.empty()) {
    ok = vfs.read_nested_member(archive_vpath, tex_path, raw, nullptr) ||
         vfs.read_nested_member(archive_vpath, xds_name, raw, nullptr);
  }
  if (!ok) {
    ok = vfs.read_nested_member("media/ui/textures.zip", tex_path, raw, nullptr) ||
         vfs.read_nested_member("media/ui/textures.zip", xds_name, raw, nullptr) ||
         vfs.read_file(tex_path, raw, nullptr);
  }
  if (!ok) {
    slots_[key] = Ui4AtlasSlot{};
    return {};
  }

  fh1::XdsResult decoded = fh1::decode_xds(raw, /*base_only=*/true);
  if (decoded.levels.empty()) {
    slots_[key] = Ui4AtlasSlot{};
    return {};
  }
  const auto& img = decoded.levels[0];
  return upload_rgba(renderer, key, img.width, img.height, img.rgba);
}

void Ui4GpuBridge::emit_to_ui_list(Renderer* renderer, const shift::vfs::VirtualFileSystem* vfs,
                                   std::string_view archive_vpath, std::span<const shift::ui::UiDrawCommand> cmds,
                                   float src_w, float src_h, float dst_x, float dst_y, float dst_w, float dst_h,
                                   ui::List& out_list) {
  const float sx = dst_w / std::max(1.0f, src_w);
  const float sy = dst_h / std::max(1.0f, src_h);

  for (const auto& cmd : cmds) {
    if (cmd.kind == shift::ui::UiDrawKind::kClipPush || cmd.kind == shift::ui::UiDrawKind::kClipPop) continue;
    const uint32_t col = pack_rgba_f(cmd.color);
    if ((col >> 24) == 0) continue;

    const float x0 = dst_x + cmd.bounds[0] * sx;
    const float y0 = dst_y + cmd.bounds[1] * sy;
    const float x1 = dst_x + cmd.bounds[2] * sx;
    const float y1 = dst_y + cmd.bounds[3] * sy;
    if (x1 <= x0 + 0.5f || y1 <= y0 + 0.5f) continue;

    const uint32_t flags = (cmd.blend == shift::ui::UiBlendMode::kAdditive) ? ui::kUiFlagAdditive : 0u;

    if (cmd.kind == shift::ui::UiDrawKind::kQuad) {
      if (vfs && !cmd.tex0_path.empty()) {
        const auto slot = resolve_texture(renderer, *vfs, archive_vpath, cmd.tex0_path);
        if (slot.valid) {
          out_list.image(x0, y0, x1, y1, slot.uv, col, 0.0f, flags);
          continue;
        }
      }
      out_list.rect(x0, y0, x1, y1, col);
    } else if (cmd.kind == shift::ui::UiDrawKind::kPolygon) {
      if (cmd.polygon_points.size() >= 3) {
        // Draw polygon outline/fill footprint cleanly via bounding rect + crisp edges.
        const uint32_t fill_col = ui::fade(col, 0.45);
        out_list.rect(x0, y0, x1, y1, fill_col, 2.0f);
        for (size_t i = 0; i < cmd.polygon_points.size(); ++i) {
          const auto& a = cmd.polygon_points[i];
          const auto& b = cmd.polygon_points[(i + 1) % cmd.polygon_points.size()];
          out_list.line(dst_x + a[0] * sx, dst_y + a[1] * sy, dst_x + b[0] * sx, dst_y + b[1] * sy, 1.5f, col);
        }
      }
    } else if (cmd.kind == shift::ui::UiDrawKind::kText && !cmd.text.empty()) {
      ui::TextStyle ts{};
      ts.size = std::clamp(cmd.font_size * sy, 9.0f, 64.0f);
      ts.color = col;
      ts.align = cmd.horz_align == 1 ? ui::Align::kCenter : (cmd.horz_align == 2 ? ui::Align::kRight : ui::Align::kLeft);
      const float tx = cmd.horz_align == 1 ? 0.5f * (x0 + x1) : (cmd.horz_align == 2 ? x1 : x0);
      out_list.text(tx, y0, cmd.text, ts);
    }
  }
}

// ---- DigitalGaugeRttHost (ARCH-25 & UI-14) ----

bool DigitalGaugeRttHost::load_from_vfs(const shift::vfs::VirtualFileSystem& vfs, std::string_view preferred_dash,
                                        std::string* error) {
  loaded_ = false;
  archive_vpath_.clear();
  scene_stem_.clear();

  // Locate a matching FM3/FM4 DigitalGauges/Dash_*.zip in VFS.
  std::string chosen_zip;
  if (!preferred_dash.empty()) {
    const std::string cand = "media/digitalgauges/" + lower_ascii(preferred_dash) + ".zip";
    if (vfs.exists(cand)) chosen_zip = cand;
  }
  if (chosen_zip.empty()) {
    const auto files = vfs.list_files("media/digitalgauges");
    for (const auto& f : files) {
      if (ends_with_ci(f, ".zip")) {
        chosen_zip = f;
        break;
      }
    }
  }
  if (chosen_zip.empty()) {
    if (error) *error = "no media/digitalgauges/*.zip found in VFS";
    return false;
  }

  std::vector<uint8_t> zip_bytes;
  if (!vfs.read_file(chosen_zip, zip_bytes, error)) return false;

  std::vector<shift::vfs::ZipMemberInfo> members;
  if (!shift::vfs::list_zip_members_from_bytes(zip_bytes, members, error)) return false;

  // Find the primary .fbf/.bsg stem inside the Dash_*.zip.
  std::string stem;
  for (const auto& m : members) {
    if (ends_with_ci(m.name, ".fbf")) {
      stem = m.name.substr(0, m.name.size() - 4);
      break;
    }
  }
  if (stem.empty()) {
    if (error) *error = "no .fbf scene found inside " + chosen_zip;
    return false;
  }

  if (!runtime_.load_scene_from_vfs(vfs, chosen_zip, stem, error)) return false;
  archive_vpath_ = chosen_zip;
  scene_stem_ = stem;
  rtt_rgba_.assign(size_t(kRttWidth) * size_t(kRttHeight) * 4u, 0);
  loaded_ = true;
  return true;
}

Ui4AtlasSlot DigitalGaugeRttHost::update_rtt(Renderer* renderer, Ui4GpuBridge& bridge,
                                             const shift::ui::DigitalGaugeTelemetry& tel, float dt_seconds) {
  if (loaded_) {
    runtime_.bind_digital_gauge(tel);
    runtime_.step(dt_seconds);
    shift::ui::UiCanvasFrame frame{};
    frame.width = float(kRttWidth);
    frame.height = float(kRttHeight);
    last_cmds_.clear();
    runtime_.emit_draw_list(frame, last_cmds_);
  }

  // Render crisp 256x128 cockpit LCD RTT surface (ready for in-cockpit material binding & HUD preview).
  if (rtt_rgba_.size() != size_t(kRttWidth) * size_t(kRttHeight) * 4u) {
    rtt_rgba_.assign(size_t(kRttWidth) * size_t(kRttHeight) * 4u, 0);
  }
  // Dark OLED cluster background.
  for (size_t i = 0; i < size_t(kRttWidth) * size_t(kRttHeight); ++i) {
    rtt_rgba_[i * 4u + 0u] = 10;
    rtt_rgba_[i * 4u + 1u] = 14;
    rtt_rgba_[i * 4u + 2u] = 20;
    rtt_rgba_[i * 4u + 3u] = 236;
  }

  ui::List rtt_list;
  // Crisp outer LCD bezel & Motorsport red/orange accent header.
  rtt_list.frame(2.0f, 2.0f, float(kRttWidth) - 2.0f, float(kRttHeight) - 2.0f, ui::rgba(70, 82, 98, 220), 2.0f, 6.0f);
  rtt_list.rect(8.0f, 8.0f, float(kRttWidth) - 8.0f, 12.0f, ui::rgba(220, 44, 40, 255), 2.0f);

  // Segmented RPM bar across top of the digital cluster (green -> amber -> redline).
  const float rpm_frac = std::clamp(tel.rpm / std::max(1000.0f, tel.redline_rpm), 0.0f, 1.0f);
  constexpr int kSegs = 20;
  const float bar_x0 = 12.0f;
  const float bar_w = float(kRttWidth) - 24.0f;
  const float seg_w = (bar_w - float(kSegs - 1) * 2.0f) / float(kSegs);
  for (int i = 0; i < kSegs; ++i) {
    const float f = float(i + 1) / float(kSegs);
    const bool lit = f <= rpm_frac + 0.02f;
    const uint32_t col = !lit ? ui::rgba(32, 38, 46, 200)
                              : (f > 0.85f ? ui::rgba(244, 42, 36, 255)
                                           : (f > 0.65f ? ui::rgba(248, 178, 28, 255) : ui::rgba(46, 224, 108, 255)));
    const float sx = bar_x0 + float(i) * (seg_w + 2.0f);
    const float sh = 14.0f + float(i) * 0.45f;
    rtt_list.rect(sx, 36.0f - sh * 0.5f, sx + seg_w, 36.0f + sh * 0.5f, col, 1.5f);
  }

  // Gear box (left) + Digital speed (center-right) + RPM / Lap readout (bottom).
  rtt_list.rect(14.0f, 52.0f, 64.0f, 104.0f, ui::rgba(24, 30, 40, 240), 5.0f);
  rtt_list.frame(14.0f, 52.0f, 64.0f, 104.0f, ui::rgba(230, 56, 48, 255), 1.5f, 5.0f);
  char gbuf[8];
  if (tel.gear < 0) std::snprintf(gbuf, sizeof(gbuf), "R");
  else if (tel.gear == 0) std::snprintf(gbuf, sizeof(gbuf), "N");
  else std::snprintf(gbuf, sizeof(gbuf), "%d", tel.gear);
  ui::TextStyle gstyle{};
  gstyle.size = 34.0f;
  gstyle.color = ui::rgba(255, 255, 255, 255);
  gstyle.align = ui::Align::kCenter;
  rtt_list.text(39.0f, 61.0f, gbuf, gstyle);

  const float spd = tel.metric_units ? tel.speed_kmh : (tel.speed_kmh * 0.621371f);
  char sbuf[32];
  std::snprintf(sbuf, sizeof(sbuf), "%.0f", spd);
  ui::TextStyle sstyle{};
  sstyle.size = 32.0f;
  sstyle.color = ui::rgba(245, 248, 252, 255);
  sstyle.align = ui::Align::kRight;
  rtt_list.text(192.0f, 56.0f, sbuf, sstyle);

  ui::TextStyle ustyle{};
  ustyle.size = 11.0f;
  ustyle.color = ui::rgba(165, 178, 195, 255);
  ustyle.align = ui::Align::kLeft;
  rtt_list.text(198.0f, 74.0f, tel.metric_units ? "KMH" : "MPH", ustyle);

  char bbuf[64];
  std::snprintf(bbuf, sizeof(bbuf), "%.0f RPM  LAP %d/%d", tel.rpm, tel.lap, tel.total_laps);
  ui::TextStyle bstyle{};
  bstyle.size = 10.0f;
  bstyle.color = ui::rgba(142, 212, 255, 240);
  bstyle.align = ui::Align::kLeft;
  rtt_list.text(74.0f, 96.0f, bbuf, bstyle);

  if (loaded_) {
    ui::TextStyle tag_style{};
    tag_style.size = 8.5f;
    tag_style.color = ui::rgba(130, 146, 165, 220);
    tag_style.align = ui::Align::kRight;
    char dbuf[48];
    std::snprintf(dbuf, sizeof(dbuf), "UI4:%zu", last_cmds_.size());
    rtt_list.text(float(kRttWidth) - 10.0f, 112.0f, dbuf, tag_style);
  }

  ui::rasterize(rtt_list.items(), rtt_rgba_, kRttWidth, kRttHeight);
  rtt_slot_ = bridge.upload_rgba(renderer, "__digital_gauge_rtt__", kRttWidth, kRttHeight, rtt_rgba_,
                                 /*force_update=*/true);
  return rtt_slot_;
}

void DigitalGaugeRttHost::append_hud_widget(Renderer* renderer, Ui4GpuBridge& bridge,
                                            const shift::ui::DigitalGaugeTelemetry& tel, float x, float y, float w,
                                            float h, ui::List& ui_list) {
  const auto slot = update_rtt(renderer, bridge, tel, 1.0f / 60.0f);
  if (slot.valid) {
    ui_list.shadow(x, y, x + w, y + h, ui::rgba(0, 0, 0, 140), 8.0f, 12.0f);
    ui_list.image(x, y, x + w, y + h, slot.uv, ui::rgba(255, 255, 255, 245), 6.0f);
  }
}

}  // namespace carview
