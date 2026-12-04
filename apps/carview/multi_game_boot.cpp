#include "multi_game_boot.h"

#include <SDL3/SDL.h>
#include <stb_image_write.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "drive/vehicle.h"
#include "games/fh2/fh2_module.h"
#include "games/fm3/fm3_module.h"
#include "multi_game_gpu.h"
#include "race/racing_line_provider.h"
#include "renderer.h"
#include "rhi/rhi.h"
#include "shift/catalog/racing_catalog.h"
#include "shift/vfs/vfs.h"
#include "ui.h"
#include "ui4_gpu_bridge.h"
#include "world/material_profile.h"
#include "world/sky_lighting.h"
#include "world/world_backend.h"

namespace carview {
namespace {

namespace fs = std::filesystem;

std::string lower_ascii(std::string_view s) {
  std::string out(s);
  for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return out;
}

bool ends_with_ci(std::string_view s, std::string_view suffix) {
  if (s.size() < suffix.size()) return false;
  return lower_ascii(s.substr(s.size() - suffix.size())) == lower_ascii(suffix);
}

std::string format_out_png(const std::string& out_prefix, int shot_index, bool multi_shot) {
  if (!multi_shot) {
    return ends_with_ci(out_prefix, ".png") ? out_prefix : (out_prefix + ".png");
  }
  std::string stem = out_prefix;
  if (ends_with_ci(stem, ".png")) stem.resize(stem.size() - 4);
  char buf[32];
  std::snprintf(buf, sizeof(buf), "_%03d.png", shot_index);
  return stem + buf;
}

GpuCarPose make_gpu_car_pose(const drive::Vehicle& vehicle, const std::array<float, 3>& paint, size_t asset_index) {
  GpuCarPose pose{};
  pose.position = vehicle.position();
  pose.orientation = vehicle.orientation();
  pose.paint = paint;
  pose.asset_index = asset_index;
  const auto& wheels = vehicle.wheels();
  const auto& radii = vehicle.params().tyre_radius;
  for (size_t i = 0; i < 4; ++i) {
    pose.wheels[i].local_centre = {float(wheels[i].centre.x), float(wheels[i].centre.y), float(wheels[i].centre.z)};
    pose.wheels[i].steer_rad = float(wheels[i].steer);
    pose.wheels[i].spin_rad = float(wheels[i].spin);
    pose.wheels[i].radius = float(radii[i]);
    pose.wheels[i].right_side = (i == 1 || i == 3);
  }
  return pose;
}

void build_chase_camera(const drive::Vehicle& vehicle, uint32_t fb_w, uint32_t fb_h, float out_vp[16],
                        std::array<float, 3>& out_eye) {
  const drive::Vec3 pos = vehicle.position();
  const drive::Vec3 fwd = drive::rotate(vehicle.orientation(), {0.0, 0.0, 1.0});
  const drive::Vec3 right = drive::rotate(vehicle.orientation(), {1.0, 0.0, 0.0});
  out_eye = {
      float(pos.x - fwd.x * 5.6 + right.x * 1.35),
      float(pos.y + 2.15),
      float(pos.z - fwd.z * 5.6 + right.z * 1.35),
  };
  const std::array<float, 3> target{
      float(pos.x + fwd.x * 3.8),
      float(pos.y + 0.85),
      float(pos.z + fwd.z * 3.8),
  };
  const float aspect = fb_h > 0 ? float(fb_w) / float(fb_h) : (16.0f / 9.0f);
  build_vulkan_camera_vp(out_eye, target, 52.0f, aspect, 0.25f, 650.0f, out_vp);
}

void build_gpu_hud(Renderer& renderer, Ui4GpuBridge& ui_bridge, DigitalGaugeRttHost& gauge_host,
                   const drive::Vehicle& vehicle, std::string_view badge, std::string_view car_media,
                   std::string_view track_label, std::string_view gpu_label, uint32_t fb_w, uint32_t fb_h,
                   bool metric_units, ui::List& out_ui) {
  out_ui.clear();
  const bool is_fm3 = (badge == "FM3");
  const uint32_t accent = is_fm3 ? ui::rgba(220, 44, 40, 255) : ui::rgba(246, 152, 24, 255);

  // Top-left crisp title/track/GPU pill.
  const float pad = 14.0f;
  const float pill_w = std::min(float(fb_w) - 2.0f * pad, 440.0f);
  const float pill_h = 46.0f;
  out_ui.shadow(pad, pad, pad + pill_w, pad + pill_h, ui::rgba(0, 0, 0, 120), 6.0f, 10.0f);
  out_ui.rect(pad, pad, pad + pill_w, pad + pill_h, ui::rgba(14, 18, 25, 215), 6.0f);
  out_ui.rect(pad, pad, pad + 5.0f, pad + pill_h, accent, 2.0f);

  char line1[160];
  std::snprintf(line1, sizeof(line1), "%.*s  |  %.*s  |  %.*s", int(badge.size()), badge.data(), int(car_media.size()),
                car_media.data(), int(track_label.size()), track_label.data());
  ui::TextStyle st1{};
  st1.size = 13.5f;
  st1.color = ui::rgba(246, 248, 252, 255);
  out_ui.text(pad + 14.0f, pad + 7.0f, line1, st1);

  int grounded = 0;
  for (const auto& w : vehicle.wheels()) {
    if (w.contact) ++grounded;
  }
  char line2[160];
  std::snprintf(line2, sizeof(line2), "GPU: %.*s  |  WHEELS %d/4", int(gpu_label.size()), gpu_label.data(), grounded);
  ui::TextStyle st2{};
  st2.size = 10.5f;
  st2.color = ui::rgba(162, 180, 202, 235);
  out_ui.text(pad + 14.0f, pad + 26.0f, line2, st2);

  // Bottom-right live GPU DigitalGauge RTT card (ARCH-25 & UI-14).
  shift::ui::DigitalGaugeTelemetry tel{};
  tel.rpm = float(vehicle.rpm());
  tel.redline_rpm = float(vehicle.params().redline_rpm);
  tel.speed_kmh = float(std::fabs(vehicle.speed()) * 3.6);
  tel.metric_units = metric_units;
  tel.gear = vehicle.gear();
  tel.lap = 1;
  tel.total_laps = is_fm3 ? 3 : 1;
  tel.lap_time_s = float(vehicle.time());

  const float gw = std::clamp(float(fb_w) * 0.30f, 176.0f, 256.0f);
  const float gh = gw * 0.5f;
  gauge_host.append_hud_widget(&renderer, ui_bridge, tel, float(fb_w) - pad - gw, float(fb_h) - pad - gh, gw, gh,
                               out_ui);
}

}  // namespace

int run_multi_game_drive(const DriveConfig& cfg) {
  const bool is_fh2 = (cfg.game_id == "fh2");
  const bool is_fm3 = (cfg.game_id == "fm3");
  if (!is_fh2 && !is_fm3) {
    std::fprintf(stderr, "carview: unsupported multi-game id '%s'\n", cfg.game_id.c_str());
    return 2;
  }

  fs::path game_root = cfg.game_root_given;
  if (game_root.empty()) {
    const char* env_primary = is_fh2 ? std::getenv("SHIFT_FH2_ISO") : std::getenv("SHIFT_FM3_ROOT");
    const char* env_alt = is_fh2 ? std::getenv("SHIFT_FH2_ROOT") : nullptr;
    if (env_primary && *env_primary) game_root = env_primary;
    else if (env_alt && *env_alt) game_root = env_alt;
  }
  if (game_root.empty()) {
    std::fprintf(stderr, "carview: --game %s requires --game-dir <disc-dir-or-iso>\n", cfg.game_id.c_str());
    return 2;
  }

  shift::vfs::VirtualFileSystem vfs;
  std::string err;
  ft360::Forza360Layout layout;
  std::string default_car;
  const std::string badge = is_fm3 ? "FM3" : "FH2";
  const world::MaterialProfile mat_profile = world::material_profile_for_game(cfg.game_id);

  shift::games::fh2::Fh2GameModule fh2_mod;
  shift::games::fm3::Fm3GameModule fm3_mod;

  if (is_fh2) {
    layout = fh2_mod.layout();
    default_car = fh2_mod.default_car_media_name();
    if (!fh2_mod.mount_content(vfs, game_root, &cfg.resolved_state_paths.root, &err)) {
      std::fprintf(stderr, "carview(fh2): mount failed: %s\n", err.c_str());
      return 1;
    }
  } else {
    layout = fm3_mod.layout();
    default_car = fm3_mod.default_car_media_name();
    fs::path disc2_root;
    if (const char* env_d2 = std::getenv("SHIFT_FM3_DISC2"); env_d2 && *env_d2) disc2_root = env_d2;
    const fs::path* d2_ptr = disc2_root.empty() ? nullptr : &disc2_root;
    if (!fm3_mod.mount_content(vfs, game_root, d2_ptr, &cfg.resolved_state_paths.root, &err)) {
      std::fprintf(stderr, "carview(fm3): mount failed: %s\n", err.c_str());
      return 1;
    }
  }

  // 1. Open schema-adaptive SQLite catalog.
  shift::catalog::ForzaSqliteCatalog catalog;
  if (!catalog.load_from_vfs(vfs, layout, &err)) {
    std::fprintf(stderr, "carview(%s): catalog load failed: %s\n", cfg.game_id.c_str(), err.c_str());
    return 1;
  }
  std::printf("[%s] catalog: profile=%s tables=%zu cars=%zu tracks=%zu events=%zu\n", badge.c_str(),
              catalog.schema_info().detected_profile.c_str(), catalog.schema_info().table_count, catalog.cars().size(),
              catalog.tracks().size(), catalog.events().size());

  // 2. Open OpenWorldBackend (FH2 Anthem) or CircuitTrackBackend (FM3 Circuit) + MLP racing line.
  std::unique_ptr<world::IWorldBackend> backend;
  race::MlpCircuitData mlp;
  bool has_mlp = false;
  std::string track_label;

  if (is_fh2) {
    auto ow = std::make_unique<world::OpenWorldBackend>();
    if (!ow->open_from_vfs(vfs, fh2_mod.default_world_manifest(), 0.0, 0.0, 450.0, &err)) {
      std::fprintf(stderr, "carview(fh2): Anthem world load failed: %s\n", err.c_str());
      return 1;
    }
    track_label = "Anthem";
    backend = std::move(ow);
  } else {
    std::string track_name = "LagunaSeca";
    if (!cfg.world_dir.empty()) {
      track_name = cfg.world_dir.filename().string();
      if (track_name.empty()) track_name = cfg.world_dir.string();
    }
    auto ct = std::make_unique<world::CircuitTrackBackend>();
    const auto manifest = fm3_mod.circuit_manifest(track_name, "ribbon_00");
    if (!ct->open_from_vfs(vfs, manifest, /*max_rmb_models=*/96, &err)) {
      std::fprintf(stderr, "carview(fm3): circuit '%s' load failed: %s\n", track_name.c_str(), err.c_str());
      return 1;
    }
    track_label = track_name;

    std::vector<uint8_t> geo_bytes;
    const std::string geo_vp = "media/ai/tracks/" + lower_ascii(manifest.mlp_stem) + ".geo";
    if (vfs.read_file(geo_vp, geo_bytes, nullptr) && race::parse_mlp_geo(geo_bytes, mlp, nullptr)) {
      mlp.track_stem = manifest.mlp_stem;
      has_mlp = !mlp.line.points.empty();
      std::vector<uint8_t> seg_bytes, pit_bytes;
      if (vfs.read_file("media/ai/tracks/" + lower_ascii(manifest.mlp_stem) + ".seg", seg_bytes, nullptr)) {
        (void)race::parse_mlp_seg(seg_bytes, mlp.sectors, nullptr);
      }
      if (vfs.read_file("media/ai/tracks/" + lower_ascii(manifest.mlp_stem) + ".pit", pit_bytes, nullptr)) {
        (void)race::parse_mlp_pit(pit_bytes, mlp.pit_lane, nullptr);
      }
      std::printf("[FM3] mlp: stem=%s pts=%zu sectors=%zu pit_in=%zu len=%.1fm\n", mlp.track_stem.c_str(),
                  mlp.line.points.size(), mlp.sectors.size(), mlp.pit_lane.pit_in.size(),
                  race::centre_length(mlp.line));
    }
    backend = std::move(ct);
  }
  std::printf("[%s] world: %s\n", badge.c_str(), backend->summary().c_str());

  // 3. Instantiate pluggable ISkyLightingModel (ARCH-23).
  const auto sky_model = world::create_sky_lighting_model(cfg.game_id, &backend->lighting());
  const world::SkyLightingSample sky_sample = sky_model->evaluate(float(cfg.hour));
  std::printf("[%s] sky: %s (hour=%.1f)\n", badge.c_str(), std::string(sky_model->name()).c_str(), cfg.hour);

  // 4. Initialize real hardware GPU Renderer (Vulkan 1.3 / DX12) + MultiGameGpuHost + UI4 DigitalGauge host.
  const uint32_t fb_w = std::clamp(cfg.width, 320u, 3840u);
  const uint32_t fb_h = std::clamp(cfg.height, 180u, 2160u);

  SDL_Window* win = nullptr;
  if (!cfg.headless) {
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
      std::fprintf(stderr, "carview(%s): SDL_Init failed: %s\n", cfg.game_id.c_str(), SDL_GetError());
      return 1;
    }
    const std::string title = "Shift Engine [" + badge + "] — " + track_label;
    win = SDL_CreateWindow(title.c_str(), int(fb_w), int(fb_h),
                           SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if (!win) {
      std::fprintf(stderr, "carview(%s): SDL_CreateWindow failed: %s\n", cfg.game_id.c_str(), SDL_GetError());
      SDL_Quit();
      return 1;
    }
  }

  Renderer renderer;
  Renderer::Options ropts{};
  ropts.window = win;
  ropts.validation = cfg.validation;
  ropts.msaa = std::clamp(cfg.msaa, 1u, 4u);
  ropts.anisotropy = 4.0f;
  ropts.backface_cull = false;
  shift::rhi::BackendKind parsed_backend = shift::rhi::BackendKind::Auto;
  if (shift::rhi::try_parse_backend_kind(cfg.graphics_backend, parsed_backend)) {
    ropts.requested_backend = parsed_backend;
  }
  if (!renderer.init(ropts, err)) {
    std::fprintf(stderr, "carview(%s): GPU Renderer init failed: %s\n", cfg.game_id.c_str(), err.c_str());
    if (win) SDL_DestroyWindow(win);
    if (!cfg.headless) SDL_Quit();
    return 1;
  }
  std::printf("[%s] gpu: %s (%ux MSAA, backend=%s)\n", badge.c_str(), renderer.device_name().c_str(),
              renderer.samples(), renderer.active_backend_label().c_str());

  MultiGameGpuHost gpu_host(renderer);
  if (!gpu_host.init(err) || !gpu_host.upload_sky_dome(sky_sample, err)) {
    std::fprintf(stderr, "carview(%s): MultiGameGpuHost init failed: %s\n", cfg.game_id.c_str(), err.c_str());
    if (win) SDL_DestroyWindow(win);
    if (!cfg.headless) SDL_Quit();
    return 1;
  }

  size_t world_tris = 0, world_xds_used = 0;
  if (!gpu_host.upload_world(*backend, mat_profile, has_mlp ? &mlp : nullptr, vfs, world_tris, world_xds_used, err)) {
    std::fprintf(stderr, "carview(%s): world GPU upload failed: %s\n", cfg.game_id.c_str(), err.c_str());
    if (win) SDL_DestroyWindow(win);
    if (!cfg.headless) SDL_Quit();
    return 1;
  }
  std::printf("[%s] world-gpu: tris=%zu xds_tiles=%zu\n", badge.c_str(), world_tris, world_xds_used);

  LoadedCarStats car_stats{};
  size_t player_asset_idx = 0;
  if (!gpu_host.load_and_upload_car(vfs, catalog, cfg.car, default_car, mat_profile, car_stats, player_asset_idx,
                                    err)) {
    std::fprintf(stderr, "carview(%s): car GPU upload failed: %s\n", cfg.game_id.c_str(), err.c_str());
    if (win) SDL_DestroyWindow(win);
    if (!cfg.headless) SDL_Quit();
    return 1;
  }
  std::printf("[%s] car-gpu: media=%s member=%s fmt=v%u tex=%s(%ux%u,xds=%d) body_tris=%zu wheel_tris=%zu(real=%d) "
              "brake_tris=%zu(real=%d)\n",
              badge.c_str(), car_stats.media_name.c_str(), car_stats.carbin_member.c_str(), car_stats.format_version,
              car_stats.texture_member.empty() ? "fallback" : car_stats.texture_member.c_str(), car_stats.tex_width,
              car_stats.tex_height, car_stats.has_real_xds_texture ? 1 : 0, car_stats.body_triangles,
              car_stats.wheel_triangles, car_stats.has_real_wheel_mesh ? 1 : 0, car_stats.brake_triangles,
              car_stats.has_real_brake_mesh ? 1 : 0);

  // 5. Load real FM3 DigitalGauge UI4 scene into DigitalGaugeRttHost (ARCH-25 & UI-14).
  Ui4GpuBridge ui_bridge;
  DigitalGaugeRttHost gauge_host;
  std::string gauge_err;
  if (gauge_host.load_from_vfs(vfs, {}, &gauge_err)) {
    std::printf("[%s] ui4-gauge: loaded %s (%s)\n", badge.c_str(), gauge_host.archive_vpath().c_str(),
                gauge_host.scene_stem().c_str());
  }

  // 6. Resolve spawn pose on real BVH8 collision ground.
  double sx = 0.0, sy = 1.0, sz = 0.0, heading = 0.0;
  if (has_mlp && mlp.line.points.size() >= 6) {
    const auto& p0 = mlp.line.points[0];
    const auto& p1 = mlp.line.points[5];
    sx = double(p0.x);
    sz = double(p0.z);
    heading = std::atan2(double(p1.x - p0.x), double(p1.z - p0.z));
    double hit_y = 0.0;
    sy = backend->collision().sample_height(sx, sz, hit_y) ? hit_y : double(p0.y);
  } else {
    const auto& m = backend->manifest();
    sx = double(m.default_spawn[0]);
    sz = double(m.default_spawn[2]);
    heading = double(m.default_heading_rad);
    double hit_y = 0.0;
    if (backend->collision().sample_height(sx, sz, hit_y)) {
      sy = hit_y;
    } else if (backend->bounds().valid) {
      sx = 0.5 * double(backend->bounds().min_pt[0] + backend->bounds().max_pt[0]);
      sz = 0.5 * double(backend->bounds().min_pt[2] + backend->bounds().max_pt[2]);
      if (backend->collision().sample_height(sx, sz, hit_y)) sy = hit_y;
    }
  }

  // 7. Instantiate deterministic drive::Vehicle physics on real ground.
  drive::CarParams params{};
  const double wr = 0.33;
  params.wheel_centres = {drive::Vec3{-0.80, wr, 1.32}, drive::Vec3{0.80, wr, 1.32}, drive::Vec3{-0.82, wr, -1.28},
                          drive::Vec3{0.82, wr, -1.28}};
  params.tyre_radius = {wr, wr, wr, wr};
  params.centre_of_mass = {0.0, 0.48, 0.04};
  if (const auto* cat_car = catalog.find_car_by_media(car_stats.media_name)) {
    if (cat_car->curb_weight > 500.0 && cat_car->curb_weight < 5000.0) {
      params.mass = cat_car->curb_weight;
    }
  }
  drive::FlatGround fallback_ground(sy);
  const drive::Ground* ground = backend->collision().ground() ? backend->collision().ground() : &fallback_ground;

  drive::Vehicle vehicle(params);
  vehicle.reset(drive::Vec3{sx, sy + 0.18, sz}, heading);
  vehicle.settle_on_ground(*ground);

  const std::string gpu_label = renderer.device_name();
  ui::List ui_list;

  // Interactive Vulkan/DX12 GPU window loop.
  if (!cfg.headless) {
    bool running = true;
    uint32_t frames = 0;
    while (running) {
      SDL_Event ev;
      while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_EVENT_QUIT) running = false;
        if (ev.type == SDL_EVENT_KEY_DOWN && ev.key.scancode == SDL_SCANCODE_ESCAPE) running = false;
      }
      const bool* keys = SDL_GetKeyboardState(nullptr);
      drive::Input in{};
      if (keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP]) in.throttle = 1.0;
      if (keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN]) in.brake = 1.0;
      if (keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT]) in.steer -= 1.0;
      if (keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT]) in.steer += 1.0;
      if (keys[SDL_SCANCODE_SPACE]) in.handbrake = true;

      vehicle.step(in, *ground);
      vehicle.step(in, *ground);

      int ww = int(fb_w), wh = int(fb_h);
      SDL_GetWindowSizeInPixels(win, &ww, &wh);
      const uint32_t rw = uint32_t(std::max(1, ww));
      const uint32_t rh = uint32_t(std::max(1, wh));

      float vp[16];
      std::array<float, 3> eye{};
      build_chase_camera(vehicle, rw, rh, vp, eye);
      const GpuCarPose pose = make_gpu_car_pose(vehicle, mat_profile.default_hero_paint, player_asset_idx);
      gpu_host.set_frame_state(vp, eye, sky_sample, std::span<const GpuCarPose>(&pose, 1));

      build_gpu_hud(renderer, ui_bridge, gauge_host, vehicle, badge, car_stats.media_name, track_label, gpu_label, rw,
                    rh, cfg.metric_units, ui_list);
      renderer.set_ui(ui_list.items());

      FrameConstants dummy_fc{};
      if (!renderer.draw_frame(dummy_fc, err)) {
        std::fprintf(stderr, "carview(%s): draw_frame failed: %s\n", cfg.game_id.c_str(), err.c_str());
        break;
      }
      ++frames;
      if (cfg.window_frames_limit > 0 && frames >= cfg.window_frames_limit) running = false;
    }
    gpu_host.shutdown();
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
  }

  // Headless deterministic drive + GPU render_offscreen PNG captures.
  const double total_sec = std::clamp(cfg.seconds > 0.0 ? cfg.seconds : 1.5, 0.05, 60.0);
  const int total_steps = std::max(1, int(std::round(total_sec / drive::Vehicle::kStep)));
  const double shot_every = (cfg.every > 0.0) ? cfg.every : total_sec;
  const bool multi_shot = !cfg.out.empty() && (total_sec / shot_every > 1.5);
  int next_shot_step = std::max(1, int(std::round(shot_every / drive::Vehicle::kStep)));
  int shots_written = 0;

  const drive::Vec3 start_pos = vehicle.position();
  double peak_kmh = 0.0;

  for (int step = 1; step <= total_steps; ++step) {
    drive::Input in{};
    in.throttle = 0.85;
    if (has_mlp && mlp.line.points.size() >= 10) {
      const drive::Vec3 p = vehicle.position();
      size_t best_idx = 0;
      double best_d2 = 1e30;
      for (size_t i = 0; i < mlp.line.points.size(); ++i) {
        const double dx = double(mlp.line.points[i].x) - p.x;
        const double dz = double(mlp.line.points[i].z) - p.z;
        const double d2 = dx * dx + dz * dz;
        if (d2 < best_d2) {
          best_d2 = d2;
          best_idx = i;
        }
      }
      const auto& aim = mlp.line.points[(best_idx + 10) % mlp.line.points.size()];
      const drive::Vec3 fwd = drive::rotate(vehicle.orientation(), {0.0, 0.0, 1.0});
      const drive::Vec3 right = drive::rotate(vehicle.orientation(), {1.0, 0.0, 0.0});
      const double dx = double(aim.x) - p.x;
      const double dz = double(aim.z) - p.z;
      const double lat = dx * right.x + dz * right.z;
      const double lon = std::max(1.0, dx * fwd.x + dz * fwd.z);
      in.steer = std::clamp(std::atan2(lat, lon) * 1.4, -0.6, 0.6);
    }

    vehicle.step(in, *ground);
    peak_kmh = std::max(peak_kmh, std::fabs(vehicle.speed()) * 3.6);

    if (!cfg.out.empty() && (step == next_shot_step || (step == total_steps && shots_written == 0))) {
      float vp[16];
      std::array<float, 3> eye{};
      build_chase_camera(vehicle, fb_w, fb_h, vp, eye);
      const GpuCarPose pose = make_gpu_car_pose(vehicle, mat_profile.default_hero_paint, player_asset_idx);
      gpu_host.set_frame_state(vp, eye, sky_sample, std::span<const GpuCarPose>(&pose, 1));

      build_gpu_hud(renderer, ui_bridge, gauge_host, vehicle, badge, car_stats.media_name, track_label, gpu_label, fb_w,
                    fb_h, cfg.metric_units, ui_list);
      renderer.set_ui(ui_list.items());

      FrameConstants dummy_fc{};
      std::vector<uint8_t> rgba;
      if (!renderer.render_offscreen(dummy_fc, fb_w, fb_h, rgba, err)) {
        std::fprintf(stderr, "carview(%s): GPU render_offscreen failed: %s\n", cfg.game_id.c_str(), err.c_str());
        gpu_host.shutdown();
        return 1;
      }
      const std::string png_path = format_out_png(cfg.out, shots_written, multi_shot);
      if (!stbi_write_png(png_path.c_str(), int(fb_w), int(fb_h), 4, rgba.data(), int(fb_w * 4u))) {
        std::fprintf(stderr, "carview(%s): failed to write PNG %s\n", cfg.game_id.c_str(), png_path.c_str());
        gpu_host.shutdown();
        return 1;
      }
      std::printf("[%s] gpu-wrote %s (%ux%u, t=%.2fs, ui_shapes=%u, gauge_cmds=%zu)\n", badge.c_str(),
                  png_path.c_str(), fb_w, fb_h, double(step) * drive::Vehicle::kStep, renderer.last_ui_shape_count(),
                  gauge_host.last_draw_cmd_count());
      ++shots_written;
      next_shot_step += std::max(1, int(std::round(shot_every / drive::Vehicle::kStep)));
    }
  }

  const drive::Vec3 end_pos = vehicle.position();
  const double dist_m = std::hypot(end_pos.x - start_pos.x, end_pos.z - start_pos.z);
  int grounded = 0;
  for (const auto& w : vehicle.wheels()) {
    if (w.contact) ++grounded;
  }
  std::printf("[%s] drive complete: t=%.2fs dist=%.2fm speed=%.1fkm/h (peak=%.1fkm/h) rpm=%.0f gear=%d grounded=%d/4 "
              "pos=(%.2f,%.2f,%.2f)\n",
              badge.c_str(), double(total_steps) * drive::Vehicle::kStep, dist_m, std::fabs(vehicle.speed()) * 3.6,
              peak_kmh, vehicle.rpm(), vehicle.gear(), grounded, end_pos.x, end_pos.y, end_pos.z);

  gpu_host.shutdown();
  return 0;
}

}  // namespace carview
