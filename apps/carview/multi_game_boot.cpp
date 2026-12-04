#include "multi_game_boot.h"

#include <SDL3/SDL.h>
#include <stb_image_write.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "audio/multi_title_audio.h"
#include "drive/motorsport_sim.h"
#include "drive/vehicle.h"
#include "games/demo_arcade/demo_arcade_module.h"
#include "games/fh2/fh2_module.h"
#include "games/fh2/fh2_session.h"
#include "games/fm3/fm3_module.h"
#include "games/fm3/fm3_session.h"
#include "minimap_hud.h"
#include "multi_game_audio_host.h"
#include "multi_game_cameras.h"
#include "multi_game_controls.h"
#include "multi_game_gpu.h"
#include "multi_game_showroom.h"
#include "race/race_director.h"
#include "race/racing_line_provider.h"
#include "renderer.h"
#include "rhi/rhi.h"
#include "shift/catalog/racing_catalog.h"
#include "shift/vfs/vfs.h"
#include "telemetry_hud.h"
#include "ui.h"
#include "ui4_gpu_bridge.h"
#include "world/material_profile.h"
#include "world/sky_lighting.h"
#include "world/tod.h"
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
      float(pos.x - fwd.x * 6.2 + right.x * 1.45),
      float(pos.y + 2.35),
      float(pos.z - fwd.z * 6.2 + right.z * 1.45),
  };
  const std::array<float, 3> target{
      float(pos.x + fwd.x * 4.2),
      float(pos.y + 0.90),
      float(pos.z + fwd.z * 4.2),
  };
  const float aspect = fb_h > 0 ? float(fb_w) / float(fb_h) : (16.0f / 9.0f);
  build_vulkan_camera_vp(out_eye, target, 52.0f, aspect, 0.25f, 4500.0f, out_vp);
}

DriveCameraMode parse_camera_mode_arg(std::string_view s) {
  const std::string lo = lower_ascii(s);
  if (lo == "far" || lo == "farchase" || lo == "far_chase") return DriveCameraMode::kFarChase;
  if (lo == "hood" || lo == "bonnet") return DriveCameraMode::kHood;
  if (lo == "bumper") return DriveCameraMode::kBumper;
  if (lo == "cockpit" || lo == "interior" || lo == "dash") return DriveCameraMode::kCockpit;
  if (lo == "orbit" || lo == "free") return DriveCameraMode::kOrbit;
  return DriveCameraMode::kChase;
}

void build_gpu_hud(Renderer& renderer, Ui4GpuBridge& ui_bridge, DigitalGaugeRttHost& gauge_host,
                   MultiGameUi4Host* ui4_host, const shift::ui::UiViewModel& ui_vm, float dt_seconds,
                   const drive::Vehicle& vehicle, const drive::ConsumablesState& consumables,
                   const race::RacerProgress* player_prog, const race::IRacingLineProvider* minimap_line,
                   std::span<const MinimapCarMarker> minimap_cars, size_t total_cars, TelemetryPage tel_page,
                   std::string_view badge, std::string_view car_media, std::string_view track_label,
                   std::string_view gpu_label, std::string_view cam_label, std::string_view radio_label,
                   std::string_view vo_subtitle, std::string_view career_status, uint32_t fb_w, uint32_t fb_h,
                   bool metric_units, ui::List& out_ui) {
  out_ui.clear();
  const bool ui4_rendered =
      (ui4_host != nullptr) &&
      ui4_host->render_active(&renderer, ui_bridge, ui_vm, dt_seconds, fb_w, fb_h, out_ui);
  const MultiGameUiScreen active_screen = ui4_host ? ui4_host->active_screen() : MultiGameUiScreen::kHud;
  if (active_screen != MultiGameUiScreen::kHud && ui4_rendered) {
    return;
  }

  const bool is_fm3 = (badge == "FM3");
  const bool is_arcade = (badge == "ARC");
  const uint32_t accent = is_fm3      ? ui::rgba(220, 44, 40, 255)
                          : is_arcade ? ui::rgba(44, 206, 252, 255)
                                      : ui::rgba(246, 152, 24, 255);

  // Scale native HUD uniformly from logical 720p coordinates to physical pixels (clean on macOS 2x Retina & 4K).
  const float ui_scale = std::clamp(float(fb_h) / 720.0f, 1.0f, 3.0f);
  const float vw = float(fb_w) / ui_scale;
  const float vh = float(fb_h) / ui_scale;
  const size_t hud_start_idx = out_ui.items().size();

  // Top-left crisp title/track/GPU pill (dynamically sized so long GPU/camera labels never overflow).
  const float pad = 14.0f;
  char line1[160];
  std::snprintf(line1, sizeof(line1), "%.*s  |  %.*s  |  %.*s", int(badge.size()), badge.data(), int(car_media.size()),
                car_media.data(), int(track_label.size()), track_label.data());
  ui::TextStyle st1{};
  st1.size = 13.5f;
  st1.color = ui::rgba(246, 248, 252, 255);

  int grounded = 0;
  for (const auto& w : vehicle.wheels()) {
    if (w.contact) ++grounded;
  }
  char line2[200];
  std::snprintf(line2, sizeof(line2), "GPU: %.*s  |  CAM: %.*s  |  WHEELS %d/4", int(gpu_label.size()),
                gpu_label.data(), int(cam_label.size()), cam_label.data(), grounded);
  ui::TextStyle st2{};
  st2.size = 10.5f;
  st2.color = ui::rgba(162, 180, 202, 235);

  const float max_pill_w = std::max(320.0f, vw - 2.0f * pad - ((player_prog && total_cars > 1) ? 236.0f : 0.0f));
  const float needed_w = std::max(ui::List::measure(line1, st1), ui::List::measure(line2, st2)) + 28.0f;
  const float pill_w = std::clamp(needed_w, 420.0f, max_pill_w);
  const float pill_h = 46.0f;
  out_ui.shadow(pad, pad, pad + pill_w, pad + pill_h, ui::rgba(0, 0, 0, 120), 6.0f, 10.0f);
  out_ui.rect(pad, pad, pad + pill_w, pad + pill_h, ui::rgba(14, 18, 25, 218), 6.0f);
  out_ui.rect(pad, pad, pad + 5.0f, pad + pill_h, accent, 2.0f);
  out_ui.text(pad + 14.0f, pad + 7.0f, line1, st1);
  out_ui.text(pad + 14.0f, pad + 26.0f, line2, st2);

  // Career strip under top-left pill when active.
  if (!career_status.empty()) {
    const float cw = std::min(560.0f, vw - 2.0f * pad);
    const float cy = pad + pill_h + 6.0f;
    const float ch = 24.0f;
    out_ui.rect(pad, cy, pad + cw, cy + ch, ui::rgba(14, 18, 25, 198), 5.0f);
    out_ui.rect(pad, cy, pad + 4.0f, cy + ch, accent, 2.0f);
    ui::TextStyle cst{};
    cst.size = 10.0f;
    cst.color = ui::rgba(226, 236, 248, 240);
    out_ui.text(pad + 12.0f, cy + 5.0f, std::string(career_status), cst);
  }

  // Compact bottom-left radio / soundtrack & VO subtitle strip when active.
  const float audio_bar_h = radio_label.empty() ? 0.0f : 28.0f;
  if (!radio_label.empty()) {
    const float rw = std::min(360.0f, vw * 0.42f);
    const float ry = vh - pad - audio_bar_h;
    out_ui.rect(pad, ry, pad + rw, ry + audio_bar_h, ui::rgba(14, 18, 25, 200), 5.0f);
    out_ui.rect(pad, ry, pad + 4.0f, ry + audio_bar_h, accent, 2.0f);
    ui::TextStyle rst{};
    rst.size = 10.5f;
    rst.color = ui::rgba(220, 230, 244, 240);
    out_ui.text(pad + 12.0f, ry + 7.0f, std::string("AUDIO: ") + std::string(radio_label), rst);
  }
  if (!vo_subtitle.empty()) {
    const float sw = std::min(680.0f, vw - 40.0f);
    const float sx = 0.5f * (vw - sw);
    const float sy = vh - 82.0f;
    out_ui.rect(sx, sy, sx + sw, sy + 30.0f, ui::rgba(8, 10, 14, 210), 6.0f);
    ui::TextStyle vst{};
    vst.size = 12.0f;
    vst.color = ui::rgba(250, 245, 224, 255);
    out_ui.text(sx + 14.0f, sy + 7.0f, std::string(vo_subtitle), vst);
  }

  // Top-right Race Standings badge when racing a multi-car grid (ARCH-34).
  if (player_prog && total_cars > 1) {
    const float rw = 224.0f;
    const float rh = 46.0f;
    const float rx = vw - pad - rw;
    out_ui.shadow(rx, pad, rx + rw, pad + rh, ui::rgba(0, 0, 0, 120), 6.0f, 10.0f);
    out_ui.rect(rx, pad, rx + rw, pad + rh, ui::rgba(14, 18, 25, 218), 6.0f);
    out_ui.rect(rx + rw - 5.0f, pad, rx + rw, pad + rh, accent, 2.0f);
    char pbuf[64];
    std::snprintf(pbuf, sizeof(pbuf), "POS %u/%zu  LAP %u/3", player_prog->position, total_cars, player_prog->lap);
    ui::TextStyle pst{};
    pst.size = 13.0f;
    pst.color = ui::rgba(250, 250, 252, 255);
    out_ui.text(rx + 12.0f, pad + 8.0f, pbuf, pst);

    char tbuf[64];
    std::snprintf(tbuf, sizeof(tbuf), "TIME %.2FS%s", player_prog->current_lap_s, player_prog->dirty_lap ? " [!]" : "");
    ui::TextStyle tst{};
    tst.size = 10.0f;
    tst.color = player_prog->dirty_lap ? ui::rgba(248, 178, 36, 245) : ui::rgba(130, 216, 152, 240);
    out_ui.text(rx + 12.0f, pad + 27.0f, tbuf, tst);
  }

  // Left-side Circuit Minimap HUD (UI-16) when racing on an MLP/OWTM track line.
  if (minimap_line && minimap_line->lap_length_m() > 10.0) {
    const float mw = std::clamp(vw * 0.16f, 132.0f, 168.0f);
    const float mh = mw * 0.85f;
    const float mx = pad;
    const float my = pad + pill_h + (career_status.empty() ? 10.0f : 38.0f);
    draw_circuit_minimap(*minimap_line, minimap_cars, track_label, mx, my, mw, mh, out_ui);
  }

  // Bottom-left Live Multi-Page Motorsport Telemetry HUD (UI-15), stacked cleanly above AUDIO bar.
  if (tel_page != TelemetryPage::kOff) {
    const float tw = std::clamp(vw * 0.30f, 236.0f, 290.0f);
    const float th = 164.0f;
    const float ty = vh - pad - (audio_bar_h > 0.0f ? (audio_bar_h + 8.0f) : 0.0f) - th;
    draw_motorsport_telemetry_hud(tel_page, vehicle, consumables, pad, ty, tw, th, out_ui);
  }

  // Bottom-right live GPU DigitalGauge RTT card (ARCH-25 & UI-14).
  shift::ui::DigitalGaugeTelemetry tel{};
  tel.rpm = float(vehicle.rpm());
  tel.redline_rpm = float(vehicle.params().redline_rpm);
  tel.speed_kmh = float(std::fabs(vehicle.speed()) * 3.6);
  tel.metric_units = metric_units;
  tel.gear = vehicle.gear();
  tel.fuel_norm = float(consumables.fuel_fraction());
  tel.lap = player_prog ? int(player_prog->lap) : 1;
  tel.total_laps = (minimap_line != nullptr) ? 3 : 1;
  tel.lap_time_s = float(vehicle.time());

  const float gw = std::clamp(vw * 0.24f, 196.0f, 256.0f);
  const float gh = gw * 0.5f;
  gauge_host.append_hud_widget(&renderer, ui_bridge, tel, vw - pad - gw, vh - pad - gh, gw, gh, out_ui);
  out_ui.scale_from(hud_start_idx, ui_scale);
}

}  // namespace

