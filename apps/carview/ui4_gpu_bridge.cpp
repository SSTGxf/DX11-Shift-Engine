#include "ui4_gpu_bridge.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <initializer_list>
#include <unordered_set>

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

std::string clean_texture_relpath(std::string_view raw) {
  std::string out;
  out.reserve(raw.size());
  for (char ch : raw) {
    out.push_back(ch == '\\' ? '/' : static_cast<char>(std::tolower(static_cast<unsigned char>(ch))));
  }
  // Strip Windows drive prefix (e.g. "t:/...").
  if (out.size() >= 2 && std::isalpha(static_cast<unsigned char>(out[0])) && out[1] == ':') {
    out.erase(0, 2);
  }
  while (!out.empty() && out.front() == '/') out.erase(0, 1);
  while (out.size() >= 2 && out[0] == '.' && out[1] == '/') out.erase(0, 2);
  while (out.size() >= 3 && out[0] == '.' && out[1] == '.' && out[2] == '/') out.erase(0, 3);
  return out;
}

std::string replace_ext_xds(std::string_view p) {
  std::string out(p);
  const size_t slash = out.find_last_of("/\\");
  const size_t dot = out.rfind('.');
  if (dot != std::string::npos && (slash == std::string::npos || dot > slash)) {
    out.resize(dot);
  }
  out += ".xds";
  return out;
}

// Binds live telemetry values from UiViewModel onto matching text nodes in a loaded
// AnarkUiRuntime scene (in addition to declarative BGF contracts).
void apply_viewmodel_to_scene_nodes(shift::ui::AnarkUiRuntime& rt, const shift::ui::UiViewModel& vm) {
  auto get_str = [&](std::initializer_list<const char*> keys) -> std::string {
    for (const char* k : keys) {
      if (auto it = vm.strings.find(k); it != vm.strings.end() && !it->second.empty()) {
        return it->second;
      }
      if (auto nit = vm.numbers.find(k); nit != vm.numbers.end()) {
        char buf[64];
        std::snprintf(buf, sizeof(buf), "%.0f", double(nit->second));
        return buf;
      }
    }
    return {};
  };

  const std::string speed_s = get_str({"speed_text", "speed", "speed_kmh", "speed_mph"});
  const std::string rpm_s = get_str({"rpm_text", "rpm"});
  const std::string gear_s = get_str({"gear_text", "gear"});
  const std::string lap_s = get_str({"lap_text", "lap"});
  const std::string pos_s = get_str({"position_text", "position"});
  const std::string car_s = get_str({"car_name", "car"});
  const std::string track_s = get_str({"track_name", "track"});
  const std::string radio_s = get_str({"radio", "soundtrack", "station"});
  const std::string credits_s = get_str({"credits_text", "credits"});
  const std::string xp_s = get_str({"xp_text", "xp"});
  const std::string level_s = get_str({"level_text", "level"});
  const std::string career_s = get_str({"career_status", "status"});

  bool dirty_lap = false;
  if (auto fit = vm.flags.find("dirty_lap"); fit != vm.flags.end()) dirty_lap = fit->second;

  const auto& sc = rt.scene();
  for (size_t i = 0; i < sc.nodes.size(); ++i) {
    const int oi = sc.nodes[i].object_index;
    if (oi < 0 || size_t(oi) >= sc.objects.size()) continue;
    const auto& obj = sc.objects[size_t(oi)];
    if (obj.kind != ft360::UiObjectKind::kText) continue;

    // Exact match already handled by bind_view_model; apply semantic substring fallback.
    if (vm.strings.find(obj.name) != vm.strings.end()) continue;

    const std::string lo = lower_ascii(obj.name);
    if (!speed_s.empty() && (lo.find("speed") != std::string::npos || lo.find("mph") != std::string::npos ||
                             lo.find("kmh") != std::string::npos)) {
      rt.set_node_text(int(i), speed_s);
    } else if (!rpm_s.empty() && (lo.find("rpm") != std::string::npos || lo.find("tach") != std::string::npos)) {
      rt.set_node_text(int(i), rpm_s);
    } else if (!gear_s.empty() && lo.find("gear") != std::string::npos) {
      rt.set_node_text(int(i), gear_s);
    } else if (lo.find("dirty") != std::string::npos) {
      rt.set_node_text(int(i), dirty_lap ? "[!]" : "");
    } else if (!lap_s.empty() && lo.find("lap") != std::string::npos) {
      rt.set_node_text(int(i), lap_s);
    } else if (!pos_s.empty() && (lo.find("pos") != std::string::npos || lo.find("place") != std::string::npos ||
                                  lo.find("rank") != std::string::npos)) {
      rt.set_node_text(int(i), pos_s);
    } else if (!car_s.empty() && (lo.find("carname") != std::string::npos || lo.find("car_name") != std::string::npos ||
                                  lo.find("vehicle") != std::string::npos)) {
      rt.set_node_text(int(i), car_s);
    } else if (!track_s.empty() &&
               (lo.find("track") != std::string::npos || lo.find("circuit") != std::string::npos ||
                lo.find("location") != std::string::npos)) {
      rt.set_node_text(int(i), track_s);
    } else if (!radio_s.empty() && (lo.find("radio") != std::string::npos || lo.find("station") != std::string::npos ||
                                    lo.find("music") != std::string::npos)) {
      rt.set_node_text(int(i), radio_s);
    } else if (!credits_s.empty() &&
               (lo.find("credit") != std::string::npos || lo.find("_cr") != std::string::npos)) {
      rt.set_node_text(int(i), credits_s);
    } else if (!xp_s.empty() && (lo.find("_xp") != std::string::npos || lo == "xp" ||
                                 lo.find("driverxp") != std::string::npos)) {
      rt.set_node_text(int(i), xp_s);
    } else if (!level_s.empty() && (lo.find("level") != std::string::npos || lo.find("lvl") != std::string::npos)) {
      rt.set_node_text(int(i), level_s);
    } else if (!career_s.empty() &&
               (lo.find("career") != std::string::npos || lo.find("status") != std::string::npos)) {
      rt.set_node_text(int(i), career_s);
    }
  }
}

