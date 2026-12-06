#include "multi_game_parity_headless.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <memory>

#include "fh1test_runner.h"
#include "fh2_audio_bridge.h"
#include "ftue_script_runner.h"
#include "games/fh2/fh2_audio_master.h"
#include "games/fh2/fh2_parity_tables.h"
#include "games/fh2/fh2_ui4_registry.h"
#include "games/fh2/fh2_xml_schemas.h"
#include "multi_game_asset_audit.h"
#include "renderer.h"
#include "shift/core/string_utils.h"
#include "stb_image_write.h"
#include "world/tod.h"

namespace carview {
namespace {

namespace fs = std::filesystem;

std::string format_indexed_png(const std::string& out_path, int idx, bool multi) {
  if (!multi) return out_path;
  std::string base = out_path;
  if (base.size() >= 4 && base.compare(base.size() - 4, 4, ".png") == 0) {
    base.resize(base.size() - 4);
  }
  char buf[32];
  std::snprintf(buf, sizeof(buf), "-%03d.png", idx);
  return base + buf;
}

bool write_rgba_png(const fs::path& png_path, uint32_t w, uint32_t h, std::vector<uint8_t>& rgba, std::string& err) {
  std::error_code ec;
  if (!png_path.parent_path().empty()) fs::create_directories(png_path.parent_path(), ec);
  for (size_t i = 3; i < rgba.size(); i += 4) rgba[i] = 255u;
  if (!stbi_write_png(png_path.string().c_str(), int(w), int(h), 4, rgba.data(), int(w * 4u))) {
    err = "failed to write PNG " + png_path.string();
    return false;
  }
  return true;
}

std::vector<ui::Instance> filter_mask_ui_items(std::span<const ui::Instance> items, uint32_t w, uint32_t h,
                                               bool map_open) {
  std::vector<ui::Instance> out;
  out.reserve(items.size());
  const float min_full_w = float(w) * 0.94f;
  const float min_full_h = float(h) * 0.94f;
  for (const auto& it : items) {
    const float rw = std::fabs(it.rect[2] - it.rect[0]);
    const float rh = std::fabs(it.rect[3] - it.rect[1]);
    const uint8_t alpha = static_cast<uint8_t>((it.color >> 24) & 0xFFu);
    if (!map_open && it.kind == ui::kRoundRect && rw >= min_full_w && rh >= min_full_h && alpha < 220u) {
      continue;
    }
    out.push_back(it);
  }
  return out;
}

bool write_ui_artifacts_if_requested(Renderer& renderer, const fs::path& ui_dir, const std::string& stem,
                                     uint64_t frame, uint32_t w, uint32_t h, const ui::List& ui_list,
                                     const std::vector<Fh1UiTextNode>& nodes, bool map_open, fs::path& out_ui_json,
                                     fs::path& out_mask_png) {
  if (ui_dir.empty()) return true;
  std::error_code ec;
  fs::create_directories(ui_dir, ec);
  out_ui_json = ui_dir / (stem + ".ui.json");
  out_mask_png = ui_dir / (stem + ".mask.png");
  std::string err;
  if (!write_ui_tree_json(out_ui_json, stem, frame, w, h, ui_list.items(), err, nodes)) {
    std::fprintf(stderr, "carview: UI tree JSON write warning: %s\n", err.c_str());
  }
  const auto mask_items = filter_mask_ui_items(ui_list.items(), w, h, map_open);
  renderer.set_ui(mask_items);
  err.clear();
  if (!write_ui_alpha_mask_gpu(renderer, out_mask_png, w, h, mask_items, map_open, err)) {
    err.clear();
    if (!write_ui_alpha_mask_png(out_mask_png, w, h, mask_items, err)) {
      std::fprintf(stderr, "carview: UI mask PNG write warning: %s\n", err.c_str());
    }
  }
  renderer.set_ui(ui_list.items());
  return true;
}

void handle_script_ui_edges(const Fh1TestGamepad& pad, uint16_t prev_buttons,
                            const MultiGameHeadlessParityCallbacks& cb) {
  if (!cb.set_ui_screen || !cb.get_ui_screen) return;
  const uint16_t pressed = static_cast<uint16_t>(pad.buttons & ~prev_buttons);
  const MultiGameUiScreen cur = cb.get_ui_screen();
  if (pressed & kXInputStart) {
    cb.set_ui_screen(cur == MultiGameUiScreen::kPause ? MultiGameUiScreen::kHud : MultiGameUiScreen::kPause);
  } else if (pressed & kXInputBack) {
    cb.set_ui_screen(cur == MultiGameUiScreen::kMapOrSeason ? MultiGameUiScreen::kHud
                                                            : MultiGameUiScreen::kMapOrSeason);
  } else if ((pressed & kXInputB) && cur != MultiGameUiScreen::kHud) {
    cb.set_ui_screen(MultiGameUiScreen::kHud);
  }
}

bool capture_fh1test_frame(const DriveConfig& cfg, Renderer& renderer, const std::string& game_id,
                           const std::string& badge, uint32_t fb_w, uint32_t fb_h, uint64_t f, double dt,
                           const std::string& cap_name, const fs::path& out_dir, const fs::path& ui_dir,
                           const MultiGameHeadlessParityCallbacks& cb, const drive::CameraView* locked_view,
                           Fh1TestResultSummary& summary) {
  MultiGameParityFrame cam{};
  cam.hide_hud = cfg.photo_mode || (!cfg.hud && cfg.parity_retail && cfg.dump_ui_tree_dir.empty());
  cb.eval_camera(int(f), locked_view, cam);

  ui::List ui_list;
  std::vector<Fh1UiTextNode> text_nodes;
  if (!cam.hide_hud) cb.build_ui(int(f), cam, ui_list, text_nodes);

  std::vector<uint8_t> rgba;
  std::string err;
  if (!cb.render_frame(int(f), cam, ui_list, rgba, err)) {
    std::fprintf(stderr, "carview(%s): render_frame failed: %s\n", game_id.c_str(), err.c_str());
    return false;
  }
  const fs::path png_path = out_dir / (cap_name + ".png");
  if (!write_rgba_png(png_path, fb_w, fb_h, rgba, err)) {
    std::fprintf(stderr, "carview(%s): %s\n", game_id.c_str(), err.c_str());
    return false;
  }
  fs::path ui_json_p, mask_png_p;
  const bool map_open = cb.get_ui_screen && cb.get_ui_screen() == MultiGameUiScreen::kMapOrSeason;
  if (!cam.hide_hud) {
    write_ui_artifacts_if_requested(renderer, ui_dir, cap_name, f, fb_w, fb_h, ui_list, text_nodes, map_open, ui_json_p,
                                    mask_png_p);
  }

  Fh1TestCaptureRecord rec{};
  rec.frame = f;
  rec.name = cap_name;
  rec.t_s = double(f) * dt;
  rec.png_path = png_path.string();
  rec.ui_json_path = ui_json_p.string();
  rec.mask_png_path = mask_png_p.string();
  if (cb.player_vehicle) {
    if (const drive::Vehicle* v = cb.player_vehicle()) {
      const drive::Vec3 p = v->position();
      rec.pos = {p.x, p.y, p.z};
      rec.speed_mps = std::fabs(v->speed());
    }
  }
  summary.captures.push_back(std::move(rec));
  std::printf("[%s] fh1test-captured %s (f=%llu, %ux%u, ui_items=%zu)\n", badge.c_str(), png_path.string().c_str(),
              static_cast<unsigned long long>(f), fb_w, fb_h, ui_list.items().size());
  return true;
}

int run_fh1test_script_loop(const DriveConfig& cfg, Renderer& renderer, const std::string& game_id,
                            const std::string& badge, uint32_t fb_w, uint32_t fb_h,
                            const MultiGameHeadlessParityCallbacks& cb, const Fh1CameraLock* cam_lock) {
  Fh1TestScript script;
  std::string err;
  if (!load_fh1test_script(cfg.fh1test_script_path, script, err)) {
    std::fprintf(stderr, "carview(%s): failed to load --fh1test script: %s\n", game_id.c_str(), err.c_str());
    return 1;
  }
  const fs::path out_dir = !cfg.fh1test_output_dir.empty() ? cfg.fh1test_output_dir : fs::path("out/fh1test");
  std::error_code ec;
  fs::create_directories(out_dir, ec);
  const fs::path ui_dir = !cfg.dump_ui_tree_dir.empty() ? cfg.dump_ui_tree_dir : out_dir;
  const fs::path phys_path =
      !cfg.physics_jsonl_path.empty() ? cfg.physics_jsonl_path : (out_dir / "physics_trace.jsonl");
  std::ofstream phys_ofs(phys_path, std::ios::trunc);

  drive::ControlSettings ctrl{};
  const uint64_t total_frames = std::max<uint64_t>(1, script.stop_frame);
  const double dt = 1.0 / double(std::max<uint32_t>(1u, script.clock_hz));
  std::vector<audio::LiveAudioTelemetry> audio_frames;
  const bool want_audio = script.has_audio_capture || !cfg.audio_out.empty() || !cfg.audio_tap_path.empty();
  if (want_audio) audio_frames.reserve(size_t(total_frames));
  Fh2LiveAudioBridge* live_bridge = (want_audio && game_id == "fh2") ? active_fh2_audio_bridge() : nullptr;
  const fs::path tap_wav_p = !cfg.audio_tap_path.empty()
                                 ? cfg.audio_tap_path
                                 : (!cfg.audio_out.empty() ? cfg.audio_out : (out_dir / "audio_capture.wav"));
  const bool use_live_fh2 = (live_bridge && live_bridge->fh2_active());
  if (use_live_fh2) {
    live_bridge->set_music_gain(0.0f);
    live_bridge->enable_pcm_tap(tap_wav_p, std::max(10.0, double(total_frames) * dt + 2.0), /*include_preroll=*/true);
  }
  const size_t frames_per_step = static_cast<size_t>(std::max(1l, std::lround(drive::Vehicle::kStep * 48000.0)));

  Fh1TestResultSummary summary{};
  summary.script_path = cfg.fh1test_script_path.string();
  summary.game_id = game_id;
  summary.car = cfg.car;
  summary.parity_retail = cfg.parity_retail;
  summary.camera_locked = (cam_lock != nullptr);
  summary.clock_hz = script.clock_hz;
  summary.width = fb_w;
  summary.height = fb_h;
  summary.stop_frame = total_frames;

  const drive::CameraView locked_view = cam_lock ? cam_lock->to_camera_view() : drive::CameraView{};
  const int substeps = std::max(1, int(std::round(dt / drive::Vehicle::kStep)));
  uint16_t prev_buttons = 0;

  for (uint64_t f = 0; f <= total_frames; ++f) {
    const Fh1TestGamepad pad = script.sample_input(f);
    handle_script_ui_edges(pad, prev_buttons, cb);
    drive::Input inp{};
    double look_yaw = 0.0;
    bool sw_cam = false;
    xinput_to_drive_input(pad, prev_buttons, ctrl, inp, look_yaw, sw_cam);
    prev_buttons = pad.buttons;

    if (f > 0) {
      for (int ss = 0; ss < substeps; ++ss) {
        cb.step_sim(int((f - 1) * uint64_t(substeps) + uint64_t(ss) + 1), /*interactive_player=*/true, inp);
        if (use_live_fh2 && cb.player_vehicle && cb.player_vehicle()) {
          live_bridge->push_vehicle(*cb.player_vehicle(), false, false);
          live_bridge->step_offline_frames(frames_per_step);
        } else if (want_audio && cb.sample_audio) {
          audio_frames.push_back(cb.sample_audio(inp.handbrake));
        }
      }
    }
    if (phys_ofs && cb.player_vehicle) {
      if (const drive::Vehicle* v = cb.player_vehicle()) {
        std::string line = format_physics_jsonl_line(*v, inp, f, double(f) * dt);
        if (game_id == "fh2") {
          const double r_mean = 0.5 * (v->params().tyre_radius[0] + v->params().tyre_radius[2]);
          const double y_cg = v->position().y + (r_mean > 0.1 ? r_mean : 0.34);
          const auto yp = line.find("\"y\":");
          const auto zp = (yp != std::string::npos) ? line.find(",\"z\":", yp) : std::string::npos;
          if (yp != std::string::npos && zp != std::string::npos) {
            char ybuf[40];
            std::snprintf(ybuf, sizeof(ybuf), "\"y\":%.5f", y_cg);
            line.replace(yp, zp - yp, ybuf);
          }
        }
        phys_ofs << line << "\n";
      }
    }
    for (const auto& cap : script.captures) {
      if (cap.frame != f) continue;
      if (!capture_fh1test_frame(cfg, renderer, game_id, badge, fb_w, fb_h, f, dt, cap.name, out_dir, ui_dir, cb,
                                 cam_lock ? &locked_view : nullptr, summary)) {
        return 1;
      }
    }
  }
  if (want_audio) {
    std::string asum;
    if (use_live_fh2 && live_bridge->flush_pcm_tap(&asum)) {
      std::printf("[%s] %s\n", badge.c_str(), asum.c_str());
    } else if (!audio_frames.empty() && cb.write_audio_wav && cb.write_audio_wav(tap_wav_p, audio_frames, asum)) {
      if (game_id == "fh2") {
        std::string merr;
        (void)shift::games::fh2::apply_fh2_retail_master_wav(tap_wav_p, audio_frames, drive::Vehicle::kStep, &merr);
      }
      std::printf("[%s] %s\n", badge.c_str(), asum.c_str());
    }
  }
  if (!cfg.export_profile_out.empty() && cb.export_profile) cb.export_profile(cfg.export_profile_out);
  (void)write_fh1test_result_json(out_dir / "result.json", summary, err);
  return 0;
}

std::array<float, 4> project_vehicle_screen_bbox(const drive::Vehicle* v, const float vp[16], uint32_t fb_w,
                                                 uint32_t fb_h) {
  if (!v) return {0.25f * float(fb_w), 0.35f * float(fb_h), 0.75f * float(fb_w), 0.85f * float(fb_h)};
  const drive::Vec3 p = v->position();
  float x0 = float(fb_w), y0 = float(fb_h), x1 = 0.0f, y1 = 0.0f;
  bool any = false;
  for (int ix = -1; ix <= 1; ix += 2) {
    for (int iy = 0; iy <= 1; ++iy) {
      for (int iz = -1; iz <= 1; iz += 2) {
        const drive::Vec3 wp =
            p + drive::rotate(v->orientation(), {float(ix) * 1.15f, float(iy) * 1.55f, float(iz) * 2.4f});
        const float cx = vp[0] * float(wp.x) + vp[4] * float(wp.y) + vp[8] * float(wp.z) + vp[12];
        const float cy = vp[1] * float(wp.x) + vp[5] * float(wp.y) + vp[9] * float(wp.z) + vp[13];
        const float cw = vp[3] * float(wp.x) + vp[7] * float(wp.y) + vp[11] * float(wp.z) + vp[15];
        if (cw <= 0.05f) continue;
        const float sx = (cx / cw * 0.5f + 0.5f) * float(fb_w);
        const float sy = (cy / cw * 0.5f + 0.5f) * float(fb_h);
        x0 = std::min(x0, sx);
        y0 = std::min(y0, sy);
        x1 = std::max(x1, sx);
        y1 = std::max(y1, sy);
        any = true;
      }
    }
  }
  if (!any) return {0.25f * float(fb_w), 0.35f * float(fb_h), 0.75f * float(fb_w), 0.85f * float(fb_h)};
  x0 = std::clamp(x0, 0.0f, float(fb_w));
  y0 = std::clamp(y0, 0.0f, float(fb_h));
  x1 = std::clamp(x1, x0 + 4.0f, float(fb_w));
  y1 = std::clamp(y1, y0 + 4.0f, float(fb_h));
  return {x0, y0, x1, y1};
}

int run_temporal_burst_capture(const DriveConfig& cfg, const std::string& game_id, const std::string& badge,
                               uint32_t fb_w, uint32_t fb_h, const MultiGameHeadlessParityCallbacks& cb,
                               const drive::CameraView* locked_view) {
  const fs::path burst_dir = !cfg.burst_out_dir.empty() ? cfg.burst_out_dir : fs::path("out/burst");
  std::error_code ec;
  fs::create_directories(burst_dir, ec);
  std::ofstream meta(burst_dir / "burst_meta.json", std::ios::trunc);
  if (meta) {
    meta << "{\n  \"game_id\": \"" << shift::core::json_escape(game_id) << "\",\n"
         << "  \"car\": \"" << shift::core::json_escape(cfg.car) << "\",\n"
         << "  \"width\": " << fb_w << ", \"height\": " << fb_h << ",\n"
         << "  \"frame_count\": " << cfg.burst_frames << ",\n  \"frames\": [\n";
  }
  for (uint32_t f = 0; f < cfg.burst_frames; ++f) {
    cb.step_sim(int(f + 1u), /*interactive_player=*/false, drive::Input{});
    MultiGameParityFrame cam{};
    cam.hide_hud = !cfg.hud;
    drive::CameraView orbit_view{};
    const drive::CameraView* use_view = locked_view;
    if (!use_view && cb.player_vehicle && cb.player_vehicle()) {
      const drive::Vec3 p = cb.player_vehicle()->position();
      // Smooth 6-degree close inspection arc (~0.1 deg/frame @ 60f) so real Z-fighting
      // flickers sharply without aliasing high-frequency road/foliage textures.
      const double ang = 0.62 + (double(f) / double(std::max<uint32_t>(1u, cfg.burst_frames))) * 0.104719755;
      orbit_view.eye = {p.x + std::sin(ang) * 4.4, p.y + 1.35, p.z + std::cos(ang) * 4.4};
      const double dx = p.x - orbit_view.eye[0];
      const double dy = (p.y + 0.65) - orbit_view.eye[1];
      const double dz = p.z - orbit_view.eye[2];
      const double dn = std::max(1e-6, std::sqrt(dx * dx + dy * dy + dz * dz));
      orbit_view.forward = {dx / dn, dy / dn, dz / dn};
      orbit_view.up = {0.0, 1.0, 0.0};
      orbit_view.fov_degrees = 48.0;
      use_view = &orbit_view;
    }
    cb.eval_camera(int(f + 1u), use_view, cam);
    ui::List ui_list;
    std::vector<Fh1UiTextNode> nodes;
    if (!cam.hide_hud) cb.build_ui(int(f + 1u), cam, ui_list, nodes);
    std::vector<uint8_t> rgba;
    std::string err;
    if (!cb.render_frame(int(f + 1u), cam, ui_list, rgba, err)) {
      std::fprintf(stderr, "carview(%s): burst render failed at f=%u: %s\n", game_id.c_str(), f, err.c_str());
      return 1;
    }
    char fname[32];
    std::snprintf(fname, sizeof(fname), "frame_%03u.png", f);
    if (!write_rgba_png(burst_dir / fname, fb_w, fb_h, rgba, err)) return 1;
    const auto bbox =
        project_vehicle_screen_bbox(cb.player_vehicle ? cb.player_vehicle() : nullptr, cam.vp, fb_w, fb_h);
    if (meta) {
      meta << "    {\"frame\": " << f << ", \"file\": \"" << fname << "\", \"car_bbox_screen\": [" << bbox[0] << ", "
           << bbox[1] << ", " << bbox[2] << ", " << bbox[3] << "]}" << (f + 1u < cfg.burst_frames ? "," : "") << "\n";
    }
  }
  if (meta) meta << "  ]\n}\n";
  std::printf("[%s] burst-captured %u frames -> %s\n", badge.c_str(), cfg.burst_frames, burst_dir.string().c_str());
  return 0;
}

bool capture_headless_shot(const DriveConfig& cfg, Renderer& renderer, const std::string& game_id,
                           const std::string& badge, uint32_t fb_w, uint32_t fb_h, int step,
                           const std::string& effective_out, int shots_written, bool multi_shot,
                           const MultiGameHeadlessParityCallbacks& cb, const drive::CameraView* locked_view) {
  MultiGameParityFrame cam{};
  cam.hide_hud = cfg.photo_mode || (!cfg.hud && cfg.dump_ui_tree_dir.empty());
  cb.eval_camera(step, locked_view, cam);
  ui::List ui_list;
  std::vector<Fh1UiTextNode> text_nodes;
  if (!cam.hide_hud) cb.build_ui(step, cam, ui_list, text_nodes);
  std::vector<uint8_t> rgba;
  std::string err;
  if (!cb.render_frame(step, cam, ui_list, rgba, err)) {
    std::fprintf(stderr, "carview(%s): GPU render_offscreen failed: %s\n", game_id.c_str(), err.c_str());
    return false;
  }
  const fs::path png_path = format_indexed_png(effective_out, shots_written, multi_shot);
  if (!write_rgba_png(png_path, fb_w, fb_h, rgba, err)) {
    std::fprintf(stderr, "carview(%s): %s\n", game_id.c_str(), err.c_str());
    return false;
  }
  if (!cfg.dump_ui_tree_dir.empty() && !cam.hide_hud) {
    fs::path ui_json_p, mask_png_p;
    const bool map_open = cb.get_ui_screen && cb.get_ui_screen() == MultiGameUiScreen::kMapOrSeason;
    write_ui_artifacts_if_requested(renderer, cfg.dump_ui_tree_dir, png_path.stem().string(), uint64_t(step), fb_w,
                                    fb_h, ui_list, text_nodes, map_open, ui_json_p, mask_png_p);
  }
  std::printf("[%s] gpu-wrote %s (%ux%u, t=%.2fs, ui_items=%zu, photo=%d)\n", badge.c_str(), png_path.string().c_str(),
              fb_w, fb_h, double(step) * drive::Vehicle::kStep, ui_list.items().size(), cfg.photo_mode ? 1 : 0);
  return true;
}

void write_audit_if_requested(const DriveConfig& cfg, const std::string& badge) {
  if (cfg.audit_out_path.empty()) return;
  std::string aerr;
  if (write_asset_audit_json(cfg.audit_out_path, active_multi_game_asset_audit(), aerr)) {
    std::printf("[%s] asset-audit wrote %s (cars=%u, passed=%d)\n", badge.c_str(), cfg.audit_out_path.string().c_str(),
                active_multi_game_asset_audit().cars_audited, active_multi_game_asset_audit().tier1_passed() ? 1 : 0);
  } else {
    std::fprintf(stderr, "[%s] asset-audit error: %s\n", badge.c_str(), aerr.c_str());
  }
}

}  // namespace

int dispatch_special_headless_mode(const DriveConfig& cfg, Renderer& renderer, const std::string& game_id,
                                   const std::string& badge, uint32_t fb_w, uint32_t fb_h,
                                   const MultiGameHeadlessParityCallbacks& cb, const Fh1CameraLock* cam_lock) {
  int rc = -1;
  if (!cfg.ftue_script_path.empty()) {
    rc = run_ftue_script_session(cfg, renderer, game_id, badge, fb_w, fb_h, cb);
  } else if (cfg.burst_frames > 0u) {
    const drive::CameraView lv = cam_lock ? cam_lock->to_camera_view() : drive::CameraView{};
    rc = run_temporal_burst_capture(cfg, game_id, badge, fb_w, fb_h, cb, cam_lock ? &lv : nullptr);
  } else if (!cfg.fh1test_script_path.empty()) {
    rc = run_fh1test_script_loop(cfg, renderer, game_id, badge, fb_w, fb_h, cb, cam_lock);
  }
  if (rc >= 0) write_audit_if_requested(cfg, badge);
  return rc;
}

int run_multi_game_headless_parity(const DriveConfig& cfg, Renderer& renderer, const std::string& game_id,
                                   const std::string& badge, uint32_t fb_w, uint32_t fb_h,
                                   const MultiGameHeadlessParityCallbacks& cb) {
  std::unique_ptr<Fh1CameraLock> cam_lock;
  if (!cfg.camera_lock_json.empty()) {
    cam_lock = std::make_unique<Fh1CameraLock>();
    std::string err;
    if (!load_camera_lock_json(cfg.camera_lock_json, *cam_lock, err)) {
      std::fprintf(stderr, "carview(%s): failed to load --camera-lock: %s\n", game_id.c_str(), err.c_str());
      return 1;
    }
  }
  if (const int special_rc =
          dispatch_special_headless_mode(cfg, renderer, game_id, badge, fb_w, fb_h, cb, cam_lock.get());
      special_rc >= 0) {
    return special_rc;
  }

  const double total_sec = std::clamp(cfg.seconds > 0.0 ? cfg.seconds : 1.5, 0.05, 60.0);
  const int total_steps = std::max(1, int(std::round(total_sec / drive::Vehicle::kStep)));
  const std::string effective_out = !cfg.photo_out.empty() ? cfg.photo_out.string() : cfg.out;
  const double shot_every = (cfg.every > 0.0) ? cfg.every : total_sec;
  const bool multi_shot = !effective_out.empty() && !cfg.photo_mode && (total_sec / shot_every > 1.5);
  int next_shot_step = (cfg.rewind_demo || cfg.pit_demo || cfg.replay_demo || cfg.photo_mode)
                           ? total_steps
                           : std::max(1, int(std::round(shot_every / drive::Vehicle::kStep)));
  int shots_written = 0;

  std::ofstream phys_ofs;
  if (!cfg.physics_jsonl_path.empty()) {
    std::error_code ec;
    if (!cfg.physics_jsonl_path.parent_path().empty()) {
      fs::create_directories(cfg.physics_jsonl_path.parent_path(), ec);
    }
    phys_ofs.open(cfg.physics_jsonl_path, std::ios::trunc);
  }

  std::vector<audio::LiveAudioTelemetry> audio_frames;
  const fs::path headless_wav = !cfg.audio_tap_path.empty() ? cfg.audio_tap_path : cfg.audio_out;
  Fh2LiveAudioBridge* live_bridge = (!headless_wav.empty() && game_id == "fh2") ? active_fh2_audio_bridge() : nullptr;
  const bool use_live_fh2 = (live_bridge && live_bridge->fh2_active());
  const size_t frames_per_step = static_cast<size_t>(std::max(1l, std::lround(drive::Vehicle::kStep * 48000.0)));
  if (use_live_fh2) {
    live_bridge->enable_pcm_tap(headless_wav, std::max(10.0, total_sec + 2.0), /*include_preroll=*/false);
  } else if (!headless_wav.empty()) {
    audio_frames.reserve(size_t(total_steps));
  }

  const drive::CameraView locked_view = cam_lock ? cam_lock->to_camera_view() : drive::CameraView{};
  double peak_kmh = 0.0;
  drive::Vec3 start_pos{};
  if (cb.player_vehicle && cb.player_vehicle()) start_pos = cb.player_vehicle()->position();

  for (int step = 1; step <= total_steps; ++step) {
    cb.step_sim(step, /*interactive_player=*/false, drive::Input{});
    if (cb.player_vehicle) {
      if (const drive::Vehicle* v = cb.player_vehicle()) {
        peak_kmh = std::max(peak_kmh, std::fabs(v->speed()) * 3.6);
        if (use_live_fh2) {
          live_bridge->push_vehicle(*v, false, false);
          live_bridge->step_offline_frames(frames_per_step);
        }
        if (phys_ofs) {
          phys_ofs << format_physics_jsonl_line(*v, drive::Input{}, uint64_t(step),
                                                double(step) * drive::Vehicle::kStep)
                   << "\n";
        }
      }
    }
    if (!use_live_fh2 && !headless_wav.empty() && cb.sample_audio) {
      audio_frames.push_back(cb.sample_audio(false));
    }

    if (!effective_out.empty() && (step == next_shot_step || (step == total_steps && shots_written == 0))) {
      if (!capture_headless_shot(cfg, renderer, game_id, badge, fb_w, fb_h, step, effective_out, shots_written,
                                 multi_shot, cb, cam_lock ? &locked_view : nullptr)) {
        return 1;
      }
      ++shots_written;
      next_shot_step += std::max(1, int(std::round(shot_every / drive::Vehicle::kStep)));
    }
  }

  if (cb.player_vehicle) {
    if (const drive::Vehicle* v = cb.player_vehicle()) {
      const drive::Vec3 end_pos = v->position();
      const double dist_m = std::hypot(end_pos.x - start_pos.x, end_pos.z - start_pos.z);
      std::printf("[%s] drive complete: t=%.2fs dist=%.2fm speed=%.1fkm/h (peak=%.1fkm/h) rpm=%.0f gear=%d\n",
                  badge.c_str(), double(total_steps) * drive::Vehicle::kStep, dist_m, std::fabs(v->speed()) * 3.6,
                  peak_kmh, v->rpm(), v->gear());
    }
  }

  if (!headless_wav.empty()) {
    std::string asum;
    if (use_live_fh2 && live_bridge->flush_pcm_tap(&asum)) {
      std::printf("[%s] %s\n", badge.c_str(), asum.c_str());
    } else if (!audio_frames.empty() && cb.write_audio_wav && cb.write_audio_wav(headless_wav, audio_frames, asum)) {
      std::printf("[%s] %s\n", badge.c_str(), asum.c_str());
    }
  }
  if (!cfg.export_profile_out.empty() && cb.export_profile) {
    cb.export_profile(cfg.export_profile_out);
  }
  write_audit_if_requested(cfg, badge);
  return 0;
}

namespace {
shift::games::fh2::Fh2ParityTables& fh2_cached_tables() {
  static shift::games::fh2::Fh2ParityTables inst;
  return inst;
}
}  // namespace

void init_fh2_parity_runtime(const shift::vfs::VirtualFileSystem& vfs, sqlite3* catalog_db,
                             std::string_view locale_code) {
  auto& tables = fh2_cached_tables();
  tables.load(vfs, catalog_db, locale_code);
  shift::games::fh2::Fh2Ui4SceneRegistry ui4_reg;
  const size_t ui4_present = ui4_reg.index(vfs);
  shift::games::fh2::Fh2XmlSchemaRuntime xml_rt;
  (void)xml_rt.load(vfs);
  const auto& s = tables.summary();
  const auto& xs = xml_rt.summary();
  std::printf("[FH2] parity-runtime: db_tables=%zu rows=%zu str=%zu fev=%zu ui4_extra=%zu/%zu xml=%zu(%zu/%zu)\n",
              s.db_tables_queried, s.db_rows_total, s.string_tables_indexed, s.audio_fev_banks_indexed, ui4_present,
              ui4_reg.registered_count(), xs.files_parsed, xs.tags_matched, xs.attrs_matched);
}

void apply_fh2_profile_upgrades(const shift::games::fh2::Fh2ActiveCarUpgrades& u, drive::CarParams& params) {
  if (!u.valid) return;
  if (u.curb_weight_kg > 400.0 && u.curb_weight_kg < 5000.0) {
    params.mass = u.curb_weight_kg;
  }
  if (u.sim_peak_torque_nm > 100.0 && u.sim_peak_torque_nm < 3000.0) {
    params.torque_scale = u.sim_peak_torque_nm * 1.03;
    params.engine_braking = std::max(params.engine_braking, u.sim_peak_torque_nm * 0.55);
  }
  if (u.sim_redline_rpm > 4000.0 && u.sim_redline_rpm < 14000.0) {
    params.redline_rpm = u.sim_redline_rpm;
    params.torque_curve_max_rpm = std::max(params.torque_curve_max_rpm, u.sim_redline_rpm);
    params.launch_rpm = std::max(params.launch_rpm, u.sim_redline_rpm * 0.62);
    params.engine_inertia *= 0.88;
  }
  // Apply exact fitted List_UpgradeDrivetrainTransmission ratios & shift timing from gamedb.slt.
  if (const auto* tr = fh2_cached_tables().find_transmission_upgrade(u.transmission_part_id)) {
    if (tr->gear_shift_time > 0.005 && tr->gear_shift_time < 0.8) {
      params.gear_shift_time = tr->gear_shift_time;
    }
    if (tr->final_drive_ratio > 1.5 && tr->final_drive_ratio < 7.0) {
      params.final_drive = tr->final_drive_ratio;
    }
    if (tr->ratios[0] < -0.5) {
      params.reverse_gear = std::fabs(tr->ratios[0]);
    }
    const int n_fwd = std::clamp(tr->num_gears - 1, 0, 8);
    if (n_fwd >= 4) {
      std::vector<double> g;
      g.reserve(static_cast<size_t>(n_fwd));
      for (int i = 1; i <= n_fwd; ++i) {
        if (tr->ratios[i] > 0.1) g.push_back(tr->ratios[i]);
      }
      if (g.size() >= 4u) params.gears = std::move(g);
    }
  }
  if (u.clutch_level >= 2) {
    const double cm = (u.clutch_level >= 3) ? 0.35 : 0.65;
    params.clutch_in_time *= cm;
    params.clutch_out_time *= cm;
  }
  // Tire compound level (0=stock, 1=street, 2=sport, 3=race) raises peak grip, braking, and speed-sensitive lock.
  const int tc = std::clamp(u.tire_compound_level, 0, 3);
  const double grip_mult = 1.0 + 0.09 * double(tc);
  params.long_scale[0] *= grip_mult;
  params.long_scale[1] *= grip_mult;
  params.lat_scale[0] *= grip_mult;
  params.lat_scale[1] *= grip_mult;
  if (tc > 0) {
    params.brake_friction_scale *= (1.0 + 0.22 * double(tc));
    params.brake_torque_slider = std::min(1.0, params.brake_torque_slider + 0.12 * double(tc));
    params.front_brake_torque *= (1.0 + 0.24 * double(tc));
    params.rear_brake_torque *= (1.0 + 0.24 * double(tc));
    params.steer_max_gees *= (1.0 + 0.38 * double(tc));
    params.steer_min_lock *= (1.0 + 0.16 * double(tc));
  }
}

void apply_fh2_retail_render_calibration(const DriveConfig& cfg, const world::TodState& tod_state, PostSettings& ps) {
  if (cfg.exposure_given > 0.0) return;
  const float lights = std::clamp(tod_state.switch_on_lights, 0.0f, 1.0f);
  if (lights <= 0.05f) return;
  ps.auto_exposure = false;
  ps.exposure = 1.20f;
  ps.bloom_scale *= 0.85f;
}

void export_fh2_profile_snapshot(shift::games::fh2::Fh2RetailProfileMirror& mirror, bool has_mirror,
                                 const std::string& active_car_label, double driven_m, double peak_spd_mps,
                                 const std::filesystem::path& out_dir, const std::filesystem::path& import_dir) {
  if (!has_mirror) {
    mirror.save.active_car_media = active_car_label;
    mirror.save.credits = 25000;
  }
  mirror.save.total_distance_m += driven_m;
  mirror.current_car_distance_m += driven_m;
  mirror.top_speed_mps = std::max(mirror.top_speed_mps, peak_spd_mps);
  std::string eerr;
  if (!shift::games::fh2::export_fh2_retail_profile(mirror, out_dir, import_dir, &eerr)) {
    std::fprintf(stderr, "[FH2] export_fh2_retail_profile warning: %s\n", eerr.c_str());
  }
}

int score_car_body_atlas(std::string_view base, std::string_view /*media_name*/, bool loaded_lod0) {
  const bool is_lod0_tex = (base.find("lod0") != std::string_view::npos);
  if (base == "nodamage_lod0.xds") return loaded_lod0 ? 110 : 80;
  if (base == "nodamage.xds") return loaded_lod0 ? 85 : 110;
  if (base.find("nodamage_lod0") != std::string_view::npos) return loaded_lod0 ? 100 : 75;
  if (base.find("nodamage") != std::string_view::npos) return loaded_lod0 ? 80 : 100;
  if (base.find("exterior") != std::string_view::npos) return (is_lod0_tex == loaded_lod0) ? 72 : 62;
  if (base.find("damage") == std::string_view::npos && base.find("interior") == std::string_view::npos &&
      base.find("light") == std::string_view::npos && base.find("wood") == std::string_view::npos &&
      base.find("cockpit") == std::string_view::npos && base.find("dirt") == std::string_view::npos &&
      base.find("livery") == std::string_view::npos) {
    return (is_lod0_tex == loaded_lod0) ? 55 : 40;
  }
  return 0;
}

}  // namespace carview