int run_multi_game_drive(const DriveConfig& cfg, const shift::IGameModule& game_module) {
  const shift::GameDescriptor& desc = game_module.descriptor();
  const std::string& game_id = desc.id;
  const shift::FormatFamilyKind format_family = desc.format_family;
  const bool is_third_party = (format_family == shift::FormatFamilyKind::kThirdParty);
  const bool is_fh2 = (game_id == "fh2");
  const bool is_fm3 = (game_id == "fm3");
  if (!is_fh2 && !is_fm3 && !is_third_party) {
    std::fprintf(stderr, "carview: unsupported multi-game id '%s'\n", game_id.c_str());
    return 2;
  }

  fs::path game_root = cfg.game_root_given;
  if (!is_third_party && game_root.empty()) {
    const char* env_primary = is_fh2 ? std::getenv("SHIFT_FH2_ISO") : std::getenv("SHIFT_FM3_ROOT");
    const char* env_alt = is_fh2 ? std::getenv("SHIFT_FH2_ROOT") : nullptr;
    if (env_primary && *env_primary) game_root = env_primary;
    else if (env_alt && *env_alt) game_root = env_alt;
  }
  if (!is_third_party && game_root.empty()) {
    std::fprintf(stderr, "carview: --game %s requires --game-dir <disc-dir-or-iso>\n", game_id.c_str());
    return 2;
  }

  shift::vfs::VirtualFileSystem vfs;
  std::string err;
  ft360::Forza360Layout layout;
  const std::string badge = desc.short_name.empty() ? game_id : desc.short_name;
  const std::string default_car = game_module.default_car_media_name();
  const std::string default_world = game_module.default_world_name();
  const world::MaterialProfile mat_profile = world::material_profile_for_game(game_id);
  const drive::HandlingPolicyConfig handling_policy = drive::handling_policy_for_game(game_id);
  const drive::MotorsportTuning tuning{};

  shift::games::fh2::Fh2GameModule fh2_mod;
  shift::games::fm3::Fm3GameModule fm3_mod;

  if (is_fh2) {
    layout = fh2_mod.layout();
    if (!fh2_mod.mount_content(vfs, game_root, &cfg.resolved_state_paths.root, &err)) {
      std::fprintf(stderr, "carview(fh2): mount failed: %s\n", err.c_str());
      return 1;
    }
  } else if (is_fm3) {
    layout = fm3_mod.layout();
    fs::path disc2_root;
    if (const char* env_d2 = std::getenv("SHIFT_FM3_DISC2"); env_d2 && *env_d2) disc2_root = env_d2;
    const fs::path* d2_ptr = disc2_root.empty() ? nullptr : &disc2_root;
    if (!fm3_mod.mount_content(vfs, game_root, d2_ptr, &cfg.resolved_state_paths.root, &err)) {
      std::fprintf(stderr, "carview(fm3): mount failed: %s\n", err.c_str());
      return 1;
    }
  }

  // 1. Open polymorphic IRacingCatalog (JSON-backed for third-party cartridges, schema-adaptive SQLite for ForzaTech).
  std::unique_ptr<shift::catalog::IRacingCatalog> catalog;
  if (is_third_party) {
    auto arc_cat = std::make_unique<shift::games::demo_arcade::DemoArcadeJsonCatalog>();
    if (!arc_cat->load_builtin_defaults()) {
      std::fprintf(stderr, "carview(%s): builtin JSON catalog load failed\n", game_id.c_str());
      return 1;
    }
    catalog = std::move(arc_cat);
  } else {
    auto sql_cat = std::make_unique<shift::catalog::ForzaSqliteCatalog>();
    if (!sql_cat->load_from_vfs(vfs, layout, &err)) {
      std::fprintf(stderr, "carview(%s): catalog load failed: %s\n", game_id.c_str(), err.c_str());
      return 1;
    }
    catalog = std::move(sql_cat);
  }
  std::printf("[%s] catalog: profile=%s tables=%zu cars=%zu tracks=%zu events=%zu\n", badge.c_str(),
              catalog->schema_info().detected_profile.c_str(), catalog->schema_info().table_count,
              catalog->cars().size(), catalog->tracks().size(), catalog->events().size());

  // 2. Open polymorphic IWorldBackend (DemoArcade procedural oval, FH2 Anthem/Showroom, or FM3 Circuit/Showroom).
  std::unique_ptr<world::IWorldBackend> backend;
  race::MlpCircuitData mlp;
  std::unique_ptr<race::MlpRacingLineProvider> mlp_provider;
  const race::IRacingLineProvider* racing_line = nullptr;
  bool has_mlp = false;
  std::string track_label;

  std::string requested_world_name;
  if (!cfg.world_dir.empty()) {
    requested_world_name = cfg.world_dir.filename().string();
    if (requested_world_name.empty()) requested_world_name = cfg.world_dir.string();
  }
  const bool showroom_mode = cfg.showroom || (!requested_world_name.empty() && is_showroom_world_name(requested_world_name));
  std::string showroom_room = cfg.showroom_room;
  if (showroom_room.empty() && !requested_world_name.empty() && is_showroom_world_name(requested_world_name)) {
    showroom_room = requested_world_name;
  }
  if (showroom_room.empty()) {
    showroom_room = is_fh2 ? "uiautoshow" : (is_fm3 ? "UITrack" : default_world);
  }

  if (is_third_party) {
    auto arc_world = std::make_unique<shift::games::demo_arcade::DemoArcadeWorldBackend>();
    if (!arc_world->build_procedural_oval()) {
      std::fprintf(stderr, "carview(%s): procedural oval build failed\n", game_id.c_str());
      return 1;
    }
    const auto* arc_ptr = arc_world.get();
    backend = std::move(arc_world);
    if (!showroom_mode) {
      racing_line = &arc_ptr->racing_line();
    }
    const std::string wname = requested_world_name.empty() ? default_world : requested_world_name;
    track_label = showroom_mode ? ("Showroom: " + showroom_room) : wname;
  } else if (is_fh2) {
    auto ow = std::make_unique<world::OpenWorldBackend>();
    const auto manifest = showroom_mode ? fh2_mod.showroom_manifest(showroom_room) : fh2_mod.default_world_manifest();
    if (!ow->open_from_vfs(vfs, manifest, 0.0, 0.0, showroom_mode ? 200.0 : 500.0, &err)) {
      std::fprintf(stderr, "carview(fh2): world '%s' load failed: %s\n", manifest.world_name.c_str(), err.c_str());
      return 1;
    }
    track_label = showroom_mode ? ("Showroom: " + showroom_room) : default_world;
    backend = std::move(ow);
  } else {
    std::string track_name = showroom_mode ? showroom_room : (requested_world_name.empty() ? default_world : requested_world_name);
    auto ct = std::make_unique<world::CircuitTrackBackend>();
    const auto manifest = showroom_mode ? fm3_mod.showroom_manifest(track_name) : fm3_mod.circuit_manifest(track_name, "ribbon_00");
    if (!ct->open_from_vfs(vfs, manifest, /*max_rmb_models=*/0, &err)) {
      std::fprintf(stderr, "carview(fm3): track '%s' load failed: %s\n", track_name.c_str(), err.c_str());
      return 1;
    }
    track_label = showroom_mode ? ("Showroom: " + track_name) : track_name;

    if (!showroom_mode) {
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
        if (has_mlp) {
          mlp_provider = std::make_unique<race::MlpRacingLineProvider>(mlp);
          racing_line = mlp_provider.get();
        }
        std::printf("[FM3] mlp: stem=%s pts=%zu sectors=%zu pit_in=%zu len=%.1fm\n", mlp.track_stem.c_str(),
                    mlp.line.points.size(), mlp.sectors.size(), mlp.pit_lane.pit_in.size(),
                    race::centre_length(mlp.line));
      }
    }
    backend = std::move(ct);
  }
  std::printf("[%s] world: %s\n", badge.c_str(), backend->summary().c_str());

  // 3. Load realtimesky.zip / TodSystem (FH2 open world) and instantiate pluggable ISkyLightingModel (ARCH-23).
  world::TodSystem tod_system;
  world::RealTimeSkyAssets sky_assets;
  world::TodState tod_state{};
  bool has_tod = false;
  if (is_fh2 && !showroom_mode) {
    if (tod_system.load_from_vfs(vfs, "media/tracks/anthem", nullptr)) {
      world::TodClock tod_clock{};
      tod_clock.set_hour(cfg.hour);
      tod_state = tod_system.evaluate(tod_clock);
      has_tod = true;
    }
    (void)sky_assets.load_from_vfs(vfs, "media/realtimesky.zip", nullptr);
  }
  const auto sky_model = world::create_sky_lighting_model(
      backend->manifest(), &backend->lighting(), world::IblTodPreset::kNoon, has_tod ? &tod_system : nullptr);
  const world::SkyLightingSample sky_sample = sky_model->evaluate(float(cfg.hour));
  std::printf("[%s] sky: %s (hour=%.1f, tod=%d, rtsky=%d)\n", badge.c_str(), std::string(sky_model->name()).c_str(),
              cfg.hour, has_tod ? 1 : 0, sky_assets.loaded() ? 1 : 0);

  MultiGameShowroomCamera showroom_cam;
  if (showroom_mode) {
    const auto& sp = backend->manifest().default_spawn;
    showroom_cam.set_anchor(sp[0], backend->floor_y(), sp[2]);
    (void)showroom_cam.load_from_vfs(vfs, game_id, cfg.cam_seq, cfg.cam_preset);
    std::printf("[%s] showroom-cam: %s (seqs=%zu presets=%zu anchor=%.1f,%.2f,%.1f)\n", badge.c_str(),
                showroom_cam.status_label().c_str(), showroom_cam.sequence_count(), showroom_cam.preset_count(), sp[0],
                backend->floor_y(), sp[2]);
  }

  // 4. Initialize real hardware GPU Renderer (Vulkan 1.3 / DX12) + MultiGameGpuHost + UI4 DigitalGauge host.
  const uint32_t fb_w = std::clamp(cfg.width, 320u, 3840u);
  const uint32_t fb_h = std::clamp(cfg.height, 180u, 2160u);

  struct SdlWindowGuard {
    SDL_Window* win = nullptr;
    bool initialized = false;
    ~SdlWindowGuard() {
      if (win) SDL_DestroyWindow(win);
      if (initialized) SDL_Quit();
    }
  } sdl_guard;

  if (!cfg.headless) {
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD | SDL_INIT_JOYSTICK | SDL_INIT_AUDIO)) {
      std::fprintf(stderr, "carview(%s): SDL_Init failed: %s\n", game_id.c_str(), SDL_GetError());
      return 1;
    }
    sdl_guard.initialized = true;
    Renderer::preload_sdl_vulkan_library();
    const std::string title = "Shift Engine [" + badge + "] — " + track_label;
    sdl_guard.win = SDL_CreateWindow(title.c_str(), int(fb_w), int(fb_h),
                                     SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if (!sdl_guard.win) {
      std::fprintf(stderr, "carview(%s): SDL_CreateWindow failed: %s\n", game_id.c_str(), SDL_GetError());
      return 1;
    }
    SDL_ShowWindow(sdl_guard.win);
    SDL_PumpEvents();
  }
  SDL_Window* win = sdl_guard.win;

  Renderer renderer;
  Renderer::Options ropts{};
  ropts.window = win;
  ropts.validation = cfg.validation;
  ropts.msaa = std::clamp(cfg.msaa, 1u, 4u);
  ropts.anisotropy = 4.0f;
  ropts.backface_cull = false;
  if (lower_ascii(cfg.shadows_flag) != "off") {
    ropts.shadow.size = 2048;
    ropts.shadow.cascades = 3;
    ropts.shadow.taps = 4;
    ropts.shadow.radius = 40.0f;
  }
  shift::rhi::BackendKind parsed_backend = shift::rhi::BackendKind::Auto;
  if (shift::rhi::try_parse_backend_kind(cfg.graphics_backend, parsed_backend)) {
    ropts.requested_backend = parsed_backend;
  }
  if (!renderer.init(ropts, err)) {
    std::fprintf(stderr, "carview(%s): GPU Renderer init failed: %s\n", game_id.c_str(), err.c_str());
    return 1;
  }
  std::printf("[%s] gpu: %s (%ux MSAA, backend=%s, csm=%ux%u)\n", badge.c_str(), renderer.device_name().c_str(),
              renderer.samples(), renderer.active_backend_label().c_str(), ropts.shadow.size, ropts.shadow.cascades);

  MultiGameGpuHost gpu_host(renderer);
  if (!gpu_host.init(err) || !gpu_host.upload_sky_dome(sky_sample, err)) {
    std::fprintf(stderr, "carview(%s): MultiGameGpuHost init failed: %s\n", game_id.c_str(), err.c_str());
    return 1;
  }
  (void)gpu_host.upload_environment_cubemap(vfs, backend->manifest().cubemap_vpath, sky_sample, err);
  if (sky_assets.loaded()) (void)gpu_host.upload_sky_assets(&sky_assets, err);

  size_t world_tris = 0, world_xds_used = 0;
  if (!gpu_host.upload_world(*backend, mat_profile, has_mlp ? &mlp : nullptr, vfs, world_tris, world_xds_used, err)) {
    std::fprintf(stderr, "carview(%s): world GPU upload failed: %s\n", game_id.c_str(), err.c_str());
    return 1;
  }
  std::printf("[%s] world-gpu: chunks=%zu tris=%zu textures=%zu crowd=%zu xpr_cube=%d csm=%d\n", badge.c_str(),
              gpu_host.world_chunk_count(), world_tris, world_xds_used, gpu_host.crowd_spectator_count(),
              gpu_host.has_xpr_cubemap() ? 1 : 0, gpu_host.has_csm_shadows() ? 1 : 0);

  LoadedCarStats car_stats{};
  size_t player_asset_idx = 0;
  if (is_third_party) {
    std::string chosen_car = cfg.car.empty() ? default_car : cfg.car;
    if (const auto* found = catalog->find_car_by_media(chosen_car)) {
      chosen_car = found->media_name;
    }
    if (!gpu_host.upload_procedural_car(chosen_car, mat_profile.default_hero_paint, car_stats, player_asset_idx, err)) {
      std::fprintf(stderr, "carview(%s): procedural car GPU upload failed: %s\n", game_id.c_str(), err.c_str());
      return 1;
    }
  } else {
    if (!gpu_host.load_and_upload_car(vfs, *catalog, cfg.car, default_car, mat_profile, car_stats, player_asset_idx,
                                      err)) {
      std::fprintf(stderr, "carview(%s): car GPU upload failed: %s\n", game_id.c_str(), err.c_str());
      return 1;
    }
  }
  std::printf("[%s] car-gpu: media=%s member=%s fmt=v%u tex=%s(%ux%u,xds=%d) body_tris=%zu wheel_tris=%zu(real=%d) "
              "brake_tris=%zu(real=%d)\n",
              badge.c_str(), car_stats.media_name.c_str(), car_stats.carbin_member.c_str(), car_stats.format_version,
              car_stats.texture_member.empty() ? "fallback" : car_stats.texture_member.c_str(), car_stats.tex_width,
              car_stats.tex_height, car_stats.has_real_xds_texture ? 1 : 0, car_stats.body_triangles,
              car_stats.wheel_triangles, car_stats.has_real_wheel_mesh ? 1 : 0, car_stats.brake_triangles,
              car_stats.has_real_brake_mesh ? 1 : 0);

  Ui4GpuBridge ui_bridge;
  DigitalGaugeRttHost gauge_host;
  if (gauge_host.load_from_vfs(vfs, {}, nullptr)) {
    std::printf("[%s] ui4-gauge: loaded %s (%s)\n", badge.c_str(), gauge_host.archive_vpath().c_str(),
                gauge_host.scene_stem().c_str());
  }

  MultiGameUi4Host ui4_host;
  ui4_host.set_screen(parse_multi_game_ui_screen(cfg.ui_screen));
  if (!is_third_party) {
    std::string ui4_err;
    (void)ui4_host.init(vfs, game_id, &ui4_err);
    std::printf("[%s] ui4-scenes: loaded=%zu active=%s(%s) hud=%s pause=%s map_season=%s prerace=%s postrace=%s\n",
                badge.c_str(), ui4_host.loaded_scene_count(),
                multi_game_ui_screen_name(ui4_host.active_screen()),
                ui4_host.active_scene_name().empty() ? "none" : ui4_host.active_scene_name().c_str(),
                ui4_host.has_disc_scene(MultiGameUiScreen::kHud) ? ui4_host.scene_name(MultiGameUiScreen::kHud).c_str()
                                                                 : "-",
                ui4_host.has_disc_scene(MultiGameUiScreen::kPause)
                    ? ui4_host.scene_name(MultiGameUiScreen::kPause).c_str()
                    : "-",
                ui4_host.has_disc_scene(MultiGameUiScreen::kMapOrSeason)
                    ? ui4_host.scene_name(MultiGameUiScreen::kMapOrSeason).c_str()
                    : "-",
                ui4_host.has_disc_scene(MultiGameUiScreen::kPreRace)
                    ? ui4_host.scene_name(MultiGameUiScreen::kPreRace).c_str()
                    : "-",
                ui4_host.has_disc_scene(MultiGameUiScreen::kPostRace)
                    ? ui4_host.scene_name(MultiGameUiScreen::kPostRace).c_str()
                    : "-");
  }

  // 5. Build 1-car showroom or multi-car (up to 16) race grid with RaceDirector + UnifiedSplineAiBrain + Consumables!
  const size_t total_cars = showroom_mode ? 1u : (1u + size_t(std::clamp(cfg.ai_count, 0, 15)));
  drive::CarParams base_params{};
  const double wr = 0.33;
  base_params.wheel_centres = {drive::Vec3{-0.80, wr, 1.32}, drive::Vec3{0.80, wr, 1.32},
                               drive::Vec3{-0.82, wr, -1.28}, drive::Vec3{0.82, wr, -1.28}};
  base_params.tyre_radius = {wr, wr, wr, wr};
  base_params.centre_of_mass = {0.0, 0.48, 0.04};
  base_params.physics_hz = handling_policy.substep_hz;
  if (const auto* cat_car = catalog->find_car_by_media(car_stats.media_name)) {
    if (cat_car->curb_weight > 500.0 && cat_car->curb_weight < 5000.0) {
      base_params.mass = cat_car->curb_weight;
    }
  }
  if (is_fm3) drive::apply_tuning_to_car_params(tuning, base_params);

  race::RaceDirector director;
  std::vector<race::GridSlotPose> grid;
  if (showroom_mode) {
    race::GridSlotPose g{};
    const auto& m = backend->manifest();
    g.x = double(m.default_spawn[0]);
    g.y = double(backend->floor_y());
    g.z = double(m.default_spawn[2]);
    g.heading_rad = double(m.default_heading_rad);
    grid.assign(1, g);
  } else if (racing_line) {
    race::RaceRulesConfig rcfg{};
    rcfg.mode = race::RaceModeKind::kCircuitRace;
    rcfg.total_laps = 3;
    director.configure(*racing_line, rcfg, total_cars);
    grid = director.build_starting_grid(total_cars, /*row_spacing_m=*/7.5, /*lateral_offset_m=*/2.1);
    // Reverse order so player starts at the back/mid of the pack so chase camera frames rival cars ahead!
    if (total_cars > 1) std::reverse(grid.begin(), grid.end());
  } else {
    race::GridSlotPose g{};
    const auto& m = backend->manifest();
    g.x = double(m.default_spawn[0]);
    g.z = double(m.default_spawn[2]);
    g.heading_rad = double(m.default_heading_rad);
    grid.assign(total_cars, g);
    if (total_cars > 1) {
      for (size_t i = 0; i < total_cars; ++i) {
        grid[i].x += (i % 2 == 0 ? -2.0 : 2.0);
        grid[i].z += double(i) * 6.5;
      }
    }
  }

  drive::FlatGround fallback_ground(0.0);
  const drive::Ground* ground = backend->collision().ground() ? backend->collision().ground() : &fallback_ground;

  static const std::array<std::array<float, 3>, 8> kGridPaints{{
      {0.80f, 0.10f, 0.12f},  // Rosso Corsa (player)
      {0.10f, 0.36f, 0.86f},  // Cobalt Blue
      {0.94f, 0.72f, 0.08f},  // Racing Yellow
      {0.92f, 0.92f, 0.94f},  // Pearl White
      {0.14f, 0.64f, 0.28f},  // British Racing Green
      {0.95f, 0.42f, 0.08f},  // Papaya Orange
      {0.22f, 0.24f, 0.28f},  // Gunmetal Grey
      {0.58f, 0.14f, 0.76f},  // Motorsport Violet
  }};

  std::vector<std::unique_ptr<drive::Vehicle>> vehicles;
  std::vector<drive::ConsumablesState> consumables(total_cars);
  std::vector<drive::PitStopController> pit_ctrls(total_cars);
  std::vector<std::unique_ptr<race::UnifiedSplineAiBrain>> brains;
  std::vector<std::array<float, 3>> car_paints(total_cars);

  for (size_t i = 0; i < total_cars; ++i) {
    car_paints[i] = (i == 0) ? mat_profile.default_hero_paint : kGridPaints[i % kGridPaints.size()];
    double gy = grid[i].y;
    double hit_y = 0.0;
    if (backend->collision().sample_height(grid[i].x, grid[i].z, hit_y)) gy = hit_y;

    auto veh = std::make_unique<drive::Vehicle>(base_params);
    veh->reset(drive::Vec3{grid[i].x, gy + 0.18, grid[i].z}, grid[i].heading_rad);
    veh->settle_on_ground(*ground);
    drive::init_consumables(consumables[i], base_params, tuning, 55.0);
    vehicles.push_back(std::move(veh));

    if (racing_line) {
      race::AiDriverProfile prof{};
      prof.skill = (i == 0) ? 0.96 : std::clamp(0.84 + double(i % 4) * 0.04, 0.78, 0.98);
      prof.preferred_lane = (i % 2 == 0) ? -0.22 : 0.22;
      brains.push_back(std::make_unique<race::UnifiedSplineAiBrain>(*racing_line, prof));
    }
  }

  TelemetryPage tel_page = static_cast<TelemetryPage>(cfg.telemetry_page);
  const std::string gpu_label = renderer.device_name();
  ui::List ui_list;

  // Title-scoped career & race mode sessions (Pillar 3: FH2 Open-World & FM3 Motorsport).
  std::unique_ptr<shift::games::fh2::Fh2OpenWorldSession> fh2_session;
  std::unique_ptr<shift::games::fm3::Fm3MotorsportSession> fm3_session;
  const fs::path base_state_root = cfg.resolved_state_paths.root.has_parent_path()
                                       ? cfg.resolved_state_paths.root.parent_path().parent_path()
                                       : cfg.resolved_state_paths.root;
  const std::string mode_lo = lower_ascii(cfg.game_mode);
  if (!showroom_mode && is_fh2) {
    fh2_session = std::make_unique<shift::games::fh2::Fh2OpenWorldSession>();
    std::string serr;
    if (fh2_session->init(vfs, base_state_root, &serr)) {
      if (mode_lo == "roadtrip") (void)fh2_session->start_road_trip(0);
      else if (mode_lo == "bucketlist") (void)fh2_session->start_bucket_list(1);
      else if (mode_lo == "championship") (void)fh2_session->start_championship(1);
      const auto hs = fh2_session->hud_summary();
      std::printf("[%s] career: hub=%s hubs=%d/%d boards=%d/%d barns=%d/%d cr=%lld xp=%d\n", badge.c_str(),
                  hs.active_hub_name.c_str(), hs.hubs_visited, hs.total_hubs, hs.bonus_boards_smashed,
                  hs.bonus_boards_total, hs.barns_collected, hs.barns_total, static_cast<long long>(hs.credits),
                  hs.driver_xp);
    } else {
      fh2_session.reset();
    }
  } else if (!showroom_mode && is_fm3) {
    fm3_session = std::make_unique<shift::games::fm3::Fm3MotorsportSession>();
    std::string serr;
    if (fm3_session->init(vfs, base_state_root, &serr)) {
      if (mlp_provider) {
        using Fm3Mode = shift::games::fm3::Fm3RaceMode;
        Fm3Mode fm3_mode = Fm3Mode::kCircuitRace;
        if (mode_lo == "drag") fm3_mode = Fm3Mode::kDrag;
        else if (mode_lo == "drift") fm3_mode = Fm3Mode::kDrift;
        else if (mode_lo == "timetrial" || mode_lo == "hotlap") fm3_mode = Fm3Mode::kTimeTrial;
        else if (mode_lo == "p2p" || mode_lo == "pointtopoint") fm3_mode = Fm3Mode::kPointToPoint;
        else if (mode_lo == "multiclass") fm3_mode = Fm3Mode::kMultiClass;
        else if (mode_lo == "freeplay") fm3_mode = Fm3Mode::kFreePlay;
        shift::games::fm3::Fm3RaceConfig rcfg{};
        rcfg.total_laps = 3;
        rcfg.grid_size = total_cars;
        (void)fm3_session->start_mode(fm3_mode, *mlp_provider, rcfg);
      }
      const std::string fm3_sum = fm3_session->hud_summary();
      std::printf("[%s] career: %s (events=%zu, calendar_days=%zu)\n", badge.c_str(), fm3_sum.c_str(),
                  fm3_session->catalog().events().size(), fm3_session->calendar().days.size());
    } else {
      fm3_session.reset();
    }
  }

  auto build_career_status = [&]() -> std::string {
    if (fh2_session) {
      const auto hs = fh2_session->hud_summary();
      char buf[192];
      std::snprintf(buf, sizeof(buf), "FH2 %s  |  CR %lld  |  LVL %d  |  BOARDS %d/%d  |  BARNS %d/%d",
                    hs.road_trip_active ? (std::string("ROAD TRIP: ") + hs.active_hub_name).c_str()
                                        : (hs.bucket_list_active ? hs.active_bucket_list_name.c_str() : hs.active_hub_name.c_str()),
                    static_cast<long long>(hs.credits), hs.driver_level, hs.bonus_boards_smashed, hs.bonus_boards_total,
                    hs.barns_collected, hs.barns_total);
      return buf;
    }
    if (fm3_session) {
      return fm3_session->hud_summary();
    }
    return {};
  };

  auto build_ui_view_model = [&](const std::string& career_line,
                                 const std::string& radio_line) -> shift::ui::UiViewModel {
    shift::ui::UiViewModel vm{};
    const auto& veh = *vehicles[0];
    const float speed_kmh = float(std::fabs(veh.speed()) * 3.6);
    const float speed_mph = speed_kmh * 0.621371f;
    const float speed_disp = cfg.metric_units ? speed_kmh : speed_mph;
    const float rpm = float(veh.rpm());
    const int gear = veh.gear();
    const auto* prog = racing_line ? director.racer(0) : nullptr;
    const uint32_t lap = prog ? prog->lap : 1u;
    const uint32_t total_laps = (racing_line != nullptr) ? 3u : 1u;
    const uint32_t pos = prog ? prog->position : 1u;
    const bool dirty_lap = prog ? prog->dirty_lap : false;

    char buf[64];
    vm.set_number("speed", speed_disp);
    vm.set_number("speed_kmh", speed_kmh);
    vm.set_number("speed_mph", speed_mph);
    std::snprintf(buf, sizeof(buf), "%.0f", double(speed_disp));
    vm.set_string("speed_text", buf);
    vm.set_string("speed_units", cfg.metric_units ? "KM/H" : "MPH");

    vm.set_number("rpm", rpm);
    vm.set_number("redline_rpm", float(veh.params().redline_rpm));
    std::snprintf(buf, sizeof(buf), "%.0f", double(rpm));
    vm.set_string("rpm_text", buf);

    vm.set_number("gear", float(gear));
    if (gear < 0) vm.set_string("gear_text", "R");
    else if (gear == 0) vm.set_string("gear_text", "N");
    else vm.set_string("gear_text", std::to_string(gear));

    vm.set_number("lap", float(lap));
    vm.set_number("total_laps", float(total_laps));
    std::snprintf(buf, sizeof(buf), "%u/%u", lap, total_laps);
    vm.set_string("lap_text", buf);

    vm.set_number("position", float(pos));
    vm.set_number("total_cars", float(total_cars));
    std::snprintf(buf, sizeof(buf), "%u/%zu", pos, total_cars);
    vm.set_string("position_text", buf);
    vm.set_flag("dirty_lap", dirty_lap);

    vm.set_string("car_name", car_stats.media_name);
    vm.set_string("track_name", track_label);
    vm.set_string("radio", radio_line);
    vm.set_string("soundtrack", radio_line);
    vm.set_string("career_status", career_line);
    vm.set_string("screen", multi_game_ui_screen_name(ui4_host.active_screen()));

    int64_t credits = 0;
    int64_t xp = 0;
    int level = 1;
    if (fh2_session) {
      const auto hs = fh2_session->hud_summary();
      credits = hs.credits;
      xp = hs.driver_xp;
      level = hs.driver_level;
    } else if (fm3_session) {
      credits = fm3_session->progression().credits();
      xp = fm3_session->progression().driver_xp();
      level = fm3_session->progression().driver_level();
    }
    vm.set_number("credits", float(credits));
    vm.set_string("credits_text", std::to_string(credits) + " CR");
    vm.set_number("xp", float(xp));
    vm.set_string("xp_text", std::to_string(xp) + " XP");
    vm.set_number("level", float(level));
    vm.set_string("level_text", "LVL " + std::to_string(level));
    return vm;
  };

  auto step_field = [&](bool interactive_player, const drive::Input& player_in) {
    std::vector<drive::Vehicle*> mut_ptrs(total_cars);
    std::vector<const drive::Vehicle*> const_ptrs(total_cars);
    for (size_t i = 0; i < total_cars; ++i) {
      mut_ptrs[i] = vehicles[i].get();
      const_ptrs[i] = vehicles[i].get();
    }

    for (size_t i = 0; i < total_cars; ++i) {
      drive::Input in{};
      if (i == 0 && interactive_player) {
        in = player_in;
      } else if (i < brains.size() && brains[i]) {
        in = brains[i]->compute_input(i, *vehicles[i], const_ptrs, &consumables[i], &pit_ctrls[i],
                                      drive::Vehicle::kStep);
      } else {
        in.throttle = 0.85;
      }

      if (has_mlp && pit_ctrls[i].state != drive::PitState::kOnTrack) {
        drive::Input pit_in{};
        if (pit_ctrls[i].step(*vehicles[i], consumables[i], tuning, mlp.pit_lane.pit_in, mlp.pit_lane.pit_out,
                              drive::Vehicle::kStep, pit_in)) {
          in = pit_in;
        }
      }

      if (handling_policy.enable_drafting && total_cars > 1) {
        vehicles[i]->set_draft(drive::compute_field_draft(i, const_ptrs));
      }
      if (handling_policy.enable_thermal_wear || handling_policy.enable_brake_fade) {
        vehicles[i]->set_damage_mods(consumables[i].to_damage_mods());
      }
      vehicles[i]->step(in, *ground);
      drive::step_consumables(consumables[i], *vehicles[i], tuning, handling_policy, drive::Vehicle::kStep);
    }

    if (total_cars > 1) {
      (void)drive::resolve_multi_car_contacts(mut_ptrs, consumables);
    }
    if (racing_line) {
      director.step(const_ptrs, drive::Vehicle::kStep);
    }
    if (fh2_session) {
      fh2_session->step(drive::Vehicle::kStep, *vehicles[0], false);
    } else if (fm3_session && mlp_provider) {
      (void)fm3_session->step(drive::Vehicle::kStep, mut_ptrs, consumables);
    }
  };

  auto build_minimap_markers = [&]() {
    std::vector<MinimapCarMarker> markers;
    markers.reserve(total_cars);
    for (size_t i = 0; i < total_cars; ++i) {
      const auto p = vehicles[i]->position();
      const auto fwd = drive::rotate(vehicles[i]->orientation(), drive::Vec3{0.0, 0.0, 1.0});
      MinimapCarMarker m{};
      m.world_x = p.x;
      m.world_z = p.z;
      m.heading_rad = std::atan2(fwd.x, fwd.z);
      m.is_player = (i == 0);
      m.color_rgba = ui::rgba(uint8_t(std::clamp(car_paints[i][0] * 255.0f, 0.0f, 255.0f)),
                              uint8_t(std::clamp(car_paints[i][1] * 255.0f, 0.0f, 255.0f)),
                              uint8_t(std::clamp(car_paints[i][2] * 255.0f, 0.0f, 255.0f)), 255);
      markers.push_back(m);
    }
    return markers;
  };

  MultiGameAudioHost audio_host;
  const bool start_muted = !cfg.sound;
  if (audio_host.init(vfs, game_id, start_muted, cfg.headless, nullptr)) {
    std::printf("[%s] audio-live: device=%d tracks=%zu muted=%d now=%s\n", badge.c_str(),
                audio_host.device_active() ? 1 : 0, audio_host.discovered_track_count(),
                audio_host.muted() ? 1 : 0, audio_host.now_playing_label().c_str());
  }

  // Discover playable car media names for live in-session car hot-swap ([ / ]).
  std::vector<std::string> swappable_cars;
  if (is_third_party) {
    for (const auto& c : catalog->cars()) {
      if (!c.media_name.empty()) swappable_cars.push_back(c.media_name);
    }
  } else {
    for (const auto& f : vfs.list_files("media/cars")) {
      if (ends_with_ci(f, ".zip") && f.find("null") == std::string::npos) {
        const auto slash = f.find_last_of('/');
        const auto dot = f.find_last_of('.');
        if (slash != std::string::npos && dot != std::string::npos && dot > slash + 1) {
          swappable_cars.push_back(f.substr(slash + 1, dot - slash - 1));
        }
      }
    }
  }
  size_t current_car_swap_idx = 0;
  for (size_t i = 0; i < swappable_cars.size(); ++i) {
    if (lower_ascii(swappable_cars[i]) == lower_ascii(car_stats.media_name)) {
      current_car_swap_idx = i;
      break;
    }
  }

  MultiGameCameraRig cam_rig;
  cam_rig.set_mode(parse_camera_mode_arg(cfg.view));
  cam_rig.reset_smoothing(*vehicles[0]);
  VehicleVisualEffectsState player_fx{};

  auto build_poses_with_fx = [&]() {
    std::vector<GpuCarPose> poses;
    poses.reserve(total_cars);
    for (size_t i = 0; i < total_cars; ++i) {
      auto p = make_gpu_car_pose(*vehicles[i], car_paints[i], player_asset_idx);
      if (i == 0) {
        p.brake_glow_front = player_fx.brake_glow_front;
        p.brake_glow_rear = player_fx.brake_glow_rear;
        p.active_aero_deploy = player_fx.active_aero_deploy;
      }
      poses.push_back(p);
    }
    return poses;
  };

  auto update_cockpit_gauge_overlay = [&](bool is_cockpit) {
    if (is_cockpit && gauge_host.loaded() && !gauge_host.rtt_rgba().empty()) {
      const auto q = MultiGameCameraRig::compute_cockpit_gauge_quad(*vehicles[0], gpu_host.body_lift_y(player_asset_idx));
      (void)gpu_host.update_cockpit_gauge_3d(q, gauge_host.rtt_rgba(), DigitalGaugeRttHost::kRttWidth,
                                             DigitalGaugeRttHost::kRttHeight);
    } else {
      gpu_host.clear_cockpit_gauge_3d();
    }
  };

  // Interactive Vulkan/DX12 GPU window loop.
  if (!cfg.headless) {
    MultiGameInputHost input_host;
    input_host.init();
    if (input_host.has_gamepad()) {
      std::printf("[%s] input: gamepad connected (%s)\n", badge.c_str(), input_host.gamepad_name().c_str());
    }
    bool running = true;
    uint32_t frames = 0;
    int prev_gear = vehicles[0]->gear();
    auto prev_clock = std::chrono::steady_clock::now();
    double sim_accum = 0.0;
    float elapsed_sec = 0.0f;
    while (running) {
      MultiGameControlActions actions{};
      SDL_Event ev;
      while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_EVENT_WINDOW_FOCUS_GAINED) renderer.set_window_focused(true);
        if (ev.type == SDL_EVENT_WINDOW_FOCUS_LOST) renderer.set_window_focused(false);
        input_host.handle_event(ev, actions);
      }
      input_host.sample_continuous(std::fabs(vehicles[0]->speed()), actions);
      if (actions.quit) running = false;
      if (actions.cycle_telemetry) {
        int next_p = int(tel_page) + 1;
        if (next_p > 4) next_p = -1;
        tel_page = static_cast<TelemetryPage>(next_p);
      }
      if (actions.next_radio) audio_host.next_station();
      if (actions.prev_radio) audio_host.prev_station();
      if (actions.toggle_mute && !actions.toggle_map_season) audio_host.toggle_mute();
      if (actions.toggle_pause) {
        ui4_host.set_screen(ui4_host.active_screen() == MultiGameUiScreen::kPause ? MultiGameUiScreen::kHud
                                                                                  : MultiGameUiScreen::kPause);
        std::printf("[%s] ui4-screen -> %s (%s)\n", badge.c_str(),
                    multi_game_ui_screen_name(ui4_host.active_screen()),
                    ui4_host.active_scene_name().empty() ? "fallback" : ui4_host.active_scene_name().c_str());
      }
      if (actions.toggle_map_season) {
        ui4_host.set_screen(ui4_host.active_screen() == MultiGameUiScreen::kMapOrSeason
                                ? MultiGameUiScreen::kHud
                                : MultiGameUiScreen::kMapOrSeason);
        std::printf("[%s] ui4-screen -> %s (%s)\n", badge.c_str(),
                    multi_game_ui_screen_name(ui4_host.active_screen()),
                    ui4_host.active_scene_name().empty() ? "fallback" : ui4_host.active_scene_name().c_str());
      }
      if (actions.cycle_ui_screen) {
        ui4_host.cycle_screen();
        std::printf("[%s] ui4-screen -> %s (%s)\n", badge.c_str(),
                    multi_game_ui_screen_name(ui4_host.active_screen()),
                    ui4_host.active_scene_name().empty() ? "fallback" : ui4_host.active_scene_name().c_str());
      }
      if (showroom_mode) {
        if (actions.cycle_camera) showroom_cam.cycle_preset(1);
        if (std::fabs(actions.orbit_yaw_delta) > 1e-4f || std::fabs(actions.orbit_pitch_delta) > 1e-4f) {
          showroom_cam.drag_orbit(actions.orbit_yaw_delta, actions.orbit_pitch_delta);
        }
        if (std::fabs(actions.zoom_delta) > 1e-4f) showroom_cam.zoom(actions.zoom_delta);
      } else {
        if (actions.cycle_camera) cam_rig.cycle_mode(1);
        if (actions.direct_camera >= 0 && actions.direct_camera < 6) {
          cam_rig.set_mode(static_cast<DriveCameraMode>(actions.direct_camera));
        }
        cam_rig.set_look_back(actions.look_back);
        if (std::fabs(actions.orbit_yaw_delta) > 1e-4f || std::fabs(actions.orbit_pitch_delta) > 1e-4f ||
            std::fabs(actions.zoom_delta) > 1e-4f) {
          cam_rig.add_orbit(actions.orbit_yaw_delta, actions.orbit_pitch_delta, actions.zoom_delta);
        }
      }
      if (actions.hot_swap_car_delta != 0 && !swappable_cars.empty()) {
        const size_t n = swappable_cars.size();
        current_car_swap_idx = (current_car_swap_idx + n + size_t(actions.hot_swap_car_delta > 0 ? 1 : n - 1)) % n;
        LoadedCarStats new_stats{};
        size_t new_idx = player_asset_idx;
        std::string swap_err;
        const bool swapped =
            is_third_party
                ? gpu_host.upload_procedural_car(swappable_cars[current_car_swap_idx],
                                                 kGridPaints[current_car_swap_idx % kGridPaints.size()], new_stats,
                                                 new_idx, swap_err)
                : gpu_host.load_and_upload_car(vfs, *catalog, swappable_cars[current_car_swap_idx], default_car,
                                               mat_profile, new_stats, new_idx, swap_err);
        if (swapped) {
          car_stats = new_stats;
          player_asset_idx = new_idx;
          if (is_third_party) car_paints[0] = kGridPaints[current_car_swap_idx % kGridPaints.size()];
          std::printf("[%s] hot-swap car -> %s\n", badge.c_str(), car_stats.media_name.c_str());
        }
      }

      const auto now_clock = std::chrono::steady_clock::now();
      const double dt = std::clamp(std::chrono::duration<double>(now_clock - prev_clock).count(), 0.0, 0.05);
      prev_clock = now_clock;
      elapsed_sec += float(dt);
      const bool sim_paused = (ui4_host.active_screen() == MultiGameUiScreen::kPause);
      if (showroom_mode) {
        if (!sim_paused) showroom_cam.advance(float(dt));
      } else if (!sim_paused) {
        sim_accum += dt;
        int steps_this_frame = 0;
        while (sim_accum >= drive::Vehicle::kStep && steps_this_frame < 8) {
          step_field(true, actions.drive_input);
          sim_accum -= drive::Vehicle::kStep;
          ++steps_this_frame;
        }
      }

      const float front_brake_c =
          float(0.5 * (consumables[0].tyres[0].brake_temp_c + consumables[0].tyres[1].brake_temp_c));
      const float rear_brake_c =
          float(0.5 * (consumables[0].tyres[2].brake_temp_c + consumables[0].tyres[3].brake_temp_c));
      player_fx = MultiGameCameraRig::update_vehicle_effects(player_fx, *vehicles[0], front_brake_c, rear_brake_c,
                                                             float(cfg.hour), float(dt));

      // Push live telemetry to the lock-free SDL3 real-time audio mixer.
      {
        audio::LiveAudioTelemetry atel{};
        atel.rpm = vehicles[0]->rpm();
        atel.redline_rpm = vehicles[0]->params().redline_rpm;
        atel.throttle = vehicles[0]->applied_throttle();
        atel.brake = vehicles[0]->shaped_input().brake;
        atel.speed_mps = std::fabs(vehicles[0]->speed());
        atel.gear = vehicles[0]->gear();
        atel.handbrake = actions.drive_input.handbrake;
        atel.active_aero = player_fx.active_aero_deploy;
        double max_slip = 0.0;
        for (const auto& w : vehicles[0]->wheels()) {
          max_slip = std::max(max_slip, std::hypot(w.slip_ratio, w.slip_angle));
        }
        atel.slip_mag = std::min(2.5, max_slip);
        if (atel.gear != prev_gear) {
          audio_host.mixer().trigger_gearshift_pop();
          prev_gear = atel.gear;
        }
        audio_host.update(atel, float(dt));
      }

      int ww = int(fb_w), wh = int(fb_h);
      SDL_GetWindowSizeInPixels(win, &ww, &wh);
      const uint32_t rw = uint32_t(std::max(1, ww));
      const uint32_t rh = uint32_t(std::max(1, wh));

      float vp[16];
      std::array<float, 3> eye{};
      bool is_cockpit = false;
      std::string cam_name;
      if (showroom_mode) {
        const auto view = showroom_cam.current_view();
        eye = view.eye;
        cam_name = showroom_cam.status_label();
        const float aspect = rh > 0 ? float(rw) / float(rh) : (16.0f / 9.0f);
        build_vulkan_camera_vp(view.eye, view.target, view.fovy_deg, aspect, 0.15f, 1200.0f, vp);
      } else {
        const auto cview = cam_rig.update_and_evaluate(*vehicles[0], float(dt));
        eye = cview.eye;
        is_cockpit = cview.is_cockpit;
        cam_name = drive_camera_mode_name(cam_rig.mode());
        const float aspect = rh > 0 ? float(rw) / float(rh) : (16.0f / 9.0f);
        build_vulkan_camera_vp(cview.eye, cview.target, cview.fovy_deg, aspect, cview.near_z, cview.far_z, vp);
      }

      const auto mm_cars = build_minimap_markers();
      const std::string career_line = build_career_status();
      const std::string radio_line = audio_host.now_playing_label();
      const auto ui_vm = build_ui_view_model(career_line, radio_line);
      MultiGameUi4Host* active_ui4 =
          (ui4_host.active_screen() != MultiGameUiScreen::kHud) ? &ui4_host : nullptr;
      build_gpu_hud(renderer, ui_bridge, gauge_host, active_ui4, ui_vm, float(dt), *vehicles[0], consumables[0],
                    racing_line ? director.racer(0) : nullptr, racing_line, mm_cars, total_cars, tel_page, badge,
                    car_stats.media_name, track_label, gpu_label, cam_name, radio_line,
                    audio_host.active_vo_subtitle(), career_line, rw, rh, cfg.metric_units, ui_list);
      renderer.set_ui(ui_list.items());
      update_cockpit_gauge_overlay(is_cockpit);

      const auto poses = build_poses_with_fx();
      gpu_host.set_frame_state(vp, eye, sky_sample, poses, has_tod ? &tod_state : nullptr, elapsed_sec);

      FrameConstants dummy_fc{};
      if (!renderer.draw_frame(dummy_fc, err)) {
        std::fprintf(stderr, "carview(%s): draw_frame failed: %s\n", game_id.c_str(), err.c_str());
        break;
      }
      ++frames;
      if (cfg.window_frames_limit > 0 && frames >= cfg.window_frames_limit) running = false;
    }
    if (!cfg.no_save) {
      if (fh2_session) (void)fh2_session->save(nullptr);
      if (fm3_session) (void)fm3_session->save(nullptr);
    }
    audio_host.shutdown();
    input_host.shutdown();
    renderer.wait_idle();
    gpu_host.shutdown();
    return 0;
  }

  // Headless deterministic drive/race/showroom + GPU render_offscreen PNG captures.
  const double total_sec = std::clamp(cfg.seconds > 0.0 ? cfg.seconds : 1.5, 0.05, 60.0);
  const int total_steps = std::max(1, int(std::round(total_sec / drive::Vehicle::kStep)));
  const double shot_every = (cfg.every > 0.0) ? cfg.every : total_sec;
  const bool multi_shot = !cfg.out.empty() && (total_sec / shot_every > 1.5);
  int next_shot_step = std::max(1, int(std::round(shot_every / drive::Vehicle::kStep)));
  int shots_written = 0;

  const drive::Vec3 start_pos = vehicles[0]->position();
  double peak_kmh = 0.0;
  std::vector<audio::DrivingAudioFrame> audio_frames;
  if (!cfg.audio_out.empty()) audio_frames.reserve(size_t(total_steps));

  for (int step = 1; step <= total_steps; ++step) {
    if (showroom_mode) {
      showroom_cam.advance(float(drive::Vehicle::kStep));
    } else {
      step_field(false, drive::Input{});
      const float front_brake_c =
          float(0.5 * (consumables[0].tyres[0].brake_temp_c + consumables[0].tyres[1].brake_temp_c));
      const float rear_brake_c =
          float(0.5 * (consumables[0].tyres[2].brake_temp_c + consumables[0].tyres[3].brake_temp_c));
      player_fx = MultiGameCameraRig::update_vehicle_effects(player_fx, *vehicles[0], front_brake_c, rear_brake_c,
                                                             float(cfg.hour), float(drive::Vehicle::kStep));
      (void)cam_rig.update_and_evaluate(*vehicles[0], float(drive::Vehicle::kStep));
    }
    peak_kmh = std::max(peak_kmh, std::fabs(vehicles[0]->speed()) * 3.6);
    if (!cfg.audio_out.empty()) {
      audio::DrivingAudioFrame af{};
      af.rpm = vehicles[0]->rpm();
      af.redline_rpm = vehicles[0]->params().redline_rpm;
      af.throttle = vehicles[0]->applied_throttle();
      af.speed_mps = std::fabs(vehicles[0]->speed());
      af.gear = vehicles[0]->gear();
      double max_slip = 0.0;
      for (const auto& w : vehicles[0]->wheels()) {
        max_slip = std::max(max_slip, std::hypot(w.slip_ratio, w.slip_angle));
      }
      af.slip_mag = std::min(2.5, max_slip);
      audio_frames.push_back(af);
    }

    if (!cfg.out.empty() && (step == next_shot_step || (step == total_steps && shots_written == 0))) {
      float vp[16];
      std::array<float, 3> eye{};
      bool is_cockpit = false;
      std::string cam_name;
      if (showroom_mode) {
        const auto view = showroom_cam.current_view();
        cam_name = showroom_cam.status_label();
        const float gx = float(vehicles[0]->position().x);
        const float gy = float(vehicles[0]->position().y) + 0.75f;
        const float gz = float(vehicles[0]->position().z);
        const float dx = view.eye[0] - gx, dy = view.eye[1] - gy, dz = view.eye[2] - gz;
        const float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
        if (dist < 3.6f || dist > 18.0f) {
          const float ang = 0.65f + float(double(step) * drive::Vehicle::kStep) * 0.25f;
          eye = {gx + std::sin(ang) * 4.8f, gy + 1.15f, gz + std::cos(ang) * 4.8f};
          const std::array<float, 3> tgt{gx, gy, gz};
          const float aspect = fb_h > 0 ? float(fb_w) / float(fb_h) : (16.0f / 9.0f);
          build_vulkan_camera_vp(eye, tgt, 40.0f, aspect, 0.15f, 1200.0f, vp);
        } else {
          eye = view.eye;
          const float aspect = fb_h > 0 ? float(fb_w) / float(fb_h) : (16.0f / 9.0f);
          build_vulkan_camera_vp(view.eye, {gx, gy, gz}, std::clamp(view.fovy_deg, 32.0f, 52.0f), aspect, 0.15f,
                                 1200.0f, vp);
        }
      } else {
        const auto cview = cam_rig.update_and_evaluate(*vehicles[0], 0.0f);
        eye = cview.eye;
        is_cockpit = cview.is_cockpit;
        cam_name = drive_camera_mode_name(cam_rig.mode());
        const float aspect = fb_h > 0 ? float(fb_w) / float(fb_h) : (16.0f / 9.0f);
        build_vulkan_camera_vp(cview.eye, cview.target, cview.fovy_deg, aspect, cview.near_z, cview.far_z, vp);
      }

      const auto mm_cars = build_minimap_markers();
      const std::string career_line = build_career_status();
      const std::string radio_line = audio_host.now_playing_label();
      const auto ui_vm = build_ui_view_model(career_line, radio_line);
      MultiGameUi4Host* active_ui4 =
          (ui4_host.active_screen() != MultiGameUiScreen::kHud) ? &ui4_host : nullptr;
      build_gpu_hud(renderer, ui_bridge, gauge_host, active_ui4, ui_vm, float(drive::Vehicle::kStep), *vehicles[0],
                    consumables[0], racing_line ? director.racer(0) : nullptr, racing_line, mm_cars, total_cars,
                    tel_page, badge, car_stats.media_name, track_label, gpu_label, cam_name, radio_line,
                    audio_host.active_vo_subtitle(), career_line, fb_w, fb_h, cfg.metric_units, ui_list);
      renderer.set_ui(ui_list.items());
      update_cockpit_gauge_overlay(is_cockpit);

      const auto poses = build_poses_with_fx();
      gpu_host.set_frame_state(vp, eye, sky_sample, poses, has_tod ? &tod_state : nullptr,
                               float(double(step) * drive::Vehicle::kStep));

      FrameConstants dummy_fc{};
      std::vector<uint8_t> rgba;
      if (!renderer.render_offscreen(dummy_fc, fb_w, fb_h, rgba, err)) {
        std::fprintf(stderr, "carview(%s): GPU render_offscreen failed: %s\n", game_id.c_str(), err.c_str());
        gpu_host.shutdown();
        return 1;
      }
      const std::string png_path = format_out_png(cfg.out, shots_written, multi_shot);
      if (!stbi_write_png(png_path.c_str(), int(fb_w), int(fb_h), 4, rgba.data(), int(fb_w * 4u))) {
        std::fprintf(stderr, "carview(%s): failed to write PNG %s\n", game_id.c_str(), png_path.c_str());
        gpu_host.shutdown();
        return 1;
      }
      std::printf("[%s] gpu-wrote %s (%ux%u, t=%.2fs, cars=%zu, ui_shapes=%u, ui4_cmds=%zu, gauge_cmds=%zu)\n",
                  badge.c_str(), png_path.c_str(), fb_w, fb_h, double(step) * drive::Vehicle::kStep, total_cars,
                  renderer.last_ui_shape_count(), ui4_host.last_cmd_count(), gauge_host.last_draw_cmd_count());
      ++shots_written;
      next_shot_step += std::max(1, int(std::round(shot_every / drive::Vehicle::kStep)));
    }
  }

  const drive::Vec3 end_pos = vehicles[0]->position();
  const double dist_m = std::hypot(end_pos.x - start_pos.x, end_pos.z - start_pos.z);
  int grounded = 0;
  for (const auto& w : vehicles[0]->wheels()) {
    if (w.contact) ++grounded;
  }
  const auto* rp = racing_line ? director.racer(0) : nullptr;
  std::printf("[%s] drive complete: cars=%zu t=%.2fs dist=%.2fm speed=%.1fkm/h (peak=%.1fkm/h) rpm=%.0f gear=%d "
              "grounded=%d/4 pos_rank=%u fuel=%.2fL tyre_fl=%.1fC/%.1fPSI\n",
              badge.c_str(), total_cars, double(total_steps) * drive::Vehicle::kStep, dist_m,
              std::fabs(vehicles[0]->speed()) * 3.6, peak_kmh, vehicles[0]->rpm(), vehicles[0]->gear(), grounded,
              rp ? rp->position : 1u, consumables[0].fuel_liters, consumables[0].tyres[0].mean_temp_c(),
              consumables[0].tyres[0].pressure_psi);

  // Multi-title WAV audio stem capture (ARCH-30 & ARCH-31), mixing decoded FM3 loose .xma soundtrack when present.
  if (!cfg.audio_out.empty() && !audio_frames.empty()) {
    const auto audio_prof = audio::audio_profile_for_game(game_id);
    audio::MultiTitleMusicDirector music_dir;
    music_dir.set_volume(audio_prof.music_default_gain);
    if (audio_prof.uses_loose_xma_music) {
      for (const auto& mf : vfs.list_files("media/audio/music")) {
        if (ends_with_ci(mf, ".xma") && mf.find("_intro") == std::string::npos) {
          std::vector<uint8_t> xma_bytes;
          if (vfs.read_file(mf, xma_bytes, nullptr)) {
            audio::MusicTrackEntry tr{};
            tr.id = mf;
            tr.title = fs::path(mf).stem().string();
            tr.station = badge + " Soundtrack";
            tr.vfs_path = mf;
            if (music_dir.load_loose_xma_track(tr, xma_bytes, nullptr)) {
              std::printf("[%s] music-xma: decoded %s (%zu frames @ %dHz)\n", badge.c_str(), mf.c_str(),
                          music_dir.decoded_track_frames(0), music_dir.decoded_track_rate(0));
              break;
            }
          }
        }
      }
    }
    audio::MultiTitleAudioStats astats{};
    std::string aerr;
    if (audio::render_multi_title_driving_wav(cfg.audio_out, audio_prof, audio_frames, drive::Vehicle::kStep,
                                              music_dir.track_count() > 0 ? &music_dir : nullptr, 48000, &astats,
                                              &aerr)) {
      std::printf("[%s] audio-wrote %s (%zu frames @ %dHz, rms=%.4f/%.4f, peak=%.4f, music=%d)\n", badge.c_str(),
                  cfg.audio_out.string().c_str(), astats.total_frames, astats.sample_rate, astats.rms_left,
                  astats.rms_right, astats.peak_abs, astats.music_mixed ? 1 : 0);
    } else {
      std::fprintf(stderr, "[%s] audio-out failed: %s\n", badge.c_str(), aerr.c_str());
    }
  }

  gpu_host.shutdown();
  return 0;
}

}  // namespace carview