int score_scene_for_screen(std::string_view stem, std::string_view game_id, MultiGameUiScreen screen) {
  const std::string lo = lower_ascii(stem);
  const std::string leaf = lower_ascii(basename_of(stem));
  const bool is_fh2 = (game_id == "fh2");

  int score = 0;
  auto match_any = [&](std::initializer_list<std::pair<const char*, int>> pats) {
    for (const auto& [pat, w] : pats) {
      if (leaf.find(pat) != std::string::npos) {
        score = std::max(score, w + 20);
      } else if (lo.find(pat) != std::string::npos) {
        score = std::max(score, w);
      }
    }
  };

  switch (screen) {
    case MultiGameUiScreen::kHud:
      if (lo.find("replay") != std::string::npos || lo.find("split") != std::string::npos ||
          lo.find("demo") != std::string::npos || lo.find("trial") != std::string::npos) {
        return 0;
      }
      match_any({{"947_hud", 145},
                 {"hud_driving", 130},
                 {"driving_hud", 130},
                 {"racehud", 120},
                 {"ingamehud", 120},
                 {"hud_main", 120},
                 {"h_hud", 115},
                 {"_hud", 110},
                 {"hud", 90}});
      break;
    case MultiGameUiScreen::kPause:
      match_any({{"pausemenu", 125}, {"pause_menu", 125}, {"h_pause", 115}, {"pause", 95}});
      break;
    case MultiGameUiScreen::kMapOrSeason:
      if (is_fh2) {
        match_any({{"worldmap", 125},
                   {"world_map", 125},
                   {"horizonmap", 120},
                   {"h_map", 115},
                   {"roadtrip", 110},
                   {"road_trip", 110},
                   {"map", 90}});
      } else {
        match_any({{"c_cal_main", 140},
                   {"_cal_main", 135},
                   {"seasonplay", 130},
                   {"season_play", 130},
                   {"calendar", 120},
                   {"_cal_", 115},
                   {"season", 115},
                   {"careerhub", 115},
                   {"career", 105},
                   {"eventlist", 105},
                   {"event_list", 105},
                   {"mainmenu", 95},
                   {"main_menu", 95}});
      }
      break;
    case MultiGameUiScreen::kPreRace:
      if (is_fh2) {
        match_any({{"prerace", 125},
                   {"pre_race", 125},
                   {"eventticket", 120},
                   {"event_ticket", 120},
                   {"eventselect", 110},
                   {"event", 90}});
      } else {
        match_any({{"ini_prerace", 140},
                   {"prerace", 130},
                   {"pre_race", 130},
                   {"starting_grid", 125},
                   {"startinggrid", 125},
                   {"racegrid", 115},
                   {"lobby", 110},
                   {"grid", 90}});
      }
      break;
    case MultiGameUiScreen::kPostRace:
      match_any({{"924_post_race", 140},
                 {"postrace", 125},
                 {"post_race", 125},
                 {"results", 115},
                 {"result", 105},
                 {"leaderboard", 100},
                 {"podium", 95}});
      break;
  }

  if (score <= 0) return 0;

  // Prefer primary screens over tiny helper popups, debug scenes, or minimap widgets.
  if (lo.find("debug") != std::string::npos || lo.find("test") != std::string::npos) score -= 45;
  if (lo.find("popup") != std::string::npos || lo.find("dialog") != std::string::npos) score -= 25;
  if (lo.find("tooltip") != std::string::npos || lo.find("icon") != std::string::npos) score -= 25;
  if (screen == MultiGameUiScreen::kMapOrSeason && lo.find("minimap") != std::string::npos) score -= 40;
  if (screen == MultiGameUiScreen::kHud && lo.find("mini") != std::string::npos) score -= 15;
  return std::max(1, score);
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

const shift::vfs::StreamingZipArchive* Ui4GpuBridge::get_cached_archive(const shift::vfs::VirtualFileSystem& vfs,
                                                                        std::string_view archive_vpath) {
  if (cached_vfs_ != &vfs) {
    archive_cache_.clear();
    cached_vfs_ = &vfs;
  }
  const std::string norm = shift::vfs::normalize_vpath(archive_vpath);
  if (norm.empty()) return nullptr;
  auto it = archive_cache_.find(norm);
  if (it != archive_cache_.end()) {
    return (it->second && it->second->is_open()) ? it->second.get() : nullptr;
  }
  auto arc = std::make_unique<shift::vfs::StreamingZipArchive>();
  (void)arc->open(vfs, norm, nullptr);
  shift::vfs::StreamingZipArchive* raw_ptr = arc.get();
  archive_cache_.emplace(norm, std::move(arc));
  return raw_ptr->is_open() ? raw_ptr : nullptr;
}

Ui4AtlasSlot Ui4GpuBridge::lookup_cached_slot(std::string_view archive_vpath, std::string_view tex_path) const {
  if (tex_path.empty()) return {};
  const std::string scoped = lower_ascii(archive_vpath) + "::" + lower_ascii(tex_path);
  if (auto it = slots_.find(scoped); it != slots_.end()) return it->second;
  const std::string bare = lower_ascii(tex_path);
  if (auto it = slots_.find(bare); it != slots_.end()) return it->second;
  return {};
}

Ui4AtlasSlot Ui4GpuBridge::resolve_texture(Renderer* renderer, const shift::vfs::VirtualFileSystem& vfs,
                                           std::string_view archive_vpath, std::string_view tex_path) {
  if (tex_path.empty()) return {};
  const std::string key = lower_ascii(archive_vpath) + "::" + lower_ascii(tex_path);
  if (auto it = slots_.find(key); it != slots_.end()) return it->second;
  const std::string bare = lower_ascii(tex_path);
  if (auto it = slots_.find(bare); it != slots_.end() && it->second.valid) return it->second;

  const std::string rel_orig = clean_texture_relpath(tex_path);
  const std::string rel_xds = replace_ext_xds(rel_orig);
  const std::string base_orig = basename_of(rel_orig);
  const std::string base_xds = replace_ext_xds(base_orig);

  // Deduplicated archive search order across per-title UI texture bundles.
  std::vector<std::string> archives;
  auto push_archive = [&](std::string_view avp) {
    const std::string norm = shift::vfs::normalize_vpath(avp);
    if (norm.empty()) return;
    if (std::find(archives.begin(), archives.end(), norm) == archives.end()) {
      archives.push_back(norm);
    }
  };
  push_archive(archive_vpath);
  push_archive("media/ui/textures/horizon.zip");
  push_archive("media/ui/textures.zip");
  push_archive("media/ui.zip");

  std::vector<uint8_t> raw;
  bool ok = false;
  for (const auto& avp : archives) {
    const auto* arc = get_cached_archive(vfs, avp);
    if (!arc) continue;
    std::string matched;
    if (!rel_orig.empty() && arc->has_member(rel_orig) && arc->read_member(rel_orig, raw, nullptr)) {
      ok = true;
    } else if (!rel_xds.empty() && arc->has_member(rel_xds) && arc->read_member(rel_xds, raw, nullptr)) {
      ok = true;
    } else if (!base_orig.empty() && arc->find_by_basename(base_orig, matched) &&
               arc->read_member(matched, raw, nullptr)) {
      ok = true;
    } else if (!base_xds.empty() && arc->find_by_basename(base_xds, matched) &&
               arc->read_member(matched, raw, nullptr)) {
      ok = true;
    }
    if (ok) break;
  }

  // Fallback to direct loose VFS paths (case-insensitive via shift_vfs).
  if (!ok) {
    ok = (!rel_orig.empty() && vfs.read_file(rel_orig, raw, nullptr)) ||
         (!rel_xds.empty() && vfs.read_file(rel_xds, raw, nullptr)) ||
         (!base_xds.empty() && vfs.read_file("media/ui/textures/" + base_xds, raw, nullptr)) ||
         (!base_xds.empty() && vfs.read_file("media/ui/" + base_xds, raw, nullptr));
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
  std::vector<std::array<float, 4>> clip_stack;

  auto resolve_or_lookup = [&](std::string_view path) -> Ui4AtlasSlot {
    if (path.empty()) return {};
    if (vfs) return resolve_texture(renderer, *vfs, archive_vpath, path);
    return lookup_cached_slot(archive_vpath, path);
  };

  for (const auto& cmd : cmds) {
    if (cmd.kind == shift::ui::UiDrawKind::kClipPush) {
      float cx0 = dst_x + cmd.bounds[0] * sx;
      float cy0 = dst_y + cmd.bounds[1] * sy;
      float cx1 = dst_x + cmd.bounds[2] * sx;
      float cy1 = dst_y + cmd.bounds[3] * sy;
      if (cx1 < cx0) std::swap(cx0, cx1);
      if (cy1 < cy0) std::swap(cy0, cy1);
      if (!clip_stack.empty()) {
        const auto& p = clip_stack.back();
        cx0 = std::max(cx0, p[0]);
        cy0 = std::max(cy0, p[1]);
        cx1 = std::min(cx1, p[2]);
        cy1 = std::min(cy1, p[3]);
      }
      clip_stack.push_back({cx0, cy0, cx1, cy1});
      continue;
    }
    if (cmd.kind == shift::ui::UiDrawKind::kClipPop) {
      if (!clip_stack.empty()) clip_stack.pop_back();
      continue;
    }

    const uint32_t col = pack_rgba_f(cmd.color);
    if ((col >> 24) == 0) continue;

    float x0 = dst_x + cmd.bounds[0] * sx;
    float y0 = dst_y + cmd.bounds[1] * sy;
    float x1 = dst_x + cmd.bounds[2] * sx;
    float y1 = dst_y + cmd.bounds[3] * sy;
    if (x1 < x0) std::swap(x0, x1);
    if (y1 < y0) std::swap(y0, y1);
    if (x1 <= x0 + 0.5f || y1 <= y0 + 0.5f) continue;

    // Clamp to active clip rect (culling elements strictly outside the clip region).
    float nx0 = x0, ny0 = y0, nx1 = x1, ny1 = y1;
    if (!clip_stack.empty()) {
      const auto& cr = clip_stack.back();
      if (cr[2] <= cr[0] + 0.5f || cr[3] <= cr[1] + 0.5f) continue;
      nx0 = std::max(x0, cr[0]);
      ny0 = std::max(y0, cr[1]);
      nx1 = std::min(x1, cr[2]);
      ny1 = std::min(y1, cr[3]);
      if (nx1 <= nx0 + 0.5f || ny1 <= ny0 + 0.5f) continue;
    }

    auto clip_uv = [&](const std::array<float, 4>& uv) -> std::array<float, 4> {
      const float inv_w = 1.0f / std::max(1e-4f, x1 - x0);
      const float inv_h = 1.0f / std::max(1e-4f, y1 - y0);
      const float tx0 = std::clamp((nx0 - x0) * inv_w, 0.0f, 1.0f);
      const float tx1 = std::clamp((nx1 - x0) * inv_w, 0.0f, 1.0f);
      const float ty0 = std::clamp((ny0 - y0) * inv_h, 0.0f, 1.0f);
      const float ty1 = std::clamp((ny1 - y0) * inv_h, 0.0f, 1.0f);
      return {
          uv[0] + (uv[2] - uv[0]) * tx0,
          uv[1] + (uv[3] - uv[1]) * ty0,
          uv[0] + (uv[2] - uv[0]) * tx1,
          uv[1] + (uv[3] - uv[1]) * ty1,
      };
    };

    const uint32_t flags = (cmd.blend == shift::ui::UiBlendMode::kAdditive) ? ui::kUiFlagAdditive : 0u;

    if (cmd.kind == shift::ui::UiDrawKind::kQuad) {
      // Detect rotated / tilted quad from projected corners (TL, TR, BR, BL).
      bool is_rotated = false;
      float q_cx = 0.5f * (nx0 + nx1);
      float q_cy = 0.5f * (ny0 + ny1);
      float q_hw = 0.5f * (nx1 - nx0);
      float q_hh = 0.5f * (ny1 - ny0);
      float q_angle = 0.0f;
      {
        std::array<std::array<float, 2>, 4> qc{};
        for (size_t c = 0; c < 4; ++c) {
          qc[c] = {dst_x + cmd.quad_corners[c][0] * sx, dst_y + cmd.quad_corners[c][1] * sy};
        }
        const float ex = qc[1][0] - qc[0][0];
        const float ey = qc[1][1] - qc[0][1];
        const float fx = qc[3][0] - qc[0][0];
        const float fy = qc[3][1] - qc[0][1];
        const float w_edge = std::hypot(ex, ey);
        const float h_edge = std::hypot(fx, fy);
        if (w_edge > 0.5f && h_edge > 0.5f) {
          const float ang = std::atan2(ey, ex);
          if (std::fabs(ang) > 1e-3f) {
            is_rotated = true;
            q_cx = 0.25f * (qc[0][0] + qc[1][0] + qc[2][0] + qc[3][0]);
            q_cy = 0.25f * (qc[0][1] + qc[1][1] + qc[2][1] + qc[3][1]);
            q_hw = 0.5f * w_edge;
            q_hh = 0.5f * h_edge;
            q_angle = ang;
          }
        }
      }

      const Ui4AtlasSlot slot0 = resolve_or_lookup(cmd.tex0_path);
      if (slot0.valid) {
        if (!cmd.mask_path.empty()) {
          const Ui4AtlasSlot slot1 = resolve_or_lookup(cmd.mask_path);
          if (slot1.valid) {
            uint32_t mflags = flags;
            if (cmd.border_transparent) mflags |= ui::kMaskBorderTransparent;
            if (cmd.repeat_uv) mflags |= ui::kMaskRepeat;
            const std::array<float, 4> uv0_xf{cmd.uv_scale[0], cmd.uv_scale[1], cmd.uv_offset[0], cmd.uv_offset[1]};
            if (is_rotated) {
              out_list.image_masked_rotated(q_cx, q_cy, q_hw, q_hh, q_angle, slot0.uv, slot1.uv, col, uv0_xf, mflags);
            } else {
              out_list.image_masked(nx0, ny0, nx1, ny1, clip_uv(slot0.uv), clip_uv(slot1.uv), col, uv0_xf, mflags);
            }
            continue;
          }
        }
        if (is_rotated) {
          out_list.image_rotated(q_cx, q_cy, q_hw, q_hh, q_angle, slot0.uv, col, flags);
        } else {
          out_list.image(nx0, ny0, nx1, ny1, clip_uv(slot0.uv), col, 0.0f, flags);
        }
        continue;
      }

      // If the sprite explicitly requested a texture that could not be resolved, skip it rather than
      // drawing an opaque solid-colour placeholder box over gameplay.
      if (!cmd.tex0_path.empty()) {
        continue;
      }

      if (is_rotated) {
        out_list.turn(q_cx, q_cy, q_angle);
        out_list.rect(q_cx - q_hw, q_cy - q_hh, q_cx + q_hw, q_cy + q_hh, col);
        out_list.unturn();
      } else {
        out_list.rect(nx0, ny0, nx1, ny1, col);
      }
    } else if (cmd.kind == shift::ui::UiDrawKind::kPolygon) {
      // Only emit textured polygons (never draw debug wireframe outlines or opaque placeholder boxes).
      if (!cmd.tex0_path.empty()) {
        const Ui4AtlasSlot slot0 = resolve_or_lookup(cmd.tex0_path);
        if (slot0.valid) {
          out_list.image(nx0, ny0, nx1, ny1, clip_uv(slot0.uv), col, 0.0f, flags);
        }
      }
    } else if (cmd.kind == shift::ui::UiDrawKind::kText && !cmd.text.empty()) {
      ui::TextStyle ts{};
      ts.size = std::clamp(cmd.font_size * sy, 9.0f, 64.0f);
      ts.color = col;
      if (!cmd.font_name.empty()) {
        ts.font = ui::resolve_font_name(cmd.font_name);
      }
      ts.align = cmd.horz_align == 1 ? ui::Align::kCenter : (cmd.horz_align == 2 ? ui::Align::kRight : ui::Align::kLeft);
      const float tx = cmd.horz_align == 1 ? 0.5f * (nx0 + nx1) : (cmd.horz_align == 2 ? nx1 : nx0);
      const float measured_h = std::max(ts.size, ui::List::measure_height(cmd.text, ts));
      float ty = ny0;
      if (cmd.vert_align == 1) {
        ty = ny0 + 0.5f * ((ny1 - ny0) - measured_h);
      } else if (cmd.vert_align == 2) {
        ty = ny1 - measured_h;
      }

      if (cmd.has_shadow) {
        std::array<float, 4> scol = cmd.shadow_color;
        if (scol[3] <= 0.001f) {
          scol = {0.0f, 0.0f, 0.0f, 0.72f * cmd.color[3]};
        } else {
          scol[3] *= cmd.color[3];
        }
        const uint32_t shadow_rgba = pack_rgba_f(scol);
        if ((shadow_rgba >> 24) > 0) {
          const bool has_off = (std::fabs(cmd.shadow_offset[0]) > 1e-4f || std::fabs(cmd.shadow_offset[1]) > 1e-4f);
          const float ox = has_off ? (cmd.shadow_offset[0] * sx) : (1.5f * sx);
          const float oy = has_off ? (cmd.shadow_offset[1] * sy) : (1.5f * sy);
          ui::TextStyle ss = ts;
          ss.color = shadow_rgba;
          out_list.text(tx + ox, ty + oy, cmd.text, ss);
        }
      }
      out_list.text(tx, ty, cmd.text, ts);
    }
  }
}

// ---- MultiGameUi4Host (FH2-30/31, FM3-34/35) ----

MultiGameUiScreen parse_multi_game_ui_screen(std::string_view name) {
  const std::string lo = lower_ascii(name);
  if (lo == "pause" || lo == "pausemenu" || lo == "pause_menu") return MultiGameUiScreen::kPause;
  if (lo == "map" || lo == "worldmap" || lo == "world_map" || lo == "roadtrip" || lo == "road_trip" ||
      lo == "season" || lo == "seasonplay" || lo == "career" || lo == "calendar" || lo == "map_or_season") {
    return MultiGameUiScreen::kMapOrSeason;
  }
  if (lo == "prerace" || lo == "pre_race" || lo == "pre-race" || lo == "event" || lo == "lobby" || lo == "grid") {
    return MultiGameUiScreen::kPreRace;
  }
  if (lo == "postrace" || lo == "post_race" || lo == "post-race" || lo == "results" || lo == "result" ||
      lo == "leaderboard") {
    return MultiGameUiScreen::kPostRace;
  }
  return MultiGameUiScreen::kHud;
}

const char* multi_game_ui_screen_name(MultiGameUiScreen screen) {
  switch (screen) {
    case MultiGameUiScreen::kHud: return "hud";
    case MultiGameUiScreen::kPause: return "pause";
    case MultiGameUiScreen::kMapOrSeason: return "map_or_season";
    case MultiGameUiScreen::kPreRace: return "prerace";
    case MultiGameUiScreen::kPostRace: return "postrace";
  }
  return "hud";
}

bool MultiGameUi4Host::init(const shift::vfs::VirtualFileSystem& vfs, std::string_view game_id, std::string* error) {
  vfs_ = &vfs;
  game_id_ = lower_ascii(game_id);
  last_cmds_.clear();
  last_cmd_count_ = 0;
  for (auto& s : slots_) {
    s = ScreenSlot{};
  }

  struct SceneCandidate {
    std::string stem;
    std::string archive_vpath;
    std::string fbf_path;
    std::string bsg_path;
    std::string bgf_path;
    bool from_archive = true;
  };

  std::vector<SceneCandidate> candidates;
  shift::vfs::StreamingZipArchive ui_zip;
  const bool have_ui_zip = ui_zip.open(vfs, "media/ui.zip", nullptr);

  auto collect_from_paths = [&](const std::vector<std::string>& paths, const std::string& archive_vpath,
                                bool from_archive) {
    std::unordered_map<std::string, std::array<std::string, 3>> grouped;
    for (const auto& p : paths) {
      int kind = -1;
      if (ends_with_ci(p, ".fbf")) kind = 0;
      else if (ends_with_ci(p, ".bsg")) kind = 1;
      else if (ends_with_ci(p, ".bgf")) kind = 2;
      if (kind < 0) continue;
      const std::string stem_key = lower_ascii(p.substr(0, p.size() - 4));
      grouped[stem_key][size_t(kind)] = p;
    }
    for (auto& [stem_key, files] : grouped) {
      if (files[0].empty() || files[1].empty()) continue;
      SceneCandidate c{};
      c.stem = stem_key;
      c.archive_vpath = archive_vpath;
      c.fbf_path = std::move(files[0]);
      c.bsg_path = std::move(files[1]);
      c.bgf_path = std::move(files[2]);
      c.from_archive = from_archive;
      candidates.push_back(std::move(c));
    }
  };

  if (have_ui_zip) {
    collect_from_paths(ui_zip.list_members(), "media/ui.zip", true);
  }
  // Always also check loose media/ui/ fallback files.
  const auto loose_files = vfs.list_files("media/ui");
  if (!loose_files.empty()) {
    collect_from_paths(loose_files, {}, false);
  }

  if (candidates.empty()) {
    if (error) *error = "no Anark UI4 scenes found in media/ui.zip or media/ui/";
    return false;
  }

  auto try_load_candidate = [&](const SceneCandidate& cand, std::unique_ptr<shift::ui::AnarkUiRuntime>& out_rt,
                                size_t& out_cmds) -> bool {
    std::vector<uint8_t> fbf, bsg, bgf;
    bool ok = false;
    if (cand.from_archive && have_ui_zip) {
      ok = ui_zip.read_member(cand.fbf_path, fbf, nullptr) && ui_zip.read_member(cand.bsg_path, bsg, nullptr);
      if (ok && !cand.bgf_path.empty()) {
        (void)ui_zip.read_member(cand.bgf_path, bgf, nullptr);
      }
    } else {
      ok = vfs.read_file(cand.fbf_path, fbf, nullptr) && vfs.read_file(cand.bsg_path, bsg, nullptr);
      if (ok && !cand.bgf_path.empty()) {
        (void)vfs.read_file(cand.bgf_path, bgf, nullptr);
      }
    }
    if (!ok) return false;

    auto rt = std::make_unique<shift::ui::AnarkUiRuntime>();
    if (!rt->load_scene_bytes(cand.stem, fbf, bsg, bgf, nullptr)) {
      return false;
    }
    rt->step(1.0f / 60.0f);
    shift::ui::UiCanvasFrame probe_frame{};
    probe_frame.width = 1280.0f;
    probe_frame.height = 720.0f;
    std::vector<shift::ui::UiDrawCommand> probe_cmds;
    rt->emit_draw_list(probe_frame, probe_cmds);
    out_cmds = probe_cmds.size();
    out_rt = std::move(rt);
    return true;
  };

  std::unordered_set<std::string> used_stems;
  for (size_t s_idx = 0; s_idx < kScreenCount; ++s_idx) {
    const MultiGameUiScreen scr = static_cast<MultiGameUiScreen>(s_idx);
    std::vector<std::pair<int, size_t>> ranked;
    for (size_t ci = 0; ci < candidates.size(); ++ci) {
      const int sc = score_scene_for_screen(candidates[ci].stem, game_id_, scr);
      if (sc > 0) ranked.emplace_back(sc, ci);
    }
    std::sort(ranked.begin(), ranked.end(), [&](const auto& a, const auto& b) {
      if (a.first != b.first) return a.first > b.first;
      return candidates[a.second].stem < candidates[b.second].stem;
    });

    std::unique_ptr<shift::ui::AnarkUiRuntime> fallback_rt;
    size_t fallback_ci = size_t(-1);
    size_t tried = 0;
    constexpr size_t kMaxProbePerScreen = 10;

    // Prefer unused scene stems first, then allow reuse only if nothing else matched.
    for (int pass = 0; pass < 2 && !slots_[s_idx].loaded; ++pass) {
      for (const auto& [score_val, ci] : ranked) {
        (void)score_val;
        const bool already_used = used_stems.find(candidates[ci].stem) != used_stems.end();
        if (pass == 0 && already_used) continue;
        if (pass == 1 && !already_used) continue;
        if (tried >= kMaxProbePerScreen) break;
        ++tried;

        std::unique_ptr<shift::ui::AnarkUiRuntime> rt;
        size_t cmd_count = 0;
        if (!try_load_candidate(candidates[ci], rt, cmd_count)) continue;

        if (cmd_count > 0) {
          slots_[s_idx].loaded = true;
          slots_[s_idx].archive_vpath = candidates[ci].archive_vpath;
          slots_[s_idx].scene_stem = candidates[ci].stem;
          slots_[s_idx].runtime = std::move(rt);
          used_stems.insert(candidates[ci].stem);
          break;
        }
        if (!fallback_rt) {
          fallback_rt = std::move(rt);
          fallback_ci = ci;
        }
      }
    }

    if (!slots_[s_idx].loaded && fallback_rt && fallback_ci < candidates.size()) {
      slots_[s_idx].loaded = true;
      slots_[s_idx].archive_vpath = candidates[fallback_ci].archive_vpath;
      slots_[s_idx].scene_stem = candidates[fallback_ci].stem;
      slots_[s_idx].runtime = std::move(fallback_rt);
      used_stems.insert(candidates[fallback_ci].stem);
    }
  }

  if (loaded_scene_count() == 0) {
    if (error) *error = "failed to load any matching disc UI4 scenes for " + game_id_;
    return false;
  }
  return true;
}

bool MultiGameUi4Host::has_disc_scene(MultiGameUiScreen s) const {
  const size_t idx = size_t(s);
  return idx < kScreenCount && slots_[idx].loaded && slots_[idx].runtime != nullptr;
}

std::string MultiGameUi4Host::scene_name(MultiGameUiScreen s) const {
  const size_t idx = size_t(s);
  if (idx >= kScreenCount || !slots_[idx].loaded) return {};
  return slots_[idx].scene_stem;
}

std::string MultiGameUi4Host::active_scene_name() const { return scene_name(active_screen_); }

size_t MultiGameUi4Host::loaded_scene_count() const {
  size_t count = 0;
  for (const auto& s : slots_) {
    if (s.loaded && s.runtime != nullptr) ++count;
  }
  return count;
}

void MultiGameUi4Host::cycle_screen() {
  active_screen_ = static_cast<MultiGameUiScreen>((uint8_t(active_screen_) + 1u) % uint8_t(kScreenCount));
}

bool MultiGameUi4Host::render_active(Renderer* renderer, Ui4GpuBridge& bridge, const shift::ui::UiViewModel& vm,
                                     float dt, uint32_t fb_w, uint32_t fb_h, ui::List& out_ui) {
  last_cmds_.clear();
  last_cmd_count_ = 0;
  const size_t idx = size_t(active_screen_);
  if (idx >= kScreenCount || !slots_[idx].loaded || !slots_[idx].runtime) {
    return false;
  }

  auto& slot = slots_[idx];
  slot.runtime->bind_view_model(vm);
  apply_viewmodel_to_scene_nodes(*slot.runtime, vm);
  slot.runtime->step(std::clamp(dt, 0.0f, 0.1f));

  shift::ui::UiCanvasFrame frame{};
  frame.width = 1280.0f;
  frame.height = 720.0f;
  slot.runtime->emit_draw_list(frame, last_cmds_);
  last_cmd_count_ = last_cmds_.size();
  if (last_cmds_.empty()) {
    return false;
  }

  const float fw = float(std::max<uint32_t>(1u, fb_w));
  const float fh = float(std::max<uint32_t>(1u, fb_h));
  const float scale = std::min(fw / 1280.0f, fh / 720.0f);
  const float dst_w = 1280.0f * scale;
  const float dst_h = 720.0f * scale;
  const float dst_x = 0.5f * (fw - dst_w);
  const float dst_y = 0.5f * (fh - dst_h);

  bridge.emit_to_ui_list(renderer, vfs_, slot.archive_vpath, last_cmds_, 1280.0f, 720.0f, dst_x, dst_y, dst_w, dst_h,
                         out_ui);
  return true;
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
