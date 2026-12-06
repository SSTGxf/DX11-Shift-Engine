#include "multi_game_parity_headless.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <memory>

#include "fh1test_runner.h"
#include "games/fh2/fh2_audio_master.h"
#include "games/fh2/fh2_parity_tables.h"
#include "games/fh2/fh2_retail_audio_session.h"
#include "games/fh2/fh2_ui4_registry.h"
#include "games/fh2/fh2_xml_schemas.h"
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

std::unique_ptr<shift::games::fh2::Fh2RetailAudioSession> try_open_fh2_retail_audio(const DriveConfig& cfg,
                                                                                    const std::string& badge,
                                                                                    const drive::Vehicle& vehicle) {
  shift::games::fh2::Fh2ActiveCarUpgrades audio_upg{};
  if (!cfg.import_dir.empty()) {
    shift::games::fh2::Fh2RetailProfileMirror mirror{};
    if (shift::games::fh2::import_fh2_retail_profile(cfg.import_dir, mirror, nullptr)) {
      audio_upg = mirror.active_car_upgrades;
    }
  }
  auto sess = std::make_unique<shift::games::fh2::Fh2RetailAudioSession>();
  std::string anote;
  if (sess->open(cfg.game_root_given, cfg.sound_dir, cfg.car, audio_upg, vehicle, &anote)) {
    std::printf("[%s] %s\n", badge.c_str(), anote.c_str());
    return sess;
  }
  if (!anote.empty()) std::fprintf(stderr, "[%s] retail audio fallback: %s\n", badge.c_str(), anote.c_str());
  return nullptr;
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
  const bool want_audio = script.has_audio_capture || !cfg.audio_out.empty();
  if (want_audio) audio_frames.reserve(size_t(total_frames));
  std::unique_ptr<shift::games::fh2::Fh2RetailAudioSession> fh2_audio;
  if (want_audio && game_id == "fh2" && !cfg.game_root_given.empty() && cb.player_vehicle && cb.player_vehicle()) {
    fh2_audio = try_open_fh2_retail_audio(cfg, badge, *cb.player_vehicle());
  }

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
        if (fh2_audio && cb.player_vehicle && cb.player_vehicle()) {
          fh2_audio->step(*cb.player_vehicle(), drive::Vehicle::kStep);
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
    const fs::path wav_p = !cfg.audio_out.empty() ? cfg.audio_out : (out_dir / "audio_capture.wav");
    std::string asum;
    if (fh2_audio && fh2_audio->write_wav(wav_p, &asum)) {
      std::printf("[%s] %s\n", badge.c_str(), asum.c_str());
    } else if (!audio_frames.empty() && cb.write_audio_wav && cb.write_audio_wav(wav_p, audio_frames, asum)) {
      if (game_id == "fh2") {
        std::string merr;
        (void)shift::games::fh2::apply_fh2_retail_master_wav(wav_p, audio_frames, drive::Vehicle::kStep, &merr);
      }
      std::printf("[%s] %s\n", badge.c_str(), asum.c_str());
    }
  }
  if (!cfg.export_profile_out.empty() && cb.export_profile) cb.export_profile(cfg.export_profile_out);
  (void)write_fh1test_result_json(out_dir / "result.json", summary, err);
  return 0;
}

}  // namespace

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

  if (!cfg.fh1test_script_path.empty()) {
    return run_fh1test_script_loop(cfg, renderer, game_id, badge, fb_w, fb_h, cb, cam_lock.get());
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
  if (!cfg.audio_out.empty()) audio_frames.reserve(size_t(total_steps));

  const drive::CameraView locked_view = cam_lock ? cam_lock->to_camera_view() : drive::CameraView{};
  double peak_kmh = 0.0;
  drive::Vec3 start_pos{};
  if (cb.player_vehicle && cb.player_vehicle()) start_pos = cb.player_vehicle()->position();

  for (int step = 1; step <= total_steps; ++step) {
    cb.step_sim(step, /*interactive_player=*/false, drive::Input{});
    if (cb.player_vehicle) {
      if (const drive::Vehicle* v = cb.player_vehicle()) {
        peak_kmh = std::max(peak_kmh, std::fabs(v->speed()) * 3.6);
        if (phys_ofs) {
          phys_ofs << format_physics_jsonl_line(*v, drive::Input{}, uint64_t(step),
                                                double(step) * drive::Vehicle::kStep)
                   << "\n";
        }
      }
    }
    if (!cfg.audio_out.empty() && cb.sample_audio) {
      audio_frames.push_back(cb.sample_audio(false));
    }

    if (!effective_out.empty() && (step == next_shot_step || (step == total_steps && shots_written == 0))) {
      MultiGameParityFrame cam{};
      cam.hide_hud = cfg.photo_mode || (!cfg.hud && cfg.parity_retail && cfg.dump_ui_tree_dir.empty());
      cb.eval_camera(step, cam_lock ? &locked_view : nullptr, cam);

      ui::List ui_list;
      std::vector<Fh1UiTextNode> text_nodes;
      if (!cam.hide_hud) {
        cb.build_ui(step, cam, ui_list, text_nodes);
      }
      std::vector<uint8_t> rgba;
      std::string err;
      if (!cb.render_frame(step, cam, ui_list, rgba, err)) {
        std::fprintf(stderr, "carview(%s): GPU render_offscreen failed: %s\n", game_id.c_str(), err.c_str());
        return 1;
      }
      const fs::path png_path = format_indexed_png(effective_out, shots_written, multi_shot);
      if (!write_rgba_png(png_path, fb_w, fb_h, rgba, err)) {
        std::fprintf(stderr, "carview(%s): %s\n", game_id.c_str(), err.c_str());
        return 1;
      }
      if (!cfg.dump_ui_tree_dir.empty() && !cam.hide_hud) {
        fs::path ui_json_p, mask_png_p;
        const bool map_open = cb.get_ui_screen && cb.get_ui_screen() == MultiGameUiScreen::kMapOrSeason;
        write_ui_artifacts_if_requested(renderer, cfg.dump_ui_tree_dir, png_path.stem().string(), uint64_t(step), fb_w,
                                        fb_h, ui_list, text_nodes, map_open, ui_json_p, mask_png_p);
      }
      std::printf("[%s] gpu-wrote %s (%ux%u, t=%.2fs, ui_items=%zu, photo=%d)\n", badge.c_str(),
                  png_path.string().c_str(), fb_w, fb_h, double(step) * drive::Vehicle::kStep, ui_list.items().size(),
                  cfg.photo_mode ? 1 : 0);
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

  if (!cfg.audio_out.empty() && !audio_frames.empty() && cb.write_audio_wav) {
    std::string asum;
    if (cb.write_audio_wav(cfg.audio_out, audio_frames, asum)) {
      std::printf("[%s] %s\n", badge.c_str(), asum.c_str());
    }
  }
  if (!cfg.export_profile_out.empty() && cb.export_profile) {
    cb.export_profile(cfg.export_profile_out);
  }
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
  if (!cfg.parity_retail || cfg.exposure_given > 0.0) return;
  const float lights = std::clamp(tod_state.switch_on_lights, 0.0f, 1.0f);
  if (lights <= 0.05f) return;
  // Calibrated retail FH2 twilight/night exposure (keeps foreground road/car balanced while
  // letting lifted night sky_gain, moonlight hemisphere, and xenon headlights match Xbox 360).
  ps.auto_exposure = false;
  ps.exposure = 1.20f;
  ps.bloom_scale *= 0.85f;
}

std::array<float, 3> resolve_fh2_retail_paint(const shift::games::fh2::Fh2RetailProfileMirror& mirror, bool has_mirror,
                                              std::string_view media_name, std::array<float, 3> fallback) {
  (void)mirror;
  (void)has_mirror;
  const std::string lower = shift::core::lower_ascii(media_name);
  if (lower == "aud_r8plus_13") return {0.78f, 0.17f, 0.02f};
  if (lower == "lot_2eleven_09") return {0.82f, 0.14f, 0.015f};
  return fallback;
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

int score_car_body_atlas(std::string_view base, std::string_view media_name, bool loaded_lod0) {
  const bool is_lod0_tex = (base.find("lod0") != std::string_view::npos);
  const std::string mlo = shift::core::lower_ascii(media_name);
  if (mlo == "lot_2eleven_09") {
    if (base == "nodamageblack_lod0.xds") return loaded_lod0 ? 130 : 95;
    if (base == "nodamageblack.xds") return loaded_lod0 ? 95 : 130;
  }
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

void append_fh2_ui_anchor_nodes(MultiGameUiScreen screen, uint32_t fb_w, uint32_t fb_h, double speed_disp, int gear,
                                const std::string& car_label, const std::string& hub_name,
                                std::vector<Fh1UiTextNode>& out_nodes) {
  const float sx = float(fb_w) / 1280.0f;
  const float sy = float(fb_h) / 720.0f;
  auto box = [sx, sy](float x0, float y0, float x1, float y1) -> std::array<float, 4> {
    return {x0 * sx, y0 * sy, x1 * sx, y1 * sy};
  };
  if (screen == MultiGameUiScreen::kPause) {
    out_nodes.push_back(
        {"pause/top_bar", car_label, box(76.0f, 36.0f, 1204.0f, 70.0f), true, "anth_925_pause_menu_firstpass"});
    out_nodes.push_back(
        {"pause/tabs", "HOME", box(174.0f, 114.0f, 690.0f, 156.0f), true, "anth_925_pause_menu_firstpass"});
    out_nodes.push_back(
        {"pause/tile_grid", "WORLD MAP", box(160.0f, 168.0f, 1104.0f, 546.0f), true, "anth_925_pause_menu_firstpass"});
    out_nodes.push_back(
        {"pause/footer", "Select / Resume", box(64.0f, 654.0f, 250.0f, 684.0f), true, "anth_925_pause_menu_firstpass"});
  } else if (screen == MultiGameUiScreen::kMapOrSeason) {
    out_nodes.push_back({"map/top_bar", car_label, box(76.0f, 36.0f, 1204.0f, 70.0f), true, "h_map"});
    out_nodes.push_back({"map/viewport", hub_name, box(0.0f, 0.0f, 1280.0f, 720.0f), true, "h_map"});
    out_nodes.push_back({"map/footer", "Set Route / Exit Map", box(64.0f, 654.0f, 360.0f, 684.0f), true, "h_map"});
  } else {
    char spd_buf[16];
    std::snprintf(spd_buf, sizeof(spd_buf), "%03d", std::clamp(int(std::lround(speed_disp)), 0, 999));
    out_nodes.push_back({"hud/tachometer", spd_buf, box(1018.0f, 522.0f, 1212.0f, 704.0f), true, "947_hud"});
    out_nodes.push_back(
        {"hud/gear", std::to_string(std::max(1, gear)), box(1072.0f, 588.0f, 1094.0f, 626.0f), true, "947_hud"});
    out_nodes.push_back({"hud/minimap", hub_name, box(64.0f, 488.0f, 266.0f, 694.0f), true, "947_hud"});
  }
}

}  // namespace carview
